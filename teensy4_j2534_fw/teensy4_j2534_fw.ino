// ============================================================================
// Teensy 4.0 Dual-CAN J2534 PassThru Interface
// Author  : Kaan Yıldırım (Ayem Kaan Yildirim)
// Website : https://kaanyildirim.com/
// Repo    : https://github.com/AyemKaan/teensy4-dual-can-j2534
// Copyright (C) 2026 Kaan Yıldırım (Ayem Kaan Yildirim) — Licensed under GNU GPL-3.0
// SPDX-License-Identifier: GPL-3.0-or-later
// GPL-3.0 Sec. 7(b): Mandatory attribution — retain Kaan Yıldırım, https://kaanyildirim.com/ & https://github.com/AyemKaan/teensy4-dual-can-j2534 in all copies, UIs & forks.
// ============================================================================
// ============================================================================
// Volvo OBD Professional - Teensy 4.0 Dual-CAN J2534 Bridge Firmware
// Board: PJRC Teensy 4.0 (NXP i.MXRT1062, FlexCAN1 + FlexCAN2)
//
// Hardware Pinout (3.3V Logic ONLY - Do NOT connect 5V transceivers!):
//   CAN1 (HS-CAN, 500 kbps): Pin 22 (CTX1), Pin 23 (CRX1) -> OBD Pins 6 / 14
//   CAN2 (MS-CAN, 125 kbps): Pin 1  (CTX2), Pin 0  (CRX2) -> OBD Pins 3 / 11
//   K-Line (ISO9141/14230):  Pin 7  (RX2),  Pin 8  (TX2)  -> L9637D -> OBD Pin 7
//   L-Line (Optional Init):  Pin 6  (TX)   -> 2N7000 (HIGH=0V active, LOW=+12V idle) -> OBD Pin 15
//   Pins 2 & 3 (optional external timing jumpers): forced INPUT_DISABLE
//   ADC  (Optional VBATT):   Pin 14 (A0) via 100k / 22k divider + 10nF cap from OBD Pin 16
//   LED  (Activity):         Pin 13 (LED_BUILTIN)
// ============================================================================

#include <FlexCAN_T4.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

FlexCAN_T4<CAN1, RX_SIZE_256, TX_SIZE_64> canHs;
FlexCAN_T4<CAN2, RX_SIZE_256, TX_SIZE_64> canMs;

static const uint8_t kKLineRxPin = 7; // Serial2 RX2
static const uint8_t kKLineTxPin = 8; // Serial2 TX2
static const uint8_t kLLineTxPin = 6; // 2N7000 gate (LOW = +12V idle, HIGH = 0V active)
static const uint8_t kVbattPin = 14;  // A0
static const uint8_t kLedPin = LED_BUILTIN;
static const int kMaxPeriodicSlots = 16;

struct PeriodicSlot {
  bool active = false;
  uint8_t bus = 1; // 1 = HS-CAN, 2 = MS-CAN, 3 = K-Line
  uint32_t intervalMs = 4000;
  uint32_t lastSentMs = 0;
  CAN_message_t msg;
  uint8_t kBuf[16];
  uint8_t kLen = 0;
};

static bool busOpen[2] = { false, false };
static bool busInited[2] = { false, false };
static uint32_t busBaud[2] = { 500000, 125000 };
static bool busLoop[2] = { false, false };
static PeriodicSlot periodicSlots[kMaxPeriodicSlots];

static const int kSwTxQueueCap = 64;
struct SwTxRing {
  CAN_message_t buf[kSwTxQueueCap];
  uint8_t head = 0;
  uint8_t tail = 0;
  uint8_t count = 0;
};

static SwTxRing swTx[2];
static uint32_t txBusySinceMs[2] = { 0, 0 };
static bool lastNoAck[2] = { false, false };
static bool suppressRxEmit = false;

static char cmdBuf[768];
static size_t cmdLen = 0;
static uint32_t ledOffAtMs = 0;
static bool ledOn = false;

// --- K-Line (Bus 3: Serial2 + L-Line Pin 6) State ---
static uint8_t kSer2RxMem[512];
static uint8_t kSer2TxMem[512];
static bool ser2MemAdded = false;
static bool kOpen = false;
static bool kLoop = false;
static uint32_t kBaud = 10400;
static uint32_t kGapUs = 15000;
static uint32_t kP4Us = 5000;
static uint8_t kParity = 0;   // 0=NONE, 1=ODD, 2=EVEN
static uint8_t kDataBits = 8; // 7 or 8
static bool kOnly = false;
static uint8_t kRxBuf[300];
static uint16_t kRxLen = 0;
static uint32_t kRxStartUs = 0;
static uint32_t kLastRxByteUs = 0;

static void pulseLed(uint32_t durationMs = 15) {
  digitalWriteFast(kLedPin, HIGH);
  ledOn = true;
  ledOffAtMs = millis() + durationMs;
}

static void emitRxLine(uint8_t busNum, const CAN_message_t& m, bool isTxEcho);

static void clearSwTx(int idx) {
  swTx[idx].head = 0;
  swTx[idx].tail = 0;
  swTx[idx].count = 0;
  txBusySinceMs[idx] = 0;
}

