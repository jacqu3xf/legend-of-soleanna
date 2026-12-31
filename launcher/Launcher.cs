// Legend of Soleanna Recompiled: the launcher.
// Built by build.ps1 with the C# compiler that comes with Windows, so keep to C# 5.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;
using Microsoft.Win32;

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

class Launcher
{
    class Version { public bool Modded; public string Name, Text, Picture, Folder; }

    // Where this file is. Setup puts everything it makes next to it.
    readonly string home = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
    Setup setup; Version soleanna, marathon, current; GameConfig config;
    Window window; StackPanel items, page; Border panel; Image picture, logo; TextBlock header, info; Button go; FontFamily menuFont;
    readonly Dictionary<string, BitmapImage> pictures = new Dictionary<string, BitmapImage>();
    readonly DispatcherTimer downloads = new DispatcherTimer { Interval = TimeSpan.FromSeconds(3) };
    string screen = "main", problem = ""; Action goAction = delegate { }; bool busy, scanning; double amount = -1; string doing = "";

    [STAThread]
    static int Main(string[] arguments)
    {
        try { return new Launcher().Start(arguments); }
        catch (Exception error) { MessageBox.Show(error.Message, "Legend of Soleanna Recompiled", MessageBoxButton.OK, MessageBoxImage.Error); return 1; }
    }

    static Stream Resource(string name) { return typeof(Launcher).Assembly.GetManifestResourceStream(name); }

    int Start(string[] arguments)
    {
        setup = new Setup(home);
        using (var stream = Resource("Window.xaml")) window = (Window)XamlReader.Load(stream);
        items = (StackPanel)window.FindName("Items"); page = (StackPanel)window.FindName("Page"); panel = (Border)window.FindName("Panel"); picture = (Image)window.FindName("Picture"); logo = (Image)window.FindName("Logo");
        header = (TextBlock)window.FindName("Header"); info = (TextBlock)window.FindName("Info"); go = (Button)window.FindName("Go");
        logo.Source = Load("logo.png"); menuFont = LoadFont(); header.FontFamily = go.FontFamily = menuFont;

        // An older setup put the launcher into the game's own folder.
        var inside = File.Exists(Path.Combine(home, Setup.Exe)) && Directory.Exists(Path.Combine(home, "patched"));
        soleanna = new Version { Modded = true, Name = "LEGEND OF SOLEANNA", Picture = "kdv.jpg", Folder = inside ? home : setup.Soleanna, Text = "Sonic '06 with Legacy of Solaris: new areas, new moves and many fixes." };
        marathon = new Version { Name = "MARATHON RECOMPILED", Picture = "wvo.jpg", Folder = setup.Marathon, Text = "Sonic '06 as it was released, using Marathon Recompiled. Updates itself. It has its own saves." };
        Select(soleanna);

        go.Click += delegate { goAction(); };
        window.Activated += delegate { if (!busy) Refresh(); };
        window.Closing += (s, e) =>
        {
            if (!busy) return;
            if (MessageBox.Show(window, "Setup is still working. Stop it? You can continue later.", window.Title, MessageBoxButton.YesNo, MessageBoxImage.Question) == MessageBoxResult.Yes) setup.Stop(); else e.Cancel = true;
        };
        downloads.Tick += async delegate
        {
            if (scanning || busy || screen != "setup mods") return;
            scanning = true; var added = 0;
            try { added = await Task.Run(() => setup.AddDownloads()); } catch (Exception) { }
            scanning = false; if (added > 0 && screen == "setup mods") Show("setup mods");
        };

        // For testing: --picture <file> <screen> saves how a screen looks without showing the window.
        if (arguments.Length >= 3 && arguments[0] == "--picture") { if (arguments.Length > 3) { busy = true; doing = "Building the game (this takes a while the first time)"; amount = 0.42; } Show(arguments[2]); Save(arguments[1]); return 0; }

        // The first start goes straight to the setup.
        Show(Installed(soleanna) || Installed(marathon) ? "main" : NextStep());
        downloads.Start();
        new Application().Run(window);
        return 0;
    }

