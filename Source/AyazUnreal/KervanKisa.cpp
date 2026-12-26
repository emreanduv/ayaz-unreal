// Kervan Yolu: kısa sefer ve yol aktarması (Klasik js/kisa.js) ile dokunmatik direksiyon (Klasik js/direksiyon.js). İkisi de Ayarlar'dan açılır.
// Kısa: limandan çıkışın ilk 1,8 km'si ve sahadan önceki son 5,5 km sürülür, aradaki yol bu ekranla geçilir. Tam: bütün yol sürülür.
#include "Tur.h"
#include "KervanRapor.h"
#include "KervanSefer.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "RenderUtils.h"

namespace
{
	constexpr float GBas = 1800.f, GSon = 5500.f, GEnAz = 2500.f, GDirEn = 135.f;   // Klasik BAS_M, SON_M, EN_AZ, MAX
	FVector2D SagK(const FVector2D& D) { return FVector2D(-D.Y, D.X); }
}

bool ATurOyun::KvKisaPencere(float& A, float& B) const
{
	if (!bKervan || KvSeferN <= 0 || KvDeneme() || Arac != 2 || KvBoy == 1 || !H || H->DugS.Num() < 2) return false;
	const float Son = H->DugS.Last(); if (Son - H->KvBasS - GBas - GSon < GEnAz) return false;
	A = H->KvBasS + GBas; B = Son - GSon; return true;
}

void ATurOyun::KvKisaTick()
{
	// Klasik driveLogic sarmalayıcısı: 250 m önce haber verir, aktarmanın başında ekranı açar
	float A, B; if (bKvKisaOk || Faz != ETurFaz::Oyun || Mola != 0 || !bKvBagli || bKvDrone || bKvIndir || bKvBelge || KvPst != 3 || !KvKisaPencere(A, B)) return;
	const float Sp = RotaS(Ben.P); if (Sp >= B) { bKvKisaOk = true; return; }   // yol sürülürken Kısa'ya geçildiyse aktarma geride kaldı
	if (!bKvKisaH && Sp >= A - 250.f) { bKvKisaH = true; KvToastGoster(T(TEXT("Kısa sefer: biraz sonra aradaki yol aktarmayla geçilecek."), TEXT("Short trip: the road in between will be covered by a transfer shortly.")), FLinearColor::FromSRGBColor(FColor(191, 228, 255)), 3.f); }
	if (Sp < A) return;
	Ben.V = FVector2D::ZeroVector; Ben.Hiz = 0.f; KvKisaA = Sp; KvKisaT = 0.f; Mola = 4;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->bShowMouseCursor = true;
	UE_LOG(LogTemp, Warning, TEXT("KERVAN kisa: aktarma acildi S %.0f -> %.0f, sure %.1f"), Sp, B, Sure);
}

void ATurOyun::KvKisaGec()
{
	// Klasik gec(): motorin düşer, tır aktarmanın öbür ucuna kendi şeridine konur, dorse düz; trafik ve refakat yeniden doğar
	float A, B; if (Mola != 4 || KvKisaT < 2.6f || !KvKisaPencere(A, B)) return;
	KvLitre += (B - KvKisaA) / 1000.f * KvRapor::LitreKm(FTCHARToUTF8(*KvIs).Get());
	const float Sm = B + 40.f; FVector2D D; const FVector2D P = RotaNokta(Sm, &D);   // uzun dorse bütünüyle aktarmanın ilerisinde
	Ben.P = P + SagK(D) * 2.3f; Ben.Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); Ben.V = FVector2D::ZeroVector; Ben.Hiz = 0.f;
	DorseTh = FMath::Atan2(D.Y, D.X); DorseSteer = 0.f; EskortS = EskortBS = -1.f; KvIz.Reset();
	if (Ben.Rota.Num() == H->Dug.Num()) while (Ben.Ri + 1 < Ben.Rota.Num() && H->DugS[Ben.Ri] < Sm + 5.f) ++Ben.Ri;
	for (FTurSurucu& Tf : Trafikler) KvTrafikKapat(Tf);
	KvTrT = 2.f; bKvKisaOk = true; Mola = 0;
	if (Ben.A) Ben.A->SetActorLocationAndRotation(H->W(Ben.P), FRotator(0, Ben.Yaw, 0));
	KameraOtur();
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->bShowMouseCursor = false;
	UE_LOG(LogTemp, Warning, TEXT("KERVAN kisa: aktarma bitti S %.0f, motorin %.1f L, sure %.1f"), RotaS(Ben.P), KvLitre, Sure);
}

