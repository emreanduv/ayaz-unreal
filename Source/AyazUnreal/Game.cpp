#include "AyazGame.h"
#include "YaziTara.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/AudioComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "Engine/GameViewportClient.h"

// ================================================================ synth
void USynthWave::Setup(int32 InMode)
{
	Mode = InMode;
	SetSampleRate(44100);
	NumChannels = 1;
	Duration = INDEFINITELY_LOOPING_DURATION;
	SoundGroup = SOUNDGROUP_Default;
	bLooping = false;
	Seed = 1923u + InMode * 7919u;
	OnSoundWaveProceduralUnderflow.BindUObject(this, &USynthWave::Gen);
}

void USynthWave::Gen(USoundWaveProcedural* W, int32 Samples)
{
	if (Samples <= 0) return;
	TArray<int16> Buf;
	Buf.SetNumUninitialized(Samples);
	const double SR = 44100.0;
	const float G = Gain, F = Freq;
	for (int32 i = 0; i < Samples; ++i)
	{
		Tm += 1.0 / SR;
		Seed = Seed * 1664525u + 1013904223u;
		const float Nz = (float)((Seed >> 9) & 0xFFFF) / 32768.f - 1.f;
		float V = 0.f;
		if (Mode == 0)          // engine + crash noise
		{
			Ph += F / SR; if (Ph > 1.0) Ph -= 1.0;
			Ph2 += F * 0.5 / SR; if (Ph2 > 1.0) Ph2 -= 1.0;
			const float Saw = (float)(2.0 * Ph - 1.0);
			const float Sq = Ph2 < 0.5 ? 1.f : -1.f;
			const float Raw = Saw * 0.55f + Sq * 0.35f + Nz * 0.22f;
			Lp += (Raw - Lp) * 0.16f;
			V = Lp * G;
			Hit *= 0.99986f;
			Lp2 += (Nz - Lp2) * 0.09f;
			V += Lp2 * Hit * 1.4f;
		}
		else if (Mode == 1)     // two-tone siren
		{
			const double Fs = FMath::Fmod(Tm, 1.3) < 0.65 ? 640.0 : 880.0;
			Ph += Fs / SR; if (Ph > 1.0) Ph -= 1.0;
			const float Tri = (float)(4.0 * FMath::Abs(Ph - 0.5) - 1.0);
			V = (Tri * 0.7f + (Ph < 0.5 ? 0.22f : -0.22f)) * G;
		}
		else if (Mode == 3)     // gunshot: crack + low thump
		{
			Hit *= 0.99935f;
			Ph += 62.0 / SR; if (Ph > 1.0) Ph -= 1.0;
			Lp += (Nz - Lp) * 0.35f;
			V = (Lp * 1.6f * Hit + FMath::Sin((float)(Ph * 2.0 * PI)) * Hit * Hit * 0.9f) * G;
		}
		else if (Mode == 4)     // fx: reload clicks (Hit) + brass casing tinks (Hit2)
		{
			Hit *= 0.9985f; Hit2 *= 0.99965f;
			Ph += 2100.0 / SR; if (Ph > 1.0) Ph -= 1.0;
			Ph2 += 3900.0 / SR; if (Ph2 > 1.0) Ph2 -= 1.0;
			V = ((Ph < 0.5 ? 1.f : -1.f) * Hit * 0.5f + Nz * Hit * 0.3f + FMath::Sin((float)(Ph2 * 2.0 * PI)) * Hit2 * 0.35f) * G;
		}
		else if (Mode == 5)     // music: dark pulsing drone
		{
			const double Beat = FMath::Fmod(Tm, 1.6) / 1.6;
			const float Env = (float)FMath::Exp(-Beat * 5.0);
			Ph += 55.0 / SR; if (Ph > 1.0) Ph -= 1.0;
			Ph2 += 82.4 / SR; if (Ph2 > 1.0) Ph2 -= 1.0;
			const float Saw = (float)(2.0 * Ph - 1.0) * 0.5f + (float)(2.0 * Ph2 - 1.0) * 0.3f;
			Lp += (Saw - Lp) * 0.02f;
			const float Hi = FMath::Sin((float)(Tm * 2.0 * PI * 659.25)) * 0.05f * (0.5f + 0.5f * FMath::Sin((float)Tm * 0.21f));
			V = (Lp * (0.55f + Env * 0.9f) + FMath::Sin((float)(Tm * 2.0 * PI * 41.2)) * Env * 0.5f + Hi) * G;
		}
		else if (Mode == 6)     // güneşli şehir: 9/8 karşılama ritmi, saz tınısı, bas
		{
			static const float Mel[] = { 587.33f, 659.25f, 739.99f, 783.99f, 880.f, 783.99f, 739.99f, 659.25f, 587.33f,
			                             659.25f, 739.99f, 659.25f, 587.33f, 554.37f, 587.33f, 659.25f, 587.33f, 0.f };
			static const float Bass[] = { 146.83f, 146.83f, 196.f, 220.f };
			const double Step = 60.0 / 132.0 / 2.0;           // sekizlik
			const double Pos = Tm / Step;
			const int32 N = (int32)Pos;
			const float Tin = (float)((Pos - N) * Step);
			const float F1 = Mel[N % 18];
			if (F1 > 0.f) { Ph += F1 / SR; if (Ph > 1.0) Ph -= 1.0; }
			const float Tri = (float)(4.0 * FMath::Abs(Ph - 0.5) - 1.0);
			const float Pl = FMath::Exp(-Tin * 9.f) * (F1 > 0.f ? 1.f : 0.f);
			const float FB = Bass[(N / 9) % 4];
			Ph2 += FB / SR; if (Ph2 > 1.0) Ph2 -= 1.0;
			const int32 In9 = N % 9;                           // 2+2+2+3
			const bool bDum = In9 == 0 || In9 == 6, bTek = In9 == 2 || In9 == 4 || In9 == 8;
			const float Dr = FMath::Exp(-Tin * (bDum ? 18.f : 40.f));
			Lp += (Nz - Lp) * 0.5f;
			V = (Tri * Pl * 0.32f + (Tri * Tri * Tri) * Pl * 0.12f
				+ FMath::Sin((float)(Ph2 * 2.0 * PI)) * 0.22f
				+ (bDum ? FMath::Sin((float)(Tin * 2.0 * PI * 70.0)) * Dr * 0.7f : 0.f)
				+ (bTek ? Lp * Dr * 0.35f : 0.f)) * G;
		}
		else if (Mode == 7)     // şehir ambiyansı: uzak trafik uğultusu, martılar; Hit = vapur düdüğü
		{
			Lp += (Nz - Lp) * 0.012f;
			Lp2 += (Lp - Lp2) * 0.05f;
			float Mart = 0.f;
			for (int32 k = 0; k < 2; ++k)
			{
				const double Per = k ? 11.7 : 8.3, Cyc = FMath::Fmod(Tm + k * 3.1, Per);
				if (Cyc < 1.15)
				{
					const double Tc = FMath::Fmod(Cyc, 0.38);
					if (Tc < 0.28)
					{
						const double Fm = 1850.0 - Tc * 2300.0 + FMath::Sin(Tc * 95.0) * 70.0 - k * 180.0;
						if (k) { Ph2 += Fm / SR; if (Ph2 > 1.0) Ph2 -= 1.0; } else { Ph += Fm / SR; if (Ph > 1.0) Ph -= 1.0; }
						const double Pk = k ? Ph2 : Ph;
						Mart += (float)(FMath::Sin(Pk * 2.0 * PI) + 0.35 * FMath::Sin(Pk * 4.0 * PI)) * (float)FMath::Sin(PI * Tc / 0.28) * (k ? 0.10f : 0.14f);
					}
				}
			}
			Hit *= 0.999975f;
			const float Duduk = Hit > 0.002f ? (float)(FMath::Sin(Tm * 2.0 * PI * 98.0) * 0.6 + FMath::Sin(Tm * 2.0 * PI * 147.0) * 0.4 + FMath::Sin(Tm * 2.0 * PI * 196.0) * 0.15) * FMath::Min(1.f, (1.f - Hit) * 30.f + 0.05f) * Hit : 0.f;
			V = (Lp2 * 5.f + Mart + Duduk * 0.5f) * G;
		}
		else if (Mode == 8)     // lastik sürtünmesi: dar bantlı, titreşen gıcırtı
		{
			const double Fq = 1050.0 + FMath::Sin(Tm * 37.0) * 140.0 + Nz * 90.0;
			Ph += Fq / SR; if (Ph > 1.0) Ph -= 1.0;
			Lp += (Nz - Lp) * 0.3f;
			V = ((float)FMath::Sin(Ph * 2.0 * PI) * 0.6f + Lp * 0.5f) * G;
		}
		else                    // winter wind
		{
			const float Cut = 0.006f + 0.012f * (0.5f + 0.5f * FMath::Sin((float)Tm * 0.37f) * FMath::Sin((float)Tm * 0.11f + 1.f));
			Lp += (Nz - Lp) * Cut;
			Lp2 += (Lp - Lp2) * 0.04f;
			V = (Lp * 4.0f + Lp2 * 3.0f) * G;
		}
		Buf[i] = (int16)(FMath::Clamp(V, -1.f, 1.f) * 30000.f);
	}
	W->QueueAudio(reinterpret_cast<const uint8*>(Buf.GetData()), Samples * sizeof(int16));
}

