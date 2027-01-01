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
using System.Windows.Input;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;
using Microsoft.Win32;

// A settings file, such as the game's config.toml. Only the values that are changed here are touched.
class Settings
{
    readonly string path;
    public Settings(string file) { path = file; }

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

partial class Launcher
{
    const string Title = "Legend of Soleanna Recompiled";
    // Where this file is. Setup puts everything it makes next to it.
    readonly string home = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
    Setup setup; string folder; Settings config, own; Look look; Window window; readonly Controllers controllers = new Controllers();
    readonly DispatcherTimer downloads = new DispatcherTimer { Interval = TimeSpan.FromSeconds(3) }, input = new DispatcherTimer(DispatcherPriority.Input) { Interval = TimeSpan.FromMilliseconds(15) };
    string screen = "", tab = "", problem = ""; bool busy, scanning, starting; double amount = -1; string doing = "";

    [STAThread]
    static int Main(string[] arguments)
    {
        try { return new Launcher().Start(arguments); }
        catch (Exception error) { MessageBox.Show(error.Message, Title, MessageBoxButton.OK, MessageBoxImage.Error); return 1; }
    }

    int Start(string[] arguments)
    {
        setup = new Setup(home);
        // An older setup put the launcher into the game's own folder.
        folder = File.Exists(Path.Combine(home, Setup.Exe)) && Directory.Exists(Path.Combine(home, "patched")) ? home : setup.Soleanna;
        config = new Settings(Path.Combine(folder, "config.toml")); own = new Settings(Path.Combine(home, "launcher.toml"));
        Look.Still = arguments.Length >= 3 && arguments[0] == "--picture"; look = new Look(); window = look.Window; look.Picked = () => { if (!busy) problem = ""; Describe(); };

        // For testing: --picture <file> <screen> [<tab>] saves how a screen looks without showing the window.
        if (arguments.Length >= 3 && arguments[0] == "--picture")
        {
            if (arguments.Length > 4) { busy = true; doing = "Building the game"; amount = 0.42; }
            Show(arguments[2], arguments.Length > 3 ? arguments[3] : ""); if (arguments.Length > 3) look.Enter(); Hints(); look.Save(arguments[1]); return 0;
        }

        window.PreviewKeyDown += (s, e) =>
        {
            var press = e.Key == Key.Up ? Press.Up : e.Key == Key.Down ? Press.Down : e.Key == Key.Left ? Press.Left : e.Key == Key.Right ? Press.Right : e.Key == Key.Enter || e.Key == Key.Space ? Press.Go : e.Key == Key.Escape || e.Key == Key.Back ? Press.Back : Press.None;
            if (press == Press.None || (e.IsRepeat && (press == Press.Go || press == Press.Back))) return;
            controllers.Used = false; Do(press); e.Handled = true;
        };
        window.PreviewMouseMove += delegate { if (look.MouseMoved()) controllers.Used = false; };
        input.Tick += delegate { var press = controllers.Read(window.IsActive); foreach (Press one in Enum.GetValues(typeof(Press))) if (one != Press.None && (press & one) != 0) { Do(one); break; } Hints(); };
        window.Activated += delegate { if (!busy && !starting) Refresh(); };
        window.StateChanged += delegate { look.Quiet(window.WindowState == WindowState.Minimized); };
        window.Closing += (s, e) =>
        {
            if (!busy) return;
            if (MessageBox.Show(window, "The installation is still running. Stop it?", Title, MessageBoxButton.YesNo, MessageBoxImage.Question) == MessageBoxResult.Yes) setup.Stop(); else e.Cancel = true;
        };
        downloads.Tick += async delegate
        {
            if (scanning || busy || screen != "setup" || tab != "mods") return;
            scanning = true; var added = 0;
            try { added = await Task.Run(() => setup.AddDownloads()); } catch (Exception) { }
            scanning = false; if (added > 0 && screen == "setup" && tab == "mods") { if (HasMods) Next("mods"); else Refresh(); }
        };

#if TEST
        if (arguments.Length == 2 && arguments[0] == "--script") { window.ShowActivated = false; window.IsHitTestVisible = false; window.Loaded += delegate { Script(File.ReadAllLines(arguments[1])); }; }
#endif
        Show("main", ""); downloads.Start(); input.Start(); window.Loaded += delegate { look.Music(Volume); }; new Application().Run(window);
        return 0;
    }

