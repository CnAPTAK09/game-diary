#include "services/JsonStorage.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "models/GameFactory.h"

namespace fs = std::filesystem;

JsonStorage::JsonStorage(std::string path) : path_(std::move(path)) {}

LoadResult JsonStorage::load() {
    LoadResult result;
    fs::path p = fs::u8path(path_);
    if (!fs::exists(p)) return result;               // перший запуск — порожній щоденник

    std::ifstream in(p, std::ios::binary);
    if (!in) throw std::runtime_error("Не вдалося відкрити файл " + path_);
    std::stringstream buffer;
    buffer << in.rdbuf();

    JsonValue root;
    try {
        root = JsonValue::parse(buffer.str());
    } catch (...) {
        // Файл пошкоджено: робимо резервну копію, щоб наступне збереження її не знищило.
        std::error_code ec;
        fs::path backup = p;
        backup += ".broken.bak";
        fs::copy_file(p, backup, fs::copy_options::overwrite_existing, ec);
        throw;
    }
    const JsonValue& list = root.isArray() ? root : root.at("games");

    int index = 0;
    for (const JsonValue& item : list.items()) {
        ++index;
        try {
            result.games.push_back(GameFactory::fromJson(item));   // поліморфне створення
        } catch (const std::exception& e) {
            result.warnings.push_back("Запис #" + std::to_string(index) + " пропущено: " + e.what());
        }
    }
    return result;
}

void JsonStorage::save(const std::vector<GamePtr>& games) {
    JsonValue root = JsonValue::object();
    root.set("version", 1);
    JsonValue list = JsonValue::array();
    for (const auto& g : games) list.push(g->toJson());          // поліморфна серіалізація
    root.set("games", std::move(list));

    // Пишемо у тимчасовий файл і лише потім підміняємо — щоб не зіпсувати дані при збої.
    fs::path target = fs::u8path(path_);
    fs::path tmp = target;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) throw std::runtime_error("Не вдалося записати файл " + path_);
        out << root.dump(2) << '\n';
    }
    std::error_code ec;
    fs::rename(tmp, target, ec);
    if (ec) {                       // запасний варіант для старих файлових систем
        fs::remove(target, ec);
        fs::rename(tmp, target);
    }
}
