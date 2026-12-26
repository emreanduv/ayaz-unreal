#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Sound/SoundWaveProcedural.h"
#include "Direksiyon.h"
#include "AyazGame.generated.h"

class USplineComponent;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USpotLightComponent;
class UAudioComponent;
class UCameraComponent;
class USpringArmComponent;
class UTextRenderComponent;
class ACity;
class UAnimSequence;
class AAyazFighter;
class AAyazGameMode;

// Dünyadaki 3B yazılara Türkçe harfli yazı tipini verir (City.cpp). Motorun varsayılanında Ş ve İ yok; her yeni UTextRenderComponent bundan geçer.
void TabelaYazisi(UTextRenderComponent* Tx);
void LevhaYazisi(class UTextRenderComponent* Tx);   // TabelaYazisi + ışık almayan malzeme: koyu yazılı levhalar

// ---------------------------------------------------------------- sound
UCLASS()
class USynthWave : public USoundWaveProcedural
{
	GENERATED_BODY()
public:
	void Setup(int32 InMode);
	void Gen(USoundWaveProcedural* W, int32 Samples);

	float Freq = 50.f;
	float Gain = 0.f;
	float Hit = 0.f;
	float Hit2 = 0.f;
	int32 Mode = 0;
	double Ph = 0, Ph2 = 0, Tm = 0;
	float Lp = 0, Lp2 = 0;
	uint32 Seed = 22222;
};

// ---------------------------------------------------------------- city
UCLASS()
class ACity : public AActor
{
	GENERATED_BODY()
public:
	ACity();

	void BuildAll();
	void LoadBase();
	void TickSnow(const FVector& Cam, float Dt);

	UMaterialInterface* Mat(FLinearColor C, int32 Kind, float Rough = 0.6f, float Power = 0.f);
	// okunur yazı (Issue #14, #16): zemin kendi ışığını verir, yazı ışık almaz; ikisinin gücü saate göre (0 öğle, 1 gün batımı, 2 gece)
	UMaterialInterface* LevhaZemin(FLinearColor C);
	void IsikliYazi(class UTextRenderComponent* Tx);   // koyu zeminde beyaz yazı
	void YaziSaat(int32 Saat);
	UPROPERTY() TArray<class UMaterialInstanceDynamic*> LevhaMat;
	UPROPERTY() TArray<class UTextRenderComponent*> IsikliYazilar;
	UInstancedStaticMeshComponent* Pool(UStaticMesh* M, FLinearColor C, int32 Kind, float Rough, float Power, bool bShadow = true);
	UInstancedStaticMeshComponent* Dinamik(UStaticMesh* M, FLinearColor C, int32 Kind, float Rough, float Power, bool bShadow = true);   // her karede güncellenen örnekler (havuza girmez)
	float ZOfs = 0.f;     // Box/Shape yüksekliğine eklenir (yamaçlı arazide gerçek kot)
	bool bHier = false;   // true: havuzlar hiyerarşik (kümeli uzaklık/görüş kırpması; büyük şehirler için)
	void Box(FVector CM, FVector SizeM, float Yaw, FLinearColor C, int32 Kind = 0, float Rough = 0.7f, float Power = 0.f);
	void Shape(UStaticMesh* M, FVector CM, FVector SizeM, FRotator R, FLinearColor C, int32 Kind = 0, float Rough = 0.7f, float Power = 0.f);
	void Lamp(FVector BaseM, float Yaw, bool bLight);
	void Building(FVector BaseM, float W, float D, float H, float Yaw, int32 Style);
	void Mosque(FVector BaseM, float Dome, int32 Minarets, float MinH, float Yaw);
	void Ferry(FVector CM, float Yaw);
	void Board(FVector BaseM, float Yaw, const FString& Text);
	static FString Urun(int32 Sira);   // panolardaki ürün adları: yalnız mağazada yayında olanlar (Emre, 26 Aralık 2026)
	void Light(FVector PosM, FLinearColor C, float Candela, float RadiusM);
	void BuildArena();
	// Şehir Turu'nun çizim hattı: Poly Haven gerçek modeli (/Game/Gen/Doga/SM_<ad>) verilen kutuya oturtur; yoksa false
	bool Gercek(const TCHAR* Ad, FVector TabanM, FVector BoyutM, float Yaw, bool bCarpisma);
	void Tracer(const FVector& A, const FVector& B);
	void TickFx(float RealDt);
	bool bCollide = false;
	bool bArenaBuilt = false;
	FVector ArenaO = FVector(1350.f, -1350.f, 3.f);   // metres
	TArray<FVector> CoverSpots;                         // metres, enemy spots
	TArray<float> TracerT;
	UPROPERTY() TArray<UStaticMeshComponent*> Tracers;
	UPROPERTY() TArray<UPointLightComponent*> Flicker;
	UPROPERTY() class UExponentialHeightFogComponent* Fog;
	UPROPERTY() TArray<UStaticMeshComponent*> Gates;
	UPROPERTY() TArray<UStaticMeshComponent*> Teas;
	void SetGate(int32 I, bool bOpen);

