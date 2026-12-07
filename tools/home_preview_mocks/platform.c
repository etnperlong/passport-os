// C-side platform for tools/home_preview.sh: in-memory NVS, an HTTP client
// serving Open-Meteo JSON from $HOME_PREVIEW_DATA, no storage partition,
// wall-clock time and a no-op display lock.
#include "esp_http_client.h"
#include "esp_partition.h"
#include "esp_spiffs.h"
#include "nvs.h"
#include "nvs_settings.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
  char key[20], text[160];
  int value;
  bool used;
} Slot;
static Slot slots[64];

static Slot *slot(const char *key, bool create) {
  for (int i = 0; i < 64; i++)
    if (slots[i].used && !strcmp(slots[i].key, key))
      return &slots[i];
  if (create)
    for (int i = 0; i < 64; i++)
      if (!slots[i].used) {
        slots[i].used = true;
        snprintf(slots[i].key, sizeof(slots[i].key), "%s", key);
        return &slots[i];
      }
  return NULL;
}

esp_err_t nvs_open(const char *name, int mode, nvs_handle_t *h) {
  (void)name;
  *h = mode;
  return ESP_OK;
}
void nvs_close(nvs_handle_t h) { (void)h; }
esp_err_t nvs_commit(nvs_handle_t h) {
  (void)h;
  return ESP_OK;
}
esp_err_t nvs_erase_key(nvs_handle_t h, const char *key) {
  (void)h;
  Slot *s = slot(key, false);
  if (s)
    s->used = false;
  return ESP_OK;
}
esp_err_t nvs_get_str(nvs_handle_t h, const char *key, char *out, size_t *n) {
  (void)h;
  Slot *s = slot(key, false);
  if (!s)
    return ESP_ERR_NVS_NOT_FOUND;
  const size_t need = strlen(s->text) + 1;
  if (!out) {
    *n = need;
    return ESP_OK;
  }
  if (*n < need)
    return ESP_ERR_INVALID_SIZE;
  memcpy(out, s->text, need);
  *n = need;
  return ESP_OK;
}
esp_err_t nvs_set_str(nvs_handle_t h, const char *key, const char *value) {
  (void)h;
  snprintf(slot(key, true)->text, sizeof(slots[0].text), "%s", value);
  return ESP_OK;
}
#define NVS_NUMBER(type, suffix)                                               \
  esp_err_t nvs_get_##suffix(nvs_handle_t h, const char *key, type *out) {     \
    (void)h;                                                                   \
    Slot *s = slot(key, false);                                                \
    if (!s)                                                                    \
      return ESP_ERR_NVS_NOT_FOUND;                                            \
    *out = (type)s->value;                                                     \
    return ESP_OK;                                                             \
  }                                                                            \
  esp_err_t nvs_set_##suffix(nvs_handle_t h, const char *key, type value) {    \
    (void)h;                                                                   \
    slot(key, true)->value = value;                                            \
    return ESP_OK;                                                             \
  }
NVS_NUMBER(int16_t, i16)
NVS_NUMBER(uint8_t, u8)
NVS_NUMBER(uint16_t, u16)
NVS_NUMBER(uint32_t, u32)

esp_err_t esp_vfs_spiffs_register(const esp_vfs_spiffs_conf_t *c) {
  (void)c;
  return ESP_FAIL;
}
const esp_partition_t *esp_partition_find_first(int type, int subtype,
                                                const char *label) {
  (void)type;
  (void)subtype;
  (void)label;
  return NULL;
}
esp_err_t esp_partition_read(const esp_partition_t *p, size_t offset, void *out,
                             size_t size) {
  (void)p;
  (void)offset;
  (void)out;
  (void)size;
  return ESP_FAIL;
}
esp_err_t esp_spiffs_info(const char *label, size_t *total, size_t *used) {
  (void)label;
  *total = 2 << 20;
  *used = 0;
  return ESP_OK;
}
esp_err_t esp_crt_bundle_attach(void *p) {
  (void)p;
  return ESP_OK;
}

int64_t esp_timer_get_time(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}
void vTaskDelay(unsigned ticks) { (void)ticks; }

// Each request gets the whole fixture body in one ON_DATA event.
static const char *fixture(const char *name) {
  static char bodies[2][4096];
  static int next;
  char path[512];
  const char *dir = getenv("HOME_PREVIEW_DATA");
  snprintf(path, sizeof(path), "%s/%s", dir ? dir : ".", name);
  FILE *f = fopen(path, "rb");
  if (!f) {
    fprintf(stderr, "missing %s\n", path);
    exit(1);
  }
  char *body = bodies[next++ & 1];
  const size_t n = fread(body, 1, sizeof(bodies[0]) - 1, f);
  fclose(f);
  body[n] = 0;
  char *newline = strchr(body, '\n');
  if (newline)
    *newline = 0;
  return body;
}

struct TestHttp {
  esp_http_client_config_t config;
  const char *body;
  bool done;
};
esp_http_client_handle_t
esp_http_client_init(const esp_http_client_config_t *c) {
  struct TestHttp *h = calloc(1, sizeof(*h));
  h->config = *c;
  h->body =
      fixture(strstr(c->url, "/v1/air-quality") ? "air.json" : "weather.json");
  return h;
}
esp_err_t esp_http_client_perform(esp_http_client_handle_t h) {
  esp_http_client_event_t connected = {HTTP_EVENT_ON_CONNECTED, NULL, 0,
                                       h->config.user_data, h};
  h->config.event_handler(&connected);
  esp_http_client_event_t data = {HTTP_EVENT_ON_DATA, (void *)h->body,
                                  (int)strlen(h->body), h->config.user_data, h};
  h->done = true;
  return h->config.event_handler(&data);
}
esp_err_t esp_http_client_set_timeout_ms(esp_http_client_handle_t h, int t) {
  (void)h;
  (void)t;
  return ESP_OK;
}
int esp_http_client_get_status_code(esp_http_client_handle_t h) {
  (void)h;
  return 200;
}
bool esp_http_client_is_complete_data_received(esp_http_client_handle_t h) {
  return h->done;
}
esp_err_t esp_http_client_cleanup(esp_http_client_handle_t h) {
  free(h);
  return ESP_OK;
}

// Time zone settings start at the device default (UTC+8) until weather sets it.
static int16_t s_tz_min = 480;
esp_err_t nvs_settings_get_tz_min(int16_t *m) {
  *m = s_tz_min;
  return ESP_OK;
}
esp_err_t nvs_settings_set_tz_min(int16_t m) {
  s_tz_min = m;
  return ESP_OK;
}
esp_err_t nvs_settings_get_tz_hour(int8_t *h) {
  *h = 8;
  return ESP_OK;
}
esp_err_t nvs_settings_set_tz_hour(int8_t h) {
  (void)h;
  return ESP_OK;
}

bool bsp_lvgl_lock(int timeout_ms) {
  (void)timeout_ms;
  return true;
}
void bsp_lvgl_unlock(void) {}