    double Volume { get { double value; double.TryParse(own.Get("Music", "0.4"), NumberStyles.Float, CultureInfo.InvariantCulture, out value); return Math.Max(0, Math.Min(1, value)); } }
    bool Installed { get { return File.Exists(Path.Combine(folder, Setup.Exe)); } }

    void Do(Press press)
    {
        if (starting) return;
        switch (press)
        {
            case Press.Up: look.Move(-1); break;
            case Press.Down: look.Move(1); break;
            case Press.Left: if (!look.Change(-1)) look.Leave(); break;
            case Press.Right: if (!look.Change(1)) look.Enter(); break;
            case Press.Go: look.Go(); break;
            case Press.Back: Back(); break;
        }
    }

    void Back()
    {
        if (look.Leave() || screen == "main") return;
        if (busy) { look.Sound("cannot_deside"); return; }
        problem = ""; look.Sound("window_close"); Show("main", "");
    }

    // The buttons at the bottom show what is used right now: a controller, or the keyboard and mouse.
    string hints = "";
    void Hints()
    {
        var choice = config.Get("ControllerIcons", "Auto"); var pad = choice == "PlayStation" ? "PlayStation" : choice == "Xbox" ? "Xbox" : controllers.PlayStation ? "PlayStation" : "Xbox";
        var now = (controllers.Used ? pad : "Keyboard") + (screen == "main" ? "" : " back"); if (now == hints) return; hints = now;
        look.ShowHints(controllers.Used ? pad : "", screen != "main", () => Do(Press.Go), () => Do(Press.Back));
    }

    // ---- Screens

    void Refresh() { look.Keep(); Show(screen, tab); }

    void Show(string name, string part)
    {
        screen = name; tab = part; look.Clear();
        if (name == "main") Main(); else if (name == "options") Options(part); else if (name == "credits") Credits(); else SetupScreen(part);
        look.Ready(); Describe(); Hints();
    }

    void Describe() { look.Info(problem != "" ? problem : busy ? "You can keep using your PC. The details are in setup.log." : look.Current == null ? "" : look.Current.About, problem != ""); }

    void Main()
    {
        look.Title("LEGEND OF SOLEANNA"); var running = IsRunning();
        if (Installed) look.Item("Play", running ? "The game is already open." : "Start the game.", true, Play).Enabled = !running;
        else look.Item("Install", "Add your copy of the game and the mods. It only takes a few steps.", true, () => Open("setup", NextStep()));
        look.Item("Options", "Picture, sound, controller and extras.", false, () => Open("options", "display"));
        if (Installed) look.Item("Setup", "Add episodes, or install the game again after an update.", false, () => Open("setup", "episodes"));
        look.Item("Credits", "The people who made this possible.", false, () => Open("credits", ""));
        look.Item("Exit", "Close the launcher.", false, () => window.Close());
        look.Logo(); look.Words("Sonic the Hedgehog (2006) with Legacy of Solaris, as a native PC game.", 21);
        look.Words("New areas, new moves and many fixes. Switch to your partner at any time.", 18, true);
    }

    void Open(string name, string part) { look.Sound("window_open"); problem = ""; Show(name, part); if (name == "setup" || name == "credits") look.Enter(); }

