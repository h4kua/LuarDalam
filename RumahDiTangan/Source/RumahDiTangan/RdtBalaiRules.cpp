// Isi aturan balai. Penjelasannya di RdtBalaiRules.h.
#include "RdtBalaiRules.h"

void FBalaiSim::Start(int32 AtRound)
{
	const bool bKeep = bEasy;
	*this = FBalaiSim();
	bEasy = bKeep;
	Round = FMath::Clamp(AtRound, 0, Rounds - 1);
	// Rombongan pertama satu anak, untuk belajar. Sesudahnya tiga, dan jalannya tidak sama cepat.
	const TArray<double> Paces = Round == 0 ? TArray<double>{66.0} : Round == 1 ? TArray<double>{74.0, 58.0, 46.0} : TArray<double>{80.0, 60.0, 50.0};
	for (int32 Index = 0; Index < Paces.Num(); ++Index)
	{
		FBalaiKid Kid;
		Kid.X = -70.0 - 48.0 * Index;
		Kid.Pace = Paces[Index];
		Kids.Add(Kid);
	}
}

int32 FBalaiSim::GetInside() const
{
	int32 Count = 0;
	for (const FBalaiKid& Kid : Kids)
	{
		Count += !Kid.bOut && Kid.X > 0.0;
	}
	return Count;
}

int32 FBalaiSim::GetLeft() const
{
	int32 Count = 0;
	for (const FBalaiKid& Kid : Kids)
	{
		Count += !Kid.bOut;
	}
	return Count;
}

int32 FBalaiSim::GetLast() const
{
	int32 Last = INDEX_NONE;
	for (int32 Index = 0; Index < Kids.Num(); ++Index)
	{
		if (!Kids[Index].bOut && (Last == INDEX_NONE || Kids[Index].X < Kids[Last].X))
		{
			Last = Index;
		}
	}
	return Last;
}

bool FBalaiSim::Take(EBalaiEvent& Event)
{
	if (Events.Num() == 0)
	{
		return false;
	}
	Event = Events[0];
	Events.RemoveAt(0);
	return true;
}

void FBalaiSim::Advance(double Dt, const FBalaiInput& Now)
{
	if (bDone)
	{
		return;
	}
	Time += Dt;
	const FVector2D Push(FMath::Clamp(Now.Shadow.X, -1.0, 1.0), FMath::Clamp(Now.Shadow.Y, -1.0, 1.0));
	// Makin besar bayangannya, makin jauh geserannya untuk langkah yang sama.
	ShadowSpeed += (Push.X * FMath::Lerp(150.0, 260.0, Size) - ShadowSpeed) * FMath::Min(1.0, Dt * 7.0);
	Shadow = FMath::Clamp(Shadow + ShadowSpeed * Dt, Left, Right);
	Size = FMath::Clamp(Size + Push.Y * 0.55 * Dt, 0.0, 1.0);

	Near = Size > Hot ? Near + Dt : FMath::Max(0.0, Near - 2.0 * Dt);
	Recoil = FMath::Max(0.0, Recoil - Dt);
	// Rombongan pertama untuk belajar: lampunya cuma mengagetkan dan tiangnya cuma lepas dari tangan.
	const bool bLearning = Round == 0;
	if (Near > HotLong * (bEasy ? 2.0 : 1.0))
	{
		Near = 0.0;
		Recoil = 0.6;
		if (!bLearning)
		{
			Events.Add(EBalaiEvent::Burnt);
		}
	}
	if (Recoil > 0.0)
	{
		Size = FMath::Max(0.2, Size - 1.5 * Dt);
	}

	const int32 Held = bSpent || Now.Pole >= Poles ? -1 : Now.Pole;
	Holding = Held;
	if (Held >= 0)
	{
		const double Wind = 0.55 * FMath::Sin(Time * 1.1 + 2.0 * Held) + 0.35 * FMath::Sin(Time * 0.53 + 1.3);
		SwaySpeed += (1.8 * Sway + (bLearning || bEasy ? 0.9 : 1.35) * Wind + (bEasy ? 2.3 : 3.2) * FMath::Clamp(Now.Steady, -1.0, 1.0) - 1.8 * SwaySpeed) * Dt;
		Sway += SwaySpeed * Dt;
		if (FMath::Abs(Sway) > 1.0)
		{
			Sway = 0.0;
			SwaySpeed = 0.0;
			Arm = 0.0;
			bSpent = true;
			++Drops;
			Events.Add(bLearning ? EBalaiEvent::Tired : EBalaiEvent::Topple);
		}
	}
	else
	{
		Sway -= Sway * FMath::Min(1.0, 4.0 * Dt);
		SwaySpeed = 0.0;
	}
	Arm = FMath::Clamp(Arm + (Held >= 0 ? -Dt / ArmLong * (0.75 + 2.0 * Sway * Sway) : Dt / RestLong), 0.0, 1.0);
	if (Arm <= 0.0 && !bSpent)
	{
		bSpent = true;
		++Drops;
		Events.Add(EBalaiEvent::Tired);
	}
	bSpent = bSpent && Arm < ArmBack;
	for (int32 Pole = 0; Pole < Poles; ++Pole)
	{
		Lift[Pole] = FMath::Clamp(Lift[Pole] + (Pole == Held ? Rise : -Sag) * Dt, 0.0, 1.0);
	}

	if (Cat >= 0.0)
	{
		Cat += Dt;
		if (Cat >= CatLong)
		{
			Cat = -1.0;
			Events.Add(EBalaiEvent::CatGone);
		}
	}

	for (FBalaiKid& Kid : Kids)
	{
		if (Kid.bOut)
		{
			continue;
		}
		const int32 Here = BayAt(Kid.X);
		const bool bPressed = Here >= 0 && Lift[Here] < Shut;
		if (bPressed && !Kid.bDucks)
		{
			++Ducks;
			Events.Add(EBalaiEvent::Duck);
		}
		Kid.bDucks = Here >= 0 && (bPressed || (Kid.bDucks && Lift[Here] < Open));
		const double Gap = Shadow - Kid.X;
		const bool bFrightened = Size > Huge && FMath::Abs(Gap) < Sees && Cat < 0.0;
		if (bFrightened && !Kid.bScared)
		{
			++Scares;
			Events.Add(EBalaiEvent::Scared);
		}
		Kid.bScared = bFrightened;
		Kid.bLost = Kid.bLost && !(IsSeen() && FMath::Abs(Gap) < Calls && Cat < 0.0);
		const bool bWas = Kid.bFollows;
		Kid.bFollows = !bFrightened && !Kid.bLost && Cat < 0.0 && IsSeen() && FMath::Abs(Gap) < Sees;
		if (Kid.bFollows && !bWas)
		{
			Events.Add(EBalaiEvent::Follow);
		}
		double Want = 0.0;
		if (!Kid.bDucks)
		{
			Want = bFrightened ? -90.0 : Kid.bFollows && FMath::Abs(Gap) > Beside ? FMath::Sign(Gap) * Kid.Pace : 0.0;
		}
		Kid.V += (Want - Kid.V) * FMath::Min(1.0, Dt * 6.0);
		double Next = FMath::Max(Left + 20.0, Kid.X + Kid.V * Dt);
		// Tidak masuk ke bagian yang terpalnya masih rendah.
		const int32 There = BayAt(Next);
		if (There >= 0 && There != Here && Lift[There] < Open)
		{
			Next = Kid.X;
			Kid.V = 0.0;
		}
		Kid.X = Next;
		if (Kid.X >= Long)
		{
			Kid.bOut = true;
			Events.Add(EBalaiEvent::Out);
		}
	}

	if (Round == Rounds - 1 && !bCatCame)
	{
		for (const FBalaiKid& Kid : Kids)
		{
			if (!Kid.bOut && Kid.X > CatAt)
			{
				bCatCame = true;
				Cat = 0.0;
				Events.Add(EBalaiEvent::Cat);
				break;
			}
		}
		if (bCatCame)
		{
			for (FBalaiKid& Kid : Kids)
			{
				Kid.bLost = !Kid.bOut;
			}
		}
	}

	if (GetLeft() == 0)
	{
		if (Round + 1 >= Rounds)
		{
			bDone = true;
			Events.Add(EBalaiEvent::Done);
			return;
		}
		const TArray<EBalaiEvent> Kept = Events;
		const int32 Seen[] = {Scares, Ducks, Drops};
		const double Where = Shadow, Big = Size, Total = Time;
		Start(Round + 1);
		Events = Kept;
		Events.Add(EBalaiEvent::Round);
		Scares = Seen[0];
		Ducks = Seen[1];
		Drops = Seen[2];
		Shadow = Where;
		Size = Big;
		Time = Total;
	}
}

