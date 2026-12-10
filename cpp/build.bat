@echo off
chcp 65001 >nul
REM Збірка без CMake (MinGW-w64 g++ 9+). Запускати з папки cpp.
g++ -std=c++17 -O2 -Wall -Wextra -Isrc ^
    src\core\Date.cpp src\core\Json.cpp src\core\TextUtil.cpp src\main.cpp ^
    src\models\CompletionistGame.cpp src\models\DroppedGame.cpp src\models\GameEntry.cpp ^
    src\models\GameFactory.cpp src\models\Platform.cpp src\models\StoryGame.cpp ^
    src\services\GameLibrary.cpp src\services\JsonStorage.cpp src\services\Statistics.cpp ^
    src\ui\ConsoleApp.cpp src\ui\ConsoleIO.cpp ^
    -o GameDiary.exe
if errorlevel 1 (
    echo.
    echo Помилка збірки.
    pause
    exit /b 1
)
echo Готово: GameDiary.exe
