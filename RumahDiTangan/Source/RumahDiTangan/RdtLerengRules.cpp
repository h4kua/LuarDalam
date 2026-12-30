#include "RdtLerengRules.h"

namespace
{
	struct FPiece { double Gap, Long; ESlab Kind; double Y, Z; };
	constexpr ESlab F = ESlab::Firm, S = ESlab::Slides, C = ESlab::Crumbles, R = ESlab::Rolls;
	/** Celah biasa 150 sampai 190, celah lebar 330 sampai 345: lompatan biasa sampai 290 kalau bibir kakinya ikut dihitung. Yang menyimpang ke samping celahnya lebih pendek. */
	const FPiece Pieces[] = {
		// Belajar: merosot pelan, lalu satu celah lebar dari tempat diam.
		{150, 200, S, 0, 0}, {155, 190, S, -35, 10}, {160, 190, S, 20, -5}, {150, 240, F, 0, 15},
		{330, 200, F, 0, 0},
		// Berkembang: retak, akar kering, dan celah lebar dari bongkah yang merosot.
		{155, 175, C, -40, 10}, {165, 170, C, 30, 0}, {170, 190, S, 0, -10}, {160, 205, F, -20, 10},
		{335, 180, C, 0, 0}, {160, 170, C, 45, 15}, {165, 220, F, 0, 0},
		{170, 200, S, -30, 10}, {335, 230, F, 0, 5},
		// Kejutan: batu dari atas dan batang yang berputar.
		{160, 190, S, 25, 0}, {165, 305, R, 0, 5}, {165, 180, C, -30, 10}, {165, 200, F, 0, 0},
		{340, 190, S, 0, -5}, {165, 180, C, 35, 5}, {170, 315, R, 0, 0}, {165, 230, F, -20, 10},
		{170, 180, C, 20, 0}, {165, 190, S, -30, 5}, {340, 250, F, 0, 0},
		// Penutup: tidak ada tempat berhenti.
		{155, 185, C, -25, 0}, {165, 180, S, 25, -10}, {170, 180, C, 0, -20}, {335, 180, S, 0, -10},
		{165, 180, C, -30, 0}, {170, 180, S, 20, 5}, {170, 190, C, 0, 0}};
	constexpr double LastGap = 345.0;
	constexpr int32 LastRest = 24;

	double Width(int32 Next)
	{
		const TArray<FSlab>& Slabs = FLerengSim::GetSlabs();
		const double From = Next > 0 ? Slabs[Next - 1].To : 0.0;
		return (Slabs.IsValidIndex(Next) ? Slabs[Next].From : FLerengSim::GetEnd()) - From;
	}
}

const TArray<FSlab>& FLerengSim::GetSlabs()
{
	static const TArray<FSlab> Made = []
	{
		TArray<FSlab> Out;
		double X = 0.0;
		for (const FPiece& One : Pieces)
		{
			Out.Add({X + One.Gap, X + One.Gap + One.Long, One.Y, One.Z, One.Kind});
			X += One.Gap + One.Long;
		}
		return Out;
	}();
	return Made;
}

double FLerengSim::GetEnd() { return GetSlabs().Last().To + LastGap; }
int32 FLerengSim::GetLast() { return LastRest; }

const TArray<FRoot>& FLerengSim::GetRoots()
{
	static const TArray<FRoot> Made = []
	{
		TArray<FRoot> Out;
		const TArray<FSlab>& Slabs = GetSlabs();
		int32 Wide = 0;
		for (int32 Next = 1; Next <= Slabs.Num(); ++Next)
		{
			const double From = Slabs[Next - 1].To, To = Slabs.IsValidIndex(Next) ? Slabs[Next].From : GetEnd();
			if (To - From > Plain)
			{
				// Yang pertama cuma satu dan masih hidup. Sesudah itu selalu ada sepasang, salah satunya kering.
				const int32 Good = Wide % 2 ? 1 : -1;
				Out.Add({To + 40.0, Good, false});
				if (Wide > 0)
				{
					Out.Add({To + 40.0, -Good, true});
				}
				++Wide;
			}
			else if (Next % 3 == 2 && !IsWide(Next) && !IsWide(Next + 1) && !IsWide(Next + 2))
			{
				// Di antaranya akar kecil, buat berjaga kalau bongkahnya lepas. Tidak dekat celah lebar, supaya kaitnya tidak salah sangkut.
				Out.Add({To + 60.0, Next % 2 ? -1 : 1, false});
			}
		}
		return Out;
	}();
	return Made;
}

