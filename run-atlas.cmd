@echo off
REM Launch the Atlas-enabled OpenYAMM build for testing.
REM oy_run.exe is the stripped, runnable twin of the 3 GB symbol build
REM (openyamm.exe); Windows will not load a PE over 2 GB, so run this one.
REM
REM --asset-root  : installed game data
REM --extra-mount : assets_dev. The installed packs carry no atlas data, and the
REM                 dev overlay also supplies the journal.yml with the Atlas button.
REM --user-data   : a throwaway profile, so real saves are untouched. This is where
REM                 the Interactive Atlas toggle (interactive_atlas) lives.
REM
REM Optional first argument selects the world: mm6 (default), mm7 or mm8.

cd /d "Z:\workspace\AI\openyamm"

set WORLD=%1
if "%WORLD%"=="" set WORLD=mm6

echo Launching OpenYAMM (world=%WORLD%) with Interactive Atlas data...
echo.
echo To open the Atlas: the main menu shows "Interactive Atlas: On", then load a
echo game and press Atlas in the top right of the journal's Map tab.
echo.

"Z:\workspace\AI\openyamm\build-atlas\game\oy_run.exe" ^
  --asset-root "Z:/Games/DungeonCrawlers/OpenYAMM/app/3.4" ^
  --extra-mount "Z:/workspace/AI/openyamm/assets_dev" ^
  --world %WORLD% ^
  --user-data "Z:/workspace/AI/openyamm/atlas-test"

echo.
echo Exited with code %ERRORLEVEL%.
pause
