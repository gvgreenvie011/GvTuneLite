@echo off
REM Gv Tune Lite - compila o VST3 no Windows
REM Requisitos: Visual Studio 2022 (C++), CMake e Git instalados.
cd /d "%~dp0"
cmake -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto erro
cmake --build build --config Release --target GvTuneLite_VST3
if errorlevel 1 goto erro
echo.
echo Pronto! O plugin esta em:
echo   build\GvTuneLite_artefacts\Release\VST3\Gv Tune Lite.vst3
echo Copie essa pasta para C:\Program Files\Common Files\VST3\
pause
exit /b 0
:erro
echo.
echo Algo deu errado na compilacao. Veja as mensagens acima.
pause
exit /b 1
