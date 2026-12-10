#pragma once
// «Dropped» — гру покинуто, не дійшовши до кінця.
#include "models/GameEntry.h"

class DroppedGame final : public GameEntry {
public:
    DroppedGame() = default;

    int stoppedAtPercent() const { return stoppedAt_; }
    const std::string& dropReason() const { return reason_; }

    void setStoppedAtPercent(int percent);
    void setDropReason(const std::string& reason);

    GameKind kind() const override { return GameKind::Dropped; }
    std::string typeKey() const override { return "dropped"; }
    std::string statusLabel() const override { return "Покинуто"; }
    std::string summary() const override;
    bool countsAsCompleted() const override { return false; }
    double progressPercent() const override { return stoppedAt_; }
    double completionPoints() const override;
    std::vector<std::pair<std::string, std::string>> details() const override;

    std::unique_ptr<GameEntry> clone() const override;
    void accept(GameVisitor& visitor) override;

protected:
    void writeExtra(JsonValue& json) const override;
    void readExtra(const JsonValue& json) override;

private:
    int stoppedAt_ = 0;
    std::string reason_;
};
