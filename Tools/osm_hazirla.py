"""İstanbul Turu: Tools/Data/*.json.gz (OSM, ODbL) → Source/AyazUnreal/TurVeri.h
Yol ağı (düğüm/kenar), kara maskesi (10 m ızgara, kıyı çizgisinden), bina izleri (döndürülmüş dikdörtgen + kat),
camiler (gerçek yerlerinde), yol ağaçları. Koordinat: X kuzey, Y doğu, metre; başlangıç Eminönü (41.0170 K, 28.9714 D)."""
import json, gzip, math, collections, sys

LAT0, LON0, KX, KY = 41.0170, 28.9714, 111200.0, 83900.0
S, W, N, E = 40.998, 28.940, 41.052, 29.034   # oyun alanı: Tarihî Yarımada, Beyoğlu, Beşiktaş–Ortaköy
def xy(lat, lon): return ((lat - LAT0) * KX, (lon - LON0) * KY)
X0, Y0 = xy(S, W); X1, Y1 = xy(N, E)
H = 10.0
NI, NJ = int((X1 - X0) / H) + 1, int((Y1 - Y0) / H) + 1   # satır: kuzey (x), sütun: doğu (y)
oku = lambda a: json.load(gzip.open(f"Tools/Data/{a}.json.gz", "rt", encoding="utf-8"))
yollar, kiyi, binalar = oku("yollar"), oku("kiyi"), oku("binalar")

# ---------------------------------------------------------------- kara maskesi
deniz = bytearray(NI * NJ)          # 0 bilinmiyor, 1 kıyı çizgisi (engel), 2 deniz
def hucre(x, y): return int((x - X0) / H), int((y - Y0) / H)
def ciz(a, b):
    (i0, j0), (i1, j1) = hucre(*a), hucre(*b)
    n = max(abs(i1 - i0), abs(j1 - j0), 1)
    for k in range(n + 1):
        i, j = round(i0 + (i1 - i0) * k / n), round(j0 + (j1 - j0) * k / n)
        if 0 <= i < NI and 0 <= j < NJ: deniz[i * NJ + j] = 1
        # 4-bağlantılı sızıntıyı önlemek için kalınlaştır
        if 0 <= i < NI and 0 <= j + 1 < NJ: deniz[i * NJ + j + 1] = 1
for w in kiyi:
    if w["t"] and w["t"].get("natural") != "coastline": continue      # yalnız kıyı çizgisi
    g = [xy(*p) for p in w["g"]]
    for a, b in zip(g, g[1:]): ciz(a, b)
def doldur(tohumlar, isaret, hedef):
    st = []
    for lat, lon in tohumlar:
        i, j = hucre(*xy(lat, lon))
        if hedef[i * NJ + j] == 0: hedef[i * NJ + j] = isaret; st.append((i, j))
    while st:
        i, j = st.pop()
        for a, b in ((i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)):
            if 0 <= a < NI and 0 <= b < NJ and hedef[a * NJ + b] == 0:
                hedef[a * NJ + b] = isaret; st.append((a, b))
doldur([(41.030, 29.003), (41.000, 28.990), (41.025, 28.962)], 2, deniz)
kara = lambda x, y: (lambda i, j: 0 <= i < NI and 0 <= j < NJ and deniz[i * NJ + j] != 2)(*hucre(x, y))
for ad, p in [("Sultanahmet", (41.0054, 28.9768)), ("Taksim", (41.0370, 28.9851)), ("Üsküdar", (41.0240, 29.0180)), ("Galata", (41.0256, 28.9741))]:
    if not kara(*xy(*p)): sys.exit("kara maskesi bozuk: " + ad)
oran = sum(1 for v in deniz if v != 2) / len(deniz)
# Anadolu yakası: ayrı kara bileşeni (yol ağına alınmaz, yalnız silüet)
anadolu = bytearray(NI * NJ)
for k in range(NI * NJ):
    if deniz[k] == 2: anadolu[k] = 9
doldur([(41.0240, 29.0180)], 1, anadolu)
asya = lambda x, y: (lambda i, j: 0 <= i < NI and 0 <= j < NJ and anadolu[i * NJ + j] == 1)(*hucre(x, y))

