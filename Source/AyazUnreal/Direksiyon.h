#pragma once
#include "CoreMinimal.h"

// Dokunmatik direksiyon (Klasik js/direksiyon.js). Kervan Yolu, Şehir Turu ve Ayaz'ın arabalı bölümleri aynı kodu kullanır.
struct FDireksiyon
{
	float Aci = 0.f;   // derece, sağ artı
	int32 Par = -1;    // tutan parmak, yoksa -1

	static FBox2D R(float Hv);   // ekrandaki yeri
	void Dokun(int32 Parmak, const FVector2D& P, bool bYeni, float Hv);
	float Tick(float Dt, const bool* Basili, bool bVar);   // -1..1; bVar yanlışken sıfırlanır
	void Ciz(class UCanvas* Canvas, float Hh) const;
	static int32 AyarTip();   // kayıtlı Ayarlar seçimi: 0 Oklar, 1 Direksiyon, 2 Otomatik (kayıt yoksa da)

private:
	float Son = 0.f, Bas = 0.f, BirT = 0.f;
};
