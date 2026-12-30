#include "RdtBody.h"
#include "RdtMath.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "MaterialShared.h"
#include "RdtSound.h"
#include "TwoBoneIK.h"
#if WITH_EDITOR
#include "Rendering/SkeletalMeshLODModel.h"
#include "Rendering/SkeletalMeshModel.h"
#endif

namespace
{
	/** Bahan rambut yang memakai M_Jambul: rambut kempes Damar atau sanggul Kirana. */
	const TCHAR* HairSlots[] = {TEXT("Jambul"), TEXT("Sanggul")};
	const FName SleeveBones[2][3] = {{TEXT("lowerarm_l"), TEXT("hand_l"), TEXT("middle_metacarpal_l")}, {TEXT("lowerarm_r"), TEXT("hand_r"), TEXT("middle_metacarpal_r")}};
	/** Tulang telapak yang tidak dipakai kulit: kainnya di sekitar pergelangan, lalu ujungnya. Sama dengan share() di Tools/buat_tokoh.py. */
	const FName CuffBones[2][2] = {{TEXT("ring_metacarpal_l"), TEXT("middle_metacarpal_l")}, {TEXT("ring_metacarpal_r"), TEXT("middle_metacarpal_r")}};
	const FName ArmBones[2][4] = {{TEXT("clavicle_l"), TEXT("upperarm_l"), TEXT("lowerarm_l"), TEXT("hand_l")}, {TEXT("clavicle_r"), TEXT("upperarm_r"), TEXT("lowerarm_r"), TEXT("hand_r")}};
	const FName LegBones[2][3] = {{TEXT("thigh_l"), TEXT("calf_l"), TEXT("foot_l")}, {TEXT("thigh_r"), TEXT("calf_r"), TEXT("foot_r")}};

	/** Putaran di ruang badan: X+ kiri tokoh, Y+ depan, Z+ atas. */
	FQuat Around(const FVector& Axis, double Degrees) { return FQuat(Axis, FMath::DegreesToRadians(Degrees)); }

}

void FRdtActing::Grab(int32 Side, const FVector& Spot, const FVector& Fingers, const FVector& Palm, double Radius, const FVector& Bar)
{
	Hands[Side] = Spot;
	FRdtGrip& How = Grips[Side].Emplace();
	How.Fingers = Fingers.GetSafeNormal();
	How.Palm = Palm.GetSafeNormal();
	How.Radius = Radius;
	How.Bar = Bar.IsNearlyZero() ? FVector::CrossProduct(How.Fingers, How.Palm).GetSafeNormal() : Bar.GetSafeNormal();
}

void FRdtActing::Press(int32 Side, const FVector& Spot, const FVector& Fingers, const FVector& Palm, double Curl)
{
	Hands[Side] = Spot;
	FRdtGrip& How = Grips[Side].Emplace();
	How.Fingers = Fingers.GetSafeNormal();
	How.Palm = Palm.GetSafeNormal();
	How.Curl = Curl;
}

double FRdtTorso::Distance(const FVector& Spot) const
{
	double Near = UE_BIG_NUMBER;
	if (Round > 0.0)
	{
		const FVector Out = (Spot - Box).GetAbs() - (Half - FVector(Round));
		Near = Out.ComponentMax(FVector::ZeroVector).Size() + FMath::Min(Out.GetMax(), 0.0) - Round;
	}
	for (const TPair<FVector, FVector>& Ball : Balls)
	{
		const FVector Off = (Spot - Ball.Key) / Ball.Value;
		const double Size = Off.Size(), Slope = (Off / Ball.Value).Size();
		Near = FMath::Min(Near, Slope > 1.0e-6 ? Size * (Size - 1.0) / Slope : -Ball.Value.GetMin());
	}
	return Near;
}

void URdtBody::StartFace()
{
	auto Take = [this](const TCHAR* Slot, float Shown) -> UMaterialInstanceDynamic*
	{
		const int32 Index = GetMaterialIndex(Slot);
		UMaterialInstanceDynamic* Material = Index == INDEX_NONE ? nullptr : CreateAndSetMaterialInstanceDynamic(Index);
		if (Material)
		{
			Material->SetScalarParameterValue(TEXT("Tampil"), Shown);
		}
		return Material;
	};
	Lids = {Take(TEXT("Kedip"), 0.0f), Take(TEXT("Kedip_Garis"), 0.0f)};
	OpenMouth = Take(TEXT("Mulut_Buka"), 0.0f);
	Teeth = Take(TEXT("Gigi"), 0.0f);
	for (const TCHAR* Tail : {TEXT(""), TEXT("_Marah"), TEXT("_Kaget"), TEXT("_Senang"), TEXT("_Sedih"), TEXT("_Takut")})
	{
		const float Shown = Brows.IsEmpty() ? 1.0f : 0.0f;
		Brows.Add(Take(*FString(TEXT("Alis")).Append(Tail), Shown));
		Lips.Add(Take(*FString(TEXT("Mulut")).Append(Tail), Shown));
	}
	Stares = {Take(TEXT("Melotot"), 0.0f), Take(TEXT("Melotot_Hitam"), 0.0f)};
	InnerSmile = Take(TEXT("Gigi_Luar"), 1.0f);
	for (const TCHAR* Slot : HairSlots)
	{
		Hair = Hair ? Hair.Get() : Take(Slot, 1.0f);
	}
}

void URdtBody::SetPresence(float Wanted)
{
	Wanted = Wanted > 0.995f ? 1.0f : FMath::Max(0.0f, Wanted);
	if (Wanted == Presence)
	{
		return;
	}
	const bool bWasFull = Presence == 1.0f;
	Presence = Wanted;
	if (Paints.IsEmpty())
	{
		TArray<UMeshComponent*, TInlineAllocator<3>> Parts(Worn);
		Parts.Add(this);
		for (UMeshComponent* Part : Parts)
		{
			for (int32 Slot = 0; Slot < Part->GetNumMaterials(); ++Slot)
			{
				UMaterialInterface* Full = Part->GetMaterial(Slot);
				UMaterialInstanceDynamic* Moving = Cast<UMaterialInstanceDynamic>(Full);
				// Bagian muka sudah bertopeng dari sananya. Yang padat, termasuk rambut yang bergoyang, butuh kembarannya.
				UMaterialInstanceDynamic* Thin = Full && IsMaskedBlendMode(*Full) ? Moving : nullptr;
				if (!Thin && Full)
				{
					const UMaterialInterface* Source = Moving ? Moving->Parent.Get() : Full;
					UMaterialInterface* Twin = IsMaskedBlendMode(*Full) ? Full : Source->GetName().StartsWith(TEXT("MI_")) ? RdtAsset::Material(*Source->GetName().Replace(TEXT("MI_"), TEXT("MR_"))) : nullptr;
					Thin = Twin ? UMaterialInstanceDynamic::Create(Twin, this) : nullptr;
				}
				if (Thin)
				{
					ThinHair = Moving && Moving == Hair ? Thin : ThinHair.Get();
					FRdtPaint& Paint = Paints.AddDefaulted_GetRef();
					Paint.Mesh = Part;
					Paint.Full = Full;
					Paint.Thin = Thin;
					Paint.Slot = Slot;
				}
			}
		}
	}
	for (const FRdtPaint& Paint : Paints)
	{
		Paint.Thin->SetScalarParameterValue(TEXT("Hadir"), Presence);
		if (bWasFull || Presence == 1.0f)
		{
			Paint.Mesh->SetMaterial(Paint.Slot, Presence == 1.0f ? Paint.Full.Get() : Paint.Thin.Get());
		}
	}
}

FVector URdtBody::GetHeadCentre(const USkeletalMeshComponent& Where)
{
	static const FName Head(TEXT("head"));
	const FTransform Rest(Where.GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Head));
	return Where.GetSocketTransform(Head).TransformPosition(Rest.InverseTransformPosition(Rest.GetLocation() + FVector(0.0, 3.0, 12.5)));
}

