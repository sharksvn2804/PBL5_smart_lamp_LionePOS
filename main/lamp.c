/*
 * PBL5 Night Light - ESP32-C3 / HC-SR501 / BH1750 / TTP223 / WS2812.
 * Nguong co dinh: lux sau loc < 5 la toi; >= 5 la sang.
 * Thay nguyen file main/lamp.c. Giu cac file/header va CMake hien tai.
 *
 * AUTO=ON:
 * - Sang: PIR khong bat den; den do AUTO bat se tat khi sang on dinh.
 * - Bat tay khi sang van duoc giu sang.
 * - Toi + PIR HIGH: tu bat. Toi + PIR LOW lien tuc Timeout giay: tat.
 *   Quy tac timeout trong toi ap dung ca den bat tay khi AUTO=ON.
 * - Tat tay: cho PIR ve LOW va het khoang chan ngan, roi moi cho lan moi bat.
 * AUTO=OFF: cam bien chi do/log, khong dieu khien den.
 * Sleep minutes (hen gio giam sang) uu tien hon dieu khien cam bien.
 *
 * Tham khao y tuong median/timeout/fade, viet lai cho BH1750 + RainMaker:
 * https://github.com/laforestlabs/smart-lamp
 */
#include "lamp.h"
#include "hardware.h"
#include "touch_input.h"
#include "night_diagnostics.h"
#include <assert.h>
#include <string.h>
#include <math.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_log.h"
#include "esp_rmaker_standard_params.h"
#include "esp_rmaker_standard_types.h"
#include "esp_rmaker_mqtt.h"
#include "nvs.h"

#define SECOND_US                 1000000LL
#define SENSOR_PERIOD_US           250000LL
#define SENSOR_LOG_PERIOD_US      SECOND_US
#define PIR_DEBOUNCE_US            100000LL
#define PIR_WARMUP_US             (60LL * SECOND_US)
#define LUX_STALE_US              (2LL * SECOND_US)
#define MANUAL_OFF_GUARD_US       (3LL * SECOND_US)
#define LUX_WINDOW                5
#define DEFAULT_TIMEOUT_S         10
#define FIXED_DARK_LUX            5
// Dat 0.1f neu dang thu vong LED bang nguon USB yeu; 1.0f giu ban da gui.
#define LED_OUTPUT_SCALE          1.0f
#define SETTINGS_KEY              "settings_v2"

typedef enum {
    POWER, BRIGHTNESS, HUE, SATURATION, AUTO, TIMEOUT, DARK, SCENE, SLEEP, COUNT
} lamp_key_t;
static const char *names[COUNT] = {
    "Power", "Brightness", "Hue", "Saturation", "Auto", "Timeout",
    "Dark threshold (lux)", "Scene", "Sleep minutes"
};
static const int low[COUNT]  = {0, 1, 0, 0, 0, 10, 0, 0, 0};
static const int high[COUNT] = {1, 50, 360, 100, 1, 3600, 1000, 3, 120};
static int state[COUNT] = {0, 15, 30, 90, 1, DEFAULT_TIMEOUT_S, FIXED_DARK_LUX, 0, 0};
typedef struct { lamp_key_t key; int value; } command_t;
static QueueHandle_t queue;
static esp_rmaker_param_t *params[COUNT];
static nvs_handle_t storage;
static bool dirty[COUNT], dim_up = true;
static int64_t report_at, save_at, sleep_start, sleep_end;
static const char *TAG = "lamp";

// Chi lamp task thay doi cac bien nay, khong ghi tu callback RainMaker.
static bool automatic; // true: quyen bat hien tai thuoc AUTO, false: bat tay
static bool manual_off_block;
static int64_t manual_off_at, no_motion_at, pir_ready_at;
static bool pir_raw, pir_stable;
static int64_t pir_raw_at;
static float lux_raw = -1, lux_filtered = -1;
static float lux_samples[LUX_WINDOW];
static unsigned lux_count, lux_index;
static int64_t lux_valid_at;
typedef enum { LIGHT_UNKNOWN, LIGHT_BRIGHT, LIGHT_DARK } light_state_t;
static light_state_t light_state = LIGHT_UNKNOWN;