// ================================================================ car
ACarBody::ACarBody()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	AutoPossessAI = EAutoPossessAI::Disabled;
}

UStaticMeshComponent* ACarBody::Part(UStaticMesh* M, FVector LocM, FVector SizeM, FRotator R, UMaterialInterface* Mt)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(M);
	C->SetMaterial(0, Mt);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetupAttachment(Body);
	C->SetRelativeLocation(LocM * 100.f);
	C->SetRelativeRotation(R);
	C->SetRelativeScale3D(SizeM);
	C->RegisterComponent();
	return C;
}

void ACarBody::Build(ACity* City, int32 InKind, FLinearColor Paint, const FString& Plate)
{
	Kind = InKind;
	UStaticMesh* Cube = City->Cube;
	UStaticMesh* Cyl = City->Cyl;
	const bool bPolice = Kind == 2;
	const FLinearColor Body0 = bPolice ? FLinearColor(0.7f, 0.72f, 0.74f) : Paint;
	UMaterialInterface* PaintM = City->Mat(Body0, 0, Kind == 4 ? 0.6f : 0.22f, 0.35f);
	UMaterialInterface* Glass = City->Mat(FLinearColor(0.01f, 0.012f, 0.015f), 0, 0.05f, 0.5f);
	UMaterialInterface* Chrome = City->Mat(FLinearColor(0.6f, 0.6f, 0.62f), 0, 0.2f, 1.f);
	UMaterialInterface* Black = City->Mat(FLinearColor(0.012f, 0.012f, 0.012f), 0, 0.6f, 0.f);
	UMaterialInterface* Snow = City->Mat(FLinearColor(0.8f, 0.82f, 0.86f), 0, 0.9f, 0.f);

	// boxy 70s sedan silhouette
	Part(Cube, FVector(0, 0, 0.6f), FVector(4.4f, 1.72f, 0.58f), FRotator::ZeroRotator, PaintM);
	Part(Cube, FVector(1.45f, 0, 0.92f), FVector(1.4f, 1.66f, 0.08f), FRotator(-2.f, 0, 0), PaintM);   // hood
	Part(Cube, FVector(-1.65f, 0, 0.92f), FVector(1.0f, 1.66f, 0.08f), FRotator::ZeroRotator, PaintM);  // trunk
	Part(Cube, FVector(-0.2f, 0, 1.17f), FVector(2.1f, 1.56f, 0.5f), FRotator::ZeroRotator, Glass);
	Part(Cube, FVector(-0.2f, 0, 1.44f), FVector(1.9f, 1.52f, 0.06f), FRotator::ZeroRotator, PaintM);   // roof
	for (int32 s = -1; s <= 1; s += 2)
	{
		Part(Cube, FVector(0.86f, s * 0.77f, 1.17f), FVector(0.08f, 0.06f, 0.5f), FRotator::ZeroRotator, PaintM); // A pillar
		Part(Cube, FVector(-1.26f, s * 0.77f, 1.17f), FVector(0.08f, 0.06f, 0.5f), FRotator::ZeroRotator, PaintM);
	}
	Part(Cube, FVector(2.24f, 0, 0.45f), FVector(0.12f, 1.78f, 0.2f), FRotator::ZeroRotator, Chrome);
	Part(Cube, FVector(-2.24f, 0, 0.45f), FVector(0.12f, 1.78f, 0.2f), FRotator::ZeroRotator, Chrome);
	Part(Cube, FVector(2.21f, 0, 0.7f), FVector(0.05f, 1.0f, 0.22f), FRotator::ZeroRotator, Black);
	for (int32 s = -1; s <= 1; s += 2)
		for (int32 a = -1; a <= 1; a += 2)
			Part(Cyl, FVector(a * 1.38f, s * 0.8f, 0.32f), FVector(0.64f, 0.64f, 0.24f), FRotator(0, 0, 90.f), Black);

	const bool bLights = Kind != 4;
	const bool bMob = PLATFORM_IOS || PLATFORM_ANDROID;
	UMaterialInterface* Head = City->Mat(FLinearColor(1.f, 0.93f, 0.78f), 1, 0.5f, bLights ? (bMob ? 5.f : 40.f) : 0.2f);
	UMaterialInterface* Tail = City->Mat(FLinearColor(1.f, 0.04f, 0.02f), 1, 0.5f, bLights ? (bMob ? 4.f : 14.f) : 0.2f);
	for (int32 s = -1; s <= 1; s += 2)
	{
		Part(Cube, FVector(2.22f, s * 0.62f, 0.7f), FVector(0.06f, 0.3f, 0.18f), FRotator::ZeroRotator, Head);
		Part(Cube, FVector(-2.22f, s * 0.62f, 0.72f), FVector(0.06f, 0.38f, 0.13f), FRotator::ZeroRotator, Tail);
	}
	UMaterialInterface* PlateM = City->Mat(FLinearColor(0.85f, 0.85f, 0.82f), 1, 0.5f, 0.6f);   // plaka lambası
	Part(Cube, FVector(2.31f, 0, 0.45f), FVector(0.02f, 0.52f, 0.12f), FRotator::ZeroRotator, PlateM);
	Part(Cube, FVector(-2.31f, 0, 0.6f), FVector(0.02f, 0.52f, 0.12f), FRotator::ZeroRotator, PlateM);
	if (!Plate.IsEmpty())
	{
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(this); LevhaYazisi(T);
		T->SetupAttachment(Body);
		T->RegisterComponent();
		T->SetRelativeLocation(FVector(-232.5f, 0, 60.f));
		T->SetRelativeRotation(FRotator(0, 180.f, 0));
		T->SetText(FText::FromString(Plate));
		T->SetHorizontalAlignment(EHTA_Center);
		T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetWorldSize(8.f);
		T->SetTextRenderColor(FColor::Black);
	}

	if (bPolice)
	{
		UMaterialInterface* Blue = City->Mat(FLinearColor(0.02f, 0.05f, 0.25f), 0, 0.3f, 0.2f);
		for (int32 s = -1; s <= 1; s += 2)
			Part(Cube, FVector(0, s * 0.87f, 0.62f), FVector(4.2f, 0.02f, 0.16f), FRotator::ZeroRotator, Blue);
		Part(Cube, FVector(-0.2f, 0, 1.52f), FVector(0.3f, 1.2f, 0.1f), FRotator::ZeroRotator, Black);
		RedBulb = Part(Cube, FVector(-0.2f, -0.33f, 1.6f), FVector(0.26f, 0.44f, 0.1f), FRotator::ZeroRotator, City->Mat(FLinearColor(1.f, 0.05f, 0.04f), 1, 0.5f, 60.f));
		BlueBulb = Part(Cube, FVector(-0.2f, 0.33f, 1.6f), FVector(0.26f, 0.44f, 0.1f), FRotator::ZeroRotator, City->Mat(FLinearColor(0.08f, 0.25f, 1.f), 1, 0.5f, 80.f));
		auto MakeL = [this](FVector LocCm, FLinearColor C)
		{
			UPointLightComponent* L = NewObject<UPointLightComponent>(this);
			L->SetMobility(EComponentMobility::Movable);
			L->SetupAttachment(Body);
			L->RegisterComponent();
			L->SetRelativeLocation(LocCm);
			L->SetIntensityUnits(ELightUnits::Candelas);
			L->SetIntensity(1800.f);
			L->SetAttenuationRadius(1800.f);
			L->SetLightColor(C);
			L->SetCastShadows(false);
			L->SetVolumetricScatteringIntensity(3.f);
			return L;
		};
		RedL = MakeL(FVector(-20, -40, 185), FLinearColor(1.f, 0.08f, 0.05f));
		BlueL = MakeL(FVector(-20, 40, 185), FLinearColor(0.1f, 0.3f, 1.f));
	}
	if (Kind == 3)
	{
		Part(Cube, FVector(-0.2f, 0, 1.56f), FVector(0.3f, 0.7f, 0.16f), FRotator::ZeroRotator, City->Mat(FLinearColor(1.f, 0.85f, 0.35f), 1, 0.5f, 12.f));
	}
	if (Kind == 4)
	{
		Part(Cube, FVector(-0.2f, 0, 1.5f), FVector(1.95f, 1.56f, 0.12f), FRotator(0, 0, 0), Snow);
		Part(Cube, FVector(1.45f, 0, 0.98f), FVector(1.35f, 1.6f, 0.08f), FRotator(-2.f, 0, 0), Snow);
		Part(Cube, FVector(-1.65f, 0, 0.98f), FVector(0.95f, 1.6f, 0.08f), FRotator::ZeroRotator, Snow);
	}
	if (Kind == 0 || bPolice)
	{
		for (int32 s = -1; s <= 1; s += 2)
		{
			USpotLightComponent* L = NewObject<USpotLightComponent>(this);
			L->SetMobility(EComponentMobility::Movable);
			L->SetupAttachment(Body);
			L->RegisterComponent();
			L->SetRelativeLocation(FVector(235.f, s * 62.f, 70.f));
			L->SetRelativeRotation(FRotator(-6.f, 0, 0));
			L->SetIntensityUnits(ELightUnits::Candelas);
			L->SetIntensity((Kind == 0 ? 12000.f : 6000.f) * (bMob ? 0.25f : 1.f));
			L->SetAttenuationRadius(6500.f);
			L->SetInnerConeAngle(12.f);
			L->SetOuterConeAngle(32.f);
			L->SetLightColor(FLinearColor(1.f, 0.9f, 0.72f));
			L->SetCastShadows(Kind == 0);
			L->SetVolumetricScatteringIntensity(1.5f);
		}
	}
	if (Kind == 0)
	{
		Arm = NewObject<USpringArmComponent>(this);
		Arm->SetupAttachment(Root);
		Arm->TargetArmLength = 820.f;
		Arm->SocketOffset = FVector(0, 0, 230.f);
		Arm->bDoCollisionTest = false;
		Arm->bEnableCameraLag = true;
		Arm->CameraLagSpeed = 7.f;
		Arm->bEnableCameraRotationLag = true;
		Arm->CameraRotationLagSpeed = 4.5f;
		Arm->bInheritPitch = false;
		Arm->bInheritRoll = false;
		Arm->RegisterComponent();
		Arm->SetRelativeRotation(FRotator(-9.f, 0, 0));
		Cam = NewObject<UCameraComponent>(this);
		Cam->SetupAttachment(Arm, USpringArmComponent::SocketName);
		Cam->RegisterComponent();
		Cam->SetFieldOfView(75.f);
		Cam->PostProcessBlendWeight = 0.f;
	}
}

