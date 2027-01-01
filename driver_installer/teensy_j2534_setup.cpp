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
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>

#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define IDR_DLL_X86     101
#define IDR_DLL_X64     102
#define IDR_CONFIG_EXE  103

#define IDC_BTN_INSTALL 201
#define IDC_BTN_UNINST  202
#define IDC_BTN_CONFIG  203
#define IDC_BTN_CLOSE   204
#define IDC_EDIT_LOG    205

static HWND g_hWnd = NULL;
static HWND g_hEditLog = NULL;
static HWND g_hBtnConfig = NULL;
static HINSTANCE g_hInst = NULL;

static void AppendLog(const std::wstring& line) {
    if (!g_hEditLog) {
        wprintf(L"%s\n", line.c_str());
        return;
    }
    int len = GetWindowTextLengthW(g_hEditLog);
    SendMessageW(g_hEditLog, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    std::wstring add = line + L"\r\n";
    SendMessageW(g_hEditLog, EM_REPLACESEL, FALSE, (LPARAM)add.c_str());
    UpdateWindow(g_hEditLog);
}

static std::wstring GetDefaultInstallDir() {
    wchar_t buf[MAX_PATH] = {0};
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_PROGRAM_FILESX86, NULL, SHGFP_TYPE_CURRENT, buf)) && buf[0]) {
        return std::wstring(buf) + L"\\Teensy4_J2534";
    }
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_PROGRAM_FILES, NULL, SHGFP_TYPE_CURRENT, buf)) && buf[0]) {
        return std::wstring(buf) + L"\\Teensy4_J2534";
    }
    return L"C:\\Program Files (x86)\\Teensy4_J2534";
}

static std::wstring GetStartMenuFolder() {
    wchar_t buf[MAX_PATH] = {0};
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_COMMON_PROGRAMS, NULL, SHGFP_TYPE_CURRENT, buf)) && buf[0]) {
        return std::wstring(buf) + L"\\Teensy 4.0 J2534 Driver";
    }
    return L"";
}

static bool ExtractResourceToFile(int resId, const std::wstring& dstPath, DWORD* outSize = NULL) {
    HRSRC hRes = FindResourceW(g_hInst, MAKEINTRESOURCEW(resId), RT_RCDATA);
    if (!hRes) return false;
    DWORD sz = SizeofResource(g_hInst, hRes);
    HGLOBAL hMem = LoadResource(g_hInst, hRes);
    if (!hMem || sz == 0) return false;
    const void* data = LockResource(hMem);
    if (!data) return false;

    HANDLE hFile = CreateFileW(dstPath.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return false;

    DWORD total = 0;
    bool ok = true;
    while (total < sz) {
        DWORD chunk = 0;
        if (!WriteFile(hFile, (const BYTE*)data + total, sz - total, &chunk, NULL) || chunk == 0) {
            ok = false;
            break;
        }
        total += chunk;
    }
    CloseHandle(hFile);
    if (outSize) *outSize = total;
    return ok && (total == sz);
}

static bool ExtractPayloadToDir(const std::wstring& dir) {
    SHCreateDirectoryExW(NULL, dir.c_str(), NULL);
    DWORD sz32 = 0, sz64 = 0, szCfg = 0;
    if (!ExtractResourceToFile(IDR_DLL_X86, dir + L"\\teensy_j2534.dll", &sz32)) {
        AppendLog(L"[ERROR] Failed to write teensy_j2534.dll (file may be in use).");
        return false;
    }
    if (!ExtractResourceToFile(IDR_DLL_X64, dir + L"\\teensy_j2534_x64.dll", &sz64)) {
        AppendLog(L"[ERROR] Failed to write teensy_j2534_x64.dll.");
        return false;
    }
    if (!ExtractResourceToFile(IDR_CONFIG_EXE, dir + L"\\Teensy4_J2534_Config.exe", &szCfg)) {
        AppendLog(L"[ERROR] Failed to write Teensy4_J2534_Config.exe.");
        return false;
    }

    wchar_t msg[256];
    swprintf(msg, 256, L"[OK] Files extracted -> %s (x86=%lu B, x64=%lu B, Config=%lu B)",
             dir.c_str(), (unsigned long)sz32, (unsigned long)sz64, (unsigned long)szCfg);
    AppendLog(msg);
    return true;
}

static void DeleteRegTreeSafe(HKEY root, const wchar_t* sub, REGSAM wow) {
    RegDeleteKeyExW(root, sub, wow, 0);
}

static bool RegKeyExistsW(HKEY root, const wchar_t* sub, REGSAM wow) {
    HKEY h = NULL;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ | wow, &h) != ERROR_SUCCESS) return false;
    RegCloseKey(h);
    return true;
}

