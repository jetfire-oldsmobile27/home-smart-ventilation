#pragma once
#include <Arduino.h>


#define WIFI_MODE_CLIENT  // Работает как клиент (подключается к сети)
//#define WIFI_MODE_AP    // Работает как точка доступа
/*
Обязательно создать файл с секретом:
#ifndef SECRETS_H
#define SECRETS_H

#define WIFI_SSID  "MyLocalSSID"
#define WIFI_PASS  "SuperSecretPassword"

#define AP_SSID    "Точка-доступа"
#define AP_PASS    "vent1234"

#endif // SECRETS_H
*/
#include "secrets.h"

/*
  config.h — конфигурация по умолчанию.
  Значения по умолчанию загружены для: Россия, Липецк, Липецкая обл.
  (координаты/таймзона: см. комментарии ниже).
*/

/*
  Примечание по сохранению:
  - При старте программа вызывает loadConfig(cfg) и, если есть /config.json в LittleFS,
    подгружает значения из него — эти дефолты будут заменены.
  - Поэтому менять локальные параметры (SSID, пороги, координаты и т.п.) можно через веб
    без перепрошивки — просто сохранить в UI.
*/

// Режимы работы
enum Mode {
  MODE_MANUAL   = 0, // Ручной режим — управление по manualOn
  MODE_SCHEDULE = 1, // По расписанию (schedOnHour/schedOnMin ..)
  MODE_SUN      = 2, // По солнцу (между рассветом и закатом)
  MODE_HUMIDITY = 3  // Авто по влажности
};

struct Config {

  // ---------------- Общее ----------------
  // Имя устройства (используется в UI/логах)
  // editable via web: да
  String deviceName = "Вентилятор-Липецк";

  // Режим по умолчанию — авто по влажности
  // editable via web: да
  Mode mode = MODE_HUMIDITY;


  // ---------------- Manual ----------------
  // Ручное включение (актуально при MODE_MANUAL)
  // editable via web: да
  bool manualOn = false;


  // ---------------- Schedule ----------------
  // Время включения/выключения (локальное время; часы 0..23, минуты 0..59)
  // editable via web: да
  int schedOnHour  = 8;
  int schedOnMin   = 0;
  int schedOffHour = 20;
  int schedOffMin  = 0;
  // Если ON > OFF — интервал через полночь поддерживается автоматически


  // ---------------- Sun (рассвет/закат) ----------------
  // По умолчанию использованы координаты центра Липецка:
  // latitude  = 52.61220  (градусы, север положительный)
  // longitude = 39.59812  (градусы, восток положительный)
  // Источники: справочные карты / данные по городу. :contentReference[oaicite:2]{index=2}
  // editable via web: да (можно указать более точные координаты вашего объекта)
  double latitude  = 52.61220;
  double longitude = 39.59812;

  // Смещение локального времени от UTC в минутах.
  // Для Липецка (MSK) — UTC+3 => 3*60 = 180 минут. Россия сейчас без DST.
  // editable via web: да
  int tzOffsetMin = 180;

  // Смещения ON/OFF относительно рассвета/заката (в минутах, могут быть отрицательными)
  // editable via web: да
  int sunOnOffsetMin  = 0;
  int sunOffOffsetMin = 0;


  // ---------------- Humidity (влажность) ----------------
  // Порог включения (в % относительной влажности)
  // editable via web: да
  float humidityOn  = 70.0;

  // Порог выключения (гистерезис). Обычно < humidityOn.
  // editable via web: да
  float humidityOff = 60.0;

  // Инерционность / защита реле: минимальное время ВКЛ / ВЫКЛ (в миллисекундах)
  // По умолчанию 5 минут (в миллисекундах)
  // editable via web: да (в UI вводятся минуты, затем переводятся в ms)
  uint32_t minOnMs  = 5UL*60UL*1000UL;
  uint32_t minOffMs = 5UL*60UL*1000UL;


  // ---------------- Hardware ----------------
  // Логика реле: true => активный LOW (LOW = включено), false => активный HIGH
  // editable via web: да
  bool relayActiveLow = true;


  String wifiSSID = String(WIFI_SSID);
  String wifiPass = String(WIFI_PASS);


  // ---------------------------------------------------
  // Примечание: compile-time vs runtime настройки
  // ---------------------------------------------------
  /*
    В текущей проектной структуре (как в main.cpp):
    - ПИНЫ (RELAY_PIN, DHT_PIN) и тип сенсора (DHT_TYPE) обычно находятся в main.cpp как #define
      => Эти значения **compile-time**: чтобы их изменить, надо изменить код и перепрошить.
    - Все поля в этой структуре помечены выше как "editable via web: yes" — они сохраняются в LittleFS
      и не требуют перепрошивки при изменении.

    Если вы хотите сделать пины и тип датчика настраиваемыми через веб — просто
    перенесите их в структуру Config (например: int relayPin; int dhtPin; int dhtType;)
    и в controller_begin() используйте cfg.relayPin и т.д. Тогда их можно менять через config.json.
  */
};
