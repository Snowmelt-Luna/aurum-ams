@echo off
chcp 65001 >nul
echo Building Academic Management System...
gcc -std=c11 -Wall -O2 -o ams.exe main.c cjson.c storage.c entities.c db.c account.c business.c http_server.c -lws2_32
if errorlevel 1 (
  echo BUILD FAILED
) else (
  echo BUILD OK - run: ams.exe [port]
)
pause
