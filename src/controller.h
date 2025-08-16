#pragma once
#include "config.h"
#include <Arduino.h>

void controller_begin(const Config &cfg, uint8_t relayPin, uint8_t dhtPin, uint8_t dhtType);
void controller_loop(Config &cfg);
bool controller_relayState();
float controller_lastHumidity();
time_t controller_getEpoch();
