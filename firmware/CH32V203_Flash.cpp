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
#include "CH32V203_Flash.h"
#include "RVSWD_Core.h"
#include "RVSWD_HAL.h"

// Existing diagnostic output supplied by the sketch.
bool printRegister(uint8_t reg);

void testFlash() {
  RVSWD_HAL::initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  RVSWD_HAL::delayMs(10);

  swdWrite(0x16, 0x00000700);

  Serial.println();
  Serial.println("=== FLASH TEST V1.20 DEV ===");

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

    rvSerialPrintf(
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

    rvSerialPrintf(
      "0x%08lX: 0x%08lX | %s\n",
      (unsigned long)address,
      (unsigned long)value,
      ok ? "OK" : "ERROR"
    );
  }

  printRegister(0x16);

  RVSWD_HAL::releaseBus();

  Serial.println("Flash test complete.");
  Serial.println("No erase or programming performed.");
}

void testFlashRead() {
  RVSWD_HAL::initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  RVSWD_HAL::delayMs(10);

  swdWrite(0x16, 0x00000700);

  Serial.println("=== FLASH READ V1.20 DEV ===");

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

    rvSerialPrintf(
      "0x%08lX = 0x%08lX | %s\n",
      (unsigned long)address,
      (unsigned long)value,
      ok ? "OK" : "ERROR"
    );

    printRegister(0x16);
  }

  RVSWD_HAL::releaseBus();
  Serial.println("Test complete.");
}

