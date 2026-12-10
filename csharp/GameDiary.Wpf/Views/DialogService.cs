using System.Windows;
using GameDiary.Models;
using GameDiary.Services;

namespace GameDiary.Views;

/// <summary>WPF-реалізація IDialogService: відкриває модальні вікна.</summary>
public sealed class DialogService : IDialogService
{
    public GameEntry? ShowEditor(GameEntry? existing)
    {
        var window = new GameEditorWindow(existing) { Owner = Application.Current.MainWindow };
        return window.ShowDialog() == true ? window.Result : null;
    }

    public bool Confirm(string title, string message)
    {
        var window = new ConfirmWindow(title, message) { Owner = Application.Current.MainWindow };
        return window.ShowDialog() == true;
    }
}
