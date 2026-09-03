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
"%~dp0gitPrime.exe" /register
if errorlevel 1 exit /b %errorlevel%

set "GITPRIME_EXE=%~dp0gitPrime.exe"
set "GITPRIME_DIR=%~dp0"
set "GITPRIME_ICON=%~dp0icons\gitPrime.ico"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference = 'Stop'; $programs = [Environment]::GetFolderPath('Programs'); $dir = Join-Path $programs 'gitPrime'; New-Item -ItemType Directory -Force -Path $dir | Out-Null; $linkPath = Join-Path $dir 'gitPrime Commit.lnk'; $shell = New-Object -ComObject WScript.Shell; $shortcut = $shell.CreateShortcut($linkPath); $shortcut.TargetPath = $env:GITPRIME_EXE; $shortcut.Arguments = 'commithere'; $shortcut.WorkingDirectory = $env:GITPRIME_DIR; $shortcut.Description = 'Open gitPrime Commit for the active Explorer folder'; $shortcut.IconLocation = $env:GITPRIME_ICON + ',0'; $shortcut.Save(); $bytes = [IO.File]::ReadAllBytes($linkPath); if ($bytes.Length -lt 76 -or $bytes[0] -ne 0x4c) { throw 'Unexpected shell shortcut format.' }; $bytes[64] = 0x0d; $bytes[65] = 0x06; [IO.File]::WriteAllBytes($linkPath, $bytes)"
if errorlevel 1 exit /b %errorlevel%

echo Created gitPrime Commit shortcut hotkey: Ctrl+Alt+Enter
exit /b 0