void ACarBody::Flash(float T)
{
	if (!RedBulb) return;
	const int32 Ph = FMath::FloorToInt(T * 7.f) % 4;
	const bool bRed = (Ph == 0 || Ph == 1) && (FMath::FloorToInt(T * 14.f) % 2 == 0);
	const bool bBlue = (Ph == 2 || Ph == 3) && (FMath::FloorToInt(T * 14.f) % 2 == 0);
	RedBulb->SetVisibility(bRed);
	BlueBulb->SetVisibility(bBlue);
	RedL->SetIntensity(bRed ? 2600.f : 0.f);
	BlueL->SetIntensity(bBlue ? 3200.f : 0.f);
}

// ================================================================ game mode
AAyazGameMode::AAyazGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr;
	HUDClass = AAyazHUD::StaticClass();
	bTouchUI = PLATFORM_IOS || PLATFORM_ANDROID;
}

FBox2D AAyazGameMode::TouchRect(int32 K, float W, float H)
{
	const float S = H / 1080.f;
	const float B = 230.f * S, M = 40.f * S, Y = H - B - M;
	switch (K)
	{
	case 0: return FBox2D(FVector2D(M, Y), FVector2D(M + B, Y + B));
	case 1: return FBox2D(FVector2D(M * 2 + B, Y), FVector2D(M * 2 + B * 2, Y + B));
	case 2: return FBox2D(FVector2D(W - M * 2 - B * 2, Y), FVector2D(W - M * 2 - B, Y + B));
	case 3: return FBox2D(FVector2D(W - M - B, Y - B * 0.4f), FVector2D(W - M, Y + B));
	case 4: return FBox2D(FVector2D(W - M * 2 - B * 2, Y - B * 0.55f - M), FVector2D(W - M * 2 - B, Y - M));
	default: return FBox2D(FVector2D(W - 150.f * S, 30.f * S), FVector2D(W - 30.f * S, 150.f * S));
	}
}

static FString RandPlate(FRandomStream& R)
{
	const TCHAR* L = TEXT("ABCDEFGHJKLMNPRSTUVYZ");
	return FString::Printf(TEXT("34 %c%c %d"), L[R.RandRange(0, 20)], L[R.RandRange(0, 20)], R.RandRange(100, 999));
}

