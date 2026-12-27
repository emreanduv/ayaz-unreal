// Kervan Yolu denemeleri (oyuncu görmez): -KvDugmeDene sürüş ekranını her dil, yazı boyu, direksiyon türü ve düğme yazısıyla gezer; çakışma "YAZI SORUN" diye günlüğe düşer.
#include "Tur.h"
#include "KervanRapor.h"

void ATurOyun::DugmeDene()
{
	static int32 N = -3, Kare = 0; if (OtoT < 2.f || ++Kare % 3) return;
	if (static const bool bAy = FParse::Param(FCommandLine::Get(), TEXT("KvAyarKaydir")); bAy)
	{
		// Ayarlar listesi baştan sona 9 piksel adımla kayar, beş yazı boyu ve iki dil; 44 noktadan küçük dokunma alanı BoyBak'ta "YAZI SORUN" diye düşer
		static int32 A = 0, Say = 0; static float Kay = 0.f;
		if (Mola != 2) { Bas(1); Bas(90); return; }
		if (A >= 10) { UE_LOG(LogTemp, Warning, TEXT("AYARKAYDIR bitti: %d konum, listeden tasan %d (0 olmali)"), Say, AyTasan); FPlatformMisc::RequestExit(false, TEXT("ayarkaydir")); return; }
		YaziB = A % 5; bTr = A < 5; AyKay = Kay; ++Say; Kay += 9.f;
		if (Kay == 45.f) Foto(*FString::Printf(TEXT("ayar_y%d_%s"), YaziB, bTr ? TEXT("tr") : TEXT("en")));
		if (Kay > AyKayMax + 9.f && Kay > 60.f) { Kay = 0.f; ++A; }
		return;
	}
	if (N == -3)
	{
		Bas(1); KvBoy = 1; KvSeferBaslat(2); KvSpanzet(); bKvBagli = true; KvPst = 3; ++N; return;
	}
	if (N == -2)
	{
		// viraj anonsları: yol 2 m adımla taranır; gerçek viraj (kesintisiz dönüşün en keskin 60 m'si) ile söylenen karşılaştırılır
		auto Yon = [&](float Sx) { const FVector2D D = RotaNokta(Sx + 6.6f) - RotaNokta(Sx); return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); };
		struct FVir { float S, E, P, D; int32 Soy; float Ss; }; TArray<FVir> V; const float Son = H->DugS.Last(); int32 Yn = 0;
		for (float s = 150.f; s + 67.f < Son; s += 5.f)
		{
			const float d = FMath::FindDeltaAngleDegrees(Yon(s), Yon(s + 60.f)); const int32 Y1 = FMath::Abs(d) > 40.1f ? (d > 0.f ? 1 : -1) : 0;
			if (Y1 && Y1 != Yn) V.Add({ s, s, s, 0.f, 0, 0.f }); Yn = Y1;
			if (Y1) { FVir& Q = V.Last(); Q.E = s; if (FMath::Abs(d) > Q.D) { Q.D = FMath::Abs(d); Q.P = s; } }
		}
		// sürüş gibi: 30, 50 ve 80 km/sa; anons 4 sn sürer, o sırada telsiz meşgul. Dar viraj hep söylenmeli, öteki ya en az 150 m önceden ya hiç
		for (const float Kmh : { 30.f, 50.f, 80.f })
		{
			for (FVir& Q : V) Q.Soy = 0;
			float Vb = -1e9f, Mesgul = 0.f; int32 Az = 0, Dar = 0, DarSus = 0, Sus = 0, Gec = 0, Bos = 0, Say = 0; const float Ad = Kmh / 3.6f * 0.2f;
			for (float s = 0.f; s < Son; s += Ad)
			{
				Mesgul -= 0.2f; float D, Ds; const int32 K = KvVirajKarar(s, Vb, true, Mesgul > 0.f, D, Ds); if (!K) continue; ++Say; Mesgul = 4.f;
				bool bVar = false; for (FVir& Q : V) if (Q.E >= s && Q.S <= Vb + 6.f && !Q.Soy) { Q.Soy = K; Q.Ss = s; bVar = true; if (K == 1 && Q.S < s + 144.f) { ++Gec; UE_LOG(LogTemp, Warning, TEXT("VIRAJ GEC: viraj %.0f, tir %.0f"), Q.S, s); } }
				if (!bVar) ++Bos;
			}
			for (const FVir& Q : V)
			{
				const bool bD = Q.D > 71.6f; Dar += bD; DarSus += bD && !Q.Soy; Az += bD && Q.Soy == 1; Sus += !bD && !Q.Soy;
				UE_LOG(LogTemp, Warning, TEXT("VIRAJ %.0f km/sa S %.0f-%.0f, en keskin %.0f'de %.0f derece%s: %s"), Kmh, Q.S, Q.E, Q.P, Q.D, bD ? TEXT(" DAR") : TEXT(""), Q.Soy ? *FString::Printf(TEXT("tir S %.0f'de %s"), Q.Ss, Q.Soy == 2 ? TEXT("dar viraj") : TEXT("viraj")) : TEXT("sustu"));
			}
			UE_LOG(LogTemp, Warning, TEXT("VIRAJ ozet %.0f km/sa: %d viraj, %d dar, %d anons; dar sustu %d, dar virajin %d tanesine siradan dendi, gec anons %d, yersiz %d (dordu de 0 olmali); siradan sustu %d"), Kmh, V.Num(), Dar, Say, DarSus, Az, Gec, Bos, Sus);
		}
		++N; return;
	}
	if (N == -1) { ++N; }
	Mola = 0; Faz = ETurFaz::Oyun; Ben.V = FVector2D::ZeroVector; Ben.Hiz = 0.f;
	const int32 Mn = KvDeneMetin().Num() + 1, Dur = N % Mn, Yz = N / Mn % 5, Dl = N / (Mn * 5) % 2, Tk = N / (Mn * 10) % 2;
	if (N >= Mn * 20) { UE_LOG(LogTemp, Warning, TEXT("DUGMEDENE bitti: %d durum"), N); FPlatformMisc::RequestExit(false, TEXT("dugmedene")); return; }
	bTr = Dl == 0; YaziB = Yz; KvDirTip = Tk ? 0 : 1; bKvBagli = true; KvHasar = 9.5f; KanatHasar = 12;
	Altyazi = T(TEXT("Hızın sınırın üstünde, yavaşla. Yük ağır, duruş mesafen uzun."), TEXT("You are above the limit, slow down. The load is heavy and your stopping distance is long.")); AltyaziT = 5.f; RadyoYazi = 5.f; KvSabit = 80.f / 3.6f; KvLimit = 30;
	KvToastGoster(T(TEXT("Yük kaydı! Hasar %9,5. Virajlara yavaş gir."), TEXT("Load shifted! Damage 9.5%. Take the bends slowly.")), FLinearColor(1.f, 0.5f, 0.45f), 5.f);
	if (Dur < Mn - 1) { if (bKvDrone) KvDroneSifirla(); KvZor = KvDeneMetin()[Dur]; } else { KvZor.Reset(); if (!bKvDrone) KvDroneBasla(); }
	if ((Yz == 0 || Yz == 4) && (Dur == 2 || Dur == 5 || Dur == Mn - 1)) Foto(*FString::Printf(TEXT("d_%s_y%d_%s_%d"), Tk ? TEXT("ok") : TEXT("dir"), Yz, bTr ? TEXT("tr") : TEXT("en"), Dur));
	++N;
}
