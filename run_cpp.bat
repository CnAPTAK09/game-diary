@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"

REM Спершу шукаємо свіжий MinGW, вбудований у CLion (старий g++ з PATH не знає C++17).
for /d %%D in ("%ProgramFiles%\JetBrains\CLion*") do if exist "%%D\bin\mingw\bin\g++.exe" set "CLION_MINGW=%%D\bin\mingw\bin"
if defined CLION_MINGW set "PATH=%CLION_MINGW%;%PATH%"
if defined CLION_MINGW echo Компілятор: MinGW з CLion
where g++ >nul 2>nul || (echo [!] Не знайдено g++. Встановіть MinGW-w64 9+ або CLion. & pause & exit /b 1)
g++ --version | findstr /n "^" | findstr "^1:"

if not exist games.json copy sample-games.json games.json >nul
echo Збираю C++-версію...
pushd cpp
g++ -std=c++17 -O2 -Isrc ^
    src\core\Date.cpp src\core\Json.cpp src\core\TextUtil.cpp src\main.cpp ^
    src\models\CompletionistGame.cpp src\models\DroppedGame.cpp src\models\GameEntry.cpp ^
    src\models\GameFactory.cpp src\models\Platform.cpp src\models\StoryGame.cpp ^
    src\services\GameLibrary.cpp src\services\JsonStorage.cpp src\services\Statistics.cpp ^
    src\ui\ConsoleApp.cpp src\ui\ConsoleIO.cpp -o GameDiary.exe
if errorlevel 1 (popd & echo [!] Помилка збірки & pause & exit /b 1)
popd
cls
cpp\GameDiary.exe games.json
pause
