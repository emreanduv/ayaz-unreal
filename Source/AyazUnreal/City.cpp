#include "AyazGame.h"
#include "Components/SplineComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/Texture2D.h"
#include "Engine/Font.h"
#include "TabelaYazi.inl"

void TabelaYazisi(UTextRenderComponent* Tx)
{
	static TWeakObjectPtr<UFont> Yt;
	if (!Yt.IsValid())
	{
		UTexture2D* Doku = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Gen/T_Tabela.T_Tabela"));
		if (!Doku) { UE_LOG(LogTemp, Error, TEXT("TABELA dokusu yok, motorun yazi tipi kullaniliyor")); return; }
		UFont* F = NewObject<UFont>(GetTransientPackage(), TEXT("F_Tabela"));
		F->AddToRoot();   // bölüm değişince de kalsın
		F->FontCacheType = EFontCacheType::Offline;
		F->Textures.Add(Doku);
		F->ImportOptions.bUseDistanceFieldAlpha = true;
		F->Characters.SetNum(GTabela[UE_ARRAY_COUNT(GTabela) - 1].Kod + 1);   // sıra = karakter kodu; çizelgede olmayan harf sıfır genişlikte
		for (const FTabelaHarf& H : GTabela)
		{
			FFontCharacter& C = F->Characters[H.Kod];
			C.StartU = H.X; C.StartV = H.Y; C.USize = H.En; C.VSize = H.Boy; C.VerticalOffset = H.Ust; C.TextureIndex = 0;
		}
		F->NumCharacters = F->Characters.Num();
		F->MaxCharHeight = { GTabelaBoy };
		Yt = F;
	}
	if (Tx) Tx->SetFont(Yt.Get());
}

void LevhaYazisi(UTextRenderComponent* Tx)
{
	TabelaYazisi(Tx);
	UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/M_LevhaYazi.M_LevhaYazi"));
	if (!M) { UE_LOG(LogTemp, Error, TEXT("LEVHA yazi malzemesi yok, motorunki kullaniliyor")); return; }
	if (Tx) Tx->SetTextMaterial(M);
}

// Galata Köprüsü (south: Eminönü) → Karaköy → sahil yolu → Kabataş. X = north, Y = east, metres.
static const FVector GRoute[] = {
	{-160, 0, 3}, {-60, 0, 3.5f}, {60, 0, 8}, {300, 0, 10}, {540, 0, 8}, {615, 25, 3.5f}, {655, 110, 3},
	{675, 300, 3}, {700, 600, 3}, {740, 900, 3}, {800, 1200, 3}, {860, 1500, 3}, {915, 1800, 3}, {960, 2080, 3}
};

ACity::ACity()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Route = CreateDefaultSubobject<USplineComponent>(TEXT("Route"));
	Route->SetupAttachment(Root);
	Rng.Initialize(1923);
}

UMaterialInterface* ACity::LevhaZemin(FLinearColor C)
{
	UMaterialInterface* M = Mat(C, 1, 0.5f, 1.3f);
	if (UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(M)) LevhaMat.AddUnique(D);
	return M;
}

void ACity::IsikliYazi(UTextRenderComponent* Tx)
{
	LevhaYazisi(Tx);
	if (!Tx) return;
	Tx->SetTextRenderColor(FColor(122, 120, 113));
	IsikliYazilar.Add(Tx);
}

void ACity::YaziSaat(int32 Saat)
{
	// LevhaZemin'in malzemesi ortaktır: aynı renk, tür 1, pürüz 0,5 ve güç 1,3 ile çizilen her yüzey bu saat ayarını alır
	for (UMaterialInstanceDynamic* M : LevhaMat) if (M) M->SetScalarParameterValue(TEXT("Power"), Saat == 2 ? 0.6f : (Saat == 1 ? 0.8f : 1.1f));
	// M_LevhaYazi rengi 2,5 ile çarpar: öğle 1,2 · gün batımı 0,4 · gece 0,6 (2,0 dükkânlarda neon gibi taşıyordu)
	const FColor R = Saat == 2 ? FColor(61, 60, 56) : (Saat == 1 ? FColor(41, 40, 38) : FColor(122, 120, 113));
	IsikliYazilar.RemoveAll([](const UTextRenderComponent* T) { return !IsValid(T); });   // silinen araçların yazıları
	for (UTextRenderComponent* T : IsikliYazilar) T->SetTextRenderColor(R);
}

