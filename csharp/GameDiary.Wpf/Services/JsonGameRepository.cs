using System.IO;
using System.Text;
using System.Text.Encodings.Web;
using System.Text.Json;
using System.Text.Json.Serialization;
using GameDiary.Models;

namespace GameDiary.Services;

/// <summary>
/// Збереження у JSON. Формат спільний з C++-версією:
/// { "version": 1, "games": [ { "type": "story", ... } ] }
/// </summary>
public sealed class JsonGameRepository : IGameRepository
{
    private static readonly JsonSerializerOptions Options = new()
    {
        PropertyNamingPolicy = JsonNamingPolicy.CamelCase,
        WriteIndented = true,
        // Кирилиця пишеться як є, а не і — файл зручно читати очима.
        Encoder = JavaScriptEncoder.UnsafeRelaxedJsonEscaping,
        Converters = { new JsonStringEnumConverter() },
    };

    private sealed class DiaryFile
    {
        public int Version { get; set; } = 1;
        public List<GameEntry> Games { get; set; } = new();
    }

    public JsonGameRepository(string path) => Location = path;

    public string Location { get; }

    public LoadResult Load()
    {
        var games = new List<GameEntry>();
        var warnings = new List<string>();
        if (!File.Exists(Location)) return new LoadResult(games, warnings);

        using var doc = ParseOrBackup();
        var root = doc.RootElement;
        var list = root.ValueKind == JsonValueKind.Array ? root : root.GetProperty("games");

        int index = 0;
        foreach (var element in list.EnumerateArray())
        {
            index++;
            try
            {
                // Поліморфна десеріалізація: за полем "type" створюється потрібний похідний клас.
                var game = element.Deserialize<GameEntry>(Options)
                           ?? throw new JsonException("порожній запис");
                game.Validate();
                games.Add(game);
            }
            catch (Exception ex)
            {
                warnings.Add($"Запис #{index} пропущено: {ex.Message}");
            }
        }
        return new LoadResult(games, warnings);
    }

    private JsonDocument ParseOrBackup()
    {
        try
        {
            return JsonDocument.Parse(File.ReadAllText(Location, Encoding.UTF8));
        }
        catch (JsonException)
        {
            // Файл пошкоджено: резервна копія, щоб наступне збереження її не знищило.
            File.Copy(Location, Location + ".broken.bak", overwrite: true);
            throw;
        }
    }

    public void Save(IEnumerable<GameEntry> games)
    {
        var dir = Path.GetDirectoryName(Location);
        if (!string.IsNullOrEmpty(dir)) Directory.CreateDirectory(dir);

        var json = JsonSerializer.Serialize(new DiaryFile { Games = games.ToList() }, Options);

        // Спершу пишемо тимчасовий файл, потім атомарно підміняємо — дані не зіпсуються при збої.
        var tmp = Location + ".tmp";
        File.WriteAllText(tmp, json + Environment.NewLine, new UTF8Encoding(false));
        File.Move(tmp, Location, overwrite: true);
    }
}
