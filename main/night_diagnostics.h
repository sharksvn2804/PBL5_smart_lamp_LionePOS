#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <inttypes.h>
#include "esp_err.h"
#include "esp_log.h"
#include "esp_diagnostics.h"

// Uses the existing RainMaker MQTT connection; do not also call another Insights init.
esp_err_t night_diagnostics_init(void);
void night_diagnostics_sample(bool power, int brightness, bool motion, float lux);
esp_err_t night_ota_check_layout(void);
#define NIGHT_EVENT(format, ...) ESP_DIAG_EVENT("night_light", format, ##__VA_ARGS__)
