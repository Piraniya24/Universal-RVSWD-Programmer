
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

void setBitDelay(uint32_t us);
uint32_t getBitDelay();
void swdReset();
void swdWrite(uint8_t reg, uint32_t value);
bool swdRead(uint8_t reg, uint32_t &value);
bool writeCPUReg(uint16_t reg, uint32_t value);
bool readCPUReg(uint16_t reg, uint32_t &value);
bool executeInstruction(uint32_t instruction);
bool readMemory(uint32_t address, uint32_t &value);
bool writeMemory(uint32_t address, uint32_t value);
