# Change log

Versions count up as alpha while everything is being built. Once there is a download, they are called beta.

## v0.0.5-alpha (31 December 2026)

### New
- **Character switching.** Press LB (L1) to play as a partner who is with you, without a cutscene. The new character says one of their own lines.
- **Debug menu** (F5, or both sticks at once). A small menu at the side that works while you play:
  - Player: invincible, high speed, fly, moon jump, full action gauge, 100 rings, 99 lives
  - World: slow motion, hide the display, show the frame rate
  - Position: remember a place, go back to it, show the position
  - Restart the stage, go to the title screen
- **Level select** (F6). Start any of 127 stages, towns and boss battles. Your story save and achievements aren't touched.
- **New launcher** with keyboard, mouse and controller support, characters that pop in and fade, music, options, extras and credits.
- **Installer in the launcher.** It reads your ISO, adds the mods and converts the game code on your PC. Visual Studio is no longer needed.
- The debug menu and level select are switches under Extras, and are off by default.

### Fixed
- Crash when leaving Kingdom Valley while a character falls.
- Crash when leaving a Crisis City stage for another one.
- Starting another stage in the middle of a cutscene could leave you without a character. The menus now ask you to skip the scene first.
- Crash with the old debug option's free flight. The new debug menu has its own.

### Changed
- The episodes (DLC) are optional. They add the Very Hard missions and Team Attack Amigo; everything else works without them.
- The credits moved from the title screen to the launcher.
- Crash reports now show what the game was doing, which makes problems easier to find.

### Known problems
- Amigo characters use the colours of the main character in the display.
- Crisis City can slow down, and the White Acropolis switch can stutter.
- An amigo's shield can hurt the player.
- Most stages have been started and checked automatically, but not played to the end.

## v0.0.4-alpha (31 December 2026)

### New
- The first launcher, with the look of the game's menu, the most used settings and a guided setup.
- Setup reads the game from a disc image, finds the mod downloads and builds the game. It can continue after it was stopped halfway, and explains errors in one line.
- Option to skip the logos and the title screen.
- Logos, and a new README with features, checksums and support links for the mod creators.

### Fixed
- Silver behaves like in the original game again in Sonic's fight against him.
- The download link for Legacy of Solaris.

## v0.0.3-alpha (31 December 2026)

### Fixed
- Scenery of the new Crisis City area and files of Mephiles were missing, because the archives that mods add weren't loaded.
- Crash in Omega's Crisis City.
- Rare crash at startup.
- The action gauge and the vehicle gauge no longer overlap with text boxes and the mission box.
- Old text no longer stays behind the mission text in the pause menu.

### Changed
- Graphics that had to be prepared during play are remembered, so they are ready at the next start.

## v0.0.2-alpha (31 December 2026)

### New
- `setup.ps1` merges the mods, builds the game and puts it together in one step.
- A log of every session, and a form for reporting problems.

### Fixed
- Crashes at the end of stages, for example after saving.
- Crash when closing the main menu, and its black background.
- Crash in Silver's story.
- The title video stopped after a while.
- Crash when the game was started minimised.

## v0.0.1-alpha (30 December 2026)

### New
- First version that runs: Sonic the Hedgehog (2006) with Legacy of Solaris as a native PC game, built on Marathon Recompiled.
- The code changes of Legacy of Solaris and Khronos are translated together with the game.
- The files of the mods are merged into the game's archives, and their shaders and title video are converted.
