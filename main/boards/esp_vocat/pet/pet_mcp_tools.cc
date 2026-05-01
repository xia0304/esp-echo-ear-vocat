#include "pet_mcp_tools.h"
#include "pet_companion.h"
#include "esp_vocat.h"
#include "mcp_server.h"
#include "application.h"
#include <esp_log.h>
#include <cstring>

static const char* TAG = "PetMCP";

void pet_mcp::RegisterTools(EspS3Cat* board) {
    auto& mcp_server = McpServer::GetInstance();

    mcp_server.AddTool("self.pet.set_emotion",
        "Set the pet companion's emotion and expression. "
        "Available emotions: happy, loving, excited, curious, sad, sleepy, angry, relaxed, confused, silly, surprised, neutral",
        PropertyList({
            Property("emotion", kPropertyTypeString),
            Property("intensity", kPropertyTypeInteger, 70, 0, 100),
        }),
        [](const PropertyList& props) -> ReturnValue {
            const std::string& emotion = props["emotion"].value<std::string>();
            int intensity = props["intensity"].value<int>();

            ESP_LOGI(TAG, "MCP set_emotion: %s (intensity=%d)", emotion.c_str(), intensity);
            auto& pet = PetCompanion::GetInstance();
            if (!pet.IsInitialized()) {
                return std::string("pet system not initialized");
            }
            PetEmotion e = PetEmotionFromString(emotion.c_str());
            pet.SetEmotion(e, intensity / 100.0f);
            return true;
        });

    mcp_server.AddTool("self.pet.get_status",
        "Query the pet companion's current emotional state, intimacy level, and interaction statistics.",
        PropertyList(std::vector<Property>{}),
        [](const PropertyList& props) -> ReturnValue {
            auto& pet = PetCompanion::GetInstance();
            if (!pet.IsInitialized()) {
                return std::string("{\"error\":\"not initialized\"}");
            }
            return std::string(pet.GetStatusJson());
        });

    mcp_server.AddTool("self.pet.interact",
        "Simulate a touch interaction with the pet. Types: pet (gentle), play (exciting), poke (curious)",
        PropertyList({
            Property("type", kPropertyTypeString),
        }),
        [](const PropertyList& props) -> ReturnValue {
            const std::string& type = props["type"].value<std::string>();
            auto& pet = PetCompanion::GetInstance();
            if (!pet.IsInitialized()) {
                return std::string("pet system not initialized");
            }

            if (type == "pet") {
                Application::GetInstance().Schedule([]() {
                    PetCompanion::GetInstance().OnTouchShortPress();
                });
            } else if (type == "play") {
                Application::GetInstance().Schedule([]() {
                    PetCompanion::GetInstance().OnTouchSwipe();
                });
            } else if (type == "poke") {
                Application::GetInstance().Schedule([]() {
                    PetCompanion::GetInstance().OnTouchLongPress();
                });
            } else {
                return false;
            }
            ESP_LOGI(TAG, "MCP interact: %s", type.c_str());
            return true;
        });

    ESP_LOGI(TAG, "Pet MCP tools registered");
}
