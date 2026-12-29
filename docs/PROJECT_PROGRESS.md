# Project Progress — Flying Mouse

Last updated: 29 December 2026

**Status: Completed — 29 December 2026**

## Project goal

Build a handheld wireless mouse that uses wrist/hand movement to control a computer pointer, with Bluetooth Low Energy (BLE) connectivity and physical input controls.

## Final hardware

| Component | Final selection |
|---|---|
| Microcontroller | ESP32-C3 SuperMini, 4 MB flash, USB-C |
| Motion sensor | GY-521 module with MPU-6050 |
| Battery | 3.7 V, 1000 mAh, 1S Li-Po |
| Charging module | TP4056 |
| Click inputs | Two push buttons |
| Additional input | TTP223 touch sensor |
| Power control | On/off switch |

## Development milestones

### 1. Hardware and sensor bring-up
- Connected the GY-521 to the ESP32-C3 over I²C.
- Detected the sensor at address `0x68`.
- Read `WHO_AM_I = 0x74` from the module and recorded the observed value.

### 2. BLE and input integration
- Compiled and uploaded the ESP32-C3 firmware using Arduino IDE.
- Confirmed BLE advertising in Serial Monitor.
- Discovered and connected the mouse to a laptop.
- Confirmed that the laptop received mouse input.
- Integrated left-click, right-click, and touch input.

### 3. Motion control, calibration, and tuning
- Implemented motion-based cursor control using the MPU-6050.
- Added startup calibration and recalibration support.
- Tuned sensitivity and motion response using the available profiles.
- Corrected the cursor movement directions.
- Confirmed successful calibration and stable expected operation in the final working build.

### 4. Final hardware verification
The assembled device was tested with a laptop. The user/team confirmed that all project functions were working successfully on 29 December 2026.

## Final functionality status

| Area | Final status |
|---|---|
| ESP32-C3 firmware | Working |
| MPU-6050 I²C detection | Working |
| BLE advertising and connection | Working |
| Wireless cursor movement | Working |
| Cursor movement directions | Corrected and working |
| Calibration | Working |
| Sensitivity and motion response | Working |
| Left click | Working |
| Right click | Working |
| Touch sensor | Working |

## Final outcome

**Flying Mouse was officially completed on 29 December 2026.**

The completed build demonstrates wireless motion-controlled cursor movement over BLE, together with left-click, right-click, and touch input. Calibration and sensitivity tuning were refined during development, and the final movement-direction issue was corrected. The team confirmed that the assembled hardware and its functions were working successfully.

The earlier prototype-stage notes about unresolved calibration, sensitivity, and input issues are retained here as development history only; they do not describe the final project state.

## Technical note

The firmware currently uses the BLE device name `MPU_Mouse`. Battery percentage telemetry is not implemented because the current build does not measure battery voltage; this is a firmware feature limitation, not a blocker to the completed mouse functionality.

## Completion log

- 2026-12-29 — MPU-6050 detected and BLE connection established.
- 2026-12-29 — Cursor movement, click inputs, and touch input verified during development.
- 2026-12-29 — Calibration and sensitivity refined; cursor movement directions corrected.
- 2026-12-29 — Team confirmed all hardware project functions working; Flying Mouse officially marked complete.
