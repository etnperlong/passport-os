// Host preview of the Home screen: compiles the production app_home.cc with
// the real LVGL software renderer, project fonts, theme, profile, weather and
// clock modules, then writes one 240x320 PPM. Build and run it with
// tools/home_preview.sh; weather JSON comes from $HOME_PREVIEW_DATA.
// Usage: home-preview <out.ppm> <theme 0..4> [detail_mode 0..4]
// Optional: HOME_PREVIEW_NAME / HOME_PREVIEW_BIO override the sample profile.
#include "apps/home/app_home.cc"

#include <vector>

// Not part of the rendered path: upload server and app switching.
void home_upload_stop(void) {}
bool home_upload_active(void) { return false; }
const char *home_upload_url(void) { return ""; }
void app_registry_switch_to(passport_app_id_t) {}

namespace {

uint16_t s_fb[240 * 320];

void flush(lv_display_t *disp, const lv_area_t *a, uint8_t *px) {
  const uint16_t *src = reinterpret_cast<const uint16_t *>(px);
  for (int y = a->y1; y <= a->y2; ++y)
    for (int x = a->x1; x <= a->x2; ++x)
      s_fb[y * 240 + x] = *src++;
  lv_display_flush_ready(disp);
}

const char *env_or(const char *name, const char *fallback) {
  const char *value = std::getenv(name);
  return value && value[0] ? value : fallback;
}

} // namespace

int main(int argc, char **argv) {
  if (argc < 3) {
    std::fprintf(stderr, "usage: %s <out.ppm> <theme 0..4> [detail_mode]\n",
                 argv[0]);
    return 2;
  }
  ui_theme_set(static_cast<ui_theme_t>(std::atoi(argv[2])));

  lv_init();
  static uint32_t ms;
  lv_tick_set_cb([] { return ms += 10; });
  lv_display_t *disp = lv_display_create(240, 320);
  lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
  static std::vector<uint8_t> buf(240 * 320 * 2);
  lv_display_set_buffers(disp, buf.data(), nullptr, buf.size(),
                         LV_DISPLAY_RENDER_MODE_FULL);
  lv_display_set_flush_cb(disp, flush);

  // The profile the phone page saves for a UK custom city.
  home_profile_t prof = {};
  home_profile_get(&prof);
  std::snprintf(prof.name, sizeof(prof.name), "%s",
                env_or("HOME_PREVIEW_NAME", "Evans Smith"));
  std::snprintf(prof.signature, sizeof(prof.signature), "%s",
                env_or("HOME_PREVIEW_BIO", "Tea, code and the Thames"));
  std::snprintf(prof.city, sizeof(prof.city), "London");
  std::snprintf(prof.lat, sizeof(prof.lat), "51.5074");
  std::snprintf(prof.lon, sizeof(prof.lon), "-0.1278");
  std::snprintf(prof.country_code, sizeof(prof.country_code), "GB");
  if (home_profile_set_text(&prof) != ESP_OK) {
    std::fprintf(stderr, "profile rejected by home_profile_set_text\n");
    return 1;
  }
  home_profile_get(&prof);

  // Real clock and weather code; the HTTP mock serves the fixture JSON.
  time_sync_set_epoch(static_cast<int64_t>(std::time(nullptr)));
  home_weather_init();
  home_weather_allow_requests();
  if (home_weather_refresh(prof.lat, prof.lon) != ESP_OK ||
      home_air_quality_refresh(prof.lat, prof.lon) != ESP_OK) {
    std::fprintf(stderr, "weather fixture rejected by home_weather.c\n");
    return 1;
  }

  // The UI part of home_start(), without the worker task.
  s_home_active.store(true);
  s_ui_alive.store(true);
  s_detail_mode = argc > 3 ? static_cast<uint8_t>(std::atoi(argv[3])) : 0;
  create_ui();
  apply_profile(&prof);
  apply_avatar(false);
  update_clock_labels();
  update_battery_label();
  update_wind_line();
  update_footer_label();
  lv_screen_load(s_screen);
  lv_refr_now(disp);

  FILE *f = std::fopen(argv[1], "wb");
  if (!f)
    return 1;
  std::fprintf(f, "P6\n240 320\n255\n");
  for (uint16_t p : s_fb) {
    const uint8_t rgb[3] = {uint8_t((p >> 11) << 3 | (p >> 13)),
                            uint8_t(((p >> 5) & 63) << 2 | ((p >> 9) & 3)),
                            uint8_t((p & 31) << 3 | ((p >> 2) & 7))};
    std::fwrite(rgb, 1, 3, f);
  }
  std::fclose(f);
  return 0;
}
