// ============================================================================
//  theme.h  —  Палитра, шрифты и общие UI-помощники (киберпанк HUD).
//  Чёрный фон, красный #FF1A1A, тёмно-красные акценты, точечный грид, рамки.
// ============================================================================
#pragma once

#include <lvgl.h>
#include "ui_fonts.h"

// --- Палитра ---
#define COL_BG          lv_color_hex(0x000000)   // чёрный фон
#define COL_RED         lv_color_hex(0xFF1A1A)   // основной красный
#define COL_RED_DIM     lv_color_hex(0xB31414)   // приглушённый
#define COL_RED_DARK    lv_color_hex(0x5A0A0A)   // тёмный акцент / рамки
#define COL_RED_FAINT   lv_color_hex(0x2A0606)   // едва заметный (грид, фон-плашки)
#define COL_GREEN_CALM  lv_color_hex(0x1E5A2A)   // «спокойный» индикатор online

// Инициализация темы: грузит шрифты по умолчанию, строит тайл точечного грида.
void theme_init();

// Применить к экрану/контейнеру фирменный фон: чёрный + точечный грид.
void theme_apply_bg(lv_obj_t* obj);

// Удобный конструктор подписи.
lv_obj_t* ui_label(lv_obj_t* parent, const char* txt,
                   const lv_font_t* font, lv_color_t color);

// Нарисовать HUD-рамку (уголки по краям) поверх parent.
void ui_hud_corners(lv_obj_t* parent, lv_color_t color);
