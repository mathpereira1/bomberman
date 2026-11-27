@echo off
REM Riscplay Studio + Bomberman. GCC instalado em %USERPROFILE%\.local\xPacks
cd /d "%~dp0"
if "%CROSS_COMPILE%"=="" set "CROSS_COMPILE=%USERPROFILE%\.local\xPacks\riscv-none-elf-gcc\15.2.0-1\bin\riscv-none-elf-"
python games\bomberman\tools\build.py
python server.py %*
pause
