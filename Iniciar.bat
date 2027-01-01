@echo off
setlocal
cd /d "%~dp0"
set "UE=%~1"
if not defined UE set "UE=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" (
 echo Informe a pasta do Unreal 5.9, por exemplo D:\Epic\UE_5.9
 set /p "UE=Pasta: "
)
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" (
 echo Pasta do Unreal nao localizada. Consulte LEIA-ME.md.
 pause
 exit /b 1
)
call "%UE%\Engine\Build\BatchFiles\Build.bat" CaisAmbarEditor Win64 Development -Project="%CD%\CaisAmbar.uproject" -WaitMutex
if errorlevel 1 (
 echo Falha ao compilar. Veja o primeiro erro acima.
 pause
 exit /b 1
)
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\CaisAmbar.uproject" -game -windowed -ResX=1440 -ResY=810 -log
