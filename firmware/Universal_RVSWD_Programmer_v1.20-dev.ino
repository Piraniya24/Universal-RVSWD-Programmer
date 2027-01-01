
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

#include <Arduino.h>
#include "RVSWD_Print.h"
#include "RVSWD_HAL.h"
#include "RVSWD_Core.h"

bool printRegister(uint8_t reg);
bool testSpeed(uint32_t speedDelay);
void testCPU();
void testRAM();
void testBlink();
void testAutonomousBlink();
#include "CH32V203_Flash.h"

// Project diagnostic additions: PolyForm-Noncommercial-1.0.0, only to the extent independently owned.
bool printRegister(uint8_t reg) {
  uint32_t value = 0;
  bool ok = swdRead(reg, value);

  bool valid = ok && value != 0xFFFFFFFFUL;

  rvSerialPrintf(
    "REG 0x%02X = 0x%08lX | %s\n",
    reg,
    (unsigned long)value,
    !ok ? "PARITY ERROR" :
    !valid ? "NO RESPONSE" :
    "PARITY OK"
  );

  return valid && value != 0;
}

bool testSpeed(uint32_t speedDelay) {
  setBitDelay(speedDelay);

  Serial.println();
  rvSerialPrintf(
    "Bit delay: %lu us\n",
    (unsigned long)getBitDelay()
  );

  swdReset();
  RVSWD_HAL::delayMs(5);

  // Activate debug module and request halt.
  Serial.println("Activating debug module...");

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);

  RVSWD_HAL::delayMs(10);

  uint32_t status = 0;
  bool ok = swdRead(0x11, status);

  rvSerialPrintf(
    "DMSTATUS = 0x%08lX | %s\n",
    (unsigned long)status,
    ok ? "PARITY OK" : "PARITY ERROR"
  );

  bool halted =
    ok &&
    status != 0xFFFFFFFFUL &&
    ((status >> 8) & 3) == 3;

  if (halted) {
    Serial.println("TARGET HALTED");
    swdWrite(0x10, 0x00000001);
  }

  printRegister(0x10);
  printRegister(0x12);
  printRegister(0x16);
  printRegister(0x7C);
  printRegister(0x7D);
  printRegister(0x7E);

  return halted;
}
void testCPU() {
  RVSWD_HAL::initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  RVSWD_HAL::delayMs(10);

  // Clear abstract command errors
  swdWrite(0x16, 0x00000700);

  printRegister(0x16);

  // Read CPU register x0
  swdWrite(0x17, 0x00221000);
  RVSWD_HAL::delayMs(2);
  Serial.println("CPU x0:");
  printRegister(0x04);
  printRegister(0x16);

  // Read MISA CSR
  swdWrite(0x17, 0x00220301);
  RVSWD_HAL::delayMs(2);
  Serial.println("CPU MISA:");
  printRegister(0x04);
  printRegister(0x16);

  // Read DPC
  swdWrite(0x17, 0x002207B1);
  RVSWD_HAL::delayMs(2);
  Serial.println("CPU DPC:");
  printRegister(0x04);
  printRegister(0x16);

  RVSWD_HAL::releaseBus();
  Serial.println("CPU test complete.");
}

// Project test routines: PolyForm-Noncommercial-1.0.0 for independently owned additions only.
void testRAM() {
  RVSWD_HAL::initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  RVSWD_HAL::delayMs(10);

  swdWrite(0x16, 0x00000700);

  const uint32_t address = 0x20000000;
  const uint32_t pattern = 0x12345678;

  uint32_t original = 0;
  uint32_t result = 0;
  uint32_t savedX8 = 0;
  uint32_t savedX9 = 0;

  Serial.println("=== RAM TEST V1.20 DEV ===");

  bool saved = readCPUReg(0x1008, savedX8) &&
               readCPUReg(0x1009, savedX9);

  if (!saved) {
    Serial.println("CPU register save FAILED");
  } else {
    if (readMemory(address, original)) {
      rvSerialPrintf("Original: 0x%08lX\n",
                    (unsigned long)original);

      bool ok = writeMemory(address, pattern) &&
                readMemory(address, result);

      rvSerialPrintf("Expected: 0x%08lX\n",
                    (unsigned long)pattern);

      rvSerialPrintf("Readback: 0x%08lX\n",
                    (unsigned long)result);

      if (ok && result == pattern) {
        Serial.println("RAM TEST PASSED!");
      } else {
        Serial.println("RAM TEST FAILED");
      }

      swdWrite(0x16, 0x00000700);

      bool restored = writeMemory(address, original);

      Serial.println(restored ?
        "RAM restore OK" : "RAM restore FAILED");
    } else {
      Serial.println("RAM read FAILED");
    }

    swdWrite(0x16, 0x00000700);

    bool r8 = writeCPUReg(0x1008, savedX8);
    bool r9 = writeCPUReg(0x1009, savedX9);

    Serial.println(r8 && r9 ?
      "CPU registers restored" :
      "CPU register restore FAILED");
  }

  printRegister(0x16);
  RVSWD_HAL::releaseBus();

  Serial.println("RAM test complete.");
}

