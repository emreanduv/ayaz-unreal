// Ayarlar ekranı (G162, G163, G164): Klasik js/ayar-ekrani.js ve ortak ayarlar.js satırları, metinleri ve kaydetme düzeni.
// Seçim taslağa girer; "Değişiklikleri kaydet" ile uygulanır, kaydetmeden çıkarken sorulur. Eylem satırları hemen çalışır.
#include "Tur.h"
#include "Titresim.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Scalability.h"

namespace
{
	enum EAy { Dil, Yazi, Ses, Muzik, Efekt, Fm, Telsiz, Grafik, His, TemaS, DirTip, Uzun, AySay };
	const float GFm[4] = { 0.3f, 0.55f, 0.8f, 1.f };
	struct FAySatir { int32 K; FString Bas, Acik; TArray<FString> Sec; };   // K < 0: eylem satırı, düğme no = -K
	// Adres ve mağaza numarası depoda durmaz: derlemede Game.ini [Kervan] GeriBildirim= / MagazaNo= ile verilir. Yoksa satır görünmez (Klasik FEEDBACK_MAIL, rowRate).
	FString Kunye(const TCHAR* Ad) { FString V; if (GConfig) GConfig->GetString(TEXT("Kervan"), Ad, V, GGameIni); return V.TrimStartAndEnd(); }
	FString UrlYaz(const FString& M) { FString V; const FTCHARToUTF8 U(*M); for (int32 i = 0; i < U.Length(); ++i) { const uint8 C = (uint8)U.Get()[i]; if (C < 128 && FChar::IsAlnum((TCHAR)C)) V.AppendChar((TCHAR)C); else V += FString::Printf(TEXT("%%%02X"), C); } return V; }
	int32 GrTaban = -1;   // cihazın kendi seçtiği kademe (Otomatik)
	Scalability::FQualityLevels GrAna;   // Otomatik'e dönünce aynen geri konur
}

int32 ATurOyun::AyarOku(int32 K) const
{
	switch (K)
	{
	case Dil: return bTr ? 0 : 1;
	case Yazi: return YaziB;
	case Ses: return bSes ? 0 : 1;
	case Muzik: return bRadyo ? 0 : 1;
	case Efekt: return bEfekt ? 0 : 1;
	case Fm: { int32 E = 0; for (int32 k = 1; k < 4; ++k) if (FMath::Abs(GFm[k] - FmSes) < FMath::Abs(GFm[E] - FmSes)) E = k; return E; }
	case Telsiz: return bTelsiz ? 0 : 1;
	case Grafik: return GrafikB;
	case His: return bHis ? 0 : 1;
	case TemaS: return KvTema;
	case DirTip: return KvDirTip + 1;   // satırda 0 Otomatik
	case Uzun: return KvBoy + 1;
	default: return 0;
	}
}

void ATurOyun::AyarYaz(int32 K, int32 V)
{
	if (AyarOku(K) == V) return;
	switch (K)
	{
	case Dil: Bas(V ? 98 : 97); break;
	case Yazi: YaziB = V; break;
	case Ses: Bas(92); break;
	case Muzik: Bas(94); break;
	case Efekt: bEfekt = V == 0; SesUygula(); break;
	case Fm: FmSes = GFm[FMath::Clamp(V, 0, 3)]; break;
	case Telsiz: Bas(93); break;
	case Grafik: GrafikB = V; GrafikUygula(); break;
	case His: Bas(V ? 96 : 95); break;
	case TemaS: KvTema = V; break;
	case DirTip: KvDirTip = V - 1; if (KvDireksiyon() && Faz == ETurFaz::Oyun) KvToastGoster(T(TEXT("Direksiyonu parmağınla çevir, bırakınca ortalanır."), TEXT("Turn the wheel with your finger; let go and it centres.")), FLinearColor::FromSRGBColor(FColor(191, 228, 255)), 3.f); break;
	case Uzun: KvBoy = V - 1; break;
	default: break;
	}
}

int32 ATurOyun::AyarDegisen() const
{
	int32 N = 0; for (const TPair<int32, int32>& Q : AyTaslak) N += AyarOku(Q.Key) != Q.Value;
	return N;
}

