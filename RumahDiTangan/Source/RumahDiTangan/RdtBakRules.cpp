#include "RdtBakRules.h"

double FBakSim::GetPour() const
{
	if (!bLoaded || Chamber < 0 || Chamber >= Chambers || Sunk >= 0.0)
	{
		return 0.0;
	}
	return Open[Chamber + 1] * FMath::Clamp((1.0 - Fill[Chamber]) * 4.0, 0.0, 1.0);
}

double FBakSim::GetPourSide() const
{
	// Bak pertama hampir rata. Di bak kedua daun pintunya melenceng, jadi jatuhnya pindah sisi di tengah jalan. Di bak terakhir pintunya bergoyang di tangan Damar.
	switch (Chamber)
	{
	case 0:
		return 0.62;
	case 1:
		return Fill[1] < 0.5 ? -0.95 : 0.95;
	case 2:
		return FMath::Sin(Time * 1.15) > 0.0 ? 0.95 : -0.95;
	default:
		return 0.0;
	}
}

bool FBakSim::CanPass(int32 Gate) const
{
	return Open[Gate] > 0.85 && GetLevel(Gate - 1) > Low(Gate) - 6.0;
}

void FBakSim::StartAt(int32 Which)
{
	*this = FBakSim();
	Chamber = FMath::Clamp(Which, -1, Chambers);
	bLoaded = Chamber >= 0;
	if (Chamber < 0)
	{
		return;
	}
	X = GateX(Chamber) + Raft + 40.0;
	for (int32 Index = 0; Index < Gates; ++Index)
	{
		// Pintu yang barusan dilewati masih terbuka, kecuali yang giginya ompong.
		const bool bUp = Index == Chamber && !IsWorn(Index);
		Open[Index] = bUp ? 1.0 : 0.0;
		bRises[Index] = !bUp;
	}
	for (int32 Index = 0; Index < Chambers; ++Index)
	{
		Fill[Index] = Index < Chamber ? 1.0 : 0.0;
	}
}

void FBakSim::Bump(EBakEvent Why)
{
	V = 0.0;
	if (SinceBump > 1.6)
	{
		++Bumps;
		Events.Add(Why);
	}
	SinceBump = 0.0;
}

bool FBakSim::Take(EBakEvent& Event)
{
	if (Events.Num() == 0)
	{
		return false;
	}
	Event = Events[0];
	Events.RemoveAt(0);
	return true;
}

