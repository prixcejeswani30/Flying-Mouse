# Testing and Verification — Flying Mouse

Last updated: 29 December 2026

## Final test summary

**Overall result: Project functions verified successfully on the assembled hardware.**

The team confirmed on 29 December 2026 that the hardware project was working successfully, including motion-based cursor control, BLE connectivity, calibration, click controls, and touch input.

| Test | Observation | Final result |
|---|---|---|
| Firmware compilation | ESP32-C3 sketch compiled in Arduino IDE. | Pass |
| I²C scan | Motion sensor detected at address `0x68`. | Pass |
| Sensor identity read | `WHO_AM_I = 0x74` observed on this module. | Recorded |
| BLE advertising | Device advertised and was discoverable by the laptop. | Pass |
| BLE connection | Laptop connected to the mouse over BLE. | Pass |
| Cursor movement | Laptop cursor responded to hand/wrist movement. | Pass |
| Movement direction | Direction mapping was corrected and verified. | Pass |
| Calibration | Calibration completed successfully in the final working setup. | Pass |
| Sensitivity / motion response | Final tuning was confirmed working by the team. | Pass |
| Left click | Left-click input operated. | Pass |
| Right click | Right-click input operated. | Pass |
| Touch sensor | Touch input operated. | Pass |

## Calibration observation from development

One successful calibration session reported:

```text
CALIBRATION OK
bias 1.65 -0.47 1.73
noise 0.104 0.171 0.083
start 1.50 dps
```

These values are a historical sample from one session, not fixed specifications. Calibration was refined during development and the final setup was confirmed working.

## Final verification checklist

- [x] ESP32-C3 firmware compiled and uploaded.
- [x] MPU-6050 detected over I²C.
- [x] BLE advertising and laptop connection verified.
- [x] Wireless cursor movement verified.
- [x] Cursor movement directions corrected.
- [x] Calibration verified in the final working setup.
- [x] Sensitivity and motion response tuned.
- [x] Left-click verified.
- [x] Right-click verified.
- [x] Touch sensor verified.
- [x] Final project functionality confirmed by the team.

## Notes

- The BLE device name configured in the firmware is `MPU_Mouse`.
- Battery-percentage telemetry is not implemented because no battery-voltage measurement is connected to the firmware.
- The historical calibration sample above should not be treated as a guaranteed calibration output for every startup.

## Completion record

The Flying Mouse hardware project was officially declared complete on **29 December 2026**, after the team confirmed that all intended hardware functions were operating successfully.
