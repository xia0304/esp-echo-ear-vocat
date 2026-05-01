#include "pet_emotion_model.h"
#include <time.h>
#include <algorithm>
#include <cmath>
#include <cstring>

const char* PetEmotionToString(PetEmotion e) {
    switch (e) {
        case PetEmotion::kHappy:     return "happy";
        case PetEmotion::kLoving:    return "loving";
        case PetEmotion::kExcited:   return "laughing";
        case PetEmotion::kCurious:   return "question";
        case PetEmotion::kSad:       return "sad";
        case PetEmotion::kSleepy:    return "sleepy";
        case PetEmotion::kAngry:     return "angry";
        case PetEmotion::kRelaxed:   return "relaxed";
        case PetEmotion::kConfused:  return "confused";
        case PetEmotion::kSilly:     return "silly";
        case PetEmotion::kSurprised: return "surprised";
        default:                     return "neutral";
    }
}

PetEmotion PetEmotionFromString(const char* name) {
    if (!name) return PetEmotion::kNeutral;
    if (strcmp(name, "happy") == 0)     return PetEmotion::kHappy;
    if (strcmp(name, "loving") == 0)    return PetEmotion::kLoving;
    if (strcmp(name, "laughing") == 0)  return PetEmotion::kExcited;
    if (strcmp(name, "excited") == 0)   return PetEmotion::kExcited;
    if (strcmp(name, "question") == 0)  return PetEmotion::kCurious;
    if (strcmp(name, "curious") == 0)   return PetEmotion::kCurious;
    if (strcmp(name, "sad") == 0)       return PetEmotion::kSad;
    if (strcmp(name, "sleepy") == 0)    return PetEmotion::kSleepy;
    if (strcmp(name, "angry") == 0)     return PetEmotion::kAngry;
    if (strcmp(name, "relaxed") == 0)   return PetEmotion::kRelaxed;
    if (strcmp(name, "confused") == 0)  return PetEmotion::kConfused;
    if (strcmp(name, "silly") == 0)     return PetEmotion::kSilly;
    if (strcmp(name, "surprised") == 0) return PetEmotion::kSurprised;
    return PetEmotion::kNeutral;
}

TimeOfDay GetTimeOfDay() {
    time_t now;
    struct tm timeinfo;
    time(&now);
    localtime_r(&now, &timeinfo);
    int hour = timeinfo.tm_hour;
    if (hour >= 6 && hour < 12)  return TimeOfDay::kMorning;
    if (hour >= 12 && hour < 18) return TimeOfDay::kAfternoon;
    if (hour >= 18 && hour < 22) return TimeOfDay::kEvening;
    return TimeOfDay::kNight;
}

void PetEmotionState::Tick() {
    ticks_since_change++;
    if (intensity > 0.5f) {
        intensity = std::max(0.5f, intensity - decay_rate);
    } else if (intensity < 0.5f) {
        intensity = std::min(0.5f, intensity + decay_rate);
    }
}

void PetEmotionState::ApplyEvent(PetEmotion emotion, float boost) {
    current = emotion;
    intensity = std::min(1.0f, std::max(0.0f, intensity + boost));
    ticks_since_change = 0;
}
