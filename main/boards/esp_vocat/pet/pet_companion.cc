#include "pet_companion.h"
#include "esp_vocat.h"
#include "application.h"
#include "board.h"
#include "display/display.h"
#include "settings.h"
#include "device_state_event.h"
#include "vocat_base_control.h"
#include <esp_log.h>
#include <esp_timer.h>
#include <cmath>
#include <cstring>
#include <cJSON.h>

static const char* TAG = "PetCompanion";

PetCompanion& PetCompanion::GetInstance() {
    static PetCompanion instance;
    return instance;
}

PetCompanion::PetCompanion() = default;
PetCompanion::~PetCompanion() = default;

void PetCompanion::Initialize(EspS3Cat* board) {
    if (initialized_) return;

    board_ = board;
    LoadStats();

    // Register state change callback
    DeviceStateEventManager::GetInstance().RegisterStateChangeCallback(
        [this](DeviceState prev, DeviceState curr) {
            OnDeviceStateChanged(prev, curr);
        });

    initialized_ = true;
    ESP_LOGI(TAG, "Pet companion initialized (interactions=%lu, intimacy=%lu)",
             (unsigned long)total_interactions_, (unsigned long)intimacy_level_);
}

void PetCompanion::OnClockTick() {
    if (!initialized_) return;
    if (device_state_ != kDeviceStateIdle) return;

    idle_tick_count_++;
    emotion_.Tick();
    UpdateIdleBehavior();

    // Debounced NVS save every 60 ticks
    save_tick_counter_++;
    if (save_tick_counter_ >= 60) {
        save_tick_counter_ = 0;
        SaveStats();
    }
}

void PetCompanion::OnDeviceStateChanged(DeviceState prev, DeviceState curr) {
    device_state_ = curr;

    if (curr == kDeviceStateIdle) {
        // Transitioning TO idle
        idle_tick_count_ = 0;
        emotion_.current = PetEmotion::kNeutral;
        emotion_.intensity = 0.5f;
    } else if (prev == kDeviceStateIdle) {
        // Transitioning FROM idle to active
        idle_behavior_.Reset();
        idle_tick_count_ = 0;
    }
}

void PetCompanion::OnTouchShortPress() {
    if (!initialized_) return;
    ESP_LOGI(TAG, "Touch: short press -> happy");

    IncrementInteraction();
    emotion_.ApplyEvent(PetEmotion::kHappy, 0.3f);
    idle_tick_count_ = 0;
    idle_behavior_.Reset();
    ApplyDisplayEmotion(PetEmotionToString(PetEmotion::kHappy));
}

void PetCompanion::OnTouchLongPress() {
    if (!initialized_) return;
    ESP_LOGI(TAG, "Touch: long press -> curious");

    IncrementInteraction();
    emotion_.ApplyEvent(PetEmotion::kCurious, 0.2f);
    idle_tick_count_ = 0;
    idle_behavior_.Reset();
    ApplyDisplayEmotion(PetEmotionToString(PetEmotion::kCurious));
}

void PetCompanion::OnTouchSwipe() {
    if (!initialized_) return;
    ESP_LOGI(TAG, "Touch: swipe -> excited");

    IncrementInteraction();
    emotion_.ApplyEvent(PetEmotion::kExcited, 0.4f);
    idle_tick_count_ = 0;
    idle_behavior_.Reset();
    ApplyDisplayEmotion(PetEmotionToString(PetEmotion::kExcited));

    // Trigger base action if available
    if (board_ && board_->GetBaseControl() && board_->GetBaseControl()->IsOnline()) {
        vocat_base_control_set_action(VOCAT_BASE_CMD_SET_ACTION_BEAT_SWING);
    }
}

void PetCompanion::SetEmotion(PetEmotion emotion, float intensity) {
    if (!initialized_) return;
    emotion_.ApplyEvent(emotion, intensity - emotion_.intensity);
    if (device_state_ == kDeviceStateIdle) {
        ApplyDisplayEmotion(PetEmotionToString(emotion));
    }
}

