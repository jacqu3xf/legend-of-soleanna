// Legend of Soleanna Recompiled: the launcher.
// Built by build.ps1 with the C# compiler that comes with Windows, so keep to C# 5.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Media.Imaging;

// The game's config.toml. Only the values that are changed here are touched.
class GameConfig
{
    readonly string path;
    public GameConfig(string folder) { path = Path.Combine(folder, "config.toml"); }

    static Regex Line(string key) { return new Regex("^" + Regex.Escape(key) + @"[ \t]*=[ \t]*([^\r\n]*)", RegexOptions.Multiline); }

    public string Get(string key, string fallback)
    {
        if (!File.Exists(path)) return fallback;
        var match = Line(key).Match(File.ReadAllText(path));
        return match.Success ? match.Groups[1].Value.Trim().Trim('"') : fallback;
    }

    public void Set(string section, string key, string value)
    {
        var text = File.Exists(path) ? File.ReadAllText(path) : "";
        var line = key + " = " + value;
        var header = new Regex(@"^\[" + section + @"\][ \t]*\r?\n", RegexOptions.Multiline);

        if (Line(key).IsMatch(text)) text = Line(key).Replace(text, m => line, 1);
        else if (header.IsMatch(text)) text = header.Replace(text, m => m.Value + line + "\r\n", 1);
        else text += "[" + section + "]\r\n" + line + "\r\n";

        // Never leave a half-written file behind.
        File.WriteAllText(path + ".new", text, new UTF8Encoding(false));
        if (File.Exists(path)) File.Replace(path + ".new", path, null); else File.Move(path + ".new", path);
    }
}

// Legacy of Solaris made Silver's boss grab miss a player who stands still. This puts the original file back.
class SilverGrab
{
    readonly string arc, state, backup, game, tools;

    public SilverGrab(string folder, string launcherFolder)
    {
        arc = Path.Combine(folder, @"patched\files\xenon\archives\player.arc");
        game = Path.Combine(folder, @"game\xenon\archives\player.arc");
        state = Path.Combine(folder, @"launcher\silver_grab.txt");
        backup = Path.Combine(folder, @"launcher\player_before_silver_grab.arc");
        tools = Path.Combine(launcherFolder, "tools");
    }

    public bool Available { get { return File.Exists(arc) && File.Exists(game) && File.Exists(Path.Combine(tools, "modmerge.exe")) && File.Exists(Path.Combine(tools, "u8extract.exe")); } }

    // A new setup replaces the archive, so only trust the note if it still matches.
    public bool Enabled { get { return File.Exists(state) && File.Exists(backup) && File.ReadAllText(state).Trim() == Hash(arc); } }

    static string Hash(string file)
    {
        using (var sha = SHA256.Create()) using (var stream = File.OpenRead(file)) return BitConverter.ToString(sha.ComputeHash(stream));
    }

    static void Run(string exe, params string[] arguments)
    {
        var info = new ProcessStartInfo(exe, string.Join(" ", arguments.Select(a => "\"" + a + "\""))) { UseShellExecute = false, CreateNoWindow = true };
        using (var process = Process.Start(info))
        {
            process.WaitForExit();
            if (process.ExitCode != 0) throw new Exception(Path.GetFileName(exe) + " failed.");
        }
    }

    public void Set(bool enable)
    {
        if (enable == Enabled) return;
        Directory.CreateDirectory(Path.GetDirectoryName(state));

        if (!enable)
        {
            Install(backup);
            File.Delete(state);
            return;
        }

        var temp = Path.Combine(Path.GetTempPath(), "soleanna_" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(temp);
        try
        {
            Run(Path.Combine(tools, "u8extract.exe"), game, Path.Combine(temp, "original"));
            var original = Directory.GetFiles(Path.Combine(temp, "original"), "boss_silver.lub", SearchOption.AllDirectories).Single();
            var changed = Path.Combine(temp, "player.arc");
            File.Copy(arc, changed);
            Run(Path.Combine(tools, "modmerge.exe"), "--add-file", changed, "xenon/player/boss_silver.lub", original);
            File.Copy(arc, backup, true);
            File.WriteAllText(state, Hash(changed));
            Install(changed);
        }
        finally { Directory.Delete(temp, true); }
    }

    void Install(string file)
    {
        File.Copy(file, arc + ".new", true);
        File.Replace(arc + ".new", arc, null);
    }
}

class Launcher
{
    const string Exe = "MarathonRecomp.exe";

