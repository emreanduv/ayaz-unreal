"""Saha işçisi (Kervan Yolu): Quaternius'un CC0 insan modeline (Superhero_Male_FullBody.fbx) kendi modellediğimiz iş elbisesi, reflektörlü yelek,
bot, eldiven ve baret. Aynı iskelet: UAL hareketleri olduğu gibi oynar. Yazı ve marka yok; renkleri oyun verir (malzeme yuvası adları).
Kullanım: Blender -b --factory-startup -P Tools/isci_kiyafet.py -- [onizleme.png]   → Tools/Art/Isci.fbx"""
import bpy, bmesh, os, sys, math
from mathutils import Vector
ART = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Art')
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=os.path.join(ART, 'Superhero_Male_FullBody.fbx'))
arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
arm.animation_data_clear()
govde = bpy.data.objects['SuperHero_Male']
RENK = {'Ten': (.55, .36, .26), 'Goz': (.02, .02, .02), 'Is': (.024, .042, .09), 'Yelek': (.68, .88, .01), 'Reflektor': (.75, .78, .78), 'Bot': (.03, .02, .015), 'Eldiven': (.35, .2, .06), 'Baret': (.9, .9, .87)}
MT = {}
for ad, r in RENK.items():
    m = bpy.data.materials.new(ad); m.diffuse_color = (*r, 1); m.use_nodes = True
    b = m.node_tree.nodes.get('Principled BSDF'); b.inputs['Base Color'].default_value = (*r, 1); b.inputs['Roughness'].default_value = .7; MT[ad] = m
W = govde.matrix_world.copy()


def kopya(ad, mat):
    o = govde.copy(); o.data = govde.data.copy(); o.name = ad; bpy.context.collection.objects.link(o)
    o.data.materials.clear(); [o.data.materials.append(MT[m]) for m in mat]
    for p in o.data.polygons: p.material_index = 0
    return o


def isle(o, sinir, pay, yumusat=0, serit=None, ek=None, duz=0):
    """sinir: f(p) listesi, hepsi > 0 olan yer kalır; pay(kemik, p) → dışa kaydırma (m); serit: g(p) > 0 olan yer 2. malzeme.
    Kesimler f = 0 eğrisi boyunca yapılır, kenar tırtıklı kalmaz. ek(kemik) → yalnız bu kemiklerin yüzleri"""
    g = {x.index: x.name for x in o.vertex_groups}; bm = bmesh.new(); bm.from_mesh(o.data); bm.transform(W)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.0004); d = bm.verts.layers.deform.verify()
    kem = lambda v: g[max(v[d].items(), key=lambda t: t[1])[0]] if len(v[d]) else ''
    for _ in range(yumusat): bmesh.ops.smooth_vert(bm, verts=bm.verts, factor=.5, use_axis_x=True, use_axis_y=True, use_axis_z=True)
    for f in sinir + (serit or []):
        yeni = []
        for e in list(bm.edges):
            a, b = f(e.verts[0].co), f(e.verts[1].co)
            if a * b < 0 and min(abs(a), abs(b)) > 1e-5: yeni.append(bmesh.utils.edge_split(e, e.verts[0], a / (a - b))[1])
        ke = set(yeni) | {v for v in bm.verts if abs(f(v.co)) < 1e-4}
        for y in list(bm.faces):
            t = [v for v in y.verts if v in ke]
            if len(t) == 2 and not bm.edges.get(t):
                try: bmesh.utils.face_split(y, t[0], t[1])
                except ValueError: pass
    K = {v: kem(v) for v in bm.verts}; bm.normal_update(); N = {v: v.normal.copy() for v in bm.verts}; sil = []
    for v, n in N.items():   # etek ve paça düz iner: orada yalnız yana açılır
        if v.co.z < duz and abs(v.co.x) < .25: n.z *= .15; n.normalize()
    for y in bm.faces:
        c = y.calc_center_median()
        if any(f(c) <= 0 for f in sinir) or (ek and not any(ek(K[v]) for v in y.verts)): sil.append(y)
        y.material_index = 1 if serit and any(h(c) > 0 for h in SERIT) else 0
    ko = {v: v.co + N[v] * pay(K[v], v.co) for v in bm.verts}
    for v, c in ko.items(): v.co = c
    bmesh.ops.delete(bm, geom=sil, context='FACES')
    ke = [e for e in bm.edges if e.is_boundary]   # kenar kalınlığı: açık kenar içeri kıvrılır, kâğıt gibi durmaz
    if ke and yumusat:
        nv = {v: N[v] for e in ke for v in e.verts}; yr = {v: v.co.copy() for v in nv}
        for v in [v for v in bmesh.ops.extrude_edge_only(bm, edges=ke)['geom'] if isinstance(v, bmesh.types.BMVert)]:
            v.co -= nv[min(yr, key=lambda t: (yr[t] - v.co).length_squared)] * .014
    for y in bm.faces: y.smooth = True
    bm.transform(W.inverted()); bm.to_mesh(o.data); bm.free(); o.data.update()


