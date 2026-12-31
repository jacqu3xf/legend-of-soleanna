<h1 align="center"><img src="docs/images/logo.png" alt="Legend of Soleanna Recompiled" width="720"></h1>

![Sonic and Tails in Soleanna, running natively on PC](docs/images/soleanna.jpg)

> [!IMPORTANT]
> **Made with AI.** The code in this fork was written with an AI assistant (Claude) and is tested by playing the game. Expect rough edges, and check the code before relying on it.

Play **Sonic the Hedgehog (2006)** with the **Legacy of Solaris** mod as a native PC game, built on [Marathon Recompiled](https://github.com/sonicnext-dev/MarathonRecomp).

This isn't meant to outdo the people behind Marathon Recompiled or Legacy of Solaris. It's a starting point for anyone who wants to try the two together, and if the original creators find anything useful here, they're welcome to use it to make their own work better.

**No game or mod files are included.** You need your own legally acquired copy of the game, and the mods from their authors.

## Installation

Windows 10 or 11 only for now.

1. Download **Legend.of.Soleanna.zip** from the [newest release](https://github.com/jacqu3xf/legend-of-soleanna-recompiled/releases/latest) and extract it into a new folder on a drive with at least 20 GB free.
2. Start **Legend of Soleanna.exe**. Windows may warn you because the program is new and not signed. In that case choose *More info*, then *Run anyway*.
3. The launcher walks you through the rest:

![The launcher](docs/images/launcher.png)

| Step | What you do | What the launcher does |
| --- | --- | --- |
| **1. Your game** | Choose your ISO of the Xbox 360 version, or the `game` folder of an existing Marathon Recompiled | Reads the files from it |
| **2. The mods** | Download them from their authors' pages | Finds them in your Downloads folder and unpacks them |
| **3. Build tools** | Allow the installation of Microsoft's free C++ build tools (several GB) | Installs them, and Git if it's missing |
| **4. Build** | Take a break | Puts everything together and builds the game |

These are the mods:

| Mod | By |
| --- | --- |
| [Khronos](https://gamebanana.com/mods/616041) and its Khronos Resources download | GordinRamsay |
| [Complete Physics Overhaul](https://gamebanana.com/mods/616044) | GordinRamsay |
| [Physics Companion](https://gamebanana.com/mods/616042) | GordinRamsay |
| [Legacy of Solaris](https://github.com/lost-legacy-team/LoS-Mod_Files_X) | JotaroPowered and Lost Legacy Team |

> [!NOTE]
> Setup is new and has only been tried on one PC so far. If it stops with an error, please [open an issue](https://github.com/jacqu3xf/legend-of-soleanna-recompiled/issues) with the last lines of `setup.log`.

<details>
<summary>Without the launcher</summary>

Install [Git](https://git-scm.com/) and [Visual Studio 2022](https://visualstudio.microsoft.com/downloads/) with *Desktop development with C++*, *C++ Clang Compiler for Windows* and *C++ CMake tools for Windows*. Extract all mods into one folder, open PowerShell and run these, with your own folders in the last line:

```powershell
git clone https://github.com/jacqu3xf/legend-of-soleanna-recompiled.git
cd legend-of-soleanna-recompiled
powershell -ExecutionPolicy Bypass -File .\setup.ps1 -Game "D:\Sonic06\game" -Mods "D:\Sonic06\mods"
```

When it's done, start `Play\Legend of Soleanna.exe`. Keep your `game` folder where it is, because the finished game uses it.

</details>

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
