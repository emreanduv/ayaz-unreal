// Kervan Yolu: kule segmentinin sahada dikilmesi (Klasik santiye.js kuleKur, montajBasla('kule'), mtAdim; saha vinci BOM_L 90 m).
// Yarım kulenin üstüne en çok dört segment dikilir (Klasik SAVE.mont[bölge].k); dördü de dikiliyse yük istif yerine yatırılır (ind).
#include "Tur.h"
#include "KervanIsci.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "KervanVinc.h"
#include "KervanHalat.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

static constexpr float GKuleYari = 1108.f, GKuleR = 230.f;   // segmentin yarı boyu ve yarıçapı (cm; Tools/Art/Araba/kule_segment.glb)

void AKvVinc::AskiKule(const FVector& Orta, const FVector& Eksen, float YariCm, float RCm, bool bVar)
{
	// Üst flanşın dört kulağından asılır; yatıkken alt flanşa inen iki kuyruk sapanı dengeler, segment dikilince onlar da üst flanşa geçer.
	// Kiriş segmentin en üst noktasının 2,2 m üstünde (Klasik askiKur), kanca ağırlık merkezinin düşey üstünde.
	if (!Kiris) return;
	Kiris->SetVisibility(bVar); for (int32 k = 0; k < Sapan.Num(); ++k) Sapan[k]->SetVisibility(bVar && k < 6);
	Kiris->SetRelativeScale3D(FVector(bVar ? 3.6f : 7.6f, 0.4f, 0.4f));
	if (!bVar) return;
	const float Dik = FMath::Clamp((float)Eksen.Z, 0.f, 1.f);
	FVector Yan = FVector::CrossProduct(FVector::UpVector, Eksen).GetSafeNormal(); if (Yan.IsNearlyZero()) Yan = SonYan; SonYan = Yan;
	const FVector On = FVector::CrossProduct(Yan, Eksen).GetSafeNormal();
	const FVector Hk = KuleKanca(Orta, Eksen, YariCm, RCm), Kc = Hk - FVector(0, 0, 200.f);
	Kiris->SetWorldLocationAndRotation(Kc, FRotationMatrix::MakeFromXZ(Yan, FVector::UpVector).Rotator());
	const FVector Ustf = Orta + Eksen * YariCm, Altf = Orta - Eksen * YariCm;
	for (int32 s = 0; s < 2; ++s)
	{
		const float Y = s ? 1.f : -1.f; const FVector Kn = Kc + Yan * (Y * 170.f);
		Seg(Sapan[s], Hk - FVector(0, 0, 25.f), Kn + FVector(0, 0, 15.f));
		const bool bDik = Dik > 0.995f;
		Seg(Sapan[2 + s], Kn, Ustf + Yan * (Y * RCm * 0.8f) + On * (bDik ? RCm * 0.55f : 0.f));
		Seg(Sapan[4 + s], Kn, bDik ? Ustf + Yan * (Y * RCm * 0.8f) - On * (RCm * 0.55f) : Altf + Yan * (Y * RCm * 0.8f));
	}
}

FVector AKvVinc::KuleKanca(const FVector& Orta, const FVector& Eksen, float YariCm, float RCm)
{
	const float Dik = FMath::Clamp((float)Eksen.Z, 0.f, 1.f);
	return Orta + FVector(0, 0, YariCm * Dik + RCm * (1.f - Dik) + FMath::Lerp(420.f, 220.f, Dik) + 200.f);
}

FVector ATurOyun::KvKuleYer(int32 K) const
{
	// Klasik yarım kule: (u −46, w −10); k. segmentin ortası 25 + 22k + 11 m
	return FVector(H->KuleP.X, H->KuleP.Y, H->SekiZ + 25.f + K * 22.f + 11.f) * 100.f;
}