	bool IsBridge(float D) const;
	float HalfWidthAt(float D) const;
	FVector At(float D) const;      // world cm
	FVector Fwd(float D) const;
	FVector Right(float D) const;
	FVector AtM(float D) const { return At(D) / 100.f; }
	void Project(const FVector& P, float& OutD, float& OutLat, FVector& OutCenter) const;

	UPROPERTY() USceneComponent* Root;
	UPROPERTY() USplineComponent* Route;
	UPROPERTY() TMap<FString, UInstancedStaticMeshComponent*> Pools;
	UPROPERTY() TMap<FString, UMaterialInstanceDynamic*> Mids;
	UPROPERTY() UInstancedStaticMeshComponent* SnowISM;
	UPROPERTY() UStaticMesh* Cube;
	UPROPERTY() UStaticMesh* Cyl;
	UPROPERTY() UStaticMesh* Sph;
	UPROPERTY() UStaticMesh* Cone;
	UPROPERTY() UMaterialInterface* BaseSurf;
	UPROPERTY() UMaterialInterface* BaseGlow;
	UPROPERTY() UMaterialInterface* BaseWater;
	UPROPERTY() UMaterialInterface* BaseFallback;
	UPROPERTY() UMaterialInterface* BaseWTex;
	// fx
	UPROPERTY() TArray<UStaticMeshComponent*> Bits;
	UPROPERTY() UInstancedStaticMeshComponent* Holes;
	TArray<FVector> BitV;
	TArray<float> BitT;
	TArray<uint8> BitK;
	int32 BitNext = 0;
	void Burst(const FVector& P, const FVector& N, int32 Kind);
	void Casing(const FVector& P, const FVector& V);
	void Hole(const FVector& P, const FVector& N);
	void ClearFx();

	TArray<FVector> Flakes;
	TArray<FTransform> FlakeXf;
	float Len = 0.f;
	float BridgeEndD = 0.f;
	FRandomStream Rng;
};

// ---------------------------------------------------------------- car
UCLASS()
class ACarBody : public APawn
{
	GENERATED_BODY()
public:
	ACarBody();
	void Build(ACity* City, int32 InKind, FLinearColor Paint, const FString& Plate);
	void Flash(float T);
	UStaticMeshComponent* Part(UStaticMesh* M, FVector LocM, FVector SizeM, FRotator R, UMaterialInterface* Mt);

	UPROPERTY() USceneComponent* Root;
	UPROPERTY() USceneComponent* Body;
	UPROPERTY() USpringArmComponent* Arm;
	UPROPERTY() UCameraComponent* Cam;
	UPROPERTY() UStaticMeshComponent* RedBulb;
	UPROPERTY() UStaticMeshComponent* BlueBulb;
	UPROPERTY() UPointLightComponent* RedL;
	UPROPERTY() UPointLightComponent* BlueL;

	int32 Kind = 1;     // 0 player, 1 civil, 2 police, 3 taxi, 4 parked
	float D = 0.f, Lat = 0.f, Speed = 0.f, Bump = 0.f;
};

// ---------------------------------------------------------------- shooter
UCLASS()
class AAyazFighter : public ACharacter
{
	GENERATED_BODY()
public:
	AAyazFighter();
	void Setup(AAyazGameMode* GM, bool bInPlayer, FLinearColor Suit, FLinearColor Accent, float InHP);
	void Play(UAnimSequence* A, bool bLoop, float Rate = 1.f);
	void SilahHizala();
	bool bElHizala = false;
	FVector Muzzle() const;
	FVector Chest() const;
	void Fire();

