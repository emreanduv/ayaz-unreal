#include "KervanVinc.h"
#include "AyazGame.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

UStaticMeshComponent* AKvVinc::Par(UStaticMesh* M, USceneComponent* P, FVector L, FVector Sz, FRotator R, UMaterialInterface* Mt, bool bGolge)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(M); C->SetMaterial(0, Mt); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(bGolge);
	C->SetupAttachment(P); C->RegisterComponent();
	C->SetRelativeLocation(L * 100.f); C->SetRelativeRotation(R); C->SetRelativeScale3D(Sz);   // küp ve silindir 1 m
	return C;
}

void AKvVinc::Seg(UStaticMeshComponent* C, const FVector& A, const FVector& B)
{
	const FVector D = B - A; const FVector S = C->GetRelativeScale3D();
	C->SetWorldLocationAndRotation((A + B) * 0.5f, FRotationMatrix::MakeFromZ(D.GetSafeNormal(KINDA_SMALL_NUMBER, FVector::UpVector)).Rotator());
	C->SetRelativeScale3D(FVector(S.X, S.Y, FMath::Max(5.f, D.Size()) / 100.f));
}

void AKvVinc::Kur(ACity* G, const FTransform& Yer, float BomM, bool bLiman)
{
	if (Kok || !G) return;
	Bom = FMath::Max(12.f, BomM); Dl = FMath::Max(14.f, Bom * 0.28f);
	auto Dugum = [&](USceneComponent* P, FVector L) { USceneComponent* S = NewObject<USceneComponent>(this); if (P) S->SetupAttachment(P); S->RegisterComponent(); S->SetRelativeLocation(L * 100.f); return S; };
	Kok = NewObject<USceneComponent>(this); SetRootComponent(Kok); Kok->RegisterComponent(); SetActorTransform(Yer);
	auto M = [&](uint8 R, uint8 Gr, uint8 B, float Pr) { return G->Mat(FLinearColor::FromSRGBColor(FColor(R, Gr, B)), 0, Pr); };
	UMaterialInterface* Sari = bLiman ? M(0xc7, 0x36, 0x2b, 0.45f) : M(0xf0, 0xb2, 0x1b, 0.45f);    // Klasik MAT.yellow (liman vinci kırmızı)
	UMaterialInterface* SariK = bLiman ? M(0x8f, 0x24, 0x1c, 0.5f) : M(0xc8, 0x8a, 0x10, 0.5f);   // MAT.yellowD
	UMaterialInterface* Ikaz = M(0xf0, 0xb2, 0x1b, 0.45f);                                          // korkuluk: liman vincinde de sarı
	UMaterialInterface* KancaM = M(0xe0, 0xb2, 0x1c, 0.5f);                                         // kanca bloğu ve kaldırma kirişi
	UMaterialInterface* Koyu = M(0x2a, 0x2d, 0x30, 0.75f); UMaterialInterface* Pabuc = M(0x3b, 0x3f, 0x42, 0.7f); UMaterialInterface* Agirlik = M(0x4a, 0x4d, 0x50, 0.8f);
	UMaterialInterface* Cam = G->Mat(FLinearColor(0.03f, 0.05f, 0.07f), 0, 0.05f, 0.6f); UMaterialInterface* Celik = M(0x9a, 0x9d, 0xa0, 0.35f);
	UMaterialInterface* Tel = M(0x1a, 0x1a, 0x1a, 0.6f); UMaterialInterface* Kirmizi = M(0xd3, 0x26, 0x1d, 0.4f);
	UStaticMesh* Kup = G->Cube; UStaticMesh* Sil = G->Cyl; const FRotator R0 = FRotator::ZeroRotator, Yan(0, 0, 90.f);
	// örnekli kutular: palet pabuçları ve bom kafesi tek çizimde
	auto Ornekli = [&](USceneComponent* P, UMaterialInterface* Mt) { UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this); I->SetStaticMesh(Kup); I->SetMaterial(0, Mt); I->SetCollisionEnabled(ECollisionEnabled::NoCollision); I->SetupAttachment(P); I->RegisterComponent(); return I; };
	UInstancedStaticMeshComponent* Pb = Ornekli(Kok, Pabuc);
	for (int32 s = -1; s <= 1; s += 2)
	{
		const float Y = s * 3.4f;
		Par(Kup, Kok, FVector(0, Y, 0.6f), FVector(6.4f, 2.1f, 1.1f), R0, Koyu);
		for (float X : { -3.2f, 3.2f }) Par(Sil, Kok, FVector(X, Y, 0.6f), FVector(1.1f, 1.1f, 2.1f), Yan, Koyu);
		for (float X : { -2.2f, -1.1f, 0.f, 1.1f, 2.2f }) Par(Sil, Kok, FVector(X, Y + s * 1.07f, 0.32f), FVector(0.44f, 0.44f, 0.08f), Yan, Celik, false);
		Par(Kup, Kok, FVector(0, Y + s * 1.08f, 0.95f), FVector(6.2f, 0.08f, 0.3f), R0, SariK);
		for (int32 k = -8; k <= 8; ++k) for (float Zp : { 0.03f, 1.17f }) Pb->AddInstance(FTransform(R0, FVector(k * 0.4f, Y, Zp) * 100.f, FVector(0.3f, 2.2f, 0.07f)));
	}
	Par(Kup, Kok, FVector(0, 0, 1.2f), FVector(4.f, 6.f, 1.f), R0, Koyu);
	Par(Sil, Kok, FVector(0, 0, 1.78f), FVector(4.6f, 4.6f, 0.36f), R0, Koyu);
	// üst yapı (+X bom yönü): makine dairesi, ızgara, korkuluk, kabin, karşı ağırlık
	Ust = Dugum(Kok, FVector(0, 0, 1.6f));
	Par(Kup, Ust, FVector(-0.6f, 0, 1.4f), FVector(6.f, 5.6f, 2.4f), R0, Sari);
	for (int32 s = -1; s <= 1; s += 2)
	{
		Par(Kup, Ust, FVector(-1.4f, s * 2.81f, 1.5f), FVector(2.4f, 0.04f, 1.2f), R0, Koyu, false);
		for (float X : { -2.6f, -0.6f, 1.4f }) Par(Kup, Ust, FVector(X, s * 2.7f, 3.05f), FVector(0.06f, 0.06f, 0.9f), R0, Ikaz, false);
		Par(Kup, Ust, FVector(-0.6f, s * 2.7f, 3.5f), FVector(4.2f, 0.06f, 0.06f), R0, Ikaz, false);
	}
	// kabin Klasik'te bom yönüne bakınca sağdadır (three.js z ekseni burada ters düşer)
	Par(Kup, Ust, FVector(1.6f, 2.2f, 2.6f), FVector(2.6f, 2.2f, 2.6f), R0, SariK);
	Par(Kup, Ust, FVector(1.7f, 2.2f, 3.0f), FVector(2.45f, 2.26f, 1.2f), R0, Cam, false);
	Par(Kup, Ust, FVector(2.92f, 2.2f, 2.8f), FVector(0.06f, 1.9f, 1.5f), R0, Cam, false);
	for (int32 k = 0; k < 5; ++k) Par(Kup, Ust, FVector(-3.8f, 0, 0.62f + k * 0.6f), FVector(2.4f, 5.f, 0.56f), R0, Agirlik);
	// ikaz şeridi: Klasik'in 256x32 dokusu, 4,8 x 0,5 m; sarı zemin üstünde sağa yatık siyah bantlar (28 pikselde bir, 14 piksel, kenarda kırpılır)
	{
		UProceduralMeshComponent* Sr = NewObject<UProceduralMeshComponent>(this);
		Sr->SetupAttachment(Ust); Sr->RegisterComponent(); Sr->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sr->SetCastShadow(false);
		auto Serit = [&](int32 No, const TArray<TArray<FVector2D>>& Cok, float X, UMaterialInterface* Mt)
		{
			TArray<FVector> V, N; TArray<int32> T;
			for (const TArray<FVector2D>& C : Cok)
			{
				const int32 B = V.Num();
				for (const FVector2D& P : C) { V.Add(FVector(X, -2.4f + P.X * 4.8f / 256.f, 2.65f + P.Y * 0.5f / 32.f) * 100.f); N.Add(FVector(-1, 0, 0)); }
				for (int32 k = 1; k + 1 < C.Num(); ++k) T.Append({ B, B + k, B + k + 1, B, B + k + 1, B + k });   // iki yönlü: görünmeyen yüz zaten elenir
			}
			Sr->CreateMeshSection(No, V, T, N, TArray<FVector2D>(), TArray<FColor>(), TArray<FProcMeshTangent>(), false);
			Sr->SetMaterial(No, Mt);
		};
		TArray<TArray<FVector2D>> Zemin, Bant;
		Zemin.Add({ FVector2D(0, 0), FVector2D(0, 32), FVector2D(256, 32), FVector2D(256, 0) });
		for (int32 x = -32; x < 256; x += 28)
		{
			// yatık bandı [0,256] aralığına kırp (Sutherland-Hodgman, iki dik kenar)
			TArray<FVector2D> C = { FVector2D(x, 0), FVector2D(x + 32, 32), FVector2D(x + 46, 32), FVector2D(x + 14, 0) };
			for (int32 Kn = 0; Kn < 2; ++Kn)
			{
				auto Uz = [Kn](const FVector2D& P) { return Kn ? 256.0 - P.X : P.X; };
				TArray<FVector2D> Y;
				for (int32 k = 0; k < C.Num(); ++k)
				{
					const FVector2D A = C[k], B = C[(k + 1) % C.Num()]; const double a = Uz(A), b = Uz(B);
					if (a >= 0) Y.Add(A);
					if ((a > 0 && b < 0) || (a < 0 && b > 0)) Y.Add(A + (B - A) * (a / (a - b)));
				}
				C = Y;
			}
			if (C.Num() > 2) Bant.Add(C);
		}
		Serit(0, Zemin, -5.02f, M(0xf2, 0xc2, 0x1b, 0.6f)); Serit(1, Bant, -5.04f, M(0x11, 0x11, 0x11, 0.6f));
	}
	// kafes bom: dört köşe borusu, bağlar ve çaprazlar; ayak ve baş daralır
	BomK = Dugum(Ust, FVector(2.4f, 0, 2.4f));
	const float Bw = 0.75f, Z0 = 2.f, Z1 = Bom - 2.f;
	for (int32 a = -1; a <= 1; a += 2) for (int32 b = -1; b <= 1; b += 2)
	{
		Par(Kup, BomK, FVector(a * Bw, b * Bw, (Z0 + Z1) * 0.5f), FVector(0.16f, 0.16f, Z1 - Z0), R0, Sari);
		auto Boru = [&](FVector A, FVector B) { Par(Kup, BomK, (A + B) * 0.5f, FVector(0.16f, 0.16f, (B - A).Size()), FRotationMatrix::MakeFromZ(B - A).Rotator(), Sari); };
		Boru(FVector(0, b * 0.35f, 0), FVector(a * Bw, b * Bw, Z0));
		Boru(FVector(a * Bw, b * Bw, Z1), FVector(a * 0.3f, b * 0.35f, Bom));
	}
	UInstancedStaticMeshComponent* Kf = Ornekli(BomK, Sari);
	const int32 Nb = FMath::RoundToInt((Z1 - Z0) / 1.6f); const float Bz = (Z1 - Z0) / Nb;
	auto Cubuk = [&](FVector A, FVector B, float K) { Kf->AddInstance(FTransform(FRotationMatrix::MakeFromZ(B - A).ToQuat(), (A + B) * 50.f, FVector(K, K, (B - A).Size()))); };
	for (int32 k = 0; k <= Nb; ++k)
	{
		const float Za = Z0 + k * Bz, Zb = Za + Bz; const float T = (k & 1) ? 1.f : -1.f;
		for (int32 s = -1; s <= 1; s += 2)
		{
			Cubuk(FVector(s * Bw, -Bw, Za), FVector(s * Bw, Bw, Za), 0.07f); Cubuk(FVector(-Bw, s * Bw, Za), FVector(Bw, s * Bw, Za), 0.07f);
			if (k < Nb) { Cubuk(FVector(s * Bw, -T * Bw, Za), FVector(s * Bw, T * Bw, Zb), 0.08f); Cubuk(FVector(-T * Bw, s * Bw, Za), FVector(T * Bw, s * Bw, Zb), 0.08f); }
		}
	}
	Par(Kup, BomK, FVector(0, 0, Bom), FVector(1.1f, 1.6f, 1.2f), R0, SariK);
	for (float Y : { -0.45f, 0.45f }) Par(Sil, BomK, FVector(0.3f, Y, Bom + 0.3f), FVector(1.1f, 1.1f, 0.18f), Yan, Koyu);
	// direk (derrick) ve gergi halatları
	const float Da = 0.5f; const FVector Dp(0.6f, 0, 2.6f), Dt = Dp + FVector(-FMath::Sin(Da) * Dl, 0, FMath::Cos(Da) * Dl);
	for (float Y : { -0.55f, 0.55f }) Par(Kup, Ust, (Dp + Dt) * 0.5f + FVector(0, Y, 0), FVector(0.22f, 0.22f, Dl), FRotationMatrix::MakeFromZ(Dt - Dp).Rotator(), Sari);
	const int32 Nd = FMath::RoundToInt(Dl / 1.75f);
	for (int32 k = 1; k < Nd; ++k) Par(Kup, Ust, FMath::Lerp(Dp, Dt, k / (float)Nd), FVector(0.1f, 1.1f, 0.1f), R0, Sari, false);
	Par(Kup, Ust, Dt, FVector(0.6f, 1.4f, 0.8f), R0, SariK);
	for (int32 s = -1; s <= 1; s += 2)
	{
		const FVector A = Dt + FVector(0, s * 0.5f, 0), B(-4.8f, s * 1.5f, 3.6f);
		Par(Sil, Ust, (A + B) * 0.5f, FVector(0.08f, 0.08f, (B - A).Size()), FRotationMatrix::MakeFromZ(B - A).Rotator(), Tel, false);
	}
	for (int32 k = 0; k < 4; ++k) Pend.Add(Par(Sil, Kok, FVector::ZeroVector, FVector(0.08f, 0.08f, 1.f), R0, Tel, false));
	for (int32 k = 0; k < 3; ++k) Halat.Add(Par(Sil, Kok, FVector::ZeroVector, FVector(0.07f, 0.07f, 1.f), R0, Tel, false));
	// kanca bloğu
	KancaK = Dugum(Kok, FVector::ZeroVector);
	Par(Kup, KancaK, FVector(0, 0, 0.8f), FVector(0.9f, 0.55f, 1.2f), R0, KancaM);
	for (float X : { -0.22f, 0.f, 0.22f }) Par(Sil, KancaK, FVector(X, 0.3f, 1.05f), FVector(0.56f, 0.56f, 0.1f), Yan, Koyu, false);   // makaralar
	for (int32 s = -1; s <= 1; s += 2) Par(Kup, KancaK, FVector(s * 0.47f, 0, 0.8f), FVector(0.06f, 0.5f, 1.f), R0, Kirmizi);
	Par(Sil, KancaK, FVector(0, 0, 0.1f), FVector(0.16f, 0.16f, 0.3f), R0, Celik);
	Par(Kup, KancaK, FVector(0.14f, 0, -0.1f), FVector(0.1f, 0.1f, 0.3f), FRotator(20.f, 0, 0), Celik); Par(Kup, KancaK, FVector(0.f, 0, -0.24f), FVector(0.34f, 0.1f, 0.1f), R0, Celik);
	// kaldırma kirişi ve sapanlar
	Kiris = Par(Kup, Kok, FVector::ZeroVector, FVector(7.6f, 0.4f, 0.4f), R0, KancaM);
	for (int32 k = 0; k < 14; ++k) Sapan.Add(Par(Sil, Kok, FVector::ZeroVector, FVector(0.07f, 0.07f, 1.f), R0, Tel, false));
	Hal();
}

