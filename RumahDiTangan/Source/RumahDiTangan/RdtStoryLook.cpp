// Barang-barang yang mengundang komentar. Pemain yang berhenti sebentar di dekatnya mendengar satu kenangan kecil.
// Tidak pernah wajib, tidak pernah menyela, dan tidak pernah diulang.
#include "HouseStateSubsystem.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtStory.h"

namespace
{
	enum class EPlace : uint8 { Outside, Tempuran, Room, Attic, Cellar };

	struct FKeepsake
	{
		EPlace Place;
		/** Di luar: titik dunia, atau cm dari ConfluenceOrigin untuk Tempuran. Di dalam: cm rumah, di lantai tempat orangnya berdiri. */
		FVector Spot;
		double Near;
		TArray<const TCHAR*> Lines;
		/** Cuma benar di cerita siang. Malamnya lampion pohon baikan menyala, gudangnya bukan gembokan Kakek, dan harinya sudah hari itu. */
		bool bDay = false;
	};

	const TArray<FKeepsake>& Keepsakes()
	{
		static const TArray<FKeepsake> All = {
			// Halaman, kebun, dan lembah: barang yang ditemui Damar.
			{EPlace::Outside, FVector(120.0, -255.0, 0.0), 150.0, {TEXT("D Papan dijual. Tiga tahun di gudang, baru tadi kupasang."), TEXT("K?Kok tulisannya miring-miring?"), TEXT("D ...Dari dulu emang begitu.")}},
			{EPlace::Outside, FVector(-330.0, 175.0, 0.0), 150.0, {TEXT("D Kotak suratnya karatan. Dulu tiap lebaran ada kartu dari kamu."), TEXT("K Terus aku pindah ke stiker. Maaf.")}},
			{EPlace::Outside, FVector(190.0, 330.0, 0.0), 140.0, {TEXT("D Ini kardus barangmu, Kir. Piala sama boneka."), TEXT("K?Bonekanya kamu bungkusin satu-satu?"), TEXT("D Takut masuk angin.")}},
			{EPlace::Outside, FVector(1650.0, 480.0, 0.0), 190.0, {TEXT("D Daster Nenek masih kujemur. Nggak tahu kenapa."), TEXT("K Kalau itu berkibar, artinya supnya udah matang. Aku pasti lari pulang.")}, true},
			{EPlace::Outside, FVector(730.0, 1185.0, 0.0), 170.0, {TEXT("D?Orang-orangan sawahnya pakai seragam SMP-ku!"), TEXT("K+Pantas burungnya takut.")}},
			{EPlace::Outside, FVector(560.0, 1290.0, 0.0), 160.0, {TEXT("D Tomatnya numbuh sendiri. Nggak ada yang nyiram."), TEXT("K Baris kiri punyamu, baris kanan punyaku. Punyaku lebih gede.")}},
			{EPlace::Outside, FVector(1230.0, -1830.0, -260.0), 210.0, {TEXT("D Dulu kolam ini rasanya segede laut."), TEXT("K+Kamu pernah hampir tenggelam di situ. Airnya sedengkul.")}},
			{EPlace::Outside, FVector(1500.0, -2900.0, 160.0), 260.0, {TEXT("D Dari sini pohon oranyenya kelihatan. Jauh, ya."), TEXT("K?Lampionnya kok mati semua?"), TEXT("D Siapa yang mau nyalain.")}, true},
			{EPlace::Outside, FVector(-620.0, -205.0, 0.0), 150.0, {TEXT("D Pintu ini digembok terus sejak Kakek nggak ada."), TEXT("K?Dam, barusan ada yang ngetuk dari bawah."), TEXT("D!Nggak lucu, Kir.")}, true},
			// Tempuran: yang dilewati Damar di antara satu bilah dan bilah berikutnya.
			{EPlace::Tempuran, FVector(-330.0, -330.0, 1200.0), 170.0, {TEXT("D Bangku Kakek. Mancingnya dari atas sini, senarnya dua puluh meter."), TEXT("K?Pernah dapat?"), TEXT("D Sandal.")}},
			{EPlace::Tempuran, FVector(1600.0, 1130.0, 0.0), 210.0, {TEXT("D Ini kincir percobaannya. Lima kali bikin, lima-limanya macet."), TEXT("K?Yang keenam jadi?"), TEXT("D Yang keenam Nenek yang ngukur kayunya.")}},
			{EPlace::Tempuran, FVector(2480.0, 1160.0, 0.0), 180.0, {TEXT("K!Dam, di sebelahmu ada orang!"), TEXT("D Orang-orangan. Itu baju Kakek."), TEXT("K~...Kirain.")}},
			{EPlace::Tempuran, FVector(-1250.0, 960.0, 0.0), 210.0, {TEXT("D Jemuran siapa ini, nggak diangkat dari kemarin."), TEXT("K Sarungnya kayak punya Pak Darto."), TEXT("D Pantas tadi dia ronda pakai handuk.")}},
			{EPlace::Tempuran, FVector(480.0, 2140.0, 0.0), 190.0, {TEXT("D Rakit tujuh belasan. Tahun lalu tenggelam pas lomba."), TEXT("K+Hahaha! Siapa yang naik?"), TEXT("D ...Aku.")}},
			{EPlace::Tempuran, FVector(2850.0, 1960.0, 0.0), 200.0, {TEXT("D Gapuranya kelihatan dari sini. Dulu kita yang ngecat."), TEXT("K Kamu yang ngecat. Aku yang numpahin.")}},
			// Rumah, loteng, dan gudang: barang yang ditemui Kirana.
			{EPlace::Room, FVector(-545.0, -170.0, 0.0), 75.0, {TEXT("K?Buku dongeng Nenek! Lho, halaman terakhirnya mana?"), TEXT("D Jadi perahu. Maaf."), TEXT("K!Dua puluh tahun aku penasaran itu tamatnya gimana!")}},
			{EPlace::Room, FVector(-430.0, -180.0, 0.0), 65.0, {TEXT("K Mesin jahit Nenek. Rok sekolahku semua dari sini."), TEXT("D Celanaku juga. Motif bunga.")}},
			{EPlace::Room, FVector(-290.0, -180.0, 0.0), 65.0, {TEXT("K TV ini masih harus digebuk dulu, nggak?"), TEXT("D Sebelah kiri. Kalau kanan jadinya siaran bola.")}},
			{EPlace::Room, FVector(-480.0, 150.0, 0.0), 70.0, {TEXT("K Kursi goyang Nenek. Masih bau minyak kayu putih."), TEXT("D Kadang goyang sendiri malam-malam. Kubiarin aja.")}},
			{EPlace::Room, FVector(560.0, 205.0, 0.0), 75.0, {TEXT("K Tanggal besok dilingkari merah."), TEXT("D Hari pindahan."), TEXT("K Sampai tiga kali gini ngelingkarinnya."), TEXT("D Pulpennya macet.")}, true},
			{EPlace::Room, FVector(560.0, -205.0, 0.0), 75.0, {TEXT("K Resep sup Nenek. Makin ke bawah tulisannya makin miring."), TEXT("D~Tangannya udah susah waktu itu. Mau kutulisin, malah aku yang dimarahin.")}},
			{EPlace::Attic, FVector(-800.0, -260.0, 0.0), 130.0, {TEXT("K?Ini Pak Jago waktu muda? Kinclong amat!"), TEXT("J+Banyak yang naksir. Merpati, kebanyakan.")}},
			{EPlace::Attic, FVector(-310.0, -340.0, 0.0), 120.0, {TEXT("K Gambar krayonku. Rumahnya kukasih kaki."), TEXT("D Katamu biar rumahnya bisa ikut jalan-jalan."), TEXT("K+Kesampaian, tuh.")}},
			{EPlace::Attic, FVector(-20.0, -340.0, 0.0), 110.0, {TEXT("K Perahu kertasnya masih ada. Yang ini ngalahin punyamu."), TEXT("D Jurinya Kakek. Kamu sogok biskuit.")}},
			{EPlace::Cellar, FVector(-950.0, 110.0, 300.0), 120.0, {TEXT("K?Acar Nenek. Ini tahun berapa, ya?"), TEXT("D!Jangan dibuka!")}},
		};
		return All;
	}
}

