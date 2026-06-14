#!/usr/bin/env bash
# ============================================================================
#  gen_fonts.sh  —  пересоздание LVGL-шрифтов (кириллица + HUD + японский).
#
#  Шрифты уже лежат в src/ui/fonts/*.c — этот скрипт нужен ТОЛЬКО если ты
#  хочешь поменять начертание/размеры или диапазоны символов.
#
#  Требуется Node.js. Скрипт сам поставит lv_font_conv и скачает шрифты.
#
#  Запуск:  bash tools/gen_fonts.sh
# ============================================================================
set -e
cd "$(dirname "$0")/.."

OUT="src/ui/fonts"
TMP=".fonttmp"
mkdir -p "$OUT" "$TMP"

echo ">> Устанавливаю lv_font_conv (через npm)..."
npm install -g lv_font_conv@1.5.3

echo ">> Скачиваю исходные TTF/OTF..."
curl -sL -o "$TMP/jbmono-regular.ttf" "https://github.com/JetBrains/JetBrainsMono/raw/master/fonts/ttf/JetBrainsMono-Regular.ttf"
curl -sL -o "$TMP/jbmono-bold.ttf"    "https://github.com/JetBrains/JetBrainsMono/raw/master/fonts/ttf/JetBrainsMono-Bold.ttf"
curl -sL -o "$TMP/notojp.otf"         "https://github.com/notofonts/noto-cjk/raw/main/Sans/SubsetOTF/JP/NotoSansJP-Bold.otf"

# Диапазоны: ASCII + кириллица (0x400-0x45F) + HUD-пунктуация (« » ° · — … ‹ ›)
RANGE="-r 0x20-0x7F -r 0xA0 -r 0xAB -r 0xBB -r 0xB0 -r 0xB7 -r 0x2014 -r 0x2026 -r 0x2039 -r 0x203A -r 0x0400-0x045F"

gen() { # имя ttf размер bpp
  echo ">> $1 ($3px)"
  lv_font_conv --font "$2" --size "$3" --bpp "$4" --format lvgl --no-compress \
    $RANGE --force-fast-kern-format --lv-include lvgl.h -o "$OUT/$1.c"
}

gen font_tech_14 "$TMP/jbmono-regular.ttf" 14 4
gen font_tech_20 "$TMP/jbmono-regular.ttf" 20 4
gen font_tech_28 "$TMP/jbmono-bold.ttf"    28 4
gen font_tech_44 "$TMP/jbmono-bold.ttf"    44 4

# Японская подпись: только глифы アラサカ社
echo ">> font_jp_44 (アラサカ社)"
lv_font_conv --font "$TMP/notojp.otf" --size 44 --bpp 4 --format lvgl --no-compress \
  -r 0x30A2 -r 0x30E9 -r 0x30B5 -r 0x30AB -r 0x793E \
  --force-fast-kern-format --lv-include lvgl.h -o "$OUT/font_jp_44.c"

rm -rf "$TMP"
echo ">> Готово. Шрифты обновлены в $OUT/"
