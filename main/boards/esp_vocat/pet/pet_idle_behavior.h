#pragma once

#include "pet_emotion_model.h"
#include <cstdint>

enum class IdleBehavior : uint8_t {
    kLookAround,
    kLookLeft,
    kLookRight,
    kYawn,
    kSelfTalk,
    kSleepy,
    kEat,
    kLaughing,
    kWinking,
    kThinking,
    kShocked,
    kCrying,
    kNone,
};

struct IdleBehaviorConfig {
    uint32_t min_idle_ticks = 30;
    uint32_t behavior_interval_min = 30;
    uint32_t behavior_interval_max = 60;
    uint32_t yawn_after_ticks = 300;
    uint32_t sleep_after_ticks = 600;
};

class PetIdleBehavior {
public:
    PetIdleBehavior();
    void Reset();
    IdleBehavior Tick(uint32_t idle_ticks, TimeOfDay tod, PetEmotion emotion);

    // Returns the emote name for the given behavior, or nullptr for kNone.
    static const char* GetBehaviorEmote(IdleBehavior b);

    // Returns a random self-talk quip string.
    static const char* GetRandomQuip();

    // Returns a random emote name for self-talk display.
    static const char* GetRandomSelfTalkEmote();

private:
    uint32_t last_behavior_tick_ = 0;
    uint32_t behavior_count_ = 0;
    IdleBehavior last_behavior_ = IdleBehavior::kNone;
    uint32_t next_interval_ = 45;
    IdleBehaviorConfig config_;
    IdleBehavior PickBehavior(TimeOfDay tod, uint32_t idle_ticks, PetEmotion emotion);
    uint32_t RandomInterval();
    bool ShouldInterleave(uint32_t idle_ticks);
};
