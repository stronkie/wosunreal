# World of Stronkie 2 (Unreal) + Stronkie Soft Unreal Kit

Created By Mark Stronks, Stronkie Soft (c) 2026 - Unreal Engine 5.9 (5.5 and newer work), C++ + Blueprints.

This repo is two things:
1. **The Stronkie Soft Unreal Kit** - the reusable base for every Unreal game (`Plugins/StronkieKit` + `Tools/`).
   What is in it: see `Tools/KIT_README.md`.
2. **World of Stronkie 2** - the game, built on the kit. Version 0.5 = **Chapter One: The Festival of Two Moons** and
   **Chapter Two: The Star Shard**, a 3D point-and-click adventure (story from the PC remake), with optional TRIBUTES
   (easter eggs) in every place. Uses the Fab packs FANTASTIC Village Pack, Stylised Dungeon Pack and Frostscape
   (add them to the project with Fab > Add to Project; without them you see simple placeholder shapes).

## Test it (step by step)

**Once on your PC:** Visual Studio 2022 with the workload **"Game development with C++"**
(Visual Studio Installer > Modify > tick it, plus ".NET Framework 4.8 SDK" if it asks). Unreal 5.6 from the Epic launcher.

1. On GitHub: **Code > Download ZIP**.
2. Unzip it to a **short path**, for example `C:\Unreal\wosunreal-main` (Unreal does not like long paths like Downloads\...\...).
3. Double-click **`OPEN_IN_UNREAL.bat`**. It builds the C++ code (first time 5-15 minutes) and opens Unreal.
   It opens the **Title** map (`Content/Maps/Title`, `Village`, `Intro` are in the repo; only if they are missing does it make them once).
   - Build failed? It shows the error lines and writes **`build_log.txt`** - send that file (or the red lines) to Claude.
4. In Unreal press the green **Play** button (or the arrow next to it > **Standalone Game** for a real game window).
   - Shaders compile the first time - wait until the counter bottom right is gone.
5. What you should see: Stronkie Soft intro (any key skips) -> loading screen -> title screen with the village
   flying by and the title music -> NEW GAME -> Chapter One starts in the Landing Meadow next to the STARRAVEN.

## How to play (Chapter One)
- **Left click** on the ground: walk there. **Left click** on a person: talk. On a thing: use it / look at it.
- **Right click**: look at it. Verbs bottom left (Walk to / Talk to / Look at / Use), inventory bottom right:
  click an item, then click a thing or person to use it there, or click another item to combine them.
- Dialogue: click a choice (or 1-4 / arrows + Enter). Click / Space skips a line.
- Q / E turn the camera. You cannot die and you cannot get stuck: hold the right stick in (R3) or F9 for 3 seconds
  to jump back to the last safe place, or DEV menu > "Unstuck".
- Chapter Two starts by itself after Chapter One's end card (or DEV menu > "Chapter Two: start ..."). Stuck anyway? Ask the travelling gnome in the garden.
- TRIBUTES: little easter eggs everywhere (my other games, LucasArts, Sierra, Zork, Amiga, C64...). Not needed to
  finish - count them on the MEDALS screen. DEV menu (CTRL+ALT+D): "List all tributes found", skip to the Moon Dance.

## Controls
| | Keyboard + mouse | Gamepad | Joystick |
|---|---|---|---|
| Walk | W A S D / arrows | left stick / d-pad | stick |
| Look (360) | mouse | right stick | camera follows you |
| Jump | SPACE | A | fire |
| Run | SHIFT | left trigger / L3 | button 3 |
| Use / talk | right mouse / E | X | fire 2 |
| Camera 1st/3rd person | V / TAB | right stick click | - |
| Pause | ESC / P | START | - |
| **DEV menu** | **CTRL + ALT + D** | | |
| Full screen | F11 / ALT+ENTER | | |

## What to test
- [ ] Intro movie plays with sound, a key skips it
- [ ] Loading screen picture between screens
- [ ] Title: music (real MOD), menu works with keys, mouse, pad and joystick
- [ ] OPTIONS: music / sound volume, mouse speed, invert, camera, full screen
- [ ] Walking is smooth, camera follows without stutter, FPS stays high (DEV menu > Show FPS)
- [ ] CTRL + ALT + D: DEV menu, red DEV top right, cheats (fly, speed, ...)
- [ ] Collect all coins: medals pop up, name entry, hi-score table
- [ ] Quit and start again: hi-scores, medals and options are still there
      (save: `Saved\SaveGames\StronkieSave.sav` + readable `Saved\StronkieSave\WoS2.json`)

## Make the Windows game
Double-click **`BUILD_GAME.bat`** (10-30 minutes) -> the game in **`Build\Windows\WoS2.exe`** (it starts by itself: intro > title > village)
and `WorldofStronkie2_PC_V0.1_Unreal_Windows.zip` next to it
(errors: send `build_game_log.txt`).

## Print kit
`Docs/PrintKit/` - manual (A5), box (A3), CD labels, case back, CD sleeve, USB labels. Made automatically by
`Tools/printkit/make_printkit.py` with every version.