    class Version { public string Name, Text, Folder; }

    readonly string home = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
    readonly List<Version> versions = new List<Version>();
    Window window; StackPanel versionList, page; WrapPanel tabs; TextBlock versionText, status; Button play;
    Version current; GameConfig config; string tab = "Display"; bool busy;

    [STAThread]
    static int Main(string[] arguments)
    {
        try { return new Launcher().Start(arguments); }
        catch (Exception error) { MessageBox.Show(error.Message, "Legend of Soleanna Recompiled", MessageBoxButton.OK, MessageBoxImage.Error); return 1; }
    }

    int Start(string[] arguments)
    {
        using (var stream = typeof(Launcher).Assembly.GetManifestResourceStream("Window.xaml")) window = (Window)XamlReader.Load(stream);
        versionList = (StackPanel)window.FindName("Versions"); page = (StackPanel)window.FindName("Page"); tabs = (WrapPanel)window.FindName("Tabs");
        versionText = (TextBlock)window.FindName("VersionText"); status = (TextBlock)window.FindName("Status"); play = (Button)window.FindName("PlayButton");

        FindVersions();
        if (versions.Count == 0) throw new Exception("The game was not found. Keep the launcher in the same folder as " + Exe + ".");

        foreach (var version in versions)
        {
            var it = version;
            var button = new RadioButton { Content = it.Name, GroupName = "Version", Style = (Style)window.FindResource("Pick"), Margin = new Thickness(0, 0, 0, 8) };
            button.Checked += delegate { Select(it); };
            versionList.Children.Add(button);
        }

        foreach (var name in new[] { "Display", "Sound", "Game", "Extras" })
        {
            var it = name;
            var button = new RadioButton { Content = it, GroupName = "Tab", Style = (Style)window.FindResource("Pick") };
            button.Checked += delegate { tab = it; ShowPage(); };
            tabs.Children.Add(button);
        }

        ((RadioButton)versionList.Children[0]).IsChecked = true;
        ((RadioButton)tabs.Children[0]).IsChecked = true;
        play.Click += delegate { Play(); };
        window.Activated += delegate { Refresh(); };

        // For testing: --picture <file> <tab> saves how the window looks without showing it.
        if (arguments.Length == 3 && arguments[0] == "--picture") { Picture(arguments[1], arguments[2]); return 0; }

        new Application().Run(window);
        return 0;
    }

    void FindVersions()
    {
        if (File.Exists(Path.Combine(home, Exe)))
        {
            var modded = Directory.Exists(Path.Combine(home, "patched"));
            versions.Add(new Version { Folder = home, Name = modded ? "Legacy of Solaris" : "Original game",
                Text = modded ? "Sonic '06 with new areas, new moves and many fixes." : "Sonic '06 as it was released, with fixes for PC." });
        }

        // An unmodded copy can sit in "original", or anywhere else that launcher.txt points to.
        var original = Path.Combine(home, "original"); var note = Path.Combine(home, "launcher.txt");
        if (File.Exists(note)) original = Path.GetFullPath(Path.Combine(home, File.ReadAllText(note).Trim()));
        if (File.Exists(Path.Combine(original, Exe)))
            versions.Add(new Version { Folder = original.TrimEnd('\\'), Name = "Original game", Text = "Sonic '06 as it was released, with fixes for PC. It has its own saves and settings." });
    }

    void Select(Version version)
    {
        current = version; config = new GameConfig(version.Folder); versionText.Text = version.Text;
        if (tabs.Children.Count > 0) ShowPage();
        Refresh();
    }

    // The game writes its settings when it closes, which would undo changes made here meanwhile.
    bool IsRunning()
    {
        foreach (var process in Process.GetProcessesByName(Path.GetFileNameWithoutExtension(Exe)))
        {
            try { if (string.Equals(process.MainModule.FileName, Path.Combine(current.Folder, Exe), StringComparison.OrdinalIgnoreCase)) return true; }
            catch (Exception) { }
        }
        return false;
    }

    void Refresh()
    {
        if (busy) return;
        var running = IsRunning();
        page.IsEnabled = !running; play.IsEnabled = !running;
        status.Text = running ? "The game is open. Close it to change settings." : "";
    }

