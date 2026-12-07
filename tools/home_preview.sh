#!/usr/bin/env bash
# Render the Home screen with the project's own LVGL, fonts and Home code.
#   bash tools/home_preview.sh [out_dir] [--live]
# Writes home_classic_2x.png (classic theme, 2x) and home_themes.png (all five
# themes plus a long name/bio sample) to out_dir (default output/home-preview).
# Weather defaults to the London fixture in tools/home_preview_mocks; --live
# downloads current London weather and PM2.5 from Open-Meteo for this run.
# Needs managed_components from a firmware build. LVGL is compiled once into
# /tmp/passport-lvgl-home and reused.
set -euo pipefail
cd "$(dirname "$0")/.."
out=output/home-preview
live=0
for arg in "$@"; do
    case "$arg" in
        --live) live=1 ;;
        *) out="$arg" ;;
    esac
done
lib=/tmp/passport-lvgl-home
lvgl=managed_components/lvgl__lvgl
mocks=tools/home_preview_mocks
[ -d "$lvgl/src" ] || { echo "Missing $lvgl: run a firmware build first." >&2; exit 1; }
mkdir -p "$out" "$lib/obj" "$lib/home"

data="$mocks"
if [ "$live" = 1 ]; then
    data="$(mktemp -d)"
    trap 'rm -rf -- "$data"' EXIT
    query='latitude=51.5074&longitude=-0.1278'
    curl -fsS -o "$data/weather.json" "https://api.open-meteo.com/v1/forecast?$query&current=temperature_2m,weather_code,relative_humidity_2m,wind_speed_10m,wind_direction_10m&models=ukmo_seamless&timezone=auto"
    curl -fsS -o "$data/air.json" "https://air-quality-api.open-meteo.com/v1/air-quality?$query&current=pm2_5&timezone=auto"
fi

# Host LVGL with the firmware's font and decoder options (sdkconfig.defaults).
if [ ! -f "$lib/lv_conf.h" ]; then
    sed -e 's/^#if 0 .*Set this to "1" to enable content.*/#if 1/' \
        -e 's/^#define LV_COLOR_DEPTH .*/#define LV_COLOR_DEPTH 16/' \
        -e 's/^    #define LV_MEM_SIZE .*/    #define LV_MEM_SIZE (2048 * 1024U)/' \
        -e 's/^#define LV_FONT_MONTSERRAT_14 .*/#define LV_FONT_MONTSERRAT_14 1/' \
        -e 's/^#define LV_FONT_MONTSERRAT_20 .*/#define LV_FONT_MONTSERRAT_20 1/' \
        -e 's/^#define LV_USE_TJPGD .*/#define LV_USE_TJPGD 1/' \
        "$lvgl/lv_conf_template.h" > "$lib/lv_conf.h"
fi
lvflags=(-O1 -DLV_CONF_INCLUDE_SIMPLE "-I$lib" "-I$lvgl")
if [ ! -f "$lib/liblvgl.a" ]; then
    find "$lvgl/src" -name '*.c' | while read -r src; do
        echo "${CC:-cc} ${lvflags[*]} -c $src -o $lib/obj/$(echo "$src" | tr '/' '_').o"
    done | xargs -P "$(nproc)" -I{} sh -c '{}'
    ar rcs "$lib/liblvgl.a" "$lib"/obj/*.o
fi

# Production Home sources; mocks shadow ESP-IDF headers (home_mocks: NVS,
# SPIFFS, HTTP event API).
inc=("-I$mocks" -Itests/home_mocks -Itests/vendor/cjson -Imain -Imain/ui -Imain/fonts
     -Imain/apps/voice -Icomponents/bsp/include "${lvflags[@]}" "-I$lvgl/src")
for src in main/apps/home/home_profile.c main/apps/home/home_weather.c main/apps/home/home_clock.c \
           main/apps/voice/time_sync.c main/ui/ui_pixel.c main/ui/ui_portrait.c \
           main/fonts/buddy_font_16.c main/fonts/ui_font_20.c main/fonts/ui_digits_32.c \
           tests/vendor/cjson/cJSON.c "$mocks/platform.c"; do
    "${CC:-cc}" -std=gnu11 -O1 -w "${inc[@]}" -c "$src" -o "$lib/home/$(basename "$src").o"
done
# app_home.cc is included as one translation unit to reach its internal UI functions.
"${CXX:-c++}" -std=gnu++20 -O1 -w "${inc[@]}" -c tools/home_preview.cc -o "$lib/home/home_preview.o"
"${CXX:-c++}" "$lib"/home/*.o "$lib/liblvgl.a" -lm -o "$lib/home-preview"

export HOME_PREVIEW_DATA="$data"
for theme in 0 1 2 3 4; do "$lib/home-preview" "$lib/home_$theme.ppm" "$theme"; done
HOME_PREVIEW_NAME="Alexandra Montgomery-Smythe" \
HOME_PREVIEW_BIO="A much longer signature line that will not fit on one row" \
    "$lib/home-preview" "$lib/home_long.ppm" 4

python3 - "$lib" "$out" <<'EOF'
import struct, sys, zlib
from pathlib import Path
src, out = Path(sys.argv[1]), Path(sys.argv[2])
def frame(name, scale=1):
    data = (src / name).read_bytes().split(b'\n', 3)[3]
    rows = []
    for y in range(320):
        line = data[y * 720:(y + 1) * 720]
        if scale > 1:
            line = b''.join(line[x * 3:x * 3 + 3] * scale for x in range(240))
        rows += [line] * scale
    return rows
def png(path, width, rows):
    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))
    raw = zlib.compress(b''.join(b'\0' + r for r in rows), 9)
    head = struct.pack('>IIBBBBB', width, len(rows), 8, 2, 0, 0, 0)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', head) + chunk(b'IDAT', raw) + chunk(b'IEND', b''))
png(out / 'home_classic_2x.png', 480, frame('home_0.ppm', 2))
gap = b'\x30' * 36
panels = [frame(f'home_{t}.ppm') for t in range(5)] + [frame('home_long.ppm')]
png(out / 'home_themes.png', 240 * 6 + 12 * 5, [gap.join(p[y] for p in panels) for y in range(320)])
print(f'Home preview: {out}/home_classic_2x.png, {out}/home_themes.png')
EOF
