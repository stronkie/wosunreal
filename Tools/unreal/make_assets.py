"""Stronkie Soft Unreal Kit - makes the kit's own small assets (runs inside the Unreal editor, headless).

OPEN_IN_UNREAL.bat runs it when Saved/StronkieKit/assets_v2.done is missing. Assets that exist are left alone.
  /Game/StronkieKit/M_StronkieGlow      unlit glow: Color x Glow -> emissive (stars, fireflies, crystals)
  /Game/StronkieKit/M_StronkieWorldTex  textured ground: Tex sampled in WORLD space (XY / Tile cm) x Color
                                        (grass, dirt paths, paving stones, snow - no stretching on big shapes)
  /Game/StronkieKit/M_StronkieTex       textured shapes: Tex sampled with the mesh's own UVs x UVScale x Color
Also: the materials of the asset packs (Fantastic_Village_Pack, Stylised_Dungeon_Pack, Frostscape) get
"Used with Instanced Static Meshes", so thousands of trees, plants and rocks can be drawn cheaply.
Created By Mark Stronks, Stronkie Soft (c) 2026
"""
import os
import unreal

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
DEFAULT_TEX = '/Engine/EngineResources/DefaultTexture.DefaultTexture'
ok = True


def new_material(name):
    path = '/Game/StronkieKit/' + name
    if eal.does_asset_exist(path):
        unreal.log('Stronkie Kit: %s already there' % name)
        return None, path
    m = tools.create_asset(name, '/Game/StronkieKit', unreal.Material, unreal.MaterialFactoryNew())
    try:
        m.set_editor_property('used_with_instanced_static_meshes', True)
    except Exception as e:
        unreal.log_warning('Stronkie Kit: ISM flag: ' + str(e))
    return m, path


# ---- glow
m, path = new_material('M_StronkieGlow')
if m:
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    col = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -500, 0)
    col.set_editor_property('parameter_name', 'Color')
    col.set_editor_property('default_value', unreal.LinearColor(1.0, 0.9, 0.6, 1.0))
    glow = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -500, 220)
    glow.set_editor_property('parameter_name', 'Glow')
    glow.set_editor_property('default_value', 3.0)
    mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -220, 80)
    mel.connect_material_expressions(col, '', mul, 'A')
    mel.connect_material_expressions(glow, '', mul, 'B')
    mel.connect_material_property(mul, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    eal.save_asset(path)
    unreal.log('Stronkie Kit: made ' + path)


def textured(name, world):
    m, path = new_material(name)
    if not m:
        return
    if world:
        wp = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1100, 0)
        mask = mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -900, 0)
        mask.set_editor_property('r', True)
        mask.set_editor_property('g', True)
        mask.set_editor_property('b', False)
        mask.set_editor_property('a', False)
        mel.connect_material_expressions(wp, '', mask, '')
        tile = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 200)
        tile.set_editor_property('parameter_name', 'Tile')
        tile.set_editor_property('default_value', 400.0)
        uv = mel.create_material_expression(m, unreal.MaterialExpressionDivide, -700, 60)
        mel.connect_material_expressions(mask, '', uv, 'A')
        mel.connect_material_expressions(tile, '', uv, 'B')
    else:
        tc = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 0)
        sc = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -900, 200)
        sc.set_editor_property('parameter_name', 'UVScale')
        sc.set_editor_property('default_value', 1.0)
        uv = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -700, 60)
        mel.connect_material_expressions(tc, '', uv, 'A')
        mel.connect_material_expressions(sc, '', uv, 'B')
    tex = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -480, 0)
    tex.set_editor_property('parameter_name', 'Tex')
    tex.set_editor_property('texture', unreal.load_asset(DEFAULT_TEX))
    mel.connect_material_expressions(uv, '', tex, 'UVs')
    col = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -480, 260)
    col.set_editor_property('parameter_name', 'Color')
    col.set_editor_property('default_value', unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -220, 80)
    mel.connect_material_expressions(tex, 'RGB', mul, 'A')
    mel.connect_material_expressions(col, '', mul, 'B')
    mel.connect_material_property(mul, '', unreal.MaterialProperty.MP_BASE_COLOR)
    rough = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -220, 260)
    rough.set_editor_property('r', 0.9)
    mel.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m)
    eal.save_asset(path)
    unreal.log('Stronkie Kit: made ' + path)


try:
    textured('M_StronkieWorldTex', True)
    textured('M_StronkieTex', False)
except Exception as e:
    ok = False
    unreal.log_error('Stronkie Kit: textured materials failed: ' + str(e))

# ---- pack materials: allow instanced drawing
for folder in ('/Game/Fantastic_Village_Pack', '/Game/Stylised_Dungeon_Pack', '/Game/Frostscape'):
    if not eal.does_directory_exist(folder):
        continue
    for asset_path in eal.list_assets(folder, recursive=True, include_folder=False):
        try:
            data = eal.find_asset_data(asset_path)
            cls = str(data.asset_class_path.asset_name) if hasattr(data, 'asset_class_path') else str(data.asset_class)
            if cls != 'Material':
                continue
            mat = unreal.load_asset(asset_path)
            if mat and not mat.get_editor_property('used_with_instanced_static_meshes'):
                mat.set_editor_property('used_with_instanced_static_meshes', True)
                mel.recompile_material(mat)
                eal.save_loaded_asset(mat)
                unreal.log('Stronkie Kit: instancing on for ' + asset_path)
        except Exception as e:
            unreal.log_warning('Stronkie Kit: %s: %s' % (asset_path, e))

if ok:
    done = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'StronkieKit')
    os.makedirs(done, exist_ok=True)
    open(os.path.join(done, 'assets_v2.done'), 'w').write('ok\n')
    unreal.log('Stronkie Kit: assets v2 done')
