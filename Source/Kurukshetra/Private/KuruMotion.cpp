#include "KuruGameMode.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkinnedAsset.h"
#include "Engine/SkeletalMesh.h"
#include "AnimationRuntime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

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
	VoiceProgress = -1.f;
	VoiceLevel = PeakJaw = 0.f;
	TimedSamples = 0;
}

void AKuruFigure::EndSpeech()
{
	MouthTrack.Reset();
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
	Brow = FMath::FInterpTo(Brow, .18f * Energy, Dt, 6.f);
	PeakJaw = FMath::Max(PeakJaw, Jaw);
	if (Blink + Jaw + Round + Press + Spread + Brow < .001f && Body->ActiveMorphTargets.IsEmpty()) return;

	Body->ActiveMorphTargets.Reset();
	Body->MorphTargetWeights.Reset();
	const TMap<FName, float> FaceWeights = {
		{"eyeBlinkLeft", Blink}, {"eyeBlinkRight", Blink},
		{"jawOpen", Jaw}, {"mouthLowerDownLeft", .24f * Jaw}, {"mouthLowerDownRight", .24f * Jaw},
		{"mouthFunnel", .65f * Round}, {"mouthPucker", .52f * Round},
		{"mouthPressLeft", Press}, {"mouthPressRight", Press},
		{"mouthSmileLeft", Spread}, {"mouthSmileRight", Spread}, {"browInnerUp", Brow}
	};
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
