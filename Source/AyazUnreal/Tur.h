#pragma once
// İSTANBUL TURU — Midtown Madness 2 ruhunda, güneşli İstanbul'da açık şehir sürüşü.
// Gerçek yollar (Eminönü, Galata Köprüsü, Karaköy–Kabataş–Beşiktaş sahili, Kennedy Caddesi,
// Divanyolu, Atatürk Bulvarı, Atatürk Köprüsü), gerçek simgeler, bizim araçlarımız.
// Bir Mr. Anduv! yapımıdır.

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "AyazGame.h"
#include "Direksiyon.h"
#include "Tur.generated.h"

struct FTurDugum { FVector2D P; FString Ad; float R = 0.f; };   // R: kavşak yarıçapı (0 = düz geçiş)
struct FTurSimge { FString Tr, En; FVector2D P; float R; };
struct FTurEngel { FVector2D C, F; float HD = 1.f, HE = -1.f; };   // döndürülmüş dikdörtgen (HE<0: daire, yarıçap HD)
struct FTurTabela { FVector2D P, F; float Yari = 1.f; };   // dükkân yazısı: yeri, baktığı yön, yarı eni
struct FTurIsik { int32 Dug = 0, Yol = 0; int32 Ik[3] = { -1, -1, -1 }; FTransform T[3]; int32 Durum = -1; };   // trafik lambası başı (kırmızı/sarı/yeşil yanan örnekler)
// yaya: Quaternius iskeletli insan (gövde + kıyafet + saç, ortak poz), gerçek yürüme/duruş/kaçış hareketleri
// (Kaptan Mecit 3 kuralı: kutudan adam yok, iskelet + gerçek hareket; adım hızı yürüme hızına bağlı, ayak kaymaz)
// Kervan Yolu kuralı: insanlar yol kenarında yaşar, araç gelince döner bakar; Midtown Madness 2 gibi araç üstüne gelirse yana atlar.
struct FTurYaya
{
	int32 Yol = 0; float T = 0.f; int32 Yon = 1, Yan = 1; float Hiz = 1.3f;
	bool bDur = false;                       // duran (sohbet eden / telefonla konuşan / bekleyen)
	float Kac = 0.f, Savr = 0.f, Yaw = 0.f, Sc = 1.f, Taban = 0.f;
	FVector2D Off = FVector2D::ZeroVector, Ev = FVector2D::ZeroVector, P = FVector2D::ZeroVector;
	int32 Anim = -1, DurAnim = 1, YurAnim = 0;
};
struct FTurYol { int32 A = 0, B = 0; float HW = 7.f; bool bTram = false; bool bTek = false; bool bAra = false; float Len = 0.f; FVector2D Dir = FVector2D(1, 0); };

UCLASS()
class ATurHarita : public AActor
{
	GENERATED_BODY()
public:
	static bool ErguvanAyi();   // erguvan yalnız nisan ve mayısta çiçekli (-KvAy=n ile denenir)
	TArray<uint8> AgacT; TArray<FVector2D> AgacP;   // OSM ağaçlarının yeri (-KvAgacOlc)
	struct FKvKenar { FVector2D P; float R; float Ust; FString Ad; }; TArray<FKvKenar> KvKenar;   // -KvSupur: yol kenarındaki nesneler (deneme)
	ATurHarita();
	void Kur(ACity* InG);
	bool Karada(const FVector2D& P) const;
	// sürülebilir alanda tut; dışarı taşarsa iter, hızı yansıtır. Çarpma şiddetini döndürür (m/s).
	float Sinirla(FVector2D& P, FVector2D& V, float Pay = 1.f) const;
	float YolUzakligi(const FVector2D& P, int32* OutYol = nullptr) const;
	int32 EnYakin(const FVector2D& P) const;
	TArray<int32> Rota(int32 Den, int32 Hedef) const;       // düğüm dizisi (Dijkstra, öncelik kuyruğu)
	int32 Nok(int32 K) const { return Capa.IsValidIndex(K) ? Capa[K] : 0; }   // adlı yer (çapa) → düğüm
	FVector2D Yon(int32 Den, int32 Hedef) const;            // Den'den Hedef'e giden rotanın ilk yönü
	const TArray<int32>& Yakin(const FVector2D& P) const;   // bu noktanın ızgara hücresindeki yollar
	FVector W(const FVector2D& P, float Zo = 0.f) const { return FVector(P.X * 100.f, P.Y * 100.f, (Zo + (bKervan ? Z(P) : 0.f)) * 100.f); }
	// Kervan Yolu bölümü: gerçek arazi (SRTM) ve tek gerçek rota (Bandırma Limanı → rüzgâr sahası)
	bool bKervan = false;
	void KurKervan(ACity* InG);
	void KvKapiKur(); float KapiS = -1.f;          // liman çıkış kapısı (rota S m)
	// liman sahası ve bağlantı yolu (KervanRihtim.cpp): Klasik'in yerel düzlemi, x sağ, z geri
	bool bLiman = false; FVector2D LimO = FVector2D::ZeroVector, LimX = FVector2D(1, 0), LimZ = FVector2D(0, 1); TArray<FVector2D> LimYol;
	float KvBasS = 4.f, GumrukS = -1.f;            // tırın sefer başı ve gümrük kanopisi (rota S m)
	FVector2D LimanW(float X, float Zz) const; FVector2D LimanL(const FVector2D& P) const;
	bool LimanIci(const FVector2D& P, float Pay = 0.f) const; bool LimanAlani(const FVector2D& P, float Pay) const;
	void LimanHazirla(const float* Yol0, int32 N, TArray<FVector>& Nok); void KvLimanKur(); void GemiYukle(const FString& Is);
	int32 KvBasRi() const { int32 i = 1; while (i + 1 < DugS.Num() && DugS[i] < KvBasS + 6.f) ++i; return i; }   // otomatik sürücünün ilk hedef düğümü
	UPROPERTY() USceneComponent* GumrukCati = nullptr; UPROPERTY() class UTextRenderComponent* GumrukYazi = nullptr; UPROPERTY() USceneComponent* GemiYuk[3] = {};
	UPROPERTY() USceneComponent* KapiKol = nullptr; UPROPERTY() class UTextRenderComponent* KapiYazi = nullptr;
	float Z(const FVector2D& P) const;            // yer yüksekliği (m): yol bandında yol profili, dışında arazi
	float Arazi(const FVector2D& P) const;
	FRotator Duz(const FVector2D& P, float Yaw) const;   // yamaçta araç duruşu (eğim + yatış)
	void Ruzgar(float Dt);                         // türbin kanatları
	TArray<float> ArzZ, DugZ, DugS; float ArzX0 = 0.f, ArzY0 = 0.f, ArzH = 25.f; int32 ArzNI = 0, ArzNJ = 0;
	FVector2D SekiC = FVector2D::ZeroVector, SekiF = FVector2D(1, 0); float SekiZ = -1000.f;   // şantiye sekisi
	TArray<uint8> PaftaAd; int32 PaftaNI = 0, PaftaNJ = 0;   // 1 km paftaların örgü adımı (1: 25 m, 4: 100 m)
	float MkX0 = 0.f, MkY0 = 0.f, MkH = 10.f; int32 MkNI = 0, MkNJ = 0;   // kara maskesi ızgarası
	FVector2D KvHedef = FVector2D::ZeroVector, KvTurbin = FVector2D::ZeroVector;
	FVector2D VincP = FVector2D::ZeroVector; bool bVincVar = false;   // sahadaki paletli vinç
	FVector2D VincBP = FVector2D::ZeroVector, KuleP = FVector2D::ZeroVector;   // kule seferinin 90 m bomlu vinci ve yarım kule (Klasik u −44, w 12 ve u −46, w −10; gidiş yönünde kule 10 m sağda, vinç 12 m solda)
	int32 VincE[2] = { -1, -1 };
	void VincEngel(bool bKule);   // katı engel yalnız görünen vinçte
	UPROPERTY() USceneComponent* KvYakinT = nullptr;   // sahaya 260 m'den yakın gerçek türbin (kule seferinde gizli)
	TArray<float> KvEdsS;                                   // EDS kameralarının rota üstündeki yeri (m)
	TArray<FVector2D> KvLimS;                               // hız sınırı değişimleri (rota S m, km/sa); Klasik baseLimit + kent kesimi
	UPROPERTY() TArray<class UTextRenderComponent*> KvEdsYazi;   // "EDS · Hız kontrolü" tabela yazıları (dil seçilince)
	UPROPERTY() TArray<USceneComponent*> Rotorlar;
	void GokKur();
	// doğa: Poly Haven taranmış modeller (Mac'te Nanite), örnekli
	bool Doga(const TCHAR* Ad, const FVector2D& P, float Zz, float Yaw, float Olc, float Uzak = 0.f, bool bGolge = true);
	UPROPERTY() TMap<FString, class UHierarchicalInstancedStaticMeshComponent*> DogaHavuz;
	TMap<FString, bool> DogaYok;

