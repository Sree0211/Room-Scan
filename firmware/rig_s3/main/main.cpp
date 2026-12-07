#include <cinttypes>
#include <cstdint>
#include <cstdio>

#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace
{
    constexpr gpio_num_t kBootButtonGpio = GPIO_NUM_0;
    constepxr int64_t kDebounceTimeUs = 50'000;
    constexpr int64_t kHeartbeatIntervalUs = 2'000'000;

    constexpr char kFirmwareVersion[] = "0.1.0";
    std::uint32_t g_eventSequence = 0;

    void emitEvent(const char* eventType, std::int32_t value)
    {
        const std::int64_t timestampUs = esp_timer_get_time();
        ++g_eventSequence;

        std::printf("V1,%" PRIu32 ",%" PRId64 ",%s,%" PRId32 "\n", g_eventSequence,
            timestampUs, eventType, value
        );

        std::fflush(stdout);
    }

    void configureBootButton()
    {
        gpio_config_t config{};
        config.pin_bit_mask = 1ULL << static_cast<unsigned>(kBootButtonGpio);
        config.mode = GPIO_MODE_INPUT;
        config.pull_up_en = GPIO_PULLUP_ENABLE;
        config.pull_down_en = GPIO_PULLDOWN_DISABLE;
        config.intr_type = GPIO_INTR_DISABLE;

        ESP_ERROR_CHECK(gpio_config(&config));
    }

    void monitorButtonAndHeartbeat()
    {
        int stableLevel = gpio_get_level(kBootButtonGpio);
        int previousRawLevel = stableLevel;

        std::int64_t rawChangeTimeUs = esp_timer_get_time();
        std::int64_t lastHeartbeatUs = esp_timer_get_time();

        while (true)
        {
            const std::int64_t nowUs = esp_timer_get_time();
            const int rawLevel = gpio_get_level(kBootButtonGpio);

            if (rawLevel != previousRawLevel)
            {
                previousRawLevel = rawLevel;
                rawChangeTimeUs = nowUs;
            }

            // Accept a button transition only after it remains stable.
            if (rawLevel != stableLevel && nowUs - rawChangeTimeUs >= kDebounceTimeUs)
            {
                stableLevel = rawLevel;

                // GPIO0 is active-low: LOW means pressed.
                if (stableLevel == 0)
                {
                    emitEvent("BUTTON_PRESSED", 1);
                }
            }

            if (nowUs - lastHeartbeatUs >= kHeartbeatIntervalUs)
            {
                emitEvent("HEARTBEAT", 0);
                lastHeartbeatUs = nowUs;
            }

            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
}

extern "C" void app_main()
{
    configureBootButton();

    std::printf("ROOMSCAN, 1, ESP32-S3,%s\n", kFirmwareVersion);
    std::fflush(stdout);
    emitEvent("DEVICE_READY",0);
    monitorButtonAndHeartbeat();
}