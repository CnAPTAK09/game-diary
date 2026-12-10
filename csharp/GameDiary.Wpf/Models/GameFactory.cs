namespace GameDiary.Models;

/// <summary>
/// Фабрика записів — єдине місце, що знає про конкретні класи.
/// Щоб додати новий тип: новий клас + рядок тут + JsonDerivedType у GameEntry.
/// </summary>
public static class GameFactory
{
    private static readonly Dictionary<GameKind, Func<GameEntry>> Creators = new()
    {
        [GameKind.Story] = () => new StoryGame(),
        [GameKind.Completionist] = () => new CompletionistGame(),
        [GameKind.Dropped] = () => new DroppedGame(),
    };

    public static GameEntry Create(GameKind kind) =>
        Creators.TryGetValue(kind, out var create)
            ? create()
            : throw new ArgumentOutOfRangeException(nameof(kind), kind, "Невідомий тип запису");
}
