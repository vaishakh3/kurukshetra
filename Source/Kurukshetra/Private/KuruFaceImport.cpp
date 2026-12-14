#if WITH_EDITOR
#include "Engine/SkeletalMesh.h"
#include "HAL/IConsoleManager.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "SkeletalMeshAttributes.h"

namespace
{
// Interchange combines clothing and skin in a different order for each character.
// Match in bind space rather than relying on the original glTF vertex numbers.
FIntVector Cell(const FVector3f& P)
{
	return FIntVector(FMath::RoundToInt(P.X*100), FMath::RoundToInt(P.Y*100), FMath::RoundToInt(P.Z*100));
}

void ImportFace(const TArray<FString>& Args)
{
	if (Args.Num() != 1 || !FName::IsValidXName(Args[0], INVALID_OBJECTNAME_CHARACTERS)) return;
	const FString& Actor = Args[0];
	auto* Mesh = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("/Game/Kuru/%s/base_Root.base_Root"), *Actor));
	TArray<FString> Lines;
	if (!Mesh || !Mesh->GetMeshDescription(0) ||
		!FFileHelper::LoadFileToStringArray(Lines, *(FPaths::ProjectIntermediateDir() / TEXT("KuruGlb") / (Actor + TEXT(".face")))))
	{
		UE_LOG(LogTemp, Error, TEXT("KURU_FACE missing base or shape data: %s"), *Actor);
		return;
	}
	FMeshDescription& Description = *Mesh->GetMeshDescription(0);
	FSkeletalMeshAttributes Attr(Description);
	auto Positions = Attr.GetVertexPositions();
	TMultiMap<FIntVector,FVertexID> Lookup;
	for (FVertexID Id : Description.Vertices().GetElementIDs()) Lookup.Add(Cell(Positions[Id]), Id);
	TMap<FName,TMap<FVertexID,FVector3f>> Shapes;
	int32 Missed = 0;
	for (const FString& Line : Lines)
	{
		TArray<FString> Parts;
		Line.ParseIntoArrayWS(Parts);
		if (Parts.Num() != 7) { ++Missed; continue; }
		const FVector3f P(FCString::Atof(*Parts[1]), FCString::Atof(*Parts[2]), FCString::Atof(*Parts[3]));
		const FVector3f D(FCString::Atof(*Parts[4]), FCString::Atof(*Parts[5]), FCString::Atof(*Parts[6]));
		auto& Shape = Shapes.FindOrAdd(FName(*Parts[0]));
		bool bFound = false;
		const FIntVector Centre = Cell(P);
		for (int32 X=-1; X<=1; ++X)
		for (int32 Y=-1; Y<=1; ++Y)
		for (int32 Z=-1; Z<=1; ++Z)
		{
			const FIntVector Key = Centre + FIntVector(X,Y,Z);
			for (auto It = Lookup.CreateConstKeyIterator(Key); It; ++It)
			{
				if (!Positions[It.Value()].Equals(P, .001f)) continue;
				Shape.Add(It.Value(), D);
				bFound = true;
			}
		}
		if (!bFound) ++Missed;
	}
	if (Missed || Shapes.Num() < 3)
	{
		UE_LOG(LogTemp, Error, TEXT("KURU_FACE %s: %d/%d vertices unmatched, %d shapes"), *Actor, Missed, Lines.Num(), Shapes.Num());
		return;
	}
	Mesh->PreEditChange(nullptr);
	for (const auto& Shape : Shapes)
	{
		if (Attr.GetMorphTargetNames().Contains(Shape.Key)) Attr.UnregisterMorphTargetAttribute(Shape.Key);
		Attr.RegisterMorphTargetAttribute(Shape.Key, false);
		auto Deltas = Attr.GetVertexMorphPositionDelta(Shape.Key);
		for (const auto& Vertex : Shape.Value) Deltas[Vertex.Key] = Vertex.Value;
	}
	Mesh->CommitMeshDescription(0);
	Mesh->PostEditChange();
	UE_LOG(LogTemp, Display, TEXT("KURU_FACE %s: %d shapes, %d deltas"), *Actor, Shapes.Num(), Lines.Num());
}

FAutoConsoleCommand FaceCommand(TEXT("Kuru.ImportFace"), TEXT("Restore glTF facial shapes after importing a cast member"),
	FConsoleCommandWithArgsDelegate::CreateStatic(ImportFace));
}
#endif
