# Universal RVSWD Programmer

**v1.20-dev — multi-platform hardware validation milestone (2027-01-01)**

Maximum functionality. Minimum hardware.
Free for makers. Fair for creators.

[Русский](README_RU.md)

| Host | Hardware-tested version |
|---|---|
| ESP32-C3 | 1.18 |
| Raspberry Pi Pico RP2040 | 1.19-dev |
| STM32F103 | 1.20-dev |
| ESP32-S3 | 1.20-dev |

Target: CH32V203F8P6. Debug, CPU, RAM, Flash read, mass erase (64 KiB), embedded 84-byte Blink programming and cold boot confirmed on all four hosts at the versions above.

The latest milestone is not yet a stable release. The previously published source remains in firmware/esp32-c3 until the exact tested multi-platform archive is committed. See [test report](hardware/VALIDATION-2027-01-01.md), [wiring and setup](hardware/MULTIPLATFORM.md), [roadmap](ROADMAP.md), [changelog](CHANGELOG.md).

Use only a spare target: erase and programming commands destroy data. Arbitrary BIN/HEX upload is not implemented.

## Licensing
See LICENSE, LICENSES, THIRD_PARTY_NOTICES.md and COMMERCIAL_LICENSE.md. Upstream MIT rights preserved; eligible project-owned additions PolyForm Noncommercial or separate commercial agreement.