    void Credits()
    {
        look.Title("CREDITS"); look.Item("Back", "", false, Back);
        Action<string, string, string> person = (name, what, link) => look.Row(name, "", what, null, () => Browse(link), "Opens " + link.Replace("https://", "").TrimEnd('/') + " in your browser.");
        look.Words("This is built on their work. If you like it, please support them.", 18);
        person("Marathon Recompiled", "The native PC version of Sonic '06 that this is built on, by the sonicnext-dev team. This launcher's look, pictures and sounds are from it too.", "https://github.com/sonicnext-dev/MarathonRecomp");
        person("Legacy of Solaris", "The mod, by JotaroPowered and the Lost Legacy Team.", "https://github.com/lost-legacy-team/LoS-Mod_Files_X");
        person("Khronos and Physics Overhaul", "The mods that Legacy of Solaris builds on, by GordinRamsay.", "https://gamebanana.com/mods/616041");
        person("Result & Chill Lofi", "The music in this launcher, by Hotline Sehwani & SilverIceSound.", "https://www.youtube.com/results?search_query=Result+%26+Chill+Lofi+Hotline+Sehwani+SilverIceSound");
        person("SlickTVO", "Creator of Legend of Soleanna Recompiled.", "https://github.com/jacqu3xf/legend-of-soleanna");
        look.Words("Sonic the Hedgehog is by SEGA and Sonic Team. This is a fan project that isn't connected with or endorsed by any of them. Made with AI.", 16, true);
    }

    bool IsRunning()
    {
        foreach (var process in Process.GetProcessesByName(Path.GetFileNameWithoutExtension(Setup.Exe)))
            try { if (string.Equals(process.MainModule.FileName, Path.Combine(folder, Setup.Exe), StringComparison.OrdinalIgnoreCase)) return true; } catch (Exception) { }
        return false;
    }

    async void Play()
    {
        if (IsRunning()) { Refresh(); return; }
        starting = true;
        try
        {
            if (folder != home) setup.Connect();
            Process.Start(new ProcessStartInfo(Path.Combine(folder, Setup.Exe)) { WorkingDirectory = folder, UseShellExecute = false });
            await look.FadeOut(); window.Close();
        }
        catch (Exception error) { starting = false; problem = "The game didn't start: " + error.Message; Refresh(); }
    }

    // Runs something slow while the window stays usable.
    async Task<bool> Run(string what, Action<Action<double>> work)
    {
        busy = true; problem = ""; doing = what; amount = -1; Refresh();
        var shown = DateTime.MinValue;
        Action<double> report = value => { if (value >= 0 && value < 1 && (DateTime.Now - shown).TotalMilliseconds < 100) return; shown = DateTime.Now; window.Dispatcher.BeginInvoke(new Action(delegate { amount = value; look.Progress(doing, amount); })); };
        try { await Task.Run(() => work(report)); return true; }
        catch (Exception error) { problem = error.Message; look.Sound("cannot_deside"); return false; }
        finally { busy = false; doing = ""; Refresh(); }
    }

    void Step(string text) { window.Dispatcher.BeginInvoke(new Action(delegate { doing = text; look.Progress(doing, amount); })); }

    // ---- Setup

    bool HasMods { get { return setup.FindMods().Count == Setup.Needed.Length; } }
    string NextStep() { return !setup.HasGame ? "game" : !HasMods ? "mods" : "install"; }
    void Next(string step) { problem = ""; Show("setup", step); look.Enter(); }