	TArray<int32> KvVeriDug;                   // Kervan: rota verisindeki (40 m) düğüm → sık zincirdeki düğüm
	int32 KvDug(int32 K) const { return KvVeriDug.Num() ? KvVeriDug[FMath::Clamp(K, 0, KvVeriDug.Num() - 1)] : K; }
	TArray<FTurDugum> Dug;
	TArray<FTurYol> Yol;
	TArray<TArray<int32>> Kom;                 // düğüm → yol indeksleri
	TArray<uint8> Maske;                       // kara maskesi (OSM kıyı çizgisinden, 10 m)
	TArray<int32> Capa;                        // adlı yerlerin düğümleri
	TMap<int64, TArray<int32>> Izgara;         // 40 m hücre → yakın yollar
	TArray<int32> Bos0;
	TArray<FTurEngel> Engel;                   // binalar, camiler, ağaç gövdeleri, direkler
	TMap<int64, TArray<int32>> EngelIz;        // 40 m hücre → yakın engeller
	void EngelEkle(FVector2D C, float YawDeg, float Derin, float En);
	void EngelDaire(FVector2D C, float R);
	float Carp(FVector2D& P, FVector2D& V, float R) const;
	bool IcindeMi(const FVector2D& P, float R) const;      // nokta bir engelin içinde mi (kamera için)
	// trafik ışıkları: her kavşakta iki faz (kuzey-güney / doğu-batı), 24 sn döngü
	TArray<float> IsikOfset;                    // düğüm başına (<0: ışık yok)
	TArray<FTurIsik> Isiklar;
	TArray<FTurTabela> Tabelalar;
	TMap<int64, TArray<int32>> BinaIz;                         // 40 m hücre → GOsmBina sırası (iki yaka da; yalnız kurulumda)
	float Aciklik(const FVector2D& C, const FVector2D& Yon, float Yari, float En) const;   // cephenin önündeki boşluk, en çok 6 m
	int32 DukkanDonen = 0, DukkanKalkan = 0;                   // önü bitişik binayla kapalı dükkânlar (günlüğe)
	mutable int32 DirekKayan = 0, DirekKalan = 0;              // yazının önünden kayan / yer bulamayıp kalan direkler (günlüğe)
	bool TabelaOnu(const FVector2D& P) const;                  // direk buraya dikilirse bir dükkân yazısını keser mi
	FVector2D DirekYeri(const FVector2D& K, const FVector2D& Yon, bool bIkiYon) const;   // yazıyı kesiyorsa yol boyunca en çok 3 m kaydır
	bool PanoSigar(const FVector2D& C, const FVector2D& Yuz, int32 YolId) const;
	UPROPERTY() TArray<class UInstancedStaticMeshComponent*> IsikHavuz;   // 0 kırmızı, 1 sarı, 2 yeşil (yanan)
	int32 IsikRengi(int32 Dn, int32 Yi, float Zaman) const;   // 0 kırmızı, 1 sarı, 2 yeşil, -1 ışık yok
	void IsikGuncelle(float Zaman);   // engelden it, hızı yansıt; çarpma hızını döndürür
	TArray<FVector2D> TramYolu;                // T1 tramvay hattı
	TArray<FTurSimge> Simgeler;                   // yanından geçince adı görünür
	UPROPERTY() ACity* G;

private:
	void Bina(FVector2D C, float Yaw, float En, float Derin, float H, int32 Stil);
	void Basit(FVector2D C, float Yaw, float En, float Derin, float H, int32 Stil);
	// beşik çatının üçgen alınları (çatı arası açık görünmesin): bütün binalar için tek örgü, cephe rengine göre bölüm
	TArray<FVector> CatiV[8];
public:
	void CatiKapat();   // TurOyun kurulumdan sonra çağırır
	// selatin camisi: gerçek ölçülerle ana kubbe, kasnak, yarım kubbeler, ağırlık kuleleri, avlu, şadırvan, çok şerefeli minareler
	void Kulliye(FVector2D C, float Cap, float Tepe, int32 Yarim, int32 Minare, float MinH, float Yaw, FLinearColor Tas, bool bAvlu, int32 Tur);
	// saat: 0 öğle, 1 gün batımı, 2 gece
	void SaatAyarla(int32 Saat);
	// sokak lambası ışığı (Gece.cpp): kameraya yakın lambaların altında az sayıda ışık
	TArray<FVector> LambaYer; int32 GeceSaat = 0; float LambaCd = 1200.f, LambaBek = 0.f; TArray<int32> LambaAt; TArray<float> LambaGuc; TArray<bool> LambaSon; int32 LambaKademe = 3;   // Grafik kademesi (1 Düşük): ışık sayısı ona göre
	UPROPERTY() TArray<class USpotLightComponent*> LambaL; void LambaIsikGuncelle(float Dt);
	UPROPERTY() class UDirectionalLightComponent* GunesI;
	UPROPERTY() class USkyLightComponent* GokI;
	UPROPERTY() class UExponentialHeightFogComponent* SisI;
	UPROPERTY() class UPostProcessComponent* PPI;
	UPROPERTY() class UMaterialInstanceDynamic* LambaMat;
	UPROPERTY() class UMaterialInstanceDynamic* YaprakM = nullptr; void YaprakIsik();   // yaprağın geçirdiği ışık güneşle birlikte değişir
	UPROPERTY() class UMaterialInstanceDynamic* GokTavanM = nullptr;   // telefonda gök örtüsü (Kervan)
	void GokTavanRenk(int32 Saat);
private:
	void Cami(FVector2D C, float Kubbe, int32 Minare, float MinH, float Yaw, FLinearColor Tas);
	void Simge();
	bool AgacKoy(const FVector2D& P, int32 Tur); bool AgacVar(); void AgacBitir(); bool bAgacYok = false;   // Agac.cpp: örgüsü açılışta kurulan ağaçlar
	TArray<TArray<FTransform>> AgacYer; UPROPERTY() TArray<class UHierarchicalInstancedStaticMeshComponent*> AgacH;
	void Agac(FVector2D P, int32 Tur);          // 0 çınar, 1 servi, 2 fıstık çamı, 3 erguvan
	void Park(FVector2D C, float R, int32 N, int32 Tur = -1);
	bool Bos(const FVector2D& C, float R) const;
	TArray<FVector> Yasak;                     // (x, y, r) bina konmaz
	FRandomStream Rng;
};

