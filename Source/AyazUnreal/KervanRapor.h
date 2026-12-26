// Kervan Yolu Kariyer: Sefer Raporu hesabı. Kaynak Klasik (web index.html): JT, jobCosts, resetGame (deadline), yakitLogic, showReport; js/firma.js (kiralar).
// Unreal'a bağlı değildir: Tools/kervan_rapor_dene.js bu dosyayı derleyip aynı girdilerle Klasik'in kendi satırlarıyla karşılaştırır.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace KvRapor
{
	inline double Yuvarla(double X) { return std::floor(X + 0.5); }              // JS Math.round
	inline double Elli(double X) { return Yuvarla(X / 50.0) * 50.0; }            // Math.round(x/50)*50
	inline double EnAz(double A, double B) { return A < B ? A : B; }
	inline double EnCok(double A, double B) { return A > B ? A : B; }
	inline bool Biri(const char* T, std::initializer_list<const char*> L) { for (const char* K : L) if (!std::strcmp(T, K)) return true; return false; }
	inline bool Agir(const char* T) { return Biri(T, { "kanat", "nasel", "kule", "aktarma", "hub" }); }      // HEAVY
	inline bool Ithal(const char* T) { return Biri(T, { "kanat", "nasel", "hub", "aktarma" }); }             // IMPORT

	// Bölge talebi (garaj.js talep, index.html hash2): iki seferde bir değişir, 0,86–1,22; navlun buna göre çarpılıp 50 TL'ye yuvarlanır.
	// Bolge: Klasik REG_KEYS sırası (GKsBolge ile aynı), Biten: tamamlanan sefer sayısı. Dönüş ve acil görev etkilenmez.
	inline double Talep(int Biten, int Bolge)
	{
		uint32_t n = (uint32_t)(Biten / 2 * 7 + 1) * 374761393u ^ (uint32_t)(Bolge * 13 + 91) * 668265263u;
		n = (n ^ (n >> 13)) * 1274126177u;
		return Yuvarla((.86 + (double)(n ^ (n >> 16)) / 4294967295.0 * .36) * 100) / 100;
	}
	inline double Navlun(double Ham, const char* T, int Biten, int Bolge, bool b80 = false)
	{
		if (Biri(T, { "donus", "acil" })) return Ham;
		// 80 m kanatta (kl80) tablo %12 farkı içerir; Klasik onu talepten sonra ekler, her adımda 50 TL'ye yuvarlar
		return b80 ? Elli(Elli(Elli(Ham / 1.12) * Talep(Biten, Bolge)) * 1.12) : Elli(Ham * Talep(Biten, Bolge));
	}
	inline bool Protokol(int Bolge) { return Bolge <= 2 || Bolge == 5 || Bolge == 6; }   // DUZ_REG: marmara, ege, sivas, hatay, karadeniz
	// Sefer kartındaki "Belge ve aktarma masrafı": Ege kanadında vinç ve blade lifter da var (firma donanımı yokken)
	inline double KartMasraf(double F, const char* T, int Bolge);

	// JT[t].v: teslim süresini belirleyen ortalama hız (m/s)
	inline double OrtHiz(const char* T)
	{
		struct { const char* Ad; double V; } const L[] = { { "nasel", 9 }, { "hub", 10.5 }, { "aktarma", 9.5 }, { "ankraj", 11 }, { "konteyner", 12.5 }, { "kasa", 12.5 }, { "kule", 10.2 }, { "kanat", 9.6 }, { "yedek", 15.5 }, { "donus", 13 } };
		for (const auto& K : L) if (!std::strcmp(T, K.Ad)) return K.V;
		return 12.5;
	}
	// resetGame deadline. BolgeEk: ege kanat +110, karlı bölge +90, trakya +40 (Modern'de şimdilik yalnız marmara: 0)
	// YasalSn: yük sınırında hiç durmadan rota süresi. Süre bunun 1,2 katından kısa olamaz (Klasik yasalSure, 26 Ara)
	inline double SureSiniri(double YolM, const char* T, double BolgeEk = 0, bool bIthal = true, double YasalSn = 0)
	{
		const double K = Yuvarla(YolM / OrtHiz(T) + 50 + (Ithal(T) && bIthal ? 60 : Agir(T) ? 25 : 10) + BolgeEk), Y = Yuvarla(YasalSn * 1.2);
		return K > Y ? K : Y;
	}

	// Motorin (yakitLogic): gerçek güzergâh km'si oyun yoluna oranlanır; gazda × 1,15, gazsız × 0,75
	constexpr double DizelTl = 89.0;
	inline double LitreKm(const char* T) { return !std::strcmp(T, "donus") ? .32 : Agir(T) ? .6 : .42; }
	inline double Yakim(double Metre, double YolM, double GercekKm, const char* T, bool bGaz) { return Metre / YolM * GercekKm * LitreKm(T) * (bGaz ? 1.15 : .75); }

	enum EKalem { Ordino, Antrepo, Izin, Kgm, Prot, KiraTel, KiraSpmt, Yakit, Indirme, Montaj, Etut, EtutAcil, Deneme, KalemSay };
	struct FKalem { int Ad; double Tl; };

	// jobCosts (index.html + firma.js; firma donanımı ve beceri yokken). Ege'nin blade lifter satırları o donanımla gelecek. Dönen: kalem sayısı
	inline int Masraf(double F, const char* T, bool bProtokol, FKalem* L, bool bIthal = true)   // bIthal false: deneme sürüşü (Klasik santiye.js kanadı IMPORT'tan çıkarır)
	{
		int N = 0;
		if (!std::strcmp(T, "donus")) return 0;
		L[N++] = { Ordino, -EnCok(250, Elli(F * .01)) };
		if ((Ithal(T) && bIthal) || !std::strcmp(T, "konteyner")) L[N++] = { Antrepo, -Elli(F * .02) };
		if (Agir(T)) { L[N++] = { Izin, -Elli(F * .03) }; L[N++] = { Kgm, -Elli(F * .04) }; }
		if (!std::strcmp(T, "kanat") && bProtokol) L[N++] = { Prot, -Elli(F * .05) };
		if (!std::strcmp(T, "kanat")) L[N++] = { KiraTel, -Elli(F * .10) };
		if (Biri(T, { "nasel", "aktarma" })) L[N++] = { KiraSpmt, -Elli(F * .07) };
		return N;
	}

	inline double KartMasraf(double F, const char* T, int Bolge)
	{
		FKalem L[KalemSay]; const int N = Masraf(F, T, Protokol(Bolge), L); double M = 0;
		for (int i = 0; i < N; ++i) if (L[i].Tl < 0) M -= L[i].Tl;
		return !std::strcmp(T, "kanat") && Bolge == 1 ? M + Elli(F * .06) + Elli(F * .08) : M;
	}

	struct FSonuc { double Hasar = 0, Sigorta = 0, Gecikme = 0, Prim = 0, Net = 0; int Yildiz = 1; };
	// showReport: F navlun, Nd hasarlı işaret (G.nbad), Dmg yük hasarı %, Teslim ve Sinir sn, Csum masraf toplamı (işaretli)
	inline FSonuc Hesapla(double F, int Nd, double Dmg, double Teslim, double Sinir, double Ceza, int Tiket, double Csum)
	{
		FSonuc R;
		R.Hasar = Nd ? F * (.06 * Nd + Dmg / 100 * .35) : 0;
		const double Muaf = Elli(F * .12);
		R.Sigorta = R.Hasar > Muaf ? Yuvarla((R.Hasar - Muaf) * .6) : 0;
		const double Gec = EnCok(0, Teslim - Sinir);
		R.Gecikme = EnAz(F * .3, std::ceil(Gec / 10) * F * .02);
		R.Prim = Nd == 0 && !Tiket ? F * .1 : 0;
		R.Net = Yuvarla(F - R.Hasar + R.Sigorta - R.Gecikme + R.Prim - Ceza + Csum);
		const double Bek = EnCok(F * .3, F + Csum);   // beklenen net: navlun − sefer giderleri
		R.Yildiz = R.Net > Bek * 1.05 ? 3 : R.Net > Bek * .8 ? 2 : 1;
		return R;
	}
}
