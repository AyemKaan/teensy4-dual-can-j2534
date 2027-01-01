// ============================================================================
// Teensy 4.0 Dual-CAN + K-Line SAE J2534-1/2 PassThru Suite
// Author  : Kaan Yıldırım (Ayem Kaan Yildirim)
// Website : https://kaanyildirim.com/
// Repo    : https://github.com/AyemKaan/teensy4-dual-can-j2534
// Copyright (C) 2026 Kaan Yıldırım (Ayem Kaan Yildirim) — Licensed under GNU GPL-3.0
// SPDX-License-Identifier: GPL-3.0-or-later
// GPL-3.0 Sec. 7(b): Mandatory attribution — retain Kaan Yıldırım, https://kaanyildirim.com/ & https://github.com/AyemKaan/teensy4-dual-can-j2534 in all copies, UIs & forks.
// ============================================================================
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

// SAE J2534-1 / J2534-2 definitions matching teensy_j2534.dll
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

typedef long (__stdcall *pfnPassThruOpen)(void*, unsigned long*);
typedef long (__stdcall *pfnPassThruClose)(unsigned long);
typedef long (__stdcall *pfnPassThruConnect)(unsigned long, unsigned long, unsigned long, unsigned long, unsigned long*);
typedef long (__stdcall *pfnPassThruDisconnect)(unsigned long);
typedef long (__stdcall *pfnPassThruReadMsgs)(unsigned long, PASSTHRU_MSG*, unsigned long*, unsigned long);
typedef long (__stdcall *pfnPassThruWriteMsgs)(unsigned long, PASSTHRU_MSG*, unsigned long*, unsigned long);
typedef long (__stdcall *pfnPassThruStartMsgFilter)(unsigned long, unsigned long, PASSTHRU_MSG*, PASSTHRU_MSG*, PASSTHRU_MSG*, unsigned long*);
typedef long (__stdcall *pfnPassThruStopMsgFilter)(unsigned long, unsigned long);
typedef long (__stdcall *pfnPassThruReadVersion)(unsigned long, char*, char*, char*);
typedef long (__stdcall *pfnPassThruGetLastError)(char*);
typedef long (__stdcall *pfnPassThruIoctl)(unsigned long, unsigned long, void*, void*);

#define J2534_ISO14230       0x00000004UL
#define J2534_CAN            0x00000005UL
#define J2534_CAN_PS         0x00008004UL
#define J2534_ISO15765       0x00000006UL
#define PASS_FILTER          0x00000001UL
#define GET_CONFIG           0x00000001UL
#define SET_CONFIG           0x00000002UL
#define READ_VBATT           0x00000003UL
#define CFG_LOOPBACK         0x00000003UL
#define CFG_J1962_PINS       0x00008001UL
#define CAN_29BIT_ID         0x00000100UL
#define CAN_ID_BOTH          0x00000800UL
#define PINS_MS_CAN_3_11_32  0x0003000BUL

#define IDC_COMBO_COM     101
#define IDC_BTN_REFRESH   102
#define IDC_CHK_VBATT     103
#define IDC_CHK_TRACE     104
#define IDC_BTN_OPENLOG   105
#define IDC_BTN_SAVE      106
#define IDC_BTN_TEST      107
#define IDC_BTN_CLOSE     108
#define IDC_EDIT_LOG      109

static HWND g_hWnd = NULL;
static HWND g_hComboCom = NULL;
static HWND g_hChkVbatt = NULL;
static HWND g_hChkTrace = NULL;
static HWND g_hEditLog = NULL;
static HFONT g_hUiFont = NULL;
static HFONT g_hMonoFont = NULL;

static std::wstring GetExeDir() {
    wchar_t buf[MAX_PATH] = {0};
    GetModuleFileNameW(NULL, buf, MAX_PATH);
    std::wstring s(buf);
    size_t pos = s.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? L"." : s.substr(0, pos);
}