void ATurOyun::KvSahaKur()
{
	// Kule seferinde sahada Klasik'in 90 m bomlu vinci durur ve vinç çalışma alanındaki (260 m, Klasik resKur) türbin yoktur.
	// Öbür sürüşler 36 m bomlu vinci ve servis aracının hedefi olan türbini kullanmayı sürdürür.
	if (!bKervan || !H || !H->bVincVar) return;
	const bool bKule = KvSeferN > 0 && Arac == 2 && KvKule();
	if (bOto) FParse::Value(FCommandLine::Get(), TEXT("KvMont="), KvMontK);   // yalnız deneme: dikili segment sayısı
	UWorld* Wd = GetWorld();
	const float Yw = FMath::RadiansToDegrees(FMath::Atan2(H->SekiF.Y, H->SekiF.X));
	if (bKule && !KvVincB && Wd)
	{
		KvVincB = Wd->SpawnActor<AKvVinc>();
		if (KvVincB) KvVincB->Kur(G, FTransform(FRotator(0, Yw, 0), FVector(H->VincBP.X, H->VincBP.Y, H->SekiZ) * 100.f), 90.f);
	}
	if (KvVincB) { KvVincB->SetActorHiddenInGame(!bKule); if (bKule) { KvVincB->Yonel(FVector(H->KuleP.X, H->KuleP.Y, 0.f) * 100.f, 0.f); KvVincB->Hal(); } }
	if (KvVinc) KvVinc->SetActorHiddenInGame(bKule);
	KvIsaretciKur(KvVinc, H->KvHedef); KvIsaretciKur(KvVincB, H->KuleP);
	KvKuleEkipKur();
	if (H->KvYakinT) H->KvYakinT->SetVisibility(!bKule, true);
	H->VincEngel(bKule);
	KvKuleGoster();
}

void ATurOyun::KvIsaretciKur(AKvVinc* V, const FVector2D& Bak)
{
	// Klasik saha.js: vincin önünde kırmızı baretli, telsizli işaretçi. Vinçle birlikte görünür ve gizlenir; yükün yoluna ve tıra girmez.
	if (!V || !G || !H || V->Tags.Contains(TEXT("isaretci"))) return;
	V->Tags.Add(TEXT("isaretci"));
	const FVector Vk = V->GetActorLocation(); const FVector2D C(Vk.X / 100.f, Vk.Y / 100.f), D = (Bak - C).GetSafeNormal(); FVector2D Y(-D.Y, D.X);
	if (FVector2D::DotProduct(Y, H->KvHedef - C) > 0.f) Y = -Y;   // tırın durduğu yerin öbür yanı
	const FVector2D P = C + D * 5.5f + Y * 5.5f; float Tb = 0.f; FKvKiyafet K; K.Baret = FColor(0xd3, 0x26, 0x1d);
	USkeletalMeshComponent* M = KvIsciKur(V, V->GetRootComponent(), G, K, Tb);
	if (!M) return;
	M->SetCachedMaxDrawDistance(16000.f); M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	const FVector2D B = Bak - P;
	M->SetWorldLocationAndRotation(FVector(P.X * 100.f, P.Y * 100.f, H->Z(P) * 100.f + Tb), FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(B.Y, B.X)) - 90.f, 0));
	if (UAnimSequence* An = KvIsciHareket(TEXT("Idle_TalkingPhone_Loop"))) M->PlayAnimation(An, true);
	M->TickAnimation(0.f, false); M->RefreshBoneTransforms();
	if (M->GetBoneIndex(TEXT("middle_01_r")) != INDEX_NONE && M->GetBoneIndex(TEXT("Head")) != INDEX_NONE)
	{
		// telsiz: avuç ile kulak arasında, dik; gövde ve anten el kemiğine bağlı
		const FVector El = M->GetSocketLocation(TEXT("middle_01_r")), Bs = M->GetSocketLocation(TEXT("Head")); const FVector Yn = FVector(Bs.X - El.X, Bs.Y - El.Y, 0.f).GetSafeNormal();
		auto Tak = [&](const FVector& L, const FVector& Bo)
		{
			UStaticMeshComponent* T = NewObject<UStaticMeshComponent>(V);
			T->SetStaticMesh(G->Cube); T->SetMaterial(0, G->Mat(FLinearColor(0.02f, 0.02f, 0.022f), 0, 0.5f)); T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			T->SetupAttachment(V->GetRootComponent()); T->RegisterComponent();
			T->SetWorldLocationAndRotation(L, Yn.Rotation()); T->SetWorldScale3D(Bo); T->AttachToComponent(M, FAttachmentTransformRules::KeepWorldTransform, TEXT("hand_r"));
		};
		Tak(El + Yn * 3.5f + FVector(0, 0, -3.f), FVector(0.035f, 0.065f, 0.17f));
		Tak(El + Yn * 3.5f + FVector(0, 0, 12.f), FVector(0.014f, 0.014f, 0.15f));
	}
	if (bOto) UE_LOG(LogTemp, Warning, TEXT("KERVAN tam isaretci: (%.1f, %.1f) zemin %.2f, vince %.1f m, tira %.1f m"), P.X, P.Y, H->Z(P), FVector2D::Distance(P, C), FVector2D::Distance(P, H->KvHedef));
}

