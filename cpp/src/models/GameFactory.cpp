#include "models/GameFactory.h"

#include <functional>
#include <map>
#include <stdexcept>

#include "models/CompletionistGame.h"
#include "models/DroppedGame.h"
#include "models/StoryGame.h"

namespace {

// Реєстр «ключ типу → функція-творець». Щоб додати новий тип запису,
// достатньо дописати один рядок сюди (принцип відкритості/закритості).
const std::map<std::string, std::function<GamePtr()>>& registry() {
    static const std::map<std::string, std::function<GamePtr()>> r = {
        {"story",         [] { return std::make_unique<StoryGame>(); }},
        {"completionist", [] { return std::make_unique<CompletionistGame>(); }},
        {"dropped",       [] { return std::make_unique<DroppedGame>(); }},
    };
    return r;
}

} // namespace

GamePtr GameFactory::create(GameKind kind) {
    switch (kind) {
        case GameKind::Story:         return create("story");
        case GameKind::Completionist: return create("completionist");
        case GameKind::Dropped:       return create("dropped");
    }
    throw std::invalid_argument("Невідомий тип запису");
}

GamePtr GameFactory::create(const std::string& typeKey) {
    auto it = registry().find(typeKey);
    if (it == registry().end()) throw std::invalid_argument("Невідомий тип запису: " + typeKey);
    return it->second();
}

GamePtr GameFactory::fromJson(const JsonValue& json) {
    GamePtr game = create(json.at("type").asString());
    game->loadFrom(json);
    return game;
}

const std::vector<GameKind>& GameFactory::allKinds() {
    static const std::vector<GameKind> kinds = {GameKind::Story, GameKind::Completionist, GameKind::Dropped};
    return kinds;
}

std::string GameFactory::kindLabel(GameKind kind) {
    switch (kind) {
        case GameKind::Story:         return "Main Story (сюжет)";
        case GameKind::Completionist: return "100% / Platinum";
        case GameKind::Dropped:       return "Dropped (покинуто)";
    }
    return "?";
}
