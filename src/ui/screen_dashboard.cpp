// ============================================================================
//  screen_dashboard.cpp  —  реализация дашборда (3 вкладки).
// ============================================================================
#include "screen_dashboard.h"
#include "theme.h"
#include "../devices.h"
#include "../net_mqtt.h"
#include "../../include/strings_ru.h"
#include "../../include/config.h"

static lv_obj_t* s_scr = nullptr;

// --- СТАТУС ---
static lv_obj_t* s_head      = nullptr;   // крупный заголовок
static lv_obj_t* s_v_online  = nullptr;
static lv_obj_t* s_v_offline = nullptr;
static lv_obj_t* s_v_bridge  = nullptr;
static lv_obj_t* s_v_wifi    = nullptr;
static lv_obj_t* s_v_updated = nullptr;

// --- ДАТЧИКИ ---
static lv_obj_t* s_dot[DEVICE_COUNT];     // индикатор online/offline
static lv_obj_t* s_val[DEVICE_COUNT];     // строка значения/состояния

// --- СИСТЕМА ---
static lv_obj_t* s_sys_server = nullptr;
static lv_obj_t* s_sys_bridge = nullptr;
static lv_obj_t* s_sys_wifi   = nullptr;
static lv_obj_t* s_sys_uptime = nullptr;
static lv_obj_t* s_sys_ip     = nullptr;
static lv_obj_t* s_sys_dev    = nullptr;

static bool s_blink = false;              // фаза мигания offline-индикаторов

lv_obj_t* dashboard_screen() { return s_scr; }

// ---------------------------------------------------------------------------
//  Хелперы построения
// ---------------------------------------------------------------------------

