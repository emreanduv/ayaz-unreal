// Gece ışığı: sokak lambalarının altındaki ışık (Klasik js/yolkenari.js ışık havuzu) ve -KvGeceFoto denemesi
#include "Tur.h"
#include "Components/SpotLightComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformMisc.h"

// Haritadaki her lambaya ışık koymak telefonu yorar: kameraya en yakın lambaların altına az sayıda gölgesiz ışık taşınır.
// Yer değiştiren ışık göz almasın diye her ışık yerine geçince yavaşça açılır; en uzaktakiler kısıktır.
void ATurHarita::LambaIsikGuncelle(float Dt)
{
	static const bool bKapa = FParse::Param(FCommandLine::Get(), TEXT("KvLambasiz"));   // deneme: hız karşılaştırması
	const bool bYan = GeceSaat != 0 && LambaYer.Num() > 0 && !bKapa;
	if (!bYan) { for (USpotLightComponent* L : LambaL) if (L && L->IsVisible()) L->SetVisibility(false); LambaAt.Init(-1, LambaL.Num()); return; }
	constexpr bool bMob = PLATFORM_IOS || PLATFORM_ANDROID; constexpr int32 N = bMob ? 5 : 12; constexpr float Uzak = bMob ? 90.f : 170.f;
	const int32 Yanan = LambaKademe <= 1 ? (bMob ? 2 : 5) : N;   // Grafik Düşük: daha az ışık
	if (!LambaL.Num())
	{
		for (int32 i = 0; i < N; ++i)
		{
			USpotLightComponent* L = NewObject<USpotLightComponent>(G);
			L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(G->Root); L->SetIntensityUnits(ELightUnits::Candelas);
			L->SetIntensity(0.f); L->SetAttenuationRadius(1700.f); L->SetInnerConeAngle(30.f); L->SetOuterConeAngle(68.f);
			L->SetLightColor(FLinearColor(1.f, 0.8f, 0.52f)); L->SetCastShadows(false); L->SetVisibility(false); L->RegisterComponent();
			L->SetWorldRotation(FRotator(-90.f, 0.f, 0.f)); LambaL.Add(L);
		}
		LambaAt.Init(-1, N); LambaGuc.Init(0.f, N); LambaSon.Init(false, N);
	}
	const APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC || !PC->PlayerCameraManager) return;
	const FVector Kc = PC->PlayerCameraManager->GetCameraLocation(); const FVector2D K(Kc.X / 100.f, Kc.Y / 100.f), Y(PC->PlayerCameraManager->GetCameraRotation().Vector());
	if ((LambaBek -= Dt) <= 0.f)
	{
		LambaBek = 0.25f;
		TArray<TPair<float, int32>> A;
		for (int32 i = 0; i < LambaYer.Num(); ++i)
		{
			const FVector2D V(LambaYer[i].X - K.X, LambaYer[i].Y - K.Y); const float U = V.Size(); if (U > Uzak) continue;
			A.Emplace(U + (FVector2D::DotProduct(V, Y) < -12.f ? 1000.f : 0.f), i);   // arkadaki en son
		}
		A.Sort([](const TPair<float, int32>& a, const TPair<float, int32>& b) { return a.Key < b.Key; });
		TArray<int32> Ist; for (int32 i = 0; i < FMath::Min(Yanan, A.Num()); ++i) Ist.Add(A[i].Value);
		for (int32 l = 0; l < LambaAt.Num(); ++l) if (LambaAt[l] >= 0) { const int32 S = Ist.Find(LambaAt[l]); LambaSon[l] = S == INDEX_NONE; if (S != INDEX_NONE) Ist.RemoveAt(S); }   // yanan yerinde kalır, seçimden çıkan önce kısılır
		int32 Dolu = 0; for (int32 At : LambaAt) Dolu += At >= 0;
		for (int32 l = 0; l < LambaAt.Num(); ++l) if (LambaAt[l] < 0 && Ist.Num() && Dolu < Yanan) { ++Dolu; LambaAt[l] = Ist[0]; Ist.RemoveAt(0); LambaGuc[l] = 0.f; LambaSon[l] = false; LambaL[l]->SetWorldLocation(LambaYer[LambaAt[l]] * 100.f); }
	}
	static const bool bOlc = FParse::Param(FCommandLine::Get(), TEXT("KvLambaOlc")); static TArray<float> Eski; static float OlcT = 0.f, EnHizli = 0.f; static int32 EnCok = 0; if (bOlc) Eski = LambaGuc;
	const float Tam = GeceSaat == 2 ? LambaCd : LambaCd * 0.05f;   // gün batımında zemin aydınlık, ışık yalnız belli olur
	for (int32 l = 0; l < LambaL.Num(); ++l)
	{
		const bool bVar = LambaAt[l] >= 0; float Hedef = 0.f;
		if (bVar && !LambaSon[l]) { const FVector& P = LambaYer[LambaAt[l]]; Hedef = FMath::Clamp((Uzak - FVector2D::Distance(FVector2D(P.X, P.Y), K)) / (Uzak * 0.3f), 0.f, 1.f); }
		LambaGuc[l] = bVar ? FMath::FInterpConstantTo(LambaGuc[l], Hedef, Dt, 2.5f) : 0.f;
		if (bVar && LambaSon[l] && LambaGuc[l] <= 0.f) LambaAt[l] = -1;   // söndü, yeri boşaldı
		if (LambaL[l]->IsVisible() != (LambaGuc[l] > 0.01f)) LambaL[l]->SetVisibility(LambaGuc[l] > 0.01f);
		LambaL[l]->SetIntensity(Tam * LambaGuc[l]);
	}
	if (bOlc)   // deneme: sürüşte en hızlı kısılma (1 = tam ışığın bir saniyede sönmesi) ve aynı anda yanan ışık
	{
		int32 Yk = 0; for (int32 l = 0; l < LambaL.Num(); ++l) { Yk += LambaL[l]->IsVisible(); if (Eski.IsValidIndex(l) && Dt > 0.f) EnHizli = FMath::Max(EnHizli, (Eski[l] - LambaGuc[l]) / Dt); }
		EnCok = FMath::Max(EnCok, Yk); if ((OlcT += Dt) > 4.f) { OlcT = 0.f; UE_LOG(LogTemp, Warning, TEXT("LAMBAOLC kademe %d: en cok %d isik, en hizli kisilma %.1f/sn"), LambaKademe, EnCok, EnHizli); }
	}
}

