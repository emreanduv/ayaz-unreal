#!/usr/bin/env python3
"""Kervan Yolu bölümü (İstanbul Turu içinde): Bandırma Limanı → Edincik yolu rüzgâr sahası.

Altın kural: veri Kervan Yolu'ndan alınır, yeniden çekilmez (Tools/Data/kervan/*.js, kervan-yolu reposundan kopya).
  rota: OpenStreetMap (ODbL) üzerinden OSRM sürüş rotası, 40 m aralık; yükseklik SRTM 1" (NASA/USGS, kamu malı)
  dem : SRTM 1", 200 m ızgara, rota koridoru
  bina: OpenStreetMap bina izlerinden 80 m hücre özeti (sayı, ortalama alan, baskın yön) + camiler
  res : OpenStreetMap rüzgâr türbinleri
Çıktı: Source/AyazUnreal/KervanVeri.h  (X kuzey, Y doğu, metre; başlangıç 40.353262 K, 27.956965 D)
"""
import math, os, re, random
import numpy as np

KOK = os.path.dirname(os.path.abspath(__file__))
VERI = os.path.join(KOK, 'Data', 'kervan')
CIKTI = os.path.join(KOK, '..', 'Source', 'AyazUnreal', 'KervanVeri.h')

HW = 4.6          # Edincik yolu: iki şeritli devlet/il yolu
KES = 44          # Kervan Yolu ayarı: limandan çıkan ilk 1,8 km liman içinde dolanır
IZ = 25.0         # arazi ızgarası (m)
EGIM = 0.08


def oku(ad):
    return open(os.path.join(VERI, ad + '-marmara.js'), encoding='utf-8').read()