    void Play()
    {
        Refresh();
        if (!play.IsEnabled) return;
        try { Process.Start(new ProcessStartInfo(Path.Combine(current.Folder, Exe)) { WorkingDirectory = current.Folder, UseShellExecute = false }); window.Close(); }
        catch (Exception error) { status.Text = "The game didn't start: " + error.Message; }
    }

    void ShowPage()
    {
        page.Children.Clear();
        switch (tab)
        {
            case "Display":
                Switch("Fullscreen", "", "Video", "Fullscreen", true);
                Choice("Picture sharpness", "Higher looks sharper but needs a stronger graphics card.", "Video", "ResolutionScale", "1", false,
                    "0.5", "50% (fastest)", "0.75", "75%", "1", "100%", "1.5", "150%", "2", "200% (sharpest)");
                Choice("Frame rate", "The game was made for 60 or less. Higher can cause glitches.", "Video", "FPS", "60", false, "30", "30", "60", "60 (recommended)", "120", "120", "144", "144", "240", "240");
                Switch("VSync", "Prevents tearing.", "Video", "VSync", true);
                Choice("Edge smoothing", "", "Video", "AntiAliasing", "4x MSAA", true, "Off", "Off", "2x MSAA", "Low", "4x MSAA", "Medium", "8x MSAA", "High");
                Choice("Shadows", "", "Video", "ShadowResolution", "4096", true, "1024", "Low", "2048", "Medium", "4096", "High", "8192", "Very high");
                Choice("Reflections", "", "Video", "ReflectionResolution", "Half", true, "Quarter", "Low", "Half", "Medium", "Full", "High");
                Switch("Show frame rate", "", "Video", "ShowFPS", false);
                break;
            case "Sound":
                Volume("Overall volume", "MasterVolume", "1");
                Volume("Music", "MusicVolume", "0.6");
                Volume("Effects", "EffectsVolume", "0.6");
                Choice("Speakers", "", "Audio", "ChannelConfiguration", "Stereo", true, "Stereo", "Stereo", "Surround", "Surround");
                Switch("Mute when in the background", "", "Audio", "MuteOnFocusLost", true);
                break;
            case "Game":
                Choice("Text language", "", "System", "Language", "English", true, "English", "English", "Japanese", "Japanese", "German", "German", "French", "French", "Spanish", "Spanish", "Italian", "Italian");
                Choice("Voices", "", "System", "VoiceLanguage", "English", true, "English", "English", "Japanese", "Japanese");
                Switch("Subtitles", "", "System", "Subtitles", true);
                Switch("Hints", "", "System", "Hints", true);
                Choice("Button pictures", "", "Input", "ControllerIcons", "Auto", true, "Auto", "Automatic", "Xbox", "Xbox", "PlayStation", "PlayStation");
                break;
            default:
                Switch("Unlimited lives", "Removes the life counter.", "Codes", "DisableLives", false);
                Switch("Skip character change scenes", "No cutscene when you switch to another character.", "Codes", "DisableAmigoChangeCutscenes", false);
                Switch("Faster title screen", "No waiting before you can press a button.", "Codes", "DisableTitleInputDelay", false);
                var silver = new SilverGrab(current.Folder, home);
                if (silver.Available) SilverSwitch(silver);
                break;
        }
    }

    void Row(string title, string text, FrameworkElement control)
    {
        var row = new DockPanel { MinHeight = 40 };
        DockPanel.SetDock(control, Dock.Right); row.Children.Add(control);
        System.Windows.Automation.AutomationProperties.SetName(control, title);
        var words = new StackPanel { VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(0, 0, 20, 0) };
        words.Children.Add(new TextBlock { Text = title });
        if (text != "") words.Children.Add(new TextBlock { Text = text, FontSize = 13, TextWrapping = TextWrapping.Wrap, Foreground = new SolidColorBrush(Color.FromRgb(0xA9, 0xBA, 0xD1)) });
        row.Children.Add(words);
        page.Children.Add(new Border { Child = row, Background = (Brush)window.FindResource("Panel"), CornerRadius = new CornerRadius(6), Padding = new Thickness(16, 7, 16, 7), Margin = new Thickness(0, 0, 8, 6) });
    }

    void Save(string section, string key, string value)
    {
        try
        {
            if (IsRunning()) { Refresh(); return; }
            config.Set(section, key, value); status.Text = "";
        }
        catch (Exception error) { status.Text = "The setting wasn't saved: " + error.Message; }
    }

