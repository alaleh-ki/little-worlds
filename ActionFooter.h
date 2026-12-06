#pragma once

#include "Hardware.h"

inline void drawActionFooter(const char* left, const char* right) {
  const uint8_t* previousFont = u8g2.getU8g2()->font;
  u8g2.setFont(u8g2_font_4x6_tr);

  constexpr int inset = 2;
  const int baseline = u8g2.getDisplayHeight() - 3;
  int rightX = u8g2.getDisplayWidth() - inset;
  if (right) {
    rightX -= u8g2.getStrWidth(right);
    if (rightX >= inset) {
      u8g2.drawStr(rightX, baseline, right);
    }
  }
  if (left && inset + u8g2.getStrWidth(left) + inset <= rightX) {
    u8g2.drawStr(inset, baseline, left);
  }

  u8g2.setFont(previousFont);
}
