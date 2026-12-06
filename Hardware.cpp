#include "Hardware.h"

#include <Wire.h>

U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

namespace {
enum class Edge { None, Pressed, Released };

struct Button {
  uint8_t pin;
  int raw;
  int stable;
  unsigned long changedAt;
  bool pending;
  bool ignorePress;

  void begin(unsigned long now) {
    pinMode(pin, INPUT_PULLUP);
    raw = stable = digitalRead(pin);
    changedAt = now;
    pending = false;
    ignorePress = false;
  }

  Edge update(unsigned long now, unsigned long debounceMs) {
    const int sample = digitalRead(pin);
    if (sample != raw) {
      raw = sample;
      changedAt = now;
    }
    if (raw == HIGH && now - changedAt >= debounceMs) {
      ignorePress = false;
    }
    if (raw == stable || now - changedAt < debounceMs) {
      return Edge::None;
    }
    stable = raw;
    return stable == LOW ? Edge::Pressed : Edge::Released;
  }
};

Button primary = {4};
Button secondary = {3};
Button navigate = {5};
bool shortcutHeld = false;
}

void beginHardware() {
  const unsigned long now = millis();
  primary.begin(now);
  secondary.begin(now);
  navigate.begin(now);

  Wire.begin(8, 9);
  u8g2.setI2CAddress(0x3C << 1);
  u8g2.begin();
  randomSeed(analogRead(0));
}

void prepareDisplay(const u8g2_cb_t* rotation) {
  u8g2.setDisplayRotation(rotation);
  u8g2.setMaxClipWindow();
  u8g2.setDrawColor(1);
  u8g2.setBitmapMode(0);
  u8g2.setFontMode(0);
  u8g2.setFontDirection(0);
  u8g2.setFontPosBaseline();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.clearBuffer();
}

void discardInput(bool includeDebouncing) {
  primary.pending = false;
  secondary.pending = false;
  if (includeDebouncing) {
    primary.ignorePress = primary.raw == LOW;
    secondary.ignorePress = secondary.raw == LOW;
  }
}

Input readInput(unsigned long now, bool inApp, unsigned long debounceMs) {
  const Edge mainEdge = primary.update(now, debounceMs);
  const Edge backEdge = secondary.update(now, debounceMs);
  const Edge navEdge = navigate.update(now, 30);

  if (shortcutHeld) {
    if (primary.stable == HIGH && secondary.stable == HIGH) {
      shortcutHeld = false;
    }
    return Input::None;
  }

  if (inApp && primary.stable == LOW && secondary.stable == LOW) {
    shortcutHeld = true;
    discardInput();
    return Input::Home;
  }

  if (!inApp) {
    if (mainEdge == Edge::Pressed) {
      return Input::Primary;
    }
    return navEdge == Edge::Pressed ? Input::Navigate : Input::None;
  }

  // Wait for release so a second button can complete the shortcut.
  if (mainEdge == Edge::Pressed) {
    primary.pending = !primary.ignorePress;
  }
  if (backEdge == Edge::Pressed) {
    secondary.pending = !secondary.ignorePress;
  }
  const bool mainReleased = mainEdge == Edge::Released && primary.pending;
  const bool backReleased = backEdge == Edge::Released && secondary.pending;
  if (mainEdge == Edge::Released) {
    primary.pending = false;
  }
  if (backEdge == Edge::Released) {
    secondary.pending = false;
  }

  if (mainReleased) {
    return Input::Primary;
  }
  return backReleased ? Input::Secondary : Input::None;
}
