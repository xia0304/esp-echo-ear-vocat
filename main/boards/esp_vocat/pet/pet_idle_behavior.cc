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

static const char* const kSelfTalkEmotes[] = {
    "question", "happy", "silly", "winking", "relaxed",
};

static constexpr size_t kSelfTalkEmoteCount = sizeof(kSelfTalkEmotes) / sizeof(kSelfTalkEmotes[0]);

PetIdleBehavior::PetIdleBehavior() {
    last_behavior_tick_ = 0;
    behavior_count_ = 0;
    next_interval_ = RandomInterval();
}

void PetIdleBehavior::Reset() {
    last_behavior_tick_ = 0;
    behavior_count_ = 0;
    last_behavior_ = IdleBehavior::kNone;
    next_interval_ = RandomInterval();
}

uint32_t PetIdleBehavior::RandomInterval() {
    uint32_t seed = (uint32_t)(esp_timer_get_time() & 0xFFFFFFFF);
    uint32_t range = config_.behavior_interval_max - config_.behavior_interval_min;
    return config_.behavior_interval_min + (seed % (range + 1));
}

bool PetIdleBehavior::ShouldInterleave(uint32_t idle_ticks) {
    // In yawn/sleep phase, every 3rd behavior returns a random one instead
    if (idle_ticks >= config_.yawn_after_ticks) {
        uint32_t phase_ticks = idle_ticks - config_.yawn_after_ticks;
        uint32_t phase_count = phase_ticks / config_.behavior_interval_min;
        return (phase_count % 3 == 2);
    }
    return false;
}

IdleBehavior PetIdleBehavior::Tick(uint32_t idle_ticks, TimeOfDay tod, PetEmotion emotion) {
    if (idle_ticks < config_.min_idle_ticks) {
        return IdleBehavior::kNone;
    }

    // Long idle overrides: force sleepy/yawn after threshold, with interleaving
    if (idle_ticks >= config_.sleep_after_ticks) {
        if ((idle_ticks - config_.sleep_after_ticks) % config_.behavior_interval_min == 0) {
            if (ShouldInterleave(idle_ticks)) {
                return PickBehavior(tod, idle_ticks, emotion);
            }
            return IdleBehavior::kSleepy;
        }
        return IdleBehavior::kNone;
    }
    if (idle_ticks >= config_.yawn_after_ticks) {
        if ((idle_ticks - config_.yawn_after_ticks) % config_.behavior_interval_min == 0) {
            if (ShouldInterleave(idle_ticks)) {
                return PickBehavior(tod, idle_ticks, emotion);
            }
            return IdleBehavior::kYawn;
        }
        return IdleBehavior::kNone;
    }

    // Periodic random behaviors with randomized interval
    if (idle_ticks - last_behavior_tick_ >= next_interval_) {
        last_behavior_tick_ = idle_ticks;
        next_interval_ = RandomInterval();
        behavior_count_++;
        return PickBehavior(tod, idle_ticks, emotion);
    }

    return IdleBehavior::kNone;
}