UMaterialInterface* ACity::Mat(FLinearColor C, int32 Kind, float Rough, float Power)
{
	const FString Key = FString::Printf(TEXT("%d|%.3f|%.3f|%.3f|%.2f|%.2f"), Kind, C.R, C.G, C.B, Rough, Power);
	if (UMaterialInstanceDynamic** Found = Mids.Find(Key)) return *Found;
	if (Kind >= 3 && BaseWTex)
	{
		// 3 tuğla, 4 beton, 5 ahşap, 6 konteyner, 7 sıva, 8 asfalt, 9 parke, 10 kiremit, 11 kesme taş, 12 çim/yaprak, 13 Arnavut kaldırımı (Poly Haven CC0)
		static const TCHAR* TexN[] = { TEXT("T_brick"), TEXT("T_concrete"), TEXT("T_wood"), TEXT("T_container"), TEXT("T_plaster"), TEXT("T_asphalt"), TEXT("T_paving"), TEXT("T_roof"), TEXT("T_stone"), TEXT("T_grass"), TEXT("T_cobble"), TEXT("T_cephe"), TEXT("T_ofis"), TEXT("T_yaprak") };
		static const float TexS[] = { 260.f, 420.f, 150.f, 320.f, 380.f, 600.f, 180.f, 260.f, 320.f, 300.f, 220.f, 640.f, 600.f, 170.f };
		const int32 K = FMath::Clamp(Kind - 3, 0, 13);   // 14 pencereli cephe, 15 ofis cephesi, 16 yaprak
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(BaseWTex, this);
		if (UTexture* T = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/Gen/Tex/%s.%s"), TexN[K], TexN[K]))) M->SetTextureParameterValue(TEXT("Tex"), T);
		M->SetScalarParameterValue(TEXT("Size"), TexS[K]);
		M->SetVectorParameterValue(TEXT("Color"), C);
		M->SetScalarParameterValue(TEXT("Rough"), Rough);
		Mids.Add(Key, M);
		return M;
	}
	UMaterialInterface* Base = Kind == 1 ? BaseGlow : (Kind == 2 ? BaseWater : BaseSurf);
	FLinearColor Col = C;
	if (Kind >= 3) Col = C * 0.35f;
	if (!Base)
	{
		Base = BaseFallback;
		if (Kind == 1) Col = C * FMath::Min(1.f, 0.4f + Power * 0.1f);
	}
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
	M->SetVectorParameterValue(TEXT("Color"), Col);
	M->SetScalarParameterValue(TEXT("Rough"), Rough);
	M->SetScalarParameterValue(TEXT("Power"), Power);
	Mids.Add(Key, M);
	return M;
}

UInstancedStaticMeshComponent* ACity::Dinamik(UStaticMesh* M, FLinearColor C, int32 Kind, float Rough, float Power, bool bShadow)
{
	UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this);
	I->SetMobility(EComponentMobility::Movable);
	I->SetStaticMesh(M);
	I->SetMaterial(0, Mat(C, Kind, Rough, Power));
	I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	I->SetCastShadow(bShadow);
	I->SetupAttachment(Root);
	I->RegisterComponent();
	return I;
}

UInstancedStaticMeshComponent* ACity::Pool(UStaticMesh* M, FLinearColor C, int32 Kind, float Rough, float Power, bool bShadow)
{
	const FString Key = FString::Printf(TEXT("%s|%d|%.3f|%.3f|%.3f|%.2f|%.2f|%d|%d"), *M->GetName(), Kind, C.R, C.G, C.B, Rough, Power, bShadow ? 1 : 0, bCollide ? 1 : 0);
	if (UInstancedStaticMeshComponent** Found = Pools.Find(Key)) return *Found;
	UInstancedStaticMeshComponent* I = bHier ? NewObject<UHierarchicalInstancedStaticMeshComponent>(this) : NewObject<UInstancedStaticMeshComponent>(this);
	I->SetStaticMesh(M);
	I->SetMaterial(0, Mat(C, Kind, Rough, Power));
	if (bCollide)
	{
		I->SetCollisionProfileName(TEXT("BlockAll"));
		I->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
	else I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	I->SetCastShadow(bShadow && Kind != 1);
	I->SetupAttachment(Root);
	I->RegisterComponent();
	Pools.Add(Key, I);
	return I;
}

void ACity::Box(FVector CM, FVector SizeM, float Yaw, FLinearColor C, int32 Kind, float Rough, float Power)
{
	Shape(Cube, CM, SizeM, FRotator(0, Yaw, 0), C, Kind, Rough, Power);
}

void ACity::Shape(UStaticMesh* M, FVector CM, FVector SizeM, FRotator R, FLinearColor C, int32 Kind, float Rough, float Power)
{
	// quantise colours so instances share pools
	auto Q = [](float V) { return FMath::RoundToFloat(V * 200.f) / 200.f; };
	FLinearColor QC(Q(C.R), Q(C.G), Q(C.B), 1.f);
	Pool(M, QC, Kind, Q(Rough), FMath::RoundToFloat(Power * 4.f) / 4.f)->AddInstance(FTransform(R, (CM + FVector(0, 0, ZOfs)) * 100.f, SizeM), true);
}

void ACity::Light(FVector PosM, FLinearColor C, float Candela, float RadiusM)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetMobility(EComponentMobility::Movable);
	L->SetupAttachment(Root);
	L->RegisterComponent();
	L->SetWorldLocation(PosM * 100.f);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(Candela);
	L->SetAttenuationRadius(RadiusM * 100.f);
	L->SetLightColor(C);
	L->SetCastShadows(false);
	L->SetSourceRadius(20.f);
	L->SetVolumetricScatteringIntensity(1.6f);
}

bool ACity::IsBridge(float D) const
{
	const FVector P = AtM(D);
	return P.X > 45.f && P.X < 552.f && FMath::Abs(P.Y) < 40.f;
}

float ACity::HalfWidthAt(float D) const { return IsBridge(D) ? 13.f : 10.f; }
FVector ACity::At(float D) const { return Route->GetLocationAtDistanceAlongSpline(D * 100.f, ESplineCoordinateSpace::World); }
FVector ACity::Fwd(float D) const { return Route->GetDirectionAtDistanceAlongSpline(D * 100.f, ESplineCoordinateSpace::World); }
FVector ACity::Right(float D) const
{
	FVector F = Fwd(D); F.Z = 0; F.Normalize();
	return FVector(-F.Y, F.X, 0.f);   // UE: Y is right of X
}

void ACity::Project(const FVector& P, float& OutD, float& OutLat, FVector& OutCenter) const
{
	const float Key = Route->FindInputKeyClosestToWorldLocation(P);
	OutD = Route->GetDistanceAlongSplineAtSplineInputKey(Key) / 100.f;
	OutCenter = Route->GetLocationAtSplineInputKey(Key, ESplineCoordinateSpace::World);
	const FVector R = Right(OutD);
	FVector Dlt = P - OutCenter; Dlt.Z = 0;
	OutLat = FVector::DotProduct(Dlt, R) / 100.f;
}

