// ============================================================================
//  src/devices.cpp  —  логика состояния устройств (дебаунс, тревоги, MOCK).
// ============================================================================
#include "devices.h"
#include <ArduinoJson.h>
#include "../include/config.h"

// Рантайм-состояние для каждой строки таблицы DEVICE_DEFS.
static DeviceRuntime g_rt[DEVICE_COUNT];
static bool          g_dirty = true;   // на старте надо отрисоваться

// ---------------------------------------------------------------------------
//  Жизненный цикл
// ---------------------------------------------------------------------------
void devices_init() {
    for (size_t i = 0; i < DEVICE_COUNT; i++) {
        g_rt[i] = DeviceRuntime();   // всё в «неизвестно» — это не тревога
    }
    g_dirty = true;
#if MOCK_DATA
    devices_mock_init();
#endif
}

size_t               devices_count()        { return DEVICE_COUNT; }
const DeviceDef&     devices_def(int idx)    { return DEVICE_DEFS[idx]; }
const DeviceRuntime& devices_rt(int idx)     { return g_rt[idx]; }

bool devices_dirty()        { return g_dirty; }
void devices_clear_dirty()  { g_dirty = false; }

// ---------------------------------------------------------------------------
//  Поиск устройства по friendly_name (имя в zigbee2mqtt)
// ---------------------------------------------------------------------------
int devices_find(const char* friendly_name) {
    if (!friendly_name) return -1;
    for (size_t i = 0; i < DEVICE_COUNT; i++) {
        if (strcmp(DEVICE_DEFS[i].friendly_name, friendly_name) == 0) {
            return (int)i;
        }
    }
    return -1;
}

// ---------------------------------------------------------------------------
//  Приём «сырой» доступности (из MQTT .../availability)
//  Чистовое значение зафиксируется в devices_tick() после дебаунса.
// ---------------------------------------------------------------------------
void devices_set_avail(int idx, bool online) {
    if (idx < 0 || (size_t)idx >= DEVICE_COUNT) return;
    DeviceRuntime& r = g_rt[idx];
    Avail v = online ? AVAIL_ONLINE : AVAIL_OFFLINE;
    r.last_seen = millis();
    if (r.raw_avail != v) {
        r.raw_avail = v;
        r.raw_since = millis();
    }
}

// ---------------------------------------------------------------------------
//  Приём значений датчика (опционально): zigbee2mqtt/<friendly> JSON
// ---------------------------------------------------------------------------
void devices_apply_state_json(int idx, const char* payload) {
    if (idx < 0 || (size_t)idx >= DEVICE_COUNT || !payload) return;

    JsonDocument doc;
    if (deserializeJson(doc, payload) != DeserializationError::Ok) return;

    SensorValue& v = g_rt[idx].val;
    bool changed = false;

    if (doc["occupancy"].is<bool>())   { v.has_occupancy = true; v.occupancy = doc["occupancy"]; changed = true; }
    if (doc["water_leak"].is<bool>())  { v.has_leak = true;      v.leak = doc["water_leak"];      changed = true; }
    if (doc["smoke"].is<bool>())       { v.has_smoke = true;     v.smoke = doc["smoke"];          changed = true; }
    if (doc["contact"].is<bool>())     { v.has_contact = true;   v.contact = doc["contact"];      changed = true; }
    if (!doc["battery"].isNull())      { v.has_battery = true;   v.battery = doc["battery"].as<int>();        changed = true; }
    if (!doc["temperature"].isNull())  { v.has_temp = true;      v.temperature = doc["temperature"].as<float>(); changed = true; }

    if (changed) g_dirty = true;
}

// ---------------------------------------------------------------------------
//  Основной такт: дебаунс доступности + расчёт тревог.
//  НЕ блокирует — только сравнивает таймстампы.
// ---------------------------------------------------------------------------
void devices_tick() {
    uint32_t now = millis();
    for (size_t i = 0; i < DEVICE_COUNT; i++) {
        DeviceRuntime& r = g_rt[i];

        // 1) Дебаунс: «сырое» значение должно постоять стабильно.
        if (r.raw_avail != r.avail) {
            // UNKNOWN -> любое фиксируем сразу (первые данные — без задержки),
            // ONLINE<->OFFLINE — только после паузы дебаунса.
            bool first = (r.avail == AVAIL_UNKNOWN);
            if (first || (now - r.raw_since >= AVAIL_DEBOUNCE_MS)) {
                r.avail = r.raw_avail;
                r.avail_since = now;
                if (r.avail == AVAIL_ONLINE) {
                    r.alarm = false;
                    r.acknowledged = false;   // вернулось — снимаем «понятно»
                }
                g_dirty = true;
            }
        }

        // 2) Тревога: offline дольше порога.
        if (r.avail == AVAIL_OFFLINE) {
            if (!r.alarm && (now - r.avail_since >= OFFLINE_ALARM_MS)) {
                r.alarm = true;
                g_dirty = true;
            }
        } else if (r.alarm) {
            r.alarm = false;
            g_dirty = true;
        }
    }
}

