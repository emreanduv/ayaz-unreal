# Kervan Yolu — Klasik ↔ Modern eşlik listesi

Kural (Emre, 7 Ara 2026): iki sürüm birebir aynıdır. Senaryo, sefer, bölüm, görev, telsiz, rota ve kurallar aynı olur, yalnız çizim farklıdır.
Klasik = web (emreanduv/kervan-yolu `www/`, 1.3.3). Modern = Unreal (bu repo).
İçeriğin tek kaynağı Klasik'tir. Modern veriyi oradan üretir, elle içerik yazılmaz:
- `Tools/kervan_seferler.js`: 1923 seferin tablosu, web oyunu çalıştırılıp dökülür → `Tools/Data/kervan/seferler.json`.
- `Tools/kervan_hazirla.py`: rota, DEM, bina ve RES verisi → `KervanVeri.h`.

Oyuncuya açma kuralı (Emre, 25 Ara 2026: "birebir aynı özelliklerinin unreal engine versiyonu olarak konuşmuştuk"): bir sefer ya da sürüm test ekibine açılmadan önce bu listede o seferde oyuncunun göreceği [ ] ve [~] maddeler Emre'ye tek tek söylenir; söylenmeden "hazır" denmez.

Birleştirme (tek uygulama; açılışta dil, sonra Klasik/Modern; Klasik WebBrowser içinde açılır) en son yapılır, liste dolunca.
İşaretler: [x] Modern'de var · [~] kısmen var · [ ] yok.

