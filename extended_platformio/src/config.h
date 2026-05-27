#pragma once
// config.h — all pin definitions, drain/input bit maps and tunable constants

// --- ESP32 pins ---
#define PIN_TPIC_RCK    5
#define PIN_SHIFT_CLK   18
#define PIN_TPIC_SER    23
#define PIN_HC165_SHLD  17
#define PIN_HC165_QH    19
#define PIN_STRIP_LEFT  25
#define PIN_STRIP_RIGHT 26
#define PIN_ADC_SPEED   15
#define PIN_ADC_LIGHT   34
#define PIN_ADC_STEER   35
#define PIN_I2C_SDA     21
#define PIN_I2C_SCL     22

// --- WS2812B strips ---
#define STRIP_LED_COUNT 6

// --- TPIC6B595 drain map (bit positions in 16-bit output word) ---
// Chip 1 (bits 15-8, shifted out first) — front module
#define OUT_FRONT_CORNER_L    15
#define OUT_FRONT_CORNER_R    14
#define OUT_FRONT_HIGHBEAM    13
#define OUT_FRONT_LOWBEAM     12
#define OUT_FRONT_DRL         11
#define OUT_FRONT_FOG         10
// bits 9-8 spare

// Chip 2 (bits 7-0, shifted out last) — rear module
// bits 7-6 spare
#define OUT_REAR_REVERSE       3
#define OUT_REAR_FOG           4
#define OUT_REAR_BRAKE         1
#define OUT_REAR_POSITION      2
// bits 1-0 spare

// --- 74HC165 input bit positions in 16-bit input word ---
// Chip 1 (bits 15-8, clocked in first)
#define IN_MAIN_POSITION   15
#define IN_MAIN_LOWBEAM    14
#define IN_MAIN_AUTO       13
#define IN_MAIN_OFF        12
#define IN_TURN_RIGHT      11
#define IN_TURN_LEFT       10
#define IN_IGNITION         9
#define IN_NC_8             8

// Chip 2 (bits 7-0)
#define IN_NC_7             7
#define IN_NC_6             6
#define IN_REVERSE          5
#define IN_PATTERN_SELECT   4
#define IN_BRAKE            3
#define IN_FOG              2
#define IN_HIGHBEAM         1
#define IN_HAZARD           0
