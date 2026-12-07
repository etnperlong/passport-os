#pragma once
#include <stdbool.h>
static inline int bsp_battery_soc(void) { return 97; }
static inline int bsp_battery_mv(void) { return 4145; }
static inline bool bsp_battery_charging(void) { return false; }
