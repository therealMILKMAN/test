@echo off
setlocal
cd /d "%~dp0"

set "PROJECT=%~dp0OffeneWeite\OffeneWeite.uproject"
set "OUTPUT=%~dp0OffeneWeite\Build\Windows"
set "UAT="

if defined UE_ROOT if exist "%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat" set "UAT=%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat"
if not defined UAT if exist "C:\not epic\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat" set "UAT=C:\not epic\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat"
if not defined UAT if exist "%ProgramFiles%\Epic Games\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat" set "UAT=%ProgramFiles%\Epic Games\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat"

if not exist "%PROJECT%" (
  echo Projektdatei nicht gefunden: %PROJECT%
  pause
  exit /b 1
)
if not defined UAT (
  echo Unreal Engine 5.9 wurde nicht gefunden.
  echo Setze UE_ROOT auf den Engine-Ordner, zum Beispiel:
  echo set UE_ROOT=C:\not epic\UE_5.9
  pause
  exit /b 1
)

if not exist "%~dp0OffeneWeite\Source\OffeneWeite\OffeneWeiteHUD.cpp" (
  echo C++-Quellen fehlen. Bitte das vollstaendige Projektpaket entpacken.
  pause
  exit /b 1
)

if not exist "%OUTPUT%" mkdir "%OUTPUT%"
echo Paketierung fuer Windows 64-bit startet. Das kann einige Minuten dauern.
echo Unreal: %UAT%
echo Ausgabe: %OUTPUT%
call "%UAT%" BuildCookRun -project="%PROJECT%" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory="%OUTPUT%"
set "BUILD_RESULT=%ERRORLEVEL%"

if not "%BUILD_RESULT%"=="0" (
  echo.
  echo Paketierung fehlgeschlagen. Buildlog: %%LOCALAPPDATA%%\UnrealBuildTool\Log.txt
  echo Fehlercode: %BUILD_RESULT%
  pause
  exit /b %BUILD_RESULT%
)

echo.
echo Paketierung erfolgreich. Suche OffeneWeite.exe im Ausgabeordner und gib den gesamten Spielordner weiter:
echo %OUTPUT%
pause
exit /b 0