# ---------------------------------------------------------------- yol ağı
SINIF = {"motorway": (3, 3), "trunk": (3, 3), "primary": (2, 2), "secondary": (2, 1), "tertiary": (1, 1), "residential": (1, 1), "unclassified": (1, 1)}   # rampalar alınmaz
# ara sokaklar yalnız semt merkezlerinin 520 m çevresinde (telefonda akıcılık için)
MERKEZ = [xy(*p) for p in [(41.0075, 28.9770), (41.0255, 28.9750), (41.0340, 28.9780), (41.0310, 28.9830), (41.0430, 29.0050), (41.0145, 28.9700), (41.0470, 29.0260), (41.0110, 28.9620)]]
ARA = ("residential", "unclassified")
def icinde(x, y): return X0 <= x <= X1 and Y0 <= y <= Y1
anahtar = {}                 # yuvarlanmış koordinat → düğüm
dug, kenar = [], {}
def dugum(lat, lon):
    k = (round(lat, 6), round(lon, 6))
    if k not in anahtar: anahtar[k] = len(dug); dug.append(xy(lat, lon))
    return anahtar[k]
for w in yollar:
    t = w["t"]; h = t.get("highway")
    if h not in SINIF: continue
    if t.get("tunnel") in ("yes", "building_passage"):   # kısa alt geçitler yüzeyde çizilir (bağlantı kopmasın), uzun tüneller alınmaz
        gg = w["g"]
        if sum(math.dist(xy(*a), xy(*b)) for a, b in zip(gg, gg[1:])) > 150: continue
    tek = t.get("oneway") in ("yes", "1", "-1")
    try: serit = int(t.get("lanes", "0").split(";")[0])
    except ValueError: serit = 0
    if serit <= 0: serit = SINIF[h][1] if tek else SINIF[h][0] * 2
    hw = max(3.2, serit * 3.2 / 2 + 0.3) if h not in ARA else (2.9 if tek else 3.1)
    g = w["g"][::-1] if t.get("oneway") == "-1" else w["g"]
    ids = [dugum(*p) for p in g]
    for a, b in zip(ids, ids[1:]):
        if a == b: continue
        pa, pb = dug[a], dug[b]
        if not (icinde(*pa) and icinde(*pb)): continue
        m = ((pa[0] + pb[0]) / 2, (pa[1] + pb[1]) / 2)
        if asya(*m): continue
        k = (min(a, b), max(a, b))
        if k in kenar: continue
        kenar[k] = [a, b, hw, 1 if tek else 0, 1 if h in ARA else 0, t.get("name", "")]
# derece ve bağlı en büyük bileşen
kom = collections.defaultdict(list)
for k, e in kenar.items(): kom[e[0]].append(k); kom[e[1]].append(k)
def bilesen(bas):
    gor, st = {bas}, [bas]
    while st:
        u = st.pop()
        for k in kom[u]:
            e = kenar[k]; o = e[1] if e[0] == u else e[0]
            if o not in gor: gor.add(o); st.append(o)
    return gor
en = min(range(len(dug)), key=lambda i: (dug[i][0] - 0) ** 2 + (dug[i][1] - 0) ** 2 if i in kom else 1e18)
ana = bilesen(en)
kenar = {k: e for k, e in kenar.items() if e[0] in ana}
# derece-2 zincirlerini sadeleştir (Douglas-Peucker 2.5 m), kavşakları koru
kom = collections.defaultdict(list)
for k, e in kenar.items(): kom[e[0]].append(k); kom[e[1]].append(k)
def segmesafe(p, a, b):
    ax, ay = b[0] - a[0], b[1] - a[1]; L2 = ax * ax + ay * ay or 1e-9
    t = max(0, min(1, ((p[0] - a[0]) * ax + (p[1] - a[1]) * ay) / L2))
    return math.hypot(p[0] - a[0] - ax * t, p[1] - a[1] - ay * t)
