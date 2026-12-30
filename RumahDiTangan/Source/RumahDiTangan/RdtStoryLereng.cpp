// Jalan atas yang longsor: Damar menggendong rumah dari bongkah ke bongkah, Kirana di bubungan memegang kait dan talinya. Sesudahnya tidak ada jalan balik.
#include "GameFramework/CharacterMovementComponent.h"
#include "HouseCarried.h"
#include "RdtBody.h"
#include "RdtCharacters.h"
#include "RdtGameMode.h"
#include "RdtLereng.h"
#include "RdtPad.h"
#include "RdtPuffs.h"
#include "RdtScene.h"
#include "RdtSound.h"
#include "RdtStory.h"
#include "RumahDiTangan.h"

namespace
{
	FVector At(double X, double Y, double Z) { return ARdtLereng::At(FVector(X, Y, Z)); }

	FRdtShot Film(double Length, const FRdtMove& Camera, std::initializer_list<const TCHAR*> Lines = {})
	{
		FRdtShot Shot;
		Shot.Length = Length;
		Shot.Camera = Camera;
		Shot.Lines = Lines;
		return Shot;
	}
}

void FRdtStory::PrepareSlope(int32 Rest)
{
	ARdtLereng* Place = ARdtLereng::Build(Game.GetWorld());
	House.Lereng.bEasy = Game.IsAgain();
	House.Lereng.StartAt(Rest > 0 ? Rest : -1);
	House.LerengNow = FLerengInput();
	House.bAttic = House.bGutter = House.bSwapped = House.bOutside = House.bSeated = House.bShade = false;
	House.Tilt = FVector2D::ZeroVector;
	House.Water = FWaterSim();
	ADamarCharacter* Damar = House.Damar.Get();
	Damar->GetCharacterMovement()->StopMovementImmediately();
	Damar->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Damar->SetActorLocationAndRotation(ARdtLereng::At(Place->GetTop(House.Lereng.Rest)) + FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
	Damar->GetController()->SetControlRotation(FRotator(-17.0, 0.0, 0.0));
	if (!House.bCarried)
	{
		House.House->AttachToCarrier(Damar, true);
	}
	House.Kirana->SitOnRidge(true);
	if (House.Lereng.Rest >= 0)
	{
		Done.Append({TEXT("lihat longsor"), TEXT("celah lebar"), TEXT("kait pertama")});
	}
}

void FRdtStory::EnterSlope()
{
	ApplySky();
	SetMist(0.03);
	SlopeWait = 0.0;
}

void FRdtStory::TickSlope(float DeltaTime)
{
	if (Once(TEXT("lihat longsor")))
	{
		PlaySlope();
		return;
	}
	ELerengEvent Event;
	while (House.Lereng.Take(Event))
	{
		HearSlope(Event);
		if (Game.GetScene())
		{
			return;
		}
	}
	SlopeWait += DeltaTime;
	if (Lines.Num() > 0 || House.Lereng.Hanging >= 0.0 || House.Lereng.FrontX > 0.0)
	{
		return;
	}
	const FLerengSim& Sim = House.Lereng;
	// Obrolan panjang cuma di tempat yang diam.
	if (Sim.On == 3 && SlopeWait > 0.8 && Once(TEXT("celah lebar")))
	{
		Say({TEXT("D Yang ini nggak sampai kalau cuma lompat."), TEXT("K+Giliranku. Lompatnya pas talinya kutahan, ya!")});
	}
	else if (Sim.On == 11 && SlopeWait > 0.8 && Once(TEXT("sejak kapan retak")))
	{
		Say({TEXT("K?Waktu aku pergi, jalan ini udah retak belum?"), TEXT("D Udah. Tiap hujan nambah dikit."), TEXT("K~Kok nggak ada yang nambal?"), TEXT("D~Semua nunggu yang lain duluan.")});
	}
	else if (Sim.On == 17 && SlopeWait > 0.8 && Once(TEXT("berat siapa")))
	{
		Say({TEXT("K~Tanganku panas semua. Kamu berat banget, Dam."), TEXT("D Itu rumahnya."), TEXT("K+Rumahnya nggak makan bakwan tiga.")});
	}
	else if (Sim.On == 21 && SlopeWait > 0.8 && Once(TEXT("nggak dilepas")))
	{
		Say({TEXT("D~Kalau aku jatuh, lepasin aja talinya. Nanti kamu ikut ketarik."), TEXT("K!Nggak."), TEXT("D~Kirana."), TEXT("K Sekali aja cukup, aku ngelepas.")});
	}
	else if (Sim.On == FLerengSim::GetLast() && SlopeWait > 0.8 && Once(TEXT("dikit lagi")))
	{
		Say({TEXT("K+Itu gapuranya! Dikit lagi!"), TEXT("D?Kok lantainya geter?")});
	}
}

void FRdtStory::HearSlope(ELerengEvent Event)
{
	UWorld* World = Game.GetWorld();
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	FLerengSim& Sim = House.Lereng;
	const bool bFree = Lines.Num() == 0;
	const ARdtLereng* Place = ARdtLereng::Find(World);
	switch (Event)
	{
	case ELerengEvent::Throw:
		RdtAsset::Play(World, TEXT("wusss"), 0.4f, 1.15f);
		break;
	case ELerengEvent::Bite:
		RdtAsset::Vary(World, TEXT("bentur_kayu"), 3, 0.6f, 0.0f, 1.3f);
		RdtAsset::Play(World, TEXT("jepret"), 0.3f, 1.1f);
		RdtPad::Rumble(Kirana, 0.35f, 0.12f);
		if (Once(TEXT("kait pertama")))
		{
			Interrupt({TEXT("K+Nyangkut! Tinggal kutahan!")});
		}
		break;
	case ELerengEvent::Miss:
		RdtAsset::Vary(World, TEXT("bentur_logam"), 3, 0.3f, 0.0f, 1.4f);
		if (Sim.Misses == 2 && bFree && Once(TEXT("kait mental")))
		{
			Say({TEXT("K Yah, mental."), TEXT("D Santai. Jangan sambil merem.")});
		}
		break;
	case ELerengEvent::Snap:
		RdtAsset::Play(World, TEXT("akar_putus"), 0.8f, 1.0f);
		RdtPad::Rumble(Kirana, 0.5f, 0.2f);
		if (Place && Sim.Root >= 0)
		{
			ARdtPuffs::Dust(World, ARdtLereng::At(ARdtLereng::GetHook(Sim.Root)), FVector(20.0, 14.0, 10.0), 9, 9.0f, 110.0f);
		}
		if (Once(TEXT("akar kering")))
		{
			Interrupt({TEXT("K!Patah! Akarnya patah!"), TEXT("D Ada yang satunya lagi, tuh.")});
		}
		break;
	case ELerengEvent::Loose:
		RdtAsset::Vary(World, TEXT("derit_halus"), 3, 0.25f, 0.0f, 1.4f);
		break;
	case ELerengEvent::Crack:
		RdtAsset::Play(World, TEXT("akar_putus"), 0.45f, 0.7f);
		RdtPad::Rumble(Damar, 0.35f, 0.2f);
		if (Once(TEXT("bongkah retak")))
		{
			Interrupt({TEXT("D!Retak! Yang ini retak!"), TEXT("K!Ya jangan didiemin!")});
		}
		break;
	case ELerengEvent::Drop:
		RdtAsset::Play(World, TEXT("runtuh"), Sim.FrontX > 0.0 ? 0.35f : 0.5f, FMath::FRandRange(0.9f, 1.1f));
		break;
	case ELerengEvent::Rumble:
		RdtPad::Rumble(Damar, 0.25f, 0.5f);
		RdtPad::Rumble(Kirana, 0.25f, 0.5f);
		if (Once(TEXT("batu pertama")))
		{
			Interrupt({TEXT("K!Dam, batu! Dari kiri atas!"), TEXT("D!Kasih tahu kalau udah lewat!")});
		}
		break;
	case ELerengEvent::Stone:
		RdtAsset::Vary(World, TEXT("bentur_lunak"), 3, 0.7f, 0.0f, 0.6f);
		House.Quake = FMath::Max(House.Quake, 0.4);
		break;
	case ELerengEvent::Hit:
		RdtAsset::Vary(World, TEXT("bentur_lunak"), 3, 1.0f, 0.0f, 0.7f);
		House.Quake = FMath::Max(House.Quake, 0.8);
		Game.Harm(true, EHurt::Blow);
		break;
	case ELerengEvent::Hang:
		RdtAsset::Play(World, TEXT("kaget_damar"), 0.8f);
		RdtAsset::Play(World, TEXT("derit"), 0.5f, 1.2f);
		RdtPad::Rumble(Damar, 0.7f, 0.3f);
		RdtPad::Rumble(Kirana, 0.8f, 0.4f);
		if (Once(TEXT("bergantung")))
		{
			Interrupt({TEXT("D!Kakiku nggak napak!"), TEXT("K!Kutahan! Naik, cepetan, tanganku panas!")});
		}
		break;
	case ELerengEvent::Climb:
		RdtAsset::Play(World, TEXT("wusss"), 0.4f, 0.9f);
		if (Place)
		{
			Damar->ClimbTo(ARdtLereng::At(Place->GetTop(Sim.Ledge)));
		}
		if (Sim.Hangs == 2 && bFree && Once(TEXT("naik lagi")))
		{
			Say({TEXT("D Makasih."), TEXT("K~Jangan sering-sering.")});
		}
		break;
	case ELerengEvent::Swept:
		if (Damar->GetOut() == EOut::None)
		{
			Damar->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
			Damar->GoOut(EOut::Pit);
			CallOut(true);
		}
		break;
	case ELerengEvent::Yank:
		RdtAsset::Play(World, TEXT("jepret"), 0.9f, 0.6f);
		Game.Harm(false, EHurt::Thrown);
		break;
	case ELerengEvent::Front:
		RdtAsset::Play(World, TEXT("runtuh"), 0.9f, 0.6f);
		House.Quake = FMath::Max(House.Quake, 1.0);
		RdtPad::Rumble(Damar, 0.8f, 0.6f);
		RdtPad::Rumble(Kirana, 0.8f, 0.6f);
		if (Once(TEXT("semua turun")))
		{
			Interrupt({TEXT("K!Dam! Belakang kita turun semua!"), TEXT("D!Jangan lihat belakang! Kaitnya!")});
		}
		break;
	case ELerengEvent::Rest:
		SlopeWait = 0.0;
		RdtAsset::Play(World, TEXT("dapat"), 0.25f, 1.0f);
		Game.GetProgress()->NightRest = Sim.Rest;
		Game.GetProgress()->Store();
		break;
	case ELerengEvent::Done:
		PlaySlopeDone();
		break;
	default:
		break;
	}
}

void FRdtStory::PlaySlope()
{
	Hush();
	SceneSong = 0.4f;
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	UWorld* World = Game.GetWorld();
	TArray<FRdtShot> Shots;
	FRdtShot Wide = Film(6.5, {At(-260.0, -240.0, 330.0), At(-120.0, -250.0, 420.0), At(900.0, 60.0, -40.0), At(2300.0, 60.0, -60.0), 62.0f, 54.0f},
		{TEXT("K Tanahnya masih jalan, Dam. Pelan-pelan turun semua."), TEXT("D Yang itu kelihatannya diam. Aku lompat-lompat aja."), TEXT("K?Sambil bawa rumah?")});
	Wide.FadeIn = 0.8f;
	Wide.Begin = [Damar, World]
	{
		FRdtScene::Place(Damar, At(-190.0, 0.0, 0.0), 0.0);
		RdtAsset::Play(World, TEXT("runtuh"), 0.4f, 0.7f);
	};
	Wide.Act = [Damar, Kirana](double) { Kirana->SitOnRidge(true); FRdtScene::Walk(Damar, At(-90.0, 0.0, 0.0), 0.3); };
	Shots.Add(MoveTemp(Wide));
	const auto Head = [this](double X, double Y, double Z) { return House.House->GetActorLocation() + FVector(X, Y, Z); };
	FRdtShot Roof = Film(8.5, {At(120.0, -60.0, 222.0), At(100.0, -48.0, 216.0), At(-90.0, 0.0, 212.0), At(-90.0, 0.0, 212.0), 24.0f, 19.0f},
		{TEXT("K+Aku di bubungan aja. Gagang payung Kakek ada kaitnya."), TEXT("D?Buat apa?"), TEXT("K Kulempar ke akar. Kalau kejauhan, kamu kutarik."), TEXT("D~Kamu kan segede jempol."), TEXT("K+Talinya kulilit di cerobong. Yang nahan rumahnya, bukan aku.")});
	Roof.Begin = [Damar] { FRdtScene::Place(Damar, At(-90.0, 0.0, 0.0), 0.0); };
	Roof.Act = [Kirana](double) { Kirana->SitOnRidge(true); };
	Shots.Add(MoveTemp(Roof));
	Game.PlayScene(TEXT("tepi longsor"), MoveTemp(Shots), [this, Damar, Kirana]
	{
		SceneSong = 0.0f;
		Kirana->SitOnRidge(true);
		FRdtScene::Place(Damar, At(-90.0, 0.0, 0.0), 0.0);
		Damar->GetController()->SetControlRotation(FRotator(-17.0, 0.0, 0.0));
	});
}

void FRdtStory::PlaySlopeDone()
{
	Hush();
	SceneSong = 0.5f;
	ADamarCharacter* Damar = House.Damar.Get();
	AKiranaCharacter* Kirana = House.Kirana.Get();
	UWorld* World = Game.GetWorld();
	const double End = FLerengSim::GetEnd();
	TArray<FRdtShot> Shots;
	FRdtShot Back = Film(6.0, {At(End + 330.0, -210.0, 300.0), At(End + 390.0, -230.0, 340.0), At(End - 700.0, 40.0, -80.0), At(End - 900.0, 40.0, -90.0), 60.0f, 56.0f},
		{TEXT("K!Lihat, lihat! Turun semua!"), TEXT("D~Jalannya hilang."), TEXT("K?Bang Togar gimana?"), TEXT("D Udah mundur dari tadi. Klaksonnya kedengeran.")});
	Back.Begin = [this, Damar, World, End]
	{
		FRdtScene::Place(Damar, At(End + 150.0, 40.0, 0.0), 150.0);
		if (ARdtLereng* Place = ARdtLereng::Find(World))
		{
			Place->Collapse();
		}
		RdtAsset::Play(World, TEXT("runtuh"), 1.0f, 0.55f);
		House.Quake = 1.2;
	};
	Back.Act = [Kirana](double) { Kirana->SitOnRidge(true); };
	Shots.Add(MoveTemp(Back));
	FRdtShot Two = Film(6.5, {At(End + 330.0, -60.0, 200.0), At(End + 300.0, -40.0, 194.0), At(End + 150.0, 40.0, 192.0), At(End + 150.0, 40.0, 190.0), 40.0f, 34.0f},
		{TEXT("D Berarti nggak ada yang bisa balik."), TEXT("K~Emang kita mau pulang, kan."), TEXT("D?Talinya udah boleh dilepas."), TEXT("K+Bentar lagi.")});
	Two.Begin = [Damar, World, End]
	{
		FRdtScene::Place(Damar, At(End + 150.0, 40.0, 0.0), -30.0);
		RdtAsset::Play(World, TEXT("klakson"), 0.12f, 0.95f);
	};
	Two.Act = [Kirana](double) { Kirana->SitOnRidge(true); };
	Two.FadeOut = 0.5f;
	Shots.Add(MoveTemp(Two));
	Game.PlayScene(TEXT("seberang"), MoveTemp(Shots), [this, Damar, Kirana, World]
	{
		SceneSong = 0.0f;
		Damar->Watch.Reset();
		Kirana->SitOnRidge(false);
		FRdtScene::Place(Kirana, UHouseStateSubsystem::InteriorOrigin + FVector(-60.0, 60.0, 0.0), 40.0);
		Kirana->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		if (ARdtLereng* Place = ARdtLereng::Find(World))
		{
			Place->Leave();
		}
		TakeTrail(ETrail::Home, EStoryBeat::Sup, [this]
		{
			Blink(0.6);
			PlayDawn();
		});
	});
}

FString FRdtStory::GetSlopeObjective(bool bDamar) const
{
	return bDamar ? TEXT("Seberangi longsoran sampai ke gapura") : TEXT("Tarik Damar lewat celah yang terlalu lebar");
}

TPair<FString, FString> FRdtStory::GetSlopeHow(bool bDamar) const
{
	using FHow = TPair<FString, FString>;
	const FLerengSim& Sim = House.Lereng;
	if (bDamar)
	{
		return Sim.Hanging >= 0.0 ? FHow(TEXT("{Enter}"), TEXT("tekan terus sampai naik")) : FHow(TEXT("{Enter}"), TEXT("lompat dari bongkah ke bongkah"));
	}
	return Sim.Hook == EHook::Bitten ? FHow(TEXT("{Shift}"), TEXT("tahan talinya waktu Damar lompat")) : FHow(TEXT("{E}"), TEXT("lepas kaitnya waktu ayunannya ke depan"));
}

TOptional<FVector> FRdtStory::GetSlopeGoal(bool bDamar) const
{
	return bDamar && House.Lereng.On < 0 && House.Lereng.Rest < 0 ? TOptional<FVector>(At(FLerengSim::GetSlabs()[0].GetMid(), 0.0, 60.0)) : TOptional<FVector>();
}

TPair<const TCHAR*, const TCHAR*> FRdtStory::GetSlopeHint() const
{
	if (FLerengSim::IsWide(House.Lereng.Rest) && House.Lereng.On == House.Lereng.Rest)
	{
		return {TEXT("J Lompat sendirian nggak sampai. Tunggu talinya kencang."), TEXT("J Kir, kaitnya dulu. Baru Damar lompat, baru kamu tahan. Eh, tahan dulu, baru lompat.")};
	}
	return {TEXT("J Tanah yang baru turun nggak suka diinjak lama-lama."), TEXT("J Yang satu lihat kakinya, yang satu lihat ke atas.")};
}