void ATurOyun::AyarUygula()
{
	for (int32 K = 1; K < AySay; ++K) if (const int32* V = AyTaslak.Find(K)) AyarYaz(K, *V);
	if (const int32* V = AyTaslak.Find(Dil)) AyarYaz(Dil, *V);   // dil en sona: ekranı yeniden kurar
	AyTaslak.Reset(); AyarKaydet(); AySonuc = 1.8f;
}

bool ATurOyun::AyarBas(int32 Id)
{
	// 200 + satır × 10 + seçenek: taslak; 401 vazgeç, 402 kaydet, 403 kaydetmeden çık, 404 kaydet ve çık, 405 lisanslar, 406 verilerimi sil
	if (Id < 200 || Id > 409) return false;
	if (Mola != 2) return true;
	if (Id < 200 + AySay * 10) { if (!bAySoru) AyTaslak.Add((Id - 200) / 10, (Id - 200) % 10); }
	else if (Id == 401) AyTaslak.Reset();
	else if (Id == 402) AyarUygula();
	else if (Id == 403) { AyTaslak.Reset(); bAySoru = false; Bas(91); }
	else if (Id == 404) { AyarUygula(); bAySoru = false; Bas(91); }
	else if (Id == 405) { Bas(87); YardimKay = 1e6f; }   // Nasıl Oynanır'ın sonu; üst sınırı HUD keser
	else if (Id == 407) { const FString Ad = Kunye(TEXT("GeriBildirim")); if (!Ad.IsEmpty()) FPlatformProcess::LaunchURL(*(TEXT("mailto:") + Ad + TEXT("?subject=") + UrlYaz(TEXT("Kervan Yolu ") + Titresim::Surum() + T(TEXT(" — Görüş"), TEXT(" — Feedback")))), nullptr, nullptr); }
	else if (Id == 408) { const FString No = Kunye(TEXT("MagazaNo")); if (!No.IsEmpty()) FPlatformProcess::LaunchURL(*(TEXT("https://apps.apple.com/app/id") + No + TEXT("?action=write-review")), nullptr, nullptr); }
	else if (Id == 406)
	{
		const double Sm = FPlatformTime::Seconds();
		if (AySilT < 0.0 || Sm - AySilT > 4.0) { AySilT = Sm; return true; }
		if (Sm - AySilT < 0.35) return true;   // aynı dokunuş iki kez gelmesin
		AySilT = -1.0; VeriSil();
	}
	return true;
}

void ATurOyun::VeriSil()
{
	// Klasik eraseData: kazanç, seferler ve ayarlar silinir. Dil ve öbür bölümün (İstanbul Turu) kayıtları kalır.
	KvBitti.Reset(); KvPara = 0; KvKm = 0.f; KvMontK = 0; KvEtutM = KvEtutB = 0; for (float& E : KvEnIyi) E = 0.f;
	bSes = bTelsiz = bRadyo = bHis = bEfekt = true; YaziB = 0; FmSes = 1.f; GrafikB = 0; KvTema = bOto ? 2 : 0; KvDirTip = bOto ? 0 : -1; KvBoy = bOto ? 1 : -1; bKvSerit = bKvLimitle = bKvDestekIpucu = false;
	IFileManager::Get().Delete(*KvKayitYolu()); IFileManager::Get().Delete(*FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("ayar.sav")));
	AyTaslak.Reset(); SesUygula(); GrafikUygula(); AyarKaydet();
	Mola = 0; Menuye();
}

void ATurOyun::GrafikUygula()
{
	if (GrTaban < 0) { GrAna = Scalability::GetQualityLevels(); GrTaban = FMath::Clamp(GrAna.ShadowQuality, 0, 4); GrOto = FMath::Clamp(GrTaban, 1, 3); if (GrafikB == 0) return; }
	const int32 Kd = GrafikB == 0 ? GrOto : GrafikB;   // 1 Düşük, 2 Orta, 3 Yüksek; çözünürlük kademenin içinde
	const bool bTaban = GrafikB == 0 && GrOto == FMath::Clamp(GrTaban, 1, 3);
	Scalability::FQualityLevels Q = GrAna;
	if (!bTaban) { Q.SetFromSingleQualityLevel(Kd); Q.ResolutionQuality = Kd == 1 ? 60.f : Kd == 2 ? 80.f : 100.f; }
	Scalability::SetQualityLevels(Q);
	{ const Scalability::FQualityLevels O = Scalability::GetQualityLevels(); UE_LOG(LogTemp, Warning, TEXT("AYAR grafik: secim %d, kademe %d; motorda golge %d, cozunurluk %.0f"), GrafikB, Kd, O.ShadowQuality, O.ResolutionQuality); }
}

