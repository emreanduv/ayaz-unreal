#include "AyazGame.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Modules/ModuleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/BoxComponent.h"

// ================================================================ arena: Karaköy antreposu
bool ACity::Gercek(const TCHAR* Ad, FVector TabanM, FVector BoyutM, float Yaw, bool bCarpisma)
{
	UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Gen/Doga/SM_%s.SM_%s"), Ad, Ad));
	if (!M) return false;
	const FBox B = M->GetBoundingBox();
	const FVector E = B.GetSize();
	if (E.X < 1.f || E.Y < 1.f || E.Z < 1.f) return false;
	// orantı korunur: kutuya sığan en büyük tek ölçek
	const float Sc = FMath::Min3(BoyutM.X * 100.f / E.X, BoyutM.Y * 100.f / E.Y, BoyutM.Z * 100.f / E.Z);
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(M);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetupAttachment(Root);
	C->RegisterComponent();
	const FRotator R(0, Yaw, 0);
	const FVector Mrk = B.GetCenter() * Sc;
	const FVector Taban = (TabanM + FVector(0, 0, ZOfs)) * 100.f;
	C->SetWorldScale3D(FVector(Sc));
	C->SetWorldLocationAndRotation(Taban - R.RotateVector(FVector(Mrk.X, Mrk.Y, B.Min.Z * Sc)), R);
	if (bCarpisma)
	{
		// mermi ve hareket için sade kutu (gerçek modelin çarpışma örgüsüne güvenilmez)
		UBoxComponent* K = NewObject<UBoxComponent>(this);
		K->SetupAttachment(Root);
		K->RegisterComponent();
		K->SetBoxExtent(BoyutM * 50.f);
		K->SetCollisionProfileName(TEXT("BlockAll"));
		K->SetWorldLocationAndRotation(Taban + FVector(0, 0, BoyutM.Z * 50.f), R);
	}
	return true;
}

