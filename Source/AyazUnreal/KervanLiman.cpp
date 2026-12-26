// Kervan Yolu: liman çıkışı (Klasik index.html buildPortOps kapısı, portLogic, gateBlock, openDocs, docsPay).
// Kariyer: yük bağlanınca evrak penceresi, sonra kapıda durma ve bariyer. Serbest: bariyer araç yaklaşınca kendiliğinden kalkar.
#include "Tur.h"
#include "KervanSefer.h"
#include "KervanRapor.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

static FVector2D Sag(const FVector2D& D) { return FVector2D(-D.Y, D.X); }
static constexpr float GAdim = 2.2f;      // Klasik rota adımı (ds)
static constexpr float GKapiUzak = 53.f;  // Klasik'te ölçüldü: kapı (gi 41) tırın başlangıcından (17) 24 adım ileride

const TCHAR* KvKalemAd(int32 K, bool bTr)
{
	static const TCHAR* Ad[][2] = { { TEXT("Liman çıkış belgesi (ordino) ve irsaliye"), TEXT("Port release order and waybill") }, { TEXT("Antrepo ve elleçleme"), TEXT("Bonded storage and handling") },
		{ TEXT("KGM özel yük taşıma izin belgesi"), TEXT("Abnormal load road permit") }, { TEXT("Karayolu kullanım bedeli"), TEXT("Road use fee") },
		{ TEXT("Yol düzenlemesi protokolü (teminat ve kontrollük)"), TEXT("Road modification protocol (deposit and supervision)") } };
	return Ad[FMath::Clamp(K, 0, 4)][bTr ? 0 : 1];
}