UCLASS()
class ATurArac : public APawn
{
	GENERATED_BODY()
public:
	ATurArac();
	void Kur(ACity* G, int32 InModel, FLinearColor Boya, const FString& Plaka);
	void KurGercek(int32 InModel, UStaticMesh* M);
	// refakat kamyoneti (KervanRefakat.cpp): beyaz boya, tepe lambası, GENİŞ YÜK levhaları
	void RefakatKur(ACity* G); void RefakatDil(bool bTr); void TepeYak(bool bIlk);
	UPROPERTY() TArray<UStaticMeshComponent*> Tepe;
	UPROPERTY() TArray<class UTextRenderComponent*> LevhaYz;
	static constexpr float GercekYaw = 90.f;   // glTF: ön −Y → UE +X
	void Isik(float T);
	void FarKur();              // oyuncu aracına far takar (boy kurulduktan sonra)
	void FarAyar(int32 Saat);   // 0 öğle: kapalı, 1 gün batımı: kısık, 2 gece: tam güç
	UStaticMeshComponent* Par(UStaticMesh* M, FVector LocM, FVector SizeM, FRotator R, UMaterialInterface* Mt);
	UPROPERTY() USceneComponent* Kok;
	UPROPERTY() USceneComponent* Govde;
	UPROPERTY() class USpringArmComponent* Kol;
	UPROPERTY() class UCameraComponent* Kamera;
	UPROPERTY() UStaticMeshComponent* Kirmizi;
	UPROPERTY() UStaticMeshComponent* Mavi;
	UPROPERTY() class USpotLightComponent* FarL;   // oyuncu araçlarında gece farı
	UPROPERTY() USceneComponent* Boji = nullptr;   // kanat dorsesinin döner arka bojisi
	USceneComponent* ParKok = nullptr;
	int32 Model = 0;
	float Boy = 4.4f, Genis = 1.8f, Yuk = 1.5f;
	// Kervan trafiği: dörtlü (Klasik vehAnim: yol veren araç 2 m/s altında turuncu yanıp söner)
	UPROPERTY() TArray<UStaticMeshComponent*> Dortlu;
	int32 SinyalYan = 0;   // 1 sol, 2 sağ, 3 dörtlü
	void DortluKur(UStaticMesh* Kup, UMaterialInterface* Mt);
	UPROPERTY() TArray<UStaticMeshComponent*> Lamba; void LambaKur(class ACity* G);   // far ve stop camları (gün batımı ve gece)
	void DortluYak(bool bYan);
	void SinyalKur(UStaticMesh* Kup, UMaterialInterface* Mt);   // oyuncunun aracı ve dorseleri
	void SinyalYak(int32 Yan);
	// kanat dorsesi (Model 12): kanat, omurga ve uç çerçevesi ayrı; lifter kaldırınca dorse kısalır
	UPROPERTY() USceneComponent* KanatKok = nullptr;
	UPROPERTY() USceneComponent* UcCerceve = nullptr;
	UPROPERTY() UStaticMeshComponent* Omurga = nullptr;
	void KanatAyar(float Bl, float Uz); void KanatBos(bool b); bool bKanatBos = false;   // deneme sürüşü: kanat ve çerçeveleri gizli, dorse tam boy
	// kasa dorsesi (Model 13; Klasik buildTrailer + buildCrate): üç kasa, etiketleri ve spanzetleri
	UPROPERTY() TArray<UStaticMeshComponent*> Spanzet;          // Klasik world.straps (bağlanınca görünür)
	UPROPERTY() TArray<UStaticMeshComponent*> KasaBant;         // etiketin üretici şeridi (Klasik OEM_COL)
	UPROPERTY() TArray<class UTextRenderComponent*> KasaYazi;   // kasa başına 2 yan × (üretici, yük, KIRILACAK EŞYA)
	void KasaEtiket(ACity* G, const FString& Oem, bool bTr);
	UPROPERTY() USceneComponent* KasaKok = nullptr;             // üç kasa ve spanzetleri (vinç birlikte kaldırır)
	void SpanzetGoster(bool bVar);
	UPROPERTY() UStaticMeshComponent* KuleSeg = nullptr;        // kule segmenti ve levhaları (vinç kaldırır; eyerler dorsede kalır)
};

// En küçük ekranın kısa kenarı, nokta: telefon 375 (iPhone SE, mini yan tutulunca), tablet 744 (iPad mini). Dokunma alanı burada da en az 44 nokta
inline float TelNokta(bool bTablet) { return bTablet ? 744.f : 375.f; }
struct FKvEngel { FVector2D P; float R; };   // trafiğin geçmeyeceği gövde noktası (yarıçap = yarı en)
struct FKvRaporSatir { FString A, B; uint8 Renk = 0; };   // Sefer Raporu satırı: ad, değer, renk (1 kötü, 2 iyi)
struct FKvIsaret { FVector P = FVector::ZeroVector; bool bTarandi = false, bKotu = false; };   // drone tarama işareti (Klasik world.markers)

// sürücü durumu: oyuncu, yarışçı, polis, trafik
struct FTurSurucu
{
	ATurArac* A = nullptr;
	FVector2D P = FVector2D::ZeroVector, V = FVector2D::ZeroVector;
	float Yaw = 0.f, Hiz = 0.f, Sersem = 0.f, Egim = 0.f;
	// trafik: yol üzerinde
	int32 Yol = 0; float T = 0.f; int32 Yon = 1; float Serit = 3.f; float Hedef = 12.f;
	bool bYolVer = false; float YolVer = 0.f, YolVerV = 0.f;   // Kervan: dorseli tıra yol verme (sağa çekilme payı ve hızı)
	bool bKaza = false; float KazaT = 0.f;
	bool bFren = false, bKorna = false;   // Kervan: Klasik c.brake / c.honk (oyuncu karşı şeride taşınca araç durur, bir kez korna çalar)   // Kervan: Klasik c.hit / c.crashT (tıra ya da yüküne çarpan araç 3 sn durur, üstünde kırmızı "!")
	bool bOn = true;  // Kervan: Klasik c.on (yolda mı; değilse gizli, sürülmez). Klasik trafficStep araçları 4–11 sn'de bir önde doğurur
	int32 Vir = -1;   // Klasik c.vir: yol vermeye başlarken önündeki viraj (-1 bakılmadı, 0 yok, 1 ileride, 2 aracın dibinde)
	// yarış/kovalama: rota
	TArray<FVector2D> Rota; int32 Ri = 0; int32 Kn = 0; float Ilerleme = 0.f; bool bBitti = false; float Sure = 0.f;
	int32 Durum = 0;   // polis: 0 devriye, 1 kovalama
};

struct FTurOzellik { float MaxS = 50.f, Ivme = 10.f, Tutus = 5.f, Donus = 90.f; const TCHAR* Tr = TEXT(""); const TCHAR* En = TEXT(""); const TCHAR* Yil = TEXT(""); float Fren = 26.f; };

UENUM()
enum class ETurFaz : uint8 { Dil, Menu, Oyun, Son };

UCLASS()
class ATurOyun : public AGameModeBase
{
	GENERATED_BODY()
public:
	ATurOyun();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void RestartPlayer(AController* NewPlayer) override {}

	FString T(const TCHAR* Tr, const TCHAR* En) const { return bTr ? FString(Tr) : FString(En); }
	void Bas(int32 Id);
	void Basla();
	void Menuye();
	void KameraOtur();
	void KameraKes();   // SetGameCameraCutThisFrame (Issue #7)
	int32 KolBekle = 0;
	void AracDegis(int32 Yeni);
	void Sur(FTurSurucu& S, float Dt, float Gaz, float Dir, bool bEl, const FTurOzellik& O);
	void Pilot(const FTurSurucu& S, const FVector2D& Hedef, float& Gaz, float& Dir, float Hiz) const;
	void Trafik(float Dt);
	void YolaKoy(FTurSurucu& S, FRandomStream& R);
	void SonrakiYol(FTurSurucu& S);
	void Polisler(float Dt);
	void Yarisci(float Dt);
	bool Carpis(FTurSurucu& A, FTurSurucu& B, bool bBSabit);   // gövdeler iç içe girdiyse true
	void Kaydet();
	void Yukle();
	void Foto(const TCHAR* Ad);
	FVector2D KontrolNoktasi(int32 I) const;
	TArray<FVector2D> YarisRotasi(int32 Den, int32 KnBas) const;
	int32 Sira() const;

