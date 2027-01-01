// Your files: the disc image, the mod downloads and the extra episodes. Install.cs makes the game from them.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

class Mod
{
    public string Key, Name, Author, Link;
    public Func<string, bool> Is; // Decides by the title in mod.ini, or "Core.xex"
}

partial class Setup
{
    public const string Exe = "MarathonRecomp.exe";
    const string TestedGame = "373689b7c8bc839fbc00f55f756da7a1ff55d786d043423606db8bf7f3905c94";

    public readonly string Home, Game, Dlc, Mods, Data, Soleanna, Work, Log;
    public readonly List<Process> Running = new List<Process>();

    public static readonly Mod[] Needed =
    {
        new Mod { Key = "khronos", Name = "Khronos", Author = "GordinRamsay", Link = "https://gamebanana.com/mods/616041", Is = t => t == "Khronos" },
        new Mod { Key = "resources", Name = "Khronos Resources (on the same page)", Author = "GordinRamsay", Link = "https://gamebanana.com/mods/616041", Is = t => t == "Core.xex" },
        new Mod { Key = "physics", Name = "Complete Physics Overhaul", Author = "GordinRamsay", Link = "https://gamebanana.com/mods/616044", Is = t => t == "Physics" },
        new Mod { Key = "companion", Name = "Physics Companion", Author = "GordinRamsay", Link = "https://gamebanana.com/mods/616042", Is = t => t == "Physics Companion" },
        new Mod { Key = "solaris", Name = "Legacy of Solaris", Author = "JotaroPowered and Lost Legacy Team", Link = "https://github.com/lost-legacy-team/LoS-Mod_Files_X/archive/refs/heads/master.zip", Is = t => t.StartsWith("Legacy of Solaris") }
    };

    public Setup(string home)
    {
        Home = home; Game = Path.Combine(home, "game"); Dlc = Path.Combine(home, "dlc"); Mods = Path.Combine(home, "mods"); Data = Path.Combine(home, "data");
        Soleanna = Path.Combine(home, "Soleanna"); Work = Path.Combine(home, "build"); Log = Path.Combine(home, "setup.log");
    }

    // ---- The game

    static readonly string[] GameFiles = { "default.xex", @"xenon\archives\shader.arc", @"xenon\archives\shader_lt.arc", @"xenon\archives\player.arc", @"win32\archives\sprite.arc" };
    public static bool IsGame(string folder) { return GameFiles.All(f => File.Exists(Path.Combine(folder, f))); }
    public bool HasGame { get { return IsGame(Game); } }