FBox2D ATurOyun::DireksiyonR(float Hv) { const float S = Hv / 1080.f, B = 377.f * S, M = 28.f * S; return FBox2D(FVector2D(M, Hv - M - B), FVector2D(M + B, Hv - M)); }   // Klasik 136 px (yatay telefon)
bool ATurOyun::KvTekerVar() const { return bDokunmatik && KvDirTip != 0 && Faz == ETurFaz::Oyun && Mola == 0 && !bKvDrone && !bKvIndir; }

void ATurOyun::KvTekerDokun(int32 Parmak, const FVector2D& P, bool bYeni, float Hv)
{
	// parmakla döndürülür (±135°)
	const FBox2D R = DireksiyonR(Hv); const FVector2D O = R.GetCenter();
	const float A = FMath::RadiansToDegrees(FMath::Atan2(P.Y - O.Y, P.X - O.X));
	if (bYeni) { if (KvDirPar < 0 && R.IsInside(P)) { KvDirPar = Parmak; KvDirSon = A; } return; }
	if (Parmak != KvDirPar) return;
	KvDirAci = FMath::Clamp(KvDirAci + FRotator::NormalizeAxis(A - KvDirSon), -GDirEn, GDirEn); KvDirSon = A;
}

float ATurOyun::KvTekerTick(float Dt, const bool* Basili)
{
	// bırakınca 0,26 sn'de ortalanır (Klasik a0·(1−k)²)
	if (!KvTekerVar()) { KvDirAci = 0.f; KvDirPar = -1; return 0.f; }
	if (KvDirPar >= 0 && !Basili[KvDirPar]) { KvDirPar = -1; KvDirBas = KvDirAci; KvDirBirT = 0.f; }
	if (KvDirPar < 0 && KvDirAci != 0.f) { KvDirBirT += Dt; const float K = FMath::Min(1.f, KvDirBirT / 0.26f); KvDirAci = K >= 1.f ? 0.f : KvDirBas * FMath::Square(1.f - K); }
	return KvDirAci / GDirEn;
}

