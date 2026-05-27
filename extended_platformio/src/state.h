#pragma once
// state.h — system state machine, resolves conflicts between modes and overlays, drives all outputs
#include <Arduino.h>
#include <NeoPixelBus.h>
#include "config.h"
#include "inputs.h"
#include "lighting.h"
#include "turnsignal.h"

extern void tpicWriteCached(uint16_t);
extern void tpicRestore();

namespace State {
  struct SystemState {
    BaseMode    baseMode;
    bool        highBeam;
    bool        fog;
    bool        brake;
    bool        reverse;
    bool        cornerLeft;
    bool        cornerRight;
    bool        turnLeft;
    bool        turnRight;
    bool        hazard;
    TurnPattern turnPattern;
  };

  static SystemState _state = {};

  void update(const Inputs &in) {
    _state.baseMode    = Lighting::resolveMode(in);
    _state.fog         = in.fog;
    _state.brake       = in.brake;
    _state.reverse     = in.reverse;
    _state.cornerLeft  = in.steerLeft;
    _state.cornerRight = in.steerRight;

    // hazard overrides turn signals
    if (in.hazard) {
      _state.hazard    = true;
      _state.turnLeft  = false;
      _state.turnRight = false;
    } else {
      _state.hazard    = false;
      _state.turnLeft  = in.turnLeft;
      _state.turnRight = in.turnRight;
    }

    // high beam only active when ignition on and low beam or auto mode is active
    _state.highBeam = in.highBeam && in.ignition &&
                      (_state.baseMode == BaseMode::LOWBEAM ||
                       _state.baseMode == BaseMode::AUTO);

    if (in.patternSelectPressed)
      TurnSignal::cyclePattern();

    _state.turnPattern = TurnSignal::currentPattern();
  }

  void apply(const Inputs &in,
             NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt0Ws2812xMethod> &stripLeft,
             NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt1Ws2812xMethod> &stripRight)
  {
    // build TPIC output word
    uint16_t out = Lighting::baseOutputs(in);

    if (_state.highBeam) {
      out &= ~(1 << OUT_FRONT_LOWBEAM);
      out |=  (1 << OUT_FRONT_HIGHBEAM);
    }
    if (_state.fog) {
      out |= (1 << OUT_FRONT_FOG);
      out |= (1 << OUT_REAR_FOG);
    }
    if (_state.brake)       out |= (1 << OUT_REAR_BRAKE);
    if (_state.reverse)     out |= (1 << OUT_REAR_REVERSE);
    // cornering disabled until ADC interference is resolved
    // if (_state.cornerLeft)  out |= (1 << OUT_FRONT_CORNER_L);
    // if (_state.cornerRight) out |= (1 << OUT_FRONT_CORNER_R);

    tpicWriteCached(out);

    // drive strips
    TurnSignal::update(in, stripLeft, stripRight);
  }

  void print() {
    Serial.printf("mode=%d HB=%d FOG=%d BRK=%d REV=%d | L=%d R=%d HAZ=%d pat=%d\n",
      (int)_state.baseMode,
      _state.highBeam, _state.fog, _state.brake, _state.reverse,
      _state.turnLeft, _state.turnRight, _state.hazard,
      (int)_state.turnPattern);
  }

  const SystemState& get() { return _state; }
}
