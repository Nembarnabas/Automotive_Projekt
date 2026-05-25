# Automotive Projekt

ESP32-based automotive lighting demonstrator code.

## Repository layout

- `simplified_turn_signal/` contains the final simplified assignment code for the animated turn signal demonstrator.
- `extended_platformio/` contains the fuller PlatformIO project used for the extended lighting controller iteration.

## Hardware summary

- ESP32 development board
- Two WS2812B addressable LED strips for left and right turn signals
- 74HC165 input shift register chain for switches and buttons
- Speed potentiometer on an ESP32 ADC input

## Main assignment behavior

The simplified turn signal code supports:

- traditional blinking turn signal
- single-LED sequential turn signal
- semi-sequential filling turn signal
- pattern selection by pushbutton
- potentiometer-controlled animation speed
- hazard input that activates both sides while the system enable input is active

## Building the extended project

The extended version is a PlatformIO project:

```bash
cd extended_platformio
pio run
```

