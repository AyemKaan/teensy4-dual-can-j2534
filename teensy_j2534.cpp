// ============================================================================
// Teensy 4.0 Dual-CAN + K-Line SAE J2534-1/2 PassThru Suite
// Author  : Kaan Yıldırım (Ayem Kaan Yildirim)
// Website : https://kaanyildirim.com/
// Repo    : https://github.com/AyemKaan/teensy4-dual-can-j2534
// Copyright (C) 2026 Kaan Yıldırım (Ayem Kaan Yildirim) — Licensed under GNU GPL-3.0
// SPDX-License-Identifier: GPL-3.0-or-later
// GPL-3.0 Sec. 7(b): Mandatory attribution — retain Kaan Yıldırım, https://kaanyildirim.com/ & https://github.com/AyemKaan/teensy4-dual-can-j2534 in all copies, UIs & forks.
// ============================================================================
// ============================================================================
// Native 32-bit & 64-bit Windows SAE J2534-1 (04.04) & J2534-2 PassThru Driver
// Target Hardware: Teensy 4.0 Dual-FlexCAN (HS-CAN 500k + MS-CAN 125k Pin 3/11)
// Compiles cleanly with MSVC x86/x64 (/LD + teensy_j2534.def) - User-mode DLL
// ============================================================================

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

// --- SAE J2534-1 (04.04) & J2534-2 Constants ---
#define STATUS_NOERROR                  0x00
#define ERR_NOT_SUPPORTED               0x01
#define ERR_INVALID_CHANNEL_ID          0x02
#define ERR_INVALID_PROTOCOL_ID         0x03
#define ERR_NULL_PARAMETER              0x04
#define ERR_INVALID_IOCTL_VALUE         0x05
#define ERR_INVALID_FLAGS               0x06
#define ERR_FAILED                      0x07
#define ERR_DEVICE_NOT_CONNECTED        0x08
#define ERR_TIMEOUT                     0x09
#define ERR_INVALID_MSG                 0x0A
#define ERR_INVALID_TIME_INTERVAL       0x0B
#define ERR_EXCEEDED_LIMIT              0x0C
#define ERR_INVALID_MSG_ID              0x0D
#define ERR_DEVICE_IN_USE               0x0E
#define ERR_INVALID_IOCTL_ID            0x0F
#define ERR_BUFFER_EMPTY                0x10
#define ERR_BUFFER_FULL                 0x11
#define ERR_BUFFER_OVERFLOW             0x12
#define ERR_PIN_INVALID                 0x13
#define ERR_CHANNEL_IN_USE              0x14
#define ERR_MSG_PROTOCOL_ID             0x15
#define ERR_INVALID_FILTER_ID           0x16
#define ERR_NO_FLOW_CONTROL             0x17
#define ERR_NOT_UNIQUE                  0x18
#define ERR_INVALID_BAUDRATE            0x19
#define ERR_INVALID_DEVICE_ID           0x1A

// Protocol IDs
#define J2534_ISO9141                   0x00000003UL
#define J2534_ISO14230                  0x00000004UL
#define J2534_CAN                       0x00000005UL
#define J2534_ISO15765                  0x00000006UL
#define J2534_ISO9141_PS                0x00008002UL
#define J2534_ISO14230_PS               0x00008003UL
#define J2534_CAN_PS                    0x00008004UL
#define J2534_ISO15765_PS               0x00008005UL

// Flags / RxStatus
#define TX_MSG_TYPE                     0x00000001UL
#define START_OF_MESSAGE                0x00000002UL
#define TX_INDICATION                   0x00000008UL
#define ISO15765_FRAME_PAD              0x00000040UL
#define ISO15765_EXT_ADDR               0x00000080UL
#define CAN_29BIT_ID                    0x00000100UL
#define ISO9141_NO_CHECKSUM             0x00000200UL
#define CAN_ID_BOTH                     0x00000800UL
#define ISO9141_K_LINE_ONLY             0x00001000UL
#define PHYSICAL_CHANNEL_CAN_MS_PIN     0x20000000UL

// Filters
#define PASS_FILTER                     0x00000001UL
#define BLOCK_FILTER                    0x00000002UL
#define FLOW_CONTROL_FILTER             0x00000003UL

// IOCTLs
#define GET_CONFIG                      0x00000001UL
#define SET_CONFIG                      0x00000002UL
#define READ_VBATT                      0x00000003UL
#define FIVE_BAUD_INIT                  0x00000004UL
#define FAST_INIT                       0x00000005UL
#define CLEAR_TX_BUFFER                 0x00000007UL
#define CLEAR_RX_BUFFER                 0x00000008UL
#define CLEAR_PERIODIC_MSGS             0x00000009UL
#define CLEAR_MSG_FILTERS               0x0000000AUL
#define CLEAR_FUNCT_MSG_LOOKUP_TABLE    0x0000000BUL
#define ADD_TO_FUNCT_MSG_LOOKUP_TABLE   0x0000000CUL
#define DELETE_FROM_FUNCT_MSG_LOOKUP_TABLE 0x0000000DUL
#define READ_PROG_VOLTAGE               0x0000000EUL

// Config Parameter IDs
#define CFG_DATA_RATE                   0x00000001UL
#define CFG_LOOPBACK                    0x00000003UL
#define CFG_P1_MIN                      0x00000006UL
#define CFG_P1_MAX                      0x00000007UL
#define CFG_P2_MIN                      0x00000008UL
#define CFG_P2_MAX                      0x00000009UL
#define CFG_P3_MIN                      0x0000000AUL
#define CFG_P3_MAX                      0x0000000BUL
#define CFG_P4_MIN                      0x0000000CUL
#define CFG_P4_MAX                      0x0000000DUL
#define CFG_W1                          0x0000000EUL
#define CFG_W2                          0x0000000FUL
#define CFG_W3                          0x00000010UL
#define CFG_W4                          0x00000011UL
#define CFG_W5                          0x00000012UL
#define CFG_TIDLE                       0x00000013UL
#define CFG_TINIL                       0x00000014UL
#define CFG_TWUP                        0x00000015UL
#define CFG_PARITY                      0x00000016UL
#define CFG_BIT_SAMPLE_POINT            0x00000017UL
#define CFG_SYNC_JUMP_WIDTH             0x00000018UL
#define CFG_W0                          0x00000019UL
#define CFG_T1_MAX                      0x0000001AUL
#define CFG_T2_MAX                      0x0000001BUL
#define CFG_T4_MAX                      0x0000001CUL
#define CFG_T5_MAX                      0x0000001DUL
#define CFG_ISO15765_BS                 0x0000001EUL
#define CFG_ISO15765_STMIN              0x0000001FUL
#define CFG_DATA_BITS                   0x00000020UL
#define CFG_FIVE_BAUD_MOD               0x00000021UL
#define CFG_BS_TX                       0x00000022UL
#define CFG_STMIN_TX                    0x00000023UL
#define CFG_ISO15765_WFT_MAX            0x00000025UL
#define CFG_CAN_MIXED_FORMAT            0x00008000UL
#define CFG_J1962_PINS                  0x00008001UL
#define CFG_HS_CAN_TERMINATION          0x00008003UL

#define PINS_HS_CAN_6_14                0x0000060EUL
#define PINS_HS_CAN_6_14_32             0x0006000EUL
#define PINS_MS_CAN_3_11                0x0000030BUL
#define PINS_MS_CAN_3_11_32             0x0003000BUL
#define PINS_KLINE_7                    0x00000007UL
#define VOLTAGE_OFF_VALUE               0xFFFFFFFFUL

// Natural Win32 C ABI alignment (required for x86 + x64 J2534 compatibility)
typedef struct {
    unsigned long ProtocolID;
    unsigned long RxStatus;
    unsigned long TxFlags;
    unsigned long Timestamp;
    unsigned long DataSize;
    unsigned long ExtraDataIndex;
    unsigned char Data[4128];
} PASSTHRU_MSG;

typedef struct {
    unsigned long Parameter;
    unsigned long Value;
} SCONFIG;

typedef struct {
    unsigned long NumOfParams;
    SCONFIG* ConfigPtr;
} SCONFIG_LIST;

typedef struct {
    unsigned long NumOfBytes;
    unsigned char* BytePtr;
} SBYTE_ARRAY;

static_assert(sizeof(PASSTHRU_MSG) == 4152, "PASSTHRU_MSG ABI size mismatch");
static_assert(sizeof(SCONFIG) == 8, "SCONFIG ABI size mismatch");
static_assert(sizeof(SCONFIG_LIST) == sizeof(void*) * 2, "SCONFIG_LIST ABI size mismatch");
static_assert(sizeof(SBYTE_ARRAY) == sizeof(void*) * 2, "SBYTE_ARRAY ABI size mismatch");

struct MsgFilter {
    unsigned long id = 0;
    unsigned long type = 0;
    uint32_t maskId = 0;
    uint32_t patternId = 0;
    uint32_t flowCtrlId = 0;
    unsigned long txFlags = 0;
    bool hasExtAddr = false;
    uint8_t maskExtAddr = 0;
    uint8_t patternExtAddr = 0;
    uint8_t flowCtrlExtAddr = 0;
    uint8_t rawLen = 0;
    uint8_t rawMask[12] = {0};
    uint8_t rawPattern[12] = {0};
};

struct FlowControlEvent {
    uint32_t rxId = 0;
    bool hasExtAddr = false;
    uint8_t extAddr = 0;
    uint8_t fs = 0;
    uint8_t bs = 0;
    uint8_t stmin = 0;
};

struct IsoTpRxAssembly {
    bool active = false;
    uint32_t rxId = 0;
    bool ext = false;
    bool hasExtAddr = false;
    uint8_t extAddr = 0;
    uint16_t expectedTotal = 0;
    uint8_t expectedSeq = 1;
    uint32_t timestamp = 0;
    uint16_t rxBlockCount = 0;
    uint32_t fcTxId = 0;
    bool fcExt = false;
    bool fcHasExtAddr = false;
    uint8_t fcExtAddr = 0;
    std::vector<uint8_t> payload;
};

struct J2534Channel {
    bool active = false;
    unsigned long channelId = 0;
    unsigned long protocolId = 0; // CAN, CAN_PS, ISO15765, ISO15765_PS
    unsigned long connectFlags = 0;
    uint8_t bus = 1;              // 1 = HS-CAN, 2 = MS-CAN
    unsigned long baudRate = 500000;
    unsigned long loopback = 0;
    unsigned long bitSamplePoint = 80;
    unsigned long syncJumpWidth = 15;
    unsigned long j1962Pins = PINS_HS_CAN_6_14;
    unsigned long isoBs = 0;
    unsigned long isoStMin = 0;
    unsigned long isoBsTx = 0xFFFF;
    unsigned long isoStMinTx = 0xFFFF;
    unsigned long isoWftMax = 0;
    unsigned long canMixedFormat = 1;

    // K-Line (ISO9141 / ISO14230) timing & UART defaults (P1..P4 in 0.5 ms units; W/T in ms)
    unsigned long p1Min = 0;
    unsigned long p1Max = 40;
    unsigned long p2Min = 50;
    unsigned long p2Max = 100;
    unsigned long p3Min = 110;
    unsigned long p3Max = 5000;
    unsigned long p4Min = 10;
    unsigned long p4Max = 40;
    unsigned long w0 = 300;
    unsigned long w1 = 300;
    unsigned long w2 = 20;
    unsigned long w3 = 20;
    unsigned long w4 = 50;
    unsigned long w5 = 300;
    unsigned long tidle = 300;
    unsigned long tinil = 25;
    unsigned long twup = 50;
    unsigned long parity = 0;      // 0=NONE, 1=ODD, 2=EVEN
    unsigned long dataBits = 8;    // 7 or 8
    unsigned long fiveBaudMod = 0; // 0=normal, 1=no ~KB2, 2=no ~addr, 3=neither
    unsigned long t1Max = 20;
    unsigned long t2Max = 100;
    unsigned long t4Max = 20;
    unsigned long t5Max = 100;

    unsigned long nextFilterId = 1;
    std::vector<MsgFilter> filters;
    std::vector<IsoTpRxAssembly> isoRxStates;

    // Protected by g_rxMutex (leaf lock)
    std::deque<PASSTHRU_MSG> rxQueue;
    std::deque<FlowControlEvent> fcQueue;
};

struct PeriodicSlot {
    bool active = false;
    bool pending = false;
    uint8_t slot = 0;
    unsigned long msgId = 0;
    unsigned long channelId = 0;
    uint8_t bus = 1;
};

static const unsigned long kValidDeviceId = 1;
static const size_t kMaxRxQueueSize = 1024;
static const int kMaxPeriodicSlots = 16;
static const int kMaxChannels = 8;

static std::mutex g_errMutex;
static std::string g_lastError = "";

// Lock ordering: g_cmdSeqMutex -> (g_chanMutex -> g_rxMutex), plus leaf locks (g_writeSerialMutex, g_cmdMutex, g_errMutex).
// IMPORTANT: Never hold g_chanMutex while waiting in SendCommand(), so RxThreadProc never stalls!
static std::mutex g_cmdSeqMutex;
static std::mutex g_chanMutex;
static bool g_deviceOpen = false;
static HANDLE g_hCom = INVALID_HANDLE_VALUE;
static HANDLE g_hStopEvent = NULL;
static HANDLE g_hWriteEvent = NULL;
static std::string g_comPortName = "";
static std::thread g_rxThread;
static J2534Channel g_channels[kMaxChannels];
static unsigned long g_nextChannelId = 1;
static PeriodicSlot g_periodicSlots[kMaxPeriodicSlots];
static unsigned long g_nextPeriodicMsgId = 1;

static std::mutex g_writeSerialMutex;

static std::mutex g_cmdMutex;
static std::condition_variable g_cmdCv;
static bool g_cmdWaiting = false;
static bool g_cmdReady = false;
static std::string g_cmdReply = "";

static std::mutex g_rxMutex;
static std::condition_variable g_rxCv;

static std::mutex g_traceMutex;
static std::string g_cfgComPort = "";
static unsigned long g_vbattOverrideMv = 0;
static bool g_traceLog = false;

static void TraceLogf(const char* fmt, ...) {
    if (!g_traceLog) return;
    char dirBuf[MAX_PATH] = {0};
    DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", dirBuf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return;
    std::string dir = std::string(dirBuf) + "\\Teensy4_J2534";
    CreateDirectoryA(dir.c_str(), NULL);
    std::string path = dir + "\\j2534_trace.log";

    SYSTEMTIME st;
    GetLocalTime(&st);
    char msgBuf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msgBuf, sizeof(msgBuf), fmt, ap);
    va_end(ap);

    std::lock_guard<std::mutex> tlk(g_traceMutex);
    FILE* f = fopen(path.c_str(), "a");
    if (f) {
        fprintf(f, "[%04u-%02u-%02u %02u:%02u:%02u.%03u] %s\n",
                (unsigned)st.wYear, (unsigned)st.wMonth, (unsigned)st.wDay,
                (unsigned)st.wHour, (unsigned)st.wMinute, (unsigned)st.wSecond,
                (unsigned)st.wMilliseconds, msgBuf);
        fclose(f);
    }
}