void ATurOyun::GrafikTick()
{
	// Otomatik: sürüşte 8 sn boyunca 25 karenin altında kalırsa bir kademe iner (seçim sakladığı şey değil, yalnız bu oturum)
	const double Sm = FPlatformTime::Seconds(); const double Dt = GrSon > 0.0 ? Sm - GrSon : 0.0; GrSon = Sm;
	if (bOto || GrafikB != 0 || Faz != ETurFaz::Oyun || Mola != 0 || Dt <= 0.0 || Dt > 0.5) { GrYavas = 0.0; GrKare = 0; return; }
	GrYavas += Dt; ++GrKare;
	if (GrYavas < 8.0) return;
	if (GrKare < 200 && GrOto > 1) { --GrOto; GrafikUygula(); }
	GrYavas = 0.0; GrKare = 0;
}

bool ATurOyun::KvTemaAcik() const { return bKervan && (KvTema == 1 || (KvTema == 0 && Titresim::SistemAcik())); }
// Otomatik (G163): dokunmatik cihazda direksiyon simidi, klavye/oyun kolunda oklar (Klasik body.dirTeker telefonda).
bool ATurOyun::KvDireksiyon() const { return KvDirTip < 0 ? bDokunmatik : KvDirTip == 1; }
// Otomatik: telefonda/tablette oyun kısa aralarda oynanır, Kısa sefer; bilgisayar ve konsolda oturup oynanır, Tam sefer.
bool ATurOyun::KvKisaSefer() const { return KvBoy < 0 ? bDokunmatik : KvBoy == 0; }

FLinearColor ATurHUD::Tema(FLinearColor C, bool bYazi, bool bTam) const
{
	// Klasik html.aydinlik: kâğıt zemin (#f7f3e8 … #e2dac4), koyu yeşil yazı (#1d2e23); kırmızı ve altın çizgiler kalır. Sürüş ekranı her temada koyudur.
	if (!bAcik) return C;
	auto Rk = [&C](uint8 R, uint8 Gr, uint8 B, float A) { FLinearColor Q = FLinearColor::FromSRGBColor(FColor(R, Gr, B)); Q.A = A; return Q; };
	const float En = FMath::Max3(C.R, C.G, C.B), Az = FMath::Min3(C.R, C.G, C.B); const bool bGri = En - Az < 0.2f;
	if (bYazi)
	{
		if (bGri) return En > 0.95f ? Rk(0x1d, 0x2e, 0x23, C.A) : En > 0.5f ? Rk(0x46, 0x57, 0x4b, C.A) : C;
		if (C.G > C.R) return Rk(0x1f, 0x6f, 0x34, C.A);                       // artı
		return C.G > 0.42f && C.B < C.G * 0.75f && C.R - C.G < 0.62f && C.B < 0.4f ? Rk(0x7a, 0x50, 0x00, C.A) : Rk(0xb3, 0x26, 0x1e, C.A);   // altın / eksi
	}
	if (En > 0.85f && bGri) return C.A < 0.6f ? Rk(0x2d, 0x4a, 0x36, FMath::Min(1.f, C.A * 1.3f)) : C;   // ince çizgi, soluk zemin
	if (En < 0.2f && C.A > (bTam ? 0.61f : 0.45f)) { const float K = En / 0.2f; return Rk((uint8)(0xf5 - 26 * K), (uint8)(0xf0 - 28 * K), (uint8)(0xe3 - 38 * K), FMath::Max(C.A, 0.95f)); }   // panel zemini
	return C;
}

