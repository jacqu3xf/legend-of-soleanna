// How the launcher looks and sounds. Modelled on the setup of Marathon Recompiled, with its pictures.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Interop;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Media.Animation;
using System.Windows.Media.Imaging;
using System.Windows.Shapes;
using Path = System.Windows.Shapes.Path;

// One line that can be chosen, on the left or in the box on the right.
class Entry : Grid
{
    public string About = "", Label = ""; public Action Act; public Func<int, string> Turn; public bool IsTab, Current;
    readonly Border bar = new Border { CornerRadius = new CornerRadius(20, 0, 0, 20), BorderThickness = new Thickness(1.5, 1.5, 0, 1.5) };
    readonly StackPanel arrows = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(16, 0, 0, 0) };
    readonly TextBlock state; bool enabled = true, picked;
    public TextBlock Less, More;

    static Brush Fade(Color from, Color middle, Color to) { return new LinearGradientBrush(new GradientStopCollection { new GradientStop(from, 0), new GradientStop(middle, 0.55), new GradientStop(to, 1) }, 0); }
    static readonly Brush Dark = Fade(Color.FromArgb(245, 0, 4, 14), Color.FromArgb(200, 0, 4, 14), Color.FromArgb(20, 0, 4, 14)), Blue = Fade(Color.FromRgb(20, 124, 196), Color.FromArgb(235, 14, 96, 178), Color.FromArgb(40, 14, 96, 178)),
        Here = Fade(Color.FromArgb(235, 10, 66, 130), Color.FromArgb(200, 8, 50, 108), Color.FromArgb(20, 8, 50, 108)), Edge = Fade(Colors.White, Color.FromArgb(190, 255, 255, 255), Color.FromArgb(0, 255, 255, 255)), Cyan = new SolidColorBrush(Color.FromRgb(112, 250, 255));

    public Entry(string title, string state, string text, bool turns, FontFamily font, double size)
    {
        Background = Brushes.Transparent; Cursor = Cursors.Hand; MinHeight = 42; Margin = new Thickness(0, 0, 0, 7); Children.Add(bar);
        for (var i = 0; i < 3; i++) arrows.Children.Add(new Path { Data = Geometry.Parse("M0,0 L6,8 L0,16 H4.5 L10.5,8 L4.5,0 Z"), Fill = Cyan, Margin = new Thickness(0, 0, -1, 0) });
        Children.Add(arrows);
        var words = new StackPanel { VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(60, 5, turns ? 250 : state == "" ? 20 : 110, 5) };
        words.Children.Add(new TextBlock { Text = title, FontFamily = font, FontSize = size, Foreground = Brushes.White, TextTrimming = TextTrimming.CharacterEllipsis });
        if (text != "") words.Children.Add(new TextBlock { Text = text, FontSize = 15.5, TextWrapping = TextWrapping.Wrap, Foreground = new SolidColorBrush(Color.FromRgb(0xB8, 0xD0, 0xF4)), Margin = new Thickness(0, 1, 0, 1) });
        Children.Add(words);
        this.state = new TextBlock { Text = state, FontFamily = state == "\u2714" ? new FontFamily("Segoe UI Symbol") : font, FontSize = state == "\u2714" ? 20 : size - 1, Foreground = state == "\u2714" ? new SolidColorBrush(Color.FromRgb(0x8C, 0xF0, 0xA8)) : Cyan, VerticalAlignment = VerticalAlignment.Center, HorizontalAlignment = HorizontalAlignment.Center };
        if (!turns) { this.state.HorizontalAlignment = HorizontalAlignment.Right; this.state.Margin = new Thickness(0, 0, 24, 0); Children.Add(this.state); }
        else
        {
            var turner = new Grid { Width = 216, HorizontalAlignment = HorizontalAlignment.Right, Margin = new Thickness(0, 0, 14, 0) }; turner.Children.Add(this.state);
            Less = new TextBlock { Text = "\u25C4", HorizontalAlignment = HorizontalAlignment.Left }; More = new TextBlock { Text = "\u25BA", HorizontalAlignment = HorizontalAlignment.Right };
            foreach (var side in new[] { Less, More }) { side.FontFamily = new FontFamily("Segoe UI Symbol"); side.FontSize = 17; side.Foreground = Brushes.White; side.VerticalAlignment = VerticalAlignment.Center; side.Padding = new Thickness(8, 6, 8, 6); side.Background = Brushes.Transparent; turner.Children.Add(side); }
            Children.Add(turner);
        }
        Label = title; Paint();
    }

    public string Value { set { state.Text = value; } }
    public bool Enabled { get { return enabled; } set { enabled = value; Opacity = value ? 1 : 0.45; } }
    public bool Picked { get { return picked; } set { if (picked != value) { picked = value; Paint(); if (value) Slide(); } } }

    public void Paint()
    {
        bar.Background = picked ? Blue : IsTab && Current ? Here : Dark; bar.BorderBrush = picked ? Edge : Brushes.Transparent; arrows.Visibility = picked || (IsTab && Current) ? Visibility.Visible : Visibility.Hidden;
        if (Less != null) Less.Visibility = More.Visibility = picked ? Visibility.Visible : Visibility.Hidden;
    }

    void Slide()
    {
        var i = 0;
        foreach (UIElement arrow in arrows.Children)
        {
            var move = new TranslateTransform(); arrow.RenderTransform = move; var wait = TimeSpan.FromMilliseconds(35 * i++);
            move.BeginAnimation(TranslateTransform.XProperty, new DoubleAnimation(-14, 0, TimeSpan.FromMilliseconds(110)) { BeginTime = wait }); arrow.BeginAnimation(OpacityProperty, new DoubleAnimation(0, 1, TimeSpan.FromMilliseconds(110)) { BeginTime = wait });
        }
    }
}

