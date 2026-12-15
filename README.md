# World of Stronkie 2 (Unreal) + Stronkie Soft Unreal Kit

Created By Mark Stronks, Stronkie Soft (c) 2026 - Unreal Engine 5.9 (5.5 and newer work), C++ + Blueprints.

This repo is two things:
1. **The Stronkie Soft Unreal Kit** - the reusable base for every Unreal game (`Plugins/StronkieKit` + `Tools/`).
   What is in it: see `Tools/KIT_README.md`.
2. **World of Stronkie 2** - the game, built on the kit. Version 0.1 = the kit test: intro movie,
   loading screen, title screen, and a 3D village to walk around in (collect the coins).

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
   flying by and the title music -> START GAME -> walk around the village, collect the 15 coins.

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