	UPROPERTY() ACity* G;
	UPROPERTY() ATurHarita* H;
	UPROPERTY() TArray<ATurArac*> Garaj;   // seçilebilir araçlar (oyuncu)
	UPROPERTY() TArray<ATurArac*> Tumu;
	UPROPERTY() TArray<UStaticMeshComponent*> Halkalar;
	UPROPERTY() USynthWave* MotorW;
	UPROPERTY() USynthWave* SirenW;
	UPROPERTY() USynthWave* MuzikW;
	UPROPERTY() USynthWave* CarpW;
	UPROPERTY() UAudioComponent* MotorA;
	UPROPERTY() UAudioComponent* SirenA;
	UPROPERTY() UAudioComponent* MuzikA;
	UPROPERTY() USynthWave* AmbW;
	UPROPERTY() USynthWave* LastikW;
	UPROPERTY() UAudioComponent* AmbA;
	UPROPERTY() UAudioComponent* LastikA;
	// Mr. Anduv! FM: menüde açılış teması, oyunda İstanbul şarkıları (karışık sıra)
	UPROPERTY() UAudioComponent* RadyoA;
	int32 RadyoI = -1, RadyoK = 0; TArray<int32> RadyoSira; bool bRadyo = true, bRadyoVar = false; float RadyoYazi = 0.f;
	bool RadyoCal(int32 Idx);
	int32 Saat = 0;   // 0 öğle, 1 gün batımı, 2 gece
	UPROPERTY() class USpotLightComponent* FarIsik;
	void RadyoSonraki();
	void RadyoTick(float Dt);
	UPROPERTY() UAudioComponent* CarpA;
	UPROPERTY() ATurArac* Tramvay;
	float TramT = 0.f; int32 TramYon = 1;

	FTurSurucu Ben;
	TArray<FTurSurucu> Trafikler, Polis, Rakip;
	// kaldırımda yürüyen yayalar ve Boğaz'da vapurlar
	TArray<FTurYaya> Yayalar;
	UPROPERTY() TArray<class USkeletalMeshComponent*> YayaMesh;
	UPROPERTY() TArray<class UAnimSequence*> YayaAnim;   // 0 yürü, 1 sohbet, 2 telefon, 3 kollar bağlı, 4 koş, 5 yuvarlan, 6 savrul, 7 resmî yürüyüş, 8 bekle
	UPROPERTY() TArray<ATurArac*> Vapurlar;
	TArray<TArray<FVector2D>> VapurRota;
	TArray<float> VapurS, VapurBekle; TArray<int32> VapurYon;
	void YayaKur(); void Yaya(float Dt); void YayaYerlestir(FTurYaya& Y, bool bYakin);
	void VapurKur(); void Vapur(float Dt);

