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

- 1.5 (2026-12-15) ALIVE SYSTEM - the world never stands still:
  NPCs: Stronkies breathe, blink, lean, hop, wiggle their ears, glance around and look at you when you come
  close; people (Lyra ...) turn to look at you and glance around (their idle animation breathes).
  Nature: grass, lavender, flowers, tree crowns and bunting sway in the wind and bend away when you walk
  through; clouds drift (their shadows move); birds fly over every 20-40 s; leaves fall; butterflies by day,
  fireflies at night; snow where it snows; water shimmers; the fountain throws drops and ripples.
  Light: the sun moves very slowly by day, lanterns flicker, crystals and the Moonflower pulse, stars twinkle,
  moonlight on the Moonflower. Glow material M_StronkieGlow (made once by OPEN_IN_UNREAL.bat).
  Sound: ambience loops (birds, wind, crickets, water, cave drips, room, snow wind) fade in and out by place,
  footsteps on grass / stone / wood / snow, bird calls. Made by Tools/sfx/make_ambience.py.
  World builder: BeginSway/EndSway, BeginGlow/EndGlow, AddWater, AddFountainJet, AddZone/AddZoneBox,
  AddPointLight kind (flicker / pulse). AStronkieAlive is spawned by the play and title modes.
  Also (for Chapter Two, not used yet): chapters in a row, "fly" action, outfits that change ("looks"),
  Quill-style glasses + satchel, a sleeping beast and a glider as plush shapes.
- 1.6 (2026-12-15) Asset packs + safe saves:
  World builder can use Fab packs: AddMesh (fit to a size, so a 2 m placeholder stays 2 m), AddBlueprint (whole
  houses, turned so their front door faces the door spot), AddTiled (modular walls / floors), AddPanel (boards,
  bookshelves facing the right way), SnapSpotToGround. Missing pack = the placeholder shapes are built (never breaks).
  CONTINUE starts at the EXACT saved position (saved every few seconds on safe ground, with the chapter); every
  spawn is checked: never inside walls / objects / "nospawn" zones (fountain) - the nearest safe ground is used,
  a save inside the fountain goes to the safe spawn spot. DEV menu: "Unstuck - Teleport to ...". Hold R3 (right
  stick in) or F9 for 3 s: back to the last safe place. Chapters in a row, "fly" action, outfits ("looks").
