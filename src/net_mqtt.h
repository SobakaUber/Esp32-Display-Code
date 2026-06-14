// ============================================================================
//  src/net_mqtt.h  —  Wi-Fi + MQTT (PubSubClient).
//
//  Панель читает доступность устройств НАПРЯМУЮ из брокера Mosquitto.
//  Никакого Home Assistant. Только zigbee2mqtt-темы.
//
//  Всё неблокирующее: net_loop() вызывается каждую итерацию loop().
// ============================================================================
#pragma once

#include <Arduino.h>

// Сводный статус сети для вкладок СТАТУС/СИСТЕМА.
struct NetStatus {
    bool     wifi_connected = false;
    int      wifi_rssi      = 0;       // dBm
    bool     mqtt_connected = false;   // «сервер жив» = факт MQTT connected
    bool     bridge_online  = false;   // состояние моста zigbee2mqtt
    bool     bridge_known   = false;   // получали ли мы вообще статус моста
    uint32_t last_msg_ms    = 0;       // когда последний раз пришли данные
    char     ip[16]         = "—";
};

void              net_init();           // запустить Wi-Fi + MQTT
void              net_loop();           // обслуживание (неблокирующее)
const NetStatus&  net_status();