void ATurHarita::KvKapiKur()
{
	// Klasik: kulübe 6,6 m sağda (2,6 × 2,8 × 2,6), bariyer gövdesi 5 m sağda, 9,9 m kol, "LİMAN ÇIKIŞ" levhası, görevli
	float S = 0.f; const float Hs = 4.f + GKapiUzak; int32 i = 0;
	while (i + 2 < Dug.Num() && S + FVector2D::Distance(Dug[i].P, Dug[i + 1].P) < Hs) { S += FVector2D::Distance(Dug[i].P, Dug[i + 1].P); ++i; }
	const FVector2D D = (Dug[i + 1].P - Dug[i].P).GetSafeNormal(), Rt = Sag(D), P = Dug[i].P + D * (Hs - S);
	KapiS = Hs;
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
	const FLinearColor Kirmizi(0.5f, 0.035f, 0.025f), Duvar(0.72f, 0.74f, 0.76f), Koyu(0.03f, 0.035f, 0.04f), Celik(0.45f, 0.47f, 0.5f);
	auto Yer = [&](float Ileri, float Yan, float Z0) { const FVector2D Q = P + D * Ileri + Rt * Yan; return FVector(Q.X, Q.Y, Z0); };
	const float Zy = Z(P), Zk = Z(P + Rt * 6.6f);
	// kulübe: beton taban, gövde, yola ve gelen araca bakan cam, kapı, saçaklı çatı
	G->ZOfs = Zk;
	G->Box(Yer(0, 6.6f, 0.f), FVector(3.f, 2.9f, 0.5f), Yaw, FLinearColor(0.5f, 0.5f, 0.48f), 4, 0.9f);
	G->Box(Yer(0, 6.6f, 1.55f), FVector(2.6f, 2.6f, 2.6f), Yaw, Duvar, 0, 0.6f);
	G->Box(Yer(0, 6.6f, 3.f), FVector(3.f, 3.f, 0.3f), Yaw, Kirmizi, 0, 0.5f);
	G->Box(Yer(-1.31f, 6.6f, 1.9f), FVector(0.05f, 2.f, 1.f), Yaw, Koyu, 0, 0.12f);
	G->Box(Yer(-0.35f, 5.29f, 1.9f), FVector(1.5f, 0.05f, 1.f), Yaw, Koyu, 0, 0.12f);
	G->Box(Yer(0.8f, 5.29f, 1.3f), FVector(0.8f, 0.05f, 2.f), Yaw, Celik, 0, 0.5f);
	EngelEkle(P + Rt * 6.6f, Yaw, 2.6f, 2.6f);
	// levha: gelen sürücüye bakar; kırmızı çerçeve, beyaz zemin, siyah yazı
	G->Box(Yer(-1.45f, 6.9f, 3.75f), FVector(0.08f, 4.2f, 1.f), Yaw, Kirmizi, 0, 0.5f);
	G->Box(Yer(-1.5f, 6.9f, 3.75f), FVector(0.03f, 4.f, 0.8f), Yaw, FLinearColor(0.9f, 0.9f, 0.88f), 1, 0.5f, 1.3f);
	for (float Yn : { 5.6f, 7.6f }) G->Box(Yer(-1.42f, Yn, 3.2f), FVector(0.08f, 0.08f, 0.5f), Yaw, Celik, 0, 0.4f);
	KapiYazi = NewObject<UTextRenderComponent>(this); LevhaYazisi(KapiYazi);
	KapiYazi->SetupAttachment(RootComponent); KapiYazi->RegisterComponent();
	KapiYazi->SetWorldLocationAndRotation(Yer(-1.53f, 6.9f, Zk + 3.75f) * 100.f, FRotator(0, Yaw + 180.f, 0));
	KapiYazi->SetHorizontalAlignment(EHTA_Center); KapiYazi->SetVerticalAlignment(EVRTA_TextCenter);
	KapiYazi->SetText(FText::FromString(TEXT("LİMAN ÇIKIŞ"))); KapiYazi->SetWorldSize(58.f); KapiYazi->SetTextRenderColor(FColor::Black);
	// bariyer gövdesi ve kol
	G->ZOfs = Zy;
	G->Box(Yer(0, 5.f, 0.55f), FVector(0.6f, 0.6f, 1.1f), Yaw, FLinearColor(0.85f, 0.55f, 0.05f), 0, 0.5f);
	G->ZOfs = 0.f;
	EngelDaire(P + Rt * 5.f, 0.35f);
	KapiKol = NewObject<USceneComponent>(this); KapiKol->SetupAttachment(RootComponent); KapiKol->RegisterComponent();
	KapiKol->SetWorldLocationAndRotation(Yer(0, 5.f, Zy + 1.15f) * 100.f, FRotator(0, Yaw, 0));
	auto Parca = [&](const FVector& L, const FVector& B, const FLinearColor& R)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetStaticMesh(G->Cube); C->SetMaterial(0, G->Mat(R, 0, 0.5f)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetupAttachment(KapiKol); C->RegisterComponent(); C->SetRelativeLocation(L * 100.f); C->SetRelativeScale3D(B);
	};
	for (int32 k = 0; k < 9; ++k) Parca(FVector(0, -0.55f - k * 1.1f, 0), FVector(0.16f, 1.1f, 0.16f), k % 2 ? FLinearColor(0.85f, 0.85f, 0.83f) : FLinearColor(0.62f, 0.03f, 0.02f));
	Parca(FVector(0, 0.45f, -0.05f), FVector(0.3f, 0.5f, 0.4f), Koyu);   // karşı ağırlık
	// görevli: kulübenin önünde, gelen araca bakar; turuncu yelek, sarı baret
	USkeletalMesh* Gv = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_Hero.SK_Hero")); UAnimSequence* An = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Gen/Chars/A_Armature_Idle_FoldArms_Loop.A_Armature_Idle_FoldArms_Loop"));
	UMaterialInterface* Atlas = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Gen/M_Atlas.M_Atlas"));
	if (Gv && An && Atlas && Gv->GetSkeleton() == An->GetSkeleton())
	{
		auto Mt = [&](const TCHAR* Tex, FLinearColor Tint, float Rough) -> UMaterialInterface*
		{
			UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(Atlas, this);
			if (UTexture* Tx = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/Gen/Tex/%s.%s"), Tex, Tex))) Mi->SetTextureParameterValue(TEXT("Tex"), Tx);
			Mi->SetVectorParameterValue(TEXT("Tint"), Tint); Mi->SetScalarParameterValue(TEXT("Rough"), Rough);
			return Mi;
		};
		const FBoxSphereBounds B = Gv->GetBounds(); const float Sc = 178.f / FMath::Max(1.f, B.BoxExtent.Z * 2.f);
		const FVector2D Gp = P - D * 2.4f + Rt * 5.9f;
		USkeletalMeshComponent* M = NewObject<USkeletalMeshComponent>(this);
		M->SetSkeletalMeshAsset(Gv); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCachedMaxDrawDistance(16000.f);
		M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
		M->SetupAttachment(RootComponent); M->RegisterComponent();
		M->SetWorldLocationAndRotation(FVector(Gp.X * 100.f, Gp.Y * 100.f, Z(Gp) * 100.f - (B.Origin.Z - B.BoxExtent.Z) * Sc), FRotator(0, Yaw + 90.f, 0)); M->SetWorldScale3D(FVector(Sc));
		UMaterialInterface* Ten = Mt(TEXT("T_Superhero_Male_Dark"), FLinearColor(1.35f, 1.08f, 0.92f), 0.55f);
		for (int32 k = 0; k < M->GetNumMaterials(); ++k) M->SetMaterial(k, M->GetMaterialSlotNames().IsValidIndex(k) && M->GetMaterialSlotNames()[k].ToString().ToLower().Contains(TEXT("eye")) ? G->Mat(FLinearColor(0.01f, 0.01f, 0.01f), 0, 0.2f, 0.f) : Ten);
		M->PlayAnimation(An, true);
		if (USkeletalMesh* Ky = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Gen/Chars/SK_Ranger.SK_Ranger")))
		{
			USkeletalMeshComponent* K = NewObject<USkeletalMeshComponent>(this);
			K->SetSkeletalMeshAsset(Ky); K->SetCollisionEnabled(ECollisionEnabled::NoCollision); K->SetCachedMaxDrawDistance(16000.f); K->SetupAttachment(M); K->RegisterComponent(); K->SetLeaderPoseComponent(M);
			UMaterialInterface* Yl = Mt(TEXT("T_Ranger_BaseColor"), FLinearColor(3.2f, 1.1f, 0.2f), 0.7f);
			for (int32 k = 0; k < K->GetNumMaterials(); ++k) K->SetMaterial(k, Yl);
		}
		for (const TCHAR* Kemik : { TEXT("Head"), TEXT("head") })
			if (M->GetBoneIndex(Kemik) != INDEX_NONE)
			{
				const FVector Hb = M->GetSocketLocation(Kemik);
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
				C->SetStaticMesh(G->Sph); C->SetMaterial(0, G->Mat(FLinearColor(0.9f, 0.6f, 0.02f), 0, 0.35f)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetupAttachment(RootComponent); C->RegisterComponent();
				C->SetWorldLocation(Hb + FVector(0, 0, 14.f)); C->SetWorldScale3D(FVector(0.29f, 0.25f, 0.2f)); C->SetWorldRotation(FRotator(0, Yaw, 0));
				C->AttachToComponent(M, FAttachmentTransformRules::KeepWorldTransform, Kemik);
				break;
			}
		EngelDaire(Gp, 0.3f);
	}
	else UE_LOG(LogTemp, Warning, TEXT("KERVAN kapi: gorevli yok (karakter icerigi eksik)"));
}

void ATurOyun::KvKapiSifirla()
{
	// Klasik portSetup: kariyerde 'kapiBekle', serbestte 'serbest'
	KvPst = KvSeferN > 0 && Arac == 2 ? 1 : 0; bKvKapiAcik = bKvBelge = bKvKesif = bKvKesOk = false; KvKes.Reset(); KvKolA = 0.f; KvKapiUyT = 0.f; KvKapiDurN = 0;
	if (H && H->KapiYazi) H->KapiYazi->SetText(FText::FromString(T(TEXT("LİMAN ÇIKIŞ"), TEXT("PORT EXIT"))));
	KvKapiKol(0.f);
}

void ATurOyun::KvKapiKol(float Dt)
{
	const float Hd = bKvKapiAcik ? 1.f : 0.f;
	KvKolA += FMath::Clamp(Hd - KvKolA, -Dt * 0.8f, Dt * 0.8f);
	// Klasik 1,45 radyan; kule segmenti 2,3 m yarıçaplı ve kendi şeridinde: kol tam dik durur ki yüke değmesin
	if (H && H->KapiKol) { FRotator R = H->KapiKol->GetRelativeRotation(); R.Roll = KvKolA * 90.f; H->KapiKol->SetRelativeRotation(R); }
}

void ATurOyun::KvBelgeAc()
{
	bKvBelge = true;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->bShowMouseCursor = true;
}

void ATurOyun::KvBelgeOde()
{
	// Klasik docsPay. Bedeller navlundan düşer (rapordaki kalemler); burada para hareketi yok
	if (!bKvBelge) return;
	bKvBelge = false; KvPst = 2; KvKapiUyT = 0.f;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->bShowMouseCursor = false;
	KvToastGoster(T(TEXT("Belgeler tamam. Liman çıkış kapısına git"), TEXT("Permits ready. Go to the port exit gate")), FLinearColor::FromSRGBColor(FColor(143, 240, 164)), 2.6f);
	KvSesYukle();
	if (KvParaS.Num() && Efk()) UGameplayStatics::PlaySound2D(this, KvParaS[FMath::RandHelper(KvParaS.Num())], 0.6f, FMath::FRandRange(0.94f, 1.06f));
	KvTitre(30);
}

void ATurOyun::KvBelgeSatir(TArray<FString>& Sart, TArray<TPair<FString, double>>& Bedel) const
{
	const int32 i = FMath::Clamp(KvSeferN, 1, GKsSeferSay) - 1;
	const FTCHARToUTF8 Tip(*KvIs);
	if (KvRapor::Agir(Tip.Get())) Sart.Add(T(TEXT("Hız: yerleşimde 30, dışında 50 km/sa."), TEXT("Speed: 30 km/h in built-up areas, 50 km/h outside.")));
	for (const FKsSatir& Sr : GKsSatir)
	{
		if (Sr.N != i || Sr.Dil != (bTr ? 0 : 1)) continue;
		const FString Et = GKsStr[Sr.Etiket];
		if (Et == T(TEXT("Taşıma izni"), TEXT("Road permit"))) Sart.Add(T(TEXT("Yalnız gece taşınır (22:00–06:00), gece ücreti navlunda."), TEXT("Night moves only (22:00–06:00), night rate included.")));
		if (Et == T(TEXT("Güvenlik refakati"), TEXT("Security escort"))) Sart.Add(T(TEXT("Önde {k} refakat eder, köy girişlerinde trafiği durdurur."), TEXT("{k} leads the convoy and holds traffic at village entries.")).Replace(TEXT("{k}"), GKsStr[Sr.Deger]));
	}
	KvRapor::FKalem L[KvRapor::KalemSay];
	const int32 N = KvRapor::Masraf(GKsSefer[i].Ucret, Tip.Get(), true, L);
	for (int32 k = 0; k < N; ++k) if (L[k].Ad <= KvRapor::Prot) Bedel.Add({ KvKalemAd(L[k].Ad, bTr), -L[k].Tl });
}

float ATurOyun::KvKapiKalan(float Sp) const
{
	// hız sabitleyici ve pilot: açılmamış kapıdan 8 adım önce durulur (Klasik hedefHiz dur = gi − 8)
	return (KvPst == 1 || KvPst == 2) && !bKvKapiAcik ? H->KapiS - 8.f * GAdim - Sp : -1.f;
}

void ATurOyun::KvKapiTick(float Dt, float& Gaz, bool& bEl)
{
	if (!bKervan || !H || H->KapiS <= 0.f || Faz != ETurFaz::Oyun || H->DugS.Num() < 2) return;
	KvKapiKol(Dt); KvKapiUyT -= Dt;
	if (KvPst == 3 || (KvPst == 1 && !bKvBagli)) return;
	const float Sp = RotaS(Ben.P), Hz = FMath::Abs(Ben.Hiz), Gi = H->KapiS;
	const FLinearColor Yesil = FLinearColor::FromSRGBColor(FColor(143, 240, 164));
	if (Sp > Gi + 2.f * GAdim) { KvPst = 3; bKvBelge = false; bKvKapiAcik = true; return; }
	if (KvPst == 0) { if (Sp >= Gi - 14.f * GAdim) bKvKapiAcik = true; return; }
	if (KvPst == 1)
	{
		if (Hz < 0.6f && !bKvBelge && !bKvKesif) KvBelgeAc();
		Gaz = 0.f; bEl = true; return;   // belgeler alınmadan yola çıkılmaz
	}
	if (Sp >= Gi - 10.f * GAdim && !bKvKapiAcik)
	{
		if (Hz < 0.8f)
		{
			bKvKapiAcik = true; ++KvKapiDurN; KvTitre(30);
			KvToastGoster(T(TEXT("Belgeler kontrol edildi, bariyer açılıyor. İyi yolculuklar!"), TEXT("Papers checked, barrier opening. Safe trip!")), Yesil, 2.2f);
			if (bOto) UE_LOG(LogTemp, Warning, TEXT("KERVAN kapi: tir kapiya %.1f m kala durdu, bariyer aciliyor, sure %.1f sn"), Gi - Sp, Sure);
		}
		else if (KvKapiUyT <= 0.f) { KvToastGoster(T(TEXT("Kapıda dur: belge kontrolü"), TEXT("Stop at the gate: paper check")), FLinearColor::FromSRGBColor(FColor(255, 224, 138)), 1.8f); KvKapiUyT = 2.5f; }
	}
	// Klasik gateBlock: kapalı kapıya 4 adım kala ileri gidilmez
	if (!bKvKapiAcik && Sp >= Gi - 4.f * GAdim)
	{
		const float Yr = FMath::DegreesToRadians(Ben.Yaw); const FVector2D F(FMath::Cos(Yr), FMath::Sin(Yr));
		Gaz = FMath::Min(Gaz, 0.f);
		if (FVector2D::DotProduct(Ben.V, F) > 0.f) { Ben.V = FVector2D::ZeroVector; Ben.Hiz = 0.f; }
	}
}

void ATurHUD::BelgePaneli(ATurOyun* O, float W, float Hh)
{
	// Klasik #docs: SEFER EVRAKI; açıklama, izin şartları, bedeller, toplam, ÖDE VE BELGELERİ AL
	const FLinearColor Beyaz(1.f, 1.f, 1.f), Sol(0.78f, 0.83f, 0.88f), Neg(1.f, 0.5f, 0.45f), Sari = FLinearColor::FromSRGBColor(FColor(242, 182, 50));
	TArray<FString> Sart; TArray<TPair<FString, double>> Bedel; O->KvBelgeSatir(Sart, Bedel);
	O->DugmeR.Reset(); O->DugmeId.Reset();   // pencere açıkken arkadaki düğmeler basılmaz
	DrawRect(FLinearColor(0.f, 0.03f, 0.08f, 0.6f), 0, 0, W, Hh);
	const float Pw = FMath::Min(W * 0.9f, (O->bDokunmatik ? 1500.f : 1050.f) * S), Px = (W - Pw) * 0.5f, Pad = 30.f * S, Ig = Pw - Pad * 2.f;
	float Ph = Hh;
	Sigdir(Hh - 16.f * S, [&]() -> float
	{
		const float Py = bOlcum ? 0.f : FMath::Max(8.f * S, (Hh - Ph) * 0.5f);
		DrawRect(FLinearColor(0.02f, 0.05f, 0.045f, 0.95f), Px, Py, Pw, Ph);
		DrawRect(FLinearColor(0.85f, 0.12f, 0.1f), Px, Py, Pw, 6.f * S);
		float Yk = Py + 20.f * S;
		Y(O->T(TEXT("SEFER EVRAKI"), TEXT("TRIP DOCUMENTS")), Px + Pad, Yk, 1.1f, Beyaz, false, true, Ig); Yk += Yuk(1.1f, true) + 8.f * S;
		Yk = Metin(O->T(TEXT("Limandan çıkan her yük için çıkış belgesi ve irsaliye alınır; ağır ve gabari dışı yükte özel izinler, ithal yükte antrepo ve gümrük de gerekir. Bedeller navlundan düşülür."),
			TEXT("Every load leaving the port needs a release order and waybill; abnormal loads also need road permits, imports bonded storage and customs. The fees come out of the freight.")), Px + Pad, Yk, Ig, 0.75f, Sol) + 12.f * S;
		if (Sart.Num())
		{
			const float Y0 = Yk; float Boy = Yuk(0.75f, true) + 20.f * S; for (const FString& Q : Sart) Boy += Yuk(0.75f) * Sar(TEXT("• ") + Q, Ig - 40.f * S, 0.75f).Num();
			DrawRect(FLinearColor(0.95f, 0.71f, 0.2f, 0.12f), Px + Pad, Y0, Ig, Boy); DrawRect(Sari, Px + Pad, Y0, 5.f * S, Boy);
			Yk += 10.f * S; Y(O->T(TEXT("İZİN ŞARTLARI"), TEXT("PERMIT CONDITIONS")), Px + Pad + 22.f * S, Yk, 0.75f, Beyaz, false, true, Ig - 40.f * S); Yk += Yuk(0.75f, true);
			for (const FString& Q : Sart) Yk = Metin(TEXT("• ") + Q, Px + Pad + 22.f * S, Yk, Ig - 40.f * S, 0.75f, Beyaz);
			Yk = Y0 + Boy + 12.f * S;
		}
		const float Lh = Yuk(0.8f), Sh = Lh * 1.3f; double Top = 0;
		auto Satir = [&](const FString& A, const FString& B, const FLinearColor& Ra, const FLinearColor& Rb)
		{
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.08f), Px + Pad, Yk + Sh - 1.f, Ig, 1.f);
			const float Dg = Gn(B, 0.8f), Ty = Yk + (Sh - Lh) * 0.5f;
			Y(A, Px + Pad, Ty, 0.8f, Ra, false, false, Ig - Dg - 24.f * S); Y(B, Px + Pw - Pad - Dg, Ty, 0.8f, Rb, false, false); Yk += Sh;
		};
		for (const auto& Q : Bedel) { Top += Q.Value; Satir(Q.Key, TEXT("-") + ATurOyun::KvTl(Q.Value), Sol, Neg); }
		Satir(O->T(TEXT("Toplam"), TEXT("Total")), ATurOyun::KvTl(Top), Beyaz, Beyaz);
		Yk += 16.f * S; const float Dh = DugY(74.f, 0.9f);
		D(O, 115, Px + Pad, Yk, Ig, Dh, O->T(TEXT("ÖDE VE BELGELERİ AL"), TEXT("PAY AND GET PERMITS")), true, 0.9f);
		Yk += Dh + 12.f * S;
		if (!O->bKvKesOk) { D(O, 116, Px + Pad, Yk, Ig, Dh, O->T(TEXT("GÜZERGÂHI DRONE İLE KEŞFET"), TEXT("SURVEY THE ROUTE BY DRONE")), false, 0.9f); Yk += Dh + 12.f * S; }   // Klasik #kesB
		Yk += 8.f * S;
		if (bOlcum) Ph = Yk;
		return Yk;
	});
}
