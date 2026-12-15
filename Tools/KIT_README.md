# Stronkie Soft Unreal Kit (v1.6)

The Unreal version of Mark's Godot PC Kit: everything a Stronkie Soft Unreal game needs, so it is
never rebuilt. Unreal Engine **5.6** (5.5 works too), C++ with Blueprint access.
Code: `Plugins/StronkieKit` (the plugin), tools: `Tools/`. A new game: `bash Tools/new_game.sh "Title" ShortName <folder>`.

## Folders (plugin source)
| Folder | What |
|---|---|
| `Core/` | `UStronkieSubsystem` = the kit (`UStronkieSubsystem::Get(this)`, Blueprint: *Get Stronkie Kit*); `UStronkieKitSettings` = per-game settings in `Config/DefaultGame.ini` |
| `Audio/` | real ProTracker **MOD player** (pocketmod, MIT) + 16-voice WAV sound-effect mixer, one stream, keeps playing over menus/pause/screen changes |
| `Input/` | keyboard + mouse, XInput gamepad, classic **joysticks** (Windows winmm: Competition Pro USB etc.) -> one state: Move, Look, Jump, Action, Run, Pause, Camera, Confirm, Back, menu steps with repeat |
| `Save/` | hi-score tables, progress numbers, medals, options: Unreal **SaveGame** slot `StronkieSave` + the same as **JSON** in `Saved/StronkieSave/<Project>.json` |
| `DevMenu/` | **CTRL + ALT + D** in every game: DEV mode (red DEV, no hi-scores/medals saved) + cheats: god, fly through walls, super speed, FPS, game speed, camera, all medals, reset save, back to title, quit. Games add cheats with `AddCheat` (C++) / *Add Cheat Event* (Blueprint) |
| `UI/` | Slate widgets in code (no editor assets): menu (keys/mouse/pad/joystick), table, arcade name entry, messages, fade, **loading screen**, DEV badge/FPS |
| `Player/` | `AStronkieCharacter` (Unreal's Manny + animations, colours from settings; walk/run/jump 360 degrees, smooth 3rd person camera with lag + collision, 1st person, joystick auto-camera), `AStronkiePlayerController` (input early in the frame, mouse pointer for menus) |
| `World/` | `AStronkieSky` (sun, sky atmosphere, sky light, fog), `AStronkieWorldBuilder` (shapes in any colour, batched as instanced meshes = fast), `AStronkieVillage` (test village), `AStronkiePickup` (coins) |
| `Game/` | screens: `AStronkieIntroGameMode` (intro movie), `AStronkieTitleGameMode` (3D flyby + menu, hi-scores, medals, options, itch, Discord), `AStronkiePlayGameMode` (the game; each game subclasses it) |

## Standards every game gets
- Starts with the **Stronkie Soft intro movie** (`Content/Movies/StronkieSoftIntro.mp4` + its sound `StronkieData/Sfx/stronkie_intro.wav`); any key skips; `-skipintro` on the command line. No video? The logo shows with the sound.
- Loading screen picture between screens (`LoadingScreen=` in DefaultGame.ini) and as Windows startup splash (`Content/Splash/Splash.bmp`).
- Title shows `V<version>` (Project Settings > Project Version) + "Created By Mark Stronks, Stronkie Soft".
- Data files in `Content/StronkieData/` (Music/*.mod, Sfx/*.wav, Art/*.png|jpg), packed into the game.
- Everything is built in code on the engine's empty map `/Engine/Maps/Entry`, so GitHub holds no binary assets.
- No first-time stutter: PSO precaching, the loading screen waits until a level's shaders are ready.
- Light renderer settings (no Lumen / Nanite / virtual shadows / motion blur), VSync on.
- Never mention GitHub in the game, ReadMe or on itch.

## Tools
| Tool | What |
|---|---|
| `OPEN_IN_UNREAL.bat` | builds the C++ and opens the editor; on errors writes `build_log.txt` |
| `BUILD_GAME.bat` | Shipping build + zip `<Title>_PC_V<ver>_Unreal_Windows.zip`; log `build_game_log.txt` |
| `Tools/music/make_music.py` | the game's MODs with the Stronkie Music Kit (`SMK=<amiga-toolkit>/music`) + MP3 previews |
| `Tools/sfx/make_sfx.py` | the kit's sound effects (menu, coin, jump, medal) |
| `Tools/printkit/make_printkit.py` | manual A5, box A3, CD labels, case back, sleeve, USB labels -> `Docs/PrintKit` (texts in `game.json`) |
| `Tools/new_game.sh` | a new Unreal game from the kit |

## Credits
pocketmod by rombankzero (MIT). Intro movie: Stronkie Soft.

## Adventure games (kit 1.4)
Game mode `AStronkieAdventureGameMode` (set `WorldClass` + `StoryFile`), and `bStoryGame=True`, `bHiScores=False`.
The world builder makes the places and names spots (`AddSpot`) and groups (`BeginGroup`/`EndGroup`).
The story file (`Content/StronkieData/Story/<file>.json`, made by a script like `Tools/story/make_chapter1.py`) has:
- `items` {id: name, icon, look, combine}; `hotspots` [id, name, spot|at, stand, if, look, talk, use, items, tribute];
  `characters` {id: name, type human|plush, mesh, colors, plush{...}, places[{if, spot}], look, talk, items};
  `dialogues` {dlg: {node: goto, do, choices[text, if, once, quiet, line, do, next], next}}; `groups`, `areas`,
  `start`, `portraits`, `dance`, `cheats`.
- Rules: a string (the Pilot says it), a list of actions, or a list of {if, say, do}. Conditions: `flag`, `!flag`,
  `has:item`, `tribute:id`.
- Actions: say, give, take, set, unset, medal, tribute, music, sfx, night, day, glow, wait, dialogue, travel, walk,
  card, end, dance.
- Tributes = optional easter eggs. Never put one in the way of the main story.

## Adventure games (kit 1.4)
Game mode `AStronkieAdventureGameMode` (set `WorldClass` + `StoryFile`), and `bStoryGame=True`, `bHiScores=False`.
The world builder makes the places and names spots (`AddSpot`) and groups (`BeginGroup`/`EndGroup`).
The story file (`Content/StronkieData/Story/<file>.json`, made by a script like `Tools/story/make_chapter1.py`) has:
- `items` {id: name, icon, look, combine}; `hotspots` [id, name, spot|at, stand, if, look, talk, use, items, tribute];
  `characters` {id: name, type human|plush, mesh, colors, plush{...}, places[{if, spot}], look, talk, items};
  `dialogues` {dlg: {node: goto, do, choices[text, if, once, quiet, line, do, next], next}}; `groups`, `areas`,
  `start`, `portraits`, `dance`, `cheats`.
- Rules: a string (the Pilot says it), a list of actions, or a list of {if, say, do}. Conditions: `flag`, `!flag`,
  `has:item`, `tribute:id`.
- Actions: say, give, take, set, unset, medal, tribute, music, sfx, night, day, glow, wait, dialogue, travel, walk,
  card, end, dance.
- Tributes = optional easter eggs. Never put one in the way of the main story.

## Alive System (kit 1.5)
Every play level gets an `AStronkieAlive` (clouds, stars, birds, leaves, snow, butterflies, fireflies, ambience,
footsteps). In your world builder:
- `BeginSway(deg)` ... `EndSway()` around grass, flowers, tree crowns, flags: they sway and bend away from the player.
- `BeginGlow(strength, pulse)` ... `EndGlow()` around lantern glass, crystals, magic: shines by itself.
- `AddWater(...)`, `AddFountainJet(...)` for pools, wells, fountains.
- `AddPointLight(..., kind)`: 1 = flickers (lanterns, fire), 2 = pulses (crystals).
- `AddZone("leaves" | "butterflies" | "fireflies" | "snow" | "cave" | "water" | "stone" | "wood", centre, radius)`,
  `AddZoneBox("indoor" | "wood", centre, half size)` for rooms.
Plush characters are alive by themselves; people in an adventure look at the player.
Sounds: `Tools/sfx/make_ambience.py` (amb_*.wav, step_*.wav, bird_*.wav).

## Asset packs (kit 1.6)
Add a Fab pack to the project (Fab > Add to Project), then in your world builder:
- `AddMesh(TEXT("/Game/Pack/Meshes/SM_Thing"), Foot, FVector(X, Y, Z), Yaw, bCollision, EFit::Uniform | Stretch | Height | Native)`
  fits the mesh into the size of the placeholder it replaces (so nobody gets stuck).
- `AddBlueprint(TEXT("/Game/Pack/blueprints/BP_House"), Foot, Size, DoorYaw)` - a whole house; its door faces DoorYaw.
- `AddTiled(WallOrFloorMesh, BoxCentre, BoxSize, Yaw)` - modular walls and floors; `AddPanel(...)` - boards, shelves.
- Every call returns nothing when the pack is missing: build the placeholder then. Keep packs out of a public repo.
## Safe saves (kit 1.6)
CONTINUE = the exact saved position. Mark places you must never start in with `AddZone("nospawn", ...)`, give the story a
`"safe_spot"` (and optional `"safe_spots"` with conditions) + `"safe_spot_name"` for the DEV Unstuck. R3 / F9 held 3 s = unstuck.
