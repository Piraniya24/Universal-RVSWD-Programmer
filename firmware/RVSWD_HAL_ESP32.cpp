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

#if defined(ARDUINO_ARCH_ESP32)
#include "RVSWD_HAL.h"
#include <Arduino.h>
#include "driver/gpio.h"

#define SWDIO GPIO_NUM_4
#define SWCLK GPIO_NUM_5

namespace RVSWD_HAL {
// MIT: adapted RVSWD transport (Nicolai Electronics).
void initBus() {
  gpio_config_t cfg = {};

  cfg.pin_bit_mask = 1ULL << SWDIO;
  cfg.mode = GPIO_MODE_INPUT_OUTPUT_OD;
  cfg.pull_up_en = GPIO_PULLUP_ENABLE;
  gpio_config(&cfg);
  gpio_set_level(SWDIO, 1);

  cfg.pin_bit_mask = 1ULL << SWCLK;
  cfg.mode = GPIO_MODE_OUTPUT;
  cfg.pull_up_en = GPIO_PULLUP_DISABLE;
  gpio_config(&cfg);
  gpio_set_level(SWCLK, 1);
}

void releaseBus() {
  pinMode(4, INPUT);
  pinMode(5, INPUT);
}

void setData(bool high) { gpio_set_level(SWDIO, high); }
void setClock(bool high) { gpio_set_level(SWCLK, high); }
bool readData() { return gpio_get_level(SWDIO); }
void delayUs(uint32_t us) { delayMicroseconds(us); }
void delayMs(uint32_t ms) { delay(ms); }
uint32_t nowMs() { return millis(); }
}

#endif
