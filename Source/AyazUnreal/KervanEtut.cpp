// Kervan Yolu: güzergâh etüdü (Klasik js/etut.js). Kanat, kule ve nasel seferinde pilot aracın bulduğu engeller evrak ekranında renk koduyla
// listelenir; işaretliler yükten önce düzenlenir (payı navlundan düşer, yol o bölgede hazır kalır). Düzenlenmeyen sarı engel yüke zarar verir,
// turuncu engelde durulur ve acil ekip çağrılır. Hiçbir engel katı değildir: tır asla kilitlenmez (Emre, 6 Aralık 2026).
#include "Tur.h"
#include "AyazGame.h"
#include "KervanSefer.h"
#include "KervanVeri.h"
#include "CanvasItem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

extern void LevhaYazisi(UTextRenderComponent* Tx);

namespace
{
	constexpr float GAdim = 2.2f, GKayma = 0.4f;   // Klasik rota adımı (m); Modern'in yol kenarı 4,6 m, Klasik'in 4,2 m
	constexpr double GPay = 0.1, GAcil = 0.3;      // Klasik PAY, ACIL
	enum ETip { Dal, Levha, Tel, Bom, Durak, Dolgu, Toprak, Genis, Og, Tarama, Yanal, Elektrik, TipSay };
	struct FTip { const char* Ad; bool bTuruncu; int32 Tl; float Hasar; const TCHAR* E[2]; const TCHAR* A[2]; const TCHAR* Carp[2]; };
	const FTip GTip[TipSay] = {
		{ "dal", false, 4000, 4, { TEXT("Ağaç dalı yola sarkıyor"), TEXT("Tree branch over the road") }, { TEXT("dal budama"), TEXT("trim branch") }, { TEXT("Yük sarkan dala sürttü! Etütte budanmalıydı."), TEXT("The load scraped an overhanging branch! It should have been trimmed.") } },
		{ "levha", false, 3000, 3, { TEXT("Viraj içinde trafik levhası"), TEXT("Traffic sign inside the bend") }, { TEXT("levhayı geri al"), TEXT("move the sign back") }, { TEXT("Yük viraj içindeki levhayı devirdi!"), TEXT("The load knocked down the sign in the bend!") } },
		{ "tel", false, 6000, 6, { TEXT("Alçak telefon kablosu"), TEXT("Low telephone cable") }, { TEXT("kabloyu yükselt"), TEXT("raise the cable") }, { TEXT("Yük alçak telefon kablosuna takıldı!"), TEXT("The load snagged a low telephone cable!") } },
		{ "bom", false, 5000, 5, { TEXT("Tümsek: dorse bomu zemine sürtebilir"), TEXT("Crest: the trailer boom may scrape") }, { TEXT("tümseği tıraşla, bom yüksekliğini ayarla"), TEXT("shave the crest, adjust boom height") }, { TEXT("Dorse bomu tümseğe sürttü!"), TEXT("The trailer boom scraped the crest!") } },
		{ "durak", false, 7000, 5, { TEXT("Otobüs durağı ve çardak"), TEXT("Bus stop and shelter") }, { TEXT("durağı ve çardağı kaldır"), TEXT("remove the stop and shelter") }, { TEXT("Yük otobüs durağının çatısına sürttü!"), TEXT("The load scraped the bus stop roof!") } },
		{ "dolgu", false, 9000, 5, { TEXT("Dolgu alanı sıkıştırılmamış, girişte kot farkı"), TEXT("Uncompacted fill, level step at the entry") }, { TEXT("dolguyu sıkıştır, kot farkını düzelt"), TEXT("compact the fill, fix the level step") }, { TEXT("Sıkıştırılmamış dolguda dorse sarsıldı!"), TEXT("The trailer jolted on uncompacted fill!") } },
		{ "toprak", false, 2500, 3, { TEXT("Yol kenarında toprak birikintisi"), TEXT("Soil heap at the roadside") }, { TEXT("birikintiyi temizle"), TEXT("clear the heap") }, { TEXT("Dorse toprak birikintisine sürttü!"), TEXT("The trailer scraped a soil heap!") } },
		{ "genis", true, 45000, 0, { TEXT("Dar viraj, iç kenarda şev"), TEXT("Narrow bend with a bank inside") }, { TEXT("yol genişletme ve dolgu"), TEXT("widen and backfill") }, { nullptr, nullptr } },
		{ "og", true, 60000, 0, { TEXT("Viraj içinde OG elektrik direği"), TEXT("MV power pole inside the bend") }, { TEXT("direği deplase et"), TEXT("relocate the pole") }, { nullptr, nullptr } },
		{ "tarama", true, 30000, 0, { TEXT("Kanat ucu tarama alanında çalı ve şev"), TEXT("Bushes and bank in the blade-tip sweep zone") }, { TEXT("kazı ve budama, son yükseklik en çok 1,5 m"), TEXT("excavate and trim, final height at most 1.5 m") }, { nullptr, nullptr } },
		{ "yanal", true, 35000, 0, { TEXT("Virajda yanal eğim"), TEXT("Cross slope in the bend") }, { TEXT("yanal eğimi gider, tesviye"), TEXT("remove the cross slope, grade") }, { nullptr, nullptr } },
		{ "elektrik", true, 12000, 0, { TEXT("Yolun üstünden geçen OG hattı"), TEXT("MV line crossing the road") }, { TEXT("geçişte elektrik kesintisi (yatırımcı organize eder)"), TEXT("power cut during the pass (arranged by the investor)") }, { nullptr, nullptr } },
	};
	const FLinearColor GSari = FLinearColor::FromSRGBColor(FColor(0xf2, 0xc2, 0x30)), GTuruncu = FLinearColor::FromSRGBColor(FColor(0xff, 0x8a, 0x3c)), GYesil = FLinearColor::FromSRGBColor(FColor(0x6f, 0xd3, 0x8a)), GKirmizi = FLinearColor::FromSRGBColor(FColor(0xff, 0x4a, 0x4a));
	FVector2D SagE(const FVector2D& D) { return FVector2D(-D.Y, D.X); }
}

bool ATurOyun::KvEtutVar() const { return bKervan && KvSeferN > 0 && !KvDeneme() && Arac == 2 && KvEt.Num() > 0 && (KvIs == TEXT("kanat") || KvIs == TEXT("kule") || KvIs == TEXT("nasel")); }   // Klasik agirIs
bool ATurOyun::KvEtutAcik(const FKvYolEngel& O) const { return !(KvEtutM & (1u << O.Id)) && !O.bAcil; }
bool ATurOyun::KvEtutGizli(const FKvYolEngel& O) const { return O.bGizli && !bKvDs && !(KvEtutM & (1u << O.Id)); }   // Klasik gizli: deneme sürüşü yapılınca hepsi görünür

double ATurOyun::KvEtutPay(int32 Tip) const
{
	// Klasik pay: planlı düzenleme payı bütün engeller için en çok navlunun %12'si
	const double F = KvUcret; double Top = 0;
	for (const FKvYolEngel& O : KvEt) Top += GTip[O.Tip].Tl * GPay;
	const double Ol = Top > 0 ? FMath::Min(1.0, F * 0.12 / Top) : 1.0;
	return FMath::Max(100.0, FMath::FloorToDouble(GTip[Tip].Tl * GPay * Ol / 100.0 + 0.5) * 100.0);
}

double ATurOyun::KvEtutSecim() const
{
	double S = 0; for (const FKvYolEngel& O : KvEt) if (O.bSec && !(KvEtutM & (1u << O.Id))) S += KvEtutPay(O.Tip);
	return S;
}

double ATurOyun::KvAcilBedel(int32 Tip) const
{
	const double F = KvUcret, Kalan = FMath::Max(0.0, F * 0.12 - KvAcilTl);
	return FMath::FloorToDouble(FMath::Min3(GTip[Tip].Tl * GAcil, F * 0.05, Kalan) / 100.0 + 0.5) * 100.0;
}