void testFlashUnlock() {
  RVSWD_HAL::initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  RVSWD_HAL::delayMs(10);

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

  Serial.println("=== FLASH UNLOCK V1.20 DEV ===");

  if (!readMemory(CTLR, ctrl) ||
      !readMemory(STATR, status) ||
      !readMemory(OBR, obr) ||
      !readMemory(WPR, wpr)) {
    Serial.println("REGISTER READ ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  rvSerialPrintf("CTLR BEFORE: 0x%08lX\n", ctrl);
  rvSerialPrintf("STATR:       0x%08lX\n", status);
  rvSerialPrintf("OBR:         0x%08lX\n", obr);
  rvSerialPrintf("WPR:         0x%08lX\n", wpr);

  if (status & 1) {
    Serial.println("FLASH BUSY");
    RVSWD_HAL::releaseBus();
    return;
  }

  if (ctrl & 0x80) {
    Serial.println("Unlocking FLASH...");

    if (!writeMemory(KEYR, 0x45670123) ||
        !writeMemory(KEYR, 0xCDEF89AB)) {
      Serial.println("KEY WRITE ERROR");
      RVSWD_HAL::releaseBus();
      return;
    }
  }

  if (!readMemory(CTLR, ctrl)) {
    Serial.println("CTLR READ ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  rvSerialPrintf("CTLR AFTER: 0x%08lX\n", ctrl);

  if (!(ctrl & 0x80)) {
    Serial.println("FLASH UNLOCK SUCCESS!");
  } else {
    Serial.println("FLASH UNLOCK FAILED");
  }

  printRegister(0x16);
  RVSWD_HAL::releaseBus();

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
        rvSerialPrintf("FLASH ERROR: 0x%08lX\n",
                      (unsigned long)status);
        return false;
      }

      if (status & 0x20) {
        return writeMemory(0x4002200C, 0x20);
      }

      return true;
    }

    RVSWD_HAL::delayMs(1);
  }

  Serial.println("FLASH TIMEOUT");
  return false;
}

void programFlashBlink() {
  RVSWD_HAL::initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  RVSWD_HAL::delayMs(10);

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

  Serial.println("=== FLASH BLINK V1.20 DEV ===");

  // Verify destination is erased.
  for (size_t i = 0; i < sizeof(program) / 4; i++) {
    if (!readMemory(BASE + i * 4, value) ||
        value != 0xE339E339) {
      Serial.println("FLASH NOT EMPTY - ABORT");
      RVSWD_HAL::releaseBus();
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
    RVSWD_HAL::releaseBus();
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
      rvSerialPrintf("WRITE 0x%08lX OK\n",
                    (unsigned long)address);
    } else {
      rvSerialPrintf("WRITE FAILED: 0x%08lX\n",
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
    RVSWD_HAL::releaseBus();
    return;
  }

  // Verify all programmed words.
  Serial.println("Verifying Flash...");

  for (size_t i = 0; i < sizeof(program) / 4; i++) {
    uint32_t address = BASE + i * 4;

    if (!readMemory(address, value) ||
        value != program[i]) {

      rvSerialPrintf(
        "VERIFY FAILED: 0x%08lX\n",
        (unsigned long)address
      );

      rvSerialPrintf(
        "Expected: 0x%08lX\n",
        (unsigned long)program[i]
      );

      rvSerialPrintf(
        "Read:     0x%08lX\n",
        (unsigned long)value
      );

      RVSWD_HAL::releaseBus();
      return;
    }
  }

  Serial.println("FLASH VERIFY OK");
  Serial.println("84 BYTES PROGRAMMED!");
  Serial.println("POWER CYCLE TARGET NOW");

  RVSWD_HAL::releaseBus();
}
void testFlashErase(uint32_t BASE) {
  const uint32_t KEYR  = 0x40022004;
  const uint32_t STATR = 0x4002200C;
  const uint32_t CTLR  = 0x40022010;
  const uint32_t ADDR  = 0x40022014;

  
  const uint32_t SIZE = 4096;

  uint32_t ctrl = 0;
  uint32_t status = 0;
  uint32_t value = 0;
  uint32_t dmstatus = 0;

  Serial.println();
  Serial.println("=== FLASH ERASE V1.20 DEV ===");

  RVSWD_HAL::initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  RVSWD_HAL::delayMs(10);

  swdWrite(0x16, 0x00000700);

  // Confirm halted target.
  if (!swdRead(0x11, dmstatus) ||
      !(dmstatus & 0x200)) {
    Serial.println("TARGET HALT ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  if (!readMemory(CTLR, ctrl) ||
      !readMemory(STATR, status) ||
      !readMemory(BASE, value)) {
    Serial.println("READ ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  rvSerialPrintf("CTLR BEFORE: 0x%08lX\n", ctrl);
  rvSerialPrintf("STATR:       0x%08lX\n", status);
  rvSerialPrintf("FLASH BEFORE: 0x%08lX\n", value);

  if (status & 1) {
    Serial.println("FLASH BUSY - ABORT");
    RVSWD_HAL::releaseBus();
    return;
  }

  bool ok = true;

  // Unlock standard Flash operations.
  if (ctrl & 0x80) {
    ok = writeMemory(KEYR, 0x45670123) &&
         writeMemory(KEYR, 0xCDEF89AB);
  }

  if (!ok || !readMemory(CTLR, ctrl) ||
      (ctrl & 0x80)) {
    Serial.println("UNLOCK FAILED");
    RVSWD_HAL::releaseBus();
    return;
  }

  Serial.println("FLASH UNLOCKED");

  // Preserve fast-mode lock.
  const uint32_t idleCtrl = ctrl & 0x8000UL;

  // Clear status flags.
  ok = writeMemory(STATR, 0x34);

  // Standard erase mode: PER.
  if (ok)
    ok = writeMemory(CTLR, idleCtrl | 0x02);

  if (ok)
    ok = writeMemory(ADDR, BASE);

  Serial.println("Starting addressed erase...");

  // PER + STRT.
  if (ok)
    ok = writeMemory(CTLR, idleCtrl | 0x42);

  if (ok)
    ok = waitFlashReady();

  // Check busy state before cleanup.
  swdWrite(0x16, 0x00000700);

  if (!readMemory(STATR, status) ||
      (status & 1)) {
    Serial.println("FLASH STATE UNCERTAIN");
    Serial.println("DO NOT PROGRAM");
    RVSWD_HAL::releaseBus();
    return;
  }

  // Disable erase mode and lock.
  bool locked =
      writeMemory(CTLR, idleCtrl | 0x80) &&
      readMemory(CTLR, ctrl) &&
      (ctrl & 0x80);

  rvSerialPrintf("CTLR AFTER: 0x%08lX\n", ctrl);

  if (!ok || !locked) {
    Serial.println("ERASE OR LOCK ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  Serial.println("ERASE COMMAND OK");
  Serial.println("FLASH LOCKED");

  uint32_t countFF = 0;
  uint32_t countE339 = 0;
  uint32_t countOther = 0;

  Serial.println("Reading erased block...");

  for (uint32_t offset = 0;
       offset < SIZE; offset += 4) {

    if (!readMemory(BASE + offset, value)) {
      Serial.println("VERIFY READ ERROR");
      RVSWD_HAL::releaseBus();
      return;
    }

    if (offset < 32) {
      rvSerialPrintf("0x%08lX = 0x%08lX\n",
                    BASE + offset, value);
    }

    if (value == 0xFFFFFFFF)
      countFF++;
    else if (value == 0xE339E339)
      countE339++;
    else
      countOther++;
  }

  rvSerialPrintf("FFFFFFFF words: %lu\n", countFF);
  rvSerialPrintf("E339E339 words: %lu\n", countE339);
  rvSerialPrintf("OTHER words:    %lu\n", countOther);

  if (countFF == SIZE / 4) {
    Serial.println("FLASH ERASE VERIFY OK");
  } else if (countE339 == SIZE / 4) {
    Serial.println("UNIFORM E339 ERASE READBACK");
  } else {
    Serial.println("UNEXPECTED ERASE CONTENT");
  }

  RVSWD_HAL::releaseBus();

  Serial.println("ERASE TEST COMPLETE");
}
void testFlashSecondBlock() {
  const uint32_t KEYR  = 0x40022004;
  const uint32_t STATR = 0x4002200C;
  const uint32_t CTLR  = 0x40022010;

  const uint32_t BASE0 = 0x08000000;
  const uint32_t BASE1 = 0x08001000;

  const uint32_t pattern[] = {
    0x12345678,
    0xA5A55A5A,
    0x5555AAAA,
    0x87654321
  };

  uint32_t original[21];
  uint32_t ctrl = 0;
  uint32_t value = 0;
  uint32_t status = 0;
  uint32_t dmstatus = 0;

  Serial.println();
  Serial.println("=== FLASH BLOCK TEST V1.20 DEV ===");

  RVSWD_HAL::initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  RVSWD_HAL::delayMs(10);

  swdWrite(0x16, 0x00000700);

  if (!swdRead(0x11, dmstatus) ||
      !(dmstatus & 0x200)) {
    Serial.println("TARGET HALT ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  // Save original Blink contents.
  for (int i = 0; i < 21; i++) {
    if (!readMemory(BASE0 + i * 4, original[i])) {
      Serial.println("BLOCK 0 READ ERROR");
      RVSWD_HAL::releaseBus();
      return;
    }
  }

  Serial.println("BLOCK 0 BACKUP OK");

  // Check destination before writing.
  for (int i = 0; i < 4; i++) {
  uint32_t address = BASE1 + i * 4;
  bool ok = readMemory(address, value);

  rvSerialPrintf("0x%08lX = 0x%08lX | %s\n",
                address, value,
                ok ? "READ OK" : "READ ERROR");

  if (!ok || value != 0xE339E339) {
    Serial.println("BLOCK 1 NOT EMPTY - ABORT");
    RVSWD_HAL::releaseBus();
    return;
  }
}
  Serial.println("BLOCK 1 EMPTY OK");

  if (!readMemory(STATR, status) ||
      (status & 1) ||
      !readMemory(CTLR, ctrl)) {
    Serial.println("FLASH NOT READY");
    RVSWD_HAL::releaseBus();
    return;
  }

  bool ok = true;

  if (ctrl & 0x80) {
    ok = writeMemory(KEYR, 0x45670123) &&
         writeMemory(KEYR, 0xCDEF89AB);
  }

  if (!ok || !readMemory(CTLR, ctrl) ||
      (ctrl & 0x80)) {
    Serial.println("UNLOCK FAILED");
    RVSWD_HAL::releaseBus();
    return;
  }

  Serial.println("FLASH UNLOCKED");

  const uint32_t idleCtrl = ctrl & 0x8000UL;

  ok = writeMemory(STATR, 0x34) &&
       writeMemory(CTLR, idleCtrl | 1);

  // Write test patterns.
  for (int i = 0; ok && i < 4; i++) {
    uint32_t address = BASE1 + i * 4;

    ok = writeHalfWord(address,
                       pattern[i] & 0xFFFF) &&
         waitFlashReady();

    if (ok) {
      ok = writeHalfWord(address + 2,
                         pattern[i] >> 16) &&
           waitFlashReady();
    }

    rvSerialPrintf("WRITE 0x%08lX: %s\n",
                  address, ok ? "OK" : "ERROR");
  }

  swdWrite(0x16, 0x00000700);

  if (!readMemory(STATR, status) ||
      (status & 1)) {
    Serial.println("FLASH STATE UNCERTAIN");
    RVSWD_HAL::releaseBus();
    return;
  }

  bool locked =
      writeMemory(CTLR, idleCtrl | 0x80) &&
      readMemory(CTLR, ctrl) &&
      (ctrl & 0x80);

  if (!ok || !locked) {
    Serial.println("PROGRAM OR LOCK ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  Serial.println("FLASH LOCKED");

  // Verify new data.
  for (int i = 0; i < 4; i++) {
    if (!readMemory(BASE1 + i * 4, value) ||
        value != pattern[i]) {
      Serial.println("BLOCK 1 VERIFY FAILED");
      RVSWD_HAL::releaseBus();
      return;
    }

    rvSerialPrintf("0x%08lX = 0x%08lX OK\n",
                  BASE1 + i * 4, value);
  }

  Serial.println("BLOCK 1 VERIFY OK");

  // Check original Blink contents.
  for (int i = 0; i < 21; i++) {
    if (!readMemory(BASE0 + i * 4, value) ||
        value != original[i]) {
      Serial.println("BLOCK 0 CORRUPTED");
      RVSWD_HAL::releaseBus();
      return;
    }
  }

  Serial.println("BLOCK 0 UNCHANGED");
  Serial.println("SECOND BLOCK WRITE TEST PASSED");

  RVSWD_HAL::releaseBus();
}
void testFlashMassErase() {
  const uint32_t KEYR  = 0x40022004;
  const uint32_t STATR = 0x4002200C;
  const uint32_t CTLR  = 0x40022010;

  const uint32_t BASE = 0x08000000;
  const uint32_t SIZE = 64UL * 1024;
  const uint32_t EMPTY = 0xE339E339;

  uint32_t ctrl = 0;
  uint32_t status = 0;
  uint32_t value = 0;
  uint32_t dmstatus = 0;

  Serial.println();
  Serial.println("=== FLASH MASS ERASE V1.20 DEV ===");

  RVSWD_HAL::initBus();
  swdReset();

  swdWrite(0x10, 0x80000001);
  swdWrite(0x10, 0x80000001);
  RVSWD_HAL::delayMs(10);

  swdWrite(0x16, 0x00000700);

  // Confirm target is halted.
  if (!swdRead(0x11, dmstatus) ||
      !(dmstatus & 0x200)) {
    Serial.println("TARGET HALT ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  Serial.println("TARGET HALTED");

  // Check existing contents.
  if (!readMemory(BASE, value)) {
    Serial.println("BLOCK 0 READ ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  rvSerialPrintf("BLOCK 0 BEFORE: 0x%08lX\n", value);

  if (!readMemory(BASE + 0x1000, value)) {
    Serial.println("BLOCK 1 READ ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  rvSerialPrintf("BLOCK 1 BEFORE: 0x%08lX\n", value);

  if (!readMemory(CTLR, ctrl) ||
      !readMemory(STATR, status) ||
      (status & 1)) {
    Serial.println("FLASH NOT READY");
    RVSWD_HAL::releaseBus();
    return;
  }

  bool ok = true;

  // Unlock standard Flash operations.
  if (ctrl & 0x80) {
    ok = writeMemory(KEYR, 0x45670123) &&
         writeMemory(KEYR, 0xCDEF89AB);
  }

  if (!ok || !readMemory(CTLR, ctrl) ||
      (ctrl & 0x80)) {
    Serial.println("UNLOCK FAILED");
    RVSWD_HAL::releaseBus();
    return;
  }

  Serial.println("FLASH UNLOCKED");

  const uint32_t idleCtrl = ctrl & 0x8000UL;

  // Clear status flags.
  ok = writeMemory(STATR, 0x34);

  // MER: Mass Erase.
  if (ok)
    ok = writeMemory(CTLR, idleCtrl | 0x04);

  Serial.println("Starting MASS ERASE...");

  // MER + STRT.
  if (ok)
    ok = writeMemory(CTLR, idleCtrl | 0x44);

  // Wait for completion.
  if (ok) {
    uint32_t started = RVSWD_HAL::nowMs();

    while (true) {
      if (!readMemory(STATR, status)) {
        ok = false;
        break;
      }

      if (!(status & 1)) {
        if (status & 0x14)
          ok = false;

        if (status & 0x20) {
          if (!writeMemory(STATR, 0x20))
            ok = false;
        }

        break;
      }

      if (RVSWD_HAL::nowMs() - started > 5000) {
        Serial.println("MASS ERASE TIMEOUT");
        ok = false;
        break;
      }

      RVSWD_HAL::delayMs(1);
    }
  }

  // Confirm idle state before locking.
  swdWrite(0x16, 0x00000700);

  if (!readMemory(STATR, status) ||
      (status & 1)) {
    Serial.println("FLASH STATE UNCERTAIN");
    RVSWD_HAL::releaseBus();
    return;
  }

  bool locked =
      writeMemory(CTLR, idleCtrl | 0x80) &&
      readMemory(CTLR, ctrl) &&
      (ctrl & 0x80);

  if (!ok || !locked) {
    Serial.println("MASS ERASE OR LOCK ERROR");
    RVSWD_HAL::releaseBus();
    return;
  }

  Serial.println("MASS ERASE COMMAND OK");
  Serial.println("FLASH LOCKED");

  // Verify nominal 64 KB Flash.
  uint32_t erased = 0;
  uint32_t errors = 0;

  Serial.println("Verifying 64 KB Flash...");

  for (uint32_t offset = 0;
       offset < SIZE; offset += 4) {

    if (!readMemory(BASE + offset, value)) {
      rvSerialPrintf("READ ERROR: 0x%08lX\n",
                    BASE + offset);
      RVSWD_HAL::releaseBus();
      return;
    }

    if (value == EMPTY) {
      erased++;
    } else {
      errors++;

      if (errors <= 8) {
        rvSerialPrintf(
          "NOT EMPTY: 0x%08lX = 0x%08lX\n",
          BASE + offset, value);
      }
    }

    // Progress every 4 KB.
    if ((offset & 0xFFF) == 0xFFC) {
      rvSerialPrintf("Verified %lu / %lu KB\n",
                    (offset + 4) / 1024,
                    SIZE / 1024);
    }

    // Allow ESP32 background processing.
    if ((offset & 0xFF) == 0xFC)
      RVSWD_HAL::delayMs(1);
  }

  rvSerialPrintf("ERASED WORDS: %lu\n", erased);
  rvSerialPrintf("ERROR WORDS:  %lu\n", errors);

  if (errors == 0 && erased == SIZE / 4) {
    Serial.println("MASS ERASE VERIFY OK");
    Serial.println("64 KB VERIFIED");
  } else {
    Serial.println("MASS ERASE VERIFY FAILED");
  }

  RVSWD_HAL::releaseBus();

  Serial.println("MASS ERASE TEST COMPLETE");
}
// Project UI additions: PolyForm-Noncommercial-1.0.0 for independently owned additions only.
