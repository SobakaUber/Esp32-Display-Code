// ============================================================================
//  strings_ru.h  —  Все тексты интерфейса (по-русски) в одном месте.
//  Хочешь поменять формулировку на экране — правь здесь.
// ============================================================================
#pragma once

// --- Boot-заставка ---
#define S_BOOT_BRAND        "ARASAKA"            // латиницей, глитч-скрамбл
#define S_BOOT_TERMINAL     "SHIELD CORP TERMINAL"
#define S_BOOT_BRAINLINK    "BRAINLINK v2.34.1"
#define S_BOOT_ESTABLISHED  "BRAINLINK ESTABLISHED"
#define S_BOOT_TICKER       "ARASAKA  \xE2\x80\xB9\xE2\x80\xB9\xE2\x80\xB9   \xE2\x80\xBA\xE2\x80\xBA\xE2\x80\xBA  EST. 1915"
#define S_BOOT_TAP          "[ КОСНИСЬ ДЛЯ ВХОДА ]"

// --- Вкладки дашборда ---
#define S_TAB_STATUS        "СТАТУС"
#define S_TAB_SENSORS       "ДАТЧИКИ"
#define S_TAB_SYSTEM        "СИСТЕМА"

// --- Вкладка СТАТУС ---
#define S_STATUS_OK         "СИСТЕМА В НОРМЕ"
#define S_STATUS_ALARM      "ТРЕВОГА"            // далее число
#define S_STATUS_ONLINE     "НА СВЯЗИ"
#define S_STATUS_OFFLINE    "НЕ НА СВЯЗИ"
#define S_STATUS_UNKNOWN    "ОЖИДАНИЕ ДАННЫХ"
#define S_BRIDGE            "МОСТ Z2M"
#define S_WIFI              "WIFI"
#define S_LAST_UPDATE       "ОБНОВЛЕНО"
#define S_NEVER             "—"

// --- Общие состояния ---
#define S_UP                "В НОРМЕ"
#define S_DOWN              "НЕТ"
#define S_YES               "ДА"
#define S_NO                "НЕТ"
#define S_CONNECTED         "ПОДКЛЮЧЕНО"
#define S_DISCONNECTED      "ОТКЛЮЧЕНО"

// --- Вкладка СИСТЕМА ---
#define S_SYS_SERVER        "СЕРВЕР (MQTT)"
#define S_SYS_BRIDGE        "МОСТ ZIGBEE2MQTT"
#define S_SYS_WIFI_RSSI     "WIFI СИГНАЛ"
#define S_SYS_UPTIME        "АПТАЙМ ПАНЕЛИ"
#define S_SYS_IP            "IP ПАНЕЛИ"
#define S_SYS_DEVICES       "УСТРОЙСТВ ВСЕГО"

// --- Оверлей-ТРЕВОГА ---
#define S_ALERT_TITLE       "! ТРЕВОГА !"
#define S_ALERT_LINE        "ЛИНИЯ"
#define S_ALERT_LINE_TODO   "линию (уточни в щите)"   // подстановка вместо TODO
#define S_ALERT_DISMISS     "[ КОСНИСЬ — ПОНЯТНО ]"
#define S_ALERT_OF          "из"

// --- Сетевые баннеры ---
#define S_NO_SERVER         "НЕТ СВЯЗИ С СЕРВЕРОМ"
#define S_RECONNECTING      "ПЕРЕПОДКЛЮЧЕНИЕ..."
#define S_WIFI_CONNECTING   "ПОДКЛЮЧЕНИЕ К WIFI..."

// --- Демо ---
#define S_MOCK_BANNER       "ДЕМО-РЕЖИМ (MOCK)"