void ACity::Lamp(FVector BaseM, float Yaw, bool bLight)
{
	const FLinearColor Pole(0.025f, 0.03f, 0.032f);
	const FRotator R(0, Yaw, 0);
	const FVector Out = R.Vector();
	Shape(Cyl, BaseM + FVector(0, 0, 4.3f), FVector(0.16f, 0.16f, 8.6f), FRotator::ZeroRotator, Pole, 0, 0.4f, 0.6f);
	Box(BaseM + FVector(0, 0, 8.5f) + Out * 0.8f, FVector(1.7f, 0.12f, 0.12f), Yaw, Pole, 0, 0.4f, 0.6f);
	Box(BaseM + FVector(0, 0, 8.35f) + Out * 1.55f, FVector(0.7f, 0.32f, 0.18f), Yaw, FLinearColor(1.f, 0.55f, 0.18f), 1, 0.5f, (PLATFORM_IOS || PLATFORM_ANDROID) ? 8.f : 40.f);
	Box(BaseM + FVector(0, 0, 8.6f) + Out * 1.4f, FVector(0.9f, 0.4f, 0.06f), Yaw, FLinearColor(0.8f, 0.82f, 0.86f), 0, 0.9f, 0.f); // snow cap
	if (bLight) Light(BaseM + FVector(0, 0, 7.9f) + Out * 1.55f, FLinearColor(1.f, 0.62f, 0.3f), 2600.f, 26.f);
}

void ACity::Building(FVector BaseM, float W, float D, float H, float Yaw, int32 Style)
{
	static const FLinearColor Walls[] = {
		{0.09f, 0.085f, 0.08f}, {0.14f, 0.12f, 0.1f}, {0.06f, 0.065f, 0.07f}, {0.18f, 0.15f, 0.12f}, {0.11f, 0.08f, 0.07f}
	};
	const FLinearColor Wall = Walls[Style % 5];
	const FRotator R(0, Yaw, 0);
	const FVector F = R.Vector();            // facade normal
	const FVector Rt(-F.Y, F.X, 0);
	Box(BaseM + FVector(0, 0, H * 0.5f), FVector(D, W, H), Yaw, Wall * 3.2f, (Style % 3 == 0) ? 3 : 7, 0.85f);
	Box(BaseM + FVector(0, 0, H + 0.12f), FVector(D + 0.3f, W + 0.3f, 0.24f), Yaw, FLinearColor(0.78f, 0.8f, 0.84f), 0, 0.9f); // snowy roof
	Box(BaseM + FVector(0, 0, H + 0.05f) + F * (D * 0.5f + 0.25f), FVector(0.5f, W + 0.3f, 0.35f), Yaw, Wall * 0.7f, 0, 0.8f); // cornice
	// windows
	static const FLinearColor Lit[] = { {1.f, 0.58f, 0.24f}, {1.f, 0.78f, 0.5f}, {0.62f, 0.74f, 1.f} };
	const int32 Floors = FMath::Max(1, FMath::FloorToInt((H - 1.5f) / 3.3f));
	const int32 Bays = FMath::Max(1, FMath::FloorToInt((W - 1.5f) / 3.f));
	for (int32 f = 0; f < Floors; ++f)
	{
		for (int32 b = 0; b < Bays; ++b)
		{
			const float Y = -W * 0.5f + 1.5f + (b + 0.5f) * ((W - 3.f) / Bays);
			const float Z = 2.4f + f * 3.3f;
			const FVector P = BaseM + F * (D * 0.5f + 0.03f) + Rt * Y + FVector(0, 0, Z);
			const float Roll = Rng.FRand();
			if (Roll < 0.34f)
				Box(P, FVector(0.08f, 1.25f, 1.7f), Yaw, Lit[Rng.RandRange(0, 2)], 1, 0.5f, (float)Rng.RandRange(3, 9));
			else
				Box(P, FVector(0.08f, 1.25f, 1.7f), Yaw, FLinearColor(0.01f, 0.012f, 0.015f), 0, 0.08f, 0.f);
		}
	}
}

void ACity::Mosque(FVector BaseM, float Dome, int32 Minarets, float MinH, float Yaw)
{
	const FLinearColor Stone(0.5f, 0.45f, 0.36f);
	const FLinearColor Lead(0.16f, 0.17f, 0.19f);
	const float Base = Dome * 1.6f;
	Box(BaseM + FVector(0, 0, Dome * 0.4f), FVector(Base, Base, Dome * 0.8f), Yaw, Stone, 1, 0.8f, 0.35f);
	Shape(Cyl, BaseM + FVector(0, 0, Dome * 0.95f), FVector(Dome * 1.02f, Dome * 1.02f, Dome * 0.3f), FRotator::ZeroRotator, Stone, 1, 0.8f, 0.3f);
	Shape(Sph, BaseM + FVector(0, 0, Dome * 1.1f), FVector(Dome, Dome, Dome * 0.85f), FRotator::ZeroRotator, Lead, 0, 0.35f, 0.5f);
	Shape(Sph, BaseM + FVector(0, 0, Dome * 1.12f), FVector(Dome * 1.01f, Dome * 1.01f, Dome * 0.84f), FRotator(0, 0, 0), FLinearColor(0.8f, 0.82f, 0.86f), 0, 0.9f, 0.f); // snow skin (slightly larger, top shows)
	const FRotator R(0, Yaw, 0);
	const FVector F = R.Vector(), Rt(-F.Y, F.X, 0);
	for (int32 s = -1; s <= 1; s += 2)   // half domes
		Shape(Sph, BaseM + F * (s * Dome * 0.55f) + FVector(0, 0, Dome * 0.8f), FVector(Dome * 0.6f, Dome * 0.6f, Dome * 0.5f), FRotator::ZeroRotator, Lead, 0, 0.35f, 0.5f);
	for (int32 i = 0; i < Minarets; ++i)
	{
		const float Sx = (i % 2 == 0) ? -1.f : 1.f;
		const float Sy = (i < 2) ? -1.f : 1.f;
		const FVector P = BaseM + F * (Sx * Base * 0.62f) + Rt * (Sy * Base * 0.62f);
		Shape(Cyl, P + FVector(0, 0, MinH * 0.5f), FVector(2.6f, 2.6f, MinH), FRotator::ZeroRotator, Stone, 1, 0.8f, 0.4f);
		Shape(Cyl, P + FVector(0, 0, MinH * 0.72f), FVector(3.6f, 3.6f, 0.6f), FRotator::ZeroRotator, FLinearColor(1.f, 0.85f, 0.55f), 1, 0.5f, 6.f); // lit şerefe
		Shape(Cone, P + FVector(0, 0, MinH + 4.f), FVector(2.8f, 2.8f, 8.f), FRotator::ZeroRotator, Lead, 0, 0.35f, 0.5f);
	}
	Light(BaseM + FVector(0, 0, Dome * 2.2f), FLinearColor(1.f, 0.82f, 0.55f), 9000.f, Dome * 3.f);
}

