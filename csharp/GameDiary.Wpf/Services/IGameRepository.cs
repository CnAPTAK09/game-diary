using GameDiary.Models;

namespace GameDiary.Services;

public sealed record LoadResult(IReadOnlyList<GameEntry> Games, IReadOnlyList<string> Warnings);

/// <summary>
/// Абстракція сховища. ViewModel працює з інтерфейсом, тож JSON можна
/// замінити на SQLite/хмару без змін в UI (принцип інверсії залежностей).
/// </summary>
public interface IGameRepository
{
    string Location { get; }
    LoadResult Load();
    void Save(IEnumerable<GameEntry> games);
}
