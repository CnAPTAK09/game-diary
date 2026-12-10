using GameDiary.Models;

namespace GameDiary.Services;

public sealed record DistributionItem(string Label, int Count, double Percent);

public sealed record StatsReport(
    int TotalEntries,
    int Completed,
    int Dropped,
    int Platinums,
    double AverageRating,
    double AverageCompletedRating,
    double TotalHours,
    double ProgressPoints,
    double AverageProgress,
    string BestTitle,
    IReadOnlyList<DistributionItem> ByPlatform,
    IReadOnlyList<DistributionItem> ByStatus)
{
    public static StatsReport Empty { get; } = new(0, 0, 0, 0, 0, 0, 0, 0, 0, "—",
        Array.Empty<DistributionItem>(), Array.Empty<DistributionItem>());
}

/// <summary>
/// Статистика спирається лише на поліморфний інтерфейс GameEntry
/// (CountsAsCompleted, CompletionPoints, Progress, StatusLabel) і нічого
/// не знає про конкретні похідні класи.
/// </summary>
public static class StatisticsService
{
    public static StatsReport Compute(IReadOnlyCollection<GameEntry> games)
    {
        if (games.Count == 0) return StatsReport.Empty;

        var completed = games.Where(g => g.CountsAsCompleted).ToList();   // віртуальна поведінка
        var best = games.OrderByDescending(g => g.Rating).ThenByDescending(g => g.FinishedOn).First();

        return new StatsReport(
            TotalEntries: games.Count,
            Completed: completed.Count,
            Dropped: games.Count - completed.Count,
            Platinums: games.OfType<CompletionistGame>().Count(g => g.IsPlatinum),
            AverageRating: games.Average(g => g.Rating),
            AverageCompletedRating: completed.Count > 0 ? completed.Average(g => g.Rating) : 0,
            TotalHours: games.Sum(g => g.Hours),
            ProgressPoints: games.Sum(g => g.CompletionPoints),
            AverageProgress: games.Average(g => g.Progress),
            BestTitle: best.Title,
            ByPlatform: Distribution(games, g => g.PlatformName),
            ByStatus: Distribution(games, g => g.StatusLabel));
    }

    private static IReadOnlyList<DistributionItem> Distribution(
        IReadOnlyCollection<GameEntry> games, Func<GameEntry, string> key) =>
        games.GroupBy(key)
             .Select(g => new DistributionItem(g.Key, g.Count(), 100.0 * g.Count() / games.Count))
             .OrderByDescending(d => d.Count)
             .ThenBy(d => d.Label)
             .ToList();
}