    BitmapImage Load(string name)
    {
        if (!pictures.ContainsKey(name)) using (var stream = Resource(name)) { var image = new BitmapImage(); image.BeginInit(); image.CacheOption = BitmapCacheOption.OnLoad; image.StreamSource = stream; image.EndInit(); image.Freeze(); pictures[name] = image; }
        return pictures[name];
    }

    // Windows can only use a font from a file.
    static FontFamily LoadFont()
    {
        try
        {
            var folder = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Soleanna Launcher"); var file = Path.Combine(folder, "Michroma-Regular.ttf"); Directory.CreateDirectory(folder);
            using (var stream = Resource("Michroma-Regular.ttf")) if (!File.Exists(file) || new FileInfo(file).Length != stream.Length) using (var output = File.Create(file)) stream.CopyTo(output);
            return new FontFamily(new Uri(folder + "\\"), "./#Michroma");
        }
        catch (Exception) { return new FontFamily("Segoe UI Semibold"); }
    }

    static bool Installed(Version version) { return File.Exists(Path.Combine(version.Folder, Setup.Exe)); }
    void Select(Version version) { current = version; config = new GameConfig(version.Folder); picture.Source = Load(version.Picture); }

    // ---- Screens

    void Refresh() { Show(screen); }

    void Show(string name)
    {
        var refocus = items.Children.OfType<RadioButton>().Any(b => b.IsKeyboardFocused);
        screen = name; items.Children.Clear(); page.Children.Clear();
        var words = name.Split(' ');
        panel.Visibility = words[0] == "main" ? Visibility.Collapsed : Visibility.Visible; logo.Visibility = words[0] == "main" ? Visibility.Visible : Visibility.Collapsed;
        if (words[0] == "main") Main(words.Length > 1 ? words[1] : ""); else if (words[0] == "options") Options(words[1]); else SetupScreen(words[1]);
        if (problem != "") info.Text = problem;
        info.Foreground = new SolidColorBrush(problem != "" ? Color.FromRgb(0xFF, 0xC9, 0x7A) : Colors.White);
        if (refocus) foreach (RadioButton button in items.Children) if (button.IsChecked == true) button.Focus();
    }

    void Item(string text, bool selected, string mark, Action choose)
    {
        var button = new RadioButton { Content = text, IsChecked = selected, Tag = mark, Style = (Style)window.FindResource("Item"), FontFamily = menuFont, IsEnabled = !busy || selected };
        button.Checked += delegate { problem = ""; choose(); };
        items.Children.Add(button);
    }

    void Go(string text, bool enabled, Action action) { go.Content = text; go.IsEnabled = enabled && !busy; goAction = action; }

    void Main(string choice)
    {
        header.Text = "MAIN MENU";
        Item(soleanna.Name, choice == "" && current == soleanna, "", delegate { Select(soleanna); Show("main"); });
        Item(marathon.Name, choice == "" && current == marathon, "", delegate { Select(marathon); Show("main"); });
        Item("OPTIONS", choice == "options", "", delegate { Show("main options"); });
        Item("SETUP", choice == "setup", "", delegate { Show("main setup"); });

        if (choice == "options") { info.Text = "Display, sound and more, for " + Pretty(current) + "."; Go("OPEN", true, delegate { Show("options display"); }); }
        else if (choice == "setup") { info.Text = "Add your game and the mods, or build the game again after an update."; Go("OPEN", true, delegate { Show(NextStep()); }); }
        else
        {
            var running = IsRunning(); info.Text = running ? "The game is open." : current.Text;
            if (Installed(current)) Go("PLAY", !running, Play);
            else if (current == soleanna || !setup.HasGame) Go("SET UP", true, delegate { Show(NextStep()); });
            else Go("INSTALL", true, InstallMarathon);
        }
    }

