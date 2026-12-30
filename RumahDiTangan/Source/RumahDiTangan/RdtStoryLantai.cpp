// Cerita lantai atas yang lapuk: Kirana menyeberang di atas perabot yang diluncurkan Damar, dan panci Nenek menahan genteng yang rontok.
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtLantai.h"
#include "RdtSound.h"
#include "RdtStory.h"

void FRdtStory::TickUpper(float DeltaTime)
{
	const FLantaiSim& Sim = House.Upper;
	const FVector Feet = House.GetKiranaFeet();
	const int32 Lane = RdtLantai::LaneOf(Feet);
	UpperTime += DeltaTime;
	if (Once(TEXT("lantai atas")))
	{
		Interrupt({TEXT("K!Dam, lantai atasnya ambrol. Tinggal balok doang!"),
			TEXT("D?Kok bisa? Dulu kan kamar kita."),
			TEXT("J Genteng bocor bertahun-tahun. Kayunya lapuk, tahu-tahu bolong."),
			TEXT("K Perabotnya masih nangkring di balok. Yang ini malah ada rodanya.")});
	}
	if (Sim.Stand == 0 && Once(TEXT("naik peti")))
	{
		Interrupt({TEXT("K+Aku naik petinya. Pelan-pelan, ya, Dam!"), TEXT("D Pelan, siap.")});
	}
	if (Sim.Crashes > 0 && Once(TEXT("genteng rontok")))
	{
		Interrupt({TEXT("K-Aduh! Ketiban genteng."), TEXT("D?Kepalamu nggak apa-apa?"), TEXT("K Pancinya yang kena. Makasih, Nek.")});
	}
	else if (Sim.Crashes > 1 && Sim.Knocks == FLantaiSim::Dents && Once(TEXT("panci penyok")))
	{
		Interrupt({TEXT("K!Pancinya udah penyok! Sekali lagi, kepalaku yang kena!")});
	}
	if (Lane == 1 && Sim.Rest == 2 && Once(TEXT("peti berat")))
	{
		Interrupt({TEXT("K Yang ini peti jati Nenek. Nggak ada rodanya."), TEXT("D?Berarti miringnya harus banyak?"), TEXT("K Iya. Bilang dulu, biar aku pegangan.")});
	}
	if (Lane == 1 && Sim.Rest == 3 && Once(TEXT("gerobak")))
	{
		Interrupt({TEXT("K+Eh, gerobakmu! Yang dulu buat narik aku keliling rumah."), TEXT("D Sekarang kamu kutarik lagi.")});
	}
	if (Lane == 2 && Once(TEXT("kasur lipat")))
	{
		Interrupt({TEXT("K Kasur lipat Nenek. Tapi ada balok ambruk di tengah jalannya."), TEXT("D?Bisa kamu lompatin?"), TEXT("K+Kasurnya masih mentul. Bisa, kali.")});
	}
}

FString FRdtStory::GetUpperObjective(bool bDamar) const
{
	return bDamar ? TEXT("Bantu Kirana nyeberang lantai atas") : TEXT("Cari jalan ke pintu tangga");
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetUpperHint() const
{
	switch (RdtLantai::LaneOf(House.GetKiranaFeet()))
	{
	case 0: return {TEXT("J Lantainya bolong, tapi baloknya masih kuat. Lihat yang nangkring di atasnya."), TEXT("J Kirana naik ke petinya. Damar miringkan sedikit saja, jangan dibanting.")};
	case 1: return House.Upper.Rest >= 3 ? TPair<const TCHAR*, const TCHAR*>{TEXT("J Gerobak kecil itu gampang jalan, Dam."), TEXT("J Kirana naik ke gerobaknya. Damar miringkan sedikit ke arah lubang.")}
		: TPair<const TCHAR*, const TCHAR*>{TEXT("J Peti jati itu berat. Miring sedikit, dia nggak bakal gerak."), TEXT("J Kirana tahan {Shift}, Damar miringkan curam. Tegakkan waktu petinya di tengah lubang.")};
	default: return {TEXT("J Kasur itu masih mentul, Kirana."), TEXT("J Kirana naik ke kasurnya, lalu lompat tiap ketemu balok. Damar jalankan pelan-pelan.")};
	}
}