void FRdtStory::TickLook(float DeltaTime)
{
	LookWait -= DeltaTime;
	if (ARdtCharacter* Person = Looker.Get())
	{
		// Kepalanya menoleh ke barang yang dibicarakan, sampai ia berjalan lagi.
		LookLeft -= DeltaTime;
		if (LookLeft < 0.0 || Person->GetVelocity().Size2D() > 60.0 || Game.GetScene())
		{
			Person->Watch.Reset();
			Looker.Reset();
		}
	}
	const bool bCalm = (House.Beat == EStoryBeat::Tempuran && !House.Confluence.bBusy && !House.IsAtLamp()) || House.Beat == EStoryBeat::Jembatan || House.Beat == EStoryBeat::Tangga || House.Beat == EStoryBeat::Kincir || (House.Beat == EStoryBeat::Sumber && !House.Spring.bInside) || (House.Beat == EStoryBeat::Titipan && House.Titip.Where == ETitip::Rack) || House.Beat == EStoryBeat::Sup || House.Beat == EStoryBeat::Kecil;
	if (!bCalm || LookWait > 0.0 || Lines.Num() > 0 || bStaging || IsQuiet() || Game.GetPhoto())
	{
		LookTime = 0.0;
		return;
	}
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	const TArray<FKeepsake>& All = Keepsakes();
	int32 Found = INDEX_NONE;
	for (int32 Index = 0; Index < All.Num() && Found == INDEX_NONE; ++Index)
	{
		const FKeepsake& One = All[Index];
		const bool bOut = One.Place <= EPlace::Tempuran;
		const ARdtCharacter* Person = bOut ? static_cast<const ARdtCharacter*>(Damar) : Kirana;
		// Sekecil kancing, barang di dinding itu jauh di atas kepalanya.
		if (Seen.Contains(Index) || !Person || !Person->IsOnGround() || Person->GetVelocity().Size2D() > 60.0 || (!bOut && House.bTiny))
		{
			continue;
		}
		if ((One.bDay && House.bNight) || (bOut && (One.Place == EPlace::Tempuran) != (House.Beat == EStoryBeat::Tempuran)))
		{
			continue;
		}
		if (!bOut && (House.bStairs || House.bUpper || One.Place != (House.bAttic ? EPlace::Attic : House.bCellar ? EPlace::Cellar : EPlace::Room)))
		{
			continue;
		}
		const FVector Here = bOut ? Person->GetActorLocation() - FVector(0.0, 0.0, 96.0) : House.GetKiranaFeet();
		const FVector Center = One.Spot + (One.Place == EPlace::Tempuran ? UHouseStateSubsystem::ConfluenceOrigin : FVector::ZeroVector);
		if (FVector::Dist2D(Here, Center) < One.Near && FMath::Abs(Here.Z - Center.Z) < 130.0)
		{
			Found = Index;
		}
	}
	LookTime = Found != INDEX_NONE && Found == LookAt ? LookTime + DeltaTime : 0.0;
	LookAt = Found;
	if (LookTime > LookLong)
	{
		Seen.Add(Found);
		Say(All[Found].Lines);
		const bool bOut = All[Found].Place <= EPlace::Tempuran;
		Looker = bOut ? static_cast<ARdtCharacter*>(Damar) : Kirana;
		Looker->Watch = (All[Found].Place == EPlace::Tempuran ? All[Found].Spot + UHouseStateSubsystem::ConfluenceOrigin : bOut ? All[Found].Spot : House.GetRoomSpace().TransformPosition(All[Found].Spot * FVector(1.12, 1.12, 1.0))) + FVector(0.0, 0.0, 110.0);
		LookLeft = 4.0;
		LookWait = LookGap;
	}
}
