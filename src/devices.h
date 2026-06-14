// ============================================================================
//  src/devices.h  —  РАНТАЙМ-состояние устройств (логика).
//
//  Здесь живёт текущее состояние каждого устройства из таблицы
//  include/devices.h: на связи / не на связи, значения датчиков, тревоги.
//
//  Данные приходят из MQTT (net_mqtt.cpp) либо из MOCK-генератора (этот файл).
// ============================================================================
#pragma once

#include <Arduino.h>
#include "../include/devices.h"   // таблица устройств (DeviceDef, DEVICE_DEFS)

// Доступность устройства (дебаунсенная, «чистовая»).
enum Avail {
    AVAIL_UNKNOWN,   // ещё не получали данных — это НЕ тревога
    AVAIL_ONLINE,
    AVAIL_OFFLINE,
};

// Опциональные значения с датчика (показываем, если приходят).
struct SensorValue {
    bool  has_occupancy = false; bool  occupancy = false;
    bool  has_leak      = false; bool  leak      = false;
    bool  has_smoke     = false; bool  smoke     = false;
    bool  has_contact   = false; bool  contact   = false;
    bool  has_battery   = false; int   battery   = 0;     // %
    bool  has_temp      = false; float temperature = 0.0; // °C
};

// Текущее состояние одного устройства.
struct DeviceRuntime {
    Avail    avail        = AVAIL_UNKNOWN;  // дебаунсенное состояние
    uint32_t avail_since  = 0;              // когда avail стало текущим (ms)
    uint32_t last_seen    = 0;              // последний пакет availability (ms)

    Avail    raw_avail    = AVAIL_UNKNOWN;  // «сырое» значение до дебаунса
    uint32_t raw_since    = 0;

    bool     alarm        = false;          // offline дольше порога
    bool     acknowledged = false;          // пользователь нажал «понятно»

    SensorValue val;
};

struct DeviceCounts {
    int online  = 0;
    int offline = 0;
    int unknown = 0;
    int alarms  = 0;   // активных тревог (alarm == true)
};

// --- Жизненный цикл ---
void devices_init();
void devices_tick();          // пересчёт дебаунса и тревог; зовётся из loop()

// --- Ввод данных (вызывает net_mqtt или MOCK) ---
int  devices_find(const char* friendly_name);                 // индекс или -1
void devices_set_avail(int idx, bool online);                 // из .../availability
void devices_apply_state_json(int idx, const char* payload);  // значения датчика

// --- Чтение для UI ---
size_t               devices_count();
const DeviceDef&     devices_def(int idx);
const DeviceRuntime& devices_rt(int idx);
DeviceCounts         devices_counts();

// Совет с подставленным номером линии ({LINE} -> реальный номер).
void devices_advice(int idx, char* out, size_t out_len);

// --- Тревоги / оверлей ---
// Заполняет out[] индексами активных (alarm && !acknowledged) тревог.
int  devices_active_alarms(int* out, int max);
void devices_ack(int idx);     // «понятно» по конкретному устройству
void devices_ack_all();

// Флаг «что-то изменилось» — чтобы UI обновлялся только при необходимости.
bool devices_dirty();
void devices_clear_dirty();

// --- MOCK-режим (демо без живого дома) ---
#if MOCK_DATA
void devices_mock_init();
void devices_mock_tick();
#endif