class Look
{
    public readonly Window Window; readonly Grid root; readonly StackPanel items, page, buttons; readonly ScrollViewer panel; readonly Canvas characters, arrows, frame; readonly TextBlock header, info; readonly FontFamily font;
    readonly List<Entry> left = new List<Entry>(), right = new List<Entry>(); int leftAt, rightAt; bool inside, resume, keep; string keepTitle; Point? mouse; bool seen;
    readonly Dictionary<string, BitmapSource> pictures = new Dictionary<string, BitmapSource>(); readonly string cache = System.IO.Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Soleanna Launcher");
    public static bool Still; // For pictures of the window, without movement
    public Action Picked = delegate { }; // The person went to another line

    static Stream Resource(string name) { return typeof(Look).Assembly.GetManifestResourceStream(name); }

    public Look()
    {
        using (var stream = Resource("Window.xaml")) Window = (Window)XamlReader.Load(stream);
        root = Find<Grid>("Root"); items = Find<StackPanel>("Items"); page = Find<StackPanel>("Page"); buttons = Find<StackPanel>("Buttons"); panel = Find<ScrollViewer>("Panel"); characters = Find<Canvas>("Characters"); arrows = Find<Canvas>("Arrows"); frame = Find<Canvas>("Frame"); header = Find<TextBlock>("Header"); info = Find<TextBlock>("Info");
        // Windows can only use fonts and sounds from files.
        try { Directory.CreateDirectory(cache); Extract("Michroma-Regular.ttf"); font = new FontFamily(new Uri(cache + "\\"), "./#Michroma"); } catch (Exception) { font = new FontFamily("Segoe UI Semibold"); }
        header.FontFamily = font; var area = SystemParameters.WorkArea; Window.Width = Math.Min(1180, area.Width * 0.9); Window.Height = Window.Width * 9 / 16 + 36;
        Window.Icon = Load("game_icon.png");
        Frame(); Chevrons(); Parade();
    }

    T Find<T>(string name) { return (T)Window.FindName(name); }
    string Extract(string name)
    {
        var file = System.IO.Path.Combine(cache, name);
        using (var stream = Resource(name)) if (!File.Exists(file) || new FileInfo(file).Length != stream.Length) using (var output = File.Create(file)) stream.CopyTo(output);
        return file;
    }

    // ---- Pictures

    BitmapSource Load(string name)
    {
        if (!pictures.ContainsKey(name)) using (var stream = Resource(name)) { var image = new BitmapImage(); image.BeginInit(); image.CacheOption = BitmapCacheOption.OnLoad; image.StreamSource = stream; image.EndInit(); image.Freeze(); pictures[name] = image; }
        return pictures[name];
    }

