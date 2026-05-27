# Hardware Layout

## ESP32 Pin Layout

| GPIO | Direction | Function |
|------|-----------|----------|
| 5    | OUT       | TPIC6B595 RCK (latch) |
| 15   | ADC       | Speed / duty potentiometer |
| 17   | OUT       | 74HC165 SH/LD¯ |
| 18   | OUT       | Shared shift clock (TPIC SRCK + 74HC165 CLK) |
| 19   | IN        | 74HC165 QH (serial data in) |
| 21   | I2C SDA   | OLED SDA |
| 22   | I2C SCL   | OLED SCL |
| 23   | OUT       | TPIC6B595 SER IN |
| 25   | OUT       | Left WS2812B strip (front + rear in parallel) |
| 26   | OUT       | Right WS2812B strip (front + rear in parallel) |
| 34   | ADC       | Photoresistor (AUTO mode) |
| 35   | ADC       | Steering potentiometer |

## Fixed Non-ESP32 Connections

| Pin | Connection |
|-----|------------|
| TPIC6B595 SRCLR¯ | VCC |
| TPIC6B595 G¯     | GND |
| 74HC165 CLK INH  | GND |

## 74HC165 Input Map — verified

| Bit | Type | Function |
|-----|------|----------|
| 15  | switch | Main light — Position |
| 14  | switch | Main light — Low beam |
| 13  | switch | Main light — AUTO |
| 12  | switch | Main light — OFF |
| 11  | switch | Turn signal RIGHT |
| 10  | switch | Turn signal LEFT |
| 9   | switch | Ignition |
| 8   | —      | NC |
| 7   | —      | NC |
| 6   | —      | NC |
| 5   | momentary | Reverse |
| 4   | momentary | Pattern select |
| 3   | momentary | Brake |
| 2   | latching  | Fog |
| 1   | latching  | High beam |
| 0   | latching  | Hazard |

## TPIC6B595 Output Map — verified

### Chip 1 (bits 15–8) — Front module
| Bit | Function |
|-----|----------|
| 15  | Cornering LEFT |
| 14  | Cornering RIGHT |
| 13  | High beam |
| 12  | Low beam |
| 11  | DRL |
| 10  | Front fog |
| 9   | Spare |
| 8   | Spare |

### Chip 2 (bits 7–0) — Rear module
| Bit | Function |
|-----|----------|
| 7   | Spare |
| 6   | Spare |
| 5   | Spare |
| 4   | Rear fog |
| 3   | Reverse |
| 2   | Position markers |
| 1   | Brake |
| 0   | Spare |

> Turn signals driven directly from ESP32 (GPIO25 left, GPIO26 right), not through TPIC.

## WS2812B Turn Signal Strips

- 6 LEDs per side
- Front and rear on same side wired in parallel, driven by single ESP32 output
- Left: GPIO25 — Right: GPIO26

## Lighting Modes

| Mode | Description |
|------|-------------|
| OFF  | Everything off |
| AUTO | Photoresistor switches between position and low beam |
| Position | Rear position markers on |
| Low beam | Low beam + DRL + position markers |

### Overlay Functions
High beam, fog, brake, reverse, cornering, turn signals, hazard — active on top of any base mode.
