@echo off
setlocal

set "CPC_EXE=%~dp0cpc.exe"

if not exist "%CPC_EXE%" (
  echo cpc.exe not found in %~dp0
  exit /b 1
)

set "SHIM_DIR=%~dp0cpc_shims"
set "SHIM_INC=-I%SHIM_DIR% -I%SHIM_DIR%\\winapi"
set "SHIM_LIB=-L%SHIM_DIR%\\lib"

"%CPC_EXE%" -std=c11 -O2 -DUNICODE -D_UNICODE -municode -I%~dp0 %SHIM_INC% %SHIM_LIB% -x c "%~dp0src\main.c" -ladvapi32 -lcomctl32 -lshell32 -lshlwapi -luser32 -lgdi32 -lole32 -loleaut32 -lwindowscodecs -ldwmapi -o "%~dp0gitPrime.exe"
if errorlevel 1 (
  echo Build failed.
  exit /b 1
)

call :build_shell_extension
if errorlevel 2 (
  echo gitPrimeShell.dll is locked; releasing shell extension hosts and retrying.
  call :release_shell_extension_hosts
  call :build_shell_extension
)
if errorlevel 2 (
  echo gitPrimeShell.dll is still locked; restarting Explorer and retrying.
  call :restart_explorer_for_locked_shell_extension
  call :build_shell_extension
)
if errorlevel 1 (
  echo gitPrimeShell.dll build failed.
  echo Build failed.
  exit /b 1
)

echo Build succeeded: gitPrime.exe and gitPrimeShell.dll
exit /b 0

:build_shell_extension
set "SHELL_DLL=%~dp0gitPrimeShell.dll"
set "SHELL_NEW=%~dp0gitPrimeShell.new.dll"
set "SHELL_NEW_DEF=%~dp0gitPrimeShell.new.def"
del "%SHELL_NEW%" >nul 2>&1
del "%SHELL_NEW_DEF%" >nul 2>&1
"%CPC_EXE%" -std=c11 -O2 -DUNICODE -D_UNICODE %SHIM_INC% %SHIM_LIB% -shared -x c "%~dp0shell_extension.c" -ladvapi32 -lshell32 -lshlwapi -luser32 -lgdi32 -lole32 -o "%SHELL_NEW%"
if errorlevel 1 exit /b 1
move /Y "%SHELL_NEW%" "%SHELL_DLL%" >nul 2>&1
if errorlevel 1 exit /b 2
del "%SHELL_NEW_DEF%" >nul 2>&1
exit /b 0

:release_shell_extension_hosts
if exist "%~dp0gitPrime.exe" (
  "%~dp0gitPrime.exe" /unregister >nul 2>&1
)
taskkill /F /IM dllhost.exe >nul 2>&1
exit /b 0

:restart_explorer_for_locked_shell_extension
taskkill /F /IM explorer.exe >nul 2>&1
powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Sleep -Seconds 1" >nul 2>&1
powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process explorer.exe" >nul 2>&1
exit /b 0
