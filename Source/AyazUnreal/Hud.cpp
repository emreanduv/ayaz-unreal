#include "AyazGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"

void AAyazHUD::Txt(const FString& Str, float X, float Y, float Scale, FLinearColor C, bool bCenter, bool bBig)
{
	UFont* F = bBig ? GEngine->GetLargeFont() : GEngine->GetMediumFont();
	float W = 0, H = 0;
	Scale *= TB;
	GetTextSize(Str, W, H, F, Scale * S);
	const float PX = bCenter ? X - W * 0.5f : X;
	if (bPlaka) DrawRect(FLinearColor(0.01f, 0.012f, 0.02f, 0.8f * C.A), PX - 10.f * S, Y - 3.f * S, W + 20.f * S, H + 6.f * S);   // G154: kar ve ışık üstüne düşen yazı
	DrawText(Str, FLinearColor(0, 0, 0, C.A * 0.7f), PX + 2.f * S, Y + 2.f * S, F, Scale * S);
	DrawText(Str, C, PX, Y, F, Scale * S);
	if (bTara && C.A > 0.6f) { const FColor Q = C.ToFColor(true); Tara.Add(FString::Printf(TEXT("%.0f,%.0f,%.0f,%.0f|%d,%d,%d|%s"), PX, Y, PX + W, Y + H, Q.R, Q.G, Q.B, *Str)); }
}

void AAyazHUD::DrawRect(FLinearColor C, float X, float Y, float W, float H)
{
	if (Canvas && W >= Canvas->SizeX * 0.99f && H >= Canvas->SizeY * 0.99f && C.A > 0.3f) Tara.Reset();   // perdenin altında kalan yazı ölçülmez
	AHUD::DrawRect(C, X, Y, W, H);
}

void AAyazHUD::Btn(AAyazGameMode* GM, int32 Id, float X, float Y, float W, float H, const FString& Label, bool bSel, float Scale)
{
	const bool bHover = GM->Hover == Id;
	const FLinearColor Fill = bSel ? FLinearColor(0.95f, 0.55f, 0.15f, 0.92f) : FLinearColor(0.02f, 0.025f, 0.035f, bHover ? 0.9f : 0.72f);
	DrawRect(Fill, X, Y, W, H);
	const FLinearColor Edge = bSel || bHover ? FLinearColor(1.f, 0.7f, 0.35f, 1.f) : FLinearColor(0.6f, 0.65f, 0.75f, 0.5f);
	DrawRect(Edge, X, Y, W, 2.f * S);
	DrawRect(Edge, X, Y + H - 2.f * S, W, 2.f * S);
	DrawRect(Edge, X, Y, 2.f * S, H);
	DrawRect(Edge, X + W - 2.f * S, Y, 2.f * S, H);
	Txt(Label, X + W * 0.5f, Y + H * 0.5f - 16.f * Scale * TB * S, Scale, bSel ? FLinearColor(0.05f, 0.03f, 0.02f) : FLinearColor(0.93f, 0.94f, 0.97f), true);
	GM->BtnRects.Add(FBox2D(FVector2D(X, Y), FVector2D(X + W, Y + H)));
	GM->BtnIds.Add(Id);
}

