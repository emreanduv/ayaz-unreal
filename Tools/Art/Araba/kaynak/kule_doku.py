"""Kule segmentinin iki dokusu: Klasik'in ctex çizimleri (www/index.html flT, cvT), 512 birimlik tuval 1024 piksele iki kat büyütülmüş.
Kullanım (woff2 destekli Pillow ister): python3 kule_doku.py <Klasik www/fonts> <çıktı klasörü>"""
import math, os, sys
from PIL import Image, ImageDraw, ImageFont
YT, CIK = sys.argv[1:3]
TAU = math.tau

def flans_ciz(im, d):
    d.rectangle((0, 0, 1024, 1024), fill='#b8bdbd')
    for k in range(72):
        a = k / 72 * TAU; r = 1024 * .43; x, y = 512 + math.cos(a) * r, 512 + math.sin(a) * r; d.ellipse((x - 10, y - 10, x + 10, y + 10), fill='#5b6266')
    for q in (.48, .385): r = 1024 * q; d.ellipse((512 - r, 512 - r, 512 + r, 512 + r), outline='#8a8e8e', width=6)
def branda_ciz(im, d):
    a, b = (0x3a, 0x6f, 0xb8), (0x1f, 0x4a, 0x8c); d.rectangle((0, 0, 1024, 1024), fill=b)
    for r in range(512, 20, -2):
        t = (r - 20) / 492; d.ellipse((512 - r, 512 - r, 512 + r, 512 + r), fill=tuple(round(a[i] + (b[i] - a[i]) * t) for i in range(3)))
    for k in range(18):
        q = k / 18 * TAU; d.line((512, 512, 512 + math.cos(q) * 512, 512 + math.sin(q) * 512), fill='#1c4380', width=6)
    # yazı tipi alt kümelere bölünmüş: İ 'latin-ext' dosyasında, gerisi 'latin'de; harfler tek tek yan yana dizilir
    yt = {k: ImageFont.truetype(os.path.join(YT, 'barlow-condensed-%s-800-normal.woff2' % k), 104) for k in ('latin', 'latin-ext')}
    harf = [(c, yt['latin-ext' if c == 'İ' else 'latin']) for c in 'DİKKAT · KIRILIR']
    x = 512 - sum(f.getlength(c) for c, f in harf) / 2
    for c, f in harf: d.text((x, 548), c, font=f, fill='#ffffff', anchor='ls'); x += f.getlength(c)

for ad, ciz in (('kule_flans', flans_ciz), ('kule_branda', branda_ciz)):
    im = Image.new('RGB', (1024, 1024)); ciz(im, ImageDraw.Draw(im)); im.save(os.path.join(CIK, ad + '.png'), optimize=True)