void ATurOyun::KvEtutKur()
{
	// Klasik kur: en keskin yerlere genis 2, tarama 2, og, yanal, levha; rastgele yerlere dal 2, tel, bom, durak, elektrik, dolgu, toprak
	if (KvEt.Num() || !H || !G || H->DugS.Num() < 2) return;
	const float Son = H->DugS.Last(), Bas0 = 70.f * GAdim, Bit = Son - 79.f * GAdim; const int32 N = (int32)((Bit - Bas0) / GAdim);
	auto Egri = [&](float Sx, float Yay, int32& Ic)
	{
		const FVector2D A = RotaNokta(Sx) - RotaNokta(Sx - Yay), B = RotaNokta(Sx + Yay) - RotaNokta(Sx); const float C = A.X * B.Y - A.Y * B.X;
		Ic = C > 0.f ? 1 : -1; return FMath::Abs(FMath::Atan2(C, FVector2D::DotProduct(A, B)));   // Sag yönü artı
	};
	auto Yan = [&](float Sx, float Of) { FVector2D D; const FVector2D P = RotaNokta(Sx, &D); return P + SagE(D) * Of; };
	auto Yasak = [&](float Sx)
	{
		int32 Ic; for (float Yy : { 9.f, 15.f, 22.f }) if (Egri(Sx, Yy, Ic) > Yy / 40.f) return true;   // Klasik darViraj: yarıçap < 40 m
		for (float E : H->KvEdsS) if (FMath::Abs(E - Sx) < 30.f || FMath::Abs(E - 88.f - Sx) < 20.f) return true;
		for (const FVector2D& Q : H->KvLimS) if (FMath::Abs(Q.X - Sx) < 20.f) return true;
		for (int32 s : { -1, 1 }) for (float k : { -14.f, -7.f, 0.f, 7.f, 14.f })
		{
			const FVector2D P = Yan(Sx + k, s * 8.f); if (H->IcindeMi(P, 5.f) || H->Karada(P) == false) return true;   // ev, su
			if (FMath::Abs(H->Z(P) - H->Z(RotaNokta(Sx + k))) > 1.6f) return true;                                      // dik yamaç: nesne havada kalır
		}
		return false;
	};
	auto Bos = [&](float Sx, float Uz) { for (const FKvYolEngel& O : KvEt) if (FMath::Abs(O.S - Sx) < Uz * GAdim) return false; return true; };
	auto Ekle = [&](int32 Tip, float Sx, int32 Ic) { FKvYolEngel O; O.Tip = Tip; O.Id = KvEt.Num(); O.S = Sx; O.Ic = Ic; KvEt.Add(O); };
	struct FE { float S, K; int32 Ic; }; TArray<FE> Eg;
	for (int32 i = 0; i < N; i += 3) { FE E; E.S = Bas0 + i * GAdim; E.K = Egri(E.S, 26.f, E.Ic); if (E.K > 0.05f) Eg.Add(E); }
	Eg.Sort([](const FE& A, const FE& B) { return A.K > B.K; });
	auto Al = [&](int32 Tip, int32 Kac, float Uz) { for (const FE& E : Eg) { if (Kac <= 0) break; if (!Bos(E.S, Uz) || Yasak(E.S)) continue; Ekle(Tip, E.S, E.Ic); --Kac; } };
	Al(Genis, 2, 30); Al(Tarama, 2, 30); Al(Og, 1, 30); Al(Yanal, 1, 30); Al(Levha, 1, 25);
	FRandomStream R(1923);
	auto Rast = [&](int32 Tip, int32 Kac) { for (int32 k = 0; k < Kac; ++k) for (int32 t = 0; t < 200; ++t) { const float Sx = Bas0 + R.FRand() * (Bit - Bas0); const int32 Ic = R.FRand() < 0.5f ? 1 : -1; if (!Bos(Sx, 20) || Yasak(Sx)) continue; Ekle(Tip, Sx, Ic); break; } };
	Rast(Dal, 2); Rast(Tel, 1); Rast(Bom, 1); Rast(Durak, 1); Rast(Elektrik, 1); Rast(Dolgu, 1); Rast(Toprak, 1);
	for (FKvYolEngel& O : KvEt)
	{
		// Klasik gizli: deneme sürüşü yapılmadıysa sarı engellerin dörtte biri masa başı etütte görünmez (kimlik ve bölgeden, hep aynı)
		uint32 Hs = 0; for (const char C : FString::Printf(TEXT("%s-%dmarmara"), ANSI_TO_TCHAR(GTip[O.Tip].Ad), O.Id)) if (C) Hs = Hs * 31 + (uint8)C;
		O.bGizli = !GTip[O.Tip].bTuruncu && Hs % 4 == 0;
	}
	KvEt.Sort([](const FKvYolEngel& A, const FKvYolEngel& B) { return A.S < B.S; });
	KvEtutCiz();
	FString Ds; float EnAz = 1e9f;
	for (const FKvYolEngel& O : KvEt)
	{
		for (const TArray<TWeakObjectPtr<UPrimitiveComponent>>* L : { &O.Kotu, &O.Iyi })
			for (const TWeakObjectPtr<UPrimitiveComponent>& C : *L) if (C.IsValid() && C->Bounds.GetBox().Min.Z / 100.f < H->Z(RotaNokta(O.S)) + 4.5f && C->Bounds.BoxExtent.GetMax() < 250.f) EnAz = FMath::Min(EnAz, H->YolUzakligi(FVector2D(C->Bounds.Origin) / 100.f));
		Ds += FString::Printf(TEXT(" %s%d:%.0f%s"), ANSI_TO_TCHAR(GTip[O.Tip].Ad), O.Id, O.S, O.bGizli ? TEXT("(gizli)") : TEXT(""));
	}
	UE_LOG(LogTemp, Warning, TEXT("KERVAN etut: %d engel, asfalt kenarina en yakin parca %.1f m (0 ustu olmali, parca merkezine gore);%s"), KvEt.Num(), EnAz, *Ds);
}

