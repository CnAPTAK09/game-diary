namespace GameDiary.Models;

/// <summary>«Dropped» — гру покинуто, не дійшовши до кінця.</summary>
public sealed class DroppedGame : GameEntry
{
    private int _stoppedAt;
    private string _reason = string.Empty;

    public int StoppedAtPercent
    {
        get => _stoppedAt;
        set
        {
            if (value is < 0 or > 99) throw new ValidationException("Прогрес покинутої гри має бути 0–99%");
            _stoppedAt = value;
        }
    }

    public string DropReason
    {
        get => _reason;
        set
        {
            var r = value?.Trim() ?? string.Empty;
            if (r.Length > 200) throw new ValidationException("Причина задовга (максимум 200 символів)");
            _reason = r;
        }
    }

    protected override GameKind KindCore => GameKind.Dropped;
    protected override bool IsCompletedCore => false;
    protected override double ProgressCore => _stoppedAt;

    // Не пройдена, але частковий прогрес трохи враховується.
    protected override double PointsCore => 0.5 * _stoppedAt / 100.0;

    protected override string BuildStatusLabel() => "Покинуто";

    protected override string BuildSummary() =>
        $"Покинуто на {_stoppedAt}% · {FormatHours(Hours)}" +
        (_reason.Length > 0 ? $" · {_reason}" : string.Empty);
}
