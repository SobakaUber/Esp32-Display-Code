// ============================================================================
//  overlay_alert.cpp  —  реализация оверлея ТРЕВОГА.
// ============================================================================
#include "overlay_alert.h"
#include "theme.h"
#include "../devices.h"
#include "../../include/strings_ru.h"

static lv_obj_t* s_overlay   = nullptr;
static lv_obj_t* s_frame     = nullptr;   // пульсирующая рамка
static lv_obj_t* s_lbl_title = nullptr;
static lv_obj_t* s_lbl_name  = nullptr;
static lv_obj_t* s_lbl_room  = nullptr;
static lv_obj_t* s_lbl_line  = nullptr;
static lv_obj_t* s_lbl_advice= nullptr;
static lv_obj_t* s_lbl_count = nullptr;
static lv_obj_t* s_lbl_hint  = nullptr;

static int s_active[64];
static int s_active_n = 0;
static int s_cur      = 0;

// --- Заполнить экран данными текущей тревоги ---
static void render_current() {
    if (s_active_n == 0) {
        lv_obj_add_flag(s_overlay, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    if (s_cur >= s_active_n) s_cur = 0;
    int idx = s_active[s_cur];

    const DeviceDef& d = devices_def(idx);
    lv_label_set_text(s_lbl_name, d.display_name);
    lv_label_set_text(s_lbl_room, d.room);

    // Номер линии (или человеко-понятная заглушка для TODO).
    char line_buf[64];
    if (d.line && strcmp(d.line, "TODO") != 0) {
        snprintf(line_buf, sizeof(line_buf), "%s %s", S_ALERT_LINE, d.line);
    } else {
        snprintf(line_buf, sizeof(line_buf), "%s: %s", S_ALERT_LINE, S_ALERT_LINE_TODO);
    }
    lv_label_set_text(s_lbl_line, line_buf);

    char advice[256];
    devices_advice(idx, advice, sizeof(advice));
    lv_label_set_text(s_lbl_advice, advice);

    // Счётчик «i из N» (показываем только если тревог несколько).
    if (s_active_n > 1) {
        char cnt[32];
        snprintf(cnt, sizeof(cnt), "%d %s %d", s_cur + 1, S_ALERT_OF, s_active_n);
        lv_label_set_text(s_lbl_count, cnt);
        lv_obj_remove_flag(s_lbl_count, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(s_lbl_count, LV_OBJ_FLAG_HIDDEN);
    }

    lv_obj_remove_flag(s_overlay, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_overlay);
}

// --- Тап по оверлею = «понятно» по текущему, перейти к следующему ---
static void on_click(lv_event_t* e) {
    (void)e;
    if (s_active_n == 0) return;
    devices_ack(s_active[s_cur]);
    overlay_alert_update();          // пересобрать список активных
}

// --- Перелистывание нескольких тревог по таймеру ---
static void cycle_timer_cb(lv_timer_t* t) {
    (void)t;
    if (s_active_n > 1) {
        s_cur = (s_cur + 1) % s_active_n;
        render_current();
    }
}

void overlay_alert_init() {
    // Контейнер на ВЕРХНЕМ слое — всегда поверх дашборда.
    s_overlay = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_overlay);
    lv_obj_set_size(s_overlay, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(s_overlay, COL_BG, 0);
    lv_obj_set_style_bg_opa(s_overlay, LV_OPA_90, 0);   // чуть просвечивает фон
    lv_obj_remove_flag(s_overlay, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_overlay, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(s_overlay, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_overlay, on_click, LV_EVENT_CLICKED, nullptr);

    // Пульсирующая красная рамка.
    s_frame = lv_obj_create(s_overlay);
    lv_obj_remove_style_all(s_frame);
    lv_obj_set_size(s_frame, LV_PCT(96), LV_PCT(92));
    lv_obj_center(s_frame);
    lv_obj_set_style_border_color(s_frame, COL_RED, 0);
    lv_obj_set_style_border_width(s_frame, 4, 0);
    lv_obj_set_style_radius(s_frame, 4, 0);
    lv_obj_remove_flag(s_frame, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(s_frame, LV_OBJ_FLAG_SCROLLABLE);

    // Колонка с текстом, по центру.
    lv_obj_t* col = lv_obj_create(s_overlay);
    lv_obj_remove_style_all(col);
    lv_obj_set_size(col, LV_PCT(88), LV_SIZE_CONTENT);
    lv_obj_center(col);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(col, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(col, 10, 0);
    lv_obj_remove_flag(col, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(col, LV_OBJ_FLAG_SCROLLABLE);

    s_lbl_title  = ui_label(col, S_ALERT_TITLE, &font_tech_44, COL_RED);
    s_lbl_name   = ui_label(col, "", &font_tech_28, COL_RED);
    s_lbl_room   = ui_label(col, "", &font_tech_20, COL_RED_DIM);
    s_lbl_line   = ui_label(col, "", &font_tech_44, COL_RED);
    s_lbl_advice = ui_label(col, "", &font_tech_20, lv_color_hex(0xFFCCCC));
    s_lbl_count  = ui_label(col, "", &font_tech_14, COL_RED_DIM);
    s_lbl_hint   = ui_label(col, S_ALERT_DISMISS, &font_tech_14, COL_RED_DIM);

    // Совет может быть длинным — переносим по словам.
    lv_label_set_long_mode(s_lbl_advice, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s_lbl_advice, LV_PCT(100));
    lv_obj_set_style_text_align(s_lbl_advice, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_align(s_lbl_name, LV_TEXT_ALIGN_CENTER, 0);

    // Пульсация: мигаем прозрачностью рамки и заголовка.
    static lv_anim_t a1;
    lv_anim_init(&a1);
    lv_anim_set_var(&a1, s_frame);
    lv_anim_set_values(&a1, LV_OPA_100, LV_OPA_30);
    lv_anim_set_duration(&a1, 600);
    lv_anim_set_playback_duration(&a1, 600);
    lv_anim_set_repeat_count(&a1, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&a1, [](void* obj, int32_t v) {
        lv_obj_set_style_border_opa((lv_obj_t*)obj, (lv_opa_t)v, 0);
    });
    lv_anim_start(&a1);

    static lv_anim_t a2;
    lv_anim_init(&a2);
    lv_anim_set_var(&a2, s_lbl_title);
    lv_anim_set_values(&a2, LV_OPA_100, LV_OPA_40);
    lv_anim_set_duration(&a2, 600);
    lv_anim_set_playback_duration(&a2, 600);
    lv_anim_set_repeat_count(&a2, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&a2, [](void* obj, int32_t v) {
        lv_obj_set_style_text_opa((lv_obj_t*)obj, (lv_opa_t)v, 0);
    });
    lv_anim_start(&a2);

    // Таймер перелистывания нескольких тревог.
    lv_timer_create(cycle_timer_cb, 4000, nullptr);
}

void overlay_alert_update() {
    s_active_n = devices_active_alarms(s_active, (int)(sizeof(s_active) / sizeof(s_active[0])));
    if (s_cur >= s_active_n) s_cur = 0;
    render_current();
}
