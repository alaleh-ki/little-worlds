#pragma once

#include <U8g2lib.h>

extern U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2;

enum class Input { None, Primary, Secondary, Navigate, Home };

void beginHardware();
void prepareDisplay(const u8g2_cb_t* rotation);
void discardInput(bool includeDebouncing = false);
Input readInput(unsigned long now, bool inApp, unsigned long debounceMs);
