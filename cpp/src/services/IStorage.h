#pragma once
// Абстракція сховища. Бібліотека й UI не знають, ЯК саме зберігаються дані:
// JSON сьогодні, CSV або SQLite завтра — достатньо нової реалізації IStorage.
#include <string>
#include <vector>

#include "models/GameEntry.h"

struct LoadResult {
    std::vector<GamePtr> games;
    std::vector<std::string> warnings;  // записи, які не вдалося прочитати
};

class IStorage {
public:
    virtual ~IStorage() = default;
    virtual LoadResult load() = 0;
    virtual void save(const std::vector<GamePtr>& games) = 0;
    virtual std::string location() const = 0;
};
