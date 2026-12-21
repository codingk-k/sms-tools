@echo off
setlocal
cd /d %~dp0\..

rem Zig cc (works even without a standalone MinGW/MSVC install).
rem Install: pip install ziglang   -> zig.exe is in <python>\Lib\site-packages\ziglang\

set ZIG=zig
where %ZIG% >nul 2>nul
if errorlevel 1 (
    for /f "delims=" %%i in ('python -c "import ziglang,os;print(os.path.join(os.path.dirname(ziglang.__file__),'zig.exe'))"') do set ZIG=%%i
)

if not exist "%ZIG%" (
    echo zig.exe not found. Run: pip install ziglang
    exit /b 1
)

set CFLAGS=-target x86_64-windows-gnu -Os -std=c99 -finput-charset=UTF-8 -DUNICODE -D_UNICODE -I src -I res
set LIBS=-lws2_32 -lcomctl32 -lcomdlg32 -ladvapi32 -lcrypt32 -lgdi32 -luser32 -lkernel32 -lshell32
set SRCS=src\main.c src\util\util.c src\core\smgp_msg.c src\core\smgp_codec.c src\net\net_session.c src\mock\mock_engine.c src\ui\ui_common.c src\ui\ui_connect.c src\ui\ui_compose.c src\ui\ui_traffic.c src\ui\ui_mock.c src\ui\ui_config.c src\ui\ui_log.c src\ui\ui_dialogs.c

echo Building with zig cc...
"%ZIG%" cc %CFLAGS% %SRCS% -Wl,--subsystem,windows %LIBS% -o smgp_tester.exe
if errorlevel 1 (
    echo Build FAILED.
    exit /b 1
)
echo Build OK: smgp_tester.exe
endlocal
