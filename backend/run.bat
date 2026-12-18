@echo off
chcp 65001 >nul
cd /d "%~dp0"

set PORT=%1
if "%PORT%"=="" set PORT=8080

if not exist ams.exe (
  echo [INFO] ams.exe not found, building first...
  gcc -std=c11 -Wall -O2 -o ams.exe main.c cjson.c storage.c entities.c db.c account.c business.c http_server.c -lws2_32
  if errorlevel 1 (
    echo [ERROR] Build failed. Please check GCC setup.
    pause
    exit /b 1
  )
  echo [INFO] Build OK.
)

echo ============================================
echo  Academic Management System
echo  URL : http://127.0.0.1:%PORT%/
echo  Stop: press Ctrl+C or close this window
echo ============================================
echo.
ams.exe %PORT%

pause
