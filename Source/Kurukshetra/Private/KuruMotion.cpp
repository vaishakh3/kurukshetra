#include "KuruGameMode.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkinnedAsset.h"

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
