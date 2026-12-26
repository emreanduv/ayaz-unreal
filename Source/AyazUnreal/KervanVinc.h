// Kervan Yolu: saha paletli vinci (Klasik index.html vincYap, vincYonel, halatCiz, askiKur). Alt şasi sabit, üst yapı döner, bom yatar, halat bom ucundan iner.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KervanVinc.generated.h"

class ACity;

UCLASS()
class AKvVinc : public AActor
{
	GENERATED_BODY()
public:
	// Klasik BOM_L 90 m kule montajı içindir. Modern sahada 91 m ötede dönen gerçek türbin var (kanat ucu yerden ≈41 m); indirmeye
	// yeten 36 m bom o yüksekliğin altında kalır. Klasik iki vinci aynı vincYap ile kurar: saha (BOM_L 90 m, sarı) ve liman (64 m, kırmızı).
	// Kur'a bom boyu ve renk verilir; verilmezse sahadaki 36 m sarı vinç.
	void Kur(ACity* G, const FTransform& Yer, float BomM = 36.f, bool bLiman = false);   // kök burada kurulur; doğuş yeri köksüz aktörde tutulmaz
	void Yonel(const FVector& P, float Dt);                       // kancayı noktanın üstüne getirir (Dt 0: hemen); cm
	void Kanca(const FVector& P);                                 // halatı bom ucundan P'ye çizer, kanca bloğunu P'ye koyar
	void Aski(const FVector& Orta, float YawD, const float* KasaX, int32 N, float UstCm, bool bVar);   // kiriş + sapanlar
	void AskiKule(const FVector& Orta, const FVector& Eksen, float YariCm, float RCm, bool bVar);   // kule segmenti (KervanMontaj.cpp); Eksen: ince uca
	static FVector KuleKanca(const FVector& Orta, const FVector& Eksen, float YariCm, float RCm);
	void Hal();                                                   // boşta: kanca bom ucunun 24 m altında, sapan yok
	FVector BomUcu() const;
	static constexpr float KirisUst = 220.f, KancaUst = 220.f + 760.f * 0.55f;   // yük tepesinden kirişe ve kancaya (Klasik askiKur: 2,2 m; + L·0,55)
private:
	UPROPERTY() USceneComponent* Kok = nullptr;
	UPROPERTY() USceneComponent* Ust = nullptr;
	UPROPERTY() USceneComponent* BomK = nullptr;
	UPROPERTY() USceneComponent* KancaK = nullptr;
	UPROPERTY() UStaticMeshComponent* Kiris = nullptr;
	UPROPERTY() TArray<UStaticMeshComponent*> Halat;   // kaldırma halatı (3 düşüm)
	UPROPERTY() TArray<UStaticMeshComponent*> Pend;    // direkten bom başına
	UPROPERTY() TArray<UStaticMeshComponent*> Sapan;   // 2 (kanca → kiriş) + 4 × 3 (kiriş → kasa)
	UStaticMeshComponent* Par(UStaticMesh* M, USceneComponent* P, FVector L, FVector Sz, FRotator R, UMaterialInterface* Mt, bool bGolge = true);
	static void Seg(UStaticMeshComponent* C, const FVector& A, const FVector& B);
	void PendCiz();
	float Bom = 36.f, Dl = 14.f;   // bom ve direk boyu, m (Klasik DL = max(14, bom · 0,28))
	float Luf = 0.22f;
	FVector SonYan = FVector(1, 0, 0);
};
