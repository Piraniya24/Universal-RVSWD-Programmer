# Changelog

## 1.20-dev — 2027-01-01
- STM32 HAL and ESP32-S3 selection, portable Serial formatting.
- STM32 and S3 hardware validated through cold boot.
- Stable release pending regression and selective erase tests.

## 1.19-dev
- RP2040 HAL; Pico full programming cycle verified.

## 1.18
- Extract CH32V203 Flash driver; C3 hardware validation.

## 1.17
- Extract portable RVSWD core; C3 validation.

## 1.16
- Extract ESP32 HAL; C3 validation.

## 1.11–1.15 experimental series
- Selective erase, repeated Blink programming, second-block pattern and adjacent-block preservation.
- Mass erase and verification of 64 KiB (16384 words).
- Erased readback observed as 0xE339E339.

V1.20-dev source files and ZIP are published in the [pre-release](https://github.com/Piraniya24/Universal-RVSWD-Programmer/releases/tag/v1.20-dev). Intermediate version entries record hardware development, not separate published releases.

## 1.10.1 — initial source release
- Based on hardware-tested experimental 0.10 and editorial 0.10.1.
- Unified release labels, licensing notices and bilingual documentation.
- No intended algorithm changes. Compiled, uploaded and Flash-read tested by owner.
- ESP32-C3 host and CH32V203F8P6 target confirmed.