void testBlink() {
  RVSWD_HAL::initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  RVSWD_HAL::delayMs(10);
  swdWrite(0x16, 0x00000700);

  const uint32_t RCC_APB2PCENR = 0x40021018;
  const uint32_t GPIOA_CFGLR   = 0x40010800;
  const uint32_t GPIOA_BSHR    = 0x40010810;

  uint32_t value;

  Serial.println("=== BLINK V1.20 DEV ===");

  // Enable GPIOA clock
  if (!readMemory(RCC_APB2PCENR, value) ||
      !writeMemory(RCC_APB2PCENR, value | 4)) {
    Serial.println("RCC ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  // PA0: push-pull output, 2 MHz
  if (!readMemory(GPIOA_CFGLR, value) ||
      !writeMemory(GPIOA_CFGLR,
                   (value & ~0xFUL) | 2)) {
    Serial.println("GPIO CONFIG ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  Serial.println("GPIO configured");

  for (int i = 0; i < 10; i++) {
    if (!writeMemory(GPIOA_BSHR, 1)) {
      Serial.println("GPIO SET ERROR");
      break;
    }

    Serial.println("LED ON");
    RVSWD_HAL::delayMs(500);

    if (!writeMemory(GPIOA_BSHR, 1UL << 16)) {
      Serial.println("GPIO RESET ERROR");
      break;
    }

    Serial.println("LED OFF");
    RVSWD_HAL::delayMs(500);
  }

  printRegister(0x16);
  RVSWD_HAL::releaseBus();

  Serial.println("Blink test complete.");
}

void testAutonomousBlink() {
  RVSWD_HAL::initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  RVSWD_HAL::delayMs(10);

  swdWrite(0x16, 0x00000700);

  Serial.println();
  Serial.println("=== AUTONOMOUS BLINK V1.20 DEV ===");

  const uint32_t RAM_BASE = 0x20000000;

  const uint32_t program[] = {
    0x400212B7, // lui t0, 0x40021
    0x0182A303, // lw t1, 24(t0)
    0x00436313, // ori t1, t1, 4
    0x0062AC23, // sw t1, 24(t0)

    0x400112B7, // lui t0, 0x40010
    0x80028293, // addi t0, t0, -2048
    0x0002A303, // lw t1, 0(t0)
    0xFF037313, // andi t1, t1, -16
    0x00236313, // ori t1, t1, 2
    0x0062A023, // sw t1, 0(t0)

    0x00100313, // li t1, 1
    0x0062A823, // sw t1, 16(t0)

    0x007A03B7, // lui t2, 0x1e8
    0xFFF38393, // addi t2, t2, -1
    0xFE039EE3, // bnez t2, -4

    0x00010337, // lui t1, 0x10
    0x0062A823, // sw t1, 16(t0)

    0x007A03B7, // lui t2, 0x1e8
    0xFFF38393, // addi t2, t2, -1
    0xFE039EE3, // bnez t2, -4

    0xFD9FF06F  // j -40
  };

  // Upload machine code into RAM
  Serial.println("Uploading program to RAM...");

  for (size_t i = 0;
       i < sizeof(program) / sizeof(program[0]);
       i++) {

    uint32_t address = RAM_BASE + i * 4;

    if (!writeMemory(address, program[i])) {
      rvSerialPrintf("WRITE ERROR at 0x%08lX\n",
                    (unsigned long)address);
      printRegister(0x16);
      RVSWD_HAL::releaseBus();
      return;
    }
  }

  // Verify uploaded program
  Serial.println("Verifying RAM...");

  for (size_t i = 0;
       i < sizeof(program) / sizeof(program[0]);
       i++) {

    uint32_t value = 0;
    uint32_t address = RAM_BASE + i * 4;

    if (!readMemory(address, value) ||
        value != program[i]) {

      rvSerialPrintf("VERIFY ERROR at 0x%08lX\n",
                    (unsigned long)address);
      RVSWD_HAL::releaseBus();
      return;
    }
  }

  Serial.println("RAM VERIFY OK");

  // Synchronize instruction stream
  if (!executeInstruction(0x0000100F)) {
    Serial.println("FENCE.I ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  // Set Debug Program Counter
  if (!writeCPUReg(0x07B1, RAM_BASE)) {
    Serial.println("DPC WRITE ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  uint32_t dpc = 0;

  if (!readCPUReg(0x07B1, dpc) ||
      dpc != RAM_BASE) {
    Serial.println("DPC VERIFY ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  rvSerialPrintf("DPC = 0x%08lX\n",
                (unsigned long)dpc);

  // Resume CPU
  swdWrite(0x10, 0x40000001);
  RVSWD_HAL::delayMs(20);

  Serial.println("CPU resume requested");

  printRegister(0x11);

  swdWrite(0x10, 0x00000001);

  RVSWD_HAL::releaseBus();

  Serial.println("RVSWD bus released");
  Serial.println("Watch the LED!");
  Serial.println("CH32 should now run independently.");
}

void setup() {
  RVSWD_HAL::releaseBus();

  Serial.begin(115200);
  RVSWD_HAL::delayMs(1500);

  Serial.println();
  Serial.println("========================");
  Serial.println("Universal RVSWD Programmer v1.20-dev");
#if defined(ARDUINO_ARCH_ESP32)
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  Serial.println("ESP32-S3 -> CH32V203");
#else
  Serial.println("ESP32 -> CH32V203");
#endif
#elif defined(ARDUINO_ARCH_RP2040) && !defined(ARDUINO_ARCH_MBED)
  Serial.println("RP2040 -> CH32V203");
#elif defined(ARDUINO_ARCH_STM32)
  Serial.println("STM32 -> CH32V203");
#else
#error Unsupported host: select ESP32, STM32 or Arduino-Pico RP2040 core
#endif
#if defined(ARDUINO_ARCH_STM32)
  Serial.println("SWDIO: PA4");
  Serial.println("SWCLK: PA5");
#else
  Serial.println("SWDIO: GPIO4");
  Serial.println("SWCLK: GPIO5");
#endif
  Serial.println("Flash programming, selective erase and mass erase enabled");
  Serial.println("========================");
  Serial.println("Ready. Send R to test.");
}

void loop() {
  if (!Serial.available()) return;

  char cmd = Serial.read();
if (cmd == 'X' || cmd == 'x') {
  testFlashMassErase();
  return;
}
if (cmd == 'S' || cmd == 's') {
  testFlashSecondBlock();
  return;
}  
if (cmd == 'E' || cmd == 'e') {
  testFlashErase(0x08000000);
  return;
}

if (cmd == 'D' || cmd == 'd') {
  testFlashErase(0x08001000);
  return;
}
if (cmd == 'P' || cmd == 'p') {
  programFlashBlink();
  return;
}

if (cmd == 'U' || cmd == 'u') {
  testFlashUnlock();
  return;
}


if (cmd == 'T' || cmd == 't') {
  testFlashRead();
  return;
}

if (cmd == 'F' || cmd == 'f') {
  testFlash();
  return;
}


if (cmd == 'A' || cmd == 'a') {
  testAutonomousBlink();
  return;
}

if (cmd == 'B' || cmd == 'b') {
  testBlink();
  return;
}

if (cmd == 'M' || cmd == 'm') {
  testRAM();
  return;
}


if (cmd == 'C' || cmd == 'c') {
  testCPU();
  return;
}


  if (cmd != 'R' && cmd != 'r') return;

  RVSWD_HAL::initBus();
  RVSWD_HAL::delayMs(10);

  Serial.println("Starting RVSWD scan...");

  if (!RVSWD_HAL::readData()) {
    Serial.println("ERROR: SWDIO stuck LOW");
    RVSWD_HAL::releaseBus();
    return;
  }

  const uint32_t delays[] = {1, 2, 5, 10};
  bool connected = false;

  for (uint32_t d : delays) {
    if (testSpeed(d)) {
      connected = true;
      break;
    }

    RVSWD_HAL::delayMs(100);
  }

  RVSWD_HAL::releaseBus();

  Serial.println();

  if (connected) {
    Serial.println("SUCCESS: Target responded!");
  } else {
    Serial.println("No confirmed target response.");
  }

  Serial.println("Test complete.");
  Serial.println("Ready. Send R to test.");
}

