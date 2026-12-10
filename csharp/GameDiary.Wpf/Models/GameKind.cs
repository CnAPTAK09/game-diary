namespace GameDiary.Models;

/// <summary>Тип запису (він же статус проходження).</summary>
public enum GameKind
{
    Story,
    Completionist,
    Dropped
}

public static class GameKindExtensions
{
    public static IReadOnlyList<GameKind> All { get; } = Enum.GetValues<GameKind>();

    public static string Label(this GameKind kind) => kind switch
    {
        GameKind.Story => "Main Story (сюжет)",
        GameKind.Completionist => "100% / Platinum",
        GameKind.Dropped => "Dropped (покинуто)",
        _ => kind.ToString()
    };
}

/// <summary>Помилка валідації даних моделі (окремий тип, щоб UI її розпізнавав).</summary>
public sealed class ValidationException : ArgumentException
{
    public ValidationException(string message) : base(message) { }
}