void ATurHUD::AyarPaneli(ATurOyun* O, float W, float Hh)
{
	const FLinearColor Beyaz(1.f, 1.f, 1.f), Kirmizi(0.85f, 0.12f, 0.1f), Sol(0.78f, 0.84f, 0.8f), Turuncu = FLinearColor::FromSRGBColor(FColor(240, 160, 97)), Yesil = FLinearColor::FromSRGBColor(FColor(95, 191, 108));
	const bool bT = O->bTr;
	auto M = [bT](const TCHAR* A, const TCHAR* B) { return FString(bT ? A : B); };
	const TArray<FString> AcKap = { M(TEXT("Açık"), TEXT("On")), M(TEXT("Kapalı"), TEXT("Off")) };
	static const TCHAR* Yb[5][2] = { { TEXT("Otomatik"), TEXT("Auto") }, { TEXT("Küçük"), TEXT("Small") }, { TEXT("Normal"), TEXT("Normal") }, { TEXT("Büyük"), TEXT("Large") }, { TEXT("Çok büyük"), TEXT("Extra large") } };
	static const TCHAR* Gb[4][2] = { { TEXT("Otomatik"), TEXT("Auto") }, { TEXT("Düşük"), TEXT("Low") }, { TEXT("Orta"), TEXT("Medium") }, { TEXT("Yüksek"), TEXT("High") } };
	const int32 Di = bT ? 0 : 1;
	TArray<FAySatir> Oyun, Yard;
	Oyun.Add({ Dil, TEXT("Dil · Language"), M(TEXT("Oyunun dili."), TEXT("The game language.")), { TEXT("Türkçe"), TEXT("English") } });
	if (O->bKervan) Oyun.Add({ TemaS, M(TEXT("Tema"), TEXT("Theme")), M(TEXT("Menü ve panellerin rengi. Sistem telefonun koyu/aydınlık ayarına uyar."), TEXT("Colour of menus and panels. System follows your phone's dark/light setting.")), { FString::Printf(TEXT("%s (%s)"), *M(TEXT("Sistem"), TEXT("System")), *(Titresim::SistemAcik() ? M(TEXT("Aydınlık"), TEXT("Light")) : M(TEXT("Koyu"), TEXT("Dark")))), M(TEXT("Aydınlık"), TEXT("Light")), M(TEXT("Koyu"), TEXT("Dark")) } });
	Oyun.Add({ Yazi, M(TEXT("Yazı boyutu"), TEXT("Text size")), M(TEXT("Otomatik telefonuna göre seçer. Yazılar küçük geliyorsa Büyük ya da Çok büyük yap."), TEXT("Auto picks for your device. If the text looks small, choose Large or Extra large.")),
		{ FString::Printf(TEXT("%s (%s)"), Yb[0][Di], Yb[O->YaziOto()][Di]), Yb[1][Di], Yb[2][Di], Yb[3][Di], Yb[4][Di] } });
	// G162 sırası: Dil, Tema, (yazı boyutu), ürüne özel satırlar, sonra ses ve grafik
	if (O->bKervan) Oyun.Add({ DirTip, M(TEXT("Direksiyon"), TEXT("Steering")), M(TEXT("Ok tuşları ya da ekranda çevrilen direksiyon simidi."), TEXT("Arrow buttons or an on-screen steering wheel.")), { FString::Printf(TEXT("%s (%s)"), *M(TEXT("Otomatik"), TEXT("Auto")), *(O->bDokunmatik ? M(TEXT("Direksiyon"), TEXT("Wheel")) : M(TEXT("Oklar"), TEXT("Arrows")))), M(TEXT("Oklar"), TEXT("Arrows")), M(TEXT("Direksiyon"), TEXT("Wheel")) } });
	if (O->bKervan) Oyun.Add({ Uzun, M(TEXT("Sefer uzunluğu"), TEXT("Trip length")), M(TEXT("Kısa sefer yolun bir bölümünü atlar; Tam sefer bütün yolu sürer."), TEXT("Short trip skips part of the road; Full trip drives all of it.")), { FString::Printf(TEXT("%s (%s)"), *M(TEXT("Otomatik"), TEXT("Auto")), *(O->bDokunmatik ? M(TEXT("Kısa"), TEXT("Short")) : M(TEXT("Tam"), TEXT("Full")))), M(TEXT("Kısa"), TEXT("Short")), M(TEXT("Tam"), TEXT("Full")) } });
	Oyun.Add({ Ses, M(TEXT("Ses"), TEXT("Sound")), M(TEXT("Oyunun bütün sesi. Kapalıyken müzik, motor ve telsiz susar."), TEXT("All game sound. When off, music, engine and radio are silent.")), AcKap });
	Oyun.Add({ Muzik, M(TEXT("Müzik"), TEXT("Music")), M(TEXT("Oyunun müziği. Spotify ya da başka bir uygulamada müzik dinlerken kapat; efektler çalmaya devam eder."), TEXT("The game's music. Turn it off while listening to Spotify or another app; sound effects keep playing.")), AcKap });
	Oyun.Add({ Efekt, M(TEXT("Ses efektleri"), TEXT("Sound effects")), M(TEXT("Dokunuş, ödül ve oyun içi sesler."), TEXT("Taps, rewards and in-game sounds.")), AcKap });
	if (O->bRadyoVar) Oyun.Add({ Fm, M(TEXT("Mr. Anduv! FM (radyo)"), TEXT("Mr. Anduv! FM (radio)")), M(TEXT("Mr. Anduv! FM radyosunun ses düzeyi."), TEXT("Volume of the Mr. Anduv! FM radio.")), { TEXT("%30"), TEXT("%55"), TEXT("%80"), TEXT("%100") } });
	if (O->bKervan) Oyun.Add({ Telsiz, M(TEXT("Telsiz anonsları (refakat, merkez)"), TEXT("Radio calls (escort, dispatch)")), M(TEXT("Refakat aracı ve merkezden kısa telsiz anonsları."), TEXT("Short radio calls from the escort car and dispatch.")), AcKap });
	Oyun.Add({ Grafik, M(TEXT("Grafik"), TEXT("Graphics")), M(TEXT("Otomatik cihaza göre seçer, takılırsa bir kademe iner. Düşük pil ve ısı için hafif çizer; Yüksek en keskin görüntü."), TEXT("Auto picks for your device and steps down if it stutters. Low draws light for battery and heat; High is the sharpest picture.")),
		{ FString::Printf(TEXT("%s (%s)"), Gb[0][Di], Gb[FMath::Clamp(O->GrOto, 1, 3)][Di]), Gb[1][Di], Gb[2][Di], Gb[3][Di] } });
	Oyun.Add({ His, M(TEXT("Sarsıntı ve titreşim"), TEXT("Shake and vibration")), M(TEXT("Çarpma ve bozuk yolda kamera sarsıntısı ve titreşim."), TEXT("Camera shake and vibration on impacts and rough roads.")), AcKap });
	if (O->bKervan)
	{
		const bool bEmin = O->AySilT >= 0.0 && FPlatformTime::Seconds() - O->AySilT <= 4.0;
		Yard.Add({ -87, M(TEXT("Nasıl Oynanır"), TEXT("How to Play")), M(TEXT("Kontroller, ipuçları ve rehber."), TEXT("Controls, tips and the guide.")), { M(TEXT("Aç"), TEXT("Open")) } });
		if (PLATFORM_IOS && !Kunye(TEXT("MagazaNo")).IsEmpty()) Yard.Add({ -408, M(TEXT("Puan ver"), TEXT("Rate")), M(TEXT("Beğendiysen mağazada bir puan çok yardımcı olur."), TEXT("If you like it, a store rating helps a lot.")), { M(TEXT("Puan ver"), TEXT("Rate")) } });
		if (!Kunye(TEXT("GeriBildirim")).IsEmpty()) Yard.Add({ -407, M(TEXT("Bize yaz"), TEXT("Write to us")), M(TEXT("Hata, öneri ya da soru: doğrudan yapımcıya gider."), TEXT("Bug, idea or question: goes straight to the developer.")), { M(TEXT("Gönder"), TEXT("Send")) } });
		Yard.Add({ -405, M(TEXT("Lisanslar ve kaynaklar"), TEXT("Licences and sources")), M(TEXT("Harita, yükseklik, ses, yazı tipi ve model kaynakları (Nasıl Oynanır'ın sonunda)."), TEXT("Map, elevation, sound, font and model sources (at the end of How to Play).")), { M(TEXT("Aç"), TEXT("Open")) } });
		Yard.Add({ -406, M(TEXT("Verilerimi sil"), TEXT("Erase my data")), M(TEXT("Kazanç, sefer ve ayarlar silinir."), TEXT("Earnings, trips and settings are erased.")), { bEmin ? M(TEXT("Emin misin? Tekrar dokun"), TEXT("Sure? Tap again")) : M(TEXT("Sil"), TEXT("Delete")) } });
	}

	O->DugmeR.Reset(); O->DugmeId.Reset();
	DrawRect(FLinearColor(0.f, 0.03f, 0.08f, 0.66f), 0, 0, W, Hh);
	const FLinearColor Zemin(0.025f, 0.045f, 0.05f, 1.f);
	const float Pw = FMath::Min(W - 24.f * S, (O->bDokunmatik ? 1800.f : 1360.f) * S), Px = (W - Pw) * 0.5f, Pad = 28.f * S, X0 = Px + Pad, Iw = Pw - Pad * 2.f - 14.f * S;
	const float Ob = 0.7f, Oa = 0.6f, Dh = FMath::Max(Yuk(Ob, true) * (bDokun ? 1.7f : 1.5f), 52.f * S), Gp = 10.f * S;
	const float Bh = FMath::Max(Yuk(1.1f, true), Dh) + 28.f * S, Ah = Dh + 28.f * S, Cy0 = Bh, Cy1 = Hh - Ah;
	DrawRect(Zemin, Px, 0, Pw, Hh);
	auto Hap = [&](int32 Id, float X, float Yy, float G, const FString& E, bool bSec, bool bAktif, const FLinearColor& Rk, float U0, float U1)
	{
		const float Kn = 3.f * S;
		DrawRect(bSec ? Rk : FLinearColor(1.f, 1.f, 1.f, bAktif ? 0.28f : 0.12f), X, Yy, G, Dh);
		DrawRect(bSec ? (Rk.R > Rk.G ? FLinearColor(0.16f, 0.03f, 0.03f, 1.f) : FLinearColor(0.03f, 0.13f, 0.06f, 1.f)) : FLinearColor(0.07f, 0.1f, 0.11f, 1.f), X + Kn, Yy + Kn, G - Kn * 2.f, Dh - Kn * 2.f);
		if (bAcik && bSec) { TGuardValue<bool> Tg(bAcik, false); DrawRect(FLinearColor::FromSRGBColor(Rk.R > Rk.G ? FColor(244, 205, 198) : FColor(186, 222, 188)), X + Kn, Yy + Kn, G - Kn * 2.f, Dh - Kn * 2.f); }   // açık temada seçili düğme dolu yeşil görünsün
		if (Yy + Dh > U0 && Yy < U1) Y(E, X + G * 0.5f, Yy + (Dh - Yuk(Ob, true)) * 0.5f, Ob, bAktif ? Beyaz : FLinearColor(0.6f, 0.65f, 0.63f), true, true, G - 16.f * S);
		const float A = FMath::Max(Yy, U0), B = FMath::Min(Yy + Dh, U1);
		if (bAktif && B - A > Dh * 0.4f) { O->DugmeR.Add(FBox2D(FVector2D(X, A), FVector2D(X + G, B))); O->DugmeId.Add(Id); }
	};
	float Yk = Cy0 + 6.f * S - O->AyKay; const float Bas0 = Yk;
	auto Grup = [&](const FString& Ad, const TArray<FAySatir>& L)
	{
		if (!L.Num()) return;
		const float Gh = Yuk(0.8f, true) + 14.f * S;
		if (Yk + Gh > Cy0 && Yk < Cy1) { DrawRect(FLinearColor(0.09f, 0.15f, 0.16f, 1.f), Px + 12.f * S, Yk, Pw - 38.f * S, Gh); Y(Ad, X0, Yk + 7.f * S, 0.8f, Beyaz, false, true); }
		Yk += Gh;
		for (const FAySatir& R : L)
		{
			const bool bEylem = R.K < 0; const int32 Sim = bEylem ? -1 : O->AyarOku(R.K); const int32* Ts = bEylem ? nullptr : O->AyTaslak.Find(R.K);
			const int32 Sc = Ts ? *Ts : Sim; const bool bDeg = Ts && *Ts != Sim;
			TArray<float> G; float Top = 0.f; for (const FString& E : R.Sec) { G.Add(FMath::Min(Gn(E, Ob, true) + 34.f * S, Iw)); Top += G.Last() + Gp; } Top -= Gp;
			const bool bYan = Iw - Top - 24.f * S > Iw * 0.36f; const float Tg = bYan ? Iw - Top - 24.f * S : Iw;
			const TArray<FString> Bs = Sar(R.Bas, Tg, Ob, true), Ac = Sar(R.Acik, Tg, Oa);
			const float Yz = Bs.Num() * Yuk(Ob, true) + Ac.Num() * Yuk(Oa);
			// haplar sığmazsa alt satıra kırılır
			TArray<FVector2D> Yer; float Hx = bYan ? X0 + Iw - Top : X0, Hy = bYan ? 0.f : Yz + 8.f * S; for (float g : G) { if (!bYan && Yer.Num() && Hx + g > X0 + Iw) { Hx = X0; Hy += Dh + Gp; } Yer.Add(FVector2D(Hx, Hy)); Hx += g + Gp; }
			const float Rh = (bYan ? FMath::Max(Yz, Dh) : Hy + Dh) + 22.f * S;
			if (Yk + Rh > Cy0 && Yk < Cy1)
			{
				if (bDeg) { DrawRect(FLinearColor(0.12f, 0.08f, 0.03f, 1.f), Px + 12.f * S, Yk, Pw - 38.f * S, Rh); DrawRect(Turuncu, Px + 12.f * S, Yk, 6.f * S, Rh); }
				DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.1f), X0, Yk + Rh - 1.f, Iw, 1.f);
				float Ty = Yk + (bYan ? (Rh - Yz) * 0.5f : 10.f * S);
				for (const FString& Q : Bs) { if (Ty + Yuk(Ob, true) > Cy0 && Ty < Cy1) Y(Q, X0, Ty, Ob, Beyaz, false, true, Tg); Ty += Yuk(Ob, true); }
				for (const FString& Q : Ac) { if (Ty + Yuk(Oa) > Cy0 && Ty < Cy1) Y(Q, X0, Ty, Oa, Sol, false, false, Tg); Ty += Yuk(Oa); }
				for (int32 k = 0; k < R.Sec.Num(); ++k)
					Hap(bEylem ? -R.K : 200 + R.K * 10 + k, Yer[k].X, Yk + (bYan ? (Rh - Dh) * 0.5f : 10.f * S + Yer[k].Y), G[k], R.Sec[k], bEylem ? R.K == -406 : k == Sc, true, bEylem ? Kirmizi : Yesil, Cy0, Cy1);
			}
			Yk += Rh;
		}
		Yk += 14.f * S;
	};
	Grup(M(TEXT("Oyun"), TEXT("Game")), Oyun);
	Grup(M(TEXT("Yardım ve destek"), TEXT("Help and support")), Yard);
	if (Yk + Yuk(Oa) > Cy0 && Yk < Cy1) Y(M(TEXT("Bir Mr. Anduv! yapımıdır."), TEXT("A Mr. Anduv! production.")) + TEXT("  ·  ") + M(TEXT("Sürüm "), TEXT("Version ")) + Titresim::Surum(), Px + Pw * 0.5f, Yk, Oa, Beyaz, true, false);
	Yk += Yuk(Oa) + 14.f * S;
	const float Boy1 = Yk - Bas0 + 6.f * S, Ch = Cy1 - Cy0;
	O->AyKayMax = FMath::Max(0.f, Boy1 - Ch); O->AyKay = FMath::Clamp(O->AyKay, 0.f, O->AyKayMax);
	if (O->AyKayMax > 0.f) { const float Cb = FMath::Max(40.f * S, Ch * Ch / Boy1); DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.1f), Px + Pw - 14.f * S, Cy0, 6.f * S, Ch); DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.45f), Px + Pw - 14.f * S, Cy0 + (Ch - Cb) * O->AyKay / O->AyKayMax, 6.f * S, Cb); }
	// başlık ve alttaki kaydetme çubuğu kayan satırların üstünü örter
	DrawRect(Zemin, Px, 0, Pw, Cy0); DrawRect(Kirmizi, Px, 0, Pw, 6.f * S); DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.2f), Px, Cy0 - 1.f, Pw, 1.f);
	Y(M(TEXT("Ayarlar"), TEXT("Settings")), X0, (Bh - Yuk(1.1f, true)) * 0.5f, 1.1f, Beyaz, false, true);
	const FString Kpt = M(TEXT("Kapat"), TEXT("Close")); const float Kg = Gn(Kpt, Ob, true) + 60.f * S;
	const int32 N = O->AyarDegisen();
	Hap(91, Px + Pw - Pad - Kg, (Bh - Dh) * 0.5f, Kg, Kpt, false, !O->bAySoru, Yesil, 0.f, Hh);
	DrawRect(FLinearColor(0.04f, 0.07f, 0.075f, 1.f), Px, Cy1, Pw, Ah); DrawRect(N ? Turuncu : FLinearColor(1.f, 1.f, 1.f, 0.2f), Px, Cy1, Pw, 2.f * S);
	const FString Kd = M(TEXT("Değişiklikleri kaydet"), TEXT("Save changes")), Vz = M(TEXT("Vazgeç"), TEXT("Discard"));
	const float Kdg = Gn(Kd, Ob, true) + 40.f * S, Vzg = Gn(Vz, Ob, true) + 40.f * S, By = Cy1 + (Ah - Dh) * 0.5f, Bx = Px + Pw - Pad - Kdg;
	Hap(402, Bx, By, Kdg, Kd, N > 0, N > 0 && !O->bAySoru, Yesil, 0.f, Hh); Hap(401, Bx - Gp - Vzg, By, Vzg, Vz, false, N > 0 && !O->bAySoru, Yesil, 0.f, Hh);
	const FString Dr = N ? FString::Printf(TEXT("%d%s"), N, bT ? TEXT(" değişiklik kaydedilmedi") : TEXT(" unsaved change(s)")) : O->AySonuc > 0.f ? M(TEXT("Ayarlar kaydedildi"), TEXT("Settings saved")) : M(TEXT("Kaydedilmemiş değişiklik yok"), TEXT("No unsaved changes"));
	Y(Dr, X0, Cy1 + (Ah - Yuk(Ob)) * 0.5f, Ob, N ? Turuncu : O->AySonuc > 0.f ? Yesil : Sol, false, false, Bx - Gp * 2.f - Vzg - X0);
	if (!O->bAySoru) return;
	// kaydetmeden çıkış sorusu: Kaydet öne seçili; Esc soruyu kapatır, Ayarlar'da kalınır
	O->DugmeR.Reset(); O->DugmeId.Reset();
	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), 0, 0, W, Hh);
	const FString Ev = M(TEXT("Kaydet"), TEXT("Save")), Hy2 = M(TEXT("Kaydetmeden çık"), TEXT("Leave without saving")), Ba = M(TEXT("Değişiklikler kaydedilmedi"), TEXT("Unsaved changes"));
	const float Eg = Gn(Ev, Ob, true) + 60.f * S, Hg = Gn(Hy2, Ob, true) + 40.f * S, Sw = FMath::Min(W - 40.f * S, FMath::Max3(Eg + Hg + Gp + Pad * 2.f, Gn(Ba, 0.9f, true) + Pad * 2.f, 760.f * S)), Sx = (W - Sw) * 0.5f;
	const TArray<FString> Sm = Sar(M(TEXT("Ayarlarda yaptığın değişiklikleri kaydedelim mi?"), TEXT("Save the changes you made in Settings?")), Sw - Pad * 2.f, Ob);
	const float Sh = Yuk(0.9f, true) + Sm.Num() * Yuk(Ob) + Dh + 76.f * S; float Sy = (Hh - Sh) * 0.5f;
	DrawRect(Zemin, Sx, Sy, Sw, Sh); DrawRect(Turuncu, Sx, Sy, Sw, 6.f * S); Sy += 24.f * S;
	Y(Ba, Sx + Pad, Sy, 0.9f, Beyaz, false, true, Sw - Pad * 2.f); Sy += Yuk(0.9f, true) + 8.f * S;
	for (const FString& Q : Sm) { Y(Q, Sx + Pad, Sy, Ob, Sol, false, false, Sw - Pad * 2.f); Sy += Yuk(Ob); }
	Sy += 22.f * S;
	Hap(404, Sx + Sw - Pad - Eg, Sy, Eg, Ev, true, true, Yesil, 0.f, Hh); Hap(403, Sx + Sw - Pad - Eg - Gp - Hg, Sy, Hg, Hy2, false, true, Yesil, 0.f, Hh);
}