UMaterialInstanceDynamic* URdtBody::CopyHair(USkeletalMeshComponent& Copy, const TCHAR* Family) const
{
	for (const TCHAR* Slot : HairSlots)
	{
		if (const int32 Index = Copy.GetMaterialIndex(Slot); Index != INDEX_NONE)
		{
			return Copy.CreateDynamicMaterialInstance(Index, RdtAsset::Material(*FString(Family).Append(Slot)));
		}
	}
	return nullptr;
}

void URdtBody::PlaceHair(UMaterialInstanceDynamic& Material, const USkeletalMeshComponent& Where) const
{
	const FTransform& Space = Where.GetComponentTransform();
	Material.SetVectorParameterValue(TEXT("Pusat"), FLinearColor(GetHeadCentre(Where)));
	Material.SetVectorParameterValue(TEXT("Goyang"), FLinearColor(Space.TransformVector(Sway)));
	Material.SetScalarParameterValue(TEXT("Besar"), Space.GetScale3D().Z);
}

void URdtBody::TickLoose(float DeltaTime)
{
	const FTransform& Space = GetComponentTransform();
	const FVector Head = GetHeadCentre(*this);
	const FVector Moved = bLooseReady ? Space.InverseTransformVector(Head - LastHead) : FVector::ZeroVector;
	LastHead = Head;
	// Pindah mendadak, misalnya saat hanyut, bukan ayunan.
	const FVector Pull = Moved.Size() > 60.0 ? FVector::ZeroVector : Moved;
	const double Step = FMath::Clamp(double(DeltaTime), 0.001, 0.1);

	const FVector Rest = Space.InverseTransformVector(HairLean) + FVector(0.0, 0.0, 9.0 * Perk);
	RdtMath::Spring(Sway, SwaySpeed, Rest, 170.0, 7.5, Step);
	Sway = (Sway - Pull * 0.75).GetClampedToMaxSize(13.0);
	if (Hair)
	{
		PlaceHair(*Hair, *this);
	}
	if (ThinHair && Presence < 1.0f)
	{
		PlaceHair(*ThinHair, *this);
	}

	if (bLooseSleeves)
	{
		const TArray<FTransform>& Bones = GetComponentSpaceTransforms();
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const int32 Elbow = GetBoneIndex(SleeveBones[Side][0]), Wrist = GetBoneIndex(SleeveBones[Side][1]);
			if (!Bones.IsValidIndex(Elbow) || !Bones.IsValidIndex(Wrist))
			{
				return;
			}
			const FVector Along = (Bones[Wrist].GetLocation() - Bones[Elbow].GetLocation()).GetSafeNormal();
			for (int32 Part = 0; Part < 2; ++Part)
			{
				FVector& Now = Sleeve[Side][Part];
				FVector& Speed = SleeveSpeed[Side][Part];
				const FVector Hang = ((Part ? Sleeve[Side][0] : Along) * 0.9 + FVector(0.0, 0.0, Part ? -0.7 : -0.9) + Rest * 0.05).GetSafeNormal();
				if (!bLooseReady)
				{
					Now = Hang;
					Speed = FVector::ZeroVector;
				}
				RdtMath::Spring(Now, Speed, Hang, Part ? 110.0 : 160.0, 6.5, Step);
				Now = (Now - Pull * (Part ? 0.075 : 0.045)).GetSafeNormal();
			}
		}
	}
	bLooseReady = true;
}

void URdtBody::TickFace(float DeltaTime)
{
	FaceTime += DeltaTime;
	if (FaceTime > NextBlink + 0.13)
	{
		// Sesekali berkedip dua kali berturut-turut.
		NextBlink = FaceTime + (FMath::RandRange(0, 5) == 0 ? 0.12 : FMath::FRandRange(1.8, 4.6));
	}
	const int32 Shown = Startle > 0.0f && Mood != Scared ? 2 : FMath::Clamp(Mood, 0, Brows.Num() - 1);
	// Yang ketakutan tidak berani berkedip.
	bEyesClosed = FaceTime > NextBlink && Shown != Scared;
	const float Closed = bEyesClosed ? 1.0f : 0.0f;
	for (UMaterialInstanceDynamic* Lid : Lids)
	{
		if (Lid)
		{
			Lid->SetScalarParameterValue(TEXT("Tampil"), Closed);
		}
	}
	// Dua gelombang yang tidak sefase, supaya bukaan mulut tidak terasa seperti mesin.
	bMouthOpen = bTalking && Lipsync.Get(FMath::Sin(FaceTime * 21.0) + 0.7 * FMath::Sin(FaceTime * 13.0) > -0.15);
	for (UMaterialInstanceDynamic* Part : {OpenMouth.Get(), Teeth.Get()})
	{
		if (Part)
		{
			Part->SetScalarParameterValue(TEXT("Tampil"), bMouthOpen ? 1.0f : 0.0f);
		}
	}
	if (InnerSmile)
	{
		InnerSmile->SetScalarParameterValue(TEXT("Tampil"), bMouthOpen ? 0.0f : 1.0f);
	}
	for (UMaterialInstanceDynamic* Stare : Stares)
	{
		if (Stare)
		{
			Stare->SetScalarParameterValue(TEXT("Tampil"), Shown == Scared ? 1.0f : 0.0f);
		}
	}
	for (int32 Index = 0; Index < Brows.Num(); ++Index)
	{
		if (Brows[Index])
		{
			Brows[Index]->SetScalarParameterValue(TEXT("Tampil"), Index == Shown ? 1.0f : 0.0f);
		}
		if (Lips[Index])
		{
			Lips[Index]->SetScalarParameterValue(TEXT("Tampil"), Index == Shown && !bMouthOpen ? 1.0f : 0.0f);
		}
	}
}

