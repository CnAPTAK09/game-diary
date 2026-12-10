#pragma once
// Колекція записів щоденника. Володіє об'єктами через unique_ptr і зберігає їх
// як вказівники на БАЗОВИЙ клас — це і є «єдина поліморфна колекція».
// Назовні віддає лише const GameEntry* (спостерігачі без права володіння).
#include <optional>
#include <string>
#include <vector>

#include "models/GameEntry.h"

enum class SortOrder { DateDesc, DateAsc, RatingDesc, RatingAsc, TitleAsc };

struct GameQuery {
    std::string search;                  // підрядок у назві (без урахування регістру)
    std::optional<Platform> platform;    // фільтр за платформою
    std::optional<GameKind> kind;        // фільтр за статусом/типом
    SortOrder sort = SortOrder::DateDesc;
};

class GameLibrary {
public:
    void add(GamePtr game);
    bool remove(const std::string& id);
    void replace(const std::string& id, GamePtr updated);  // кидає, якщо id не знайдено

    const GameEntry* find(const std::string& id) const;
    std::vector<const GameEntry*> all() const;
    std::vector<const GameEntry*> query(const GameQuery& q) const;

    std::size_t size() const { return games_.size(); }
    bool empty() const { return games_.empty(); }

    const std::vector<GamePtr>& entries() const { return games_; }
    void setEntries(std::vector<GamePtr> games) { games_ = std::move(games); }

private:
    std::vector<GamePtr> games_;
};
