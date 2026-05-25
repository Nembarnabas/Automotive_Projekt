#include <Arduino.h>
#include <NeoPixelBus.h>

#define clkPin 18
#define loadPin 17
#define dataPin 19

#define leftLedPin 25
#define rightLedPin 26

#define potPin 15

#define numLeds 6
#define inputNum 16

// input bit numbers from the 74HC165
#define hazardBtn 0
#define patternBtn 4
#define ignitionSw 9
#define leftSw 10
#define rightSw 11

NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt0Ws2812xMethod> leftStrip(numLeds, leftLedPin);
NeoPixelBus<NeoGrbFeature, NeoEsp32Rmt1Ws2812xMethod> rightStrip(numLeds, rightLedPin);

RgbColor orange(255, 80, 0);
RgbColor black(0, 0, 0);

bool inps[inputNum];
bool oldInps[inputNum];

int mode = 0;
int stepNo = 0;

unsigned long lastRead = 0;
unsigned long lastStep = 0;

bool wasOn = false;

// 0 traditional
// 1 sequential single led
// 2 semi sequential fill

int pat0[2][numLeds] = {
  {1, 1, 1, 1, 1, 1},
  {0, 0, 0, 0, 0, 0}
};

int pat1[7][numLeds] = {
  {1, 0, 0, 0, 0, 0},
  {0, 1, 0, 0, 0, 0},
  {0, 0, 1, 0, 0, 0},
  {0, 0, 0, 1, 0, 0},
  {0, 0, 0, 0, 1, 0},
  {0, 0, 0, 0, 0, 1},
  {0, 0, 0, 0, 0, 0}
};

int pat2[7][numLeds] = {
  {1, 0, 0, 0, 0, 0},
  {1, 1, 0, 0, 0, 0},
  {1, 1, 1, 0, 0, 0},
  {1, 1, 1, 1, 0, 0},
  {1, 1, 1, 1, 1, 0},
  {1, 1, 1, 1, 1, 1},
  {0, 0, 0, 0, 0, 0}
};

void readButtons() {
  for (int i = 0; i < inputNum; i++) {
    oldInps[i] = inps[i];
  }

  digitalWrite(loadPin, LOW);
  delayMicroseconds(2);
  digitalWrite(loadPin, HIGH);
  delayMicroseconds(2);

  for (int i = inputNum - 1; i >= 0; i--) {
    inps[i] = digitalRead(dataPin);

    digitalWrite(clkPin, HIGH);
    delayMicroseconds(1);
    digitalWrite(clkPin, LOW);
    delayMicroseconds(1);
  }
}

void nextMode() {
  mode++;

  if (mode > 2) {
    mode = 0;
  }

  stepNo = 0;

  Serial.print("mode = ");
  Serial.println(mode);
}

int getLen() {
  if (mode == 0) {
    return 2;
  }

  return 7;
}

int getVal(int led) {
  if (mode == 0) {
    return pat0[stepNo][led];
  }

  if (mode == 1) {
    return pat1[stepNo][led];
  }

  return pat2[stepNo][led];
}

void putLeds(bool l, bool r) {
  for (int i = 0; i < numLeds; i++) {
    if (l && getVal(i)) {
      leftStrip.SetPixelColor(i, orange);
    } else {
      leftStrip.SetPixelColor(i, black);
    }

    if (r && getVal(i)) {
      rightStrip.SetPixelColor(i, orange);
    } else {
      rightStrip.SetPixelColor(i, black);
    }
  }

  leftStrip.Show();
  rightStrip.Show();
}

void allOff() {
  leftStrip.ClearTo(black);
  rightStrip.ClearTo(black);

  leftStrip.Show();
  rightStrip.Show();
}

void setup() {
  Serial.begin(115200);

  pinMode(clkPin, OUTPUT);
  pinMode(loadPin, OUTPUT);
  pinMode(dataPin, INPUT);

  digitalWrite(clkPin, LOW);
  digitalWrite(loadPin, HIGH);

  leftStrip.Begin();
  rightStrip.Begin();

  allOff();

  Serial.println("turn signal test");
}

void loop() {
  unsigned long now = millis();

  if (now - lastRead > 10) {
    lastRead = now;

    readButtons();

    if (inps[patternBtn] == true && oldInps[patternBtn] == false) {
      nextMode();
    }
  }

  bool carOn = inps[ignitionSw];
  bool leftOn = inps[leftSw];
  bool rightOn = inps[rightSw];
  bool haz = inps[hazardBtn];

  if (haz) {
    leftOn = true;
    rightOn = true;
  }

  if (!carOn || (!leftOn && !rightOn)) {
    if (wasOn) {
      allOff();
      wasOn = false;
    }

    stepNo = 0;
    return;
  }

  wasOn = true;

  int pot = analogRead(potPin);
  int delayTime = map(pot, 0, 4095, 250, 40);

  if (now - lastStep > delayTime) {
    lastStep = now;

    putLeds(leftOn, rightOn);

    stepNo++;

    if (stepNo >= getLen()) {
      stepNo = 0;
    }
  }
}