void URdtBody::TickActing(float DeltaTime)
{
	const float Step = FMath::Clamp(DeltaTime, 0.001f, 0.1f);
	ActStep = Step;
	ActTime += Step;
	RdtMath::Spring(Lean, LeanSpeed, Acting.Lean, 110.0, 13.0, Step);
	RdtMath::Spring(Crouch, CrouchSpeed, Acting.Crouch, 230.0, 17.0, Step);
	Crouch = FMath::Clamp(Crouch, -3.0f, 34.0f);
	RdtMath::Spring(Shift, ShiftSpeed, Acting.bPlant && Acting.Sit < 0.1f ? Acting.Shift : 0.0f, 30.0, 9.0, Step);
	// Napas naik cepat sesudah berlari dan baru reda beberapa detik kemudian.
	Effort = RdtMath::Ease(Effort, Acting.Effort, Step, Acting.Effort > Effort ? 0.9f : 0.28f);
	BreathPhase = FMath::Fmod(BreathPhase + Step * FMath::Lerp(1.55, 5.6, double(Effort)), UE_DOUBLE_TWO_PI);
	// Perut dan pipi tertinggal saat badannya terpental, lalu memantul sebentar.
	const AActor* Who = GetOwner();
	const double Fall = Who ? Who->GetVelocity().Z : 0.0;
	const double Kicked = FMath::Clamp((Fall - LastFall) * 0.0016, -0.6, 0.6);
	LastFall = Fall;
	JellySpeed += float(Kicked) + (bStepped[0] || bStepped[1] ? 0.22f : 0.0f);
	RdtMath::Spring(Jelly, JellySpeed, 0.0f, 270.0, 8.5, Step);
	Jelly = FMath::Clamp(Jelly, -0.06f, 0.06f);
	const double Heading = GetComponentRotation().Yaw;
	TurnRate = RdtMath::Ease(TurnRate, FMath::Clamp(FMath::FindDeltaAngleDegrees(LastYaw, Heading) / Step, -320.0, 320.0), Step, 9.0f);
	LastYaw = Heading;
	Straddle = RdtMath::Ease(Straddle, Acting.Straddle, Step, 12.0f);
	Flail = RdtMath::Ease(Flail, Acting.Flail, Step, 9.0f);
	Kick = RdtMath::Ease(Kick, Acting.Kick, Step, 9.0f);
	Sit = RdtMath::Ease(Sit, Acting.Sit, Step, 10.0f);
	Afloat = RdtMath::Ease(Afloat, Acting.bFloat ? 1.0f : 0.0f, Step, 14.0f);

	FVector2D LookAim = FVector2D::ZeroVector;
	if (Acting.Gaze.IsSet())
	{
		const FTransform& Space = GetComponentTransform();
		const FVector Way = (Space.InverseTransformPosition(*Acting.Gaze) - Space.InverseTransformPosition(GetHeadCentre(*this))).GetSafeNormal();
		const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Way.X, Way.Y));
		// Yang ada di belakang punggung dilirik saja, tidak sampai leher terpelintir.
		LookAim = FVector2D(FMath::Clamp(Yaw, -58.0, 58.0) * (1.0 - FMath::SmoothStep(105.0, 160.0, FMath::Abs(Yaw))), FMath::Clamp(FMath::RadiansToDegrees(FMath::Asin(Way.Z)), -30.0, 34.0));
	}
	// Orang berbelok dengan mata dan kepalanya dulu, badannya menyusul.
	LookAim.X = FMath::Clamp(LookAim.X - TurnRate * 0.075, -62.0, 62.0);
	Look = RdtMath::Ease(Look, LookAim, Step, 6.5f);

	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (Acting.Hands[Side].IsSet())
		{
			HandGoals[Side] = HandBlend[Side] < 0.02f ? *Acting.Hands[Side] : RdtMath::Ease(HandGoals[Side], *Acting.Hands[Side], Step, 16.0f);
		}
		HandBlend[Side] = FMath::FInterpConstantTo(HandBlend[Side], Acting.Hands[Side].IsSet() ? 1.0f : 0.0f, Step, 5.5f);
		// Gagang yang dijunjung lewat HandTargets punya cara pegangnya sendiri.
		const TOptional<FRdtGrip>& Wanted = Acting.Hands[Side].IsSet() ? Acting.Grips[Side] : HoldAlpha > 0.01f ? HoldGrips[Side] : Acting.Grips[Side];
		if (Wanted.IsSet())
		{
			const FQuat From = FRotationMatrix::MakeFromXZ(GripNow[Side].Fingers, GripNow[Side].Palm).ToQuat(), To = FRotationMatrix::MakeFromXZ(Wanted->Fingers, Wanted->Palm).ToQuat();
			const FQuat Now = GripBlend[Side] < 0.02f ? To : FQuat::Slerp(From, To, 1.0 - FMath::Exp(-14.0 * Step));
			GripNow[Side] = *Wanted;
			GripNow[Side].Fingers = Now.GetAxisX();
			GripNow[Side].Palm = Now.GetAxisZ();
		}
		GripBlend[Side] = FMath::FInterpConstantTo(GripBlend[Side], Wanted.IsSet() ? 1.0f : 0.0f, Step, 5.5f);
	}

	const TArray<FTransform>& Bones = GetComponentSpaceTransforms();
	const int32 Chest = GetBoneIndex(TEXT("spine_04"));
	bStepped[0] = bStepped[1] = false;
	if (!Bones.IsValidIndex(Chest))
	{
		return;
	}
	// Dada naik turun terhadap rata-ratanya sendiri. Jongkok sengaja ikut terbaca, supaya rumahnya ikut turun.
	const double Height = Bones[Chest].GetLocation().Z;
	ChestHeight = ChestHeight == 0.0 ? Height : RdtMath::Ease(ChestHeight, Height, Step, 1.6);
	Bob = RdtMath::Ease(Bob, FVector2D(WaddleLean(Bones, SoleLift[1] - SoleLift[0]), FMath::Clamp(Height - ChestHeight, -9.0, 9.0)), Step, 20.0f);

	const int32 Head = GetBoneIndex(TEXT("head"));
	const FTransform HeadRest(GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(TEXT("head")));
	const FVector Top = Bones[Head].TransformPosition(HeadRest.InverseTransformPosition(CrownRest));
	Crown = Crown.IsZero() ? Top : RdtMath::Ease(Crown, Top, Step, 32.0f);

	FeelGround(Bones, Step);

	// Kaki menapak saat berhenti turun sesudah terangkat.
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const int32 Foot = GetBoneIndex(LegBones[Side][2]);
		const double Raised = Bones[Foot].GetLocation().Z - SoleLift[Side] - GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(LegBones[Side][2]).GetOrigin().Z;
		StepHigh[Side] = FMath::Max(StepHigh[Side], Raised);
		if (StepHigh[Side] > 3.0 && Raised < FMath::Max(1.2, StepHigh[Side] * 0.3) && ActTime - LastStep > 0.09)
		{
			bStepped[Side] = true;
			StepHigh[Side] = -1000.0;
			LastStep = ActTime;
		}
	}
}

FVector URdtBody::GetCrownNow() const
{
	const FTransform HeadRest(GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(TEXT("head")));
	const FVector Top = GetSocketTransform(TEXT("head"), RTS_Component).TransformPosition(HeadRest.InverseTransformPosition(CrownRest));
	return FVector(FMath::Lerp(Crown.X, Top.X, 0.7), FMath::Lerp(Crown.Y, Top.Y, 0.7), FMath::Max(Crown.Z, Top.Z));
}

void URdtBody::FeelGround(const TArray<FTransform>& Bones, float Step)
{
	const FTransform& Space = GetComponentTransform();
	FCollisionQueryParams Query(NAME_None, false, GetOwner());
	// Badannya ikut setinggi telapak yang paling rendah, naik maupun turun.
	double Low = 14.0;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		double Aim = 0.0;
		FVector Up = FVector::UpVector;
		if (Acting.bPlant && Sit < 0.05f)
		{
			// Batu pijakan di jalan setapak tidak menahan badan, hanya menahan telapak: ia ada di saluran kedua.
			// Dari setinggi lutut sampai sedikit di bawah telapak. Yang lebih dalam dari itu adalah tepi jurang, bukan pijakan.
			const FVector Foot = Space.TransformPosition(Bones[GetBoneIndex(LegBones[Side][2])].GetLocation() * FVector(1.0, 1.0, 0.0));
			FHitResult Floor;
			if (GetWorld()->LineTraceSingleByChannel(Floor, Foot + FVector(0.0, 0.0, 42.0), Foot - FVector(0.0, 0.0, 34.0), ECC_Pawn, Query) && !Floor.bStartPenetrating && Floor.ImpactNormal.Z > 0.6)
			{
				Aim = Space.InverseTransformPosition(Floor.ImpactPoint).Z;
				Up = Space.InverseTransformVectorNoScale(Floor.ImpactNormal);
			}
			FCollisionQueryParams Fine = Query;
			Fine.bTraceComplex = true;
			if (GetWorld()->LineTraceSingleByChannel(Floor, Foot + FVector(0.0, 0.0, 26.0), Foot - FVector(0.0, 0.0, 12.0), ECC_Destructible, Fine) && !Floor.bStartPenetrating && Floor.ImpactNormal.Z > 0.6)
			{
				if (const double High = Space.InverseTransformPosition(Floor.ImpactPoint).Z; High > Aim)
				{
					Aim = High;
					Up = Space.InverseTransformVectorNoScale(Floor.ImpactNormal);
				}
			}
		}
		SoleLift[Side] = RdtMath::Ease(SoleLift[Side], Aim, Step, 15.0);
		SoleUp[Side] = RdtMath::Ease(SoleUp[Side], Up, Step, 12.0);
		Low = FMath::Min(Low, Aim);
	}
	Sink = RdtMath::Ease(Sink, -Low, Step, 13.0);
}

