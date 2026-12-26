// Şehir Turu ağaçları: dört tür (çınar, servi, fıstık çamı, erguvan), her türden iki biçim. Örgü ve yaprak dokusu açılışta kurulur; gövde kabuğu taranmış dokudur
// (Poly Haven, CC0). Her örgünün üç ayrıntı düzeyi var: uzaktaki ağaç 10-16 yaprak kartına iner. Küre yapraklı eski ağaç yalnız malzeme bulunamazsa ya da -KvKureAgac ile çizilir.
#include "Tur.h"
#include "AyazGame.h"
#include "Camera/CameraActor.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "MeshDescriptionBuilder.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"
#include "TextureResource.h"
#include "UnrealClient.h"

namespace
{
	constexpr int32 GKaro = 512, GDoku = GKaro * 2;   // 2 × 2: geniş yaprak, servi, çam iğnesi, erguvan

	struct FYaprakDoku
	{
		TArray<FLinearColor> P;   // RGB + örtü
		FYaprakDoku() { P.Init(FLinearColor(0, 0, 0, 0), GDoku * GDoku); }
		// bir yaprak: Kok'tan Aci yönüne Boy × En piksel; damar açık, kenar koyu
		void Yaprak(int32 K, FVector2D Kok, float Aci, float Boy, float En, const FLinearColor& C, float Us)
		{
			const FVector2D D(FMath::Cos(Aci), FMath::Sin(Aci)), N(-D.Y, D.X), Uc = Kok + D * Boy;
			const int32 X0 = FMath::Max(2, (int32)(FMath::Min(Kok.X, Uc.X) - En)), X1 = FMath::Min(GKaro - 3, (int32)(FMath::Max(Kok.X, Uc.X) + En));
			const int32 Y0 = FMath::Max(2, (int32)(FMath::Min(Kok.Y, Uc.Y) - En)), Y1 = FMath::Min(GKaro - 3, (int32)(FMath::Max(Kok.Y, Uc.Y) + En));
			for (int32 y = Y0; y <= Y1; ++y) for (int32 x = X0; x <= X1; ++x)
			{
				const FVector2D V = FVector2D(x, y) - Kok; const float T = FVector2D::DotProduct(V, D) / Boy, U = FMath::Abs(FVector2D::DotProduct(V, N));
				if (T <= 0.f || T >= 1.f) continue;
				const float Yar = En * 0.5f * FMath::Pow(FMath::Sin(PI * FMath::Pow(T, 0.8f)), Us);
				const float A = FMath::Clamp(Yar - U + 0.5f, 0.f, 1.f); if (A <= 0.f) continue;
				const float Is = (0.8f + 0.25f * T) * (1.f - 0.25f * U / FMath::Max(1.f, Yar)) * (U < 1.f && En > 8.f ? 1.25f : 1.f);
				FLinearColor& Q = P[(y + (K / 2) * GKaro) * GDoku + x + (K % 2) * GKaro];
				const float Es = Q.A; Q = FMath::Lerp(Q, C * Is, A); Q.A = FMath::Max(Es, A);
			}
		}
	};

	UTexture2D* DokuYap(const TArray<FLinearColor>& P, bool bOrtu)
	{
		UTexture2D* T = UTexture2D::CreateTransient(GDoku, GDoku, PF_B8G8R8A8); if (!T) return nullptr;
		T->SRGB = !bOrtu; T->Filter = TF_Trilinear; T->AddressX = T->AddressY = TA_Clamp;
		TArray<FLinearColor> M = P; int32 B = GDoku;
		for (int32 m = 0; ; ++m)
		{
			TArray<FColor> C; C.SetNumUninitialized(B * B);
			// uzakta yaprak örtüsü ortalamada erir ve ağaç çıplak kalır: örtü her düzeyde biraz güçlendirilir
			for (int32 i = 0; i < B * B; ++i) { const uint8 A = (uint8)FMath::Clamp(M[i].A * (1.f + 0.22f * m) * 255.f, 0.f, 255.f); C[i] = bOrtu ? FColor(A, A, A, 255) : FLinearColor(M[i].R, M[i].G, M[i].B, 1.f).ToFColor(true); }
			FTexturePlatformData* Pd = T->GetPlatformData();
			if (m > 0) { FTexture2DMipMap* Mp = new FTexture2DMipMap(B, B); Pd->Mips.Add(Mp); }
			FTexture2DMipMap& Mp = Pd->Mips[m];
			Mp.BulkData.Lock(LOCK_READ_WRITE); FMemory::Memcpy(Mp.BulkData.Realloc(B * B * 4), C.GetData(), B * B * 4); Mp.BulkData.Unlock();
			if (B <= 8) break;
			TArray<FLinearColor> Y; const int32 H = B / 2; Y.SetNumUninitialized(H * H);
			for (int32 y = 0; y < H; ++y) for (int32 x = 0; x < H; ++x) Y[y * H + x] = (M[y * 2 * B + x * 2] + M[y * 2 * B + x * 2 + 1] + M[(y * 2 + 1) * B + x * 2] + M[(y * 2 + 1) * B + x * 2 + 1]) * 0.25f;
			M = MoveTemp(Y); B = H;
		}
		T->UpdateResource();
		return T;
	}

