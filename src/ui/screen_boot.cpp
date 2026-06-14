// ============================================================================
//  screen_boot.cpp  —  реализация анимированной заставки.
// ============================================================================
#include "screen_boot.h"
#include "theme.h"
#include "../../include/strings_ru.h"
#include "../../include/config.h"
#include <esp_system.h>   // esp_random()

static lv_obj_t*      s_screen   = nullptr;
static boot_done_cb_t s_done_cb  = nullptr;
static bool           s_finished = false;

static lv_obj_t*      s_brand    = nullptr;   // глитч-скрамбл «ARASAKA»
static lv_timer_t*    s_scramble = nullptr;
static int            s_locked   = 0;
static uint32_t       s_reveal_at = 0;        // когда начинать «застывание» букв

// ---------------------------------------------------------------------------
//  Помощники
// ---------------------------------------------------------------------------

// Плавное появление объекта (прозрачность 0 -> 100) с задержкой.
static void fade_in(lv_obj_t* o, uint32_t delay_ms, uint32_t dur_ms) {
    lv_obj_set_style_opa(o, LV_OPA_TRANSP, 0);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, o);
    lv_anim_set_values(&a, LV_OPA_TRANSP, LV_OPA_COVER);
    lv_anim_set_duration(&a, dur_ms);
    lv_anim_set_delay(&a, delay_ms);
    lv_anim_set_exec_cb(&a, [](void* obj, int32_t v) {
        lv_obj_set_style_opa((lv_obj_t*)obj, (lv_opa_t)v, 0);
    });
    lv_anim_start(&a);
}

static char random_glyph() {
    static const char set[] = "ABCDEFGHKMNPRSTXZ0123456789#%&/<>";
    return set[esp_random() % (sizeof(set) - 1)];
}

// Тик глитч-скрамбла: рандомные буквы постепенно «застывают» в S_BOOT_BRAND.
static void scramble_tick(lv_timer_t* t) {
    const char* target = S_BOOT_BRAND;
    int len = (int)strlen(target);

    if (millis() >= s_reveal_at && s_locked < len) {
        s_locked++;   // фиксируем очередную букву слева направо
    }

    char buf[32];
    int o = 0;
    for (int i = 0; i < len && o < (int)sizeof(buf) - 1; i++) {
        buf[o++] = (i < s_locked) ? target[i] : random_glyph();
    }
    buf[o] = '\0';
    lv_label_set_text(s_brand, buf);

    if (s_locked >= len) {
        lv_label_set_text(s_brand, target);   // финальное чистое слово
        lv_timer_delete(t);
        s_scramble = nullptr;
    }
}

// Завершение заставки (по тапу или авто). Срабатывает один раз.
static void finish() {
    if (s_finished) return;
    s_finished = true;
    if (s_scramble) { lv_timer_delete(s_scramble); s_scramble = nullptr; }
    if (s_done_cb) s_done_cb();
}

static void on_tap(lv_event_t* e)        { (void)e; finish(); }
static void on_auto(lv_timer_t* t)       { (void)t; finish(); }