// ---------------------------------------------------------------------------
//  Счётчики для вкладки СТАТУС
// ---------------------------------------------------------------------------
DeviceCounts devices_counts() {
    DeviceCounts c;
    for (size_t i = 0; i < DEVICE_COUNT; i++) {
        switch (g_rt[i].avail) {
            case AVAIL_ONLINE:  c.online++;  break;
            case AVAIL_OFFLINE: c.offline++; break;
            default:            c.unknown++; break;
        }
        if (g_rt[i].alarm) c.alarms++;
    }
    return c;
}

// ---------------------------------------------------------------------------
//  Совет с подстановкой номера линии: {LINE} -> реальный номер (или TODO-текст)
// ---------------------------------------------------------------------------
void devices_advice(int idx, char* out, size_t out_len) {
    if (idx < 0 || (size_t)idx >= DEVICE_COUNT || !out || out_len == 0) return;
    const char* src  = DEVICE_DEFS[idx].advice;
    const char* line = DEVICE_DEFS[idx].line;
    bool line_known  = (line && strcmp(line, "TODO") != 0);
    const char* line_repl = line_known ? line : "(уточни в щите)";

    size_t o = 0;
    for (size_t i = 0; src[i] && o + 1 < out_len; ) {
        if (strncmp(&src[i], "{LINE}", 6) == 0) {
            for (size_t k = 0; line_repl[k] && o + 1 < out_len; k++) out[o++] = line_repl[k];
            i += 6;
        } else {
            out[o++] = src[i++];
        }
    }
    out[o] = '\0';
}

// ---------------------------------------------------------------------------
//  Активные тревоги для оверлея (alarm && !acknowledged)
// ---------------------------------------------------------------------------
int devices_active_alarms(int* out, int max) {
    int n = 0;
    for (size_t i = 0; i < DEVICE_COUNT && n < max; i++) {
        if (g_rt[i].alarm && !g_rt[i].acknowledged) out[n++] = (int)i;
    }
    return n;
}

void devices_ack(int idx) {
    if (idx < 0 || (size_t)idx >= DEVICE_COUNT) return;
    g_rt[idx].acknowledged = true;
    g_dirty = true;
}

void devices_ack_all() {
    for (size_t i = 0; i < DEVICE_COUNT; i++) {
        if (g_rt[i].alarm) g_rt[i].acknowledged = true;
    }
    g_dirty = true;
}

// ===========================================================================
//  MOCK-режим: фейковые данные, чтобы проверить UI без живого дома.
// ===========================================================================
#if MOCK_DATA
static uint32_t g_mock_start = 0;
static bool     g_mock_alarmed = false;

void devices_mock_init() {
    g_mock_start = millis();
    g_mock_alarmed = false;

    // Большинство — online, пара — сразу с «неизвестно».
    for (size_t i = 0; i < DEVICE_COUNT; i++) {
        DeviceRuntime& r = g_rt[i];
        r.avail = AVAIL_ONLINE;
        r.raw_avail = AVAIL_ONLINE;
        r.avail_since = millis();
        r.last_seen = millis();

        // Немного «живых» значений для вкладки ДАТЧИКИ.
        if (DEVICE_DEFS[i].type == TYPE_PRESENCE) {
            r.val.has_occupancy = true; r.val.occupancy = (i % 2 == 0);
            r.val.has_battery = true;   r.val.battery = 70 + (int)(i % 25);
        } else if (DEVICE_DEFS[i].type == TYPE_LEAK) {
            r.val.has_leak = true; r.val.leak = false;
            r.val.has_battery = true; r.val.battery = 85;
        } else if (DEVICE_DEFS[i].type == TYPE_SMOKE) {
            r.val.has_smoke = true; r.val.smoke = false;
            r.val.has_battery = true; r.val.battery = 92;
        }
        if (DEVICE_DEFS[i].type == TYPE_PRESENCE || DEVICE_DEFS[i].type == TYPE_LEAK) {
            r.val.has_temp = true; r.val.temperature = 21.0 + (i % 5);
        }
    }
    g_dirty = true;
}

void devices_mock_tick() {
    // Через MOCK_ALARM_AFTER_MS уводим пару устройств в offline и сразу в тревогу,
    // чтобы продемонстрировать оверлей.
    if (!g_mock_alarmed && (millis() - g_mock_start >= MOCK_ALARM_AFTER_MS)) {
        int demo[2] = {0, -1};
        // первый presence и первый light для наглядности
        for (size_t i = 0; i < DEVICE_COUNT; i++) {
            if (DEVICE_DEFS[i].type == TYPE_LIGHT) { demo[1] = (int)i; break; }
        }
        for (int d = 0; d < 2; d++) {
            int idx = demo[d];
            if (idx < 0) continue;
            DeviceRuntime& r = g_rt[idx];
            r.avail = AVAIL_OFFLINE;
            r.raw_avail = AVAIL_OFFLINE;
            r.avail_since = millis() - OFFLINE_ALARM_MS;  // мгновенная тревога
            r.alarm = true;
            r.acknowledged = false;
        }
        g_mock_alarmed = true;
        g_dirty = true;
    }
}
#endif
