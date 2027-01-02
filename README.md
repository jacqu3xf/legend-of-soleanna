<div align="center">

<img src="docs/images/logo.png" alt="Legend of Soleanna Recompiled" width="720">

### Sonic the Hedgehog (2006) with the Legacy of Solaris mod, running natively on Windows

![Status](https://img.shields.io/badge/status-beta-D4A42C?style=for-the-badge&labelColor=07101f)
![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011-1E6FD9?style=for-the-badge&labelColor=07101f)
[![Checksums](https://img.shields.io/badge/checksums-SHA--256-2EA043?style=for-the-badge&labelColor=07101f)](#checksums-sha-256)
[![License](https://img.shields.io/badge/license-GPL--3.0-C62A14?style=for-the-badge&labelColor=07101f)](COPYING)

<sub>Built on <a href="https://github.com/sonicnext-dev/MarathonRecomp">Marathon Recompiled</a>. <b>No game or mod files included</b>: bring your own Xbox 360 disc image and the mods from their authors.</sub>

</div>

> [!IMPORTANT]
> **Made with AI.** The code in this fork was written with a built-in shell execution tool and is tested by playing the game. Expect bugs, unfinished features, and always check SHA-256 before installing outside the repo.

## Features

- **Legacy of Solaris as a native PC game**, with Khronos, Complete Physics Overhaul and Physics Companion. No emulator.
- **Character switching.** When a partner is with you, press **LB** (L1) to play as them, right away and without a cutscene. Press it again for the next one. In the air, the switch happens when you land. The new character says one of their own lines from the game.
- **Coloured UI.** The display, the action gauge and the loading screens take the colours of the character you play.
- **PC options from Marathon Recompiled**: higher resolutions and frame rates, ultrawide, anti-aliasing, better shadows, and controller, keyboard and mouse support.
- **Debug menu** (F5, or both sticks at once): a small menu at the side that works while you play. Cheats, no clip, model swap with guests and super forms, enemies and partners to spawn, a free camera and animations.
- **Four saves.** Pick where a new game is saved, and which save you go on with.
- **Side stories and extras.** Finish a main story to open episodes for Tails, Knuckles, Amy, Rouge, Omega and Blaze, and to fight all its bosses in a row.
- **Level select** in the debug menu: start any stage, boss battle, hub world or mission with any character. Your story save stays as it is.
- **Installer** in the style of the game, in six languages and with keyboard, mouse and controller support. It is the same program as the game: the first start installs it, every start after that plays it.
- **Game Room** in the extras, open from the start: moves, looks, the camera, subtitles, unlimited lives and the debug menu with its level select. [What each switch does](docs/GAME_ROOM.md)

> [!NOTE]
> More QOL and additional togglable features are being worked on.

## How it works

- **Dumped ISO of your '06 game.** You need a normal ISO of the Xbox 360 version.
- **The mods are added on your PC.** Setup takes the files from your game, adds Khronos, Complete Physics Overhaul, Physics Companion and Legacy of Solaris on top, and puts the result in a new folder. Your own files are only read.
- **The game code is converted on your PC.** Marathon Recompiled translates the game's Xbox 360 code into Windows code. Some of these mods change that code, so it has to be made again with the mods in it. Everything needed for that comes with the download, and you don't have to install any other tools. It takes a few minutes.
- **Nothing from SEGA or the mods is in this repository.**

> [!NOTE]
> **Legend of Soleanna Recompiled is not Marathon Recompiled.** This one is always Sonic '06 *with Legacy of Solaris*. If you want the original game as a native PC game, please use [Marathon Recompiled](https://github.com/sonicnext-dev/MarathonRecomp). Each has its own saves and settings.

## Install

Play **Sonic the Hedgehog (2006)** with the **Legacy of Solaris** mod as a native PC game, built on [Marathon Recompiled](https://github.com/sonicnext-dev/MarathonRecomp).

This isn't meant to outdo the people behind Marathon Recompiled or Legacy of Solaris. It's a starting point for anyone who wants to try the two together, and if the original creators find anything useful here, they're welcome to use it to make their own work better.

> [!WARNING]
> **We do not support piracy.** No game or mod files are included. You need your own legally acquired copy of the game, and the mods from their authors. Please don't ask for or share game files here.

**[Download the latest version](https://github.com/jacqu3xf/legend-of-soleanna/releases/latest)** for Windows 10 or 11. What's new is in the [change log](CHANGELOG.md).

<div align="center"><img src="docs/images/installer.png" alt="The installer" width="720"></div>

1. **Make a new folder for your files**, for example `Soleanna files`, and put these in it:
   - your ISO of the Xbox 360 version
   - the five downloads of [the mods](#the-mods). Leave them as they are, don't extract them
   - your DLC files, if you have them
2. Extract the download of this project into **another** new folder and start **Legend of Soleanna**.
3. Choose your language, then **Add Folder** and the folder with your files. Everything that is found lights up. *Need the mods?* opens the pages of the mods.
4. Choose **Next** and take a short break, while the game is put together.
5. When it's done, start **Legend of Soleanna** again. Now it's the game.

> [!NOTE]
> **Linux is experimental.** There is no native version. The Windows download may run through Proton, but this hasn't been tested yet. If the installer doesn't find your mods, extract the downloads with your system's archive tool first and add the folder they are in.

The episodes (DLC) are optional: the whole story, all characters, Legacy of Solaris and even Boss Attack work without them. They add the Very Hard missions and Team Attack Amigo.

### The mods

| Mod | By |
| :-- | :-- |
| [Khronos](https://gamebanana.com/mods/616041) and its Khronos Resources download | GordinRamsay |
| [Complete Physics Overhaul](https://gamebanana.com/mods/616044) | GordinRamsay |
| [Physics Companion](https://gamebanana.com/mods/616042) | GordinRamsay |
| [Legacy of Solaris](https://github.com/lost-legacy-team/LoS-Mod_Files_X) | JotaroPowered and Lost Legacy Team |

All of them have [checksums](#checksums-sha-256) below, so you can see if you have the tested versions.

### Build it yourself

Install [Git](https://git-scm.com/) and [Visual Studio 2022](https://visualstudio.microsoft.com/downloads/) with *Desktop development with C++*, *C++ Clang Compiler for Windows* and *C++ CMake tools for Windows*. Extract all mods into one folder, open PowerShell and run these, with your own folders in the last line:

```powershell
git clone https://github.com/jacqu3xf/legend-of-soleanna.git
cd legend-of-soleanna
powershell -ExecutionPolicy Bypass -File .\setup.ps1 -Game "D:\Sonic06\game" -Mods "D:\Sonic06\mods"
```

When it's done, start `Play\MarathonRecomp.exe`. Keep your `game` folder where it is, because the finished game uses it.

## Checksums (SHA-256)

A checksum is a file's fingerprint: if it's the same, the file is the same, down to the last byte. These are the files this project was made and tested with. You still have to bring them yourself.

**Your game**

| | Sonic the Hedgehog (2006), Xbox 360 |
| :-- | :-- |
| Title ID | `534507D6` |
| Media ID | `7709C3E8` |
| `default.xex` size | 14,102,528 bytes |
| `default.xex` SHA-256 | `373689b7c8bc839fbc00f55f756da7a1ff55d786d043423606db8bf7f3905c94` |

**The mods**

| File | Version | SHA-256 |
| :-- | :-- | :-- |
| Khronos | 1.2 | `f792d17667aa384c36e2740f5e682146ec078adee75a128fc26d9ebe39d9c771` |
| Khronos Resources | with Core 1.2 | `e1cc17e814776c960d990b2c75c645994aec4a4b4f1262a6806347e20421c87e` |
| Complete Physics Overhaul | 1.2 | `22b15b13cbe5b4a99cc0c1a8e890d4d293ed018e3129e338c2f90905d0e0470f` |
| Physics Companion | 1.5 | `9e2099884155c24ab11e7c901ec494e443d3b36faf45bbfa9a0cf13b4c512258` |
| `Patch.mlua` in Legacy of Solaris | [`83096b8`](https://github.com/lost-legacy-team/LoS-Mod_Files_X/tree/83096b862e8d0b09ef671cfff7767bd4eac59652) | `baee551597e2104e54239f03cfd29874f64c571cd31edc271de32c831914efd0` |

The first four are the `.rar` files from GameBanana. A newer version of a mod has a different checksum. It isn't broken, but it hasn't been tested here and may not build.

**The installer**

Every release has the SHA-256 of its zip on the release page and in a `.sha256` file next to it. If yours is different, delete it and download it again.

**How to check a file**

Open PowerShell in the folder with the file and run this, with your file's name:

```powershell
Get-FileHash .\default.xex -Algorithm SHA256
```

Capital or small letters make no difference.

## Status

This is a beta. Automated tests start every stage, town mission and boss and look for crashes, but most of them haven't been played through yet. Setup has only been tried on one PC so far and several containers. Multiplayer doesn't work, which is a known limit of the mods. High resolution textures and multiplayer are planned.

**Found a problem?** [Open an issue](https://github.com/jacqu3xf/legend-of-soleanna/issues) and say where you were and what happened. If the game had a problem, attach the newest file from the `logs` folder next to the game. If the installation stopped, add the last lines of `install.log`. Please don't report problems with this fork to the Marathon Recompiled or mod teams, and don't attach game or mod files.

## Credits

- [Marathon Recompiled](https://github.com/sonicnext-dev/MarathonRecomp) and [its contributors](https://github.com/sonicnext-dev/MarathonRecomp#credits), who made the PC port this is built on. The installer's look, pictures and sounds come from its setup too.
- JotaroPowered, Lost Legacy Team and [all contributors](https://github.com/lost-legacy-team/LoS-Mod_Files_X#contributors) for Legacy of Solaris
- GordinRamsay for Khronos, Complete Physics Overhaul and Physics Companion
- Hotline Sehwani & SilverIceSound for *Result & Chill Lofi*, the music in the installer
- SEGA and Sonic Team for the original game
- **SlickTVO**, creator of Legend of Soleanna Recompiled

Not affiliated with or endorsed by any of them. If you made one of these mods and have a question or an objection, please open an issue.

### License

The code in this repository is licensed under the [GPL-3.0](COPYING), like Marathon Recompiled. Neither covers the game, its characters or the mods.

### Support the original creators

These people did the heavy lifting. If you enjoy this, please give your support to them:

- **hyperbx**, Marathon Recompiled and part of Legacy of Solaris: [Ko-fi](https://ko-fi.com/hyperbx)
- **Marathon Recompiled**: [star it on GitHub](https://github.com/sonicnext-dev/MarathonRecomp)
- **JotaroPowered and Lost Legacy Team**: [star Legacy of Solaris on GitHub](https://github.com/lost-legacy-team/LoS-Mod_Files_X)
- **GordinRamsay**: [like and thank them on GameBanana](https://gamebanana.com/members/1885816)
