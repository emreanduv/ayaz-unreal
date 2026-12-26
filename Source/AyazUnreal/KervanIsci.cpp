#include "KervanIsci.h"
#include "AyazGame.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceDynamic.h"

UAnimSequence* KvIsciHareket(const TCHAR* Ad)
{
	return LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Gen/Chars/A_Armature_%s.A_Armature_%s"), Ad, Ad));
}

USkeletalMeshComponent* KvIsciKur(AActor* Sahip, USceneComponent* Kok, ACity* G, const FKvKiyafet& K, float& Taban)
{
	USkeletalMesh* Gv = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_Isci.SK_Isci"));
	UMaterialInterface* Atlas = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/M_Atlas.M_Atlas"));
	UAnimSequence* An = KvIsciHareket(TEXT("Idle_Loop"));
	if (!Sahip || !G || !Gv || !Atlas || !An || Gv->GetSkeleton() != An->GetSkeleton()) { UE_LOG(LogTemp, Warning, TEXT("KERVAN isci: gorevli yok (karakter icerigi eksik)")); return nullptr; }
	const FBoxSphereBounds B = Gv->GetBounds(); const float Sc = 181.f / FMath::Max(1.f, B.BoxExtent.Z * 2.f);   // baretle 1,81 m
	Taban = -(B.Origin.Z - B.BoxExtent.Z) * Sc;
	USkeletalMeshComponent* M = NewObject<USkeletalMeshComponent>(Sahip);
	M->SetSkeletalMeshAsset(Gv); M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetupAttachment(Kok); M->RegisterComponent(); M->SetWorldScale3D(FVector(Sc));
	UMaterialInstanceDynamic* Ten = UMaterialInstanceDynamic::Create(Atlas, Sahip);
	if (UTexture* Tx = LoadObject<UTexture>(nullptr, TEXT("/Game/Gen/Tex/T_Superhero_Male_Dark.T_Superhero_Male_Dark"))) Ten->SetTextureParameterValue(TEXT("Tex"), Tx);
	Ten->SetVectorParameterValue(TEXT("Tint"), FLinearColor(1.35f, 1.08f, 0.92f)); Ten->SetScalarParameterValue(TEXT("Rough"), 0.55f);
	auto R = [](const FColor& C) { return FLinearColor::FromSRGBColor(C); };
	const TArray<FName> Ad = M->GetMaterialSlotNames(); int32 Bilinen = 0;
	for (int32 k = 0; k < M->GetNumMaterials(); ++k)
	{
		const FString A = Ad.IsValidIndex(k) ? Ad[k].ToString() : FString(); UMaterialInterface* X = nullptr;
		if (A == TEXT("Ten")) X = Ten;
		else if (A == TEXT("Goz")) X = G->Mat(FLinearColor(0.01f, 0.01f, 0.01f), 0, 0.2f, 0.f);
		else if (A == TEXT("Is")) X = G->Mat(R(K.Is), 0, 0.9f);
		else if (A == TEXT("Yelek")) X = G->Mat(R(K.Yelek), 0, 0.8f);
		else if (A == TEXT("Reflektor")) X = G->Mat(FLinearColor(0.62f, 0.65f, 0.65f), 0, 0.3f);
		else if (A == TEXT("Bot")) X = G->Mat(FLinearColor(0.03f, 0.02f, 0.014f), 0, 0.7f);
		else if (A == TEXT("Eldiven")) X = G->Mat(FLinearColor(0.32f, 0.18f, 0.06f), 0, 0.85f);
		else if (A == TEXT("Baret")) X = G->Mat(R(K.Baret), 0, 0.3f);
		if (X) { M->SetMaterial(k, X); ++Bilinen; }
	}
	if (Bilinen != 8) UE_LOG(LogTemp, Warning, TEXT("KERVAN isci: malzeme yuvasi %d (8 olmali)"), Bilinen);
	return M;
}