void URdtBody::FinalizeBoneTransform()
{
	TArray<FTransform>& Bones = GetEditableComponentSpaceTransforms();
	if (Bones.Num() > 0 && !LeaderPoseComponent.IsValid())
	{
		Unplant(Bones);
		Clown(Bones);
		Breathe(Bones);
		Act(Bones);
		Squat(Bones);
		for (int32 Side = 0; Side < 2; ++Side)
		{
			// Tangan yang sedang bergaya, mengelus, atau menunjuk boleh lepas dari rumah. Yang satunya tetap menjunjung.
			const float Free = FMath::SmoothStep(0.0f, 1.0f, HandBlend[Side]);
			const float Gripped = FMath::SmoothStep(0.0f, 1.0f, GripBlend[Side]);
			GripMiss[Side] = -1.0;
			if (HoldAlpha > 0.01f)
			{
				if (HoldGrips[Side].IsSet())
				{
					Grip(Bones, Side, HandTargets[Side], GripNow[Side], HoldAlpha * (1.0f - Free), Gripped);
				}
				else
				{
					Reach(Bones, Side, HandTargets[Side], HoldAlpha);
					Grasp(Bones, Side, HoldAlpha * (1.0f - Free));
				}
			}
			if (HandBlend[Side] > 0.01f)
			{
				if (Gripped > 0.01f)
				{
					Grip(Bones, Side, HandGoals[Side], GripNow[Side], Free, Gripped);
				}
				else
				{
					Reach(Bones, Side, HandGoals[Side], Free);
				}
			}
			if (HoldAlpha <= 0.01f && HandBlend[Side] <= 0.01f)
			{
				Swivel[Side] = 0.0;
			}
			OpenArm(Bones, Side);
			if (bLooseSleeves)
			{
				// Di dalam lengan bajunya, tangannya mengepal kecil supaya jarinya tidak menembus kain.
				FRdtGrip Tucked;
				Tucked.Curl = 1.0;
				Fold(Bones, Side, Tucked, 1.0f - Gripped);
				RollSleeve(Bones, Side, Gripped);
			}
		}
		Armpit(Bones);
		MeasureDig(Bones);
	}
	Super::FinalizeBoneTransform();
}

void URdtBody::Armpit(TArray<FTransform>& Bones) const
{
	static const FName Middles[] = {TEXT("upperarm_twist_02_l"), TEXT("upperarm_twist_02_r")};
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const int32 Middle = GetBoneIndex(Middles[Side]), Arm = GetBoneIndex(ArmBones[Side][1]), Shoulder = GetBoneIndex(ArmBones[Side][0]);
		if (Middle == INDEX_NONE || Arm == INDEX_NONE || Shoulder == INDEX_NONE)
		{
			return;
		}
		const USkeletalMesh* Shape = GetSkeletalMeshAsset();
		const FTransform RestArm(Shape->GetComposedRefPoseMatrix(ArmBones[Side][1])), RestShoulder(Shape->GetComposedRefPoseMatrix(ArmBones[Side][0]));
		const FTransform RestMiddle(Shape->GetComposedRefPoseMatrix(Middles[Side]));
		FTransform Half = Bones[Arm];
		Half.SetRotation(FQuat::Slerp((RestArm.GetRelativeTransform(RestShoulder) * Bones[Shoulder]).GetRotation(), Bones[Arm].GetRotation(), 0.5));
		Bones[Middle] = RestMiddle.GetRelativeTransform(RestArm) * Half;
	}
}

double URdtBody::WaddleLean(const TArray<FTransform>& Bones, double Uneven) const
{
	// Kaki kiri terangkat berarti badan berayun ke kanan.
	const int32 Left = GetBoneIndex(LegBones[0][2]), Right = GetBoneIndex(LegBones[1][2]);
	if (Left == INDEX_NONE || Right == INDEX_NONE)
	{
		return 0.0;
	}
	return FMath::Clamp((Bones[Right].GetLocation().Z - Bones[Left].GetLocation().Z - Uneven) * Waddle, -11.0, 11.0) * (1.0 - 0.6 * HoldAlpha);
}

void URdtBody::Unplant(TArray<FTransform>& Bones) const
{
	const int32 Pelvis = GetBoneIndex(TEXT("pelvis"));
	if (Afloat < 0.01f || Pelvis == INDEX_NONE)
	{
		return;
	}
	const USkeletalMesh* Shape = GetSkeletalMeshAsset();
	const FTransform Rest(Shape->GetComposedRefPoseMatrix(Pelvis));
	const FVector Rise(0.0, 0.0, (Rest.GetLocation().Z - Bones[Pelvis].GetLocation().Z) * Afloat);
	for (int32 Index = Pelvis; Index < Bones.Num(); ++Index)
	{
		Bones[Index].AddToTranslation(Rise);
	}
	const FReferenceSkeleton& Skeleton = Shape->GetRefSkeleton();
	const int32 Hips[2] = {GetBoneIndex(LegBones[0][0]), GetBoneIndex(LegBones[1][0])};
	TBitArray<> Leg(false, Bones.Num());
	for (int32 Index = Pelvis + 1; Index < Bones.Num(); ++Index)
	{
		const int32 Parent = Skeleton.GetParentIndex(Index);
		if (Index == Hips[0] || Index == Hips[1] || (Parent != INDEX_NONE && Leg[Parent]))
		{
			Leg[Index] = true;
			const FTransform Hanging = FTransform(Shape->GetComposedRefPoseMatrix(Index)).GetRelativeTransform(Rest) * Bones[Pelvis];
			Bones[Index].BlendWith(Hanging, Afloat);
		}
	}
}

void URdtBody::Clown(TArray<FTransform>& Bones) const
{
	if (Waddle > 0.0f)
	{
		const double Tip = WaddleLean(Bones);
		Turn(Bones, TEXT("spine_01"), Around(FVector::YAxisVector, Tip));
		// Kepala hampir tetap tegak, seperti burung.
		Turn(Bones, TEXT("neck_01"), Around(FVector::YAxisVector, -0.7 * Tip));
	}
	if (ArmSpread > 0.0f)
	{
		const double Angle = ArmSpread * (1.0f - HoldAlpha);
		Turn(Bones, ArmBones[0][1], Around(FVector::YAxisVector, -Angle));
		Turn(Bones, ArmBones[1][1], Around(FVector::YAxisVector, Angle));
	}
	if (bLooseSleeves && bLooseReady)
	{
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const int32 Elbow = GetBoneIndex(SleeveBones[Side][0]), Wrist = GetBoneIndex(SleeveBones[Side][1]);
			if (Elbow != INDEX_NONE && Wrist != INDEX_NONE)
			{
				const FVector Along = (Bones[Wrist].GetLocation() - Bones[Elbow].GetLocation()).GetSafeNormal();
				Turn(Bones, SleeveBones[Side][1], FQuat::FindBetweenNormals(Along, Sleeve[Side][0]));
				Turn(Bones, SleeveBones[Side][2], FQuat::FindBetweenNormals(Sleeve[Side][0], Sleeve[Side][1]));
			}
		}
	}
}

