@echo off
setlocal DisableDelayedExpansion
powershell.exe -NoProfile -NonInteractive -File "%~dp0CopyExamples.ps1" "%~1"
exit /b %errorlevel%