FVector AKvVinc::BomUcu() const { return BomK ? BomK->GetComponentTransform().TransformPosition(FVector(0.3f, 0, Bom + 0.3f) * 100.f) : GetActorLocation(); }

void AKvVinc::PendCiz()
{
	const FTransform U = Ust->GetComponentTransform(), B = BomK->GetComponentTransform();
	const FVector Dt(0.6f - FMath::Sin(0.5f) * Dl, 0, 2.6f + FMath::Cos(0.5f) * Dl);
	for (int32 k = 0; k < Pend.Num(); ++k)
	{
		const float Y = (k < 2 ? -1.f : 1.f) * (0.3f + (k % 2) * 0.18f);
		Seg(Pend[k], U.TransformPosition((Dt + FVector(0, Y * 0.6f, 0)) * 100.f), B.TransformPosition(FVector(-0.3f, Y, Bom - 0.2f) * 100.f));
	}
}

void AKvVinc::Yonel(const FVector& P, float Dt)
{
	// Klasik vincYonel: üst yapı noktaya döner, bom açısı uzaklıktan; asin(0,12…0,82), dt·2,5 yumuşak. Üst sınır 0,87: teslim halkasının en gerisinde duran tıra da (≈33 m) yetişsin
	if (!Ust) return;
	const FVector D = P - GetActorLocation(); const float K = Dt > 0.f ? FMath::Min(1.f, Dt * 2.5f) : 1.f;
	const float Yw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)), Simdi = Ust->GetComponentRotation().Yaw;
	const float Hl = FMath::Asin(FMath::Clamp((D.Size2D() / 100.f - 2.7f) / Bom, 0.12f, 0.87f));
	Ust->SetWorldRotation(FRotator(0, Simdi + FMath::FindDeltaAngleDegrees(Simdi, Yw) * K, 0));
	Luf += (Hl - Luf) * K;
	BomK->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(Luf), 0, 0));
	PendCiz();
}

