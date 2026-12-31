
/*
 * Universal RVSWD Programmer v1.10.1
 * ESP32-C3 -> CH32V203F8P6
 *
 * Based on Nicolai Electronics RVSWD
 * Copyright (c) 2025 Nicolai Electronics
 * Mixed licensing: see LICENSE and LICENSES/.
 * Required Notice: Copyright (c) 2026 Piraniya24 (eligible project-owned additions).
 * Upstream-derived material remains MIT; no restriction on existing MIT rights.
 */

#include <Arduino.h>
#include "driver/gpio.h"

// MIT: adapted RVSWD transport (Nicolai Electronics).
#define SWDIO GPIO_NUM_4
#define SWCLK GPIO_NUM_5

uint32_t bitDelay = 2;

void waitBit() {
  delayMicroseconds(bitDelay);
}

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

void writeBit(bool bit) {
  gpio_set_level(SWCLK, 0);
  gpio_set_level(SWDIO, bit);
  waitBit();

  gpio_set_level(SWCLK, 1);
  waitBit();
}

bool readBit() {
  gpio_set_level(SWCLK, 0);
  gpio_set_level(SWDIO, 1);
  waitBit();

  gpio_set_level(SWCLK, 1);
  waitBit();

  return gpio_get_level(SWDIO);
}

void swdStart() {
  gpio_set_level(SWDIO, 1);
  gpio_set_level(SWCLK, 1);
  delayMicroseconds(5);

  gpio_set_level(SWDIO, 0);
  delayMicroseconds(3);

  gpio_set_level(SWCLK, 0);
  delayMicroseconds(3);
}

void swdStop() {
  gpio_set_level(SWCLK, 0);
  gpio_set_level(SWDIO, 0);
  waitBit();

  gpio_set_level(SWCLK, 1);
  waitBit();

  gpio_set_level(SWDIO, 1);
  waitBit();
}

void swdReset() {
  gpio_set_level(SWDIO, 1);

  for (int i = 0; i < 100; i++) {
    gpio_set_level(SWCLK, 0);
    waitBit();

    gpio_set_level(SWCLK, 1);
    waitBit();
  }

  swdStop();
}

void sendHeader(uint8_t reg, bool wr) {
  bool parity = false;

  for (int i = 6; i >= 0; i--) {
    bool bit = (reg >> i) & 1;
    writeBit(bit);
    parity ^= bit;
  }

  writeBit(wr);
  parity ^= wr;
  writeBit(parity);

  writeBit(1);
  writeBit(0);
  writeBit(1);
  writeBit(0);
  writeBit(1);
}

void sendTail() {
  writeBit(1);
  writeBit(0);
  writeBit(1);
  writeBit(1);
  writeBit(1);

  swdStop();
}

void swdWrite(uint8_t reg, uint32_t value) {
  swdStart();
  sendHeader(reg, true);

  bool parity = false;

  for (int i = 31; i >= 0; i--) {
    bool bit = (value >> i) & 1;
    writeBit(bit);
    parity ^= bit;
  }

  writeBit(parity);
  sendTail();
}

bool swdRead(uint8_t reg, uint32_t &value) {
  swdStart();
  sendHeader(reg, false);

  value = 0;
  bool parity = false;

  for (int i = 31; i >= 0; i--) {
    bool bit = readBit();

    if (bit) value |= (1UL << i);

    parity ^= bit;
  }

  bool receivedParity = readBit();

  sendTail();

  return parity == receivedParity;
}

