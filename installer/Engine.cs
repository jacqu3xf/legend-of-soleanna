// The part of the installer that works in the background. The installer screen (ui/installer_wizard.cpp) starts it and reads what it prints:
//   Setup.exe find <folder or file>...         mod <name> <path>, for every mod that was found
//   Setup.exe build <home> <name>=<path>...    step <text>, progress <0 to 1>, error <text>
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Text;

static class Engine
{
    static void Say(string kind, string text) { lock (typeof(Engine)) { Console.Out.Write(kind + "\t" + text.Replace("\r", "").Replace("\n", " ") + "\n"); Console.Out.Flush(); } }

    static int Main(string[] arguments)
    {
        Console.OutputEncoding = new UTF8Encoding(false);
        try
        {
            if (arguments.Length > 1 && arguments[0] == "find")
            {
                var setup = new Setup(System.IO.Path.GetTempPath());
                for (var i = 1; i < arguments.Length; i++) setup.Find(arguments[i], (mod, path) => Say("mod", mod.Key + "\t" + path));
                return 0;
            }
            if (arguments.Length > 1 && arguments[0] == "build")
            {
                var mods = new Dictionary<string, string>();
                for (var i = 2; i < arguments.Length; i++) { var at = arguments[i].IndexOf('='); mods[arguments[i].Substring(0, at)] = arguments[i].Substring(at + 1); }
                new Setup(arguments[1]).Build(mods, text => Say("step", text), value => Say("progress", value.ToString("0.0000", CultureInfo.InvariantCulture)));
                return 0;
            }
            Say("error", "Unknown command."); return 2;
        }
        catch (Exception error) { Say("error", error.Message); return 1; }
    }
}