void ACity::Ferry(FVector CM, float Yaw)
{
	const FRotator R(0, Yaw, 0);
	const FVector F = R.Vector(), Rt(-F.Y, F.X, 0);
	Box(CM + FVector(0, 0, 1.2f), FVector(46, 11, 3.6f), Yaw, FLinearColor(0.55f, 0.55f, 0.52f), 0, 0.5f);
	Box(CM + FVector(0, 0, 4.6f), FVector(34, 9.5f, 3.2f), Yaw, FLinearColor(0.6f, 0.6f, 0.58f), 0, 0.5f);
	for (int32 s = -1; s <= 1; s += 2)
		Box(CM + FVector(0, 0, 4.7f) + Rt * (s * 4.8f), FVector(30, 0.1f, 1.1f), Yaw, FLinearColor(1.f, 0.75f, 0.45f), 1, 0.5f, 6.f);
	Shape(Cyl, CM + FVector(0, 0, 8.5f), FVector(2.2f, 2.2f, 5.f), FRotator::ZeroRotator, FLinearColor(0.03f, 0.03f, 0.03f), 0, 0.5f);
	Box(CM + FVector(0, 0, 6.3f), FVector(34.5f, 10, 0.12f), Yaw, FLinearColor(0.8f, 0.82f, 0.86f), 0, 0.9f);
	Light(CM + FVector(0, 0, 7.f), FLinearColor(1.f, 0.75f, 0.45f), 1500.f, 30.f);
}

FString ACity::Urun(int32 Sira)
{
	// yalnız mağazada yayınlanmış ürünler (www/vitrin.js URUNLER) ve markanın adı
	static const TCHAR* Ad[] = { TEXT("Mr. Anduv!"), TEXT("Kaptan Mecit"), TEXT("Champion Battle Manager"), TEXT("Kervan Yolu"), TEXT("Malazgirt Akıncıları"), TEXT("Kurt Yolu"),
		TEXT("Tamga Yolu"), TEXT("Karagöz ile Hacivat"), TEXT("Yokuş Yolu"), TEXT("Yel Kanadı"), TEXT("Dönen Sofra"), TEXT("Nutuk Salonu"), TEXT("Yaşam Rehberi") };
	constexpr int32 N = UE_ARRAY_COUNT(Ad);
	// haritada ürün sayısından az pano var: sıra her açılışta başka üründen başlar; otomatik denemede hep baştan (-KvPano=n ile seçilir)
	static const int32 Bas = []() { int32 B = 0; FString Y; if (!FParse::Value(FCommandLine::Get(), TEXT("KvPano="), B) && !FParse::Value(FCommandLine::Get(), TEXT("autoshot="), Y)) B = (int32)(FPlatformTime::Cycles() % N); return FMath::Max(0, B); }();
	return Ad[(Bas + Sira) % N];
}

void ACity::Board(FVector BaseM, float Yaw, const FString& Text)
{
	const FRotator R(0, Yaw, 0);
	const FVector F = R.Vector(), Rt(-F.Y, F.X, 0);
	const FLinearColor Pole(0.03f, 0.03f, 0.035f);
	for (int32 s = -1; s <= 1; s += 2)
		Shape(Cyl, BaseM + Rt * (s * 3.2f) + FVector(0, 0, 2.5f), FVector(0.25f, 0.25f, 5.f), FRotator::ZeroRotator, Pole, 0, 0.4f, 0.6f);
	Box(BaseM + FVector(0, 0, 6.4f), FVector(0.3f, 9.f, 3.6f), Yaw, FLinearColor(0.95f, 0.9f, 0.78f), 1, 0.5f, 3.f);
	Box(BaseM + FVector(0, 0, 8.3f), FVector(0.5f, 9.3f, 0.18f), Yaw, FLinearColor(0.8f, 0.82f, 0.86f), 0, 0.9f);
	UTextRenderComponent* T = NewObject<UTextRenderComponent>(this); LevhaYazisi(T);
	T->SetupAttachment(Root);
	T->RegisterComponent();
	T->SetWorldLocation((BaseM + FVector(0, 0, 6.4f) + F * 0.2f) * 100.f);
	T->SetWorldRotation(R);
	T->SetText(FText::FromString(Text));
	T->SetHorizontalAlignment(EHTA_Center);
	T->SetVerticalAlignment(EVRTA_TextCenter);
	T->SetWorldSize(110.f);
	T->SetTextRenderColor(FColor::Black);
	// pano 9 × 3,6 m: sığmayan ad ortaya en yakın boşluktan iki satıra bölünür, yine sığmazsa küçülür
	if (T->GetTextLocalSize().Y > 840.f)
	{
		int32 Kes = INDEX_NONE; for (int32 k = 0; k < Text.Len(); ++k) if (Text[k] == TEXT(' ') && (Kes == INDEX_NONE || FMath::Abs(k * 2 - Text.Len()) < FMath::Abs(Kes * 2 - Text.Len()))) Kes = k;
		if (Kes != INDEX_NONE) T->SetText(FText::FromString(Text.Left(Kes) + TEXT("\n") + Text.Mid(Kes + 1)));
		const FVector B = T->GetTextLocalSize(); T->SetWorldSize(110.f * FMath::Min3(1.f, 840.f / FMath::Max(1.f, (float)B.Y), 330.f / FMath::Max(1.f, (float)B.Z)));
	}
	{ const FVector B = T->GetTextLocalSize(); UE_LOG(LogTemp, Warning, TEXT("PANO yazi %s: %.1f x %.1f m (9 x 3,6)"), *Text, B.Y / 100.f, B.Z / 100.f); }
}

