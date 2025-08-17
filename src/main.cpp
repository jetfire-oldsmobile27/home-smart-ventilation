#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "config.h"
#include "storage.h"
#include "controller.h"
#include "web.h"
#include <DHT.h>  

#define RELAY_PIN D1
#define DHT_PIN   D2
#define DHT_TYPE  DHT22

Config cfg;
ESP8266WebServer server(80);

void setup(){
  Serial.begin(115200);
  delay(100);

  if(!storage_begin()){
    Serial.println("LittleFS init failed");
  }
  if(!loadConfig(cfg)){
    Serial.println("No config found, saving defaults");
    saveConfig(cfg);
  } else {
    Serial.println("Config loaded");
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(cfg.wifiSSID.c_str(), cfg.wifiPass.c_str());
  Serial.printf("Connecting to WiFi %s ...\n", cfg.wifiSSID.c_str());
  uint32_t t0 = millis();
  while(WiFi.status() != WL_CONNECTED && millis()-t0 < 20000){
    delay(300); Serial.print(".");
  }
  Serial.println();
  if(WiFi.status() == WL_CONNECTED){
    Serial.printf("IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("WiFi not connected");
  }

  controller_begin(cfg, RELAY_PIN, DHT_PIN, DHT_TYPE);
  web_begin(server, cfg, RELAY_PIN, DHT_PIN);
}

void loop(){
  server.handleClient();
  controller_loop(cfg);
  delay(200);
}