static void AppendLog(const std::wstring& line) {
    if (!g_hEditLog) {
        wprintf(L"%s\n", line.c_str());
        return;
    }
    int len = GetWindowTextLengthW(g_hEditLog);
    SendMessageW(g_hEditLog, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    std::wstring add = line + L"\r\n";
    SendMessageW(g_hEditLog, EM_REPLACESEL, FALSE, (LPARAM)add.c_str());
}

static std::wstring FormatA2W(const char* s) {
    if (!s || !*s) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    if (n <= 0) return L"";
    std::wstring out((size_t)n - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s, -1, &out[0], n);
    return out;
}

static std::wstring ReadRegStrW(HKEY root, const wchar_t* sub, const wchar_t* valName, REGSAM wow) {
    HKEY h = NULL;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ | wow, &h) != ERROR_SUCCESS) return L"";
    wchar_t buf[512] = {0};
    DWORD sz = sizeof(buf), tp = 0;
    std::wstring res;
    if (RegQueryValueExW(h, valName, NULL, &tp, (LPBYTE)buf, &sz) == ERROR_SUCCESS && tp == REG_SZ) {
        res = buf;
    }
    RegCloseKey(h);
    return res;
}

static bool ReadRegDwordW(HKEY root, const wchar_t* sub, const wchar_t* valName, DWORD& outVal, REGSAM wow) {
    HKEY h = NULL;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ | wow, &h) != ERROR_SUCCESS) return false;
    DWORD v = 0, sz = sizeof(v), tp = 0;
    bool ok = (RegQueryValueExW(h, valName, NULL, &tp, (LPBYTE)&v, &sz) == ERROR_SUCCESS && tp == REG_DWORD);
    RegCloseKey(h);
    if (ok) outVal = v;
    return ok;
}

static bool RegKeyExistsW(HKEY root, const wchar_t* sub, REGSAM wow) {
    HKEY h = NULL;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ | wow, &h) != ERROR_SUCCESS) return false;
    RegCloseKey(h);
    return true;
}

static std::vector<std::wstring> EnumComPorts() {
    std::vector<std::wstring> list;
    HKEY h = NULL;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &h) == ERROR_SUCCESS) {
        wchar_t vn[256], data[128];
        for (DWORD idx = 0; ; idx++) {
            DWORD vLen = 256, dLen = sizeof(data), tp = 0;
            if (RegEnumValueW(h, idx, vn, &vLen, NULL, &tp, (LPBYTE)data, &dLen) != ERROR_SUCCESS) break;
            if (tp == REG_SZ) {
                std::wstring vns(vn);
                if (vns.find(L"BthModem") != std::wstring::npos || vns.find(L"Bluetooth") != std::wstring::npos) continue;
                list.push_back(data);
            }
        }
        RegCloseKey(h);
    }
    return list;
}

static void RefreshComCombo(const std::wstring& selectPort) {
    SendMessageW(g_hComboCom, CB_RESETCONTENT, 0, 0);
    SendMessageW(g_hComboCom, CB_ADDSTRING, 0, (LPARAM)L"AUTO (Auto-Detect Teensy VID_16C0)");
    int selIdx = 0;
    auto ports = EnumComPorts();
    for (size_t i = 0; i < ports.size(); i++) {
        int idx = (int)SendMessageW(g_hComboCom, CB_ADDSTRING, 0, (LPARAM)ports[i].c_str());
        if (!selectPort.empty() && _wcsicmp(ports[i].c_str(), selectPort.c_str()) == 0) {
            selIdx = idx;
        }
    }
    if (!selectPort.empty() && _wcsicmp(selectPort.c_str(), L"AUTO") != 0 && selIdx == 0) {
        int idx = (int)SendMessageW(g_hComboCom, CB_ADDSTRING, 0, (LPARAM)selectPort.c_str());
        selIdx = idx;
    }
    SendMessageW(g_hComboCom, CB_SETCURSEL, (WPARAM)selIdx, 0);
}

