# Hardware validation — 2027-01-01 session

Owner-reported physical tests, not independently reproduced by the documentation author.

| Test | C3 v1.18 | Pico v1.19-dev | STM32 v1.20-dev | S3 v1.20-dev |
|---|---|---|---|---|
| Compile/upload/serial | Pass | Pass | Pass | Pass |
| R/C/M/T | Pass | Pass | Pass (owner confirmation) | Pass |
| X mass erase | Pass | Pass | Pass | Pass |
| P write/verify | Pass | Pass | Pass | Pass |
| Cold boot | Pass | Pass | Pass | Pass |

Target CH32V203F8P6, 1 us bit delay. DMSTATUS 0x00000382, MISA 0x40901105, RAM pattern 0x12345678 restored, mass erase 16384 words / 0 errors, 84-byte Blink verified and autonomous after power cycle. Erased readback observed 0xE339E339; not a claim about physical erased bit state. Selective erase and adjacent-block preservation tested earlier on C3, not yet repeated on new hosts. Earlier Blink delay change produced unexpected direction of speed change; not resolved.

Pico initial all-ones/parity errors resolved by correcting physical pin versus GPIO wiring. STM32 upload blockers: CH341A jumper mode and missing board power; resolved without firmware changes. STM32 reports 128 KiB, build limited to 64 KiB. S3 uses shared ESP32 HAL.

No stable v1.20.0 certification yet: C3 regression and selective erase on three new hosts remain open.