void ATurOyun::KvEtutCiz()
{
	auto Yan = [&](float Sx, float Of) { FVector2D D; const FVector2D P = RotaNokta(Sx, &D); return P + SagE(D) * Of; };
	auto Yw = [&](float Sx) { FVector2D D; RotaNokta(Sx, &D); return (float)FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); };
	using FL = TArray<TWeakObjectPtr<UPrimitiveComponent>>;
	auto Kon = [&](FL& L, UStaticMesh* M, const FVector& P, const FVector& Bo, const FRotator& R, UMaterialInterface* Mt)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(H); C->SetStaticMesh(M); if (Mt) C->SetMaterial(0, Mt);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(H->GetRootComponent()); C->RegisterComponent();
		C->SetWorldLocationAndRotation(P * 100.f, R); C->SetWorldScale3D(Bo); C->SetCachedMaxDrawDistance(60000.f); L.Add(C);
	};
	auto Yer = [&](const FVector2D& P, float Zo = 0.f) { return FVector(P.X, P.Y, H->Z(P) + Zo); };
	// taranmış doğa modeli: en geniş yanı Boy m olacak ölçekte, toprağa hafif gömülü
	auto Doga = [&](FL& L, const TCHAR* Ad, const FVector2D& P, float Boy, float Yuk, float Yaw, float Zo = 0.f)
	{
		UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Gen/Doga/SM_%s.SM_%s"), Ad, Ad)); if (!M) return;
		const FBox B = M->GetBoundingBox(); const FVector Bs = B.GetSize(); const float O = Boy * 100.f / FMath::Max(1.f, FMath::Max(Bs.X, Bs.Y)), Oz = Yuk > 0.f ? Yuk * 100.f / FMath::Max(1.f, Bs.Z) : O;
		const FVector Or = FRotator(0, Yaw, 0).RotateVector(FVector(B.GetCenter().X, B.GetCenter().Y, 0.f)) * O / 100.f;   // modelin ortası P'ye gelir
		Kon(L, M, FVector(P.X - Or.X, P.Y - Or.Y, H->Z(P) + Zo - B.Min.Z * Oz / 100.f - (Zo > 0.f ? 0.f : 0.12f * Bs.Z * Oz / 100.f)), FVector(O, O, Oz), FRotator(0, Yaw, 0), nullptr);
	};
	UMaterialInterface* const Ahsap = G->Mat(FLinearColor(0.36f, 0.27f, 0.19f), 5, 0.9f); UMaterialInterface* const Celik = G->Mat(FLinearColor(0.45f, 0.47f, 0.5f), 0, 0.45f);
	UMaterialInterface* const Kablo = G->Mat(FLinearColor(0.012f, 0.012f, 0.012f), 0, 0.6f); UMaterialInterface* const Beton = G->Mat(FLinearColor(0.5f, 0.49f, 0.45f), 4, 0.9f);
	auto Orgu = [&](FL& L, const TArray<FVector>& V, const TArray<int32>& T, UMaterialInterface* Mt)
	{
		TArray<FVector> Nr; Nr.Init(FVector::ZeroVector, V.Num()); TArray<FVector2D> Uv; for (const FVector& P : V) Uv.Add(FVector2D(P.X, P.Y) / 300.f);
		for (int32 k = 0; k + 2 < T.Num(); k += 3) { const FVector Q = FVector::CrossProduct(V[T[k + 2]] - V[T[k]], V[T[k + 1]] - V[T[k]]); for (int32 j = 0; j < 3; ++j) Nr[T[k + j]] += Q; }
		for (FVector& Q : Nr) Q = Q.GetSafeNormal();
		UProceduralMeshComponent* C = NewObject<UProceduralMeshComponent>(H); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(H->GetRootComponent()); C->RegisterComponent();
		C->CreateMeshSection(0, V, T, Nr, Uv, TArray<FColor>(), TArray<FProcMeshTangent>(), false); C->SetMaterial(0, Mt); C->SetCachedMaxDrawDistance(60000.f); L.Add(C);
	};
	// yol kenarı boyunca toprak/çakıl yığını: Uz m boyunda, iç kenarı Of, genişliği En, sırtı Yuk; yüzeyi düzensiz
	FRandomStream R(77);
	auto Yigin = [&](FL& L, float Sx, int32 Ic, float Of, float Uz, float En, float Yuk, const FLinearColor& Rk)
	{
		TArray<FVector> V; TArray<int32> T; const int32 Na = FMath::Max(8, (int32)(Uz / 0.7f)), Nb = 7;
		for (int32 a = 0; a <= Na; ++a) for (int32 b = 0; b < Nb; ++b)
		{
			const float U = (float)a / Na, W = (float)b / (Nb - 1), Pr = FMath::Sin(U * PI), Kc = FMath::Lerp(0.55f, 1.f, Pr);
			const FVector2D P = Yan(Sx + (U - 0.5f) * Uz, Ic * (Of + W * En * Kc)); const float Yk = Yuk * FMath::Pow(Pr, 0.6f) * FMath::Sin(W * PI) * R.FRandRange(0.72f, 1.12f);
			V.Add(Yer(P, 0.03f + (b == 0 || b == Nb - 1 || a == 0 || a == Na ? -0.08f : Yk)) * 100.f);
		}
		for (int32 a = 0; a < Na; ++a) for (int32 b = 0; b + 1 < Nb; ++b) { const int32 I = a * Nb + b; if (Ic > 0) T.Append({ I, I + 1, I + Nb, I + 1, I + Nb + 1, I + Nb }); else T.Append({ I, I + Nb, I + 1, I + 1, I + Nb, I + Nb + 1 }); }
		Orgu(L, V, T, G->Mat(Rk, 4, 0.95f));
	};
	auto Hat = [&](FL& L, float Sx, float Yuk, bool bOg)
	{
		// iki direk arasında sarkan kablo; Yuk: en alçak noktanın yoldan yüksekliği (Klasik telG)
		const FVector2D A = Yan(Sx, -8.9f), B = Yan(Sx, 8.9f); const float Sark = 0.6f, Hy = FMath::Max3(H->Z(RotaNokta(Sx)) + Yuk + Sark, H->Z(A) + 1.5f, H->Z(B) + 1.5f);
		for (const FVector2D& Q : { A, B })
		{
			const float Bo = Hy + 0.8f - H->Z(Q); Kon(L, G->Cyl, Yer(Q, Bo * 0.5f), FVector(0.24f, 0.24f, Bo), FRotator::ZeroRotator, bOg ? Beton : Ahsap);
			Kon(L, G->Cube, FVector(Q.X, Q.Y, Hy), FVector(bOg ? 1.8f : 0.7f, 0.1f, 0.12f), FRotator(0, Yw(Sx), 0), bOg ? Celik : Ahsap);
		}
		FVector2D D; RotaNokta(Sx, &D);
		for (float Oy : bOg ? TArray<float>{ -0.75f, 0.f, 0.75f } : TArray<float>{ 0.f })
			for (int32 k = 0; k < 10; ++k)
			{
				auto N = [&](float F) { const FVector2D P = FMath::Lerp(A, B, F) + D * Oy; return FVector(P.X, P.Y, Hy + 0.08f - Sark * FMath::Sin(F * PI)); };
				const FVector P = N(k / 10.f), Q = N((k + 1) / 10.f); Kon(L, G->Cyl, (P + Q) * 0.5f, FVector(0.045f, 0.045f, FVector::Dist(P, Q) * 1.02f), FRotationMatrix::MakeFromZ((Q - P).GetSafeNormal()).Rotator(), Kablo);
			}
	};
	auto UcgenLevha = [&](FL& L, float Sx, int32 Ic, float Of, UTextRenderComponent*& Yz)
	{
		// tehlike levhası: kırmızı çerçeve, beyaz zemin, siyah ünlem; gelen sürücüye bakar
		const FVector2D P = Yan(Sx, Ic * Of); const FVector K = Yer(P); const FRotator Yn(0, Yw(Sx) + 180.f, 0); const FVector On = Yn.Vector(), Sg = FRotationMatrix(Yn).GetScaledAxis(EAxis::Y);
		Kon(L, G->Cyl, K + FVector(0, 0, 1.3f), FVector(0.07f, 0.07f, 2.6f), FRotator::ZeroRotator, Celik);
		for (int32 k = 0; k < 2; ++k)
		{
			const float B = k ? 0.33f : 0.5f, One = 0.05f + k * 0.012f; const FVector M = K + On * One + FVector(0, 0, 2.5f);
			const TArray<FVector> V = { (M + FVector(0, 0, B * 1.15f)) * 100.f, (M + Sg * B - FVector(0, 0, B * 0.58f)) * 100.f, (M - Sg * B - FVector(0, 0, B * 0.58f)) * 100.f };
			Orgu(L, V, { 0, 1, 2, 0, 2, 1 }, G->Mat(k ? FLinearColor(0.9f, 0.9f, 0.88f) : FLinearColor(0.82f, 0.06f, 0.07f), 1, 0.5f, 1.3f));
		}
		Yz = NewObject<UTextRenderComponent>(H); LevhaYazisi(Yz); Yz->SetupAttachment(H->GetRootComponent()); Yz->RegisterComponent();
		Yz->SetWorldLocationAndRotation((K + On * 0.075f + FVector(0, 0, 2.48f)) * 100.f, Yn); Yz->SetHorizontalAlignment(EHTA_Center); Yz->SetVerticalAlignment(EVRTA_TextCenter);
		Yz->SetText(FText::FromString(TEXT("!"))); Yz->SetWorldSize(46.f); Yz->SetTextRenderColor(FColor::Black); L.Add(Yz);
	};
	const TCHAR* Kaya[3] = { TEXT("rock_09"), TEXT("boulder_01"), TEXT("rock_07") };
	auto Sev = [&](FL& L, const FKvYolEngel& O, float Of) { for (int32 k = -3; k <= 3; ++k) { const FVector2D P = Yan(O.S + k * 2.1f, O.Ic * (Of + 0.9f + FMath::Abs(k) * 0.35f)); Doga(L, Kaya[(k + 3) % 3], P, R.FRandRange(1.6f, 2.3f), 0.f, R.FRandRange(0.f, 360.f)); } };
	for (FKvYolEngel& O : KvEt)
	{
		const float Sx = O.S; const int32 Ic = O.Ic; UTextRenderComponent* Yz = nullptr;
		switch (O.Tip)
		{
		case Dal:
		{
			// gövde yol dışında; yola uzanan dal ve yaprak öbeği, budanınca yerde kesilmiş kütükler
			const FVector2D Q = Yan(Sx, Ic * 9.8f); const float Ya = R.FRandRange(0.f, 360.f);
			for (FL* L : { &O.Kotu, &O.Iyi }) Doga(*L, TEXT("island_tree_02"), Q, 6.f, 8.f, Ya);
			// sarkan dal: aynı ağacın küçük kopyası, gövdeden yola doğru yatık (yaprağı da kendi yaprağı)
			if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gen/Doga/SM_island_tree_02.SM_island_tree_02")))
			{
				const FBox B = M->GetBoundingBox(); const float Ol = 780.f / FMath::Max(1.f, B.GetSize().Z); const FVector2D Yn = (Yan(Sx, 0.f) - Q).GetSafeNormal();
				const FVector Dog = FVector(Yn.X, Yn.Y, -0.02f).GetSafeNormal();
				Kon(O.Kotu, M, Yer(Q, 0.f) * 1.f + FVector(0, 0, H->Z(RotaNokta(Sx)) - H->Z(Q) + 4.9f), FVector(Ol, Ol, Ol) * FVector(0.62f, 0.62f, 1.f), FRotationMatrix::MakeFromZ(Dog).Rotator(), nullptr);
			}
			for (int32 k = 0; k < 3; ++k) { const FVector2D P = Yan(Sx + 3.f, Ic * (7.2f + k * 0.32f)); Kon(O.Iyi, G->Cyl, Yer(P, 0.14f), FVector(0.28f, 0.28f, 1.8f), FRotationMatrix::MakeFromZ(FRotator(0, Yw(Sx) + k * 4.f, 0).Vector()).Rotator(), Ahsap); }
			break;
		}
		case Levha: UcgenLevha(O.Kotu, Sx, Ic, 5.5f, Yz); O.Yazi = Yz; UcgenLevha(O.Iyi, Sx, Ic, 9.9f, Yz); break;
		case Tel: Hat(O.Kotu, Sx, 5.6f, false); Hat(O.Iyi, Sx, 8.6f, false); O.Alt = 5.6f; break;
		case Elektrik: Hat(O.Iyi, Sx, 9.5f, true); break;   // hat hep görünür (Klasik); geçişte elektrik kesilir
		case Durak:
		{
			const FVector2D Q = Yan(Sx, Ic * 6.6f); const FRotator Ry(0, Yw(Sx), 0); FVector2D D; RotaNokta(Sx, &D); const FVector F(D.X, D.Y, 0.f), Ds = FVector(SagE(D) * Ic, 0.f), K = Yer(Q);
			UMaterialInterface* const Cam = G->Mat(FLinearColor(0.25f, 0.36f, 0.4f), 0, 0.08f); UMaterialInterface* const Mavi = G->Mat(FLinearColor(0.05f, 0.16f, 0.42f), 0, 0.35f);
			Kon(O.Kotu, G->Cube, K + FVector(0, 0, 0.06f), FVector(3.6f, 1.9f, 0.16f), Ry, Beton);
			for (float Bx : { -1.5f, 1.5f }) for (float By : { -0.65f, 0.7f }) Kon(O.Kotu, G->Cyl, K + F * Bx + Ds * By + FVector(0, 0, 1.3f), FVector(0.08f, 0.08f, 2.4f), FRotator::ZeroRotator, Celik);
			Kon(O.Kotu, G->Cube, K + FVector(0, 0, 2.55f), FVector(3.5f, 1.8f, 0.12f), Ry, Mavi);
			Kon(O.Kotu, G->Cube, K + Ds * 0.7f + FVector(0, 0, 1.4f), FVector(3.f, 0.04f, 1.7f), Ry, Cam);
			for (float Bx : { -1.5f, 1.5f }) Kon(O.Kotu, G->Cube, K + F * Bx + Ds * 0.3f + FVector(0, 0, 1.4f), FVector(0.04f, 0.8f, 1.7f), Ry, Cam);
			Kon(O.Kotu, G->Cube, K + Ds * 0.35f + FVector(0, 0, 0.55f), FVector(2.4f, 0.4f, 0.07f), Ry, Ahsap);
			for (float Bx : { -0.9f, 0.9f }) Kon(O.Kotu, G->Cube, K + F * Bx + Ds * 0.35f + FVector(0, 0, 0.32f), FVector(0.06f, 0.35f, 0.42f), Ry, Celik);
			break;
		}
		case Dolgu: Yigin(O.Kotu, Sx, Ic, 4.8f, 15.f, 4.2f, 0.75f, FLinearColor(0.3f, 0.2f, 0.11f)); Yigin(O.Iyi, Sx, Ic, 4.8f, 15.f, 4.2f, 0.2f, FLinearColor(0.24f, 0.19f, 0.13f)); break;
		case Toprak: for (float K : { -4.f, 0.f, 4.f }) Yigin(O.Kotu, Sx + K, Ic, 4.8f, 4.6f, 2.7f, 1.05f, FLinearColor(0.2f, 0.13f, 0.075f)); break;
		case Genis: Sev(O.Kotu, O, 5.f); Yigin(O.Iyi, Sx, Ic, 4.6f, 30.f, 3.6f, 0.07f, FLinearColor(0.32f, 0.27f, 0.2f)); Sev(O.Iyi, O, 9.4f); break;
		case Tarama:
			for (int32 k = -4; k <= 4; ++k)
			{
				const FVector2D P = Yan(Sx + k * 2.1f, Ic * (7.f + FMath::Abs(k) * 0.2f)); const TCHAR* Ad = k & 1 ? TEXT("shrub_04") : TEXT("shrub_02"); const float Ya = k * 77.f;
				Doga(O.Kotu, Ad, P, 2.8f, 2.5f, Ya); Doga(O.Iyi, Ad, P, 1.8f, 0.6f, Ya);
			}
			break;
		case Og:
			for (int32 k = 0; k < 2; ++k)
			{
				FL& L = k ? O.Iyi : O.Kotu; const FVector2D Q = Yan(Sx, Ic * (k ? 10.9f : 5.5f)); Kon(L, G->Cyl, Yer(Q, 4.5f), FVector(0.34f, 0.34f, 9.f), FRotator::ZeroRotator, Beton);
				Kon(L, G->Cube, Yer(Q, 8.6f), FVector(0.12f, 2.2f, 0.12f), FRotator(0, Yw(Sx), 0), Celik);
				for (float By : { -0.95f, 0.f, 0.95f }) { const FVector2D P = Q + (Yan(Sx, 1.f) - Yan(Sx, 0.f)) * By; Kon(L, G->Cyl, Yer(Q, 8.78f) + FVector(P.X - Q.X, P.Y - Q.Y, 0.f), FVector(0.1f, 0.1f, 0.24f), FRotator::ZeroRotator, G->Mat(FLinearColor(0.3f, 0.12f, 0.07f), 0, 0.25f)); }
			}
			break;
		default: break;
		}
		// pilot aracın işaret kazığı: engel açıkken renk kodunu yolda da gösterir (Modern'e ek; tümsek ve yanal eğim başka türlü görünmez)
		const FLinearColor Rk = GTip[O.Tip].bTuruncu ? GTuruncu : GSari;
		for (float K : { -9.f, 9.f }) { const FVector2D P = Yan(Sx + K, Ic * 5.4f); Kon(O.Kotu, G->Cube, Yer(P, 0.6f), FVector(0.06f, 0.06f, 1.2f), FRotator(0, Yw(Sx), 0), Ahsap); Kon(O.Kotu, G->Cube, Yer(P, 1.12f), FVector(0.075f, 0.075f, 0.28f), FRotator(0, Yw(Sx), 0), G->Mat(Rk, 1, 0.5f, 1.5f)); }
	}
}

