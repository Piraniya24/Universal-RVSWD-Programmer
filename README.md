# Universal RVSWD Programmer

**v1.10.1 — source-only release**

Maximum functionality. Minimum hardware.
Free for makers. Fair for creators.

Experimental programmer for WCH RISC-V targets. [Русский](README_RU.md)

| Host | Status |
|---|---|
| ESP32-C3 | Hardware tested (Flash read) |
| RP2040 | Next |
| ESP32-S3 | Planned |
| Other ESP32 | Planned |
| STM32 | Planned |
| AVR / ATtiny | Research |
| CH32 | Research |

Only CH32V203F8P6 has been tested as a target. Earlier hardware test programmed and verified 84 bytes and confirmed PA0 Blink after power cycle. This release changes labels and licensing comments; compiled, uploaded and Flash-read tested by the owner from this repository. Flash programming and cold boot were verified on the predecessor.

## Quick start
Open `firmware/esp32-c3/Universal_RVSWD_Programmer/Universal_RVSWD_Programmer.ino` in Arduino IDE. ESP32C3 Dev Module, USB CDC On Boot enabled, Serial 115200. Exact tested board package version unknown. See [wiring](hardware/ESP32-C3-CH32V203.md).

Commands: R connect; C CPU registers; M RAM test; B host-driven Blink; A autonomous RAM Blink; F Flash diagnostics; T Flash read; U unlock; P program embedded Blink. Tests halt target; A overwrites RAM; P writes Flash. Use only a spare target with no valuable data. Blank detection is experimental. No erase or arbitrary HEX/BIN upload yet.

## Licensing
See LICENSE, LICENSES, THIRD_PARTY_NOTICES.md and COMMERCIAL_LICENSE.md. Upstream MIT rights preserved; eligible project-owned additions PolyForm Noncommercial or separate commercial agreement. Source only; no binaries.

[Roadmap](ROADMAP.md) · [Changelog](CHANGELOG.md)