void FBakSim::Advance(double Dt, const FBakInput& Now)
{
	Time += Dt;
	for (double* One : {&SinceScoop, &SinceTug, &SinceBump, &SinceRush, &SinceSlop})
	{
		*One += Dt;
	}
	if (bDone)
	{
		return;
	}
	if (Sunk >= 0.0)
	{
		// Baknya dikosongkan, airnya keluar dari rumah, lalu baknya diulang.
		Sunk += Dt;
		Roll = FMath::Lerp(Roll, 0.0, FMath::Min(1.0, Dt * 3.0));
		Ship = FMath::Max(0.0, Ship - Dt * 0.42);
		if (Chamber >= 0 && Chamber < Chambers)
		{
			Open[Chamber + 1] = FMath::Max(0.0, Open[Chamber + 1] - Dt * 1.4);
			bRises[Chamber + 1] = true;
			Fill[Chamber] = FMath::Max(0.0, Fill[Chamber] - Dt * 0.5);
		}
		if (Sunk > 2.6)
		{
			Sunk = -1.0;
			Ship = V = 0.0;
			bWasLevel = false;
		}
		return;
	}

	if (Now.Gate != Latch)
	{
		Latch = -1;
	}
	for (int32 Index = 0; Index < Gates; ++Index)
	{
		const double Before = Open[Index];
		if (Now.Gate == Index && Latch != Index)
		{
			if (IsWorn(Index))
			{
				bRises[Index] = true;
			}
			Open[Index] = FMath::Clamp(Before + (bRises[Index] ? 1.0 : -1.0) * Dt / CrankLong, 0.0, 1.0);
			if (Open[Index] != Before && (Open[Index] == 0.0 || Open[Index] == 1.0))
			{
				Events.Add(bRises[Index] ? EBakEvent::Opened : EBakEvent::Shut);
				bRises[Index] = IsWorn(Index) || !bRises[Index];
				Latch = IsWorn(Index) ? -1 : Index;
				bTopped |= IsWorn(Index);
			}
		}
		else if (IsWorn(Index) && Before > 0.0)
		{
			// Rakit yang sedang lewat menahan daun pintunya.
			if (FMath::Abs(X - GateX(Index)) > Raft + 6.0)
			{
				Open[Index] = FMath::Max(0.0, Before - Dt * 0.55);
				if (!bLine && Before >= 0.3 && Open[Index] < 0.3)
				{
					bLine = true;
					Events.Add(EBakEvent::Slip);
				}
			}
		}
	}

	// Air mengisi dari atas, dan lari ke bawah kalau pintu belakangnya terbuka.
	for (int32 Index = 0; Index < Chambers; ++Index)
	{
		const double Most = Index + 1 < Chambers ? 1.0 : 1.0, In = Open[Index + 1] * Most, Out = Open[Index] * (Index > 0 && Fill[Index - 1] > 0.98 && Fill[Index] <= 0.02 ? 0.0 : 1.0);
		const double Goal = In > 0.02 ? (Out > 0.05 ? FMath::Min(0.12, In * 0.12) : 1.0) : Out > 0.05 ? 0.0 : Fill[Index];
		const double Rate = (Goal > Fill[Index] ? In : Out * 1.6) / FillLong;
		Fill[Index] = FMath::FInterpConstantTo(Fill[Index], Goal, Dt, Rate);
		if (Index == Chamber && In > 0.6 && Out > 0.3 && SinceRush > 9.0)
		{
			SinceRush = 0.0;
			Events.Add(EBakEvent::Rush);
		}
	}
	if (!bLoaded)
	{
		return;
	}

	const bool bInBak = Chamber >= 0 && Chamber < Chambers;
	const bool bLevel = bInBak && Fill[Chamber] > 0.96;
	if (bLevel && !bWasLevel)
	{
		Events.Add(EBakEvent::Level);
	}
	bWasLevel = bLevel;

	// Oleng: airnya jatuh ke satu sisi, Kirana jadi penyeimbangnya, dan air di lantai memperparah yang sudah miring.
	const double Pour = GetPour();
	const double Lean = Pour * GetPourSide() - 0.0 + 0.62 * FMath::Clamp(Now.Weight, -1.0, 1.0) + 0.35 * Ship * Roll;
	Roll += (FMath::Clamp(Lean, -1.0, 1.0) - Roll) * FMath::Min(1.0, Dt * 2.2);
	double In = 0.024 * Pour;
	if (const double Over = FMath::Abs(Roll) - Tippy; Over > 0.0 && (Pour > 0.05 || Ship > 0.1))
	{
		In += 0.34 * Over;
		if (Over > 0.12 && SinceSlop > 2.5)
		{
			SinceSlop = 0.0;
			Events.Add(EBakEvent::Slop);
		}
	}
	if (Now.bHatch && CanHatch())
	{
		In += 0.17;
	}
	if (Chamber == Chambers && Ship > Deep)
	{
		// Ambang jendelanya sudah di bawah permukaan: airnya masuk terus, jadi lewat kolongnya harus cepat.
		In += Brim;
	}
	Ship = FMath::Clamp(Ship + In * Dt, 0.0, 1.0);
	if (Now.bScoop && SinceScoop > ScoopWait && CanScoop(Now.Weight))
	{
		SinceScoop = 0.0;
		++Scoops;
		Ship = FMath::Max(0.0, Ship - Scoop);
		Events.Add(EBakEvent::Scoop);
	}
	if (Ship >= 1.0)
	{
		++Sinks;
		Sunk = 0.0;
		V = 0.0;
		Events.Add(EBakEvent::Sink);
		if (!bInBak)
		{
			X = Chamber < 0 ? 330.0 : GateX(Chambers) + Raft + 40.0;
			bUnder = false;
		}
		return;
	}

	// Tali yang kencang menarik rakitnya. Makin banyak airnya, makin berat.
	double Push = 0.0;
	if (Now.bTow)
	{
		const double Off = Now.Hand - X, Taut = FMath::Max(0.0, FMath::Abs(Off) - 90.0);
		Push = FMath::Sign(Off) * FMath::Min(Taut * 5.0, 520.0);
	}
	if (Now.bTug && CanTug() && SinceTug > 0.26)
	{
		SinceTug = 0.0;
		V += 62.0;
		Events.Add(EBakEvent::Tug);
	}
	Push /= 1.0 + 1.3 * Ship;
	if (Chamber == Chambers)
	{
		// Arus saluran atas mendorong balik ke pintu yang sudah menutup sendiri.
		Push -= 75.0;
	}
	else if (bInBak)
	{
		Push -= 60.0 * Pour * FMath::Clamp((X - GateX(Chamber)) / Long, 0.0, 1.0);
	}
	V = FMath::Clamp((V + Push * Dt) * FMath::Exp(-Dt * 2.4), -120.0, 150.0);
	const double Before = X;
	X += V * Dt;

	const double Back = Chamber < 0 ? 200.0 : GateX(Chamber) + Raft;
	if (X < Back)
	{
		X = Back;
		V = FMath::Max(0.0, V);
	}
	if (Chamber < Chambers)
	{
		const double Front = GateX(Chamber + 1);
		if (X > Front - Raft && !(Before > Front - Raft && CanPass(Chamber + 1)))
		{
			if (!CanPass(Chamber + 1) || Ship > Heavy)
			{
				X = FMath::Min(X, FMath::Max(Before, Front - Raft));
				if (V > 12.0)
				{
					Bump(CanPass(Chamber + 1) ? EBakEvent::Aground : EBakEvent::Bump);
				}
			}
		}
		if (X > Front + Raft)
		{
			++Chamber;
			bWasLevel = false;
			Events.Add(EBakEvent::Passed);
		}
		return;
	}
	const double Nose = Bridge - BridgeHalf - Raft;
	if (!bUnder && X > Nose)
	{
		if (Ship < Deep)
		{
			X = Nose;
			if (V > 12.0)
			{
				Bump(EBakEvent::Roof);
			}
		}
		else
		{
			bUnder = true;
			Events.Add(EBakEvent::Under);
		}
	}
	if (bUnder && X < Nose - 4.0)
	{
		// Terseret arus sampai keluar lagi: harus dimuat ulang.
		bUnder = false;
	}
	if (bUnder && X > Nose + 6.0 && X < Freed && X > Before && Ship < Deep - 0.12)
	{
		// Terlalu cepat ditimba: atapnya terjepit, tetapi tidak dilempar mundur.
		X = Before;
		if (V > 12.0)
		{
			Bump(EBakEvent::Roof);
		}
	}
	if (X > Sill - Raft && Before <= Sill - Raft && Ship > Heavy)
	{
		X = Sill - Raft;
		if (V > 12.0)
		{
			Bump(EBakEvent::Aground);
		}
	}
	if (X > End)
	{
		X = End;
		bDone = true;
		Events.Add(EBakEvent::Done);
	}
}

