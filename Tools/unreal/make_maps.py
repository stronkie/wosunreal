"""Stronkie Soft Unreal Kit - makes the game's maps (.umap) if they are missing.

Runs inside the Unreal editor (OPEN_IN_UNREAL.bat starts the editor with
-ExecutePythonScript=Tools/unreal/make_maps.py). Maps that already exist are left alone.
  /Game/Maps/Title    game mode StronkieTitleGameMode  (intro movie -> loading screen -> title)
  /Game/Maps/Village  game mode = the game's own       (the 3D village)
  /Game/Maps/Intro    game mode StronkieIntroGameMode  (intro movie only)
Created By Mark Stronks, Stronkie Soft (c) 2026
"""
import configparser, os, re
import unreal

project_dir = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ini_text = open(os.path.join(project_dir, 'Config', 'DefaultGame.ini'), encoding='utf-8').read()
m = re.search(r'^PlayGameMode=(.+)$', ini_text, re.M)
play_mode = m.group(1).strip() if m else '/Script/StronkieKit.StronkiePlayGameMode'

MAPS = [
    ('/Game/Maps/Title', '/Script/StronkieKit.StronkieTitleGameMode', True),
    ('/Game/Maps/Village', play_mode, True),
    ('/Game/Maps/Intro', '/Script/StronkieKit.StronkieIntroGameMode', False),
]

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
made = []
for path, mode, with_world in MAPS:
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        continue
    if not les.new_level(path):
        unreal.log_error('Stronkie Kit: could not make map ' + path)
        continue
    world = ues.get_editor_world()
    gm = unreal.load_class(None, mode)
    if gm:
        world.get_world_settings().set_editor_property('default_game_mode', gm)
    else:
        unreal.log_warning('Stronkie Kit: game mode not found: ' + mode)
    if with_world:
        for cls in ('/Script/StronkieKit.StronkieSky', '/Script/StronkieKit.StronkieVillage'):
            c = unreal.load_class(None, cls)
            if c:
                eas.spawn_actor_from_class(c, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0))
    les.save_current_level()
    made.append(path)
    unreal.log('Stronkie Kit: made map ' + path)

if made:
    les.load_level('/Game/Maps/Title')
    unreal.log('Stronkie Kit: maps ready - press Play')