void AAyazGameMode::BeginPlay()
{
	Super::BeginPlay();
	UWorld* W = GetWorld();
	City = W->SpawnActor<ACity>(FVector::ZeroVector, FRotator::ZeroRotator);
	City->BuildAll();

	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Player = W->SpawnActor<ACarBody>(FVector::ZeroVector, FRotator::ZeroRotator, SP);
	Player->Build(City, 0, FLinearColor(0.11f, 0.008f, 0.012f), TEXT("34 AY 1923"));

	FRandomStream R(1923);
	static const FLinearColor Paints[] = {
		{0.03f, 0.03f, 0.035f}, {0.35f, 0.35f, 0.37f}, {0.2f, 0.02f, 0.02f}, {0.03f, 0.06f, 0.14f}, {0.55f, 0.55f, 0.53f}, {0.06f, 0.1f, 0.06f}
	};
	for (int32 i = 0; i < 24; ++i)
	{
		ACarBody* C = W->SpawnActor<ACarBody>(FVector::ZeroVector, FRotator::ZeroRotator, SP);
		const bool bTaxi = R.FRand() < 0.3f;
		C->Build(City, bTaxi ? 3 : 1, bTaxi ? FLinearColor(0.85f, 0.6f, 0.03f) : Paints[R.RandRange(0, 5)], FString());
		C->Lat = (i % 4 == 0) ? -2.2f : (i % 4 == 1 ? -6.f : (i % 4 == 2 ? 2.2f : 6.f));
		Traffic.Add(C);
	}
	for (int32 i = 0; i < 3; ++i)
	{
		ACarBody* C = W->SpawnActor<ACarBody>(FVector::ZeroVector, FRotator::ZeroRotator, SP);
		C->Build(City, 2, FLinearColor::White, FString());
		C->SetActorHiddenInGame(true);
		Police.Add(C);
	}
	// snowed-in parked cars along the coast
	for (int32 i = 0; i < 14; ++i)
	{
		const float D = City->BridgeEndD + 60.f + i * 95.f + R.FRandRange(0.f, 30.f);
		if (D > City->Len - 40.f) break;
		ACarBody* C = W->SpawnActor<ACarBody>(FVector::ZeroVector, FRotator::ZeroRotator, SP);
		C->Build(City, 4, Paints[R.RandRange(0, 5)], FString());
		const FVector P = City->At(D) - City->Right(D) * (City->HalfWidthAt(D) + 2.4f) * 100.f + FVector(0, 0, 30.f);
		C->SetActorLocationAndRotation(P, FRotator(0, City->Fwd(D).Rotation().Yaw + R.FRandRange(-6.f, 6.f), 0));
	}

	if (APlayerController* PC = W->GetFirstPlayerController())
	{
		PC->Possess(Player);
		PC->bShowMouseCursor = true;
		FInputModeGameAndUI IM;
		IM.SetHideCursorDuringCapture(false);
		PC->SetInputMode(IM);
	}

	auto MakeSnd = [this](int32 M, USynthWave*& Wv, UAudioComponent*& A)
	{
		Wv = NewObject<USynthWave>(this);
		Wv->Setup(M);
		A = UGameplayStatics::CreateSound2D(this, Wv, 1.f, 1.f, 0.f, nullptr, false, false);
		if (A) A->Play();
	};
	MakeSnd(0, EngineW, EngineA);
	MakeSnd(1, SirenW, SirenA);
	MakeSnd(2, WindW, WindA);
	MakeSnd(3, GunW, GunA);
	MakeSnd(4, FxW, FxA);
	MakeSnd(5, MusicW, MusicA);
	if (FxW) FxW->Gain = 0.8f;
	if (GunW) GunW->Gain = 0.9f;

	bAuto = FParse::Value(FCommandLine::Get(), TEXT("autoshot="), ShotDir);
	int32 AutoMode = 1;
	FParse::Value(FCommandLine::Get(), TEXT("automode="), AutoMode);
	if (bAuto) Mode = AutoMode;
	bAyArayuz = bAuto && FParse::Param(FCommandLine::Get(), TEXT("AyazArayuz"));
	if (bAuto && FParse::Param(FCommandLine::Get(), TEXT("KvDokun"))) bTouchUI = true;   // deneme: telefon düzeni
	if (bAuto && (ShotDir == TEXT("saved") || ShotDir.IsEmpty())) ShotDir = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("AutoShots")));
	if (bAuto) UE_LOG(LogTemp, Log, TEXT("AYAZ autoshot dir %s"), *ShotDir);
	PlaceAtStart();
	Phase = EAyazPhase::Lang;
	DirTip = FDireksiyon::AyarTip();

	if (YaziTaraVar())   // yazı kontrastı taraması (Issue #16): bölüm hep gece, tek ışık; antrepo da kurulur
	{
		City->BuildArena();
		YaziTaraBaslat(W, TEXT("ayaz"), 1, nullptr, [this](const UTextRenderComponent* C) { return !Cast<ACarBody>(C->GetOwner()) || C->GetOwner() == Player; });
	}
}

void AAyazGameMode::PlaceAtStart()
{
	PD = 12.f; PLat = 3.f;
	Pos = City->At(PD) + City->Right(PD) * PLat * 100.f;
	Yaw = City->Fwd(PD).Rotation().Yaw;
	Vel = FVector2D::ZeroVector;
	Fs = 0.f;
	Player->SetActorLocationAndRotation(Pos, FRotator(0, Yaw, 0));
	FRandomStream R(FPlatformTime::Cycles());
	for (int32 i = 0; i < Traffic.Num(); ++i)
	{
		ACarBody* C = Traffic[i];
		C->D = 40.f + i * (City->Len / Traffic.Num()) + R.FRandRange(-15.f, 15.f);
		C->Speed = (C->Lat > 0 ? 1.f : -1.f) * R.FRandRange(9.f, 15.f);
	}
	for (int32 i = 0; i < Police.Num(); ++i)
	{
		Police[i]->D = PD - 40.f - i * 13.f;
		Police[i]->Lat = (i - 1) * 3.f + 2.f;
		Police[i]->Speed = 0.f;
		Police[i]->SetActorHiddenInGame(true);
	}
	UpdateTraffic(0.f);
}

void AAyazGameMode::StartRun()
{
	if (Mode == 2) { StartShooter(); return; }
	if (Hero) EndShooter();
	PlaceAtStart();
	Heat = 0.f; RunTime = 0.f; Result = 0; Countdown = 3.f; ContactCd = 0.f;
	for (ACarBody* P : Police) P->SetActorHiddenInGame(Mode != 1);
	Phase = EAyazPhase::Play;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->bShowMouseCursor = false;
}

void AAyazGameMode::ToMenu()
{
	if (Hero) EndShooter();
	Phase = EAyazPhase::Menu;
	PlaceAtStart();
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->bShowMouseCursor = true;
}

void AAyazGameMode::Press(int32 Id)
{
	switch (Id)
	{
	case 1: bTr = true; Phase = EAyazPhase::Menu; break;
	case 2: bTr = false; Phase = EAyazPhase::Menu; break;
	case 10: Mode = 0; break;
	case 11: Mode = 1; break;
	case 12: Mode = 2; break;
	case 20:
		if (Mode == 2) { ComicSet = 0; ComicIdx = 0; ComicT = 0.f; Phase = EAyazPhase::Comic; City->BuildArena(); }
		else StartRun();
		break;
	case 30: StartRun(); break;
	case 31: ToMenu(); break;
	default: break;
	}
}

void AAyazGameMode::NextComic()
{
	++ComicIdx;
	ComicT = 0.f;
	const int32 N = ComicSet == 0 ? 3 : 2;
	if (ComicIdx < N) return;
	if (ComicSet == 0) StartShooter();
	else
	{
		Phase = EAyazPhase::End;
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->bShowMouseCursor = true;
	}
}

void AAyazGameMode::Crash(float Strength)
{
	Shake = FMath::Max(Shake, Strength);
	if (EngineW) EngineW->Hit = FMath::Max(EngineW->Hit, FMath::Clamp(Strength, 0.2f, 1.f));
}