void ACity::BuildArena()
{
	if (bArenaBuilt) return;
	bArenaBuilt = true;
	bCollide = true;
	const FVector O = ArenaO;
	auto P = [&O](float X, float Y, float Z) { return O + FVector(X, Y, Z); };
	const FLinearColor Concrete(0.07f, 0.07f, 0.075f), Brick(0.11f, 0.065f, 0.045f), Wood(0.2f, 0.12f, 0.06f);
	const FLinearColor Rust(0.24f, 0.06f, 0.035f), Navy(0.04f, 0.08f, 0.15f), Steel(0.06f, 0.065f, 0.07f);

	const FLinearColor TexCon(0.55f, 0.55f, 0.57f), TexBrick(0.75f, 0.62f, 0.55f), TexWood(0.95f, 0.8f, 0.65f);
	Box(P(30, 0, -0.5f), FVector(64, 48, 1), 0, TexCon, 4, 0.5f);
	Box(P(-0.3f, 0, 5), FVector(0.6f, 45, 10), 0, TexBrick, 3, 0.9f);
	Box(P(60.3f, 0, 5), FVector(0.6f, 45, 10), 0, TexBrick, 3, 0.9f);
	Box(P(30, 22.3f, 5), FVector(61, 0.6f, 10), 0, TexBrick, 3, 0.9f);
	Box(P(30, -22.3f, 5), FVector(61, 0.6f, 10), 0, TexBrick, 3, 0.9f);
	for (int32 i = 0; i < 3; ++i)
		for (int32 j = 0; j < 2; ++j)
			Box(P(15.f + i * 15.f, j ? 11.f : -11.f, 5), FVector(0.9f, 0.9f, 10), 0, TexCon, 4, 0.8f);

	struct FC { float X, Y, W, D, H; int32 K; };
	const FC Covers[] = {
		{8, -6, 1.2f, 2.6f, 1.3f, 0}, {8, 7, 1.2f, 2.6f, 1.3f, 0}, {16, 0.5f, 1.3f, 4.f, 1.3f, 0}, {12, -14, 1.3f, 3.f, 1.3f, 0}, {12, 14, 1.3f, 3.f, 1.3f, 0},
		{25, -15, 6.f, 2.6f, 2.6f, 1},
		{22, 12, 1.3f, 3.f, 1.3f, 0}, {30, -5, 1.3f, 3.f, 1.3f, 0}, {33, 15, 6.f, 2.6f, 2.6f, 2}, {38, 4, 1.3f, 3.f, 1.3f, 0},
		{44, -12, 1.3f, 3.f, 1.3f, 0}, {48, 9, 1.3f, 2.6f, 1.3f, 0}, {52, -2, 1.3f, 4.f, 1.3f, 0}
	};
	for (const FC& C : Covers)
	{
		const FLinearColor Col = C.K == 0 ? TexWood : (C.K == 1 ? FLinearColor(1.f, 0.35f, 0.25f) : FLinearColor(0.35f, 0.55f, 0.9f));
		bool bGercek = false;
		{
			// her siper gerçek sandıklardan örülür (Poly Haven, CC0): en x boy x kat ızgarası; konteyner siperleri de sandık yığını olur
			static const TCHAR* Sandik[] = { TEXT("wooden_crate_01"), TEXT("old_military_crate"), TEXT("wooden_crate_02") };
			const int32 NX = FMath::Max(1, FMath::RoundToInt(C.W / 1.3f)), NY = FMath::Max(1, FMath::RoundToInt(C.D / 1.3f)), NZ = FMath::Max(1, FMath::RoundToInt(C.H / 1.3f));
			const float PX = C.W / NX, PY = C.D / NY, PZ = C.H / NZ;
			bGercek = true;
			for (int32 z = 0; z < NZ && bGercek; ++z)
				for (int32 x = 0; x < NX && bGercek; ++x)
					for (int32 y = 0; y < NY && bGercek; ++y)
						bGercek = Gercek(Sandik[(x + y * 2 + z + (int32)C.X) % 3], P(C.X - C.W * 0.5f + PX * (x + 0.5f), C.Y - C.D * 0.5f + PY * (y + 0.5f), z * PZ),
							FVector(PX * 0.97f, PY * 0.97f, PZ), ((x + y + z) % 2) ? 90.f : 0.f, false);
			if (bGercek)
			{
				UBoxComponent* K = NewObject<UBoxComponent>(this);
				K->SetupAttachment(Root);
				K->RegisterComponent();
				K->SetBoxExtent(FVector(C.W, C.D, C.H) * 50.f);
				K->SetCollisionProfileName(TEXT("BlockAll"));
				K->SetWorldLocation((P(C.X, C.Y, C.H * 0.5f) + FVector(0, 0, ZOfs)) * 100.f);
			}
		}
		if (!bGercek)
		{
			Box(P(C.X, C.Y, C.H * 0.5f), FVector(C.W, C.D, C.H), 0, Col, C.K == 0 ? 5 : 6, 0.8f);
			if (C.K == 0) Box(P(C.X, C.Y, C.H + 0.02f), FVector(C.W + 0.04f, C.D + 0.04f, 0.04f), 0, Wood * 0.6f, 0, 0.9f);
		}
		CoverSpots.Add(FVector(C.X + C.W * 0.5f + 0.9f, C.Y, 0.f));
	}
	// inner brick wall between the loading bay and the main hall (door at y=0)
	Box(P(20.f, -12.f, 5), FVector(0.6f, 20.f, 10), 0, TexBrick, 3, 0.9f);
	Box(P(20.f, 12.f, 5), FVector(0.6f, 20.f, 10), 0, TexBrick, 3, 0.9f);
	Box(P(20.f, 0.f, 7.5f), FVector(0.6f, 4.f, 5.f), 0, TexBrick, 3, 0.9f);
	// office desks (cover for the guards)
	for (int32 s2 = -1; s2 <= 1; s2 += 2)
		if (!Gercek(TEXT("old_military_crate"), P(57.5f, s2 * 8.f, 0.f), FVector(1.3f, 2.4f, 1.1f), 0.f, true))
			Box(P(57.5f, s2 * 8.f, 0.55f), FVector(1.3f, 2.4f, 1.1f), 0, Wood * 0.5f, 0, 0.6f);
	// stacked crates along the walls
	for (int32 i = 0; i < 12; ++i)
	{
		const float X = 4.f + i * 4.6f;
		const float Y = (i % 2 == 0) ? -20.5f : 20.5f;
		const float H = 1.2f * (1 + Rng.RandRange(0, 2));
		const float Yw = Rng.FRandRange(-6.f, 6.f);
		const int32 Kat = FMath::RoundToInt(H / 1.2f);
		bool bOk = true;
		for (int32 k = 0; k < Kat && bOk; ++k)
			bOk = Gercek(k % 2 ? TEXT("wooden_crate_02") : TEXT("wooden_crate_01"), P(X, Y, k * 1.2f), FVector(2.2f, 2.2f, 1.2f), Yw + k * 7.f, false);
		if (bOk)
		{
			UBoxComponent* K = NewObject<UBoxComponent>(this);
			K->SetupAttachment(Root); K->RegisterComponent();
			K->SetBoxExtent(FVector(2.2f, 2.2f, H) * 50.f);
			K->SetCollisionProfileName(TEXT("BlockAll"));
			K->SetWorldLocationAndRotation((P(X, Y, H * 0.5f) + FVector(0, 0, ZOfs)) * 100.f, FRotator(0, Yw, 0));
		}
		else Box(P(X, Y, H * 0.5f), FVector(2.2f, 2.2f, H), Yw, TexWood * Rng.FRandRange(0.6f, 1.f), 5, 0.85f);
	}
	// antrepo eşyası (gerçek modeller): varil, karton koli, el arabası, çöp bidonu — duvar diplerinde, oyun alanını kapatmaz
	{
		const struct { const TCHAR* Ad; float X, Y, W, D, H, Yaw; } Esya[] = {
			{ TEXT("barrel_03"), 2.2f, -19.f, 0.7f, 0.7f, 1.0f, 0.f }, { TEXT("barrel_03"), 3.1f, -18.4f, 0.7f, 0.7f, 1.0f, 40.f },
			{ TEXT("barrel_03"), 2.4f, 18.6f, 0.7f, 0.7f, 1.0f, 15.f }, { TEXT("barrel_03"), 46.f, 20.6f, 0.7f, 0.7f, 1.0f, 70.f },
			{ TEXT("cardboard_box_01"), 9.5f, -21.f, 0.7f, 0.6f, 0.5f, 10.f }, { TEXT("cardboard_box_01"), 10.2f, -21.1f, 0.7f, 0.6f, 0.5f, -12.f },
			{ TEXT("cardboard_box_01"), 27.f, 21.f, 0.7f, 0.6f, 0.5f, 30.f }, { TEXT("cardboard_box_01"), 27.1f, 21.f, 0.6f, 0.5f, 0.45f, 0.f },
			{ TEXT("industrial_storage_cart"), 40.f, -20.2f, 1.6f, 0.8f, 1.0f, 0.f }, { TEXT("metal_trash_can"), 53.f, -20.6f, 0.6f, 0.6f, 0.9f, 0.f },
			{ TEXT("metal_trash_can"), 1.4f, 0.f + 6.f, 0.6f, 0.6f, 0.9f, 0.f },
		};
		for (const auto& E : Esya)
			Gercek(E.Ad, P(E.X, E.Y, E.Ad == FString(TEXT("cardboard_box_01")) && E.H < 0.48f ? 0.5f : 0.f), FVector(E.W, E.D, E.H), E.Yaw, false);
		// tavandan sarkan sanayi lambaları (ışıkların üstünde)
		for (int32 i = 0; i < 4; ++i)
			for (int32 j = -1; j <= 1; j += 2)
				Gercek(TEXT("hanging_industrial_lamp"), P(8.f + i * 14.f, j * 9.f, 8.2f), FVector(0.9f, 0.9f, 1.8f), 0.f, false);
	}
	// eski kutu forklift ve paletler kaldırıldı (Emre, 11 Ara: "gene kutu kutu"); yerine gerçek el arabası
	Gercek(TEXT("industrial_storage_cart"), P(35.f, -19.6f, 0.f), FVector(2.0f, 1.0f, 1.2f), 0.f, true);
	for (int32 i = 0; i < 10; ++i)
		Box(P(Rng.FRandRange(3.f, 53.f), Rng.FRandRange(-19.f, 19.f), 0.005f), FVector(Rng.FRandRange(0.8f, 2.4f), Rng.FRandRange(0.6f, 1.8f), 0.01f), Rng.FRandRange(0.f, 180.f), FLinearColor(0.01f, 0.01f, 0.012f), 0, 0.05f, 0.f);
	// sign on the north wall: ANTREPO 1923
	{
		Box(P(59.87f, 0.f, 6.2f), FVector(0.06f, 10.8f, 1.9f), 0, FLinearColor(0.012f, 0.01f, 0.01f), 0, 0.9f);   // koyu levha: lamba tuğlayı parlatınca yazı kayboluyordu
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(this); LevhaYazisi(T);
		T->SetupAttachment(Root);
		T->RegisterComponent();
		T->SetWorldLocation(P(59.8f, 0.f, 6.2f) * 100.f);
		T->SetWorldRotation(FRotator(0, 180.f, 0));
		T->SetText(FText::FromString(TEXT("ANTREPO 1923")));
		T->SetHorizontalAlignment(EHTA_Center);
		T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetWorldSize(130.f);
		T->SetTextRenderColor(FColor(120, 111, 95));
	}
	// office partition with lit windows
	Box(P(55, -12.5f, 1.6f), FVector(0.3f, 19, 3.2f), 0, Steel, 0, 0.6f);
	Box(P(55, 12.5f, 1.6f), FVector(0.3f, 19, 3.2f), 0, Steel, 0, 0.6f);
	bCollide = false;
	for (int32 s = -1; s <= 1; s += 2)
		Box(P(54.82f, s * 12.5f, 2.2f), FVector(0.05f, 17, 0.9f), 0, FLinearColor(1.f, 0.7f, 0.38f), 1, 0.5f, 5.f);
	Box(P(57.5f, 0, 0.45f), FVector(1.6f, 3.2f, 0.9f), 0, Wood * 0.5f, 0, 0.6f);   // desk
	Light(P(57.5f, 0, 3.f), FLinearColor(1.f, 0.7f, 0.4f), 1600.f, 12.f);

	// roof strips with skylights, moonlit high windows
	for (int32 i = 0; i < 6; ++i)
		Box(P(5.f + i * 10.f, 0, 10.2f), FVector(i % 2 ? 4.f : 10.f, 45, 0.4f), 0, Steel, 0, 0.7f, 0.5f);
	for (int32 i = 0; i < 5; ++i)
		for (int32 s = -1; s <= 1; s += 2)
			Box(P(8.f + i * 11.f, s * 21.95f, 7.5f), FVector(5.f, 0.05f, 1.6f), 0, FLinearColor(0.45f, 0.55f, 0.85f), 1, 0.5f, 2.5f);
	for (int32 i = 0; i < 6; ++i)
		Box(P(6.f + i * 9.f, (i % 2 ? 6.f : -6.f), 7.2f), FVector(0.05f, 0.05f, 5.6f), 0, Steel, 0, 0.4f, 0.9f);
	// hanging lamps
	const FVector2D Lamps[] = { {10, 0}, {25, -8}, {25, 8}, {40, 0}, {50, -10}, {47, 12} };
	for (int32 i = 0; i < 6; ++i)
	{
		const FVector L = P(Lamps[i].X, Lamps[i].Y, 0);
		Box(L + FVector(0, 0, 8.6f), FVector(0.03f, 0.03f, 3.2f), 0, Steel, 0, 0.5f);
		Shape(Cone, L + FVector(0, 0, 6.9f), FVector(1.1f, 1.1f, 0.5f), FRotator::ZeroRotator, Steel, 0, 0.4f, 0.6f);
		Box(L + FVector(0, 0, 6.6f), FVector(0.35f, 0.35f, 0.12f), 0, FLinearColor(1.f, 0.68f, 0.35f), 1, 0.5f, 30.f);
		UPointLightComponent* PL = NewObject<UPointLightComponent>(this);
		PL->SetMobility(EComponentMobility::Movable);
		PL->SetupAttachment(Root);
		PL->RegisterComponent();
		PL->SetWorldLocation((L + FVector(0, 0, 6.3f)) * 100.f);
		PL->SetIntensityUnits(ELightUnits::Candelas);
		PL->SetIntensity(2200.f);
		PL->SetAttenuationRadius(2000.f);
		PL->SetLightColor(FLinearColor(1.f, 0.66f, 0.36f));
		PL->SetCastShadows(i < 3 && !(PLATFORM_IOS || PLATFORM_ANDROID));
		PL->SetVolumetricScatteringIntensity(0.6f);
		if (i == 3 || i == 5) Flicker.Add(PL);
	}
	// office spots: guards behind desks, boss behind the big desk
	CoverSpots.Add(FVector(58.9f, -8.f, 0.f));
	CoverSpots.Add(FVector(58.9f, 8.f, 0.f));
	CoverSpots.Add(FVector(57.5f, 0.f, 0.f));
	// gates (steel shutters): 0 loading bay -> hall, 1 hall -> office
	for (int32 g = 0; g < 2; ++g)
	{
		UStaticMeshComponent* G = NewObject<UStaticMeshComponent>(this);
		G->SetStaticMesh(Cube);
		G->SetMaterial(0, Mat(FLinearColor(0.16f, 0.14f, 0.12f), 0, 0.5f, 0.8f));
		G->SetCollisionProfileName(TEXT("BlockAll"));
		G->SetupAttachment(Root);
		G->RegisterComponent();
		G->SetWorldLocation(P(g == 0 ? 20.f : 55.f, 0.f, g == 0 ? 2.5f : 1.6f) * 100.f);
		G->SetWorldScale3D(g == 0 ? FVector(0.4f, 4.f, 5.f) : FVector(0.3f, 6.f, 3.2f));
		Gates.Add(G);
	}
	// glasses of tea that restore health
	const FVector TeaAt[] = { {4.5f, -19.f, 1.25f}, {12.f, 14.f, 1.35f}, {30.f, -5.f, 1.35f}, {44.f, 18.f, 0.f}, {52.f, -2.f, 1.35f} };
	for (const FVector& T : TeaAt)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(Cyl);
		C->SetMaterial(0, Mat(FLinearColor(0.85f, 0.25f, 0.05f), 1, 0.3f, 6.f));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetupAttachment(Root);
		C->RegisterComponent();
		C->SetWorldLocation(P(T.X, T.Y, T.Z + 0.06f) * 100.f);
		C->SetWorldScale3D(FVector(0.07f, 0.07f, 0.11f));
		Teas.Add(C);
	}

	// tracers
	for (int32 i = 0; i < 16; ++i)
	{
		UStaticMeshComponent* T = NewObject<UStaticMeshComponent>(this);
		T->SetStaticMesh(Cube);
		T->SetMaterial(0, Mat(FLinearColor(1.f, 0.75f, 0.4f), 1, 0.5f, 25.f));
		T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		T->SetCastShadow(false);
		T->SetupAttachment(Root);
		T->RegisterComponent();
		T->SetVisibility(false);
		Tracers.Add(T);
		TracerT.Add(0.f);
	}
	for (int32 i = 0; i < 48; ++i)
	{
		UStaticMeshComponent* B = NewObject<UStaticMeshComponent>(this);
		B->SetStaticMesh(Cube);
		B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		B->SetCastShadow(false);
		B->SetupAttachment(Root);
		B->RegisterComponent();
		B->SetVisibility(false);
		Bits.Add(B); BitV.Add(FVector::ZeroVector); BitT.Add(0.f); BitK.Add(0);
	}
	Holes = NewObject<UInstancedStaticMeshComponent>(this);
	Holes->SetStaticMesh(Cube);
	Holes->SetMaterial(0, Mat(FLinearColor(0.01f, 0.008f, 0.006f), 0, 0.9f, 0.f));
	Holes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Holes->SetCastShadow(false);
	Holes->SetupAttachment(Root);
	Holes->RegisterComponent();
	UE_LOG(LogTemp, Log, TEXT("AYAZ arena built, spots=%d"), CoverSpots.Num());
}