	void YaprakCiz(FYaprakDoku& Dk)
	{
		FRandomStream R(1923);
		auto Yer = [&](float Yr) { const float A = R.FRandRange(0.f, 6.283f), D = Yr * FMath::Sqrt(R.FRand()); return FVector2D(256.f + D * FMath::Cos(A), 256.f + D * FMath::Sin(A)); };
		for (int32 k = 0; k < 170; ++k)   // çınar: geniş yaprak, dıştan içe
		{
			const FVector2D K = Yer(200.f); const float Is = FMath::Lerp(0.55f, 1.15f, k / 170.f) * R.FRandRange(0.85f, 1.15f);
			Dk.Yaprak(0, K, R.FRandRange(0.f, 6.283f), R.FRandRange(44.f, 66.f), R.FRandRange(24.f, 34.f), FLinearColor(0.085f * R.FRandRange(0.8f, 1.5f), 0.16f, 0.035f) * Is, 0.75f);
		}
		for (int32 k = 0; k < 520; ++k)   // servi: yukarı bakan ince pullu sürgünler (doku ters: yukarı -Y)
		{
			const FVector2D K = Yer(205.f); const float Is = FMath::Lerp(0.5f, 1.2f, k / 520.f);
			Dk.Yaprak(1, K, -HALF_PI + R.FRandRange(-0.45f, 0.45f), R.FRandRange(40.f, 80.f), R.FRandRange(6.f, 10.f), FLinearColor(0.055f, 0.11f, 0.042f) * Is, 0.6f);
		}
		for (int32 k = 0; k < 46; ++k)   // çam: iğne demetleri
		{
			const FVector2D K = Yer(185.f); const float Is = FMath::Lerp(0.55f, 1.2f, k / 46.f);
			for (int32 i = 0; i < 46; ++i) Dk.Yaprak(2, K, R.FRandRange(0.f, 6.283f), R.FRandRange(38.f, 62.f), R.FRandRange(3.f, 4.6f), FLinearColor(0.06f, 0.115f, 0.03f) * Is * R.FRandRange(0.8f, 1.2f), 0.35f);
		}
		for (int32 k = 0; k < 330; ++k)   // erguvan: pembe-mor çiçek salkımları, arada birkaç taze yaprak
		{
			const FVector2D K = Yer(205.f); const float Is = FMath::Lerp(0.6f, 1.2f, k / 330.f), A0 = R.FRandRange(0.f, 6.283f);
			if (k % 14 == 0) { Dk.Yaprak(3, K, A0, 34.f, 26.f, FLinearColor(0.09f, 0.16f, 0.04f) * Is, 0.7f); continue; }
			for (int32 i = 0; i < 5; ++i) Dk.Yaprak(3, K, A0 + i * 1.257f, R.FRandRange(13.f, 19.f), 11.f, FLinearColor(0.42f, 0.09f, 0.24f) * Is * R.FRandRange(0.85f, 1.15f), 0.6f);
		}
		// boş yerlerin rengi: karonun ortalaması (küçük düzeylerde siyah kenar olmasın)
		for (int32 K = 0; K < 4; ++K)
		{
			FLinearColor T(0, 0, 0, 0); float N = 0.f;
			auto Q = [&](int32 x, int32 y) -> FLinearColor& { return Dk.P[(y + (K / 2) * GKaro) * GDoku + x + (K % 2) * GKaro]; };
			for (int32 y = 0; y < GKaro; y += 2) for (int32 x = 0; x < GKaro; x += 2) if (Q(x, y).A > 0.5f) { T += Q(x, y); N += 1.f; }
			T = T * (1.f / FMath::Max(1.f, N));
			for (int32 y = 0; y < GKaro; ++y) for (int32 x = 0; x < GKaro; ++x) { FLinearColor& C = Q(x, y); const float A = C.A; C = FMath::Lerp(FLinearColor(T.R, T.G, T.B), C, A); C.A = A; }
		}
	}