void AAyazGameMode::UpdatePlayer(float Dt, float Thr, float Steer, bool bHand)
{
	const float MaxS = 58.f;
	const float YawR = FMath::DegreesToRadians(Yaw);
	const FVector2D F(FMath::Cos(YawR), FMath::Sin(YawR));
	float FS = FVector2D::DotProduct(Vel, F);
	FVector2D LatV = Vel - F * FS;

	if (Thr > 0.f) FS += Thr * 12.f * FMath::Max(0.1f, 1.f - FS / MaxS) * Dt;
	else if (Thr < 0.f)
	{
		if (FS > 0.5f) FS -= 24.f * -Thr * Dt;
		else FS = FMath::Max(FS - 7.f * -Thr * Dt, -11.f);
	}
	FS -= FS * 0.06f * Dt;
	if (FMath::IsNearlyZero(Thr)) FS -= FMath::Sign(FS) * FMath::Min(FMath::Abs(FS), 1.8f * Dt);
	if (bHand) FS -= FMath::Sign(FS) * FMath::Min(FMath::Abs(FS), 7.f * Dt);

	const float Grip = bHand ? 0.9f : 4.2f;   // karlı yol: tutunma düşük
	LatV *= FMath::Exp(-Grip * Dt);

	const float A = FMath::Clamp(FMath::Abs(FS) / 7.f, 0.f, 1.f);
	float Rate = Steer * 92.f * A * (1.f - 0.5f * FMath::Clamp(FMath::Abs(FS) / MaxS, 0.f, 1.f)) * (FS >= 0 ? 1.f : -1.f);
	if (bHand) Rate *= 1.45f;
	Yaw += Rate * Dt;
	SteerVis = FMath::FInterpTo(SteerVis, Rate * FS, Dt, 6.f);

	Vel = F * FS + LatV;
	Pos += FVector(Vel.X, Vel.Y, 0.f) * Dt * 100.f;

	// keep on the road
	FVector Center;
	City->Project(Pos, PD, PLat, Center);
	const float HW = City->HalfWidthAt(PD) - 1.0f;
	const FVector Rt = City->Right(PD);
	const FVector2D R2(Rt.X, Rt.Y);
	if (FMath::Abs(PLat) > HW)
	{
		const float S = FMath::Sign(PLat);
		Pos -= Rt * (PLat - S * HW) * 100.f;
		PLat = S * HW;
		const float VR = FVector2D::DotProduct(Vel, R2) * S;
		if (VR > 0.f)
		{
			Vel -= R2 * S * VR * 1.35f;
			Vel *= 0.985f;
			if (VR > 3.f) Crash(FMath::Clamp(VR / 15.f, 0.15f, 0.8f));
		}
	}
	if (PD < 2.f && FVector2D::DotProduct(Vel, FVector2D(City->Fwd(PD).X, City->Fwd(PD).Y)) < 0.f) Vel = FVector2D::ZeroVector;
	if (PD > City->Len - 3.f) Vel *= 0.9f;
	Pos.Z = Center.Z;
	Fs = FVector2D::DotProduct(Vel, F);
	Player->SetActorLocationAndRotation(Pos, FRotator(0, Yaw, 0));
	const float LatAcc = FMath::Clamp(SteerVis * 0.012f, -4.f, 4.f);
	Player->Body->SetRelativeRotation(FRotator(FMath::Clamp((LastThr - Thr) * 1.2f, -1.5f, 1.5f), 0, -LatAcc));
	LastThr = FMath::FInterpTo(LastThr, Thr, Dt, 3.f);
}

void AAyazGameMode::UpdateTraffic(float Dt)
{
	const float Len = City->Len;
	FRandomStream& R = City->Rng;
	const FVector Rt = City->Right(PD);
	const FVector Fw = City->Fwd(PD);
	const FVector2D R2(Rt.X, Rt.Y), F2(Fw.X, Fw.Y);
	for (ACarBody* C : Traffic)
	{
		C->D += C->Speed * Dt;
		const float Rel = C->D - PD;
		if (Rel < -140.f || Rel > 900.f || C->D < 5.f || C->D > Len - 5.f)
		{
			float ND = PD + R.FRandRange(250.f, 650.f);
			if (ND > Len - 10.f) ND = R.FRandRange(FMath::Min(PD + 120.f, Len - 20.f), Len - 10.f);
			if (Rel > 900.f) ND = PD - R.FRandRange(60.f, 130.f);
			C->D = FMath::Clamp(ND, 6.f, Len - 6.f);
		}
		const float HW = City->HalfWidthAt(C->D);
		const float L = FMath::Clamp(C->Lat, -HW + 1.2f, HW - 1.2f);
		const FVector P = City->At(C->D) + City->Right(C->D) * L * 100.f;
		const float Y = City->Fwd(C->D).Rotation().Yaw + (C->Speed < 0 ? 180.f : 0.f);
		C->SetActorLocationAndRotation(P, FRotator(0, Y, 0));

		if (Phase != EAyazPhase::Play || Countdown > 0.f) continue;
		const float Dd = C->D - PD, Dl = L - PLat;
		if (FMath::Abs(Dd) < 4.5f && FMath::Abs(Dl) < 1.85f)
		{
			float PV = FVector2D::DotProduct(Vel, F2);
			const float Imp = FMath::Abs(PV - C->Speed);
			if (Dd > 0.f && PV > C->Speed) PV = C->Speed - 1.f;
			else if (Dd < 0.f && PV < C->Speed) PV = C->Speed + 1.f;
			Vel = Vel - F2 * FVector2D::DotProduct(Vel, F2) + F2 * PV;
			const float Push = (1.85f - FMath::Abs(Dl)) * (Dl > 0 ? -1.f : 1.f);
			Pos += Rt * Push * 60.f;
			Vel += R2 * Push * 2.5f;
			if (Imp > 2.f) Crash(FMath::Clamp(Imp / 25.f, 0.25f, 1.f));
		}
	}
}

void AAyazGameMode::UpdatePolice(float Dt)
{
	NearPolice = 999.f;
	if (Mode != 1) return;
	const FVector Fw = City->Fwd(PD);
	const float PV = FVector2D::DotProduct(Vel, FVector2D(Fw.X, Fw.Y));
	bool bNear = false;
	for (int32 i = 0; i < Police.Num(); ++i)
	{
		ACarBody* C = Police[i];
		if (Countdown <= 0.f)
		{
			const float Gap = PD - C->D;
			float Desired = PV + FMath::Clamp((Gap - 5.f - i * 4.f) * 0.8f, -14.f, 28.f);
			Desired = FMath::Min(Desired, 55.f);
			float TargetLat = PLat + (i - 1) * 1.3f;
			for (ACarBody* T : Traffic)
			{
				const float Ahead = T->D - C->D;
				if (Ahead > 0.f && Ahead < 16.f && FMath::Abs(T->Lat - C->Lat) < 2.3f)
				{
					TargetLat = T->Lat + (T->Lat > 0 ? -4.f : 4.f);
					if (Ahead < 7.f) Desired = FMath::Min(Desired, T->Speed);
				}
			}
			C->Speed = FMath::FInterpTo(C->Speed, Desired, Dt, 1.6f);
			C->D += C->Speed * Dt;
			const float HW = City->HalfWidthAt(C->D) - 1.2f;
			C->Lat = FMath::Clamp(FMath::FInterpConstantTo(C->Lat, TargetLat, Dt, 5.5f), -HW, HW);
			for (int32 j = 0; j < Police.Num(); ++j)
			{
				if (j == i) continue;
				if (FMath::Abs(Police[j]->D - C->D) < 5.f && FMath::Abs(Police[j]->Lat - C->Lat) < 2.f)
					C->Lat += (C->Lat >= Police[j]->Lat ? 1.f : -1.f) * Dt * 3.f;
			}
		}
		const float Dd = C->D - PD, Dl = C->Lat - PLat;
		if (FMath::Abs(Dd) < 4.6f && FMath::Abs(Dl) < 1.9f && Countdown <= 0.f)
		{
			if (ContactCd <= 0.f)
			{
				Heat += 0.07f;
				Crash(0.5f);
				ContactCd = 0.6f;
			}
			C->Speed *= 0.97f;
			const FVector Rt = City->Right(PD);
			const float Push = (1.9f - FMath::Abs(Dl)) * (Dl > 0 ? -1.f : 1.f);
			Pos += Rt * Push * 45.f;
			Vel += FVector2D(Rt.X, Rt.Y) * Push * 2.f;
		}
		const float Dist = FMath::Sqrt(Dd * Dd + Dl * Dl);
		NearPolice = FMath::Min(NearPolice, Dist);
		if (Dist < 11.f) bNear = true;
		const FVector P = City->At(C->D) + City->Right(C->D) * C->Lat * 100.f;
		C->SetActorLocationAndRotation(P, FRotator(0, City->Fwd(C->D).Rotation().Yaw, 0));
		C->Flash(RunTime + i * 0.37f);
	}
	if (Countdown <= 0.f)
	{
		if (bNear) Heat += Dt * (0.12f + 0.45f * (1.f - FMath::Clamp(PV / 32.f, 0.f, 1.f)));
		else Heat -= Dt * 0.07f;
		Heat = FMath::Clamp(Heat, 0.f, 1.f);
	}
}