void ACity::Tracer(const FVector& A, const FVector& B)
{
	if (Tracers.Num() == 0) return;
	static int32 Next = 0;
	Next = (Next + 1) % Tracers.Num();
	const FVector D = B - A;
	Tracers[Next]->SetWorldTransform(FTransform(D.Rotation(), (A + B) * 0.5f, FVector(D.Size() / 100.f, 0.018f, 0.018f)));
	Tracers[Next]->SetVisibility(true);
	TracerT[Next] = 0.06f;
}

void ACity::Burst(const FVector& P, const FVector& N, int32 Kind)
{
	if (Bits.Num() == 0) return;
	UMaterialInterface* M = Kind == 0 ? Mat(FLinearColor(1.f, 0.6f, 0.2f), 1, 0.5f, 40.f) : Mat(FLinearColor(0.12f, 0.03f, 0.02f), 0, 0.9f, 0.f);
	for (int32 i = 0; i < 6; ++i)
	{
		BitNext = (BitNext + 1) % Bits.Num();
		UStaticMeshComponent* B = Bits[BitNext];
		B->SetMaterial(0, M);
		B->SetWorldLocation(P);
		B->SetWorldScale3D(FVector(Kind == 0 ? 0.025f : 0.05f));
		B->SetVisibility(true);
		BitV[BitNext] = (N + FVector(Rng.FRandRange(-0.8f, 0.8f), Rng.FRandRange(-0.8f, 0.8f), Rng.FRandRange(0.f, 0.9f))).GetSafeNormal() * Rng.FRandRange(200.f, 600.f);
		BitT[BitNext] = Kind == 0 ? Rng.FRandRange(0.12f, 0.3f) : 0.35f;
		BitK[BitNext] = (uint8)Kind;
	}
}

void ACity::Casing(const FVector& P, const FVector& V)
{
	if (Bits.Num() == 0) return;
	BitNext = (BitNext + 1) % Bits.Num();
	UStaticMeshComponent* B = Bits[BitNext];
	B->SetMaterial(0, Mat(FLinearColor(0.75f, 0.55f, 0.2f), 0, 0.3f, 1.f));
	B->SetWorldLocation(P);
	B->SetWorldScale3D(FVector(0.025f, 0.01f, 0.01f));
	B->SetVisibility(true);
	BitV[BitNext] = V;
	BitT[BitNext] = 3.f;
	BitK[BitNext] = 2;
}

void ACity::Hole(const FVector& P, const FVector& N)
{
	if (!Holes) return;
	if (Holes->GetInstanceCount() > 90) Holes->ClearInstances();
	Holes->AddInstance(FTransform(N.Rotation(), P + N * 0.6f, FVector(0.004f, 0.07f, 0.07f)), true);
}

void ACity::ClearFx()
{
	if (Holes) Holes->ClearInstances();
	for (int32 i = 0; i < Bits.Num(); ++i) { BitT[i] = 0.f; Bits[i]->SetVisibility(false); }
}

