#!/usr/bin/env python3
"""Sketchfab'den açık lisanslı (CC0 / CC-BY / Free Standard) modelleri indirir (glTF).
Anahtar: ortam değişkeni SKETCHFAB_TOKEN (GitHub repo sırrı). Önbellek: $SF_ONBELLEK (varsayılan ~/sketchfab_onbellek).
Çıktı: Tools/Art/Sketchfab/<ad>/ (scene.gltf + scene.bin + textures/), Tools/Art/Sketchfab/LISANS.md (CC-BY → jenerikte isim).
Kullanım: python3 Tools/sketchfab_cek.py [--sadece-dene]
"""
import json, os, sys, urllib.request, zipfile, shutil

MODELLER = {
    # ad: uid (görsel denetim: markasız, logosuz; Emre'nin kuralı)
    'arabalar': '20f9af9b8a404d5cb022ac6fe87f21f5',   # Generic passenger car pack (comrade1280, CC-BY)
    'cekici': '626793adcf2747809ba75d1bcec9d4ff',     # Truck tractor with flatbed trailer (CC-BY)
}
KOK = os.path.dirname(os.path.abspath(__file__))
HEDEF = os.path.join(KOK, 'Art', 'Sketchfab')
ONB = os.path.expanduser(os.environ.get('SF_ONBELLEK', '~/sketchfab_onbellek'))


def api(yol, tok):
    r = urllib.request.Request('https://api.sketchfab.com/v3/' + yol, headers={'Authorization': 'Token ' + tok})
    return json.load(urllib.request.urlopen(r, timeout=60))


def main():
    tok = os.environ.get('SKETCHFAB_TOKEN', '').strip()
    if not tok:
        print('SKETCHFAB: anahtar yok (repo sırrı SKETCHFAB_TOKEN)'); return 0
    me = api('me', tok)
    print('SKETCHFAB: hesap', me.get('username'))
    os.makedirs(HEDEF, exist_ok=True); os.makedirs(ONB, exist_ok=True)
    lis = ['# Sketchfab modelleri (oyunda Yardım → Lisanslar ve kaynaklar)\n']
    for ad, uid in MODELLER.items():
        m = api('models/' + uid, tok)
        lisans = m['license']['label']
        lis.append(f"- {m['name']} — {m['user']['displayName']} ({m['user']['username']}), {lisans}, https://sketchfab.com/3d-models/{uid}")
        d = api(f'models/{uid}/download', tok)
        g = d.get('gltf') or {}
        print(f"SKETCHFAB: {ad}: {m['name']} | {lisans} | gltf {g.get('size', 0)/1e6:.1f} MB")
        if '--sadece-dene' in sys.argv:
            continue
        zp = os.path.join(ONB, uid + '.zip')
        if not os.path.isfile(zp):
            urllib.request.urlretrieve(g['url'], zp)
        out = os.path.join(HEDEF, ad)
        shutil.rmtree(out, ignore_errors=True)
        with zipfile.ZipFile(zp) as z:
            z.extractall(out)
        print('SKETCHFAB:', ad, 'açıldı:', sorted(os.listdir(out))[:8])
    open(os.path.join(HEDEF, 'LISANS.md'), 'w').write('\n'.join(lis) + '\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