static uint32_t flexcanBase(int idx) {
  return (idx == 0) ? FLEXCAN1_BASE : FLEXCAN2_BASE;
}

static uint8_t firstTxMb(uint32_t base) {
  uint32_t rffn = (FLEXCANb_CTRL2(base) >> FLEXCAN_CTRL2_RFFN_BIT_NO) & 0xFUL;
  return (uint8_t)(6U + (rffn + 1U) * 2U); // MB8 when RFFN == 0
}

static bool isFirstTxMbIdle(int idx) {
  uint32_t base = flexcanBase(idx);
  uint8_t mb = firstTxMb(base);
  uint32_t code = (FLEXCANb_MBn_CS(base, mb) >> 24) & 0x0FUL;
  return (code == 0x08UL); // 0x08 == FLEXCAN_MB_CODE_TX_INACTIVE
}

static bool isBusOff(int idx) {
  uint32_t base = flexcanBase(idx);
  return ((FLEXCANb_ESR1(base) & 0x30UL) >= 0x20UL);
}

static void onCanHsRx(const CAN_message_t& rx) {
  if (busOpen[0] && !suppressRxEmit) emitRxLine(1, rx, busLoop[0]);
}

static void onCanMsRx(const CAN_message_t& rx) {
  if (busOpen[1] && !suppressRxEmit) emitRxLine(2, rx, busLoop[1]);
}

static void drainEventsDiscard(int idx) {
  suppressRxEmit = true;
  for (int i = 0; i < 300; i++) {
    uint64_t rem = (idx == 0) ? canHs.events() : canMs.events();
    if ((rem >> 12) == 0) break;
  }
  suppressRxEmit = false;
}

static void initBus(int idx) {
  clearSwTx(idx);
  if (idx == 0) {
    canHs.begin();
    busInited[0] = true;
    canHs.setMaxMB(64);
    canHs.setBaudRate(busBaud[0]);
    canHs.enableFIFO();
    canHs.enableFIFOInterrupt();
    canHs.setFIFOFilter(ACCEPT_ALL);
    canHs.onReceive(onCanHsRx);
    canHs.enableLoopBack(busLoop[0]);
  } else {
    canMs.begin();
    busInited[1] = true;
    canMs.setMaxMB(64);
    canMs.setBaudRate(busBaud[1]);
    canMs.enableFIFO();
    canMs.enableFIFOInterrupt();
    canMs.setFIFOFilter(ACCEPT_ALL);
    canMs.onReceive(onCanMsRx);
    canMs.enableLoopBack(busLoop[1]);
  }
}

static void setLoopbackBus(int idx, bool en) {
  busLoop[idx] = en;
  if (busOpen[idx]) {
    if (idx == 0) canHs.enableLoopBack(en);
    else canMs.enableLoopBack(en);
  }
}

static void writeToFirstMb(int idx, const CAN_message_t& m) {
  CAN_message_t copy = m;
  copy.seq = 0;
  FLEXCAN_MAILBOX mb = (FLEXCAN_MAILBOX)firstTxMb(flexcanBase(idx));
  if (idx == 0) canHs.write(mb, copy);
  else canMs.write(mb, copy);
  txBusySinceMs[idx] = millis();
  if (txBusySinceMs[idx] == 0) txBusySinceMs[idx] = 1;
}

static void pumpTxQueue(int idx) {
  if (!busOpen[idx]) return;
  if (isBusOff(idx)) {
    lastNoAck[idx] = true;
    initBus(idx);
    return;
  }
  if (isFirstTxMbIdle(idx)) {
    lastNoAck[idx] = false;
    if (swTx[idx].count > 0) {
      CAN_message_t nextMsg = swTx[idx].buf[swTx[idx].head];
      swTx[idx].head = (uint8_t)((swTx[idx].head + 1) % kSwTxQueueCap);
      swTx[idx].count--;
      writeToFirstMb(idx, nextMsg);
    } else {
      txBusySinceMs[idx] = 0;
    }
  } else {
    uint32_t now = millis();
    if (txBusySinceMs[idx] == 0) {
      txBusySinceMs[idx] = (now == 0) ? 1 : now;
    } else if ((uint32_t)(now - txBusySinceMs[idx]) > 35) {
      // No CAN ACK on wire for >35 ms (OBD unplugged or ignition off): abort & reset cleanly
      lastNoAck[idx] = true;
      initBus(idx);
    }
  }
}

static bool enqueueTxFrame(int idx, const CAN_message_t& m) {
  pumpTxQueue(idx);
  if (isFirstTxMbIdle(idx) && swTx[idx].count == 0) {
    writeToFirstMb(idx, m);
    return !lastNoAck[idx];
  }
  if (swTx[idx].count >= kSwTxQueueCap) {
    lastNoAck[idx] = true;
    initBus(idx);
    writeToFirstMb(idx, m);
    return false;
  }
  swTx[idx].buf[swTx[idx].tail] = m;
  swTx[idx].tail = (uint8_t)((swTx[idx].tail + 1) % kSwTxQueueCap);
  swTx[idx].count++;
  return !lastNoAck[idx];
}

static int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

