# Kervan Yolu verisi (Marmara: Bandırma Limanı → rüzgâr sahası)

Altın kural: bu dosyalar kervan-yolu reposundan (`www/veri/*-marmara.js`) aynen alınmıştır, yeniden çekilmez.
- rota: OpenStreetMap katkıcıları (ODbL) üzerinden OSRM sürüş rotası; yükseklik SRTM 1" (NASA/USGS, kamu malı)
- dem: SRTM 1" (OpenTopoData srtm30m), 200 m ızgara
- bina, res: OpenStreetMap katkıcıları (ODbL), Overpass API

`python3 Tools/kervan_hazirla.py` → `Source/AyazUnreal/KervanVeri.h`
