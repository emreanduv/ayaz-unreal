// KERVAN YOLU BÖLÜMÜ — Bandırma Limanı → Edincik yolu rüzgâr sahası (Tur.cpp'nin sonunda dahil edilir).
// Altın kural: gerçek rota, arazi, yerleşim ve türbinler Kervan Yolu'nun verisinden (Tools/kervan_hazirla.py → KervanVeri.h).
// Dünya düz değil: gerçek SRTM arazisi, yol profili en çok %8 eğimle; araçlar yamaçta eğilir, yokuşta yavaşlar.
#include "KervanVeri.h"

float ATurHarita::Arazi(const FVector2D& P) const
{
	if (!ArzNI) return 0.f;
	float Fi = (P.X - ArzX0) / ArzH, Fj = (P.Y - ArzY0) / ArzH;
	Fi = FMath::Clamp(Fi, 0.f, ArzNI - 1.001f); Fj = FMath::Clamp(Fj, 0.f, ArzNJ - 1.001f);
	// çizilen örgüyle aynı çözünürlük: kaba paftada (100 m) araç da kaba yüzeye oturur, toprağa gömülmez
	const int32 Ti = FMath::Min(FMath::FloorToInt(Fi) / 40, PaftaNI - 1), Tj = FMath::Min(FMath::FloorToInt(Fj) / 40, PaftaNJ - 1);
	const int32 Ad = PaftaAd.Num() ? PaftaAd[Ti * PaftaNJ + Tj] : 1;
	auto Kose = [&](float F, int32 T0, int32 N, int32& K0, int32& K1, float& W)
	{
		const int32 Son = FMath::Min(T0 + 40, N - 1);
		K0 = FMath::Min(T0 + FMath::FloorToInt((F - T0) / Ad) * Ad, Son - 1);
		K1 = FMath::Min(K0 + Ad, Son);
		W = FMath::Clamp((F - K0) / FMath::Max(1, K1 - K0), 0.f, 1.f);
	};
	int32 I0, I1, J0, J1; float A, B;
	Kose(Fi, Ti * 40, ArzNI, I0, I1, A); Kose(Fj, Tj * 40, ArzNJ, J0, J1, B);
	auto V = [&](int32 i, int32 j) { return ArzZ[i * ArzNJ + j]; };
	// örgü üçgenleriyle birebir (CreateGridMeshTriangles köşegeni: (i+1,j)–(i,j+1))
	if (A + B <= 1.f) return V(I0, J0) + A * (V(I1, J0) - V(I0, J0)) + B * (V(I0, J1) - V(I0, J0));
	return V(I1, J1) + (1.f - A) * (V(I0, J1) - V(I1, J1)) + (1.f - B) * (V(I1, J0) - V(I1, J1));
}

float ATurHarita::Z(const FVector2D& P) const
{
	if (!bKervan) return 0.f;
	float En = 1e9f, Zy = 0.f, HW = 4.f;
	for (int32 i : Yakin(P))
	{
		float T = 0.f;
		const float D = SegUz(P, Dug[Yol[i].A].P, Dug[Yol[i].B].P, &T);
		if (D < En) { En = D; Zy = FMath::Lerp(DugZ[Yol[i].A], DugZ[Yol[i].B], T); HW = Yol[i].HW; }
	}
	float Za = Arazi(P);
	if (bLiman && LimanIci(P)) Za = 3.f;   // liman betonu
	if (SekiZ > -999.f)
	{
		const FVector2D Q = P - SekiC;
		if (FMath::Abs(FVector2D::DotProduct(Q, SekiF)) < 30.f && FMath::Abs(FVector2D::DotProduct(Q, Sag(SekiF))) < 22.5f) Za = FMath::Max(Za, SekiZ);
	}
	// Görünen yüzeyle birebir: yol şeridi + banket (HW+1.8) üstünde yol profili, dışında doğrudan çizilen arazi örgüsü.
	// Eskiden HW+2..HW+8 arası yol yüksekliğine çekiliyordu: yol kenarına park eden araç çimenin üstünde havada duruyordu (Emre 8 Ara).
	if (En > HW + 2.6f) return Za;
	const float A = FMath::Clamp((En - (HW + 1.8f)) / 0.8f, 0.f, 1.f);
	return FMath::Lerp(Zy, Za, A);
}

FRotator ATurHarita::Duz(const FVector2D& P, float Yaw) const
{
	if (!bKervan) return FRotator(0, Yaw, 0);
	const float Yr = FMath::DegreesToRadians(Yaw);
	const FVector2D F(FMath::Cos(Yr), FMath::Sin(Yr)), Rt = Sag(F);
	const float Zf = Z(P + F * 1.4f), Zb = Z(P - F * 1.4f), Zr = Z(P + Rt * 0.8f), Zl = Z(P - Rt * 0.8f);
	const FVector Fw = FVector(F.X, F.Y, (Zf - Zb) / 2.8f).GetSafeNormal(), Sg = FVector(Rt.X, Rt.Y, (Zr - Zl) / 1.6f).GetSafeNormal();
	return FRotationMatrix::MakeFromXY(Fw, Sg).Rotator();
}

bool ATurHarita::Doga(const TCHAR* Ad, const FVector2D& P, float Zz, float Yaw, float Olc, float Uzak, bool bGolge)
{
	const FString K(Ad);
	if (DogaYok.Contains(K)) return false;
	UHierarchicalInstancedStaticMeshComponent** Hp = DogaHavuz.Find(K);
	if (!Hp)
	{
		UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Gen/Doga/SM_%s.SM_%s"), Ad, Ad));
		if (!M) { DogaYok.Add(K, true); UE_LOG(LogTemp, Warning, TEXT("DOGA yok: %s"), Ad); return false; }
		UHierarchicalInstancedStaticMeshComponent* Hm = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
		Hm->SetStaticMesh(M);
		Hm->SetupAttachment(RootComponent);
		Hm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Hm->SetCastShadow(bGolge);
		if (Uzak > 0.f) Hm->SetCullDistances(0, (int32)(Uzak * 100.f));
		Hm->RegisterComponent();
		Hp = &DogaHavuz.Add(K, Hm);
	}
	(*Hp)->AddInstance(FTransform(FRotator(0, Yaw, 0), FVector(P.X * 100.f, P.Y * 100.f, Zz * 100.f), FVector(Olc)), true);
	return true;
}

void ATurHarita::Ruzgar(float Dt)
{
	for (int32 i = 0; i < Rotorlar.Num(); ++i)
		if (Rotorlar[i]) Rotorlar[i]->AddLocalRotation(FRotator(0, 0, Dt * (78.f + (i % 5) * 4.f)));
}

