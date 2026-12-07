#pragma once
#include <stdbool.h>
#include <sys/time.h>
#define SNTP_OPMODE_POLL 0
#define ESP_SNTP_OPMODE_POLL 0
typedef void (*sntp_sync_time_cb_t)(struct timeval *);
static inline bool esp_sntp_enabled(void) { return false; }
static inline void esp_sntp_init(void) {}
static inline void esp_sntp_stop(void) {}
static inline void esp_sntp_setoperatingmode(int m) { (void)m; }
static inline void esp_sntp_setservername(int i, const char *s) { (void)i; (void)s; }
static inline void sntp_set_time_sync_notification_cb(sntp_sync_time_cb_t cb) { (void)cb; }
static inline void esp_sntp_set_time_sync_notification_cb(sntp_sync_time_cb_t cb) { (void)cb; }
