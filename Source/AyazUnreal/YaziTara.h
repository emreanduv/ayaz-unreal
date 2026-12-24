// Yazı taraması (Issue #16): yalnız -yazitara= ile çalışır, oyunda etkisi yoktur.
#pragma once
#include "CoreMinimal.h"
class UWorld;
class UTextRenderComponent;
bool YaziTaraVar();
void YaziTaraBaslat(UWorld* W, const FString& On, int32 SaatN, TFunction<void(int32)> SaatAyar, TFunction<bool(const UTextRenderComponent*)> Uygun);
