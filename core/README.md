# Portable RVSWD core

The experimental v1.17 separated protocol logic from the hardware layer; v1.18 separated the CH32V203 Flash driver. v1.19 added RP2040; v1.20 added STM32 and ESP32-S3 selection. Three HAL implementations serve four hosts. The Flash driver still uses Serial diagnostics. V1.20-dev source files are available in ../firmware and in the published pre-release ZIP. See ../hardware/VALIDATION-2027-01-01.md.
