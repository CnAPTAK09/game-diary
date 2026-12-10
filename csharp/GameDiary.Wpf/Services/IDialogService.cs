using GameDiary.Models;

namespace GameDiary.Services;

/// <summary>
/// ViewModel не створює вікна напряму — лише просить про це через інтерфейс.
/// Так логіку можна тестувати без UI (підставити фейкову реалізацію).
/// </summary>
public interface IDialogService
{
    /// <summary>Відкриває форму. null — користувач скасував.</summary>
    GameEntry? ShowEditor(GameEntry? existing);

    bool Confirm(string title, string message);
}
