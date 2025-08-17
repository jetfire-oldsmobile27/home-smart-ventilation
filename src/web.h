#pragma once
#include "config.h"
#include <ESP8266WebServer.h>

void web_begin(ESP8266WebServer &server, Config &cfg, uint8_t relayPin, uint8_t dhtPin);
