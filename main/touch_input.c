#include "touch_input.h"
#define DEBOUNCE_US 40000LL
#define DOUBLE_US 500000LL
#define HOLD_US 700000LL
#define STEP_US 80000LL
#define STARTUP_US 1000000LL

void touch_input_update(touch_input_t *s, bool raw, int64_t now,
                        touch_callback_t emit, void *ctx)
{
    // Wait for sensor calibration and a released pad before accepting gestures.
    if (!s->armed) {
        if (raw != s->raw) { s->raw = raw; s->raw_at = now; }
        if (now >= STARTUP_US && !raw && now - s->raw_at >= DEBOUNCE_US) {
            s->armed = true;
        }
        return;
    }
    // Expire an earlier single before accepting a clearly late second touch.
    // Do not expire it during the debounce of a second touch begun in time.
    if (s->pending && !s->stable && now - s->released_at > DOUBLE_US &&
            !(s->raw && s->raw_at - s->released_at <= DOUBLE_US)) {
        s->pending = false;
        emit(TOUCH_SINGLE, ctx);
    }
    if (raw != s->raw) { s->raw = raw; s->raw_at = now; }
    if (s->raw != s->stable && now - s->raw_at >= DEBOUNCE_US) {
        s->stable = s->raw;
        if (s->stable) {
            s->pressed_at = now;
            s->holding = false;
        } else if (s->holding) {
            s->holding = false;
            s->pending = false;
            emit(TOUCH_HOLD_END, ctx);
        } else if (s->pending) {
            s->pending = false;
            emit(TOUCH_DOUBLE, ctx);
        } else {
            s->pending = true;
            s->released_at = now;
        }
    }
    if (s->stable && !s->holding && now - s->pressed_at >= HOLD_US) {
        s->holding = true;
        s->pending = false; // a hold is never also a click
        s->step_at = now;
        emit(TOUCH_HOLD_START, ctx);
    }
    if (s->stable && s->holding && now - s->step_at >= STEP_US) {
        s->step_at = now;
        emit(TOUCH_HOLD_STEP, ctx);
    }
}
bool touch_input_busy(const touch_input_t *s)
{
    return s->raw || s->stable || s->pending;
}
