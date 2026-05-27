#include <Arduino.h>
#include <NeoPixelBus.h>
#include "config.h"
#include "inputs.h"
#include "state.h"
#include "display.h"

NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt0Ws2812xMethod> stripLeft(STRIP_LED_COUNT, PIN_STRIP_LEFT);
NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt1Ws2812xMethod> stripRight(STRIP_LED_COUNT, PIN_STRIP_RIGHT);

Inputs inputs;

void tpicWrite(uint16_t data) {
  for (int i = 15; i >= 0; i--) {
    bool bit = (data >> i) & 1;
    digitalWrite(PIN_TPIC_SER, bit);
    digitalWrite(PIN_SHIFT_CLK, HIGH);
    digitalWrite(PIN_SHIFT_CLK, LOW);
  }
  digitalWrite(PIN_TPIC_RCK, HIGH);
  digitalWrite(PIN_TPIC_RCK, LOW);
}

static uint16_t _lastTpicValue = 0;

void tpicWriteCached(uint16_t data) {
  _lastTpicValue = data;
  tpicWrite(data);
}

void tpicRestore() {
  tpicWrite(_lastTpicValue);
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_TPIC_RCK,   OUTPUT);
  pinMode(PIN_SHIFT_CLK,  OUTPUT);
  pinMode(PIN_TPIC_SER,   OUTPUT);
  pinMode(PIN_HC165_SHLD, OUTPUT);
  pinMode(PIN_HC165_QH,   INPUT);

  digitalWrite(PIN_TPIC_RCK,   LOW);
  digitalWrite(PIN_SHIFT_CLK,  LOW);
  digitalWrite(PIN_TPIC_SER,   LOW);
  digitalWrite(PIN_HC165_SHLD, HIGH);

  stripLeft.Begin();
  stripRight.Begin();
  stripLeft.ClearTo(RgbColor(0));
  stripRight.ClearTo(RgbColor(0));
  stripLeft.Show();
  stripRight.Show();

  tpicWriteCached(0x0000);

  Display::begin();

  Serial.println("Boot");
}

void loop() {
  InputReader::read(inputs);
  State::update(inputs);
  State::apply(inputs, stripLeft, stripRight);
  Display::update(inputs);
  State::print();
}
