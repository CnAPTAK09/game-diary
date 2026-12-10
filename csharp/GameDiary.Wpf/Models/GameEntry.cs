using System.Globalization;
using System.Text.Json.Serialization;

namespace GameDiary.Models;

/// <summary>
/// Абстрактний базовий клас запису щоденника.
///
/// Поліморфізм реалізовано через патерн «невіртуальний інтерфейс» (NVI / Template Method):
/// публічні властивості StatusLabel, Summary, Progress… — НЕ віртуальні (їх зручно
/// прив'язувати в XAML і легко виключити з JSON), а всередині вони викликають
/// protected abstract/virtual «ядра», які перевизначають похідні класи.
///
/// Атрибути JsonPolymorphic/JsonDerivedType дозволяють System.Text.Json зберігати
/// List&lt;GameEntry&gt; з полем-дискримінатором "type" — так само, як у C++.
/// </summary>
[JsonPolymorphic(TypeDiscriminatorPropertyName = "type")]
[JsonDerivedType(typeof(StoryGame), "story")]
[JsonDerivedType(typeof(CompletionistGame), "completionist")]
[JsonDerivedType(typeof(DroppedGame), "dropped")]
public abstract class GameEntry
{
    public const int MinRating = 1;
    public const int MaxRating = 10;
    public const int MaxNotesLength = 500;
    public const int MaxTitleLength = 100;

    protected static readonly CultureInfo Inv = CultureInfo.InvariantCulture;

    private string _title = "Без назви";
    private int _rating = 7;
    private double _hours;
    private string _notes = string.Empty;

    // ------------------------------------------------------------- дані (зберігаються)

    [JsonInclude]
    public string Id { get; private set; } = Guid.NewGuid().ToString("N")[..16];

    public string Title
    {
        get => _title;
        set
        {
            var t = value?.Trim() ?? string.Empty;
            if (t.Length == 0) throw new ValidationException("Назва гри не може бути порожньою");
            if (t.Length > MaxTitleLength) throw new ValidationException($"Назва задовга (максимум {MaxTitleLength} символів)");
            _title = t;
        }
    }

    public Platform Platform { get; set; } = Platform.PC;

    public int Rating
    {
        get => _rating;
        set
        {
            if (value is < MinRating or > MaxRating)
                throw new ValidationException("Оцінка має бути від 1 до 10");
            _rating = value;
        }
    }

    public DateOnly FinishedOn { get; set; } = DateOnly.FromDateTime(DateTime.Today);

    public double Hours
    {
        get => _hours;
        set
        {
            if (double.IsNaN(value) || value < 0 || value > 10000)
                throw new ValidationException("Кількість годин має бути в межах 0–10000");
            _hours = value;
        }
    }

    public string Notes
    {
        get => _notes;
        set
        {
            var n = value?.Trim() ?? string.Empty;
            if (n.Length > MaxNotesLength)
                throw new ValidationException($"Відгук задовгий (максимум {MaxNotesLength} символів)");
            _notes = n;
        }
    }

    // ------------------------------------------- публічний фасад (обчислюється, не зберігається)

    [JsonIgnore] public GameKind Kind => KindCore;
    [JsonIgnore] public string StatusLabel => BuildStatusLabel();
    [JsonIgnore] public string Summary => BuildSummary();
    [JsonIgnore] public bool CountsAsCompleted => IsCompletedCore;
    [JsonIgnore] public double Progress => Math.Clamp(ProgressCore, 0, 100);
    [JsonIgnore] public double CompletionPoints => PointsCore;
    [JsonIgnore] public string PlatformName => Platform.DisplayName();
    [JsonIgnore] public string FinishedOnText => FinishedOn.ToString("dd.MM.yyyy", Inv);
    [JsonIgnore] public bool HasNotes => Notes.Length > 0;

    // ------------------------------------------------- поліморфні «ядра» для похідних класів

    protected abstract GameKind KindCore { get; }
    protected abstract bool IsCompletedCore { get; }
    protected abstract double ProgressCore { get; }

    /// <summary>Внесок у «очки прогресу». За замовчуванням: 1 за пройдену гру.</summary>
    protected virtual double PointsCore => IsCompletedCore ? 1.0 : 0.0;

    protected abstract string BuildStatusLabel();
    protected abstract string BuildSummary();

    /// <summary>Перехресна валідація. Похідні класи доповнюють її, викликаючи base.Validate().</summary>
    public virtual void Validate()
    {
        if (string.IsNullOrWhiteSpace(Title)) throw new ValidationException("Назва гри не може бути порожньою");
        if (Rating is < MinRating or > MaxRating) throw new ValidationException("Оцінка поза межами 1–10");
        if (FinishedOn > DateOnly.FromDateTime(DateTime.Today))
            throw new ValidationException("Дата проходження не може бути в майбутньому");
    }

    /// <summary>
    /// Копія запису. MemberwiseClone створює об'єкт того ж РЕАЛЬНОГО типу,
    /// тому в C# не потрібно перевизначати Clone у кожному класі (на відміну від C++).
    /// </summary>
    public GameEntry Clone() => (GameEntry)MemberwiseClone();

    /// <summary>Переносить спільні поля (коли користувач змінює тип запису).</summary>
    public void CopyCommonFrom(GameEntry other)
    {
        Id = other.Id;
        _title = other._title;
        Platform = other.Platform;
        _rating = other._rating;
        FinishedOn = other.FinishedOn;
        _hours = other._hours;
        _notes = other._notes;
    }

    protected static string FormatHours(double h) =>
        (h % 1 == 0 ? h.ToString("0", Inv) : h.ToString("0.0", Inv)) + " год";

    public override string ToString() => $"{Title} [{StatusLabel}] {Rating}/10";
}
