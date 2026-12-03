@echo off
rem NBMODES-IC8TEM - ripara Microsoft Edge / WebView2 (serve alla chat EME). Chiede i permessi di amministratore.
net session >nul 2>&1
if %errorlevel% neq 0 (
  if "%~1"=="" (
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  ) else (
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -ArgumentList '%*' -Verb RunAs"
  )
  exit /b
)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0RiparaWebView2.ps1" %*
pause