static bool parseHexPayload(const char* hexStr, uint8_t dlc, uint8_t* outBuf) {
  memset(outBuf, 0, 8);
  if (dlc == 0 || !hexStr || hexStr[0] == '-' || hexStr[0] == '\0') return true;
  const char* p = hexStr;
  for (uint8_t i = 0; i < dlc; i++) {
    while (*p == ' ' || *p == '\t') p++;
    int hi = hexVal(*p);
    if (hi < 0) return false;
    p++;
    int lo = hexVal(*p);
    if (lo < 0) return false;
    p++;
    outBuf[i] = (uint8_t)((hi << 4) | lo);
  }
  return true;
}

static void emitRxLine(uint8_t busNum, const CAN_message_t& m, bool isTxEcho) {
  uint8_t dlc = (m.len > 8) ? 8 : m.len;
  char line[96];
  int pos = snprintf(line, sizeof(line), "RX %u %d %lX %lu %u ",
                     (unsigned)busNum,
                     m.flags.extended ? 1 : 0,
                     (unsigned long)m.id,
                     (unsigned long)micros(),
                     (unsigned)dlc);
  if (dlc == 0) {
    line[pos++] = '-';
  } else {
    for (uint8_t i = 0; i < dlc; i++) {
      pos += snprintf(line + pos, sizeof(line) - pos, "%02X", m.buf[i]);
    }
  }
  snprintf(line + pos, sizeof(line) - pos, " %d", isTxEcho ? 1 : 0);
  Serial.println(line);
  pulseLed(10);
}

static uint32_t readBatteryMillivolts() {
  // Brief floating-pin guard before settling for C1=10nF across 100k||22k (tau ~180 us)
  pinMode(kVbattPin, INPUT_PULLDOWN);
  delayMicroseconds(15);
  int pdRaw = analogRead(kVbattPin);
  pinMode(kVbattPin, INPUT_DISABLE);
  if (pdRaw < 100) {
    return 0; // Pin unwired / floating
  }

  delayMicroseconds(800);
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += (uint32_t)analogRead(kVbattPin);
    delayMicroseconds(15);
  }
  // Divider ratio for 100k top + 22k bottom: V_in = V_adc * (122 / 22)
  uint64_t mv = ((uint64_t)sum * 3300ULL * 122ULL) / (16ULL * 4095ULL * 22ULL);
  return (uint32_t)mv;
}

static uint16_t kSerialFormat() {
  if (kDataBits == 7) {
    if (kParity == 1) return SERIAL_7O1;
    if (kParity == 2) return SERIAL_7E1;
    return SERIAL_8N1; // Teensy 4.0 LPUART has no SERIAL_7N1
  }
  if (kParity == 1) return SERIAL_8O1;
  if (kParity == 2) return SERIAL_8E1;
  return SERIAL_8N1;
}

static void beginKLineUart() {
  if (!ser2MemAdded) {
    Serial2.addMemoryForRead(kSer2RxMem, sizeof(kSer2RxMem));
    Serial2.addMemoryForWrite(kSer2TxMem, sizeof(kSer2TxMem));
    ser2MemAdded = true;
  }
  digitalWriteFast(kLLineTxPin, LOW); // L-Line idle (+12V)
  Serial2.begin(kBaud, kSerialFormat());
}

static void driveInitBit(bool dominantLow, bool driveLLine) {
  if (dominantLow) {
    digitalWriteFast(kKLineTxPin, LOW);
    digitalWriteFast(kLLineTxPin, driveLLine ? HIGH : LOW); // Inverted 2N7000 open-drain
  } else {
    digitalWriteFast(kKLineTxPin, HIGH);
    digitalWriteFast(kLLineTxPin, LOW);
  }
}

static void waitUsServiceCan(uint32_t waitUs) {
  uint32_t t0 = micros();
  while ((uint32_t)(micros() - t0) < waitUs) {
    for (int idx = 0; idx < 2; idx++) {
      if (!busOpen[idx]) continue;
      pumpTxQueue(idx);
      for (int g = 0; g < 4; g++) {
        uint64_t rem = (idx == 0) ? canHs.events() : canMs.events();
        if ((rem >> 12) == 0) break;
      }
    }
  }
}

static bool parseHexBytesVar(const char* hexStr, uint16_t count, uint8_t* outBuf) {
  if (count == 0 || !hexStr || hexStr[0] == '-' || hexStr[0] == '\0') return (count == 0);
  const char* p = hexStr;
  for (uint16_t i = 0; i < count; i++) {
    while (*p == ' ' || *p == '\t') p++;
    int hi = hexVal(*p);
    if (hi < 0) return false;
    p++;
    int lo = hexVal(*p);
    if (lo < 0) return false;
    p++;
    outBuf[i] = (uint8_t)((hi << 4) | lo);
  }
  return true;
}

