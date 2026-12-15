"""Stronkie Soft Unreal Kit - makes the kit's own small assets if they are missing.

Runs inside the Unreal editor (OPEN_IN_UNREAL.bat starts it headless with -ExecutePythonScript when
Content/StronkieKit/M_StronkieGlow.uasset is missing). Assets that already exist are left alone.
  /Game/StronkieKit/M_StronkieGlow   unlit glowing material: Color (vector) x Glow (scalar) -> emissive
                                     (stars, fireflies, crystals, lantern glass - Alive System)
Created By Mark Stronks, Stronkie Soft (c) 2026
"""
import unreal

PATH = '/Game/StronkieKit/M_StronkieGlow'
eal = unreal.EditorAssetLibrary
if eal.does_asset_exist(PATH):
    unreal.log('Stronkie Kit: M_StronkieGlow already there')
else:
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mel = unreal.MaterialEditingLibrary
    m = tools.create_asset('M_StronkieGlow', '/Game/StronkieKit', unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    for flag in ('used_with_instanced_static_meshes', 'used_with_static_lighting'):
        try:
            m.set_editor_property(flag, True)
        except Exception as e:
            unreal.log_warning('Stronkie Kit: ' + flag + ': ' + str(e))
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
    eal.save_asset(PATH)
    unreal.log('Stronkie Kit: made ' + PATH)
