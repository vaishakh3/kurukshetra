#include "KuruGameMode.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#if WITH_EDITOR
#include "HAL/IConsoleManager.h"
#include "MeshDescription.h"
#endif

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

UMaterialInstanceDynamic* RedThread(AActor* Owner)
{
	auto* Red = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Flat.M_Flat")), Owner);
	if (Red) Red->SetVectorParameterValue(TEXT("Color"), FLinearColor(.38f,.012f,.006f));
	return Red;
}

// The baked rope runs between six posts, in centimetres relative to the camp.
const FVector RopeCentre(1020, 26090, 141.2);
const FVector AlongRope(FMath::Cos(.25), -FMath::Sin(.25), 0);

#if WITH_EDITOR
// The cone silhouettes share a mesh with the brass on the standards.
void SeparateBells()
{
	auto* Source = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Kuru/world_d01/World_072_mat1.World_072_mat1"));
	auto* Brass = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Kuru/world_d01/StandardBrass.StandardBrass"));
	if (!Source || !Brass || !Source->GetMeshDescription(0)) return;
	FMeshDescription Part = *Source->GetMeshDescription(0);
	const auto Positions = Part.GetVertexPositions();
	TArray<FTriangleID> Cones;
	for (FTriangleID Id : Part.Triangles().GetElementIDs())
	{
		bool bCone = true;
		for (FVertexID Vertex : Part.GetTriangleVertices(Id))
		{
			const FVector Offset = FVector(Positions[Vertex]) - RopeCentre;
			const double Along = FVector::DotProduct(Offset, AlongRope);
			if (FMath::Abs(Along) > 600 || (Offset - Along*AlongRope).Size2D() > 4 ||
				Offset.Z < -33 || Offset.Z > -25) bCone = false;
		}
		if (bCone) Cones.Add(Id);
	}
	if (Cones.Num() != 22*16)
	{
		UE_LOG(LogTemp, Error, TEXT("KURU_BELLS expected 352 cone triangles, found %d"), Cones.Num());
		return;
	}
	Part.DeleteTriangles(Cones);
	FElementIDRemappings Remap;
	Part.Compact(Remap);
	Brass->PreEditChange(nullptr);
	Brass->CreateMeshDescription(0, MoveTemp(Part));
	Brass->CommitMeshDescription(0);
	Brass->PostEditChange();
}
FAutoConsoleCommand BellCommand(TEXT("Kuru.SeparateBells"), TEXT("Keep only the standard fittings in StandardBrass"),
	FConsoleCommandDelegate::CreateStatic(SeparateBells));
#endif
}

void AKuruGameMode::HangBells(float WorldYaw)
{
	auto* Metal = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Hall/M_BellMetal.M_BellMetal"));
	auto* Bell = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Kuru/ila_bell/ila_bell.ila_bell"));
	auto* Strand = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	auto* Line = GetWorld()->SpawnActor<AActor>();
	auto* Red = RedThread(Line);
	if (!Bell || !Metal || !Strand || !Red)
	{
		UE_LOG(LogTemp, Error, TEXT("KURU missing camp bell assets"));
		Line->Destroy();
		return;
	}
	auto Batch = [Line, WorldYaw](UStaticMesh* Asset, UMaterialInterface* Mat)
	{
		auto* Mesh = NewObject<UInstancedStaticMeshComponent>(Line);
		if (Line->GetRootComponent()) Mesh->SetupAttachment(Line->GetRootComponent());
		else
		{
			Line->SetRootComponent(Mesh);
			Mesh->SetWorldRotation(FRotator(0, WorldYaw, 0));
		}
		Mesh->SetMobility(EComponentMobility::Static);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetStaticMesh(Asset);
		Mesh->SetMaterial(0, Mat);
		return Mesh;
	};
	auto* Bells = Batch(Bell, Metal);
	auto* Ties = Batch(Strand, Red);
	FRandomStream Rng(711);
	for (int32 i = 0; i < 22; ++i)
	{
		const double Scale = Rng.FRandRange(.83f, 1.23f);
		const double Drop = Rng.FRandRange(18.f, 34.f);
		double X = -560 + i * 52 + Rng.FRandRange(-13.f, 13.f);
		const double Post = 240*FMath::RoundToInt((X+600)/240) - 600;
		if (FMath::Abs(X-Post) < 16) X = Post + (X < Post ? -16 : 16);
		const FVector Knot = RopeCentre + AlongRope*X;
		const FVector Eye = Knot - FVector(0,0,Drop);
		Bells->AddInstance(FTransform(FRotator(0, Rng.FRandRange(-50.f, 50.f), 0), Eye, FVector(Scale)));
		Ties->AddInstance(FTransform(FQuat::Identity, (Knot+Eye)*.5, FVector(.005,.005,Drop*.01)));
		Ties->AddInstance(FTransform(FRotationMatrix::MakeFromZ(AlongRope).ToQuat(), Knot, FVector(.039,.039,.014)));
	}
	Bells->RegisterComponent();
	Ties->RegisterComponent();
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
