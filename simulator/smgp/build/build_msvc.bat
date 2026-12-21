@echo off
setlocal
cd /d %~dp0\..

where cl >nul 2>nul
if errorlevel 1 (
    echo MSVC cl.exe not found. Run this from a "Developer Command Prompt for VS".
    exit /b 1
)

set CFLAGS=/nologo /O1 /GL /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /I src /I res /utf-8
set LDFLAGS=/LTCG /OPT:REF /OPT:ICF /SUBSYSTEM:WINDOWS /MACHINE:X64
set LIBS=ws2_32.lib comctl32.lib comdlg32.lib advapi32.lib crypt32.lib gdi32.lib user32.lib kernel32.lib shell32.lib

set SRCS=src\main.c src\util\util.c src\core\smgp_msg.c src\core\smgp_codec.c src\net\net_session.c src\mock\mock_engine.c src\ui\ui_common.c src\ui\ui_connect.c src\ui\ui_compose.c src\ui\ui_traffic.c src\ui\ui_mock.c src\ui\ui_config.c src\ui\ui_log.c src\ui\ui_dialogs.c

echo Compiling resources...
rc /nologo /fo app.res res\app.rc
if errorlevel 1 exit /b 1

echo Compiling sources...
cl %CFLAGS% /c %SRCS%
if errorlevel 1 (
    echo Build FAILED.
    exit /b 1
)

echo Linking...
link /nologo %LDFLAGS% /out:smgp_tester.exe *.obj app.res %LIBS%
if errorlevel 1 (
    echo Link FAILED.
    exit /b 1
)
del /q *.obj >nul 2>nul
echo Build OK: smgp_tester.exe
endlocal
