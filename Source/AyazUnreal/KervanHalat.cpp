#include "KervanHalat.h"
#include "KervanIsci.h"
#include "AyazGame.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

void AKvHalatci::Kur(ACity* G)
{
	if (Kok || !G) return;
	Kok = NewObject<USceneComponent>(this); SetRootComponent(Kok); Kok->RegisterComponent();
	static const TCHAR* Ad[3] = { TEXT("Idle_Rail_Loop"), TEXT("Walk_Loop"), TEXT("Jog_Fwd_Loop") };
	for (int32 k = 0; k < 3; ++k) if (!(Hareket[k] = KvIsciHareket(Ad[k]))) return;
	Beden = KvIsciKur(this, Kok, G, FKvKiyafet(), Taban);   // Klasik isci: beyaz kask, sarı yelek, lacivert iş elbisesi
	if (!Beden) return;
	auto Parca = [&](UStaticMesh* M, UMaterialInterface* X) { UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(M); C->SetMaterial(0, X); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetupAttachment(Kok); C->RegisterComponent(); return C; };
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
