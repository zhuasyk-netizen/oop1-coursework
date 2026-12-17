@echo off
chcp 65001 >nul
setlocal

rem ===== НАСТРОЙТЕ ПУТЬ К Qt (папка комплекта, где лежит bin\qmake.exe) =====
rem Пример для MinGW:  C:\Qt\6.7.2\mingw_64
rem Пример для MSVC:   C:\Qt\6.7.2\msvc2019_64
if "%QT_DIR%"=="" set "QT_DIR=C:\Qt\6.7.2\mingw_64"
rem ============================================================================

if not exist "%QT_DIR%\bin\windeployqt.exe" (
    echo Не найден Qt по пути %QT_DIR%
    echo Откройте этот файл и поправьте строку QT_DIR.
    pause
    exit /b 1
)

set "PATH=%QT_DIR%\bin;%PATH%"
rem для комплекта MinGW нужен компилятор из папки Qt\Tools (поправьте версию, если другая)
for /d %%D in ("%QT_DIR%\..\..\Tools\mingw*_64") do set "PATH=%%D\bin;%PATH%"
for /d %%D in ("%QT_DIR%\..\..\Tools\Ninja") do set "PATH=%%D;%PATH%"
for /d %%D in ("%QT_DIR%\..\..\Tools\CMake_64") do set "PATH=%%D\bin;%PATH%"

set "OUT=%~dp0dist\GeometricGun"
if exist "%~dp0build" rmdir /s /q "%~dp0build"
if exist "%~dp0dist" rmdir /s /q "%~dp0dist"

cmake -S "%~dp0." -B "%~dp0build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QT_DIR%"
if errorlevel 1 goto fail
cmake --build "%~dp0build"
if errorlevel 1 goto fail

mkdir "%OUT%"
copy "%~dp0build\GeometricGun.exe" "%OUT%\" >nul
windeployqt --release --no-translations "%OUT%\GeometricGun.exe"
if errorlevel 1 goto fail

echo.
echo Готово! Игра лежит в папке: %OUT%
echo Запускайте GeometricGun.exe из этой папки (всю папку можно копировать на другой компьютер).
pause
exit /b 0

:fail
echo.
echo Сборка не удалась. Скопируйте текст ошибки выше и пришлите мне.
pause
exit /b 1