    void SetupScreen(string step)
    {
        var found = setup.FindMods(); bool game = setup.HasGame, mods = found.Count == Setup.Needed.Length;
        look.Title("SETUP");
        look.Tab("Game", step == "game", game, "Your copy of Sonic the Hedgehog (2006).", !busy, () => Show("setup", "game"));
        look.Tab("Mods", step == "mods", mods, "Legacy of Solaris and the mods that it needs.", !busy, () => Show("setup", "mods"));
        look.Tab("Episodes", step == "episodes", setup.EpisodeCount > 0, "The extra episodes (DLC), if you have them. This step is optional.", !busy, () => Show("setup", "episodes"));
        look.Tab("Install", step == "install", Installed, "Put everything together.", !busy, () => Show("setup", "install"));

        if (step == "game")
        {
            look.Words("You need the Xbox 360 version of Sonic the Hedgehog (2006), as an ISO file made from your own disc. A normal one is right, the mods come in the next step.", 18);
            if (busy) { look.Bar(doing, amount); return; }
            if (game) { look.Words("\u2714  Your game is ready." + (setup.IsTestedGame() ? "" : " It's another release than the one this was tested with, so the installation could fail."), 20); look.Row("Next", "", "", null, () => Next("mods"), "On to the mods."); return; }
            look.Row("Choose your ISO file", "", "", null, PickDisc, "It gets copied next to the launcher, which takes about 6 GB. Your file stays as it is.");
            look.Row("Use a game folder", "", "", null, PickFolder, "If you already play Marathon Recompiled: its folder, or any other with default.xex in it.");
        }
        else if (step == "mods")
        {
            look.Words(mods ? "\u2714  All mods are here." : "Open each page and download the newest file. The launcher finds them in your Downloads folder by itself.", mods ? 20 : 18);
            if (busy) { look.Bar(doing, amount); return; }
            if (mods) look.Row("Next", "", "", null, () => Next("install"), "All mods are here.");
            foreach (var mod in Setup.Needed)
            {
                var it = mod; var here = found.ContainsKey(it.Key);
                look.Row(it.Name, here ? "\u2714" : "Get it", "by " + it.Author, null, () => { if (!here) Browse(it.Link); }, here ? "This one is here." : "Opens the download page in your browser.");
            }
            if (!mods) look.Row("I saved them somewhere else", "", "", null, PickMods, "Choose the downloaded files yourself.");
        }
        else if (step == "episodes")
        {
            var count = setup.EpisodeCount;
            look.Words("The extra episodes that were sold for the console: Boss Attack, Team Attack Amigo and Very Hard. The game works without them.", 18);
            if (busy) { look.Bar(doing, amount); return; }
            if (count > 0) look.Words("\u2714  " + count + " of " + setup.EpisodesInAll + " episodes are here.", 20);
            if (count < setup.EpisodesInAll) look.Row("Choose the folder with your episodes", "", "", null, PickEpisodes, "The files as they are on the console, or the \"dlc\" folder of a Marathon Recompiled.");
            if (!Installed) look.Row(count > 0 ? "Next" : "Skip", "", "", null, () => Next(NextStep()), "You can add them at any time.");
        }
        else
        {
            if (busy) { look.Words("This takes a few minutes, depending on your PC. A good time for a short break.", 18); look.Bar(doing, amount); return; }
            if (Installed && problem == "")
            {
                look.Words("\u2714  Everything is ready. Have fun!", 21);
                look.Row("Play", "", "", null, Play, "Start the game."); look.Row("Install again", "", "", null, Install, "After an update of this launcher or a mod. Your saves and settings stay."); return;
            }
            look.Words("This puts your game and the mods together. Your own files are only read.", 18);
            var row = look.Row("Install", "", "", null, Install, game && mods ? "Takes a few minutes and needs about 8 GB of free space." : "Finish the steps before this one first."); row.Enabled = game && mods;
            if (setup.EpisodeCount == 0) look.Row("Add episodes first", "Optional", "", null, () => Next("episodes"), "The extra episodes (DLC), if you have them. You can also do this later.");
        }
    }

#if TEST
    // build.ps1 -Test: presses buttons from a file instead of a person, one per line: a key, "wait <seconds>", "done" (until nothing runs), "pick <file or folder>" or "shot <file>".
    string picked;
    static void Browse(string link) { }
    string[] Choose(string title, string types, bool several) { return picked.Split('|'); }
    string ChooseFolder(string title) { return picked; }
    async void Script(string[] lines)
    {
        foreach (var line in lines)
        {
            var words = line.Split(new[] { ' ' }, 2); Press press;
            if (words[0] == "wait") await Task.Delay((int)(double.Parse(words[1], CultureInfo.InvariantCulture) * 1000)); else if (words[0] == "pick") picked = words[1];
            else if (words[0] == "done") { await Task.Delay(500); while (busy) await Task.Delay(200); await Task.Delay(300); }
            else if (words[0] == "shot") look.Picture(words[1]); else if (words[0] == "end") window.Close(); else if (Enum.TryParse(words[0], out press)) { Do(press); await Task.Delay(120); }
            File.AppendAllText(Path.Combine(home, "test.log"), line + " -> " + screen + " " + tab + " | " + (look.Current == null ? "" : look.Current.Label) + " | " + problem + "\r\n");
        }
    }
#else
    string[] Choose(string title, string types, bool several) { var pick = new OpenFileDialog { Title = title, Filter = types, Multiselect = several }; return pick.ShowDialog(window) == true ? pick.FileNames : null; }
    static void Browse(string link) { Process.Start(link); }
    string ChooseFolder(string title) { return Folders.Pick(window, title); }
#endif