	UPROPERTY() USpringArmComponent* Arm;
	UPROPERTY() UCameraComponent* Cam;
	UPROPERTY() USceneComponent* GunRoot;
	UPROPERTY() UPointLightComponent* Flash;
	UPROPERTY() UStaticMeshComponent* Alev = nullptr;   // namlu alevi (ateş anında 0,05 sn)
	UPROPERTY() UAnimSequence* Cur;

	bool bPlayer = false, bDead = false, bActive = false;
	float HP = 100.f, MaxHP = 100.f;
	float FlashT = 0.f, FireCd = 0.f, StateT = 0.f, HitT = 0.f;
	int32 AIState = 0;   // 0 hidden, 1 peeking
	FVector Spot = FVector::ZeroVector;
	float BaseYawOff = -90.f;
	float RunT = 0.f;
	FVector LastPos = FVector::ZeroVector;
	UPROPERTY() TArray<USkeletalMeshComponent*> Parts;
	UPROPERTY() TArray<UStaticMeshComponent*> PistolParts;
	UPROPERTY() TArray<UStaticMeshComponent*> ShotgunParts;
	void SetShotgun(bool bOn);
};

// ---------------------------------------------------------------- game
UENUM()
enum class EAyazPhase : uint8 { Lang, Menu, Play, End, Comic };

