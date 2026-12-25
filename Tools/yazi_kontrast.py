#!/usr/bin/env python3
"""YAZITARA kareleri için kontrast ölçümü (Issue #16). Kullanım: yazi_kontrast.py <günlük> <kare klasörü> [özet.jpg]
Zemin: yazı kutusundaki en sık renk. Yazı: zeminden en uzak %2'nin sınırı. Oran WCAG 2.x; sınır 4,5 (G154)."""
import re
import sys
from collections import Counter
from PIL import Image, ImageDraw


def dogrusal(v):
    v /= 255
    return v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4


T = [dogrusal(v) for v in range(256)]


def isik(c):
    return .2126 * T[c[0]] + .7152 * T[c[1]] + .0722 * T[c[2]]


def olc(im):
    p = [isik(c) for c in im.getdata()]
    # zemin algısal basamakta aranır: karanlıkta da ayrışsın
    kod = [round((v + .0) ** (1 / 2.4) * 40) for v in p]
    z = Counter(kod).most_common(1)[0][0]
    zemin = [v for v, k in zip(p, kod) if k == z]
    z = sum(zemin) / len(zemin)
    p.sort()
    a, b = p[int(len(p) * .02)], p[int(len(p) * .98)]
    oran = lambda x, y: (max(x, y) + .05) / (min(x, y) + .05)
    return max((oran(a, z), 'koyu'), (oran(b, z), 'açık'))


plan_re = re.compile(r'YAZITARA PLAN ([\w.]+)\|(\d+)')
plan = {}
satir = re.compile(r'YAZITARA ([\w.]+\.png)\|(\d)\|(-?\d+),(-?\d+),(-?\d+),(-?\d+)\|(.*)')
sonuc, kup = {}, []
for ln in open(sys.argv[1], encoding='utf-8', errors='replace'):
    p = plan_re.search(ln)
    if p:
        plan[p[1]] = int(p[2])
        continue
    m = satir.search(ln)
    if not m:
        continue
    ad, saat, kutu, yazi = m[1], int(m[2]), tuple(int(m[i]) for i in range(3, 7)), m[7].strip()
    im = Image.open(sys.argv[2] + '/' + ad).convert('RGB')
    k = (max(0, kutu[0]), max(0, kutu[1]), min(im.width, kutu[2]), min(im.height, kutu[3]))
    o, yon = olc(im.crop(k))
    kod = ad.rsplit('_', 1)[0]
    sonuc.setdefault((kod, yazi), {})[saat] = (o, yon)
    mx, my = (k[2] - k[0]) // 3 + 20, (k[3] - k[1]) // 2 + 30
    kup.append((kod, saat, o, im.crop((k[0] - mx, k[1] - my, k[2] + mx, k[3] + my))))
if not sonuc:
    print('HATA: günlükte YAZITARA satırı yok')
    sys.exit(1)
hata = 0
gorulen = {}
for (kod, yazi), s in sonuc.items():
    gorulen.setdefault(kod.rsplit('_', 1)[0], set()).update(s)
for on, sa in gorulen.items():
    if on not in plan:
        print(f'UYARI: {on} için PLAN satırı yok; beklenen saatler bilinmiyor, eksik saat sayıldı'); hata = 1
for (kod, yazi), s in sonuc.items():
    on = kod.rsplit('_', 1)[0]
    beklenen = range(plan[on]) if on in plan else gorulen[on]
    if any(i not in s for i in beklenen) or any(v[0] < 4.5 for v in s.values()):
        hata = 1
    print(f'{kod:14} {yazi[:34]:34}', *(f'{s[i][0]:5.1f}{" " if s[i][0] >= 4.5 else "!"}' if i in s else '    - ' for i in range(3)), s[min(s)][1])
if len(sys.argv) > 3:
    kodlar = list(dict.fromkeys(k[0] for k in kup))
    W, HH = 420, 170
    t = Image.new('RGB', (W * 3, HH * len(kodlar)), 'gray')
    c = ImageDraw.Draw(t)
    for kod, saat, o, im in kup:
        im.thumbnail((W - 6, HH - 20))
        x, y = saat * W, kodlar.index(kod) * HH
        t.paste(im, (x, y + 16))
        c.text((x + 4, y + 2), f'{kod} s{saat} {o:.1f}', fill='white')
    t.save(sys.argv[3], quality=88)
if hata:
    print('SONUÇ: eksik ölçüm ya da 4,5:1 altında yazı var')
sys.exit(hata)