static void LoadDriverConfig() {
    g_cfgComPort.clear();
    g_vbattOverrideMv = 0;
    g_traceLog = false;

    auto readFromKey = [](HKEY root, const char* subKey, REGSAM wowFlags) -> bool {
        HKEY h = NULL;
        if (RegOpenKeyExA(root, subKey, 0, KEY_READ | wowFlags, &h) != ERROR_SUCCESS) return false;
        char comBuf[64] = {0};
        DWORD comSize = sizeof(comBuf);
        DWORD type = 0;
        if (RegQueryValueExA(h, "ComPort", NULL, &type, (LPBYTE)comBuf, &comSize) == ERROR_SUCCESS && type == REG_SZ) {
            std::string s(comBuf);
            std::string up = s;
            std::transform(up.begin(), up.end(), up.begin(), [](unsigned char c){ return (char)toupper(c); });
            if (!s.empty() && up != "AUTO") g_cfgComPort = s;
        }
        DWORD vb = 0, vbSize = sizeof(vb);
        if (RegQueryValueExA(h, "VbattOverrideMv", NULL, &type, (LPBYTE)&vb, &vbSize) == ERROR_SUCCESS && type == REG_DWORD) {
            g_vbattOverrideMv = (unsigned long)vb;
        }
        DWORD tr = 0, trSize = sizeof(tr);
        if (RegQueryValueExA(h, "TraceLog", NULL, &type, (LPBYTE)&tr, &trSize) == ERROR_SUCCESS && type == REG_DWORD) {
            g_traceLog = (tr != 0);
        }
        RegCloseKey(h);
        return true;
    };

    if (!readFromKey(HKEY_CURRENT_USER, "Software\\Teensy4_J2534", 0)) {
        readFromKey(HKEY_LOCAL_MACHINE, "SOFTWARE\\Teensy4_J2534", KEY_WOW64_32KEY);
    }
}

