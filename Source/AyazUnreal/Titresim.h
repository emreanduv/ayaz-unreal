// Titresim.h — Mr. Anduv! titreşim çekirdeğinin Modern karşılığı (Klasik: kervan-yolu www/titresim.js v1 + js/his.js titre()).
// iPhone'da UIImpactFeedbackGenerator (Klasik'teki Capacitor Haptics impact ile aynı üç şiddet), masaüstünde bağlı oyun kolu.
#pragma once
#include "CoreMinimal.h"

class APlayerController;

namespace Titresim
{
	// Klasik titresim.js titret(ms): ms < 25 hafif, < 70 orta, değilse ağır vuruş; oyun kolunda en < 40 → 0,35, < 100 → 0,6, değilse 1.
	void Titret(int32 Ms, APlayerController* PC);
	// Cihazın "Hareketi azalt" ayarı (iOS UIAccessibilityIsReduceMotionEnabled; 2 sn'de bir ana iş parçacığında okunur).
	int32 YaziTercihi();   // telefonun yazı boyutu (iOS Dynamic Type): -1 küçük, 0 olağan, 1 büyük, 2 erişilebilirlik
	float AltPay();   // ana ekran çizgisinin payı (ekran yüksekliğinin oranı); sürüş düğmeleri bunun üstünde durur ki parmak oyundan çıkarmasın
	FVector2D GuvenliPay();   // çentik payı: ekran genişliğinin solda ve sağda düğme konmayacak oranı (iPhone'un kendi güvenli alanı; çevrilince yenilenir)
	bool HareketAzalt();
	bool SistemAcik();   // cihazın açık/koyu görünümü (Ayarlar › Tema › Sistem); 2 sn'de bir okunur
	FString Surum();     // uygulamanın sürümü (iOS paketi; yoksa proje ayarı)
}
