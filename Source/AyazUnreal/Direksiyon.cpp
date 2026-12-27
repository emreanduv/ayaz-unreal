#include "Direksiyon.h"
#include "Titresim.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "HAL/FileManager.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RenderUtils.h"

namespace { constexpr float GEnCok = 135.f, GOrta = 0.26f; }   // Klasik MAX, ortalanma süresi

FString FDireksiyon::AyarYolu()
{
	// kendi kendine gezen denemeler (-autoshot, -KvTusDene …) ayrı ve her açılışta boş dosyayla çalışır: deneyenin ayarları ezilmez (kayıt da kervan_oto.sav'a yazılır)
	static const FString Yol = []()
	{
		FString X; const TCHAR* K = FCommandLine::Get(); const bool bDene = FParse::Value(K, TEXT("autoshot="), X) || FParse::Param(K, TEXT("KvTusDene")) || FParse::Param(K, TEXT("KvDugmeDene")) || FParse::Param(K, TEXT("KvArayuz"));
		const FString Y = FPaths::Combine(FPaths::ProjectSavedDir(), bDene ? TEXT("ayar_oto.sav") : TEXT("ayar.sav"));
		if (bDene) IFileManager::Get().Delete(*Y, false, false, true); return Y;
	}();
	return Yol;
}

float FDireksiyon::AltBosluk(float Hv, float Wv, float Birim) { const float P = Titresim::AltPay(), M = Birim * Olcek(Hv, Wv); return P > 0.f ? FMath::Max(M, Hv * (P + 2.f / 375.f)) : M; }
FBox2D FDireksiyon::R(float Hv, float Wv) { const float S = Olcek(Hv, Wv), M = 28.f * S, Bs = AltBosluk(Hv, Wv, 28.f), B = 377.f * S - (Bs - M) * 0.5f, Al = Hv - Bs; return FBox2D(FVector2D(M, Al - B), FVector2D(M + B, Al)); }   // Klasik 136 px (yatay telefon)

void FDireksiyon::Dokun(int32 Parmak, const FVector2D& P, bool bYeni, float Hv, float Wv)
{
	// parmakla döndürülür (±135°)
	const FBox2D Kt = R(Hv, Wv); const FVector2D O = Kt.GetCenter();
	const float A = FMath::RadiansToDegrees(FMath::Atan2(P.Y - O.Y, P.X - O.X));
	if (bYeni) { if (Par < 0 && Kt.IsInside(P)) { Par = Parmak; Son = A; } return; }
	if (Parmak != Par) return;
	Aci = FMath::Clamp(Aci + FRotator::NormalizeAxis(A - Son), -GEnCok, GEnCok); Son = A;
}

float FDireksiyon::Tick(float Dt, const bool* Basili, bool bVar)
{
	// bırakınca 0,26 sn'de ortalanır (Klasik a0·(1−k)²)
	if (!bVar) { Aci = 0.f; Par = -1; return 0.f; }
	if (Par >= 0 && !Basili[Par]) { Par = -1; Bas = Aci; BirT = 0.f; }
	if (Par < 0 && Aci != 0.f) { BirT += Dt; const float K = FMath::Min(1.f, BirT / GOrta); Aci = K >= 1.f ? 0.f : Bas * FMath::Square(1.f - K); }
	return Aci / GEnCok;
}

int32 FDireksiyon::AyarTip()
{
	// ATurOyun::AyarKaydet'in yazdığı satır: "ayar1 …", 13. alan direksiyon türü
	FString S; TArray<FString> P;
	if (!FFileHelper::LoadFileToString(S, *FDireksiyon::AyarYolu())) return 2;
	S.ParseIntoArrayWS(P);
	return P.Num() > 14 && P[0] == TEXT("ayar1") ? FMath::Clamp(FCString::Atoi(*P[13]), 0, 2) : 2;
}

void FDireksiyon::Ciz(UCanvas* Canvas, float Hh, float Wv) const
{
	// Klasik SVG'si (100×100): lastik çember, iki ince halka, üç kol, göbek, üstte sarı işaret; ortadaki 1923'ü çağıran yazar (iki oyunun yazı tipi ayrı)
	const FBox2D Kt = R(Hh, Wv); const FVector2D C = Kt.GetCenter(); const float U = Kt.GetSize().X / 100.f, A = FMath::DegreesToRadians(Aci);
	auto N = [&](float X, float Yy) { const FVector2D P(X - 50.f, Yy - 50.f); return C + FVector2D(P.X * FMath::Cos(A) - P.Y * FMath::Sin(A), P.X * FMath::Sin(A) + P.Y * FMath::Cos(A)) * U; };
	const FLinearColor Koyu(0.012f, 0.022f, 0.015f, 0.8f), Ince = FLinearColor::FromSRGBColor(FColor(160, 200, 170, 150)), Sari = FLinearColor::FromSRGBColor(FColor(242, 182, 50));
	auto Halka = [&](float R0, float R1, const FLinearColor& Rk)
	{
		for (int32 k = 0; k < 64; ++k)
		{
			const float A0 = k * UE_TWO_PI / 64.f, A1 = (k + 1) * UE_TWO_PI / 64.f; const FVector2D V0(FMath::Cos(A0), FMath::Sin(A0)), V1(FMath::Cos(A1), FMath::Sin(A1));
			for (int32 j = 0; j < 2; ++j)
			{
				FCanvasTriangleItem Tr(C + V0 * R0 * U, C + (j ? V1 * R1 : V0 * R1) * U, C + (j ? V1 * R0 : V1 * R1) * U, GWhiteTexture); Tr.SetColor(Rk); Tr.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(Tr);
			}
		}
	};
	auto Dort = [&](FVector2D P, FVector2D Q, float Kal, const FLinearColor& Rk)
	{
		const FVector2D Yn = (Q - P).GetSafeNormal(), Dk(-Yn.Y * Kal * 0.5f, Yn.X * Kal * 0.5f);
		for (int32 j = 0; j < 2; ++j) { FCanvasTriangleItem Tr(P + Dk, j ? Q - Dk : Q + Dk, j ? P - Dk : Q - Dk, GWhiteTexture); Tr.SetColor(Rk); Tr.BlendMode = SE_BLEND_Translucent; Canvas->DrawItem(Tr); }
	};
	Halka(39.5f, 50.f, Koyu); Halka(49.2f, 50.f, Ince); Halka(39.f, 40.f, Ince);
	Dort(N(50, 50), N(12, 56), 9.f * U, Koyu); Dort(N(50, 50), N(88, 56), 9.f * U, Koyu); Dort(N(50, 50), N(50, 89), 9.f * U, Koyu);
	Dort(N(50, 2), N(50, 11), 8.f * U, Sari);
	Halka(0.f, 13.f, FLinearColor(0.03f, 0.05f, 0.036f, 1.f)); Halka(12.2f, 13.f, Ince);
}
