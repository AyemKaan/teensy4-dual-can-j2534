@echo off
setlocal EnableDelayedExpansion
cd /d "%~dp0"

set "VS_ROOT="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
        set "VS_ROOT=%%I"
    )
)
if not defined VS_ROOT (
    for %%P in (
        "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
        "C:\Program Files\Microsoft Visual Studio\2022\Enterprise"
        "C:\Program Files\Microsoft Visual Studio\2022\Professional"
        "C:\Program Files\Microsoft Visual Studio\2022\Community"
        "C:\Program Files (x86)\Microsoft Visual Studio\2019\Enterprise"
        "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools"
    ) do (
        if exist "%%~P\VC\Auxiliary\Build\vcvars32.bat" if not defined VS_ROOT set "VS_ROOT=%%~P"
    )
)
if not defined VS_ROOT (
    echo [ERROR] Visual Studio C++ Build Tools not found!
    exit /b 1
)
set "VCVARS32=%VS_ROOT%\VC\Auxiliary\Build\vcvars32.bat"
set "VCVARS64=%VS_ROOT%\VC\Auxiliary\Build\vcvars64.bat"
echo [INFO] Using MSVC from: %VS_ROOT%

echo === [1/4] Building 32-bit [x86] teensy_j2534.dll (/MD) ===
setlocal
call "%VCVARS32%" >nul
if errorlevel 1 exit /b 1
rc.exe /nologo /fo teensy_j2534_x86.res teensy_j2534.rc
if errorlevel 1 exit /b 1
cl.exe /nologo /O2 /EHsc /W3 /MD /LD /D_CRT_SECURE_NO_WARNINGS /Foteensy_j2534_x86.obj teensy_j2534.cpp teensy_j2534_x86.res /link /MACHINE:X86 /DYNAMICBASE /NXCOMPAT /DEF:teensy_j2534.def /OUT:teensy_j2534.dll advapi32.lib
if errorlevel 1 exit /b 1
endlocal

echo === [2/4] Building 64-bit [x64] teensy_j2534_x64.dll (/MD) ===
setlocal
call "%VCVARS64%" >nul
if errorlevel 1 exit /b 1
rc.exe /nologo /fo teensy_j2534_x64.res teensy_j2534.rc
if errorlevel 1 exit /b 1
cl.exe /nologo /O2 /EHsc /W3 /MD /LD /D_CRT_SECURE_NO_WARNINGS /Foteensy_j2534_x64.obj teensy_j2534.cpp teensy_j2534_x64.res /link /MACHINE:X64 /DYNAMICBASE /NXCOMPAT /DEF:teensy_j2534.def /OUT:teensy_j2534_x64.dll advapi32.lib
if errorlevel 1 exit /b 1
endlocal

echo === [3/4] Building Teensy4_J2534_Config.exe (/MD) ===
setlocal
call "%VCVARS32%" >nul
if errorlevel 1 exit /b 1
rc.exe /nologo /fo teensy_j2534_config.res driver_installer\teensy_j2534_config.rc
if errorlevel 1 exit /b 1
cl.exe /nologo /O2 /EHsc /W3 /MD /utf-8 /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS /Foteensy_j2534_config.obj driver_installer\teensy_j2534_config.cpp teensy_j2534_config.res /link /SUBSYSTEM:WINDOWS /MACHINE:X86 /DYNAMICBASE /NXCOMPAT /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'" /OUT:Teensy4_J2534_Config.exe user32.lib gdi32.lib advapi32.lib comctl32.lib shell32.lib
if errorlevel 1 exit /b 1
endlocal

echo === [4/4] Building Single-File UAC Installer Teensy4_J2534_Setup.exe (/MD) ===
setlocal
call "%VCVARS32%" >nul
if errorlevel 1 exit /b 1
rc.exe /nologo /fo setup_payload.res driver_installer\setup_payload.rc
if errorlevel 1 exit /b 1
cl.exe /nologo /O2 /EHsc /W3 /MD /utf-8 /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS /Foteensy_j2534_setup.obj driver_installer\teensy_j2534_setup.cpp setup_payload.res /link /SUBSYSTEM:WINDOWS /MACHINE:X86 /DYNAMICBASE /NXCOMPAT /MANIFEST:EMBED /MANIFESTUAC:"level='requireAdministrator' uiAccess='false'" /OUT:Teensy4_J2534_Setup.exe user32.lib gdi32.lib advapi32.lib comctl32.lib shell32.lib ole32.lib uuid.lib
if errorlevel 1 exit /b 1
endlocal

del /q teensy_j2534_x86.* teensy_j2534_x64.obj teensy_j2534_x64.res teensy_j2534_x64.lib teensy_j2534_x64.exp teensy_j2534.lib teensy_j2534.exp teensy_j2534_config.* teensy_j2534_setup.* setup_payload.res 2>nul

echo.
echo ============================================================
echo [SUCCESS] Built x86 DLL, x64 DLL, Config Tool and Setup EXE!
echo ============================================================
