// Kervan Yolu: liman sahası ve limandan gerçek yola bağlantı yolu (Klasik index.html buildPort, buildPortOps, js/rota.js BAG_U, js/gemi.js).
// Klasik sahanın yerel düzlemi: x sağ, y yukarı, z geri; tır -z yönüne çıkar, rıhtım ve gemi -x yanındadır. Yol U dönüşüyle gerçek rotaya bağlanır.
#include "Tur.h"
#include "KervanIsci.h"
#include "KervanVinc.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

namespace
{
	constexpr float GSahaZ = 3.f;                                   // Klasik YARD_Y
	constexpr float GX0 = -75.f, GX1 = 57.f, GZ0 = -47.f, GZ1 = 57.f;   // beton saha (rıhtım yüzü x = -75)
	constexpr float GBasX = 180.f, GBasZ = 150.f;                   // Klasik AYAR.marmara.bas: gerçek rotanın başı
	const FVector2D GBag[] = { {0, 40}, {0, -60}, {0, -120}, {25, -175}, {80, -200}, {140, -182}, {172, -130}, {180, -60}, {180, 20}, {180, 95} };   // Klasik BAG_U
	FLinearColor Hx(uint32 C) { return FLinearColor::FromSRGBColor(FColor((C >> 16) & 255, (C >> 8) & 255, C & 255)); }
	float Yumusak(float A, float B, float X) { return FMath::SmoothStep(A, B, X); }
}

FVector2D ATurHarita::LimanW(float X, float Zz) const { return LimO + LimX * (X - GBasX) + LimZ * (Zz - GBasZ); }
FVector2D ATurHarita::LimanL(const FVector2D& P) const { const FVector2D D = P - LimO; return FVector2D(FVector2D::DotProduct(D, LimX) + GBasX, FVector2D::DotProduct(D, LimZ) + GBasZ); }

bool ATurHarita::LimanIci(const FVector2D& P, float Pay) const
{
	if (!bLiman) return false;
	const FVector2D L = LimanL(P);
	return L.X > GX0 - Pay && L.X < GX1 + Pay && L.Y > GZ0 - Pay && L.Y < GZ1 + Pay;
}

bool ATurHarita::LimanAlani(const FVector2D& P, float Pay) const
{
	// saha, havuz ve bağlantı yolu: buraya bina ve cami konmaz
	if (!bLiman) return false;
	const FVector2D L = LimanL(P);
	if (LimanIci(P, 12.f + Pay) || (L.X < -40.f && L.X > -420.f && FMath::Abs(L.Y) < 135.f + Pay)) return true;
	for (int32 k = 0; k < LimYol.Num(); ++k)
	{
		const FVector2D A = LimYol[k], B = k + 1 < LimYol.Num() ? LimYol[k + 1] : LimO;
		if (FVector2D::Distance(P, FMath::ClosestPointOnSegment2D(P, A, B)) < 9.f + Pay) return true;
	}
	return false;
}

void ATurHarita::LimanHazirla(const float* Yol0, int32 N, TArray<FVector>& Nok)
{
	// Klasik rota.js: gerçek rotanın ilk 400 m'lik yönü sahanın +z'sidir; rotanın başı (180, 150)'ye oturur
	auto P = [&](int32 i) { return FVector2D(Yol0[i * 3], Yol0[i * 3 + 1]); };
	int32 j = 0; float S = 0.f; while (j + 1 < N && S < 400.f) { S += FVector2D::Distance(P(j), P(j + 1)); ++j; }
	LimO = P(0); LimZ = (P(j) - P(0)).GetSafeNormal(); LimX = FVector2D(LimZ.Y, -LimZ.X); bLiman = true;
	LimYol.Reset(); for (const FVector2D& Q : GBag) LimYol.Add(LimanW(Q.X, Q.Y));
	// yol sahada düz (3 m), kapıdan sonra gerçek rotanın ilk yüksekliğine yumuşak çıkar
	TArray<float> Sb; float Sx = 0.f; for (int32 k = 0; k < LimYol.Num(); ++k) { if (k) Sx += FVector2D::Distance(LimYol[k - 1], LimYol[k]); Sb.Add(Sx); }
	Sx += FVector2D::Distance(LimYol.Last(), LimO);
	Nok.Reset(); for (int32 k = 0; k < LimYol.Num(); ++k) Nok.Add(FVector(LimYol[k].X, LimYol[k].Y, FMath::Lerp(GSahaZ, Yol0[2], Yumusak(110.f, Sx, Sb[k]))));
	// arazi: bağlantı yolunun altı ve saha düzlenir, rıhtımın önü körfeze kadar havuz olur (Klasik yardMask, HAVUZ)
	for (int32 i = 0; i < ArzNI; ++i) for (int32 k = 0; k < ArzNJ; ++k)
	{
		const FVector2D Q(ArzX0 + i * ArzH, ArzY0 + k * ArzH); if (FVector2D::DistSquared(Q, LimO) > 900.f * 900.f) continue;
		float& H = ArzZ[i * ArzNJ + k]; const FVector2D L = LimanL(Q);
		float En = 1e9f, Zy = 0.f;
		for (int32 q = 0; q < Nok.Num(); ++q)
		{
			const FVector2D A(Nok[q]), B = q + 1 < Nok.Num() ? FVector2D(Nok[q + 1]) : LimO; const float Zb = q + 1 < Nok.Num() ? (float)Nok[q + 1].Z : Yol0[2];
			const FVector2D AB = B - A; const float T = FMath::Clamp((float)(FVector2D::DotProduct(Q - A, AB) / AB.SizeSquared()), 0.f, 1.f), D = FVector2D::Distance(Q, A + AB * T);
			if (D < En) { En = D; Zy = FMath::Lerp((float)Nok[q].Z, Zb, T); }
		}
		// rotanın kendi bandı bozulmaz: başlangıcın ilerisi (z > 150) zaten yola göre düzlenmiş
		if (L.Y < GBasZ) H = FMath::Lerp(Zy - 0.5f, H, Yumusak(34.6f, 79.6f, En));
		const float Dx = FMath::Max3(GX0 - (float)L.X, (float)L.X - GX1, 0.f), Dz = FMath::Max3(GZ0 - (float)L.Y, (float)L.Y - GZ1, 0.f);
		H = FMath::Lerp(GSahaZ - 0.5f, H, Yumusak(30.f, 75.f, FMath::Sqrt(Dx * Dx + Dz * Dz)));
		if (L.X < (Dz <= 0.f ? -56.f : -66.f) && L.X > -520.f && FMath::Abs(L.Y) < 125.f) H = FMath::Min(H, -6.f);
	}
}

