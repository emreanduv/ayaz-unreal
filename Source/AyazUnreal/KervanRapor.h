// Kervan Yolu Kariyer: Sefer Raporu hesabı. Kaynak Klasik (web index.html): JT, jobCosts, resetGame (deadline), yakitLogic, showReport; js/firma.js (kiralar).
// Unreal'a bağlı değildir: Tools/kervan_rapor_dene.js bu dosyayı derleyip aynı girdilerle Klasik'in kendi satırlarıyla karşılaştırır.
#pragma once
#include <cmath>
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

	// JT[t].v: teslim süresini belirleyen ortalama hız (m/s)
	inline double OrtHiz(const char* T)
	{
		struct { const char* Ad; double V; } const L[] = { { "nasel", 9 }, { "hub", 10.5 }, { "aktarma", 9.5 }, { "ankraj", 11 }, { "konteyner", 12.5 }, { "kasa", 12.5 }, { "kule", 10.2 }, { "kanat", 9.6 }, { "yedek", 15.5 }, { "donus", 13 } };
		for (const auto& K : L) if (!std::strcmp(T, K.Ad)) return K.V;
		return 12.5;
	}
	// resetGame deadline. BolgeEk: ege kanat +110, karlı bölge +90, trakya +40 (Modern'de şimdilik yalnız marmara: 0)
	inline double SureSiniri(double YolM, const char* T, double BolgeEk = 0) { return Yuvarla(YolM / OrtHiz(T) + 50 + (Ithal(T) ? 60 : Agir(T) ? 25 : 10) + BolgeEk); }

	// Motorin (yakitLogic): gerçek güzergâh km'si oyun yoluna oranlanır; gazda × 1,15, gazsız × 0,75
	constexpr double DizelTl = 89.0;
	inline double LitreKm(const char* T) { return !std::strcmp(T, "donus") ? .32 : Agir(T) ? .6 : .42; }
	inline double Yakim(double Metre, double YolM, double GercekKm, const char* T, bool bGaz) { return Metre / YolM * GercekKm * LitreKm(T) * (bGaz ? 1.15 : .75); }

	enum EKalem { Ordino, Antrepo, Izin, Kgm, Prot, KiraTel, KiraSpmt, Yakit, Indirme, Montaj, Etut, EtutAcil, KalemSay };
	struct FKalem { int Ad; double Tl; };

	// jobCosts (index.html + firma.js; firma donanımı ve beceri yokken). Ege'nin blade lifter satırları o donanımla gelecek. Dönen: kalem sayısı
	inline int Masraf(double F, const char* T, bool bProtokol, FKalem* L)
	{
		int N = 0;
		if (!std::strcmp(T, "donus")) return 0;
		L[N++] = { Ordino, -EnCok(250, Elli(F * .01)) };
		if (Ithal(T) || !std::strcmp(T, "konteyner")) L[N++] = { Antrepo, -Elli(F * .02) };
		if (Agir(T)) { L[N++] = { Izin, -Elli(F * .03) }; L[N++] = { Kgm, -Elli(F * .04) }; }
		if (!std::strcmp(T, "kanat") && bProtokol) L[N++] = { Prot, -Elli(F * .05) };
		if (!std::strcmp(T, "kanat")) L[N++] = { KiraTel, -Elli(F * .10) };
		if (Biri(T, { "nasel", "aktarma" })) L[N++] = { KiraSpmt, -Elli(F * .07) };
		return N;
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
