using System.Text.Json;

namespace QuanLyNhaThuoc.Config;

public class AppConfig
{
    public string DataDir { get; init; } = "data";
    public string BatchesFile { get; init; } = "batches.csv";
    public int ExpiryWarningDays { get; init; } = 30;
    public int MinImportShelfLifeDays { get; init; } = 60;
    public double InsuranceDefaultCoverage { get; init; } = 0.80;

    public string GetBatchesFilePath() => Path.Combine(AppContext.BaseDirectory, DataDir, BatchesFile);

    public static AppConfig Load(string fileName = "appsettings.json")
    {
        var fullPath = Path.Combine(AppContext.BaseDirectory, fileName);
        if (!File.Exists(fullPath)) return new AppConfig();

        var json = File.ReadAllText(fullPath);
        return JsonSerializer.Deserialize<AppConfig>(json, new JsonSerializerOptions
        {
            PropertyNameCaseInsensitive = true
        }) ?? new AppConfig();
    }
}