void PetCompanion::SetEmotionByName(const char* name) {
    PetEmotion e = PetEmotionFromString(name);
    SetEmotion(e, 0.7f);
}

const char* PetCompanion::GetStatusJson() const {
    static char json_buf[256];
    cJSON* root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "emotion", PetEmotionToString(emotion_.current));
    cJSON_AddNumberToObject(root, "intensity", (int)(emotion_.intensity * 100));
    cJSON_AddNumberToObject(root, "intimacy", intimacy_level_);
    cJSON_AddNumberToObject(root, "interactions", total_interactions_);
    cJSON_AddNumberToObject(root, "idle_seconds", idle_tick_count_);
    char* str = cJSON_PrintUnformatted(root);
    strncpy(json_buf, str, sizeof(json_buf) - 1);
    json_buf[sizeof(json_buf) - 1] = '\0';
    cJSON_free(str);
    cJSON_Delete(root);
    return json_buf;
}

void PetCompanion::UpdateIdleBehavior() {
    TimeOfDay tod = GetTimeOfDay();
    IdleBehavior behavior = idle_behavior_.Tick(idle_tick_count_, tod, emotion_.current);

    if (behavior == IdleBehavior::kNone) {
        return;
    }

    // Self-talk: display a quip on screen with varied emote
    if (behavior == IdleBehavior::kSelfTalk) {
        const char* quip = PetIdleBehavior::GetRandomQuip();
        const char* emote = PetIdleBehavior::GetRandomSelfTalkEmote();
        ESP_LOGI(TAG, "Idle self-talk: %s (emote: %s)", quip, emote);
        Application::GetInstance().Schedule([quip, emote]() {
            auto display = Board::GetInstance().GetDisplay();
            if (display) {
                display->SetEmotion(emote);
                display->SetChatMessage("pet", quip);
            }
        });
        return;
    }

    // Other behaviors: set emote animation
    const char* emote = PetIdleBehavior::GetBehaviorEmote(behavior);
    if (emote) {
        ESP_LOGI(TAG, "Idle behavior: %s", emote);
        // Update emotion model for sleepy
        if (behavior == IdleBehavior::kSleepy) {
            emotion_.ApplyEvent(PetEmotion::kSleepy, 0.1f);
        }

        Application::GetInstance().Schedule([emote]() {
            auto display = Board::GetInstance().GetDisplay();
            if (display) {
                display->SetEmotion(emote);
            }
        });

        // Trigger base action for look behaviors
        if (board_ && board_->GetBaseControl() && board_->GetBaseControl()->IsOnline()) {
            if (behavior == IdleBehavior::kLookAround) {
                vocat_base_control_set_action(VOCAT_BASE_CMD_SET_ACTION_LOOK_AROUND);
            } else if (behavior == IdleBehavior::kLookLeft) {
                vocat_base_control_set_angle(45);
            } else if (behavior == IdleBehavior::kLookRight) {
                vocat_base_control_set_angle(135);
            }
        }
    }
}

void PetCompanion::ApplyDisplayEmotion(const char* emotion_name) {
    Application::GetInstance().Schedule([emotion_name_str = std::string(emotion_name)]() {
        auto display = Board::GetInstance().GetDisplay();
        if (display) {
            display->SetEmotion(emotion_name_str.c_str());
        }
    });
}

void PetCompanion::IncrementInteraction() {
    total_interactions_++;
    // Logarithmic intimacy: min(100, 10 * log2(total + 1))
    if (total_interactions_ > 0) {
        intimacy_level_ = (uint32_t)std::min(100.0, 10.0 * std::log2((double)total_interactions_ + 1.0));
    }
}

void PetCompanion::LoadStats() {
    Settings settings("pet", false);
    total_interactions_ = (uint32_t)settings.GetInt("interactions", 0);
    if (total_interactions_ > 0) {
        intimacy_level_ = (uint32_t)std::min(100.0, 10.0 * std::log2((double)total_interactions_ + 1.0));
    }
}

void PetCompanion::SaveStats() {
    Settings settings("pet", true);
    settings.SetInt("interactions", (int32_t)total_interactions_);
}