IdleBehavior PetIdleBehavior::PickBehavior(TimeOfDay tod, uint32_t idle_ticks, PetEmotion emotion) {
    uint32_t seed = (uint32_t)(esp_timer_get_time() & 0xFFFFFFFF);
    uint32_t r = seed % 100;

    // Emotion influence: shift probabilities based on current emotion
    // Happy/excited -> more active behaviors; sad/sleepy -> more passive
    bool is_happy = (emotion == PetEmotion::kHappy || emotion == PetEmotion::kExcited ||
                     emotion == PetEmotion::kLoving);
    bool is_sad = (emotion == PetEmotion::kSad || emotion == PetEmotion::kAngry);
    bool is_drowsy = (emotion == PetEmotion::kSleepy || emotion == PetEmotion::kRelaxed);

    IdleBehavior choice;

    // Night time: bias heavily toward sleepy
    if (tod == TimeOfDay::kNight) {
        if (r < 35) choice = IdleBehavior::kSleepy;
        else if (r < 55) choice = IdleBehavior::kYawn;
        else if (r < 65) choice = IdleBehavior::kLookAround;
        else if (r < 75) choice = IdleBehavior::kSelfTalk;
        else if (r < 82) choice = IdleBehavior::kEat;
        else if (r < 88) choice = IdleBehavior::kCrying;
        else if (r < 94) choice = IdleBehavior::kThinking;
        else choice = IdleBehavior::kWinking;
    }
    // Morning: bias toward look_around (energetic)
    else if (tod == TimeOfDay::kMorning) {
        if (r < 20) choice = IdleBehavior::kLookAround;
        else if (r < 35) choice = IdleBehavior::kLookLeft;
        else if (r < 48) choice = IdleBehavior::kLookRight;
        else if (r < 60) choice = IdleBehavior::kSelfTalk;
        else if (r < 70) choice = IdleBehavior::kLaughing;
        else if (r < 78) choice = IdleBehavior::kEat;
        else if (r < 85) choice = IdleBehavior::kWinking;
        else if (r < 90) choice = IdleBehavior::kYawn;
        else choice = IdleBehavior::kThinking;
    }
    // Afternoon/Evening: balanced
    else {
        if (r < 15) choice = IdleBehavior::kLookAround;
        else if (r < 27) choice = IdleBehavior::kLookLeft;
        else if (r < 39) choice = IdleBehavior::kLookRight;
        else if (r < 51) choice = IdleBehavior::kSelfTalk;
        else if (r < 60) choice = IdleBehavior::kLaughing;
        else if (r < 68) choice = IdleBehavior::kEat;
        else if (r < 75) choice = IdleBehavior::kWinking;
        else if (r < 81) choice = IdleBehavior::kThinking;
        else if (r < 87) choice = IdleBehavior::kYawn;
        else if (r < 93) choice = IdleBehavior::kShocked;
        else choice = IdleBehavior::kSleepy;
    }

    // Apply emotion bias: override choice if emotion strongly suggests it
    if (is_happy && r < 15) {
        choice = (r < 8) ? IdleBehavior::kLaughing : IdleBehavior::kLookAround;
    } else if (is_sad && r < 15) {
        choice = (r < 8) ? IdleBehavior::kCrying : IdleBehavior::kSelfTalk;
    } else if (is_drowsy && r < 15) {
        choice = (r < 8) ? IdleBehavior::kSleepy : IdleBehavior::kYawn;
    }

    // Dedup: if same as last behavior, pick a neighbor
    if (choice == last_behavior_ && choice != IdleBehavior::kNone) {
        // Shift to a different behavior
        uint32_t shift = (seed >> 8) % 5;
        static const IdleBehavior alts[] = {
            IdleBehavior::kLookAround, IdleBehavior::kLookLeft, IdleBehavior::kLookRight,
            IdleBehavior::kSelfTalk, IdleBehavior::kWinking,
        };
        choice = alts[shift];
        // If still same (unlikely), force look_around
        if (choice == last_behavior_) {
            choice = IdleBehavior::kLookAround;
        }
    }

    last_behavior_ = choice;
    return choice;
}

const char* PetIdleBehavior::GetBehaviorEmote(IdleBehavior b) {
    switch (b) {
        case IdleBehavior::kLookAround: return "look_around";
        case IdleBehavior::kLookLeft:   return "look_left";
        case IdleBehavior::kLookRight:  return "look_right";
        case IdleBehavior::kYawn:       return "tried";
        case IdleBehavior::kSleepy:     return "sleepy";
        case IdleBehavior::kSelfTalk:   return "question";
        case IdleBehavior::kEat:        return "eat";
        case IdleBehavior::kLaughing:   return "laughing";
        case IdleBehavior::kWinking:    return "winking";
        case IdleBehavior::kThinking:   return "thinking";
        case IdleBehavior::kShocked:    return "shocked";
        case IdleBehavior::kCrying:     return "crying";
        default:                        return nullptr;
    }
}

const char* PetIdleBehavior::GetRandomQuip() {
    uint32_t idx = (uint32_t)(esp_timer_get_time() & 0xFFFFFFFF) % kQuipCount;
    return kSelfTalkQuips[idx];
}

const char* PetIdleBehavior::GetRandomSelfTalkEmote() {
    uint32_t idx = (uint32_t)(esp_timer_get_time() & 0xFFFFFFFF) % kSelfTalkEmoteCount;
    return kSelfTalkEmotes[idx];
}