// -KvDirDene (autoshot ile): gerçek dokunuş olaylarıyla iki parmak sınaması. Her satırın sonunda 1 olmalı.
void ATurOyun::DirDene(float Dt)
{
	static int32 Ad = 0; static float T = 0.f, Y0 = 0.f, H0 = 0.f, YOk = 0.f; static FString Sn;
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); FVector2D Vp(1280, 720); if (GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Vp);
	auto Dk = [PC](int32 Pr, ETouchType::Type Tp, const FVector2D& P) { PC->InputTouch(FTouchId(FInputDeviceId::CreateFromInternalId(0), (ETouchIndex::Type)Pr), Tp, P, 1.f, FPlatformTime::Cycles64()); };
	auto Yaz = [](const TCHAR* A, bool b) { Sn += FString::Printf(TEXT(" %s %d"), A, b ? 1 : 0); };
	const FBox2D R = DireksiyonR(Vp.Y); const FVector2D O = R.GetCenter(); const float Yc = R.GetSize().X * 0.45f;
	auto Nk = [&](float A, float K) { return O + FVector2D(FMath::Cos(FMath::DegreesToRadians(A)), FMath::Sin(FMath::DegreesToRadians(A))) * Yc * K; };
	const FVector2D Gz = DokunR(3, Vp.X, Vp.Y).GetCenter(), Fr = DokunR(2, Vp.X, Vp.Y).GetCenter();
	auto Donus = [this]() { return FMath::FindDeltaAngleDegrees(Y0, Ben.Yaw); };
	T += Dt; Ben.Rota.Reset(); OtoAdim = 0; OtoT = 0.f;   // deneme pilotu ve kendi kendine tur karışmasın
	auto Gec = [&](float S) { if (T < S) return false; T = 0.f; ++Ad; return true; };
	switch (Ad)
	{
	case 0: if (Gec(1.5f)) { bDokunmatik = true; Bas(1); Bas(70); if (!bKervan) Bas(10); else if (Arac != 0) AracDegis(0); Basla(); } break;
	case 1: if (Gec(1.f)) { Yaz(TEXT("varsayilan_direksiyon"), KvDirTip == 2 && KvTekerVar()); Foto(TEXT("d1_ortada")); } break;
	case 2: if (Gec(0.3f)) Dk(1, ETouchType::Began, Gz); break;
	case 3: if (Gec(3.f)) { Yaz(TEXT("gaz"), Ben.Hiz > 3.f); Dk(0, ETouchType::Began, Nk(-90.f, 1.f)); Y0 = Ben.Yaw; H0 = Ben.Hiz; } break;
	case 4: Dk(0, ETouchType::Moved, Nk(-90.f + FMath::Min(1.f, T / 0.3f) * 67.5f, 1.f + FMath::Min(1.f, T / 0.3f) * 1.6f));   // simidin dışına kayarak çevirir
		if (T >= 0.5f && T - Dt < 0.5f) Foto(TEXT("d2_parmak_disarida"));
		if (Gec(0.8f)) { Yaz(TEXT("disarida_tutar"), FMath::IsNearlyEqual(KvDirAci, 67.5f, 1.f)); Yaz(TEXT("saga_doner"), Donus() > 2.f); Yaz(TEXT("gaz_surer"), Ben.Hiz > H0); H0 = Ben.Hiz; YOk = Donus(); } break;
	case 5: Dk(0, ETouchType::Moved, Fr); if (Gec(0.3f)) { Yaz(TEXT("tutan_parmak_frene_basmaz"), !bKvDokunFren && bKvDokunGaz); Yaz(TEXT("en_cok_135"), FMath::Abs(KvDirAci) <= 135.f); Dk(0, ETouchType::Ended, Fr); } break;
	case 6: if (Gec(0.45f)) { Yaz(TEXT("birakinca_ortalanir"), KvDirAci == 0.f && KvDirPar < 0); Dk(2, ETouchType::Began, Fr); Dk(1, ETouchType::Ended, Gz); H0 = Ben.Hiz; } break;
	case 7: if (Gec(0.8f)) { Yaz(TEXT("fren"), Ben.Hiz < H0 - 1.f); Dk(2, ETouchType::Ended, Fr); Dk(0, ETouchType::Began, Nk(-90.f, 1.f)); } break;
	case 8: Dk(0, ETouchType::Moved, Nk(-90.f - FMath::Min(1.f, T / 0.2f) * 60.f, 1.f)); if (Gec(0.4f)) { Yaz(TEXT("sola"), FMath::IsNearlyEqual(KvDirAci, -60.f, 1.f)); MolaAc(); } break;
	case 9: if (Gec(0.3f)) { Yaz(TEXT("molada_birakir"), KvDirPar < 0 && KvDirAci == 0.f); Dk(0, ETouchType::Ended, O); Bas(80); KvDirTip = 0; Dk(1, ETouchType::Began, Gz); } break;
	case 10: if (Gec(1.5f)) { Y0 = Ben.Yaw; Foto(TEXT("d3_oklar")); Dk(0, ETouchType::Began, DokunR(1, Vp.X, Vp.Y).GetCenter()); } break;
	case 11: if (Gec(0.8f)) { Yaz(TEXT("oklar_calisir"), Donus() > 2.f && !KvTekerVar()); Dk(0, ETouchType::Ended, O); Dk(1, ETouchType::Ended, Gz); KvDirTip = 1; Menuye(); Bas(90); } break;
	case 12: if (Gec(0.4f)) { AyKay = AyKayMax * 0.6f; } break;
	case 13: if (Gec(0.4f)) Foto(TEXT("d4_ayar")); break;
	case 14: if (Gec(0.5f)) { UE_LOG(LogTemp, Warning, TEXT("DIRDENE %s:%s; direksiyonla donus %.1f derece"), bKervan ? TEXT("kervan") : TEXT("istanbul"), *Sn, YOk); FPlatformMisc::RequestExit(false); } break;
	}
}

