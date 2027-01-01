/*
 * Universal RVSWD Programmer v1.20-dev
 * ESP32 / RP2040 / STM32 -> CH32V203F8P6
 *
 * Based on Nicolai Electronics RVSWD
 * Copyright (c) 2025 Nicolai Electronics
 * Mixed licensing: see LICENSE and LICENSES/.
 * Required Notice: Copyright (c) 2026 Piraniya24 (eligible project-owned additions).
 * Upstream-derived material remains MIT; no restriction on existing MIT rights.
 */

#pragma once
#include <stdint.h>

void testFlash();
void testFlashRead();
void testFlashUnlock();
bool writeHalfWord(uint32_t address, uint16_t value);
bool waitFlashReady();
void programFlashBlink();
void testFlashErase(uint32_t BASE);
void testFlashSecondBlock();
void testFlashMassErase();