	// Kervan Yolu bölümü (Bandırma Limanı → rüzgâr sahası): ayrı dünya, aynı oyun
	bool bKervan = false;
	int32 AracBas = 0, IstArac = 0;
	FVector2D KvHedef = FVector2D::ZeroVector;
	float KvEnIyi[3] = { 0.f, 0.f, 0.f };
	void BolumAc(bool bKv);
	// kanat tırı (Kervan Yolu birebir): dorse, eskort, telsiz
	UPROPERTY() TArray<UStaticMesh*> GercekAraba;
	UPROPERTY() ATurArac* Dorse = nullptr;
	UPROPERTY() ATurArac* EskortA = nullptr;
	UPROPERTY() ATurArac* EskortB = nullptr;                    // arkadaki refakat (Klasik ESC2: kanat ve kule)
	void KvRefakatFoto(float Dt); void KvDilYaz();   // dünyadaki yazılar: refakat levhası, EDS
	float KvBekleYeri(float Nom, bool bSon) const; float KvBekS[2] = { 101.f, 101.f };   // arkadaki kamyonetin rota başı ve sonu bekleme yeri
	FVector2D KvEskortBP = FVector2D(-1e6f, -1e6f); float KvEskortBYaw = 0.f, EskortBS = -1.f, EskortBOf = 2.3f;
	FVector2D KvEskortP = FVector2D::ZeroVector; float KvEskortYaw = 0.f;   // eskortun düzlem konumu (trafik ondan geçmesin)
	float DorseTh = 0.f, DorseSteer = 0.f, EskortS = -1.f, HasarBekle = 0.f, TelGenel = 0.f, TelSes = 0.f, AltyaziT = 0.f;
	int32 KanatHasar = 0; bool bTelSantiye = false, bTelTeslim = false;
	bool bOlcSakin = false; void AgacOlc(); void GeceFoto(float Dt);   // -KvAgacOlc: ağaçlı dört yerde kare süresi (Agac.cpp)
	void KvSupurOlc(const FVector2D& Kp, const FVector2D& F, const FVector2D& Fd, float Lb); TSet<FString> KvSupurVar;   // -KvSupur: tır ve dorse hangi yol kenarı nesnesine giriyor
	TMap<FString, float> TelBekle; float KvVirS = -1e9f;   // telsizin son söylediği virajın bittiği yer
	FString Altyazi;
	void KervanTir(float Dt);
	// ekip ve servis aracı (Klasik acil.js): otomobil hız sınırları (trafficRules), EDS, ekipte yolcu konforu
	void KervanOto(float Dt);
	void KvTrafikKurali(float Dt);                                 // Klasik trafficRules: sınır levhası, aşım uyarısı, EDS (tır, ekip, servis)
	double KvYasalSure();                                   // rota boyunca parça uzunluğu / o yerde uygulanan sınır (sn)
	int32 KvSinir(float Sp) const;                           // Klasik curLimit: baseLimit (30 / kent 50 / 80), Kariyer'de ağır yükte 30/50
	float KvMHizT = 0.f, KvHizSn = 0.f, KvMerkezBek = 0.f;   // Klasik telsiz.js mHiz, hizSn ve merkez anonsları arası 45 sn
	int32 KvLimit = 80; uint8 KvEdsBit = 0; int32 KvCeza = 0, KvTiket = 0;
	int32 KvKazaN[2] = { 0, 0 };   // CI: çekiciye çarpma, yük teması sayısı
	float KvHasar = 0.f;   // Klasik G.dmg: yük hasarı % (Kariyer'de; sonuçta "Yük durumu")
	void KvKaza(FTurSurucu& S, bool bCekici);
	// Klasik titre() / his.js: tek titreşim kapısı (ayar kapalıysa titretmez, 140 ms içinde ikinci istek gitmez)
	void KvTitre(int32 Ms);
	// sürüş destekleri (Klasik js/surucu.js): şerit takip (L), hız sabitleyici (K), hız limitleyici (J)
	bool bKvSerit = false, bKvLimitle = false, bKvSeritBekle = false, bKvSeritTuttu = false, bKvDestekIpucu = false;
	float KvSabit = 0.f;    // sabitlenen hız (m/s), 0 kapalı; kaydedilmez
	float KvSeritYan = 2.3f; // tırın şeritteki yan konumu (keskin sol virajda geniş)
	void KvDestekBas(int32 K);                              // 0 şerit, 1 sabit, 2 limit
	void KvDestek(float Dt, float& Gaz, float& Dir, bool& bEl);
	float KvSabitHedef(float Sp, float Yon) const;          // Klasik hedefHiz: viraj, öndeki araç, varış, hız sınırı
	int32 YaziB = 0;    // Yazı boyutu: 0 Otomatik, 1 Küçük, 2 Normal, 3 Büyük, 4 Çok büyük
	int32 YaziOto() const;
	// Ayarlar ekranı (KervanAyar.cpp): taslak, kaydet, vazgeç, çıkış sorusu
	bool bEfekt = true; float FmSes = 1.f; int32 GrafikB = 0;   // Ses efektleri; FM düzeyi; Grafik 0 Otomatik, 1 Düşük, 2 Orta, 3 Yüksek
	bool Efk() const { return bSes && bEfekt; }                 // Klasik window.EFK
	// Ayarlar'da klavye ve kolla gezme: satırlar (içerik koordinatında üst, alt; başlık ve alt çubukta alt = 0), odaktaki düğme
	struct FAyOge { TArray<int32> Id; float Y0 = 0.f, Y1 = 0.f; int32 Sec = 0; }; TArray<FAyOge> AyOge; TSet<int32> AyKesik;   /* kayan listede yarısı görünen düğmeler (boy denemesi saymaz) */ int32 AyOdak = -1, AyOdakE = -1; float AyGor = 0.f, AyUst = 0.f, AyAlt = 0.f; int32 AyTasan = 0;   /* listenin ekrandaki üstü ve altı; dışına taşan düğme sayısı (deneme) */
	void AyarGez(int32 Dx, int32 Dy); void TusDene();
	void DugmeDene(); FString KvZor; TArray<FString> KvDeneMetin() const;   // -KvDugmeDene: her düğme yazısı, dil ve yazı boyunda çakışma denetimi
	float KvVirajBak(float Sp, float Sonra, float& DonS, float& Bit, float& Bas, float& Ilk) const; int32 KvVirajKarar(float Sp, float& VirS, bool bAgir, bool bMesgul, float& Don, float& DonS) const;   // 0 sus, 1 viraj, 2 dar viraj   // 150-330 m önde başlayan ilk virajın en keskin 60 m'si (derece), yeri ve bittiği yer; Sonra'ya kadarki yol söylenmiştir
	TMap<int32, int32> AyTaslak; bool bAySoru = false; float AyKay = 0.f, AyKayMax = 0.f, AySonuc = 0.f, AyTop = 0.f; int32 AyBekId = -1; double AySilT = -1.0;
	int32 GrOto = 3, GrKare = 0; double GrSon = 0.0, GrYavas = 0.0;
	int32 AyarOku(int32 K) const; void AyarYaz(int32 K, int32 V); int32 AyarDegisen() const; void AyarUygula(); bool AyarBas(int32 Id); void VeriSil();
	void GrafikUygula(); void GrafikTick();
	bool bHis = true;   // Klasik SAVE.his ("Sarsıntı ve titreşim"); Ayarlar ekranı gelince oradan açılıp kapanacak
	double KvTitreSon = -1.0; int32 KvTitreN = 0;
	UPROPERTY() TArray<class USoundBase*> KvKornaS;   // Ses_korna1–2 (GGBotNet CC0, iki vuruş)
	// oyuncunun kornası, dörtlüsü, sinyali (Klasik korna, dortlu, sinyalStep)
	UPROPERTY() TArray<class USoundBase*> KvTirKornaS;
	UPROPERTY() TArray<class USoundBase*> KvSinyalS;
	TArray<FVector2D> KvIz; float KvDegD = 0.f, KvVirajFoto = -1.f;   // kanat dorsesi: şahmerdanın izi (boji bunu sürer); değen nokta (günlük)
	int32 KvGeriA = 0; float KvGeriS = -1.f, KvGeriT = 0.f, KvOlcT = 0.f, KvOlcB = 0.f, KvOlcBS = 0.f, KvOlcA = 0.f, KvOlcS = 0.f, KvOlcAci = 0.f, KvOlcU = 0.f;   // -KvGeri ve dorse ölçümü
	// firketede kanat lifter'ı (Klasik js/firkete.js)
	TArray<FVector2D> KvFk; bool bKvFkBak = false, bKvFkOto = false, bKvFkKalici = false, bKvFkSaha = false;
	float KvBl = 0.f, KvBlT = 0.f, KvUz = 0.f, KvBlUyT = 0.f; int32 KvBlTavan = 0;
	void KvFirketeBul();
	TArray<FVector2D> KvDar; float KvDarBoy = -1.f;   // kule: karşı aracın içine girmeden beklediği dar virajlar (rota S aralıkları)
	void KvDarBul();
	void KvLifter(float Dt);
	bool bKvDortlu = false; int32 KvLambaFoto = 0; float KvBenKornaT = 0.f, KvSinyalT = 0.f; int32 KvBenKornaN = 0, KvSinyalYon = 0, KvSinyalK = -1;
	void KvBenKorna();
	void KvDortluBas();
	void KvSinyal(float Dt, float Dir);
	int32 KvKornaI = 0, KvKornaN = 0;
	void KvKorna();   // Klasik trafficStep hitCab / hitTr
	UPROPERTY() TArray<class USoundBase*> KvEdsSes;   // Ses_eds1–2 (EDS kamerası bip; Klasik blip(900,900,.15))
	int32 KvEdsI = 0, KvEdsN = 0;
	void KvEdsBip();
	void KvSesYukle();   // Ses_korna1–2, Ses_eds1–2, Ses_spanzet1–2
	float KvAsimT = 0.f, KvUyariT = 0.f, KvLatS = 0.f, KvKonf = 0.f, KvKonfV = 0.f, KvSonS = 0.f, KvToastT = 0.f;
	FString KvToast; FLinearColor KvToastRenk = FLinearColor::White;
	void KvToastGoster(const FString& InYazi, FLinearColor InRenk, float InSure) { KvToast = InYazi; KvToastRenk = InRenk; KvToastT = InSure; }
	int32 KvKonforYuzde() const { return FMath::Max(0, FMath::RoundToInt(100.f - KvKonf * 6.f)); }
	bool TelsizSoyle(const TCHAR* Ad, float Bekleme = 60.f, bool bVir = false);
	float RotaS(const FVector2D& P, int32* OutI = nullptr) const;
	FVector2D RotaNokta(float Sx, FVector2D* OutDir = nullptr) const;
	int32 KvViraj(const FVector2D& P, const FVector2D& Dk) const;   // Klasik trafficStep c.vir (0 yok, 1 ileride, 2 dibinde)
	void KervanYukle();
	// Klasik ↔ Modern: kariyer (1923 sefer, kart metinleri Klasik'ten üretilir: KervanSefer.h)
	int32 KvSekme = 0;            // 0 Serbest (ilk sekme), 1 Kariyer
	TMap<int32, uint8> KvBitti;   // tamamlanan sefer → en iyi yıldız (Klasik SAVE.done)
	FString KvKayitYolu() const;
	bool KvAyniYon(const FTurSurucu& S) const;
	// Sefer Raporu (Klasik showReport; hesap KervanRapor.h)
	TArray<FKvRaporSatir> KvRaporS; FString KvRaporNot; int32 KvYildiz = 0;
	float KvSureSinir = 0.f;      // Klasik G.deadline (sn)
	float KvYol = 0.f; double KvLitre = 0.0;   // Klasik G.dist (m); yakılan motorin (L)
	bool bKvArayuz = false;   // deneme: -KvArayuz
	bool bKvTam = false; float KvTamYaz = 0.f, KvTamCik = 0.f, KvTamYan = 2.f; FVector2D KvTamD = FVector2D(1, 0);   // deneme: -KvTam
	int32 KvAdimBas = 0;          // deneme: -KvAdim=
	float KvDarbe = 0.f, KvCarpBek = 0.f;
	void KvYukTick(float Dt, float Gaz, float Darbe);
	void KvRaporla();
	bool KvRaporVar() const { return bKervan && Sonuc == 5 && KvRaporS.Num() > 0; }
	static FString KvTl(double X);
	static FString KvDk(float Sn);
	UPROPERTY() TArray<class USoundBase*> KvParaS;   // Ses_para1–2 (teslim ödülü)
	UPROPERTY() TArray<class USoundBase*> KvKasaS;   // Ses_kasa1 (kusursuz teslim)
	int64 KvPara = 0; float KvKm = 0.f;
	int32 KvOtoOn = 0;
	int32 KvVirSay[3] = { 0, 0, 0 };   // CI: yol veren araçların viraj sınıfı sayımı (Klasik c.vir)
	float KvEnYakin = 1e9f, KvDorseYakin = 1e9f;   // CI: oyuncu ile trafik arasındaki en kısa mesafe (iç içe geçme denetimi)
	int32 KvSiradaki() const;
	bool KvOynanir(int32 N) const;
	// Kariyer seferi (Klasik resetGame(m,n) + sefer(n)): KvSeferN 0 = Serbest. KvIs = Klasik G.job.type (Serbest tırda kanat).
	int32 KvSeferN = 0; FString KvIs = TEXT("kanat"); FString KvOem; int32 KvSerbestSaat = -1;
	bool bKvBagli = true;          // Klasik G.strapped: Kariyer'de yük spanzetle bağlanmadan gaz kilitli (lockGas)
	float KvBagliUyariT = 0.f;     // Klasik G.warnT: "Önce yükü spanzetle bağla" 2 sn'de bir
	int32 KvSpanzetN = 0;          // CI
	UPROPERTY() ATurArac* DorseKanat = nullptr;
	UPROPERTY() ATurArac* DorseKasa = nullptr;
	UPROPERTY() ATurArac* DorseKule = nullptr;
	UPROPERTY() TArray<class USoundBase*> KvSpanzetS;   // Ses_spanzet1–2 (spanzet cırcırı; Klasik blip(400,700,.2))
	int32 KvSpanzetI = 0;
	void KvSeferBaslat(int32 N);
	double KvNavlun(int32 N) const;   // bugünkü bölge talebiyle (Klasik sefer(n).fee)
	double KvUcret = 0.0;             // yola çıkarken kesinleşen navlun (Klasik G.job.fee)
	void KvSpanzet();              // Klasik doStrap
	bool KvSpanzetDugme() const;   // Klasik setAct(T('strap')): Kariyer'de yük bağlı değil ve tır duruyor
	FString KvGorev() const;       // görev çubuğu (Klasik setObj)
	// Teslim halkası (Klasik ring + ringBeam, yalnız Kariyer): yeşil halka 8–9,2 m, ışık sütunu 8,6 m × 26 m; 150 m'de "Hedefe az kaldı",
	// 12 m içinde "Teslim alanında dur", 0,8 m/s altında TESLİM ET (Klasik startDrone)
	bool KvTeslimHalka() const { return bKervan && KvSeferN > 0 && Arac == 2; }
	bool KvTeslimDugme() const;
	void KvTeslim();
	bool bKvVardi = false;         // Klasik G.arr
	float KvTeslimSure = -1.f;     // Klasik G.deliverT (sn)
	// Drone taraması (Klasik startDrone + updCamera 'drone' + tapScene): TESLİM ET'ten sonra drone yükün çevresinde döner (0,3 rad/sn,
	// sürükleyince oyuncu çevirir), yükün üstündeki işaretlere dokunulur; G.dmg'ye göre 0–3 işaret hasarlı çıkar; hepsi taranınca 1,1 sn sonra sonuç
	TArray<FKvIsaret> KvIsaret;
	bool bKvDrone = false;
	int32 KvTaranan = 0, KvKotu = 0;   // Klasik G.scanned, G.nbad
	float KvOrb = 0.f, KvOrbR = 11.5f, KvDroneT = 0.f, KvRaporT = -1.f, KvIsaretOl = 0.95f;
	FVector KvOrbC = FVector::ZeroVector;
	bool bKvSurukle = false;            // Klasik dragging: sürüklerken drone kendiliğinden dönmez
	float KvFareX = 0.f, KvFareTop = 0.f; bool bKvFare = false;
	float DokunX[5] = { 0.f, 0.f, 0.f, 0.f, 0.f }, DokunTop[5] = { 0.f, 0.f, 0.f, 0.f, 0.f };
	bool DokunDugme[5] = { false, false, false, false, false };
	UPROPERTY() class ACameraActor* KvDroneKam = nullptr;
	UPROPERTY() AActor* KvDroneMdl = nullptr;
	int32 KvDroneBipN = 0;   // CI: tarama sesi sayısı
	void KvDroneBasla();
	void KvDroneTick(float Dt);
	void KvDroneTara(int32 I);
	bool KvDroneDokun(const FVector2D& Ekran);
	void KvDroneBitir();
	// Sahada vinçle indirme (Klasik santiye.js montajBasla ind = true, mtAdim): GAZ'a basılı tut, rüzgâr 12 m/s üstündeyse bırak
	UPROPERTY() class AKvVinc* KvVinc = nullptr;
	UPROPERTY() class AKvVinc* KvVincL = nullptr; void KvLimanVinc(); void KvLimanTick();   // liman vinci (KervanRihtim.cpp)
	UPROPERTY() TArray<UStaticMeshComponent*> KvTakoz;
	bool bKvIndir = false, bKvIndirOto = false, bKvIndirPrim = false, bKvIndirDur = false;
	float KvIndirP = 0.f, KvIndirT = 0.f, KvIndirSonT = -1.f, KvRuz = 7.f, KvRuzT = 0.f, KvInYaw0 = 0.f, KvInYaw1 = 0.f, KvInH = 0.f;
	FVector KvInA = FVector::ZeroVector, KvInB = FVector::ZeroVector;
	int32 KvIndirDurN = 0; bool KvDeneOp = false; float KvDeneP = 0.f;   // CI
	// kısa sefer, dokunmatik direksiyon, tema (KervanKisa.cpp, KervanAyar.cpp)
	int32 KvBoy = 2, KvDirTip = 2, KvTema = 0;   // 0 Kısa / 1 Tam / 2 Otomatik (Kısa); 0 Oklar / 1 Direksiyon / 2 Otomatik (dokunmatikte direksiyon); 0 Sistem / 1 Aydınlık / 2 Koyu (G163)
	bool bKvKisaOk = false, bKvKisaH = false; float KvKisaA = 0.f, KvKisaB = 0.f, KvKisaT = 0.f; FDireksiyon KvTeker;
	bool KvKisaPencere(float& A, float& B) const; void KvKisaTick(); void KvKisaGec(); bool KvTemaAcik() const;
	bool KvTekerVar() const; void DirDene(float Dt); bool bKvDokunGaz = false, bKvDokunFren = false;   // DirDene: -KvDirDene
	float KvTrT = 3.f;   // Klasik G.trT: sıradaki trafik doğumuna kalan süre (sefer başında 3 sn)
	int32 KvDoganN = 0, KvAktifEnCok = 0, KvAyniN = 0;   // CI: doğan araç, aynı anda en çok yoldaki, aynı yönde doğan (0 olmalı)
	float KvTrDis[2] = { 0.f, 0.f }, KvTrDisS[2] = { 0.f, 0.f }, KvTrIc = 1e9f, KvTrIcS = 0.f; int32 KvTrOrn = 0, KvTrDisarda = 0, KvTrOrta = 0;   // otomatik sınama: karşı aracın yoldaki yeri
	void KvTrafikAkis(float Dt);   // Klasik trafficStep doğum/silinme: en çok 4 (telefon) / 5 araç, yalnız karşıdan
	void KvTrafikKapat(FTurSurucu& S);
	int32 KvTasiN = 0; float KvTasiOnEn = 1e9f;   // CI: taşınan aynı yönlü araç, tırın önünde en yakın taşıma
	void KvVincIlerle(float Dt, bool bGaz, float Hiz);   // Klasik mtAdim: rüzgâr, ilerleme, zorlama hasarı
	void KvVincKamera(const FVector& P, const FVector& Vinc, float Uz);
	void KvVincBitisSes();
	UPROPERTY() class AKvHalatci* KvHalatci = nullptr;   // kılavuz halatını tutan yer görevlisi (KervanHalat.cpp)
	void KvHalatBasla(); void KvHalatTick(const FVector& Uc, float Dt);
	float KvHalMin = 1e9f, KvHalVEn = 0.f;   // deneme: görevlinin yüke en yakın yatay uzaklığı (m), en çok hızı
	// vinç ve bariyer sesleri (KervanVincSes.cpp)
	UPROPERTY() TArray<class USoundBase*> KvBariyerS;
	UPROPERTY() TArray<class USoundBase*> KvVincKalkS;
	UPROPERTY() TArray<class USoundBase*> KvVincOturS;
	UPROPERTY() TArray<class USoundBase*> KvVincMotorS;
	UPROPERTY() UAudioComponent* KvVincSesA = nullptr;
	int32 KvVincSesI = 0, KvVincSesN[3] = { 0, 0, 0 }; float KvVincSesP = 0.f, KvVincSesV = 0.f, KvVincSesD = 0.f, KvVincSesK = 1.f;
	void KvVincSesYukle(); void KvVincSes(int32 Olay); void KvVincSesTick(float Dt);
	// Kule segmentinin dikilmesi (KervanMontaj.cpp)
	UPROPERTY() class AKvVinc* KvVincB = nullptr;
	UPROPERTY() TArray<UStaticMeshComponent*> KvKuleSeg;
	UPROPERTY() TArray<UStaticMeshComponent*> KvKuleTakoz;
	int32 KvMontK = 0;   // Marmara'da dikilen segment (Klasik SAVE.mont[bölge].k)
	bool bKvMontaj = false; FTransform KvSegYer; FQuat KvSegQ0 = FQuat::Identity, KvSegQ1 = FQuat::Identity;
	FVector KvKuleYer(int32 K) const;
	void KvSahaKur(); void KvIsaretciKur(class AKvVinc* V, const FVector2D& Bak); void KvKuleEkipKur(); bool bKvEkip = false, bKvEkipFoto = false;
	// Liman çıkışı (KervanLiman.cpp). KvPst: 0 serbest, 1 kapiBekle (belge yok), 2 kapi (belge var), 3 yolda (Klasik G.pst)
	uint8 KvPst = 0; bool bKvKapiAcik = false, bKvBelge = false; float KvKolA = 0.f, KvKapiUyT = 0.f; int32 KvKapiDurN = 0;
	void KvKapiSifirla(); void KvKapiKol(float Dt); void KvKapiTick(float Dt, float& Gaz, bool& bEl); float KvKapiKalan(float Sp) const;
	// güzergâh etüdü (KervanEtut.cpp)
	struct FKvYolEngel { int32 Tip = 0, Id = 0, Ic = 1; float S = 0.f, Alt = 0.f; bool bGizli = false, bSec = true, bVur = false, bAcil = false; TArray<TWeakObjectPtr<UPrimitiveComponent>> Kotu, Iyi; TWeakObjectPtr<UPrimitiveComponent> Yazi; };
	TArray<FKvYolEngel> KvEt; uint32 KvEtutM = 0;   // düzenlenen engeller (kalıcı, kayıtta "e:")
	float KvEtKay = 0.f, KvEtKayMax = 0.f; bool KvEtutAcikP() const { return bKvEtutP && bKvBelge && Mola == 0; } bool KvEtutKaydir(float Dt); bool KvEtutDokunDene(float Dt); TArray<FVector2D> KvIsaretCiz; bool KvDroneDokunDene(float Dt);   // etüt listesi kayar
	bool bKvEtutP = false, bKvEtFoto = false, bKvEtF = false; bool KvEtutFoto(float Dt); double KvEtutTl = 0, KvAcilTl = 0; int32 KvAcilI = -1, KvEtutVurN = 0, KvEtutDurN = 0; float KvAcilT = 0.f;
	// güzergâh deneme sürüşü (Klasik santiye.js, DSN 200000)
	static constexpr int32 KvDsN = 200000; bool bKvDs = false; uint32 KvDsIs = 0, KvDsKac = 0; float KvDsIpT = -1.f;   // bKvDs: bölgede yapıldı (kayıtta "d:1")
	bool KvDeneme() const { return bKervan && KvSeferN >= KvDsN; } bool KvDenemeAcik() const; double KvDenemeUcret() const;
	void KvDenemeSifirla(); void KvDenemeTick(float Dt); int32 KvDenemeDugme() const; FString KvDenemeYazi(int32 I) const; void KvDenemeIsaret();
	bool KvEtutVar() const; bool KvEtutAcik(const FKvYolEngel& O) const; bool KvEtutGizli(const FKvYolEngel& O) const; double KvEtutPay(int32 Tip) const; double KvEtutSecim() const; double KvAcilBedel(int32 Tip) const;
	void KvEtutKur(); void KvEtutCiz(); void KvEtutGorsel(); void KvEtutSifirla(); void KvEtutDevir(FKvYolEngel& O, bool bDevir); void KvEtutOde(); int32 KvEtutOnde(float Sp) const; float KvEtutKalan(float Sp) const;
	int32 KvAcilDugme() const; FString KvAcilYazi(int32 I) const; void KvAcilCagir(); void KvEtutTick(float Dt, float& Gaz); float KvYukTepe() const; void KvEtutBas(int32 I);
	// güzergâhı drone ile keşfet (KervanKesif.cpp)
	struct FKvKesif { int32 Tur = 0; float S = 0.f, Z = 0.f; FVector2D P = FVector2D::ZeroVector; bool bSes = false; };   // 0 viraj, 1 köy, 2 saha
	TArray<FKvKesif> KvKes; bool bKvKesif = false, bKvKesOk = false; float KvKesT = 0.f;
	void KvKesifNoktalar(); void KvKesifBasla(); void KvKesifTick(float Dt); void KvKesifBitir(); FString KvKesifAd(int32 Tur) const; static FLinearColor KvKesifRenk(int32 Tur);
	void KvBelgeAc(); void KvBelgeOde(); void KvBelgeSatir(TArray<FString>& Sart, TArray<TPair<FString, double>>& Bedel) const;
	void KvKuleGoster();
	void KvMontajBasla();
	void KvMontajTick(float Dt, bool bGaz);
	void KvMontajSifirla();
	void KvIndirBasla();
	void KvIndirTick(float Dt, bool bGaz);
	void KvIndirSifirla();
	void KvSonuc();
	void KvDroneSifirla();
	UPROPERTY() class UProceduralMeshComponent* KvHalka = nullptr;
	UPROPERTY() class UProceduralMeshComponent* KvSutun = nullptr;
	UPROPERTY() class UMaterialInstanceDynamic* KvSutunM = nullptr;
	void KvHalkaKur();
	bool KvAgirYuk() const { return KvIs == TEXT("kanat") || KvIs == TEXT("nasel") || KvIs == TEXT("kule") || KvIs == TEXT("aktarma") || KvIs == TEXT("hub"); }   // Klasik HEAVY
	bool KvKanat() const { return KvIs == TEXT("kanat"); }
	bool KvKule() const { return KvIs == TEXT("kule"); }
	bool KvAgirBak(const FVector2D& P, const FVector2D& Dk, float Ahead) const;   // Klasik c.agir yol eğrisi denetimi
	// Mola (Emre'nin kuralı G128; Klasik pauseGame/#pause, #setp, #help): 0 yok, 1 mola ekranı, 2 ayarlar, 3 Nasıl Oynanır. Oyunda Mola > 0 iken her şey durur.
	int32 MolaDon = 0;   // Devam nereye döner: 0 sürüş, 4 yol aktarması
	int32 Mola = 0;
	int32 YardimDon = 0;          // Nasıl Oynanır kapanınca dönülecek ekran (Klasik backTo: 'setp' → ayarlar, 'pause' → mola)
	float YardimKay = 0.f, YardimKayMax = 0.f;   // Nasıl Oynanır kaydırma (px); üst sınırı HUD yerleşimden yazar
	float DokunY[5] = { 0.f, 0.f, 0.f, 0.f, 0.f };   // sürükleyerek kaydırma için son dokunuş yüksekliği
	double MolaMenuT = -1.0;   // Ana Menü iki dokunuşla onaylanır (ilk dokunuşun duvar saati; 4 sn geçerli, Klasik eraseArm gibi)
	bool bArkaIstek = false;   // uygulama arka plana gitti (bildirim, arama, kilit ekranı): sonraki karede mola açılır
	bool bSes = true, bTelsiz = true;   // Klasik SAVE.muted (tersi) ve SAVE.telsiz
	int32 MolaN = 0;           // CI: açılan mola sayısı
	int32 OtoMolaTr = 0;   // CI: mola denetiminde izlenen (yoldaki) trafik aracı
	float OtoMola[3] = { 0.f, 0.f, 0.f };   // CI: molaya girerken süre ve trafik konumu
	FDelegateHandle ArkaH[2];
	void MolaAc();
	void Kurtar();             // Klasik rescue(): "Aracı yola çıkar"
	void SesUygula();
	void AyarKaydet();
	void AyarYukle();
	void ArkaPlan() { bArkaIstek = true; }
	virtual void EndPlay(const EEndPlayReason::Type Neden) override;