    public bool IsTestedGame()
    {
        using (var sha = SHA256.Create()) using (var stream = File.OpenRead(Path.Combine(Game, "default.xex")))
            return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "").Equals(TestedGame, StringComparison.OrdinalIgnoreCase);
    }

    public void AddDisc(string image, Action<double> progress)
    {
        var partial = Game + ".partial";
        using (var disc = new Disc(image))
        {
            if (!GameFiles.All(disc.Contains)) throw new Exception("This disc isn't the Xbox 360 version of Sonic the Hedgehog (2006).");
            NeedSpace(disc.Size + (1L << 30));
            if (Directory.Exists(partial)) Directory.Delete(partial, true);
            disc.Extract(partial, progress);
        }
        Directory.Move(partial, Game);
    }

    // Uses a game folder where it is, such as the one of an existing Marathon Recompiled.
    public void AddFolder(string folder)
    {
        if (!IsGame(folder) && IsGame(Path.Combine(folder, "game"))) folder = Path.Combine(folder, "game");
        if (!IsGame(folder)) throw new Exception("That folder doesn't have the game in it. Choose the one with default.xex, xenon and win32.");
        Link(Game, folder);
        var extra = Path.Combine(Path.GetDirectoryName(folder.TrimEnd('\\')) ?? "", "dlc");
        if (Directory.Exists(extra) && !Directory.Exists(Dlc)) Link(Dlc, extra);
    }

    void Link(string link, string target) { Run("cmd.exe", "/c mklink /J \"" + link + "\" \"" + target.TrimEnd('\\') + "\"", null); }

    // ---- The mods

    public Dictionary<string, string> FindMods()
    {
        var found = new Dictionary<string, string>();
        if (!Directory.Exists(Mods)) return found;
        foreach (var file in Files(Mods, 4))
        {
            var name = Path.GetFileName(file); string title = null;
            if (name.Equals("mod.ini", StringComparison.OrdinalIgnoreCase)) title = Title(File.ReadAllText(file)); else if (name.Equals("Core.xex", StringComparison.OrdinalIgnoreCase)) title = "Core.xex";
            // Legacy of Solaris also exists without the physics mod.
            if (title != null) foreach (var mod in Needed) if (mod.Is(title) && (!found.ContainsKey(mod.Key) || title.EndsWith("Physics Compatible"))) found[mod.Key] = Path.GetDirectoryName(file);
        }
        return found;
    }

    static IEnumerable<string> Files(string folder, int depth)
    {
        foreach (var file in Directory.GetFiles(folder)) yield return file;
        if (depth > 0) foreach (var sub in Directory.GetDirectories(folder)) foreach (var file in Files(sub, depth - 1)) yield return file;
    }

    static string Title(string ini) { var match = Regex.Match(ini, "^Title=\"([^\"]*)\"", RegexOptions.Multiline); return match.Success ? match.Groups[1].Value : null; }

    // tar can't deal with every letter that a path can have. It runs in this folder and gets a simple name if needed.
    T Plain<T>(string archive, Func<string, T> use)
    {
        if (archive.All(c => c < 128)) return use(archive);
        const string name = "download.partial"; var copy = Path.Combine(Home, name); File.Copy(archive, copy, true);
        try { return use(name); } finally { File.Delete(copy); }
    }

    // Which mod is in an archive? Goes by what is inside, as the file names change.
    public Mod Identify(string archive) { return Plain(archive, IdentifyPlain); }
    Mod IdentifyPlain(string archive)
    {
        var names = Output(Tar, "-tf \"" + archive + "\"").Split('\n').Select(n => n.Trim()).ToArray(); string title = null;
        if (names.Any(n => n.EndsWith("Core.xex"))) title = "Core.xex";
        else { var ini = names.FirstOrDefault(n => Regex.IsMatch(n, "(^|/)mod\\.ini$")); if (ini != null) title = Title(Output(Tar, "-xOf \"" + archive + "\" \"" + ini + "\"")); }
        return title == null ? null : Needed.FirstOrDefault(m => m.Is(title));
    }

    public void AddMod(Mod mod, string archive)
    {
        var folder = Path.Combine(Mods, mod.Key); var partial = Path.Combine(Home, "mod.partial");
        if (Directory.Exists(partial)) Directory.Delete(partial, true);
        Directory.CreateDirectory(partial); Directory.CreateDirectory(Mods);
        Plain(archive, path => { Run(Tar, "-xf \"" + path + "\" -C mod.partial", null); return true; });
        if (Directory.Exists(folder)) Directory.Delete(folder, true);
        Directory.Move(partial, folder);
    }

    // Looks for the mods among the newest downloads.
    readonly HashSet<string> looked = new HashSet<string>();
    public int AddDownloads()
    {
        var folder = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "Downloads"); var added = 0;
        if (!Directory.Exists(folder)) return 0;
        var missing = FindMods();
        foreach (var file in new DirectoryInfo(folder).GetFiles().Where(f => Regex.IsMatch(f.Name, @"^(khronos|physics|los-mod|legacy).*\.(rar|zip|7z)$", RegexOptions.IgnoreCase)).OrderByDescending(f => f.LastWriteTime))
        {
            if (!looked.Add(file.FullName + file.Length)) continue;
            try { using (file.Open(FileMode.Open, FileAccess.Read, FileShare.Read)) { } } catch (IOException) { looked.Remove(file.FullName + file.Length); continue; } // Still being written
            try { var mod = Identify(file.FullName); if (mod != null && !missing.ContainsKey(mod.Key)) { AddMod(mod, file.FullName); missing[mod.Key] = file.FullName; added++; } } catch (Exception) { }
        }
        return added;
    }

    static string Tar { get { return Path.Combine(Environment.SystemDirectory, "tar.exe"); } }

    // Directory.Delete stops at read-only files.
    static void Remove(string folder)
    {
        if (!Directory.Exists(folder)) return;
        foreach (var file in Directory.GetFiles(folder, "*", SearchOption.AllDirectories)) File.SetAttributes(file, FileAttributes.Normal);
        Directory.Delete(folder, true);
    }

    void Note(string line) { lock (Log) File.AppendAllText(Log, line + "\r\n"); }

    // ---- Helpers

    void NeedSpace(long bytes)
    {
        var free = new DriveInfo(Path.GetPathRoot(Home)).AvailableFreeSpace;
        if (free < bytes) throw new Exception("There isn't enough space on drive " + Path.GetPathRoot(Home).TrimEnd('\\') + " It needs " + (bytes >> 30) + " GB free.");
    }

    string Output(string exe, string arguments) { var text = new StringBuilder(); Run(exe, arguments, l => { lock (text) text.Append(l).Append('\n'); }); return text.ToString(); }

    void Run(string exe, string arguments, Action<string> line, string folder = null, bool gentle = false)
    {
        var info = new ProcessStartInfo(exe, arguments) { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true, StandardOutputEncoding = Encoding.UTF8, WorkingDirectory = folder ?? Home };
       
        var last = "";
        using (var process = new Process { StartInfo = info })
        {
            DataReceivedEventHandler got = (s, e) => { if (e.Data == null) return; if (e.Data.Trim() != "") last = e.Data.Trim(); if (line != null) line(e.Data); };
            process.OutputDataReceived += got; process.ErrorDataReceived += got;
            process.Start(); lock (Running) Running.Add(process); if (gentle) try { process.PriorityClass = ProcessPriorityClass.BelowNormal; } catch (Exception) { } process.BeginOutputReadLine(); process.BeginErrorReadLine(); process.WaitForExit();
            lock (Running) Running.Remove(process);
            if (process.ExitCode != 0) throw new Exception(last == "" ? Path.GetFileName(exe) + " stopped (code " + process.ExitCode + ")." : last);
        }
    }

    // Stops what this launcher started, with everything below it.
    volatile bool stopped;
    public void Stop()
    {
        stopped = true;
        lock (Running) foreach (var process in Running) try { using (var kill = Process.Start(new ProcessStartInfo("taskkill.exe", "/T /F /PID " + process.Id) { UseShellExecute = false, CreateNoWindow = true })) kill.WaitForExit(5000); } catch (Exception) { }
    }
}
