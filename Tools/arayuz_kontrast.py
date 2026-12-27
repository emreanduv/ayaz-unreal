#!/usr/bin/env python3
"""Arayüz yazılarının kontrast ölçümü (G154). Kullanım: arayuz_kontrast.py <günlük> <kare klasörü>
Oyun -KvKontrast ile açılır. Zemin: yazı kutusunda yazı rengine benzemeyen piksellerin en sık parlaklığı. Sınır 4,5 (WCAG 2.x)."""
import os
import re
import subprocess
import sys
from collections import Counter


class Kare:
    """Paket gerektirmeden kare okur (ffmpeg → ham RGB)."""
    def __init__(self, yol):
        if not os.path.exists(yol):
            raise OSError(yol)
        c = subprocess.run(['ffmpeg', '-v', 'error', '-i', yol, '-f', 'image2pipe', '-c:v', 'ppm', '-pix_fmt', 'rgb24', '-'], capture_output=True, check=True).stdout
        _, boy, _, self.d = c.split(b'\n', 3)
        self.width, self.height = map(int, boy.split())

    def kes(self, x0, y0, x1, y1):
        for y in range(y0, y1):
            r = self.d[(y * self.width + x0) * 3:(y * self.width + x1) * 3]
            yield from zip(r[::3], r[1::3], r[2::3])


def isik(c):
    d = [v / 255 / 12.92 if v <= 10 else ((v / 255 + .055) / 1.055) ** 2.4 for v in c]
    return .2126 * d[0] + .7152 * d[1] + .0722 * d[2]


def oran(a, b):
    return (max(a, b) + .05) / (min(a, b) + .05)


satir = re.compile(r'HUDYAZI ([^|]+)\|(-?\d+),(-?\d+),(-?\d+),(-?\d+)\|(\d+),(\d+),(\d+)\|(.*)')
kare, kotu, n = {}, [], 0
for ln in open(sys.argv[1], encoding='utf-8', errors='replace'):
    m = satir.search(ln)
    if not m:
        continue
    ad = m[1]
    if ad not in kare:
        try:
            kare[ad] = Kare(f'{sys.argv[2]}/{ad}.png')
        except OSError:
            kare[ad] = None
    im = kare[ad]
    if im is None:
        continue
    k = (max(0, int(m[2])), max(0, int(m[3])), min(im.width, int(m[4])), min(im.height, int(m[5])))
    if k[2] <= k[0] or k[3] <= k[1]:
        continue
    y = isik([int(m[i]) for i in (6, 7, 8)])
    p = [isik(c) for c in im.kes(*k)]
    say = Counter(round(v ** (1 / 2.4) * 40) for v in p if oran(v, y) > 1.25)
    if not say:
        kotu.append((1.0, ad, m[9].strip(), k)); n += 1
        continue
    z = say.most_common(1)[0][0]
    sik = oran((z / 40) ** 2.4, y)
    n += 1
    if sik < 4.5:
        kotu.append((sik, ad, m[9].strip(), k))
print(f'{n} yazı, {sum(v is not None for v in kare.values())} kare, 4,5:1 altında {len(kotu)}')
for o, ad, yazi, k in sorted(kotu):
    print(f'{o:5.2f} {ad:34} {yazi[:60]:60} {k}')
sys.exit(1 if kotu or not n else 0)
