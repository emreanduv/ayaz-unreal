// Kervan Yolu denemeleri (oyuncu görmez): -KvDugmeDene sürüş ekranını her dil, yazı boyu, direksiyon türü ve düğme yazısıyla gezer; çakışma "YAZI SORUN" diye günlüğe düşer.
#include "Tur.h"
#include "KervanRapor.h"

void ATurOyun::DugmeDene()
{
	static int32 N = -3, Kare = 0; if (OtoT < 2.f || ++Kare % 3) return;
	if (N == -3)
	{
		Bas(1); KvBoy = 1; KvSeferBaslat(2); KvSpanzet(); bKvBagli = true; KvPst = 3; ++N; return;
	}
	if (N == -2)
	{
		// viraj anonsları: yol 2 m adımla taranır; gerçek viraj (kesintisiz dönüşün en keskin 60 m'si) ile söylenen karşılaştırılır
		auto Yon = [&](float Sx) { const FVector2D D = RotaNokta(Sx + 6.6f) - RotaNokta(Sx); return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); };
		struct FVir { float S, E, P, D; int32 Soy; float Sd, Ss; }; TArray<FVir> V; const float Son = H->DugS.Last(); int32 Yn = 0;
		for (float s = 150.f; s + 67.f < Son; s += 5.f)
		{
			const float d = FMath::FindDeltaAngleDegrees(Yon(s), Yon(s + 60.f)); const int32 Y1 = FMath::Abs(d) > 40.1f ? (d > 0.f ? 1 : -1) : 0;
			if (Y1 && Y1 != Yn) V.Add({ s, s, s, 0.f, 0, 0.f, 0.f }); Yn = Y1;
			if (Y1) { FVir& Q = V.Last(); Q.E = s; if (FMath::Abs(d) > Q.D) { Q.D = FMath::Abs(d); Q.P = s; } }
		}
		float Vb = -1e9f; int32 Bos = 0, Az = 0, Dar = 0;
		for (float s = 0.f; s < Son; s += 2.f)
		{
			float Ds, Be; const float D = KvVirajBak(s, Vb, Ds, Be); if (D <= 40.1f) continue; Vb = Be; for (FVir& Q : V) if (Q.S < Be + 1.f && Q.E > s + 145.f && !Q.Soy && FMath::Abs(Ds - Q.P) > 21.f) { ++Q.Soy; Q.Sd = D; Q.Ss = s; }   // aynı anonsa giren komşu
			FVir* En = nullptr; for (FVir& Q : V) if (Ds > Q.S - 20.f && Ds < Q.E + 20.f && (!En || FMath::Abs(Ds - Q.P) < FMath::Abs(Ds - En->P))) En = &Q;
			if (En) { ++En->Soy; En->Sd = FMath::Max(En->Sd, D); En->Ss = s; } else ++Bos;
		}
		for (const FVir& Q : V) { if (Q.Soy && Q.D > 71.6f && Q.Sd <= 71.6f) ++Az; Dar += Q.D > 71.6f; UE_LOG(LogTemp, Warning, TEXT("VIRAJ S %.0f-%.0f, en keskin %.0f'de %.0f derece%s: %d kez, tir S %.0f'de %.0f derece diye soylendi"), Q.S, Q.E, Q.P, Q.D, Q.D > 71.6f ? TEXT(" DAR") : TEXT(""), Q.Soy, Q.Ss, Q.Sd); }
		UE_LOG(LogTemp, Warning, TEXT("VIRAJ ozet: %d viraj, %d dar; dar virajin %d tanesine siradan viraj dendi, yersiz anons %d"), V.Num(), Dar, Az, Bos); ++N; return;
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
