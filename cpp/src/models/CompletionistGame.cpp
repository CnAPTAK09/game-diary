#include "models/CompletionistGame.h"

#include <cmath>

#include "models/GameVisitor.h"

void CompletionistGame::setAchievements(int unlocked, int total) {
    if (total < 1 || total > 5000) throw ValidationError("Загальна кількість досягнень має бути 1–5000");
    if (unlocked < 0) throw ValidationError("Кількість відкритих досягнень не може бути від'ємною");
    if (unlocked > total) throw ValidationError("Відкритих досягнень не може бути більше, ніж усього");
    unlocked_ = unlocked;
    total_ = total;
}

std::string CompletionistGame::statusLabel() const {
    return isPlatinum() ? "100% / Платина" : "Комплішн";
}

std::string CompletionistGame::summary() const {
    return "Досягнення " + std::to_string(unlocked_) + "/" + std::to_string(total_) + " (" +
           std::to_string(static_cast<int>(std::lround(progressPercent()))) + "%) · " +
           formatHours(hours());
}

double CompletionistGame::progressPercent() const {
    return 100.0 * unlocked_ / total_;
}

double CompletionistGame::completionPoints() const {
    // Комплішн «важить» більше: до +0.5 очка за відкриті досягнення.
    return GameEntry::completionPoints() + 0.5 * unlocked_ / total_;
}

std::vector<std::pair<std::string, std::string>> CompletionistGame::details() const {
    auto rows = GameEntry::details();
    rows.emplace_back("Досягнення", std::to_string(unlocked_) + " з " + std::to_string(total_));
    rows.emplace_back("Платина", isPlatinum() ? "так" : "ні");
    return rows;
}

void CompletionistGame::validate() const {
    GameEntry::validate();
    if (total_ < 1 || unlocked_ < 0 || unlocked_ > total_)
        throw ValidationError("Некоректні дані про досягнення");
}

std::unique_ptr<GameEntry> CompletionistGame::clone() const {
    return std::make_unique<CompletionistGame>(*this);
}

void CompletionistGame::accept(GameVisitor& visitor) { visitor.visit(*this); }

void CompletionistGame::writeExtra(JsonValue& json) const {
    json.set("achievementsUnlocked", unlocked_);
    json.set("achievementsTotal", total_);
}

void CompletionistGame::readExtra(const JsonValue& json) {
    setAchievements(static_cast<int>(json.getNumber("achievementsUnlocked", 0)),
                    static_cast<int>(json.getNumber("achievementsTotal", 1)));
}