void ACity::SetGate(int32 I, bool bOpen)
{
	if (!Gates.IsValidIndex(I)) return;
	Gates[I]->SetVisibility(!bOpen);
	Gates[I]->SetCollisionEnabled(bOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
}

void ACity::TickFx(float RealDt)
{
	for (int32 i = 0; i < Tracers.Num(); ++i)
	{
		if (TracerT[i] > 0.f)
		{
			TracerT[i] -= RealDt;
			if (TracerT[i] <= 0.f) Tracers[i]->SetVisibility(false);
		}
	}
	const float FloorZ = ArenaO.Z * 100.f + 1.f;
	for (int32 i = 0; i < Bits.Num(); ++i)
	{
		if (BitT[i] <= 0.f) continue;
		BitT[i] -= RealDt;
		if (BitT[i] <= 0.f) { Bits[i]->SetVisibility(false); continue; }
		BitV[i].Z -= (BitK[i] == 0 ? 300.f : 980.f) * RealDt;
		FVector Pn = Bits[i]->GetComponentLocation() + BitV[i] * RealDt;
		if (Pn.Z < FloorZ) { Pn.Z = FloorZ; BitV[i] *= FVector(0.4f, 0.4f, -0.25f); }
		Bits[i]->SetWorldLocation(Pn);
		if (BitK[i] == 2) Bits[i]->AddWorldRotation(FRotator(0, 900.f * RealDt, 600.f * RealDt));
	}
	for (UPointLightComponent* L : Flicker)
		L->SetIntensity(Rng.FRand() < 0.08f ? 150.f : 2200.f);
}

// ================================================================ fighter
AAyazFighter::AAyazFighter()
{
	PrimaryActorTick.bCanEverTick = false;
	GetCapsuleComponent()->InitCapsuleSize(34.f, 90.f);
	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	UCharacterMovementComponent* CM = GetCharacterMovement();
	CM->bOrientRotationToMovement = false;
	CM->MaxWalkSpeed = 520.f;
	CM->BrakingDecelerationWalking = 2400.f;
	CM->GravityScale = 1.6f;
	CM->AirControl = 0.1f;
	CM->bRunPhysicsWithNoController = true;
	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = nullptr;
}

void AAyazFighter::Setup(AAyazGameMode* GM, bool bInPlayer, FLinearColor Suit, FLinearColor Accent, float InHP)
{
	bPlayer = bInPlayer;
	HP = MaxHP = InHP;
	USkeletalMesh* SK = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_Hero.SK_Hero"));
	USkeletalMesh* UAL = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_UAL.SK_UAL"));
	if (!SK || (GM->AIdle && SK->GetSkeleton() != GM->AIdle->GetSkeleton())) SK = UAL;
	// Ayaz: Mixamo'dan gerçekçi insanlar (kahraman Leonard; düşmanlar James / Remy)
	USkeletalMesh* MX = nullptr;
	if (GM->bMixamo)
	{
		static int32 Sira = 0;
		const TCHAR* Ad = bInPlayer ? TEXT("SK_MX_Leonard") : ((Sira++ % 2) ? TEXT("SK_MX_Remy") : TEXT("SK_MX_James"));
		MX = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Gen/Mixamo/%s.%s"), Ad, Ad));
		if (MX) SK = MX;
	}
	const bool bMX = MX != nullptr;
	USkeletalMeshComponent* M = GetMesh();
	if (SK)
	{
		M->SetSkeletalMeshAsset(SK);
		const FBoxSphereBounds B = SK->GetBounds();
		float H = B.BoxExtent.Z * 2.f;
		float Alt = B.Origin.Z - B.BoxExtent.Z;   // ayak tabanı
		if (bMX)
		{
			// Mixamo sınır kutusu bazı modellerde şişkin (Remy 378 cm görünüyordu): boyu kemikten ölç (HeadTop_End)
			const FReferenceSkeleton& RS = SK->GetRefSkeleton();
			const TArray<FTransform>& Pz = RS.GetRefBonePose();
			for (int32 i = 0; i < RS.GetNum(); ++i)
				if (RS.GetBoneName(i).ToString().Contains(TEXT("HeadTop_End")))
				{
					FTransform T = Pz[i];
					for (int32 p = RS.GetParentIndex(i); p != INDEX_NONE; p = RS.GetParentIndex(p)) T = T * Pz[p];
					if (T.GetLocation().Z > 20.f) { H = T.GetLocation().Z; Alt = 0.f; }   // Mixamo: ayak tabanı orijinde
					break;
				}
		}
		const float Sc = H > 1.f ? 178.f / H : 1.f;
		M->SetRelativeScale3D(FVector(Sc));
		M->SetRelativeLocation(FVector(0, 0, -90.f - Alt * Sc));
		UE_LOG(LogTemp, Log, TEXT("AYAZ boy %s: %.1f cm (olcek %.3f)"), *SK->GetName(), H, Sc);
		if (bMX) BaseYawOff = -90.f;   // Mixamo örgüsü +Y'ye bakar
		M->SetRelativeRotation(FRotator(0, BaseYawOff, 0));
		if (!bMX) {
		UMaterialInterface* Atlas = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/M_Atlas.M_Atlas"));
		ACity* C = GM->City;
		auto TexMat = [this, Atlas, C](const TCHAR* Tex, FLinearColor Tint, float Rough) -> UMaterialInterface*
		{
			if (!Atlas) return C->Mat(Tint * 0.3f, 0, Rough, 0.f);
			UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(Atlas, this);
			if (UTexture* T = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/Gen/Tex/%s.%s"), Tex, Tex))) Mi->SetTextureParameterValue(TEXT("Tex"), T);
			Mi->SetVectorParameterValue(TEXT("Tint"), Tint);
			Mi->SetScalarParameterValue(TEXT("Rough"), Rough);
			return Mi;
		};
		UMaterialInterface* BodyM = TexMat(TEXT("T_Superhero_Male_Dark"), FLinearColor(0.9f, 0.85f, 0.8f), 0.55f);
		for (int32 i = 0; i < M->GetNumMaterials(); ++i)
		{
			const FString N = i < M->GetMaterialSlotNames().Num() ? M->GetMaterialSlotNames()[i].ToString().ToLower() : FString();
			M->SetMaterial(i, N.Contains(TEXT("eye")) ? C->Mat(FLinearColor(0.01f, 0.01f, 0.01f), 0, 0.2f, 0.f) : BodyM);
		}
		const bool bBoss = !bPlayer && InHP > 150.f;
		const TCHAR* Outfit = TEXT("SK_Peasant");
		const TCHAR* OutTex = TEXT("T_Peasant_BaseColor");
		const FLinearColor HairC = bBoss ? FLinearColor(0.55f, 0.53f, 0.5f) : (bPlayer ? FLinearColor(0.22f, 0.15f, 0.1f) : FLinearColor(0.1f, 0.08f, 0.07f));
		auto AddPart = [this, M](const TCHAR* Asset, UMaterialInterface* Mt)
		{
			USkeletalMesh* PM = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Gen/Chars/%s.%s"), Asset, Asset));
			if (!PM) return;
			USkeletalMeshComponent* P = NewObject<USkeletalMeshComponent>(this);
			P->SetSkeletalMeshAsset(PM);
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			P->RegisterComponent();
			P->AttachToComponent(M, FAttachmentTransformRules::KeepRelativeTransform);
			P->SetLeaderPoseComponent(M);
			for (int32 k = 0; k < P->GetNumMaterials(); ++k) P->SetMaterial(k, Mt);
			Parts.Add(P);
		};
		AddPart(Outfit, TexMat(OutTex, Suit, 0.75f));
		UMaterialInterface* HairM = TexMat(TEXT("T_Hair_1_BaseColor"), HairC, 0.5f);
		AddPart((bPlayer || bBoss) ? TEXT("SK_HairParted") : TEXT("SK_HairBuzzed"), HairM);
		AddPart(TEXT("SK_Brows"), HairM);
		if (bPlayer || bBoss) AddPart(TEXT("SK_Beard"), HairM);
		}   // !bMX: Mixamo karakterleri kendi dokularıyla gelir
		UE_LOG(LogTemp, Log, TEXT("AYAZ fighter mesh=%s h=%.1f slots=%d"), *SK->GetName(), H, M->GetNumMaterials());
	}
	M->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	// pistol in the right hand
	FName Hand = NAME_None;
	for (int32 i = 0; i < M->GetNumBones(); ++i)
	{
		const FString B = M->GetBoneName(i).ToString().ToLower();
		if (B.Contains(TEXT("hand")) && (B.EndsWith(TEXT("_r")) || B.EndsWith(TEXT(".r")) || B.Contains(TEXT("right"))) && !B.Contains(TEXT("ik"))) { Hand = M->GetBoneName(i); break; }
	}
	GunRoot = NewObject<USceneComponent>(this);
	GunRoot->RegisterComponent();
	if (Hand != NAME_None) GunRoot->AttachToComponent(M, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Hand);
	else GunRoot->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	UMaterialInterface* Metal = GM->City->Mat(FLinearColor(0.05f, 0.05f, 0.055f), 0, 0.3f, 1.f);
	auto Part = [this, GM, Metal](FVector L, FVector S) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(this);
		P->SetStaticMesh(GM->City->Cube);
		P->SetMaterial(0, Metal);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->RegisterComponent();
		P->AttachToComponent(GunRoot, FAttachmentTransformRules::KeepRelativeTransform);
		P->SetRelativeLocation(L);
		P->SetRelativeScale3D(S);
		return P;
	};
	// gerçek silah modeli (Quaternius CC0): en uzun ekseni namluya çevrilir, boyu gerçek ölçüye getirilir
	auto Gercek = [this, Metal](const TCHAR* Yol, float Boy, FVector Kayma) -> UStaticMeshComponent*
	{
		UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, Yol);
		if (!SM) return nullptr;
		const FBox B = SM->GetBoundingBox();
		const FVector E = B.GetExtent();
		FRotator R = FRotator::ZeroRotator;
		float L = E.X;
		if (E.Y > L) { L = E.Y; R = FRotator(0, -90.f, 0); }
		if (E.Z > L) { L = E.Z; R = FRotator(90.f, 0, 0); }
		const float Sc = L > 0.1f ? Boy / (2.f * L) : 1.f;
		UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(this);
		P->SetStaticMesh(SM);
		for (int32 k = 0; k < FMath::Max(1, SM->GetStaticMaterials().Num()); ++k) P->SetMaterial(k, Metal);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCastShadow(true);
		P->RegisterComponent();
		P->AttachToComponent(GunRoot, FAttachmentTransformRules::KeepRelativeTransform);
		P->SetRelativeScale3D(FVector(Sc));
		P->SetRelativeRotation(R);
		P->SetRelativeLocation(Kayma - R.RotateVector(B.GetCenter() * Sc));
		// modelin dönme noktası nerede olursa olsun: dünya sınır kutusunun merkezini avuca oturt
		P->UpdateBounds();
		const FVector Hedef = GunRoot->GetComponentTransform().TransformPosition(Kayma);
		P->AddWorldOffset(Hedef - P->Bounds.Origin);
		return P;
	};
	bElHizala = bMX && M->GetBoneIndex(TEXT("RightHandIndex1")) != INDEX_NONE && M->GetBoneIndex(TEXT("RightHandPinky1")) != INDEX_NONE;
	UStaticMeshComponent* GP = Gercek(TEXT("/Game/Gen/Chars/SM_Pistol.SM_Pistol"), 20.f, FVector(6, 0, 2));
	UStaticMeshComponent* GS = Gercek(TEXT("/Game/Gen/Chars/SM_Shotgun.SM_Shotgun"), 95.f, FVector(22, 0, 2));
	if (GP) PistolParts.Add(GP);
	else
	{
		PistolParts.Add(Part(FVector(6, 0, 3), FVector(0.2f, 0.035f, 0.06f)));
		PistolParts.Add(Part(FVector(0, 0, -3), FVector(0.05f, 0.03f, 0.1f)));
	}
	if (GS) ShotgunParts.Add(GS);
	else
	{
		ShotgunParts.Add(Part(FVector(25, 0, 4), FVector(0.7f, 0.035f, 0.045f)));
		ShotgunParts.Add(Part(FVector(-8, 0, 1), FVector(0.3f, 0.05f, 0.09f)));
		ShotgunParts.Add(Part(FVector(12, 0, 0), FVector(0.22f, 0.05f, 0.05f)));
	}
	UE_LOG(LogTemp, Log, TEXT("AYAZ silah: tabanca=%s pompali=%s el=%s"), GP ? TEXT("gercek") : TEXT("kutu"), GS ? TEXT("gercek") : TEXT("kutu"), *Hand.ToString());
	SetShotgun(false);
	Flash = NewObject<UPointLightComponent>(this);
	Flash->SetMobility(EComponentMobility::Movable);
	Flash->RegisterComponent();
	// namlu ışığı silahın ucunda (el kemiğine bağlı); kutu silahta eski yer
	Alev = NewObject<UStaticMeshComponent>(this);
	Alev->SetStaticMesh(GM->City->Cone);
	Alev->SetMaterial(0, GM->City->Mat(FLinearColor(1.f, 0.62f, 0.25f), 1, 0.5f, 40.f));
	Alev->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Alev->SetCastShadow(false);
	Alev->RegisterComponent();
	Alev->AttachToComponent(GunRoot, FAttachmentTransformRules::KeepRelativeTransform);
	Alev->SetRelativeLocation(FVector(bMX ? 25.f : 22.f, 0, 3.f));
	Alev->SetRelativeRotation(FRotator(90.f, 0, 0));   // koninin sivri ucu namluda, ağzı ileri açılır
	Alev->SetRelativeScale3D(FVector(0.05f, 0.05f, 0.09f));
	Alev->SetVisibility(false);
	if (GunRoot->GetAttachParent() != GetRootComponent())
	{
		Flash->AttachToComponent(GunRoot, FAttachmentTransformRules::KeepRelativeTransform);
		Flash->SetRelativeLocation(FVector(26, 0, 4));
	}
	else
	{
		Flash->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		Flash->SetRelativeLocation(FVector(60, 15, 45));
	}
	Flash->SetIntensityUnits(ELightUnits::Candelas);
	Flash->SetIntensity(0.f);
	Flash->SetAttenuationRadius(900.f);
	Flash->SetLightColor(FLinearColor(1.f, 0.7f, 0.35f));
	Flash->SetCastShadows(false);

	if (bPlayer)
	{
		Arm = NewObject<USpringArmComponent>(this);
		Arm->RegisterComponent();
		Arm->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		Arm->SetRelativeLocation(FVector(0, 0, 55.f));
		Arm->TargetArmLength = 330.f;
		Arm->SocketOffset = FVector(0, 60.f, 25.f);
		Arm->bUsePawnControlRotation = true;
		Arm->bDoCollisionTest = true;
		Arm->ProbeSize = 14.f;
		Arm->bEnableCameraLag = true;
		Arm->CameraLagSpeed = 14.f;
		Cam = NewObject<UCameraComponent>(this);
		Cam->RegisterComponent();
		Cam->AttachToComponent(Arm, FAttachmentTransformRules::KeepRelativeTransform, USpringArmComponent::SocketName);
		Cam->SetFieldOfView(78.f);
	}
}