const TArray<int32>& FLerengSim::GetStones()
{
	// Selalu sesudah bongkah diam, jadi ada tempat menunggu batunya lewat.
	static const TArray<int32> Made = {14, 18, 22, 25};
	return Made;
}

bool FLerengSim::IsWide(int32 Slab) { return Slab < GetSlabs().Num() && Width(Slab + 1) > Plain; }

void FLerengSim::StartAt(int32 Slab)
{
	const bool bKeep = bEasy;
	*this = FLerengSim();
	bEasy = bKeep;
	Rest = FMath::Clamp(Slab, -1, GetSlabs().Num() - 1);
	while (Rest >= 0 && GetSlabs()[Rest].Kind != ESlab::Firm)
	{
		--Rest;
	}
}

int32 FLerengSim::FindRoot(double X, int32 Aim) const
{
	int32 Best = -1;
	const TArray<FRoot>& Roots = GetRoots();
	for (int32 Index = 0; Index < Roots.Num(); ++Index)
	{
		const double Off = Roots[Index].X - X;
		if (Off < 60.0 || Off > Reach || (Best >= 0 && Roots[Index].X > Roots[Best].X + 1.0))
		{
			continue;
		}
		// Kalau cuma ada satu, arahnya tidak penting.
		if (Best < 0 || Roots[Index].Side == Aim)
		{
			Best = Index;
		}
	}
	return Best;
}

TOptional<double> FLerengSim::GetTop(int32 Slab) const
{
	return Moves[Slab].Gone >= 0.0 ? TOptional<double>() : TOptional<double>(GetSlabs()[Slab].Z + Moves[Slab].Sink);
}

bool FLerengSim::Take(ELerengEvent& Event)
{
	if (Events.IsEmpty())
	{
		return false;
	}
	Event = Events[0];
	Events.RemoveAt(0);
	return true;
}

int32 FLerengSim::FindLedge() const
{
	// Yang terdekat dan masih utuh. Kalau tidak ada, balik ke bongkah diam terakhir.
	const TArray<FSlab>& Slabs = GetSlabs();
	int32 Best = Rest;
	double Near = 460.0;
	for (int32 Index = FMath::Max(0, Rest); Index < Slabs.Num(); ++Index)
	{
		const double Off = FMath::Max3(0.0, Slabs[Index].From - HangX, HangX - Slabs[Index].To);
		const bool bWhole = Moves[Index].Gone < 0.0 && Moves[Index].Load <= 0.0 && Moves[Index].Sink > -60.0;
		if (bWhole && Off < Near && Slabs[Index].To > FrontX + 200.0)
		{
			Best = Index;
			Near = Off;
		}
	}
	return Best;
}

void FLerengSim::Fall(double X)
{
	if (Hook == EHook::Bitten && bHolding && Grip > 0.0)
	{
		Hanging = 0.0;
		HangX = X;
		Climbed = 0;
		++Hangs;
		Events.Add(ELerengEvent::Hang);
		return;
	}
	++Falls;
	Events.Add(ELerengEvent::Swept);
	if (Hook == EHook::Bitten || Hook == EHook::Flies)
	{
		// Talinya terkait tetapi tidak dilapis di cerobong, jadi yang memegangnya ikut tersentak.
		Events.Add(ELerengEvent::Yank);
	}
	Tie(EHook::Reels);
	Mend();
}