void ACity::LoadBase()
{
	Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Sph = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	BaseSurf = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/M_Surface.M_Surface"));
	BaseGlow = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/M_Glow.M_Glow"));
	BaseWater = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/M_Water.M_Water"));
	BaseFallback = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	BaseWTex = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/M_WTex.M_WTex"));
	UE_LOG(LogTemp, Log, TEXT("AYAZ materials surf=%d glow=%d water=%d"), BaseSurf != nullptr, BaseGlow != nullptr, BaseWater != nullptr);
}

void ACity::BuildAll()
{
	LoadBase();

	// ---- route
	Route->ClearSplinePoints(false);
	for (const FVector& P : GRoute) Route->AddSplinePoint(P * 100.f, ESplineCoordinateSpace::World, false);
	Route->SetClosedLoop(false, false);
	Route->UpdateSpline();
	Len = Route->GetSplineLength() / 100.f;
	for (float D = 0; D < Len; D += 2.f) if (IsBridge(D)) BridgeEndD = D;

	// ---- sky, moon, fog, post
	UDirectionalLightComponent* Moon = NewObject<UDirectionalLightComponent>(this);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetupAttachment(Root);
	Moon->RegisterComponent();
	Moon->SetWorldRotation(FRotator(-28.f, 125.f, 0.f));
	Moon->SetIntensity(0.35f);
	Moon->SetLightColor(FLinearColor(0.55f, 0.66f, 1.f));
	Moon->SetAtmosphereSunLight(true);

	USkyAtmosphereComponent* Atmo = NewObject<USkyAtmosphereComponent>(this);
	Atmo->SetupAttachment(Root);
	Atmo->RegisterComponent();

	USkyLightComponent* Sky = NewObject<USkyLightComponent>(this);
	Sky->SetMobility(EComponentMobility::Movable);
	Sky->bRealTimeCapture = true;
	Sky->SetupAttachment(Root);
	Sky->RegisterComponent();
	Sky->SetIntensity(1.5f);

	Fog = NewObject<UExponentialHeightFogComponent>(this);
	Fog->SetupAttachment(Root);
	Fog->RegisterComponent();
	const bool bMobile = PLATFORM_IOS || PLATFORM_ANDROID;
	Fog->SetFogDensity(bMobile ? 0.009f : 0.035f);
	Fog->SetFogHeightFalloff(0.12f);
	Fog->SetFogInscatteringColor(bMobile ? FLinearColor(0.012f, 0.016f, 0.03f) : FLinearColor(0.05f, 0.07f, 0.11f));
	Fog->SetStartDistance(600.f);
	Fog->SetVolumetricFog(true);
	Fog->SetVolumetricFogScatteringDistribution(0.55f);
	Fog->SetVolumetricFogExtinctionScale(1.6f);

	UPostProcessComponent* PP = NewObject<UPostProcessComponent>(this);
	PP->SetupAttachment(Root);
	PP->bUnbound = true;
	FPostProcessSettings& S = PP->Settings;
	S.bOverride_AutoExposureMethod = true; S.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
	S.bOverride_AutoExposureMinBrightness = true; S.AutoExposureMinBrightness = -3.f;
	S.bOverride_AutoExposureMaxBrightness = true; S.AutoExposureMaxBrightness = 1.5f;
	S.bOverride_AutoExposureBias = true; S.AutoExposureBias = bMobile ? -0.8f : 0.3f;
	S.bOverride_BloomIntensity = true; S.BloomIntensity = bMobile ? 0.45f : 1.1f;
	S.bOverride_VignetteIntensity = true; S.VignetteIntensity = 0.6f;
	S.bOverride_FilmGrainIntensity = true; S.FilmGrainIntensity = 0.22f;
	S.bOverride_SceneFringeIntensity = true; S.SceneFringeIntensity = 0.7f;
	S.bOverride_ColorSaturation = true; S.ColorSaturation = FVector4(0.82f, 0.85f, 0.95f, 0.85f);
	S.bOverride_ColorContrast = true; S.ColorContrast = FVector4(1.12f, 1.12f, 1.12f, 1.1f);
	S.bOverride_WhiteTemp = true; S.WhiteTemp = 7200.f;
	S.bOverride_MotionBlurAmount = true; S.MotionBlurAmount = 0.35f;
	PP->RegisterComponent();

	// ---- water and land masses
	Box(FVector(0, 0, -5), FVector(14000, 14000, 10), 0, FLinearColor(0.004f, 0.008f, 0.012f), 2, 0.07f);
	const FLinearColor Ground(0.05f, 0.05f, 0.055f), SnowC(0.78f, 0.8f, 0.85f);
	Box(FVector(-740, -900, -3.6f), FVector(1560, 3200, 13), 0, Ground, 0, 0.9f);       // Eminönü / tarihi yarımada
	Box(FVector(1290, -1300, -3.6f), FVector(1460, 2560, 13), 0, Ground, 0, 0.9f);      // Karaköy batısı
	Box(FVector(660, 10, -3.6f), FVector(240, 110, 13), 0, Ground, 0, 0.9f);            // köprü ayağı
	Box(FVector(-2100, 2800, -3.f), FVector(1200, 4400, 14), 0, Ground, 0, 0.9f);       // Anadolu yakası

	// ---- road
	for (float D = 0; D < Len; D += 4.f)
	{
		const FVector C = AtM(D), F = Fwd(D), R = Right(D);
		const float Yaw = F.Rotation().Yaw;
		const float HW = HalfWidthAt(D);
		const bool bBridge = IsBridge(D);
		const int32 Step = FMath::RoundToInt(D / 4.f);
		Box(C - FVector(0, 0, 0.25f), FVector(4.5f, HW * 2.f, 0.5f), Yaw, FLinearColor(0.018f, 0.019f, 0.022f), 0, 0.22f);
		Box(C + FVector(0, 0, 0.012f) + R * 0.18f, FVector(4.5f, 0.12f, 0.03f), Yaw, FLinearColor(0.5f, 0.5f, 0.46f), 0, 0.5f);
		Box(C + FVector(0, 0, 0.012f) - R * 0.18f, FVector(4.5f, 0.12f, 0.03f), Yaw, FLinearColor(0.5f, 0.5f, 0.46f), 0, 0.5f);
		if (Step % 3 == 0)
			for (int32 s = -1; s <= 1; s += 2)
				Box(C + FVector(0, 0, 0.012f) + R * (s * 4.1f), FVector(2.6f, 0.14f, 0.03f), Yaw, FLinearColor(0.5f, 0.5f, 0.46f), 0, 0.5f);
		for (int32 s = -1; s <= 1; s += 2)
		{
			Box(C + R * (s * (HW + 0.12f)) + FVector(0, 0, 0.1f), FVector(4.5f, 0.25f, 0.4f), Yaw, FLinearColor(0.2f, 0.2f, 0.21f), 0, 0.7f);
			Box(C + R * (s * (HW + 2.4f)) + FVector(0, 0, 0.05f), FVector(4.5f, 4.5f, 0.5f), Yaw, FLinearColor(0.75f, 0.76f, 0.8f), 4, 0.85f);
			if (Rng.FRand() < 0.8f)
			{
				const float H = Rng.FRandRange(0.15f, 0.5f);
				Box(C + R * (s * (HW + 0.6f)) + FVector(0, 0, H * 0.5f), FVector(Rng.FRandRange(2.f, 4.5f), Rng.FRandRange(0.6f, 1.1f), H), Yaw + Rng.FRandRange(-4, 4), SnowC, 0, 0.9f);
			}
			if (bBridge)
			{
				const float RL = HW + 4.7f;
				Box(C + R * (s * RL) + FVector(0, 0, 1.15f), FVector(4.5f, 0.09f, 0.09f), Yaw, FLinearColor(0.1f, 0.14f, 0.16f), 0, 0.35f, 0.7f);
				Box(C + R * (s * RL) + FVector(0, 0, 0.65f), FVector(4.5f, 0.06f, 0.06f), Yaw, FLinearColor(0.1f, 0.14f, 0.16f), 0, 0.35f, 0.7f);
				Box(C + R * (s * RL) + FVector(0, 0, 1.23f), FVector(4.5f, 0.16f, 0.06f), Yaw, SnowC, 0, 0.9f);
				Box(C + R * (s * RL) + FVector(0, 0, 0.6f), FVector(0.08f, 0.08f, 1.2f), Yaw, FLinearColor(0.1f, 0.14f, 0.16f), 0, 0.35f, 0.7f);
				// deck + lower-deck restaurants
				if (s < 0) Box(C - FVector(0, 0, 1.9f), FVector(4.5f, HW * 2.f + 10.f, 3.2f), Yaw, FLinearColor(0.09f, 0.09f, 0.1f), 0, 0.8f);
				Box(C + R * (s * (HW + 1.5f)) - FVector(0, 0, 5.6f), FVector(4.5f, 6.f, 3.8f), Yaw, FLinearColor(0.05f, 0.05f, 0.055f), 0, 0.8f);
				if (Step % 2 == 0)
					Box(C + R * (s * (HW + 4.53f)) - FVector(0, 0, 5.7f), FVector(3.2f, 0.06f, 1.7f), Yaw, FLinearColor(1.f, 0.56f, 0.22f), 1, 0.5f, 7.f);
				if (Step % 11 == 0)
					Shape(Cyl, C + R * (s * 8.f) - FVector(0, 0, 8.f), FVector(3.2f, 3.2f, 12.f), FRotator::ZeroRotator, FLinearColor(0.08f, 0.08f, 0.085f), 0, 0.8f);
				if (Step % 6 == 0 && s > 0)
					Light(C + R * (s * (HW + 6.f)) - FVector(0, 0, 5.f), FLinearColor(1.f, 0.6f, 0.3f), 900.f, 14.f);
			}
			else if (D > BridgeEndD && s > 0 && C.Y > 60.f)
			{
				// quay wall on the sea side
				Box(C + R * (HW + 5.2f) - FVector(0, 0, 2.2f), FVector(4.5f, 1.2f, 5.f), Yaw, FLinearColor(0.5f, 0.47f, 0.44f), 3, 0.9f);
				if (Step % 3 == 0)
					Shape(Cyl, C + R * (HW + 4.2f) + FVector(0, 0, 0.6f), FVector(0.35f, 0.35f, 0.6f), FRotator::ZeroRotator, FLinearColor(0.03f, 0.03f, 0.03f), 0, 0.4f, 0.5f);
			}
		}
		if (Step % 8 == 0)
		{
			for (int32 s = -1; s <= 1; s += 2)
			{
				const FVector Base = C + R * (s * (HW + 3.4f)) + FVector(0, 0, 0.3f);
				Lamp(Base, (-R * s).Rotation().Yaw, (Step / 8 + (s > 0 ? 1 : 0)) % 2 == 0);
			}
		}
		// land strip north of the coast road
		if (D > BridgeEndD - 20.f && C.Y > 20.f)
		{
			const FVector LC = C - R * (HW + 4.8f + 300.f);
			Box(FVector(LC.X, LC.Y, -3.6f + C.Z - 3.f), FVector(4.6f, 600.f, 13.f), Yaw, Ground, 0, 0.9f);
		}
	}

	// ---- coast-side buildings (Tophane, Fındıklı, Kabataş)
	int32 Idx = 0;
	for (float D = BridgeEndD + 40.f; D < Len - 10.f; D += Rng.FRandRange(20.f, 27.f))
	{
		const FVector C = AtM(D), R = Right(D);
		const float HW = HalfWidthAt(D);
		const float Yaw = R.Rotation().Yaw;
		const float W = Rng.FRandRange(16.f, 22.f), Dp = Rng.FRandRange(12.f, 18.f);
		Building(C - R * (HW + 6.f + Dp * 0.5f) + FVector(0, 0, 0.3f), W, Dp, Rng.FRandRange(11.f, 24.f), Yaw, Idx++);
		const float D2 = Rng.FRandRange(14.f, 20.f);
		Building(C - R * (HW + 12.f + Dp + D2 * 0.5f) + FVector(0, 0, 3.f), W + 2.f, D2, Rng.FRandRange(20.f, 34.f), Yaw, Idx++);
		Building(C - R * (HW + 60.f + Rng.FRandRange(0.f, 60.f)) + FVector(0, 0, 14.f), Rng.FRandRange(18.f, 30.f), 20.f, Rng.FRandRange(18.f, 40.f), Yaw, Idx++);
	}
	{
		auto LeftOf = [this](float D, float Off) { return AtM(D) - Right(D) * (HalfWidthAt(D) + Off); };
		Mosque(LeftOf(BridgeEndD + 330.f, 40.f) + FVector(0, 0, 0.3f), 16.f, 1, 32.f, 0);   // Kılıç Ali Paşa
		Mosque(LeftOf(BridgeEndD + 640.f, 36.f) + FVector(0, 0, 0.3f), 12.f, 2, 34.f, 0);   // Nusretiye
		Mosque(AtM(Len - 8.f) + Right(Len - 8.f) * 42.f + FVector(0, 0, 0.3f), 13.f, 2, 30.f, 0); // Dolmabahçe (Kabataş sahili)
		Box(AtM(Len - 8.f) + Right(Len - 8.f) * 42.f - FVector(0, 0, 2.f), FVector(60, 60, 5), 0, Ground, 0, 0.9f);
		for (int32 i = 0; i < 5; ++i)
		{
			const float D = BridgeEndD + 120.f + i * 330.f;
			Board(LeftOf(D, 5.f) + FVector(0, 0, 0.3f), Right(D).Rotation().Yaw, Urun(i));
		}
		// finish gantry at Kabataş
		const float FD = Len - 35.f;
		const FVector FC = AtM(FD), FR = Right(FD);
		const float FY = Fwd(FD).Rotation().Yaw;
		for (int32 s = -1; s <= 1; s += 2)
			Shape(Cyl, FC + FR * (s * 11.5f) + FVector(0, 0, 3.5f), FVector(0.45f, 0.45f, 7.f), FRotator::ZeroRotator, FLinearColor(0.03f, 0.03f, 0.035f), 0, 0.4f, 0.6f);
		Box(FC + FVector(0, 0, 7.1f), FVector(0.6f, 23.5f, 0.6f), FY, FLinearColor(1.f, 0.45f, 0.12f), 1, 0.5f, 14.f);
	}

	// ---- Karaköy / Galata
	Box(FVector(820, -260, 9), FVector(320, 340, 13), 0, Ground, 0, 0.9f);
	{
		const FVector GT(820, -260, 15.5f);
		const FLinearColor Stone(0.45f, 0.4f, 0.33f);
		Shape(Cyl, GT + FVector(0, 0, 24), FVector(16, 16, 48), FRotator::ZeroRotator, Stone, 1, 0.8f, 0.35f);
		Shape(Cyl, GT + FVector(0, 0, 49), FVector(17, 17, 2.4f), FRotator::ZeroRotator, FLinearColor(1.f, 0.72f, 0.4f), 1, 0.5f, 9.f);
		Shape(Cone, GT + FVector(0, 0, 58.5f), FVector(17.5f, 17.5f, 17.f), FRotator::ZeroRotator, FLinearColor(0.12f, 0.13f, 0.15f), 0, 0.4f, 0.5f);
		Shape(Cone, GT + FVector(0, 0, 59.f), FVector(17.6f, 17.6f, 16.5f), FRotator::ZeroRotator, FLinearColor(0.75f, 0.78f, 0.84f), 0, 0.9f);
		Light(GT + FVector(0, 0, 46), FLinearColor(1.f, 0.75f, 0.45f), 30000.f, 60.f);
	}
	for (int32 i = 0; i < 70; ++i)
	{
		const FVector P(Rng.FRandRange(590.f, 1150.f), Rng.FRandRange(-700.f, -40.f), 3.f);
		if (FVector::Dist2D(P, FVector(820, -260, 0)) < 40.f) continue;
		const float Z = (P.X > 660 && P.X < 980 && P.Y > -430 && P.Y < -90) ? 15.5f : 3.f;
		Building(FVector(P.X, P.Y, Z), Rng.FRandRange(14, 24), Rng.FRandRange(12, 20), Rng.FRandRange(10, 30), (Rng.RandRange(0, 3)) * 90.f + 180.f, i);
	}

	// ---- Eminönü, Yeni Cami, Süleymaniye
	Mosque(FVector(-75, -150, 3), 17.f, 2, 40.f, 0);
	Box(FVector(-560, -820, 18), FVector(460, 600, 32), 0, Ground, 0, 0.9f);
	Mosque(FVector(-560, -820, 34), 27.f, 4, 62.f, 0);
	for (int32 i = 0; i < 110; ++i)
	{
		const FVector P(Rng.FRandRange(-1100.f, -60.f), Rng.FRandRange(-1600.f, 600.f), 3.f);
		if (FVector::Dist2D(P, FVector(-75, -150, 0)) < 55.f || FMath::Abs(P.Y) < 30.f) continue;
		const bool bHill = P.X > -790 && P.X < -330 && P.Y > -1120 && P.Y < -520;
		if (bHill && FVector::Dist2D(P, FVector(-560, -820, 0)) < 80.f) continue;
		Building(FVector(P.X, P.Y, bHill ? 34.f : 3.f), Rng.FRandRange(14, 26), Rng.FRandRange(12, 22), Rng.FRandRange(10, 26), Rng.RandRange(0, 3) * 90.f, i + 7);
	}

	// ---- Asian side city lights and Kız Kulesi
	for (int32 i = 0; i < 900; ++i)
	{
		const FVector P(Rng.FRandRange(-2650.f, -1520.f), Rng.FRandRange(700.f, 5000.f), Rng.FRandRange(4.f, 40.f));
		if (Rng.FRand() < 0.55f)
			Box(P, FVector(2, 2, 2.5f), 0, Rng.FRand() < 0.7f ? FLinearColor(1.f, 0.6f, 0.28f) : FLinearColor(0.7f, 0.8f, 1.f), 1, 0.5f, (float)Rng.RandRange(6, 18));
		else
			Box(P - FVector(0, 0, P.Z * 0.5f), FVector(Rng.FRandRange(12, 30), Rng.FRandRange(12, 30), P.Z), 0, FLinearColor(0.03f, 0.03f, 0.035f), 0, 0.9f);
	}
	Box(FVector(-1150, 2350, 1.5f), FVector(28, 22, 6), 0, FLinearColor(0.4f, 0.37f, 0.32f), 1, 0.8f, 0.3f);
	Shape(Cyl, FVector(-1150, 2350, 12), FVector(7, 7, 16), FRotator::ZeroRotator, FLinearColor(0.45f, 0.42f, 0.36f), 1, 0.8f, 0.6f);
	Shape(Cone, FVector(-1150, 2350, 23), FVector(7.5f, 7.5f, 6), FRotator::ZeroRotator, FLinearColor(0.12f, 0.13f, 0.15f), 0, 0.4f, 0.5f);
	Light(FVector(-1150, 2350, 22), FLinearColor(1.f, 0.8f, 0.5f), 20000.f, 50.f);

	// ---- ferries
	Ferry(FVector(25, 170, 0), 90.f);
	Ferry(FVector(560, 160, 0), 180.f);
	Ferry(FVector(320, 900, 0), 30.f);
	Ferry(FVector(-300, 1500, 0), -60.f);

	// ---- falling snow
	SnowISM = NewObject<UInstancedStaticMeshComponent>(this);
	SnowISM->SetStaticMesh(Sph);
	SnowISM->SetMaterial(0, Mat(FLinearColor(0.85f, 0.9f, 1.f), 1, 0.5f, (PLATFORM_IOS || PLATFORM_ANDROID) ? 8.f : 1.6f));
	SnowISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SnowISM->SetCastShadow(false);
	SnowISM->SetupAttachment(Root);
	SnowISM->RegisterComponent();
	const int32 NF = 2600;
	Flakes.SetNum(NF);
	FlakeXf.SetNum(NF);
	for (int32 i = 0; i < NF; ++i)
	{
		Flakes[i] = FVector(Rng.FRandRange(-3000, 3000), Rng.FRandRange(-3000, 3000), Rng.FRandRange(-600, 1600));
		const float Sz = Rng.FRandRange(0.035f, 0.075f);
		FlakeXf[i] = FTransform(FRotator::ZeroRotator, Flakes[i], FVector(Sz));
		SnowISM->AddInstance(FlakeXf[i], true);
	}
	UE_LOG(LogTemp, Log, TEXT("AYAZ city built: len=%.0fm bridgeEnd=%.0f pools=%d"), Len, BridgeEndD, Pools.Num());
}

void ACity::TickSnow(const FVector& Cam, float Dt)
{
	if (!SnowISM) return;
	static float Tm = 0.f;
	Tm += Dt;
	const FVector Wind(140.f + 60.f * FMath::Sin(Tm * 0.3f), 90.f, -170.f);
	for (int32 i = 0; i < Flakes.Num(); ++i)
	{
		FVector& P = Flakes[i];
		P += (Wind + FVector(FMath::Sin(Tm * 1.3f + i) * 35.f, FMath::Cos(Tm * 1.1f + i * 0.7f) * 35.f, 0.f)) * Dt;
		FVector Rel = P - Cam;
		if (Rel.X < -3000) P.X += 6000; else if (Rel.X > 3000) P.X -= 6000;
		if (Rel.Y < -3000) P.Y += 6000; else if (Rel.Y > 3000) P.Y -= 6000;
		if (Rel.Z < -700) P.Z += 2300; else if (Rel.Z > 1600) P.Z -= 2300;
		FlakeXf[i].SetLocation(P);
	}
	SnowISM->BatchUpdateInstancesTransforms(0, FlakeXf, true, true, true);
}