void ATurOyun::KvEtutGorsel()
{
	// Klasik gorsel: ağır yük dışındaki sürüşlerde yol düzenlenmiş hâliyle görünür
	const bool bVar = KvEtutVar();
	for (const FKvYolEngel& O : KvEt)
	{
		const bool bIyi = !bVar || !KvEtutAcik(O);
		for (const auto& C : O.Kotu) if (C.IsValid()) C->SetVisibility(!bIyi && (C != O.Yazi || !O.bVur));
		for (const auto& C : O.Iyi) if (C.IsValid()) C->SetVisibility(bIyi || O.Tip == Elektrik);
	}
}

void ATurOyun::KvEtutSifirla()
{
	if (!bKervan || !H) return;
	KvEtutKur();
	bKvEtutP = false; KvEtutTl = KvAcilTl = 0; KvAcilI = -1; KvAcilT = 0.f; KvEtutVurN = KvEtutDurN = 0;
	static const bool bYok = FParse::Param(FCommandLine::Get(), TEXT("KvEtutYok"));   // deneme: hiçbir engel düzenlenmez
	if (bOto && FParse::Param(FCommandLine::Get(), TEXT("KvEtutSil"))) { KvEtutM = 0; bKvDs = false; }
	for (FKvYolEngel& O : KvEt)
	{
		if (O.bVur && O.Tip == Levha) KvEtutDevir(O, false);
		O.bVur = O.bAcil = false; O.bSec = !KvEtutGizli(O) && !(KvEtutM & (1u << O.Id)) && !(bOto && bYok);
	}
	KvEtutGorsel();
}

void ATurOyun::KvEtutDevir(FKvYolEngel& O, bool bDevir)
{
	// çarpılan levha yana yatar (Klasik rotation.z = 1,2)
	FVector2D D; const FVector2D P = RotaNokta(O.S, &D); const FVector2D Q = P + SagE(D) * O.Ic * 5.5f; const FVector Dn(Q.X * 100.f, Q.Y * 100.f, H->Z(Q) * 100.f);
	const FQuat Rt(FVector(D.X, D.Y, 0.f), FMath::DegreesToRadians(-68.f * O.Ic * (bDevir ? 1.f : -1.f)));
	int32 k = 0;
	for (const auto& C : O.Kotu)
	{
		if (!C.IsValid() || ++k > O.Kotu.Num() - 4) break;   // son dördü işaret kazıkları
		C->SetWorldLocationAndRotation(Dn + Rt.RotateVector(C->GetComponentLocation() - Dn), Rt * C->GetComponentQuat());
	}
}

void ATurOyun::KvEtutOde()
{
	// Klasik docsOk sarmalı: seçilen engeller düzenlenir, bölge kaydına yazılır, pay sefer giderine eklenir
	bKvEtutP = false;
	if (!KvEtutVar()) return;
	KvEtutTl = KvEtutSecim(); int32 Say = 0;
	for (const FKvYolEngel& O : KvEt) if (O.bSec && !(KvEtutM & (1u << O.Id))) { KvEtutM |= 1u << O.Id; ++Say; }
	if (Say) Kaydet();
	KvEtutGorsel();
	int32 Ac = 0; for (const FKvYolEngel& O : KvEt) Ac += KvEtutAcik(O);
	UE_LOG(LogTemp, Warning, TEXT("KERVAN etut odendi: %d engel duzenlendi, pay %.0f TL, acik kalan %d"), Say, KvEtutTl, Ac);
}

