#include "services/GameLibrary.h"

#include <algorithm>
#include <stdexcept>

#include "core/TextUtil.h"

void GameLibrary::add(GamePtr game) {
    if (!game) throw std::invalid_argument("Порожній запис");
    game->validate();
    games_.push_back(std::move(game));
}

bool GameLibrary::remove(const std::string& id) {
    auto it = std::find_if(games_.begin(), games_.end(),
                           [&](const GamePtr& g) { return g->id() == id; });
    if (it == games_.end()) return false;
    games_.erase(it);
    return true;
}

void GameLibrary::replace(const std::string& id, GamePtr updated) {
    if (!updated) throw std::invalid_argument("Порожній запис");
    updated->validate();
    for (auto& g : games_) {
        if (g->id() == id) {
            g = std::move(updated);   // старий об'єкт звільняється автоматично
            return;
        }
    }
    throw std::out_of_range("Запис не знайдено");
}

const GameEntry* GameLibrary::find(const std::string& id) const {
    for (const auto& g : games_)
        if (g->id() == id) return g.get();
    return nullptr;
}

std::vector<const GameEntry*> GameLibrary::all() const {
    std::vector<const GameEntry*> out;
    out.reserve(games_.size());
    for (const auto& g : games_) out.push_back(g.get());
    return out;
}

std::vector<const GameEntry*> GameLibrary::query(const GameQuery& q) const {
    std::vector<const GameEntry*> out;
    const std::string needle = text::trim(q.search);

    for (const auto& g : games_) {
        if (!needle.empty() && !text::containsIgnoreCase(g->title(), needle)) continue;
        if (q.platform && g->platform() != *q.platform) continue;
        if (q.kind && g->kind() != *q.kind) continue;
        out.push_back(g.get());
    }

    auto byDateDesc = [](const GameEntry* a, const GameEntry* b) { return a->finishedOn() > b->finishedOn(); };

    switch (q.sort) {
        case SortOrder::DateDesc:
            std::stable_sort(out.begin(), out.end(), byDateDesc);
            break;
        case SortOrder::DateAsc:
            std::stable_sort(out.begin(), out.end(),
                             [](auto a, auto b) { return a->finishedOn() < b->finishedOn(); });
            break;
        case SortOrder::RatingDesc:
            std::stable_sort(out.begin(), out.end(), [&](auto a, auto b) {
                if (a->rating() != b->rating()) return a->rating() > b->rating();
                return byDateDesc(a, b);
            });
            break;
        case SortOrder::RatingAsc:
            std::stable_sort(out.begin(), out.end(), [&](auto a, auto b) {
                if (a->rating() != b->rating()) return a->rating() < b->rating();
                return byDateDesc(a, b);
            });
            break;
        case SortOrder::TitleAsc:
            std::stable_sort(out.begin(), out.end(), [](auto a, auto b) {
                return text::toLower(a->title()) < text::toLower(b->title());
            });
            break;
    }
    return out;
}