EL = ('hand', 'index', 'middle', 'ring', 'pinky', 'thumb'); el = lambda k: k.startswith(EL)
boyun = lambda p, r: math.hypot(p.x, (p.y + .035) * 1.0) - r   # boyun deliği
kafa = kopya('Kafa', ['Ten']); isle(kafa, [lambda p: p.z - 1.44, lambda p: .15 - abs(p.x)], lambda k, p: 0)
eld = kopya('Eldiven', ['Eldiven']); isle(eld, [lambda p: abs(p.x) - .645], lambda k, p: .004)


def kirisik(p, x):   # kumaş kırışığı: ekleme yakın yerde belirgin
    return .0045 * math.sin(x * 118 + 2.1 * math.sin(p.y * 31 + p.x * 17)) + .002 * math.sin(x * 61 + p.y * 44)


def elbise_pay(k, p):
    if k.startswith(('calf', 'thigh', 'pelvis')) and p.z < .95:
        t = p.z; b = .030 if t < .2 else .036 if t < .45 else .024 if t < .7 else .016
        dz = max(0, 1 - abs(t - .52) / .16) + max(0, 1 - abs(t - .2) / .14); return b + kirisik(p, t) * (.35 + dz)
    if k.startswith(('lowerarm', 'upperarm')):
        a = abs(p.x); dz = max(0, 1 - abs(a - .46) / .12) + max(0, 1 - abs(a - .64) / .1); return (.012 if a < .3 else .017 if a < .62 else .013) + kirisik(p, a) * (.25 + .8 * dz)
    return .012


elb = kopya('Elbise', ['Is']); isle(elb, [lambda p: p.z - .115, lambda p: .672 - abs(p.x), lambda p: 1.545 - p.z, lambda p: max(boyun(p, .083), 1.42 - p.z)], elbise_pay, 9, duz=.35)
bot = kopya('Bot', ['Bot']); isle(bot, [lambda p: .23 - p.z, lambda p: p.z - .075], lambda k, p: .014, 3)
# bot burnu ve tabanı: ayağın dışbükey kabuğu (parmaklar belli olmaz), ağırlıklar en yakın ayak köşesinden
from mathutils.kdtree import KDTree
kt = KDTree(len(govde.data.vertices)); [kt.insert(W @ v.co, v.index) for v in govde.data.vertices]; kt.balance(); burun = []
for yan in (-1, 1):
    bm = bmesh.new(); q = [W @ v.co for v in govde.data.vertices]; q = [c for c in q if c.z < .10 and c.x * yan > 0]; ox = sum(c.x for c in q) / len(q)
    for c in q:
        for z in (c.z + .012, 0.0): bm.verts.new((ox + (c.x - ox) * 1.10 + (.004 if c.x > ox else -.004), c.y * 1.0 + (.014 if c.y > 0 else -.010), z if z == 0 or c.y < .02 else max(z, .062)))
    h = bmesh.ops.convex_hull(bm, input=bm.verts); bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bmesh.ops.dissolve_limit(bm, angle_limit=math.radians(4), verts=bm.verts, edges=bm.edges)
    bmesh.ops.bevel(bm, geom=[e for e in bm.edges if len(e.link_faces) == 2 and e.calc_face_angle() > .7 and max(v.co.z for v in e.verts) > .03], offset=.012, segments=2, affect='EDGES', profile=.5)
    bmesh.ops.triangulate(bm, faces=bm.faces); bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    for f in bm.faces: f.smooth = f.normal.z > -.8
    me = bpy.data.meshes.new('Burun'); bm.to_mesh(me); bm.free(); b = bpy.data.objects.new('Burun', me); bpy.context.collection.objects.link(b); me.materials.append(MT['Bot'])
    for v in me.vertices:
        _, k, _ = kt.find(v.co)
        for ge in govde.data.vertices[k].groups:
            n = govde.vertex_groups[ge.group].name; (b.vertex_groups.get(n) or b.vertex_groups.new(name=n)).add([v.index], ge.weight, 'REPLACE')
    me.transform(W.inverted()); b.matrix_world = W; burun.append(b)
