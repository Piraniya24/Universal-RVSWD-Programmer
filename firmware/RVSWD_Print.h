#pragma once
#include <Arduino.h>
#if defined(ARDUINO_ARCH_STM32)
#include <stdarg.h>
#include <stdio.h>
static inline void rvSerialPrintf(const char *fmt, ...) {
  char buf[192];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  Serial.print(buf);
}
#else
#define rvSerialPrintf Serial.printf
#endif