// -KvGeceFoto: iki bölümde de yolun dört yerinden gece, birinden gün batımı ve öğle karesi (kamera aracın arkasında)
void ATurOyun::GeceFoto(float Dt)
{
	static float T = 0.f; static int32 Adim = 0; T += Dt;
	struct FK { float Yer; int32 Sa; }; static const FK K[] = { { 0.06f, 2 }, { 0.28f, 2 }, { 0.52f, 2 }, { 0.8f, 2 }, { 0.28f, 1 }, { 0.28f, 0 } };
	const int32 N = UE_ARRAY_COUNT(K), i = Adim / 3;
	if (static const bool bLm = FParse::Param(FCommandLine::Get(), TEXT("KvLambaMola")); bLm && Adim >= 1)
	{
		// lambalı yolda 150 m öteye geçer, eski lambalar kısılmaya başlayınca molayı açar: molada yarı yanık lamba kalmamalı
		static float Lt = 0.f; static int32 Ls = 0, On = 0; Lt += Dt;
		auto Yarim = [this]() { int32 Y = 0; for (int32 l = 0; l < H->LambaGuc.Num(); ++l) Y += H->LambaSon[l] && H->LambaGuc[l] > 0.f; return Y; };
		if (Ls == 0 && Lt > 3.f) { const float Ya = FMath::DegreesToRadians(Ben.Yaw); Ben.P += FVector2D(FMath::Cos(Ya), FMath::Sin(Ya)) * 150.f; KameraOtur(); Ls = 1; Lt = 0.f; }
		else if (Ls == 1 && (Yarim() > 0 || Lt > 2.f)) { On = Yarim(); Mola = 1; Ls = 2; Lt = 0.f; }
		else if (Ls == 2 && Lt > 1.5f) { UE_LOG(LogTemp, Warning, TEXT("LAMBAMOLA mola acilirken sonmekte olan %d, 1,5 sn sonra %d (0 olmali)"), On, Yarim()); FPlatformMisc::RequestExit(false, TEXT("lambamola")); }
		return;
	}
	if (i >= N) { if (T > 1.f) FPlatformMisc::RequestExit(false, TEXT("gecefoto")); return; }
	if (Adim % 3 == 0)
	{
		if (Adim == 0) { if (T < 3.f) return; if (int32 Gr = 0; FParse::Value(FCommandLine::Get(), TEXT("KvGrafik="), Gr)) { GrafikB = FMath::Clamp(Gr, 0, 3); GrafikUygula(); } Bas(1); if (bKervan) { KvSeferBaslat(1); KvSpanzet(); } else { Mod = 0; Basla(); } }
		Saat = K[i].Sa; H->SaatAyarla(Saat); for (ATurArac* A : Tumu) if (A) A->FarAyar(Saat);
		if (bKervan) TanGit(FMath::RoundToInt(K[i].Yer * (H->Dug.Num() - 1)));
		else   // İstanbul'da düğümler rota değil: en çok lambalı, birbirinden uzak yollar
		{
			static TArray<int32> Yl;
			if (!Yl.Num())
			{
				TArray<TPair<int32, int32>> A;
				for (int32 y = 0; y < H->Yol.Num(); ++y) { const FTurYol& Y = H->Yol[y]; const FVector2D C = H->Dug[Y.A].P + Y.Dir * (Y.Len * 0.5f); int32 S = 0; for (const FVector& L : H->LambaYer) S += FVector2D::Distance(FVector2D(L.X, L.Y), C) < 80.f; A.Emplace(S, y); }
				A.StableSort([](const TPair<int32, int32>& a, const TPair<int32, int32>& b) { return a.Key > b.Key; });
				for (const auto& Q : A) { bool bYak = false; for (int32 o : Yl) bYak |= FVector2D::Distance(H->Dug[H->Yol[o].A].P, H->Dug[H->Yol[Q.Value].A].P) < 500.f; if (!bYak) Yl.Add(Q.Value); if (Yl.Num() >= 4) break; }
				UE_LOG(LogTemp, Warning, TEXT("GECE: %d lamba"), H->LambaYer.Num());
			}
			const FTurYol& Y = H->Yol[Yl[(i < 4 ? i : 1) % Yl.Num()]]; Ben.P = H->Dug[Y.A].P + Y.Dir * (Y.Len * 0.4f) + FVector2D(-Y.Dir.Y, Y.Dir.X) * 2.3f; Ben.Yaw = FMath::RadiansToDegrees(FMath::Atan2(Y.Dir.Y, Y.Dir.X)); Ben.Rota.Reset();
		}
		Ben.V = FVector2D::ZeroVector; ++Adim; T = 0.f;
	}
	else if (Adim % 3 == 1)
	{
		static int32 Kr = 0; static double T0 = 0.; Ben.V = FVector2D::ZeroVector;
		// -KvLambaOlc: lambalı yolda 20 m/sn ile gider, yarıda geri döner; arkada kalan lambalar değişir
		static const bool bOlc = FParse::Param(FCommandLine::Get(), TEXT("KvLambaOlc"));
		if (bOlc && !bKervan) { static int32 DonA = -1; if (T > 2.f && DonA != Adim) { DonA = Adim; Ben.Yaw += 180.f; } const float Ya = FMath::DegreesToRadians(Ben.Yaw); Ben.P += FVector2D(FMath::Cos(Ya), FMath::Sin(Ya)) * 20.f * Dt; }
		if (T < 1.5f) { Kr = 0; T0 = FPlatformTime::Seconds(); } else ++Kr;
		if (T > 4.f)
		{
			int32 Yk = 0; for (const USpotLightComponent* L : H->LambaL) Yk += L && L->IsVisible();
			UE_LOG(LogTemp, Warning, TEXT("GECE yer %d saat %d: %d lamba isigi, %.1f kare/sn"), i, Saat, Yk, Kr / FMath::Max(0.001, FPlatformTime::Seconds() - T0));
			Foto(*FString::Printf(TEXT("gece_%d_saat%d"), i, Saat)); ++Adim; T = 0.f;
		}
	}
	else if (T > 0.6f) { ++Adim; T = 0.f; }
}
