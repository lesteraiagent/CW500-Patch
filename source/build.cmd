@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "ZIG=zig.exe"
if not "%~1"=="" set "ZIG=%~f1"
set "CSC=%SystemRoot%\Microsoft.NET\Framework\v4.0.30319\csc.exe"
if not exist "%CSC%" (
  echo Cannot find the .NET Framework C# compiler. See README.md.
  exit /b 1
)
pushd "%~dp0src" || exit /b 1
if not exist "..\out\obj\" mkdir "..\out\obj" || goto fail
"%ZIG%" version >"..\out\obj\zig-version.txt" || goto version
set "ZIG_VERSION="
set /p ZIG_VERSION=<"..\out\obj\zig-version.txt"
if not "%ZIG_VERSION%"=="0.14.1" goto version
echo [1/3] Building the x86 adapter with Zig 0.14.1 ...
"%ZIG%" cc -target x86-windows-gnu -Wall -Werror -O2 -g0 -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-function-sections -fno-data-sections -fno-ident -c cw500.c -o "..\out\obj\cw500.obj" || goto fail
echo [2/3] Building the local installer and verifier ...
"%CSC%" /nologo /noconfig /target:winexe /platform:anycpu /codepage:65001 /optimize+ /warnaserror+ /resource:Runtime.sha256,Runtime.sha256 /r:System.dll /r:System.Core.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:System.Web.Extensions.dll /r:Microsoft.CSharp.dll "/out:..\out\obj\CW500-Tool.exe" "/resource:..\out\obj\cw500.obj,cw500.obj" Window.cs Installer.cs Profile.cs Recipe.cs || goto fail
"%CSC%" /nologo /noconfig /target:exe /platform:anycpu /codepage:65001 /optimize+ /warnaserror+ /r:System.dll /r:System.Core.dll "/out:..\out\obj\Verify.exe" "..\tests\Verify.cs" || goto fail
echo [3/3] Checking the built tool without launching IMI Camera ...
"..\out\obj\Verify.exe" "..\out\obj\CW500-Tool.exe" || goto fail
copy /y "..\README.md" "..\out\README.md" >nul || goto fail
copy /y "..\LICENSE.md" "..\out\LICENSE.md" >nul || goto fail
copy /y "..\out\obj\CW500-Tool.exe" "..\out\CW500-Tool.exe" >nul || goto fail
popd
echo PASS  out\CW500-Tool.exe is ready. Keep out private.
exit /b 0
:version
echo Expected Zig 0.14.1. Use build.cmd "C:\path\to\zig.exe" or add it to PATH.
:fail
popd
echo BUILD FAILED. Do not use any previous output.
exit /b 1