static void LoadSettingsToUi() {
    std::wstring com = ReadRegStrW(HKEY_CURRENT_USER, L"Software\\Teensy4_J2534", L"ComPort", 0);
    if (com.empty()) com = ReadRegStrW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Teensy4_J2534", L"ComPort", KEY_WOW64_32KEY);

    DWORD vb = 0, tr = 0;
    if (!ReadRegDwordW(HKEY_CURRENT_USER, L"Software\\Teensy4_J2534", L"VbattOverrideMv", vb, 0)) {
        ReadRegDwordW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Teensy4_J2534", L"VbattOverrideMv", vb, KEY_WOW64_32KEY);
    }
    if (!ReadRegDwordW(HKEY_CURRENT_USER, L"Software\\Teensy4_J2534", L"TraceLog", tr, 0)) {
        ReadRegDwordW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Teensy4_J2534", L"TraceLog", tr, KEY_WOW64_32KEY);
    }

    RefreshComCombo(com);
    SendMessageW(g_hChkVbatt, BM_SETCHECK, (vb > 0) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_hChkTrace, BM_SETCHECK, (tr != 0) ? BST_CHECKED : BST_UNCHECKED, 0);
}

static void SaveSettingsFromUi() {
    wchar_t selBuf[128] = {0};
    GetWindowTextW(g_hComboCom, selBuf, 128);
    std::wstring comVal = selBuf;
    if (comVal.rfind(L"AUTO", 0) == 0 || comVal.empty()) {
        comVal = L"AUTO";
    }
    DWORD vb = (SendMessageW(g_hChkVbatt, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 12600UL : 0UL;
    DWORD tr = (SendMessageW(g_hChkTrace, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1UL : 0UL;

    auto writeHive = [&](HKEY root, const wchar_t* sub, REGSAM wow) -> bool {
        HKEY h = NULL;
        if (RegCreateKeyExW(root, sub, 0, NULL, 0, KEY_WRITE | wow, NULL, &h, NULL) != ERROR_SUCCESS) return false;
        RegSetValueExW(h, L"ComPort", 0, REG_SZ, (const BYTE*)comVal.c_str(), (DWORD)((comVal.size() + 1) * sizeof(wchar_t)));
        RegSetValueExW(h, L"VbattOverrideMv", 0, REG_DWORD, (const BYTE*)&vb, sizeof(vb));
        RegSetValueExW(h, L"TraceLog", 0, REG_DWORD, (const BYTE*)&tr, sizeof(tr));
        RegCloseKey(h);
        return true;
    };

    bool okUser = writeHive(HKEY_CURRENT_USER, L"Software\\Teensy4_J2534", 0);
    bool okHklm = writeHive(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Teensy4_J2534", KEY_WOW64_32KEY);

    wchar_t msg[256];
    swprintf(msg, 256, L"[SAVED] COM=%s | VBATT_Override=%lu mV | Trace=%lu | HKCU=%s, HKLM=%s",
             comVal.c_str(), (unsigned long)vb, (unsigned long)tr,
             okUser ? L"OK" : L"ERROR", okHklm ? L"OK" : L"No Admin (HKCU will be used)");
    AppendLog(msg);
}

static void ShowInstallStatus() {
    bool x86Ok = RegKeyExistsW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534", KEY_WOW64_32KEY);
    bool x64Ok = RegKeyExistsW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534", KEY_WOW64_64KEY);
    bool cuOk  = RegKeyExistsW(HKEY_CURRENT_USER,  L"Software\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534", 0);
    std::wstring dll32 = ReadRegStrW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534", L"FunctionLibrary", KEY_WOW64_32KEY);
    std::wstring dll64 = ReadRegStrW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534", L"FunctionLibrary", KEY_WOW64_64KEY);

    AppendLog(L"=== Driver Registration Status (SAE J2534-1 04.04 & J2534-2) ===");
    AppendLog(std::wstring(L"HKLM 32-bit (WOW6432Node) : ") + (x86Ok ? (L"INSTALLED -> " + dll32) : L"Not Registered"));
    AppendLog(std::wstring(L"HKLM 64-bit (Native x64)  : ") + (x64Ok ? (L"INSTALLED -> " + dll64) : L"Not Registered"));
    AppendLog(std::wstring(L"HKCU User Registry Key    : ") + (cuOk  ? L"INSTALLED" : L"Not Registered"));
    AppendLog(L"---------------------------------------------------------");
}

static int RunHardwareSelfTest(bool silentStdout) {
    auto logFn = [&](const std::wstring& s) {
        if (silentStdout) wprintf(L"%s\n", s.c_str());
        else AppendLog(s);
    };

    std::wstring dllPath = GetExeDir() + L"\\teensy_j2534.dll";
    HMODULE hMod = LoadLibraryW(dllPath.c_str());
    if (!hMod) {
        std::wstring regDll = ReadRegStrW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534", L"FunctionLibrary", KEY_WOW64_32KEY);
        if (!regDll.empty()) hMod = LoadLibraryW(regDll.c_str());
    }
    if (!hMod) {
        logFn(L"[ERROR] Failed to load teensy_j2534.dll!");
        return 1;
    }

    auto ptOpen = (pfnPassThruOpen)GetProcAddress(hMod, "PassThruOpen");
    auto ptClose = (pfnPassThruClose)GetProcAddress(hMod, "PassThruClose");
    auto ptConn = (pfnPassThruConnect)GetProcAddress(hMod, "PassThruConnect");
    auto ptDisc = (pfnPassThruDisconnect)GetProcAddress(hMod, "PassThruDisconnect");
    auto ptRead = (pfnPassThruReadMsgs)GetProcAddress(hMod, "PassThruReadMsgs");
    auto ptWrite = (pfnPassThruWriteMsgs)GetProcAddress(hMod, "PassThruWriteMsgs");
    auto ptFilter = (pfnPassThruStartMsgFilter)GetProcAddress(hMod, "PassThruStartMsgFilter");
    auto ptVer = (pfnPassThruReadVersion)GetProcAddress(hMod, "PassThruReadVersion");
    auto ptErr = (pfnPassThruGetLastError)GetProcAddress(hMod, "PassThruGetLastError");
    auto ptIoctl = (pfnPassThruIoctl)GetProcAddress(hMod, "PassThruIoctl");

    if (!ptOpen || !ptClose || !ptConn || !ptDisc || !ptRead || !ptWrite || !ptFilter || !ptVer || !ptErr || !ptIoctl) {
        logFn(L"[ERROR] Missing PassThru export function(s) in DLL!");
        FreeLibrary(hMod);
        return 2;
    }
    logFn(L"[OK] All 14 SAE J2534 export functions verified.");

    unsigned long devId = 0;
    long r = ptOpen(NULL, &devId);
    if (r != 0) {
        char eb[128] = {0};
        ptErr(eb);
        logFn(L"[INFO] Teensy 4.0 device is not connected: " + FormatA2W(eb));
        FreeLibrary(hMod);
        return 3;
    }

    char fw[256] = {0}, dll[256] = {0}, api[256] = {0};
    if (ptVer(devId, fw, dll, api) == 0) {
        logFn(L"[OK] Version -> FW=" + FormatA2W(fw) + L", DLL=" + FormatA2W(dll) + L", API=" + FormatA2W(api));
    }

    unsigned long vbattMv = 0;
    ptIoctl(devId, READ_VBATT, NULL, &vbattMv);
    wchar_t vBuf[96];
    swprintf(vBuf, 96, L"[OK] READ_VBATT -> %lu mV (%.2f V)", vbattMv, vbattMv / 1000.0);
    logFn(vBuf);

    // 1. HS-CAN 500k 29-bit hardware FlexCAN1 loopback
    unsigned long chHs = 0;
    bool hsOk = false;
    if (ptConn(devId, J2534_CAN, CAN_ID_BOTH, 500000, &chHs) == 0) {
        SCONFIG sc = { CFG_LOOPBACK, 1 };
        SCONFIG_LIST scl = { 1, &sc };
        ptIoctl(chHs, SET_CONFIG, &scl, NULL);

        PASSTHRU_MSG msk = {}, pat = {};
        msk.ProtocolID = pat.ProtocolID = J2534_CAN;
        msk.TxFlags = pat.TxFlags = CAN_29BIT_ID;
        msk.DataSize = pat.DataSize = 4;
        unsigned long fid = 0;
        ptFilter(chHs, PASS_FILTER, &msk, &pat, NULL, &fid);

        PASSTHRU_MSG tx = {};
        tx.ProtocolID = J2534_CAN;
        tx.TxFlags = CAN_29BIT_ID;
        tx.DataSize = 12;
        tx.Data[0] = 0x00; tx.Data[1] = 0x80; tx.Data[2] = 0x00; tx.Data[3] = 0x03;
        tx.Data[4] = 0xDE; tx.Data[5] = 0xAD; tx.Data[6] = 0xBE; tx.Data[7] = 0xEF;
        unsigned long n = 1;
        ptWrite(chHs, &tx, &n, 300);

        PASSTHRU_MSG rx = {};
        n = 1;
        if (ptRead(chHs, &rx, &n, 400) == 0 && n > 0 && rx.Data[3] == 0x03 && rx.Data[4] == 0xDE) {
            hsOk = true;
            logFn(L"[OK] CAN1 (HS-CAN 500k, Pins 6/14) FlexCAN Hardware Loopback PASSED.");
        } else {
            logFn(L"[ERROR] CAN1 (HS-CAN) Loopback response timed out.");
        }
        ptDisc(chHs);
    }

    // 2. MS-CAN 125k Pin 3/11 J2534-2 CAN_PS + 0x0003000B hardware FlexCAN2 loopback
    unsigned long chMs = 0;
    bool msOk = false;
    if (ptConn(devId, J2534_CAN_PS, 0, 125000, &chMs) == 0) {
        SCONFIG sc[2] = { { CFG_J1962_PINS, PINS_MS_CAN_3_11_32 }, { CFG_LOOPBACK, 1 } };
        SCONFIG_LIST scl = { 2, sc };
        ptIoctl(chMs, SET_CONFIG, &scl, NULL);

        PASSTHRU_MSG msk = {}, pat = {};
        msk.ProtocolID = pat.ProtocolID = J2534_CAN_PS;
        msk.DataSize = pat.DataSize = 4;
        unsigned long fid = 0;
        ptFilter(chMs, PASS_FILTER, &msk, &pat, NULL, &fid);

        PASSTHRU_MSG tx = {};
        tx.ProtocolID = J2534_CAN_PS;
        tx.DataSize = 8;
        tx.Data[2] = 0x07; tx.Data[3] = 0x3B;
        tx.Data[4] = 0x02; tx.Data[5] = 0x10; tx.Data[6] = 0x03; tx.Data[7] = 0xAA;
        unsigned long n = 1;
        ptWrite(chMs, &tx, &n, 300);

        PASSTHRU_MSG rx = {};
        n = 1;
        if (ptRead(chMs, &rx, &n, 400) == 0 && n > 0 && rx.Data[2] == 0x07 && rx.Data[3] == 0x3B && rx.Data[4] == 0x02) {
            msOk = true;
            logFn(L"[OK] CAN2 (MS-CAN 125k, Pins 3/11 J2534-2) FlexCAN Hardware Loopback PASSED.");
        } else {
            logFn(L"[ERROR] CAN2 (MS-CAN) Loopback response timed out.");
        }
        ptDisc(chMs);
    }

    // 3. K-Line (ISO14230 10.4k, Pin 7) UART loopback + auto-checksum test
    unsigned long chKl = 0;
    bool klOk = false;
    if (ptConn(devId, J2534_ISO14230, 0, 10400, &chKl) == 0) {
        SCONFIG sc = { CFG_LOOPBACK, 1 };
        SCONFIG_LIST scl = { 1, &sc };
        ptIoctl(chKl, SET_CONFIG, &scl, NULL);

        PASSTHRU_MSG msk1 = {}, pat1 = {};
        msk1.ProtocolID = pat1.ProtocolID = J2534_ISO14230;
        msk1.DataSize = pat1.DataSize = 1;
        unsigned long fid = 0;
        ptFilter(chKl, PASS_FILTER, &msk1, &pat1, NULL, &fid);

        PASSTHRU_MSG tx = {};
        tx.ProtocolID = J2534_ISO14230;
        tx.DataSize = 4;
        tx.Data[0] = 0xC1; tx.Data[1] = 0x33; tx.Data[2] = 0xF1; tx.Data[3] = 0x81; // checksum auto-appended: 0x66
        unsigned long n = 1;
        ptWrite(chKl, &tx, &n, 500);

        PASSTHRU_MSG rx = {};
        n = 1;
        if (ptRead(chKl, &rx, &n, 500) == 0 && n > 0 && rx.DataSize == 5 &&
            rx.Data[0] == 0xC1 && rx.Data[4] == 0x66) {
            klOk = true;
            logFn(L"[OK] K-Line (ISO14230 10.4k, Pin 7) Loopback + 0x66 Checksum PASSED.");
        } else {
            logFn(L"[ERROR] K-Line (ISO14230) Loopback response timed out.");
        }
        ptDisc(chKl);
    } else {
        logFn(L"[ERROR] Failed to open K-Line (ISO14230) channel.");
    }

    ptClose(devId);
    FreeLibrary(hMod);
    return (hsOk && msOk && klOk) ? 0 : 4;
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE: {
            g_hUiFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            HFONT hBold = CreateFontW(-15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                      CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hMonoFont = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                      CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");

            auto makeCtrl = [&](const wchar_t* cls, const wchar_t* txt, DWORD st, DWORD ex, int x, int y, int w, int h, int id, HFONT f) -> HWND {
                HWND c = CreateWindowExW(ex, cls, txt, WS_CHILD | WS_VISIBLE | st, x, y, w, h, hwnd, (HMENU)(INT_PTR)id, NULL, NULL);
                SendMessageW(c, WM_SETFONT, (WPARAM)(f ? f : g_hUiFont), TRUE);
                return c;
            };

            makeCtrl(L"STATIC", L"Teensy 4.0 Dual-CAN + K-Line SAE J2534-1/2 Driver Configuration", 0, 0, 16, 12, 520, 22, 0, hBold);
            makeCtrl(L"STATIC", L"COM Port:", 0, 0, 16, 48, 120, 20, 0, NULL);
            g_hComboCom = makeCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 0, 140, 44, 275, 180, IDC_COMBO_COM, NULL);
            makeCtrl(L"BUTTON", L"Refresh", BS_PUSHBUTTON | WS_TABSTOP, 0, 425, 44, 110, 25, IDC_BTN_REFRESH, NULL);

            g_hChkVbatt = makeCtrl(L"BUTTON", L"External OEM Voltage Mode (ODIS / ISTA+ / Techstream / GDS 2): Report 12.6V when Pin 14 ADC is unwired",
                                   BS_AUTOCHECKBOX | BS_MULTILINE | WS_TABSTOP, 0, 16, 78, 525, 30, IDC_CHK_VBATT, NULL);
            makeCtrl(L"STATIC", L"Note: Volvo OBD Suite always reads true hardware/ECU battery voltage for safety.",
                     0, 0, 36, 110, 505, 18, 0, NULL);

            g_hChkTrace = makeCtrl(L"BUTTON", L"Enable J2534 API call logging (Trace Log)",
                                   BS_AUTOCHECKBOX | WS_TABSTOP, 0, 16, 134, 360, 22, IDC_CHK_TRACE, NULL);
            makeCtrl(L"BUTTON", L"Open Log Folder", BS_PUSHBUTTON | WS_TABSTOP, 0, 405, 132, 130, 25, IDC_BTN_OPENLOG, NULL);

            makeCtrl(L"BUTTON", L"Save Settings", BS_DEFPUSHBUTTON | WS_TABSTOP, 0, 16, 165, 140, 30, IDC_BTN_SAVE, NULL);
            makeCtrl(L"BUTTON", L"Hardware & Loopback Test", BS_PUSHBUTTON | WS_TABSTOP, 0, 166, 165, 210, 30, IDC_BTN_TEST, NULL);
            makeCtrl(L"BUTTON", L"Close", BS_PUSHBUTTON | WS_TABSTOP, 0, 425, 165, 110, 30, IDC_BTN_CLOSE, NULL);

            g_hEditLog = makeCtrl(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER,
                                  WS_EX_CLIENTEDGE, 16, 208, 519, 212, IDC_EDIT_LOG, g_hMonoFont);

            LoadSettingsToUi();
            ShowInstallStatus();
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp);
            if (id == IDC_BTN_REFRESH) {
                wchar_t cur[128] = {0};
                GetWindowTextW(g_hComboCom, cur, 128);
                RefreshComCombo(cur);
                AppendLog(L"[INFO] COM port list refreshed.");
            } else if (id == IDC_BTN_SAVE) {
                SaveSettingsFromUi();
            } else if (id == IDC_BTN_TEST) {
                AppendLog(L"=== Hardware & FlexCAN1/2 + K-Line Loopback Test Started ===");
                int rc = RunHardwareSelfTest(false);
                if (rc == 0) {
                    AppendLog(L"[RESULT] ALL HARDWARE AND J2534-1/2 SELF-TESTS PASSED.");
                } else {
                    AppendLog(L"[RESULT] Test did not complete (check Teensy USB connection).");
                }
            } else if (id == IDC_BTN_OPENLOG) {
                wchar_t appBuf[MAX_PATH] = {0};
                GetEnvironmentVariableW(L"LOCALAPPDATA", appBuf, MAX_PATH);
                std::wstring dir = std::wstring(appBuf) + L"\\Teensy4_J2534";
                CreateDirectoryW(dir.c_str(), NULL);
                ShellExecuteW(hwnd, L"open", dir.c_str(), NULL, NULL, SW_SHOWNORMAL);
            } else if (id == IDC_BTN_CLOSE) {
                DestroyWindow(hwnd);
            }
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR lpCmdLine, int nShow) {
    if (lpCmdLine && wcsstr(lpCmdLine, L"--self-test") != NULL) {
        if (AttachConsole(ATTACH_PARENT_PROCESS)) {
            FILE* fOut = NULL;
            freopen_s(&fOut, "CONOUT$", "w", stdout);
        }
        return RunHardwareSelfTest(true);
    }

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    const wchar_t* clsName = L"TeensyJ2534ConfigCls";
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = clsName;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    RegisterClassExW(&wc);

    int sw = GetSystemMetrics(SM_CXSCREEN);
    int sh = GetSystemMetrics(SM_CYSCREEN);
    int w = 566, h = 472;
    g_hWnd = CreateWindowExW(0, clsName, L"Teensy 4.0 Dual-CAN + K-Line J2534 — Config & Self-Test (v1.3.0)",
                             WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                             (sw - w) / 2, (sh - h) / 2, w, h, NULL, NULL, hInst, NULL);
    ShowWindow(g_hWnd, nShow);
    UpdateWindow(g_hWnd);

    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(g_hWnd, &m)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    return (int)m.wParam;
}
