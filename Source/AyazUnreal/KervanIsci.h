// Kervan Yolu: saha işçisi (Tools/isci_kiyafet.py): iş elbisesi, reflektörlü yelek, baret, bot, eldiven. Kapı görevlisi, vinç işaretçisi ve halatlı görevli aynı seti giyer.
#pragma once
#include "CoreMinimal.h"

class ACity;
class USkeletalMeshComponent;
class UAnimSequence;

struct FKvKiyafet
{
	FColor Baret = FColor(0xf4, 0xf4, 0xf0), Yelek = FColor(0xd8, 0xf2, 0x1a), Is = FColor(0x2b, 0x3a, 0x55);   // Klasik isci: kask, yelek, pantolon
};
/** Model +Y'ye bakar. Taban: ayak tabanını zemine oturtan yükseklik (cm). İçerik eksikse nullptr. */
USkeletalMeshComponent* KvIsciKur(AActor* Sahip, USceneComponent* Kok, ACity* G, const FKvKiyafet& K, float& Taban);
UAnimSequence* KvIsciHareket(const TCHAR* Ad);