void URdtBody::Act(TArray<FTransform>& Bones) const
{
	const FQuat Tip = Around(FVector::XAxisVector, -Lean.X) * Around(FVector::YAxisVector, Lean.Y);
	Turn(Bones, TEXT("spine_01"), Tip);

	// Leher mengembalikan sebagian condongnya, lalu menoleh. Bagian terbesar ada di kepala.
	const FQuat Back = FQuat::Slerp(FQuat::Identity, Tip.Inverse(), 0.65);
	auto Glance = [this](double Part) { return Around(FVector::ZAxisVector, -Look.X * Part) * Around(FVector::XAxisVector, Look.Y * Part); };
	Turn(Bones, TEXT("neck_01"), Glance(0.35) * Back);
	Turn(Bones, TEXT("head"), Glance(0.65));
	if (Balance > 0.01f)
	{
		// Menolehnya tetap, hanya anggukan dan miringnya yang diluruskan.
		const FQuat Rest = GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(TEXT("head")).ToQuat();
		const FVector Up = (Bones[GetBoneIndex(TEXT("head"))].GetRotation() * Rest.Inverse()).GetUpVector();
		Turn(Bones, TEXT("head"), FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(Up, FVector::UpVector), Balance));
	}

	if (Flail > 0.01f)
	{
		for (int32 Side = 0; Side < 2; ++Side)
		{
			// Kedua lengan berputar berlawanan, tidak persis seirama.
			const double Phase = ActTime * (Side ? 13.0 : 11.6) + Side * UE_DOUBLE_PI;
			const double Up = (Side ? 1.0 : -1.0) * (58.0 + 16.0 * FMath::Cos(Phase)) * Flail * (1.0 - HoldAlpha);
			Turn(Bones, ArmBones[Side][1], Around(FVector::XAxisVector, 46.0 * FMath::Sin(Phase) * Flail * (1.0 - HoldAlpha)) * Around(FVector::YAxisVector, Up));
		}
	}
	if (Kick > 0.01f)
	{
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const double Swing = FMath::Sin(ActTime * 14.0 + Side * UE_DOUBLE_PI) * Kick;
			Turn(Bones, LegBones[Side][0], Around(FVector::XAxisVector, 24.0 * Swing + 8.0 * Kick));
			Turn(Bones, LegBones[Side][1], Around(FVector::XAxisVector, -20.0 * Kick - 14.0 * Swing));
		}
	}
	if (Sit > 0.01f)
	{
		for (int32 Side = 0; Side < 2; ++Side)
		{
			// Lutut naik turun bergantian mengikuti engkol.
			const double Lift = FMath::Sin(Acting.Crank + Side * UE_DOUBLE_PI) * Acting.Pedal;
			Turn(Bones, LegBones[Side][0], Around(FVector::XAxisVector, (FMath::Lerp(78.0, 52.0, double(Acting.Pedal)) + 26.0 * Lift) * Sit));
			Turn(Bones, LegBones[Side][1], Around(FVector::XAxisVector, -(FMath::Lerp(62.0, 55.0, double(Acting.Pedal)) + 24.0 * Lift) * Sit));
			const int32 Hip = GetBoneIndex(LegBones[Side][0]), Knee = GetBoneIndex(LegBones[Side][1]), Foot = GetBoneIndex(LegBones[Side][2]);
			if (Acting.Feet[Side].IsSet() && Foot != INDEX_NONE)
			{
				const FVector Pole = Bones[Hip].GetLocation() + FVector(Side ? -14.0 : 14.0, 80.0, 10.0);
				Limb(Bones, Hip, Knee, Foot, FMath::Lerp(Bones[Foot].GetLocation(), *Acting.Feet[Side], double(Sit)), Pole);
			}
		}
	}
}

double URdtBody::GetBreath() const
{
	// Menarik napas lebih cepat daripada menghembuskannya, lalu diam sebentar.
	return FMath::Sin(BreathPhase + 0.45 * FMath::Sin(BreathPhase));
}

void URdtBody::Breathe(TArray<FTransform>& Bones) const
{
	const double Air = GetBreath(), Deep = FMath::Lerp(1.0, 2.4, double(Effort));
	Turn(Bones, TEXT("spine_03"), Around(FVector::XAxisVector, 0.55 * Air * Deep));
	Turn(Bones, TEXT("neck_01"), Around(FVector::XAxisVector, -0.40 * Air * Deep));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		// Bahu ikut terangkat. Rumah yang dijunjung hampir tidak ikut, supaya tangannya tidak tampak memompa.
		Turn(Bones, ArmBones[Side][0], Around(FVector::YAxisVector, (Side ? 1.0 : -1.0) * 0.9 * Air * Deep * (1.0 - 0.7 * HoldAlpha)));
	}
	auto Swell = [&](const TCHAR* Name, double Wide)
	{
		if (const int32 Index = GetBoneIndex(Name); Index != INDEX_NONE)
		{
			Bones[Index].SetScale3D(FVector(1.0 - 0.5 * Wide, 1.0 + Wide, 1.0 + Wide));
		}
	};
	Swell(TEXT("spine_04"), 0.012 * Air * Deep + 0.3 * Jelly);
	Swell(TEXT("spine_03"), 0.014 * Air * Deep + 0.6 * Jelly);
	Swell(TEXT("spine_02"), 0.008 * Air * Deep + Jelly);
	Swell(TEXT("spine_01"), Jelly);
}

void URdtBody::Squat(TArray<FTransform>& Bones) const
{
	const bool bUneven = FMath::Abs(Sink) > 0.2 || FMath::Abs(SoleLift[0]) > 0.2 || FMath::Abs(SoleLift[1]) > 0.2;
	if (FMath::Abs(Crouch) < 0.1f && Straddle < 0.1f && FMath::Abs(Shift) < 0.05f && !bUneven)
	{
		return;
	}
	FVector Soles[2];
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const int32 Foot = GetBoneIndex(LegBones[Side][2]);
		if (Foot == INDEX_NONE)
		{
			return;
		}
		Soles[Side] = Bones[Foot].GetLocation() + FVector(Side ? -Straddle : Straddle, 0.0, SoleLift[Side]);
	}
	for (int32 Index = GetBoneIndex(TEXT("pelvis")); Index < Bones.Num(); ++Index)
	{
		Bones[Index].AddToTranslation(FVector(Shift, 0.0, -Crouch - Sink - 0.12 * FMath::Abs(Shift)));
	}
	if (FMath::Abs(Shift) > 0.05f)
	{
		// Pinggul di sisi tumpuan terangkat, lalu pinggang melengkung balik supaya bahunya tetap rata.
		Turn(Bones, TEXT("pelvis"), Around(FVector::YAxisVector, -0.75 * Shift));
		Turn(Bones, TEXT("spine_02"), Around(FVector::YAxisVector, 1.05 * Shift));
		Turn(Bones, TEXT("neck_01"), Around(FVector::YAxisVector, -0.25 * Shift));
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const int32 Hip = GetBoneIndex(LegBones[Side][0]), Knee = GetBoneIndex(LegBones[Side][1]), Foot = GetBoneIndex(LegBones[Side][2]);
		// Lutut menekuk ke depan dan sedikit ke luar, seperti katak.
		const FVector Pole = Bones[Knee].GetLocation() + FVector(Side ? -30.0 : 30.0, 60.0, 0.0);
		Limb(Bones, Hip, Knee, Foot, Soles[Side], Pole);
		if (bUneven)
		{
			// Telapaknya rebah mengikuti permukaan, paling miring 32 derajat.
			const FQuat Tip = FQuat::FindBetweenNormals(FVector::UpVector, SoleUp[Side].GetSafeNormal());
			const double Angle = FMath::RadiansToDegrees(Tip.GetAngle());
			Turn(Bones, LegBones[Side][2], FQuat::Slerp(FQuat::Identity, Tip, Angle > 32.0 ? 32.0 / Angle : 1.0));
		}
	}
}

void URdtBody::Turn(TArray<FTransform>& Bones, const FName& Bone, const FQuat& Rotation) const
{
	const int32 First = GetBoneIndex(Bone);
	if (First == INDEX_NONE)
	{
		return;
	}
	const FReferenceSkeleton& Skeleton = GetSkeletalMeshAsset()->GetRefSkeleton();
	const FVector Pivot = Bones[First].GetLocation();
	TBitArray<> Moved(false, Bones.Num());
	for (int32 Index = First; Index < Bones.Num(); ++Index)
	{
		const int32 Parent = Skeleton.GetParentIndex(Index);
		if (Index == First || (Parent != INDEX_NONE && Moved[Parent]))
		{
			Moved[Index] = true;
			Bones[Index].SetLocation(Pivot + Rotation.RotateVector(Bones[Index].GetLocation() - Pivot));
			Bones[Index].SetRotation(Rotation * Bones[Index].GetRotation());
		}
	}
}

FTransform URdtBody::ToRest(const TArray<FTransform>& Bones) const
{
	static const FName Chest(TEXT("spine_04"));
	const int32 Index = GetBoneIndex(Chest);
	return Index == INDEX_NONE ? FTransform::Identity : Bones[Index].Inverse() * FTransform(GetSkeletalMeshAsset()->GetComposedRefPoseMatrix(Chest));
}