// ---------------------------------------------------------------------------
//  Построение заставки
// ---------------------------------------------------------------------------
void boot_create(boot_done_cb_t cb) {
    s_done_cb  = cb;
    s_finished = false;
    s_locked   = 0;

    s_screen = lv_obj_create(nullptr);
    theme_apply_bg(s_screen);
    lv_obj_remove_flag(s_screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_screen, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_screen, on_tap, LV_EVENT_CLICKED, nullptr);

    // --- Верхняя HUD-строка: «BRAINLINK ESTABLISHED» ---
    lv_obj_t* est = ui_label(s_screen, S_BOOT_ESTABLISHED, &font_tech_14, COL_RED);
    lv_obj_set_style_text_letter_space(est, 3, 0);
    lv_obj_align(est, LV_ALIGN_TOP_MID, 0, 16);
    fade_in(est, 200, 400);

    // --- Тикер «ARASAKA ‹‹‹ ››› EST.1915» ---
    lv_obj_t* ticker = ui_label(s_screen, S_BOOT_TICKER, &font_tech_14, COL_RED_DIM);
    lv_obj_set_style_text_letter_space(ticker, 2, 0);
    lv_obj_align(ticker, LV_ALIGN_TOP_MID, 0, 46);
    fade_in(ticker, 500, 400);

    // --- Уголки HUD (стаггер) ---
    ui_hud_corners(s_screen, COL_RED_DARK);

    // --- Нижние подписи ---
    lv_obj_t* term = ui_label(s_screen, S_BOOT_TERMINAL, &font_tech_14, COL_RED_DARK);
    lv_obj_align(term, LV_ALIGN_BOTTOM_LEFT, 12, -14);
    fade_in(term, 900, 400);

    lv_obj_t* bl = ui_label(s_screen, S_BOOT_BRAINLINK, &font_tech_14, COL_RED_DARK);
    lv_obj_align(bl, LV_ALIGN_BOTTOM_RIGHT, -12, -14);
    fade_in(bl, 1000, 400);

    // --- Эмблема (ПЛЕЙСХОЛДЕР: красный круг). ---
    // TODO(владелец): заменить на свою PNG-эмблему Arasaka со свечением.
    //   Положи assets/emblem.png, подключи через lv_image + конвертер LVGL,
    //   и замени этот блок на lv_image_set_src(img, &emblem_dsc).
    lv_obj_t* emb = lv_obj_create(s_screen);
    lv_obj_remove_style_all(emb);
    lv_obj_set_size(emb, 170, 170);
    lv_obj_set_style_radius(emb, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_color(emb, COL_RED, 0);
    lv_obj_set_style_border_width(emb, 9, 0);
    lv_obj_set_style_bg_opa(emb, LV_OPA_TRANSP, 0);
    lv_obj_remove_flag(emb, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(emb, LV_ALIGN_CENTER, 0, -60);
    // центральная «точка»
    lv_obj_t* emb_core = lv_obj_create(emb);
    lv_obj_remove_style_all(emb_core);
    lv_obj_set_size(emb_core, 64, 64);
    lv_obj_set_style_radius(emb_core, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(emb_core, COL_RED, 0);
    lv_obj_set_style_bg_opa(emb_core, LV_OPA_COVER, 0);
    lv_obj_center(emb_core);

    // Влёт эмблемы: zoom 50% -> 100% (overshoot) + появление.
    lv_obj_set_style_transform_pivot_x(emb, 85, 0);
    lv_obj_set_style_transform_pivot_y(emb, 85, 0);
    fade_in(emb, 600, 500);
    lv_anim_t za;
    lv_anim_init(&za);
    lv_anim_set_var(&za, emb);
    lv_anim_set_values(&za, 128, 256);     // 128=50%, 256=100% (LVGL scale)
    lv_anim_set_duration(&za, 700);
    lv_anim_set_delay(&za, 600);
    lv_anim_set_path_cb(&za, lv_anim_path_overshoot);
    lv_anim_set_exec_cb(&za, [](void* obj, int32_t v) {
        lv_obj_set_style_transform_scale_x((lv_obj_t*)obj, v, 0);
        lv_obj_set_style_transform_scale_y((lv_obj_t*)obj, v, 0);
    });
    lv_anim_start(&za);

    // --- «ARASAKA» глитч-скрамблом ---
    s_brand = ui_label(s_screen, S_BOOT_BRAND, &font_tech_44, COL_RED);
    lv_obj_set_style_text_letter_space(s_brand, 6, 0);
    lv_obj_align(s_brand, LV_ALIGN_CENTER, 0, 60);
    s_reveal_at = millis() + 1700;                 // сначала мельтешит, потом застывает
    s_scramble  = lv_timer_create(scramble_tick, 70, nullptr);

    // --- Японская подпись «アラサカ社» (субсет-шрифт) ---
    lv_obj_t* jp = ui_label(s_screen, "\xE3\x82\xA2\xE3\x83\xA9\xE3\x82\xB5\xE3\x82\xAB\xE7\xA4\xBE",
                            &font_jp_44, COL_RED);
    lv_obj_align(jp, LV_ALIGN_CENTER, 0, 120);
    fade_in(jp, 2700, 500);

    // --- Мигающее «[ КОСНИСЬ ДЛЯ ВХОДА ]» ---
    lv_obj_t* tap = ui_label(s_screen, S_BOOT_TAP, &font_tech_20, COL_RED);
    lv_obj_set_style_text_letter_space(tap, 2, 0);
    lv_obj_align(tap, LV_ALIGN_BOTTOM_MID, 0, -56);
    lv_obj_set_style_opa(tap, LV_OPA_TRANSP, 0);
    lv_anim_t ta;
    lv_anim_init(&ta);
    lv_anim_set_var(&ta, tap);
    lv_anim_set_values(&ta, LV_OPA_COVER, LV_OPA_20);
    lv_anim_set_duration(&ta, 700);
    lv_anim_set_playback_duration(&ta, 700);
    lv_anim_set_delay(&ta, 3200);
    lv_anim_set_repeat_count(&ta, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_exec_cb(&ta, [](void* obj, int32_t v) {
        lv_obj_set_style_opa((lv_obj_t*)obj, (lv_opa_t)v, 0);
    });
    lv_anim_start(&ta);

    // Авто-уход на дашборд через BOOT_AUTO_ADVANCE_MS.
    lv_timer_t* at = lv_timer_create(on_auto, BOOT_AUTO_ADVANCE_MS, nullptr);
    lv_timer_set_repeat_count(at, 1);

    lv_screen_load(s_screen);
}
