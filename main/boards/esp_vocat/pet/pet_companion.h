#pragma once

#include "pet_emotion_model.h"
#include "pet_idle_behavior.h"
#include "device_state.h"
#include <cstdint>

class EspS3Cat;

class PetCompanion {
public:
    static PetCompanion& GetInstance();

    void Initialize(EspS3Cat* board);
    bool IsInitialized() const { return initialized_; }

    void OnClockTick();
    void OnDeviceStateChanged(DeviceState prev, DeviceState curr);

    void OnTouchShortPress();
    void OnTouchLongPress();
    void OnTouchSwipe();

    void SetEmotion(PetEmotion emotion, float intensity);
    void SetEmotionByName(const char* name);
    const char* GetStatusJson() const;

    const PetEmotionState& GetEmotionState() const { return emotion_; }

private:
    PetCompanion();
    ~PetCompanion();

    bool initialized_ = false;
    EspS3Cat* board_ = nullptr;
    PetEmotionState emotion_;
    PetIdleBehavior idle_behavior_;
    DeviceState device_state_ = kDeviceStateUnknown;
    uint32_t idle_tick_count_ = 0;

    // NVS persistence
    uint32_t total_interactions_ = 0;
    uint32_t intimacy_level_ = 0;
    uint32_t save_tick_counter_ = 0;
    void LoadStats();
    void SaveStats();
    void IncrementInteraction();

    void UpdateIdleBehavior();
    void ApplyDisplayEmotion(const char* emotion_name);
};
