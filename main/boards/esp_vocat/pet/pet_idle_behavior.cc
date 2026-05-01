#include "pet_idle_behavior.h"
#include <esp_timer.h>
#include <cstdlib>
#include <cstring>

static const char* const kSelfTalkQuips[] = {
    "...你在忙什么呢？",
    "嗯...好无聊啊~",
    "嘿嘿，我在这呢~",
    "你怎么不理我呀？",
    "我有点想你了...",
    "今天天气怎么样？",
    "要不我们聊聊天？",
    "我刚才打了个盹~",
    "你知道吗，我会跳舞哦！",
    "摸摸我的头嘛~",
    "我听到声音了！",
    "好困...zzZ",
    "我在想事情...",
    "你是不是忘记我了？",
    "来陪我玩嘛~",
};

static constexpr size_t kQuipCount = sizeof(kSelfTalkQuips) / sizeof(kSelfTalkQuips[0]);

PetIdleBehavior::PetIdleBehavior() {
    last_behavior_tick_ = 0;
    behavior_count_ = 0;
}

void PetIdleBehavior::Reset() {
    last_behavior_tick_ = 0;
    behavior_count_ = 0;
}

IdleBehavior PetIdleBehavior::Tick(uint32_t idle_ticks, TimeOfDay tod) {
    if (idle_ticks < config_.min_idle_ticks) {
        return IdleBehavior::kNone;
    }

    // Long idle overrides: force sleepy/yawn after threshold
    if (idle_ticks >= config_.sleep_after_ticks) {
        if ((idle_ticks - config_.sleep_after_ticks) % config_.behavior_interval == 0) {
            return IdleBehavior::kSleepy;
        }
        return IdleBehavior::kNone;
    }
    if (idle_ticks >= config_.yawn_after_ticks) {
        if ((idle_ticks - config_.yawn_after_ticks) % config_.behavior_interval == 0) {
            return IdleBehavior::kYawn;
        }
        return IdleBehavior::kNone;
    }

    // Periodic random behaviors
    if (idle_ticks - last_behavior_tick_ >= config_.behavior_interval) {
        last_behavior_tick_ = idle_ticks;
        behavior_count_++;
        return PickBehavior(tod, idle_ticks);
    }

    return IdleBehavior::kNone;
}

IdleBehavior PetIdleBehavior::PickBehavior(TimeOfDay tod, uint32_t idle_ticks) {
    // Use esp_timer microsecond counter as pseudo-random seed
    uint32_t seed = (uint32_t)(esp_timer_get_time() & 0xFFFFFFFF);
    uint32_t r = seed % 100;

    // Night time: bias heavily toward sleepy
    if (tod == TimeOfDay::kNight) {
        if (r < 50) return IdleBehavior::kSleepy;
        if (r < 70) return IdleBehavior::kYawn;
        if (r < 85) return IdleBehavior::kLookAround;
        return IdleBehavior::kSelfTalk;
    }

    // Morning: bias toward look_around (energetic)
    if (tod == TimeOfDay::kMorning) {
        if (r < 30) return IdleBehavior::kLookAround;
        if (r < 50) return IdleBehavior::kLookLeft;
        if (r < 65) return IdleBehavior::kLookRight;
        if (r < 80) return IdleBehavior::kSelfTalk;
        if (r < 90) return IdleBehavior::kYawn;
        return IdleBehavior::kSleepy;
    }

    // Afternoon/Evening: balanced
    if (r < 20) return IdleBehavior::kLookAround;
    if (r < 35) return IdleBehavior::kLookLeft;
    if (r < 50) return IdleBehavior::kLookRight;
    if (r < 70) return IdleBehavior::kSelfTalk;
    if (r < 85) return IdleBehavior::kYawn;
    return IdleBehavior::kSleepy;
}

const char* PetIdleBehavior::GetBehaviorEmote(IdleBehavior b) {
    switch (b) {
        case IdleBehavior::kLookAround: return "look_around";
        case IdleBehavior::kLookLeft:   return "look_left";
        case IdleBehavior::kLookRight:  return "look_right";
        case IdleBehavior::kYawn:       return "tried";
        case IdleBehavior::kSleepy:     return "sleepy";
        case IdleBehavior::kSelfTalk:   return "question";
        default:                        return nullptr;
    }
}

const char* PetIdleBehavior::GetRandomQuip() {
    uint32_t idx = (uint32_t)(esp_timer_get_time() & 0xFFFFFFFF) % kQuipCount;
    return kSelfTalkQuips[idx];
}
