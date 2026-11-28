@echo off
REM Build the Atlas-enabled OpenYAMM and refresh the runnable twin.
REM
REM Two artefacts come out of this, and they are NOT interchangeable:
REM
REM   build-atlas\game\openyamm.exe   3 GB, keeps symbols. gdb's target. Windows
REM                                   refuses to load a PE over 2 GB, so it cannot
REM                                   be run.
REM   build-atlas\game\oy_run.exe     50 MB, stripped. The one to run and the one
REM                                   to copy into an install.
REM
REM The objcopy step is here for a reason: ninja rebuilds openyamm.exe but knows
REM nothing about oy_run.exe, so without this the stripped twin silently keeps an
REM older build while openyamm.exe moves on. Two things "updating" at different
REM times is exactly what that looks like from the outside.
REM
REM Optional argument, passed through: "clean" does a full rebuild first.

setlocal
cd /d "%~dp0"

set CLEAN=
if /I "%~1"=="clean" set CLEAN=1

set BASH=C:\msys64\usr\bin\bash.exe

"%BASH%" -lc "export MSYSTEM=UCRT64; export CHERE_INVOKING=1; source /etc/profile; cd \"$(cygpath -u '%CD%')\" && cmake --build build-atlas --target openyamm --parallel 8"

if errorlevel 1 (
  echo.
  echo BUILD FAILED - oy_run.exe was NOT refreshed, it still holds the last good build.
  exit /b 1
)

"%BASH%" -lc "export MSYSTEM=UCRT64; export CHERE_INVOKING=1; source /etc/profile; cd \"$(cygpath -u '%CD%')/build-atlas/game\" && /c/msys64/ucrt64/bin/objcopy.exe --only-keep-debug openyamm.exe openyamm.dbg && /c/msys64/ucrt64/bin/objcopy.exe --strip-debug openyamm.exe oy_run.exe"

if errorlevel 1 (
  echo.
  echo objcopy FAILED - oy_run.exe still holds the previous build.
  exit /b 1
)

echo.
echo Done.
for %%F in (build-atlas\game\oy_run.exe) do echo   oy_run.exe   %%~zF bytes   %%~tF
echo.
echo Copy build-atlas\game\oy_run.exe into the install to deploy it.
