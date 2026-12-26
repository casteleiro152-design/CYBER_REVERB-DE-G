@echo off
echo ============================================
echo   COMPILANDO CYBER REVERB (VST3 - x64)
echo ============================================
echo.

where cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo [ERROR] CMake no esta instalado o no esta en el PATH.
    pause
    exit /b 1
)

echo [1/2] Configurando proyecto con Visual Studio 2022...
cmake -B build -G "Visual Studio 17 2022" -A x64
if %errorlevel% neq 0 (
    echo [ERROR] Fallo la configuracion de CMake.
    pause
    exit /b 1
)

echo [2/2] Compilando VST3 en modo Release...
cmake --build build --config Release --target CyberReverb_VST3 --parallel
if %errorlevel% neq 0 (
    echo [ERROR] Fallo la compilacion.
    pause
    exit /b 1
)

echo.
echo ============================================
echo   COMPILACION COMPLETADA CON EXITO!
echo ============================================
echo Tu plugin esta en:
echo build\CyberReverb_artefacts\Release\VST3\Cyber Reverb.vst3
echo.
pause