S1, S2, H = 1.10, 1.265, .05
kol = lambda p: (.178 if p.z > 1.40 else .178 + (1.40 - p.z) * .9) - abs(p.x)   # kol evi
yaka = lambda p: (abs(p.x) - max(0, min(.098, (p.z - 1.33) * .62)) if p.y > .0 else max(boyun(p, .100), 1.475 - p.z))
SERIT = [lambda p: H / 2 - abs(p.z - S1 - H / 2), lambda p: H / 2 - abs(p.z - S2 - H / 2), lambda p: min(.024 - abs(abs(p.x) - .125), p.z - S2 - H)]
yel = kopya('Yelek', ['Yelek', 'Reflektor'])
isle(yel, [lambda p: p.z - .955, kol, lambda p: 1.56 - p.z, yaka], lambda k, p: .029 + (.004 * math.sin(p.x * 40 + p.y * 23) * max(0, 1 - (p.z - .93) / .25)), 9,
     [lambda p, z=z: p.z - z for z in (S1, S1 + H, S2, S2 + H)] + [lambda p, x=x: abs(p.x) - x for x in (.101, .149)], duz=1.12)
# baret: kabuk, siperlik, tepe kaburgası; baş kemiğine bağlı
hv = [W @ v.co for v in kafa.data.vertices]; hv = [p for p in hv if p.z > 1.66]
xm = max(abs(p.x) for p in hv); y0, y1 = min(p.y for p in hv), max(p.y for p in hv); zt = max(p.z for p in hv); yc = (y0 + y1) / 2
rx, ry, zb = xm + .022, (y1 - y0) / 2 + .024, zt - .085; rz = zt + .032 - zb
bm = bmesh.new(); NU, NV = 32, 10; hal = []
for j in range(NV):
    a = j / NV * math.pi / 2; e = .82; c, s = math.cos(a) ** e, math.sin(a) ** .9
    hal.append([bm.verts.new((rx * c * math.cos(t), yc + ry * c * math.sin(t), zb + rz * s)) for t in [2 * math.pi * i / NU for i in range(NU)]])
tepe = bm.verts.new((0, yc, zb + rz))
for j in range(NV - 1):
    for i in range(NU): bm.faces.new((hal[j][i], hal[j][(i + 1) % NU], hal[j + 1][(i + 1) % NU], hal[j + 1][i]))
for i in range(NU): bm.faces.new((hal[-1][i], hal[-1][(i + 1) % NU], tepe))
dis = []
for i in range(NU):
    t = 2 * math.pi * i / NU; on = max(0, math.sin(t)); g = .010 + .048 * on ** 2   # +Y ön: siperlik
    dis.append(bm.verts.new(((rx + g * .6) * math.cos(t), yc + (ry + g) * math.sin(t), zb - .006 - .012 * on ** 2)))
