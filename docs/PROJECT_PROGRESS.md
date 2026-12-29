# Project Progress

Last updated: 29 December 2026

## Project goal

Build a handheld motion-controlled mouse using an ESP32-C3 SuperMini, a GY-521 motion sensor, physical click controls, and BLE HID communication.

## Hardware selected

| Component | Current selection |
|---|---|
| Microcontroller | ESP32-C3 SuperMini, 4 MB flash, USB-C |
| Motion sensor | GY-521 module with MPU-6050 |
| Battery | 3.7 V, 1000 mAh, 1S Li-Po |
| Charging module | TP4056 |
| Click inputs | Two push buttons |
| Additional input | TTP223 touch sensor |
| Power control | On/off switch |

## Development timeline

### Hardware and sensor bring-up
- Connected the GY-521 over I²C.
- I²C scanner detected the sensor at `0x68`.
- Read `WHO_AM_I = 0x74` from the module. This observed value is recorded as-is rather than silently assuming the usual identity value.

### BLE and input integration
- ESP32 firmware compiled successfully in Arduino IDE.
- BLE advertising was observed in Serial Monitor.
- The laptop discovered and connected to the mouse device.
- Mouse input was received by the laptop.
- Left-click operation was confirmed.
- With the newer firmware, right-click and the touch sensor also began working.

### Motion tuning and calibration
- Cursor movement was confirmed and subsequently improved through tuning.
- Calibration has completed successfully in testing.
- Example calibration output from one working session:

```text
CALIBRATION OK
bias 1.65 -0.47 1.73
noise 0.104 0.171 0.083
start 1.50 dps
```

These values are a sample from one calibration run, not guaranteed constants.

## Current status

| Area | Status |
|---|---|
| ESP32-C3 firmware compilation | Confirmed |
| MPU sensor I²C detection | Confirmed |
| BLE advertising and laptop connection | Confirmed |
| Cursor movement | Working; refinement ongoing |
| Calibration | Successful runs observed; consistency still needs improvement/validation |
| Sensitivity and movement response | Functional; tuning still required |
| Left click | Working |
| Right click | Working with newer firmware |
| Touch sensor | Working with newer firmware |
| Battery-powered operation/runtime | Not yet documented |
| Battery percentage telemetry | Not implemented; any displayed percentage is a placeholder |
| Enclosure | Future work |

## Overall project status — not yet complete

The Flying Mouse is currently a **working prototype**, not a finished product. Its core functions have been demonstrated: BLE connection, cursor movement, left-click, right-click, and touch input. The project is progressing, but additional refinement and testing are still needed before it can be considered complete.

Current areas to improve:
1. **Calibration consistency:** successful calibration has been observed, but repeatability and stability across different startup conditions still need to be checked and improved.
2. **Sensitivity and cursor control:** adjust sensitivity, smoothness, and responsiveness so the pointer behaves consistently and predictably.
3. **Reliability:** repeat tests after BLE disconnect/reconnect and full power cycles.
4. **Battery and enclosure:** validate battery-powered operation/runtime and complete the physical enclosure.

These remaining issues do not mean the prototype is non-functional. The main features are working; the next phase is refinement, stability testing, and completion.

## Current firmware capabilities noted in the working build

- Startup calibration and recalibration command
- Motion diagnostics and one-shot status
- Guided axis-mapping wizard and default mapping reset
- Precision, Balanced, and Fast sensitivity profiles
- Persistent axis mapping/settings
- BLE bond-clearing command
- Left-click, right-click, and touch input handling

The current sketch is committed as `firmware/Flying_Mouse.ino`.

## Next milestones

1. Improve and repeat calibration tests under consistent conditions.
2. Tune sensitivity and cursor movement response.
3. Repeat input and motion checks after BLE reconnection and a clean power cycle.
4. Validate battery operation and runtime using the completed power circuit.
5. Design and test the enclosure around the assembled components.
6. Tag a stable firmware release after repeatable testing.

## Change log

- 2026-12-29 — Sensor detected, BLE connection established, cursor movement improved, calibration successful, left click confirmed; repository documentation initialized.
- 2026-12-29 — Updated working firmware confirmed to support right-click and the touch sensor as well.
- 2026-12-29 — Documented that this is a functional prototype still requiring calibration consistency, sensitivity tuning, reliability testing, battery validation, and enclosure work.