void AKvVinc::Kanca(const FVector& P)
{
	if (!KancaK) return;
	KancaK->SetWorldLocationAndRotation(P, FRotator(0, Ust->GetComponentRotation().Yaw, 0));
	const FVector U = BomUcu(), A = P + FVector(0, 0, 135.f);
	static const FVector2D Ofs[3] = { { 18.f, 10.f }, { -18.f, 10.f }, { 0.f, -14.f } };
	for (int32 k = 0; k < Halat.Num(); ++k) { const FVector O(Ofs[k].X, Ofs[k].Y, 0); Seg(Halat[k], U + O * 0.6f, A + O); }
}

void AKvVinc::Aski(const FVector& Orta, float YawD, const float* KasaX, int32 N, float UstCm, bool bVar)
{
	if (!Kiris) return;
	Kiris->SetVisibility(bVar); for (int32 k = 0; k < Sapan.Num(); ++k) Sapan[k]->SetVisibility(bVar && k < 2 + 4 * N);
	if (!bVar) return;
	// Klasik askiKur: kanca yükün ağırlık merkezinin üstünde; kancadan iki sapan kirişin uçlarına, kirişten her kasanın dört köşesine
	const FRotator R(0, YawD, 0); const FVector Kc = Orta + FVector(0, 0, UstCm + KirisUst), Hk = Orta + FVector(0, 0, UstCm + KancaUst);
	Kiris->SetWorldLocationAndRotation(Kc, R);
	for (int32 s = 0; s < 2; ++s) Seg(Sapan[s], Hk - FVector(0, 0, 25.f), Kc + R.RotateVector(FVector(s ? 370.f : -370.f, 0, 15.f)));
	for (int32 i = 0; i < N; ++i) for (int32 k = 0; k < 4; ++k)
	{
		const FVector Kose((KasaX[i] + (k & 1 ? 0.78f : -0.78f)) * 100.f, (k & 2 ? 70.f : -70.f), UstCm);
		Seg(Sapan[2 + i * 4 + k], Kc + R.RotateVector(FVector(FMath::Clamp(KasaX[i] * 100.f, -370.f, 370.f), 0, -15.f)), Orta + R.RotateVector(Kose));
	}
}

void AKvVinc::Hal()
{
	if (!Ust) return;
	Aski(FVector::ZeroVector, 0, nullptr, 0, 0, false);
	BomK->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(Luf), 0, 0));
	PendCiz(); Kanca(BomUcu() - FVector(0, 0, 2400.f));
}
