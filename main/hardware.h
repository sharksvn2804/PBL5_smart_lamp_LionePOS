#pragma once
#include <stdbool.h>
#include <stdint.h>
// External LEDs; GPIO8 onboard LED is deliberately unused.
#define LED_GPIO 7
#define LED_COUNT 24
#define PIR_GPIO 4
#define TOUCH_GPIO 5
#define LIGHT_SDA_GPIO 0
#define LIGHT_SCL_GPIO 1
#define LIGHT_I2C_ADDRESS 0x23 // BH1750 ADDR tied to GND
void hardware_init(void);
bool hardware_motion(void);
bool hardware_touch(void);
float hardware_lux(void); // illuminance in lux; -1 on failure or while warming up
void hardware_rgb(uint8_t r, uint8_t g, uint8_t b);
