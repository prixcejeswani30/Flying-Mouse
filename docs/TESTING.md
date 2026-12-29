# Testing Notes

Last updated: 29 December 2026

## Test record

| Test | Procedure / observation | Result |
|---|---|---|
| Arduino compilation | Latest working build compiled; a reported build used 631,425 bytes (48% of 1,310,720) and 25,848 bytes globals (7% of 327,680). | Pass |
| I²C scan | Scanner found a device at address `0x68`. | Pass |
| Sensor identity read | `WHO_AM_I = 0x74` was observed on the module. | Read recorded |
| BLE advertising | Serial Monitor repeatedly reported BLE advertising while waiting for a computer. | Pass |
| BLE host connection | Laptop discovered and connected to the mouse. | Pass |
| Cursor movement | Laptop cursor responded to hand movement; subsequent tuning improved the response. | Pass, tuning ongoing |
| Calibration | Serial output reported `CALIBRATION OK`. | Pass |
| Left click | User confirmed left-click operation. | Pass |
| Right click | User confirmed it started working with the newer firmware. | Pass |
| Touch sensor | User confirmed it started working with the newer firmware. | Pass |
| Battery operation/runtime | Not confirmed in the current test record. | Not tested/documented |
| Enclosure / comfort | No final enclosure test recorded. | Pending |

## Calibration sample

One successful calibration run reported:

```text
CALIBRATION OK
bias 1.65 -0.47 1.73
noise 0.104 0.171 0.083
start 1.50 dps
```

This is a sample observation from one session. Calibration values can vary between runs and should not be treated as fixed specifications.

## Repeatable test checklist

- [ ] Confirm the exact firmware revision and board selection.
- [ ] Start the device on a stable surface and allow calibration to finish.
- [ ] Verify cursor remains stable while the device is still.
- [ ] Verify horizontal and vertical movement directions.
- [ ] Verify each sensitivity profile.
- [x] Verify left-click operation.
- [x] Verify right-click operation with the newer firmware.
- [x] Verify touch sensor operation with the newer firmware.
- [ ] Disconnect and reconnect BLE; confirm recovery.
- [ ] Repeat a test after a full power cycle.
- [ ] Validate battery operation and record runtime only after safe power integration is confirmed.
- [ ] Record host computer, operating system, firmware commit, and observations.

## Reporting standard

Only mark a test as passed after observing it on the assembled device. Keep unverified features marked pending rather than assuming that the presence of code means the feature works.
