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
    kNone,
};

struct IdleBehaviorConfig {
    uint32_t min_idle_ticks = 30;
    uint32_t behavior_interval = 45;
    uint32_t yawn_after_ticks = 300;
    uint32_t sleep_after_ticks = 600;
};

class PetIdleBehavior {
public:
    PetIdleBehavior();
    void Reset();
    IdleBehavior Tick(uint32_t idle_ticks, TimeOfDay tod);

    // Returns the emote name for the given behavior, or nullptr for kNone/kSelfTalk.
    static const char* GetBehaviorEmote(IdleBehavior b);

    // Returns a random self-talk quip string.
    static const char* GetRandomQuip();

private:
    uint32_t last_behavior_tick_ = 0;
    uint32_t behavior_count_ = 0;
    IdleBehaviorConfig config_;
    IdleBehavior PickBehavior(TimeOfDay tod, uint32_t idle_ticks);
};
