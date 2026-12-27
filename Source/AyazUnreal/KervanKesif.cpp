// Kervan Yolu: güzergâhı drone ile keşfet (Klasik js/genis.js EXT.kesif). Sefer evrakındaki düğmeyle açılır: kamera yolu baştan sona 15 sn'de uçar,
// önemli noktalar etiketlenir ve mini haritada kalır. Klasik'teki enerji hattı, kantar, akaryakıt, zincir ve çamur noktaları Modern haritada yok; onlar gelince eklenir.
#include "Tur.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

static constexpr float GAdim = 2.2f, GKesSure = 15.f;   // Klasik rota adımı (m), uçuş (sn)

FString ATurOyun::KvKesifAd(int32 Tur) const
{
	return Tur == 0 ? T(TEXT("KESKİN VİRAJ"), TEXT("SHARP BEND")) : Tur == 1 ? T(TEXT("KÖY · DAR SOKAK"), TEXT("VILLAGE · NARROW STREET")) : T(TEXT("SAHA"), TEXT("SITE"));
}

FLinearColor ATurOyun::KvKesifRenk(int32 Tur)
{
	return FLinearColor::FromSRGBColor(Tur == 0 ? FColor(0xff, 0xb2, 0x1a) : Tur == 1 ? FColor(0xff, 0x7a, 0x3d) : FColor(0x6d, 0xff, 0x8c));
}

void ATurOyun::KvKesifNoktalar()
{
	KvKes.Reset();
	if (!H || H->DugS.Num() < 2) return;
	const float Son = H->DugS.Last();
	auto Ekle = [&](int32 Tur, float Sx) { FKvKesif N; N.Tur = Tur; N.S = Sx; N.P = RotaNokta(Sx); N.Z = H->Z(N.P); KvKes.Add(N); };
	// Klasik bendsKur: 20 adım önce ve sonraki kirişlerin açısı 0,32 rad'ı geçen, birbirinden 70 adımdan uzak en sert beş viraj
	TArray<FVector2D> Vr; TArray<float> Sec;
	for (float Sx = 40.f * GAdim; Sx < Son - 25.f * GAdim; Sx += GAdim)
	{
		const FVector2D A = RotaNokta(Sx) - RotaNokta(Sx - 20.f * GAdim), B = RotaNokta(Sx + 20.f * GAdim) - RotaNokta(Sx);
		const float D = FMath::Abs(FMath::Atan2(A.X * B.Y - A.Y * B.X, FVector2D::DotProduct(A, B)));
		if (D > 0.32f) Vr.Add(FVector2D(D, Sx));
	}
	Vr.Sort([](const FVector2D& A, const FVector2D& B) { return A.X > B.X; });
	for (const FVector2D& V : Vr)
	{
		if (Sec.Num() >= 5) break;
		bool bUzak = true; for (float Q : Sec) bUzak &= FMath::Abs(Q - V.Y) > 70.f * GAdim;
		if (bUzak) { Sec.Add(V.Y); Ekle(0, V.Y); }
	}
	// köy: liman kesiminden (ilk 99 m) sonra sınırın 30'a indiği ilk yer
	for (const FVector2D& Q : H->KvLimS) if (Q.X > 99.f && Q.X < Son - 120.f && Q.Y <= 30.f) { Ekle(1, Q.X); break; }
	Ekle(2, Son);
	KvKes.Sort([](const FKvKesif& A, const FKvKesif& B) { return A.S < B.S; });
}

void ATurOyun::KvKesifBasla()
{
	if (!bKvBelge || bKvKesif || bKvKesOk || !H || H->DugS.Num() < 2) return;
	KvKesifNoktalar();
	UWorld* Wd = GetWorld();
	if (!KvDroneKam && Wd)
	{
		KvDroneKam = Wd->SpawnActor<ACameraActor>(FVector::ZeroVector, FRotator::ZeroRotator);
		if (KvDroneKam && KvDroneKam->GetCameraComponent()) { KvDroneKam->GetCameraComponent()->SetFieldOfView(76.f); KvDroneKam->GetCameraComponent()->bConstrainAspectRatio = false; }
	}
	if (!KvDroneKam) return;
	if (UCameraComponent* K = KvDroneKam->GetCameraComponent()) { K->PostProcessSettings.bOverride_MotionBlurAmount = true; K->PostProcessSettings.MotionBlurAmount = 0.f; }   // 940 m/sn: bulanıklık yolu okutmaz
	KvSesYukle();
	bKvBelge = false; bKvKesif = true; KvKesT = 0.f;
	KvKesifTick(0.f);
	if (APlayerController* PC = Wd->GetFirstPlayerController()) { PC->SetViewTarget(KvDroneKam); PC->bShowMouseCursor = true; }
	KameraKes();
	if (bOto) { FString D; for (const FKvKesif& N : KvKes) D += FString::Printf(TEXT(" %d:%.0f"), N.Tur, N.S); UE_LOG(LogTemp, Warning, TEXT("KERVAN kesif basladi: %d nokta%s"), KvKes.Num(), *D); }
}

