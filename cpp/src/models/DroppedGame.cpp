#include "models/DroppedGame.h"

#include "core/TextUtil.h"
#include "models/GameVisitor.h"

void DroppedGame::setStoppedAtPercent(int percent) {
    if (percent < 0 || percent > 99)
        throw ValidationError("Прогрес покинутої гри має бути 0–99%");
    stoppedAt_ = percent;
}

void DroppedGame::setDropReason(const std::string& reason) {
    std::string r = text::trim(reason);
    if (text::displayWidth(r) > 200) throw ValidationError("Причина задовга (максимум 200 символів)");
    reason_ = r;
}

std::string DroppedGame::summary() const {
    std::string s = "Покинуто на " + std::to_string(stoppedAt_) + "% · " + formatHours(hours());
    if (!reason_.empty()) s += " · " + reason_;
    return s;
}

double DroppedGame::completionPoints() const {
    // Не пройдена, але частковий прогрес усе одно трохи враховується.
    return 0.5 * stoppedAt_ / 100.0;
}

std::vector<std::pair<std::string, std::string>> DroppedGame::details() const {
    auto rows = GameEntry::details();
    rows.emplace_back("Зупинився на", std::to_string(stoppedAt_) + "%");
    rows.emplace_back("Причина", reason_.empty() ? "—" : reason_);
    return rows;
}

std::unique_ptr<GameEntry> DroppedGame::clone() const {
    return std::make_unique<DroppedGame>(*this);
}

void DroppedGame::accept(GameVisitor& visitor) { visitor.visit(*this); }

void DroppedGame::writeExtra(JsonValue& json) const {
    json.set("stoppedAtPercent", stoppedAt_);
    json.set("dropReason", reason_);
}

void DroppedGame::readExtra(const JsonValue& json) {
    setStoppedAtPercent(static_cast<int>(json.getNumber("stoppedAtPercent", 0)));
    setDropReason(json.getString("dropReason"));
}