FBakInput FBakSim::GetWish() const
{
	FBakInput Wish;
	if (!bLoaded || bDone || Sunk >= 0.0)
	{
		return Wish;
	}
	const bool bInBak = Chamber >= 0 && Chamber < Chambers;
	const double Pour = GetPour();
	// Damar: tutup belakang, buka depan, lalu tarik.
	if (bInBak && Open[Chamber] > 0.0)
	{
		Wish.Gate = Chamber;
	}
	else if (bInBak && (Open[Chamber + 1] < 1.0 || IsWorn(Chamber + 1)))
	{
		Wish.Gate = Chamber + 1;
		// Dilepas sekali dulu, baru ketahuan pintunya merosot.
		if (IsWorn(Wish.Gate) && !bLine && bTopped)
		{
			Wish.Gate = -1;
		}
	}
	else
	{
		Wish.bTow = Chamber < 0 || Chamber == Chambers || CanPass(Chamber + 1);
		Wish.Hand = X + Rope;
	}
	// Kirana: lawan sisi jatuhnya, lalu menimba begitu alirannya tenang.
	const double Want = Chamber == Chambers && X < Freed ? 1.0 : 0.12;
	if (Pour > 0.35)
	{
		Wish.Weight = -GetPourSide();
	}
	else if (Ship > Want)
	{
		Wish.Weight = Roll < -0.05 ? -0.75 : 0.75;
		Wish.bScoop = true;
	}
	else if (CanTug() && CanPass(Chambers))
	{
		Wish.bTug = true;
	}
	if (CanHatch())
	{
		Wish.bHatch = Ship < Deep + 0.1;
		Wish.Weight = 0.0;
	}
	return Wish;
}