    // A part of a picture, optionally coloured.
    Image Piece(string name, int x, int y, int w, int h, double left, double top, double width, double height, Color? tint = null)
    {
        BitmapSource part = new CroppedBitmap(Load(name), new Int32Rect(x, y, w, h));
        if (tint != null)
        {
            var plain = new FormatConvertedBitmap(part, PixelFormats.Bgra32, null, 0); var pixels = new byte[w * h * 4]; plain.CopyPixels(pixels, w * 4, 0); var c = tint.Value;
            for (var i = 0; i < pixels.Length; i += 4) { pixels[i] = (byte)(pixels[i] * c.B / 255); pixels[i + 1] = (byte)(pixels[i + 1] * c.G / 255); pixels[i + 2] = (byte)(pixels[i + 2] * c.R / 255); pixels[i + 3] = (byte)(pixels[i + 3] * c.A / 255); }
            part = BitmapSource.Create(w, h, 96, 96, PixelFormats.Bgra32, null, pixels, w * 4);
        }
        part.Freeze(); var image = new Image { Source = part, Width = width, Height = height, Stretch = Stretch.Fill }; Canvas.SetLeft(image, left); Canvas.SetTop(image, top); return image;
    }

    // The numbers are those of Marathon Recompiled's common_menu.cpp.
    void Frame()
    {
        const string art = "main_menu1.png"; var red = Color.FromRgb(168, 15, 15); Action<UIElement> add = piece => frame.Children.Add(piece);
        var gap = new Rectangle { Width = 1280, Height = 100, Fill = new LinearGradientBrush(Color.FromRgb(0, 103, 255), Color.FromRgb(0, 92, 229), 90) }; add(gap);
        add(Piece(art, 0, 301, 300, 50, -43.5, 81.3, 300, 50, red)); add(Piece(art, 300, 301, 300, 50, 256, 81.3, 1026, 50, red));
        add(Piece(art, 201, 501, 264, 50, 324, 78.3, 270, 48, Color.FromArgb(90, 255, 120, 0))); add(Piece(art, 201, 501, 264, 50, 213, 78.3, 270, 48, Color.FromArgb(38, 255, 100, 0)));
        // A highlight that runs along the red strip now and then
        var light = Piece(art, 201, 501, 264, 50, 1290, 78.3, 270, 48, Color.FromArgb(120, 255, 172, 0)); add(light);
        light.BeginAnimation(Canvas.LeftProperty, new DoubleAnimationUsingKeyFrames { RepeatBehavior = RepeatBehavior.Forever, Duration = TimeSpan.FromSeconds(9), KeyFrames = { new DiscreteDoubleKeyFrame(1290, KeyTime.FromTimeSpan(TimeSpan.Zero)), new LinearDoubleKeyFrame(1290, KeyTime.FromTimeSpan(TimeSpan.FromSeconds(6))), new LinearDoubleKeyFrame(-280, KeyTime.FromTimeSpan(TimeSpan.FromSeconds(7.4))) } });
        frame.ClipToBounds = false;
        add(Piece(art, 0, 154, 250, 144, -46, -0.2, 250, 145)); add(Piece(art, 250, 154, 750, 144, 203.5, -0.2, 1080, 145));
        add(Piece(art, 1, 0, 700, 128, -60, 604, 700, 128)); var other = Piece(art, 1, 0, 700, 128, 640, 604, 700, 128); other.RenderTransformOrigin = new Point(0.5, 0.5); other.RenderTransform = new ScaleTransform(-1, 1); add(other);
    }

    // The big arrows that light up one after the other
    void Chevrons()
    {
        Action<double, double, double, double, bool, double, double> add = (x, y, w, h, turned, strength, begin) =>
        {
            var arrow = Piece("arrow.png", 0, 0, 400, 434, x, y, w, h); if (turned) { arrow.RenderTransformOrigin = new Point(0.5, 0.5); arrow.RenderTransform = new ScaleTransform(-1, 1); }
            arrow.Opacity = strength; arrows.Children.Add(arrow); Func<double, KeyTime> at = frames => KeyTime.FromTimeSpan(TimeSpan.FromSeconds(frames / 60));
            arrow.BeginAnimation(UIElement.OpacityProperty, new DoubleAnimationUsingKeyFrames { RepeatBehavior = RepeatBehavior.Forever, KeyFrames = { new LinearDoubleKeyFrame(0, at(0)), new LinearDoubleKeyFrame(0, at(begin)), new LinearDoubleKeyFrame(strength, at(begin + 5)), new LinearDoubleKeyFrame(strength, at(110)), new LinearDoubleKeyFrame(0, at(231)) } });
        };
        for (var i = 0; i < 10; i++) { var x = 1280 - i * 150 - 200 + 90; add(x, 232, 200, 217, false, (5 + 40 * Math.Max(0, Math.Min(1, x / 1280.0))) / 255, 3 * (10 - i)); }
        for (var i = 0; i < 8; i++) { var x = i * 230 - 400 + 308; add(x, 123, 400, 434, true, (45 - 40 * Math.Max(0, Math.Min(1, x / 1280.0))) / 255, 27 + 3 * (8 - i)); }
    }