// Mixamo eli: silah her karede avucun gerçek eksenine oturur (bilek → işaret parmağı kökü namlu yönü,
// serçe → işaret yönü silahın üstü). Sabit kemik açısıyla silah koldan geriye, yüze bakıyordu (12 Ara).
void AAyazFighter::SilahHizala()
{
	if (!bElHizala || !GunRoot) return;
	USkeletalMeshComponent* M = GetMesh();
	const FVector El = M->GetSocketLocation(TEXT("RightHand"));
	const FVector Is = M->GetSocketLocation(TEXT("RightHandIndex1"));
	const FVector Se = M->GetSocketLocation(TEXT("RightHandPinky1"));
	const FVector Fw = (Is - El).GetSafeNormal();
	FVector Up = (Is - Se);
	Up = (Up - Fw * FVector::DotProduct(Up, Fw)).GetSafeNormal();
	if (Fw.IsNearlyZero() || Up.IsNearlyZero()) return;
	const FVector Avuc = FVector::CrossProduct(Fw, Up).GetSafeNormal();   // avuç içine doğru
	GunRoot->SetWorldLocationAndRotation(El + (Is - El) * 0.55f + Avuc * 2.f, FRotationMatrix::MakeFromXZ(Fw, Up).Rotator());
}

void AAyazFighter::SetShotgun(bool bOn)
{
	for (UStaticMeshComponent* C : PistolParts) if (C) C->SetVisibility(!bOn);
	for (UStaticMeshComponent* C : ShotgunParts) if (C) C->SetVisibility(bOn);
}

void AAyazFighter::Play(UAnimSequence* A, bool bLoop, float Rate)
{
	if (!A) return;
	if (A == Cur && bLoop) { GetMesh()->SetPlayRate(Rate); return; }
	Cur = A;
	GetMesh()->PlayAnimation(A, bLoop);
	GetMesh()->SetPlayRate(Rate);
}

FVector AAyazFighter::Chest() const
{
	const bool bLow = !bPlayer && !bDead && AIState == 0;
	return GetActorLocation() + FVector(0, 0, bLow ? -25.f : 50.f);
}

FVector AAyazFighter::Muzzle() const
{
	// gerçek namlu ucu: el kemiğine bağlı silahın ileri ekseninde ~16 cm
	if (GunRoot && GunRoot->GetAttachParent() != GetRootComponent())
		return GunRoot->GetComponentLocation() + GunRoot->GetForwardVector() * 18.f + GunRoot->GetUpVector() * 3.f;
	return GetActorLocation() + GetActorForwardVector() * 60.f + GetActorRightVector() * 15.f + FVector(0, 0, 45.f);
}

void AAyazFighter::Fire()
{
	FlashT = 0.05f;
	if (Flash) Flash->SetIntensity(bPlayer ? 450.f : 1500.f);   // 5000 kahramanı bembeyaz yakıyordu (12 Ara görüntüsü)
}

// ================================================================ game mode: Antrepo
FBox2D AAyazGameMode::TouchRect2(int32 K, float W, float H)
{
	const float S = H / 1080.f;
	const float M = 40.f * S;
	switch (K)
	{
	case 0: return FBox2D(FVector2D(M, H - M - 420.f * S), FVector2D(M + 420.f * S, H - M));
	case 1: return FBox2D(FVector2D(W - M - 250.f * S, H - M - 250.f * S), FVector2D(W - M, H - M));
	case 2: return FBox2D(FVector2D(W - M * 2 - 450.f * S, H - M - 200.f * S), FVector2D(W - M * 2 - 250.f * S, H - M));
	default: return TouchRect(5, W, H);
	}
}

void AAyazGameMode::LoadAnims()
{
	if (AllAnims.Num() > 0) return;
	IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	TArray<FAssetData> Assets;
	// önce Mixamo seti (gerçekçi insanlar + hareketler); yoksa Quaternius UAL seti
	AR.GetAssetsByPath(FName(TEXT("/Game/Gen/Mixamo")), Assets, true);
	for (const FAssetData& D : Assets)
		if (D.AssetClassPath == UAnimSequence::StaticClass()->GetClassPathName())
			if (UAnimSequence* S = Cast<UAnimSequence>(D.GetAsset())) AllAnims.Add(S);
	bMixamo = AllAnims.Num() >= 4 && LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Mixamo/SK_MX_Leonard.SK_MX_Leonard")) != nullptr;
	if (!bMixamo)
	{
		AllAnims.Reset(); Assets.Reset();
		AR.GetAssetsByPath(FName(TEXT("/Game/Gen/Chars")), Assets, true);
		for (const FAssetData& D : Assets)
			if (D.AssetClassPath == UAnimSequence::StaticClass()->GetClassPathName())
				if (UAnimSequence* S = Cast<UAnimSequence>(D.GetAsset())) AllAnims.Add(S);
	}
	AIdle = FindAnim({ TEXT("Pistol_Idle_Loop"), TEXT("Idle_Loop"), TEXT("Idle") });
	AAim = FindAnim({ TEXT("Pistol_Aim_Neutral"), TEXT("Pistol_Idle_Loop"), TEXT("Idle_Loop") });
	AShoot = FindAnim({ TEXT("Pistol_Shoot") });
	AJog = FindAnim({ TEXT("Jog_Fwd_Loop"), TEXT("Run"), TEXT("Jog") });
	AWalk = FindAnim({ TEXT("Walk_Loop"), TEXT("Walk") });
	ASprint = FindAnim({ TEXT("Sprint_Loop"), TEXT("Sprint") });
	ACrouch = FindAnim({ TEXT("Crouch_Idle_Loop"), TEXT("Crouch") });
	ADeath = FindAnim({ TEXT("Death01"), TEXT("Death") });
	AGetUp = bMixamo ? FindAnim({ TEXT("GetUp_Back") }) : nullptr;
	ADive = FindAnim({ TEXT("Dive"), TEXT("Roll"), TEXT("Jump_Start"), TEXT("Jump") });
	AHit = FindAnim({ TEXT("Hit_Chest"), TEXT("Hit") });
	AReload = FindAnim({ TEXT("Pistol_Reload") });
	if (!ASprint) ASprint = AJog;
	if (!AWalk) AWalk = AJog;
	if (!AAim) AAim = AIdle;
	FString Names;
	for (UAnimSequence* S : AllAnims) Names += S->GetName() + TEXT(" ");
	UE_LOG(LogTemp, Log, TEXT("AYAZ anims %d: %s"), AllAnims.Num(), *Names.Left(1500));
	UE_LOG(LogTemp, Log, TEXT("AYAZ picked idle=%s aim=%s jog=%s crouch=%s death=%s dive=%s"),
		AIdle ? *AIdle->GetName() : TEXT("-"), AAim ? *AAim->GetName() : TEXT("-"), AJog ? *AJog->GetName() : TEXT("-"),
		ACrouch ? *ACrouch->GetName() : TEXT("-"), ADeath ? *ADeath->GetName() : TEXT("-"), ADive ? *ADive->GetName() : TEXT("-"));
}

UAnimSequence* AAyazGameMode::FindAnim(std::initializer_list<const TCHAR*> Keys)
{
	for (const TCHAR* K : Keys)
		for (UAnimSequence* S : AllAnims)
			if (S->GetName().Equals(FString(TEXT("A_")) + K, ESearchCase::IgnoreCase)) return S;
	for (const TCHAR* K : Keys)
		for (UAnimSequence* S : AllAnims)
			if (S->GetName().Contains(K)) return S;
	return nullptr;
}

