// Isi aturan angkot. Penjelasannya di RdtAngkotRules.h.
#include "RdtAngkotRules.h"

namespace
{
	/** Tali yang melonggar: di jarak berapa, tali yang mana. Yang terakhir hampir bersamaan. */
	struct FLoosen
	{
		double At;
		int32 Rope;
	};
	constexpr FLoosen Plan[] = {{2200.0, 2}, {6200.0, 0}, {9600.0, 1}, {12600.0, 2}, {14200.0, 0}, {17800.0, 1}, {19000.0, 2}, {22600.0, 0}};
	/** Di kabut yang melonggar cuma tali belakang, tempat Kirana duduk: ia harus memilih menarik atau menghindar. */
	constexpr double FogPlan[] = {4600.0, 9900.0, 14600.0, 18200.0, 21800.0, 25000.0, 29500.0};
	constexpr int32 BackRope = 1;

	constexpr FAngkotSnag Snags[] = {{ESnag::Cable, 3600.0}, {ESnag::Left, 6600.0}, {ESnag::Right, 9200.0}, {ESnag::Cable, 11600.0}, {ESnag::Right, 13700.0}, {ESnag::Left, 15600.0},
		{ESnag::Cable, 17500.0}, {ESnag::Left, 19300.0}, {ESnag::Right, 21000.0}, {ESnag::Cable, 22700.0}, {ESnag::Right, 24300.0}, {ESnag::Cable, 25900.0}, {ESnag::Left, 27400.0}, {ESnag::Right, 28900.0}, {ESnag::Cable, 30400.0}, {ESnag::Left, 31800.0}, {ESnag::Right, 33100.0}};

	constexpr int32 Slips[FAngkotSim::Chocks] = {1, -1, -1, 1};
}

TConstArrayView<FAngkotSnag> FAngkotSim::GetSnags() { return Snags; }

void FAngkotSim::Start(EAngkotStage At)
{
	*this = FAngkotSim();
	Stage = At;
	V = At == EAngkotStage::Fog ? FogSpeed : 0.0;
	Rest = At == EAngkotStage::Climb ? 3.0 : 0.0;
}

void FAngkotSim::Enter(EAngkotStage At)
{
	const TArray<EAngkotEvent> Kept = Events;
	const int32 Seen[] = {Falls, Misses, Dodges};
	const double Speed = V, Total = Time;
	Start(At);
	Events = Kept;
	Events.Add(At == EAngkotStage::Done ? EAngkotEvent::Done : EAngkotEvent::Stage);
	Falls = Seen[0];
	Misses = Seen[1];
	Dodges = Seen[2];
	V = Speed;
	Time = Total;
}

bool FAngkotSim::Take(EAngkotEvent& Event)
{
	if (Events.Num() == 0)
	{
		return false;
	}
	Event = Events[0];
	Events.RemoveAt(0);
	return true;
}

FVector2D FAngkotSim::GetShift() const { return FVector2D(FMath::Square(Slack[2]) - FMath::Square(Slack[0]), FMath::Square(Slack[1])); }

void FAngkotSim::Slipping()
{
	Side = Slips[Bitten];
	Slide = 0.0;
	Events.Add(EAngkotEvent::Slip);
}

bool FAngkotSim::RunRopes(double Dt, const FAngkotInput& Now)
{
	for (int32 Rope = 0; Rope < Ropes; ++Rope)
	{
		if (!bLoose[Rope])
		{
			Slack[Rope] = FMath::Max(0.0, Slack[Rope] - Dt);
			continue;
		}
		// Damar menahan dengan beratnya: berdiri di sisi yang berlawanan, talinya melonggar separuh lebih pelan.
		const double Away = Rope == 0 ? Now.Damar : Rope == 2 ? -Now.Damar : 0.0;
		Slack[Rope] += Dt / SlackLong * (1.0 - 0.55 * FMath::Clamp(Away, 0.0, 1.0));
		if (Now.bPull && Now.Rope == Rope)
		{
			Slack[Rope] -= Dt / PullLong;
		}
		if (Slack[Rope] <= 0.0)
		{
			Slack[Rope] = 0.0;
			bLoose[Rope] = false;
			Events.Add(EAngkotEvent::Tight);
		}
		else if (Slack[Rope] >= 1.0)
		{
			// Angkotnya mengerem, rumahnya didorong balik, dan talinya diikat seadanya.
			Slack[Rope] = 0.35;
			Struck = 0.0;
			++Falls;
			Events.Add(EAngkotEvent::Lurch);
			return true;
		}
	}
	return false;
}