int32 ATurOyun::KvEtutOnde(float Sp) const
{
	if (!KvEtutVar()) return -1;
	for (int32 i = 0; i < KvEt.Num(); ++i) if (GTip[KvEt[i].Tip].bTuruncu && KvEtutAcik(KvEt[i]) && KvEt[i].S >= Sp) return i;
	return -1;
}

float ATurOyun::KvEtutKalan(float Sp) const { const int32 i = KvEtutOnde(Sp); return i < 0 ? -1.f : FMath::Max(0.01f, KvEt[i].S - 8.f * GAdim - Sp); }   // hız sabitleyici engelden 8 adım önce durur

int32 ATurOyun::KvAcilDugme() const
{
	if (!KvEtutVar() || Faz != ETurFaz::Oyun || Mola != 0 || KvAcilT > 0.f || KvPst != 3 || FMath::Abs(Ben.Hiz) > 0.8f) return -1;
	const float Sp = RotaS(Ben.P); const int32 i = KvEtutOnde(Sp);
	return i >= 0 && KvEt[i].S - Sp < 11.f * GAdim ? i : -1;
}

FString ATurOyun::KvAcilYazi(int32 I) const
{
	const double P = KvEt.IsValidIndex(I) ? KvAcilBedel(KvEt[I].Tip) : 0;
	return P > 0 ? T(TEXT("ACİL EKİP ÇAĞIR (-{p})"), TEXT("CALL EMERGENCY CREW (-{p})")).Replace(TEXT("{p}"), *KvTl(P)) : T(TEXT("ACİL EKİP ÇAĞIR (yatırımcı öder)"), TEXT("CALL EMERGENCY CREW (investor pays)"));
}

void ATurOyun::KvAcilCagir()
{
	const int32 i = KvAcilDugme(); if (i < 0) return;
	const double P = KvAcilBedel(KvEt[i].Tip); KvAcilTl += P; KvAcilI = i; KvAcilT = 4.5f;
	KvToastGoster(T(TEXT("Ekip geldi, çalışıyor…"), TEXT("Crew on site, working…")), FLinearColor::FromSRGBColor(FColor(255, 224, 138)), 2.4f); KvTitre(30);
	UE_LOG(LogTemp, Warning, TEXT("KERVAN acil ekip: %s%d, bedel %.0f, toplam %.0f"), ANSI_TO_TCHAR(GTip[KvEt[i].Tip].Ad), KvEt[i].Id, P, KvAcilTl);
}

void ATurOyun::KvEtutTick(float Dt, float& Gaz)
{
	if (KvDeneme()) { KvDenemeTick(Dt); return; }
	if (Dt <= 0.f || !KvEtutVar() || KvPst != 3 || !bKvBagli || bKvDrone || bKvIndir || Faz != ETurFaz::Oyun) return;
	const FLinearColor Yesil = FLinearColor::FromSRGBColor(FColor(143, 240, 164)); const int32 Dl = bTr ? 0 : 1;
	if (KvAcilT > 0.f && (KvAcilT -= Dt) <= 0.f && KvEt.IsValidIndex(KvAcilI))
	{
		KvEt[KvAcilI].bAcil = true; KvAcilI = -1; KvEtutGorsel();
		KvToastGoster(T(TEXT("Engel giderildi, yol açık."), TEXT("Obstacle cleared, the road is open.")), Yesil, 2.4f);
	}
	const float Sp = RotaS(Ben.P); const FString Gz = T(TEXT("Etütte görünmeyen bir engel! "), TEXT("An obstacle the survey missed! "));
	for (FKvYolEngel& O : KvEt)
	{
		if (!KvEtutAcik(O)) continue;
		const FTip& Tp = GTip[O.Tip];
		if (Tp.bTuruncu)
		{
			if (Sp < O.S - 11.f * GAdim || Sp > O.S) continue;
			if (FMath::Abs(Ben.Hiz) < 0.8f) KvSureSinir += Dt;   // beklerken teslim süresi uzar (Klasik G.deadline += dt)
			if (Sp >= O.S - 6.f * GAdim)
			{
				const float Yr = FMath::DegreesToRadians(Ben.Yaw); const FVector2D F(FMath::Cos(Yr), FMath::Sin(Yr));
				Gaz = FMath::Min(Gaz, 0.f); if (FVector2D::DotProduct(Ben.V, F) > 0.f) { Ben.V = FVector2D::ZeroVector; Ben.Hiz = 0.f; }
			}
			else if (FMath::Abs(Ben.Hiz) > 0.8f) continue;
			if (!O.bVur) { O.bVur = true; ++KvEtutDurN; KvTitre(60); KvToastGoster(T(TEXT("Dur! Önünde düzenlenmemiş engel var: {e}. Geçemezsin."), TEXT("Stop! An unfixed obstacle ahead: {e}. You cannot pass.")).Replace(TEXT("{e}"), Tp.E[Dl]), GTuruncu, 3.2f); }
		}
		else if (!O.bVur && FMath::Abs(Sp - O.S) <= 2.f * GAdim && FMath::Abs(Ben.Hiz) > 0.5f)
		{
			if (O.Tip == Tel && KvYukTepe() < O.Alt - 0.05f) continue;   // yük kablonun altından geçer
			O.bVur = true; ++KvEtutVurN; KvHasar = FMath::Min(100.f, KvHasar + Tp.Hasar); KvTitre(60);
			KvToastGoster((KvEtutGizli(O) ? Gz : FString()) + Tp.Carp[Dl], FLinearColor::FromSRGBColor(FColor(255, 138, 127)), 3.f);
			if (O.Tip == Levha) KvEtutDevir(O, true);
			UE_LOG(LogTemp, Warning, TEXT("KERVAN etut carpma: %s%d S %.0f, hasar %%%.1f, yuk tepesi %.2f m"), ANSI_TO_TCHAR(Tp.Ad), O.Id, O.S, KvHasar, KvYukTepe());
		}
	}
}

float ATurOyun::KvYukTepe() const
{
	// yükün en yüksek noktası, dorsenin bastığı zeminden (m); dorsenin kendi ekseninde ölçülür, yokuş kutuyu şişirmez
	if (!Dorse) return 0.f;
	float Z = -1e9f; const FTransform Ters = Dorse->GetActorTransform().Inverse();
	TInlineComponentArray<UPrimitiveComponent*> L; Dorse->GetComponents(L);
	for (UPrimitiveComponent* C : L) if (C->IsVisible() && C->IsRegistered()) Z = FMath::Max(Z, (float)C->CalcBounds(C->GetComponentTransform() * Ters).GetBox().Max.Z);
	return Z / 100.f;
}

void ATurOyun::KvEtutBas(int32 I) { if (KvEt.IsValidIndex(I) && bKvEtutP && !(KvEtutM & (1u << KvEt[I].Id))) KvEt[I].bSec = !KvEt[I].bSec; }

bool ATurOyun::KvEtutFoto(float Dt)
{
	// -KvEtutFoto (yalnız deneme): her engelin önce düzenlenmemiş, sonra düzenlenmiş hâlinin karesi; bitince doğru döner
	static int32 k = 0; static float Ft = 0.f; const int32 N = KvEt.Num(); UWorld* Wd = GetWorld(); APlayerController* PC = Wd->GetFirstPlayerController();
	if (k >= N * 2) { if (bKvEtF) { bKvEtF = false; for (FKvYolEngel& O : KvEt) O.bAcil = false; KvEtutGorsel(); PC->SetViewTarget(Ben.A); } return true; }
	if (!KvDroneKam) KvDroneKam = Wd->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator);
	const FKvYolEngel& O = KvEt[k % N]; bKvEtF = true;
	if (Ft == 0.f)
	{
		if (k == N) { for (FKvYolEngel& Q : KvEt) Q.bAcil = true; KvEtutGorsel(); }
		FVector2D D; const FVector2D P = RotaNokta(O.S, &D), C = P - D * 19.f - SagE(D) * O.Ic * 3.f; const FVector Cp(C.X, C.Y, H->Z(C) + 4.2f), B(P.X + SagE(D).X * O.Ic * 4.f, P.Y + SagE(D).Y * O.Ic * 4.f, H->Z(P) + 2.f);
		KvDroneKam->GetCameraComponent()->SetFieldOfView(76.f); KvDroneKam->GetCameraComponent()->bConstrainAspectRatio = false;
		KvDroneKam->SetActorLocationAndRotation(Cp * 100.f, (B - Cp).Rotation()); PC->SetViewTarget(KvDroneKam);
	}
	const float E0 = Ft; Ft += Dt;
	if (E0 < 1.f && Ft >= 1.f) Foto(*FString::Printf(TEXT("e%d_%02d_%s"), k / N, k % N, ANSI_TO_TCHAR(GTip[O.Tip].Ad)));
	if (Ft > 1.3f) { Ft = 0.f; ++k; }
	return false;
}