static bool IsVolvoDiagServerHost() {
    char path[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameA(NULL, path, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return false;
    const char* base = strrchr(path, '\\');
    const char* slash = strrchr(path, '/');
    if (slash && (!base || slash > base)) base = slash;
    base = base ? (base + 1) : path;
    return _stricmp(base, "volvo_diag_server.exe") == 0;
}

static bool IsHsCanPinValue(unsigned long v) {
    return (v == PINS_HS_CAN_6_14 || v == PINS_HS_CAN_6_14_32 || v == 0x0E06UL || v == 0x000E0006UL);
}

static bool IsMsCanPinValue(unsigned long v) {
    return (v == PINS_MS_CAN_3_11 || v == PINS_MS_CAN_3_11_32 || v == 0x0B03UL || v == 0x000B0003UL);
}

static bool IsKLineProtocol(unsigned long proto) {
    return (proto == J2534_ISO9141 || proto == J2534_ISO14230 ||
            proto == J2534_ISO9141_PS || proto == J2534_ISO14230_PS);
}

static bool IsKLinePinValue(unsigned long v) {
    return (v == 0x07UL || v == 0x0700UL || v == 0x00070000UL || v == 0x070FUL || v == 0x0007000FUL);
}

static uint8_t KLineChecksum(const uint8_t* data, size_t len) {
    uint32_t sum = 0;
    for (size_t i = 0; i < len; i++) sum += data[i];
    return (uint8_t)(sum & 0xFF);
}

static std::string FormatKCfgCmd(const J2534Channel& ch) {
    unsigned long gapUs = ch.p1Max * 500UL;
    if (gapUs < 4000UL) gapUs = 4000UL;
    if (gapUs > 100000UL) gapUs = 100000UL;
    unsigned long p4Us = ch.p4Min * 500UL;
    if (p4Us > 50000UL) p4Us = 50000UL;
    unsigned long kOnly = (ch.connectFlags & ISO9141_K_LINE_ONLY) ? 1UL : 0UL;
    std::ostringstream oss;
    oss << "KCFG " << gapUs << " " << p4Us << " " << ch.parity << " " << ch.dataBits << " " << kOnly;
    return oss.str();
}

static std::string FormatHexString(const uint8_t* data, size_t len) {
    static const char kHex[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; i++) {
        out.push_back(kHex[(data[i] >> 4) & 0x0F]);
        out.push_back(kHex[data[i] & 0x0F]);
    }
    return out;
}

static void SetLastErr(const std::string& msg) {
    std::lock_guard<std::mutex> lk(g_errMutex);
    g_lastError = msg;
}

static long FailWith(long errCode, const std::string& msg) {
    SetLastErr(msg);
    TraceLogf("ERR(0x%02lX): %s", errCode, msg.c_str());
    return errCode;
}

static uint32_t ReadBe32(const unsigned char* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static void WriteBe32(unsigned char* p, uint32_t v) {
    p[0] = (uint8_t)((v >> 24) & 0xFF);
    p[1] = (uint8_t)((v >> 16) & 0xFF);
    p[2] = (uint8_t)((v >> 8) & 0xFF);
    p[3] = (uint8_t)(v & 0xFF);
}

static std::string FormatCanTxLine(uint8_t bus, bool ext, uint32_t canId, uint8_t dlc, const uint8_t* data) {
    if (dlc > 8) dlc = 8;
    char buf[96];
    int pos = sprintf(buf, "TX %u %d %X %u ", (unsigned)bus, ext ? 1 : 0, (unsigned)canId, (unsigned)dlc);
    if (dlc == 0) {
        buf[pos++] = '-';
    } else {
        for (uint8_t i = 0; i < dlc; i++) {
            pos += sprintf(buf + pos, "%02X", data[i]);
        }
    }
    buf[pos++] = '\n';
    buf[pos] = '\0';
    return std::string(buf);
}

static bool WriteSerialOverlapped(HANDLE h, HANDLE hEvt, const std::string& line) {
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD total = 0;
    const DWORD len = (DWORD)line.size();
    while (total < len) {
        OVERLAPPED ov;
        memset(&ov, 0, sizeof(ov));
        ov.hEvent = hEvt;
        if (hEvt) ResetEvent(hEvt);

        DWORD written = 0;
        BOOL ok = WriteFile(h, line.data() + total, len - total, &written, hEvt ? &ov : NULL);
        if (!ok) {
            if (GetLastError() != ERROR_IO_PENDING || !hEvt) return false;
            if (WaitForSingleObject(hEvt, 500) != WAIT_OBJECT_0) {
                CancelIoEx(h, &ov);
                return false;
            }
            if (!GetOverlappedResult(h, &ov, &written, FALSE)) return false;
        }
        if (written == 0) return false;
        total += written;
    }
    return true;
}

static bool WriteSerialRaw(const std::string& line) {
    std::lock_guard<std::mutex> lk(g_writeSerialMutex);
    return WriteSerialOverlapped(g_hCom, g_hWriteEvent, line);
}

static bool SendCommand(const std::string& cmd, std::string& outReply, int timeoutMs = 450) {
    std::lock_guard<std::mutex> seqLk(g_cmdSeqMutex);
    std::string wire = cmd;
    if (wire.empty() || wire.back() != '\n') wire += '\n';

    {
        std::lock_guard<std::mutex> cmdLk(g_cmdMutex);
        g_cmdWaiting = true;
        g_cmdReady = false;
        g_cmdReply.clear();
    }

    if (!WriteSerialRaw(wire)) {
        std::lock_guard<std::mutex> cmdLk(g_cmdMutex);
        g_cmdWaiting = false;
        return false;
    }

    std::unique_lock<std::mutex> cmdLk(g_cmdMutex);
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (!g_cmdReady) {
        if (g_cmdCv.wait_until(cmdLk, deadline) == std::cv_status::timeout) {
            g_cmdWaiting = false;
            return false;
        }
    }

    outReply = g_cmdReply;
    g_cmdWaiting = false;
    return true;
}

static int HexNibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

static bool ParseHexBytes(const std::string& s, uint8_t dlc, uint8_t* out) {
    if (dlc == 0 || s == "-") return true;
    if (s.size() < (size_t)dlc * 2) return false;
    for (uint8_t i = 0; i < dlc; i++) {
        int hi = HexNibble(s[i * 2]);
        int lo = HexNibble(s[i * 2 + 1]);
        if (hi < 0 || lo < 0) return false;
        out[i] = (uint8_t)((hi << 4) | lo);
    }
    return true;
}

static bool FilterMatchesFrame(const J2534Channel& ch, const MsgFilter& flt, uint32_t frameId, bool frameExt,
                               uint8_t dlc, const uint8_t* payload) {
    if ((ch.connectFlags & CAN_ID_BOTH) == 0) {
        bool chExt = (ch.connectFlags & CAN_29BIT_ID) != 0;
        if (chExt != frameExt) return false;
    } else {
        bool fltExt = (flt.txFlags & CAN_29BIT_ID) != 0;
        if (fltExt != frameExt) return false;
    }
    if ((frameId & flt.maskId) != (flt.patternId & flt.maskId)) return false;
    if (flt.hasExtAddr) {
        if (dlc < 1 || !payload) return false;
        if ((payload[0] & flt.maskExtAddr) != (flt.patternExtAddr & flt.maskExtAddr)) return false;
    }
    return true;
}

static void PushRxMessageLocked(J2534Channel& ch, const PASSTHRU_MSG& msg) {
    if (ch.rxQueue.size() >= kMaxRxQueueSize) {
        ch.rxQueue.pop_front();
    }
    ch.rxQueue.push_back(msg);
}

static bool IsIsoTpProtocol(unsigned long proto) {
    return (proto == J2534_ISO15765 || proto == J2534_ISO15765_PS);
}

static void HandleIncomingCanFrame(uint8_t bus, bool frameExt, uint32_t frameId, uint32_t timestamp, uint8_t dlc, const uint8_t* payload, bool isTxEcho) {
    struct OutRxItem {
        size_t chIdx;
        PASSTHRU_MSG msg;
    };
    struct OutFcItem {
        size_t chIdx;
        FlowControlEvent fc;
    };

    std::vector<OutRxItem> outMsgs;
    std::vector<OutFcItem> outFcs;
    std::vector<std::string> pendingTxLines;

    {
        std::lock_guard<std::mutex> clk(g_chanMutex);
        for (size_t idx = 0; idx < kMaxChannels; idx++) {
            J2534Channel& ch = g_channels[idx];
            if (!ch.active || ch.bus != bus) continue;

            bool blocked = false;
            bool passed = false;
            const MsgFilter* matchedFcFilter = NULL;
            const MsgFilter* matchedPassFilter = NULL;

            for (const auto& flt : ch.filters) {
                if (flt.type == BLOCK_FILTER && FilterMatchesFrame(ch, flt, frameId, frameExt, dlc, payload)) {
                    blocked = true;
                    break;
                }
            }
            if (blocked) continue;

            for (const auto& flt : ch.filters) {
                if (flt.type == PASS_FILTER && FilterMatchesFrame(ch, flt, frameId, frameExt, dlc, payload)) {
                    passed = true;
                    if (!matchedPassFilter) matchedPassFilter = &flt;
                } else if (IsIsoTpProtocol(ch.protocolId) && flt.type == FLOW_CONTROL_FILTER &&
                           FilterMatchesFrame(ch, flt, frameId, frameExt, dlc, payload)) {
                    passed = true;
                    if (!matchedFcFilter) matchedFcFilter = &flt;
                }
            }
            if (!passed) continue;

            if (!IsIsoTpProtocol(ch.protocolId)) {
                PASSTHRU_MSG m;
                memset(&m, 0, sizeof(m));
                m.ProtocolID = ch.protocolId;
                m.Timestamp = timestamp;
                m.RxStatus = (frameExt ? CAN_29BIT_ID : 0) | (isTxEcho ? TX_MSG_TYPE : 0);
                m.DataSize = 4 + dlc;
                m.ExtraDataIndex = m.DataSize;
                WriteBe32(m.Data, frameId);
                for (uint8_t b = 0; b < dlc && b < 8; b++) {
                    m.Data[4 + b] = payload[b];
                }
                outMsgs.push_back({ idx, m });
            } else {
                const bool useExtAddr = (matchedFcFilter && matchedFcFilter->hasExtAddr) ||
                                        (!matchedFcFilter && matchedPassFilter && matchedPassFilter->hasExtAddr);
                if (useExtAddr) {
                    if (dlc < 2) continue;
                    uint8_t rxExtAddr = payload[0];
                    uint8_t pci = payload[1];
                    uint8_t frameType = pci & 0xF0;

                    if (frameType == 0x30) {
                        if (!isTxEcho && dlc >= 4) {
                            FlowControlEvent fce;
                            fce.rxId = frameId;
                            fce.hasExtAddr = true;
                            fce.extAddr = rxExtAddr;
                            fce.fs = pci & 0x0F;
                            fce.bs = payload[2];
                            fce.stmin = payload[3];
                            outFcs.push_back({ idx, fce });
                        }
                        continue;
                    }

                    if (frameType == 0x00) {
                        uint8_t sfLen = pci & 0x0F;
                        if (sfLen == 0 || sfLen > 6 || (uint8_t)(2 + sfLen) > dlc) continue;
                        PASSTHRU_MSG m;
                        memset(&m, 0, sizeof(m));
                        m.ProtocolID = ch.protocolId;
                        m.Timestamp = timestamp;
                        m.RxStatus = ISO15765_EXT_ADDR | (frameExt ? CAN_29BIT_ID : 0) | (isTxEcho ? TX_MSG_TYPE : 0);
                        m.DataSize = 5 + sfLen;
                        m.ExtraDataIndex = m.DataSize;
                        WriteBe32(m.Data, frameId);
                        m.Data[4] = rxExtAddr;
                        for (uint8_t b = 0; b < sfLen; b++) {
                            m.Data[5 + b] = payload[2 + b];
                        }
                        outMsgs.push_back({ idx, m });
                    } else if (frameType == 0x10 && !isTxEcho) {
                        if (dlc < 8) continue;
                        uint16_t totalLen = (uint16_t)(((pci & 0x0F) << 8) | payload[2]);
                        if (totalLen < 6 || totalLen > 4123) continue;

                        PASSTHRU_MSG som;
                        memset(&som, 0, sizeof(som));
                        som.ProtocolID = ch.protocolId;
                        som.Timestamp = timestamp;
                        som.RxStatus = START_OF_MESSAGE | ISO15765_EXT_ADDR | (frameExt ? CAN_29BIT_ID : 0);
                        som.DataSize = 5;
                        WriteBe32(som.Data, frameId);
                        som.Data[4] = rxExtAddr;
                        outMsgs.push_back({ idx, som });

                        IsoTpRxAssembly* asmSlot = NULL;
                        for (auto& st : ch.isoRxStates) {
                            if (st.active && st.rxId == frameId && st.hasExtAddr && st.extAddr == rxExtAddr) {
                                asmSlot = &st;
                                break;
                            }
                        }
                        if (!asmSlot) {
                            for (auto& st : ch.isoRxStates) {
                                if (!st.active) { asmSlot = &st; break; }
                            }
                        }
                        if (!asmSlot) {
                            ch.isoRxStates.push_back(IsoTpRxAssembly());
                            asmSlot = &ch.isoRxStates.back();
                        }
                        bool fcExt = (matchedFcFilter && ((matchedFcFilter->txFlags & CAN_29BIT_ID) != 0)) ||
                                     (((ch.connectFlags & CAN_ID_BOTH) == 0) && ((ch.connectFlags & CAN_29BIT_ID) != 0)) ||
                                     frameExt;
                        asmSlot->active = true;
                        asmSlot->rxId = frameId;
                        asmSlot->ext = frameExt;
                        asmSlot->hasExtAddr = true;
                        asmSlot->extAddr = rxExtAddr;
                        asmSlot->expectedTotal = totalLen;
                        asmSlot->expectedSeq = 1;
                        asmSlot->timestamp = timestamp;
                        asmSlot->rxBlockCount = 0;
                        asmSlot->fcTxId = matchedFcFilter ? matchedFcFilter->flowCtrlId : 0;
                        asmSlot->fcExt = fcExt;
                        asmSlot->fcHasExtAddr = true;
                        asmSlot->fcExtAddr = matchedFcFilter ? matchedFcFilter->flowCtrlExtAddr : 0;
                        asmSlot->payload.assign(payload + 3, payload + 8);

                        if (asmSlot->fcTxId != 0) {
                            uint8_t fcBytes[8] = {
                                asmSlot->fcExtAddr,
                                0x30,
                                (uint8_t)(ch.isoBs & 0xFF),
                                (uint8_t)(ch.isoStMin & 0xFF),
                                0x00, 0x00, 0x00, 0x00
                            };
                            pendingTxLines.push_back(FormatCanTxLine(bus, asmSlot->fcExt, asmSlot->fcTxId, 8, fcBytes));
                        }
                    } else if (frameType == 0x20 && !isTxEcho) {
                        uint8_t seq = pci & 0x0F;
                        for (auto& st : ch.isoRxStates) {
                            if (!st.active || st.rxId != frameId || !st.hasExtAddr || st.extAddr != rxExtAddr) continue;
                            if (seq != (st.expectedSeq & 0x0F)) break;
                            st.expectedSeq = (st.expectedSeq + 1) & 0x0F;
                            st.rxBlockCount++;
                            for (uint8_t b = 2; b < dlc && st.payload.size() < st.expectedTotal; b++) {
                                st.payload.push_back(payload[b]);
                            }
                            if (st.payload.size() >= st.expectedTotal) {
                                PASSTHRU_MSG done;
                                memset(&done, 0, sizeof(done));
                                done.ProtocolID = ch.protocolId;
                                done.Timestamp = timestamp;
                                done.RxStatus = ISO15765_EXT_ADDR | (st.ext ? CAN_29BIT_ID : 0);
                                size_t copyLen = std::min<size_t>(st.payload.size(), 4123);
                                done.DataSize = (unsigned long)(5 + copyLen);
                                done.ExtraDataIndex = done.DataSize;
                                WriteBe32(done.Data, frameId);
                                done.Data[4] = rxExtAddr;
                                memcpy(done.Data + 5, st.payload.data(), copyLen);
                                outMsgs.push_back({ idx, done });
                                st.active = false;
                                st.payload.clear();
                            } else if (ch.isoBs > 0 && st.rxBlockCount >= ch.isoBs && st.fcTxId != 0) {
                                st.rxBlockCount = 0;
                                uint8_t fcBytes[8] = {
                                    st.fcExtAddr,
                                    0x30,
                                    (uint8_t)(ch.isoBs & 0xFF),
                                    (uint8_t)(ch.isoStMin & 0xFF),
                                    0x00, 0x00, 0x00, 0x00
                                };
                                pendingTxLines.push_back(FormatCanTxLine(bus, st.fcExt, st.fcTxId, 8, fcBytes));
                            }
                            break;
                        }
                    }
                    continue;
                }

                if (dlc < 1) continue;
                uint8_t pci = payload[0];
                uint8_t frameType = pci & 0xF0;

                if (frameType == 0x30) {
                    if (!isTxEcho && dlc >= 3) {
                        FlowControlEvent fce;
                        fce.rxId = frameId;
                        fce.hasExtAddr = false;
                        fce.fs = pci & 0x0F;
                        fce.bs = payload[1];
                        fce.stmin = payload[2];
                        outFcs.push_back({ idx, fce });
                    }
                    continue;
                }

                if (frameType == 0x00) {
                    uint8_t sfLen = pci & 0x0F;
                    if (sfLen == 0 || sfLen > 7 || (uint8_t)(1 + sfLen) > dlc) continue;
                    PASSTHRU_MSG m;
                    memset(&m, 0, sizeof(m));
                    m.ProtocolID = ch.protocolId;
                    m.Timestamp = timestamp;
                    m.RxStatus = (frameExt ? CAN_29BIT_ID : 0) | (isTxEcho ? TX_MSG_TYPE : 0);
                    m.DataSize = 4 + sfLen;
                    m.ExtraDataIndex = m.DataSize;
                    WriteBe32(m.Data, frameId);
                    for (uint8_t b = 0; b < sfLen; b++) {
                        m.Data[4 + b] = payload[1 + b];
                    }
                    outMsgs.push_back({ idx, m });
                } else if (frameType == 0x10 && !isTxEcho) {
                    if (dlc < 8) continue;
                    uint16_t totalLen = (uint16_t)(((pci & 0x0F) << 8) | payload[1]);
                    if (totalLen < 7 || totalLen > 4124) continue;

                    PASSTHRU_MSG som;
                    memset(&som, 0, sizeof(som));
                    som.ProtocolID = ch.protocolId;
                    som.Timestamp = timestamp;
                    som.RxStatus = START_OF_MESSAGE | (frameExt ? CAN_29BIT_ID : 0);
                    som.DataSize = 4;
                    WriteBe32(som.Data, frameId);
                    outMsgs.push_back({ idx, som });

                    IsoTpRxAssembly* asmSlot = NULL;
                    for (auto& st : ch.isoRxStates) {
                        if (st.active && st.rxId == frameId && !st.hasExtAddr) { asmSlot = &st; break; }
                    }
                    if (!asmSlot) {
                        for (auto& st : ch.isoRxStates) {
                            if (!st.active) { asmSlot = &st; break; }
                        }
                    }
                    if (!asmSlot) {
                        ch.isoRxStates.push_back(IsoTpRxAssembly());
                        asmSlot = &ch.isoRxStates.back();
                    }
                    uint32_t fcTxId = 0;
                    bool fcExt = (matchedFcFilter && ((matchedFcFilter->txFlags & CAN_29BIT_ID) != 0)) ||
                                 (((ch.connectFlags & CAN_ID_BOTH) == 0) && ((ch.connectFlags & CAN_29BIT_ID) != 0)) ||
                                 frameExt;
                    if (matchedFcFilter && matchedFcFilter->flowCtrlId != 0) {
                        fcTxId = matchedFcFilter->flowCtrlId;
                    } else if (!frameExt && frameId >= 0x708) {
                        fcTxId = frameId - 8;
                    } else if (fcExt) {
                        fcTxId = 0x18DA00F1UL | ((frameId & 0xFF) << 8);
                    }

                    asmSlot->active = true;
                    asmSlot->rxId = frameId;
                    asmSlot->ext = frameExt;
                    asmSlot->hasExtAddr = false;
                    asmSlot->extAddr = 0;
                    asmSlot->expectedTotal = totalLen;
                    asmSlot->expectedSeq = 1;
                    asmSlot->timestamp = timestamp;
                    asmSlot->rxBlockCount = 0;
                    asmSlot->fcTxId = fcTxId;
                    asmSlot->fcExt = fcExt;
                    asmSlot->fcHasExtAddr = false;
                    asmSlot->fcExtAddr = 0;
                    asmSlot->payload.assign(payload + 2, payload + 8);

                    if (fcTxId != 0) {
                        uint8_t fcBytes[8] = {
                            0x30,
                            (uint8_t)(ch.isoBs & 0xFF),
                            (uint8_t)(ch.isoStMin & 0xFF),
                            0x00, 0x00, 0x00, 0x00, 0x00
                        };
                        pendingTxLines.push_back(FormatCanTxLine(bus, fcExt, fcTxId, 8, fcBytes));
                    }
                } else if (frameType == 0x20 && !isTxEcho) {
                    uint8_t seq = pci & 0x0F;
                    for (auto& st : ch.isoRxStates) {
                        if (!st.active || st.rxId != frameId || st.hasExtAddr) continue;
                        if (seq != (st.expectedSeq & 0x0F)) break;
                        st.expectedSeq = (st.expectedSeq + 1) & 0x0F;
                        st.rxBlockCount++;
                        for (uint8_t b = 1; b < dlc && st.payload.size() < st.expectedTotal; b++) {
                            st.payload.push_back(payload[b]);
                        }
                        if (st.payload.size() >= st.expectedTotal) {
                            PASSTHRU_MSG done;
                            memset(&done, 0, sizeof(done));
                            done.ProtocolID = ch.protocolId;
                            done.Timestamp = timestamp;
                            done.RxStatus = (st.ext ? CAN_29BIT_ID : 0);
                            size_t copyLen = std::min<size_t>(st.payload.size(), 4124);
                            done.DataSize = (unsigned long)(4 + copyLen);
                            done.ExtraDataIndex = done.DataSize;
                            WriteBe32(done.Data, frameId);
                            memcpy(done.Data + 4, st.payload.data(), copyLen);
                            outMsgs.push_back({ idx, done });
                            st.active = false;
                            st.payload.clear();
                        } else if (ch.isoBs > 0 && st.rxBlockCount >= ch.isoBs && st.fcTxId != 0) {
                            st.rxBlockCount = 0;
                            uint8_t fcBytes[8] = {
                                0x30,
                                (uint8_t)(ch.isoBs & 0xFF),
                                (uint8_t)(ch.isoStMin & 0xFF),
                                0x00, 0x00, 0x00, 0x00, 0x00
                            };
                            pendingTxLines.push_back(FormatCanTxLine(bus, st.fcExt, st.fcTxId, 8, fcBytes));
                        }
                        break;
                    }
                }
            }
        }

        if (!outMsgs.empty() || !outFcs.empty()) {
            std::lock_guard<std::mutex> rlk(g_rxMutex);
            for (const auto& item : outMsgs) {
                if (g_channels[item.chIdx].active) {
                    PushRxMessageLocked(g_channels[item.chIdx], item.msg);
                }
            }
            for (const auto& fce : outFcs) {
                if (g_channels[fce.chIdx].active) {
                    if (g_channels[fce.chIdx].fcQueue.size() >= 64) {
                        g_channels[fce.chIdx].fcQueue.pop_front();
                    }
                    g_channels[fce.chIdx].fcQueue.push_back(fce.fc);
                }
            }
            g_rxCv.notify_all();
        }
    }

    for (const auto& line : pendingTxLines) {
        WriteSerialRaw(line);
    }
}

static bool ParseHexBytesLong(const char* s, size_t count, uint8_t* out) {
    if (!s || count == 0) return (count == 0);
    for (size_t i = 0; i < count; i++) {
        int hi = HexNibble(s[i * 2]);
        int lo = HexNibble(s[i * 2 + 1]);
        if (hi < 0 || lo < 0) return false;
        out[i] = (uint8_t)((hi << 4) | lo);
    }
    return true;
}

static bool KLineFilterMatches(const MsgFilter& flt, uint16_t len, const uint8_t* payload) {
    for (uint8_t i = 0; i < flt.rawLen; i++) {
        if (i >= len) return false;
        if ((payload[i] & flt.rawMask[i]) != (flt.rawPattern[i] & flt.rawMask[i])) return false;
    }
    return true;
}

static void HandleIncomingKLineFrame(uint32_t ts, uint16_t len, const uint8_t* payload, bool isTxEcho) {
    if (len == 0 || !payload) return;
    struct OutRxItem {
        size_t chIdx;
        PASSTHRU_MSG msg;
    };
    std::vector<OutRxItem> outMsgs;

    {
        std::lock_guard<std::mutex> clk(g_chanMutex);
        for (size_t idx = 0; idx < kMaxChannels; idx++) {
            J2534Channel& ch = g_channels[idx];
            if (!ch.active || ch.bus != 3) continue;

            bool blocked = false;
            bool passed = false;
            for (const auto& flt : ch.filters) {
                if (flt.type == BLOCK_FILTER && KLineFilterMatches(flt, len, payload)) {
                    blocked = true;
                    break;
                }
            }
            if (blocked) continue;
            for (const auto& flt : ch.filters) {
                if (flt.type == PASS_FILTER && KLineFilterMatches(flt, len, payload)) {
                    passed = true;
                    break;
                }
            }
            if (!passed) continue;

            PASSTHRU_MSG m;
            memset(&m, 0, sizeof(m));
            m.ProtocolID = ch.protocolId;
            m.Timestamp = ts;
            m.RxStatus = isTxEcho ? TX_MSG_TYPE : 0;
            size_t copyLen = std::min<size_t>(len, sizeof(m.Data));
            m.DataSize = (unsigned long)copyLen;
            bool noCs = (ch.connectFlags & ISO9141_NO_CHECKSUM) != 0;
            m.ExtraDataIndex = (noCs || copyLen <= 1) ? (unsigned long)copyLen : (unsigned long)(copyLen - 1);
            memcpy(m.Data, payload, copyLen);
            outMsgs.push_back({ idx, m });
        }

        if (!outMsgs.empty()) {
            std::lock_guard<std::mutex> rlk(g_rxMutex);
            for (const auto& item : outMsgs) {
                if (g_channels[item.chIdx].active) {
                    PushRxMessageLocked(g_channels[item.chIdx], item.msg);
                }
            }
            g_rxCv.notify_all();
        }
    }
}

static void ProcessSerialLine(const std::string& rawLine) {
    std::string line = rawLine;
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.pop_back();
    if (line.empty()) return;

    if (line.rfind("KRX ", 0) == 0) {
        const char* p = line.c_str() + 4;
        char* endp = NULL;
        unsigned long ts = strtoul(p, &endp, 10);
        if (!endp || *endp != ' ') return;
        p = endp + 1;
        unsigned long len = strtoul(p, &endp, 10);
        if (!endp || *endp != ' ' || len == 0 || len > 280) return;
        p = endp + 1;
        const char* hexStart = p;
        while (*p && *p != ' ') p++;
        size_t hexLen = (size_t)(p - hexStart);
        if (hexLen < (size_t)len * 2) return;
        int echo = 0;
        if (*p == ' ') echo = atoi(p + 1);
        uint8_t bytes[280];
        if (ParseHexBytesLong(hexStart, (size_t)len, bytes)) {
            HandleIncomingKLineFrame((uint32_t)ts, (uint16_t)len, bytes, echo != 0);
        }
        return;
    }

    if (line.rfind("RX ", 0) == 0) {
        unsigned bus = 0, ext = 0, idHex = 0, ts = 0, dlc = 0, echo = 0;
        char hexBuf[64] = {0};
        if (sscanf(line.c_str() + 3, "%u %u %x %u %u %63s %u", &bus, &ext, &idHex, &ts, &dlc, hexBuf, &echo) >= 6) {
            if (dlc > 8) dlc = 8;
            uint8_t bytes[8] = {0};
            if (ParseHexBytes(hexBuf, (uint8_t)dlc, bytes)) {
                HandleIncomingCanFrame((uint8_t)bus, ext != 0, (uint32_t)idHex, (uint32_t)ts, (uint8_t)dlc, bytes, echo != 0);
            }
        }
        return;
    }

    if (line.rfind("PONG", 0) == 0 || line.rfind("OK", 0) == 0 || line.rfind("ERR", 0) == 0) {
        std::lock_guard<std::mutex> clk(g_cmdMutex);
        if (g_cmdWaiting) {
            g_cmdReply = line;
            g_cmdReady = true;
            g_cmdCv.notify_all();
        }
    }
}

static void RxThreadProc() {
    HANDLE hReadEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    std::string lineBuf;
    lineBuf.reserve(1024);
    char buf[512];

    while (WaitForSingleObject(g_hStopEvent, 0) != WAIT_OBJECT_0) {
        HANDLE h = g_hCom;
        if (h == INVALID_HANDLE_VALUE) break;

        OVERLAPPED ov;
        memset(&ov, 0, sizeof(ov));
        ov.hEvent = hReadEvent;
        if (hReadEvent) ResetEvent(hReadEvent);

        DWORD bytesRead = 0;
        BOOL ok = ReadFile(h, buf, sizeof(buf), &bytesRead, hReadEvent ? &ov : NULL);
        if (!ok) {
            DWORD err = GetLastError();
            if (err == ERROR_IO_PENDING && hReadEvent) {
                HANDLE handles[2] = { hReadEvent, g_hStopEvent };
                DWORD w = WaitForMultipleObjects(2, handles, FALSE, INFINITE);
                if (w != WAIT_OBJECT_0) {
                    CancelIoEx(h, &ov);
                    break;
                }
                if (!GetOverlappedResult(h, &ov, &bytesRead, FALSE)) {
                    DWORD oerr = GetLastError();
                    if (oerr == ERROR_OPERATION_ABORTED || oerr == ERROR_INVALID_HANDLE || oerr == ERROR_ACCESS_DENIED) {
                        break;
                    }
                    continue;
                }
            } else if (err == ERROR_OPERATION_ABORTED || err == ERROR_INVALID_HANDLE || err == ERROR_ACCESS_DENIED) {
                break;
            } else {
                Sleep(5);
                continue;
            }
        }

        if (bytesRead > 0) {
            for (DWORD i = 0; i < bytesRead; i++) {
                char c = buf[i];
                if (c == '\n') {
                    ProcessSerialLine(lineBuf);
                    lineBuf.clear();
                } else if (c != '\r') {
                    if (lineBuf.size() < 2048) lineBuf += c;
                    else lineBuf.clear();
                }
            }
        }
    }

    if (hReadEvent) CloseHandle(hReadEvent);
}

static std::vector<std::string> GetActiveSerialComPorts() {
    std::vector<std::string> ports;
    HKEY hKey = NULL;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD idx = 0;
        char valName[256];
        BYTE data[256];
        while (true) {
            DWORD vnLen = sizeof(valName);
            DWORD dLen = sizeof(data);
            DWORD type = 0;
            LONG res = RegEnumValueA(hKey, idx++, valName, &vnLen, NULL, &type, data, &dLen);
            if (res != ERROR_SUCCESS) break;
            if (type == REG_SZ && dLen > 0) {
                std::string vn(valName);
                if (vn.find("BthModem") != std::string::npos || vn.find("Bluetooth") != std::string::npos) continue;
                std::string com((const char*)data);
                if (!com.empty() && std::find(ports.begin(), ports.end(), com) == ports.end()) {
                    ports.push_back(com);
                }
            }
        }
        RegCloseKey(hKey);
    }
    return ports;
}

static std::vector<std::string> FindCandidateTeensyPorts(const std::string& explicitPort) {
    std::vector<std::string> ordered;
    std::vector<std::string> activePorts = GetActiveSerialComPorts();

    auto addIfActiveOrExplicit = [&](const std::string& port, bool requireActive) {
        if (port.empty()) return;
        std::string norm = port;
        if (norm.rfind("\\\\.\\", 0) == 0) norm = norm.substr(4);
        if (requireActive && std::find(activePorts.begin(), activePorts.end(), norm) == activePorts.end()) return;
        if (std::find(ordered.begin(), ordered.end(), norm) == ordered.end()) {
            ordered.push_back(norm);
        }
    };

    if (!explicitPort.empty()) {
        std::string upper = explicitPort;
        std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c){ return (char)toupper(c); });
        if (upper.rfind("COM", 0) == 0 || upper.rfind("\\\\.\\COM", 0) == 0) {
            addIfActiveOrExplicit(explicitPort, false);
        }
    }
    if (!g_cfgComPort.empty()) {
        addIfActiveOrExplicit(g_cfgComPort, true);
    }

    HKEY hUsb = NULL;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SYSTEM\\CurrentControlSet\\Enum\\USB", 0, KEY_READ, &hUsb) == ERROR_SUCCESS) {
        char vidKey[256];
        DWORD i = 0;
        while (true) {
            DWORD len = sizeof(vidKey);
            if (RegEnumKeyExA(hUsb, i++, vidKey, &len, NULL, NULL, NULL, NULL) != ERROR_SUCCESS) break;
            std::string vUpper(vidKey);
            std::transform(vUpper.begin(), vUpper.end(), vUpper.begin(), [](unsigned char c){ return (char)toupper(c); });
            if (vUpper.find("VID_16C0") == std::string::npos) continue;

            HKEY hVid = NULL;
            if (RegOpenKeyExA(hUsb, vidKey, 0, KEY_READ, &hVid) == ERROR_SUCCESS) {
                char instKey[256];
                DWORD j = 0;
                while (true) {
                    DWORD ilen = sizeof(instKey);
                    if (RegEnumKeyExA(hVid, j++, instKey, &ilen, NULL, NULL, NULL, NULL) != ERROR_SUCCESS) break;
                    HKEY hDevParam = NULL;
                    std::string sub = std::string(instKey) + "\\Device Parameters";
                    if (RegOpenKeyExA(hVid, sub.c_str(), 0, KEY_READ, &hDevParam) == ERROR_SUCCESS) {
                        char portName[64] = {0};
                        DWORD pSize = sizeof(portName);
                        if (RegQueryValueExA(hDevParam, "PortName", NULL, NULL, (LPBYTE)portName, &pSize) == ERROR_SUCCESS) {
                            addIfActiveOrExplicit(portName, true);
                        }
                        RegCloseKey(hDevParam);
                    }
                }
                RegCloseKey(hVid);
            }
        }
        RegCloseKey(hUsb);
    }

    for (const auto& p : activePorts) {
        addIfActiveOrExplicit(p, false);
    }
    return ordered;
}