	struct FOrgu
	{
		FMeshDescription D; FMeshDescriptionBuilder B; FPolygonGroupID Kb, Yp; int32 Ucgen = 0;
		FOrgu() { FStaticMeshAttributes A(D); A.Register(); B.SetMeshDescription(&D); B.SetNumUVLayers(1); Kb = B.AppendPolygonGroup(TEXT("Kabuk")); Yp = B.AppendPolygonGroup(TEXT("Yaprak")); }
		FVertexInstanceID Kose(const FVector& P, const FVector& N, const FVector& T, const FVector2D& Uv)
		{
			const FVertexInstanceID I = B.AppendInstance(B.AppendVertex(P * 100.f)); B.SetInstanceTangentSpace(I, N, T, 1.f); B.SetInstanceUV(I, Uv, 0); B.SetInstanceColor(I, FVector4f(1, 1, 1, 1)); return I;
		}
		void Dal(const FVector& A, const FVector& C, float R0, float R1, int32 Yan)
		{
			const FVector Dy = (C - A).GetSafeNormal(); FVector X, Y; Dy.FindBestAxisVectors(X, Y); const float Boy = (C - A).Size();
			TArray<FVertexInstanceID> V;
			for (int32 k = 0; k <= Yan; ++k)
			{
				const float Ac = 2.f * PI * k / Yan; const FVector N = X * FMath::Cos(Ac) + Y * FMath::Sin(Ac);
				V.Add(Kose(A + N * R0, N, Dy, FVector2D((float)k / Yan, 0.f))); V.Add(Kose(C + N * R1, N, Dy, FVector2D((float)k / Yan, Boy * 0.5f)));
			}
			const bool bDuz = FVector::DotProduct(FVector::CrossProduct(X, Dy), X * 0.f + Y) < 0.f;   // yüz dışarı baksın
			for (int32 k = 0; k < Yan; ++k)
			{
				const FVertexInstanceID a = V[k * 2], b = V[k * 2 + 1], c = V[k * 2 + 2], d = V[k * 2 + 3];
				if (bDuz) { B.AppendTriangle(a, b, c, Kb); B.AppendTriangle(c, b, d, Kb); } else { B.AppendTriangle(a, c, b, Kb); B.AppendTriangle(c, d, b, Kb); }
				Ucgen += 2;
			}
		}
		// yaprak kartı: P ortası, Dis dışa bakan yön (aydınlatma), En × Boy metre, dik kart için bDik
		void Kart(const FVector& P, const FVector& Dis, float En, float Boy, float Don, int32 Karo, bool bDik, FRandomStream& R)
		{
			FVector N = (Dis + R.GetUnitVector() * 0.55f).GetSafeNormal(); if (bDik) N = FVector(N.X, N.Y, N.Z * 0.15f).GetSafeNormal();
			FVector X = FVector::CrossProduct(FVector::UpVector, N).GetSafeNormal(); if (X.IsNearlyZero()) X = FVector::ForwardVector;
			FVector Y = FVector::CrossProduct(N, X);
			if (!bDik) { const FQuat Q(N, Don); X = Q.RotateVector(X); Y = Q.RotateVector(Y); }
			const FVector2D U0((Karo % 2) * 0.5f, (Karo / 2) * 0.5f); FVertexInstanceID V[4];
			const float Sx[4] = { -1, 1, 1, -1 }, Sy[4] = { -1, -1, 1, 1 };
			for (int32 k = 0; k < 4; ++k)
				V[k] = Kose(P + X * (Sx[k] * En * 0.5f) + Y * (Sy[k] * Boy * 0.5f), Dis, X, U0 + FVector2D(0.25f + Sx[k] * 0.248f, 0.25f - Sy[k] * 0.248f));
			// ön yüz dışarı baksın (iki yüzlü malzeme arkada normali çevirir)
			const bool bTers = FVector::DotProduct(FVector::CrossProduct(X, Y), N) > 0.f;
			if (bTers) { B.AppendTriangle(V[0], V[2], V[1], Yp); B.AppendTriangle(V[0], V[3], V[2], Yp); } else { B.AppendTriangle(V[0], V[1], V[2], Yp); B.AppendTriangle(V[0], V[2], V[3], Yp); }
			Ucgen += 2;
		}
	};