    // One character after another pops in, stays for a while and fades away, in turns on the left and on the right.
    readonly string[] cast = Enumerable.Range(1, 8).Select(i => "install_00" + i + ".png").ToArray(); readonly Image[] shown = new Image[2]; int turn;
    void Parade()
    {
        var random = new Random(); if (!Still) for (var i = cast.Length - 1; i > 0; i--) { var n = random.Next(i + 1); var name = cast[i]; cast[i] = cast[n]; cast[n] = name; }
        Pop(); if (Still) { Pop(); return; }
        var timer = new System.Windows.Threading.DispatcherTimer { Interval = TimeSpan.FromSeconds(1.2) };
        timer.Tick += delegate { timer.Interval = TimeSpan.FromSeconds(5); if (Window.WindowState != WindowState.Minimized) Pop(); }; timer.Start();
    }

    void Pop()
    {
        var drops = new Dictionary<char, double> { { '3', -20 }, { '5', 135 }, { '6', 60 }, { '7', 125 }, { '8', 165 } };
        var place = turn % 2; var name = cast[turn % cast.Length]; turn++; double drop; if (!drops.TryGetValue(name[10], out drop)) drop = 40;
        var old = shown[place]; var side = place == 0 ? -1 : 1; Func<double, double, double, DoubleAnimation> ease = (from, to, time) => new DoubleAnimation(from, to, TimeSpan.FromSeconds(time)) { EasingFunction = new CubicEase { EasingMode = EasingMode.EaseOut } };
        if (old != null) { var fade = ease(1, 0, 0.9); fade.Completed += delegate { characters.Children.Remove(old); }; old.BeginAnimation(UIElement.OpacityProperty, fade); }
        var image = new Image { Source = Load(name), Width = 900, Height = 900 }; RenderOptions.SetBitmapScalingMode(image, BitmapScalingMode.Linear); Canvas.SetLeft(image, place == 0 ? -20 : 480); Canvas.SetTop(image, drop + 20); characters.Children.Add(image); shown[place] = image;
        if (Still) return;
        var move = new TranslateTransform(); var size = new ScaleTransform(1, 1, 450, 450); image.RenderTransform = new TransformGroup { Children = { size, move } };
        image.BeginAnimation(UIElement.OpacityProperty, ease(0, 1, 0.7)); move.BeginAnimation(TranslateTransform.XProperty, ease(side * 130, 0, 0.8)); size.BeginAnimation(ScaleTransform.ScaleXProperty, ease(0.93, 1, 0.8)); size.BeginAnimation(ScaleTransform.ScaleYProperty, ease(0.93, 1, 0.8));
    }

    // ---- What is on the screen

    public void Title(string text) { header.Text = text; }
    public void Info(string text, bool wrong) { info.Text = text; info.Foreground = wrong ? new SolidColorBrush(Color.FromRgb(0xFF, 0xC9, 0x7A)) : Brushes.White; }

    // Keep(): the next screen is the same one again, so stay at the same line.
    public void Keep() { keep = true; keepTitle = header.Text; }
    public void Clear() { items.Children.Clear(); page.Children.Clear(); left.Clear(); right.Clear(); bar = null; }

