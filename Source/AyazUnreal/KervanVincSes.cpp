// Kervan Yolu: vinç ve liman bariyeri sesleri (G127: eylem başına en az iki kayıt, perde ±%6, aynı kayıt art arda çalmaz).
// Kayıtlar CC0 kaynaklardan türetildi: Tools/Art/Ses/LISANSLAR-SES.md
#include "Tur.h"
#include "AyazGame.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

void ATurOyun::KvVincSesYukle()
{
	static const TCHAR* Ad[4] = { TEXT("bariyer"), TEXT("vinckalk"), TEXT("vincotur"), TEXT("vinc") };
	TArray<USoundBase*>* Dz[4] = { &KvBariyerS, &KvVincKalkS, &KvVincOturS, &KvVincMotorS };
	for (int32 a = 0; a < 4; ++a)
	{
		if (Dz[a]->Num()) continue;
		for (int32 k = 1; k <= 2; ++k)
			if (USoundWave* W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Gen/Ses/Ses_%s%d.Ses_%s%d"), Ad[a], k, Ad[a], k))) { if (a == 3) W->bLooping = true; Dz[a]->Add(W); }
	}
}

void ATurOyun::KvVincSes(int32 Olay)
{
	// 0 bariyer kalkar, 1 yük askıya alınır, 2 yük oturur
	KvVincSesYukle();
	const TArray<USoundBase*>& S = Olay == 0 ? KvBariyerS : Olay == 1 ? KvVincKalkS : KvVincOturS;
	static const float Dz[3] = { 0.55f, 0.6f, 0.8f }; Olay = FMath::Clamp(Olay, 0, 2);
	++KvVincSesN[Olay];
	if (S.Num() && Efk()) UGameplayStatics::PlaySound2D(this, S[KvVincSesI++ % S.Num()], Dz[Olay], FMath::FRandRange(0.94f, 1.06f));
	if (bOto) UE_LOG(LogTemp, Warning, TEXT("KERVAN tam vinc sesi: olay %d, kayit %d (2 olmali), calis %d"), Olay, S.Num(), KvVincSesN[Olay]);
}

void ATurOyun::KvVincSesTick(float Dt)
{
	// vinç motoru: indirme ya da montaj sürerken rölanti, yük hareket ederken devir yükselir; molada ve raporda susar
	const bool bVar = bKervan && bKvIndir && Faz == ETurFaz::Oyun && Mola == 0 && Efk();
	if (!bVar && !KvVincSesA) return;
	if (bVar && !KvVincSesA)
	{
		KvVincSesYukle();
		if (!KvVincMotorS.Num()) return;
		KvVincSesA = UGameplayStatics::CreateSound2D(this, KvVincMotorS[KvVincSesI++ % KvVincMotorS.Num()], 1.f, 1.f, 0.f, nullptr, false, false);
		if (!KvVincSesA) return;
		KvVincSesP = KvIndirP; KvVincSesV = 0.f; KvVincSesD = 0.f; KvVincSesK = FMath::FRandRange(0.97f, 1.03f);
		KvVincSesA->SetVolumeMultiplier(0.01f); KvVincSesA->Play();
		if (bOto) UE_LOG(LogTemp, Warning, TEXT("KERVAN tam vinc motoru: basladi, kayit %d (2 olmali)"), KvVincMotorS.Num());
	}
	const bool bYuk = bVar && KvIndirP > KvVincSesP + 1e-5f; KvVincSesP = KvIndirP;
	KvVincSesD = FMath::FInterpTo(KvVincSesD, bYuk ? 1.f : 0.f, Dt, bYuk ? 3.5f : 2.f);
	KvVincSesV = FMath::FInterpConstantTo(KvVincSesV, bVar ? 0.3f + 0.3f * KvVincSesD : 0.f, Dt, 0.9f);
	KvVincSesA->SetVolumeMultiplier(FMath::Max(0.001f, KvVincSesV)); KvVincSesA->SetPitchMultiplier(KvVincSesK * (0.88f + 0.27f * KvVincSesD));
	if (!bVar && KvVincSesV <= 0.f) { KvVincSesA->Stop(); KvVincSesA->DestroyComponent(); KvVincSesA = nullptr; if (bOto) UE_LOG(LogTemp, Warning, TEXT("KERVAN tam vinc motoru: sustu")); }
}
