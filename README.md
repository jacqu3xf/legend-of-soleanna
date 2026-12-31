# Legend of Soleanna Recompiled

![Sonic and Tails in Soleanna, running natively on PC](docs/images/soleanna.jpg)

> [!IMPORTANT]
> **Made with AI.** The code in this fork was written with an AI assistant (Claude) and is tested by playing the game. Expect rough edges, and check the code before relying on it.

Play **Sonic the Hedgehog (2006)** with the **Legacy of Solaris** mod as a native PC game, built on [Marathon Recompiled](https://github.com/sonicnext-dev/MarathonRecomp).

This isn't meant to outdo the people behind Marathon Recompiled or Legacy of Solaris. It's a starting point for anyone who wants to try the two together, and if the original creators find anything useful here, they're welcome to use it to make their own work better.

**No game or mod files are included.** You need your own legally acquired copy of the game, and the mods from their authors.

## Installation

Windows only for now. There is no ready-made download: a script builds the game on your PC from your own files.

**1. Install the tools**

- [Git](https://git-scm.com/)
- [Visual Studio 2022](https://visualstudio.microsoft.com/downloads/) with *Desktop development with C++*, *C++ Clang Compiler for Windows* and *C++ CMake tools for Windows*

**2. Get the game files**

Install your copy of the game with [Marathon Recompiled](https://github.com/sonicnext-dev/MarathonRecomp#how-to-install). You need the `game` folder it creates, with `default.xex`, `xenon` and `win32` in it.

**3. Download the mods**

Extract all of these into one folder, such as `D:\Sonic06\mods`:

| Mod | By |
| --- | --- |
| [Khronos](https://gamebanana.com/mods/616041) and its Khronos Resources download | GordinRamsay |
| [Complete Physics Overhaul](https://gamebanana.com/mods/616044) | GordinRamsay |
| [Physics Companion](https://gamebanana.com/mods/616042) | GordinRamsay |
| [Legacy of Solaris](https://github.com/lost-legacy-team/LoS-Mod_Files_X) (choose *Code*, then *Download ZIP*) | JotaroPowered and Lost Legacy Team |

**4. Build it**

> [!NOTE]
> The setup script is new and has only been tried on one PC so far. If it stops with an error, please [open an issue](https://github.com/jacqu3xf/legend-of-soleanna-recompiled/issues).

Open PowerShell and run these, with your own folders in the last line:

```powershell
git clone https://github.com/jacqu3xf/legend-of-soleanna-recompiled.git
cd legend-of-soleanna-recompiled
powershell -ExecutionPolicy Bypass -File .\setup.ps1 -Game "D:\Sonic06\game" -Mods "D:\Sonic06\mods"
```

The first build takes a while. When it's done, start `Play\Legend of Soleanna.exe`, the launcher. Keep your `game` folder where it is, because the finished game uses it.

## How it works

- **You bring the game.** You need a normal ISO of the Xbox 360 version, made from your own disc. There is no special ISO with Legacy of Solaris on it, and you don't need one.
- **The mods are added on your PC.** Setup takes the files from your game, adds Khronos, Complete Physics Overhaul, Physics Companion and Legacy of Solaris on top, and puts the result in a new folder. Your own files are only read.
- **The program is built on your PC.** Marathon Recompiled translates the game's Xbox 360 code into a Windows program. Some of these mods change that code, so the program has to be made again with the mods in it. That is why setup needs Microsoft's build tools and takes a while.
- **Nothing from SEGA or the mods is in this repository**, except for a few screenshots.

The launcher then starts either *Legend of Soleanna* (Sonic '06 with Legacy of Solaris) or *Marathon Recompiled* (Sonic '06 as it was released, always the newest official version). Each has its own saves and settings.

## Status

Early and unfinished. Sonic's story has been played up to Flame Core. An automatic test starts the missions and looks for crashes, but most of them haven't been played through yet. Multiplayer doesn't work, which is a known limit of the mods. High resolution textures are planned.

**Found a problem?** [Open an issue](https://github.com/jacqu3xf/legend-of-soleanna-recompiled/issues), say where you were and what happened, and attach the newest file from `Play\logs`. Please don't report problems with this fork to the Marathon Recompiled or mod teams, and don't attach game or mod files.

## Credits

- [Marathon Recompiled](https://github.com/sonicnext-dev/MarathonRecomp) and [its contributors](https://github.com/sonicnext-dev/MarathonRecomp#credits), who made the PC port this is built on
- JotaroPowered, Lost Legacy Team and [all contributors](https://github.com/lost-legacy-team/LoS-Mod_Files_X#contributors) for Legacy of Solaris
- GordinRamsay for Khronos, Complete Physics Overhaul and Physics Companion
- SEGA and Sonic Team for the original game

Not affiliated with or endorsed by any of them. If you made one of these mods and have a question or an objection, please open an issue.

The code in this repository is licensed under the [GPL-3.0](COPYING), like Marathon Recompiled. That doesn't cover the game or the mods.
