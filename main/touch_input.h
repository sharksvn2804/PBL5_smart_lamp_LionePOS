#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    TOUCH_SINGLE, TOUCH_DOUBLE, TOUCH_HOLD_START,
    TOUCH_HOLD_STEP, TOUCH_HOLD_END
} touch_event_t;
typedef void (*touch_callback_t)(touch_event_t event, void *context);
typedef struct {
    bool armed, raw, stable, holding, pending;
    int64_t raw_at, pressed_at, released_at, step_at;
} touch_input_t;

// Feed a momentary, active-HIGH TTP223 signal; timestamps are microseconds.
void touch_input_update(touch_input_t *input, bool raw, int64_t now,
                        touch_callback_t callback, void *context);
bool touch_input_busy(const touch_input_t *input);
