# Kervan Yolu · türbin kule segmenti (yatık, dorse üstünde), eyerleri ve kayışları. Kendi çizimimiz, markasız.
# Çalıştırma: python3 kule_doku.py <Klasik www/fonts> <çıktı klasörü>, sonra blender -b -P kule.py -- <çıktı klasörü>
# Kaynak: Klasik www/index.html `kule` grubu (KL 22, R0 2,08, R1 2,3) ve js/tir.js kuleOrtu. Çatı three.js: x sağ, y yukarı, z geri (ön −z).
# Üç dosyanın kökeni Klasik'teki kule grubunun kökenidir: segmentin ortası, ekseni; dorse çatısında yeri (0, 3,93, 10,6).
#   kule_segment : gövde (önde Ø4,6, arkada Ø4,16 m), iç cidar, iki flanş, iki mavi branda ("DİKKAT · KIRILIR")
#   kule_eyer    : z ±7,5'te iki sarı eyer (yükle birlikte kalkar)
#   kule_kayis   : z −7,5/−2,5/2,5/7,5'te dört turuncu kayış ve gergi (yalnız bağlanınca görünür)
import bpy, math, os, sys
CIK = sys.argv[sys.argv.index('--') + 1]
KL, R0, R1 = 22., 2.08, 2.3
TAU = math.tau
bpy.ops.wm.read_factory_settings(use_empty=True)

