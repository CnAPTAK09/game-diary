using System.Text.Json.Serialization;

namespace GameDiary.Models;

/// <summary>«100% / Platinum» — гра закрита на всі (або майже всі) досягнення.</summary>
public sealed class CompletionistGame : GameEntry
{
    private int _unlocked;
    private int _total = 1;

    public int AchievementsUnlocked
    {
        get => _unlocked;
        set
        {
            if (value < 0) throw new ValidationException("Кількість відкритих досягнень не може бути від'ємною");
            _unlocked = value;
        }
    }

    public int AchievementsTotal
    {
        get => _total;
        set
        {
            if (value is < 1 or > 5000) throw new ValidationException("Загальна кількість досягнень має бути 1–5000");
            _total = value;
        }
    }

    [JsonIgnore] public bool IsPlatinum => _unlocked == _total;

    /// <summary>Обидва значення задаються разом, бо перевірка перехресна (unlocked ≤ total).</summary>
    public void SetAchievements(int unlocked, int total)
    {
        AchievementsTotal = total;
        AchievementsUnlocked = unlocked;
        Validate();
    }

    protected override GameKind KindCore => GameKind.Completionist;
    protected override bool IsCompletedCore => true;
    protected override double ProgressCore => 100.0 * _unlocked / _total;

    // Комплішн «важить» більше: до +0.5 очка за відкриті досягнення.
    protected override double PointsCore => base.PointsCore + 0.5 * _unlocked / _total;

    protected override string BuildStatusLabel() => IsPlatinum ? "100% / Платина" : "Комплішн";

    protected override string BuildSummary() =>
        $"Досягнення {_unlocked}/{_total} ({Math.Round(ProgressCore)}%) · {FormatHours(Hours)}";

    public override void Validate()
    {
        base.Validate();
        if (_unlocked > _total)
            throw new ValidationException("Відкритих досягнень не може бути більше, ніж усього");
    }
}
