#include "models/StoryGame.h"

#include "models/GameVisitor.h"

std::string StoryGame::statusLabel() const {
    return dlcCompleted_ ? "Сюжет + DLC" : "Сюжет";
}

std::string StoryGame::summary() const {
    std::string s = "Сюжет пройдено · " + formatHours(hours());
    if (dlcCompleted_) s += " · з DLC";
    return s;
}

double StoryGame::completionPoints() const {
    // Базове очко за проходження + бонус за доповнення.
    return GameEntry::completionPoints() + (dlcCompleted_ ? 0.25 : 0.0);
}

std::vector<std::pair<std::string, std::string>> StoryGame::details() const {
    auto rows = GameEntry::details();             // спершу спільні поля бази
    rows.emplace_back("DLC", dlcCompleted_ ? "пройдено" : "ні");
    return rows;
}

std::unique_ptr<GameEntry> StoryGame::clone() const {
    return std::make_unique<StoryGame>(*this);
}

void StoryGame::accept(GameVisitor& visitor) { visitor.visit(*this); }

void StoryGame::writeExtra(JsonValue& json) const {
    json.set("dlcCompleted", dlcCompleted_);
}

void StoryGame::readExtra(const JsonValue& json) {
    dlcCompleted_ = json.getBool("dlcCompleted", false);
}
