#pragma once
// turnsignal.h — non-blocking WS2812B turn signal animator with selectable patterns and pot speed control
#define TURN_SPEED_MIN_MS  17   // fastest step — gives ~120 BPM full cycle
#define TURN_SPEED_MAX_MS  100  // slowest step — gives ~60 BPM full cycle
#define TURN_OFF_MS        400  // pause between cycles (fixed, per regulation)

#define TURN_COLOR_R  255
#define TURN_COLOR_G  80
#define TURN_COLOR_B  0

enum class TurnPattern { SEQUENTIAL, SEMI_SEQUENTIAL, TRADITIONAL, COUNT };

namespace TurnSignal {
  static TurnPattern _pattern  = TurnPattern::SEQUENTIAL;
  static int         _step     = 0;
  static bool        _offPhase = false;
  static unsigned long _lastTick = 0;

  template<typename T>
  static void _clearStrip(NeoPixelBus<NeoGrbFeature, T> &strip) {
    strip.ClearTo(RgbColor(0));
    strip.Show();
  }

  template<typename T>
  static void _applyPattern(NeoPixelBus<NeoGrbFeature, T> &strip, int step) {
    strip.ClearTo(RgbColor(0));
    RgbColor amber(TURN_COLOR_R, TURN_COLOR_G, TURN_COLOR_B);

    switch (_pattern) {
      case TurnPattern::SEQUENTIAL:
        strip.SetPixelColor(step, amber);
        break;
      case TurnPattern::SEMI_SEQUENTIAL:
        for (int i = 0; i <= step; i++)
          strip.SetPixelColor(i, amber);
        break;
      case TurnPattern::TRADITIONAL:
        strip.ClearTo(amber);  // all on at once, off phase handles the off half
        break;
      default: break;
    }
    strip.Show();
  }

  static int _stepCount() {
    return (_pattern == TurnPattern::TRADITIONAL) ? 1 : STRIP_LED_COUNT;
  }

  static unsigned long _stepInterval(float duty) {
    return (unsigned long)(TURN_SPEED_MAX_MS - duty * (TURN_SPEED_MAX_MS - TURN_SPEED_MIN_MS));
  }

  void cyclePattern() {
    _pattern = (TurnPattern)(((int)_pattern + 1) % (int)TurnPattern::COUNT);
    _step = 0;
    _offPhase = false;
    Serial.printf("Turn pattern: %d\n", (int)_pattern);
  }

  void update(const Inputs &in,
              NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt0Ws2812xMethod> &stripLeft,
              NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt1Ws2812xMethod> &stripRight)
  {
    bool active = in.ignition && (in.turnLeft || in.turnRight || in.hazard);

    if (!active) {
      _clearStrip(stripLeft);
      _clearStrip(stripRight);
      _step = 0;
      _offPhase = false;
      return;
    }

    unsigned long interval = _offPhase ? TURN_OFF_MS : _stepInterval(in.speedDuty);

    if (millis() - _lastTick < interval) return;
    _lastTick = millis();

    if (_offPhase) {
      _clearStrip(stripLeft);
      _clearStrip(stripRight);
      _offPhase = false;
      _step = 0;
      return;
    }

    if (in.turnLeft || in.hazard)  _applyPattern(stripLeft,  _step);
    if (in.turnRight || in.hazard) _applyPattern(stripRight, _step);

    _step++;
    if (_step >= _stepCount()) {
      _step = 0;
      _offPhase = true;
    }
  }

  TurnPattern currentPattern() { return _pattern; }
}