void AAyazGameMode::StartShooter()
{
	UWorld* W = GetWorld();
	City->BuildArena();
	LoadAnims();
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	Slow = 1.f; bSlow = false; SlowOn = 1.f; DiveT = 0.f; GetUpT = 0.f; KillFlash = 0.f; MeshLoc0 = FVector::ZeroVector; bDiveAir = false;
	for (AAyazFighter* F : Foes) if (F) F->Destroy();
	Foes.Reset();
	if (Hero) Hero->Destroy();
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector O = City->ArenaO * 100.f;
	Hero = W->SpawnActor<AAyazFighter>(O + FVector(300.f, 0, 95.f), FRotator::ZeroRotator, SP);
	Hero->Setup(this, true, FLinearColor(0.2f, 0.24f, 0.36f), FLinearColor(0.09f, 0.07f, 0.06f), 100.f);
	Hero->Play(AIdle, true);
	Stage = 0; bReinforced = false; StageMsgT = 0.f; TeaMsgT = 0.f;
	Ammo = 12; ReloadT = 0.f; KillCamT = 0.f; Shells = 0;
	if (!ShotgunPickup)
	{
		ShotgunPickup = NewObject<UStaticMeshComponent>(City);
		ShotgunPickup->SetupAttachment(City->Root);
		UStaticMesh* SG = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gen/Chars/SM_Shotgun.SM_Shotgun"));
		ShotgunPickup->SetStaticMesh(SG ? SG : City->Cube);
		ShotgunPickup->SetMaterial(0, City->Mat(FLinearColor(0.3f, 0.22f, 0.15f), 0, 0.4f, 0.5f));
		ShotgunPickup->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ShotgunPickup->RegisterComponent();
		if (SG)
		{
			const float Ln = SG->GetBounds().BoxExtent.GetMax() * 2.f;
			ShotgunPickup->SetWorldScale3D(FVector(Ln > 1.f ? 90.f / Ln : 1.f));
		}
		else ShotgunPickup->SetWorldScale3D(FVector(0.9f, 0.08f, 0.08f));
	}
	ShotgunPickup->SetVisibility(false);
	City->ClearFx();
	City->SetGate(0, false);
	City->SetGate(1, false);
	for (UStaticMeshComponent* T : City->Teas) T->SetVisibility(true);
	BeginStage(1);
	Target = nullptr;
	CamYaw = 0.f;
	if (City->Fog) { City->Fog->SetFogDensity(0.004f); City->Fog->SetVolumetricFogExtinctionScale(0.4f); }
	if (APlayerController* PC = W->GetFirstPlayerController())
	{
		PC->Possess(Hero);
		PC->SetControlRotation(FRotator(-12.f, 0.f, 0.f));
		PC->bShowMouseCursor = false;
	}
	for (ACarBody* P : Police) P->SetActorHiddenInGame(true);
	Phase = EAyazPhase::Play;
	Result = 0; RunTime = 0.f; Countdown = 0.f;
	StickTouch = LookTouch = -1; StickV = FVector2D::ZeroVector;
}

AAyazFighter* AAyazGameMode::SpawnFoe(const FVector& SpotM, bool bBoss, const FVector* EntryM)
{
	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector O = City->ArenaO * 100.f;
	const FVector At = O + (EntryM ? *EntryM : SpotM) * 100.f + FVector(0, 0, 95.f);
	AAyazFighter* F = GetWorld()->SpawnActor<AAyazFighter>(At, FRotator(0, 180.f, 0), SP);
	static const FLinearColor Tints[] = { {0.32f, 0.3f, 0.28f}, {0.24f, 0.26f, 0.3f}, {0.34f, 0.26f, 0.2f}, {0.22f, 0.22f, 0.21f} };
	F->Setup(this, false, bBoss ? FLinearColor(0.5f, 0.34f, 0.24f) : Tints[Foes.Num() % 4], FLinearColor(0.15f, 0.14f, 0.13f), bBoss ? 300.f : 100.f);
	F->Spot = SpotM;
	F->StateT = City->Rng.FRandRange(0.f, 1.5f);
	if (EntryM) { F->bActive = true; F->AIState = 2; F->StateT = 6.f; F->Play(AJog ? AJog : AIdle, true); }
	else F->Play(ACrouch ? ACrouch : AIdle, true);
	Foes.Add(F);
	return F;
}

void AAyazGameMode::BeginStage(int32 S)
{
	Stage = S;
	StageMsgT = 3.f;
	const TArray<FVector>& Sp = City->CoverSpots;
	for (int32 i = 0; i < Sp.Num(); ++i)
	{
		const float X = Sp[i].X;
		const bool bOffice = X > 55.f;
		const int32 Want = X < 20.f ? 1 : (bOffice ? 3 : 2);
		if (Want != S) continue;
		const bool bBoss = bOffice && FMath::Abs(Sp[i].Y) < 1.f;
		SpawnFoe(Sp[i], bBoss, nullptr);
	}
	if (S >= 2) City->SetGate(0, true);
	if (S >= 3) City->SetGate(1, true);
	int32 Alive = 0;
	for (AAyazFighter* F : Foes) if (F && !F->bDead) ++Alive;
	FoesLeft = Alive;
	UE_LOG(LogTemp, Log, TEXT("AYAZ stage %d, foes %d"), S, Alive);
}

void AAyazGameMode::EndShooter()
{
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	Slow = 1.f;
	Target = nullptr;
	for (AAyazFighter* F : Foes) if (F) F->Destroy();
	Foes.Reset();
	if (Hero) { Hero->Destroy(); Hero = nullptr; }
	if (City->Fog) { const bool bMob = PLATFORM_IOS || PLATFORM_ANDROID; City->Fog->SetFogDensity(bMob ? 0.009f : 0.035f); City->Fog->SetVolumetricFogExtinctionScale(1.6f); }
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->Possess(Player);
}