	// Lod 0 yakın, 1 orta, 2 uzak
	void AgacOr(FOrgu& O, int32 Tur, int32 Cesit, int32 Lod, bool bMob)
	{
		FRandomStream R(Tur * 101 + Cesit * 17 + 5);
		const float Say = (Lod == 0 ? 1.f : Lod == 1 ? 0.34f : 0.1f) * (bMob && Lod == 0 ? 0.6f : 1.f), Buy = Lod == 0 ? (bMob ? 1.25f : 1.f) : Lod == 1 ? 1.65f : 2.7f;
		const int32 Yan = Lod == 0 ? 8 : Lod == 1 ? 5 : 3;
		if (Tur == 1)
		{
			O.Dal(FVector(0, 0, -0.2f), FVector(0, 0, 2.4f), 0.16f, 0.12f, Yan);
			const float Hh = Cesit ? 11.5f : 9.8f, Ge = Cesit ? 0.8f : 0.95f; const int32 N = FMath::Max(12, (int32)(120 * Say));
			for (int32 k = 0; k < N; ++k)
			{
				const float T = (k + 0.5f) / N, A = k * 2.399f, Rr = Ge * FMath::Min(FMath::Sqrt(T * 7.f), 1.f) * FMath::Pow(1.f - T, 0.55f) + 0.05f;
				const FVector Ds(FMath::Cos(A), FMath::Sin(A), 0.7f);   // biraz yukarı: güneşe ters yüz gökten ışık alsın, simsiyah kalmasın
				O.Kart(FVector(Ds.X * Rr * 0.75f, Ds.Y * Rr * 0.75f, 0.9f + T * (Hh - 1.4f)), Ds.GetSafeNormal(), 1.15f * FMath::Min(Buy, 1.75f) * (0.55f + 0.6f * (1.f - T)), 1.7f * FMath::Min(Buy, 1.9f), 0.f, 1, true, R);
			}
			return;
		}
		// taç: gövdenin çatalından çıkan ana dalların ucunda yaprak öbekleri
		struct FTac { float Gov, R0; FVector Or, Yr; int32 Obek, Kart; float ObR, KartB; int32 Karo; };
		const FTac T = Tur == 0 ? (Cesit ? FTac{ 3.4f, 0.24f, FVector(0, 0, 7.4f), FVector(2.5f, 2.5f, 2.9f), 11, 190, 1.5f, 1.75f, 0 } : FTac{ 3.0f, 0.22f, FVector(0, 0, 6.4f), FVector(2.8f, 2.8f, 2.3f), 11, 190, 1.5f, 1.75f, 0 })
			: Tur == 2 ? (Cesit ? FTac{ 7.6f, 0.24f, FVector(0.5f, 0, 9.0f), FVector(2.9f, 2.9f, 0.75f), 10, 130, 1.15f, 1.7f, 2 } : FTac{ 6.4f, 0.24f, FVector(-0.4f, 0.2f, 7.9f), FVector(3.2f, 3.2f, 0.7f), 11, 140, 1.15f, 1.7f, 2 })
			: (Cesit ? FTac{ 1.6f, 0.13f, FVector(0, 0, 3.9f), FVector(1.9f, 1.9f, 1.4f), 9, 130, 1.0f, 1.25f, 3 } : FTac{ 1.3f, 0.13f, FVector(0, 0, 3.5f), FVector(2.1f, 2.1f, 1.2f), 9, 130, 1.0f, 1.25f, 3 });
		const FVector Cat(T.Or.X * 0.8f, T.Or.Y * 0.8f, T.Gov);
		if (Lod < 2) { const FVector Ar(Cat.X * 0.35f, Cat.Y * 0.35f, T.Gov * 0.5f); O.Dal(FVector(0, 0, -0.2f), Ar, T.R0 * 1.25f, T.R0, Yan); O.Dal(Ar, Cat, T.R0, T.R0 * 0.8f, Yan); }
		else O.Dal(FVector(0, 0, -0.2f), Cat, T.R0 * 1.2f, T.R0 * 0.8f, Yan);
		TArray<FVector> Ob;
		for (int32 k = 0; k < T.Obek; ++k)
		{
			// öbekler yarım küreye eşit dağılır (altın açı), en altta boşluk kalır
			const float Zk = 1.f - 1.55f * (k + 0.5f) / T.Obek, A = k * 2.399f + R.FRandRange(-0.25f, 0.25f), Rk = FMath::Sqrt(FMath::Max(0.f, 1.f - Zk * Zk));
			Ob.Add(T.Or + FVector(FMath::Cos(A) * Rk * T.Yr.X, FMath::Sin(A) * Rk * T.Yr.Y, Zk * T.Yr.Z) * R.FRandRange(0.72f, 0.95f));
			if (Lod == 0 || (Lod == 1 && k % 2 == 0)) O.Dal(Cat, FMath::Lerp(Cat, Ob.Last(), 0.9f), T.R0 * 0.42f, 0.03f, Lod == 0 ? 5 : 3);
		}
		const int32 N = FMath::Max(T.Obek + 3, (int32)(T.Kart * Say));
		for (int32 k = 0; k < N; ++k)
		{
			const FVector& C = Ob[k % Ob.Num()]; FVector D = R.GetUnitVector(); D = (D + (C - T.Or).GetSafeNormal() * 0.6f).GetSafeNormal();
			const FVector P = Lod == 2 ? FMath::Lerp(T.Or, C, 0.75f) : C + FVector(D.X, D.Y, D.Z * (Tur == 2 ? 0.5f : 0.85f)) * T.ObR * R.FRandRange(0.45f, 1.f);
			const FVector Ds = ((P - T.Or) / T.Yr + FVector(0, 0, 0.7f)).GetSafeNormal();
			const float Bu = T.KartB * Buy * R.FRandRange(0.85f, 1.15f);
			O.Kart(P, Ds, Bu, Tur == 2 ? Bu * 0.8f : Bu, R.FRandRange(0.f, 6.283f), T.Karo, false, R);
		}
	}
}

