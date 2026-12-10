#pragma once
// «100% / Platinum» — гра закрита на всі (або майже всі) досягнення.
#include "models/GameEntry.h"

class CompletionistGame final : public GameEntry {
public:
    CompletionistGame() = default;

    int achievementsUnlocked() const { return unlocked_; }
    int achievementsTotal() const { return total_; }
    bool isPlatinum() const { return unlocked_ == total_; }

    // Обидва значення задаються разом, бо валідація перехресна (unlocked ≤ total).
    void setAchievements(int unlocked, int total);

    GameKind kind() const override { return GameKind::Completionist; }
    std::string typeKey() const override { return "completionist"; }
    std::string statusLabel() const override;
    std::string summary() const override;
    bool countsAsCompleted() const override { return true; }
    double progressPercent() const override;
    double completionPoints() const override;
    std::vector<std::pair<std::string, std::string>> details() const override;
    void validate() const override;

    std::unique_ptr<GameEntry> clone() const override;
    void accept(GameVisitor& visitor) override;

protected:
    void writeExtra(JsonValue& json) const override;
    void readExtra(const JsonValue& json) override;

private:
    int unlocked_ = 0;
    int total_ = 1;
};