bool ATurOyun::KvEtutKaydir(float Dt)
{
	// etüt listesi: tekerlek, ok tuşları, W/S, yön tuşları ve sol çubuk kaydırır; Esc / B evraka döner
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC) return false;
	auto V = [PC](const FKey& K) { return PC->WasInputKeyJustPressed(K); }; auto B = [PC](const FKey& K) { return PC->IsInputKeyDown(K); };
	if (V(EKeys::Escape) || V(EKeys::Gamepad_FaceButton_Right)) { Bas(119); return true; }
	int32 Vx = 0, Vy = 0; PC->GetViewportSize(Vx, Vy); const float Px = Vy / 1080.f; float Dy = -PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY) * 900.f * Px * Dt;
	if (B(EKeys::Up) || B(EKeys::W) || B(EKeys::Gamepad_DPad_Up)) Dy -= 900.f * Px * Dt;
	if (B(EKeys::Down) || B(EKeys::S) || B(EKeys::Gamepad_DPad_Down)) Dy += 900.f * Px * Dt;
	if (V(EKeys::MouseScrollUp)) Dy -= 140.f * Px;
	if (V(EKeys::MouseScrollDown)) Dy += 140.f * Px;
	KvEtKay = FMath::Clamp(KvEtKay + Dy, 0.f, KvEtKayMax); return false;
}

bool ATurOyun::KvDroneDokunDene(float Dt)
{
	// -KvDroneDokun (yalnız deneme): drone işaretlerine, ekranda ÇİZİLDİKLERİ yerden gerçek dokunma olayıyla basar; çizilen yer ile dokunulan yer ayrılırsa (çentik payı) tarama artmaz
	static const bool bVar = FParse::Param(FCommandLine::Get(), TEXT("KvDroneDokun")); static int32 K = 0, Hd = -1, Tut = 0, Iska = 0, Once = 0; static FVector2D P;
	if (!bVar) return true;
	if (KvTaranan >= KvIsaret.Num() || Tut + Iska > 40) { static bool bY = false; if (!bY) { bY = true; UE_LOG(LogTemp, Warning, TEXT("DRONEDOKUN bitti: %d/%d tarandi, tutan %d, iska %d (0 olmali)"), KvTaranan, KvIsaret.Num(), Tut, Iska); } return true; }
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); FVector2D Vp(1280, 720); if (GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Vp);
	const FVector2D Gp = GuvenliPx(Vp.X);
	auto Dk = [&](ETouchType::Type T) { PC->InputTouch(FInputDeviceId::CreateFromInternalId(0), (uint32)ETouchIndex::Touch1, T, P, T == ETouchType::Ended ? 0.f : 1.f, 0u, (uint64)0); };
	if (K == 0)
	{
		Hd = -1;
		for (int32 i = 0; i < KvIsaret.Num() && Hd < 0; ++i)
		{
			if (KvIsaret[i].bTarandi || !KvIsaretCiz.IsValidIndex(i)) continue;
			const FVector2D A = KvIsaretCiz[i]; bool bBos = A.X > 8.f && A.X < Vp.X - Gp.X - Gp.Y - 8.f && A.Y > Vp.Y * 0.2f && A.Y < Vp.Y - 8.f;
			for (const FBox2D& Q : DugmeR) bBos &= !Q.IsInside(A);
			if (bBos) { Hd = i; P = A + FVector2D(Gp.X, 0.); }
		}
		if (Hd < 0) return false;   // görünür işaret yok: drone dönerken beklenir
		Once = KvTaranan; Dk(ETouchType::Began); K = 1; return false;
	}
	++K;
	if (K == 3) Dk(ETouchType::Ended);
	else if (K == 6) { if (KvTaranan == Once + 1) ++Tut; else { ++Iska; UE_LOG(LogTemp, Warning, TEXT("DRONEDOKUN iska: isaret %d, cizim %.0f,%.0f"), Hd, P.X, P.Y); } if (Tut == 2) Foto(TEXT("drone_dokunus")); K = 0; }
	return false;
}

bool ATurOyun::KvEtutDokunDene(float Dt)
{
	// -KvEtutDokun (yalnız deneme): gerçek dokunma olaylarıyla sürükler ve dokunur; sürüklemek kaydırır ama seçimi değiştirmez, dokunmak yalnız o satırı değiştirir
	static const bool bVar = FParse::Param(FCommandLine::Get(), TEXT("KvEtutDokun")); static int32 K = -1; static FVector2D P; static uint32 M0 = 0; static float Son = 0.f, En = 0.f; static bool bS = false; static int32 Id = 0;
	if (!bVar || K > 40) return true;
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); ++K;
	FVector2D Vp(1280, 720); if (GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Vp);
	auto Sec = [this]() { uint32 M = 0; for (int32 i = 0; i < KvEt.Num(); ++i) M |= KvEt[i].bSec ? 1u << i : 0u; return M; };
	auto Dk = [&](ETouchType::Type T) { PC->InputTouch(FInputDeviceId::CreateFromInternalId(0), (uint32)ETouchIndex::Touch1, T, P + FVector2D(GuvenliPx(Vp.X).X, 0.), T == ETouchType::Ended ? 0.f : 1.f, 0u, (uint64)0); };
	auto Satir = [&](bool bSon) { for (int32 n = 0; n < DugmeId.Num(); ++n) { const int32 i = bSon ? DugmeId.Num() - 1 - n : n; if (DugmeId[i] >= 200 && DugmeId[i] < 232 && !AyKesik.Contains(DugmeId[i])) { Id = DugmeId[i] - 200; P = DugmeR[i].GetCenter(); return; } } };
	if (K == 0) { Satir(true); M0 = Sec(); Dk(ETouchType::Began); }
	else if (K <= 20) { P.Y -= 25.f; Dk(ETouchType::Moved); }
	else if (K == 21) Dk(ETouchType::Ended);
	else if (K == 24) { Son = KvEtKay; En = KvEtKayMax; bS = Sec() == M0; Foto(TEXT("etut_panel_kaydi")); }
	else if (K == 30) { Satir(true); M0 = Sec(); Dk(ETouchType::Began); }
	else if (K == 32) Dk(ETouchType::Ended);
	else if (K == 36) { UE_LOG(LogTemp, Warning, TEXT("ETUTDOKUN surukle: kaydi %.0f / %.0f, secim ayni %d (1 olmali) | dokun: yalniz satir %d degisti %d (1 olmali)"), Son, En, bS, Id, Sec() == (M0 ^ (1u << Id))); KvEt[Id].bSec = !KvEt[Id].bSec; }
	return K > 40;
}

