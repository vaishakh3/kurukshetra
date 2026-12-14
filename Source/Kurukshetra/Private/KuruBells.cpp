#include "KuruGameMode.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
UStaticMeshComponent* HandProp(AKuruFigure* Owner, const TCHAR* Path, UMaterialInterface* Material)
{
	auto* Mesh = LoadObject<UStaticMesh>(nullptr, Path);
	if (!Mesh || !Material)
	{
		UE_LOG(LogTemp, Error, TEXT("KURU missing hand prop or material: %s"), Path);
		return nullptr;
	}
	auto* Part = NewObject<UStaticMeshComponent>(Owner);
	Part->SetStaticMesh(Mesh);
	Part->SetMaterial(0, Material);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetMobility(EComponentMobility::Movable);
	Part->RegisterComponent();
	return Part;
}

UMaterialInstanceDynamic* RedThread(AKuruFigure* Owner)
{
	auto* Red = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Flat.M_Flat")), Owner);
	if (Red) Red->SetVectorParameterValue(TEXT("Color"), FLinearColor(.38f,.012f,.006f));
	return Red;
}
}

void AKuruFigure::HoldBell()
{
	if (!Body || Bell.IsValid()) return;
	Bell = HandProp(this, TEXT("/Game/Kuru/ila_bell/ila_bell.ila_bell"),
		LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Hall/M_BellMetal.M_BellMetal")));
	auto* Red = RedThread(this);
	LeftThread = HandProp(this, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), Red);
	RightThread = HandProp(this, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), Red);
	if (!Bell.IsValid() || !LeftThread.IsValid() || !RightThread.IsValid())
	{
		PutAwayBell();
		return;
	}
	RefreshPose();
	UpdateBell();
}

void AKuruFigure::PoseGrip()
{
	// Finger flexion is local to each knuckle, so the pinch survives wrist gestures.
	auto Bend = [this](FName Joint, double Curl, double Splay = 0.)
	{
		const int32 Index = Body->GetBoneIndex(Joint);
		if (!Body->BoneSpaceTransforms.IsValidIndex(Index)) return;
		FTransform& Bone = Body->BoneSpaceTransforms[Index];
		const FQuat Delta = FQuat(FVector::XAxisVector, -FMath::DegreesToRadians(Curl))
			* FQuat(FVector::YAxisVector, -FMath::DegreesToRadians(Splay));
		Bone.SetRotation((Bone.GetRotation() * Delta).GetNormalized());
	};
	if (Bell.IsValid())
	{
		Bend("thumb_01_l", 25, -7); Bend("thumb_02_l", 11); Bend("thumb_03_l", 3);
		Bend("thumb_01_r", 25, 7); Bend("thumb_02_r", 11); Bend("thumb_03_r", 3);
		Bend("index_01_l", 33); Bend("index_02_l", 42); Bend("index_03_l", 20);
		Bend("index_01_r", 33); Bend("index_02_r", 42); Bend("index_03_r", 20);
		Bend("middle_01_r", 18); Bend("middle_02_r", 28); Bend("middle_03_r", 13);
		Bend("ring_01_r", 24); Bend("ring_02_r", 32); Bend("ring_03_r", 17);
		Bend("pinky_01_r", 30); Bend("pinky_02_r", 38); Bend("pinky_03_r", 22);
	}
	else
	{
		Bend("thumb_01_l", 18); Bend("thumb_02_l", 9);
		Bend("index_01_l", 20); Bend("index_02_l", 34); Bend("index_03_l", 12);
	}
	Bend("middle_01_l", 13); Bend("middle_02_l", 21); Bend("middle_03_l", 10);
	Bend("ring_01_l", 18); Bend("ring_02_l", 29); Bend("ring_03_l", 14);
	Bend("pinky_01_l", 22); Bend("pinky_02_l", 35); Bend("pinky_03_l", 18);
}

void AKuruFigure::UpdateBell()
{
	if (!Bell.IsValid() || !LeftThread.IsValid() || !RightThread.IsValid()) return;
	auto Pinch = [this](FName Index, FName Thumb)
	{
		const FVector Pad(0, .1, 1.25);
		return (Body->GetSocketTransform(Index).TransformPosition(Pad)
			+ Body->GetSocketTransform(Thumb).TransformPosition(Pad)) * .5;
	};
	const FVector Left = Pinch("index_03_l", "thumb_03_l");
	const FVector Right = Pinch("index_03_r", "thumb_03_r");
	// As she pulls her hands apart the thread draws taut and the bell rises.
	const double Drop = FMath::Clamp(15. - FVector::Distance(Left, Right)*.32, 2., 10.);
	const FVector Eye = FMath::Lerp(Left, Right, .42) - FVector(0, 0, Drop);
	Bell->SetWorldLocationAndRotation(Eye, FRotator(0, -FMath::RadiansToDegrees(YawRad), 6*FMath::Sin(5*Sway)));
	auto Stretch = [Eye](UStaticMeshComponent* Strand, const FVector& Tip)
	{
		const FVector Delta = Tip - Eye;
		Strand->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(Delta).ToQuat(),
			(Tip + Eye)*.5, FVector(.003, .003, Delta.Size()*.01)));
	};
	Stretch(LeftThread.Get(), Left);
	Stretch(RightThread.Get(), Right);
}

void AKuruFigure::PutAwayBell()
{
	for (auto Part : {Bell, LeftThread, RightThread})
		if (Part.IsValid()) Part->DestroyComponent();
}

UStaticMeshComponent* AKuruFigure::WrapLeftHand(bool bThread)
{
	if (!Body || !Body->DoesSocketExist(TEXT("middle_01_l"))) return nullptr;
	auto* Wrap = HandProp(this, bThread ? TEXT("/Game/Kuru/thread_turn/thread_turn.thread_turn")
		: TEXT("/Game/Kuru/double_turn/double_turn.double_turn"),
		bThread ? RedThread(this) : LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/chariot/Chariot_Leather.Chariot_Leather")));
	if (!Wrap) return nullptr;
	const FVector Wrist = Body->GetSocketLocation(TEXT("hand_l"));
	const FVector Palm = Body->GetSocketLocation(TEXT("middle_01_l")) - Wrist;
	const FVector Width = Body->GetSocketLocation(TEXT("index_01_l")) - Body->GetSocketLocation(TEXT("pinky_01_l"));
	Wrap->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZX(Palm, Width).ToQuat(),
		Wrist + Palm*.68, FVector(Width.Size()/6.5, Palm.Size()/10., Palm.Size()/10.)));
	Wrap->AttachToComponent(Body, FAttachmentTransformRules::KeepWorldTransform, TEXT("hand_l"));
	if (!bThread) LeftRein = Wrap;
	return Wrap;
}
