#include <Arduino.h>
#include <NeoPixelBus.h>

// -------------------- PIN MAP --------------------

#define PIN_SHIFT_CLK   18
#define PIN_HC165_SHLD  17
#define PIN_HC165_QH    19

#define PIN_STRIP_LEFT  25
#define PIN_STRIP_RIGHT 26

#define PIN_ADC_SPEED   15

// -------------------- 74HC165 INPUT BITS --------------------

#define IN_TURN_RIGHT      11
#define IN_TURN_LEFT       10
#define IN_IGNITION         9
#define IN_PATTERN_SELECT   4
#define IN_HAZARD           0

// -------------------- LED CONFIG --------------------

#define STRIP_LED_COUNT 6

#define TURN_COLOR_R 255
#define TURN_COLOR_G 80
#define TURN_COLOR_B 0

NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt0Ws2812xMethod> stripLeft(STRIP_LED_COUNT, PIN_STRIP_LEFT);
NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt1Ws2812xMethod> stripRight(STRIP_LED_COUNT, PIN_STRIP_RIGHT);

const RgbColor AMBER(TURN_COLOR_R, TURN_COLOR_G, TURN_COLOR_B);
const RgbColor OFF(0, 0, 0);

// -------------------- PATTERN ARRAYS --------------------
//
// rows = animation frames
// columns = LEDs
// 1 = on, 0 = off

const int PATTERN_TRADITIONAL[][STRIP_LED_COUNT] = {
  {1, 1, 1, 1, 1, 1},
  {0, 0, 0, 0, 0, 0}
};

const int PATTERN_SEQUENTIAL[][STRIP_LED_COUNT] = {
  {1, 0, 0, 0, 0, 0},
  {0, 1, 0, 0, 0, 0},
  {0, 0, 1, 0, 0, 0},
  {0, 0, 0, 1, 0, 0},
  {0, 0, 0, 0, 1, 0},
  {0, 0, 0, 0, 0, 1},
  {0, 0, 0, 0, 0, 0}
};

const int PATTERN_SEMI_SEQUENTIAL[][STRIP_LED_COUNT] = {
  {1, 0, 0, 0, 0, 0},
  {1, 1, 0, 0, 0, 0},
  {1, 1, 1, 0, 0, 0},
  {1, 1, 1, 1, 0, 0},
  {1, 1, 1, 1, 1, 0},
  {1, 1, 1, 1, 1, 1},
  {0, 0, 0, 0, 0, 0}
};

enum class TurnPattern {
  TRADITIONAL,
  SEQUENTIAL,
  SEMI_SEQUENTIAL
};

TurnPattern currentPattern = TurnPattern::TRADITIONAL;

// -------------------- STATE --------------------

uint16_t inputState = 0;
uint16_t previousInputState = 0;

bool previousPatternButton = false;

int animationStep = 0;

unsigned long lastInputReadMs = 0;
unsigned long lastAnimationMs = 0;

const unsigned long INPUT_READ_INTERVAL_MS = 10;

const unsigned long SPEED_MIN_MS = 40;
const unsigned long SPEED_MAX_MS = 250;

// -------------------- HC165 READ --------------------

uint16_t readHC165() {
  uint16_t value = 0;

  digitalWrite(PIN_HC165_SHLD, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_HC165_SHLD, HIGH);
  delayMicroseconds(2);

  for (int bit = 15; bit >= 0; bit--) {
    if (digitalRead(PIN_HC165_QH)) {
      value |= (1 << bit);
    }

    digitalWrite(PIN_SHIFT_CLK, HIGH);
    delayMicroseconds(1);
    digitalWrite(PIN_SHIFT_CLK, LOW);
    delayMicroseconds(1);
  }

  return value;
}

bool inputBit(uint16_t value, int bit) {
  return (value & (1 << bit)) != 0;
}

// -------------------- PATTERN HELPERS --------------------

