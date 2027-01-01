@echo off
setlocal
set "DLL_X86=%~dp0teensy_j2534.dll"
set "DLL_X64=%~dp0teensy_j2534_x64.dll"
set "CFG_APP=%~dp0Teensy4_J2534_Config.exe"
if not exist "%CFG_APP%" set "CFG_APP="

set "KEY_NAME=Teensy4_DualCAN_J2534"
set "OLD_KEY=Teensy4_Volvo_J2534"
set "REG_HKCU=HKCU\Software\PassThruSupport.04.04\%KEY_NAME%"
set "REG_HKLM32=HKLM\SOFTWARE\WOW6432Node\PassThruSupport.04.04\%KEY_NAME%"
set "REG_HKLM64=HKLM\SOFTWARE\PassThruSupport.04.04\%KEY_NAME%"

if /I "%~1"=="/hklm" goto :write_hklm

reg delete "HKCU\Software\PassThruSupport.04.04\%OLD_KEY%" /f >nul 2>&1

echo Registering Teensy 4.0 Dual-CAN + K-Line J2534 Driver in HKCU [User]...
call :write_entry "%REG_HKCU%" "%DLL_X86%" ""
echo [OK] Registered in %REG_HKCU%

if /I "%~1"=="/hkcu" goto :eof

net session >nul 2>&1
if %ERRORLEVEL% equ 0 goto :write_hklm

echo Requesting Administrator approval to register system-wide 32-bit and 64-bit HKLM keys...
powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -ArgumentList '/hklm' -Verb RunAs -Wait"
goto :eof

:write_hklm
reg delete "HKLM\SOFTWARE\WOW6432Node\PassThruSupport.04.04\%OLD_KEY%" /f >nul 2>&1
reg delete "HKLM\SOFTWARE\PassThruSupport.04.04\%OLD_KEY%" /f /reg:64 >nul 2>&1

echo Registering 32-bit PassThru entry...
call :write_entry "%REG_HKLM32%" "%DLL_X86%" "/reg:32"
if %ERRORLEVEL% neq 0 goto :hklm_fail

if exist "%DLL_X64%" (
    echo Registering 64-bit PassThru entry...
    call :write_entry "%REG_HKLM64%" "%DLL_X64%" "/reg:64"
)
echo [OK] Registered system-wide 32-bit and 64-bit J2534 keys!
if /I "%~1"=="/hklm" pause
goto :eof

:hklm_fail
echo [WARN] Could not write HKLM. Run Teensy4_J2534_Setup.exe or run as Administrator.
if /I "%~1"=="/hklm" pause
goto :eof

:write_entry
set "TARGET_KEY=%~1"
set "TARGET_DLL=%~2"
set "REG_VIEW=%~3"
reg add "%TARGET_KEY%" /v "Name" /t REG_SZ /d "Teensy 4.0 Dual-CAN + K-Line J2534" /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "Vendor" /t REG_SZ /d "Ayem Kaan Yildirim" /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "FunctionLibrary" /t REG_SZ /d "%TARGET_DLL%" /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "ConfigApplication" /t REG_SZ /d "%CFG_APP%" /f %REG_VIEW% >nul
reg delete "%TARGET_KEY%" /v "APIVersion" /f %REG_VIEW% >nul 2>&1
reg add "%TARGET_KEY%" /v "CAN" /t REG_DWORD /d 1 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "CAN_PS" /t REG_DWORD /d 1 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "ISO15765" /t REG_DWORD /d 1 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "ISO15765_PS" /t REG_DWORD /d 1 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "CAN_CH1" /t REG_DWORD /d 1 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "CAN_CH2" /t REG_DWORD /d 1 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "ISO9141" /t REG_DWORD /d 1 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "ISO14230" /t REG_DWORD /d 1 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "ISO9141_PS" /t REG_DWORD /d 1 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "ISO14230_PS" /t REG_DWORD /d 1 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "J1850PWM" /t REG_DWORD /d 0 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "J1850VPW" /t REG_DWORD /d 0 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "SCI_A_ENGINE" /t REG_DWORD /d 0 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "SCI_A_TRANS" /t REG_DWORD /d 0 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "SCI_B_ENGINE" /t REG_DWORD /d 0 /f %REG_VIEW% >nul
reg add "%TARGET_KEY%" /v "SCI_B_TRANS" /t REG_DWORD /d 0 /f %REG_VIEW% >nul
exit /b %ERRORLEVEL%