void ATurOyun::KvKuleEkipKur()
{
	// Klasik saha.js: kule tabanında üç kişilik montaj ekibi (kt = u −46, w −10 çevresinde) ve vincin önünde kolunu kaldırmış ikinci işaretçi (u −39, w −3).
	// Klasik'te saha her seferde kuruludur, ekip de; burada da her sürüşte durur. Klasik (u, w) → Modern: P − u·D − w·Rt (KuleP = P + 46·D + 10·Rt ile aynı eşleme).
	// Yön Klasik ry'den: yüz (u, w) = (−cos ry, sin ry) → D·cos ry − Rt·sin ry. Her biri 0,45 m'lik katı daire (Klasik'te işçiler katı dünyadadır).
	if (bKvEkip || !bKervan || !G || !H || !H->bVincVar) return;
	bKvEkip = true;
	const FVector2D P = H->KvHedef, D = H->SekiF, Rt(-D.Y, D.X);
	struct FUye { float U, W, Ry; FColor Baret, Yelek; const TCHAR* An; };
	const FColor Beyaz(0xf4, 0xf4, 0xf0), Turuncu(0xff, 0x7a, 0x12), Sari(0xff, 0xd2, 0x1f), Mavi(0x3b, 0x6f, 0xd1);
	const FUye Ekip[] = {
		{ -46.f + 6.f, -10.f - 2.f, 1.2f, Beyaz, Turuncu, TEXT("Idle_Loop") },
		{ -46.f + 4.f, -10.f + 5.f, 2.4f, Sari, Turuncu, TEXT("Idle_FoldArms_Loop") },
		{ -46.f - 5.f, -10.f + 4.f, -2.2f, Mavi, Sari, TEXT("Idle_Talking_Loop") },
		{ -39.f, -3.f, -1.9f, Beyaz, Turuncu, TEXT("Idle_Torch_Loop") },   // işaretçi: Klasik {isaret:1}, sol kol havada
	};
	int32 Say = 0;
	for (const FUye& E : Ekip)
	{
		const FVector2D Q = P - D * E.U - Rt * E.W, F = D * FMath::Cos(E.Ry) - Rt * FMath::Sin(E.Ry);
		FKvKiyafet K; K.Baret = E.Baret; K.Yelek = E.Yelek; float Tb = 0.f;
		USkeletalMeshComponent* M = KvIsciKur(H, H->GetRootComponent(), G, K, Tb);
		if (!M) return;
		M->SetCachedMaxDrawDistance(16000.f); M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
		M->SetWorldLocationAndRotation(FVector(Q.X * 100.f, Q.Y * 100.f, H->Z(Q) * 100.f + Tb), FRotator(0, FMath::RadiansToDegrees(FMath::Atan2(F.Y, F.X)) - 90.f, 0));
		UAnimSequence* An = KvIsciHareket(E.An); const bool bIst = An != nullptr; if (!An) An = KvIsciHareket(TEXT("Idle_Loop"));
		if (An) M->PlayAnimation(An, true);
		H->EngelDaire(Q, 0.45f); ++Say;
		if (bOto) UE_LOG(LogTemp, Warning, TEXT("KERVAN tam ekip: %s (%.1f, %.1f) zemin %.2f, kuleye %.1f m, tira %.1f m, hareket %s"), E.An, Q.X, Q.Y, H->Z(Q), FVector2D::Distance(Q, H->KuleP), FVector2D::Distance(Q, P), bIst ? TEXT("var") : TEXT("yok (Idle_Loop)"));
	}
	UE_LOG(LogTemp, Warning, TEXT("KERVAN saha ekibi: %d isci (kule tabaninda 3, isaretci 1)"), Say);
}