    static string Pretty(Version version) { return version.Modded ? "Legend of Soleanna" : "Marathon Recompiled"; }

    bool IsRunning()
    {
        foreach (var process in Process.GetProcessesByName(Path.GetFileNameWithoutExtension(Setup.Exe)))
            try { if (string.Equals(process.MainModule.FileName, Path.Combine(current.Folder, Setup.Exe), StringComparison.OrdinalIgnoreCase)) return true; } catch (Exception) { }
        return false;
    }

    async void Play()
    {
        if (IsRunning()) { Refresh(); return; }
        if (current == marathon && setup.MarathonVersion != null)
        {
            // Playing always works, even without internet.
            info.Text = "Looking for updates..."; go.IsEnabled = false;
            try { if (await Task.Run(() => setup.NewestMarathon()) != setup.MarathonVersion) await Task.Run(() => setup.InstallMarathon(delegate { })); } catch (Exception) { }
        }
        try { Process.Start(new ProcessStartInfo(Path.Combine(current.Folder, Setup.Exe)) { WorkingDirectory = current.Folder, UseShellExecute = false }); window.Close(); }
        catch (Exception error) { problem = "The game didn't start: " + error.Message; Refresh(); }
    }

    async void InstallMarathon() { if (await Work("Downloading Marathon Recompiled", report => setup.InstallMarathon(report))) Show("main"); }

    // Runs something slow while the window stays usable.
    async Task<bool> Work(string what, Action<Action<double>> work)
    {
        busy = true; problem = ""; doing = what; amount = -1; Refresh(); info.Text = what;
        var shown = DateTime.MinValue;
        Action<double> report = value => { if (value >= 0 && value < 1 && (DateTime.Now - shown).TotalMilliseconds < 200) return; shown = DateTime.Now; window.Dispatcher.BeginInvoke(new Action(delegate { amount = value; Update(); })); };
        try { await Task.Run(() => work(report)); return true; }
        catch (Exception error) { problem = error.Message; return false; }
        finally { busy = false; doing = ""; Refresh(); }
    }

    ProgressBar bar; TextBlock barText;
    void Step(string text) { window.Dispatcher.BeginInvoke(new Action(delegate { doing = text; Update(); })); }
    void Update()
    {
        var text = doing + (amount >= 0 ? "  " + (int)(amount * 100) + "%" : "...");
        if (screen.StartsWith("setup") && bar != null) { bar.IsIndeterminate = amount < 0; bar.Value = Math.Max(0, amount) * 100; barText.Text = text; } else if (busy) info.Text = text;
    }

    void Bar()
    {
        barText = Words("", 14, 0, 14, 0, 6); bar = new ProgressBar(); page.Children.Add(bar); Update();
    }

    // ---- Setup

    string NextStep() { return !setup.HasGame ? "setup game" : setup.FindMods().Count < Setup.Needed.Length ? "setup mods" : !setup.HasTools ? "setup tools" : "setup build"; }

