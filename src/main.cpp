// ============================================================================
//  main.cpp  —  точка входа прошивки сенсорной панели щита.
//
//  setup(): инициализация дисплея/тача (esp32-smartdisplay) -> тема -> данные
//           -> сеть (или MOCK) -> заставка.
//  loop():  тик LVGL, сеть, пересчёт тревог, периодическое обновление UI.
//           Ничего не блокирует.
// ============================================================================
#include <Arduino.h>
#include <esp32_smartdisplay.h>
#include <lvgl.h>

#include "devices.h"
#include "net_mqtt.h"
#include "ui/theme.h"
#include "ui/screen_boot.h"
#include "ui/screen_dashboard.h"
#include "ui/overlay_alert.h"
#include "../include/config.h"

static uint32_t s_lv_last_tick = 0;
static uint32_t s_next_refresh = 0;
static bool     s_dashboard_ready = false;

// Заставка завершилась (тап или авто) -> строим дашборд и плавно переходим.
static void on_boot_done() {
    if (s_dashboard_ready) return;
    dashboard_create();
    overlay_alert_init();
    // auto_del = true: прежний экран (заставка) удалится САМ после анимации —
    // безопасно даже из обработчика тапа заставки.
    lv_screen_load_anim(dashboard_screen(), LV_SCR_LOAD_ANIM_FADE_IN, 400, 0, true);
    s_dashboard_ready = true;
}

// Опциональное затемнение подсветки в простое (см. config.h).
#if BACKLIGHT_DIM_MS > 0
static void handle_backlight() {
    static bool dimmed = false;
    bool want_dim = (lv_display_get_inactive_time(NULL) > BACKLIGHT_DIM_MS);
    // Тревога принудительно держит экран ярким.
    if (devices_counts().alarms > 0) want_dim = false;
    if (want_dim != dimmed) {
        dimmed = want_dim;
        smartdisplay_lcd_set_backlight(dimmed ? (BACKLIGHT_DIMMED / 100.0f)
                                              : (BACKLIGHT_FULL   / 100.0f));
    }
}
#endif

void setup() {
#ifdef ARDUINO_USB_CDC_ON_BOOT
    delay(3000);   // дать времени USB-CDC подняться, чтобы видеть лог
#endif
    Serial.begin(115200);
    log_i("=== Shield Panel ===");
    log_i("Board: %s", BOARD_NAME);
    log_i("PSRAM: %u bytes, Free heap: %u", (unsigned)ESP.getPsramSize(), (unsigned)ESP.getFreeHeap());

    // Дисплей + тач + подсветка + LVGL (готовый драйвер — НЕ пишем сами).
    smartdisplay_init();
    s_lv_last_tick = millis();

    theme_init();
    devices_init();

#if MOCK_DATA
    log_i("MOCK_DATA=1 — демо-режим без MQTT");
#else
    net_init();
#endif

    // Анимированная заставка; по завершении — дашборд.
    boot_create(on_boot_done);
}

void loop() {
    uint32_t now = millis();

    // Тик LVGL (smartdisplay не делает это сам — см. README/демо).
    lv_tick_inc(now - s_lv_last_tick);
    s_lv_last_tick = now;

    // Источник данных: живой MQTT или демо-генератор.
#if MOCK_DATA
    devices_mock_tick();
#else
    net_loop();
#endif
    devices_tick();

    // Периодическое обновление UI (после готовности дашборда).
    if (s_dashboard_ready && now >= s_next_refresh) {
        s_next_refresh = now + 500;
        dashboard_refresh();
        overlay_alert_update();
        devices_clear_dirty();
#if BACKLIGHT_DIM_MS > 0
        handle_backlight();
#endif
    }

    // Отрисовка LVGL.
    lv_timer_handler();
    delay(1);   // маленький yield — не блокируем, но отдаём время системе
}