void URdtBody::OpenArm(TArray<FTransform>& Bones, int32 Side)
{
	const int32 A = GetBoneIndex(ArmBones[Side][1]), B = GetBoneIndex(ArmBones[Side][2]), C = GetBoneIndex(ArmBones[Side][3]);
	if (A == INDEX_NONE || B == INDEX_NONE || C == INDEX_NONE)
	{
		return;
	}
	const FTransform Rest = ToRest(Bones);
	const FVector Root = Bones[A].GetLocation(), Elbow = Bones[B].GetLocation() - Root, Wrist = Bones[C].GetLocation() - Root;
	const double Out = Side ? -1.0 : 1.0;
	auto Turned = [Out](const FVector2D& Open) { return Around(FVector::ZAxisVector, -Out * Open.Y) * Around(FVector::YAxisVector, -Out * Open.X); };
	auto Pain = [&](const FQuat& Way)
	{
		const FVector Joint = Root + Way.RotateVector(Elbow), End = Root + Way.RotateVector(Wrist);
		auto Deep = [&](const FVector& Spot, double Thick) { return FMath::Square(FMath::Max(0.0, Thick - Torso.Distance(Rest.TransformPosition(Spot)))); };
		double Sum = Deep(Joint, Torso.Upper) + Deep(End, Torso.Hand);
		for (const double Part : {0.25, 0.5, 0.75})
		{
			Sum += Deep(FMath::Lerp(Joint, End, Part), Torso.Fore);
		}
		return Sum;
	};
	// Lengan yang masuk ke baju dibuka dari bahunya, ke samping atau berputar ke luar, secukupnya. Lekuk sikunya tidak berubah.
	FVector2D Want = FVector2D::ZeroVector;
	if (double Least = Pain(FQuat::Identity); Least > 0.5)
	{
		for (double Lift = 0.0; Lift <= 72.0; Lift += 8.0)
		{
			for (double Yaw = 0.0; Yaw <= 72.0; Yaw += 8.0)
			{
				const double Cost = Pain(Turned(FVector2D(Lift, Yaw))) + 0.004 * (Lift * Lift + Yaw * Yaw);
				if (Cost < Least)
				{
					Least = Cost;
					Want = FVector2D(Lift, Yaw);
				}
			}
		}
	}
	Open[Side] = RdtMath::Ease(Open[Side], Want, ActStep, Want.SizeSquared() > Open[Side].SizeSquared() ? 26.0 : 9.0);
	if (Open[Side].GetMax() > 0.2)
	{
		Turn(Bones, ArmBones[Side][1], Turned(Open[Side]));
	}
}

void URdtBody::MeasureDig(const TArray<FTransform>& Bones)
{
	Dig = 0.0;
	const FTransform Rest = ToRest(Bones);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const int32 B = GetBoneIndex(ArmBones[Side][2]), C = GetBoneIndex(ArmBones[Side][3]);
		if (B == INDEX_NONE || C == INDEX_NONE)
		{
			return;
		}
		const FVector Elbow = Bones[B].GetLocation(), Wrist = Bones[C].GetLocation();
		for (const double Part : {0.15, 0.4, 0.65, 0.9})
		{
			Dig = FMath::Max(Dig, Torso.Fore - Torso.Distance(Rest.TransformPosition(FMath::Lerp(Elbow, Wrist, Part))));
		}
		Dig = FMath::Max(Dig, Torso.Hand - Torso.Distance(Rest.TransformPosition(Wrist)));
	}
}

void URdtBody::Reach(TArray<FTransform>& Bones, int32 Side, const FVector& Target, float Alpha)
{
	const int32 A = GetBoneIndex(ArmBones[Side][1]), B = GetBoneIndex(ArmBones[Side][2]), C = GetBoneIndex(ArmBones[Side][3]);
	if (A == INDEX_NONE || B == INDEX_NONE || C == INDEX_NONE)
	{
		return;
	}
	const double Out = Side ? -1.0 : 1.0;
	// Bahu ikut terangkat saat meraih ke atas, supaya ketiaknya tidak tertarik.
	const double Up = FMath::Max(0.0, (Target - Bones[A].GetLocation()).GetSafeNormal().Z);
	Turn(Bones, ArmBones[Side][0], Around(FVector::YAxisVector, -Out * 38.0 * Up * Alpha));

	FVector Goal = FMath::Lerp(Bones[C].GetLocation(), Target, Alpha);
	const FTransform Rest = ToRest(Bones);
	auto Free = [&](const FVector& Spot) { return Torso.Distance(Rest.TransformPosition(Spot)); };
	// Tangannya tidak boleh masuk badan: didorong keluar lewat jalan terpendek.
	for (int32 Try = 0; Try < 3; ++Try)
	{
		const double Gap = Torso.Hand - Free(Goal);
		if (Gap <= 0.0)
		{
			break;
		}
		constexpr double E = 0.5;
		const FVector Way(Free(Goal + FVector(E, 0.0, 0.0)) - Free(Goal - FVector(E, 0.0, 0.0)), Free(Goal + FVector(0.0, E, 0.0)) - Free(Goal - FVector(0.0, E, 0.0)), Free(Goal + FVector(0.0, 0.0, E)) - Free(Goal - FVector(0.0, 0.0, E)));
		Goal += Way.GetSafeNormal(UE_SMALL_NUMBER, FVector(0.0, 1.0, 0.0)) * Gap;
	}

	// Siku mengarah ke luar dan ke bawah. Kalau di situ lengannya menembus badan, sikunya berputar ke sisi yang kosong.
	const FVector Root = Bones[A].GetLocation(), Default(Out * 60.0, -10.0, -45.0);
	const double Long = FVector::Dist(Root, Bones[B].GetLocation()), Short = FVector::Dist(Bones[B].GetLocation(), Bones[C].GetLocation());
	const FVector Axis = (Goal - Root).GetSafeNormal();
	const double Span = FMath::Clamp(FVector::Dist(Root, Goal), FMath::Abs(Long - Short) + 0.5, Long + Short - 0.1);
	const double Fold = FMath::Clamp((Long * Long + Span * Span - Short * Short) / (2.0 * Long * Span), -1.0, 1.0);
	const FVector Bend = FVector::VectorPlaneProject(Default, Axis).GetSafeNormal();
	auto ElbowAt = [&](double Degrees) { return Root + Axis * (Fold * Long) + Bend.RotateAngleAxis(Degrees, Axis) * (FMath::Sqrt(1.0 - Fold * Fold) * Long); };
	double Best = 0.0, Least = UE_BIG_NUMBER;
	for (double Degrees = -140.0; Degrees <= 140.0; Degrees += 10.0)
	{
		const FVector Elbow = ElbowAt(Degrees);
		double Cost = 0.0004 * Degrees * Degrees + 0.0004 * FMath::Square(Degrees - Swivel[Side]);
		Cost += FMath::Square(FMath::Max(0.0, Torso.Upper - Free(FMath::Lerp(Root, Elbow, 0.75)))) + FMath::Square(FMath::Max(0.0, Torso.Upper - Free(Elbow)));
		for (const double Part : {0.25, 0.5, 0.75})
		{
			Cost += FMath::Square(FMath::Max(0.0, Torso.Fore - Free(FMath::Lerp(Elbow, Goal, Part))));
		}
		if (Cost < Least)
		{
			Least = Cost;
			Best = Degrees;
		}
	}
	Swivel[Side] = RdtMath::Ease(Swivel[Side], Best, ActStep, 14.0);
	const FQuat Forearm = Bones[B].GetRotation();
	Limb(Bones, A, B, C, Goal, Root + (ElbowAt(Swivel[Side]) - Root) * 3.0);
	// Pergelangan ikut lengan bawah, supaya telapaknya tidak menggantung patah.
	Turn(Bones, ArmBones[Side][3], FQuat::Slerp(FQuat::Identity, Bones[B].GetRotation() * Forearm.Inverse(), 0.8 * Alpha));
}

