# İSTANBUL TURU (Unreal) — Yol haritası (öncelikli)

Midtown Madness 2 ruhunda, gerçek İstanbul'da açık şehir sürüşü. Kod: Source/AyazUnreal/Tur.cpp / Tur.h. Bir Mr. Anduv! yapımıdır.
Otomatik görev pusulası: her çalışma **tek bir maddeyi** bitirir, işaretler, günlüğe bir satır yazar.
Akış: kod → özel `emreanduv/mranduv-studio` deposunda `tetik/ayaz-mac` (Mac'te derleme + otomatik ekran görüntüleri, o depoda `ci-ayaz-mac` dalı `shots/`) → görüntüleri kontrol et → `tetik/ayaz-ios` (TestFlight, iç grup otomatik). Bu depo herkese açık olduğu için kendi makinelerimizde çalışan işler burada değil, mranduv-studio'da durur.
Gerçek veri: `Tools/Data/*.json.gz` (OSM/ODbL, GitHub sunucusunda `Tools/osm_cek.py` ile çekilir; bu ortamdan Overpass'a erişilmez).

## AYAZ, ŞEHİR TURU'NUN ÇİZİMİYLE (Emre, 11 Ara: "şehir turundaki çizimleri, çizim tekniğini ve mantığını Ayaz'da da kullanalım")
Ayaz'ın Unreal kodu (Shooter.cpp: AAyazFighter, ağır çekim, shootdodge; Game.cpp: AAyazGameMode) bu projede duruyor ama eski, kutudan kurulan ACity'de yaşıyor. Hedef: Ayaz'ı Şehir Turu'nun gerçek İstanbul'una taşımak.
Taşınacaklar (Şehir Turu → Ayaz):
- Şehir: ATurHarita (OSM/ODbL gerçek sokaklar, binalar, Galata Kulesi, Karaköy, T1 tramvayı, Arnavut kaldırımı). Ayaz'ın Karaköy/Tünel sahnesi gerçek sokakta geçer.
- Hazır gerçek modeller: Poly Haven donatı/doğa (CC0), Sketchfab markasız araçlar (CC-BY, jenerikte isim), Quaternius iskeletli insanlar (SK_UAL + A_Armature_* hareketleri).
- Işık ve hava: Lumen, hacimli bulut, sis; Ayaz için gece + kar (Şehir Turu'nun gök/sis hattı, gece ayarı).
- Hat: make_content.py / make_chars.py, mranduv-studio `tetik/ayaz-mac` (ekran görüntüsü) → `tetik/ayaz-ios` (TestFlight).
Adımlar:
1. [~] (11-12 Ara) Önizleme Şehir Turu menüsünde ("Önizleme: Ayaz"); antrepo gerçek Poly Haven sandık/varil/koli/lamba ile, kutu kalmadı. Kalan: AAyazGameMode'u ACity yerine ATurHarita üstünde açmak (Karaköy başlangıç noktası, gece, kar). Ekran görüntüsünde gerçek sokakta Ayaz.
2. [x] (12 Ara) Ayaz ve düşmanlar Mixamo gerçekçi insanları: Leonard (Ayaz), James, Remy + 11 hareket; ham dosyalar mranduv-studio assets/mixamo (Adobe şartı, açık depoya girmez), iş akışı kopyalar. Emre: "çizimler Max Payne 1'den daha gerçekçi". Eski not: Quaternius iskeletli insanlarla (Kaptan Mecit 3 hareket dersi: adım hızı = yürüme hızı).
2b. [~] (12 Ara gece) Elde gerçek tabanca ve pompalı (Quaternius CC0 SM_Pistol/SM_Shotgun); silah her karede Mixamo avucunun gerçek eksenine oturur (bilek → işaret parmağı kökü). Namlu ışığı silahın ucunda, kahramanı yakmaz. Shootdodge Max Payne usulü: gövde kalçadan döner, havada yatay süzülür, sırtüstü iner, Mixamo "Getting Up From Back" ile ~1,7 sn'de kalkar (Emre: "lap diye denize atlar gibi" şikâyeti). CI her derlemede atlayış/yer/kalkış görüntüsü alır, `SilahTani()` soket ölçüsü yazar. Namlu alevi (ışıklı koni) ve kovan silahın sürgüsünden. Kalan: Leonard'a uzun palto katmanı.
3. [ ] Prolog bölümü (senaryo kitabı: Karaköy Tünel, Selim'in ölümü), çizgi roman panelleri, ağır çekim + shootdodge dokunmatikte.
4. [ ] Ayrı uygulama olarak paketleme (Ayaz adı, kendi paket kimliği; "Tek isim" kuralı), dil sorusu, serbest mod ilk sekme, Bir Mr. Anduv! yapımıdır., mola + ses koruyucu.
Konu kelimeleri oyunda yazı olarak geçmez; marka ve tabelalar yalnız Mr. Anduv! seti.

## KARAR (Emre, 7 Ara): İstanbul Turu rafta, Kervan Yolu Klasik + Modern
- İstanbul Turu / Midtown Madness rafa kalktı (kod burada durur, otomatik görev durduruldu). Bir gün canlandırılabilir.
- Kervan Yolu iki sürüm: web = **Klasik**, Unreal = **Modern**. Açılış: dil → Klasik/Modern (Kaptan Mecit gibi).
- **Birebir aynılık:** senaryo, bölüm, görev, telsiz, rota, kurallar iki sürümde aynıdır; tek fark çizim. İçeriğin tek kaynağı kervan-yolu `www/` verisi; Unreal tarafı `Tools/kervan_hazirla.py` ile oradan üretir, elle içerik yazılmaz.
- Sıra: önce ayrı geliştir (Modern, Klasik'e bölüm bölüm yetişir, eşlik listesiyle), birleştirme (tek uygulama, Klasik WebBrowser içinde) en son.

## KERVAN KURALI (Emre, 7 Ara)
Unreal'daki Kervan Yolu bölümü, web Kervan Yolu'nun asıl tasarımının Unreal karşılığıdır: kafadan ekleme/çıkarma yok. Yeni öğe ancak web Kervan Yolu'nda varsa gelir (kaynak: emreanduv/kervan-yolu www/). Yol kenarındaki rastgele yayalar kaldırıldı.

## ALTIN KURAL — "AMERİKA'YI YENİDEN KEŞFETMEYE GEREK YOK" (Emre, 2 Ara)
Bir sorun evrenin başka bir ürününde çözüldüyse sıfırdan çözülmez, oradaki çözüm alınır. Her yeni iş önce şu tabloya bakar:
- İnsan/karakter görünümü ve hareketi → **Kaptan Mecit 3** (iskelet + gerçek hareket, adım hızı yürüme hızına bağlı; kutudan adam yok). Burada: Quaternius iskeletli insanlar (`/Game/Gen/Chars`, SK_UAL + kıyafet + saç, A_Armature_* hareketleri), Ayaz'daki `Shooter.cpp` kurulumu.
- Yaya–araç ilişkisi → **Kervan Yolu** (`www/js/genis.js` köylüler: yol kenarında yaşar, araç geçerken döner bakar) + Midtown Madness 2 (araç üstüne gelirse yana atlar; kaçamazsa savrulur, araç içinden geçmez).
- Yeni bir soruna başlamadan önce: emreanduv repolarında (kervan-yolu, kaptan-mecit, ayaz, ayaz-noir, demir-kagni…) aynı sorun aranır; bulunan çözüm buraya bir satır olarak eklenir.

## Sıradaki maddeler
0. [ ] SON SINAV (Emre, 7 Ara): 1 hafta (14 Ara'ya kadar), Bandırma yolunda 300 m'lik vitrin sahnesi, yöntem değişikliği: koddan kutu yerine hazır gerçek modeller. Geçemezse Unreal rafa kalkar, enerji web oyunlarına (Kervan Yolu) döner.
   - Doğa/donatı (hesapsız): Poly Haven grass_medium_01/02 (Nanite, gür çim), nettle_plant, fern_02, modular_electricity_poles, concrete_road_barrier, street_lamp_01, modular_chainlink_fence; ambientCG asfalt/toprak/çakıl dokuları; Lumen + sis + renk ayarı; ıslak asfalt seçeneği
   - Araçlar: Sketchfab CC0/CC-BY gerçek tır, dorse ve otomobil modelleri (CC-BY → jenerikte isim) — Emre'nin kilidi: Sketchfab ücretsiz hesap API anahtarı, GitHub repo sırrı SKETCHFAB_TOKEN; indirme Mac koşucusunda
   - İnsanlar: Mixamo gerçekçi karakterler + hareketler (Emre'nin Adobe girişi, tarayıcıdan)
   - 7 Ara akşam: Sketchfab anahtarı çalışıyor (hesap emreanduvart); 9 markasız gerçek araç (CC-BY, comrade1280) trafikte — fark net (k03_yol: gerçek cip yanında kutu araç). Çim öbekleri çok küçük/seyrek kaldı. Sıradaki: oyuncu araçları gerçek modelle (suv/minivan/arazi), çim yoğunluğu ve boyu, Mixamo insanlar (Emre giriş yaptı), vitrin sahnesi kamerası
   - Ölçüt: aynı kareden Baron ekran görüntüsü ve web Kervan Yolu ile yan yana; kararı Emre verir
0. [ ] KERVAN YOLU UNREAL (Emre, 7 Ara: "en son güncel sürüme göre Unreal'da yine bir bölüm"). Kaynak: kervan-yolu 1.3.3. 1.0.26'da yapılan: kanat tırı birebir (kırmızı çekici, 73 m uzayan dorse, 70 m kanat, döner boji, dorse kinematiği, kanat ucu süpürmesi), eskort, telsiz (Emre'nin sesi, 14 anons), 50 km/sa. Sıradaki (Kervan Yolu'ndan aynen): hemzemin geçit, kanat ucu kırmızı bantlarının dikili türbinlerde de olması, gece ve kabin camında yağmur, havalı fren sesi, teslim fotoğrafı, yol etüdü (etut.js engelleri), diğer bölgeler (Ege, Trakya…), sonra kervan-yolu/unreal ayrı uygulama olarak paketleme
0. [ ] EN BÜYÜK ÖNCELİK — SANAT GEÇİŞİ (Emre, 3 Ara: "Unreal hali web Kervan Yolu'ndan nasıl daha iyi olmaz"). Teşhis: motor değil içerik; dünya hâlâ küp/silindirden kuruluyor, Unreal'ın gerçekçi ışığı ilkel şekilleri daha da ele veriyor. Ölçüt: her adımda aynı yerden web Kervan Yolu ile yan yana ekran görüntüsü; Unreal geride kalan hiçbir başlıkta ilerlenmez.
   Durum (3 Ara öğleden sonra): hat kuruldu — Poly Haven FBX → make_chars.py (Nanite + telefonda %1.5–6 yedek örgü, yaprak için maskeli çift yüzlü ana malzeme) → ATurHarita::Doga() örnekleme; hacimli bulutlar Mac'te çalışıyor (güzel). Sorunlar: (a) island_tree_02 yaprakları görünmüyor (maskeli Nanite? alfa dokusu?), (b) shrub_02/04 ve weed_plant_02 dosyalarında birden çok varyant tek örgüde birleşiyor, kuru/çıplak görünümlü, (c) Kervan FPS 46 → 32 (bulut + Nanite maskeli yaprak). Sıradaki: yeşil türler (nettle_plant, fern_02, grass_medium_02 Nanite), combine_meshes kapalı varyant ayırma, yaprak maskesi düzeltme, bulut yalnız Mac Yüksek ayarda; TestFlight'a görünür kazanç olunca.
   Durum (4 Ara, 1.0.25): (a) ✔ yapraklar görünüyor (16 bit alfa → 8 bit, Nanite alan koruma yapraklı türlerde, ağaç yedek örgüsü %4), (c) ✔ bulut ışın adımları yarıya → Kervan 32.2 → 40.4 FPS, İstanbul 38.4. Kalan sıradaki: (b) combine_meshes kapalı varyant ayırma (shrub_02/04, weed_plant_02), yeşil türler (nettle_plant, fern_02, grass_medium_02), sonra 2–6.
   1. Gerçek 3B modeller (CC0, ücretsiz): Poly Haven ağaç/çalı/kaya/çit/direk modelleri, Quaternius doğa ve araç paketleri → FBX/glTF ile make_chars.py hattından içe alma
   2. Çim ve çalı örtüsü: arazide binlerce örnekli çim öbeği, taş, çalı (HISM), mesafeyle seyrelen
   3. Arazi malzemesi: Poly Haven/ambientCG çim-toprak-kaya katmanları, eğime ve yola göre karışım, yol kenarında toprak/çakıl geçişi
   4. Gökyüzü: hacimli bulutlar, Kervan Yolu'nun gök/sis tonu, Mac'te Lumen
   5. Araçlar: yuvarlatılmış gerçek oranlı gövdeler (Kervan Yolu araç profilleri birebir), jant/lastik ayrıntısı
   6. Köy evleri, tabelalar, çay ocağı: Kervan Yolu'ndaki köy ögeleri birebir
0. [ ] ÖNCELİK (Emre, 3 Ara): Kervan Yolu bölümünde görsel çıta web Kervan Yolu'nun gerisinde ("çizimler ondan gerçekçi", sürüş hissi Unreal'da daha iyi) → altın kural: Kervan Yolu'nun görsel öğeleri (renk paleti, ağaç/çalı türleri, köy evleri, tabelalar, gökyüzü/sis tonu, tarla dokuları) birebir Unreal'a; araç modelleri yuvarlatılmış gövde, gerçek oranlar
0. [ ] Mac CI'da İstanbul FPS 38.4 → 34.5'e indi (3 Ara sabah, İstanbul kodu değişmedi; koşucu yükü mü kontrol et)
0. [ ] Yayalar: Quaternius kıyafetleri ortaçağ (yelek/çıplak kol-bacak) → CC0 modern şehir kıyafeti seti (gömlek, mont, pantolon, etek, başörtüsü), kadın beden; yakın plan kontrol görüntüsü
0. [ ] ÖNCELİK (Emre'nin Baron ekran görüntüsü, 3 Ara): yetişkin atmosfer çıtası → hava durumu (yağmur, ıslak asfalt yansıması ve su birikintileri, bulutlu gök, sis), sokak kirliliği (yol yamaları, çatlak, rögar, çöp kutusu, bariyer), insanlarda koyu gerçekçi şehir giysileri (mont, palto). (oyunun türü şehir turu olarak kalır; tür değişikliği Emre'nin kararı)
0. [x] (1.0.23: 1. adım bitti; kalan: tır + uzun dorse, kanat konvoyu, diğer bölgeler) ÖNCELİK (Emre, 3 Ara: "arabalardan devam"): Kervan Yolu bölümü Unreal'da (altın kural: Kervan Yolu'nun gerçek rotası/DEM'i ve iş mantığı alınır, yeniden yazılmaz) → ilk bölüm Marmara: Bandırma Limanı → Edincik RES sahası; OSM yolu + Copernicus DEM arazisi (GitHub sunucusunda çekilir), 1. adım (Emre'nin önerisi): ekibi sahaya taşıyan 4x4 SUV (Duster tipi) ve yedek parça taşıyan panelvan (Doblo tipi; oyunda marka adı yok), İstanbul Turu sürüş fiziğiyle; Kervan Yolu'nun SUV/pikap gövde profilleri alınır; tır+kanat konvoyu yolda trafik olarak görünür. 2. adım: tır + uzun dorse (eklemli sürüş), kanat yükü, köylüler/çay ocağı/hemzemin geçit Kervan Yolu'ndan; İstanbul Turu menüsünde ayrı mod, garajda tır
0. [x] ÖNCELİK (Emre, 2 Ara): "tahta kollu tahta bacaklı insanlar" ve "araba adamın içinden geçti" → altın kurala göre Kaptan Mecit/Ayaz iskeletli insanları + Kervan Yolu/MM2 yaya davranışı
0. [x] ÖNCELİK (Emre'nin ekran görüntüsü, 2 Ara gece): yollar arasındaki geniş boş taş meydanlar ıssız duruyor → boş arsalara gerçek OSM binalarını yükseltilmiş sınırla ekle (telefon için uzakta sade), kalan boşluklara çim/ağaçlık/otopark/çocuk parkı gibi gerçekçi dolgu; zemin dokusunu bölgeye göre çeşitlendir (Arnavut kaldırımı yalnız tarihî meydanlarda)
0. [x] ÖNCELİK (Emre'nin test notu, 2 Ara): araçlar bina duvarlarının içinden geçiyor → bina izleriyle çarpışma (oyuncu, trafik, polis, rakipler); yol ızgarası gibi bina ızgarası, döndürülmüş dikdörtgen testi, duvara çarpınca sekme + hasar sesi. Ardından testte görülen diğer "eksik gedik" (havada/iç içe nesneler, kaldırıma gömülen araçlar) taranıp düzeltilir
1. [x] OSM-A: ana cadde ağı (primary/secondary/tertiary + köprüler) ve gerçek kıyı çizgisi → `Tools/osm_hazirla.py` ile C++ veri başlığı üret, elle girilmiş GDug/GYol/GKara yerine kullan; simgeler ve parkurlar en yakın düğüme bağlanır
2. [x] OSM-B: bina izleri gerçek taban şekli ve kat/yükseklikle (yollara 150 m içi), uzakta basit bloklar; telefonda kare hızı korunur
3. [x] Yol yüzeyi: üst üste binen asfalt/kavşak parçalarının titreşmesi ve telefonda lekeli gölge (tek parça yol şeridi, gölge düzeltmesi)
4. [ ] (ilk tur yapıldı: köşe/ayna/kavis) Araç modelleri yetişkin kalitesine — devam: kutu görünümü bitir (pah kırılmış kaporta, çamurluk kavisleri, yan aynalar, kapı çizgileri, cam çerçeveleri, jant ayrıntısı, metalik boya); Devrim arka görünüşü (arkadan iki küre gibi görünen çamurluklar → düzgün arka panel, stoplar, tampon); diğer araçların ayrıntısı
5. [ ] (rötuş) Vitrin camlarındaki gürültülü yansıma (telefon)
6. [x] Simgeler gerçek ölçü ve biçimde (1.0.21; kalan rötuş: Kız Kulesi, Sirkeci Garı, Beyazıt Kulesi ayrıntısı): Galata Kulesi, Ayasofya, Sultanahmet, Süleymaniye, Dolmabahçe, Kız Kulesi
7. [x] (1.0.21; rötuş: cami ışıklandırması, köprü ışıkları, vapur pencereleri) Günün saatleri: sabah / gün batımı / gece (fenerler, cami aydınlatmaları, köprü ışıkları)
8. [x] Ara sokaklar (tüm oyun alanı, 480 km), çalışan trafik ışıkları, yayalar, vapurlar
9. [ ] Tur (Circuit) modu ve yeni parkurlar
10. [ ] Anadolu yakası: Üsküdar–Kadıköy ve köprü bağlantısı
11. [ ] Android (Play iç test) ve Steam (Mac/Windows) paket hattı

## Ana gövde notu (2 Ara)
Emre'nin isteği: ana gövde eksiksiz; otomasyon yalnız rötuş ve yeni özellik yapar, ana gövdeyi bozmaz. Her turda Mac FPS kaydı (`ci/4_run.log` içinde "TUR performans") 1.0.18'deki 38 FPS'in altına düşmemeli; düşerse önce performans düzeltilir.

## Günlük
- 2026-12-26 — 1.0.132 TestFlight (Mac ci 47, iOS 32): Kervan sahasında Klasik `saha.js` gibi kule tabanında üç kişilik montaj ekibi ve vincin önünde ikinci işaretçi (sefer 2'nin eksiği); bu derleme 26 Aralık'taki kule montajı, halatlı görevli, vinç sesi, refakat, liman evrakı, keşif, güzergâh etüdü ve gece lambalarını da ilk kez TestFlight'a taşıdı.
- 2026-12-25 — 1.0.128 TestFlight (Mac ci 43, iOS 28): Kervan trafiği Klasik `trafficStep` gibi doğar ve kalkar: aynı anda en çok 4 (telefon) / 5 araç, tır hızlıyken 4–11 sn'de bir 286–482 m önde karşı şeritte, Serbest'te de yalnız karşıdan; sefer başında yol boş (ilk doğum 3 sn); tırın 60 m gerisinde kalan araç kalkar.
- 2026-12-24 — 1.0.125 TestFlight (Mac ci 40, iOS 25): Kervan sefer 1 drone taraması (Klasik `startDrone` + `tapScene`): TESLİM ET'ten sonra drone yükün çevresinde döner, kasa başına iki işaret, yük hasarına göre 0–3 hasarlı; dokununca "Temiz" / "Hasar tespit edildi", hepsi taranınca sonuç; sonuç süresi teslim süresi (Klasik `r_time`).
- 2026-12-23 — 1.0.124 TestFlight (Mac ci 35, iOS 24): Kervan sefer 1 teslim halkası (Klasik `ring` + `ringBeam`): sahada yeşil halka ve ışık sütunu, 150 m'de "Hedefe az kaldı", halkada "Teslim alanında dur", durunca TESLİM ET; mini haritada yeşil hedef; telsiz altyazısı görev çubuğunun altına indi; kasa seferinde sonuç başlığı "Sefer Raporu". Drone ve rapor sıradaki adım.
- 2026-12-22 — 1.0.120 TestFlight (Mac ci 29, iOS 20): Kervan tırın hız sınırı Klasik `curLimit` gibi: sınır web oyunundan dökülür (kent kesimleri 50, açık yol 80, rota başı/sonu 30; Kariyer'de ağır yükte 30/50), değiştiği her yerde levha, EDS kameraları Klasik'in yerinde, aşım uyarısı ve EDS cezası tırda da; telsizde merkez `m_hiz` ve refakat `hiz` sınıra bağlı. Mac Kervan 42.4 FPS.
- 2026-12-21 — 1.0.119 TestFlight (Mac ci 28, iOS 19): Kervan sefer 1 (kasa) başlangıcı: kasa dorsesi ve üç gerçek ahşap kasa (Poly Haven CC0, üretici etiketli), Klasik gibi spanzet bağlanmadan gaz kilitli, SPANZET BAĞLA düğmesi ve cırcır sesi (iki kayıt), görev çubuğu; kasa seferinde eskort yok, telsiz yalnız merkez, trafik kısa dorseye göre. Mac Kervan 42.0 FPS.
- 2026-12-20 — 1.0.118 TestFlight (Mac ci 26, iOS 18): Kervan Nasıl Oynanır ekranı (Klasik `openHelp`): moladan ve Ayarlar'dan açılır, Klasik'in 26 ipucu kartı ve Klavye satırları TR+EN web oyunundan üretilir (`Tools/kervan_yardim.js`), sürükleyerek/tekerlekle/tuşla kayar; son kart Modern'in "Lisanslar ve kaynaklar" metni (CC BY sahibi comrade1280 dahil) ve imza. Bölüm 0'ın son açık işi kapandı.
- 2026-12-19 — 1.0.117 TestFlight (Mac ci 24, iOS 17): Kervan mola ekranı (Klasik `pauseGame`): her zaman görünen II, Esc/P/Start ve arka plana gidince kendiliğinden mola, molada her şey durur; Devam, Yeniden Başla, Aracı yola çıkar, Ayarlar, Ana Menü (iki dokunuşla onay), ses düğmeleri; Ayarlar (dil, ses, telsiz, FM, sarsıntı ve titreşim) menüden ve moladan. Mac Kervan 42.1 FPS.
- 2026-12-18 — 1.0.116 TestFlight (Mac ci 21, iOS 16): Kervan EDS bip sesi (Klasik `blip(900,900,.15)`; kayıt, iki çeşit, perde ±%6), sınır + 5 üstünde geçince uyarıyla birlikte çalar; Mac günlüğünde `KERVAN ses: korna 2, eds 2 kayit`.
- 2026-12-17 — 1.0.32 adayı (derlenmedi, TestFlight yok: mranduv-studio bu oturuma bağlı değildi): Kervan titreşim katmanı (Klasik `titresim.js`/`his.js`): karşı araca çarpma ve yük temasında ağır, kanat ucu darbesinde Kariyer'de orta titreşim (iPhone UIImpactFeedbackGenerator, masaüstünde oyun kolu); "Hareketi azalt" açıksa ekran sarsıntısı dörtte bir.
- 2026-12-17 — 1.0.32 adayı (derlenmedi, TestFlight yok: mranduv-studio bu oturuma bağlı değildi): Kervan test notu (arabalar içimizden geçiyor): oyuncu karşı şeride taşınınca karşı araç durur, bir kez korna çalar (gerçek kayıt, GGBotNet CC0, iki çeşit), "Karşı şeritte araç var! Sağ şeride geç" uyarısı (Klasik `c.brake`/`c.honk`).
- 2026-12-16 — 1.0.32 adayı (derlenmedi, TestFlight yok: zamanlanmış çalışmaya mranduv-studio bağlı değildi): Kervan test notu (arabalar içimizden geçiyor): Klasik çarpışma kuralı; çekiciye çarpan ya da dorse/yüke değen araç 3 sn durur, üstünde kırmızı "!", `t_crashCar`/`t_sweep` uyarısı, Kariyer'de yük hasarı ve 4.000 ₺ ceza, sonuçta "Trafik cezası" ve "Yük durumu".
- 2026-12-15 — 1.0.32 adayı (derlenmedi, TestFlight yok: zamanlanmış çalışmaya mranduv-studio bağlı değildi): Kervan test notu (arabalar içimizden geçiyor): Klasik `vir` geldi; araç virajın dibindeyse kanada yol verirken yol ekseninden 6,6 m'ye (banket) çekilir, viraj ilerideyse 130 m'den önce yavaşlar; yol veren araç 2 m/s altında dörtlü yakar (Klasik `vehAnim`).
- 2026-12-12 — 1.0.32 adayı (derlenmedi, TestFlight yok: mranduv-studio erişimi yine yoktu): Kervan test notu (arabalar içimizden geçiyor): trafik artık kanat dorsesini ve eskortu da görüyor, arkasında duruyor; karşı araç Klasik'teki gibi tıra yol veriyor (170 m'de 1,9 m sağa çekilir, yavaş geçer).
- 2026-12-11 — 1.0.32 adayı (derlenmedi, TestFlight yok: mranduv-studio erişimi yine yoktu): Kervan test notu (ekip hızı): ekip/servis fiziği Klasik'teki gibi (130/112 km/sa, fren 9 m/s²), Klasik hız sınırları (30/80) levha + uyarıyla, yolda hız levhaları ve iki EDS kamerası, ekipte yolcu konforu ve sonuç satırı.
- 2026-12-10 — 1.0.32 adayı (derlenmedi, TestFlight yok: çalışmada mranduv-studio erişimi yoktu): Kervan test notu (gökyüzü): iPhone'da üstü kara gök için telefona özel ışıklı gök örtüsü (öğle/gün batımı/gece renkleri, gölgesiz), Mac'te `-GokTavan` ile denenir.
- 2026-12-09 — 1.0.31 TestFlight: Kervan test notu (arazi): zemin renkleri Klasik'in Marmara paletinden (kum sarısı/anız kalktı, zeytin yeşili tarlalar), tarla hücreleri ızgaraya hizalı (zikzak kenar yok), ince/kaba pafta dikişi kapatıldı; 1.0.30'daki park düzeltmesi Mac'te doğrulandı. Mac Kervan 42.4 FPS.
- 2026-12-08 — 1.0.29 TestFlight: Kervan test notları: trafik oyuncu aracının gövdesine bakıp durur (menü ve sonuç dahil), ışınlanmada kamera gecikmesi sıfırlanır (menüde deniz karesi yok), mini harita opak + çerçeve, beşik çatı alınları derlendi (CatiKapat hatası düzeltildi); türbin konumları gerçek OSM verisi (en yakın 75 m). Mac Kervan 42.3 FPS.
- 2026-12-07 — 1.0.27 TestFlight (son sınav ara sürümü): Kervan bölümünde trafik, ekip/servis araçları ve eskort gerçek modellerle (Sketchfab CC-BY markasız, comrade1280), gür çim/ısırgan/eğrelti; Emre'nin notuyla yol kenarındaki rastgele yayalar kaldırıldı (KERVAN KURALI). Mac: İstanbul 38.9, Kervan 42.4 FPS.
- 2026-12-07 — 1.0.28 TestFlight: İstanbul Turu rafta; uygulama doğrudan Kervan Yolu Modern açılır. Serbest/Kariyer sekmeleri; 1923 seferlik kariyer kartı Klasik'in kendi metinleriyle (KervanSefer.h). Kariyer seferleri Modern'de kuruldukça açılır (KERVAN-ESLIK.md). Mac Kervan 33 FPS.
- 2026-12-07 — 1.0.26 TestFlight: Kervan Yolu bölümüne kanat tırı (Kervan Yolu 1.3.3'ten birebir): kırmızı KERVAN YOLU çekicisi, 73 m uzayan kanat dorsesi + 70 m kanat (uçta kırmızı bantlar), döner arka boji, gerçek dorse kinematiği, kanat ucu teması sayacı, önde sarı lambalı eskort, telsiz anonsları Emre'nin sesiyle (viraj, dar viraj, yokuş, iniş, karşı araç, hız, şantiye, teslim) + altyazı, 50 km/sa levhası. Mac: İstanbul 39.6, Kervan 40.4 FPS.
- 2026-12-04 — 1.0.25 TestFlight: Kervan Yolu ağaç yaprakları artık görünüyor (alfa maskesi + Nanite alan koruma), çalılar dolgun; bulutlar daha hafif → Mac Kervan 32.2 → 40.4 FPS, İstanbul 38.4 FPS.
- 2026-12-03 — 1.0.24 TestFlight: Emre'nin notu "araç toprak yolun içinden geçti" düzeltildi (şantiye sekisi dolgu, araç üstünde; araç yüksekliği çizilen arazi örgüsüyle birebir, telefonda kaba paftada gömülme yok).
- 2026-12-03 — 1.0.23 TestFlight: Kervan Yolu bölümü (menüden): Bandırma Limanı → rüzgâr sahası, Kervan Yolu'nun gerçek verisiyle (OSM rota 14 km, SRTM arazi, OSM yerleşim dokusu, 28 gerçek türbin dönen kanatlarla); ekip aracı (4x4) ve servis aracı (panelvan) görevleri, yokuş fiziği, tarla direnci, köylüler. Mac: İstanbul 38.4, Kervan 52.2 FPS.
- 2026-12-02 — 1.0.22 TestFlight: boş arsalar dolduruldu (36.986 bina; OSM'de çizilmemiş sokak cephelerine 9.144 gerçekçi apartman, kalan boşluklar bahçe/beton avlu; Arnavut kaldırımı yalnız tarihî meydanlarda); ALTIN KURAL ile yayalar Kaptan Mecit/Ayaz'daki iskeletli insanlar (gerçek yürüme, sohbet, telefon, bekleme hareketleri), Kervan Yolu/MM2 davranışı (araç gelince bakar, üstüne gelirse yana atlar/yuvarlanır, kaçamazsa savrulur; araç içinden geçmez). Mac 38.9 FPS.
- 2026-12-02 — 1.0.21 TestFlight: selatin camileri gerçek ölçülerle (Süleymaniye, Sultanahmet 6 minare, Ayasofya payandalı, Yeni Cami; kasnak pencereleri, yarım kubbeler, ağırlık kuleleri, avlu+şadırvan, çok şerefeli minareler), Galata gerçek oranı (Ø16.45 m), Dolmabahçe pencereli cephe+sütunlar+salon kubbesi; saat seçimi (öğle/gün batımı/gece: sabit gece pozlaması, yanan fenerler, ışıklı pencereler, araç farı); oyuncu araçlarında jant kolu/göbek/fren diski. Mac 37.7 FPS.
- 2026-12-02 — 1.0.20 TestFlight: karada her yere sürülebilir (refüj/meydan/park; yalnız bina-ağaç-direk-deniz engel), pencereli cephe + ofis cephesi dokuları (tüm binalar), yaprak dokusu, araçlarda yuvarlatılmış kaporta/çamurluk kavisi/ayna/kapı/marşpiyel/egzoz. Örnek 430k→281k, Mac 38.5 FPS. Emre: radyo telefonda çalışıyor.
- 2026-12-02 — 1.0.19 TestFlight (yetişkin görünüm/ses): Poly Haven CC0 dokular (asfalt, parke, kiremit, kesme taş, yaprak/çim, Arnavut kaldırımı), sinematik renk + AO, doğal yaprak tonları; Mr. Anduv! FM (22 İstanbul şarkısı, menüde açılış teması, FM düğmesi/R tuşu), martı + şehir uğultusu + vapur düdüğü, lastik sesi. Mac 37.9 FPS.
- 2026-12-02 — 1.0.18 TestFlight (ana gövde): tüm semtlerde ara sokaklar (480 km, 11.483 yol), 25.202 bina, çalışan trafik ışıkları (trafik kırmızıda durur), kollu/saçlı yürüyen yayalar (araç gelince kenara çekilir), 4 vapur hattı, cami ve Galata Kulesi pencereleri; performans: hiyerarşik kırpma + gölgesiz yassı parçalar → Mac 21 → 38 FPS.
- 2026-12-02 — 1.0.17 TestFlight (kalite turu): bina/cami/ağaç/direk çarpışması, kamera duvardan geçmez, yola taşan izler küçültüldü, semt merkezlerinde ara sokaklar (200 km yol), OSM park/mezarlık/koru + 3.500 park ağacı, yaya geçidi, trafik ışığı, sokak lambası, 17.183 bina. Telefonda akıcılık Emre'nin notuyla teyit edilecek.
- 2026-12-02 — 1.0.15 TestFlight: katmanlı ağaçlar/parklar, cumbalı binalar, mahalle camileri, Taksim–Ortaköy, Süreli mod, km/sa. OSM verisi çekildi (9.252 yol, 67.177 bina). Emre: "geliştire geliştire güzel olacak".
- 2026-12-02 — 1.0.16 TestFlight: gerçek harita (OSM): 145 km cadde ağı, gerçek kıyı, 13.684 bina, 276 cami, 1.248 cadde ağacı; tek yönlüye uyan trafik; yol titreşmesi giderildi. Sonraki: ara sokaklar ve oyun alanı sınırında bina yoğunluğu, Emre'nin telefondaki performans notları.

---

# AYAZ (Unreal) — Yol haritası

Bir Mr. Anduv! yapımıdır. İstanbul'da geçen, karlı gece noir'ı; Max Payne 1–2 iskeleti, kendi evrenimizin hikâyesi.
Bu dosya otomatik çalışan haftalık görevin pusulasıdır: her çalışma **tek bir maddeyi** bitirir, işaretler ve aşağıdaki günlüğe bir satır yazar.

## Kurallar (değişmez)
- Nişan otomatik kalır; **yumuşatma/zorlaştırma Emre söyleyene kadar yapılmaz.**
- Kaynaklar yalnızca ücretsiz/açık (CC0, Poly Haven, Quaternius). Ücretli varlık yok.
- Ana ekranda "Bir Mr. Anduv! yapımıdır.", açılışta dil sorusu, ilk sekme serbest mod; 1923 imzası korunur.
- Oyun içi reklam/tabela yalnızca Mr. Anduv! markası ve oyunları.
- Konu kelimeleri ("yerli ve milli" vb.) oyunda yazı olarak geçmez.
- Her çalışma: Mac'te otomatik ekran görüntüsüyle doğrula (mranduv-studio `tetik/ayaz-mac`) → sonra TestFlight (mranduv-studio `tetik/ayaz-ios`).

## Durum
- [x] Bölüm 1 — **Köprü**: Galata Köprüsü → Kabataş kar gecesi kovalamacası (serbest sürüş + kovalamaca)
- [x] Bölüm 2 — **Antrepo**: 3 aşama, takviye, çay, şarjör, pompalı, ağır çekim, atlayış, killcam, çizgi roman kareleri
- [ ] **Bekliyor (Emre):** modern kıyafetli CC0 karakter paketi (palto, takım elbise) → gelince Ayaz/Rüstem/adamlar yeniden giydirilir
- [ ] **Bekliyor (Emre):** nişan ayarı

## Sıradaki maddeler (yukarıdan aşağıya)
1. [ ] Menüye **bölüm seçimi** (Köprü → Antrepo → …) ve kilit/ilerleme kaydı (SaveGame)
2. [ ] Antrepo: düşmanlara el bombası/molotof yerine **siperden siper koşarak kuşatma** ve çömelerek ateş; patronun ikinci fazı
3. [ ] Bölüm 3 — **Tersane (Haliç Tersanesi)**: gemi gövdesi iskelesi, vinçler, iki katlı yürüme yolları, keskin nişancı
4. [ ] Bölüm 3 çizgi roman kareleri (yeni noir kareler, oyun içi sahneden render)
5. [ ] Bölüm 4 — **Tünel (Karaköy Tüneli)**: dar koridor, raylı vagon, karanlık + fener
6. [ ] Bölüm 5 — **Final: Rüstem'in yalısı (Kuruçeşme)**: bahçe → salon → çatı; boğaz ışıkları
7. [ ] Bölümler arası **araç sahneleri**: kovalamaca mekaniğiyle bölüm geçişleri (Kabataş → Tersane yolu vb.)
8. [ ] Ses: silah başına ayrı ses, düşman bağırışları (TR), Mr. Anduv! FM'den müzik entegrasyonu
9. [ ] Mobil performans turu (iPhone'da 60 fps hedefi, LOD, ışık sayısı)
10. [ ] Steam (Mac/Windows) paketleme hazırlığı ve Android derleme hattı

## Günlük
- 2026-12-01 — Köprü + Antrepo bölümleri TestFlight'ta (iOS build 1.0.13).
