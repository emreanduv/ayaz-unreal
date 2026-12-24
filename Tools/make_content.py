"""Generates the prototype's materials headlessly (run by CI through UnrealEditor-Cmd -run=pythonscript)."""
import os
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

# Light column (Kervan Yolu teslim halkası; Klasik isikSutunu): unlit, additive, two-sided, no fog;
# emissive = Color * Power * VertexColor.R (bottom bright, fades upward)
m = fresh('M_Isik')
for prop, val in (('blend_mode', unreal.BlendMode.BLEND_ADDITIVE), ('shading_model', unreal.MaterialShadingModel.MSM_UNLIT), ('two_sided', True)):
    m.set_editor_property(prop, val)
for prop in ('use_translucency_vertex_fog', 'apply_fogging'):
    try:
        m.set_editor_property(prop, False)
    except Exception as e:
        unreal.log_warning('AYAZ M_Isik %s: %s' % (prop, e))
c = vec(m, 'Color', (0.15, 1, 0.26, 1), -700, 0)
p = sca(m, 'Power', 0.3, -700, 200)
vc = mel.create_material_expression(m, unreal.MaterialExpressionVertexColor, -700, 350)
mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -450, 0)
mel.connect_material_expressions(c, '', mul, 'A')
mel.connect_material_expressions(p, '', mul, 'B')
mul2 = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -250, 0)
mel.connect_material_expressions(mul, '', mul2, 'A')
mel.connect_material_expressions(vc, 'R', mul2, 'B')
mel.connect_material_property(mul2, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
done(m)

# Tabela harf atlası (Tools/tabela_yazi_tipi.py): uzaklık alanı, motorun kendi yazı tipi dokusuyla aynı ayarlar
tk = unreal.AssetImportTask()
tk.set_editor_property('filename', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Art', 'Yazi', 'T_Tabela.png'))
for k, v in (('destination_path', ROOT), ('automated', True), ('save', True), ('replace_existing', True)):
    tk.set_editor_property(k, v)
at.import_asset_tasks([tk])
t = eal.load_asset(ROOT + '/T_Tabela')
if not t:
    raise RuntimeError('AYAZ T_Tabela aktarilamadi')
for k, v in (('compression_settings', unreal.TextureCompressionSettings.TC_DISTANCE_FIELD_FONT), ('srgb', False),
             ('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS), ('never_stream', True)):
    t.set_editor_property(k, v)
eal.save_asset(ROOT + '/T_Tabela', only_if_is_dirty=False)
unreal.log('AYAZ tabela yazisi ok')

# Levha yazısı: ışık almaz (Issue #14). Motorun yazı malzemesi güneşi ve farı yansıtıp siyah yazıyı grileştiriyordu.
# emissive = yazının rengi, kesim = uzaklık alanının kenarı (0,5)
m = fresh('M_LevhaYazi')
for prop, val in (('blend_mode', unreal.BlendMode.BLEND_MASKED), ('shading_model', unreal.MaterialShadingModel.MSM_UNLIT), ('opacity_mask_clip_value', 0.5)):
    m.set_editor_property(prop, val)
vc = mel.create_material_expression(m, unreal.MaterialExpressionVertexColor, -700, 0)
kat = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -300, 0)
kat.set_editor_property('const_b', 2.5)   # beyaz yazı güneşte de zeminden parlak olabilsin (renk 0-1 arası)
fs = mel.create_material_expression(m, unreal.MaterialExpressionFontSampleParameter, -500, 250)
fs.set_editor_property('parameter_name', 'Font')
fs.set_editor_property('font', unreal.load_asset('/Engine/EngineFonts/RobotoDistanceField'))
if not (mel.connect_material_expressions(vc, '', kat, 'A')
        and mel.connect_material_property(kat, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        and mel.connect_material_property(fs, 'R', unreal.MaterialProperty.MP_OPACITY_MASK)):
    raise RuntimeError('AYAZ M_LevhaYazi baglanamadi')
done(m)

unreal.log('AYAZ content ok')

