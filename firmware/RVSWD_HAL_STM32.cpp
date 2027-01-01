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

#if defined(ARDUINO_ARCH_STM32)
#include <Arduino.h>
#include "RVSWD_HAL.h"
namespace RVSWD_HAL {
static constexpr uint32_t SWDIO = PA4, SWCLK = PA5;
void initBus() {
  pinMode(SWDIO, INPUT_PULLUP);
  pinMode(SWCLK, OUTPUT);
  digitalWrite(SWCLK, HIGH);
}
void releaseBus() {
  pinMode(SWDIO, INPUT);
  pinMode(SWCLK, INPUT);
}
void setData(bool high) {
  if (high) pinMode(SWDIO, INPUT_PULLUP);
  else {
    digitalWrite(SWDIO, LOW);
    pinMode(SWDIO, OUTPUT_OPEN_DRAIN);
    digitalWrite(SWDIO, LOW);
  }
}
void setClock(bool high) { digitalWrite(SWCLK, high ? HIGH : LOW); }
bool readData() { return digitalRead(SWDIO) == HIGH; }
void delayUs(uint32_t us) { delayMicroseconds(us); }
void delayMs(uint32_t ms) { delay(ms); }
uint32_t nowMs() { return millis(); }
}
#endif