void ATurHarita::KvLimanKur()
{
	if (!bLiman) return;
	G->ZOfs = 0.f;
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(-LimZ.Y, -LimZ.X));   // tırın çıkış yönü (-z)
	const float YawX = FMath::RadiansToDegrees(FMath::Atan2(LimX.Y, LimX.X)), YawZ = Yaw + 180.f;
	auto W = [&](float X, float Y, float Zz) { const FVector2D P = LimanW(X, Zz); return FVector(P.X, P.Y, Y); };
	// Klasik addBox(en x, boy y, derinlik z, renk, x, y, z); y sahadan ölçülür
	float Yt = GSahaZ, Xt = 0.f;
	auto Kutu = [&](float Ex, float Ey, float Ez, const FLinearColor& R, float X, float Y, float Zz, int32 Tur = 0, float Pr = 0.6f, float EgZ = 0.f)
	{
		G->Shape(G->Cube, W(Xt + X, Yt + Y, Zz), FVector(Ez, Ex, Ey), FRotator(EgZ, Yaw, 0), R, Tur, Pr, Tur == 1 ? 1.3f : 1.f);
	};
	auto Sil = [&](float R, float Boy, const FLinearColor& Rk, float X, float Y, float Zz, float Pr = 0.6f) { G->Shape(G->Cyl, W(Xt + X, Yt + Y, Zz), FVector(R * 2.f, R * 2.f, Boy), FRotator(0, Yaw, 0), Rk, 0, Pr); };
	auto Yaz = [&](const FString& M, float X, float Y, float Zz, float Yw, float Boy, FColor Rk)
	{
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(this); LevhaYazisi(T); T->SetupAttachment(RootComponent); T->RegisterComponent();
		T->SetWorldLocationAndRotation(W(Xt + X, Yt + Y, Zz) * 100.f, FRotator(0, Yw, 0)); T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
		T->SetText(FText::FromString(M)); T->SetWorldSize(Boy); T->SetTextRenderColor(Rk); return T;
	};
	G->LevhaZemin(FLinearColor(0.9f, 0.9f, 0.88f));
	const FLinearColor Beton(1.05f, 1.04f, 1.f), Koyu = Hx(0x23272a), Cam(0.03f, 0.05f, 0.07f), Sari = Hx(0xf0b21b), Beyaz(0.88f, 0.89f, 0.88f), Celik = Hx(0x9a9da0), Gri = Hx(0x8e9692), Zemin(0.9f, 0.9f, 0.88f);

	// ---- beton saha ve rıhtım duvarı, babalar, usturmaçalar
	Kutu(GX1 - GX0, 12.f, GZ1 - GZ0, Beton, (GX0 + GX1) * 0.5f, -6.f, (GZ0 + GZ1) * 0.5f, 4, 0.9f);
	Kutu(0.5f, 0.02f, GZ1 - GZ0, Sari, GX0 + 0.6f, 0.01f, (GZ0 + GZ1) * 0.5f, 0, 0.7f);
	for (float Zz = -44.f; Zz <= 54.f; Zz += 6.f) { Sil(0.4f, 0.6f, Koyu, -73.6f, 0.3f, Zz); Kutu(0.5f, 1.6f, 1.2f, Koyu, GX0 - 0.25f, -1.3f, Zz + 3.f); }
	// depo teslim alanı işareti
	Kutu(14.f, 0.03f, 18.f, Hx(0x6a6a62), 13.5f, 0.015f, 16.f, 4, 0.9f);

	// ---- antrepo: oluklu saç, iki kapı, tabela (renkli çerçeve, beyaz zemin, siyah yazı)
	{
		const FLinearColor Sac = Hx(0xb9c2c6); Kutu(30.f, 11.f, 40.f, Sac, 36.f, 5.5f, 8.f, 0, 0.5f);
		for (float a = -19.5f; a < 20.f; a += 1.f) for (float s : { -1.f, 1.f }) Kutu(0.08f, 10.8f, 0.4f, Sac * 0.86f, 36.f + s * 15.02f, 5.4f, 8.f + a, 0, 0.5f);
		for (float a = -14.5f; a < 15.f; a += 1.f) for (float s : { -1.f, 1.f }) Kutu(0.4f, 10.8f, 0.08f, Sac * 0.86f, 36.f + a, 5.4f, 8.f + s * 20.02f, 0, 0.5f);
	}
	 Kutu(31.f, 1.2f, 41.f, Hx(0x5c6b73), 36.f, 11.4f, 8.f, 0, 0.5f);
	for (float Zz : { 0.f, 16.f }) { Kutu(0.3f, 7.f, 9.f, Koyu, 20.95f, 3.5f, Zz); Kutu(0.4f, 0.4f, 10.f, Sari, 20.8f, 7.2f, Zz); }
	Kutu(0.1f, 2.2f, 14.6f, Hx(0xc0392b), 20.9f, 9.1f, 8.f); Kutu(0.04f, 1.8f, 14.2f, Zemin, 20.84f, 9.1f, 8.f, 1, 0.5f);
	Yaz(TEXT("MR. ANDUV! LOJİSTİK"), 20.79f, 9.1f, 8.f, YawX + 180.f, 125.f, FColor::Black);
	EngelEkle(LimanW(36.f, 8.f), Yaw, 40.f, 30.f);

	// ---- konteyner istifi: 4 × 5 sıra, 1–3 kat
	{
		const uint32 Rk[6] = { 0xb5382c, 0x2f6db5, 0x3d8a4a, 0xc9822b, 0x6b6f75, 0x8b3b8f };
		for (int32 r = 0; r < 4; ++r) for (int32 s = 0; s < 5; ++s)
		{
			uint32 n = (uint32)(r * 374761393) ^ (uint32)(s * 668265263); n = (n ^ (n >> 13)) * 1274126177u; const int32 Kat = 1 + (int32)((n ^ (n >> 16)) % 3u);
			for (int32 k = 0; k < Kat; ++k)
			{
				const FLinearColor C = Hx(Rk[(r * 5 + s + k) % 6]); const float X = -48.f + r * 2.8f, Y = 1.3f + k * 2.6f, Zz = -34.f + s * 7.f;
				Kutu(2.36f, 2.55f, 5.96f, C, X, Y, Zz, 0, 0.6f);
				for (float a = -2.5f; a < 2.6f; a += 0.5f) for (float s2 : { -1.f, 1.f }) Kutu(0.06f, 2.35f, 0.22f, C * 0.8f, X + s2 * 1.19f, Y, Zz + a);
				for (float a : { -0.7f, -0.2f, 0.3f, 0.8f }) Kutu(2.1f, 0.05f, 0.2f, C * 0.8f, X, Y + 1.27f, Zz + a * 3.f);
				for (float a : { -1.2f, 1.2f }) for (float b : { -3.f, 3.f }) Kutu(0.1f, 2.59f, 0.12f, C * 0.7f, X + a, Y, Zz + b);
				for (float a : { -0.5f, 0.5f }) Kutu(0.05f, 2.3f, 0.05f, Celik, X + a, Y, Zz + 3.03f);
			}
		}
		EngelEkle(LimanW(-43.75f, -20.f), Yaw, 36.f, 13.5f);
	}

	// ---- gümrük muayene kanopisi: Klasik'te tırın başından 11 adım (24,2 m) ileride
	{
		const float Zc = 40.f - (KvBasS + 24.2f); const FLinearColor Mavi = Hx(0x1f5aa6), Duvar = Hx(0xdfe3e6); GumrukS = KvBasS + 24.2f;
		for (float a : { -7.f, 7.f }) for (float b : { -4.f, 4.f }) { Kutu(0.5f, 9.2f, 0.5f, Celik, a, 4.6f, Zc + b, 0, 0.4f); EngelDaire(LimanW(a, Zc + b), 0.45f); }
		// çatı kendi kökünde: kamera üstünden bakarken gizlenir, tır görünür kalır
		GumrukCati = NewObject<USceneComponent>(this); GumrukCati->SetupAttachment(RootComponent); GumrukCati->RegisterComponent();
		auto Cati = [&](const FVector& Sz, float Y, const FLinearColor& R, float Ge = 0.f, UMaterialInterface* Mt = nullptr)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(G->Cube); C->SetMaterial(0, Mt ? Mt : G->Mat(R, 0, 0.5f)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetupAttachment(GumrukCati); C->RegisterComponent(); C->SetWorldLocationAndRotation(W(0, GSahaZ + Y, Zc + Ge) * 100.f, FRotator(0, Yaw, 0)); C->SetWorldScale3D(Sz);
		};
		Cati(FVector(10.f, 15.f, 0.7f), 9.4f, Hx(0xe9ecef)); Cati(FVector(10.2f, 15.2f, 0.25f), 9.85f, Mavi);
		Cati(FVector(0.08f, 9.4f, 1.6f), 8.25f, Mavi, 5.06f); Cati(FVector(0.03f, 9.f, 1.25f), 8.25f, Zemin, 5.12f, G->LevhaZemin(Zemin));
		GumrukYazi = Yaz(TEXT("GÜMRÜK MUAYENE"), 0, 8.25f, Zc + 5.16f, YawZ, 95.f, FColor::Black); GumrukYazi->AttachToComponent(GumrukCati, FAttachmentTransformRules::KeepWorldTransform);
		Kutu(3.f, 3.f, 3.4f, Duvar, 9.2f, 1.5f, Zc); Kutu(3.2f, 0.3f, 3.6f, Mavi, 9.2f, 3.15f, Zc); Kutu(2.2f, 1.f, 0.06f, Cam, 9.2f, 1.9f, Zc + 1.72f, 0, 0.1f); Kutu(0.06f, 1.f, 2.2f, Cam, 7.68f, 1.9f, Zc, 0, 0.1f);
		EngelEkle(LimanW(9.2f, Zc), Yaw, 3.4f, 3.f);
		FKvKiyafet Ky; Ky.Yelek = FColor(0x1f, 0x5a, 0xa6); float Tb = 0.f;
		if (USkeletalMeshComponent* M = KvIsciKur(this, RootComponent, G, Ky, Tb))
		{
			M->SetCachedMaxDrawDistance(16000.f); M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
			M->SetWorldLocationAndRotation(W(5.6f, GSahaZ, Zc + 0.6f) * 100.f + FVector(0, 0, Tb), FRotator(0, YawX + 180.f - 90.f, 0));   // model +Y'ye bakar: yola
			if (UAnimSequence* An = KvIsciHareket(TEXT("Idle_FoldArms_Loop"))) M->PlayAnimation(An, true);
			EngelDaire(LimanW(5.6f, Zc + 0.6f), 0.3f);
		}
	}
	EngelDaire(LimanW(-66.f, -40.f), 5.f);   // liman vinci (ATurOyun kurar)

	// ---- gemi: güverte vinçli genel yük gemisi (Klasik gemi.js); boş yük alanına seferin yükü istiflenir
	constexpr float En = 21.f, Gv = 7.f; Yt = -1.8f; Xt = -88.f;   // su üstü -1 m; Klasik su çizgisi gövdede 0,8 m
	{
		TArray<FVector2D> Bc; auto Bez = [&](FVector2D A, FVector2D B, FVector2D C, FVector2D D) { for (int32 k = 1; k <= 12; ++k) { const float t = k / 12.f, u = 1.f - t; Bc.Add(A * (u * u * u) + B * (3.f * u * u * t) + C * (3.f * u * t * t) + D * (t * t * t)); } };
		const float b = En * 0.5f; Bc.Add(FVector2D(-b, -60)); Bc.Add(FVector2D(b, -60)); Bc.Add(FVector2D(b, 44));
		Bez(FVector2D(b, 44), FVector2D(b, 58), FVector2D(b * 0.45f, 66), FVector2D(0, 68)); Bez(FVector2D(0, 68), FVector2D(-b * 0.45f, 66), FVector2D(-b, 58), FVector2D(-b, 44));
		UProceduralMeshComponent* M = NewObject<UProceduralMeshComponent>(this); M->SetupAttachment(RootComponent); M->RegisterComponent(); M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		int32 Bol = 0;
		auto Dilim = [&](float Y0, float Y1, const FLinearColor& R, bool bUst)
		{
			TArray<FVector> V, N; TArray<int32> T; TArray<FVector2D> UV; TArray<FLinearColor> Cl; TArray<FProcMeshTangent> Tg; const int32 Nk = Bc.Num();
			auto Uc = [&](const FVector& A, const FVector& B2, const FVector& C, const FVector& N0, const FVector& N1, const FVector& N2) { const int32 q = V.Num(); V.Append({ A, B2, C }); N.Append({ N0, N1, N2 }); for (int32 k = 0; k < 3; ++k) { UV.Add(FVector2D::ZeroVector); } T.Append({ q, q + 1, q + 2, q, q + 2, q + 1 }); };
			for (int32 k = 0; k < Nk; ++k)
			{
				const FVector2D A = Bc[k], B2 = Bc[(k + 1) % Nk]; 
				auto Yn = [&](int32 q) { const FVector2D D = Bc[(q + 1 + Nk) % Nk] - Bc[(q + Nk) % Nk]; return (FVector(LimX.X, LimX.Y, 0) * D.Y - FVector(LimZ.X, LimZ.Y, 0) * D.X).GetSafeNormal(); };
				const FVector Nn = Yn(k), On = FVector::DotProduct(Nn, Yn(k - 1)) > 0.8f ? (Nn + Yn(k - 1)).GetSafeNormal() : Nn, So = FVector::DotProduct(Nn, Yn(k + 1)) > 0.8f ? (Nn + Yn(k + 1)).GetSafeNormal() : Nn;
				const FVector P0 = W(Xt + A.X, Yt + Y0, A.Y) * 100.f, P1 = W(Xt + B2.X, Yt + Y0, B2.Y) * 100.f, P2 = W(Xt + B2.X, Yt + Y1, B2.Y) * 100.f, P3 = W(Xt + A.X, Yt + Y1, A.Y) * 100.f;
				Uc(P0, P1, P2, On, So, So); Uc(P0, P2, P3, On, So, On);
				if (bUst) Uc(W(Xt, Yt + Y1, 0) * 100.f, P3, P2, FVector::UpVector, FVector::UpVector, FVector::UpVector);
			}
			M->CreateMeshSection_LinearColor(Bol, V, T, N, UV, Cl, Tg, false); M->SetMaterial(Bol++, G->Mat(R, 0, 0.45f));
		};
		const FLinearColor Govde = Hx(0x1f5fa8);
		Dilim(-4.f, 0.8f, Hx(0x8c2a22), false); Dilim(0.8f, Gv, Govde, true);
		Kutu(En - 1.2f, 0.3f, 104.f, Hx(0x4b5450), 0, Gv + 0.15f, -8.f, 0, 0.85f);
		for (float s : { -1.f, 1.f }) { Kutu(0.25f, 1.2f, 104.f, Govde, s * (b - 0.15f), Gv + 0.6f, -8.f); Kutu(0.12f, 0.12f, 104.f, Beyaz, s * (b - 0.15f), Gv + 1.25f, -8.f); }
		for (float s : { -1.f, 1.f }) { const float Yw = s > 0 ? YawX : YawX + 180.f; Yaz(TEXT("TULPAR"), s * (b + 0.06f), Gv - 1.6f, 38.f, Yw, 210.f, FColor(205, 208, 210)); Yaz(TEXT("TULPAR"), s * (b + 0.06f), Gv - 1.4f, -53.f, Yw, 170.f, FColor(205, 208, 210)); }
		Yaz(TEXT("TULPAR"), 0, Gv - 1.2f, -60.08f, Yaw, 150.f, FColor(205, 208, 210)); Yaz(TEXT("İSTANBUL"), 0, Gv - 3.f, -60.08f, Yaw, 110.f, FColor(205, 208, 210));
	}
	{
		// kıçta yaşam mahalli: kademeli dört kat, köprüüstü ve kanatları, radar direği, baca, filikalar
		const float Zk = -52.f, En0 = 17.f, Kh = 2.7f; const FLinearColor Cephe = Hx(0xeef0ee);
		auto Kat = [&](float Ex, float Ey, float Ez, float Y, float Zz)
		{
			Kutu(Ex, Ey, Ez, Cephe, 0, Y, Zz, 0, 0.5f);
			for (float s : { -1.f, 1.f }) for (float a = -Ex * 0.5f + 1.2f; a < Ex * 0.5f - 0.6f; a += 2.4f) Kutu(1.1f, 0.8f, 0.05f, Cam, a, Y + 0.2f, Zz + s * Ez * 0.5f, 0, 0.12f);
			for (float s : { -1.f, 1.f }) for (float a = -Ez * 0.5f + 1.2f; a < Ez * 0.5f - 0.6f; a += 2.4f) Kutu(0.05f, 0.8f, 1.1f, Cam, s * Ex * 0.5f, Y + 0.2f, Zz + a, 0, 0.12f);
		};
		auto Korkuluk = [&](float Ex, float Ez, float Y, float Zz)
		{
			for (float k : { 0.45f, 0.9f }) for (float s : { -1.f, 1.f }) { Kutu(Ex, 0.05f, 0.05f, Beyaz, 0, Y + k, Zz + s * Ez * 0.5f); Kutu(0.05f, 0.05f, Ez, Beyaz, s * Ex * 0.5f, Y + k, Zz); }
			for (float a = -Ex * 0.5f; a <= Ex * 0.5f + 0.01f; a += Ex / 10.f) for (float s : { -1.f, 1.f }) Kutu(0.05f, 0.9f, 0.05f, Beyaz, a, Y + 0.45f, Zz + s * Ez * 0.5f);
		};
		for (int32 k = 0; k < 4; ++k)
		{
			const float Ex = En0 - k * 0.9f, Ez = 13.f - k * 1.1f, Zz = Zk + k * 0.45f, Y0 = Gv + k * Kh;
			Kat(Ex, Kh, Ez, Y0 + Kh * 0.5f, Zz); Kutu(Ex + 1.4f, 0.18f, Ez + 1.2f, Gri, 0, Y0 + Kh + 0.09f, Zz); Korkuluk(Ex + 1.3f, Ez + 1.1f, Y0 + Kh + 0.18f, Zz);
		}
		const float Yb = Gv + 4.f * Kh + 0.18f, Zb = Zk + 1.6f;
		Kutu(En0 - 3.2f, 2.9f, 7.4f, Cephe, 0, Yb + 1.45f, Zb, 0, 0.5f); Kutu(En0 - 3.4f, 1.6f, 0.1f, Cam, 0, Yb + 1.75f, Zb + 3.75f, 0, 0.1f);
		for (int32 k = 0; k < 8; ++k) Kutu(0.08f, 1.6f, 0.08f, Beyaz, -(En0 - 3.4f) * 0.5f + k * (En0 - 3.4f) / 7.f, Yb + 1.75f, Zb + 3.82f);
		Kutu(En + 0.6f, 0.2f, 3.2f, Gri, 0, Yb + 0.1f, Zb + 2.1f); Korkuluk(En + 0.5f, 3.1f, Yb + 0.2f, Zb + 2.1f);
		for (float s : { -1.f, 1.f }) { Kutu(1.6f, 1.2f, 1.8f, Beyaz, s * (En * 0.5f - 0.6f), Yb + 0.8f, Zb + 2.6f); Kutu(1.62f, 0.5f, 1.82f, Cam, s * (En * 0.5f - 0.6f), Yb + 1.1f, Zb + 2.6f, 0, 0.1f); }
		Kutu(En0 - 2.4f, 0.3f, 8.2f, Hx(0xe3e6e4), 0, Yb + 3.05f, Zb);
		Sil(0.18f, 5.5f, Beyaz, 0, Yb + 5.95f, Zb - 1.4f); Kutu(5.2f, 0.14f, 0.14f, Beyaz, 0, Yb + 7.6f, Zb - 1.4f); for (float s : { -1.6f, 1.6f }) Kutu(3.2f, 0.12f, 0.35f, Koyu, s, Yb + 7.95f, Zb - 1.4f);
		G->Shape(G->Cyl, W(Xt, Yt + Gv + 4.f * Kh + 3.6f, Zk - 2.6f), FVector(6.f, 3.9f, 7.5f), FRotator(0, Yaw, 0), Hx(0xc7362b), 0, 0.45f);
		G->Shape(G->Cyl, W(Xt, Yt + Gv + 4.f * Kh + 7.4f, Zk - 2.6f), FVector(6.05f, 3.95f, 1.1f), FRotator(0, Yaw, 0), Koyu, 0, 0.7f);
		for (float s : { -0.6f, 0.6f }) Sil(0.28f, 1.6f, Hx(0x3a3c3e), s, Gv + 4.f * Kh + 8.5f, Zk - 2.6f);
		for (float s : { -1.f, 1.f })
		{
			const float X = s * (En0 * 0.5f + 1.3f), Y = Gv + 2.f * Kh + 1.3f;
			G->Shape(G->Sph, W(Xt + X, Yt + Y, Zk - 0.5f), FVector(7.2f, 2.3f, 1.5f), FRotator(0, Yaw, 0), Hx(0xff6a13), 0, 0.4f); G->Shape(G->Sph, W(Xt + X, Yt + Y + 0.35f, Zk - 0.5f), FVector(6.4f, 2.1f, 1.3f), FRotator(0, Yaw, 0), Beyaz, 0, 0.4f);
			for (float a : { -2.3f, 2.3f }) { Kutu(0.18f, 2.6f, 0.18f, Gri, X - s * 0.9f, Y + 0.6f, Zk - 0.5f + a); Kutu(1.4f, 0.16f, 0.16f, Gri, X - s * 0.3f, Y + 1.85f, Zk - 0.5f + a); }
		}
	}
	// denize bakan bordada iki güverte vinci, bomları desteğinde
	for (int32 v = 0; v < 2; ++v)
	{
		const float Zv = v ? 42.f : -40.f, Yn = v ? -1.f : 1.f, X = -En * 0.5f + 2.6f; const FLinearColor Ma = Hx(0xcfd2cf), Mk = Hx(0x9ea3a0);
		Sil(1.6f, 12.f, Ma, X, Gv + 6.f, Zv); Kutu(4.2f, 3.4f, 4.6f, Ma, X, Gv + 13.5f, Zv); Kutu(1.8f, 1.6f, 1.4f, Cam, X + 1.2f, Gv + 13.9f, Zv - 2.3f, 0, 0.1f);
		Kutu(1.1f, 1.1f, 30.f, Mk, X, Gv + 13.7f, Zv + Yn * 15.f, 0, 0.6f, Yn * 3.f); Kutu(0.7f, 12.6f, 0.7f, Mk, X, Gv + 6.3f, Zv + Yn * 27.f);
	}
	// römorkörler
	for (float Zr : { 64.f, -70.f })
	{
		const float X = -En * 0.5f - 6.f, Y = 0.6f; Kutu(8.f, 2.4f, 23.f, Hx(0xc7362b), X, Y, Zr); Kutu(8.2f, 0.6f, 23.2f, Koyu, X, Y - 1.5f, Zr); Kutu(8.1f, 0.5f, 23.1f, Hx(0x2a2c2e), X, Y + 1.35f, Zr);
		Kutu(5.f, 2.6f, 7.f, Beyaz, X, Y + 2.9f, Zr - 2.f); Kutu(4.4f, 2.f, 3.6f, Beyaz, X, Y + 5.2f, Zr - 2.6f); Kutu(4.5f, 0.8f, 3.7f, Cam, X, Y + 5.6f, Zr - 2.6f, 0, 0.1f); Sil(0.12f, 4.f, Beyaz, X, Y + 7.6f, Zr - 2.6f);
		for (int32 k = -3; k <= 3; ++k) for (float s : { -1.f, 1.f }) G->Shape(G->Cyl, W(Xt + X + s * 4.1f, Yt + Y + 0.3f, Zr + k * 3.f), FVector(1.1f, 1.1f, 0.7f), FRotator(0, Yaw, 90.f), Koyu, 0, 0.8f);
	}

	// ---- güverte yükü: üç tür ayrı kökte, seferin yükü görünür (Klasik yiginKur, yukle)
	auto Kok = [&](int32 k) { USceneComponent* S = NewObject<USceneComponent>(this); S->SetupAttachment(RootComponent); S->RegisterComponent(); GemiYuk[k] = S; return S; };
	auto Ornek = [&](USceneComponent* P, const FLinearColor& R, int32 Tur)
	{
		UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this); I->SetStaticMesh(G->Cube); I->SetMaterial(0, G->Mat(R, Tur, 0.7f)); I->SetCollisionEnabled(ECollisionEnabled::NoCollision); I->SetupAttachment(P); I->RegisterComponent(); return I;
	};
	auto Koy = [&](UInstancedStaticMeshComponent* I, float Ex, float Ey, float Ez, float X, float Y, float Zz) { I->AddInstance(FTransform(FRotator(0, Yaw, 0), W(Xt + X, Yt + Y, Zz) * 100.f, FVector(Ez, Ex, Ey)), true); };
	const float Yg = Gv + 0.55f; const FLinearColor Ahsap = Hx(0x8a6a43);
	{
		// kanat: üç sıra, üç kat; kök kıçta, mavi kök ve gri uç çerçevesi
		USceneComponent* K = Kok(0); UInstancedStaticMeshComponent* Mv = Ornek(K, Hx(0x2a63b8), 0); UInstancedStaticMeshComponent* Gr = Ornek(K, Hx(0xaab2b8), 0); UInstancedStaticMeshComponent* Tk = Ornek(K, Ahsap, 5);
		UProceduralMeshComponent* M = NewObject<UProceduralMeshComponent>(this); M->SetupAttachment(K); M->RegisterComponent(); M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		TArray<FVector> V, N; TArray<int32> T; TArray<FVector2D> UV; TArray<FLinearColor> Cl; TArray<FProcMeshTangent> Tg; constexpr int32 Kes = 16, Cev = 14; constexpr float Boy = 70.f, Z0 = -40.f, KatY = 3.4f;
		for (float X : { -6.2f, 0.f, 6.2f }) for (int32 k = 0; k < 3; ++k)
		{
			const float Y = Yg + 1.45f + k * KatY; const int32 Bs = V.Num();
			for (int32 i = 0; i <= Kes; ++i)
			{
				const float t = (float)i / Kes, Ke = t < 0.2f ? FMath::Lerp(2.7f, 4.2f, Yumusak(0.f, 0.2f, t)) : FMath::Lerp(4.2f, 0.5f, FMath::Pow((t - 0.2f) / 0.8f, 0.9f)), Kl = FMath::Lerp(2.7f, 0.12f, FMath::Pow(t, 0.45f));
				for (int32 j = 0; j < Cev; ++j)
				{
					const float A = j * UE_TWO_PI / Cev, Cx = FMath::Cos(A), Sx = FMath::Sin(A);
					V.Add(W(Xt + X + Cx * Ke * 0.5f, Yt + Y + Sx * Kl * 0.5f, Z0 + t * Boy) * 100.f);
					N.Add((FVector(LimX.X, LimX.Y, 0) * (Cx / Ke) + FVector(0, 0, Sx / Kl)).GetSafeNormal()); UV.Add(FVector2D::ZeroVector);
				}
			}
			for (int32 i = 0; i < Kes; ++i) for (int32 j = 0; j < Cev; ++j) { const int32 a = Bs + i * Cev + j, b = Bs + i * Cev + (j + 1) % Cev, c = a + Cev, d = b + Cev; T.Append({ a, b, d, a, d, c, a, d, b, a, c, d }); }
			for (float s : { -1.f, 1.f }) { Koy(Mv, 0.3f, KatY, 0.6f, X + s * 2.6f, Y + 0.25f, Z0 + 1.f); Koy(Gr, 0.3f, KatY, 0.6f, X + s * 2.2f, Y + 0.25f, Z0 + Boy * 0.7f); }
			Koy(Mv, 5.2f, 0.25f, 0.6f, X, Y - 1.5f, Z0 + 1.f); Koy(Gr, 4.4f, 0.25f, 0.6f, X, Y - 1.5f, Z0 + Boy * 0.7f); Koy(Tk, 1.6f, FMath::Max(0.2f, 1.f), 0.5f, X, Y - 1.05f, Z0 + Boy * 0.7f);
		}
		M->CreateMeshSection_LinearColor(0, V, T, N, UV, Cl, Tg, false); M->SetMaterial(0, G->Mat(FLinearColor(0.88f, 0.89f, 0.9f), 0, 0.35f));
	}
	{
		// kule parçaları eyerlerde
		USceneComponent* K = Kok(1); UInstancedStaticMeshComponent* Tk = Ornek(K, Ahsap, 5); UStaticMesh* Sg = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gen/Araba/SM_kule_segment.SM_kule_segment"));
		for (float X : { -6.2f, 0.f, 6.2f }) for (float Zz = -29.f; Zz < 40.f; Zz += 24.5f)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(Sg ? Sg : G->Cyl); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(K); C->RegisterComponent();
			C->SetWorldLocationAndRotation(W(Xt + X, Yt + Yg + 2.45f, Zz) * 100.f, FRotator(0, Yaw + (Sg ? ATurArac::GercekYaw : 0.f), 0));
			if (!Sg) { C->SetWorldRotation(FRotator(90.f, Yaw, 0)); C->SetWorldScale3D(FVector(4.4f, 4.4f, 22.f)); C->SetMaterial(0, G->Mat(Beyaz, 0, 0.4f)); }
			for (float a : { -8.f, 8.f }) Koy(Tk, 3.6f, 0.7f, 0.6f, X, Yg + 0.2f, Zz + a);
		}
	}
	{
		// kasalar: iki sıra, üçerli
		USceneComponent* K = Kok(2); UInstancedStaticMeshComponent* Ks = Ornek(K, FLinearColor(0.9f, 0.72f, 0.5f), 5); UInstancedStaticMeshComponent* Tk = Ornek(K, Ahsap * 0.6f, 5);
		for (float X : { -5.f, 5.f }) for (float Zz = -34.f; Zz < 46.f; Zz += 3.2f)
		{
			Koy(Ks, 2.4f, 2.4f, 2.6f, X, Yg + 1.35f, Zz); for (float a : { -1.f, 1.f }) { Koy(Tk, 2.5f, 0.16f, 0.14f, X, Yg + 1.35f + a, Zz + 1.32f); Koy(Tk, 0.14f, 2.4f, 0.14f, X + a * 1.2f, Yg + 1.35f, Zz + 1.32f); Koy(Tk, 0.3f, 0.2f, 2.6f, X + a * 0.8f, Yg + 0.05f, Zz); }
		}
	}
	GemiYukle(TEXT("kanat"));
	UE_LOG(LogTemp, Warning, TEXT("KERVAN liman: tir basi S %.1f, gumruk %.1f, kapi %.1f; saha (%.0f, %.0f), gemi (%.0f, %.0f)"), KvBasS, GumrukS, KapiS, LimanW(0, 0).X, LimanW(0, 0).Y, LimanW(-88, 0).X, LimanW(-88, 0).Y);
}