- 1.7 (2026-12-15) Real-looking worlds: BeginTexture/EndTexture (grass, gravel, paving, stone, snow textures from the
  packs, tiled in world space via M_StronkieWorldTex), AddMeshI (pack meshes drawn instanced: thousands of trees,
  plants, rocks), AddPath (smooth curved paths through points, never straight), house blueprints sized by their
  meshes only (all houses show at the right size), TitleWorldClass setting (the title shows the game's own world),
  light haze instead of thick fog, warm sun. make_assets v2 makes the textured materials and marks the pack
  materials for instancing (OPEN_IN_UNREAL.bat runs it once).
- 1.8 (2026-12-15) Free mouse look in adventures (no button needed, 360 degrees, a small aiming cross; TAB / middle
  mouse button shows the pointer for verbs and items; 1-4 / mouse wheel pick the verb). Hills: GroundHeight + AddTerrain
  (real ground with collision, painted grass / path / stones / rock / soil layers), bFollowGround puts everything on
  the hills. Story: "enter" events per area, ["run", who, spot|@player, secs], ["drop", thing, who], doors you walk
  through ("touch"), back to safety after a fall. Alive: butterflies with a body and hinged two-lobe wings that land
  on flowers and never fly into the camera; chickens and rabbits that walk (legs, hops) and stop at fences.
  Dusk sky option (bDuskSky).
# World of Stronkie 2 - changelog
- 0.4 (2026-12-15) Chapter One Adventure "The Festival of Two Moons": 3D point-and-click, coin game removed.
  Landing Meadow (STARRAVEN, red mushroom), Village Square (fountain, Old Well, Gobbo's stall, festival lanterns +
  bunting), Elder Zooma's library, Bix's workshop, Moonflower Garden, the gorge with the zip line, the Crystal Cave.
  Pip, Lyra, Elder Zooma, Bix, Gobbo, the White Rabbit, a travelling gnome (hints). Full puzzle chain to the Moon
  Dance and the first choice (help Lyra find them / stay on Stronkie), saved for Chapter Two. Art from the PC remake
  (portraits, item icons, location cards). New music: garden + Moon Dance. 34 optional TRIBUTES.
- 1.4b (2026-12-15) UE 5.9: JSON object keys are UE::FSharedString now (FString(*Key)); no local "bHidden" (hides AActor::bHidden).
- 0.4b (2026-12-15) Alive System in Chapter One (kit 1.5): everything moves and sounds (see kit 1.5).
  Music per area: meadow, village, garden, library + workshop (indoor), gorge, Crystal Cave; Moon Dance at night.
- 0.4c (2026-12-15) Editor: no more "changes to source content files - import?" question (the kit reads
  StronkieData itself); the green Play button starts the game in its own window. M_StronkieGlow in the repo.
- 0.5 (2026-12-15) Chapter Two: The Star Shard. Moon cake -> Pip -> bunting -> Bix's sail -> Glider Mark Two from the
  Lookout Tower (Lyra climbs in) -> Snowy Ledge (flight jacket) -> Ice Cave (chicken OR Lyra sings; saved) -> lens ->
  crystal gate opens for Lyra's shard -> Quill's test (1985 / Ken sent me / three-headed monkey) -> Sacred Floppy ->
  Amiga 500 + printer (11 minutes) -> telescope 13-31-85 -> the silver and blue world, the voice, the promise, the end
  card. Floppy can be given back to Quill (saved). 16 new tributes (50 in the game). Mountain + temple music.
  Packs: FANTASTIC Village Pack (houses, well, market stall, watchtower, trees, lamps, boards, props), Stylised Dungeon
  Pack (library, temple, museum, lab, Crystal Cave stones), Frostscape (snowy hemlocks, rocks, cliffs). The Pilot wears
  his orange flight jacket. Fountain rim low (walk out any time); Resume never starts inside the fountain.
- 0.5.1 (2026-12-15) Every outdoor place rebuilt with the packs. Village: 7 houses in a U around a paving-stone square,
  doors to the fountain, name signs for Elder Zooma and Bix (junk pile), benches, street lamps, carts, barrels, hay,
  clotheslines, flower pots, signposts, bunting high up on tall poles; the GRAND THEFT GLIDER poster and the notice
  board stand south of the fountain, facing the start spot, nothing in front. Curved gravel paths. Land to the
  horizon (grass texture, gentle hills), tree clusters, grass/fern/bush clumps, rocks half in the ground, fallen
  logs, mountains standing on the land. The gorge is a real canyon: rock walls on the canyon floor, a river,
  no void. Crystal Cave of piled rocks with crystal prisms. Crystal Mountains: snow land to the horizon, real
  mountains, A-frame tent, ice cave of piled rocks. No cones, no purple sphere rows, nothing floating.
  Puzzles, spots, dialogue, saves, tributes, medals and DEV menu unchanged.
- 0.5.2 (2026-12-15) Bug fix round. Mouse free look (first and third person). The White Rabbit is now an event: the
  first time you come to the Village Square he hops up to you ("I'm late!"), drops the pocket watch (ping!) and runs
  off behind a house for ever; only then can you pick the watch up. Yellow block gone (it was a butterfly too close to
  the camera). Rolling hills 2-4 m, 10 houses on terraces of different heights, S-curved paths with stone steps.
  The Gorge is a deep V with rock walls, a stream with wet stones at the bottom, a dark tunnel, a sagging zip line,
  bucket and rope. Library: real door in the wall (walk through it), paintings and bookshelves flush on the walls,
  purple tile floor. Bix's Workshop rebuilt clean. Moonflower Garden: real flowers (stem, leaves, petals) and
  lavender growing out of brown soil. Real butterflies, walking chickens and rabbits. Dusk sky, lanterns lit.
- 0.5.3 (2026-12-16) Solid ground (no falling through), free mouse look that always works, Q / E turn, A / D strafe.
  The camera turns to every event (who speaks, who runs, what drops). The White Rabbit comes when you reach the middle
  of the square. The giant thing on the square was a clothesline 30 times too big: fixed (all "length" sizes).
  Gorge: shallower, the stream is visible, rock walls textured from the side, rocks sunk into the slopes, ferns,
  bushes, reeds and small pines on the walls. Paths: S-bends, plants, flowers, stones, barrels, fences along the
  edges and street lamps that light up in the evening. Golden evening light. Butterflies a bit bigger.
- 0.5.4 (2026-12-16) Purple dusk like the painting: lavender sky, purple mist, lavender fields and twisted purple trees
  on the meadow, purple and white flowers; darker (less glare), soft lamps whose heads hang over the road. Windmill
  sails and water wheels turn. The river runs wild: real moving water, white foam rushing downstream, rocks with
  breaking water, a turning water wheel, flowers / lavender / reeds on the banks (cross it only by the puzzle).
  Clotheslines on two posts. Steps solid down to the ground. Townspeople walk their rounds through the village.
  Elder Zooma's library and Bix's workshop stand out: arch, glowing lanterns, banners, carpet, big sign
  (purple star for Zooma, a turning wheel for Bix).
- 0.5.5 (2026-12-16) Roads and the square are smooth surfaces lying on the hills (no more square steps at the edges),
  a little road to the door of every house, more plants along the roads. The floating steps are gone. A real well
  (posts, roof, crank, bucket on a rope). The river: no flickering water plane; deep water with rushing streaks,
  rolling waves and white foam. The garden is full of flowers, lavender and plants. Lavender fields are real
  lavender (stems with long purple spikes) with white daisies. Library and workshop walls: no more flicker.
  Night is a real night (dark sky, stars, cool moonlight, clear air) and at the moon dance the camera looks up
  at the two glowing moons.
