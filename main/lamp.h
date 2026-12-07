#pragma once
#include "esp_rmaker_core.h"
void lamp_init(esp_rmaker_device_t *device);
esp_err_t lamp_write(const esp_rmaker_device_t *device, const esp_rmaker_param_t *param,
    esp_rmaker_param_val_t val, void *priv, esp_rmaker_write_ctx_t *ctx);