    public Entry Item(string title, string about, bool big, Action act) { return Add(left, items, new Entry(title, "", "", false, font, 21) { About = about, Act = act, MinHeight = 48 }); }
    public void Tab(string title, bool current, bool done, string about, bool enabled, Action show) { var entry = Add(left, items, new Entry(title, done ? "\u2714" : "", "", false, font, 19) { About = about, Act = show, IsTab = true, Current = current, Enabled = enabled || current }); entry.Paint(); }
    public Entry Row(string title, string state, string text, Func<int, string> turn, Action act, string about) { return Add(right, page, new Entry(title, state, text, turn != null, font, 16.5) { About = about, Act = act, Turn = turn }); }

    Entry Add(List<Entry> list, Panel place, Entry entry)
    {
        System.Windows.Automation.AutomationProperties.SetName(entry, ((TextBlock)((StackPanel)entry.Children[2]).Children[0]).Text);
        list.Add(entry); place.Children.Add(entry);
        entry.MouseMove += delegate { if (seen) { seen = false; Pick(list, list.IndexOf(entry), true); } };
        entry.MouseLeftButtonUp += (s, e) => { if (!list.Contains(entry)) return; seen = false; Pick(list, list.IndexOf(entry), true); if (entry.Turn != null && entry.Enabled) Change(entry.Less.IsMouseOver ? -1 : 1); else Go(); };
        return entry;
    }

    public void Words(string text, double size, bool gap = false) { page.Children.Add(new TextBlock { Text = text, FontSize = size, TextWrapping = TextWrapping.Wrap, Foreground = Brushes.White, LineHeight = size * 1.4, Margin = new Thickness(4, gap ? 10 : 0, 10, 14) }); }
    public void Logo() { page.Children.Add(new Image { Source = Load("logo.png"), Width = 610, HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(0, 26, 0, 22) }); }

    // After a screen is complete
    public void Ready()
    {
        var same = keep && keepTitle == header.Text; keep = false; var current = left.FindIndex(e => e.IsTab && e.Current);
        if (same && resume && right.Count > 0) inside = true; resume = same && (resume || inside) && right.Count == 0; // Lines come back after something ran
        if (!same) { inside = false; leftAt = Math.Max(0, current); rightAt = 0; panel.ScrollToTop(); } else if (current >= 0 && inside) leftAt = current;
        leftAt = Math.Min(leftAt, left.Count - 1); rightAt = Math.Max(0, Math.Min(rightAt, right.Count - 1)); if (right.Count == 0) inside = false; Show();
        if (!same) { page.Opacity = 1; page.BeginAnimation(UIElement.OpacityProperty, new DoubleAnimation(0, 1, TimeSpan.FromMilliseconds(180)) { FillBehavior = FillBehavior.Stop }); }
    }

    public Entry Current { get { return inside ? right.ElementAtOrDefault(rightAt) : left.ElementAtOrDefault(leftAt); } }

    void Show()
    {
        for (var i = 0; i < left.Count; i++) left[i].Picked = !inside && i == leftAt; for (var i = 0; i < right.Count; i++) right[i].Picked = inside && i == rightAt;
        if (inside && Current != null) { if (rightAt == 0) panel.ScrollToTop(); else Current.BringIntoView(); }
    }

    void Pick(List<Entry> list, int at, bool byMouse)
    {
        var now = list == right; if (inside == now && at == (now ? rightAt : leftAt)) return;
        inside = now; if (now) rightAt = at; else leftAt = at; Sound("cursor"); Show(); Picked();
        // Going through the tabs shows what is in them. With the mouse this waits for the click.
        if (!now && !byMouse && Current.IsTab && !Current.Current && Current.Enabled) { var act = Current.Act; keep = false; act(); }
    }

    // The window may open under a mouse that lies still, which doesn't count.
    public bool MouseMoved() { var at = Mouse.GetPosition(root); var first = mouse == null; if (!first && Math.Abs(at.X - mouse.Value.X) + Math.Abs(at.Y - mouse.Value.Y) < 2) return false; mouse = at; seen = !first; return seen; }

    public void Move(int way)
    {
        var list = inside ? right : left; if (list.Count == 0) return; var at = inside ? rightAt : leftAt;
        for (var i = 0; i < list.Count; i++) { at = (at + way + list.Count) % list.Count; if (list[at].Enabled) { Pick(list, at, false); return; } }
    }

