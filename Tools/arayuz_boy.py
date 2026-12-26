#!/usr/bin/env python3
"""Arayüz yazı boyu ve yerleşim denetimi. Kullanım: arayuz_boy.py <günlük> <kare yüksekliği> <kare eni> <ekranın kısa kenarı, nokta> [en az nokta]
Oyun -KvKontrast ile açılır. Bakılan: satır yüksekliği, ekrandan taşma, yazının yazıya binmesi, düğmesine sığmama (HUDTASMA)."""
import itertools
import re
import sys

gun, H, W, nokta = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4])
enaz = float(sys.argv[5]) if len(sys.argv) > 5 else 11.5
satir = re.compile(r'HUDYAZI ([^|]+)\|(-?\d+),(-?\d+),(-?\d+),(-?\d+)\|[^|]*\|(.*)')
kare, tasma = {}, set()
for ln in open(gun, encoding='utf-8', errors='replace'):
    m = satir.search(ln)
    if m:
        kare.setdefault(m[1], []).append(([int(m[i]) for i in range(2, 6)], m[6].strip()))
    elif 'HUDTASMA' in ln:
        tasma.add(ln.split('HUDTASMA', 1)[1].strip())
sorun, boylar = [], []
for ad, L in kare.items():
    for k, yazi in L:
        p = (k[3] - k[1]) * nokta / H
        boylar.append(p)
        if p < enaz:
            sorun.append(f'küçük {p:4.1f}  {ad}: {yazi[:50]}')
        if k[0] < 0 or k[1] < 0 or k[2] > W or k[3] > H:
            sorun.append(f'ekrandan taşıyor  {ad}: {yazi[:50]}')
    for (a, x), (b, y) in itertools.combinations(L, 2):
        if min(a[2], b[2]) - max(a[0], b[0]) > 2 and min(a[3], b[3]) - max(a[1], b[1]) > 2:
            sorun.append(f'üst üste  {ad}: {x[:30]} / {y[:30]}')
sorun += [f'düğmeye sığmıyor  {q}' for q in sorted(tasma)]
print(f'{len(boylar)} yazı, {len(kare)} kare, en küçük {min(boylar, default=0):.1f} nokta, {enaz} altı {sum(p < enaz for p in boylar)}, sorun {len(sorun)}')
for q in sorted(set(sorun)):
    print(' ', q)
sys.exit(1 if sorun or not boylar else 0)