void ATurHUD::DireksiyonCiz(ATurOyun* O, float Hh)
{
	// Klasik SVG'si (100×100): lastik çember, iki ince halka, üç kol, göbek, üstte sarı işaret, ortada 1923
	const FBox2D R = ATurOyun::DireksiyonR(Hh); const FVector2D C = R.GetCenter(); const float U = R.GetSize().X / 100.f, A = FMath::DegreesToRadians(O->KvDirAci);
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
	Y(TEXT("1923"), C.X, C.Y - Yuk(0.5f, true) * 0.5f, 0.5f, FLinearColor::FromSRGBColor(FColor(243, 211, 90)), true, true, 22.f * U);
}

void ATurHUD::KisaPaneli(ATurOyun* O, float W, float Hh)
{
	// Klasik #kisaD: başlık, yukarıdan güzergâh (sürülen yeşil, aktarma altın, ilerleyen tır), ilerleme, dört özet, not, Yola devam
	float A, B; if (!O->KvKisaPencere(A, B)) { A = 0.f; B = 1.f; } A = O->KvKisaA;
	const FLinearColor Beyaz(1, 1, 1), Sol(0.78f, 0.83f, 0.88f), Altin = FLinearColor::FromSRGBColor(FColor(242, 182, 50)), Yesil = FLinearColor::FromSRGBColor(FColor(111, 211, 138));
	const FTCHARToUTF8 Tip(*O->KvIs); const bool bAgir = KvRapor::Agir(Tip.Get()), bT = O->bTr; const float Km = (B - A) / 1000.f; const int32 Hz = bAgir ? 50 : 70;
	const float Dk = Km / Hz * 60.f, Lt = Km * KvRapor::LitreKm(Tip.Get()), Il = FMath::Clamp(O->KvKisaT / 2.6f, 0.f, 1.f);
	FString Nere, Nereye;
	for (const FKsSatir& R : GKsSatir) if (R.N == O->KvSeferN - 1 && R.Dil == (bT ? 0 : 1)) { const FString Q = KsMetin(R.Deger); if (Q.Split(TEXT(" → "), &Nere, &Nereye)) break; }
	O->DugmeR.Reset(); O->DugmeId.Reset();
	DrawRect(FLinearColor(0.f, 0.03f, 0.08f, 0.6f), 0, 0, W, Hh);
	const bool bEn = W > Hh * 1.5f; const float Pw = FMath::Min(W * 0.94f, 1720.f * S), Px = (W - Pw) * 0.5f, Pad = 30.f * S, Ig = Pw - Pad * 2.f; float Ph = Hh;
	Sigdir(Hh - 16.f * S, [&]() -> float
	{
		const float Py = bOlcum ? 0.f : FMath::Max(8.f * S, (Hh - Ph) * 0.5f);
		DrawRect(FLinearColor(0.02f, 0.05f, 0.045f, 0.95f), Px, Py, Pw, Ph); DrawRect(FLinearColor(0.85f, 0.12f, 0.1f), Px, Py, Pw, 6.f * S);
		float Yk = Py + 18.f * S; const FString Bs = O->T(TEXT("Yol aktarması"), TEXT("Road transfer")), Al = Nere + TEXT(" → ") + Nereye; const float Bg = Gn(Bs, 1.1f, true) + 40.f * S;
		Y(Bs, Px + Pad, Yk, 1.1f, Beyaz, false, true); { const float Ag = FMath::Min(Gn(Al, 0.75f), Ig - Bg); Y(Al, Px + Pw - Pad - Ag, Yk + (Yuk(1.1f, true) - Yuk(0.75f)) * 0.5f, 0.75f, Sol, false, false, Ig - Bg); } Yk += Yuk(1.1f, true) + 12.f * S;
		// harita
		const float Mw = bEn ? Ig * 0.56f : Ig, Mh = Mw * (bEn ? 0.62f : 0.5f), Mx = Px + Pad, My = Yk;
		{
			const FVector2D Hp0(Mx, My); const bool bEski = bAcik; bAcik = false;   // harita her temada koyu (Klasik canvas)
			DrawRect(FLinearColor(0.012f, 0.03f, 0.018f, 1.f), Mx, My, Mw, Mh);
			FVector2D En(1e18, 1e18), Ek(-1e18, -1e18); for (const FTurDugum& D : O->H->Dug) { En = FVector2D::Min(En, D.P); Ek = FVector2D::Max(Ek, D.P); }
			// kuzey yukarı: ekran x = dünya Y, ekran y = -dünya X; güzergâh boyu enine sığsın diye gerekirse yatırılır
			const bool bYat = (Ek.X - En.X) > (Ek.Y - En.Y); const float Gx = bYat ? Ek.X - En.X : Ek.Y - En.Y, Gy = bYat ? Ek.Y - En.Y : Ek.X - En.X, Mp = 56.f * S;
			const float Sc = FMath::Min((Mw - Mp * 2.f) / FMath::Max(1.f, Gx), (Mh - Mp * 2.f) / FMath::Max(1.f, Gy)); const FVector2D Or = Hp0 + FVector2D((Mw - Gx * Sc) * 0.5f, (Mh - Gy * Sc) * 0.5f);
			auto Pr = [&](const FVector2D& P) { return Or + (bYat ? FVector2D(P.X - En.X, P.Y - En.Y) : FVector2D(P.Y - En.Y, Ek.X - P.X)) * Sc; };
			auto Yol = [&](float S0, float S1, const FLinearColor& Rk, float Kl) { FVector2D Q = Pr(O->RotaNokta(S0)); for (float s = S0; s < S1;) { s = FMath::Min(s + 60.f, S1); const FVector2D P = Pr(O->RotaNokta(s)); DrawLine(Q.X, Q.Y, P.X, P.Y, Rk, Kl * S); Q = P; } };
			auto Nk = [&](const FVector2D& P, float R, const FLinearColor& Rk) { if (bOlcum) return; FCanvasNGonItem It(P, FVector2D(R * S), 24, GWhiteTexture, Rk); Canvas->DrawItem(It); };
			const float Son = O->H->DugS.Last();
			if (!bOlcum) { Yol(0.f, Son, FLinearColor::Black, 16.f); Yol(0.f, A, Yesil, 8.f); Yol(A, B, Altin, 8.f); Yol(B, Son, Yesil, 8.f); }
			auto Et = [&](float Sx, const FString& Q)
			{
				const FVector2D P = Pr(O->RotaNokta(Sx)); Nk(P, 13.f, Altin); Nk(P, 9.f, FLinearColor(0.01f, 0.02f, 0.012f)); const float G1 = Gn(Q, 0.7f, true) + 28.f * S, H1 = Yuk(0.7f, true) + 8.f * S;
				const float Bx = FMath::Clamp(P.X - G1 * 0.5f, Mx + 6.f * S, Mx + Mw - G1 - 6.f * S); float By = P.Y - H1 - 20.f * S; if (By < My + 4.f * S) By = P.Y + 20.f * S;
				DrawRect(FLinearColor(0.012f, 0.022f, 0.015f, 0.9f), Bx, By, G1, H1); DrawRect(Altin, Bx, By, 5.f * S, H1); Y(Q, Bx + 16.f * S, By + 4.f * S, 0.7f, Beyaz, false, true);
			};
			Et(0.f, Nere); Et(Son, Nereye);
			const FVector2D Tp = Pr(O->RotaNokta(FMath::Lerp(A, B, Il * Il * (3.f - 2.f * Il)))); Nk(Tp, 17.f, FLinearColor(1.f, 0.93f, 0.7f)); Nk(Tp, 9.f, FLinearColor(0.65f, 0.01f, 0.015f)); bAcik = bEski;
		}
		// özet: geniş ekranda haritanın sağında, dar ekranda altında
		const float Sx = bEn ? Mx + Mw + 24.f * S : Mx, Sw = bEn ? Ig - Mw - 24.f * S : Ig; float Sy = bEn ? My : My + Mh + 14.f * S;
		DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), Sx, Sy, Sw, 10.f * S); if (Il > 0.f) DrawRect(Altin, Sx, Sy, Sw * Il, 10.f * S); Sy += 22.f * S;
		auto Say = [&](float V) { return ATurOyun::KvTl(V).Replace(TEXT(" TL"), TEXT("")); };
		const FString Kt[4][2] = { { O->T(TEXT("Atlanan yol"), TEXT("Road skipped")), Say(Km) + TEXT(" km") }, { O->T(TEXT("Yasal hız"), TEXT("Legal speed")), FString::Printf(TEXT("%d %s"), Hz, *O->T(TEXT("km/sa"), TEXT("km/h"))) },
			{ O->T(TEXT("Sürüş süresi"), TEXT("Driving time")), FString::Printf(TEXT("%d %s %02d %s"), (int32)Dk / 60, *O->T(TEXT("sa"), TEXT("h")), FMath::RoundToInt(FMath::Fmod(Dk, 60.f)), *O->T(TEXT("dk"), TEXT("min"))) }, { O->T(TEXT("Motorin"), TEXT("Diesel")), Say(Lt) + TEXT(" L · ") + ATurOyun::KvTl(Lt * KvRapor::DizelTl) } };
		const float Kg = (Sw - 12.f * S) * 0.5f, Kh = Yuk(0.65f) + Yuk(0.9f, true) + 16.f * S;
		for (int32 k = 0; k < 4; ++k)
		{
			const float X = Sx + (k & 1) * (Kg + 12.f * S), Y0 = Sy + (k / 2) * (Kh + 12.f * S);
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.07f), X, Y0, Kg, Kh); DrawRect(Altin, X, Y0, 5.f * S, Kh);
			Y(Kt[k][0], X + 18.f * S, Y0 + 6.f * S, 0.65f, Sol, false, false, Kg - 28.f * S); Y(Kt[k][1], X + 18.f * S, Y0 + 6.f * S + Yuk(0.65f), 0.9f, Beyaz, false, true, Kg - 28.f * S);
		}
		Sy += (Kh + 12.f * S) * 2.f;
		Sy = Metin((bAgir ? O->T(TEXT("Özel izinli ağır yük: refakatle en çok 50 km/sa"), TEXT("Special-permit heavy load: at most 50 km/h with escort")) : O->T(TEXT("Tır köy ve il yolunda en çok 70 km/sa"), TEXT("Trucks on rural roads: at most 70 km/h"))) + TEXT(" · ") + O->T(TEXT("Mola gerekmedi"), TEXT("No break needed")), Sx, Sy, Sw, 0.65f, Beyaz) + 6.f * S;
		Sy = Metin(O->T(TEXT("Kısa sefer: limandan çıkış ve sahaya varış sürülür, aradaki gerçek yol bu ekranla geçilir. Ayarlar › Sefer uzunluğu › Tam ile bütün yolu sürebilirsin."),
			TEXT("Short trip: you drive out of the port and up to the site; the real road in between is covered by this screen. Settings › Trip length › Full lets you drive all of it.")), Sx, Sy, Sw, 0.65f, Sol) + 14.f * S;
		Yk = bEn ? FMath::Max(My + Mh, Sy) + 14.f * S : Sy; const float Dh = DugY(74.f, 0.9f);
		// Mola düğmesi bu ekranda da var: sürüş ekranının II düğmesi panelin altında kalıyor
		const FString Ml = O->T(TEXT("Mola"), TEXT("Pause")); const float Mg = Gn(Ml, 0.9f, true) + 60.f * S, Ax = Mx + Mg + 16.f * S, Ag2 = Ig - Mg - 16.f * S;
		D(O, 85, Mx, Yk, Mg, Dh, Ml, false, 0.9f);
		if (Il >= 1.f) D(O, 121, Ax, Yk, Ag2, Dh, O->T(TEXT("YOLA DEVAM"), TEXT("CONTINUE")), true, 0.9f);
		else { DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), Ax, Yk, Ag2, Dh); Y(O->T(TEXT("Yolda…"), TEXT("On the road…")), Ax + Ag2 * 0.5f, Yk + (Dh - Yuk(0.9f, true)) * 0.5f, 0.9f, Sol, true, true); }
		Yk += Dh + 18.f * S; if (bOlcum) Ph = Yk;
		return Yk;
	});
}
