namespace GameDiary.Models;

/// <summary>«Main Story» — пройдено основний сюжет.</summary>
public sealed class StoryGame : GameEntry
{
    public bool DlcCompleted { get; set; }

    protected override GameKind KindCore => GameKind.Story;
    protected override bool IsCompletedCore => true;
    protected override double ProgressCore => 100;

    // Базове очко за проходження + бонус за доповнення.
    protected override double PointsCore => base.PointsCore + (DlcCompleted ? 0.25 : 0);

    protected override string BuildStatusLabel() => DlcCompleted ? "Сюжет + DLC" : "Сюжет";

    protected override string BuildSummary() =>
        $"Сюжет пройдено · {FormatHours(Hours)}" + (DlcCompleted ? " · з DLC" : string.Empty);
}