void FAngkotSim::Advance(double Dt, const FAngkotInput& Now)
{
	if (Stage == EAngkotStage::Done)
	{
		return;
	}
	Time += Dt;
	KnockAge += Dt;
	if (Now.bKnock && KnockAge > 0.25)
	{
		KnockAge = 0.0;
		KnockSide = FMath::Abs(Now.Damar) < 0.25 ? 0 : Now.Damar > 0.0 ? 1 : -1;
		Events.Add(EAngkotEvent::Knock);
	}
	Lean += (FMath::Clamp(Now.Lean, -1.0, 1.0) - Lean) * FMath::Min(1.0, Dt * 7.0);
	DuckWait = FMath::Max(0.0, DuckWait - Dt);
	const bool bLies = Now.bDuck && DuckWait <= 0.0;
	DuckTime = bLies ? DuckTime + Dt : 0.0;
	if (DuckTime > DuckLong)
	{
		DuckTime = 0.0;
		DuckWait = DuckRest;
	}
	Duck = FMath::Clamp(Duck + (bLies ? 5.5 : -4.5) * Dt, 0.0, 1.0);

	if (Struck >= 0.0)
	{
		Struck += Dt;
		if (Retreat > 0.0 && Struck > 0.7)
		{
			V = FMath::Max(-1100.0, V - 2600.0 * Dt);
			const double Back = FMath::Min(Retreat, -FMath::Min(0.0, V) * Dt);
			S -= Back;
			Retreat -= Back;
		}
		else
		{
			V = FMath::Max(0.0, V - 1500.0 * Dt);
		}
		if (Now.bWaits && Stage == EAngkotStage::Fog && RunRopes(Dt, Now))
		{
			return;
		}
		if (Struck >= StruckLong && Retreat <= 0.0 && !Now.bWaits)
		{
			Struck = -1.0;
			V = FMath::Max(0.0, V);
		}
		return;
	}

	if (Stage == EAngkotStage::Ropes)
	{
		V = FMath::Min(Cruise, V + 260.0 * Dt);
		S += V * Dt;
		if (Next < UE_ARRAY_COUNT(Plan) && S >= Plan[Next].At)
		{
			bLoose[Plan[Next].Rope] = true;
			Slack[Plan[Next].Rope] = FMath::Max(Slack[Plan[Next].Rope], Next == 0 ? 0.15 : 0.36);
			++Next;
			Events.Add(EAngkotEvent::Loose);
		}
		if (RunRopes(Dt, Now))
		{
			return;
		}
		if (S >= RopeRoad && !bLoose[0] && !bLoose[1] && !bLoose[2])
		{
			Enter(EAngkotStage::Fog);
		}
		return;
	}

	if (Stage == EAngkotStage::Fog)
	{
		V += (FogSpeed - V) * FMath::Min(1.0, Dt * 1.6);
		S += V * Dt;
		if (Next < UE_ARRAY_COUNT(FogPlan) && S >= FogPlan[Next])
		{
			++Next;
			bLoose[BackRope] = true;
			Slack[BackRope] = FMath::Max(Slack[BackRope], 0.34);
			Events.Add(EAngkotEvent::Loose);
		}
		if (RunRopes(Dt, Now))
		{
			return;
		}
		if (Snag < UE_ARRAY_COUNT(Snags))
		{
			const FAngkotSnag& Ahead = Snags[Snag];
			const double Gap = Ahead.At - S;
			if (!bSeen && Gap < Far && FMath::Abs(Now.Aim - SideOf(Ahead.Kind)) < Beam)
			{
				Shone += Dt;
				if (Shone >= SeeLong)
				{
					bSeen = true;
					Events.Add(EAngkotEvent::Seen);
				}
			}
			if (Gap <= 0.0)
			{
				const bool bFree = Ahead.Kind == ESnag::Cable ? Duck > 0.55 : Ahead.Kind == ESnag::Left ? Lean > 0.45 : Lean < -0.45;
				if (bFree)
				{
					++Snag;
					++Dodges;
					Events.Add(EAngkotEvent::Dodge);
				}
				else
				{
					// Bang Togar mengerem dan mundur sedikit: halangan yang sama datang lagi.
					++Falls;
					Struck = 0.0;
					Retreat = 1500.0;
					Events.Add(EAngkotEvent::Struck);
				}
				bSeen = false;
				Shone = 0.0;
			}
		}
		if (S >= FogRoad)
		{
			Enter(EAngkotStage::Climb);
			Rest = 3.0;
		}
		return;
	}

	// Tanjakan.
	if (Fly >= 0.0)
	{
		Fly += Dt / FlyLong;
		if (Fly >= 1.0)
		{
			Fly = -1.0;
			// Ganjalnya menggigit kalau sisinya benar dan rodanya menapak karena ditindih Damar.
			if (Side != 0 && FlySide == Side && Now.Damar * Side > 0.35)
			{
				Side = 0;
				V = 0.0;
				Rest = 2.6 - 0.45 * Bitten;
				++Bitten;
				Events.Add(EAngkotEvent::Bite);
				if (Bitten >= Chocks)
				{
					Enter(EAngkotStage::Done);
					return;
				}
			}
			else
			{
				++Misses;
				Events.Add(EAngkotEvent::Miss);
			}
		}
	}
	else if (Now.Throw != 0 && Side != 0)
	{
		Fly = 0.0;
		FlySide = Now.Throw > 0 ? 1 : -1;
	}
	if (Side == 0)
	{
		Rest -= Dt;
		V += (260.0 - V) * FMath::Min(1.0, Dt * 1.4);
		S += V * Dt;
		if (Rest <= 0.0)
		{
			Slipping();
		}
		return;
	}
	V = FMath::Max(-150.0 - 20.0 * Bitten, V - 230.0 * Dt);
	S += V * Dt;
	Slide += FMath::Max(0.0, -V) * Dt;
	if (Slide >= SlideMost)
	{
		// Tertahan ganjal sebelumnya. Mesinnya meraung lagi, dan rodanya selip lagi.
		++Falls;
		Struck = 0.0;
		Slide = 0.0;
		V = 0.0;
		Events.Add(EAngkotEvent::Back);
	}
}

