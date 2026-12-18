// ============================================================================
// Volvo OBD Professional - Teensy 4.0 Dual-CAN J2534 Bridge Firmware
// Board: PJRC Teensy 4.0 (NXP i.MXRT1062, FlexCAN1 + FlexCAN2)
//
// Hardware Pinout (3.3V Logic ONLY - Do NOT connect 5V transceivers!):
//   CAN1 (HS-CAN, 500 kbps): Pin 22 (CTX1), Pin 23 (CRX1) -> OBD Pins 6 / 14
//   CAN2 (MS-CAN, 125 kbps): Pin 1  (CTX2), Pin 0  (CRX2) -> OBD Pins 3 / 11
//   Pins 2 & 3 (optional external timing jumpers): forced INPUT_DISABLE
//   ADC  (Optional VBATT):   Pin 14 (A0) via 100k / 22k divider from OBD Pin 16
//   LED  (Activity):         Pin 13 (LED_BUILTIN)
// ============================================================================

#include <FlexCAN_T4.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

FlexCAN_T4<CAN1, RX_SIZE_256, TX_SIZE_64> canHs;
FlexCAN_T4<CAN2, RX_SIZE_256, TX_SIZE_64> canMs;

static const uint8_t kVbattPin = 14; // A0
static const uint8_t kLedPin = LED_BUILTIN;
static const int kMaxPeriodicSlots = 16;

struct PeriodicSlot {
  bool active = false;
  uint8_t bus = 1; // 1 = HS-CAN, 2 = MS-CAN
  uint32_t intervalMs = 4000;
  uint32_t lastSentMs = 0;
  CAN_message_t msg;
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

static char cmdBuf[220];
static size_t cmdLen = 0;
static uint32_t ledOffAtMs = 0;
static bool ledOn = false;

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
  // Floating-pin guard: brief pulldown check before high-Z measurement
  pinMode(kVbattPin, INPUT_PULLDOWN);
  delayMicroseconds(25);
  int pdRaw = analogRead(kVbattPin);
  if (pdRaw < 150) {
    return 0; // Pin unwired / floating
  }

  pinMode(kVbattPin, INPUT_DISABLE);
  delayMicroseconds(60);
  uint32_t sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += (uint32_t)analogRead(kVbattPin);
    delayMicroseconds(10);
  }
  // Divider ratio for 100k top + 22k bottom: V_in = V_adc * (122 / 22)
  uint64_t mv = ((uint64_t)sum * 3300ULL * 122ULL) / (8ULL * 4095ULL * 22ULL);
  return (uint32_t)mv;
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
    Serial.println("PONG TEENSY4_VOLVO_J2534 v1.2");
    return;
  }

  if (strcmp(cmd, "VER") == 0) {
    Serial.println("OK VER FW=1.20.00 HW=Teensy4.0-iMXRT1062-DualFlexCAN-64MBFIFO");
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
    if (bus == 0 || bus == 1 || bus == 2) {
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

  Serial.println("ERR UNKNOWN_CMD");
}

void setup() {
  pinMode(kLedPin, OUTPUT);
  digitalWriteFast(kLedPin, HIGH);
  pinMode(2, INPUT_DISABLE); // Isolated: bridged to Pin 23 (CRX1) on vtl/volvo-cem-cracker PCB
  pinMode(3, INPUT_DISABLE); // Isolated: CALC_BYTES_PIN on vtl/volvo-cem-cracker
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

  // 3. Fire due periodic CAN messages (e.g. D2 KeepDiagSession 0x000FFFFE every 4000ms)
  uint32_t nowMs = millis();
  for (int i = 0; i < kMaxPeriodicSlots; i++) {
    PeriodicSlot& ps = periodicSlots[i];
    if (!ps.active) continue;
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
