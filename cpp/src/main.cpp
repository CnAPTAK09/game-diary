// Щоденник пройдених ігор — C++17, консольна версія.
// Запуск:  GameDiary.exe            → дані у games.json поруч із поточною папкою
//          GameDiary.exe мій.json   → інший файл
#include <memory>
#include <string>

#include "services/JsonStorage.h"
#include "ui/ConsoleApp.h"
#include "ui/ConsoleIO.h"

int main(int argc, char* argv[]) {
    ui::ConsoleIO::init();

    std::string path = argc > 1 ? argv[1] : "games.json";
    ConsoleApp app(std::make_unique<JsonStorage>(path));   // залежність передаємо ззовні
    return app.run();
}