FBalaiInput FBalaiSim::GetWish() const
{
	FBalaiInput Wish;
	Wish.Shadow.Y = FMath::Clamp((0.54 - Size) * 8.0, -1.0, 1.0);
	const int32 Last = GetLast();
	if (Last == INDEX_NONE)
	{
		return Wish;
	}
	// Tuntun rombongannya dari yang paling belakang, satu bagian demi satu bagian.
	double Front = Kids[Last].X;
	int32 Lost = INDEX_NONE;
	for (int32 Index = 0; Index < Kids.Num(); ++Index)
	{
		if (!Kids[Index].bOut)
		{
			Front = FMath::Max(Front, Kids[Index].X);
			Lost = Kids[Index].bLost ? Index : Lost;
		}
	}
	const double Rear = Kids[Last].X;
	const int32 RearBay = BayAt(Rear);
	const double Goal = Lost != INDEX_NONE ? Kids[Lost].X : FMath::Min(Rear + 200.0, Front + 60.0 < Rear + 150.0 ? Rear + 150.0 : Rear + 130.0);
	Wish.Shadow.X = FMath::Clamp((Goal - Shadow) / 40.0, -1.0, 1.0);
	// Yang di bawah terpal lebih dulu. Kalau semuanya di tempat aman, buka bagian berikutnya.
	int32 Need = -1;
	for (const FBalaiKid& Kid : Kids)
	{
		const int32 Under = Kid.bOut ? -1 : BayAt(Kid.X);
		if (Under >= 0 && (Need < 0 || Lift[Under] < Lift[Need]))
		{
			Need = Under;
		}
	}
	const int32 Next = BayAt(Rear + 60.0);
	const bool bThere = Next >= 0 && Holding == Next;
	if (Need < 0 || (Next >= 0 && Lift[Need] > (bThere ? 0.44 : 0.95) && (bThere || Lift[Next] < 0.8)))
	{
		Need = Next >= 0 ? Next : Need;
	}
	const double Off = 2.5 * Sway + 1.5 * SwaySpeed;
	Wish.Steady = FMath::Abs(Off) > 0.22 ? FMath::Clamp(-2.0 * Off, -1.0, 1.0) : 0.0;
	Wish.Pole = Cat >= 0.0 && RearBay < 0 ? -1 : bSpent ? -1 : Need;
	return Wish;
}