alt = [bm.verts.new(v.co + Vector((0, 0, -.006))) for v in dis]; ic = [bm.verts.new((v.co.x * .93, yc + (v.co.y - yc) * .93, zb - .006)) for v in hal[0]]
for i in range(NU):
    k = (i + 1) % NU; bm.faces.new((dis[i], dis[k], hal[0][k], hal[0][i])); bm.faces.new((alt[i], alt[k], dis[k], dis[i])); bm.faces.new((ic[i], ic[k], alt[k], alt[i]))
for f in bm.faces: f.smooth = True
kb = []   # tepe kaburgası
for i in range(13):
    a = -1.0 + i / 6 * 1.0; sa, ca = math.sin(a), max(0, math.cos(a)) ** .9; uc = .4 if i in (0, 12) else 1
    kb.append([bm.verts.new((x * uc, yc + (ry * 1.0 + h) * sa, zb + (rz + h) * ca)) for x, h in ((-.017, -.012), (-.013, .007), (.013, .007), (.017, -.012))])
for a, b in zip(kb, kb[1:]):
    for q in range(3): bm.faces.new((a[q], a[q + 1], b[q + 1], b[q]))
bm.faces.new(kb[0]); bm.faces.new(kb[-1][::-1])
bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
bm.transform(W.inverted()); me = bpy.data.meshes.new('Baret'); bm.to_mesh(me); bm.free(); me.materials.append(MT['Baret'])
bar = bpy.data.objects.new('Baret', me); bpy.context.collection.objects.link(bar); bar.matrix_world = W
bar.vertex_groups.new(name='Head').add(range(len(me.vertices)), 1, 'REPLACE')
goz = bpy.data.objects['Eyes']; kas = bpy.data.objects['Eyebrows']
for o in (goz, kas): o.data.materials.clear(); o.data.materials.append(MT['Goz']); [setattr(p, 'material_index', 0) for p in o.data.polygons]
bpy.data.objects.remove(govde)
P = [kafa, eld, elb, bot, yel, bar, goz, kas] + burun
bpy.ops.object.select_all(action='DESELECT')
for o in P: o.select_set(True)
bpy.context.view_layer.objects.active = kafa; bpy.ops.object.join(); o = kafa; o.name = o.data.name = 'Isci'
for m in [m for m in o.modifiers]: o.modifiers.remove(m)
o.parent = arm; md = o.modifiers.new('Armature', 'ARMATURE'); md.object = arm
print('ISCI', len(o.data.vertices), 'kose', len(o.data.polygons), 'yuz', [m.name for m in o.data.materials], 'boy %.3f' % o.dimensions.z)
bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); arm.select_set(True)
bpy.ops.export_scene.fbx(filepath=os.path.join(ART, 'Isci.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', use_armature_deform_only=False,
                         apply_scale_options='FBX_SCALE_ALL')   # kök kemik ölçeği 1 kalsın: UAL hareketleri kökü 1 ölçekle oynatır
arg = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
if arg:
    for s, a in (('l', 1), ('r', -1)):   # önizleme: kollar aşağı
        b = arm.pose.bones['upperarm_' + s]; mw = arm.matrix_world
        from mathutils import Matrix
        h = (mw @ b.matrix).translation; b.matrix = mw.inverted() @ (Matrix.Translation(h) @ Matrix.Rotation(math.radians(-68 * a), 4, 'Y') @ Matrix.Translation(-h)) @ mw @ b.matrix
    sc = bpy.context.scene; sc.render.engine = 'BLENDER_WORKBENCH'; sc.display.shading.light = 'STUDIO'; sc.display.shading.color_type = 'MATERIAL'; sc.display.shading.show_cavity = True
    sc.render.resolution_x, sc.render.resolution_y = 620, 1000; cam = bpy.data.objects.new('K', bpy.data.cameras.new('K')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.type = 'ORTHO'; cam.data.ortho_scale = 2.05
    for i, a in enumerate((90, 40, -60)):
        r = math.radians(a); p = Vector((math.cos(r) * 5, math.sin(r) * 5, 1.25)); cam.location = p; cam.rotation_euler = (Vector((0, 0, .93)) - p).to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = arg[0].replace('.png', f'{i}.png'); bpy.ops.render.render(write_still=True)