void ATurHUD::EtutPaneli(ATurOyun* O, float W, float Hh)
{
	// Klasik #etutB: başlık, açıklama, uyarı, renk açıklaması, engeller (iki sütun), pay toplamı
	const FLinearColor Beyaz(1.f, 1.f, 1.f), Sol(0.78f, 0.83f, 0.88f), Neg(1.f, 0.5f, 0.45f), Pos(0.56f, 0.94f, 0.64f); const int32 Dl = O->bTr ? 0 : 1;
	O->DugmeR.Reset(); O->DugmeId.Reset(); O->AyKesik.Reset();
	DrawRect(FLinearColor(0.f, 0.03f, 0.08f, 0.6f), 0, 0, W, Hh);
	const float Pw = FMath::Min(W * 0.94f, (O->bDokunmatik ? 2000.f : 1500.f) * S), Px = (W - Pw) * 0.5f, Pad = 30.f * S, Ig = Pw - Pad * 2.f; float Ph = Hh;
	TArray<int32> L; bool bHep = true; for (int32 i = 0; i < O->KvEt.Num(); ++i) { if (!O->KvEtutGizli(O->KvEt[i])) L.Add(i); bHep &= !O->KvEtutAcik(O->KvEt[i]); }
	const FLinearColor Zemin(0.02f, 0.05f, 0.045f, 1.f);
	Sigdir(Hh - 16.f * S, [&]() -> float
	{
		const float Py = bOlcum ? 0.f : FMath::Max(8.f * S, (Hh - Ph) * 0.5f);
		// başlık ile alt kısım yerinde durur, aradaki liste kayar; ölçümde liste en az üç buçuk satır sayılır
		auto Ust = [&](float Yk) -> float
		{
			Y(O->T(TEXT("GÜZERGÂH ETÜDÜ · DENEME SÜRÜŞÜ"), TEXT("ROUTE SURVEY · DUMMY RUN")), Px + Pad, Yk, 1.1f, Beyaz, false, true, Ig); Yk += Yuk(1.1f, true) + 6.f * S;
			Yk = Metin(bHep ? O->T(TEXT("Yol bu bölgede hazır: bütün engeller daha önce düzenlendi."), TEXT("This road is ready: every obstacle was fixed earlier."))
				: O->T(TEXT("Pilot araç güzergâhı taradı. İşaretli engeller yükten önce düzenlenir. Yol işlerini yatırımcı öder, sen yüzde 10 koordinasyon payı verirsin. Hazırlanan yol bu bölgede kalıcıdır."),
					TEXT("A pilot vehicle surveyed the route. The ticked obstacles are fixed before the load moves. The investor pays for road works; you pay a 10 percent coordination share. A prepared road stays prepared in this region.")), Px + Pad, Yk, Ig, 0.7f, Sol) + 4.f * S;
			if (!bHep) Yk = Metin(O->bKvDs ? O->T(TEXT("Deneme sürüşünde doğrulandı."), TEXT("Confirmed on the dummy run."))
				: O->T(TEXT("Deneme sürüşü yapılmadı: masa başı etüt bazı engelleri kaçırmış olabilir. Menüden bu bölge için deneme sürüşü yapabilirsin."), TEXT("No dummy run yet: the desk survey may have missed some obstacles. You can do a dummy run for this region from the menu.")),
				Px + Pad, Yk, Ig, 0.7f, O->bKvDs ? Pos : FLinearColor::FromSRGBColor(FColor(255, 179, 107))) + 4.f * S;
			const float Ls = Yuk(0.7f), Nk = Ls * 0.55f; float Lx = Px + Pad;
			const TPair<FLinearColor, FString> Lj[4] = { { GYesil, O->T(TEXT("Yeşil: hazır"), TEXT("Green: ready")) }, { GSari, O->T(TEXT("Sarı: küçük iş, yüke zarar verir"), TEXT("Yellow: minor, damages the load")) }, { GTuruncu, O->T(TEXT("Turuncu: orta iş, yolu keser"), TEXT("Orange: moderate, blocks the road")) }, { GKirmizi, O->T(TEXT("Kırmızı: büyük iş"), TEXT("Red: major work")) } };
			for (const auto& Q : Lj) { const float G1 = Gn(Q.Value, 0.7f) + Nk + 40.f * S; if (Lx + G1 > Px + Pw - Pad && Lx > Px + Pad) { Lx = Px + Pad; Yk += Ls; } DrawRect(Q.Key, Lx, Yk + (Ls - Nk) * 0.5f, Nk, Nk); Y(Q.Value, Lx + Nk + 10.f * S, Yk, 0.7f, Beyaz, false, false); Lx += G1; }
			Yk += Ls + 10.f * S;
			return Yk;
		};
		const float Bw = (Ig - 24.f * S) * 0.5f, Lb = Yuk(0.72f), Lk = Yuk(0.6f), Sh = FMath::Max(Lb + Lk * (bDokun ? 2.f : 1.f) + 12.f * S, DokunBoy() + 5.f * S), Ku = Sh * 0.42f; const int32 Yari = (L.Num() + 1) / 2;
		const float Dh = FMath::Max(DugY(70.f, 0.9f), DokunBoy()), AltB = 8.f * S + Yuk(0.85f, true) + 12.f * S + Dh + 18.f * S;
		float Bas; { TGuardValue<bool> Og(bOlcum, true); Bas = Ust(0.f) + 18.f * S; }
		const float Tum = Yari * Sh, Lg = bOlcum ? FMath::Min(Tum, Sh * 3.5f) : FMath::Min(Tum, Hh - 16.f * S - Bas - AltB);
		if (bOlcum) return Ph = FMath::Min(Bas + Tum + AltB, Hh - 16.f * S), Bas + Lg + AltB;
		const float Lu = Py + Bas, La = Lu + Lg; O->KvEtKayMax = FMath::Max(0.f, Tum - Lg); const float Kay = O->KvEtKay = FMath::Clamp(O->KvEtKay, 0.f, O->KvEtKayMax);
		DrawRect(Zemin, Px, Py, Pw, Ph);
		for (int32 k = 0; k < L.Num(); ++k)
		{
			const ATurOyun::FKvYolEngel& E = O->KvEt[L[k]]; const FTip& Tp = GTip[E.Tip]; const bool bHz = !O->KvEtutAcik(E);
			const float X = Px + Pad + (k / Yari) * (Bw + 24.f * S), Y0 = Lu - Kay + (k % Yari) * Sh; const FLinearColor Rk = bHz ? GYesil : Tp.bTuruncu ? GTuruncu : GSari;
			if (bOlcum || Y0 + Sh <= Lu || Y0 >= La) continue;   // görünmeyen satır çizilmez
			DrawRect(FLinearColor(1.f, 1.f, 1.f, E.bSec && !bHz ? 0.1f : 0.04f), X, Y0, Bw, Sh - 5.f * S); DrawRect(Rk, X, Y0, 8.f * S, Sh - 5.f * S);
			const float Kx = X + Bw - Ku - 14.f * S, Ky = Y0 + (Sh - 5.f * S - Ku) * 0.5f; const FString Fy = bHz ? O->T(TEXT("hazır"), TEXT("ready")) : TEXT("-") + ATurOyun::KvTl(O->KvEtutPay(E.Tip));
			const float Fg = Gn(Fy, 0.72f), En = Kx - 14.f * S - Fg - 14.f * S - (X + 20.f * S);
			FString Km = FString::Printf(TEXT("%.1f km · "), E.S / 1000.f); if (O->bTr) Km.ReplaceInline(TEXT("."), TEXT(","));
			TArray<FString> As = Sar(Km + Tp.A[Dl], En, 0.6f); if (Lb + Lk * As.Num() > Sh - 5.f * S) As = { Km + Tp.A[Dl] };   // iki satıra sığıyorsa küçülmeden kırılır
			float Ty = Y0 + (Sh - 5.f * S - Lb - Lk * As.Num()) * 0.5f; Y(Tp.E[Dl], X + 20.f * S, Ty, 0.72f, Beyaz, false, false, En); Ty += Lb;
			for (const FString& Q : As) { Y(Q, X + 20.f * S, Ty, 0.6f, Sol, false, false, En); Ty += Lk; }
			Y(Fy, Kx - 14.f * S - Fg, Y0 + (Sh - 5.f * S - Lb) * 0.5f, 0.72f, bHz ? Pos : Neg, false, false);
			if (!bHz)
			{
				DrawRect(Beyaz, Kx, Ky, Ku, Ku); if (!E.bSec) DrawRect(FLinearColor(0.02f, 0.05f, 0.045f), Kx + 3.f * S, Ky + 3.f * S, Ku - 6.f * S, Ku - 6.f * S);
				else { const FLinearColor Kr(0.75f, 0.06f, 0.05f); DrawLine(Kx + Ku * 0.2f, Ky + Ku * 0.52f, Kx + Ku * 0.43f, Ky + Ku * 0.76f, Kr, 5.f * S); DrawLine(Kx + Ku * 0.43f, Ky + Ku * 0.76f, Kx + Ku * 0.82f, Ky + Ku * 0.24f, Kr, 5.f * S); }
				const float A = FMath::Max(Y0, Lu), B = FMath::Min(Y0 + Sh - 5.f * S, La); if (B - A > Sh * 0.4f) { if (B - A < Sh - 6.f * S) O->AyKesik.Add(200 + L[k]); O->DugmeR.Add(FBox2D(FVector2D(X, A), FVector2D(X + Bw, B))); O->DugmeId.Add(200 + L[k]); }
			}
		}
		DrawRect(Zemin, Px, Py, Pw, Lu - Py); DrawRect(Zemin, Px, La, Pw, Py + Ph - La); DrawRect(FLinearColor(0.85f, 0.12f, 0.1f), Px, Py, Pw, 6.f * S);   // kayan satırların taşan ucunu örter
		if (O->KvEtKayMax > 0.f)
		{
			const float Cb = FMath::Max(40.f * S, Lg * Lg / Tum), Cx = Px + Pw - 16.f * S;
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.2f), Px, Lu - 2.f, Pw, 1.f); DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.2f), Px, La, Pw, 1.f);
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), Cx, Lu, 6.f * S, Lg); DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.55f), Cx, Lu + (Lg - Cb) * Kay / O->KvEtKayMax, 6.f * S, Cb);
		}
		Ust(Py + 18.f * S); float Yk = La + 8.f * S;
		const double Ps = O->KvEtutSecim(); const FString Tp = (Ps > 0 ? TEXT("-") : TEXT("")) + ATurOyun::KvTl(Ps); Y(O->T(TEXT("Senin payın (yüzde 10)"), TEXT("Your share (10 percent)")), Px + Pad, Yk, 0.85f, Beyaz, false, true); Y(Tp, Px + Pw - Pad - Gn(Tp, 0.85f, true), Yk, 0.85f, Neg, false, true);
		Yk += Yuk(0.85f, true) + 12.f * S;
		D(O, 119, Px + Pad, Yk, Ig, Dh, O->T(TEXT("EVRAKA DÖN"), TEXT("BACK TO DOCUMENTS")), true, 0.9f); Yk += Dh + 18.f * S;
		return Yk;
	});
}

