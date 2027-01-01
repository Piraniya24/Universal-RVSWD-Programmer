# Multi-platform setup / Подключение и загрузка

Target CH32V203F8P6: pin 1 SWDIO, pin 2 SWCLK, pin 3 VSS, pin 4 VDD. 100 nF across supply, PA0 LED with 1.5 kΩ series resistor. Disconnect power before rewiring. Only one host at a time. No external SWDIO pull-up was needed in the tested configuration.

| Host | SWDIO | SWCLK | GND | 3.3 V |
|---|---|---|---|---|
| ESP32-C3 | GPIO4 | GPIO5 | GND | 3V3 |
| ESP32-S3 | GPIO4 | GPIO5 | GND | 3V3 |
| Pico RP2040 | GP4 (physical 6) | GP5 (physical 7) | physical 8 | physical 36 |
| STM32 Blue Pill | PA4 | PA5 | GND | 3.3 |

## Arduino IDE
- C3: ESP32C3 Dev Module, USB CDC On Boot enabled.
- S3 N16R8: ESP32S3 Dev Module, 16 MB Flash, OPI PSRAM, USB CDC On Boot enabled, Hardware CDC and JTAG.
- Pico: Earle Philhower Arduino-Pico 6.5.0, Raspberry Pi Pico. Hold BOOTSEL while connecting USB for initial upload. Select the new serial port after upload. Do not confuse physical pin numbers with GPIO numbers.
- STM32: STM32 MCU based boards, Generic STM32F1 series, BluePill F103C8, USB CDC (generic Serial supersede U(S)ART), STM32CubeProgrammer (Serial). 64 KiB build limit retained despite reported 128 KiB; exact suffix C8/CB not confirmed.

## STM32 initial upload (CH341A Pro)
1. Disconnect target. Unplug adapter and select jumper 2–3 TTL (1–2 is likely memory-programmer mode).
2. Install WCH CH341SER. Zadig WinUSB is not a UART COM driver. Adapter enumerated as COM7 on test PC.
3. TXD -> PA10, RXD <- PA9, common GND; do not connect adapter VCC. Power STM32 from its own USB. Adapter TX idle measured 5.15 V. Prefer a 3.3 V adapter or divider (1.5 kΩ series, 2.2 kΩ to ground); direct connection was tested with powered STM32, whose genuine PA10 is FT. Do not drive unpowered MCU.
4. BOOT0=1, BOOT1=0; power cycle. STM32CubeProgrammer 2.24.0 UART 115200, even parity, 8 data bits, 1 stop bit, no flow control. Device ID 0x410. Disconnect GUI before Arduino upload.
5. Arduino IDE upload via COM7 invokes CubeProgrammer CLI. Download completed in 5.544 s.
6. Disconnect adapter, BOOT0=0, BOOT1=0, power cycle. USB CDC appeared as COM9. Port numbers are PC-specific. Missing reset button can be bypassed by power cycling. USB CDC is not a firmware bootloader.
7. Connect target with power off, then open Serial Monitor at 115200.

## Test commands
R connection; C CPU; M RAM; T Flash read; X mass erase; P embedded Blink; S second-block pattern; E erase at 0x08000000; D erase at 0x08001000. X/E/D/P/S are destructive. Use only a spare target. Selective erase verification on new hosts remains pending. Exact erase granularity needs independent confirmation.
