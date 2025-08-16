#pragma once
#include "config.h"
#include <Arduino.h>

bool storage_begin();
bool loadConfig(Config &cfg);
bool saveConfig(const Config &cfg);
