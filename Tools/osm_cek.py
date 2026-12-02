"""İstanbul Turu: OpenStreetMap (ODbL) verisini Overpass API'den çeker.
Tarihî Yarımada + Beyoğlu + Beşiktaş/Ortaköy kutusu: ana yollar, kıyı çizgisi, bina izleri (kat/yükseklik).
GitHub Actions sunucusunda çalışır; çıktı Tools/Data/ altına yazılır ve repoya işlenir."""
import json, gzip, time, sys, urllib.request, urllib.parse

KUTU = (40.990, 28.915, 41.056, 29.040)   # güney, batı, kuzey, doğu
SUNUCU = ["https://overpass-api.de/api/interpreter", "https://overpass.kumi.systems/api/interpreter", "https://overpass.private.coffee/api/interpreter"]

def sor(q):
    for s in SUNUCU:
        for d in range(3):
            try:
                v = urllib.parse.urlencode({"data": q}).encode()
                r = urllib.request.urlopen(urllib.request.Request(s, v, {"User-Agent": "MrAnduv-IstanbulTuru/1.0"}), timeout=300)
                return json.loads(r.read())
            except Exception as e:
                print("hata", s, d, e, flush=True); time.sleep(10)
    sys.exit("Overpass'a ulasilamadi")

b = "%s,%s,%s,%s" % KUTU
yol = sor(f'[out:json][timeout:240];way["highway"~"^(motorway|trunk|primary|secondary|tertiary|unclassified|residential)(_link)?$"]({b});out geom tags;')
kiyi = sor(f'[out:json][timeout:240];(way["natural"="coastline"]({b});way["natural"="water"]({b});relation["natural"="water"]({b}););out geom;')
yesil = sor(f'[out:json][timeout:240];(way["leisure"~"^(park|garden|pitch)$"]({b});way["landuse"~"^(grass|recreation_ground|cemetery|forest)$"]({b});way["natural"~"^(wood|scrub)$"]({b}););out geom tags;')
bina = sor(f'[out:json][timeout:300];way["building"]({b});out geom tags;')

def yaz(ad, veri):
    with gzip.open(f"Tools/Data/{ad}.json.gz", "wt", encoding="utf-8") as f: json.dump(veri, f, ensure_ascii=False, separators=(",", ":"))

ETK = ("leisure", "landuse", "natural", "highway", "name", "lanes", "oneway", "bridge", "tunnel", "building", "building:levels", "height", "amenity", "historic", "tourism")
def sade(r):
    out = []
    for e in r.get("elements", []):
        if "geometry" not in e: continue
        out.append({"t": {k: v for k, v in e.get("tags", {}).items() if k in ETK}, "g": [[round(p["lat"], 6), round(p["lon"], 6)] for p in e["geometry"]]})
    return out
y, k, bb = sade(yol), sade(kiyi), sade(bina)
ye = sade(yesil)
yaz("yollar", y); yaz("kiyi", k); yaz("binalar", bb); yaz("yesil", ye)
ozet = f"OpenStreetMap katkıcıları (ODbL), Overpass API, {time.strftime('%Y-%m-%d')}. Kutu {KUTU}. yol {len(y)}, kıyı/su {len(k)}, bina {len(bb)}, yeşil alan {len(ye)}"
open("Tools/Data/KAYNAK.txt", "w", encoding="utf-8").write(ozet + "\n")
print(ozet)
