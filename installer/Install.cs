// Makes the finished game: mixes the mods into the game's files, converts its code and compiles that.
// Everything this needs is in the "data" folder next to the program, see package.ps1.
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

    public bool Complete { get { return File.Exists(Path.Combine(Data, @"compiler\bin\clang.exe")); } }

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

    public void Build(Dictionary<string, string> sources, Action<string> step, Action<double> progress)
    {
        if (!Complete) throw new Exception("Files of the installer are missing. Extract the whole zip again, with the data folder.");
        File.WriteAllText(Log, ""); NeedSpace(8L << 30); progress(0); Remove(Work); Directory.CreateDirectory(Work); stopped = false;
        var clock = System.Diagnostics.Stopwatch.StartNew(); Action<string> note = text => Note("== " + clock.Elapsed.ToString(@"mm\:ss") + "  " + text);
        try
        {
            step("mods"); foreach (var mod in Needed) if (sources.ContainsKey(mod.Key)) AddMod(mod, sources[mod.Key]);
            progress(0.03); note("mods"); var found = FindMods(); foreach (var mod in Needed) if (!found.ContainsKey(mod.Key)) throw new Exception("This mod is missing: " + mod.Name);
            var game = Task.Run(() => { ConvertGame(found); note("game code"); }); var core = Task.Run(() => { ConvertCore(found["resources"]); note("Khronos code"); });
            try { MixFiles(found); note("files"); progress(0.12); ConvertShaders(game); note("shaders"); }
            finally { try { Task.WaitAll(game, core); } catch (AggregateException error) { throw error.InnerException; } }

            step("code"); progress(0.17); Compile(value => progress(0.17 + 0.80 * value)); note("compiled");
            step("finish"); PutTogether(); note("done"); progress(1);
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
        Directory.CreateDirectory(Path.Combine(Home, "patched"));
        foreach (var file in new[] { "default.xex", "Core.xex" }) File.Copy(At(@"patched\" + file), Path.Combine(Home, @"patched\" + file), true);
        var files = Path.Combine(Home, @"patched\files"); Remove(files); Directory.Move(At("files"), files);
        File.Copy(At("SonicGame.dll"), Path.Combine(Home, "SonicGame.dll"), true); // The last one: it tells that the game is installed
    }

    static void Copy(string from, string to)
    {
        Directory.CreateDirectory(to);
        foreach (var file in Directory.GetFiles(from)) File.Copy(file, Path.Combine(to, Path.GetFileName(file)), true);
        foreach (var folder in Directory.GetDirectories(from)) Copy(folder, Path.Combine(to, Path.GetFileName(folder)));
    }
}
