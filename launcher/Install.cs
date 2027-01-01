// Makes the finished game: mixes the mods into the game's files, converts its code and compiles that.
// Everything this needs is in the "data" folder next to the launcher, see package.ps1.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading;
using System.Threading.Tasks;

partial class Setup
{
    // Paths are relative to the work folder, because the tools can't deal with every letter that a Windows user name can have.
    const string D = @"..\data\", Clang = D + @"compiler\bin\clang.exe";
    const string Flags = "--target=x86_64-pc-windows-msvc -std=c++20 -O2 -DNDEBUG -march=sandybridge -fno-strict-aliasing -ffp-model=strict -fno-exceptions -fasynchronous-unwind-tables "
        + "-ffreestanding -fbuiltin -nostdlibinc -fno-stack-protector -w -isystem ../data/code/include -isystem ../data/code/simde -I ../data/code -I game ";

    public bool Complete { get { return File.Exists(Path.Combine(Data, @"compiler\bin\clang.exe")) && File.Exists(Path.Combine(Data, @"program\SoleannaPlay.exe")); } }

    string At(string path) { return Path.GetFullPath(Path.Combine(Work, path)); }
    static string Quote(string path) { return "\"" + path.TrimEnd('\\') + "\""; }
    string Near(string folder) { return folder.StartsWith(Home, StringComparison.OrdinalIgnoreCase) ? ".." + folder.Substring(Home.Length) : folder; }

    void Tool(string exe, string arguments)
    {
        Note("> " + exe + " " + arguments);
        // Only the last lines matter when something goes wrong. The tools print one for every function.
        var lines = new Queue<string>(); Action<string> keep = line => { lock (lines) { lines.Enqueue(line); if (lines.Count > 30) lines.Dequeue(); } };
        try { Run(At(exe), arguments, keep, Work, true); }
        catch (Exception error) { lock (lines) Note(string.Join("\r\n", lines)); throw new Exception(Path.GetFileNameWithoutExtension(exe) + ": " + error.Message); }
    }