def dp(ix, tol=2.5):
    if len(ix) < 3: return ix
    a, b = dug[ix[0]], dug[ix[-1]]
    m, mi = 0, 0
    for k in range(1, len(ix) - 1):
        d = segmesafe(dug[ix[k]], a, b)
        if d > m: m, mi = d, k
    if m <= tol and math.hypot(b[0] - a[0], b[1] - a[1]) < 120: return [ix[0], ix[-1]]
    if m <= tol: return [ix[0], ix[len(ix) // 2], ix[-1]] if len(ix) > 2 else ix
    return dp(ix[:mi + 1], tol)[:-1] + dp(ix[mi:], tol)
sabit = {u for u in kom if len(kom[u]) != 2}
yeni, gezildi = {}, set()
for k0, e0 in kenar.items():
    if k0 in gezildi: continue
    # zinciri iki yöne uzat
    def uzat(u, k):
        zin = [u]; ks = [k]
        while True:
            e = kenar[k]; o = e[1] if e[0] == u else e[0]
            zin.append(o)
            if o in sabit or len(kom[o]) != 2: return zin, ks
            k2 = kom[o][0] if kom[o][1] == k else kom[o][1]
            e2 = kenar[k2]
            if (e2[2], e2[3], e2[4]) != (e[2], e[3], e[4]) or k2 in ks: return zin, ks
            u, k = o, k2; ks.append(k)
    a, b = e0[0], e0[1]
    z1, k1 = uzat(b, k0); z2, k2 = uzat(a, k0)
    zin = z1[::-1] + z2[2:]
    ks = set(k1) | set(k2)
    gezildi |= ks
    # yönü ilk kenarın A→B yönüne göre ayarla (tek yön için önemli)
    if zin.index(e0[0]) > zin.index(e0[1]): zin = zin[::-1]
    sz = dp(zin)
    for a2, b2 in zip(sz, sz[1:]):
        yeni[(a2, b2)] = [a2, b2, e0[2], e0[3], e0[4], e0[5]]
kul = sorted({u for e in yeni.values() for u in e[:2]})
yer = {u: i for i, u in enumerate(kul)}
D = [dug[u] for u in kul]
K = [[yer[e[0]], yer[e[1]], e[2], e[3], e[4], e[5]] for e in yeni.values()]
toplam = sum(math.dist(D[a], D[b]) for a, b, *_ in K)

# ---------------------------------------------------------------- simgeler, çapalar
CAPA = [("Eminönü", 41.0170, 28.9714), ("Galata Köprüsü", 41.0190, 28.9737), ("Karaköy", 41.0232, 28.9758), ("Tophane", 41.0268, 28.9826),
        ("Fındıklı", 41.0305, 28.9890), ("Kabataş", 41.0337, 28.9926), ("Dolmabahçe", 41.0398, 28.9985), ("Beşiktaş", 41.0425, 29.0070),
        ("Sirkeci", 41.0152, 28.9770), ("Sarayburnu", 41.0145, 28.9855), ("Ahırkapı", 41.0050, 28.9838), ("Kumkapı", 41.0040, 28.9650),
        ("Yenikapı", 41.0030, 28.9510), ("Samatya", 40.9985, 28.9420), ("Yedikule", 40.9990, 28.9440), ("Cağaloğlu", 41.0115, 28.9755),
        ("Sultanahmet", 41.0088, 28.9760), ("Çemberlitaş", 41.0087, 28.9712), ("Beyazıt", 41.0105, 28.9640), ("Laleli", 41.0095, 28.9560),
        ("Aksaray", 41.0090, 28.9495), ("Küçükpazar", 41.0200, 28.9640), ("Unkapanı", 41.0228, 28.9585), ("Azapkapı", 41.0268, 28.9662),
        ("Perşembe Pazarı", 41.0248, 28.9715), ("Saraçhane", 41.0155, 28.9545), ("Ortaköy", 41.0478, 29.0255), ("Taksim", 41.0370, 28.9851),
        ("Gümüşsuyu", 41.0365, 28.9905), ("Şişhane", 41.0280, 28.9735), ("Tepebaşı", 41.0318, 28.9750), ("Harbiye", 41.0470, 28.9878),
        ("Maçka", 41.0450, 28.9945), ("Atatürk Köprüsü", 41.0248, 28.9622)]
def enyakin(p, maxd=400):
    i = min(range(len(D)), key=lambda i: (D[i][0] - p[0]) ** 2 + (D[i][1] - p[1]) ** 2)
    return i
capa = [enyakin(xy(la, lo)) for _, la, lo in CAPA]
SIMGE_ALAN = [(41.0166, 28.9701, 75), (41.0160, 28.9641, 120), (41.0086, 28.9802, 95), (41.0052, 28.9768, 110), (41.0256, 28.9741, 20),
              (41.0122, 28.9640, 14), (41.0378, 29.0003, 150), (41.0160, 28.9790, 55), (41.0472, 29.0272, 28), (41.0369, 28.9858, 28),
              (41.0211, 29.0041, 30)]
SIMGE_ALAN = [(*xy(a, b), r) for a, b, r in SIMGE_ALAN]

# ---------------------------------------------------------------- uzaysal ızgara (yollar)
G = 40.0
izg = collections.defaultdict(list)
for idx, (a, b, hw, *_ ) in enumerate(K):
    pa, pb = D[a], D[b]
    r = hw + 160
    for i in range(int((min(pa[0], pb[0]) - r) // G), int((max(pa[0], pb[0]) + r) // G) + 1):
        for j in range(int((min(pa[1], pb[1]) - r) // G), int((max(pa[1], pb[1]) + r) // G) + 1):
            izg[(i, j)].append(idx)
def yolmesafe(p):
    best, bi = 1e9, -1
    for idx in izg.get((int(p[0] // G), int(p[1] // G)), ()):
        a, b, hw = K[idx][0], K[idx][1], K[idx][2]
        d = segmesafe(p, D[a], D[b]) - hw
        if d < best: best, bi = d, idx
    return best, bi

izg_ana = collections.defaultdict(list)
for idx, (a, b, hw, tek, ara, *_ ) in enumerate(K):
    if ara: continue
    pa, pb = D[a], D[b]; r = hw + 400
    for i in range(int((min(pa[0], pb[0]) - r) // 100), int((max(pa[0], pb[0]) + r) // 100) + 1):
        for j in range(int((min(pa[1], pb[1]) - r) // 100), int((max(pa[1], pb[1]) + r) // 100) + 1):
            izg_ana[(i, j)].append(idx)
def anamesafe(p):
    best = 1e9
    for idx in izg_ana.get((int(p[0] // 100), int(p[1] // 100)), ()):
        a, b, hw = K[idx][0], K[idx][1], K[idx][2]
        best = min(best, segmesafe(p, D[a], D[b]) - hw)
    return best
# ---------------------------------------------------------------- binalar
def dikdortgen(pts):
    best = None
    for k in range(len(pts) - 1):
        ex, ey = pts[k + 1][0] - pts[k][0], pts[k + 1][1] - pts[k][1]
        L = math.hypot(ex, ey)
        if L < 0.5: continue
        ux, uy = ex / L, ey / L
        us = [p[0] * ux + p[1] * uy for p in pts]; vs = [-p[0] * uy + p[1] * ux for p in pts]
        A = (max(us) - min(us)) * (max(vs) - min(vs))
        if best is None or A < best[0]:
            cu, cv = (max(us) + min(us)) / 2, (max(vs) + min(vs)) / 2
            best = (A, cu * ux - cv * uy, cu * uy + cv * ux, ux, uy, max(us) - min(us), max(vs) - min(vs))
    return best
cami, bina = [], []
for w in binalar:
    t = w["t"]; pts = [xy(*p) for p in w["g"]]
    if len(pts) < 4: continue
    cx, cy = sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)
    if not icinde(cx, cy) or not kara(cx, cy): continue
    if any(math.hypot(cx - a, cy - b) < r for a, b, r in SIMGE_ALAN): continue
    R = dikdortgen(pts)
    if not R: continue
    A, mx, my, ux, uy, Lu, Lv = R
    if Lu < 3 or Lv < 3: continue
    if t.get("building") == "mosque" or t.get("amenity") == "place_of_worship" and t.get("building") == "mosque":
        if A > 150: cami.append((mx, my, min(Lu, Lv), math.degrees(math.atan2(uy, ux)), t.get("name", "")))
        continue
    d, ei = yolmesafe((mx, my))
    yas = asya(mx, my)
    if yas:
        # Anadolu yakası: yalnız kıyıya yakın silüet
        i, j = hucre(mx, my); kiyida = any(0 <= i + a < NI and 0 <= j + b < NJ and deniz[(i + a) * NJ + j + b] == 2 for a in (-40, 0, 40) for b in (-40, 0, 40))
        if not kiyida or A < 120: continue
        d = 999
    elif d > 400: continue   # iç bloklar dahil: yollardan uzak binalar da alınır
    if d < 1.5: continue                      # yola taşan iz (köprü altı vb.)
    try: kat = int(float(t.get("building:levels", "0").split(";")[0]))
    except ValueError: kat = 0
    try: hh = float(t.get("height", "0").replace("m", "").strip())
    except ValueError: hh = 0
    if hh <= 0: hh = (kat * 3.2 + 1.5) if kat > 0 else 0
    if hh <= 0:   # kat bilgisi yoksa taban alanına ve konuma göre tipik İstanbul yüksekliği (sabit tohum)
        r = (int(abs(mx) * 7 + abs(my) * 13) % 100) / 100
        hh = (8 + r * 8) if A < 120 else (11 + r * 12) if A < 600 else (14 + r * 10)
    hh = max(4.0, min(hh, 90.0))
    # cephe: en yakın yola bakan kenar
    yon = math.degrees(math.atan2(uy, ux)); en, derin = Lv, Lu
    if ei >= 0 and not yas:
        a, b = K[ei][0], K[ei][1]; ax, ay = D[b][0] - D[a][0], D[b][1] - D[a][1]; L2 = ax * ax + ay * ay or 1
        tt = max(0, min(1, ((mx - D[a][0]) * ax + (my - D[a][1]) * ay) / L2))
        qx, qy = D[a][0] + ax * tt - mx, D[a][1] + ay * tt - my
        if abs(qx * ux + qy * uy) >= abs(-qx * uy + qy * ux):
            yon = math.degrees(math.atan2(uy, ux)) + (0 if qx * ux + qy * uy > 0 else 180); en, derin = Lv, Lu
        else:
            yon = math.degrees(math.atan2(ux, -uy)) + (0 if -qx * uy + qy * ux > 0 else 180); en, derin = Lu, Lv
    # dikdörtgen yola ya da kaldırıma taşıyorsa (L biçimli/düzensiz iz) yoldan uzaklaşana dek küçült
    rf = math.radians(yon); fx, fy = math.cos(rf), math.sin(rf)
    def tasiyor(dd, ee):
        for a_ in (-0.5, 0, 0.5):
            for b_ in (-0.5, 0, 0.5):
                if a_ == 0 and b_ == 0: continue
                p_ = (mx + fx * dd * a_ - fy * ee * b_, my + fy * dd * a_ + fx * ee * b_)
                if yolmesafe(p_)[0] < 3.2: return True
        return False
    if not yas:
        k_ = 0
        while tasiyor(derin, en) and k_ < 8: derin *= 0.85; en *= 0.85; k_ += 1
        if k_ == 8 or derin < 3 or en < 3: continue
    bina.append((d if yas else anamesafe((mx, my)), mx, my, yon % 360, en, derin, hh, A))
bina.sort(key=lambda b: b[0])
bina = [b for b in bina if b[0] < 900][:60000] + [b for b in bina if b[0] >= 900][:1500]
TAM = 3000
# ---------------------------------------------------------------- yol ağaçları (yalnız ana caddeler, binaya ve kavşağa değmeden)
bizg = collections.defaultdict(list)
for b in bina:
    bizg[(int(b[1] // 30), int(b[2] // 30))].append(b)
def binada(p, pay=2.5):
    for i in (-1, 0, 1):
        for j in (-1, 0, 1):
            for b in bizg.get((int(p[0] // 30) + i, int(p[1] // 30) + j), ()):
                r = math.radians(b[3]); fx, fy = math.cos(r), math.sin(r)
                dx, dy = p[0] - b[1], p[1] - b[2]
                if abs(dx * fx + dy * fy) < b[5] / 2 + pay and abs(-dx * fy + dy * fx) < b[4] / 2 + pay: return True
    return False
der = collections.Counter()
for a, b, *_ in K: der[a] += 1; der[b] += 1
agac = []
for a, b, hw, tek, kopru, ad in K:
    if hw < 4.5: continue
    pa, pb = D[a], D[b]; L = math.dist(pa, pb)
    if L < 30: continue
    ux, uy = (pb[0] - pa[0]) / L, (pb[1] - pa[1]) / L
    s = 14.0
    while s < L - 14:
        for sd in (-1, 1):
            p = (pa[0] + ux * s - uy * sd * (hw + 2.3), pa[1] + uy * s + ux * sd * (hw + 2.3))
            if kara(*p) and yolmesafe(p)[0] > 1.2 and not binada(p):
                tur = 2 if p[0] < -600 else (1 if int(s / 28) % 5 == 2 else (3 if int(s / 28) % 7 == 4 else 0))
                agac.append((p[0], p[1], tur))
        s += 28.0

# ---------------------------------------------------------------- yeşil alanlar (park, bahçe, mezarlık, koru) → 10 m ızgara
yesil = oku("yesil")
yes = bytearray(NI * NJ)   # 0 yok, 1 park/çim, 2 mezarlık, 3 koru
def icinde_cokgen(px, py, P):
    c = False; n = len(P)
    for i in range(n):
        x1, y1 = P[i]; x2, y2 = P[(i + 1) % n]
        if (y1 > py) != (y2 > py) and px < (x2 - x1) * (py - y1) / (y2 - y1 + 1e-12) + x1: c = not c
    return c
for w in yesil:
    t = w["t"]; P = [xy(*q) for q in w["g"]]
    if len(P) < 4 or P[0] != P[-1] and math.dist(P[0], P[-1]) > 2: continue
    tur = 2 if t.get("landuse") == "cemetery" else 3 if t.get("natural") in ("wood", "scrub") or t.get("landuse") == "forest" else 1
    xs, ys = [q[0] for q in P], [q[1] for q in P]
    i0, j0 = hucre(min(xs), min(ys)); i1, j1 = hucre(max(xs), max(ys))
    for i in range(max(0, i0), min(NI, i1 + 1)):
        for j in range(max(0, j0), min(NJ, j1 + 1)):
            cx, cy = X0 + (i + 0.5) * H, Y0 + (j + 0.5) * H
            if deniz[i * NJ + j] != 2 and icinde_cokgen(cx, cy, P): yes[i * NJ + j] = max(yes[i * NJ + j], tur)
# yola ve binaya değen hücreleri temizle
for i in range(NI):
    for j in range(NJ):
        if yes[i * NJ + j]:
            c = (X0 + (i + 0.5) * H, Y0 + (j + 0.5) * H)
            if yolmesafe(c)[0] < 3.0: yes[i * NJ + j] = 0
# boş arsalar: kara, yeşil değil, yol değil, bina değil → yola uzaksa bahçe/avlu (tür 4), yakınsa beton kalır
bkap = bytearray(NI * NJ)
for b in bina:
    rf = math.radians(b[3]); fx, fy = math.cos(rf), math.sin(rf)
    R_ = math.hypot(b[4], b[5]) / 2 + 3
    i0, j0 = hucre(b[1] - R_, b[2] - R_); i1, j1 = hucre(b[1] + R_, b[2] + R_)
    for i in range(max(0, i0), min(NI, i1 + 1)):
        for j in range(max(0, j0), min(NJ, j1 + 1)):
            dx, dy = X0 + (i + 0.5) * H - b[1], Y0 + (j + 0.5) * H - b[2]
            if abs(dx * fx + dy * fy) < b[5] / 2 + 4 and abs(-dx * fy + dy * fx) < b[4] / 2 + 4: bkap[i * NJ + j] = 1
# dolgu apartmanlar: OSM'de bina çizilmemiş sokak cephelerine gerçekçi apartman dokusu (gerçek binalar önce gelir)
import random as _r
_r.seed(1923)
def kaplimi(cx, cy, fx, fy, en, derin):
    for a_ in (-0.5, 0, 0.5):
        for b_ in (-0.5, 0, 0.5):
            px = cx + fx * derin * a_ - fy * en * b_; py = cy + fy * derin * a_ + fx * en * b_
            i, j = hucre(px, py)
            if not (0 <= i < NI and 0 <= j < NJ): return True
            k = i * NJ + j
            if deniz[k] == 2 or yes[k] or bkap[k]: return True
            if yolmesafe((px, py))[0] < 2.6: return True
    return False
def isaretle(cx, cy, fx, fy, en, derin):
    R_ = math.hypot(en, derin) / 2 + 2
    i0, j0 = hucre(cx - R_, cy - R_); i1, j1 = hucre(cx + R_, cy + R_)
    for i in range(max(0, i0), min(NI, i1 + 1)):
        for j in range(max(0, j0), min(NJ, j1 + 1)):
            dx, dy = X0 + (i + 0.5) * H - cx, Y0 + (j + 0.5) * H - cy
            if abs(dx * fx + dy * fy) < derin / 2 + 2 and abs(-dx * fy + dy * fx) < en / 2 + 2: bkap[i * NJ + j] = 1
dolgu = []
for a, b, hw, tek, ara, ad in K:
    pa, pb = D[a], D[b]; L = math.dist(pa, pb)
    if L < 18: continue
    ux, uy = (pb[0] - pa[0]) / L, (pb[1] - pa[1]) / L
    for sd, sira in [(sd_, r_) for r_ in range(3) for sd_ in (-1, 1)]:
        nx, ny = -uy * sd, ux * sd          # yoldan dışarı
        s_ = 8.0
        while s_ < L - 8:
            en = _r.uniform(9, 15); derin = _r.uniform(12, 17)
            ic = hw + 2.8 + sira * 19.0     # 1. sıra sokağa, 2.-3. sıra bloğun içine
            cx = pa[0] + ux * (s_ + en / 2) + nx * (ic + derin / 2)
            cy = pa[1] + uy * (s_ + en / 2) + ny * (ic + derin / 2)
            fx, fy = -nx, -ny                    # cephe yola bakar
            if icinde(cx, cy) and not asya(cx, cy) and not any(math.hypot(cx - q[0], cy - q[1]) < q[2] for q in SIMGE_ALAN) and not kaplimi(cx, cy, fx, fy, en, derin):
                tarihi = cx < 300 and cy < 1300            # tarihî yarımada: daha alçak
                kat = _r.randint(3, 5) if tarihi else _r.randint(4, 7)
                hh = kat * 3.2 + 1.5
                dolgu.append((anamesafe((cx, cy)), cx, cy, math.degrees(math.atan2(fy, fx)) % 360, en, derin, hh, en * derin))
                isaretle(cx, cy, fx, fy, en, derin)
                bizg[(int(cx // 30), int(cy // 30))].append(dolgu[-1])
                s_ += en + _r.uniform(0.0, 1.5)      # bitişik nizam
            else:
                s_ += 4.0
avrupa = [b_ for b_ in bina if b_[0] < 900]; asyab = [b_ for b_ in bina if b_[0] >= 900]
dolgu.sort(key=lambda b_: b_[0])
bina = avrupa + dolgu + asyab
print("dolgu apartman:", len(dolgu))
bahce = 0
for i in range(NI):
    for j in range(NJ):
        k = i * NJ + j
        if deniz[k] == 2 or yes[k] or bkap[k]: continue
        c = (X0 + (i + 0.5) * H, Y0 + (j + 0.5) * H)
        if not icinde(*c) or asya(*c): continue
        if yolmesafe(c)[0] > 9.0: yes[k] = 4 if ((i // 3) * 31 + (j // 3) * 17) % 3 else 5; bahce += 1   # 4 bahçe (çim), 5 taş/beton avlu
yeskos = []
for tur in (1, 2, 3, 4, 5):
    acik = {}
    for i in range(NI + 1):
        satir = set(); j = 0
        while i < NI and j < NJ:
            if yes[i * NJ + j] == tur:
                k = j
                while k < NJ and yes[i * NJ + k] == tur: k += 1
                satir.add((j, k)); j = k
            else: j += 1
        for jk in list(acik):
            if jk not in satir: yeskos.append((acik.pop(jk), i, *jk, tur))
        for jk in satir:
            if jk not in acik: acik[jk] = i
# park ağaçları: 14 m aralıklı, binaya/yola değmeden; mezarlıkta servi, koruda çam
park_agac = []
for i in range(0, NI, 2):
    for j in range(0 if i % 4 else 1, NJ, 2):
        tur = yes[i * NJ + j]
        if not tur: continue
        if tur == 5: continue
        if tur == 4 and ((i * 7 + j * 13) % 5): continue   # bahçede seyrek ağaç
        h_ = (i * 73856093 ^ j * 19349663) & 0xffff
        if tur == 1 and h_ % 3: continue
        c = (X0 + (i + 0.5) * H + (h_ % 7) - 3, Y0 + (j + 0.5) * H + (h_ // 7 % 7) - 3)
        if yolmesafe(c)[0] < 4 or binada(c): continue
        park_agac.append((c[0], c[1], 1 if tur == 2 else (2 if (tur == 3 and h_ % 2) else (0 if h_ % 5 else 3))))
park_agac = park_agac[:6000]

# ---------------------------------------------------------------- kara koşuları (satır başına)
kos, acik = [], {}
for i in range(NI + 1):
    satir = set()
    j = 0
    while i < NI and j < NJ:
        if deniz[i * NJ + j] != 2:
            k = j
            while k < NJ and deniz[i * NJ + k] != 2: k += 1
            satir.add((j, k)); j = k
        else: j += 1
    for jk in list(acik):
        if jk not in satir: kos.append((acik.pop(jk), i, *jk))
    for jk in satir:
        if jk not in acik: acik[jk] = i

# ---------------------------------------------------------------- yaz
f = lambda v: ("%.1f" % v).rstrip("0").rstrip(".") if abs(v - round(v)) > 1e-6 else str(int(round(v)))
o = []
o.append("// OTOMATİK ÜRETİLDİ: Tools/osm_hazirla.py — elle düzenleme. Kaynak: OpenStreetMap katkıcıları (ODbL), Overpass API.")
o.append("#pragma once")
o.append(f"// {len(D)} düğüm, {len(K)} kenar ({toplam/1000:.1f} km), {len(bina)} bina ({TAM} tam), {len(cami)} cami, {len(agac)} cadde ağacı, {len(park_agac)} park ağacı, {len(yeskos)} yeşil dikdörtgen, kara oranı {oran:.2f}")
o.append(f"static const float GIzX0 = {X0:.1f}f, GIzY0 = {Y0:.1f}f, GIzH = {H:.1f}f; static const int32 GIzNI = {NI}, GIzNJ = {NJ};")
o.append(f"// bahçe/avlu hücresi: {bahce}")
o.append(f"static const int32 GTamBina = {TAM}, GAsyaBina = {len(asyab)}, GDolguBas = {len(avrupa)};")
def dizi(ad, tip, ogeler, n=8):
    o.append(f"static const {tip} {ad}[] = {{")
    for k in range(0, len(ogeler), n): o.append("\t" + " ".join(ogeler[k:k + n]))
    o.append("};")
dizi("GOsmDug", "float", [f"{f(x)},{f(y)}," for x, y in D], 10)
dizi("GOsmYol", "FOsmYol", ["{%d,%d,%.2ff,%d,%d}," % (a, b, hw, tek, kp) for a, b, hw, tek, kp, ad in K], 8)
dizi("GOsmCapa", "int32", [f"{c}," for c in capa], 20)
dizi("GOsmKara", "int16", [f"{i0},{i1},{j},{k}," for i0, i1, j, k in kos], 10)
dizi("GOsmBina", "float", [f"{f(b[1])},{f(b[2])},{f(b[3])},{f(b[4])},{f(b[5])},{f(b[6])}," for b in bina], 6)
dizi("GOsmCami", "float", [f"{f(c[0])},{f(c[1])},{f(c[2])},{f(c[3])}," for c in cami], 8)
dizi("GOsmAgac", "float", [f"{f(a[0])},{f(a[1])},{a[2]}," for a in agac], 10)
dizi("GOsmYesil", "int16", [f"{i0},{i1},{j},{k},{t}," for i0, i1, j, k, t in yeskos], 10)
dizi("GOsmParkAgac", "float", [f"{f(a[0])},{f(a[1])},{a[2]}," for a in park_agac], 10)
open("Source/AyazUnreal/TurVeri.h", "w", encoding="utf-8").write("\n".join(o) + "\n")
print(o[2])
for (ad, la, lo), c in zip(CAPA, capa):
    p = xy(la, lo); print(f"  çapa {ad:16s} → düğüm {c:5d}  {math.dist(p, D[c]):6.0f} m")