    async void PickDisc()
    {
        var files = Choose("Choose your ISO of Sonic the Hedgehog (2006)", "Disc images|*.iso|All files|*.*", false);
        if (files != null && await Run("Copying the game", report => setup.AddDisc(files[0], report))) Next("mods");
    }

    void PickFolder()
    {
        var chosen = ChooseFolder("Choose your game folder"); if (chosen == null) return;
        problem = ""; try { setup.AddFolder(chosen); } catch (Exception error) { problem = error.Message; Refresh(); return; }
        Next("mods");
    }

    async void PickMods()
    {
        var files = Choose("Choose the mod downloads", "Archives|*.rar;*.zip;*.7z", true); if (files == null) return;
        await Run("Adding the mods", delegate { foreach (var file in files) { var mod = setup.Identify(file); if (mod == null) throw new Exception(Path.GetFileName(file) + " isn't one of the mods in the list."); setup.AddMod(mod, file); } }); if (HasMods) Next("mods");
    }

    async void PickEpisodes()
    {
        var chosen = ChooseFolder("Choose the folder with your episodes"); if (chosen == null) return;
        await Run("Adding the episodes", delegate { setup.AddEpisodes(chosen); });
    }

    async void Install() { if (await Run("Starting", report => setup.Build(Step, report))) { look.Sound("deside"); Next("install"); } }

    // ---- Options

    void Options(string name)
    {
        look.Title("OPTIONS");
        foreach (var pair in new[] { "Display|Sharpness, frame rate and graphics.", "Sound|Volume and speakers.", "Game|Languages, subtitles and hints.", "Controller|Button pictures.", "Extras|Unlimited lives, the debug menu and more.", "Launcher|The music in here." })
        {
            var words = pair.Split('|'); var key = words[0].ToLowerInvariant();
            look.Tab(words[0], key == name, false, words[1], true, () => Show("options", key));
        }
        if (name == "launcher")
        {
            look.Row("Music", Percent(Volume), "", way => { var value = Math.Max(0, Math.Min(1, Math.Round((Volume + way * 0.1) * 10) / 10)); own.Set("Launcher", "Music", value.ToString("0.0", CultureInfo.InvariantCulture)); look.Music(value); return Percent(value); }, null, "Result & Chill Lofi by Hotline Sehwani & SilverIceSound.");
            return;
        }
        if (!Installed) { look.Words("Install the game first. Then its options are here.", 20); return; }
        if (IsRunning()) { look.Words("The game is open. Close it to change its options here, or use the options in the game.", 20); return; }

        switch (name)
        {
            case "display":
                Switch("Fullscreen", "Off plays in a window that you can resize.", "Video", "Fullscreen", true);
                Choice("Picture sharpness", "Higher needs a stronger graphics card.", "Video", "ResolutionScale", "1", false, "0.5", "50%", "0.75", "75%", "1", "100%", "1.5", "150%", "2", "200%");
                Choice("Frame rate", "60 is recommended. Higher ones can cause glitches.", "Video", "FPS", "60", false, "30", "30", "60", "60", "120", "120", "144", "144", "240", "240");
                Switch("VSync", "Prevents tearing.", "Video", "VSync", true);
                Choice("Edge smoothing", "Makes edges look less jagged (MSAA).", "Video", "AntiAliasing", "4x MSAA", true, "Off", "Off", "2x MSAA", "Low", "4x MSAA", "Medium", "8x MSAA", "High");
                Choice("Shadows", "Higher makes shadows sharper.", "Video", "ShadowResolution", "4096", true, "1024", "Low", "2048", "Medium", "4096", "High", "8192", "Very high");
                Choice("Reflections", "Higher makes reflections sharper.", "Video", "ReflectionResolution", "Half", true, "Quarter", "Low", "Half", "Medium", "Full", "High");
                Switch("Show frame rate", "In a corner of the screen.", "Video", "ShowFPS", false);
                break;
            case "sound":
                Loudness("Overall volume", "MasterVolume", "1"); Loudness("Music", "MusicVolume", "0.6"); Loudness("Effects", "EffectsVolume", "0.6");
                Choice("Speakers", "Choose Surround only if you have more than two.", "Audio", "ChannelConfiguration", "Stereo", true, "Stereo", "Stereo", "Surround", "Surround");
                Switch("Mute in the background", "When another window is in front.", "Audio", "MuteOnFocusLost", true);
                break;
            case "game":
                Choice("Text", "The language of menus and subtitles.", "System", "Language", "English", true, "English", "English", "Japanese", "Japanese", "German", "German", "French", "French", "Spanish", "Spanish", "Italian", "Italian");
                Choice("Voices", "The language that the characters speak.", "System", "VoiceLanguage", "English", true, "English", "English", "Japanese", "Japanese");
                Switch("Subtitles", "In scenes and while playing.", "System", "Subtitles", true); Switch("Hints", "The hint rings that explain things.", "System", "Hints", true);
                break;
            case "controller":
                Choice("Button pictures", "Used in the game and in this launcher. Automatic follows your controller.", "Input", "ControllerIcons", "Auto", true, "Auto", "Automatic", "Xbox", "Xbox", "PlayStation", "PlayStation");
                look.Words("In the game: press LB (L1) when a partner is with you to play as them.", 18, true);
                break;
            default:
                Switch("Unlimited lives", "Removes the life counter.", "Codes", "DisableLives", false);
                Switch("Skip to the main menu", "Without logos and title screen. This needs a save.", "Codes", "SkipToMainMenu", false);
                Switch("Debug menu", "Cheats that work while you play. Press F5, or both sticks at once.", "Codes", "DebugMenu", false);
                Switch("Level select", "Start any stage with any character. Press F6 in the game.", "Codes", "LevelSelect", false);
                break;
        }
    }

