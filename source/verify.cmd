@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not exist "%~dp0out\obj\Verify.exe" (
  echo Run build.cmd first.
  exit /b 1
)
if not "%~3"=="" exit /b 1
if not "%~2"=="" (
  if "%~1"=="" exit /b 1
  "%~dp0out\obj\Verify.exe" "%~dp0out\CW500-Tool.exe" "%~f1" "%~f2"
) else if "%~1"=="" (
  "%~dp0out\obj\Verify.exe" "%~dp0out\CW500-Tool.exe"
) else (
  "%~dp0out\obj\Verify.exe" "%~dp0out\CW500-Tool.exe" "%~f1"
)
exit /b %errorlevel%
