#pragma once
#include "FreeRTOS.h"
typedef struct {
  int unused;
} StaticSemaphore_t;
static inline SemaphoreHandle_t
xSemaphoreCreateMutexStatic(StaticSemaphore_t *buf) {
  return buf;
}
static inline SemaphoreHandle_t xSemaphoreCreateMutex(void) {
  return (void *)1;
}
static inline int xSemaphoreTake(SemaphoreHandle_t s, TickType_t t) {
  (void)s;
  (void)t;
  return 1;
}
static inline int xSemaphoreGive(SemaphoreHandle_t s) {
  (void)s;
  return 1;
}