const URdtBody::FHandRest* URdtBody::GetHandRest(int32 Side) const
{
	FHandRest& Rest = HandRest[Side];
	if (Rest.Span > 0.0)
	{
		return &Rest;
	}
	const USkeletalMesh* Shape = GetSkeletalMeshAsset();
	if (!Shape || GetBoneIndex(ArmBones[Side][3]) == INDEX_NONE)
	{
		return nullptr;
	}
	const FTransform Hand(Shape->GetComposedRefPoseMatrix(ArmBones[Side][3]));
	const TCHAR* Names[] = {TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky"), TEXT("thumb")};
	for (int32 Finger = 0; Finger < 5; ++Finger)
	{
		for (int32 Joint = 0; Joint < 3; ++Joint)
		{
			const FName Bone(FString::Printf(TEXT("%s_0%d_%s"), Names[Finger], Joint + 1, Side ? TEXT("r") : TEXT("l")));
			Rest.Joints[Finger][Joint] = GetBoneIndex(Bone);
			if (Rest.Joints[Finger][Joint] == INDEX_NONE)
			{
				return nullptr;
			}
			Rest.Rest[Finger][Joint] = FTransform(Shape->GetComposedRefPoseMatrix(Bone)).GetRelativeTransform(Hand);
		}
	}
	const FVector Middle = Rest.Rest[1][0].GetLocation();
	Rest.Fingers = Middle.GetSafeNormal();
	Rest.Palm = FVector::VectorPlaneProject(FVector::CrossProduct(Middle, Rest.Rest[0][0].GetLocation() - Rest.Rest[3][0].GetLocation()) * (Side ? 1.0 : -1.0), Rest.Fingers).GetSafeNormal();
	Rest.Span = Middle.Size();
	return &Rest;
}

FVector URdtBody::GripFromWrist(const FHandRest& Rest, const FRdtGrip& How) const
{
	// Batang terletak di pangkal jari. Permukaan datar menempel di tengah telapak.
	return Rest.Fingers * Rest.Span * (How.Radius < 0.0 ? 0.75 : 0.95) + Rest.Palm * (1.45 * HandSize + FMath::Max(0.0, How.Radius));
}

FVector URdtBody::GetGripSpot(int32 Side, double Radius) const
{
	const FTransform Hand = GetSocketTransform(ArmBones[Side][3]);
	const FHandRest* Rest = GetHandRest(Side);
	FRdtGrip How;
	How.Radius = Radius;
	return Rest ? Hand.TransformPosition(GripFromWrist(*Rest, How)) : Hand.GetLocation();
}

void URdtBody::Aim(TArray<FTransform>& Bones, int32 Side, const FVector& WantFingers, const FVector& WantPalm, float Alpha) const
{
	const FHandRest* Rest = GetHandRest(Side);
	if (!Rest || Alpha < 0.01f)
	{
		return;
	}
	const int32 Hand = GetBoneIndex(ArmBones[Side][3]), Upper = GetBoneIndex(ArmBones[Side][1]), Lower = GetBoneIndex(ArmBones[Side][2]);
	const FQuat Now = FRotationMatrix::MakeFromXZ(Bones[Hand].GetRotation() * Rest->Fingers, Bones[Hand].GetRotation() * Rest->Palm).ToQuat();
	const FQuat Twirl = FQuat::Slerp(FQuat::Identity, FRotationMatrix::MakeFromXZ(WantFingers, WantPalm).ToQuat() * Now.Inverse(), Alpha);
	Turn(Bones, ArmBones[Side][3], Twirl);

	// Puntirannya dibagi ke lengan atas dan lengan bawah, supaya pergelangannya tidak terpelintir sendirian.
	const FVector Shin = (Bones[Hand].GetLocation() - Bones[Lower].GetLocation()).GetSafeNormal(), Thick = (Bones[Lower].GetLocation() - Bones[Upper].GetLocation()).GetSafeNormal();
	const double Twist = FMath::UnwindRadians(Twirl.GetTwistAngle(Shin));
	Bones[Lower].SetRotation(FQuat(Shin, Twist * 0.66) * Bones[Lower].GetRotation());
	Bones[Upper].SetRotation(FQuat(Thick, Twist * 0.33) * Bones[Upper].GetRotation());
}

void URdtBody::Grip(TArray<FTransform>& Bones, int32 Side, const FVector& Spot, const FRdtGrip& How, float Alpha, float Gripped)
{
	const FHandRest* Rest = GetHandRest(Side);
	const int32 Lower = GetBoneIndex(ArmBones[Side][2]), Hand = GetBoneIndex(ArmBones[Side][3]);
	if (!Rest || Lower == INDEX_NONE)
	{
		Reach(Bones, Side, Spot, Alpha);
		return;
	}
	const FQuat Local = FRotationMatrix::MakeFromXZ(Rest->Fingers, Rest->Palm).ToQuat();
	const FQuat Spun = FQuat(How.Radius < 0.0 ? FVector::ZAxisVector : How.Bar, FMath::DegreesToRadians(How.Radius < 0.0 ? 0.0 : GripSpin[Side]));
	const FVector Fingers = Spun * How.Fingers, Palm = Spun * How.Palm;
	const FQuat Want = FRotationMatrix::MakeFromXZ(Fingers, Palm).ToQuat() * Local.Inverse();
	Reach(Bones, Side, Spot - Want * GripFromWrist(*Rest, How) * Gripped, Alpha);
	const FVector Forearm = (Bones[Hand].GetLocation() - Bones[Lower].GetLocation()).GetSafeNormal();
	Aim(Bones, Side, Fingers, Palm, Alpha * Gripped);
	Fold(Bones, Side, How, Alpha * Gripped);

	if (How.Radius >= 0.0)
	{
		// Batang bisa digenggam dari sudut mana pun, jadi tangannya mencari sudut yang paling searah lengan bawah.
		const FVector Flat = FVector::VectorPlaneProject(Forearm, How.Bar).GetSafeNormal(), Mine = FVector::VectorPlaneProject(How.Fingers, How.Bar).GetSafeNormal();
		const double Off = FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(FVector::CrossProduct(Mine, Flat), How.Bar), FVector::DotProduct(Mine, Flat)));
		// Kalau lengannya hampir searah batang, sudutnya tidak berarti apa-apa.
		const double Across = FMath::SmoothStep(0.35, 0.65, FVector::VectorPlaneProject(Forearm, How.Bar).Size());
		const double Spin = FMath::Clamp(Off - FMath::Clamp(Off, -25.0, 25.0), -65.0, 65.0) * Across;
		GripSpin[Side] = RdtMath::Ease(GripSpin[Side], Spin, double(ActStep), 9.0);
	}
	if (Alpha * Gripped > 0.98f)
	{
		GripMiss[Side] = FVector::Dist(Bones[Hand].TransformPosition(GripFromWrist(*Rest, How)), Spot);
	}
}

