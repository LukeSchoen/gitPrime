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
set "GITPRIME_UNREGISTER_EXIT=%errorlevel%"

powershell -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference = 'Stop'; $programs = [Environment]::GetFolderPath('Programs'); $dir = Join-Path $programs 'gitPrime'; $linkPath = Join-Path $dir 'gitPrime Commit.lnk'; if (Test-Path -LiteralPath $linkPath) { Remove-Item -LiteralPath $linkPath -Force }; if ((Test-Path -LiteralPath $dir) -and -not (Get-ChildItem -LiteralPath $dir -Force | Select-Object -First 1)) { Remove-Item -LiteralPath $dir -Force }"
if errorlevel 1 exit /b %errorlevel%

if "%GITPRIME_UNREGISTER_EXIT%"=="0" (
  echo Removed gitPrime Commit shortcut hotkey.
)
exit /b %GITPRIME_UNREGISTER_EXIT%