// Прозрачный контейнер-строка с подписью слева и значением справа.
// Возвращает label значения (его обновляем в refresh).
static lv_obj_t* stat_row(lv_obj_t* parent, const char* caption) {
    lv_obj_t* row = lv_obj_create(parent);
    lv_obj_remove_style_all(row);
    lv_obj_set_width(row, LV_PCT(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);

    ui_label(row, caption, &font_tech_20, COL_RED_DIM);
    lv_obj_t* v = ui_label(row, S_NEVER, &font_tech_20, COL_RED);
    return v;
}

// ---- Вкладка СТАТУС ----
static void build_tab_status(lv_obj_t* page) {
    lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(page, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(page, 16, 0);

    s_head = ui_label(page, S_STATUS_OK, &font_tech_44, COL_GREEN_CALM);
    lv_obj_set_style_text_align(s_head, LV_TEXT_ALIGN_CENTER, 0);

    // Блок счётчиков.
    lv_obj_t* box = lv_obj_create(page);
    lv_obj_remove_style_all(box);
    lv_obj_set_width(box, LV_PCT(80));
    lv_obj_set_height(box, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(box, 6, 0);
    lv_obj_set_style_border_color(box, COL_RED_DARK, 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_pad_all(box, 14, 0);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);

    s_v_online  = stat_row(box, S_STATUS_ONLINE);
    s_v_offline = stat_row(box, S_STATUS_OFFLINE);
    s_v_bridge  = stat_row(box, S_BRIDGE);
    s_v_wifi    = stat_row(box, S_WIFI);
    s_v_updated = stat_row(box, S_LAST_UPDATE);
}

// ---- Вкладка ДАТЧИКИ ----
static void build_tab_sensors(lv_obj_t* page) {
    lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(page, 4, 0);

    const char* cur_room = nullptr;
    for (size_t i = 0; i < DEVICE_COUNT; i++) {
        const DeviceDef& d = devices_def((int)i);

        // Заголовок комнаты при смене группы.
        if (!cur_room || strcmp(cur_room, d.room) != 0) {
            cur_room = d.room;
            lv_obj_t* hdr = ui_label(page, d.room, &font_tech_20, COL_RED);
            lv_obj_set_style_pad_top(hdr, 10, 0);
            lv_obj_set_style_text_letter_space(hdr, 2, 0);
        }

        // Строка устройства: [•]  имя ............ значение
        lv_obj_t* row = lv_obj_create(page);
        lv_obj_remove_style_all(row);
        lv_obj_set_width(row, LV_PCT(100));
        lv_obj_set_height(row, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(row, 10, 0);
        lv_obj_set_style_pad_left(row, 8, 0);
        lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);

        // Индикатор-кружок.
        lv_obj_t* dot = lv_obj_create(row);
        lv_obj_remove_style_all(dot);
        lv_obj_set_size(dot, 14, 14);
        lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(dot, COL_RED_DARK, 0);
        s_dot[i] = dot;

        // Имя устройства (растягивается).
        lv_obj_t* name = ui_label(row, d.display_name, &font_tech_20, lv_color_hex(0xE6CCCC));
        lv_obj_set_flex_grow(name, 1);

        // Значение/состояние справа.
        s_val[i] = ui_label(row, S_STATUS_UNKNOWN, &font_tech_14, COL_RED_DIM);
    }
}

// ---- Вкладка СИСТЕМА ----
static void build_tab_system(lv_obj_t* page) {
    lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(page, 10, 0);
    lv_obj_set_style_pad_all(page, 16, 0);

    s_sys_server = stat_row(page, S_SYS_SERVER);
    s_sys_bridge = stat_row(page, S_SYS_BRIDGE);
    s_sys_wifi   = stat_row(page, S_SYS_WIFI_RSSI);
    s_sys_uptime = stat_row(page, S_SYS_UPTIME);
    s_sys_ip     = stat_row(page, S_SYS_IP);
    s_sys_dev    = stat_row(page, S_SYS_DEVICES);

#if MOCK_DATA
    lv_obj_t* m = ui_label(page, S_MOCK_BANNER, &font_tech_14, COL_RED);
    lv_obj_set_style_pad_top(m, 12, 0);
#endif
}

// ---------------------------------------------------------------------------
//  Создание дашборда
// ---------------------------------------------------------------------------
void dashboard_create() {
    s_scr = lv_obj_create(nullptr);
    theme_apply_bg(s_scr);

    lv_obj_t* tv = lv_tabview_create(s_scr);
    lv_tabview_set_tab_bar_position(tv, LV_DIR_TOP);
    lv_tabview_set_tab_bar_size(tv, 50);
    lv_obj_set_style_bg_opa(tv, LV_OPA_TRANSP, 0);

    // Стиль панели вкладок.
    lv_obj_t* bar = lv_tabview_get_tab_bar(tv);
    lv_obj_set_style_bg_color(bar, COL_BG, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_text_font(bar, &font_tech_20, 0);
    lv_obj_set_style_text_color(bar, COL_RED_DIM, 0);
    lv_obj_set_style_border_color(bar, COL_RED_DARK, 0);
    lv_obj_set_style_border_width(bar, 1, LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_text_color(bar, COL_RED, LV_PART_ITEMS | LV_STATE_CHECKED);

    lv_obj_t* t_status  = lv_tabview_add_tab(tv, S_TAB_STATUS);
    lv_obj_t* t_sensors = lv_tabview_add_tab(tv, S_TAB_SENSORS);
    lv_obj_t* t_system  = lv_tabview_add_tab(tv, S_TAB_SYSTEM);

    // Контент вкладок — на прозрачном фоне (виден грид экрана).
    lv_obj_t* pages[] = {t_status, t_sensors, t_system};
    for (lv_obj_t* p : pages) {
        lv_obj_set_style_bg_opa(p, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(p, 0, 0);
        lv_obj_set_style_pad_all(p, 12, 0);
    }

    build_tab_status(t_status);
    build_tab_sensors(t_sensors);
    build_tab_system(t_system);

    // Декоративные уголки HUD поверх экрана.
    ui_hud_corners(s_scr, COL_RED_DARK);

    // Загрузку экрана делает main (с анимацией перехода) — здесь только строим.
}

// ---------------------------------------------------------------------------
//  Форматирование значения устройства для вкладки ДАТЧИКИ
// ---------------------------------------------------------------------------
static void format_value(int idx, char* buf, size_t n) {
    const DeviceRuntime& r = devices_rt(idx);
    const DeviceDef& d = devices_def(idx);

    if (r.avail == AVAIL_UNKNOWN) { snprintf(buf, n, "%s", S_STATUS_UNKNOWN); return; }
    if (r.avail == AVAIL_OFFLINE) { snprintf(buf, n, "%s", S_STATUS_OFFLINE); return; }

    // online — показываем значение, если есть.
    char extra[64] = "";
    if (r.val.has_battery) snprintf(extra, sizeof(extra), "  %d%%", r.val.battery);

    switch (d.type) {
        case TYPE_PRESENCE:
            snprintf(buf, n, "%s%s", r.val.has_occupancy ? (r.val.occupancy ? "движение" : "тихо") : S_STATUS_ONLINE, extra);
            break;
        case TYPE_LEAK:
            snprintf(buf, n, "%s%s", r.val.has_leak ? (r.val.leak ? "ПРОТЕЧКА!" : "сухо") : S_STATUS_ONLINE, extra);
            break;
        case TYPE_SMOKE:
            snprintf(buf, n, "%s%s", r.val.has_smoke ? (r.val.smoke ? "ДЫМ!" : "чисто") : S_STATUS_ONLINE, extra);
            break;
        default:
            snprintf(buf, n, "%s%s", S_STATUS_ONLINE, extra);
            break;
    }
}

// ---------------------------------------------------------------------------
//  Обновление динамики
// ---------------------------------------------------------------------------
void dashboard_refresh() {
    if (!s_scr) return;
    s_blink = !s_blink;
    const NetStatus& net = net_status();
    DeviceCounts c = devices_counts();

    // --- Заголовок СТАТУС ---
    if (!net.mqtt_connected) {
        lv_label_set_text(s_head, S_NO_SERVER);
        lv_obj_set_style_text_color(s_head, COL_RED, 0);
    } else if (c.alarms > 0) {
        char h[48];
        snprintf(h, sizeof(h), "%s: %d", S_STATUS_ALARM, c.alarms);
        lv_label_set_text(s_head, h);
        lv_obj_set_style_text_color(s_head, COL_RED, 0);
    } else {
        lv_label_set_text(s_head, S_STATUS_OK);
        lv_obj_set_style_text_color(s_head, COL_GREEN_CALM, 0);
    }

    // --- Счётчики СТАТУС ---
    char buf[48];
    snprintf(buf, sizeof(buf), "%d", c.online);  lv_label_set_text(s_v_online, buf);
    snprintf(buf, sizeof(buf), "%d", c.offline); lv_label_set_text(s_v_offline, buf);
    lv_obj_set_style_text_color(s_v_offline, c.offline ? COL_RED : COL_RED_DIM, 0);

    lv_label_set_text(s_v_bridge, net.bridge_known ? (net.bridge_online ? S_UP : S_DOWN) : S_NEVER);
    lv_obj_set_style_text_color(s_v_bridge, (net.bridge_known && net.bridge_online) ? COL_GREEN_CALM : COL_RED, 0);

    if (net.wifi_connected) snprintf(buf, sizeof(buf), "%s %d dBm", S_UP, net.wifi_rssi);
    else                    snprintf(buf, sizeof(buf), "%s", S_DOWN);
    lv_label_set_text(s_v_wifi, buf);

    if (net.last_msg_ms == 0) {
        lv_label_set_text(s_v_updated, S_NEVER);
    } else {
        uint32_t sec = (millis() - net.last_msg_ms) / 1000;
        snprintf(buf, sizeof(buf), "%u с назад", (unsigned)sec);
        lv_label_set_text(s_v_updated, buf);
    }

    // --- ДАТЧИКИ ---
    for (size_t i = 0; i < DEVICE_COUNT; i++) {
        const DeviceRuntime& r = devices_rt((int)i);
        lv_color_t col;
        lv_opa_t   opa = LV_OPA_COVER;
        switch (r.avail) {
            case AVAIL_ONLINE:  col = COL_GREEN_CALM; break;
            case AVAIL_OFFLINE: col = COL_RED;  opa = s_blink ? LV_OPA_COVER : LV_OPA_30; break;  // пульс
            default:            col = COL_RED_DARK; break;
        }
        lv_obj_set_style_bg_color(s_dot[i], col, 0);
        lv_obj_set_style_bg_opa(s_dot[i], opa, 0);

        char vbuf[80];
        format_value((int)i, vbuf, sizeof(vbuf));
        lv_label_set_text(s_val[i], vbuf);
        lv_obj_set_style_text_color(s_val[i], r.avail == AVAIL_OFFLINE ? COL_RED : COL_RED_DIM, 0);
    }

    // --- СИСТЕМА ---
    lv_label_set_text(s_sys_server, net.mqtt_connected ? S_CONNECTED : S_DISCONNECTED);
    lv_obj_set_style_text_color(s_sys_server, net.mqtt_connected ? COL_GREEN_CALM : COL_RED, 0);

    lv_label_set_text(s_sys_bridge, net.bridge_known ? (net.bridge_online ? S_UP : S_DOWN) : S_NEVER);
    lv_obj_set_style_text_color(s_sys_bridge, (net.bridge_known && net.bridge_online) ? COL_GREEN_CALM : COL_RED, 0);

    if (net.wifi_connected) snprintf(buf, sizeof(buf), "%d dBm", net.wifi_rssi);
    else                    snprintf(buf, sizeof(buf), "%s", S_DOWN);
    lv_label_set_text(s_sys_wifi, buf);

    uint32_t up = millis() / 1000;
    snprintf(buf, sizeof(buf), "%uч %uм", (unsigned)(up / 3600), (unsigned)((up % 3600) / 60));
    lv_label_set_text(s_sys_uptime, buf);

    lv_label_set_text(s_sys_ip, net.ip);

    snprintf(buf, sizeof(buf), "%u", (unsigned)DEVICE_COUNT);
    lv_label_set_text(s_sys_dev, buf);
}
