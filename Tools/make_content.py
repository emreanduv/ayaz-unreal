"""Generates the prototype's materials headlessly (run by CI through UnrealEditor-Cmd -run=pythonscript)."""
import unreal

at = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
ROOT = '/Game/Gen'


def fresh(name):
    full = ROOT + '/' + name
    if eal.does_asset_exist(full):
        eal.delete_asset(full)
    return at.create_asset(name, ROOT, unreal.Material, unreal.MaterialFactoryNew())


def vec(m, name, val, x, y):
    e = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property('parameter_name', name)
    e.set_editor_property('default_value', unreal.LinearColor(*val))
    return e


def sca(m, name, val, x, y):
    e = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property('parameter_name', name)
    e.set_editor_property('default_value', val)
    return e


def done(m):
    for flag in ('used_with_instanced_static_meshes', 'used_with_skeletal_mesh', 'used_with_morph_targets', 'used_with_static_lighting'):
        try:
            m.set_editor_property(flag, True)
        except Exception as e:
            unreal.log_warning('AYAZ flag %s: %s' % (flag, e))
    mel.recompile_material(m)
    eal.save_asset(m.get_path_name(), only_if_is_dirty=False)
    unreal.log('AYAZ made ' + m.get_path_name())


# Lit surface: Color, Rough, Power(=metallic)
m = fresh('M_Surface')
c = vec(m, 'Color', (0.5, 0.5, 0.5, 1), -500, 0)
r = sca(m, 'Rough', 0.6, -500, 200)
mt = sca(m, 'Power', 0.0, -500, 300)
mel.connect_material_property(c, '', unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(r, '', unreal.MaterialProperty.MP_ROUGHNESS)
mel.connect_material_property(mt, '', unreal.MaterialProperty.MP_METALLIC)
done(m)

# Glowing: emissive = Color * Power, dark base
m = fresh('M_Glow')
c = vec(m, 'Color', (1, 1, 1, 1), -600, 0)
p = sca(m, 'Power', 1.0, -600, 200)
r = sca(m, 'Rough', 0.5, -600, 300)
mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 0)
mel.connect_material_expressions(c, '', mul, 'A')
mel.connect_material_expressions(p, '', mul, 'B')
mel.connect_material_property(mul, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
bc = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, 200)
bc.set_editor_property('constant', unreal.LinearColor(0.02, 0.02, 0.02, 1))
mel.connect_material_property(bc, '', unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(r, '', unreal.MaterialProperty.MP_ROUGHNESS)
done(m)

# Water: dark, glossy, slow ripples from world-position sine
m = fresh('M_Water')
c = vec(m, 'Color', (0.004, 0.008, 0.012, 1), -600, 0)
r = sca(m, 'Rough', 0.08, -600, 200)
sp = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -600, 300)
sp.set_editor_property('r', 1.0)
mel.connect_material_property(c, '', unreal.MaterialProperty.MP_BASE_COLOR)
mel.connect_material_property(r, '', unreal.MaterialProperty.MP_ROUGHNESS)
mel.connect_material_property(sp, '', unreal.MaterialProperty.MP_SPECULAR)
done(m)

unreal.log('AYAZ content ok')