static bool WriteJ2534RegEntry(HKEY root, const wchar_t* baseSub, REGSAM wow,
                               const std::wstring& dllPath, const std::wstring& cfgPath) {
    std::wstring keyPath = std::wstring(baseSub) + L"\\Teensy4_DualCAN_J2534";
    HKEY h = NULL;
    if (RegCreateKeyExW(root, keyPath.c_str(), 0, NULL, 0, KEY_WRITE | wow, NULL, &h, NULL) != ERROR_SUCCESS) {
        return false;
    }

    auto setStr = [&](const wchar_t* name, const std::wstring& val) {
        RegSetValueExW(h, name, 0, REG_SZ, (const BYTE*)val.c_str(), (DWORD)((val.size() + 1) * sizeof(wchar_t)));
    };
    auto setDw = [&](const wchar_t* name, DWORD val) {
        RegSetValueExW(h, name, 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
    };

    setStr(L"Name", L"Teensy 4.0 Dual-CAN + K-Line J2534");
    setStr(L"Vendor", L"Ayem Kaan Yildirim");
    setStr(L"FunctionLibrary", dllPath);
    setStr(L"ConfigApplication", cfgPath);
    // Pure SAE J2534-1/2 registry keys list only Name, Vendor, FunctionLibrary, ConfigApplication, and protocol DWORDs
    RegDeleteValueW(h, L"APIVersion");

    setDw(L"CAN", 1);
    setDw(L"CAN_PS", 1);
    setDw(L"ISO15765", 1);
    setDw(L"ISO15765_PS", 1);
    setDw(L"CAN_CH1", 1);
    setDw(L"CAN_CH2", 1);
    setDw(L"ISO9141", 1);
    setDw(L"ISO14230", 1);
    setDw(L"ISO9141_PS", 1);
    setDw(L"ISO14230_PS", 1);
    setDw(L"J1850PWM", 0);
    setDw(L"J1850VPW", 0);
    setDw(L"SCI_A_ENGINE", 0);
    setDw(L"SCI_A_TRANS", 0);
    setDw(L"SCI_B_ENGINE", 0);
    setDw(L"SCI_B_TRANS", 0);

    RegCloseKey(h);
    return true;
}

static bool CreateShortcutW(const std::wstring& lnkPath, const std::wstring& targetExe,
                            const std::wstring& args, const std::wstring& workDir,
                            const std::wstring& desc) {
    IShellLinkW* psl = NULL;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLinkW, (void**)&psl);
    if (FAILED(hr) || !psl) return false;

    psl->SetPath(targetExe.c_str());
    if (!args.empty()) psl->SetArguments(args.c_str());
    psl->SetWorkingDirectory(workDir.c_str());
    psl->SetDescription(desc.c_str());
    psl->SetIconLocation(targetExe.c_str(), 0);

    IPersistFile* ppf = NULL;
    bool ok = false;
    if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (void**)&ppf)) && ppf) {
        ok = SUCCEEDED(ppf->Save(lnkPath.c_str(), TRUE));
        ppf->Release();
    }
    psl->Release();
    return ok;
}

