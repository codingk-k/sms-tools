@echo off
setlocal
cd /d %~dp0\..

set CC=gcc
set CFLAGS=-Os -std=c99 -municode -finput-charset=UTF-8 -ffunction-sections -fdata-sections -Wall
set LDFLAGS=-Wl,--gc-sections -s
set LIBS=-lws2_32 -lcomctl32 -lcomdlg32 -ladvapi32 -lcrypt32 -lgdi32 -luser32 -lkernel32 -lshell32
set INCS=-Isrc -Ires

set SRCS=src\main.c src\util\util.c src\core\smgp_msg.c src\core\smgp_codec.c src\net\net_session.c src\mock\mock_engine.c src\ui\ui_common.c src\ui\ui_connect.c src\ui\ui_compose.c src\ui\ui_traffic.c src\ui\ui_mock.c src\ui\ui_config.c src\ui\ui_log.c src\ui\ui_dialogs.c

echo Compiling...
%CC% %CFLAGS% %INCS% %SRCS% res\app.rc -o smgp_tester.exe %LDFLAGS% %LIBS%
if errorlevel 1 (
    echo Build FAILED.
    exit /b 1
)
echo Build OK: smgp_tester.exe
endlocal