void ATurOyun::KvKesifTick(float Dt)
{
	if (!bKvKesif) return;
	KvKesT += Dt;
	const float Son = H->DugS.Last(), Sx = Son * FMath::Min(1.f, KvKesT / GKesSure);
	// Klasik: 30 adım geriden, yolun 48 m üstünden, 12 adım ileriye bakar; burada 60 adım: bizim düşey açı dar, etiketler kadrajda kalsın. Rota köşeli olduğundan bakış ve yer kısa bir pencerede ortalanır
	auto Ort = [&](float S0) { FVector2D T0 = FVector2D::ZeroVector; float Zt = 0.f; for (int32 k = -4; k <= 4; ++k) { const FVector2D Q = RotaNokta(FMath::Clamp(S0 + k * 20.f, 0.f, Son)); T0 += Q; Zt += H->Z(Q); } return FVector(T0.X / 9.f, T0.Y / 9.f, Zt / 9.f); };
	const FVector A = Ort(Sx - 30.f * GAdim), B = Ort(Sx + 60.f * GAdim);
	FVector Cp(A.X, A.Y, FMath::Max(A.Z + 48.f, H->Arazi(FVector2D(A.X, A.Y)) + 25.f));
	FVector2D Yn(B.X - A.X, B.Y - A.Y);
	if (Yn.Size() < 5.f) Yn = RotaNokta(Son) - RotaNokta(Son - 60.f);   // yolun sonu
	Yn.Normalize();
	const float Uz = FMath::Max(40.f, FVector2D::Distance(FVector2D(A), FVector2D(B)));
	const FVector Bk(A.X + Yn.X * Uz, A.Y + Yn.Y * Uz, B.Z + 4.f);
	const FRotator Hd = (Bk - Cp).Rotation();
	KvDroneKam->SetActorLocationAndRotation(Cp * 100.f, Dt > 0.f ? FMath::RInterpTo(KvDroneKam->GetActorRotation(), Hd, Dt, 4.f) : Hd);
	for (FKvKesif& N : KvKes)
		if (!N.bSes && N.S <= Sx + 30.f * GAdim)
		{
			N.bSes = true;
			if (KvEdsSes.Num() && Efk()) { KvEdsI = (KvEdsI + 1) % KvEdsSes.Num(); UGameplayStatics::PlaySound2D(this, KvEdsSes[KvEdsI], 0.5f, 1.12f * FMath::FRandRange(0.94f, 1.06f)); }
		}
	if (bOto) { static int32 F = 0; const int32 K = (int32)(KvKesT / GKesSure * 5.f); if (Dt <= 0.f) F = 0; if (K > F - 1 && KvKesT > (K + 0.45f) * GKesSure / 5.f && K < 5) { F = K + 1; Foto(*FString::Printf(TEXT("kesif_%d"), K)); } }
	if (KvKesT >= GKesSure + 0.6f) KvKesifBitir();
}

