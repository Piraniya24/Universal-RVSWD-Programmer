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

namespace RVSWD_HAL {
void initBus();
void releaseBus();
void setData(bool high);
void setClock(bool high);
bool readData();
void delayUs(uint32_t us);
void delayMs(uint32_t ms);
uint32_t nowMs();
}
