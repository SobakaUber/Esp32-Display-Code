// ============================================================================
//  ui_fonts.h  —  Объявления LVGL-шрифтов (сгенерированы lv_font_conv).
//
//  Сами шрифты лежат в src/ui/fonts/*.c (компилируются как C-файлы).
//  Латиница + кириллица + HUD-пунктуация. JP — отдельный субсет (5 глифов).
//
//  Как пересоздать шрифты — см. tools/gen_fonts.sh и README.
// ============================================================================
#pragma once

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// Техно-моноширинный (JetBrains Mono). Латиница + кириллица + « » — ‹ › …
extern const lv_font_t font_tech_14;   // мелкий HUD-текст, подписи
extern const lv_font_t font_tech_20;   // основной текст, имена устройств
extern const lv_font_t font_tech_28;   // заголовки вкладок, счётчики (bold)
extern const lv_font_t font_tech_44;   // крупные заголовки и тревога (bold)

// Японская подпись «アラサカ社» — субсет Noto Sans JP (только эти 5 глифов).
extern const lv_font_t font_jp_44;

#ifdef __cplusplus
}
#endif
