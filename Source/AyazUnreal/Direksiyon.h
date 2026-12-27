#pragma once
#include "CoreMinimal.h"

// Dokunmatik direksiyon (Klasik js/direksiyon.js). Kervan Yolu, Şehir Turu ve Ayaz'ın arabalı bölümleri aynı kodu kullanır.
struct FDireksiyon
{
	float Aci = 0.f;   // derece, sağ artı
	int32 Par = -1;    // tutan parmak, yoksa -1

	static FString AyarYolu();   // ayar dosyası; denemeler oyuncununkine dokunmaz
	static float Olcek(float Hv, float Wv) { return (Wv > 0.f ? FMath::Min(Hv, Wv * 1080.f / 1300.f) : Hv) / 1080.f; }   // dik ve kareye yakın ekranda düğmeler yan yana sığsın
	static float AltBosluk(float Hv, float Wv, float Birim);   // alt kenardan uzaklık: en az Birim, ana ekran çizgisi varsa onun 2 nokta üstü
	static FBox2D R(float Hv, float Wv = 0.f);   // ekrandaki yeri
	void Dokun(int32 Parmak, const FVector2D& P, bool bYeni, float Hv, float Wv = 0.f);
	float Tick(float Dt, const bool* Basili, bool bVar);   // -1..1; bVar yanlışken sıfırlanır
	void Ciz(class UCanvas* Canvas, float Hh, float Wv = 0.f) const;
	static int32 AyarTip();   // kayıtlı Ayarlar seçimi: 0 Oklar, 1 Direksiyon, 2 Otomatik (kayıt yoksa da)

private:
	float Son = 0.f, Bas = 0.f, BirT = 0.f;
};
