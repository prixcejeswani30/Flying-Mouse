# Wiring Reference

Board: ESP32-C3 SuperMini (4 MB flash, USB-C)  
Motion module: GY-521 / MPU-6050

## Signal connections

| Component pin | ESP32-C3 pin |
|---|---|
| GY-521 VCC | 3V3 |
| GY-521 GND | GND |
| GY-521 SCL | GPIO 8 |
| GY-521 SDA | GPIO 9 |
| Left push button, one leg | GPIO 10 |
| Left push button, other leg | GND |
| Right push button, one leg | GPIO 3 |
| Right push button, other leg | GND |
| TTP223 VCC | 3V3 |
| TTP223 GND | GND |
| TTP223 SIG / I/O | GPIO 4 |

The firmware expects the push buttons to use active-low input logic and the touch module to provide its configured digital output.

## Sensor observations

- I²C address detected during bring-up: `0x68`.
- Identity-register value observed during testing: `0x74`.

## Power notes

The project uses a 1S 3.7 V Li-Po and TP4056 module. The exact TP4056 board variant and protection features must be verified against the physical module. The battery power path and ESP32 input must match the board manufacturer's requirements. Do not assume every TP4056 module provides battery protection or power-path management.

For initial USB firmware tests, keep the Li-Po disconnected. Do not change battery wiring based only on this signal pin table.

## Physical verification

Before powering the assembly, compare every connection with the labels on the actual ESP32-C3 board and the team's wiring guide. Board pin layouts can vary between SuperMini variants.