void AAyazGameMode::AutoPilot(float& Thr, float& Steer)
{
	float LaneT = 2.2f;
	for (const ACarBody* C : Traffic)
	{
		const float Ahead = C->D - PD;
		if (Ahead > 0.f && Ahead < 40.f && FMath::Abs(C->Lat - 2.2f) < 1.5f) LaneT = 6.f;
	}
	const float RouteYaw = City->Fwd(PD + 8.f).Rotation().Yaw;
	const float YawErr = FMath::FindDeltaAngleDegrees(Yaw, RouteYaw);
	Steer = FMath::Clamp(YawErr * 0.06f + (LaneT - PLat) * 0.05f, -1.f, 1.f);
	Thr = 0.9f;
}

void AAyazGameMode::Shot(const TCHAR* Name)
{
	FScreenshotRequest::RequestScreenshot(FPaths::Combine(ShotDir, FString(Name) + TEXT(".png")), true, false);
	UE_LOG(LogTemp, Log, TEXT("AYAZ shot %s"), Name);
	ShotAd = Name;
}

// -KvDirDene (autoshot ile): iki arabalı bölümde gerçek dokunuş olayları; ardından yaya bölümünün çubuğu. -KvOklar: Ayarlar'da Oklar seçiliyken. Hepsi 1 olmalı.
void AAyazGameMode::DirDene(float Dt)
{
	static int32 Ad = 0; static float T = 0.f, Y0 = 0.f, H0 = 0.f; static FString Sn;
	static const bool bOk = FParse::Param(FCommandLine::Get(), TEXT("KvOklar"));
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); FVector2D Vp(1280, 720); if (GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Vp);
	auto Dk = [PC](int32 Pr, ETouchType::Type Tp, const FVector2D& P) { PC->InputTouch(FTouchId(FInputDeviceId::CreateFromInternalId(0), (ETouchIndex::Type)Pr), Tp, P, 1.f, FPlatformTime::Cycles64()); };
	auto Yaz = [](const TCHAR* A, bool b) { Sn += FString::Printf(TEXT(" %s %d"), A, b ? 1 : 0); };
	auto Dgm = [this](int32 Id) { for (int32 i = 0; i < BtnIds.Num(); ++i) if (BtnIds[i] == Id) return BtnRects[i].GetCenter(); return FVector2D::ZeroVector; };
	const FBox2D R = FDireksiyon::R(Vp.Y); const FVector2D O = R.GetCenter();
	auto Nk = [&](float A, float K) { return O + FVector2D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A))) * R.GetSize().X * 0.45f * K; };
	const FVector2D Gz = TouchRect(3, Vp.X, Vp.Y).GetCenter(), Fr = TouchRect(2, Vp.X, Vp.Y).GetCenter(), Cb = TouchRect2(0, Vp.X, Vp.Y).GetCenter();
	auto Donus = [this]() { return FMath::FindDeltaAngleDegrees(Y0, Yaw); };
	T += Dt; Heat = 0.f;   // kovalamacada deneme yarıda kesilmesin
	auto Gec = [&](float S) { if (T < S) return false; T = 0.f; ++Ad; return true; };
	switch (Ad)
	{
	case 0: if (Gec(1.f)) { Press(1); Mode = 0; } break;
	case 1: if (Gec(0.3f)) Dk(0, ETouchType::Began, Dgm(20)); break;   // BAŞLA'ya parmakla
	case 2: if (Gec(0.3f)) { Yaz(TEXT("basla"), Phase == EAyazPhase::Play); Yaz(TEXT("basla_parmagi_tutmaz"), Teker.Par < 0); Yaz(TEXT("tur"), TekerVar() != bOk); Dk(0, ETouchType::Ended, Dgm(20)); Countdown = 0.f; } break;
	case 3: if (Gec(0.2f)) Dk(1, ETouchType::Began, Gz); break;
	case 4: if (Gec(1.5f)) { Yaz(TEXT("gaz"), Fs > 3.f); Dk(0, ETouchType::Began, bOk ? TouchRect(1, Vp.X, Vp.Y).GetCenter() : Nk(-90.f, 1.f)); Y0 = Yaw; H0 = Fs; } break;
	case 5:
		if (bOk) { if (Gec(0.5f)) { Yaz(TEXT("sag_ok"), Donus() > 2.f); Shot(TEXT("y1_oklar")); Dk(0, ETouchType::Ended, O); Dk(1, ETouchType::Ended, Gz); Ad = 11; } break; }
		Dk(0, ETouchType::Moved, Nk(-90.f + FMath::Min(1.f, T / 0.3f) * 67.5f, 1.f + FMath::Min(1.f, T / 0.3f) * 1.6f));   // simidin dışına kayarak
		if (T >= 0.4f && T - Dt < 0.4f) Shot(Mode ? TEXT("y2_kovala") : TEXT("y1_serbest"));
		if (Gec(0.5f)) { Yaz(TEXT("disarida_tutar"), FMath::IsNearlyEqual(Teker.Aci, 67.5f, 1.f)); Yaz(TEXT("saga"), Donus() > 2.f); Yaz(TEXT("gaz_surer"), bTestGaz); } break;
	case 6: Dk(0, ETouchType::Moved, Fr); if (Gec(0.3f)) { Yaz(TEXT("tutan_parmak_frene_basmaz"), !bTestFren && bTestGaz); Yaz(TEXT("en_cok_135"), FMath::Abs(Teker.Aci) <= 135.f); Dk(0, ETouchType::Ended, Fr); } break;
	case 7: if (Gec(0.45f)) { Yaz(TEXT("ortalanir"), Teker.Aci == 0.f && Teker.Par < 0); Dk(1, ETouchType::Ended, Gz); Dk(2, ETouchType::Began, Fr); } break;
	case 8: if (Gec(0.3f)) { Yaz(TEXT("fren"), bTestFren); Dk(2, ETouchType::Ended, Fr); Dk(0, ETouchType::Began, Nk(-90.f, 1.f)); } break;
	case 9: Dk(0, ETouchType::Moved, Nk(-90.f - FMath::Min(1.f, T / 0.2f) * 60.f, 1.f)); if (Gec(0.4f)) { Yaz(TEXT("sola"), FMath::IsNearlyEqual(Teker.Aci, -60.f, 1.f)); Dk(1, ETouchType::Began, TouchRect(5, Vp.X, Vp.Y).GetCenter()); } break;
	case 10: if (Gec(0.2f)) { Yaz(TEXT("menude_birakir"), Phase == EAyazPhase::Menu && Teker.Par < 0 && Teker.Aci == 0.f); Dk(0, ETouchType::Ended, O); Dk(1, ETouchType::Ended, O); if (Mode == 0) { Sn += TEXT(" | kovalamaca:"); Mode = 1; Ad = 1; } } break;
	case 11: if (Gec(0.3f)) { Sn += TEXT(" | yaya:"); Mode = 2; City->BuildArena(); StartRun(); } break;
	case 12: if (Gec(1.f)) { Yaz(TEXT("direksiyon_yok"), !TekerVar()); Dk(0, ETouchType::Began, Cb); } break;
	case 13: Dk(0, ETouchType::Moved, Cb + FVector2D(0.f, -100.f * Vp.Y / 1080.f)); if (T >= 0.3f && T - Dt < 0.3f) Shot(TEXT("y3_yaya")); if (Gec(0.5f)) { Yaz(TEXT("sol_cubuk"), StickV.Y < -0.5f && Teker.Par < 0); Dk(0, ETouchType::Ended, Cb); } break;
	case 14: if (Gec(0.3f)) { UE_LOG(LogTemp, Warning, TEXT("DIRDENE ayaz%s, kayitli ayar %d:%s"), bOk ? TEXT(" oklar") : TEXT(""), DirTip, *Sn); FPlatformMisc::RequestExit(false); } break;
	}
}

