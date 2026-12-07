@echo off
setlocal DisableDelayedExpansion
cd /d "%~dp0"
set "CLI=arduino-cli.exe"
where arduino-cli.exe >nul 2>&1
if not errorlevel 1 goto cli_ok
set "CLI=%ProgramFiles%\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
if exist "%CLI%" goto cli_ok
set "CLI=%LOCALAPPDATA%\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
if exist "%CLI%" goto cli_ok
set "CLI="
set /p "CLI=Caminho completo do arduino-cli.exe (sem aspas): "
if not defined CLI goto fail
if not exist "%CLI%" goto fail
:cli_ok
set "FQBN=esp32:esp32:esp32:CPUFreq=240,FlashMode=dio,FlashFreq=80,FlashSize=4M,PartitionScheme=huge_app,UploadSpeed=115200,PSRAM=disabled,DebugLevel=none,EraseFlash=none"
set "CFG=%USERPROFILE%\.arduinoIDE\arduino-cli.yaml"
echo Portas detectadas:
call :run_cli board list
echo.
set "PORT="
set /p "PORT=Porta do ESP32 (ex. COM3): "
rem Aceita somente COM seguido de digitos; evita entrada indevida.
powershell -NoProfile -Command "if ($env:PORT -notmatch '^COM[0-9]+$') { exit 1 }"
if errorlevel 1 goto fail
echo Feche o Monitor Serial do IDE antes de gravar.
echo Gravacao em %PORT% - sem apagar toda a Flash.
choice /C SN /N /M "Confirma gravacao (S/N)? "
if errorlevel 2 exit /b 0
if errorlevel 1 goto flash
goto fail
:flash
call :run_cli compile --fqbn "%FQBN%" --upload --port "%PORT%" .

if errorlevel 1 goto fail
echo.
echo Operacao concluida com sucesso.
pause
exit /b 0
:fail
echo.
echo Falha. Confira a mensagem acima, a instalacao do core ESP32 e as bibliotecas.
pause
exit /b 1
:run_cli
if exist "%CFG%" (
  "%CLI%" --config-file "%CFG%" %*
) else (
  "%CLI%" %*
)
exit /b %errorlevel%
