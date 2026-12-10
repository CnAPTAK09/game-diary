using System.Globalization;
using System.Windows;
using System.Windows.Controls;
using GameDiary.Models;
using GameDiary.ViewModels;

namespace GameDiary.Views;

/// <summary>
/// Форма додавання/редагування. Ніколи не змінює оригінальний запис:
/// працює з копією (Clone) або новим об'єктом із фабрики, а результат
/// повертає через Result — бібліотека замінює запис лише після успішної валідації.
/// </summary>
public partial class GameEditorWindow : Window
{
    private readonly GameEntry? _original;
    private readonly List<FilterOption<GameKind>> _kinds;
    private readonly List<FilterOption<Platform>> _platforms;

    public GameEntry? Result { get; private set; }

    public GameEditorWindow(GameEntry? original)
    {
        InitializeComponent();
        _original = original;
        SourceInitialized += (_, _) => WindowTheme.ApplyDarkTitleBar(this);

        _kinds = GameKindExtensions.All.Select(k => new FilterOption<GameKind>(k.Label(), k)).ToList();
        _platforms = PlatformExtensions.All.Select(p => new FilterOption<Platform>(p.DisplayName(), p)).ToList();
        KindBox.ItemsSource = _kinds;
        PlatformBox.ItemsSource = _platforms;

        HeaderText.Text = original is null ? "Нова гра" : "Редагування запису";
        Title = original is null ? "Нова гра" : $"Редагування — {original.Title}";
        Fill(original ?? GameFactory.Create(GameKind.Story), isNew: original is null);

        Loaded += (_, _) => TitleBox.Focus();
    }

    // ------------------------------------------------------------ модель → форма

    private void Fill(GameEntry game, bool isNew)
    {
        KindBox.SelectedItem = _kinds.First(k => k.Value == game.Kind);
        PlatformBox.SelectedItem = _platforms.First(p => p.Value == game.Platform);
        TitleBox.Text = isNew ? string.Empty : game.Title;
        DateBox.SelectedDate = game.FinishedOn.ToDateTime(TimeOnly.MinValue);
        RatingSlider.Value = game.Rating;
        HoursBox.Text = game.Hours.ToString("0.#", CultureInfo.InvariantCulture);
        NotesBox.Text = game.Notes;

        // Значення за замовчуванням для всіх панелей…
        DlcCheck.IsChecked = false;
        UnlockedBox.Text = string.Empty;
        TotalBox.Text = string.Empty;
        StoppedSlider.Value = 30;
        ReasonBox.Text = string.Empty;

        // …і реальні значення для конкретного типу. У C# зручно використати
        // зіставлення зі зразком (pattern matching); у C++ ту ж роль виконує Visitor.
        switch (game)
        {
            case StoryGame story:
                DlcCheck.IsChecked = story.DlcCompleted;
                break;
            case CompletionistGame comp:
                UnlockedBox.Text = comp.AchievementsUnlocked.ToString(CultureInfo.InvariantCulture);
                TotalBox.Text = comp.AchievementsTotal.ToString(CultureInfo.InvariantCulture);
                break;
            case DroppedGame dropped:
                StoppedSlider.Value = dropped.StoppedAtPercent;
                ReasonBox.Text = dropped.DropReason;
                break;
        }
        UpdatePanels();
    }

    private void KindBox_SelectionChanged(object sender, SelectionChangedEventArgs e) => UpdatePanels();

    private void UpdatePanels()
    {
        if (KindBox.SelectedItem is not FilterOption<GameKind> selected) return;
        StoryPanel.Visibility = selected.Value == GameKind.Story ? Visibility.Visible : Visibility.Collapsed;
        CompletionistPanel.Visibility = selected.Value == GameKind.Completionist ? Visibility.Visible : Visibility.Collapsed;
        DroppedPanel.Visibility = selected.Value == GameKind.Dropped ? Visibility.Visible : Visibility.Collapsed;
    }

    private void NotesBox_TextChanged(object sender, TextChangedEventArgs e) =>
        NotesCounter.Text = $"{NotesBox.Text.Length} / {GameEntry.MaxNotesLength}";

    // ------------------------------------------------------------ форма → модель

    private void Save_Click(object sender, RoutedEventArgs e)
    {
        try
        {
            Result = BuildEntry();
            DialogResult = true;
        }
        catch (ValidationException ex)
        {
            ErrorText.Text = ex.Message;
            ErrorPanel.Visibility = Visibility.Visible;
        }
    }

    private GameEntry BuildEntry()
    {
        var kind = ((FilterOption<GameKind>)KindBox.SelectedItem).Value;

        GameEntry entry;
        if (_original is not null && _original.Kind == kind)
        {
            entry = _original.Clone();                 // той самий тип — редагуємо копію
        }
        else
        {
            entry = GameFactory.Create(kind);          // новий запис або зміна типу
            if (_original is not null) entry.CopyCommonFrom(_original);
        }

        // Сеттери моделі самі валідують значення і кидають ValidationException.
        entry.Title = TitleBox.Text;
        entry.Platform = ((FilterOption<Platform>)PlatformBox.SelectedItem).Value;
        entry.Rating = (int)Math.Round(RatingSlider.Value);
        if (DateBox.SelectedDate is not DateTime date)
            throw new ValidationException("Оберіть дату проходження");
        entry.FinishedOn = DateOnly.FromDateTime(date);
        entry.Hours = ParseDouble(HoursBox.Text, "Години в грі");
        entry.Notes = NotesBox.Text;

        switch (entry)
        {
            case StoryGame story:
                story.DlcCompleted = DlcCheck.IsChecked == true;
                break;
            case CompletionistGame comp:
                comp.SetAchievements(ParseInt(UnlockedBox.Text, "Відкрито досягнень"),
                                     ParseInt(TotalBox.Text, "Усього досягнень"));
                break;
            case DroppedGame dropped:
                dropped.StoppedAtPercent = (int)Math.Round(StoppedSlider.Value);
                dropped.DropReason = ReasonBox.Text;
                break;
        }

        entry.Validate();                              // поліморфна перехресна перевірка
        return entry;
    }

    private static double ParseDouble(string text, string field)
    {
        var normalized = (text ?? string.Empty).Trim().Replace(',', '.');
        if (normalized.Length == 0) return 0;
        if (!double.TryParse(normalized, NumberStyles.Float, CultureInfo.InvariantCulture, out var value))
            throw new ValidationException($"«{field}» має бути числом");
        return value;
    }

    private static int ParseInt(string text, string field)
    {
        if (!int.TryParse((text ?? string.Empty).Trim(), NumberStyles.Integer, CultureInfo.InvariantCulture, out var value))
            throw new ValidationException($"«{field}» має бути цілим числом");
        return value;
    }
}