FAngkotInput FAngkotSim::GetWish() const
{
	FAngkotInput Wish;
	if (Stage == EAngkotStage::Ropes)
	{
		int32 Worst = -1;
		for (int32 Rope = 0; Rope < Ropes; ++Rope)
		{
			Worst = bLoose[Rope] && (Worst < 0 || Slack[Rope] > Slack[Worst]) ? Rope : Worst;
		}
		Wish.Rope = Worst;
		Wish.bPull = Worst >= 0;
		Wish.Damar = Worst == 0 ? 1.0 : Worst == 2 ? -1.0 : 0.0;
	}
	else if (Stage == EAngkotStage::Fog && Snag < UE_ARRAY_COUNT(Snags))
	{
		const FAngkotSnag& Ahead = Snags[Snag];
		const double Eta = (Ahead.At - S) / FMath::Max(200.0, V);
		Wish.Aim = SideOf(Ahead.Kind);
		Wish.bDuck = Ahead.Kind == ESnag::Cable && Eta < 0.6;
		Wish.Lean = Ahead.Kind == ESnag::Cable || Eta > 0.9 ? 0.0 : Ahead.Kind == ESnag::Left ? 1.0 : -1.0;
		if (bLoose[BackRope] && Eta > 1.1)
		{
			Wish.Rope = BackRope;
			Wish.bPull = true;
		}
	}
	else if (Stage == EAngkotStage::Climb && Side != 0)
	{
		Wish.Damar = Side;
		Wish.Throw = Side;
	}
	return Wish;
}
