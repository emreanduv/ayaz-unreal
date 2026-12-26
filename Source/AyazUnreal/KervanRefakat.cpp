// Refakat kamyoneti (Klasik mkEsc, js/araclar.js): beyaz pikap, dört camlı turuncu tepe lambası, kasada direkli ve tavanda ikinci
// "DİKKAT GENİŞ YÜK" levhası. Önde bir, uzun yükte (kanat, kule) arkada bir tane daha yürür.
#include "Tur.h"
#include "AyazGame.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"

void LevhaYazisi(UTextRenderComponent* Tx);

void ATurArac::RefakatKur(ACity* G)
{
	auto Kume = [&](UMaterialInterface* M)
	{
		UInstancedStaticMeshComponent* I = NewObject<UInstancedStaticMeshComponent>(this);
		I->SetStaticMesh(G->Cube); I->SetMaterial(0, M); I->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		I->SetupAttachment(Govde); I->RegisterComponent(); return I;
	};
	auto Kutu = [](UInstancedStaticMeshComponent* I, FVector P, FVector B, float Yatik = 0.f) { I->AddInstance(FTransform(FRotator(0, 0, Yatik), P * 100.f, B)); };
	UInstancedStaticMeshComponent* Koyu = Kume(G->Mat(FLinearColor(0.02f, 0.022f, 0.025f), 0, 0.5f));
	UInstancedStaticMeshComponent* Sari = Kume(G->Mat(FLinearColor(0.89f, 0.54f, 0.03f), 0, 0.6f));
	UInstancedStaticMeshComponent* Kirm = Kume(G->Mat(FLinearColor(0.63f, 0.007f, 0.01f), 0, 0.6f));

	// tepe lambası: koyu taban, dört cam; 1. ve 3. ile 2. ve 4. sırayla yanar
	const float Lx = 0.35f, Lz = Yuk + 0.09f, Lg = 1.5f, Cg = (Lg - 0.06f) / 4.f;
	Kutu(Koyu, FVector(Lx, 0, Lz), FVector(0.34f, Lg, 0.09f));
	for (int32 s = -1; s <= 1; s += 2) Kutu(Koyu, FVector(Lx, s * (Lg * 0.5f - 0.18f), Lz - 0.08f), FVector(0.24f, 0.08f, 0.09f));
	UInstancedStaticMeshComponent* Sonuk = Kume(G->Mat(FLinearColor(0.35f, 0.12f, 0.01f), 0, 0.15f));
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector P(Lx, -Lg * 0.5f + 0.03f + Cg * (i + 0.5f), Lz + 0.1f);
		Kutu(Sonuk, P, FVector(0.3f, Cg - 0.03f, 0.13f));
		UStaticMeshComponent* Y = Par(G->Cube, P, FVector(0.305f, Cg - 0.02f, 0.135f), FRotator::ZeroRotator, G->Mat(FLinearColor(1.f, 0.33f, 0.01f), 1, 0.4f, 30.f));
		Y->SetCastShadow(false); Y->SetVisibility(false); Tepe.Add(Y);
	}

	// levha: sarı zemin, kenarında eğik kırmızı şeritler, siyah yazı; iki yüzü okunur
	auto Levha = [&](FVector P, float En, float By, float Harf)
	{
		Kutu(Sari, P, FVector(0.02f, En, By));
		const float Ks = By * 0.12f; const int32 N = 10; const float Ad = En / N;
		for (int32 i = 0; i < N; ++i) for (int32 s = -1; s <= 1; s += 2) Kutu(Kirm, P + FVector(0, -En * 0.5f + Ad * (i + 0.5f), s * (By - Ks) * 0.5f), FVector(0.026f, Ad * 0.45f, Ks * 0.92f), 25.f);
		for (int32 s = -1; s <= 1; s += 2) for (int32 k = 0; k < 3; ++k) Kutu(Kirm, P + FVector(0, s * (En - Ks) * 0.5f, By * (k - 1) * 0.27f), FVector(0.026f, Ks * 0.92f, By * 0.13f));
		for (int32 s = -1; s <= 1; s += 2)
		{
			UTextRenderComponent* T = NewObject<UTextRenderComponent>(this); LevhaYazisi(T);
			T->SetupAttachment(Govde); T->RegisterComponent();
			T->SetRelativeLocation((P + FVector(s * 0.022f, 0, 0)) * 100.f); T->SetRelativeRotation(FRotator(0, s > 0 ? 0.f : 180.f, 0));
			T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
			T->SetWorldSize(Harf); T->SetTextRenderColor(FColor::Black); LevhaYz.Add(T);
		}
	};
	for (int32 s = -1; s <= 1; s += 2) Kutu(Koyu, FVector(-2.35f, s * 0.78f, 1.65f), FVector(0.06f, 0.06f, 1.f));
	Kutu(Koyu, FVector(-2.35f, 0, 2.13f), FVector(0.06f, 1.62f, 0.06f));
	Levha(FVector(-2.39f, 0, 1.8f), 1.6f, 0.55f, 18.f);
	Levha(FVector(Lx, 0, Lz + 0.42f), 1.44f, 0.44f, 16.f);
	for (int32 s = -1; s <= 1; s += 2) Kutu(Koyu, FVector(Lx, s * 0.66f, Lz + 0.14f), FVector(0.04f, 0.04f, 0.2f));
}

