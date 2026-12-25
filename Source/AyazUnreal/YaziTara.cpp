// Yazı taraması (Issue #16): -yazitara=saved ile açılır. Sahnedeki her 3B yazının karşısına kamera koyar, saat saat çeker,
// yazının karedeki yerini günlüğe yazar ("YAZITARA dosya|saat|x0,y0,x1,y1|yazı"). Ölçümü Tools/yazi_kontrast.py yapar.
#include "YaziTara.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/TextRenderComponent.h"
#include "Containers/Ticker.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

bool YaziTaraVar()
{
	FString D;
	return FParse::Value(FCommandLine::Get(), TEXT("yazitara="), D);
}

namespace
{
	struct FTara
	{
		TWeakObjectPtr<UWorld> W;
		TWeakObjectPtr<ACameraActor> Kam;
		TArray<TWeakObjectPtr<UTextRenderComponent>> Yazilar;
		TFunction<void(int32)> SaatAyar;
		TFunction<bool(const UTextRenderComponent*)> Uygun;
		FString Dizin, On;
		int32 SaatN = 1, Saat = 0, I = -1;
		float T = 0.f;
		bool bCekildi = false;

		void Topla()
		{
			// aynı yazıdan (metin + boy) en çok iki tane: birbirinden en farklı yöne bakanlar, biri güneşte biri gölgede kalsın
			TMap<FString, TArray<UTextRenderComponent*>> Kume;
			for (TActorIterator<AActor> It(W.Get()); It; ++It)
			{
				if (It->IsHidden()) continue;
				TArray<UTextRenderComponent*> Tx; It->GetComponents(Tx);
				for (UTextRenderComponent* C : Tx)
				{
					if (!C->IsVisible() || C->Text.IsEmptyOrWhitespace() || (Uygun && !Uygun(C))) continue;
					Kume.FindOrAdd(FString::Printf(TEXT("%s|%.0f"), *C->Text.ToString(), C->WorldSize)).Add(C);
				}
			}
			Kume.KeySort(TLess<FString>());
			for (auto& K : Kume)
			{
				UTextRenderComponent* A = K.Value[0]; UTextRenderComponent* B = nullptr; float En = 0.9f;
				for (UTextRenderComponent* C : K.Value)
				{
					const float N = FVector::DotProduct(A->GetForwardVector(), C->GetForwardVector());
					if (N < En) { En = N; B = C; }
				}
				Yazilar.Add(A); if (B) Yazilar.Add(B);
				// özel yerleşen yazılar (ör. cephe değiştiren dükkân) örnekleme dışında kalmasın
				for (UTextRenderComponent* C : K.Value) if (C->ComponentHasTag(TEXT("HepTara"))) Yazilar.AddUnique(C);
			}
			UE_LOG(LogTemp, Warning, TEXT("YAZITARA %s: %d yazi, %d cesit"), *On, Yazilar.Num(), Kume.Num());
			UE_LOG(LogTemp, Warning, TEXT("YAZITARA PLAN %s|%d"), *On, SaatN);   // yazi_kontrast.py beklenen saatleri buradan okur
		}

		void Bak(const UTextRenderComponent* C) const
		{
			const FBox Kutu = C->CalcBounds(FTransform::Identity).GetBox();
			const FVector Orta = C->GetComponentLocation(), On3 = C->GetForwardVector();   // yazılar ortadan hizalı
			const float En = Kutu.GetSize().Y * C->GetComponentScale().Y;
			const FVector P = Orta + On3 * (En > 600.f ? En * 1.1f : FMath::Clamp(En * 3.f, 120.f, 900.f));   // yazı karenin ortasında, pozlamayı çevre belirler
			Kam->SetActorLocationAndRotation(P, (Orta - P).Rotation());
		}

