// Kervan Yolu: kılavuz halatı ve onu tutan yer görevlisi (Klasik js/santiye.js klavuzHalat). Yük kalkarken görevli yandan yükü izler, altına girmez.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KervanHalat.generated.h"

class ACity;
class USkeletalMeshComponent;
class UAnimSequence;

UCLASS()
class AKvHalatci : public AActor
{
	GENERATED_BODY()
public:
	void Kur(ACity* G);
	void Basla(const FVector& A, const FVector& B, const FVector& Tir);   // taşıma hattı (cm); görevli hattın tır yanında durur
	FVector YanYon() const { return FVector(N.X, N.Y, 0.f); }              // hattan görevliye
	void Adim(const FVector& Uc, float ZeminUc, TFunctionRef<float(const FVector2D&)> Zemin, float Dt, bool bBagli);   // Uc: halatın yüke bağlandığı nokta
	void Kaldir();
	FVector2D Yer() const { return W; }
	bool Hazir() const { return Beden != nullptr; }
private:
	UPROPERTY() USceneComponent* Kok = nullptr;
	UPROPERTY() USkeletalMeshComponent* Beden = nullptr;
	static constexpr int32 HP = 8;
	UPROPERTY() TArray<UStaticMeshComponent*> Halat;   // HP parça elden yüke (hafif sarkar) + elden yere inen boş uç
	UPROPERTY() UAnimSequence* Hareket[3] = { nullptr, nullptr, nullptr };   // bekle, yürü, koş
	FVector2D N = FVector2D(0, 1), W = FVector2D::ZeroVector, Orta = FVector2D::ZeroVector, Hat = FVector2D(1, 0);
	FName ElK = NAME_None; float Taban = 0.f, Hiz = 0.f, Yaw = 0.f; int32 Hr = -1; bool bIlk = true;
};