void ATurArac::RefakatDil(bool bTr)
{
	for (UTextRenderComponent* T : LevhaYz) if (T) T->SetText(FText::FromString(bTr ? TEXT("DİKKAT GENİŞ YÜK") : TEXT("WIDE LOAD")));
}

void ATurArac::TepeYak(bool bIlk)
{
	for (int32 i = 0; i < Tepe.Num(); ++i) if (Tepe[i]) Tepe[i]->SetVisibility((i % 2 == 0) == bIlk);
}

void ATurOyun::KvDilYaz()
{
	for (ATurArac* A : { EskortA, EskortB }) if (A) A->RefakatDil(bTr);
	if (H) for (UTextRenderComponent* Tx : H->KvEdsYazi) if (Tx) Tx->SetText(FText::FromString(T(TEXT("EDS · Hız kontrolü"), TEXT("Speed camera"))));
}

float ATurOyun::KvBekleYeri(float Nom, bool bSon) const
{
	// Klasik ESC2 yolun 9 m sağında bekler; orada direk, levha ya da ağaç varsa en yakın boş yere kayar.
	// Başta şeride çıkış (14 m ileri), sonda şeritten sağa kayış da boş olmalı.
	auto Sag = [](const FVector2D& D) { return FVector2D(-D.Y, D.X); };
	auto Bos = [&](float S, float Of)
	{
		FVector2D D; const FVector2D P = RotaNokta(S, &D) + Sag(D) * Of;
		for (const FTurEngel& E : H->Engel)
		{
			const FVector2D Q = E.C - P; if (Q.SizeSquared() > FMath::Square(8.f + FMath::Max(E.HD, E.HE) * 1.5f)) continue;
			const float R = E.HE < 0.f ? E.HD : FMath::Max(E.HD, E.HE);   // dikdörtgende kaba pay
			if (FMath::Abs(FVector2D::DotProduct(Q, D)) < 5.f + R && FMath::Abs(FVector2D::DotProduct(Q, Sag(D))) < 1.7f + R) return false;
		}
		return true;
	};
	auto Uygun = [&](float S)
	{
		if (bSon) { for (float Of = 2.3f; Of <= 9.01f; Of += 1.34f) if (!Bos(S, Of)) return false; return true; }
		for (float d = 0.f; d <= 14.f; d += 2.f) if (!Bos(S + d, FMath::Max(2.3f, 9.f - d * 0.5f))) return false;
		return true;
	};
	for (float k = 0.f; k <= 60.f; k += 2.f) for (float Yn : { 1.f, -1.f }) if (Uygun(Nom + k * Yn))
	{
		UE_LOG(LogTemp, Warning, TEXT("KERVAN refakat bekleme: %s S %.0f -> %.0f"), bSon ? TEXT("son") : TEXT("bas"), Nom, Nom + k * Yn); return Nom + k * Yn;
	}
	UE_LOG(LogTemp, Warning, TEXT("KERVAN refakat bekleme: S %.0f cevresinde bos yer yok"), Nom); return Nom;
}

// Deneme (-KvRefakatFoto): öndeki ve arkadaki kamyonetin önden ve arkadan kareleri
void ATurOyun::KvRefakatFoto(float Dt)
{
	static const bool bAc = FParse::Param(FCommandLine::Get(), TEXT("KvRefakatFoto"));
	static int32 K = 0; static float T = 0.f; static ACameraActor* Km = nullptr;
	if (!bAc || K > 12 || Faz != ETurFaz::Oyun || !EskortB || EskortB->IsHidden() || Ben.Hiz < 6.f) return;
	T += Dt;
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC) return;
	ATurArac* A = K < 4 ? EskortA : EskortB;
	if (K >= 8 && K < 12)   // trafikte görünen bir araç: far ve stop
	{
		static TWeakObjectPtr<ATurArac> Tr; if (K == 8) { Tr = nullptr; for (const FTurSurucu& Tf : Trafikler) if (Tf.bOn && Tf.A && !Tf.A->IsHidden()) { Tr = Tf.A; break; } }
		if (!Tr.IsValid()) { if (K > 8) K = 8; return; } A = Tr.Get();
	}
	if (K == 12) { if (T > 0.6f) { PC->SetViewTarget(PC->GetPawn()); ++K; } return; }
	if (K % 2 == 0)
	{
		if (!Km) Km = GetWorld()->SpawnActor<ACameraActor>();
		const bool bArka = (K / 2) % 2 == 1;
		Km->AttachToActor(A, FAttachmentTransformRules::KeepRelativeTransform);
		const FVector P = bArka ? FVector(-750.f, -330.f, 300.f) : FVector(750.f, -380.f, 260.f);
		Km->SetActorRelativeLocation(P); Km->SetActorRelativeRotation((FVector(0, 0, 130.f) - P).Rotation());
		Km->GetCameraComponent()->SetFieldOfView(50.f); Km->GetCameraComponent()->bConstrainAspectRatio = false;
		PC->SetViewTarget(Km); T = 0.f; ++K;
	}
	else if (T > 1.2f) { static const TCHAR* Ad[6] = { TEXT("ref_on_a"), TEXT("ref_arka_a"), TEXT("ref_on_b"), TEXT("ref_arka_b"), TEXT("trafik_on"), TEXT("trafik_arka") }; Foto(Ad[K / 2]); ++K; T = -0.6f; }
}
