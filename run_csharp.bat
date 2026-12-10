@echo off
chcp 65001 >nul
cd /d "%~dp0"
where dotnet >nul 2>nul || (echo [!] Не знайдено .NET SDK. Встановіть .NET 8 SDK: https://dotnet.microsoft.com/download & pause & exit /b 1)
if not exist games.json copy sample-games.json games.json >nul
echo Збираю і запускаю C#-версію (перший раз може тривати хвилину)...
dotnet run --project csharp\GameDiary.Wpf\GameDiary.Wpf.csproj -- "%~dp0games.json"
if errorlevel 1 pause