void ATurOyun::KvKesifBitir()
{
	// Klasik 'bit': işaretler mini haritada kalır, evrak penceresi yeniden açılır (KvKapiTick)
	if (!bKvKesif) return;
	bKvKesif = false; bKvKesOk = true;
	if (UCameraComponent* K = KvDroneKam ? KvDroneKam->GetCameraComponent() : nullptr) K->PostProcessSettings.bOverride_MotionBlurAmount = false;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetViewTarget(Ben.A); PC->bShowMouseCursor = false; }
	KameraKes();
	KvToastGoster(T(TEXT("Keşif tamam: {n} nokta haritada."), TEXT("Survey done: {n} points on the map.")).Replace(TEXT("{n}"), *FString::FromInt(KvKes.Num())), FLinearColor::FromSRGBColor(FColor(143, 240, 164)), 3.f);
	if (bOto) UE_LOG(LogTemp, Warning, TEXT("KERVAN kesif bitti: %.1f sn, %d nokta, sesli %d"), KvKesT, KvKes.Num(), KvKes.FilterByPredicate([](const FKvKesif& N) { return N.bSes; }).Num());
}

void ATurHUD::KesifPaneli(ATurOyun* O, float W, float Hh)
{
	// Klasik etiket: koyu şerit, solda renk; derinlik sınaması yok, ekranda boyu sabit. Üst üste binerse yakındaki çizilir
	O->DugmeR.Reset(); O->DugmeId.Reset();
	TArray<const ATurOyun::FKvKesif*> L; const FVector Cam = O->KvDroneKam ? O->KvDroneKam->GetActorLocation() / 100.f : FVector::ZeroVector;
	for (const ATurOyun::FKvKesif& N : O->KvKes) L.Add(&N);
	L.Sort([&](const ATurOyun::FKvKesif& A, const ATurOyun::FKvKesif& B) { return FVector::DistSquared(FVector(A.P.X, A.P.Y, A.Z), Cam) < FVector::DistSquared(FVector(B.P.X, B.P.Y, B.Z), Cam); });
	const FVector Bk = O->KvDroneKam ? O->KvDroneKam->GetActorForwardVector() : FVector::ForwardVector;
	TArray<FBox2D> Dolu; const float Lh = Yuk(0.8f, true), Bh = Lh * 1.35f;
	for (const ATurOyun::FKvKesif* N : L)
	{
		const FVector Wp(N->P.X, N->P.Y, N->Z + 14.f);
		if (FVector::DotProduct(Wp - Cam, Bk) < 5.f) continue;
		const FVector E = Izdusum(Wp * 100.f); const FString Ad = O->KvKesifAd(N->Tur); const float Gw = Gn(Ad, 0.8f, true) + 44.f * S;
		const FBox2D K(FVector2D(E.X - Gw * 0.5f, E.Y - Bh * 0.5f), FVector2D(E.X + Gw * 0.5f, E.Y + Bh * 0.5f));
		if (K.Max.X < 0.f || K.Min.X > W || K.Max.Y < 0.f || K.Min.Y > Hh || Dolu.ContainsByPredicate([&](const FBox2D& Q) { return Q.Intersect(K); })) continue;
		Dolu.Add(K);
		DrawRect(FLinearColor(0.012f, 0.02f, 0.016f, 0.85f), K.Min.X, K.Min.Y, Gw, Bh);
		DrawRect(ATurOyun::KvKesifRenk(N->Tur), K.Min.X, K.Min.Y, 12.f * S, Bh);
		Y(Ad, K.Min.X + 28.f * S, K.Min.Y + (Bh - Lh) * 0.5f, 0.8f, FLinearColor::White, false, true);
	}
	const FString At = O->T(TEXT("Atla"), TEXT("Skip")); const float Dw = FMath::Max(220.f * S, Gn(At, 0.9f, true) + 90.f * S), Dh = DugY(74.f, 0.9f);
	D(O, 117, W - Dw - (O->bDokunmatik ? 70.f : 30.f) * S, Hh - Dh - FDireksiyon::AltBosluk(Hh, W, O->bDokunmatik ? 50.f : 30.f), Dw, Dh, At, false, 0.9f);
}

void ATurHUD::KesifIsaret(FVector2D K, int32 Tur)
{
	// Klasik mini harita işareti: renkli üçgen, siyah çerçeve
	auto Uc = [&](float B, const FLinearColor& C)
	{
		FCanvasTriangleItem It(K + FVector2D(0, -6.f * B) * S, K + FVector2D(5.5f * B, 4.f * B) * S, K + FVector2D(-5.5f * B, 4.f * B) * S, GWhiteTexture);
		It.SetColor(C); Canvas->DrawItem(It);
	};
	Uc(2.7f, FLinearColor::Black); Uc(2.f, ATurOyun::KvKesifRenk(Tur));
}
