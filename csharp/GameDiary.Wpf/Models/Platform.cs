namespace GameDiary.Models;

/// <summary>
/// Ігрові платформи. Назви збігаються з ключами C++-версії, тому
/// обидві програми читають один і той самий games.json.
/// </summary>
public enum Platform
{
    PC,
    PlayStation,
    Xbox,
    NintendoSwitch,
    Mobile,
    Other
}

public static class PlatformExtensions
{
    public static IReadOnlyList<Platform> All { get; } = Enum.GetValues<Platform>();

    public static string DisplayName(this Platform platform) => platform switch
    {
        Platform.NintendoSwitch => "Nintendo Switch",
        Platform.Mobile => "Мобільна",
        Platform.Other => "Інше",
        _ => platform.ToString()
    };
}