    void SetupScreen(string step)
    {
        var found = setup.FindMods(); bool game = setup.HasGame, mods = found.Count == Setup.Needed.Length, tools = setup.HasTools; const string done = "\u2714";
        header.Text = "SETUP"; picture.Source = Load(step == "game" ? "twn.jpg" : step == "mods" ? "kdv.jpg" : step == "tools" ? "egg.jpg" : "wvo.jpg");
        Item("1  YOUR GAME", step == "game", game ? done : "", delegate { Show("setup game"); });
        Item("2  THE MODS", step == "mods", mods ? done : "", delegate { Show("setup mods"); });
        Item("3  BUILD TOOLS", step == "tools", tools ? done : "", delegate { Show("setup tools"); });
        Item("4  BUILD", step == "build", Installed(soleanna) ? done : "", delegate { Show("setup build"); });
        Item("BACK", false, "", delegate { Select(current); Show("main"); });

        if (step == "game")
        {
            Words("Your copy of Sonic '06", 20); Words("You need the Xbox 360 version of Sonic the Hedgehog (2006) as an ISO file, made from your own disc. A normal one is right: Legacy of Solaris is added in the next step.", 14.5, 0, 6, 0, 10);
            if (game) { Words(done + "  Your game is ready.", 16, 0, 6, 0, 6); if (!setup.IsTestedGame()) Words("Heads up: this is another release than the one this was tested with, so setup could fail.", 14, 0, 0, 0, 6); }
            else if (busy) Bar();
            else
            {
                Row("ISO file", "It gets copied next to the launcher, which takes about 6 GB.", Button("Choose...", PickDisc));
                Row("Game folder", "If you already play Marathon Recompiled: its folder, or any with default.xex in it.", Button("Choose...", PickFolder));
            }
            info.Text = game ? "Next: the mods." : "Your files stay on your PC and are only read."; Go("NEXT", game, delegate { problem = ""; Show("setup mods"); });
        }
        else if (step == "mods")
        {
            Words("Download the mods", 20); Words("Open each page and download the newest file. The launcher finds them in your Downloads folder by itself.", 14.5, 0, 6, 0, 10);
            foreach (var mod in Setup.Needed)
            {
                var it = mod;
                if (found.ContainsKey(it.Key)) Row(it.Name, "by " + it.Author, new TextBlock { Text = done, FontSize = 20, FontFamily = new FontFamily("Segoe UI Symbol"), Foreground = new SolidColorBrush(Color.FromRgb(0x8C, 0xF0, 0xA8)), VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(0, 0, 10, 0) });
                else Row(it.Name, "by " + it.Author, Button(it.Link.EndsWith(".zip") ? "Download" : "Open page", delegate { Process.Start(it.Link); }));
            }
            if (busy) Bar(); else if (!mods) { var pick = Button("I saved them somewhere else...", PickMods); pick.HorizontalAlignment = HorizontalAlignment.Left; pick.Margin = new Thickness(0, 6, 0, 0); page.Children.Add(pick); }
            info.Text = mods ? "All mods are here. Next: the build tools." : "Still missing: " + (Setup.Needed.Length - found.Count) + ". Thank the authors on their pages if you like their work!"; Go("NEXT", mods, delegate { problem = ""; Show("setup tools"); });
        }
        else if (step == "tools")
        {
            Words("Build tools", 20); Words("The game gets built on your PC, from your own files. That's why nothing from SEGA or the mods is included in this download. It needs Microsoft's free C++ build tools and Git.", 14.5, 0, 6, 0, 10);
            if (tools) Words(done + "  The build tools are ready.", 16, 0, 6, 0, 6);
            else if (busy) Bar();
            else Row("Install them for me", "Several GB from Microsoft. Windows asks for permission once. By installing, you accept Microsoft's license terms.", Button("Install", InstallTools));
            info.Text = tools ? "Next: building the game." : "You can remove them again after the game is built."; Go("NEXT", tools, delegate { problem = ""; Show("setup build"); });
        }
        else
        {
            var ready = game && mods && tools;
            Words(Installed(soleanna) ? "Legend of Soleanna is ready" : "Build Legend of Soleanna", 20);
            Words("This puts your game and the mods together and builds the program. It can take half an hour or more, depending on your PC. It uses the whole processor meanwhile, so it's a good time for a break.", 14.5, 0, 6, 0, 10);
            if (busy) Bar(); else if (!ready) Words("Finish the steps before this one first.", 15);
            info.Text = busy ? "You can keep using your PC. Details are in setup.log." : Installed(soleanna) ? "Building again gets the newest version. Your saves stay." : "Needs about 15 GB of free space.";
            if (Installed(soleanna) && !busy) { var again = Button("Build again", Build); again.IsEnabled = ready && soleanna.Folder != home; again.HorizontalAlignment = HorizontalAlignment.Left; page.Children.Add(again); Go("DONE", true, delegate { problem = ""; Select(soleanna); Show("main"); }); }
            else Go("BUILD", ready, Build);
        }
    }

