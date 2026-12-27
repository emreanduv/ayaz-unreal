#!/usr/bin/env python3
"""Tools/Data/kervan/{seferler,kartlar,yardim}.json → Source/AyazUnreal/KervanSefer.h (elle düzenleme yok).
Kaynak Klasik'tir (web Kervan Yolu); bkz. KERVAN-ESLIK.md."""
import json, os
K = os.path.dirname(os.path.abspath(__file__))
S = json.load(open(os.path.join(K, 'Data/kervan/seferler.json'), encoding='utf-8'))
C = json.load(open(os.path.join(K, 'Data/kervan/kartlar.json'), encoding='utf-8'))
tab, idx = [], {}
def s(x):
    x = x.replace(' ', ' ').strip()
    if x not in idx: idx[x] = len(tab); tab.append(x)
    return idx[x]
regs = S['regKeys']; tipler = sorted({j['type'] for j in S['seferler']}); acil = sorted({j.get('acil') or '' for j in S['seferler']})
sat, kart = [], []
for j in S['seferler']:
    sat.append('{%d,%d,%d,%d,%d,%d,%d}' % (j['n'], tipler.index(j['type']), regs.index(j['reg']),
        ['sabah','ogle','aksam','gece'].index(j['tod']), j['fee'], acil.index(j.get('acil') or ''),
        (1 if j.get('kl80') else 0) | (2 if j.get('night') else 0) | (4 if j.get('rain') else 0) | (8 if j.get('mud') else 0) | ({'polis':16,'jandarma':32}.get(j.get('refakat') or '', 0)) | (64 if j.get('windHold') else 0)))
satir = []
for lg in ('tr', 'en'):
    for i, k in enumerate(C[lg]['kart']):
        satir.append('{%d,%d,%d,%d}' % (i, 0 if lg == 'tr' else 1, s(k['b']), s(k['a'])))
        for a, b, c in k['s']:
            kart.append('{%d,%d,%d,%d,%d}' % (i, 0 if lg == 'tr' else 1, s(a), s(b), 1 if 'neg' in c else (2 if 'pos' in c else 0)))
ui = {k: [s(C['tr'][k]), s(C['en'][k])] for k in ('free','career','start','sub','freeDesc','total','km','done','fullT')}
# Nasıl Oynanır (Klasik openHelp: HELP kartları + KEYS satırları; Tools/kervan_yardim.js)
Y = json.load(open(os.path.join(K, 'Data/kervan/yardim.json'), encoding='utf-8'))
# oyun içinde başka uygulamanın adı geçmez; Klasik'ten yeniden okununca geri gelirse burada durur
for _ad in ('Spotify', 'YouTube', 'Apple Music'):
    assert _ad not in json.dumps(Y, ensure_ascii=False), 'yardim.json: uygulama adı var: ' + _ad
yard = []
for d, lg in enumerate(('tr', 'en')):
    for a, b in Y[lg]['ipucu']: yard.append('{%d,0,%d,%d}' % (d, s(a), s(b)))
    for a, b in Y[lg]['tus']: yard.append('{%d,1,%d,%d}' % (d, s(a), s(b)))
yui = [[s(Y['tr'][k]), s(Y['en'][k])] for k in ('help', 'keys')]
# hız sınırı (Klasik baseLimit + dunya.js kent kesimi) ve EDS kameraları, Marmara; Tools/kervan_limit.js → limit-marmara.json
LM = json.load(open(os.path.join(K, 'Data/kervan/limit-marmara.json'), encoding='utf-8'))
lim = ['{%.1ff,%.1ff,%d}' % (g['p'][0], g['p'][1], g['lim']) for g in LM['limit']]
eds = ['{%.1ff,%.1ff}' % tuple(g['p']) for g in LM['cams']]
def esc(x): return x.replace('\\', '\\\\').replace('"', '\\"')
o = ['// ÜRETİLDİ: Tools/kervan_sefer_h.py (kaynak: Klasik Kervan Yolu). Elle düzenleme.', '#pragma once', '#include "CoreMinimal.h"',
     'struct FKsSefer { int16 N; uint8 Tip, Bolge, Saat; int32 Ucret; uint8 Acil; uint8 Bayrak; };',
     'struct FKsBas { int16 N; uint8 Dil; int32 Baslik, Alt; };', 'struct FKsSatir { int16 N; uint8 Dil; int32 Etiket, Deger; uint8 Renk; };',
     'static const TCHAR* GKsTip[] = {%s};' % ','.join('TEXT("%s")' % t for t in tipler),
     'static const TCHAR* GKsBolge[] = {%s};' % ','.join('TEXT("%s")' % t for t in regs),
     'static const TCHAR* GKsAcil[] = {%s};' % ','.join('TEXT("%s")' % t for t in acil),
     'static const int32 GKsUi[][2] = {%s}; // %s' % (','.join('{%d,%d}' % tuple(v) for v in ui.values()), ' '.join(ui.keys())),
     'struct FKsYardim { uint8 Dil, Tur; int32 A, B; }; // Tur 0: ipucu kartı (başlık, metin), 1: tuş satırı (tuş, iş)',
     'static const int32 GKsYardimUi[][2] = {%s}; // help keys' % ','.join('{%d,%d}' % tuple(v) for v in yui),
     'static const TCHAR* GKsStr[] = {']
o += ['TEXT("%s"),' % esc(x) for x in tab]
o += ['};', 'static const FKsSefer GKsSefer[] = {' + ','.join(sat) + '};',
      'static const FKsBas GKsBas[] = {' + ','.join(satir) + '};',
      'static const FKsSatir GKsSatir[] = {' + ','.join(kart) + '};', 'static const int32 GKsSeferSay = %d;' % len(sat),
      'static const FKsYardim GKsYardim[] = {' + ','.join(yard) + '};',
      '// Marmara: Klasik baseLimit(i) değişim noktaları (X kuzey, Y doğu m; Modern rotaya izdüşürülür) ve EDS kameraları (CAMS)',
      'struct FKsLimit { float X, Y; int32 Lim; }; struct FKsNokta { float X, Y; };',
      'static const FKsLimit GKsLimit[] = {' + ','.join(lim) + '};',
      'static const FKsNokta GKsEds[] = {' + ','.join(eds) + '};']
open(os.path.join(K, '../Source/AyazUnreal/KervanSefer.h'), 'w', encoding='utf-8').write('\n'.join(o) + '\n')
print(len(lim), 'sınır,', len(eds), 'EDS,', len(yard), 'yardım satırı,', len(sat), 'sefer,', len(tab), 'metin,', len(kart), 'kart satırı; tipler', tipler, 'acil', acil, 'ui', list(ui))
