// Titresim.cpp — bkz. Titresim.h. UIKit yalnız iOS'ta, bu dosyada içeri alınır (Apple derleyicisi .cpp'yi Objective-C++ olarak derler).
#include "Titresim.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include <atomic>
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"   // HKEY_CURRENT_USER
#include "Windows/WindowsPlatformMisc.h"
#elif PLATFORM_MAC
#include <CoreFoundation/CoreFoundation.h>
#endif

#if PLATFORM_IOS
#include "Apple/PreAppleSystemHeaders.h"
#import <UIKit/UIKit.h>
#include "Apple/PostAppleSystemHeaders.h"
#endif

namespace
{
	std::atomic<float> GAltPay{ 0.f };
	std::atomic<bool> GHareketAz{ false };
	double GHareketAzT = -10.0;
	std::atomic<int32> GYaziBoy{ 0 };
	double GYaziBoyT = -10.0;
	std::atomic<bool> GSistemAcik{ false };
	double GSistemT = -10.0;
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

FVector2D Titresim::GuvenliPay()
{
#if PLATFORM_IOS
	static std::atomic<float> Sol{ 0.f }, Sag{ 0.f }; static double Tz = -10.0;
	if (const double N = FPlatformTime::Seconds(); N - Tz > 0.5)
	{
		Tz = N;
		dispatch_async(dispatch_get_main_queue(), ^{
			for (UIScene* Sh in [UIApplication sharedApplication].connectedScenes)
			{
				if (![Sh isKindOfClass:[UIWindowScene class]]) continue;
				for (UIWindow* Pn in ((UIWindowScene*)Sh).windows)
				{
					const CGFloat G = Pn.bounds.size.width; if (G < 1.0 || G < Pn.bounds.size.height) continue;   // yalnız yatay ekran
					Sol = (float)(Pn.safeAreaInsets.left / G); Sag = (float)(Pn.safeAreaInsets.right / G); GAltPay = (float)(Pn.safeAreaInsets.bottom / Pn.bounds.size.height); return;
				}
			}
		});
	}
	return FVector2D(FMath::Clamp(Sol.load(), 0.f, 0.12f), FMath::Clamp(Sag.load(), 0.f, 0.12f));
#else
	// deneme: -KvCentik=sol,sag (375 nokta yüksek ekranda nokta); -KvCentikDon ile telefon üç saniyede bir öbür yana çevrilir
	static const FVector2D P = []() { FString D, A, B; if (FParse::Value(FCommandLine::Get(), TEXT("KvCentik="), D, false) && D.Split(TEXT(","), &A, &B)) return FVector2D(FCString::Atof(*A), FCString::Atof(*B)) / 812.0; return FVector2D::ZeroVector; }();
	static const bool bDon = FParse::Param(FCommandLine::Get(), TEXT("KvCentikDon"));
	return bDon && ((int32)(FPlatformTime::Seconds() / 3.0) & 1) ? FVector2D(P.Y, P.X) : P;
#endif
}

float Titresim::AltPay()
{
#if PLATFORM_IOS
	GuvenliPay();   // payları yeniler
	return FMath::Clamp(GAltPay.load(), 0.f, 0.1f);
#else
	static const float P = []() { float A = 0.f; FParse::Value(FCommandLine::Get(), TEXT("KvAltPay="), A); return A / 375.f; }();   // deneme: -KvAltPay=21 (375 nokta yüksek ekranda nokta)
	return P;
#endif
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

int32 Titresim::YaziTercihi()
{
#if PLATFORM_IOS
	const double N = FPlatformTime::Seconds();
	if (N - GYaziBoyT > 2.0)
	{
		GYaziBoyT = N;
		dispatch_async(dispatch_get_main_queue(), ^{
			UIContentSizeCategory K = [UIApplication sharedApplication].preferredContentSizeCategory;
			int32 V = 0;   // iOS'un varsayılanı Large
			if (UIContentSizeCategoryIsAccessibilityCategory(K)) V = 2;
			else if (UIContentSizeCategoryCompareToCategory(K, UIContentSizeCategoryLarge) == NSOrderedDescending) V = 1;
			else if (UIContentSizeCategoryCompareToCategory(K, UIContentSizeCategoryMedium) == NSOrderedAscending) V = -1;
			GYaziBoy = V;
		});
	}
#endif
	return GYaziBoy.load();
}

bool Titresim::SistemAcik()
{
	const double N = FPlatformTime::Seconds();
	if (N - GSistemT > 2.0)
	{
		GSistemT = N;
#if PLATFORM_IOS
		dispatch_async(dispatch_get_main_queue(), ^{ GSistemAcik = [UIScreen mainScreen].traitCollection.userInterfaceStyle == UIUserInterfaceStyleLight; });
#elif PLATFORM_MAC
		// koyu görünümde "Dark" yazar, açıkta anahtar yoktur
		CFPreferencesAppSynchronize(kCFPreferencesAnyApplication);
		CFPropertyListRef V = CFPreferencesCopyAppValue(CFSTR("AppleInterfaceStyle"), kCFPreferencesAnyApplication);
		GSistemAcik = V == nullptr; if (V) CFRelease(V);
#elif PLATFORM_WINDOWS
		FString V; GSistemAcik = FWindowsPlatformMisc::QueryRegKey(HKEY_CURRENT_USER, TEXT("Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"), TEXT("AppsUseLightTheme"), V) && V == TEXT("1");
#endif
	}
	return GSistemAcik.load();
}

FString Titresim::Surum()
{
#if PLATFORM_IOS
	return FString([[NSBundle mainBundle] objectForInfoDictionaryKey:@"CFBundleShortVersionString"]);
#else
	FString V; GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), V, GGameIni); return V;
#endif
}