	ETurFaz Faz = ETurFaz::Dil;
	bool bTr = true;
	int32 Mod = 0;           // 0 serbest tur, 1 kontrol noktası yarışı, 2 süreli (tek başına, saate karşı)
	int32 Parkur = 0;        // 0..3
	int32 Arac = 0;          // 0 Devrim, 1 Anadol, 2 Ceylan, 3 Tuğ
	int32 Sonuc = 0;         // 1 yarış bitti, 2 yakalandın, 3 kaçtın, 4 süre doldu
	int32 Kn = 0;            // sıradaki kontrol noktası
	float Sure = 0.f, GeriSay = 0.f, Sarsinti = 0.f, Yorunge = 0.f, Aranma = 0.f, KacisT = 0.f, YakalanmaT = 0.f, CarpmaSayac = 0.f, SimgeT = 0.f;
	int32 SonSimge = -1, KameraK = 0, Kazalar = 0;
	// Foto'dan sonra kamera ve sahne bir kare sonra değişir: ekran görüntüsü kare çizilirken alınır (Issue #7)
	TFunction<void()> FotoSonraIs; uint64 FotoSonraKare = 0; int32 KameraSon = 0;
	TArray<int32> GorulenSimge;
	float EnIyi[4] = { 0.f, 0.f, 0.f, 0.f };     // yarış
	float EnIyiZ[4] = { 0.f, 0.f, 0.f, 0.f };    // süreli
	float Limit = 0.f;                          // süreli mod süre sınırı (sn)
	int32 Kirma = 0;

