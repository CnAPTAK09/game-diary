using GameDiary.Models;

namespace GameDiary.Services;

public enum SortOrder
{
    DateDesc,
    DateAsc,
    RatingDesc,
    RatingAsc,
    TitleAsc
}

/// <summary>Параметри перегляду: пошук, фільтри, сортування.</summary>
public sealed record GameQuery(string Search, Platform? Platform, GameKind? Kind, SortOrder Sort);

/// <summary>
/// Колекція записів. Зберігає List&lt;GameEntry&gt; — єдину поліморфну колекцію
/// об'єктів різних похідних типів. Назовні віддає лише IReadOnlyList.
/// </summary>
public sealed class GameLibrary
{
    private readonly List<GameEntry> _games = new();

    public IReadOnlyList<GameEntry> All => _games;
    public int Count => _games.Count;

    public void SetEntries(IEnumerable<GameEntry> games)
    {
        _games.Clear();
        _games.AddRange(games);
    }

    public void Add(GameEntry game)
    {
        ArgumentNullException.ThrowIfNull(game);
        game.Validate();
        _games.Add(game);
    }

    public bool Remove(string id) => _games.RemoveAll(g => g.Id == id) > 0;

    public void Replace(string id, GameEntry updated)
    {
        ArgumentNullException.ThrowIfNull(updated);
        updated.Validate();
        int index = _games.FindIndex(g => g.Id == id);
        if (index < 0) throw new KeyNotFoundException("Запис не знайдено");
        _games[index] = updated;
    }

    public IEnumerable<GameEntry> Query(GameQuery q)
    {
        IEnumerable<GameEntry> result = _games;

        var needle = q.Search?.Trim() ?? string.Empty;
        if (needle.Length > 0)
            result = result.Where(g => g.Title.Contains(needle, StringComparison.CurrentCultureIgnoreCase));
        if (q.Platform is { } platform)
            result = result.Where(g => g.Platform == platform);
        if (q.Kind is { } kind)
            result = result.Where(g => g.Kind == kind);

        return q.Sort switch
        {
            SortOrder.DateAsc => result.OrderBy(g => g.FinishedOn),
            SortOrder.RatingDesc => result.OrderByDescending(g => g.Rating).ThenByDescending(g => g.FinishedOn),
            SortOrder.RatingAsc => result.OrderBy(g => g.Rating).ThenByDescending(g => g.FinishedOn),
            SortOrder.TitleAsc => result.OrderBy(g => g.Title, StringComparer.CurrentCultureIgnoreCase),
            _ => result.OrderByDescending(g => g.FinishedOn),
        };
    }
}