static bool TryOpenTeensyOnCom(const std::string& comPort) {
    std::string devPath = (comPort.rfind("\\\\.\\", 0) == 0) ? comPort : ("\\\\.\\" + comPort);
    HANDLE h = CreateFileA(devPath.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        return false;
    }

    DCB dcb;
    memset(&dcb, 0, sizeof(dcb));
    dcb.DCBlength = sizeof(dcb);
    if (GetCommState(h, &dcb)) {
        // IMPORTANT: Use 115200 (never 134, which triggers Teensy bootloader reboot)
        dcb.BaudRate = CBR_115200;
        dcb.ByteSize = 8;
        dcb.Parity = NOPARITY;
        dcb.StopBits = ONESTOPBIT;
        dcb.fBinary = TRUE;
        dcb.fDtrControl = DTR_CONTROL_ENABLE;
        dcb.fRtsControl = RTS_CONTROL_ENABLE;
        dcb.fOutxCtsFlow = FALSE;
        dcb.fOutxDsrFlow = FALSE;
        dcb.fOutX = FALSE;
        dcb.fInX = FALSE;
        SetCommState(h, &dcb);
    }

    COMMTIMEOUTS to;
    memset(&to, 0, sizeof(to));
    // Return immediately if bytes buffered; else wait up to 100 ms for first byte
    to.ReadIntervalTimeout = MAXDWORD;
    to.ReadTotalTimeoutMultiplier = MAXDWORD;
    to.ReadTotalTimeoutConstant = 100;
    to.WriteTotalTimeoutMultiplier = 0;
    to.WriteTotalTimeoutConstant = 200;
    SetCommTimeouts(h, &to);
    SetupComm(h, 16384, 8192);
    PurgeComm(h, PURGE_RXCLEAR | PURGE_TXCLEAR);

    HANDLE hW = CreateEventA(NULL, TRUE, FALSE, NULL);
    HANDLE hR = CreateEventA(NULL, TRUE, FALSE, NULL);
    WriteSerialOverlapped(h, hW, "PING\n");

    std::string acc;
    bool matched = false;
    bool retriedPing = false;
    auto start = std::chrono::steady_clock::now();
    char buf[256];
    while (true) {
        auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
        if (elapsedMs >= 500) break;
        if (!retriedPing && elapsedMs >= 150) {
            retriedPing = true;
            WriteSerialOverlapped(h, hW, "PING\n");
        }
        OVERLAPPED ov;
        memset(&ov, 0, sizeof(ov));
        ov.hEvent = hR;
        if (hR) ResetEvent(hR);
        DWORD nr = 0;
        BOOL ok = ReadFile(h, buf, sizeof(buf), &nr, hR ? &ov : NULL);
        if (!ok && GetLastError() == ERROR_IO_PENDING && hR) {
            if (WaitForSingleObject(hR, 150) == WAIT_OBJECT_0) {
                GetOverlappedResult(h, &ov, &nr, FALSE);
            } else {
                CancelIoEx(h, &ov);
            }
        }
        if (nr > 0) {
            acc.append(buf, nr);
            if (acc.find("PONG TEENSY4_VOLVO_J2534") != std::string::npos) {
                matched = true;
                break;
            }
        }
    }

    if (hW) CloseHandle(hW);
    if (hR) CloseHandle(hR);

    if (!matched) {
        CloseHandle(h);
        return false;
    }

    PurgeComm(h, PURGE_RXCLEAR | PURGE_TXCLEAR);
    g_hStopEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    g_hWriteEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
    g_hCom = h;
    g_comPortName = comPort;
    return true;
}

static J2534Channel* FindChannelLocked(unsigned long channelId) {
    for (int i = 0; i < kMaxChannels; i++) {
        if (g_channels[i].active && g_channels[i].channelId == channelId) {
            return &g_channels[i];
        }
    }
    return NULL;
}

