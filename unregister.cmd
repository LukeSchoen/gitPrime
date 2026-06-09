@echo off
setlocal

if not exist "%~dp0gitPrime.exe" (
  echo gitPrime.exe not found in %~dp0
  exit /b 1
)

net session >nul 2>&1
if not errorlevel 1 goto run

powershell -NoProfile -ExecutionPolicy Bypass -Command "$p = Start-Process -FilePath '%~f0' -Verb RunAs -Wait -PassThru; exit $p.ExitCode"
exit /b %errorlevel%

:run
"%~dp0gitPrime.exe" /unregister
exit /b %errorlevel%
