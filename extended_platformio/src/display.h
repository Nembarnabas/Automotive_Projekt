#pragma once
// display.h — SSD1306 OLED status display via U8g2, shows mode, overlays, turn signal state and ADC debug
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "config.h"
#include "inputs.h"
#include "lighting.h"
#include "turnsignal.h"
#include "state.h"

// try U8G2_SSD1306_128X64_NONAME_F_HW_I2C with second arg 0x3D if screen stays blank
U8G2_SSD1306_128X64_NONAME_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

namespace Display {
  static bool _showAdc = false;

  void begin() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    if (!display.begin()) {
      // try swapped pins
      Wire.begin(PIN_I2C_SCL, PIN_I2C_SDA);
      display.begin();
    }
    display.setFont(u8g2_font_6x10_tf);
  }

  void toggleAdc() { _showAdc = !_showAdc; }

  static const char* _modeName(BaseMode m) {
    switch (m) {
      case BaseMode::OFF:      return "OFF";
      case BaseMode::AUTO:     return "AUTO";
      case BaseMode::POSITION: return "POSITION";
      case BaseMode::LOWBEAM:  return "LOW BEAM";
      default:                 return "?";
    }
  }

  static const char* _patternName(TurnPattern p) {
    switch (p) {
      case TurnPattern::SEQUENTIAL:      return "SEQ";
      case TurnPattern::SEMI_SEQUENTIAL: return "SEMI";
      case TurnPattern::TRADITIONAL:     return "TRAD";
      default:                           return "?";
    }
  }

  void update(const Inputs &in) {
    const State::SystemState &s = State::get();

    display.clearBuffer();
    display.setFont(u8g2_font_6x10_tf);

    if (_showAdc) {
      // ADC debug screen
      display.setCursor(0, 10); display.printf("LIGHT: %4d", in.rawLight);
      display.setCursor(0, 24); display.printf("STEER: %4d", in.rawSteer);
      display.setCursor(0, 38); display.printf("SPEED: %4d", in.rawSpeed);
      display.setCursor(0, 52); display.print("[ADC DEBUG]");
    } else {
      // main status screen

      // line 1 — base mode
      display.setCursor(0, 10);
      display.printf("MODE: %s", _modeName(s.baseMode));

      // line 2 — overlays
      display.setCursor(0, 24);
      display.printf("%s %s %s %s",
        s.highBeam ? "HB"  : "--",
        s.fog      ? "FOG" : "---",
        s.brake    ? "BRK" : "---",
        s.reverse  ? "REV" : "---");

      // line 3 — turn signal direction + pattern
      display.setCursor(0, 38);
      if (s.hazard)          display.printf("HAZARD  [%s]", _patternName(s.turnPattern));
      else if (s.turnLeft)   display.printf("<< LEFT [%s]", _patternName(s.turnPattern));
      else if (s.turnRight)  display.printf("RIGHT>> [%s]", _patternName(s.turnPattern));
      else                   display.print("--");

      // line 4 — ignition indicator
      display.setCursor(0, 52);
      display.printf("IGN: %s", in.ignition ? "ON" : "OFF");
    }

    display.sendBuffer();
  }
}
