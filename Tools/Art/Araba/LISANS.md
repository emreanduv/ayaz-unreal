# Gerçek araç modelleri (trafik)
- "Generic passenger car pack" — comrade1280 (Sketchfab), CC Attribution 4.0 — https://sketchfab.com/3d-models/20f9af9b8a404d5cb022ac6fe87f21f5
  Markasız, logosuz genel araçlar. Tools/sketchfab_cek.py ile indirildi, Claude tarafından araç başına tek GLB'ye ayrıldı (gövde + camlar + tekerler).
  Oyunda Yardım → Lisanslar ve kaynaklar'da isim verilir (CC-BY şartı).
- `araba_refakat.glb`: aynı paketteki pikabın (`araba_pikap.glb`, comrade1280, CC Attribution 4.0) beyaz boyalı hâli; yalnız gövde dokusunun rengi değişti, dokular küçültüldü (`kaynak/refakat_beyaz.py`). Refakat kamyoneti.
- `tir_cekici.glb`: kanat tırı çekicisi, kendi Blender modelimiz (emreanduv/kervan-yolu `araclar/tir/tir.py` → `www/model/tir.glb`, markasız); 23 Aralık 2026'da tek örgüye birleştirildi. Lisans: kendi çizimimiz.
- `dorse_on.glb`, `dorse_arka.glb`, `dorse_teker.glb`: kasa dorsesinin çeliği, kendi Blender modelimiz (emreanduv/kervan-yolu `araclar/dorse/dorse.py` → `www/model/dorse.glb`, markasız); 23 Aralık 2026'da üç parçaya ayrıldı. Lisans: kendi çizimimiz.
- `kule_segment.glb`, `kule_eyer.glb`, `kule_kayis.glb`: türbin kule segmenti, eyerleri ve kayışları, kendi Blender modelimiz (`kaynak/kule.py` ve `kaynak/kule_doku.py`; ölçüler emreanduv/kervan-yolu `www/index.html` `kule` grubu, markasız), 25 Aralık 2026. Branda yazısı Barlow Condensed (SIL OFL 1.1) ile dokuya çizildi, yazı tipi dosyası pakete girmez. Lisans: kendi çizimimiz.
