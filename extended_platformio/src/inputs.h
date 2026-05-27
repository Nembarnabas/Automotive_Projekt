#pragma once
// inputs.h — reads HC165 shift register and ADC inputs, exposes named Inputs struct each loop tick
#include <Arduino.h>
#include "config.h"

extern void tpicRestore();

// --- ADC config ---
#define ADC_MAX          4095
#define LIGHT_THRESHOLD  2000  // photoresistor threshold for AUTO mode (adjust to taste)
#define LIGHT_HYSTERESIS  150  // deadband around threshold to prevent flickering
#define STEER_THRESHOLD  1500  // steering pot deadband edge (center = ~2048)
#define DEBOUNCE_MS      50

struct Inputs {
  bool ignition;

  // main light switch (4-position, mutually exclusive)
  bool mainOff;
  bool mainAuto;
  bool mainPosition;
  bool mainLowBeam;

  // turn signal switch (3-position)
  bool turnLeft;
  bool turnRight;

  // latching buttons
  bool hazard;
  bool highBeam;
  bool fog;

  // momentary buttons (debounced)
  bool brake;
  bool reverse;
  bool patternSelect;
  bool patternSelectPressed;  // true for one loop tick on rising edge

  // ADC
  int   rawLight;    // 0-4095
  int   rawSteer;    // 0-4095
  int   rawSpeed;    // 0-4095
  bool  autoDark;    // true when light level is below threshold
  bool  steerLeft;   // true when steering pot is left of deadband
  bool  steerRight;  // true when steering pot is right of deadband
  float speedDuty;   // 0.0 - 1.0
};

namespace InputReader {
  static uint16_t _raw = 0;
  static bool _lastPatternSelect = false;
  static bool _autoDark = false;
  static unsigned long _brakeDebounce = 0;
  static unsigned long _reverseDebounce = 0;
  static unsigned long _patternDebounce = 0;
  static bool _brakeState = false;
  static bool _reverseState = false;
  static bool _patternState = false;

  static bool _bit(int pos) {
    return (_raw >> pos) & 1;
  }

  static bool _debounce(bool raw, bool &state, unsigned long &last) {
    if (raw != state && millis() - last > DEBOUNCE_MS) {
      state = raw;
      last = millis();
    }
    return state;
  }

  void read(Inputs &in) {
    digitalWrite(PIN_HC165_SHLD, LOW);
    delayMicroseconds(1);
    digitalWrite(PIN_HC165_SHLD, HIGH);
    _raw = 0;
    for (int i = 15; i >= 0; i--) {
      _raw |= (digitalRead(PIN_HC165_QH) << i);
      digitalWrite(PIN_SHIFT_CLK, HIGH);
      digitalWrite(PIN_SHIFT_CLK, LOW);
    }

    // restore TPIC shift register corrupted by shared clock
    tpicRestore();

    in.ignition     = _bit(IN_IGNITION);
    in.mainOff      = _bit(IN_MAIN_OFF);
    in.mainAuto     = _bit(IN_MAIN_AUTO);
    in.mainPosition = _bit(IN_MAIN_POSITION);
    in.mainLowBeam  = _bit(IN_MAIN_LOWBEAM);
    in.turnLeft     = _bit(IN_TURN_LEFT);
    in.turnRight    = _bit(IN_TURN_RIGHT);
    in.hazard       = _bit(IN_HAZARD);
    in.highBeam     = _bit(IN_HIGHBEAM);
    in.fog          = _bit(IN_FOG);

    in.brake         = _debounce(_bit(IN_BRAKE),          _brakeState,   _brakeDebounce);
    in.reverse       = _debounce(_bit(IN_REVERSE),        _reverseState, _reverseDebounce);
    in.patternSelect = _debounce(_bit(IN_PATTERN_SELECT), _patternState, _patternDebounce);

    in.patternSelectPressed = in.patternSelect && !_lastPatternSelect;
    _lastPatternSelect = in.patternSelect;

    in.rawLight  = analogRead(PIN_ADC_LIGHT);
    in.rawSteer  = analogRead(PIN_ADC_STEER);
    in.rawSpeed  = analogRead(PIN_ADC_SPEED);
    in.autoDark  = _autoDark;
    if (_autoDark  && in.rawLight > LIGHT_THRESHOLD + LIGHT_HYSTERESIS) _autoDark = false;
    if (!_autoDark && in.rawLight < LIGHT_THRESHOLD - LIGHT_HYSTERESIS) _autoDark = true;
    in.autoDark   = _autoDark;
    in.steerLeft  = in.rawSteer < (ADC_MAX / 2 - STEER_THRESHOLD / 2);
    in.steerRight = in.rawSteer > (ADC_MAX / 2 + STEER_THRESHOLD / 2);
    in.speedDuty  = (float)in.rawSpeed / ADC_MAX;
  }
}