    public void Enter() { if (inside || right.Count == 0) return; var first = right.FindIndex(e => e.Enabled); if (first < 0) return; inside = true; rightAt = first; Sound("cursor"); Show(); Picked(); }
    public bool Leave() { if (!inside) return false; inside = false; var tab = left.FindIndex(e => e.IsTab && e.Current); if (tab < 0) { inside = right.Count > 0 && left.Count == 0; if (header.Text == "CREDITS") return false; } else leftAt = tab; Sound("cursor"); Show(); Picked(); return true; }

    public bool Change(int way)
    {
        var entry = Current; if (entry == null || !inside || entry.Turn == null || !entry.Enabled) return false;
        entry.Value = entry.Turn(way); Sound("move"); return true;
    }

    public void Go()
    {
        var entry = Current; if (entry == null) return; if (!entry.Enabled) { Sound("cannot_deside"); return; }
        if (entry.Turn != null) { Change(1); return; }
        if (entry.IsTab && entry.Current) { Enter(); return; }
        Sound(entry.IsTab ? "cursor" : "main_deside"); if (entry.Act != null) entry.Act();
    }

    // ---- Progress

    Border bar; TextBlock barText; const double BarWidth = 690;
    public void Bar(string text, double amount)
    {
        barText = new TextBlock { FontFamily = font, FontSize = 17, Foreground = Brushes.White, Margin = new Thickness(4, 26, 0, 12) }; page.Children.Add(barText);
        bar = new Border { Height = 18, CornerRadius = new CornerRadius(9), HorizontalAlignment = HorizontalAlignment.Left, Background = new SolidColorBrush(Color.FromRgb(112, 250, 255)) };
        page.Children.Add(new Border { Child = bar, Width = BarWidth + 8, HorizontalAlignment = HorizontalAlignment.Left, Padding = new Thickness(3), CornerRadius = new CornerRadius(13), Background = Brushes.Black, BorderBrush = Brushes.White, BorderThickness = new Thickness(1.5) });
        Progress(text, amount);
    }

    public void Progress(string text, double amount)
    {
        if (bar == null) return; barText.Text = text + (amount >= 0 ? "   " + (int)(amount * 100) + "%" : "..."); bar.Width = Math.Max(18, BarWidth * Math.Max(0, amount));
    }

    // ---- The buttons at the bottom

    public void ShowHints(string pad, bool back, Action go, Action leave)
    {
        buttons.Children.Clear(); var y = pad == "PlayStation" ? 57 : 0;
        Action<int, string, string, Action> add = (x, key, text, act) =>
        {
            var one = new StackPanel { Orientation = Orientation.Horizontal, Background = Brushes.Transparent, Cursor = Cursors.Hand, Margin = new Thickness(buttons.Children.Count > 0 ? 24 : 0, 0, 0, 0) };
            if (pad != "") one.Children.Add(new Image { Source = new CroppedBitmap(Load("controller.png"), new Int32Rect(x, y, 28, 27)), Width = 27, Height = 26 });
            else one.Children.Add(new Border { BorderBrush = Brushes.White, BorderThickness = new Thickness(1.2), CornerRadius = new CornerRadius(4), Padding = new Thickness(7, 0, 7, 1), VerticalAlignment = VerticalAlignment.Center, Child = new TextBlock { Text = key, FontSize = 14, Foreground = Brushes.White, FontWeight = FontWeights.SemiBold } });
            one.Children.Add(new TextBlock { Text = text, FontFamily = font, FontSize = 16, Foreground = Brushes.White, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(8, 0, 0, 0) });
            one.MouseLeftButtonUp += delegate { act(); }; buttons.Children.Add(one);
        };
        add(0, "Enter", "Select", go); if (back) add(28, "Esc", "Back", leave);
    }

    // ---- Sound

    readonly Dictionary<string, MediaPlayer> sounds = new Dictionary<string, MediaPlayer>(); MediaPlayer music; double loudness;
    public void Sound(string name)
    {
        if (!Window.IsVisible) return;
        try { if (!sounds.ContainsKey(name)) { var player = new MediaPlayer { Volume = 0.35 }; player.Open(new Uri(Extract(name + ".wav"))); sounds[name] = player; } sounds[name].Stop(); sounds[name].Play(); } catch (Exception) { }
    }