static void CloseInternal() {
    HANDLE hClose = INVALID_HANDLE_VALUE;
    HANDLE hStop = NULL;
    HANDLE hW = NULL;
    std::thread rxJoin;

    {
        std::lock_guard<std::mutex> clk(g_chanMutex);
        if (!g_deviceOpen && g_hCom == INVALID_HANDLE_VALUE) return;
        if (g_hCom != INVALID_HANDLE_VALUE) {
            WriteSerialRaw("CLOSE 0\n");
            Sleep(5);
        }
        hClose = g_hCom;
        hStop = g_hStopEvent;
        hW = g_hWriteEvent;
        g_hCom = INVALID_HANDLE_VALUE;
        g_hStopEvent = NULL;
        g_hWriteEvent = NULL;
        g_deviceOpen = false;
        g_comPortName.clear();
        rxJoin = std::move(g_rxThread);

        for (int i = 0; i < kMaxChannels; i++) {
            g_channels[i] = J2534Channel();
        }
        for (int i = 0; i < kMaxPeriodicSlots; i++) {
            g_periodicSlots[i] = PeriodicSlot();
        }
    }

    if (hStop) SetEvent(hStop);
    if (hClose != INVALID_HANDLE_VALUE) CancelIoEx(hClose, NULL);
    if (rxJoin.joinable()) rxJoin.join();

    if (hClose != INVALID_HANDLE_VALUE) CloseHandle(hClose);
    if (hStop) CloseHandle(hStop);
    if (hW) CloseHandle(hW);

    {
        std::lock_guard<std::mutex> rlk(g_rxMutex);
        g_rxCv.notify_all();
    }
    {
        std::lock_guard<std::mutex> wlk(g_cmdMutex);
        g_cmdWaiting = false;
        g_cmdReady = false;
        g_cmdCv.notify_all();
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    (void)hModule;
    if (ul_reason_for_call == DLL_PROCESS_DETACH && lpReserved == NULL) {
        CloseInternal();
    }
    return TRUE;
}

// ============================================================================
// Exported SAE J2534-1 (04.04) & J2534-2 PassThru Functions
// ============================================================================

extern "C" {

long WINAPI PassThruOpen(void* pName, unsigned long* pDeviceID) {
    if (!pDeviceID) return FailWith(ERR_NULL_PARAMETER, "PassThruOpen: pDeviceID is NULL.");

    std::lock_guard<std::mutex> lock(g_chanMutex);
    LoadDriverConfig();
    TraceLogf("PassThruOpen(pName=%s)", pName ? (const char*)pName : "NULL");
    if (g_deviceOpen) {
        return FailWith(ERR_DEVICE_IN_USE, "Teensy 4.0 J2534 device is already open.");
    }

    std::string explicitPort = pName ? std::string((const char*)pName) : "";
    std::vector<std::string> candidates = FindCandidateTeensyPorts(explicitPort);
    if (candidates.empty()) {
        return FailWith(ERR_DEVICE_NOT_CONNECTED, "No USB serial / Teensy 4.0 COM port detected.");
    }

    bool opened = false;
    for (const auto& port : candidates) {
        if (TryOpenTeensyOnCom(port)) {
            opened = true;
            break;
        }
    }
    if (!opened) {
        return FailWith(ERR_DEVICE_NOT_CONNECTED, "Teensy 4.0 J2534 firmware (PING handshake) not found on COM ports.");
    }

    for (int i = 0; i < kMaxChannels; i++) g_channels[i] = J2534Channel();
    for (int i = 0; i < kMaxPeriodicSlots; i++) g_periodicSlots[i] = PeriodicSlot();
    g_nextChannelId = 1;
    g_nextPeriodicMsgId = 1;

    g_rxThread = std::thread(RxThreadProc);
    g_deviceOpen = true;
    *pDeviceID = kValidDeviceId;
    SetLastErr("");
    return STATUS_NOERROR;
}

long WINAPI PassThruClose(unsigned long DeviceID) {
    {
        std::lock_guard<std::mutex> lock(g_chanMutex);
        if (!g_deviceOpen || DeviceID != kValidDeviceId) {
            return FailWith(ERR_INVALID_DEVICE_ID, "PassThruClose: Invalid or closed DeviceID.");
        }
    }
    CloseInternal();
    return STATUS_NOERROR;
}

long WINAPI PassThruConnect(unsigned long DeviceID, unsigned long ProtocolID, unsigned long Flags,
                            unsigned long BaudRate, unsigned long* pChannelID) {
    if (!pChannelID) return FailWith(ERR_NULL_PARAMETER, "PassThruConnect: pChannelID is NULL.");

    bool isKLine = IsKLineProtocol(ProtocolID);
    if (!isKLine && ProtocolID != J2534_CAN && ProtocolID != J2534_CAN_PS &&
        ProtocolID != J2534_ISO15765 && ProtocolID != J2534_ISO15765_PS) {
        return FailWith(ERR_INVALID_PROTOCOL_ID, "PassThruConnect: Unsupported protocol (CAN, ISO15765, ISO9141, ISO14230).");
    }

    if (isKLine) {
        if (BaudRate < 1200 || BaudRate > 250000) {
            return FailWith(ERR_INVALID_BAUDRATE, "PassThruConnect: K-Line baud rate out of range.");
        }
    } else if (BaudRate < 10000 || BaudRate > 1000000) {
        return FailWith(ERR_INVALID_BAUDRATE, "PassThruConnect: CAN baud rate out of range.");
    }

    uint8_t bus = 1;
    unsigned long pins = PINS_HS_CAN_6_14;
    unsigned long samplePt = 80;
    if (isKLine) {
        bus = 3;
        pins = PINS_KLINE_7;
        samplePt = 50;
    } else if (ProtocolID == J2534_CAN || ProtocolID == J2534_ISO15765) {
        if (Flags & PHYSICAL_CHANNEL_CAN_MS_PIN) {
            bus = 2;
            pins = PINS_MS_CAN_3_11;
            samplePt = 68;
        }
    } else {
        if (BaudRate == 125000) {
            bus = 2;
            pins = PINS_MS_CAN_3_11;
            samplePt = 68;
        }
    }

    int freeSlot = -1;
    unsigned long newChanId = 0;
    bool busAlreadyOpenSameBaud = false;
    std::string kCfgCmd;
    {
        std::lock_guard<std::mutex> lock(g_chanMutex);
        if (!g_deviceOpen || DeviceID != kValidDeviceId) {
            return FailWith(ERR_INVALID_DEVICE_ID, "PassThruConnect: Device is not open.");
        }
        for (int i = 0; i < kMaxChannels; i++) {
            if (g_channels[i].active && g_channels[i].bus == bus && g_channels[i].baudRate == BaudRate) {
                busAlreadyOpenSameBaud = true;
            }
            if (!g_channels[i].active && freeSlot < 0) {
                freeSlot = i;
            }
        }
        if (freeSlot < 0) {
            return FailWith(ERR_EXCEEDED_LIMIT, "PassThruConnect: Maximum active channels reached.");
        }
        J2534Channel& ch = g_channels[freeSlot];
        ch = J2534Channel();
        ch.active = true;
        ch.channelId = g_nextChannelId++;
        ch.protocolId = ProtocolID;
        ch.connectFlags = Flags;
        ch.bus = bus;
        ch.baudRate = BaudRate;
        ch.j1962Pins = pins;
        ch.bitSamplePoint = samplePt;
        newChanId = ch.channelId;
        if (isKLine) kCfgCmd = FormatKCfgCmd(ch);
    }

    if (!busAlreadyOpenSameBaud) {
        std::ostringstream cmd;
        cmd << "OPEN " << (unsigned)bus << " " << BaudRate << " 0";
        std::string reply;
        if (!SendCommand(cmd.str(), reply, 500) || reply.rfind("OK", 0) != 0) {
            std::lock_guard<std::mutex> lock(g_chanMutex);
            if (g_channels[freeSlot].channelId == newChanId) {
                g_channels[freeSlot] = J2534Channel();
            }
            return FailWith(ERR_FAILED, "Teensy OPEN command failed: " + reply);
        }
    }
    if (isKLine && !kCfgCmd.empty()) {
        std::string kRep;
        SendCommand(kCfgCmd, kRep, 300);
    }

    TraceLogf("PassThruConnect(proto=0x%lX, flags=0x%lX, baud=%lu, bus=%u, shared=%d) -> ch=%lu",
              ProtocolID, Flags, BaudRate, (unsigned)bus, busAlreadyOpenSameBaud ? 1 : 0, newChanId);
    *pChannelID = newChanId;
    return STATUS_NOERROR;
}

long WINAPI PassThruDisconnect(unsigned long ChannelID) {
    uint8_t busToCheck = 0;
    bool closeBus = false;
    std::vector<uint8_t> slotsToDel;

    {
        std::lock_guard<std::mutex> lock(g_chanMutex);
        J2534Channel* ch = FindChannelLocked(ChannelID);
        if (!ch) return FailWith(ERR_INVALID_CHANNEL_ID, "PassThruDisconnect: Invalid ChannelID.");
        busToCheck = ch->bus;

        for (int i = 0; i < kMaxPeriodicSlots; i++) {
            if (g_periodicSlots[i].active && g_periodicSlots[i].channelId == ChannelID) {
                slotsToDel.push_back(g_periodicSlots[i].slot);
                g_periodicSlots[i] = PeriodicSlot();
            }
        }

        *ch = J2534Channel();
        bool busStillUsed = false;
        for (int i = 0; i < kMaxChannels; i++) {
            if (g_channels[i].active && g_channels[i].bus == busToCheck) {
                busStillUsed = true;
                break;
            }
        }
        closeBus = (!busStillUsed && g_deviceOpen);
    }

    for (uint8_t s : slotsToDel) {
        std::string rep;
        SendCommand("PTX_DEL " + std::to_string((unsigned)s), rep, 250);
    }
    if (closeBus) {
        std::string rep;
        SendCommand("CLOSE " + std::to_string((unsigned)busToCheck), rep, 250);
    }

    std::lock_guard<std::mutex> rlk(g_rxMutex);
    g_rxCv.notify_all();
    return STATUS_NOERROR;
}

long WINAPI PassThruReadMsgs(unsigned long ChannelID, PASSTHRU_MSG* pMsg, unsigned long* pNumMsgs, unsigned long Timeout) {
    if (!pMsg || !pNumMsgs) return FailWith(ERR_NULL_PARAMETER, "PassThruReadMsgs: NULL pointer parameter.");
    unsigned long wanted = *pNumMsgs;
    *pNumMsgs = 0;
    if (wanted == 0) return STATUS_NOERROR;

    int chIdx = -1;
    {
        std::lock_guard<std::mutex> lock(g_chanMutex);
        if (!g_deviceOpen) return FailWith(ERR_DEVICE_NOT_CONNECTED, "PassThruReadMsgs: Device closed.");
        for (int i = 0; i < kMaxChannels; i++) {
            if (g_channels[i].active && g_channels[i].channelId == ChannelID) {
                chIdx = i;
                break;
            }
        }
        if (chIdx < 0) return FailWith(ERR_INVALID_CHANNEL_ID, "PassThruReadMsgs: Invalid ChannelID.");
    }

    std::unique_lock<std::mutex> rlk(g_rxMutex);
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(Timeout);
    while (g_channels[chIdx].rxQueue.empty()) {
        if (!g_deviceOpen || !g_channels[chIdx].active) {
            return FailWith(ERR_INVALID_CHANNEL_ID, "PassThruReadMsgs: Channel closed while waiting.");
        }
        if (Timeout == 0) {
            return ERR_BUFFER_EMPTY;
        }
        if (g_rxCv.wait_until(rlk, deadline) == std::cv_status::timeout) {
            if (g_channels[chIdx].rxQueue.empty()) {
                return ERR_TIMEOUT;
            }
            break;
        }
    }

    unsigned long copied = 0;
    while (copied < wanted && !g_channels[chIdx].rxQueue.empty()) {
        pMsg[copied++] = g_channels[chIdx].rxQueue.front();
        g_channels[chIdx].rxQueue.pop_front();
    }
    *pNumMsgs = copied;
    return STATUS_NOERROR;
}

long WINAPI PassThruWriteMsgs(unsigned long ChannelID, PASSTHRU_MSG* pMsg, unsigned long* pNumMsgs, unsigned long Timeout) {
    if (!pMsg || !pNumMsgs) return FailWith(ERR_NULL_PARAMETER, "PassThruWriteMsgs: NULL pointer parameter.");
    unsigned long count = *pNumMsgs;
    *pNumMsgs = 0;
    if (count == 0) return STATUS_NOERROR;

    int chIdx = -1;
    uint8_t bus = 1;
    unsigned long proto = J2534_CAN;
    unsigned long chConnectFlags = 0;
    unsigned long chLoopback = 0;
    unsigned long chIsoBsTx = 0xFFFF;
    unsigned long chIsoStMinTx = 0xFFFF;
    unsigned long chIsoWftMax = 0;
    unsigned long chP4Min = 10;
    std::vector<MsgFilter> chFilters;
    {
        std::lock_guard<std::mutex> lock(g_chanMutex);
        J2534Channel* ch = FindChannelLocked(ChannelID);
        if (!ch) return FailWith(ERR_INVALID_CHANNEL_ID, "PassThruWriteMsgs: Invalid ChannelID.");
        chIdx = (int)(ch - g_channels);
        bus = ch->bus;
        proto = ch->protocolId;
        chConnectFlags = ch->connectFlags;
        chLoopback = ch->loopback;
        chIsoBsTx = ch->isoBsTx;
        chIsoStMinTx = ch->isoStMinTx;
        chIsoWftMax = ch->isoWftMax;
        chP4Min = ch->p4Min;
        chFilters = ch->filters;
    }

    unsigned long sentCount = 0;
    int cmdWaitMs = (Timeout > 50) ? (int)std::min<unsigned long>(Timeout, 2000) : 250;

    for (unsigned long i = 0; i < count; i++) {
        const PASSTHRU_MSG& m = pMsg[i];
        if (IsKLineProtocol(proto)) {
            if (m.DataSize < 1 || m.DataSize > 260) {
                *pNumMsgs = sentCount;
                return FailWith(ERR_INVALID_MSG, "PassThruWriteMsgs: K-Line DataSize must be 1..260.");
            }
            uint8_t wire[265];
            memcpy(wire, m.Data, m.DataSize);
            size_t wireLen = m.DataSize;
            bool noCs = ((chConnectFlags | m.TxFlags) & ISO9141_NO_CHECKSUM) != 0;
            if (!noCs) {
                wire[wireLen] = KLineChecksum(m.Data, m.DataSize);
                wireLen++;
            }
            std::string cmd = "KTX " + std::to_string(wireLen) + " " + FormatHexString(wire, wireLen);
            int kWaitMs = std::max<int>(cmdWaitMs, (int)(wireLen * (chP4Min / 2 + 4) + 500));
            std::string rep;
            if (!SendCommand(cmd, rep, kWaitMs) || rep.rfind("OK", 0) != 0) {
                *pNumMsgs = sentCount;
                return FailWith(ERR_FAILED, "Teensy KTX failed: " + rep);
            }
            sentCount++;
            continue;
        }
        if (m.DataSize < 4 || m.DataSize > 4128) {
            *pNumMsgs = sentCount;
            return FailWith(ERR_INVALID_MSG, "PassThruWriteMsgs: Invalid DataSize.");
        }

        uint32_t txId = ReadBe32(m.Data);
        bool ext = ((m.TxFlags & CAN_29BIT_ID) != 0) ||
                   (((chConnectFlags & CAN_ID_BOTH) == 0) && ((chConnectFlags & CAN_29BIT_ID) != 0));
        uint32_t payloadLen = m.DataSize - 4;

        if (!IsIsoTpProtocol(proto)) {
            uint8_t dlc = (payloadLen > 8) ? 8 : (uint8_t)payloadLen;
            std::string rep;
            if (!SendCommand(FormatCanTxLine(bus, ext, txId, dlc, m.Data + 4), rep, cmdWaitMs) || rep.rfind("OK", 0) != 0) {
                *pNumMsgs = sentCount;
                return FailWith(ERR_FAILED, "Teensy TX failed: " + rep);
            }
            sentCount++;
        } else {
            bool pad = (m.TxFlags & ISO15765_FRAME_PAD) != 0;
            bool extAddrMode = (m.TxFlags & ISO15765_EXT_ADDR) != 0;
            uint8_t txExtAddr = 0;
            const uint8_t* isoPayload = m.Data + 4;
            uint32_t isoLen = payloadLen;
            if (extAddrMode) {
                if (m.DataSize < 5) {
                    *pNumMsgs = sentCount;
                    return FailWith(ERR_INVALID_MSG, "PassThruWriteMsgs: ISO15765_EXT_ADDR requires DataSize >= 5.");
                }
                txExtAddr = m.Data[4];
                isoPayload = m.Data + 5;
                isoLen = m.DataSize - 5;
            }
            if (isoLen == 0) {
                *pNumMsgs = sentCount;
                return FailWith(ERR_INVALID_MSG, "PassThruWriteMsgs: ISO15765 message has empty payload.");
            }

            const uint32_t sfMax = extAddrMode ? 6 : 7;
            if (isoLen <= sfMax) {
                uint8_t frame[8] = {0};
                uint8_t rawDlc = 0;
                if (extAddrMode) {
                    frame[0] = txExtAddr;
                    frame[1] = (uint8_t)(isoLen & 0x0F);
                    memcpy(frame + 2, isoPayload, isoLen);
                    rawDlc = (uint8_t)(2 + isoLen);
                } else {
                    frame[0] = (uint8_t)(isoLen & 0x0F);
                    memcpy(frame + 1, isoPayload, isoLen);
                    rawDlc = (uint8_t)(1 + isoLen);
                }
                uint8_t dlc = pad ? 8 : rawDlc;
                std::string rep;
                if (!SendCommand(FormatCanTxLine(bus, ext, txId, dlc, frame), rep, cmdWaitMs) || rep.rfind("OK", 0) != 0) {
                    *pNumMsgs = sentCount;
                    return FailWith(ERR_FAILED, "ISO15765 SF TX failed: " + rep);
                }
                sentCount++;
            } else {
                {
                    std::lock_guard<std::mutex> rlk(g_rxMutex);
                    g_channels[chIdx].fcQueue.clear();
                }
                uint8_t ff[8] = {0};
                size_t offset = 0;
                if (extAddrMode) {
                    ff[0] = txExtAddr;
                    ff[1] = (uint8_t)(0x10 | ((isoLen >> 8) & 0x0F));
                    ff[2] = (uint8_t)(isoLen & 0xFF);
                    memcpy(ff + 3, isoPayload, 5);
                    offset = 5;
                } else {
                    ff[0] = (uint8_t)(0x10 | ((isoLen >> 8) & 0x0F));
                    ff[1] = (uint8_t)(isoLen & 0xFF);
                    memcpy(ff + 2, isoPayload, 6);
                    offset = 6;
                }
                bool hasFcFilter = false;
                uint32_t fcMaskId = 0, fcPatId = 0;
                uint8_t fcMaskExt = 0, fcPatExt = 0;
                for (const auto& flt : chFilters) {
                    if (flt.type == FLOW_CONTROL_FILTER && flt.flowCtrlId == txId &&
                        flt.hasExtAddr == extAddrMode && (!extAddrMode || flt.flowCtrlExtAddr == txExtAddr)) {
                        hasFcFilter = true;
                        fcMaskId = flt.maskId;
                        fcPatId = flt.patternId;
                        fcMaskExt = flt.maskExtAddr;
                        fcPatExt = flt.patternExtAddr;
                        break;
                    }
                }

                std::string rep;
                if (!SendCommand(FormatCanTxLine(bus, ext, txId, 8, ff), rep, cmdWaitMs) || rep.rfind("OK", 0) != 0) {
                    *pNumMsgs = sentCount;
                    return FailWith(ERR_FAILED, "ISO15765 FF TX failed: " + rep);
                }

                unsigned long wftCount = 0;
                auto waitFc = [&](uint8_t& outBs, uint8_t& outStMin) -> bool {
                    std::unique_lock<std::mutex> rlk(g_rxMutex);
                    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(1000);
                    while (true) {
                        while (!g_channels[chIdx].fcQueue.empty()) {
                            FlowControlEvent ev = g_channels[chIdx].fcQueue.front();
                            g_channels[chIdx].fcQueue.pop_front();
                            if (ev.hasExtAddr != extAddrMode) continue;
                            if (hasFcFilter && ((ev.rxId & fcMaskId) != (fcPatId & fcMaskId) ||
                                (extAddrMode && (ev.extAddr & fcMaskExt) != (fcPatExt & fcMaskExt)))) {
                                continue;
                            }
                            if (ev.fs == 0x00) {
                                outBs = ev.bs;
                                outStMin = ev.stmin;
                                return true;
                            } else if (ev.fs == 0x01) {
                                if (chIsoWftMax > 0 && ++wftCount > chIsoWftMax) {
                                    return false;
                                }
                                deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(1000);
                            } else if (ev.fs == 0x02) {
                                return false;
                            }
                        }
                        if (g_rxCv.wait_until(rlk, deadline) == std::cv_status::timeout) {
                            return false;
                        }
                    }
                };

                uint8_t bs = 0, stmin = 0;
                if (!waitFc(bs, stmin)) {
                    *pNumMsgs = sentCount;
                    return FailWith(ERR_TIMEOUT, "ISO15765 Flow Control timeout/overflow.");
                }
                if (chIsoBsTx != 0xFFFF) bs = (uint8_t)(chIsoBsTx & 0xFF);
                if (chIsoStMinTx != 0xFFFF) stmin = (uint8_t)(chIsoStMinTx & 0xFF);

                uint8_t seq = 1;
                uint8_t blockSent = 0;
                const size_t cfMax = extAddrMode ? 6 : 7;
                while (offset < isoLen) {
                    uint8_t cf[8] = {0};
                    size_t chunk = std::min<size_t>(cfMax, isoLen - offset);
                    uint8_t rawDlc = 0;
                    if (extAddrMode) {
                        cf[0] = txExtAddr;
                        cf[1] = (uint8_t)(0x20 | (seq & 0x0F));
                        memcpy(cf + 2, isoPayload + offset, chunk);
                        rawDlc = (uint8_t)(2 + chunk);
                    } else {
                        cf[0] = (uint8_t)(0x20 | (seq & 0x0F));
                        memcpy(cf + 1, isoPayload + offset, chunk);
                        rawDlc = (uint8_t)(1 + chunk);
                    }
                    offset += chunk;
                    uint8_t dlc = pad ? 8 : rawDlc;
                    if (!SendCommand(FormatCanTxLine(bus, ext, txId, dlc, cf), rep, cmdWaitMs) || rep.rfind("OK", 0) != 0) {
                        *pNumMsgs = sentCount;
                        return FailWith(ERR_FAILED, "ISO15765 CF TX failed: " + rep);
                    }
                    seq = (seq + 1) & 0x0F;
                    blockSent++;
                    if (stmin > 0 && stmin <= 0x7F) {
                        Sleep(stmin);
                    } else if (stmin >= 0xF1 && stmin <= 0xF9) {
                        Sleep(1);
                    }
                    if (bs > 0 && blockSent >= bs && offset < isoLen) {
                        blockSent = 0;
                        if (!waitFc(bs, stmin)) {
                            *pNumMsgs = sentCount;
                            return FailWith(ERR_TIMEOUT, "ISO15765 subsequent Flow Control timeout.");
                        }
                        if (chIsoBsTx != 0xFFFF) bs = (uint8_t)(chIsoBsTx & 0xFF);
                        if (chIsoStMinTx != 0xFFFF) stmin = (uint8_t)(chIsoStMinTx & 0xFF);
                    }
                }
                sentCount++;
            }

            if (chLoopback) {
                PASSTHRU_MSG echoMsg = m;
                echoMsg.RxStatus = TX_MSG_TYPE | TX_INDICATION | (ext ? CAN_29BIT_ID : 0) | (extAddrMode ? ISO15765_EXT_ADDR : 0);
                std::lock_guard<std::mutex> rlk(g_rxMutex);
                PushRxMessageLocked(g_channels[chIdx], echoMsg);
                g_rxCv.notify_all();
            }
        }
    }

    *pNumMsgs = sentCount;
    return STATUS_NOERROR;
}

long WINAPI PassThruStartPeriodicMsg(unsigned long ChannelID, PASSTHRU_MSG* pMsg, unsigned long* pMsgID, unsigned long TimeInterval) {
    if (!pMsg || !pMsgID) return FailWith(ERR_NULL_PARAMETER, "PassThruStartPeriodicMsg: NULL pointer.");
    if (TimeInterval < 5 || TimeInterval > 65535) {
        return FailWith(ERR_INVALID_TIME_INTERVAL, "PassThruStartPeriodicMsg: TimeInterval must be 5..65535 ms.");
    }
    if (pMsg->DataSize < 1 || pMsg->DataSize > 15) {
        return FailWith(ERR_INVALID_MSG, "PassThruStartPeriodicMsg: Invalid DataSize.");
    }

    int freeSlot = -1;
    uint8_t chBus = 1;
    unsigned long chProto = J2534_CAN;
    unsigned long chConnectFlags = 0;
    unsigned long newMsgId = 0;
    {
        std::lock_guard<std::mutex> lock(g_chanMutex);
        J2534Channel* ch = FindChannelLocked(ChannelID);
        if (!ch) return FailWith(ERR_INVALID_CHANNEL_ID, "PassThruStartPeriodicMsg: Invalid ChannelID.");
        if (!IsKLineProtocol(ch->protocolId) && (pMsg->DataSize < 4 || pMsg->DataSize > 12)) {
            return FailWith(ERR_INVALID_MSG, "PassThruStartPeriodicMsg: Invalid CAN DataSize (4..12 bytes).");
        }
        for (int i = 0; i < kMaxPeriodicSlots; i++) {
            if (!g_periodicSlots[i].active) { freeSlot = i; break; }
        }
        if (freeSlot < 0) return FailWith(ERR_EXCEEDED_LIMIT, "PassThruStartPeriodicMsg: No free periodic slots.");

        chBus = ch->bus;
        chProto = ch->protocolId;
        chConnectFlags = ch->connectFlags;
        newMsgId = g_nextPeriodicMsgId++;
        g_periodicSlots[freeSlot].active = true;
        g_periodicSlots[freeSlot].pending = true;
        g_periodicSlots[freeSlot].slot = (uint8_t)freeSlot;
        g_periodicSlots[freeSlot].msgId = newMsgId;
        g_periodicSlots[freeSlot].channelId = ChannelID;
        g_periodicSlots[freeSlot].bus = chBus;
    }

    if (IsKLineProtocol(chProto)) {
        uint8_t wire[16];
        memcpy(wire, pMsg->Data, pMsg->DataSize);
        size_t wireLen = pMsg->DataSize;
        bool noCs = ((chConnectFlags | pMsg->TxFlags) & ISO9141_NO_CHECKSUM) != 0;
        if (!noCs) {
            wire[wireLen] = KLineChecksum(pMsg->Data, pMsg->DataSize);
            wireLen++;
        }
        std::string cmd = "KPTX_ADD " + std::to_string(freeSlot) + " " + std::to_string(TimeInterval) + " " +
                          std::to_string(wireLen) + " " + FormatHexString(wire, wireLen);
        std::string rep;
        if (!SendCommand(cmd, rep, 400) || rep.rfind("OK", 0) != 0) {
            std::lock_guard<std::mutex> lock(g_chanMutex);
            if (g_periodicSlots[freeSlot].msgId == newMsgId) g_periodicSlots[freeSlot] = PeriodicSlot();
            return FailWith(ERR_FAILED, "Teensy KPTX_ADD failed: " + rep);
        }
        {
            std::lock_guard<std::mutex> lock(g_chanMutex);
            if (g_periodicSlots[freeSlot].msgId == newMsgId) g_periodicSlots[freeSlot].pending = false;
        }
        *pMsgID = newMsgId;
        return STATUS_NOERROR;
    }

    uint32_t canId = ReadBe32(pMsg->Data);

    bool ext = ((pMsg->TxFlags & CAN_29BIT_ID) != 0) ||
               (((chConnectFlags & CAN_ID_BOTH) == 0) && ((chConnectFlags & CAN_29BIT_ID) != 0));

    uint8_t rawBytes[8] = {0};
    uint8_t dlc = 0;
    if (IsIsoTpProtocol(chProto)) {
        bool pad = (pMsg->TxFlags & ISO15765_FRAME_PAD) != 0;
        bool extAddrMode = (pMsg->TxFlags & ISO15765_EXT_ADDR) != 0;
        if (extAddrMode) {
            if (pMsg->DataSize < 6 || pMsg->DataSize > 11) {
                std::lock_guard<std::mutex> lock(g_chanMutex);
                if (g_periodicSlots[freeSlot].msgId == newMsgId) g_periodicSlots[freeSlot] = PeriodicSlot();
                return FailWith(ERR_INVALID_MSG, "PassThruStartPeriodicMsg: ISO15765_EXT_ADDR requires DataSize 6..11.");
            }
            uint8_t isoLen = (uint8_t)(pMsg->DataSize - 5);
            rawBytes[0] = pMsg->Data[4];
            rawBytes[1] = isoLen & 0x0F;
            memcpy(rawBytes + 2, pMsg->Data + 5, isoLen);
            dlc = pad ? 8 : (uint8_t)(2 + isoLen);
        } else {
            if (pMsg->DataSize < 5 || pMsg->DataSize > 11) {
                std::lock_guard<std::mutex> lock(g_chanMutex);
                if (g_periodicSlots[freeSlot].msgId == newMsgId) g_periodicSlots[freeSlot] = PeriodicSlot();
                return FailWith(ERR_INVALID_MSG, "PassThruStartPeriodicMsg: ISO15765 SF requires DataSize 5..11.");
            }
            uint8_t isoLen = (uint8_t)(pMsg->DataSize - 4);
            rawBytes[0] = isoLen & 0x0F;
            memcpy(rawBytes + 1, pMsg->Data + 4, isoLen);
            dlc = pad ? 8 : (uint8_t)(1 + isoLen);
        }
    } else {
        dlc = (uint8_t)(pMsg->DataSize - 4);
        if (dlc > 8) dlc = 8;
        if (dlc > 0) memcpy(rawBytes, pMsg->Data + 4, dlc);
    }

    char hexBuf[32] = {0};
    if (dlc == 0) {
        strcpy(hexBuf, "-");
    } else {
        for (uint8_t b = 0; b < dlc; b++) {
            sprintf(hexBuf + b * 2, "%02X", rawBytes[b]);
        }
    }

    char cmd[128];
    sprintf(cmd, "PTX_ADD %d %u %d %X %lu %u %s",
            freeSlot, (unsigned)chBus, ext ? 1 : 0, (unsigned)canId, TimeInterval, (unsigned)dlc, hexBuf);

    std::string rep;
    if (!SendCommand(cmd, rep, 400) || rep.rfind("OK", 0) != 0) {
        std::lock_guard<std::mutex> lock(g_chanMutex);
        if (g_periodicSlots[freeSlot].msgId == newMsgId) {
            g_periodicSlots[freeSlot] = PeriodicSlot();
        }
        return FailWith(ERR_FAILED, "Teensy PTX_ADD failed: " + rep);
    }

    {
        std::lock_guard<std::mutex> lock(g_chanMutex);
        if (g_periodicSlots[freeSlot].msgId == newMsgId) {
            g_periodicSlots[freeSlot].pending = false;
        }
    }
    *pMsgID = newMsgId;
    return STATUS_NOERROR;
}

long WINAPI PassThruStopPeriodicMsg(unsigned long ChannelID, unsigned long MsgID) {
    int foundSlot = -1;
    {
        std::lock_guard<std::mutex> lock(g_chanMutex);
        if (!FindChannelLocked(ChannelID)) return FailWith(ERR_INVALID_CHANNEL_ID, "PassThruStopPeriodicMsg: Invalid ChannelID.");
        for (int i = 0; i < kMaxPeriodicSlots; i++) {
            if (g_periodicSlots[i].active && g_periodicSlots[i].channelId == ChannelID && g_periodicSlots[i].msgId == MsgID) {
                foundSlot = (int)g_periodicSlots[i].slot;
                g_periodicSlots[i] = PeriodicSlot();
                break;
            }
        }
    }
    if (foundSlot < 0) return FailWith(ERR_INVALID_MSG_ID, "PassThruStopPeriodicMsg: MsgID not found.");

    std::string rep;
    SendCommand("PTX_DEL " + std::to_string(foundSlot), rep, 300);
    return STATUS_NOERROR;
}

long WINAPI PassThruStartMsgFilter(unsigned long ChannelID, unsigned long FilterType, PASSTHRU_MSG* pMaskMsg,
                                   PASSTHRU_MSG* pPatternMsg, PASSTHRU_MSG* pFlowControlMsg, unsigned long* pFilterID) {
    if (!pMaskMsg || !pPatternMsg || !pFilterID) {
        return FailWith(ERR_NULL_PARAMETER, "PassThruStartMsgFilter: Required parameter is NULL.");
    }
    if (FilterType != PASS_FILTER && FilterType != BLOCK_FILTER && FilterType != FLOW_CONTROL_FILTER) {
        return FailWith(ERR_INVALID_FLAGS, "PassThruStartMsgFilter: Invalid FilterType.");
    }
    if (FilterType == FLOW_CONTROL_FILTER && !pFlowControlMsg) {
        return FailWith(ERR_NULL_PARAMETER, "PassThruStartMsgFilter: pFlowControlMsg required for FLOW_CONTROL_FILTER.");
    }

    std::lock_guard<std::mutex> lock(g_chanMutex);
    J2534Channel* ch = FindChannelLocked(ChannelID);
    if (!ch) return FailWith(ERR_INVALID_CHANNEL_ID, "PassThruStartMsgFilter: Invalid ChannelID.");
    if (ch->filters.size() >= 128) return FailWith(ERR_EXCEEDED_LIMIT, "PassThruStartMsgFilter: Filter limit reached.");

    if (IsKLineProtocol(ch->protocolId)) {
        if (FilterType == FLOW_CONTROL_FILTER) {
            return FailWith(ERR_INVALID_FLAGS, "PassThruStartMsgFilter: FLOW_CONTROL_FILTER not valid on K-Line.");
        }
        if (pMaskMsg->DataSize < 1 || pMaskMsg->DataSize > 12 || pPatternMsg->DataSize < 1 || pPatternMsg->DataSize > 12) {
            return FailWith(ERR_INVALID_MSG, "PassThruStartMsgFilter: K-Line Mask/Pattern DataSize must be 1..12.");
        }
        MsgFilter f;
        f.id = ch->nextFilterId++;
        f.type = FilterType;
        f.txFlags = pPatternMsg->TxFlags | pMaskMsg->TxFlags;
        f.rawLen = (uint8_t)std::min<unsigned long>(pMaskMsg->DataSize, pPatternMsg->DataSize);
        memcpy(f.rawMask, pMaskMsg->Data, f.rawLen);
        memcpy(f.rawPattern, pPatternMsg->Data, f.rawLen);
        TraceLogf("PassThruStartMsgFilter(K-Line ch=%lu, type=%lu, rawLen=%u)", ChannelID, FilterType, (unsigned)f.rawLen);
        ch->filters.push_back(f);
        *pFilterID = f.id;
        return STATUS_NOERROR;
    }

    if (pMaskMsg->DataSize < 4 || pPatternMsg->DataSize < 4 || (pFlowControlMsg && pFlowControlMsg->DataSize < 4)) {
        return FailWith(ERR_INVALID_MSG, "PassThruStartMsgFilter: Mask/Pattern DataSize must be >= 4.");
    }

    MsgFilter f;
    f.id = ch->nextFilterId++;
    f.type = FilterType;
    f.maskId = ReadBe32(pMaskMsg->Data);
    f.patternId = ReadBe32(pPatternMsg->Data);
    f.txFlags = pPatternMsg->TxFlags | pMaskMsg->TxFlags;
    if (pFlowControlMsg) {
        f.flowCtrlId = ReadBe32(pFlowControlMsg->Data);
        f.txFlags |= (pFlowControlMsg->TxFlags & (CAN_29BIT_ID | ISO15765_EXT_ADDR));
    }
    if ((f.txFlags & ISO15765_EXT_ADDR) != 0 && pMaskMsg->DataSize >= 5 && pPatternMsg->DataSize >= 5) {
        f.hasExtAddr = true;
        f.maskExtAddr = pMaskMsg->Data[4];
        f.patternExtAddr = pPatternMsg->Data[4];
        if (pFlowControlMsg && pFlowControlMsg->DataSize >= 5) {
            f.flowCtrlExtAddr = pFlowControlMsg->Data[4];
        }
    }

    TraceLogf("PassThruStartMsgFilter(ch=%lu, type=%lu, pat=0x%X, mask=0x%X, fc=0x%X, extAddr=%d[0x%02X])",
              ChannelID, FilterType, (unsigned)f.patternId, (unsigned)f.maskId,
              (unsigned)f.flowCtrlId, f.hasExtAddr ? 1 : 0, (unsigned)f.patternExtAddr);
    ch->filters.push_back(f);
    *pFilterID = f.id;
    return STATUS_NOERROR;
}

long WINAPI PassThruStopMsgFilter(unsigned long ChannelID, unsigned long FilterID) {
    std::lock_guard<std::mutex> lock(g_chanMutex);
    J2534Channel* ch = FindChannelLocked(ChannelID);
    if (!ch) return FailWith(ERR_INVALID_CHANNEL_ID, "PassThruStopMsgFilter: Invalid ChannelID.");

    for (size_t i = 0; i < ch->filters.size(); i++) {
        if (ch->filters[i].id == FilterID) {
            ch->filters.erase(ch->filters.begin() + (ptrdiff_t)i);
            return STATUS_NOERROR;
        }
    }
    return FailWith(ERR_INVALID_FILTER_ID, "PassThruStopMsgFilter: FilterID not found.");
}

long WINAPI PassThruSetProgrammingVoltage(unsigned long DeviceID, unsigned long PinNumber, unsigned long Voltage) {
    (void)PinNumber;
    std::lock_guard<std::mutex> lock(g_chanMutex);
    if (!g_deviceOpen || DeviceID != kValidDeviceId) return FailWith(ERR_INVALID_DEVICE_ID, "Invalid DeviceID.");
    if (Voltage == VOLTAGE_OFF_VALUE || Voltage == 0) return STATUS_NOERROR;
    return FailWith(ERR_NOT_SUPPORTED, "Teensy 4.0 adapter does not supply J1962 programming voltage.");
}

long WINAPI PassThruReadVersion(unsigned long DeviceID, char* pFirmwareVersion, char* pDllVersion, char* pApiVersion) {
    if (!pFirmwareVersion || !pDllVersion || !pApiVersion) {
        return FailWith(ERR_NULL_PARAMETER, "PassThruReadVersion: NULL string buffer.");
    }
    std::lock_guard<std::mutex> lock(g_chanMutex);
    if (!g_deviceOpen || DeviceID != kValidDeviceId) return FailWith(ERR_INVALID_DEVICE_ID, "Invalid DeviceID.");

    strcpy(pFirmwareVersion, "Teensy4.0-CAN-KLine-1.30");
    strcpy(pDllVersion, "1.30.00");
    strcpy(pApiVersion, "04.04");
    return STATUS_NOERROR;
}

long WINAPI PassThruGetLastError(char* pErrorDescription) {
    if (!pErrorDescription) return ERR_NULL_PARAMETER;
    std::lock_guard<std::mutex> lk(g_errMutex);
    strncpy(pErrorDescription, g_lastError.c_str(), 79);
    pErrorDescription[79] = '\0';
    return STATUS_NOERROR;
}

long WINAPI PassThruIoctl(unsigned long HandleID, unsigned long IoctlID, void* pInput, void* pOutput) {
    if (IoctlID == READ_VBATT) {
        if (!pOutput) return FailWith(ERR_NULL_PARAMETER, "READ_VBATT: pOutput is NULL.");
        {
            std::lock_guard<std::mutex> lock(g_chanMutex);
            if (!g_deviceOpen) return FailWith(ERR_DEVICE_NOT_CONNECTED, "READ_VBATT: Device not open.");
            if (HandleID != kValidDeviceId && !FindChannelLocked(HandleID)) {
                return FailWith(ERR_INVALID_DEVICE_ID, "READ_VBATT: Invalid HandleID.");
            }
        }
        std::string rep;
        unsigned long mv = 0;
        if (SendCommand("VBATT", rep, 300) && sscanf(rep.c_str(), "OK VBATT %lu", &mv) == 1) {
            if (mv == 0 && g_vbattOverrideMv > 0 && !IsVolvoDiagServerHost()) {
                mv = g_vbattOverrideMv;
            }
            *(unsigned long*)pOutput = mv;
            TraceLogf("PassThruIoctl(READ_VBATT) -> %lu mV", mv);
            return STATUS_NOERROR;
        }
        *(unsigned long*)pOutput = 0;
        return STATUS_NOERROR;
    }

    if (IoctlID == READ_PROG_VOLTAGE) {
        if (!pOutput) return FailWith(ERR_NULL_PARAMETER, "READ_PROG_VOLTAGE: pOutput is NULL.");
        *(unsigned long*)pOutput = 0;
        return STATUS_NOERROR;
    }

    if (IoctlID == FIVE_BAUD_INIT) {
        if (!pInput || !pOutput) return FailWith(ERR_NULL_PARAMETER, "FIVE_BAUD_INIT: NULL pointer.");
        SBYTE_ARRAY* inArr = (SBYTE_ARRAY*)pInput;
        SBYTE_ARRAY* outArr = (SBYTE_ARRAY*)pOutput;
        if (!inArr->BytePtr || inArr->NumOfBytes < 1 || !outArr->BytePtr || outArr->NumOfBytes < 2) {
            return FailWith(ERR_INVALID_MSG, "FIVE_BAUD_INIT: Invalid SBYTE_ARRAY sizes.");
        }
        unsigned long kOnly = 0, mod = 0, w1 = 300, w2 = 20, w3 = 20, w4 = 50;
        {
            std::lock_guard<std::mutex> lock(g_chanMutex);
            J2534Channel* ch = FindChannelLocked(HandleID);
            if (!ch) return FailWith(ERR_INVALID_CHANNEL_ID, "FIVE_BAUD_INIT: Invalid ChannelID.");
            if (!IsKLineProtocol(ch->protocolId)) return FailWith(ERR_NOT_SUPPORTED, "FIVE_BAUD_INIT: Not a K-Line channel.");
            kOnly = (ch->connectFlags & ISO9141_K_LINE_ONLY) ? 1UL : 0UL;
            mod = ch->fiveBaudMod;
            w1 = ch->w1; w2 = ch->w2; w3 = ch->w3; w4 = ch->w4;
        }
        char cmd[128];
        sprintf(cmd, "K5BAUD %02X %lu %lu %lu %lu %lu %lu",
                (unsigned)inArr->BytePtr[0], kOnly, mod, w1, w2, w3, w4);
        std::string rep;
        if (!SendCommand(cmd, rep, 4500)) {
            return FailWith(ERR_TIMEOUT, "FIVE_BAUD_INIT: Serial timeout.");
        }
        unsigned kw1 = 0, kw2 = 0;
        if (sscanf(rep.c_str(), "OK K5BAUD %x %x", &kw1, &kw2) != 2) {
            return FailWith(ERR_TIMEOUT, "FIVE_BAUD_INIT failed: " + rep);
        }
        outArr->BytePtr[0] = (unsigned char)(kw1 & 0xFF);
        outArr->BytePtr[1] = (unsigned char)(kw2 & 0xFF);
        outArr->NumOfBytes = 2;
        TraceLogf("FIVE_BAUD_INIT(addr=0x%02X) -> KW=%02X %02X", (unsigned)inArr->BytePtr[0], kw1, kw2);
        return STATUS_NOERROR;
    }

    if (IoctlID == FAST_INIT) {
        if (!pInput || !pOutput) return FailWith(ERR_NULL_PARAMETER, "FAST_INIT: NULL pointer.");
        PASSTHRU_MSG* tx = (PASSTHRU_MSG*)pInput;
        PASSTHRU_MSG* rx = (PASSTHRU_MSG*)pOutput;
        if (tx->DataSize < 1 || tx->DataSize > 260) {
            return FailWith(ERR_INVALID_MSG, "FAST_INIT: DataSize must be 1..260.");
        }
        int chIdx = -1;
        unsigned long chConnectFlags = 0, kOnly = 0, tinil = 25, twup = 50, p2Max = 100;
        {
            std::lock_guard<std::mutex> lock(g_chanMutex);
            J2534Channel* ch = FindChannelLocked(HandleID);
            if (!ch) return FailWith(ERR_INVALID_CHANNEL_ID, "FAST_INIT: Invalid ChannelID.");
            if (!IsKLineProtocol(ch->protocolId)) return FailWith(ERR_NOT_SUPPORTED, "FAST_INIT: Not a K-Line channel.");
            chIdx = (int)(ch - g_channels);
            chConnectFlags = ch->connectFlags;
            kOnly = (ch->connectFlags & ISO9141_K_LINE_ONLY) ? 1UL : 0UL;
            tinil = ch->tinil;
            twup = ch->twup;
            p2Max = ch->p2Max;
            std::lock_guard<std::mutex> rlk(g_rxMutex);
            ch->rxQueue.clear();
        }
        uint8_t wire[265];
        memcpy(wire, tx->Data, tx->DataSize);
        size_t wireLen = tx->DataSize;
        bool noCs = ((chConnectFlags | tx->TxFlags) & ISO9141_NO_CHECKSUM) != 0;
        if (!noCs) {
            wire[wireLen] = KLineChecksum(tx->Data, tx->DataSize);
            wireLen++;
        }
        std::ostringstream oss;
        oss << "KFAST " << kOnly << " " << tinil << " " << twup << " " << wireLen << " " << FormatHexString(wire, wireLen);
        std::string rep;
        if (!SendCommand(oss.str(), rep, 1500) || rep.rfind("OK", 0) != 0) {
            return FailWith(ERR_FAILED, "FAST_INIT failed: " + rep);
        }

        unsigned long waitMs = std::max<unsigned long>(500, p2Max / 2 + 400);
        std::unique_lock<std::mutex> rlk(g_rxMutex);
        auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(waitMs);
        while (true) {
            for (auto it = g_channels[chIdx].rxQueue.begin(); it != g_channels[chIdx].rxQueue.end(); ++it) {
                if ((it->RxStatus & TX_MSG_TYPE) == 0) {
                    *rx = *it;
                    g_channels[chIdx].rxQueue.erase(it);
                    TraceLogf("FAST_INIT -> RX %lu bytes", rx->DataSize);
                    return STATUS_NOERROR;
                }
            }
            if (!g_deviceOpen || !g_channels[chIdx].active) {
                return FailWith(ERR_INVALID_CHANNEL_ID, "FAST_INIT: Channel closed.");
            }
            if (g_rxCv.wait_until(rlk, deadline) == std::cv_status::timeout) {
                return FailWith(ERR_TIMEOUT, "FAST_INIT: No ECU response.");
            }
        }
    }

    if (IoctlID == GET_CONFIG || IoctlID == SET_CONFIG) {
        if (!pInput) return FailWith(ERR_NULL_PARAMETER, "GET/SET_CONFIG: pInput is NULL.");
        SCONFIG_LIST* list = (SCONFIG_LIST*)pInput;
        if (list->NumOfParams > 0 && !list->ConfigPtr) {
            return FailWith(ERR_NULL_PARAMETER, "GET/SET_CONFIG: ConfigPtr is NULL.");
        }

        if (IoctlID == GET_CONFIG) {
            std::lock_guard<std::mutex> lock(g_chanMutex);
            J2534Channel* ch = FindChannelLocked(HandleID);
            if (!ch) return FailWith(ERR_INVALID_CHANNEL_ID, "GET_CONFIG: Invalid ChannelID.");
            for (unsigned long i = 0; i < list->NumOfParams; i++) {
                SCONFIG& p = list->ConfigPtr[i];
                if (p.Parameter == CFG_DATA_RATE) p.Value = ch->baudRate;
                else if (p.Parameter == CFG_LOOPBACK) p.Value = ch->loopback;
                else if (p.Parameter == CFG_BIT_SAMPLE_POINT) p.Value = ch->bitSamplePoint;
                else if (p.Parameter == CFG_SYNC_JUMP_WIDTH) p.Value = ch->syncJumpWidth;
                else if (p.Parameter == CFG_ISO15765_BS) p.Value = ch->isoBs;
                else if (p.Parameter == CFG_ISO15765_STMIN) p.Value = ch->isoStMin;
                else if (p.Parameter == CFG_BS_TX) p.Value = ch->isoBsTx;
                else if (p.Parameter == CFG_STMIN_TX) p.Value = ch->isoStMinTx;
                else if (p.Parameter == CFG_ISO15765_WFT_MAX) p.Value = ch->isoWftMax;
                else if (p.Parameter == CFG_CAN_MIXED_FORMAT) p.Value = ch->canMixedFormat;
                else if (p.Parameter == CFG_J1962_PINS) p.Value = ch->j1962Pins;
                else if (p.Parameter == CFG_HS_CAN_TERMINATION) p.Value = 0;
                else if (p.Parameter == CFG_P1_MIN) p.Value = ch->p1Min;
                else if (p.Parameter == CFG_P1_MAX) p.Value = ch->p1Max;
                else if (p.Parameter == CFG_P2_MIN) p.Value = ch->p2Min;
                else if (p.Parameter == CFG_P2_MAX) p.Value = ch->p2Max;
                else if (p.Parameter == CFG_P3_MIN) p.Value = ch->p3Min;
                else if (p.Parameter == CFG_P3_MAX) p.Value = ch->p3Max;
                else if (p.Parameter == CFG_P4_MIN) p.Value = ch->p4Min;
                else if (p.Parameter == CFG_P4_MAX) p.Value = ch->p4Max;
                else if (p.Parameter == CFG_W0) p.Value = ch->w0;
                else if (p.Parameter == CFG_W1) p.Value = ch->w1;
                else if (p.Parameter == CFG_W2) p.Value = ch->w2;
                else if (p.Parameter == CFG_W3) p.Value = ch->w3;
                else if (p.Parameter == CFG_W4) p.Value = ch->w4;
                else if (p.Parameter == CFG_W5) p.Value = ch->w5;
                else if (p.Parameter == CFG_TIDLE) p.Value = ch->tidle;
                else if (p.Parameter == CFG_TINIL) p.Value = ch->tinil;
                else if (p.Parameter == CFG_TWUP) p.Value = ch->twup;
                else if (p.Parameter == CFG_PARITY) p.Value = ch->parity;
                else if (p.Parameter == CFG_DATA_BITS) p.Value = ch->dataBits;
                else if (p.Parameter == CFG_FIVE_BAUD_MOD) p.Value = ch->fiveBaudMod;
                else if (p.Parameter == CFG_T1_MAX) p.Value = ch->t1Max;
                else if (p.Parameter == CFG_T2_MAX) p.Value = ch->t2Max;
                else if (p.Parameter == CFG_T4_MAX) p.Value = ch->t4Max;
                else if (p.Parameter == CFG_T5_MAX) p.Value = ch->t5Max;
                else p.Value = 0;
            }
            return STATUS_NOERROR;
        }

        // SET_CONFIG
        bool needReopen = false;
        bool needLoop = false;
        bool needKCfg = false;
        uint8_t newBus = 1;
        unsigned long newBaud = 500000;
        unsigned long newLoop = 0;
        std::string kCfgCmd;
        {
            std::lock_guard<std::mutex> lock(g_chanMutex);
            J2534Channel* ch = FindChannelLocked(HandleID);
            if (!ch) return FailWith(ERR_INVALID_CHANNEL_ID, "SET_CONFIG: Invalid ChannelID.");

            uint8_t tmpBus = ch->bus;
            unsigned long tmpBaud = ch->baudRate;
            unsigned long tmpLoop = ch->loopback;
            unsigned long tmpPins = ch->j1962Pins;
            unsigned long tmpSample = ch->bitSamplePoint;
            unsigned long tmpSjw = ch->syncJumpWidth;
            unsigned long tmpBs = ch->isoBs;
            unsigned long tmpSt = ch->isoStMin;
            unsigned long tmpBsTx = ch->isoBsTx;
            unsigned long tmpStTx = ch->isoStMinTx;
            unsigned long tmpWftMax = ch->isoWftMax;
            unsigned long tmpMixed = ch->canMixedFormat;
            bool isK = IsKLineProtocol(ch->protocolId);

            for (unsigned long i = 0; i < list->NumOfParams; i++) {
                const SCONFIG& p = list->ConfigPtr[i];
                if (p.Parameter == CFG_J1962_PINS) {
                    if (isK && IsKLinePinValue(p.Value)) {
                        tmpPins = p.Value;
                    } else if (!isK && IsMsCanPinValue(p.Value)) {
                        if (tmpBus != 2) needReopen = true;
                        tmpBus = 2;
                        tmpPins = p.Value;
                    } else if (!isK && IsHsCanPinValue(p.Value)) {
                        if (tmpBus != 1) needReopen = true;
                        tmpBus = 1;
                        tmpPins = p.Value;
                    } else {
                        return FailWith(ERR_PIN_INVALID, "Unsupported J1962 pin pair.");
                    }
                } else if (p.Parameter == CFG_DATA_RATE) {
                    if (isK) {
                        if (p.Value < 1200 || p.Value > 250000) return FailWith(ERR_INVALID_IOCTL_VALUE, "Invalid K-Line DATA_RATE.");
                    } else if (p.Value < 10000 || p.Value > 1000000) {
                        return FailWith(ERR_INVALID_IOCTL_VALUE, "Invalid DATA_RATE.");
                    }
                    if (tmpBaud != p.Value) needReopen = true;
                    tmpBaud = p.Value;
                } else if (p.Parameter == CFG_LOOPBACK) {
                    unsigned long nv = p.Value ? 1 : 0;
                    if (tmpLoop != nv) needLoop = true;
                    tmpLoop = nv;
                } else if (p.Parameter == CFG_BIT_SAMPLE_POINT) {
                    tmpSample = p.Value;
                } else if (p.Parameter == CFG_SYNC_JUMP_WIDTH) {
                    tmpSjw = p.Value;
                } else if (p.Parameter == CFG_ISO15765_BS) {
                    tmpBs = p.Value;
                } else if (p.Parameter == CFG_ISO15765_STMIN) {
                    tmpSt = p.Value;
                } else if (p.Parameter == CFG_BS_TX) {
                    tmpBsTx = p.Value;
                } else if (p.Parameter == CFG_STMIN_TX) {
                    tmpStTx = p.Value;
                } else if (p.Parameter == CFG_ISO15765_WFT_MAX) {
                    tmpWftMax = p.Value;
                } else if (p.Parameter == CFG_CAN_MIXED_FORMAT) {
                    tmpMixed = p.Value;
                } else if (p.Parameter == CFG_P1_MIN) { ch->p1Min = p.Value;
                } else if (p.Parameter == CFG_P1_MAX) { ch->p1Max = p.Value; needKCfg = true;
                } else if (p.Parameter == CFG_P2_MIN) { ch->p2Min = p.Value;
                } else if (p.Parameter == CFG_P2_MAX) { ch->p2Max = p.Value;
                } else if (p.Parameter == CFG_P3_MIN) { ch->p3Min = p.Value;
                } else if (p.Parameter == CFG_P3_MAX) { ch->p3Max = p.Value;
                } else if (p.Parameter == CFG_P4_MIN) { ch->p4Min = p.Value; needKCfg = true;
                } else if (p.Parameter == CFG_P4_MAX) { ch->p4Max = p.Value;
                } else if (p.Parameter == CFG_W0) { ch->w0 = p.Value;
                } else if (p.Parameter == CFG_W1) { ch->w1 = p.Value;
                } else if (p.Parameter == CFG_W2) { ch->w2 = p.Value;
                } else if (p.Parameter == CFG_W3) { ch->w3 = p.Value;
                } else if (p.Parameter == CFG_W4) { ch->w4 = p.Value;
                } else if (p.Parameter == CFG_W5) { ch->w5 = p.Value;
                } else if (p.Parameter == CFG_TIDLE) { ch->tidle = p.Value;
                } else if (p.Parameter == CFG_TINIL) { ch->tinil = p.Value;
                } else if (p.Parameter == CFG_TWUP) { ch->twup = p.Value;
                } else if (p.Parameter == CFG_PARITY) {
                    if (p.Value <= 2) { ch->parity = p.Value; needKCfg = true; }
                } else if (p.Parameter == CFG_DATA_BITS) {
                    if (p.Value == 7 || p.Value == 8) { ch->dataBits = p.Value; needKCfg = true; }
                } else if (p.Parameter == CFG_FIVE_BAUD_MOD) { ch->fiveBaudMod = p.Value;
                } else if (p.Parameter == CFG_T1_MAX) { ch->t1Max = p.Value;
                } else if (p.Parameter == CFG_T2_MAX) { ch->t2Max = p.Value;
                } else if (p.Parameter == CFG_T4_MAX) { ch->t4Max = p.Value;
                } else if (p.Parameter == CFG_T5_MAX) { ch->t5Max = p.Value;
                } else if (p.Parameter == CFG_HS_CAN_TERMINATION) {
                    // Fixed board termination; accept parameter cleanly for OEM compatibility
                }
            }

            ch->bus = tmpBus;
            ch->baudRate = tmpBaud;
            ch->loopback = tmpLoop;
            ch->j1962Pins = tmpPins;
            ch->bitSamplePoint = tmpSample;
            ch->syncJumpWidth = tmpSjw;
            ch->isoBs = tmpBs;
            ch->isoStMin = tmpSt;
            ch->isoBsTx = tmpBsTx;
            ch->isoStMinTx = tmpStTx;
            ch->isoWftMax = tmpWftMax;
            ch->canMixedFormat = tmpMixed;

            newBus = tmpBus;
            newBaud = tmpBaud;
            newLoop = tmpLoop;
            if (isK && (needKCfg || needReopen)) {
                kCfgCmd = FormatKCfgCmd(*ch);
            }
        }

        TraceLogf("PassThruIoctl(SET_CONFIG ch=%lu -> bus=%u baud=%lu loop=%lu reopen=%d kcfg=%d)",
                  HandleID, (unsigned)newBus, newBaud, newLoop, needReopen ? 1 : 0, needKCfg ? 1 : 0);
        std::string rep;
        if (needReopen) {
            std::ostringstream cmd;
            cmd << "OPEN " << (unsigned)newBus << " " << newBaud << " " << newLoop;
            if (!SendCommand(cmd.str(), rep, 400) || rep.rfind("OK", 0) != 0) {
                return FailWith(ERR_FAILED, "Teensy bus switch/reopen failed: " + rep);
            }
        } else if (needLoop) {
            std::ostringstream cmd;
            cmd << "LOOP " << (unsigned)newBus << " " << newLoop;
            if (!SendCommand(cmd.str(), rep, 300) || rep.rfind("OK", 0) != 0) {
                return FailWith(ERR_FAILED, "Teensy LOOP command failed: " + rep);
            }
        }
        if (!kCfgCmd.empty()) {
            SendCommand(kCfgCmd, rep, 300);
        }
        return STATUS_NOERROR;
    }

    if (IoctlID == CLEAR_RX_BUFFER) {
        uint8_t chBus = 1;
        {
            std::lock_guard<std::mutex> lock(g_chanMutex);
            J2534Channel* ch = FindChannelLocked(HandleID);
            if (!ch) return FailWith(ERR_INVALID_CHANNEL_ID, "CLEAR_RX_BUFFER: Invalid ChannelID.");
            chBus = ch->bus;
            {
                std::lock_guard<std::mutex> rlk(g_rxMutex);
                ch->rxQueue.clear();
                ch->fcQueue.clear();
            }
            for (auto& st : ch->isoRxStates) st.active = false;
        }
        std::string rep;
        SendCommand("CLEAR " + std::to_string((unsigned)chBus), rep, 250);
        return STATUS_NOERROR;
    }

    if (IoctlID == CLEAR_TX_BUFFER) {
        std::lock_guard<std::mutex> lock(g_chanMutex);
        if (!FindChannelLocked(HandleID)) return FailWith(ERR_INVALID_CHANNEL_ID, "CLEAR_TX_BUFFER: Invalid ChannelID.");
        return STATUS_NOERROR;
    }

    if (IoctlID == CLEAR_MSG_FILTERS) {
        std::lock_guard<std::mutex> lock(g_chanMutex);
        J2534Channel* ch = FindChannelLocked(HandleID);
        if (!ch) return FailWith(ERR_INVALID_CHANNEL_ID, "CLEAR_MSG_FILTERS: Invalid ChannelID.");
        ch->filters.clear();
        return STATUS_NOERROR;
    }

    if (IoctlID == CLEAR_PERIODIC_MSGS) {
        std::vector<uint8_t> slots;
        {
            std::lock_guard<std::mutex> lock(g_chanMutex);
            if (!FindChannelLocked(HandleID)) return FailWith(ERR_INVALID_CHANNEL_ID, "CLEAR_PERIODIC_MSGS: Invalid ChannelID.");
            for (int i = 0; i < kMaxPeriodicSlots; i++) {
                if (g_periodicSlots[i].active && g_periodicSlots[i].channelId == HandleID) {
                    slots.push_back(g_periodicSlots[i].slot);
                    g_periodicSlots[i] = PeriodicSlot();
                }
            }
        }
        for (uint8_t s : slots) {
            std::string rep;
            SendCommand("PTX_DEL " + std::to_string((unsigned)s), rep, 250);
        }
        return STATUS_NOERROR;
    }

    if (IoctlID == CLEAR_FUNCT_MSG_LOOKUP_TABLE) {
        std::lock_guard<std::mutex> lock(g_chanMutex);
        if (!FindChannelLocked(HandleID)) return FailWith(ERR_INVALID_CHANNEL_ID, "CLEAR_FUNCT_MSG_LOOKUP_TABLE: Invalid ChannelID.");
        return STATUS_NOERROR;
    }

    if (IoctlID == ADD_TO_FUNCT_MSG_LOOKUP_TABLE || IoctlID == DELETE_FROM_FUNCT_MSG_LOOKUP_TABLE) {
        if (!pInput) return FailWith(ERR_NULL_PARAMETER, "FUNCT_MSG_LOOKUP_TABLE: pInput is NULL.");
        SBYTE_ARRAY* arr = (SBYTE_ARRAY*)pInput;
        if (arr->NumOfBytes > 0 && !arr->BytePtr) {
            return FailWith(ERR_NULL_PARAMETER, "FUNCT_MSG_LOOKUP_TABLE: BytePtr is NULL.");
        }
        std::lock_guard<std::mutex> lock(g_chanMutex);
        if (!FindChannelLocked(HandleID)) return FailWith(ERR_INVALID_CHANNEL_ID, "FUNCT_MSG_LOOKUP_TABLE: Invalid ChannelID.");
        return STATUS_NOERROR;
    }

    return FailWith(ERR_INVALID_IOCTL_ID, "Unsupported IOCTL ID.");
}

} // extern "C"
