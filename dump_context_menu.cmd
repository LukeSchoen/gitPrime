@echo off
setlocal

if "%~1"=="" (
  powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0dump_context_menu.ps1" -Path "%cd%"
  goto :eof
)

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0dump_context_menu.ps1" -Path "%~1"
