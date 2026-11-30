#pragma once
#include "Arduino.h"
#define UPDATE_SIZE_UNKNOWN 0xFFFFFFFF
struct UpdateClass { bool begin(size_t); size_t write(uint8_t*, size_t); bool end(bool = false); void abort(); const char *errorString(); bool isRunning(); };
extern UpdateClass Update;