static void emitKRxLine(const uint8_t* buf, uint16_t len, bool isEcho, uint32_t tsUs) {
  if (len == 0) return;
  char hdr[48];
  snprintf(hdr, sizeof(hdr), "KRX %lu %u ", (unsigned long)tsUs, (unsigned)len);
  Serial.print(hdr);
  static const char kHexDigits[] = "0123456789ABCDEF";
  char hexChunk[65];
  uint16_t idx = 0;
  while (idx < len) {
    uint16_t n = 0;
    while (idx < len && n < 64) {
      uint8_t b = buf[idx++];
      hexChunk[n++] = kHexDigits[(b >> 4) & 0x0F];
      hexChunk[n++] = kHexDigits[b & 0x0F];
    }
    hexChunk[n] = '\0';
    Serial.print(hexChunk);
  }
  Serial.println(isEcho ? " 1" : " 0");
  pulseLed(10);
}

static uint16_t sendKLineBytes(const uint8_t* data, uint16_t len, bool emitLoopEcho) {
  if (kRxLen > 0) {
    emitKRxLine(kRxBuf, kRxLen, false, kRxStartUs);
    kRxLen = 0;
  }
  uint16_t echoed = 0;
  for (uint16_t i = 0; i < len; i++) {
    Serial2.write(data[i]);
    Serial2.flush();
    delayMicroseconds(200);
    while (Serial2.available() > 0 && echoed < (uint16_t)(i + 1)) {
      Serial2.read();
      echoed++;
    }
    if ((uint16_t)(i + 1) < len && kP4Us > 200) {
      waitUsServiceCan(kP4Us - 200);
    }
  }
  delayMicroseconds(150);
  while (Serial2.available() > 0 && echoed < len) {
    Serial2.read();
    echoed++;
  }
  if (emitLoopEcho) {
    emitKRxLine(data, len, true, micros());
  }
  return echoed;
}

static bool readKByteTimeout(uint32_t timeoutMs, uint8_t& outByte) {
  uint32_t t0 = millis();
  while ((uint32_t)(millis() - t0) < timeoutMs) {
    if (Serial2.available() > 0) {
      int c = Serial2.read();
      if (c >= 0) {
        outByte = (uint8_t)c;
        return true;
      }
    }
    for (int idx = 0; idx < 2; idx++) {
      if (!busOpen[idx]) continue;
      pumpTxQueue(idx);
      for (int g = 0; g < 4; g++) {
        uint64_t rem = (idx == 0) ? canHs.events() : canMs.events();
        if ((rem >> 12) == 0) break;
      }
    }
  }
  return false;
}

static char* nextToken(char*& cursor) {
  while (*cursor == ' ' || *cursor == '\t') cursor++;
  if (*cursor == '\0') return nullptr;
  char* tok = cursor;
  while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t') cursor++;
  if (*cursor != '\0') {
    *cursor = '\0';
    cursor++;
  }
  return tok;
}