void ATurOyun::KvKuleGoster()
{
	// daha önce dikilen segmentler (Klasik kuleGoster)
	if (!KvKuleSeg.Num() && KvMontK > 0)
		if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gen/Araba/SM_kule_segment.SM_kule_segment")))
			for (int32 k = 0; k < 4; ++k)
			{
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(H);
				C->SetStaticMesh(M); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(H->GetRootComponent()); C->RegisterComponent();
				C->SetWorldLocationAndRotation(KvKuleYer(k), FQuat::FindBetweenNormals(FVector(0, 1, 0), FVector::UpVector));   // modelin ince ucu +Y
				KvKuleSeg.Add(C);
			}
	for (int32 k = 0; k < KvKuleSeg.Num(); ++k) if (KvKuleSeg[k]) KvKuleSeg[k]->SetVisibility(k < KvMontK);
}

void ATurOyun::KvMontajSifirla()
{
	// segment dorseye, vinç boşa döner
	if (DorseKule && DorseKule->KuleSeg && DorseKule->KuleSeg->GetAttachParent() != DorseKule->KasaKok)
	{
		DorseKule->KuleSeg->AttachToComponent(DorseKule->KasaKok, FAttachmentTransformRules::KeepRelativeTransform);
		DorseKule->KuleSeg->SetRelativeTransform(KvSegYer);
	}
	bKvMontaj = false;
	for (UStaticMeshComponent* C : KvKuleTakoz) if (C) C->SetVisibility(false);
	if (KvVincB) { KvVincB->AskiKule(FVector::ZeroVector, FVector::UpVector, 0, 0, false); KvVincB->Hal(); }
}

void ATurOyun::KvMontajBasla()
{
	bKvIndir = true; bKvIndirOto = false; KvIndirP = 0.f; KvIndirT = 0.f; KvRuz = 7.f; KvRuzT = 0.f; KvIndirSonT = -1.f; KvIndirDurN = 0;
	bKvMontaj = KvMontK < 4;
	UStaticMeshComponent* S = DorseKule->KuleSeg;
	KvSegYer = S->GetRelativeTransform();
	const FTransform Tf = S->GetComponentTransform();
	KvSegQ0 = Tf.GetRotation(); KvInA = Tf.GetLocation();
	const FVector Ek0 = KvSegQ0.RotateVector(FVector(0, 1, 0));   // ince uç: dikilince üstte
	if (bKvMontaj) { KvSegQ1 = FQuat::FindBetweenNormals(Ek0, FVector::UpVector) * KvSegQ0; KvInB = KvKuleYer(KvMontK); }
	else
	{
		// Klasik ind: istif yeri. Yarım kule ile tırın burnu arasında, yola dik yatar
		const FVector2D Rt(-H->SekiF.Y, H->SekiF.X), Hp = H->KvHedef + H->SekiF * 31.f + Rt * 4.f;
		const FVector Ek1 = FVector(Rt.X, Rt.Y, 0.f) * (FVector2D::DotProduct(Rt, FVector2D(Ek0)) >= 0.f ? 1.f : -1.f);
		KvSegQ1 = FQuat::FindBetweenNormals(Ek0, Ek1) * KvSegQ0;
		KvInB = FVector(Hp.X, Hp.Y, H->SekiZ + 0.55f) * 100.f + FVector(0, 0, GKuleR);
		// Klasik: istif yükünün altında iki ahşap takoz (0,6 × 0,55 m, boyun ±%30'unda)
		if (!KvKuleTakoz.Num())
			for (int32 k = 0; k < 2; ++k)
			{
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(KvVincB);
				C->SetStaticMesh(G->Cube); C->SetMaterial(0, G->Mat(FLinearColor::FromSRGBColor(FColor(0x8a, 0x62, 0x36)), 5, 0.85f)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetupAttachment(KvVincB->GetRootComponent()); C->RegisterComponent(); KvKuleTakoz.Add(C);
			}
		for (int32 k = 0; k < 2; ++k)
		{
			KvKuleTakoz[k]->SetWorldLocationAndRotation(FVector(KvInB.X, KvInB.Y, (H->SekiZ + 0.31f) * 100.f) + Ek1 * (k ? 1.f : -1.f) * 0.6f * GKuleYari, Ek1.Rotation());
			KvKuleTakoz[k]->SetWorldScale3D(FVector(0.6f, 3.2f, 0.62f)); KvKuleTakoz[k]->SetVisibility(true);
		}
	}
	KvInH = FMath::Max(KvInA.Z, KvInB.Z) + (bKvMontaj ? 500.f : 700.f);   // Klasik MT.H
	Dorse->SpanzetGoster(false);
	S->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	KvVincSes(1);
	KvVincB->Yonel(KvInA, 0.f);
	KvHalatBasla();
	KvMontajTick(0.f, false);
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) if (KvDroneKam) PC->SetViewTarget(KvDroneKam);
	KameraKes();
	const FVector V = KvVincB->GetActorLocation();
	UE_LOG(LogTemp, Warning, TEXT("KERVAN montaj basladi: %s, segment %d/4, yatay %.1f m, vince %.1f / %.1f m, hedef yukseklik %.1f m"), bKvMontaj ? TEXT("dikme") : TEXT("istif"), KvMontK + 1,
		FVector::Dist2D(KvInA, KvInB) / 100.f, FVector::Dist2D(KvInA, V) / 100.f, FVector::Dist2D(KvInB, V) / 100.f, KvInB.Z / 100.f - H->SekiZ);
}

