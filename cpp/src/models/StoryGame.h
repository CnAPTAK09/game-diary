#pragma once
// «Main Story» — пройдено основний сюжет.
#include "models/GameEntry.h"

class StoryGame final : public GameEntry {
public:
    StoryGame() = default;

    bool dlcCompleted() const { return dlcCompleted_; }
    void setDlcCompleted(bool v) { dlcCompleted_ = v; }

    GameKind kind() const override { return GameKind::Story; }
    std::string typeKey() const override { return "story"; }
    std::string statusLabel() const override;
    std::string summary() const override;
    bool countsAsCompleted() const override { return true; }
    double progressPercent() const override { return 100.0; }
    double completionPoints() const override;
    std::vector<std::pair<std::string, std::string>> details() const override;

    std::unique_ptr<GameEntry> clone() const override;
    void accept(GameVisitor& visitor) override;

protected:
    void writeExtra(JsonValue& json) const override;
    void readExtra(const JsonValue& json) override;

private:
    bool dlcCompleted_ = false;
};