static void handleCommand(char* line) {
  while (*line == ' ' || *line == '\t') line++;
  if (*line == '\0') return;

  char* cursor = line;
  char* cmd = nextToken(cursor);
  if (!cmd) return;

  if (strcmp(cmd, "PING") == 0) {
    pulseLed(20);
    Serial.println("PONG TEENSY4_VOLVO_J2534 v1.3");
    return;
  }

  if (strcmp(cmd, "VER") == 0) {
    Serial.println("OK VER FW=1.30.00 HW=Teensy4.0-iMXRT1062-DualCAN-KLine");
    return;
  }

  if (strcmp(cmd, "VBATT") == 0) {
    uint32_t mv = readBatteryMillivolts();
    Serial.print("OK VBATT ");
    Serial.println(mv);
    return;
  }

  if (strcmp(cmd, "OPEN") == 0) {
    char* tBus = nextToken(cursor);
    char* tBaud = nextToken(cursor);
    char* tLoop = nextToken(cursor);
    if (!tBus || !tBaud) {
      Serial.println("ERR OPEN MISSING_ARGS");
      return;
    }
    int bus = atoi(tBus);
    uint32_t baud = (uint32_t)strtoul(tBaud, nullptr, 10);
    bool loop = tLoop ? (atoi(tLoop) != 0) : false;
    if (bus == 3) {
      if (baud < 1200 || baud > 250000) {
        Serial.println("ERR OPEN INVALID_PARAM");
        return;
      }
      kBaud = baud;
      kLoop = loop;
      kOpen = true;
      kRxLen = 0;
      beginKLineUart();
      while (Serial2.available() > 0) Serial2.read();
      pulseLed(25);
      Serial.print("OK OPEN 3 ");
      Serial.println(baud);
      return;
    }
    if ((bus != 1 && bus != 2) || baud < 10000 || baud > 1000000) {
      Serial.println("ERR OPEN INVALID_PARAM");
      return;
    }
    int idx = bus - 1;
    busBaud[idx] = baud;
    busLoop[idx] = loop;
    busOpen[idx] = true;
    lastNoAck[idx] = false;
    initBus(idx);
    drainEventsDiscard(idx);
    pulseLed(25);
    Serial.print("OK OPEN ");
    Serial.print(bus);
    Serial.print(" ");
    Serial.println(baud);
    return;
  }

  if (strcmp(cmd, "CLOSE") == 0) {
    char* tBus = nextToken(cursor);
    int bus = tBus ? atoi(tBus) : 0;
    if (bus == 0 || bus == 1 || bus == 2 || bus == 3) {
      for (int i = 0; i < kMaxPeriodicSlots; i++) {
        if (bus == 0 || periodicSlots[i].bus == bus) periodicSlots[i].active = false;
      }
      if (bus == 0 || bus == 1) {
        if (busInited[0]) {
          canHs.enableLoopBack(false);
          drainEventsDiscard(0);
        }
        busOpen[0] = false;
        clearSwTx(0);
      }
      if (bus == 0 || bus == 2) {
        if (busInited[1]) {
          canMs.enableLoopBack(false);
          drainEventsDiscard(1);
        }
        busOpen[1] = false;
        clearSwTx(1);
      }
      if (bus == 0 || bus == 3) {
        if (kOpen) Serial2.end();
        pinMode(kKLineTxPin, INPUT_PULLUP);
        digitalWriteFast(kLLineTxPin, LOW);
        kOpen = false;
        kRxLen = 0;
      }
      Serial.print("OK CLOSE ");
      Serial.println(bus);
    } else {
      Serial.println("ERR CLOSE INVALID_BUS");
    }
    return;
  }

  if (strcmp(cmd, "LOOP") == 0) {
    char* tBus = nextToken(cursor);
    char* tVal = nextToken(cursor);
    if (!tBus || !tVal) {
      Serial.println("ERR LOOP MISSING_ARGS");
      return;
    }
    int bus = atoi(tBus);
    int val = atoi(tVal) ? 1 : 0;
    if (bus == 3) {
      kLoop = (val != 0);
      Serial.print("OK LOOP 3 ");
      Serial.println(val);
      return;
    }
    if (bus != 1 && bus != 2) {
      Serial.println("ERR LOOP INVALID_BUS");
      return;
    }
    setLoopbackBus(bus - 1, val != 0);
    Serial.print("OK LOOP ");
    Serial.print(bus);
    Serial.print(" ");
    Serial.println(val);
    return;
  }

  if (strcmp(cmd, "CLEAR") == 0) {
    char* tBus = nextToken(cursor);
    int bus = tBus ? atoi(tBus) : 1;
    if (bus == 3) {
      if (kOpen) {
        while (Serial2.available() > 0) Serial2.read();
      }
      kRxLen = 0;
      Serial.println("OK CLEAR 3");
      return;
    }
    if (bus != 1 && bus != 2) {
      Serial.println("ERR CLEAR INVALID_BUS");
      return;
    }
    int idx = bus - 1;
    if (busOpen[idx]) {
      drainEventsDiscard(idx);
      lastNoAck[idx] = false;
      initBus(idx);
      drainEventsDiscard(idx);
    }
    Serial.print("OK CLEAR ");
    Serial.println(bus);
    return;
  }

  if (strcmp(cmd, "TX") == 0) {
    char* tBus = nextToken(cursor);
    char* tExt = nextToken(cursor);
    char* tId = nextToken(cursor);
    char* tDlc = nextToken(cursor);
    while (*cursor == ' ' || *cursor == '\t') cursor++;
    if (!tBus || !tExt || !tId || !tDlc) {
      Serial.println("ERR TX MISSING_ARGS");
      return;
    }
    int bus = atoi(tBus);
    bool ext = (atoi(tExt) != 0);
    uint32_t canId = (uint32_t)strtoul(tId, nullptr, 16);
    int dlcInt = atoi(tDlc);
    if ((bus != 1 && bus != 2) || dlcInt < 0 || dlcInt > 8) {
      Serial.println("ERR TX INVALID_PARAM");
      return;
    }
    int idx = bus - 1;
    if (!busOpen[idx]) {
      Serial.println("ERR TX BUS_CLOSED");
      return;
    }

    CAN_message_t msg;
    msg.id = ext ? (canId & 0x1FFFFFFFUL) : (canId & 0x7FFUL);
    msg.flags.extended = ext;
    msg.flags.remote = 0;
    msg.len = (uint8_t)dlcInt;
    if (!parseHexPayload(cursor, msg.len, msg.buf)) {
      Serial.println("ERR TX BAD_HEX");
      return;
    }

    bool ok = enqueueTxFrame(idx, msg);
    pulseLed(10);
    Serial.println(ok ? "OK TX" : "OK TX NOACK");
    return;
  }

  if (strcmp(cmd, "PTX_ADD") == 0) {
    char* tSlot = nextToken(cursor);
    char* tBus = nextToken(cursor);
    char* tExt = nextToken(cursor);
    char* tId = nextToken(cursor);
    char* tInt = nextToken(cursor);
    char* tDlc = nextToken(cursor);
    while (*cursor == ' ' || *cursor == '\t') cursor++;
    if (!tSlot || !tBus || !tExt || !tId || !tInt || !tDlc) {
      Serial.println("ERR PTX_ADD MISSING_ARGS");
      return;
    }
    int slot = atoi(tSlot);
    int bus = atoi(tBus);
    bool ext = (atoi(tExt) != 0);
    uint32_t canId = (uint32_t)strtoul(tId, nullptr, 16);
    uint32_t intervalMs = (uint32_t)strtoul(tInt, nullptr, 10);
    int dlcInt = atoi(tDlc);
    if (slot < 0 || slot >= kMaxPeriodicSlots || (bus != 1 && bus != 2) || dlcInt < 0 || dlcInt > 8 || intervalMs < 5) {
      Serial.println("ERR PTX_ADD INVALID_PARAM");
      return;
    }

    PeriodicSlot& ps = periodicSlots[slot];
    ps.active = true;
    ps.bus = (uint8_t)bus;
    ps.intervalMs = intervalMs;
    ps.lastSentMs = millis(); // fire after intervalMs (or immediately next cycle)
    ps.msg.id = ext ? (canId & 0x1FFFFFFFUL) : (canId & 0x7FFUL);
    ps.msg.flags.extended = ext;
    ps.msg.flags.remote = 0;
    ps.msg.len = (uint8_t)dlcInt;
    if (!parseHexPayload(cursor, ps.msg.len, ps.msg.buf)) {
      ps.active = false;
      Serial.println("ERR PTX_ADD BAD_HEX");
      return;
    }
    Serial.print("OK PTX_ADD ");
    Serial.println(slot);
    return;
  }

  if (strcmp(cmd, "PTX_DEL") == 0) {
    char* tSlot = nextToken(cursor);
    if (!tSlot) {
      Serial.println("ERR PTX_DEL MISSING_SLOT");
      return;
    }
    int slot = atoi(tSlot);
    if (slot < 0 || slot >= kMaxPeriodicSlots) {
      Serial.println("ERR PTX_DEL INVALID_SLOT");
      return;
    }
    periodicSlots[slot].active = false;
    Serial.print("OK PTX_DEL ");
    Serial.println(slot);
    return;
  }

  if (strcmp(cmd, "KCFG") == 0) {
    char* tGap = nextToken(cursor);
    char* tP4 = nextToken(cursor);
    char* tPar = nextToken(cursor);
    char* tBits = nextToken(cursor);
    char* tKOnly = nextToken(cursor);
    if (!tGap || !tP4 || !tPar || !tBits || !tKOnly) {
      Serial.println("ERR KCFG MISSING_ARGS");
      return;
    }
    uint32_t gapUs = (uint32_t)strtoul(tGap, nullptr, 10);
    uint32_t p4Us = (uint32_t)strtoul(tP4, nullptr, 10);
    int par = atoi(tPar);
    int bits = atoi(tBits);
    int ko = atoi(tKOnly);
    if (gapUs < 4000) gapUs = 4000;
    if (gapUs > 100000) gapUs = 100000;
    if (p4Us > 50000) p4Us = 50000;
    if (par < 0 || par > 2) par = 0;
    if (bits != 7 && bits != 8) bits = 8;

    bool fmtChanged = ((uint8_t)par != kParity) || ((uint8_t)bits != kDataBits);
    kGapUs = gapUs;
    kP4Us = p4Us;
    kParity = (uint8_t)par;
    kDataBits = (uint8_t)bits;
    kOnly = (ko != 0);
    if (kOpen && fmtChanged) {
      beginKLineUart();
    }
    Serial.println("OK KCFG");
    return;
  }

  if (strcmp(cmd, "KTX") == 0) {
    char* tLen = nextToken(cursor);
    while (*cursor == ' ' || *cursor == '\t') cursor++;
    if (!tLen) {
      Serial.println("ERR KTX MISSING_ARGS");
      return;
    }
    if (!kOpen) {
      Serial.println("ERR KTX BUS_CLOSED");
      return;
    }
    int lenInt = atoi(tLen);
    if (lenInt < 1 || lenInt > 265) {
      Serial.println("ERR KTX INVALID_LEN");
      return;
    }
    uint8_t buf[265];
    if (!parseHexBytesVar(cursor, (uint16_t)lenInt, buf)) {
      Serial.println("ERR KTX BAD_HEX");
      return;
    }
    uint16_t ec = sendKLineBytes(buf, (uint16_t)lenInt, kLoop);
    Serial.print("OK KTX ");
    Serial.println(ec);
    return;
  }

  if (strcmp(cmd, "KFAST") == 0) {
    char* tKOnly = nextToken(cursor);
    char* tTinil = nextToken(cursor);
    char* tTwup = nextToken(cursor);
    char* tLen = nextToken(cursor);
    while (*cursor == ' ' || *cursor == '\t') cursor++;
    if (!tKOnly || !tTinil || !tTwup || !tLen) {
      Serial.println("ERR KFAST MISSING_ARGS");
      return;
    }
    if (!kOpen) {
      Serial.println("ERR KFAST BUS_CLOSED");
      return;
    }
    bool localKOnly = (atoi(tKOnly) != 0);
    uint32_t tinilMs = (uint32_t)strtoul(tTinil, nullptr, 10);
    uint32_t twupMs = (uint32_t)strtoul(tTwup, nullptr, 10);
    int lenInt = atoi(tLen);
    if (tinilMs < 5) tinilMs = 5;
    if (tinilMs > 200) tinilMs = 200;
    if (twupMs < tinilMs + 5) twupMs = tinilMs + 5;
    if (twupMs > 400) twupMs = 400;
    if (lenInt < 1 || lenInt > 265) {
      Serial.println("ERR KFAST INVALID_LEN");
      return;
    }
    uint8_t buf[265];
    if (!parseHexBytesVar(cursor, (uint16_t)lenInt, buf)) {
      Serial.println("ERR KFAST BAD_HEX");
      return;
    }

    Serial2.end();
    pinMode(kKLineTxPin, OUTPUT);
    driveInitBit(false, false);
    driveInitBit(true, !localKOnly);
    waitUsServiceCan(tinilMs * 1000UL);
    driveInitBit(false, !localKOnly);
    waitUsServiceCan((twupMs - tinilMs) * 1000UL);

    beginKLineUart();
    while (Serial2.available() > 0) Serial2.read();
    kRxLen = 0;
    sendKLineBytes(buf, (uint16_t)lenInt, kLoop);
    Serial.println("OK KFAST");
    return;
  }

  if (strcmp(cmd, "K5BAUD") == 0) {
    char* tAddr = nextToken(cursor);
    char* tKOnly = nextToken(cursor);
    char* tMod = nextToken(cursor);
    char* tW1 = nextToken(cursor);
    char* tW2 = nextToken(cursor);
    char* tW3 = nextToken(cursor);
    char* tW4 = nextToken(cursor);
    if (!tAddr || !tKOnly || !tMod || !tW1 || !tW2 || !tW3 || !tW4) {
      Serial.println("ERR K5BAUD MISSING_ARGS");
      return;
    }
    if (!kOpen) {
      Serial.println("ERR K5BAUD BUS_CLOSED");
      return;
    }
    uint8_t rawAddr = (uint8_t)(strtoul(tAddr, nullptr, 16) & 0xFF);
    bool localKOnly = (atoi(tKOnly) != 0);
    int mod = atoi(tMod);
    uint32_t w1Ms = (uint32_t)strtoul(tW1, nullptr, 10);
    uint32_t w2Ms = (uint32_t)strtoul(tW2, nullptr, 10);
    uint32_t w3Ms = (uint32_t)strtoul(tW3, nullptr, 10);
    uint32_t w4Ms = (uint32_t)strtoul(tW4, nullptr, 10);

    // 7-odd-1 parity when address <= 0x7F (e.g. 0x33 -> 0xB3, 0x01 -> 0x01)
    uint8_t wireAddr = rawAddr;
    if (rawAddr <= 0x7F) {
      uint8_t ones = 0;
      for (int b = 0; b < 7; b++) {
        if ((rawAddr >> b) & 1) ones++;
      }
      if ((ones % 2) == 0) wireAddr = (uint8_t)(rawAddr | 0x80);
    }

    Serial2.end();
    pinMode(kKLineTxPin, OUTPUT);
    driveInitBit(false, false);
    // Start bit (dominant LOW)
    driveInitBit(true, !localKOnly);
    waitUsServiceCan(200000UL);
    // 8 data bits LSB-first
    for (int b = 0; b < 8; b++) {
      bool bitHigh = ((wireAddr >> b) & 1) != 0;
      driveInitBit(!bitHigh, !localKOnly);
      waitUsServiceCan(200000UL);
    }
    // Stop bit (recessive HIGH)
    driveInitBit(false, !localKOnly);
    waitUsServiceCan(200000UL);

    beginKLineUart();
    while (Serial2.available() > 0) Serial2.read();
    kRxLen = 0;

    uint8_t syncByte = 0, kw1 = 0, kw2 = 0;
    uint32_t tSync = (w1Ms > 350UL ? w1Ms : 350UL) + 150UL;
    if (!readKByteTimeout(tSync, syncByte) || (syncByte & 0x7F) != 0x55) {
      Serial.println("ERR K5BAUD TIMEOUT_SYNC");
      return;
    }
    uint32_t tKw1 = (w2Ms > 50UL ? w2Ms : 50UL) + 100UL;
    uint32_t tKw2 = (w3Ms > 50UL ? w3Ms : 50UL) + 100UL;
    if (!readKByteTimeout(tKw1, kw1) || !readKByteTimeout(tKw2, kw2)) {
      Serial.println("ERR K5BAUD TIMEOUT_KW");
      return;
    }

    if (mod == 0 || mod == 2) {
      uint32_t d4 = w4Ms;
      if (d4 < 25UL) d4 = 25UL;
      if (d4 > 50UL) d4 = 50UL;
      waitUsServiceCan(d4 * 1000UL);
      uint8_t invKw2 = (uint8_t)((~kw2) & 0xFF);
      sendKLineBytes(&invKw2, 1, false);
      if (mod == 0) {
        uint8_t ack = 0;
        uint32_t tAck = (w4Ms > 60UL ? w4Ms : 60UL) + 150UL;
        if (readKByteTimeout(tAck, ack)) {
          if (ack != (uint8_t)((~wireAddr) & 0xFF) && ack != (uint8_t)((~rawAddr) & 0xFF)) {
            kRxBuf[0] = ack;
            kRxLen = 1;
            kRxStartUs = micros();
            kLastRxByteUs = kRxStartUs;
          }
        }
      }
    }

    char out[32];
    snprintf(out, sizeof(out), "OK K5BAUD %02X %02X", (unsigned)kw1, (unsigned)kw2);
    Serial.println(out);
    return;
  }

  if (strcmp(cmd, "KPTX_ADD") == 0) {
    char* tSlot = nextToken(cursor);
    char* tInt = nextToken(cursor);
    char* tLen = nextToken(cursor);
    while (*cursor == ' ' || *cursor == '\t') cursor++;
    if (!tSlot || !tInt || !tLen) {
      Serial.println("ERR KPTX_ADD MISSING_ARGS");
      return;
    }
    int slot = atoi(tSlot);
    uint32_t intervalMs = (uint32_t)strtoul(tInt, nullptr, 10);
    int lenInt = atoi(tLen);
    if (slot < 0 || slot >= kMaxPeriodicSlots || intervalMs < 5 || lenInt < 1 || lenInt > 16) {
      Serial.println("ERR KPTX_ADD INVALID_PARAM");
      return;
    }
    PeriodicSlot& ps = periodicSlots[slot];
    if (!parseHexBytesVar(cursor, (uint16_t)lenInt, ps.kBuf)) {
      ps.active = false;
      Serial.println("ERR KPTX_ADD BAD_HEX");
      return;
    }
    ps.active = true;
    ps.bus = 3;
    ps.intervalMs = intervalMs;
    ps.lastSentMs = millis();
    ps.kLen = (uint8_t)lenInt;
    Serial.print("OK KPTX_ADD ");
    Serial.println(slot);
    return;
  }

  Serial.println("ERR UNKNOWN_CMD");
}

