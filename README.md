# apfc-esp32
ESP32 and OLED breadboard demo of power factor correction
# ESP32 Power Factor Controller (Demo)

Breadboard demonstration of power factor correction using an ESP32,
capacitor steps and an OLED display.

## Components
- ESP32 DevKit
- 0.96" OLED (SDA: GPIO 21, SCL: GPIO 22)
- 5 H inductor
- 4 x 4.7 capacitors
- 4 x 120 ohm and 2 x 220 ohm resistors
- Function generator (500-1000 Hz)

## Status
Demo working successfully. The power factor values (0.56, 0.65, 0.78, deviating from calculations under assumptions of ideal conditions).
The sketch measures power factor and switches capacitors.

## Photos
![Breadboard](breadboard.jpg)
