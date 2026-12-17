# Efekt kayıtları (Kervan Yolu Modern) · ses kuralı G127

Bu klasördeki `.wav` dosyaları derlemede `/Game/Gen/Ses/Ses_<ad>` olarak içe aktarılır (`Tools/make_chars.py`). Her kayıt oyunda Yardım → "Lisanslar ve kaynaklar"da da anılır.

- `korna1.wav`, `korna2.wav`: car_horn_0.ogg, "Car Sound Effects Pack", GGBotNet, **CC0 1.0** (https://opengameart.org/content/car-sound-effects-pack-low-quality). Klasik'teki iki tonlu korna gibi iki vuruş: 0,25 sn + 280 ms sonra 0,31 sn (%10 pes), giriş 8 ms ve çıkış sönümü eklendi, mono, loudnorm (−16 LUFS, −1,5 dBTP), 44,1 kHz 16 bit. `korna2` bütünüyle %5 pes. Oyunda perde ±%6, iki çeşit sırayla çalar. Karşıdan gelen araç, oyuncu onun şeridine taşınınca çalar (Klasik `trafficStep` `c.honk`). Eklenme: 17 Aralık 2026.