void AAyazGameMode::UpdateShooter(float Dt, FVector2D Move, bool bDive, bool bSlowPressed, float LookX)
{
	if (!Hero) return;
	const float TD = FMath::Max(UGameplayStatics::GetGlobalTimeDilation(this), 0.01f);
	const float RDt = FMath::Min(Dt / TD, 0.05f);
	RunTime += RDt;
	City->TickFx(RDt);

	// bullet time
	if (bSlowPressed) bSlow = !bSlow && SlowOn > 0.1f;
	if (bSlow) { SlowOn -= RDt * 0.16f; if (SlowOn <= 0.f) { SlowOn = 0.f; bSlow = false; } }
	DiveT -= RDt;
	KillCamT -= RDt;
	const float Want = KillCamT > 0.f ? 0.12f : ((bSlow || DiveT > 0.f || (FoesLeft == 0 && KillFlash < 1.4f)) ? 0.28f : 1.f);
	Slow = FMath::FInterpTo(Slow, Want, RDt, 7.f);
	UGameplayStatics::SetGlobalTimeDilation(this, Slow);

	TArray<AActor*> Ign;
	Ign.Add(Hero);
	for (AAyazFighter* F : Foes) Ign.Add(F);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(AyazLOS), false);
	Q.AddIgnoredActors(Ign);
	UWorld* W = GetWorld();
	auto Clear = [W, &Q](const FVector& A, const FVector& B) { return !W->LineTraceTestByChannel(A, B, ECC_Visibility, Q); };

	APlayerController* PC = W->GetFirstPlayerController();
	Hero->SilahHizala();
	for (AAyazFighter* F : Foes) if (F) F->SilahHizala();
	for (AAyazFighter* F : Foes) if (F) { F->FlashT -= RDt; if (F->Flash) F->Flash->SetIntensity(F->FlashT > 0.f ? 1500.f : 0.f); if (F->Alev) F->Alev->SetVisibility(F->FlashT > 0.f); }
	if (Hero->Alev) Hero->Alev->SetVisibility(Hero->FlashT > 0.f);
	Hero->FlashT -= RDt;
	if (Hero->Flash) Hero->Flash->SetIntensity(Hero->FlashT > 0.f ? 450.f : 0.f);

	if (Hero->bDead) return;

	// movement relative to camera
	CamYaw += LookX + (KillCamT > 0.f ? 55.f * RDt : 0.f);
	if (Hero->Arm) Hero->Arm->TargetArmLength = FMath::FInterpTo(Hero->Arm->TargetArmLength, KillCamT > 0.f ? 210.f : 330.f, RDt, 3.f);
	const FVector Fw = FRotator(0, CamYaw, 0).Vector();
	const FVector Rt = FRotator(0, CamYaw + 90.f, 0).Vector();
	const FVector Dir = Fw * Move.X + Rt * Move.Y;
	const float Mag = FMath::Min(Dir.Size(), 1.f);
	GetUpT -= RDt;
	if (Mag > 0.1f && DiveT <= 0.f && GetUpT <= 0.f) Hero->AddMovementInput(Dir.GetSafeNormal(), Mag);
	if (Mag > 0.1f && FMath::IsNearlyZero(LookX))
	{
		const float D = FMath::FindDeltaAngleDegrees(CamYaw, Dir.Rotation().Yaw);
		if (FMath::Abs(D) < 120.f) CamYaw += D * FMath::Clamp(RDt * 0.9f * Mag, 0.f, 1.f);
	}
	if (PC) PC->SetControlRotation(FRotator(-12.f, CamYaw, 0.f));

	// shootdodge
	if (bDive && DiveT <= 0.f && GetUpT <= 0.f && Hero->GetCharacterMovement()->IsMovingOnGround())
	{
		// Max Payne usulü: yön tuşu yoksa geriye atlar (sırtüstü), varsa o yöne; gövde nişana dönük kalır
		const FVector D = Mag > 0.1f ? Dir.GetSafeNormal() : -Hero->GetActorForwardVector();
		Hero->LaunchCharacter(D * 1050.f + FVector(0, 0, 300.f), true, true);
		DiveT = 1.25f; DiveDir = D; bDiveAir = true;
		MeshLoc0 = Hero->GetMesh()->GetRelativeLocation();
		if (AAim) Hero->Play(AAim, true);
	}

	// auto-aim: nearest foe in sight
	AAyazFighter* Tg = nullptr;
	float Best = 1e9f;
	for (AAyazFighter* F : Foes)
	{
		if (!F || F->bDead) continue;
		const float D = FVector::Dist(Hero->GetActorLocation(), F->GetActorLocation());
		if (D < 4200.f && D < Best && Clear(Hero->Chest(), F->Chest())) { Best = D; Tg = F; }
	}
	Target = Tg;
	const float CurYaw = Hero->GetActorRotation().Yaw;
	const float WantYaw = Tg ? (Tg->GetActorLocation() - Hero->GetActorLocation()).Rotation().Yaw : (Mag > 0.1f ? Dir.Rotation().Yaw : CurYaw);
	Hero->SetActorRotation(FRotator(0, FMath::FixedTurn(CurYaw, WantYaw, 900.f * RDt), 0));
	Hero->FireCd -= RDt;
	FRandomStream& Rn = City->Rng;
	// impact helper: trace a miss into the world, leave a hole and sparks
	auto Impact = [this, W, &Q](const FVector& From, const FVector& Aim)
	{
		const FVector Dr = (Aim - From).GetSafeNormal();
		FHitResult Hr;
		if (W->LineTraceSingleByChannel(Hr, From, From + Dr * 6000.f, ECC_Visibility, Q))
		{
			City->Tracer(From, Hr.ImpactPoint);
			City->Hole(Hr.ImpactPoint, Hr.ImpactNormal);
			City->Burst(Hr.ImpactPoint, Hr.ImpactNormal, 0);
		}
		else City->Tracer(From, From + Dr * 3000.f);
	};
	if (ReloadT > 0.f)
	{
		ReloadT -= RDt;
		if (ReloadT <= 0.f) { Ammo = 12; if (FxW) FxW->Hit = 1.f; }
	}
	if (ShotgunPickup && ShotgunPickup->IsVisible())
	{
		ShotgunPickup->AddWorldRotation(FRotator(0, 120.f * RDt, 0));
		if (FVector::Dist2D(ShotgunPickup->GetComponentLocation(), Hero->GetActorLocation()) < 140.f)
		{
			ShotgunPickup->SetVisibility(false);
			Shells = 8;
			ReloadT = 0.f;
			Hero->SetShotgun(true);
			if (FxW) FxW->Hit = 1.f;
		}
	}
	const float Range = Shells > 0 ? 1600.f : 4200.f;
	if (Tg && Shells > 0 && FVector::Dist(Tg->GetActorLocation(), Hero->GetActorLocation()) > Range) Tg = nullptr;
	if (Tg && Shells > 0 && Hero->FireCd <= 0.f && FMath::Abs(FMath::FindDeltaAngleDegrees(Hero->GetActorRotation().Yaw, WantYaw)) < 25.f)
	{
		// pompalı: one heavy blast, pellets spray
		Hero->Fire();
		if (GunW) GunW->Hit = 1.f;
		if (FxW) FxW->Hit = 0.5f;
		Hero->FireCd = 0.75f;
		Shake = FMath::Max(Shake, 0.35f);
		for (int32 k = 0; k < 5; ++k)
			Impact(Hero->Muzzle(), Tg->Chest() + FVector(Rn.FRandRange(-120, 120), Rn.FRandRange(-120, 120), Rn.FRandRange(-60, 80)));
		const float D = FVector::Dist(Tg->GetActorLocation(), Hero->GetActorLocation());
		Tg->HP -= D < 700.f ? 110.f : 60.f;
		Tg->HitT = 0.45f;
		City->Burst(Tg->Chest(), (Hero->GetActorLocation() - Tg->GetActorLocation()).GetSafeNormal(), 1);
		if (Tg->HP <= 0.f)
		{
			Tg->bDead = true;
			Tg->Play(ADeath ? ADeath : AIdle, false);
			Tg->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Tg->LaunchCharacter((Tg->GetActorLocation() - Hero->GetActorLocation()).GetSafeNormal2D() * 500.f + FVector(0, 0, 200.f), true, true);
			--FoesLeft;
			SlowOn = FMath::Min(1.f, SlowOn + 0.2f);
			if (Tg->MaxHP > 150.f) KillCamT = 2.6f;
		}
		else if (AHit) { Tg->Cur = nullptr; Tg->Play(AHit, false, 1.1f); }
		if (--Shells <= 0) Hero->SetShotgun(false);
	}
	else if (Tg && Shells <= 0 && ReloadT <= 0.f && Hero->FireCd <= 0.f && FMath::Abs(FMath::FindDeltaAngleDegrees(Hero->GetActorRotation().Yaw, WantYaw)) < 25.f)
	{
		Hero->Fire();
		if (GunW) GunW->Hit = 1.f;
		if (FxW) FxW->Hit2 = 0.6f;
		Hero->FireCd = 0.2f;
		City->Casing(Hero->Muzzle() - Hero->GunRoot->GetForwardVector() * 14.f, Hero->GetActorRightVector() * 220.f + FVector(0, 0, 260.f));   // kovan silahın sürgüsünden
		const float P = (bSlow || DiveT > 0.f) ? 0.93f : 0.68f;
		if (Rn.FRand() < P)
		{
			City->Tracer(Hero->Muzzle(), Tg->Chest());
			City->Burst(Tg->Chest(), (Hero->GetActorLocation() - Tg->GetActorLocation()).GetSafeNormal(), 1);
			Tg->HP -= 34.f;
			Tg->HitT = 0.35f;
			if (AHit && Tg->HP > 0.f) { Tg->Cur = nullptr; Tg->Play(AHit, false, 1.3f); }
			if (Tg->HP <= 0.f)
			{
				Tg->bDead = true;
				Tg->Play(ADeath ? ADeath : AIdle, false);
				Tg->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				--FoesLeft;
				SlowOn = FMath::Min(1.f, SlowOn + 0.2f);
				if (Tg->MaxHP > 150.f) KillCamT = 2.6f;
				if (bReinforced && Stage == 2 && ShotgunPickup && !ShotgunPickup->IsVisible() && Shells == 0)
				{
					ShotgunPickup->SetWorldLocation(Tg->GetActorLocation() - FVector(0, 0, 80.f));
					ShotgunPickup->SetVisibility(true);
					StageMsgT = 2.f;
				}
			}
		}
		else Impact(Hero->Muzzle(), Tg->Chest() + FVector(Rn.FRandRange(-80, 80), Rn.FRandRange(-80, 80), Rn.FRandRange(-40, 60)));
		if (--Ammo <= 0)
		{
			ReloadT = 1.5f;
			if (FxW) FxW->Hit = 0.8f;
			if (AReload) { Hero->Cur = nullptr; Hero->Play(AReload, false, 1.2f); }
		}
	}

	// hero animation
	const float Sp = Hero->GetVelocity().Size2D();
	// shootdodge duruşu (Max Payne): gövde kalçanın etrafında, atlayış yönüne doğru yatar; havada yatay süzülür,
	// yere değince sırtüstü/yan yatar, kısa bir an kalır, sonra yumuşakça doğrulur. Eskiden ayak bileğinden
	// devriliyordu ("lap diye denize atlar gibi", Emre 12 Ara).
	{
		const float Yaw0 = Hero->BaseYawOff;
		float Amt = 0.f;   // 0 dik, 1 tam yatay
		if (DiveT > 0.f)
		{
			const float El = 1.25f - DiveT;
			if (bDiveAir && El > 0.12f && Hero->GetCharacterMovement()->IsMovingOnGround()) bDiveAir = false;
			if (bDiveAir) Amt = FMath::SmoothStep(0.f, 0.14f, El) * 0.92f;           // havada: hızla yataya
			else Amt = DiveT > 0.35f ? 1.f : FMath::SmoothStep(0.f, 0.35f, DiveT);   // yerde yatış, sonra doğrulma
			// sırtüstü düştüyse (geriye atlayış) gerçek kalkış hareketi: yatış hareketin kendisine devredilir
			// (gövde hedefe döndüğü için yatış hep sırta/yana düşer; her inişte gerçek kalkış)
			if (!bDiveAir && DiveT <= 0.35f && AGetUp && GetUpT <= 0.f)
			{
				// hareketin başındaki uzun yatışı atla (yatışı zaten biz yaptık), hızlı kalk: ~1,7 sn
				const float Hz = 2.8f, Bas = 0.32f;
				Hero->Play(AGetUp, false, Hz);
				Hero->GetMesh()->SetPosition(AGetUp->GetPlayLength() * Bas, false);
				GetUpT = AGetUp->GetPlayLength() * (1.f - Bas) / Hz;
				DiveT = 0.f; Amt = 0.f;
				UE_LOG(LogTemp, Log, TEXT("AYAZ kalkis %.2f sn"), GetUpT);
			}
		}
		else if (MeshLoc0.IsZero()) MeshLoc0 = Hero->GetMesh()->GetRelativeLocation();
		// devrilme ekseni: yukarı × atlayış yönü (aktörün yerel uzayında) → baş gidiş yönüne düşer
		// (geriye atlayışta sırtüstü, nişan karşıda; yana atlayışta yan yatar)
		const FVector LD = Hero->GetActorTransform().InverseTransformVectorNoScale(DiveDir).GetSafeNormal2D();
		const FVector Ax = FVector::CrossProduct(FVector::UpVector, LD.IsNearlyZero() ? FVector(-1, 0, 0) : LD).GetSafeNormal();
		const FQuat Lean = FQuat(Ax.IsNearlyZero() ? FVector::RightVector : Ax, FMath::DegreesToRadians(88.f) * Amt);
		const FQuat Up = FRotator(0, Yaw0, 0).Quaternion();
		Hero->GetMesh()->SetRelativeRotation(Lean * Up);
		if (!MeshLoc0.IsZero())
		{
			const FVector Kalca(0, 0, 95.f);   // dönme noktası kalça (örgü uzayında ayaktan ~95 cm)
			Hero->GetMesh()->SetRelativeLocation(MeshLoc0 + Kalca - Lean.RotateVector(Kalca) + FVector(0, 0, -40.f * Amt * (bDiveAir ? 0.f : 1.f)));
		}
	}
	if (GetUpT > 0.f) {}   // kalkış hareketi bitene kadar başka hareket yok
	else if (DiveT > 0.f && AAim) Hero->Play(AAim, true);   // havada ve yerde nişan duruşu (kollar hedefte)
	else if (ReloadT > 0.f && AReload) {}
	else if (DiveT <= 0.f || (Hero->GetCharacterMovement()->IsMovingOnGround() && DiveT < 0.5f))
	{
		if (Sp > 320.f) Hero->Play(AJog ? AJog : AIdle, true, FMath::Clamp(Sp / 470.f, 0.6f, 1.3f));
		else if (Sp > 40.f) Hero->Play(AWalk ? AWalk : (AJog ? AJog : AIdle), true);
		else Hero->Play(Tg && AAim ? AAim : AIdle, true);
	}

	// foes
	for (AAyazFighter* F : Foes)
	{
		if (!F || F->bDead) continue;
		const float D = FVector::Dist(F->GetActorLocation(), Hero->GetActorLocation());
		const FVector Eye = F->GetActorLocation() + FVector(0, 0, 50.f);
		if (!F->bActive && (D < 2400.f || (D < 4200.f && Clear(Eye, Hero->Chest())))) { F->bActive = true; F->StateT = Rn.FRandRange(0.2f, 1.2f); F->AIState = 0; }
		if (!F->bActive) continue;
		F->StateT -= Dt;
		F->HitT -= Dt;
		if (F->HitT > 0.f) continue;
		if (F->AIState == 2)
		{
			const FVector Goal = City->ArenaO * 100.f + F->Spot * 100.f;
			FVector To = Goal - F->GetActorLocation(); To.Z = 0.f;
			if (To.Size() < 70.f || F->StateT <= 0.f) { F->AIState = 0; F->StateT = Rn.FRandRange(0.6f, 1.4f); continue; }
			F->SetActorRotation(FRotator(0, To.Rotation().Yaw, 0));
			F->AddActorWorldOffset(To.GetSafeNormal() * 430.f * Dt, true);
			F->Play(AJog ? AJog : AIdle, true, 1.1f);
			continue;
		}
		F->SetActorRotation(FRotator(0, (Hero->GetActorLocation() - F->GetActorLocation()).Rotation().Yaw, 0));
		if (F->AIState == 0)
		{
			F->Play(ACrouch ? ACrouch : AIdle, true);
			if (F->StateT <= 0.f)
			{
				// sometimes relocate to another free cover closer to Ayaz
				bool bMoved = false;
				if (F->MaxHP < 150.f && Rn.FRand() < 0.35f)
				{
					const FVector Me = (F->GetActorLocation() / 100.f) - City->ArenaO;
					const FVector HeroL = (Hero->GetActorLocation() / 100.f) - City->ArenaO;
					for (int32 Try = 0; Try < 6 && !bMoved; ++Try)
					{
						const FVector Cand = City->CoverSpots[Rn.RandRange(0, City->CoverSpots.Num() - 1)];
						auto Zone = [](float X) { return X < 20.f ? 1 : (X > 55.f ? 3 : 2); };
						if (Zone(Cand.X) != Zone(F->Spot.X) || Zone(Cand.X) == 3) continue;
						const float Dm = FVector::Dist2D(Cand, Me);
						if (Dm < 4.f || Dm > 16.f || FVector::Dist2D(Cand, HeroL) < 6.f) continue;
						bool bTaken = false;
						for (AAyazFighter* O2 : Foes) if (O2 && !O2->bDead && O2 != F && FVector::Dist2D(O2->Spot, Cand) < 1.5f) bTaken = true;
						if (bTaken) continue;
						F->Spot = Cand; F->AIState = 2; F->StateT = 4.f; bMoved = true;
					}
				}
				if (!bMoved) { F->AIState = 1; F->StateT = Rn.FRandRange(1.4f, 2.6f); F->FireCd = Rn.FRandRange(0.35f, 0.7f); }
			}
		}
		else
		{
			F->Play(AAim ? AAim : AIdle, true);
			F->FireCd -= Dt;
			if (F->FireCd <= 0.f)
			{
				F->FireCd = Rn.FRandRange(0.7f, 1.2f);
				if (Clear(F->Chest(), Hero->Chest()))
				{
					F->Fire();
					if (GunW) GunW->Hit = FMath::Max(GunW->Hit, 0.5f);
					const float P = 0.22f * (DiveT > 0.f || bSlow ? 0.25f : 1.f) * (Sp > 300.f ? 0.7f : 1.f);
					if (Rn.FRand() < P)
					{
						City->Tracer(F->Muzzle(), Hero->Chest());
						Hero->HP -= F->MaxHP > 150.f ? 10.f : 6.f;
						Shake = FMath::Max(Shake, 0.5f);
					}
					else Impact(F->Muzzle(), Hero->Chest() + FVector(Rn.FRandRange(-120, 120), Rn.FRandRange(-120, 120), Rn.FRandRange(-30, 90)));
				}
			}
			if (F->StateT <= 0.f) { F->AIState = 0; F->StateT = Rn.FRandRange(1.0f, 2.2f); }
		}
	}

	// reinforcements burst in through the side door when the hall thins out
	if (Stage == 2 && !bReinforced && FoesLeft <= 2)
	{
		bReinforced = true;
		StageMsgT = 2.5f;
		const FVector Door(40.f, 21.f, 0.f);
		int32 Made = 0;
		for (const FVector& C : City->CoverSpots)
		{
			if (Made >= 3 || C.X < 22.f || C.X > 54.f) continue;
			bool bTaken = false;
			for (AAyazFighter* O2 : Foes) if (O2 && !O2->bDead && FVector::Dist2D(O2->Spot, C) < 1.5f) bTaken = true;
			if (bTaken) continue;
			SpawnFoe(C, false, &Door);
			++Made;
			++FoesLeft;
		}
	}
	// tea
	StageMsgT -= RDt;
	TeaMsgT -= RDt;
	for (UStaticMeshComponent* T : City->Teas)
	{
		if (!T->IsVisible()) continue;
		T->AddLocalRotation(FRotator(0, 90.f * RDt, 0));
		if (FVector::Dist2D(T->GetComponentLocation(), Hero->GetActorLocation()) < 130.f && Hero->HP < 100.f)
		{
			T->SetVisibility(false);
			Hero->HP = FMath::Min(100.f, Hero->HP + 35.f);
			TeaMsgT = 1.5f;
		}
	}
	if (Hero->HP <= 0.f)
	{
		Hero->bDead = true;
		Hero->Play(ADeath ? ADeath : AIdle, false);
		Result = 5;
		Phase = EAyazPhase::End;
		UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
		if (PC) PC->bShowMouseCursor = true;
	}
	else if (FoesLeft <= 0 && Stage < 3)
	{
		BeginStage(Stage + 1);
		bReinforced = false;
	}
	else if (FoesLeft <= 0)
	{
		KillFlash += RDt;
		if (KillFlash > 1.6f)
		{
			Result = 4;
			if (BestTime <= 0.f || RunTime < BestTime) BestTime = RunTime;
			UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
			if (bAuto) Phase = EAyazPhase::End;
			else { Phase = EAyazPhase::Comic; ComicSet = 1; ComicIdx = 0; ComicT = 0.f; }
		}
	}
}

