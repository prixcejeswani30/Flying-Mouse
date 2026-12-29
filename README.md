# Flying Mouse — BLE Motion-Controlled Mouse

A handheld prototype that uses an ESP32-C3 SuperMini and a GY-521 (MPU-6050) motion sensor to control a computer pointer over Bluetooth Low Energy (BLE).

## Current hardware

- ESP32-C3 SuperMini (4 MB flash, USB-C)
- GY-521 / MPU-6050 motion sensor
- Two push buttons for mouse clicks
- TTP223 touch sensor module
- 3.7 V, 1000 mAh 1S Li-Po battery
- TP4056 charging module
- On/off switch and hookup wires

## Current wiring

| Module / signal | ESP32-C3 connection |
|---|---|
| GY-521 VCC | 3V3 |
| GY-521 GND | GND |
| GY-521 SCL | GPIO 8 |
| GY-521 SDA | GPIO 9 |
| Left button | GPIO 10 (other side to GND) |
| Right button | GPIO 3 (other side to GND) |
| TTP223 signal | GPIO 4 |

Check the labels on the actual board before changing wiring. See [Wiring](docs/WIRING.md).

## Verified progress

- I²C scanner detected the motion sensor at address `0x68`.
- The sensor identity register was read as `0x74` on this module.
- BLE advertising and connection to a laptop were achieved.
- The laptop cursor responded to motion; movement tuning and calibration were improved.
- Left-click operation is working.
- With the newer firmware, right-click and the touch sensor are also working.
- The firmware reports a successful calibration.

See [Project progress](docs/PROJECT_PROGRESS.md) and [Testing notes](docs/TESTING.md).

## Firmware

The project uses Arduino IDE with the ESP32-C3 board package, `HijelHID_BLEMouse 0.1.0`, and NimBLE-Arduino (2.3.8 or newer, as required by the library).

The latest full sketch from the 29 December 2026 working session still needs to be placed in this repository as `firmware/Flying_Mouse.ino`. Do not substitute an older firmware revision: the current working version includes calibration, axis mapping, motion profiles, diagnostics, saved settings, and working click/touch inputs.

## Repository layout

- `docs/PROJECT_PROGRESS.md` — development log and current status
- `docs/WIRING.md` — pin map
- `docs/TESTING.md` — test observations and items still to verify
- `firmware/Flying_Mouse.ino` — latest working firmware (to be added)

## Known follow-up work

- Add the exact latest firmware source.
- Repeat motion and input checks after a clean power cycle.
- Validate battery-powered operation and runtime; battery percentage is not measured by the current firmware.
- Complete and test the enclosure.
- Record repeatable test results across more than one host computer.

## Project status

Working prototype in iterative testing. This repository records observed results and does not claim that unverified features are complete.