def main():
    # ---- rota
    s = oku('rota')
    v = re.search(r"window\.ROTA_MARMARA\s*=\s*'([^']*)'", s).group(1)
    E, N, Hh = [], [], []
    e = n = 0.0
    for t in v.split(';'):
        if not t:
            continue
        a = t.split(',')
        e += float(a[0]); n += float(a[1])
        if E and math.hypot(e - E[-1], n - N[-1]) < 5:
            continue
        E.append(e); N.append(n); Hh.append(float(a[2]))
    E, N, Hh = E[KES:], N[KES:], Hh[KES:]
    # rota sahanın içinde kendi üstüne kıvrılıyorsa (son noktalar) kes: yolun başka bir parçasına 30 m'den yakın dönen kuyruk
    son = len(E)
    for i in range(len(E) - 1, len(E) // 2, -1):
        yakin = any(math.hypot(E[i] - E[j], N[i] - N[j]) < 30 for j in range(0, i - 6))
        if not yakin:
            son = i + 1
            break
    E, N, Hh = E[:son], N[:son], Hh[:son]
    P = np.array([[N[i], E[i]] for i in range(len(E))])        # (X kuzey, Y doğu)
    S = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(P, axis=0).T))])
    L = S[-1]
    # yol profili: Gauss (σ≈60 m) + en çok %8 eğim (Kervan Yolu profil() ile aynı)
    ds = 10.0
    ss = np.arange(0, L + ds, ds)
    h = np.interp(ss, S, Hh)
    R = int(150 / ds); sg = 60 / ds
    w = np.exp(-np.arange(-R, R + 1) ** 2 / (2 * sg * sg)); w /= w.sum()
    for _ in range(2):
        h = np.convolve(np.pad(h, R, mode='edge'), w, mode='valid')
    g = EGIM * ds
    for i in range(1, len(h)):
        h[i] = min(h[i - 1] + g, max(h[i - 1] - g, h[i]))
    for i in range(len(h) - 2, -1, -1):
        h[i] = min(h[i + 1] + g, max(h[i + 1] - g, h[i]))
    Pz = np.interp(S, ss, h)

    # ---- DEM
    s = oku('dem')
    x0 = float(re.search(r'x0:(-?\d+)', s).group(1)); z0 = float(re.search(r'z0:(-?\d+)', s).group(1))
    x1 = float(re.search(r'x1:(-?\d+)', s).group(1)); z1 = float(re.search(r'z1:(-?\d+)', s).group(1))
    C = float(re.search(r'C:(\d+)', s).group(1))
    rows = re.search(r"v:'([^']*)'", s).group(1).split('|')
    nx = int(round((x1 - x0) / C)) + 1; nz = int(round((z1 - z0) / C)) + 1
    D = np.full((nz, nx), np.nan)
    for r, row in enumerate(rows[:nz]):
        for q, val in enumerate(row.split(',')[:nx]):
            if val != '':
                D[r, q] = float(val)
    # boşları komşu ortalamasıyla doldur
    for _ in range(50):
        m = np.isnan(D)
        if not m.any():
            break
        Dp = np.pad(D, 1, constant_values=np.nan)
        nb = np.stack([Dp[:-2, 1:-1], Dp[2:, 1:-1], Dp[1:-1, :-2], Dp[1:-1, 2:]])
        ort = np.nanmean(np.where(np.isnan(nb), np.nan, nb), axis=0) if True else None
        D[m] = ort[m]
    D = np.nan_to_num(D, nan=0.0)

    def dem(Xn, Ye):   # X kuzey, Y doğu → bilinear
        fx = np.clip((Ye - x0) / C, 0, nx - 1.001); fz = np.clip((Xn - z0) / C, 0, nz - 1.001)
        i = np.floor(fx).astype(int); j = np.floor(fz).astype(int); fx -= i; fz -= j
        return (D[j, i] * (1 - fx) * (1 - fz) + D[j, i + 1] * fx * (1 - fz) + D[j + 1, i] * (1 - fx) * fz + D[j + 1, i + 1] * fx * fz)

    # ---- arazi ızgarası: DEM alanı (X: z0..z1, Y: x0..x1)
    GX0, GY0 = z0, x0
    NI = int((z1 - z0) / IZ) + 1; NJ = int((x1 - x0) / IZ) + 1
    gx = GX0 + np.arange(NI) * IZ; gy = GY0 + np.arange(NJ) * IZ
    XX, YY = np.meshgrid(gx, gy, indexing='ij')
    Hd = dem(XX, YY)
    # yola uzaklık ve yolun o noktadaki yüksekliği
    Q = np.stack([XX.ravel(), YY.ravel()], 1)
    dmin = np.full(len(Q), 1e9); hyol = np.zeros(len(Q))
    for k in range(len(P) - 1):
        A, B = P[k], P[k + 1]; AB = B - A; l2 = max((AB ** 2).sum(), 1e-6)
        t = np.clip(((Q - A) @ AB) / l2, 0, 1)
        d = np.hypot(*(Q - (A + t[:, None] * AB)).T)
        m = d < dmin
        dmin[m] = d[m]; hyol[m] = Pz[k] + (Pz[k + 1] - Pz[k]) * t[m]
    dmin = dmin.reshape(XX.shape); hyol = hyol.reshape(XX.shape)
    # 25 m ızgarada yol kenarına değen üçgenlerin hiçbir köşesi yolun üstüne çıkmasın: geniş düz bant (yarma/dolgu sekisi)
    a = np.clip((dmin - (HW + 30)) / 45.0, 0, 1); a = a * a * (3 - 2 * a)
    Hz = (hyol - 0.5) * (1 - a) + Hd * a
    # deniz: DEM ≤ 0 ve yoldan uzak → deniz tabanı
    deniz = (Hd <= 0.5) & (a > 0.5)
    Hz[deniz] = np.minimum(Hz[deniz], -3.0)
    # yolun 1,9 km dışındaki ızgara hücreleri oyunda kaba ızgarayla çizilir (C++); veri yine tam

    # ---- binalar (gerçek doku: hücre başına sayı, ortalama alan, baskın yön)
    s = oku('bina')
    Hs = re.search(r"H:'([^']*)'", s).group(1)
    Cs = re.search(r"C:'([^']*)'", s).group(1)
    rnd = random.Random(1923)

    def yer(Xn, Ye):
        return float(Hz[min(NI - 1, max(0, int(round((Xn - GX0) / IZ)))), min(NJ - 1, max(0, int(round((Ye - GY0) / IZ))))])

    def yoluz(Xn, Ye):
        A = P[:-1]; B = P[1:]; AB = B - A
        t = np.clip(((np.array([Xn, Ye]) - A) * AB).sum(1) / np.maximum((AB ** 2).sum(1), 1e-6), 0, 1)
        return float(np.min(np.hypot(*((np.array([Xn, Ye]) - (A + t[:, None] * AB)).T))))

    binalar = []
    cami = []
    for t in Cs.split(';'):
        if not t:
            continue
        ce, cn, al = map(float, t.split(','))
        cami.append((cn, ce, max(6.0, math.sqrt(al) * 0.55)))
    yerlesik = []
    for t in Hs.split(';'):
        if not t:
            continue
        i, j, sayi, alan, yon = map(int, t.split(','))
        ar = max(40.0, alan * 10.0)
        for _ in range(min(sayi, 14)):
            for _d in range(8):
                be = i * 80 + rnd.uniform(4, 76); bn = j * 80 + rnd.uniform(4, 76)
                en = math.sqrt(ar / 1.35) * rnd.uniform(0.85, 1.15); dr = ar / en
                en = min(en, 28); dr = min(dr, 22)
                if yoluz(bn, be) < HW + 4 + max(en, dr) * 0.55:
                    continue
                if any(math.hypot(bn - b[0], be - b[1]) < (max(en, dr) + b[6]) * 0.6 for b in yerlesik[-40:]):
                    continue
                yaw = 90 - yon + rnd.choice([0, 90]) + rnd.uniform(-4, 4)
                kat = rnd.choice([1, 2, 2, 2, 3, 3, 4]) if ar < 300 else rnd.choice([2, 3, 4, 5])
                hb = kat * 3.0 + 0.6
                z = min(yer(bn, be), yer(bn + en / 2, be + dr / 2), yer(bn - en / 2, be - dr / 2))
                b = (bn, be, yaw, en, dr, hb, max(en, dr), z)
                yerlesik.append(b)
                binalar.append(b)
                break

    # ---- türbinler
    s = oku('res')
    rv = re.search(r"window\.RES_MARMARA\s*=\s*'([^']*)'", s).group(1)
    turb = []
    for t in rv.split(';'):
        if not t:
            continue
        te, tn = map(float, t.split(','))
        if not (z0 + 200 < tn < z1 - 200 and x0 + 200 < te < x1 - 200):
            continue
        turb.append((tn, te, float(dem(np.array(tn), np.array(te)))))

    # ---- yaz
    o = []
    o.append('// OTOMATİK ÜRETİLDİ: Tools/kervan_hazirla.py — elle düzenleme.')
    o.append('// Kervan Yolu (Marmara) verisi: OpenStreetMap katkıcıları (ODbL), OSRM; SRTM 1" (NASA/USGS, kamu malı).')
    o.append('// X kuzey, Y doğu (m); başlangıç 40.353262 K, 27.956965 D (Bandırma Çelebi Limanı).')
    o.append('#pragma once')
    o.append(f'static const float GKvHW = {HW:.2f}f;')
    o.append(f'static const float GKvYol[] = {{ ' + ', '.join(f'{P[k,0]:.1f}f, {P[k,1]:.1f}f, {Pz[k]:.2f}f' for k in range(len(P))) + ' };')
    o.append(f'static const float GKvIzX0 = {GX0:.1f}f, GKvIzY0 = {GY0:.1f}f, GKvIzH = {IZ:.1f}f;')
    o.append(f'static const int32 GKvIzNI = {NI}, GKvIzNJ = {NJ};')
    dm = np.round(Hz * 10).astype(int).ravel()
    sat = []
    for k in range(0, len(dm), 40):
        sat.append(','.join(str(x) for x in dm[k:k + 40]))
    o.append('static const int16 GKvYuk[] = {\n' + ',\n'.join(sat) + '\n};')
    o.append('static const float GKvBina[] = { ' + ', '.join(f'{b[0]:.1f}f,{b[1]:.1f}f,{b[2]:.1f}f,{b[3]:.1f}f,{b[4]:.1f}f,{b[5]:.1f}f,{b[7]:.1f}f' for b in binalar) + ' };')
    o.append('static const float GKvCami[] = { ' + ', '.join(f'{c[0]:.1f}f,{c[1]:.1f}f,{c[2]:.1f}f' for c in cami) + ' };')
    o.append('static const float GKvTurbin[] = { ' + ', '.join(f'{t[0]:.1f}f,{t[1]:.1f}f,{t[2]:.1f}f' for t in turb) + ' };')
    open(CIKTI, 'w', encoding='utf-8').write('\n'.join(o) + '\n')
    print(f'kervan: yol {len(P)} nokta, {L/1000:.2f} km, kot {Pz.min():.0f}..{Pz.max():.0f} m; ızgara {NI}x{NJ}; bina {len(binalar)}, cami {len(cami)}, türbin {len(turb)}')


if __name__ == '__main__':
    main()