		void Yaz(const UTextRenderComponent* C, APlayerController* PC)
		{
			const FBox Kutu = C->CalcBounds(FTransform::Identity).GetBox();
			FBox2D E(ForceInit);
			for (int32 k = 0; k < 4; ++k)
			{
				FVector2D S;
				// motorun kutusu dikeyde kayık: yazının merkezi bileşenin yeri, harf boyu satırın ~%72'si
				const FVector Ks(0.f, (k & 1 ? 0.5f : -0.5f) * Kutu.GetSize().Y, (k & 2 ? 0.36f : -0.36f) * Kutu.GetSize().Z);
				if (PC->ProjectWorldLocationToScreen(C->GetComponentTransform().TransformPosition(Ks), S)) E += S;
			}
			const FString Ad = FString::Printf(TEXT("%s_%02d_%d.png"), *On, I, Saat);
			FScreenshotRequest::RequestScreenshot(FPaths::Combine(Dizin, Ad), false, false);
			if (C->ComponentHasTag(TEXT("HepTara"))) UE_LOG(LogTemp, Warning, TEXT("TABELA OZEL %s"), *Ad);
			UE_LOG(LogTemp, Warning, TEXT("YAZITARA %s|%d|%.0f,%.0f,%.0f,%.0f|%s"), *Ad, Saat, E.Min.X, E.Min.Y, E.Max.X, E.Max.Y, *C->Text.ToString().Replace(TEXT("\n"), TEXT(" / ")));
		}

		bool Tik(float Dt)
		{
			UWorld* Wd = W.Get(); if (!Wd) return false;
			APlayerController* PC = Wd->GetFirstPlayerController(); if (!PC) return true;
			T += Dt;
			if (PC->MyHUD) PC->MyHUD->bShowHUD = false;
			if (I < 0)
			{
				if (T < 4.f) return true;   // sahne ve dokular otursun
				Topla();
				Kam = Wd->SpawnActor<ACameraActor>();
				if (Yazilar.Num() == 0 || !Kam.Get())
				{
					UE_LOG(LogTemp, Error, TEXT("YAZITARA hata: %s"), Yazilar.Num() == 0 ? TEXT("yazi yok") : TEXT("kamera kurulamadi"));
					FPlatformMisc::RequestExit(false, TEXT("yazitara")); return false;
				}
				Kam->GetCameraComponent()->SetFieldOfView(60.f); Kam->GetCameraComponent()->bConstrainAspectRatio = false;
				if (SaatAyar) SaatAyar(0);
				I = 0; T = -2.f;
			}
			if (I >= Yazilar.Num())
			{
				if (++Saat >= SaatN) { UE_LOG(LogTemp, Warning, TEXT("YAZITARA bitti")); FPlatformMisc::RequestExit(false, TEXT("yazitara")); return false; }
				if (SaatAyar) SaatAyar(Saat);
				I = 0; T = -2.f;   // pozlama yeni saate alışsın
				return true;
			}
			if (!Kam.Get()) { FPlatformMisc::RequestExit(false, TEXT("yazitara")); return false; }
			UTextRenderComponent* C = Yazilar[I].Get();
			if (!C) { ++I; T = 0.f; return true; }
			Bak(C); PC->SetViewTarget(Kam.Get());
			if (!bCekildi && T > 1.4f) { Yaz(C, PC); bCekildi = true; }
			else if (bCekildi && T > 1.6f) { ++I; T = 0.f; bCekildi = false; }
			return true;
		}
	};
}

void YaziTaraBaslat(UWorld* W, const FString& On, int32 SaatN, TFunction<void(int32)> SaatAyar, TFunction<bool(const UTextRenderComponent*)> Uygun)
{
	TSharedRef<FTara> S = MakeShared<FTara>();
	S->W = W; S->On = On; S->SaatN = SaatN; S->SaatAyar = MoveTemp(SaatAyar); S->Uygun = MoveTemp(Uygun);
	FParse::Value(FCommandLine::Get(), TEXT("yazitara="), S->Dizin);
	if (S->Dizin == TEXT("saved")) S->Dizin = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("YaziTara")));
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([S](float Dt) { return S->Tik(Dt); }));
}
