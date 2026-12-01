@echo off
setlocal
rem Opens the native N3 settings launcher with the development paths.
rem Extra arguments (for example -Profile name or -Configuration Release) are forwarded.
where pwsh >nul 2>nul
if errorlevel 1 (
  set "N3_PS=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
) else (
  set "N3_PS=pwsh"
)
"%N3_PS%" -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\launch.ps1" -Settings %*
if errorlevel 1 (
  echo.
  echo N3 settings launcher failed. Review the message above.
  pause
)
