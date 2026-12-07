#pragma once
#include <stdint.h>
#include "esp_err.h"
esp_err_t night_pm_init(void);
// These counters measure actual automatic light-sleep exits when callbacks are enabled.
void night_pm_snapshot(uint32_t *count, uint64_t *microseconds);
void night_pm_dump(void);