## 0. Emre'nin test notları (her şeyden önce)
7 Ara, TestFlight 1.0.28 (ekran görüntüleri + 22 sn'lik ekran kaydı, ekip aracıyla sahaya varış):
- [~] Çatıların içi boş görünüyor: beşik çatının alın üçgenleri yoktu. Düzeltildi (`CatiKapat`), Mac görüntülerinde kapalı (1.0.29); iPhone'da Emre bakacak.
- [ ] Arabalar içimizden geçiyor.
  - Menüde araç İstanbul'un park noktasında, yolun ortasındaydı; banket düzeltmesi yapıldı.
  - Sürüşte de içimizden geçiyorlar: `KERVAN carpisma` günlük satırına bak (en yakın mesafe < en ise ölçü ya da Carpis hatası).
  - [~] 12 Ara: sebep bulundu: trafik yalnız çekiciye bakıyordu; 58 m'lik kanat dorsesi ve eskort trafiğe görünmüyordu, araçlar dorsenin içinden geçiyordu. Artık trafik çekici + dorse (şahmerdandan arka bojiye, dorse açısıyla) + eskort gövdesinin arkasında duruyor. Klasik `trafficStep` gibi karşıdan gelen araç dorseli tırı 170 m'de görünce şeridinden 1,9 m sağa çekiliyor, 130 m'den yakında durmadan 2,5–2,8 m/s ile geçiyor, tır 25 m geride kalınca bırakıyor (yalnız tırda; ekip/servis aracında yol vermiyor). `KERVAN carpisma` satırına gövdeye en kısa boşluk eklendi. Derlenmedi: bu çalışmada da mranduv-studio erişimi yoktu. Klasik'ten henüz gelmeyenler: virajda kanat için 6,6 m çekilme (`vir`), yol veren aracın dörtlüsü, dorseye sürtünme cezası (`t_sweep`), tır karşı şeride taşınca korna.
  - [~] 15 Ara: `vir` ve dörtlü geldi. Yol vermeye başlarken araç kendi önündeki 0–53 m'ye bakar (Klasik: 2,2 m adım, ±6 adımlık kirişler arası açı > 0,16 rad): viraj aracın dibindeyse (≤ 4 adım) kanat ucu karşı şeridi süpüreceği için yol ekseninden 6,6 m'ye çekilir, viraj ilerideyse 130 m'den önce de 2,5–2,8 m/s'ye iner. Yol veren ya da çarpışıp duran araç 2 m/s altında dört köşede turuncu dörtlü yakar (Klasik `vehAnim`, #ffa31a, 2,6 Hz). `KERVAN yolver` günlük satırı viraj sınıflarını sayar. `RotaNokta` ikili aramaya geçti (iPhone'da kare başı maliyet). Derlenmedi: zamanlanmış çalışmaya mranduv-studio bağlı değildi. Kalan: dorseye sürtünme cezası (`t_sweep`: Kariyer'de hasar + uyarı) ve tır karşı şeride taşınca korna + "Karşı şeritte araç var!" uyarısı (korna için lisanslı gerçek kayıt gerekiyor).
  - [~] 16 Ara: çarpışma kuralı Klasik `trafficStep` (hitCab / hitTr) gibi. Araç çekiciye çarparsa "Kaza! Karşıdan gelen otomobil ile çarpıştın (sağ/sol tarafta). Sağ şeritte kal", dorse ya da yük değerse `t_sweep` ("Yük karşıdan gelen otomobil aracına değdi … Virajı geniş al, yavaşla"), TR+EN, 3,2 sn uyarı kartı (artık tırda da görünür). Araç 3 sn durur, dörtlü yakar, üstünde kırmızı daire + beyaz "!" yanıp söner (Klasik `hitMark`); tır geri teper (hız × −0,15), sarsıntı ve çarpma sesi. Kariyer'de yük hasarı 6 + darbe × 0,6 (en çok %100), çekiciye çarpmada 4.000 ₺ trafik cezası; sonuçta "Trafik cezası" (EDS + kaza) ve "Yük durumu %…". Her araç bir kez sayılır. Yük noktaları Klasik'in kanat noktaları (kökten 6…70 m, 1,7/1,1/0,6 m), otomobil tavanının (2,3 + 0,4 m) üstünde kalan kanat kısmı sayılmaz; ayrıca görünen dorse gövdesi (güverte, omurga, boji). `KERVAN carpisma` satırı kaza ve yük teması sayısını yazar. Derlenmedi: zamanlanmış çalışmaya mranduv-studio yine bağlı değildi. Kalan: Klasik `titre(2)` titreşimi (Modern'de titreşim katmanı yok), tır karşı şeride taşınca korna + "Karşı şeritte araç var! Sağ şeride geç" uyarısı.
  - [~] 17 Ara: korna ve karşı şerit uyarısı Klasik `trafficStep` (`c.brake`, `c.honk`) gibi. Karşıdan gelen araç 0–90 m öndeyken oyuncu onun şeridindeyse (aracın o anki ya da asıl şerit konumuna yarı en + 1,45 m'den yakın) araç frene basıp durur; oyuncunun gövdesi orta çizgiyi geçmişse (kendi tarafına 0,9 m'den az kalmışsa) araç bir kez korna çalar ve "Karşı şeritte araç var! Sağ şeride geç" / "Oncoming traffic! Move back to the right lane" çıkar (2,5 sn'de bir). Oyuncu şeritten çıkınca ve araç 10 m'den uzaktaysa fren bırakılır. Kervan'da her araçta (tır, ekip, servis). Korna Klasik'te sentez bip (420 + 330 Hz); Modern'de ses kuralı gereği gerçek kayıt: GGBotNet "Car Sound Effects Pack" `car_horn_0.ogg` (CC0, Klasik'in motor sesiyle aynı paket), iki vuruşlu iki çeşit, perde ±%6 (`Tools/Art/Ses/korna1–2.wav`, `LISANSLAR-SES.md`; `make_chars.py` `/Game/Gen/Ses`'e aktarır). `KERVAN carpisma` satırı korna sayısını da yazar. Derlenmedi: mranduv-studio bu oturuma da bağlı değildi; Mac derlemesinde `AYAZ ses: 2 kayit` satırına bakılacak. Kalan: Klasik `titre(2)` titreşimi (Modern'de titreşim katmanı yok); Yardım → "Lisanslar ve kaynaklar" ekranı Modern'de henüz yok (1. bölüm).
  - [~] 17 Ara (2): titreşim katmanı geldi (Klasik `titresim.js` + `his.js` karşılığı, `Titresim.cpp`). Tek kapı `KvTitre`: ayar kapalıysa titretmez, 140 ms içinde ikinci istek gitmez. iPhone'da `UIImpactFeedbackGenerator` (Klasik Capacitor Haptics ile aynı eşikler: 25 ms altı hafif, 70 altı orta, üstü ağır), masaüstünde bağlı oyun kolu (0,35 / 0,6 / 1). Karşı araca çarpma ve yük teması Klasik `titre(2)` gibi ağır vuruş; kanat ucu engele değince Kariyer'de darbe 1,5 m/s üstündeyse Klasik `bladeHit` + `HIS.vur(0,18 + imp·1,4/10)` gibi 18 + s·50 ms. Ekran sarsıntısı cihazda "Hareketi azalt" açıksa dörtte bire iner (Klasik `his.js`). `KERVAN carpisma` satırı titreşim sayısını yazar; her vuruş `KERVAN titresim … ms` satırı bırakır. Derlenmedi: mranduv-studio bu oturuma da bağlı değildi; iPhone'da karşı araca çarpınca telefon titremeli. Kalan: Ayarlar'da "Sarsıntı ve titreşim" Açık/Kapalı satırı (`bHis`, Ayarlar ekranıyla gelecek, 1. bölüm) ve Yardım → "Lisanslar ve kaynaklar" ekranı.
  - 19 Ara: "Sarsıntı ve titreşim" satırı geldi (Klasik `his.js` `rowHis`: Açık/Kapalı, `bHis`, `ayar.sav`'da saklanır; açılınca hafif titrer). Ayarlar ekranı molada ve menüde (aşağıda 1. bölüm). Kalan yalnız Yardım → "Lisanslar ve kaynaklar" ekranı.
  - 20 Ara: Yardım → "Lisanslar ve kaynaklar" geldi: Nasıl Oynanır ekranı (Klasik `openHelp`, `#help`), moladan ve Ayarlar'dan açılır; Klasik'in 26 ipucu kartı ve Klavye satırları TR+EN web oyunundan okunur (`Tools/kervan_yardim.js` → `yardim.json` → `KervanSefer.h`), son kart Modern'in kendi lisans metni (korna GGBotNet CC0, EDS bip ElevenLabs, otomobiller comrade1280 CC BY 4.0 …). Mac ci 26 (k18_yardim, k19_yardim_lisans; 26 kart, kaydırma ve Kapat → Ayarlar doğrulandı, 42,2 FPS), TestFlight 1.0.118. Trafik maddesinde Modern'e düşen iş kalmadı; iPhone'da Emre'nin bakışı bekleniyor.
  - 18 Ara: 12–17 Ara'daki trafik işleri (yol verme, `vir`, dörtlü, çarpışma, korna, titreşim) Mac'te derlendi (ci 19, 058ce30, `AYAZ ses: 2 kayit`) ve TestFlight'a gitti (ios 15). iPhone'da Emre bakacak; kalan yalnız Ayarlar'daki "Sarsıntı ve titreşim" satırı ve "Lisanslar ve kaynaklar" ekranı (1. bölüm).
  - [~] 25 Ara, tam seferde bulunan üç fark Klasik'e çekildi: (1) Kariyer'de trafik yalnız karşıdan gelir (Klasik'te aynı yön yalnız bölünmüş yolda); aynı yöndeki 33 km/sa'lik araçlar sefer 1'i 25:17'ye uzatıyordu, sınır 19:40. (2) Oyuncunun şeridi kendi bulunduğu yerde ölçülür (`tOff`); virajda sağ şeritteki tıra "Karşı şeritte araç var!" çıkıyor, araç duruyordu. (3) Çekici kazası yalnız araç tırın şeridindeyse sayılır (`inLane`). Serbest'te aynı yönde araç hâlâ var (Klasik'te yok; Emre'ye sorulacak). Aynı yöndeki araç artık oyuncunun gözü önünde kaybolmaz: sefer başındaki ilk an dışında yalnız 300 m'den uzakta ya da tırın arkasında 60 m'den uzaktaysa taşınır (limanda spanzetten önce de).
  - [~] 25 Ara (2): trafiğin doğuşu ve sayısı Klasik `trafficStep` gibi, Serbest'te de (Klasik'te Marmara'nın iki yönlü yolunda her modda yalnız karşıdan gelir; içerik kaynağı Klasik olduğu için Emre'ye sorulmadan çekildi). Oyunda araçlar artık tırın çevresine taşınmıyor: sefer başında yol boş (Klasik `resetGame`, ilk doğum 3 sn), tır 2 m/s'den hızlıyken 4–11 sn'de bir tırın 286–482 m önünde (130–219 rota adımı), karşı şeritte bir araç doğar; aynı anda en çok 4 (telefon) / 5 araç (eskiden hep 10 / 16 araç, Serbest'te iki yönlü). Yol uçlarına 110 m'den, başka araca 77 m'den yakın doğmaz; tırın 60 m gerisinde ya da yol ucuna 88 m kalınca kalkar. `KERVAN trafik akisi` ve `KERVAN tam trafik` satırları doğan, aynı anda en çok yoldaki ve aynı yönde doğan (0 olmalı) aracı yazar. Menü ve sonuç ekranındaki trafik eskisi gibi. Mac ci 43 (05d4415): sefer 1 sürüşünde 5 araç doğdu, aynı anda en çok 1'i yoldaydı, aynı yönde doğan 0; 42,3 FPS; TestFlight 1.0.128 (iOS 28). Mola denetimi o anda yolda araç olmadığı için yalnız süreyi sınadı (trafik durması 19 Ara'da doğrulanmıştı). iPhone'da Emre bakacak: Serbest'te de araçlar yalnız karşıdan gelmeli, yolda aynı anda en çok 4 araç.
  - [x] Sonuç ekranında da trafik araçtan geçiyor: trafik artık her aşamada (menü, sürüş, sonuç) oyuncu aracının gövdesine bakıp arkasında duruyor (8 Ara), Mac'te doğrulandı (1.0.29).
- [~] Gökyüzü gündüz vakti üstte simsiyah: ufukta beyaz bant, üstü kara. Gök/atmosfer ayarı bozuk, iPhone'da belirgin.
  - 10 Ara: telefonda gök atmosferi çizilmiyor, ufku yalnız yükseklik sisi boyuyor. Kervan'da telefonda 4 km yükseğe 250 km'lik ışıklı gök örtüsü (`GokTavanRenk`: öğle mavi, gün batımı soluk, gece lacivert; gölge düşürmez); ufuk geçişini sis yapar. Mac'te `-GokTavan` ile denenebilir. Derlenmedi: bu çalışmada mranduv-studio erişimi yoktu; Mac + iPhone'da bakılacak.
- [~] Arazi çöl gibi sarı-kum rengi, Marmara'ya benzemiyor. Pafta sınırlarında merdiven gibi zikzak kenarlar ve renk lekeleri var: ince/kaba pafta dikişleri ile gölge/renk bloklarının kenarları.
  - 9 Ara: zemin renkleri Klasik'in Marmara paletinden (g1/g2/dry/rock/kum, doygunluk x1,22), T_grass dokusunun ortalamasına bölünerek; anız ve kıyı otu sarısı kalktı. Tarla hücreleri ızgaraya hizalı, dörtgen başına tek renk (zikzak yok); ince paftanın kaba komşuya değen kenarı kaba kenarın doğrusuna oturtuldu (dikiş yarığı yok). Mac görüntüsünde doğrulandı (yeşil tarlalar, düz tarla kenarları, 42,4 FPS); iPhone'da Emre bakacak.
- [x] Türbinlerin bir kısmı yol kenarında, banketin dibinde duruyor, kule tabanı yola çok yakın. Gerçek RES konumu mu, yoksa yerleşim hatası mı? Kontrol et.
  - 8 Ara: gerçek konum. `res-marmara.js` (OSM, Klasik'le aynı dosya) 31 türbin; rota ekseninden en yakın dördü 75, 91, 97, 105 m, sonrakiler 195 m+. Modern'de yerleşim kayması yok; 110 m rotorla en yakınların kanat ucu yol kenarına ≈15 m'ye geliyor, bu yüzden dipte duruyor gibi görünüyor. Klasik de aynı veriyi kullanır, değiştirilmez.
- [~] Ekip aracıyla köy yolunda 120+ km/sa gidilebiliyor. Klasik'te ekip "sarsmadan götür, yolcu konforu ölçülür", servis "otomobil hız sınırları" (js/acil.js): hız sınırı ve konfor ölçümü Klasik'teki gibi gelecek.
  - 11 Ara: Klasik'in kuralları kuruldu (`KervanOto`). Fizik Klasik `TIP`'ten: ekip en çok 36 m/s (130 km/sa), servis 31 m/s, ivme 3,0, fren 9 m/s² (eskiden 46/41 m/s ve 26 m/s² fren); Klasik de hızı kesmez, sınırı levha + uyarıyla verir. Sınır `baseLimit` gibi: rota başı ve sonu ≈99 m 30, arası 80 km/sa; ekranda sınır levhası, sınırın %10 + 2 üstünde 1,5 sn kalınca "Hız sınırı 80 km/sa! Yavaşla". Yolda Klasik'teki levhalar (30, 80, 30) ve rotanın %33 ile %68'inde EDS kamerası + 88 m önce "EDS · Hız kontrolü" tabelası; sınır + 5 üstünde geçince Serbest'te uyarı, Kariyer'de 2.500 ₺ ceza. Ekipte yolcu konforu (sert fren/kalkış, virajda yanal ivme; acil.js 189), sonuçta "Taşınan ekip: 4 kişi · Yolcu konforu %…" (85+ yeşil, 60 altı kırmızı). Menüdeki "5 kişi" Klasik'teki gibi "4 kişi" oldu. Mac'te derlendi (ci 19, 058ce30). 18 Ara: EDS bip sesi geldi: sınır + 5 üstünde geçince Klasik `blip(900,900,.15)` yerine kayıt (ElevenLabs SFX, iki çeşit, perde ±%6; `eds1–2.wav`, `LISANSLAR-SES.md`); `KERVAN carpisma` satırı `eds bip` sayısını yazar; Mac ci 21 `KERVAN ses: korna 2 kayit, eds 2 kayit`, TestFlight 1.0.116. iPhone'da Emre bakacak: köy yolunda ekip aracıyla EDS'den hızlı geç, bip ve uyarı gelmeli.
- [x] Sonuçtan Menü'ye dönünce ilk kare denizi gösteriyor; kamera aracı bulana kadar boşluğa bakıyor. Sebep: gizli araçlar yerin altında bekliyor, yay kolu gecikmesi oradan süzülüyordu. Işınlanmada (menü, başla, araç değiştir) gecikme 3 kare kapatılıyor (`KameraOtur`, 8 Ara), Mac'te doğrulandı (1.0.29).
- [x] Mini harita türbin kanatlarının altında kalıyor; HUD önde olmalı, harita opak. Harita zemini yarı saydamdı (%75), kanatlar içinden görünüyordu: opak zemin + açık çerçeve (8 Ara), Mac'te doğrulandı (1.0.29).
- [ ] Uygulamanın adı hâlâ "İstanbul Turu" (iOS durum çubuğu). Mağaza ve uygulama kimliği birleştirme adımında Kervan Yolu'na geçecek; o zamana kadar not.

8 Ara, TestFlight 1.0.29:
- [x] Menüde yol kenarına park eden araç çimenin üstünde havada duruyor: Z() yol dışında 6 m boyunca yol yüksekliğine çekiliyordu, görünen arazi örgüsüne oturmuyordu. Düzeltildi (banketten sonra doğrudan Arazi()), Mac'te doğrulandı (1.0.30, k01_menu_ekip: araç çimene oturuyor).

## 1. Yapı ve menü
- [x] Açılışta dil sorusu (TR/EN), uygulama doğrudan Kervan Yolu açılır. [x] Ana ekran: "Bir Mr. Anduv! yapımıdır.", toplam kazanç, km, "x / 1923".
- [~] Sekmeler: [x] Serbest (ilk) · [x] Kariyer · [ ] Firma. [x] Sekme konumu korunur.
- [ ] Serbest: bölge seçimi (9 bölge) ve günün saati (sabah, öğle, akşam, gece).
- [x] Kariyer: sıradaki sefer kartı (`KervanSefer.h`, Klasik'in kendi kart metinleri TR+EN; başlatma yalnız Modern'de kurulmuş seferlerde) (yük, bölge, OEM, yatırımcı, ücret, saat), geçmiş ve yıldızlar. Sefer tablosu `seferler.json`'dan gelir.
- [ ] Tam Sürüm kilidi (1,99 $), Klasik'teki `needFull` sınırıyla aynı yerde.
- [~] Mola menüsü (Klasik `pauseGame`, `#pause`): [x] her zaman görünen II düğmesi (iki dik çubuk), Esc / P / oyun kolu Start açar, Esc / P / B kapatır · [x] arka plana gidince kendiliğinden mola (iOS bildirim, arama, kilit ekranı) · [x] molada sürüş, trafik, telsiz, uyarı ve süre sayaçları durur · [x] Devam · [x] Yeniden Başla · [x] Aracı yola çıkar (Klasik `rescue`: en yakın rota noktası, kendi şeridi, "Araç yola çıkarıldı") · [x] Ayarlar · [x] Ana Menü iki dokunuşla onaylanır ("Emin misin? Sefer biter", 4 sn) · [x] ses düğmeleri (Ses, Telsiz, FM) · [ ] Fotoğraf (fotoğraf modu gelince) · [x] Nasıl Oynanır (20 Ara, TestFlight 1.0.118). 19 Ara: Mac ci 24 (k16_mola, k17_ayarlar; 8 sn molada süre ve trafik durdu, devamda sürdü; 42,1 FPS), TestFlight 1.0.117. iPhone'da Emre bakacak: oyna → bildirime bak → dön, oyun mola ekranında olmalı.
- [~] Ayarlar (Klasik `#setp`), menüden ve moladan: [x] Yazı boyutu (25 Ara; Emre telefonda yazıları okuyamadı, "her oyun ve uygulamamızın Ayarlar'ına ölçek seçimi gelsin"): Otomatik / Küçük / Normal / Büyük / Çok büyük, İstanbul menüsünden de açılır. Otomatik telefonda Büyük seçer, iPhone'un kendi yazı boyutu büyütülmüşse daha da büyür; masaüstü ve tablette Normal. Bütün arayüz net Roboto ile çizilir, kutular yazıya göre açılır, sığmayan panel kendini küçültür (`ATurHUD::Boy`, `Sigdir`); deneme `-KvArayuz` (`-KvYazi=1..4`, `-KvYaziHepsi`, `-KvDokun`, `-KvEn`). Klasik'te karşılığı yok, ortak çekirdekle gelecek · [x] Dil (Türkçe/English) · [x] Ses · [x] Telsiz anonsları (refakat, merkez) · [x] Mr. Anduv! FM · [x] Sarsıntı ve titreşim; `ayar.sav`'da saklanır (19 Ara). [x] Nasıl Oynanır (Klasik `sHelp`: Aç) ve "Lisanslar ve kaynaklar" (20 Ara; Klasik'in "Rehberi baştan göster" düğmesi Modern'de ipucu rehberi olmadığı için yok, rehber gelince eklenecek) · [ ] ana ekrandaki Nasıl Oynanır düğmesi (Klasik `bHelp`) · [ ] Puan ver, Görüş, Paylaş · [ ] Tam Sürüm satırı · [ ] Verileri sil · [ ] Sürüm · [ ] Diğer oyunlarımız.

## 2. Sefer akışı (aşamalar)
- [ ] drone: açılıştaki tanıtım uçuşu. (Teslimdeki drone taraması ayrı, aşağıda.)
- [ ] fork: limanda yükleme. Klasik'te Kariyer kasa seferi forkliftsiz başlar (Emre, 12 Ara 2026: "forkliftle başlamasın, direkt tır sürelim"): kasalar dorsede hazır; forklift yalnız Serbest yük alımında.
- [~] Sefer başlangıcı ve spanzet (Klasik `resetGame` + `lockGas` + `doStrap`), 21 Ara: `KvSeferBaslat(N)` yük türünü, saati ve üreticiyi Klasik tablodan alır; kasa seferinde kasa dorsesi + üç kasa, görev çubuğu "Yük vinçle dorseye kondu: spanzetle bağla", bağlanmadan gaz kilitli ("Önce yükü spanzetle bağla"), sarı SPANZET BAĞLA düğmesi (Space / E / A), spanzetler görünür, "Yük bağlandı", görev "Yükü rüzgâr sahasına teslim et". Mac ci 28 (k20–k23): tır kilitliyken 0,00 m kıpırdadı, bağlanınca yola çıktı, merkez "Liman çıkışın sisteme düştü" dedi, 42,0 FPS; TestFlight 1.0.119 (iOS 19). Kalan: ilk kez gösterilen ipucu kartları (Klasik `coach('strap')`, `coach('gas')`), yük durumu satırı (Klasik `r1b`: "0/3" ya da "%100").
- [~] drive: sürüş (Modern'de Marmara'da kanat sürüşü var).
- [~] tahliye: sahada vinçle indirme (25 Ara, yalnız kasa; Klasik `montajBasla(tip, bitti, ind)`, `mtAdim`): drone bitince paletli vinç üç kasayı kaldırma kirişiyle dorseden alır, istif yerindeki takozlara indirir. GAZ'a basılı tutunca ilerler (0,24/sn), rüzgâr 12 m/s üstünde durur, 1,2 sn'den uzun zorlamak yükü hırpalar (sn'de %4); OPERATÖRE BIRAK kendiliğinden bitirir, prim vermez; prim raporda "Vinçle indirme primi" +1.000 TL.
  - Bilinen farklar: bom 36 m (Klasik 90 m; Modern'de 91 m ötede dönen gerçek türbin var, Klasik saha çevresinde 260 m türbin koymaz); vinç ve istif yeri sahanın Modern ölçüsüne göre; kamera uzaklığı 0,8 katsayı (Klasik 0,55), başta yük kadrajda kalsın diye. Kalan: kılavuz halatı ve yer işçisi, öbür yüklerin indirilmesi, vinç sesi.
- [ ] montaj: vinçle montaj.
- [~] Teslim halkası (Klasik `ring` + `ringBeam`, yalnız Kariyer), 23 Ara: saha girişinde yerden 0,35 m'de yeşil halka (#6dff8c, 8–9,2 m, nabız 1 + sin·0,04) ve ışık sütunu (8,6 m × 26 m, tabanda parlak yukarı silinir; 120 m'ye kadar tam, 420 m'de %30, 70 m'den yakında çizilmez; `M_Isik` toplamalı malzeme); eski turuncu kapı yalnız Serbest'te ve ekip/servis görevinde kaldı. 150 m'de "Hedefe az kaldı" (Klasik `t_arr`), 12 m içinde görev "Teslim alanında dur" (`o_park`), 0,8 m/s altında sarı TESLİM ET (Space / E / A ya da dokunuş); kendiliğinden bitiş (16 m) Kariyer'de kalktı. Mini haritada hedef Klasik gibi beyaz çerçeveli yeşil daire. Telsiz altyazısı görev çubuğunun üstüne biniyordu, altına indi. Kasa seferinde sonuç başlığı "Kanat sahada" yerine Klasik `rTitle` "Sefer Raporu", kanat ucu satırı yalnız kanatta. Mac ci 34–35 (k26–k28): 120 m'de uyarı, halka ve sütun görünür; halkada duran tırda düğme çıktı, basınca sonuç ekranı; 41,2 FPS. TestFlight 1.0.124 (iOS 24). iPhone'da Emre bakacak: Kariyer sefer 1'i sür, sahada yeşil halkada dur, TESLİM ET'e bas. 24 Ara: TESLİM ET artık drone taramasını açar (aşağıda); Sefer Raporu satırları sıradaki adım.
- [~] Drone taraması (Klasik `startDrone` + `updCamera` 'drone' + `tapScene`, yalnız Kariyer), 24 Ara: TESLİM ET'ten sonra kamera drone'a geçer: yük merkezinin (dorsede 6 m geride, 2,4 m yukarıda) çevresinde 11,5 m yarıçapla 0,3 rad/sn döner, yükseklik 5 + sin·1,5 m, yerden en az 4 m; sürükleyince oyuncu çevirir (dx·0,008), 10 px'ten az kayan bırakış dokunuştur. Drone Klasik `buildDrone` gibi (koyu gövde, dört kol, dönen pervaneler, yeşil LED, kamera yuvası) kamerayla merkez arasında %22'de. Kasa başına iki işaret (yanda 0,8/0,9 m, üstte 1,5 m; Klasik `TEX.marker` turuncu ışıltı, beyaz halka ve artı, hep önde); yük hasarına göre (G.dmg < 4 → 0, < 22 → 1, < 50 → 2, üstü 3) rastgele işaretler hasarlı. Dokununca yeşil "Temiz" ya da kırmızı "Hasar tespit edildi" (1 sn), görev "Drone ile yükü tara: işaretlere dokun (k/6)", tarama sesi (EDS bip kaydı, temizde ×1,12, hasarda ×0,5 perde; `LISANSLAR-SES.md`). Hepsi taranınca 1,1 sn sonra sonuç. Drone sırasında sürüş düğmeleri ve yön oku gizli, tır park hâlinde, mola çalışır (drone da durur), "Aracı yola çıkar" işlemez. Sonuçtaki süre Klasik `r_time` gibi teslim süresi (drone süresi girmez). Kanat için Klasik `cargoMarkers('kanat')` noktaları ve 42 m yörünge kodda, kanat seferi kurulunca görüntüyle denetlenecek. Mac ci 40 (k28a_sefer1_drone, k28b_sefer1_tarama: 3 işaret ekrandaki yerinden dokunuşla tarandı, k28_sefer1_sonuc: süre 0:08; 41,9 FPS), TestFlight 1.0.125 (iOS 25). iPhone'da Emre bakacak: halkada TESLİM ET → işaretlere dokun, ekranı sürükleyip drone'u çevir. Kalan: ilk kez gösterilen ipucu kartı (Klasik `coach('drone')`: "Drone kontrolü · Yükün üzerindeki işaretlere dokun. Ekranı sürükleyerek drone'u çevirebilirsin.", ipucu kartları katmanı Modern'de henüz yok).
- [~] Sefer sonu: Sefer Raporu (Klasik `showReport`), 25 Ara: drone taraması bitince teslim süresi / süre sınırı, yük durumu, navlun, masraflar (`jobCosts`, motorin dahil), hasar kesintisi, sigorta, gecikme, trafik cezası, kusursuz teslim primi, net kazanç, yıldızlar, not; Sonraki Sefer · Tekrar Dene · Ana Menü; para sesi (kusursuzda yazar kasa). Net kazanç, km ve sefer başına en iyi yıldız `kervan.sav`'a yazılır (`n:yıldız`; eski kayıt okunur). Hesap `KervanRapor.h`'de; `Tools/kervan_rapor_dene.js` onu Klasik'in kendi satırlarıyla 4000 rastgele durumda karşılaştırır (0 fark). Yük hasarının eksik kaynakları geldi (`driveLogic`: yol dışı, hızlı viraj, sert fren, sabit engel; `bladeHit`), HUD'da kalan süre ve "Yük %". Mac'te yerelde oynatıldı: tam sefer pilotla (`-KvTam`) 13,99 km, 18:36 / 19:40, motorin 49,2 L; rapor ekranı masaüstü ve telefon düzeninde (k28, k28d). Yapılmadı: iPhone, TestFlight. Kalan: teslim fotoğrafı, rüzgârın yanal ivmesi (`windLat`), kanat sürtmesi (`t_scrape`), benzinlik ve yakıt bitmesi, Ege blade lifter satırları.
- [ ] Kısa sefer: ilk ≈1,8 km ve son ≈5,5 km sürülür; aradaki yol "yol aktarması" ekranıyla geçilir (km, süre, motorin, takograf).
- [ ] İki ayaklı sefer (otoyol): bolu, kapadokya, karadeniz, sivas.
- [ ] Boğaz geçişi sahnesi: İstanbul Boğazı veya Çanakkale Boğazı, limana göre.

## 3. Yük türleri (JT)
- [~] kanat (+ 80 m sınıfı kl80, alçak uç çerçevesi)
- [ ] kule
- [ ] nasel
- [ ] hub
- [ ] aktarma
- [ ] ankraj
- [ ] konteyner
- [~] kasa: kasa dorsesi (uzamamış dorse, arka boji 10,5 m) ve üç kasa (Poly Haven wooden_crate_01, CC0; Klasik ölçüsü 1,55 × 1,75 × 1,3 m, palet), iki yanda etiket (üretici şeridi Klasik `OEM_COL`, SCADA PANOSU / KESİCİ / YEDEK PARÇA, ↑ ↑, KIRILACAK EŞYA), spanzetler; eskort yok, telsiz yalnız sevkiyat merkezi (m_cikis, m_santiye, m_teslim); trafik dorse boyu 12,9 m, yük noktaları 3/7/11 m (Klasik `hitTr`), yol veren araç Klasik `c.agir` ile; kamera Klasik `camTarget` (19 m geride, 7,2 m yukarıda). 22 Ara: tırın hız sınırı ve `m_hiz` geldi (6. bölüm). 23 Ara: teslim halkası ve TESLİM ET geldi (2. bölüm, Sefer sonu). 24 Ara: drone taraması geldi (kasa başına iki işaret). 25 Ara: Sefer Raporu geldi. Sahada vinçle indirme 25 Ara'da eklendi (Klasik `montajBasla` ind, `k_indirme` +1.000).
- [ ] yedek
- [ ] dönüş (boş)

## 4. Acil görevler (sefer 8'den sonra, ≈%15)
- [~] servis (servis aracı; araç Modern'de var, görev akışı yok)
- [~] ekip (ekip aracı; araç Modern'de var, yolcu konforu ölçümü yok)
- [ ] jandarma
- [ ] ambulans
- [ ] itfaiye
Bunlara siren, geçiş üstünlüğü ve karşı trafiğin sağa çekilmesi de dahil.

## 5. Bölgeler (gerçek veri)
- [~] marmara (Bandırma → Balıkesir)
- [ ] ege
- [ ] sivas
- [ ] trakya
- [ ] çanakkale
- [ ] hatay
- [ ] karadeniz
- [ ] kapadokya
- [ ] bolu (Ankara–İstanbul otoyolu)

## 6. Yol ve kurallar
- [x] Refakat aracı. [~] Karşı trafiğin dorseli tıra yol vermesi (sağa çekilip yavaş geçer, virajda 6,6 m banket, dörtlü, çarpma/sürtünme cezası ve kırmızı "!", karşı şeritte korna ve uyarı). [ ] Polis (marmara) ya da jandarma, Klasik'teki kuralla.
- [x] Hız sınırları ve EDS (Klasik `baseLimit`, `curLimit`, `trafficRules`), 22 Ara: tır, ekip ve servis aynı kuralla. Sınır Klasik'ten dökülür (`Tools/kervan_limit.js` web oyununu açıp `baseLimit(i)`'yi okur; `dunya.js` kent kesimi KENT dahil → `limit-marmara.json` → `KervanSefer.h` `GKsLimit`/`GKsEds`), değişim noktaları Modern rotaya izdüşürülür: rota başı ve sonu 99 m 30, Bandırma çıkışı 50, açık yol 80, Edincik/köy kesimleri 50 (Modern S: 0–756 50, 756 80, 1726 50, 4412 80, 7808 50, 9503 80, 10004 50, 11255 80, 13903 30). Kariyer'de ağır yükte (HEAVY) 50 ve altı 30, 80 de 50; Serbest'te iş 'free', ağır sayılmaz. Sınırın değiştiği her yerde levha; EDS kameraları Klasik `CAMS` yerinde (Modern S 4157 ve 9303; eskiden rotanın %33/%68'i). HUD levhası o anki sınır (eskiden tırda sabit 50). Mac ci 29 (k24, k25): S 6055'te sınır 80, EDS'den kasa tırıyla 51,7 km/sa (sınır 50) → "EDS: hız uygun", 42,4 FPS; TestFlight 1.0.120 (iOS 20). Klasik'te olup Modern'de donanımı henüz olmayan sınırlar: alçak uç çerçevesi 40 (`G.alcak`), zincir 40, blade lifter; o donanımlarla gelecek.
- [x] Telsiz: Emre'nin sesi, 24 anons. [~] tetiklerin hepsi. 22 Ara: hız anonsları Klasik `telsiz.js` gibi `curLimit`'e bağlı: eskortsuz seferde merkez `m_hiz` (sınır + 8 üstünde 6 sn; merkez anonsları arası 45 sn, `m_hiz` kendi beklemesi 240 sn), eskortlu seferde refakat `hiz` (sınır + 6 üstünde 4 sn, 80 sn); eskortlu seferde merkez konuşmaz (eskiden sabit 56/66 km/sa idi).
- [ ] Rüzgâr bekletmesi (windHold).
- [~] Gece seferi. [ ] Karşı far kamaşması.
- [ ] Yağmur ve silecek, camda yağmur. [ ] Çamur (dozer çekmesi). [ ] Kar ve zincir.
- [ ] Ceplerde akaryakıt, kantar ve zincir.
- [ ] Yol üstü tesisler.
- [ ] Hemzemin geçit, manevra alanı.
- [ ] Güzergâh etüdü engelleri (4 renk), deneme sürüşü seferi.
- [x] Sürüş destekleri (Klasik `js/surucu.js`), 25 Ara; Emre telefonda oynarken "ne şerit takip sistemi gelmiş ne hız sabitleme ne hız limitleme" dedi: sol altta ŞERİT / SABİT / LİMİT düğmeleri (klavye L, K, J), Klasik'in kuralları ve metinleri. Şerit takip direksiyona dokununca bırakır, yol dışında ve halkada bekler (sarı nokta); sabitleyici en az 20 km/sa'te açılır, 5'e yuvarlar, viraj, öndeki araç, varış halkası ve hız sınırına göre yavaşlar, frende kapanır; limitleyici sınırda gazı keser. Şerit ve limit seçimi `ayar.sav`'da kalır, ilk sürüşte bir kez tanıtılır.
  - Klasik'ten farklar: rota köşeli olduğu için viraj 16 m'lik kirişle ölçülür ve uzaklığına göre pay verilir; tır keskin sola dönüşü geniş alır; ekipte viraj hızı konfor sınırına göre; düğme sesi yok, titreşim var. Modern'e gelince `KvSabitHedef`'e bağlanacaklar: polis ve ikinci eskort (öndeki araç sayılır), hemzemin geçit (`GECIT`), liman durakları (gümrük, belge, kapı), kar koridoru (`seritCarpan`).
  - Deneme: `-KvTam -KvDestek` (sefer 1'i yalnız destekler sürer: hasarsız, cezasız, 18:48 / 19:40), `-KvArac=0..2` (Serbest), `-KvArayuz` düğme kurallarını da sınar.
- [~] Trafik yoğunluğu ve yönü (25 Ara, Klasik `trafficStep`): aynı anda en çok 4 (telefon) / 5 araç, 4–11 sn'de bir, tırın önünde doğar, Serbest'te de yalnız karşıdan (bölüm 0). Kalan: araç çeşitleri (Klasik'te otobüs, dolmuş, pikap, tır, traktör, taksi…; 8. bölüm), kanat seferinde dorseye değme sayısının yeniden ölçülmesi.
- [ ] Takograf ve mola.
- [~] Kanat ucu süpürme hasarı.
- [ ] Ses katmanı: havalı fren, park freni, kabin içi sesler.
- [~] Kabin içi kamera.
- [~] Korna, dörtlü: karşıdan gelen araç kornası ve trafikte dörtlü var; oyuncunun kendi kornası ve dörtlüsü yok.
- [ ] Fotoğraf modu.

## 7. Firma (1.2)
- [ ] Firma adı ve kasa; ekipman (teleskopik dorse, blade lifter, SPMT, ek tır); kredi ve faiz; şoförler; beceri ağacı; 10 türbinlik RES projesi ve final sahnesi.

## 8. Dünya ayrıntısı
- [~] OSM binaları, camiler, türbinler, direkler. [ ] Bayraklar (kanundaki ölçüler).
- [ ] Duvar yazıları, cami pankartları, yol kenarı hayatı (dükkân, tabela, bayram).
- [ ] Yol kenarı işletmeleri.
- [~] Yol çizgileri.
- [ ] Ufuk dağları.
- [~] Bulutlar.
- [~] Yakın doğa.
- [ ] Limandaki gemi.
- [~] Sahada montaj donanımı: paletli vinç, kanca bloğu, kiriş, sapanlar (25 Ara). Kule montajı donanımı yok.
- [ ] Trafik araç çeşitleri (otobüs, dolmuş, traktör, tır). Modern'de 8 otomobil var.
- [ ] Köylüler. Klasik'te yol kenarında yaşarlar ve tır geçerken dönüp bakarlar. Modern'de yalnız Klasik'teki gibi gelir.

## Sıra
0. Bölüm 0'daki test notları: her çalışma önce buradaki açık maddeleri kapatır.
1. Menü + kariyer iskeleti: dil, sekmeler, sefer kartı; `seferler.json` → Unreal.
2. Marmara'da sefer 1–3'ü uçtan uca Klasik'le aynı kur: kasa, kule, kanat; drone → yükleme → sürüş → tahliye → montaj → sonuç.
   - Sefer 1 (kasa): [x] başlangıç ve spanzet (21 Ara) · [x] tırın hız sınırı ve m_hiz (22 Ara) · [x] teslim halkası ve TESLİM ET (23 Ara) · [x] drone taraması (24 Ara; ipucu kartı ipucu katmanıyla gelecek) · [x] sahada vinçle indirme (+1.000, `santiye.js`; 25 Ara) · [x] sefer sonu raporu (25 Ara) · [x] KvOynanir(1) (Emre açtı, 25 Ara).
3. Kalan yük türleri.
4. Acil görevler.
5. Bölgeler, birer birer.
6. Yol kuralları ve ayrıntı.
7. Firma.
8. Birleştirme: tek uygulama, TestFlight.