UCLASS()
class AAyazGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AAyazGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void RestartPlayer(AController* NewPlayer) override {}

	FString T(const TCHAR* Tr, const TCHAR* En) const { return bTr ? FString(Tr) : FString(En); }
	void PlaceAtStart();
	void StartRun();
	void ToMenu();
	void Press(int32 Id);
	void UpdatePlayer(float Dt, float Thr, float Steer, bool bHand);
	void UpdateTraffic(float Dt);
	void UpdatePolice(float Dt);
	void Crash(float Strength);
	void AutoPilot(float& Thr, float& Steer);
	void Shot(const TCHAR* Name);
	// shooter (Antrepo)
	void StartShooter();
	void EndShooter();
	void UpdateShooter(float Dt, FVector2D Move, bool bDive, bool bSlowPressed, float LookX);
	UAnimSequence* FindAnim(std::initializer_list<const TCHAR*> Keys);
	void LoadAnims();
	static FBox2D TouchRect2(int32 K, float W, float H);   // 0 stick, 1 dive, 2 slow-mo
	UPROPERTY() AAyazFighter* Hero;
	UPROPERTY() AAyazFighter* Target;
	AAyazFighter* SpawnFoe(const FVector& SpotM, bool bBoss, const FVector* EntryM);
	void BeginStage(int32 S);
	int32 Stage = 1;
	bool bReinforced = false;
	float StageMsgT = 0.f;
	float TeaMsgT = 0.f;
	UPROPERTY() TArray<AAyazFighter*> Foes;
	UPROPERTY() TArray<UAnimSequence*> AllAnims;
	bool bMixamo = false;   // Ayaz: Mixamo karakter + hareket seti yüklendiyse (Tools/Art/Mixamo)
	UPROPERTY() USynthWave* GunW;
	UPROPERTY() UAudioComponent* GunA;
	UPROPERTY() USynthWave* FxW;
	UPROPERTY() UAudioComponent* FxA;
	UPROPERTY() USynthWave* MusicW;
	UPROPERTY() UAudioComponent* MusicA;
	UAnimSequence* AReload = nullptr;
	UAnimSequence* AGetUp = nullptr;   // Mixamo "Getting Up From Back": sırtüstü atlayıştan kalkış
	float GetUpT = 0.f;
	int32 Ammo = 12;
	int32 Shells = 0;      // > 0 while carrying the shotgun
	UPROPERTY() UStaticMeshComponent* ShotgunPickup;
	float ReloadT = 0.f, KillCamT = 0.f;
	int32 ComicSet = 0, ComicIdx = 0;
	float ComicT = 0.f;
	void NextComic();
	UAnimSequence *AIdle = nullptr, *AAim = nullptr, *AShoot = nullptr, *AJog = nullptr, *ASprint = nullptr, *ACrouch = nullptr, *ADeath = nullptr, *ADive = nullptr, *AHit = nullptr, *AWalk = nullptr;
	float Slow = 1.f, SlowOn = 0.f, DiveT = 0.f, CamYaw = 0.f, KillFlash = 0.f;
	FVector DiveDir = FVector::ForwardVector;   // shootdodge: atlayış yönü (dünya)
	bool bAutoDive = false;
	void SilahTani();   // CI ekran görüntüsü: atlayışı kendiliğinden tetikler
	bool bDiveAir = false;                       // havada mı (yere değince yatış başlar)
	FVector MeshLoc0 = FVector::ZeroVector;     // kahraman örgüsünün dik duruştaki yeri
	bool bSlow = false;
	int32 FoesLeft = 0;
	FVector2D StickO = FVector2D::ZeroVector, StickV = FVector2D::ZeroVector;
	int32 StickTouch = -1, LookTouch = -1;
	FVector2D LookPrev = FVector2D::ZeroVector;
	static FBox2D TouchRect(int32 K, float W, float H);   // 0 left,1 right,2 brake,3 gas,4 handbrake,5 pause
	bool bTouchUI = false;
	bool PrevTouch[5] = { false, false, false, false, false };
	FDireksiyon Teker; int32 DirTip = 2;   // Ayarlar'daki Direksiyon seçimi (ayar.sav); 2 Otomatik: dokunmatikte direksiyon
	bool TekerVar() const { return bTouchUI && DirTip != 0 && Phase == EAyazPhase::Play && Mode != 2; }   // yaya bölümünde sol çubuk kalır
	bool bTestGaz = false, bTestFren = false; void DirDene(float Dt);   // deneme: -KvDirDene

	UPROPERTY() ACity* City;
	UPROPERTY() ACarBody* Player;
	UPROPERTY() TArray<ACarBody*> Traffic;
	UPROPERTY() TArray<ACarBody*> Police;
	UPROPERTY() USynthWave* EngineW;
	UPROPERTY() USynthWave* SirenW;
	UPROPERTY() USynthWave* WindW;
	UPROPERTY() UAudioComponent* EngineA;
	UPROPERTY() UAudioComponent* SirenA;
	UPROPERTY() UAudioComponent* WindA;

	EAyazPhase Phase = EAyazPhase::Lang;
	bool bTr = true;
	int32 Mode = 0;        // 0 free ride, 1 chase, 2 antrepo
	int32 Result = 0;      // 1 escaped, 2 caught, 3 arrived (free)
	float Heat = 0.f, RunTime = 0.f, Shake = 0.f, Countdown = 0.f, Orbit = 0.f, ContactCd = 0.f;
	FVector2D Vel = FVector2D::ZeroVector;
	FVector Pos = FVector::ZeroVector;
	float Yaw = 0.f, PD = 0.f, PLat = 0.f, Fs = 0.f, SteerVis = 0.f, NearPolice = 999.f, BestTime = 0.f;
	float LastThr = 0.f;

	TArray<FBox2D> BtnRects;
	TArray<int32> BtnIds;
	int32 Hover = -1;

	// automated screenshot run (CI)
	FString ShotDir, ShotAd;   // ShotAd: bu karede çekilen fotoğraf (-KvKontrast ölçümü)
	bool bAyArayuz = false; void ArayuzGez(float Dt);   // deneme: -AyazArayuz
	bool bAuto = false;
	float AutoT = 0.f;
	int32 AutoStep = 0;
};

UCLASS()
class AAyazHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
private:
	float Txt(const FString& S, float X, float Y, float Scale, FLinearColor C, bool bCenter = false, bool bBig = true);   // sonraki satırın yeri
	float Par(const FString& Str, float X, float Y, float En, float Scale, FLinearColor C, bool bCenter);   // sarılmış yazı
	void Etiket(const FString& Str, const FBox2D& R, float Scale, FLinearColor C);
	float Olc(float Scale, bool bBig) const; float Yuk(float Scale, bool bBig) const; float Gn(const FString& Str, float Scale, bool bBig) const;
	TArray<FString> Sar(const FString& Str, float En, float Scale, bool bBig) const;
	float EnAz = 20.f;
	void Btn(AAyazGameMode* GM, int32 Id, float X, float Y, float W, float H, const FString& Label, bool bSel, float Scale);
	float S = 1.f;
	float TB = 1.f;
	// -KvKontrast: Tools/arayuz_kontrast.py için yazı yerleri (G154)
	TArray<FString> Tara; FString TaraAd; bool bTara = false, bPlaka = false;
	void DrawRect(FLinearColor C, float X, float Y, float W, float H);
};