static void report(lamp_key_t key)
{
    (void)esp_rmaker_param_update(params[key],
        key == POWER || key == AUTO ? esp_rmaker_bool(state[key]) : esp_rmaker_int(state[key]));
    dirty[key] = true;
}
static void flush_reports(int64_t now)
{
    if (now < report_at) return;
    report_at = now + 500000;
    if (!esp_rmaker_is_mqtt_connected() || !esp_rmaker_mqtt_is_budget_available()) return;
    for (int k = 0; k < COUNT; ++k) {
        if (!dirty[k]) continue;
        esp_err_t err = esp_rmaker_param_update_and_report(params[k],
            k == POWER || k == AUTO ? esp_rmaker_bool(state[k]) : esp_rmaker_int(state[k]));
        if (err == ESP_OK) dirty[k] = false;
        else { report_at = now + 5000000; break; }
    }
}
static bool lux_is_fresh(int64_t now)
{
    return lux_count >= 3 && lux_filtered >= 0 && now - lux_valid_at <= LUX_STALE_US;
}
static const char *light_name(void)
{
    if (light_state == LIGHT_DARK) return "DARK";
    if (light_state == LIGHT_BRIGHT) return "BRIGHT";
    return "UNKNOWN";
}
static void update_lux(float value, int64_t now)
{
    lux_raw = value;
    if (!isfinite(value) || value < 0) {
        if (now - lux_valid_at > LUX_STALE_US) {
            lux_count = lux_index = 0;
            lux_filtered = -1;
            light_state = LIGHT_UNKNOWN;
        }
        return;
    }
    if (now - lux_valid_at > LUX_STALE_US) {
        lux_count = lux_index = 0;
        lux_filtered = -1;
        light_state = LIGHT_UNKNOWN;
    }
    lux_valid_at = now;
    lux_samples[lux_index] = value;
    lux_index = (lux_index + 1) % LUX_WINDOW;
    if (lux_count < LUX_WINDOW) ++lux_count;
    float sorted[LUX_WINDOW];
    for (unsigned i = 0; i < lux_count; ++i) sorted[i] = lux_samples[i];
    for (unsigned i = 1; i < lux_count; ++i) {
        float x = sorted[i];
        unsigned j = i;
        while (j && sorted[j - 1] > x) { sorted[j] = sorted[j - 1]; --j; }
        sorted[j] = x;
    }
    lux_filtered = sorted[lux_count / 2];
    if (lux_count < 3) return;

    // Mot nguong duy nhat: lux da loc < 5 la TOI; >= 5 la SANG.
    // Khong con hysteresis 10/13 hay nguong 0 duoc khoi phuc tu NVS.
    light_state_t wanted = lux_filtered < FIXED_DARK_LUX ? LIGHT_DARK : LIGHT_BRIGHT;
    if (wanted != light_state) {
        light_state = wanted;
        no_motion_at = pir_stable ? 0 : now;
        ESP_LOGI(TAG, "Ambient -> %s, filtered=%.2f lux", light_name(), (double)lux_filtered);
    }
}
static void update_pir(bool level, int64_t now)
{
    if (level != pir_raw) { pir_raw = level; pir_raw_at = now; }
    if (now < pir_ready_at) {
        pir_stable = false;
        no_motion_at = 0;
        return;
    }
    if (pir_stable != pir_raw && now - pir_raw_at >= PIR_DEBOUNCE_US) {
        pir_stable = pir_raw;
        ESP_LOGI(TAG, "PIR -> %s", pir_stable ? "HIGH (motion/hold)" : "LOW");
    }
    if (pir_stable) no_motion_at = 0;
    else if (!no_motion_at) no_motion_at = now;
}
static void set_power(bool on, const char *reason)
{
    if (state[POWER] == (int)on) return;
    state[POWER] = on;
    report(POWER);
    NIGHT_EVENT("Power=%d reason=%s", on, reason);
}
static void cancel_sleep(void)
{
    sleep_start = sleep_end = 0;
    if (state[SLEEP]) { state[SLEEP] = 0; report(SLEEP); }
}
static void manual_power(bool on, int64_t now)
{
    automatic = false;
    cancel_sleep();
    manual_off_block = !on;
    manual_off_at = now;
    // Bat tay trong toi van co du 10s truoc khi kiem tra timeout.
    no_motion_at = pir_stable ? 0 : now;
    set_power(on, on ? "manual_on" : "manual_off");
}
static void automatic_control(int64_t now)
{
    if (!state[AUTO] || sleep_end) return;
    if (now >= pir_ready_at && manual_off_block && !pir_stable &&
            now - manual_off_at >= MANUAL_OFF_GUARD_US) {
        manual_off_block = false;
        ESP_LOGI(TAG, "Manual OFF guard cleared; waiting for motion");
    }
    // Lux hong: khong tu bat va khong suy dien -1 lux thanh troi toi.
    bool fresh = lux_is_fresh(now);
    if (fresh && light_state == LIGHT_BRIGHT) {
        no_motion_at = pir_stable ? 0 : now;
        if (automatic && state[POWER]) {
            set_power(false, "daylight");
            automatic = false;
        }
        // Den bat tay duoc giu sang trong moi truong sang.
        return;
    }
    if (now < pir_ready_at) return;
    if (fresh && light_state == LIGHT_DARK && !state[POWER] &&
            pir_stable && !manual_off_block) {
        automatic = true;
        no_motion_at = 0;
        set_power(true, "dark_and_motion");
    }
    // Cam bien anh sang hong khi dang AUTO: van cho phep tat theo inactivity.
    // Den bat tay chi bi timeout khi da xac nhan toi va lux con hop le.
    bool may_timeout = automatic || (fresh && light_state == LIGHT_DARK);
    if (state[POWER] && may_timeout && !pir_stable && no_motion_at &&
            now - no_motion_at >= state[TIMEOUT] * SECOND_US) {
        set_power(false, "no_motion_timeout");
        automatic = false;
    }
}
static void apply(command_t cmd, int64_t now)
{
    if (cmd.key == DARK) {
        // Nguong co dinh, khong cho App hay lenh cu doi sang gia tri khac.
        state[DARK] = FIXED_DARK_LUX;
        report(DARK);
        return;
    }
    if (cmd.key == POWER) {
        manual_power(cmd.value != 0, now);
    } else {
        state[cmd.key] = cmd.value;
        report(cmd.key);
        if (cmd.key == AUTO) {
            manual_off_block = false;
            no_motion_at = pir_stable ? 0 : now;
            if (!cmd.value) automatic = false; // tat AUTO: giu den de dieu khien tay
        } else if (cmd.key == SLEEP) {
            automatic = false;
            manual_off_block = false;
            sleep_start = now;
            sleep_end = cmd.value ? now + cmd.value * 60LL * SECOND_US : 0;
            if (cmd.value) set_power(true, "bedtime_start");
            else no_motion_at = pir_stable ? 0 : now;
        } else if (cmd.key == TIMEOUT) {
            no_motion_at = pir_stable ? 0 : now;
        }
    }
    save_at = now + 3LL * SECOND_US;
}
static void touch_action(touch_event_t event, void *context)
{
    int64_t now = *(int64_t *)context;
    switch (event) {
    case TOUCH_SINGLE:
        if (!state[POWER]) apply((command_t){POWER, 1}, now);
        else {
            // Doi mau la thao tac tay: khong bi daylight ghi de ngay sau do.
            manual_power(true, now);
            apply((command_t){SCENE, 0}, now);
            apply((command_t){SATURATION, 90}, now);
            apply((command_t){HUE, (state[HUE] + 60) % 360}, now);
        }
        NIGHT_EVENT("Touch single");
        break;
    case TOUCH_DOUBLE:
        apply((command_t){POWER, 0}, now);
        NIGHT_EVENT("Touch double: off");
        break;
    case TOUCH_HOLD_START:
        apply((command_t){POWER, 1}, now);
        if (state[BRIGHTNESS] >= high[BRIGHTNESS]) dim_up = false;
        if (state[BRIGHTNESS] <= low[BRIGHTNESS]) dim_up = true;
        NIGHT_EVENT("Touch hold: %s", dim_up ? "brighten" : "dim");
        break;
    case TOUCH_HOLD_STEP: {
        int value = state[BRIGHTNESS] + (dim_up ? 1 : -1);
        if (value >= low[BRIGHTNESS] && value <= high[BRIGHTNESS])
            apply((command_t){BRIGHTNESS, value}, now);
        break;
    }
    case TOUCH_HOLD_END:
        dim_up = !dim_up;
        // Khong tat vi inactivity ngay luc vua chinh sang xong.
        no_motion_at = pir_stable ? 0 : now;
        NIGHT_EVENT("Touch release: brightness=%d", state[BRIGHTNESS]);
        break;
    }
}
esp_err_t lamp_write(const esp_rmaker_device_t *device, const esp_rmaker_param_t *param,
    esp_rmaker_param_val_t val, void *priv, esp_rmaker_write_ctx_t *ctx) {
    (void)device; (void)priv; (void)ctx;
    for (int k = 0; k < COUNT; ++k) {
        if (strcmp(esp_rmaker_param_get_name(param), names[k])) continue;
        if (k == DARK) return ESP_ERR_INVALID_ARG; // Read-only fixed threshold.
        bool boolean = k == POWER || k == AUTO;
        if (val.type != (boolean ? RMAKER_VAL_TYPE_BOOLEAN : RMAKER_VAL_TYPE_INTEGER)) return ESP_ERR_INVALID_ARG;
        int value = boolean ? val.val.b : val.val.i;
        if (value < low[k] || value > high[k]) return ESP_ERR_INVALID_ARG;
        command_t cmd = {.key = k, .value = value};
        return xQueueSend(queue, &cmd, 0) == pdTRUE ? ESP_OK : ESP_ERR_TIMEOUT;
    }
    return ESP_ERR_INVALID_ARG;
}
static void render(float brightness) {
    float h = state[HUE], s = state[SATURATION] / 100.0f;
    if (state[SCENE] == 1) { h = 30; s = .90f; }
    if (state[SCENE] == 2) { h = 220; s = .85f; }
    if (state[SCENE] == 3) { h = 25; s = .95f; brightness *= .75f + (esp_random() % 26) / 100.0f; }
    float c = brightness * s, x = c * (1 - fabsf(fmodf(h / 60, 2) - 1)), m = brightness - c;
    float r = 0, g = 0, b = 0;
    if (h < 60) { r=c; g=x; } else if (h < 120) { r=x; g=c; }
    else if (h < 180) { g=c; b=x; } else if (h < 240) { g=x; b=c; }
    else if (h < 300) { r=x; b=c; } else { r=c; b=x; }
    hardware_rgb(lroundf((r+m)*255), lroundf((g+m)*255), lroundf((b+m)*255));
}
static void log_sensors(int64_t now)
{
    int warmup = now < pir_ready_at ? (int)((pir_ready_at - now + SECOND_US - 1) / SECOND_US) : 0;
    int remaining = -1;
    if (state[AUTO] && !sleep_end && state[POWER] && !pir_stable && no_motion_at &&
            (automatic || (lux_is_fresh(now) && light_state == LIGHT_DARK))) {
        int64_t left = state[TIMEOUT] * SECOND_US - (now - no_motion_at);
        remaining = left > 0 ? (int)((left + SECOND_US - 1) / SECOND_US) : 0;
    }
    ESP_LOGI("BH1750", "raw=%.2f lux filtered=%.2f lux valid=%d ambient=%s dark<%d bright>=%.1f",
             (double)lux_raw, (double)lux_filtered, lux_is_fresh(now), light_name(),
             FIXED_DARK_LUX, (double)FIXED_DARK_LUX);
    ESP_LOGI("PIR", "raw=%d stable=%d warmup=%ds | Auto=%d Power=%d owner=%s block=%d off_in=%ds",
             pir_raw, pir_stable, warmup, state[AUTO], state[POWER],
             automatic ? "AUTO" : "MANUAL", manual_off_block, remaining);
}
static void save_settings(int64_t now)
{
    if (!save_at || now < save_at) return;
    int saved[COUNT];
    memcpy(saved, state, sizeof(saved));
    saved[POWER] = saved[SLEEP] = 0; // khong tu sang lai sau khi reset
    esp_err_t err = nvs_set_blob(storage, SETTINGS_KEY, saved, sizeof(saved));
    if (err == ESP_OK) err = nvs_commit(storage);
    if (err == ESP_OK) save_at = 0;
    else {
        ESP_LOGW(TAG, "Save failed: %s; retry in 10s", esp_err_to_name(err));
        save_at = now + 10LL * SECOND_US;
    }
}
static void task(void *arg)
{
    (void)arg;
    touch_input_t touch = {0};
    int64_t sensor_at = 0, diagnostic_at = 0, sensor_log_at = 0;
    int64_t previous_at = esp_timer_get_time();
    float brightness = 0;
    while (true) {
        int64_t now = esp_timer_get_time();
        // Read GPIO before processing manual commands, so override sees current PIR state.
        update_pir(hardware_motion(), now);
        command_t cmd;
        for (int i = 0; i < 16 && xQueueReceive(queue, &cmd, 0); ++i) apply(cmd, now);
        touch_input_update(&touch, hardware_touch(), now, touch_action, &now);
        if (now - sensor_at >= SENSOR_PERIOD_US) {
            sensor_at = now;
            update_lux(hardware_lux(), now);
        }
        if (sleep_end && now >= sleep_end) {
            manual_power(false, now); // cancels timer and guards against instant PIR re-on
            NIGHT_EVENT("Bedtime completed");
        }
        if (touch_input_busy(&touch) && state[POWER]) {
            no_motion_at = pir_stable ? 0 : now;
        }
        automatic_control(now);
        float target = state[POWER] ? state[BRIGHTNESS] / 100.0f : 0;
        if (sleep_end) {
            target *= (float)(sleep_end - now) / (float)(sleep_end - sleep_start);
        }
        float dt = fminf((now - previous_at) / (float)SECOND_US, .2f);
        previous_at = now;
        // Fade in/out, without delay() blocking sensor processing.
        float step = dt * .5f;
        if (fabsf(target - brightness) <= step) brightness = target;
        else brightness += target > brightness ? step : -step;
        render(brightness * LED_OUTPUT_SCALE);
        save_settings(now);
        flush_reports(now);
        if (now - sensor_log_at >= SENSOR_LOG_PERIOD_US) {
            sensor_log_at = now;
            log_sensors(now);
        }
        if (now - diagnostic_at >= 60LL * SECOND_US) {
            diagnostic_at = now;
            night_diagnostics_sample(state[POWER], state[BRIGHTNESS], pir_stable,
                                     lux_is_fresh(now) ? lux_filtered : -1);
        }
        vTaskDelay(pdMS_TO_TICKS(touch_input_busy(&touch) ? 20 : 50));
    }
}
void lamp_init(esp_rmaker_device_t *device)
{
    hardware_init();
    pir_ready_at = esp_timer_get_time() + PIR_WARMUP_US;
    ESP_ERROR_CHECK(nvs_open("night_light", NVS_READWRITE, &storage));
    int saved[COUNT];
    size_t len = sizeof(saved);
    bool old_settings = false;
    esp_err_t loaded = nvs_get_blob(storage, SETTINGS_KEY, saved, &len);
    if (loaded == ESP_ERR_NVS_NOT_FOUND) {
        old_settings = true;
        len = sizeof(saved);
        loaded = nvs_get_blob(storage, "settings_lux", saved, &len);
        if (loaded == ESP_ERR_NVS_NOT_FOUND) {
            len = sizeof(saved);
            loaded = nvs_get_blob(storage, "settings", saved, &len);
        }
    }
    if (loaded == ESP_OK && len == sizeof(saved)) {
        for (int k = 1; k < COUNT; ++k) {
            if (k == DARK || (old_settings && k == TIMEOUT)) continue;
            if (saved[k] >= low[k] && saved[k] <= high[k]) state[k] = saved[k];
        }
    }
    // Lan dau nang cap: bo Timeout 15/60s cu, dat 10s. Sau do App duoc phep doi va luu.
    if (old_settings) {
        state[TIMEOUT] = DEFAULT_TIMEOUT_S;
        save_at = esp_timer_get_time() + 3LL * SECOND_US;
    }
    state[DARK] = FIXED_DARK_LUX; // Ghi de nguong cu 0/10 trong NVS.
    state[POWER] = state[SLEEP] = 0;
    dim_up = state[BRIGHTNESS] < high[BRIGHTNESS];
    queue = xQueueCreate(16, sizeof(command_t));
    assert(queue);
    for (int k = 0; k < COUNT; ++k) {
        bool boolean = k == POWER || k == AUTO;
        const char *type = k == POWER ? ESP_RMAKER_PARAM_POWER :
            k == BRIGHTNESS ? ESP_RMAKER_PARAM_BRIGHTNESS :
            k == HUE ? ESP_RMAKER_PARAM_HUE :
            k == SATURATION ? ESP_RMAKER_PARAM_SATURATION : NULL;
        params[k] = esp_rmaker_param_create(names[k], type,
            boolean ? esp_rmaker_bool(state[k]) : esp_rmaker_int(state[k]),
            k == DARK ? PROP_FLAG_READ : (PROP_FLAG_READ | PROP_FLAG_WRITE));
        assert(params[k]);
        if (k != DARK) {
            ESP_ERROR_CHECK(esp_rmaker_param_add_ui_type(params[k],
                boolean ? ESP_RMAKER_UI_TOGGLE : ESP_RMAKER_UI_SLIDER));
            if (!boolean) ESP_ERROR_CHECK(esp_rmaker_param_add_bounds(params[k],
                esp_rmaker_int(low[k]), esp_rmaker_int(high[k]), esp_rmaker_int(1)));
        }
        ESP_ERROR_CHECK(esp_rmaker_device_add_param(device, params[k]));
    }
    ESP_ERROR_CHECK(esp_rmaker_device_assign_primary_param(device, params[POWER]));
    ESP_ERROR_CHECK(esp_rmaker_device_add_cb(device, lamp_write, NULL));
    for (int k = 0; k < COUNT; ++k) dirty[k] = true;
    ESP_LOGI(TAG, "Auto=%d timeout=%ds threshold=%d lux; PIR warmup=60s; sensor log=1s",
             state[AUTO], state[TIMEOUT], state[DARK]);
    ESP_LOGI(TAG, "Touch: single on/color, double off, hold brightness up/down");
    BaseType_t started = xTaskCreate(task, "lamp", 6144, NULL, 5, NULL);
    ESP_ERROR_CHECK(started == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}
