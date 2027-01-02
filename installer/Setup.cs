// Finds the mods and unpacks them. Install.cs makes the game from them.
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
    public readonly string Home, Mods, Data, Work, Log;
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
        Home = home.TrimEnd('\\'); home = Home; Data = Path.Combine(home, "data"); Mods = Path.Combine(Data, "mods");
        Work = Path.Combine(home, "build"); Log = Path.Combine(home, "install.log");
    }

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
        string[] files, folders; try { files = Directory.GetFiles(folder); folders = Directory.GetDirectories(folder); } catch (Exception) { yield break; } // Not ours to look at
        foreach (var file in files) yield return file;
        if (depth > 0) foreach (var sub in folders) foreach (var file in Files(sub, depth - 1)) yield return file;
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

    // The source is a download, or a folder where somebody unpacked it.
    void AddMod(Mod mod, string source)
    {
        var folder = Path.Combine(Mods, mod.Key); var partial = Path.Combine(Home, "mod.partial");
        if (Path.GetFullPath(source).StartsWith(folder, StringComparison.OrdinalIgnoreCase)) return; // Still there from the last time
        Remove(partial); Directory.CreateDirectory(partial); Directory.CreateDirectory(Mods);
        if (Directory.Exists(source)) Copy(source, partial); else Plain(source, path => { Run(Tar, "-xf \"" + path + "\" -C mod.partial", null); return true; });
        Remove(folder); Directory.Move(partial, folder);
    }

    // Looks through a folder, or at one file. Of two downloads of the same mod, the newer one counts.
    public void Find(string place, Action<Mod, string> found)
    {
        var archives = new List<string>();
        if (File.Exists(place)) archives.Add(place);
        else foreach (var file in Files(place, 3))
        {
            var name = Path.GetFileName(file); string title = null;
            if (Regex.IsMatch(name, @"\.(rar|zip|7z)$", RegexOptions.IgnoreCase)) archives.Add(file);
            else if (name.Equals("mod.ini", StringComparison.OrdinalIgnoreCase)) title = Title(File.ReadAllText(file)); else if (name.Equals("Core.xex", StringComparison.OrdinalIgnoreCase)) title = "Core.xex";
            if (title != null) foreach (var mod in Needed) if (mod.Is(title)) found(mod, Path.GetDirectoryName(file));
        }
        foreach (var file in archives.OrderBy(File.GetLastWriteTimeUtc))
            try { var mod = Identify(file); if (mod != null) found(mod, file); } catch (Exception) { } // Not an archive that Windows can read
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

    volatile bool stopped;

}
