#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef void *esp_lcd_panel_handle_t;
typedef void *esp_lcd_panel_io_handle_t;
#ifdef __cplusplus
extern "C" {
#endif
bool bsp_lvgl_lock(int timeout_ms);
void bsp_lvgl_unlock(void);
static inline esp_lcd_panel_handle_t bsp_display_panel(void) { return 0; }
static inline esp_lcd_panel_io_handle_t bsp_display_io(void) { return 0; }
#ifdef __cplusplus
}
#endif
