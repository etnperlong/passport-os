#pragma once
#include "FreeRTOS.h"
#ifdef __cplusplus
extern "C" {
#endif
void vTaskDelay(TickType_t);
static inline BaseType_t xTaskCreate(void (*f)(void *), const char *n, unsigned s, void *a, int p, TaskHandle_t *h) { (void)f;(void)n;(void)s;(void)a;(void)p;(void)h; return 0; }
static inline void vTaskDelete(TaskHandle_t h) { (void)h; }
#ifdef __cplusplus
}
#endif