// -AyazArayuz (autoshot ile): bütün ekranları yarım saniyede bir gezer; durumlar elle kurulur
void AAyazGameMode::ArayuzGez(float Dt)
{
	static const TCHAR* Ad[] = { TEXT("z00_dil"), TEXT("z01_serbest"), TEXT("z02_kovala"), TEXT("z03_antrepo"), TEXT("z04_cizgi"), TEXT("z05_sahil"), TEXT("z06_gerisayim"), TEXT("z07_kovalamaca"),
		TEXT("z08_son_kurtuldun"), TEXT("z09_son_yakalandin"), TEXT("z10_son_kabatas"), TEXT("z11_antrepo_1"), TEXT("z12_antrepo_pompali"), TEXT("z13_antrepo_sarjor"), TEXT("z14_son_temiz"), TEXT("z15_son_vuruldun") };
	auto Kur = [this](int32 K)
	{
		switch (K)
		{
		case 1: Press(FParse::Param(FCommandLine::Get(), TEXT("KvEn")) ? 2 : 1); Press(10); break;
		case 2: Press(11); BestTime = 83.4f; break;
		case 3: Press(12); break;
		case 4: Press(20); ComicIdx = 1; ComicT = 3.f; break;
		case 5: Mode = 0; StartRun(); Countdown = 0.f; break;
		case 6: Mode = 1; StartRun(); break;
		case 7: Countdown = 0.f; Heat = 0.5f; break;
		case 8: Result = 1; Phase = EAyazPhase::End; break;
		case 9: Result = 2; break;
		case 10: Result = 3; Mode = 0; break;
		case 11: Mode = 2; City->BuildArena(); StartRun(); StageMsgT = 3.f; break;
		case 12: Shells = 5; StageMsgT = 3.f; TeaMsgT = 3.f; if (ShotgunPickup) ShotgunPickup->SetVisibility(true); break;
		case 13: Shells = 0; ReloadT = 2.f; TeaMsgT = 0.f; break;
		case 14: Result = 4; Phase = EAyazPhase::End; break;
		case 15: Result = 5; break;
		}
	};
	const float Bir = 1.2f; const int32 K0 = FMath::FloorToInt(AutoT / Bir); const float F0 = FMath::Fmod(AutoT, Bir);
	AutoT += Dt;
	const int32 K1 = FMath::FloorToInt(AutoT / Bir); const float F1 = FMath::Fmod(AutoT, Bir);
	if (K1 != K0) { if (K1 >= UE_ARRAY_COUNT(Ad)) { FPlatformMisc::RequestExit(false, TEXT("autoshot")); return; } Kur(K1); }
	else if (F0 < 0.9f && F1 >= 0.9f && K1 < UE_ARRAY_COUNT(Ad)) Shot(Ad[K1]);
}