void FLerengSim::Advance(double Dt, const FLerengInput& Now)
{
	if (bDone)
	{
		return;
	}
	Time += Dt;
	const TArray<FSlab>& Slabs = GetSlabs();
	const TArray<FRoot>& Roots = GetRoots();

	On = -1;
	if (Now.bGround && Hanging < 0.0)
	{
		for (int32 Index = 0; Index < Slabs.Num(); ++Index)
		{
			if (Now.X > Slabs[Index].From - 34.0 && Now.X < Slabs[Index].To + 34.0 && Moves[Index].Gone < 0.0 && Now.Z > Slabs[Index].Z + Moves[Index].Sink - 60.0)
			{
				On = Index;
			}
		}
	}

	const double Pace = bEasy ? 0.7 : 1.0;
	for (int32 Index = 0; Index < Slabs.Num(); ++Index)
	{
		FMove& Move = Moves[Index];
		const FSlab& Slab = Slabs[Index];
		// Yang pingsan di atasnya tidak diturunkan lagi.
		const bool bOn = On == Index && !Now.bDown;
		if (Move.Gone >= 0.0)
		{
			Move.Gone += Dt;
			// Lerengnya terus mengirim bongkah baru, kecuali di belakang yang sudah runtuh semua.
			if (Move.Gone > BackLong && Slab.To > FrontX && (Now.X < Slab.From - 60.0 || Now.X > Slab.To + 60.0))
			{
				Move = FMove();
			}
			continue;
		}
		switch (Slab.Kind)
		{
		case ESlab::Slides:
			Move.Sink = FMath::Clamp(Move.Sink + (bOn ? -SinkSpeed * Pace : RiseSpeed) * Dt, Deepest, 0.0);
			break;
		case ESlab::Rolls:
			// Berputar terus. Menyeretnya baru terasa kalau diinjak.
			Move.Drift += (bOn ? 78.0 * Pace : 30.0) * Dt;
			break;
		case ESlab::Crumbles:
			if (bOn && Move.Load <= 0.0)
			{
				Events.Add(ELerengEvent::Crack);
			}
			if (bOn || (Move.Load > 0.0 && !Now.bDown))
			{
				Move.Load += Dt * Pace;
				if (Move.Load > CrackLong)
				{
					Move.Gone = 0.0;
					Events.Add(ELerengEvent::Drop);
				}
			}
			break;
		default:
			break;
		}
		if (Slab.To < FrontX && Move.Gone < 0.0)
		{
			Move.Gone = 0.0;
			Events.Add(ELerengEvent::Drop);
		}
	}

	if (On >= 0 && Slabs[On].Kind == ESlab::Firm && On > Rest)
	{
		Rest = On;
		Events.Add(ELerengEvent::Rest);
	}
	if (Rest == LastRest && Now.X > Slabs[LastRest].To + 20.0 && !Now.bDown)
	{
		if (FrontX < 0.0)
		{
			FrontX = Slabs[LastRest].From - 260.0;
			Events.Add(ELerengEvent::Front);
		}
		FrontX += (bEasy ? 105.0 : 150.0) * Dt;
	}
	else if (Rest < LastRest || Now.bDown)
	{
		FrontX = -1.0e6;
	}

	// Kait dan talinya.
	HookTime += Dt;
	const bool bWant = Now.bHold && !Now.bDown;
	bHolding = Hook == EHook::Bitten && bWant && (Grip > 0.0) && (bHolding || Grip > 0.12);
	Grip = FMath::Clamp(Grip + (bHolding ? -1.0 / (GripLong * (bEasy ? 1.4 : 1.0)) : 1.0 / GripBack) * Dt, 0.0, 1.0);
	switch (Hook)
	{
	case EHook::Swing:
		if (Now.bThrow && !Now.bDown)
		{
			++Throws;
			Root = IsRipe() ? FindRoot(Now.X, Now.Aim) : -1;
			Tie(EHook::Flies);
			Events.Add(ELerengEvent::Throw);
		}
		break;
	case EHook::Flies:
		if (HookTime > FlyLong)
		{
			Misses += Root < 0;
			Events.Add(Root < 0 ? ELerengEvent::Miss : ELerengEvent::Bite);
			DryTime = 0.0;
			Tie(Root < 0 ? EHook::Reels : EHook::Bitten);
		}
		break;
	case EHook::Bitten:
		if (Roots[Root].bDry && bHolding)
		{
			DryTime += Dt;
			if (DryTime > DryLong)
			{
				Events.Add(ELerengEvent::Snap);
				Tie(EHook::Reels);
				break;
			}
		}
		if ((Now.X > Roots[Root].X + 30.0 && Hanging < 0.0) || (Now.bThrow && !bHolding && HookTime > 0.4))
		{
			Events.Add(ELerengEvent::Loose);
			Tie(EHook::Reels);
			// Dilepas sendiri lebih cepat digulung daripada yang meleset.
			HookTime = ReelLong * 0.55;
		}
		break;
	case EHook::Reels:
		if (HookTime > ReelLong * (bEasy ? 0.7 : 1.0))
		{
			Tie(EHook::Swing);
		}
		break;
	}
	if (Hook != EHook::Bitten)
	{
		bHolding = false;
	}

	if (Hanging >= 0.0)
	{
		Hanging += Dt;
		Climbed += Now.bClimb;
		if (Climbed >= Pulls)
		{
			Hanging = -1.0;
			Ledge = FindLedge();
			if (Ledge == Rest)
			{
				Mend();
				Tie(EHook::Reels);
			}
			Events.Add(ELerengEvent::Climb);
		}
		else if (!bHolding)
		{
			// Talinya terlepas dari pegangan selagi menahan beratnya: dua-duanya kena.
			Hanging = -1.0;
			++Falls;
			Events.Add(ELerengEvent::Swept);
			Events.Add(ELerengEvent::Yank);
			Tie(EHook::Reels);
			Mend();
		}
	}
	else if (!Now.bDown && Now.Z < Lost && !bFell)
	{
		bFell = true;
		Fall(Now.X);
	}
	bFell &= Now.Z < Lost;

	// Batu dari atas.
	if (StoneTime >= 0.0)
	{
		const double Was = StoneTime;
		StoneTime += Dt;
		if (Was < WarnLong && StoneTime >= WarnLong)
		{
			Events.Add(ELerengEvent::Stone);
		}
		const FSlab& Slab = Slabs[StoneAt];
		if (!Now.bDown && Hanging < 0.0 && FMath::Abs(StoneTime - StoneMid) < 0.11 && FMath::Abs(Now.X - Slab.GetMid()) < StoneHalf && Now.Z < Slab.Z + 70.0)
		{
			++Hits;
			StoneTime = StoneMid + 0.2;
			Events.Add(ELerengEvent::Hit);
		}
		if (StoneTime > StoneLong)
		{
			StoneTime = -1.0;
		}
	}
	else if (!Now.bDown)
	{
		for (const int32 Index : GetStones())
		{
			const double Off = Slabs[Index].GetMid() - Now.X;
			if (Off > -60.0 && Off < 420.0)
			{
				StoneAt = Index;
				StoneTime = 0.0;
				Events.Add(ELerengEvent::Rumble);
				break;
			}
		}
	}

	if (Now.bGround && Now.Z > -60.0 && Now.X > GetEnd() + 60.0)
	{
		bDone = true;
		Events.Add(ELerengEvent::Done);
	}
}

