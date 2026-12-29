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
- The laptop cursor responds to hand motion; movement tuning and calibration have been improved.
- Left-click operation is working.
- With the newer firmware, right-click and the touch sensor are also working.
- The firmware has reported successful calibration during testing.

See [Project progress](docs/PROJECT_PROGRESS.md) and [Testing notes](docs/TESTING.md).

## Project status — prototype, not final

**The Flying Mouse is functional as a working prototype, but the overall project is still under development and is not yet complete.** Basic BLE connection, cursor movement, left-click, right-click, and touch input have been demonstrated. However, further refinement and testing are still needed.

In particular:
- **Calibration:** calibration can complete successfully, but its consistency and reliability across repeated starts and different conditions still need to be checked and improved.
- **Sensitivity and movement tuning:** cursor sensitivity, smoothness, and responsiveness still need adjustment so movement feels consistent and predictable.
- **Reliability testing:** more repeated tests are needed, including after disconnecting/reconnecting and after a full power cycle.
- **Remaining build work:** battery-powered runtime and the final enclosure still need to be validated.

These are remaining development tasks, not a statement that the mouse does not work. The current build already demonstrates the core functionality; the goal now is to make it more stable, refined, and dependable.

## Firmware

The current sketch is available at **[firmware/Flying_Mouse.ino](firmware/Flying_Mouse.ino)**.

The project uses Arduino IDE with the ESP32-C3 board package, `HijelHID_BLEMouse 0.1.0`, and NimBLE-Arduino (2.3.8 or newer, as required by the library). The BLE device name in this source is `MPU_Mouse`.

The firmware includes calibration, axis mapping, Precision/Balanced/Fast motion profiles, diagnostics, saved mapping settings, BLE mouse movement, left/right clicks, and touch-controlled motion.

## Repository layout

- `docs/PROJECT_PROGRESS.md` — development log and current status
- `docs/WIRING.md` — pin map
- `docs/TESTING.md` — test observations and items still to verify
- `firmware/Flying_Mouse.ino` — full ESP32-C3 firmware

## Next steps

- Improve calibration consistency and verify it across repeated runs.
- Tune sensitivity and cursor movement for smoother, more predictable control.
- Repeat motion and input checks after a clean power cycle and BLE reconnection.
- Validate battery-powered operation and runtime; battery percentage is not measured by the current firmware.
- Complete and test the enclosure.
- Record repeatable test results across more than one host computer.

This repository records observed results and ongoing work. Features that have not been tested are not presented as complete.