    string Template(string name) { return File.ReadAllText(Path.Combine(Data, @"config\" + name)).Replace("\r\n", "\n"); }
    void Write(string path, string text) { path = At(path); Directory.CreateDirectory(Path.GetDirectoryName(path)); File.WriteAllText(path, text, new UTF8Encoding(false)); }

    public void Build(Action<string> step, Action<double> progress)
    {
        if (!Complete) throw new Exception("Files of the launcher are missing. Extract the whole zip again, with the data folder.");
        File.WriteAllText(Log, ""); NeedSpace(8L << 30); progress(0); Remove(Work); Directory.CreateDirectory(Work); stopped = false;
        var clock = System.Diagnostics.Stopwatch.StartNew(); Action<string> note = text => Note("== " + clock.Elapsed.ToString(@"mm\:ss") + "  " + text);
        try
        {
            step("Mixing in the mods"); note("mods");
            var found = FindMods(); foreach (var mod in Needed) if (!found.ContainsKey(mod.Key)) throw new Exception("This mod is missing: " + mod.Name);
            var game = Task.Run(() => { ConvertGame(found); note("game code"); }); var core = Task.Run(() => { ConvertCore(found["resources"]); note("Khronos code"); });
            try { MixFiles(found); note("files"); progress(0.10); ConvertShaders(game); note("shaders"); }
            finally { try { Task.WaitAll(game, core); } catch (AggregateException error) { throw error.InnerException; } }

            step("Building the game"); progress(0.15); Compile(value => progress(0.15 + 0.82 * value)); note("compiled");
            step("Finishing"); PutTogether(); note("done"); progress(1);
        }
        finally { try { Remove(Work); } catch (Exception) { } }
    }

    // The mods in the order in which they build on each other.
    static readonly string[] Order = { "khronos", "physics", "companion", "solaris" };

    void MixFiles(Dictionary<string, string> found)
    {
        const string merge = D + @"tools\modmerge.exe";
        Tool(merge, @"..\game files " + string.Join(" ", Order.Select(key => Quote(Near(found[key])))));
        // Legacy of Solaris made Silver ignore a player who stands still. Use his original behaviour.
        Directory.CreateDirectory(At("silver")); Tool(D + @"tools\u8extract.exe", @"..\game\xenon\archives\player.arc silver");
        var silver = Directory.GetFiles(At("silver"), "boss_silver.lub", SearchOption.AllDirectories).First();
        Tool(merge, @"--add-file files\xenon\archives\player.arc xenon/player/boss_silver.lub " + Quote(silver.Substring(Work.Length + 1)));
        foreach (var folder in new[] { "common", "media" }) { var from = Path.Combine(found["resources"], folder); if (Directory.Exists(from)) Copy(from, At(@"files\" + folder)); }

        // The game can't decode the format of the mod's title movie. Without the converter, such as on Windows N, the game's own one plays.
        const string movie = @"xenon\sound\title_loop_GBn.wmv"; var source = Path.Combine(found["solaris"], movie); if (!File.Exists(source)) return;
        Directory.CreateDirectory(Path.GetDirectoryName(At(@"files\" + movie)));
        try { Run("powershell.exe", "-NoProfile -ExecutionPolicy Bypass -File " + Quote(Path.Combine(Data, @"tools\convert_movie.ps1")) + " -In " + Quote(source) + " -Out " + Quote(At(@"files\" + movie)), Note, Work); }
        catch (Exception error) { if (stopped) throw; Note("The title movie wasn't converted: " + error.Message); File.Delete(At(@"files\" + movie)); }
    }

    void ConvertGame(Dictionary<string, string> found)
    {
        Directory.CreateDirectory(At("patched")); Directory.CreateDirectory(At(@"game\ppc"));
        var scripts = new[] { Near(found["khronos"]) + @"\patch.mlua", D + @"config\core_static.mlua", Near(found["companion"]) + @"\patch.mlua", Near(found["solaris"]) + @"\Patch.mlua" };
        Tool(D + @"tools\xexpatch.exe", @"..\game\default.xex patched\default.xex " + string.Join(" ", scripts.Select(Quote)));
        // Patched code needs extra function boundaries and jump tables.
        Write("switch_table.toml", Template("switch_table.toml") + Template("los_switch_table.toml"));
        Write("game.toml", Template("Marathon.toml.in").Replace("\nfunctions = [\n", "\nfunctions = [\n" + Template("los_functions.toml"))
            .Replace("@XENON_RECOMP_IN_XEX_REL@", "patched/default.xex").Replace("@XENON_RECOMP_OUT_DIR_REL@", "game/ppc").Replace("@XENON_RECOMP_IN_SWITCH_TABLE_REL@", "switch_table.toml"));
        Tool(D + @"tools\XenonRecomp.exe", @"game.toml " + D + @"code\ppc_context.h");
    }

    void ConvertCore(string resources)
    {
        Directory.CreateDirectory(At("patched")); Directory.CreateDirectory(At("core"));
        Tool(D + @"tools\xexpatch.exe", Quote(Near(resources) + @"\Core.xex") + @" patched\Core.xex");
        Write("core_switch_table.toml", Template("core_switch_table.toml"));
        Write("core.toml", Template("Core.toml.in").Replace("@CORE_IN_XEX_REL@", "patched/Core.xex").Replace("@CORE_OUT_DIR_REL@", "core").Replace("@CORE_IN_SWITCH_TABLE_REL@", "core_switch_table.toml"));
        Tool(D + @"tools\XenonRecomp.exe", @"core.toml " + D + @"code\ppc_context.h");

        // core_names.h renames the helpers that Core.xex shares with the game, but macros don't reach the names inside alias("...").
        foreach (var file in Directory.GetFiles(At("core"), "ppc_recomp.*.cpp"))
        {
            var text = File.ReadAllText(file); var renamed = text;
            foreach (var name in new[] { "_xstart", "__save", "__rest" }) renamed = renamed.Replace("alias(\"__imp__" + name, "alias(\"core__imp__" + name);
            if (renamed != text) File.WriteAllText(file, renamed, new UTF8Encoding(false));
        }
    }

    void ConvertShaders(Task game)
    {
        Directory.CreateDirectory(At("shaders")); Directory.CreateDirectory(At(@"game\shader"));
        Tool(D + @"tools\u8extract.exe", @"files\xenon\archives\shader.arc shaders"); Tool(D + @"tools\u8extract.exe", @"..\game\xenon\archives\shader_lt.arc shaders");
        try { game.Wait(); } catch (AggregateException error) { throw error.InnerException; }
        Tool(D + @"tools\xexshaderextract.exe", @"patched\default.xex shaders\xex");
        File.Copy(Path.Combine(Data, @"code\shader_cache.h"), At(@"game\shader\shader_cache.h"), true);
        Tool(D + @"tools\XenosRecomp.exe", @"shaders game\shader\shader_cache.cpp " + D + @"code\shader_common.h");
    }

    void Compile(Action<double> progress)
    {
        Directory.CreateDirectory(At("out"));
        Write("core_all.h", "#define SOLEANNA_CORE\n#define SOLEANNA_GAME_PPC_CONFIG \"ppc/ppc_config.h\"\n#include \"core_names.h\"\n#include \"core/ppc_recomp_shared.h\"\n");
        Parallel.Invoke(() => Tool(Clang, Flags + "-x c++-header game/ppc/ppc_recomp_shared.h -o game.pch"), () => Tool(Clang, Flags + "-x c++-header core_all.h -o core.pch"));

        var jobs = new List<KeyValuePair<long, string>>(); Action<string, string> add = (file, arguments) => jobs.Add(new KeyValuePair<long, string>(new FileInfo(At(file)).Length, arguments + "-c " + file + " -o out/" + jobs.Count + ".obj"));
        foreach (var file in Directory.GetFiles(At(@"game\ppc"), "*.cpp")) add("game/ppc/" + Path.GetFileName(file), "-include-pch game.pch ");
        foreach (var file in Directory.GetFiles(At("core"), "*.cpp")) add("core/" + Path.GetFileName(file), "-include-pch core.pch ");
        add("game/shader/shader_cache.cpp", "-include crt.h ");
        add("../data/code/game_side.cpp", "-DSOLEANNA_BRIDGE_VERSION=" + File.ReadAllText(Path.Combine(Data, @"code\bridge_version.txt")).Trim() + "ull "); add("../data/code/game_bridge.cpp", "");

        // The biggest ones first, so that no processor is left with a long one at the end.
        double total = jobs.Sum(job => (double)job.Key), done = 0; var queue = new Queue<KeyValuePair<long, string>>(jobs.OrderByDescending(job => job.Key)); Exception problem = null;
        var workers = Enumerable.Range(0, Workers()).Select(i => new Thread(() =>
        {
            while (true)
            {
                KeyValuePair<long, string> job;
                lock (queue) { if (queue.Count == 0 || problem != null || stopped) return; job = queue.Dequeue(); }
                try { Tool(Clang, Flags + job.Value); } catch (Exception error) { lock (queue) if (problem == null) problem = error; return; }
                lock (queue) { done += job.Key; progress(done / total); }
            }
        })).ToArray();
        foreach (var worker in workers) worker.Start(); foreach (var worker in workers) worker.Join();
        if (stopped) throw new Exception("Setup was stopped."); if (problem != null) throw problem;

        Write("link.txt", string.Join("\n", Enumerable.Range(0, jobs.Count).Select(i => "out/" + i + ".obj")));
        Tool(D + @"compiler\bin\lld-link.exe", "/nologo /dll /noentry /nodefaultlib /machine:x64 /opt:ref /out:SonicGame.dll @link.txt");
    }

    // One less than the processor has, and only as many as there is memory for.
    static int Workers()
    {
        var memory = new MemoryStatus { Length = 64 }; var free = GlobalMemoryStatusEx(memory) ? (long)(memory.FreeMemory >> 20) : 4096;
        return (int)Math.Max(1, Math.Min(Environment.ProcessorCount - 1, free / 700));
    }

    [System.Runtime.InteropServices.StructLayout(System.Runtime.InteropServices.LayoutKind.Sequential)]
    class MemoryStatus { public uint Length, Load; public ulong Memory, FreeMemory, Page, FreePage, Virtual, FreeVirtual, Extended; }
    [System.Runtime.InteropServices.DllImport("kernel32.dll")] static extern bool GlobalMemoryStatusEx([System.Runtime.InteropServices.In, System.Runtime.InteropServices.Out] MemoryStatus status);

    // Only now the game that was there before gets replaced. Saves and settings stay.
    void PutTogether()
    {
        Directory.CreateDirectory(Path.Combine(Soleanna, "patched")); var program = Path.Combine(Data, "program");
        foreach (var file in new[] { "default.xex", "Core.xex" }) File.Copy(At(@"patched\" + file), Path.Combine(Soleanna, @"patched\" + file), true);
        var files = Path.Combine(Soleanna, @"patched\files"); Remove(files); Directory.Move(At("files"), files);
        Copy(program, Soleanna); File.Copy(At("SonicGame.dll"), Path.Combine(Soleanna, "SonicGame.dll"), true);
        File.Copy(Path.Combine(program, "SoleannaPlay.exe"), Path.Combine(Soleanna, Exe), true); File.Delete(Path.Combine(Soleanna, "SoleannaPlay.exe"));
        if (!File.Exists(Path.Combine(Soleanna, "portable.txt"))) File.WriteAllText(Path.Combine(Soleanna, "portable.txt"), "");
        Connect();
    }

    // The finished game uses the game files from where they are. These connections break when the folder is moved, so check them before playing.
    public void Connect()
    {
        foreach (var pair in new[] { new[] { Path.Combine(Soleanna, "game"), Game }, new[] { Path.Combine(Soleanna, "dlc"), Dlc } })
        {
            if (!Directory.Exists(pair[1])) continue;
            var there = new DirectoryInfo(pair[0]);
            if ((int)there.Attributes != -1)
            {
                if ((there.Attributes & FileAttributes.ReparsePoint) == 0) continue; // A real folder
                try { if (there.GetFileSystemInfos().Length > 0) continue; } catch (IOException) { }
                Directory.Delete(pair[0]); // Only the connection, not what it leads to
            }
            Link(pair[0], pair[1]);
        }
    }

    static void Copy(string from, string to)
    {
        Directory.CreateDirectory(to);
        foreach (var file in Directory.GetFiles(from)) File.Copy(file, Path.Combine(to, Path.GetFileName(file)), true);
        foreach (var folder in Directory.GetDirectories(from)) Copy(folder, Path.Combine(to, Path.GetFileName(folder)));
    }

    // ---- Extra episodes (DLC)

    static readonly string[] Episodes = { "Additional Episode - Sonic Boss Attack", "Additional Episode - Shadow Boss Attack", "Additional Episode - Silver Boss Attack", "Additional Episode - Team Attack Amigo",
        "Additional Mission Pack - Sonic Very Hard", "Additional Mission Pack - Shadow Very Hard", "Additional Mission Pack - Silver Very Hard" };
    public int EpisodeCount { get { return Episodes.Count(name => File.Exists(Path.Combine(Dlc, name, "download.arc"))); } }
    public int EpisodesInAll { get { return Episodes.Length; } }

    // Takes a folder of downloads from the console, or the finished "dlc" folder of a Marathon Recompiled.
    public void AddEpisodes(string folder)
    {
        if (Episodes.Any(name => File.Exists(Path.Combine(folder, "dlc", name, "download.arc")))) folder = Path.Combine(folder, "dlc");
        var ready = Episodes.Where(name => File.Exists(Path.Combine(folder, name, "download.arc"))).ToArray(); var before = EpisodeCount;
        if (ready.Length > 0) foreach (var name in ready) Copy(Path.Combine(folder, name), Path.Combine(Dlc, name));
        else Run(Path.Combine(Data, @"program\SoleannaPlay.exe"), "--add-dlc " + Quote(folder) + " " + Quote(Home), null);
        if (EpisodeCount == 0 || (EpisodeCount == before && ready.Length == 0 && before < Episodes.Length)) throw new Exception("No episodes of Sonic the Hedgehog (2006) were found in that folder.");
        if (Directory.Exists(Soleanna)) Connect();
    }
}