void ATurHarita::KurKervan(ACity* InG)
{
	G = InG;
	G->bHier = true;
	bKervan = true; AgacVar();
	const double KurBas = FPlatformTime::Seconds();
	const bool bMob = PLATFORM_IOS || PLATFORM_ANDROID;
	// ---- arazi ızgarası
	ArzX0 = GKvIzX0; ArzY0 = GKvIzY0; ArzH = GKvIzH; ArzNI = GKvIzNI; ArzNJ = GKvIzNJ;
	ArzZ.SetNumUninitialized(ArzNI * ArzNJ);
	for (int32 k = 0; k < ArzNI * ArzNJ; ++k) ArzZ[k] = GKvYuk[k] * 0.1f;
	// liman sahası ve gerçek yola bağlantı yolu (Klasik BAG_U): arazi önce düzlenir
	TArray<FVector> Bag; LimanHazirla(GKvYol, (int32)UE_ARRAY_COUNT(GKvYol) / 3, Bag); KvBasS = 37.4f;   // Klasik'te tır rota başından 17 adım (2,2 m) ileride başlar
	// kara maskesi: deniz üstü değilse kara (her yere sürülür)
	MkX0 = ArzX0 - ArzH * 0.5f; MkY0 = ArzY0 - ArzH * 0.5f; MkH = ArzH; MkNI = ArzNI; MkNJ = ArzNJ;
	Maske.Init(0, MkNI * MkNJ);
	for (int32 k = 0; k < MkNI * MkNJ; ++k) Maske[k] = ArzZ[k] > -0.5f ? 1 : 0;

	// ---- yol: gerçek rota tek zincir, iki şeritli. Rota verisi 40 m aralıklı; Klasik'teki gibi sık noktalı tek eğriye çevrilir
	// (Catmull-Rom, düzde ≈10 m, virajda düğüm başına en çok 4° dönecek kadar sık, en sık Klasik'in 2,2 m aralığı). Çizilen yol, trafik, şerit desteği, uyarılar ve yol sınırı aynı zinciri kullanır: ayrı çizgi kullanınca
	// virajda destek aracı orta çizgide, trafik kenar çizgisinin dışında gidiyordu.
	const int32 NVeri = (int32)UE_ARRAY_COUNT(GKvYol) / 3;
	const int32 NBag = Bag.Num(), NTum = NBag + NVeri;
	auto Vr3 = [&](int32 i) { i = FMath::Clamp(i, 0, NTum - 1); return i < NBag ? Bag[i] : FVector(GKvYol[(i - NBag) * 3], GKvYol[(i - NBag) * 3 + 1], GKvYol[(i - NBag) * 3 + 2]); };
	auto Vr = [&](int32 i) { return FVector2D(Vr3(i)); };
	KvVeriDug.Reset();
	for (int32 i = 0; i < NTum; ++i)
	{
		if (i >= NBag) KvVeriDug.Add(Dug.Num());   // yalnız gerçek rotanın düğümleri
		const FVector2D P0 = Vr(i - 1), P1 = Vr(i), P2 = Vr(i + 1), P3 = Vr(i + 2);
		auto Egri = [&](float t) { const float t2 = t * t, t3 = t2 * t; return (P1 * 2.f + (P2 - P0) * t + (P0 * 2.f - P1 * 5.f + P2 * 4.f - P3) * t2 + (P1 * 3.f - P0 - P2 * 3.f + P3) * t3) * 0.5f; };
		int32 Adim = 1;
		if (i + 1 < NTum)
		{
			float Don = 0.f; FVector2D Y0 = Egri(0.05f) - P1;   // bu aralıkta yolun toplam dönüşü
			for (int32 k = 1; k < 20; ++k) { const FVector2D Y1 = Egri((k + 1) * 0.05f) - Egri(k * 0.05f); Don += FMath::Abs(FMath::Atan2(FVector2D::CrossProduct(Y0, Y1), FVector2D::DotProduct(Y0, Y1))); Y0 = Y1; }
			const float Uz = FVector2D::Distance(P1, P2);
			Adim = FMath::Max3(1, FMath::RoundToInt(Uz / 10.f), FMath::Min(FMath::CeilToInt(FMath::RadiansToDegrees(Don) / 4.f), FMath::CeilToInt(Uz / 2.2f)));
		}
		for (int32 k = 0; k < Adim; ++k)
		{
			const float t = (float)k / Adim;
			Dug.Add({ Egri(t), FString() });
			DugZ.Add(FMath::Lerp((float)Vr3(i).Z, (float)Vr3(i + 1).Z, t));
		}
	}
	const int32 NY = Dug.Num();
	Kom.SetNum(Dug.Num());
	for (int32 i = 0; i + 1 < NY; ++i)
	{
		FTurYol R; R.A = i; R.B = i + 1; R.HW = GKvHW;
		const FVector2D AB = Dug[i + 1].P - Dug[i].P;
		R.Len = AB.Size(); R.Dir = AB / FMath::Max(R.Len, 0.01f);
		Kom[i].Add(Yol.Num()); Kom[i + 1].Add(Yol.Num());
		Yol.Add(R);
	}
	IsikOfset.Init(-1.f, Dug.Num());
	for (int32 k = 0; k < 34; ++k) Capa.Add(KvDug(k * 3));
	for (int32 yi = 0; yi < Yol.Num(); ++yi)
	{
		const FTurYol& Y = Yol[yi];
		const FVector2D A = Dug[Y.A].P, B = Dug[Y.B].P;
		const float Pd = Y.HW + 10.f;
		for (int32 I = FMath::FloorToInt((FMath::Min(A.X, B.X) - Pd) / GHucre); I <= FMath::FloorToInt((FMath::Max(A.X, B.X) + Pd) / GHucre); ++I)
			for (int32 J = FMath::FloorToInt((FMath::Min(A.Y, B.Y) - Pd) / GHucre); J <= FMath::FloorToInt((FMath::Max(A.Y, B.Y) + Pd) / GHucre); ++J)
			{
				const FVector2D Cm((I + 0.5f) * GHucre, (J + 0.5f) * GHucre);
				if (SegUz(Cm, A, B) < Pd + GHucre * 0.71f) Izgara.FindOrAdd(HucreAnahtar(I, J)).Add(yi);
			}
	}
	KvHedef = Dug.Last().P;

	GokKur();
#if !(PLATFORM_IOS || PLATFORM_ANDROID)
	// hacimli bulutlar (Unreal gökyüzü): Mac/Steam
	if (UMaterialInterface* BulutM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst")))
	{
		UVolumetricCloudComponent* Bc = NewObject<UVolumetricCloudComponent>(this);
		Bc->SetupAttachment(RootComponent); Bc->RegisterComponent();
		Bc->SetMaterial(BulutM);
		Bc->SetLayerBottomAltitude(2.2f); Bc->SetLayerHeight(5.f);
		// kare hızı: bulut ışın adımlarını azalt (görüntü farkı küçük, Kervan FPS 46 → 32 düşüşünün bir kısmı)
		Bc->SetViewSampleCountScale(0.5f);
		Bc->SetReflectionViewSampleCountScale(0.25f);
		Bc->SetShadowViewSampleCountScale(0.5f);
		Bc->SetShadowReflectionViewSampleCountScale(0.25f);
	}
#endif
	// Emre'nin notu (1.0.28, iPhone): gündüz gökyüzünün üstü simsiyah, ufukta beyaz bant. Telefonda gök atmosferi
	// çizilmiyor, ufku yalnız yükseklik sisi boyuyor. Telefonda (ya da -GokTavan ile Mac'te) 4 km yükseğe, 250 km'lik,
	// ince, ışıklı bir gök örtüsü: tepede mavi, ufka doğru sis onu soluk maviye açar. Gölge düşürmez, çarpışmaz.
	if (PLATFORM_IOS || PLATFORM_ANDROID || FParse::Param(FCommandLine::Get(), TEXT("GokTavan")))
		if (UStaticMesh* Duz = G->Cube)
			if (G->BaseGlow)
			{
				UStaticMeshComponent* Tv = NewObject<UStaticMeshComponent>(this);
				Tv->SetMobility(EComponentMobility::Movable);
				Tv->SetStaticMesh(Duz);
				Tv->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Tv->SetCastShadow(false);
				Tv->bAffectDistanceFieldLighting = false;
				Tv->SetupAttachment(RootComponent);
				Tv->RegisterComponent();
				const FVector2D Orta(ArzX0 + ArzNI * ArzH * 0.5f, ArzY0 + ArzNJ * ArzH * 0.5f);
				Tv->SetWorldLocation(FVector(Orta.X, Orta.Y, 4000.f) * 100.f);   // ince levha: alt yüzü aşağı bakar
				Tv->SetWorldScale3D(FVector(250000.f, 250000.f, 1.f));   // küp 1 m → 250 km × 250 km × 1 m
				GokTavanM = UMaterialInstanceDynamic::Create(G->BaseGlow, this);
				Tv->SetMaterial(0, GokTavanM);
				GokTavanRenk(0);
			}
	// Marmara ışığı: biraz daha açık gök, kırsalda daha az pus
	if (SisI) { SisI->SetFogDensity(0.0022f); SisI->SetFogInscatteringColor(FLinearColor(0.6f, 0.68f, 0.78f)); }

	// ---- deniz (Bandırma körfezi)
	G->Box(FVector(ArzX0 + ArzNI * ArzH * 0.5f, ArzY0 + ArzNJ * ArzH * 0.5f, -6.f), FVector(ArzNI * ArzH + 8000.f, ArzNJ * ArzH + 8000.f, 10.f), 0, FLinearColor(0.03f, 0.12f, 0.16f), 2, 0.06f);

	// ---- arazi örgüsü: yola yakın 1 km'lik paftalar 25 m, uzaktakiler 100 m; tarlalar (buğday, sürülmüş toprak, çayır, maki)
	TArray<FVector2D> YolOrn;
	for (int32 i = 0; i < NVeri; i += 3) YolOrn.Add(Dug[KvVeriDug[i]].P);
	auto YolaUz = [&](const FVector2D& P) { float D = 1e9f; for (const FVector2D& Q : YolOrn) D = FMath::Min(D, FVector2D::DistSquared(P, Q)); return FMath::Sqrt(D); };
	UMaterialInterface* Mt[5] = {
		// renkler Klasik'in Marmara paletinden (www/index.html cols: g1 #6f8f3e, g2 #47692c, dry #a59b5c, rock #857a6c, kum #d6c597; doygunluk x1,22),
		// T_grass dokusunun doğrusal ortalamasına (0,158 / 0,119 / 0,049) bölünüp güneş/pozlama için Mac ekran görüntüsünden ölçülen (0,64 / 0,56 / 0,60) ile çarpılarak. Eski anız/kıyı otu kum sarısı veriyordu (Emre, 1.0.28 notu).
		G->Mat(FLinearColor(0.49f, 1.19f, 0.35f), 12, 0.95f),   // çayır (g1→g2 %35)
		G->Mat(FLinearColor(0.33f, 0.91f, 0.28f), 12, 0.95f),   // yeşeren ekin (g1→g2 %75)
		G->Mat(FLinearColor(1.08f, 1.43f, 0.73f), 12, 0.95f),   // kuru çayır (Klasik dry lekeleri)
		G->Mat(FLinearColor(0.65f, 1.02f, 0.8f), 12, 0.95f),   // maki / yamaç (rock karışık)
		G->Mat(FLinearColor(1.41f, 1.86f, 1.44f), 12, 0.95f),     // kıyı (kum karışık, deniz seviyesinde)
	};
	int32 Pafta = 0, Kose = 0;
	const int32 T = 40;
	PaftaNI = (ArzNI - 2) / T + 1; PaftaNJ = (ArzNJ - 2) / T + 1;
	PaftaAd.Init(1, PaftaNI * PaftaNJ);
	for (int32 ti = 0; ti < ArzNI - 1; ti += T)
		for (int32 tj = 0; tj < ArzNJ - 1; tj += T)
		{
			const int32 I1 = FMath::Min(ti + T, ArzNI - 1), J1 = FMath::Min(tj + T, ArzNJ - 1);
			const float Uz = YolaUz(FVector2D(ArzX0 + (ti + I1) * 0.5f * ArzH, ArzY0 + (tj + J1) * 0.5f * ArzH));
			PaftaAd[(ti / T) * PaftaNJ + tj / T] = Uz < (bMob ? 1300.f : 1900.f) ? 1 : 4;
		}
	for (int32 ti = 0; ti < ArzNI - 1; ti += T)
		for (int32 tj = 0; tj < ArzNJ - 1; tj += T)
		{
			const int32 I1 = FMath::Min(ti + T, ArzNI - 1), J1 = FMath::Min(tj + T, ArzNJ - 1);
			const FVector2D Mrk(ArzX0 + (ti + I1) * 0.5f * ArzH, ArzY0 + (tj + J1) * 0.5f * ArzH);
			const float Uz = YolaUz(Mrk);
			if (Uz > 6500.f) continue;
			const int32 Ad = PaftaAd[(ti / T) * PaftaNJ + tj / T];
			const bool bInce = Ad == 1;
			TArray<int32> Is, Js;
			for (int32 i = ti; i < I1; i += Ad) Is.Add(i); Is.Add(I1);
			for (int32 j = tj; j < J1; j += Ad) Js.Add(j); Js.Add(J1);
			bool bKara = false;
			TArray<FVector> V; TArray<FVector> N; TArray<FVector2D> UV; TArray<FLinearColor> Cl; TArray<FProcMeshTangent> Tg;
			// ince/kaba pafta dikişi: ince paftanın kaba komşuya değen kenarındaki ara noktalar kaba kenarın doğrusuna oturtulur (T birleşiminde yarık ve merdiven yok)
			auto KomAd = [&](int32 pi, int32 pj) { return (pi < 0 || pj < 0 || pi >= PaftaNI || pj >= PaftaNJ) ? 1 : PaftaAd[pi * PaftaNJ + pj]; };
			const int32 Pi = ti / T, Pj = tj / T;
			const bool bKI0 = bInce && KomAd(Pi - 1, Pj) > 1, bKI1 = bInce && KomAd(Pi + 1, Pj) > 1, bKJ0 = bInce && KomAd(Pi, Pj - 1) > 1, bKJ1 = bInce && KomAd(Pi, Pj + 1) > 1;
			auto Kenar = [&](int32 i, int32 j) -> float
			{
				const float Z0 = ArzZ[i * ArzNJ + j];
				if ((i == ti && bKI0) || (i == I1 && bKI1))
				{
					const int32 a = tj + ((j - tj) / 4) * 4, b = FMath::Min(a + 4, J1);
					if (b > a && j != a) return FMath::Lerp(ArzZ[i * ArzNJ + a], ArzZ[i * ArzNJ + b], (float)(j - a) / (b - a));
				}
				if ((j == tj && bKJ0) || (j == J1 && bKJ1))
				{
					const int32 a = ti + ((i - ti) / 4) * 4, b = FMath::Min(a + 4, I1);
					if (b > a && i != a) return FMath::Lerp(ArzZ[a * ArzNJ + j], ArzZ[b * ArzNJ + j], (float)(i - a) / (b - a));
				}
				return Z0;
			};
			for (int32 i : Is) for (int32 j : Js)
			{
				const float Zz = Kenar(i, j);
				bKara |= Zz > -1.f;
				V.Add(FVector((ArzX0 + i * ArzH) * 100.f, (ArzY0 + j * ArzH) * 100.f, Zz * 100.f));
				const int32 ia = FMath::Max(i - 1, 0), ib = FMath::Min(i + 1, ArzNI - 1), ja = FMath::Max(j - 1, 0), jb = FMath::Min(j + 1, ArzNJ - 1);
				const float Dx = (ArzZ[ib * ArzNJ + j] - ArzZ[ia * ArzNJ + j]) / ((ib - ia) * ArzH), Dy = (ArzZ[i * ArzNJ + jb] - ArzZ[i * ArzNJ + ja]) / ((jb - ja) * ArzH);
				N.Add(FVector(-Dx, -Dy, 1.f).GetSafeNormal());
				UV.Add(FVector2D(i, j));
			}
			if (!bKara) continue;
			TArray<int32> Tum;
			UKismetProceduralMeshLibrary::CreateGridMeshTriangles(Is.Num(), Js.Num(), false, Tum);
			UProceduralMeshComponent* M = NewObject<UProceduralMeshComponent>(this);
			M->SetupAttachment(RootComponent);
			M->RegisterComponent();
			M->SetCastShadow(false);
			if (bInce)
			{
				// tarla paftaları: 150 x 175 m'lik tarla hücreleri ızgaraya hizalı, dörtgen başına tek renk (kenarlar düz; üçgen başına seçim
				// hücre sınırında merdiven gibi zikzak yapıyordu); yamaç maki, deniz kıyısı kum karışık
				TArray<int32> Tri[5];
				for (int32 q = 0; q + 5 < Tum.Num(); q += 6)
				{
					FVector C3 = FVector::ZeroVector; float Nz = 0.f;
					for (int32 k = 0; k < 6; ++k) { C3 += V[Tum[q + k]]; Nz += N[Tum[q + k]].Z; }
					C3 /= 600.f; Nz /= 6.f;
					const int32 Ci = FMath::FloorToInt((C3.X - ArzX0) / ArzH / 6.f), Cj = FMath::FloorToInt((C3.Y - ArzY0) / ArzH / 7.f);
					const uint32 Hs = ((uint32)(Ci * 73856093) ^ (uint32)(Cj * 19349663)) % 7;
					int32 Tur = Hs < 3 ? 0 : (Hs < 5 ? 1 : (Hs < 6 ? 2 : 0));
					if (Nz < 0.94f) Tur = 3;
					if (C3.Z < 1.5f) Tur = 4;
					for (int32 k = 0; k < 6; ++k) Tri[Tur].Add(Tum[q + k]);
				}
				int32 Sn = 0;
				for (int32 k = 0; k < 5; ++k)
				{
					if (!Tri[k].Num()) continue;
					M->CreateMeshSection_LinearColor(Sn, V, Tri[k], N, UV, Cl, Tg, false);
					M->SetMaterial(Sn, Mt[k]);
					++Sn;
				}
			}
			else
			{
				M->CreateMeshSection_LinearColor(0, V, Tum, N, UV, Cl, Tg, false);
				M->SetMaterial(0, Mt[3]);
			}
			++(bInce ? Pafta : Kose);
		}

	// ---- yol yüzeyi: yol zinciri (yumuşatılmış; virajda sık), banket + asfalt + kenar/orta çizgiler
	TArray<FVector2D> Ek, Sg;
	for (const FTurDugum& Dn : Dug) Ek.Add(Dn.P);
	for (int32 i = 0; i < Ek.Num(); ++i) Sg.Add(Sag((Ek[FMath::Min(i + 1, Ek.Num() - 1)] - Ek[FMath::Max(i - 1, 0)]).GetSafeNormal()));
	TArray<float> Ez; for (const FVector2D& P : Ek) Ez.Add(Z(P));
	TArray<float> Es; for (int32 i = 0; i < Ek.Num(); ++i) Es.Add(i ? Es.Last() + FVector2D::Distance(Ek[i - 1], Ek[i]) : 0.f);   // yol boyu
	// görünen (yumuşatılmış) yol eksenine uzaklık
	auto EkUzak = [&Ek](const FVector2D& P)
	{
		float En = 1e18f;
		for (int32 j = 0; j + 1 < Ek.Num(); ++j) En = FMath::Min(En, (float)FVector2D::DistSquared(P, FMath::ClosestPointOnSegment2D(P, Ek[j], Ek[j + 1])));
		return FMath::Sqrt(En);
	};
	auto Serit = [&](float O0, float O1, float Zo, UMaterialInterface* Mat)
	{
		const int32 Parca = 64;
		for (int32 b = 0; b + 1 < Ek.Num(); b += Parca)
		{
			const int32 e = FMath::Min(b + Parca, Ek.Num() - 1);
			TArray<FVector> V; TArray<FVector> N; TArray<FVector2D> UV; TArray<FLinearColor> Cl; TArray<FProcMeshTangent> Tg; TArray<int32> Tr;
			for (int32 i = b; i <= e; ++i)
				for (float O : { O0, O1 })
				{
					const FVector2D P = Ek[i] + Sg[i] * O;
					V.Add(FVector(P.X * 100.f, P.Y * 100.f, (Ez[i] + Zo) * 100.f)); N.Add(FVector::UpVector); UV.Add(FVector2D(Es[i] * 0.1f, O));   // düğüm aralığından bağımsız (10 m = 1)
				}
			UKismetProceduralMeshLibrary::CreateGridMeshTriangles(e - b + 1, 2, false, Tr);
			UProceduralMeshComponent* M = NewObject<UProceduralMeshComponent>(this);
			M->SetupAttachment(RootComponent); M->RegisterComponent(); M->SetCastShadow(false);
			M->CreateMeshSection_LinearColor(0, V, Tr, N, UV, Cl, Tg, false);
			M->SetMaterial(0, Mat);
		}
	};
	const float HW = GKvHW;
	Serit(-HW - 1.8f, HW + 1.8f, 0.04f, G->Mat(FLinearColor(0.5f, 0.45f, 0.38f), 4, 0.95f));   // toprak/çakıl banket
	Serit(-HW, HW, 0.07f, G->Mat(FLinearColor(0.5f, 0.5f, 0.52f), 8, 0.75f));                  // asfalt
	UMaterialInterface* Ak = G->Mat(FLinearColor(0.86f, 0.85f, 0.8f), 0, 0.6f);
	Serit(-HW + 0.25f, -HW + 0.4f, 0.09f, Ak);
	Serit(HW - 0.4f, HW - 0.25f, 0.09f, Ak);
	{
		// orta çizgi: 4 m çizgi, 6 m boşluk (devlet yolu kesik çizgisi)
		TArray<FVector> V; TArray<FVector> N; TArray<FVector2D> UV; TArray<FLinearColor> Cl; TArray<FProcMeshTangent> Tg; TArray<int32> Tr;
		// yol boyunca ölçülür; virajda düğümleri izler
		for (float S0 = 0.f; S0 + 4.f < Es.Last(); S0 += 10.f)
		{
			const int32 B0 = V.Num(); int32 Nn = 0;
			int32 i = FMath::Clamp((int32)Algo::UpperBound(Es, S0) - 1, 0, Ek.Num() - 2);
			for (float Sx = S0; ; )
			{
				const float t = FMath::Clamp((Sx - Es[i]) / FMath::Max(0.01f, Es[i + 1] - Es[i]), 0.f, 1.f), Zp = FMath::Lerp(Ez[i], Ez[i + 1], t) + 0.09f;
				const FVector2D P = FMath::Lerp(Ek[i], Ek[i + 1], t), Yn = FMath::Lerp(Sg[i], Sg[i + 1], t).GetSafeNormal();
				for (float O : { -0.07f, 0.07f }) { V.Add(FVector((P.X + Yn.X * O) * 100.f, (P.Y + Yn.Y * O) * 100.f, Zp * 100.f)); N.Add(FVector::UpVector); UV.Add(FVector2D::ZeroVector); }
				++Nn;
				if (Sx >= S0 + 4.f) break;
				if (Es[i + 1] < S0 + 4.f && i + 2 < Ek.Num()) Sx = Es[++i]; else Sx = S0 + 4.f;
			}
			TArray<int32> T4; UKismetProceduralMeshLibrary::CreateGridMeshTriangles(Nn, 2, false, T4);
			for (int32 t : T4) Tr.Add(B0 + t);
		}
		UProceduralMeshComponent* M = NewObject<UProceduralMeshComponent>(this);
		M->SetupAttachment(RootComponent); M->RegisterComponent(); M->SetCastShadow(false);
		M->CreateMeshSection_LinearColor(0, V, Tr, N, UV, Cl, Tg, false);
		M->SetMaterial(0, Ak);
	}

	// ---- dorsenin süpürdüğü alan (Klasik js/supurme.js): tır iki yöne hesapla yürütülür, çekicinin ve üç dorse boyunun (kasa, kule, kanat) durduğu
	// yerler yazılır; dikme, taş, levha, direk ve ağaç bu alanın Klasik payı (1,6 m) kadar dışına konur, sığmıyorsa konmaz.
	struct FSup { FVector2D P, D; float B, Y; };   // orta, yön, yarı boy, yarı en
	TMap<int64, TArray<FSup>> SupIz;
	auto SupKutu = [](float X, float Y) { return (int64)FMath::FloorToInt(X / 10.f) * 1000003ll + FMath::FloorToInt(Y / 10.f); };
	auto SupYaz = [&](const FVector2D& Kp, const FVector2D& D, float A, float B, float Y) { const FVector2D P = Kp + D * ((A + B) * 0.5f); SupIz.FindOrAdd(SupKutu(P.X, P.Y)).Add({ P, D, (B - A) * 0.5f, Y }); };
	{
		const float Son = Es.Last();
		auto EkAt = [&](float Sx, FVector2D* Dy) { Sx = FMath::Clamp(Sx, 0.f, Son); const int32 i = FMath::Clamp((int32)Algo::UpperBound(Es, Sx) - 1, 0, Ek.Num() - 2); if (Dy) *Dy = (Ek[i + 1] - Ek[i]).GetSafeNormal(); return FMath::Lerp(Ek[i], Ek[i + 1], (Sx - Es[i]) / FMath::Max(0.01f, Es[i + 1] - Es[i])); };
		const float Lb[3] = { 10.5f, 21.5f, 56.5f };
		for (int32 y = -1; y <= 1; y += 2) for (int32 Surucu = 0; Surucu < 2; ++Surucu)   // 0: şerit çizgisini tam izler, 1: şerit takip gibi ilerideki noktaya bakar (KvDestek)
		{
			float Sn = y > 0 ? 1.f : Son - 1.f, Yan = 2.3f; FVector2D Dy;
			auto Hedef = [&](float Sx, float Of) { FVector2D D; const FVector2D Q = EkAt(Sx, &D); return Q + Sag(D) * (Of * y); };
			FVector2D P = Hedef(Sn, 2.3f); EkAt(Sn, &Dy); FVector2D F = Dy * (float)y, FdK = F; TArray<FVector2D> Iz; int32 Ik[3] = { 0, 0, 0 };
			for (int32 Ad = 0; Ad < (int32)(Son * 1.3f); ++Ad)
			{
				if (Surucu == 0) { Sn += y; if (Sn < 1.f || Sn > Son - 1.f) break; const FVector2D Q = Hedef(Sn, 2.3f); F = (Hedef(Sn + y, 2.3f) - Q).GetSafeNormal(); P = Q; }
				else
				{
					float En = 1e18f, Yeni = Sn; for (float q = -1.f; q <= 4.f; q += 0.5f) { const float D = FVector2D::DistSquared(EkAt(Sn + q * y, nullptr), P); if (D < En) { En = D; Yeni = Sn + q * y; } }
					Sn = Yeni; if ((y > 0 ? Son - Sn : Sn) < 14.f) break;
					FVector2D D0, D2, D3; EkAt(Sn + y * 5.f, &D0); EkAt(Sn + y * 25.f, &D2); EkAt(Sn - y * 14.f, &D3); D0 *= y; D2 *= y; D3 *= y;
					const float Sola = -FMath::Min((float)FVector2D::DotProduct(D2, Sag(D0)), (float)FVector2D::DotProduct(D0, Sag(D3)));
					Yan += ((Sola > 0.4f ? 4.2f : 2.3f) - Yan) * 0.3f;
					const FVector2D R = Hedef(Sn + y * (Yan > 2.8f ? 8.f : 11.f), Yan) - P; const float L2 = FMath::Max(1.f, (float)R.SizeSquared());
					const float Do = FMath::Clamp(2.f * (float)FVector2D::DotProduct(R, Sag(F)) / L2, -0.15f, 0.15f);
					F = (F + Sag(F) * Do).GetSafeNormal(); P += F;
				}
				const FVector2D Kp = P - F * 1.5f; Iz.Add(Kp);
				FdK = (Kp - (Iz.Num() > 1 ? Iz[Iz.Num() - 2] - FdK * 10.5f : Kp - FdK * 10.5f)).GetSafeNormal();   // kasa dorsesi: dingil bağlantının ardından sürüklenir
				if (Ad & 1) continue;
				SupYaz(Kp, F, -2.5f, 4.6f, 1.25f); SupYaz(Kp, FdK, -12.4f, 0.9f, 1.28f);
				for (int32 u = 1; u < 3; ++u)   // uzayan dorse: boji şahmerdanın izini sürer, dorse ikisinin arasında katı kiriştir
				{
					if (FVector2D::DistSquared(Iz[0], Kp) < Lb[u] * Lb[u] && Ik[u] == 0) continue;
					while (Ik[u] + 1 < Iz.Num() && FVector2D::DistSquared(Iz[Ik[u] + 1], Kp) >= Lb[u] * Lb[u]) ++Ik[u];
					const FVector2D D = (Kp - Iz[Ik[u]]).GetSafeNormal();
					if (FVector2D::DotProduct(D, F) < 0.32f) continue;   // makas sınırı (72°)
					SupYaz(Kp, D, -12.4f, 0.9f, 1.28f); SupYaz(Kp, D, -Lb[u] - 2.3f, -Lb[u] + 2.3f, 1.28f);
					for (float b = 12.4f; b < Lb[u] - 2.3f; b += 8.f) SupYaz(Kp, D, -FMath::Min(b + 8.f, Lb[u] - 2.3f), -b, 0.45f);
				}
			}
		}
	}
	auto Supurulen = [&](const FVector2D& P, float Pay)
	{
		for (int32 a = -1; a <= 1; ++a) for (int32 b = -1; b <= 1; ++b)
			if (const TArray<FSup>* L = SupIz.Find(SupKutu(P.X + a * 10.f, P.Y + b * 10.f)))
				for (const FSup& Q : *L) { const FVector2D V = P - Q.P; if (FMath::Abs(FVector2D::DotProduct(V, Q.D)) < Q.B + Pay && FMath::Abs(FVector2D::DotProduct(V, Sag(Q.D))) < Q.Y + Pay) return true; }
		return false;
	};
	const bool bSup = !FParse::Param(FCommandLine::Get(), TEXT("KvSupurYok"));   // deneme: kuralsız hâlin ölçümü
	int32 SupKay = 0, SupYok = 0;
	// nesnenin eksenden uzaklığı: sığan ilk yer; firketenin göbeğinde yolun öbür koluna yaklaşıyorsa -1
	auto KenarYer = [&](int32 j, float s, float En, float Yari) -> float
	{
		if (!bSup) return En;
		for (float o = En; o <= En + 8.f; o += 0.25f)
		{
			const FVector2D P = Ek[j] + Sg[j] * (s * o);
			if (o > En && EkUzak(P) < o - 0.35f) break;
			if (!Supurulen(P, 1.6f + Yari)) { if (o > En) ++SupKay; return o; }
		}
		++SupYok; return -1.f;
	};
	// levha atlanmaz: sığmıyorsa yol boyunca en yakın sığan yere kayar
	auto LevhaYer = [&](int32& j, float En, float Yari) -> float
	{
		for (int32 k = 0; k < 60; ++k) for (int32 s = -1; s <= 1; s += 2) { const int32 q = FMath::Clamp(j + s * k, 0, Ek.Num() - 1); const float o = KenarYer(q, 1.f, En, Yari); if (o > 0.f) { j = q; return o; } }
		return En;
	};

	// ---- yol donatısı: elektrik direkleri (ahşap, travers), beyaz-siyah yol kenar dikmeleri, kilometre taşları
	const FLinearColor Ahsap(0.36f, 0.27f, 0.19f);
	float Km = 0.f, SonKm = -1.f;
	for (int32 i = 0; i < Ek.Num(); ++i)
	{
		if (i && Es[i] - Km < 47.f) continue;   // ≈50 m'de bir (düğüm aralığı virajda sık)
		Km = Es[i];
		const FVector2D F = Sag(Sg[i]) * -1.f;   // ileri
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(F.Y, F.X));
		{
			const float Dr = KenarYer(i, 1.f, HW + 4.5f, 0.2f);
			const FVector2D P = Ek[i] + Sg[i] * FMath::Max(Dr, HW + 4.5f);
			if (Dr > 0.f && Arazi(P) > 0.f && !LimanIci(P, 6.f))
			{
				G->ZOfs = Z(P);
				G->Shape(G->Cyl, FVector(P.X, P.Y, 4.5f), FVector(0.26f, 0.26f, 9.f), FRotator::ZeroRotator, Ahsap, 5, 0.9f);
				G->Box(FVector(P.X, P.Y, 8.4f), FVector(0.14f, 1.9f, 0.14f), Yaw, Ahsap, 5, 0.9f);
				for (int32 s = -1; s <= 1; s += 2) G->Shape(G->Cyl, FVector(P.X + Sg[i].X * s * 0.8f, P.Y + Sg[i].Y * s * 0.8f, 8.6f), FVector(0.1f, 0.1f, 0.22f), FRotator::ZeroRotator, FLinearColor(0.75f, 0.8f, 0.78f), 0, 0.3f);
				EngelDaire(P, 0.3f);
			}
		}
		for (int32 s = -1; s <= 1; s += 2)
		{
			// karşı kenardaki dikme yol boyunca kaydırılır: teğet boyunca düz kaydırınca virajda şeridin içine düşüyordu (Emre, sefer 1)
			const int32 j = FMath::Clamp(i + s, 0, Ek.Num() - 1);
			const float Dk = KenarYer(j, s, HW + 1.2f, 0.07f);
			if (Dk < 0.f) continue;
			const FVector2D P = Ek[j] + Sg[j] * (s * Dk);
			if (EkUzak(P) < HW + 1.f || LimanIci(P, 1.f)) continue;
			G->ZOfs = Z(P);
			G->Box(FVector(P.X, P.Y, 0.5f), FVector(0.12f, 0.12f, 1.0f), Yaw, FLinearColor(0.9f, 0.9f, 0.88f), 0, 0.5f);
			G->Box(FVector(P.X, P.Y, 0.8f), FVector(0.13f, 0.13f, 0.18f), Yaw, FLinearColor(0.03f, 0.03f, 0.03f), 0, 0.5f);
		}
		if (FMath::FloorToInt(Km / 1000.f) != SonKm)
		{
			SonKm = FMath::FloorToInt(Km / 1000.f);
			int32 Kj = i; const float Kt = LevhaYer(Kj, HW + 2.f, 0.25f);
			const FVector2D P = Ek[Kj] + Sg[Kj] * Kt;
			G->ZOfs = Z(P);
			G->Box(FVector(P.X, P.Y, 0.45f), FVector(0.25f, 0.5f, 0.9f), Yaw, FLinearColor(0.92f, 0.92f, 0.9f), 11, 0.6f);
			G->Box(FVector(P.X, P.Y, 0.82f), FVector(0.26f, 0.52f, 0.18f), Yaw, FLinearColor(0.75f, 0.1f, 0.08f), 0, 0.6f);
		}
	}

	// ---- hız sınırı levhaları ve EDS (Klasik buildTrafficSigns ile aynı yer): rota başında ve sonunda ≈99 m 30 km/sa,
	// arada Klasik baseLimit: açık yol 80, kent kesimi 50 (dunya.js KENT: yoldan 90 m içinde, ±150 m'de en az 8 bina).
	// Sınırın değiştiği her yerde levha; EDS kameraları Klasik'in CAMS yerinde, "EDS · Hız kontrolü" tabelası 88 m önce.
	// Değişim noktaları ve kameralar Klasik'ten (Tools/kervan_limit.js → KervanSefer.h GKsLimit/GKsEds), Modern rotaya izdüşürülür.
	// Hepsi sağda, gelen araca bakar.
	{
		TArray<float> Sd; float Sx = 0.f;
		for (int32 i = 0; i < Dug.Num(); ++i) { if (i) Sx += FVector2D::Distance(Dug[i - 1].P, Dug[i].P); Sd.Add(Sx); }
		auto Izdus = [&](const FVector2D& Q, float& Uzak) -> float
		{
			float En = 1e18f, Sb = 0.f;
			for (int32 i = 0; i + 1 < Dug.Num(); ++i)
			{
				const FVector2D A = Dug[i].P, B = Dug[i + 1].P;
				const float T = FMath::Clamp(FVector2D::DotProduct(Q - A, B - A) / FMath::Max(0.01f, (B - A).SizeSquared()), 0.f, 1.f);
				const float D = FVector2D::DistSquared(Q, A + (B - A) * T);
				if (D < En) { En = D; Sb = Sd[i] + T * (Sd[i + 1] - Sd[i]); }
			}
			Uzak = FMath::Sqrt(En);
			return Sb;
		};
		KvLimS.Reset();
		for (const FKsLimit& Lm : GKsLimit)
		{
			float Uz = 0.f; const float Sm = Izdus(FVector2D(Lm.X, Lm.Y), Uz);
			KvLimS.Add(FVector2D(Sm, (float)Lm.Lim));   // Klasik'in liman bağlantı yolundaki noktalar (Modern'de yok) S = 0'a düşer
		}
		KvLimS.StableSort([](const FVector2D& A, const FVector2D& B) { return A.X < B.X; });   // kararlı: S = 0'a düşen noktalar Klasik sırasını korur (30, sonra 50)
		auto EkBul = [&](float Sm) -> int32
		{
			Sm = FMath::Clamp(Sm, 0.f, Sx);
			int32 i = 0; while (i + 2 < Dug.Num() && Sd[i + 1] < Sm) ++i;
			const FVector2D Q = FMath::Lerp(Dug[i].P, Dug[i + 1].P, FMath::Clamp((Sm - Sd[i]) / FMath::Max(0.01f, Sd[i + 1] - Sd[i]), 0.f, 1.f));
			int32 Jb = 0; float Db = 1e18f;
			for (int32 j = 0; j < Ek.Num(); ++j) { const float D = FVector2D::DistSquared(Ek[j], Q); if (D < Db) { Db = D; Jb = j; } }
			return Jb;
		};
		auto Yazi = [&](const FVector& Pm, float YawD, const FString& Str, float Boy, FColor Renk) -> UTextRenderComponent*
		{
			UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(G); LevhaYazisi(Tx);
			Tx->SetupAttachment(G->Root); Tx->RegisterComponent();
			Tx->SetWorldLocation(Pm * 100.f); Tx->SetWorldRotation(FRotator(0, YawD, 0));
			Tx->SetText(FText::FromString(Str)); Tx->SetHorizontalAlignment(EHTA_Center); Tx->SetVerticalAlignment(EVRTA_TextCenter);
			Tx->SetWorldSize(Boy); Tx->SetTextRenderColor(Renk);
			return Tx;
		};
		const FLinearColor Celik(0.55f, 0.57f, 0.6f);
		// levha zeminleri (aşağıda Box/Shape aynı renk ve güçle çizer): hız sınırı halkası, beyaz, saha sarısı
		G->LevhaZemin(FLinearColor(0.82f, 0.06f, 0.07f)); G->LevhaZemin(FLinearColor(0.9f, 0.9f, 0.88f)); G->LevhaZemin(FLinearColor(1.f, 0.75f, 0.08f));
		auto Levha = [&](float Sm, int32 Lim)
		{
			int32 j = EkBul(Sm); const float Lo = LevhaYer(j, HW + 2.4f, 0.45f);
			const FVector2D F = Sag(Sg[j]) * -1.f, P = Ek[j] + Sg[j] * Lo;
			if (Arazi(P) <= 0.f) return;
			const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(F.Y, F.X));
			const float Zp = Z(P); G->ZOfs = Zp;
			G->Shape(G->Cyl, FVector(P.X, P.Y, 1.2f), FVector(0.08f, 0.08f, 2.4f), FRotator::ZeroRotator, Celik, 0, 0.4f);
			// yuvarlak levha: kırmızı halka + beyaz zemin + siyah rakam (TS EN 12899)
			G->Shape(G->Cyl, FVector(P.X - F.X * 0.06f, P.Y - F.Y * 0.06f, 2.8f), FVector(0.9f, 0.9f, 0.04f), FRotator(90.f, Yaw, 0), FLinearColor(0.82f, 0.06f, 0.07f), 1, 0.5f, 1.3f);
			G->Shape(G->Cyl, FVector(P.X - F.X * 0.085f, P.Y - F.Y * 0.085f, 2.8f), FVector(0.66f, 0.66f, 0.02f), FRotator(90.f, Yaw, 0), FLinearColor(0.9f, 0.9f, 0.88f), 1, 0.5f, 1.3f);
			G->ZOfs = 0.f;
			Yazi(FVector(P.X - F.X * 0.1f, P.Y - F.Y * 0.1f, Zp + 2.8f), Yaw + 180.f, FString::FromInt(Lim), 38.f, FColor::Black);
			EngelDaire(P, 0.2f);
		};
		// rota başı (ilk 99 m 30), Klasik değişim noktaları, rota sonu (son 99 m 30); ATurOyun::KvSinir ile aynı kural
		auto SinirAt = [&](float Sm) { int32 L = 80; for (const FVector2D& Q : KvLimS) if (Q.X <= Sm) L = (int32)Q.Y; return L; };
		Levha(6.6f, 30); int32 Onceki = SinirAt(99.f), LevhaN = 1;
		if (Onceki != 30) { Levha(99.f, Onceki); ++LevhaN; }   // sınır değişmiyorsa levha yok: hemen ardındaki 50'nin üstüne biniyordu
		for (const FVector2D& Q : KvLimS)
		{
			if (Q.X <= 99.f || Q.X >= Sx - 99.f) continue;
			const int32 L = SinirAt(Q.X);
			if (L == Onceki) continue;
			Levha(Q.X, L); Onceki = L; ++LevhaN;
		}
		Levha(Sx - 97.f, 30); ++LevhaN;
		KvEdsS.Reset(); KvEdsYazi.Reset();
		for (const FKsNokta& Kn : GKsEds)
		{
			float Uz = 0.f; const float Cs = Izdus(FVector2D(Kn.X, Kn.Y), Uz);
			KvEdsS.Add(Cs);
			{   // tabela: mavi zemin, beyaz çerçeve ve yazı (dil seçilince yazı güncellenir)
				int32 j = EkBul(Cs - 88.f); const float Lo = LevhaYer(j, HW + 2.4f, 1.6f);
				const FVector2D F = Sag(Sg[j]) * -1.f, P = Ek[j] + Sg[j] * Lo;
				const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(F.Y, F.X));
				const float Zp = Z(P); G->ZOfs = Zp;
				for (int32 s = -1; s <= 1; s += 2) G->Shape(G->Cyl, FVector(P.X + Sg[j].X * s * 1.3f, P.Y + Sg[j].Y * s * 1.3f, 1.3f), FVector(0.09f, 0.09f, 2.6f), FRotator::ZeroRotator, Celik, 0, 0.4f);
				G->Box(FVector(P.X, P.Y, 2.6f), FVector(0.05f, 3.2f, 1.2f), Yaw, FLinearColor(0.02f, 0.08f, 0.3f), 0, 0.5f);   // mavi çerçeve, beyaz zemin, siyah yazı (Issue #14); lacivert gün batımı pozlamasında açık maviye dönüyordu
				G->Box(FVector(P.X - F.X * 0.02f, P.Y - F.Y * 0.02f, 2.6f), FVector(0.03f, 3.0f, 1.0f), Yaw, FLinearColor(0.9f, 0.9f, 0.88f), 1, 0.5f, 1.3f);   // kendi ışığı: LevhaZemin
				G->ZOfs = 0.f;
				KvEdsYazi.Add(Yazi(FVector(P.X - F.X * 0.05f, P.Y - F.Y * 0.05f, Zp + 2.6f), Yaw + 180.f, TEXT("EDS · Hız kontrolü"), 34.f, FColor::Black));
				EngelDaire(P, 0.3f);
			}
			{   // kamera direği: 6 m direk, yola uzanan kol, ucunda kamera kutusu (merceği gelen araca)
				int32 j = EkBul(Cs); const float Lo = LevhaYer(j, HW + 2.8f, 0.12f);
				const FVector2D F = Sag(Sg[j]) * -1.f, P = Ek[j] + Sg[j] * Lo;
				const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(F.Y, F.X));
				G->ZOfs = Z(P);
				G->Shape(G->Cyl, FVector(P.X, P.Y, 3.f), FVector(0.24f, 0.24f, 6.f), FRotator::ZeroRotator, Celik, 0, 0.4f);
				const FVector2D K = P - Sg[j] * 0.7f, Kk = P - Sg[j] * 1.4f;
				G->Box(FVector(K.X, K.Y, 5.9f), FVector(0.12f, 1.6f, 0.12f), Yaw, Celik, 0, 0.4f);
				G->Box(FVector(Kk.X, Kk.Y, 5.7f), FVector(0.8f, 0.55f, 0.45f), Yaw, FLinearColor(0.91f, 0.91f, 0.89f), 0, 0.3f);
				G->Box(FVector(Kk.X - F.X * 0.42f, Kk.Y - F.Y * 0.42f, 5.7f), FVector(0.06f, 0.3f, 0.3f), Yaw, FLinearColor(0.04f, 0.05f, 0.07f), 0, 0.1f);
				G->ZOfs = 0.f;
				EngelDaire(P, 0.3f);
			}
		}
		{
			FString Ds; for (const FVector2D& Q : KvLimS) Ds += FString::Printf(TEXT(" %.0f:%d"), Q.X, (int32)Q.Y);
			UE_LOG(LogTemp, Log, TEXT("KERVAN sinir: %d levha, degisim%s, EDS %.0f / %.0f m, rota %.0f m"), LevhaN, *Ds,
				KvEdsS.Num() > 0 ? KvEdsS[0] : -1.f, KvEdsS.Num() > 1 ? KvEdsS[1] : -1.f, Sx);
		}
	}

	// ---- yerleşim: Bandırma ve köyler (OSM bina dokusu), camiler
	const int32 NB = (int32)UE_ARRAY_COUNT(GKvBina) / 7;
	for (int32 b = 0; b < NB; ++b)
	{
		const float* B = &GKvBina[b * 7];
		const FVector2D C(B[0], B[1]);
		if (LimanAlani(C, FMath::Max(B[3], B[4]) * 0.6f)) continue;
		G->ZOfs = FMath::Min(B[6], Arazi(C)) - 0.6f;
		Basit(C, B[2], B[3], B[4], B[5] + 0.6f, b * 7 + 3);
		EngelEkle(C, B[2], B[4], B[3]);
	}
	for (int32 i = 0; i < Yol.Num(); ++i)
	{
		const FVector2D M = (Dug[Yol[i].A].P + Dug[Yol[i].B].P) * 0.5f;
		for (int32 b = 0; b < NB; b += 3) if (FVector2D::Distance(M, FVector2D(GKvBina[b * 7], GKvBina[b * 7 + 1])) < 90.f) { Yol[i].bAra = true; break; }
	}
	for (int32 c = 0; c < (int32)UE_ARRAY_COUNT(GKvCami) / 3; ++c)
	{
		const FVector2D C(GKvCami[c * 3], GKvCami[c * 3 + 1]);
		if (YolUzakligi(C) < 10.f || LimanAlani(C, 12.f)) continue;
		G->ZOfs = Arazi(C) - 0.5f;
		Cami(C, FMath::Clamp(GKvCami[c * 3 + 2], 6.f, 11.f), 1, 26.f, 30.f, FLinearColor(0.82f, 0.8f, 0.74f));
		EngelDaire(C, GKvCami[c * 3 + 2] * 0.9f);
	}

	// ---- ağaçlar: yol boyunca ve tarla kenarlarında (çınar/meşe ve fıstık çamı), zeytinlik öbekleri
	for (int32 k = 0; k < (bMob ? 520 : 900); ++k)
	{
		const int32 i = Rng.RandRange(0, Ek.Num() - 1);
		const float Of = (Rng.FRand() < 0.5f ? -1.f : 1.f) * Rng.FRandRange(HW + 7.f, HW + 90.f);
		const FVector2D P = Ek[i] + Sg[i] * Of + FVector2D(Rng.FRandRange(-6.f, 6.f), Rng.FRandRange(-6.f, 6.f));
		if (Arazi(P) < 1.f || IcindeMi(P, 3.f) || LimanIci(P, 4.f) || YolUzakligi(P) < HW + 4.f) continue;
		if (bSup && Supurulen(P, 1.6f + 0.45f)) { Rng.FRand(); Rng.FRand(); ++SupYok; continue; }
		if (!Doga(TEXT("island_tree_02"), P, Arazi(P) - 0.2f, Rng.FRandRange(0.f, 360.f), Rng.FRandRange(0.75f, 1.15f), bMob ? 900.f : 0.f))
		{
			G->ZOfs = Arazi(P) - 0.15f;
			Agac(P, Rng.FRand() < 0.3f ? 2 : 0);
		}
		EngelDaire(P, 0.45f);
	}
	// ---- doğal örtü (Unreal'ın nimetleri: taranmış CC0 modeller, Nanite): yol kenarı otları, maki çalıları, kayalar, kütükler
	{
		const int32 NOt = bMob ? 900 : 2500, NCali = bMob ? 600 : 1500, NKaya = bMob ? 300 : 900;
		auto Yer = [&](float Min, float Max, FVector2D& P) -> bool
		{
			const int32 i = Rng.RandRange(0, Ek.Num() - 1);
			P = Ek[i] + Sg[i] * ((Rng.FRand() < 0.5f ? -1.f : 1.f) * Rng.FRandRange(Min, Max)) + FVector2D(Rng.FRandRange(-5.f, 5.f), Rng.FRandRange(-5.f, 5.f));
			return Arazi(P) > 0.6f && !IcindeMi(P, 1.5f) && !LimanIci(P, 7.f) && YolUzakligi(P) > HW + 1.2f && !(bSup && Supurulen(P, 0.8f));
		};
		FVector2D P;
		for (int32 k = 0; k < NOt; ++k)
			if (Yer(HW + 1.5f, HW + 45.f, P)) Doga(TEXT("shrub_04"), P, Arazi(P) - 0.05f, Rng.FRandRange(0.f, 360.f), Rng.FRandRange(1.6f, 3.f), bMob ? 70.f : 140.f, false);
		for (int32 k = 0; k < NCali; ++k)
			if (Yer(HW + 4.f, HW + 220.f, P)) Doga(TEXT("shrub_02"), P, Arazi(P) - 0.1f, Rng.FRandRange(0.f, 360.f), Rng.FRandRange(0.8f, 1.5f), bMob ? 250.f : 500.f, false);
		for (int32 k = 0; k < NKaya; ++k)
			if (Yer(HW + 3.f, HW + 260.f, P))
			{
				const float Zr = Rng.FRand();
				const TCHAR* Ad = Zr < 0.45f ? TEXT("rock_07") : (Zr < 0.9f ? TEXT("rock_09") : TEXT("boulder_01"));
				const float Ol = Zr < 0.45f ? Rng.FRandRange(2.5f, 7.f) : (Zr < 0.9f ? Rng.FRandRange(5.f, 14.f) : Rng.FRandRange(0.6f, 1.3f));
				if (Doga(Ad, P, Arazi(P) - 0.25f * Ol, Rng.FRandRange(0.f, 360.f), Ol, bMob ? 350.f : 900.f, true) && Zr >= 0.9f) EngelDaire(P, 0.8f * Ol);
			}
		// son sınav: gür çim öbekleri, ısırgan ve eğrelti (Poly Haven, Nanite) yol boyunca
		{
			const int32 NC = bMob ? 3000 : 18000, NI = bMob ? 400 : 2000, NE = bMob ? 200 : 900;
			// öbek modeli geniş (12 m'ye varır) ve merkezi kayık: kutusunun kenarları yola taşıyorsa konmaz
			UStaticMesh* CimM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Gen/Doga/SM_grass_medium_01.SM_grass_medium_01"));
			const FBox CimK = CimM ? CimM->GetBoundingBox() : FBox(FVector::ZeroVector, FVector::ZeroVector);
			for (int32 k = 0; k < NC; ++k)
			{
				if (!Yer(HW + 1.3f, HW + 38.f, P)) continue;
				const float Ya = Rng.FRandRange(0.f, 360.f), Ol = Rng.FRandRange(1.5f, 2.3f);
				bool bTasar = false;
				if (EkUzak(P) < HW + 14.f)
					for (int32 a = 0; a <= 4 && !bTasar; ++a) for (int32 b = 0; b <= 4 && !bTasar; ++b)
					{
						const FVector Kn = FRotator(0, Ya, 0).RotateVector(FVector(FMath::Lerp(CimK.Min.X, CimK.Max.X, a * 0.25f), FMath::Lerp(CimK.Min.Y, CimK.Max.Y, b * 0.25f), 0.f)) * (Ol * 0.01f);
						bTasar = EkUzak(P + FVector2D(Kn.X, Kn.Y)) < HW + 0.3f;
					}
				if (!bTasar) Doga(TEXT("grass_medium_01"), P, Arazi(P) - 0.03f, Ya, Ol, bMob ? 45.f : 110.f, false);
			}
			for (int32 k = 0; k < NI; ++k) if (Yer(HW + 1.6f, HW + 25.f, P)) Doga(TEXT("nettle_plant"), P, Arazi(P) - 0.03f, Rng.FRandRange(0.f, 360.f), Rng.FRandRange(1.4f, 2.2f), bMob ? 45.f : 90.f, false);
			for (int32 k = 0; k < NE; ++k) if (Yer(HW + 3.f, HW + 40.f, P)) Doga(TEXT("fern_02"), P, Arazi(P) - 0.03f, Rng.FRandRange(0.f, 360.f), Rng.FRandRange(1.2f, 2.f), bMob ? 45.f : 90.f, false);
		}
		for (int32 k = 0; k < 60; ++k)
			if (Yer(HW + 6.f, HW + 120.f, P)) Doga(TEXT("tree_stump_01"), P, Arazi(P) - 0.05f, Rng.FRandRange(0.f, 360.f), Rng.FRandRange(0.8f, 1.3f), 300.f, true);
		int32 Top = 0; for (auto& KV : DogaHavuz) Top += KV.Value->GetInstanceCount();
		UE_LOG(LogTemp, Warning, TEXT("DOGA: %d model, %d örnek"), DogaHavuz.Num(), Top);
	}

	// ---- rüzgâr türbinleri (gerçek konumlar): 95 m kule, 110 m rotor; kanatlar döner (poyraz, kuzeydoğu)
	{
		const FLinearColor Ak2(0.88f, 0.89f, 0.9f);
		UMaterialInterface* KanatM = G->Mat(Ak2, 0, 0.35f);
		const float NacYaw = 35.f;
		const FVector Ileri = FRotator(0, NacYaw, 0).Vector();
		const int32 NT = (int32)UE_ARRAY_COUNT(GKvTurbin) / 3;
		float EnY = 1e9f;
		for (int32 t = 0; t < NT; ++t)
		{
			const FVector2D P(GKvTurbin[t * 3], GKvTurbin[t * 3 + 1]);
			if (FVector2D::Distance(P, KvHedef) > 600.f) continue;   // Emre, 26 Ara: türbin yalnız teslim sahasında (Klasik 1.3.36, 5 türbin); yol boyunda ve limanda yok
			const float Zt = Arazi(P);
			if (Zt < 0.5f) continue;
			G->ZOfs = Zt - 0.5f;
			// sahaya 260 m'den yakın türbin kendi kökünde: kule seferinde gizlenir (Klasik resKur vinç çalışma alanına türbin koymaz)
			USceneComponent* Ust = RootComponent;
			if (FVector2D::Distance(P, KvHedef) < 260.f)
			{
				if (!KvYakinT) { KvYakinT = NewObject<USceneComponent>(this); KvYakinT->SetMobility(EComponentMobility::Movable); KvYakinT->SetupAttachment(RootComponent); KvYakinT->RegisterComponent(); }
				Ust = KvYakinT;
			}
			auto Parca = [&](UStaticMesh* M, FVector L, FVector Sz, FRotator R, FLinearColor Rk, int32 Ds, float Pr)
			{
				if (Ust == RootComponent) { G->Shape(M, L, Sz, R, Rk, Ds, Pr); return; }
				UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
				C->SetStaticMesh(M); C->SetMaterial(0, G->Mat(Rk, Ds, Pr)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetupAttachment(Ust); C->RegisterComponent(); C->SetWorldLocationAndRotation((L + FVector(0, 0, G->ZOfs)) * 100.f, R); C->SetWorldScale3D(Sz);
			};
			Parca(G->Cyl, FVector(P.X, P.Y, 0.5f), FVector(16.f, 16.f, 1.2f), FRotator::ZeroRotator, FLinearColor(0.7f, 0.69f, 0.66f), 4, 0.9f);   // temel
			Parca(G->Cyl, FVector(P.X, P.Y, 20.f), FVector(4.4f, 4.4f, 40.f), FRotator::ZeroRotator, Ak2, 0, 0.4f);
			Parca(G->Cyl, FVector(P.X, P.Y, 55.f), FVector(3.7f, 3.7f, 30.f), FRotator::ZeroRotator, Ak2, 0, 0.4f);
			Parca(G->Cyl, FVector(P.X, P.Y, 82.f), FVector(3.0f, 3.0f, 25.f), FRotator::ZeroRotator, Ak2, 0, 0.4f);
			Parca(G->Cyl, FVector(P.X, P.Y, 1.6f), FVector(4.5f, 4.5f, 0.12f), FRotator::ZeroRotator, FLinearColor(0.2f, 0.45f, 0.3f), 0, 0.5f);   // taban şeridi
			Parca(G->Cube, FVector(P.X, P.Y, 96.5f) - Ileri * 3.f, FVector(12.f, 4.2f, 4.2f), FRotator(0, NacYaw, 0), Ak2, 0, 0.35f);   // nasel
			const FVector Gob = FVector(P.X, P.Y, 96.5f + Zt - 0.5f) + Ileri * 3.6f;
			USceneComponent* Rt = NewObject<USceneComponent>(this);
			Rt->SetMobility(EComponentMobility::Movable);
			Rt->SetupAttachment(Ust); Rt->RegisterComponent();
			Rt->SetWorldLocationAndRotation(Gob * 100.f, FRotator(0, NacYaw, (t * 37) % 120));
			UStaticMeshComponent* Gb = NewObject<UStaticMeshComponent>(this);
			Gb->SetMobility(EComponentMobility::Movable); Gb->SetStaticMesh(G->Sph); Gb->SetMaterial(0, KanatM); Gb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Gb->SetupAttachment(Rt); Gb->RegisterComponent(); Gb->SetRelativeScale3D(FVector(4.2f, 3.4f, 3.4f));
			for (int32 k = 0; k < 3; ++k)
			{
				const float A = FMath::DegreesToRadians(k * 120.f);
				const FVector Dr(0, FMath::Sin(A), FMath::Cos(A));
				for (int32 p = 0; p < 2; ++p)
				{
					// kanat: kökte geniş, uçta ince (iki parça)
					UStaticMeshComponent* Kn = NewObject<UStaticMeshComponent>(this);
					Kn->SetMobility(EComponentMobility::Movable); Kn->SetStaticMesh(G->Cube); Kn->SetMaterial(0, KanatM); Kn->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					Kn->SetupAttachment(Rt); Kn->RegisterComponent();
					Kn->SetRelativeLocationAndRotation(Dr * (p ? 3800.f : 1300.f), FRotationMatrix::MakeFromZX(Dr, FVector(1, 0, 0)).Rotator());
					Kn->SetRelativeScale3D(p ? FVector(0.35f, 1.6f, 33.f) : FVector(0.7f, 3.6f, 22.f));
					Kn->SetCastShadow(!bMob);
				}
			}
			Rotorlar.Add(Rt);
			EngelDaire(P, 3.f);
			const float Dh = FVector2D::Distance(P, KvHedef);
			if (Dh < EnY) { EnY = Dh; KvTurbin = P - FVector2D(Ileri.X, Ileri.Y) * 18.f; }
		}
	}

	KvKapiKur();   // liman çıkış kapısı
	KvLimanKur();  // rıhtım, gemi, antrepo, konteynerler, gümrük kanopisi
	// ---- saha girişi: çakıl alan, konteyner ofis, kapı, tabela
	{
		const FVector2D P = KvHedef;
		const FVector2D D = (Dug.Last().P - Dug[KvDug(NVeri - 3)].P).GetSafeNormal(), Rt = Sag(D);
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
		G->ZOfs = Z(P);
		// tesviye edilmiş şantiye sekisi: üstü düz, kenarları dolgu (araç üstünde yürür, içinden geçmez)
		G->Box(FVector(P.X + D.X * 25.f, P.Y + D.Y * 25.f, -5.85f), FVector(60.f, 45.f, 12.f), Yaw, FLinearColor(0.7f, 0.66f, 0.6f), 9, 0.95f);
		SekiC = P + D * 25.f; SekiF = D; SekiZ = G->ZOfs + 0.15f;
		// paletli vincin yeri (Klasik SAHA_VINC): sekinin sol yanı; tır yolu ve istif yeri 36 m bomun erişiminde. Paletler katı.
		VincP = P + D * 10.f - Rt * 14.5f; bVincVar = true; VincE[0] = Engel.Num(); EngelDaire(VincP, 5.f);
		// yarım kule (Klasik buildSite): beton temel ve 24 m gövde; kule seferinde yanında 90 m bomlu vinç durur
		KuleP = P + D * 46.f + Rt * 10.f; VincBP = P + D * 44.f - Rt * 12.f;   // Klasik'ten ölçüldü: kule yolun sağında, vinç solunda
		VincE[1] = Engel.Num(); EngelDaire(VincBP, 6.f); VincEngel(false);
		G->Shape(G->Cyl, FVector(KuleP.X, KuleP.Y, 0.75f), FVector(8.6f, 8.6f, 1.2f), FRotator::ZeroRotator, FLinearColor(0.7f, 0.69f, 0.66f), 4, 0.9f);
		G->Shape(G->Cyl, FVector(KuleP.X, KuleP.Y, 13.15f), FVector(4.8f, 4.8f, 24.f), FRotator::ZeroRotator, FLinearColor(0.88f, 0.89f, 0.9f), 0, 0.4f);
		G->Shape(G->Cyl, FVector(KuleP.X, KuleP.Y, 25.02f), FVector(4.96f, 4.96f, 0.3f), FRotator::ZeroRotator, FLinearColor(0.45f, 0.46f, 0.48f), 0, 0.4f);
		EngelDaire(KuleP, 5.f);
		for (int32 k = 0; k < 2; ++k)
		{
			const FVector2D C = P + D * (18.f + k * 7.f) + Rt * 17.f;
			G->Box(FVector(C.X, C.Y, 1.35f), FVector(2.45f, 6.06f, 2.6f), Yaw, k ? FLinearColor(0.85f, 0.85f, 0.82f) : FLinearColor(0.2f, 0.42f, 0.3f), 6, 0.7f);
			EngelEkle(C, Yaw, 2.45f, 6.06f);
		}
		for (int32 s = -1; s <= 1; s += 2)
		{
			const FVector2D C = P + Rt * (s * (HW + 1.5f));
			G->Box(FVector(C.X, C.Y, 1.2f), FVector(0.3f, 0.3f, 2.4f), Yaw, FLinearColor(0.8f, 0.6f, 0.1f), 0, 0.5f);
		}
		const FVector2D Tb = P - D * 12.f + Rt * (HW + 3.f);
		G->Box(FVector(Tb.X, Tb.Y, 1.f), FVector(0.12f, 0.12f, 2.f), Yaw, FLinearColor(0.5f, 0.5f, 0.52f), 0, 0.4f);
		// açık zemin, koyu yazı (Issue #14): koyu yeşil zemin güneşte açılıp beyaz yazıyı yutuyordu (1,4:1)
		G->Box(FVector(Tb.X, Tb.Y, 2.6f), FVector(0.1f, 3.2f, 1.4f), Yaw, FLinearColor(1.f, 0.75f, 0.08f), 1, 0.5f, 1.3f);   // kendi ışığı: LevhaZemin
		UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(this); LevhaYazisi(Tx);
		Tx->SetupAttachment(RootComponent); Tx->RegisterComponent();
		Tx->SetWorldLocationAndRotation(FVector(Tb.X - D.X * 0.07f, Tb.Y - D.Y * 0.07f, G->ZOfs + 2.6f) * 100.f, FRotator(0, Yaw + 180.f, 0));
		Tx->SetText(FText::FromString(TEXT("RÜZGÂR SAHASI\nŞANTİYE GİRİŞİ"))); Tx->SetHorizontalAlignment(EHTA_Center); Tx->SetVerticalAlignment(EVRTA_TextCenter);
		Tx->SetWorldSize(34.f); Tx->SetTextRenderColor(FColor::Black);
	}
	G->ZOfs = 0.f;
	AgacBitir();
	LambaMat = Cast<UMaterialInstanceDynamic>(G->Mat(FLinearColor(0.95f, 0.88f, 0.7f), 1, 0.3f, 0.25f));
	// performans (İstanbul ile aynı kural): uzak parçalar kırpılır, yassılar gölgesiz; türbinler ve kuleler her yerden görünür
	// -KvYolDenet: asfaltın (ve kenar çizgisinin) üstünde duran nesneleri sayar; araç yüksekliğinde (0,2–4,5 m) olanlar kusurdur
	if (FParse::Param(FCommandLine::Get(), TEXT("KvYolDenet")))
	{
		TMap<FString, int32> Say; TMap<FString, FString> Yer1; int32 Top = 0, Bak = 0;
		TArray<UInstancedStaticMeshComponent*> Hep; G->GetComponents(Hep); { TArray<UInstancedStaticMeshComponent*> B2; GetComponents(B2); Hep.Append(B2); }
		for (UInstancedStaticMeshComponent* I : Hep)
		{
			if (!I || !I->GetStaticMesh()) continue;
			const FBox Kb = I->GetStaticMesh()->GetBoundingBox();
			for (int32 k = 0; k < I->GetInstanceCount(); ++k)
			{
				FTransform Tf; I->GetInstanceTransform(k, Tf, true); ++Bak;
				const FBox Wb = Kb.TransformBy(Tf);
				float En = 1e9f; int32 J = 0; FVector2D Eb = FVector2D::ZeroVector;
				const FVector2D C(Wb.GetCenter().X / 100.f, Wb.GetCenter().Y / 100.f);
				for (int32 j = 0; j + 1 < Ek.Num(); ++j)
				{
					if (FVector2D::DistSquared(Ek[j], C) > 3600.f) continue;
					// yolun bu parçasındaki noktaların nesnenin kendi kutusuna uzaklığı (dönük kutu)
					for (float t : { 0.f, 0.25f, 0.5f, 0.75f })
					{
						const FVector2D E = FMath::Lerp(Ek[j], Ek[j + 1], t);
						const FVector L0 = Tf.InverseTransformPosition(FVector(E.X * 100.f, E.Y * 100.f, Tf.GetLocation().Z));
						const FVector Yk = Tf.TransformPosition(FVector(FMath::Clamp(L0.X, Kb.Min.X, Kb.Max.X), FMath::Clamp(L0.Y, Kb.Min.Y, Kb.Max.Y), FMath::Clamp(L0.Z, Kb.Min.Z, Kb.Max.Z)));
						const float D = FVector2D::Distance(FVector2D(Yk.X / 100.f, Yk.Y / 100.f), E);
						if (D < En) { En = D; J = j; Eb = E; }
					}
				}
				if (En > HW - 0.1f) continue;
				const float Alt = Wb.Min.Z / 100.f - Ez[J], Ust = Wb.Max.Z / 100.f - Ez[J];
				if (Ust < 0.2f || Alt > 4.5f) continue;
				const FVector Sb = Wb.GetSize() / 100.f;
				const FString Ad = FString::Printf(TEXT("%s %.1fx%.1fx%.1f"), *I->GetStaticMesh()->GetName(), Sb.X, Sb.Y, Sb.Z);
				FString Kisa = I->GetStaticMesh()->GetName() + (Sb.Z < 1.3f ? TEXT(" alcak") : TEXT(" yuksek"));
				++Say.FindOrAdd(Kisa); ++Top; FString& Yr = Yer1.FindOrAdd(Kisa);
				if (Yr.Len() < 260) Yr += FString::Printf(TEXT(" [%s eksene %.1f m, yol %d/%d]"), *Ad, En, J, Ek.Num());
			}
		}
		UE_LOG(LogTemp, Warning, TEXT("KERVAN yol denetimi: %d nesne bakildi, %d tanesi asfaltta (0 olmali)"), Bak, Top);
		for (const TPair<FString, int32>& Q : Say) UE_LOG(LogTemp, Warning, TEXT("KERVAN yol denetimi: %s x%d%s"), *Q.Key, Q.Value, *Yer1[Q.Key]);
	}
	// -KvSupur: tırın sürüşte sınanacağı yol kenarı nesneleri (yolun 16 m yakınında, tekerlek ile güverte üstü arasında duran, 3 m'den dar)
	if (FParse::Param(FCommandLine::Get(), TEXT("KvSupur")))
	{
		KvKenar.Reset();
		TArray<UInstancedStaticMeshComponent*> Hep; G->GetComponents(Hep); { TArray<UInstancedStaticMeshComponent*> B2; GetComponents(B2); Hep.Append(B2); }
		for (UInstancedStaticMeshComponent* I : Hep)
		{
			if (!I || !I->GetStaticMesh()) continue;
			const FBox Kb = I->GetStaticMesh()->GetBoundingBox();
			for (int32 k = 0; k < I->GetInstanceCount(); ++k)
			{
				FTransform Tf; I->GetInstanceTransform(k, Tf, true);
				const FBox Wb = Kb.TransformBy(Tf); const FVector Sb = Wb.GetSize() / 100.f; const FVector2D C(Wb.GetCenter().X / 100.f, Wb.GetCenter().Y / 100.f);
				if (FMath::Max(Sb.X, Sb.Y) > 3.f) continue;
				float En = 256.f; int32 J = -1; for (int32 j = 0; j < Ek.Num(); ++j) { const float D = FVector2D::DistSquared(Ek[j], C); if (D < En) { En = D; J = j; } }
				if (J < 0 || Wb.Max.Z / 100.f - Ez[J] < 0.3f || Wb.Min.Z / 100.f - Ez[J] > 1.5f) continue;
				bool bVar = false; for (FKvKenar& Q : KvKenar) if (FVector2D::DistSquared(Q.P, C) < 0.1f) { bVar = true; Q.Ust = FMath::Max(Q.Ust, (float)(Wb.Max.Z / 100.f - Ez[J])); break; }
				if (!bVar) KvKenar.Add({ C, (float)FMath::Min(Sb.X, Sb.Y) * 0.5f, (float)(Wb.Max.Z / 100.f - Ez[J]), I->GetStaticMesh()->GetName() });
			}
		}
		int32 Ic = 0, Kure = 0; for (const FKvKenar& Q : KvKenar) if (Supurulen(Q.P, Q.R)) { ++Ic; UE_LOG(LogTemp, Warning, TEXT("KERVAN supurme alanda: %s ust %.1f m, eksene %.1f m"), *Q.Ad, Q.Ust, EkUzak(Q.P)); }
		for (const TPair<FString, UInstancedStaticMeshComponent*>& KV : G->Pools) { TArray<FString> Pr; KV.Key.ParseIntoArray(Pr, TEXT("|"), false); if (KV.Value && KV.Value->GetStaticMesh() == G->Sph && Pr.Num() > 5 && FMath::IsNearlyEqual(FCString::Atof(*Pr[5]), 0.92f, 0.005f)) Kure += KV.Value->GetInstanceCount(); }
		UE_LOG(LogTemp, Warning, TEXT("KERVAN supurme: %d yol kenari nesnesi, %d tanesi suprulen alanda, kaydirilan %d, konmayan %d, kure yaprak %d"), KvKenar.Num(), Ic, SupKay, SupYok, Kure);
	}
	const int32 Uzak = bMob ? 70000 : 140000;
	for (TPair<FString, UInstancedStaticMeshComponent*>& KV : G->Pools)
	{
		UInstancedStaticMeshComponent* I = KV.Value;
		if (!I) continue;
		TArray<FString> Par; KV.Key.ParseIntoArray(Par, TEXT("|"), false);
		const float Rough = Par.Num() > 5 ? FCString::Atof(*Par[5]) : 0.7f;
		const bool bYuvarlak = I->GetStaticMesh() == G->Sph || I->GetStaticMesh() == G->Cone;
		float MaxZ = 0.f;
		for (int32 i = 0; i < I->GetInstanceCount(); ++i) { FTransform Tf; if (I->GetInstanceTransform(i, Tf, false)) MaxZ = FMath::Max(MaxZ, Tf.GetScale3D().Z); }
		if (MaxZ >= 20.f) I->SetCullDistances(0, 0);
		else if (bYuvarlak && FMath::IsNearlyEqual(Rough, 0.92f, 0.005f)) I->SetCullDistances(0, bMob ? 40000 : 100000);
		else I->SetCullDistances(0, Uzak);
		if (MaxZ < 0.7f || Rough <= 0.16f) I->SetCastShadow(false);
	}
	UE_LOG(LogTemp, Warning, TEXT("KERVAN harita: %d dugum, %.1f km, %d bina, %d turbin, pafta %d ince + %d kaba, kurulum %.2f sn"),
		Dug.Num(), Km / 1000.f, NB, Rotorlar.Num(), Pafta, Kose, FPlatformTime::Seconds() - KurBas);
}