bool ATurHarita::AgacKoy(const FVector2D& P, int32 Tur)
{
	static const bool bKure = FParse::Param(FCommandLine::Get(), TEXT("KvKureAgac"));
	if (bKure || bAgacYok) return false;
	if (!AgacYer.Num()) AgacYer.SetNum(8);
	const uint32 T = GetTypeHash(FIntPoint(FMath::RoundToInt(P.X * 10.f), FMath::RoundToInt(P.Y * 10.f)));
	FRandomStream R((int32)T);   // yerden türer: aynı ağaç her açılışta aynı
	const float Ol = R.FRandRange(0.82f, 1.2f);
	AgacYer[FMath::Clamp(Tur, 0, 3) * 2 + (R.FRand() < 0.5f ? 0 : 1)].Add(FTransform(FRotator(0, R.FRandRange(0.f, 360.f), 0), FVector(P.X * 100.f, P.Y * 100.f, G->ZOfs * 100.f), FVector(Ol, Ol, Ol * R.FRandRange(0.93f, 1.08f))));
	return true;
}

bool ATurHarita::AgacVar()
{
	UMaterialInterface* Mk = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/Doga/M_Doga.M_Doga"));
	UMaterialInterface* My = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/Doga/M_DogaYaprak.M_DogaYaprak"));
	bAgacYok = !Mk || !My;
	return !bAgacYok;
}

