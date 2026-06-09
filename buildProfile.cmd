@echo off
setlocal

set "SCRIPT_DIR=%~dp0"
if "%SCRIPT_DIR:~-1%"=="\" set "SCRIPT_DIR=%SCRIPT_DIR:~0,-1%"

set "CPC_SCRIPT=%SCRIPT_DIR%\build.cmd"

if not exist "%CPC_SCRIPT%" (
  echo Missing %CPC_SCRIPT%
  exit /b 1
)

powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$ErrorActionPreference='Stop';" ^
  "$cpc=[IO.Path]::GetFullPath('%CPC_SCRIPT%');" ^
  "function Run-Build([string]$name,[string]$path){ Write-Host ('Running {0} build...' -f $name); $sw=[Diagnostics.Stopwatch]::StartNew(); & $path; $ec=$LASTEXITCODE; $sw.Stop(); [pscustomobject]@{Name=$name;Seconds=[math]::Round($sw.Elapsed.TotalSeconds,3);Exit=$ec} };" ^
  "$t=Run-Build 'CPC' $cpc;" ^
  "Write-Host '';" ^
  "Write-Host 'Build timing summary';" ^
  "Write-Host ('  CPC:   {0}s (exit {1})' -f $t.Seconds, $t.Exit);" ^
  "if ($t.Exit -ne 0) { exit $t.Exit }; exit 0"

exit /b %errorlevel%
