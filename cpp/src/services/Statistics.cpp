#include "services/Statistics.h"

StatsReport Statistics::compute(const std::vector<const GameEntry*>& games) {
    StatsReport r;
    r.totalEntries = static_cast<int>(games.size());
    if (games.empty()) return r;

    double ratingSum = 0, completedRatingSum = 0, progressSum = 0;
    const GameEntry* best = nullptr;

    for (const GameEntry* g : games) {
        ratingSum += g->rating();
        r.totalHours += g->hours();
        r.progressPoints += g->completionPoints();   // ← віртуальний виклик
        progressSum += g->progressPercent();          // ← віртуальний виклик

        if (g->countsAsCompleted()) {                 // ← віртуальний виклик
            ++r.completed;
            completedRatingSum += g->rating();
            ++r.byYear[g->finishedOn().year()];
        } else {
            ++r.dropped;
        }
        if (g->kind() == GameKind::Completionist && g->progressPercent() >= 100.0) ++r.platinums;

        ++r.byPlatform[platforms::displayName(g->platform())];
        ++r.byStatus[g->statusLabel()];               // ← віртуальний виклик

        if (!best || g->rating() > best->rating()) best = g;
    }

    r.averageRating = ratingSum / games.size();
    r.averageCompletedRating = r.completed ? completedRatingSum / r.completed : 0;
    r.averageProgress = progressSum / games.size();
    r.bestTitle = best ? best->title() : "";
    return r;
}