    async void PickDisc()
    {
        var pick = new OpenFileDialog { Title = "Choose your Sonic '06 ISO", Filter = "Disc images|*.iso|All files|*.*" };
        if (pick.ShowDialog(window) == true && await Work("Copying the game", report => setup.AddDisc(pick.FileName, report))) Show("setup game");
    }

    void PickFolder()
    {
        // Windows' small folder window needs another library, so ask for the file inside.
        var pick = new OpenFileDialog { Title = "Choose default.xex in your game folder", Filter = "The game|default.xex" };
        if (pick.ShowDialog(window) != true) return;
        problem = ""; try { setup.AddFolder(Path.GetDirectoryName(pick.FileName)); } catch (Exception error) { problem = error.Message; }
        Show("setup game");
    }

    async void PickMods()
    {
        var pick = new OpenFileDialog { Title = "Choose the mod downloads", Filter = "Archives|*.rar;*.zip;*.7z", Multiselect = true };
        if (pick.ShowDialog(window) != true) return;
        await Work("Adding the mods", delegate { foreach (var file in pick.FileNames) { var mod = setup.Identify(file); if (mod == null) throw new Exception(Path.GetFileName(file) + " isn't one of the mods in the list."); setup.AddMod(mod, file); } });
    }

    async void InstallTools() { await Work("Getting the build tools", report => setup.InstallTools(Step, report)); }
    async void Build() { if (await Work("Starting", report => setup.Build(Step, report))) Show("setup build"); }

    // ---- Options

    void Options(string tab)
    {
        header.Text = "OPTIONS"; var running = IsRunning();
        foreach (var name in new[] { "display", "sound", "game", "extras" }) { var it = name; Item(it.ToUpperInvariant(), it == tab, "", delegate { Show("options " + it); }); }
        Item("BACK", false, "", delegate { Show("main"); });
        info.Text = running ? "The game is open. Close it to change settings." : !Installed(current) ? "Set the game up first." : "Settings for " + Pretty(current) + ". They are saved right away.";
        page.IsEnabled = !running && Installed(current); Go("DONE", true, delegate { page.IsEnabled = true; Show("main"); });

        switch (tab)
        {
            case "display":
                Switch("Fullscreen", "", "Video", "Fullscreen", true);
                Choice("Picture sharpness", "Higher needs a stronger graphics card.", "Video", "ResolutionScale", "1", false, "0.5", "50% (fastest)", "0.75", "75%", "1", "100%", "1.5", "150%", "2", "200% (sharpest)");
                Choice("Frame rate", "Above 60 can cause glitches.", "Video", "FPS", "60", false, "30", "30", "60", "60 (recommended)", "120", "120", "144", "144", "240", "240");
                Switch("VSync", "Prevents tearing.", "Video", "VSync", true);
                Choice("Edge smoothing", "", "Video", "AntiAliasing", "4x MSAA", true, "Off", "Off", "2x MSAA", "Low", "4x MSAA", "Medium", "8x MSAA", "High");
                Choice("Shadows", "", "Video", "ShadowResolution", "4096", true, "1024", "Low", "2048", "Medium", "4096", "High", "8192", "Very high");
                Choice("Reflections", "", "Video", "ReflectionResolution", "Half", true, "Quarter", "Low", "Half", "Medium", "Full", "High");
                Switch("Show frame rate", "", "Video", "ShowFPS", false);
                break;
            case "sound":
                Volume("Overall volume", "MasterVolume", "1"); Volume("Music", "MusicVolume", "0.6"); Volume("Effects", "EffectsVolume", "0.6");
                Choice("Speakers", "", "Audio", "ChannelConfiguration", "Stereo", true, "Stereo", "Stereo", "Surround", "Surround");
                Switch("Mute when in the background", "", "Audio", "MuteOnFocusLost", true);
                break;
            case "game":
                Choice("Text language", "", "System", "Language", "English", true, "English", "English", "Japanese", "Japanese", "German", "German", "French", "French", "Spanish", "Spanish", "Italian", "Italian");
                Choice("Voices", "", "System", "VoiceLanguage", "English", true, "English", "English", "Japanese", "Japanese");
                Switch("Subtitles", "", "System", "Subtitles", true); Switch("Hints", "", "System", "Hints", true);
                Choice("Button pictures", "", "Input", "ControllerIcons", "Auto", true, "Auto", "Automatic", "Xbox", "Xbox", "PlayStation", "PlayStation");
                break;
            default:
                Switch("Unlimited lives", "Removes the life counter.", "Codes", "DisableLives", false);
                if (current.Modded) Switch("Skip logos and title screen", "Starts in the main menu with your save. Without a save, the title screen still appears.", "Codes", "SkipToMainMenu", false);
                else Switch("Skip logos", "Starts at the title screen.", "Codes", "BootDirectlyToTitle", false);
                break;
        }
    }

