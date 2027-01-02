# Change log

Versions count up as alpha while everything is being built. Once there is a download, they are called beta.

## v0.1 beta (1 January 2027)

The first download. It's v0.0.12-alpha with a new name, and everything below is in it.

### Known issues
- After a model swap, the action gauge can lose the colours of Shadow and Silver when the level was started as one of their friends.
- In Side Story and Extras, the old description can show through the new one for a moment while you scroll.
- Episode Select doesn't come in from the sides like Trial Select.
- Multiplayer doesn't work.

## v0.0.12-alpha (1 January 2027)

### Changed
- Side characters and the extras are locked in the Act Trial until their story is finished, like in Episode Select. *Unlock All Episodes* opens them there too. They also have their proper names now.
- Town Trial only has Sonic, Shadow and Silver. The others have no town missions, only their stages a second time.
- Episode Select opens and closes about as fast as Trial Select, without showing the page in between.
- Super Silver hovers and flies like the other super forms.
- Partners keep more distance. When you jump they wait on the ground and follow after you land, and only come along on long ways through the air.
- Debug menu, *Animations*: they play on the character you are. Any button or stick gives you back control, and *Reset* at the top does it too.

### Fixed
- Playing an animation from the debug menu could turn you back into another character.

## v0.0.11-alpha (1 January 2027)

### Changed
- Every save slot has its own face: Sonic, Shadow, Silver and Eggman. Empty slots don't have one.
- *Unlock All Episodes* also opens Shadow, Silver and the Last Episode, not only the side stories and extras.
- The horizontal camera is normal instead of reversed.
- Light Dash is on Y (Triangle). It can be changed back to X (Square) in the options.

### Fixed
- Crash when opening Side Story or Extras after starting a new game. The game only read the list of these episodes when a save was continued, so *Unlock All Episodes* didn't do anything either.
- After half a minute in the save menu, choosing a save started the intro video instead of the game.

## v0.0.10-alpha (1 January 2027)

### New
- **Episode Select has three pages**: Main Story, Side Story and Extras.
  - Side Story: Tails, Knuckles, Amy, Rouge, Omega and Blaze.
  - Extras: Sonic Bosses, Shadow Bosses, Silver Bosses and Team Attack.
- **Finishing a story opens new episodes**, and a message in the menu tells you which ones.
  - Sonic: Tails, Knuckles, Amy and Sonic Bosses.
  - Shadow: Rouge, Omega and Shadow Bosses.
  - Silver: Blaze and Silver Bosses.
  - All three: Team Attack.
- *Unlock All Episodes* in the Game Room opens everything right away.
- Model swap: Sonic Man, Super Silver with his own icon and golden display, and both versions of Mephiles.

### Changed
- Saves show the face of the character instead of a question mark.
- New Game claims its save right away. Before, the save stayed empty until the story saved for the first time.
- No Clip goes through everything, also water, and the camera follows smoothly.
- Partners stay with you, jump when you jump and come back after Start Over or a new part of the stage. There's no wait option any more.
- Guests without their own display use Sonic's colours and a medal as their life icon.
- Removed *Gem Shoes Type* and *Spin Effect* from the Game Room.
- The game prepares more effects in advance, so there are fewer short freezes the first time something shows up.

### Fixed
- The SEGA logo froze for a moment at the start.
- The display colours were set again on every frame in two boss battles.
- Crash in the Silver Boss Attack episode, before the fight against Shadow. The rivals in the boss attacks are now the same as in the story.

## v0.0.9-alpha (1 January 2027)

### New
- **Four saves.** New Game asks where to save, and Continue shows each save with its story, place, progress, rings, lives and date. Your old save is number 1.
- **AI** page in the debug menu:
  - Spawn 28 kinds of enemies, up to five at a time, and freeze or clear them.
  - Spawn up to two partners. LB (L1) switches to them, and they can wait or follow.
- **Camera** page: a free camera that moves like Fly, first person, top down, side and fixed views, field of view and distance.
- **Animations** page: pick a character and watch any of 35 animations.
- **Model Swap** is a list now: the nine characters, Super Sonic, Super Shadow, Elise, Adrianna, four townspeople and Mephiles. They can all run, jump and lose a life.
- **No Clip** goes through walls and floors, and nothing can hurt you.
- Springs, dash panels, rings and item boxes can be spawned.

