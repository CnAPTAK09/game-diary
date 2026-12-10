using System.Collections.ObjectModel;
using System.Windows.Input;
using GameDiary.Models;
using GameDiary.Services;

namespace GameDiary.ViewModels;

/// <summary>
/// ViewModel головного вікна. Тримає видиму колекцію GameEntry (базовий тип!) —
/// картки в XAML відображають StatusLabel/Summary/Progress, які кожен похідний
/// клас обчислює по-своєму.
/// </summary>
public sealed class MainViewModel : ObservableObject
{
    private readonly GameLibrary _library;
    private readonly IGameRepository _repository;
    private readonly IDialogService _dialogs;

    private string _searchText = string.Empty;
    private FilterOption<Platform?> _selectedPlatform;
    private FilterOption<GameKind?> _selectedKind;
    private FilterOption<SortOrder> _selectedSort;
    private StatsReport _stats = StatsReport.Empty;
    private string _statusMessage = string.Empty;

    public MainViewModel(GameLibrary library, IGameRepository repository, IDialogService dialogs)
    {
        _library = library;
        _repository = repository;
        _dialogs = dialogs;

        PlatformFilters = new[] { new FilterOption<Platform?>("Усі платформи", null) }
            .Concat(PlatformExtensions.All.Select(p => new FilterOption<Platform?>(p.DisplayName(), p)))
            .ToList();
        KindFilters = new[] { new FilterOption<GameKind?>("Усі статуси", null) }
            .Concat(GameKindExtensions.All.Select(k => new FilterOption<GameKind?>(k.Label(), k)))
            .ToList();
        SortOptions = new List<FilterOption<SortOrder>>
        {
            new("Спочатку нові", SortOrder.DateDesc),
            new("Спочатку старі", SortOrder.DateAsc),
            new("Оцінка: вища", SortOrder.RatingDesc),
            new("Оцінка: нижча", SortOrder.RatingAsc),
            new("Назва А → Я", SortOrder.TitleAsc),
        };

        _selectedPlatform = PlatformFilters[0];
        _selectedKind = KindFilters[0];
        _selectedSort = SortOptions[0];

        AddCommand = new RelayCommand(_ => AddGame());
        EditCommand = new RelayCommand(p => EditGame(p as GameEntry));
        DeleteCommand = new RelayCommand(p => DeleteGame(p as GameEntry));
        ResetFiltersCommand = new RelayCommand(_ => ResetFilters());
    }

    // ------------------------------------------------------------------ дані для UI

    public ObservableCollection<GameEntry> Games { get; } = new();

    public IReadOnlyList<FilterOption<Platform?>> PlatformFilters { get; }
    public IReadOnlyList<FilterOption<GameKind?>> KindFilters { get; }
    public IReadOnlyList<FilterOption<SortOrder>> SortOptions { get; }

    public string SearchText
    {
        get => _searchText;
        set { if (SetProperty(ref _searchText, value)) Refresh(); }
    }

    public FilterOption<Platform?> SelectedPlatform
    {
        get => _selectedPlatform;
        set { if (value is not null && SetProperty(ref _selectedPlatform, value)) Refresh(); }
    }

    public FilterOption<GameKind?> SelectedKind
    {
        get => _selectedKind;
        set { if (value is not null && SetProperty(ref _selectedKind, value)) Refresh(); }
    }

    public FilterOption<SortOrder> SelectedSort
    {
        get => _selectedSort;
        set { if (value is not null && SetProperty(ref _selectedSort, value)) Refresh(); }
    }

    public StatsReport Stats
    {
        get => _stats;
        private set => SetProperty(ref _stats, value);
    }

    public string StatusMessage
    {
        get => _statusMessage;
        private set => SetProperty(ref _statusMessage, value);
    }

    public bool IsEmpty => Games.Count == 0;
    public string CountText => $"Показано {Games.Count} з {_library.Count}";
    public string EmptyTitle => _library.Count == 0 ? "Щоденник поки порожній" : "Нічого не знайдено";
    public string EmptyHint => _library.Count == 0
        ? "Натисніть «Додати гру», щоб записати перше проходження"
        : "Спробуйте змінити пошук або скинути фільтри";

    public ICommand AddCommand { get; }
    public ICommand EditCommand { get; }
    public ICommand DeleteCommand { get; }
    public ICommand ResetFiltersCommand { get; }

    // ------------------------------------------------------------------- дії

    public void Load()
    {
        try
        {
            var result = _repository.Load();
            _library.SetEntries(result.Games);
            StatusMessage = result.Warnings.Count == 0
                ? $"Завантажено записів: {_library.Count} · {_repository.Location}"
                : $"Завантажено {_library.Count}, пропущено {result.Warnings.Count}: {result.Warnings[0]}";
        }
        catch (Exception ex)
        {
            StatusMessage = $"Не вдалося прочитати файл (копію збережено як .broken.bak): {ex.Message}";
        }
        Refresh();
    }

    private void AddGame()
    {
        var created = _dialogs.ShowEditor(null);
        if (created is null) return;
        _library.Add(created);
        Persist($"Додано «{created.Title}»");
    }

    private void EditGame(GameEntry? game)
    {
        if (game is null) return;
        var updated = _dialogs.ShowEditor(game);   // форма редагує КОПІЮ
        if (updated is null) return;
        _library.Replace(game.Id, updated);
        Persist($"Оновлено «{updated.Title}»");
    }

    private void DeleteGame(GameEntry? game)
    {
        if (game is null) return;
        if (!_dialogs.Confirm("Видалити запис?", $"«{game.Title}» буде видалено зі щоденника назавжди.")) return;
        _library.Remove(game.Id);
        Persist($"Видалено «{game.Title}»");
    }

    private void ResetFilters()
    {
        _searchText = string.Empty;
        _selectedPlatform = PlatformFilters[0];
        _selectedKind = KindFilters[0];
        _selectedSort = SortOptions[0];
        OnPropertyChanged(nameof(SearchText));
        OnPropertyChanged(nameof(SelectedPlatform));
        OnPropertyChanged(nameof(SelectedKind));
        OnPropertyChanged(nameof(SelectedSort));
        Refresh();
    }

    private void Persist(string message)
    {
        try
        {
            _repository.Save(_library.All);
            StatusMessage = $"{message} · збережено о {DateTime.Now:HH:mm:ss}";
        }
        catch (Exception ex)
        {
            StatusMessage = $"Помилка збереження: {ex.Message}";
        }
        Refresh();
    }

    private void Refresh()
    {
        var query = new GameQuery(SearchText, SelectedPlatform.Value, SelectedKind.Value, SelectedSort.Value);
        Games.Clear();
        foreach (var game in _library.Query(query)) Games.Add(game);

        Stats = StatisticsService.Compute(_library.All);
        OnPropertyChanged(nameof(IsEmpty));
        OnPropertyChanged(nameof(CountText));
        OnPropertyChanged(nameof(EmptyTitle));
        OnPropertyChanged(nameof(EmptyHint));
    }
}
