using System.Diagnostics;
using System.Net.NetworkInformation;
using System.Runtime.InteropServices;
using System.Text.Json;
using Windows.Media.Control;
using Windows.Storage.Streams;

// Local stdin/stdout only. Never opens a network listener or requests account credentials.
class Program
{
    static GlobalSystemMediaTransportControlsSessionManager? manager;
    static readonly JsonSerializerOptions json = new() { PropertyNamingPolicy = JsonNamingPolicy.CamelCase };
    static async Task Main()
    {
        string? line;
        while ((line = await Console.In.ReadLineAsync()) != null)
        {
            int id = 0;
            try
            {
                if (line.Length > 16384) throw new Exception("Request too large");
                using var doc = JsonDocument.Parse(line);
                var request = doc.RootElement;
                id = request.GetProperty("id").GetInt32();
                object? result = request.GetProperty("method").GetString() switch
                {
                    "get" => await Media(null),
                    "send" => await Media(request),
                    "system" => SystemSnapshot(),
                    _ => throw new Exception("Unknown request")
                };
                Console.WriteLine(JsonSerializer.Serialize(new { id, result }, json));
            }
            catch (Exception e) { Console.WriteLine(JsonSerializer.Serialize(new { id, error = e.Message }, json)); }
        }
    }
    static async Task<object?> Media(JsonElement? request)
    {
        manager ??= await GlobalSystemMediaTransportControlsSessionManager.RequestAsync();
        var session = manager.GetCurrentSession();
        if (session == null)
        {
            if (request != null) throw new Exception("No active media session");
            return null;
        }
        var properties = await session.TryGetMediaPropertiesAsync();
        var source = session.SourceAppUserModelId;
        if (request is JsonElement command)
        {
            // Compare the same fields as sessionKey(), then command this captured session.
            var expected = command.GetProperty("expected");
            string?[] actual = [source, "0", properties.Title, properties.Artist, properties.AlbumTitle];
            for (int i = 0; i < actual.Length; i++)
                if (expected[i].ToString() != actual[i]) throw new Exception("The player or track changed; command cancelled");
            bool success = command.GetProperty("action").GetString() switch
            {
                "play" => await session.TryPlayAsync(),
                "pause" => await session.TryPauseAsync(),
                "next" => await session.TrySkipNextAsync(),
                "previous" => await session.TrySkipPreviousAsync(),
                _ => throw new Exception("Unsupported media action")
            };
            if (!success) throw new Exception("The player rejected the media command");
            return true;
        }
        var playback = session.GetPlaybackInfo();
        var timeline = session.GetTimelineProperties();
        bool playing = playback.PlaybackStatus == GlobalSystemMediaTransportControlsSessionPlaybackStatus.Playing;
        double position = (timeline.Position - timeline.StartTime).TotalSeconds;
        double duration = Math.Max(0, (timeline.EndTime - timeline.StartTime).TotalSeconds);
        if (playing && timeline.LastUpdatedTime != default)
            position += Math.Max(0, (DateTimeOffset.UtcNow - timeline.LastUpdatedTime).TotalSeconds) * (playback.PlaybackRate ?? 1);
        position = Math.Max(0, duration > 0 ? Math.Min(duration, position) : position);
        string? artwork = null, artworkMimeType = null;
        try
        {
            if (properties.Thumbnail != null)
            {
                using var stream = await properties.Thumbnail.OpenReadAsync();
                if (stream.Size > 0 && stream.Size <= 4 * 1024 * 1024)
                {
                    using var reader = new DataReader(stream);
                    uint count = await reader.LoadAsync((uint)stream.Size);
                    var bytes = new byte[count]; reader.ReadBytes(bytes);
                    artwork = Convert.ToBase64String(bytes); artworkMimeType = stream.ContentType;
                }
            }
        }
        catch { /* Metadata and controls remain useful when artwork is unavailable. */ }
        var controls = playback.Controls;
        var actions = new List<string>();
        if (controls.IsPlayEnabled) actions.Add("play");
        if (controls.IsPauseEnabled) actions.Add("pause");
        if (controls.IsNextEnabled) actions.Add("next");
        if (controls.IsPreviousEnabled) actions.Add("previous");
        return new { bundleIdentifier = source, processIdentifier = 0, title = properties.Title,
            artist = properties.Artist, album = properties.AlbumTitle, playing, elapsedTimeNow = position,
            duration, artworkData = artwork, artworkMimeType, source = "windows", actions };
    }
    [StructLayout(LayoutKind.Sequential)]
    struct PowerStatus { public byte ACLineStatus, BatteryFlag, BatteryLifePercent, SystemStatusFlag; public uint BatteryLifeTime, BatteryFullLifeTime; }
    [DllImport("kernel32.dll")] static extern bool GetSystemPowerStatus(out PowerStatus status);
    static object SystemSnapshot()
    {
        var rows = new List<object>();
        foreach (var process in Process.GetProcesses())
        {
            using (process) try { rows.Add(new { pid = process.Id, seconds = process.TotalProcessorTime.TotalSeconds, rss = process.WorkingSet64, name = process.ProcessName }); } catch { }
        }
        var interfaces = NetworkInterface.GetAllNetworkInterfaces().Where(n => n.OperationalStatus == OperationalStatus.Up && n.NetworkInterfaceType != NetworkInterfaceType.Loopback).OrderBy(n => n.Id).ToArray();
        long rx = 0, tx = 0;
        foreach (var adapter in interfaces) { var stats = adapter.GetIPStatistics(); rx += stats.BytesReceived; tx += stats.BytesSent; }
        long diskTotal = -1, diskFree = -1; string volume = "System drive";
        try { var drive = new DriveInfo(Path.GetPathRoot(Environment.SystemDirectory)!); diskTotal = drive.TotalSize / 1048576; diskFree = drive.AvailableFreeSpace / 1048576; volume = drive.Name; } catch { }
        int battery = -1, power = -1;
        if (GetSystemPowerStatus(out var status))
        {
            battery = status.BatteryLifePercent <= 100 && (status.BatteryFlag & 128) == 0 ? status.BatteryLifePercent : -1;
            power = (status.BatteryFlag & 128) != 0 ? 3 : status.ACLineStatus == 0 ? 0 : status.ACLineStatus == 1 ? ((status.BatteryFlag & 8) != 0 ? 1 : 2) : -1;
        }
        return new { rows, traffic = new { iface = string.Join(",", interfaces.Select(n => n.Id)), rx, tx }, battery, power, disk_total_mib = diskTotal, disk_free_mib = diskFree, volume };
    }
}