    public void Music(double volume)
    {
        loudness = volume; var file = System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory, @"data\music\result_and_chill.mp3");
        if (music == null)
        {
            if (volume <= 0 || !File.Exists(file)) return;
            music = new MediaPlayer { Volume = 0 }; music.MediaEnded += delegate { music.Position = TimeSpan.Zero; music.Play(); }; music.Open(new Uri(file)); music.Play(); Fade(volume * 0.6, 2500); return;
        }
        Fade(volume * 0.6, 150);
    }

    void Fade(double to, int milliseconds) { if (music != null) Glide(music.Volume, to, milliseconds); }
    int glide;
    async void Glide(double from, double to, int milliseconds) { var mine = ++glide; for (var t = 0; t <= milliseconds; t += 30) { if (mine != glide) return; music.Volume = from + (to - from) * t / milliseconds; await Task.Delay(30); } if (mine == glide) music.Volume = to; }
    public void Quiet(bool quiet) { if (music != null) { if (quiet) music.Pause(); else music.Play(); } }
    public async Task FadeOut() { Fade(0, 900); root.BeginAnimation(UIElement.OpacityProperty, new DoubleAnimation(1, 0, TimeSpan.FromMilliseconds(900))); await Task.Delay(1000); }

    public void Picture(string file)
    {
        var target = new RenderTargetBitmap(1280, 720, 96, 96, PixelFormats.Pbgra32); target.Render(root); var encoder = new PngBitmapEncoder(); encoder.Frames.Add(BitmapFrame.Create(target));
        using (var stream = File.Create(file)) encoder.Save(stream);
    }

    public void Save(string file)
    {
        Find<Viewbox>("Box").Child = null; var host = new Border { Child = root, Width = 1280, Height = 720 };
        System.Windows.Documents.TextElement.SetFontFamily(host, Window.FontFamily); System.Windows.Documents.TextElement.SetFontSize(host, Window.FontSize); System.Windows.Documents.TextElement.SetForeground(host, Window.Foreground);
        host.Measure(new Size(1280, 720)); host.Arrange(new Rect(0, 0, 1280, 720)); host.UpdateLayout();
        var target = new RenderTargetBitmap(1280, 720, 96, 96, PixelFormats.Pbgra32); target.Render(host); var encoder = new PngBitmapEncoder(); encoder.Frames.Add(BitmapFrame.Create(target)); using (var stream = File.Create(file)) encoder.Save(stream);
    }
}

// Windows' own window for choosing a folder. .NET only has an old one.
static class Folders
{
    [ComImport, Guid("DC1C5A9C-E88A-4dde-A5A1-60F82A20AEF7")] class Dialog { }
    [ComImport, Guid("42f85136-db7e-439c-85f1-e4075d135fc8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IDialog
    {
        [PreserveSig] int Show(IntPtr owner); void SetFileTypes(uint count, IntPtr types); void SetFileTypeIndex(uint index); void GetFileTypeIndex(out uint index); void Advise(IntPtr events, out uint cookie); void Unadvise(uint cookie);
        void SetOptions(uint options); void GetOptions(out uint options); void SetDefaultFolder(IItem item); void SetFolder(IItem item); void GetFolder(out IItem item); void GetCurrentSelection(out IItem item);
        void SetFileName([MarshalAs(UnmanagedType.LPWStr)] string name); void GetFileName([MarshalAs(UnmanagedType.LPWStr)] out string name); void SetTitle([MarshalAs(UnmanagedType.LPWStr)] string title);
        void SetOkButtonLabel([MarshalAs(UnmanagedType.LPWStr)] string text); void SetFileNameLabel([MarshalAs(UnmanagedType.LPWStr)] string text); void GetResult(out IItem item);
    }
    [ComImport, Guid("43826d1e-e718-42ee-bc55-a1e261c37bfe"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IItem { void BindToHandler(IntPtr context, ref Guid handler, ref Guid type, out IntPtr result); void GetParent(out IItem parent); void GetDisplayName(uint kind, [MarshalAs(UnmanagedType.LPWStr)] out string name); }

    public static string Pick(Window owner, string title)
    {
        var dialog = (IDialog)new Dialog(); uint options; dialog.GetOptions(out options); dialog.SetOptions(options | 0x20 | 0x40); dialog.SetTitle(title); // Folders, real ones only
        if (dialog.Show(new WindowInteropHelper(owner).Handle) != 0) return null;
        IItem item; string path; dialog.GetResult(out item); item.GetDisplayName(0x80058000, out path); return path;
    }
}
