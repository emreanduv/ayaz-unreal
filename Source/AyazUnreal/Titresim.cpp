// Titresim.cpp — bkz. Titresim.h. UIKit yalnız iOS'ta, bu dosyada içeri alınır (Apple derleyicisi .cpp'yi Objective-C++ olarak derler).
#include "Titresim.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include <atomic>

#if PLATFORM_IOS
#include "Apple/PreAppleSystemHeaders.h"
#import <UIKit/UIKit.h>
#include "Apple/PostAppleSystemHeaders.h"
#endif

namespace
{
	std::atomic<bool> GHareketAz{ false };
	double GHareketAzT = -10.0;
}

void Titresim::Titret(int32 Ms, APlayerController* PC)
{
	if (Ms <= 0) return;
#if PLATFORM_IOS
	// Klasik vur(): ms <= 200 → impact({style}); Modern'de çağrılar en çok 110 ms (titre(2) = agir())
	const UIImpactFeedbackStyle St = Ms < 25 ? UIImpactFeedbackStyleLight : (Ms < 70 ? UIImpactFeedbackStyleMedium : UIImpactFeedbackStyleHeavy);
	dispatch_async(dispatch_get_main_queue(), ^{
		UIImpactFeedbackGenerator* Gen = [[UIImpactFeedbackGenerator alloc] initWithStyle:St];
		[Gen impactOccurred];
#if !__has_feature(objc_arc)
		[Gen release];
#endif
	});
#else
	// Klasik kol(): bağlı oyun kolunun motoru (masaüstü, Steam)
	if (PC)
	{
		const float Guc = Ms < 40 ? 0.35f : (Ms < 100 ? 0.6f : 1.f);
		PC->PlayDynamicForceFeedback(Guc, FMath::Min(Ms, 800) / 1000.f, true, true, true, true);
	}
#endif
	UE_LOG(LogTemp, Log, TEXT("KERVAN titresim %d ms"), Ms);
}

bool Titresim::HareketAzalt()
{
#if PLATFORM_IOS
	const double N = FPlatformTime::Seconds();
	if (N - GHareketAzT > 2.0)
	{
		GHareketAzT = N;
		dispatch_async(dispatch_get_main_queue(), ^{ GHareketAz = UIAccessibilityIsReduceMotionEnabled() ? true : false; });
	}
#endif
	return GHareketAz.load();
}
