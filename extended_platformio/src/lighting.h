#pragma once
// lighting.h — resolves base lighting mode from inputs and builds the base TPIC output word
#include <Arduino.h>
#include "config.h"
#include "inputs.h"

enum class BaseMode { OFF, AUTO, POSITION, LOWBEAM };

namespace Lighting {
  static BaseMode _currentMode = BaseMode::OFF;

  BaseMode resolveMode(const Inputs &in) {
    if (!in.ignition)   return BaseMode::OFF;
    if (in.mainLowBeam) return BaseMode::LOWBEAM;
    if (in.mainPosition)return BaseMode::POSITION;
    if (in.mainAuto)    return BaseMode::AUTO;
    return BaseMode::OFF;
  }

  uint16_t baseOutputs(const Inputs &in) {
    _currentMode = resolveMode(in);

    BaseMode effective = _currentMode;
    if (effective == BaseMode::AUTO)
      effective = in.autoDark ? BaseMode::LOWBEAM : BaseMode::POSITION;

    uint16_t out = 0;

    switch (effective) {
      case BaseMode::LOWBEAM:
        out |= (1 << OUT_FRONT_LOWBEAM);
        out |= (1 << OUT_FRONT_DRL);
        // fall through — low beam always includes position lights
      case BaseMode::POSITION:
        out |= (1 << OUT_REAR_POSITION);
        break;
      default:
        break;
    }

    return out;
  }

  BaseMode currentMode() { return _currentMode; }
}