void AAyazHUD::DrawHUD()
{
	Super::DrawHUD();
	AAyazGameMode* GM = Cast<AAyazGameMode>(GetWorld()->GetAuthGameMode());
	if (!GM || !Canvas) return;
	GM->BtnRects.Reset();
	GM->BtnIds.Reset();
	static const bool bKt = FParse::Param(FCommandLine::Get(), TEXT("KvKontrast"));
	if (bKt)
	{
		for (const FString& Q : Tara) UE_LOG(LogTemp, Display, TEXT("HUDYAZI %s|%s"), *TaraAd, *Q);
		Tara.Reset(); bTara = !GM->ShotAd.IsEmpty(); TaraAd = GM->ShotAd; GM->ShotAd.Reset();
	}
	const float W = Canvas->ClipX, H = Canvas->ClipY;
	S = H / 1080.f; bPlaka = false;
	TB = GM->bTouchUI ? 1.7f : 1.f;
	const FLinearColor White(0.93f, 0.94f, 0.97f), Amber(1.f, 0.62f, 0.22f), Dim(0.6f, 0.65f, 0.75f, 0.9f);
	const FString Sig = TEXT("Bir Mr. Anduv! yapımıdır.");

	auto Sign = [&]() { TGuardValue<bool> Pl(bPlaka, true); Txt(Sig, W * 0.5f, H - 60.f * S, 0.9f, Dim, true, false); };

	if (GM->Phase == EAyazPhase::Comic)
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 1.f), 0, 0, W, H);
		static const TCHAR* Names[2][3] = { { TEXT("C_yard"), TEXT("C_crate"), TEXT("C_door") }, { TEXT("C_rustem"), TEXT("C_dawn"), nullptr } };
		static const TCHAR* Tr[2][3] = {
			{ TEXT("Karaköy. Gece yarısı. Kar, antreponun kapısını çoktan gömmüştü."),
			  TEXT("Rüstem'in sandıkları limandan buraya iniyordu. Mühür sahte, kâğıtlar tertemiz."),
			  TEXT("Kepenk aralıktı. İçeriden çay kokusu ve silah yağı geliyordu.") },
			{ TEXT("Rüstem yere düştüğünde, sandıklardaki sırrı da yanında götürmek istedi."),
			  TEXT("Sabah ezanı Haliç'in üstüne yayılırken kar hâlâ yağıyordu."), nullptr } };
		static const TCHAR* En[2][3] = {
			{ TEXT("Karaköy. Midnight. The snow had long since buried the warehouse door."),
			  TEXT("Rüstem's crates came up from the port. Fake seals, spotless papers."),
			  TEXT("The shutter was ajar. It smelled of tea and gun oil inside.") },
			{ TEXT("When Rüstem went down, he meant to take the crates' secret with him."),
			  TEXT("Morning prayer rolled over the Golden Horn. Still snowing."), nullptr } };
		const int32 Set = FMath::Clamp(GM->ComicSet, 0, 1), Idx = FMath::Clamp(GM->ComicIdx, 0, 2);
		if (Names[Set][Idx])
		{
			const FString Path = FString::Printf(TEXT("/Game/Gen/Tex/%s.%s"), Names[Set][Idx], Names[Set][Idx]);
			UTexture2D* Tx = LoadObject<UTexture2D>(nullptr, *Path);
			const float IW = W * 0.62f, IH = IW * 0.625f;
			const float IX = (W - IW) * 0.5f, IY = H * 0.06f;
			const float A = FMath::Clamp(GM->ComicT * 2.5f, 0.f, 1.f);
			DrawRect(FLinearColor(0.9f, 0.88f, 0.82f, A), IX - 6.f * S, IY - 6.f * S, IW + 12.f * S, IH + 12.f * S);
			if (Tx) DrawTexture(Tx, IX, IY, IW, IH, 0, 0, 1, 1, FLinearColor(A, A, A, 1.f));
			const FString Cap = GM->bTr ? Tr[Set][Idx] : En[Set][Idx];
			const int32 Chars = FMath::Clamp(FMath::FloorToInt(GM->ComicT * 45.f), 0, Cap.Len());
			Txt(Cap.Left(Chars), W * 0.5f, IY + IH + 40.f * S, 1.0f, FLinearColor(0.95f, 0.92f, 0.85f), true);
			Txt(GM->T(TEXT("Devam için dokun"), TEXT("Tap to continue")), W * 0.5f, H - 90.f * S, 0.7f, Dim, true, false);
		}
		return;
	}
	if (GM->Phase == EAyazPhase::Lang)
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.02f, 0.55f), 0, 0, W, H);
		Txt(TEXT("AYAZ"), W * 0.5f, H * 0.2f, 4.2f, White, true);
		Txt(TEXT("KÖPRÜ  ·  THE BRIDGE"), W * 0.5f, H * 0.2f + 135.f * S, 1.1f, Amber, true);
		Txt(TEXT("Dil seçin  /  Choose your language"), W * 0.5f, H * 0.47f, 1.0f, White, true);
		const float BW = 300.f * S, BH = 74.f * S, Y = H * 0.55f;
		Btn(GM, 1, W * 0.5f - BW - 20.f * S, Y, BW, BH, TEXT("Türkçe"), false, 1.1f);
		Btn(GM, 2, W * 0.5f + 20.f * S, Y, BW, BH, TEXT("English"), false, 1.1f);
		Sign();
		return;
	}
	if (GM->Phase == EAyazPhase::Menu)
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.02f, 0.35f), 0, 0, W, H);
		Txt(TEXT("AYAZ"), 90.f * S, 70.f * S, 3.0f, White);
		Txt(GM->T(TEXT("Köprü"), TEXT("The Bridge")), 96.f * S, 175.f * S, 1.1f, Amber);
		const float TW = 300.f * S, TH = 70.f * S, TY = 300.f * S;
		Btn(GM, 10, 90.f * S, TY, TW, TH, GM->T(TEXT("Serbest Sürüş"), TEXT("Free Ride")), GM->Mode == 0, 1.0f);
		Btn(GM, 11, 90.f * S + TW + 16.f * S, TY, TW, TH, GM->T(TEXT("Kovalamaca"), TEXT("The Chase")), GM->Mode == 1, 1.0f);
		Btn(GM, 12, 90.f * S + (TW + 16.f * S) * 2.f, TY, TW, TH, GM->T(TEXT("Antrepo"), TEXT("Warehouse")), GM->Mode == 2, 1.0f);
		DrawRect(FLinearColor(0.01f, 0.012f, 0.02f, 0.75f), 90.f * S, TY + TH + 16.f * S, TW * 3.f + 32.f * S, 260.f * S);
		const float CX = 120.f * S;
		float CY = TY + TH + 40.f * S;
		if (GM->Mode == 0)
		{
			Txt(GM->T(TEXT("Karlı gece, Galata Köprüsü."), TEXT("Snowy night on the Galata Bridge.")), CX, CY, 1.0f, White); CY += 50.f * S;
			Txt(GM->T(TEXT("Eminönü'nden Kabataş'a sahil yolunda dilediğin gibi sür."), TEXT("Drive the coast road from Eminönü to Kabataş at your own pace.")), CX, CY, 0.75f, Dim); CY += 38.f * S;
			Txt(GM->T(TEXT("Yol buz tutmuş: fren mesafesine dikkat."), TEXT("The road is icy: mind your braking distance.")), CX, CY, 0.75f, Dim);
		}
		else if (GM->Mode == 2)
		{
			Txt(GM->T(TEXT("Karaköy antreposu, gece yarısı."), TEXT("Karaköy warehouse, midnight.")), CX, CY, 1.0f, White); CY += 50.f * S;
			Txt(GM->T(TEXT("Rüstem'in adamları sandıkların arkasında. Hepsini temizle."), TEXT("Rüstem's men are dug in behind the crates. Clear them all.")), CX, CY, 0.75f, Dim); CY += 38.f * S;
			Txt(GM->T(TEXT("Nişan otomatik. Ağır çekim ve atlayışla üstünlüğü al."), TEXT("Aiming is automatic. Win it with bullet time and shootdodge.")), CX, CY, 0.75f, Dim); CY += 38.f * S;
			if (!GM->bTouchUI) Txt(GM->T(TEXT("WASD yürü · fare kamera · Boşluk atla · Shift ağır çekim"), TEXT("WASD move · mouse camera · Space dive · Shift bullet time")), CX, CY, 0.7f, Amber, false, false);
		}
		else
		{
			Txt(GM->T(TEXT("Bölüm 1923 · Köprüden kaçış"), TEXT("Chapter 1923 · Escape over the bridge")), CX, CY, 1.0f, White); CY += 50.f * S;
			Txt(GM->T(TEXT("Arkanda üç ekip aracı var. Kabataş'a kadar yakalanmadan ulaş."), TEXT("Three patrol cars on your tail. Reach Kabataş without being boxed in.")), CX, CY, 0.75f, Dim); CY += 38.f * S;
			Txt(GM->T(TEXT("Yavaşladıkça takip barı dolar. Trafiği kalkan gibi kullan."), TEXT("Slow down and the pursuit bar fills. Use the traffic as cover.")), CX, CY, 0.75f, Dim); CY += 38.f * S;
			if (GM->BestTime > 0.f) Txt(FString::Printf(TEXT("%s %.1f s"), *GM->T(TEXT("En iyi süre:"), TEXT("Best time:")), GM->BestTime), CX, CY, 0.75f, Amber);
		}
		Btn(GM, 20, 90.f * S, TY + TH + 296.f * S, 300.f * S, 74.f * S, GM->T(TEXT("BAŞLA"), TEXT("START")), true, 1.2f);
		if (!GM->bTouchUI) Txt(GM->T(TEXT("W/S gaz-fren   A/D direksiyon   Boşluk el freni   Esc menü"), TEXT("W/S throttle-brake   A/D steer   Space handbrake   Esc menu")), 90.f * S, H - 120.f * S, 0.7f, Dim, false, false);
		Sign();
		return;
	}

	// ---------------- in game / end
	bPlaka = GM->Phase == EAyazPhase::Play;
	if (GM->Mode == 2)
	{
		if (GM->Phase == EAyazPhase::Play && GM->Hero)
		{
			Txt(GM->T(TEXT("SAĞLIK"), TEXT("HEALTH")), 60.f * S, 40.f * S, 0.75f, Dim);
			DrawRect(FLinearColor(1, 1, 1, 0.15f), 60.f * S, 80.f * S * TB, 420.f * S, 14.f * S);
			DrawRect(FLinearColor(0.85f, 0.2f, 0.15f), 60.f * S, 80.f * S * TB, 420.f * S * FMath::Clamp(GM->Hero->HP / 100.f, 0.f, 1.f), 14.f * S);
			Txt(GM->T(TEXT("AĞIR ÇEKİM"), TEXT("BULLET TIME")), 60.f * S, 110.f * S * TB, 0.75f, Dim);
			const FString AmmoS = GM->Shells > 0 ? FString::Printf(TEXT("%s  %d"), *GM->T(TEXT("POMPALI"), TEXT("SHOTGUN")), GM->Shells)
				: (GM->ReloadT > 0.f ? GM->T(TEXT("ŞARJÖR DEĞİŞİYOR"), TEXT("RELOADING")) : FString::Printf(TEXT("%s %d / 12"), *GM->T(TEXT("Mermi"), TEXT("Ammo")), GM->Ammo));
			if (GM->ShotgunPickup && GM->ShotgunPickup->IsVisible()) Txt(GM->T(TEXT("Yerde pompalı var!"), TEXT("A shotgun on the floor!")), W * 0.5f, H * 0.3f, 1.0f, Amber, true);
			Txt(AmmoS, 60.f * S, 180.f * S * TB, 0.8f, GM->ReloadT > 0.f ? FLinearColor(1.f, 0.4f, 0.3f) : White);
			DrawRect(FLinearColor(1, 1, 1, 0.15f), 60.f * S, 150.f * S * TB, 420.f * S, 10.f * S);
			DrawRect(GM->bSlow ? FLinearColor(1.f, 0.85f, 0.4f) : Amber, 60.f * S, 150.f * S * TB, 420.f * S * GM->SlowOn, 10.f * S);
			Txt(FString::Printf(TEXT("%s %d/3   %s %d   %.0f s"), *GM->T(TEXT("Aşama"), TEXT("Stage")), GM->Stage, *GM->T(TEXT("Kalan:"), TEXT("Left:")), GM->FoesLeft, GM->RunTime), W * 0.5f, 40.f * S, 0.9f, White, true);
			if (GM->StageMsgT > 0.f)
			{
				const FLinearColor Mc(1.f, 0.7f, 0.3f, FMath::Clamp(GM->StageMsgT, 0.f, 1.f));
				FString Msg;
				if (GM->bReinforced && GM->Stage == 2) Msg = GM->T(TEXT("Takviye geldi! Yan kapı"), TEXT("Reinforcements! Side door"));
				else if (GM->Stage == 1) Msg = GM->T(TEXT("Yükleme alanı"), TEXT("Loading bay"));
				else if (GM->Stage == 2) Msg = GM->T(TEXT("Kepenk açıldı · Ana salon"), TEXT("Shutter open · Main hall"));
				else Msg = GM->T(TEXT("Ofis · Rüstem içeride"), TEXT("Office · Rüstem is inside"));
				Txt(Msg, W * 0.5f, H * 0.22f, 1.4f, Mc, true);
			}
			if (GM->TeaMsgT > 0.f) Txt(GM->T(TEXT("Sıcak çay · +35"), TEXT("Hot tea · +35")), W * 0.5f, H * 0.3f, 1.0f, FLinearColor(1.f, 0.55f, 0.2f, FMath::Clamp(GM->TeaMsgT, 0.f, 1.f)), true);
			if (GM->Target && !GM->Target->bDead && PlayerOwner)
			{
				FVector2D Sp;
				if (PlayerOwner->ProjectWorldLocationToScreen(GM->Target->Chest() + FVector(0, 0, 20.f), Sp))
				{
					const float R = 70.f * S, Lw = 26.f * S, Th = 3.f * S;
					const FLinearColor Bc = GM->Target->HitT > 0.f ? FLinearColor(1.f, 0.25f, 0.2f, 0.9f) : FLinearColor(1.f, 0.7f, 0.3f, 0.8f);
					for (int32 cx = -1; cx <= 1; cx += 2)
						for (int32 cy = -1; cy <= 1; cy += 2)
						{
							const float X0 = Sp.X + cx * R, Y0 = Sp.Y + cy * R * 1.4f;
							DrawRect(Bc, cx < 0 ? X0 : X0 - Lw, Y0 - Th * 0.5f, Lw, Th);
							DrawRect(Bc, X0 - Th * 0.5f, cy < 0 ? Y0 : Y0 - Lw, Th, Lw);
						}
				}
			}
			if (GM->Slow < 0.9f) DrawRect(FLinearColor(0.3f, 0.2f, 0.05f, 0.12f * (1.f - GM->Slow)), 0, 0, W, H);
			if (GM->bTouchUI)
			{
				TGuardValue<bool> Pl(bPlaka, false);   // düğmenin kendi zemini var
				const FBox2D St = AAyazGameMode::TouchRect2(0, W, H);
				DrawRect(FLinearColor(0.02f, 0.025f, 0.035f, 0.28f), St.Min.X, St.Min.Y, St.GetSize().X, St.GetSize().Y);
				const FVector2D C = GM->StickTouch >= 0 ? GM->StickO : St.GetCenter();
				const FVector2D K = C + GM->StickV * 150.f * S;
				DrawRect(FLinearColor(1.f, 0.62f, 0.22f, 0.55f), K.X - 45.f * S, K.Y - 45.f * S, 90.f * S, 90.f * S);
				const TCHAR* L[] = { nullptr, TEXT("ATLA"), TEXT("AĞIR ÇEKİM") };
				const TCHAR* LE[] = { nullptr, TEXT("DIVE"), TEXT("SLOW-MO") };
				for (int32 k = 1; k <= 2; ++k)
				{
					const FBox2D R = AAyazGameMode::TouchRect2(k, W, H);
					DrawRect(FLinearColor(0.02f, 0.025f, 0.035f, 0.8f), R.Min.X, R.Min.Y, R.GetSize().X, R.GetSize().Y);
					DrawRect(Amber, R.Min.X, R.Max.Y - 4.f * S, R.GetSize().X, 4.f * S);
					Txt(GM->bTr ? L[k] : LE[k], R.GetCenter().X, R.GetCenter().Y - 20.f * S, 0.8f, White, true);
				}
				const FBox2D Pz = AAyazGameMode::TouchRect(5, W, H);
				DrawRect(FLinearColor(0.02f, 0.025f, 0.035f, 0.8f), Pz.Min.X, Pz.Min.Y, Pz.GetSize().X, Pz.GetSize().Y);
				Txt(TEXT("II"), Pz.GetCenter().X, Pz.GetCenter().Y - 20.f * S, 1.f, White, true);
			}
		}
		if (GM->Phase == EAyazPhase::End)
		{
			DrawRect(FLinearColor(0.f, 0.f, 0.02f, 0.82f), 0, 0, W, H);
			const bool bWin = GM->Result == 4;
			Txt(bWin ? GM->T(TEXT("ANTREPO TEMİZ"), TEXT("WAREHOUSE CLEARED")) : GM->T(TEXT("VURULDUN"), TEXT("YOU'RE DOWN")), W * 0.5f, H * 0.28f, 3.0f, bWin ? Amber : FLinearColor(1.f, 0.3f, 0.25f), true);
			Txt(bWin ? FString::Printf(TEXT("%s  %.1f s"), *GM->T(TEXT("Rüstem'in adamları dağıldı."), TEXT("Rüstem's crew is finished.")), GM->RunTime)
				: GM->T(TEXT("Siper al, ağır çekimi kullan."), TEXT("Take cover, use bullet time.")), W * 0.5f, H * 0.28f + 115.f * S * TB, 1.0f, White, true);
			const float BW = 300.f * S, BH = 72.f * S, Y = H * 0.58f;
			Btn(GM, 30, W * 0.5f - BW - 20.f * S, Y, BW, BH, GM->T(TEXT("Tekrar"), TEXT("Retry")), true, 1.1f);
			Btn(GM, 31, W * 0.5f + 20.f * S, Y, BW, BH, GM->T(TEXT("Menü"), TEXT("Menu")), false, 1.1f);
			Sign();
		}
		return;
	}
	if (GM->bTouchUI && GM->Phase == EAyazPhase::Play)
	{
		TGuardValue<bool> Pl(bPlaka, false);
		const TCHAR* Labels[] = { TEXT("<"), TEXT(">"), nullptr, nullptr, nullptr, TEXT("II") };
		const FString L2 = GM->T(TEXT("FREN"), TEXT("BRAKE")), L3 = GM->T(TEXT("GAZ"), TEXT("GAS")), L4 = GM->T(TEXT("EL FRENİ"), TEXT("HANDBRAKE"));
		for (int32 k = 0; k < 6; ++k)
		{
			if (k < 2 && GM->TekerVar())
			{
				if (k) continue;
				GM->Teker.Ciz(Canvas, H);
				const FVector2D Ot = FDireksiyon::R(H).GetCenter();
				Txt(TEXT("1923"), Ot.X, Ot.Y - 16.f * S, 0.75f, FLinearColor::FromSRGBColor(FColor(243, 211, 90)), true);
				continue;
			}
			const FBox2D R = AAyazGameMode::TouchRect(k, W, H);
			const FVector2D Sz = R.GetSize();
			DrawRect(FLinearColor(0.02f, 0.025f, 0.035f, 0.8f), R.Min.X, R.Min.Y, Sz.X, Sz.Y);
			DrawRect(FLinearColor(1.f, 0.62f, 0.22f, 0.5f), R.Min.X, R.Max.Y - 4.f * S, Sz.X, 4.f * S);
			const FString Lb = k == 2 ? L2 : (k == 3 ? L3 : (k == 4 ? L4 : FString(Labels[k])));
			Txt(Lb, R.GetCenter().X, R.GetCenter().Y - 22.f * S, k < 2 ? 2.0f : 0.9f, White, true);
		}
	}

	const float Kmh = FMath::Abs(GM->Fs) * 3.6f;
	const float SpY = GM->bTouchUI ? H * 0.5f - 160.f * S : H - 190.f * S;
	Txt(FString::Printf(TEXT("%d"), FMath::RoundToInt(Kmh)), W - 140.f * S, SpY, 3.2f, White, true);
	Txt(TEXT("km/h"), W - 140.f * S, SpY + 105.f * S, 0.8f, Dim, true);
	const float Left = FMath::Max(0.f, GM->City->Len - 35.f - GM->PD);
	Txt(FString::Printf(TEXT("Kabataş  %d m"), FMath::RoundToInt(Left)), 60.f * S, 50.f * S, 1.0f, White);
	const float Prog = 1.f - Left / FMath::Max(1.f, GM->City->Len - 35.f - 12.f);
	DrawRect(FLinearColor(1, 1, 1, 0.15f), 60.f * S, 100.f * S, 420.f * S, 6.f * S);
	DrawRect(Amber, 60.f * S, 100.f * S, 420.f * S * FMath::Clamp(Prog, 0.f, 1.f), 6.f * S);
	if (GM->Mode == 1)
	{
		Txt(GM->T(TEXT("TAKİP"), TEXT("PURSUIT")), 60.f * S, 130.f * S, 0.8f, Dim);
		DrawRect(FLinearColor(1, 1, 1, 0.15f), 60.f * S, 170.f * S, 420.f * S, 14.f * S);
		const FLinearColor HC = FMath::Lerp(FLinearColor(0.2f, 0.45f, 1.f), FLinearColor(1.f, 0.1f, 0.08f), GM->Heat);
		DrawRect(HC, 60.f * S, 170.f * S, 420.f * S * GM->Heat, 14.f * S);
		Txt(FString::Printf(TEXT("%.1f s"), GM->RunTime), 500.f * S, 160.f * S, 0.8f, Dim);
	}
	if (GM->Phase == EAyazPhase::Play && GM->Countdown > 0.f)
	{
		const int32 N = FMath::CeilToInt(GM->Countdown);
		Txt(FString::Printf(TEXT("%d"), N), W * 0.5f, H * 0.3f, 5.f, Amber, true);
	}
	if (GM->Phase == EAyazPhase::End)
	{
		DrawRect(FLinearColor(0.f, 0.f, 0.02f, 0.82f), 0, 0, W, H);
		FString Title, Sub;
		if (GM->Result == 1) { Title = GM->T(TEXT("KURTULDUN"), TEXT("YOU GOT AWAY")); Sub = FString::Printf(TEXT("%s  %.1f s"), *GM->T(TEXT("Kabataş'a vardın."), TEXT("You made it to Kabataş.")), GM->RunTime); }
		else if (GM->Result == 2) { Title = GM->T(TEXT("YAKALANDIN"), TEXT("BUSTED")); Sub = GM->T(TEXT("Ekip araçları seni sıkıştırdı."), TEXT("The patrol cars boxed you in.")); }
		else { Title = TEXT("KABATAŞ"); Sub = GM->T(TEXT("Sahil yolunun sonu. Kar hâlâ yağıyor."), TEXT("End of the coast road. Still snowing.")); }
		Txt(Title, W * 0.5f, H * 0.28f, 3.4f, GM->Result == 2 ? FLinearColor(1.f, 0.3f, 0.25f) : Amber, true);
		Txt(Sub, W * 0.5f, H * 0.28f + 125.f * S, 1.0f, White, true);
		const float BW = 300.f * S, BH = 72.f * S, Y = H * 0.55f;
		Btn(GM, 30, W * 0.5f - BW - 20.f * S, Y, BW, BH, GM->T(TEXT("Tekrar"), TEXT("Retry")), true, 1.1f);
		Btn(GM, 31, W * 0.5f + 20.f * S, Y, BW, BH, GM->T(TEXT("Menü"), TEXT("Menu")), false, 1.1f);
		Sign();
	}
}
