"""Imports the CC0 Quaternius characters/animations. Run in (headless) editor mode via -ExecutePythonScript."""
import unreal
at = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
ROOT = '/Game/Gen'
# ---------------------------------------------------------------- characters (Quaternius CC0)
import os, re
CH = ROOT + '/Chars'
ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), 'Tools', 'Art')
try:
    unreal.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX false')
except Exception as e:
    unreal.log_warning('AYAZ interchange flag: %s' % e)


def imp(fbx, dest, skeleton=None, mesh=True, anims=True, static=False):
    ui = unreal.FbxImportUI()
    ui.set_editor_property('import_mesh', mesh)
    ui.set_editor_property('import_as_skeletal', not static)
    if static:
        ui.set_editor_property('mesh_type_to_import', unreal.FBXImportType.FBXIT_STATIC_MESH)
    elif mesh:
        ui.set_editor_property('mesh_type_to_import', unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    else:
        ui.set_editor_property('mesh_type_to_import', unreal.FBXImportType.FBXIT_ANIMATION)
    ui.set_editor_property('import_animations', anims)
    ui.set_editor_property('import_materials', False)
    ui.set_editor_property('import_textures', False)
    ui.set_editor_property('create_physics_asset', False)
    if skeleton:
        ui.set_editor_property('skeleton', skeleton)
    t = unreal.AssetImportTask()
    t.set_editor_property('filename', os.path.join(ART, fbx))
    t.set_editor_property('destination_path', CH)
    t.set_editor_property('destination_name', dest)
    t.set_editor_property('automated', True)
    t.set_editor_property('save', True)
    t.set_editor_property('replace_existing', True)
    t.set_editor_property('options', ui)
    at.import_asset_tasks([t])
    out = list(t.get_editor_property('imported_object_paths') or [])
    unreal.log('AYAZ import %s -> %d objects' % (fbx, len(out)))
    return out


try:
    imp('UAL1_Standard.fbx', 'SK_UAL')
    sk = None
    for p in eal.list_assets(CH, recursive=False):
        a = eal.load_asset(p)
        if isinstance(a, unreal.Skeleton):
            sk = a
    unreal.log('AYAZ skeleton %s' % (sk.get_path_name() if sk else None))
    if sk:
        imp('UAL2_Standard.fbx', 'UAL2', skeleton=sk, mesh=False, anims=True)
        imp('Superhero_Male_FullBody.fbx', 'SK_Hero', skeleton=sk, mesh=True, anims=False)
    imp('Pistol_1.fbx', 'SM_Pistol', static=True, anims=False)
    if sk:
        for f, n in [('Male_Ranger.fbx', 'SK_Ranger'), ('Male_Peasant.fbx', 'SK_Peasant'), ('Hair_SimpleParted.fbx', 'SK_HairParted'),
                     ('Hair_Buzzed.fbx', 'SK_HairBuzzed'), ('Hair_Beard.fbx', 'SK_Beard'), ('Eyebrows_Regular.fbx', 'SK_Brows')]:
            try:
                imp(f, n, skeleton=sk, mesh=True, anims=False)
            except Exception as e:
                unreal.log_error('AYAZ outfit %s: %s' % (f, e))
    # textures + atlas material
    TX = ROOT + '/Tex'
    for t in ['T_Ranger_BaseColor', 'T_Peasant_BaseColor', 'T_Hair_1_BaseColor', 'T_Superhero_Male_Dark']:
        tk = unreal.AssetImportTask()
        tk.set_editor_property('filename', os.path.join(ART, 'Tex', t + '.png'))
        tk.set_editor_property('destination_path', TX)
        tk.set_editor_property('automated', True)
        tk.set_editor_property('save', True)
        tk.set_editor_property('replace_existing', True)
        at.import_asset_tasks([tk])
    mel = unreal.MaterialEditingLibrary
    if eal.does_asset_exist(ROOT + '/M_Atlas'):
        eal.delete_asset(ROOT + '/M_Atlas')
    m = at.create_asset('M_Atlas', ROOT, unreal.Material, unreal.MaterialFactoryNew())
    tx = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0)
    tx.set_editor_property('parameter_name', 'Tex')
    tx.set_editor_property('texture', eal.load_asset(TX + '/T_Ranger_BaseColor'))
    tint = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -700, 300)
    tint.set_editor_property('parameter_name', 'Tint')
    tint.set_editor_property('default_value', unreal.LinearColor(1, 1, 1, 1))
    mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -350, 100)
    mel.connect_material_expressions(tx, 'RGB', mul, 'A')
    mel.connect_material_expressions(tint, '', mul, 'B')
    mel.connect_material_property(mul, '', unreal.MaterialProperty.MP_BASE_COLOR)
    rr = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -350, 300)
    rr.set_editor_property('parameter_name', 'Rough')
    rr.set_editor_property('default_value', 0.7)
    mel.connect_material_property(rr, '', unreal.MaterialProperty.MP_ROUGHNESS)
    for flag in ('used_with_skeletal_mesh', 'used_with_instanced_static_meshes', 'used_with_morph_targets'):
        m.set_editor_property(flag, True)
    mel.recompile_material(m)
    eal.save_asset(m.get_path_name(), only_if_is_dirty=False)
    unreal.log('AYAZ atlas material ok')
    # clean animation names: A_<Take>
    for p in eal.list_assets(CH, recursive=False):
        a = eal.load_asset(p)
        if isinstance(a, unreal.AnimSequence):
            n = a.get_name()
            take = re.split(r'_Anim_', n)[-1]
            take = take.split('|')[-1]
            new = CH + '/A_' + take
            if not eal.does_asset_exist(new):
                eal.rename_asset(a.get_path_name(), new)
    names = sorted(os.path.basename(p).split('.')[0] for p in eal.list_assets(CH, recursive=False))
    unreal.log('AYAZ chars: ' + ', '.join(names))
    for p in eal.list_assets(CH, recursive=False):
        eal.save_asset(p, only_if_is_dirty=False)
except Exception as e:
    unreal.log_error('AYAZ chars failed: %s' % e)
unreal.log('AYAZ chars done')

try:
    unreal.SystemLibrary.quit_editor()
except Exception:
    pass