def hx(s):
    c = [int(s[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    return tuple(((v + .055) / 1.055) ** 2.4 if v > .04045 else v / 12.92 for v in c)
def mat(ad, renk, purz, metal=0., resim=None, isima=None):
    m = bpy.data.materials.new(ad); m.use_nodes = True; m.use_backface_culling = True
    b = m.node_tree.nodes.get('Principled BSDF')
    b.inputs['Base Color'].default_value = (*hx(renk), 1); b.inputs['Roughness'].default_value = purz; b.inputs['Metallic'].default_value = metal
    if isima: b.inputs['Emission Color'].default_value = (*hx(isima), 1); b.inputs['Emission Strength'].default_value = 1.
    if resim:
        t = m.node_tree.nodes.new('ShaderNodeTexImage'); t.image = resim
        m.node_tree.links.new(t.outputs['Color'], b.inputs['Base Color'])
    return m

def doku(ad):
    r = bpy.data.images.load(os.path.join(CIK, ad + '.png')); r.pack(); return r

def obj(ad, verts, faces, m, uv=None, yumusak=False):
    """verts three çatısında; faces dışa bakan sıra (three ile aynı el)"""
    me = bpy.data.meshes.new(ad); me.from_pydata([(x, -z, y) for x, y, z in verts], [], faces); me.materials.append(m)
    k = me.uv_layers.new(name='UVMap')   # her parçada aynı adla: yoksa birleştirmede dokulu parçaların koordinatı kaybolur
    for l in me.loops: k.data[l.index].uv = uv[l.vertex_index] if uv else (0, 0)
    for p in me.polygons: p.use_smooth = yumusak
    o = bpy.data.objects.new(ad, me); bpy.context.scene.collection.objects.link(o); return o
def boru(ad, onR, arkaR, m, seg=96, ic=False):
    v = []
    for z, r in ((-KL / 2, onR), (KL / 2, arkaR)):
        v += [(r * math.cos(k / seg * TAU), r * math.sin(k / seg * TAU), z) for k in range(seg)]
    f = [(k, (k + 1) % seg, seg + (k + 1) % seg, seg + k) for k in range(seg)]
    return obj(ad, v, [q[::-1] for q in f] if ic else f, m, yumusak=True)
def halka(ad, r0, r1, z, yon, m, seg=96, iki=True):
    """düz halka (r0=0: daire); yon +1: arkaya (+z) bakar, −1: öne. UV Klasik gibi dış yarıçapa göre düzlem; yazı bakılan yönden düz okunur"""
    v, uv = [], []
    for r in ((r0, r1) if r0 > 0 else (r1,)):
        for k in range(seg):
            c, s = math.cos(k / seg * TAU), math.sin(k / seg * TAU)
            v.append((yon * r * c, r * s, z)); uv.append((.5 + r / r1 * c / 2, .5 + r / r1 * s / 2))
    if r0 > 0: f = [(k, seg + k, seg + (k + 1) % seg, (k + 1) % seg) for k in range(seg)]
    else: f = [tuple(range(seg))]
    obj(ad, v, f, m, uv)
    if iki: obj(ad, [(x, y, z - yon * .004) for x, y, z in v], [q[::-1] for q in f], m, uv)   # arka yüz (Klasik DoubleSide)
def simit(ad, R, r, z, m, seg=96, k2=10, yay=TAU):
    kapali = yay >= TAU - 1e-6; n = seg if kapali else seg + 1; v = []
    for i in range(n):
        a = i / seg * yay
        for j in range(k2):
            b = j / k2 * TAU; q = R + r * math.cos(b); v.append((q * math.cos(a), q * math.sin(a), z + r * math.sin(b)))
    f = [(i * k2 + j, ((i + 1) % n) * k2 + j, ((i + 1) % n) * k2 + (j + 1) % k2, i * k2 + (j + 1) % k2) for i in range(seg) for j in range(k2)]
    obj(ad, v, f, m, yumusak=True)
def kutu(ad, w, h, d, x, y, z, m, rz=0., pah=.015):
    bpy.ops.mesh.primitive_cube_add(size=1); o = bpy.context.active_object; o.name = ad
    o.scale = (w, d, h); bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    b = o.modifiers.new('p', 'BEVEL'); b.width = min(pah, min(w, h, d) * .3); b.segments = 2; b.limit_method = 'NONE'; bpy.ops.object.modifier_apply(modifier='p')
    o.rotation_euler = (0, -rz, 0); o.location = (x, -z, y); bpy.ops.object.transform_apply(location=True, rotation=True, scale=False)
    o.data.materials.append(m); return o
def yaz(ad):
    ob = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    bpy.ops.object.select_all(action='DESELECT')
    for o in ob: o.select_set(True)
    bpy.context.view_layer.objects.active = ob[0]
    if len(ob) > 1: bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active; o.name = o.data.name = ad
    xs = [(v.co.x, v.co.z, -v.co.y) for v in o.data.vertices]
    print('BOY', ad, 'min', [round(min(c[i] for c in xs), 3) for i in range(3)], 'max', [round(max(c[i] for c in xs), 3) for i in range(3)], 'ucgen', sum(len(p.vertices) - 2 for p in o.data.polygons), 'malzeme', len(o.data.materials))
    bpy.ops.export_scene.gltf(filepath=os.path.join(CIK, ad + '.glb'), export_format='GLB', use_selection=True, export_apply=True, export_yup=True)
    bpy.data.objects.remove(o)

DIS = mat('kuleBoya', '#dde0dc', .42); IC = mat('kuleIc', '#8c918f', .75); LIP = mat('kuleFlansKenar', '#c3c8c8', .3, .5)
FL = mat('kuleFlans', '#ffffff', .45, .5, doku('kule_flans')); BR = mat('kuleBranda', '#ffffff', .8, 0., doku('kule_branda'))
boru('govde', R1, R0, DIS); boru('ic', R1 - .06, R0 - .06, IC, ic=True)
# Klasik'te flanş ve branda yarıçapları uçlara ters dağıtılmış (arkada R1, önde R0). Emre'nin kararı (25 Aralık 2026): burada düzeltildi,
# her flanş kendi ucunun çapında.
for yon, r in ((1, R0), (-1, R1)):
    halka('flans', r - .42, r + .08, yon * KL / 2, yon, FL); simit('kenar', r + .02, .09, yon * KL / 2, LIP)
    halka('branda', 0, r - .42, yon * (KL / 2 - .25), yon, BR)
yaz('kule_segment')

EY = mat('kuleEyer', '#e6b21c', .55); KOYU = mat('kuleKoyu', '#1c1e20', .7)
for z in (-7.5, 7.5):
    r = R1 if z < 0 else R0
    kutu('eyer', 3.4, .5, 1.2, 0, -r - .05, z, EY); kutu('yastik', 3.2, .12, 1.25, 0, -r + .2, z, KOYU)
    for s in (-1, 1): kutu('yanak', .9, 1.3, 1.2, s * 1.35, -r + .55, z, EY, rz=s * .55)
yaz('kule_eyer')

KY = mat('kuleKayis', '#ff8c1a', .6, isima='#331400')  # Klasik stM: emissive 0x331400
for z in (-7.5, -2.5, 2.5, 7.5):
    r = (R0 + R1) / 2 + .06 + (.05 if z < 0 else -.02)
    simit('kayis', r, .035, z, KY, seg=64, k2=6, yay=math.pi)
    for s in (-1, 1): kutu('kayis', .12, .05, .06, s * r, -.02, z, KY, pah=.004); kutu('kayis', .05, 1.7, .06, s * (r + .02), -.85, z, KY, pah=.004)
    kutu('gergi', .18, .28, .12, r * .7, r * .7, z, KOYU, rz=-.78)
yaz('kule_kayis')
print('BITTI')
