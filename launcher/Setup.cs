// Everything that is needed to get from a disc image and the mod downloads to a finished game.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

class Mod
{
    public string Key, Name, Author, Link;
    public Func<string, bool> Is; // Decides by the title in mod.ini, or "Core.xex"
}

class Setup
{
    public const string Exe = "MarathonRecomp.exe", Source = "https://github.com/jacqu3xf/legend-of-soleanna-recompiled.git", Branch = "legacy-of-solaris";
    const string TestedGame = "373689b7c8bc839fbc00f55f756da7a1ff55d786d043423606db8bf7f3905c94";

    public readonly string Home, Game, Dlc, Mods, SourceFolder, Soleanna, Marathon, Tools, Log;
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
        Home = home; Game = Path.Combine(home, "game"); Dlc = Path.Combine(home, "dlc"); Mods = Path.Combine(home, "mods"); SourceFolder = Path.Combine(home, "source");
        Soleanna = Path.Combine(home, "Soleanna"); Marathon = Path.Combine(home, "Marathon"); Tools = Path.Combine(home, "tools"); Log = Path.Combine(home, "setup.log");
        ServicePointManager.SecurityProtocol |= SecurityProtocolType.Tls12;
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
            if (title != null) foreach (var mod in Needed) if (mod.Is(title)) found[mod.Key] = Path.GetDirectoryName(file);
        }
        return found;
    }

    static IEnumerable<string> Files(string folder, int depth)
    {
        foreach (var file in Directory.GetFiles(folder)) yield return file;
        if (depth > 0) foreach (var sub in Directory.GetDirectories(folder)) foreach (var file in Files(sub, depth - 1)) yield return file;
    }

    static string Title(string ini) { var match = Regex.Match(ini, "^Title=\"([^\"]*)\"", RegexOptions.Multiline); return match.Success ? match.Groups[1].Value : null; }

    // Which mod is in an archive? Goes by what is inside, as the file names change.
    public Mod Identify(string archive)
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
        Run(Tar, "-xf \"" + archive + "\" -C \"" + partial + "\"", null);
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

    // ---- The build tools

    static readonly string[] Components = { "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "Microsoft.VisualStudio.Component.VC.Llvm.Clang", "Microsoft.VisualStudio.Component.VC.CMake.Project" };

    public bool HasCompiler
    {
        get
        {
            var vswhere = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86), @"Microsoft Visual Studio\Installer\vswhere.exe");
            return File.Exists(vswhere) && Output(vswhere, "-latest -products * -requires " + string.Join(" ", Components) + " -property installationPath").Trim() != "";
        }
    }

    public string Git
    {
        get
        {
            var own = Path.Combine(Tools, @"git\cmd\git.exe");
            if (File.Exists(own)) return own;
            return (Environment.GetEnvironmentVariable("PATH") ?? "").Split(';').Where(p => p.Trim() != "" && p.IndexOfAny(Path.GetInvalidPathChars()) < 0).Select(p => Path.Combine(p.Trim(), "git.exe")).FirstOrDefault(File.Exists);
        }
    }

    public bool HasTools { get { return HasCompiler && Git != null; } }

    public void InstallTools(Action<string> step, Action<double> progress)
    {
        Directory.CreateDirectory(Tools);
        if (Git == null)
        {
            step("Downloading Git");
            var archive = Path.Combine(Tools, "git.zip"); Release("git-for-windows/git", @"MinGit-[\d.]+-64-bit\.zip", archive, progress);
            var partial = Path.Combine(Tools, "git.partial"); Remove(partial); ZipFile.ExtractToDirectory(archive, partial); Directory.Move(partial, Path.Combine(Tools, "git")); File.Delete(archive);
        }
        if (!HasCompiler)
        {
            step("Downloading Microsoft's installer");
            var installer = Path.Combine(Tools, "vs_buildtools.exe"); Download("https://aka.ms/vs/17/release/vs_buildtools.exe", installer, progress);
            step("Installing Microsoft's build tools. Their own window shows the progress."); progress(-1);
            var info = new ProcessStartInfo(installer, "--passive --wait --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended " + string.Join(" ", Components.Select(c => "--add " + c))) { UseShellExecute = true, Verb = "runas" };
            using (var process = Process.Start(info)) { process.WaitForExit(); if (process.ExitCode != 0 && process.ExitCode != 3010) throw new Exception("Microsoft's installer stopped (code " + process.ExitCode + ")."); }
            if (!HasCompiler) throw new Exception("The build tools are still not found. Restart the PC and try again.");
        }
    }

    // ---- Building Legend of Soleanna

    public void Build(Action<string> step, Action<double> progress)
    {
        NeedSpace(15L << 30); progress(-1); File.WriteAllText(Log, "");
        step("Downloading the source code");
        if (Directory.Exists(Path.Combine(SourceFolder, ".git")))
        {
            // Locks that stayed behind when setup was stopped would block Git.
            foreach (var stale in Directory.GetFiles(Path.Combine(SourceFolder, ".git"), "*.lock", SearchOption.AllDirectories)) File.Delete(stale);
            Run(Git, "-C \"" + SourceFolder + "\" pull --ff-only", Note);
        }
        else
        {
            // Only a complete download gets the final name.
            var partial = SourceFolder + ".partial"; Remove(partial);
            Run(Git, "clone --branch " + Branch + " " + Source + " \"" + partial + "\"", Note);
            Directory.Move(partial, SourceFolder);
        }

        Run("powershell.exe", "-NoProfile -ExecutionPolicy Bypass -File \"" + Path.Combine(SourceFolder, "setup.ps1") + "\" -Game \"" + Game + "\" -Mods \"" + Mods + "\" -Out \"" + Soleanna + "\"", line =>
        {
            Note(line);
            if (line.StartsWith("== ")) { step(line.Substring(3)); progress(-1); }
            var count = Regex.Match(line, @"^\[(\d+)/(\d+)\]"); if (count.Success) progress(double.Parse(count.Groups[1].Value) / double.Parse(count.Groups[2].Value));
        });
        if (!File.Exists(Path.Combine(Soleanna, Exe))) throw new Exception("The game wasn't built. See setup.log.");
    }

    // Git marks its files read-only, which Directory.Delete stops at.
    static void Remove(string folder)
    {
        if (!Directory.Exists(folder)) return;
        foreach (var file in Directory.GetFiles(folder, "*", SearchOption.AllDirectories)) File.SetAttributes(file, FileAttributes.Normal);
        Directory.Delete(folder, true);
    }

    void Note(string line) { lock (Log) File.AppendAllText(Log, line + "\r\n"); }

    // ---- Marathon Recompiled: the official release, kept up to date

    const string MarathonProject = "sonicnext-dev/MarathonRecomp", MarathonFile = @"MarathonRecomp-Windows-x64\.zip";
    string VersionFile { get { return Path.Combine(Marathon, "launcher_version.txt"); } }
    public string MarathonVersion { get { return File.Exists(VersionFile) && File.Exists(Path.Combine(Marathon, Exe)) ? File.ReadAllText(VersionFile).Trim() : null; } }
    public string NewestMarathon() { return Regex.Match(Text("https://api.github.com/repos/" + MarathonProject + "/releases/latest"), "\"tag_name\"\\s*:\\s*\"([^\"]+)\"").Groups[1].Value; }

    public void InstallMarathon(Action<double> progress)
    {
        var archive = Path.Combine(Home, "marathon.zip"); var partial = Path.Combine(Home, "marathon.partial");
        try
        {
            var version = Release(MarathonProject, MarathonFile, archive, progress);
            if (Directory.Exists(partial)) Directory.Delete(partial, true);
            ZipFile.ExtractToDirectory(archive, partial);
            var root = Path.GetDirectoryName(Files(partial, 3).First(f => Path.GetFileName(f) == Exe));
            Directory.CreateDirectory(Marathon);
            // Only replaces the program's own files, so saves and settings stay.
            foreach (var file in Files(root, 8).ToArray()) { var target = Path.Combine(Marathon, file.Substring(root.Length + 1)); Directory.CreateDirectory(Path.GetDirectoryName(target)); File.Copy(file, target, true); }
            if (!File.Exists(Path.Combine(Marathon, "portable.txt"))) File.WriteAllText(Path.Combine(Marathon, "portable.txt"), "");
            if (!Directory.Exists(Path.Combine(Marathon, "game"))) Link(Path.Combine(Marathon, "game"), Game);
            if (!Directory.Exists(Path.Combine(Marathon, "dlc")) && Directory.Exists(Dlc)) Link(Path.Combine(Marathon, "dlc"), Dlc);
            File.WriteAllText(VersionFile, version);
        }
        finally { if (File.Exists(archive)) File.Delete(archive); if (Directory.Exists(partial)) Directory.Delete(partial, true); }
    }

    // ---- Helpers

    static WebClient Client() { var client = new WebClient { Encoding = Encoding.UTF8 }; client.Headers.Add("User-Agent", "SoleannaLauncher"); return client; }
    static string Text(string address) { using (var client = Client()) return client.DownloadString(address); }

    // Gets a file of a project's newest release and compares it with the checksum that GitHub gives.
    static string Release(string project, string file, string target, Action<double> progress)
    {
        var info = Text("https://api.github.com/repos/" + project + "/releases/latest");
        var link = Regex.Match(info, "\"browser_download_url\"\\s*:\\s*\"([^\"]+/" + file + ")\"").Groups[1].Value; if (link == "") throw new Exception("The download wasn't found at " + project + ".");
        var name = link.Substring(link.LastIndexOf('/') + 1); var at = info.IndexOf("\"name\":\"" + name + "\"");
        Download(link, target, progress);
        var sum = at < 0 ? Match.Empty : Regex.Match(info.Substring(at, info.IndexOf("browser_download_url", at) - at), "\"digest\"\\s*:\\s*\"sha256:([0-9a-f]{64})\"");
        if (sum.Success) using (var sha = SHA256.Create()) using (var stream = File.OpenRead(target))
            if (!BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "").Equals(sum.Groups[1].Value, StringComparison.OrdinalIgnoreCase)) throw new Exception("The download was damaged. Try again.");
        return Regex.Match(info, "\"tag_name\"\\s*:\\s*\"([^\"]+)\"").Groups[1].Value;
    }

    static void Download(string address, string target, Action<double> progress)
    {
        using (var client = Client()) using (var input = client.OpenRead(address)) using (var output = File.Create(target))
        {
            long total, done = 0; long.TryParse(client.ResponseHeaders["Content-Length"], out total); var buffer = new byte[1 << 17]; int count;
            while ((count = input.Read(buffer, 0, buffer.Length)) > 0) { output.Write(buffer, 0, count); done += count; progress(total > 0 ? (double)done / total : -1); }
            if (total > 0 && done != total) throw new Exception("The download stopped too early. Try again.");
        }
    }

    void NeedSpace(long bytes)
    {
        var free = new DriveInfo(Path.GetPathRoot(Home)).AvailableFreeSpace;
        if (free < bytes) throw new Exception("There isn't enough space on drive " + Path.GetPathRoot(Home).TrimEnd('\\') + " It needs " + (bytes >> 30) + " GB free.");
    }

    string Output(string exe, string arguments) { var text = new StringBuilder(); Run(exe, arguments, l => { lock (text) text.Append(l).Append('\n'); }); return text.ToString(); }

    void Run(string exe, string arguments, Action<string> line)
    {
        var info = new ProcessStartInfo(exe, arguments) { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true, StandardOutputEncoding = Encoding.UTF8, WorkingDirectory = Home };
        info.EnvironmentVariables["SOLEANNA_LAUNCHER"] = "1"; info.EnvironmentVariables["GIT_TERMINAL_PROMPT"] = "0";
        if (Directory.Exists(Path.Combine(Tools, @"git\cmd"))) info.EnvironmentVariables["PATH"] = Path.Combine(Tools, @"git\cmd") + ";" + info.EnvironmentVariables["PATH"];
        var last = "";
        using (var process = new Process { StartInfo = info })
        {
            DataReceivedEventHandler got = (s, e) => { if (e.Data == null) return; if (e.Data.Trim() != "") last = e.Data.Trim(); if (line != null) line(e.Data); };
            process.OutputDataReceived += got; process.ErrorDataReceived += got;
            process.Start(); lock (Running) Running.Add(process); process.BeginOutputReadLine(); process.BeginErrorReadLine(); process.WaitForExit();
            lock (Running) Running.Remove(process);
            if (process.ExitCode != 0) throw new Exception(last == "" ? Path.GetFileName(exe) + " stopped (code " + process.ExitCode + ")." : last);
        }
    }

    // Stops what this launcher started, with everything below it.
    public void Stop()
    {
        lock (Running) foreach (var process in Running) try { using (var kill = Process.Start(new ProcessStartInfo("taskkill.exe", "/T /F /PID " + process.Id) { UseShellExecute = false, CreateNoWindow = true })) kill.WaitForExit(5000); } catch (Exception) { }
    }
}
