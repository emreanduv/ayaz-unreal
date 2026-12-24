"""Dünyadaki 3B yazıların (UTextRenderComponent) harf atlasını üretir: Tools/Art/Yazi/T_Tabela.png ve
harf çizelgesi Source/AyazUnreal/TabelaYazi.inl (Issue #10).
Motorun varsayılanı RobotoDistanceField'da Ş ve İ yok. Unreal'ın yazı tipi içe aktarıcısı da taşınabilir değil: Linux dosya yolu,
Mac kurulu yazı tipi adı istiyor. Bu yüzden atlas bir kez üretilip depoya konur; make_content.py dokuyu alır, City.cpp TabelaYazisi() yazı tipini oyunda kurar.
Kullanım (Pillow ister): python3 Tools/tabela_yazi_tipi.py <InterDisplay-Bold.otf>
Yeni harf gerekirse HARF'e eklenip yeniden çalıştırılır."""
import os, sys
from multiprocessing import Pool
from PIL import Image, ImageDraw, ImageFont

HARF = [chr(c) for c in range(32, 127)] + [chr(c) for c in range(161, 256) if c != 173] + list('ĞğİıŞş')
EM, SS, PAY = 64, 6, 6          # atlas pikseli olarak yazı boyu, üst örnekleme, uzaklık alanının yarıçapı
ARA, EN = 4, 1024               # hücre arası boşluk, atlas eni
ORAN = 0.60                     # büyük harf boyu / WorldSize: RobotoDistanceField'daki oran (15,6 / 26 piksel), yazılar aynı boyda kalsın
SONSUZ = 1e12


def edt1(f):
    n = len(f); v = [0] * n; z = [0.0] * (n + 1); k = 0; z[0] = -SONSUZ; z[1] = SONSUZ
    for q in range(1, n):
        while True:
            p = v[k]; s = ((f[q] + q * q) - (f[p] + p * p)) / (2.0 * (q - p))
            if s <= z[k] and k > 0: k -= 1
            else: break
        if s <= z[k]: v[k] = q; z[k] = -SONSUZ; z[k + 1] = SONSUZ; continue
        k += 1; v[k] = q; z[k] = s; z[k + 1] = SONSUZ
    d = [0.0] * n; k = 0
    for q in range(n):
        while z[k + 1] < q: k += 1
        d[q] = (q - v[k]) ** 2 + f[v[k]]
    return d


def edt(satirlar):
    a = [edt1(r) for r in satirlar]
    return list(zip(*[edt1(list(c)) for c in zip(*a)]))


def harf(is_):
    ch, yol = is_
    yt = ImageFont.truetype(yol, EM * SS)
    en = max(1, round(yt.getlength(ch) / SS))
    x0, y0, x1, y1 = yt.getbbox(ch, anchor='ls')
    if x1 <= x0 or y1 <= y0: return ch, en, 0, 0, None
    ust = (-y0 + SS - 1) // SS + 2; alt = (y1 + SS - 1) // SS + 2   # taban çizgisinin üstü ve altı, 2 piksel payla
    boy = ust + alt; k = PAY
    W, H = (en + 2 * k) * SS, (boy + 2 * k) * SS
    im = Image.new('L', (W, H), 0)
    ImageDraw.Draw(im).text((k * SS, (k + ust) * SS), ch, font=yt, fill=255, anchor='ls')
    px = im.tobytes(); ic = [[px[y * W + x] >= 128 for x in range(W)] for y in range(H)]
    dis = edt([[0.0 if p else SONSUZ for p in r] for r in ic]); icd = edt([[SONSUZ if p else 0.0 for p in r] for r in ic])
    out = Image.new('L', (en, boy)); o = out.load()
    for y in range(boy):
        for x in range(en):
            t = 0.0
            for dy in (SS // 2 - 1, SS // 2):
                for dx in (SS // 2 - 1, SS // 2):
                    yy, xx = (y + k) * SS + dy, (x + k) * SS + dx
                    t += icd[yy][xx] ** 0.5 - dis[yy][xx] ** 0.5
            o[x, y] = max(0, min(255, round(127.5 + 127.5 * (t / 4 / SS) / PAY)))
    return ch, en, ust, boy, out


if __name__ == '__main__':
    yol = os.path.abspath(sys.argv[1]); hedef = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Art', 'Yazi')
    yt = ImageFont.truetype(yol, EM * SS); buyuk = -yt.getbbox('H', anchor='ls')[1] / SS
    with Pool() as p: G = p.map(harf, [(c, yol) for c in HARF])
    # Bütün hücreler aynı boyda (motorun yazı tipindeki gibi): satır aralığı ve dikey ortalama harfe göre değişmez.
    tavan = max(round(buyuk / ORAN * 0.8), max(g[2] for g in G)); hucre = tavan + max(g[3] - g[2] for g in G)
    x = y = ARA; sat = 0; yer = {}
    for ch, en, ust, boy, im in G:
        if x + en + ARA > EN: x = ARA; y += sat + ARA; sat = 0
        yer[ch] = (x, y); x += en + ARA; sat = hucre
    H = 4
    while H < y + sat + ARA: H *= 2
    A = Image.new('L', (EN, H), 0); harfler = {}   # şekil saydamlık kanalına yazılır: TC_DistanceFieldFont dokuyu oradan okur
    for ch, en, ust, boy, im in G:
        if im: A.paste(im, (yer[ch][0], yer[ch][1] + tavan - ust))
        harfler[str(ord(ch))] = [yer[ch][0], yer[ch][1], en, hucre, 0]
    Image.merge('LA', (Image.new('L', A.size, 255), A)).convert('RGBA').save(os.path.join(hedef, 'T_Tabela.png'), optimize=True)
    inl = os.path.join(hedef, '..', '..', '..', 'Source', 'AyazUnreal', 'TabelaYazi.inl')
    with open(inl, 'w', encoding='utf-8') as f:
        f.write('// Tools/tabela_yazi_tipi.py üretti, elle değiştirme. Inter Display Bold 4.1 (OFL 1.1), atlas T_Tabela %dx%d\n' % A.size)
        f.write('static const int32 GTabelaBoy = %d;   // WorldSize bu yüksekliğe karşılık gelir\n' % round(buyuk / ORAN))
        f.write('struct FTabelaHarf { uint16 Kod; int16 X, Y, En, Boy, Ust; };\nstatic const FTabelaHarf GTabela[] = {\n')
        for k in sorted(harfler, key=int): f.write('\t{ %s, %s },\n' % (k, ', '.join(map(str, harfler[k]))))
        f.write('};\n')
    print('atlas', A.size, 'harf', len(harfler), 'büyük harf', buyuk, 'tavan', tavan, 'en büyük boy', round(buyuk / ORAN), 'hücre', hucre)
