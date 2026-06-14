// ============================================================================
//  src/net_mqtt.cpp  —  Wi-Fi + MQTT + разбор тем zigbee2mqtt.
// ============================================================================
#include "net_mqtt.h"
#include "../include/config.h"

// В демо-режиме (MOCK) сеть не нужна — и secrets.h может отсутствовать.
// Поэтому весь сетевой код компилируется только при MOCK_DATA == 0.
#if !MOCK_DATA

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#include "devices.h"
#include "../include/secrets.h"

static WiFiClient   g_wifi_client;
static PubSubClient g_mqtt(g_wifi_client);
static NetStatus    g_status;

// Backoff переподключения к MQTT.
static uint32_t g_next_mqtt_attempt = 0;
static uint32_t g_mqtt_backoff      = MQTT_RECONNECT_MIN_MS;

// ---------------------------------------------------------------------------
//  Разбор «online/offline»: payload может быть JSON {"state":"online"} ИЛИ текст.
//  Возвращает true, если удалось понять; результат — в out_online.
// ---------------------------------------------------------------------------
static bool parse_online(const char* payload, bool& out_online) {
    if (!payload) return false;
    // Пропускаем ведущие пробелы.
    while (*payload == ' ' || *payload == '\t') payload++;

    if (*payload == '{') {
        JsonDocument doc;
        if (deserializeJson(doc, payload) != DeserializationError::Ok) return false;
        const char* state = doc["state"] | (const char*)nullptr;
        if (!state) return false;
        out_online = (strcmp(state, "online") == 0);
        return true;
    }
    // Простой текст.
    if (strncmp(payload, "online", 6) == 0)  { out_online = true;  return true; }
    if (strncmp(payload, "offline", 7) == 0) { out_online = false; return true; }
    return false;
}

// ---------------------------------------------------------------------------
//  Колбэк MQTT: payload НЕ заканчивается нулём — копируем в локальный буфер.
// ---------------------------------------------------------------------------
static void on_mqtt_message(char* topic, byte* payload, unsigned int length) {
    // Безопасная копия payload в строку.
    static char buf[MQTT_MAX_PACKET_SIZE];
    unsigned int n = (length < sizeof(buf) - 1) ? length : (sizeof(buf) - 1);
    memcpy(buf, payload, n);
    buf[n] = '\0';

    const char* base = Z2M_BASE "/";          // "zigbee2mqtt/"
    const size_t base_len = strlen(base);

    // --- Статус моста: zigbee2mqtt/bridge/state ---
    if (strcmp(topic, Z2M_BRIDGE_STATE_TOPIC) == 0) {
        bool online;
        if (parse_online(buf, online)) {
            g_status.bridge_online = online;
            g_status.bridge_known  = true;
            g_status.last_msg_ms   = millis();
        }
        return;
    }

    // Дальше нас интересуют только темы zigbee2mqtt/...
    if (strncmp(topic, base, base_len) != 0) return;
    const char* rest = topic + base_len;       // "<friendly>/availability" либо "<friendly>"

    // --- Доступность: zigbee2mqtt/<friendly>/availability ---
    const char* avail_suffix = "/availability";
    size_t rest_len = strlen(rest);
    size_t suf_len  = strlen(avail_suffix);
    if (rest_len > suf_len && strcmp(rest + rest_len - suf_len, avail_suffix) == 0) {
        char friendly[96];
        size_t name_len = rest_len - suf_len;
        if (name_len >= sizeof(friendly)) name_len = sizeof(friendly) - 1;
        memcpy(friendly, rest, name_len);
        friendly[name_len] = '\0';

        int idx = devices_find(friendly);
        if (idx >= 0) {
            bool online;
            if (parse_online(buf, online)) {
                devices_set_avail(idx, online);
                g_status.last_msg_ms = millis();
            }
        }
        return;
    }

    // --- Значения датчика: zigbee2mqtt/<friendly>  (один уровень, без '/') ---
    if (strchr(rest, '/') == nullptr) {
        if (strcmp(rest, "bridge") == 0) return;   // служебное — пропускаем
        int idx = devices_find(rest);
        if (idx >= 0) {
            devices_apply_state_json(idx, buf);
            g_status.last_msg_ms = millis();
        }
    }
}

// ---------------------------------------------------------------------------
//  Подписки (вызывается после успешного connect).
// ---------------------------------------------------------------------------
static void subscribe_all() {
    g_mqtt.subscribe(Z2M_AVAILABILITY_SUB);     // zigbee2mqtt/+/availability
    g_mqtt.subscribe(Z2M_BRIDGE_STATE_TOPIC);   // zigbee2mqtt/bridge/state
    g_mqtt.subscribe(Z2M_BASE "/+");            // zigbee2mqtt/<friendly> (значения)
}

// ---------------------------------------------------------------------------
//  Инициализация
// ---------------------------------------------------------------------------
void net_init() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    g_mqtt.setServer(MQTT_HOST, MQTT_PORT);
    g_mqtt.setCallback(on_mqtt_message);
    g_mqtt.setBufferSize(MQTT_MAX_PACKET_SIZE);
    g_mqtt.setKeepAlive(30);
}

// ---------------------------------------------------------------------------
//  Попытка подключиться к MQTT (с backoff). Неблокирующая.
// ---------------------------------------------------------------------------
static void mqtt_try_connect() {
    if (millis() < g_next_mqtt_attempt) return;

    bool ok;
    if (strlen(MQTT_USER) > 0) {
        ok = g_mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS);
    } else {
        ok = g_mqtt.connect(MQTT_CLIENT_ID);
    }

    if (ok) {
        subscribe_all();
        g_mqtt_backoff = MQTT_RECONNECT_MIN_MS;   // сбрасываем backoff
        log_i("MQTT подключён к %s:%d", MQTT_HOST, MQTT_PORT);
    } else {
        // Экспоненциальный backoff: 2s, 4s, 8s ... до максимума.
        g_next_mqtt_attempt = millis() + g_mqtt_backoff;
        g_mqtt_backoff = min(g_mqtt_backoff * 2, MQTT_RECONNECT_MAX_MS);
        log_w("MQTT не подключился (rc=%d), следующая попытка через %u мс",
              g_mqtt.state(), (unsigned)g_mqtt_backoff);
    }
}

// ---------------------------------------------------------------------------
//  Обслуживание в loop()
// ---------------------------------------------------------------------------
void net_loop() {
    // Wi-Fi статус.
    g_status.wifi_connected = (WiFi.status() == WL_CONNECTED);
    if (g_status.wifi_connected) {
        g_status.wifi_rssi = WiFi.RSSI();
        strncpy(g_status.ip, WiFi.localIP().toString().c_str(), sizeof(g_status.ip) - 1);
        g_status.ip[sizeof(g_status.ip) - 1] = '\0';

        if (!g_mqtt.connected()) {
            g_status.mqtt_connected = false;
            mqtt_try_connect();
        } else {
            g_status.mqtt_connected = true;
            g_mqtt.loop();
        }
    } else {
        g_status.mqtt_connected = false;
        // WiFi.setAutoReconnect берёт реконнект Wi-Fi на себя.
    }
}

const NetStatus& net_status() { return g_status; }

#else  // MOCK_DATA == 1 — заглушки сети для демо-режима «на столе».

void net_init() {}
void net_loop() {}
const NetStatus& net_status() {
    static NetStatus s;   // всё «выключено»; UI покажет ДЕМО-баннер
    return s;
}

#endif  // !MOCK_DATA