void setup() {
  pinMode(kLedPin, OUTPUT);
  digitalWriteFast(kLedPin, HIGH);
  pinMode(2, INPUT_DISABLE); // Isolated: bridged to Pin 23 (CRX1) on vtl/volvo-cem-cracker PCB
  pinMode(3, INPUT_DISABLE); // Isolated: CALC_BYTES_PIN on vtl/volvo-cem-cracker
  pinMode(kLLineTxPin, OUTPUT);
  digitalWriteFast(kLLineTxPin, LOW); // L-Line idle (+12V) via 2N7000
  pinMode(kKLineTxPin, INPUT_PULLUP);
  analogReadResolution(12);

  // Set FlexCAN_T4 isEventsUsed = 1 so FIFO ISRs enqueue RX frames for loop() events()
  canHs.events();
  canMs.events();

  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && (millis() - t0) < 1200) {}
  delay(20);
  digitalWriteFast(kLedPin, LOW);
}

void loop() {
  // 1. Non-blocking serial command processing
  while (Serial.available() > 0) {
    int c = Serial.read();
    if (c < 0) break;
    if (c == '\n') {
      cmdBuf[cmdLen] = '\0';
      handleCommand(cmdBuf);
      cmdLen = 0;
    } else if (c != '\r') {
      if (cmdLen + 1 < sizeof(cmdBuf)) {
        cmdBuf[cmdLen++] = (char)c;
      } else {
        cmdLen = 0;
      }
    }
  }

  // 2. Service ordered single-MB TX queue and drain 64-MB HW RX FIFO (via ISR ring buffer)
  for (int idx = 0; idx < 2; idx++) {
    if (!busOpen[idx]) continue;
    pumpTxQueue(idx);
    for (int guard = 0; guard < 16; guard++) {
      uint64_t rem = (idx == 0) ? canHs.events() : canMs.events();
      if ((rem >> 12) == 0) break;
    }
  }

  // 2b. Service K-Line RX bytes and frame inter-byte gap flush
  if (kOpen) {
    while (Serial2.available() > 0) {
      int b = Serial2.read();
      if (b < 0) break;
      uint32_t nowUs = micros();
      if (kRxLen == 0) kRxStartUs = nowUs;
      if (kRxLen < sizeof(kRxBuf)) {
        kRxBuf[kRxLen++] = (uint8_t)b;
      }
      kLastRxByteUs = nowUs;
      if (kRxLen >= 260) {
        emitKRxLine(kRxBuf, kRxLen, false, kRxStartUs);
        kRxLen = 0;
      }
    }
    if (kRxLen > 0 && (uint32_t)(micros() - kLastRxByteUs) >= kGapUs) {
      emitKRxLine(kRxBuf, kRxLen, false, kRxStartUs);
      kRxLen = 0;
    }
  }

  // 3. Fire due periodic CAN and K-Line messages
  uint32_t nowMs = millis();
  for (int i = 0; i < kMaxPeriodicSlots; i++) {
    PeriodicSlot& ps = periodicSlots[i];
    if (!ps.active) continue;
    if (ps.bus == 3) {
      if (!kOpen || kRxLen > 0) continue;
      if ((uint32_t)(nowMs - ps.lastSentMs) >= ps.intervalMs) {
        ps.lastSentMs = nowMs;
        sendKLineBytes(ps.kBuf, ps.kLen, kLoop);
      }
      continue;
    }
    int idx = ps.bus - 1;
    if (!busOpen[idx]) continue;
    if ((uint32_t)(nowMs - ps.lastSentMs) >= ps.intervalMs) {
      ps.lastSentMs = nowMs;
      enqueueTxFrame(idx, ps.msg);
    }
  }

  // 4. Non-blocking LED turn-off
  if (ledOn && (int32_t)(millis() - ledOffAtMs) >= 0) {
    digitalWriteFast(kLedPin, LOW);
    ledOn = false;
  }
}