	TArray<FBox2D> DugmeR;
	TArray<int32> DugmeId;
	int32 Uzerinde = -1;
	bool bDokunmatik = false;
	bool OncekiDokun[5] = { false, false, false, false, false };
	static FBox2D DokunR(int32 K, float W, float H);
	static FVector2D GuvenliPx(double Genislik); void IstMenuGez(float Dt);   // çentik payı, piksel (sol, sağ)

	FString FotoDizin, FotoAd;
	bool bOto = false;
	float OtoT = 0.f; int32 OtoKare = 0;
	int32 OtoAdim = 0;
	// tanıtım çekimi (-tanitim=<dizin>): arayüzsüz, sinematik kamerayla sabit 30 kare/sn kare dizisi (Reels için; CI'da Mac çalıştırıcısı)
	bool bTan = false;
	int32 TanAdim = 0, TanKare = 0;
	float TanT = 0.f;
	bool bTanKayit = false;
	FString TanAd;
	float TanYaw = 0.f, TanYawHiz = 0.f, TanPitch = -8.f, TanArm = 1500.f, TanZ = 300.f, TanFov = 50.f;
	void TanTick(float Dt);
	void TanGit(int32 K);
};

// Nasıl Oynanır ekranının sarılmış satırları (HUD önbelleği)
struct FYardimSatir { FString A, B; float Yy = 0.f; uint8 Tur = 0; };   // Tur 0 kart başlığı, 1 kart metni, 2 tuş satırı (A tuş, B iş), 3 imza
struct FYardimKart { float Ust = 0.f, Alt = 0.f; };