FLerengSim::FWish FLerengSim::GetWish(double X, bool bGround) const
{
	FWish Wish;
	const TArray<FSlab>& Slabs = GetSlabs();
	const TArray<FRoot>& Roots = GetRoots();
	// Yang diinjak, dan yang dituju.
	int32 Here = -1;
	while (Slabs.IsValidIndex(Here + 1) && Slabs[Here + 1].From - 40.0 < X)
	{
		++Here;
	}
	const double Edge = Here >= 0 ? Slabs[Here].To : 0.0, Next = Slabs.IsValidIndex(Here + 1) ? Slabs[Here + 1].From : GetEnd();
	const auto Ready = [&](int32 Slab) { return !IsWide(Slab) || (Hook == EHook::Bitten && !Roots[Root].bDry && Roots[Root].X > (Slabs.IsValidIndex(Slab + 1) ? Slabs[Slab + 1].From : GetEnd()) - 1.0 && Grip > 0.4); };
	const bool bFirm = Here < 0 || Slabs[Here].Kind == ESlab::Firm;
	const bool bLands = !Slabs.IsValidIndex(Here + 1) || (Moves[Here + 1].Gone < 0.0 && Moves[Here + 1].Sink > -45.0);
	bool bSafe = bLands && Ready(Here);
	if (bFirm && Slabs.IsValidIndex(Here + 1) && Slabs[Here + 1].Kind != ESlab::Firm)
	{
		// Dari tempat diam: tunggu sampai kaitnya siap untuk celah lebar sesudah bongkah goyang berikutnya.
		bSafe &= Ready(Here + 1) || Roots[FMath::Max(0, Root)].X < X || FindRoot(X, 0) < 0;
	}
	if (StoneTime >= 0.0 && StoneAt == Here + 1)
	{
		bSafe &= StoneTime > StoneMid + 0.15;
	}
	const bool bAtEdge = X > Edge - 24.0;
	Wish.bGo = !bGround || !bAtEdge || bSafe;
	if (StoneTime >= 0.0 && StoneAt == Here && StoneTime < StoneMid + 0.15 && bGround)
	{
		Wish.bGo = X > Slabs[Here].GetMid() - StoneHalf - 14.0 || StoneTime < 0.9;
	}
	const bool bWide = Next - Edge > Plain;
	Wish.bHold = Hanging >= 0.0 || (Hook == EHook::Bitten && bWide && X > Edge - 70.0 && !Roots[Root].bDry) || (Hook == EHook::Bitten && !bGround && !Roots[Root].bDry);
	Wish.bJump = bGround && bAtEdge && bSafe && (!bWide || CanPull(X));
	Wish.bClimb = Hanging > 0.3;
	const int32 One = FindRoot(X, -1);
	Wish.Aim = One >= 0 && !Roots[One].bDry ? -1 : 1;
	Wish.bThrow = (IsRipe() && One >= 0) || (Hook == EHook::Bitten && Roots[Root].bDry && HookTime > 0.5);
	return Wish;
}