void ATurHUD::EtutIsaret(ATurOyun* O, TFunctionRef<bool(const FVector2D&, FVector2D&)> Ekran)
{
	// Klasik mini harita: keşiften sonra açık ve bilinen engeller renkli daire
	if (!O->bKvKesOk || !O->KvEtutVar()) return;
	for (const ATurOyun::FKvYolEngel& E : O->KvEt)
	{
		FVector2D K; if (!O->KvEtutAcik(E) || !Ekran(O->RotaNokta(E.S), K)) continue;
		for (int32 k = 0; k < 2; ++k) { FCanvasNGonItem It(K, FVector2D((k ? 9.f : 11.f) * S), 20, GWhiteTexture, k ? (GTip[E.Tip].bTuruncu ? GTuruncu : GSari) : FLinearColor::Black); Canvas->DrawItem(It); }
	}
}

// ---------- güzergâh deneme sürüşü (Klasik santiye.js: dsBasla, dsAdim) ----------
// Boş ve tam boy açık kanat dorsesiyle bütün güzergâh sürülür; engel 28 adım (61,6 m) kala İŞARETLE düğmesi çıkar, 3 adım geçilince kaçmış sayılır.
// Rapora işaret başına 1500 TL prim yazılır, bölge "yapıldı" olur ve etüt raporunda gizli engel kalmaz. Sefer sayılmaz.
bool ATurOyun::KvDenemeAcik() const { static const bool bZor = FParse::Param(FCommandLine::Get(), TEXT("KvDenemeAc")); return bKervan && (bZor || KvOynanir(2)); }   // etüt ilk kez sefer 2'de gerekir

double ATurOyun::KvDenemeUcret() const
{
	// Klasik sefer(DSN + bölge): o bölgenin 4. seferden sonraki ilk kanat seferi, navlunun %40'ı
	for (const FKsSefer& Sf : GKsSefer) if (Sf.N >= 4 && Sf.Bolge == 0 && FCString::Strcmp(GKsTip[Sf.Tip], TEXT("kanat")) == 0) return FMath::FloorToDouble(KvNavlun(Sf.N) * 0.4 / 50.0 + 0.5) * 50.0;
	return 0;
}

void ATurOyun::KvDenemeSifirla() { KvDsIs = KvDsKac = 0; KvDsIpT = KvDeneme() ? 1.2f : -1.f; if (DorseKanat) DorseKanat->KanatBos(KvDeneme()); }

int32 ATurOyun::KvDenemeDugme() const
{
	if (!KvDeneme() || Faz != ETurFaz::Oyun || Mola != 0 || KvPst != 3 || !bKvBagli || bKvDrone || KvTeslimDugme()) return -1;
	const float Sp = RotaS(Ben.P);
	for (int32 i = 0; i < KvEt.Num(); ++i) if (!((KvDsIs | KvDsKac) & (1u << KvEt[i].Id)) && Sp >= KvEt[i].S - 28.f * GAdim && Sp <= KvEt[i].S + 3.f * GAdim) return i;
	return -1;
}

TArray<FString> ATurOyun::KvDeneMetin() const
{
	TArray<FString> M; for (const FTip& Q : GTip) M.Add(T(TEXT("İŞARETLE: {e}"), TEXT("MARK: {e}")).Replace(TEXT("{e}"), Q.E[bTr ? 0 : 1]));
	M.Add(T(TEXT("ACİL EKİP ÇAĞIR (-{p})"), TEXT("CALL EMERGENCY CREW (-{p})")).Replace(TEXT("{p}"), *KvTl(27000.))); M.Add(T(TEXT("ACİL EKİP ÇAĞIR (yatırımcı öder)"), TEXT("CALL EMERGENCY CREW (investor pays)")));
	M.Add(T(TEXT("SPANZET BAĞLA"), TEXT("STRAP DOWN"))); M.Add(T(TEXT("TESLİM ET"), TEXT("DELIVER")));
	return M;
}

FString ATurOyun::KvDenemeYazi(int32 I) const { return KvEt.IsValidIndex(I) ? T(TEXT("İŞARETLE: {e}"), TEXT("MARK: {e}")).Replace(TEXT("{e}"), GTip[KvEt[I].Tip].E[bTr ? 0 : 1]) : FString(); }

void ATurOyun::KvDenemeIsaret()
{
	const int32 i = KvDenemeDugme(); if (i < 0) return;
	const FTip& Tp = GTip[KvEt[i].Tip]; KvDsIs |= 1u << KvEt[i].Id; KvTitre(30);
	KvToastGoster(T(TEXT("İşaretlendi: {e}"), TEXT("Marked: {e}")).Replace(TEXT("{e}"), Tp.E[bTr ? 0 : 1]), Tp.bTuruncu ? GTuruncu : GSari, 2.f);
	UE_LOG(LogTemp, Warning, TEXT("KERVAN deneme: isaretlendi %s%d, engel S %.0f, tir S %.0f"), ANSI_TO_TCHAR(Tp.Ad), KvEt[i].Id, KvEt[i].S, RotaS(Ben.P));
}

void ATurOyun::KvDenemeTick(float Dt)
{
	if (Dt <= 0.f || Faz != ETurFaz::Oyun) return;
	if (KvDsIpT > 0.f && (KvDsIpT -= Dt) <= 0.f) KvToastGoster(T(TEXT("Deneme sürüşü: yük yok, dorse tam boy açık. Engeli gördüğünde İŞARETLE düğmesine bas."), TEXT("Dummy run: no load, trailer fully extended. Press MARK when you see an obstacle.")), FLinearColor::FromSRGBColor(FColor(191, 228, 255)), 4.5f);
	if (KvPst != 3 || !bKvBagli || bKvDrone) return;
	const float Sp = RotaS(Ben.P);
	for (const FKvYolEngel& O : KvEt)
	{
		if (((KvDsIs | KvDsKac) & (1u << O.Id)) || Sp <= O.S + 3.f * GAdim) continue;
		KvDsKac |= 1u << O.Id;
		KvToastGoster(T(TEXT("Kaçırdın: {e}"), TEXT("Missed: {e}")).Replace(TEXT("{e}"), GTip[O.Tip].E[bTr ? 0 : 1]), FLinearColor::FromSRGBColor(FColor(255, 179, 107)), 2.2f);
		UE_LOG(LogTemp, Warning, TEXT("KERVAN deneme: kacti %s%d, engel S %.0f, tir S %.0f"), ANSI_TO_TCHAR(GTip[O.Tip].Ad), O.Id, O.S, Sp);
	}
}

float ATurHUD::DenemeKarti(ATurOyun* O, float X, float Yy, float Gen)
{
	// Klasik renderMenu sarmalı: kariyer kartının altında deneme sürüşü kartı; yapıldıysa tek satır yeşil
	if (!O->KvDenemeAcik()) return Yy;
	const float Pad = 24.f * S, Ig = Gen - Pad * 2.f, Y0 = Yy + 12.f * S; const FString Rg = TEXT("Marmara");
	if (O->bKvDs)
	{
		const FString Q = O->T(TEXT("{r}: deneme sürüşü yapıldı"), TEXT("{r}: dummy run done")).Replace(TEXT("{r}"), *Rg); const float Hk = Yuk(0.6f) + 16.f * S;
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.62f), X, Y0, Gen, Hk); Y(Q, X + Pad, Y0 + 8.f * S, 0.6f, FLinearColor(0.56f, 0.94f, 0.64f), false, false, Ig); return Y0 + Hk;
	}
	const TArray<FString> Ls = Sar(O->T(TEXT("{r}: boş ve tam boy uzatılmış dorseyle güzergâhı sür, engelleri gördükçe işaretle. Yatırımcı öder; işaretlediğin her engel prim. Yapılınca etüt raporu eksiksiz çıkar."),
		TEXT("{r}: drive the route with an empty, fully extended trailer and mark obstacles as you see them. The investor pays; every marked obstacle earns a bonus. Afterwards the route survey is complete.")).Replace(TEXT("{r}"), *Rg), Ig, 0.55f);
	const float Lh = Yuk(0.55f), Bh = Yuk(0.75f, true), Dh = DugY(60.f, 0.8f), Hk = 12.f * S + Bh + 4.f * S + Ls.Num() * Lh + 10.f * S + Dh + 14.f * S;
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.62f), X, Y0, Gen, Hk); DrawRect(FLinearColor(0.85f, 0.12f, 0.1f), X, Y0, 6.f * S, Hk);
	float Yk = Y0 + 12.f * S; Y(O->T(TEXT("GÜZERGÂH DENEME SÜRÜŞÜ"), TEXT("ROUTE DUMMY RUN")), X + Pad, Yk, 0.75f, FLinearColor(1, 1, 1), false, true, Ig); Yk += Bh + 4.f * S;
	for (const FString& Q : Ls) { Y(Q, X + Pad, Yk, 0.55f, FLinearColor(0.75f, 0.8f, 0.86f), false, false, Ig); Yk += Lh; }
	D(O, 122, X + Pad, Yk + 10.f * S, Ig, Dh, O->T(TEXT("DENEME SÜRÜŞÜNE ÇIK"), TEXT("START DUMMY RUN")), true, 0.8f);
	return Y0 + Hk;
}
