#pragma once

#include <cstdint>

// Emotion categories for the pet companion system.
// Maps to existing emote.json animation names.
enum class PetEmotion : uint8_t {
    kNeutral,
    kHappy,
    kLoving,
    kExcited,
    kCurious,
    kSad,
    kSleepy,
    kAngry,
    kRelaxed,
    kConfused,
    kSilly,
    kSurprised,
};

const char* PetEmotionToString(PetEmotion e);
PetEmotion PetEmotionFromString(const char* name);

enum class TimeOfDay : uint8_t {
    kMorning,   // 6-11
    kAfternoon, // 12-17
    kEvening,   // 18-21
    kNight,     // 22-5
};

TimeOfDay GetTimeOfDay();

struct PetEmotionState {
    PetEmotion current = PetEmotion::kNeutral;
    float intensity = 0.5f;
    float decay_rate = 0.005f;
    uint32_t ticks_since_change = 0;

    void Tick();
    void ApplyEvent(PetEmotion emotion, float boost);
};
