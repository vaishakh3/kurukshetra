#include "KuruGameMode.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkinnedAsset.h"
#include "Engine/SkeletalMesh.h"
#include "AnimationRuntime.h"

void AKuruFigure::AnimateFace(float Dt)
{
	const auto* Mesh = Cast<USkeletalMesh>(Body->GetSkinnedAsset());
	if (!Mesh || Mesh->GetMorphTargets().IsEmpty()) return;
	BlinkIn -= Dt;
	if (BlinkIn <= 0.f) BlinkIn = FMath::FRandRange(2.6f, 6.3f);
	const float Blink = FMath::SmoothStep(.0f, .12f, BlinkIn) * (1.f - FMath::SmoothStep(.14f, .21f, BlinkIn));
	// Quiet consonants and soft voices need more gain than the peaks of a shout.
	const float Level = FMath::Max(VoiceLevel - .006f, 0.f);
	const float Open = .54f * Level / (.073f + Level);
	Jaw = FMath::FInterpTo(Jaw, Open, Dt, Open > Jaw ? 24.f : 16.f);
	PeakJaw = FMath::Max(PeakJaw, Jaw);
	if (Blink < .001f && Jaw < .001f && Body->ActiveMorphTargets.IsEmpty()) return;

	Body->ActiveMorphTargets.Reset();
	Body->MorphTargetWeights.Reset();
	const TMap<FName, float> FaceWeights = {
		{"eyeBlinkLeft", Blink}, {"eyeBlinkRight", Blink},
		{"jawOpen", Jaw}, {"mouthLowerDownLeft", .24f * Jaw}, {"mouthLowerDownRight", .24f * Jaw},
		{"mouthFunnel", .17f * Jaw}, {"browInnerUp", .23f * Jaw}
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