void AAyazGameMode::Tick(float Dt)
{
	Super::Tick(Dt);
	Dt = FMath::Min(Dt, 0.05f);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !City || !Player) return;

	auto Down = [PC](const FKey& K) { return PC->IsInputKeyDown(K); };
	auto Hit = [PC](const FKey& K) { return PC->WasInputKeyJustPressed(K); };

	// mouse buttons from the HUD
	float Mx = 0, My = 0;
	Hover = -1;
	if (PC->GetMousePosition(Mx, My))
		for (int32 i = 0; i < BtnRects.Num(); ++i)
			if (BtnRects[i].IsInside(FVector2D(Mx, My))) Hover = BtnIds[i];
	if (Hit(EKeys::LeftMouseButton) && Hover >= 0) Press(Hover);

	// touch: taps on HUD buttons + held driving zones
	FVector2D VP(1920, 1080);
	if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(VP);
	bool TL = false, TR = false, TB = false, TG = false, TH = false;
	FVector2D TPos[5]; bool TDown[5] = { false, false, false, false, false }; bool TBegan[5] = { false, false, false, false, false };
	for (int32 t = 0; t < 5; ++t)
	{
		float Tx = 0, Ty = 0; bool bP = false;
		PC->GetInputTouchState((ETouchIndex::Type)t, Tx, Ty, bP);
		TPos[t] = FVector2D(Tx, Ty); TDown[t] = bP; TBegan[t] = bP && !PrevTouch[t];
		if (bP)
		{
			bTouchUI = true;
			const FVector2D P(Tx, Ty);
			if (!PrevTouch[t])
			{
				bool bDg = false;
				for (int32 i = 0; i < BtnRects.Num(); ++i) if (BtnRects[i].IsInside(P)) { Press(BtnIds[i]); bDg = true; break; }
				if (!bDg && TekerVar()) Teker.Dokun(t, P, true, VP.Y);   // BAŞLA direksiyonun üstüne düşer: o dokunuş direksiyonu tutmaz
				if (Phase == EAyazPhase::Play && TouchRect(5, VP.X, VP.Y).IsInside(P)) ToMenu();
			}
			if (Phase == EAyazPhase::Play && Mode != 2)
			{
				if (TekerVar()) Teker.Dokun(t, P, false, VP.Y);
				else { TL |= TouchRect(0, VP.X, VP.Y).IsInside(P); TR |= TouchRect(1, VP.X, VP.Y).IsInside(P); }
				if (t != Teker.Par)   // direksiyonu tutan parmak pedala kaysa da basmaz
				{
					TB |= TouchRect(2, VP.X, VP.Y).IsInside(P);
					TG |= TouchRect(3, VP.X, VP.Y).IsInside(P);
					TH |= TouchRect(4, VP.X, VP.Y).IsInside(P);
				}
			}
		}
		PrevTouch[t] = bP;
	}

	float Thr = 0.f, Steer = Teker.Tick(Dt, PrevTouch, TekerVar());
	bTestGaz = TG; bTestFren = TB;
	bool bHand = false;
	switch (Phase)
	{
	case EAyazPhase::Lang:
		if (Hit(EKeys::One) || Hit(EKeys::T)) Press(1);
		if (Hit(EKeys::Two) || Hit(EKeys::E)) Press(2);
		break;
	case EAyazPhase::Menu:
		if (Hit(EKeys::One) || Hit(EKeys::Left)) Press(10);
		if (Hit(EKeys::Two) || Hit(EKeys::Right)) Press(11);
		if (Hit(EKeys::Enter) || Hit(EKeys::SpaceBar) || Hit(EKeys::Gamepad_FaceButton_Bottom)) Press(20);
		break;
	case EAyazPhase::Comic:
	{
		ComicT += Dt;
		bool bTap = Hit(EKeys::Enter) || Hit(EKeys::SpaceBar) || Hit(EKeys::LeftMouseButton) || Hit(EKeys::Gamepad_FaceButton_Bottom);
		for (int32 t = 0; t < 5; ++t) bTap |= TBegan[t];
		if (bTap && ComicT > 0.35f) NextComic();
		break;
	}
	case EAyazPhase::End:
		if (Hit(EKeys::Enter) || Hit(EKeys::R) || Hit(EKeys::Gamepad_FaceButton_Bottom)) Press(30);
		if (Hit(EKeys::Escape) || Hit(EKeys::Gamepad_Special_Right)) Press(31);
		break;
	case EAyazPhase::Play:
		if (Hit(EKeys::Escape) || Hit(EKeys::Gamepad_Special_Right)) { ToMenu(); break; }
		if (Mode == 2)
		{
			FVector2D Mv(0, 0);
			if (Down(EKeys::W) || Down(EKeys::Up)) Mv.X += 1.f;
			if (Down(EKeys::S) || Down(EKeys::Down)) Mv.X -= 1.f;
			if (Down(EKeys::D) || Down(EKeys::Right)) Mv.Y += 1.f;
			if (Down(EKeys::A) || Down(EKeys::Left)) Mv.Y -= 1.f;
			Mv.X -= PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY) * -1.f;
			Mv.Y += PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
			bool bDv = Hit(EKeys::SpaceBar) || Hit(EKeys::Gamepad_FaceButton_Bottom);
			bool bSl = Hit(EKeys::LeftShift) || Hit(EKeys::F) || Hit(EKeys::Gamepad_RightShoulder);
			float Lk = 0.f;
			{
				float Dx = 0, Dy = 0;
				PC->GetInputMouseDelta(Dx, Dy);
				Lk += Dx * 0.35f;
				if (Down(EKeys::Q)) Lk -= 90.f * Dt;
				if (Down(EKeys::E)) Lk += 90.f * Dt;
				Lk += PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX) * 120.f * Dt;
			}
			const float Sc = VP.Y / 1080.f;
			for (int32 t = 0; t < 5; ++t)
			{
				const FVector2D P = TPos[t];
				if (TBegan[t])
				{
					if (TouchRect2(1, VP.X, VP.Y).IsInside(P)) bDv = true;
					else if (TouchRect2(2, VP.X, VP.Y).IsInside(P)) bSl = true;
					else if (TouchRect(5, VP.X, VP.Y).IsInside(P)) {}
					else if (StickTouch < 0 && P.X < VP.X * 0.45f && P.Y > VP.Y * 0.3f) { StickTouch = t; StickO = P; }
					else if (LookTouch < 0 && P.X >= VP.X * 0.45f) { LookTouch = t; LookPrev = P; }
				}
				if (StickTouch == t)
				{
					if (TDown[t]) { StickV = (P - StickO) / (150.f * Sc); if (StickV.Size() > 1.f) StickV.Normalize(); }
					else { StickTouch = -1; StickV = FVector2D::ZeroVector; }
				}
				if (LookTouch == t)
				{
					if (TDown[t]) { Lk += (P.X - LookPrev.X) * 0.22f / Sc; LookPrev = P; }
					else LookTouch = -1;
				}
			}
			Mv += FVector2D(-StickV.Y, StickV.X);
			if (bAuto) { Mv = FVector2D(0.55f, 0.25f * FMath::Sin(AutoT * 0.7f)); bDv = (AutoStep == 6 && AutoT > 15.f && AutoT < 15.05f); bSl = false; }
			UpdateShooter(Dt, Mv, bDv || bAutoDive, bSl, Lk); bAutoDive = false;
			break;
		}
		if (Down(EKeys::W) || Down(EKeys::Up)) Thr += 1.f;
		if (Down(EKeys::S) || Down(EKeys::Down)) Thr -= 1.f;
		if (Down(EKeys::D) || Down(EKeys::Right)) Steer += 1.f;
		if (Down(EKeys::A) || Down(EKeys::Left)) Steer -= 1.f;
		bHand = Down(EKeys::SpaceBar) || Down(EKeys::Gamepad_FaceButton_Right) || TH;
		if (TG) Thr += 1.f;
		if (TB) Thr -= 1.f;
		if (TR) Steer += 1.f;
		if (TL) Steer -= 1.f;
		Thr += PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis) - PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
		Steer += PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
		Thr = FMath::Clamp(Thr, -1.f, 1.f);
		Steer = FMath::Clamp(Steer, -1.f, 1.f);
		break;
	}

	// CI: scripted screenshot run
	static const bool bDirDn = FParse::Param(FCommandLine::Get(), TEXT("KvDirDene"));
	if (bAuto && bDirDn) DirDene(Dt);
	else if (bAyArayuz) ArayuzGez(Dt);
	else if (bAuto)
	{
		AutoT += Dt;
		const float Marks[] = { 1.5f, 2.0f, 3.5f, 4.0f, 10.f, 16.f, 22.f, 28.f, 28.35f, 28.9f, 29.6f, 30.6f, 36.f };
		if (AutoStep < 13 && AutoT >= Marks[AutoStep])
		{
			switch (AutoStep)
			{
			case 0: Shot(TEXT("01_dil")); break;
			case 1: Press(1); break;
			case 2: Shot(TEXT("02_menu")); break;
			case 3: StartRun(); break;
			case 4: Shot(TEXT("03_kopru")); break;
			case 5: Shot(TEXT("04_kopru_sonu")); if (Mode == 2) CamYaw = 30.f; break;
			case 6: Shot(TEXT("05_sahil")); if (Mode == 2) CamYaw = -30.f; break;
			case 7: Shot(TEXT("06_sahil2")); if (Mode == 2) bAutoDive = true; break;
			case 8: Shot(TEXT("07_son")); break;
			case 9: Shot(TEXT("08_atlayis_yer")); break;
			case 10: Shot(TEXT("09_kalkis")); break;
			case 11: Shot(TEXT("10_ayakta")); SilahTani(); break;
			case 12: FPlatformMisc::RequestExit(false, TEXT("autoshot")); break;
			}
			++AutoStep;
		}
		if (Phase == EAyazPhase::Play && Mode != 2) { AutoPilot(Thr, Steer); Heat = FMath::Min(Heat, 0.5f); }   // antrepoda (çatışma) otomatik sürüş yok: kahraman girişte durur, kamera salonu görür
	}

	if (Phase == EAyazPhase::Play && Mode == 2)
	{
		UpdateTraffic(Dt);
	}
	else if (Phase == EAyazPhase::Play)
	{
		if (Countdown > 0.f) { Countdown -= Dt; Thr = 0.f; }
		else RunTime += Dt;
		ContactCd -= Dt;
		UpdatePlayer(Dt, Thr, Steer, bHand);
		UpdateTraffic(Dt);
		UpdatePolice(Dt);
		if (PD >= City->Len - 35.f) { Result = Mode == 1 ? 1 : 3; Phase = EAyazPhase::End; if (Mode == 1 && (BestTime <= 0.f || RunTime < BestTime)) BestTime = RunTime; }
		else if (Mode == 1 && Heat >= 1.f) { Result = 2; Phase = EAyazPhase::End; }
		if (Phase == EAyazPhase::End) PC->bShowMouseCursor = true;
		Orbit = FMath::FInterpTo(Orbit, 0.f, Dt, 2.f);
	}
	else
	{
		UpdateTraffic(Dt);
		if (Mode == 1) for (int32 i = 0; i < Police.Num(); ++i) Police[i]->Flash(GetWorld()->GetTimeSeconds() + i * 0.37f);
		if (Phase != EAyazPhase::End) Orbit += Dt * 9.f;
	}

	// camera
	if (Player->Arm)
	{
		Shake = FMath::Max(0.f, Shake - Dt * 2.2f);
		const float Sp = FMath::Abs(Fs);
		const FVector Jit = FVector(0, FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f)) * Shake * 22.f;
		Player->Arm->SocketOffset = FVector(0, 0, 230.f) + Jit;
		Player->Arm->TargetArmLength = 820.f + Sp * 3.f;
		Player->Arm->SetRelativeRotation(FRotator(-9.f, Phase == EAyazPhase::Play ? 0.f : 150.f + Orbit, 0));
		Player->Cam->SetFieldOfView(74.f + 20.f * FMath::Clamp(Sp / 58.f, 0.f, 1.f));
	}
	if (PC->PlayerCameraManager) City->TickSnow(PC->PlayerCameraManager->GetCameraLocation(), Dt);

	// audio
	const float Sp = FMath::Abs(Fs);
	const int32 Gear = FMath::Min(4, FMath::FloorToInt(Sp / 14.f));
	const float InGear = FMath::Fmod(Sp, 14.f) / 14.f;
	if (EngineW)
	{
		EngineW->Freq = 34.f + Gear * 7.f + InGear * 62.f + FMath::Abs(Thr) * 6.f;
		EngineW->Gain = Mode == 2 ? 0.f : (Phase == EAyazPhase::Play ? 0.16f + 0.2f * FMath::Abs(Thr) : 0.09f);
	}
	if (SirenW) SirenW->Gain = (Mode == 1 && Phase != EAyazPhase::Lang) ? 0.32f * FMath::Clamp(1.f - (NearPolice - 8.f) / 90.f, 0.15f, 1.f) : 0.f;
	if (WindW) WindW->Gain = 0.18f + Sp * 0.004f;
	if (MusicW) MusicW->Gain = (Mode == 2 && (Phase == EAyazPhase::Play || Phase == EAyazPhase::Comic)) ? 0.16f : 0.05f;
}
