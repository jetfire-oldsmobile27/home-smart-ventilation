#include "controller.h"
#include <DHT.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <JC_Sunrise.h>
#include <ctime>

static uint8_t RELAY_PIN;
static DHT *dht;
static WiFiUDP ntpUDP;
static NTPClient timeClient(ntpUDP, "pool.ntp.org", 0, 60*1000);

static bool relayState = false;
static uint32_t lastChangeMs = 0;
static float lastHumidity = NAN;

static inline void applyRelay(bool on, const Config &cfg){
  if(cfg.relayActiveLow) digitalWrite(RELAY_PIN, on ? LOW : HIGH);
  else digitalWrite(RELAY_PIN, on ? HIGH : LOW);
  relayState = on;
}

static inline bool canToggle(bool targetOn, const Config &cfg){
  uint32_t now = millis();
  if(targetOn && !relayState) return (now - lastChangeMs) >= cfg.minOffMs;
  if(!targetOn && relayState) return (now - lastChangeMs) >= cfg.minOnMs;
  return false;
}

time_t controller_getEpoch(){
  return timeClient.getEpochTime();
}

void controller_begin(const Config &cfg, uint8_t relayPin, uint8_t dhtPin, uint8_t dhtType){
  RELAY_PIN = relayPin;
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, cfg.relayActiveLow ? HIGH : LOW);
  dht = new DHT(dhtPin, dhtType);
  dht->begin();
  timeClient.begin();
  delay(10);
}

static int localMinutesOfDay(time_t epoch, int tzOffsetMin){
  time_t localEpoch = epoch + (time_t)tzOffsetMin * 60;
  int secOfDay = (int)(localEpoch % 86400);
  if(secOfDay < 0) secOfDay += 86400;
  return secOfDay / 60;
}

static bool inSchedule(const Config &cfg, time_t epoch){
  int nowM = localMinutesOfDay(epoch, cfg.tzOffsetMin);
  int onM = cfg.schedOnHour*60 + cfg.schedOnMin;
  int offM = cfg.schedOffHour*60 + cfg.schedOffMin;
  if(onM <= offM) return nowM >= onM && nowM < offM;
  else return nowM >= onM || nowM < offM;
}

static bool inSunWindow(const Config &cfg, time_t epoch){
  time_t localEpoch = epoch + (time_t)cfg.tzOffsetMin * 60;
  JC_Sunrise sun((float)cfg.latitude, (float)cfg.longitude, JC_Sunrise::officialZenith);

  int riseHHMM = -1, setHHMM = -1;
  sun.calculate(localEpoch, cfg.tzOffsetMin, riseHHMM, setHHMM);
  if(riseHHMM < 0 || setHHMM < 0) return false;

  int riseMin = (riseHHMM / 100) * 60 + (riseHHMM % 100);
  int setMin  = (setHHMM  / 100) * 60 + (setHHMM  % 100);
  riseMin = (riseMin % 1440 + 1440) % 1440;
  setMin  = (setMin  % 1440 + 1440) % 1440;

  int nowM = localMinutesOfDay(epoch, cfg.tzOffsetMin);
  if(riseMin <= setMin) return nowM >= riseMin && nowM < setMin;
  else return nowM >= riseMin || nowM < setMin;
}

void controller_loop(Config &cfg){
  timeClient.update();
  time_t epoch = timeClient.getEpochTime();

  bool target = false;
  switch(cfg.mode){
    case MODE_MANUAL: target = cfg.manualOn; break;
    case MODE_SCHEDULE: target = inSchedule(cfg, epoch); break;
    case MODE_SUN: target = inSunWindow(cfg, epoch); break;
    case MODE_HUMIDITY: {
      float h = dht->readHumidity();
      if(!isnan(h)) lastHumidity = h;
      else h = lastHumidity;
      if(isnan(h)) break;
      if(!relayState && h >= cfg.humidityOn) target = true;
      else if(relayState && h > cfg.humidityOff) target = true;
      else target = false;
    } break;
  }

  if(target != relayState){
    if(canToggle(target, cfg)){
      applyRelay(target, cfg);
      lastChangeMs = millis();
    }
  }
}

bool controller_relayState(){ return relayState; }
float controller_lastHumidity(){ return lastHumidity; }