void ATurOyun::KvMontajTick(float Dt, bool bGaz)
{
	if (!bKvIndir || !KvVincB || !DorseKule || !DorseKule->KuleSeg) return;
	KvVincIlerle(Dt, bGaz, bKvMontaj ? 0.15f : 0.24f);
	auto E = [](float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); };
	const float K = KvIndirP, A = E(K / 0.25f), B = E((K - 0.25f) / 0.5f), C = E((K - 0.75f) / 0.25f); const bool bSert = KvRuz > 12.f;
	FVector P = FMath::Lerp(KvInA, KvInB, B); P.Z = K < 0.75f ? FMath::Lerp(KvInA.Z, KvInH, A) : FMath::Lerp(KvInH, KvInB.Z, C);
	const float Sal = (bSert ? 0.09f : 0.035f) * KvRuz * FMath::Min(A, 1.f - C) * 100.f;
	P.X += FMath::Sin(KvIndirT * 1.3f) * Sal; P.Y += FMath::Cos(KvIndirT * 1.1f) * Sal * 0.6f;
	const FQuat Q = FQuat::Slerp(KvSegQ0, KvSegQ1, bKvMontaj ? E(K / 0.3f) : B);
	DorseKule->KuleSeg->SetWorldLocationAndRotation(P, Q);
	const FVector Ek = Q.RotateVector(FVector(0, 1, 0)); const bool bAsili = KvIndirSonT < 0.f;
	const FVector Hk = AKvVinc::KuleKanca(P, Ek, GKuleYari, GKuleR);
	KvVincB->Yonel(Hk, Dt);
	KvVincB->AskiKule(P, Ek, GKuleYari, GKuleR, bAsili);
	{
		// alt flanşın görevliye bakan kenarı (dikilince altta kalan uç)
		const FVector Yn = KvHalatci ? KvHalatci->YanYon() : FVector(0, 1, 0);
		KvHalatTick(P - Ek * GKuleYari * 0.98f + (Yn - Ek * FVector::DotProduct(Yn, Ek)).GetSafeNormal() * GKuleR, Dt);
	}
	KvVincB->Kanca(Hk + FVector(0, 0, bAsili ? 0.f : FMath::Min(1.f, 1.4f - KvIndirSonT) * 200.f));
	KvVincKamera(P, KvVincB->GetActorLocation(), 1.45f * FMath::Clamp(FVector::Dist(P, KvInB) / 100.f * 0.55f + 22.6f * 0.65f, 34.f, 96.f));   // Klasik uzaklığı; bizim kameranın düşey açısı dar olduğu için × 1,45
	if (bOto)
	{
		static float Son = 0.f; if (K < Son) Son = 0.f;
		static const TPair<float, const TCHAR*> F[] = { { 0.02f, TEXT("tam_montaj_1kalkis") }, { 0.14f, TEXT("tam_montaj_2dikme") }, { 0.5f, TEXT("tam_montaj_3tasima") }, { 0.88f, TEXT("tam_montaj_4inis") } };
		for (const auto& X : F) if (Son < X.Key && K >= X.Key) Foto(X.Value);
		Son = K;
	}
	static bool bDene = bOto && FParse::Param(FCommandLine::Get(), TEXT("KvMontDene"));
	if (bDene && KvIndirP > 0.5f)
	{
		// deneme: yarıda sıfırla (menüye dönüş), segment dorseye dönmeli; sonra yeniden başla ve operatöre bırak
		bDene = false; KvIndirSifirla();
		UE_LOG(LogTemp, Warning, TEXT("KERVAN montaj yarida: vinc %d (0 olmali), segment dorseye %.2f m (0 olmali), bagli %d (1 olmali)"), bKvIndir ? 1 : 0,
			FVector::Dist(DorseKule->KuleSeg->GetComponentLocation(), KvInA) / 100.f, DorseKule->KuleSeg->GetAttachParent() == DorseKule->KasaKok ? 1 : 0);
		KvMontajBasla(); KvDeneOp = true;
		return;
	}
	if (KvIndirSonT >= 0.f)
	{
		const float Once = KvIndirSonT; KvIndirSonT -= Dt;
		if (bOto && Once > 0.7f && KvIndirSonT <= 0.7f) Foto(TEXT("tam_montaj_5bitti"));
		if (KvIndirSonT < 0.f) { bKvIndir = false; KvSonuc(); }
		return;
	}
	if (KvIndirP < 1.f) return;
	bKvIndirPrim = !bKvIndirOto;   // Klasik G.ext k_montaj +2.500 / k_indirme +1.000 (operatöre bırakılmadıysa)
	KvIndirSonT = 1.4f; bKvIndirDur = false;
	if (bKvMontaj) ++KvMontK;   // KvSonuc → KvRaporla kaydeder
	KvToastGoster(bKvMontaj ? FString::Printf(TEXT("%s %d/4"), *T(TEXT("Montaj tamam: kule"), TEXT("Assembly done: tower")), KvMontK) : T(TEXT("İndirme tamam: yük istif sahasında"), TEXT("Offload done: load on the laydown area")),
		FLinearColor::FromSRGBColor(FColor(0x8f, 0xf0, 0xa4)), 3.f);
	KvVincBitisSes();
	UE_LOG(LogTemp, Warning, TEXT("KERVAN montaj tamam: %.1f sn, operator %d, kule %d/4, durma karesi %d, yuk hasari %.1f, sapma %.2f m, diklik %.3f"), KvIndirT, bKvIndirOto ? 1 : 0, KvMontK, KvIndirDurN, KvHasar, FVector::Dist(P, KvInB) / 100.f, Ek.Z);
}