// CI teşhisi: silah gerçekten avuçta mı?
void AAyazGameMode::SilahTani()
{
	if (!Hero || !Hero->GunRoot) return;
	USkeletalMeshComponent* M = Hero->GetMesh();
	const FName S = Hero->GunRoot->GetAttachSocketName();
	const FVector A = Hero->GetActorLocation();
	UE_LOG(LogTemp, Log, TEXT("AYAZ tani soket=%s el=%s gunroot=%s olcek=%s parent=%s"), *S.ToString(),
		*(M->GetSocketLocation(S) - A).ToString(), *(Hero->GunRoot->GetComponentLocation() - A).ToString(),
		*Hero->GunRoot->GetComponentScale().ToString(), Hero->GunRoot->GetAttachParent() ? *Hero->GunRoot->GetAttachParent()->GetName() : TEXT("-"));
	for (UStaticMeshComponent* C : Hero->PistolParts) if (C)
		UE_LOG(LogTemp, Log, TEXT("AYAZ tani tabanca=%s boy=%s vis=%d"), *(C->Bounds.Origin - A).ToString(), *(C->Bounds.BoxExtent * 2).ToString(), C->IsVisible() ? 1 : 0);
	for (const TCHAR* B : { TEXT("RightForeArm"), TEXT("RightArm"), TEXT("Head"), TEXT("LeftHand") })
		UE_LOG(LogTemp, Log, TEXT("AYAZ tani %s=%s"), B, *(M->GetSocketLocation(FName(B)) - A).ToString());
}
