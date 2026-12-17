@echo off
setlocal
echo ============================================================
echo   Building Lumina Cinema Complex - C11 Backend Server
echo ============================================================

where gcc >nul 2>nul
if %ERRORLEVEL%==0 (
    echo [Compiler] Found GCC
    gcc -std=c11 -O2 -Wall -Wextra src\server.c src\billing.c src\json_util.c -o cinema_server.exe -lws2_32
    goto :done
)

where clang >nul 2>nul
if %ERRORLEVEL%==0 (
    echo [Compiler] Found Clang
    clang -std=c11 -O2 -Wall -Wextra src\server.c src\billing.c src\json_util.c -o cinema_server.exe -lws2_32
    goto :done
)

where cl >nul 2>nul
if %ERRORLEVEL%==0 (
    echo [Compiler] Found MSVC cl.exe
    cl /nologo /O2 /W3 src\server.c src\billing.c src\json_util.c /Fe:cinema_server.exe ws2_32.lib
    goto :done
)

echo [ERROR] No C compiler (gcc, clang, or cl) found in PATH!
echo Please install MinGW-w64 (WinLibs / MSYS2) or LLVM Clang and re-run build.bat.
exit /b 1

:done
if %ERRORLEVEL%==0 (
    echo [SUCCESS] Built cinema_server.exe
) else (
    echo [FAILED] Compilation returned an error.
    exit /b 1
)