// Project diagnostic additions: PolyForm-Noncommercial-1.0.0, only to the extent independently owned.
bool printRegister(uint8_t reg) {
  uint32_t value = 0;
  bool ok = swdRead(reg, value);

  bool valid = ok && value != 0xFFFFFFFFUL;

  Serial.printf(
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
  bitDelay = speedDelay;

  Serial.println();
  Serial.printf(
    "Bit delay: %lu us\n",
    (unsigned long)bitDelay
  );

  swdReset();
  delay(5);

  // Activate debug module and request halt.
  Serial.println("Activating debug module...");

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);

  delay(10);

  uint32_t status = 0;
  bool ok = swdRead(0x11, status);

  Serial.printf(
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
  initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  delay(10);

  // Clear abstract command errors
  swdWrite(0x16, 0x00000700);

  printRegister(0x16);

  // Read CPU register x0
  swdWrite(0x17, 0x00221000);
  delay(2);
  Serial.println("CPU x0:");
  printRegister(0x04);
  printRegister(0x16);

  // Read MISA CSR
  swdWrite(0x17, 0x00220301);
  delay(2);
  Serial.println("CPU MISA:");
  printRegister(0x04);
  printRegister(0x16);

  // Read DPC
  swdWrite(0x17, 0x002207B1);
  delay(2);
  Serial.println("CPU DPC:");
  printRegister(0x04);
  printRegister(0x16);

  releaseBus();
  Serial.println("CPU test complete.");
}

// MIT retained conservatively for debug/memory helpers related to upstream.
bool waitAbstract() {
  uint32_t status;

  for (int i = 0; i < 100; i++) {
    if (!swdRead(0x16, status)) return false;
    if (status == 0xFFFFFFFF) return false;

    if (!(status & 0x1000)) {
      return (status & 0x700) == 0;
    }

    delay(1);
  }

  return false;
}

bool writeCPUReg(uint16_t reg, uint32_t value) {
  swdWrite(0x04, value);
  swdWrite(0x17, 0x00230000UL | reg);
  return waitAbstract();
}

bool readCPUReg(uint16_t reg, uint32_t &value) {
  swdWrite(0x17, 0x00220000UL | reg);

  if (!waitAbstract()) return false;

  return swdRead(0x04, value);
}

bool executeInstruction(uint32_t instruction) {
  swdWrite(0x20, instruction);
  swdWrite(0x21, 0x00100073); // EBREAK

  swdWrite(0x17, 0x00240000);

  return waitAbstract();
}

bool readMemory(uint32_t address, uint32_t &value) {
  if (!writeCPUReg(0x1008, address)) return false;

  // LW x9, 0(x8)
  if (!executeInstruction(0x00042483)) return false;

  return readCPUReg(0x1009, value);
}

bool writeMemory(uint32_t address, uint32_t value) {
  if (!writeCPUReg(0x1008, address)) return false;
  if (!writeCPUReg(0x1009, value)) return false;

  // SW x9, 0(x8)
  return executeInstruction(0x00942023);
}

// Project test routines: PolyForm-Noncommercial-1.0.0 for independently owned additions only.
void testRAM() {
  initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  delay(10);

  swdWrite(0x16, 0x00000700);

  const uint32_t address = 0x20000000;
  const uint32_t pattern = 0x12345678;

  uint32_t original = 0;
  uint32_t result = 0;
  uint32_t savedX8 = 0;
  uint32_t savedX9 = 0;

  Serial.println("=== RAM TEST v1.10.1 ===");

  bool saved = readCPUReg(0x1008, savedX8) &&
               readCPUReg(0x1009, savedX9);

  if (!saved) {
    Serial.println("CPU register save FAILED");
  } else {
    if (readMemory(address, original)) {
      Serial.printf("Original: 0x%08lX\n",
                    (unsigned long)original);

      bool ok = writeMemory(address, pattern) &&
                readMemory(address, result);

      Serial.printf("Expected: 0x%08lX\n",
                    (unsigned long)pattern);

      Serial.printf("Readback: 0x%08lX\n",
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
  releaseBus();

  Serial.println("RAM test complete.");
}

void testBlink() {
  initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  delay(10);
  swdWrite(0x16, 0x00000700);

  const uint32_t RCC_APB2PCENR = 0x40021018;
  const uint32_t GPIOA_CFGLR   = 0x40010800;
  const uint32_t GPIOA_BSHR    = 0x40010810;

  uint32_t value;

  Serial.println("=== BLINK v1.10.1 ===");

  // Enable GPIOA clock
  if (!readMemory(RCC_APB2PCENR, value) ||
      !writeMemory(RCC_APB2PCENR, value | 4)) {
    Serial.println("RCC ERROR");
    releaseBus();
    return;
  }

  // PA0: push-pull output, 2 MHz
  if (!readMemory(GPIOA_CFGLR, value) ||
      !writeMemory(GPIOA_CFGLR,
                   (value & ~0xFUL) | 2)) {
    Serial.println("GPIO CONFIG ERROR");
    releaseBus();
    return;
  }

  Serial.println("GPIO configured");

  for (int i = 0; i < 10; i++) {
    if (!writeMemory(GPIOA_BSHR, 1)) {
      Serial.println("GPIO SET ERROR");
      break;
    }

    Serial.println("LED ON");
    delay(500);

    if (!writeMemory(GPIOA_BSHR, 1UL << 16)) {
      Serial.println("GPIO RESET ERROR");
      break;
    }

    Serial.println("LED OFF");
    delay(500);
  }

  printRegister(0x16);
  releaseBus();

  Serial.println("Blink test complete.");
}

void testAutonomousBlink() {
  initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  delay(10);

  swdWrite(0x16, 0x00000700);

  Serial.println();
  Serial.println("=== AUTONOMOUS BLINK v1.10.1 ===");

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

    0x001E83B7, // lui t2, 0x1e8
    0xFFF38393, // addi t2, t2, -1
    0xFE039EE3, // bnez t2, -4

    0x00010337, // lui t1, 0x10
    0x0062A823, // sw t1, 16(t0)

    0x001E83B7, // lui t2, 0x1e8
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
      Serial.printf("WRITE ERROR at 0x%08lX\n",
                    (unsigned long)address);
      printRegister(0x16);
      releaseBus();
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

      Serial.printf("VERIFY ERROR at 0x%08lX\n",
                    (unsigned long)address);
      releaseBus();
      return;
    }
  }

  Serial.println("RAM VERIFY OK");

  // Synchronize instruction stream
  if (!executeInstruction(0x0000100F)) {
    Serial.println("FENCE.I ERROR");
    releaseBus();
    return;
  }

  // Set Debug Program Counter
  if (!writeCPUReg(0x07B1, RAM_BASE)) {
    Serial.println("DPC WRITE ERROR");
    releaseBus();
    return;
  }

  uint32_t dpc = 0;

  if (!readCPUReg(0x07B1, dpc) ||
      dpc != RAM_BASE) {
    Serial.println("DPC VERIFY ERROR");
    releaseBus();
    return;
  }

  Serial.printf("DPC = 0x%08lX\n",
                (unsigned long)dpc);

  // Resume CPU
  swdWrite(0x10, 0x40000001);
  delay(20);

  Serial.println("CPU resume requested");

  printRegister(0x11);

  swdWrite(0x10, 0x00000001);

  releaseBus();

  Serial.println("RVSWD bus released");
  Serial.println("Watch the LED!");
  Serial.println("CH32 should now run independently.");
}

void testFlash() {
  initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  delay(10);

  swdWrite(0x16, 0x00000700);

  Serial.println();
  Serial.println("=== FLASH TEST v1.10.1 ===");

  const uint32_t addresses[] = {
    0x40022000, // FLASH_ACTLR
    0x4002200C, // FLASH_STATR
    0x40022010, // FLASH_CTLR
    0x4002201C, // FLASH_OBR
    0x40022020, // FLASH_WPR
    0x1FFFF7E0, // Flash size information
    0x1FFFF7E8, // UID word 0
    0x1FFFF7EC, // UID word 1
    0x1FFFF7F0  // UID word 2
  };

  for (uint32_t address : addresses) {
    uint32_t value = 0;

    swdWrite(0x16, 0x00000700);

    bool ok = readMemory(address, value);

    Serial.printf(
      "0x%08lX = 0x%08lX | %s\n",
      (unsigned long)address,
      (unsigned long)value,
      ok ? "OK" : "ERROR"
    );
  }

  Serial.println();
  Serial.println("Flash first 64 bytes:");

  for (int i = 0; i < 16; i++) {
    uint32_t address = 0x08000000 + i * 4;
    uint32_t value = 0;

    swdWrite(0x16, 0x00000700);

    bool ok = readMemory(address, value);

    Serial.printf(
      "0x%08lX: 0x%08lX | %s\n",
      (unsigned long)address,
      (unsigned long)value,
      ok ? "OK" : "ERROR"
    );
  }

  printRegister(0x16);

  releaseBus();

  Serial.println("Flash test complete.");
  Serial.println("No erase or programming performed.");
}

void testFlashRead() {
  initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  delay(10);

  swdWrite(0x16, 0x00000700);

  Serial.println("=== FLASH READ v1.10.1 ===");

  const uint32_t addresses[] = {
    0x1FFFF7E8,
    0x08000000,
    0x1FFFF7EC,
    0x08000000,
    0x1FFFF7F0,
    0x08000000,
    0x00000000,
    0x08000004
  };

  for (uint32_t address : addresses) {
    uint32_t value = 0;

    swdWrite(0x16, 0x00000700);

    bool ok = writeCPUReg(0x1009, 0xA5A55A5A)
              && readMemory(address, value);

    Serial.printf(
      "0x%08lX = 0x%08lX | %s\n",
      (unsigned long)address,
      (unsigned long)value,
      ok ? "OK" : "ERROR"
    );

    printRegister(0x16);
  }

  releaseBus();
  Serial.println("Test complete.");
}

void testFlashUnlock() {
  initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  delay(10);

  swdWrite(0x16, 0x00000700);

  const uint32_t KEYR  = 0x40022004;
  const uint32_t STATR = 0x4002200C;
  const uint32_t CTLR  = 0x40022010;
  const uint32_t OBR   = 0x4002201C;
  const uint32_t WPR   = 0x40022020;

  uint32_t ctrl = 0;
  uint32_t status = 0;
  uint32_t obr = 0;
  uint32_t wpr = 0;

  Serial.println("=== FLASH UNLOCK v1.10.1 ===");

  if (!readMemory(CTLR, ctrl) ||
      !readMemory(STATR, status) ||
      !readMemory(OBR, obr) ||
      !readMemory(WPR, wpr)) {
    Serial.println("REGISTER READ ERROR");
    releaseBus();
    return;
  }

  Serial.printf("CTLR BEFORE: 0x%08lX\n", ctrl);
  Serial.printf("STATR:       0x%08lX\n", status);
  Serial.printf("OBR:         0x%08lX\n", obr);
  Serial.printf("WPR:         0x%08lX\n", wpr);

  if (status & 1) {
    Serial.println("FLASH BUSY");
    releaseBus();
    return;
  }

  if (ctrl & 0x80) {
    Serial.println("Unlocking FLASH...");

    if (!writeMemory(KEYR, 0x45670123) ||
        !writeMemory(KEYR, 0xCDEF89AB)) {
      Serial.println("KEY WRITE ERROR");
      releaseBus();
      return;
    }
  }

  if (!readMemory(CTLR, ctrl)) {
    Serial.println("CTLR READ ERROR");
    releaseBus();
    return;
  }

  Serial.printf("CTLR AFTER: 0x%08lX\n", ctrl);

  if (!(ctrl & 0x80)) {
    Serial.println("FLASH UNLOCK SUCCESS!");
  } else {
    Serial.println("FLASH UNLOCK FAILED");
  }

  printRegister(0x16);
  releaseBus();

  Serial.println("No erase or programming performed.");
}

// Flash helpers and programming sequence: MIT retained conservatively where upstream-related.
bool writeHalfWord(uint32_t address, uint16_t value) {
  if (!writeCPUReg(0x1008, address)) return false;
  if (!writeCPUReg(0x1009, value)) return false;

  // SH x9, 0(x8)
  return executeInstruction(0x00941023);
}

bool waitFlashReady() {
  uint32_t status = 0;

  for (int i = 0; i < 200; i++) {
    if (!readMemory(0x4002200C, status)) {
      return false;
    }

    if (!(status & 1)) {
      if (status & 0x14) {
        Serial.printf("FLASH ERROR: 0x%08lX\n",
                      (unsigned long)status);
        return false;
      }

      if (status & 0x20) {
        return writeMemory(0x4002200C, 0x20);
      }

      return true;
    }

    delay(1);
  }

  Serial.println("FLASH TIMEOUT");
  return false;
}

void programFlashBlink() {
  initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  delay(10);

  swdWrite(0x16, 0x00000700);

  const uint32_t KEYR  = 0x40022004;
  const uint32_t STATR = 0x4002200C;
  const uint32_t CTLR  = 0x40022010;
  const uint32_t BASE  = 0x08000000;

  // PA0 Blink payload verified in earlier hardware experiments
  const uint32_t program[] = {
    0x400212B7,
    0x0182A303,
    0x00436313,
    0x0062AC23,

    0x400112B7,
    0x80028293,
    0x0002A303,
    0xFF037313,
    0x00236313,
    0x0062A023,

    0x00100313,
    0x0062A823,

    0x001E83B7,
    0xFFF38393,
    0xFE039EE3,

    0x00010337,
    0x0062A823,

    0x001E83B7,
    0xFFF38393,
    0xFE039EE3,

    0xFD9FF06F
  };

  uint32_t ctrl = 0;
  uint32_t value = 0;
  bool ok = true;

  Serial.println("=== FLASH BLINK v1.10.1 ===");

  // Verify destination is erased.
  for (size_t i = 0; i < sizeof(program) / 4; i++) {
    if (!readMemory(BASE + i * 4, value) ||
        value != 0xE339E339) {
      Serial.println("FLASH NOT EMPTY - ABORT");
      releaseBus();
      return;
    }
  }

  Serial.println("FLASH EMPTY OK");

  // Unlock standard programming.
  ok = readMemory(CTLR, ctrl);

  if (ok && (ctrl & 0x80)) {
    ok = writeMemory(KEYR, 0x45670123) &&
         writeMemory(KEYR, 0xCDEF89AB);
  }

  if (!ok || !readMemory(CTLR, ctrl) ||
      (ctrl & 0x80)) {
    Serial.println("UNLOCK FAILED");
    releaseBus();
    return;
  }

  Serial.println("FLASH UNLOCKED");

  // Clear status flags.
  ok = writeMemory(STATR, 0x34);

  // Enable standard programming.
  if (ok) {
    ok = writeMemory(CTLR, ctrl | 1);
  }

  Serial.println("Programming 84 bytes...");

  for (size_t i = 0;
       ok && i < sizeof(program) / 4;
       i++) {

    uint32_t address = BASE + i * 4;

    ok = writeHalfWord(
           address,
           program[i] & 0xFFFF
         ) && waitFlashReady();

    if (ok) {
      ok = writeHalfWord(
             address + 2,
             program[i] >> 16
           ) && waitFlashReady();
    }

    if (ok) {
      Serial.printf("WRITE 0x%08lX OK\n",
                    (unsigned long)address);
    } else {
      Serial.printf("WRITE FAILED: 0x%08lX\n",
                    (unsigned long)address);
    }
  }

  // Disable programming and lock Flash.
  swdWrite(0x16, 0x00000700);

  bool locked = writeMemory(CTLR, (ctrl & ~1UL) | 0x80);

  Serial.println(locked ?
    "FLASH LOCKED" : "FLASH LOCK ERROR");

  if (!ok || !locked) {
    printRegister(0x16);
    releaseBus();
    return;
  }

  // Verify all programmed words.
  Serial.println("Verifying Flash...");

  for (size_t i = 0; i < sizeof(program) / 4; i++) {
    uint32_t address = BASE + i * 4;

    if (!readMemory(address, value) ||
        value != program[i]) {

      Serial.printf(
        "VERIFY FAILED: 0x%08lX\n",
        (unsigned long)address
      );

      Serial.printf(
        "Expected: 0x%08lX\n",
        (unsigned long)program[i]
      );

      Serial.printf(
        "Read:     0x%08lX\n",
        (unsigned long)value
      );

      releaseBus();
      return;
    }
  }

  Serial.println("FLASH VERIFY OK");
  Serial.println("84 BYTES PROGRAMMED!");
  Serial.println("POWER CYCLE TARGET NOW");

  releaseBus();
}

// Project UI additions: PolyForm-Noncommercial-1.0.0 for independently owned additions only.
void setup() {
  releaseBus();

  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("========================");
  Serial.println("Universal RVSWD Programmer v1.10.1");
  Serial.println("ESP32-C3 -> CH32V203");
  Serial.println("SWDIO: GPIO4");
  Serial.println("SWCLK: GPIO5");
  Serial.println("Flash programming enabled; erase not implemented");
  Serial.println("========================");
  Serial.println("Ready. Send R to test.");
}

void loop() {
  if (!Serial.available()) return;

  char cmd = Serial.read();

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

  initBus();
  delay(10);

  Serial.println("Starting RVSWD scan...");

  if (!gpio_get_level(SWDIO)) {
    Serial.println("ERROR: SWDIO stuck LOW");
    releaseBus();
    return;
  }

  const uint32_t delays[] = {1, 2, 5, 10};
  bool connected = false;

  for (uint32_t d : delays) {
    if (testSpeed(d)) {
      connected = true;
      break;
    }

    delay(100);
  }

  releaseBus();

  Serial.println();

  if (connected) {
    Serial.println("SUCCESS: Target responded!");
  } else {
    Serial.println("No confirmed target response.");
  }

  Serial.println("Test complete.");
  Serial.println("Ready. Send R to test.");
}