void ATurHarita::AgacBitir()
{
	int32 Top = 0; for (const TArray<FTransform>& Q : AgacYer) Top += Q.Num();
	if (!Top) return;
	const double T0 = FPlatformTime::Seconds();
	const bool bMob = PLATFORM_IOS || PLATFORM_ANDROID;
	UMaterialInterface* Mk = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/Doga/M_Doga.M_Doga"));
	UMaterialInterface* My = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/Doga/M_DogaYaprak.M_DogaYaprak"));
	if (!Mk || !My) return;
	FYaprakDoku Dk; YaprakCiz(Dk);
	UMaterialInstanceDynamic* Yp = UMaterialInstanceDynamic::Create(My, this);
	Yp->SetTextureParameterValue(TEXT("Diff"), DokuYap(Dk.P, false)); Yp->SetTextureParameterValue(TEXT("Alpha"), DokuYap(Dk.P, true)); Yp->SetScalarParameterValue(TEXT("Rough"), 0.75f);
	UTexture* Kd = LoadObject<UTexture>(nullptr, TEXT("/Game/Gen/Doga/Tex/T_island_tree_02_branches_diff_1k.T_island_tree_02_branches_diff_1k"));
	UTexture* Kn = LoadObject<UTexture>(nullptr, TEXT("/Game/Gen/Doga/Tex/T_island_tree_02_branches_nor_gl_1k.T_island_tree_02_branches_nor_gl_1k"));
	const FLinearColor Ton[4] = { FLinearColor(1.5f, 1.45f, 1.3f), FLinearColor(0.8f, 0.7f, 0.6f), FLinearColor(1.1f, 0.8f, 0.6f), FLinearColor(0.7f, 0.6f, 0.55f) };
	int32 Uc[3] = { 0, 0, 0 };
	for (int32 i = 0; i < AgacYer.Num(); ++i)
	{
		if (!AgacYer[i].Num()) continue;
		UMaterialInstanceDynamic* Kb = UMaterialInstanceDynamic::Create(Mk, this);
		if (Kd) Kb->SetTextureParameterValue(TEXT("Diff"), Kd); if (Kn) Kb->SetTextureParameterValue(TEXT("Nor"), Kn); Kb->SetVectorParameterValue(TEXT("Tint"), Ton[i / 2]);
		TArray<TUniquePtr<FOrgu>> Or; TArray<const FMeshDescription*> Ds;
		for (int32 l = 0; l < 3; ++l) { Or.Add(MakeUnique<FOrgu>()); AgacOr(*Or.Last(), i / 2, i % 2, l, bMob); Ds.Add(&Or.Last()->D); Uc[l] = FMath::Max(Uc[l], Or.Last()->Ucgen); }
		UStaticMesh* M = NewObject<UStaticMesh>(this);
		auto MalzemeEkle = [M](UMaterialInterface* Mz, const TCHAR* Ad)
		{
			FStaticMaterial Q(Mz, FName(Ad));
#if WITH_EDITORONLY_DATA
			Q.ImportedMaterialSlotName = FName(Ad);   // yalnız editör derlemesinde var; telefonda yuva adı yeter
#endif
			M->GetStaticMaterials().Add(Q);
		};
		MalzemeEkle(Kb, TEXT("Kabuk")); MalzemeEkle(Yp, TEXT("Yaprak"));
		UStaticMesh::FBuildMeshDescriptionsParams Pr; Pr.bBuildSimpleCollision = false; Pr.bFastBuild = true; Pr.bCommitMeshDescription = false; Pr.bMarkPackageDirty = false;
		if (!M->BuildFromMeshDescriptions(Ds, Pr) || !M->GetRenderData()) { UE_LOG(LogTemp, Warning, TEXT("AGAC orgu kurulamadi: %d"), i); continue; }
		const float Ek[3] = { 1.f, bMob ? 0.24f : 0.15f, bMob ? 0.085f : 0.05f };
		for (int32 l = 0; l < 3; ++l) M->GetRenderData()->ScreenSize[l] = Ek[l];
		UHierarchicalInstancedStaticMeshComponent* Hm = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
		Hm->SetStaticMesh(M); Hm->SetupAttachment(RootComponent); Hm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Hm->SetCullDistances(0, bMob ? 32000 : 90000); Hm->RegisterComponent();
		Hm->AddInstances(AgacYer[i], false, true); AgacH.Add(Hm);
	}
	UE_LOG(LogTemp, Warning, TEXT("AGAC: %d agac, %d orgu, en cok ucgen %d / %d / %d, %.0f ms"), Top, AgacH.Num(), Uc[0], Uc[1], Uc[2], (FPlatformTime::Seconds() - T0) * 1000.);
	AgacYer.Empty();
}