### Changed
- The SA1 and SA2 spin effects are new. Everyone who curls into a ball has them, in their own colours.
- The curved jump dash works for Shadow too.
- Shadow and Silver have colours on their ring counter, time and total rings. The others have stronger colours there.
- The mouse works in every menu: left click selects, right click goes back.
- The debug menu has a softer sound.
- If nobody presses anything on the title screen, the intro plays, also while New Game and Continue are showing.
- Every session has its own log in the `logs` folder. The newest ten are kept.

### Fixed
- Crash after choosing any stage in the level select. The level select now works from anywhere in the game.
- Model swap didn't do anything in the Team Attack Amigo and Boss Attack episodes.
- The action gauge didn't work after a swap from Knuckles.
- The character from a model swap is kept after losing a life. The next mission of the story starts with its usual character again.
- Short freezes when an enemy or object shows up for the first time, mostly on hard drives.
- Crash after playing many stages in one sitting, caused by a subtitle.

### Known problems
- HD textures and the sorted single player menu aren't in yet.

## v0.0.8-alpha (1 January 2027)

### New
- **Level select is in the debug menu**: stages, boss battles, hub worlds and missions.
  - Pick any of the nine characters, then Main Story, Hard or Very Hard.
  - Parts of a stage have their real names, taken from the songs. Bosses are sorted by story and named like *Sonic VS Silver*.
  - Hub worlds are just the map, without the story.
- **Model swap** in the debug menu. You can play as any character at any time, and the display changes with them.
- **Every character has their own display colours**, and they change when you switch.
- New in the Game Room: Drop Dash, Tails Swipe, Silver's Soft Flight, Gem Shoes Type, Jump Dash Type, Spin Effect, Homing Reticle, Subtitle Style and E3 Camera Mode.

### Changed
- Installer:
  - A checklist shows what you still need. Each line lights up when its files are found.
  - Shorter instructions, a sharper sonicnext-dev logo with a little animation, and only usernames in the credits.
  - The message for a wrong folder no longer covers the page.
- Game Room:
  - Good things are on from the start. Mid-air control, the Tails gauge, Sonic's action gauge, the display colours and the mist in Kingdom Valley don't have a switch any more.
  - Shorter descriptions in every language. Long ones scroll round instead of back and forth.
- Full gauge is now *Infinite Gauge* and works for every character.

### Fixed
- After a switch with LB (L1), the new character couldn't be controlled.
- The level select went to a place in the story, and always to the same one.
- Flying went the wrong way, and moon jump didn't do anything.

### Known problems
- HD textures and the sorted single player menu aren't in yet.

## v0.0.7-alpha (31 December 2026)

### New
- **Guide to the Game Room** with pictures of the switches off and on ([docs/GAME_ROOM.md](docs/GAME_ROOM.md)).
- The credits can be moved with the right stick and the mouse wheel. They go on by themselves a moment later.
- Knuckles, Omega and Blaze are in the installer.

### Changed
- Installer:
  - The characters take turns in this order: Sonic, Shadow, Silver, Tails, Knuckles, Rouge, Omega, Blaze, Amy. Elise and Eggman are out.
  - The characters are solid now, not see-through.
  - Music and its slider have a box of their own, with a round slider that fills up blue.
  - All texts are centred, in every language.
- The log is written to `log.txt` next to the program, for reports of problems.

### Fixed
- A log window was open next to the installer and the game.
- The language of the installer changed while moving through the list. It now changes when one is chosen.
- The note about multiplayer, and the one about the Theater Room, only came up once.
- Crash when a stage from the level select was started from the main menu, or after it, with the DLC installed.

## v0.0.6-alpha (31 December 2026)

### New
- **One program instead of a launcher.** The first start of `Legend of Soleanna.exe` is the installer, every start after that is the game.
- **New installer** in the style of the game:
  - Six languages, and keyboard, mouse and controller support
  - Add one folder with your ISO, the mods (not extracted) and the DLC, and everything that is found lights up
  - *Need the mods?* opens the download page of each mod
  - The characters take turns, with pictures in 4K
  - Music with a volume bar (30 % at the start)
  - It can be cancelled, and then cleans up after itself
- **Extras are open from the start**, with a new **Game Room**: moves, camera and display, cheats and tools, and the credits. The debug menu and level select are switched on here.

### Changed
- Multiplayer is closed for now and says that it's being worked on.
- The Theater Room opens when a story is finished. The game can't show it while it is empty.
- The check for new versions looks at this project.
- The old launcher is gone. Its settings are in the game's options and in the Game Room.

### Known problems
- Lock-on reticles, the E3 camera, other spin and jump dash effects, gem shoes and 4K textures are planned for the Game Room, but aren't in it yet.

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
