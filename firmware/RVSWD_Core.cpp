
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

#include "RVSWD_Core.h"
#include "RVSWD_HAL.h"

// MIT: adapted RVSWD transport (Nicolai Electronics).

static uint32_t bitDelay = 2;

void setBitDelay(uint32_t us) { bitDelay = us; }
uint32_t getBitDelay() { return bitDelay; }

static void waitBit() {
  RVSWD_HAL::delayUs(bitDelay);
}

static void writeBit(bool bit) {
  RVSWD_HAL::setClock(0);
  RVSWD_HAL::setData(bit);
  waitBit();

  RVSWD_HAL::setClock(1);
  waitBit();
}

static bool readBit() {
  RVSWD_HAL::setClock(0);
  RVSWD_HAL::setData(1);
  waitBit();

  RVSWD_HAL::setClock(1);
  waitBit();

  return RVSWD_HAL::readData();
}

static void swdStart() {
  RVSWD_HAL::setData(1);
  RVSWD_HAL::setClock(1);
  RVSWD_HAL::delayUs(5);

  RVSWD_HAL::setData(0);
  RVSWD_HAL::delayUs(3);

  RVSWD_HAL::setClock(0);
  RVSWD_HAL::delayUs(3);
}

static void swdStop() {
  RVSWD_HAL::setClock(0);
  RVSWD_HAL::setData(0);
  waitBit();

  RVSWD_HAL::setClock(1);
  waitBit();

  RVSWD_HAL::setData(1);
  waitBit();
}

void swdReset() {
  RVSWD_HAL::setData(1);

  for (int i = 0; i < 100; i++) {
    RVSWD_HAL::setClock(0);
    waitBit();

    RVSWD_HAL::setClock(1);
    waitBit();
  }

  swdStop();
}

static void sendHeader(uint8_t reg, bool wr) {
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

static void sendTail() {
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

// MIT retained conservatively for debug/memory helpers related to upstream.
static bool waitAbstract() {
  uint32_t status;

  for (int i = 0; i < 100; i++) {
    if (!swdRead(0x16, status)) return false;
    if (status == 0xFFFFFFFF) return false;

    if (!(status & 0x1000)) {
      return (status & 0x700) == 0;
    }

    RVSWD_HAL::delayMs(1);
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

