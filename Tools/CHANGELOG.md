# Stronkie Soft Unreal Kit - changelog
- 1.0 (2026-12-15) First kit: intro movie, loading screen, MOD music + SFX mixer, keyboard/mouse/gamepad/joystick input,
  CTRL+ALT+D DEV menu, SaveGame + JSON saves (hi-scores, progress, medals, options), menus, title screen,
  3rd/1st person player with smooth camera, sky + world builder + test village, print kit, build scripts.
- 1.1 (2026-12-15) Unreal 5.9: own header first in every .cpp, no name hiding ACharacter::Mesh. Real maps
  Content/Maps/Title, Village, Intro (made by Tools/unreal/make_maps.py when OPEN_IN_UNREAL.bat opens Unreal);
  Title map plays intro movie -> loading screen -> title; screens open maps; world builder shows the village
  in the editor; find_unreal.bat finds UE 5.9 ... 5.5 (also in %USERPROFILE%\Epic Games).
- 1.1b (2026-12-15) Maps Title / Village / Intro committed (made in UE 5.9). OPEN_IN_UNREAL.bat opens Unreal normally;
  make_maps.py only runs (headless, UnrealEditor-Cmd) when a map is missing.
- 1.2 (2026-12-15) Saves: every coin saved at once, save reloaded from disk on the title screen, MEDALS screen also
  shows your records (games played/finished, coins, best score, best time). Audio log lines + DEV "Sound test".
  BUILD_GAME.bat: Shipping game in Build\Windows\<Project>.exe (+ zip), starts it when done.
- 1.3 (2026-12-15) Player = Mark from Stronkie Soft: low-poly figure of 165 basic-shape parts (curly hair, glasses,
  stubble, open brown quilted jacket, grey t-shirt, jeans, black belt and shoes), drawn as ~30 instanced batches.
  Parts list in Tools/player/mark_body.py (writes StronkieMarkBody.inl + Docs/player_preview.png).
  No first-time stutter: PSO precaching on, the loading screen stays until the level's shaders are compiled
  (title after the intro, and the village), Mark + coins on the title screen warm up their shaders.
- 1.3b (2026-12-15) No block player any more: the player is Unreal's smooth Manny (Third Person template) with
  his walk / run / jump animations (ABP_Unarmed), in Mark's colours (PlayerColors in DefaultGame.ini).
  OPEN_IN_UNREAL.bat / BUILD_GAME.bat copy Manny from the Unreal install into Content/Characters (not on GitHub).
  Plugins ControlRig + FullBodyIK on. Movement, camera, coins, saves, DEV menu unchanged.
- 1.4 (2026-12-15) Point-and-click adventures: AStronkieAdventureGameMode runs a whole chapter from a story file
  (Content/StronkieData/Story/*.json): hotspots, characters (Manny/Quinn people + smooth plush Stronkies), Walk To /
  Talk To / Look At / Use, inventory bar with item icons, item + item combining, dialogue trees with mouse choices,
  portraits, cards, night/day, travel, a dance scene with lyrics, music per area. Story flags + inventory saved
  (NEW GAME / CONTINUE on the title). No death, no dead ends. TRIBUTES: optional easter eggs counted on the MEDALS
  screen (Tribute / Tribute Hunter / Tribute Master medals), DEV "List all tributes found". World builder: groups
  (shown/hidden by the story), lights, pictures, signs and named spots. A map's old world is swapped for the
  game mode's world.

# World of Stronkie 2 - changelog
- 0.4 (2026-12-15) Chapter One Adventure "The Festival of Two Moons": 3D point-and-click, coin game removed.
  Landing Meadow (STARRAVEN, red mushroom), Village Square (fountain, Old Well, Gobbo's stall, festival lanterns +
  bunting), Elder Zooma's library, Bix's workshop, Moonflower Garden, the gorge with the zip line, the Crystal Cave.
  Pip, Lyra, Elder Zooma, Bix, Gobbo, the White Rabbit, a travelling gnome (hints). Full puzzle chain to the Moon
  Dance and the first choice (help Lyra find them / stay on Stronkie), saved for Chapter Two. Art from the PC remake
  (portraits, item icons, location cards). New music: garden + Moon Dance. 34 optional TRIBUTES.
- 1.4b (2026-12-15) UE 5.9: JSON object keys are UE::FSharedString now (FString(*Key)); no local "bHidden" (hides AActor::bHidden).