UCLASS()
class ATurHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override; void Ekran(); FVector Izdusum(const FVector& Dunya) const; float GuvSol = 0.f, GuvTam = 0.f;   // Ekran: güvenli alanın içi (x 0 = soldaki çentik payının bittiği yer)
private:
	// AHUD'un aynı adlı işlevlerini gölgeler: net yazı tipi, çizmeden ölçme (bOlcum)
	void GetTextSize(const FString& Str, float& W, float& H, UFont* F, float Olcek) const;
	void DrawText(const FString& Str, FLinearColor C, float X, float Yy, UFont* F, float Olcek);
	void DrawRect(FLinearColor C, float X, float Yy, float W, float H);
	void DrawLine(float X0, float Y0, float X1, float Y1, FLinearColor C, float Kal = 0.f);
	TArray<FString> Tara; FString TaraAd; bool bTara = false;   // -KvKontrast
	bool bAcik = false; FLinearColor Tema(FLinearColor C, bool bYazi, bool bTam = false) const;   // Aydınlık tema: panel renkleri çizerken çevrilir (KervanAyar.cpp)
	void DireksiyonCiz(class ATurOyun* O, float Hh); void KisaPaneli(class ATurOyun* O, float W, float Hh);   // KervanKisa.cpp
	float Boy(float Ol) const;                                   // kod boyu → yazı boyutu ayarı ve taban
	float Yuk(float Ol, bool bBuyuk = false) const;              // satır yüksekliği (px)
	float Gn(const FString& Str, float Ol, bool bBuyuk = false) const;
	float DugY(float EnAz, float Ol) const;                      // düğme yüksekliği: en az (1080 birimi) ya da yazının 1,45 katı
	float OrtaGen() const;
	float HarSol = 0.f, HarAlt = 0.f; bool bKartDn = false;   // mini haritanın sol ve alt kenarı (yoksa 0): ortadaki kartlar ona binmez
	void Y(const FString& S, float X, float Yy, float Olcek, FLinearColor C, bool bOrta = false, bool bBuyuk = true, float EnGen = 0.f);
	float YZ(const FString& S, float X, float Yy, float Olcek, FLinearColor C, bool bOrta = false, bool bBuyuk = true, float EnGen = 0.f);   // koyu zeminli (G154); alt satırın yeri
	TArray<FString> Sar(const FString& Str, float EnGen, float Ol, bool bBuyuk = false) const;
	float Metin(const FString& Str, float X, float Yy, float EnGen, float Ol, FLinearColor C, bool bOrta = false);
	float Kart(const FString& Str, float Yy, FLinearColor Zemin, FLinearColor Serit, FLinearColor C, float Ol);
	void DestekYer(ATurOyun* O, float W, float Hh, FString Se[3], FBox2D R[3]) const;   // ŞERİT, SABİT, LİMİT'in yazısı ve yeri
	void Eylem(ATurOyun* O, int32 Id, const FString& Str, float W, float Hh);
	void Sigdir(float Alt, TFunctionRef<float()> Ciz);
	float MenuCiz(ATurOyun* O, float X, float Gen);
	void D(ATurOyun* O, int32 Id, float X, float Yy, float W, float H, const FString& Etiket, bool bSecili, float Olcek);
	float KariyerKarti(ATurOyun* O, float X, float Yy, float Gen); float DenemeKarti(ATurOyun* O, float X, float Yy, float Gen);
	void MolaPaneli(ATurOyun* O, float W, float Hh);
	void EtutPaneli(class ATurOyun* O, float W, float Hh); void EtutIsaret(class ATurOyun* O, TFunctionRef<bool(const FVector2D&, FVector2D&)> Ekran);   // KervanEtut.cpp
	void KesifPaneli(class ATurOyun* O, float W, float Hh); void KesifIsaret(FVector2D K, int32 Tur);   // KervanKesif.cpp
	void BelgePaneli(ATurOyun* O, float W, float Hh);   // Klasik #docs: Sefer Evrakı
	void RaporPaneli(ATurOyun* O, float W, float Hh);   // Klasik #over: Sefer Raporu
	void Yildiz(float X, float Yy, float R, bool bDolu);
	void AyarPaneli(ATurOyun* O, float W, float Hh);
	void YardimPaneli(ATurOyun* O, float W, float Hh);   // Klasik openHelp: HELP kartları, Klavye, Lisanslar ve kaynaklar, imza
	TArray<FYardimSatir> YrSatir; TArray<FYardimKart> YrKart;
	float YrBoy = 0.f; FVector3f YrAnahtar = FVector3f::ZeroVector;   // önbellek: genişlik, dil, yazı ölçeği değişince yeniden sarılır
	static FString KsMetin(int32 I);
	void Harita(ATurOyun* O, float X, float Yy, float R);
	float S = 1.f, TB = 1.f, Ub = 1.f, Tbn = 0.9f, Kc = 1.f;   // Ub yazı boyutu ayarı, Tbn gövde tabanı, Kc sığdırma
	bool bOlcum = false, bHam = false, bDokun = false, bDar = false, bDenet = false;
	TSet<FString> Denetlenen;   // deneme
	struct FKutu { FString Ad; FBox2D R; int32 Tur; }; TArray<FKutu> Kutular; void KutuEkle(const FString& Ad, float X, float Yy, float W, float Hh, int32 Tur); void KutuBak(ATurOyun* O, float W, float Hh); void BoyBak(class ATurOyun* O, float W, float Hh); void DokunBuyut(class ATurOyun* O, float W, float Hh); float DokunBoy() const;   // DokunBoy: 44 nokta, piksel (dokunmatik değilse 0)   // deneme: çakışma denetimi (Tur 0 yazı, 1 kart, 2 düğme, 3 harita)
};
