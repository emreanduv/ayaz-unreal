#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Sound/SoundWaveProcedural.h"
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
	void TickSnow(const FVector& Cam, float Dt);

	UMaterialInterface* Mat(FLinearColor C, int32 Kind, float Rough = 0.6f, float Power = 0.f);
	UInstancedStaticMeshComponent* Pool(UStaticMesh* M, FLinearColor C, int32 Kind, float Rough, float Power, bool bShadow = true);
	void Box(FVector CM, FVector SizeM, float Yaw, FLinearColor C, int32 Kind = 0, float Rough = 0.7f, float Power = 0.f);
	void Shape(UStaticMesh* M, FVector CM, FVector SizeM, FRotator R, FLinearColor C, int32 Kind = 0, float Rough = 0.7f, float Power = 0.f);
	void Lamp(FVector BaseM, float Yaw, bool bLight);
	void Building(FVector BaseM, float W, float D, float H, float Yaw, int32 Style);
	void Mosque(FVector BaseM, float Dome, int32 Minarets, float MinH, float Yaw);
	void Ferry(FVector CM, float Yaw);
	void Board(FVector BaseM, float Yaw, const FString& Text);
	void Light(FVector PosM, FLinearColor C, float Candela, float RadiusM);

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

// ---------------------------------------------------------------- game
UENUM()
enum class EAyazPhase : uint8 { Lang, Menu, Play, End };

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
	static FBox2D TouchRect(int32 K, float W, float H);   // 0 left,1 right,2 brake,3 gas,4 handbrake,5 pause
	bool bTouchUI = false;
	bool PrevTouch[5] = { false, false, false, false, false };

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
	int32 Mode = 0;        // 0 free ride, 1 chase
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
	FString ShotDir;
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
	void Txt(const FString& S, float X, float Y, float Scale, FLinearColor C, bool bCenter = false, bool bBig = true);
	void Btn(AAyazGameMode* GM, int32 Id, float X, float Y, float W, float H, const FString& Label, bool bSel, float Scale);
	float S = 1.f;
	float TB = 1.f;
};