void ATurHarita::GemiYukle(const FString& Is)
{
	const int32 K = Is == TEXT("kule") ? 1 : Is == TEXT("kasa") ? 2 : 0;
	for (int32 k = 0; k < 3; ++k) if (GemiYuk[k]) GemiYuk[k]->SetVisibility(k == K, true);
}

void ATurOyun::KvLimanVinc()
{
	// Klasik LV: 64 m bomlu kırmızı liman vinci rıhtımda, bomu geminin üstünde. Paleti rıhtım kenarına oturur (saha betonunun üstünde)
	if (!H || !H->bLiman || KvVincL) return;
	KvVincL = GetWorld()->SpawnActor<AKvVinc>(); if (!KvVincL) return;
	const FVector2D P = H->LimanW(-66.f, -40.f), Q = H->LimanW(-92.f, -14.f);
	KvVincL->Kur(G, FTransform(FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(-H->LimX.Y, -H->LimX.X)), 0), FVector(P.X, P.Y, H->Z(P)) * 100.f), 64.f, true);
	KvVincL->Yonel(FVector(Q.X, Q.Y, 0.f) * 100.f, 0.f); KvVincL->Hal();
}

void ATurOyun::KvLimanTick()
{
	// Klasik can.roof saydamlaşır: kamera kanopinin üstünden bakarken çatı görünmez, altından geçerken durur
	if (!H || !H->GumrukCati) return;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC || !PC->PlayerCameraManager) return;
	const FVector K = PC->PlayerCameraManager->GetCameraLocation() / 100.f; const FVector2D L = H->LimanL(FVector2D(K)), C = H->LimanL(RotaNokta(H->GumrukS));
	const bool bGiz = K.Z > 3.f + 7.f && FMath::Abs(L.X) < 30.f && L.Y > C.Y - 6.f && L.Y < C.Y + 60.f && FVector2D::Distance(Ben.P, RotaNokta(H->GumrukS)) < 45.f;
	if (H->GumrukCati->IsVisible() == bGiz) H->GumrukCati->SetVisibility(!bGiz, true);
	// deneme (-KvLimanFoto): sahanın sabit kameralı kareleri
	static const bool bF = FParse::Param(FCommandLine::Get(), TEXT("KvLimanFoto")); static int32 Fk = 0; static float Ft = 0.f; static ACameraActor* Km = nullptr;
	struct FKare { const TCHAR* Ad; float P[3], Q[3]; };   // Klasik yerel: x, z, yükseklik
	static const FKare Kr[] = { { TEXT("lim_kus"), { 70, 95, 60 }, { -45, -5, 3 } }, { TEXT("lim_gemi"), { -20, 62, 9 }, { -88, -8, 8 } }, { TEXT("lim_kopru"), { -55, -70, 14 }, { -90, -45, 13 } }, { TEXT("lim_gumruk"), { 1, 14, 5.5f }, { 3, -22, 6 } },
		{ TEXT("lim_antrepo"), { -14, 38, 6 }, { 34, 6, 6 } }, { TEXT("lim_konteyner"), { -22, 6, 6 }, { -46, -22, 5 } }, { TEXT("lim_deniz"), { -190, 60, 22 }, { -70, 0, 6 } }, { TEXT("lim_yol"), { 60, -60, 60 }, { 110, -190, 3 } } };
	if (bF) { static bool bY = false; FString Yk; if (!bY && FParse::Value(FCommandLine::Get(), TEXT("KvGemiYuk="), Yk)) H->GemiYukle(Yk); bY = true; }
	if (!bF || bKvBelge || KvPst < 2 || Fk > 2 * (int32)UE_ARRAY_COUNT(Kr)) return;
	APlayerController* Pc = GetWorld()->GetFirstPlayerController(); Ft += GetWorld()->GetDeltaSeconds();
	if (Fk == 2 * (int32)UE_ARRAY_COUNT(Kr)) { if (Ft > 0.3f) { Pc->SetViewTarget(Pc->GetPawn()); ++Fk; } return; }
	const FKare& F = Kr[Fk / 2];
	if (Fk % 2 == 0)
	{
		if (Ft < 0.3f) return;
		if (!Km) { Km = GetWorld()->SpawnActor<ACameraActor>(); Km->GetCameraComponent()->SetFieldOfView(70.f); Km->GetCameraComponent()->bConstrainAspectRatio = false; }
		const FVector A(H->LimanW(F.P[0], F.P[1]), F.P[2] + 3.f), B(H->LimanW(F.Q[0], F.Q[1]), F.Q[2] + 3.f); Km->SetActorLocationAndRotation(A * 100.f, (B - A).Rotation()); Pc->SetViewTarget(Km); Ft = 0.f; ++Fk;
	}
	else if (Ft > 1.f) { Foto(F.Ad); Ft = 0.f; ++Fk; }
}
