@echo off
setlocal
chcp 65001 >nul
title Fleut - compilar e instalar para Windows

echo.
echo  === Fleut: compilando el VST3 (la primera vez descarga JUCE, tarda unos minutos) ===
echo.

where cmake >nul 2>nul || (echo  Falta CMake. Instalalo desde https://cmake.org/download/ ^(marcar "Add to PATH"^) & goto :fin)
where git   >nul 2>nul || (echo  Falta Git. Instalalo desde https://git-scm.com/ & goto :fin)

cmake -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 (echo. & echo  Fallo la configuracion. Necesitas Visual Studio 2022 con "Desarrollo para el escritorio con C++". & goto :fin)

cmake --build build --config Release --target JugueteriaSynth_VST3
if errorlevel 1 (echo. & echo  Fallo la compilacion. & goto :fin)

set "SRC=build\JugueteriaSynth_artefacts\Release\VST3\Fleut.vst3"
set "DST=C:\Program Files\Common Files\VST3\Fleut.vst3"

echo.
echo  Instalando en: %DST%
xcopy /E /I /Y "%SRC%" "%DST%" >nul
if errorlevel 1 (
    echo.
    echo  No pude copiarlo ^(falta permiso de administrador^).
    echo  Cerra esta ventana y volve a abrir este archivo con clic derecho ^> Ejecutar como administrador,
    echo  o copia a mano la carpeta:  %SRC%
    echo  a:                          C:\Program Files\Common Files\VST3\
    goto :fin
)

echo.
echo  Listo. En FL Studio: Options ^> Manage plugins ^> Find installed plugins.
echo  Fleut aparece en el selector de instrumentos.

:fin
echo.
pause
