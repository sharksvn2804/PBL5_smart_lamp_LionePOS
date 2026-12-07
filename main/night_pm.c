#include <stdio.h>
#include <inttypes.h>
#include "sdkconfig.h"
#include "night_pm.h"
#include "esp_pm.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

#if !CONFIG_PM_ENABLE
#error "Enable CONFIG_PM_ENABLE in sdkconfig/menuconfig"
#endif
#if !CONFIG_FREERTOS_USE_TICKLESS_IDLE
#error "Enable CONFIG_FREERTOS_USE_TICKLESS_IDLE in sdkconfig/menuconfig"
#endif

static DRAM_ATTR portMUX_TYPE stats_lock = portMUX_INITIALIZER_UNLOCKED;
static DRAM_ATTR uint32_t sleep_count;
static DRAM_ATTR uint64_t sleep_us;

#if CONFIG_PM_LIGHT_SLEEP_CALLBACKS
static esp_err_t IRAM_ATTR sleep_exit(int64_t actual_us, void *arg)
{
    (void)arg;
    if (actual_us > 0) {
        portENTER_CRITICAL(&stats_lock);
        ++sleep_count;
        sleep_us += (uint64_t)actual_us;
        portEXIT_CRITICAL(&stats_lock);
    }
    return ESP_OK;
}
#endif

esp_err_t night_pm_init(void)
{
    // ESP32-C3: keep XTAL frequency as the conservative minimum.
    const esp_pm_config_t config = {
        .max_freq_mhz = 160,
        .min_freq_mhz = 40,
        .light_sleep_enable = true,
    };
    esp_err_t err = esp_pm_configure(&config);
    if (err != ESP_OK) return err;
#if CONFIG_PM_LIGHT_SLEEP_CALLBACKS
    esp_pm_sleep_cbs_register_config_t callbacks = {.exit_cb = sleep_exit};
    err = esp_pm_light_sleep_register_cbs(&callbacks);
    if (err != ESP_OK) return err;
#else
    ESP_LOGW("night_pm", "Sleep configured; enable PM_LIGHT_SLEEP_CALLBACKS to measure actual sleep");
#endif
    ESP_LOGI("night_pm", "DFS 40..160 MHz; automatic light-sleep enabled");
    return ESP_OK;
}
void night_pm_snapshot(uint32_t *count, uint64_t *microseconds)
{
    portENTER_CRITICAL(&stats_lock);
    *count = sleep_count;
    *microseconds = sleep_us;
    portEXIT_CRITICAL(&stats_lock);
}
void night_pm_dump(void)
{
    uint32_t count;
    uint64_t duration;
    night_pm_snapshot(&count, &duration);
#if CONFIG_PM_LIGHT_SLEEP_CALLBACKS
    ESP_LOGI("night_pm", "Actual light-sleep exits=%" PRIu32 ", accumulated_us=%" PRIu64,
             count, duration);
#else
    ESP_LOGW("night_pm", "Actual sleep counters unavailable (callbacks disabled)");
#endif
#if CONFIG_PM_PROFILING
    esp_err_t err = esp_pm_dump_locks(stdout);
    if (err != ESP_OK) ESP_LOGW("night_pm", "PM dump: %s", esp_err_to_name(err));
#endif
}