// -KvAgacOlc: ağacın en sık olduğu dört yerde sabit kamerayla kare süresi ve fotoğraf (önce/sonra: -KvKureAgac ile yinele)
void ATurOyun::AgacOlc()
{
	static int32 OlcYr = -1; static double Bas = 0., Son = 0.; static TArray<float> OlcSure; static TArray<FVector4f> Yer; static ACameraActor* OlcKam = nullptr;
	const double Simdi = FPlatformTime::Seconds(); const float Dk = (float)(Simdi - Son); Son = Simdi;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (OlcYr < 0)
	{
		struct FAd { int32 N; FVector2D P, D; }; TArray<FAd> A;
		for (const FTurYol& Y : H->Yol) for (float s : { -1.f, 1.f })
		{
			FAd Q; Q.P = H->Dug[Y.A].P + Y.Dir * (Y.Len * 0.5f); Q.D = Y.Dir * s; Q.N = 0;
			for (const FVector2D& T : H->AgacP) { const FVector2D V = T - Q.P; const float U = V.Size(); if (U > 6.f && U < 90.f && FVector2D::DotProduct(V, Q.D) > U * 0.7f) ++Q.N; }
			A.Add(Q);
		}
		A.StableSort([](const FAd& X, const FAd& Z) { return X.N > Z.N; });
		TArray<FVector2D> Al;
		for (const FAd& Q : A) { bool bYak = false; for (const FVector2D& Z : Al) bYak |= FVector2D::Distance(Z, Q.P) < 500.f; if (bYak) continue; Al.Add(Q.P); Yer.Add(FVector4f(Q.P.X, Q.P.Y, FMath::RadiansToDegrees(FMath::Atan2(Q.D.Y, Q.D.X)), Q.N)); if (Yer.Num() >= 4) break; }
		OlcKam = GetWorld()->SpawnActor<ACameraActor>(); OlcYr = 0; Bas = Simdi; OlcSure.Reset();
	}
	if (OlcYr >= Yer.Num()) { static double Bt = Simdi; if (Simdi - Bt > 1.5) FPlatformMisc::RequestExit(false, TEXT("agacolc")); return; }
	const FVector4f& Q = Yer[OlcYr];
	OlcKam->SetActorLocationAndRotation(FVector(Q.X * 100.f, Q.Y * 100.f, 260.f), FRotator(4.f, Q.Z, 0.f)); if (PC) PC->SetViewTarget(OlcKam);
	if (Simdi - Bas > 4.) OlcSure.Add(Dk);
	if (Simdi - Bas > 14.)
	{
		OlcSure.Sort([](float X, float Z) { return X > Z; }); double T = 0.; for (float X : OlcSure) T += X;
		const int32 N = FMath::Max(1, OlcSure.Num() / 100); double K = 0.; for (int32 i = 0; i < N; ++i) K += OlcSure[i];
		UE_LOG(LogTemp, Warning, TEXT("AGAC olcum yer %d (%.0f, %.0f; onunde %d agac): ortalama %.1f, en kotu %%1 %.1f kare/sn, %d kare"), OlcYr + 1, Q.X, Q.Y, (int32)Q.W, OlcSure.Num() / T, N / K, OlcSure.Num());
		Foto(*FString::Printf(TEXT("agac_%d"), OlcYr + 1)); OlcSure.Reset(); ++OlcYr; Bas = Simdi + 1.;
		if (OlcYr < Yer.Num()) { static FTimerHandle Th; const int32 Y2 = OlcYr; OlcYr = Y2 - 1; Bas = 1e18; GetWorld()->GetTimerManager().SetTimer(Th, FTimerDelegate::CreateLambda([Y2]() { OlcYr = Y2; Bas = FPlatformTime::Seconds(); }), 0.6f, false); }
	}
}
