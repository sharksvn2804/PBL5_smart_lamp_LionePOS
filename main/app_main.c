#include <assert.h>
#include "lamp.h"
#include "app_wifi.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_rmaker_core.h"
#include "esp_rmaker_standard_types.h"
#include "esp_rmaker_schedule.h"
#include "esp_log.h"
#include "night_pm.h"
#include "night_diagnostics.h"

void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    // Preserve the project's existing provisioning implementation.
    app_wifi_init();
    esp_rmaker_config_t cfg = {.enable_time_sync = true};
    esp_rmaker_node_t *node = esp_rmaker_node_init(&cfg, "PBL5 Night Light", "Lightbulb");
    assert(node);
    ESP_ERROR_CHECK(night_diagnostics_init());
    ESP_ERROR_CHECK(night_pm_init());
    esp_rmaker_device_t *device = esp_rmaker_device_create(
        "Night Light", ESP_RMAKER_DEVICE_LIGHTBULB, NULL);
    assert(device);
    ESP_ERROR_CHECK(esp_rmaker_node_add_device(node, device));
    lamp_init(device);
    ESP_ERROR_CHECK(esp_rmaker_timezone_service_enable());
    ESP_ERROR_CHECK(esp_rmaker_schedule_enable());
    ESP_ERROR_CHECK(night_ota_check_layout());
    ESP_ERROR_CHECK(esp_rmaker_ota_enable_default());
    ESP_ERROR_CHECK(esp_rmaker_start());
    // Local control remains available while the provisioning call waits.
    ESP_ERROR_CHECK(app_wifi_start(POP_TYPE_RANDOM));
}
