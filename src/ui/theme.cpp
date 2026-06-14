// ============================================================================
//  theme.cpp  —  реализация палитры/фона/помощников.
// ============================================================================
#include "theme.h"
#include <Arduino.h>
#include <esp_heap_caps.h>

// --- Тайл точечного грида (строится один раз, лежит в PSRAM) ---
static lv_image_dsc_t s_grid_dsc;
static uint16_t*      s_grid_buf = nullptr;
static bool           s_grid_ok  = false;

static void build_grid_tile() {
    const int W = 24, H = 24;                  // шаг точек = 24 px
    s_grid_buf = (uint16_t*)heap_caps_malloc(W * H * sizeof(uint16_t), MALLOC_CAP_SPIRAM);
    if (!s_grid_buf) s_grid_buf = (uint16_t*)malloc(W * H * sizeof(uint16_t));
    if (!s_grid_buf) return;

    uint16_t bg  = lv_color_to_u16(COL_BG);
    uint16_t dot = lv_color_to_u16(COL_RED_FAINT);
    for (int i = 0; i < W * H; i++) s_grid_buf[i] = bg;
    s_grid_buf[0] = dot;                        // одна еле заметная точка в углу тайла

    s_grid_dsc.header.magic  = LV_IMAGE_HEADER_MAGIC;
    s_grid_dsc.header.cf     = LV_COLOR_FORMAT_RGB565;
    s_grid_dsc.header.w      = W;
    s_grid_dsc.header.h      = H;
    s_grid_dsc.header.stride = W * sizeof(uint16_t);
    s_grid_dsc.data          = (const uint8_t*)s_grid_buf;
    s_grid_dsc.data_size     = W * H * sizeof(uint16_t);
    s_grid_ok = true;
}

void theme_init() {
    build_grid_tile();
}

void theme_apply_bg(lv_obj_t* obj) {
    lv_obj_set_style_bg_color(obj, COL_BG, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    if (s_grid_ok) {
        lv_obj_set_style_bg_image_src(obj, &s_grid_dsc, 0);
        lv_obj_set_style_bg_image_tiled(obj, true, 0);
        lv_obj_set_style_bg_image_opa(obj, LV_OPA_80, 0);  // и так едва заметно
    }
}

lv_obj_t* ui_label(lv_obj_t* parent, const char* txt,
                   const lv_font_t* font, lv_color_t color) {
    lv_obj_t* lbl = lv_label_create(parent);
    lv_label_set_text(lbl, txt);
    lv_obj_set_style_text_font(lbl, font, 0);
    lv_obj_set_style_text_color(lbl, color, 0);
    return lbl;
}

// Уголок-кронштейн из L-образной линии. Точки в локальных координатах (0..L),
// сам объект-линия выравнивается к нужному углу parent с отступом M.
static void corner(lv_obj_t* parent, lv_align_t align, int dx, int dy,
                   lv_point_precise_t* pts, lv_color_t color) {
    lv_obj_t* line = lv_line_create(parent);
    lv_line_set_points(line, pts, 3);
    lv_obj_set_style_line_color(line, color, 0);
    lv_obj_set_style_line_width(line, 2, 0);
    lv_obj_set_style_line_rounded(line, false, 0);
    lv_obj_add_flag(line, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_align(line, align, dx, dy);
}

void ui_hud_corners(lv_obj_t* parent, lv_color_t color) {
    const lv_value_precise_t L = 26;   // длина «усов» уголка
    const int M = 8;                   // отступ от края
    // Точки статичны — LVGL хранит указатель, поэтому static.
    static lv_point_precise_t tl[3] = {{0, L}, {0, 0}, {L, 0}};
    static lv_point_precise_t tr[3] = {{0, 0}, {L, 0}, {L, L}};
    static lv_point_precise_t bl[3] = {{0, 0}, {0, L}, {L, L}};
    static lv_point_precise_t br[3] = {{L, 0}, {L, L}, {0, L}};
    corner(parent, LV_ALIGN_TOP_LEFT,      M,  M, tl, color);
    corner(parent, LV_ALIGN_TOP_RIGHT,    -M,  M, tr, color);
    corner(parent, LV_ALIGN_BOTTOM_LEFT,   M, -M, bl, color);
    corner(parent, LV_ALIGN_BOTTOM_RIGHT, -M, -M, br, color);
}
