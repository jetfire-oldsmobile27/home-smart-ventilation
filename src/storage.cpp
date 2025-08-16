#include "storage.h"
#include <LittleFS.h>
#include <ArduinoJson.h>

bool storage_begin(){
  if(!LittleFS.begin()) return false;
  return true;
}

bool loadConfig(Config &cfg){
  if(!LittleFS.exists("/config.json")) return false;
  File f = LittleFS.open("/config.json","r");
  if(!f) return false;
  StaticJsonDocument<1024> doc;
  auto err = deserializeJson(doc, f);
  f.close();
  if(err) return false;

  cfg.deviceName = String((const char*) (doc["deviceName"] | cfg.deviceName.c_str()));
  cfg.mode = (Mode)(doc["mode"] | (int)cfg.mode);
  cfg.manualOn = doc["manualOn"] | cfg.manualOn;

  cfg.schedOnHour = doc["schedOnHour"] | cfg.schedOnHour;
  cfg.schedOnMin  = doc["schedOnMin"]  | cfg.schedOnMin;
  cfg.schedOffHour= doc["schedOffHour"]| cfg.schedOffHour;
  cfg.schedOffMin = doc["schedOffMin"] | cfg.schedOffMin;

  cfg.latitude = doc["latitude"] | cfg.latitude;
  cfg.longitude = doc["longitude"] | cfg.longitude;
  cfg.tzOffsetMin = doc["tzOffsetMin"] | cfg.tzOffsetMin;
  cfg.sunOnOffsetMin = doc["sunOnOffsetMin"] | cfg.sunOnOffsetMin;
  cfg.sunOffOffsetMin = doc["sunOffOffsetMin"] | cfg.sunOffOffsetMin;

  cfg.humidityOn = doc["humidityOn"] | cfg.humidityOn;
  cfg.humidityOff= doc["humidityOff"]| cfg.humidityOff;
  cfg.minOnMs = doc["minOnMs"] | cfg.minOnMs;
  cfg.minOffMs= doc["minOffMs"]| cfg.minOffMs;

  cfg.relayActiveLow = doc["relayActiveLow"] | cfg.relayActiveLow;

  cfg.wifiSSID = String((const char*)(doc["wifiSSID"] | cfg.wifiSSID.c_str()));
  cfg.wifiPass = String((const char*)(doc["wifiPass"] | cfg.wifiPass.c_str()));

  return true;
}

bool saveConfig(const Config &cfg){
  StaticJsonDocument<1024> doc;
  doc["deviceName"] = cfg.deviceName;
  doc["mode"] = (int)cfg.mode;
  doc["manualOn"] = cfg.manualOn;

  doc["schedOnHour"] = cfg.schedOnHour;
  doc["schedOnMin"]  = cfg.schedOnMin;
  doc["schedOffHour"]= cfg.schedOffHour;
  doc["schedOffMin"] = cfg.schedOffMin;

  doc["latitude"] = cfg.latitude;
  doc["longitude"]= cfg.longitude;
  doc["tzOffsetMin"] = cfg.tzOffsetMin;
  doc["sunOnOffsetMin"] = cfg.sunOnOffsetMin;
  doc["sunOffOffsetMin"]= cfg.sunOffOffsetMin;

  doc["humidityOn"] = cfg.humidityOn;
  doc["humidityOff"]= cfg.humidityOff;
  doc["minOnMs"] = cfg.minOnMs;
  doc["minOffMs"]= cfg.minOffMs;

  doc["relayActiveLow"] = cfg.relayActiveLow;

  doc["wifiSSID"] = cfg.wifiSSID;
  doc["wifiPass"] = cfg.wifiPass;

  File f = LittleFS.open("/config.json","w");
  if(!f) return false;
  serializeJson(doc, f);
  f.close();
  return true;
}
