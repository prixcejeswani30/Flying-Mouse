# Flying Mouse — BLE Motion-Controlled Mouse

**Project status: Completed — 29 December 2026**

Flying Mouse is a handheld wireless mouse that translates wrist movement into computer cursor movement using an ESP32-C3 SuperMini and a GY-521 (MPU-6050) motion sensor. It communicates with a computer over Bluetooth Low Energy (BLE) and includes physical click buttons and a touch input.

The assembled hardware project is now complete. The team has confirmed that the core functions — BLE connection, motion-based cursor control, calibration, left-click, right-click, and touch input — are all working successfully.

## Hardware

- ESP32-C3 SuperMini (4 MB flash, USB-C)
- GY-521 module with MPU-6050 motion sensor
- Two push buttons for left- and right-click
- TTP223 touch sensor module
- 3.7 V, 1000 mAh 1S Li-Po battery
- TP4056 charging module
- On/off switch and hookup wires

## Wiring reference

| Module / signal | ESP32-C3 connection |
|---|---|
| GY-521 VCC | 3V3 |
| GY-521 GND | GND |
| GY-521 SCL | GPIO 8 |
| GY-521 SDA | GPIO 9 |
| Left button | GPIO 10 (other side to GND) |
| Right button | GPIO 3 (other side to GND) |
| TTP223 signal | GPIO 4 |

Check the labels on the actual board before changing wiring. See [Wiring Reference](docs/WIRING.md).

## Completed and verified functionality

- Motion sensor detection over I²C at address `0x68`.
- Sensor identity-register value read as `0x74` on the assembled module.
- BLE advertising, discovery, and connection to a laptop.
- Wireless cursor movement controlled by hand/wrist motion.
- Calibration and motion-response tuning.
- Corrected cursor movement directions.
- Left-click and right-click input.
- Touch sensor input and touch-controlled operation.

The project was tested on a laptop, with the cursor responding to movement and the input controls operating as expected.

## Firmware

The Arduino sketch is available at **[firmware/Flying_Mouse.ino](firmware/Flying_Mouse.ino)**.

- Board: **ESP32C3 Dev Module**
- USB CDC On Boot: **Enabled**
- BLE HID library: `HijelHID_BLEMouse 0.1.0`
- Dependency: `NimBLE-Arduino` 2.3.8 or newer
- BLE device name configured in the firmware: `MPU_Mouse`

The firmware includes startup calibration, recalibration, diagnostics, axis mapping, Precision/Balanced/Fast motion profiles, saved mapping settings, BLE mouse movement, click handling, and touch input.

## Repository structure

- `firmware/Flying_Mouse.ino` — ESP32-C3 firmware
- `docs/PROJECT_PROGRESS.md` — project development and completion record
- `docs/WIRING.md` — hardware pin connections
- `docs/TESTING.md` — verification and test record

## Completion note

This repository documents the completed working hardware project as of **29 December 2026**. Earlier development notes that described calibration, sensitivity, or input integration as unfinished have been superseded by the final successful hardware tests.

A battery-percentage indicator is not implemented because the current hardware/firmware does not measure battery voltage. This does not affect the demonstrated mouse functionality.

---
Built as a hands-on hardware and embedded-systems project by **THE GOLDEN DAWN**.