int patternLength() {
  switch (currentPattern) {
    case TurnPattern::TRADITIONAL:
      return 2;

    case TurnPattern::SEQUENTIAL:
      return 7;

    case TurnPattern::SEMI_SEQUENTIAL:
      return 7;
  }

  return 2;
}

const int* currentPatternFrame(int step) {
  switch (currentPattern) {
    case TurnPattern::TRADITIONAL:
      return PATTERN_TRADITIONAL[step];

    case TurnPattern::SEQUENTIAL:
      return PATTERN_SEQUENTIAL[step];

    case TurnPattern::SEMI_SEQUENTIAL:
      return PATTERN_SEMI_SEQUENTIAL[step];
  }

  return PATTERN_TRADITIONAL[0];
}

void cyclePattern() {
  if (currentPattern == TurnPattern::TRADITIONAL) {
    currentPattern = TurnPattern::SEQUENTIAL;
  } else if (currentPattern == TurnPattern::SEQUENTIAL) {
    currentPattern = TurnPattern::SEMI_SEQUENTIAL;
  } else {
    currentPattern = TurnPattern::TRADITIONAL;
  }

  animationStep = 0;

  Serial.print("Pattern changed to: ");
  Serial.println((int)currentPattern);
}

// -------------------- STRIP HELPERS --------------------

template<typename T>
void applyFrame(NeoPixelBus<NeoGrbFeature, T>& strip, const int frame[STRIP_LED_COUNT]) {
  for (int i = 0; i < STRIP_LED_COUNT; i++) {
    strip.SetPixelColor(i, frame[i] ? AMBER : OFF);
  }

  strip.Show();
}

template<typename T>
void clearStrip(NeoPixelBus<NeoGrbFeature, T>& strip) {
  strip.ClearTo(OFF);
  strip.Show();
}

void clearBothStrips() {
  clearStrip(stripLeft);
  clearStrip(stripRight);
}

// -------------------- SETUP --------------------

void setup() {
  Serial.begin(115200);

  pinMode(PIN_SHIFT_CLK, OUTPUT);
  pinMode(PIN_HC165_SHLD, OUTPUT);
  pinMode(PIN_HC165_QH, INPUT);

  digitalWrite(PIN_SHIFT_CLK, LOW);
  digitalWrite(PIN_HC165_SHLD, HIGH);

  stripLeft.Begin();
  stripRight.Begin();

  clearBothStrips();

  Serial.println("Simple turn signal controller started.");
}

// -------------------- LOOP --------------------

void loop() {
  unsigned long now = millis();

  if (now - lastInputReadMs >= INPUT_READ_INTERVAL_MS) {
    lastInputReadMs = now;

    previousInputState = inputState;
    inputState = readHC165();

    bool patternButton = inputBit(inputState, IN_PATTERN_SELECT);

    if (patternButton && !previousPatternButton) {
      cyclePattern();
    }

    previousPatternButton = patternButton;
  }

  bool ignition = inputBit(inputState, IN_IGNITION);
  bool hazard   = inputBit(inputState, IN_HAZARD);
  bool left     = inputBit(inputState, IN_TURN_LEFT);
  bool right    = inputBit(inputState, IN_TURN_RIGHT);

  if (hazard) {
    left = true;
    right = true;
  }

  if (!ignition || (!left && !right)) {
    clearBothStrips();
    animationStep = 0;
    return;
  }

  int rawSpeed = analogRead(PIN_ADC_SPEED);
  unsigned long interval = map(rawSpeed, 0, 4095, SPEED_MAX_MS, SPEED_MIN_MS);

  if (now - lastAnimationMs < interval) {
    return;
  }

  lastAnimationMs = now;

  const int* frame = currentPatternFrame(animationStep);

  if (left) {
    applyFrame(stripLeft, frame);
  } else {
    clearStrip(stripLeft);
  }

  if (right) {
    applyFrame(stripRight, frame);
  } else {
    clearStrip(stripRight);
  }

  animationStep++;

  if (animationStep >= patternLength()) {
    animationStep = 0;
  }
}