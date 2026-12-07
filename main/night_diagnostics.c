// RainMaker MQTT transport pattern adapted from Espressif's CC0 app_insights example:
// https://github.com/espressif/esp-rainmaker/tree/master/examples/common/rmaker_app_insights
#include "night_diagnostics.h"
#include <stdio.h>
#include <string.h>
#include "sdkconfig.h"
#include "esp_event.h"
#include "esp_insights.h"
#include "esp_rmaker_core.h"
#include "esp_rmaker_mqtt.h"
#include "esp_rmaker_common_events.h"
#include "esp_rmaker_ota.h"
#include "esp_wifi.h"
#include "esp_system.h"
#include "esp_partition.h"
#include "esp_ota_ops.h"
#include "night_pm.h"

#if !CONFIG_ESP_INSIGHTS_ENABLED
#error "Enable CONFIG_ESP_INSIGHTS_ENABLED in sdkconfig/menuconfig"
#endif
#if !CONFIG_ESP_INSIGHTS_TRANSPORT_MQTT
#error "Select CONFIG_ESP_INSIGHTS_TRANSPORT_MQTT for RainMaker diagnostics"
#endif

static int send_data(void *payload, size_t len)
{
    if (!payload || !len || !esp_rmaker_is_mqtt_connected() ||
            !esp_rmaker_mqtt_is_budget_available()) return -1;
    char topic[128];
    int msg_id = -1;
    esp_rmaker_create_mqtt_topic(topic, sizeof(topic),
                                "diagnostics/from-node", "insights_message_delivery");
    esp_err_t err = esp_rmaker_mqtt_publish(topic, payload, len, RMAKER_MQTT_QOS1, &msg_id);
    return err == ESP_OK ? msg_id : -1;
}
static void mqtt_event(void *arg, esp_event_base_t base, int32_t id, void *event_data)
{
    (void)arg;
    if (base == RMAKER_COMMON_EVENT && id == RMAKER_MQTT_EVENT_PUBLISHED && event_data) {
        esp_insights_transport_event_data_t data = {.msg_id = *(int *)event_data};
        // Never block the shared event loop while posting to that same loop.
        esp_err_t err = esp_event_post(INSIGHTS_EVENT, INSIGHTS_EVENT_TRANSPORT_SEND_SUCCESS,
                                      &data, sizeof(data), 0);
        if (err != ESP_OK) ESP_LOGW("night_diag", "Diagnostics ACK event dropped: %s", esp_err_to_name(err));
    }
}
static void network_event(void *arg, esp_event_base_t base, int32_t id, void *event_data)
{
    (void)arg;
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        // Modem sleep lets Wi-Fi cooperate with automatic light-sleep.
        esp_err_t err = esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
        NIGHT_EVENT("Wi-Fi connected; modem power-save result=%s", esp_err_to_name(err));
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *event = event_data;
        ESP_LOGW("night_diag", "Wi-Fi disconnected, reason=%d", event ? event->reason : -1);
    }
}
static void ota_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg; (void)base; (void)data;
    // Numeric event avoids logging OTA URLs, tokens or other credentials.
    NIGHT_EVENT("OTA event=%" PRId32, id);
    if (id == RMAKER_OTA_EVENT_FAILED || id == RMAKER_OTA_EVENT_REJECTED) {
        ESP_LOGW("night_diag", "OTA failed or rejected; inspect RainMaker OTA logs");
    }
}
esp_err_t night_diagnostics_init(void)
{
    const char *node_id = esp_rmaker_get_node_id();
    if (!node_id) return ESP_ERR_INVALID_STATE;
    esp_insights_transport_config_t transport = {.callbacks.data_send = send_data};
    esp_err_t err = esp_insights_transport_register(&transport);
    if (err != ESP_OK) return err;
    esp_insights_config_t config = {
        .log_type = ESP_DIAG_LOG_TYPE_ERROR | ESP_DIAG_LOG_TYPE_WARNING | ESP_DIAG_LOG_TYPE_EVENT,
        .node_id = node_id,
    };
    err = esp_insights_enable(&config);
    if (err != ESP_OK) return err;
    ESP_ERROR_CHECK(esp_event_handler_register(RMAKER_COMMON_EVENT, RMAKER_MQTT_EVENT_PUBLISHED,
                                              mqtt_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED,
                                              network_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, network_event, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(RMAKER_OTA_EVENT, ESP_EVENT_ANY_ID, ota_event, NULL));
    NIGHT_EVENT("Boot; reset_reason=%d", (int)esp_reset_reason());
    return ESP_OK;
}
void night_diagnostics_sample(bool power, int brightness, bool motion, float lux)
{
    // Once per minute from lamp task. Standard Insights heap/Wi-Fi collectors
    // supply the dashboard's built-in metrics; this is an application event.
    NIGHT_EVENT("Power=%d brightness=%d motion=%d lux=%.1f",
                power, brightness, motion, (double)lux);
    uint32_t count;
    uint64_t duration;
    night_pm_snapshot(&count, &duration);
#if CONFIG_PM_LIGHT_SLEEP_CALLBACKS
    NIGHT_EVENT("Actual sleep exits=%" PRIu32 " total_us=%" PRIu64, count, duration);
#endif
    night_pm_dump();
}
esp_err_t night_ota_check_layout(void)
{
    const esp_partition_t *data = esp_partition_find_first(
        ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_OTA, NULL);
    const esp_partition_t *slot0 = esp_partition_find_first(
        ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, NULL);
    const esp_partition_t *slot1 = esp_partition_find_first(
        ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, NULL);
    if (!data || !slot0 || !slot1 || data->size < 0x2000) {
        ESP_LOGE("night_ota", "Need otadata >= 0x2000 plus ota_0 and ota_1 app partitions");
        return ESP_ERR_NOT_FOUND;
    }
    ESP_LOGI("night_ota", "OTA slots: %s=%" PRIu32 " bytes, %s=%" PRIu32 " bytes",
             slot0->label, slot0->size, slot1->label, slot1->size);
    return ESP_OK;
}
