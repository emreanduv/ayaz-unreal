// İSTANBUL TURU — açık şehir sürüşü (Midtown Madness 2 ruhu). Bir Mr. Anduv! yapımıdır.
#include "Tur.h"
#include "Misc/ScopeExit.h"
#include "Titresim.h"
#include "YaziTara.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "KismetProceduralMeshLibrary.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Components/PointLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/AudioComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Camera/CameraActor.h"
#include "CoreGlobals.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "TextureResource.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Algo/BinarySearch.h"
#include "Components/SpotLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/CoreDelegates.h"
// uygulama yaşam döngüsü (iOS: bildirim, arama, kilit ekranı)
#define KV_ARKA1 FCoreDelegates::ApplicationWillDeactivateDelegate
#define KV_ARKA2 FCoreDelegates::ApplicationWillEnterBackgroundDelegate
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "HAL/IConsoleManager.h"

// ---------------------------------------------------------------- coğrafya
// Enlem/boylam → metre. Başlangıç Eminönü (41.0170 K, 28.9714 D). X kuzey, Y doğu.
static FVector2D LL(double Lat, double Lon) { return FVector2D((float)((Lat - 41.0170) * 111200.0), (float)((Lon - 28.9714) * 83900.0)); }
static FVector2D Sag(const FVector2D& D) { return FVector2D(-D.Y, D.X); }
static float SegUz(const FVector2D& P, const FVector2D& A, const FVector2D& B, float* OutT = nullptr, FVector2D* OutQ = nullptr)
{
	const FVector2D AB = B - A;
	const float L2 = FMath::Max(AB.SizeSquared(), 0.0001f);
	const float Tt = FMath::Clamp(FVector2D::DotProduct(P - A, AB) / L2, 0.f, 1.f);
	const FVector2D Q = A + AB * Tt;
	if (OutT) *OutT = Tt;
	if (OutQ) *OutQ = Q;
	return FVector2D::Distance(P, Q);
}

// gerçek harita: OpenStreetMap (ODbL) → Tools/osm_hazirla.py → TurVeri.h
struct FOsmYol { int32 A, B; float HW; int32 Tek, Ara; };
#include "TurVeri.h"
#include "KervanSefer.h"
#include "KervanRapor.h"
#include "KervanVinc.h"
#include "KervanHalat.h"
#include "Engine/Font.h"
#include "EngineFontServices.h"
#include "Fonts/FontMeasure.h"
#include "Styling/CoreStyle.h"
#include "CanvasItem.h"
// adlı yerler (çapalar): TurVeri.h'deki GOsmCapa ile aynı sıra
static const TCHAR* GCapaAd[] = {
	TEXT("Eminönü"), TEXT("Galata Köprüsü"), TEXT("Karaköy"), TEXT("Tophane"), TEXT("Fındıklı"), TEXT("Kabataş"), TEXT("Dolmabahçe"), TEXT("Beşiktaş"),
	TEXT("Sirkeci"), TEXT("Sarayburnu"), TEXT("Ahırkapı"), TEXT("Kumkapı"), TEXT("Yenikapı"), TEXT("Samatya"), TEXT("Yedikule"), TEXT("Cağaloğlu"),
	TEXT("Sultanahmet"), TEXT("Çemberlitaş"), TEXT("Beyazıt"), TEXT("Laleli"), TEXT("Aksaray"), TEXT("Küçükpazar"), TEXT("Unkapanı"), TEXT("Azapkapı"),
	TEXT("Perşembe Pazarı"), TEXT("Saraçhane"), TEXT("Ortaköy"), TEXT("Taksim"), TEXT("Gümüşsuyu"), TEXT("Şişhane"), TEXT("Tepebaşı"), TEXT("Harbiye"),
	TEXT("Maçka"), TEXT("Atatürk Köprüsü"),
};
static_assert(UE_ARRAY_COUNT(GCapaAd) == UE_ARRAY_COUNT(GOsmCapa), "çapa sayısı TurVeri.h ile uyuşmalı");
static const float GHucre = 40.f;
// Mr. Anduv! FM parçaları (Tools/Art/Muzik/liste.txt ile aynı sıra; 0 = açılış teması)
static const TCHAR* GRadyo[][2] = {
	{ TEXT("Muz_acilis"), TEXT("Mr. Anduv! FM") },
	{ TEXT("Muz_midnight_on_the_bosphorus"), TEXT("Midnight on the Bosphorus") },
	{ TEXT("Muz_galata_after_midnight"), TEXT("Galata After Midnight") },
	{ TEXT("Muz_halic_te_altin_safak"), TEXT("Haliç'te Altın Şafak") },
	{ TEXT("Muz_midnight_ferry"), TEXT("Midnight Ferry") },
	{ TEXT("Muz_seven_hills_sunset"), TEXT("Seven Hills Sunset") },
	{ TEXT("Muz_golden_horn_pursuit"), TEXT("Golden Horn Pursuit") },
	{ TEXT("Muz_grand_bazaar_groove"), TEXT("Grand Bazaar Groove") },
	{ TEXT("Muz_istanbul_after_dark"), TEXT("Istanbul After Dark") },
	{ TEXT("Muz_sokaklarda_ucar"), TEXT("Sokaklarda Uçar") },
	{ TEXT("Muz_seven_hills_swagger"), TEXT("Seven Hills Swagger") },
	{ TEXT("Muz_nightfall_over_the_golden_horn"), TEXT("Nightfall Over the Golden Horn") },
	{ TEXT("Muz_midnight_in_istanbul"), TEXT("Midnight in Istanbul") },
	{ TEXT("Muz_dar_sokakta_dans"), TEXT("Dar Sokakta Dans") },
	{ TEXT("Muz_seven_hills_of_gold"), TEXT("Seven Hills of Gold") },
	{ TEXT("Muz_bazaar_mirage"), TEXT("Bazaar Mirage") },
	{ TEXT("Muz_islak_sokaklar"), TEXT("Islak Sokaklar") },
	{ TEXT("Muz_midnight_bazaar"), TEXT("Midnight Bazaar") },
	{ TEXT("Muz_sehir_uyurken"), TEXT("Şehir Uyurken") },
	{ TEXT("Muz_bu_yollar_bizim"), TEXT("Bu Yollar Bizim") },
	{ TEXT("Muz_geri_vitesi_unut"), TEXT("Geri Vitesi Unut") },
	{ TEXT("Muz_anatolian_funk_groove"), TEXT("Anatolian Funk Groove") },
};

static int64 HucreAnahtar(int32 I, int32 J) { return ((int64)(I + 100000) << 32) | (int64)(uint32)(J + 100000); }

// ================================================================ harita
ATurHarita::ATurHarita()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	Rng.Initialize(1923);
}

bool ATurHarita::Karada(const FVector2D& P) const
{
	const int32 I = FMath::FloorToInt((P.X - MkX0) / MkH), J = FMath::FloorToInt((P.Y - MkY0) / MkH);
	return I >= 0 && J >= 0 && I < MkNI && J < MkNJ && Maske[I * MkNJ + J] != 0;
}

const TArray<int32>& ATurHarita::Yakin(const FVector2D& P) const
{
	const TArray<int32>* L = Izgara.Find(HucreAnahtar(FMath::FloorToInt(P.X / GHucre), FMath::FloorToInt(P.Y / GHucre)));
	return L ? *L : Bos0;
}

float ATurHarita::YolUzakligi(const FVector2D& P, int32* OutYol) const
{
	float En = 1e9f; int32 Ei = 0;
	const TArray<int32>& L = Yakin(P);
	auto Bak = [&](int32 i) { const float D = SegUz(P, Dug[Yol[i].A].P, Dug[Yol[i].B].P) - Yol[i].HW; if (D < En) { En = D; Ei = i; } };
	if (L.Num()) for (int32 i : L) Bak(i);
	else for (int32 i = 0; i < Yol.Num(); ++i) Bak(i);
	if (OutYol) *OutYol = Ei;
	return En;
}

float ATurHarita::Sinirla(FVector2D& P, FVector2D& V, float Pay) const
{
	// Midtown Madness gibi: karada her yere gidilir (binalar, ağaçlar, direkler Carp ile engeller);
	// yalnız suyun üstünde yol/köprü bandında tutulur
	if (Karada(P)) return 0.f;
	const float Kaldirim = 2.5f - Pay;
	float En = 1e9f; FVector2D EnQ = P; float EnHW = 0.f;
	auto Bak = [&](int32 i) -> bool
	{
		const FTurYol& Y = Yol[i];
		FVector2D Q;
		const float D = SegUz(P, Dug[Y.A].P, Dug[Y.B].P, nullptr, &Q) - (Y.HW + Kaldirim);
		if (D < En) { En = D; EnQ = Q; EnHW = Y.HW + Kaldirim; }
		if (En <= 0.f) return true;
		for (int32 n : { Y.A, Y.B }) if (Dug[n].R > 0.f && FVector2D::Distance(P, Dug[n].P) < Dug[n].R) return true;
		return false;
	};
	const TArray<int32>& L = Yakin(P);
	if (L.Num()) { for (int32 i : L) if (Bak(i)) return 0.f; }
	else { for (int32 i = 0; i < Yol.Num(); ++i) if (Bak(i)) return 0.f; }
	FVector2D Nrm = P - EnQ;
	const float Ln = Nrm.Size();
	if (Ln < 0.001f) return 0.f;
	Nrm /= Ln;
	P = EnQ + Nrm * EnHW;
	const float Vn = FVector2D::DotProduct(V, Nrm);
	if (Vn > 0.f) { V -= Nrm * Vn * 1.3f; V *= 0.985f; return Vn; }
	return 0.f;
}

int32 ATurHarita::EnYakin(const FVector2D& P) const
{
	int32 Ei = 0; float En = 1e18f;
	for (int32 i = 0; i < Dug.Num(); ++i) { if (Kom[i].Num() == 0) continue; const float D = FVector2D::DistSquared(P, Dug[i].P); if (D < En) { En = D; Ei = i; } }
	return Ei;
}

TArray<int32> ATurHarita::Rota(int32 Den, int32 Hedef) const
{
	const int32 N = Dug.Num();
	TArray<float> Mes; Mes.Init(1e9f, N);
	TArray<int32> Once; Once.Init(-1, N);
	struct FK { float D; int32 U; bool operator<(const FK& O) const { return D < O.D; } };
	TArray<FK> Kuyruk;
	Mes[Den] = 0.f; Kuyruk.HeapPush({ 0.f, Den });
	while (Kuyruk.Num())
	{
		FK K; Kuyruk.HeapPop(K, EAllowShrinking::No);
		if (K.D > Mes[K.U]) continue;
		if (K.U == Hedef) break;
		for (int32 Yi : Kom[K.U])
		{
			const FTurYol& Y = Yol[Yi];
			const int32 O = Y.A == K.U ? Y.B : Y.A;
			const float Nd = K.D + Y.Len;
			if (Nd < Mes[O]) { Mes[O] = Nd; Once[O] = K.U; Kuyruk.HeapPush({ Nd, O }); }
		}
	}
	TArray<int32> R;
	for (int32 c = Hedef; c >= 0; c = Once[c]) { R.Insert(c, 0); if (c == Den) break; }
	return R;
}

FVector2D ATurHarita::Yon(int32 Den, int32 Hedef) const
{
	const TArray<int32> R = Rota(Den, Hedef);
	if (R.Num() > 1) return (Dug[R[1]].P - Dug[R[0]].P).GetSafeNormal();
	if (Kom[Den].Num()) { const FTurYol& Y = Yol[Kom[Den][0]]; return Y.A == Den ? Y.Dir : -Y.Dir; }
	return FVector2D(1, 0);
}

void ATurHarita::EngelEkle(FVector2D Cm, float YawDeg, float Derin, float En)
{
	FTurEngel E; E.C = Cm; E.F = FVector2D(FMath::Cos(FMath::DegreesToRadians(YawDeg)), FMath::Sin(FMath::DegreesToRadians(YawDeg)));
	E.HD = Derin * 0.5f; E.HE = En * 0.5f;
	const int32 Id = Engel.Add(E);
	const float Rr = FMath::Sqrt(E.HD * E.HD + E.HE * E.HE) + 3.f;
	for (int32 I = FMath::FloorToInt((Cm.X - Rr) / GHucre); I <= FMath::FloorToInt((Cm.X + Rr) / GHucre); ++I)
		for (int32 J = FMath::FloorToInt((Cm.Y - Rr) / GHucre); J <= FMath::FloorToInt((Cm.Y + Rr) / GHucre); ++J) EngelIz.FindOrAdd(HucreAnahtar(I, J)).Add(Id);
}

void ATurHarita::VincEngel(bool bKule)
{
	for (int32 k = 0; k < 2; ++k) if (Engel.IsValidIndex(VincE[k])) Engel[VincE[k]].C = (k == 1) == bKule ? (k ? VincBP : VincP) : FVector2D(1e7f, 1e7f);
}

void ATurHarita::EngelDaire(FVector2D Cm, float R)
{
	FTurEngel E; E.C = Cm; E.F = FVector2D(1, 0); E.HD = R; E.HE = -1.f;
	const int32 Id = Engel.Add(E);
	EngelIz.FindOrAdd(HucreAnahtar(FMath::FloorToInt(Cm.X / GHucre), FMath::FloorToInt(Cm.Y / GHucre))).Add(Id);
	// hücre sınırına yakınsa komşulara da
	for (int32 di = -1; di <= 1; ++di) for (int32 dj = -1; dj <= 1; ++dj)
	{
		if (!di && !dj) continue;
		const FVector2D Q = Cm + FVector2D(di, dj) * (R + 3.f);
		const int64 K = HucreAnahtar(FMath::FloorToInt(Q.X / GHucre), FMath::FloorToInt(Q.Y / GHucre));
		TArray<int32>& L = EngelIz.FindOrAdd(K); L.AddUnique(Id);
	}
}

float ATurHarita::Carp(FVector2D& P, FVector2D& V, float R) const
{
	const TArray<int32>* L = EngelIz.Find(HucreAnahtar(FMath::FloorToInt(P.X / GHucre), FMath::FloorToInt(P.Y / GHucre)));
	if (!L) return 0.f;
	float Darbe = 0.f;
	for (int32 Id : *L)
	{
		const FTurEngel& E = Engel[Id];
		const FVector2D D = P - E.C;
		FVector2D N; float Pen;
		if (E.HE < 0.f)
		{
			const float Ln = D.Size(); Pen = E.HD + R - Ln;
			if (Pen <= 0.f) continue;
			N = Ln > 0.01f ? D / Ln : FVector2D(1, 0);
		}
		else
		{
			const FVector2D Rt(-E.F.Y, E.F.X);
			const float Lx = FVector2D::DotProduct(D, E.F), Ly = FVector2D::DotProduct(D, Rt);
			const float Px = E.HD + R - FMath::Abs(Lx), Py = E.HE + R - FMath::Abs(Ly);
			if (Px <= 0.f || Py <= 0.f) continue;
			if (Px < Py) { N = E.F * (Lx >= 0.f ? 1.f : -1.f); Pen = Px; } else { N = Rt * (Ly >= 0.f ? 1.f : -1.f); Pen = Py; }
		}
		if (E.HE >= 0.f && YolUzakligi(P) < 1.5f) continue;    // yol ve kaldırım bandını hiçbir bina izi kapatmaz (ağaç/direk kapatır)
		P += N * Pen;
		const float Vn = FVector2D::DotProduct(V, N);
		if (Vn < 0.f) { V -= N * Vn * 1.35f; V *= 0.88f; Darbe = FMath::Max(Darbe, -Vn); }
	}
	return Darbe;
}

bool ATurHarita::IcindeMi(const FVector2D& P, float R) const
{
	const TArray<int32>* L = EngelIz.Find(HucreAnahtar(FMath::FloorToInt(P.X / GHucre), FMath::FloorToInt(P.Y / GHucre)));
	if (!L) return false;
	for (int32 Id : *L)
	{
		const FTurEngel& E = Engel[Id];
		if (E.HE < 0.f) continue;   // ağaç gövdesi kamerayı kesmez
		const FVector2D D = P - E.C;
		if (FMath::Abs(FVector2D::DotProduct(D, E.F)) < E.HD + R && FMath::Abs(FVector2D::DotProduct(D, FVector2D(-E.F.Y, E.F.X))) < E.HE + R) return true;
	}
	return false;
}

int32 ATurHarita::IsikRengi(int32 Dn, int32 Yi, float Zaman) const
{
	if (!IsikOfset.IsValidIndex(Dn) || IsikOfset[Dn] < 0.f) return -1;
	const FTurYol& Y = Yol[Yi];
	const FVector2D V = Dug[Y.A == Dn ? Y.B : Y.A].P - Dug[Dn].P;
	const float A = FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)) + 360.f, 180.f);
	const int32 F = (A >= 45.f && A < 135.f) ? 1 : 0;
	const float T = FMath::Fmod(Zaman + IsikOfset[Dn], 24.f);
	if (F == 0) return T < 10.f ? 2 : (T < 12.f ? 1 : 0);
	return (T >= 12.f && T < 22.f) ? 2 : (T >= 22.f ? 1 : 0);
}

void ATurHarita::IsikGuncelle(float Zaman)
{
	bool bKirli[3] = { false, false, false };
	for (FTurIsik& L : Isiklar)
	{
		const int32 R = IsikRengi(L.Dug, L.Yol, Zaman);
		if (R == L.Durum) continue;
		L.Durum = R;
		for (int32 k = 0; k < 3; ++k)
		{
			if (L.Ik[k] < 0 || !IsikHavuz.IsValidIndex(k) || !IsikHavuz[k]) continue;
			const bool bYan = (k == 0 && R == 0) || (k == 1 && R == 1) || (k == 2 && R == 2);
			FTransform T = L.T[k]; if (!bYan) T.SetScale3D(FVector(0.001f));
			IsikHavuz[k]->UpdateInstanceTransform(L.Ik[k], T, true, false, true);
			bKirli[k] = true;
		}
	}
	for (int32 k = 0; k < 3; ++k) if (bKirli[k] && IsikHavuz.IsValidIndex(k) && IsikHavuz[k]) IsikHavuz[k]->MarkRenderStateDirty();
}

bool ATurHarita::Bos(const FVector2D& C, float R) const
{
	for (const FVector& Yk : Yasak) if (FVector2D::Distance(C, FVector2D(Yk.X, Yk.Y)) < R + Yk.Z) return false;
	for (int32 i : Yakin(C))
	{
		const FTurYol& Y = Yol[i];
		if (SegUz(C, Dug[Y.A].P, Dug[Y.B].P) < Y.HW + 4.f + R) return false;
		for (int32 n : { Y.A, Y.B }) if (Dug[n].R > 0.f && FVector2D::Distance(C, Dug[n].P) < Dug[n].R + 6.f + R) return false;
	}
	return true;
}

bool ATurHarita::TabelaOnu(const FVector2D& P) const
{
	for (const FTurTabela& T : Tabelalar)
	{
		const FVector2D D = P - T.P;
		const double On = FVector2D::DotProduct(D, T.F);
		if (On > 0. && On < 10. && FMath::Abs(FVector2D::DotProduct(D, Sag(T.F))) < T.Yari + 0.4) return true;
	}
	return false;
}

FVector2D ATurHarita::DirekYeri(const FVector2D& K, const FVector2D& Yon, bool bIkiYon) const
{
	if (!TabelaOnu(K)) return K;
	for (float S = 0.4f; S <= 3.01f; S += 0.4f)
		for (int32 Y = 0; Y < (bIkiYon ? 2 : 1); ++Y)
		{
			const FVector2D P = K + Yon * (Y ? -S : S);
			if (Karada(P) && !IcindeMi(P, 0.3f) && !TabelaOnu(P)) { ++DirekKayan; return P; }
		}
	++DirekKalan;
	return K;
}

bool ATurHarita::PanoSigar(const FVector2D& C, const FVector2D& Yuz, int32 YolId) const
{
	// pano 9 m enli; çevresinde ve önündeki 9 m'de bina, ağaç, direk olmasın, başka yola taşmasın
	const FVector2D Yan = Sag(Yuz);
	for (float E = -4.8f; E <= 4.81f; E += 1.6f)
	{
		const FVector2D P = C + Yan * E;
		if (!Karada(P)) return false;
		for (int32 o : Yakin(P)) if (o != YolId && SegUz(P, Dug[Yol[o].A].P, Dug[Yol[o].B].P) < Yol[o].HW + 0.8f) return false;
	}
	auto Kapatir = [&](const FVector2D& M, const FVector2D& F, float HD, float HE, float Pay)
	{
		for (float E = -4.8f; E <= 4.81f; E += 1.6f)
			for (float On = -0.4f; On <= 9.f; On += 1.2f)
			{
				const FVector2D D = C + Yan * E + Yuz * On - M;
				if (FMath::Abs(FVector2D::DotProduct(D, F)) < HD + Pay && FMath::Abs(FVector2D::DotProduct(D, Sag(F))) < HE + Pay) return true;
			}
		return false;
	};
	for (const FTurEngel& E : Engel)
	{
		if (FVector2D::Distance(E.C, C) > 60.) continue;
		if (E.HE >= 0.f) { if (Kapatir(E.C, E.F, E.HD, E.HE, 1.7f)) return false; continue; }   // 1,7 m: cumba ve tente payı
		const float Tac = E.HD > 0.4f ? 4.2f : 0.3f;   // ağaç tacı / direk
		const FVector2D D = E.C - C;
		const double On = FVector2D::DotProduct(D, Yuz);
		if (On > -Tac && On < 9. && FMath::Abs(FVector2D::DotProduct(D, Yan)) < 4.5 + Tac) return false;
	}
	// Anadolu yakasının binaları engel listesinde değil: izlere doğrudan bak
	for (int32 i = 0; i < (int32)UE_ARRAY_COUNT(GOsmBina) / 6; ++i)
	{
		const float* B = &GOsmBina[i * 6];
		const FVector2D M(B[0], B[1]);
		if (FVector2D::Distance(M, C) > 60.) continue;
		const float A = FMath::DegreesToRadians(B[2]);
		if (Kapatir(M, FVector2D(FMath::Cos(A), FMath::Sin(A)), B[4] * 0.5f, B[3] * 0.5f, 1.7f)) return false;
	}
	return true;
}

float ATurHarita::Aciklik(const FVector2D& C, const FVector2D& Yon, float Yari, float En) const
{
	const float Yan = FMath::Min(En * 0.35f, 3.5f);
	for (float D = 0.25f; D < 6.f; D += 0.5f)
		for (int32 e = -1; e <= 1; ++e)
		{
			const FVector2D P = C + Yon * (Yari + D) + Sag(Yon) * (e * Yan);
			const TArray<int32>* L = BinaIz.Find(HucreAnahtar(FMath::FloorToInt(P.X / GHucre), FMath::FloorToInt(P.Y / GHucre)));
			if (!L) continue;
			for (int32 i : *L)
			{
				const float* B = &GOsmBina[i * 6];
				const FVector2D V = P - FVector2D(B[0], B[1]);
				if (FVector2D::Distance(C, FVector2D(B[0], B[1])) < 0.05) continue;   // kendisi
				const float A = FMath::DegreesToRadians(B[2]);
				const FVector2D F(FMath::Cos(A), FMath::Sin(A));
				if (FMath::Abs(FVector2D::DotProduct(V, F)) < B[4] * 0.5f && FMath::Abs(FVector2D::DotProduct(V, Sag(F))) < B[3] * 0.5f) return D;
			}
		}
	return 6.f;
}

void ATurHarita::Bina(FVector2D C, float Yaw, float En, float Derin, float Hh, int32 Stil)
{
	// İstanbul apartmanı: sıvalı pastel cephe, beyaz pencere pervazları, kiremit çatı, zemin katta dükkân
	static const FLinearColor Cephe[] = {
		{0.78f, 0.70f, 0.55f}, {0.80f, 0.58f, 0.40f}, {0.76f, 0.52f, 0.46f}, {0.70f, 0.72f, 0.70f}, {0.62f, 0.70f, 0.60f},
		{0.85f, 0.82f, 0.74f}, {0.72f, 0.62f, 0.70f}, {0.80f, 0.74f, 0.48f}
	};
	static const FLinearColor Tente[] = { {0.7f, 0.08f, 0.06f}, {0.06f, 0.3f, 0.12f}, {0.08f, 0.2f, 0.5f}, {0.85f, 0.55f, 0.08f} };
	static const TCHAR* Dukkan[] = { TEXT("BAKKAL"), TEXT("SİMİTÇİ"), TEXT("BERBER"), TEXT("LOKANTA"), TEXT("ECZANE"), TEXT("KIRTASİYE"), TEXT("ÇAY OCAĞI"), TEXT("KUNDURACI") };
	const FLinearColor Duvar = Cephe[Stil % 8];
	const FRotator R(0, Yaw, 0);
	const FVector F3 = R.Vector();
	const FVector2D F(F3.X, F3.Y), Rt = Sag(F);
	const FVector B(C.X, C.Y, 0.f);
	G->Box(B + FVector(0, 0, Hh * 0.5f), FVector(Derin, En, Hh), Yaw, Duvar, (Stil % 4 == 0) ? 3 : 7, 0.85f);
	// korniş ve kat silmeleri
	G->Box(B + FVector(0, 0, Hh + 0.15f) + F3 * (Derin * 0.5f + 0.2f), FVector(0.45f, En + 0.4f, 0.35f), Yaw, FLinearColor(0.9f, 0.88f, 0.82f), 0, 0.8f);
	const int32 Kat = FMath::Max(1, FMath::FloorToInt((Hh - 4.f) / 3.2f));
	const int32 Goz = FMath::Max(1, FMath::FloorToInt((En - 1.5f) / 2.8f));
	const FVector RtV(Rt.X, Rt.Y, 0);
	if (Stil % 4 == 3)
	{
		// düz çatılı apartman: korkuluk duvarı, su deposu, güneş paneli
		for (int32 k = -1; k <= 1; k += 2)
		{
			G->Box(B + FVector(0, 0, Hh + 0.5f) + F3 * (k * (Derin * 0.5f - 0.15f)), FVector(0.3f, En, 1.f), Yaw, Duvar * 0.92f, 0, 0.85f);
			G->Box(B + FVector(0, 0, Hh + 0.5f) + RtV * (k * (En * 0.5f - 0.15f)), FVector(Derin, 0.3f, 1.f), Yaw, Duvar * 0.92f, 0, 0.85f);
		}
		G->Shape(G->Cyl, B + FVector(0, 0, Hh + 1.1f) - F3 * (Derin * 0.2f) + RtV * (En * 0.22f), FVector(1.3f, 1.3f, 2.2f), FRotator(0, Yaw, 90.f), FLinearColor(0.92f, 0.92f, 0.9f), 0, 0.4f, 0.2f);
		G->Shape(G->Cube, B + FVector(0, 0, Hh + 1.0f) - F3 * (Derin * 0.2f) - RtV * (En * 0.18f), FVector(1.8f, 2.6f, 0.08f), FRotator(-25.f, Yaw + 180.f, 0), FLinearColor(0.05f, 0.08f, 0.16f), 0, 0.15f, 0.5f);
	}
	else
	{
		// kiremit çatı (iki eğim)
		const float Yari = Derin * 0.5f + 0.4f, Ac = 28.f;
		const float Uz = Yari / FMath::Cos(FMath::DegreesToRadians(Ac));
		const float Tepe = Yari * FMath::Tan(FMath::DegreesToRadians(Ac));
		const FLinearColor Kiremit = (Stil % 3 == 0) ? FLinearColor(0.82f, 0.74f, 0.7f) : FLinearColor(0.95f, 0.86f, 0.8f);
		G->Shape(G->Cube, B + FVector(0, 0, Hh + Tepe * 0.5f) + F3 * (Yari * 0.5f), FVector(Uz, En + 0.6f, 0.18f), FRotator(-Ac, Yaw, 0), Kiremit, 10, 0.75f);
		G->Shape(G->Cube, B + FVector(0, 0, Hh + Tepe * 0.5f) - F3 * (Yari * 0.5f), FVector(Uz, En + 0.6f, 0.18f), FRotator(Ac, Yaw, 0), Kiremit, 10, 0.75f);
		if (Rng.FRand() < 0.5f) G->Box(B + FVector(0, 0, Hh + Tepe * 0.6f) + RtV * (En * 0.25f), FVector(0.8f, 0.8f, 2.2f), Yaw, FLinearColor(0.45f, 0.25f, 0.18f), 3, 0.9f); // baca
	}
	// cumba: üst katlarda sokağa taşan kapalı çıkma (eski İstanbul evi)
	const bool bCumba = (Stil % 3 == 1) && Kat >= 2;
	const float CumbaEn = FMath::Min(En * 0.4f, 6.f);
	if (bCumba)
	{
		const float Alt = 5.4f - 1.4f, Ust = 5.4f + (Kat - 1) * 3.2f + 1.4f;
		const FVector Cp = B + F3 * (Derin * 0.5f + 0.6f) + FVector(0, 0, (Alt + Ust) * 0.5f);
		G->Box(Cp, FVector(1.2f, CumbaEn, Ust - Alt), Yaw, Duvar * 1.04f, (Stil % 2) ? 5 : 0, 0.8f);
		G->Box(Cp - FVector(0, 0, (Ust - Alt) * 0.5f + 0.1f), FVector(1.5f, CumbaEn + 0.3f, 0.2f), Yaw, FLinearColor(0.9f, 0.88f, 0.82f), 0, 0.8f);   // alt silme
		G->Box(Cp + FVector(0, 0, (Ust - Alt) * 0.5f + 0.1f), FVector(1.5f, CumbaEn + 0.3f, 0.2f), Yaw, FLinearColor(0.9f, 0.88f, 0.82f), 0, 0.8f);   // üst silme
		for (int32 k = 0; k < Kat; ++k)
			for (int32 b = -1; b <= 1; b += 2)
			{
				const FVector P = B + F3 * (Derin * 0.5f + 1.22f) + RtV * (b * CumbaEn * 0.24f) + FVector(0, 0, 5.4f + k * 3.2f);
				G->Box(P, FVector(0.06f, CumbaEn * 0.42f, 1.8f), Yaw, FLinearColor(0.93f, 0.92f, 0.88f), 0, 0.6f);
				G->Box(P + F3 * 0.03f, FVector(0.06f, CumbaEn * 0.34f, 1.55f), Yaw, FLinearColor(0.05f, 0.08f, 0.1f), 0, 0.08f);
			}
	}
	// pencereler
	for (int32 k = 0; k < Kat; ++k)
		for (int32 b = 0; b < Goz; ++b)
		{
			const float Yy = -En * 0.5f + 1.2f + (b + 0.5f) * ((En - 2.4f) / Goz);
			if (bCumba && FMath::Abs(Yy) < CumbaEn * 0.5f + 0.4f) continue;
			const FVector P = B + F3 * (Derin * 0.5f + 0.04f) + FVector(Rt.X, Rt.Y, 0) * Yy + FVector(0, 0, 5.4f + k * 3.2f);
			G->Box(P, FVector(0.06f, 1.35f, 1.8f), Yaw, FLinearColor(0.93f, 0.92f, 0.88f), 0, 0.6f);                  // pervaz
			G->Box(P + F3 * 0.03f, FVector(0.06f, 1.1f, 1.55f), Yaw, FLinearColor(0.05f, 0.08f, 0.1f), 0, 0.08f);   // cam
			if ((k + b + Stil) % 5 == 0) G->Box(P + F3 * 0.5f - FVector(0, 0, 1.0f), FVector(0.9f, 1.5f, 0.1f), Yaw, FLinearColor(0.3f, 0.3f, 0.32f), 0, 0.5f); // balkon
		}
	// zemin kat dükkânı
	if (Rng.FRand() < 0.65f)
	{
		const bool bLevha = Rng.FRand() < 0.6f;
		const int32 Ad = bLevha ? Rng.RandRange(0, 7) : 0;
		// ön cephe bitişik binaya bakıyorsa dükkân yola en yakın açık cepheye geçer; açık cephe yoksa konmaz
		float DYaw = Yaw, DYari = Derin * 0.5f, DEn = En;
		bool bOn = true;
		if (Aciklik(C, F, DYari, DEn) < 6.f)
		{
			float EnIyi = 1e9f;
			for (int32 k = 1; k <= 3; ++k)
			{
				const float A = Yaw + 90.f * k, Yr = (k == 2 ? Derin : En) * 0.5f, Ge = k == 2 ? En : Derin;
				const FVector Y3 = FRotator(0, A, 0).Vector();
				const FVector2D Y2(Y3.X, Y3.Y);
				const float Uz = YolUzakligi(C + Y2 * (Yr + 1.7f));   // tente ucu yola taşmasın
				if (Uz < 0.3f || Uz >= EnIyi || Aciklik(C, Y2, Yr, Ge) < 6.f) continue;
				EnIyi = Uz; DYaw = A; DYari = Yr; DEn = Ge; bOn = false;
			}
			if (bLevha) UE_LOG(LogTemp, Log, TEXT("TABELA %s: %s (%.0f, %.0f)"), bOn ? TEXT("kaldirildi") : TEXT("dondu"), Dukkan[Ad], C.X, C.Y);
			if (bOn) { ++DukkanKalkan; return; }
			++DukkanDonen;
		}
		const FVector D3 = FRotator(0, DYaw, 0).Vector();
		const FVector OnY = B + D3 * (DYari + 0.05f);
		G->Box(OnY + FVector(0, 0, 1.6f), FVector(0.08f, DEn * 0.8f, 2.6f), DYaw, FLinearColor(0.08f, 0.1f, 0.12f), 0, 0.1f);
		G->Box(OnY + D3 * 0.8f + FVector(0, 0, 3.2f), FVector(1.6f, DEn * 0.82f, 0.08f), DYaw, Tente[Stil % 4], 0, 0.8f);
		if (bLevha)
		{
			// cumbalı evde levha tentenin ön kenarında durur: duvardayken cumbanın alt silmesi yazının üstünü kesiyordu
			const bool bOnde = bCumba && bOn;
			const FVector Lv = OnY + D3 * (bOnde ? 1.5f : 0.06f) + FVector(0, 0, bOnde ? 3.67f : 3.75f);
			const float LvEn = FMath::Min(DEn * 0.7f, 7.f);
			UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(G); G->IsikliYazi(Tx);
			Tx->SetupAttachment(G->Root);
			Tx->RegisterComponent();
			Tx->SetWorldLocation((Lv + D3 * 0.06f) * 100.f);
			Tx->SetWorldRotation(FRotator(0, DYaw, 0));
			Tx->SetText(FText::FromString(Dukkan[Ad]));
			if (!bOn) Tx->ComponentTags.Add(TEXT("HepTara"));
			Tx->SetHorizontalAlignment(EHTA_Center);
			Tx->SetVerticalAlignment(EVRTA_TextCenter);
			Tx->SetWorldSize(55.f);
			float YaziEn = (float)Tx->GetTextLocalSize().Y;
			const float Sigan = LvEn * 100.f * 0.88f;   // dar cephede yazı levhaya sığacak kadar küçülür
			if (YaziEn > Sigan) { Tx->SetWorldSize(55.f * Sigan / YaziEn); YaziEn = Sigan; }
			G->Box(Lv, FVector(0.06f, LvEn, 0.8f), DYaw, FLinearColor(0.004f, 0.005f, 0.012f), 0, 0.95f, 1.f);   // metal 1: koyu zemin güneşi yansıtıp griye dönmesin
			Tabelalar.Add({ FVector2D(Lv.X, Lv.Y), FVector2D(D3.X, D3.Y), YaziEn * 0.005f });
		}
	}
}

void ATurHarita::Basit(FVector2D C, float Yaw, float En, float Derin, float Hh, int32 Stil)
{
	// uzaktaki / büyük bina: gerçek taban ve yükseklik, sıvalı ya da beton cephe, kiremit ya da düz çatı, ön cephede pencere bantları
	static const FLinearColor Cephe[] = {
		{0.78f, 0.70f, 0.55f}, {0.80f, 0.58f, 0.40f}, {0.76f, 0.52f, 0.46f}, {0.70f, 0.72f, 0.70f}, {0.62f, 0.70f, 0.60f},
		{0.85f, 0.82f, 0.74f}, {0.72f, 0.62f, 0.70f}, {0.80f, 0.74f, 0.48f}
	};
	const bool bYuksek = Hh > 26.f || En * Derin > 1400.f;
	const FLinearColor Duvar = bYuksek ? FLinearColor(0.74f, 0.74f, 0.72f) : Cephe[Stil % 8];
	const FRotator R(0, Yaw, 0);
	const FVector F3 = R.Vector(), RtV(-F3.Y, F3.X, 0);
	const FVector B(C.X, C.Y, 0.f);
	G->Box(B + FVector(0, 0, Hh * 0.5f), FVector(Derin, En, Hh), Yaw, bYuksek ? Duvar * 1.12f : Duvar * 1.2f, bYuksek ? 15 : 14, bYuksek ? 0.35f : 0.85f);   // pencereli cephe dokusu
	if (!bYuksek && FMath::Max(En, Derin) < 40.f && Stil % 4 != 3)
	{
		const float Yari = Derin * 0.5f + 0.3f, Ac = 26.f;
		const float Uz = Yari / FMath::Cos(FMath::DegreesToRadians(Ac)), Tepe = Yari * FMath::Tan(FMath::DegreesToRadians(Ac));
		const FLinearColor Kiremit = (Stil % 3 == 0) ? FLinearColor(0.82f, 0.74f, 0.7f) : FLinearColor(0.95f, 0.86f, 0.8f);
		G->Shape(G->Cube, B + FVector(0, 0, Hh + Tepe * 0.5f) + F3 * (Yari * 0.5f), FVector(Uz, En + 0.4f, 0.18f), FRotator(-Ac, Yaw, 0), Kiremit, 10, 0.75f);
		G->Shape(G->Cube, B + FVector(0, 0, Hh + Tepe * 0.5f) - F3 * (Yari * 0.5f), FVector(Uz, En + 0.4f, 0.18f), FRotator(Ac, Yaw, 0), Kiremit, 10, 0.75f);
		// alınlar: iki uçta duvarla aynı renkte üçgen (eskiden çatının altı boş görünüyordu, Emre 7 Ara)
		const FVector Z0(0, 0, G->ZOfs);
		for (int32 u = -1; u <= 1; u += 2)
		{
			const FVector O = B + Z0 + RtV * (u * En * 0.5f);
			TArray<FVector>& V = CatiV[Stil % 8];
			V.Add(O + F3 * (Derin * 0.5f) + FVector(0, 0, Hh - 0.05f)); V.Add(O - F3 * (Derin * 0.5f) + FVector(0, 0, Hh - 0.05f)); V.Add(O + FVector(0, 0, Hh + Tepe * (Derin * 0.5f) / Yari));
		}
	}
	else G->Box(B + FVector(0, 0, Hh + 0.3f), FVector(Derin + 0.2f, En + 0.2f, 0.6f), Yaw, Duvar * 0.8f, 0, 0.9f);
}

void ATurHarita::CatiKapat()
{
	static const FLinearColor Cephe[] = {
		{0.78f, 0.70f, 0.55f}, {0.80f, 0.58f, 0.40f}, {0.76f, 0.52f, 0.46f}, {0.70f, 0.72f, 0.70f}, {0.62f, 0.70f, 0.60f},
		{0.85f, 0.82f, 0.74f}, {0.72f, 0.62f, 0.70f}, {0.80f, 0.74f, 0.48f}
	};
	UProceduralMeshComponent* M = nullptr;
	int32 Bol = 0;
	for (int32 k = 0; k < 8; ++k)
	{
		const TArray<FVector>& V = CatiV[k];
		if (!V.Num()) continue;
		if (!M) { M = NewObject<UProceduralMeshComponent>(this); M->SetupAttachment(RootComponent); M->RegisterComponent(); M->SetCastShadow(true); }
		TArray<FVector> P, N; TArray<int32> T; TArray<FVector2D> UV; TArray<FLinearColor> Cl; TArray<FProcMeshTangent> Tg;
		for (int32 i = 0; i + 2 < V.Num(); i += 3)
		{
			const FVector A = V[i] * 100.f, B = V[i + 1] * 100.f, C = V[i + 2] * 100.f;
			const FVector Nn = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
			for (int32 y = 0; y < 2; ++y)   // iki yüz: içeriden ve dışarıdan görünsün
			{
				const int32 b0 = P.Num();
				P.Add(A); P.Add(y ? C : B); P.Add(y ? B : C);
				for (int32 j = 0; j < 3; ++j) { N.Add(y ? Nn : -Nn); UV.Add(FVector2D::ZeroVector); }
				T.Add(b0); T.Add(b0 + 1); T.Add(b0 + 2);
			}
		}
		M->CreateMeshSection_LinearColor(Bol, P, T, N, UV, Cl, Tg, false);
		M->SetMaterial(Bol, G->Mat(Cephe[k] * 1.2f, 0, 0.85f));
		++Bol;
		CatiV[k].Reset();
	}
}

void ATurHarita::Cami(FVector2D C, float Kubbe, int32 Minare, float MinH, float Yaw, FLinearColor Tas)
{
	// gündüz: kesme taş gövde, kurşun kaplı kubbeler, ince minareler (dokunulmaz, yalnız bakılır)
	const FLinearColor Kursun(0.42f, 0.45f, 0.48f);
	const FVector B(C.X, C.Y, 0.f);
	const float Taban = Kubbe * 1.7f;
	G->Box(B + FVector(0, 0, Kubbe * 0.45f), FVector(Taban, Taban, Kubbe * 0.9f), Yaw, Tas * 1.15f, 11, 0.8f);
	G->Shape(G->Cyl, B + FVector(0, 0, Kubbe * 1.0f), FVector(Kubbe * 1.04f, Kubbe * 1.04f, Kubbe * 0.32f), FRotator::ZeroRotator, Tas * 1.15f, 11, 0.8f);
	G->Shape(G->Sph, B + FVector(0, 0, Kubbe * 1.15f), FVector(Kubbe, Kubbe, Kubbe * 0.85f), FRotator::ZeroRotator, Kursun, 0, 0.45f, 0.4f);
	G->Shape(G->Cyl, B + FVector(0, 0, Kubbe * 1.62f), FVector(0.25f, 0.25f, 3.f), FRotator::ZeroRotator, FLinearColor(0.8f, 0.65f, 0.25f), 0, 0.3f, 1.f); // alem
	const FRotator R(0, Yaw, 0);
	const FVector F = R.Vector(), Rt(-F.Y, F.X, 0);
	for (int32 s = -1; s <= 1; s += 2)
	{
		G->Shape(G->Sph, B + F * (s * Kubbe * 0.62f) + FVector(0, 0, Kubbe * 0.85f), FVector(Kubbe * 0.62f, Kubbe * 0.62f, Kubbe * 0.5f), FRotator::ZeroRotator, Kursun, 0, 0.45f, 0.4f);
		for (int32 t = -1; t <= 1; t += 2)
			G->Shape(G->Sph, B + F * (s * Taban * 0.42f) + Rt * (t * Taban * 0.42f) + FVector(0, 0, Kubbe * 0.92f), FVector(Kubbe * 0.3f, Kubbe * 0.3f, Kubbe * 0.25f), FRotator::ZeroRotator, Kursun, 0, 0.45f, 0.4f);
	}
	for (int32 i = 0; i < Minare; ++i)
	{
		FVector P;
		if (i < 4) P = B + F * (((i % 2) ? 1.f : -1.f) * Taban * 0.62f) + Rt * ((i < 2 ? -1.f : 1.f) * Taban * 0.62f);
		else P = B + F * (Taban * 1.25f) + Rt * ((i == 4 ? -1.f : 1.f) * Taban * 0.62f);  // Sultanahmet'in 5. ve 6. minaresi avluda
		G->Shape(G->Cyl, P + FVector(0, 0, MinH * 0.5f), FVector(2.4f, 2.4f, MinH), FRotator::ZeroRotator, Tas * 1.15f, 11, 0.8f);
		for (int32 k = 1; k <= 2; ++k)
			G->Shape(G->Cyl, P + FVector(0, 0, MinH * (0.55f + k * 0.15f)), FVector(3.3f, 3.3f, 0.45f), FRotator::ZeroRotator, Tas * 1.08f, 4, 0.8f);
		G->Shape(G->Cone, P + FVector(0, 0, MinH + 4.f), FVector(2.6f, 2.6f, 8.f), FRotator::ZeroRotator, Kursun, 0, 0.45f, 0.4f);
	}
	// kasnak pencereleri (kubbenin dibinde halka) ve gövde pencereleri (iki sıra)
	const FLinearColor Cam(0.07f, 0.09f, 0.12f);
	for (int32 k = 0; k < 12; ++k)
	{
		const float A = k * 30.f, Ar = FMath::DegreesToRadians(A + Yaw);
		G->Box(B + FVector(FMath::Cos(Ar), FMath::Sin(Ar), 0) * (Kubbe * 0.53f) + FVector(0, 0, Kubbe * 1.02f), FVector(0.08f, Kubbe * 0.1f, Kubbe * 0.17f), A + Yaw, Cam, 0, 0.15f);
	}
	for (int32 y = 0; y < 4; ++y)
	{
		const float Ar = FMath::DegreesToRadians(Yaw + y * 90.f);
		const FVector Dd(FMath::Cos(Ar), FMath::Sin(Ar), 0), Pp(-Dd.Y, Dd.X, 0);
		for (int32 r = 0; r < 2; ++r) for (int32 w = -1; w <= 1; ++w)
			G->Box(B + Dd * (Taban * 0.5f + 0.03f) + Pp * (w * Taban * 0.26f) + FVector(0, 0, Kubbe * (0.22f + r * 0.36f)), FVector(0.06f, Taban * 0.08f, Kubbe * 0.2f), Yaw + y * 90.f, Cam, 0, 0.15f);
	}
	Yasak.Add(FVector(C.X, C.Y, Taban * 1.4f));
	EngelEkle(C, Yaw, Taban, Taban);
	for (int32 i = 0; i < FMath::Min(Minare, 4); ++i)
		EngelDaire(C + FVector2D(F.X, F.Y) * (((i % 2) ? 1.f : -1.f) * Taban * 0.62f) + FVector2D(Rt.X, Rt.Y) * ((i < 2 ? -1.f : 1.f) * Taban * 0.62f), 1.3f);
}

void ATurHarita::Agac(FVector2D P, int32 Tur)
{
	if (AgacKoy(P, Tur)) return;
	// katmanlı taç: birbirine giren, renkleri hafif farklı yaprak kümeleri; düz "lolipop" yok
	static const FLinearColor Yesil[] = { {1.0f, 1.0f, 0.95f}, {1.15f, 1.12f, 1.0f}, {1.3f, 1.25f, 1.05f}, {0.85f, 0.9f, 0.85f} };   // yaprak dokusu (T_yaprak) üstüne ton farkı
	const FLinearColor Kabuk(0.30f, 0.24f, 0.18f);
	const FVector B(P.X, P.Y, 0.f);
	const float Olc = Rng.FRandRange(0.85f, 1.2f);
	auto Kume = [&](FVector Lp, float R, float Yass, int32 Ci)
	{
		G->Shape(G->Sph, B + Lp * Olc, FVector(R, R * Rng.FRandRange(0.85f, 1.1f), R * Yass) * Olc, FRotator(0, Rng.FRandRange(0.f, 360.f), 0), Yesil[Ci & 3], 16, 0.92f);
	};
	if (Tur == 1)   // servi: koyu, ince, yukarı doğru sivrilen sütun
	{
		const FLinearColor Koyu(0.62f, 0.7f, 0.62f), Koyu2(0.72f, 0.8f, 0.7f);
		G->Shape(G->Cyl, B + FVector(0, 0, 0.6f), FVector(0.28f, 0.28f, 1.2f), FRotator::ZeroRotator, Kabuk, 5, 0.9f);
		G->Shape(G->Sph, B + FVector(0, 0, 3.2f) * Olc, FVector(1.7f, 1.7f, 5.2f) * Olc, FRotator::ZeroRotator, Koyu, 16, 0.92f);
		G->Shape(G->Sph, B + FVector(0, 0, 5.9f) * Olc, FVector(1.35f, 1.35f, 4.4f) * Olc, FRotator::ZeroRotator, Koyu2, 16, 0.92f);
		G->Shape(G->Cone, B + FVector(0, 0, 8.6f) * Olc, FVector(1.0f, 1.0f, 3.2f) * Olc, FRotator::ZeroRotator, Koyu, 16, 0.92f);
		return;
	}
	if (Tur == 2)   // fıstık çamı: uzun eğik gövde, şemsiye taç
	{
		const float Eg = Rng.FRandRange(-8.f, 8.f);
		G->Shape(G->Cyl, B + FVector(0, 0, 3.6f) * Olc, FVector(0.45f, 0.45f, 7.4f) * Olc, FRotator(Eg, Rng.FRandRange(0.f, 360.f), 0), Kabuk, 5, 0.9f);
		Kume(FVector(0, 0, 7.6f), 7.5f, 0.32f, 3);
		for (int32 k = 0; k < 4; ++k)
		{
			const float A = k * 1.57f + Rng.FRandRange(-0.4f, 0.4f);
			Kume(FVector(FMath::Cos(A) * 2.6f, FMath::Sin(A) * 2.6f, 7.2f + Rng.FRandRange(-0.3f, 0.5f)), 4.2f, 0.4f, k % 2 ? 0 : 3);
		}
		return;
	}
	// çınar / erguvan: gövde + iki ana dal + 6-7 yaprak kümesi
	const bool bErguvan = Tur == 3;
	const float GovH = bErguvan ? 2.2f : 3.4f;
	G->Shape(G->Cyl, B + FVector(0, 0, GovH * 0.5f) * Olc, FVector(0.42f, 0.42f, GovH) * Olc, FRotator::ZeroRotator, bErguvan ? FLinearColor(0.22f, 0.17f, 0.14f) : FLinearColor(0.52f, 0.48f, 0.4f), 5, 0.85f);
	for (int32 k = -1; k <= 1; k += 2)
		G->Shape(G->Cyl, B + FVector(0, k * 0.5f, GovH + 1.0f) * Olc, FVector(0.2f, 0.2f, 2.2f) * Olc, FRotator(0, 0, -k * 26.f), Kabuk, 5, 0.85f);   // yukarı açılan çatal
	if (bErguvan)
	{
		static const bool bAy = ErguvanAyi();
		static const FLinearColor Mor[] = { bAy ? FLinearColor(0.48f, 0.20f, 0.36f) : FLinearColor(0.10f, 0.19f, 0.05f), bAy ? FLinearColor(0.56f, 0.26f, 0.42f) : FLinearColor(0.12f, 0.22f, 0.06f), bAy ? FLinearColor(0.42f, 0.17f, 0.32f) : FLinearColor(0.09f, 0.16f, 0.045f) };
		G->Shape(G->Sph, B + FVector(0, 0, GovH + 2.2f) * Olc, FVector(4.4f, 4.4f, 3.2f) * Olc, FRotator::ZeroRotator, Mor[0], 0, 0.92f);
		for (int32 k = 0; k < 5; ++k)
		{
			const float A = k * 1.26f + Rng.FRandRange(-0.3f, 0.3f);
			G->Shape(G->Sph, B + FVector(FMath::Cos(A) * 1.6f, FMath::Sin(A) * 1.6f, GovH + 1.8f + Rng.FRandRange(0.f, 1.2f)) * Olc, FVector(2.4f, 2.4f, 2.0f) * Olc, FRotator::ZeroRotator, Mor[(k + 1) % 3], 0, 0.92f);
		}
		return;
	}
	Kume(FVector(0, 0, GovH + 3.2f), 5.2f, 0.78f, 1);
	const int32 KumeSay = (PLATFORM_IOS || PLATFORM_ANDROID) ? 4 : 6;   // telefonda daha az küme
	for (int32 k = 0; k < KumeSay; ++k)
	{
		const float A = k * (6.283f / KumeSay) + Rng.FRandRange(-0.35f, 0.35f);
		const float Rr = Rng.FRandRange(1.8f, 2.6f);
		Kume(FVector(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, GovH + Rng.FRandRange(1.8f, 4.2f)), Rng.FRandRange(2.6f, 3.6f), 0.8f, k);
	}
	Kume(FVector(Rng.FRandRange(-0.6f, 0.6f), Rng.FRandRange(-0.6f, 0.6f), GovH + 5.4f), 3.0f, 0.75f, 2);
}

void ATurHarita::Park(FVector2D C, float R, int32 N, int32 Tur)
{
	int32 Kondu = 0;
	for (int32 i = 0; i < N * 4 && Kondu < N; ++i)
	{
		const float A = Rng.FRandRange(0.f, 6.283f), Rr = R * FMath::Sqrt(Rng.FRand());
		const FVector2D P = C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Rr;
		if (!Karada(P) || !Bos(P, 3.5f)) continue;
		Agac(P, Tur >= 0 ? Tur : (Rng.FRand() < 0.6f ? 0 : (Rng.FRand() < 0.5f ? 1 : 2)));
		Yasak.Add(FVector(P.X, P.Y, 4.f));
		++Kondu;
	}
}

void ATurHarita::Kulliye(FVector2D C, float Cap, float Tepe, int32 Yarim, int32 Minare, float MinH, float Yaw, FLinearColor Tas, bool bAvlu, int32 Tur)
{
	// Tur: 0 Mimar Sinan / klasik (Süleymaniye), 1 Sultanahmet / Yeni Cami (dört yarım kubbe), 2 Ayasofya (payandalı, kırmızımsı)
	const FLinearColor Kursun(0.44f, 0.47f, 0.5f), Altin(0.85f, 0.68f, 0.28f), Cam(0.07f, 0.09f, 0.12f);
	const FLinearColor TasT = Tas * 1.15f;
	const FVector B(C.X, C.Y, 0.f);
	const float Ar = FMath::DegreesToRadians(Yaw);
	const FVector F(FMath::Cos(Ar), FMath::Sin(Ar), 0), R(-F.Y, F.X, 0);   // F: kıble yönü
	const float L = Cap * (Tur == 2 ? 2.5f : 2.05f), Lw = Cap * (Tur == 2 ? 2.3f : 1.95f);
	const float Hd = Tepe - Cap * 0.95f;                 // kubbe kasnağının üstü
	const float Hw = FMath::Max(12.f, Hd * 0.62f);       // beden duvarı
	auto Kutu = [&](FVector P, FVector S, FLinearColor Cr, int32 K, float Ro) { G->Shape(G->Cube, P, S, FRotator(0, Yaw, 0), Cr, K, Ro); };
	auto Kubbe = [&](FVector P, float D, float Hy) { G->Shape(G->Sph, P, FVector(D, D, Hy), FRotator::ZeroRotator, Kursun, 0, 0.45f, 0.4f); };
	auto Alem = [&](FVector P, float Bo) { G->Shape(G->Cyl, P + FVector(0, 0, Bo * 0.5f), FVector(0.25f, 0.25f, Bo), FRotator::ZeroRotator, Altin, 0, 0.3f, 1.f); G->Shape(G->Sph, P + FVector(0, 0, Bo), FVector(0.6f, 0.6f, 0.6f), FRotator::ZeroRotator, Altin, 0, 0.3f, 1.f); };
	// beden ve pencere sıraları
	Kutu(B + FVector(0, 0, Hw * 0.5f), FVector(L, Lw, Hw), TasT, 11, 0.8f);
	for (int32 y = 0; y < 4; ++y)
	{
		const float Ay = Ar + y * HALF_PI;
		const FVector Dd(FMath::Cos(Ay), FMath::Sin(Ay), 0), Pp(-Dd.Y, Dd.X, 0);
		const float Yari = (y % 2 ? Lw : L) * 0.5f, Gen = (y % 2 ? L : Lw);
		const int32 N = FMath::Clamp(FMath::RoundToInt(Gen / 6.f), 3, 9);
		for (int32 r = 0; r < 3; ++r) for (int32 w = 0; w < N; ++w)
		{
			const float Off = (w - (N - 1) * 0.5f) * (Gen * 0.8f / N);
			G->Box(B + Dd * (Yari + 0.04f) + Pp * Off + FVector(0, 0, Hw * (0.2f + r * 0.27f)), FVector(0.08f, 1.5f, r == 2 ? 2.2f : 3.0f), FMath::RadiansToDegrees(Ay), Cam, 0, 0.15f);
		}
	}
	// ağırlık kuleleri (köşelerde) ve köşe kubbeleri
	for (int32 a = -1; a <= 1; a += 2) for (int32 b = -1; b <= 1; b += 2)
	{
		const FVector K = B + F * (a * L * 0.42f) + R * (b * Lw * 0.42f);
		G->Shape(G->Cyl, K + FVector(0, 0, (Hw + Cap * 0.35f) * 0.5f), FVector(Cap * 0.16f, Cap * 0.16f, Hw + Cap * 0.35f), FRotator::ZeroRotator, TasT, 11, 0.8f);
		Kubbe(K + FVector(0, 0, Hw + Cap * 0.35f), Cap * 0.2f, Cap * 0.2f);
		Alem(K + FVector(0, 0, Hw + Cap * 0.43f), 1.6f);
		Kubbe(B + F * (a * L * 0.3f) + R * (b * Lw * 0.3f) + FVector(0, 0, Hw), Cap * 0.36f, Cap * 0.3f);
	}
	// Ayasofya: devasa payandalar
	if (Tur == 2) for (int32 b = -1; b <= 1; b += 2) for (int32 a = -1; a <= 1; a += 2)
		Kutu(B + R * (b * (Lw * 0.5f + Cap * 0.12f)) + F * (a * Cap * 0.42f) + FVector(0, 0, Hw * 0.62f), FVector(Cap * 0.22f, Cap * 0.3f, Hw * 1.24f), TasT * 0.95f, 11, 0.85f);
	// yarım kubbeler (kademeli inen kubbe sistemi)
	const int32 YonSay = Yarim >= 4 ? 4 : Yarim;
	for (int32 k = 0; k < YonSay; ++k)
	{
		const FVector Dd = (k == 0 ? F : k == 1 ? -F : k == 2 ? R : -R);
		const FVector P = B + Dd * (Cap * 0.5f) + FVector(0, 0, Hd - Cap * 0.12f);
		Kubbe(P, Cap * 0.95f, Cap * 0.62f);
		for (int32 e = -1; e <= 1; e += 2) Kubbe(B + Dd * (Cap * 0.72f) + FVector(Dd.Y, -Dd.X, 0) * (e * Cap * 0.42f) + FVector(0, 0, Hd - Cap * 0.35f), Cap * 0.42f, Cap * 0.3f);   // eksedra kubbecikleri
	}
	if (YonSay < 4) for (int32 b = -1; b <= 1; b += 2)   // yanlarda kemer alınlıkları (timpan) ve pencereleri
	{
		Kutu(B + R * (b * Cap * 0.48f) + FVector(0, 0, Hd - Cap * 0.25f), FVector(Cap * 0.9f, 1.2f, Cap * 0.5f), TasT, 11, 0.8f);
		for (int32 w = -2; w <= 2; ++w) G->Box(B + R * (b * (Cap * 0.48f + 0.62f)) + F * (w * Cap * 0.15f) + FVector(0, 0, Hd - Cap * 0.28f), FVector(0.08f, Cap * 0.08f, Cap * 0.16f), Yaw + 90.f, Cam, 0, 0.15f);
	}
	// kasnak, pencereler, ana kubbe, alem
	G->Shape(G->Cyl, B + FVector(0, 0, Hd - Cap * 0.1f), FVector(Cap * 1.06f, Cap * 1.06f, Cap * 0.2f), FRotator::ZeroRotator, TasT, 11, 0.8f);
	const int32 KP = Tur == 2 ? 40 : 28;
	for (int32 k = 0; k < KP; ++k)
	{
		const float A = k * TWO_PI / KP;
		G->Box(B + FVector(FMath::Cos(A), FMath::Sin(A), 0) * (Cap * 0.535f) + FVector(0, 0, Hd - Cap * 0.1f), FVector(0.1f, Cap * 0.045f, Cap * 0.12f), FMath::RadiansToDegrees(A), Cam, 0, 0.15f);
	}
	Kubbe(B + FVector(0, 0, Hd), Cap, Cap * 0.95f * 2.f * 0.5f);
	Alem(B + FVector(0, 0, Hd + Cap * 0.47f), 4.f);
	// avlu: revaklar (kubbecik sırası), dış duvar, şadırvan
	FVector Av = B - F * (L * 0.5f + Lw * 0.48f);
	const float AL = Lw * 0.95f;
	if (bAvlu)
	{
		for (int32 k = 0; k < 4; ++k)
		{
			const FVector Dd = (k == 0 ? F : k == 1 ? -F : k == 2 ? R : -R);
			const bool bBoy = k >= 2;
			Kutu(Av + Dd * (AL * 0.5f) + FVector(0, 0, 4.f), bBoy ? FVector(AL, 1.6f, 8.f) : FVector(1.6f, AL, 8.f), TasT, 11, 0.8f);
			if (k == 0) continue;   // camiye bakan kenar revaksız
			for (int32 q = -3; q <= 3; ++q)
				Kubbe(Av + Dd * (AL * 0.5f - 3.2f) + FVector(Dd.Y, -Dd.X, 0) * (q * AL / 7.5f) + FVector(0, 0, 8.f), 5.2f, 3.6f);
		}
		G->Shape(G->Cyl, Av + FVector(0, 0, 1.6f), FVector(7.f, 7.f, 3.2f), FRotator::ZeroRotator, TasT * 1.05f, 11, 0.7f);   // şadırvan
		Kubbe(Av + FVector(0, 0, 4.f), 7.6f, 3.4f);
		EngelEkle(FVector2D(Av.X, Av.Y), Yaw, AL, AL);
	}
	// minareler: çok şerefeli, ince gövde, sivri kurşun külah
	TArray<FVector> Mp;
	const FVector Ak[4] = { B + F * (L * 0.5f) + R * (Lw * 0.5f), B + F * (L * 0.5f) - R * (Lw * 0.5f), B - F * (L * 0.5f) + R * (Lw * 0.5f), B - F * (L * 0.5f) - R * (Lw * 0.5f) };
	const FVector Avk[4] = { Av - F * (AL * 0.5f) + R * (AL * 0.5f), Av - F * (AL * 0.5f) - R * (AL * 0.5f), Av + F * (AL * 0.5f) + R * (AL * 0.5f), Av + F * (AL * 0.5f) - R * (AL * 0.5f) };
	if (Minare == 2) { Mp.Add(Ak[2]); Mp.Add(Ak[3]); }
	else if (Minare == 4 && bAvlu) { Mp.Add(Ak[2]); Mp.Add(Ak[3]); Mp.Add(Avk[0]); Mp.Add(Avk[1]); }
	else if (Minare == 4) for (int32 k = 0; k < 4; ++k) Mp.Add(Ak[k]);
	else { for (int32 k = 0; k < 4; ++k) Mp.Add(Ak[k]); Mp.Add(Avk[0]); Mp.Add(Avk[1]); }
	for (int32 i = 0; i < Mp.Num(); ++i)
	{
		const bool bKisa = (Tur == 0 && i >= 2) || (Tur == 2 && i % 2);
		const float Mh = MinH * (bKisa ? 0.82f : 1.f);
		const float Dm = Tur == 2 && i % 2 ? 4.2f : 3.3f;
		const FLinearColor Mc = Tur == 2 && i % 2 ? FLinearColor(0.62f, 0.42f, 0.34f) : TasT;   // Ayasofya'nın tuğla minareleri
		const FVector P = Mp[i];
		G->Shape(G->Cyl, P + FVector(0, 0, 3.f), FVector(Dm + 1.2f, Dm + 1.2f, 6.f), FRotator::ZeroRotator, Mc, 11, 0.8f);   // kaide
		G->Shape(G->Cyl, P + FVector(0, 0, Mh * 0.45f), FVector(Dm, Dm, Mh * 0.9f), FRotator::ZeroRotator, Mc, 11, 0.8f);
		const int32 Sf = (Minare >= 4 && !bKisa) ? 3 : 2;
		for (int32 k = 0; k < Sf; ++k)
		{
			const float Zs = Mh * (0.5f + k * (0.36f / Sf));
			G->Shape(G->Cyl, P + FVector(0, 0, Zs), FVector(Dm + 1.5f, Dm + 1.5f, 0.6f), FRotator::ZeroRotator, Mc * 1.05f, 11, 0.8f);   // şerefe
			G->Shape(G->Cyl, P + FVector(0, 0, Zs + 0.6f), FVector(Dm + 1.45f, Dm + 1.45f, 0.6f), FRotator::ZeroRotator, FLinearColor(0.3f, 0.3f, 0.3f), 0, 0.6f);   // korkuluk
		}
		G->Shape(G->Cyl, P + FVector(0, 0, Mh * 0.93f), FVector(Dm * 0.85f, Dm * 0.85f, Mh * 0.08f), FRotator::ZeroRotator, Mc, 11, 0.8f);
		G->Shape(G->Cone, P + FVector(0, 0, Mh * 0.97f + Mh * 0.08f), FVector(Dm * 0.95f, Dm * 0.95f, Mh * 0.17f), FRotator::ZeroRotator, Kursun, 0, 0.45f, 0.4f);
		Alem(P + FVector(0, 0, Mh * 1.13f), 2.2f);
		EngelDaire(FVector2D(P.X, P.Y), Dm * 0.5f + 0.6f);
	}
	Yasak.Add(FVector(C.X, C.Y, L * 0.9f));
	EngelEkle(C, Yaw, L, Lw);
}

void ATurHarita::SaatAyarla(int32 Saat)
{
	if (!GunesI || !GokI || !SisI || !PPI) return;
	const bool bMob = PLATFORM_IOS || PLATFORM_ANDROID;
	FPostProcessSettings& S = PPI->Settings;
	float Lamba = 0.25f; GeceSaat = Saat;
	// gece pozlama sabit (EV100): otomatik pozlama karanlığı gündüze çevirmesin
	S.bOverride_AutoExposureMinBrightness = Saat == 2; S.bOverride_AutoExposureMaxBrightness = Saat == 2;
	S.AutoExposureMinBrightness = 1.0f; S.AutoExposureMaxBrightness = 1.0f;
	if (Saat == 1)   // gün batımı: alçak turuncu güneş batıdan, uzun gölgeler, sıcak pus
	{
		GunesI->SetWorldRotation(FRotator(-6.f, -95.f, 0.f)); GunesI->SetIntensity(7.f); GunesI->SetLightColor(FLinearColor(1.f, 0.56f, 0.3f));
		GokI->SetIntensity(0.75f);
		SisI->SetFogDensity(0.006f); SisI->SetFogInscatteringColor(FLinearColor(0.92f, 0.58f, 0.38f));
		S.WhiteTemp = 5100.f; S.AutoExposureBias = bMob ? 0.4f : 0.7f; Lamba = 4.f;
	}
	else if (Saat == 2)   // gece: ay ışığı, lacivert gök, yanan fenerler
	{
		GunesI->SetWorldRotation(FRotator(-42.f, 60.f, 0.f)); GunesI->SetIntensity(2.4f); GunesI->SetLightColor(FLinearColor(0.58f, 0.68f, 1.f));
		GokI->SetIntensity(1.6f);   // 0.4 ve 0.3 iken ağaç, zemin ve yol simsiyahtı
		SisI->SetFogDensity(0.005f); SisI->SetFogInscatteringColor(FLinearColor(0.06f, 0.08f, 0.14f));
		S.WhiteTemp = 7400.f; S.AutoExposureBias = 0.f; Lamba = 5.f;
	}
	else   // öğle
	{
		GunesI->SetWorldRotation(FRotator(-38.f, -130.f, 0.f)); GunesI->SetIntensity(9.f); GunesI->SetLightColor(FLinearColor(1.f, 0.93f, 0.82f));
		GokI->SetIntensity(1.2f);
		SisI->SetFogDensity(0.004f); SisI->SetFogInscatteringColor(FLinearColor(0.52f, 0.6f, 0.7f));
		S.WhiteTemp = 6000.f; S.AutoExposureBias = bMob ? 0.3f : 0.6f;
	}
	if (LambaMat) LambaMat->SetScalarParameterValue(TEXT("Power"), Lamba);
	G->YaziSaat(Saat);   // levha zeminleri ve beyaz yazılar her saatte okunur (Issue #14, #16)
	// pencereler: gün batımında yer yer, gece çoğu yanar (cephe ve ofis dokularının alfa kanalı)
	const float Pencere = Saat == 2 ? 0.7f : (Saat == 1 ? 0.25f : 0.f);
	for (TPair<FString, UMaterialInstanceDynamic*>& KV : G->Mids)
		if (KV.Value && (KV.Key.StartsWith(TEXT("14|")) || KV.Key.StartsWith(TEXT("15|")))) KV.Value->SetScalarParameterValue(TEXT("Glow"), Pencere);
	GokTavanRenk(Saat);
	GokI->RecaptureSky();
	YaprakIsik();
}

void ATurHarita::GokTavanRenk(int32 Saat)
{
	if (!GokTavanM) return;
	// tepe rengi: öğle derin mavi, gün batımı soluk mor-gri, gece lacivert; ufku yükseklik sisi açar
	const FLinearColor C = Saat == 2 ? FLinearColor(0.012f, 0.018f, 0.04f) : (Saat == 1 ? FLinearColor(0.36f, 0.36f, 0.5f) : FLinearColor(0.32f, 0.5f, 0.85f));
	GokTavanM->SetVectorParameterValue(TEXT("Color"), C);
	GokTavanM->SetScalarParameterValue(TEXT("Power"), Saat == 2 ? 1.f : 1.2f);
}

void ATurHarita::Simge()
{
	auto Ekle = [this](const TCHAR* Tr, const TCHAR* En, FVector2D P, float R) { Simgeler.Add({ FString(Tr), FString(En), P, R }); };
	const FLinearColor Tas(0.78f, 0.74f, 0.66f), Pembe(0.82f, 0.6f, 0.52f);
	// Yeni Cami, Süleymaniye, Ayasofya, Sultanahmet
	Kulliye(LL(41.0166, 28.9701), 17.5f, 36.f, 4, 2, 52.f, 151.f, Tas, true, 1);   // Yeni Cami
	Ekle(TEXT("Yeni Cami · 1665"), TEXT("New Mosque · 1665"), LL(41.0166, 28.9701), 120.f);
	Kulliye(LL(41.0160, 28.9641), 27.5f, 53.f, 2, 4, 76.f, 151.f, Tas, true, 0);   // Süleymaniye
	Ekle(TEXT("Süleymaniye · Mimar Sinan, 1557"), TEXT("Süleymaniye · Mimar Sinan, 1557"), LL(41.0162, 28.9640), 220.f);
	Kulliye(LL(41.0086, 28.9802), 31.f, 55.f, 2, 4, 60.f, 122.f, Pembe, false, 2);   // Ayasofya
	Ekle(TEXT("Ayasofya"), TEXT("Hagia Sophia"), LL(41.0086, 28.9802), 200.f);
	Kulliye(LL(41.0052, 28.9768), 23.5f, 43.f, 4, 6, 64.f, 151.f, FLinearColor(0.8f, 0.78f, 0.74f), true, 1);   // Sultanahmet
	Ekle(TEXT("Sultanahmet Camii · 6 minare"), TEXT("Blue Mosque · six minarets"), LL(41.0054, 28.9768), 200.f);
	// Galata Kulesi
	{
		const FVector2D P = LL(41.0256, 28.9741);
		const FVector B(P.X, P.Y, 0.f);
		G->Shape(G->Cyl, B + FVector(0, 0, 2.f), FVector(18.f, 18.f, 4.f), FRotator::ZeroRotator, FLinearColor(0.6f, 0.55f, 0.46f), 11, 0.9f);    // kaide
		G->Shape(G->Cyl, B + FVector(0, 0, 25.f), FVector(16.45f, 16.45f, 46.f), FRotator::ZeroRotator, FLinearColor(0.78f, 0.7f, 0.58f), 11, 0.9f);   // taş gövde
		G->Shape(G->Cyl, B + FVector(0, 0, 48.6f), FVector(18.2f, 18.2f, 0.8f), FRotator::ZeroRotator, FLinearColor(0.85f, 0.83f, 0.78f), 11, 0.7f);  // seyir balkonu
		G->Shape(G->Cyl, B + FVector(0, 0, 49.6f), FVector(18.1f, 18.1f, 1.1f), FRotator::ZeroRotator, FLinearColor(0.25f, 0.25f, 0.26f), 0, 0.6f);  // korkuluk
		G->Shape(G->Cyl, B + FVector(0, 0, 51.5f), FVector(15.2f, 15.2f, 5.f), FRotator::ZeroRotator, FLinearColor(0.86f, 0.84f, 0.79f), 11, 0.7f);  // seyir katı
		G->Shape(G->Cone, B + FVector(0, 0, 61.f), FVector(16.f, 16.f, 14.f), FRotator::ZeroRotator, FLinearColor(0.28f, 0.31f, 0.35f), 0, 0.5f, 0.3f);
		G->Shape(G->Cyl, B + FVector(0, 0, 69.f), FVector(0.3f, 0.3f, 3.f), FRotator::ZeroRotator, FLinearColor(0.85f, 0.68f, 0.28f), 0, 0.3f, 1.f);
		for (int32 r = 0; r < 3; ++r) for (int32 k = 0; k < 12; ++k)
		{
			const float Ar = FMath::DegreesToRadians(k * 30.f + r * 15.f);
			G->Box(B + FVector(FMath::Cos(Ar), FMath::Sin(Ar), 0) * 8.24f + FVector(0, 0, 12.f + r * 11.f), FVector(0.08f, 0.9f, 2.0f), k * 30.f + r * 15.f, FLinearColor(0.07f, 0.08f, 0.1f), 0, 0.15f);
		}
		for (int32 k = 0; k < 16; ++k)   // seyir terası pencereleri
		{
			const float Ar = FMath::DegreesToRadians(k * 22.5f);
			G->Box(B + FVector(FMath::Cos(Ar), FMath::Sin(Ar), 0) * 7.62f + FVector(0, 0, 51.6f), FVector(0.08f, 2.0f, 2.6f), k * 22.5f, FLinearColor(0.07f, 0.08f, 0.1f), 0, 0.12f);
		}
		Yasak.Add(FVector(P.X, P.Y, 16.f)); EngelDaire(P, 9.f);
		Ekle(TEXT("Galata Kulesi · 1348"), TEXT("Galata Tower · 1348"), P, 170.f);
	}
	// Beyazıt Kulesi (yangın gözetleme)
	{
		const FVector2D P = LL(41.0122, 28.9640);
		const FVector B(P.X, P.Y, 0.f);
		G->Box(B + FVector(0, 0, 25), FVector(6, 6, 50), 0, FLinearColor(0.86f, 0.84f, 0.8f), 7, 0.8f);
		G->Box(B + FVector(0, 0, 53), FVector(7, 7, 6), 0, FLinearColor(0.9f, 0.9f, 0.88f), 0, 0.6f);
		G->Shape(G->Cone, B + FVector(0, 0, 60), FVector(5, 5, 6), FRotator::ZeroRotator, FLinearColor(0.3f, 0.32f, 0.35f), 0, 0.5f);
		Yasak.Add(FVector(P.X, P.Y, 10.f)); EngelEkle(P, 0.f, 6.f, 6.f);
		Ekle(TEXT("Beyazıt Kulesi · 1828"), TEXT("Beyazıt Tower · 1828"), P, 140.f);
	}
	// Bozdoğan (Valens) Kemeri: Atatürk Bulvarı altından geçer
	{
		const FVector2D A = LL(41.0157, 28.9515), Bb = LL(41.0150, 28.9605);
		const FVector2D D = (Bb - A).GetSafeNormal();
		const float L = FVector2D::Distance(A, Bb);
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
		for (float s = 0; s < L; s += 7.f)
		{
			const FVector2D P = A + D * s;
			const bool bYol = YolUzakligi(P) < 3.f;
			if (!bYol) { G->Box(FVector(P.X, P.Y, 8.f), FVector(2.2f, 4.f, 16.f), Yaw, FLinearColor(0.62f, 0.52f, 0.42f), 3, 0.95f); EngelEkle(P, Yaw, 2.2f, 4.f); } // ayak
			G->Box(FVector(P.X + D.X * 3.5f, P.Y + D.Y * 3.5f, 18.f), FVector(7.f, 4.f, 4.f), Yaw, FLinearColor(0.6f, 0.5f, 0.4f), 3, 0.95f); // kemer üstü
		}
		Ekle(TEXT("Bozdoğan Kemeri"), TEXT("Valens Aqueduct"), (A + Bb) * 0.5f, 120.f);
	}
	// Dolmabahçe Sarayı ve Saat Kulesi
	{
		const FVector2D P = LL(41.0378, 29.0003), Dir = (LL(41.0412, 29.0095) - LL(41.0350, 28.9990)).GetSafeNormal();
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
		G->Box(FVector(P.X, P.Y, 9.f), FVector(240.f, 34.f, 18.f), Yaw, FLinearColor(1.15f, 1.13f, 1.08f), 14, 0.7f);   // pencereli beyaz cephe
		G->Box(FVector(P.X, P.Y, 18.6f), FVector(242.f, 35.f, 1.2f), Yaw, FLinearColor(0.95f, 0.94f, 0.9f), 0, 0.6f);     // saçak
		G->Box(FVector(P.X, P.Y, 22.f), FVector(60.f, 30.f, 8.f), Yaw, FLinearColor(1.15f, 1.13f, 1.08f), 14, 0.7f);    // Muayede Salonu
		G->Shape(G->Sph, FVector(P.X, P.Y, 26.f), FVector(36.f, 26.f, 14.f), FRotator(0, Yaw, 0), FLinearColor(0.5f, 0.52f, 0.55f), 0, 0.45f, 0.4f);   // salon kubbesi
		{
			const FVector2D Dn(-Dir.Y, Dir.X);   // denize bakan cephe
			for (int32 k = -14; k <= 14; ++k)
			{
				const FVector2D Cp = P + Dir * (k * 8.f) + Dn * 17.6f;
				G->Shape(G->Cyl, FVector(Cp.X, Cp.Y, 8.f), FVector(1.2f, 1.2f, 16.f), FRotator::ZeroRotator, FLinearColor(0.97f, 0.96f, 0.92f), 0, 0.5f);   // sütun
			}
		}
		const FVector2D K = LL(41.0384, 28.9973);
		G->Box(FVector(K.X, K.Y, 13.f), FVector(4.f, 4.f, 26.f), 0, FLinearColor(0.9f, 0.86f, 0.78f), 7, 0.7f);
		G->Shape(G->Cyl, FVector(K.X, K.Y, 22.f), FVector(1.6f, 1.6f, 0.2f), FRotator(90, 0, 0), FLinearColor(0.95f, 0.95f, 0.9f), 0, 0.5f);
		Yasak.Add(FVector(P.X, P.Y, 130.f)); EngelEkle(P, Yaw, 240.f, 34.f);
		Ekle(TEXT("Dolmabahçe Sarayı · 1856"), TEXT("Dolmabahçe Palace · 1856"), P, 200.f);
	}
	// Sirkeci Garı
	{
		const FVector2D P = LL(41.0160, 28.9790);
		G->Box(FVector(P.X, P.Y, 7.f), FVector(22.f, 90.f, 14.f), 0, FLinearColor(0.85f, 0.7f, 0.55f), 3, 0.85f);
		for (int32 i = -3; i <= 3; ++i) G->Box(FVector(P.X - 11.1f, P.Y + i * 12.f, 8.f), FVector(0.1f, 6.f, 7.f), 0, FLinearColor(0.08f, 0.1f, 0.12f), 0, 0.1f);
		Yasak.Add(FVector(P.X, P.Y, 50.f)); EngelEkle(P, 0.f, 22.f, 90.f);
		Ekle(TEXT("Sirkeci Garı · 1890"), TEXT("Sirkeci Station · 1890"), P, 120.f);
	}
	// Kız Kulesi
	{
		const FVector2D P = LL(41.0211, 29.0041);
		G->Box(FVector(P.X, P.Y, 1.f), FVector(30, 22, 4), 0, FLinearColor(0.7f, 0.68f, 0.62f), 4, 0.9f);
		G->Box(FVector(P.X, P.Y, 6.f), FVector(16, 12, 6), 0, FLinearColor(0.9f, 0.88f, 0.84f), 7, 0.7f);
		G->Shape(G->Cyl, FVector(P.X, P.Y, 14.f), FVector(4.5f, 4.5f, 16.f), FRotator::ZeroRotator, FLinearColor(0.92f, 0.9f, 0.86f), 7, 0.7f);
		G->Shape(G->Cone, FVector(P.X, P.Y, 25.f), FVector(5.f, 5.f, 6.f), FRotator::ZeroRotator, FLinearColor(0.3f, 0.32f, 0.35f), 0, 0.5f);
		Ekle(TEXT("Kız Kulesi"), TEXT("Maiden's Tower"), P, 700.f);
	}
	// Ortaköy Camii (Büyük Mecidiye): kıyıda, tek kubbe, iki ince minare
	Cami(LL(41.0472, 29.0272), 11.f, 2, 34.f, 30.f, FLinearColor(0.9f, 0.88f, 0.84f));
	Ekle(TEXT("Ortaköy Camii · 1856"), TEXT("Ortaköy Mosque · 1856"), LL(41.0472, 29.0272), 140.f);
	// Taksim Cumhuriyet Anıtı: basamaklı kaide, taş gövde, tepesinde bayrak direği
	{
		const FVector2D P = LL(41.0369, 28.9858);
		const FVector B(P.X, P.Y, 0.f);
		G->Shape(G->Cyl, B + FVector(0, 0, 0.4f), FVector(22, 22, 0.8f), FRotator::ZeroRotator, FLinearColor(0.72f, 0.7f, 0.66f), 4, 0.85f);
		G->Shape(G->Cyl, B + FVector(0, 0, 1.2f), FVector(16, 16, 0.8f), FRotator::ZeroRotator, FLinearColor(0.75f, 0.73f, 0.68f), 4, 0.85f);
		G->Box(B + FVector(0, 0, 6.f), FVector(6.5f, 6.5f, 9.f), 45.f, FLinearColor(0.68f, 0.62f, 0.52f), 4, 0.8f);
		G->Box(B + FVector(0, 0, 11.f), FVector(4.f, 4.f, 2.f), 45.f, FLinearColor(0.7f, 0.64f, 0.54f), 4, 0.8f);
		G->Shape(G->Cyl, B + FVector(0, 0, 18.f), FVector(0.25f, 0.25f, 12.f), FRotator::ZeroRotator, FLinearColor(0.8f, 0.8f, 0.82f), 0, 0.3f, 1.f);
		G->Box(B + FVector(0, 2.2f, 22.5f), FVector(0.05f, 4.f, 2.6f), 0, FLinearColor(0.8f, 0.04f, 0.04f), 0, 0.6f);
		Yasak.Add(FVector(P.X, P.Y, 24.f));
		Ekle(TEXT("Taksim · Cumhuriyet Anıtı, 1928"), TEXT("Taksim · Republic Monument, 1928"), P, 150.f);
	}
	Ekle(TEXT("Çırağan Caddesi · Boğaz kıyısı"), TEXT("Çırağan Avenue · Bosphorus shore"), LL(41.0440, 29.0140), 120.f);
	Ekle(TEXT("Galata Köprüsü"), TEXT("Galata Bridge"), LL(41.0200, 28.9738), 90.f);
	Ekle(TEXT("Atatürk Köprüsü"), TEXT("Atatürk Bridge"), LL(41.0242, 28.9650), 90.f);
	Ekle(TEXT("Kennedy Caddesi · sahil yolu"), TEXT("Kennedy Avenue · coast road"), LL(41.0040, 28.9700), 140.f);
}

void ATurHarita::GokKur()
{
	const bool bMob = PLATFORM_IOS || PLATFORM_ANDROID;
	// ---- güneş, gök, sis, renk
	// gölge: telefonda tırtıklı gölge kenarlarını gidermek için gölge mesafesini kısalt, çözünürlüğü artır
	auto Cvar = [](const TCHAR* Ad, int32 V) { if (IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(Ad)) Cv->Set(V, ECVF_SetByCode); };
	Cvar(TEXT("r.Shadow.MaxCSMResolution"), 2048);
	Cvar(TEXT("r.Shadow.CSM.MaxMobileCascades"), 2);
	UDirectionalLightComponent* Gunes = NewObject<UDirectionalLightComponent>(G);
	Gunes->SetMobility(EComponentMobility::Movable);
	Gunes->DynamicShadowDistanceMovableLight = bMob ? 9000.f : 22000.f;
	Gunes->DynamicShadowCascades = bMob ? 2 : 3;
	Gunes->CascadeDistributionExponent = 2.6f;
	Gunes->ShadowSharpen = 0.3f;
	Gunes->SetupAttachment(G->Root);
	Gunes->RegisterComponent();
	Gunes->SetWorldRotation(FRotator(-38.f, -130.f, 0.f));   // öğleden sonra, güneybatı
	Gunes->SetIntensity(9.f);
	Gunes->SetLightColor(FLinearColor(1.f, 0.93f, 0.82f));
	Gunes->SetAtmosphereSunLight(true);
	USkyAtmosphereComponent* Atmo = NewObject<USkyAtmosphereComponent>(G);
	Atmo->SetupAttachment(G->Root);
	Atmo->RegisterComponent();
	USkyLightComponent* Gok = NewObject<USkyLightComponent>(G);
	Gok->SetMobility(EComponentMobility::Movable);
	Gok->bRealTimeCapture = true;
	Gok->SetupAttachment(G->Root);
	Gok->RegisterComponent();
	Gok->SetIntensity(1.2f);
	UExponentialHeightFogComponent* Sis = NewObject<UExponentialHeightFogComponent>(G);
	Sis->SetupAttachment(G->Root);
	Sis->RegisterComponent();
	Sis->SetFogDensity(0.004f);
	Sis->SetFogHeightFalloff(0.08f);
	Sis->SetFogInscatteringColor(FLinearColor(0.52f, 0.6f, 0.7f));   // Boğaz pusu
	Sis->SetStartDistance(1500.f);
	UPostProcessComponent* PP = NewObject<UPostProcessComponent>(G);
	PP->SetupAttachment(G->Root);
	PP->bUnbound = true;
	FPostProcessSettings& S = PP->Settings;
	S.bOverride_AutoExposureBias = true; S.AutoExposureBias = bMob ? 0.3f : 0.6f;
	// gerçekçi, sinematik ton: doygunluk düşük, kontrast hafif yüksek, gölgeler soğuk / ışıklar sıcak
	S.bOverride_BloomIntensity = true; S.BloomIntensity = 0.3f;
	S.bOverride_VignetteIntensity = true; S.VignetteIntensity = 0.32f;
	S.bOverride_ColorSaturation = true; S.ColorSaturation = FVector4(0.92f, 0.92f, 0.92f, 0.9f);
	S.bOverride_ColorContrast = true; S.ColorContrast = FVector4(1.1f, 1.1f, 1.1f, 1.08f);
	S.bOverride_ColorGainShadows = true; S.ColorGainShadows = FVector4(0.94f, 0.98f, 1.06f, 1.f);
	S.bOverride_ColorGainHighlights = true; S.ColorGainHighlights = FVector4(1.05f, 1.0f, 0.93f, 1.f);
	S.bOverride_WhiteTemp = true; S.WhiteTemp = 6000.f;
	S.bOverride_AmbientOcclusionIntensity = true; S.AmbientOcclusionIntensity = bMob ? 0.4f : 0.65f;
	S.bOverride_AmbientOcclusionRadius = true; S.AmbientOcclusionRadius = 120.f;
	S.bOverride_FilmGrainIntensity = true; S.FilmGrainIntensity = bMob ? 0.f : 0.08f;
	S.bOverride_MotionBlurAmount = true; S.MotionBlurAmount = 0.25f;
	PP->RegisterComponent();
	GunesI = Gunes; GokI = Gok; SisI = Sis; PPI = PP;
}

void ATurHarita::Kur(ACity* InG)
{
	AgacVar();
	G = InG;
	G->bHier = true;   // büyük gerçek harita: kümeli kırpma
	const double KurBas = FPlatformTime::Seconds();
	Tabelalar.Reset(); DirekKayan = DirekKalan = DukkanDonen = DukkanKalkan = 0;
	// ---- gerçek yol ağı (OSM)
	for (int32 i = 0; i < (int32)UE_ARRAY_COUNT(GOsmDug) / 2; ++i) Dug.Add({ FVector2D(GOsmDug[i * 2], GOsmDug[i * 2 + 1]), FString() });
	Kom.SetNum(Dug.Num());
	for (const FOsmYol& Y : GOsmYol)
	{
		FTurYol R; R.A = Y.A; R.B = Y.B; R.HW = Y.HW; R.bTek = Y.Tek != 0; R.bAra = Y.Ara != 0;
		const FVector2D AB = Dug[Y.B].P - Dug[Y.A].P;
		R.Len = AB.Size(); R.Dir = AB / FMath::Max(R.Len, 0.01f);
		Kom[Y.A].Add(Yol.Num()); Kom[Y.B].Add(Yol.Num());
		Yol.Add(R);
	}
	for (int32 i = 0; i < Dug.Num(); ++i)
		if (Kom[i].Num() >= 3) { float M = 0.f; for (int32 yi : Kom[i]) M = FMath::Max(M, Yol[yi].HW); Dug[i].R = M + 1.f; }
	IsikOfset.Init(-1.f, Dug.Num());
	for (int32 k = 0; k < (int32)UE_ARRAY_COUNT(GOsmCapa); ++k) { Capa.Add(GOsmCapa[k]); Dug[GOsmCapa[k]].Ad = GCapaAd[k]; }
	// uzaysal ızgara: her yol, yarı genişliği + 6 m payla değdiği hücrelere
	for (int32 yi = 0; yi < Yol.Num(); ++yi)
	{
		const FTurYol& Y = Yol[yi];
		const FVector2D A = Dug[Y.A].P, B = Dug[Y.B].P;
		const float Pd = Y.HW + 6.f;
		for (int32 I = FMath::FloorToInt((FMath::Min(A.X, B.X) - Pd) / GHucre); I <= FMath::FloorToInt((FMath::Max(A.X, B.X) + Pd) / GHucre); ++I)
			for (int32 J = FMath::FloorToInt((FMath::Min(A.Y, B.Y) - Pd) / GHucre); J <= FMath::FloorToInt((FMath::Max(A.Y, B.Y) + Pd) / GHucre); ++J)
			{
				const FVector2D Cm((I + 0.5f) * GHucre, (J + 0.5f) * GHucre);
				if (SegUz(Cm, A, B) < Pd + GHucre * 0.71f) Izgara.FindOrAdd(HucreAnahtar(I, J)).Add(yi);
			}
	}
	// kara maskesi: OSM kıyı çizgisinden üretilmiş dikdörtgenler
	MkX0 = GIzX0; MkY0 = GIzY0; MkH = GIzH; MkNI = GIzNI; MkNJ = GIzNJ;
	Maske.Init(0, GIzNI * GIzNJ);
	for (int32 r = 0; r < (int32)UE_ARRAY_COUNT(GOsmKara) / 4; ++r)
		for (int32 I = GOsmKara[r * 4]; I < GOsmKara[r * 4 + 1]; ++I)
			for (int32 J = GOsmKara[r * 4 + 2]; J < GOsmKara[r * 4 + 3]; ++J) Maske[I * GIzNJ + J] = 1;
	// T1 tramvayı: Kabataş → Karaköy → köprü → Eminönü → Sirkeci → Sultanahmet → Aksaray (gerçek yollar üzerinde)
	{
		static const int32 Durak[] = { 5, 4, 3, 2, 1, 0, 8, 15, 16, 17, 18, 19, 20 };
		for (int32 k = 0; k + 1 < (int32)UE_ARRAY_COUNT(Durak); ++k)
		{
			const TArray<int32> R = Rota(Nok(Durak[k]), Nok(Durak[k + 1]));
			for (int32 i = (TramYolu.Num() ? 1 : 0); i < R.Num(); ++i) TramYolu.Add(Dug[R[i]].P);
			for (int32 i = 1; i < R.Num(); ++i) for (int32 yi : Kom[R[i - 1]]) if (Yol[yi].A == R[i] || Yol[yi].B == R[i]) Yol[yi].bTram = true;
		}
	}

	const bool bMob = PLATFORM_IOS || PLATFORM_ANDROID;
	GokKur();

	// ---- deniz ve kara (gerçek kıyı; kara üstü asfaltın 5 cm altında: yol yüzeyiyle titreşmez)
	G->Box(FVector(0, 0, -6.f), FVector(16000, 16000, 10), 0, FLinearColor(0.03f, 0.12f, 0.16f), 2, 0.06f);
	const FLinearColor Toprak(0.6f, 0.59f, 0.56f);   // şehir zemini: beton/parke; Arnavut kaldırımı yalnız tarihî meydanlarda
	for (int32 r = 0; r < (int32)UE_ARRAY_COUNT(GOsmKara) / 4; ++r)
	{
		const float I0 = GOsmKara[r * 4], I1 = GOsmKara[r * 4 + 1], J0 = GOsmKara[r * 4 + 2], J1 = GOsmKara[r * 4 + 3];
		G->Box(FVector(GIzX0 + (I0 + I1) * 0.5f * GIzH, GIzY0 + (J0 + J1) * 0.5f * GIzH, -1.55f), FVector((I1 - I0) * GIzH + 0.2f, (J1 - J0) * GIzH + 0.2f, 3.f), 0, Toprak, 4, 0.9f);
	}
	// ---- yeşil alanlar (OSM): park/çim, mezarlık, koru — karanın 1.5 cm üstünde, asfaltın altında
	{
		static const FLinearColor Cim[6] = { {0, 0, 0}, {0.85f, 0.9f, 0.72f}, {0.7f, 0.74f, 0.6f}, {0.55f, 0.62f, 0.48f}, {0.8f, 0.82f, 0.66f}, {0.74f, 0.73f, 0.7f} };
		for (int32 r = 0; r < (int32)UE_ARRAY_COUNT(GOsmYesil) / 5; ++r)
		{
			const int16* Q = &GOsmYesil[r * 5];
			const float I0 = Q[0], I1 = Q[1], J0 = Q[2], J1 = Q[3];
			G->Box(FVector(GIzX0 + (I0 + I1) * 0.5f * GIzH, GIzY0 + (J0 + J1) * 0.5f * GIzH, -0.06f), FVector((I1 - I0) * GIzH, (J1 - J0) * GIzH, 0.05f), 0, Cim[FMath::Clamp((int32)Q[4], 1, 5)], Q[4] == 5 ? 4 : 12, 0.95f);   // 4 bahçe, 5 beton avlu
		}
	}
	// tarihî meydanlar: Arnavut kaldırımı (Sultanahmet, Eminönü, Beyazıt, Taksim, Ortaköy, Karaköy)
	{
		struct FM { double La, Lo; float R; };
		static const FM Meydan[] = { {41.0066, 28.9757, 120.f}, {41.0172, 28.9716, 75.f}, {41.0104, 28.9643, 70.f}, {41.0369, 28.9856, 85.f}, {41.0475, 29.0262, 45.f}, {41.0228, 28.9765, 45.f} };
		for (const FM& M : Meydan)
		{
			const FVector2D P = LL(M.La, M.Lo);
			G->Shape(G->Cyl, FVector(P.X, P.Y, -0.06f), FVector(M.R * 2.f, M.R * 2.f, 0.05f), FRotator::ZeroRotator, FLinearColor(0.62f, 0.59f, 0.55f), 13, 0.9f);
		}
	}
	// ---- yollar: her kenar tek parça asfalt; kaldırımlar kesintisiz şerit, kavşakta ve başka yolun üstünde kesilir
	const FLinearColor Asfalt(0.62f, 0.62f, 0.64f), Cizgi(0.82f, 0.8f, 0.74f), Kaldirim(0.86f, 0.84f, 0.8f), Bord(0.68f, 0.67f, 0.64f), Sari(0.82f, 0.64f, 0.16f), Korkuluk(0.2f, 0.27f, 0.3f);
	for (int32 yi = 0; yi < Yol.Num(); ++yi)
	{
		const FTurYol& Y = Yol[yi];
		const FVector2D A = Dug[Y.A].P, D = Y.Dir, Rt = Sag(D);
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
		auto Serit = [&](float S0, float S1, float Lat, float Z, float Gen, float Yuk, FLinearColor Cr, int32 Kind, float Rough, float Power = 0.f)
		{
			if (S1 - S0 < 0.05f) return;
			const FVector2D Cm = A + D * ((S0 + S1) * 0.5f) + Rt * Lat;
			G->Box(FVector(Cm.X, Cm.Y, Z), FVector(S1 - S0, Gen, Yuk), Yaw, Cr, Kind, Rough, Power);
		};
		Serit(0.f, Y.Len, 0.f, -0.25f, Y.HW * 2.f, 0.5f, Asfalt, 8, 0.7f);
		// çizgiler: çift yönde sarı orta çizgi; şerit sınırlarında kesik beyaz
		if (!Y.bTek)
		{
			if (Y.HW >= 6.f) { Serit(0.f, Y.Len, 0.22f, 0.012f, 0.14f, 0.02f, Sari, 0, 0.6f); Serit(0.f, Y.Len, -0.22f, 0.012f, 0.14f, 0.02f, Sari, 0, 0.6f); }
			else if (Y.HW >= 3.5f) Serit(0.f, Y.Len, 0.f, 0.012f, 0.16f, 0.02f, Sari, 0, 0.6f);   // dar ara sokakta çizgi yok
		}
		TArray<float> Sinir;
		if (Y.bTek) { const int32 M = FMath::Max(1, FMath::RoundToInt(Y.HW * 2.f / 3.3f)); for (int32 k = 1; k < M; ++k) Sinir.Add(-Y.HW + k * Y.HW * 2.f / M); }
		else { const int32 M = FMath::Max(1, FMath::FloorToInt(Y.HW / 3.2f)); for (int32 k = 1; k < M; ++k) { Sinir.Add(k * Y.HW / M); Sinir.Add(-k * Y.HW / M); } }
		if (Y.Len > 14.f)
			for (float S0 = 6.f; S0 + 3.f < Y.Len - 6.f; S0 += 10.f)
				for (float La : Sinir) Serit(S0, S0 + 3.f, La, 0.012f, 0.14f, 0.02f, Cizgi, 0, 0.6f);
		if (Y.bTram) for (int32 r = -1; r <= 1; r += 2) Serit(0.f, Y.Len, r * 0.72f, 0.03f, 0.09f, 0.05f, FLinearColor(0.5f, 0.5f, 0.52f), 0, 0.2f, 0.5f);
		// kaldırım / köprü yürüyüşü: 8 m parçalarda durum (0 yok, 1 kara, 2 köprü), aynı durumdakiler tek kutu
		const int32 NP = FMath::Max(1, FMath::CeilToInt(Y.Len / 8.f));
		const float PL = Y.Len / NP;
		for (int32 sd = -1; sd <= 1; sd += 2)
		{
			auto Durum = [&](int32 k) -> int32
			{
				const float Sm = (k + 0.5f) * PL;
				const FVector2D Cm = A + D * Sm, K = Cm + Rt * (sd * (Y.HW + 1.3f));
				const bool bKopru = !Karada(Cm);
				for (int32 n : { Y.A, Y.B }) if (Dug[n].R > 0.f && FVector2D::Distance(K, Dug[n].P) < Dug[n].R + 1.5f) return 0;
				for (int32 o : Yakin(K)) if (o != yi && SegUz(K, Dug[Yol[o].A].P, Dug[Yol[o].B].P) < Yol[o].HW + 1.2f) return 0;
				return bKopru ? 2 : 1;
			};
			int32 Bas = 0, Dr = Durum(0);
			for (int32 k = 1; k <= NP; ++k)
			{
				const int32 Yeni = k < NP ? Durum(k) : -1;
				if (Yeni == Dr) continue;
				const float S0 = Bas * PL, S1 = k * PL;
				if (Dr == 1)
				{
					Serit(S0, S1, sd * (Y.HW + 1.3f), 0.1f, 2.6f, 0.2f, Kaldirim, 9, 0.8f);
					Serit(S0, S1, sd * (Y.HW + 0.08f), 0.1f, 0.16f, 0.22f, Bord, 4, 0.7f);
				}
				else if (Dr == 2)
				{
					Serit(S0, S1, sd * (Y.HW + 1.3f), 0.15f, 2.6f, 0.3f, Kaldirim, 4, 0.8f);
					Serit(S0, S1, sd * (Y.HW + 2.6f), 1.0f, 0.12f, 0.12f, Korkuluk, 0, 0.4f, 0.6f);
					for (float Sp = S0; Sp <= S1; Sp += 6.f) Serit(Sp - 0.05f, Sp + 0.05f, sd * (Y.HW + 2.6f), 0.55f, 0.1f, 1.1f, Korkuluk, 0, 0.4f, 0.6f);
					if (sd < 0) for (float Sp = S0 + 15.f; Sp < S1; Sp += 30.f) { const FVector2D Cm = A + D * Sp; G->Shape(G->Cyl, FVector(Cm.X, Cm.Y, -4.f), FVector(3.f, 3.f, 7.f), FRotator::ZeroRotator, FLinearColor(0.4f, 0.4f, 0.42f), 4, 0.9f); }
				}
				Bas = k; Dr = Yeni;
			}
		}
	}
	// kavşak ve dönemeç dolguları (asfaltın 3 cm altında)
	for (int32 i = 0; i < Dug.Num(); ++i)
	{
		if (Kom[i].Num() == 0) continue;
		const float Rr = Dug[i].R > 0.f ? Dug[i].R : Yol[Kom[i][0]].HW;
		G->Shape(G->Cyl, FVector(Dug[i].P.X, Dug[i].P.Y, -0.28f), FVector(Rr * 2.f, Rr * 2.f, 0.5f), FRotator::ZeroRotator, Asfalt, 8, 0.7f);
	}
	// ---- simgeler, parklar
	Simge();
	// ---- gerçek binalar (OSM izleri: konum, taban, yön, yükseklik). Yola yakın olanlar cepheli, uzaktakiler sade
	{
		const int32 NB = UE_ARRAY_COUNT(GOsmBina) / 6;
		const int32 Tam = bMob ? GTamBina / 2 : GTamBina;
		const int32 Avrupa = NB - GAsyaBina;
		const int32 Sinir = bMob ? FMath::Min(Avrupa, 16000) : Avrupa;
		BinaIz.Reset();
		for (int32 i = 0; i < NB; ++i)
		{
			if (i >= Sinir && i < Avrupa) continue;   // telefonda çizilmeyen bina dükkânın önünü kapatmaz
			const float* B = &GOsmBina[i * 6];
			const float Rr = FMath::Sqrt(B[3] * B[3] + B[4] * B[4]) * 0.5f;
			for (int32 I = FMath::FloorToInt((B[0] - Rr) / GHucre); I <= FMath::FloorToInt((B[0] + Rr) / GHucre); ++I)
				for (int32 J = FMath::FloorToInt((B[1] - Rr) / GHucre); J <= FMath::FloorToInt((B[1] + Rr) / GHucre); ++J) BinaIz.FindOrAdd(HucreAnahtar(I, J)).Add(i);
		}
		for (int32 i = 0; i < NB; ++i)
		{
			if (i >= Sinir && i < Avrupa) continue;
			const float* B = &GOsmBina[i * 6];
			const int32 Stil = (i * 37 + 11) % 997;
			const FVector2D C(B[0], B[1]);
			if (i < Tam && B[3] <= 30.f && B[4] <= 30.f && B[5] <= 34.f) Bina(C, B[2], B[3], B[4], B[5], Stil);
			else Basit(C, B[2], B[3], B[4], B[5], Stil);
			if (i < Avrupa) EngelEkle(C, B[2], B[4], B[3]);
		}
		// camiler: gerçek yerlerinde, taban büyüklüğüne göre kubbe ve minare
		const int32 NC = UE_ARRAY_COUNT(GOsmCami) / 4;
		for (int32 i = 0; i < NC && (!bMob || i < 160); ++i)
		{
			const float* M = &GOsmCami[i * 4];
			const float Kb = FMath::Clamp(M[2] * 0.3f, 4.5f, 15.f);
			Cami(FVector2D(M[0], M[1]), Kb, M[2] > 28.f ? 2 : 1, FMath::Clamp(Kb * 2.6f + 8.f, 18.f, 48.f), M[3], FLinearColor(0.82f, 0.79f, 0.72f));
		}
		// cadde ağaçları: binaya ve kavşağa değmeyecek yerlerde
		for (int32 i = 0; i < (int32)UE_ARRAY_COUNT(GOsmAgac) / 3; ++i)
		{
			const FVector2D P(GOsmAgac[i * 3], GOsmAgac[i * 3 + 1]);
			Agac(P, (int32)GOsmAgac[i * 3 + 2]); AgacP.Add(P); AgacT.Add((uint8)GOsmAgac[i * 3 + 2]);
			EngelDaire(P, 0.45f);
		}
		// park, mezarlık ve koru ağaçları (telefonda daha az)
		for (int32 i = 0; i < (int32)UE_ARRAY_COUNT(GOsmParkAgac) / 3 && (!bMob || i < 1400); ++i)
		{
			const FVector2D P(GOsmParkAgac[i * 3], GOsmParkAgac[i * 3 + 1]);
			Agac(P, (int32)GOsmParkAgac[i * 3 + 2]); AgacP.Add(P); AgacT.Add((uint8)GOsmParkAgac[i * 3 + 2]);
			EngelDaire(P, 0.45f);
		}
		// ---- şehir donatısı: yaya geçitleri, trafik ışıkları, sokak lambaları
		const FLinearColor Direk(0.22f, 0.24f, 0.26f), Beyaz(0.92f, 0.92f, 0.88f);
		IsikHavuz = { G->Dinamik(G->Cube, FLinearColor(0.951f, 0.071f, 0.051f), 0, 0.3f, 9.f, false), G->Dinamik(G->Cube, FLinearColor(0.951f, 0.641f, 0.051f), 0, 0.3f, 9.f, false), G->Dinamik(G->Cube, FLinearColor(0.101f, 0.911f, 0.281f), 0, 0.3f, 9.f, false) };
		for (UInstancedStaticMeshComponent* I : IsikHavuz) if (I) I->SetMobility(EComponentMobility::Movable);
		for (int32 yi = 0; yi < Yol.Num(); ++yi)
		{
			const FTurYol& Y = Yol[yi];
			if (Y.HW < 4.5f) continue;
			const FVector2D A = Dug[Y.A].P, D = Y.Dir, Rt = Sag(D);
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
			// yaya geçidi: büyük kavşağa giren uçta, kavşağın hemen önünde
			for (int32 Uc = 0; Uc < 2; ++Uc)
			{
				const int32 Nd = Uc ? Y.B : Y.A;
				if (Dug[Nd].R <= 0.f || Y.Len < Dug[Nd].R + 8.f) continue;
				const float S0 = Uc ? Y.Len - Dug[Nd].R - 2.5f : Dug[Nd].R + 2.5f;
				for (float La = -Y.HW + 0.7f; La <= Y.HW - 0.6f; La += 1.1f)
				{
					const FVector2D Cm = A + D * S0 + Rt * La;
					G->Box(FVector(Cm.X, Cm.Y, 0.012f), FVector(3.f, 0.55f, 0.02f), Yaw, Beyaz, 0, 0.6f);
				}
				// trafik ışığı: geçidin sağ köşesinde, kaldırımda
				const FVector2D Ic = Uc ? D : -D;   // kavşağa doğru
				const FVector2D K = DirekYeri(A + D * S0 + Sag(Ic) * (Y.HW + 0.7f) - Ic * 1.5f, -Ic, false);
				if (!Karada(K) || IcindeMi(K, 0.3f)) continue;
				G->Shape(G->Cyl, FVector(K.X, K.Y, 2.3f), FVector(0.2f, 0.2f, 4.6f), FRotator::ZeroRotator, Direk, 0, 0.5f, 0.6f);
				const float Yy = FMath::RadiansToDegrees(FMath::Atan2(-Ic.Y, -Ic.X));
				G->Box(FVector(K.X, K.Y, 4.4f), FVector(0.35f, 0.42f, 1.25f), Yy, FLinearColor(0.08f, 0.08f, 0.09f), 0, 0.5f);
				const FLinearColor Isik[3] = { {0.9f, 0.08f, 0.05f}, {0.9f, 0.6f, 0.05f}, {0.1f, 0.85f, 0.25f} };
				FTurIsik L; L.Dug = Nd; L.Yol = yi;
				for (int32 k = 0; k < 3; ++k)
				{
					G->Box(FVector(K.X - Ic.X * 0.19f, K.Y - Ic.Y * 0.19f, 4.8f - k * 0.38f), FVector(0.04f, 0.26f, 0.26f), Yy, Isik[k] * 0.15f, 0, 0.3f);   // sönük cam
					L.T[k] = FTransform(FRotator(0, Yy, 0), FVector(K.X - Ic.X * 0.215f, K.Y - Ic.Y * 0.215f, 4.8f - k * 0.38f) * 100.f, FVector(0.03f, 0.27f, 0.27f));
					FTransform Gz = L.T[k]; Gz.SetScale3D(FVector(0.001f));
					L.Ik[k] = IsikHavuz[k]->AddInstance(Gz, true);
				}
				Isiklar.Add(L);
				if (IsikOfset[Nd] < 0.f) IsikOfset[Nd] = Rng.FRandRange(0.f, 24.f);
				EngelDaire(K, 0.3f);
			}
			// sokak lambası: 32 m'de bir, iki yana sırayla; kaldırım kenarında, yola uzanan kollu
			if (Y.Len < 24.f) continue;
			int32 Say = 0;
			for (float Sp = 10.f; Sp < Y.Len - 8.f; Sp += 32.f, ++Say)
			{
				const int32 sd = (Say % 2) ? 1 : -1;
				const FVector2D Cm = A + D * Sp, K = DirekYeri(Cm + Rt * (sd * (Y.HW + 0.6f)), D, true);
				if (!Karada(Cm) || !Karada(K) || IcindeMi(K, 0.3f)) continue;
				bool bUygun = true;
				for (int32 n : { Y.A, Y.B }) if (Dug[n].R > 0.f && FVector2D::Distance(K, Dug[n].P) < Dug[n].R + 3.f) bUygun = false;
				for (int32 o : Yakin(K)) if (o != yi && SegUz(K, Dug[Yol[o].A].P, Dug[Yol[o].B].P) < Yol[o].HW + 0.5f) bUygun = false;
				if (!bUygun) continue;
				G->Shape(G->Cyl, FVector(K.X, K.Y, 4.f), FVector(0.18f, 0.18f, 8.f), FRotator::ZeroRotator, Direk, 0, 0.5f, 0.6f);
				const FVector2D Kl = K - Rt * (sd * 0.9f);
				G->Box(FVector(Kl.X, Kl.Y, 7.95f), FVector(0.1f, 1.8f, 0.1f), Yaw, Direk, 0, 0.5f, 0.6f);
				const FVector2D Bas = K - Rt * (sd * 1.7f);
				G->Box(FVector(Bas.X, Bas.Y, 7.85f), FVector(0.5f, 0.28f, 0.16f), Yaw, FLinearColor(0.95f, 0.88f, 0.7f), 1, 0.3f, 0.25f);   // fener (gece yanar)
				LambaYer.Add(FVector(Bas.X, Bas.Y, 7.7f));   // altındaki ışık: Gece.cpp
				EngelDaire(K, 0.25f);
			}
		}
	}
	UE_LOG(LogTemp, Log, TEXT("TABELA: %d dukkan yazisi, onunden kayan direk %d, yer bulamayip kalan %d; onu kapali dukkan: donen %d, kaldirilan %d"), Tabelalar.Num(), DirekKayan, DirekKalan, DukkanDonen, DukkanKalkan);
	BinaIz.Empty();
	const double PanoBas = FPlatformTime::Seconds();
	// ---- reklam panoları: yalnız yayındaki ürünlerimiz (ACity::Urun)
	int32 Pi = 0;
	for (int32 Ck : { 2, 10, 16, 21, 26, 4 })
	{
		if (Kom[Nok(Ck)].Num() == 0) continue;
		// önü açık yer ara: önce eski yer (ilk yolun ortası, sağ yan), sonra aynı yolun başka noktaları, sonra komşu yollar
		TArray<int32> Aday = Kom[Nok(Ck)];
		for (int32 a = 0; a < Aday.Num() && Aday.Num() < 60; ++a)
			for (int32 n : { Yol[Aday[a]].A, Yol[Aday[a]].B }) for (int32 o : Kom[n]) Aday.AddUnique(o);
		const FTurYol& Y0 = Yol[Aday[0]];
		FVector2D C = Dug[Y0.A].P + Y0.Dir * (Y0.Len * 0.5f) + Sag(Y0.Dir) * (Y0.HW + 3.5f), Yuz = -Sag(Y0.Dir);
		bool bAcik = false;
		for (int32 a = 0; a < Aday.Num() && !bAcik; ++a)
		{
			const FTurYol& Y = Yol[Aday[a]];
			for (float S : { 0.5f, 0.4f, 0.6f, 0.3f, 0.7f, 0.2f, 0.8f })
			{
				for (float Yan : { 1.f, -1.f })
				{
					const FVector2D Cy = Dug[Y.A].P + Y.Dir * (Y.Len * S) + Sag(Y.Dir) * (Yan * (Y.HW + 3.5f)), Yz = Sag(Y.Dir) * -Yan;
					if (PanoSigar(Cy, Yz, Aday[a])) { C = Cy; Yuz = Yz; bAcik = true; break; }
				}
				if (bAcik) break;
			}
		}
		if (!bAcik && !Karada(C)) continue;   // açık yer de yok, eski yer de denizde
		UE_LOG(LogTemp, Log, TEXT("PANO %s: %s (%.0f, %.0f)"), *ACity::Urun(Pi), bAcik ? TEXT("onu acik") : TEXT("acik yer yok, eski yerinde"), C.X, C.Y);
		G->Board(FVector(C.X, C.Y, 0.f), FMath::RadiansToDegrees(FMath::Atan2(Yuz.Y, Yuz.X)), ACity::Urun(Pi++));
	}
	AgacBitir();
	UE_LOG(LogTemp, Log, TEXT("PANO: yer arama %.1f ms"), (FPlatformTime::Seconds() - PanoBas) * 1000.);
	LambaMat = Cast<UMaterialInstanceDynamic>(G->Mat(FLinearColor(0.95f, 0.88f, 0.7f), 1, 0.3f, 0.25f));
	// performans: uzaktaki parçalar kümeler hâlinde çizilmez (kubbe/minare silüeti hariç);
	// yassı parçalar (çizgi, asfalt, kaldırım, cam, zemin) gölge hesabına girmez
	int32 AgacHavuz = 0, GolgesizHavuz = 0;
	const int32 Uzak = bMob ? 60000 : 120000;
	for (TPair<FString, UInstancedStaticMeshComponent*>& KV : G->Pools)
	{
		UInstancedStaticMeshComponent* I = KV.Value;
		if (!I) continue;
		TArray<FString> Par; KV.Key.ParseIntoArray(Par, TEXT("|"), false);
		const float Rough = Par.Num() > 5 ? FCString::Atof(*Par[5]) : 0.7f;
		const bool bYuvarlak = I->GetStaticMesh() == G->Sph || I->GetStaticMesh() == G->Cone;
		if (bYuvarlak && FMath::IsNearlyEqual(Rough, 0.92f, 0.005f)) { I->SetCullDistances(0, bMob ? 32000 : 90000); ++AgacHavuz; }
		else if (!(bYuvarlak && FMath::IsNearlyEqual(Rough, 0.45f, 0.005f))) I->SetCullDistances(0, Uzak);
		float MaxZ = 0.f;
		for (int32 i = 0; i < I->GetInstanceCount(); ++i) { FTransform T; if (I->GetInstanceTransform(i, T, false)) MaxZ = FMath::Max(MaxZ, T.GetScale3D().Z); }
		if (MaxZ < 0.7f || Rough <= 0.16f) { I->SetCastShadow(false); ++GolgesizHavuz; }
	}
	int32 Ornek = 0; for (const TPair<FString, UInstancedStaticMeshComponent*>& KV : G->Pools) if (KV.Value) Ornek += KV.Value->GetInstanceCount();
	UE_LOG(LogTemp, Warning, TEXT("TUR harita: %d dugum, %d yol, %d engel, %d isik, havuz %d (golgesiz %d, agac %d), ornek %d, kurulum %.2f sn"), Dug.Num(), Yol.Num(), Engel.Num(), Isiklar.Num(), G->Pools.Num(), GolgesizHavuz, AgacHavuz, Ornek, FPlatformTime::Seconds() - KurBas);
}

// ================================================================ araçlar
// 0 Devrim (1961), 1 Anadol (1966), 2 Ceylan (1984, 131 gövde), 3 Tuğ (2023, elektrikli),
// 4 taksi, 5 polis, 6 dolmuş, 7 belediye otobüsü, 8 T1 tramvayı
static const FTurOzellik GOz[7] = {
	{ 44.f, 8.5f, 4.4f, 86.f, TEXT("Devrim"), TEXT("Devrim"), TEXT("1961 · Eskişehir") },
	{ 50.f, 10.f, 4.8f, 92.f, TEXT("Anadol"), TEXT("Anadol"), TEXT("1966 · elyaf gövde") },
	{ 48.f, 9.5f, 5.3f, 96.f, TEXT("Ceylan"), TEXT("Ceylan"), TEXT("1984 · Bursa") },
	{ 58.f, 14.f, 6.2f, 90.f, TEXT("Tuğ"), TEXT("Tuğ"), TEXT("2023 · elektrikli") },
	// ekip ve servis: Klasik acil.js TIP fiziği (ekip vmax 36 m/s, servis 31 m/s, ivme 3,0, fren 9 m/s²)
	{ 36.f, 3.f, 5.6f, 88.f, TEXT("Ekip aracı"), TEXT("Crew 4x4"), TEXT("4x4 · saha ekibi, 4 kişi"), 9.f },
	{ 31.f, 3.f, 4.8f, 84.f, TEXT("Servis aracı"), TEXT("Service van"), TEXT("panelvan · yedek parça"), 9.f },
	{ 23.f, 2.6f, 3.2f, 46.f, TEXT("Kanat tırı"), TEXT("Blade truck"), TEXT("çekici + 73 m kanat dorsesi · eskortlu") },
};

ATurArac::ATurArac()
{
	PrimaryActorTick.bCanEverTick = false;
	Kok = CreateDefaultSubobject<USceneComponent>(TEXT("Kok"));
	RootComponent = Kok;
	Govde = CreateDefaultSubobject<USceneComponent>(TEXT("Govde"));
	Govde->SetupAttachment(Kok);
	AutoPossessAI = EAutoPossessAI::Disabled;
}

// Klasik trailerExt + kanat.rotation.x = −bl: kanat kökünden kalkar (en çok 1 radyan), dorse içeri kayar, uç çerçevesi gizlenir
void ATurArac::KanatBos(bool b)
{
	bKanatBos = b;
	if (KanatKok) KanatKok->SetVisibility(!b, true);
	if (UcCerceve) UcCerceve->SetVisibility(!b, true);
}

void ATurArac::KanatAyar(float Bl, float Uz)
{
	if (!Boji || !Omurga) return;
	if (KanatKok) KanatKok->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(Bl), 0, 0));
	Boji->SetRelativeLocation(FVector(-(10.5f + Uz) * 100.f, 0, 0));
	if (UcCerceve) UcCerceve->SetVisibility(Bl < 0.05f && !bKanatBos, true);
	Omurga->SetVisibility(Uz > 0.3f);
	Omurga->SetRelativeLocation(FVector(-(12.8f + Uz * 0.5f) * 100.f, 0, 125.f));
	const FVector Sc = Omurga->GetRelativeScale3D(); Omurga->SetRelativeScale3D(FVector(Uz + 1.f, Sc.Y, Sc.Z));
}

UStaticMeshComponent* ATurArac::Par(UStaticMesh* M, FVector LocM, FVector SizeM, FRotator R, UMaterialInterface* Mt)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(M);
	C->SetMaterial(0, Mt);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetupAttachment(ParKok ? ParKok : Govde);
	C->SetRelativeLocation(LocM * 100.f);
	C->SetRelativeRotation(R);
	C->SetRelativeScale3D(SizeM);
	C->RegisterComponent();
	return C;
}

void ATurArac::KurGercek(int32 InModel, UStaticMesh* M)
{
	// gerçek araç modeli (Sketchfab CC-BY, markasız): tek örgü, gövdeye oturtulur; boy/en örgüden
	Model = InModel;
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(M);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetupAttachment(Govde);
	const FBoxSphereBounds B = M->GetBounds();
	const bool bYanlamasina = B.BoxExtent.Y > B.BoxExtent.X;   // glTF'den gelen örgüde boy Y ekseninde
	const FRotator R(0, bYanlamasina ? GercekYaw : 0.f, 0);
	const FVector O = R.RotateVector(FVector(B.Origin.X, B.Origin.Y, 0.f));
	C->SetRelativeRotation(R);
	C->SetRelativeLocation(FVector(-O.X, -O.Y, -(B.Origin.Z - B.BoxExtent.Z)));
	C->RegisterComponent();
	Boy = FMath::Max(B.BoxExtent.X, B.BoxExtent.Y) * 0.02f; Genis = FMath::Min(B.BoxExtent.X, B.BoxExtent.Y) * 0.02f;
	Yuk = B.BoxExtent.Z * 0.02f;
}

void ATurArac::LambaKur(ACity* G)
{
	// Klasik lights(): önde iki far, arkada iki stop camı; hazır modelin camı yanmadığından gün batımında ve gecede görünür (FarAyar)
	if (Lamba.Num() || !G) return;
	const bool bPikap = Model == 9;   // refakat kamyoneti: cam yerleri modelden
	for (int32 a = -1; a <= 1; a += 2) for (int32 b = -1; b <= 1; b += 2)
	{
		const FVector P(a * (Boy * 0.5f - (bPikap ? (a > 0 ? 0.3f : 0.17f) : 0.2f)), b * (Genis * 0.5f - (bPikap ? (a > 0 ? 0.42f : 0.3f) : 0.36f)), Yuk * (a > 0 ? (bPikap ? 0.535f : 0.47f) : 0.55f));
		UStaticMeshComponent* C = Par(G->Sph, P, a > 0 ? FVector(0.1f, 0.24f, 0.16f) : FVector(0.08f, 0.16f, 0.24f), FRotator::ZeroRotator,
			a > 0 ? G->Mat(FLinearColor(1.f, 0.94f, 0.8f), 1, 0.4f, 12.f) : G->Mat(FLinearColor(1.f, 0.012f, 0.008f), 1, 0.4f, 1.6f));
		C->SetCastShadow(false); C->SetVisibility(false); Lamba.Add(C);
	}
}

void ATurArac::DortluKur(UStaticMesh* Kup, UMaterialInterface* Mt)
{
	// dört köşede turuncu sinyal camı (ön +X): yalnız yanarken görünür, gölge düşürmez
	if (Dortlu.Num() || !Kup || !Mt) return;
	for (int32 a = -1; a <= 1; a += 2) for (int32 b = -1; b <= 1; b += 2)
	{
		const float Zz = Yuk * (a > 0 ? 0.47f : 0.55f);   // ön far hizası, arka stop hizası
		UStaticMeshComponent* C = Par(Kup, FVector(a * (Boy * 0.5f - 0.04f), b * (Genis * 0.5f - 0.2f), Zz), FVector(0.06f, 0.16f, 0.07f), FRotator::ZeroRotator, Mt);
		C->SetCastShadow(false);
		C->SetVisibility(false);
		Dortlu.Add(C);
	}
}

void ATurArac::SinyalKur(UStaticMesh* Kup, UMaterialInterface* Mt)
{
	// oyuncunun aracı. Tırda Klasik buildTruck sig yeri (ön köşe + kabin yanı), dorsede bog.sigL/sigR (arka boji); otomobilde dört köşe
	if (Dortlu.Num() || !Kup || !Mt) return;
	if (Model != 11 && Model != 12 && Model != 13 && Model != 14) { DortluKur(Kup, Mt); return; }
	USceneComponent* Eski = ParKok; ParKok = Model == 11 ? nullptr : Boji;
	auto Ekle = [&](const FVector& L, const FVector& B) { UStaticMeshComponent* C = Par(Kup, L, B, FRotator::ZeroRotator, Mt); C->SetCastShadow(false); C->SetVisibility(false); Dortlu.Add(C); };
	if (Model == 11)
	{
		for (int32 b = -1; b <= 1; b += 2) Ekle(FVector(4.17f, b * 1.16f, 1.48f), FVector(0.08f, 0.22f, 0.14f));
		for (int32 b = -1; b <= 1; b += 2) Ekle(FVector(3.4f, b * 1.28f, 2.2f), FVector(0.3f, 0.06f, 0.12f));
	}
	else for (int32 b = -1; b <= 1; b += 2) Ekle(FVector(-2.0f, b * 0.55f, 0.95f), FVector(0.06f, 0.2f, 0.14f));
	ParKok = Eski;
}

void ATurArac::DortluYak(bool bYan) { SinyalYak(bYan ? 3 : 0); }

void ATurArac::SinyalYak(int32 Yan)
{
	// Yan: 1 sol, 2 sağ, 3 ikisi; lambalar sol-sağ sırayla dizili
	if (Yan == SinyalYan) return;
	SinyalYan = Yan;
	for (int32 i = 0; i < Dortlu.Num(); ++i) if (Dortlu[i]) Dortlu[i]->SetVisibility((Yan & (i % 2 ? 2 : 1)) != 0);
}

void ATurArac::SpanzetGoster(bool bVar)
{
	for (UStaticMeshComponent* C : Spanzet) if (C) C->SetVisibility(bVar);
}

void ATurArac::KasaEtiket(ACity* G, const FString& Oem, bool bTr)
{
	// Klasik labelCrate(c, oem + '|' + T(cr1..cr3)) ve OEM_COL
	static const TCHAR* Ad[2][3] = { { TEXT("SCADA PANOSU"), TEXT("KESİCİ"), TEXT("YEDEK PARÇA") }, { TEXT("SCADA PANEL"), TEXT("SWITCHGEAR"), TEXT("SPARE PARTS") } };
	FColor Renk(0x1d, 0x3e, 0x7a);
	if (Oem == TEXT("EMERKAN")) Renk = FColor(0x1e, 0x7a, 0x3c);
	else if (Oem == TEXT("TASVEK")) Renk = FColor(0x1f, 0x5f, 0xa8);
	else if (Oem == TEXT("MENSİ GASAMA")) Renk = FColor(0x0b, 0x6f, 0x78);
	else if (Oem == TEXT("NOVAREJ")) Renk = FColor(0x2b, 0x2f, 0x6b);
	else if (Oem == TEXT("VINDGOL")) Renk = FColor(0x1b, 0x6b, 0x4a);
	UMaterialInterface* Bm = G ? G->Mat(FLinearColor::FromSRGBColor(Renk), 0, 0.6f) : nullptr;
	for (UStaticMeshComponent* C : KasaBant) if (C && Bm) C->SetMaterial(0, Bm);
	for (int32 k = 0; k < KasaYazi.Num(); ++k)
	{
		const int32 Kasa = k / 6, Sira = k % 3;
		const FString M = (Sira == 0 || Model == 14) ? Oem : (Sira == 1 ? FString(Ad[bTr ? 0 : 1][FMath::Clamp(Kasa, 0, 2)]) : FString(bTr ? TEXT("KIRILACAK EŞYA") : TEXT("FRAGILE")));
		if (KasaYazi[k]) KasaYazi[k]->SetText(FText::FromString(M));
	}
}

void ATurArac::Kur(ACity* G, int32 InModel, FLinearColor Boya, const FString& Plaka)
{
	Model = InModel;
	UStaticMesh* Cube = G->Cube; UStaticMesh* Cyl = G->Cyl; UStaticMesh* Sph = G->Sph;
	UMaterialInterface* Bo = G->Mat(Boya, 0, 0.18f, 0.4f);
	UMaterialInterface* Cam = G->Mat(FLinearColor(0.03f, 0.05f, 0.07f), 0, 0.04f, 0.6f);
	UMaterialInterface* Krom = G->Mat(FLinearColor(0.75f, 0.75f, 0.78f), 0, 0.12f, 1.f);
	UMaterialInterface* Siyah = G->Mat(FLinearColor(0.015f, 0.015f, 0.016f), 0, 0.6f, 0.f);
	UMaterialInterface* Beyaz = G->Mat(FLinearColor(0.9f, 0.9f, 0.88f), 0, 0.4f, 0.f);
	UMaterialInterface* Far = G->Mat(FLinearColor(1.f, 0.96f, 0.85f), 1, 0.5f, 3.f);
	UMaterialInterface* Stop = G->Mat(FLinearColor(1.f, 0.05f, 0.03f), 1, 0.5f, 2.f);
	TArray<FVector> Tekerler;   // ayrıntı geçişi için (X, Y, yarıçap)
	auto Yuvarlak = [&](FVector C, FVector S, float R, UMaterialInterface* Mt)
	{
		// köşeleri yuvarlatılmış kaporta kütlesi: iki kesişen kutu + dört dikey silindir
		Par(Cube, C, FVector(S.X - 2.f * R, S.Y, S.Z), FRotator::ZeroRotator, Mt);
		Par(Cube, C, FVector(S.X, S.Y - 2.f * R, S.Z), FRotator::ZeroRotator, Mt);
		for (int32 a = -1; a <= 1; a += 2) for (int32 b = -1; b <= 1; b += 2)
			Par(Cyl, C + FVector(a * (S.X * 0.5f - R), b * (S.Y * 0.5f - R), 0), FVector(2.f * R, 2.f * R, S.Z), FRotator::ZeroRotator, Mt);
	};
	const bool bDetay = Plaka.EndsWith(TEXT("MA 1923"));   // oyuncunun arabaları: jant kolları, göbek kapağı, fren diski
	auto Teker = [&](float X, float Y, float R, float En, bool bBeyazYanak)
	{
		Tekerler.Add(FVector(X, Y, R));
		if (bDetay)
		{
			const float Ys = Y + (Y > 0 ? 1.f : -1.f) * (En * 0.5f + 0.014f);
			for (int32 k = 0; k < 5; ++k)
			{
				const float A = k * 72.f, Ra = FMath::DegreesToRadians(A);
				Par(Cube, FVector(X + FMath::Cos(Ra) * R * 0.15f, Ys, R * 0.5f + FMath::Sin(Ra) * R * 0.15f), FVector(R * 0.3f, 0.012f, R * 0.07f), FRotator(-A, 0, 0), Krom);
			}
			Par(Cyl, FVector(X, Ys + (Y > 0 ? 0.004f : -0.004f), R * 0.5f), FVector(R * 0.16f, R * 0.16f, 0.012f), FRotator(0, 0, 90.f), Krom);
			Par(Cyl, FVector(X, Y, R * 0.5f), FVector(R * 0.62f, R * 0.62f, En * 0.6f), FRotator(0, 0, 90.f), G->Mat(FLinearColor(0.32f, 0.3f, 0.29f), 0, 0.35f, 0.8f));   // fren diski
		}
		Par(Cyl, FVector(X, Y, R * 0.5f), FVector(R, R, En), FRotator(0, 0, 90.f), Siyah);
		Par(Cyl, FVector(X, Y + (Y > 0 ? 0.01f : -0.01f), R * 0.5f), FVector(R * 0.55f, R * 0.55f, En + 0.02f), FRotator(0, 0, 90.f), bBeyazYanak ? Beyaz : Krom);
	};
	if (Model == 0)   // Devrim: uzun, yuvarlak hatlı 60'lar sedanı, krom tamponlar, beyaz yanaklı lastik
	{
		Boy = 4.7f; Genis = 1.8f;
		Yuvarlak(FVector(0, 0, 0.62f), FVector(4.5f, 1.76f, 0.5f), 0.32f, Bo);
		for (int32 s = -1; s <= 1; s += 2)
		{
			Par(Sph, FVector(1.35f, s * 0.62f, 0.78f), FVector(1.7f, 0.55f, 0.42f), FRotator::ZeroRotator, Bo);   // ön çamurluk
			Par(Cube, FVector(-1.45f, s * 0.66f, 0.78f), FVector(1.7f, 0.46f, 0.36f), FRotator::ZeroRotator, Bo);  // arka çamurluk (düz yan panel)
			Par(Cube, FVector(-2.05f, s * 0.7f, 0.98f), FVector(0.5f, 0.08f, 0.16f), FRotator(10.f, 0, 0), Bo);    // küçük kanatçık
			Par(Sph, FVector(2.22f, s * 0.6f, 0.74f), FVector(0.22f, 0.2f, 0.2f), FRotator::ZeroRotator, Far);    // yuvarlak far
			Par(Sph, FVector(-2.27f, s * 0.62f, 0.8f), FVector(0.12f, 0.18f, 0.12f), FRotator::ZeroRotator, Stop);
		}
		Par(Cube, FVector(-0.25f, 0, 1.1f), FVector(1.7f, 1.48f, 0.46f), FRotator::ZeroRotator, Cam);       // yan camlar
		Par(Cube, FVector(0.75f, 0, 1.08f), FVector(0.5f, 1.46f, 0.08f), FRotator(0, 0, 0), Cam);
		Par(Cube, FVector(0.72f, 0, 1.09f), FVector(0.06f, 1.46f, 0.52f), FRotator(-38.f, 0, 0), Cam);      // eğik ön cam
		Par(Cube, FVector(-1.22f, 0, 1.09f), FVector(0.06f, 1.46f, 0.52f), FRotator(34.f, 0, 0), Cam);      // eğik arka cam
		Par(Cube, FVector(-0.25f, 0, 1.36f), FVector(1.8f, 1.5f, 0.07f), FRotator::ZeroRotator, Bo);        // düz tavan
		Par(Cube, FVector(-0.25f, 0, 1.33f), FVector(1.9f, 1.44f, 0.06f), FRotator::ZeroRotator, Bo);
		for (int32 s = -1; s <= 1; s += 2)
		{
			Par(Cube, FVector(-0.25f, s * 0.745f, 1.1f), FVector(0.07f, 0.04f, 0.48f), FRotator::ZeroRotator, Bo);   // orta direk
			Par(Cube, FVector(0.f, s * 0.9f, 0.55f), FVector(4.3f, 0.03f, 0.03f), FRotator::ZeroRotator, Krom);
		}
		Par(Cube, FVector(-1.85f, 0, 0.9f), FVector(0.9f, 1.6f, 0.06f), FRotator(-4.f, 0, 0), Bo);            // bagaj kapağı
		Par(Cube, FVector(1.75f, 0, 0.9f), FVector(1.0f, 1.6f, 0.06f), FRotator(-3.f, 0, 0), Bo);             // kaput
		Par(Cube, FVector(2.3f, 0, 0.48f), FVector(0.14f, 1.8f, 0.16f), FRotator::ZeroRotator, Krom);
		Par(Cube, FVector(-2.33f, 0, 0.5f), FVector(0.14f, 1.8f, 0.16f), FRotator::ZeroRotator, Krom);
		Par(Cube, FVector(2.26f, 0, 0.66f), FVector(0.06f, 0.8f, 0.2f), FRotator::ZeroRotator, Krom);   // ızgara
		Par(Cube, FVector(0, 0.89f, 0.72f), FVector(4.2f, 0.02f, 0.05f), FRotator::ZeroRotator, Krom);
		Par(Cube, FVector(0, -0.89f, 0.72f), FVector(4.2f, 0.02f, 0.05f), FRotator::ZeroRotator, Krom);
		for (int32 s = -1; s <= 1; s += 2) { Teker(1.4f, s * 0.8f, 0.66f, 0.22f, true); Teker(-1.4f, s * 0.8f, 0.66f, 0.22f, true); }
	}
	else if (Model == 1)   // Anadol: kısa arka, iki renk (krem tavan), çift yuvarlak far
	{
		Boy = 4.2f; Genis = 1.7f;
		Yuvarlak(FVector(0, 0, 0.6f), FVector(4.1f, 1.66f, 0.55f), 0.22f, Bo);
		Par(Cube, FVector(1.35f, 0, 0.9f), FVector(1.35f, 1.6f, 0.08f), FRotator(-3.f, 0, 0), Bo);
		Par(Cube, FVector(-0.35f, 0, 1.13f), FVector(1.9f, 1.5f, 0.48f), FRotator::ZeroRotator, Cam);
		Par(Cube, FVector(-0.35f, 0, 1.4f), FVector(1.75f, 1.48f, 0.07f), FRotator::ZeroRotator, Beyaz);   // krem tavan
		Par(Cube, FVector(-1.6f, 0, 1.0f), FVector(0.9f, 1.5f, 0.3f), FRotator(-14.f, 0, 0), Bo);           // eğik arka
		for (int32 s = -1; s <= 1; s += 2)
		{
			Par(Cube, FVector(0.6f, s * 0.75f, 1.13f), FVector(0.08f, 0.06f, 0.48f), FRotator::ZeroRotator, Bo);
			Par(Cyl, FVector(2.06f, s * 0.42f, 0.72f), FVector(0.17f, 0.17f, 0.04f), FRotator(90.f, 0, 0), Far);
			Par(Cyl, FVector(2.06f, s * 0.64f, 0.72f), FVector(0.15f, 0.15f, 0.04f), FRotator(90.f, 0, 0), Far);
			Par(Cube, FVector(-2.06f, s * 0.58f, 0.72f), FVector(0.05f, 0.34f, 0.12f), FRotator::ZeroRotator, Stop);
		}
		Par(Cube, FVector(2.1f, 0, 0.45f), FVector(0.1f, 1.7f, 0.14f), FRotator::ZeroRotator, Krom);
		Par(Cube, FVector(-2.1f, 0, 0.45f), FVector(0.1f, 1.7f, 0.14f), FRotator::ZeroRotator, Krom);
		for (int32 s = -1; s <= 1; s += 2) { Teker(1.3f, s * 0.76f, 0.62f, 0.2f, false); Teker(-1.3f, s * 0.76f, 0.62f, 0.2f, false); }
	}
	else if (Model == 2 || Model == 4 || Model == 5)   // Ceylan gövdesi (taksi ve polis de bu gövdede)
	{
		Boy = 4.3f; Genis = 1.72f;
		Yuvarlak(FVector(0, 0, 0.62f), FVector(4.25f, 1.7f, 0.56f), 0.16f, Bo);
		Par(Cube, FVector(1.42f, 0, 0.93f), FVector(1.35f, 1.64f, 0.08f), FRotator(-2.f, 0, 0), Bo);
		Par(Cube, FVector(-1.6f, 0, 0.93f), FVector(0.95f, 1.64f, 0.08f), FRotator::ZeroRotator, Bo);
		Par(Cube, FVector(-0.18f, 0, 1.17f), FVector(2.05f, 1.54f, 0.5f), FRotator::ZeroRotator, Cam);
		Par(Cube, FVector(-0.18f, 0, 1.44f), FVector(1.88f, 1.5f, 0.06f), FRotator::ZeroRotator, Bo);
		for (int32 s = -1; s <= 1; s += 2)
		{
			Par(Cube, FVector(0.86f, s * 0.76f, 1.17f), FVector(0.08f, 0.06f, 0.5f), FRotator::ZeroRotator, Bo);
			Par(Cube, FVector(-0.2f, s * 0.77f, 1.17f), FVector(0.07f, 0.05f, 0.5f), FRotator::ZeroRotator, Bo);
			Par(Cube, FVector(-1.22f, s * 0.76f, 1.17f), FVector(0.08f, 0.06f, 0.5f), FRotator::ZeroRotator, Bo);
			Par(Cube, FVector(2.14f, s * 0.55f, 0.72f), FVector(0.05f, 0.42f, 0.17f), FRotator::ZeroRotator, Far);   // köşeli far
			Par(Cube, FVector(-2.14f, s * 0.58f, 0.74f), FVector(0.05f, 0.4f, 0.14f), FRotator::ZeroRotator, Stop);
		}
		Par(Cube, FVector(2.16f, 0, 0.72f), FVector(0.05f, 0.62f, 0.16f), FRotator::ZeroRotator, Siyah);
		Par(Cube, FVector(2.18f, 0, 0.45f), FVector(0.12f, 1.74f, 0.18f), FRotator::ZeroRotator, Siyah);   // kauçuk tampon
		Par(Cube, FVector(-2.18f, 0, 0.45f), FVector(0.12f, 1.74f, 0.18f), FRotator::ZeroRotator, Siyah);
		for (int32 s = -1; s <= 1; s += 2) { Teker(1.33f, s * 0.78f, 0.62f, 0.22f, false); Teker(-1.33f, s * 0.78f, 0.62f, 0.22f, false); }
		if (Model == 4)
		{
			UMaterialInterface* Dama = G->Mat(FLinearColor(0.02f, 0.02f, 0.02f), 0, 0.4f, 0.f);
			for (int32 s = -1; s <= 1; s += 2) for (int32 k = 0; k < 8; ++k)
				Par(Cube, FVector(-1.6f + k * 0.42f, s * 0.86f, 0.62f + (k % 2) * 0.1f), FVector(0.21f, 0.02f, 0.1f), FRotator::ZeroRotator, Dama);
			Par(Cube, FVector(-0.2f, 0, 1.58f), FVector(0.32f, 0.75f, 0.2f), FRotator::ZeroRotator, G->Mat(FLinearColor(1.f, 0.85f, 0.3f), 1, 0.5f, 1.5f));
			UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(this); LevhaYazisi(Tx);
			Tx->SetupAttachment(Govde); Tx->RegisterComponent();
			Tx->SetRelativeLocation(FVector(-36.6f, 0, 158.f)); Tx->SetRelativeRotation(FRotator(0, 180.f, 0));
			Tx->SetText(FText::FromString(TEXT("TAKSİ"))); Tx->SetHorizontalAlignment(EHTA_Center); Tx->SetVerticalAlignment(EVRTA_TextCenter);
			Tx->SetWorldSize(14.f); Tx->SetTextRenderColor(FColor::Black);   // lambanın arka yüzünde (içinde kalıyordu, hiç görünmüyordu)
		}
		if (Model == 5)
		{
			UMaterialInterface* Lac = G->Mat(FLinearColor(0.02f, 0.1f, 0.45f), 0, 0.25f, 0.3f);
			for (int32 s = -1; s <= 1; s += 2) Par(Cube, FVector(0, s * 0.86f, 0.66f), FVector(4.1f, 0.02f, 0.3f), FRotator::ZeroRotator, Lac);
			Par(Cube, FVector(-0.2f, 0, 1.52f), FVector(0.3f, 1.2f, 0.1f), FRotator::ZeroRotator, Siyah);
			Kirmizi = Par(Cube, FVector(-0.2f, -0.33f, 1.6f), FVector(0.26f, 0.44f, 0.1f), FRotator::ZeroRotator, G->Mat(FLinearColor(1.f, 0.05f, 0.04f), 1, 0.5f, 20.f));
			Mavi = Par(Cube, FVector(-0.2f, 0.33f, 1.6f), FVector(0.26f, 0.44f, 0.1f), FRotator::ZeroRotator, G->Mat(FLinearColor(0.08f, 0.25f, 1.f), 1, 0.5f, 25.f));
		}
	}
	else if (Model == 3)   // Tuğ: yüksek gövdeli elektrikli SUV, ince ışık çubukları, siyah tavan
	{
		Boy = 4.6f; Genis = 1.9f;
		Yuvarlak(FVector(0, 0, 0.78f), FVector(4.5f, 1.88f, 0.78f), 0.3f, Bo);
		Par(Cube, FVector(1.55f, 0, 1.2f), FVector(1.3f, 1.8f, 0.1f), FRotator(-6.f, 0, 0), Bo);
		Par(Cube, FVector(-0.35f, 0, 1.45f), FVector(2.7f, 1.72f, 0.56f), FRotator::ZeroRotator, Cam);
		Par(Cube, FVector(-0.4f, 0, 1.75f), FVector(2.5f, 1.66f, 0.06f), FRotator::ZeroRotator, Siyah);
		Par(Cube, FVector(-1.95f, 0, 1.38f), FVector(0.55f, 1.74f, 0.5f), FRotator(-20.f, 0, 0), Bo);
		Par(Cube, FVector(2.26f, 0, 1.0f), FVector(0.04f, 1.6f, 0.05f), FRotator::ZeroRotator, G->Mat(FLinearColor(0.85f, 0.95f, 1.f), 1, 0.5f, 6.f));
		Par(Cube, FVector(-2.26f, 0, 1.12f), FVector(0.04f, 1.7f, 0.06f), FRotator::ZeroRotator, G->Mat(FLinearColor(1.f, 0.06f, 0.04f), 1, 0.5f, 5.f));
		Par(Cube, FVector(0, 0, 0.42f), FVector(4.52f, 1.9f, 0.26f), FRotator::ZeroRotator, Siyah);   // dodik
		for (int32 s = -1; s <= 1; s += 2) { Teker(1.45f, s * 0.84f, 0.76f, 0.26f, false); Teker(-1.45f, s * 0.84f, 0.76f, 0.26f, false); }
	}
	else if (Model == 6)   // dolmuş: sarı minibüs, siyah dama şerit
	{
		Boy = 5.4f; Genis = 2.0f;
		Par(Cube, FVector(0, 0, 1.25f), FVector(5.3f, 1.95f, 1.9f), FRotator::ZeroRotator, Bo);
		for (int32 s = -1; s <= 1; s += 2)
		{
			Par(Cube, FVector(-0.3f, s * 0.98f, 1.65f), FVector(4.f, 0.02f, 0.65f), FRotator::ZeroRotator, Cam);
			for (int32 k = 0; k < 12; ++k) Par(Cube, FVector(-2.4f + k * 0.42f, s * 0.985f, 0.95f + (k % 2) * 0.1f), FVector(0.21f, 0.02f, 0.1f), FRotator::ZeroRotator, Siyah);
			Par(Cube, FVector(2.66f, s * 0.7f, 0.75f), FVector(0.04f, 0.3f, 0.18f), FRotator::ZeroRotator, Far);
		}
		Par(Cube, FVector(2.62f, 0, 1.6f), FVector(0.1f, 1.8f, 0.85f), FRotator(-8.f, 0, 0), Cam);
		for (int32 s = -1; s <= 1; s += 2) { Teker(1.8f, s * 0.86f, 0.7f, 0.24f, false); Teker(-1.7f, s * 0.86f, 0.7f, 0.24f, false); }
	}
	else if (Model == 7)   // belediye otobüsü
	{
		Boy = 12.f; Genis = 2.5f;
		Par(Cube, FVector(0, 0, 1.75f), FVector(12.f, 2.5f, 2.9f), FRotator::ZeroRotator, Beyaz);
		for (int32 s = -1; s <= 1; s += 2)
		{
			Par(Cube, FVector(0, s * 1.255f, 2.2f), FVector(11.2f, 0.02f, 1.1f), FRotator::ZeroRotator, Cam);
			Par(Cube, FVector(0, s * 1.26f, 1.15f), FVector(12.f, 0.02f, 0.22f), FRotator::ZeroRotator, G->Mat(FLinearColor(0.05f, 0.25f, 0.6f), 0, 0.3f, 0.f));
			Par(Cube, FVector(0, s * 1.26f, 0.9f), FVector(12.f, 0.02f, 0.12f), FRotator::ZeroRotator, G->Mat(FLinearColor(0.7f, 0.05f, 0.05f), 0, 0.3f, 0.f));
		}
		Par(Cube, FVector(6.01f, 0, 2.1f), FVector(0.02f, 2.3f, 1.5f), FRotator::ZeroRotator, Cam);
		for (int32 s = -1; s <= 1; s += 2) { Teker(4.2f, s * 1.05f, 1.0f, 0.3f, false); Teker(-3.6f, s * 1.05f, 1.0f, 0.3f, false); }
	}
	else if (Model == 9)   // ekip aracı: yerden yüksek, kısa çıkıntılı 4x4 (saha ekibi; marka yok), plastik dodik, tavan barı
	{
		Boy = 4.34f; Genis = 1.82f;
		Yuvarlak(FVector(0, 0, 0.88f), FVector(4.3f, 1.8f, 0.62f), 0.24f, Bo);
		Par(Cube, FVector(1.48f, 0, 1.2f), FVector(1.25f, 1.72f, 0.1f), FRotator(-6.f, 0, 0), Bo);              // kaput
		Par(Cube, FVector(-0.4f, 0, 1.47f), FVector(2.45f, 1.66f, 0.54f), FRotator::ZeroRotator, Cam);         // camlar
		Par(Cube, FVector(1.0f, 0, 1.47f), FVector(0.06f, 1.62f, 0.62f), FRotator(-34.f, 0, 0), Cam);          // eğik ön cam
		Par(Cube, FVector(-0.45f, 0, 1.76f), FVector(2.45f, 1.66f, 0.07f), FRotator::ZeroRotator, Bo);         // tavan
		Par(Cube, FVector(-1.72f, 0, 1.45f), FVector(0.14f, 1.66f, 0.6f), FRotator(8.f, 0, 0), Bo);            // dik arka kapı
		Par(Cube, FVector(-1.8f, 0, 1.5f), FVector(0.04f, 1.3f, 0.36f), FRotator(8.f, 0, 0), Cam);
		Par(Cube, FVector(0, 0, 0.6f), FVector(4.36f, 1.84f, 0.24f), FRotator::ZeroRotator, Siyah);           // plastik dodik
		Par(Cube, FVector(2.2f, 0, 0.62f), FVector(0.14f, 1.84f, 0.26f), FRotator::ZeroRotator, Siyah);       // tamponlar
		Par(Cube, FVector(-2.2f, 0, 0.64f), FVector(0.14f, 1.84f, 0.26f), FRotator::ZeroRotator, Siyah);
		Par(Cube, FVector(2.24f, 0, 0.5f), FVector(0.06f, 1.1f, 0.12f), FRotator::ZeroRotator, Krom);         // karter koruması
		Par(Cube, FVector(2.19f, 0, 0.96f), FVector(0.05f, 1.0f, 0.24f), FRotator::ZeroRotator, Siyah);       // ızgara
		Par(Cube, FVector(2.21f, 0, 1.0f), FVector(0.03f, 0.96f, 0.04f), FRotator::ZeroRotator, Krom);
		for (int32 s = -1; s <= 1; s += 2)
		{
			Par(Cube, FVector(2.17f, s * 0.66f, 1.0f), FVector(0.06f, 0.36f, 0.15f), FRotator::ZeroRotator, Far);
			Par(Cube, FVector(-2.18f, s * 0.76f, 1.22f), FVector(0.05f, 0.12f, 0.38f), FRotator::ZeroRotator, Stop);
			Par(Cube, FVector(-0.45f, s * 0.68f, 1.84f), FVector(2.2f, 0.05f, 0.06f), FRotator::ZeroRotator, Siyah);   // tavan barı
			Par(Cube, FVector(0.35f, s * 0.835f, 1.47f), FVector(0.1f, 0.05f, 0.54f), FRotator::ZeroRotator, Siyah);   // orta direk
			Par(Cube, FVector(-0.95f, s * 0.835f, 1.47f), FVector(0.1f, 0.05f, 0.54f), FRotator::ZeroRotator, Siyah);
		}
		for (int32 s = -1; s <= 1; s += 2) { Teker(1.34f, s * 0.82f, 0.74f, 0.25f, false); Teker(-1.34f, s * 0.82f, 0.74f, 0.25f, false); }
	}
	else if (Model == 10)   // servis aracı: kısa burunlu panelvan (yedek parça), yük bölümü penceresiz, tavanda merdiven
	{
		Boy = 4.4f; Genis = 1.84f;
		Yuvarlak(FVector(-0.3f, 0, 1.2f), FVector(3.8f, 1.82f, 1.32f), 0.14f, Bo);                              // kabin + yük bölümü
		Yuvarlak(FVector(1.82f, 0, 0.86f), FVector(0.76f, 1.78f, 0.62f), 0.2f, Bo);                             // kısa burun
		Par(Cube, FVector(1.42f, 0, 1.47f), FVector(0.06f, 1.66f, 0.86f), FRotator(-36.f, 0, 0), Cam);          // ön cam
		Par(Cube, FVector(-0.3f, 0, 1.88f), FVector(3.7f, 1.72f, 0.05f), FRotator::ZeroRotator, Bo);
		Par(Cube, FVector(2.24f, 0, 0.62f), FVector(0.12f, 1.82f, 0.24f), FRotator::ZeroRotator, Siyah);
		Par(Cube, FVector(-2.22f, 0, 0.6f), FVector(0.12f, 1.82f, 0.22f), FRotator::ZeroRotator, Siyah);
		Par(Cube, FVector(2.21f, 0, 0.9f), FVector(0.04f, 0.9f, 0.2f), FRotator::ZeroRotator, Siyah);
		Par(Cube, FVector(-2.215f, 0, 1.2f), FVector(0.02f, 0.02f, 1.25f), FRotator::ZeroRotator, Siyah);      // arka kapı ayrımı
		UMaterialInterface* Serit = G->Mat(FLinearColor(0.1f, 0.42f, 0.28f), 0, 0.35f, 0.2f);
		for (int32 s = -1; s <= 1; s += 2)
		{
			Par(Cube, FVector(0.98f, s * 0.912f, 1.5f), FVector(0.85f, 0.02f, 0.5f), FRotator::ZeroRotator, Cam);   // kapı camı
			Par(Cube, FVector(-2.215f, s * 0.42f, 1.55f), FVector(0.02f, 0.66f, 0.4f), FRotator::ZeroRotator, Cam);  // arka camlar
			Par(Cube, FVector(-0.1f, s * 0.915f, 1.2f), FVector(0.012f, 0.008f, 1.15f), FRotator::ZeroRotator, Siyah); // sürgülü kapı
			Par(Cube, FVector(-0.75f, s * 0.915f, 1.02f), FVector(2.9f, 0.01f, 0.14f), FRotator::ZeroRotator, Serit);  // saha şeridi
			Par(Cube, FVector(2.22f, s * 0.62f, 1.02f), FVector(0.06f, 0.36f, 0.17f), FRotator::ZeroRotator, Far);
			Par(Cube, FVector(-2.2f, s * 0.84f, 1.15f), FVector(0.05f, 0.1f, 0.44f), FRotator::ZeroRotator, Stop);
			Par(Cube, FVector(-0.7f, s * 0.55f, 1.98f), FVector(2.6f, 0.05f, 0.05f), FRotator::ZeroRotator, Krom);    // merdiven
			Par(Cube, FVector(-0.75f, s * 0.918f, 1.35f), FVector(1.3f, 0.008f, 0.24f), FRotator::ZeroRotator, G->LevhaZemin(FLinearColor(0.9f, 0.9f, 0.88f)));
			UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(this); LevhaYazisi(Tx);
			Tx->SetupAttachment(Govde); Tx->RegisterComponent();
			Tx->SetRelativeLocation(FVector(-75.f, s * 92.5f, 135.f)); Tx->SetRelativeRotation(FRotator(0, s > 0 ? 90.f : -90.f, 0));
			Tx->SetText(FText::FromString(TEXT("SAHA SERVİS"))); Tx->SetHorizontalAlignment(EHTA_Center); Tx->SetVerticalAlignment(EVRTA_TextCenter);
			Tx->SetWorldSize(17.f); Tx->SetTextRenderColor(FColor::Black);
		}
		for (float Rx : { -1.5f, -1.0f, -0.5f, 0.f, 0.5f }) Par(Cube, FVector(Rx - 0.2f, 0, 1.98f), FVector(0.05f, 1.1f, 0.04f), FRotator::ZeroRotator, Krom);
		for (int32 s = -1; s <= 1; s += 2) { Teker(1.48f, s * 0.8f, 0.66f, 0.22f, false); Teker(-1.42f, s * 0.8f, 0.66f, 0.22f, false); }
	}
	else if (Model == 11)   // kanat tırı çekicisi (Kervan Yolu'nun kırmızı çekicisi birebir): kabin, rüzgâr kırıcı, beşinci teker
	{
		Boy = 7.6f; Genis = 2.5f;
		// Klasik'in Blender çekicisi (kervan-yolu araclar/tir/tir.py → tir.glb; Tools/Art/Araba/tir_cekici.glb tek örgüye birleştirildi).
		// Model three.js çatısında: ön −z; Klasik buildTruck ile aynı ölçü, beşinci teker yerinde. UE: X = −z − 1,5, Y = x, Z = y.
		// glTF'den gelen örgüde ön −Y (trafik araçları gibi), GercekYaw ile +X'e döner; örgü sınırı three z −5,665…2,5 → UE X −4,0…4,165.
		// Model yoksa (içerik henüz üretilmediyse) eski kutu çekici kurulur.
		UStaticMesh* TirM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gen/Araba/SM_tir_cekici.SM_tir_cekici"));
		if (TirM)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetStaticMesh(TirM);
			C->bDisallowNanite = true;   // ön ve yan camlar yarı saydam: Nanite yalnız opak/maskeli malzeme çizer
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetupAttachment(Govde);
			const FBoxSphereBounds B = TirM->GetBounds();
			const FRotator R(0, GercekYaw, 0);
			const FVector O = R.RotateVector(FVector(B.Origin.X, B.Origin.Y, 0.f));
			C->SetRelativeRotation(R);
			C->SetRelativeLocation(FVector(8.25f - O.X, -O.Y, -(B.Origin.Z - B.BoxExtent.Z)));
			C->RegisterComponent();
			UE_LOG(LogTemp, Warning, TEXT("KERVAN cekici: Blender modeli (yari %s)"), *B.BoxExtent.ToString());
		}
		else
		{
		// Kervan Yolu (three.js) koordinatı: x sağ, y yukarı, z geri → UE: (−z − 1.5, x, y)
		auto K = [&](float W, float Hh, float D, float X, float Y, float Zt, UMaterialInterface* Mt, FRotator Rr = FRotator::ZeroRotator) { return Par(Cube, FVector(-Zt - 1.5f, X, Y), FVector(D, W, Hh), Rr, Mt); };
		auto RB = [&](float W, float Hh, float D, float Rr, float X, float Y, float Zt, UMaterialInterface* Mt) { Yuvarlak(FVector(-Zt - 1.5f, X, Y), FVector(D, W, Hh), Rr, Mt); };
		UMaterialInterface* Kasa = G->Mat(FLinearColor(0.06f, 0.06f, 0.065f), 0, 0.6f);
		UMaterialInterface* Ak = G->Mat(FLinearColor(0.92f, 0.92f, 0.9f), 0, 0.4f);
		UMaterialInterface* Sari = G->Mat(FLinearColor(0.95f, 0.7f, 0.2f), 0, 0.4f);
		K(2.0f, 0.36f, 7.6f, 0, 1.02f, -1.5f, Kasa);                       // şasi
		RB(2.5f, 2.45f, 2.35f, 0.22f, 0, 2.62f, -4.15f, Bo);               // kabin
		RB(2.46f, 0.78f, 1.95f, 0.2f, 0, 4.18f, -3.92f, Bo);               // yüksek tavan
		K(2.3f, 0.55f, 1.5f, 0, 4.72f, -3.6f, Bo, FRotator(-10.f, 0, 0));    // rüzgâr kırıcı
		K(2.52f, 0.16f, 2.37f, 0, 2.05f, -4.15f, Ak);                      // kuşak
		K(2.52f, 0.08f, 2.37f, 0, 1.92f, -4.15f, Sari);
		K(2.38f, 1.05f, 0.06f, 0, 3.28f, -5.33f, Cam, FRotator(5.f, 0, 0)); // ön cam
		K(1.75f, 0.95f, 0.06f, 0, 2.02f, -5.33f, Siyah);                   // ızgara
		for (float Yy = 1.7f; Yy < 2.45f; Yy += 0.16f) K(1.7f, 0.04f, 0.07f, 0, Yy, -5.35f, Krom);
		K(2.56f, 0.42f, 0.36f, 0, 1.12f, -5.36f, Siyah);                   // tampon
		K(1.9f, 0.08f, 0.14f, 0, 4.52f, -4.94f, Krom);                     // tavan lambası çubuğu
		for (int32 k = 0; k < 4; ++k) K(0.32f, 0.16f, 0.12f, -0.66f + k * 0.44f, 4.62f, -4.95f, k % 3 ? Far : G->Mat(FLinearColor(1.f, 0.55f, 0.05f), 1, 0.4f, 6.f));
		K(2.3f, 0.12f, 0.42f, 0, 3.92f, -5.2f, Siyah, FRotator(-28.f, 0, 0));   // güneşlik
		for (int32 s = -1; s <= 1; s += 2)
		{
			K(0.06f, 0.85f, 1.1f, s * 1.26f, 3.22f, -4.55f, Cam);           // yan camlar
			K(0.52f, 0.2f, 0.06f, s * 0.88f, 1.32f, -5.38f, Far);           // farlar
			K(0.06f, 0.08f, 0.5f, s * 1.28f, 1.6f, -4.6f, Krom);            // basamak
			K(0.3f, 0.05f, 0.5f, s * 1.32f, 1.35f, -4.6f, Siyah);
			K(0.3f, 0.05f, 0.5f, s * 1.32f, 0.95f, -4.6f, Siyah);
			K(0.04f, 1.7f, 0.06f, s * 1.27f, 2.9f, -3.0f, Krom);            // tutamak
			K(0.12f, 0.55f, 0.08f, s * 1.42f, 3.4f, -5.0f, Siyah);          // ayna
			Par(Cyl, FVector(-(-2.0f) - 1.5f, s * 0.95f, 1.0f), FVector(0.62f, 0.62f, 1.3f), FRotator(90.f, 0, 0), Krom);   // yakıt deposu
			K(0.04f, 0.5f, 0.42f, s * 1.05f, 0.75f, 2.1f, Siyah);           // çamurluk lastiği
			UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(this); G->IsikliYazi(Tx);
			Tx->SetupAttachment(Govde); Tx->RegisterComponent();
			Tx->SetRelativeLocation(FVector((4.1f - 1.5f) * 100.f, s * 126.6f, 275.f)); Tx->SetRelativeRotation(FRotator(0, s > 0 ? 90.f : -90.f, 0));
			Tx->SetText(FText::FromString(TEXT("KERVAN YOLU\nMr. Anduv! · 1923"))); Tx->SetHorizontalAlignment(EHTA_Center); Tx->SetVerticalAlignment(EVRTA_TextCenter);
			Tx->SetWorldSize(28.f);
		}
		Par(Cyl, FVector(-(-3.0f) - 1.5f + 0.1f, -1.0f, 3.6f), FVector(0.18f, 0.18f, 2.0f), FRotator::ZeroRotator, Krom);   // egzoz bacası
		Par(Cyl, FVector(-1.5f, 0, 1.3f), FVector(1.4f, 1.4f, 0.1f), FRotator::ZeroRotator, Kasa);   // beşinci teker
		for (int32 s = -1; s <= 1; s += 2)
		{
			Teker(2.75f, s * 0.95f, 1.04f, 0.32f, false);
			for (float Ax : { -1.7f, -3.0f }) { Teker(Ax, s * 0.82f, 1.04f, 0.3f, false); Teker(Ax, s * 1.12f, 1.04f, 0.3f, false); }
		}
		}
	}
	else if (Model == 12)   // uzayan kanat dorsesi + 70 m kanat (Kervan Yolu: güverte 13,2 m, omurga, döner arka boji 56,5 m'de, uç çerçevesi)
	{
		Boy = 13.2f; Genis = 2.55f;
		auto K = [&](float W, float Hh, float D, float X, float Y, float Zt, UMaterialInterface* Mt, FRotator Rr = FRotator::ZeroRotator) { return Par(Cube, FVector(-Zt, X, Y), FVector(D, W, Hh), Rr, Mt); };
		UMaterialInterface* Dm = G->Mat(FLinearColor(0.17f, 0.24f, 0.32f), 0, 0.5f);
		UMaterialInterface* Kasa = G->Mat(FLinearColor(0.06f, 0.06f, 0.065f), 0, 0.6f);
		UMaterialInterface* Amber = G->Mat(FLinearColor(1.f, 0.55f, 0.05f), 1, 0.4f, 4.f);
		UMaterialInterface* Cerceve = G->Mat(FLinearColor(0.85f, 0.62f, 0.12f), 0, 0.5f);
		const float BojiZ = 56.5f;
		K(2.55f, 0.3f, 13.2f, 0, 1.48f, 5.7f, Dm);                             // ön güverte
		for (int32 s = -1; s <= 1; s += 2) K(0.12f, 0.42f, 13.2f, s * 1.22f, 1.2f, 5.7f, Kasa);
		K(2.5f, 1.4f, 0.14f, 0, 2.3f, -0.85f, Dm);                             // alın tahtası
		for (int32 s = -1; s <= 1; s += 2) { K(0.14f, 1.0f, 0.14f, s * 0.9f, 0.72f, 2.2f, Kasa); K(0.4f, 0.08f, 0.4f, s * 0.9f, 0.22f, 2.2f, Kasa); }
		Omurga = K(0.9f, 0.42f, 47.f, 0, 1.25f, 35.8f, Kasa);                 // teleskopik omurga (Klasik spine; boyunu KanatAyar verir)
		for (float Zt = 0.f; Zt < 13.f; Zt += 1.1f) for (int32 s = -1; s <= 1; s += 2) K(0.06f, 0.06f, 0.06f, s * 1.28f, 1.4f, Zt, Amber);
		// kök çerçevesi ve kanat, Klasik kanat grubunun kökeninde (0, 3,75, −0,2) döner: lifter kanadı buradan kaldırır
		KanatKok = NewObject<USceneComponent>(this);
		KanatKok->SetupAttachment(Govde); KanatKok->RegisterComponent();
		const FVector Ko(0.2f, 0, 3.75f); KanatKok->SetRelativeLocation(Ko * 100.f);
		ParKok = KanatKok;
		for (int32 s = -1; s <= 1; s += 2) Par(Cube, FVector(-1.0f, s * 1.5f, 2.6f) - Ko, FVector(0.22f, 0.22f, 2.4f), FRotator::ZeroRotator, Cerceve);
		Par(Cube, FVector(-1.0f, 0, 3.8f) - Ko, FVector(0.8f, 3.2f, 0.24f), FRotator::ZeroRotator, Cerceve);
		// döner arka boji (ayrı bileşen: dorse açısına göre döner)
		Boji = NewObject<USceneComponent>(this);
		Boji->SetupAttachment(Govde); Boji->RegisterComponent();
		Boji->SetRelativeLocation(FVector(-BojiZ * 100.f, 0, 0));
		ParKok = Boji;
		K(2.55f, 0.3f, 4.6f, 0, 1.48f, 0, Dm);
		for (int32 s = -1; s <= 1; s += 2) K(0.7f, 0.08f, 4.2f, s * 1.0f, 1.12f, 0, Kasa);
		K(2.5f, 0.25f, 0.16f, 0, 0.95f, 1.86f, Kasa);
		for (int32 s = -1; s <= 1; s += 2) { K(0.36f, 0.16f, 0.06f, s * 0.95f, 0.95f, 1.95f, Stop); K(0.14f, 0.14f, 0.06f, s * 0.62f, 0.95f, 1.95f, Amber); }
		UcCerceve = NewObject<USceneComponent>(this); UcCerceve->SetupAttachment(Boji); UcCerceve->RegisterComponent(); ParKok = UcCerceve;   // kanat kalkınca gizlenir
		for (int32 s = -1; s <= 1; s += 2) for (float Zt : { -0.55f, 0.55f }) K(0.22f, 4.9f, 0.22f, s * 1.2f, 4.05f, Zt, Cerceve);   // uç çerçevesi
		K(2.62f, 0.24f, 1.32f, 0, 6.45f, 0, Cerceve);
		K(2.4f, 0.5f, 1.2f, 0, 1.85f, 0, G->Mat(FLinearColor(0.45f, 0.32f, 0.2f), 5, 0.8f));
		ParKok = Boji;
		{
			UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(this); LevhaYazisi(Tx);
			Tx->SetupAttachment(Boji); Tx->RegisterComponent();
			Tx->SetRelativeLocation(FVector(-205.f, 0, 215.f)); Tx->SetRelativeRotation(FRotator(0, 180.f, 0));
			Tx->SetText(FText::FromString(TEXT("UZUN ARAÇ"))); Tx->SetHorizontalAlignment(EHTA_Center); Tx->SetVerticalAlignment(EVRTA_TextCenter);
			Tx->SetWorldSize(40.f); Tx->SetTextRenderColor(FColor::Black);
			K(2.2f, 0.55f, 0.04f, 0, 2.15f, 2.0f, G->LevhaZemin(FLinearColor(1.f, 0.75f, 0.08f)));
		}
		for (float Zt : { -1.3f, 0.f, 1.3f }) for (int32 s = -1; s <= 1; s += 2) Teker(-Zt, s * 1.0f, 1.0f, 0.6f, false);   // bojiye göre
		ParKok = KanatKok;
		// kanat: 70 m, kökte Ø3 m silindir, en geniş veter 4,2 m (14 m'de), uca doğru incelir; uçta kırmızı-beyaz bantlar (havacılık)
		UMaterialInterface* Kn = G->Mat(FLinearColor(0.9f, 0.91f, 0.9f), 0, 0.3f);
		UMaterialInterface* Kr = G->Mat(FLinearColor(0.75f, 0.06f, 0.05f), 0, 0.35f);
		const float L = 70.f, Z0 = 3.6f, Z1 = 5.9f;
		auto Yk = [&](float S) { return Z0 + (Z1 - Z0) * FMath::Clamp(S / BojiZ, 0.f, 1.3f); };
		Par(Cyl, FVector(-1.6f, 0, Yk(1.6f)) - Ko, FVector(3.0f, 3.0f, 3.6f), FRotator(90.f, 0, 0), Kn);
		const float Eg = FMath::RadiansToDegrees(FMath::Atan((Z1 - Z0) / BojiZ));
		for (int32 k = 0; k < 14; ++k)
		{
			const float S0 = 3.4f + k * (L - 3.4f) / 14.f, S1 = S0 + (L - 3.4f) / 14.f, Sm = (S0 + S1) * 0.5f;
			const float U = (Sm - 3.4f) / (L - 3.4f);
			const float Veter = U < 0.16f ? FMath::Lerp(3.0f, 4.2f, U / 0.16f) : FMath::Lerp(4.2f, 0.55f, (U - 0.16f) / 0.84f);
			const float Kal = U < 0.16f ? FMath::Lerp(2.8f, 1.6f, U / 0.16f) : FMath::Lerp(1.6f, 0.14f, (U - 0.16f) / 0.84f);
			const bool bUc = Sm > L - 6.f;
			Par(Cube, FVector(-Sm, 0, Yk(Sm)) - Ko, FVector(S1 - S0 + 0.02f, Kal, Veter), FRotator(-Eg, 0, 0), bUc ? (k % 2 ? Kn : Kr) : Kn);
		}
		// kayış ve kırmızı uç bantları (son 6 m) ayrıca
		Par(Cube, FVector(-(L - 1.5f), 0, Yk(L - 1.5f)) - Ko, FVector(1.2f, 0.16f, 0.62f), FRotator(-Eg, 0, 0), Kr);
		Par(Cube, FVector(-(L - 4.5f), 0, Yk(L - 4.5f)) - Ko, FVector(1.2f, 0.2f, 0.8f), FRotator(-Eg, 0, 0), Kr);
		ParKok = nullptr;
	}
	else if (Model == 13 || Model == 14)   // 14: aynı dorse, kule için 11 m uzamış (Klasik trailerExt, kul ? 11) + kule segmenti. 13: kasa dorsesi (Klasik buildTrailer, uzamamış: ext 0, arka boji 10,5 m'de) + üç kasa (Klasik buildCrate, slots 2,4 / 6,0 / 9,6 m)
	{
		Boy = 13.2f; Genis = 2.55f;
		auto K = [&](float W, float Hh, float D, float X, float Y, float Zt, UMaterialInterface* Mt, FRotator Rr = FRotator::ZeroRotator) { return Par(Cube, FVector(-Zt, X, Y), FVector(D, W, Hh), Rr, Mt); };
		UMaterialInterface* Dm = G->Mat(FLinearColor::FromSRGBColor(FColor(0x2b, 0x3d, 0x52)), 0, 0.5f);
		UMaterialInterface* Kasa = G->Mat(FLinearColor(0.06f, 0.06f, 0.065f), 0, 0.6f);
		UMaterialInterface* Amber = G->Mat(FLinearColor(1.f, 0.55f, 0.05f), 1, 0.4f, 4.f);
		UMaterialInterface* Tahta = G->Mat(FLinearColor::FromSRGBColor(FColor(0x8a, 0x62, 0x36)), 5, 0.85f);
		UMaterialInterface* Kayis = G->Mat(FLinearColor::FromSRGBColor(FColor(0xe0, 0xa2, 0x1a)), 0, 0.7f);
		// Klasik'in Blender dorsesi (kervan-yolu araclar/dorse/dorse.py → dorse.glb; Tools/Art/Araba/dorse_on, dorse_arka, dorse_teker):
		// çelik kirişler, kenar profili, alın kafesi, destek ayakları, tanklar; arka bojide dingiller, körükler, çamurluk, alt koruma; her tekere teker.
		// Klasik dorse-model.js gibi: ahşap güverte, yansıtıcılar, lambalar, levha ve yük oyunda kalır, çelik kutular gizlenir. Model yoksa eski kutular.
		UStaticMesh* DOn = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gen/Araba/SM_dorse_on.SM_dorse_on"));
		UStaticMesh* DAr = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gen/Araba/SM_dorse_arka.SM_dorse_arka"));
		UStaticMesh* DTk = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gen/Araba/SM_dorse_teker.SM_dorse_teker"));
		const bool bMdl = DOn && DAr && DTk;
		// glTF örgüsü: ön −Y, GercekYaw ile +X'e döner; kutunun merkezi Klasik çatısındaki yerine (UE m: −z, x, y) oturtulur
		auto Glb = [&](UStaticMesh* M, USceneComponent* P, FVector MerkezM, float EkYaw)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetStaticMesh(M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetupAttachment(P);
			const FRotator Rr(0, GercekYaw + EkYaw, 0);
			C->SetRelativeRotation(Rr);
			C->SetRelativeLocation(MerkezM * 100.f - Rr.RotateVector(M->GetBounds().Origin));
			C->RegisterComponent();
		};
		if (bMdl) { Glb(DOn, Govde, FVector(-5.695f, 0, 1.657f), 0); UE_LOG(LogTemp, Warning, TEXT("KERVAN dorse: Blender modeli")); }
		if (bMdl) K(2.5f, 0.06f, 13.2f, 0, 1.6f, 5.7f, Tahta);                  // ahşap güverte (çelik modelde)
		else
		{
		K(2.55f, 0.3f, 13.2f, 0, 1.48f, 5.7f, Dm);                             // güverte
		for (int32 s = -1; s <= 1; s += 2) K(0.12f, 0.42f, 13.2f, s * 1.22f, 1.2f, 5.7f, Kasa);
		K(2.5f, 1.4f, 0.14f, 0, 2.3f, -0.85f, Dm);                             // alın tahtası
		for (int32 x = -1; x <= 1; ++x) K(0.08f, 1.4f, 0.16f, x * 0.8f, 2.3f, -0.85f, Kasa);
		for (int32 s = -1; s <= 1; s += 2) { K(0.14f, 1.0f, 0.14f, s * 0.9f, 0.72f, 2.2f, Kasa); K(0.4f, 0.08f, 0.4f, s * 0.9f, 0.22f, 2.2f, Kasa); }
		}
		for (float Zt = 0.f; Zt < 13.f; Zt += 1.1f) for (int32 s = -1; s <= 1; s += 2) K(0.06f, 0.06f, 0.06f, s * 1.28f, 1.4f, Zt, Amber);
		Boji = NewObject<USceneComponent>(this);
		Boji->SetupAttachment(Govde); Boji->RegisterComponent();
		Boji->SetRelativeLocation(FVector(-10.5f * 100.f, 0, 0));
		if (Model == 14) { Omurga = K(0.9f, 0.42f, 12.f, 0, 1.25f, 18.3f, Kasa); KanatAyar(0.f, 11.f); }   // teleskopik omurga (Klasik spine)
		ParKok = Boji;
		if (Model == 14) K(2.3f, 0.06f, 4.4f, 0, 1.6f, 0, Tahta);              // boji üstü ahşap (uzamamış dorsede güvertenin altında kalır)
		if (bMdl) Glb(DAr, Boji, FVector(0, 0, 0.976f), 0);
		else
		{
		K(2.55f, 0.3f, 4.6f, 0, 1.48f, 0, Dm);
		for (int32 s = -1; s <= 1; s += 2) K(0.7f, 0.08f, 4.2f, s * 1.0f, 1.12f, 0, Kasa);
		K(2.5f, 0.25f, 0.16f, 0, 0.95f, 1.86f, Kasa);
		}
		for (int32 s = -1; s <= 1; s += 2) { K(0.36f, 0.16f, 0.06f, s * 0.95f, 0.95f, 1.95f, Stop); K(0.14f, 0.14f, 0.06f, s * 0.62f, 0.95f, 1.95f, Amber); }
		{
			UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(this); LevhaYazisi(Tx);
			Tx->SetupAttachment(Boji); Tx->RegisterComponent();
			Tx->SetRelativeLocation(FVector(-205.f, 0, 215.f)); Tx->SetRelativeRotation(FRotator(0, 180.f, 0));
			Tx->SetText(FText::FromString(TEXT("UZUN ARAÇ"))); Tx->SetHorizontalAlignment(EHTA_Center); Tx->SetVerticalAlignment(EVRTA_TextCenter);
			Tx->SetWorldSize(40.f); Tx->SetTextRenderColor(FColor::Black);
			K(2.2f, 0.55f, 0.04f, 0, 2.15f, 2.0f, G->LevhaZemin(FLinearColor(1.f, 0.75f, 0.08f)));
		}
		for (float Zt : { -1.3f, 0.f, 1.3f }) for (int32 s = -1; s <= 1; s += 2)
			if (bMdl) Glb(DTk, Boji, FVector(-Zt, s * 1.03f, 0.5f), s > 0 ? 0.f : 180.f);   // Klasik wheel(.5, .6, s·1,0, .5, z); sol yanda jant dışa
			else Teker(-Zt, s * 1.0f, 1.0f, 0.6f, false);
		ParKok = nullptr;
		// kasalar kendi kökünde: sahada vinç hepsini birden kaldırır (KvIndir)
		KasaKok = NewObject<USceneComponent>(this); KasaKok->SetupAttachment(Govde); KasaKok->RegisterComponent(); ParKok = KasaKok;
		if (Model == 14)
		{
			// kule segmenti (Klasik CARGO.kule; Tools/Art/Araba/kaynak/kule.py): üç parçanın ortak başlangıcı segmentin ortası (0, 3,93, 10,6)
			auto Yukle = [&](const TCHAR* Ad) -> UStaticMeshComponent*
			{
				UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Gen/Araba/SM_%s.SM_%s"), Ad, Ad));
				if (!M) { UE_LOG(LogTemp, Warning, TEXT("KERVAN kule: %s yok"), Ad); return nullptr; }
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
				C->SetStaticMesh(M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(KasaKok);
				C->SetRelativeRotation(FRotator(0, GercekYaw, 0)); C->SetRelativeLocation(FVector(-1060.f, 0, 393.f)); C->RegisterComponent();
				return C;
			};
			KuleSeg = Yukle(TEXT("kule_segment")); 
			if (!KuleSeg) Par(Cyl, FVector(-10.6f, 0, 3.93f), FVector(4.4f, 4.4f, 22.f), FRotator(90.f, 0, 0), G->Mat(FLinearColor(0.9f, 0.91f, 0.9f), 0, 0.3f));
			UStaticMeshComponent* Eyer = Yukle(TEXT("kule_eyer"));
			if (UStaticMeshComponent* C = Yukle(TEXT("kule_kayis"))) Spanzet.Add(C);
			// üretici levhası (Klasik logo(kule, 3, .75, ±2,27)): renkli zemin, altta beyaz çizgi, beyaz yazı
			for (int32 b = -1; b <= 1; b += 2)
			{
				KasaBant.Add(Par(Cube, FVector(-10.6f, b * 2.31f, 3.93f), FVector(3.f, 0.012f, 0.75f), FRotator::ZeroRotator, G->Mat(FLinearColor::FromSRGBColor(FColor(0x1d, 0x3e, 0x7a)), 0, 0.6f)));
				Par(Cube, FVector(-10.6f, b * 2.316f, 3.7f), FVector(3.f, 0.012f, 0.035f), FRotator::ZeroRotator, G->Mat(FLinearColor(0.9f, 0.9f, 0.9f), 0, 0.6f));
				UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(this); G->IsikliYazi(Tx);
				Tx->SetupAttachment(KasaKok); Tx->RegisterComponent();
				Tx->SetRelativeLocation(FVector(-1060.f, b * 233.f, 402.f)); Tx->SetRelativeRotation(FRotator(0, b * 90.f, 0));
				Tx->SetHorizontalAlignment(EHTA_Center); Tx->SetVerticalAlignment(EVRTA_TextCenter); Tx->SetWorldSize(38.f);
				KasaYazi.Add(Tx);
			}
			// levhalar segmentle birlikte kalkar
			if (KuleSeg) { TArray<USceneComponent*> Cc; KasaKok->GetChildrenComponents(false, Cc); for (USceneComponent* C : Cc) if (C && C != KuleSeg && !Spanzet.Contains(C) && C != Eyer) C->AttachToComponent(KuleSeg, FAttachmentTransformRules::KeepWorldTransform); }
			ParKok = nullptr; SpanzetGoster(false);
			return;
		}
		// kasalar: gerçek ahşap sandık modeli (Poly Haven wooden_crate_01, CC0) Klasik ölçüsünde (1,55 × 1,75 × 1,3 m), palet üstünde
		UStaticMesh* Sandik = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gen/Doga/SM_wooden_crate_01.SM_wooden_crate_01"));
		UMaterialInterface* Kagit = G->LevhaZemin(FLinearColor::FromSRGBColor(FColor(0xe9, 0xdc, 0xbf)));
		UMaterialInterface* Koyu = G->Mat(FLinearColor::FromSRGBColor(FColor(0x1d, 0x1a, 0x16)), 0, 0.8f);
		const float Dk = 1.63f;   // güverte üstü (Klasik slot y)
		for (int32 i = 0; i < 3; ++i)
		{
			const float Zs = 2.4f + i * 3.6f;
			K(1.7f, 0.16f, 1.9f, 0, Dk + 0.08f, Zs, Tahta);                                                   // palet
			for (float x : { -0.65f, 0.f, 0.65f }) K(0.14f, 0.14f, 1.9f, x, Dk + 0.07f, Zs, G->Mat(FLinearColor::FromSRGBColor(FColor(0x6e, 0x4b, 0x28)), 5, 0.9f));
			bool bGercek = false;
			if (Sandik)
			{
				const FBox B = Sandik->GetBoundingBox(); const FVector E = B.GetSize();
				if (E.X > 1.f && E.Y > 1.f && E.Z > 1.f)
				{
					UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
					C->SetStaticMesh(Sandik); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					C->SetupAttachment(KasaKok); C->RegisterComponent();
					const FVector Sc(175.f / E.X, 155.f / E.Y, 130.f / E.Z);
					C->SetRelativeScale3D(Sc);
					C->SetRelativeLocation(FVector(-Zs * 100.f, 0, (Dk + 0.16f) * 100.f) - B.GetCenter() * Sc + FVector(0, 0, (B.GetCenter().Z - B.Min.Z) * Sc.Z));
					bGercek = true;
				}
			}
			if (!bGercek) K(1.55f, 1.3f, 1.75f, 0, Dk + 0.81f, Zs, Tahta);
			// iki yanda etiket (Klasik crateDraw): üretici şeridi, yük adı, ↑ ↑, KIRILACAK EŞYA
			for (int32 s = -1; s <= 1; s += 2)
			{
				const float Yy = s * 0.79f, Zc = Dk + 0.16f + 0.65f;
				Par(Cube, FVector(-Zs, Yy, Zc), FVector(1.25f, 0.012f, 0.62f), FRotator::ZeroRotator, Kagit);
				KasaBant.Add(Par(Cube, FVector(-Zs, Yy + s * 0.004f, Zc + 0.23f), FVector(1.25f, 0.012f, 0.16f), FRotator::ZeroRotator, G->Mat(FLinearColor::FromSRGBColor(FColor(0x1d, 0x3e, 0x7a)), 0, 0.6f)));
				for (float Ax : { -0.16f, 0.16f })   // ↑ ↑ (bu tarafın ok işareti; yazı tipinde ok yok)
				{
					Par(Cube, FVector(-Zs + Ax, Yy + s * 0.01f, Zc - 0.1f), FVector(0.025f, 0.008f, 0.12f), FRotator::ZeroRotator, Koyu);
					for (int32 q = -1; q <= 1; q += 2) Par(Cube, FVector(-Zs + Ax + q * 0.025f, Yy + s * 0.01f, Zc - 0.03f), FVector(0.022f, 0.008f, 0.075f), FRotator(q * 40.f, 0, 0), Koyu);
				}
				auto Yazi = [&](float Z, float Boyut, FColor Renk)
				{
					UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(this); if (Renk == FColor::White) G->IsikliYazi(Tx); else { LevhaYazisi(Tx); Tx->SetTextRenderColor(Renk); }
					Tx->SetupAttachment(KasaKok); Tx->RegisterComponent();
					Tx->SetRelativeLocation(FVector(-Zs * 100.f, (Yy + s * 0.012f) * 100.f, Z * 100.f));
					Tx->SetRelativeRotation(FRotator(0, s * 90.f, 0));
					Tx->SetHorizontalAlignment(EHTA_Center); Tx->SetVerticalAlignment(EVRTA_TextCenter);
					Tx->SetWorldSize(Boyut);
					KasaYazi.Add(Tx);
				};
				Yazi(Zc + 0.23f, 11.f, FColor::White);           // üretici
				Yazi(Zc + 0.07f, 13.f, FColor::Black);      // yük adı
				Yazi(Zc - 0.23f, 8.f, FColor(7, 0, 0));      // KIRILACAK EŞYA
			}
			// spanzet (Klasik world.straps): kasanın önünde ve arkasında birer kayış, üstten ve iki yandan güverteye
			for (float dz : { -0.45f, 0.45f })
			{
				Spanzet.Add(K(2.62f, 0.05f, 0.09f, 0, Dk + 1.42f, Zs + dz, Kayis));
				for (int32 s = -1; s <= 1; s += 2) Spanzet.Add(K(0.05f, 1.42f, 0.09f, s * 1.31f, Dk + 0.71f, Zs + dz, Kayis));
			}
		}
		ParKok = nullptr;
		SpanzetGoster(false);
	}
	else   // T1 tramvayı: beş bölmeli, beyaz gövde, mavi-kırmızı şerit
	{
		Boy = 30.f; Genis = 2.65f;
		for (int32 k = 0; k < 5; ++k)
		{
			const float X = -12.f + k * 6.f;
			Par(Cube, FVector(X, 0, 1.9f), FVector(5.8f, 2.65f, 3.f), FRotator::ZeroRotator, Beyaz);
			for (int32 s = -1; s <= 1; s += 2)
			{
				Par(Cube, FVector(X, s * 1.33f, 2.3f), FVector(5.f, 0.02f, 1.3f), FRotator::ZeroRotator, Cam);
				Par(Cube, FVector(X, s * 1.335f, 1.2f), FVector(5.8f, 0.02f, 0.25f), FRotator::ZeroRotator, G->Mat(FLinearColor(0.05f, 0.2f, 0.65f), 0, 0.3f, 0.f));
			}
		}
		Par(Cube, FVector(0, 0, 3.55f), FVector(1.5f, 1.f, 0.3f), FRotator::ZeroRotator, Siyah);   // pantograf tabanı
		Par(Cube, FVector(0, 0, 4.4f), FVector(1.6f, 0.06f, 0.06f), FRotator(0, 0, 0), Siyah);
	}
	const bool bYuksek = Model == 3 || Model == 9 || Model == 10;
	if (Model <= 5 || Model == 9 || Model == 10)
	{
		// ayrıntı: çamurluk kavisi gölgesi, yan aynalar, kapı çizgisi ve kolları, marşpiyel, egzoz
		const float Yy = Genis * 0.5f;
		for (const FVector& Tk : Tekerler)
		{
			const float Sg = Tk.Y > 0.f ? 1.f : -1.f;
			Par(Cyl, FVector(Tk.X, Sg * (Yy + 0.006f), Tk.Z * 0.52f), FVector(Tk.Z * 1.22f, Tk.Z * 1.22f, 0.012f), FRotator(0, 0, 90.f), Siyah);
		}
		for (int32 s = -1; s <= 1; s += 2)
		{
			const float Ax = Model == 10 ? 1.28f : (bYuksek ? 0.85f : 0.62f), Az = Model == 10 ? 1.4f : (bYuksek ? 1.28f : 1.0f);
			Par(Cube, FVector(Ax, s * (Yy + 0.09f), Az), FVector(0.1f, 0.18f, 0.1f), FRotator::ZeroRotator, Bo);          // ayna kabı
			Par(Cube, FVector(Ax - 0.051f, s * (Yy + 0.1f), Az), FVector(0.01f, 0.14f, 0.07f), FRotator::ZeroRotator, Krom); // ayna camı
			Par(Cube, FVector(Ax + 0.05f, s * (Yy + 0.03f), Az - 0.04f), FVector(0.06f, 0.06f, 0.03f), FRotator::ZeroRotator, Siyah);
			for (float Dx : { 0.55f, -0.55f }) Par(Cube, FVector(Dx, s * (Yy + 0.004f), (bYuksek ? 0.85f : 0.68f)), FVector(0.012f, 0.008f, bYuksek ? 0.62f : 0.46f), FRotator::ZeroRotator, Siyah);   // kapı çizgisi
			for (float Dx : { 0.25f, -0.85f }) Par(Cube, FVector(Dx, s * (Yy + 0.012f), (bYuksek ? 1.02f : 0.8f)), FVector(0.14f, 0.02f, 0.03f), FRotator::ZeroRotator, Krom);   // kapı kolu
			Par(Cube, FVector(0, s * (Yy + 0.005f), bYuksek ? 0.45f : 0.38f), FVector(Boy * 0.5f, 0.03f, 0.07f), FRotator::ZeroRotator, Siyah);   // marşpiyel
		}
		if (Model != 3 && Model != 10) Par(Cyl, FVector(-Boy * 0.5f + 0.05f, 0.48f, 0.32f), FVector(0.07f, 0.07f, 0.3f), FRotator(90.f, 0, 0), Krom);   // egzoz
	}
	if (bDetay) FarKur();
	if (!Plaka.IsEmpty() && (Model <= 5 || Model == 9 || Model == 10))
	{
		UMaterialInterface* PlM = G->LevhaZemin(FLinearColor(0.9f, 0.9f, 0.88f));
		const float Xa = Boy * 0.5f + 0.02f;
		Par(Cube, FVector(-Xa, 0, 0.62f), FVector(0.02f, 0.52f, 0.12f), FRotator::ZeroRotator, PlM);
		Par(Cube, FVector(-Xa - 0.005f, -0.22f, 0.62f), FVector(0.02f, 0.05f, 0.1f), FRotator::ZeroRotator, G->Mat(FLinearColor(0.05f, 0.15f, 0.6f), 0, 0.5f, 0.f));
		UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(this); LevhaYazisi(Tx);
		Tx->SetupAttachment(Govde); Tx->RegisterComponent();
		Tx->SetRelativeLocation(FVector(-Xa * 100.f - 1.5f, 0, 62.f)); Tx->SetRelativeRotation(FRotator(0, 180.f, 0));
		Tx->SetText(FText::FromString(Plaka)); Tx->SetHorizontalAlignment(EHTA_Center); Tx->SetVerticalAlignment(EVRTA_TextCenter);
		Tx->SetWorldSize(8.f); Tx->SetTextRenderColor(FColor::Black);
	}
}

void ATurArac::FarKur()
{
	if (FarL) return;
	FarL = NewObject<USpotLightComponent>(this);
	FarL->SetMobility(EComponentMobility::Movable);
	FarL->SetupAttachment(Govde);
	FarL->SetIntensityUnits(ELightUnits::Lumens);
	FarL->SetIntensity(45000.f);   // gece; gün batımı değeri FarAyar'da
	FarL->SetAttenuationRadius(6500.f);
	FarL->SetInnerConeAngle(14.f); FarL->SetOuterConeAngle(32.f);
	FarL->SetLightColor(FLinearColor(1.f, 0.94f, 0.82f));
	FarL->SetCastShadows(false);
	FarL->SetRelativeLocationAndRotation(FVector(Boy * 50.f + 10.f, 0.f, 70.f), FRotator(-6.f, 0.f, 0.f));
	FarL->SetVisibility(false);
	FarL->RegisterComponent();
}

// Far yalnız gün batımında ve gecede yanar. Gün batımında 45.000 lümen yolu bembeyaz yapıyordu (Issue #11): güneş alçakta da olsa zemin aydınlık.
void ATurArac::FarAyar(int32 Saat)
{
	for (UStaticMeshComponent* L : Lamba) if (L) L->SetVisibility(Saat != 0);
	if (!FarL) return;
	FarL->SetIntensity(Saat == 1 ? 1500.f : 45000.f);
	FarL->SetVisibility(Saat != 0);
}

void ATurArac::Isik(float T)
{
	if (!Kirmizi) return;
	if (T < 0.f) { Kirmizi->SetVisibility(false); Mavi->SetVisibility(false); return; }
	const int32 Ph = FMath::FloorToInt(T * 7.f) % 4;
	const bool bK = (Ph < 2) && (FMath::FloorToInt(T * 14.f) % 2 == 0);
	Kirmizi->SetVisibility(bK);
	Mavi->SetVisibility(!bK && (FMath::FloorToInt(T * 14.f) % 2 == 0));
}

// ================================================================ oyun
static const int32 GParkur[4][8] = {
	{ 0, 16, 11, 12, 20, 22, 0, -1 },        // Tarihi Yarımada: Eminönü → Sultanahmet → Kumkapı → Yenikapı → Aksaray → Unkapanı → Eminönü
	{ 7, 5, 2, 0, 9, 10, -1, -1 },           // Boğaz Kıyısı: Beşiktaş → Kabataş → Karaköy → Eminönü → Sarayburnu → Ahırkapı
	{ 2, 23, 22, 25, 18, 16, 8, 2 },         // Köprüden Köprüye
	{ 2, 29, 30, 27, 31, 32, 6, 26 },        // Taksim'e Tırmanış: Karaköy → Şişhane → Tepebaşı → Taksim → Harbiye → Maçka → Dolmabahçe → Ortaköy
};
static const int32 GParkurSay = 4;
static const TCHAR* GParkurTr[4] = { TEXT("Tarihi Yarımada"), TEXT("Boğaz Kıyısı"), TEXT("Köprüden Köprüye"), TEXT("Taksim'e Tırmanış") };
static const TCHAR* GParkurEn[4] = { TEXT("Historic Peninsula"), TEXT("Bosphorus Shore"), TEXT("Bridge to Bridge"), TEXT("Climb to Taksim") };
static const TCHAR* GRakipAd[3] = { TEXT("Kartal Kemal"), TEXT("Hızlı Hülya"), TEXT("Dolmuşçu Durmuş") };
static int32 ParkurUzun(int32 P) { int32 n = 0; while (n < 8 && GParkur[P][n] >= 0) ++n; return n; }

ATurOyun::ATurOyun()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr;
	HUDClass = ATurHUD::StaticClass();
	bDokunmatik = PLATFORM_IOS || PLATFORM_ANDROID;
}

FBox2D ATurOyun::DokunR(int32 K, float Wv, float Hv)
{
	const float S = FDireksiyon::Olcek(Hv, Wv);
	const float B = 230.f * S, M = 40.f * S, Al = FDireksiyon::AltBosluk(Hv, Wv, 40.f), Yy = Hv - B - Al, Ok = Hv - B - M;   // oklar: ana ekran çizgisinde yalnız alt kenar kalkar (üstlerinde ŞERİT/SABİT/LİMİT durur)
	switch (K)
	{
	case 0: return FBox2D(FVector2D(M, Ok), FVector2D(M + B, Hv - Al));
	case 1: return FBox2D(FVector2D(M * 2 + B, Ok), FVector2D(M * 2 + B * 2, Hv - Al));
	case 2: return FBox2D(FVector2D(Wv - M * 2 - B * 2, Yy), FVector2D(Wv - M * 2 - B, Yy + B));
	case 3: return FBox2D(FVector2D(Wv - M - B, Yy - B * 0.4f), FVector2D(Wv - M, Yy + B));
	case 4: return FBox2D(FVector2D(Wv - M * 2 - B * 2, Yy - B * 0.56f - M), FVector2D(Wv - M * 2 - B, Yy - M));
	case 6: return FBox2D(FVector2D(Wv - 298.f * S, 28.f * S), FVector2D(Wv - 170.f * S, 156.f * S));   // FM: sonraki şarkı. 128 birim: 375 noktalık ekranda 44 nokta
	default: return FBox2D(FVector2D(Wv - 156.f * S, 28.f * S), FVector2D(Wv - 28.f * S, 156.f * S));
	}
}

static FString Plaka(FRandomStream& R)
{
	const TCHAR* L = TEXT("ABCDEFGHJKLMNPRSTUVYZ");
	return FString::Printf(TEXT("34 %c%c %d"), L[R.RandRange(0, 20)], L[R.RandRange(0, 20)], R.RandRange(100, 999));
}

static void KameraTak(ATurArac* A)
{
	A->Kol = NewObject<USpringArmComponent>(A);
	A->Kol->SetupAttachment(A->Kok);
	A->Kol->TargetArmLength = 820.f;
	A->Kol->SocketOffset = FVector(0, 0, 220.f);
	A->Kol->bDoCollisionTest = false;
	A->Kol->bEnableCameraLag = true;
	A->Kol->CameraLagSpeed = 8.f;
	A->Kol->bEnableCameraRotationLag = true;
	A->Kol->CameraRotationLagSpeed = 5.f;
	A->Kol->bInheritPitch = false;
	A->Kol->bInheritRoll = false;
	A->Kol->RegisterComponent();
	A->Kol->SetRelativeRotation(FRotator(-10.f, 0, 0));
	A->Kamera = NewObject<UCameraComponent>(A);
	A->Kamera->SetupAttachment(A->Kol, USpringArmComponent::SocketName);
	A->Kamera->RegisterComponent();
	A->Kamera->SetFieldOfView(78.f);
}

void ATurOyun::BeginPlay()
{
	Super::BeginPlay();
	if (GEngine) GEngine->bEnableOnScreenDebugMessages = false;
	UWorld* Wd = GetWorld();
	G = Wd->SpawnActor<ACity>(FVector::ZeroVector, FRotator::ZeroRotator);
	G->LoadBase();
	H = Wd->SpawnActor<ATurHarita>(FVector::ZeroVector, FRotator::ZeroRotator);
	// bölüm: İstanbul (varsayılan) ya da Kervan Yolu (Bandırma → rüzgâr sahası)
	// İstanbul Turu rafta (Emre, 7 Ara): uygulama doğrudan Kervan Yolu Modern açılır; İstanbul yalnız -istanbul ya da Bolum=Istanbul ile
	bKervan = !(UGameplayStatics::ParseOption(OptionsString, TEXT("Bolum")) == TEXT("Istanbul") || FParse::Param(FCommandLine::Get(), TEXT("istanbul")));
	AracBas = bKervan ? 4 : 0;
	if (bKervan) H->KurKervan(G); else H->Kur(G);
	H->CatiKapat();
	AyarYukle();
	Yukle();
	if (bKervan) { IstArac = Arac; Arac = 0; Mod = 0; FString Od; if (!FParse::Value(FCommandLine::Get(), TEXT("autoshot="), Od)) KervanYukle(); }   // deneme temiz kariyerle başlar

	FActorSpawnParameters SP;
	SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto Yap = [&](int32 M, FLinearColor C, const FString& Pl) { ATurArac* A = Wd->SpawnActor<ATurArac>(FVector::ZeroVector, FRotator::ZeroRotator, SP); A->Kur(G, M, C, Pl); Tumu.Add(A); return A; };
	static const FLinearColor Renk[4] = { {0.01f, 0.01f, 0.012f}, {0.75f, 0.35f, 0.06f}, {0.85f, 0.85f, 0.82f}, {0.08f, 0.09f, 0.1f} };
	if (bKervan)
	{
		// saha araçları: beyaz 4x4 ekip aracı ve panelvan servis aracı (Balıkesir plakası)
		for (const TCHAR* Ad : { TEXT("sedan"), TEXT("hecbek"), TEXT("stevin"), TEXT("kompakt"), TEXT("suv"), TEXT("minivan"), TEXT("pikap"), TEXT("arazi") })   // spor araba Bandırma köy yolunda gerçekçi değil
			if (UStaticMesh* Ms = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Gen/Araba/SM_araba_%s.SM_araba_%s"), Ad, Ad))) GercekAraba.Add(Ms);
		// son sınav: saha araçları gerçek modelle (ekip aracı SUV, servis aracı minivan); yoksa eski kurgu
		auto Gercek = [&](int32 M, int32 Gi) -> ATurArac*
		{
			if (!GercekAraba.IsValidIndex(Gi)) return nullptr;
			ATurArac* A = Wd->SpawnActor<ATurArac>(FVector::ZeroVector, FRotator::ZeroRotator, SP); A->KurGercek(M, GercekAraba[Gi]); Tumu.Add(A); return A;
		};
		for (int32 i = 0; i < 2; ++i)
		{
			ATurArac* A = Gercek(9 + i, i ? 5 : 4);
			if (!A) A = Yap(9 + i, i ? FLinearColor(0.86f, 0.86f, 0.84f) : FLinearColor(0.8f, 0.81f, 0.8f), TEXT("10 MA 1923"));
			A->FarKur();   // hazır modelle kurulan araçta (KurGercek) far yoktu, gece yol karanlıktı
			KameraTak(A); Garaj.Add(A);
		}
		// Kervan Yolu'nun kırmızı kanat tırı, 70 m kanatlı uzayan dorse ve önde giden eskort aracı (sarı tepe lambalı)
		{ ATurArac* A = Yap(11, FLinearColor(0.55f, 0.03f, 0.05f), TEXT("10 MA 1923")); KameraTak(A); Garaj.Add(A); }
		DorseKanat = Yap(12, FLinearColor::White, FString());
		DorseKasa = Yap(13, FLinearColor::White, FString());   // Kariyer kasa seferi (Klasik: uzamamış dorse + üç kasa)
		DorseKule = Yap(14, FLinearColor::White, FString());   // Kariyer kule seferi (Klasik: 11 m uzamış dorse + kule segmenti)
		for (ATurArac* Dr : { DorseKasa, DorseKule }) { Dr->SetActorHiddenInGame(true); Dr->SetActorLocation(FVector(0, 0, -5000.f)); }
		Dorse = DorseKanat;
		UStaticMesh* PikapM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gen/Araba/SM_araba_refakat.SM_araba_refakat"));   // beyaz pikap
		auto Refakat = [&]()
		{
			ATurArac* A = Wd->SpawnActor<ATurArac>(FVector::ZeroVector, FRotator::ZeroRotator, SP); Tumu.Add(A);
			if (PikapM) A->KurGercek(9, PikapM); else if (GercekAraba.IsValidIndex(6)) A->KurGercek(9, GercekAraba[6]); else A->Kur(G, 9, FLinearColor(0.88f, 0.88f, 0.85f), TEXT("10 ES 1923"));
			A->RefakatKur(G); A->RefakatDil(bTr); A->LambaKur(G); return A;
		};
		EskortA = Refakat(); EskortA->FarKur();   // öndeki yolu da aydınlatır
		EskortB = Refakat();   // arkadaki ikinci refakat (Klasik ESC2): yalnız uzun yükte, kanat ve kulede
		EskortB->SetActorHiddenInGame(true);
		EskortA->SetActorHiddenInGame(true); Dorse->SetActorHiddenInGame(true);
		{ UMaterialInterface* SnMt = G->Mat(FLinearColor(1.f, 0.37f, 0.01f), 1, 0.5f, 14.f); for (ATurArac* A : Garaj) if (A) A->SinyalKur(G->Cube, SnMt); DorseKanat->SinyalKur(G->Cube, SnMt); DorseKasa->SinyalKur(G->Cube, SnMt); DorseKule->SinyalKur(G->Cube, SnMt); }
		// rota boyu (eskort için)
		float Sx = 0.f; H->DugS.Reset();
		for (int32 i = 0; i < H->Dug.Num(); ++i) { if (i) Sx += FVector2D::Distance(H->Dug[i - 1].P, H->Dug[i].P); H->DugS.Add(Sx); }
	}
	else for (int32 i = 0; i < 4; ++i) { ATurArac* A = Yap(i, Renk[i], TEXT("34 MA 1923")); KameraTak(A); Garaj.Add(A); }

	FRandomStream R(1923);
	static const FLinearColor Sivil[] = { {0.8f, 0.8f, 0.78f}, {0.5f, 0.05f, 0.04f}, {0.05f, 0.12f, 0.3f}, {0.3f, 0.3f, 0.32f}, {0.55f, 0.45f, 0.25f}, {0.1f, 0.3f, 0.15f}, {0.02f, 0.02f, 0.02f} };
	UE_LOG(LogTemp, Warning, TEXT("SINAV: %d gercek arac modeli"), GercekAraba.Num());
	for (ATurArac* A : Garaj) if (A) UE_LOG(LogTemp, Warning, TEXT("KERVAN olcu: garaj model %d boy %.2f en %.2f"), A->Model, A->Boy, A->Genis);
	const int32 TrafikSay = bKervan ? ((PLATFORM_IOS || PLATFORM_ANDROID) ? 10 : 16) : ((PLATFORM_IOS || PLATFORM_ANDROID) ? 44 : 64);
	// Klasik araclar.js dörtlü rengi #ffa31a (doğrusal ≈ 1, 0,37, 0,01), parlak
	UMaterialInterface* DortluMt = bKervan ? G->Mat(FLinearColor(1.f, 0.37f, 0.01f), 1, 0.5f, 14.f) : nullptr;
	for (int32 i = 0; i < TrafikSay; ++i)
	{
		const float Zar = R.FRand();
		int32 M = Zar < 0.3f ? 4 : (Zar < 0.42f ? 6 : (Zar < 0.48f ? 7 : (Zar < 0.6f ? 1 : (Zar < 0.66f ? 0 : 2))));
		if (bKervan) { static const int32 KvM[6] = { 2, 2, 9, 10, 1, 7 }; M = KvM[R.RandRange(0, 5)]; }
		const FLinearColor C = M == 4 || M == 6 ? FLinearColor(0.9f, 0.68f, 0.04f) : Sivil[R.RandRange(0, 6)];
		FString Pl = Plaka(R);
		if (bKervan && R.FRand() < 0.75f) Pl = TEXT("10") + Pl.Mid(2);   // Balıkesir plakası
		FTurSurucu S;
		if (bKervan && GercekAraba.Num())
		{
			// son sınav: trafikte gerçek araç modelleri
			S.A = Wd->SpawnActor<ATurArac>(FVector::ZeroVector, FRotator::ZeroRotator, SP);
			S.A->KurGercek(M == 7 ? 7 : 2, GercekAraba[R.RandRange(0, GercekAraba.Num() - 1)]);
			S.A->DortluKur(G->Cube, DortluMt); S.A->LambaKur(G);
			Tumu.Add(S.A);
		}
		else S.A = Yap(M, C, Pl);
		// ilk dağılım: başlangıç bölgesinin (Eminönü–Karaköy) 900 m çevresi; uzaklaşanlar oyuncunun yakınına yeniden doğar
		for (int32 d = 0; d < 40; ++d) { S.Yol = R.RandRange(0, H->Yol.Num() - 1); if (FVector2D::Distance(H->Dug[H->Yol[S.Yol].A].P, H->Dug[H->Nok(1)].P) < 900.f) break; }
		YolaKoy(S, R);
		S.Hedef = M == 7 ? 9.f : R.FRandRange(10.f, 14.f);
		Trafikler.Add(S);
	}
	if (!bKervan) YayaKur();   // Kervan Yolu'nun asıl tasarımında yol kenarında rastgele insan yok (Emre, 7 Ara)
	if (!bKervan) VapurKur();
	for (int32 i = 0; i < (bKervan ? 0 : 3); ++i)
	{
		FTurSurucu S; S.A = Yap(5, FLinearColor(0.9f, 0.9f, 0.9f), FString());
		const int32 Cn = H->Nok(i == 0 ? 16 : (i == 1 ? 2 : 27));
		S.Yol = H->Kom[Cn].Num() ? H->Kom[Cn][0] : 0;
		YolaKoy(S, R); S.Hedef = 12.f;
		Polis.Add(S);
	}
	for (int32 i = 0; i < (bKervan ? 0 : 3); ++i)
	{
		FTurSurucu S; S.A = Yap(i == 2 ? 1 : (i == 0 ? 3 : 0), i == 1 ? FLinearColor(0.6f, 0.04f, 0.03f) : FLinearColor(0.05f, 0.25f, 0.45f), Plaka(R));
		S.A->SetActorHiddenInGame(true);
		Rakip.Add(S);
	}
	if (!bKervan) Tramvay = Yap(8, FLinearColor::White, FString());
	// kontrol noktası kapısı: iki direk + ışıklı kiriş (turuncu)
	for (int32 i = 0; i < 3; ++i)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(H);
		C->SetStaticMesh(i < 2 ? G->Cyl : G->Cube);
		C->SetMaterial(0, G->Mat(FLinearColor(1.f, 0.4f, 0.05f), 1, 0.5f, 8.f));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetupAttachment(H->GetRootComponent());
		C->RegisterComponent();
		C->SetVisibility(false);
		Halkalar.Add(C);
	}
	if (bKervan) KvHalkaKur();
	if (bKervan && H->bVincVar)
	{
		KvVinc = Wd->SpawnActor<AKvVinc>();
		if (KvVinc) KvVinc->Kur(G, FTransform(FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(H->SekiF.Y, H->SekiF.X)), 0), FVector(H->VincP.X, H->VincP.Y, H->SekiZ) * 100.f));
		KvLimanVinc();
	}

	if (APlayerController* PC = Wd->GetFirstPlayerController())
	{
		PC->bShowMouseCursor = true;
		FInputModeGameAndUI IM; IM.SetHideCursorDuringCapture(false); PC->SetInputMode(IM);
	}
	auto Ses = [this](int32 M, USynthWave*& Wv, UAudioComponent*& A) { Wv = NewObject<USynthWave>(this); Wv->Setup(M); A = UGameplayStatics::CreateSound2D(this, Wv, 1.f, 1.f, 0.f, nullptr, false, false); if (A) A->Play(); };
	Ses(0, MotorW, MotorA); Ses(1, SirenW, SirenA); Ses(6, MuzikW, MuzikA); Ses(4, CarpW, CarpA); Ses(7, AmbW, AmbA); Ses(8, LastikW, LastikA);
	if (LastikW) LastikW->Gain = 0.f;
	// radyo sırası: açılış teması hariç karışık
	for (int32 i = 1; i < (int32)UE_ARRAY_COUNT(GRadyo); ++i) RadyoSira.Insert(i, FMath::RandRange(0, RadyoSira.Num()));
	bRadyoVar = RadyoCal(0);
	if (CarpW) CarpW->Gain = 0.9f;
	SesUygula(); GrafikUygula();
	// arka plana gidince kendiliğinden mola (Klasik visibilitychange → pauseGame; G128): bildirim, arama, kilit ekranı
	ArkaH[0] = KV_ARKA1.AddUObject(this, &ATurOyun::ArkaPlan);
	ArkaH[1] = KV_ARKA2.AddUObject(this, &ATurOyun::ArkaPlan);

	bOto = FParse::Value(FCommandLine::Get(), TEXT("autoshot="), FotoDizin);
	// -KvAdim=n: Kervan denemesine n. adımdan başla (yerel hızlı deneme; CI hepsini koşar)
	if (int32 Kba = 0; bOto && bKervan && FParse::Value(FCommandLine::Get(), TEXT("KvAdim="), Kba)) KvAdimBas = Kba;
	if (bOto && FParse::Param(FCommandLine::Get(), TEXT("KvDokun"))) bDokunmatik = true;   // deneme: telefon düzeni
	if (bOto) FParse::Value(FCommandLine::Get(), TEXT("KvVirajFoto="), KvVirajFoto);
	if (bOto) FParse::Value(FCommandLine::Get(), TEXT("KvGeri="), KvGeriS);
	KvLambaFoto = 0; if (bOto) FParse::Value(FCommandLine::Get(), TEXT("KvLambaFoto="), KvLambaFoto);   // 1 önden, 2 arkadan; lambalar sürekli yanık
	bKvArayuz = bOto && bKervan && FParse::Param(FCommandLine::Get(), TEXT("KvArayuz"));
	bKvTam = bOto && bKervan && FParse::Param(FCommandLine::Get(), TEXT("KvTam"));
	if (bOto) { KvBoy = FParse::Param(FCommandLine::Get(), TEXT("KvKisa")) ? 0 : 1; KvTema = 2; KvDirTip = 2; FParse::Value(FCommandLine::Get(), TEXT("KvTema="), KvTema); FParse::Value(FCommandLine::Get(), TEXT("KvDirTip="), KvDirTip); }   // denetim bütün yolu sürer (Klasik navigator.webdriver)
	if (bOto && (FotoDizin == TEXT("saved") || FotoDizin.IsEmpty())) FotoDizin = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("AutoShots")));
	if (bOto && bKervan && FParse::Param(FCommandLine::Get(), TEXT("KvDevam"))) KervanYukle();   // deneme: önceki denemenin kaydıyla sürer
	{
		FString TanD;
		if (FParse::Value(FCommandLine::Get(), TEXT("tanitim="), TanD))
		{
			bTan = bOto = true;
			FotoDizin = (TanD == TEXT("saved") || TanD.IsEmpty()) ? FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Tanitim"))) : TanD;
		}
	}
	AracDegis(Arac);
	Menuye();
	// bölüm değişince dil yeniden sorulmaz (uygulama açılışında soruldu)
	Faz = UGameplayStatics::HasOption(OptionsString, TEXT("Menu")) ? ETurFaz::Menu : ETurFaz::Dil;

	if (YaziTaraVar())   // yazı kontrastı taraması (Issue #16)
	{
		// yazılı araçlar yol kenarına iki yöne bakarak dizilir: taksi, servis, ekip, çekici, kasalı dorse
		TSet<const AActor*> Vitrin;
		const int32 k = H->Dug.Num() / 2;
		const FVector2D D = (H->Dug[k + 1].P - H->Dug[k].P).GetSafeNormal(), Yan(-D.Y, D.X);
		static const int32 Md[] = { 0, 4, 9, 10, 11, 13 };
		for (int32 i = 0; i < (bKervan ? 12 : 0); ++i)   // İstanbul'da yol kenarı bina: araçlar içinde kalıyordu
		{
			ATurArac* A = Yap(Md[i / 2], i / 2 == 1 ? FLinearColor(0.9f, 0.68f, 0.04f) : (i / 2 == 4 ? FLinearColor(0.55f, 0.03f, 0.05f) : FLinearColor(0.86f, 0.86f, 0.84f)), i / 2 < 4 ? FString(TEXT("10 MA 1923")) : FString());
			if (A->Model == 13) A->KasaEtiket(G, TEXT("DONREKS"), true);
			A->SetActorLocationAndRotation(H->W(H->Dug[k].P + D * (i * 22.f) + Yan * 26.f), FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)) + (i & 1 ? 180.f : 0.f), 0));
			Vitrin.Add(A);
		}
		YaziTaraBaslat(Wd, bKervan ? TEXT("kervan") : TEXT("istanbul"), 3, [this](int32 S) { Saat = S; H->SaatAyarla(S); },
			[Vitrin](const UTextRenderComponent* C) { return !Cast<ATurArac>(C->GetOwner()) || Vitrin.Contains(C->GetOwner()); });
	}
}

void ATurOyun::BolumAc(bool bKv)
{
	Kaydet();
	UGameplayStatics::OpenLevel(this, FName(TEXT("/Engine/Maps/Entry")), true, bKv ? TEXT("Bolum=Kervan?Menu=1") : TEXT("Menu=1"));
}

FString ATurOyun::KvKayitYolu() const
{
	// kendi kendine deneme (autoshot) oyuncunun kazancına ve seferlerine yazmaz: ayrı dosya
	return FPaths::Combine(FPaths::ProjectSavedDir(), bOto ? TEXT("kervan_oto.sav") : TEXT("kervan.sav"));
}

void ATurOyun::KervanYukle()
{
	FString S;
	if (!FFileHelper::LoadFileToString(S, *KvKayitYolu())) return;
	TArray<FString> P; S.ParseIntoArrayWS(P);
	for (int32 i = 0; i < 3 && i < P.Num(); ++i) KvEnIyi[i] = FCString::Atof(*P[i]);
	if (P.Num() >= 7 && P[3] == TEXT("kv2"))
	{
		KvSekme = FMath::Clamp(FCString::Atoi(*P[4]), 0, 1); KvPara = FCString::Atoi64(*P[5]); KvKm = FCString::Atof(*P[6]);
		// tamamlanan sefer "n:yıldız" (Klasik SAVE.done[n] = yıldız); yıldızsız eski kayıt 1 yıldız sayılır
		for (int32 i = 7; i < P.Num(); ++i)
		{
			FString A, B; const bool bYil = P[i].Split(TEXT(":"), &A, &B);
			const int32 n = FCString::Atoi(bYil ? *A : *P[i]);
			if (P[i].StartsWith(TEXT("e:"))) KvEtutM = (uint32)FCString::Atoi64(*B);   // düzenlenen yol engelleri (Klasik SAVE.etut)
			if (P[i].StartsWith(TEXT("d:"))) bKvDs = FCString::Atoi(*B) != 0;   // deneme sürüşü yapıldı (Klasik SAVE.ds)
			if (P[i].StartsWith(TEXT("0:"))) KvMontK = FMath::Clamp(FCString::Atoi(*B), 0, 4);   // 0. sefer yok: dikilen kule segmenti
			if (n > 0) KvBitti.Add(n, (uint8)(bYil ? FMath::Clamp(FCString::Atoi(*B), 1, 3) : 1));
		}
	}
}

int32 ATurOyun::KvSiradaki() const
{
	// Klasik nextSefer(): ilk tamamlanmamış sefer
	int32 n = 1; while (n <= GKsSeferSay && KvBitti.Contains(n)) ++n;
	return FMath::Min(n, GKsSeferSay);
}

bool ATurOyun::KvOynanir(int32 N) const
{
	// Modern'de birebir kurulmuş seferler (KERVAN-ESLIK.md). Kurulmayan sefer başlatılmaz: kafadan eşleme yok.
	return N == 1;   // Emre açtı, 25 Ara 2026
}

double ATurOyun::KvNavlun(int32 N) const
{
	const FKsSefer& Sf = GKsSefer[FMath::Clamp(N, 1, GKsSeferSay) - 1];
	return KvRapor::Navlun(Sf.Ucret, FTCHARToUTF8(GKsTip[Sf.Tip]).Get(), KvBitti.Num(), Sf.Bolge, (Sf.Bayrak & 1) != 0);
}

void ATurOyun::KvSeferBaslat(int32 N)
{
	// Klasik resetGame('career', n): sefer tablosundan yük türü, saat ve üretici; kasa seferinde kasalar dorsede hazır
	// (Emre, 12 Ara 2026, Klasik: "forkliftle başlamasın, direkt tır sürelim"), görev "Yük vinçle dorseye kondu: spanzetle bağla".
	const bool bDn = N >= KvDsN;   // deneme sürüşü: kanat dorsesi boş, öğle, navlun %40
	const int32 i = FMath::Clamp(bDn ? 1 : N, 1, GKsSeferSay) - 1;
	const FKsSefer& Sf = GKsSefer[i];
	KvSeferN = bDn ? N : Sf.N; KvIs = bDn ? TEXT("kanat") : GKsTip[Sf.Tip]; KvUcret = bDn ? KvDenemeUcret() : KvNavlun(Sf.N);
	KvOem.Reset();
	for (const FKsSatir& Sr : GKsSatir)
		if (Sr.N == i && Sr.Dil == 0 && FString(GKsStr[Sr.Etiket]) == TEXT("Üretici")) { KvOem = GKsStr[Sr.Deger]; break; }
	if (KvOem.IsEmpty()) KvOem = TEXT("DONREKS");   // Klasik job.oem || 'DONREKS'
	// Klasik setTOD(job.tod): sabah, öğle, akşam, gece → Modern'in üç ışığı (Öğle, Gün batımı, Gece). Modern'de ayrı sabah ışığı yok, öğle kullanılır.
	static const int32 SaatEs[4] = { 0, 0, 1, 2 };
	if (KvSerbestSaat < 0) KvSerbestSaat = Saat;
	Saat = bDn ? 0 : SaatEs[FMath::Clamp((int32)Sf.Saat, 0, 3)]; H->SaatAyarla(Saat);
	for (ATurArac* A : Tumu) if (A) A->FarAyar(Saat);
	if (Arac != 2) AracDegis(2);   // dorseli tır
	for (ATurArac* Dr : { DorseKasa, DorseKule }) if (Dr) Dr->KasaEtiket(G, KvOem, bTr);
	Mod = 0;
	Basla();
	UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer %d: yuk %s, uretici %s, saat %d, navlun %.0f (tablo %d), dorse %s"), KvSeferN, *KvIs, *KvOem, Saat, KvUcret, Sf.Ucret, Dorse == DorseKasa ? TEXT("kasa") : Dorse == DorseKule ? TEXT("kule") : TEXT("kanat"));
}

bool ATurOyun::KvSpanzetDugme() const
{
	return bKervan && Faz == ETurFaz::Oyun && Mola == 0 && KvSeferN > 0 && !bKvBagli && Arac == 2 && FMath::Abs(Ben.Hiz) < 0.5f;
}

void ATurOyun::KvSpanzet()
{
	// Klasik doStrap: spanzetler görünür, "Yük bağlandı", görev "Yükü rüzgâr sahasına teslim et"
	if (bKvBagli) return;
	bKvBagli = true; ++KvSpanzetN; KvSesYukle();
	Sure = 0.f;   // Klasik G.t0 = G.t: teslim süresi yük bağlanınca başlar
	if (Dorse) Dorse->SpanzetGoster(true);
	KvToastGoster(T(TEXT("Yük bağlandı"), TEXT("Cargo secured")), FLinearColor::FromSRGBColor(FColor(143, 240, 164)), 1.6f);
	if (KvSpanzetS.Num() && Efk())
	{
		USoundBase* Sn = KvSpanzetS[KvSpanzetI++ % KvSpanzetS.Num()];
		UGameplayStatics::PlaySound2D(this, Sn, 0.8f, FMath::FRandRange(0.94f, 1.06f));
	}
	KvTitre(30);
}

FString ATurOyun::KvGorev() const
{
	if (KvSeferN <= 0 || bKvIndir) return FString();   // vinçte kendi kartı var
	if (bKvDrone) return FString::Printf(TEXT("%s (%d/%d)"), *T(TEXT("Drone ile yükü tara: işaretlere dokun"), TEXT("Scan the cargo with the drone: tap the markers")), KvTaranan, KvIsaret.Num());   // Klasik o_drone
	if (!bKvBagli) return T(TEXT("Yük vinçle dorseye kondu: spanzetle bağla"), TEXT("The crane loaded your trailer: strap down the cargo"));
	if (KvPst == 2) return T(TEXT("Liman çıkış kapısına git, belgeleri göster"), TEXT("Go to the port exit gate and show your papers"));   // Klasik o_kapi
	if (KvTeslimHalka() && FVector2D::Distance(Ben.P, KvHedef) < 12.f) return T(TEXT("Teslim alanında dur"), TEXT("Stop in the delivery area"));   // Klasik o_park
	return T(TEXT("Yükü rüzgâr sahasına teslim et"), TEXT("Deliver the cargo to the wind farm"));
}

bool ATurOyun::KvTeslimDugme() const
{
	// Klasik: ds < 12 ise setObj(o_park); sp < 0,8 ise setAct(T('deliver'), startDrone)
	return KvTeslimHalka() && !bKvDrone && !bKvIndir && Faz == ETurFaz::Oyun && Mola == 0 && bKvBagli && FMath::Abs(Ben.Hiz) < 0.8f && FVector2D::Distance(Ben.P, KvHedef) < 12.f;
}

void ATurOyun::KvTeslim()
{
	// Klasik startDrone: G.deliverT = G.t − G.t0, ardından drone taraması (KvDroneBasla); hepsi taranınca sonuç (KvDroneBitir)
	if (!KvTeslimDugme()) return;
	KvTeslimSure = Sure; Ben.V = FVector2D::ZeroVector;
	KvTitre(30);
	UE_LOG(LogTemp, Warning, TEXT("KERVAN teslim: sefer %d, teslim suresi %.1f sn"), KvSeferN, KvTeslimSure);
	KvDroneBasla();
}

void ATurOyun::KvDroneSifirla()
{
	KvIndirSifirla();
	bKvDrone = false; KvIsaret.Reset(); KvTaranan = KvKotu = 0; KvRaporT = -1.f; bKvSurukle = bKvFare = false;
	if (KvDroneMdl) KvDroneMdl->SetActorHiddenInGame(true);
}

void ATurOyun::KvDroneBasla()
{
	// Klasik startDrone: yörünge merkezi dorsenin (0, 2,4, kanat ? 34 : 6) noktası, yarıçap kanat ? 42 : 11,5 m; işaretler kasa başına
	// kasanın yanında (0,8, 0,9, 0) ve üstünde (0, 1,5, 0); kanat ve öbür yükler Klasik cargoMarkers. Hasarlı işaret sayısı
	// G.dmg < 4 → 0, < 22 → 1, < 50 → 2, üstü 3 (işaret sayısını aşmaz), rastgele dağılır. Görev "Drone ile yükü tara: işaretlere dokun (0/n)".
	KvDroneSifirla();
	if (!Dorse || !Dorse->Govde) { KvDroneBitir(); return; }
	const FTransform Tf = Dorse->Govde->GetComponentTransform();
	auto Yerel = [&](float X, float Y, float Zk) { return Tf.TransformPosition(FVector(-Zk, X, Y) * 100.f); };   // Klasik (x, y, z) → Govde (−z, x, y)
	const bool bKanat = KvKanat();
	KvOrbC = Yerel(0.f, 2.4f, bKanat ? 34.f : 6.f); KvOrbR = bKanat ? 42.f : 11.5f; KvOrb = 0.f; KvDroneT = 0.f;
	KvIsaretOl = bKanat ? 2.6f : 0.95f;
	if (KvIs == TEXT("kasa"))
	{
		// Klasik slots y 1,63; kasa grubunun kökü paletin altı
		for (int32 i = 0; i < 3; ++i)
		{
			const float Zs = 2.4f + i * 3.6f;
			for (const FVector2D& Lp : { FVector2D(0.8f, 0.9f), FVector2D(0.f, 1.5f) }) { FKvIsaret M; M.P = Yerel(Lp.X, 1.63f + Lp.Y, Zs); KvIsaret.Add(M); }
		}
	}
	else if (KvKule())
		for (const FVector& Q : { FVector(1.9f, 3.9f, 3.f), FVector(1.9f, 3.9f, 9.f), FVector(0.f, 6.1f, 6.f), FVector(-1.9f, 3.9f, 6.f) }) { FKvIsaret M; M.P = Yerel(Q.X, Q.Y, Q.Z); KvIsaret.Add(M); }   // Klasik cargoMarkers('kule')
	else if (bKanat)
	{
		static const float Km[5][3] = { { .6f, 4.6f, 3.f }, { .6f, 4.5f, 12.f }, { .5f, 4.2f, 21.f }, { .4f, 3.9f, 30.f }, { .3f, 3.7f, 38.f } };
		for (const auto& Q : Km) { FKvIsaret M; M.P = Yerel(Q[0], Q[1], Q[2]); KvIsaret.Add(M); }
	}
	if (!KvIsaret.Num()) { KvDroneBitir(); return; }
	const int32 Nb = FMath::Min(KvIsaret.Num(), KvHasar < 4.f ? 0 : KvHasar < 22.f ? 1 : KvHasar < 50.f ? 2 : 3);
	TArray<int32> Ix; for (int32 i = 0; i < KvIsaret.Num(); ++i) Ix.Add(i);
	for (int32 i = Ix.Num() - 1; i > 0; --i) Ix.Swap(i, FMath::RandRange(0, i));
	for (int32 i = 0; i < Nb; ++i) KvIsaret[Ix[i]].bKotu = true;
	KvKotu = Nb;
	bKvDrone = true;
	// drone kamerası (Klasik: kamera dronun gözü) ve drone (Klasik buildDrone: koyu gövde, dört kol, dönen pervaneler, yeşil LED, kamera yuvası)
	UWorld* Wd = GetWorld();
	if (!KvDroneKam && Wd)
	{
		KvDroneKam = Wd->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator);
		if (KvDroneKam && KvDroneKam->GetCameraComponent()) { KvDroneKam->GetCameraComponent()->SetFieldOfView(76.f); KvDroneKam->GetCameraComponent()->bConstrainAspectRatio = false; }
	}
	if (!KvDroneMdl && Wd && G)
	{
		KvDroneMdl = Wd->SpawnActor<AActor>(FVector::ZeroVector, FRotator::ZeroRotator);
		if (KvDroneMdl)
		{
			USceneComponent* Kok = NewObject<USceneComponent>(KvDroneMdl); KvDroneMdl->SetRootComponent(Kok); Kok->RegisterComponent();
			UMaterialInterface* Govde = G->Mat(FLinearColor::FromSRGBColor(FColor(0x2b, 0x2f, 0x33)), 0, 0.62f);
			UMaterialInterface* Koyu = G->Mat(FLinearColor::FromSRGBColor(FColor(0x16, 0x18, 0x1a)), 0, 0.55f);
			UMaterialInterface* Gri = G->Mat(FLinearColor::FromSRGBColor(FColor(0x3a, 0x3d, 0x40)), 0, 0.5f);   // koyu pervane (dönerken göz yormasın)
			auto P = [&](UStaticMesh* Ms, FVector L, FVector Sz, FRotator R, UMaterialInterface* Mt, USceneComponent* Ust = nullptr)
			{
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(KvDroneMdl);
				C->SetStaticMesh(Ms); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(true);
				C->SetupAttachment(Ust ? Ust : Kok); C->RegisterComponent();
				C->SetRelativeLocation(L * 100.f); C->SetRelativeRotation(R); C->SetRelativeScale3D(Sz); C->SetMaterial(0, Mt);
				return C;
			};
			// UE küp ve silindir 1 m: ölçek metre
			P(G->Cube, FVector(0, 0, 0), FVector(0.5f, 0.5f, 0.16f), FRotator::ZeroRotator, Govde);
			P(G->Cube, FVector(0.02f, 0, 0.09f), FVector(0.3f, 0.26f, 0.05f), FRotator::ZeroRotator, Koyu);                 // pil kapağı
			for (const FVector2D& Q : { FVector2D(.45f, .45f), FVector2D(-.45f, .45f), FVector2D(.45f, -.45f), FVector2D(-.45f, -.45f) })
			{
				const float Yw = FMath::RadiansToDegrees(FMath::Atan2(Q.Y, Q.X));
				P(G->Cube, FVector(Q.X * 0.5f, Q.Y * 0.5f, 0), FVector(0.6f, 0.06f, 0.04f), FRotator(0, Yw, 0), Koyu);   // kol
				P(G->Cyl, FVector(Q.X, Q.Y, 0.04f), FVector(0.07f, 0.07f, 0.08f), FRotator::ZeroRotator, Koyu);           // motor
				USceneComponent* Pk = NewObject<USceneComponent>(KvDroneMdl); Pk->SetupAttachment(Kok); Pk->RegisterComponent();
				Pk->SetRelativeLocation(FVector(Q.X, Q.Y, 0.09f) * 100.f);
				for (float A : { 0.f, 90.f }) P(G->Cube, FVector::ZeroVector, FVector(0.46f, 0.035f, 0.008f), FRotator(0, A, 0), Gri, Pk);   // iki kanatlı pervane
				Pk->ComponentTags.Add(TEXT("pervane"));
			}
			P(G->Cyl, FVector(0.27f, 0, 0), FVector(0.05f, 0.05f, 0.05f), FRotator::ZeroRotator, G->Mat(FLinearColor::FromSRGBColor(FColor(0x33, 0xff, 0x66)), 1, 0.5f, 2.f));   // LED (Klasik önde)
			P(G->Cube, FVector(0.15f, 0, -0.14f), FVector(0.14f, 0.14f, 0.12f), FRotator::ZeroRotator, Koyu);                   // kamera yuvası
			P(G->Cyl, FVector(0.23f, 0, -0.14f), FVector(0.07f, 0.07f, 0.03f), FRotator(90.f, 0, 0), G->Mat(FLinearColor(0.02f, 0.03f, 0.05f), 0, 0.05f));   // mercek
		}
	}
	if (KvDroneMdl) KvDroneMdl->SetActorHiddenInGame(false);
	KvDroneTick(0.f);
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) if (KvDroneKam) PC->SetViewTarget(KvDroneKam);
	KameraKes();
	UE_LOG(LogTemp, Warning, TEXT("KERVAN drone: %d isaret, %d hasarli (yuk hasari %.0f), yorunge %.1f m"), KvIsaret.Num(), KvKotu, KvHasar, KvOrbR);
}

void ATurOyun::KvDroneTick(float Dt)
{
	// Klasik updCamera 'drone': G.orb += dt·0,3 (sürüklerken durur); yükseklik 5 + sin(t·0,5)·1,5 m, her an yerden en az 4 m yukarıda;
	// drone kamerayla merkez arasında %22'de, 0,9 m yukarıda, sin(t·3)·0,08 süzülür, pervaneler 40 rad/sn döner
	if (!bKvDrone) return;
	KvDroneT += Dt;
	if (!bKvSurukle) KvOrb += Dt * 0.3f;
	const float R = KvOrbR * 100.f, Hh = (5.f + FMath::Sin(KvDroneT * 0.5f) * 1.5f) * 100.f;
	const float Dx = KvOrbC.X + FMath::Cos(KvOrb) * R, Dy = KvOrbC.Y + FMath::Sin(KvOrb) * R;
	const float Yer = H ? H->Z(FVector2D(Dx, Dy) / 100.f) * 100.f : 0.f;
	const FVector Cp(Dx, Dy, FMath::Max(KvOrbC.Z + Hh, Yer + 400.f));
	const FRotator Bak = (KvOrbC - Cp).Rotation();
	if (KvDroneKam) KvDroneKam->SetActorLocationAndRotation(Cp, Bak);
	if (KvDroneMdl)
	{
		FVector Dp = FMath::Lerp(Cp, KvOrbC, 0.22f); Dp.Z += (0.9f + FMath::Sin(KvDroneT * 3.f) * 0.08f) * 100.f;
		KvDroneMdl->SetActorLocationAndRotation(Dp, FRotator(0, Bak.Yaw, 0));
		TArray<USceneComponent*> Cc; KvDroneMdl->GetRootComponent()->GetChildrenComponents(false, Cc);
		for (USceneComponent* C : Cc) if (C && C->ComponentHasTag(TEXT("pervane"))) C->AddRelativeRotation(FRotator(0, Dt * 40.f * 57.2958f, 0));
	}
	if (KvRaporT >= 0.f) { KvRaporT -= Dt; if (KvRaporT < 0.f) KvDroneBitir(); }
}

void ATurOyun::KvDroneTara(int32 I)
{
	// Klasik tapScene: işaret taranır (temiz yeşil #46ff7a, hasarlı kırmızı #ff3b2f), "Temiz" / "Hasar tespit edildi" 1 sn,
	// blip (temiz 880→1100 Hz, hasarlı 220→160 Hz; Modern'de kayıt), görev sayacı; hepsi taranınca 1,1 sn sonra rapor
	if (!bKvDrone || !KvIsaret.IsValidIndex(I) || KvIsaret[I].bTarandi) return;
	FKvIsaret& M = KvIsaret[I]; M.bTarandi = true; ++KvTaranan;
	KvToastGoster(M.bKotu ? T(TEXT("Hasar tespit edildi"), TEXT("Damage found")) : T(TEXT("Temiz"), TEXT("Clean")),
		M.bKotu ? FLinearColor::FromSRGBColor(FColor(0xff, 0x8a, 0x7f)) : FLinearColor::FromSRGBColor(FColor(0x8f, 0xf0, 0xa4)), 1.f);
	KvSesYukle();
	if (KvEdsSes.Num() && Efk())
	{
		// EDS bip kaydı (ElevenLabs, LISANSLAR-SES.md): temizde bir perde yukarı, hasarda iki oktav aşağı (Klasik 880 / 220 Hz), ±%6
		KvEdsI = (KvEdsI + 1) % KvEdsSes.Num();
		UGameplayStatics::PlaySound2D(this, KvEdsSes[KvEdsI], 0.6f, (M.bKotu ? 0.5f : 1.12f) * FMath::FRandRange(0.94f, 1.06f));
	}
	++KvDroneBipN;
	if (KvTaranan >= KvIsaret.Num() && KvRaporT < 0.f) KvRaporT = 1.1f;
}

bool ATurOyun::KvDroneDokun(const FVector2D& Ekran)
{
	// Klasik: dokunulan noktadan ışın, taranmamış işaretlerin (0,95 m'lik kare yüz, derinlik sınaması yok) kameraya en yakını
	if (!bKvDrone || !KvDroneKam) return false;
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC) return false;
	FVector2D VP(1920, 1080); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(VP);
	const FVector Cam = KvDroneKam->GetActorLocation(), Sg = KvDroneKam->GetActorRightVector();
	int32 En = -1; float EnD = 1e18f;
	for (int32 i = 0; i < KvIsaret.Num(); ++i)
	{
		if (KvIsaret[i].bTarandi) continue;
		FVector2D A, B;
		if (!PC->ProjectWorldLocationToScreen(KvIsaret[i].P, A) || !PC->ProjectWorldLocationToScreen(KvIsaret[i].P + Sg * KvIsaretOl * 50.f, B)) continue;
		const float Rr = FMath::Max((B - A).Size(), VP.Y * 0.03f);   // telefonda parmak payı: en az ekran yüksekliğinin %3'ü
		if (FMath::Abs(Ekran.X - A.X) > Rr || FMath::Abs(Ekran.Y - A.Y) > Rr) continue;
		const float D = FVector::DistSquared(Cam, KvIsaret[i].P);
		if (D < EnD) { EnD = D; En = i; }
	}
	if (En < 0) return false;
	KvDroneTara(En);
	return true;
}

void ATurOyun::KvDroneBitir()
{
	// Klasik showReport (santiye.js sarmalı): önce sahada vinçle indirme (montajBasla ind), ardından Sefer Raporu
	bKvDrone = false; KvRaporT = -1.f; bKvSurukle = bKvFare = false;
	if (KvDroneMdl) KvDroneMdl->SetActorHiddenInGame(true);
	UE_LOG(LogTemp, Warning, TEXT("KERVAN drone bitti: %d/%d tarandi, %d hasarli"), KvTaranan, KvIsaret.Num(), KvKotu);
	if (KvIs == TEXT("kasa") && KvVinc && Dorse && Dorse == DorseKasa && Dorse->KasaKok) KvIndirBasla();
	else if (KvKule() && KvVincB && Dorse && Dorse == DorseKule && Dorse->KuleSeg) KvMontajBasla(); else KvSonuc();
}

void ATurOyun::KvIndirSifirla()
{
	// kasalar dorseye, vinç boşa döner (yeni sefer, menü)
	bKvIndir = bKvIndirOto = bKvIndirPrim = false; KvIndirP = 0.f; KvIndirSonT = -1.f;
	if (DorseKasa && DorseKasa->KasaKok && DorseKasa->KasaKok->GetAttachParent() == nullptr)
	{
		DorseKasa->KasaKok->AttachToComponent(DorseKasa->Govde, FAttachmentTransformRules::KeepRelativeTransform);
		DorseKasa->KasaKok->SetRelativeTransform(FTransform::Identity);
	}
	KvMontajSifirla();
	if (KvHalatci) KvHalatci->Kaldir();
	for (UStaticMeshComponent* C : KvTakoz) if (C) C->SetVisibility(false);
	if (KvVinc) KvVinc->Hal();
}

static constexpr float GKvKasaUst = 81.f;    // kasa takımının ortasından tepesine (palet 0,16 + kasa 1,3 m; orta güverteden 0,81 m)

void ATurOyun::KvIndirBasla()
{
	// Klasik montajBasla(tip, bitti, ind = true): yük dorseden kalkar, istif yerine iner. Kasalar bir kaldırma kirişinde birlikte asılır.
	bKvIndir = true; bKvIndirOto = false; KvIndirP = 0.f; KvIndirT = 0.f; KvRuz = 7.f; KvRuzT = 0.f; KvIndirSonT = -1.f; KvIndirDurN = 0;
	const FTransform Tf = Dorse->Govde->GetComponentTransform();
	KvInA = Tf.TransformPosition(FVector(-6.f, 0.f, 1.63f + 0.81f) * 100.f); KvInYaw0 = Tf.Rotator().Yaw;
	const FVector2D Sg = Sag(H->SekiF), Hp = KvHedef + H->SekiF * 31.f - Sg * 12.f;
	KvInB = FVector(Hp.X * 100.f, Hp.Y * 100.f, (H->SekiZ + 0.2f + 0.81f) * 100.f);
	KvInYaw1 = KvInYaw0 + FMath::FindDeltaAngleDegrees(KvInYaw0, FMath::RadiansToDegrees(FMath::Atan2(H->SekiF.Y, H->SekiF.X)));
	KvInH = FMath::Max(KvInA.Z, KvInB.Z) + 700.f;   // Klasik MT.H: +7 m (tırın kabini ve kapı direkleri altta kalır)
	Dorse->SpanzetGoster(false);
	Dorse->KasaKok->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	KvVincSes(1);
	if (!KvTakoz.Num())
		for (int32 k = 0; k < 6; ++k)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(KvVinc);
			C->SetStaticMesh(G->Cube); C->SetMaterial(0, G->Mat(FLinearColor::FromSRGBColor(FColor(0x8a, 0x62, 0x36)), 5, 0.85f)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetupAttachment(KvVinc->GetRootComponent()); C->RegisterComponent(); KvTakoz.Add(C);
		}
	for (int32 k = 0; k < KvTakoz.Num(); ++k)
	{
		// istif yerinde her paletin altına iki ahşap takoz
		const float X = (k / 2 - 1) * 3.6f + (k % 2 ? 0.6f : -0.6f);
		KvTakoz[k]->SetWorldLocationAndRotation(FVector(KvInB.X, KvInB.Y, (H->SekiZ + 0.1f) * 100.f) + FRotator(0, KvInYaw1, 0).RotateVector(FVector(X * 100.f, 0, 0)), FRotator(0, KvInYaw1, 0));
		KvTakoz[k]->SetWorldScale3D(FVector(0.2f, 2.f, 0.2f)); KvTakoz[k]->SetVisibility(true);
	}
	KvVinc->Yonel(KvInA, 0.f);
	KvHalatBasla();
	KvIndirTick(0.f, false);
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) if (KvDroneKam) PC->SetViewTarget(KvDroneKam);
	KameraKes();
	UE_LOG(LogTemp, Warning, TEXT("KERVAN indirme basladi: yatay %.1f m, vince %.1f / %.1f m (erisim 34 m), aci %.0f -> %.0f"), FVector::Dist2D(KvInA, KvInB) / 100.f,
		FVector::Dist2D(KvInA, KvVinc->GetActorLocation()) / 100.f, FVector::Dist2D(KvInB, KvVinc->GetActorLocation()) / 100.f, KvInYaw0, KvInYaw1);
}

void ATurOyun::KvVincIlerle(float Dt, bool bGaz, float Hiz)
{
	KvIndirT += Dt;
	if (KvIndirSonT < 0.f)
	{
		KvRuz = FMath::Clamp(KvRuz + (FMath::FRand() - 0.5f) * Dt * 6.f + FMath::Sin(KvIndirT * 0.5f) * Dt * 1.4f, 4.f, 14.5f);
		const bool bSert = KvRuz > 12.f, bBas = bGaz || bKvIndirOto;
		if (bKvIndirOto) KvIndirP = FMath::Min(1.f, KvIndirP + Dt * 0.5f);
		else if (bBas && !bSert) KvIndirP = FMath::Min(1.f, KvIndirP + Dt * Hiz);
		bKvIndirDur = bBas && bSert;
		if (bKvIndirDur && !bKvIndirOto) { ++KvIndirDurN; KvRuzT += Dt; if (KvRuzT > 1.2f) KvHasar = FMath::Min(100.f, KvHasar + Dt * 4.f); }   // sert rüzgârda zorlamak yükü hırpalar
		else KvRuzT = 0.f;
	}
}

void ATurOyun::KvVincKamera(const FVector& P, const FVector& Vinc, float Uz)
{
	// Klasik montaj kamerası: yük ile istif yerini birlikte kadraja alır, taşıma hattına dik yandan, yavaşça salınır
	static const bool bHalF = bOto && (FParse::Param(FCommandLine::Get(), TEXT("KvHalatFoto")) || FParse::Param(FCommandLine::Get(), TEXT("KvIsciFoto")));   // deneme: kamera görevlinin yanında (KvHalatTick)
	if (KvDroneKam && bKvEkipFoto)
	{
		// deneme karesi (k28i): kule tabanındaki montaj ekibi ve işaretçi, saha girişinden yarım kuleye bakış
		const FVector2D D = H->SekiF, Rt(-D.Y, D.X), C = H->KvHedef + D * 26.f + Rt * 1.f, Hd = H->KvHedef + D * 44.f + Rt * 6.f;
		const FVector Cp(C.X * 100.f, C.Y * 100.f, (H->Z(C) + 3.2f) * 100.f), Hp(Hd.X * 100.f, Hd.Y * 100.f, (H->Z(Hd) + 1.6f) * 100.f);
		KvDroneKam->SetActorLocationAndRotation(Cp, (Hp - Cp).Rotation());
		return;
	}
	if (KvDroneKam && !bHalF)
	{
		const FVector Mr((P.X + KvInB.X) * 0.5f, (P.Y + KvInB.Y) * 0.5f, FMath::Max(P.Z, KvInB.Z) * 0.55f + FMath::Min(P.Z, KvInB.Z) * 0.45f);
		const FVector2D Ht = FVector2D(KvInB - KvInA).GetSafeNormal(); FVector2D N(-Ht.Y, Ht.X);
		if (FVector2D::DotProduct(N, FVector2D(Vinc - KvInA)) > 0.f) N = -N;   // vinç arkada kalsın
		N = N.GetRotated(FMath::RadiansToDegrees(FMath::Sin(KvIndirT * 0.05f) * 0.35f));
		FVector Cp(Mr.X + N.X * Uz * 100.f, Mr.Y + N.Y * Uz * 100.f, Mr.Z + (Uz * 0.1f + 4.f) * 100.f);
		Cp.Z = FMath::Max(Cp.Z, H->Z(FVector2D(Cp) / 100.f) * 100.f + 300.f);
		KvDroneKam->SetActorLocationAndRotation(Cp, (Mr + FVector(0, 0, 250.f) - Cp).Rotation());
	}
}

void ATurOyun::KvVincBitisSes()
{
	KvSesYukle(); KvTitre(30); KvVincSes(2);
	if (KvEdsSes.Num() && Efk()) UGameplayStatics::PlaySound2D(this, KvEdsSes[0], 0.6f, 1.12f * FMath::FRandRange(0.94f, 1.06f));
}

void ATurOyun::KvIndirTick(float Dt, bool bGaz)
{
	if (KvKule()) { KvMontajTick(Dt, bGaz); return; }
	// Klasik mtAdim
	if (!bKvIndir || !KvVinc || !Dorse || !Dorse->KasaKok) return;
	KvVincIlerle(Dt, bGaz, 0.24f);
	const float K = KvIndirP; const bool bSert = KvRuz > 12.f;
	auto E = [](float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); };
	const float A = E(K / 0.25f), B = E((K - 0.25f) / 0.5f), C = E((K - 0.75f) / 0.25f);   // kaldır · taşı · indir
	FVector P = FMath::Lerp(KvInA, KvInB, B); P.Z = K < 0.75f ? FMath::Lerp(KvInA.Z, KvInH, A) : FMath::Lerp(KvInH, KvInB.Z, C);
	const float Sal = (bSert ? 0.09f : 0.035f) * KvRuz * FMath::Min(A, 1.f - C) * 100.f;   // rüzgârda yük sallanır
	P.X += FMath::Sin(KvIndirT * 1.3f) * Sal; P.Y += FMath::Cos(KvIndirT * 1.1f) * Sal * 0.6f;
	const float Yw = FMath::Lerp(KvInYaw0, KvInYaw1, B); const FRotator R(0, Yw, 0);
	Dorse->KasaKok->SetWorldLocationAndRotation(P - R.RotateVector(FVector(-600.f, 0, 244.f)), R);
	const bool bAsili = KvIndirSonT < 0.f;
	static const float Kx[3] = { 3.6f, 0.f, -3.6f };
	const FVector Hk = P + FVector(0, 0, GKvKasaUst + AKvVinc::KancaUst);
	KvVinc->Yonel(Hk, Dt);
	KvVinc->Aski(P, Yw, Kx, 3, 65.f, bAsili);
	KvHalatTick(P + R.RotateVector(FVector(-436.f, 0, -20.f)), Dt);   // kasa dizisinin arka ucu
	KvVinc->Kanca(Hk + FVector(0, 0, bAsili ? 0.f : FMath::Min(1.f, 1.4f - KvIndirSonT) * 200.f));
	KvVincKamera(P, KvVinc->GetActorLocation(), FMath::Clamp(FVector::Dist(P, KvInB) / 100.f * 0.8f + 9.2f * 0.65f, 24.f, 96.f));
	if (KvIndirSonT >= 0.f) { KvIndirSonT -= Dt; if (KvIndirSonT < 0.f) { bKvIndir = false; KvSonuc(); } return; }
	if (KvIndirP >= 1.f)
	{
		bKvIndirPrim = !bKvIndirOto;   // Klasik G.ext k_indirme +1.000 (operatöre bırakılmadıysa)
		KvIndirSonT = 1.4f; bKvIndirDur = false;
		KvToastGoster(T(TEXT("İndirme tamam: yük istif sahasında"), TEXT("Offload done: load on the laydown area")), FLinearColor::FromSRGBColor(FColor(0x8f, 0xf0, 0xa4)), 3.f);
		KvVincBitisSes();
		UE_LOG(LogTemp, Warning, TEXT("KERVAN indirme tamam: %.1f sn, operator %d, prim %d, ruzgar %.1f, durma karesi %d, yuk hasari %.1f, istif sapmasi %.2f m"), KvIndirT, bKvIndirOto ? 1 : 0, bKvIndirPrim ? 1 : 0, KvRuz, KvIndirDurN, KvHasar, FVector::Dist(P, KvInB) / 100.f);
	}
}

void ATurOyun::KvSonuc()
{
	// Klasik showReport: Sefer Raporu (KvRaporla); kamera tıra döner
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetViewTarget(Ben.A);
	KameraOtur();
	Sonuc = 5; Faz = ETurFaz::Son; if (CarpW) CarpW->Hit2 = 1.f;
	KvRaporla();
}

void ATurOyun::KvYukTick(float Dt, float Gaz, float Darbe)
{
	// Klasik driveLogic: Kariyer'de yük bağlandıktan sonra yük hasarı (G.dmg) ve yakılan motorin (yakitLogic).
	// Rüzgârın yanal ivmesi (windLat) ve kanat sürtmesi (t_scrape) Modern'de henüz yok.
	if (Arac != 2 || KvSeferN <= 0 || !bKvBagli || bKvDrone || bKvIndir || Dt <= 0.f || H->DugS.Num() < 2) return;
	const float Hiz = FMath::Abs(Ben.Hiz), Yol = H->DugS.Last();
	const FTCHARToUTF8 Tip(*KvIs);
	KvYol += Hiz * Dt;
	if (Hiz > 0.3f) KvLitre += KvRapor::Yakim(Hiz * Dt, Yol, 105.0, Tip.Get(), Gaz > 0.05f);   // Klasik REAL_KM.marmara = 105
	float Ek = 0.f;
	auto Uyar = [this](const FString& M, FLinearColor C, float Sn) { if (KvUyariT > 0.f) return false; KvToastGoster(M, C, Sn); KvUyariT = 2.5f; return true; };
	const FLinearColor Turuncu = FLinearColor::FromSRGBColor(FColor(255, 179, 107)), Kirmizi = FLinearColor::FromSRGBColor(FColor(255, 138, 127));
	// yoldan çıkma (v.off): liman ve saha çevresi sayılmaz (yardMask, siteMask)
	const float Sp = RotaS(Ben.P);
	if (Hiz > 2.f && Sp > 40.f && FVector2D::Distance(Ben.P, KvHedef) > 45.f && H->YolUzakligi(Ben.P) > 1.5f)
	{
		Ek += Hiz * 0.045f * Dt;
		if (Uyar(T(TEXT("Yol dışı! Yük sarsılıyor"), TEXT("Off road! Cargo shaking")), Turuncu, 2.f)) KvTitre(40);
	}
	// viraj: süzülmüş yanal ivme yükün sınırını aşınca (v.lat = hız × dönüş hızı)
	const float Lat = FMath::Abs(FMath::DegreesToRadians(Ben.Egim));
	KvLatS += (Lat - KvLatS) * FMath::Min(1.f, Dt * 2.2f);
	const float Lim = (KvIs == TEXT("kule") || KvIs == TEXT("aktarma")) ? 3.f : (KvIs == TEXT("kanat") || KvIs == TEXT("hub")) ? 3.2f : KvIs == TEXT("nasel") ? 2.8f : 3.6f;
	if (KvLatS > Lim)
	{
		Ek += (KvLatS - Lim) * 1.8f * Dt;
		const int32 Guv = FMath::Max(15, FMath::FloorToInt(Hiz * FMath::Sqrt(Lim / KvLatS) * 0.9f * 3.6f / 5.f) * 5);
		Uyar(T(TEXT("Viraj çok hızlı, yük kayıyor! {v} altına yavaşla"), TEXT("Too fast for this bend, cargo is shifting! Slow below {v}")).Replace(TEXT("{v}"), *FString::Printf(TEXT("%d %s"), Guv, *T(TEXT("km/sa"), TEXT("km/h")))), Turuncu, 2.4f);
	}
	if (Gaz < -0.05f && Ben.Hiz > 16.f)
	{
		Ek += 0.25f * Dt;
		Uyar(T(TEXT("Sert fren, yük öne kayıyor! Freni erken ve yumuşak bas"), TEXT("Hard braking, cargo slides forward! Brake earlier and gently")), Turuncu, 2.f);
	}
	// sabit engele çarpma (engel): darbe > 1,5 m/s ise darbe × 1,6; aynı temas bir kez sayılır
	KvCarpBek -= Dt;
	if (Darbe > 1.5f && KvCarpBek <= 0.f)
	{
		Ek += Darbe * 1.6f; KvCarpBek = 0.6f;
		KvTitre(FMath::RoundToInt(18.f + FMath::Min(1.f, 0.18f + Darbe * 0.16f) * 50.f));   // his.js: HIS.vur(0,18 + d/10)
		Uyar(T(TEXT("Çarpışma! Yük sarsıldı"), TEXT("Collision! Cargo jolted")), Kirmizi, 2.f);
	}
	KvHasar = FMath::Min(100.f, KvHasar + Ek);
}

FString ATurOyun::KvTl(double X)
{
	// Klasik fmt: 1.234 (tr-TR binlik nokta); motor yazı tipinde ₺ yok, "TL" yazılır
	const FString R = FString::Printf(TEXT("%lld"), (int64)FMath::Abs(FMath::RoundToDouble(X)));
	FString O;
	for (int32 i = 0; i < R.Len(); ++i) { if (i && (R.Len() - i) % 3 == 0) O += TEXT("."); O += R[i]; }
	return O + TEXT(" TL");
}

FString ATurOyun::KvDk(float Sn)
{
	// Klasik mmss
	const float A = FMath::Abs(Sn);
	return FString::Printf(TEXT("%s%d:%02d"), Sn < 0.f ? TEXT("-") : TEXT(""), (int32)A / 60, (int32)A % 60);
}

void ATurOyun::KvRaporla()
{
	// Klasik showReport: ücret, masraf, hasar kesintisi, sigorta, gecikme, ceza, prim, net ve yıldız (hesap KervanRapor.h, Klasik'le sınanır)
	const FTCHARToUTF8 Tip(*KvIs);
	const double F = KvUcret;
	KvRapor::FKalem L[KvRapor::KalemSay];
	int32 N = KvRapor::Masraf(F, Tip.Get(), true, L, !KvDeneme());   // yol düzenlemesi protokolü: Marmara listede (DUZ_REG)
	const double Mz = KvRapor::Elli(KvLitre * KvRapor::DizelTl);
	if (Mz > 0) L[N++] = { KvRapor::Yakit, -Mz };
	if (KvEtutTl > 0) L[N++] = { KvRapor::Etut, -KvEtutTl };
	if (KvAcilTl > 0) L[N++] = { KvRapor::EtutAcil, -KvAcilTl };
	if (bKvIndirPrim) L[N++] = bKvMontaj ? KvRapor::FKalem{ KvRapor::Montaj, 2500 } : KvRapor::FKalem{ KvRapor::Indirme, 1000 };   // Klasik G.ext (yakıttan sonra)
	const int32 Isn = KvDeneme() ? (int32)FMath::CountBits(KvDsIs) : 0; if (Isn) L[N++] = { KvRapor::Deneme, Isn * 1500.0 };   // Klasik k_dsPrim
	double Cs = 0; for (int32 i = 0; i < N; ++i) Cs += L[i].Tl;
	const KvRapor::FSonuc R = KvRapor::Hesapla(F, KvKotu, KvHasar, KvTeslimSure, KvSureSinir, KvCeza, KvTiket, Cs);
	static const TCHAR* KTr[] = { TEXT("Liman çıkış belgesi (ordino) ve irsaliye"), TEXT("Antrepo ve elleçleme"), TEXT("KGM özel yük taşıma izin belgesi"), TEXT("Karayolu kullanım bedeli"), TEXT("Yol düzenlemesi protokolü (teminat ve kontrollük)"), TEXT("Teleskopik dorse kirası"), TEXT("Modüler taşıyıcı (SPMT) kirası"), TEXT("Motorin"), TEXT("Vinçle indirme primi"), TEXT("Montaj primi"), TEXT("Yol düzenleme (güzergâh etüdü)"), TEXT("Acil yol düzenleme"), TEXT("Deneme sürüşü primi ({n} engel)") };
	static const TCHAR* KEn[] = { TEXT("Port release order and waybill"), TEXT("Bonded storage and handling"), TEXT("Abnormal load road permit"), TEXT("Road use fee"), TEXT("Road modification protocol (deposit and supervision)"), TEXT("Telescopic trailer rent"), TEXT("Modular trailer (SPMT) rent"), TEXT("Diesel"), TEXT("Crane offload bonus"), TEXT("Assembly bonus"), TEXT("Road works (route survey)"), TEXT("Emergency road works"), TEXT("Dummy run bonus ({n} obstacles)") };
	KvRaporS.Reset();
	auto Ekle = [this](const FString& A, const FString& B, uint8 Renk) { KvRaporS.Add({ A, B, Renk }); };   // Renk 1 kötü, 2 iyi (Klasik neg, pos)
	auto Eksi = [](double X) { return TEXT("-") + KvTl(X); };
	auto Arti = [](double X) { return TEXT("+") + KvTl(X); };
	const FString Sifir = TEXT("0 TL"), Yok = TEXT("—");
	Ekle(T(TEXT("Teslim süresi"), TEXT("Delivery time")), KvDk(KvTeslimSure) + TEXT(" / ") + KvDk(KvSureSinir), KvTeslimSure > KvSureSinir ? 1 : 0);
	const int32 Dy = FMath::RoundToInt(100.f - KvHasar);
	Ekle(T(TEXT("Yük durumu"), TEXT("Cargo condition")), bTr ? FString::Printf(TEXT("%%%d"), Dy) : FString::Printf(TEXT("%d%%"), Dy), KvHasar > 4.f ? 1 : 2);
	Ekle(T(TEXT("Navlun bedeli"), TEXT("Freight fee")), KvTl(F), 0);
	for (int32 i = 0; i < N; ++i) Ekle(T(KTr[L[i].Ad], KEn[L[i].Ad]).Replace(TEXT("{n}"), *FString::FromInt(Isn)), L[i].Tl > 0 ? Arti(L[i].Tl) : Eksi(L[i].Tl), L[i].Tl > 0 ? 2 : 1);
	Ekle(T(TEXT("Hasar kesintisi"), TEXT("Damage deduction")), R.Hasar > 0 ? Eksi(R.Hasar) : Sifir, R.Hasar > 0 ? 1 : 0);
	Ekle(T(TEXT("Sigorta tazminatı"), TEXT("Insurance payout")), R.Sigorta > 0 ? Arti(R.Sigorta) : Yok, R.Sigorta > 0 ? 2 : 0);
	Ekle(T(TEXT("Gecikme cezası"), TEXT("Late penalty")), R.Gecikme > 0 ? Eksi(R.Gecikme) : Sifir, R.Gecikme > 0 ? 1 : 0);
	Ekle(T(TEXT("Trafik cezası"), TEXT("Traffic fine")), KvCeza ? Eksi(KvCeza) + FString::Printf(TEXT(" (%d)"), KvTiket) : Sifir, KvCeza ? 1 : 0);
	Ekle(T(TEXT("Kusursuz teslim primi (hasarsız, cezasız)"), TEXT("Clean delivery bonus (no damage, no fines)")), R.Prim > 0 ? Arti(R.Prim) : Yok, R.Prim > 0 ? 2 : 0);
	Ekle(T(TEXT("Net kazanç"), TEXT("Net earnings")), (R.Net < 0 ? TEXT("-") : TEXT("")) + KvTl(R.Net), R.Net < 0 ? 1 : 2);
	KvYildiz = R.Yildiz;
	KvRaporNot = !KvKotu ? T(TEXT("Drone raporu temiz. Bir sonraki sefer seni bekliyor."), TEXT("Drone report is clean. The next job is waiting."))
		: R.Sigorta > 0 ? T(TEXT("Drone kayıtları hasarı belgeledi. Kesinti navlundan düşüldü; muafiyeti aşan kısmın bir bölümünü sigorta karşıladı."), TEXT("The drone footage documented the damage. The deduction came off the freight; insurance covered part of the amount above the deductible."))
		: T(TEXT("Drone kayıtları hasarı belgeledi. Kesinti navlundan düşüldü; tutar sigorta muafiyetinin altında kaldığı için sigorta ödeme yapmadı."), TEXT("The drone footage documented the damage. The deduction came off the freight; the amount stayed below the insurance deductible, so insurance paid nothing."));
	// kayıt: yıldız en iyisiyle kalır, net (zarar da) toplam kazanca, sürülen yol toplam km'ye
	if (KvDeneme()) bKvDs = true;   // sefer sayılmaz (Klasik sonRapor: delete SAVE.done)
	else { uint8& Yl = KvBitti.FindOrAdd(KvSeferN); Yl = FMath::Max<uint8>(Yl, (uint8)KvYildiz); }
	KvPara += (int64)R.Net; KvKm += KvYol / 1000.f;
	Kaydet();
	// teslim ödülü (his.js): hasarsız ve cezasızsa yazar kasa, değilse para sesi
	KvSesYukle();
	const TArray<USoundBase*>& Od = (KvHasar < 0.5f && !KvTiket) ? KvKasaS : KvParaS;
	if (Od.Num() && Efk()) UGameplayStatics::PlaySound2D(this, Od[FMath::RandHelper(Od.Num())], 0.8f, FMath::FRandRange(0.94f, 1.06f));
	UE_LOG(LogTemp, Warning, TEXT("KERVAN rapor: sefer %d, navlun %.0f, masraf %.0f (motorin %.1f L), hasar %%%.1f isaret %d kesinti %.0f sigorta %.0f, sure %.0f/%.0f gecikme %.0f, ceza %d (%d), prim %.0f, net %.0f, yildiz %d; toplam %lld TL, %.2f km, biten %d, ses %d"),
		KvSeferN, F, Cs, KvLitre, KvHasar, KvKotu, R.Hasar, R.Sigorta, KvTeslimSure, KvSureSinir, R.Gecikme, KvCeza, KvTiket, R.Prim, R.Net, KvYildiz, KvPara, KvKm, KvBitti.Num(), Od.Num());
}

void ATurOyun::KvHalkaKur()
{
	// Klasik ring: RingGeometry(8, 9.2, 48), #6dff8c, yerden 0,35 m; ringBeam: isikSutunu(8.6, #6dff8c, .12), 26 m, tabanda parlak, yukarı silinir (kati.js)
	if (KvHalka || !H || !G) return;
	{
		TArray<FVector> V; TArray<int32> Tr; TArray<FVector> N; TArray<FVector2D> UV; TArray<FLinearColor> Cl; TArray<FProcMeshTangent> Tg;
		constexpr int32 Ks = 48;
		for (int32 k = 0; k <= Ks; ++k)
		{
			const float A = 2.f * PI * k / Ks;
			const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f);
			V.Add(D * 800.f); V.Add(D * 920.f); N.Add(FVector::UpVector); N.Add(FVector::UpVector); UV.Add(FVector2D(0, 0)); UV.Add(FVector2D(1, 0));
			if (k) { const int32 B = 2 * (k - 1); Tr.Append({ B, B + 2, B + 1, B + 1, B + 2, B + 3, B, B + 1, B + 2, B + 1, B + 3, B + 2 }); }   // iki yüzlü
		}
		KvHalka = NewObject<UProceduralMeshComponent>(H);
		KvHalka->SetupAttachment(H->GetRootComponent()); KvHalka->RegisterComponent();
		KvHalka->SetCastShadow(false); KvHalka->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		KvHalka->CreateMeshSection_LinearColor(0, V, Tr, N, UV, Cl, Tg, false);
		KvHalka->SetMaterial(0, G->Mat(FLinearColor::FromSRGBColor(FColor(0x6d, 0xff, 0x8c)), 1, 0.5f, 0.7f));   // Klasik opacity .85: beyaza patlamasın, yeşil okunsun
		KvHalka->SetVisibility(false);
	}
	if (UMaterialInterface* Ms = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/M_Isik.M_Isik")))
	{
		TArray<FVector> V; TArray<int32> Tr; TArray<FVector> N; TArray<FVector2D> UV; TArray<FLinearColor> Cl; TArray<FProcMeshTangent> Tg;
		constexpr int32 Ks = 40;
		for (int32 k = 0; k <= Ks; ++k)
		{
			const float A = 2.f * PI * k / Ks;
			const FVector D(FMath::Cos(A), FMath::Sin(A), 0.f);
			// Klasik alphaMap: tepede 0, %45 yükseklikte 0,33, tabanda 1 (canvas #000 → #555 → #fff)
			V.Add(D * 860.f - FVector(0, 0, 1300.f)); V.Add(D * 860.f); V.Add(D * 860.f + FVector(0, 0, 1300.f));
			for (int32 q = 0; q < 3; ++q) { N.Add(D); UV.Add(FVector2D((float)k / Ks, 1.f - q * 0.5f)); }
			Cl.Add(FLinearColor(1, 1, 1, 1)); Cl.Add(FLinearColor(0.33f, 0.33f, 0.33f, 1)); Cl.Add(FLinearColor(0, 0, 0, 1));
			if (k) { const int32 B = 3 * (k - 1); for (int32 q = 0; q < 2; ++q) Tr.Append({ B + q, B + q + 3, B + q + 1, B + q + 1, B + q + 3, B + q + 4 }); }
		}
		KvSutunM = UMaterialInstanceDynamic::Create(Ms, this);
		KvSutunM->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(FColor(0x6d, 0xff, 0x8c)));
		KvSutun = NewObject<UProceduralMeshComponent>(H);
		KvSutun->SetupAttachment(H->GetRootComponent()); KvSutun->RegisterComponent();
		KvSutun->SetCastShadow(false); KvSutun->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		KvSutun->CreateMeshSection_LinearColor(0, V, Tr, N, UV, Cl, Tg, false);
		KvSutun->SetMaterial(0, KvSutunM);
		KvSutun->SetVisibility(false);
	}
	else UE_LOG(LogTemp, Warning, TEXT("KERVAN halka: M_Isik yok, isik sutunu cizilmez"));
}

bool ATurOyun::KvAgirBak(const FVector2D& P, const FVector2D& Dk, float Ahead) const
{
	// Klasik trafficStep c.agir (HEAVY dışı yük): aracın arkasına (st = −c.dir) 0..min(60, ahead/2,2) rota adımı, 3'er adım bakar;
	// ±6 adımlık kirişler arası açı 0,16 rad'ı geçerse yol eğri, araç ağır yükteki gibi yavaş geçer
	if (H->Dug.Num() < 2 || H->DugS.Num() != H->Dug.Num()) return false;
	constexpr float Ad = 2.2f;
	FVector2D Dr; const float S0 = RotaS(P); RotaNokta(S0, &Dr);
	const float Sg = FVector2D::DotProduct(Dr, Dk) >= 0.f ? -1.f : 1.f;
	const int32 Km = FMath::Min(60, FMath::FloorToInt(Ahead / Ad));
	for (int32 k = 0; k <= Km; k += 3)
	{
		const float Sj = S0 + Sg * k * Ad;
		const FVector2D A = RotaNokta(Sj - 6.f * Ad), B = RotaNokta(Sj), D = RotaNokta(Sj + 6.f * Ad);
		const FVector2D U = B - A, V = D - B;
		if (FMath::Abs(FMath::Atan2(U.X * V.Y - U.Y * V.X, FVector2D::DotProduct(U, V))) > 0.16f) return true;
	}
	return false;
}

void ATurOyun::AracDegis(int32 Yeni)
{
	const int32 N = FMath::Max(1, Garaj.Num());
	Arac = ((Yeni % N) + N) % N;
	for (int32 i = 0; i < Garaj.Num(); ++i)
	{
		Garaj[i]->SetActorHiddenInGame(i != Arac);
		if (i != Arac) Garaj[i]->SetActorLocation(FVector(0, 0, -5000.f));
	}
	Ben.A = Garaj[Arac];
	Ben.A->SetActorLocationAndRotation(H->W(Ben.P), FRotator(0, Ben.Yaw, 0));
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetViewTarget(Ben.A);
	KameraOtur();   // gizli araçlar yerin altında bekler: kamera oradan süzülmesin
}

FVector2D ATurOyun::KontrolNoktasi(int32 I) const
{
	const int32 N = ParkurUzun(Parkur);
	return H->Dug[H->Nok(GParkur[Parkur][FMath::Clamp(I, 0, N - 1)])].P;
}

TArray<FVector2D> ATurOyun::YarisRotasi(int32 Den, int32 KnBas) const
{
	TArray<FVector2D> R;
	int32 Onceki = Den;
	for (int32 k = KnBas; k < ParkurUzun(Parkur); ++k)
	{
		const int32 Hd = H->Nok(GParkur[Parkur][k]);
		const TArray<int32> Yol = H->Rota(Onceki, Hd);
		for (int32 i = (R.Num() ? 1 : 0); i < Yol.Num(); ++i) R.Add(H->Dug[Yol[i]].P);
		Onceki = Hd;
	}
	return R;
}

void ATurOyun::Menuye()
{
	Faz = ETurFaz::Menu; Mola = 0; MolaMenuT = -1.0; bKvDortlu = false;
	KvDroneSifirla();
	if (bKervan && KvSeferN > 0)
	{
		// Kariyer seferinden menüye: Serbest'in tırı kanat taşır, saat oyuncunun seçtiğine döner
		KvSeferN = 0; KvIs = TEXT("kanat"); bKvBagli = true; if (DorseKanat) DorseKanat->KanatBos(false);
		for (ATurArac* Dr : { DorseKasa, DorseKule }) if (Dr) { Dr->SetActorHiddenInGame(true); Dr->SetActorLocation(FVector(0, 0, -5000.f)); }
		if (DorseKanat) Dorse = DorseKanat;
		if (KvSerbestSaat >= 0) { Saat = KvSerbestSaat; KvSerbestSaat = -1; H->SaatAyarla(Saat); for (ATurArac* A : Tumu) if (A) A->FarAyar(Saat); }
	}
	// vitrin: Galata Köprüsü'nün Eminönü ucu, Yeni Cami arkada
	if (bKervan)
	{
		// Kervan: araç yol kenarındaki banketde park eder; trafik şeritten geçer, araca girmez (Emre 7 Ara: "arabalar içimizden geçiyor")
		const int32 k = FMath::Min(H->KvDug(6), H->Dug.Num() - 2);
		const FVector2D D = (H->Dug[k + 1].P - H->Dug[k].P).GetSafeNormal();
		Ben.P = H->Dug[k].P + Sag(D) * 7.5f; Ben.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)) - 12.f; Ben.V = FVector2D::ZeroVector; Ben.Hiz = 0.f;
	}
	else
	{
		const FVector2D D = H->Yon(H->Nok(1), H->Nok(2));
		Ben.P = H->Dug[H->Nok(1)].P + Sag(D) * 3.f; Ben.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); Ben.V = FVector2D::ZeroVector; Ben.Hiz = 0.f;
	}
	Ben.A = Garaj[Arac];
	Ben.A->SetActorLocationAndRotation(H->W(Ben.P), FRotator(0, Ben.Yaw, 0));
	for (FTurSurucu& Rk : Rakip) Rk.A->SetActorHiddenInGame(true);
	Aranma = 0.f;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->bShowMouseCursor = true; PC->SetViewTarget(Ben.A); }
	KameraOtur();
}

void ATurOyun::KameraOtur()
{
	// araç ışınlandı: yay kolunun gecikmesi eski konumdan (denizden) süzülmesin, ilk kare aracı göstersin (Emre 7 Ara)
	if (!Ben.A || !Ben.A->Kol) return;
	Ben.A->Kol->bEnableCameraLag = false; Ben.A->Kol->bEnableCameraRotationLag = false;
	KolBekle = 3;
	KameraKes();   // hareket bulanıklığı ve TAA geçmişi eski konumdan sürüklenmesin (Issue #7)
}

void ATurOyun::KameraKes()
{
	if (UWorld* Wd = GetWorld()) if (APlayerController* Pc = Wd->GetFirstPlayerController()) if (Pc->PlayerCameraManager) Pc->PlayerCameraManager->SetGameCameraCutThisFrame();
}

void ATurOyun::Basla()
{
	// gün batımı ve gecede oyuncunun farları yolu aydınlatır
	if (Ben.A) Ben.A->FarAyar(Saat);
	Mola = 0; MolaMenuT = -1.0;
	Sonuc = 0; Sure = 0.f; Kn = 1; Aranma = 0.f; KacisT = 0.f; YakalanmaT = 0.f; Kazalar = 0; GeriSay = Mod >= 1 ? 3.f : 0.f; Limit = 0.f; SonSimge = -1;
	for (FTurSurucu& P : Polis) { P.Durum = 0; P.Sersem = 0.f; }
	if (Mod == 0)
	{
		const FVector2D D = H->Yon(H->Nok(1), H->Nok(2));
		Ben.P = H->Dug[H->Nok(1)].P + D * 10.f + Sag(D) * 3.f;
		Ben.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
		for (FTurSurucu& Rk : Rakip) Rk.A->SetActorHiddenInGame(true);
		if (bKervan)
		{
			// görev: ekip aracı saha girişine, servis aracı arızalı türbine (son kısım arazi)
			KvHedef = Arac == 1 ? H->KvTurbin : H->KvHedef;
			KvSabit = 0.f; bKvSeritBekle = false; KvLimit = 30; KvMHizT = KvHizSn = KvMerkezBek = 0.f; KvEdsBit = 0; KvCeza = 0; KvTiket = 0; KvHasar = 0.f; bKvKisaOk = bKvKisaH = false; KvKisaB = 0.f; KvYol = 0.f; KvLitre = 0.0; KvCarpBek = 0.f; KvYildiz = 0; KvRaporS.Reset();
			KvSureSinir = H->DugS.Num() ? (float)KvRapor::SureSiniri(H->DugS.Last(), FTCHARToUTF8(*KvIs).Get(), 0, !KvDeneme(), KvYasalSure()) : 0.f;   // Klasik G.deadline
			if (KvSeferN > 0) UE_LOG(LogTemp, Warning, TEXT("KERVAN sure: sefer %d %s, yasal hizda %.0f sn, Klasik formulu %.0f, sinir %.0f"), KvSeferN, *KvIs, KvYasalSure(), H->DugS.Num() ? KvRapor::SureSiniri(H->DugS.Last(), FTCHARToUTF8(*KvIs).Get(), 0, !KvDeneme()) : 0., KvSureSinir);
			 for (FTurSurucu& Tf : Trafikler) { Tf.bKaza = false; Tf.KazaT = 0.f; Tf.bFren = Tf.bKorna = false; KvTrafikKapat(Tf); } KvTrT = 3.f; KvDoganN = KvAktifEnCok = KvAyniN = 0; /* Klasik resetGame: TRAF.forEach(c.on = false), G.trT = 3 */ KvKornaN = 0; KvTitreN = 0; KvEdsN = 0; KvAsimT = KvUyariT = KvLatS = KvKonf = KvKonfV = KvToastT = 0.f; KvSonS = -1.f;
			for (UTextRenderComponent* Tx : H->KvEdsYazi) if (Tx) Tx->SetText(FText::FromString(T(TEXT("EDS · Hız kontrolü"), TEXT("Speed camera"))));
			KanatHasar = 0; HasarBekle = 0.f; TelBekle.Reset(); KvVirS = -1e9f; TelGenel = 3.f; TelSes = 0.f; bTelSantiye = bTelTeslim = false; Altyazi.Reset(); EskortS = EskortBS = -1.f; bKvVardi = false; KvTeslimSure = -1.f; KvDroneSifirla();
			// yük: Kariyer'de seferin yükü (KvSeferBaslat), Serbest'te tır kanat taşır; Kariyer'de yük spanzetle bağlanmadan yola çıkılmaz
			if (KvSeferN <= 0) KvIs = TEXT("kanat");
			bKvBagli = KvSeferN <= 0; KvBagliUyariT = 0.f;
			Dorse = (KvIs == TEXT("kasa") && DorseKasa) ? DorseKasa : (KvKule() && DorseKule) ? DorseKule : DorseKanat;
			for (ATurArac* Dr : { DorseKanat, DorseKasa, DorseKule }) if (Dr && Dr != Dorse) { Dr->SetActorHiddenInGame(true); Dr->SetActorLocation(FVector(0, 0, -5000.f)); }
			for (ATurArac* Dr : { DorseKasa, DorseKule }) if (Dr) Dr->SpanzetGoster(bKvBagli);
			KvSahaKur(); KvKapiSifirla();
			if (Arac == 2 && KvAgirYuk()) { TelGenel = 0.f; TelsizSoyle(TEXT("konvoy"), 99999.f); TelGenel = 12.f; }
			FVector2D D0; const FVector2D P0 = RotaNokta(H->KvBasS, &D0);
			Ben.P = P0 + Sag(D0) * 2.3f; Ben.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D0.Y, D0.X));
			DorseTh = FMath::Atan2(D0.Y, D0.X);
		}
		if (bOto) { Ben.Rota.Reset(); if (bKervan) { for (const FTurDugum& Dg : H->Dug) Ben.Rota.Add(Dg.P); } else for (int32 n : H->Rota(H->Nok(1), H->Nok(26))) Ben.Rota.Add(H->Dug[n].P); Ben.Ri = bKervan ? H->KvBasRi() : 1; }
	}
	else
	{
		const int32 Bs = H->Nok(GParkur[Parkur][0]);
		const TArray<FVector2D> R = YarisRotasi(Bs, 1);
		const FVector2D D = (R.Num() > 1 ? (R[1] - R[0]) : FVector2D(1, 0)).GetSafeNormal();
		const FVector2D Rt = Sag(D);
		Ben.P = H->Dug[Bs].P + Rt * 3.f; Ben.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
		Ben.Rota = R; Ben.Ri = 1;
		if (Mod == 2)
		{
			// süreli: rakip yok; süre rota uzunluğuna göre (ortalama ~80 km/sa) + pay
			float L = 0.f; for (int32 i = 1; i < R.Num(); ++i) L += FVector2D::Distance(R[i - 1], R[i]);
			Limit = FMath::RoundToFloat(L / 22.f + 12.f);
		}
		for (int32 i = 0; i < Rakip.Num(); ++i)
		{
			FTurSurucu& Rk = Rakip[i];
			Rk.P = H->Dug[Bs].P - D * (8.f + i * 7.f) + Rt * (i % 2 ? 3.f : -3.f); Rk.Yaw = Ben.Yaw; Rk.V = FVector2D::ZeroVector;
			Rk.Rota = R; Rk.Ri = 1; Rk.Kn = 1; Rk.bBitti = false; Rk.Sure = 0.f;
			Rk.A->SetActorHiddenInGame(Mod != 1);
			if (Mod != 1) Rk.P = FVector2D(-9000.f, -9000.f);
		}
	}
	Ben.V = FVector2D::ZeroVector; Ben.Hiz = 0.f;
	Faz = ETurFaz::Oyun;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->bShowMouseCursor = false; PC->SetViewTarget(Ben.A); }
	KameraOtur();
}

void ATurOyun::Bas(int32 Id)
{
	if (KvEtutAcikP() && Id >= 200 && Id < 232) { KvEtutBas(Id - 200); return; }   // etüt satırı; Ayarlar'dan önce, numaraları aynı
	if (AyarBas(Id)) return;
	if (bKervan && (Id == 11 || Id == 12 || (Id >= 50 && Id <= 53) || Id == 21)) return;   // Kervan Yolu: tek görev modu, öğle
	switch (Id)
	{
	case 1: bTr = true; Faz = ETurFaz::Menu; Kaydet(); KvDilYaz(); break;
	case 2: bTr = false; Faz = ETurFaz::Menu; Kaydet(); KvDilYaz(); break;
	case 10: Mod = 0; break;
	case 11: Mod = 1; break;
	case 12: Mod = 2; break;
	case 40: AracDegis(Arac - 1); Kaydet(); break;
	case 41: AracDegis(Arac + 1); Kaydet(); break;
	case 50: case 51: case 52: case 53: Parkur = Id - 50; if (Mod == 0) Mod = 1; break;
	case 20:
		if (bKervan && KvSekme == 1) { if (KvOynanir(KvSiradaki())) KvSeferBaslat(KvSiradaki()); break; }
		KvSeferN = 0; Basla(); break;
	case 100: if (KvSpanzetDugme()) KvSpanzet(); break;   // Klasik #act: SPANZET BAĞLA
	case 121: KvKisaGec(); break;   // Klasik kisaB: Yola devam
	case 118: if (bKvBelge && KvEtutVar()) { bKvEtutP = true; KvEtKay = 0.f; } break;   // evrak → güzergâh etüdü
	case 119: bKvEtutP = false; break;
	case 122: if (KvDenemeAcik() && !bKvDs && Faz == ETurFaz::Menu) KvSeferBaslat(KvDsN); break;   // Klasik dsB: DENEME SÜRÜŞÜNE ÇIK
	case 123: KvDenemeIsaret(); break;   // Klasik #act: İŞARETLE
	case 120: KvAcilCagir(); break;   // Klasik #act: ACİL EKİP ÇAĞIR
	case 116: KvKesifBasla(); break;   // Klasik #kesB
	case 117: KvKesifBitir(); break;   // Klasik Atla
	case 115: KvBelgeOde(); break;   // Klasik docsOk: ÖDE VE BELGELERİ AL
	case 103: if (bKvIndir && !bKvIndirOto && KvIndirSonT < 0.f) bKvIndirOto = true; break;   // Klasik mtAtla: OPERATÖRE BIRAK (primsiz, kendiliğinden)
	case 113: KvBenKorna(); break;    // Klasik #bHorn
	case 114: KvDortluBas(); break;   // Klasik #bHaz
	case 110: case 111: case 112: KvDestekBas(Id - 110); break;   // Klasik #adas: ŞERİT, SABİT, LİMİT
	case 101: if (KvTeslimDugme()) KvTeslim(); break;    // Klasik #act: TESLİM ET (startDrone)
	case 30: Basla(); break;
	case 102:
	{
		// Klasik rNext: sıradaki sefer; Modern'de kurulmadıysa kariyer kartına dönülür (kart durumu dürüstçe yazar)
		const int32 Sn = KvSiradaki(); Menuye(); KvSekme = 1; Kaydet();
		if (KvOynanir(Sn)) KvSeferBaslat(Sn);
		break;
	}
	case 70: KvSekme = 0; Kaydet(); break;
	case 71: KvSekme = 1; Kaydet(); break;
	case 60: BolumAc(true); break;
	case 61: BolumAc(false); break;
	case 62: Kaydet(); UGameplayStatics::OpenLevel(this, FName(TEXT("/Engine/Maps/Entry")), true, TEXT("game=/Script/AyazUnreal.AyazGameMode")); return;
	case 21: Saat = (Saat + 1) % 3; H->SaatAyarla(Saat); for (ATurArac* A : Tumu) if (A) A->FarAyar(Saat); break;
	case 31: Menuye(); break;
	// mola (Klasik #pause): Devam · Yeniden Başla · Aracı yola çıkar · Ayarlar · Ana Menü
	case 85: MolaAc(); break;
	case 80: if (Mola == 0) break; Mola = MolaDon; MolaDon = 0; MolaMenuT = -1.0; if (Mola == 4) break; if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->bShowMouseCursor = bKvBelge || bKvKesif; break;
	case 81: if (Faz == ETurFaz::Oyun) Basla(); break;
	case 82: if (bKervan && Faz == ETurFaz::Oyun && Mola == 1) { Bas(80); if (Mola == 0) Kurtar(); } break;   // aktarma ekranında tır zaten yolda
	case 84: if (Faz == ETurFaz::Oyun && Mola == 1) { Mola = 2; AyTaslak.Reset(); bAySoru = false; AyKay = 0.f; AyOdak = -1; } break;
	// Nasıl Oynanır (Klasik openHelp/hClose): moladan (pHelp) ya da ayarlardan (sHelp) açılır, Kapat geldiği ekrana döner
	case 87: if (Mola == 1 || Mola == 2) { YardimDon = Mola; Mola = 3; YardimKay = 0.f; } break;
	case 88: if (Mola == 3) Mola = YardimDon == 1 && Faz == ETurFaz::Oyun ? 1 : 2; break;
	case 86:
	{
		// Ana Menü: sürmekte olan sefer kaybolur, iki dokunuşla onay (ilk dokunuşta yazı "Emin misin?" olur, 4 sn geçerli)
		const double Sm = FPlatformTime::Seconds();
		if (MolaMenuT < 0.0 || Sm - MolaMenuT > 4.0) { MolaMenuT = Sm; break; }
		if (Sm - MolaMenuT < 0.35) break;   // aynı dokunuş iki kez gelmesin (dokunma + fare öykünmesi)
		Kaydet(); Menuye();
		break;
	}
	// ayarlar (Klasik #setp): menüden ya da moladan açılır
	case 90: if (Faz == ETurFaz::Menu) { Mola = 2; AyTaslak.Reset(); bAySoru = false; AyKay = 0.f; AyOdak = -1; } break;
	case 91:
		if (bAySoru) { bAySoru = false; AyOdak = AyOdakE; break; }   // Esc soruyu kapatır; odak soruya gelmeden önceki yerine döner
		if (AyarDegisen() > 0) { bAySoru = true; AyOdakE = AyOdak == 91 ? -1 : AyOdak; AyOdak = AyOdak >= 0 ? 404 : -1; break; }   // odak görünürse Kaydet'e geçer
		AyTaslak.Reset(); AySonuc = 0.f; Mola = Faz == ETurFaz::Oyun ? 1 : 0; break;
	case 92: bSes = !bSes; SesUygula(); AyarKaydet(); break;
	case 93:
		bTelsiz = !bTelsiz; AyarKaydet();
		if (bTelsiz && bKervan) { TelGenel = TelSes = 0.f; TelBekle.Remove(TEXT("acik")); TelsizSoyle(TEXT("acik"), 60.f); }   // Klasik: açılınca "Önümüz temiz" çalar
		break;
	case 94: bRadyo = !bRadyo; RadyoYazi = 3.f; SesUygula(); AyarKaydet(); break;
	case 95: bHis = true; AyarKaydet(); KvTitre(20); break;   // Klasik his.js: açılınca titre(.4), hafif
	case 96: bHis = false; AyarKaydet(); break;
	case 104: case 105: case 106: case 107: case 108: YaziB = Id - 104; AyarKaydet(); break;   // Yazı boyutu
	case 97: case 98:
		bTr = Id == 97; Kaydet(); KvDilYaz();
		break;
	default: break;
	}
}

void ATurOyun::MolaAc()
{
	// Klasik pauseGame: yalnız oyun sırasında; girişler sıfırlanır, oyun adımı durur (Tick'te Mola > 0 iken sürüş, trafik, sayaçlar işlemez)
	if (Faz != ETurFaz::Oyun || (Mola != 0 && Mola != 4)) return;
	MolaDon = Mola; Mola = 1; MolaMenuT = -1.0; ++MolaN;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->bShowMouseCursor = true;
	UE_LOG(LogTemp, Log, TEXT("KERVAN mola acildi (%d)"), MolaN);
}

void ATurOyun::Kurtar()
{
	// Klasik rescue(): rotanın en yakın noktası (2..N-3), kendi şeridine (LANE 2,3 m), rota yönüne bakar; hız 0, dorse düz; "Araç yola çıkarıldı"
	if (!H || H->Dug.Num() < 6 || bKvDrone || bKvIndir) return;   // drone taraması sürerken tır yerinden oynatılmaz (işaretler yükün üstünde kalır)
	int32 Bi = 0; float Bd = 1e18f;
	for (int32 i = 0; i < H->Dug.Num(); ++i) { const float d = FVector2D::DistSquared(H->Dug[i].P, Ben.P); if (d < Bd) { Bd = d; Bi = i; } }
	const int32 i = FMath::Clamp(Bi, 2, H->Dug.Num() - 3);
	const FVector2D D = (H->Dug[i + 1].P - H->Dug[i].P).GetSafeNormal();
	Ben.P = H->Dug[i].P + Sag(D) * 2.3f; Ben.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
	Ben.V = FVector2D::ZeroVector; Ben.Hiz = 0.f;
	DorseTh = FMath::Atan2(D.Y, D.X); DorseSteer = 0.f; EskortS = -1.f; KvIz.Reset();   // iz de düz kurulur: dorse yola çıkarılmadan önceki yerinde kalmasın
	if (Ben.A) Ben.A->SetActorLocationAndRotation(H->W(Ben.P), FRotator(0, Ben.Yaw, 0));
	KameraOtur();
	KvToastGoster(T(TEXT("Araç yola çıkarıldı"), TEXT("Truck put back on the road")), FLinearColor(0.56f, 0.94f, 0.64f), 1.6f);
}

void ATurOyun::SesUygula()
{
	// Klasik "Ses: Açık/Kapalı" (SAVE.muted): bütün ses kapanır (motor, ortam, efekt, telsiz, FM)
	for (UAudioComponent* A : { MotorA, SirenA, CarpA, AmbA, LastikA }) if (A) A->SetVolumeMultiplier(Efk() ? 1.f : 0.f);
	if (MuzikA) MuzikA->SetVolumeMultiplier(bSes && bRadyo ? 1.f : 0.f);
}

int32 ATurOyun::YaziOto() const
{
	// Otomatik: telefonun kendi yazı boyutu ayarına bakar (iOS Dynamic Type); telefonda en az Büyük, tablet ve masaüstünde Normal
	const int32 Tl = Titresim::YaziTercihi();   // -1 küçük, 0 olağan, 1 büyük, 2 erişilebilirlik boyu
	const FVector2D Ek = GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport ? FVector2D(GEngine->GameViewport->Viewport->GetSizeXY()) : FVector2D(16, 9);
	const bool bTelefon = bDokunmatik && Ek.X > Ek.Y * 1.6f;   // iPad 4:3'e yakın
	return FMath::Clamp((bTelefon ? 3 : 2) + (Tl > 0 ? Tl : 0), 2, 4);
}

void ATurOyun::AyarKaydet()
{
	FFileHelper::SaveStringToFile(FString::Printf(TEXT("ayar1 %d %d %d %d %d %d %d %d %d %.2f %d %d %d %d"), bSes ? 1 : 0, bTelsiz ? 1 : 0, bRadyo ? 1 : 0, bHis ? 1 : 0, YaziB, bKvSerit ? 1 : 0, bKvLimitle ? 1 : 0, bKvDestekIpucu ? 1 : 0, bEfekt ? 1 : 0, FmSes, GrafikB, KvTema, KvDirTip, KvBoy), *FDireksiyon::AyarYolu());
}

void ATurOyun::AyarYukle()
{
	FString S; TArray<FString> P;
	if (!FFileHelper::LoadFileToString(S, *FDireksiyon::AyarYolu())) return;
	S.ParseIntoArrayWS(P);
	if (P.Num() < 5 || P[0] != TEXT("ayar1")) return;
	bSes = P[1] != TEXT("0"); bTelsiz = P[2] != TEXT("0"); bRadyo = P[3] != TEXT("0"); bHis = P[4] != TEXT("0");
	if (P.Num() > 5) YaziB = FMath::Clamp(FCString::Atoi(*P[5]), 0, 4);   // eski kayıtta yok: Otomatik
	if (P.Num() > 8) { bKvSerit = P[6] == TEXT("1"); bKvLimitle = P[7] == TEXT("1"); bKvDestekIpucu = P[8] == TEXT("1"); }   // Klasik SAVE.adas; eski kayıtta kapalı
	if (P.Num() > 11) { bEfekt = P[9] != TEXT("0"); FmSes = FMath::Clamp(FCString::Atof(*P[10]), 0.f, 1.f); GrafikB = FMath::Clamp(FCString::Atoi(*P[11]), 0, 3); }   // eski kayıtta açık, tam ses, Otomatik
	if (P.Num() > 14) { KvTema = FMath::Clamp(FCString::Atoi(*P[12]), 0, 2); KvDirTip = FMath::Clamp(FCString::Atoi(*P[13]), 0, 2); KvBoy = FMath::Clamp(FCString::Atoi(*P[14]), 0, 2); }   // eski kayıtta yok: Sistem, Otomatik, Otomatik
}

void ATurOyun::EndPlay(const EEndPlayReason::Type Neden)
{
	KV_ARKA1.Remove(ArkaH[0]);
	KV_ARKA2.Remove(ArkaH[1]);
	Super::EndPlay(Neden);
}

void ATurOyun::Sur(FTurSurucu& S, float Dt, float Gaz, float Dir, bool bEl, const FTurOzellik& O)
{
	const float YR = FMath::DegreesToRadians(S.Yaw);
	const FVector2D F(FMath::Cos(YR), FMath::Sin(YR));
	float FS = FVector2D::DotProduct(S.V, F);
	FVector2D Yan = S.V - F * FS;
	if (Gaz > 0.f) FS += Gaz * O.Ivme * FMath::Max(0.08f, 1.f - FS / O.MaxS) * Dt;
	else if (Gaz < 0.f) { if (FS > 0.5f) FS -= O.Fren * -Gaz * Dt; else FS = FMath::Max(FS - 7.f * -Gaz * Dt, -12.f); }
	FS -= FS * 0.05f * Dt;
	if (H->bKervan)
	{
		// yokuş: yer çekiminin eğim bileşeni; yoldan çıkınca toprak/tarla direnci
		const float Eg = (H->Z(S.P + F * 1.5f) - H->Z(S.P - F * 1.5f)) / 3.f;
		FS -= 9.81f * Eg / FMath::Sqrt(1.f + Eg * Eg) * 0.75f * Dt;
		if (H->YolUzakligi(S.P) > 1.5f) FS -= FS * 0.3f * Dt;
	}
	if (FMath::IsNearlyZero(Gaz)) FS -= FMath::Sign(FS) * FMath::Min(FMath::Abs(FS), 2.f * Dt);
	if (bEl) FS -= FMath::Sign(FS) * FMath::Min(FMath::Abs(FS), 8.f * Dt);
	Yan *= FMath::Exp(-(bEl ? 1.1f : O.Tutus) * Dt);
	const float A = FMath::Clamp(FMath::Abs(FS) / 6.f, 0.f, 1.f);
	float Hz = Dir * O.Donus * A * (1.f - 0.5f * FMath::Clamp(FMath::Abs(FS) / O.MaxS, 0.f, 1.f)) * (FS >= 0 ? 1.f : -1.f);
	if (bEl) Hz *= 1.5f;
	S.Yaw += Hz * Dt;
	S.Egim = FMath::FInterpTo(S.Egim, Hz * FS, Dt, 6.f);
	S.V = F * FS + Yan;
	S.P += S.V * Dt;
	const float DarbeSu = H->Sinirla(S.P, S.V), DarbeEn = H->Carp(S.P, S.V, 1.1f), Darbe = FMath::Max(DarbeSu, DarbeEn);
	if (&S == &Ben) KvDarbe = DarbeEn;   // Kariyer'de yük hasarı (KvYukTick)
	if (&S == &Ben && Darbe > 3.f) { Sarsinti = FMath::Max(Sarsinti, FMath::Clamp(Darbe / 15.f, 0.15f, 0.8f)); if (CarpW) CarpW->Hit = FMath::Max(CarpW->Hit, FMath::Clamp(Darbe / 20.f, 0.2f, 1.f)); }
	S.Hiz = FVector2D::DotProduct(S.V, F);
	if (S.A)
	{
		S.A->SetActorLocationAndRotation(H->W(S.P), H->Duz(S.P, S.Yaw));
		S.A->Govde->SetRelativeRotation(FRotator(0, 0, -FMath::Clamp(S.Egim * 0.012f, -4.f, 4.f)));
	}
}

void ATurOyun::Pilot(const FTurSurucu& S, const FVector2D& Hd, float& Gaz, float& Dir, float Hiz) const
{
	const FVector2D D = Hd - S.P;
	const float Ist = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
	const float Hata = FMath::FindDeltaAngleDegrees(S.Yaw, Ist);
	Dir = FMath::Clamp(Hata / 28.f, -1.f, 1.f);
	const float Hedef = Hiz * (1.f - FMath::Min(0.65f, FMath::Abs(Hata) / 80.f));
	Gaz = S.Hiz < Hedef ? 1.f : (S.Hiz > Hedef + 4.f ? -0.7f : 0.f);
	if (FMath::Abs(Hata) > 120.f && S.Hiz < 3.f) { Gaz = -1.f; Dir = -Dir; }   // sıkışınca geri
}

bool ATurOyun::Carpis(FTurSurucu& A, FTurSurucu& B, bool bBSabit)
{
	if (!A.A || !B.A || B.A->IsHidden()) return false;
	const float Ra = A.A->Genis * 0.6f, Rb = B.A->Genis * 0.6f;
	auto Noktalar = [](const FTurSurucu& S, TArray<FVector2D>& Out)
	{
		const float YR = FMath::DegreesToRadians(S.Yaw);
		const FVector2D F(FMath::Cos(YR), FMath::Sin(YR));
		const float Uz = FMath::Max(0.f, S.A->Boy * 0.5f - S.A->Genis * 0.5f);
		const int32 N = FMath::Max(1, FMath::RoundToInt(Uz / 1.4f) + 1);
		for (int32 i = 0; i < N; ++i) Out.Add(S.P + F * (N == 1 ? 0.f : -Uz + 2.f * Uz * i / (N - 1)));
	};
	if (FVector2D::Distance(A.P, B.P) > (A.A->Boy + B.A->Boy) * 0.5f + 1.f) return false;
	TArray<FVector2D> Pa, Pb; Noktalar(A, Pa); Noktalar(B, Pb);
	float En = 1e9f; FVector2D N(1, 0);
	for (const FVector2D& X : Pa) for (const FVector2D& Y : Pb) { const float D = FVector2D::Distance(X, Y); if (D < En) { En = D; N = (X - Y) / FMath::Max(D, 0.01f); } }
	const float Ort = Ra + Rb - En;
	if (Ort <= 0.f) return false;
	const float Vr = FVector2D::DotProduct(A.V - B.V, N);
	if (bBSabit) { A.P += N * Ort; if (Vr < 0.f) A.V -= N * Vr * 1.4f; B.Sersem = 1.8f; }
	else { A.P += N * Ort * 0.5f; B.P -= N * Ort * 0.5f; if (Vr < 0.f) { A.V -= N * Vr * 0.7f; B.V += N * Vr * 0.7f; } }
	if (&A == &Ben && Vr < -3.f)
	{
		Sarsinti = FMath::Max(Sarsinti, FMath::Clamp(-Vr / 18.f, 0.2f, 1.f));
		if (CarpW) CarpW->Hit = FMath::Max(CarpW->Hit, FMath::Clamp(-Vr / 20.f, 0.25f, 1.f));
		if (CarpmaSayac <= 0.f) { ++Kazalar; CarpmaSayac = 0.8f;
			bool bPolisYakin = false;
			for (const FTurSurucu& P : Polis) { if (&P == &B) { Aranma = 1.f; bPolisYakin = true; } else if (FVector2D::Distance(P.P, Ben.P) < 160.f) bPolisYakin = true; }
			if (bPolisYakin) Aranma = FMath::Min(1.f, Aranma + 0.45f); }
	}
	return true;
}

// Klasik trafficStep (index.html, hitCab || hitTr): karşı araç tırın çekicisine ya da dorse/yüküne değerse araç 3 sn durur,
// üstünde kırmızı "!" yanıp söner, tır geri teper (hız × −0,15), ekran sarsıntısı ve çarpma sesi. Kariyer'de yük hasarı
// 6 + darbe × 0,6 (en çok %100); çekiciye çarpmada ayrıca 4.000 ₺ trafik cezası. Her araç bir kez sayılır (c.hit).
void ATurOyun::KvKaza(FTurSurucu& S, bool bCekici)
{
	const float Imp = FMath::Abs(Ben.Hiz) + S.Hiz * 0.5f;
	++KvKazaN[bCekici ? 0 : 1];
	{
		FVector2D Do, Da; const FVector2D Po = RotaNokta(RotaS(Ben.P), &Do), Pa = RotaNokta(RotaS(S.P), &Da);
		UE_LOG(LogTemp, Warning, TEXT("KERVAN kaza: %s, S %.0f, tir yanal %.2f m hiz %.1f, arac yanal %.2f m (serit %.2f, yolver %.2f) hiz %.1f, yon %s, dorse noktasi %.0f m"), bCekici ? TEXT("cekici") : TEXT("yuk"), RotaS(Ben.P),
			FVector2D::DotProduct(Ben.P - Po, Sag(Do)), Ben.Hiz, FVector2D::DotProduct(S.P - Pa, Sag(Da)), S.Serit, S.YolVer, S.Hiz, FVector2D::DotProduct(H->Yol[S.Yol].Dir * (float)S.Yon, Da) > 0.f ? TEXT("ayni") : TEXT("karsi"), bCekici ? 0.f : KvDegD);
	}
	S.bKaza = true; S.KazaT = 3.f; S.Sersem = FMath::Max(S.Sersem, 3.f); S.Hiz = 0.f; S.bYolVer = true;
	Ben.Hiz *= -0.15f; Ben.V *= -0.15f;
	if (KvSeferN > 0)   // Kariyer seferi (menüdeki sekme değil, sürülen sefer)
	{
		KvHasar = FMath::Min(100.f, KvHasar + 6.f + Imp * 0.6f);
		if (bCekici) { KvCeza += 4000; ++KvTiket; }
	}
	Sarsinti = FMath::Max(Sarsinti, 0.6f);
	if (CarpW) CarpW->Hit = FMath::Max(CarpW->Hit, 0.8f);
	KvTitre(110);   // Klasik titre(2) → Titresim.agir() (110 ms, ağır vuruş)
	const float YR = FMath::DegreesToRadians(Ben.Yaw);
	const bool bSag = FVector2D::DotProduct(S.P - Ben.P, Sag(FVector2D(FMath::Cos(YR), FMath::Sin(YR)))) > 0.f;
	const FString Yan = bSag ? T(TEXT("sağ"), TEXT("right")) : T(TEXT("sol"), TEXT("left"));
	const FString AracAd = T(TEXT("otomobil"), TEXT("car"));   // Modern trafiği şimdilik yalnız otomobil (Klasik vn_oto)
	FString Ms = bCekici ? T(TEXT("Kaza! Karşıdan gelen {v} ile çarpıştın ({w} tarafta). Sağ şeritte kal"), TEXT("Crash! You hit an oncoming {v} ({w} side). Keep right"))
		: T(TEXT("Yük karşıdan gelen {v} aracına değdi ({w} tarafta, kırmızı işaretli). Virajı geniş al, yavaşla"), TEXT("Your load hit an oncoming {v} ({w} side, marked red). Take bends wide and slow down"));
	Ms.ReplaceInline(TEXT("{v}"), *AracAd); Ms.ReplaceInline(TEXT("{w}"), *Yan);
	KvToastGoster(Ms, FLinearColor(1.f, 0.54f, 0.5f), 3.2f);
	KvUyariT = 3.f;
}

// Klasik titre(g) (index.html) + his.js titre(s): tek kapı; ayar kapalıysa titretmez, 140 ms içinde ikinci istek gitmez
void ATurOyun::KvTitre(int32 Ms)
{
	if (!bHis) return;
	const double Simdi = FPlatformTime::Seconds();
	if (KvTitreSon >= 0.0 && Simdi - KvTitreSon < 0.14) return;
	KvTitreSon = Simdi; ++KvTitreN;
	Titresim::Titret(Ms, GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr);
}



// efekt kayıtları (/Game/Gen/Ses, Tools/Art/Ses): ilk istekte bir kez yüklenir
void ATurOyun::KvSesYukle()
{
	auto Yukle = [](TArray<USoundBase*>& Dizi, const TCHAR* A1, const TCHAR* A2)
	{
		if (Dizi.Num()) return;
		for (const TCHAR* Ad : { A1, A2 })
			if (USoundBase* Sb = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Gen/Ses/%s.%s"), Ad, Ad)))
				Dizi.Add(Sb);
	};
	Yukle(KvKornaS, TEXT("Ses_korna1"), TEXT("Ses_korna2"));
	Yukle(KvTirKornaS, TEXT("Ses_tirkorna1"), TEXT("Ses_tirkorna2"));
	Yukle(KvSinyalS, TEXT("Ses_sinyal1"), TEXT("Ses_sinyal2"));
	Yukle(KvEdsSes, TEXT("Ses_eds1"), TEXT("Ses_eds2"));
	Yukle(KvSpanzetS, TEXT("Ses_spanzet1"), TEXT("Ses_spanzet2"));
	Yukle(KvParaS, TEXT("Ses_para1"), TEXT("Ses_para2"));
	if (!KvKasaS.Num()) if (USoundBase* Sk = LoadObject<USoundBase>(nullptr, TEXT("/Game/Gen/Ses/Ses_kasa1.Ses_kasa1"))) KvKasaS.Add(Sk);
}

// Klasik korna (blip 420 Hz + 280 ms sonra 330 Hz): Modern'de gerçek kayıt, iki vuruşlu iki çeşit (ses kuralı G127: her eyleme
// en az iki kayıt, perde ±%6, aynı kayıt art arda çalmaz). Kaynak: GGBotNet "Car Sound Effects Pack", CC0 (Tools/Art/Ses).
void ATurOyun::KvKorna()
{
	++KvKornaN;
	KvSesYukle();
	if (!KvKornaS.Num() || !Efk()) return;   // kayıt içe aktarılmadıysa sessiz (uyarı kartı yine çıkar)
	KvKornaI = (KvKornaI + 1) % KvKornaS.Num();
	UGameplayStatics::PlaySound2D(this, KvKornaS[KvKornaI], 0.8f, FMath::FRandRange(0.94f, 1.06f));
}

// ---- oyuncunun kornası, dörtlüsü ve sinyali (Klasik korna, dortlu, sinyalStep) ----
// Korna: 0,5 sn'de bir; tırda havalı korna akoru, ekip ve servis aracında otomobil kornası.
void ATurOyun::KvBenKorna()
{
	if (!bKervan || Faz != ETurFaz::Oyun || Mola != 0 || bKvDrone || bKvIndir || KvBenKornaT > 0.f) return;
	KvBenKornaT = 0.5f; ++KvBenKornaN; KvTitre(20);
	KvSesYukle();
	const TArray<USoundBase*>& Dz = Arac == 2 && KvTirKornaS.Num() ? KvTirKornaS : KvKornaS;
	if (!Efk() || !Dz.Num()) return;
	UGameplayStatics::PlaySound2D(this, Dz[KvBenKornaN % Dz.Num()], 0.8f, FMath::FRandRange(0.94f, 1.06f));
}

void ATurOyun::KvDortluBas()
{
	if (!bKervan || Faz != ETurFaz::Oyun || Mola != 0 || bKvDrone || bKvIndir) return;
	bKvDortlu = !bKvDortlu; KvTitre(20);
}

// Dir: oyuncunun kendi direksiyonu (şerit takibinki değil). 9 m/s altında 0,35 sn tutulunca sinyal o yana yanar; bırakınca söner.
void ATurOyun::KvSinyal(float Dt, float Dir)
{
	if (!bKervan || !Ben.A || Dt <= 0.f) return;
	if (KvBenKornaT > 0.f) KvBenKornaT -= Dt;
	int32 Yn = 0;
	if (Faz == ETurFaz::Oyun && !bKvDrone && !bKvIndir)
	{
		const int32 St = Dir > 0.35f ? 1 : Dir < -0.35f ? -1 : 0;
		if (St && FMath::Abs(Ben.Hiz) < 9.f) { KvSinyalT += Dt; if (KvSinyalT > 0.35f) KvSinyalYon = St; }
		else if (!St) { KvSinyalT = FMath::Max(0.f, KvSinyalT - Dt * 2.f); if (KvSinyalT <= 0.f) KvSinyalYon = 0; }
		KvSinyalT = FMath::Min(KvSinyalT, 1.f); Yn = KvSinyalYon;   // uzun tutuşta da bırakınca en geç yarım saniyede söner
	}
	else { KvSinyalT = 0.f; KvSinyalYon = 0; }
	const int32 K = FMath::FloorToInt(GetWorld()->GetTimeSeconds() / 0.38f); const bool bAcik = K % 2 == 0 || KvLambaFoto > 0;
	const int32 Yan = bKvDortlu ? 3 : Yn < 0 ? 1 : Yn > 0 ? 2 : 0;
	for (ATurArac* A : Garaj) if (A) A->SinyalYak(bAcik && A == Ben.A ? Yan : 0);
	for (ATurArac* A : { DorseKanat, DorseKasa, DorseKule }) if (A) A->SinyalYak(bAcik && Arac == 2 && A == Dorse ? Yan : 0);
	if (Yan && K != KvSinyalK && Efk() && Faz == ETurFaz::Oyun)
	{
		KvSesYukle();   // tık ve tak (Klasik SESTIR.tik; dış kamerada kısık)
		if (KvSinyalS.Num() > 1) UGameplayStatics::PlaySound2D(this, KvSinyalS[bAcik ? 0 : 1], 0.2f, FMath::FRandRange(0.97f, 1.03f));
	}
	KvSinyalK = K;
}

// Klasik EDS bip (blip 900 Hz, 0,15 sn; yalnız sınır + 5 aşılınca): Modern'de kayıt, iki çeşit sırayla, perde ±%6 (G127).
// Kaynak: ElevenLabs Sound Effects v3, yapımcının kendi hesabı (Tools/Art/Ses/LISANSLAR-SES.md).
void ATurOyun::KvEdsBip()
{
	++KvEdsN;
	KvSesYukle();
	if (!KvEdsSes.Num() || !Efk()) return;   // kayıt içe aktarılmadıysa sessiz (uyarı kartı yine çıkar)
	KvEdsI = (KvEdsI + 1) % KvEdsSes.Num();
	UGameplayStatics::PlaySound2D(this, KvEdsSes[KvEdsI], 0.7f, FMath::FRandRange(0.94f, 1.06f));
}

// ================================================================ Kervan Yolu: kanat tırı (dorse kinematiği, kanat ucu süpürmesi), eskort, telsiz
// Altın kural: Kervan Yolu'ndan birebir — dorse açısı th += (v/L)·sin(h − th)·dt (L = 10,5 + uzama·0,17), en çok 72°;
// arka boji dorse açısına göre döner; telsiz anonsları Emre'nin kendi sesiyle (ses/telsiz, aynı metinler), aynı anda tek anons, en az 20 sn ara.
static const TCHAR* GTel[][3] = {
	{ TEXT("m_cikis"), TEXT("Merkezden bilgi. Liman çıkışın sisteme düştü, rotan açık. İyi yolculuklar."), TEXT("Dispatch here. Your port exit is logged, route is open. Safe travels.") },
	{ TEXT("m_santiye"), TEXT("Merkez. Saha yoluna girişin kaydedildi, saha ekibine haber verdim."), TEXT("Dispatch. Site road entry logged, I've let the site team know.") },
	{ TEXT("m_teslim"), TEXT("Merkez. Teslim noktasına yaklaştın. Ekip hazır, varınca haber ver."), TEXT("Dispatch. You're nearing the delivery point. Crew is ready, call in on arrival.") },
	{ TEXT("m_hiz"), TEXT("Merkez. Araç takipte hızın sınırın üstünde görünüyor. Lütfen yavaşla."), TEXT("Dispatch. Tracking shows you over the limit. Please slow down.") },
	{ TEXT("konvoy"), TEXT("Konvoy hazır. Ben öndeyim, elliyle gel, beni takip et."), TEXT("Convoy ready. I'm in front, bring it at fifty, follow me.") },
	{ TEXT("viraj"), TEXT("Üç yüz metre sonra viraj. Yavaşla, karşı şerit bende."), TEXT("Bend in three hundred metres. Slow down, I've got the oncoming lane.") },
	{ TEXT("darviraj"), TEXT("Dar viraj geliyor. Kanat bankete yaklaşacak, ağır gel."), TEXT("Tight bend coming. The blade will come close to the verge, take it slow.") },
	{ TEXT("acik"), TEXT("Önümüz temiz, aynen devam."), TEXT("Road's clear ahead, carry on.") },
	{ TEXT("yokus"), TEXT("Yokuş başlıyor. Vites küçült, arayı koru."), TEXT("Climb starting. Gear down, keep your distance.") },
	{ TEXT("inis"), TEXT("İniş başlıyor. Motor frenini kullan, freni sürekli tutma."), TEXT("Downhill starting. Use the engine brake, don't hold the brakes on.") },
	{ TEXT("karsi"), TEXT("Karşıdan araç geliyor. Biraz daha sağ, kontrollü gel."), TEXT("Oncoming vehicle. A bit more to the right, nice and steady.") },
	{ TEXT("hiz"), TEXT("Hızını düşür, limitin üstündesin."), TEXT("Ease off, you're over the limit.") },
	{ TEXT("santiye"), TEXT("Şantiye yoluna giriyoruz. Zemin gevşek, ağır gel."), TEXT("Turning onto the site road. Loose ground, take it slow.") },
	{ TEXT("teslim"), TEXT("Teslim noktası önünde. Halkanın içinde dur, vinç ekibi hazır."), TEXT("Delivery point ahead. Stop inside the ring, the crane crew is ready.") },
};

void ATurOyun::KvSupurOlc(const FVector2D& Kp, const FVector2D& F, const FVector2D& Fd, float Lb)
{
	const bool bUzun = Lb > 12.f || KvKanat();
	struct FPr { const TCHAR* Ad; FVector2D D; float A, B, Y; };   // şahmerdandan ileri (+) boy aralığı ve yarı en
	const FPr Pr[4] = { { TEXT("cekici"), F, -2.5f, 4.6f, 1.25f }, { TEXT("guverte"), Fd, -12.4f, 0.9f, 1.28f }, { TEXT("omurga"), Fd, -Lb + 2.3f, -12.4f, 0.45f }, { TEXT("boji"), Fd, -Lb - 2.3f, -Lb + 2.3f, 1.28f } };
	for (int32 n = 0; n < H->KvKenar.Num(); ++n)
	{
		const ATurHarita::FKvKenar& K = H->KvKenar[n]; const FVector2D V = K.P - Kp;
		if (V.SizeSquared() > 4900.f) continue;
		for (int32 p = 0; p < (bUzun ? 4 : 2); ++p)
		{
			const float B = FVector2D::DotProduct(V, Pr[p].D), Y = FMath::Abs(FVector2D::DotProduct(V, Sag(Pr[p].D)));
			if (B < Pr[p].A - K.R || B > Pr[p].B + K.R || Y > Pr[p].Y + K.R) continue;
			const FString Id = FString::Printf(TEXT("%s%d"), Pr[p].Ad, n); if (KvSupurVar.Contains(Id)) break;
			KvSupurVar.Add(Id); FVector2D Yd; const float Ns = RotaS(K.P); const FVector2D Yn = RotaNokta(Ns, &Yd);
			UE_LOG(LogTemp, Warning, TEXT("KERVAN supurme girdi: %s, %s ust %.1f m, S %.0f, yanal %.1f m, tir yanal %.1f m"), Pr[p].Ad, *K.Ad, K.Ust, Ns, FVector2D::DotProduct(K.P - Yn, Sag(Yd)), FVector2D::DotProduct(Ben.P - RotaNokta(RotaS(Ben.P)), Sag(Yd)));
			break;
		}
	}
}

bool ATurOyun::TelsizSoyle(const TCHAR* Ad, float Bekleme, bool bVir)
{
	if (!bTelsiz || !bSes) return false;   // Klasik telsiz.js acik(): SAVE.telsiz ve ses açıkken konuşur
	if (TelSes > 0.f) return false;   // iki ses üst üste binmez
	// viraj uyarısı telsiz arasını ve kendi bekleme süresini beklemez (CEO kararı, 27 Ara): geç kalan uyarı işe yaramaz
	if (!bVir) { if (TelGenel > 0.f) return false; if (const float* B = TelBekle.Find(Ad)) if (*B > 0.f) return false; }
	for (const auto& T3 : GTel)
		if (FCString::Strcmp(T3[0], Ad) == 0)
		{
			const FString Dosya = FString::Printf(TEXT("Tel_%s_%s"), bTr ? TEXT("tr") : TEXT("en"), Ad);
			if (USoundBase* Ses = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Gen/Telsiz/%s.%s"), *Dosya, *Dosya)))
			{ UGameplayStatics::PlaySound2D(this, Ses, 1.0f); TelSes = FMath::Clamp(Ses->GetDuration(), 1.f, 8.f); }
			else TelSes = 4.f;
			Altyazi = bTr ? T3[1] : T3[2]; AltyaziT = 5.5f;
			TelGenel = 20.f; TelBekle.Add(Ad, Bekleme);
			return true;
		}
	return false;
}

float ATurOyun::RotaS(const FVector2D& P, int32* OutI) const
{
	float En = 1e9f, Sb = 0.f; int32 Ib = 0;
	for (int32 i : H->Yakin(P))
	{
		const FTurYol& Y = H->Yol[i];
		const FVector2D A = H->Dug[Y.A].P, B = H->Dug[Y.B].P;
		const float T = FMath::Clamp(FVector2D::DotProduct(P - A, B - A) / FMath::Max(1.f, (B - A).SizeSquared()), 0.f, 1.f);
		const float D = FVector2D::Distance(P, A + (B - A) * T);
		if (D < En) { En = D; Sb = H->DugS[Y.A] + T * Y.Len; Ib = Y.A; }
	}
	if (En > 1e8f)   // yoldan uzakta: en yakın düğüm
		for (int32 i = 0; i < H->Dug.Num(); ++i) { const float D = FVector2D::DistSquared(P, H->Dug[i].P); if (D < En) { En = D; Sb = H->DugS[i]; Ib = i; } }
	if (OutI) *OutI = Ib;
	return Sb;
}

FVector2D ATurOyun::RotaNokta(float Sx, FVector2D* OutDir) const
{
	const int32 N = H->Dug.Num();
	// ikili arama (eskiden baştan doğrusal tarama): DugS artan; Sx'ten küçük son düğüm, [0, N-2] içinde
	const int32 i = FMath::Clamp((int32)Algo::LowerBound(H->DugS, Sx) - 1, 0, FMath::Max(0, N - 2));
	const FVector2D A = H->Dug[i].P, B = H->Dug[i + 1].P;
	const float L = FMath::Max(0.01f, H->DugS[i + 1] - H->DugS[i]);
	const float T = FMath::Clamp((Sx - H->DugS[i]) / L, 0.f, 1.f);
	if (OutDir) *OutDir = (B - A).GetSafeNormal();
	return A + (B - A) * T;
}

int32 ATurOyun::KvViraj(const FVector2D& P, const FVector2D& Dk) const
{
	// Klasik trafficStep (c.vir): aracın kendi gidiş yönünde 0..24 rota adımı (adım 2,2 m) ileriye bakar; ±6 adımlık
	// iki kirişin arasındaki açı 0,16 rad'ı geçen ilk yerde viraj var: 4 adım içindeyse 2 (araç virajın dibinde), değilse 1
	if (H->Dug.Num() < 2 || H->DugS.Num() != H->Dug.Num()) return 0;
	constexpr float Ad = 2.2f;   // Klasik NS = uzunluk / 2,2 + 1
	FVector2D Dr;
	const float S0 = RotaS(P);
	RotaNokta(S0, &Dr);
	const float Sg = FVector2D::DotProduct(Dr, Dk) >= 0.f ? 1.f : -1.f;
	for (int32 k = 0; k <= 24; k += 2)
	{
		const float Sj = S0 + Sg * k * Ad;
		const FVector2D A = RotaNokta(Sj - 6.f * Ad), B = RotaNokta(Sj), D = RotaNokta(Sj + 6.f * Ad);
		const FVector2D U = B - A, V = D - B;
		const float An = FMath::Abs(FMath::Atan2(U.X * V.Y - U.Y * V.X, FVector2D::DotProduct(U, V)));
		if (An > 0.16f) return k <= 4 ? 2 : 1;
	}
	return 0;
}

// Klasik js/firkete.js: yarıçapı 40 m'den dar virajlar, 110 m yaklaşma ve 30 m çıkış payıyla; arası 150 m'den kısaysa kanat inmeden devam
// Kule için dar viraj parçaları (yarıçap 30 m altı): 21,5 m'lik düz dorsenin ortası burada karşı şeridin 5 m içine girer
void ATurOyun::KvDarBul()
{
	KvDar.Reset(); KvDarBoy = H->DugS.Last();
	constexpr float Kr = 11.f;
	for (float S0 = Kr; S0 < KvDarBoy - Kr; S0 += 2.2f)
	{
		const FVector2D A = RotaNokta(S0 - Kr), B = RotaNokta(S0), C = RotaNokta(S0 + Kr);
		const float Alan = FMath::Abs(FVector2D::CrossProduct(B - A, C - A)) * 0.5f;
		if (Alan < 1e-3f || (B - A).Size() * (C - B).Size() * (C - A).Size() / (4.f * Alan) >= 30.f) continue;
		if (KvDar.Num() && S0 - KvDar.Last().Y < 60.f) KvDar.Last().Y = S0; else KvDar.Add(FVector2D(S0, S0));   // arada bekleyecek yer yoksa tek viraj sayılır
	}
	FString L; for (const FVector2D& Q : KvDar) L += FString::Printf(TEXT(" %.0f-%.0f"), Q.X, Q.Y);
	UE_LOG(LogTemp, Warning, TEXT("KERVAN dar viraj (kule): %d%s"), KvDar.Num(), *L);
}

void ATurOyun::KvFirketeBul()
{
	KvFk.Reset();
	const float Son = H->DugS.Last(), Kr = 22.f;   // Klasik egri(i): ±10 örnek; gerçek rotalarda NS = boy / 2,2 + 1, yani aralık her bölgede 2,2 m
	for (float S0 = Kr; S0 < Son - Kr; S0 += 4.4f)
	{
		const FVector2D A = RotaNokta(S0 - Kr), B = RotaNokta(S0), C = RotaNokta(S0 + Kr);
		const float Alan = FMath::Abs(FVector2D::CrossProduct(B - A, C - A)) * 0.5f;
		if (Alan < 1e-3f || (B - A).Size() * (C - B).Size() * (C - A).Size() / (4.f * Alan) >= 40.f) continue;
		const float Bas = FMath::Max(0.f, S0 - 110.f), Bit = FMath::Min(Son, S0 + 30.f);
		if (KvFk.Num() && Bas - KvFk.Last().Y < 150.f) KvFk.Last().Y = Bit; else KvFk.Add(FVector2D(Bas, Bit));
	}
	FString L; for (const FVector2D& Q : KvFk) L += FString::Printf(TEXT(" %.0f-%.0f"), Q.X, Q.Y);
	UE_LOG(LogTemp, Warning, TEXT("KERVAN firkete: %d bolge%s"), KvFk.Num(), *L);
}

// Klasik firkete.js adim() + bladeLogic(): lifter firketeden önce kanadı kaldırır, sonra indirir; yolun yarısından sonra kanat sahaya
// 150 m kalana dek kalkık gider. Kalkıkken hız firketede 18, açık yolda 30 km/sa.
void ATurOyun::KvLifter(float Dt)
{
	if (Faz != ETurFaz::Oyun || !KvKanat() || (KvSeferN > 0 && !bKvBagli))
	{
		KvBl = KvBlT = 0.f; KvUz = KvKanat() ? 46.f : (KvIs == TEXT("kule") ? 11.f : 0.f); bKvFkOto = bKvFkKalici = bKvFkSaha = false; KvBlTavan = 0;
		if (Dorse) Dorse->KanatAyar(0.f, KvUz);
		return;
	}
	if (!KvFk.Num() && !bKvFkBak) { bKvFkBak = true; KvFirketeBul(); }
	// Klasik ilerleme(): hedefe göre ölçülür, başlangıç rotanın öbür ucudur (dönüş yönünde de doğru)
	const float Sp = RotaS(Ben.P), Son = H->DugS.Last(), HedS = RotaS(KvHedef), Kalan = FMath::Abs(HedS - Sp);
	const float Iler = 1.f - Kalan / FMath::Max(1.f, FMath::Abs(HedS - (HedS > Son * 0.5f ? 0.f : Son)));
	bool bIci = false; for (const FVector2D& Q : KvFk) bIci |= Sp >= Q.X && Sp <= Q.Y;
	bool bKuyruk = false; for (const FVector2D& Q : KvFk) bKuyruk |= Sp >= Q.X - 40.f && Sp <= Q.Y + 40.f;
	const FLinearColor Sr = FLinearColor::FromSRGBColor(FColor(255, 224, 138)), Ye = FLinearColor::FromSRGBColor(FColor(143, 240, 164));
	const bool bBos = KvDeneme();   // yük yok: dorse firketede yalnız kısalır, kalıcı kalkık gidiş yok
	auto Kaldir = [&](const FString& Y, float Sn)
	{
		if (bBos) { KvBlT = 1.f; bKvFkOto = true; KvBlUyT = 3.f; KvToastGoster(T(TEXT("Dar firkete: boş dorse kısalıyor. En çok 18 km/sa."), TEXT("Hairpin ahead: the empty trailer is retracting. Max 18 km/h.")), Sr, 3.f); UE_LOG(LogTemp, Warning, TEXT("KERVAN deneme: dorse kisaliyor, S %.0f"), Sp); return; }
		KvBlT = 1.f; bKvFkOto = true; KvToastGoster(Y, Sr, Sn); KvBlUyT = 3.f;
		Altyazi = T(TEXT("Lifter: Firketeye giriyoruz, kanadı kaldırıyorum. Ağır ağır gel."), TEXT("Lifter: Hairpin coming, raising the blade. Take it slow.")); AltyaziT = 4.f;
		UE_LOG(LogTemp, Warning, TEXT("KERVAN lifter: kalkiyor, S %.0f"), Sp);
	};
	auto Indir = [&](const FString& Y) { KvBlT = 0.f; KvToastGoster(bBos ? T(TEXT("Firkete bitti: dorse yeniden tam boy."), TEXT("Hairpin cleared: trailer at full length again.")) : Y, Ye, 2.4f); KvBlUyT = 2.6f; UE_LOG(LogTemp, Warning, TEXT("KERVAN lifter: iniyor, S %.0f"), Sp); };
	if (Kalan < 150.f)
	{
		if ((bKvFkOto || bKvFkKalici) && KvBlT > 0.5f) Indir(T(TEXT("Sahaya yaklaştın: kanat iniyor."), TEXT("Nearing the site: blade coming down.")));
		bKvFkOto = bKvFkKalici = false; bKvFkSaha = true;
	}
	else if (!bBos && !bKvFkKalici && !bKvFkSaha && KvFk.Num() && Iler >= 0.5f)
	{
		bKvFkKalici = true; bKvFkOto = true;
		if (KvBlT < 0.5f) Kaldir(T(TEXT("Yolun yarısı: kanat sahaya kadar lifterde, kalkık gidiyor. Açık yolda en çok 30 km/sa."), TEXT("Halfway: the blade stays raised on the lifter until the site. Max 30 km/h on open road.")), 3.2f);
	}
	else if (bKvFkKalici) KvBlT = 1.f;
	else if (bIci && KvBlT < 0.5f) Kaldir(T(TEXT("Dar firkete: lifter kanadı kaldırıyor. Kanat kalkıkken en çok 18 km/sa."), TEXT("Hairpin ahead: the lifter is raising the blade. Max 18 km/h with the blade raised.")), 3.f);
	// Klasik bölge biter bitmez indirir, orada yol kenarı evleri engel sayılmaz; Modern'de evler katı: kuyruk da virajdan çıkınca iner
	else if (!bIci && bKvFkOto && KvBlT > 0.5f && !bKuyruk) { Indir(T(TEXT("Firkete bitti: kanat iniyor."), TEXT("Hairpin cleared: blade coming down."))); bKvFkOto = false; }
	KvBl += FMath::Clamp(KvBlT - KvBl, -Dt / 2.6f, Dt / 2.6f);
	KvUz += FMath::Clamp(46.f * (1.f - KvBl) - KvUz, -Dt * 8.f, Dt * 8.f);
	Dorse->KanatAyar(KvBl, KvUz);
	KvBlUyT -= Dt;
	const float Tv = bKvFkKalici && !bIci ? 30.f / 3.6f : 5.f;
	KvBlTavan = KvBl > 0.03f ? FMath::RoundToInt(Tv * 3.6f) : 0;
	const float Yb = FMath::DegreesToRadians(Ben.Yaw); const FVector2D Fb(FMath::Cos(Yb), FMath::Sin(Yb));
	const float Ib = FVector2D::DotProduct(Ben.V, Fb);
	if (KvBlTavan && Ib > Tv)
	{
		Ben.V -= Fb * FMath::Min(Ib - Tv, 5.f * Dt);
		if (KvBlUyT <= 0.f) { KvToastGoster((bBos ? T(TEXT("Dar firkete: en çok {v} km/sa"), TEXT("Hairpin: max {v} km/h")) : T(TEXT("Kanat kalkıkken en çok {v} km/sa"), TEXT("Max {v} km/h with the blade raised"))).Replace(TEXT("{v}"), *FString::FromInt(KvBlTavan)), Sr, 1.6f); KvBlUyT = 2.5f; }
	}
}

void ATurOyun::KervanTir(float Dt)
{
	if (!Dorse || !EskortA || !H->DugS.Num()) return;
	KvRefakatFoto(Dt);
	const bool bTir = Arac == 2;
	Dorse->SetActorHiddenInGame(!bTir);
	const bool bEskort = bTir && KvAgirYuk();   // Klasik: eskort yalnız ağır ve geniş yükte (HEAVY); kasa seferinde yok
	EskortA->SetActorHiddenInGame(!(bEskort && Faz == ETurFaz::Oyun));
	if (!bEskort) KvEskortP = FVector2D(-1e6f, -1e6f);
	const bool bEskortB = bEskort && (KvKanat() || KvKule()) && Faz == ETurFaz::Oyun;   // Klasik ESC2: ['kanat', 'kule']
	if (EskortB) EskortB->SetActorHiddenInGame(!bEskortB);
	if (!bEskortB) { KvEskortBP = FVector2D(-1e6f, -1e6f); EskortBS = -1.f; }
	TelGenel -= Dt; TelSes -= Dt; AltyaziT -= Dt; HasarBekle -= Dt;
	for (auto& KV : TelBekle) KV.Value -= Dt;
	if (!bTir) { KervanOto(Dt); return; }
	KvUyariT -= Dt; KvToastT -= Dt;   // tırda da kaza/yük teması uyarı kartı söner (ekip ve serviste KervanOto düşürür)
	KvMerkezBek -= Dt;
	KvTrafikKurali(Dt);               // Klasik trafficRules tırda da: sınır levhası, aşım uyarısı, EDS
	// ---- dorse (Kervan Yolu kinematiği)
	const float Yr = FMath::DegreesToRadians(Ben.Yaw);
	const FVector2D F(FMath::Cos(Yr), FMath::Sin(Yr));
	const float Ileri = FVector2D::DotProduct(Ben.V, F);
	KvLifter(Dt);
	const float Uz = KvUz;                                                      // Klasik trailerExt: kanatta 46 (kanat kalkınca kısalır), kulede 11 m
	const float L = 10.5f + Uz * 0.17f, Lb = 10.5f + Uz;                        // dümen boyu ve arka bojinin şahmerdana uzaklığı
	if (Faz != ETurFaz::Oyun) DorseTh = Yr;   // menüde ve başlangıçta düz
	const FVector2D Kp = Ben.P - F * 1.5f;                        // şahmerdan (beşinci teker)
	DorseTh += (Ileri / L) * FMath::Sin(Yr - DorseTh) * Dt;
	const float Fark = FMath::FindDeltaAngleRadians(Yr, DorseTh);
	if (FMath::Abs(Fark) > 1.25f) DorseTh = Yr + FMath::Sign(Fark) * 1.25f;
	// Klasik placeVehicles: uzayan dorsede (kanat 56,5 m, kule 21,5 m) arka boji dümenlidir, şahmerdanın izini sürer; dorse katı kiriştir,
	// iki ucu da yolda. Geri giderken ve kopmada (> 6 m) iz dorsenin o anki yönünde düz kurulur, yukarıdaki kinematik geçerli kalır.
	if (Faz != ETurFaz::Oyun || (Lb < 12.f && !KvKanat())) KvIz.Reset();
	else
	{
		if (Ileri < -0.05f || !KvIz.Num() || FVector2D::Distance(KvIz.Last(), Kp) > 6.f)
		{
			KvIz.Reset();
			const FVector2D D0(FMath::Cos(DorseTh), FMath::Sin(DorseTh));
			for (float b = Lb + 12.f; b >= 0.f; b -= 2.f) KvIz.Add(Kp - D0 * b);
		}
		else if (FVector2D::Distance(KvIz.Last(), Kp) > 0.5f) KvIz.Add(Kp);
		if (Ileri >= -0.05f)
			for (int32 k = KvIz.Num() - 1; k > 0; --k)
			{
				const FVector2D A = KvIz[k - 1], B = KvIz[k];
				if (FVector2D::DistSquared(A, Kp) < Lb * Lb) continue;
				float Lo = 0.f, Hi = 1.f;
				for (int32 n = 0; n < 14; ++n) { const float M0 = (Lo + Hi) * 0.5f; if (FVector2D::DistSquared(FMath::Lerp(B, A, M0), Kp) < Lb * Lb) Lo = M0; else Hi = M0; }
				const FVector2D Q = FMath::Lerp(B, A, Hi);
				const float ThP = FMath::Atan2(Kp.Y - Q.Y, Kp.X - Q.X);
				if (FMath::Abs(FMath::FindDeltaAngleRadians(Yr, ThP)) <= 1.25f) DorseTh = ThP;   // makas sınırının dışındaysa (firkete) iz bırakılır
				break;
			}
		if (KvIz.Num() > 900) KvIz.RemoveAt(0, 400);   // son 250 m yeter (Klasik 3 × boji + 40 m)
	}
	const FVector2D Fd(FMath::Cos(DorseTh), FMath::Sin(DorseTh));
	if (bOto && H->KvKenar.Num() && Faz == ETurFaz::Oyun) KvSupurOlc(Kp, F, Fd, Lb);
	const float ThDeg = FMath::RadiansToDegrees(DorseTh);
	Dorse->SetActorLocationAndRotation(H->W(Kp), H->Duz(Kp - Fd * (Lb > 12.f || KvKanat() ? Lb * 0.5f : 5.5f), ThDeg));
	// Klasik: arka boji yalnız kanat ve kulede döner
	const float Hedef = (KvKanat() || KvIs == TEXT("kule")) ? FMath::Clamp(FMath::FindDeltaAngleRadians(DorseTh, Yr) * 1.6f, -0.9f, 0.9f) : 0.f;
	DorseSteer += (Hedef - DorseSteer) * FMath::Min(1.f, Dt * 3.f);
	if (Dorse->Boji) Dorse->Boji->SetRelativeRotation(FRotator(0, FMath::RadiansToDegrees(DorseSteer * 0.35f), 0));
	if (Faz != ETurFaz::Oyun) { EskortS = -1.f; return; }
	if (bOto && (Lb > 12.f || KvKanat()))
	{
		// deneme günlüğü (Klasik dorse-iz-denetimi.py): boji yol ekseninden en çok 6 m, makas 72°, açı atlaması 120°/sn altında; -KvGeri=S geri gitmeyi ölçer
		const FVector2D Bq = Kp - Fd * Lb; FVector2D Bd; const FVector2D Bn = RotaNokta(RotaS(Bq), &Bd);
		const float By = FVector2D::DotProduct(Bq - Bn, Sag(Bd)), Aci = FMath::RadiansToDegrees(FMath::FindDeltaAngleRadians(Yr, DorseTh));
		const float Sal = Dt > 0.f ? FMath::Abs(FMath::FindDeltaAngleDegrees(KvOlcAci, Aci)) / Dt : 0.f; KvOlcAci = Aci;
		if (KvGeriA == 0 && Sure > 1.f) { if (FMath::Abs(By) > KvOlcB) KvOlcBS = KvSonS; KvOlcB = FMath::Max(KvOlcB, FMath::Abs(By)); KvOlcA = FMath::Max(KvOlcA, FMath::Abs(Aci)); KvOlcS = FMath::Max(KvOlcS, Sal); }
		if (KvGeriA == 0 && Sure > 1.f && (FMath::Abs(By) > 6.f || Sal > 120.f) && Sure > KvOlcU + 1.f)
		{
			KvOlcU = Sure;
			UE_LOG(LogTemp, Warning, TEXT("KERVAN dorse asim: S %.0f, boji S %.0f yanal %.1f m, aci %.1f, sallanma %.0f, tir yanal %.1f, hiz %.1f km/sa"), RotaS(Ben.P), RotaS(Bq), By, Aci, Sal, FVector2D::DotProduct(Ben.P - RotaNokta(RotaS(Ben.P)), Sag(Bd)), Ileri * 3.6f);
		}
		if ((KvOlcT -= Dt) <= 0.f)
		{
			KvOlcT = KvGeriA ? 1.f : 60.f;
			if (KvGeriA) { UE_LOG(LogTemp, Warning, TEXT("KERVAN geri: adim %d, hiz %.1f km/sa, boji yanal %.1f m, dorse acisi %.1f"), KvGeriA, Ileri * 3.6f, By, Aci); }
			else UE_LOG(LogTemp, Warning, TEXT("KERVAN dorse: sure %.0f, boji en cok %.1f m (6; S %.0f), aci en cok %.0f (72), sallanma en cok %.0f derece/sn (120)"), Sure, KvOlcB, KvOlcBS, KvOlcA, KvOlcS);
		}
	}
	// ---- kanat ucu süpürmesi: dorse boyunca ve kanat ucunda engele (direk, ağaç, bina) değerse temas sayılır
	if (HasarBekle <= 0.f && KvKanat())
		for (float d : { 20.f, 35.f, 50.f, 62.f, 69.f })
		{
			if (KvDeneme() && d > KvUz + 12.5f) continue;   // kanat yok: yalnız dorsenin kendisi değer
			if (!KvDeneme() && 3.75f + d * FMath::Sin(KvBl) > 12.f) continue;   // kalkık kanat evlerin ve direklerin üstünden geçer
			const FVector2D Q = Kp - Fd * d * (KvDeneme() ? 1.f : FMath::Cos(KvBl));
			if (H->IcindeMi(Q, d > 55.f ? 1.6f : 1.3f))
			{
				// Klasik bladeHit: Kariyer'de darbe > 1,5 m/s ise hasar imp × 1,4, his.js bunu HIS.vur(0,18 + d/10) ile titretir (18 + s·50 ms)
				const float Imp = FMath::Max(0.f, Ileri);
				if (KvSeferN > 0 && Imp > 1.5f) KvTitre(FMath::RoundToInt(18.f + FMath::Min(1.f, 0.18f + Imp * 1.4f / 10.f) * 50.f));
				if (KvSeferN > 0 && Imp > 1.5f) KvHasar = FMath::Min(100.f, KvHasar + Imp * 1.4f);   // Klasik bladeHit: G.dmg += imp × 1,4
				if (bOto) { FVector2D Qd; const float Qs = RotaS(Q); const FVector2D Qn = RotaNokta(Qs, &Qd); UE_LOG(LogTemp, Warning, TEXT("KERVAN kanat ucu: tir S %.0f, nokta %.0f m, S %.0f yanal %.2f m, konum %.1f %.1f, kanat acisi %.0f, alt yukseklik %.1f"), RotaS(Ben.P), d, Qs, FVector2D::DotProduct(Q - Qn, Sag(Qd)), Q.X, Q.Y, FMath::RadiansToDegrees(KvBl), 3.75f + d * FMath::Sin(KvBl)); }
				++KanatHasar; HasarBekle = 2.5f; Sarsinti = FMath::Max(Sarsinti, 0.5f); Ben.V *= 0.75f;
				if (CarpW) CarpW->Hit2 = 1.f;
				Altyazi = KvDeneme() ? T(TEXT("Dorse engele değdi!"), TEXT("The trailer hit an obstacle!")) : T(TEXT("Kanat ucu engele değdi!"), TEXT("The blade tip hit an obstacle!")); AltyaziT = 3.f;
				break;
			}
		}
	int32 Ip = 0;
	const float Sp = RotaS(Ben.P, &Ip);
	if (!bEskort)
	{
		// Klasik telsiz.js merkez(): eskortsuz seferde yalnız sevkiyat merkezi, seyrek konuşur (mcal: iki anons arası ≥ 45 sn;
		// liman çıkışı, saha yolu ve teslim bunu beklemez). Modern'de olan durumlar: liman çıkışı (yük bağlanıp yola çıkınca),
		// hız (m_hiz: curLimit + 8 üstünde 6 sn, kendi beklemesi 240 sn), saha yolu, teslim (140 m).
		if (Faz != ETurFaz::Oyun || !bKvBagli) return;
		const float Kalan0 = H->DugS.Last() - Sp;
		auto Merkez = [&](const TCHAR* Ad, float Bek, bool bZorla) { if (!bZorla && KvMerkezBek > 0.f) return false; if (!TelsizSoyle(Ad, Bek)) return false; KvMerkezBek = 45.f; return true; };
		if (KvPst == 3) Merkez(TEXT("m_cikis"), 99999.f, true);
		if (FMath::Abs(Ileri) * 3.6f > KvLimit + 8) KvMHizT += Dt; else KvMHizT = 0.f;
		if (KvMHizT >= 6.f && Merkez(TEXT("m_hiz"), 240.f, false)) KvMHizT = 0.f;
		if (!bTelSantiye && Kalan0 < 1500.f && Merkez(TEXT("m_santiye"), 999.f, true)) bTelSantiye = true;
		if (!bTelTeslim && Kalan0 < 140.f) { TelGenel = FMath::Min(TelGenel, 0.f); if (Merkez(TEXT("m_teslim"), 999.f, true)) bTelTeslim = true; }
		return;
	}
	// ---- eskort: rotada oyuncunun 75 m önünde, en çok 50 km/sa; oyuncu durursa bekler
	if (EskortS < 0.f) EskortS = Sp + 75.f;
	const float Hedf = FMath::Min(Sp + 75.f, H->DugS.Last() - 5.f);
	const float Hz = FMath::Clamp((Hedf - EskortS) * 0.8f, 0.f, 14.f);
	EskortS += Hz * Dt;
	// yol sonunda sağa çekilip durur: şeridi kapatınca trafik onun arkasında, tır da trafiğin arkasında kalıyordu
	const float Cek = FMath::SmoothStep(0.f, 1.f, (EskortS - (H->DugS.Last() - 45.f)) / 40.f) * 5.f;
	FVector2D Ed; const FVector2D Ep = RotaNokta(EskortS, &Ed) + Sag(Ed) * (2.3f + Cek);
	KvEskortP = Ep; KvEskortYaw = FMath::RadiansToDegrees(FMath::Atan2(Ed.Y, Ed.X));
	EskortA->SetActorLocationAndRotation(H->W(Ep), H->Duz(Ep, KvEskortYaw));
	if (EskortB && bEskortB)
	{
		// Klasik ESC2: tırın arkasında, kanatta 20 + uzama + 14, kulede 22 + 14 m; rota başına ve sonuna ≈101 m kala yolun 9 m sağında bekler
		if (EskortBS < 0.f) { KvBekS[0] = KvBekleYeri(101.f, false); KvBekS[1] = KvBekleYeri(H->DugS.Last() - 101.f, true); }   // direk ya da levha varsa birkaç metre kayar
		const float Ham = Sp - ((KvKanat() ? 20.f + KvUz : 22.f) + 14.f), Hb = FMath::Clamp(Ham, KvBekS[0], KvBekS[1]);
		const float Ofs = Hb == Ham ? 2.3f : 9.f;
		if (EskortBS < 0.f || FMath::Abs(Hb - EskortBS) > 40.f) { EskortBS = Hb; EskortBOf = Ofs; }
		const float Ad = (Hb - EskortBS) * FMath::Min(1.f, Dt * 4.f); EskortBS += Ad;
		const float Yn = FMath::Clamp(Ofs - EskortBOf, -FMath::Abs(Ad) * 0.5f, FMath::Abs(Ad) * 0.5f); EskortBOf += Yn;   // yana ancak ileri giderken kayar (Klasik onRoad TAN 0,53)
		FVector2D Bd; const FVector2D Bp = RotaNokta(EskortBS, &Bd) + Sag(Bd) * EskortBOf;
		KvEskortBP = Bp; KvEskortBYaw = FMath::RadiansToDegrees(FMath::Atan2(Bd.Y, Bd.X) + (FMath::Abs(Ad) > 1e-3f ? FMath::Atan2(Yn, FMath::Abs(Ad)) : 0.f));
		EskortB->SetActorLocationAndRotation(H->W(Bp), H->Duz(Bp, KvEskortBYaw));
		EskortB->TepeYak(FMath::Sin(GetWorld()->GetTimeSeconds() * 9.f + 1.f) > 0.f);
	}
	EskortA->TepeYak(FMath::Sin(GetWorld()->GetTimeSeconds() * 9.f) > 0.f);   // Klasik sin(9t)
	if (FVector2D::Distance(Ben.P, Ep) < 5.f) { Ben.V *= 0.5f; Sarsinti = FMath::Max(Sarsinti, 0.4f); }
	// ---- telsiz: yolun gerçek durumuna bağlı (önde viraj, yokuş/iniş, karşı araç, hız, şantiye, teslim)
	// hız aşımı (Klasik telsiz.js: curLimit + 6 üstünde 4 sn → refakat "hiz", bekleme 80 sn; eskortlu seferde merkez konuşmaz)
	const float KmS = FMath::Abs(Ileri) * 3.6f;
	if (KmS > KvLimit + 6) KvHizSn += Dt; else KvHizSn = 0.f;
	if (KvHizSn >= 4.f && TelsizSoyle(TEXT("hiz"), 80.f)) KvHizSn = 0.f;
	{
		// viraj: 60 m'de 0,7 radyandan (40°) çok dönüş; ağır yükte 1,25'i (72°) geçerse dar viraj. Dar viraj her zaman, öteki yalnız en az 150 m önceden söylenir
		const FTCHARToUTF8 Tip(*KvIs); float Don = 0.f, DonS = 0.f;
		if (const int32 Vk = KvVirajKarar(Sp, KvVirS, KvRapor::Agir(Tip.Get()), TelSes > 0.f, Don, DonS))
			if (TelsizSoyle(Vk == 2 ? TEXT("darviraj") : TEXT("viraj"), 0.f, true) && bOto) UE_LOG(LogTemp, Warning, TEXT("KERVAN telsiz viraj: tir S %.0f, viraj S %.0f, %.0f derece, dar %d"), Sp, DonS, Don, Vk == 2 ? 1 : 0);
		const float Za = H->Z(RotaNokta(Sp + 60.f)), Zb = H->Z(RotaNokta(Sp + 260.f));
		if ((Zb - Za) / 200.f > 0.045f) TelsizSoyle(TEXT("yokus"), 90.f);
		else if ((Zb - Za) / 200.f < -0.045f) TelsizSoyle(TEXT("inis"), 90.f);
	}
	for (const FTurSurucu& Tr : Trafikler)
	{
		const FVector2D Rl = Tr.P - Ben.P;
		if (Rl.SizeSquared() < 140.f * 140.f && FVector2D::DotProduct(Rl, F) > 20.f && FVector2D::DotProduct(Tr.V, F) < -3.f) { TelsizSoyle(TEXT("karsi"), 45.f); break; }
	}
	const float Kalan = H->DugS.Last() - Sp;
	if (!bTelSantiye && Kalan < 1500.f && TelsizSoyle(TEXT("m_santiye"), 999.f)) bTelSantiye = true;
	if (!bTelTeslim && Kalan < 350.f) { TelGenel = FMath::Min(TelGenel, 0.f); if (TelsizSoyle(TEXT("teslim"), 999.f)) bTelTeslim = true; }
	if (KvPst == 3) TelsizSoyle(TEXT("m_cikis"), 99999.f);   // Klasik: G.pst 'yolda' olunca
	TelsizSoyle(TEXT("acik"), 120.f);
}

float ATurOyun::KvVirajBak(float Sp, float Sonra, float& DonS, float& Bit, float& Bas, float& Ilk) const
{
	auto Yon = [&](float Sx) { const FVector2D D = RotaNokta(Sx + 6.6f) - RotaNokta(Sx); return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); };
	const float Son = H->DugS.Last() - 67.f; DonS = Bit = Bas = Ilk = -1e9f;
	auto Don60 = [&](float Sx) { return FMath::Abs(FMath::FindDeltaAngleDegrees(Yon(Sx), Yon(Sx + 60.f))); };
	// başı görünen viraj sonuna kadar ölçülür; başından sonraki 200 m içinde başlayanlar aynı anonsa girer, en keskini anonsu belirler. Ilk: yalnız ilk virajın sonu
	for (float s = FMath::Max(Sp, Sonra + 5.f); s <= Sp + 330.f && s < Son; s += 5.f)
	{
		if (Don60(s) <= 40.1f) continue;
		float Don = 0.f; Bas = s; bool bIlk = true;
		for (; s < Son; s += 5.f) { const float d = Don60(s); if (d > 40.1f) { Bit = s; if (bIlk) Ilk = s; } else { bIlk = false; if (s > Bas + 200.f) break; } if (d > Don) { Don = d; DonS = s; } }
		return Don;
	}
	return 0.f;
}

int32 ATurOyun::KvVirajKarar(float Sp, float& VirS, bool bAgir, bool bMesgul, float& Don, float& DonS) const
{
	for (int32 n = 0; n < 8; ++n)
	{
		float Bit, Bas, Ilk; Don = KvVirajBak(Sp, VirS, DonS, Bit, Bas, Ilk); if (Don <= 40.1f) return 0;
		const bool bDar = bAgir && Don > 71.6f;
		if (!bDar && Bas < Sp + 150.f) { VirS = Ilk; continue; }   // vaktinde yetişmedi: hiç söylenmez, arkasındaki viraja bakılır
		if (bMesgul) return 0;   // telsiz konuşuyor: susunca söylenir
		VirS = Bit; return bDar ? 2 : 1;
	}
	return 0;
}

// Klasik curLimit (index.html): baseLimit(i) rota başı ve sonu ≈99 m 30, kent kesimi 50 (dunya.js KENT), açık yol 80;
// Kariyer'de ağır yükte (HEAVY: kanat, nasel, kule, aktarma, hub) 50 ve altı 30'a, 80 de 50'ye iner. Serbest'te iş 'free'dir, ağır sayılmaz.
// (G.alcak, zincir ve blade lifter sınırları Modern'de o donanımlar gelince eklenecek.)
int32 ATurOyun::KvSinir(float Sp) const
{
	if (!H->DugS.Num()) return 80;
	const float Uzun = H->DugS.Last();
	int32 L = 80;
	if (Sp < 99.f || Sp > Uzun - 99.f) L = 30;
	else for (const FVector2D& Q : H->KvLimS) { if (Q.X <= Sp) L = (int32)Q.Y; else break; }
	if (Arac == 2 && KvSeferN > 0 && KvAgirYuk()) L = L <= 50 ? 30 : 50;
	return L;
}

double ATurOyun::KvYasalSure()
{
	// oyunun uyguladığı her sınır girer: yük sınırı ve kanat kalkıkken geçerli tavan (KvLifter ile aynı kurallar)
	if (!H->DugS.Num()) return 0.;
	const bool bKn = Arac == 2 && KvKanat(), bKalici = bKn && !KvDeneme();
	if (bKn && !KvFk.Num() && !bKvFkBak) { bKvFkBak = true; KvFirketeBul(); }
	constexpr double Ad = 2.2; const double Uzun = H->DugS.Last(); double T = 0.;   // Klasik örnek aralığı
	const float HedS = RotaS(KvHedef), Boy = FMath::Max(1.f, FMath::Abs(HedS - (HedS > Uzun * 0.5 ? 0.f : (float)Uzun)));
	bool bKalkik = false;
	for (double S = 0.; S < Uzun; S += Ad)
	{
		const double P = FMath::Min(Ad, Uzun - S); const float Sp = (float)(S + P * 0.5), Kalan = FMath::Abs(HedS - Sp);
		int32 L = KvSinir(Sp);
		if (bKn)
		{
			bool bIci = false, bKuyruk = false;
			for (const FVector2D& Q : KvFk) { bIci |= Sp >= Q.X && Sp <= Q.Y; bKuyruk |= Sp >= Q.X - 40.f && Sp <= Q.Y + 40.f; }
			const bool bYari = bKalici && KvFk.Num() && 1.f - Kalan / Boy >= 0.5f;
			bKalkik = Kalan >= 150.f && (bYari || bIci || (bKalkik && bKuyruk));
			if (bKalkik) L = FMath::Min(L, bYari && !bIci ? 30 : 18);
		}
		T += P * 3.6 / L;
	}
	return T;
}

// ekip ve servis aracı: Klasik'te sirensiz acil araçlar trafficRules'a bağlıdır (index.html trafficRules; js/acil.js ekip konforu).
void ATurOyun::KervanOto(float Dt)
{
	KvUyariT -= Dt; KvToastT -= Dt;
	if (Faz != ETurFaz::Oyun || !H->DugS.Num() || Dt <= 0.f) return;
	KvTrafikKurali(Dt);
	// ekip: yolcu konforu (sert fren, sert kalkış, virajda yanal ivme; Klasik acil.js 189)
	if (Arac == 0)
	{
		const float Ac = (Ben.Hiz - KvKonfV) / Dt; KvKonfV = Ben.Hiz;
		const float Lat = FMath::Abs(FMath::DegreesToRadians(Ben.Egim));
		KvLatS += (Lat - KvLatS) * FMath::Min(1.f, Dt * 2.2f);
		KvKonf += (FMath::Max(0.f, FMath::Abs(Ac) - 2.6f) * 0.6f + FMath::Max(0.f, KvLatS - 2.4f) * 0.8f) * Dt;
	}
}

// Klasik trafficRules: sınır levhası (limB), sınırın %10 + 2 üstünde 1,5 sn kalınca uyarı, EDS kamerasından sınır + 5 üstünde
// geçilirse Kariyer'de 2.500 ₺ ceza (Serbest'te yalnız uyarı). Tır, ekip ve servis için aynı.
void ATurOyun::KvTrafikKurali(float Dt)
{
	if (Faz != ETurFaz::Oyun || !H->DugS.Num() || Dt <= 0.f) return;
	const float Sp = RotaS(Ben.P);
	KvLimit = KvSinir(Sp); if (Arac == 2 && KvBlTavan) KvLimit = FMath::Min(KvLimit, KvBlTavan);   // Klasik curLimit: kanat kalkık
	const float Kmh = FMath::Abs(Ben.Hiz) * 3.6f;
	const FString Lm = FString::FromInt(KvLimit), Vk = FString::FromInt(FMath::RoundToInt(Kmh));
	if (Kmh > KvLimit * 1.1f + 2.f)
	{
		KvAsimT += Dt;
		if (KvAsimT > 1.5f && KvUyariT <= 0.f)
		{
			KvToastGoster(T(TEXT("Hız sınırı {l} km/sa! Yavaşla"), TEXT("Speed limit {l} km/h! Slow down")).Replace(TEXT("{l}"), *Lm), FLinearColor::FromSRGBColor(FColor(255, 179, 107)), 2.f);
			KvUyariT = 2.5f; KvAsimT = 0.f;
		}
	}
	else KvAsimT = 0.f;
	for (int32 k = 0; k < H->KvEdsS.Num() && k < 8; ++k)
	{
		const float Ck = H->KvEdsS[k];
		if (KvEdsBit & (1 << k)) continue;
		const bool bGecti = FMath::Abs(Sp - Ck) <= 4.4f || (KvSonS >= 0.f && KvSonS < Ck && Sp >= Ck && Sp - KvSonS < 60.f);
		if (!bGecti) continue;
		KvEdsBit |= (1 << k);
		if (Kmh > KvLimit + 5)
		{
			const bool bKariyer = KvSeferN > 0;
			if (bKariyer) { KvCeza += 2500; ++KvTiket; }   // Klasik trafficRules: ceza sayısı prim ve rapor için
			const FString Ms = bKariyer ? T(TEXT("EDS: {v} km/sa, sınır {l}. Ceza 2.500 TL"), TEXT("Speed camera: {v} km/h, limit {l}. Fine 2,500 TL"))
				: T(TEXT("EDS: {v} km/sa, sınır {l} (Serbest Sürüş'te ceza yok)"), TEXT("Speed camera: {v} km/h, limit {l} (no fines in Free Drive)"));
			KvToastGoster(Ms.Replace(TEXT("{v}"), *Vk).Replace(TEXT("{l}"), *Lm), FLinearColor::FromSRGBColor(FColor(255, 138, 127)), 3.f);
			KvUyariT = 3.f;
			KvEdsBip();   // Klasik: blip(900,900,.15) yalnız sınır aşılınca
		}
		else KvToastGoster(T(TEXT("EDS: hız uygun"), TEXT("Speed camera: OK")), FLinearColor::FromSRGBColor(FColor(143, 240, 164)), 1.4f);
	}
	KvSonS = Sp;
}

// ================================================================ sürüş destekleri (Klasik js/surucu.js, birebir kurallar)
// Şerit takip: direksiyona dokunulmadıkça araç kendi şeridinde kalır; dokunan sürücü her zaman üstün. Hız sabitleyici: bastığın andaki hız
// (en az 20 km/sa, 5'e yuvarlanır); viraj, öndeki araç, varış halkası ve hız sınırına göre kendiliğinden yavaşlar; fren kapatır, gaz o an hızlandırır.
// Hız limitleyici: sınırın üstünde gaz kesilir.
void ATurOyun::KvDestekBas(int32 K)
{
	if (!bKervan || Faz != ETurFaz::Oyun || Mola != 0 || bKvDrone || bKvIndir) return;
	const FLinearColor Ye = FLinearColor::FromSRGBColor(FColor(143, 240, 164)), Gr = FLinearColor::FromSRGBColor(FColor(207, 227, 214));
	if (K == 0)
	{
		bKvSerit = !bKvSerit; bKvSeritBekle = false; AyarKaydet();
		KvToastGoster(bKvSerit ? T(TEXT("Şerit takip açık: direksiyona dokunmazsan şeridinde kalır"), TEXT("Lane keeping on: hands off and you stay in your lane")) : T(TEXT("Şerit takip kapalı"), TEXT("Lane keeping off")), bKvSerit ? Ye : Gr, 1.8f);
	}
	else if (K == 1)
	{
		if (KvSabit > 0.f) { KvSabit = 0.f; KvToastGoster(T(TEXT("Hız sabitleyici kapalı"), TEXT("Cruise control off")), Gr, 1.6f); }
		else if (Ben.Hiz * 3.6f < 20.f) { KvToastGoster(T(TEXT("Hız sabitleyici için en az 20 km/sa ile git"), TEXT("Drive at least 20 km/h to set cruise control")), FLinearColor::FromSRGBColor(FColor(255, 224, 138)), 2.f); return; }
		else
		{
			const int32 Kmh = FMath::RoundToInt(Ben.Hiz * 3.6f / 5.f) * 5; KvSabit = Kmh / 3.6f;
			KvToastGoster(T(TEXT("Hız sabitleyici: {v} km/sa"), TEXT("Cruise control: {v} km/h")).Replace(TEXT("{v}"), *FString::FromInt(Kmh)), Ye, 1.8f);
		}
	}
	else
	{
		bKvLimitle = !bKvLimitle; AyarKaydet();
		KvToastGoster(bKvLimitle ? T(TEXT("Hız limitleyici açık: hız sınırı aşılmaz"), TEXT("Speed limiter on: you will not exceed the limit")) : T(TEXT("Hız limitleyici kapalı"), TEXT("Speed limiter off")), bKvLimitle ? Ye : Gr, 1.8f);
	}
	KvTitre(20);
}

float ATurOyun::KvSabitHedef(float Sp, float Yon) const
{
	float Hd = KvSabit; const float V = FMath::Max(0.f, Ben.Hiz);
	// viraj: önümüzdeki yolda en büyük eğrilik; yükün yanal sınırının %78'i (Klasik LAT, kivrim). Ekipte Klasik 6,0; Modern'in köşeli rotasında konfor sınırı 2,4 m/s² aşılmasın diye 3,0
	const float Lat = Arac == 0 ? 3.f : Arac == 1 ? 6.f : (KvIs == TEXT("kule") || KvIs == TEXT("aktarma")) ? 3.f : (KvIs == TEXT("kanat") || KvIs == TEXT("hub")) ? 3.2f : KvIs == TEXT("nasel") ? 2.8f : 3.6f;
	// Modern rotası köşeli (düğüm arası 40 m'ye varır): eğrilik 16 m'lik kirişlerle ölçülür, uzaktaki viraja 1,2 m/s² ile yavaşlayacak kadar pay bırakılır
	const float Bak = FMath::Max(60.f, V * V / 2.4f + 40.f), Ad = 16.f;
	// tırda az önceki köşe de sayılır (dorse hâlâ virajda); kısa araçta köşeyi geçince hızlanır
	for (float k = Arac == 2 ? -Ad : -Ad * 0.5f; k < Bak; k += Ad * 0.5f)
	{
		const FVector2D A = RotaNokta(Sp + Yon * k), B = RotaNokta(Sp + Yon * (k + Ad)), C = RotaNokta(Sp + Yon * (k + 2.f * Ad));
		const FVector2D Ab = B - A, Bc = C - B; const float L = (C - A).Size() * 0.5f;
		if (L < Ad * 0.3f || Ab.IsNearlyZero(0.5) || Bc.IsNearlyZero(0.5)) break;   // rota sonu
		const float Eg = FMath::Abs((float)FMath::Atan2(FVector2D::CrossProduct(Ab, Bc), FVector2D::DotProduct(Ab, Bc))) / L;
		if (Eg > 1e-4f) Hd = FMath::Min(Hd, FMath::Sqrt(Lat * 0.78f / Eg + 2.4f * FMath::Max(0.f, k - 5.f)));   // köşe k + Ad'da, viraj ondan ≈15 m önce başlar
	}
	const float HdViraj = Hd;
	// aynı şeritte öndeki araç (trafik, eskort): 80 m'ye kadar, onun hızına iner (Klasik oncu)
	const float Yr = FMath::DegreesToRadians(Ben.Yaw); const FVector2D F(FMath::Cos(Yr), FMath::Sin(Yr));
	FVector2D Dy; const FVector2D Pn = RotaNokta(Sp, &Dy); const float Yan0 = FVector2D::DotProduct(Ben.P - Pn, Sag(Dy));
	const float Bas0 = Arac == 2 ? 4.5f : 2.3f;
	auto Onde = [&](const FVector2D& P, float Boy, float Hz)
	{
		const FVector2D R = P - Ben.P; const float Al = FVector2D::DotProduct(R, F);
		if (Al <= 3.f || Al >= 80.f || FMath::Abs(FVector2D::DotProduct(R, Sag(F))) >= 2.2f) return;
		const float Ara = Al - Boy * 0.5f - Bas0 - (6.f + V * 1.4f);
		Hd = FMath::Min(Hd, FMath::Max(0.f, Hz + Ara * 0.3f));
	};
	for (const FTurSurucu& Tr : Trafikler)
	{
		if (!Tr.A || Tr.A->IsHidden() || FVector2D::DistSquared(Tr.P, Ben.P) > 6400.f) continue;
		const float Ty = FMath::DegreesToRadians(Tr.Yaw); FVector2D Td; const FVector2D Tn = RotaNokta(RotaS(Tr.P), &Td);
		if (FVector2D::DotProduct(FVector2D(FMath::Cos(Ty), FMath::Sin(Ty)), Td) * Yon < 0.f) continue;   // karşıdan gelen
		if (FMath::Abs(FVector2D::DotProduct(Tr.P - Tn, Sag(Td)) - Yan0) > 2.6f) continue;
		Onde(Tr.P, Tr.A->Boy, FMath::Max(0.f, Tr.Hiz));
	}
	// eskort sahaya varınca (son 40 m) engel sayılmaz: tır halkaya kadar gider
	if (EskortA && !EskortA->IsHidden() && EskortS >= 0.f && EskortS < H->DugS.Last() - 40.f) Onde(KvEskortP, EskortA->Boy, FMath::Clamp((FMath::Min(Sp + 75.f, H->DugS.Last() - 5.f) - EskortS) * 0.8f, 0.f, 14.f));
	const float HdOncu = Hd;
	// liman kapısı: durakta yumuşak durur, bariyer açılınca yola devam eder
	if ((KvPst == 1 || KvPst == 2) && !bKvKapiAcik) { const float Kk = KvKapiKalan(Sp); Hd = FMath::Min(Hd, Kk > 3.f ? FMath::Max(1.2f, FMath::Sqrt(2.f * FMath::Max(0.f, Kk - 2.f))) : 0.f); }
	// düzenlenmemiş turuncu engel: önünde yumuşak durur, ACİL EKİP düğmesi çıkar
	if (KvPst == 3) { const float Ek = KvEtutKalan(Sp); if (Ek > 0.f) Hd = FMath::Min(Hd, Ek > 3.f ? FMath::Max(1.2f, FMath::Sqrt(2.f * (Ek - 2.f))) : 0.f); }
	// varış: yumuşak yavaşlar, halkanın ortasında durur; TESLİM ET düğmesi çıkar
	const float Kal = FVector2D::Distance(Ben.P, KvHedef);
	if (Kal < 160.f) Hd = FMath::Min(Hd, Kal > 14.f ? FMath::Max(1.5f, FMath::Sqrt(2.f * FMath::Max(0.f, Kal - 9.f))) : FMath::Clamp((Kal - 2.5f) * 0.45f, 0.f, 1.5f));
	if (bKvTam) { static float Bs = 0.f; if (Sure > Bs + 20.f) { Bs = Sure; UE_LOG(LogTemp, Warning, TEXT("KERVAN destek: S %.0f, ayar %.0f, viraj %.0f, onde %.0f, varis %.0f, sinir %d, hiz %.0f km/sa"), Sp, KvSabit * 3.6f, HdViraj * 3.6f, HdOncu * 3.6f, Hd * 3.6f, KvLimit, V * 3.6f); } }
	return FMath::Min(Hd, KvLimit / 3.6f);   // akıllı sabitleyici: levhadaki sınırı aşmaz, sınır kalkınca ayarlı hıza döner
}

void ATurOyun::KvDestek(float Dt, float& Gaz, float& Dir, bool& bEl)
{
	if (!bKervan || H->DugS.Num() < 3 || Dt <= 0.f) return;   // molada (Dt 0) tutuş unutulmaz
	const bool bTuttu = bKvSeritTuttu; bKvSeritBekle = bKvSeritTuttu = false;
	// ilk sürüşte bir kez tanıtılır (Klasik SAVE.tips.adas)
	if (!bKvDestekIpucu && !bKvBelge && Sure > 6.f && KvToastT <= 0.f && !bKvTam && bKvBagli)
	{
		bKvDestekIpucu = true; if (!bOto) AyarKaydet();
		FString Ip = T(TEXT("Yeni: şerit takip, hız sabitleyici ve hız limitleyici. Sol alttaki düğmeler"), TEXT("New: lane keeping, cruise control and speed limiter. Buttons at the bottom left"));
		if (!bDokunmatik) Ip += T(TEXT(" (klavye L, K, J)"), TEXT(" (keyboard L, K, J)"));
		KvToastGoster(Ip, FLinearColor::FromSRGBColor(FColor(191, 228, 255)), 6.f);
	}
	const FTurOzellik& O = GOz[AracBas + Arac];
	const float V = Ben.Hiz, Sp = RotaS(Ben.P);
	const float Yr = FMath::DegreesToRadians(Ben.Yaw); const FVector2D F(FMath::Cos(Yr), FMath::Sin(Yr));
	FVector2D Dy; const FVector2D Pn = RotaNokta(Sp, &Dy); const float Yon = FVector2D::DotProduct(F, Dy) >= 0.f ? 1.f : -1.f;
	if (KvSabit > 0.f)
	{
		if (Gaz < -0.05f || bEl) { KvSabit = 0.f; KvToastGoster(T(TEXT("Hız sabitleyici kapalı"), TEXT("Cruise control off")), FLinearColor::FromSRGBColor(FColor(207, 227, 214)), 1.4f); }
		else if (Gaz <= 0.05f)
		{
			const float Hd = KvSabitHedef(Sp, Yon);
			// fren Klasik tır freninden sert olmaz (7 m/s²; Modern'in tam freni 26) ve fazlalık arttıkça büyür
			// ikinci terim Sur()'daki yuvarlanma direncini karşılar: hız hedefin altında dengelenmesin
			// gaz hedefe yaklaştıkça azalır (aç-kapa gaz yolcuyu sallıyordu); ekipte ivme konfor sınırının (2,6 m/s²) altında kalır
			Gaz = V < Hd ? FMath::Clamp(Hd - V + 0.05f * V / (O.Ivme * FMath::Max(0.08f, 1.f - V / O.MaxS)), 0.f, Arac == 2 ? 1.f : 2.4f / O.Ivme) : V > Hd + 1.6f ? -FMath::Min(7.f, (Arac == 0 ? 1.f : 2.f) + (V - Hd - 1.6f) * 2.f) / O.Fren : 0.f;
		}
	}
	if (bKvLimitle && Gaz > 0.f && V > KvLimit / 3.6f + 0.15f) Gaz = 0.f;
	if (!bKvSerit || FMath::Abs(Dir) > 0.04f) return;
	const float Kal = FVector2D::Distance(Ben.P, KvHedef);
	// Klasik LANE + 3,2 m'de devreye girer; girdikten sonra 9 m'ye kadar bırakmaz (geniş alınan virajda ortada kalmasın)
	if (FVector2D::Distance(Ben.P, Pn) > (bTuttu ? 9.f : 5.5f) || Kal < 6.f || V < 1.5f) { bKvSeritBekle = true; return; }   // yol dışı, halka, duruş
	// geniş alırken bakış kısalır: uzak nokta virajı içeriden kestirir
	bKvSeritTuttu = true;
	const float Ld = FMath::Max(Arac == 2 ? (KvSeritYan > 2.8f ? 8.f : 11.f) : 7.f, V * (Arac == 2 ? 1.1f : 0.8f));
	FVector2D Hy; FVector2D Hn = RotaNokta(Sp + Yon * Ld, &Hy); 
	// tır keskin sola dönüşü geniş alır: dorse içeri savrulup karşı şeride taşmasın (Klasik uyarısı: "Virajı geniş al")
	float Yan = 2.3f;
	if (Arac == 2)
	{
		FVector2D D0, D2, D3; RotaNokta(Sp + Yon * 5.f, &D0); RotaNokta(Sp + Yon * 25.f, &D2); RotaNokta(FMath::Max(0.f, Sp - Yon * 14.f), &D3);
		const float Sola = -FMath::Min((float)FVector2D::DotProduct(D2, Sag(D0)), (float)FVector2D::DotProduct(D0, Sag(D3)));
		KvSeritYan = FMath::FInterpTo(KvSeritYan, Sola > 0.4f ? 4.2f : 2.3f, Dt, 2.f); 
		int32 Yi = 0; H->YolUzakligi(Pn, &Yi); Yan = FMath::Min(KvSeritYan, FMath::Max(2.3f, H->Yol[Yi].HW - 0.4f));   // dar yolda bankete taşmaz
	}
	Hn = Kal < 30.f ? KvHedef : Hn + Sag(Hy) * Yan * Yon;
	const FVector2D R = Hn - Ben.P; const float L2 = FMath::Max(1.f, (float)R.Size());
	// saf takip: istenen dönüş hızı 2·v·sin(açı)/uzaklık; Sur()'daki direksiyon → dönüş hızı bağıntısı tersine çevrilir
	const float Ist = FMath::RadiansToDegrees(2.f * V * (float)FVector2D::DotProduct(R, Sag(F)) / (L2 * L2));
	const float Kz = O.Donus * FMath::Clamp(V / 6.f, 0.f, 1.f) * (1.f - 0.5f * FMath::Clamp(V / O.MaxS, 0.f, 1.f));
	Dir = FMath::Clamp(Ist / FMath::Max(1.f, Kz), -1.f, 1.f);
}

// ================================================================ yayalar
void ATurOyun::YayaKur()
{
	static const TCHAR* An[9] = { TEXT("Walk_Loop"), TEXT("Idle_Talking_Loop"), TEXT("Idle_TalkingPhone_Loop"), TEXT("Idle_FoldArms_Loop"),
		TEXT("Jog_Fwd_Loop"), TEXT("Roll"), TEXT("Hit_Knockback"), TEXT("Walk_Formal_Loop"), TEXT("Idle_Loop") };
	for (const TCHAR* A : An)
		YayaAnim.Add(LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Gen/Chars/A_Armature_%s.A_Armature_%s"), A, A)));
	// gövde: kıyafetlerin yapıldığı temel beden (SK_Hero, Ayaz'daki dövüşçülerle aynı); iskelet uyuşmazsa UAL mankeni
	USkeletalMesh* Govde = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_Hero.SK_Hero"));
	if (!Govde || (YayaAnim[0] && Govde->GetSkeleton() != YayaAnim[0]->GetSkeleton())) Govde = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_UAL.SK_UAL"));
	if (!Govde || !YayaAnim[0]) { UE_LOG(LogTemp, Warning, TEXT("TUR yaya: karakter/hareket yok")); return; }
	USkeletalMesh* Kiyafet[2] = { LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_Peasant.SK_Peasant")), LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_Ranger.SK_Ranger")) };
	USkeletalMesh* Sac[2] = { LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_HairParted.SK_HairParted")), LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_HairBuzzed.SK_HairBuzzed")) };
	UMaterialInterface* Atlas = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/M_Atlas.M_Atlas"));
	auto TexMat = [&](const TCHAR* Tex, FLinearColor Tint, float Rough) -> UMaterialInterface*
	{
		if (!Atlas) return G->Mat(Tint * 0.3f, 0, Rough, 0.f);
		UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(Atlas, this);
		if (UTexture* Tx = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/Gen/Tex/%s.%s"), Tex, Tex))) Mi->SetTextureParameterValue(TEXT("Tex"), Tx);
		Mi->SetVectorParameterValue(TEXT("Tint"), Tint);
		Mi->SetScalarParameterValue(TEXT("Rough"), Rough);
		return Mi;
	};
	// gerçek İstanbul sokağı: koyu lacivert/gri/bej/haki/bordo giysiler, ten ve saç tonları (ortak malzemeler, az çizim çağrısı)
	static const FLinearColor Giysi[8] = { {0.20f, 0.22f, 0.30f}, {0.42f, 0.42f, 0.44f}, {0.78f, 0.70f, 0.58f}, {0.36f, 0.38f, 0.26f},
		{0.48f, 0.16f, 0.16f}, {0.16f, 0.16f, 0.18f}, {0.62f, 0.64f, 0.70f}, {0.30f, 0.22f, 0.16f} };
	static const FLinearColor Ten[3] = { {1.6f, 1.32f, 1.15f}, {1.35f, 1.08f, 0.92f}, {1.0f, 0.8f, 0.66f} };
	static const FLinearColor SacR[3] = { {0.08f, 0.06f, 0.05f}, {0.26f, 0.17f, 0.1f}, {0.55f, 0.53f, 0.5f} };
	TArray<UMaterialInterface*> GiyM, TenM, SacM;
	for (int32 i = 0; i < 8; ++i) GiyM.Add(TexMat(Kiyafet[1] ? TEXT("T_Ranger_BaseColor") : TEXT("T_Peasant_BaseColor"), Giysi[i] * 1.6f, 0.8f));
	for (const FLinearColor& C : Ten) TenM.Add(TexMat(TEXT("T_Superhero_Male_Dark"), C, 0.55f));
	for (const FLinearColor& C : SacR) SacM.Add(TexMat(TEXT("T_Hair_1_BaseColor"), C, 0.5f));
	UMaterialInterface* Goz = G->Mat(FLinearColor(0.01f, 0.01f, 0.01f), 0, 0.2f, 0.f);

	AActor* Kok = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity);
	USceneComponent* R = NewObject<USceneComponent>(Kok, TEXT("YayaKok"));
	Kok->SetRootComponent(R); R->RegisterComponent();
	const FBoxSphereBounds B = Govde->GetBounds();
	const float Boy = FMath::Max(1.f, B.BoxExtent.Z * 2.f);
	const int32 N = bKervan ? ((PLATFORM_IOS || PLATFORM_ANDROID) ? 8 : 14) : ((PLATFORM_IOS || PLATFORM_ANDROID) ? 18 : 36);
	auto Ayarla = [](USkeletalMeshComponent* C)
	{
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(true); C->bCastDynamicShadow = true;
		C->SetCachedMaxDrawDistance(16000.f);
		C->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
		C->bEnableUpdateRateOptimizations = true;
	};
	for (int32 i = 0; i < N; ++i)
	{
		FTurYaya Y;
		Y.Sc = 178.f / Boy * G->Rng.FRandRange(0.9f, 1.06f);
		Y.Taban = -(B.Origin.Z - B.BoxExtent.Z) * Y.Sc;
		Y.bDur = bKervan || G->Rng.FRand() < 0.22f;   // köyde: evlerin önünde duran köylüler (Kervan Yolu)
		Y.DurAnim = 1 + G->Rng.RandRange(0, 2);
		if (Y.DurAnim == 3 && G->Rng.FRand() < 0.5f) Y.DurAnim = 8;
		Y.YurAnim = (YayaAnim[7] && G->Rng.FRand() < 0.3f) ? 7 : 0;
		USkeletalMeshComponent* M = NewObject<USkeletalMeshComponent>(Kok);
		M->SetSkeletalMeshAsset(Govde);
		Ayarla(M);
		M->SetupAttachment(R); M->RegisterComponent();
		M->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		UMaterialInterface* TM = TenM[G->Rng.RandRange(0, 2)];
		for (int32 k = 0; k < M->GetNumMaterials(); ++k)
		{
			const FString Sn = k < M->GetMaterialSlotNames().Num() ? M->GetMaterialSlotNames()[k].ToString().ToLower() : FString();
			M->SetMaterial(k, Sn.Contains(TEXT("eye")) ? Goz : TM);
		}
		auto Parca = [&](USkeletalMesh* PM, UMaterialInterface* Mt)
		{
			if (!PM) return;
			USkeletalMeshComponent* P = NewObject<USkeletalMeshComponent>(Kok);
			P->SetSkeletalMeshAsset(PM);
			Ayarla(P); P->SetCastShadow(false);
			P->SetupAttachment(M); P->RegisterComponent();
			P->SetLeaderPoseComponent(M);
			for (int32 k = 0; k < P->GetNumMaterials(); ++k) P->SetMaterial(k, Mt);
		};
		const int32 Gi = G->Rng.RandRange(0, 7);
		Parca(Kiyafet[Kiyafet[1] ? 1 : 0], GiyM[Gi]);   // tam kapalı gömlek-pantolon (köylü yeleği çıplak gövde gösteriyordu)
		UMaterialInterface* SM = SacM[G->Rng.FRand() < 0.18f ? 2 : G->Rng.RandRange(0, 1)];
		Parca(Sac[G->Rng.RandRange(0, 1)], SM);
		Parca(LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_Brows.SK_Brows")), SM);
		YayaMesh.Add(M);
		YayaYerlestir(Y, false);
		Yayalar.Add(Y);
	}
	UE_LOG(LogTemp, Log, TEXT("TUR yaya: %d iskeletli insan, %d hareket"), Yayalar.Num(), YayaAnim.Num());
}

void ATurOyun::YayaYerlestir(FTurYaya& Y, bool bYakin)
{
	const FVector2D Mrk = bYakin ? Ben.P : H->Dug[H->Nok(1)].P;
	for (int32 d = 0; d < 80; ++d)
	{
		const int32 Yi = G->Rng.RandRange(0, H->Yol.Num() - 1);
		const FTurYol& E = H->Yol[Yi];
		if (E.Len < (bKervan ? 5.f : 12.f) || !H->Karada(H->Dug[E.A].P) || (bKervan && !E.bAra && d < 70)) continue;
		const float Uz = FVector2D::Distance(H->Dug[E.A].P, Mrk);
		if (bYakin ? (Uz < 45.f || Uz > 140.f) : Uz > 150.f) continue;
		Y.Yol = Yi; Y.T = G->Rng.FRandRange(2.f, E.Len - 2.f); Y.Yon = G->Rng.FRand() < 0.5f ? 1 : -1; Y.Yan = G->Rng.FRand() < 0.5f ? 1 : -1;
		Y.Hiz = G->Rng.FRandRange(1.15f, 1.5f); Y.Kac = 0.f; Y.Savr = 0.f; Y.Off = FVector2D::ZeroVector; Y.Anim = -1;
		Y.P = H->Dug[E.A].P + E.Dir * Y.T + Sag(E.Dir) * (Y.Yan * (E.HW + (bKervan ? 2.6f : 1.3f)));
		return;
	}
	Y.P = FVector2D(1e5f, 1e5f);   // uygun yer yok: gizli bekler
}

void ATurOyun::Yaya(float Dt)
{
	if (!YayaMesh.Num() || bOlcSakin) return;
	const float Sp = Ben.V.Size();
	const FVector2D Vn = Sp > 0.5f ? Ben.V / Sp : FVector2D::ZeroVector;
	for (int32 i = 0; i < Yayalar.Num(); ++i)
	{
		FTurYaya& Y = Yayalar[i];
		USkeletalMeshComponent* M = YayaMesh[i];
		const FTurYol* E = &H->Yol[Y.Yol];
		const bool bKaciyor = Y.Kac > 0.f;
		if (!Y.bDur && !bKaciyor)
		{
			Y.T += Y.Yon * Y.Hiz * Dt;
			if (Y.T < 0.f || Y.T > E->Len)
			{
				// köşeye geldi: aynı kaldırım kenarından başka sokağa döner
				const int32 Dn = Y.T < 0.f ? E->A : E->B;
				TArray<int32> Sec; for (int32 yi : H->Kom[Dn]) if (yi != Y.Yol && H->Yol[yi].Len > (bKervan ? 1.f : 6.f)) Sec.Add(yi);   // Kervan'da virajda parçalar 2 m'ye iner
				if (Sec.Num()) Y.Yol = Sec[G->Rng.RandRange(0, Sec.Num() - 1)];
				E = &H->Yol[Y.Yol];
				if (E->A == Dn) { Y.Yon = 1; Y.T = 0.3f; } else { Y.Yon = -1; Y.T = E->Len - 0.3f; }
			}
		}
		const FVector2D Taban2 = H->Dug[E->A].P + E->Dir * Y.T + Sag(E->Dir) * (Y.Yan * (E->HW + (bKervan ? 2.6f : 1.3f)));
		// araç üstüne geliyorsa (önünde, yolu üstünde, 1.5 sn içinde varacak): yana atlar; çok yakınsa yuvarlanır
		const FVector2D Rel = Y.P - Ben.P;
		const float Dd = Rel.Size();
		if (!bKaciyor && Sp > 3.f && Dd < 22.f)
		{
			const float Ileri = FVector2D::DotProduct(Rel, Vn);
			const FVector2D Yan = Rel - Vn * Ileri;
			if (Ileri > -1.5f && Yan.Size() < 3.4f && Ileri / Sp < 1.5f)
			{
				FVector2D Ev = Yan.Size() > 0.2f ? Yan.GetSafeNormal() : Sag(Vn) * (float)Y.Yan;
				Y.Ev = Ev; Y.Kac = Dd < 7.f ? 0.95f : 1.1f;
				Y.Anim = -1;   // yeni hareket seçilsin
			}
		}
		int32 Iste = Y.bDur ? Y.DurAnim : Y.YurAnim;
		float Rate = Y.bDur ? 1.f : Y.Hiz / 1.3f;
		FVector2D Yon2 = E->Dir * (float)Y.Yon;
		Y.Savr -= Dt;
		if (Y.Kac > 0.f)
		{
			Y.Kac -= Dt;
			const bool bYuv = Dd < 7.f && YayaAnim[5];
			Y.Off += Y.Ev * (bYuv ? 5.2f : 4.2f) * Dt;
			Iste = Y.Savr > 0.f ? 6 : (bYuv ? 5 : 4); Rate = 1.f; Yon2 = Y.Savr > 0.f ? -Y.Ev : Y.Ev;
		}
		else if (Y.Off.SizeSquared() > 0.01f)
		{
			// kaldırımdaki yerine yürüyerek döner
			const FVector2D Geri = -Y.Off.GetSafeNormal();
			Y.Off += Geri * FMath::Min(1.4f * Dt, Y.Off.Size());
			Iste = 0; Rate = 1.05f; Yon2 = Geri;
		}
		// kaçamadıysa: çarpılır, savrulur, araç yavaşlar (içinden geçmez)
		if (Sp > 3.f && Dd < 1.6f && Y.Savr <= 0.f)
		{
			Y.Savr = 1.2f;
			Y.Ev = (Vn + (Rel.GetSafeNormal() * 0.8f)).GetSafeNormal(); Y.Kac = 0.8f;
			Y.Off += Y.Ev * 1.2f; Ben.V *= 0.82f; Sarsinti = FMath::Max(Sarsinti, 0.35f);
			Iste = YayaAnim[6] ? 6 : 5; Y.Anim = -1;
		}
		Y.P = Taban2 + Y.Off;
		if (FVector2D::Distance(Y.P, Ben.P) > 170.f) { YayaYerlestir(Y, true); M->SetVisibility(Y.P.X < 9e4f, true); continue; }
		// duranlar: araç yaklaşınca dönüp ona bakar (Kervan Yolu köylüleri gibi)
		if (Y.bDur && Y.Kac <= 0.f && Y.Off.SizeSquared() < 0.01f)
			Yon2 = (Sp > 2.f && Dd < 30.f) ? (Ben.P - Y.P).GetSafeNormal() : Sag(E->Dir) * (float)-Y.Yan;
		if (!Yon2.IsNearlyZero())
		{
			const float Hedef = FMath::RadiansToDegrees(FMath::Atan2(Yon2.Y, Yon2.X));
			Y.Yaw += FMath::FindDeltaAngleDegrees(Y.Yaw, Hedef) * FMath::Min(1.f, Dt * (Y.Kac > 0.f ? 14.f : 5.f));
		}
		if (!YayaAnim.IsValidIndex(Iste) || !YayaAnim[Iste]) Iste = 0;
		if (Iste != Y.Anim)
		{
			Y.Anim = Iste;
			M->PlayAnimation(YayaAnim[Iste], Iste != 5 && Iste != 6);
			if (Y.bDur && Iste == Y.DurAnim) M->SetPosition(G->Rng.FRandRange(0.f, 3.f), false);
		}
		M->SetPlayRate(Rate);
		const float Z = (bKervan ? 3.f : (Y.Off.Size() > 1.4f ? 2.f : (H->Karada(Taban2) ? 20.f : 30.f))) + Y.Taban + H->Z(Y.P) * 100.f;
		M->SetWorldLocationAndRotation(FVector(Y.P.X * 100.f, Y.P.Y * 100.f, Z), FRotator(0, Y.Yaw - 90.f, 0));
		M->SetWorldScale3D(FVector(Y.Sc));
	}
}

// ================================================================ vapurlar (Şehir Hatları gibi: beyaz üst yapı, siyah karina, sarı baca)
void ATurOyun::VapurKur()
{
	const TArray<TArray<FVector2D>> R = {
		{ LL(41.0178, 28.9760), LL(41.0195, 28.9900), LL(41.0268, 29.0118) },              // Eminönü – Üsküdar
		{ LL(41.0218, 28.9800), LL(41.0180, 28.9960), LL(41.0050, 29.0120), LL(40.9925, 29.0215) },   // Karaköy – Kadıköy
		{ LL(41.0330, 28.9965), LL(41.0300, 29.0040), LL(41.0262, 29.0110) },              // Kabataş – Üsküdar
		{ LL(41.0405, 29.0080), LL(41.0350, 29.0110), LL(41.0280, 29.0128) },              // Beşiktaş – Üsküdar
	};
	auto M = [&](FLinearColor C, float Ro = 0.6f, float Pw = 0.f) { return G->Mat(C, 0, Ro, Pw); };
	for (int32 i = 0; i < R.Num(); ++i)
	{
		ATurArac* V = GetWorld()->SpawnActor<ATurArac>(ATurArac::StaticClass(), FTransform::Identity);
		if (!V) continue;
		const FLinearColor Ak(0.92f, 0.92f, 0.9f), Kara(0.06f, 0.06f, 0.07f), Cam(0.07f, 0.09f, 0.12f), Sari(0.95f, 0.75f, 0.15f);
		V->Par(G->Cube, FVector(0, 0, 0.4f), FVector(54.f, 10.6f, 2.2f), FRotator::ZeroRotator, M(Kara, 0.5f));
		for (int32 s = -1; s <= 1; s += 2) V->Par(G->Sph, FVector(s * 26.f, 0, 0.9f), FVector(14.f, 10.6f, 3.6f), FRotator::ZeroRotator, M(Kara, 0.5f));
		V->Par(G->Cube, FVector(0, 0, 2.3f), FVector(58.f, 11.4f, 1.6f), FRotator::ZeroRotator, M(Ak));
		for (int32 s = -1; s <= 1; s += 2) V->Par(G->Sph, FVector(s * 28.f, 0, 2.3f), FVector(10.f, 11.4f, 1.6f), FRotator::ZeroRotator, M(Ak));
		V->Par(G->Cube, FVector(0, 0, 4.6f), FVector(42.f, 9.8f, 2.8f), FRotator::ZeroRotator, M(Ak));
		V->Par(G->Cube, FVector(0, 0, 4.8f), FVector(42.1f, 9.9f, 0.9f), FRotator::ZeroRotator, M(Cam, 0.15f));
		V->Par(G->Cube, FVector(0, 0, 7.2f), FVector(30.f, 8.8f, 2.4f), FRotator::ZeroRotator, M(Ak));
		V->Par(G->Cube, FVector(0, 0, 7.35f), FVector(30.1f, 8.9f, 0.8f), FRotator::ZeroRotator, M(Cam, 0.15f));
		V->Par(G->Cube, FVector(11.f, 0, 9.3f), FVector(5.f, 7.f, 1.8f), FRotator::ZeroRotator, M(Ak));
		V->Par(G->Cube, FVector(13.55f, 0, 9.4f), FVector(0.1f, 6.6f, 0.8f), FRotator::ZeroRotator, M(Cam, 0.15f));
		V->Par(G->Cyl, FVector(-3.f, 0, 10.6f), FVector(2.4f, 2.4f, 5.f), FRotator::ZeroRotator, M(Sari, 0.5f));
		V->Par(G->Cyl, FVector(-3.f, 0, 13.4f), FVector(2.5f, 2.5f, 0.9f), FRotator::ZeroRotator, M(Kara, 0.5f));
		V->Par(G->Cyl, FVector(14.f, 0, 12.f), FVector(0.15f, 0.15f, 4.f), FRotator::ZeroRotator, M(Ak));   // direk
		V->Par(G->Cube, FVector(14.f, 0.55f, 13.4f), FVector(0.04f, 1.1f, 0.75f), FRotator::ZeroRotator, M(FLinearColor(0.8f, 0.04f, 0.04f)));   // bayrak
		Vapurlar.Add(V); VapurRota.Add(R[i]);
		float L = 0.f; for (int32 k = 1; k < R[i].Num(); ++k) L += FVector2D::Distance(R[i][k - 1], R[i][k]);
		VapurS.Add(G->Rng.FRandRange(0.f, L)); VapurBekle.Add(0.f); VapurYon.Add(i % 2 ? -1 : 1);
	}
}

void ATurOyun::Vapur(float Dt)
{
	for (int32 i = 0; i < Vapurlar.Num(); ++i)
	{
		const TArray<FVector2D>& R = VapurRota[i];
		float L = 0.f; for (int32 k = 1; k < R.Num(); ++k) L += FVector2D::Distance(R[k - 1], R[k]);
		if (VapurBekle[i] > 0.f)   // iskelede yolcu alıyor; kalkarken düdük çalar
		{
			VapurBekle[i] -= Dt;
			if (VapurBekle[i] <= 0.f && AmbW && FVector2D::Distance(FVector2D(Vapurlar[i]->GetActorLocation()) / 100.f, Ben.P) < 900.f) AmbW->Hit = 1.f;
		}
		else
		{
			VapurS[i] += VapurYon[i] * 7.5f * Dt;
			if (VapurS[i] > L || VapurS[i] < 0.f) { VapurS[i] = FMath::Clamp(VapurS[i], 0.f, L); VapurYon[i] *= -1; VapurBekle[i] = 18.f; }
		}
		float S = VapurS[i]; FVector2D P = R[0], D(1, 0);
		for (int32 k = 1; k < R.Num(); ++k)
		{
			const float Ls = FVector2D::Distance(R[k - 1], R[k]);
			if (S <= Ls || k == R.Num() - 1) { D = (R[k] - R[k - 1]).GetSafeNormal(); P = R[k - 1] + D * FMath::Min(S, Ls); break; }
			S -= Ls;
		}
		const float Hy = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)) + (VapurYon[i] < 0 ? 180.f : 0.f);
		const FRotator Mv = Vapurlar[i]->GetActorRotation();
		const float Yw = Mv.Yaw + FMath::FindDeltaAngleDegrees(Mv.Yaw, Hy) * FMath::Min(1.f, Dt * 0.6f);
		const float Dalga = FMath::Sin(GetWorld()->GetTimeSeconds() * 0.8f + i) * 0.6f;
		Vapurlar[i]->SetActorLocationAndRotation(FVector(P.X * 100.f, P.Y * 100.f, -130.f), FRotator(0, Yw, Dalga));
	}
}

// ================================================================ Mr. Anduv! FM
bool ATurOyun::RadyoCal(int32 Idx)
{
	if (Idx < 0 || Idx >= (int32)UE_ARRAY_COUNT(GRadyo)) return false;
	const FString Yol = FString::Printf(TEXT("/Game/Gen/Muzik/%s.%s"), GRadyo[Idx][0], GRadyo[Idx][0]);
	USoundBase* Ses = LoadObject<USoundBase>(nullptr, *Yol);
	if (!Ses) return false;
	if (!RadyoA) RadyoA = UGameplayStatics::CreateSound2D(this, Ses, 0.6f, 1.f, 0.f, nullptr, false, false);
	else { RadyoA->Stop(); RadyoA->SetSound(Ses); }
	if (!RadyoA) return false;
	RadyoA->Play();
	RadyoI = Idx; RadyoYazi = 6.f;
	return true;
}

void ATurOyun::RadyoSonraki()
{
	if (!bRadyoVar || !RadyoSira.Num()) return;
	bRadyo = true;
	RadyoK = (RadyoK + 1) % RadyoSira.Num();
	RadyoCal(RadyoSira[RadyoK]);
}

void ATurOyun::RadyoTick(float Dt)
{
	// -KvFmDene: FM açık başlar; 4 sn sonra kapatılır, 12 sn kapalı kalmalı; sonra açılır ve çalmalı
	static const bool bFmDene = FParse::Param(FCommandLine::Get(), TEXT("KvFmDene"));
	if (bOto && bFmDene && RadyoA)
	{
		static float Ft = 0.f; static int32 Fa = 0, Kendi = 0; Ft += Dt;
		if (Fa == 0) { bRadyo = true; if (Ft > 4.f) { UE_LOG(LogTemp, Warning, TEXT("KERVAN fm: acik, caliyor %d, sarki %d"), RadyoA->IsPlaying(), RadyoI); Bas(94); Fa = 1; Ft = 0.f; } }
		else if (Fa == 1) { if (bRadyo && !Kendi) { Kendi = 1; UE_LOG(LogTemp, Warning, TEXT("KERVAN fm: KENDILIGINDEN ACILDI (%.1f sn sonra)"), Ft); } if (Ft > 12.f) { UE_LOG(LogTemp, Warning, TEXT("KERVAN fm: kapatildi, 12 sn sonra kapali %d (1 olmali), faz %d"), !bRadyo, (int32)Faz); if (!bRadyo) Bas(94); Fa = 2; Ft = 0.f; } }
		else if (Fa == 2 && Ft > 2.f) { UE_LOG(LogTemp, Warning, TEXT("KERVAN fm: yeniden acildi %d, caliyor %d, sarki %d"), bRadyo, RadyoA->IsPlaying(), RadyoI); Fa = 3; }
	}
	RadyoYazi = FMath::Max(0.f, RadyoYazi - Dt);
	if (!bRadyoVar || !RadyoA) return;
	RadyoA->SetVolumeMultiplier(bRadyo && bSes ? (Faz == ETurFaz::Oyun ? 0.5f : 0.65f) * FmSes : 0.f);
	// FM kapalıyken şarkı duraklar: sesi sıfırlanan şarkıyı motor durduruyor, "şarkı bitti" sanılıp sıradakine geçilince FM kendiliğinden açılıyordu (Emre)
	RadyoA->SetPaused(!bRadyo || !bSes);
	if (!bRadyo || !bSes) return;   // yeniden açılınca sıradaki şarkıyla sürer
	if (!RadyoA->IsPlaying())
	{
		if (Faz != ETurFaz::Oyun) RadyoCal(0);           // menüde açılış teması döner
		else RadyoSonraki();
	}
	else if (Faz == ETurFaz::Oyun && RadyoI == 0) RadyoSonraki();   // oyuna geçince radyo başlar
}

bool ATurOyun::KvAyniYon(const FTurSurucu& S) const
{
	// Kariyer seferinde araç yükün gittiği yöne mi gidiyor? Klasik trafficStep: Marmara'nın iki yönlü yolunda trafik yalnız
	// karşıdan gelir (c.dir = -sgn; aynı yön yalnız bölünmüş yolda, sol şeritte)
	// Oyunda (Serbest ve Kariyer) araçlar KvTrafikAkis ile hep karşıdan doğar; bu yalnız menü ve sonuç ekranındaki taşımada kullanılır
	if (!bKervan || KvSeferN <= 0 || H->DugS.Num() < 2) return false;
	FVector2D D; RotaNokta(RotaS(H->Dug[H->Yol[S.Yol].A].P + H->Yol[S.Yol].Dir * S.T), &D);
	return FVector2D::DotProduct(H->Yol[S.Yol].Dir * (float)S.Yon, D) > 0.f;
}

void ATurOyun::YolaKoy(FTurSurucu& S, FRandomStream& R)
{
	const FTurYol& Y = H->Yol[S.Yol];
	S.bKaza = false; S.KazaT = 0.f; S.bFren = S.bKorna = false;   // yeni yere taşınan araç yeni araç sayılır (Klasik: c.hit yeni araçta sıfır)
	S.Yon = Y.bTek ? 1 : (R.FRand() < 0.5f ? 1 : -1);
	S.T = Y.Len > 4.f ? R.FRandRange(1.f, Y.Len - 1.f) : Y.Len * 0.5f;
	if (!Y.bTek && KvAyniYon(S)) S.Yon = -S.Yon;
	S.Serit = Y.bTek ? Y.HW * R.FRandRange(-0.5f, 0.5f) : Y.HW * R.FRandRange(0.3f, 0.6f);
	const FVector2D D = Y.Dir * (float)S.Yon;
	S.P = H->Dug[Y.A].P + Y.Dir * S.T + Sag(D) * S.Serit;
	S.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
}

void ATurOyun::SonrakiYol(FTurSurucu& S)
{
	// kavşakta yeni yol: tek yönlü yola ters girilmez, mümkünse geri dönülmez
	const FTurYol& Y = H->Yol[S.Yol];
	const int32 Dn = S.T < 0.f ? Y.A : Y.B;
	TArray<int32> Sec;
	for (int32 yi : H->Kom[Dn]) if (yi != S.Yol && (!H->Yol[yi].bTek || H->Yol[yi].A == Dn)) Sec.Add(yi);
	if (!Sec.Num()) for (int32 yi : H->Kom[Dn]) if (yi != S.Yol) Sec.Add(yi);
	const int32 Yeni = Sec.Num() ? Sec[G->Rng.RandRange(0, Sec.Num() - 1)] : S.Yol;
	const FTurYol& NY = H->Yol[Yeni];
	S.Yol = Yeni;
	// Kervan'da parçalar 10 m: taşan yol yeni parçaya geçer, araç her düğümde ileri atlamaz
	const float Art = bKervan ? FMath::Clamp(S.T < 0.f ? -S.T : S.T - Y.Len, 0.01f, NY.Len * 0.5f) : 0.5f;
	if (NY.A == Dn) { S.Yon = 1; S.T = Art; } else { S.Yon = -1; S.T = NY.Len - Art; }
	S.Serit = NY.bTek ? FMath::Clamp(S.Serit, -NY.HW * 0.5f, NY.HW * 0.5f) : FMath::Clamp(FMath::Abs(S.Serit), NY.HW * 0.3f, NY.HW * 0.6f);
}

void ATurOyun::KvTrafikKapat(FTurSurucu& S)
{
	// Klasik c.on = false; c.g.visible = false: araç yoldan kalkar, sürülmez ve hiçbir denetime girmez (uzakta, hızsız)
	S.bOn = false; S.Hiz = 0.f; S.V = FVector2D::ZeroVector; S.P = FVector2D(-1e6f, -1e6f);
	S.bYolVer = false; S.YolVer = S.YolVerV = 0.f; S.Vir = -1; S.bFren = S.bKorna = false; S.Sersem = 0.f;
	if (S.A) { S.A->DortluYak(false); S.A->SetActorHiddenInGame(true); S.A->SetActorLocation(FVector(0, 0, -5000.f)); }
}

void ATurOyun::KvTrafikAkis(float Dt)
{
	// Klasik trafficStep (doğum ve silinme), Serbest ve Kariyer'de aynı: aynı anda en çok 4 (telefon) / 5 araç; tır 2 m/s'den
	// hızlıyken 4–11 sn'de bir, tırın gittiği yönde 130–219 rota adımı (2,2 m) önde, karşıdan gelen şeritte bir araç doğar
	// (yol uçlarına 50 adımdan, başka araca 35 adımdan yakın değilse). Marmara'nın iki yönlü yolunda aynı yönde trafik yoktur
	// (aynı yön Klasik'te yalnız bölünmüş yolda, RG().cift). Araç tırın 60 m gerisinde kalınca ya da yol ucuna 40 adım kalınca kalkar.
	if (!bKervan || Faz != ETurFaz::Oyun || !Ben.A || H->DugS.Num() < 2 || H->Yol.Num() < 1) return;
	constexpr float Ad = 2.2f;   // Klasik NS = uzunluk / 2,2 + 1
	const float Len = H->DugS.Last();
	FVector2D Dr; const float Sp = RotaS(Ben.P); RotaNokta(Sp, &Dr);
	const float YR = FMath::DegreesToRadians(Ben.Yaw);
	const FVector2D Ft(FMath::Cos(YR), FMath::Sin(YR));
	const float Sgn = FVector2D::DotProduct(Dr, Ft) >= 0.f ? 1.f : -1.f;   // Klasik G.trSgn
	auto AracS = [&](const FTurSurucu& S) { return H->DugS[H->Yol[S.Yol].A] + S.T; };
	int32 Akt = 0;
	for (FTurSurucu& S : Trafikler)
	{
		if (!S.bOn) continue;
		const float Sx = AracS(S);
		if (Sx < 40.f * Ad || Sx > Len - 40.f * Ad || (Sx - Sp) * Sgn < (Arac == 2 && KvKanat() ? -80.f : -60.f))   // kanat 70 m: araç kanadın yanında kaybolmasın
			 { KvTrafikKapat(S); continue; }
		++Akt;
	}
	const int32 Mx = (PLATFORM_IOS || PLATFORM_ANDROID) ? 4 : 5;   // Klasik MOBILE ? 4 : 5
	KvTrT -= Dt;
	// yalnız deneme: -KvKarsi=S, tır o noktaya 90 m kala S'nin 40 m ötesine (-KvKarsiOn=) bir karşı araç koyar; karşılaşma şansa kalmaz
	bool bZorla = false; static float KrsS = -1.f, KrsOn = 40.f;
	{
		static bool bBak = false, bOldu = false;
		if (!bBak) { bBak = true; FParse::Value(FCommandLine::Get(), TEXT("KvKarsi="), KrsS); FParse::Value(FCommandLine::Get(), TEXT("KvKarsiOn="), KrsOn); }
		const float Kl = (KrsS - Sp) * Sgn;
		if (KrsS > 0.f && !bOldu && Kl > 0.f && Kl < 90.f)
		{
			bOldu = bZorla = true;
			for (FTurSurucu& O : Trafikler) if (O.bOn && FMath::Abs(AracS(O) - (KrsS + Sgn * KrsOn)) < 40.f) KvTrafikKapat(O);
			UE_LOG(LogTemp, Warning, TEXT("KERVAN tam karsi arac: tir S %.0f, arac S %.0f"), Sp, KrsS + Sgn * KrsOn);
		}
	}
	if (bZorla || (KvTrT <= 0.f && FMath::Abs(Ben.Hiz) > 2.f))
	{
		KvTrT = 4.f + G->Rng.FRand() * 7.f;
		if (bZorla || Akt < Mx)
		{
			TArray<int32, TInlineAllocator<16>> Bos;
			for (int32 k = 0; k < Trafikler.Num(); ++k) if (!Trafikler[k].bOn && Trafikler[k].A) Bos.Add(k);
			const float S0 = bZorla ? KrsS + Sgn * KrsOn : Sp + Sgn * (130 + G->Rng.RandRange(0, 89)) * Ad;
			bool bYer = Bos.Num() > 0 && S0 > 50.f * Ad && S0 < Len - 50.f * Ad;
			for (const FTurSurucu& O : Trafikler) if (bYer && O.bOn && FMath::Abs(AracS(O) - S0) < 35.f * Ad) bYer = false;
			if (bYer)
			{
				FTurSurucu& S = Trafikler[Bos[G->Rng.RandRange(0, Bos.Num() - 1)]];
				const int32 Yi = FMath::Clamp((int32)Algo::UpperBound(H->DugS, S0) - 1, 0, H->Yol.Num() - 1);
				const FTurYol& Y = H->Yol[Yi];
				S.Yol = Yi; S.T = FMath::Clamp(S0 - H->DugS[Y.A], 0.5f, FMath::Max(0.5f, Y.Len - 0.5f));
				S.Yon = Sgn > 0.f ? -1 : 1;   // Klasik c.dir = -sgn: karşıdan gelir
				S.Serit = FMath::Min(2.3f, Y.HW * 0.6f);   // Klasik c.off = -LANE (2,3 m); rastgele yerde orta çizgiye 1,4 m'ye kadar sokuluyordu
				S.bOn = true; S.bKaza = false; S.KazaT = 0.f; S.bFren = S.bKorna = false; S.bYolVer = false; S.YolVer = S.YolVerV = 0.f; S.Vir = -1; S.Sersem = 0.f;
				S.Hiz = S.Hedef;   // Klasik c.cur tanımsız: araç kendi hızıyla başlar
				const FVector2D D = Y.Dir * (float)S.Yon;
				S.P = H->Dug[Y.A].P + Y.Dir * S.T + Sag(D) * S.Serit; S.V = D * S.Hiz;
				S.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
				S.A->SetActorHiddenInGame(false);
				S.A->SetActorLocationAndRotation(H->W(S.P), H->Duz(S.P, S.Yaw));
				++KvDoganN; ++Akt;
				if (FVector2D::DotProduct(D, Y.Dir) * Sgn > 0.f) ++KvAyniN;   // yol boyunca (virajda burun yönü yanıltır)
			}
		}
	}
	KvAktifEnCok = FMath::Max(KvAktifEnCok, Akt);
}

void ATurOyun::Trafik(float Dt)
{
	if (bOlcSakin) return;   // -KvAgacOlc
	KvTrafikAkis(Dt);
	// trafiğin içinden geçmeyeceği gövdeler: oyuncunun aracı, kanat dorsesi (şahmerdandan arka bojiye ≈58 m, dorse açısıyla)
	// ve eskort. Eskiden yalnız çekici bakılıyordu; dorse ve eskort trafiğe görünmüyordu (Emre 7 Ara: "arabalar içimizden geçiyor").
	TArray<FKvEngel, TInlineAllocator<72>> Govdeler;
	auto GovdeEkle = [&](const FVector2D& Mrk, float YawD, float Boy, float En)
	{
		const float YR = FMath::DegreesToRadians(YawD);
		const FVector2D F(FMath::Cos(YR), FMath::Sin(YR));
		const float Uz = FMath::Max(0.f, Boy * 0.5f - En * 0.5f);
		const int32 Nn = FMath::Max(1, FMath::RoundToInt(Uz / 1.4f) + 1);
		for (int32 q = 0; q < Nn; ++q) Govdeler.Add(FKvEngel{ Mrk + F * (Nn == 1 ? 0.f : -Uz + 2.f * Uz * q / (Nn - 1)), En * 0.5f });
	};
	if (Ben.A && !Ben.A->IsHidden())
	{
		GovdeEkle(Ben.P, Ben.Yaw, Ben.A->Boy, Ben.A->Genis);
		if (Dorse && !Dorse->IsHidden())
		{
			const float YR = FMath::DegreesToRadians(Ben.Yaw);
			const FVector2D Kp = Ben.P - FVector2D(FMath::Cos(YR), FMath::Sin(YR)) * 1.5f;   // KervanTir ile aynı şahmerdan
			const FVector2D Fd(FMath::Cos(DorseTh), FMath::Sin(DorseTh));
			const float Db = KvKanat() ? KvUz + 12.5f : KvUz + 12.9f;   // kanat dorsesi arka bojiyle 58,5 m; kasa dorsesi (uzamamış) 12,9 m
			for (float d = 0.f; d <= Db; d += 1.4f) Govdeler.Add(FKvEngel{ Kp - Fd * d, 1.3f });
		}
	}
	if (EskortA && !EskortA->IsHidden()) GovdeEkle(KvEskortP, KvEskortYaw, EskortA->Boy, EskortA->Genis);
	if (EskortB && !EskortB->IsHidden()) GovdeEkle(KvEskortBP, KvEskortBYaw, EskortB->Boy, EskortB->Genis);
	// dorse ve yükün araca değmesi (Klasik hitTr). Klasik kanatta yükün 0,6–1,7 m yarıçaplı noktalarına bakar ve aracın
	// tavanından (otomobil 2,3 m + 0,4) yüksekte kalan kanat noktasını saymaz; Modern'de aynı noktalar (kökten 6…70 m) Modern
	// kanadının alt kenar yüksekliğiyle süzülür, ayrıca görünen dorse gövdesi (ön güverte, teleskopik omurga, arka boji) de değer.
	struct FKvYukN { FVector2D P; float R; float D = 0.f; };
	TArray<FKvYukN, TInlineAllocator<40>> YukN;
	if (Dorse && !Dorse->IsHidden() && Ben.A && !KvKanat())
	{
		// Klasik hitTr (kanat dışı yük): dorse ekseninde 3, 7, 11 m, kulede 3, 8, 13, 18, 22 m; yarıçap 1,4 m
		const float YR = FMath::DegreesToRadians(Ben.Yaw);
		const FVector2D Kp = Ben.P - FVector2D(FMath::Cos(YR), FMath::Sin(YR)) * 1.5f;
		const FVector2D Fd(FMath::Cos(DorseTh), FMath::Sin(DorseTh));
		if (KvKule()) for (float d : { 3.f, 8.f, 13.f, 18.f, 22.f }) YukN.Add(FKvYukN{ Kp - Fd * d, 1.4f, d });
		else for (float d : { 3.f, 7.f, 11.f }) YukN.Add(FKvYukN{ Kp - Fd * d, 1.4f, d });
	}
	else if (Dorse && !Dorse->IsHidden() && Ben.A)
	{
		const float YR = FMath::DegreesToRadians(Ben.Yaw);
		const FVector2D Kp = Ben.P - FVector2D(FMath::Cos(YR), FMath::Sin(YR)) * 1.5f;
		const FVector2D Fd(FMath::Cos(DorseTh), FMath::Sin(DorseTh));
		for (float d : { 1.f, 4.f, 7.f, 10.f, 13.f, KvUz + 8.5f, KvUz + 10.5f, KvUz + 12.5f }) YukN.Add(FKvYukN{ Kp - Fd * d, 1.28f, d });   // güverte ve boji (2,55 m)
		for (float d = 16.f; d <= KvUz + 6.f; d += 4.f) YukN.Add(FKvYukN{ Kp - Fd * d, 0.45f, d });                          // omurga (0,9 m)
		for (float d : { 6.f, 14.f, 24.f, 34.f, 44.f, 54.f, 62.f, 70.f })
		{
			const float Yk = 3.6f + 2.3f * FMath::Clamp(d / 56.5f, 0.f, 1.3f) + d * FMath::Sin(KvBl);
			const float U = FMath::Clamp((d - 3.4f) / 66.6f, 0.f, 1.f);
			const float Veter = U < 0.16f ? FMath::Lerp(3.0f, 4.2f, U / 0.16f) : FMath::Lerp(4.2f, 0.55f, (U - 0.16f) / 0.84f);
			if (Yk - Veter * 0.5f > 2.3f + 0.4f) continue;
			YukN.Add(FKvYukN{ Kp - Fd * d * FMath::Cos(KvBl), d < 16.f ? 1.7f : (d < 40.f ? 1.1f : 0.6f), d });
		}
	}
	auto YukDegdi = [&](const FTurSurucu& S) -> bool
	{
		if (!S.A || S.A->IsHidden()) return false;
		const float YR = FMath::DegreesToRadians(S.Yaw);
		const FVector2D F(FMath::Cos(YR), FMath::Sin(YR));
		const float Uz = FMath::Max(0.f, S.A->Boy * 0.5f - S.A->Genis * 0.5f), Ry = S.A->Genis * 0.5f;
		for (float u = -Uz; u <= Uz + 0.01f; u += FMath::Max(0.7f, Uz))
			for (const FKvYukN& Q : YukN) if (FVector2D::Distance(S.P + F * u, Q.P) < Ry + Q.R) { KvDegD = Q.D; return true; }
		return false;
	};
	// Klasik ahead = (c.i − ti)·sgn·ds: uzaklık ve yön yol boyunca ölçülür. Tırın burnuna göre ölçülünce keskin virajda araç
	// yol vermeyi yarıda bırakıp dorseye ya da kanada giriyordu
	const bool bYolBoyu = bKervan && Faz == ETurFaz::Oyun && Ben.A && H->DugS.Num() > 1;
	float SBen = 0.f, SgnBen = 1.f;
	if (bYolBoyu) { FVector2D Db; SBen = RotaS(Ben.P); RotaNokta(SBen, &Db); const float Yb = FMath::DegreesToRadians(Ben.Yaw); SgnBen = FVector2D::DotProduct(Db, FVector2D(FMath::Cos(Yb), FMath::Sin(Yb))) >= 0.f ? 1.f : -1.f; }
	const bool bKuleYol = bYolBoyu && KvKule() && Arac == 2 && Dorse && !Dorse->IsHidden();
	if (bKuleYol && KvDarBoy != H->DugS.Last()) KvDarBul();
	for (FTurSurucu& S : Trafikler)
	{
		if (bKervan && !S.bOn) continue;   // Klasik c.on: yolda olmayan araç sürülmez
		// Klasik trafficStep birebir: karşıdan gelen araç dorseli tırı 170 m'de görünce sağa çekilir (şerit + 1,9 m) ve yavaşlar;
		// ağır yükte (kanat, HEAVY) 130 m'den yakında durmadan 2,5 / 2,8 m/s ile geçer, öbür durumda hızının %45'i; tır 25 m
		// geride kalınca bırakır. Yana kayma ileri hızla sınırlı (en çok hızın %30'u, 2,5 m/s; 1,2 m/s² yumuşak). Yalnız
		// dorseli tırda; otomobil ve sirensiz acil araçta karşı araç kendi şeridinde devam eder (Emre 8 Ara, 11 Ara).
		const bool bTirYol = bKervan && Arac == 2 && Faz == ETurFaz::Oyun && Dorse && !Dorse->IsHidden() && Ben.A;
		float YvHedef = -1.f;
		{
			const FVector2D Dk = H->Yol[S.Yol].Dir * (float)S.Yon;
			const float YR = FMath::DegreesToRadians(Ben.Yaw);
			const FVector2D Ft(FMath::Cos(YR), FMath::Sin(YR));
			const float Ahead = bYolBoyu ? (H->DugS[H->Yol[S.Yol].A] + S.T - SBen) * SgnBen : FVector2D::DotProduct(S.P - Ben.P, Ft);
			const bool bKarsi = bYolBoyu ? S.Yon * SgnBen < 0.f : FVector2D::DotProduct(Dk, Ft) < -0.5f;
			if (!bTirYol) S.bYolVer = false;
			else if (bKarsi && Ahead > 0.f && Ahead < 170.f) { if (!S.bYolVer) S.Vir = -1; S.bYolVer = true; }
			else if (Ahead < -(KvKanat() ? 64.f : KvKule() ? 40.f : 25.f) || !bKarsi) S.bYolVer = false;   // Klasik −25 m; kule dorsesinin ucu 32 m geride, 58 m'lik kanat dorsesi geçmeden şeride dönülmez
			// viraj (Klasik c.vir): yol vermeye başlarken bir kez bakılır. Araç virajın dibindeyse (2) ve yük kanatsa kanat ucu karşı
			// şeridi süpüreceğinden yol ekseninden 6,6 m'ye (banket) çekilir; viraj ilerideyse (1) 130 m'den önce de yavaşlar.
			// Klasik'te 6,6 m banket yalnız kanatta (c.vir===2 && type==='kanat'). Modern'de kule dorsesinin dümenli arka bojisi keskin
			// virajda karşı şeride 5,8 m'ye kadar taşar ve segment katıdır: aynı kural kulede de uygulanır (Dell, S 7789'da değmişti).
			const bool bUzunYuk = KvKanat() || KvKule();
			if (!S.bYolVer) S.Vir = -1;
			else if (S.Vir < 0) { S.Vir = KvViraj(S.P, Dk); ++KvVirSay[S.Vir]; }
			// Modern'de dorse omurgası da katı (Klasik'te yalnız kanat noktaları, onlar aracın üstünden geçer): yol verdikten sonra
			// viraja giren araç da bankete çekilir, kanadın altındaki dorse ona sürtmez
			// (viraj uzaktayken 1 alan araç da: eskiden 1'de kalıp yalnız 1,9 m çekiliyor, duruyor, kule ona değiyordu)
			else if (S.Vir != 2 && bUzunYuk && KvViraj(S.P, Dk) == 2) S.Vir = 2;
			const float OffT = S.bYolVer ? ((S.Vir == 2 && bUzunYuk) ? FMath::Max(1.9f, 6.6f - FMath::Abs(S.Serit)) : 1.9f) : 0.f;
			const float Lm = FMath::Min(2.5f, 0.3f * FMath::Max(0.f, S.Hiz));
			const float Hd = FMath::Clamp((OffT - S.YolVer) * 0.8f, -Lm, Lm);
			S.YolVerV += FMath::Clamp(Hd - S.YolVerV, -1.2f * Dt, 1.2f * Dt);
			S.YolVerV = FMath::Clamp(S.YolVerV, -Lm, Lm);
			S.YolVer += S.YolVerV * Dt;
			// Klasik c.agir: ağır yükte (HEAVY) her zaman; öbür yükte aracın gerisinde yol eğriyse. Ağır değilse 45 m'den yakında yavaşlar,
			// kenara çekilmişken 4,2 m/s ile geçer (ağırda 2,8).
			if (S.bYolVer)
			{
				const bool bAgir = KvAgirYuk() || (Ahead > 0.f && Ahead < 170.f && KvAgirBak(S.P, Dk, Ahead));
				YvHedef = (Ahead > 0.f && (bAgir || Ahead < 45.f) && (Ahead < 130.f || S.Vir == 1)) ? FMath::Min(S.Hedef, FMath::Abs(S.YolVer - OffT) > 0.35f ? 2.5f : (bAgir ? 2.8f : 4.2f)) : S.Hedef * 0.45f;
				// Kulede dar viraj: karşıdan gelen araç viraja girmeden, girişten 14 m önce bekler; dorsenin kuyruğu virajdan çıkınca
				// geçer. Viraja önceden girmiş araç, tır uzaktayken beklemeden çıkar. Klasik'te yok: orada araç virajın içinde durur, kule
				// üstünden geçer; Modern'de kule katı olduğundan değiyordu (Dell, S 7789).
				if (bKuleYol)
				{
					const float Ks = SBen + Ahead * SgnBen;
					for (const FVector2D& Q : KvDar)
					{
						const float Gir = SgnBen > 0.f ? Q.Y : Q.X, Cik = SgnBen > 0.f ? Q.X : Q.Y;   // aracın virajı gördüğü ve terk ettiği uç
						if ((SBen - Gir) * SgnBen > 34.f) continue;                                     // tırın kuyruğu virajdan çıktı
						const float Kalan = (Ks - Gir) * SgnBen - 14.f;
						if (Kalan > -4.f && Kalan < 45.f) YvHedef = FMath::Min(YvHedef, FMath::Max(0.f, Kalan * 0.6f));
						else if (Kalan <= -4.f && (Ks - Cik) * SgnBen > -8.f && Ahead > 40.f) YvHedef = FMath::Max(YvHedef, 6.f);
					}
				}
			}
		}
		// Klasik trafficStep (c.brake / c.honk): karşıdan gelen araç 0–90 m öndeyken oyuncu onun şeridindeyse (aracın o anki ya da
		// asıl şerit konumuna yarı en + 1,45 m'den yakın) araç frene basıp durur; oyuncunun gövdesi orta çizgiyi geçmişse (kendi
		// tarafına 0,9 m'den az kalmışsa) araç bir kez korna çalar, "Karşı şeritte araç var! Sağ şeride geç" (2,5 sn'de bir).
		// Oyuncu şeritten çıkınca ve araç 10 m'den uzaktaysa fren bırakılır. Kervan'da her araçta (tır, ekip, servis).
		if (bKervan && Faz == ETurFaz::Oyun && Ben.A && !Ben.A->IsHidden())
		{
			const FTurYol& Yk = H->Yol[S.Yol];
			const FVector2D Dk = Yk.Dir * (float)S.Yon;
			const FVector2D Ax = H->Dug[Yk.A].P + Yk.Dir * S.T;
			// oyuncunun yanal konumu (+: aracın kendi şeridi). Klasik tOff = laneOf(ti, x, z): oyuncunun KENDİ bulunduğu yerde ölçülür;
			// aracın yol parçası uzatılarak ölçülürse virajda sağ şeritteki tır karşı şeritte sanılıyordu
			FVector2D Do, Da; const FVector2D Po = RotaNokta(RotaS(Ben.P), &Do); RotaNokta(RotaS(Ax), &Da);
			const float Lat = FVector2D::DotProduct(Ben.P - Po, Sag(Do)) * (FVector2D::DotProduct(Dk, Da) >= 0.f ? 1.f : -1.f);
			const float YR = FMath::DegreesToRadians(Ben.Yaw);
			const FVector2D Ft(FMath::Cos(YR), FMath::Sin(YR));
			const float Ahead = bYolBoyu ? (H->DugS[H->Yol[S.Yol].A] + S.T - SBen) * SgnBen : FVector2D::DotProduct(S.P - Ben.P, Ft);
			const bool bKarsi = bYolBoyu ? S.Yon * SgnBen < 0.f : FVector2D::DotProduct(Dk, Ft) < -0.5f;
			const float Pay = S.A->Genis * 0.5f + 1.45f;
			const bool bSeritte = FMath::Abs(Lat - (S.Serit + S.YolVer)) < Pay;
			if (bKarsi && (bSeritte || FMath::Abs(Lat - S.Serit) < Pay) && Ahead > 0.f && Ahead < 90.f)
			{
				S.bFren = true;
				if (!S.bKorna && -Lat < 0.9f)
				{
					S.bKorna = true; KvKorna();
					if (KvUyariT <= 0.f) { KvToastGoster(T(TEXT("Karşı şeritte araç var! Sağ şeride geç"), TEXT("Oncoming traffic! Move back to the right lane")), FLinearColor(1.f, 0.54f, 0.5f), 2.2f); KvUyariT = 2.5f; }
				}
			}
			else if (S.bFren && ((!bSeritte && Ahead > 10.f) || Ahead <= 0.f || !bKarsi)) S.bFren = false;
		}
		else S.bFren = false;
		const FTurYol& Y = H->Yol[S.Yol];
		if (S.Sersem > 0.f) { S.Sersem -= Dt; S.Hiz = FMath::FInterpTo(S.Hiz, 0.f, Dt, 5.f); }
		else
		{
			float Hedef = YvHedef >= 0.f ? YvHedef : S.Hedef;
			if (S.bFren) Hedef = 0.f;   // Klasik c.brake: oyuncu şeridindeyken araç durur
			const FVector2D D = Y.Dir * (float)S.Yon;
			for (const FTurSurucu& O : Trafikler)
			{
				if (&O == &S || !O.bOn) continue;
				const FVector2D R = O.P - S.P;
				const float On = FVector2D::DotProduct(R, D), Yn = FMath::Abs(FVector2D::DotProduct(R, Sag(D)));
				if (On > 0.f && On < 14.f && Yn < 2.2f) Hedef = FMath::Min(Hedef, (On - 6.f) * 1.2f);
			}
			// oyuncunun aracı (park hâlinde, sonuç ekranında ya da yamuk duruşta da), Kervan'da dorsesi ve eskortu:
			// gövdelerin boyu boyunca noktalara bak, şeride taşan bir kısım varsa arkasında dur; trafik araçtan geçmez (Emre 7 Ara)
			for (const FKvEngel& E : Govdeler)
			{
				const FVector2D R = E.P - S.P;
				const float On = FVector2D::DotProduct(R, D), Yn = FMath::Abs(FVector2D::DotProduct(R, Sag(D)));
				if (On > 0.f && On < 13.f + S.A->Boy * 0.5f && Yn < E.R + S.A->Genis * 0.5f + 0.4f) Hedef = FMath::Min(Hedef, (On - S.A->Boy * 0.5f - 3.5f) * 1.0f);
			}
			// trafik ışığı: kırmızı/sarıda kavşağın önündeki çizgide dur
			{
				const int32 Dn = S.Yon > 0 ? Y.B : Y.A;
				const float Kalan = S.Yon > 0 ? Y.Len - S.T : S.T;
				const float Cz = H->Dug[Dn].R + 4.5f;
				if (Kalan > Cz - 3.f && Kalan < Cz + 35.f && H->IsikRengi(Dn, S.Yol, GetWorld()->GetTimeSeconds()) >= 0 && H->IsikRengi(Dn, S.Yol, GetWorld()->GetTimeSeconds()) != 2)
					Hedef = FMath::Min(Hedef, FMath::Max(0.f, (Kalan - Cz) * 0.7f));
			}
			S.Hiz = FMath::FInterpConstantTo(S.Hiz, FMath::Max(0.f, Hedef), Dt, 6.f);
		}
		S.T += S.Yon * S.Hiz * Dt;
		if (S.T < 0.f || S.T > Y.Len) SonrakiYol(S);
		// oyuncudan çok uzaklaşan araç, oyuncunun 150–450 m çevresinde bir yola taşınır
		// (Kariyer'de aynı yöne kalan araç da: sefer başında ya da yol ucunda geri dönünce, oyuncunun yanında değilken)
		const float Ouz = FVector2D::Distance(S.P, Ben.P);
		// sefer başında (Sure ilk an, kamera kesmesi) hepsi; sonra yalnız uzakta ya da tırın arkasındaysa: gözün önünde kaybolmaz
		const bool bKvAkis = bKervan && Faz == ETurFaz::Oyun;   // oyunda Klasik doğum/silinme (KvTrafikAkis) geçerli, taşıma yok
		bool bTasi = !bKvAkis && Ouz > 650.f;
		if (!bKvAkis && !bTasi && KvSeferN > 0 && KvAyniYon(S))
		{
			const float YrB = FMath::DegreesToRadians(Ben.Yaw);
			const bool bArkada = FVector2D::DotProduct(S.P - Ben.P, FVector2D(FMath::Cos(YrB), FMath::Sin(YrB))) < 0.f;
			bTasi = (!bKvBagli && Sure < 0.3f) || Ouz > 300.f || (bArkada && Ouz > 60.f);
			if (bTasi && Faz == ETurFaz::Oyun) { ++KvTasiN; if (Sure >= 0.3f && !bArkada) KvTasiOnEn = FMath::Min(KvTasiOnEn, Ouz); }
		}
		if (bTasi)
			for (int32 d = 0; d < 30; ++d)
			{
				const int32 Yi = G->Rng.RandRange(0, H->Yol.Num() - 1);
				const float Uz = FVector2D::Distance(H->Dug[H->Yol[Yi].A].P, Ben.P);
				if (Uz > 150.f && Uz < 450.f) { S.Yol = Yi; YolaKoy(S, G->Rng); break; }
			}
		const FTurYol& Y2 = H->Yol[S.Yol];
		const FVector2D D2 = Y2.Dir * (float)S.Yon;
		const FVector2D Hd = H->Dug[Y2.A].P + Y2.Dir * S.T + Sag(D2) * (S.Serit + S.YolVer);
		S.V = D2 * S.Hiz;
		S.P = FMath::Lerp(S.P, Hd, FMath::Min(1.f, Dt * 6.f));
		const float HY = FMath::RadiansToDegrees(FMath::Atan2(D2.Y, D2.X));
		S.Yaw = S.Yaw + FMath::FindDeltaAngleDegrees(S.Yaw, HY) * FMath::Min(1.f, Dt * 5.f);
		S.A->SetActorLocationAndRotation(H->W(S.P), H->Duz(S.P, S.Yaw));
		if (bKervan && bOto)
		{
			// denetim: aracın dış yanı görünen eksenden ne kadar uzak (yol yarı eni 4,6 m, banketle 6,4 m), iç yanı orta çizgiyi geçiyor mu
			float En = 1e9f, Yn = 0.f;
			for (int32 y = FMath::Max(0, S.Yol - 3); y <= FMath::Min(H->Yol.Num() - 1, S.Yol + 3); ++y) for (float t = 0.f; t <= H->Yol[y].Len; t += 1.f)
			{
				const FVector2D Dq = H->Yol[y].Dir, Q = H->Dug[H->Yol[y].A].P + Dq * t; const float D = FVector2D::Distance(Q, S.P);
				if (D < En) { En = D; Yn = FVector2D::DotProduct(S.P - Q, Sag(Dq * (float)S.Yon)); }
			}
			const float Dis = Yn + S.A->Genis * 0.5f, Ic = Yn - S.A->Genis * 0.5f; const int32 v = S.YolVer > 0.1f ? 1 : 0;
			if (Dis > KvTrDis[v]) { KvTrDis[v] = Dis; KvTrDisS[v] = H->DugS[Y2.A] + S.T; }
			if (Ic < KvTrIc) { KvTrIc = Ic; KvTrIcS = H->DugS[Y2.A] + S.T; }
			++KvTrOrn; if (v == 0 && Dis > Y2.HW) ++KvTrDisarda; if (Ic < 0.f) ++KvTrOrta;
		}
		// Klasik vehAnim: yol veren (ya da çarpışıp duran) araç 2 m/s altındayken dörtlü yakar, 2,6 Hz
		if (bKervan) S.A->DortluYak((S.bYolVer || S.Sersem > 0.f) && S.Hiz < 2.f && FMath::FloorToInt(GetWorld()->GetTimeSeconds() * 2.6f) % 2 == 0);
		if (S.KazaT > 0.f) S.KazaT -= Dt;
		if (Faz == ETurFaz::Oyun)
		{
			const bool bTemas = Carpis(Ben, S, true); KvEnYakin = FMath::Min(KvEnYakin, FVector2D::Distance(Ben.P, S.P));
			// Klasik hitCab / hitTr: çekiciye çarpma ya da dorse/yükün araca değmesi (her araç bir kez)
			if (bKervan && !S.bKaza)
			{
				// Klasik hitCab ... && inLane: çekici kazası yalnız araç tırın şeridindeyse (yanal fark yarı en + 1,45 m'den az);
				// kendi şeridinde yanından geçen araca sürtünmek ceza kesmez
				auto Yanal = [&](const FVector2D& P) { FVector2D Dy; const FVector2D Pn = RotaNokta(RotaS(P), &Dy); return FVector2D::DotProduct(P - Pn, Sag(Dy)); };
				if (bTemas && FMath::Abs(Yanal(Ben.P) - Yanal(S.P)) < S.A->Genis * 0.5f + 1.45f) KvKaza(S, true);
				else if (Dorse && !Dorse->IsHidden() && YukDegdi(S)) KvKaza(S, false);
			}
			if (Dorse && !Dorse->IsHidden()) for (const FKvEngel& E : Govdeler) KvDorseYakin = FMath::Min(KvDorseYakin, FVector2D::Distance(E.P, S.P) - E.R - S.A->Genis * 0.5f);
		}
	}
}

void ATurOyun::Polisler(float Dt)
{
	const float Zm = GetWorld()->GetTimeSeconds();
	bool bYakin = false; float EnYakin = 1e9f;
	for (int32 i = 0; i < Polis.Num(); ++i)
	{
		FTurSurucu& S = Polis[i];
		S.A->Isik(S.Durum == 1 ? Zm + i * 0.37f : -1.f);
		if (S.Durum == 0)
		{
			// devriye: trafik gibi yolda
			const FTurYol& Y = H->Yol[S.Yol];
			S.Hiz = FMath::FInterpConstantTo(S.Hiz, S.Hedef, Dt, 5.f);
			S.T += S.Yon * S.Hiz * Dt;
			if (S.T < 0.f || S.T > Y.Len) SonrakiYol(S);
			if (FVector2D::Distance(S.P, Ben.P) > 900.f)
				for (int32 d = 0; d < 30; ++d)
				{
					const int32 Yi = G->Rng.RandRange(0, H->Yol.Num() - 1);
					const float Uz = FVector2D::Distance(H->Dug[H->Yol[Yi].A].P, Ben.P);
					if (Uz > 250.f && Uz < 600.f) { S.Yol = Yi; YolaKoy(S, G->Rng); break; }
				}
			const FTurYol& Y2 = H->Yol[S.Yol];
			const FVector2D D2 = Y2.Dir * (float)S.Yon;
			S.P = FMath::Lerp(S.P, H->Dug[Y2.A].P + Y2.Dir * S.T + Sag(D2) * S.Serit, FMath::Min(1.f, Dt * 6.f));
			S.V = D2 * S.Hiz;
			S.Yaw += FMath::FindDeltaAngleDegrees(S.Yaw, FMath::RadiansToDegrees(FMath::Atan2(D2.Y, D2.X))) * FMath::Min(1.f, Dt * 5.f);
			S.A->SetActorLocationAndRotation(H->W(S.P), FRotator(0, S.Yaw, 0));
			if (Aranma >= 0.5f && FVector2D::Distance(S.P, Ben.P) < 400.f) { S.Durum = 1; S.Rota.Reset(); S.Sure = 0.f; }
		}
		else
		{
			// kovalama: yol ağında oyuncuya giden rota, yakında doğrudan üstüne
			S.Sure -= Dt;
			if (S.Sure <= 0.f) { S.Sure = 1.f; S.Rota.Reset(); for (int32 n : H->Rota(H->EnYakin(S.P), H->EnYakin(Ben.P))) S.Rota.Add(H->Dug[n].P); S.Ri = 0; }
			FVector2D Hd = Ben.P + Ben.V * 0.6f;
			if (FVector2D::Distance(S.P, Ben.P) > 70.f && S.Rota.Num())
			{
				while (S.Ri < S.Rota.Num() - 1 && FVector2D::Distance(S.P, S.Rota[S.Ri]) < 22.f) ++S.Ri;
				Hd = S.Rota[S.Ri];
			}
			float Gz, Dr; Pilot(S, Hd, Gz, Dr, 40.f);
			static const FTurOzellik PO = { 46.f, 12.f, 5.5f, 95.f };
			Sur(S, Dt, Gz, Dr, false, PO);
			if (Faz == ETurFaz::Oyun) Carpis(Ben, S, false);
			if (Aranma <= 0.f) S.Durum = 0;
		}
		const float D = FVector2D::Distance(S.P, Ben.P);
		EnYakin = FMath::Min(EnYakin, D);
		if (S.Durum == 1 && D < 8.f) bYakin = true;
	}
	if (Faz != ETurFaz::Oyun) return;
	if (Aranma > 0.f)
	{
		if (bYakin && FMath::Abs(Ben.Hiz) < 3.f) YakalanmaT += Dt; else YakalanmaT = FMath::Max(0.f, YakalanmaT - Dt);
		if (YakalanmaT > 2.5f) { Sonuc = 2; Faz = ETurFaz::Son; Aranma = 0.f; for (FTurSurucu& P : Polis) P.Durum = 0; return; }
		if (EnYakin > 260.f) KacisT += Dt; else KacisT = 0.f;
		if (KacisT > 6.f) { Aranma = 0.f; KacisT = 0.f; for (FTurSurucu& P : Polis) P.Durum = 0; Sonuc = 3; SimgeT = 4.f; }
	}
	if (SirenW) SirenW->Gain = Aranma > 0.f ? 0.28f * FMath::Clamp(1.f - (EnYakin - 10.f) / 200.f, 0.1f, 1.f) : 0.f;
}

void ATurOyun::Yarisci(float Dt)
{
	const int32 N = ParkurUzun(Parkur);
	for (int32 i = 0; i < Rakip.Num(); ++i)
	{
		FTurSurucu& S = Rakip[i];
		if (S.bBitti) { Sur(S, Dt, -0.5f, 0.f, false, GOz[2]); continue; }
		if (GeriSay <= 0.f) S.Sure += Dt;
		while (S.Ri < S.Rota.Num() - 1 && FVector2D::Distance(S.P, S.Rota[S.Ri]) < 20.f) ++S.Ri;
		FVector2D Hd = S.Rota.IsValidIndex(S.Ri) ? S.Rota[S.Ri] : S.P;
		// köşeye yaklaşırken yavaşla
		float Hiz = 34.f + i * 2.5f;
		if (S.Ri + 1 < S.Rota.Num())
		{
			const FVector2D A = (S.Rota[S.Ri] - S.P).GetSafeNormal(), B = (S.Rota[S.Ri + 1] - S.Rota[S.Ri]).GetSafeNormal();
			const float Ac = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector2D::DotProduct(A, B), -1.f, 1.f)));
			const float Uz = FVector2D::Distance(S.P, S.Rota[S.Ri]);
			if (Ac > 35.f && Uz < 45.f) Hiz = FMath::Min(Hiz, 30.f - Ac * 0.15f);
		}
		// lastik payı: geride kalan biraz hızlanır
		Hiz *= (S.Kn < Kn) ? 1.08f : (S.Kn > Kn + 1 ? 0.9f : 1.f);
		float Gz = 0.f, Dr = 0.f;
		if (GeriSay <= 0.f) Pilot(S, Hd, Gz, Dr, Hiz);
		Sur(S, Dt, Gz, Dr, false, GOz[S.A->Model == 3 ? 3 : (S.A->Model == 1 ? 1 : 0)]);
		if (S.Kn < N && FVector2D::Distance(S.P, KontrolNoktasi(S.Kn)) < 22.f) { ++S.Kn; if (S.Kn >= N) S.bBitti = true; }
		S.Ilerleme = S.Kn * 100000.f - FVector2D::Distance(S.P, KontrolNoktasi(S.Kn));
		Carpis(Ben, S, false);
		for (int32 j = i + 1; j < Rakip.Num(); ++j) Carpis(S, Rakip[j], false);
	}
}

int32 ATurOyun::Sira() const
{
	const float Benim = Kn * 100000.f - FVector2D::Distance(Ben.P, KontrolNoktasi(Kn));
	int32 S = 1;
	for (const FTurSurucu& R : Rakip) if (R.Ilerleme > Benim || (R.bBitti && Sonuc != 1)) ++S;
	return S;
}

void ATurOyun::Kaydet()
{
	if (bKervan)
	{
		FString K = FString::Printf(TEXT("%.2f %.2f %.2f kv2 %d %lld %.2f"), KvEnIyi[0], KvEnIyi[1], KvEnIyi[2], KvSekme, KvPara, KvKm);
		for (const TPair<int32, uint8>& Kb : KvBitti) K += FString::Printf(TEXT(" %d:%d"), Kb.Key, (int32)Kb.Value);
		if (KvMontK > 0) K += FString::Printf(TEXT(" 0:%d"), KvMontK);
		if (KvEtutM) K += FString::Printf(TEXT(" e:%u"), KvEtutM);
		if (bKvDs) K += TEXT(" d:1");
		FFileHelper::SaveStringToFile(K, *KvKayitYolu());
	}
	FString S = FString::Printf(TEXT("v2 %d %d"), bTr ? 1 : 0, bKervan ? IstArac : Arac);
	for (int32 i = 0; i < 4; ++i) S += FString::Printf(TEXT(" %.2f %.2f"), EnIyi[i], EnIyiZ[i]);
	for (int32 g : GorulenSimge) S += FString::Printf(TEXT(" %d"), g);
	FFileHelper::SaveStringToFile(S, *FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("tur.sav")));
}

void ATurOyun::Yukle()
{
	FString S;
	if (!FFileHelper::LoadFileToString(S, *FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("tur.sav")))) return;
	TArray<FString> P; S.ParseIntoArrayWS(P);
	if (P.Num() >= 11 && P[0] == TEXT("v2"))
	{
		bTr = FCString::Atoi(*P[1]) != 0; Arac = FMath::Clamp(FCString::Atoi(*P[2]), 0, 3);
		for (int32 i = 0; i < 4; ++i) { EnIyi[i] = FCString::Atof(*P[3 + i * 2]); EnIyiZ[i] = FCString::Atof(*P[4 + i * 2]); }
		for (int32 i = 11; i < P.Num(); ++i) GorulenSimge.AddUnique(FCString::Atoi(*P[i]));
		return;
	}
	if (P.Num() < 5) return;   // eski kayıt
	bTr = FCString::Atoi(*P[0]) != 0; Arac = FMath::Clamp(FCString::Atoi(*P[1]), 0, 3);
	for (int32 i = 0; i < 3; ++i) EnIyi[i] = FCString::Atof(*P[2 + i]);
	for (int32 i = 5; i < P.Num(); ++i) GorulenSimge.AddUnique(FCString::Atoi(*P[i]));
}

void ATurOyun::Foto(const TCHAR* Ad)
{
	FScreenshotRequest::RequestScreenshot(FPaths::Combine(FotoDizin, FString(Ad) + TEXT(".png")), true, false);
	UE_LOG(LogTemp, Log, TEXT("TUR foto %s"), Ad); FotoAd = Ad;
}

void ATurOyun::TanGit(int32 K)
{
	const int32 Nd = H->Dug.Num();
	K = FMath::Clamp(K, 0, Nd - 2);
	const FVector2D D = (H->Dug[K + 1].P - H->Dug[K].P).GetSafeNormal();
	Ben.P = H->Dug[K].P + Sag(D) * 2.3f; Ben.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); Ben.V = D * 14.f; DorseTh = FMath::Atan2(D.Y, D.X); EskortS = EskortBS = -1.f;
	Ben.Rota.Reset(); for (int32 k = K + 1; k < Nd; ++k) Ben.Rota.Add(H->Dug[k].P); Ben.Ri = 0;
}

void ATurOyun::TanTick(float Dt)
{
	// Kervan Yolu tanıtım çekimi: her çekim için kur → 2,5 sn ısınma (kamera gecikmesi otursun) → kayıt → sıradaki. Arayüz çizilmez (ATurHUD::DrawHUD).
	// Yük: 0 serbest tır, 1 kariyer sefer 1 (kasalar dorsede, spanzetli). Konum: rotadaki düğüm oranı. Saat: 0 öğle, 1 gün batımı, 2 gece.
	struct FCekim { const TCHAR* Ad; int32 Yuk; float Konum; int32 Saat; float Yaw, YawHiz, Pitch, Arm, Z, Fov, Sure; };
	static const FCekim C[] = {
		{ TEXT("t1_liman_cikis"),   1, 0.04f, 0, 168.f,  4.f, -10.f, 2100.f,  420.f, 48.f, 6.f },
		{ TEXT("t2_arkadan_alcak"), 1, 0.22f, 0, -28.f,  2.f,  -4.f, 1700.f,  160.f, 46.f, 6.f },
		{ TEXT("t3_turbinler"),     1, 0.80f, 0, 125.f,  3.f,  -6.f, 2600.f,  380.f, 44.f, 7.f },
		{ TEXT("t4_gunbatimi_on"),  1, 0.30f, 1, 160.f, -3.f,  -9.f, 1900.f,  360.f, 46.f, 6.f },
		{ TEXT("t5_gunbatimi_kus"), 1, 0.55f, 1, 200.f,  6.f, -38.f, 3600.f,    0.f, 50.f, 7.f },
		{ TEXT("t6_gece_farlar"),   1, 0.45f, 2, 165.f,  0.f,  -7.f, 1700.f,  300.f, 46.f, 6.f },
	};
	static const int32 Cn = UE_ARRAY_COUNT(C);
	TanT += Dt;
	if (TanAdim == 0)
	{
		if (Faz == ETurFaz::Dil && TanT > 0.6f) Bas(1);   // Türkçe
		if (TanT > 1.5f) { TanAdim = 1; TanT = 0.f; }
		return;
	}
	const int32 I = (TanAdim - 1) / 3, Asama = (TanAdim - 1) % 3;
	if (I >= Cn)
	{
		if (TanT > 1.f) { UE_LOG(LogTemp, Warning, TEXT("TANITIM bitti: %d cekim"), Cn); FPlatformMisc::RequestExit(false, TEXT("tanitim")); }
		return;
	}
	const FCekim& K = C[I];
	if (Asama == 0)
	{
		Menuye();
		if (K.Yuk == 1) { KvSeferBaslat(1); KvSpanzet(); }
		else { Mod = 0; AracDegis(2); Basla(); }
		Saat = K.Saat; H->SaatAyarla(Saat); for (ATurArac* A : Tumu) if (A) A->FarAyar(Saat);
		TanGit(FMath::RoundToInt(K.Konum * (H->Dug.Num() - 1)));
		TanYaw = K.Yaw; TanYawHiz = K.YawHiz; TanPitch = K.Pitch; TanArm = K.Arm; TanZ = K.Z; TanFov = K.Fov;
		TanAd = K.Ad; TanKare = 0; bTanKayit = false;
		FVector2D VP(0, 0); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(VP);
		UE_LOG(LogTemp, Warning, TEXT("TANITIM %s: kuruldu, faz %d, arac %d, sefer %d, saat %d, gorus %.0fx%.0f"), K.Ad, (int32)Faz, Arac, KvSeferN, Saat, VP.X, VP.Y);
		++TanAdim; TanT = 0.f;
	}
	else if (Asama == 1)
	{
		if (TanT >= 2.5f) { bTanKayit = true; ++TanAdim; TanT = 0.f; }
	}
	else
	{
		Foto(*FString::Printf(TEXT("%s_%04d"), *TanAd, TanKare++));
		if (TanT >= K.Sure) { bTanKayit = false; UE_LOG(LogTemp, Warning, TEXT("TANITIM %s: %d kare, hiz %.1f km/sa"), *TanAd, TanKare, Ben.Hiz * 3.6f); ++TanAdim; TanT = 0.f; }
	}
}

void ATurOyun::Tick(float Dt)
{
	Super::Tick(Dt);
	Dt = FMath::Min(Dt, 0.05f);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !H || !Ben.A) return;
	auto Basili = [PC](const FKey& K) { return PC->IsInputKeyDown(K); };
	auto Vur = [PC](const FKey& K) { return PC->WasInputKeyJustPressed(K); };
	KvVincSesTick(Dt);
	if (bArkaIstek) { bArkaIstek = false; MolaAc(); }   // arka plandan dönünce oyuncu oyunu mola ekranında bulur

	float Mx = 0, My = 0; Uzerinde = -1;
	const FVector2D Guv = GuvenliPx([]() { FVector2D V(1920, 1080); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(V); return V.X; }());   // çentik payı: düğme yerleri güvenli alana göre
	if (PC->GetMousePosition(Mx, My)) for (int32 i = 0; i < DugmeR.Num(); ++i) if (DugmeR[i].IsInside(FVector2D(Mx - Guv.X, My))) Uzerinde = DugmeId[i];
	GrafikTick(); AySonuc = FMath::Max(0.f, AySonuc - Dt);
	if (Vur(EKeys::LeftMouseButton) && Uzerinde >= 0 && !(Mola == 2 && bDokunmatik)) Bas(Uzerinde);   // dokunuşta ayarlar parmak kalkınca basılır
	const bool bDroneGirdi = bKvDrone && Faz == ETurFaz::Oyun && Mola == 0;
	if (bDroneGirdi)
	{
		// Klasik drone: sürükle → G.orb += dx·0,008 (CSS px; telefonda 390 px yükseklik), 10 px'ten az kayan bırakış dokunuştur (tapScene)
		FVector2D Vp0(1920, 1080); if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Vp0);
		const float Css = 390.f / FMath::Max(Vp0.Y, 1.f);
		if (!bDokunmatik && Vur(EKeys::LeftMouseButton) && Uzerinde < 0) { bKvFare = true; KvFareX = Mx; KvFareTop = 0.f; }
		if (bKvFare)
		{
			if (Basili(EKeys::LeftMouseButton)) { const float Dx = Mx - KvFareX; KvFareTop += FMath::Abs(Dx); KvFareX = Mx; KvOrb += Dx * Css * 0.008f; bKvSurukle = true; }
			else { bKvFare = false; bKvSurukle = false; if (!bDokunmatik && KvFareTop * Css < 10.f) KvDroneDokun(FVector2D(Mx, My)); }
		}
	}
	else bKvFare = false;

	FVector2D VP(1920, 1080);
	if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(VP);
	VP.X -= Guv.X + Guv.Y;
	bool TL = false, TR = false, TBr = false, TG = false, TE = false;
	for (int32 t = 0; t < 5; ++t)
	{
		float Tx = 0, Ty = 0; bool bP = false;
		PC->GetInputTouchState((ETouchIndex::Type)t, Tx, Ty, bP);
		if (bP)
		{
			bDokunmatik = true; Tx -= Guv.X;
			const FVector2D P(Tx, Ty);
			if (!OncekiDokun[t])
			{
				DokunDugme[t] = false; DokunX[t] = Tx; DokunTop[t] = 0.f;
				if (KvTekerVar()) KvTeker.Dokun(t, P, true, VP.Y, VP.X);
				if (Mola == 2 || KvEtutAcikP()) { AyBekId = -1; AyTop = 0.f; for (int32 i = 0; i < DugmeR.Num(); ++i) if (DugmeR[i].IsInside(P)) { AyBekId = DugmeId[i]; break; } DokunDugme[t] = true; }
				else for (int32 i = 0; i < DugmeR.Num(); ++i) if (DugmeR[i].IsInside(P)) { Bas(DugmeId[i]); DokunDugme[t] = true; break; }
				if (Faz == ETurFaz::Oyun && Mola == 0 && (DokunR(5, VP.X, VP.Y).IsInside(P) || DokunR(6, VP.X, VP.Y).IsInside(P))) DokunDugme[t] = true;
				if (Faz == ETurFaz::Oyun && Mola == 0 && DokunR(5, VP.X, VP.Y).IsInside(P)) MolaAc();   // II: mola (eskiden doğrudan menüye dönüyordu)
				else if (Faz == ETurFaz::Oyun && Mola == 0 && DokunR(6, VP.X, VP.Y).IsInside(P)) RadyoSonraki();
			}
			if (Mola == 2 && OncekiDokun[t] && !bAySoru) { AyKay = FMath::Clamp(AyKay - (Ty - DokunY[t]), 0.f, AyKayMax); AyTop += FMath::Abs(Ty - DokunY[t]); }
			if (KvEtutAcikP() && OncekiDokun[t]) { KvEtKay = FMath::Clamp(KvEtKay - (Ty - DokunY[t]), 0.f, KvEtKayMax); AyTop += FMath::Abs(Ty - DokunY[t]); }   // etüt listesi: sürükleyince kayar, dokununca seçer
			if (Mola == 3 && OncekiDokun[t]) YardimKay = FMath::Clamp(YardimKay - (Ty - DokunY[t]), 0.f, YardimKayMax);   // Nasıl Oynanır: sürükleyerek kaydır
			if (bDroneGirdi && OncekiDokun[t] && !DokunDugme[t])
			{
				const float Css = 390.f / FMath::Max(VP.Y, 1.f), Dx = Tx - DokunX[t];
				DokunTop[t] += FMath::Abs(Dx) + FMath::Abs(Ty - DokunY[t]); KvOrb += Dx * Css * 0.008f; bKvSurukle = true;
			}
			DokunX[t] = Tx;
			DokunY[t] = Ty;
			if (Faz == ETurFaz::Oyun && Mola == 0 && !bKvDrone)
			{
				if (KvTekerVar()) KvTeker.Dokun(t, P, false, VP.Y, VP.X); else { TL |= DokunR(0, VP.X, VP.Y).IsInside(P); TR |= DokunR(1, VP.X, VP.Y).IsInside(P); }
				if (t != KvTeker.Par) { TBr |= DokunR(2, VP.X, VP.Y).IsInside(P); TG |= DokunR(3, VP.X, VP.Y).IsInside(P); TE |= DokunR(4, VP.X, VP.Y).IsInside(P); }   // direksiyonu tutan parmak pedala kaysa da basmaz (Klasik setPointerCapture)
			}
		}
		else if (OncekiDokun[t] && bDroneGirdi && !DokunDugme[t])
		{
			bKvSurukle = false;
			if (DokunTop[t] * 390.f / FMath::Max(VP.Y, 1.f) < 10.f) KvDroneDokun(FVector2D(DokunX[t] + Guv.X, DokunY[t]));
		}
		if (!bP && OncekiDokun[t] && (Mola == 2 || KvEtutAcikP()) && AyBekId >= 0) { const int32 Bi = AyBekId; AyBekId = -1; if (AyTop * 390.f / FMath::Max(VP.Y, 1.f) < 10.f) Bas(Bi); }
		OncekiDokun[t] = bP;
	}

	const float TekerD = KvTeker.Tick(Dt, OncekiDokun, KvTekerVar()); bKvDokunGaz = TG; bKvDokunFren = TBr;
	float Gaz = 0.f, Dir = 0.f; bool bEl = false;
	auto YardimTus = [&]()
	{
		// Nasıl Oynanır: Esc / B / Geri kapatır; ok tuşları, W/S, yön tuşları, sol çubuk ve fare tekerleği kaydırır
		if (Vur(EKeys::Escape) || Vur(EKeys::BackSpace) || Vur(EKeys::P) || Vur(EKeys::Gamepad_FaceButton_Right) || Vur(EKeys::Gamepad_Special_Right)) { Bas(88); return; }
		const float Px = VP.Y / 1080.f;
		float Dy = 0.f;
		if (Basili(EKeys::Up) || Basili(EKeys::W) || Basili(EKeys::Gamepad_DPad_Up)) Dy -= 900.f * Px * Dt;
		if (Basili(EKeys::Down) || Basili(EKeys::S) || Basili(EKeys::Gamepad_DPad_Down)) Dy += 900.f * Px * Dt;
		Dy -= PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY) * 900.f * Px * Dt;
		if (Vur(EKeys::MouseScrollUp)) Dy -= 140.f * Px;
		if (Vur(EKeys::MouseScrollDown)) Dy += 140.f * Px;
		if (Vur(EKeys::PageUp)) Dy -= 700.f * Px;
		if (Vur(EKeys::PageDown)) Dy += 700.f * Px;
		YardimKay = FMath::Clamp(YardimKay + Dy, 0.f, YardimKayMax);
	};
	auto AyarTus = [&]()
	{
		// Esc / B kapatır (değişiklik varsa sorar); oklar ve yön tuşları satır ve seçenek arasında gezer, Boşluk / Enter / A seçer. Odak yokken Enter kaydeder. Tekerlek ve sol çubuk kaydırır
		if (Vur(EKeys::LeftMouseButton)) AyOdak = -1;
		if (Vur(EKeys::Escape) || Vur(EKeys::Gamepad_FaceButton_Right)) { Bas(91); return; }
		if (Vur(EKeys::Up) || Vur(EKeys::Gamepad_DPad_Up)) { AyarGez(0, -1); return; }
		if (Vur(EKeys::Down) || Vur(EKeys::Gamepad_DPad_Down)) { AyarGez(0, 1); return; }
		if (Vur(EKeys::Left) || Vur(EKeys::Gamepad_DPad_Left)) { AyarGez(-1, 0); return; }
		if (Vur(EKeys::Right) || Vur(EKeys::Gamepad_DPad_Right)) { AyarGez(1, 0); return; }
		// odak yalnız o an çizili bir düğmedeyse geçerli: soru açılıp kapanınca ya da Kaydet satırı kalkınca eski düğmeye basılmaz
		if (AyOdak >= 0 && !AyOge.ContainsByPredicate([this](const FAyOge& Q) { return Q.Id.Contains(AyOdak); })) AyOdak = -1;
		const bool bSec = Vur(EKeys::SpaceBar) || Vur(EKeys::Gamepad_FaceButton_Bottom), bEnt = Vur(EKeys::Enter);
		if (AyOdak >= 0 && (bEnt || bSec)) { Bas(AyOdak); return; }
		if (bEnt || bSec) { if (bAySoru) Bas(404); else if (bEnt && AyarDegisen() > 0) Bas(402); else AyarGez(0, 0); return; }   // odak yokken ilk basış odağı gösterir
		if (bAySoru) return;
		const float Px = VP.Y / 1080.f; float Dy = -PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY) * 900.f * Px * Dt;
		if (Vur(EKeys::MouseScrollUp)) Dy -= 140.f * Px;
		if (Vur(EKeys::MouseScrollDown)) Dy += 140.f * Px;
		AyKay = FMath::Clamp(AyKay + Dy, 0.f, AyKayMax);
	};
	switch (Faz)
	{
	case ETurFaz::Dil:
		if (Vur(EKeys::One) || Vur(EKeys::T)) Bas(1);
		if (Vur(EKeys::Two) || Vur(EKeys::E)) Bas(2);
		break;
	case ETurFaz::Menu:
		if (Mola == 3) { YardimTus(); break; }
		if (Mola == 2) { AyarTus(); break; }
		if (Vur(EKeys::O) || Vur(EKeys::Gamepad_FaceButton_Top)) { Bas(90); break; }   // Ayarlar
		if (Vur(EKeys::Left) || Vur(EKeys::A)) Bas(40);
		if (Vur(EKeys::Right) || Vur(EKeys::D)) Bas(41);
		if (Vur(EKeys::One)) Bas(10);
		if (Vur(EKeys::Two)) Bas(11);
		if (Vur(EKeys::Enter) || Vur(EKeys::SpaceBar) || Vur(EKeys::Gamepad_FaceButton_Bottom)) Bas(20);
		break;
	case ETurFaz::Son:
		if (KvRaporVar()) { if (Vur(EKeys::Enter) || Vur(EKeys::Gamepad_FaceButton_Bottom)) { Bas(102); break; } if (Vur(EKeys::R) || Vur(EKeys::Gamepad_FaceButton_Left)) { Bas(30); break; } }
		else if (Vur(EKeys::Enter) || Vur(EKeys::R) || Vur(EKeys::Gamepad_FaceButton_Bottom)) Bas(30);
		if (Vur(EKeys::Escape) || Vur(EKeys::Gamepad_Special_Right)) Bas(31);
		break;
	case ETurFaz::Oyun:
		// Klasik: Esc / P molayı açar ve kapatır; oyun kolunda Start (Klasik baslat → P), B geri (Klasik geriMenu)
		if (Mola == 3) { YardimTus(); break; }
		if (Mola == 2) { AyarTus(); break; }
		if (Mola == 4 && (Vur(EKeys::Escape) || Vur(EKeys::P) || Vur(EKeys::Gamepad_Special_Right))) { MolaAc(); break; }
		if (Mola == 4) { KvKisaT += Dt; if (bKvTam) { if (KvKisaT > 1.f && KvKisaT - Dt <= 1.f) Foto(TEXT("tam_aktarma_1")); if (KvKisaT > 2.8f && KvKisaT - Dt <= 2.8f) Foto(TEXT("tam_aktarma_2")); if (KvKisaT > 3.4f) Bas(121); } else if (Vur(EKeys::E) || Vur(EKeys::SpaceBar) || Vur(EKeys::Enter) || Vur(EKeys::Gamepad_FaceButton_Bottom)) KvKisaGec(); break; }
		if (Mola == 1)
		{
			if (Vur(EKeys::Escape) || Vur(EKeys::P) || Vur(EKeys::Gamepad_Special_Right) || Vur(EKeys::Gamepad_FaceButton_Right) || Vur(EKeys::Enter) || Vur(EKeys::Gamepad_FaceButton_Bottom)) Bas(80);
			else if (Vur(EKeys::O) || Vur(EKeys::Gamepad_FaceButton_Top)) Bas(84);   // Ayarlar
			break;
		}
		if (Vur(EKeys::Escape) || Vur(EKeys::P) || Vur(EKeys::Gamepad_Special_Right)) { MolaAc(); break; }
		if (!bKvDrone && !bKvIndir && (Vur(EKeys::C) || Vur(bKervan ? EKeys::Gamepad_FaceButton_Left : EKeys::Gamepad_FaceButton_Top))) KameraK = (KameraK + 1) % 3;
		if (bKervan) { if (Vur(EKeys::L)) KvDestekBas(0); if (Vur(EKeys::K)) KvDestekBas(1); if (Vur(EKeys::J)) KvDestekBas(2);
			// Klasik oyun kolu: B korna, X kamera, Y dörtlü; el freni LB'de
			if (Vur(EKeys::H) || Vur(EKeys::Gamepad_FaceButton_Right)) KvBenKorna(); if (Vur(EKeys::Z) || Vur(EKeys::Gamepad_FaceButton_Top)) KvDortluBas(); }
		if (Vur(EKeys::R) || Vur(EKeys::Gamepad_DPad_Right)) RadyoSonraki();
		if (Vur(EKeys::M)) Bas(94);   // ayarlardaki düğmeyle aynı: seçim saklanır
		if (Basili(EKeys::W) || Basili(EKeys::Up)) Gaz += 1.f;
		if (Basili(EKeys::S) || Basili(EKeys::Down)) Gaz -= 1.f;
		if (Basili(EKeys::D) || Basili(EKeys::Right)) Dir += 1.f;
		if (Basili(EKeys::A) || Basili(EKeys::Left)) Dir -= 1.f;
		bEl = Basili(EKeys::SpaceBar) || Basili(bKervan ? EKeys::Gamepad_LeftShoulder : EKeys::Gamepad_FaceButton_Right) || TE;
		if (TG) Gaz += 1.f;
		if (TBr) Gaz -= 1.f;
		if (TR) Dir += 1.f;
		if (TL) Dir -= 1.f;
		Dir += TekerD;
		Gaz += PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis) - PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
		Dir += PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
		Gaz = FMath::Clamp(Gaz, -1.f, 1.f); Dir = FMath::Clamp(Dir, -1.f, 1.f);
		break;
	}

	// CI: kendi kendine tur ve ekran görüntüleri
	if (static const bool bIm = bOto && FParse::Param(FCommandLine::Get(), TEXT("KvIstMenu")); bIm) { IstMenuGez(Dt); }
	if (static const bool bGf = bOto && FParse::Param(FCommandLine::Get(), TEXT("KvGeceFoto")); bGf) GeceFoto(Dt);
	else if (bOto)
	{
		OtoT += Dt;
		if (OtoT > 5.f) ++OtoKare;
		if (static const bool bAgacOlc = FParse::Param(FCommandLine::Get(), TEXT("KvAgacOlc")); bAgacOlc && !bKervan)
		{
			if (OtoT < 3.f) return;
			if (static bool bBas = false; !bBas) { bBas = true; Bas(1); Mod = 0; Basla(); }
			H->LambaIsikGuncelle(Dt); AgacOlc(); return;   // lamba ışıkları da ölçüme girsin
		}
		if (static const bool bTus = FParse::Param(FCommandLine::Get(), TEXT("KvTusDene")); bTus) { TusDene(); return; }
		if (static const bool bDg = FParse::Param(FCommandLine::Get(), TEXT("KvDugmeDene")); bDg) { DugmeDene(); return; }
		// bir önceki karede çekilen fotoğraf çizildi: ertelenen kamera/sahne değişimi şimdi
		if (FotoSonraIs && GFrameCounter > FotoSonraKare) { TFunction<void()> Is = MoveTemp(FotoSonraIs); FotoSonraIs.Reset(); Is(); }
		auto FotoSonra = [this](TFunction<void()> Is) { FotoSonraIs = MoveTemp(Is); FotoSonraKare = GFrameCounter; };
		auto FotoSonraKamera = [this, FotoSonra](int32 K) { FotoSonra([this, K]() { KameraK = K; }); };
		static const float Iz[] = { 1.5f, 2.0f, 3.5f, 4.5f, 5.f, 12.f, 20.f, 28.f, 36.f, 38.f, 39.f, 46.f, 56.f, 66.f, 67.f, 68.f, 69.f, 76.f, 90.f, 104.f, 106.f, 107.f, 110.f, 111.f, 114.f };
		static const float Kz[] = { 2.5f, 3.5f, 8.0f, 9.0f, 14.0f, 15.0f, 20.0f, 21.0f, 26.0f, 27.0f, 32.0f, 33.0f, 34.0f, 38.0f, 39.0f, 41.0f, 42.0f, 48.0f, 50.0f, 51.0f, 53.0f, 54.0f, 62.0f, 63.0f, 69.0f, 70.0f, 71.0f, 76.0f, 78.0f, 80.0f, 81.0f, 84.0f, 85.0f, 86.0f, 87.0f, 88.0f, 89.0f, 90.0f, 92.0f, 94.0f, 96.0f, 98.0f, 99.0f, 101.0f, 103.0f, 106.0f, 110.0f, 111.0f, 113.0f, 122.0f, 124.0f, 125.0f, 127.0f, 129.0f, 131.0f, 133.0f, 135.0f, 136.5f, 138.0f, 140.2f, 142.2f, 143.2f, 145.0f, 146.6f, 148.6f, 149.0f, 150.0f, 152.5f, 153.5f, 155.0f, 162.5f, 164.5f, 165.5f, 169.5f, 170.5f, 173.5f, 176.5f, 179.5f, 182.5f, 183.5f, 189.5f, 190.5f };
		auto Git = [this](int32 k)
		{
			k = FMath::Clamp(k, 0, H->Dug.Num() - 2);
			const FVector2D D = (H->Dug[k + 1].P - H->Dug[k].P).GetSafeNormal();
			Ben.P = H->Dug[k].P + Sag(D) * 2.3f; Ben.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); Ben.V = D * 16.f; Ben.Ri = k + 1; DorseTh = FMath::Atan2(D.Y, D.X); EskortS = EskortBS = -1.f; KameraOtur();
		};
		// aracı rotanın Sm metresinde durdurur (düğümler seyrek olduğu için araları doldurulur)
		auto Dur = [this](float Sm)
		{
			int32 k = 0; while (k + 2 < H->Dug.Num() && H->DugS[k + 1] < Sm) ++k;
			const FVector2D D = (H->Dug[k + 1].P - H->Dug[k].P).GetSafeNormal();
			Ben.P = H->Dug[k].P + D * FMath::Max(0.f, Sm - H->DugS[k]) + Sag(D) * 2.3f; Ben.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
			Ben.V = FVector2D::ZeroVector; Ben.Rota.Reset(); Ben.Ri = 0; KameraOtur();
		};
		const int32 Nd = H->Dug.Num();
		auto SonD = [this, Nd](int32 n) { return H->KvVeriDug.Num() ? H->KvDug(H->KvVeriDug.Num() - n) : Nd - n; };   // sondan n. veri düğümü (40 m)
		static const float KzOn[] = { 0.8f, 1.2f, 1.7f, 2.1f };
		static const bool bDirDn = FParse::Param(FCommandLine::Get(), TEXT("KvDirDene"));
		if (bDirDn) DirDene(Dt);
		else if (bTan) TanTick(Dt);
		else if (bKervan && KvOtoOn < 4 && OtoT >= KzOn[KvOtoOn])
		{
			switch (KvOtoOn)
			{
			case 0: Foto(TEXT("k00_dil")); break;
			case 1: Bas(FParse::Param(FCommandLine::Get(), TEXT("KvEn")) ? 2 : 1); FParse::Value(FCommandLine::Get(), TEXT("KvYazi="), YaziB); Bas(71); break;
			case 2: Foto(TEXT("k00_kariyer")); UE_LOG(LogTemp, Warning, TEXT("KERVAN kariyer: siradaki sefer %d, %d kart"), KvSiradaki(), GKsSeferSay); break;
			case 3: Bas(70); break;
			}
			++KvOtoOn;
		}
		else if (bKvTam && KvOtoOn >= 4)
		{
			// -KvTam: Kariyer sefer 1 baştan sona pilotla (sınırlara uyarak); süre, motorin, hasar ve rapor gerçek sürüşten. "-benchmark -fps=30 -nullrhi" ile hızlı koşar
			// -KvArac=0..2: Kariyer yerine Serbest (0 ekip, 1 servis, 2 kanat tırı)
			static int32 Ka = -1; static const bool bSerb = FParse::Value(FCommandLine::Get(), TEXT("KvArac="), Ka);
			if (bSerb && Faz == ETurFaz::Menu) { KvSekme = 0; Mod = 0; AracDegis(Ka); Basla(); Ben.Rota.Reset(); for (const FTurDugum& Dg : H->Dug) Ben.Rota.Add(Dg.P); Ben.Ri = H->KvBasRi(); KvTamYaz = 0.f; }
			else if (bSerb && Faz == ETurFaz::Son) { UE_LOG(LogTemp, Warning, TEXT("KERVAN tam serbest: arac %d, sonuc %d (5 olmali), sure %.0f sn, kaza %d/%d, kanat ucu %d, konfor %.1f"), Arac, Sonuc, Sure, KvKazaN[0], KvKazaN[1], KanatHasar, KvKonf); FPlatformMisc::RequestExit(false, TEXT("kvtam")); }
			else if (!bSerb && KvSeferN <= 0 && Faz != ETurFaz::Son) { int32 Sn = 1; FParse::Value(FCommandLine::Get(), TEXT("KvSefer="), Sn); KvSeferBaslat(Sn); Ben.Rota.Reset(); for (const FTurDugum& Dg : H->Dug) Ben.Rota.Add(Dg.P); Ben.Ri = H->KvBasRi(); KvTamYaz = 0.f; }
			else if (!bKvBagli && KvSpanzetDugme())
			{
				static int32 Sf = 0; if (Sure > 0.1f && Sf == 0) { Foto(TEXT("tam_spanzet_once")); Sf = 1; }
				else if (Sure > 0.3f)
				{
					KvSpanzet();
					float Bs = 0.f;   // -KvBasla=S: yük bağlanınca rotanın S metresinden sürülür (yalnız deneme)
					if (FParse::Value(FCommandLine::Get(), TEXT("KvBasla="), Bs)) { const TArray<FVector2D> R = [this]() { TArray<FVector2D> Q; for (const FTurDugum& Dg : H->Dug) Q.Add(Dg.P); return Q; }(); Dur(Bs); Ben.Rota = R; Ben.Ri = 1; while (Ben.Ri + 1 < R.Num() && H->DugS[Ben.Ri] < Bs + 5.f) ++Ben.Ri; DorseTh = FMath::DegreesToRadians(Ben.Yaw); EskortS = EskortBS = -1.f; KvIz.Reset(); }
				}
			}   // oyuncu gibi: ilk karelerde yük bağlı değil, aynı yöndeki trafik o an taşınır
			else if (Faz == ETurFaz::Son && KvRaporVar()) { Foto(TEXT("k40_tam_sefer")); for (const FKvRaporSatir& R : KvRaporS) UE_LOG(LogTemp, Warning, TEXT("KERVAN tam: %s = %s"), *R.A, *R.B); bKvTam = false; OtoAdim = 74; OtoT = 0.f; KvTamCik = 2.f; }
			else if (bKvDrone) { static float Df = 0.f; Df += Dt; if (Df > 1.5f && Df - Dt <= 1.5f) Foto(TEXT("tam_drone")); if (Df > 2.f && KvDroneDokunDene(Dt)) for (int32 i = 0; i < KvIsaret.Num(); ++i) KvDroneTara(i); }
			else
			{
				if (KvDenemeDugme() >= 0) { static int32 Dk = 0; static float Dt0 = 0.f; static const bool bKc = FParse::Param(FCommandLine::Get(), TEXT("KvKacir")); Dt0 += Dt; if (Dt0 > 1.f && Dt0 - Dt <= 1.f && Dk < 3) Foto(*FString::Printf(TEXT("deneme_dugme%d"), Dk)); if (Dt0 > 1.4f && !(bKc && KvEt[KvDenemeDugme()].Id % 4 == 0)) { Bas(123); ++Dk; Dt0 = 0.f; } }   // -KvKacir: her dört engelden biri işaretlenmez
				if (KvTeslimDugme()) KvTeslim();
				if (KvAcilDugme() >= 0) { static float At = 0.f; if (At <= 0.5f && At + Dt > 0.5f) Foto(*FString::Printf(TEXT("etut_acil%d"), KvAcilDugme())); At += Dt; if (At > 1.f) { At = 0.f; KvAcilCagir(); } }
				const float Sm = RotaS(Ben.P);
				if (KvVirajFoto > 0.f && Sm > KvVirajFoto) { int32 Vk = 1; FParse::Value(FCommandLine::Get(), TEXT("KvVirajKam="), Vk); KameraK = Vk; if (Sm > KvVirajFoto + 25.f) { Foto(*FString::Printf(TEXT("viraj_%.0f"), Sm)); static float Vb = Sm; KvVirajFoto = Sm > Vb + 120.f ? -1.f : Sm + 20.f - 25.f; } }   // -KvVirajFoto=S: kanat dorsesi virajda
				if (Sm > KvTamYaz) { UE_LOG(LogTemp, Warning, TEXT("KERVAN tam yol: S %.0f, sure %.0f, hiz %.0f km/sa (sinir %d), hasar %%%.2f, motorin %.1f L, ceza %d, kaza %d/%d, yanal %.2f, yol disi %.1f, uyari '%s'"), Sm, Sure, Ben.Hiz * 3.6f, KvLimit, KvHasar, KvLitre, KvCeza, KvKazaN[0], KvKazaN[1], KvLatS, H->YolUzakligi(Ben.P), *KvToast); UE_LOG(LogTemp, Warning, TEXT("KERVAN tam trafik yeri: %d ornek, dis yan en cok %.2f m (S %.0f), yol verirken %.2f m (S %.0f), ic yan en az %.2f m (S %.0f), kenar cizgisi disinda %d, orta cizgide %d"), KvTrOrn, KvTrDis[0], KvTrDisS[0], KvTrDis[1], KvTrDisS[1], KvTrIc, KvTrIcS, KvTrDisarda, KvTrOrta); UE_LOG(LogTemp, Warning, TEXT("KERVAN tam trafik: dogan %d, en cok yolda %d (sinir %d), ayni yon dogan %d (0 olmali)"), KvDoganN, KvAktifEnCok, (PLATFORM_IOS || PLATFORM_ANDROID) ? 4 : 5, KvAyniN); KvTamYaz += 1000.f; }
				if (Sure > 2400.f) { UE_LOG(LogTemp, Warning, TEXT("KERVAN tam: bitmedi, S %.0f"), Sm); FPlatformMisc::RequestExit(false, TEXT("kvtam")); }
			}
		}
		else if (KvTamCik > 0.f) { KvTamCik -= Dt; if (KvTamCik <= 0.f) FPlatformMisc::RequestExit(false, TEXT("kvtam")); }
		else if (!bTan && bKvArayuz && KvOtoOn >= 4)
		{
			// -KvArayuz: bütün arayüz ekranlarını yarım saniyede bir gezer (yazı boyutu denemesi; -KvYazi=0..4, -KvEn, -KvDokun ile)
			if ((KvTamYaz -= Dt) > 0.f) return;
			KvTamYaz = 0.45f;
			const FLinearColor Uy(1.f, 0.5f, 0.45f);
			auto Cek = [this](const TCHAR* Ad) { Foto(*FString::Printf(TEXT("y%d_%s"), YaziB, Ad)); };
			switch (OtoAdim++)
			{
			case 0: AracDegis(2); break;
			case 1:
			{
				// -KvDenemeAc: kariyer kartı ve deneme sürüşü kartı (yapılmadan önce ve sonra) da çekilir
				static int32 Kk = 0; static const bool bDk = FParse::Param(FCommandLine::Get(), TEXT("KvDenemeAc"));
				if (Kk == 0) Cek(TEXT("a01_serbest"));
				if (bDk && Kk < 5) { if (Kk == 1) KvSekme = 1; if (Kk == 2) Cek(TEXT("a01b_kariyer")); if (Kk == 3) bKvDs = true; if (Kk == 4) { Cek(TEXT("a01c_kariyer_yapildi")); } ++Kk; --OtoAdim; break; }
				if (bDk) { KvSekme = 0; bKvDs = false; }
				break;
			}
			case 2: Bas(90); break;
			case 3:
			{
				static int32 Aa = 0; ++Aa; --OtoAdim;
				if (Aa == 1) Cek(TEXT("a02_ayarlar"));
				else if (Aa == 2) { Bas(200 + 2 * 10 + 1); Bas(200 + 5 * 10 + 1); Bas(200 + 7 * 10 + 1); UE_LOG(LogTemp, Warning, TEXT("ARAYUZ taslak: %d degisiklik (3 olmali), ses hala %d, grafik %d (1, 0 olmali)"), AyarDegisen(), bSes, GrafikB); }
				else if (Aa == 3) Cek(TEXT("a02b_taslak"));
				else if (Aa == 4) { AyKay = AyKayMax * 0.5f; }
				else if (Aa == 5) Cek(TEXT("a02c_orta"));
				else if (Aa == 6) { AyKay = 1e6f; }
				else if (Aa == 7) Cek(TEXT("a02c_son"));
				else if (Aa == 8) { Bas(91); UE_LOG(LogTemp, Warning, TEXT("ARAYUZ soru: %d, ekran %d (1, 2 olmali)"), bAySoru, Mola); }
				else if (Aa == 9) Cek(TEXT("a02d_soru"));
				else
				{
					Bas(91); Bas(402); const bool A1 = !bSes && FmSes == 0.55f && GrafikB == 1 && AyarDegisen() == 0; bSes = true; FmSes = 1.f; GrafikB = 0; AyarYukle();
					const bool A2 = !bSes && FmSes == 0.55f && GrafikB == 1;
					Bas(200 + 2 * 10); Bas(200 + 5 * 10 + 3); Bas(200 + 7 * 10); Bas(91); Bas(404); const bool A3 = bSes && FmSes == 1.f && GrafikB == 0 && Mola == 0;
					Bas(90); Bas(200 + 2 * 10 + 1); Bas(91); Bas(403); const bool A4 = bSes && Mola == 0; Bas(90);
					UE_LOG(LogTemp, Warning, TEXT("ARAYUZ ayar kaydi: kaydet %d, dosyadan %d, kaydet ve cik %d, kaydetmeden cik %d (hepsi 1 olmali)"), A1, A2, A3, A4); Aa = 0; ++OtoAdim;
					{
						// tema, direksiyon, sefer uzunluğu: kaydet, unut, dosyadan oku; eski kayıtta dokunulmaz
						const int32 E0 = KvTema, E1 = KvDirTip, E2 = KvBoy;
						int32 Dg = 0; for (int32 v = 0; v < 3; ++v) for (int32 K : { 10, 11 }) { AyarYaz(K, v); AyarKaydet(); KvDirTip = KvBoy = 1 - (v & 1); AyarYukle(); Dg += AyarOku(K) == v; }
						KvDirTip = 2; const bool D1 = bDokunmatik; bDokunmatik = false; Dg += !KvTekerVar(); bDokunmatik = D1;
						UE_LOG(LogTemp, Warning, TEXT("ARAYUZ otomatik: %d (7 olmali)"), Dg); KvTema = 1; KvDirTip = 1; KvBoy = 0; AyarKaydet(); KvTema = 2; KvDirTip = 0; KvBoy = 1; AyarYukle();
						UE_LOG(LogTemp, Warning, TEXT("ARAYUZ yeni satirlar: tema %d, direksiyon %d, sefer %d (1 1 0 olmali)"), KvTema, KvDirTip, KvBoy); KvTema = E0; KvDirTip = E1; KvBoy = E2; AyarKaydet();
					}
				}
				break;
			}
			case 4:
			{
				// ayar kaydı: seç, unut, dosyadan oku; eski (6. alansız) kayıt Otomatik sayılır
				const int32 E0 = YaziB; const bool Bs[4] = { bSes, bTelsiz, bRadyo, bHis }; Bas(108); YaziB = 0; AyarYukle(); const int32 E1 = YaziB;
				const FString Dy = FDireksiyon::AyarYolu(); FFileHelper::SaveStringToFile(TEXT("ayar1 1 1 1 1"), *Dy); YaziB = 0; AyarYukle();
				UE_LOG(LogTemp, Warning, TEXT("ARAYUZ kayit: secilen 4, okunan %d; eski kayit %d (0 olmali)"), E1, YaziB);
				bSes = Bs[0]; bTelsiz = Bs[1]; bRadyo = Bs[2]; bHis = Bs[3]; Bas(104 + E0); Bas(87); break;
			}
			case 5: Cek(TEXT("a03_yardim")); break;
			case 6: Bas(88); Bas(91); Bas(71); Bas(20); break;
			case 7: Altyazi.Reset(); AltyaziT = 0.f; break;
			case 8: Cek(TEXT("a04_spanzet")); break;
			case 9: KvSpanzet(); for (const auto& Q : GTel) { const FString M = bTr ? Q[1] : Q[2]; if (M.Len() > Altyazi.Len()) Altyazi = M; } AltyaziT = 5.f; KvHasar = 9.5f; bKvDortlu = true; bKvSerit = true; KvSabit = 80.f / 3.6f;
				KvToastGoster(T(TEXT("Yük kaydı! Hasar %9,5. Virajlara yavaş gir."), TEXT("Load shifted! Damage 9.5%. Take the bends slowly.")), Uy, 5.f); RadyoYazi = 5.f; break;
			case 10: Cek(TEXT("a05_suruste_en_uzun_telsiz")); break;
			case 11:
			{
				// sürüş destekleri kuralları (Klasik js/surucu.js): her satır 1 olmalı
				const FVector2D V0 = Ben.V; const float H0 = Ben.Hiz; const FString Ts = KvToast; float Gz, Dr; bool bE = false; FString Sn;
				auto Yaz = [&Sn](const TCHAR* Ad, bool b) { Sn += FString::Printf(TEXT(" %s %d"), Ad, b ? 1 : 0); };
				KvSabit = 0.f; Ben.Hiz = 4.f; Bas(111); Yaz(TEXT("yavasken_acilmaz"), KvSabit == 0.f);
				Ben.Hiz = 47.f / 3.6f; Bas(111); Yaz(TEXT("5e_yuvarlar"), FMath::RoundToInt(KvSabit * 3.6f) == 45);
				Gz = 1.f; Dr = 0.f; bKvLimitle = false; KvDestek(0.03f, Gz, Dr, bE); Yaz(TEXT("gaz_ustun"), Gz == 1.f && KvSabit > 0.f);
				Gz = -1.f; KvDestek(0.03f, Gz, Dr, bE); Yaz(TEXT("fren_kapatir"), KvSabit == 0.f && Gz == -1.f);
				bKvSerit = false; Bas(110); Gz = 0.f; Dr = 0.6f; KvDestek(0.03f, Gz, Dr, bE); Yaz(TEXT("direksiyon_ustun"), bKvSerit && Dr == 0.6f);
				{
					// direksiyon bırakılınca yakalama 5,5 m (Klasik LANE + 3,2); tutarken 9 m'ye kadar bırakmaz
					const FVector2D P0 = Ben.P; FVector2D Dq; const FVector2D Pq = RotaNokta(RotaS(Ben.P), &Dq);
					Ben.P = Pq + Sag(Dq) * 7.f; Gz = 0.f; Dr = 0.f; KvDestek(0.03f, Gz, Dr, bE); Yaz(TEXT("uzaktan_yakalamaz"), Dr == 0.f && bKvSeritBekle);
					Ben.P = Pq + Sag(Dq) * 4.f; KvDestek(0.03f, Gz, Dr, bE); const bool bY = Dr != 0.f; Ben.P = Pq + Sag(Dq) * 7.f; Dr = 0.f; KvDestek(0.03f, Gz, Dr, bE); Yaz(TEXT("tutarken_birakmaz"), bY && Dr != 0.f); Ben.P = P0;
				}
				{
					// dokunmatik direksiyon: çevirince sağa, ±135°'de durur, bırakınca 0,26 sn'de ortalanır, simidin dışından tutulmaz
					const bool D0 = bDokunmatik; const int32 T0 = KvDirTip; bDokunmatik = true; KvDirTip = 1; KvTeker.Aci = 0.f; KvTeker.Par = -1; bool Pr[16] = {}; Pr[0] = true;
					const FBox2D Rt = FDireksiyon::R(1080.f); const FVector2D Or = Rt.GetCenter(); auto Nk = [&](float A) { return Or + FVector2D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A))) * 150.f; };
					KvTeker.Dokun(0, FVector2D(1200.f, 500.f), true, 1080.f); Yaz(TEXT("simit_disi"), KvTeker.Par < 0);
					KvTeker.Dokun(0, Nk(-90.f), true, 1080.f); for (float A = -90.f; A <= -22.5f; A += 7.5f) KvTeker.Dokun(0, Nk(A), false, 1080.f); Yaz(TEXT("simit_yarim"), FMath::IsNearlyEqual(KvTeker.Tick(0.03f, Pr, true), 0.5f, 0.02f));
					for (float A = -22.5f; A <= 170.f; A += 7.5f) KvTeker.Dokun(0, Nk(A), false, 1080.f); Yaz(TEXT("simit_sinir"), KvTeker.Tick(0.03f, Pr, true) == 1.f);
					Pr[0] = false; const float O1 = KvTeker.Tick(0.13f, Pr, true), O2 = KvTeker.Tick(0.14f, Pr, true); Yaz(TEXT("simit_ortalanir"), O1 > 0.f && O1 < 1.f && O2 == 0.f); bDokunmatik = D0; KvDirTip = T0;
				}
				Bas(112); KvLimit = 30; Gz = 1.f; Dr = 0.f; KvDestek(0.03f, Gz, Dr, bE); Yaz(TEXT("limit_gazi_keser"), bKvLimitle && Gz == 0.f);
				bKvSerit = bKvLimitle = false; AyarYukle(); Yaz(TEXT("kayit"), bKvSerit && bKvLimitle);
				Bas(110); Bas(112); Yaz(TEXT("kapanir"), !bKvSerit && !bKvLimitle);
				{
					// korna 0,5 sn'de bir; sinyal yalnız yavaşken ve oyuncu direksiyonu tutunca; dörtlü iki yanı yakar
					KvBenKornaT = 0.f; const int32 N0 = KvBenKornaN; Bas(113); Bas(113); Yaz(TEXT("korna_tek"), KvBenKornaN == N0 + 1);
					auto Tut = [this](float Dr2, float Sn2) { for (float t = 0.f; t < Sn2; t += 0.05f) KvSinyal(0.05f, Dr2); };
					bKvDortlu = false; KvSinyalT = 0.f; KvSinyalYon = 0; Ben.Hiz = 4.f; Tut(1.f, 0.2f); Yaz(TEXT("sinyal_hemen_yanmaz"), KvSinyalYon == 0);
					Tut(1.f, 3.f); Yaz(TEXT("sinyal_sag"), KvSinyalYon == 1); Tut(0.f, 0.6f); Yaz(TEXT("sinyal_soner"), KvSinyalYon == 0);
					Tut(-1.f, 0.6f); Yaz(TEXT("sinyal_sol"), KvSinyalYon == -1); Tut(0.f, 0.7f); Ben.Hiz = 15.f; Tut(1.f, 1.f); Yaz(TEXT("hizliyken_yok"), KvSinyalYon == 0);
					Bas(114); Yaz(TEXT("dortlu"), bKvDortlu); int32 Lm = 0; Ben.A->SinyalYak(3); if (Dorse) Dorse->SinyalYak(3);
					for (ATurArac* A : { Ben.A, Dorse }) if (A) for (UStaticMeshComponent* C : A->Dortlu) if (C && C->IsVisible()) ++Lm; Yaz(TEXT("lambalar"), Lm == 6);
					const int32 Sn3 = (KvSesYukle(), KvTirKornaS.Num() * 10 + KvSinyalS.Num()); Yaz(TEXT("sesler"), Sn3 == 22); bKvDortlu = false;
				}
				UE_LOG(LogTemp, Warning, TEXT("ARAYUZ destek:%s"), *Sn); Ben.V = V0; Ben.Hiz = H0; KvToast = Ts; break;
			}
			case 12: Mola = 1; break;
			case 13: Cek(TEXT("a06_mola")); break;
			case 14: Mola = 0; AltyaziT = 0.f; KvToastT = 0.f; KvSureSinir = 60.f; Sure = 300.f; KvTeslimSure = 300.f; KvIndirBasla(); KvIndirP = 0.43f; KvRuz = 13.4f; bKvIndirDur = true; break;
			case 15: Cek(TEXT("a07_vinc")); break;
			case 16: KvIndirSifirla(); KvSonuc(); break;
			case 17: Cek(TEXT("a08_rapor")); break;
			case 18: Sonuc = 1; KvCeza = 1; KvHasar = 12.f; KvRaporS.Reset(); break;
			case 19: Cek(TEXT("a09_son")); break;
			case 20:
				UE_LOG(LogTemp, Warning, TEXT("ARAYUZ yazi %d gezildi"), YaziB);
				if (YaziB < 4 && FParse::Param(FCommandLine::Get(), TEXT("KvYaziHepsi"))) { Menuye(); ++YaziB; KvHasar = 0.f; KvBitti.Reset(); KvPara = 0; Bas(70); OtoAdim = 0; break; }
				{
					// Verilerimi sil: ilk dokunuş sorar, ikincisi siler (deneme kaydı kervan_oto.sav; ayar.sav varsayılana döner)
					Menuye(); Bas(90); KvPara = 500; KvBitti.Add(1, 3); bSes = false; Kaydet();
					Bas(406); const bool S1 = KvPara == 500 && Mola == 2; AySilT -= 1.0; Bas(406);
					const bool S2 = KvPara == 0 && !KvBitti.Num() && bSes && Mola == 0 && Faz == ETurFaz::Menu; KvPara = 7; KervanYukle();
					UE_LOG(LogTemp, Warning, TEXT("ARAYUZ veri sil: ilk dokunus sorar %d, ikinci siler %d, dosya da bos %d (hepsi 1 olmali)"), S1, S2, KvPara == 7 || KvPara == 0);
				}
				UE_LOG(LogTemp, Warning, TEXT("ARAYUZ bitti")); FPlatformMisc::RequestExit(false, TEXT("arayuz")); break;
			}
		}
		else if (!bTan && bKervan && KvOtoOn >= 4 && KvAdimBas > 0) { OtoAdim = FMath::Clamp(KvAdimBas, 0, (int32)UE_ARRAY_COUNT(Kz) - 1); if (KvAdimBas > 40)
			{
				// oyuncunun yolu: Kariyer sekmesi, kartın başlat düğmesi
				Bas(71); Bas(20); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 menuden: faz %d (2 olmali), sefer %d, yuk %s, spanzet dugmesi %d"), (int32)Faz, KvSeferN, *KvIs, KvSpanzetDugme() ? 1 : 0);
				KvSpanzet();
			}
			 KvAdimBas = 0; OtoT = Kz[OtoAdim] - 1.f; }
		else if (!bTan && bKervan && KvOtoOn >= 4 && OtoAdim < (int32)UE_ARRAY_COUNT(Kz) && OtoT >= Kz[OtoAdim])
		{
			switch (OtoAdim)
			{
			case 0: Foto(TEXT("k01_menu_ekip")); break;
			case 1: Arac = 0; AracDegis(0); Mod = 0; Basla(); break;
			case 2: Foto(TEXT("k02_liman")); break;
			case 3: Git(H->KvDug(60)); break;
			case 4: Foto(TEXT("k03_yol")); break;
			case 5: Git(H->KvDug(130)); break;
			case 6: Foto(TEXT("k04_yokus")); break;
			case 7: Git(H->KvDug(200)); break;
			case 8: Foto(TEXT("k05_koy")); break;
			case 9: Git(SonD(40)); break;
			case 10: Foto(TEXT("k06_turbinler")); break;
			case 11: KvSesYukle(); UE_LOG(LogTemp, Warning, TEXT("KERVAN ses: korna %d kayit, eds %d kayit"), KvKornaS.Num(), KvEdsSes.Num()); UE_LOG(LogTemp, Warning, TEXT("KERVAN trafik akisi: dogan %d, en cok yolda %d (sinir %d), ayni yon dogan %d (0 olmali)"), KvDoganN, KvAktifEnCok, (PLATFORM_IOS || PLATFORM_ANDROID) ? 4 : 5, KvAyniN); if (Trafikler.Num() && Trafikler[0].A) UE_LOG(LogTemp, Warning, TEXT("KERVAN carpisma: en yakin trafik %.2f m (trafik boy %.2f en %.2f, ben en %.2f); govdeye (cekici+dorse+eskort) en kisa bosluk %.2f m; kaza cekici %d, yuk temasi %d, korna %d, titresim %d, eds bip %d"), KvEnYakin, Trafikler[0].A->Boy, Trafikler[0].A->Genis, Ben.A->Genis, KvDorseYakin, KvKazaN[0], KvKazaN[1], KvKornaN, KvTitreN, KvEdsN);
				if (bKervan) UE_LOG(LogTemp, Warning, TEXT("KERVAN yolver: viraj yok %d, ileride %d, dibinde %d (6,6 m)"), KvVirSay[0], KvVirSay[1], KvVirSay[2]);
				UE_LOG(LogTemp, Warning, TEXT("KERVAN performans: ortalama %.1f FPS (%d kare)"), (float)OtoKare / FMath::Max(0.01f, OtoT - 5.f), OtoKare); KameraK = 1; break;
			case 12: Git(SonD(12)); break;
			case 13: Foto(TEXT("k07_saha")); FotoSonraKamera(0); break;
			case 14: Menuye(); Bas(41); break;
			case 15: Foto(TEXT("k08_menu_servis")); break;
			case 16: Basla(); Git(SonD(4)); Ben.Rota.Reset(); Ben.Rota.Add(H->Dug[SonD(2)].P); Ben.Rota.Add(KvHedef); Ben.Ri = 0; break;
			case 17:
			{
				Foto(TEXT("k09_tarla"));
				// sahne bir kare sonra değişir: k09 tarlada çekilsin (Issue #7, PR 8 incelemesi)
				FotoSonra([this, Git]()
				{
					Menuye(); Bas(40); Basla(); Git(H->KvDug(40)); Ben.V = FVector2D::ZeroVector; Ben.Rota.Reset();
					// yakın doğa kontrolü: kameranın önünde yol kenarına bir ağaç ve çalı öbeği (yaprak maskesi yakından görülsün)
					const FVector2D D = (H->Dug[H->KvDug(40) + 1].P - H->Dug[H->KvDug(40)].P).GetSafeNormal(), A = H->Dug[H->KvDug(40)].P + D * 24.f + Sag(D) * 12.f;
					H->Doga(TEXT("island_tree_02"), A, H->Arazi(A) - 0.2f, 30.f, 1.f);
					for (int32 j = 0; j < 4; ++j) { const FVector2D B = A + D * (j * 2.5f - 6.f) - Sag(D) * 4.5f; H->Doga(j % 2 ? TEXT("shrub_02") : TEXT("shrub_04"), B, H->Arazi(B) - 0.05f, j * 70.f, j % 2 ? 1.f : 2.2f, 0.f, false); }
				});
				break;
			}
			case 18: Foto(TEXT("k10_doga_yakin")); break;
			case 19: Menuye(); AracDegis(2); break;
			case 20: Foto(TEXT("k11_menu_tir")); break;
			case 21: Basla(); Git(H->KvDug(25)); break;
			case 22: Foto(TEXT("k12_tir_konvoy")); break;
			case 23: Git(H->KvDug(150)); KameraK = 1; break;
			case 24: Foto(TEXT("k13_tir_yukaridan")); FotoSonraKamera(0); break;
			case 25: UE_LOG(LogTemp, Warning, TEXT("KERVAN tir: kanat ucu temasi %d, altyazi '%s'"), KanatHasar, *Altyazi); Menuye(); AracDegis(0); break;
			case 26: Basla(); Git(H->KvDug(8)); Ben.V = FVector2D::ZeroVector; Ben.Rota.Reset(); KameraK = 2; break;
			case 27: Foto(TEXT("k14_vitrin_yakin")); FotoSonraKamera(0); break;
			case 28: Foto(TEXT("k15_vitrin")); break;
			// mola denetimi (G128): arka plan taklidi → mola ekranı; molada süre ve trafik ilerlememeli; ayarlar; devam
			case 29: OtoMolaTr = 0; for (int32 k = 0; k < Trafikler.Num(); ++k) if (Trafikler[k].bOn) { OtoMolaTr = k; break; } OtoMola[0] = Sure; OtoMola[1] = Trafikler.IsValidIndex(OtoMolaTr) ? Trafikler[OtoMolaTr].T : 0.f; OtoMola[2] = Trafikler.IsValidIndex(OtoMolaTr) ? Trafikler[OtoMolaTr].P.X : 0.f; KV_ARKA1.Broadcast(); break;
			case 30: Foto(TEXT("k16_mola")); break;
			case 31: Bas(84); break;
			case 32: Foto(TEXT("k17_ayarlar")); break;   // ekran görüntüsü kare sonunda alınır: ayarlar bir sonraki adımda kapanır
			// Nasıl Oynanır (Klasik openHelp): ayarlardan açılır, başı ve sonu (Lisanslar ve kaynaklar) çekilir, Kapat ayarlara döner
			case 33: Bas(87); break;
			case 34: Foto(TEXT("k18_yardim")); break;
			case 35: YardimKay = 1e7f; break;   // HUD üst sınıra kırpar: en alta
			case 36: Foto(TEXT("k19_yardim_lisans")); break;
			case 37:
			{
				const int32 OncekiEkran = Mola; const float Kay = YardimKay, KayMax = YardimKayMax;
				int32 KvYardimKart = 0; for (const FKsYardim& Yk : GKsYardim) KvYardimKart += (Yk.Dil == (bTr ? 0 : 1) && Yk.Tur == 0) ? 1 : 0;
				Bas(88);
				UE_LOG(LogTemp, Warning, TEXT("KERVAN yardim: ekran %d, kaydirma %.0f / %.0f px, kart %d, kapatinca ekran %d (2 olmali)"), OncekiEkran, Kay, KayMax, KvYardimKart, Mola);
				break;
			}
			case 38:
				UE_LOG(LogTemp, Warning, TEXT("KERVAN mola: acilan %d, ekran %d, sure %.3f -> %.3f, trafik x %.3f -> %.3f (8 sn molada ilerleme olmamali; arac %d yolda %d)"), MolaN, Mola, OtoMola[0], Sure, OtoMola[2], Trafikler.IsValidIndex(OtoMolaTr) ? Trafikler[OtoMolaTr].P.X : 0.f, OtoMolaTr, Trafikler.IsValidIndex(OtoMolaTr) ? (int32)Trafikler[OtoMolaTr].bOn : 0);
				Bas(91); Bas(80); OtoMola[0] = Sure; break;
			case 39: UE_LOG(LogTemp, Warning, TEXT("KERVAN mola: devamdan sonra sure %.3f -> %.3f, ekran %d"), OtoMola[0], Sure, Mola);
				// Kariyer sefer 1 (kasa): kasalar dorsede, spanzet bağlanmadan gaz kilitli (Klasik resetGame + lockGas + doStrap)
				Menuye(); KvSeferBaslat(1); OtoMola[0] = Ben.P.X; OtoMola[1] = Ben.P.Y; KameraK = 0; break;
			case 40: Foto(TEXT("k20_sefer1_spanzet")); break;
			case 41:
				UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 kilit: pilot gaz verdi, tir %.2f m kipirdadi (0'a yakin olmali), dugme %d, gorev '%s', uyari '%s', eskort %s, dorse kasa %s"), FVector2D::Distance(Ben.P, FVector2D(OtoMola[0], OtoMola[1])), KvSpanzetDugme() ? 1 : 0, *KvGorev(), *KvToast, (EskortA && !EskortA->IsHidden()) ? TEXT("gorunur") : TEXT("gizli"), (Dorse == DorseKasa && DorseKasa && !DorseKasa->IsHidden()) ? TEXT("evet") : TEXT("hayir"));
				Bas(100); break;
			case 42: Foto(TEXT("k21_sefer1_bagli")); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 spanzet: bagli %d, sayi %d, ses %d kayit, gorev '%s', uyari '%s'"), bKvBagli ? 1 : 0, KvSpanzetN, KvSpanzetS.Num(), *KvGorev(), *KvToast); break;
			case 43: Git(H->KvDug(40)); Ben.V = FVector2D::ZeroVector; Ben.Rota.Reset(); KameraK = 1; break;
			case 44: Foto(TEXT("k22_sefer1_yukaridan")); FotoSonraKamera(0); break;
			case 45: Git(H->KvDug(150)); Ben.Rota.Reset(); for (int32 k = H->KvDug(150); k < H->Dug.Num(); ++k) Ben.Rota.Add(H->Dug[k].P); Ben.Ri = 1; break;
			case 46: Foto(TEXT("k23_sefer1_yolda")); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 yolda: hiz %.1f km/sa, telsiz '%s', govdeye en kisa bosluk %.2f m, yuk temasi %d"), Ben.Hiz * 3.6f, *Altyazi, KvDorseYakin, KvKazaN[1]); break;
			// tırın hız sınırı (Klasik curLimit + trafficRules): HUD levhası o anki sınırı gösterir; EDS'den geçiş (kasa ağır değil: kent 50)
			case 47: Foto(TEXT("k24_sefer1_sinir")); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 sinir: S %.0f m, sinir %d km/sa (KvSinir %d), hiz %.1f km/sa, levha tablosu %d degisim"), RotaS(Ben.P), KvLimit, KvSinir(RotaS(Ben.P)), Ben.Hiz * 3.6f, H->KvLimS.Num()); break;
			case 48:
			{
				int32 k = 1; const float Hd = H->KvEdsS.Num() ? H->KvEdsS[0] - 110.f : 0.f;
				while (k + 2 < Nd && H->DugS[k] < Hd) ++k;
				Git(k); Ben.Rota.Reset(); for (int32 q = k; q < Nd; ++q) Ben.Rota.Add(H->Dug[q].P); Ben.Ri = 1;
				OtoMola[0] = (float)KvCeza; OtoMola[1] = (float)KvEdsN; OtoMola[2] = (float)KvEdsBit; break;
			}
			case 49: Foto(TEXT("k25_sefer1_eds")); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 eds: S %.0f m (kamera %.0f), sinir %d, hiz %.1f km/sa, eds bit %d -> %d, ceza %.0f -> %d, bip %.0f -> %d, uyari '%s'"),
				RotaS(Ben.P), H->KvEdsS.Num() ? H->KvEdsS[0] : -1.f, KvLimit, Ben.Hiz * 3.6f, (int32)OtoMola[2], KvEdsBit, OtoMola[0], KvCeza, OtoMola[1], KvEdsN, *KvToast); break;
			case 50: Menuye(); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 menu: sefer %d, yuk %s, saat %d, dorse kanat %s"), KvSeferN, *KvIs, Saat, Dorse == DorseKanat ? TEXT("evet") : TEXT("hayir")); break;
			// teslim halkası (Klasik ring + ringBeam, t_arr, o_park, TESLİM ET): 110 m önde yeşil halka ve ışık sütunu, halkada durunca düğme
			case 51:
			{
				KvSeferBaslat(1); KvSpanzet();
				int32 k = Nd - 2; while (k > 1 && H->DugS.Last() - H->DugS[k] < 110.f) --k;
				Git(k); Ben.V = FVector2D::ZeroVector; Ben.Rota.Reset(); break;
			}
			case 52: Foto(TEXT("k26_sefer1_halka")); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 halka: uzaklik %.0f m, vardi %d, uyari '%s', gorev '%s', halka %s, sutun %s, dugme %d"),
				FVector2D::Distance(Ben.P, KvHedef), bKvVardi ? 1 : 0, *KvToast, *KvGorev(), (KvHalka && KvHalka->IsVisible()) ? TEXT("gorunur") : TEXT("gizli"), (KvSutun && KvSutun->IsVisible()) ? TEXT("gorunur") : (KvSutun ? TEXT("gizli") : TEXT("yok")), KvTeslimDugme() ? 1 : 0); break;
			case 53:
			{
				// son düğüm aralığı uzun (≈40 m): tır hedefin 4 m gerisine, son kesimin doğrultusunda konur
				Git(SonD(2)); const FVector2D D = (KvHedef - H->Dug[SonD(2)].P).GetSafeNormal();
				Ben.P = KvHedef - D * 4.f; Ben.V = FVector2D::ZeroVector; Ben.Rota.Reset(); break;
			}
			case 54: Foto(TEXT("k27_sefer1_teslim")); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 teslim: uzaklik %.1f m, hiz %.2f m/s, dugme %d, gorev '%s'"), FVector2D::Distance(Ben.P, KvHedef), Ben.Hiz, KvTeslimDugme() ? 1 : 0, *KvGorev()); break;
			// drone taraması (Klasik startDrone + tapScene): TESLİM ET → drone yükün çevresinde döner, işaretlere dokunulur, hepsi taranınca 1,1 sn sonra sonuç
			case 55: Bas(101); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 drone: faz %d (2 olmali), drone %d, isaret %d, hasarli %d, gorev '%s', teslim suresi %.1f sn"), (int32)Faz, bKvDrone ? 1 : 0, KvIsaret.Num(), KvKotu, *KvGorev(), KvTeslimSure); break;
			case 56: Foto(TEXT("k28a_sefer1_drone")); break;
			case 57:
			{
				// ilk üç işarete ekrandaki yerinden dokunulur (dokunuş yolu sınanır); bulunamayan doğrudan taranır
				int32 Dk = 0;
				APlayerController* Pc = GetWorld()->GetFirstPlayerController();
				for (int32 i = 0; i < 3 && i < KvIsaret.Num(); ++i)
				{
					FVector2D E; const int32 Once = KvTaranan;
					if (Pc && Pc->ProjectWorldLocationToScreen(KvIsaret[i].P, E)) KvDroneDokun(E);
					if (KvTaranan > Once) ++Dk; else KvDroneTara(i);
				}
				Foto(TEXT("k28b_sefer1_tarama"));
				UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 tarama: %d/%d tarandi (%d dokunusla), gorev '%s', uyari '%s', bip %d, yorunge %.2f rad"), KvTaranan, KvIsaret.Num(), Dk, *KvGorev(), *KvToast, KvDroneBipN, KvOrb);
				break;
			}
			case 58: for (int32 i = 0; i < KvIsaret.Num(); ++i) KvDroneTara(i); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 tarama bitti: %d/%d, rapor bekleniyor %.1f sn, faz %d"), KvTaranan, KvIsaret.Num(), KvRaporT, (int32)Faz); break;
			// vinçle indirme (Klasik montajBasla ind): gazsız kıpırdamaz, gazla ilerler, 12 m/s üstünde durur
			case 59: UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 indirme: vinc %d, gazsiz ilerleme %.3f (0 olmali), dugme TESLIM %d"), bKvIndir ? 1 : 0, KvIndirP, KvTeslimDugme() ? 1 : 0); Foto(TEXT("k28e_indirme_bas")); KvRuz = 7.f; if (APlayerController* Pk = GetWorld()->GetFirstPlayerController()) Pk->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Pressed, 1.f)); break;
			case 60: Foto(TEXT("k28f_indirme_havada")); KvRuz = 14.4f; KvDeneP = KvIndirP; break;
			case 61: UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 indirme sert ruzgar: %.1f m/s, ilerleme %.3f -> %.3f (ayni olmali), durdu %d, hasar %.2f"), KvRuz, KvDeneP, KvIndirP, bKvIndirDur ? 1 : 0, KvHasar); Foto(TEXT("k28g_indirme_ruzgar")); KvRuz = 6.f; break;
			case 62: Foto(TEXT("k28h_indirme_inis")); FotoSonra([this]() { bKvEkipFoto = true; }); break;
			case 63: Foto(TEXT("k28i_saha_ekibi")); FotoSonra([this]() { bKvEkipFoto = false; }); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 indirme sonu: ilerleme %.2f, vinc %d, faz %d"), KvIndirP, bKvIndir ? 1 : 0, (int32)Faz); break;
			case 64: if (APlayerController* Pk = GetWorld()->GetFirstPlayerController()) Pk->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Released, 1.f)); break;
			case 65: Foto(TEXT("k28_sefer1_sonuc")); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 sonuc: faz %d (3 olmali), sonuc %d, teslim suresi %.1f sn, drone %d"), (int32)Faz, Sonuc, KvTeslimSure, bKvDrone ? 1 : 0); break;
			// yük hasarı (Klasik driveLogic): yol dışı ve sabit engel; ardından gecikmeli, cezalı, hasarlı teslim raporu ve kaydın geri okunması
			case 66:
				// vinç ortasında menüye dönüş: kasalar dorseye, kamera tıra, vinç boşa döner
				KvIndirBasla(); KvIndirTick(1.f, true); KvIndirTick(1.f, true);
				{
					const FVector Hv = DorseKasa->KasaKok->GetComponentLocation(); Menuye();
					UE_LOG(LogTemp, Warning, TEXT("KERVAN indirme yarida menu: vinc %d, kasalar %.1f m yer degistirdi, dorseye bagli %d, kamera tirda %d"), bKvIndir ? 1 : 0, FVector::Dist(Hv, DorseKasa->KasaKok->GetComponentLocation()) / 100.f,
						DorseKasa->KasaKok->GetAttachParent() == DorseKasa->Govde ? 1 : 0, GetWorld()->GetFirstPlayerController()->GetViewTarget() == Ben.A ? 1 : 0);
				}
				KvSeferBaslat(1);
				Bas(30); KvSpanzet(); Git(H->KvDug(150)); { const FVector2D D(FMath::Cos(FMath::DegreesToRadians(Ben.Yaw)), FMath::Sin(FMath::DegreesToRadians(Ben.Yaw))); Ben.P += Sag(D) * 9.f; Ben.V = D * 14.f; } Ben.Rota.Reset(); break;
			case 67: UE_LOG(LogTemp, Warning, TEXT("KERVAN yuk hasari: yol disi %.2f m, hiz %.1f, hasar %%%.2f (0'dan buyuk olmali), motorin %.2f L, yol %.0f m, uyari '%s'"), H->YolUzakligi(Ben.P), Ben.Hiz, KvHasar, KvLitre, KvYol, *KvToast); Foto(TEXT("k28c_sefer1_yoldisi")); break;
			case 68:
			{
				Git(SonD(2)); const FVector2D D = (KvHedef - H->Dug[SonD(2)].P).GetSafeNormal();
				Ben.P = KvHedef - D * 4.f; Ben.V = FVector2D::ZeroVector; Ben.Rota.Reset();
				KvHasar = 60.f; KvCeza = 6500; KvTiket = 2; Sure = KvSureSinir + 35.f; break;
			}
			case 69: Bas(101); for (int32 i = 0; i < KvIsaret.Num(); ++i) KvDroneTara(i); KvRaporT = 0.01f; KvDeneOp = true; break;
			case 70:
			{
				Foto(TEXT("k28d_sefer1_rapor_hasarli"));
				const int64 Pr = KvPara; const float Km = KvKm; const int32 Bn = KvBitti.Num(), Yl = KvBitti.FindRef(1);
				KvPara = 0; KvKm = 0.f; KvBitti.Reset(); KervanYukle();
				UE_LOG(LogTemp, Warning, TEXT("KERVAN kayit: %lld TL %.2f km %d sefer yildiz %d -> okunan %lld TL %.2f km %d sefer yildiz %d, siradaki %d"), Pr, Km, Bn, Yl, KvPara, KvKm, KvBitti.Num(), (int32)KvBitti.FindRef(1), KvSiradaki()); break;
			}
			// Türkçe harf sınaması (Issue #10): boş yolda, aracın 9 m önünde bütün Türkçe harfler
			case 71:
				// Sonraki Sefer: 2 henüz kurulmadı, kariyer kartına döner ve başlat düğmesi sefer açmaz
				Bas(102); Bas(20); UE_LOG(LogTemp, Warning, TEXT("KERVAN sefer1 sonraki: faz %d (1 olmali), siradaki %d, oynanir %d, sefer %d"), (int32)Faz, KvSiradaki(), KvOynanir(KvSiradaki()) ? 1 : 0, KvSeferN);
				Menuye(); KvSekme = 0; Mod = 0; AracDegis(0); Basla(); Git(H->KvDug(1)); Ben.V = FVector2D::ZeroVector; Ben.Rota.Reset(); break;
			case 72:
			{
				const FVector2D D(FMath::Cos(FMath::DegreesToRadians(Ben.Yaw)), FMath::Sin(FMath::DegreesToRadians(Ben.Yaw)));
				// oyun kipi nesnesi gizlidir, ona bağlanan yazı çizilmez: sahneye bağlanır
				UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(G); TabelaYazisi(Tx);
				Tx->SetupAttachment(G->Root); Tx->RegisterComponent();
				Tx->SetWorldLocationAndRotation(FVector((Ben.P + D * 9.f) * 100.f, (Ben.A ? Ben.A->GetActorLocation().Z : 0.f) + 330.f), FRotator(0, Ben.Yaw + 180.f, 0));
				Tx->SetText(FText::FromString(TEXT("ÇĞİÖŞÜ çğıöşü\nRÜZGÂR SAHASI · 1923"))); Tx->SetHorizontalAlignment(EHTA_Center); Tx->SetVerticalAlignment(EVRTA_TextCenter);
				Tx->SetWorldSize(70.f); Tx->SetTextRenderColor(FColor(20, 20, 20)); break;
			}
			case 73: Foto(TEXT("k29_turkce_harfler")); break;
			// tabela kontrastı (Issue #14): EDS levhası üç ışıkta, saha tabelası gecede (öğlesi k09, gün batımı k27)
			case 74: Dur(H->KvEdsS.Num() ? H->KvEdsS[0] - 88.f - 12.f : 100.f); break;
			case 75: Foto(TEXT("k30_eds_ogle")); FotoSonra([this]() { Saat = 1; H->SaatAyarla(1); if (Ben.A) Ben.A->FarAyar(1); }); break;
			case 76: Foto(TEXT("k31_eds_gunbatimi")); FotoSonra([this]() { Saat = 2; H->SaatAyarla(2); if (Ben.A) Ben.A->FarAyar(2); }); break;
			case 77: Foto(TEXT("k32_eds_gece")); FotoSonra([Dur, this]() { Dur(H->DugS.Last() - 30.f); }); break;
			case 78: Foto(TEXT("k33_saha_gece")); break;
			// tır gecede: far gücü (45.000 lümen; 15.000 ve 5.000 denendi, yol karanlık kaldı)
			case 79: Menuye(); AracDegis(2); Basla(); Git(Nd / 2); Ben.V = FVector2D::ZeroVector; Ben.Rota.Reset(); Saat = 2; H->SaatAyarla(2); Ben.A->FarAyar(2); break;
			case 80: Foto(TEXT("k34_tir_gece")); break;
			case 81: Menuye(); FPlatformMisc::RequestExit(false, TEXT("autoshot")); break;
			}
			++OtoAdim;
		}
		if (int32 Ib = 0; !bKervan && OtoAdim == 0 && OtoT > 1.f && FParse::Value(FCommandLine::Get(), TEXT("KvAdim="), Ib) && Ib > 0) { Bas(1); OtoAdim = FMath::Clamp(Ib, 0, 24); OtoT = Iz[OtoAdim] - 1.f; }   // yerel hızlı deneme
		if (!bTan && !bKervan && OtoAdim < 25 && OtoT >= Iz[OtoAdim])
		{
			switch (OtoAdim)
			{
			case 0: Foto(TEXT("01_dil")); break;
			case 1: Bas(1); break;
			case 2: Foto(TEXT("02_menu_devrim")); break;
			case 3: Bas(41); Bas(41); Bas(41); break;
			case 4: Foto(TEXT("03_menu_tug")); FotoSonra([this]() { Mod = 0; Basla(); }); break;   // menü fotoğrafı çizildikten sonra
			case 5: Foto(TEXT("04_kopru")); break;
			case 6: Foto(TEXT("05_karakoy")); break;
			case 7: Foto(TEXT("06_sahil")); break;
			case 8: Foto(TEXT("07_kabatas")); break;
			case 9: Parkur = 0; Mod = 1; Basla(); break;
			case 10: Foto(TEXT("08_yaris_baslangic")); break;
			case 11: Foto(TEXT("09_yaris")); break;
			case 12: Foto(TEXT("10_yaris2")); break;
			case 13: Foto(TEXT("11_yaris3")); break;
			case 14: Menuye(); Bas(12); Bas(53); break;
			case 15: Foto(TEXT("12_menu_sureli")); break;
			case 16: Basla(); break;
			case 17: Foto(TEXT("13_sureli_sisane")); break;
			case 18: Foto(TEXT("14_sureli_taksim")); break;
			case 19: Foto(TEXT("15_sureli_macka")); break;
			case 20: UE_LOG(LogTemp, Warning, TEXT("TUR performans: ortalama %.1f FPS (%d kare)"), (float)OtoKare / FMath::Max(0.01f, OtoT - 5.f), OtoKare); Saat = 1; H->SaatAyarla(1); if (Ben.A) Ben.A->FarAyar(1); break;
			case 21: Foto(TEXT("16_gunbatimi")); break;
			case 22: Saat = 2; H->SaatAyarla(2); if (Ben.A) Ben.A->FarAyar(2); break;
			case 23: Foto(TEXT("17_gece")); break;
			case 24: if (FParse::Param(FCommandLine::Get(), TEXT("istanbul"))) { FPlatformMisc::RequestExit(false, TEXT("autoshot")); break; } BolumAc(true); break;   // ardından Kervan Yolu bölümünün görüntüleri
			}
			++OtoAdim;
		}
		if (Faz == ETurFaz::Oyun && Ben.Rota.Num())
		{
			while (Ben.Ri < Ben.Rota.Num() - 1 && FVector2D::Distance(Ben.P, Ben.Rota[Ben.Ri]) < 20.f) ++Ben.Ri;
			float Ph = 30.f;
			if (bKvTam)
			{
				// sınırın biraz altında, viraja önceden yavaşlayarak, teslim halkasında durur
				const float Sm = RotaS(Ben.P), Kal = FVector2D::Distance(Ben.P, KvHedef);
				FVector2D D0, D1; RotaNokta(Sm + 5.f, &D0); RotaNokta(Sm + 45.f, &D1);
				const float Ac = FMath::Acos(FMath::Clamp((float)FVector2D::DotProduct(D0, D1), -1.f, 1.f)) / 40.f;   // eğrilik (1/m)
				Ph = FMath::Min((FMath::Min(KvLimit, KvSinir(Sm + 60.f)) - 3) / 3.6f, FMath::Sqrt(1.8f / FMath::Max(Ac, 0.002f)));
				// öndeki aynı yönlü araca yaklaşınca onun hızına iner
				for (const FTurSurucu& Tr : Trafikler)
				{
					const FVector2D R = Tr.P - Ben.P; const float On = FVector2D::DotProduct(R, D0);
					if (FVector2D::DotProduct(Tr.V, D0) > 0.f && On > 0.f && On < 60.f && FMath::Abs(FVector2D::DotProduct(R, Sag(D0))) < 2.4f) Ph = FMath::Min(Ph, Tr.Hiz + FMath::Max(-2.f, (On - 14.f) * 0.25f));
				}
				Ph = FMath::Max(0.f, Ph);
				// keskin sola dönüşü geniş al: kasa içeri savrulup karşı şeride taşmasın
				FVector2D D2; RotaNokta(Sm + 25.f, &D2); FVector2D D3; RotaNokta(FMath::Max(0.f, Sm - 14.f), &D3);
				const float Sola = -FMath::Min(FVector2D::DotProduct(D2, Sag(D0)), FVector2D::DotProduct(D0, Sag(D3)));
				KvTamYan = FMath::FInterpTo(KvTamYan, Sola > 0.5f ? 4.2f : 2.f, Dt, 2.f);
				if (Kal < 60.f) Ph = FMath::Min(Ph, FMath::Sqrt(FMath::Max(0.f, Kal - 5.f)) * 1.5f);
			}
			// -KvDestek: tam seferi oyuncu gibi destekler sürer (30 km/sa'e kadar gaz, sonra eller serbest)
			static const bool bDst = FParse::Param(FCommandLine::Get(), TEXT("KvDestek"));
			// servisin hedefi yoldan 90 m içeride, tarladaki türbin: yol bitince desteksiz oraya sürülür (oyuncu gibi)
			if (bKvTam && Arac == 1 && RotaS(Ben.P) > H->DugS.Last() - 20.f)
			{
				bKvSerit = false; KvSabit = 0.f;
				// sahadaki yarım kule hedefe giden düz çizginin üstünde: oyuncu gibi solundan geçilir
				const bool bKuleyeDek = FVector2D::DotProduct(Ben.P - H->KuleP, H->SekiF) < 0.f;
				Pilot(Ben, bKuleyeDek ? H->KuleP - Sag(H->SekiF) * 11.f : KvHedef, Gaz, Dir, 6.f);
			}
			else if (bKvTam && bDst)
			{
				bKvSerit = bKvLimitle = true;
				if (KvSabit <= 0.f && FVector2D::Distance(Ben.P, KvHedef) > 40.f) { Gaz = 1.f; if (Ben.Hiz * 3.6f > 24.f) { KvSabit = 80.f / 3.6f; Gaz = 0.f; } }
			}
			else Pilot(Ben, bKvTam ? RotaNokta(RotaS(Ben.P) + 14.f, &KvTamD) + Sag(KvTamD) * KvTamYan : Ben.Rota[Ben.Ri], Gaz, Dir, Ph);
			// -KvGeri=S: S metresinde durur, 10 sn direksiyon kırık geri gider, 10 sn ileri, sonra "Aracı yola çıkar"; ardından sefere devam
			if (KvGeriS > 0.f && KvGeriA == 0 && RotaS(Ben.P) > KvGeriS) { KvGeriA = 1; KvGeriT = 0.f; KvOlcT = 0.f; }
			if (KvGeriA > 0)
			{
				KvGeriT += Dt;
				if (KvGeriA == 1) { KvSabit = 0.f; bKvSerit = false; Dir = 0.f; Gaz = 0.f; bEl = true; if (Ben.Hiz < 0.3f) { KvGeriA = 2; KvGeriT = 0.f; bEl = false; } }
				else if (KvGeriA == 2) { KvSabit = 0.f; bKvSerit = false; Gaz = -1.f; Dir = 0.4f; if (KvGeriT > 10.f) { KvGeriA = 3; KvGeriT = 0.f; } }
				else if (KvGeriA == 3) { if (KvGeriT > 10.f) { Kurtar(); KvGeriA = 4; KvGeriT = 0.f; } }
				else if (KvGeriT > 6.f) { KvGeriA = 0; KvGeriS = -1.f; }
			}
			if (bKvTam && !bDst && FVector2D::Distance(Ben.P, KvHedef) < 9.f) { Gaz = 0.f; bEl = true; }
			static const bool bKesifD = FParse::Param(FCommandLine::Get(), TEXT("KvKesif"));   // deneme: önce drone keşfi
			static const bool bKesifA = FParse::Param(FCommandLine::Get(), TEXT("KvKesifAtla"));   // deneme: 2. saniyede Atla
			if (bKesifA && bKvKesif && KvKesT > 2.f) Bas(117);
			if (bKvKesOk && KvKes.Num()) { static bool bKf = false; const float Uk = KvKes[0].S - RotaS(Ben.P); if (!bKf && Uk < 150.f && Uk > 0.f) { bKf = true; Foto(TEXT("kesif_harita")); } }
			if (bKvBelge && bKesifD && !bKvKesOk) { static float Kt = 0.f; Kt += Dt; if (Kt > 0.4f && Kt - Dt <= 0.4f) Foto(TEXT("kesif_evrak")); if (Kt > 0.8f) { Kt = 0.f; Bas(116); } }
			else if (static const bool bEtF = FParse::Param(FCommandLine::Get(), TEXT("KvEtutFoto")); bEtF && bKvBelge && !bKvEtFoto && KvEtutVar() && !KvEtutFoto(Dt)) {}
			else if (bKvBelge && KvEtutVar() && !bKvEtFoto) { static float Et = 0.f; Et += Dt; if (Et > 0.3f) bKvEtutP = true; if (Et > 0.9f && Et - Dt <= 0.9f) Foto(TEXT("etut_panel")); if (Et > 1.2f && !KvEtutDokunDene(Dt)) {} else if (Et > 1.5f) { bKvEtutP = false; bKvEtFoto = true; } }
			else if (bKvBelge) { static float Bt = 0.f; Bt += Dt; if (Bt > 0.4f && Bt - Dt <= 0.4f) Foto(TEXT("tam_belge")); if (Bt > 1.2f) { Bas(115); UE_LOG(LogTemp, Warning, TEXT("KERVAN belge odendi: sure %.1f, asama %d (2 olmali)"), Sure, KvPst); } }
			if (bKvTam) { static bool bF1 = false, bF2 = false; const float Ss = RotaS(Ben.P); if (!bF1 && KvPst == 2 && Ss > H->KapiS - 30.f) { bF1 = true; Foto(TEXT("tam_kapi_kapali")); } if (!bF2 && bKvKapiAcik && KvKolA > 0.98f) { bF2 = true; Foto(TEXT("tam_kapi_acik")); } }
			static const bool bKapiZor = FParse::Param(FCommandLine::Get(), TEXT("KvKapiZor"));   // yalnız deneme: kapıda durmadan bastırır
			if (bKvTam && !bDst && !bKapiZor && KvPst == 2 && !bKvKapiAcik && KvKapiKalan(RotaS(Ben.P)) < FMath::Square(Ben.Hiz) / 3.f + 1.f) { Gaz = 0.f; bEl = true; }
			Aranma = 0.f;
		}
	}

	// Klasik #act (Space / E): SPANZET BAĞLA. Kariyer'de yük bağlanmadan gaz kilitli (Klasik lockGas), fren ve direksiyon serbest.
	if (bKvKesif && Faz == ETurFaz::Oyun && Mola == 0) { if (Vur(EKeys::E) || Vur(EKeys::SpaceBar) || Vur(EKeys::Enter) || Vur(EKeys::Gamepad_FaceButton_Bottom)) KvKesifBitir(); }
	else if (KvEtutAcikP() && KvEtutKaydir(Dt)) {}
	else if (bKvBelge && Faz == ETurFaz::Oyun && Mola == 0) { if (Vur(EKeys::G) || Vur(EKeys::Gamepad_FaceButton_Top)) KvKesifBasla(); else if (Vur(EKeys::E) || Vur(EKeys::SpaceBar) || Vur(EKeys::Enter) || Vur(EKeys::Gamepad_FaceButton_Bottom)) KvBelgeOde(); }
	else if (KvSpanzetDugme() && (Vur(EKeys::E) || Vur(EKeys::SpaceBar) || Vur(EKeys::Gamepad_FaceButton_Bottom))) KvSpanzet();
	else if (KvAcilDugme() >= 0 && (Vur(EKeys::E) || Vur(EKeys::SpaceBar) || Vur(EKeys::Gamepad_FaceButton_Bottom))) KvAcilCagir();
	else if (KvDenemeDugme() >= 0 && (Vur(EKeys::E) || Vur(EKeys::Gamepad_FaceButton_Bottom))) KvDenemeIsaret();   // boşluk sürerken el freni
	else if (KvTeslimDugme() && (Vur(EKeys::E) || Vur(EKeys::SpaceBar) || Vur(EKeys::Gamepad_FaceButton_Bottom))) KvTeslim();
	if (bKervan && Faz == ETurFaz::Oyun && Mola == 0 && KvSeferN > 0 && !bKvBagli)
	{
		KvBagliUyariT -= Dt;
		if (Gaz > 0.f)
		{
			if (KvBagliUyariT <= 0.f) { KvToastGoster(T(TEXT("Önce yükü spanzetle bağla"), TEXT("Strap down the cargo first")), FLinearColor::FromSRGBColor(FColor(255, 224, 138)), 2.f); KvBagliUyariT = 2.f; }
			Gaz = 0.f;
		}
	}
	if (Faz == ETurFaz::Oyun && Mola > 0)
	{
		// molada her şey durur (G128): sürüş, trafik, yaya, türbin, telsiz, uyarı ve süre sayaçları işlemez; yalnız sesler kısılır, radyo çalar
		if (MotorW) MotorW->Gain = 0.f;
		if (LastikW) LastikW->Gain = 0.f;
		if (SirenW) SirenW->Gain = 0.f;
		if (AmbW) AmbW->Gain = 0.05f;
		if (KolBekle > 0 && --KolBekle == 0)
			for (ATurArac* Ga : Garaj) if (Ga && Ga->Kol) { Ga->Kol->bEnableCameraLag = true; Ga->Kol->bEnableCameraRotationLag = true; }
		H->LambaIsikGuncelle(Dt);   // seçimden çıkmış lamba molada yarı yanık kalmaz; molada değişen Grafik de hemen işler
		RadyoTick(Dt);
		return;
	}
	CarpmaSayac -= Dt;
	KvSinyal(Dt, Dir);   // oyuncunun kendi direksiyonuyla (şerit takibinden önce)
	if (Faz == ETurFaz::Oyun)
	{
		if (GeriSay > 0.f) { GeriSay -= Dt; Gaz = 0.f; } else Sure += Dt;
		if (bOto && KvDeneOp && bKvIndir && KvIndirT > 0.6f) { KvDeneOp = false; Bas(103); }
		KvIndirTick(Dt, Gaz > 0.05f || (bKvTam && KvRuz <= 12.f));
		if (bKvDrone || bKvIndir) { Gaz = 0.f; Dir = 0.f; bEl = true; }   // Klasik showCtl(false): drone sırasında tır park hâlinde
		else { KvDestek(Dt, Gaz, Dir, bEl); KvKapiTick(Dt, Gaz, bEl); KvEtutTick(Dt, Gaz); KvKisaTick(); KvLimanTick(); }
		Sur(Ben, Dt, Gaz, Dir, bEl, GOz[AracBas + Arac]);
		if (bKervan) KvYukTick(Dt, Gaz, KvDarbe);
		KvDroneTick(Dt); KvKesifTick(Dt);
		Trafik(Dt); Yaya(Dt); Vapur(Dt); H->IsikGuncelle(GetWorld()->GetTimeSeconds()); H->LambaIsikGuncelle(Dt);
		Polisler(Dt);
		if (Mod >= 1)
		{
			if (Mod == 1) Yarisci(Dt);
			const int32 N = ParkurUzun(Parkur);
			if (FVector2D::Distance(Ben.P, KontrolNoktasi(Kn)) < 22.f)
			{
				++Kn; if (CarpW) CarpW->Hit2 = 1.f;
				if (Kn >= N)
				{
					Sonuc = 1; Faz = ETurFaz::Son;
					float& Rek = Mod == 1 ? EnIyi[Parkur] : EnIyiZ[Parkur];
					if (Mod == 1) Kirma = Sira();
					if (Rek <= 0.f || Sure < Rek) Rek = Sure;
					Kaydet();
				}
			}
			if (Mod == 2 && Faz == ETurFaz::Oyun && Sure > Limit) { Sonuc = 4; Faz = ETurFaz::Son; Aranma = 0.f; }
		}
		else if (bKervan && KvTeslimHalka())
		{
			// Klasik: ds < 150 ve !G.arr → "Hedefe az kaldı"; teslim TESLİM ET düğmesiyle (KvTeslim)
			if (!bKvVardi && FVector2D::Distance(Ben.P, KvHedef) < 150.f) { bKvVardi = true; KvToastGoster(T(TEXT("Hedefe az kaldı"), TEXT("Almost there")), FLinearColor::FromSRGBColor(FColor(143, 240, 164)), 2.f); }
		}
		else if (bKervan)
		{
			if (FVector2D::Distance(Ben.P, KvHedef) < 16.f)
			{
				Sonuc = 5; Faz = ETurFaz::Son; if (CarpW) CarpW->Hit2 = 1.f;
				float& Rek = KvEnIyi[FMath::Clamp(Arac, 0, 2)];
				if (Rek <= 0.f || Sure < Rek) Rek = Sure;
				Kaydet();
			}
		}
		else
		{
			// simgeler: yanından geçince adı ve "gezilen" sayısı
			for (int32 i = 0; i < H->Simgeler.Num(); ++i)
				if (FVector2D::Distance(Ben.P, H->Simgeler[i].P) < H->Simgeler[i].R && SonSimge != i)
				{
					SonSimge = i; SimgeT = 4.f;
					if (!GorulenSimge.Contains(i)) { GorulenSimge.Add(i); Kaydet(); if (CarpW) CarpW->Hit2 = 1.f; }
				}
		}
	}
	else
	{
		Trafik(Dt); Yaya(Dt); Vapur(Dt); H->IsikGuncelle(GetWorld()->GetTimeSeconds()); H->LambaIsikGuncelle(Dt);
		Polisler(Dt);
		if (Faz != ETurFaz::Son) Yorunge += Dt * 10.f;
	}
	SimgeT -= Dt;
	H->Ruzgar(Dt);
	if (bKervan) KervanTir(Dt);
	// kontrol noktası kapısı (Kervan Yolu'nda görev hedefi)
	{
		const bool bHalka = Faz == ETurFaz::Oyun && KvTeslimHalka() && !bKvIndir;
		const bool bGoster = Faz == ETurFaz::Oyun && ((Mod >= 1 && Kn < ParkurUzun(Parkur)) || (bKervan && !bHalka && !bKvIndir));
		if (KvHalka) KvHalka->SetVisibility(bHalka);
		if (bHalka && KvHalka)
		{
			// Klasik: halka 1 + sin(t·4)·0,04 ile nabız atar; sütun saydamlığı .12·nab (1 + sin(t·3)·0,35), 120 m'ye kadar tam, 420 m'de %30; 70 m'den yakında sütun çizilmez (kati.js sutunSondur)
			const float Tm = GetWorld()->GetTimeSeconds(), Nb = 1.f + FMath::Sin(Tm * 4.f) * 0.04f;
			KvHalka->SetWorldLocationAndRotation(H->W(KvHedef, 0.35f), FRotator::ZeroRotator);
			KvHalka->SetWorldScale3D(FVector(Nb, Nb, 1.f));
			if (KvSutun)
			{
				const float D = FVector2D::Distance(Ben.P, KvHedef);
				KvSutun->SetVisibility(D >= 70.f);
				KvSutun->SetWorldLocation(H->W(KvHedef, 13.f));
				if (KvSutunM) KvSutunM->SetScalarParameterValue(TEXT("Power"), 0.12f * (1.f + FMath::Sin(Tm * 3.f) * 0.35f) * FMath::Max(0.3f, FMath::Min(1.f, 1.f - (D - 120.f) / 430.f)) * 2.5f);
			}
		}
		else if (KvSutun) KvSutun->SetVisibility(false);
		for (UStaticMeshComponent* C : Halkalar) C->SetVisibility(bGoster);
		if (bGoster)
		{
			const FVector2D K = bKervan ? KvHedef : KontrolNoktasi(Kn);
			FVector2D D = (K - Ben.P).GetSafeNormal();
			if (bKervan && Arac == 0) D = (H->Dug.Last().P - H->Dug[H->Dug.Num() - 3].P).GetSafeNormal();
			if (!bKervan && Ben.Rota.Num() > 1) { for (int32 i = 1; i < Ben.Rota.Num(); ++i) if (FVector2D::Distance(Ben.Rota[i], K) < 1.f) { D = (Ben.Rota[i] - Ben.Rota[i - 1]).GetSafeNormal(); break; } }
			const FVector2D Rt = Sag(D);
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
			const float Yari = bKervan ? 7.f : 12.f;
			Halkalar[0]->SetWorldLocationAndRotation(H->W(K + Rt * Yari, 4.f), FRotator::ZeroRotator);
			Halkalar[0]->SetWorldScale3D(FVector(0.7f, 0.7f, 8.f));
			Halkalar[1]->SetWorldLocationAndRotation(H->W(K - Rt * Yari, 4.f), FRotator::ZeroRotator);
			Halkalar[1]->SetWorldScale3D(FVector(0.7f, 0.7f, 8.f));
			Halkalar[2]->SetWorldLocationAndRotation(H->W(K, 8.2f), FRotator(0, Yaw, 0));
			Halkalar[2]->SetWorldScale3D(FVector(0.8f, Yari * 2.f + 0.8f, 0.8f));
		}
	}
	// tramvay: T1 hattında gidip gelir
	if (Tramvay && H->TramYolu.Num() > 1)
	{
		float Top = 0.f; for (int32 i = 1; i < H->TramYolu.Num(); ++i) Top += FVector2D::Distance(H->TramYolu[i - 1], H->TramYolu[i]);
		TramT += TramYon * 9.f * Dt;
		if (TramT > Top) { TramT = Top; TramYon = -1; } else if (TramT < 0.f) { TramT = 0.f; TramYon = 1; }
		float K = TramT; FVector2D P = H->TramYolu[0], D(1, 0);
		for (int32 i = 1; i < H->TramYolu.Num(); ++i)
		{
			const float L = FVector2D::Distance(H->TramYolu[i - 1], H->TramYolu[i]);
			D = (H->TramYolu[i] - H->TramYolu[i - 1]) / FMath::Max(L, 0.01f);
			if (K <= L) { P = H->TramYolu[i - 1] + D * K; break; }
			K -= L; P = H->TramYolu[i];
		}
		FTurSurucu Tr; Tr.A = Tramvay; Tr.P = P; Tr.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); Tr.V = D * 9.f * TramYon;
		Tramvay->SetActorLocationAndRotation(H->W(P), FRotator(0, Tr.Yaw, 0));
		if (Faz == ETurFaz::Oyun) Carpis(Ben, Tr, true);
	}

	// kamera
	if (Ben.A->Kol)
	{
		Sarsinti = FMath::Max(0.f, Sarsinti - Dt * 2.2f);
		const float Sp = FMath::Abs(Ben.Hiz);
		static const float Uz[3] = { 820.f, 1350.f, 480.f }, Yk[3] = { 220.f, 420.f, 150.f };
		// Klasik his.js: sarsıntı "Sarsıntı ve titreşim" ayarına uyar, cihazda "Hareketi azalt" açıksa dörtte bire iner
		const float SarsK = bHis ? (Titresim::HareketAzalt() ? 0.25f : 1.f) : 0.f;
		Ben.A->Kol->SocketOffset = FVector(0, 0, Yk[KameraK]) + FVector(0, FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f)) * Sarsinti * SarsK * 20.f;
		Ben.A->Kol->TargetArmLength = Uz[KameraK] + Sp * 3.f;
		// kanat tırı: kamera kabinin arkasında, kanat kökünün üstünden yola bakar (kanat görüşü kapatmaz)
		if (bKervan && Arac == 2) { Ben.A->Kol->TargetArmLength = (KameraK == 1 ? 3400.f : 1500.f) + Sp * 2.f; Ben.A->Kol->SocketOffset.Z = KameraK == 1 ? 600.f : 1050.f; }
		// kanat dışı yük (Klasik camTarget: yatayda 19 m geride, 7,2 m yukarıda, 6 m önde 2,2 m'ye bakar): kasalar ve spanzetler kadrajda
		if (bKervan && Arac == 2 && !KvKanat() && KameraK == 0) { Ben.A->Kol->TargetArmLength = 1900.f + Sp * 2.f; Ben.A->Kol->SocketOffset.Z = 390.f; }
		if (Faz == ETurFaz::Oyun)
		{
			// kamera binanın içine girmesin: arabanın arkasında ilk duvara kadar kısalt
			const float Ist = Ben.A->Kol->TargetArmLength / 100.f;
			const FVector2D Geri = -FVector2D(FMath::Cos(FMath::DegreesToRadians(Ben.Yaw)), FMath::Sin(FMath::DegreesToRadians(Ben.Yaw)));
			for (float d = 2.f; d <= Ist; d += 1.f)
				if (H->IcindeMi(Ben.P + Geri * d, 0.6f)) { Ben.A->Kol->TargetArmLength = FMath::Max(250.f, (d - 1.2f) * 100.f); break; }
		}
		// tırda yukarıdan kamera 35° eğik: 16° iken tır kadrajın altında kalıyordu (k13, k22)
		Ben.A->Kol->SetRelativeRotation(FRotator(KameraK == 1 ? (bKervan && Arac == 2 ? -35.f : -16.f) : -10.f, Faz == ETurFaz::Oyun ? 0.f : 150.f + Yorunge, 0));
		// kanat (Klasik camTarget, kk): 35 m geride, 11 m solda, 16,7 m yukarıda, 20 m ilerideki yola bakar; tam arkada kalınca kanat,
		// hele lifter'da kalkıkken, ilerideki yolu örtüyordu
		if (bKervan && Arac == 2 && KvKanat() && KameraK == 0 && Faz == ETurFaz::Oyun)
		{
			const FVector Kon(-3500.f, -1100.f, 1670.f), Bak(2000.f, 0.f, 220.f);
			const FRotator Rk = (Bak - Kon).Rotation(); const float Kb = Ben.A->Kol->TargetArmLength;
			Ben.A->Kol->SetRelativeRotation(Rk);
			const float Sy = Ben.A->Kol->SocketOffset.Y;
			Ben.A->Kol->SocketOffset = Rk.UnrotateVector(Kon - Ben.A->Kol->GetRelativeLocation() + Rk.Vector() * Kb) + FVector(0, Sy, 0);
		}
		// kule (Klasik camTarget: 19 + 11 m geride, 7,2 + 7 m yukarıda, 6 m önde 2,2 m'ye bakar): segment yolu örtmez
		if (bKervan && Arac == 2 && KvKule() && KameraK == 0 && Faz == ETurFaz::Oyun)
		{
			const FVector Kon(-3000.f, 0.f, 1420.f), Bak(600.f, 0.f, 220.f);
			const FRotator Rk = (Bak - Kon).Rotation(); const float Kb = Ben.A->Kol->TargetArmLength;
			Ben.A->Kol->SetRelativeRotation(Rk);
			const float Sy = Ben.A->Kol->SocketOffset.Y;
			Ben.A->Kol->SocketOffset = Rk.UnrotateVector(Kon - Ben.A->Kol->GetRelativeLocation() + Rk.Vector() * Kb) + FVector(0, Sy, 0);
		}
		if (KvLambaFoto) { Ben.A->Kol->bEnableCameraLag = false; Ben.A->Kol->TargetArmLength = KvLambaFoto == 1 ? 1300.f : 2300.f; Ben.A->Kol->SocketOffset = FVector(0, 0, 100.f); Ben.A->Kol->SetRelativeRotation(FRotator(-6.f, KvLambaFoto == 1 ? 155.f : -12.f, 0)); }
		// kamera kipi değişti (C / oyun kolu, CI): kol boyu ve yükseklik tek karede sıçrıyor, bulanıklık bir kare sürüklenmesin (Issue #7)
		if (KameraK != KameraSon) { KameraSon = KameraK; KameraKes(); }
		if (KolBekle > 0 && --KolBekle == 0)
			for (ATurArac* Ga : Garaj) if (Ga && Ga->Kol) { Ga->Kol->bEnableCameraLag = true; Ga->Kol->bEnableCameraRotationLag = true; }
		Ben.A->Kamera->SetFieldOfView(76.f + 18.f * FMath::Clamp(Sp / 55.f, 0.f, 1.f));
		if (bTan && Faz == ETurFaz::Oyun)
		{
			// tanıtım çekimi: kamera açısı çekim tablosundan (TanTick); oyun kamerasının kendi ayarlarını ezer
			TanYaw += TanYawHiz * Dt;
			Ben.A->Kol->TargetArmLength = TanArm; Ben.A->Kol->SocketOffset = FVector(0, 0, TanZ);
			Ben.A->Kol->SetRelativeRotation(FRotator(TanPitch, TanYaw, 0));
			Ben.A->Kamera->SetFieldOfView(TanFov);
		}
	}
	// ses
	const float Sp = FMath::Abs(Ben.Hiz);
	const int32 Vites = FMath::Min(4, FMath::FloorToInt(Sp / 13.f));
	if (MotorW)
	{
		const bool bElektrik = AracBas + Arac == 3;
		if (bKervan && Arac == 2) Gaz = FMath::Min(Gaz, 1.f);
		MotorW->Freq = (bElektrik ? 60.f + Sp * 4.f : 36.f + Vites * 7.f + FMath::Fmod(Sp, 13.f) / 13.f * 58.f) + FMath::Abs(Gaz) * 6.f;
		MotorW->Gain = Faz == ETurFaz::Oyun ? (bElektrik ? 0.07f : 0.14f + 0.16f * FMath::Abs(Gaz)) : 0.06f;
	}
	if (MuzikW) MuzikW->Gain = bRadyoVar ? 0.f : (Faz == ETurFaz::Oyun ? 0.09f : 0.16f);   // şarkılar yüklenemezse eski sentez müzik
	if (AmbW) AmbW->Gain = Faz == ETurFaz::Oyun ? 0.11f : 0.07f;
	if (LastikW)
	{
		const FVector2D Ileri(FMath::Cos(FMath::DegreesToRadians(Ben.Yaw)), FMath::Sin(FMath::DegreesToRadians(Ben.Yaw)));
		const float Kayma = FMath::Abs(FVector2D::DotProduct(Ben.V, Sag(Ileri)));
		const float Hedef = (Faz == ETurFaz::Oyun && Sp > 7.f) ? FMath::Clamp((Kayma - 3.5f) / 9.f, 0.f, 0.45f) : 0.f;
		LastikW->Gain = FMath::FInterpTo(LastikW->Gain, Hedef, Dt, 10.f);
	}
	RadyoTick(Dt);
}

// ================================================================ HUD
// Yazılar: Slate Roboto'su istenen boyda çizilir (bitmap yazı büyütülünce bulanıklaşıyordu). Boy tek yerden gelir: Boy() = kod boyu × Ayarlar'daki
// "Yazı boyutu", gövde yazısının tabanı Tbn. Kutular, satırlar ve düğmeler yazının ölçüsüne göre açılır; Sigdir() ekrana sığmayan paneli küçültür.
static FSlateFontInfo HudYazi(const UFont* F, float Olcek)
{
	// tuval yalnız UFont nesnesi olan yazı tipini çizer: motorun çalışırken pişirilen Roboto'su (Regular / Bold)
	static TWeakObjectPtr<UFont> Rb;
	if (!Rb.IsValid()) { Rb = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto")); if (Rb.IsValid()) Rb->AddToRoot(); }
	return FSlateFontInfo(Rb.IsValid() ? Rb.Get() : F, FMath::Max(4.f, FMath::RoundToFloat(Olcek * 9.9f * 2.f) * 0.5f), F == GEngine->GetLargeFont() ? TEXT("Bold") : TEXT("Regular"));   // 9,9: eski orta boyun 1× satır yüksekliği
}

void ATurHUD::GetTextSize(const FString& Str, float& W, float& Hh, UFont* F, float Olcek) const
{
	W = Hh = 0.f;
	if (!FEngineFontServices::IsInitialized()) return;
	const TSharedPtr<FSlateFontMeasure> Om = FEngineFontServices::Get().GetFontMeasure(); if (!Om) return;
	const FSlateFontInfo Fi = HudYazi(F, Olcek);
	W = Om->Measure(Str, Fi).X; Hh = Om->GetMaxCharacterHeight(Fi);
}

void ATurHUD::DrawText(const FString& Str, FLinearColor C, float X, float Yy, UFont* F, float Olcek)
{
	if (bOlcum || !Canvas) return;
	FCanvasTextItem It(FVector2D(FMath::RoundToFloat(X), FMath::RoundToFloat(Yy)), FText::FromString(Str), HudYazi(F, Olcek), Tema(C, true));
	Canvas->DrawItem(It);
	if (bTara && C.A > 0.6f)
	{
		float Tw = 0.f, Th = 0.f; GetTextSize(Str, Tw, Th, F, Olcek); const FColor Q = Tema(C, true).ToFColor(true);
		Tara.Add(FString::Printf(TEXT("%.0f,%.0f,%.0f,%.0f|%d,%d,%d|%s"), X + GuvSol, Yy, X + GuvSol + Tw, Yy + Th, Q.R, Q.G, Q.B, *Str));
	}
}
void ATurHUD::DrawRect(FLinearColor C, float X, float Yy, float W, float Hh)
{
	if (bOlcum) return;
	const bool bTam = Canvas && W >= Canvas->ClipX * 0.99f;
	if (bTam && Hh >= Canvas->SizeY * 0.99f && C.A > 0.3f) Tara.Reset();   // perdenin altında kalan yazı ölçülmez
	const FLinearColor Rk = Tema(C, false, bTam);
	if (GuvTam > Canvas->ClipX) { const float X1 = X + W; const bool bS = X <= 0.5f, bG = X1 >= Canvas->ClipX - 0.5f; if (bS) X = -GuvSol; W = (bG ? GuvTam - GuvSol : X1) - X; }   // zemin çentiğin altına uzar
	AHUD::DrawRect(Rk, X, Yy, W, Hh);
}
void ATurHUD::DrawLine(float X0, float Y0, float X1, float Y1, FLinearColor C, float Kal) { if (!bOlcum) AHUD::DrawLine(X0, Y0, X1, Y1, C, Kal); }

float ATurHUD::Boy(float Ol) const { return bHam ? Ol : FMath::Max(Ol * FMath::Clamp(Ub, 0.85f, 1.2f), Ol >= 1.1f ? Tbn * 1.2f : Tbn) * Kc; }   // başlıklar (1,1 ve üstü) gövdeden belirgin büyük kalır
float ATurHUD::Yuk(float Ol, bool bBuyuk) const { float a = 0, h = 0; GetTextSize(TEXT("Ğ"), a, h, bBuyuk ? GEngine->GetLargeFont() : GEngine->GetMediumFont(), Boy(Ol) * TB * S); return h; }
float ATurHUD::Gn(const FString& Str, float Ol, bool bBuyuk) const { float w = 0, h = 0; GetTextSize(Str, w, h, bBuyuk ? GEngine->GetLargeFont() : GEngine->GetMediumFont(), Boy(Ol) * TB * S); return w; }

void ATurHUD::Y(const FString& Str, float X, float Yy, float Olcek, FLinearColor C, bool bOrta, bool bBuyuk, float EnGen)
{
	UFont* F = bBuyuk ? GEngine->GetLargeFont() : GEngine->GetMediumFont();
	float W = 0, Hh = 0, Ol = Boy(Olcek) * TB * S;
	GetTextSize(Str, W, Hh, F, Ol);
	if (EnGen > 0.f && W > EnGen) { const float H0 = Hh; Ol *= EnGen / W * 0.97f; GetTextSize(Str, W, Hh, F, Ol); Yy += (H0 - Hh) * 0.5f; }   // yere sığmayan tek satır küçülür
	const float PX = bOrta ? X - W * 0.5f : X, Gk = FMath::Max(1.f, 2.f * S);
	if (!bOlcum && bDenet && C.A > 0.5f)
	{
		// deneme: ekrandan taşan ya da okunmayacak kadar küçülen yazı günlüğe düşer
		const float Pt = Hh / S * (bDar ? 820.f : 402.f) / 1080.f;   // telefon ekranında satır yüksekliği (nokta; ekran boyu 402; tablette 820)
		if (PX < -1.f || PX + W > Canvas->ClipX + 1.f || Yy + Hh > Canvas->ClipY + 1.f || Yy < -1.f || (bDokun && Pt < 11.5f))
			if (!Denetlenen.Contains(Str)) { Denetlenen.Add(Str); UE_LOG(LogTemp, Warning, TEXT("YAZI SORUN: '%s' x %.0f–%.0f y %.0f–%.0f (ekran %.0fx%.0f), satir %.1f nokta"), *Str, PX, PX + W, Yy, Yy + Hh, Canvas->ClipX, Canvas->ClipY, Pt); }
	}
	if (!bAcik) DrawText(Str, FLinearColor(0, 0, 0, C.A * 0.55f), PX + Gk, Yy + Gk, F, Ol);
	DrawText(Str, C, PX, Yy, F, Ol);
}

// Koyu levhadaki uyarı yazısı: düz kırmızı beyaz gök önünde 2,0:1 kalıyordu (G154: en az 4,5)
static const FLinearColor GUyariYazi(1.f, 0.5f, 0.45f);

float ATurHUD::YZ(const FString& Str, float X, float Yy, float Olcek, FLinearColor C, bool bOrta, bool bBuyuk, float EnGen)
{
	// G154: açık gökyüzüne/yola düşen beyaz ve sarı yazı koyu zemin üstünde. 0,55 açık gökte 2,7–3,5:1 kaldı (Dell ölçümü), kural en az 4,5:1
	const float Hh = Yuk(Olcek, bBuyuk), W = EnGen > 0.f ? FMath::Min(EnGen, Gn(Str, Olcek, bBuyuk)) : Gn(Str, Olcek, bBuyuk);
	const float PX = bOrta ? X - W * 0.5f : X, Px = 12.f * S, Py = 3.f * S; KutuEkle(Str, PX - Px, Yy - Py, W + Px * 2.f, Hh + Py * 2.f, 0);
	static const bool bEnKotu = FParse::Param(FCommandLine::Get(), TEXT("KvYzBeyaz"));   // deneme: her levhanın arkası bembeyaz, yazı uyarı renginde
	if (bEnKotu) { DrawRect(FLinearColor::White, PX - Px - 8.f * S, Yy - Py - 8.f * S, W + (Px + 8.f * S) * 2.f, Hh + (Py + 8.f * S) * 2.f); C = GUyariYazi; }
	if (!bOlcum) DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.85f), PX - Px, Yy - Py, W + Px * 2.f, Hh + Py * 2.f);
	Y(Str, X, Yy, Olcek, C, bOrta, bBuyuk, EnGen);
	return Yy + Hh + 14.f * S;
}

TArray<FString> ATurHUD::Sar(const FString& Str, float EnGen, float Ol, bool bBuyuk) const
{
	TArray<FString> Soz, Out; Str.ParseIntoArrayWS(Soz); FString Sat;
	for (const FString& Q : Soz) { const FString Dn = Sat.IsEmpty() ? Q : Sat + TEXT(" ") + Q; if (!Sat.IsEmpty() && Gn(Dn, Ol, bBuyuk) > EnGen) { Out.Add(Sat); Sat = Q; } else Sat = Dn; }
	if (!Sat.IsEmpty()) Out.Add(Sat);
	return Out;
}

float ATurHUD::Metin(const FString& Str, float X, float Yy, float EnGen, float Ol, FLinearColor C, bool bOrta)
{
	const float Lh = Yuk(Ol);
	for (const FString& Q : Sar(Str, EnGen, Ol)) { Y(Q, X, Yy, Ol, C, bOrta, false, EnGen); Yy += Lh; }
	return Yy;
}

float ATurHUD::Kart(const FString& Str, float Yy, FLinearColor Zemin, FLinearColor Serit, FLinearColor C, float Ol)
{
	// ortadaki bilgi kartı (görev, telsiz, uyarı): genişliği sabit, yüksekliği sarılan yazı kadar; altındaki kartın yerini döndürür
	const float W = Canvas->ClipX, Bw = OrtaGen(), Bx = (W - Bw) * 0.5f;
	const TArray<FString> St = Sar(Str, Bw - 48.f * S, Ol);
	const float Lh = Yuk(Ol), Ph = Lh * St.Num() + 16.f * S;
	if (!bOlcum && bKartDn && HarSol > 0.f && Bx + Bw > HarSol && Yy < HarAlt) UE_LOG(LogTemp, Warning, TEXT("YAZI SORUN: kart haritaya biniyor: %s"), *Str.Left(40));
	if (!bOlcum) DrawRect(Zemin, Bx, Yy, Bw, Ph); KutuEkle(TEXT("kart ") + Str.Left(24), Bx, Yy, Bw, Ph, 1);
	if (Serit.A > 0.f && !bOlcum) DrawRect(Serit, Bx, Yy, 6.f * S, Ph);
	float Yk = Yy + 8.f * S; for (const FString& Q : St) { Y(Q, W * 0.5f, Yk, Ol, C, true, false); Yk += Lh; }
	return Yy + Ph + 10.f * S;
}
void ATurHUD::DestekYer(ATurOyun* O, float W, float Hh, FString Se[3], FBox2D R[3]) const
{
	const int32 Sb = FMath::RoundToInt(O->KvSabit * 3.6f); Se[0] = O->T(TEXT("ŞERİT"), TEXT("LANE")); Se[1] = O->T(TEXT("SABİT"), TEXT("CRUISE")); Se[2] = O->T(TEXT("LİMİT"), TEXT("LIMIT"));
	if (!O->bDokunmatik) { Se[0] += TEXT(" · L"); Se[1] += TEXT(" · K"); Se[2] += TEXT(" · J"); }
	if (Sb > 0) Se[1] = O->T(TEXT("SABİT "), TEXT("CRUISE ")) + (O->KvLimit < Sb ? FString::Printf(TEXT("%d/%d"), O->KvLimit, Sb) : FString::FromInt(Sb));
	const float Dh = FMath::Max((O->bDokunmatik ? 112.f : 64.f) * S, Yuk(0.7f, true) * 1.4f), Ar = 16.f * S;
	float Dw = 230.f * S; for (int32 k = 0; k < 3; ++k) Dw = FMath::Max(Dw, Gn(Se[k], 0.7f, true) + 78.f * S);
	// direksiyonda düğmeler simidin sağında alt alta durur (Klasik body.dirTeker #adas); dar ekranda (iPad) simidin üstünde
	const FBox2D Tk = FDireksiyon::R(Hh, W); const bool bTk = O->KvTekerVar(), bYan = bTk && Tk.Max.X + 24.f * S + Dw < W * 0.5f - 250.f * S;
	const float X = bYan ? Tk.Max.X + 24.f * S : 40.f * S, Al = bYan ? (float)Tk.Max.Y : bTk ? Tk.Min.Y - FMath::Max(12.f * S, 52.f * S - FDireksiyon::AltBosluk(Hh, W, 28.f)) : (O->bDokunmatik ? ATurOyun::DokunR(0, W, Hh).Min.Y : Hh - 30.f * S) - 24.f * S;
	for (int32 k = 0; k < 3; ++k) { const float Yy = Al - (3 - k) * Dh - (2 - k) * Ar; R[k] = FBox2D(FVector2D(X, Yy), FVector2D(X + Dw, Yy + Dh)); }
}

float ATurHUD::OrtaGen() const
{
	const float W = Canvas->ClipX, En = FMath::Min(W * (bDar ? 0.42f : 0.5f), 1100.f * S);
	// 16:9 telefonda (iPhone SE) harita ortaya yakın: kart daralır, yazı alt satıra geçer. Tablette kartlar zaten haritanın altında
	return bDar || HarSol <= 0.f ? En : FMath::Min(En, FMath::Max(540.f * S, (HarSol - W * 0.5f - 12.f * S) * 2.f));
}

void ATurHUD::Eylem(ATurOyun* O, int32 Id, const FString& Str, float W, float Hh)
{
	// Klasik #act: sarı, nabız gibi parlayan eylem düğmesi (SPANZET BAĞLA, TESLİM ET)
	if (bOlcum) return;
	const float Nb = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 5.f);
	// Düğme iki yanındaki düğmelerin arasına sığar: uzun yazı sarılır, yetmezse küçülür, o da yetmezse FREN ile EL'in üstüne çıkar. Eskiden İŞARETLE düğmesi FREN'e biniyor, dokunuş hem fren yapıp hem çağırıyordu
	TArray<FBox2D, TInlineAllocator<8>> Eng; FString Se[3]; FBox2D Dr[3]; DestekYer(O, W, Hh, Se, Dr); for (const FBox2D& Q : Dr) Eng.Add(Q);
	if (O->bDokunmatik) { for (int32 k = 2; k < 5; ++k) Eng.Add(ATurOyun::DokunR(k, W, Hh)); if (O->KvTekerVar()) Eng.Add(FDireksiyon::R(Hh, W)); else for (int32 k = 0; k < 2; ++k) Eng.Add(ATurOyun::DokunR(k, W, Hh)); }
	else Eng.Add(FBox2D(FVector2D(W - 260.f * S, Hh - 300.f * S), FVector2D(W, Hh)));   // hız göstergesi
	TArray<FString> St; float Ax = 0.f, Ay = 0.f, Aw = 0.f, Ah = 0.f, Lh = 0.f; bool bOldu = false;
	const float EnAz = 13.f * S * 1080.f / TelNokta(bDar), Alt[2] = { Hh - 104.f * S, O->bDokunmatik ? (float)ATurOyun::DokunR(4, W, Hh).Min.Y - 16.f * S : Hh - 320.f * S };
	const float Pm = O->bDokunmatik ? 45.f * Hh / TelNokta(bDar) : 0.f; float Pay = 0.f;   // parmak payı: dokunma alanı en az 44 nokta, görünen boy küçük kalabilir
	for (int32 Sr = 0; Sr < 2 && !bOldu; ++Sr) for (Kc = 1.f; Kc > 0.6f && !bOldu; Kc -= 0.06f)
	{
		Lh = Yuk(0.9f, true); if (Kc < 1.f && O->bDokunmatik && Lh < EnAz) break;
		for (int32 n = 1; n <= 3 && !bOldu; ++n)
		{
			Ah = FMath::Max(70.f * S, Lh * (n + 0.6f)); Pay = FMath::Max(0.f, (Pm - Ah) * 0.5f); Ay = Alt[Sr] - Ah - (Sr ? FMath::Max(0.f, Pay - 12.f * S) : 0.f); float Sol = 16.f * S, Sag = W - 16.f * S;
			for (const FBox2D& Q : Eng) if (Q.Max.Y + 12.f * S > Ay - Pay && Q.Min.Y - (Pay > 0.f ? 2.f : 12.f) * S < Ay + Ah + Pay) { if (Q.GetCenter().X < W * 0.5f) Sol = FMath::Max(Sol, (float)Q.Max.X + 16.f * S); else Sag = FMath::Min(Sag, (float)Q.Min.X - 16.f * S); }
			if (Sag - Sol < 160.f * S) continue;
			St = Sar(Str, Sag - Sol - 28.f * S, 0.9f, true); float Yg = 0.f; for (const FString& Q : St) Yg = FMath::Max(Yg, Gn(Q, 0.9f, true));
			if (St.Num() > n || Yg > Sag - Sol - 24.f * S) continue;
			Aw = FMath::Min(FMath::Max(380.f * S, Yg + 70.f * S), Sag - Sol); Ax = FMath::Clamp((W - Aw) * 0.5f, Sol, Sag - Aw); bOldu = true;
		}
		if (bOldu) break;
	}
	if (!bOldu && O->bOto) UE_LOG(LogTemp, Warning, TEXT("YAZI SORUN: eylem dugmesi sigmadi: %s"), *Str);
	DrawRect(FLinearColor::FromSRGBColor(FColor(255, 226, 154, (uint8)(110 + 120 * Nb))), Ax - 4.f * S, Ay - 4.f * S, Aw + 8.f * S, Ah + 8.f * S);
	DrawRect(FLinearColor::FromSRGBColor(FColor(246, 198, 78)), Ax, Ay, Aw, Ah * 0.5f);
	DrawRect(FLinearColor::FromSRGBColor(FColor(208, 142, 22)), Ax, Ay + Ah * 0.5f, Aw, Ah * 0.5f);
	const float Gk = Boy(0.9f) * TB * S; UFont* F = GEngine->GetLargeFont();
	float Yk = Ay + (Ah - Lh * St.Num()) * 0.5f; for (const FString& Q : St) { DrawText(Q, FLinearColor::FromSRGBColor(FColor(42, 26, 0)), Ax + (Aw - Gn(Q, 0.9f, true)) * 0.5f, Yk, F, Gk); Yk += Lh; }   // açık zeminde koyu yazı, gölgesiz (G154)
	Kc = 1.f;
	O->DugmeR.Add(FBox2D(FVector2D(Ax, Ay - Pay), FVector2D(Ax + Aw, Ay + Ah + Pay))); O->DugmeId.Add(Id);
}

void ATurHUD::Sigdir(float Alt, TFunctionRef<float()> Ciz)
{
	// önce çizmeden ölç: alt sınırı aşıyorsa yazılar (ve onlara bağlı satırlar) sığana dek küçülür
	bOlcum = true;
	for (Kc = 1.f; Kc > 0.5f && Ciz() > Alt; Kc -= 0.04f) {}
	bOlcum = false; Ciz(); Kc = 1.f;
}

float ATurHUD::DugY(float EnAz, float Ol) const { return FMath::Max(EnAz * S, Yuk(Ol, true) * (bDokun ? 1.7f : 1.45f)); }   // telefonda parmak payı

void ATurHUD::D(ATurOyun* O, int32 Id, float X, float Yy, float W, float Hh, const FString& Etiket, bool bSecili, float Olcek)
{
	if (bOlcum) return;
	TGuardValue<bool> Tg(bAcik, false);   // düğmenin kendi zemini var, temayla değişmez
	const bool bUst = O->Uzerinde == Id;
	DrawRect(bSecili ? FLinearColor(0.578f, 0.03f, 0.021f, 1.f) : FLinearColor(1.f, 1.f, 1.f, bUst ? 0.95f : 0.82f), X, Yy, W, Hh);
	DrawRect(FLinearColor(0.85f, 0.12f, 0.1f, 1.f), X, Yy + Hh - 4.f * S, W, 4.f * S);
	const float Th = Yuk(Olcek, true), En = W - 20.f * S;
	const FLinearColor C = bSecili ? FLinearColor::White : FLinearColor(0.02f, 0.03f, 0.05f);
	if (bSecili) Y(Etiket, X + W * 0.5f, Yy + (Hh - 4.f * S - Th) * 0.5f, Olcek, C, true, true, En);
	else
	{
		// açık zeminde koyu yazı gölgesiz: gölge harfleri bulandırıyordu
		UFont* F = GEngine->GetLargeFont(); float Tw = Gn(Etiket, Olcek, true), Ol = Boy(Olcek) * TB * S, Hy = Th;
		if (Tw > En) { Ol *= En / Tw * 0.97f; GetTextSize(Etiket, Tw, Hy, F, Ol); }
		DrawText(Etiket, C, X + (W - Tw) * 0.5f, Yy + (Hh - 4.f * S - Hy) * 0.5f, F, Ol);
	}
	O->DugmeR.Add(FBox2D(FVector2D(X, Yy), FVector2D(X + W, Yy + Hh)));
	O->DugmeId.Add(Id);
}

void ATurHUD::Harita(ATurOyun* O, float X, float Yy, float R)
{
	// yönü yukarı gösteren dönen mini harita (Midtown Madness gibi)
	// opak zemin + ince çerçeve: arkadaki türbin kanatları haritanın içinden görünmesin (Emre 7 Ara)
	DrawRect(FLinearColor(0.92f, 0.94f, 0.96f, 1.f), X - R - 3.f * S, Yy - R - 3.f * S, R * 2.f + 6.f * S, R * 2.f + 6.f * S);
	DrawRect(FLinearColor(0.07f, 0.2f, 0.28f, 1.f), X - R, Yy - R, R * 2.f, R * 2.f);
	const float Olc = R / 300.f;   // 300 m yarıçap
	const float YR = FMath::DegreesToRadians(O->Ben.Yaw);
	const FVector2D F(FMath::Cos(YR), FMath::Sin(YR)), Rt(-F.Y, F.X);
	auto Ekran = [&](const FVector2D& P) { const FVector2D D = P - O->Ben.P; return FVector2D(X + FVector2D::DotProduct(D, Rt) * Olc, Yy - FVector2D::DotProduct(D, F) * Olc); };
	auto Kirp = [&](FVector2D& A) { A.X = FMath::Clamp(A.X, X - R, X + R); A.Y = FMath::Clamp(A.Y, Yy - R, Yy + R); };
	for (const FTurYol& Yl : O->H->Yol)
	{
		FVector2D A = Ekran(O->H->Dug[Yl.A].P), B = Ekran(O->H->Dug[Yl.B].P);
		if ((A.X < X - R && B.X < X - R) || (A.X > X + R && B.X > X + R) || (A.Y < Yy - R && B.Y < Yy - R) || (A.Y > Yy + R && B.Y > Yy + R)) continue;
		Kirp(A); Kirp(B);
		DrawLine(A.X, A.Y, B.X, B.Y, FLinearColor(0.92f, 0.9f, 0.82f, 0.95f), FMath::Max(2.f, Yl.HW * Olc * 1.6f));
	}
	for (const FTurSurucu& P : O->Polis) { FVector2D A = Ekran(P.P); Kirp(A); DrawRect(FLinearColor(0.2f, 0.4f, 1.f), A.X - 4 * S, A.Y - 4 * S, 8 * S, 8 * S); }
	if (O->bKervan && O->KvTeslimHalka())
	{
		// Klasik drawMini: hedef yeşil daire (#6dff8c, yarıçap 7) ve beyaz çerçeve
		FVector2D K = Ekran(O->KvHedef); Kirp(K);
		auto Disk = [&](float Rd, const FLinearColor& Rk) { for (float Dy = -Rd; Dy < Rd; Dy += 1.f) { const float Dx = FMath::Sqrt(FMath::Max(0.f, Rd * Rd - (Dy + 0.5f) * (Dy + 0.5f))); DrawRect(Rk, K.X - Dx, K.Y + Dy, Dx * 2.f, 1.f); } };
		Disk(9.f * S, FLinearColor::White); Disk(7.f * S, FLinearColor::FromSRGBColor(FColor(0x6d, 0xff, 0x8c)));
	}
	else if (O->bKervan) { FVector2D K = Ekran(O->KvHedef); Kirp(K); DrawRect(FLinearColor(1.f, 0.25f, 0.1f), K.X - 7 * S, K.Y - 7 * S, 14 * S, 14 * S); }
	else if (O->Mod >= 1)
	{
		if (O->Mod == 1) for (const FTurSurucu& Rk : O->Rakip) { FVector2D A = Ekran(Rk.P); Kirp(A); DrawRect(FLinearColor(1.f, 0.8f, 0.1f), A.X - 4 * S, A.Y - 4 * S, 8 * S, 8 * S); }
		FVector2D K = Ekran(O->KontrolNoktasi(O->Kn)); Kirp(K);
		DrawRect(FLinearColor(1.f, 0.25f, 0.1f), K.X - 7 * S, K.Y - 7 * S, 14 * S, 14 * S);
	}
	if (O->bKervan && O->bKvKesOk) for (const ATurOyun::FKvKesif& N : O->KvKes) { const FVector2D K = Ekran(N.P); if (FMath::Abs(K.X - X) < R - 14.f * S && FMath::Abs(K.Y - Yy) < R - 14.f * S) KesifIsaret(K, N.Tur); }
	if (O->bKervan) EtutIsaret(O, [&](const FVector2D& P, FVector2D& K) { K = Ekran(P); return FMath::Abs(K.X - X) < R - 12.f * S && FMath::Abs(K.Y - Yy) < R - 12.f * S; });
	// oyuncu oku
	DrawLine(X, Yy - 10 * S, X - 7 * S, Yy + 8 * S, FLinearColor(1.f, 0.15f, 0.1f), 3.f * S);
	DrawLine(X, Yy - 10 * S, X + 7 * S, Yy + 8 * S, FLinearColor(1.f, 0.15f, 0.1f), 3.f * S);
	DrawLine(X - 7 * S, Yy + 8 * S, X + 7 * S, Yy + 8 * S, FLinearColor(1.f, 0.15f, 0.1f), 3.f * S);
}

FString ATurHUD::KsMetin(int32 I)
{
	FString M = (I >= 0 && I < (int32)UE_ARRAY_COUNT(GKsStr)) ? FString(GKsStr[I]) : FString();
	M.ReplaceInline(TEXT("₺"), TEXT("TL"));   // motor yazı tipinde ₺ yok
	M.ReplaceInline(TEXT("\u2605\uFE0E"), TEXT("*")); M.ReplaceInline(TEXT("\u2605"), TEXT("*"));
	return M;
}

float ATurHUD::KariyerKarti(ATurOyun* O, float X, float Yy, float Gen)
{
	// Klasik'in kariyer kartı, satır satır aynı metinlerle (KervanSefer.h ← web renderMenu); alt kenarını döndürür
	const int32 N = O->KvSiradaki(), Dl = O->bTr ? 0 : 1;
	const FLinearColor Beyaz(1, 1, 1), Sari(1.f, 0.82f, 0.2f), Neg(1.f, 0.45f, 0.4f), Pos(0.5f, 0.95f, 0.55f), Sol(0.75f, 0.8f, 0.86f);
	const float Lh = Yuk(0.55f), Sh = Lh * 1.12f, Bh = Yuk(0.95f, true), Pad = 24.f * S;
	// Navlun ve belge masrafı bugünkü bölge talebiyle hesaplanır (tablodaki metin talepsiz)
	const FKsSefer& Sf = GKsSefer[FMath::Clamp(N, 1, GKsSeferSay) - 1];
	const FTCHARToUTF8 Tip(GKsTip[Sf.Tip]);
	const double Nv = O->KvNavlun(N), Mas = KvRapor::KartMasraf(Nv, Tip.Get(), Sf.Bolge);
	auto Deger = [&](const FKsSatir& R)
	{
		const FString Et = GKsStr[R.Etiket];
		if (Et == TEXT("Navlun") || Et == TEXT("Freight")) return ATurOyun::KvTl(Nv);
		if (Et == TEXT("Belge ve aktarma masrafı") || Et == TEXT("Permits and transfer costs")) return TEXT("-") + ATurOyun::KvTl(Mas);
		if (Et == TEXT("Blade lifter ek bedeli") || Et == TEXT("Blade lifter surcharge")) return TEXT("+") + ATurOyun::KvTl(KvRapor::Elli(Nv * .24));
		return KsMetin(R.Deger);
	};
	float Eg = 0.f;
	for (const FKsSatir& R : GKsSatir) if (R.N == N - 1 && R.Dil == Dl) Eg = FMath::Max(Eg, Gn(KsMetin(R.Etiket), 0.55f));
	Eg = FMath::Min(Eg, Gen * 0.42f);
	const float Dgen = Gen - Eg - Pad * 2.f - 28.f * S;   // uzun değer alt satıra sarılır
	int32 Sat = 0; for (const FKsSatir& R : GKsSatir) if (R.N == N - 1 && R.Dil == Dl) Sat += FMath::Max(1, Sar(Deger(R), Dgen, 0.55f).Num());
	const float Hk = 14.f * S + Bh + 10.f * S + Sat * Sh + 6.f * S + Lh + 14.f * S;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.62f), X, Yy, Gen, Hk);
	DrawRect(FLinearColor(0.85f, 0.12f, 0.1f), X, Yy, 6.f * S, Hk);
	for (const FKsBas& B : GKsBas) if (B.N == N - 1 && B.Dil == Dl) { Y(KsMetin(B.Baslik), X + Pad, Yy + 14.f * S, 0.95f, Beyaz, false, true, Gen - Pad * 2.f); break; }
	float Ry = Yy + 24.f * S + Bh;
	for (const FKsSatir& R : GKsSatir)
	{
		if (R.N != N - 1 || R.Dil != Dl) continue;
		Y(KsMetin(R.Etiket), X + Pad, Ry, 0.55f, Sol, false, false, Eg);
		const TArray<FString> Ds = Sar(Deger(R), Dgen, 0.55f);
		for (const FString& Q : Ds) { Y(Q, X + Pad + Eg + 28.f * S, Ry, 0.55f, R.Renk == 1 ? Neg : (R.Renk == 2 ? Pos : Beyaz), false, false, Dgen); Ry += Sh; }
		if (!Ds.Num()) Ry += Sh;
	}
	for (const FKsBas& B : GKsBas) if (B.N == N - 1 && B.Dil == Dl) { Y(KsMetin(B.Alt), X + Pad, Ry + 6.f * S, 0.55f, Sari, false, false, Gen - Pad * 2.f); break; }
	// tamamlanan / toplam (Klasik ana ekran sayaçları)
	float Sy = Yy + Hk + 10.f * S;
	FString Tk = FString::Printf(TEXT("%.1f"), O->KvKm); if (O->bTr) Tk.ReplaceInline(TEXT("."), TEXT(","));
	{
		const TArray<FString> Ts = Sar(FString::Printf(TEXT("%s: %lld TL   ·   %s: %s km   ·   %s: %d / 1923"), *KsMetin(GKsUi[5][Dl]), O->KvPara, *KsMetin(GKsUi[6][Dl]), *Tk, *KsMetin(GKsUi[7][Dl]), O->KvBitti.Num()), Gen - 24.f * S, 0.55f);
		DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.78f), X, Sy, Gen, Ts.Num() * Lh + 8.f * S);
		float Ty = Sy + 4.f * S; for (const FString& Q : Ts) { Y(Q, X + 12.f * S, Ty, 0.55f, Sari, false, false); Ty += Lh; }
		Sy = Ty + 4.f * S;
	}
	const FString Hz = O->T(TEXT("Bu sefer Modern'de hazırlanıyor · Klasik'te oynanabilir"), TEXT("This job is being built in Modern · playable in Classic"));
	const TArray<FString> Hs = Sar(Hz, Gen * 0.68f - 24.f * S, 0.6f);
	const float By = Sy + 12.f * S, Dh = O->KvOynanir(N) ? DugY(76.f, 1.f) : FMath::Max(DugY(76.f, 1.f), Hs.Num() * Lh + 16.f * S);
	const bool bOyn = O->KvOynanir(N);
	if (bOyn) D(O, 20, X, By, Gen * 0.5f, Dh, KsMetin(GKsUi[2][Dl]), true, 1.f);
	else
	{
		// bu sefer Modern'de henüz kurulmadı: düğme yerine dürüst not
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.62f), X, By, Gen * 0.68f, Dh);
		float Hy = By + (Dh - Lh * Hs.Num()) * 0.5f; for (const FString& Q : Hs) { Y(Q, X + Gen * 0.34f, Hy, 0.6f, Beyaz, true, false); Hy += Lh; }
	}
	const float Ax = X + Gen * (bOyn ? 0.5f : 0.68f) + 16.f * S;
	D(O, 90, Ax, By, X + Gen - Ax, Dh, O->T(TEXT("Ayarlar"), TEXT("Settings")), false, 0.85f);
	return DenemeKarti(O, X, By + Dh, Gen);
}

void ATurHUD::Yildiz(float X, float Yy, float R, bool bDolu)
{
	// motor yazı tipinde ★ yok: beş köşeli yıldız üçgenlerle (Klasik .stars: dolu sarı, boş soluk)
	const FLinearColor C = bDolu ? FLinearColor::FromSRGBColor(FColor(255, 200, 60)) : bAcik ? FLinearColor(0.05f, 0.08f, 0.06f, 0.3f) : FLinearColor(1.f, 1.f, 1.f, 0.2f);
	FVector2D P[10];
	for (int32 k = 0; k < 10; ++k) { const float A = -HALF_PI + k * PI / 5.f, Rr = (k & 1) ? R * 0.42f : R; P[k] = FVector2D(X + FMath::Cos(A) * Rr, Yy + FMath::Sin(A) * Rr); }
	for (int32 k = 0; k < 10; ++k)
	{
		FCanvasTriangleItem It(FVector2D(X, Yy), P[k], P[(k + 1) % 10], GWhiteTexture);
		It.SetColor(C); It.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(It);
	}
}

void ATurHUD::RaporPaneli(ATurOyun* O, float W, float Hh)
{
	// Klasik #over: "Sefer Raporu" + "Sefer n", yıldızlar, satırlar, not; Sonraki Sefer · Tekrar Dene · Ana Menü; imza
	const FLinearColor Beyaz(1, 1, 1), Sari(1.f, 0.82f, 0.2f), Sol(0.78f, 0.83f, 0.88f), Neg(1.f, 0.5f, 0.45f), Pos(0.5f, 0.95f, 0.55f);
	DrawRect(FLinearColor(0.f, 0.03f, 0.08f, 0.6f), 0, 0, W, Hh);
	const float Pw = FMath::Min(W * 0.9f, (O->bDokunmatik ? 1700.f : 1200.f) * S), Px = (W - Pw) * 0.5f, Pad = 30.f * S;
	float Ph = Hh;   // ilk ölçüm geçişinde bulunur, çizimde zemin olur
	Sigdir(Hh - 16.f * S, [&]() -> float
	{
		const float Py = bOlcum ? 0.f : FMath::Max(8.f * S, (Hh - Ph) * 0.5f);
		DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.9f), Px, Py, Pw, Ph);
		DrawRect(FLinearColor(0.85f, 0.12f, 0.1f), Px, Py, Pw, 6.f * S);
		// başlık satırı: solda başlık, ortada yıldızlar, sağda sefer no (yıldızlar ayrı sıra tutmaz: satırlara yer kalır)
		const float Bh = FMath::Max(Yuk(1.2f, true), 76.f * S), Yb = Py + 14.f * S;
		Y(O->T(TEXT("Sefer Raporu"), TEXT("Job Report")), Px + Pad, Yb + (Bh - Yuk(1.2f, true)) * 0.5f, 1.2f, Beyaz, false, true, Pw * 0.34f);
		const FString Sn = O->KvDeneme() ? O->T(TEXT("Deneme sürüşü · Marmara"), TEXT("Dummy run · Marmara")) : FString::Printf(TEXT("%s %d"), *O->T(TEXT("Sefer"), TEXT("Job")), O->KvSeferN);
		Y(Sn, Px + Pw - Pad - Gn(Sn, 0.8f), Yb + (Bh - Yuk(0.8f)) * 0.5f, 0.8f, Sari, false, false);
		if (!bOlcum) for (int32 k = 0; k < 3; ++k) Yildiz(W * 0.5f + (k - 1) * 84.f * S, Yb + Bh * 0.52f, 36.f * S, k < O->KvYildiz);
		float Yk = Yb + Bh + 8.f * S;
		const float Lh = Yuk(0.8f), Sh = Lh * 1.12f;
		for (int32 i = 0; i < O->KvRaporS.Num(); ++i)
		{
			const FKvRaporSatir& R = O->KvRaporS[i];
			const bool bNet = i == O->KvRaporS.Num() - 1;
			if (bNet) DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.1f), Px + Pad * 0.5f, Yk, Pw - Pad, Sh);
			else DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.08f), Px + Pad, Yk + Sh - 1.f, Pw - Pad * 2.f, 1.f);
			const float Dg = Gn(R.B, 0.8f), Ty = Yk + (Sh - Lh) * 0.5f;
			Y(R.A, Px + Pad, Ty, 0.8f, bNet ? Beyaz : Sol, false, false, Pw - Pad * 2.f - Dg - 24.f * S);
			Y(R.B, Px + Pw - Pad - Dg, Ty, 0.8f, R.Renk == 1 ? Neg : (R.Renk == 2 ? Pos : Beyaz), false, false);
			Yk += Sh;
		}
		Yk = Metin(O->KvRaporNot, W * 0.5f, Yk + 8.f * S, Pw - Pad * 2.f, 0.8f, Sol, true) + 10.f * S;
		const float Bw = (Pw - Pad * 2.f - 32.f * S) / 3.f, Dh = DugY(70.f, 0.8f);
		D(O, 102, Px + Pad, Yk, Bw, Dh, O->T(TEXT("Sonraki Sefer"), TEXT("Next Job")), true, 0.8f);
		D(O, 30, Px + Pad + Bw + 16.f * S, Yk, Bw, Dh, O->T(TEXT("Tekrar Dene"), TEXT("Try Again")), false, 0.8f);
		D(O, 31, Px + Pad + (Bw + 16.f * S) * 2.f, Yk, Bw, Dh, O->T(TEXT("Ana Menü"), TEXT("Main Menu")), false, 0.8f);
		Yk += Dh + 6.f * S;
		Y(TEXT("Bir Mr. Anduv! yapımıdır."), W * 0.5f, Yk, 0.6f, Beyaz, true, false);
		Yk += Yuk(0.6f) + 8.f * S;
		if (bOlcum) Ph = Yk;
		return Yk;
	});
}

void ATurHUD::MolaPaneli(ATurOyun* O, float W, float Hh)
{
	// Klasik #pause: başlık "Mola  II"; Devam (öne çıkan) · Yeniden Başla · Aracı yola çıkar · Nasıl Oynanır · Ayarlar · Ana Menü; imza.
	// G128 gereği ses düğmeleri de burada: Ses · Telsiz · FM (Klasik Ayarlar satırlarıyla aynı anahtarlar). Fotoğraf modu Modern'e gelince eklenecek.
	const FLinearColor Beyaz(1.f, 1.f, 1.f), Sari(1.f, 0.82f, 0.2f), Kirmizi(0.85f, 0.12f, 0.1f);
	DrawRect(FLinearColor(0.f, 0.03f, 0.08f, 0.6f), 0, 0, W, Hh);
	const float Pw = FMath::Min(W - 40.f * S, (O->bDokunmatik ? 1400.f : 1100.f) * S), Px = (W - Pw) * 0.5f, X0 = Px + 24.f * S;
	const float Gp = 14.f * S, Iw = Pw - 48.f * S, Cw = (Iw - Gp) * 0.5f;
	float Ph = Hh;
	Sigdir(Hh - 16.f * S, [&]() -> float
	{
		const float Py = bOlcum ? 0.f : FMath::Max(8.f * S, (Hh - Ph) * 0.5f), Bh = FMath::Max(DugY(76.f, 0.9f), DokunBoy() - Gp), Sh = FMath::Max(DugY(60.f, 0.6f), DokunBoy() - Gp);
		DrawRect(FLinearColor(0.04f, 0.06f, 0.1f, 0.94f), Px, Py, Pw, Ph);
		DrawRect(Kirmizi, Px, Py, Pw, 6.f * S);
		Y(O->T(TEXT("Mola"), TEXT("Paused")), X0, Py + 16.f * S, 1.2f, Beyaz);
		Y(TEXT("II"), Px + Pw - 70.f * S, Py + 16.f * S, 1.2f, Sari);
		float Yy = Py + 28.f * S + Yuk(1.2f, true);
		D(O, 80, X0, Yy, Iw, Bh, O->T(TEXT("Devam"), TEXT("Resume")), true, 0.9f); Yy += Bh + Gp;
		D(O, 81, X0, Yy, O->bKervan ? Cw : Iw, Bh, O->T(TEXT("Yeniden Başla"), TEXT("Restart")), false, 0.8f);
		if (O->bKervan) D(O, 82, X0 + Cw + Gp, Yy, Cw, Bh, O->T(TEXT("Aracı yola çıkar"), TEXT("Put truck back on road")), false, 0.8f);
		Yy += Bh + Gp;
		D(O, 87, X0, Yy, Cw, Bh, KsMetin(GKsYardimUi[0][O->bTr ? 0 : 1]), false, 0.8f);   // Klasik pHelp: T('help')
		D(O, 84, X0 + Cw + Gp, Yy, Cw, Bh, O->T(TEXT("Ayarlar"), TEXT("Settings")), false, 0.8f);
		Yy += Bh + Gp;
		const bool bEmin = O->MolaMenuT >= 0.0 && FPlatformTime::Seconds() - O->MolaMenuT <= 4.0;
		D(O, 86, X0, Yy, Iw, Bh, bEmin ? O->T(TEXT("Emin misin? Sefer biter"), TEXT("Sure? The run ends")) : O->T(TEXT("Ana Menü"), TEXT("Main Menu")), bEmin, 0.8f);
		Yy += Bh + Gp;
		const FString Ac = O->T(TEXT("Açık"), TEXT("On")), Kp = O->T(TEXT("Kapalı"), TEXT("Off"));
		const int32 Ns = O->bRadyoVar ? 3 : 2;
		const float Sw = (Iw - Gp * (Ns - 1)) / Ns;
		D(O, 92, X0, Yy, Sw, Sh, O->T(TEXT("Ses"), TEXT("Sound")) + TEXT(": ") + (O->bSes ? Ac : Kp), false, 0.6f);
		D(O, 93, X0 + Sw + Gp, Yy, Sw, Sh, O->T(TEXT("Telsiz"), TEXT("Radio calls")) + TEXT(": ") + (O->bTelsiz ? Ac : Kp), false, 0.6f);
		if (Ns == 3) D(O, 94, X0 + (Sw + Gp) * 2.f, Yy, Sw, Sh, FString(TEXT("FM: ")) + (O->bRadyo ? Ac : Kp), false, 0.6f);
		Yy += Sh + 10.f * S;
		Y(TEXT("Bir Mr. Anduv! yapımıdır."), W * 0.5f, Yy, 0.6f, Beyaz, true, false);
		Yy += Yuk(0.6f) + 10.f * S;
		if (bOlcum) Ph = Yy;
		return Yy;
	});
}

void ATurHUD::YardimPaneli(ATurOyun* O, float W, float Hh)
{
	// Klasik openHelp (#help): başlık "Nasıl Oynanır" · Kapat; HELP kartları ve Klavye satırları Klasik'in kendi metinleri (KervanSefer.h ← Tools/kervan_yardim.js);
	// ardından "Lisanslar ve kaynaklar" (Modern'in kendi varlıkları: Klasik'teki three.js ve yazı tiplerinin yerine Unreal, Sketchfab, Poly Haven…) ve imza.
	// Uzun metin kaydırılır: sürükle, fare tekerleği, ok / W S / yön tuşları, sol çubuk. Kart sarma işi genişlik ya da dil değişince bir kez yapılır.
	const FLinearColor Beyaz(1.f, 1.f, 1.f), Kirmizi(0.85f, 0.12f, 0.1f), Sari(1.f, 0.82f, 0.2f), Tus(0.81f, 0.88f, 0.81f);
	const int32 Dl = O->bTr ? 0 : 1;
	DrawRect(FLinearColor(0.f, 0.03f, 0.08f, 0.66f), 0, 0, W, Hh);
	const float Pw = FMath::Min(W - 40.f * S, (O->bDokunmatik ? 1800.f : 1360.f) * S), Px = (W - Pw) * 0.5f, Py = 16.f * S, Ph = Hh - 32.f * S;
	const float X0 = Px + 24.f * S, Iw = Pw - 48.f * S - 18.f * S;   // sağda kaydırma çubuğuna yer
	DrawRect(FLinearColor(0.04f, 0.06f, 0.1f, 0.96f), Px, Py, Pw, Ph);
	DrawRect(Kirmizi, Px, Py, Pw, 6.f * S);
	Y(KsMetin(GKsYardimUi[0][Dl]), X0, Py + 16.f * S, 1.1f, Beyaz);
	const float Kpw = 260.f * S, Kph = DugY(60.f, 0.6f);
	D(O, 88, Px + Pw - 24.f * S - Kpw, Py + 16.f * S, Kpw, Kph, O->T(TEXT("Kapat"), TEXT("Close")), false, 0.6f);
	const float Cy0 = Py + 30.f * S + FMath::Max(Kph, Yuk(1.1f, true)), Cy1 = Py + Ph - 14.f * S, Ch = Cy1 - Cy0;

	UFont* F = GEngine->GetMediumFont();
	const float OlcB = Tbn, OlcT = Tbn * 1.12f, Pad = 18.f * S;
	TGuardValue<bool> Ham(bHam, true);   // boylar burada kesin: Tbn zaten Ayarlar'daki yazı boyutunu taşır
	auto Gen = [&](const FString& Str, float Olc) { float w = 0, h = 0; GetTextSize(Str, w, h, F, Olc * TB * S); return w; };
	auto Sar = [&](const FString& Str, float MaxW, float Olc)
	{
		// sözcük sözcük sarma (satır MaxW'yi geçmez; tek sözcük sığmıyorsa kendi satırında kalır)
		TArray<FString> Soz, Out; Str.ParseIntoArray(Soz, TEXT(" "), true);
		FString Sat;
		for (const FString& Sz : Soz)
		{
			const FString Den = Sat.IsEmpty() ? Sz : Sat + TEXT(" ") + Sz;
			if (!Sat.IsEmpty() && Gen(Den, Olc) > MaxW) { Out.Add(Sat); Sat = Sz; }
			else Sat = Den;
		}
		if (!Sat.IsEmpty()) Out.Add(Sat);
		return Out;
	};
	const FVector3f Anahtar(Iw, (float)Dl, Tbn * TB * S);
	if (!(Anahtar == YrAnahtar) || YrSatir.Num() == 0)
	{
		YrAnahtar = Anahtar; YrSatir.Reset(); YrKart.Reset();
		float h0 = 0.f, hh = 0.f; GetTextSize(TEXT("ÇĞŞgy"), h0, hh, F, OlcB * TB * S);
		const float Lh = hh * 1.12f, Lt = hh * (OlcT / OlcB) * 1.1f, Ti = Iw - Pad * 2.f;
		float Yk = 0.f;
		auto Kart = [&](const FString& Bas, const TFunction<void()>& Govde)
		{
			FYardimKart K; K.Ust = Yk; Yk += Pad;
			YrSatir.Add({ Bas, FString(), Yk, 0 }); Yk += Lt + 4.f * S;
			Govde();
			Yk += Pad; K.Alt = Yk; YrKart.Add(K); Yk += 12.f * S;
		};
		auto Metin = [&](const FString& M) { for (const FString& Sl : Sar(M, Ti, OlcB)) { YrSatir.Add({ Sl, FString(), Yk, 1 }); Yk += Lh; } };
		for (const FKsYardim& Yd : GKsYardim) if (Yd.Dil == Dl && Yd.Tur == 0) Kart(KsMetin(Yd.A), [&]() { Metin(KsMetin(Yd.B)); });
		Kart(KsMetin(GKsYardimUi[1][Dl]), [&]()
		{
			// Klavye: solda tuş, sağda iş (Klasik KEYS: iki uca yaslı)
			const float Bw = Ti * 0.64f;
			for (const FKsYardim& Yd : GKsYardim) if (Yd.Dil == Dl && Yd.Tur == 1)
			{
				const TArray<FString> Sl = Sar(KsMetin(Yd.B), Bw, OlcB);
				for (int32 k = 0; k < Sl.Num(); ++k) { YrSatir.Add({ k == 0 ? KsMetin(Yd.A) : FString(), Sl[k], Yk, 2 }); Yk += Lh; }
				Yk += 2.f * S;
			}
		});
		Kart(O->T(TEXT("Lisanslar ve kaynaklar"), TEXT("Licences and sources")), [&]()
		{
			Metin(O->T(
				TEXT("Harita ve yol verisi: © OpenStreetMap katkıcıları (ODbL), rotalar OSRM ile. Yükseklik: SRTM 1\" (NASA/USGS, kamu malı). 3B motor: Unreal Engine (Epic Games); gökyüzü ve bulutlar motorun kendi gök sistemi. Yazı tipleri: Roboto (Apache 2.0); tabelalarda Inter (© The Inter Project Authors, SIL OFL 1.1). Asfalt, zemin, beton ve sıva dokuları; ağaç, çalı ve ot modelleri, yük kasaları (wooden_crate_01): Poly Haven (CC0). Trafikteki otomobiller: comrade1280'in \"Generic passenger car pack\" modeli, Sketchfab (CC BY 4.0). Karşıdan gelen aracın kornası: GGBotNet, \"Car Sound Effects Pack\", OpenGameArt (CC0). Sinyal tıkı: artemditkovsky, Freesound (CC0). Vinç ve bariyer sesleri: GGBotNet, artisticdude ve rubberduck (OpenGameArt) ile craigsmith (Freesound) kayıtlarından türetildi (hepsi CC0). EDS kamerasının bip sesi, spanzet cırcırı, para ve yazar kasa sesi: ElevenLabs ses efekti. Telsiz anonsları: yapımcının kendi sesi (ElevenLabs ses klonu). Müzik: Mr. Anduv! FM, yapımcının kendi şarkıları. Tır, dorse, kanat, eskort aracı ve diğer çizim ve modeller bizim."),
				TEXT("Map and road data: © OpenStreetMap contributors (ODbL), routes via OSRM. Elevation: SRTM 1\" (NASA/USGS, public domain). 3D engine: Unreal Engine (Epic Games); sky and clouds from the engine's own sky system. Fonts: Roboto (Apache 2.0); Inter on signs (© The Inter Project Authors, SIL OFL 1.1). Asphalt, ground, concrete and plaster textures; tree, shrub and grass models, cargo crates (wooden_crate_01): Poly Haven (CC0). Traffic cars: \"Generic passenger car pack\" by comrade1280, Sketchfab (CC BY 4.0). Oncoming car horn: GGBotNet, \"Car Sound Effects Pack\", OpenGameArt (CC0). Indicator tick: artemditkovsky, Freesound (CC0). Crane and barrier sounds: derived from recordings by GGBotNet, artisticdude and rubberduck (OpenGameArt) and craigsmith (Freesound), all CC0. Speed camera beep, strap ratchet, coins and cash register: ElevenLabs sound effects. Radio calls: the developer's own voice (ElevenLabs voice clone). Music: Mr. Anduv! FM, the developer's own songs. The truck, trailer, blade, escort car and other drawings and models are our own.")));
		});
		YrSatir.Add({ TEXT("Bir Mr. Anduv! yapımıdır."), FString(), Yk + 6.f * S, 3 }); Yk += Lt + 18.f * S;
		YrBoy = Yk;
	}
	O->YardimKayMax = FMath::Max(0.f, YrBoy - Ch);
	O->YardimKay = FMath::Clamp(O->YardimKay, 0.f, O->YardimKayMax);
	const float Of = Cy0 - O->YardimKay;
	float h0 = 0.f, Lh = 0.f; GetTextSize(TEXT("ÇĞŞgy"), h0, Lh, F, OlcB * TB * S);
	for (const FYardimKart& K : YrKart)
	{
		const float U = FMath::Max(Cy0, K.Ust + Of), A = FMath::Min(Cy1, K.Alt + Of);
		if (A <= U) continue;
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.06f), X0, U, Iw, A - U);
		DrawRect(FLinearColor(0.85f, 0.12f, 0.1f, 0.8f), X0, U, 4.f * S, A - U);
	}
	for (const FYardimSatir& R : YrSatir)
	{
		const float Yy = R.Yy + Of;
		if (Yy < Cy0 - 2.f * S || Yy + Lh * (R.Tur == 0 || R.Tur == 3 ? OlcT / OlcB : 1.f) > Cy1 + 2.f * S) continue;   // görünen alanın dışındaki satır çizilmez
		switch (R.Tur)
		{
		case 0: Y(R.A, X0 + Pad, Yy, OlcT, Sari, false, false); break;
		case 1: Y(R.A, X0 + Pad, Yy, OlcB, Beyaz, false, false); break;
		case 2:
			if (!R.A.IsEmpty()) Y(R.A, X0 + Pad, Yy, OlcB, Tus, false, false);
			Y(R.B, X0 + Iw - Pad - Gen(R.B, OlcB), Yy, OlcB, Beyaz, false, false);
			break;
		default: Y(R.A, X0, Yy, OlcT, Beyaz, false, false); break;
		}
	}
	if (O->YardimKayMax > 0.f)
	{
		// kaydırma çubuğu: ne kadar metin kaldığını gösterir
		const float Bx = Px + Pw - 22.f * S, Oran = Ch / YrBoy, Th = FMath::Max(40.f * S, Ch * Oran);
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), Bx, Cy0, 6.f * S, Ch);
		DrawRect(FLinearColor(1.f, 0.82f, 0.2f, 0.9f), Bx, Cy0 + (Ch - Th) * (O->YardimKay / O->YardimKayMax), 6.f * S, Th);
	}
}

float ATurHUD::MenuCiz(ATurOyun* O, float X, float Gen)
{
	// sol sütun: başlık, sekmeler, kart / araç, görev, düğmeler; yükseklikler yazıya göre, alt kenarını döndürür
	const FLinearColor Beyaz(1.f, 1.f, 1.f), Kirmizi(0.85f, 0.12f, 0.1f), Sari(1.f, 0.82f, 0.2f);
	const float Ar = 16.f * S, Yg = (Gen - Ar) * 0.5f;
	float Yy = 24.f * S;
	Y(O->bKervan ? TEXT("KERVAN YOLU") : TEXT("İSTANBUL TURU"), X, Yy, 2.2f, Beyaz, false, true, Gen); Yy += Yuk(2.2f, true);
	Y(O->bKervan ? O->T(TEXT("Bandırma Limanı'ndan rüzgâr sahasına, gerçek yolda"), TEXT("From Bandırma Port to the wind farm, on the real road"))
		: O->T(TEXT("Güneşli bir günde şehrin yollarında"), TEXT("A sunny day on the streets of the city")), X, Yy, 0.8f, Sari, false, false, Gen); Yy += Yuk(0.8f) + 14.f * S;
	const float Th = DugY(60.f, 0.8f);
	if (O->bKervan)
	{
		// Klasik'teki gibi iki sekme: Serbest (ilk) · Kariyer; konum kayıtta tutulur
		const int32 Dl = O->bTr ? 0 : 1;
		D(O, 70, X, Yy, Yg, Th, KsMetin(GKsUi[0][Dl]), O->KvSekme == 0, 0.8f);
		D(O, 71, X + Yg + Ar, Yy, Yg, Th, KsMetin(GKsUi[1][Dl]), O->KvSekme == 1, 0.8f);
		if (O->KvSekme == 1) return KariyerKarti(O, X, Yy + Th + Ar, Gen);
	}
	else
	{
		const float SW = (Gen - Ar * 2.f) / 3.f;
		D(O, 10, X, Yy, SW, Th, O->T(TEXT("Serbest"), TEXT("Cruise")), O->Mod == 0, 0.8f);
		D(O, 11, X + SW + Ar, Yy, SW, Th, O->T(TEXT("Yarış"), TEXT("Race")), O->Mod == 1, 0.8f);
		D(O, 12, X + (SW + Ar) * 2.f, Yy, SW, Th, O->T(TEXT("Süreli"), TEXT("Blitz")), O->Mod == 2, 0.8f);
	}
	Yy += Th + Ar;
	// araç seçimi
	const FTurOzellik& Oz = GOz[O->AracBas + O->Arac];
	const float Ok = DugY(70.f, 1.2f), Lh = Yuk(0.55f), Ka = FMath::Max(Ok, Yuk(1.3f, true) + Yuk(0.8f)), Kh = 20.f * S + Ka + Lh * 3.f + 14.f * S;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.5f), X, Yy, Gen, Kh);
	D(O, 40, X + 14.f * S, Yy + 14.f * S, Ok, Ok, TEXT("<"), false, 1.2f);
	D(O, 41, X + Gen - 14.f * S - Ok, Yy + 14.f * S, Ok, Ok, TEXT(">"), false, 1.2f);
	Y(O->bTr ? Oz.Tr : Oz.En, X + Gen * 0.5f, Yy + 10.f * S, 1.3f, Beyaz, true, true, Gen - Ok * 2.f - 60.f * S);
	Y(Oz.Yil, X + Gen * 0.5f, Yy + 10.f * S + Yuk(1.3f, true), 0.8f, Sari, true, false, Gen - Ok * 2.f - 60.f * S);
	const float Bar[3] = { Oz.MaxS / 60.f, Oz.Ivme / 14.f, Oz.Tutus / 6.5f };
	static const TCHAR* BarTr[3] = { TEXT("Hız"), TEXT("Hızlanma"), TEXT("Yol tutuş") };
	static const TCHAR* BarEn[3] = { TEXT("Speed"), TEXT("Acceleration"), TEXT("Grip") };
	float Eg = 0.f; for (int32 i = 0; i < 3; ++i) Eg = FMath::Max(Eg, Gn(O->bTr ? BarTr[i] : BarEn[i], 0.55f));
	for (int32 i = 0; i < 3; ++i)
	{
		const float By = Yy + 20.f * S + Ka + i * Lh, Bx = X + 48.f * S + Eg, Bg = X + Gen - 24.f * S - Bx;
		Y(O->bTr ? BarTr[i] : BarEn[i], X + 24.f * S, By, 0.55f, Beyaz, false, false);
		DrawRect(FLinearColor(1, 1, 1, 0.2f), Bx, By + Lh * 0.5f - 6.f * S, Bg, 12.f * S);
		DrawRect(Kirmizi, Bx, By + Lh * 0.5f - 6.f * S, Bg * FMath::Clamp(Bar[i], 0.f, 1.f), 12.f * S);
	}
	Yy += Kh + 12.f * S;
	if (O->bKervan)
	{
		Yy = Metin(O->Arac == 0 ? O->T(TEXT("Görev: sabah vardiyası. Saha ekibini limandan rüzgâr sahasına götür."), TEXT("Job: morning shift. Take the site crew from the port to the wind farm."))
			: O->Arac == 1 ? O->T(TEXT("Görev: arızalı türbine yedek parça yetiştir. Son kısımda yolu bırak, tarladan sür."), TEXT("Job: rush a spare part to the broken turbine. Leave the road for the last stretch."))
			: O->T(TEXT("Görev: 70 m'lik kanadı limandan sahaya götür. Eskort önde, 50 km/sa; kanat ucu direklere, ağaçlara değmesin."), TEXT("Job: haul the 70 m blade from the port to the site. Escort ahead, 50 km/h; keep the tip clear of poles and trees.")), X, Yy, Gen, 0.7f, Beyaz);
		Yy = Metin(O->T(TEXT("Gerçek yol: 14 km, yokuşlu Edincik yolu · gerçek arazi ve türbinler"), TEXT("Real road: 14 km of hilly Edincik road · real terrain and turbines")), X, Yy, Gen, 0.6f, Sari);
		const float Rek = O->KvEnIyi[FMath::Clamp(O->Arac, 0, 2)];
		if (Rek > 0.f) { Y(FString::Printf(TEXT("%s %d:%02d"), *O->T(TEXT("En iyi süre:"), TEXT("Best time:")), (int32)Rek / 60, (int32)Rek % 60), X, Yy, 0.7f, Sari, false, false); Yy += Yuk(0.7f); }
	}
	else if (O->Mod >= 1)
	{
		const float Ph = FMath::Max(DugY(50.f, 0.8f), DokunBoy() - 8.f * S);
		for (int32 p = 0; p < GParkurSay; ++p)
		{
			FString E = O->bTr ? GParkurTr[p] : GParkurEn[p];
			const float Rek = O->Mod == 1 ? O->EnIyi[p] : O->EnIyiZ[p];
			if (Rek > 0.f) E += FString::Printf(TEXT("   %d:%02d"), (int32)Rek / 60, (int32)Rek % 60);
			D(O, 50 + p, X + (p % 2) * (Yg + Ar), Yy, Yg, Ph, E, O->Parkur == p, 0.8f);   // iki sütun: yazı küçülmeden sığar
			if (p % 2 || p == GParkurSay - 1) Yy += Ph + 8.f * S;
		}
	}
	else
	{
		Yy = Metin(O->T(TEXT("Eminönü'nden Beşiktaş'a, Sultanahmet'ten Yedikule'ye: dilediğin yere sür."), TEXT("From Eminönü to Beşiktaş, Sultanahmet to Yedikule: drive anywhere.")), X, Yy, Gen, 0.7f, Beyaz);
		Y(FString::Printf(TEXT("%s %d / %d"), *O->T(TEXT("Gezilen yerler:"), TEXT("Places visited:")), O->GorulenSimge.Num(), O->H->Simgeler.Num()), X, Yy, 0.7f, Sari, false, false); Yy += Yuk(0.7f);
		if (!O->bDokunmatik) Yy = Metin(O->T(TEXT("WASD/oklar sür · Boşluk el freni · C kamera · Esc menü"), TEXT("WASD/arrows drive · Space handbrake · C camera · Esc menu")), X, Yy, Gen, 0.6f, Beyaz);
	}
	Yy += 14.f * S;
	const float Bh = FMath::Max(DugY(76.f, 1.1f), O->bKervan ? 0.f : DokunBoy() - 10.f * S), Kc2 = FMath::Max(DugY(56.f, 0.7f), O->bKervan ? 0.f : DokunBoy() - 10.f * S);
	D(O, 20, X, Yy, Yg, Bh, O->T(TEXT("BAŞLA"), TEXT("START")), true, 1.1f);
	if (O->bKervan) D(O, 90, X + Yg + Ar, Yy, Yg, Bh, O->T(TEXT("Ayarlar"), TEXT("Settings")), false, 0.85f);
	else
	{
		static const TCHAR* SaatTr[3] = { TEXT("Saat: Öğle"), TEXT("Saat: Gün batımı"), TEXT("Saat: Gece") };
		static const TCHAR* SaatEn[3] = { TEXT("Time: Noon"), TEXT("Time: Sunset"), TEXT("Time: Night") };
		const float Sg = (Yg - Ar) * 0.56f;
		D(O, 21, X + Yg + Ar, Yy, Sg, Bh, O->bTr ? SaatTr[O->Saat] : SaatEn[O->Saat], false, 0.85f);
		D(O, 90, X + Yg + Ar * 2.f + Sg, Yy, Yg - Ar - Sg, Bh, O->T(TEXT("Ayarlar"), TEXT("Settings")), false, 0.85f);   // yazı boyutu buradan da seçilir
	}
	Yy += Bh + 12.f * S;
	if (!O->bKervan && bDokun)   // telefonda ikisi yan yana ve kısa: yarış listesi yazılar küçülmeden sığsın
	{
		D(O, 60, X, Yy, Yg, Kc2, TEXT("Kervan Yolu"), false, 0.75f); D(O, 62, X + Yg + Ar, Yy, Yg, Kc2, O->T(TEXT("Önizleme: Ayaz"), TEXT("Preview: Ayaz")), false, 0.75f);
		return Yy + Kc2;
	}
	if (!O->bKervan) { D(O, 60, X, Yy, Gen, Kc2, O->T(TEXT("Yeni bölüm: Kervan Yolu · Bandırma → rüzgâr sahası"), TEXT("New chapter: Caravan Road · Bandırma → wind farm")), false, 0.75f); Yy += Kc2 + 10.f * S; }
	// Ayaz önizlemesi (Emre, 11 Ara): Şehir Turu'nun çizim hattıyla antrepo çatışması; TestFlight'ta denemek için
	D(O, 62, X, Yy, Gen, Kc2, O->T(TEXT("Önizleme: Ayaz · antrepo çatışması"), TEXT("Preview: Ayaz · warehouse shootout")), false, 0.75f);
	return Yy + Kc2;
}

FVector2D ATurOyun::GuvenliPx(double Genislik) { const FVector2D P = Titresim::GuvenliPay() * Genislik; return FVector2D(FMath::RoundToDouble(P.X), FMath::RoundToDouble(P.Y)); }

void ATurHUD::DrawHUD()
{
	// Çentik payı: bütün arayüz güvenli alanın içine, soldan kaydırılıp daraltılarak çizilir; kenara değen zeminler ekranın ucuna uzar (DrawRect). Dokunma da aynı payla okunur (Tick)
	if (!Canvas || !Canvas->Canvas) return;
	const FVector2D G = ATurOyun::GuvenliPx(Canvas->ClipX); GuvSol = G.X; GuvTam = Canvas->ClipX;
	Canvas->ClipX = GuvTam - G.X - G.Y; Canvas->Canvas->PushRelativeTransform(FTranslationMatrix(FVector(GuvSol, 0., 0.)));
	Ekran();
	Canvas->Canvas->PopTransform(); Canvas->ClipX = GuvTam;
}

FVector ATurHUD::Izdusum(const FVector& Dunya) const
{
	TGuardValue<float> Tg(Canvas->ClipX, GuvTam); FVector E = Canvas->Project(Dunya); E.X -= GuvSol; return E;
}

void ATurHUD::Ekran()
{
	Super::DrawHUD();
	ATurOyun* O = Cast<ATurOyun>(GetWorld()->GetAuthGameMode());
	if (!O || !Canvas || !O->H) return;
	O->DugmeR.Reset(); O->DugmeId.Reset();
	// -KvKontrast: her karede çizilen yazının yeri ve rengi günlüğe yazılır; ölçümü Tools/arayuz_kontrast.py yapar (G154)
	static const bool bKt = FParse::Param(FCommandLine::Get(), TEXT("KvKontrast"));
	if (bKt)
	{
		for (const FString& Q : Tara) UE_LOG(LogTemp, Display, TEXT("HUDYAZI %s|%s"), *TaraAd, *Q);
		Tara.Reset(); bTara = !O->FotoAd.IsEmpty(); TaraAd = O->FotoAd; O->FotoAd.Reset();
	}
	if (O->bTan && O->Faz == ETurFaz::Oyun) return;   // tanıtım çekimi: arayüz yok
	const float W = Canvas->ClipX, Hh = Canvas->ClipY;
	S = FDireksiyon::Olcek(Hh, W); bDar = O->bDokunmatik && GuvTam < Hh * 1.65f; TB = bDar ? 1.5f : (O->bDokunmatik ? 2.2f : 1.7f);   // bDar: tablet; ekranı fiziksel olarak büyük, aynı oran gerekmez
	ON_SCOPE_EXIT { DokunBuyut(O, W, Hh); BoyBak(O, W, Hh); };   // menüler erken döner
	// yazı boyutu: Küçük 0,8 · Normal 1 · Büyük 1,2 · Çok büyük 1,45. Taban telefonda Normal'de ≈15 nokta satır (Emre, 25 Ara: "karınca duası"), masaüstünde 1080p'de ≈28 px
	static const float Uk[5] = { 1.f, 0.8f, 1.f, 1.2f, 1.45f };
	Ub = Uk[O->YaziB == 0 ? O->YaziOto() : FMath::Clamp(O->YaziB, 1, 4)]; Tbn = (O->bDokunmatik ? 1.2f : 1.05f) * Ub; Kc = 1.f; bHam = false; bDokun = O->bDokunmatik; bDenet = O->bOto;
	const bool bAcikT = O->KvTemaAcik(); bAcik = false;
	const FLinearColor Beyaz(1.f, 1.f, 1.f), Lacivert(0.06f, 0.1f, 0.2f), Kirmizi(0.85f, 0.12f, 0.1f), Sari(1.f, 0.82f, 0.2f);
	const FString Imza = TEXT("Bir Mr. Anduv! yapımıdır.");
	if (O->Faz == ETurFaz::Dil)
	{
		DrawRect(FLinearColor(0.f, 0.05f, 0.12f, 0.7f), 0, 0, W, Hh);
		Y(O->bKervan ? TEXT("KERVAN YOLU") : TEXT("İSTANBUL TURU"), W * 0.5f, Hh * 0.2f, 3.4f, Beyaz, true, true, W * 0.9f);
		Y(TEXT("Dil seçin  /  Choose your language"), W * 0.5f, Hh * 0.45f, 1.0f, Beyaz, true, true, W * 0.9f);
		const float BW = 380.f * S, BH = DugY(90.f, 1.1f);
		D(O, 1, W * 0.5f - BW - 20.f * S, Hh * 0.57f, BW, BH, TEXT("Türkçe"), false, 1.1f);
		D(O, 2, W * 0.5f + 20.f * S, Hh * 0.57f, BW, BH, TEXT("English"), false, 1.1f);
		Y(Imza, W * 0.5f, Hh - 20.f * S - Yuk(0.9f), 0.9f, Beyaz, true, false);
		return;
	}
	if (O->Faz == ETurFaz::Menu)
	{
		bAcik = bAcikT;
		if (O->Mola == 3) { YardimPaneli(O, W, Hh); return; }   // Ayarlar → Nasıl Oynanır (Klasik sHelp → #help)
		if (O->Mola == 2) { AyarPaneli(O, W, Hh); return; }   // menüden açılan Ayarlar (Klasik bSet → #setp)
		const float X = 80.f * S, Gm = O->bDokunmatik ? FMath::Min(W * 0.56f, 1300.f * S) : FMath::Min(W * 0.44f, 820.f * S);
		DrawRect(FLinearColor(0.f, 0.04f, 0.1f, bAcik ? 0.9f : 0.74f), 0, 0, X + Gm + 40.f * S, Hh);   // G154: koyu temada başlık ve görev yazısı göğe düşer
		Sigdir(Hh - 24.f * S - Yuk(0.7f), [&]() { return MenuCiz(O, X, Gm); });
		Y(Imza, X, Hh - 12.f * S - Yuk(0.7f), 0.7f, Beyaz, false, false);
		return;
	}
	if (O->bKvKesif && O->Faz == ETurFaz::Oyun && O->Mola == 0) { KesifPaneli(O, W, Hh); return; }   // Klasik showHud(false)
	if (O->Faz == ETurFaz::Son && O->KvRaporVar()) { bAcik = bAcikT; RaporPaneli(O, W, Hh); return; }
	if (O->Faz == ETurFaz::Son)
	{
		DrawRect(FLinearColor(0.f, 0.04f, 0.1f, 0.78f), 0, 0, W, Hh);
		FString A, B; TArray<TPair<FString, FLinearColor>> Ek;
		if (O->Sonuc == 1)
		{
			const float Rek = O->Mod == 1 ? O->EnIyi[O->Parkur] : O->EnIyiZ[O->Parkur];
			A = O->Mod == 1 ? FString::Printf(TEXT("%d. %s"), O->Kirma, *O->T(TEXT("oldun!"), TEXT("place!"))) : O->T(TEXT("Süre dolmadan bitirdin!"), TEXT("Beat the clock!"));
			B = FString::Printf(TEXT("%s %d:%02d · %s %d:%02d"), *O->T(TEXT("Süre"), TEXT("Time")), (int32)O->Sure / 60, (int32)O->Sure % 60, *O->T(TEXT("En iyi"), TEXT("Best")), (int32)Rek / 60, (int32)Rek % 60);
		}
		else if (O->Sonuc == 5)
		{
			const float Rek = O->KvEnIyi[FMath::Clamp(O->Arac, 0, 2)];
			const float Sr = O->KvTeslimSure >= 0.f ? O->KvTeslimSure : O->Sure;   // Klasik r_time: G.deliverT (drone taraması süreye girmez)
			A = O->Arac == 0 ? O->T(TEXT("Ekip sahada!"), TEXT("Crew on site!")) : O->Arac == 1 ? O->T(TEXT("Parça yetişti, türbin dönüyor!"), TEXT("Part delivered, the turbine spins!"))
				: (O->KanatHasar == 0 ? O->T(TEXT("Kanat sahada, tek çizik yok!"), TEXT("Blade on site, not a scratch!")) : O->T(TEXT("Kanat sahada"), TEXT("Blade on site")));
			B = FString::Printf(TEXT("%s %d:%02d · %s %d:%02d"), *O->T(TEXT("Süre"), TEXT("Time")), (int32)Sr / 60, (int32)Sr % 60, *O->T(TEXT("En iyi"), TEXT("Best")), (int32)Rek / 60, (int32)Rek % 60);
			if (O->Arac == 2 && O->KvKanat()) B += FString::Printf(TEXT(" · %s %d"), *O->T(TEXT("kanat ucu teması"), TEXT("blade tip hits")), O->KanatHasar);
			if (O->Arac == 0)
			{
				// Klasik acil.js rapor satırları: taşınan ekip 4 kişi, yolcu konforu (%85+ iyi, %60 altı kötü)
				const int32 Kp = O->KvKonforYuzde();
				const FString Ks = FString::Printf(TEXT("%s: %s · %s: %%%d"), *O->T(TEXT("Taşınan ekip"), TEXT("Team carried")), *O->T(TEXT("4 kişi"), TEXT("4 people")), *O->T(TEXT("Yolcu konforu"), TEXT("Passenger comfort")), Kp);
				Ek.Add({ Ks, Kp >= 85 ? FLinearColor(0.56f, 0.94f, 0.64f) : (Kp < 60 ? FLinearColor(1.f, 0.54f, 0.5f) : Beyaz) });
			}
			// Klasik sonuç satırları: r_fine "Trafik cezası" (EDS + kaza), r_cond "Yük durumu" (hasar varsa)
			if (O->KvCeza > 0) Ek.Add({ FString::Printf(TEXT("%s: %d TL"), *O->T(TEXT("Trafik cezası"), TEXT("Traffic fine")), O->KvCeza), Kirmizi });
			if (O->KvHasar > 0.f) Ek.Add({ FString::Printf(TEXT("%s: %%%d"), *O->T(TEXT("Yük durumu"), TEXT("Cargo condition")), FMath::RoundToInt(100.f - O->KvHasar)), O->KvHasar > 4.f ? Kirmizi : Beyaz });
		}
		else if (O->Sonuc == 4) { A = O->T(TEXT("Süre doldu!"), TEXT("Time's up!")); B = O->T(TEXT("Kestirmeleri dene, trafiğe takılma."), TEXT("Try shortcuts and dodge the traffic.")); }
		else { A = O->T(TEXT("Polis seni yakaladı!"), TEXT("Busted!")); B = O->T(TEXT("Bir dahaki sefere trafik kurallarına uy."), TEXT("Mind the traffic rules next time.")); }
		float Yy = Hh * 0.16f;
		Y(A, W * 0.5f, Yy, 2.4f, Beyaz, true, true, W * 0.92f); Yy += Yuk(2.4f, true) + 14.f * S;
		Y(B, W * 0.5f, Yy, 1.0f, Sari, true, true, W * 0.92f); Yy += Yuk(1.f, true) + 8.f * S;
		for (const TPair<FString, FLinearColor>& Q : Ek) { Y(Q.Key, W * 0.5f, Yy, 0.8f, Q.Value, true, true, W * 0.92f); Yy += Yuk(0.8f, true) + 4.f * S; }
		const float Bh = DugY(80.f, 1.f); Yy = FMath::Max(Yy + 20.f * S, Hh * 0.58f);
		D(O, 30, W * 0.5f - 380.f * S, Yy, 360.f * S, Bh, O->T(TEXT("Tekrar"), TEXT("Again")), true, 1.f);
		D(O, 31, W * 0.5f + 20.f * S, Yy, 360.f * S, Bh, O->T(TEXT("Menü"), TEXT("Menu")), false, 1.f);
		Y(Imza, W * 0.5f, Hh - 16.f * S - Yuk(0.7f), 0.7f, Beyaz, true, false);
		return;
	}
	// oyun içi
	const float R = 150.f * S * (O->bDokunmatik ? 0.85f : 1.f);
	const bool bVinc = O->bKvIndir;   // Klasik montaj: sürüş göstergeleri gizlenir, yalnız vinç kartı ve düğmeler kalır
	const float HarX = W - R - 30.f * S - (O->bDokunmatik ? 290.f * S : 0.f); bKartDn = O->bOto;
	HarSol = bVinc ? 0.f : HarX - R - 3.f * S; HarAlt = bVinc ? 0.f : R * 2.f + 33.f * S;
	Kutular.Reset(); if (!bVinc) { Harita(O, HarX, R + 30.f * S, R); KutuEkle(TEXT("harita"), HarSol, 27.f * S, R * 2.f + 6.f * S, R * 2.f + 6.f * S, 3); }
	const int32 Kmh = FMath::RoundToInt(FMath::Abs(O->Ben.Hiz) * 3.6f);
	if (!bVinc)
	{
		const float Yh = O->bDokunmatik ? Hh * 0.37f : Hh - 40.f * S - Yuk(2.2f, true) - Yuk(0.8f);
		const float Ya = YZ(FString::Printf(TEXT("%d"), Kmh), W - 130.f * S, Yh, 2.2f, Beyaz, true);
		YZ(O->T(TEXT("km/sa"), TEXT("km/h")), W - 130.f * S, Ya - 6.f * S, 0.8f, Sari, true, false);
	}
	const float Sx = 40.f * S, SGen = (W - OrtaGen()) * 0.5f - Sx - 32.f * S;   // sol sütun: ortadaki kartlara değmez
	float Sy = 30.f * S;
	auto Levha = [&]()
	{
		// hız sınırı levhası (Klasik limB: o anki curLimit); sayı levhanın ortasında
		const float Lb = FMath::Max(72.f * S, Yuk(0.9f, true) * 1.35f), Cz = Lb * 0.11f;
		if (bOlcum) return Lb;
		KutuEkle(TEXT("hiz levhasi"), Sx, Sy, Lb, Lb, 0); DrawRect(FLinearColor(0.8f, 0.05f, 0.05f), Sx, Sy, Lb, Lb); DrawRect(FLinearColor::White, Sx + Cz, Sy + Cz, Lb - Cz * 2.f, Lb - Cz * 2.f);
		const FString Ls = FString::FromInt(O->KvLimit); UFont* Fl = GEngine->GetLargeFont();
		DrawText(Ls, FLinearColor::Black, Sx + (Lb - Gn(Ls, 0.9f, true)) * 0.5f, Sy + (Lb - Yuk(0.9f, true)) * 0.5f, Fl, Boy(0.9f) * TB * S);
		return Lb;
	};
	if (O->bKervan)
	{
		const FVector2D Dd = O->KvHedef - O->Ben.P;
		if (!bVinc)
		{
			auto SolSutun = [&]() -> float
			{
			Sy = 30.f * S; float SyA = 0.f;
			if (O->KvSeferN > 0)
			{
				// Klasik r2b: Kariyer'de kalan süre (yük bağlanınca işler; süre aşılınca kırmızı ve eksi)
				const float Kal = O->KvSureSinir - (O->bKvBagli ? (O->KvTeslimSure >= 0.f ? O->KvTeslimSure : O->Sure) : 0.f);
				Sy = YZ(ATurOyun::KvDk(Kal), Sx, Sy, 1.5f, Kal < 0.f ? GUyariYazi : Beyaz);
			}
			else Sy = YZ(FString::Printf(TEXT("%d:%02d"), (int32)O->Sure / 60, (int32)O->Sure % 60), Sx, Sy, 1.5f, Beyaz);
			Sy = YZ(O->Arac == 1 ? O->T(TEXT("Hedef: arızalı türbin"), TEXT("Target: broken turbine")) : O->T(TEXT("Hedef: rüzgâr sahası girişi"), TEXT("Target: wind farm gate")), Sx, Sy, 0.8f, Sari, false, false, SGen);
			FString Uz = FString::Printf(TEXT("%.1f km"), Dd.Size() / 1000.f); if (O->bTr) Uz.ReplaceInline(TEXT("."), TEXT(","));
			Sy = YZ(Uz, Sx, Sy, 0.8f, Beyaz, false, false);
			const float Lb = Levha(), Yx = Sx + Lb + 24.f * S, Yn = SGen - Lb - 24.f * S;
			if (O->Arac == 2)
			{
				float Yb = O->KvKanat() && O->KvSeferN > 0 ? Sy : Sy + (Lb - Yuk(0.7f)) * 0.5f;
				if (O->KvKanat()) SyA = Yb = YZ(FString::Printf(TEXT("%s: %d"), *(O->KvDeneme() ? O->T(TEXT("Dorse teması"), TEXT("Trailer hits")) : O->T(TEXT("Kanat ucu teması"), TEXT("Blade tip hits"))), O->KanatHasar), Yx, Yb, 0.7f, O->KanatHasar ? GUyariYazi : Beyaz, false, false, Yn);
				if (O->KvSeferN > 0)
				{
					// Klasik r1b: yük durumu (%4 üstü hasarda sarı, %20 üstünde kırmızı)
					const int32 Dy = FMath::RoundToInt(100.f - O->KvHasar);
					SyA = YZ(O->T(TEXT("Yük"), TEXT("Load")) + (O->bTr ? FString::Printf(TEXT(" %%%d"), Dy) : FString::Printf(TEXT(" %d%%"), Dy)), Yx, Yb, 0.7f, O->KvHasar > 20.f ? GUyariYazi : (O->KvHasar > 4.f ? Sari : Beyaz), false, false, Yn);
				}
			}
			return FMath::Max(Sy + Lb, SyA);
			};
			// direksiyonda ve en büyük yazıda levha ŞERİT'e biniyordu: sütun desteklerin üstüne sığana dek küçülür
			FString Se[3]; FBox2D Dr[3]; DestekYer(O, W, Hh, Se, Dr);
			if (O->bKvDrone || Dr[0].Min.X > Sx + SGen) SolSutun(); else Sigdir((float)Dr[0].Min.Y - 10.f * S, SolSutun);
		}
		// kısa uyarı kartı (Klasik toast): hız, EDS, kaza ve yük teması
		// Klasik #obj (görev çubuğu) ve #act (sarı eylem düğmesi): Kariyer seferinde
		// ortadaki kartlar yukarıdan aşağı dizilir: görev → telsiz → uyarı; biri yoksa öbürü yukarı çıkar, hiçbiri üst üste binmez
		const FString Gorev = O->KvGorev();
		float Oy = (bVinc ? 40.f : bDar ? 300.f : O->bKvDrone ? 40.f : 190.f) * S;   // tablette harita ortaya yakın: kartlar (drone sırasında da) onun altından başlar; drone ve vinçte üstte yön oku yok
		const FLinearColor Koyu(0.02f, 0.03f, 0.05f, 0.8f), Yok(0.f, 0.f, 0.f, 0.f);
		auto Uyari = [&](float Oy) -> float
		{
			if (O->KvToastT > 0.f && !O->KvToast.IsEmpty())
			{
				const float Ta = FMath::Clamp(O->KvToastT * 3.f, 0.f, 1.f);
				FLinearColor Tc = O->KvToastRenk; Tc.A = Ta;
				Oy = Kart(O->KvToast, Oy, FLinearColor(0.f, 0.f, 0.f, 0.78f * Ta), Yok, Tc, 0.65f);
			}
			return Oy;
		};
		auto Kartlar = [&]() -> float
		{
			float Yk = Oy;
			if (!Gorev.IsEmpty() && O->Mola == 0) Yk = Kart(Gorev, Yk, Koyu, FLinearColor::FromSRGBColor(FColor(242, 182, 50)), Beyaz, 0.6f);
			if (O->AltyaziT > 0.f && !O->Altyazi.IsEmpty() && O->Mola == 0) Yk = Kart(O->T(TEXT("TELSİZ · "), TEXT("RADIO · ")) + O->Altyazi, Yk, Koyu, FLinearColor(1.f, 0.7f, 0.1f), Beyaz, 0.6f);
			return O->bKvIndir ? Yk : Uyari(Yk);
		};
		// kartlar EL düğmesinin sütununa giriyorsa onun üstünde biter: uzun uyarı en büyük yazıda tablette EL'e değiyordu
		const FBox2D ElR = ATurOyun::DokunR(4, W, Hh); const bool bElUst = O->bDokunmatik && !O->bKvDrone && (W + OrtaGen()) * 0.5f > ElR.Min.X - 12.f * S;
		{ const float Oy0 = Oy; float Son1 = Oy0; Sigdir(bElUst ? (float)ElR.Min.Y - 6.f * S : Hh, [&]() { return Son1 = Kartlar(); }); Oy = Son1; }
		if (O->KvSpanzetDugme()) Eylem(O, 100, O->T(TEXT("SPANZET BAĞLA"), TEXT("STRAP DOWN")), W, Hh);
		if (const int32 Ai = O->KvAcilDugme(); Ai >= 0) Eylem(O, 120, O->KvAcilYazi(Ai), W, Hh);
		if (const int32 Di = O->KvDenemeDugme(); Di >= 0) Eylem(O, 123, O->KvDenemeYazi(Di), W, Hh);
		if (!O->KvZor.IsEmpty() && !O->bKvDrone) Eylem(O, 123, O->KvZor, W, Hh);
		if (O->KvTeslimDugme()) Eylem(O, 101, O->T(TEXT("TESLİM ET"), TEXT("DELIVER")), W, Hh);
		if (O->bKvIndir)
		{
			// Klasik MT.ov: başlık ve yüzde, ne yapılacağı, rüzgâr (12 m/s üstü kırmızı); OPERATÖRE BIRAK (Klasik #mtAtla)
			const float Bw = OrtaGen() * 1.1f, Bx = (W - Bw) * 0.5f, h = Yuk(0.6f), En = Bw - 40.f * S;
			const TArray<FString> St = Sar(O->bKvMontaj ? O->T(TEXT("Vinç segmenti kaldırıyor. GAZ'a basılı tut, rüzgâr 12 m/s üstüne çıkarsa bırak."), TEXT("The crane is lifting the section. Hold GAS, let go if the wind goes above 12 m/s.")) : O->T(TEXT("Vinç yükü dorseden alıp istif sahasına indiriyor. GAZ'a basılı tut, rüzgâr 12 m/s üstüne çıkarsa bırak."), TEXT("The crane is lifting the load off the trailer onto the laydown area. Hold GAS, let go if the wind goes above 12 m/s.")), En, 0.6f);
			const int32 Yz = FMath::RoundToInt(O->KvIndirP * 100.f); const bool bSert = O->KvRuz > 12.f;
			const float Bh = Yuk(0.8f, true) + h * (St.Num() + (O->bKvIndirDur ? 2.f : 1.f)) + 30.f * S;
			DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.85f), Bx, Oy, Bw, Bh);
			DrawRect(FLinearColor(1.f, 0.72f, 0.1f), Bx, Oy, Bw * O->KvIndirP, 8.f * S);
			float Yk = Oy + 14.f * S;
			Y((O->bKvMontaj ? O->T(TEXT("MONTAJ"), TEXT("ASSEMBLY")) : O->T(TEXT("VİNÇLE İNDİRME"), TEXT("CRANE OFFLOAD"))) + (O->bTr ? FString::Printf(TEXT(" · %%%d"), Yz) : FString::Printf(TEXT(" · %d%%"), Yz)), W * 0.5f, Yk, 0.8f, Beyaz, true, true, En); Yk += Yuk(0.8f, true);
			for (const FString& Q : St) { Y(Q, W * 0.5f, Yk, 0.6f, FLinearColor(0.85f, 0.89f, 0.93f), true, false); Yk += h; }
			FString Rz = FString::Printf(TEXT("%.1f m/s"), O->KvRuz); if (O->bTr) Rz.ReplaceInline(TEXT("."), TEXT(","));
			Y(O->T(TEXT("Rüzgâr "), TEXT("Wind ")) + Rz, W * 0.5f, Yk, 0.6f, bSert ? FLinearColor(1.f, 0.5f, 0.45f) : FLinearColor(0.5f, 0.95f, 0.55f), true, false); Yk += h;
			if (O->bKvIndirDur) Y(O->T(TEXT("Rüzgâr sert! Kaldırma durdu, bekle."), TEXT("Gusts too strong! Lift stopped, wait.")), W * 0.5f, Yk, 0.6f, FLinearColor(1.f, 0.5f, 0.45f), true, false, En);
			Oy += Bh + 10.f * S;
			if (!O->bKvIndirOto && O->KvIndirSonT < 0.f) { const FString Ob = O->T(TEXT("OPERATÖRE BIRAK"), TEXT("LEAVE IT TO THE OPERATOR")); const float Dh = DugY(84.f, 0.8f); D(O, 103, 40.f * S, Hh - FDireksiyon::AltBosluk(Hh, W, 40.f) - Dh, FMath::Max(440.f * S, Gn(Ob, 0.8f, true) + 60.f * S), Dh, Ob, false, 0.8f); }
		}
		if (O->bKvIndir) Oy = Uyari(Oy);
		// Klasik drone işaretleri (TEX.marker: turuncu ışıltı, beyaz halka ve artı; derinlik sınaması yok, hep önde). Taranınca TEX.soft
		// ışıltısı: temiz yeşil #46ff7a, hasarlı kırmızı #ff3b2f, 1,3 m. Boyut dünyada sabit (0,95 m), ekranda uzaklıkla küçülür.
		if (O->bKvDrone && GetOwningPlayerController())
		{
			APlayerController* Pc = GetOwningPlayerController();
			const FVector Sg = Pc->PlayerCameraManager ? FRotationMatrix(Pc->PlayerCameraManager->GetCameraRotation()).GetScaledAxis(EAxis::Y) : FVector::RightVector;
			O->KvIsaretCiz.Init(FVector2D(-1.f, -1.f), O->KvIsaret.Num());
			for (const FKvIsaret& M : O->KvIsaret)
			{
				FVector2D A, B;
				const float Ol = M.bTarandi ? 1.3f : O->KvIsaretOl;
				if (!Pc->ProjectWorldLocationToScreen(M.P, A, true) || !Pc->ProjectWorldLocationToScreen(M.P + Sg * Ol * 50.f, B, true)) continue;
				const float Rr = FMath::Max((B - A).Size(), 6.f * S);
				A.X -= GuvSol;   // tuval çentik payı kadar kayık: yer tam ekrana göre bulundu
				O->KvIsaretCiz[UE_PTRDIFF_TO_INT32(&M - O->KvIsaret.GetData())] = A;
				auto Daire = [&](float K, FLinearColor C)   // yarı saydam (K2_DrawPolygon saydamlığı yok sayar)
				{
					FCanvasNGonItem It(A, FVector2D(Rr * K, Rr * K), 28, GWhiteTexture, C);
					Canvas->DrawItem(It);
				};
				if (M.bTarandi)
				{
					const FLinearColor Ct = M.bKotu ? FLinearColor::FromSRGBColor(FColor(0xff, 0x3b, 0x2f)) : FLinearColor::FromSRGBColor(FColor(0x46, 0xff, 0x7a));
					for (int32 q = 0; q < 5; ++q) { FLinearColor C = Ct; C.A = 0.14f + q * 0.1f; Daire(1.f - q * 0.18f, C); }   // Klasik TEX.soft: merkeze doğru koyulaşan ışıltı
					Daire(0.14f, FLinearColor(1.f, 1.f, 1.f, 0.7f));
					continue;
				}
				// Klasik TEX.marker: merkez (255,220,120) → %35'te (255,190,60,.9) → %50'de (255,170,40,.35) → kenarda saydam
				Daire(1.f, FLinearColor(1.f, 0.67f, 0.16f, 0.1f));
				Daire(0.75f, FLinearColor(1.f, 0.67f, 0.16f, 0.18f));
				Daire(0.5f, FLinearColor(1.f, 0.7f, 0.2f, 0.35f));
				Daire(0.383f, FLinearColor::White);                          // Klasik halka: yarıçap 22/64, kalınlık 5/64
				Daire(0.305f, FLinearColor(1.f, 0.78f, 0.3f, 0.95f));
				const float Ar = Rr * 0.25f, Kl = FMath::Max(1.5f, Rr * 0.078f);
				DrawLine(A.X - Ar, A.Y, A.X + Ar, A.Y, FLinearColor::White, Kl); DrawLine(A.X, A.Y - Ar, A.X, A.Y + Ar, FLinearColor::White, Kl);
			}
		}
		// Klasik hitMark: çarpan aracın 3,6 m üstünde kırmızı daire + beyaz "!" (ekran boyunda sabit, 12 rad/sn yanıp söner)
		if (Canvas && GetOwningPlayerController() && GetOwningPlayerController()->PlayerCameraManager)
		{
			const FVector Cam = GetOwningPlayerController()->PlayerCameraManager->GetCameraLocation();
			const FVector CamF = GetOwningPlayerController()->PlayerCameraManager->GetCameraRotation().Vector();
			const float Al = FMath::Sin(GetWorld()->GetTimeSeconds() * 12.f) > 0.f ? 1.f : 0.35f;
			const float Rr = Hh * 0.035f;
			for (const FTurSurucu& Tf : O->Trafikler)
			{
				if (!Tf.bKaza || Tf.KazaT <= 0.f || !Tf.A || Tf.A->IsHidden()) continue;
				const FVector Wp = Tf.A->GetActorLocation() + FVector(0, 0, 360.f);
				if (FVector::DotProduct(Wp - Cam, CamF) <= 0.f) continue;
				const FVector Ep = Izdusum(Wp);
				Canvas->K2_DrawPolygon(nullptr, FVector2D(Ep.X, Ep.Y), FVector2D(Rr, Rr), 24, FLinearColor(1.f, 1.f, 1.f, Al));
				Canvas->K2_DrawPolygon(nullptr, FVector2D(Ep.X, Ep.Y), FVector2D(Rr * 0.86f, Rr * 0.86f), 24, FLinearColor(0.88f, 0.15f, 0.17f, Al));
				UFont* Fn = GEngine->GetLargeFont(); float Tw = 0.f, Th = 0.f; GetTextSize(TEXT("!"), Tw, Th, Fn, 1.f);
				const float Sc = Rr * 1.3f / FMath::Max(Th, 1.f);
				DrawText(TEXT("!"), FLinearColor(1.f, 1.f, 1.f, Al), Ep.X - Tw * Sc * 0.5f, Ep.Y - Th * Sc * 0.5f, Fn, Sc);
			}
		}
		const float A = FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(O->Ben.Yaw, FMath::RadiansToDegrees(FMath::Atan2(Dd.Y, Dd.X))));
		const FVector2D C(W * 0.5f, 120.f * S), U(FMath::Sin(A), -FMath::Cos(A)), Pp(-U.Y, U.X);
		const FVector2D Uc = C + U * 50.f * S, L = C - U * 25.f * S + Pp * 30.f * S, Rr = C - U * 25.f * S - Pp * 30.f * S;
		if (!O->bKvDrone && !O->bKvIndir) { DrawLine(Uc.X, Uc.Y, L.X, L.Y, Kirmizi, 7.f * S); DrawLine(Uc.X, Uc.Y, Rr.X, Rr.Y, Kirmizi, 7.f * S); DrawLine(L.X, L.Y, Rr.X, Rr.Y, Kirmizi, 7.f * S); }   // drone sırasında yön oku yok
	}
	else if (O->Mod >= 1)
	{
		const int32 N = ParkurUzun(O->Parkur);
		if (O->Mod == 2)
		{
			const float Kalan = FMath::Max(0.f, O->Limit - O->Sure);
			const bool bAz = Kalan < 10.f && FMath::Fmod(GetWorld()->GetTimeSeconds(), 0.5f) < 0.25f;
			Sy = YZ(FString::Printf(TEXT("%d:%02d"), (int32)Kalan / 60, (int32)Kalan % 60), Sx, Sy, 1.5f, bAz ? GUyariYazi : Beyaz);
			Sy = YZ(O->T(TEXT("Kalan süre"), TEXT("Time left")), Sx, Sy, 1.f, Sari, false, true, SGen);
		}
		else
		{
			Sy = YZ(FString::Printf(TEXT("%d:%02d"), (int32)O->Sure / 60, (int32)O->Sure % 60), Sx, Sy, 1.5f, Beyaz);
			Sy = YZ(FString::Printf(TEXT("%s %d/4"), *O->T(TEXT("Sıra"), TEXT("Pos")), O->Sira()), Sx, Sy, 1.f, Sari);
		}
		YZ(FString::Printf(TEXT("%s %d/%d · %s"), *O->T(TEXT("Kontrol"), TEXT("Checkpoint")), FMath::Min(O->Kn, N - 1), N - 1, GCapaAd[GParkur[O->Parkur][FMath::Min(O->Kn, N - 1)]]), Sx, Sy, 0.8f, Beyaz, false, false, SGen);
		// yön oku: sıradaki kontrol noktasına
		const FVector2D Dd = O->KontrolNoktasi(O->Kn) - O->Ben.P;
		const float A = FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(O->Ben.Yaw, FMath::RadiansToDegrees(FMath::Atan2(Dd.Y, Dd.X))));
		const FVector2D C(W * 0.5f, 120.f * S), U(FMath::Sin(A), -FMath::Cos(A)), Pp(-U.Y, U.X);
		const FVector2D Uc = C + U * 50.f * S, L = C - U * 25.f * S + Pp * 30.f * S, Rr = C - U * 25.f * S - Pp * 30.f * S;
		DrawLine(Uc.X, Uc.Y, L.X, L.Y, Kirmizi, 7.f * S); DrawLine(Uc.X, Uc.Y, Rr.X, Rr.Y, Kirmizi, 7.f * S); DrawLine(L.X, L.Y, Rr.X, Rr.Y, Kirmizi, 7.f * S);
		YZ(FString::Printf(TEXT("%d m"), FMath::RoundToInt(Dd.Size())), W * 0.5f, 184.f * S, 0.7f, Beyaz, true, false);
		if (O->GeriSay > 0.f) YZ(FString::Printf(TEXT("%d"), FMath::CeilToInt(O->GeriSay)), W * 0.5f, Hh * 0.35f, 4.f, Sari, true);
	}
	else
	{
		YZ(FString::Printf(TEXT("%s %d/%d"), *O->T(TEXT("Gezilen"), TEXT("Visited")), O->GorulenSimge.Num(), O->H->Simgeler.Num()), Sx, Sy, 0.9f, Beyaz);
		if (O->SimgeT > 0.f && O->SonSimge >= 0)
		{
			const auto& Sm = O->H->Simgeler[O->SonSimge];
			const float A = FMath::Clamp(O->SimgeT, 0.f, 1.f);
			const float Bw = OrtaGen(), Lh = Yuk(1.1f, true), Bh = Lh + 32.f * S, Bx = (W - Bw) * 0.5f; const FString& Ad = O->bTr ? Sm.Tr : Sm.En;
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.88f * A), Bx, 40.f * S, Bw, Bh);
			DrawRect(FLinearColor(0.85f, 0.12f, 0.1f, A), Bx, 36.f * S + Bh, Bw, 4.f * S);
			const float K = FMath::Min(1.f, (Bw - 40.f * S) / FMath::Max(1.f, Gn(Ad, 1.1f, true)));
			DrawText(Ad, FLinearColor(0.02f, 0.04f, 0.1f, A), W * 0.5f - Gn(Ad, 1.1f, true) * K * 0.5f, 54.f * S + Lh * (1.f - K) * 0.5f, GEngine->GetLargeFont(), Boy(1.1f) * TB * S * K);
		}
		if (O->Sonuc == 3 && O->SimgeT > 0.f) Y(O->T(TEXT("Polisi atlattın!"), TEXT("You lost the police!")), W * 0.5f, 190.f * S, 1.2f, Sari, true);
	}
	// radyo: şarkı değişince altta kısa yazı. Sürüşte bütün düğmelerden sonra çizilir ki onlardan kaçabilsin; panel açıkken panelin altında kalır
	auto RadyoSeridi = [&]()
	{
		if (O->RadyoYazi <= 0.f || O->RadyoI < 0) return;
		const FString Rt = O->bRadyo ? FString::Printf(TEXT("Mr. Anduv! FM  ·  %s"), GRadyo[O->RadyoI][1]) : O->T(TEXT("Radyo kapalı"), TEXT("Radio off"));
		const float Ra = FMath::Clamp(O->RadyoYazi, 0.f, 1.f), Rh = Yuk(0.7f), Alt = Hh - FDireksiyon::AltBosluk(Hh, W, 14.f);
		// alttaki boş yer: soldaki düğmelerin (direksiyonun yanındaki ŞERİT/SABİT/LİMİT ya da oklar) sağı ile FREN'in solu arası
		float Bl = 0.f, Br = W;
		if (O->bDokunmatik && !bDar)
		{
			Br = ATurOyun::DokunR(2, W, Hh).Min.X - 12.f * S; if (!O->KvTekerVar()) Bl = ATurOyun::DokunR(1, W, Hh).Max.X + 12.f * S;
			for (const FBox2D& Q : O->DugmeR) if (Q.Max.X < W * 0.5f && Q.Max.Y > Alt - Rh * 2.f - 16.f * S) Bl = FMath::Max(Bl, (float)Q.Max.X + 12.f * S);
		}
		// tablette hızın altında, sağa yaslı; dar telefonda boş yere sığmazsa: iki satır
		TArray<FString> Rs; if (bDar || Gn(Rt, 0.7f) + 48.f * S > 2.f * FMath::Min(W * 0.5f - Bl, Br - W * 0.5f)) { FString Ra1, Ra2; if (Rt.Split(TEXT("·"), &Ra1, &Ra2)) { Rs.Add(Ra1.TrimStartAndEnd()); Rs.Add(Ra2.TrimStartAndEnd()); } } if (!Rs.Num()) Rs.Add(Rt);
		float Rg = 0.f; for (const FString& Q : Rs) Rg = FMath::Max(Rg, Gn(Q, 0.7f)); Rg = FMath::Min(Rg + 48.f * S, bDar ? W * 0.27f : Br - Bl);
		const float Ry0 = Rh * Rs.Num() + 16.f * S, Rx = bDar ? W - 30.f * S - Rg * 0.5f : FMath::Clamp(W * 0.5f, Bl + Rg * 0.5f, Br - Rg * 0.5f); float Ry = bDar ? Hh * 0.49f : Alt - Ry0;
		auto Kutu = [&]() { return FBox2D(FVector2D(Rx - Rg * 0.5f, Ry), FVector2D(Rx + Rg * 0.5f, Ry + Ry0)); };
		// şerit bir düğmeye (vinçte OPERATÖRE BIRAK, SPANZET BAĞLA, TESLİM ET) değiyorsa onun üstüne çıkar
		for (int32 Tr = 0; Tr < 3; ++Tr) for (const FBox2D& Q : O->DugmeR) if (Q.Intersect(Kutu())) Ry = Q.Min.Y - Ry0 - 12.f * S;
		if (O->bOto) for (const FBox2D& Q : O->DugmeR) if (Q.Intersect(Kutu())) UE_LOG(LogTemp, Warning, TEXT("YAZI SORUN: radyo seridi dugmeye biniyor"));
		if (O->bOto && O->bDokunmatik) for (int32 k = 0; k < 5; ++k) if (!(k < 2 && O->KvTekerVar()) && ATurOyun::DokunR(k, W, Hh).Intersect(Kutu())) UE_LOG(LogTemp, Warning, TEXT("YAZI SORUN: radyo seridi surus dugmesine biniyor (%d)"), k);
		DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.78f * Ra), Rx - Rg * 0.5f, Ry, Rg, Ry0);
		for (const FString& Q : Rs) { Y(Q, Rx, Ry + 8.f * S, 0.7f, FLinearColor(0.98f, 0.86f, 0.5f, Ra), true, false, Rg - 24.f * S); Ry += Rh; }
	};
	const bool bPanel = O->Mola > 0 || O->bKvEtF || O->bKvBelge;
	if (bPanel) RadyoSeridi();
	if (O->Aranma > 0.f && FMath::Fmod(GetWorld()->GetTimeSeconds(), 0.6f) < 0.4f)
		YZ(O->T(TEXT("POLİS PEŞİNDE"), TEXT("POLICE PURSUIT")), W * 0.5f, Hh * 0.22f, 1.4f, FLinearColor(0.3f, 0.5f, 1.f), true);
	if (O->Mola > 0 || O->bKvBelge) bAcik = bAcikT;
	if (O->Mola == 1) { MolaPaneli(O, W, Hh); return; }
	if (O->Mola == 4) { KisaPaneli(O, W, Hh); return; }
	if (O->Mola == 2) { AyarPaneli(O, W, Hh); return; }
	if (O->Mola == 3) { YardimPaneli(O, W, Hh); return; }
	if (O->bKvEtF) return;   // deneme kareleri
	if (O->bKvBelge && O->bKvEtutP) { EtutPaneli(O, W, Hh); return; }
	if (O->bKvBelge) { BelgePaneli(O, W, Hh); return; }
	if (O->bKervan && !O->bKvDrone && !O->bKvIndir)
	{
		// sürüş destekleri (Klasik #adas): sol altta, yön oklarının üstünde üç düğme; nokta yeşil açık, sarı bekliyor, gri kapalı
		FString Se[3]; FBox2D Dr[3]; DestekYer(O, W, Hh, Se, Dr); const bool bAc[3] = { O->bKvSerit, FMath::RoundToInt(O->KvSabit * 3.6f) > 0, O->bKvLimitle };
		for (int32 k = 0; k < 3; ++k)
		{
			const float X = Dr[k].Min.X, Yy = Dr[k].Min.Y, Dw = Dr[k].Max.X - X, Dh = Dr[k].Max.Y - Yy, Cy = Yy + Dh * 0.5f;
			const FLinearColor Yes = FLinearColor::FromSRGBColor(FColor(143, 240, 164)), Sr = FLinearColor::FromSRGBColor(FColor(255, 207, 107));
			const FLinearColor Rn = !bAc[k] ? FLinearColor(0.35f, 0.4f, 0.38f) : (k == 0 && O->bKvSeritBekle) ? Sr : Yes;
			DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.75f), X, Yy, Dw, Dh);
			if (bAc[k]) DrawRect(Rn, X, Yy, 8.f * S, Dh);
			FCanvasNGonItem It(FVector2D(X + 34.f * S, Cy), FVector2D(12.f * S, 12.f * S), 20, GWhiteTexture, Rn); Canvas->DrawItem(It);
			Y(Se[k], X + 60.f * S, Cy - Yuk(0.7f, true) * 0.5f, 0.7f, Beyaz, false, true, Dw - 70.f * S);
			O->DugmeR.Add(FBox2D(FVector2D(X, Yy - 8.f * S), FVector2D(X + Dw, Yy + Dh + 8.f * S))); O->DugmeId.Add(110 + k);   // aradaki boşluk da düğmenin: telefonda 44 nokta
		}
	}
	if (O->bKervan && !O->bKvDrone && !O->bKvIndir)
	{
		// korna ve dörtlü (Klasik #bHorn, #bHaz): dokunmatikte FM ve II'nin altında, masaüstünde haritanın altında (tuşu yanında)
		const float Bu = (O->bDokunmatik ? 128.f : 76.f) * S, Ar = (O->bDokunmatik ? 14.f : 20.f) * S, Us = (O->bDokunmatik ? 172.f : 344.f) * S, Kn = (O->bDokunmatik ? 28.f : 30.f) * S;
		for (int32 k = 0; k < 2; ++k)
		{
			const float Xk = W - Kn - Bu * (2 - k) - Ar * (1 - k), Cx = Xk + Bu * 0.5f, Cy = Us + Bu * 0.5f, U = Bu / 54.f;   // U: Klasik 54 px'lik düğmenin pikseli
			const bool bAc = k == 1 && O->bKvDortlu;
			DrawRect(bAc ? FLinearColor(0.35f, 0.014f, 0.007f, 0.88f) : FLinearColor(0.02f, 0.03f, 0.05f, 0.75f), Xk, Us, Bu, Bu);
			auto Uc = [&](FVector2D A, FVector2D B, FVector2D C, const FLinearColor& Rn) { FCanvasTriangleItem T(A, B, C, GWhiteTexture); T.SetColor(Rn); T.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(T); };
			if (k == 0)
			{
				// boru: ağızlık + huni + iki ses çizgisi
				DrawRect(Beyaz, Cx - 12.f * U, Cy - 3.5f * U, 6.f * U, 7.f * U);
				Uc(FVector2D(Cx - 7.f * U, Cy - 3.5f * U), FVector2D(Cx + 4.f * U, Cy - 10.f * U), FVector2D(Cx + 4.f * U, Cy + 10.f * U), Beyaz);
				Uc(FVector2D(Cx - 7.f * U, Cy - 3.5f * U), FVector2D(Cx + 4.f * U, Cy + 10.f * U), FVector2D(Cx - 7.f * U, Cy + 3.5f * U), Beyaz);
				for (int32 i = 0; i < 2; ++i) { const float Hx = Cx + (8.f + i * 4.f) * U, Hy = (4.f + i * 3.5f) * U; DrawLine(Hx, Cy - Hy, Hx + 2.f * U, Cy, Beyaz, 2.f * U); DrawLine(Hx + 2.f * U, Cy, Hx, Cy + Hy, Beyaz, 2.f * U); }
			}
			else
			{
				const FLinearColor Rk = bAc ? Beyaz : FLinearColor::FromSRGBColor(FColor(255, 92, 74));
				const FVector2D N[3] = { FVector2D(Cx, Cy - 13.f * U), FVector2D(Cx + 14.f * U, Cy + 10.f * U), FVector2D(Cx - 14.f * U, Cy + 10.f * U) }, Mr((N[0] + N[1] + N[2]) / 3.f);
				for (float O2 : { 0.f, 0.52f }) for (int32 i = 0; i < 3; ++i) { const FVector2D A = FMath::Lerp(N[i], Mr, O2), B = FMath::Lerp(N[(i + 1) % 3], Mr, O2); DrawLine(A.X, A.Y, B.X, B.Y, Rk, 2.6f * U); }
			}
			if (!O->bDokunmatik) YZ(k ? TEXT("Z") : TEXT("H"), Cx, Us + Bu + 4.f * S, 0.7f, Beyaz, true, true);
			O->DugmeR.Add(FBox2D(FVector2D(Xk, Us), FVector2D(Xk + Bu, Us + Bu))); O->DugmeId.Add(113 + k);
		}
	}
	if (!O->bDokunmatik)
	{
		// mola düğmesi her zaman görünür (G128); masaüstünde fareyle de basılır (Esc / P / oyun kolu Start aynı molayı açar)
		// haritanın köşesine binmesin: altında, korna ve dörtlünün solunda; vinçte harita yok, eski yerinde (sağ üst) kalır
		const float Mb = 76.f * S, Mx0 = W - 30.f * S - Mb * 3.f - 40.f * S, My0 = 344.f * S;
		const FBox2D B = bVinc ? ATurOyun::DokunR(5, W, Hh) : FBox2D(FVector2D(Mx0, My0), FVector2D(Mx0 + Mb, My0 + Mb));
		DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.75f), B.Min.X, B.Min.Y, B.Max.X - B.Min.X, B.Max.Y - B.Min.Y);
		const float Cx = (B.Min.X + B.Max.X) * 0.5f, Cy = (B.Min.Y + B.Max.Y) * 0.5f, Ch = (B.Max.Y - B.Min.Y) * 0.4f;
		DrawRect(Beyaz, Cx - Ch * 0.42f, Cy - Ch * 0.5f, Ch * 0.26f, Ch); DrawRect(Beyaz, Cx + Ch * 0.16f, Cy - Ch * 0.5f, Ch * 0.26f, Ch);
		if (!bVinc) YZ(TEXT("Esc"), Cx, B.Max.Y + 4.f * S, 0.7f, Beyaz, true, true);
		O->DugmeR.Add(B); O->DugmeId.Add(85);
	}
	if (O->bDokunmatik)
	{
		const TCHAR* Et[7] = { TEXT("<"), TEXT(">"), TEXT("FREN"), TEXT("GAZ"), TEXT("EL"), TEXT("II"), TEXT("FM") };
		static const TCHAR* EtEn[7] = { TEXT("<"), TEXT(">"), TEXT("BRAKE"), TEXT("GAS"), TEXT("HAND"), TEXT("II"), TEXT("FM") };
		for (int32 k = 0; k < (O->bRadyoVar ? 7 : 6); ++k)
		{
			if (k < 2 && O->KvTekerVar()) { if (k == 0) DireksiyonCiz(O, Hh); continue; }
			if (O->bKvIndir && k < 5 && k != 3) continue;   // vinçte yalnız GAZ
			if (O->bKvDrone && k < 5) continue;   // Klasik showCtl(false): drone sırasında sürüş düğmeleri yok
			const FBox2D B = ATurOyun::DokunR(k, W, Hh);
			DrawRect(FLinearColor(0.02f, 0.03f, 0.05f, 0.8f), B.Min.X, B.Min.Y, B.Max.X - B.Min.X, B.Max.Y - B.Min.Y);
			if (k == 5)
			{
				// mola: iki dik çubuk (yazı değil; iOS emojiye çevirmesin)
				const float Cx = (B.Min.X + B.Max.X) * 0.5f, Cy = (B.Min.Y + B.Max.Y) * 0.5f, Ch = (B.Max.Y - B.Min.Y) * 0.4f;
				DrawRect(Beyaz, Cx - Ch * 0.42f, Cy - Ch * 0.5f, Ch * 0.26f, Ch); DrawRect(Beyaz, Cx + Ch * 0.16f, Cy - Ch * 0.5f, Ch * 0.26f, Ch);
				continue;
			}
			if (k < 2)
			{
				// yön düğmesi: harf yerine çizilmiş büyük ok
				const float Cx = (B.Min.X + B.Max.X) * 0.5f, Cy = (B.Min.Y + B.Max.Y) * 0.5f, Ro = 46.f * S, Yn = k ? 1.f : -1.f;
				DrawLine(Cx - Yn * Ro * 0.5f, Cy - Ro, Cx + Yn * Ro * 0.5f, Cy, Beyaz, 12.f * S); DrawLine(Cx + Yn * Ro * 0.5f, Cy, Cx - Yn * Ro * 0.5f, Cy + Ro, Beyaz, 12.f * S);
				continue;
			}
			Y(O->bTr ? Et[k] : EtEn[k], (B.Min.X + B.Max.X) * 0.5f, (B.Min.Y + B.Max.Y - Yuk(1.2f, true)) * 0.5f, 1.2f, Beyaz, true, true, B.Max.X - B.Min.X - 16.f * S);
		}
	}
	if (!bPanel) { RadyoSeridi(); KutuBak(O, W, Hh); }
}

void ATurHUD::KutuEkle(const FString& Ad, float X, float Yy, float W, float Hh, int32 Tur) { if (bKartDn && !bOlcum) Kutular.Add({ Ad, FBox2D(FVector2D(X, Yy), FVector2D(X + W, Yy + Hh)), Tur }); }

float ATurHUD::DokunBoy() const { return bDokun ? 44.3f * Canvas->ClipY / TelNokta(bDar) : 0.f; }

void ATurHUD::DokunBuyut(ATurOyun* O, float W, float Hh)
{
	// 44 noktadan küçük düğmenin dokunma alanı boş yana doğru büyür (görünen boy aynı): komşu düğmeyle aradaki boşluğun yarısını geçmez, alanlar binmez
	if (!O->bDokunmatik) return;
	const float N = DokunBoy();
	for (int32 e = 1; e >= 0; --e)   // önce yükseklik, sonra genişlik
	{
		const TArray<FBox2D> R = O->DugmeR; const double Son = e ? Hh : W;
		for (int32 i = 0; i < R.Num(); ++i)
		{
			if ((O->Mola == 2 || O->KvEtutAcikP()) && O->AyKesik.Contains(O->DugmeId[i])) continue;   // kayan listede yarısı örtülü düğme yalnız görünen kısmından basılır: başlığa ve alt çubuğa taşmaz
			const double Ek = N - (R[i].Max[e] - R[i].Min[e]); if (Ek <= 0.0) continue;
			double On = R[i].Min[e], Ar = Son - R[i].Max[e];
			for (int32 j = 0; j < R.Num(); ++j)
			{
				if (j == i || R[j].Max[1 - e] <= R[i].Min[1 - e] || R[j].Min[1 - e] >= R[i].Max[1 - e]) continue;
				if (R[j].Max[e] <= R[i].Min[e] + 0.5) On = FMath::Min(On, (R[i].Min[e] - R[j].Max[e]) * 0.5); else if (R[j].Min[e] >= R[i].Max[e] - 0.5) Ar = FMath::Min(Ar, (R[j].Min[e] - R[i].Max[e]) * 0.5);
			}
			On = FMath::Max(On, 0.0); Ar = FMath::Max(Ar, 0.0);
			const double A = FMath::Min(On, FMath::Max(Ek * 0.5, Ek - Ar)); O->DugmeR[i].Min[e] -= A; O->DugmeR[i].Max[e] += FMath::Min(Ar, Ek - A);
		}
	}
}

void ATurHUD::BoyBak(ATurOyun* O, float W, float Hh)
{
	// deneme: menülerde de sürüşte de her dokunma alanı en küçük telefonda (375 nokta) en az 44 nokta
	if (!O->bOto || !O->bDokunmatik) return;
	for (int32 i = 0; i < O->DugmeR.Num(); ++i) if (O->DugmeR[i].Min.X < -0.5 || O->DugmeR[i].Max.X > W + 0.5) UE_LOG(LogTemp, Warning, TEXT("YAZI SORUN: dugme %d guvenli alanin disinda"), O->DugmeId[i]);
	if (O->Mola == 2 && !O->bAySoru) for (int32 i = 0; i < O->DugmeR.Num(); ++i) if (const int32 Id = O->DugmeId[i]; Id != 91 && Id != 401 && Id != 402 && (O->DugmeR[i].Min.Y < O->AyUst - 0.5f || O->DugmeR[i].Max.Y > O->AyAlt + 0.5f)) { ++O->AyTasan; UE_LOG(LogTemp, Warning, TEXT("YAZI SORUN: ayar dugmesi %d listeden tasiyor"), Id); }
	static TMap<int32, float> EnK;   // her ekranın (faz, mola) en küçüğü
	for (int32 i = 0; i < O->DugmeR.Num(); ++i)
	{
		if ((O->Mola == 2 || O->KvEtutAcikP()) && O->AyKesik.Contains(O->DugmeId[i])) continue;
		const FVector2D Bo = O->DugmeR[i].GetSize() * TelNokta(bDar) / Hh; float& K = EnK.FindOrAdd((int32)O->Faz * 100 + O->Mola, 1e9f);
		if (const float Kb = FMath::Min(Bo.X, Bo.Y); Kb < K - 0.05f) { K = Kb; UE_LOG(LogTemp, Warning, TEXT("BOYBAK faz %d mola %d: en kucuk dugme %d, %.1fx%.1f nokta"), (int32)O->Faz, O->Mola, O->DugmeId[i], Bo.X, Bo.Y); }
	}
	for (int32 i = 0; i < O->DugmeR.Num(); ++i) if (!(O->Mola == 2 || O->KvEtutAcikP()) || !O->AyKesik.Contains(O->DugmeId[i])) if (const FVector2D Bo = O->DugmeR[i].GetSize() * TelNokta(bDar) / Hh; FMath::Min(Bo.X, Bo.Y) < 44.f) { const FString An = FString::Printf(TEXT("%.0fx%.0f dugme %d"), W, Hh, O->DugmeId[i]); if (!Denetlenen.Contains(An)) { Denetlenen.Add(An); UE_LOG(LogTemp, Warning, TEXT("YAZI SORUN dokunma alani kucuk: %s, %.0fx%.0f nokta"), *An, Bo.X, Bo.Y); } }
	if (bKartDn) for (int32 k = 0; k < 7; ++k) if (const FVector2D Bo = ATurOyun::DokunR(k, W, Hh).GetSize() * TelNokta(bDar) / Hh; FMath::Min(Bo.X, Bo.Y) < 44.f) { const FString An = FString::Printf(TEXT("%.0fx%.0f dokunma %d"), W, Hh, k); if (!Denetlenen.Contains(An)) { Denetlenen.Add(An); UE_LOG(LogTemp, Warning, TEXT("YAZI SORUN dokunma alani kucuk: %s, %.0fx%.0f nokta"), *An, Bo.X, Bo.Y); } }
}

void ATurHUD::KutuBak(ATurOyun* O, float W, float Hh)
{
	// deneme: sürüş ekranında birbirine binen her şey günlüğe düşer (bitişik iki yazı sayılmaz)
	if (!bKartDn) return;
	for (int32 i = 0; i < O->DugmeR.Num(); ++i) Kutular.Add({ FString::Printf(TEXT("dugme %d"), O->DugmeId[i]), O->DugmeR[i], 2 });
	if (O->bDokunmatik) for (int32 k = 0; k < (O->bRadyoVar ? 7 : 6); ++k) if (k >= 5 || (!O->bKvDrone && (!O->bKvIndir || k == 3))) { if (k < 2 && O->KvTekerVar()) { if (!k) Kutular.Add({ TEXT("direksiyon"), FDireksiyon::R(Hh, W), 2 }); } else Kutular.Add({ FString::Printf(TEXT("dokunma %d"), k), ATurOyun::DokunR(k, W, Hh), 2 }); }
	for (int32 i = 0; i < Kutular.Num(); ++i) for (int32 j = i + 1; j < Kutular.Num(); ++j)
	{
		const FKutu& A = Kutular[i], &B = Kutular[j]; if (A.Tur == 0 && B.Tur == 0) continue;
		const float Ex = FMath::Min(A.R.Max.X, B.R.Max.X) - FMath::Max(A.R.Min.X, B.R.Min.X), Ey = FMath::Min(A.R.Max.Y, B.R.Max.Y) - FMath::Max(A.R.Min.Y, B.R.Min.Y);
		if (Ex < 1.5f || Ey < 1.5f) continue;
		const FString An = FString::Printf(TEXT("%.0fx%.0f yazi %d %s %s: '%s' ile '%s'"), W, Hh, O->YaziB, O->bTr ? TEXT("tr") : TEXT("en"), O->bKvDrone ? TEXT("drone") : O->KvTekerVar() ? TEXT("direksiyon") : TEXT("ok"), *A.Ad, *B.Ad);
		const FString Tam = An + O->KvZor; if (!Denetlenen.Contains(Tam)) { Denetlenen.Add(Tam); UE_LOG(LogTemp, Warning, TEXT("YAZI SORUN cakisma: %s %.0fx%.0f px | %s"), *An, Ex, Ey, *O->KvZor); }
	}
}

#include "TurKervan.inl"
