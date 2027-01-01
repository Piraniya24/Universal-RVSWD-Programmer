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

#if defined(ARDUINO_ARCH_RP2040) && !defined(ARDUINO_ARCH_MBED)
#include "RVSWD_HAL.h"
#include <Arduino.h>
#include <hardware/gpio.h>

namespace RVSWD_HAL {
static constexpr unsigned SWDIO = 4, SWCLK = 5;
void initBus() {
  gpio_init(SWDIO);
  gpio_put(SWDIO, 0); // Output latch stays low: open drain via direction.
  gpio_set_dir(SWDIO, GPIO_IN);
  gpio_pull_up(SWDIO);
  gpio_init(SWCLK);
  gpio_disable_pulls(SWCLK);
  gpio_put(SWCLK, 1);
  gpio_set_dir(SWCLK, GPIO_OUT);
}
void releaseBus() {
  gpio_set_dir(SWDIO, GPIO_IN);
  gpio_set_dir(SWCLK, GPIO_IN);
  gpio_disable_pulls(SWDIO);
  gpio_disable_pulls(SWCLK);
}
void setData(bool high) { gpio_set_dir(SWDIO, high ? GPIO_IN : GPIO_OUT); }
void setClock(bool high) { gpio_put(SWCLK, high); }
bool readData() { return gpio_get(SWDIO); }
void delayUs(uint32_t us) { delayMicroseconds(us); }
void delayMs(uint32_t ms) { delay(ms); }
uint32_t nowMs() { return millis(); }
}
#endif