void ATurOyun::KvHalatBasla()
{
	KvHalMin = 1e9f; KvHalVEn = 0.f;
	if (!KvHalatci && GetWorld()) { KvHalatci = GetWorld()->SpawnActor<AKvHalatci>(); if (KvHalatci) KvHalatci->Kur(G); }
	if (KvHalatci && KvHalatci->Hazir()) KvHalatci->Basla(KvInA, KvInB, FVector(Ben.P.X, Ben.P.Y, 0.f) * 100.f);
}

void ATurOyun::KvHalatTick(const FVector& Uc, float Dt)
{
	if (!KvHalatci || !KvHalatci->Hazir()) return;
	const FVector2D Once = KvHalatci->Yer();
	KvHalatci->Adim(Uc, H->Z(FVector2D(Uc) / 100.f) * 100.f, [this](const FVector2D& Q) { return H->Z(Q / 100.f) * 100.f; }, Dt, KvIndirSonT < 0.f);
	KvHalMin = FMath::Min(KvHalMin, FVector2D::Distance(KvHalatci->Yer(), FVector2D(Uc)) / 100.f);
	if (Dt > 0.f) KvHalVEn = FMath::Max(KvHalVEn, FVector2D::Distance(KvHalatci->Yer(), Once) / 100.f / Dt);
	if (bOto)
	{
		// deneme: görevlinin tıra (çekici ve dorse) ve sahadaki engellere uzaklığı; -KvHalatFoto yakın kare
		static float SonK = -1.f; const float K = KvIndirP; if (K < SonK) SonK = -1.f;
		for (float X : { 0.02f, 0.3f, 0.5f, 0.7f, 0.99f }) if (SonK < X && K >= X)
			UE_LOG(LogTemp, Warning, TEXT("KERVAN tam halat: %%%.0f, gorevli (%.1f, %.1f) zemin %.2f, uc yerden %.1f m, yatay %.1f m, cekiciye %.1f m, en hizli %.1f m/sn"), K * 100.f, KvHalatci->Yer().X / 100.f, KvHalatci->Yer().Y / 100.f,
				H->Z(KvHalatci->Yer() / 100.f), Uc.Z / 100.f - H->Z(FVector2D(Uc) / 100.f), FVector2D::Distance(KvHalatci->Yer(), FVector2D(Uc)) / 100.f, FVector2D::Distance(KvHalatci->Yer() / 100.f, Ben.P), KvHalVEn);
		SonK = K;
		static const bool bF = FParse::Param(FCommandLine::Get(), TEXT("KvHalatFoto"));
		if (bF && KvDroneKam)
		{
			// görevlinin yanından, yükü de alan yakın kamera
			const FVector2D Q = KvHalatci->Yer(); const FVector2D Bk = (FVector2D(Uc) - Q).GetSafeNormal(), Yn(-Bk.Y, Bk.X); const FVector2D C = Q + Bk * 120.f + Yn * 330.f;
			const FVector Cp(C.X, C.Y, H->Z(C / 100.f) * 100.f + 190.f);
			KvDroneKam->SetActorLocationAndRotation(Cp, (FVector(Q.X + Bk.X * 60.f, Q.Y + Bk.Y * 60.f, Cp.Z - 70.f) - Cp).Rotation());
			static float SonF = -1.f; if (K < SonF) SonF = -1.f; int32 i = 0;
			for (float X : { 0.03f, 0.2f, 0.5f, 0.9f }) { ++i; if (SonF < X && K >= X) Foto(*FString::Printf(TEXT("halat_%d"), i)); }
			SonF = K;
		}
		static const bool bI = FParse::Param(FCommandLine::Get(), TEXT("KvIsciFoto"));   // deneme: üç görevlinin yakın kareleri
		if (bI && KvDroneKam)
		{
			auto Bul = [](AActor* A) -> USkeletalMeshComponent*
			{
				TInlineComponentArray<USkeletalMeshComponent*> L; if (A) A->GetComponents(L);
				for (USkeletalMeshComponent* C : L) if (C->GetSkeletalMeshAsset() && C->GetSkeletalMeshAsset()->GetName() == TEXT("SK_Isci")) return C;
				return nullptr;
			};
			const int32 Sira = FMath::Clamp((int32)(K * 5.f), 0, 4);
			AActor* const Sh = Sira <= 1 ? (AActor*)KvHalatci : Sira == 2 ? (AActor*)(KvVincB && !KvVincB->IsHidden() ? KvVincB : KvVinc) : (AActor*)H;
			if (USkeletalMeshComponent* C = Bul(Sh))
			{
				const FVector On = FRotator(0, C->GetComponentRotation().Yaw + 90.f, 0).Vector(), Yn(-On.Y, On.X, 0.f), L = C->GetComponentLocation();
				const FVector Cp = L + On * (Sira == 1 || Sira == 4 ? -270.f : 270.f) + Yn * 130.f + FVector(0, 0, 150.f);
				KvDroneKam->SetActorLocationAndRotation(Cp, (L + FVector(0, 0, 92.f) - Cp).Rotation());
			}
			static int32 SonI = -1; if (K < 0.05f) SonI = -1;
			if (Sira > SonI && K * 5.f - Sira > 0.75f) { SonI = Sira; Foto(*FString::Printf(TEXT("isci_%d"), Sira)); }
		}
	}
}
