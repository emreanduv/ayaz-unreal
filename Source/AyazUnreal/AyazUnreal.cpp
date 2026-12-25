#include "Modules/ModuleManager.h"
#include "Misc/CoreDelegates.h"
#include "Kismet/KismetSystemLibrary.h"

// Oyun açıkken ekran kararmasın. Unreal bunu kendiliğinden yalnız masaüstünde yapar (UEngine::EnableScreenSaver, PLATFORM_DESKTOP).
// iPhone'da motor açılıştan sonra zamanlayıcıyı yeniden açtığı için DefaultEngine.ini'deki bEnableIdleTimer=False de gerekir.
class FAyazUnrealModul : public FDefaultGameModuleImpl
{
	virtual void StartupModule() override
	{
		FCoreDelegates::OnFEngineLoopInitComplete.AddLambda([]() { UKismetSystemLibrary::ControlScreensaver(false); });
	}
};
IMPLEMENT_PRIMARY_GAME_MODULE(FAyazUnrealModul, AyazUnreal, "AyazUnreal");