static bool DoInstall() {
    std::wstring dir = GetDefaultInstallDir();
    AppendLog(L"=== Teensy 4.0 Dual-CAN + K-Line SAE J2534-1/2 Installation Started ===");
    if (!ExtractPayloadToDir(dir)) return false;

    std::wstring dll32 = dir + L"\\teensy_j2534.dll";
    std::wstring dll64 = dir + L"\\teensy_j2534_x64.dll";
    std::wstring cfgExe = dir + L"\\Teensy4_J2534_Config.exe";
    std::wstring uninstExe = dir + L"\\Uninstall.exe";

    wchar_t selfPath[MAX_PATH] = {0};
    GetModuleFileNameW(NULL, selfPath, MAX_PATH);
    if (_wcsicmp(selfPath, uninstExe.c_str()) != 0) {
        CopyFileW(selfPath, uninstExe.c_str(), FALSE);
    }

    // Clean legacy registry names
    DeleteRegTreeSafe(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_Volvo_J2534", KEY_WOW64_32KEY);
    DeleteRegTreeSafe(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_Volvo_J2534", KEY_WOW64_64KEY);
    DeleteRegTreeSafe(HKEY_CURRENT_USER,  L"Software\\PassThruSupport.04.04\\Teensy4_Volvo_J2534", 0);

    bool ok32 = WriteJ2534RegEntry(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04", KEY_WOW64_32KEY, dll32, cfgExe);
    bool ok64 = WriteJ2534RegEntry(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04", KEY_WOW64_64KEY, dll64, cfgExe);
    bool okCu = WriteJ2534RegEntry(HKEY_CURRENT_USER,  L"Software\\PassThruSupport.04.04", 0, dll32, cfgExe);

    AppendLog(std::wstring(L"[REG] HKLM 32-bit (WOW6432Node) : ") + (ok32 ? L"OK" : L"ERROR"));
    AppendLog(std::wstring(L"[REG] HKLM 64-bit (Native x64)  : ") + (ok64 ? L"OK" : L"ERROR"));
    AppendLog(std::wstring(L"[REG] HKCU User Registry Key    : ") + (okCu ? L"OK" : L"ERROR"));

    if (!ok32 || !ok64) {
        AppendLog(L"[ERROR] Failed to write system registry keys (Administrator rights required).");
        return false;
    }

    // Add/Remove Programs (Uninstall entry)
    HKEY hUn = NULL;
    if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Teensy4_DualCAN_J2534",
                        0, NULL, 0, KEY_WRITE | KEY_WOW64_32KEY, NULL, &hUn, NULL) == ERROR_SUCCESS) {
        auto setStr = [&](const wchar_t* n, const std::wstring& v) {
            RegSetValueExW(hUn, n, 0, REG_SZ, (const BYTE*)v.c_str(), (DWORD)((v.size() + 1) * sizeof(wchar_t)));
        };
        std::wstring unCmd = L"\"" + uninstExe + L"\" /uninstall";
        DWORD noMod = 1, estSize = 1400;
        setStr(L"DisplayName", L"Teensy 4.0 Dual-CAN + K-Line SAE J2534-1/2 PassThru Driver");
        setStr(L"DisplayVersion", L"1.3.0");
        setStr(L"Publisher", L"Ayem Kaan Yildirim");
        setStr(L"InstallLocation", dir);
        setStr(L"UninstallString", unCmd);
        setStr(L"DisplayIcon", cfgExe);
        RegSetValueExW(hUn, L"NoModify", 0, REG_DWORD, (const BYTE*)&noMod, sizeof(noMod));
        RegSetValueExW(hUn, L"NoRepair", 0, REG_DWORD, (const BYTE*)&noMod, sizeof(noMod));
        RegSetValueExW(hUn, L"EstimatedSize", 0, REG_DWORD, (const BYTE*)&estSize, sizeof(estSize));
        RegCloseKey(hUn);
        AppendLog(L"[OK] Windows Add/Remove Programs uninstall entry created.");
    }

    // Start Menu shortcuts
    std::wstring smDir = GetStartMenuFolder();
    if (!smDir.empty()) {
        SHCreateDirectoryExW(NULL, smDir.c_str(), NULL);
        // Remove legacy localized shortcut names if present
        DeleteFileW((smDir + L"\\Teensy 4.0 J2534 Ayarlar ve Test.lnk").c_str());
        DeleteFileW((smDir + L"\\Sürücüyü Kaldır.lnk").c_str());
        CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
        CreateShortcutW(smDir + L"\\Teensy 4.0 J2534 Config & Self-Test.lnk", cfgExe, L"", dir,
                        L"Teensy 4.0 Dual-CAN + K-Line J2534 Configuration & Hardware Self-Test");
        CreateShortcutW(smDir + L"\\Uninstall Driver.lnk", uninstExe, L"/uninstall", dir,
                        L"Uninstall Teensy 4.0 Dual-CAN + K-Line J2534 Driver");
        CoUninitialize();
        AppendLog(L"[OK] Start Menu shortcuts created.");
    }

    bool filesOk = (GetFileAttributesW(dll32.c_str()) != INVALID_FILE_ATTRIBUTES) &&
                   (GetFileAttributesW(dll64.c_str()) != INVALID_FILE_ATTRIBUTES);
    if (!filesOk) {
        AppendLog(L"[ERROR] Could not verify x86/x64 DLL files in install directory.");
        return false;
    }

    AppendLog(L"[VERIFY] HKLM\\SOFTWARE\\WOW6432Node\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534 -> " + dll32);
    AppendLog(L"[VERIFY] HKLM\\SOFTWARE\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534 -> " + dll64);
    AppendLog(L"[COMPLETE] All 32-bit and 64-bit SAE J2534 diagnostic apps can now use this driver!");
    if (g_hBtnConfig) EnableWindow(g_hBtnConfig, TRUE);
    return true;
}

static bool DoUninstall(bool scheduleSelfDelete) {
    std::wstring dir = GetDefaultInstallDir();
    AppendLog(L"=== Uninstalling Driver ===");

    DeleteRegTreeSafe(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534", KEY_WOW64_32KEY);
    DeleteRegTreeSafe(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534", KEY_WOW64_64KEY);
    DeleteRegTreeSafe(HKEY_CURRENT_USER,  L"Software\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534", 0);
    DeleteRegTreeSafe(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_Volvo_J2534", KEY_WOW64_32KEY);
    DeleteRegTreeSafe(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_Volvo_J2534", KEY_WOW64_64KEY);
    DeleteRegTreeSafe(HKEY_CURRENT_USER,  L"Software\\PassThruSupport.04.04\\Teensy4_Volvo_J2534", 0);
    DeleteRegTreeSafe(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Teensy4_DualCAN_J2534", KEY_WOW64_32KEY);
    AppendLog(L"[OK] J2534 and Add/Remove Programs registry keys removed.");

    std::wstring smDir = GetStartMenuFolder();
    if (!smDir.empty()) {
        DeleteFileW((smDir + L"\\Teensy 4.0 J2534 Config & Self-Test.lnk").c_str());
        DeleteFileW((smDir + L"\\Uninstall Driver.lnk").c_str());
        DeleteFileW((smDir + L"\\Teensy 4.0 J2534 Ayarlar ve Test.lnk").c_str());
        DeleteFileW((smDir + L"\\Sürücüyü Kaldır.lnk").c_str());
        RemoveDirectoryW(smDir.c_str());
    }

    DeleteFileW((dir + L"\\teensy_j2534.dll").c_str());
    DeleteFileW((dir + L"\\teensy_j2534_x64.dll").c_str());
    DeleteFileW((dir + L"\\Teensy4_J2534_Config.exe").c_str());

    wchar_t selfPath[MAX_PATH] = {0};
    GetModuleFileNameW(NULL, selfPath, MAX_PATH);
    std::wstring uninstExe = dir + L"\\Uninstall.exe";
    if (_wcsicmp(selfPath, uninstExe.c_str()) != 0) {
        DeleteFileW(uninstExe.c_str());
        RemoveDirectoryW(dir.c_str());
    } else if (scheduleSelfDelete) {
        std::wstring cmd = L"/c ping -n 2 127.0.0.1 >nul & del /f /q \"" + uninstExe + L"\" & rmdir \"" + dir + L"\"";
        ShellExecuteW(NULL, L"open", L"cmd.exe", cmd.c_str(), NULL, SW_HIDE);
    }

    AppendLog(L"[OK] Driver successfully uninstalled from the system.");
    return true;
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE: {
            HFONT hUi = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            HFONT hTitle = CreateFontW(-17, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            HFONT hMono = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                      CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Consolas");

            auto mk = [&](const wchar_t* cls, const wchar_t* txt, DWORD st, DWORD ex, int x, int y, int w, int h, int id, HFONT f) -> HWND {
                HWND c = CreateWindowExW(ex, cls, txt, WS_CHILD | WS_VISIBLE | st, x, y, w, h, hwnd, (HMENU)(INT_PTR)id, NULL, NULL);
                SendMessageW(c, WM_SETFONT, (WPARAM)(f ? f : hUi), TRUE);
                return c;
            };

            std::wstring dir = GetDefaultInstallDir();
            mk(L"STATIC", L"Teensy 4.0 Dual-CAN + K-Line SAE J2534-1/2 Driver Setup (v1.3.0)", 0, 0, 16, 14, 530, 24, 0, hTitle);
            mk(L"STATIC", (L"Install Directory: " + dir).c_str(), 0, 0, 16, 44, 530, 20, 0, NULL);
            mk(L"STATIC", L"Scope: x86 + x64 PassThru DLLs | HS-CAN (6/14) + MS-CAN (3/11) + K-Line ISO9141/14230 (Pin 7/15) + VBATT",
               0, 0, 16, 66, 530, 34, 0, NULL);

            mk(L"BUTTON", L"Install Driver", BS_DEFPUSHBUTTON | WS_TABSTOP, 0, 16, 108, 175, 34, IDC_BTN_INSTALL, NULL);
            mk(L"BUTTON", L"Uninstall Driver", BS_PUSHBUTTON | WS_TABSTOP, 0, 201, 108, 130, 34, IDC_BTN_UNINST, NULL);
            g_hBtnConfig = mk(L"BUTTON", L"Config & Test", BS_PUSHBUTTON | WS_TABSTOP, 0, 341, 108, 115, 34, IDC_BTN_CONFIG, NULL);
            mk(L"BUTTON", L"Close", BS_PUSHBUTTON | WS_TABSTOP, 0, 466, 108, 75, 34, IDC_BTN_CLOSE, NULL);

            std::wstring cfgPath = dir + L"\\Teensy4_J2534_Config.exe";
            if (GetFileAttributesW(cfgPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
                EnableWindow(g_hBtnConfig, FALSE);
            }

            g_hEditLog = mk(L"EDIT", L"", ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER,
                            WS_EX_CLIENTEDGE, 16, 154, 525, 224, IDC_EDIT_LOG, hMono);

            bool cur32 = RegKeyExistsW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534", KEY_WOW64_32KEY);
            bool cur64 = RegKeyExistsW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\PassThruSupport.04.04\\Teensy4_DualCAN_J2534", KEY_WOW64_64KEY);
            AppendLog(std::wstring(L"Current HKLM 32-bit (WOW6432Node) : ") + (cur32 ? L"INSTALLED" : L"Not Registered"));
            AppendLog(std::wstring(L"Current HKLM 64-bit (Native x64)  : ") + (cur64 ? L"INSTALLED" : L"Not Registered"));
            AppendLog(L"Ready. Click \"Install Driver\" for system-wide 32-bit and 64-bit J2534 installation.");
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp);
            if (id == IDC_BTN_INSTALL) {
                if (DoInstall()) {
                    MessageBoxW(hwnd, L"Teensy 4.0 Dual-CAN + K-Line SAE J2534-1/2 driver was installed successfully.\n\nYou can now select this device in all 32-bit and 64-bit J2534 diagnostic applications.",
                                L"Installation Complete", MB_ICONINFORMATION);
                }
            } else if (id == IDC_BTN_UNINST) {
                if (MessageBoxW(hwnd, L"Uninstall Teensy 4.0 Dual-CAN + K-Line J2534 driver from this system?",
                                L"Confirm Uninstall", MB_ICONQUESTION | MB_YESNO) == IDYES) {
                    DoUninstall(false);
                }
            } else if (id == IDC_BTN_CONFIG) {
                std::wstring cfgPath = GetDefaultInstallDir() + L"\\Teensy4_J2534_Config.exe";
                ShellExecuteW(hwnd, L"open", cfgPath.c_str(), NULL, GetDefaultInstallDir().c_str(), SW_SHOWNORMAL);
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

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nShow) {
    g_hInst = hInst;
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);

    bool silent = false;
    bool installArg = false;
    bool uninstallArg = false;
    std::wstring extractDir;

    for (int i = 1; i < argc; i++) {
        if (_wcsicmp(argv[i], L"/S") == 0 || _wcsicmp(argv[i], L"-S") == 0) silent = true;
        else if (_wcsicmp(argv[i], L"/install") == 0) installArg = true;
        else if (_wcsicmp(argv[i], L"/uninstall") == 0) uninstallArg = true;
        else if (_wcsicmp(argv[i], L"/extract-test") == 0 && i + 1 < argc) extractDir = argv[++i];
    }
    if (argv) LocalFree(argv);

    if (!extractDir.empty()) {
        return ExtractPayloadToDir(extractDir) ? 0 : 1;
    }

    if (uninstallArg) {
        if (!silent) {
            if (MessageBoxW(NULL, L"Uninstall Teensy 4.0 Dual-CAN + K-Line SAE J2534-1/2 driver?",
                            L"Uninstall Driver", MB_ICONQUESTION | MB_YESNO) != IDYES) {
                return 0;
            }
        }
        bool ok = DoUninstall(true);
        if (!silent && ok) {
            MessageBoxW(NULL, L"Driver successfully uninstalled.", L"Complete", MB_ICONINFORMATION);
        }
        return ok ? 0 : 2;
    }

    if (installArg || silent) {
        return DoInstall() ? 0 : 3;
    }

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    const wchar_t* clsName = L"TeensyJ2534SetupCls";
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
    int w = 574, h = 432;
    g_hWnd = CreateWindowExW(0, clsName, L"Teensy 4.0 Dual-CAN + K-Line J2534 — Driver Setup (v1.3.0)",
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
