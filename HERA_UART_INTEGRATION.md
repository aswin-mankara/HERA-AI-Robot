# HERA UART integration for Bread Compact ESP32

## What changed
`main/boards/bread-compact-esp32/esp32_bread_board.cc` initializes UART1 and registers four model-visible MCP tools:
- `hera.servo.set_angle` (servo_index 1..3, angle 0..180)
- `hera.home`
- `hera.demo`
- `hera.status`

This is an integration patch against the uploaded Xiaozhi source. The original Xiaozhi audio, display, buttons, networking and AI code are retained.

## Bread Compact ESP32 UART pins
- GPIO21 (TX) -> HERA ESP32-S3 GPIO15 (RX)
- GPIO22 (RX) <- HERA ESP32-S3 GPIO16 (TX)
- GND -> GND
- 115200 baud, 3.3V UART logic

GPIO16/17 are already assigned to the Bread Compact board's ML307 RX/TX in its `config.h`, so this patch deliberately does not use them.

## HERA controller side
The companion Arduino controller sketch must use:
- HERA RX GPIO15
- HERA TX GPIO16
- 115200 baud
- newline-terminated commands: `SERVO1:90`, `SERVO2:90`, `SERVO3:90`, `HOME`, `DEMO`, `STATUS`.

## Build note
The uploaded Xiaozhi source README specifies ESP-IDF 6.0.1+ and recommends the `release/v6.1` branch. This is not an Arduino IDE project. Build using the repository's documented ESP-IDF workflow and select `bread-compact-esp32`.

## Safety/validation
The source archive's Bread Compact configuration assigns GPIO16/17 to the ML307 modem. GPIO21/22 are not assigned in the inspected `config.h`; verify the actual board schematic/revision before wiring. Test UART with the boards powered from appropriate supplies and a common ground. Do not connect 5V UART levels.