    static string Percent(double value) { return value <= 0 ? "Off" : Math.Round(value * 100) + "%"; }

    // The game writes its settings when it closes, which would undo changes made here meanwhile.
    void Save(string section, string key, string value)
    {
        try { if (IsRunning()) { Refresh(); return; } config.Set(section, key, value); hints = ""; }
        catch (Exception error) { problem = "The setting wasn't saved: " + error.Message; Describe(); }
    }

    void Switch(string title, string about, string section, string key, bool fallback) { Choice(title, about, section, key, fallback ? "true" : "false", false, "false", "Off", "true", "On"); }

    void Choice(string title, string about, string section, string key, string fallback, bool quoted, params string[] pairs)
    {
        var now = config.Get(key, fallback); var values = new List<string>(); var names = new List<string>(); var at = -1; double number, other;
        for (var i = 0; i < pairs.Length; i += 2)
        {
            values.Add(pairs[i]); names.Add(pairs[i + 1]);
            if (pairs[i] == now || (!quoted && double.TryParse(now, NumberStyles.Float, CultureInfo.InvariantCulture, out number)
                && double.TryParse(pairs[i], NumberStyles.Float, CultureInfo.InvariantCulture, out other) && Math.Abs(number - other) < 0.001)) at = i / 2;
        }
        // Keep a value that was set in the game itself or by hand.
        if (at < 0) { values.Add(now); names.Add(now); at = values.Count - 1; }
        look.Row(title, names[at], "", way => { at = (at + way + values.Count) % values.Count; Save(section, key, quoted ? "\"" + values[at] + "\"" : values[at]); return names[at]; }, null, about);
    }

    void Loudness(string title, string key, string fallback)
    {
        double value; double.TryParse(config.Get(key, fallback), NumberStyles.Float, CultureInfo.InvariantCulture, out value);
        look.Row(title, Percent(value), "", way => { value = Math.Max(0, Math.Min(1, Math.Round((value + way * 0.05) * 20) / 20)); Save("Audio", key, value.ToString("0.##", CultureInfo.InvariantCulture)); return Percent(value); }, null, "In steps of 5%.");
    }
}
