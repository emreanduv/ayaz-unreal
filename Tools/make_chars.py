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
    imp('Shotgun_1.fbx', 'SM_Shotgun', static=True, anims=False)
    if sk:
        for f, n in [('Male_Ranger.fbx', 'SK_Ranger'), ('Male_Peasant.fbx', 'SK_Peasant'), ('Isci.fbx', 'SK_Isci'), ('Hair_SimpleParted.fbx', 'SK_HairParted'),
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

    # environment textures (Poly Haven CC0) + comic panels
    for sub, names in [('Env', ['T_brick', 'T_concrete', 'T_wood', 'T_container', 'T_plaster', 'T_asphalt', 'T_paving', 'T_roof', 'T_stone', 'T_grass', 'T_cobble', 'T_cephe', 'T_ofis', 'T_yaprak']), ('Comic', ['C_yard', 'C_crate', 'C_door', 'C_rustem', 'C_dawn'])]:
        for t in names:
            tk = unreal.AssetImportTask()
            tk.set_editor_property('filename', os.path.join(ART, sub, t + '.png'))
            tk.set_editor_property('destination_path', TX)
            tk.set_editor_property('automated', True)
            tk.set_editor_property('save', True)
            tk.set_editor_property('replace_existing', True)
            at.import_asset_tasks([tk])
    for c in ['C_yard', 'C_crate', 'C_door', 'C_rustem', 'C_dawn']:
        tex = eal.load_asset(TX + '/' + c)
        if tex:
            tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_EDITOR_ICON)
            tex.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI)
            tex.set_editor_property('never_stream', True)
            eal.save_asset(tex.get_path_name(), only_if_is_dirty=False)
    # Mr. Anduv! FM: Tools/Art/Muzik/wav/*.wav (CI'da m4a'dan afconvert ile) → /Game/Gen/Muzik/Muz_*
    MZ = os.path.join(ART, 'Muzik', 'wav')
    if os.path.isdir(MZ):
        for f in sorted(os.listdir(MZ)):
            if not f.endswith('.wav'):
                continue
            tk = unreal.AssetImportTask()
            tk.set_editor_property('filename', os.path.join(MZ, f))
            tk.set_editor_property('destination_path', ROOT + '/Muzik')
            tk.set_editor_property('destination_name', 'Muz_' + f[:-4].replace('-', '_'))
            tk.set_editor_property('automated', True)
            tk.set_editor_property('save', True)
            tk.set_editor_property('replace_existing', True)
            at.import_asset_tasks([tk])
        for p in eal.list_assets(ROOT + '/Muzik', recursive=False):
            snd = eal.load_asset(p)
            for prop, val in (('compression_quality', 38), ('looping', False)):
                try:
                    snd.set_editor_property(prop, val)
                except Exception as e:
                    unreal.log_warning('AYAZ muzik %s: %s' % (prop, e))
            try:
                snd.set_editor_property('loading_behavior', unreal.SoundWaveLoadingBehavior.LOAD_ON_DEMAND)
            except Exception as e:
                unreal.log_warning('AYAZ muzik loading: %s' % e)
            eal.save_asset(p, only_if_is_dirty=False)
        unreal.log('AYAZ muzik: %d parca' % len(eal.list_assets(ROOT + '/Muzik', recursive=False)))
    # triplanar world-aligned material: Tex, Size (cm per tile), Tint, Rough
    if eal.does_asset_exist(ROOT + '/M_WTex'):
        eal.delete_asset(ROOT + '/M_WTex')
    w = at.create_asset('M_WTex', ROOT, unreal.Material, unreal.MaterialFactoryNew())
    E = lambda cls, x, y: mel.create_material_expression(w, cls, x, y)
    wp = E(unreal.MaterialExpressionWorldPosition, -1400, 0)
    size = E(unreal.MaterialExpressionScalarParameter, -1400, 200)
    size.set_editor_property('parameter_name', 'Size'); size.set_editor_property('default_value', 300.0)
    div = E(unreal.MaterialExpressionDivide, -1200, 0)
    mel.connect_material_expressions(wp, '', div, 'A'); mel.connect_material_expressions(size, '', div, 'B')
    def mask(r, g, b, y):
        k = E(unreal.MaterialExpressionComponentMask, -1000, y)
        k.set_editor_property('r', r); k.set_editor_property('g', g); k.set_editor_property('b', b); k.set_editor_property('a', False)
        mel.connect_material_expressions(div, '', k, '')
        return k
    def samp(uv, y):
        t = E(unreal.MaterialExpressionTextureSampleParameter2D, -800, y)
        t.set_editor_property('parameter_name', 'Tex')
        t.set_editor_property('texture', eal.load_asset(TX + '/T_concrete'))
        mel.connect_material_expressions(uv, '', t, 'UVs')
        return t
    sxy = samp(mask(True, True, False, -300), -300)
    sxz = samp(mask(True, False, True, 0), 0)
    syz = samp(mask(False, True, True, 300), 300)
    nrm = E(unreal.MaterialExpressionVertexNormalWS, -1000, 600)
    ab = E(unreal.MaterialExpressionAbs, -800, 600)
    mel.connect_material_expressions(nrm, '', ab, '')
    def nm(r, g, b, y):
        k = E(unreal.MaterialExpressionComponentMask, -600, y)
        k.set_editor_property('r', r); k.set_editor_property('g', g); k.set_editor_property('b', b); k.set_editor_property('a', False)
        mel.connect_material_expressions(ab, '', k, '')
        return k
    def mul(a, b, y, pa='RGB'):
        m2 = E(unreal.MaterialExpressionMultiply, -400, y)
        mel.connect_material_expressions(a, pa, m2, 'A'); mel.connect_material_expressions(b, '', m2, 'B')
        return m2
    c1 = mul(sxy, nm(False, False, True, 500), -300)
    c2 = mul(sxz, nm(False, True, False, 700), 0)
    c3 = mul(syz, nm(True, False, False, 900), 300)
    a1 = E(unreal.MaterialExpressionAdd, -250, 0)
    mel.connect_material_expressions(c1, '', a1, 'A'); mel.connect_material_expressions(c2, '', a1, 'B')
    a2 = E(unreal.MaterialExpressionAdd, -150, 100)
    mel.connect_material_expressions(a1, '', a2, 'A'); mel.connect_material_expressions(c3, '', a2, 'B')
    tint = E(unreal.MaterialExpressionVectorParameter, -250, 300)
    tint.set_editor_property('parameter_name', 'Color'); tint.set_editor_property('default_value', unreal.LinearColor(1, 1, 1, 1))
    fin = E(unreal.MaterialExpressionMultiply, -80, 100)
    mel.connect_material_expressions(a2, '', fin, 'A'); mel.connect_material_expressions(tint, '', fin, 'B')
    mel.connect_material_property(fin, '', unreal.MaterialProperty.MP_BASE_COLOR)
    # gece: dokunun alfa kanalındaki pencereler sıcak ışıkla yanar (Glow parametresi, varsayılan 0)
    e1 = mul(sxy, nm(False, False, True, 1100), 1100, 'A')
    e2 = mul(sxz, nm(False, True, False, 1300), 1300, 'A')
    e3 = mul(syz, nm(True, False, False, 1500), 1500, 'A')
    ea = E(unreal.MaterialExpressionAdd, -250, 1200)
    mel.connect_material_expressions(e1, '', ea, 'A'); mel.connect_material_expressions(e2, '', ea, 'B')
    eb = E(unreal.MaterialExpressionAdd, -200, 1300)
    mel.connect_material_expressions(ea, '', eb, 'A'); mel.connect_material_expressions(e3, '', eb, 'B')
    glow = E(unreal.MaterialExpressionScalarParameter, -250, 1450)
    glow.set_editor_property('parameter_name', 'Glow'); glow.set_editor_property('default_value', 0.0)
    sicak = E(unreal.MaterialExpressionConstant3Vector, -250, 1550)
    sicak.set_editor_property('constant', unreal.LinearColor(1.0, 0.72, 0.38, 1))
    em1 = E(unreal.MaterialExpressionMultiply, -120, 1300)
    mel.connect_material_expressions(eb, '', em1, 'A'); mel.connect_material_expressions(glow, '', em1, 'B')
    em2 = E(unreal.MaterialExpressionMultiply, -60, 1400)
    mel.connect_material_expressions(em1, '', em2, 'A'); mel.connect_material_expressions(sicak, '', em2, 'B')
    mel.connect_material_property(em2, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    rg = E(unreal.MaterialExpressionScalarParameter, -250, 450)
    rg.set_editor_property('parameter_name', 'Rough'); rg.set_editor_property('default_value', 0.8)
    mel.connect_material_property(rg, '', unreal.MaterialProperty.MP_ROUGHNESS)
    for flag in ('used_with_skeletal_mesh', 'used_with_instanced_static_meshes'):
        w.set_editor_property(flag, True)
    mel.recompile_material(w)
    eal.save_asset(w.get_path_name(), only_if_is_dirty=False)
    unreal.log('AYAZ wtex material ok')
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

# ---------------------------------------------------------------- gerçek araçlar (Sketchfab CC-BY, markasız): Tools/Art/Araba/*.glb → /Game/Gen/Araba/SM_araba_*
try:
    AR = os.path.join(ART, 'Araba')
    if os.path.isdir(AR):
        for f in sorted(os.listdir(AR)):
            if not f.endswith('.glb'):
                continue
            ad = os.path.splitext(f)[0]
            hedef = ROOT + '/Araba/' + ad
            tk = unreal.AssetImportTask()
            tk.set_editor_property('filename', os.path.join(AR, f)); tk.set_editor_property('destination_path', hedef)
            tk.set_editor_property('automated', True); tk.set_editor_property('save', True); tk.set_editor_property('replace_existing', True)
            at.import_asset_tasks([tk])
            sms = [p for p in eal.list_assets(hedef, recursive=True) if isinstance(eal.load_asset(p), unreal.StaticMesh)]
            unreal.log('AYAZ araba %s: %s' % (ad, sms))
            if sms:
                yeni = ROOT + '/Araba/SM_' + ad
                if sms[0].split('.')[0] != yeni:
                    eal.rename_asset(sms[0].split('.')[0], yeni)
                sm = eal.load_asset(yeni)
                if sm:
                    b = sm.get_bounds()
                    unreal.log('AYAZ araba %s yuva %d yari %s' % (ad, len(sm.get_editor_property('static_materials')), b.box_extent))
                    eal.save_asset(sm.get_path_name(), only_if_is_dirty=False)
except Exception as e:
    unreal.log_error('AYAZ araba failed: %s' % e)

# ---------------------------------------------------------------- telsiz (Kervan Yolu'ndan birebir, Emre'nin kendi sesi): Tools/Art/Telsiz/wav → /Game/Gen/Telsiz
try:
    TZ = os.path.join(ART, 'Telsiz', 'wav')
    if os.path.isdir(TZ):
        for f in sorted(os.listdir(TZ)):
            if not f.endswith('.wav'):
                continue
            tk = unreal.AssetImportTask()
            tk.set_editor_property('filename', os.path.join(TZ, f)); tk.set_editor_property('destination_path', ROOT + '/Telsiz')
            tk.set_editor_property('destination_name', os.path.splitext(f)[0])
            tk.set_editor_property('automated', True); tk.set_editor_property('save', True); tk.set_editor_property('replace_existing', True)
            at.import_asset_tasks([tk])
        unreal.log('AYAZ telsiz: %d anons' % len(eal.list_assets(ROOT + '/Telsiz', recursive=False)))
except Exception as e:
    unreal.log_error('AYAZ telsiz failed: %s' % e)

# ---------------------------------------------------------------- efekt kayıtları (ses kuralı G127; kaynaklar Tools/Art/Ses/LISANSLAR-SES.md): Tools/Art/Ses/*.wav → /Game/Gen/Ses/Ses_*
try:
    SS = os.path.join(ART, 'Ses')
    if os.path.isdir(SS):
        for f in sorted(os.listdir(SS)):
            if not f.endswith('.wav'):
                continue
            tk = unreal.AssetImportTask()
            tk.set_editor_property('filename', os.path.join(SS, f)); tk.set_editor_property('destination_path', ROOT + '/Ses')
            tk.set_editor_property('destination_name', 'Ses_' + os.path.splitext(f)[0])
            tk.set_editor_property('automated', True); tk.set_editor_property('save', True); tk.set_editor_property('replace_existing', True)
            at.import_asset_tasks([tk])
        unreal.log('AYAZ ses: %d kayit' % len(eal.list_assets(ROOT + '/Ses', recursive=False)))
except Exception as e:
    unreal.log_error('AYAZ ses failed: %s' % e)

# ---------------------------------------------------------------- doğa (Poly Haven CC0): ağaç, çalı, ot, kaya
# Unreal'ın nimetleri: gerçek taranmış modeller, Mac'te Nanite (milyonlarca üçgen), telefonda otomatik sadeleştirilmiş yedek örgü
try:
    DG = ROOT + '/Doga'
    DART = os.path.join(ART, 'Doga')
    mel = unreal.MaterialEditingLibrary

    def ana(ad, maskeli):
        yol = DG + '/' + ad
        if eal.does_asset_exist(yol):
            eal.delete_asset(yol)
        m = at.create_asset(ad, DG, unreal.Material, unreal.MaterialFactoryNew())
        E = lambda cls, x, y: mel.create_material_expression(m, cls, x, y)
        d = E(unreal.MaterialExpressionTextureSampleParameter2D, -600, 0)
        d.set_editor_property('parameter_name', 'Diff')
        t = E(unreal.MaterialExpressionVectorParameter, -600, 250)
        t.set_editor_property('parameter_name', 'Tint'); t.set_editor_property('default_value', unreal.LinearColor(1, 1, 1, 1))
        mu = E(unreal.MaterialExpressionMultiply, -300, 100)
        mel.connect_material_expressions(d, 'RGB', mu, 'A'); mel.connect_material_expressions(t, '', mu, 'B')
        mel.connect_material_property(mu, '', unreal.MaterialProperty.MP_BASE_COLOR)
        r = E(unreal.MaterialExpressionScalarParameter, -300, 350)
        r.set_editor_property('parameter_name', 'Rough'); r.set_editor_property('default_value', 0.85)
        mel.connect_material_property(r, '', unreal.MaterialProperty.MP_ROUGHNESS)
        n = E(unreal.MaterialExpressionTextureSampleParameter2D, -600, 500)
        n.set_editor_property('parameter_name', 'Nor')
        n.set_editor_property('sampler_type', unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        n.set_editor_property('texture', eal.load_asset('/Engine/EngineMaterials/DefaultNormal'))
        mel.connect_material_property(n, 'RGB', unreal.MaterialProperty.MP_NORMAL)
        if maskeli:
            a = E(unreal.MaterialExpressionTextureSampleParameter2D, -600, 750)
            a.set_editor_property('parameter_name', 'Alpha')
            a.set_editor_property('texture', eal.load_asset('/Engine/EngineResources/WhiteSquareTexture'))
            mel.connect_material_property(a, 'R', unreal.MaterialProperty.MP_OPACITY_MASK)
            # yaprağın geçirdiği ışık: gölgedeki ağaç siyaha dönmesin. Varsayılan 0, yalnız Agac.cpp gündüz açar
            g = E(unreal.MaterialExpressionScalarParameter, -600, 950)
            g.set_editor_property('parameter_name', 'Gecir'); g.set_editor_property('default_value', 0.0)
            ge = E(unreal.MaterialExpressionMultiply, -300, 900)
            mel.connect_material_expressions(mu, '', ge, 'A'); mel.connect_material_expressions(g, '', ge, 'B')
            mel.connect_material_property(ge, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
            m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED)
            m.set_editor_property('two_sided', True)
            m.set_editor_property('opacity_mask_clip_value', 0.4)
        for flag in ('used_with_instanced_static_meshes', 'used_with_nanite'):
            try:
                m.set_editor_property(flag, True)
            except Exception as e:
                unreal.log_warning('AYAZ doga flag %s: %s' % (flag, e))
        mel.recompile_material(m)
        eal.save_asset(m.get_path_name(), only_if_is_dirty=False)
        return m

    def doku(dosya, normal=False):
        ad = 'T_' + os.path.splitext(os.path.basename(dosya))[0]
        tk = unreal.AssetImportTask()
        tk.set_editor_property('filename', dosya); tk.set_editor_property('destination_path', DG + '/Tex')
        tk.set_editor_property('destination_name', ad)
        tk.set_editor_property('automated', True); tk.set_editor_property('save', True); tk.set_editor_property('replace_existing', True)
        at.import_asset_tasks([tk])
        tx = eal.load_asset(DG + '/Tex/' + ad)
        if tx and normal:
            tx.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP)
            tx.set_editor_property('srgb', False)
            eal.save_asset(tx.get_path_name(), only_if_is_dirty=False)
        if tx and '_alpha_' in dosya:
            tx.set_editor_property('srgb', False)
            tx.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_GRAYSCALE)
            eal.save_asset(tx.get_path_name(), only_if_is_dirty=False)
        return tx

    M_OPAK = ana('M_Doga', False)
    M_YAP = ana('M_DogaYaprak', True)
    YEDEK = {'island_tree_02': 4.0, 'boulder_01': 3.0, 'grass_medium_01': 0.6, 'nettle_plant': 3.0}
    YAPRAKLI = ('island_tree_02', 'shrub_02', 'shrub_04', 'weed_plant_02')
    for a in sorted(os.listdir(DART)):
        klasor = os.path.join(DART, a)
        fbx = os.path.join(klasor, a + '.fbx')
        if not os.path.isfile(fbx):
            continue
        ui = unreal.FbxImportUI()
        ui.set_editor_property('import_mesh', True); ui.set_editor_property('import_as_skeletal', False)
        ui.set_editor_property('mesh_type_to_import', unreal.FBXImportType.FBXIT_STATIC_MESH)
        ui.set_editor_property('import_materials', False); ui.set_editor_property('import_textures', False)
        sd = ui.get_editor_property('static_mesh_import_data')
        sd.set_editor_property('combine_meshes', True)
        try:
            sd.set_editor_property('build_nanite', True)
        except Exception:
            pass
        t = unreal.AssetImportTask()
        t.set_editor_property('filename', fbx); t.set_editor_property('destination_path', DG)
        t.set_editor_property('destination_name', 'SM_' + a)
        t.set_editor_property('automated', True); t.set_editor_property('save', True); t.set_editor_property('replace_existing', True)
        t.set_editor_property('options', ui)
        at.import_asset_tasks([t])
        sm = eal.load_asset(DG + '/SM_' + a)
        if not sm:
            unreal.log_warning('AYAZ doga: %s aktarılamadı' % a)
            continue
        dosyalar = os.listdir(klasor)
        def bul(*parca):
            for f in dosyalar:
                if all(p in f for p in parca):
                    return os.path.join(klasor, f)
            return None
        slots = sm.get_editor_property('static_materials')
        for i, sl in enumerate(slots):
            sn = str(sl.get_editor_property('material_slot_name')).lower()
            if 'lea' in sn or 'foli' in sn:
                kok = 'leaves'
            elif 'branch' in sn or 'twig' in sn:
                kok = 'branches'
            else:
                kok = None
            dif = (bul(kok, '_diff_') if kok else None) or bul(a + '_diff_')
            alf = (bul(kok, '_alpha_') if kok else None) or (bul(a + '_alpha_') if kok is None else None)
            nor = (bul(kok, '_nor_gl_') if kok else None) or bul(a + '_nor_gl_')
            maskeli = alf is not None or kok == 'branches'
            mi = at.create_asset('MI_%s_%d' % (a, i), DG, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
            mel.set_material_instance_parent(mi, M_YAP if maskeli else M_OPAK)
            if dif:
                mel.set_material_instance_texture_parameter_value(mi, 'Diff', doku(dif))
            if alf:
                mel.set_material_instance_texture_parameter_value(mi, 'Alpha', doku(alf))
            if nor and nor.endswith('.png'):
                mel.set_material_instance_texture_parameter_value(mi, 'Nor', doku(nor, True))
            eal.save_asset(mi.get_path_name(), only_if_is_dirty=False)
            sm.set_material(i, mi)
            unreal.log('AYAZ doga malzeme: %s[%d] %s maskeli=%s dif=%s alf=%s' % (a, i, sn, maskeli, dif and os.path.basename(dif), alf and os.path.basename(alf)))
        # Nanite (Mac) + telefonda sadeleştirilmiş yedek örgü
        try:
            ns = sm.get_editor_property('nanite_settings')
            ns.set_editor_property('enabled', True)
            ns.set_editor_property('fallback_percent_triangles', YEDEK.get(a, 6.0) / 100.0)
            # yaprak kartları: Nanite uzakta alanı korusun (yoksa yapraklar incelip kaybolur, ağaç çıplak görünür)
            if a in YAPRAKLI:
                try:
                    ns.set_editor_property('shape_preservation', unreal.NaniteShapePreservation.PRESERVE_AREA)
                    unreal.log('AYAZ doga alan koruma: %s shape_preservation' % a)
                except Exception:
                    try:
                        ns.set_editor_property('preserve_area', True)
                        unreal.log('AYAZ doga alan koruma: %s preserve_area' % a)
                    except Exception as e2:
                        unreal.log_warning('AYAZ doga alan koruma yok %s: %s' % (a, e2))
            sm.set_editor_property('nanite_settings', ns)
        except Exception as e:
            unreal.log_warning('AYAZ doga nanite %s: %s' % (a, e))
        eal.save_asset(sm.get_path_name(), only_if_is_dirty=False)
        b = sm.get_bounds()
        unreal.log('AYAZ doga: %s slotlar %s merkez %s yari %s' % (a, [str(x.get_editor_property('material_slot_name')) for x in slots], b.origin, b.box_extent))
except Exception as e:
    unreal.log_error('AYAZ doga failed: %s' % e)

# ---------------------------------------------------------------- Ayaz: Mixamo karakterleri ve hareketleri (Adobe Mixamo, oyunlarda ücretsiz kullanım)
MX = ROOT + '/Mixamo'
try:
    mxd = os.path.join(ART, 'Mixamo')
    if os.path.isdir(mxd):
        def mximp(dosya, ad, iskelet=None, mesh=True):
            ui = unreal.FbxImportUI()
            ui.set_editor_property('import_mesh', mesh)
            ui.set_editor_property('import_as_skeletal', True)
            ui.set_editor_property('mesh_type_to_import', unreal.FBXImportType.FBXIT_SKELETAL_MESH if mesh else unreal.FBXImportType.FBXIT_ANIMATION)
            ui.set_editor_property('import_animations', not mesh)
            ui.set_editor_property('import_materials', mesh)
            ui.set_editor_property('import_textures', mesh)
            ui.set_editor_property('create_physics_asset', False)
            if iskelet:
                ui.set_editor_property('skeleton', iskelet)
            t = unreal.AssetImportTask()
            t.set_editor_property('filename', os.path.join(mxd, dosya))
            t.set_editor_property('destination_path', MX)
            t.set_editor_property('destination_name', ad)
            t.set_editor_property('automated', True)
            t.set_editor_property('save', True)
            t.set_editor_property('replace_existing', True)
            t.set_editor_property('options', ui)
            at.import_asset_tasks([t])
            out = list(t.get_editor_property('imported_object_paths') or [])
            unreal.log('AYAZ mixamo %s -> %s' % (dosya, out[:4]))
            return out
        mximp('SK_MX_Leonard.fbx', 'SK_MX_Leonard')
        mxsk = None
        for p2 in eal.list_assets(MX, recursive=False):
            a2 = eal.load_asset(p2)
            if isinstance(a2, unreal.Skeleton):
                mxsk = a2
        unreal.log('AYAZ mixamo iskelet %s' % (mxsk.get_path_name() if mxsk else None))
        if mxsk:
            for f in sorted(os.listdir(mxd)):
                ad = os.path.splitext(f)[0]
                if not f.lower().endswith('.fbx') or ad == 'SK_MX_Leonard':
                    continue
                try:
                    mximp(f, ad, mxsk, mesh=ad.startswith('SK_'))
                except Exception as e:
                    unreal.log_error('AYAZ mixamo %s: %s' % (f, e))
        # iskelet, malzeme ve dokular içe aktarmanın döndürdüğü listede yok; kaydedilmezse pakete girmez (pişirmede "Skeleton == nullptr")
        try:
            unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
        except Exception as e:
            unreal.log_warning('AYAZ mixamo kirli kayit: %s' % e)
        eal.save_directory(MX, only_if_is_dirty=False, recursive=True)
        unreal.log('AYAZ mixamo varliklar: %s' % [x.split('/')[-1] for x in eal.list_assets(MX, recursive=False)][:60])
except Exception as e:
    unreal.log_error('AYAZ mixamo failed: %s' % e)

try:
    unreal.SystemLibrary.quit_editor()
except Exception:
    pass
