#include "pet_touch_hooks.h"
#include "pet_companion.h"
#include "application.h"
#include <esp_log.h>

static const char* TAG = "PetHook";

void pet_hook_on_single_click() {
    auto& pet = PetCompanion::GetInstance();
    if (!pet.IsInitialized()) return;
    if (Application::GetInstance().GetDeviceState() != kDeviceStateIdle) return;

    ESP_LOGI(TAG, "Pet short press");
    Application::GetInstance().Schedule([]() {
        PetCompanion::GetInstance().OnTouchShortPress();
    });
}

bool pet_hook_on_long_press() {
    auto& pet = PetCompanion::GetInstance();
    if (!pet.IsInitialized()) return false;
    if (Application::GetInstance().GetDeviceState() != kDeviceStateIdle) return false;

    ESP_LOGI(TAG, "Pet long press (consumed)");
    Application::GetInstance().Schedule([]() {
        PetCompanion::GetInstance().OnTouchLongPress();
    });
    return true;
}

void pet_hook_on_swipe() {
    auto& pet = PetCompanion::GetInstance();
    if (!pet.IsInitialized()) return;
    if (Application::GetInstance().GetDeviceState() != kDeviceStateIdle) return;

    ESP_LOGI(TAG, "Pet swipe");
    Application::GetInstance().Schedule([]() {
        PetCompanion::GetInstance().OnTouchSwipe();
    });
}
