#include "KervanHalat.h"
#include "AyazGame.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void AKvHalatci::Kur(ACity* G)
{
	if (Kok || !G) return;
	Kok = NewObject<USceneComponent>(this); SetRootComponent(Kok); Kok->RegisterComponent();
	USkeletalMesh* Gv = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_Hero.SK_Hero"));
	static const TCHAR* Ad[3] = { TEXT("Idle_Rail_Loop"), TEXT("Walk_Loop"), TEXT("Jog_Fwd_Loop") };
	for (int32 k = 0; k < 3; ++k) Hareket[k] = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Gen/Chars/A_Armature_%s.A_Armature_%s"), Ad[k], Ad[k]));
	UMaterialInterface* Atlas = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/M_Atlas.M_Atlas"));
	if (!Gv || !Atlas || !Hareket[0] || !Hareket[1] || !Hareket[2] || Gv->GetSkeleton() != Hareket[0]->GetSkeleton()) { UE_LOG(LogTemp, Warning, TEXT("KERVAN halat: gorevli yok (karakter icerigi eksik)")); return; }
	auto Mt = [&](const TCHAR* Tex, FLinearColor Tint, float Rough) -> UMaterialInterface*
	{
		UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(Atlas, this);
		if (UTexture* Tx = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/Gen/Tex/%s.%s"), Tex, Tex))) Mi->SetTextureParameterValue(TEXT("Tex"), Tx);
		Mi->SetVectorParameterValue(TEXT("Tint"), Tint); Mi->SetScalarParameterValue(TEXT("Rough"), Rough);
		return Mi;
	};
	const FBoxSphereBounds B = Gv->GetBounds(); const float Sc = 178.f / FMath::Max(1.f, B.BoxExtent.Z * 2.f);
	Taban = -(B.Origin.Z - B.BoxExtent.Z) * Sc;
	Beden = NewObject<USkeletalMeshComponent>(this);
	Beden->SetSkeletalMeshAsset(Gv); Beden->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beden->SetupAttachment(Kok); Beden->RegisterComponent(); Beden->SetWorldScale3D(FVector(Sc));
	UMaterialInterface* Ten = Mt(TEXT("T_Superhero_Male_Dark"), FLinearColor(1.35f, 1.08f, 0.92f), 0.55f);
	for (int32 k = 0; k < Beden->GetNumMaterials(); ++k)
		Beden->SetMaterial(k, Beden->GetMaterialSlotNames().IsValidIndex(k) && Beden->GetMaterialSlotNames()[k].ToString().ToLower().Contains(TEXT("eye")) ? G->Mat(FLinearColor(0.01f, 0.01f, 0.01f), 0, 0.2f, 0.f) : Ten);
	if (USkeletalMesh* Ky = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_Peasant.SK_Peasant")))
	{
		USkeletalMeshComponent* K = NewObject<USkeletalMeshComponent>(this);
		K->SetSkeletalMeshAsset(Ky); K->SetCollisionEnabled(ECollisionEnabled::NoCollision); K->SetupAttachment(Beden); K->RegisterComponent(); K->SetLeaderPoseComponent(Beden);
		UMaterialInterface* Is = G->Mat(FLinearColor::FromSRGBColor(FColor(0x2b, 0x3a, 0x55)), 0, 0.8f);   // Klasik pantolon #2b3a55: lacivert iş elbisesi
		for (int32 k = 0; k < K->GetNumMaterials(); ++k) K->SetMaterial(k, Is);
	}
	auto Parca = [&](UStaticMesh* M, UMaterialInterface* X) { UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(M); C->SetMaterial(0, X); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(Kok); C->RegisterComponent(); return C; };
	for (const TCHAR* Kemik : { TEXT("Head"), TEXT("head") })
		if (Beden->GetBoneIndex(Kemik) != INDEX_NONE)
		{
			UStaticMeshComponent* C = Parca(G->Sph, G->Mat(FLinearColor::FromSRGBColor(FColor(0xf4, 0xf4, 0xf0)), 0, 0.35f));   // Klasik kask #f4f4f0
			C->SetWorldLocation(Beden->GetSocketLocation(Kemik) + FVector(0, 0, 15.f)); C->SetWorldScale3D(FVector(0.25f, 0.29f, 0.18f));
			C->AttachToComponent(Beden, FAttachmentTransformRules::KeepWorldTransform, Kemik);
			break;
		}
	// yelek #d8f21a ve iki reflektör şerit (Klasik isci): gövde kemiğine bağlı oval silindirler
	if (Beden->GetBoneIndex(TEXT("spine_02")) != INDEX_NONE && Beden->GetBoneIndex(TEXT("neck_01")) != INDEX_NONE && Beden->GetBoneIndex(TEXT("pelvis")) != INDEX_NONE)
	{
		const FVector Pl = Beden->GetSocketLocation(TEXT("pelvis")), By = Beden->GetSocketLocation(TEXT("neck_01")), Gb = Beden->GetSocketLocation(TEXT("spine_02"));
		const float Al = Pl.Z + 2.f, Us = By.Z - 5.f; UMaterialInterface* Yl = G->Mat(FLinearColor::FromSRGBColor(FColor(0xd8, 0xf2, 0x1a)), 0, 0.6f); UMaterialInterface* Rf = G->Mat(FLinearColor(0.8f, 0.85f, 0.85f), 0, 0.25f);
		auto Tak = [&](float Z0, float Z1, float En, float Dr, UMaterialInterface* X)
		{
			UStaticMeshComponent* C = Parca(G->Cyl, X); C->SetWorldLocation(FVector(Gb.X, Gb.Y, (Z0 + Z1) * 0.5f)); C->SetWorldScale3D(FVector(En, Dr, (Z1 - Z0) / 100.f));
			C->AttachToComponent(Beden, FAttachmentTransformRules::KeepWorldTransform, TEXT("spine_02"));
		};
		Tak(Al, Us, 0.41f, 0.31f, Yl);
		for (float F : { 0.22f, 0.55f }) { const float Z = FMath::Lerp(Al, Us, F); Tak(Z, Z + 5.f, 0.42f, 0.32f, Rf); }
	}
	// köylü kıyafetinin açık bıraktığı omuz, uyluk ve dizler: iş elbisesinin kolu, paçası ve koyu dizlik
	UMaterialInterface* Kol = G->Mat(FLinearColor::FromSRGBColor(FColor(0x2b, 0x3a, 0x55)), 0, 0.8f); UMaterialInterface* Dz = G->Mat(FLinearColor(0.02f, 0.022f, 0.025f), 0, 0.7f);
	for (const TCHAR* Y : { TEXT("l"), TEXT("r") })
	{
		const FName Ok(*FString::Printf(TEXT("upperarm_%s"), Y)), Dk(*FString::Printf(TEXT("lowerarm_%s"), Y)), Bl(*FString::Printf(TEXT("calf_%s"), Y)), Uy(*FString::Printf(TEXT("thigh_%s"), Y));
		if (Beden->GetBoneIndex(Ok) == INDEX_NONE || Beden->GetBoneIndex(Dk) == INDEX_NONE || Beden->GetBoneIndex(Bl) == INDEX_NONE || Beden->GetBoneIndex(Uy) == INDEX_NONE) continue;
		const FVector A = Beden->GetSocketLocation(Ok), B1 = Beden->GetSocketLocation(Dk), Kn = Beden->GetSocketLocation(Bl), Kc = Beden->GetSocketLocation(Uy);
		auto Tak = [&](UStaticMesh* M, UMaterialInterface* X, const FVector& L, const FRotator& R, const FVector& Bo, FName Kemik)
		{
			UStaticMeshComponent* C = Parca(M, X); C->SetWorldLocationAndRotation(L, R); C->SetWorldScale3D(Bo); C->AttachToComponent(Beden, FAttachmentTransformRules::KeepWorldTransform, Kemik);
		};
		Tak(G->Sph, Kol, FMath::Lerp(A, B1, 0.4f), FRotationMatrix::MakeFromZ((B1 - A).GetSafeNormal()).Rotator(), FVector(0.17f, 0.17f, FVector::Dist(A, B1) / 100.f * 1.35f), Ok);
		const FRotator Br = FRotationMatrix::MakeFromZ((Kn - Kc).GetSafeNormal()).Rotator(); const float Bb = FVector::Dist(Kc, Kn) / 100.f;
		Tak(G->Sph, Kol, Kc, FRotator::ZeroRotator, FVector(0.23f, 0.25f, 0.25f), Uy);
		Tak(G->Cyl, Kol, FMath::Lerp(Kc, Kn, 0.5f), Br, FVector(0.2f, 0.21f, Bb), Uy);
		Tak(G->Sph, Dz, Kn, FRotator::ZeroRotator, FVector(0.2f, 0.21f, 0.22f), Bl);
	}
	for (const TCHAR* Kemik : { TEXT("hand_r"), TEXT("Hand_R"), TEXT("hand.R") }) if (Beden->GetBoneIndex(Kemik) != INDEX_NONE) { ElK = Kemik; break; }
	UMaterialInterface* Ip = G->Mat(FLinearColor::FromSRGBColor(FColor(0xd9, 0xb4, 0x5a)), 0, 0.8f);
	for (int32 k = 0; k <= HP; ++k) { UStaticMeshComponent* C = Parca(G->Cyl, Ip); C->SetCastShadow(false); Halat.Add(C); }
	Kaldir();
}

void AKvHalatci::Basla(const FVector& A, const FVector& B, const FVector& Tir)
{
	const FVector2D Ht = FVector2D(B - A).GetSafeNormal(); Hat = Ht; Orta = FVector2D(A + B) * 0.5f; N = FVector2D(-Ht.Y, Ht.X);
	if (FVector2D::DotProduct(N, FVector2D(Tir - A)) < 0.f) N = -N;
	bIlk = true; Hr = -1; Hiz = 0.f;
	SetActorHiddenInGame(false);
}

void AKvHalatci::Adim(const FVector& Uc, float ZeminUc, TFunctionRef<float(const FVector2D&)> Zemin, float Dt, bool bBagli)
{
	if (!Beden) return;
	// Klasik: uç yükseldikçe yana uzaklaşır (7…18 m) ve görevli yükün yanından ayrılmaz. Vinç yükü 2 sn'de 45 m taşıdığından bu, görevliyi
	// 30 m/sn koştururdu; burada hat boyunca ortadan izler (yükün yolunun beşte biri) ve insan hızını (5 m/sn) geçmez.
	const float Boyca = FVector2D::DotProduct(FVector2D(Uc) - Orta, Hat), Yanca = FVector2D::DotProduct(FVector2D(Uc) - Orta, N);
	const FVector2D Hd = Orta + Hat * Boyca * 0.2f + N * (FMath::Max(0.f, Yanca) + FMath::Clamp(7.f + (Uc.Z - ZeminUc) * 0.003f, 7.f, 18.f) * 100.f), Once = W;
	if (bIlk) W = Hd; else W += ((Hd - W) * (1.f - FMath::Exp(-5.f * Dt))).GetClampedToMaxSize(500.f * Dt);
	const FVector2D Bk = (FVector2D(Uc) - W).GetSafeNormal();
	const float V = bIlk || Dt <= 0.f ? 0.f : FVector2D::Distance(W, Once) / 100.f / Dt, YkYaw = FMath::RadiansToDegrees(FMath::Atan2(Bk.Y, Bk.X));
	Hiz = bIlk ? 0.f : FMath::FInterpTo(Hiz, V, Dt, 6.f);
	const int32 Yh = Hiz < (Hr > 0 ? 0.25f : 0.45f) ? 0 : (Hiz < (Hr == 2 ? 2.2f : 2.8f) ? 1 : 2);
	if (Yh != Hr) { Hr = Yh; Beden->PlayAnimation(Hareket[Hr], true); }
	Beden->SetPlayRate(Hr == 0 ? 1.f : FMath::Clamp(Hiz / (Hr == 1 ? 1.4f : 3.6f), 0.5f, 1.6f));
	// dururken yüke, yürürken gittiği yöne bakar
	const FVector2D Gd = W - Once; const float HdYaw = Hr > 0 && V > 0.1f ? FMath::RadiansToDegrees(FMath::Atan2(Gd.Y, Gd.X)) : YkYaw;
	Yaw = bIlk ? YkYaw : Yaw + FMath::FindDeltaAngleDegrees(Yaw, HdYaw) * (1.f - FMath::Exp(-7.f * Dt));
	bIlk = false;
	const float Zy = Zemin(W);
	Beden->SetWorldLocationAndRotation(FVector(W.X, W.Y, Zy + Taban), FRotator(0, Yaw - 90.f, 0));   // model +Y'ye bakar
	for (int32 k = 0; k < Halat.Num(); ++k) Halat[k]->SetVisibility(bBagli || k == HP);
	const FVector El = ElK != NAME_None ? Beden->GetSocketLocation(ElK) : FVector(W.X, W.Y, Zy + 125.f);
	auto Seg = [](UStaticMeshComponent* C, const FVector& A, const FVector& B)
	{
		const FVector D = B - A;
		C->SetWorldLocationAndRotation((A + B) * 0.5f, FRotationMatrix::MakeFromZ(D.GetSafeNormal(KINDA_SMALL_NUMBER, FVector::UpVector)).Rotator());
		C->SetWorldScale3D(FVector(0.035f, 0.035f, FMath::Max(3.f, D.Size()) / 100.f));
	};
	const float Sark = FVector::Dist(El, Uc) * 0.05f;   // gevşek halatın sarkması
	auto Nk = [&](float T) { return FMath::Lerp(El, Uc, T) - FVector(0, 0, 4.f * Sark * T * (1.f - T)); };
	for (int32 k = 0; k < HP; ++k) Seg(Halat[k], Nk((float)k / HP), Nk((k + 1.f) / HP));
	Seg(Halat[HP], El, FVector(W.X - Bk.X * 45.f, W.Y - Bk.Y * 45.f, Zy + 3.f));
}

void AKvHalatci::Kaldir() { SetActorHiddenInGame(true); }