void URdtBody::Fold(TArray<FTransform>& Bones, int32 Side, const FRdtGrip& How, float Alpha) const
{
	const FHandRest* Rest = GetHandRest(Side);
	if (!Rest || Alpha < 0.01f)
	{
		return;
	}
	const FTransform Hand = Bones[GetBoneIndex(ArmBones[Side][3])];
	const FVector Fingers = Hand.GetRotation() * Rest->Fingers, Palm = Hand.GetRotation() * Rest->Palm, Hinge = FVector::CrossProduct(Fingers, Palm);
	const bool bBar = How.Radius >= 0.0;
	const FVector Core = Hand.TransformPosition(GripFromWrist(*Rest, How)), Axis = bBar ? How.Bar : Hinge;
	const double Skin = 1.05 * HandSize, Clear = FMath::Max(0.0, How.Radius) + Skin;
	auto Off = [&](const FVector& Spot) { return FVector::VectorPlaneProject(Spot - Core, Axis).Size(); };

	for (int32 Finger = 0; Finger < 5; ++Finger)
	{
		FTransform Now[3];
		for (int32 Joint = 0; Joint < 3; ++Joint)
		{
			Now[Joint] = Rest->Rest[Finger][Joint] * Hand;
		}
		FVector Tip = Now[2].GetLocation() + (Now[2].GetLocation() - Now[1].GetLocation()) * 0.95;
		auto Swing = [&](int32 From, const FQuat& Way)
		{
			const FVector Pivot = Now[From].GetLocation();
			for (int32 Joint = From; Joint < 3; ++Joint)
			{
				Now[Joint].SetLocation(Pivot + Way * (Now[Joint].GetLocation() - Pivot));
				Now[Joint].SetRotation(Way * Now[Joint].GetRotation());
			}
			Tip = Pivot + Way * (Tip - Pivot);
		};
		if (Finger < 4)
		{
			const double Most[] = {92.0, 98.0, 62.0};
			for (int32 Joint = 0; Joint < 3; ++Joint)
			{
				double Bend = Most[Joint] * (How.bVee && Finger < 2 ? 0.05 : How.Curl);
				if (bBar)
				{
					// Tiap ruas menekuk sampai menyentuh batangnya, dari pangkal ke ujung.
					const FVector Pivot = Now[Joint].GetLocation(), End = (Joint < 2 ? Now[Joint + 1].GetLocation() : Tip) - Pivot;
					for (Bend = 0.0; Bend < Most[Joint]; Bend += 5.0)
					{
						const FVector Next = FQuat(Hinge, FMath::DegreesToRadians(Bend + 5.0)) * End;
						if (Off(Pivot + Next) < Clear || Off(Pivot + Next * 0.55) < Clear)
						{
							break;
						}
					}
				}
				Swing(Joint, FQuat(Hinge, FMath::DegreesToRadians(Bend)));
			}
			if (How.bVee && Finger < 2)
			{
				// Kedua jari membuka menjauhi satu sama lain.
				const FVector Apart = (Hand.TransformPosition(Rest->Rest[Finger][0].GetLocation()) - Hand.TransformPosition(Rest->Rest[1 - Finger][0].GetLocation())).GetSafeNormal();
				Swing(0, FQuat(FVector::CrossProduct(Fingers, Apart).GetSafeNormal(), FMath::DegreesToRadians(11.0)));
			}
		}
		else if (bBar || How.Curl > 0.7)
		{
			// Jempol mengunci dari sisi lain batangnya, di dekat telunjuk.
			const FVector Index = (Hand.TransformPosition(Rest->Rest[0][0].GetLocation()) - Hand.TransformPosition(Rest->Rest[3][0].GetLocation())).GetSafeNormal();
			const FVector Goal = Core + (Palm * 0.85 - Fingers * 0.35).GetSafeNormal() * (Clear + 0.4) + Index * 0.9 * HandSize;
			for (int32 Round = 0; Round < 2; ++Round)
			{
				for (int32 Joint = 0; Joint < 3; ++Joint)
				{
					const FVector Pivot = Now[Joint].GetLocation();
					const FQuat Way = FQuat::FindBetweenVectors(Tip - Pivot, Goal - Pivot);
					Swing(Joint, FQuat::Slerp(FQuat::Identity, Way, FMath::Min(1.0, FMath::DegreesToRadians(26.0) / FMath::Max(0.01, Way.GetAngle()))));
				}
			}
		}
		for (int32 Joint = 0; Joint < 3; ++Joint)
		{
			FTransform& Bone = Bones[Rest->Joints[Finger][Joint]];
			FTransform Mixed;
			Mixed.Blend(Bone, Now[Joint], Alpha);
			Bone = Mixed;
		}
	}
}

void URdtBody::RollSleeve(TArray<FTransform>& Bones, int32 Side, float Alpha) const
{
	const int32 Lower = GetBoneIndex(ArmBones[Side][2]), Hand = GetBoneIndex(ArmBones[Side][3]);
	if (Lower == INDEX_NONE || Alpha < 0.01f)
	{
		return;
	}
	const USkeletalMesh* Shape = GetSkeletalMeshAsset();
	const FTransform RestLower(Shape->GetComposedRefPoseMatrix(ArmBones[Side][2]));
	const FVector Along = (Bones[Hand].GetLocation() - Bones[Lower].GetLocation()).GetSafeNormal();
	const double Back[] = {4.0, 15.5};
	for (int32 Part = 0; Part < 2; ++Part)
	{
		if (const int32 Bone = GetBoneIndex(CuffBones[Side][Part]); Bone != INDEX_NONE)
		{
			FTransform Rolled = FTransform(Shape->GetComposedRefPoseMatrix(CuffBones[Side][Part])).GetRelativeTransform(RestLower) * Bones[Lower];
			Rolled.AddToTranslation(-Along * Back[Part]);
			FTransform Mixed;
			Mixed.Blend(Bones[Bone], Rolled, Alpha);
			Bones[Bone] = Mixed;
		}
	}
}

void URdtBody::Grasp(TArray<FTransform>& Bones, int32 Side, float Alpha) const
{
	const int32 Hand = GetBoneIndex(ArmBones[Side][3]), Upper = GetBoneIndex(ArmBones[Side][1]);
	if (Hand == INDEX_NONE || Upper == INDEX_NONE)
	{
		return;
	}
	const double Out = Side ? -1.0 : 1.0;
	// Di atas kepala jarinya menunjuk ke atas. Di depan dada jarinya menunjuk ke depan dan menyangga dari bawah.
	const double Raised = FMath::SmoothStep(-10.0, 25.0, Bones[Hand].GetLocation().Z - Bones[Upper].GetLocation().Z);
	const FVector WantFingers = FMath::Lerp(FVector(-Out * 0.25, 1.0, 0.1), FVector(Out * 0.3, 0.45, 1.0), Raised);
	const FVector WantPalm = FMath::Lerp(FVector(-Out, 0.0, 0.7), FVector(-Out, 0.0, 0.0), Raised);
	Aim(Bones, Side, WantFingers, WantPalm, Alpha);
	FRdtGrip Flat;
	Flat.Curl = 0.22;
	Fold(Bones, Side, Flat, Alpha);
}

void URdtBody::Limb(TArray<FTransform>& Bones, int32 A, int32 B, int32 C, const FVector& Goal, const FVector& Pole) const
{
	const TArray<FTransform> Old = Bones;
	FTransform Root = Old[A], Joint = Old[B], End = Old[C];
	AnimationCore::SolveTwoBoneIK(Root, Joint, End, Pole, Goal, false, 1.0, 1.0);

	TBitArray<> Moved(false, Bones.Num());
	Bones[A] = Root;
	Bones[B] = Joint;
	Bones[C] = End;
	for (const int32 Index : {A, B, C})
	{
		Moved[Index] = true;
	}
	const FReferenceSkeleton& Skeleton = GetSkeletalMeshAsset()->GetRefSkeleton();
	for (int32 Index = A + 1; Index < Bones.Num(); ++Index)
	{
		const int32 Parent = Skeleton.GetParentIndex(Index);
		if (!Moved[Index] && Parent != INDEX_NONE && Moved[Parent])
		{
			Bones[Index] = Old[Index].GetRelativeTransform(Old[Parent]) * Bones[Parent];
			Moved[Index] = true;
		}
	}
}

bool URdtBody::PrepareCloth(USkeletalMesh* Shape, const TArray<FName>& Cloth)
{
#if WITH_EDITOR
	if (!Shape || !Shape->GetImportedModel())
	{
		return false;
	}
	const TArray<FSkeletalMaterial>& Slots = Shape->GetMaterials();
	bool bFound = false;
	{
		FScopedSkeletalMeshPostEditChange Rebuild(Shape);
		for (int32 Lod = 0; Lod < Shape->GetLODNum(); ++Lod)
		{
			// Hanya bentuk yang dilihat dari dekat. Yang jauh cukup dengan arah permukaan biasa.
			const bool bNear = Lod < 2;
			Shape->GetLODInfo(Lod)->bBuildHalfEdgeBuffers = bNear;
			FSkeletalMeshLODModel& Model = Shape->GetImportedModel()->LODModels[Lod];
			for (FSkelMeshSection& Section : Model.Sections)
			{
				Section.bRecomputeTangent = bNear && Slots.IsValidIndex(Section.MaterialIndex) && Cloth.Contains(Slots[Section.MaterialIndex].MaterialSlotName);
				Model.UserSectionsData.FindOrAdd(Section.OriginalDataSectionIndex).bRecomputeTangent = Section.bRecomputeTangent;
				bFound |= Section.bRecomputeTangent;
			}
		}
	}
	return bFound;
#else
	return false;
#endif
}
