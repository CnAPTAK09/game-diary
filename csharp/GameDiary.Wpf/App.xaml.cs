using System.IO;
using System.Windows;
using GameDiary.Services;
using GameDiary.ViewModels;
using GameDiary.Views;

namespace GameDiary;

/// <summary>
/// Точка збирання застосунку (composition root): тут створюються конкретні
/// реалізації і передаються у ViewModel через конструктор.
/// </summary>
public partial class App : Application
{
    protected override void OnStartup(StartupEventArgs e)
    {
        base.OnStartup(e);

        DispatcherUnhandledException += (_, args) =>
        {
            MessageBox.Show(args.Exception.Message, "Неочікувана помилка",
                            MessageBoxButton.OK, MessageBoxImage.Error);
            args.Handled = true;
        };

        // Шлях до файлу: перший аргумент командного рядка або Документи\GameDiary\games.json.
        // Передайте шлях до games.json C++-версії — і обидві програми працюватимуть з одними даними.
        string path = e.Args.Length > 0
            ? Path.GetFullPath(e.Args[0])
            : Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),
                           "GameDiary", "games.json");

        var viewModel = new MainViewModel(new GameLibrary(), new JsonGameRepository(path), new DialogService());
        viewModel.Load();

        var window = new MainWindow { DataContext = viewModel };
        MainWindow = window;
        window.Show();
    }
}