    // ---- Parts of a page

    TextBlock Words(string text, double size, double left = 0, double top = 0, double right = 0, double bottom = 0)
    {
        var words = new TextBlock { Text = text, FontSize = size, TextWrapping = TextWrapping.Wrap, Margin = new Thickness(left, top, right, bottom) }; if (size >= 20) { words.FontFamily = menuFont; words.FontSize = 18; }
        page.Children.Add(words); return words;
    }

    static Button Button(string text, Action action) { var button = new Button { Content = text }; button.Click += delegate { action(); }; return button; }

    void Row(string title, string text, FrameworkElement control)
    {
        var row = new DockPanel { MinHeight = 40 };
        DockPanel.SetDock(control, Dock.Right); row.Children.Add(control);
        System.Windows.Automation.AutomationProperties.SetName(control, control is Button ? ((Button)control).Content + " " + title : title);
        var words = new StackPanel { VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(0, 0, 18, 0) };
        words.Children.Add(new TextBlock { Text = title, FontWeight = FontWeights.SemiBold });
        if (text != "") words.Children.Add(new TextBlock { Text = text, FontSize = 13, TextWrapping = TextWrapping.Wrap, Foreground = new SolidColorBrush(Color.FromRgb(0xBF, 0xD2, 0xF7)) });
        row.Children.Add(words);
        page.Children.Add(new Border { Child = row, BorderBrush = new SolidColorBrush(Color.FromRgb(0x2A, 0x4A, 0x94)), BorderThickness = new Thickness(0, 0, 0, 1), Padding = new Thickness(4, 4, 8, 4) });
    }

    // The game writes its settings when it closes, which would undo changes made here meanwhile.
    void Save(string section, string key, string value)
    {
        try { if (IsRunning()) { Refresh(); return; } config.Set(section, key, value); }
        catch (Exception error) { info.Text = "The setting wasn't saved: " + error.Message; }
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
        var both = new StackPanel { Orientation = Orientation.Horizontal }; both.Children.Add(slider); both.Children.Add(number);
        System.Windows.Automation.AutomationProperties.SetName(slider, title);
        Row(title, "", both);
    }

    void Save(string file)
    {
        var root = (FrameworkElement)window.Content; window.Content = null;
        var host = new Border { Child = root, Background = window.Background, Resources = window.Resources };
        System.Windows.Documents.TextElement.SetFontFamily(host, window.FontFamily); System.Windows.Documents.TextElement.SetFontSize(host, window.FontSize); System.Windows.Documents.TextElement.SetForeground(host, window.Foreground);
        host.Measure(new Size(1120, 640)); host.Arrange(new Rect(0, 0, 1120, 640)); host.UpdateLayout();
        var target = new RenderTargetBitmap(1120, 640, 96, 96, PixelFormats.Pbgra32); target.Render(host);
        var encoder = new PngBitmapEncoder(); encoder.Frames.Add(BitmapFrame.Create(target));
        using (var stream = File.Create(file)) encoder.Save(stream);
    }
}