    void Switch(string title, string text, string section, string key, bool fallback)
    {
        var box = new CheckBox { IsChecked = config.Get(key, fallback ? "true" : "false") == "true" };
        RoutedEventHandler save = delegate { Save(section, key, box.IsChecked == true ? "true" : "false"); };
        box.Checked += save; box.Unchecked += save;
        Row(title, text, box);
    }

    void Choice(string title, string text, string section, string key, string fallback, bool quoted, params string[] pairs)
    {
        var box = new ComboBox(); var now = config.Get(key, fallback); var values = new List<string>(); double number, other;
        for (var i = 0; i < pairs.Length; i += 2)
        {
            values.Add(pairs[i]); box.Items.Add(pairs[i + 1]);
            if (pairs[i] == now || (!quoted && double.TryParse(now, NumberStyles.Float, CultureInfo.InvariantCulture, out number)
                && double.TryParse(pairs[i], NumberStyles.Float, CultureInfo.InvariantCulture, out other) && Math.Abs(number - other) < 0.001)) box.SelectedIndex = i / 2;
        }
        // Keep a value that was set in the game itself or by hand.
        if (box.SelectedIndex < 0) { values.Add(now); box.Items.Add(now + " (custom)"); box.SelectedIndex = values.Count - 1; }
        box.SelectionChanged += delegate { var value = values[box.SelectedIndex]; Save(section, key, quoted ? "\"" + value + "\"" : value); };
        Row(title, text, box);
    }

    void Volume(string title, string key, string fallback)
    {
        double value; double.TryParse(config.Get(key, fallback), NumberStyles.Float, CultureInfo.InvariantCulture, out value);
        var slider = new Slider { Value = Math.Round(value * 100), IsSnapToTickEnabled = true, TickFrequency = 5, SmallChange = 5, LargeChange = 10 };
        var number = new TextBlock { Text = slider.Value + "%", Width = 52, TextAlignment = TextAlignment.Right, VerticalAlignment = VerticalAlignment.Center };
        slider.ValueChanged += delegate { number.Text = slider.Value + "%"; Save("Audio", key, (slider.Value / 100).ToString("0.##", CultureInfo.InvariantCulture)); };
        System.Windows.Automation.AutomationProperties.SetName(slider, title);
        var both = new StackPanel { Orientation = Orientation.Horizontal }; both.Children.Add(slider); both.Children.Add(number);
        Row(title, "", both);
    }

    void SilverSwitch(SilverGrab silver)
    {
        var box = new CheckBox { IsChecked = silver.Enabled };
        RoutedEventHandler change = async delegate
        {
            if (busy) return;
            var on = box.IsChecked == true; string problem = "";
            busy = true;
            if (IsRunning()) { box.IsChecked = !on; busy = false; Refresh(); return; }
            page.IsEnabled = play.IsEnabled = versionList.IsEnabled = tabs.IsEnabled = false; status.Text = "Changing Silver's fight...";
            try { await Task.Run(delegate { silver.Set(on); }); }
            catch (Exception error) { problem = "That didn't work: " + error.Message; box.IsChecked = !on; }
            busy = false; versionList.IsEnabled = tabs.IsEnabled = true; Refresh();
            if (problem != "") status.Text = problem;
        };
        box.Checked += change; box.Unchecked += change;
        Row("Silver's original grab", "In Sonic's fight against Silver, he can grab you while you stand still, as in the original. Harder!", box);
    }

    void Picture(string file, string name)
    {
        foreach (RadioButton button in tabs.Children) if ((string)button.Content == name) button.IsChecked = true;
        Refresh();
        var root = (FrameworkElement)window.Content; window.Content = null;
        var host = new Border { Child = root, Background = window.Background, Width = 1024, Height = 620 };
        host.Resources = window.Resources; System.Windows.Documents.TextElement.SetForeground(host, window.Foreground);
        System.Windows.Documents.TextElement.SetFontFamily(host, window.FontFamily); System.Windows.Documents.TextElement.SetFontSize(host, window.FontSize);
        host.Measure(new Size(1024, 620)); host.Arrange(new Rect(0, 0, 1024, 620)); host.UpdateLayout();
        var picture = new RenderTargetBitmap(1024, 620, 96, 96, PixelFormats.Pbgra32); picture.Render(host);
        var encoder = new PngBitmapEncoder(); encoder.Frames.Add(BitmapFrame.Create(picture));
        using (var stream = File.Create(file)) encoder.Save(stream);
    }
}
