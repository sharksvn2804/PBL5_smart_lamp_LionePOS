idf_component_register(
    SRCS
        "app_main.c"
        "lamp.c"
        "hardware.c"
        "touch_input.c"
        "night_pm.c"
        "night_diagnostics.c"

    INCLUDE_DIRS "."

    REQUIRES
        app_wifi
        esp_rainmaker
        nvs_flash
        esp_driver_i2c
        esp_driver_gpio
        esp_timer
        led_strip
        esp_pm
        esp_insights
        esp_diagnostics
        esp_event
        esp_wifi
        app_update
)