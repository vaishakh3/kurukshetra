#include "KuruGameMode.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkinnedAsset.h"
#include "Engine/SkeletalMesh.h"
#include "AnimationRuntime.h"
#include "TwoBoneIK.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void AKuruFigure::ReachShoulders(const AKuruFigure& Partner)
{
	if (!Partner.Body) return;
	const auto& Ref = Body->GetSkinnedAsset()->GetRefSkeleton();
	auto& Bones = Body->BoneSpaceTransforms;
	auto Component = [&](int32 I) { return FAnimationRuntime::GetComponentSpaceTransform(Ref, Bones, I); };
	auto Arm = [&](const TCHAR* Suffix, double Sign, float Weight)
	{
		if (Weight <= 0.f) return;
		auto Name = [Suffix](const TCHAR* Stem) { return FName(*(FString(Stem) + Suffix)); };
		const FName Shoulder = Name(TEXT("upperarm_"));
		const int32 Upper = Body->GetBoneIndex(Shoulder);
		const int32 Lower = Body->GetBoneIndex(Name(TEXT("lowerarm_")));
		const int32 Hand = Body->GetBoneIndex(Name(TEXT("hand_")));
		const int32 Middle = Body->GetBoneIndex(Name(TEXT("middle_01_")));
		const int32 Index = Body->GetBoneIndex(Name(TEXT("index_01_")));
		const int32 Pinky = Body->GetBoneIndex(Name(TEXT("pinky_01_")));
		for (int32 I : {Upper, Lower, Hand, Middle, Index, Pinky}) if (!Bones.IsValidIndex(I)) return;
		if (!Partner.Body->DoesSocketExist(Shoulder)) return;

		FTransform A = Component(Upper), B = Component(Lower), C = Component(Hand);
		// Lay the palm across the shoulder, thumb towards the neck. Match the palm,
		// not the wrist, so the fingertips can fold over the front of the shoulder.
		const FVector Palm = Component(Middle).GetLocation() - C.GetLocation();
		const FVector Across = Component(Index).GetLocation() - Component(Pinky).GetLocation();
		const FVector Target = Body->GetComponentTransform().InverseTransformPosition(
			Partner.Body->GetSocketLocation(Shoulder)) + FVector(Sign, 2., Sign > 0 ? 8.2 : 8.5);
		const FQuat Turn = FRotationMatrix::MakeFromXY(FVector(-Sign * .18, 1, -.14), FVector(-Sign, 0, 0)).ToQuat()
			* FRotationMatrix::MakeFromXY(Palm, Across).ToQuat().Inverse();
		const FQuat Wrist = Turn * C.GetRotation();
		const FVector Elbow = A.GetLocation() + FVector(Sign * 22, 4, -32);
		AnimationCore::SolveTwoBoneIK(A, B, C, Elbow, Target - Turn.RotateVector(Palm) * .78, false, 1., 1.);
		auto Blend = [&](int32 I, FQuat Rotation)
		{
			Bones[I].SetRotation(FQuat::Slerp(Bones[I].GetRotation(), Rotation, Weight).GetNormalized());
		};
		Blend(Upper, Component(Ref.GetParentIndex(Upper)).GetRotation().Inverse() * A.GetRotation());
		Blend(Lower, A.GetRotation().Inverse() * B.GetRotation());
		Blend(Hand, B.GetRotation().Inverse() * Wrist);
		for (const TCHAR* Digit : {TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky")})
		{
			for (int32 J : {1, 2, 3})
			{
				const int32 I = Body->GetBoneIndex(*FString::Printf(TEXT("%s_0%d_%s"), Digit, J, Suffix));
				if (!Bones.IsValidIndex(I)) continue;
				const double Curl = J == 1 ? 13. : J == 2 ? 23. : 12.;
				Blend(I, Bones[I].GetRotation() * FQuat(FVector::XAxisVector, -FMath::DegreesToRadians(Curl)));
			}
		}
	};
	Arm(TEXT("r"), -1, FMath::SmoothStep(0.f, .84f, Reach));
	Arm(TEXT("l"), 1, FMath::SmoothStep(.16f, 1.f, Reach));
}

struct FKuruExpression
{
	// Signed channels: knitted/raised brows, narrowed/widened eyes, lowered/lifted lip corners.
	FVector3f Entry, Accent, Exit;
	float AccentAt;

	FVector3f Sample(float T) const
	{
		return T < AccentAt ? FMath::Lerp(Entry, Accent, FMath::SmoothStep(0.f, AccentAt, T))
			: FMath::Lerp(Accent, Exit, FMath::SmoothStep(AccentAt, 1.f, T));
	}
};

static const FKuruExpression* ExpressionFor(const FString& Line)
{
	const FVector3f Quiet(0, 0, 0), Warm(.08f, -.17f, .13f), Grief(.64f, -.23f, -.54f);
	const FVector3f Alarm(.51f, .54f, -.29f), Resolve(-.36f, -.26f, -.24f);
	const FVector3f Hurt(.33f, -.18f, -.56f), Anger(-.68f, -.44f, -.66f);
	static const TMap<FString, FKuruExpression> Performances = {
		{TEXT("D01.Board.Krishna.02"), {Quiet, Warm, Quiet, .66f}},
		{TEXT("D01.Between.Arjuna.Bhishma"), {Alarm, Grief, Hurt, .54f}},
		{TEXT("D01.Between.Arjuna.Shalya"), {Quiet, Alarm, Hurt, .43f}},
		{TEXT("D01.Crisis.Arjuna.01"), {Hurt, Alarm, Grief, .59f}},
		{TEXT("D01.Crisis.Krishna.Seen"), {Resolve, Hurt, Quiet, .35f}},
		{TEXT("D01.Teaching.Arjuna.Why"), {Grief, Resolve, Hurt, .67f}},
		{TEXT("D01.Teaching.Krishna.Devotion"), {Quiet, Warm, Quiet, .79f}},
		{TEXT("D01.Teaching.Arjuna.Stands"), {Hurt, Quiet, Resolve, .43f}},
		{TEXT("D01.Vastness.Arjuna.01"), {Alarm, Grief, Quiet, .59f}},
		{TEXT("D02.Wind.Arjuna.Mend"), {Resolve, Alarm, Warm, .35f}},
		{TEXT("D02.Wind.Arjuna.Wrong2"), {Resolve, Hurt, Quiet, .41f}},
		{TEXT("D02.Turn.Krishna.Choice"), {Quiet, Hurt, Resolve, .37f}},
		{TEXT("D03.Down.Arjuna.02"), {Quiet, Alarm, Resolve, .44f}},
		{TEXT("D03.Down.Arjuna.04"), {Alarm, Hurt, Alarm, .45f}},
		{TEXT("D03.Down.Arjuna.Held"), {Resolve, Alarm, Hurt, .48f}},
		{TEXT("D03.Down.Arjuna.Spoke"), {Alarm, Resolve, Grief, .49f}},
		{TEXT("D03.Down.Krishna.Spoke"), {Resolve, Anger, Resolve, .32f}},
		{TEXT("D03.Down.Krishna.Stop"), {Anger, Hurt, Resolve, .63f}},
		{TEXT("D03.Down.Krishna.Promise"), {Resolve, Anger, Hurt, .41f}},
		{TEXT("D03.Down.Arjuna.Promise"), {Hurt, Resolve, Quiet, .53f}},
		{TEXT("D03.Down.Krishna.Back"), {Hurt, Quiet, Warm, .62f}},
		{TEXT("D10.Turn.Arjuna.01"), {Resolve, Grief, Hurt, .57f}},
		{TEXT("D10.Turn.Arjuna.Gesture"), {Hurt, Warm, Grief, .52f}},
		{TEXT("D10.Close.Arjuna.Sat"), {Grief, Warm, Hurt, .61f}},
		{TEXT("D10.Close.Arjuna.Stood"), {Hurt, Grief, Resolve, .52f}},
		{TEXT("D14.Close.Arjuna.02"), {Resolve, Anger, Grief, .49f}},
		{TEXT("D14.Close.Arjuna.03"), {Hurt, Grief, Quiet, .64f}},
		{TEXT("D14.Close.Krishna.04"), {Resolve, Alarm, Anger, .42f}},
		{TEXT("D14.Close.Krishna.08"), {Resolve, Quiet, Hurt, .38f}}
	};
	return Performances.Find(Line);
}

void AKuruFigure::BeginSpeech(const FString& Line)
{
	static const TMap<FString, FString> Tracks = []
	{
		TMap<FString, FString> Result;
		TArray<FString> Rows;
		FFileHelper::LoadFileToStringArray(Rows, *(FPaths::ProjectContentDir() / TEXT("Kurukshetra/Speech.txt")));
		for (const FString& Row : Rows)
		{
			TArray<FString> Parts;
			Row.ParseIntoArrayWS(Parts);
			if (Parts.Num() == 3) Result.Add(Parts[0], MoveTemp(Parts[2]));
		}
		return Result;
	}();
	MouthTrack = Tracks.FindRef(Line);
	Expression = ExpressionFor(Line);
	VoiceProgress = -1.f;
	VoiceLevel = PeakJaw = PeakRound = PeakPress = PeakExpression = 0.f;
	TimedSamples = 0;
}

void AKuruFigure::EndSpeech()
{
	MouthTrack.Reset();
	Expression = nullptr;
	VoiceProgress = -1.f;
	VoiceLevel = 0.f;
}

void AKuruFigure::AnimateFace(float Dt)
{
	const auto* Mesh = Cast<USkeletalMesh>(Body->GetSkinnedAsset());
	if (!Mesh || Mesh->GetMorphTargets().IsEmpty()) return;
	BlinkIn -= Dt;
	if (BlinkIn <= 0.f) BlinkIn = FMath::FRandRange(2.6f, 6.3f);
	const float Blink = FMath::SmoothStep(.0f, .12f, BlinkIn) * (1.f - FMath::SmoothStep(.14f, .21f, BlinkIn));
	// Quiet consonants and soft voices need more gain than the peaks of a shout.
	const float Level = FMath::Max(VoiceLevel - .006f, 0.f);
	const float Energy = Level / (.073f + Level);
	float Open = .54f * Energy, Rounded = 0.f, Closed = 0.f, Wide = 0.f;
	if (VoiceProgress >= 0.f && !MouthTrack.IsEmpty())
	{
		// Lead the sound by two 20 ms samples to allow for lip travel.
		const int32 Index = FMath::FloorToInt(VoiceProgress * MouthTrack.Len()) + 2;
		const TCHAR Cue = MouthTrack.IsValidIndex(Index) ? MouthTrack[Index] : '-';
		const float Strength = .65f + .52f * Energy;
		switch (Cue)
		{
		case 'M': Open = 0.f; Closed = .42f; break;
		case 'F': Open = .05f; Closed = .14f; break;
		case 'O': Open = .31f; Rounded = .55f; break;
		case 'U': Open = .14f; Rounded = .76f; break;
		case 'A': Open = .43f; break;
		case 'E': Open = .23f; Wide = .22f; break;
		case 'S': Open = .07f; Wide = .12f; break;
		case 'R': Open = .18f; Rounded = .28f; break;
		case 'T': Open = .14f; break;
		default: Open = 0.f; break;
		}
		Open *= Strength;
		++TimedSamples;
	}
	Jaw = FMath::FInterpTo(Jaw, Open, Dt, Closed > 0.f ? 40.f : 24.f);
	Round = FMath::FInterpTo(Round, Rounded, Dt, 22.f);
	Press = FMath::FInterpTo(Press, Closed, Dt, 32.f);
	Spread = FMath::FInterpTo(Spread, Wide, Dt, 22.f);
	const FVector3f Target = Expression ? Expression->Sample(VoiceProgress) : FVector3f::ZeroVector;
	ExpressionPose = FMath::Lerp(ExpressionPose, Target, 1.f - FMath::Exp(-10.f * Dt));
	Brow = FMath::FInterpTo(Brow, .12f * Energy, Dt, 6.f);
	PeakRound = FMath::Max(PeakRound, Round);
	PeakPress = FMath::Max(PeakPress, Press);
	PeakExpression = FMath::Max(PeakExpression, ExpressionPose.Size());
	if (Blink + Jaw + Round + Press + Spread + Brow + ExpressionPose.Size() < .001f &&
		Body->ActiveMorphTargets.Num() == (Portrait.IsNone() ? 0 : 1)) return;

	if (LowerTeeth.IsValid())
	{
		auto OpenAt = [&](float Angle)
		{
			const FQuat Rotation(FVector::XAxisVector, -Angle);
			return FTransform(Rotation, JawHinge - Rotation.RotateVector(JawHinge)) * OralBind;
		};
		LowerTeeth->SetRelativeTransform(OpenAt(.34f * Jaw));
		if (Tongue.IsValid()) Tongue->SetRelativeTransform(OpenAt(.26f * Jaw));
		if (Jaw >= .2f && PeakJaw < .2f && Tongue.IsValid() && FParse::Param(FCommandLine::Get(), TEXT("KuruAuto")))
		{
			const FQuat Rest = OralBind.GetRotation();
			UE_LOG(LogTemp, Display, TEXT("KURU jaw %s opening %.3f lower %.3f tongue %.3f"),
				*Mesh->GetPathName(), Jaw,
				Rest.AngularDistance(LowerTeeth->GetRelativeRotation().Quaternion()),
				Rest.AngularDistance(Tongue->GetRelativeRotation().Quaternion()));
		}
	}
	PeakJaw = FMath::Max(PeakJaw, Jaw);
	Body->ActiveMorphTargets.Reset();
	Body->MorphTargetWeights.Reset();
	const float Ridge = Brow + ExpressionPose.X;
	const float Knit = FMath::Max(0.f, -Ridge);
	const float WideEyes = FMath::Max(0.f, ExpressionPose.Y) * (1.f - Blink);
	const float Squint = FMath::Max(0.f, -ExpressionPose.Y) * (1.f - Blink);
	const float Corners = ExpressionPose.Z * (1.f - Round) * (1.f - Press) + Spread;
	const float Smile = FMath::Max(0.f, Corners), Frown = FMath::Max(0.f, -Corners);
	TMap<FName, float> FaceWeights = {
		{"eyeBlinkLeft", Blink}, {"eyeBlinkRight", Blink},
		{"eyeWideLeft", WideEyes}, {"eyeWideRight", WideEyes},
		{"eyeSquintLeft", Squint}, {"eyeSquintRight", Squint},
		{"browDownLeft", Knit}, {"browDownRight", Knit}, {"browInnerUp", FMath::Max(0.f, Ridge)},
		{"jawOpen", Jaw}, {"mouthLowerDownLeft", .24f * Jaw}, {"mouthLowerDownRight", .24f * Jaw},
		{"mouthFunnel", .65f * Round}, {"mouthPucker", .52f * Round},
		{"mouthPressLeft", Press}, {"mouthPressRight", Press},
		{"mouthSmileLeft", Smile}, {"mouthSmileRight", Smile},
		{"mouthFrownLeft", Frown}, {"mouthFrownRight", Frown}
	};
	if (!Portrait.IsNone()) FaceWeights.Add(Portrait, 1.f);
	FAnimationRuntime::AppendActiveMorphTargets(Mesh, FaceWeights, Body->ActiveMorphTargets, Body->MorphTargetWeights);
	Body->MarkRenderDynamicDataDirty();
}

void AKuruFigure::BeginClip(const TCHAR* Name)
{
	const FString Path = FString::Printf(TEXT("/Game/Kuru/Motion/%s.%s"), Name, Name);
	Clip = LoadObject<UAnimSequence>(nullptr, *Path);
	if (!Clip || !Body || Clip->GetSkeleton() != Body->GetSkinnedAsset()->GetSkeleton())
	{
		UE_LOG(LogTemp, Error, TEXT("KURU cannot play %s on %s"), Name, *GetName());
		Clip = nullptr;
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("KURU motion %s %.2f s"), Name, Clip->GetPlayLength());
	SampleClip(0.f);
}

void AKuruFigure::SampleClip(float Seconds)
{
	if (!Clip) return;
	const FReferenceSkeleton& Ref = Body->GetSkinnedAsset()->GetRefSkeleton();
	const FReferenceSkeleton& Rig = Clip->GetSkeleton()->GetReferenceSkeleton();
	for (int32 i = 0; i < Body->BoneSpaceTransforms.Num(); ++i)
	{
		auto& Bone = Body->BoneSpaceTransforms[i];
		Bone = Ref.GetRefBonePose()[i];
		const int32 Index = Rig.FindBoneIndex(Ref.GetBoneName(i));
		if (Index != INDEX_NONE)
			Clip->GetBoneTransform(Bone, FSkeletonPoseBoneIndex(Index), FMath::Clamp(Seconds, 0.f, Clip->GetPlayLength()), false);
	}
	Body->RefreshBoneTransforms();
	Body->UpdateChildTransforms();
	Body->MarkRenderDynamicDataDirty();
}

void AKuruFigure::EndClip()
{
	Clip = nullptr;
	RefreshPose();
}
