#include "KuruGameMode.h"
#include "Misc/ConfigCacheIni.h"
#include "KuruOverlay.h"
#include "kuru/Exchange.h"
#include "KuruPoses.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/WorldSettings.h"
#include "EngineUtils.h"
#include "UObject/UObjectIterator.h"
#include "Components/ModelComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/DecalComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Sound/SoundWave.h"
#include "UnrealClient.h"
#include "Widgets/SWeakWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogKuru, Log, All);

// ---------- figures ----------
AKuruFigure::AKuruFigure()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AKuruFigure::Build(const FString& Asset)
{
	FAssetRegistryModule& Reg = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FAssetData> Found;
	Reg.Get().GetAssetsByPath(FName(*(TEXT("/Game/Kuru/") + Asset)), Found, true);
	TArray<UStaticMeshComponent*> Loose;
	for (const FAssetData& A : Found)
	{
		if (A.AssetClassPath != USkeletalMesh::StaticClass()->GetClassPathName() && A.AssetClassPath != UStaticMesh::StaticClass()->GetClassPathName()) continue;
		UObject* Obj = A.GetAsset();
		if (USkeletalMesh* Sk = Cast<USkeletalMesh>(Obj))
		{
			if (Body) continue;
			Body = NewObject<UPoseableMeshComponent>(this);
			Body->SetSkinnedAssetAndUpdate(Sk); Body->SetupAttachment(RootComponent); Body->RegisterComponent();
			Body->SetRelativeRotation(FRotator(0, MeshYaw, 0));
			++NumMeshes;
		}
		else if (UStaticMesh* St = Cast<UStaticMesh>(Obj))
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
			C->SetMobility(EComponentMobility::Movable);
			C->SetStaticMesh(St); C->SetupAttachment(RootComponent); C->RegisterComponent();
			C->SetRelativeRotation(FRotator(0, MeshYaw, 0));
			if (Asset == TEXT("chariot") && St->GetName().StartsWith(TEXT("Wheel"))) Wheels.Add(C);
			Loose.Add(C); ++NumMeshes;
		}
	}
	if (Body)
	{
		// eyes, lashes and teeth are exported unskinned; carry them on the head
		// their vertices are in the body's own space, so the offset from the head bone is the inverse of its rest transform
		const FReferenceSkeleton& Ref = Body->GetSkinnedAsset()->GetRefSkeleton();
		FTransform Head = FTransform::Identity;
		for (int32 i = Ref.FindBoneIndex(TEXT("head")); i >= 0; i = Ref.GetParentIndex(i)) Head = Head * Ref.GetRefBonePose()[i];
		const int32 HeadAt = Ref.FindBoneIndex(TEXT("head"));
		RestHead = Head.GetLocation().Z * 0.01f;
		const TArray<FMatrix44f>& Inv = Body->GetSkinnedAsset()->GetRefBasesInvMatrix();
		const FTransform Bind = Inv.IsValidIndex(HeadAt) ? FTransform(FMatrix(Inv[HeadAt])) : Head.Inverse();
		UStaticMeshComponent* Teeth = nullptr;
		bool bHasUpper = false;
		for (UStaticMeshComponent* C : Loose)
		{
			const FString Name = C->GetStaticMesh()->GetName();
			if (Name == TEXT("KrishnaMala") || Name == TEXT("KrishnaChain"))
			{
				const int32 Chest = Ref.FindBoneIndex(TEXT("spine_03"));
				if (!Inv.IsValidIndex(Chest)) { C->DestroyComponent(); --NumMeshes; continue; }
				C->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, TEXT("spine_03"));
				C->SetRelativeTransform(FTransform(FMatrix(Inv[Chest])));
				continue;
			}
			C->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, TEXT("head"));
			C->SetRelativeTransform(Bind);
			if (Name == TEXT("KuruLower")) LowerTeeth = C;
			else if (Name == TEXT("KuruUpper")) bHasUpper = true;
			else if (Name.Contains(TEXT("teeth_base"))) Teeth = C;
			else if (Name.Contains(TEXT("tongue01"))) Tongue = C;
			else if (Name.Contains(TEXT("high-poly"))) EyeZ = C->GetStaticMesh()->GetBounds().Origin.Z * .01f;
		}
		if (Teeth && LowerTeeth.IsValid() && bHasUpper)
		{
			OralBind = Bind;
			const auto Bounds = Teeth->GetStaticMesh()->GetBounds();
			JawHinge = Bounds.Origin + FVector(0, Bounds.BoxExtent.Y - 9., 4.2);
			Teeth->DestroyComponent();
			--NumMeshes;
		}
		else LowerTeeth.Reset();
		Sway = FMath::FRand() * 10.f;
		BlinkIn = FMath::FRandRange(.6f, 4.8f);
		Tick(0.f);
	}
	UE_LOG(LogKuru, Display, TEXT("KURU figure %s: %d assets, %d meshes, %d bones"), *Asset, Found.Num(), NumMeshes, Body ? Body->GetNumBones() : 0);
}

void AKuruFigure::Pose(const TMap<FName, FVector>& Offsets)
{
	if (!Body) return;
	const FReferenceSkeleton& Ref = Body->GetSkinnedAsset()->GetRefSkeleton();
	const int32 N = FMath::Min(Body->BoneSpaceTransforms.Num(), Ref.GetNum());
	TArray<FQuat> World; World.SetNum(N);
	// parents come first in the bone list: each offset turns the bone in the figure's own space, after its parents have moved
	for (int32 i = 0; i < N; ++i)
	{
		const int32 Parent = Ref.GetParentIndex(i);
		const FQuat Up = Parent >= 0 ? World[Parent] : FQuat::Identity;
		World[i] = Up * Ref.GetRefBonePose()[i].GetRotation();
		if (const FVector* E = Offsets.Find(Ref.GetBoneName(i)))
		{
			// browser axes (x right, y up, z forward) are Unreal's (X, Z, Y) here; the handedness flip negates the angles
			const FQuat D = FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-E->X)) * FQuat(FVector::ZAxisVector, FMath::DegreesToRadians(-E->Y)) * FQuat(FVector::YAxisVector, FMath::DegreesToRadians(-E->Z));
			World[i] = D * World[i];
		}
		Body->BoneSpaceTransforms[i].SetRotation((Up.Inverse() * World[i]).GetNormalized());
	}
	if (Bell.IsValid() || LeftRein.IsValid()) PoseGrip();
	if (Reach > 0.f && ShoulderPartner.IsValid()) ReachShoulders(*ShoulderPartner);
	Body->RefreshBoneTransforms(); Body->UpdateChildTransforms();
	Body->MarkRenderDynamicDataDirty();
}

void AKuruFigure::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bHorse) { HorseTick(Dt); return; }
	if (bElephant) { ElephantTick(Dt); return; }
	if (!Body) return;
	if (IsHidden() && !WalkTo && Speed <= 0.2f) return;
	if (WalkTo)
	{
		FVector2D D = *WalkTo - Pos;
		if (D.Size() <= FMath::Max(.25f, WalkSpeed * Dt))
		{
			Pos = *WalkTo;
			WalkTo.Reset();
			Speed = 0.f;
			Apply();
		}
		else { D.Normalize(); Pos += D * WalkSpeed * Dt; Speed = WalkSpeed; YawRad += FMath::FindDeltaAngleRadians(YawRad, FMath::Atan2(D.X, D.Y)) * FMath::Min(1.f, Dt * 8.f); Apply(); }
	}
	RefreshPose(Dt);
	if (Bell.IsValid()) UpdateBell();
	AnimateFace(Dt);
}

namespace
{
// One leg and its opposite arm. Contact, load, pass, lift and recovery, at eighths of a stride.
struct FStepKey
{
	float Hip, Knee, Sole, Shoulder, Elbow, Height;
};

constexpr FStepKey WalkKeys[] = {
	{-27,  6, -12, -19, -31, -4.6f},
	{-22, 16,   0, -14, -26, -3.4f},
	{ -4,  8,   0,  -2, -21,  0},
	{  9, 10,   4,  13, -15, -1.6f},
	{ 16, 18,  28,  20, -13, -4.6f},
	{ -2, 53,  45,  14, -16, -3.4f},
	{-24, 55,  21,   1, -23,  0},
	{-33, 30,   2, -14, -31, -1.6f},
};
constexpr FStepKey RunKeys[] = {
	{-31, 19,  -5, -34, -64, -5},
	{-22, 39,   0, -12, -58, -6},
	{ 13, 22,  22,  23, -46, -1},
	{ 26, 31,  59,  38, -43,  3},
	{  6, 88,  72,  29, -46, -5},
	{-32, 99,  38,  13, -56, -6},
	{-56, 77,   9, -17, -66, -1},
	{-49, 38,  -7, -36, -70,  3},
};

FStepKey StepAt(float Frame, float Run)
{
	const int32 I = FMath::FloorToInt(Frame);
	const float T = Frame - I;
	auto Curve = [=](float FStepKey::* Channel)
	{
		auto Value = [=](int32 Index)
		{
			return FMath::Lerp(WalkKeys[Index & 7].*Channel, RunKeys[Index & 7].*Channel, Run);
		};
		const float A = Value(I), B = Value(I+1);
		return FMath::CubicInterp(A, .5f*(B-Value(I-1)), B, .5f*(Value(I+2)-A), T);
	};
	return {Curve(&FStepKey::Hip), Curve(&FStepKey::Knee), Curve(&FStepKey::Sole),
		Curve(&FStepKey::Shoulder), Curve(&FStepKey::Elbow), Curve(&FStepKey::Height)};
}
}

void AKuruFigure::RefreshPose(float Dt)
{
	if (Clip) return;
	Sway += Dt;
	const float Br = FMath::Sin(Sway * 1.3f), Sw = FMath::Sin(Sway * 0.31f);
	const TMap<FName, TMap<FName, FVector>>& T = KuruPoses();
	TMap<FName, FVector> P = T[FName("stand")];
	if (const TMap<FName, FVector>* Over = T.Find(PoseName)) for (const auto& KV : *Over) P.Add(KV.Key, KV.Value);
	// breath and a slow weight shift over whatever pose is held
	auto Offset = [&P](FName Bone) -> FVector& { return P.FindOrAdd(Bone, FVector::ZeroVector); };
	Offset("spine_02") += FVector(Br * 1.4f, Sw * 1.5f, 0);
	Offset("spine_03") += FVector(Br * 1.2f, 0, 0);
	if (PoseName == FName("stand")) Offset("pelvis") += FVector(0, 0, Sw * 2.2f);
	FVector Shift = FVector::ZeroVector;
	if (Speed > 0.2f)
	{
		const float Size = FMath::Clamp(RestHead / 1.55f, .65f, 1.35f);
		const float Rate = Speed / (Size * FMath::Max(.5f, float(GetActorScale3D().X)));
		const float Run = FMath::SmoothStep(2.2f, 3.9f, Rate);
		const float Length = FMath::Clamp(Rate / 1.45f, .32f, 1.f);
		const float Advance = Dt * Rate * 8.f / (Length * FMath::Lerp(1.53f,2.48f,Run));
		Stride = FMath::Fmod(Stride + (PoseName == "retreat" ? 8.f - Advance : Advance), 8.f);
		const FStepKey L = StepAt(Stride,Run), R = StepAt(Stride+4.f,Run);
		const float Lean = FMath::Sin(Stride * PI/4.f), Twist = FMath::Cos(Stride * PI/4.f);
		const bool bCarry = PoseName == "spear" || PoseName == "discus";
		const FVector Shoulder = bCarry ? P["upperarm_r"] + FVector(Lean*4, 0, Twist*2) : FVector(L.Shoulder * Length, 0, 38);
		const FVector Elbow = bCarry ? P["lowerarm_r"] + FVector(-Lean*3, 0, 0) : FVector(L.Elbow, 0, 0);
		P = {
			{"thigh_l", FVector(L.Hip * Length, 0, 0)}, {"thigh_r", FVector(R.Hip * Length, 0, 0)},
			{"calf_l", FVector(L.Knee * Length, 0, 0)}, {"calf_r", FVector(R.Knee * Length, 0, 0)},
			{"foot_l", FVector((L.Sole-L.Hip-L.Knee) * Length, 0, 0)},
			{"foot_r", FVector((R.Sole-R.Hip-R.Knee) * Length, 0, 0)},
			{"upperarm_l", FVector(R.Shoulder * Length, 0, -38)}, {"upperarm_r", Shoulder},
			{"lowerarm_l", FVector(R.Elbow, 0, 0)}, {"lowerarm_r", Elbow},
			{"pelvis", FVector(0, Twist * 4, Lean * 2)},
			{"spine_01", FVector(3+Run*9, -Twist * 5, -Lean * 3)},
			{"spine_03", FVector(1, -Twist * (4+Run*4), 0)},
			{"head", FVector(-Run*8, Twist * (4+Run*3), Lean)}
		};
		Shift = FVector(-Lean*(2.5f-Run), 0, L.Height * Length) * (Size * Length);
	}
	else
	{
		Offset("head") += HeadOffset;
		if (PoseName == "restrain")
		{
			// The driver's shoulders sit below Arjuna's; keep the gesture clear of both faces.
			Offset("upperarm_l").X += 21.f;
			Offset("upperarm_r").X += 18.f;
			Offset("lowerarm_l").X += 6.f;
			Offset("lowerarm_r").X += 8.f;
		}
		if (Gesture) ApplyGesture(P);
		if (LeftRein.IsValid() && PoseName == "sit")
		{
			Offset("lowerarm_l").X -= 35.f;
			Offset("lowerarm_r").X -= 21.f;
		}
		if (PoseName == "sit" && !HeadOffset.IsNearlyZero())
		{
			Offset("lowerarm_l") += FVector(-19, 8, 0);
			Offset("lowerarm_r") += FVector(-23, -6, 0);
		}
	}
	// Keep the inside arms linked even while the walking cycle drives the outside arms.
	if (PoseName == "carrying")
	{
		Offset("upperarm_r") = FVector(28, 0, -23);
		Offset("lowerarm_r") = FVector(-4, 34, -28);
		Offset("spine_02").Z += 6;
	}
	else if (PoseName == "leaning")
	{
		Offset("upperarm_l") = FVector(16, 20, 78);
		Offset("lowerarm_l") = FVector(36, -21, -66);
		Offset("spine_02") += FVector(9, 0, -6);
		Offset("head").X += 12;
	}
	if (PoseName == "lamp")
	{
		P.Add("upperarm_l", FVector(-4,0,-34));
		P.Add("lowerarm_l", FVector(-68,0,-8));
		P.Add("hand_l", FVector(-15,0,-58));
		Offset("head").X += 6.f;
	}
	// On the first frame after a cut, show the assigned pose, not the bind pose.
	const float K = Dt == 0.f || Speed > 0.2f ? 1.f : FMath::Min(1.f, Dt * 7.f);
	for (auto& KV : Cur) if (!P.Contains(KV.Key)) P.Add(KV.Key, FVector::ZeroVector);
	for (const auto& KV : P)
	{
		FVector& C = Cur.FindOrAdd(KV.Key, FVector::ZeroVector);
		C = FMath::Lerp(C, KV.Value, Sway > Dt * 1.5f ? K : 1.f);
	}
	if (Body && Body->BoneSpaceTransforms.Num())
	{
		const FVector Rest = Body->GetSkinnedAsset()->GetRefSkeleton().GetRefBonePose()[0].GetTranslation();
		auto& Root = Body->BoneSpaceTransforms[0];
		Root.SetTranslation(FMath::Lerp(Root.GetTranslation(), Rest + Shift, double(K)));
	}
	Pose(Cur);
}

void AKuruFigure::HorseTick(float Dt)
{
	Sway += Dt; TMap<FName, FVector>& A = Cur; const float S = Speed, C2 = 2.f * PI;
	auto Set = [&A](const TCHAR* B, float X, float Y = 0.f) { A.Add(FName(B), FVector(X, Y, 0)); };
	if (S > 0.2f)
	{
		const float K = FMath::Min(1.f, S / 9.f), W = FMath::Min(1.f, S / 2.5f); const bool Gal = K > 0.5f;
		Phase += Dt * (5.f + S * 0.9f); const float Ph = Phase / C2, Duty = Gal ? 0.34f : 0.46f;
		const float F[3] = { Gal ? -36.f : -20.f, Gal ? 28.f : 17.f, Gal ? 66.f : 58.f }, Hd[3] = { Gal ? -32.f : -17.f, Gal ? 26.f : 16.f, Gal ? 46.f : 40.f };
		auto Leg = [&](const TCHAR* SideName, bool Front, float Offs)
		{
			float U = FMath::Fmod(Ph - Offs, 1.f); if (U < 0) U += 1.f;
			const float* V = Front ? F : Hd; float Sw, Fold = 0.f;
			if (U < Duty) Sw = V[0] + (V[1] - V[0]) * (U / Duty);
			else { const float T = (U - Duty) / (1.f - Duty), E = T * T * (3.f - 2.f * T); Sw = V[1] + (V[0] - V[1]) * E; Fold = (Gal ? (T < 0.78f ? FMath::Pow(FMath::Sin(PI * T / 0.78f), 1.4f) : 0.f) : FMath::Sin(PI * FMath::Pow(T, 0.8f))) * V[2]; }
			Sw *= W; Fold *= W; const FString Sd(SideName);
			if (Front) { Set(*(TEXT("b_fthigh") + Sd), Sw * 0.22f); Set(*(TEXT("b_fknee") + Sd), Sw * 0.8f); Set(*(TEXT("b_ffet") + Sd), Fold); Set(*(TEXT("b_fhoof") + Sd), Fold * 0.45f); }
			else { Set(*(TEXT("b_hstifle") + Sd), Sw); Set(*(TEXT("b_hhock") + Sd), Fold * 0.5f); Set(*(TEXT("b_hfet") + Sd), -Fold * 0.95f); Set(*(TEXT("b_hhoof") + Sd), Fold * 0.7f); }
		};
		Leg(TEXT("L"), true, Gal ? 0.36f : 0.f); Leg(TEXT("R"), true, Gal ? 0.48f : 0.5f); Leg(TEXT("L"), false, Gal ? 0.f : 0.5f); Leg(TEXT("R"), false, Gal ? 0.10f : 0.f);
		if (Gal)
		{
			const float Fx = FMath::Cos(C2 * (Ph - 0.9f));
			Set(TEXT("b_belly"), 5 * Fx); Set(TEXT("b_chest"), -4 * Fx); Set(TEXT("b_hthighL"), -7 * Fx); Set(TEXT("b_hthighR"), -7 * Fx);
			Set(TEXT("b_neck1"), 10 + 9 * FMath::Sin(C2 * (Ph - 0.40f))); Set(TEXT("b_neck2"), 4 * FMath::Sin(C2 * (Ph - 0.46f))); Set(TEXT("b_head"), -5 - 6 * FMath::Sin(C2 * (Ph - 0.40f)));
			Set(TEXT("b_tail1"), 34, FMath::Sin(Sway * 3) * 6); Set(TEXT("b_tail2"), 18 + 6 * FMath::Sin(C2 * Ph));
			Dy = 0.02f + 0.06f * FMath::Max(0.f, FMath::Sin(C2 * (Ph - 0.66f)));
		}
		else
		{
			for (const TCHAR* B : { TEXT("b_belly"), TEXT("b_chest"), TEXT("b_hthighL"), TEXT("b_hthighR"), TEXT("b_neck2"), TEXT("b_head") }) Set(B, 0);
			Set(TEXT("b_neck1"), 3 * W * FMath::Sin(C2 * 2 * Ph)); Set(TEXT("b_tail1"), 12 * W); Set(TEXT("b_tail2"), 6 * W, FMath::Sin(Sway * 3) * 8);
			Dy = 0.03f * W * FMath::Abs(FMath::Sin(C2 * Ph + 0.6f));
		}
	}
	else
	{
		// settle out of the stride; a standing horse nods, shifts and swishes its tail
		for (auto& KV : A) KV.Value.X *= FMath::Max(0.f, 1.f - Dt * 8.f);
		const float N = FMath::Sin(Sway * 0.5f + Off * 6);
		Set(TEXT("b_neck1"), N * 4 + (N > 0.9f ? 14 : 0), FMath::Sin(Sway * 0.31f + Off * 9) * 6); Set(TEXT("b_tail2"), 0, FMath::Sin(Sway * 1.7f + Off * 5) * 14); Set(TEXT("b_head"), FMath::Sin(Sway * 0.9f + Off * 3) * 4);
		if (Off > 0.6f) Set(TEXT("b_hhockL"), FMath::Max(0.f, FMath::Sin(Sway * 0.4f)) * 10);
		Dy = 0.f;
	}
	Pose(A);
}

void AKuruFigure::ElephantTick(float Dt)
{
	Sway += Dt; TMap<FName, FVector>& A = Cur; A.Reset();
	auto Ez = [](float T) { return T * T * (3 - 2 * T); };
	RearK += (Rear - RearK) * FMath::Min(1.f, Dt * 3.4f); FallK = FMath::Clamp(FallK + (bFall ? Dt / 1.5f : -Dt), 0.f, 1.f); SwingK += (Swing - SwingK) * FMath::Min(1.f, Dt * 5.f);
	const float Sc = GetActorScale3D().X;
	if (WalkTo && !bFall)
	{
		FVector2D D = *WalkTo - Pos; const float L = D.Size();
		if (L < 0.4f) { WalkTo.Reset(); Speed = 0.f; }
		else { D /= L; Pos += D * FMath::Min(L, WalkSpeed * Dt); Speed = WalkSpeed; YawRad += FMath::FindDeltaAngleRadians(YawRad, FMath::Atan2(D.X, D.Y)) * FMath::Min(1.f, Dt * 1.6f); }
	}
	else Speed = 0.f;
	const float S = bFall ? 0.f : Speed, K = FMath::Min(1.f, S / 5.f), F = Ez(FallK), R = RearK;
	float Lift = 0.f;
	if (S > 0.1f)
	{
		Phase += Dt * (1.5f + S * 0.75f) / Sc; const float Amp = 13 + 13 * K;
		auto Leg = [&](const TCHAR* Pre, const TCHAR* Sd, float O)
		{
			const float P = Phase + O, Sn = FMath::Sin(P), Up = FMath::Max(0.f, FMath::Cos(P)), Fr = Pre[0] == 'f' ? 1.f : -1.f; const FString B = FString(TEXT("b_")) + Pre;
			A.Add(FName(*(B + TEXT("thigh") + Sd)), FVector(Sn * Amp, 0, 0)); A.Add(FName(*(B + TEXT("knee") + Sd)), FVector(Fr * Up * Amp * 1.5f, 0, 0)); A.Add(FName(*(B + TEXT("foot") + Sd)), FVector(-Fr * Up * Amp * 0.6f, 0, 0));
		};
		Leg(TEXT("h"), TEXT("L"), 0); Leg(TEXT("f"), TEXT("L"), -1.2f); Leg(TEXT("h"), TEXT("R"), PI); Leg(TEXT("f"), TEXT("R"), PI - 1.2f);
		Lift = FMath::Abs(FMath::Sin(Phase)) * 0.04f * (1 + K); A.Add("b_hip", FVector(0, 0, FMath::Sin(Phase) * 2.2f)); A.Add("b_chest", FVector(0, 0, -FMath::Sin(Phase - 1.2f) * 2.2f));
	}
	const float W = Sway + Off * 7, Nod = S > 0.1f ? FMath::Sin(Phase * 2) * 2.5f : 0.f;
	A.Add("b_neck", FVector(Nod - R * 16 + SwingK * 10, FMath::Sin(W * 0.33f) * 5 + SwingK * Side * 22, SwingK * Side * 10)); A.Add("b_head", FVector(FMath::Sin(W * 0.5f) * 3 - R * 26 - SwingK * 14, FMath::Sin(W * 0.27f) * 4 + SwingK * Side * 16, 0));
	const float Flap = FMath::Pow(FMath::Max(0.f, FMath::Sin(W * 1.1f)), 3.f) * 26 + K * 12 + R * 30; A.Add("b_earL", FVector(0, Flap, 0)); A.Add("b_earR", FVector(0, -Flap, 0));
	for (int32 i = 1; i <= 5; ++i) A.Add(FName(*FString::Printf(TEXT("b_trunk%d"), i)), FVector(-R * (22 + i * 9) + FMath::Sin(W * 0.8f - i * 0.5f) * (3 + i) + K * i * 3 - SwingK * i * 7, FMath::Sin(W * 0.47f - i * 0.6f) * (3 + i * 2.2f) * (1 - R) + SwingK * Side * i * 5, 0));
	A.Add("b_tail1", FVector(0, FMath::Sin(W * 1.9f) * 16, 0)); A.Add("b_tail2", FVector(0, FMath::Sin(W * 1.9f - 0.6f) * 18, 0));
	float Rx = -R * 0.42f, Rz = 0.f;
	if (R > 0.02f && F <= 0.f) { A.Add("b_fthighL", FVector(-R * 48, 0, 0)); A.Add("b_fthighR", FVector(-R * 34, 0, 0)); A.Add("b_fkneeL", FVector(R * 70, 0, 0)); A.Add("b_fkneeR", FVector(R * 52, 0, 0)); A.Add("b_hthighL", FVector(R * 20, 0, 0)); A.Add("b_hthighR", FVector(R * 20, 0, 0)); A.Add("b_hkneeL", FVector(-R * 14, 0, 0)); A.Add("b_hkneeR", FVector(-R * 14, 0, 0)); Lift += R * 0.5f * Sc; }
	if (F > 0.f)
	{
		// the forehand buckles first, then the weight goes over
		const float Kn = Ez(FMath::Min(1.f, FallK * 2.2f)), Ro = Ez(FMath::Max(0.f, FallK * 1.7f - 0.7f));
		A.Add("b_fthighL", FVector(-Kn * 40, 0, 0)); A.Add("b_fthighR", FVector(-Kn * 46, 0, 0)); A.Add("b_fkneeL", FVector(Kn * 110, 0, 0)); A.Add("b_fkneeR", FVector(Kn * 118, 0, 0)); A.Add("b_hthighL", FVector(-Ro * 30, 0, 0)); A.Add("b_hthighR", FVector(-Ro * 36, 0, 0)); A.Add("b_hkneeL", FVector(Ro * 62, 0, 0)); A.Add("b_hkneeR", FVector(Ro * 70, 0, 0));
		A.Add("b_neck", FVector(Kn * 18, 0, Ro * Side * 14)); A.Add("b_head", FVector(Kn * 14, 0, 0)); Rx = Kn * 0.16f * (1 - Ro); Rz = Side * Ro * 1.32f; Lift = -Kn * 0.55f * Sc + Ro * 0.75f * Sc;
	}
	Dy = Lift; Apply();
	if (Body) Body->SetRelativeRotation(FQuat(FRotator(0, MeshYaw, 0)) * FQuat(FVector::XAxisVector, -Rx) * FQuat(FVector::YAxisVector, -Rz));
	if (Rider)
	{
		if (FallK > 0.6f) { if (Rider->Dy > 0.f) { Rider->Pos = Pos + FVector2D(FMath::Cos(YawRad), -FMath::Sin(YawRad)) * (-Side * 3.4f); Rider->Dy = -0.8f; Rider->SetPose("slumpGround"); Rider->Apply(); } }
		else { Rider->Pos = Pos - FVector2D(FMath::Sin(YawRad), FMath::Cos(YawRad)) * 0.15f * Sc; Rider->YawRad = YawRad; Rider->Dy = Lift + (3.16f + R * 0.5f) * Sc - 0.5f - FallK * 1.2f; Rider->Apply(); }
	}
	Pose(A);
}

// Tint every material whose name contains Slot (the cast's shared cloth slots: Cast_Upper, Cast_Lower, Cast_Wrap...), as the browser build's role table does.
void AKuruFigure::Dress(const TCHAR* Slot, uint32 Hex, float Glow)
{
	const FLinearColor C = FLinearColor::FromSRGBColor(FColor((Hex >> 16) & 255, (Hex >> 8) & 255, Hex & 255));
	TInlineComponentArray<UMeshComponent*> Meshes(this);
	for (UMeshComponent* M : Meshes) for (int32 i = 0; i < M->GetNumMaterials(); ++i)
	{
		UMaterialInterface* Mi = M->GetMaterial(i); if (!Mi || !Mi->GetName().Contains(Slot)) continue;
		UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(Mi); if (!D) D = M->CreateAndSetMaterialInstanceDynamic(i);
		if (!D) continue;
		if (Glow > 0.f) { D->SetVectorParameterValue(TEXT("EmissiveFactor"), C); D->SetScalarParameterValue(TEXT("EmissiveStrength"), Glow); } else D->SetVectorParameterValue(TEXT("BaseColorFactor"), C);
	}
}

void AKuruFigure::Drop() { for (TWeakObjectPtr<UStaticMeshComponent>& C : Given) if (C.IsValid()) C->DestroyComponent(); Given.Reset(); }
void AKuruFigure::Give(float Length, float Radius, FLinearColor Colour, float At)
{
	if (!Body) return;
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	C->SetupAttachment(Body, TEXT("hand_r")); C->RegisterComponent();
	Given.Add(C);
	// the pole runs along the forearm's cross axis, gripped a third of the way up
	C->SetRelativeScale3D(FVector(Radius * 2.f, Radius * 2.f, Length)); C->SetRelativeLocation(FVector(0, 0, At >= 0.f ? At * 100.f : Length * 18.f));
	if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Flat.M_Flat")), C)) { Mat->SetVectorParameterValue(TEXT("Color"), Colour); C->SetMaterial(0, Mat); }
}

void AKuruFigure::Apply()
{
	if (!Wheels.IsEmpty())
	{
		const FVector2D Forward(FMath::Sin(YawRad), FMath::Cos(YawRad));
		const FVector2D Delta = Pos - FVector2D(GetActorLocation()) * .01;
		if (!Delta.IsNearlyZero() && Delta.SizeSquared() < 36.)
		{
			const double Radius = .72 * GetActorScale3D().X;
			WheelTravel = FMath::Fmod(WheelTravel + FVector2D::DotProduct(Delta, Forward) / Radius, 2. * PI);
			const FQuat Bind = FRotator(0, MeshYaw, 0).Quaternion();
			const FQuat Spin(FVector::RightVector, WheelTravel);
			for (const auto& Wheel : Wheels)
			{
				if (!Wheel.IsValid()) continue;
				// glTF bakes the axle offset into the vertices of both rim and spokes.
				const FVector Hub = Bind.RotateVector(Wheel->GetStaticMesh()->GetBounds().Origin);
				Wheel->SetRelativeLocationAndRotation(Hub - Spin.RotateVector(Hub), Spin * Bind);
			}
		}
	}
	// a man who is down lies on his back on the ground, not upright with his arms out
	const bool bLaid = PoseName == FName("lie");
	SetActorLocationAndRotation(FVector(Pos.X * 100.f, Pos.Y * 100.f, (AKuruGameMode::Ground(Pos.X, Pos.Y) + Dy + (bLaid ? 0.16f : 0.f)) * 100.f), FRotator(0.f, 90.f - FMath::RadiansToDegrees(YawRad), bLaid ? -90.f : Roll));
}

// hides or shows the parts of the body drawn with a named material, such as a diadem
void AKuruFigure::ShowSlot(const TCHAR* Slot, bool bShow)
{
	if (!Body) return;
	const TArray<FName> Names = Body->GetMaterialSlotNames();
	for (int32 i = 0; i < Names.Num(); ++i) if (Names[i].ToString().Contains(Slot)) Body->ShowMaterialSection(i, 0, bShow, 0);
}

FVector AKuruFigure::Eye() const { return FVector(Pos.X, AKuruGameMode::Ground(Pos.X, Pos.Y) + Dy + (EyeZ > 0.f ? EyeZ * GetActorScale3D().Z : Height * 0.9f), Pos.Y); }
FVector AKuruFigure::Head() const { return FVector(Pos.X, AKuruGameMode::Ground(Pos.X, Pos.Y) + Dy + Height * 0.93f, Pos.Y); }   // browser units: x, up, z

// ---------- game ----------
float AKuruGameMode::Ground(float X, float Z)
{
	auto Sm = [](float A, float B, float V) { const float T = FMath::Clamp((V - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); };
	const float ChannelX = -176.f - 22.f * Sm(90, 20, Z) + 5.f * FMath::Sin(Z * 0.09f);
	float H = FMath::Sin(X * 0.021f + 1.3f) * FMath::Cos(Z * 0.017f) * 0.7f + FMath::Sin(X * 0.07f + Z * 0.05f) * 0.16f + FMath::Sin(Z * 0.11f - X * 0.03f) * 0.09f;
	H -= 1.6f * Sm(-90, -150, X) * Sm(190, 130, Z);
	H -= 2.3f * Sm(118, 100, Z) * Sm(-4, 10, Z) * Sm(6.5f, 2.0f, FMath::Abs(X - ChannelX));
	H *= Sm(40, 90, FMath::Sqrt(X * X + (Z - 240) * (Z - 240))) * 0.85f + 0.15f;
	return H;
}

AKuruGameMode::AKuruGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr;
}

static const FKey KuruPad[] = {
	EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right,
	EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Right,
	EKeys::Gamepad_RightTrigger, EKeys::Gamepad_RightShoulder
};

static FVector2D Stick(const APlayerController* PC, const FKey& X, const FKey& Y)
{
	const FVector2D V(PC->GetInputAnalogKeyState(X), PC->GetInputAnalogKeyState(Y));
	constexpr double Dead = .18;
	return V.GetSafeNormal() * FMath::Clamp((V.Size() - Dead) / (1. - Dead), 0., 1.);
}

static const FKey* KuruBindable(int32& N);

FKey AKuruGameMode::PadFor(const FKey& Key) const
{
	int32 N;
	const FKey* Keys = KuruBindable(N);
	for (int32 i = 0; i < N; ++i) if (Key == Keys[i]) return Bound(KuruPad[i]);
	return FKey();
}

static const TCHAR* PadLabel(const FKey& Pad)
{
	static const TCHAR* Labels[] = { TEXT("D-Up"), TEXT("D-Down"), TEXT("D-Left"), TEXT("D-Right"),
		TEXT("A"), TEXT("X"), TEXT("B"), TEXT("RT"), TEXT("RB") };
	static_assert(UE_ARRAY_COUNT(Labels) == UE_ARRAY_COUNT(KuruPad));
	for (int32 i = 0; i < UE_ARRAY_COUNT(KuruPad); ++i) if (KuruPad[i] == Pad) return Labels[i];
	if (Pad == EKeys::Gamepad_FaceButton_Top) return TEXT("Y");
	if (Pad == EKeys::Gamepad_LeftTrigger) return TEXT("LT");
	if (Pad == EKeys::Gamepad_LeftShoulder) return TEXT("LB");
	if (Pad == EKeys::Gamepad_LeftThumbstick) return TEXT("L3");
	if (Pad == EKeys::Gamepad_RightThumbstick) return TEXT("R3");
	return nullptr;
}

FString AKuruGameMode::KeyName(const FKey& Key) const
{
	if (bPadHints)
	{
		if (Key == EKeys::Escape) return TEXT("Start");
		if (const TCHAR* Label = PadLabel(PadFor(Key))) return Label;
	}
	return Bound(Key).GetDisplayName(false).ToString();
}

void AKuruGameMode::UpdateInputDevice()
{
	const auto* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;
	bool Pad = bPadHints;
	if (Pad)
	{
		int32 N;
		const FKey* Keys = KuruBindable(N);
		for (int32 i = 0; i < N; ++i) if (PC->WasInputKeyJustPressed(Bound(Keys[i]))) Pad = false;
		float X, Y;
		PC->GetInputMouseDelta(X, Y);
		if (X || Y || PC->WasInputKeyJustPressed(EKeys::Enter) || PC->WasInputKeyJustPressed(EKeys::Escape)) Pad = false;
	}
	if (PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)
		|| !Stick(PC, EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY).IsNearlyZero()
		|| !Stick(PC, EKeys::Gamepad_RightX, EKeys::Gamepad_RightY).IsNearlyZero()) Pad = true;
	for (const FKey& K : KuruPad) if (PC->WasInputKeyJustPressed(Bound(K))) Pad = true;
	if (Pad == bPadHints) return;
	bPadHints = Pad;
	if (Overlay) Overlay->SetActKey(KeyName(EKeys::E));
}

bool AKuruGameMode::Pressed(const FKey& Key) const
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return false;
	if (PC->WasInputKeyJustPressed(Bound(Key))) return true;
	const FKey Pad = PadFor(Key);
	return Pad.IsValid() && PC->WasInputKeyJustPressed(Pad);
}

// the keys a player may move: each is known by its default, and kept between sessions
static const FKey* KuruBindable(int32& N)
{
	static const FKey Ks[] = { EKeys::W, EKeys::S, EKeys::A, EKeys::D, EKeys::E, EKeys::SpaceBar, EKeys::LeftShift, EKeys::F, EKeys::Tab };
	static_assert(UE_ARRAY_COUNT(Ks) == UE_ARRAY_COUNT(KuruPad));
	N = UE_ARRAY_COUNT(Ks);
	return Ks;
}
static const TCHAR* KuruBindNames[] = { TEXT("Menu.KeyFwd"), TEXT("Menu.KeyBack"), TEXT("Menu.KeyLeft"), TEXT("Menu.KeyRight"), TEXT("Menu.KeyAct"), TEXT("Menu.KeyBrace"), TEXT("Menu.KeyStep"), TEXT("Menu.KeyLoose"), TEXT("Menu.KeyView") };
static FKey KuruAnyKey(const APlayerController* PC)
{
	TArray<FKey> All; EKeys::GetAllKeys(All);
	for (const FKey& K : All)
	{
		if (!K.IsDigital() || K == EKeys::MouseScrollUp || K == EKeys::MouseScrollDown) continue;
		if (K.IsGamepadKey() && !PadLabel(K)) continue;
		if (K == EKeys::AnyKey || K == EKeys::Escape || K == EKeys::Enter || K == EKeys::Up || K == EKeys::Down || K == EKeys::Left || K == EKeys::Right) continue;
		if (K == EKeys::One || K == EKeys::Two || K == EKeys::Three || K == EKeys::Four) continue;
		if (PC->WasInputKeyJustPressed(K)) return K;
	}
	return FKey();
}
void AKuruGameMode::Rebind(int32 Row, const FKey& Got)
{
	int32 N = 0;
	const FKey* Ks = KuruBindable(N);
	if (Got.IsGamepadKey()) Ks = KuruPad;
	const FKey Old = Bound(Ks[Row]);
	for (int32 k = 0; k < N; ++k) if (k != Row && Bound(Ks[k]) == Got) Binds.Add(Ks[k].GetFName(), Old);
	Binds.Add(Ks[Row].GetFName(), Got); SaveBinds(true); UE_LOG(LogKuru, Display, TEXT("KURU key %s is now %s"), *Ks[Row].GetFName().ToString(), *Got.GetFName().ToString());
}

TArray<FString> AKuruGameMode::BindingRows(int32 CaptureRow) const
{
	int32 N;
	const FKey* Keys = KuruBindable(N);
	TArray<FString> Rows;
	for (int32 i = 0; i < N; ++i)
	{
		const FString Value = i == CaptureRow ? Story.Text(TEXT("Menu.KeyPress"))
			: Bound(Keys[i]).GetDisplayName(false).ToString() + TEXT("  /  ") + PadLabel(Bound(KuruPad[i]));
		Rows.Add(Story.Text(KuruBindNames[i]) + TEXT("  ·  ") + Value);
	}
	Rows.Add(Story.Text(TEXT("Menu.KeysReset")));
	Rows.Add(Story.Text(TEXT("Menu.Back")));
	return Rows;
}

// the keys list inside the hold screen; true while it is still open
bool AKuruGameMode::PauseKeysTick()
{
	constexpr int32 N = UE_ARRAY_COUNT(KuruPad);
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const bool bTimed = PauseUntil > 0.0;
	if (KeyMode == 2)
	{
		const FKey TestKey = bPadHints ? EKeys::Gamepad_RightShoulder : EKeys::G;
		const FKey Got = bTimed ? (FPlatformTime::Seconds() > PauseUntil - 1.0 ? TestKey : FKey()) : (PC ? KuruAnyKey(PC) : FKey());
		if (Got.IsValid()) { Rebind(KeyRow, Got); KeyMode = 1; }
		else if (Pressed(EKeys::Escape) || Pressed(EKeys::Gamepad_Special_Right)) KeyMode = 1;
	}
	else
	{
		// read the arrows and Enter directly here: W S E themselves may be mid-change
		if (PC && PC->WasInputKeyJustPressed(EKeys::Down)) KeyRow = (KeyRow + 1) % (N + 2); if (PC && PC->WasInputKeyJustPressed(EKeys::Up)) KeyRow = (KeyRow + N + 1) % (N + 2);
		if (Pressed(EKeys::S)) KeyRow = (KeyRow + 1) % (N + 2); if (Pressed(EKeys::W)) KeyRow = (KeyRow + N + 1) % (N + 2);
		const bool bTake = Pressed(EKeys::Enter) || Pressed(EKeys::E);
		if (Pressed(EKeys::Escape) || Pressed(EKeys::Gamepad_Special_Right) || (bTake && KeyRow == N + 1) || (bTimed && FPlatformTime::Seconds() > PauseUntil)) KeyMode = 0;
		else if (bTake && KeyRow == N) { Binds.Empty(); SaveBinds(true); }
		else if (bTake) KeyMode = 2;
	}
	TArray<FString> Rows;
	if (KeyMode) Rows = BindingRows(KeyMode == 2 ? KeyRow : INDEX_NONE);
	ShowPause(); if (Overlay) Overlay->SetPauseRows(Rows, KeyRow);
	if (!KeyMode) { KeyRow = 0; if (bTimed) PauseIndex = 0; }
	return KeyMode != 0;
}
void AKuruGameMode::SaveBinds(bool bWrite)
{
	int32 N = 0; const FKey* Ks = KuruBindable(N);
	for (bool Pad : {false, true})
	for (int32 i = 0; i < N; ++i)
	{
		const FKey& Default = Pad ? KuruPad[i] : Ks[i];
		const FString Name = (Pad ? TEXT("Pad_") : TEXT("Bind_")) + Ks[i].GetFName().ToString();
		if (bWrite) GConfig->SetString(TEXT("Kuru"), *Name, *Bound(Default).GetFName().ToString(), GGameUserSettingsIni);
		else
		{
			FString Value;
			if (!GConfig->GetString(TEXT("Kuru"), *Name, Value, GGameUserSettingsIni)) continue;
			const FKey K{ FName(*Value) };
			if (K.IsValid() && K != Default && (Pad ? PadLabel(K) != nullptr : !K.IsGamepadKey()))
				Binds.Add(Default.GetFName(), K);
		}
	}
	if (bWrite) GConfig->Flush(false, GGameUserSettingsIni);
	if (Overlay) Overlay->SetActKey(KeyName(EKeys::E));
}

// A sound effect kept loaded for the session (scene scripts hold it across frames, outside the collector's sight).
static USoundWave* KuruSfx(const TCHAR* Name)
{
	USoundWave* W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Kuru/Voice/%s.%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (W && !W->IsRooted()) W->AddToRoot();
	return W;
}

void AKuruGameMode::Prop(const TCHAR* Shape, FVector M, FVector Scale, FLinearColor Colour, float YawDeg)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape));
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Flat.M_Flat"));
	AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(ToUE(M.X, M.Y, M.Z), FRotator(0, YawDeg, 0));
	A->SetMobility(EComponentMobility::Movable);
	A->GetStaticMeshComponent()->SetStaticMesh(Mesh);
	A->SetActorScale3D(Scale);
	if (!Base) UE_LOG(LogKuru, Warning, TEXT("KURU flat material missing"));
	if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, A)) { Mat->SetVectorParameterValue(TEXT("Color"), Colour); A->GetStaticMeshComponent()->SetMaterial(0, Mat); }
	if (bStaged) DayProps.Add(A);
}

UInstancedStaticMeshComponent* AKuruGameMode::Scenery(const TCHAR* Name, const TCHAR* Folder)
{
	const FString Path = FString::Printf(TEXT("/Game/Kuru/%s/%s.%s"), Folder, Name, Name);
	UStaticMesh* Asset = LoadObject<UStaticMesh>(nullptr, *Path);
	if (!Asset) { UE_LOG(LogKuru, Error, TEXT("Missing scenery %s"), *Path); return nullptr; }
	AActor* Group = GetWorld()->SpawnActor<AActor>();
	auto* Mesh = NewObject<UInstancedStaticMeshComponent>(Group);
	Group->SetRootComponent(Mesh);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetStaticMesh(Asset);
	Mesh->RegisterComponent();
	DayProps.Add(Group);
	return Mesh;
}

void AKuruGameMode::PlaceScenery(UInstancedStaticMeshComponent* Mesh, FVector At, float Yaw, FVector Scale)
{
	if (Mesh) Mesh->AddInstance(FTransform(FRotator(0, Yaw, 0), ToUE(At.X, At.Y, At.Z), Scale), true);
}

void AKuruGameMode::ClearDayProps()
{
	Trail.Reset(); FieldHaze.Reset(); AxleTravel = 0.f; NextDust = 0;
	for (const TWeakObjectPtr<AActor>& A : DayProps) if (A.IsValid()) A->Destroy();
	DayProps.Reset(); bD4Props = bD4Pot = bD5Bench = bD5Bowls = bD7Butt = false;
}

static const FVector2D LakeCentre(-244., 70.);
static constexpr float LakeRadius = 120.f;

static AStaticMeshActor* PlaceCart(UWorld* World, float X, float Z, float Yaw, bool bLoaded, float WorldYaw = 0.f)
{
	const TCHAR* Path = bLoaded ? TEXT("/Game/Kuru/Carts/Baggage.Baggage") : TEXT("/Game/Kuru/Carts/Handcart.Handcart");
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Path);
	if (!Mesh) { UE_LOG(LogKuru, Error, TEXT("Missing cart %s"), Path); return nullptr; }
	const FVector Base(X, Z, AKuruGameMode::Ground(X, Z));
	const FRotator Turn(0, WorldYaw, 0);
	auto* Cart = World->SpawnActor<AStaticMeshActor>(Turn.RotateVector(Base)*100., FRotator(0, WorldYaw + Yaw, 0));
	Cart->SetMobility(EComponentMobility::Movable);
	Cart->SetActorEnableCollision(false);
	Cart->GetStaticMeshComponent()->SetStaticMesh(Mesh);
	return Cart;
}

static void PlantGroves(UWorld* World, float WorldYaw)
{
	FRandomStream Rng(8291);
	TArray<FTransform> Trees[2];
	// Two staggered belts beyond the playable plain, with gaps onto the open horizon.
	for (int32 Belt = 0; Belt < 2; ++Belt)
	for (int32 Grove = 0; Grove < 42; ++Grove)
	{
		const float Angle = (Grove + Rng.FRand()) * (2.f*PI/42.f);
		const float Radius = Rng.FRandRange(296, 362) + Belt*161;
		const FVector2D Out(FMath::Cos(Angle), FMath::Sin(Angle));
		const FVector2D Along(-Out.Y, Out.X);
		const FVector2D Centre = FVector2D(-48, 86) + Out*Radius;
		const int32 Count = Rng.RandRange(2, 12);
		for (int32 i = 0; i < Count; ++i)
		{
			const FVector2D At = Centre + Along*((i - .5*Count)*10 + Rng.FRandRange(-3,3)) + Out*Rng.FRandRange(-16,16);
			if (FVector2D::Distance(At, LakeCentre) < LakeRadius+19 || (At.Y > 240 && At.Y < 352 && FMath::Abs(At.X) < 160)) continue;
			const float Scale = Rng.FRandRange(.67f,1.53f) * (1.f + .3f*Belt);
			const FVector Size(Scale, Scale*Rng.FRandRange(.78f,1.16f), Scale*Rng.FRandRange(.82f,1.25f));
			const FVector Base(At.X, At.Y, AKuruGameMode::Ground(At.X, At.Y));
			Trees[Rng.FRand() < .39f].Emplace(FRotator(0, Rng.FRandRange(0,360), 0), Base*100., Size);
		}
	}
	for (int32 i = 0; i < 2; ++i)
	{
		const TCHAR* Path = i ? TEXT("/Game/Kuru/Groves/Banyan.Banyan") : TEXT("/Game/Kuru/Groves/Neem.Neem");
		auto* Asset = LoadObject<UStaticMesh>(nullptr, Path);
		if (!Asset) { UE_LOG(LogKuru, Error, TEXT("Missing grove %s"), Path); continue; }
		auto* Group = World->SpawnActor<AActor>();
		auto* Mesh = NewObject<UHierarchicalInstancedStaticMeshComponent>(Group);
		Group->SetRootComponent(Mesh);
		Mesh->SetMobility(EComponentMobility::Static);
		Mesh->SetWorldRotation(FRotator(0, WorldYaw, 0));
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetStaticMesh(Asset);
		Mesh->AddInstances(Trees[i], false, false, false);
		Mesh->RegisterComponent();
		UE_LOG(LogKuru, Display, TEXT("KURU grove %s: %d trees"), *Asset->GetName(), Mesh->GetInstanceCount());
	}
}

static void SowField(UWorld* World, float WorldYaw)
{
	FRandomStream Rng(7081);
	TArray<FTransform> Drifts[2];
	for (int32 Patch = 0; Patch < 1850; ++Patch)
	{
		const float X0 = Rng.FRandRange(-275, 248), Z0 = Rng.FRandRange(-163, 319);
		const float FromCamp = FVector2D(X0, Z0 - 244).Size();
		if (FromCamp < 38.f || (FromCamp < 78.f && Rng.FRand() < .78f)) continue;
		const float Radius = Rng.FRandRange(1.5f, 6.1f);
		const float Height = Rng.FRandRange(.46f, 1.28f);
		const int32 Count = Rng.RandRange(12, 48);
		for (int32 i = 0; i < Count; ++i)
		{
			const float Angle = Rng.FRand() * PI * 2, D = FMath::Sqrt(Rng.FRand());
			const float X = X0 + FMath::Cos(Angle) * Radius * D;
			const float Z = Z0 + FMath::Sin(Angle) * Radius * D * .68f;
			if (FVector2D::DistSquared(FVector2D(X, Z), LakeCentre) < FMath::Square(LakeRadius + .5f)) continue;
			const float Y = AKuruGameMode::Ground(X, Z);
			const bool Tall = Rng.FRand() > .48f + .26f * D && FromCamp > 64.f;
			const float S = Rng.FRandRange(.7f, 1.3f);
			const FVector Scale(S, S, S * Height * (.96f - .49f * D));
			const FRotator Lean(Rng.FRandRange(-14.f, 14.f), Rng.FRand() * 360.f, Rng.FRandRange(-10.f, 10.f));
			Drifts[Tall].Emplace(Lean, FVector(X, Z, Y - .012f) * 100., Scale);
		}
	}
	for (int32 i = 0; i < 2; ++i)
	{
		const TCHAR* Path = i ? TEXT("/Game/Kuru/Stubble/Sheaf.Sheaf") : TEXT("/Game/Kuru/Stubble/Stubble.Stubble");
		auto* Asset = LoadObject<UStaticMesh>(nullptr, Path);
		if (!Asset) { UE_LOG(LogKuru, Error, TEXT("Missing grass %s"), Path); continue; }
		auto* Group = World->SpawnActor<AActor>();
		auto* Grass = NewObject<UHierarchicalInstancedStaticMeshComponent>(Group);
		Group->SetRootComponent(Grass);
		Grass->SetWorldRotation(FRotator(0, WorldYaw, 0));
		Grass->SetMobility(EComponentMobility::Static);
		Grass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Grass->SetStaticMesh(Asset);
		Grass->SetCullDistances(0, i ? 7500 : 4300);
		Grass->SetCastShadow(i != 0);
		Grass->AddInstances(Drifts[i], false, false, false);
		Grass->RegisterComponent();
		UE_LOG(LogKuru, Display, TEXT("KURU grass %s: %d clumps"), *Asset->GetName(), Grass->GetInstanceCount());
	}
}

void AKuruGameMode::BuildWorld()
{
	UWorld* W = GetWorld();
	// dawn: a low warm sun from the browser build's dawn direction (0.75, 0.22, 0.45)
	const FVector SunDir = ToUE(0.75f, 0.24f, 0.45f).GetSafeNormal();
	ADirectionalLight* Sun = W->SpawnActor<ADirectionalLight>(FVector::ZeroVector, (-SunDir).Rotation());
	Sun->GetRootComponent()->SetMobility(EComponentMobility::Movable);
	UDirectionalLightComponent* SunC = Cast<UDirectionalLightComponent>(Sun->GetLightComponent());
	SunLight = SunC; SunC->SetIntensity(11.f); SunC->SetLightColor(FLinearColor(1.f, 0.66f, 0.40f)); SunC->SetAtmosphereSunLight(true);
	SunC->SetLightSourceAngle(1.6f);
	SunC->SetLightSourceSoftAngle(2.4f);

	{
		const FVector FillDir = ToUE(-0.75f, 0.5f, -0.45f).GetSafeNormal();
		ADirectionalLight* Fill = W->SpawnActor<ADirectionalLight>(FVector::ZeroVector, (-FillDir).Rotation());
		Fill->GetRootComponent()->SetMobility(EComponentMobility::Movable);
		UDirectionalLightComponent* FC = Cast<UDirectionalLightComponent>(Fill->GetLightComponent());
		FillC = FC; FC->SetIntensity(3.2f); FC->SetLightColor(FLinearColor(0.62f, 0.74f, 1.f)); FC->SetCastShadows(false); FC->SetAtmosphereSunLight(false);
		// Warm light off the field stays in world space across camera cuts.
		ADirectionalLight* Bounce = W->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(9.f, -103.f, 0.f));
		Bounce->GetRootComponent()->SetMobility(EComponentMobility::Movable);
		GroundBounce = Cast<UDirectionalLightComponent>(Bounce->GetLightComponent());
		GroundBounce->SetIntensity(1.2f);
		GroundBounce->SetLightColor(FLinearColor(1.f, .78f, .59f));
		GroundBounce->SetCastShadows(false);
		GroundBounce->SetAtmosphereSunLight(false);
	}
	AActor* Sky = W->SpawnActor<AActor>();
	USkyAtmosphereComponent* Atmo = NewObject<USkyAtmosphereComponent>(Sky); Sky->SetRootComponent(Atmo); Atmo->RegisterComponent();
	BuildClouds();
	ASkyLight* SkyLight = W->SpawnActor<ASkyLight>();
	SkyLight->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	SkyLight->GetLightComponent()->SetRealTimeCaptureEnabled(true);
	// Reflected daylight from the plain reaches under brows and into the shadow of a crown.
	SkyLight->GetLightComponent()->SetLowerHemisphereColor(FLinearColor(.31f, .225f, .155f));
	SkyLight->GetLightComponent()->SetIntensity(1.2f); SkyFill = SkyLight->GetLightComponent();
	AExponentialHeightFog* Fog = W->SpawnActor<AExponentialHeightFog>();
	FogC = Fog->GetComponent(); Fog->GetComponent()->SetFogDensity(0.012f); Fog->GetComponent()->SetFogHeightFalloff(0.12f);
	Fog->GetComponent()->SetFogInscatteringColor(FLinearColor(0.62f, 0.44f, 0.24f));

	// the browser build's Day 1 camp, baked to static meshes by Tools/unreal/export_world.mjs
	FAssetRegistryModule& Reg = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FAssetData> Found; Reg.Get().GetAssetsByPath(TEXT("/Game/Kuru/world_d01"), Found, true);
	float WorldYaw = 0.f; FParse::Value(FCommandLine::Get(), TEXT("KuruWorldYaw="), WorldYaw);
	PlantGroves(W, WorldYaw);
	SowField(W, WorldYaw);
	HangBells(WorldYaw);
	// Replace the baked disc-wheel batch (World_103); the rescue cart is staged separately.
	static const float Lanes[][3] = {
		{15,250,-34}, {-22,268,-126}, {26,226,-69}, {-40,252,-23}, {44,268,-149}, {-58,240,-80},
		{62,250,-11}, {38,216,-109}, {-36,210,-166}, {-70,266,-52}, {78,238,-126}
	};
	for (int32 i = 0; i < UE_ARRAY_COUNT(Lanes); ++i)
		PlaceCart(W, Lanes[i][0], Lanes[i][1], Lanes[i][2], i % 3 != 1, WorldYaw);
	int32 Parts = 0;
	for (const FAssetData& D : Found)
		if (D.AssetClassPath == UStaticMesh::StaticClass()->GetClassPathName())
		{
			// Legacy grass, the spilled sacks and flat puddle at the old cart, and the carts themselves.
			const FString Name = D.AssetName.ToString();
			if (Name.StartsWith(TEXT("World_002_")) || Name.StartsWith(TEXT("World_087_")) ||
				Name.StartsWith(TEXT("World_088_")) || Name.StartsWith(TEXT("World_103_")) ||
				Name.StartsWith(TEXT("World_072_")) || Name.StartsWith(TEXT("World_105_"))) continue;
			auto* St = Cast<UStaticMesh>(D.GetAsset());
			if (!St) continue;
			AStaticMeshActor* A = W->SpawnActor<AStaticMeshActor>(FVector::ZeroVector, FRotator(0, WorldYaw, 0));
			A->SetMobility(EComponentMobility::Movable); A->GetStaticMeshComponent()->SetStaticMesh(St); ++Parts; if (St->GetName().Contains(TEXT("World_014"))) Ranks = A;
			for (const TCHAR* Cloth : {TEXT("World_081_"), TEXT("World_082_"), TEXT("World_083_"), TEXT("World_084_")})
				if (St->GetName().StartsWith(Cloth)) BakedStandards.Add(A);
			// The dark interiors and guy ropes vanish with the canvas. Keep the wooden poles (097).
			for (const TCHAR* Part : { TEXT("World_092_"), TEXT("World_093_"), TEXT("World_094_"),
				TEXT("World_095_"), TEXT("World_096_"), TEXT("World_098_"), TEXT("World_099_"),
				TEXT("World_100_"), TEXT("World_101_"), TEXT("World_102_") })
				if (St->GetName().StartsWith(Part)) TentCloth.Add(A);
		}
	UE_LOG(LogKuru, Display, TEXT("KURU world: %d scenery meshes"), Parts);
	if (!Parts) Prop(TEXT("Plane"), FVector(0, 0, 0), FVector(1400, 1400, 1), FLinearColor(0.30f, 0.19f, 0.10f));
	// cook fires
	static const float Fires[][2] = { {-6,276}, {12,270}, {-18,250}, {20,240}, {-8,214}, {24,212} };
	for (const float* F : Fires)
	{
		AActor* A = W->SpawnActor<AActor>(ToUE(F[0], 0.5f, F[1]), FRotator::ZeroRotator);
		UPointLightComponent* L = NewObject<UPointLightComponent>(A); A->SetRootComponent(L); L->RegisterComponent();
		L->SetWorldLocation(ToUE(F[0], Ground(F[0], F[1]) + .44f, F[1]));
		L->SetSourceRadius(24.f); L->SetIntensity(1120.f);
		L->SetLightColor(FLinearColor(1.f, .42f, .12f)); L->SetAttenuationRadius(420.f);
	}
}

AKuruFigure* AKuruGameMode::Spawn(const FString& Id, const FString& Asset, float X, float Z, float Yaw, float Scale)
{
	AKuruFigure* H = GetWorld()->SpawnActor<AKuruFigure>();
	FParse::Value(FCommandLine::Get(), TEXT("KuruMeshYaw="), H->MeshYaw);
	H->Build(Asset);
	// height from the model's own head, so a youth or a big man is framed at his own eye line
	H->SetActorScale3D(FVector(Scale)); H->Height = (H->RestHead > 0.9f && H->RestHead < 2.2f ? (H->RestHead + 0.08f) / 0.93f : 1.7f) * Scale; H->Place(X, Z, Yaw);
	UE_LOG(LogKuru, Display, TEXT("KURU height %s %s head bone %.2f height %.2f"), *Id, *Asset, H->RestHead, H->Height);
	Figures.Add(Id, H);
	return H;
}

void AKuruGameMode::BeginPlay()
{
	Super::BeginPlay();
	// the engine's entry map carries a brush block at the origin, which showed as a grey slab on the field
	for (TObjectIterator<UModelComponent> It; It; ++It) if (It->GetWorld() == GetWorld()) { It->SetVisibility(false); It->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
	bAuto = FParse::Param(FCommandLine::Get(), TEXT("KuruAuto"));
	bPadHints = bAuto && FParse::Param(FCommandLine::Get(), TEXT("KuruPad"));
	SetTickableWhenPaused(true); if (APlayerController* P0 = GetWorld()->GetFirstPlayerController()) P0->SetTickableWhenPaused(true);
	{ float Fast = 1.f; if (FParse::Value(FCommandLine::Get(), TEXT("KuruSpeed="), Fast) && Fast > 0.f) GetWorldSettings()->SetTimeDilation(Fast); }
	FParse::Value(FCommandLine::Get(), TEXT("KuruShots="), ShotDir);
	FParse::Value(FCommandLine::Get(), TEXT("KuruShotEvery="), ShotEvery);
	if (!ShotDir.IsEmpty() && ShotEvery <= 0.f) ShotEvery = 2.f;

	const FString Err = Story.Init(FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Kurukshetra")), FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("KuruSaves")));
	UE_LOG(LogKuru, Display, TEXT("KURU story core: %s; %d chapters, %d dialogue lines"), Err.IsEmpty() ? TEXT("loaded") : *Err, Story.NumChapters(), Story.NumLines());

	Camera = GetWorld()->SpawnActor<ACameraActor>();
	Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
	{
		// fixed exposure: auto exposure lifts the dark trampled ground to a pale grey
		FPostProcessSettings& PP = Camera->GetCameraComponent()->PostProcessSettings;
		FParse::Value(FCommandLine::Get(), TEXT("KuruExposure="), ExteriorExposure);
		PP.bOverride_AutoExposureMinBrightness = PP.bOverride_AutoExposureMaxBrightness = true;
		PP.AutoExposureMinBrightness = PP.AutoExposureMaxBrightness = ExteriorExposure;
		PP.bOverride_ColorGammaShadows = PP.bOverride_ColorGainHighlights = true;
		PP.ColorGammaShadows = FVector4(1., 1., 1., 1.17);
		PP.ColorGainHighlights = FVector4(1., 1., 1., .88);
		PP.bOverride_DepthOfFieldFocalDistance = PP.bOverride_DepthOfFieldFstop = true;
		PP.bOverride_DepthOfFieldSensorWidth = true;
		PP.DepthOfFieldSensorWidth = 36.f;
		PP.DepthOfFieldFstop = 2.8f;
	}
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetViewTarget(Camera); PC->SetInputMode(FInputModeGameOnly()); PC->bShowMouseCursor = false; }
	if (GEngine && GEngine->GameViewport)
	{
		SAssignNew(Overlay, SKuruOverlay);
		GEngine->GameViewport->AddViewportWidgetContent(SNew(SWeakWidget).PossiblyNullContent(Overlay.ToSharedRef()), 10);
	}
	BuildWorld();
	Root.Emplace(Run());
	Root->Start();
}

void AKuruGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	Scheduler.Waiters.Empty();
	Root.Reset();
	Super::EndPlay(Reason);
}

void AKuruGameMode::Tick(float Dt)
{
	Super::Tick(Dt);
	UpdateInputDevice();
	{ float At = 0.f; if (!bPauseTested && FParse::Value(FCommandLine::Get(), TEXT("KuruPauseAt="), At) && bStaged && Time > At && !UGameplayStatics::IsGamePaused(this)) { bPauseTested = true; PauseUntil = FPlatformTime::Seconds() + 4.0; UGameplayStatics::SetGamePaused(this, true); PauseIndex = 0; UE_LOG(LogKuru, Display, TEXT("KURU paused at %s time %.2f"), *Story.Beat(), Time); } }
	if (UGameplayStatics::IsGamePaused(this))
	{
		if (KeyMode) { PauseKeysTick(); return; }
		bool bGo = (PauseUntil > 0.0 && FPlatformTime::Seconds() > PauseUntil) || Pressed(EKeys::Enter) || Pressed(EKeys::E);
		if (Pressed(EKeys::Down) || Pressed(EKeys::S)) PauseIndex = (PauseIndex + 1) % 4; if (Pressed(EKeys::Up) || Pressed(EKeys::W)) PauseIndex = (PauseIndex + 3) % 4;
		if (Pressed(EKeys::Right) || Pressed(EKeys::D)) { KeepSlot = (KeepSlot + 1) % 3; KeptNote.Empty(); } if (Pressed(EKeys::Left) || Pressed(EKeys::A)) { KeepSlot = (KeepSlot + 2) % 3; KeptNote.Empty(); }
		{ int32 Pp = -1; if (PauseUntil > 0.0 && FPlatformTime::Seconds() > PauseUntil - 2.0 && FParse::Value(FCommandLine::Get(), TEXT("KuruPausePick="), Pp) && Pp == 1 && KeptNote.IsEmpty()) { PauseIndex = 1; bGo = true; } }
		if (PauseUntil > 0.0 && FPlatformTime::Seconds() > PauseUntil) PauseIndex = 0;
		if (bGo && PauseIndex == 1) { const bool bOk = Story.Keep(KeepSlot); KeptNote = Story.Text(bOk ? TEXT("Menu.KeptDone") : TEXT("Menu.KeptFail")); UE_LOG(LogKuru, Display, TEXT("KURU kept %d in place %d at %s"), bOk, KeepSlot + 1, *Story.Beat()); bGo = false; }
		{ int32 Pp = -1; if (PauseUntil > 0.0 && FPlatformTime::Seconds() > PauseUntil - 2.0 && !bKeysTested && FParse::Value(FCommandLine::Get(), TEXT("KuruPausePick="), Pp) && Pp == 2) { bKeysTested = true; PauseIndex = 2; bGo = true; KeyRow = 4; } }
		if (bGo && PauseIndex == 2) { KeyMode = bKeysTested && PauseUntil > 0.0 ? 2 : 1; return; }
		if (Pressed(EKeys::Escape) || Pressed(EKeys::Gamepad_Special_Right)) { PauseIndex = 0; bGo = true; }
		ShowPause();
		if (bGo) { if (PauseIndex == 3) FGenericPlatformMisc::RequestExit(false); UGameplayStatics::SetGamePaused(this, false); if (Overlay) Overlay->SetPause(false, 0); PauseUntil = 0.0; UE_LOG(LogKuru, Display, TEXT("KURU resumed time %.2f"), Time); }
		return;
	}
	Time += Dt;
	if (OnTick) OnTick(Dt);
	bInteract = Pressed(EKeys::E) || Pressed(EKeys::Enter);
	if (bAuto) { AutoPress += Dt; if (AutoPress > 0.9f) { AutoPress = 0.f; bInteract = true; } }
	// Escape holds the game: the world, the voices and the story all stop until it is let go
	if (bStaged && (Pressed(EKeys::Escape) || Pressed(EKeys::Gamepad_Special_Right)) && !UGameplayStatics::IsGamePaused(this)) { UGameplayStatics::SetGamePaused(this, true); PauseIndex = 0; KeptNote.Empty(); UE_LOG(LogKuru, Display, TEXT("KURU paused at %s"), *Story.Beat()); ShowPause(); return; }
	else if (!bStaged && !bCapturingKey && Pressed(EKeys::Escape)) FGenericPlatformMisc::RequestExit(false);
	UpdatePlayer(Dt);
	UpdateCar(Dt);
	Scheduler.Tick();
	UpdateCamera(Dt);
	if (CloudLayer.IsValid() && SunLight)
		CloudLayer->SetVectorParameterValue(TEXT("Sun"), SunLight->GetLightColor() * (SunBase / 11.f));
	UpdateDust(Dt);
	if (Overlay) Overlay->SetFade(Fade);
	if (Overlay && CaptionUntil > 0.0 && FPlatformTime::Seconds() > CaptionUntil) { CaptionUntil = 0.0; Caps.Empty(); Overlay->SetCaption(TEXT("")); }
	if (Overlay && ToastUntil > 0.f && Time > ToastUntil) { ToastUntil = 0.f; Overlay->SetToast(TEXT("")); }
	if (ShotEvery > 0.f && Time >= ShotAt)
	{
		ShotAt = Time + ShotEvery;
		FScreenshotRequest::RequestScreenshot(ShotDir / FString::Printf(TEXT("ue_%03d.png"), ShotIndex++), true, false);
	}
}

void AKuruGameMode::UpdatePlayer(float Dt)
{
	if (Player && !bControl) Player->Speed = 0.f;
	if (!Player || (!bLooking && !bControl && !(bRiding && !bCine))) return;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;
	float MX = 0, MY = 0; PC->GetInputMouseDelta(MX, MY);
	const FVector2D Look = Stick(PC, EKeys::Gamepad_RightX, EKeys::Gamepad_RightY);
	MX += Look.X * Dt * (bLooking ? 220.f : 600.f);
	MY -= Look.Y * Dt * 380.f;
	CamYaw -= MX * 0.004f; CamPitch = FMath::Clamp(CamPitch + MY * 0.003f, bLooking ? -0.5f : -0.2f, 0.6f);
	if (bRiding && (MX != 0 || MY != 0)) { LastLook = Time; bRoadView = false; }
	if (bLooking || bRiding) return;
	auto Held = [&](const FKey& Key) { return PC->IsInputKeyDown(Bound(Key)) || PC->IsInputKeyDown(PadFor(Key)); };
	float F = (Held(EKeys::W) || PC->IsInputKeyDown(EKeys::Up) ? 1.f : 0.f) - (Held(EKeys::S) || PC->IsInputKeyDown(EKeys::Down) ? 1.f : 0.f);
	float R = (Held(EKeys::D) || PC->IsInputKeyDown(EKeys::Right) ? 1.f : 0.f) - (Held(EKeys::A) || PC->IsInputKeyDown(EKeys::Left) ? 1.f : 0.f);
	const FVector2D Move = Stick(PC, EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY);
	F += Move.Y;
	R += Move.X;
	FVector2D Dir(FMath::Sin(CamYaw) * F - FMath::Cos(CamYaw) * R, FMath::Cos(CamYaw) * F + FMath::Sin(CamYaw) * R);
	float AutoLeft = 1e9f;
	if (bAuto && Nav) { Dir = *Nav - Player->Pos; AutoLeft = Dir.Size() - 0.5f; if (AutoLeft < 0.1f) Dir = FVector2D::ZeroVector; }
	if (Dir.SizeSquared() > 0.01f)
	{
		const float Amount = bAuto ? 1.f : FMath::Min(1.f, float(Dir.Size()));
		Dir.Normalize();
		const bool bHurry = Held(EKeys::LeftShift) || bAuto;
		const float Pace = Carrying ? (bHurry ? 2.05f : 1.35f) : (bHurry ? 4.6f : 2.2f);
		float Speed = Pace * MoveScale * Amount;
		if (WalkPartner.IsValid())
		{
			const FVector2D Lead = Player->Pos - WalkPartner->Pos;
			if (FVector2D::DotProduct(Dir,Lead) > 0)
				Speed = FMath::Lerp(Speed, 1.65f, FMath::SmoothStep(2.4f, 4.f, float(Lead.Size())));
		}
		Player->Pos += Dir * FMath::Min(Speed * Dt, AutoLeft); Player->Speed = Speed;   // a long frame must not carry the automated walker past its mark
		const float Want = FMath::Atan2(Dir.X, Dir.Y);
		Player->YawRad += FMath::FindDeltaAngleRadians(Player->YawRad, Want) * FMath::Min(1.f, Dt * 10.f);
		if (bAuto) CamYaw += FMath::FindDeltaAngleRadians(CamYaw, Want) * FMath::Min(1.f, Dt * 2.f);
		if (MoveDy > -1e8f) Player->Dy = MoveDy - Ground(Player->Pos.X, Player->Pos.Y);   // a built floor above the ground
		Player->Apply();
	}
	else Player->Speed = 0.f;
}

void AKuruGameMode::UpdateCamera(float Dt)
{
	if (!Camera) return;
	FVector Pos, Look; float Fov = 55.f;
	if (bCine) { Pos = CinePos; Look = CineLook; Fov = CineFov; }
	else if (bLooking && Player)
	{
		Pos = Player->Head() + FVector(0, .65f, 0);
		Look = Pos + FVector(FMath::Sin(CamYaw), -FMath::Tan(CamPitch), FMath::Cos(CamYaw));
		Fov = 33.f;
	}
	else if (Player)
	{
		const FVector H = Player->Head();
		const float D = CamDist > 0.f ? CamDist : bRiding ? 7.5f : 4.4f, C = FMath::Cos(CamPitch);
		Pos = FVector(H.X - FMath::Sin(CamYaw) * D * C + FMath::Cos(CamYaw) * 0.55f, H.Y + 0.35f + FMath::Sin(CamPitch) * D, H.Z - FMath::Cos(CamYaw) * D * C - FMath::Sin(CamYaw) * 0.55f);
		Look = FVector(H.X + FMath::Sin(CamYaw) * 6.f, H.Y - 0.1f, H.Z + FMath::Cos(CamYaw) * 6.f);
		if (bRoadView && bRiding && !bSteady)
		{
			const AKuruFigure* Car = Figures[TEXT("chariot")];
			const float X = Car->Pos.X;
			if (X < -8.f && X > -49.f)
			{
				const FVector Forward(FMath::Sin(Car->YawRad), 0, FMath::Cos(Car->YawRad));
				const FVector Across(-Forward.Z, 0, Forward.X);
				const FVector Deck(X, Ground(X, Car->Pos.Y) + 1.38f, Car->Pos.Y);
				Pos = Deck + Across * 9.2f + Forward * (2.4f + (X+8.f)*.12f);
				Pos.Y += .28f;
				Look = Deck + Forward * 1.25f;
				Fov = 50.f;
			}
		}
		if (WalkPartner.IsValid())
		{
			const FVector Mid = (H + WalkPartner->Head()) * .5f;
			Pos += Mid - H;
			Pos.Y = FMath::Max(Pos.Y, Mid.Y + D * .5);
			Look = Mid + FVector(FMath::Sin(CamYaw), -.45f, FMath::Cos(CamYaw));
		}
	}
	else { Pos = FVector(2, 3.2f, 296); Look = FVector(4, 1.6f, 262); Fov = 40.f; }
	Fov += FovWarp;
	// a guard of the king's ring standing right at the lens is taken out of the shot
	if (Story.Chapter() == TEXT("D11")) for (auto& P : Figures) if (P.Key.StartsWith(TEXT("own")) && P.Value) P.Value->SetActorHiddenInGame(bCine && FVector2D::Distance(P.Value->Pos, FVector2D(CinePos.X, CinePos.Z)) < 1.7f);
	if (Shake > 0.f) { if (Shake > ShakeSeen) UE_LOG(LogKuru, Display, TEXT("KURU shake %.2f moves the view %.3f"), Shake, Shake * (bSteady ? 0.f : 0.22f)); ShakeSeen = Shake; Shake = FMath::Max(0.f, Shake - Dt * 1.2f); Pos += FVector(FMath::Sin(Time * 61.f), FMath::Sin(Time * 47.f + 1.f), 0) * Shake * (bSteady ? 0.f : 0.22f); }
	for (int32 i = Arrows.Num() - 1; i >= 0; --i)
	{
		FKuruArrow& Ar = Arrows[i]; Ar.T += Dt / 0.55f;
		if (Ar.T >= 1.25f || !Ar.Actor.IsValid()) { if (Ar.Actor.IsValid()) Ar.Actor->Destroy(); Arrows.RemoveAt(i); continue; }
		FVector At = FMath::Lerp(Ar.From, Ar.To, Ar.T); At.Y += FMath::Sin(FMath::Min(1.f, Ar.T) * PI) * 1.2f;
		const FVector Dir = ToUE(Ar.To.X - Ar.From.X, Ar.To.Y - Ar.From.Y + FMath::Cos(FMath::Min(1.f, Ar.T) * PI) * 3.f, Ar.To.Z - Ar.From.Z);
		Ar.Actor->SetActorLocationAndRotation(ToUE(At.X, At.Y, At.Z), FRotationMatrix::MakeFromZ(Dir).Rotator());
	}
	if (Carrying && Player) { const float Y = Player->YawRad; Carrying->Pos = Player->Pos + FVector2D(-FMath::Cos(Y), FMath::Sin(Y)) * 0.5f; Carrying->YawRad = Y; Carrying->Speed = Player->Speed; Carrying->Apply(); }
	const FVector P = ToUE(Pos.X, Pos.Y, Pos.Z), L = ToUE(Look.X, Look.Y, Look.Z);
	Camera->SetActorLocationAndRotation(P, (L - P).Rotation());
	// Separate close portraits from the ranks. Never defocus a playable view.
	const float Focus = FVector::Distance(P,L);
	Camera->GetCameraComponent()->PostProcessSettings.DepthOfFieldFocalDistance =
		bCine && Focus > 120.f && Focus < 500.f && Fov <= 34.f ? Focus : 0.f;
	// the browser build's fov is vertical; Unreal's is horizontal
	const float Aspect = GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport && GEngine->GameViewport->Viewport->GetSizeXY().Y > 0 ? float(GEngine->GameViewport->Viewport->GetSizeXY().X) / GEngine->GameViewport->Viewport->GetSizeXY().Y : 16.f / 9.f;
	const float HalfHeight = FMath::Tan(FMath::DegreesToRadians(Fov) * 0.5f);
	Camera->GetCameraComponent()->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(HalfHeight * Aspect)));
	if (bLooking && Overlay)
	{
		// Project with this frame's camera so a keyboard jump never marks the previous flag.
		const FVector Local = Camera->GetActorTransform().InverseTransformPosition(GazeTarget);
		if (GazeProgress > 0.f && Local.X > 0 && Aspect > 0.f)
		{
			const double Height = 2. * Local.X * HalfHeight;
			Overlay->SetGazeProgress(GazeProgress, FVector2D(.5 + Local.Y / (Height * Aspect), .5 - Local.Z / Height));
		}
		else Overlay->SetGazeProgress(0.f);
	}
}

void AKuruGameMode::FrontShot(AKuruFigure* H, float Dist, float Side, float Fov)
{
	const FVector Hd = H->Head(); const float Fx = FMath::Sin(H->YawRad), Fz = FMath::Cos(H->YawRad);
	Shot(FVector(Hd.X + Fx * Dist + Fz * Side, Hd.Y + 0.1f, Hd.Z + Fz * Dist - Fx * Side), Hd - FVector(0, 0.22f, 0), Fov);
}
void AKuruGameMode::TwoShot(AKuruFigure* A, AKuruFigure* B, float Dist, FVector2D Toward)
{
	const FVector HA = A->Head(), HB = B->Head();
	FVector D = HB - HA; D.Y = 0;
	const float Span = D.Size();
	if (!D.Normalize()) D = FVector::XAxisVector;
	FVector Perp(-D.Z, 0, D.X);
	if (Perp.X * Toward.X + Perp.Z * Toward.Y < 0) Perp = -Perp;
	// The player may stop anywhere within reach. Fit the nearer shoulder, not just the midpoint.
	const FIntPoint Size = GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport
		? GEngine->GameViewport->Viewport->GetSizeXY() : FIntPoint(0, 0);
	const float Aspect = Size.Y > 0 ? FMath::Clamp(float(Size.X) / Size.Y, 1.f, 16.f/9.f) : 16.f/9.f;
	const float HalfWidth = FMath::Tan(FMath::DegreesToRadians(16.f)) * Aspect;
	Dist = FMath::Max(Dist, (.5f * Span + .46f) / HalfWidth + .1f * Span);
	FVector Mid = (HA + HB) * .5;
	CinePos = Mid + Perp * Dist - D * Dist * .18f;
	CinePos.Y = FMath::Max(CinePos.Y + 0.05f, FMath::Min(Ground(CinePos.X, CinePos.Z) + 0.4f, Mid.Y + 0.6f));
	Mid.Y -= 0.2f; CineLook = Mid; CineFov = 32.f; bCine = true;
	UE_LOG(LogKuru, Display, TEXT("KURU twoshot A %s B %s cam %s"), *HA.ToString(), *HB.ToString(), *CinePos.ToString());
}

// ---------- script helpers ----------
FKuruUntil AKuruGameMode::Wait(float Seconds)
{
	const float End = Time + Seconds;
	return Until([this, End] { return Time >= End; });
}

FKuruTask AKuruGameMode::FadeTo(float Alpha, float Seconds)
{
	const float From = Fade, T0 = Time;
	co_await Until([this, From, Alpha, T0, Seconds] { const float K = FMath::Clamp((Time - T0) / FMath::Max(Seconds, 0.01f), 0.f, 1.f); Fade = FMath::Lerp(From, Alpha, K); return K >= 1.f; });
}

FKuruTask AKuruGameMode::Say(FString Key, AKuruFigure* Performer)
{
	static const TMap<FString, FString> Deva = { {TEXT("arjuna"), TEXT("अर्जुन")}, {TEXT("krishna"), TEXT("कृष्ण")}, {TEXT("ila"), TEXT("इला")}, {TEXT("nakula"), TEXT("नकुल")}, {TEXT("bhima"), TEXT("भीम")}, {TEXT("yudhishthira"), TEXT("युधिष्ठिर")} };
	const FString Sp = Story.SpeakerOf(Key), Text = Story.Text(Key);
	TWeakObjectPtr<AKuruFigure> Speaker;
	if (TalkA.IsValid() && TalkB.IsValid() && !Sp.IsEmpty())
	{
		Speaker = Sp == TalkAName ? TalkA : TalkB;
		const auto& Listener = Sp == TalkAName ? TalkB : TalkA;
		const float Gap = FVector2D::Distance(Speaker->Pos, Listener->Pos);
		if (Key.StartsWith(TEXT("D02.Open.")) || Key.StartsWith(TEXT("D02.Turn.")) || Key.StartsWith(TEXT("D03.Down.")))
		{
			// Keep both reverses on the same side of the conversation, inside the listener's shoulder.
			const FVector Eye = Speaker->Eye();
			const FVector Forward(FMath::Sin(Speaker->YawRad), 0, FMath::Cos(Speaker->YawRad));
			const FVector Across(Forward.Z, 0, -Forward.X);
			const float Side = Sp == TalkAName ? 1.f : -1.f;
			const float Dist = FMath::Clamp(Gap - .16f, 1.3f, 2.05f);
			const float Rise = FMath::Clamp((Listener->Eye().Y - Eye.Y) * .24f, -.1, .15);
			const FVector CameraAt = Eye + Forward * Dist + Across * Side * 1.04f + FVector(0, Rise, 0);
			const FVector Aim = Eye + Forward * .24f - FVector(0, .17f, 0);
			// Frame off centre but keep the focal plane at the speaker's eyes.
			const FVector Axis = (Aim - CameraAt).GetSafeNormal();
			const double Depth = FVector::DotProduct(Eye + Forward*.11f - CameraAt, Axis);
			Shot(CameraAt, CameraAt + Axis * Depth, Key.StartsWith(TEXT("D02.Open.")) ? 23.f : 30.f);
		}
		else FrontShot(Speaker.Get(), FMath::Min(3.8f, Gap + .9f), -1.9f, 30.f);
	}
	if (Performer) Speaker = Performer;
	if (Speaker.IsValid()) Speaker->StartGesture(Key);
	const FString Who = Sp.IsEmpty() ? FString() : Story.Text(TEXT("Speaker.") + Sp);
	const FString* Dv = Lang == TEXT("hi") ? nullptr : Deva.Find(Sp);
	if (Overlay) Overlay->SetSubtitle(Who.StartsWith(TEXT("Speaker.")) ? Sp : Who, Dv ? *Dv : FString(), Text, Story.SourceOf(Key), TEXT("E · ") + Story.Text(TEXT("Menu.Continue")));
	// draft synthetic voice, where one was imported
	USoundWave* Wave = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Kuru/Voice/%s.%s"), *Key.Replace(TEXT("."), TEXT("_")), *Key.Replace(TEXT("."), TEXT("_"))), nullptr, LOAD_NoWarn | LOAD_Quiet);
	Voice = nullptr;
	TWeakObjectPtr<AKuruFigure> Face = Speaker;
	if (!Face.IsValid()) Face = Figures.FindRef(Sp).Get();
	if (Wave && !(bAuto && FParse::Param(FCommandLine::Get(),TEXT("KuruSkipVoice"))))
	{
		// The mixer only tracks the envelope if a listener is bound before Play.
		Voice = UGameplayStatics::CreateSound2D(this, Wave);
		if (Voice && Face.IsValid())
		{
			Face->BeginSpeech(Key);
			Voice->OnAudioPlaybackPercentNative.AddWeakLambda(Face.Get(),
				[Face](const UAudioComponent*, const USoundWave*, float Progress) { Face->VoiceProgress = Progress; });
			Voice->EnvelopeFollowerAttackTime = 12;
			Voice->EnvelopeFollowerReleaseTime = 46;
			Voice->OnAudioSingleEnvelopeValueNative.AddWeakLambda(Face.Get(),
				[Face](const UAudioComponent*, const USoundWave*, float Level) { Face->VoiceLevel = Level; });
		}
		if (Voice) Voice->Play();
	}
	UE_LOG(LogKuru, Display, TEXT("KURU say %s [%s] voice=%d"), *Key, *Sp, Voice ? 1 : 0);
	const float T0 = Time, Dur = Voice ? 30.f : 1.3f + Text.Len() * 0.058f;
	const bool WatchGesture = bAuto && !ShotDir.IsEmpty() && Speaker.IsValid() && Speaker->Gesture;
	co_await Until([this, T0, Dur, WatchGesture] {
		const float E = Time - T0;
		if (E > .35f && bInteract && !WatchGesture && !(bAuto && Voice && Voice->IsPlaying())) return true;
		return E > Dur || (Voice && E > .8f && !Voice->IsPlaying());
	});
	if (Speaker.IsValid()) Speaker->EndGesture();
	if (Voice)
	{
		Voice->OnAudioPlaybackPercentNative.Clear();
		Voice->OnAudioSingleEnvelopeValueNative.Clear();
		Voice->Stop();
	}
	if (Face.IsValid())
	{
		if (bAuto && !Face->Portrait.IsNone())
		{
			const auto* Body = Face->Body.Get();
			const auto* Shape = Body->GetSkinnedAsset()->FindMorphTarget(Face->Portrait);
			const int32* Index = Body->ActiveMorphTargets.Find(Shape);
			if (!Index || !Body->MorphTargetWeights.IsValidIndex(*Index) || Body->MorphTargetWeights[*Index] != 1.f)
			{
				UE_LOG(LogKuru, Error, TEXT("Lost portrait %s in %s"), *Face->Portrait.ToString(), *Key);
			}
			else { UE_LOG(LogKuru, Display, TEXT("KURU held %s in %s"), *Face->Portrait.ToString(), *Key); }
		}
		if (bAuto && Voice)
			UE_LOG(LogKuru, Display, TEXT("KURU speech %s peak jaw %.3f timed samples %d round %.3f press %.3f expression %.3f"),
				*Key, Face->PeakJaw, Face->TimedSamples, Face->PeakRound, Face->PeakPress, Face->PeakExpression);
		Face->EndSpeech();
	}
	if (Overlay) Overlay->SetSubtitle(TEXT(""), TEXT(""), TEXT(""), TEXT(""), TEXT(""));
	co_await Wait(0.12f);
}

// reads the kept language and size (or writes them), and puts them into effect
void AKuruGameMode::ShowPause()
{
	if (!Overlay) return;
	const FString There = Story.KeptAt(KeepSlot);
	FString K = Story.Text(TEXT("Menu.Keep")) + FString::Printf(TEXT("  ·  %s %d  ·  "), *Story.Text(TEXT("Menu.Place")), KeepSlot + 1) + (!KeptNote.IsEmpty() ? KeptNote : There.IsEmpty() ? Story.Text(TEXT("Menu.Empty")) : There);
	const FString Help = Story.Text(TEXT("Menu.PauseKeys"))
		.Replace(TEXT("{W}"), *KeyName(EKeys::W)).Replace(TEXT("{S}"), *KeyName(EKeys::S))
		.Replace(TEXT("{A}"), *KeyName(EKeys::A)).Replace(TEXT("{D}"), *KeyName(EKeys::D))
		.Replace(TEXT("{E}"), *KeyName(EKeys::E)).Replace(TEXT("{Esc}"), *KeyName(EKeys::Escape));
	Overlay->SetPause(true, PauseIndex, Story.Text(TEXT("Menu.GoOn")), K, Story.Text(TEXT("Menu.LeaveKept")),
		Story.Text(TEXT("Menu.Held")), Help, Story.Text(TEXT("Menu.PauseKeysOpen")));
}
FString AKuruGameMode::SoundBearing(const FVector2D& At) const
{
	const FVector2D Delta = At - Player->Pos;
	const FVector2D Forward(FMath::Sin(CamYaw), FMath::Cos(CamYaw));
	const double Ahead = FVector2D::DotProduct(Delta, Forward);
	const double Right = FVector2D::DotProduct(Delta, FVector2D(-Forward.Y, Forward.X));
	const TCHAR* Direction = FMath::Abs(Ahead) >= FMath::Abs(Right)
		? (Ahead >= 0 ? TEXT("Cap.Ahead") : TEXT("Cap.Behind"))
		: (Right >= 0 ? TEXT("Cap.Right") : TEXT("Cap.Left"));
	const double Distance = Delta.Size();
	const TCHAR* Range = Distance < 14 ? TEXT("Cap.Near") : Distance < 48 ? TEXT("Cap.Mid") : TEXT("Cap.Far");
	return Story.Text(Direction) + TEXT("  ·  ") + Story.Text(Range);
}

// every effect goes through here, so each can be named in words for a player who cannot hear it
void AKuruGameMode::Sfx(USoundWave* W, float Vol, float Pitch, const FVector2D* At)
{
	if (!W) return;
	if (At)
	{
		FSoundAttenuationSettings Spatial;
		Spatial.bSpatialize = true;
		Spatial.bAttenuate = false; // call distance is already in Vol
		auto* Audio = NewObject<UAudioComponent>(this);
		Audio->bAutoActivate = false;
		Audio->bAutoDestroy = true;
		Audio->bAllowSpatialization = true;
		Audio->SetSound(W);
		Audio->SetVolumeMultiplier(Vol);
		Audio->SetPitchMultiplier(Pitch);
		Audio->AdjustAttenuation(Spatial);
		Audio->SetWorldLocation(ToUE(At->X, Ground(At->X, At->Y) + 1.5f, At->Y));
		Audio->RegisterComponent();
		Audio->Play();
		if (bAuto && Audio->IsPlaying()) UE_LOG(LogKuru, Display, TEXT("KURU spatial %s at %s"), *W->GetName(), *Audio->GetComponentLocation().ToString());
	}
	else UGameplayStatics::PlaySound2D(this, W, Vol, Pitch);
	if (!bCaptions || !Overlay) return;
	const FString N = W->GetName(); const TCHAR* Key = N.Contains(TEXT("Drum")) ? TEXT("Cap.Drum") : N.Contains(TEXT("Conch")) ? TEXT("Cap.Conch") : N.Contains(TEXT("Bell")) ? TEXT("Cap.Bell") : N.Contains(TEXT("Twang")) ? TEXT("Cap.Twang") : nullptr; if (!Key) return;
	FString Cap = Story.Text(Key);
	if (At && Player) Cap += TEXT("  ·  ") + SoundBearing(*At);
	// sounds that overlap are all listed, one line each
	const double Now = FPlatformTime::Seconds(); Caps.Add(Key, TPair<FString, double>(Cap, Now + 1.6)); FString All;
	for (auto It = Caps.CreateIterator(); It; ++It) { if (It.Value().Value < Now) It.RemoveCurrent(); else All += (All.IsEmpty() ? TEXT("") : TEXT("\n")) + It.Value().Key; }
	Overlay->SetCaption(All); CaptionUntil = Now + 1.6;
}
void AKuruGameMode::ApplySettings(bool bWrite)
{
	if (bWrite) { GConfig->SetString(TEXT("Kuru"), TEXT("Language"), *Lang, GGameUserSettingsIni); GConfig->SetFloat(TEXT("Kuru"), TEXT("UiScale"), UiScale, GGameUserSettingsIni); GConfig->SetBool(TEXT("Kuru"), TEXT("Captions"), bCaptions, GGameUserSettingsIni); GConfig->SetBool(TEXT("Kuru"), TEXT("Steady"), bSteady, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
	else { GConfig->GetString(TEXT("Kuru"), TEXT("Language"), Lang, GGameUserSettingsIni); GConfig->GetFloat(TEXT("Kuru"), TEXT("UiScale"), UiScale, GGameUserSettingsIni); GConfig->GetBool(TEXT("Kuru"), TEXT("Captions"), bCaptions, GGameUserSettingsIni); GConfig->GetBool(TEXT("Kuru"), TEXT("Steady"), bSteady, GGameUserSettingsIni); if (FParse::Param(FCommandLine::Get(), TEXT("KuruCaptions"))) bCaptions = true; if (FParse::Param(FCommandLine::Get(), TEXT("KuruSteady"))) bSteady = true; FParse::Value(FCommandLine::Get(), TEXT("KuruLang="), Lang); }
	if (Lang != TEXT("hi")) Lang = TEXT("en"); UiScale = FMath::Clamp(UiScale, 1.f, 1.25f);
	const bool bOk = Story.SetLanguage(Lang);
	if (Overlay) Overlay->SetTypography(UiScale, bOk && Lang == TEXT("hi"), Story.Text(TEXT("Menu.Now")));
	UE_LOG(LogKuru, Display, TEXT("KURU settings: text %s (%d), size %.2f"), *Lang, bOk, UiScale);
}

FKuruTask AKuruGameMode::Choose(FString Question, TArray<FString> Keys)
{
	TArray<FString> Texts; for (const FString& K : Keys) Texts.Add(Story.Text(K));
	const bool bWas = bControl; bControl = false; ChoiceIndex = 0;
	if (Keys.Num() == 1 && Question.IsEmpty())
	{
		if (Overlay) Overlay->SetPrompt(TEXT("E · ") + Texts[0]);
		UE_LOG(LogKuru, Display, TEXT("KURU direct action %s: %s"), *KeyName(EKeys::E), *Keys[0]);
		co_await Wait(.25f);
		co_await Until([this] { return bInteract; });
		if (Overlay) Overlay->SetPrompt(TEXT(""));
		Pick = Keys[0];
		bControl = bWas;
		co_return;
	}
	if (Overlay) Overlay->SetChoices(Question, Texts, 0);
	const float T0 = Time; int32 Done = -1;
	if (bAuto) { int32 Want = 0; FParse::Value(FCommandLine::Get(), TEXT("KuruPick="), Want); if (MenuPicks.Num()) { Want = MenuPicks[0]; MenuPicks.RemoveAt(0); } ChoiceIndex = FMath::Clamp(Want, 0, Texts.Num() - 1); if (Overlay) Overlay->SetChoices(Question, Texts, ChoiceIndex); }
	co_await Until([this, &Done, &Texts, &Question, T0]
	{
		const int32 N = Texts.Num(); int32 Was = ChoiceIndex;
		if (Pressed(EKeys::Down) || Pressed(EKeys::S)) ChoiceIndex = (ChoiceIndex + 1) % N;
		if (Pressed(EKeys::Up) || Pressed(EKeys::W)) ChoiceIndex = (ChoiceIndex + N - 1) % N;
		static const FKey Num[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four };
		for (int32 i = 0; i < FMath::Min(N, 4); ++i) if (Pressed(Num[i])) { ChoiceIndex = i; Done = i; }
		if (Was != ChoiceIndex && Overlay) Overlay->SetChoices(Question, Texts, ChoiceIndex);
		if (Time - T0 > (bAuto ? 2.5f : 0.4f) && bInteract) Done = ChoiceIndex;
		return Done >= 0;
	});
	Pick = Keys[Done];
	ChoiceIndex = Done;
	UE_LOG(LogKuru, Display, TEXT("KURU choose %s"), *Pick);
	if (Overlay) Overlay->SetChoices(TEXT(""), {}, 0);
	bControl = bWas;
}

FKuruTask AKuruGameMode::Reach(float X, float Z, FString Prompt, float Radius)
{
	Nav = FVector2D(X, Z);
	if (Marker) { Marker->SetActorLocation(ToUE(X, FMath::Max(MoveDy, Ground(X, Z)) + 0.3f, Z)); Marker->SetActorHiddenInGame(false); }
	co_await Until([this, X, Z, Radius, Prompt]
	{
		const bool bNear = FVector2D::Distance(Player->Pos, FVector2D(X, Z)) < Radius;
		if (Overlay) Overlay->SetPrompt(bNear && !Prompt.IsEmpty() ? TEXT("E · ") + Prompt : FString());
		return bNear && (bInteract || Prompt.IsEmpty());
	});
	if (Overlay) Overlay->SetPrompt(TEXT(""));
	if (Marker) Marker->SetActorHiddenInGame(true);
	Nav.Reset();
}

// ---------- the campaign as far as it is staged in Unreal ----------
FKuruTask AKuruGameMode::Run()
{
	Fade = 1.f;
	// title
	ApplySettings(false); SaveBinds(false);
	int32 KeptPick = -1; FParse::Value(FCommandLine::Get(), TEXT("KuruKept="), KeptPick); FString First = TEXT("D01"); const bool bGiven = FParse::Value(FCommandLine::Get(), TEXT("KuruChapter="), First); bool bContinue = FParse::Param(FCommandLine::Get(), TEXT("KuruContinue")); FString ReplayId;
	const bool bTitle = !bAuto || !bGiven || FParse::Param(FCommandLine::Get(), TEXT("KuruMenu"));
	if (Overlay && bTitle) Overlay->SetCard(Story.Text(TEXT("Menu.Retelling")), Story.Text(TEXT("Menu.Title")), Story.Text(TEXT("Menu.Field")));
	CastAs(TEXT("ila"), TEXT("ila"), 9, 262, 0);
	Spawn(TEXT("krishna"), TEXT("krishna"), 4.6f, 197, PI);
	{
		AKuruFigure* Own = Spawn(TEXT("chariot"), TEXT("chariot"), 3, 196, PI);
		TArray<UStaticMeshComponent*> Parts; Own->GetComponents(Parts);
		for (UStaticMeshComponent* C : Parts) if (C->GetStaticMesh()) { const FString N = C->GetStaticMesh()->GetName(); if (N.StartsWith(TEXT("Chariot_Canopy")) || N.StartsWith(TEXT("Chariot_Post"))) C->SetVisibility(false); }
	}
	{
		// the team of four, yoked ahead of the car (Web/src/actors.js Chariot)
		const float Yaw = PI, Xs[] = { -1.32f, -0.44f, 0.44f, 1.32f };
		for (int32 h = 0; h < 4; ++h) { AKuruFigure* Hs = Spawn(FString::Printf(TEXT("horse%d"), h), TEXT("horse"), 3 + Xs[h] * FMath::Cos(Yaw) + 3.0f * FMath::Sin(Yaw), 196 - Xs[h] * FMath::Sin(Yaw) + 3.0f * FMath::Cos(Yaw), Yaw, 0.92f); Hs->bHorse = true; Hs->Off = h * 0.27f; Hs->Phase = h * 0.4f; Hs->Sway = h * 2.3f; }
	}
	Populate();
	{
		Marker = GetWorld()->SpawnActor<AActor>();
		UPointLightComponent* L = NewObject<UPointLightComponent>(Marker); Marker->SetRootComponent(L); L->RegisterComponent();
		L->SetIntensity(2500.f); L->SetLightColor(FLinearColor(1.f, 0.82f, 0.5f)); L->SetAttenuationRadius(350.f); Marker->SetActorHiddenInGame(true);
	}
	if (bTitle)
	{
		co_await FadeTo(0.f, 1.5f);
		co_await Wait(bAuto ? 3.f : 0.5f);
	}
	// the title menu: continue from the latest save, begin again, or open any chapter
	{ FString Mp; if (FParse::Value(FCommandLine::Get(), TEXT("KuruMenuPicks="), Mp)) { TArray<FString> Ps; Mp.ParseIntoArray(Ps, TEXT("-")); for (const FString& P : Ps) MenuPicks.Add(FCString::Atoi(*P)); } }
	if (!bAuto || FParse::Param(FCommandLine::Get(), TEXT("KuruMenu")))
	{
		for (;;)
		{
			const FString At = Story.SavedAt(); TArray<FString> Opts; TArray<int32> Act; if (!At.IsEmpty()) { Opts.Add(Story.Text(TEXT("Menu.Continue")) + TEXT("  ·  ") + At); Act.Add(0); } Opts.Add(TEXT("Menu.Begin")); Act.Add(1); if (!Story.KeptAt(0).IsEmpty() || !Story.KeptAt(1).IsEmpty() || !Story.KeptAt(2).IsEmpty()) { Opts.Add(TEXT("Menu.Kept")); Act.Add(5); } Opts.Append({ TEXT("Menu.Open"), TEXT("Menu.Text"), TEXT("Menu.Keys"), TEXT("Menu.Leave") }); Act.Append({ 2, 3, 6, 4 });
			if (Overlay) Overlay->SetCard(Story.Text(TEXT("Menu.Retelling")), Story.Text(TEXT("Menu.Title")), TEXT(""));
			co_await Choose(TEXT(""), Opts); const int32 I = Act[ChoiceIndex];
			if (I == 6)
			{
				// keys: pick an action, then press the key it should have; a key already in use changes places with it
				constexpr int32 N = UE_ARRAY_COUNT(KuruPad);
				if (Overlay) Overlay->SetCard(TEXT(""), TEXT(""), TEXT(""));
				for (;;)
				{
					const TArray<FString> Rows = BindingRows();
					co_await Choose(Story.Text(TEXT("Menu.Keys")), Rows); const int32 Row = ChoiceIndex; if (Row == N + 1) break;
					if (Row == N) { Binds.Empty(); SaveBinds(true); if (bAuto) break; continue; }
					if (Overlay) Overlay->SetChoices(Story.Text(TEXT("Menu.Keys")), BindingRows(Row), Row);
					bCapturingKey = true;
					FKey Got;
					co_await Until([&] {
						if (bAuto) { Got = bPadHints ? EKeys::Gamepad_RightShoulder : EKeys::G; return true; }
						if (Pressed(EKeys::Escape) || Pressed(EKeys::Gamepad_Special_Right)) return true;
						const auto* PC = GetWorld()->GetFirstPlayerController();
						if (PC) Got = KuruAnyKey(PC);
						return Got.IsValid(); });
					bCapturingKey = false;
					if (Got.IsValid()) Rebind(Row, Got);
					if (Overlay) Overlay->SetChoices(Story.Text(TEXT("Menu.Keys")), BindingRows(), Row);
					co_await Wait(0.25f); if (bAuto) { co_await Wait(2.f); break; }
				}
				continue;
			}
			if (I == 5) { TArray<FString> Ks; for (int32 k = 0; k < 3; ++k) { const FString T = Story.KeptAt(k); Ks.Add(FString::Printf(TEXT("%s %d  ·  "), *Story.Text(TEXT("Menu.Place")), k + 1) + (T.IsEmpty() ? Story.Text(TEXT("Menu.Empty")) : T)); } Ks.Add(TEXT("Menu.Back")); co_await Choose(Story.Text(TEXT("Menu.Kept")), Ks); if (ChoiceIndex == 3 || Story.KeptAt(ChoiceIndex).IsEmpty()) continue; KeptPick = ChoiceIndex; break; }
			if (I == 0) { bContinue = true; break; } if (I == 1) break; if (I == 4) { FGenericPlatformMisc::RequestExit(false); co_await Wait(10.f); }
			if (I == 3)
			{
				// text language and interface size, kept between sessions; the voices stay English
				for (;;)
				{
					co_await Choose(Story.Text(TEXT("Menu.Text")), { Story.Text(TEXT("Menu.TextIs")) + TEXT("  ·  ") + (Lang == TEXT("hi") ? Story.Text(TEXT("Menu.HindiDraft")) : TEXT("English")), Story.Text(TEXT("Menu.Size")) + TEXT("  ·  ") + Story.Text(UiScale > 1.f ? TEXT("Menu.Large") : TEXT("Menu.Standard")), Story.Text(TEXT("Menu.Captions")) + TEXT("  ·  ") + Story.Text(bCaptions ? TEXT("Menu.On") : TEXT("Menu.Off")), Story.Text(TEXT("Menu.Steady")) + TEXT("  ·  ") + Story.Text(bSteady ? TEXT("Menu.On") : TEXT("Menu.Off")), TEXT("Menu.Back") });
					if (ChoiceIndex == 0) Lang = Lang == TEXT("hi") ? TEXT("en") : TEXT("hi"); else if (ChoiceIndex == 1) UiScale = UiScale > 1.f ? 1.f : 1.25f; else if (ChoiceIndex == 2) bCaptions = !bCaptions; else if (ChoiceIndex == 3) bSteady = !bSteady; else break;
					ApplySettings(true); if (bAuto) break;
				}
				continue;
			}
			static const TCHAR* Ids[] = { TEXT("D01"), TEXT("D02"), TEXT("D03"), TEXT("D04"), TEXT("D05"), TEXT("D06"), TEXT("D07"), TEXT("D08"), TEXT("D09"), TEXT("D10"), TEXT("D11"), TEXT("D12"), TEXT("D13"), TEXT("D14"), TEXT("D14N"), TEXT("D15"), TEXT("D16"), TEXT("D17"), TEXT("D18"), TEXT("A01"), TEXT("A02") };
			co_await Choose(Story.Text(TEXT("Menu.Open")), { TEXT("Menu.Days1"), TEXT("Menu.Days8"), TEXT("Menu.DaysN"), TEXT("Menu.Back") }); if (ChoiceIndex == 3) continue;
			const int32 From = ChoiceIndex * 7; TArray<FString> Names; for (int32 k = From; k < From + 7; ++k) { const FString Id = Ids[k]; Names.Add((Id == TEXT("D14N") ? Story.Text(TEXT("Menu.Night14")) : Id[0] == TEXT('A') ? Story.Text(TEXT("Menu.After")) : FString::Printf(TEXT("%s %d"), *Story.Text(TEXT("Menu.Day")), FCString::Atoi(*Id.Mid(1)))) + TEXT("  ·  ") + Story.Text(Id + TEXT(".Title")) + (Story.HasMark(Id) ? TEXT("  ·  ") + Story.Text(TEXT("Menu.Yours")) : FString())); } Names.Add(TEXT("Menu.Back")); if (Overlay) Overlay->SetCard(TEXT(""), TEXT(""), TEXT(""));
			co_await Choose(Story.Text(TEXT("Menu.Earlier")), Names); if (ChoiceIndex == 7) continue; First = Ids[From + ChoiceIndex]; ReplayId = First; break;
		}
	}
	co_await FadeTo(1.f, 0.8f);
	if (Overlay) Overlay->SetCard(TEXT(""), TEXT(""), TEXT(""));

	bStaged = true;
	// -KuruChapter=D02 (testing): play the story core through the earlier days on first answers, without staging them
	FString Err = Story.NewGame(TEXT("D01"));
	TArray<FString> Want; { FString W; if (FParse::Value(FCommandLine::Get(), TEXT("KuruWant="), W)) W.ParseIntoArray(Want, TEXT(",")); }
	if (KeptPick >= 0) { const bool bOk = Story.OpenKept(KeptPick); UE_LOG(LogKuru, Display, TEXT("KURU kept place %d opened %d: chapter %s beat %s"), KeptPick + 1, bOk, *Story.Chapter(), *Story.Beat()); if (bOk) First = Story.Chapter(); }
	else if (!ReplayId.IsEmpty()) { const bool bOk = Story.OpenMark(ReplayId); Story.bReplay = true; UE_LOG(LogKuru, Display, TEXT("KURU again %s, own answers %d"), *ReplayId, bOk); }
	else if (bContinue && !bGiven) { const bool bOk = Story.Continue(); UE_LOG(LogKuru, Display, TEXT("KURU continue %d: chapter %s beat %s"), bOk, *Story.Chapter(), *Story.Beat()); if (bOk) First = Story.Chapter(); }
	for (int32 Guard = 0; Err.IsEmpty() && Story.Chapter() != First && Guard < 4000; ++Guard)
	{
		if (Story.Finished()) { Err = Story.Advance(); continue; }
		const TArray<FString> Av = Story.Available(); if (!Av.Num()) { Err = TEXT("no completion at ") + Story.Beat(); break; }
		// -KuruWant=a,b (testing): take these answers where they are open, to reach branches the first answers never do
		FString Take = Av[0]; for (const FString& W : Want) if (Av.Contains(W)) Take = W;
		Story.Complete(Take);
	}
	UE_LOG(LogKuru, Display, TEXT("KURU new game: chapter %s beat %s %s"), *Story.Chapter(), *Story.Beat(), *Err);
	if (KeptPick < 0 && !bContinue && !bGiven) Story.Mark();
	Player = Spawn(TEXT("arjuna"), TEXT("arjuna"), 2, 286, PI);
	CamYaw = PI;
	if (Overlay) Overlay->SetCard(Story.Day() > 18 ? Story.Text(TEXT("Menu.After")) : FString::Printf(TEXT("%s %d"), *Story.Text(TEXT("Menu.Day")), Story.Day()), Story.Text(Story.ChapterTitleKey()), TEXT(""));
	co_await Wait(2.6f);
	if (Overlay) Overlay->SetCard(TEXT(""), TEXT(""), TEXT(""));
	if (Story.Chapter() == TEXT("D01")) co_await FadeTo(0.f, 1.2f);

	auto Save = [this] { UE_LOG(LogKuru, Display, TEXT("KURU reached beat %s; saved %s"), *Story.Beat(), *Story.Autosave()); if (Overlay) Overlay->SetToast(Story.Text(TEXT("Menu.Saved"))); ToastUntil = Time + 2.2f; };
	for (;;)
	{
		const FString B = Story.Beat();
		if (B == TEXT("D01.Knot")) co_await Knot();
		else if (B == TEXT("D01.Yard")) co_await Yard();
		else if (B == TEXT("D01.Board")) co_await Board();
		else if (B == TEXT("D01.Alongside")) co_await Alongside();
		else if (B == TEXT("D01.Between")) co_await Between();
		else if (B == TEXT("D01.Memory")) co_await Memory();
		else if (B == TEXT("D01.Crisis")) co_await Crisis();
		else if (B == TEXT("D01.Question")) co_await Question();
		else if (B == TEXT("D01.Teaching")) co_await Teaching();
		else if (B == TEXT("D01.Vastness")) co_await Vastness();
		else if (B == TEXT("D01.Conches")) co_await Conches();
		else if (B == TEXT("D01.BrokenLine")) co_await BrokenLine();
		else if (B == TEXT("D01.Grove")) co_await Grove();
		else if (B == TEXT("D01.Channel")) co_await Channel();
		else if (B == TEXT("D01.Reconnect")) co_await Reconnect();
		else if (B == TEXT("D01.Roll")) co_await Roll();
		else if (B == TEXT("D02.Open")) co_await D02Open();
		else if (B == TEXT("D02.Wind")) co_await D02Wind();
		else if (B == TEXT("D02.Kalinga")) co_await D02Kalinga();
		else if (B == TEXT("D02.Turn")) co_await D02Turn();
		else if (B == TEXT("D02.Close")) co_await D02Close();
		else if (B == TEXT("D03.Open")) co_await D03Open();
		else if (B == TEXT("D03.Palm")) co_await D03Palm();
		else if (B == TEXT("D03.Down")) co_await D03Down();
		else if (B == TEXT("D03.Return")) co_await D03Return();
		else if (B == TEXT("D03.Close")) co_await D03Close();
		else if (B == TEXT("D04.Open")) co_await D04Open();
		else if (B == TEXT("D04.Rise")) co_await D04Rise();
		else if (B == TEXT("D04.Sky")) co_await D04Sky();
		else if (B == TEXT("D04.Farewell")) co_await D04Farewell();
		else if (B == TEXT("D04.Close")) co_await D04Close();
		else if (B == TEXT("D05.Open")) co_await D05Open();
		else if (B == TEXT("D05.Calls")) co_await D05Calls();
		else if (B == TEXT("D05.Bench")) co_await D05Bench();
		else if (B == TEXT("D06.Open")) co_await D06Open();
		else if (B == TEXT("D06.Turn")) co_await D06Turn();
		else if (B == TEXT("D06.Close")) co_await D06Close();
		else if (B == TEXT("D07.Open")) co_await D07Open();
		else if (B == TEXT("D07.Turn")) co_await D07Turn();
		else if (B == TEXT("D07.Close")) co_await D07Close();
		else if (B == TEXT("D08.Open")) co_await D08Open();
		else if (B == TEXT("D08.Turn")) co_await D08Turn();
		else if (B == TEXT("D08.Close")) co_await D08Close();
		else if (B == TEXT("D09.Open")) co_await D09Open();
		else if (B == TEXT("D09.Turn")) co_await D09Turn();
		else if (B == TEXT("D09.Close")) co_await D09Close();
		else if (B == TEXT("D10.Open")) co_await D10Open();
		else if (B == TEXT("D10.Turn")) co_await D10Turn();
		else if (B == TEXT("D10.Close")) co_await D10Close();
		else if (B == TEXT("D11.Open")) co_await D11Open();
		else if (B == TEXT("D11.Turn")) co_await D11Turn();
		else if (B == TEXT("D11.Close")) co_await D11Close();
		else if (B == TEXT("D12.Open")) co_await D12Open();
		else if (B == TEXT("D12.Turn")) co_await D12Turn();
		else if (B == TEXT("D12.Close")) co_await D12Close();
		else if (B == TEXT("D13.Open")) co_await D13Open();
		else if (B == TEXT("D13.Turn")) co_await D13Turn();
		else if (B == TEXT("D13.Close")) co_await D13Close();
		else if (B == TEXT("D14.Open")) co_await D14Open();
		else if (B == TEXT("D14.Turn")) co_await D14Turn();
		else if (B == TEXT("D14.Close")) co_await D14Close();
		else if (B == TEXT("D14N.Open")) co_await D14NOpen();
		else if (B == TEXT("D14N.Turn")) co_await D14NTurn();
		else if (B == TEXT("D14N.Close")) co_await D14NClose();
		else if (B == TEXT("D15.Open")) co_await D15Open();
		else if (B == TEXT("D15.Turn")) co_await D15Turn();
		else if (B == TEXT("D15.Close")) co_await D15Close();
		else if (B == TEXT("D16.Open")) co_await D16Open();
		else if (B == TEXT("D16.Turn")) co_await D16Turn();
		else if (B == TEXT("D16.Close")) co_await D16Close();
		else if (B == TEXT("D17.Open")) co_await D17Open();
		else if (B == TEXT("D17.Turn")) co_await D17Turn();
		else if (B == TEXT("D17.Close")) co_await D17Close();
		else if (B == TEXT("D18.Open")) co_await D18Open();
		else if (B == TEXT("D18.Turn")) co_await D18Turn();
		else if (B == TEXT("D18.Close")) co_await D18Close();
		else if (B == TEXT("A01.Open")) co_await A01Open();
		else if (B == TEXT("A01.Turn")) co_await A01Turn();
		else if (B == TEXT("A01.Close")) co_await A01Close();
		else if (B == TEXT("A02.Open")) co_await A02Open();
		else if (B == TEXT("A02.Turn")) co_await A02Turn();
		else if (B == TEXT("A02.Close")) co_await A02Close();
		else if (B == TEXT("@end"))
		{
			// the day is done: on to the next chapter if this build stages it
			if (Story.Chapter() != TEXT("D01") && Story.Chapter() != TEXT("D02") && Story.Chapter() != TEXT("D03") && Story.Chapter() != TEXT("D04") && Story.Chapter() != TEXT("D05") && Story.Chapter() != TEXT("D06") && Story.Chapter() != TEXT("D07") && Story.Chapter() != TEXT("D08") && Story.Chapter() != TEXT("D09") && Story.Chapter() != TEXT("D10") && Story.Chapter() != TEXT("D11") && Story.Chapter() != TEXT("D12") && Story.Chapter() != TEXT("D13") && Story.Chapter() != TEXT("D14") && Story.Chapter() != TEXT("D14N") && Story.Chapter() != TEXT("D15") && Story.Chapter() != TEXT("D16") && Story.Chapter() != TEXT("D17") && Story.Chapter() != TEXT("D18") && Story.Chapter() != TEXT("A01")) break;
			if (Story.bReplay) { bAgainDone = true; break; }
			const FString E2 = Story.Advance(); Story.Mark(); UE_LOG(LogKuru, Display, TEXT("KURU advance -> chapter %s beat %s %s"), *Story.Chapter(), *Story.Beat(), *E2);
			FString StopAt;
			if (bAuto && FParse::Value(FCommandLine::Get(), TEXT("KuruStopAt="), StopAt) && Story.Chapter() == StopAt)
			{
				FGenericPlatformMisc::RequestExit(false);
				co_return;
			}
			if (Story.Beat() == B) break;
			co_await FadeTo(1.f, 0.6f); ResetStage(); ClearDayProps(); if (Overlay) { Overlay->SetObjective(TEXT("")); Overlay->SetCard(Story.Day() > 18 ? Story.Text(TEXT("Menu.After")) : FString::Printf(TEXT("%s %d"), *Story.Text(TEXT("Menu.Day")), Story.Day()), Story.Text(Story.ChapterTitleKey()), TEXT("")); }
			co_await Wait(3.f); if (Overlay) Overlay->SetCard(TEXT(""), TEXT(""), TEXT(""));
			Save(); continue;
		}
		else break;
		if (Story.Beat() == B) { UE_LOG(LogKuru, Error, TEXT("KURU beat %s did not advance"), *B); break; }
		Save();
	}
	if (Overlay) Overlay->SetObjective(TEXT(""));
	co_await Wait(1.5f);
	co_await FadeTo(1.f, 1.2f);
	if (Overlay) { Overlay->SetToast(TEXT("")); if (bAgainDone) Overlay->SetCard(Story.Text(TEXT("Menu.AgainHead")), Story.Text(Story.ChapterTitleKey()), Story.Text(TEXT("Menu.AgainEnd"))); else if (Story.Chapter() == TEXT("A02") && Story.Finished()) Overlay->SetCard(Story.Text(TEXT("Menu.Title")), Story.Text(TEXT("A02.Title")), Story.Text(TEXT("Menu.TellingEnds"))); else Overlay->SetCard(Story.Text(TEXT("Menu.Title")), Story.Text(TEXT("Menu.StopsHere")), TEXT("")); }
	UE_LOG(LogKuru, Display, TEXT("KURU end of staged content"));
	co_await Wait(bAuto ? 4.f : 600.f);
	FGenericPlatformMisc::RequestExit(false);
}

FKuruTask AKuruGameMode::VasuCall()
{
	USoundWave* Bell = KuruSfx(TEXT("Sfx_Bell"));
	Sfx(Bell,.58f,1.f); co_await Wait(.28f);
	Sfx(Bell,.5f,1.19f); co_await Wait(.38f);
	Sfx(Bell,.61f,.79f); co_await Wait(.53f);
}

void AKuruGameMode::IlaDetail(AKuruFigure* Ila, UStaticMeshComponent* Prop)
{
	const FVector Forward(FMath::Sin(Ila->YawRad), 0, FMath::Cos(Ila->YawRad));
	const FVector Side(Forward.Z, 0, -Forward.X);
	const FVector P = Prop->GetComponentLocation() * .01;
	const FVector At(P.X, P.Z, P.Y);
	if (Prop == Ila->Bell.Get())
		Shot(At + Forward*.71 + Side*.22 + FVector(0,.1,0), At - FVector(0,.012,0), 26.f);
	else
		Shot(At + Side*.48 + Forward*.55 + FVector(0,.08,0), At - Side*.095 - FVector(0,.05,0), 27.f);
}

FKuruTask AKuruGameMode::Knot()
{
	AKuruFigure* Ila = Figures[TEXT("ila")];
	Ila->Face(9.3f, 260);
	Ila->SetPose("work");
	Ila->HoldBell();
	float RingAt = Time;
	OnTick = [this, Ila, RingAt](float) mutable
	{
		if (Time < RingAt) return;
		RingAt = Time + 4.8f;
		Sfx(KuruSfx(TEXT("Sfx_Bell")), .85f, 1.f, &Ila->Pos);
	};
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Knot.Obj")));
	bControl = true;
	co_await Reach(9 - 0.4f, 262 + 1.3f, Story.Text(TEXT("Action.Attendant")));
	if (Overlay) Overlay->SetObjective(TEXT(""));
	OnTick = nullptr;
	bControl = false;
	Player->Place(9 - 0.4f, 262 + 1.3f, 0); Player->Face(Ila->Pos.X, Ila->Pos.Y); Ila->Face(Player->Pos.X, Player->Pos.Y);
	co_await Wait(0.5f);
	if (Ila->Bell.IsValid())
	{
		IlaDetail(Ila, Ila->Bell.Get());
		Sfx(KuruSfx(TEXT("Sfx_Bell")), .55f, 1.f);
		UE_LOG(LogKuru, Display, TEXT("KURU knot: bell on thread"));
		co_await Wait(.6f);
	}
	co_await Say(TEXT("D01.Knot.Ila.01"), Ila);
	TwoShot(Player, Ila, 2.65f, FVector2D(0.75f, 0.45f));
	co_await Say(TEXT("D01.Knot.Arjuna.01"), Player);
	Talk(Ila,TEXT("ila"),Player);
	for (const TCHAR* K : { TEXT("D01.Knot.Ila.02"), TEXT("D01.Knot.Ila.03"), TEXT("D01.Knot.Ila.04"), TEXT("D01.Knot.Arjuna.02"), TEXT("D01.Knot.Ila.05") }) co_await Say(K);
	co_await Choose(TEXT(""), { TEXT("D01.Knot.Choice.Tune"), TEXT("D01.Knot.Choice.Face") });
	const bool bTune = Pick.EndsWith(TEXT("Tune"));
	if (bTune)
	{
		co_await Say(TEXT("D01.Knot.Ila.Tune"));
		co_await VasuCall();
	}
	else
	{
		Talk();
		auto* Turn = Ila->WrapLeftHand(true);
		if (Turn)
		{
			IlaDetail(Ila, Turn);
			UE_LOG(LogKuru, Display, TEXT("KURU knot: two turns shown"));
		}
		co_await Say(TEXT("D01.Knot.Ila.Face"), Ila);
		if (Turn) Turn->DestroyComponent();
		Talk(Ila,TEXT("ila"),Player);
	}
	TwoShot(Player, Ila, 2.65f, FVector2D(0.75f, 0.45f));
	Ila->PutAwayBell();
	Ila->SetPose("stand");
	co_await Choose(TEXT(""), { TEXT("D01.Knot.Choice.Promise"), TEXT("D01.Knot.Choice.NoPromise") });
	const bool bPromise = Pick.EndsWith(TEXT(".Promise"));
	co_await Say(bPromise ? TEXT("D01.Knot.Ila.Promise") : TEXT("D01.Knot.Ila.NoPromise"));
	Talk();
	bCine = false; bControl = true;
	const FString Done = !bPromise ? TEXT("no_promise") : bTune ? TEXT("promise_tune") : TEXT("promise_face");
	const int32 R = Story.Complete(Done);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s, promise fact D01.Met.Ila=%d"), *Done, R, *Story.Beat(), Story.Has(TEXT("D01.Met.Ila")) ? 1 : 0);
}

// The men of the camp at the browser build's places (Web/src/game.js populateCamp): standing, working, or sitting on their logs.
void AKuruGameMode::Populate()
{
	static const struct { float X, Z; const TCHAR* Pose; } Spots[] = {
		{ -13.f, 214.f, TEXT("stand") },
		{ -14.2f, 214.9f, TEXT("stand") },
		{ -12.6f, 215.8f, TEXT("stand") },
		{ 6.f, 211.f, TEXT("stand") },
		{ 7.2f, 211.8f, TEXT("stand") },
		{ 9.f, 205.5f, TEXT("work") },
		{ -9.f, 206.f, TEXT("stand") },
		{ -10.2f, 206.6f, TEXT("stand") },
		{ -11.f, 198.f, TEXT("stand") },
		{ -12.3f, 198.9f, TEXT("stand") },
		{ -10.6f, 199.6f, TEXT("stand") },
		{ 12.f, 194.f, TEXT("work") },
		{ 17.f, 197.5f, TEXT("stand") },
		{ 18.2f, 198.3f, TEXT("stand") },
		{ -16.f, 190.f, TEXT("work") },
		{ 9.f, 188.f, TEXT("stand") },
		{ 10.1f, 189.f, TEXT("stand") },
		{ -6.f, 277.5f, TEXT("sit") },
		{ -7.4f, 275.4f, TEXT("sit") },
		{ 12.f, 271.6f, TEXT("work") },
		{ 20.f, 241.4f, TEXT("sit") },
		{ -18.f, 248.5f, TEXT("work") },
		{ 15.f, 251.6f, TEXT("work") },
		{ -8.f, 215.5f, TEXT("sit") },
		{ 24.5f, 213.2f, TEXT("stand") },
		{ 5.f, 204.f, TEXT("stand") },
		{ 14.f, 201.5f, TEXT("work") },
		{ 21.6f, 242.6f, TEXT("sit") },
		{ 19.f, 243.f, TEXT("sit") },
		{ -9.5f, 216.6f, TEXT("sit") },
		{ -6.8f, 217.f, TEXT("stand") },
		{ 36.f, 250.f, TEXT("sit") },
		{ 37.6f, 251.4f, TEXT("sit") },
		{ 35.2f, 252.2f, TEXT("stand") },
		{ 44.f, 228.f, TEXT("work") },
		{ 46.f, 229.5f, TEXT("stand") },
		{ -24.f, 262.f, TEXT("sit") },
		{ -25.6f, 263.4f, TEXT("sit") },
		{ 30.f, 270.f, TEXT("stand") },
		{ 31.3f, 270.8f, TEXT("stand") },
		{ -12.f, 232.f, TEXT("stand") },
		{ -13.4f, 232.8f, TEXT("stand") },
		{ 11.f, 224.f, TEXT("work") },
		{ 26.f, 213.6f, TEXT("sit") },
		{ 23.f, 211.6f, TEXT("sit") },
		{ -17.f, 251.6f, TEXT("sit") },
		{ -19.6f, 250.4f, TEXT("stand") },
		{ -30.f, 236.f, TEXT("work") },
		{ 33.f, 232.f, TEXT("stand") },
		{ 34.2f, 233.1f, TEXT("stand") },
		{ -21.f, 206.f, TEXT("stand") },
		{ 21.f, 259.f, TEXT("work") },
	};
	int32 i = 0;
	for (const auto& S : Spots)
	{
		if (FVector2D::Distance(FVector2D(S.X, S.Z), FVector2D(-13, 232)) < 3.5f) { ++i; continue; }   // the practice ring is kept clear
		AKuruFigure* H = Spawn(FString::Printf(TEXT("camp%d"), i), i % 3 == 2 ? TEXT("soldier") : TEXT("man"), S.X, S.Z, i * 1.7f, 0.95f + (i % 4) * 0.03f);
		H->SetPose(S.Pose); if (FName(S.Pose) == FName("sit")) { H->Dy = -0.52f; H->Apply(); }
		++i;
	}
	// men crossing the lanes
	static const float Routes[][4] = { {-3, 282, -3, 222}, {6, 230, 22, 262}, {-20, 240, 10, 208}, {28, 206, -26, 212}, {-34, 226, -8, 262} };
	for (const float* R : Routes) { AKuruFigure* H = Spawn(FString::Printf(TEXT("walker%d"), i++), TEXT("man"), R[0], R[1], 0); H->WalkTo = FVector2D(R[2], R[3]); H->WalkSpeed = 1.25f; }
}

FKuruTask AKuruGameMode::Exchange(TArray<FString> Cues, TArray<float> AnticipationMs, AKuruFigure* Rival)
{
	std::vector<kuru::RivalIntent> Pattern;
	for (int32 i = 0; i < Cues.Num(); ++i) { kuru::RivalIntent R; R.cue = TCHAR_TO_UTF8(*Cues[i]); R.answer = (Cues[i] == TEXT("draw") || Cues[i] == TEXT("open") || Cues[i] == TEXT("gap")) ? kuru::Answer::Act : (Cues[i] == TEXT("trunk") || Cues[i] == TEXT("step") || Cues[i] == TEXT("archer") || Cues[i] == TEXT("low") || Cues[i] == TEXT("thrust") || Cues[i] == TEXT("dhigh") || Cues[i] == TEXT("msweep")) ? kuru::Answer::Evade : kuru::Answer::Brace; R.anticipationMs = AnticipationMs[i]; Pattern.push_back(R); }
	kuru::Exchange Ex(Pattern, kuru::ExchangeTuning::For(kuru::Assist::Heroic, true));
	Ex.Start();
	ExGrades.Reset();
	const bool bWas = bControl; bControl = false;
	float Last = Time, Feedback = 0.f, PoseT = 0.f; FString Grade; bool bAnswered = false;
	co_await Until([&]
	{
		const float Dt = Time - Last; Last = Time;
		const int32 Beat = FMath::Min(Ex.Beat(), Cues.Num() - 1);
		const bool bEvade = Pattern[Beat].answer == kuru::Answer::Evade;
		const bool bAct = Pattern[Beat].answer == kuru::Answer::Act;
		bool bBrace = Pressed(EKeys::SpaceBar), bStep = Pressed(EKeys::LeftShift) || (Pressed(EKeys::RightShift) && !Binds.FindKey(EKeys::RightShift));
		// the unattended run answers each cue as its window opens
		bool bLoose = bAct && (Pressed(EKeys::F) || (Pressed(EKeys::LeftMouseButton) && !Binds.FindKey(EKeys::LeftMouseButton)));
		if (bAuto && Ex.CurrentPhase() == kuru::Phase::Response && !bAnswered) { bAnswered = true; int32 Want = 0; FParse::Value(FCommandLine::Get(), TEXT("KuruPick="), Want); (bAct ? bLoose : (bEvade || (Want == 1 && Cues[Beat] == TEXT("breath"))) ? bStep : bBrace) = true; }
		if (bLoose) { Ex.Press(kuru::Answer::Act); Player->SetPose(bMace ? "strike" : "bow"); if (bMace) PoseT = 0.5f; if (OnWindow) OnWindow(TEXT("loosed")); }
		if (bBrace) { Ex.Press(kuru::Answer::Brace); Player->SetPose("brace"); PoseT = 0.45f; }
		if (bStep) { Ex.Press(kuru::Answer::Evade); Player->SetPose("evade"); PoseT = 0.45f; }
		Ex.Tick(Dt * 1000.f);
		for (const kuru::ExchangeEvent& E : Ex.DrainEvents())
		{
			if (E.kind == kuru::ExchangeEvent::CueStarted) { bAnswered = false; if (Rival) Rival->SetPose("windup"); if (bAct) Player->SetPose(bMace ? "windup" : "bow"); }
			if (E.kind == kuru::ExchangeEvent::WindowOpened) { if (Rival) Rival->SetPose("strike"); if (OnWindow) OnWindow(Cues[FMath::Clamp(E.beat, 0, Cues.Num() - 1)]); }
			if (E.kind == kuru::ExchangeEvent::Graded) { Grade = E.grade == kuru::Grade::Clean ? Story.Text(TEXT("Action.Clean")) : E.grade == kuru::Grade::Imperfect ? Story.Text(TEXT("Action.Barely")) : Story.Text(TEXT("Action.Struck")); Feedback = 0.9f; ExGrades.Add(E.grade == kuru::Grade::Clean ? 0 : E.grade == kuru::Grade::Imperfect ? 1 : 2); if (OnWindow) OnWindow(TEXT("graded")); if (Rival) Rival->SetPose(RivalRest); UE_LOG(LogKuru, Display, TEXT("KURU exchange beat %d: %s"), E.beat, *Grade); }
			if (E.kind == kuru::ExchangeEvent::Staggered) { Player->SetPose("slump"); PoseT = 1.f; }
		}
		if (PoseT > 0.f && (PoseT -= Dt) <= 0.f) Player->SetPose(bRiding ? "rail" : bMace ? "stand" : "bow");
		Feedback -= Dt;
		const kuru::Phase Ph = Ex.CurrentPhase();
		const int32 Next = FMath::Min(Ex.Beat(), Cues.Num() - 1);
		const auto Answer = Pattern[Next].answer;
		const bool Act = Answer == kuru::Answer::Act, Evade = Answer == kuru::Answer::Evade;
		const TCHAR* Action = Act ? (bMace ? TEXT("Action.Strike") : TEXT("Action.Loose"))
			: Evade ? (bRiding ? TEXT("Action.Lean") : TEXT("Action.Aside")) : TEXT("Menu.KeyBrace");
		const FString BoundKey = KeyName(Act ? EKeys::F : Evade ? EKeys::LeftShift : EKeys::SpaceBar)
			+ TEXT(" · ") + Story.Text(Action);
		FString Prompt;
		if (Ph == kuru::Phase::Response) Prompt = BoundKey;
		else if (Ph == kuru::Phase::Anticipation) Prompt = Story.Text(TEXT("Cue.") + Cues[Next]) + TEXT("   ·   ") + BoundKey;
		else if (Feedback > 0.f) Prompt = Grade;
		else if (Ph == kuru::Phase::Staggered) Prompt = Story.Text(TEXT("Action.Breathe"));
		if (Overlay) Overlay->SetPrompt(Prompt);
		return Ex.Finished();
	});
	ExClean = Ex.CleanCount(); ExStaggers = Ex.Staggers();
	if (Overlay) Overlay->SetPrompt(TEXT(""));
	if (Rival) Rival->SetPose(RivalRest);
	RivalRest = "spear";
	Player->SetPose(bRiding ? "rail" : bMace ? "stand" : "bow"); bControl = bWas; OnWindow = nullptr;
}

// Day 1, the practice yard: two boys with staffs, and Nakula teaching them to read a shoulder. Ported from Web/src/day01.js 'D01.Yard'.
FKuruTask AKuruGameMode::Yard()
{
	const float YX = -13, YZ = 232;
	AKuruFigure* Nak = Spawn(TEXT("nakula"), TEXT("nakula"), YX + 4.5f, YZ + 1.5f); Nak->Face(YX, YZ);
	AKuruFigure* B1 = Spawn(TEXT("boy1"), TEXT("man"), YX - 1.2f, YZ, 0, 0.74f); B1->Face(YX + 1, YZ);
	AKuruFigure* B2 = Spawn(TEXT("boy2"), TEXT("man"), YX + 1.2f, YZ, 0, 0.70f); B2->Face(YX - 1, YZ);
	for (AKuruFigure* B : { B1, B2 }) { B->Give(1.25f, 0.02f, FLinearColor(0.10f, 0.05f, 0.02f)); B->SetPose("spear"); }
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Yard.Obj")));
	bControl = true;
	bool bSpar = true, bHeard = false; FString Done; const float T0 = Time;
	Nav = FVector2D(YX, YZ + 2.4f);
	if (Marker) { Marker->SetActorLocation(ToUE(YX, Ground(YX, YZ + 2.4f) + 0.3f, YZ + 2.4f)); Marker->SetActorHiddenInGame(false); }
	TOptional<FKuruTask> Line;
	co_await Until([&]
	{
		// the boys' drill: wind up, strike and brace, recover
		if (bSpar) { const float Ph = FMath::Fmod(Time - T0, 2.8f); B1->SetPose(Ph < 0.8f ? "windup" : Ph < 1.5f ? "strike" : "spear"); B2->SetPose(Ph >= 0.8f && Ph < 1.5f ? "brace" : "spear"); }
		const float D = FVector2D::Distance(Player->Pos, FVector2D(YX, YZ + 2.4f));
		if (!bHeard && D < 11.f) { bHeard = true; Line.Emplace(Say(TEXT("D01.Yard.Nakula.01"))); Line->Start(); }
		if (Overlay && (!Line || Line->Done())) Overlay->SetPrompt(D < 2.4f ? TEXT("E · ") + Story.Text(TEXT("Action.Ring")) : FString());
		if (D < 2.4f && bInteract && (!Line || Line->Done())) Done = TEXT("practised");
		if (FVector2D::Distance(Player->Pos, FVector2D(3, 196)) < 12.f) Done = TEXT("walked_on");
		return !Done.IsEmpty();
	});
	if (Marker) Marker->SetActorHiddenInGame(true);
	if (Overlay) Overlay->SetPrompt(TEXT(""));
	Nav.Reset(); bSpar = false;
	if (Done == TEXT("practised"))
	{
		bControl = false; Player->Place(YX + 1.3f, YZ, 0); Player->Face(YX - 1, YZ); B2->WalkTo = FVector2D(YX + 3.5f, YZ - 3); B2->WalkSpeed = 1.6f; B1->SetPose("spear"); B1->Face(YX + 1.3f, YZ);
		TwoShot(B1, Player, 4.6f, FVector2D(0, 1)); CineFov = 38.f;
		co_await Say(TEXT("D01.Yard.Nakula.02"));
		co_await Exchange({ TEXT("shoulder"), TEXT("step"), TEXT("shoulder") }, { 1400.f, 1300.f, 1100.f }, B1);
		UE_LOG(LogKuru, Display, TEXT("KURU exchange finished: %d clean, %d staggers"), ExClean, ExStaggers);
		co_await Say(TEXT("D01.Yard.Nakula.03"));
		bCine = false; bControl = true; Player->SetPose("stand");
	}
	const int32 R = Story.Complete(Done);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Done, R, *Story.Beat());
}

// Day 1, finding the chariot: Krishna at the horses, and stepping up behind the wheel. Ported from 'D01.Board'.
FKuruTask AKuruGameMode::Board()
{
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Board.Obj")));
	AKuruFigure* Car = Figures[TEXT("chariot")]; AKuruFigure* Kr = Figures[TEXT("krishna")];
	const float Yaw = Car->YawRad, BX = Car->Pos.X + FMath::Cos(Yaw) * 1.7f - FMath::Sin(Yaw) * 1.5f, BZ = Car->Pos.Y - FMath::Sin(Yaw) * 1.7f - FMath::Cos(Yaw) * 1.5f;
	bControl = true; Nav = FVector2D(BX, BZ);
	if (Marker) { Marker->SetActorLocation(ToUE(BX, Ground(BX, BZ) + 0.3f, BZ)); Marker->SetActorHiddenInGame(false); }
	co_await Until([&] { return FVector2D::Distance(Player->Pos, Car->Pos) < 9.f; });
	// he speaks as Arjuna comes up; the walk is not interrupted
	Kr->Face(Player->Pos.X, Player->Pos.Y);
	for (const TCHAR* K : { TEXT("D01.Board.Krishna.01"), TEXT("D01.Board.Arjuna.01"), TEXT("D01.Board.Krishna.02") }) co_await Say(K);
	co_await Reach(BX, BZ, Story.Text(TEXT("D02.Open.Board")), 1.8f);
	Mount();
	co_await Wait(2.5f);
	const int32 R = Story.Complete(TEXT("boarded"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete boarded -> result %d, next beat %s"), R, *Story.Beat());
}

// ---------- the car ----------
void AKuruGameMode::Mount()
{
	bRiding = true; Player->Speed = 0.f; Player->SetPose("rail"); KrPose = "reins"; KrYawOff = 0.f; RiderDrop = 0.f;
	CamYaw = Figures[TEXT("chariot")]->YawRad; CamPitch = 0.2f; UpdateCar(0.f);
}

// Moves the car along its path, and carries the team and the two riders with it (seats as in Web/src/actors.js Chariot).
void AKuruGameMode::UpdateCar(float Dt)
{
	if (!bRiding) return;
	AKuruFigure* Car = Figures[TEXT("chariot")];
	const FVector2D Previous = Car->Pos;
	if (CarPath.Num())
	{
		FVector2D D = CarPath[0] - Car->Pos; const float Dist = D.Size();
		float Left = Dist; for (int32 i = 1; i < CarPath.Num(); ++i) Left += FVector2D::Distance(CarPath[i - 1], CarPath[i]);
		const float Want = FMath::Min(CarMax, FMath::Max(1.2f, Left * 0.8f));
		CarSpeed += FMath::Clamp(Want - CarSpeed, -6.f * Dt, 2.5f * Dt);
		if (Dist < FMath::Max(0.6f, CarSpeed * 0.5f) && CarPath.Num() > 1) CarPath.RemoveAt(0);
		else if (Dist < 0.5f) { CarPath.Reset(); }
		else
		{
			D /= Dist; const float Turn = FMath::FindDeltaAngleRadians(Car->YawRad, FMath::Atan2(D.X, D.Y));
			// the last mark passed abeam inside the turning circle counts as reached, or the car would ring it for ever
			if (CarPath.Num() == 1 && Dist < 2.6f && FMath::Abs(Turn) > 1.0f) { CarPath.Reset(); return; }
			Car->YawRad += FMath::Clamp(Turn, -1.1f * Dt, 1.1f * Dt);
			Car->Pos += FVector2D(FMath::Sin(Car->YawRad), FMath::Cos(Car->YawRad)) * CarSpeed * Dt;
		}
	}
	else CarSpeed = FMath::Max(0.f, CarSpeed - 6.f * Dt);
	Car->Apply();
	const float Yaw = Car->YawRad, Sn = FMath::Sin(Yaw), Cs = FMath::Cos(Yaw), Y0 = Ground(Car->Pos.X, Car->Pos.Y);
	auto At = [&](AKuruFigure* F, float Lx, float Lz, float Up)
	{
		F->Pos = Car->Pos + FVector2D(Lx * Cs + Lz * Sn, -Lx * Sn + Lz * Cs); F->YawRad = Yaw;
		if (Up >= 0.f) F->Dy = Y0 + Up - Ground(F->Pos.X, F->Pos.Y);
		F->Apply();
	};
	static const float Xs[] = { -1.32f, -0.44f, 0.44f, 1.32f };
	for (int32 h = 0; h < 4; ++h) if (AKuruFigure* Hs = Figures[FString::Printf(TEXT("horse%d"), h)])
	{
		Hs->Speed = CarSpeed;
		At(Hs, Xs[h], 3.0f, -1.f);
	}
	RoadDust(Previous, CarSpeed, Dt);
	if (!bKrAfoot) { AKuruFigure* Kr = Figures[TEXT("krishna")]; At(Kr, 0.27f, 0.36f, 0.87f); Kr->YawRad = Yaw + KrYawOff; Kr->SetPose(KrPose); Kr->Apply(); }
	At(Figures[TEXT("arjuna")], -0.24f, -0.42f, 0.87f - RiderDrop);
	// the view swings round behind the car as it turns, unless the player is looking about
	if (!bLooking && Time - LastLook > 1.6f && CarSpeed > 0.5f) CamYaw += FMath::FindDeltaAngleRadians(CamYaw, Yaw) * FMath::Min(1.f, Dt * 0.9f);
}

FKuruTask AKuruGameMode::DriveTo(TArray<FVector2D> Points, float MaxSpeed)
{
	CarPath = MoveTemp(Points); CarMax = MaxSpeed;
	co_await Until([this] { return CarPath.Num() == 0; });
}

// Recognise either brother first; the player can still turn and call the other.
FKuruTask AKuruGameMode::Alongside()
{
	if (!bRiding) { Figures[TEXT("chariot")]->Place(3, 196, PI); Mount(); }
	AKuruFigure* Bh = Spawn(TEXT("bhima"), TEXT("bhima"), -46, 121, 0), *Yu = Spawn(TEXT("yudhishthira"), TEXT("yudhishthira"), 38, 127, 0);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Alongside.Obj")));
	co_await DriveTo({ FVector2D(2, 182), FVector2D(0, 170) }, 5.f);
	const TArray<FString> Keys = { TEXT("D01.Alongside.Arjuna.Bhima"), TEXT("D01.Alongside.Arjuna.Yudhishthira") };
	RecKnown.Reset();
	CamYaw = PI + .53f; CamPitch = -.06f;
	const TArray<FVector> Targets = {FVector(-42, Ground(-44,119)+6.7f,119), FVector(42, Ground(40,125)+6.7f,125)};
	bool bList = FParse::Param(FCommandLine::Get(),TEXT("KuruStandardList"));
	while (!bList)
	{
		co_await Recognise(Targets, Story.Text(TEXT("D01.Scan.Look")), FString(), false, Keys);
		if (bRecChosen) break;
		bList = RecIndex < 0;
	}
	if (Overlay) Overlay->SetObjective(TEXT(""));
	if (bList)
	{
		co_await Choose(Story.Text(TEXT("D01.Alongside.Obj")), Keys);
		RecIndex = ChoiceIndex;
	}
	const FString Chosen = RecIndex == 0 ? TEXT("bhima") : TEXT("yudhishthira");
	UE_LOG(LogKuru, Display, TEXT("KURU alongside: %s"), *Chosen);
	co_await Say(Chosen == TEXT("bhima") ? TEXT("D01.Alongside.Arjuna.Bhima") : TEXT("D01.Alongside.Arjuna.Yudhishthira"));
	co_await Say(TEXT("D01.Alongside.Krishna.Defer"));
	co_await Wait(2.f);
	co_await Say(TEXT("D01.Alongside.Krishna.Ack"));
	const FVector2D Tp = Chosen == TEXT("bhima") ? FVector2D(-46, 118) : FVector2D(38, 124); const float Sx = Chosen == TEXT("bhima") ? 1.f : -1.f;
	co_await DriveTo({ FVector2D(Tp.X * 0.5f, 150), FVector2D(Tp.X + Sx * 5, Tp.Y + 12), FVector2D(Tp.X + Sx * 4.2f, Tp.Y + 3) }, 8.f);
	AKuruFigure* Who = Chosen == TEXT("bhima") ? Bh : Yu; Who->Face(Player->Pos.X, Player->Pos.Y);
	{ const FVector A = Player->Head(), B = Who->Head(); const FVector D = (B - A).GetSafeNormal();   // from the car's rail, over to the man on the ground
	  CinePos = A + D * 1.2f + FVector(0, 0.45f, 0) + FVector(-D.Z, 0, D.X) * 0.9f; CineLook = B + FVector(0, -0.12f, 0); CineFov = 30.f; bCine = true; }
	co_await Say(Chosen == TEXT("bhima") ? TEXT("D01.Alongside.Bhima.01") : TEXT("D01.Alongside.Yudhishthira.01"));
	bCine = false;
	const int32 R = Story.Complete(TEXT("alongside_") + Chosen);
	UE_LOG(LogKuru, Display, TEXT("KURU complete alongside_%s -> result %d, next beat %s"), *Chosen, R, *Story.Beat());
}

// ---------- Day 1, between the armies (ported from Web/src/day01.js) ----------
static const struct { const TCHAR* Id; const TCHAR* Asset; float X, Z; const TCHAR* Mark; } GElders[] = {
	{ TEXT("bhishma"), TEXT("elder"), 0, -96, TEXT("D01.Scan.Palm") }, { TEXT("drona"), TEXT("drona"), 34, -100, TEXT("D01.Scan.Altar") },
	{ TEXT("kripa"), TEXT("kripa"), -36, -102, TEXT("D01.Scan.Bull") }, { TEXT("shalya"), TEXT("shalya"), 70, -104, TEXT("D01.Scan.Furrow") } };

// The four elders, each standing in his car at the front of the Kuru line.
void AKuruGameMode::Elders()
{
	if (Figures.Contains(TEXT("bhishma"))) return;
	for (const auto& Cloth : BakedStandards) if (Cloth.IsValid()) Cloth->SetActorHiddenInGame(true);
	const TCHAR* Cloth[] = { TEXT("Palm"), TEXT("Altar"), TEXT("Bull"), TEXT("Furrow") };
	for (int32 i=0; i<UE_ARRAY_COUNT(GElders); ++i)
	{
		const auto& E = GElders[i];
		const float Base = Ground(E.X, E.Z);
		Prop(TEXT("Cylinder"), FVector(E.X+1.3f, Base+4, E.Z), FVector(.085f,.085f,8.f), FLinearColor(.11f,.064f,.038f));
		const FString Path = FString::Printf(TEXT("/Game/Kuru/Standards/%s.%s"), Cloth[i], Cloth[i]);
		auto* Flag = GetWorld()->SpawnActor<AStaticMeshActor>(ToUE(E.X+1.3f,Base,E.Z),FRotator::ZeroRotator);
		Flag->SetMobility(EComponentMobility::Movable);
		Flag->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
		Flags.Add(E.Id,Flag);
		AKuruFigure* Car = Spawn(FString(E.Id) + TEXT("_car"), TEXT("chariot"), E.X, E.Z, 0);
		TInlineComponentArray<UStaticMeshComponent*> Parts(Car);
		for (auto* Part : Parts)
		{
			const FString Name = Part->GetStaticMesh()->GetName();
			if (Name == TEXT("Chariot_Banner") || Name.StartsWith(TEXT("Chariot_Staff"))) Part->SetVisibility(false);
		}
		static const float Xs[] = { -1.32f, -0.44f, 0.44f, 1.32f };
		for (int32 h = 0; h < 4; ++h) { AKuruFigure* Hs = Spawn(FString::Printf(TEXT("%s_horse%d"), E.Id, h), TEXT("horse"), E.X + Xs[h], E.Z + 3.0f, 0, 0.92f); Hs->bHorse = true; Hs->Off = h * 0.31f; Hs->Sway = h * 1.9f + E.X; }
		AKuruFigure* H = Spawn(E.Id, E.Asset, E.X - 0.24f, E.Z - 0.42f, 0);
		H->Dy = Ground(E.X, E.Z) + 0.87f - Ground(H->Pos.X, H->Pos.Y);
		H->Face(0,4);
		H->SetPose(i == 0 ? "glove" : "stand");
		H->HeadOffset = FVector(0, i % 2 ? -7 : 6, 0);
		H->Apply();
		// Sunlight reflected by the forward rail beneath each canopy.
		const FVector Face = H->Eye();
		AActor* Reflected = DNLight(Face + FVector(.57f,.14f,1.05f), 2800.f, FLinearColor(1.f,.83f,.68f), 202.f);
		CastChecked<UPointLightComponent>(Reflected->GetRootComponent())->SetSourceRadius(39.f);
	}
}

FKuruTask AKuruGameMode::Between()
{
	if (!bRiding) { Figures[TEXT("chariot")]->Place(-41, 121, PI); Mount(); }
	Elders();
	co_await Say(TEXT("D01.Between.Arjuna.01"));
	co_await DriveTo({ FVector2D(0, 96), FVector2D(0, 30), FVector2D(0, 4) }, 10.f);
	// Establish the full line over Arjuna's shoulder before narrowing to the same bearing.
	const FVector Head = Player->Head();
	const FVector Eye = Head + FVector(-1.2f, 1.2f, 4.5f);
	const FVector AcrossField(14.f, -6.f, -100.f);
	Shot(Eye, Eye + AcrossField, 42.f);
	co_await Say(TEXT("D01.Between.Krishna.01"));
	bCine = false;
	TArray<FVector> Standards;
	for (const auto& E : GElders) Standards.Add(FVector(E.X+3.1f, Ground(E.X,E.Z)+6.45f, E.Z));
	RecKnown.Reset();
	CamYaw = FMath::Atan2(AcrossField.X, AcrossField.Z);
	CamPitch = -.06f;
	const float SearchStart = Time;
	bool bList = FParse::Param(FCommandLine::Get(),TEXT("KuruStandardList"));
	while (RecKnown.Num() < 4)
	{
		if (!bList)
		{
			if (Overlay && !(RecKnown.Contains(0) && RecKnown.Contains(1)))
				Overlay->SetObjective(Story.Text(TEXT("D01.Between.Obj")));
			co_await Recognise(Standards, Story.Text(TEXT("D01.Scan.Look")), Story.Text(TEXT("D01.Scan.Enough")), true);
			if (Overlay) Overlay->SetObjective(TEXT(""));
			if (RecIndex == -2) break;
			bList = RecIndex < 0;
		}
		if (bList)
		{
			TArray<FString> Opts; TArray<int32> Ids;
			for (int32 j=0; j<4; ++j) if (!RecKnown.Contains(j)) { Opts.Add(GElders[j].Mark); Ids.Add(j); }
			if (RecKnown.Contains(0) && RecKnown.Contains(1)) Opts.Add(TEXT("D01.Scan.Enough"));
			co_await Choose(Story.Text(TEXT("D01.Between.Obj")), Opts);
			if (ChoiceIndex >= Ids.Num()) break;
			RecIndex = Ids[ChoiceIndex];
			RecKnown.Add(RecIndex);
		}
		const int32 i = RecIndex;
		UE_LOG(LogKuru, Display, TEXT("KURU elder %s via %s at %.2fs, read %d"), GElders[i].Id,
			bList ? TEXT("list") : TEXT("gaze"), Time - SearchStart, RecKnown.Num());
		const FVector Flag = Standards[i];
		Shot(Flag + FVector(1.45f,.17f,6.5f), Flag, 31.f);
		co_await Wait(1.1f);
		AKuruFigure* H = Figures[GElders[i].Id]; const FVector P = H->Head();
		Shot(P + FVector(i % 2 ? -.17f : .21f, -.04f, 1.32f), P - FVector(0,.08f,0), 29.f);
		co_await Wait(0.5f);
		// Bhishma stops checking his glove when he sees Arjuna.
		H->SetPose("stand");
		H->HeadOffset = FVector(-4, 0, i % 2 ? -2 : 2);
		const FString Id(GElders[i].Id);
		co_await Say(TEXT("D01.Between.Arjuna.") + Id.Left(1).ToUpper() + Id.Mid(1));
		bCine = false;
	}
	const FString Done = RecKnown.Num() == 4 ? TEXT("saw_many") : TEXT("saw_elders");
	const int32 R = Story.Complete(Done);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Done, R, *Story.Beat());
}

// A morning years ago: the boy Arjuna walks to his grandfather.
FKuruTask AKuruGameMode::Memory()
{
	co_await FadeTo(1.f, 1.2f);
	const float Mx = 0, Mz = 470; AKuruFigure* Arj = Player; const bool bWasRiding = bRiding;
	const int32 CourtStart = DayProps.Num();
	const float FloorY = 1.f;
	auto* Floor = Scenery(TEXT("Paving"));
	auto* Columns = Scenery(TEXT("LotusColumn"));
	auto* Screen = Scenery(TEXT("SunScreen"));
	auto* Cloth = Scenery(TEXT("Valance"));
	for (int32 i = -2; i <= 2; ++i)
	{
		const float Z = Mz + i * 6 - 1;
		PlaceScenery(Floor, FVector(Mx, FloorY, Z));
		for (float Side : {-1.f, 1.f})
		{
			PlaceScenery(Columns, FVector(Mx + Side * 4.8f, FloorY, Z));
			PlaceScenery(Screen, FVector(Mx + Side * 6.f, FloorY, Z), 90);
			if (i < 2) PlaceScenery(Cloth, FVector(Mx + Side * 4.8f, FloorY + 3.75f, Z+3), 90);
		}
	}
	for (float Side : {-1.f, 1.f})
	{
		for (float X : {-3.f, 3.f})
			PlaceScenery(Screen, FVector(Mx+X, FloorY, Mz-1+Side*15.f));
		PlaceScenery(Cloth, FVector(Mx, FloorY+3.72f, Mz-1+Side*12.f),0,FVector(1.6,1,1));
	}
	PlaceScenery(Scenery(TEXT("EmptySeat")), FVector(Mx-1.45f,FloorY+.398f,Mz-9.6f), -18.f);
	AKuruFigure* Bh = Spawn(TEXT("bhishma_then"), TEXT("elder"), Mx, Mz - 9, 0); Bh->Face(Mx, Mz);
	Bh->ShowSlot(TEXT("Cast_Metal"), false);
	Bh->ShowSlot(TEXT("Cast_Steel"), false);
	Bh->Dress(TEXT("Cast_Upper"), 0x934332);
	Bh->Dress(TEXT("Cast_Lower"), 0xdac9a6);
	AKuruFigure* Ch = Spawn(TEXT("child"), TEXT("boy"), Mx + 1, Mz + 5, PI, 0.78f);
	Ch->Dress(TEXT("Cast_Wrap"), 0xdca63a);
	MoveDy = FloorY;
	for (auto* H : {Bh,Ch}) { H->Dy = FloorY - Ground(H->Pos.X,H->Pos.Y); H->Apply(); H->RefreshPose(); }
	OnTick = [Ch, Mx, Mz, FloorY](float)
	{
		Ch->Pos.X = FMath::Clamp(Ch->Pos.X, Mx-3.85, Mx+3.85);
		Ch->Pos.Y = FMath::Clamp(Ch->Pos.Y, Mz-14., Mz+9.);
		Ch->Dy = FloorY - Ground(Ch->Pos.X,Ch->Pos.Y);
		Ch->Apply();
	};
	bRiding = false; Player = Ch; bCine = false; CamYaw = PI; CamPitch = 0.14f; bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Memory.Morning")));
	co_await FadeTo(0.f, 1.6f);
	co_await Reach(Mx, Mz - 7.45f, Story.Text(TEXT("D01.Memory.Show")), .85f);
	if (Overlay) Overlay->SetObjective(TEXT(""));
	bControl = false; Ch->Speed = 0.f; Ch->Face(Bh->Pos.X, Bh->Pos.Y); Bh->Face(Ch->Pos.X, Ch->Pos.Y);
	Ch->HeadOffset = FVector(-17,0,3); Bh->HeadOffset = FVector(11,0,-2);
	co_await Wait(0.5f);
	const FVector Mid = (Ch->Head() + Bh->Head()) * .5f;
	const float Width = FMath::Max(3.05f, float((Ch->Pos - Bh->Pos).Size()) + 1.2f);
	const float PairFov = 2.f * FMath::RadiansToDegrees(FMath::Atan(Width / 6.6f));
	Shot(Mid + FVector(3.25f,-.25f,.18f), Mid - FVector(0,.16f,0), PairFov);
	co_await Say(TEXT("D01.Memory.Child.01"), Ch); Bh->SetPose("glove"); co_await Wait(1.2f);
	Bh->HeadOffset = FVector(-3,0,-2);
	Shot(Bh->Eye()+FVector(.81f,-.43f,1.35f), Bh->Eye()-FVector(0,.15f,0), 30.f);
	co_await Say(TEXT("D01.Memory.Bhishma.01"), Bh);
	Shot(Ch->Eye()+FVector(.82f,.39f,-1.06f), Ch->Eye()-FVector(0,.08f,0), 27.f);
	co_await Say(TEXT("D01.Memory.Child.02"), Ch);
	Bh->SetPose("stand"); Bh->HeadOffset = FVector(13,0,-3);
	Shot(Mid + FVector(3.25f,-.28f,.45f), Mid - FVector(0,.15f,0), PairFov);
	co_await Say(TEXT("D01.Memory.Bhishma.02"), Bh);
	co_await FadeTo(1.f, 1.4f);
	OnTick = nullptr; MoveDy = -1e9f;
	while (DayProps.Num() > CourtStart) if (auto* Part = DayProps.Pop().Get()) Part->Destroy();
	Player = Arj; bRiding = bWasRiding; bCine = false;
	Ch->Destroy(); Bh->Destroy(); Figures.Remove(TEXT("child")); Figures.Remove(TEXT("bhishma_then"));
	if (Overlay) Overlay->SetObjective(TEXT(""));
	const int32 R = Story.Complete(TEXT("remembered"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete remembered -> result %d, next beat %s"), R, *Story.Beat());
}

// The car stands between the armies; Arjuna is down on the floor of it, or back on his feet.
void AKuruGameMode::StageTalk(bool bStanding)
{
	if (!bRiding) { Figures[TEXT("chariot")]->Place(0, 4, PI); Mount(); }
	Elders(); bControl = false;
	if (bStanding) { Player->SetPose("bow"); RiderDrop = 0.f; }
	else { Player->SetPose("slump"); RiderDrop = 0.42f; KrPose = "stand"; KrYawOff = 2.95f; }
}

FKuruTask AKuruGameMode::Crisis()
{
	if (!bRiding) { Figures[TEXT("chariot")]->Place(0, 4, PI); Mount(); }
	Elders(); AKuruFigure* Car = Figures[TEXT("chariot")]; AKuruFigure* Kr = Figures[TEXT("krishna")];
	CamYaw = Car->YawRad; co_await FadeTo(0.f, 1.4f);
	if (Overlay) Overlay->SetObjective(TEXT(""));
	co_await Say(TEXT("D01.Crisis.Arjuna.01"));
	Player->SetPose("slump"); RiderDrop = 0.42f;
	// where the eyes rest decides it: on Krishna beside him, or on the grandfather's standard across the field
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("Action.Rest")));
	CamYaw = Car->YawRad + 0.5f; float AccK = 0.f, AccF = 0.f, Last = Time; bool bField = false; FString Rest;
	co_await Until([&]
	{
		const float Dt = Time - Last; Last = Time;
		const FVector Cam = Camera->GetActorLocation(), Fwd = Camera->GetActorForwardVector(), KH = Kr->Head(), K = ToUE(KH.X, KH.Y, KH.Z), F = ToUE(1.6f, Ground(1.6f, -97) + 8.f, -97);
		const float AngK = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(Fwd, (K - Cam).GetSafeNormal()))), AngF = FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(Fwd, (F - Cam).GetSafeNormal())));
		const bool OnK = AngK < 16.f, OnF = AngF < 12.f && !OnK;
		AccK = OnK ? AccK + Dt : FMath::Max(0.f, AccK - Dt); AccF = OnF ? AccF + Dt : FMath::Max(0.f, AccF - Dt);
		if (Pressed(EKeys::Tab)) { bField = !bField; CamYaw = Car->YawRad + (bField ? -0.02f : 0.5f); CamPitch = bField ? 0.05f : 0.5f; }
		// an unattended run that rests on neither turns to Krishna
		if (bAuto && !OnK && !OnF && Time - Last < 1.f && AccK == 0.f && AccF == 0.f) { CamYaw += FMath::FindDeltaAngleRadians(CamYaw, Car->YawRad) * Dt * 2.f; CamPitch = FMath::Max(0.3f, CamPitch); }
		const float Prog = FMath::Max(AccK, AccF) / 1.8f;
		if (Overlay) Overlay->SetPrompt(OnK ? FString::Printf(TEXT("%s  %s"), *Story.Text(TEXT("Speaker.krishna")), *FString::ChrN(FMath::Clamp(int32(Prog * 6), 0, 6), TEXT('·'))) : OnF ? FString::Printf(TEXT("%s  %s"), *Story.Text(TEXT("Action.Standard")), *FString::ChrN(FMath::Clamp(int32(Prog * 6), 0, 6), TEXT('·'))) : KeyName(EKeys::Tab) + TEXT(" · ") + Story.Text(TEXT("Action.LookAway")));
		if (AccK > 1.8f) Rest = TEXT("rested_on_krishna"); if (AccF > 1.8f) Rest = TEXT("turned_to_field");
		return !Rest.IsEmpty();
	});
	if (Overlay) { Overlay->SetPrompt(TEXT("")); Overlay->SetObjective(TEXT("")); }
	KrPose = "stand"; KrYawOff = 2.95f; co_await Wait(0.6f);
	co_await Say(TEXT("D01.Crisis.Krishna.Seen"));
	const int32 R = Story.Complete(Rest);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Rest, R, *Story.Beat());
}

FKuruTask AKuruGameMode::Question()
{
	StageTalk(false); if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	AKuruFigure* Car = Figures[TEXT("chariot")]; AKuruFigure* Kr = Figures[TEXT("krishna")];
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Question.Obj")));
	co_await Wait(0.3f);
	TwoShot(Player, Kr, 3.4f, FVector2D(FMath::Cos(Car->YawRad), -FMath::Sin(Car->YawRad))); CinePos.Y += 0.25f;
	co_await Choose(TEXT(""), { TEXT("D01.Question.Grief"), TEXT("D01.Question.Ruin"), TEXT("D01.Question.Guidance") });
	static const TCHAR* Ids[] = { TEXT("ask_grief"), TEXT("ask_ruin"), TEXT("ask_guidance") };
	const int32 R = Story.Complete(Ids[FMath::Clamp(ChoiceIndex, 0, 2)]);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), Ids[FMath::Clamp(ChoiceIndex, 0, 2)], R, *Story.Beat());
}

FKuruTask AKuruGameMode::Teaching()
{
	StageTalk(false); if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	if (Overlay) Overlay->SetObjective(TEXT(""));
	AKuruFigure* Car = Figures[TEXT("chariot")]; AKuruFigure* K = Figures[TEXT("krishna")]; AKuruFigure* A = Player;
	const float Yaw = Car->YawRad, Sn = FMath::Sin(Yaw), Cs = FMath::Cos(Yaw); const FVector2D Left(Cs, -Sn); const FVector L3(Cs, 0, -Sn);
	const FVector C(Car->Pos.X, Ground(Car->Pos.X, Car->Pos.Y), Car->Pos.Y);
	auto Two = [&] { TwoShot(A, K, 3.6f, Left); CineFov = 30.f; };
	auto OnK = [&] { const FVector H = K->Head(); Shot(FVector(Car->Pos.X + 0.7f * Cs - 1.1f * Sn, H.Y + 0.02f, Car->Pos.Y - 0.7f * Sn - 1.1f * Cs), H + FVector(0, -0.24f, 0), 30.f); };
	auto OnA = [&] { const FVector HK = K->Head(), HA = A->Head(); FVector D = HA - HK; D.Y = 0; D.Normalize(); Shot(HK - D * 0.5f + L3 * 1.7f + FVector(0, 0.3f, 0), HA, 32.f); };
	auto Wide = [&] { Shot(C + FVector(-9, 3.2f, 13), C + FVector(0, 1.8f, -4), 40.f); };
	co_await Wait(0.6f);
	const FString Q = Story.Value(TEXT("D01.Question"));
	OnK();
	if (Q == TEXT("ruin")) co_await Say(TEXT("D01.Teaching.Krishna.Ruin"));
	else if (Q == TEXT("guidance")) co_await Say(TEXT("D01.Teaching.Krishna.Guidance"));
	else { co_await Say(TEXT("D01.Teaching.Krishna.Grief")); co_await Say(TEXT("D01.Teaching.Krishna.Abides")); }
	Wide(); co_await Say(TEXT("D01.Teaching.Krishna.Action")); OnK(); co_await Say(TEXT("D01.Teaching.Krishna.Even"));
	OnA(); co_await Say(TEXT("D01.Teaching.Arjuna.Why")); Two(); co_await Say(TEXT("D01.Teaching.Krishna.Work")); OnK(); co_await Say(TEXT("D01.Teaching.Krishna.Devotion"));
	A->SetPose("bow"); RiderDrop = 0.f; OnA(); co_await Wait(0.9f); co_await Say(TEXT("D01.Teaching.Arjuna.Stands")); bCine = false;
	const int32 R = Story.Complete(TEXT("heard_full"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete heard_full (question %s) -> result %d, next beat %s"), *Q, R, *Story.Beat());
}

// The sky goes dark over the field and comes back; nothing is said until it has.
void AKuruGameMode::Loose(FVector From, FVector To)
{
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(ToUE(From.X, From.Y, From.Z), FRotator::ZeroRotator);
	A->SetMobility(EComponentMobility::Movable); A->GetStaticMeshComponent()->SetStaticMesh(Mesh); A->SetActorScale3D(FVector(0.012f, 0.012f, 0.9f));
	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Flat.M_Flat")))
		if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, A)) { Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.16f, 0.1f, 0.05f)); A->GetStaticMeshComponent()->SetMaterial(0, Mat); }
	Arrows.Add({ A, From, To, 0.f });
}

// The conches sound and the car runs for the left of the line: a lurch to brace against, then arrows to lean away from.
FKuruTask AKuruGameMode::Conches()
{
	StageTalk(true); if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	bCine = false; KrPose = "reins"; KrYawOff = 0.f; Player->SetPose("rail");
	AKuruFigure* Car = Figures[TEXT("chariot")]; CamYaw = Car->YawRad; CamPitch = 0.2f;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Conches.Obj")));
	co_await Wait(3.f);
	co_await Say(TEXT("D01.Conches.Krishna.01"));
	CarPath = { FVector2D(-12, 14), FVector2D(-52, 30), FVector2D(-100, 56) }; CarMax = 11.f;
	OnWindow = [this](const FString&) { Shake = 0.35f; };
	co_await Exchange({ TEXT("lurch") }, { 1500.f }, nullptr);
	co_await Say(TEXT("D01.Conches.Krishna.02"));
	OnWindow = [this, Car](const FString& Cue)
	{
		if (Cue == TEXT("lurch")) { Shake = 0.35f; return; }
		const FVector C(Car->Pos.X, Ground(Car->Pos.X, Car->Pos.Y), Car->Pos.Y);
		Loose(C + FVector(-20, 5, -46), C + FVector(0.3f, 2.3f, 0));
	};
	co_await Exchange({ TEXT("archer"), TEXT("lurch"), TEXT("archer"), TEXT("archer") }, { 1200.f, 1000.f, 900.f, 800.f }, nullptr);
	UE_LOG(LogKuru, Display, TEXT("KURU conches exchange: %d clean, %d staggers"), ExClean, ExStaggers);
	co_await Until([this] { return CarPath.Num() == 0; });
	const int32 R = Story.Complete(TEXT("joined"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete joined -> result %d, next beat %s"), R, *Story.Beat());
}

// The left of the line has come apart: round by the low ground, a runner with word of a man under a cart, and one choice between two duties.
FKuruTask AKuruGameMode::BrokenLine()
{
	AKuruFigure* Car = Figures[TEXT("chariot")];
	if (!bRiding) { Car->Place(-100, 56, -1.1f); Mount(); }
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	bCine = false; KrPose = "reins"; KrYawOff = 0.f;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.BrokenLine.Obj")));
	co_await Say(TEXT("D01.BrokenLine.Krishna.01"));
	if (Overlay) Overlay->SetPrompt(TEXT("E · ") + Story.Text(TEXT("D01.BrokenLine.Fallback")));
	co_await Until([this]{ return bInteract; });
	if (Overlay) Overlay->SetPrompt(TEXT(""));
	co_await Say(TEXT("D01.BrokenLine.Arjuna.Around"));
	CarPath = { FVector2D(-116, 70), FVector2D(-128, 84), FVector2D(-134, 92) }; CarMax = 6.5f;
	co_await Say(TEXT("D01.BrokenLine.Krishna.Around"));
	co_await Until([this] { return CarPath.Num() == 0; });
	if (Story.Has(TEXT("D01.Know.VasuTune"))) co_await Say(TEXT("D01.BrokenLine.Arjuna.Tune"));
	else if (Story.Has(TEXT("D01.Know.VasuFace"))) co_await Say(TEXT("D01.BrokenLine.Arjuna.Face"));
	AKuruFigure* Dh = Spawn(TEXT("dhruva"), TEXT("man"), Car->Pos.X - 14, Car->Pos.Y + 10, 0, 0.95f);
	Dh->WalkTo = FVector2D(Car->Pos.X - 2.6f, Car->Pos.Y + 1); Dh->WalkSpeed = 4.f;
	co_await Until([Dh] { return !Dh->WalkTo.IsSet(); });
	Dh->Face(Car->Pos.X, Car->Pos.Y); Dh->SetPose("point");
	{ const FVector H = Dh->Head(); const FVector2D D = (Car->Pos - Dh->Pos).GetSafeNormal(); Shot(H + FVector(D.X * 2.4f - D.Y * 0.9f, 0.25f, D.Y * 2.4f + D.X * 0.9f), H + FVector(0, -0.15f, 0), 30.f); }
	co_await Say(TEXT("D01.BrokenLine.Dhruva.01")); Dh->SetPose("stand");
	KrPose = "stand"; KrYawOff = 2.4f;
	TwoShot(Player, Figures[TEXT("krishna")], 3.6f, FVector2D(FMath::Cos(Car->YawRad), -FMath::Sin(Car->YawRad)));
	co_await Say(TEXT("D01.BrokenLine.Krishna.Choice")); KrPose = "reins"; KrYawOff = 0.f; bCine = false;
	const TArray<FString> Av = Story.Available(); TArray<FString> Opts, Ids;
	if (Av.Contains(TEXT("carry_entrust"))) { Opts.Add(TEXT("D01.BrokenLine.Choice.Entrust")); Ids.Add(TEXT("carry_entrust")); }
	if (Av.Contains(TEXT("carry_only"))) { Opts.Add(TEXT("D01.BrokenLine.Choice.Carry")); Ids.Add(TEXT("carry_only")); }
	if (Av.Contains(TEXT("follow_channel"))) { Opts.Add(TEXT("D01.BrokenLine.Choice.Follow")); Ids.Add(TEXT("follow_channel")); }
	FString Way = Ids.Num() ? Ids[0] : FString();
	if (Ids.Num()) { co_await Choose(Story.Text(TEXT("D01.BrokenLine.Heading")), Opts); Way = Ids[FMath::Clamp(ChoiceIndex, 0, Ids.Num() - 1)]; }
	if (Way == TEXT("carry_entrust")) { co_await Say(TEXT("D01.BrokenLine.Arjuna.Entrust")); co_await Say(TEXT("D01.BrokenLine.Dhruva.Entrust")); Dh->WalkTo = FVector2D(-168, 76); Dh->WalkSpeed = 4.2f; }
	if (Way == TEXT("follow_channel")) { co_await Say(TEXT("D01.BrokenLine.Arjuna.SendDhruva")); Dh->WalkTo = FVector2D(-148, 104); Dh->WalkSpeed = 4.2f; }
	co_await Say(TEXT("D01.BrokenLine.Arjuna.Down")); co_await Say(TEXT("D01.BrokenLine.Krishna.Down"));
	// step down on the left of the car
	bRiding = false; Player->Dy = 0.f; Player->SetPose("stand");
	{ const float Y = Car->YawRad; Player->Place(Car->Pos.X - 1.9f * FMath::Cos(Y) - 0.4f * FMath::Sin(Y), Car->Pos.Y + 1.9f * FMath::Sin(Y) - 0.4f * FMath::Cos(Y), Y); CamYaw = Y; }
	bControl = true;
	const int32 R = Story.Complete(Way);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s (available %d)"), *Way, R, *Story.Beat(), Av.Num());
}

static float ChannelX(float Z) { const float T = FMath::Clamp((Z - 90.f) / (20.f - 90.f), 0.f, 1.f); return -176.f - 22.f * T * T * (3 - 2 * T) + 5.f * FMath::Sin(Z * 0.09f); }

// On foot: lift the cart off the water-carrier, carry him toward the trees, and get past the Kalinga captain on the way.
FKuruTask AKuruGameMode::Grove()
{
	AKuruFigure* Car = Figures[TEXT("chariot")];
	if (bRiding || FVector2D::Distance(Player->Pos, FVector2D(-134, 92)) > 60.f) { Car->Place(-134, 92, -0.9f); bRiding = false; Player->Dy = 0.f; Player->SetPose("stand"); Player->Place(-136, 93.5f, -0.9f); }
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	bCine = false; bControl = true;
	// Just outside the scattered company baked into the field, clear of its last row.
	const float Cx = -157, Cz = 107, Tx = -176, Tz = 132;
	// The imported yoke points along local +Y; the two performers approach from -Y.
	auto* Cart = PlaceCart(GetWorld(), Cx, Cz, 180, false);
	if (Cart) DayProps.Add(Cart);
	AKuruFigure* Mi = Spawn(TEXT("mitra"), TEXT("man"), Cx - .39f, Cz - 3.65f, 0.f, .97f);
	Mi->SetPose("sit"); Mi->BeginClip(TEXT("PullClear"));
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Grove.Obj")));
	co_await Reach(Cx + .54f, Cz - 3.76f, Story.Text(TEXT("Action.Cart")), 1.15f);
	bControl = false; Player->Speed = 0.f;
	Player->Place(Cx + .54f, Cz - 3.76f, 0.f);
	Player->BeginClip(TEXT("RaiseYoke"));
	const float Floor = Ground(Cx, Cz);
	const FVector Axle = ToUE(Cx, Floor + .625f, Cz);
	if (Overlay) Overlay->SetObjective(TEXT(""));
	Shot(FVector(Cx - 3.85f, Floor + 1.38f, Cz - 7.1f), FVector(Cx, Floor + .87f, Cz - 2.81f), 43.f);
	const float Start = Time;
	double MaxGripError = 0.;
	int32 Grips = 0;
	co_await Until([&]
	{
		const float Elapsed = Time - Start;
		const float Lift = FMath::SmoothStep(.85f, 1.93f, Elapsed) - FMath::SmoothStep(2.7f, 3.53f, Elapsed);
		const FRotator Tilt(0, 180.f, -19.f * Lift);
		if (Cart) Cart->SetActorLocationAndRotation(Axle - Tilt.RotateVector(FVector(0, 0, 62.5)), Tilt);
		Player->SampleClip(Elapsed);
		if (bAuto && Cart && Player->Body && Elapsed >= .85f && Elapsed <= 3.53f)
		{
			for (const FName Hand : { FName("index_01_l"), FName("index_01_r") })
			{
				const FVector Grip = Cart->GetActorTransform().InverseTransformPosition(Player->Body->GetSocketLocation(Hand));
				const FVector Yoke(FMath::Clamp(Grip.X, -85., 85.), 329., 16.4);
				MaxGripError = FMath::Max(MaxGripError, FVector::Distance(Grip, Yoke));
				++Grips;
			}
		}
		Mi->Pos.Y = Cz - 3.65f - .92f * FMath::SmoothStep(1.36f, 2.53f, Elapsed);
		Mi->Apply();
		Mi->SampleClip(Elapsed);
		return Elapsed >= 4.f;
	});
	if (bAuto)
	{
		UE_LOG(LogKuru, Display, TEXT("KURU yoke contact: %d samples, max %.1f cm from centreline"), Grips, MaxGripError);
		// The bar radius is 6.1 cm; allow for the finger joint and compression.
		if (!Grips || MaxGripError > 8.) UE_LOG(LogKuru, Error, TEXT("KURU missed cart grip"));
	}
	UE_LOG(LogKuru, Display, TEXT("KURU cleared Mitra from the cart"));
	Player->Face(Mi->Pos.X, Mi->Pos.Y); Player->SetPose("stand"); Player->HeadOffset.X = 24.f; Player->EndClip();
	Shot(FVector(Cx - 3.1f, Floor + 1.12f, Cz - 3.05f), FVector(Cx, Floor + .98f, Cz - 4.1f), 40.f);
	co_await Say(TEXT("D01.Grove.Mitra.01")); co_await Say(TEXT("D01.Grove.Arjuna.01"));
	// Cut to the pair on the clear side of the shafts, facing the trees.
	Player->HeadOffset = FVector::ZeroVector;
	CamYaw = FMath::Atan2(Tx - Cx, Tz - Cz);
	Player->Place(Cx - 1.38f, Cz - 4.56f, CamYaw);
	Player->SetPose("carrying"); Player->RefreshPose();
	bCine = false; Mi->SetPose("leaning"); Mi->EndClip(); Carrying = Mi; bControl = true;
	co_await Say(TEXT("D01.Grove.Mitra.02"));
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Grove.Obj")));
	co_await Reach(Tx, Tz, TEXT(""), 24.f);
	for (const TCHAR* K : { TEXT("D01.Grove.Mitra.03"), TEXT("D01.Grove.Arjuna.02"), TEXT("D01.Grove.Mitra.04") }) co_await Say(K);
	co_await Reach(Tx, Tz, TEXT(""), 15.f);
	bControl = false; Player->Speed = 0.f;
	const FVector2D Pp = Player->Pos; const float A = FMath::Atan2(Tx - Pp.X, Tz - Pp.Y); const FVector2D Fw(FMath::Sin(A), FMath::Cos(A));
	AKuruFigure* Rv = Spawn(TEXT("rival"), TEXT("soldier"), Pp.X + Fw.X * 9, Pp.Y + Fw.Y * 9, 0, 1.07f); Rv->Face(Pp.X, Pp.Y); Rv->SetPose("spear");
	Player->Face(Rv->Pos.X, Rv->Pos.Y); Rv->WalkTo = Pp + Fw * 2.4f; Rv->WalkSpeed = 1.5f; CamYaw = A + 0.5f;
	co_await Say(TEXT("D01.Grove.Rival.01"), Rv); co_await Say(TEXT("D01.Grove.Arjuna.03"));
	Carrying = nullptr; Mi->SetPose("sit"); Mi->Speed = 0.f; Mi->Pos = Pp - Fw * 1.6f; Mi->Dy = -0.52f; Mi->Apply(); Player->SetPose("bow");
	co_await Until([Rv] { return !Rv->WalkTo.IsSet(); }); Rv->Face(Pp.X, Pp.Y);
	co_await Exchange({ TEXT("shoulder"), TEXT("step"), TEXT("shoulder"), TEXT("step"), TEXT("shoulder") }, { 1100.f, 1000.f, 900.f, 1000.f, 800.f }, Rv);
	const int32 Stag = ExStaggers;
	Rv->SetPose("stand"); Rv->WalkTo = Rv->Pos + FVector2D(9, -8); Rv->WalkSpeed = 1.3f;
	Mi->Dy = 0.f; Mi->SetPose("leaning"); Carrying = Mi; Player->SetPose("carrying"); bControl = true;
	AKuruFigure* M1 = Spawn(TEXT("camp1"), TEXT("man"), Tx + 1.5f, Tz + 1, 0); M1->Face(Pp.X, Pp.Y);
	AKuruFigure* M2 = Spawn(TEXT("camp2"), TEXT("soldier"), Tx - 1, Tz + 2, 0); M2->Face(Pp.X, Pp.Y); M2->SetPose("spear");
	co_await Reach(Tx, Tz - 1, TEXT(""), 2.6f);
	Carrying = nullptr; Mi->SetPose("sit"); Mi->Speed = 0.f; Mi->Dy = -0.52f; Mi->Apply(); Player->SetPose("bow"); M1->Face(Mi->Pos.X, Mi->Pos.Y); M1->SetPose("work");
	co_await Wait(1.2f);
	const TCHAR* Done = Stag == 0 ? TEXT("through_clean") : TEXT("through_struggling");
	const int32 R = Story.Complete(Done);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), Done, R, *Story.Beat());
}

// On foot down the dry channel to the wounded rider, past the Kalinga captain.
FKuruTask AKuruGameMode::Channel()
{
	AKuruFigure* Car = Figures[TEXT("chariot")];
	if (bRiding || FVector2D::Distance(Player->Pos, FVector2D(-134, 92)) > 60.f) { Car->Place(-134, 92, -0.9f); bRiding = false; Player->Dy = 0.f; Player->SetPose("stand"); Player->Place(-136, 93.5f, -2.2f); }
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	bCine = false; bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Channel.Obj")));
	const float Vz = 16, Vx = ChannelX(Vz);
	AKuruFigure* Va = CastAs(TEXT("vasu"), TEXT("vasu"), Vx + 0.6f, Vz, 0); Va->Face(Vx, 60); Va->SetPose("sit"); Va->Dy = -0.52f; Va->Apply();
	Va->RefreshPose();
	auto* Rein = Va->WrapLeftHand(false);
	AKuruFigure* Vh = Spawn(TEXT("vasu_horse"), TEXT("horse"), Vx - 2.2f, Vz - 3, 0.8f); Vh->bHorse = true;
	co_await Reach(ChannelX(100), 101, TEXT(""), 3.5f);
	if (Overlay) { Overlay->SetToast(Story.Text(TEXT("Action.Rim"))); ToastUntil = Time + 3.f; }
	co_await Reach(ChannelX(78), 78, TEXT(""), 3.f);
	if (Story.Has(TEXT("D01.Know.VasuTune"))) co_await VasuCall();
	co_await Say(TEXT("D01.Channel.Vasu.01"));
	co_await Reach(ChannelX(55), 55, TEXT(""), 3.f);
	bControl = false; Player->Speed = 0.f;
	const FVector2D Pp = Player->Pos; const float Rz = Pp.Y - 8;
	AKuruFigure* Rv = Spawn(TEXT("rival"), TEXT("soldier"), ChannelX(Rz) + 4.5f, Rz, 0, 1.07f); Rv->Face(Pp.X, Pp.Y); Rv->SetPose("spear");
	Rv->WalkTo = FVector2D(ChannelX(Pp.Y - 2.4f), Pp.Y - 2.4f); Rv->WalkSpeed = 2.f; Player->Face(Rv->WalkTo->X, Rv->WalkTo->Y); CamYaw = PI + 0.4f;
	co_await Say(TEXT("D01.Channel.Rival.01"), Rv); co_await Until([Rv] { return !Rv->WalkTo.IsSet(); }); Rv->Face(Pp.X, Pp.Y);
	co_await Exchange({ TEXT("step"), TEXT("shoulder"), TEXT("step"), TEXT("shoulder"), TEXT("step") }, { 1100.f, 1000.f, 1000.f, 900.f, 800.f }, Rv);
	const int32 Stag = ExStaggers;
	Rv->SetPose("stand"); Rv->WalkTo = Rv->Pos + FVector2D(7, 3); Rv->WalkSpeed = 1.4f; bControl = true;
	co_await Reach(Vx - 1.3f, Vz + 0.3f, Story.Text(TEXT("Action.Rider")));
	if (Overlay) Overlay->SetObjective(TEXT(""));
	bControl = false; Player->Speed = 0.f; Player->Face(Va->Pos.X, Va->Pos.Y); co_await Wait(0.5f); TwoShot(Player, Va, 3.2f, FVector2D(0, 1)); CineFov = 36.f;
	if (Story.Has(TEXT("D01.Know.VasuFace")) && Rein)
	{
		const FVector Wrist = Rein->GetComponentLocation() * .01;
		const FVector At(Wrist.X, Wrist.Z, Wrist.Y);
		Shot(At + FVector(.42f,.34f,.47f),At,24.f);
		UE_LOG(LogKuru, Display, TEXT("KURU channel: two turns recognised"));
		co_await Wait(2.2f);
		TwoShot(Player, Va, 3.2f, FVector2D(0, 1));
	}
	Talk(Va, TEXT("vasu"), Player);
	if (Story.PromiseState(TEXT("Promise.Bells")) == 1) { co_await Say(TEXT("D01.Channel.Arjuna.01")); co_await Say(TEXT("D01.Channel.Vasu.02")); co_await Say(TEXT("D01.Channel.Vasu.03")); }
	else { co_await Say(TEXT("D01.Channel.Arjuna.NoPromise")); co_await Say(TEXT("D01.Channel.Vasu.NoPromise")); }
	Talk();
	bCine = false; bControl = true;
	const TCHAR* Done = Stag == 0 ? TEXT("reached_clean") : TEXT("reached_struggling");
	const int32 R = Story.Complete(Done);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), Done, R, *Story.Beat());
}

// Call the car back, step up, and ride home as the light goes.
FKuruTask AKuruGameMode::Reconnect()
{
	AKuruFigure* Car = Figures[TEXT("chariot")]; const bool bChannel = Story.Has(TEXT("D01.Vasu.Met"));
	if (bRiding) { bRiding = false; Player->Dy = 0.f; Player->SetPose("stand"); Car->Place(-134, 92, -0.9f); if (bChannel) Player->Place(ChannelX(16) - 0.4f, 17.6f, 0); else Player->Place(-176, 129, 2); }
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	bCine = false; bControl = true; Carrying = nullptr;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Reconnect.Obj")));
	co_await Choose(TEXT(""), { TEXT("D01.Reconnect.Obj") });
	co_await Say(TEXT("D01.Reconnect.Arjuna.Call"));
	// Krishna brings the car round; the rider-seat logic is off while Arjuna is on foot, so drive the car and its team here
	const FVector2D Pp = Player->Pos;
	TArray<FVector2D> Path = bChannel ? TArray<FVector2D>{ FVector2D(-150, 50), FVector2D(-176, 4), FVector2D(Pp.X + 5, Pp.Y - 6), FVector2D(Pp.X + 3.2f, Pp.Y + 1) } : TArray<FVector2D>{ FVector2D(Pp.X + 14, Pp.Y - 14), FVector2D(Pp.X + 4, Pp.Y - 4) };
	AKuruFigure* Was = Player; AKuruFigure* Ghost = Spawn(TEXT("ghost"), TEXT("man"), Pp.X, Pp.Y, 0); Ghost->SetActorHiddenInGame(true);
	// the car logic seats "arjuna" on the car; lift him out of the map for the drive so only Krishna rides
	Figures.Add(TEXT("arjuna"), Ghost); bRiding = true; CarPath = Path; CarMax = 8.f; Player = Was;
	const float KeepYaw = CamYaw;
	co_await Say(TEXT("D01.Reconnect.Krishna.Back"));
	co_await Until([this, KeepYaw] { CamYaw = KeepYaw; return CarPath.Num() == 0 && CarSpeed < 0.3f; });
	bRiding = false; Figures.Add(TEXT("arjuna"), Was); Ghost->Destroy(); Figures.Remove(TEXT("ghost"));
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("Action.Mount")));
	{ const float Y = Car->YawRad; co_await Reach(Car->Pos.X + FMath::Cos(Y) * 1.7f - FMath::Sin(Y) * 1.5f, Car->Pos.Y - FMath::Sin(Y) * 1.7f - FMath::Cos(Y) * 1.5f, Story.Text(TEXT("Action.Step")), 1.8f); }
	Mount();
	const TArray<FString> Av = Story.Available(); const bool bDh = Av.Contains(TEXT("dhruva_returns"));
	if (bDh)
	{
		if (Figures.Contains(TEXT("dhruva"))) { Figures[TEXT("dhruva")]->Destroy(); Figures.Remove(TEXT("dhruva")); }
		AKuruFigure* Dh = Spawn(TEXT("dhruva"), TEXT("man"), Car->Pos.X - 16, Car->Pos.Y - 12, 0, 0.95f); Dh->WalkTo = FVector2D(Car->Pos.X - 2.6f, Car->Pos.Y - 0.5f); Dh->WalkSpeed = 4.2f;
		co_await Until([Dh] { return !Dh->WalkTo.IsSet(); }); Dh->Face(Car->Pos.X, Car->Pos.Y);
		co_await Say(TEXT("D01.Reconnect.Dhruva.Bell"));
	}
	CarPath = { FVector2D(-120, 110), FVector2D(-60, 150), FVector2D(0, 170) }; CarMax = 8.f;
	Dusk(0.7f);
	co_await Wait(2.f); co_await Say(TEXT("D01.Reconnect.Krishna.Day")); co_await Wait(1.f); co_await Say(TEXT("D01.Reconnect.Arjuna.Day")); co_await Wait(1.f);
	co_await FadeTo(1.f, 1.6f); CarPath.Reset();
	for (const TCHAR* Id : { TEXT("dhruva"), TEXT("mitra"), TEXT("vasu"), TEXT("vasu_horse"), TEXT("camp1"), TEXT("camp2"), TEXT("rival") }) if (Figures.Contains(Id)) { Figures[Id]->Destroy(); Figures.Remove(Id); }
	const TCHAR* Done = bDh ? TEXT("dhruva_returns") : TEXT("rode_back");
	const int32 R = Story.Complete(Done);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), Done, R, *Story.Beat());
}

void AKuruGameMode::SetNight(float K)
{
	// the haze and the cool fill are fixed daylight colours; at night they have to go down with the sun or the dark stays a brown dusk
	if (FogC) FogC->SetFogInscatteringColor(FMath::Lerp(FLinearColor(0.62f, 0.44f, 0.24f), FLinearColor(0.006f, 0.009f, 0.02f), K));
	if (FillC) FillC->SetIntensity(FMath::Lerp(3.2f, 0.22f, K));
	if (GroundBounce) GroundBounce->SetIntensity(1.2f * (1.f - K));
}

void AKuruGameMode::Dusk(float K)
{
	if (SunLight) { SunLight->SetLightColor(FMath::Lerp(FLinearColor(1.f, 0.66f, 0.40f), FLinearColor(1.f, 0.38f, 0.16f), K)); SunBase = FMath::Lerp(11.f, 5.f, K); SunLight->SetIntensity(SunBase); }
	if (SkyFill) { SkyBase = FMath::Lerp(1.2f, 0.7f, K); SkyFill->SetIntensity(SkyBase); SkyFill->SetLightColor(FLinearColor::White); }
}

// Evening at the rope line: what Arjuna tells Ila decides what she writes on the roll.
FKuruTask AKuruGameMode::Roll()
{
	Dusk(1.f); bCine = false; Carrying = nullptr;
	AKuruFigure* Car = Figures[TEXT("chariot")]; Car->Place(3, 196, 0); bRiding = true; UpdateCar(0.f); bRiding = false;
	Player->Dy = 0.f; Player->SetPose("stand"); Player->Place(0, 202, 0); CamYaw = 0.f; CamPitch = 0.12f;
	AKuruFigure* Ila = Figures.Contains(TEXT("ila")) ? Figures[TEXT("ila")].Get() : CastAs(TEXT("ila"), TEXT("ila"), 9, 262, 0);
	Ila->Place(9, 262, 0); Ila->Face(9.3f, 260); Ila->SetPose("work");
	const bool bPromised = Story.PromiseState(TEXT("Promise.Bells")) != 0;
	const bool bRecallHand = bPromised && Story.Has(TEXT("D01.Know.VasuFace"));
	if (bRecallHand) Ila->HoldBell();
	co_await FadeTo(0.f, 1.6f); bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Roll.Obj")));
	co_await Reach(8.6f, 263.3f, Story.Text(TEXT("D02.Open.Speak")));
	if (Overlay) Overlay->SetObjective(TEXT(""));
	bControl = false; Player->Speed = 0.f;
	Player->Place(8.6f, 263.3f, 0); Player->Face(Ila->Pos.X, Ila->Pos.Y); Ila->Face(Player->Pos.X, Player->Pos.Y);
	co_await Wait(.5f);
	if (bRecallHand)
	{
		if (auto* Turn = Ila->WrapLeftHand(true))
		{
			IlaDetail(Ila, Turn);
			UE_LOG(LogKuru, Display, TEXT("KURU roll: two turns recalled"));
			co_await Wait(1.8f);
			Turn->DestroyComponent();
		}
		Ila->PutAwayBell();
	}
	Ila->SetPose("stand");
	TwoShot(Player, Ila, 3.0f, FVector2D(0.75f, 0.45f));
	if (bPromised && Story.Has(TEXT("D01.Know.VasuTune"))) co_await VasuCall();
	if (bRecallHand && bCaptions && Overlay)
	{
		Overlay->SetToast(Story.Text(TEXT("D01.Knot.Ila.Face")));
		ToastUntil = Time + 4.5f;
	}
	co_await Say(bPromised ? TEXT("D01.Roll.Ila.01") : TEXT("D01.Roll.Ila.NoPromise"));
	static const TCHAR* Order[][2] = { { TEXT("spoke_truth"), TEXT("D01.Roll.Arjuna.Spoken") }, { TEXT("saw_him_unasked"), TEXT("D01.Roll.Arjuna.Unasked") }, { TEXT("delegated"), TEXT("D01.Roll.Arjuna.Delegated") }, { TEXT("uncertain"), TEXT("D01.Roll.Arjuna.Uncertain") }, { TEXT("silent"), TEXT("D01.Roll.Choice.Silent") } };
	const TArray<FString> Av = Story.Available(); TArray<FString> Opts, Ids;
	for (const FString& Id : Av) for (const auto& O : Order) if (Id == O[0]) { Opts.Add(O[1]); Ids.Add(Id); }
	FString Way = Ids.Num() ? Ids[0] : FString();
	if (Ids.Num()) { co_await Choose(TEXT(""), Opts); Way = Ids[FMath::Clamp(ChoiceIndex, 0, Ids.Num() - 1)]; }
	TArray<FString> Seq;
	if (Way == TEXT("spoke_truth")) Seq = { TEXT("D01.Roll.Ila.Spoken"), TEXT("D01.Roll.Arjuna.Spoken2"), TEXT("D01.Roll.Ila.Spoken2") };
	else if (Way == TEXT("saw_him_unasked")) Seq = { TEXT("D01.Roll.Ila.Unasked") };
	else if (Way == TEXT("delegated"))
	{
		Ila->SetPose("work");
		Ila->HoldBell();
		if (Ila->Bell.IsValid())
		{
			IlaDetail(Ila, Ila->Bell.Get());
			Sfx(KuruSfx(TEXT("Sfx_Bell")), .45f, .75f);
			UE_LOG(LogKuru, Display, TEXT("KURU roll: low bell returned"));
		}
		co_await Say(TEXT("D01.Roll.Ila.Delegated"), Ila);
		TwoShot(Player, Ila, 3.f, FVector2D(.75f,.45f));
		Seq = { TEXT("D01.Roll.Arjuna.Delegated2"), TEXT("D01.Roll.Ila.Delegated2") };
	}
	else if (Way == TEXT("uncertain")) { if (Story.Has(TEXT("D01.Know.VasuTune"))) { Seq.Add(TEXT("D01.Roll.Arjuna.WrongTune")); Seq.Add(TEXT("D01.Roll.Ila.WrongTune")); } Seq.Add(TEXT("D01.Roll.Ila.Uncertain")); }
	else Seq = { TEXT("D01.Roll.Ila.Silent") };
	for (const FString& K : Seq) co_await Say(K);
	if (Story.Has(TEXT("D01.Mitra.Carried")) && Story.Has(TEXT("D01.Chose.Mitra"))) co_await Say(TEXT("D01.Roll.Ila.Mitra"));
	{ const float Gx = 14.5f, Gz = 261.8f, Gy = Ground(Gx, Gz); Shot(FVector(Gx - 1.5f, Gy + 3.2f, Gz + 5), FVector(Gx, Gy, Gz), 40.f); }
	if (Way == TEXT("delegated")) Ila->PutAwayBell();
	co_await Say(TEXT("D01.Roll.Ila.Gap")); co_await Wait(1.4f);
	co_await FadeTo(1.f, 1.8f); bCine = false;
	const int32 R = Story.Complete(Way);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s, finished %d (available %d)"), *Way, R, *Story.Beat(), Story.Finished() ? 1 : 0, Av.Num());
}

// ---------- Day 2: The Standard in the Dust ----------
void AKuruGameMode::PlaceCar(float X, float Z, float Yaw)
{
	Figures[TEXT("chariot")]->Place(X, Z, Yaw); const bool bWas = bRiding; CarPath.Reset(); CarSpeed = 0.f; bRiding = true; UpdateCar(0.f); bRiding = bWas; if (!bWas && Player) { Player->Dy = 0.f; Player->SetPose("stand"); }
}

// Clears what a day put on the field; the camp, the car and its team, Krishna and Arjuna stay.
void AKuruGameMode::ResetStage()
{
	auto& PP = Camera->GetCameraComponent()->PostProcessSettings;
	PP.AutoExposureMinBrightness = PP.AutoExposureMaxBrightness = ExteriorExposure;
	PP.bOverride_ColorGammaShadows = PP.bOverride_ColorGainHighlights = true;
	bLooking = false;
	WalkPartner.Reset();
	for (const auto& Cloth : BakedStandards) if (Cloth.IsValid()) Cloth->SetActorHiddenInGame(false);
	if (Figures.Contains(TEXT("arjuna"))) Player = Figures[TEXT("arjuna")];
	Talk(); SetNight(0.f); MoveDy = -1e9f; if (Figures.Contains(TEXT("arjuna"))) Figures[TEXT("arjuna")]->ShowSlot(TEXT("Crown"), !(Story.Chapter() == TEXT("D17") && Story.Beat() == TEXT("D17.Close"))); for (auto& T : TentCloth) if (T.IsValid()) T->SetActorHiddenInGame(false); OnTick = nullptr; FovWarp = 0.f; MoveScale = 1.f; bMace = false; if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(false);
	TArray<FString> Gone;
	for (const auto& KV : Figures) { const FString& Id = KV.Key; if (Id == TEXT("arjuna") || Id == TEXT("krishna") || Id == TEXT("chariot") || Id == TEXT("ila") || Id.StartsWith(TEXT("horse")) || Id.StartsWith(TEXT("camp")) || Id.StartsWith(TEXT("walker"))) continue; Gone.Add(Id); }
	for (const FString& Id : Gone) { if (Figures[Id]) { if (Figures[Id]->Rider) Figures[Id]->Rider->Destroy(); Figures[Id]->Destroy(); } Figures.Remove(Id); }
	for (auto& KV : Flags) if (KV.Value) KV.Value->Destroy();
	Flags.Reset(); Carrying = nullptr; bKrAfoot = false; CamDist = 0.f; if (Discus) Discus->SetVisibility(false); bCine = false; bRiding = false; Blows.Reset(); bBlowStop = true;
	Player->Dy = 0.f; Player->SetPose("stand"); Dusk(0.f);
}

AActor* AKuruGameMode::Standard(float X, float Z, bool bMend, float High, float Wide)
{
	AActor* A = GetWorld()->SpawnActor<AActor>(); USceneComponent* Base = NewObject<USceneComponent>(A); A->SetRootComponent(Base); Base->RegisterComponent();
	UMaterialInterface* Flat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Flat.M_Flat"));
	auto Part = [&](const TCHAR* Mesh, FVector At, FVector Scale, FLinearColor C)
	{
		UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(A); M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Mesh)); M->SetupAttachment(Base); M->RegisterComponent(); M->SetRelativeLocation(At); M->SetRelativeScale3D(Scale);
		if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Flat, M)) { Mat->SetVectorParameterValue(TEXT("Color"), C); M->SetMaterial(0, Mat); }
	};
	const float H = High * 100.f;
	Part(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(0, 0, H * 0.5f), FVector(0.07f, 0.07f, High), FLinearColor(0.045f, 0.018f, 0.008f));
	const TCHAR* Name = bMend ? TEXT("MendedHorse") : TEXT("Horse");
	const FString Path = FString::Printf(TEXT("/Game/Kuru/Standards/%s.%s"), Name, Name);
	const float Scale = Wide / 3.65f;
	auto* Cloth = NewObject<UStaticMeshComponent>(A);
	Cloth->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
	Cloth->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Cloth->SetupAttachment(Base);
	Cloth->SetRelativeLocation(FVector(0,0,H - 10.f - 778.f*Scale));
	Cloth->SetRelativeScale3D(FVector(Scale));
	Cloth->RegisterComponent();
	A->SetActorLocationAndRotation(ToUE(X, Ground(X, Z), Z), FRotator(0, -16.f, 0));
	return A;
}

void AKuruGameMode::Company(const FString& Id, float X, float Z, int32 N)
{
	for (int32 i = 0; i < N; ++i)
	{
		const FString Name = FString::Printf(TEXT("%s%d"), *Id, i); if (Figures.Contains(Name)) continue;
		AKuruFigure* H = Spawn(Name, TEXT("soldier"), X + (i - N / 2.f) * 1.6f, Z + 2 + (i % 2) * 1.4f, 0); H->Face(X, Z - 30); H->Give(2.3f, 0.02f, FLinearColor(0.2f, 0.12f, 0.06f)); H->SetPose("spear");
	}
}

AKuruFigure* AKuruGameMode::Elephant(const FString& Id, float X, float Z, float Yaw, float Scale, const FString& RiderAsset)
{
	AKuruFigure* E = Spawn(Id, TEXT("elephant"), X, Z, Yaw, Scale); E->bElephant = true; E->Off = FMath::FRand(); E->Phase = FMath::FRand() * 6.f;
	if (!RiderAsset.IsEmpty()) { E->Rider = Spawn(Id + TEXT("_rider"), RiderAsset, X, Z, Yaw); E->Rider->SetPose("sit"); E->Rider->Dy = 1.f; }
	return E;
}

// Holding the gaze on one of the targets reads it; a read target can be called. Returns when one is newly read (RecIndex, bRecChosen false) or called (bRecChosen true).
FKuruTask AKuruGameMode::Recognise(TArray<FVector> Targets, FString ReadPrompt, FString CallPrompt, bool bElders, TArray<FString> Names)
{
	bCine = false;
	bLooking = true;
	RecIndex = -1; bRecChosen = false; float Held = 0.f; int32 Sel = -1;
	constexpr float ReadSeconds = 1.1f;
	const bool bEnough = bElders && RecKnown.Contains(0) && RecKnown.Contains(1);
	const bool bSeeAll = FParse::Param(FCommandLine::Get(),TEXT("KuruSeeAll"));
	int32 AutoWant = 0; FParse::Value(FCommandLine::Get(), TEXT("KuruPick="), AutoWant); AutoWant = FMath::Clamp(AutoWant, 0, Targets.Num() - 1);
	if (bElders) for (int32 i=0; i<Targets.Num(); ++i) if (!RecKnown.Contains(i)) { AutoWant=i; break; }
	co_await Until([&]
	{
		if (Pressed(EKeys::Tab)) return true;
		if (bEnough && (bAuto ? !bSeeAll : bInteract)) { RecIndex = -2; return true; }
		const FVector Pos = Player->Head() + FVector(0,.65f,0);
		const int32 Step = (Pressed(EKeys::Right) || Pressed(EKeys::D)) - (Pressed(EKeys::Left) || Pressed(EKeys::A));
		if (Step || bAuto)
		{
			int32 Aim = AutoWant;
			if (Step)
			{
				float Nearest = 10.f;
				for (int32 i=0; i<Targets.Num(); ++i)
				{
					// Only the elders are one-shot. On other rides players can call a known standard.
					if (i == Sel || (bElders && RecKnown.Contains(i))) continue;
					const FVector To = Targets[i] - Pos;
					float Angle = -Step * FMath::FindDeltaAngleRadians(CamYaw, FMath::Atan2(To.X,To.Z));
					if (Angle < 0) Angle += 2*PI;
					if (Angle < Nearest) { Nearest = Angle; Aim = i; }
				}
			}
			const FVector To = Targets[Aim] - Pos;
			CamYaw = FMath::Atan2(To.X, To.Z);
			CamPitch = -FMath::Atan2(To.Y, FVector2D(To.X, To.Z).Size());
		}
		const FVector Fwd = FVector(FMath::Sin(CamYaw),-FMath::Tan(CamPitch),FMath::Cos(CamYaw)).GetSafeNormal();
		int32 Best = -1; float BestDot = FMath::Cos(FMath::DegreesToRadians(4.5f));
		for (int32 i = 0; i < Targets.Num(); ++i) { const float Dot = FVector::DotProduct(Fwd, (Targets[i] - Pos).GetSafeNormal()); if (Dot > BestDot) { BestDot = Dot; Best = i; } }
		if (Best != Sel) { Sel = Best; Held = 0.f; }
		const bool bKnown = Sel >= 0 && RecKnown.Contains(Sel);
		const FString Guide = KeyName(EKeys::A) + TEXT(" / ") + KeyName(EKeys::D) + TEXT(" · ") + Story.Text(TEXT("D01.Scan.Cycle"))
			+ TEXT("     ") + KeyName(EKeys::Tab) + TEXT(" · ") + Story.Text(TEXT("D01.Scan.List"));
		FString Hint = Guide;
		if (bKnown && Names.IsValidIndex(Sel)) Hint = TEXT("E · ") + Story.Text(Names[Sel]) + TEXT("     ") + Guide;
		else if (bEnough || (!bElders && bKnown)) Hint = TEXT("E · ") + CallPrompt + TEXT("     ") + Guide;
		else if (Sel >= 0 && !bKnown) Hint = ReadPrompt + TEXT("     ") + Guide;
		if (Overlay) Overlay->SetPrompt(Hint);
		GazeProgress = 0.f;
		if (Sel >= 0 && !bKnown)
		{
			// A hitch on the first frame of a new target cannot complete the dwell.
			Held += FMath::Min(GetWorld()->GetDeltaSeconds(), .15f);
			const FVector& Target = Targets[Sel];
			GazeTarget = ToUE(Target.X, Target.Y, Target.Z);
			GazeProgress = Held / ReadSeconds;
			if (Held >= ReadSeconds) { RecKnown.Add(Sel); RecIndex = Sel; return true; }
		}
		else if (!bElders && bKnown && bInteract) { RecIndex = Sel; bRecChosen = true; return true; }
		return false;
	});
	bLooking = false;
	GazeProgress = 0.f;
	if (Overlay) Overlay->SetGazeProgress(0.f);
	UE_LOG(LogKuru, Display, TEXT("KURU gaze %d, read %d, called %d"), RecIndex, RecKnown.Num(), bRecChosen);
	if (Overlay) Overlay->SetPrompt(TEXT(""));
}

FKuruTask AKuruGameMode::D02Open()
{
	Dusk(0.25f); PlaceCar(3, 196, PI);
	if (FVector2D::Distance(Player->Pos, FVector2D(2, 286)) > 40.f || bRiding) { bRiding = false; Player->Dy = 0.f; Player->SetPose("stand"); Player->Place(2, 286, PI); CamYaw = PI; CamPitch = 0.12f; }
	AKuruFigure* Ila = Figures.Contains(TEXT("ila")) ? Figures[TEXT("ila")].Get() : CastAs(TEXT("ila"), TEXT("ila"), 9, 262, 0);
	Ila->Place(9, 262, 0); Ila->Face(9.3f, 260); Ila->SetPose("work");
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.4f);
	bControl = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D02.Open.Obj")));
	const FVector2D At(8.6f, 263.3f); Nav = At; if (Marker) { Marker->SetActorLocation(ToUE(At.X, Ground(At.X, At.Y) + 0.3f, At.Y)); Marker->SetActorHiddenInGame(false); }
	FString Done;
	co_await Until([&]
	{
		const bool bNear = FVector2D::Distance(Player->Pos, At) < 2.2f;
		if (Overlay) Overlay->SetPrompt(bNear ? TEXT("E · ") + Story.Text(TEXT("D02.Open.Speak")) : FString());
		if (bNear && bInteract) Done = TEXT("heard_mend"); else if (FVector2D::Distance(Player->Pos, FVector2D(3, 196)) < 5.f) Done = TEXT("walked_past");
		return !Done.IsEmpty();
	});
	if (Overlay) { Overlay->SetPrompt(TEXT("")); Overlay->SetObjective(TEXT("")); }
	if (Marker) Marker->SetActorHiddenInGame(true);
	Nav.Reset();
	if (Done == TEXT("heard_mend"))
	{
		bControl = false; Player->Speed = 0.f; Ila->Face(Player->Pos.X, Player->Pos.Y); Player->Face(Ila->Pos.X, Ila->Pos.Y); Ila->SetPose("stand"); co_await Wait(0.5f); TwoShot(Player, Ila, 3.8f, FVector2D(0.75f, 0.45f)); Talk(Player, TEXT("arjuna"), Ila);
		const FString Regard = Story.Value(TEXT("Ila.Regard"));
		co_await Say(Regard == TEXT("trusts") ? TEXT("D02.Open.Ila.Trusts") : Regard == TEXT("waits") ? TEXT("D02.Open.Ila.Waits") : Regard == TEXT("surprised") ? TEXT("D02.Open.Ila.Surprised") : TEXT("D02.Open.Ila.Guarded"));
		for (const TCHAR* K : { TEXT("D02.Open.Ila.00"), TEXT("D02.Open.Ila.01"), TEXT("D02.Open.Arjuna.01"), TEXT("D02.Open.Ila.02"), TEXT("D02.Open.Ila.03"), TEXT("D02.Open.Ila.04"), TEXT("D02.Open.Arjuna.02"), TEXT("D02.Open.Ila.05") }) co_await Say(K);
		Talk(); bCine = false; bControl = true; Ila->SetPose("work"); Ila->Face(9.3f, 260);
		AKuruFigure* Car = Figures[TEXT("chariot")]; const float Y = Car->YawRad;
		if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Board.Obj")));
		co_await Reach(Car->Pos.X + FMath::Cos(Y) * 1.7f - FMath::Sin(Y) * 1.5f, Car->Pos.Y - FMath::Sin(Y) * 1.7f - FMath::Cos(Y) * 1.5f, Story.Text(TEXT("D02.Open.Board")), 1.8f);
		co_await Say(TEXT("D02.Open.Krishna.01"));
	}
	Mount();
	const int32 R = Story.Complete(Done);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Done, R, *Story.Beat());
}

static const struct { const TCHAR* Id; float X, Z; } GCompanies[] = { { TEXT("matsya"), -62, 74 }, { TEXT("hari"), -118, 62 }, { TEXT("panchala"), -88, 96 } };

FKuruTask AKuruGameMode::D02Wind()
{
	Dusk(0.f);
	ApproachRanks();
	if (!bRiding) { PlaceCar(3, 196, PI); Mount(); }
	for (const auto& C : GCompanies) if (!Flags.Contains(C.Id)) Flags.Add(C.Id, Standard(C.X, C.Z, FString(C.Id) == TEXT("hari"), 6.5f, 2.4f));
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D02.Wind.Obj")));
	CarPath = { FVector2D(2, 182), FVector2D(0, 170), FVector2D(-30, 140), FVector2D(-70, 128) }; CarMax = 9.f;
	bRoadView = Time - LastLook > 1.6f;
	co_await Say(TEXT("D02.Wind.Krishna.01"));
	co_await Until([this] { return CarPath.Num() == 0; });
	bRoadView = false;
	co_await Say(TEXT("D02.Wind.Krishna.02"));
	Company(TEXT("mat"), -62, 74, 5); Company(TEXT("pan"), -88, 96, 5); Company(TEXT("lef"), -118, 62, 5);
	const bool bKnowsMend = Story.Has(TEXT("D02.Know.Mend"));
	const TCHAR* Marks[] = { TEXT("D02.Wind.East"), TEXT("D02.Wind.West"), TEXT("D02.Wind.Middle") };
	bool bList = FParse::Param(FCommandLine::Get(), TEXT("KuruStandardList"));
	TArray<int32> Left = { 0, 1, 2 }; bool bMisled = false, bFound = false;
	if (!bList && bKnowsMend && Overlay)
	{
		Overlay->SetToast(Story.Text(TEXT("D02.Wind.Fallback")));
		ToastUntil = Time + 6.f;
	}
	while (!bFound)
	{
		RecKnown.Reset(); int32 Chosen = -1;
		while (Chosen < 0)
		{
			TArray<FVector> T;
			for (int32 i : Left) T.Add(FVector(GCompanies[i].X + 1.16f, Ground(GCompanies[i].X, GCompanies[i].Z) + 5.48f, GCompanies[i].Z - .33f));
			if (!bList)
			{
				co_await Recognise(T, Story.Text(TEXT("D01.Scan.Read")), Story.Text(TEXT("D01.Scan.Call")));
				bList = RecIndex < 0;
			}
			if (bList)
			{
				if (Overlay) Overlay->SetToast(TEXT(""));
				TArray<FString> Options;
				for (int32 i : Left) Options.Add(Marks[i]);
				co_await Choose(Story.Text(TEXT("D02.Wind.Inspect")), Options);
				RecIndex = ChoiceIndex;
				bRecChosen = false;
			}
			const int32 Which = Left[RecIndex];
			if (bRecChosen) Chosen = Which;
			else
			{
				const FVector Mark = T[RecIndex] + FVector(.4f,-.17f,-.11f);
				Shot(Mark+FVector(.92f,.03f,3.28f), Mark, 36.f);
				co_await Say(Which == 1 ? (bKnowsMend ? TEXT("D02.Wind.Arjuna.Mend") : TEXT("D02.Wind.Arjuna.NoMend")) : TEXT("D02.Wind.Arjuna.Whole"));
				if (bList)
				{
					co_await Choose(Story.Text(Marks[Which]), {TEXT("D01.Scan.Call"), TEXT("D02.Wind.Another")});
					if (ChoiceIndex == 0) Chosen = Which;
				}
				bCine = false;
			}
		}
		const auto& C = GCompanies[Chosen];
		UE_LOG(LogKuru, Display, TEXT("KURU wind: called the %s standard"), C.Id);
		if (Chosen == 1) { CarPath = { FVector2D(C.X + 14, C.Z + 16), FVector2D(C.X + 8, C.Z + 10) }; CarMax = 8.f; co_await Say(TEXT("D02.Wind.Krishna.Ack")); co_await Until([this] { return CarPath.Num() == 0; }); bFound = true; }
		else
		{
			bMisled = true; co_await Say(TEXT("D02.Wind.Arjuna.Wrong"));
			CarPath = { FVector2D(C.X + 12, C.Z + 14), FVector2D(C.X + 8, C.Z + 10) }; CarMax = 8.f; co_await Until([this] { return CarPath.Num() == 0; });
			for (const TCHAR* K : { TEXT("D02.Wind.Krishna.Wrong"), TEXT("D02.Wind.Arjuna.Wrong2"), TEXT("D02.Wind.Krishna.Wrong2") }) co_await Say(K);
			Left.Remove(Chosen);
		}
	}
	const TCHAR* Done = bMisled ? TEXT("misled_once") : TEXT("read_mend");
	const int32 R = Story.Complete(Done);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), Done, R, *Story.Beat());
}

// Bhima's work with the mace runs beside the player's exchange: each queued elephant is met, struck, and either felled or turned.
FKuruTask AKuruGameMode::BhimaWork(AKuruFigure* Bh)
{
	while (!bBlowStop)
	{
		co_await Until([this] { return Blows.Num() > 0 || bBlowStop; });
		if (bBlowStop) break;
		bBlowBusy = true; AKuruFigure* E = Blows[0].Key; const bool bFells = Blows[0].Value; Blows.RemoveAt(0);
		const float A = E->YawRad; const FVector2D At(E->Pos.X + FMath::Sin(A) * 2.6f - FMath::Cos(A) * 1.6f * E->Side, E->Pos.Y + FMath::Cos(A) * 2.6f + FMath::Sin(A) * 1.6f * E->Side);
		E->WalkTo.Reset(); Bh->SetPose("stand"); Bh->WalkTo = At; Bh->WalkSpeed = 6.f; co_await Until([Bh] { return !Bh->WalkTo.IsSet(); });
		Bh->Face(E->Pos.X, E->Pos.Y); Bh->SetPose("windup"); E->WalkTo.Reset(); E->Rear = 1.f;
		// the blows that bring one down are seen from beside him, low
		if (bFells)
		{
			const float G = Ground(Bh->Pos.X, Bh->Pos.Y); const FVector2D Dn = (E->Pos - Bh->Pos).GetSafeNormal();
			// from whichever side keeps the camera clear of the other animals
			FVector2D Best; float BestD = -1.f;
			for (float Sg : { 1.f, -1.f })
			{
				const FVector2D P(Bh->Pos.X - Dn.X * 4.5f - Dn.Y * 3.5f * Sg, Bh->Pos.Y - Dn.Y * 4.5f + Dn.X * 3.5f * Sg); float Near = 1e9f;
				for (const auto& KV : Figures) if (KV.Value && KV.Value->bElephant) Near = FMath::Min(Near, FVector2D::Distance(KV.Value->Pos, P));
				if (Near > BestD) { BestD = Near; Best = P; }
			}
			Shot(FVector(Best.X, G + 1.2f, Best.Y), FVector(Bh->Pos.X + Dn.X * 1.4f, G + 2.1f, Bh->Pos.Y + Dn.Y * 1.4f), 48.f);
		}
		co_await Wait(0.55f);
		Bh->SetPose("strike"); co_await Wait(0.16f); Shake = FMath::Max(Shake, 0.3f); E->Rear = 0.f;
		if (bFells) E->bFall = true; else { E->Swing = 0.f; E->WalkTo = FVector2D(E->Pos.X - 30 * E->Side, E->Pos.Y - 70); E->WalkSpeed = 4.2f; }
		co_await Wait(bFells ? 1.3f : 0.7f); if (bFells) bCine = false; Bh->SetPose("windup"); bBlowBusy = false;
	}
}

FKuruTask AKuruGameMode::D02Kalinga()
{
	Dusk(0.f); const auto& C = GCompanies[1]; AKuruFigure* Car = Figures[TEXT("chariot")];
	if (!bRiding) { PlaceCar(C.X + 8, C.Z + 10, -2.2f); Mount(); }
	if (!Flags.Contains(TEXT("hari"))) for (const auto& G : GCompanies) Flags.Add(G.Id, Standard(G.X, G.Z, FString(G.Id) == TEXT("hari"), 6.5f, 2.4f));
	Company(TEXT("lef"), C.X, C.Z, 5);
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D02.Kalinga.Obj")));
	// the Kalinga press: three elephants with the king on the middle one, foot between them; Bhima alone in front of them with the mace
	static const float Line[3][2] = { { -150, 24 }, { -138, 15 }, { -127, 26 } };
	AKuruFigure* Els[3];
	for (int32 i = 0; i < 3; ++i) { const float X = Line[i][0], Z = Line[i][1]; Els[i] = Elephant(FString::Printf(TEXT("el%d"), i), X, Z, FMath::Atan2(6.f, 40.f), i == 1 ? 1.1f : 1.f, i == 1 ? TEXT("shalya") : TEXT("soldier")); Els[i]->Side = i == 0 ? -1.f : 1.f; Els[i]->WalkTo = FVector2D(X + 4, Z + 30); Els[i]->WalkSpeed = 2.6f; continue; Els[i]->WalkSpeed = 1.9f; }
	TArray<AKuruFigure*> Foot;
	for (int32 i = 0; i < 7; ++i) { const float X = -154 + i * 5.f, Z = 22 - (i % 3) * 3; AKuruFigure* H = Spawn(FString::Printf(TEXT("kalinga%d"), i), TEXT("soldier"), X, Z, 0); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); H->WalkTo = FVector2D(X + 4, Z + 22); H->WalkSpeed = 1.7f; Foot.Add(H); }
	AKuruFigure* Bh = Figures.Contains(TEXT("bhima")) ? Figures[TEXT("bhima")].Get() : Spawn(TEXT("bhima"), TEXT("bhima"), -134, 50, 0);
	Bh->Place(-134, 50, 0); Bh->Face(-139, 20); Bh->Give(1.5f, 0.045f, FLinearColor(0.25f, 0.2f, 0.12f)); Bh->Give(0.36f, 0.13f, FLinearColor(0.16f, 0.13f, 0.1f), 0.86f); Bh->SetPose("windup");
	CamYaw = FMath::Atan2(-139 - Car->Pos.X, 26 - Car->Pos.Y); CamPitch = 0.08f;
	for (const TCHAR* K : { TEXT("D02.Kalinga.Krishna.01"), TEXT("D02.Kalinga.Arjuna.01"), TEXT("D02.Kalinga.Krishna.02") }) co_await Say(K);
	CarPath = { FVector2D(-121, 57), FVector2D(-131, 51), FVector2D(-141, 55), FVector2D(-137, 66), FVector2D(-123, 71), FVector2D(C.X + 8, C.Z + 10) }; CarMax = 5.5f;
	Blows.Reset(); bBlowStop = false; bBlowBusy = false; FKuruTask Work = BhimaWork(Bh); Work.Start();
	int32 Beat = 0;
	auto Scatter = [&Foot](int32 N) { for (int32 i = 0; i < N && Foot.Num(); ++i) { AKuruFigure* H = Foot[0]; Foot.RemoveAt(0); H->SetPose("stand"); H->WalkTo = FVector2D(H->Pos.X + (H->Pos.X < -139 ? -18 : 18), H->Pos.Y - 60); H->WalkSpeed = 3.6f; } };
	OnWindow = [&, this](const FString& Cue)
	{
		// the last tusk's follow-through is settled when the next window opens
		if (Cue == TEXT("tusk"))
		{
			AKuruFigure* E = Els[Beat == 0 ? 0 : 2]; const FVector2D D = Car->Pos - E->Pos; const float L = FMath::Max(1.f, D.Size());
			E->WalkTo = E->Pos + D * FMath::Max(0.f, L - 6.5f) / L; E->WalkSpeed = 9.f; E->Swing = 1.f; E->Side = (FMath::Cos(E->YawRad) * D.X - FMath::Sin(E->YawRad) * D.Y) > 0 ? 1.f : -1.f;
			CamYaw = FMath::Atan2(E->Pos.X - Car->Pos.X, E->Pos.Y - Car->Pos.Y); CamPitch = 0.05f;
			Blows.Add({ E, Beat == 0 }); Scatter(2);
		}
		else if (Cue == TEXT("archer")) { const FVector Cp(Car->Pos.X, Ground(Car->Pos.X, Car->Pos.Y), Car->Pos.Y); Loose(Cp + FVector(-14, 4, -38), Cp + FVector(0.3f, 2.3f, 0)); for (int32 i = 0; i < FMath::Min(3, Foot.Num()); ++i) { Foot[i]->Face(Car->Pos.X, Car->Pos.Y); Foot[i]->SetPose("strike"); } }
		Shake = 0.4f; ++Beat;
	};
	co_await Exchange({ TEXT("tusk"), TEXT("archer"), TEXT("lurch"), TEXT("tusk"), TEXT("archer") }, { 1400.f, 1100.f, 1000.f, 900.f, 800.f }, nullptr);
	OnWindow = nullptr; const bool bClean = ExStaggers == 0;
	co_await Until([this] { return CarPath.Num() == 0 && Blows.Num() == 0 && !bBlowBusy; });
	// the king's elephant: seen from the car, across the field
	AKuruFigure* King = Els[1]; King->WalkTo.Reset();
	{
		const FVector2D D = King->Pos - Car->Pos; const float L = FMath::Max(1.f, D.Size()), Back = FMath::Max(0.f, L - 13.f); const float Ky = Ground(King->Pos.X, King->Pos.Y);
		Shot(FVector(Car->Pos.X + D.X / L * Back - D.Y / L * 5, Ground(Car->Pos.X, Car->Pos.Y) + 2.6f, Car->Pos.Y + D.Y / L * Back + D.X / L * 5), FVector(King->Pos.X, Ky + 2.2f, King->Pos.Y), 36.f);
	}
	Blows.Add({ King, true });
	co_await Say(bClean ? TEXT("D02.Kalinga.Krishna.Clean") : TEXT("D02.Kalinga.Krishna.Rough"));
	co_await Until([this] { return Blows.Num() == 0 && !bBlowBusy; });
	Scatter(9); co_await Wait(2.6f); bBlowStop = true; co_await Wait(0.1f);
	bCine = false; CamYaw = FMath::Atan2(King->Pos.X - Car->Pos.X, King->Pos.Y - Car->Pos.Y);
	co_await Wait(1.f); Bh->SetPose("stand"); Bh->WalkTo = FVector2D(C.X - 6, C.Z + 30); Bh->WalkSpeed = 1.5f;
	co_await Say(TEXT("D02.Kalinga.Arjuna.02")); co_await Say(TEXT("D02.Kalinga.Krishna.03"));
	const TCHAR* Done = bClean ? TEXT("held_clean") : TEXT("held_struggling");
	const int32 R = Story.Complete(Done);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), Done, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D02Turn()
{
	Dusk(0.f); const auto& C = GCompanies[1]; AKuruFigure* Car = Figures[TEXT("chariot")]; const float Fx = -126, Fz = 58, Fy = Ground(Fx, Fz);
	if (!bRiding) { PlaceCar(C.X + 8, C.Z + 10, -2.2f); Mount(); }
	if (!Flags.Contains(TEXT("hari"))) Flags.Add(TEXT("hari"), Standard(C.X, C.Z, true, 6.5f, 2.4f));
	for (int32 i = 0; i < 4; ++i) { const FString Id = FString::Printf(TEXT("lef%d"), i); AKuruFigure* M = Figures.Contains(Id) ? Figures[Id].Get() : Spawn(Id, TEXT("soldier"), 0, 0, 0); M->Place(Fx - 6 + (i - 2) * 1.6f, Fz - 8 + (i % 2) * 1.4f, 0); M->Face(Fx, Fz); M->SetPose("stand"); }
	// the standard lies where its bearer sat down
	AActor* Flag = Flags[TEXT("hari")]; Flag->SetActorLocationAndRotation(ToUE(Fx, Fy + 0.09f, Fz), FRotator(0, 140.f, 88.f));
	// nothing that fell in the press lies across the standard
	for (int32 i = 0; i < 3; ++i) { const FString Id = FString::Printf(TEXT("el%d"), i); if (!Figures.Contains(Id)) continue; AKuruFigure* E = Figures[Id]; FVector2D D = E->Pos - FVector2D(Fx, Fz); if (D.Size() < 16.f) { D = D.GetSafeNormal(); if (D.IsNearlyZero()) D = FVector2D(-1, 0); E->Pos = FVector2D(Fx, Fz) + D * 18.f; E->Apply(); } }
	AKuruFigure* Hari = Spawn(TEXT("hari"), TEXT("soldier"), Fx - 0.9f, Fz + 0.5f, 0); Hari->Face(Fx + 4, Fz + 6); Hari->SetPose("slumpGround"); Hari->Dy = -0.8f; Hari->Apply();
	AKuruFigure* Kanu = Spawn(TEXT("kanu"), TEXT("boy"), Fx + 1.4f, Fz + 1.2f, 0, 0.9f); Kanu->Face(Fx, Fz);
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D02.Turn.Obj")));
	co_await Say(TEXT("D02.Turn.Arjuna.01")); co_await Say(TEXT("D02.Turn.Krishna.01"));
	bRiding = false; Player->Dy = 0.f; Player->SetPose("stand");
	{ const float Y = Car->YawRad; Player->Place(Car->Pos.X - 1.9f * FMath::Cos(Y) - 0.4f * FMath::Sin(Y), Car->Pos.Y + 1.9f * FMath::Sin(Y) - 0.4f * FMath::Cos(Y), Y); CamYaw = FMath::Atan2(Fx - Player->Pos.X, Fz - Player->Pos.Y); }
	bControl = true;
	co_await Reach(Fx + 1.2f, Fz + 2.4f, Story.Text(TEXT("Action.Kneel")));
	if (Overlay) Overlay->SetObjective(TEXT(""));
	bControl = false; Player->Speed = 0.f; Kanu->Face(Player->Pos.X, Player->Pos.Y); Player->Face(Kanu->Pos.X, Kanu->Pos.Y); TwoShot(Player, Kanu, 3.2f, FVector2D(1, 0)); Talk(Player, TEXT("arjuna"), Kanu);
	co_await Say(TEXT("D02.Turn.Kanu.01")); co_await Say(TEXT("D02.Turn.Kanu.02")); Talk();
	// the cloth in the dust in front, the pole leading the eye back to the boy and the man who carried it
	Shot(FVector(Fx + 10.8f, Fy + 2.1f, Fz - 2.3f), FVector(Fx + 2.2f, Fy + 0.1f, Fz + 0.2f), 30.f);
	co_await Say(TEXT("D02.Turn.Krishna.Choice"));
	co_await Choose(Story.Text(TEXT("D02.Turn.Heading")), { TEXT("D02.Turn.Choice.Home"), TEXT("D02.Turn.Choice.Stay") });
	const FString Picked = ChoiceIndex == 0 ? TEXT("carried_home") : TEXT("left_with_company");
	if (ChoiceIndex == 0)
	{
		co_await Say(TEXT("D02.Turn.Arjuna.Home")); Flag->SetActorHiddenInGame(true); Player->Give(2.6f, 0.025f, FLinearColor(0.045f, 0.018f, 0.008f)); Player->SetPose("spear"); co_await Say(TEXT("D02.Turn.Kanu.Home"));
		for (int32 i = 0; i < 4; ++i) { AKuruFigure* M = Figures[FString::Printf(TEXT("lef%d"), i)]; M->WalkTo = M->Pos + FVector2D(30, 40); M->WalkSpeed = 1.6f; }
	}
	else
	{
		co_await Say(TEXT("D02.Turn.Arjuna.Stay"));
		Flag->SetActorLocationAndRotation(ToUE(Kanu->Pos.X + 0.35f, Ground(Kanu->Pos.X, Kanu->Pos.Y), Kanu->Pos.Y + 0.2f), FRotator(0, 90.f - FMath::RadiansToDegrees(0.4f), 0)); Kanu->SetPose("spear");
		{ const float Y = Ground(Kanu->Pos.X, Kanu->Pos.Y); Shot(FVector(Kanu->Pos.X + 3.4f, Y + 0.75f, Kanu->Pos.Y + 3.6f), FVector(Kanu->Pos.X + 0.5f, Y + 3.0f, Kanu->Pos.Y), 52.f); }
		co_await Say(TEXT("D02.Turn.Kanu.Stay")); for (int32 i = 0; i < 4; ++i) Figures[FString::Printf(TEXT("lef%d"), i)]->SetPose("spear"); co_await Wait(2.2f);
	}
	bCine = false; bControl = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("Action.Return")));
	{ const float Y = Car->YawRad; co_await Reach(Car->Pos.X + FMath::Cos(Y) * 1.7f - FMath::Sin(Y) * 1.5f, Car->Pos.Y - FMath::Sin(Y) * 1.7f - FMath::Cos(Y) * 1.5f, Story.Text(TEXT("D02.Open.Board")), 1.8f); }
	Mount(); co_await Say(TEXT("D02.Turn.Krishna.After"));
	co_await FadeTo(1.f, 1.2f);
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D02Close()
{
	ResetStage(); ClearDayProps(); Dusk(1.f); PlaceCar(3, 196, 0); Player->Place(4, 278, PI); CamYaw = PI; CamPitch = 0.12f;
	const bool bHome = Story.Value(TEXT("D02.Banner")) == TEXT("carried_home");
	AKuruFigure* Ila = Figures.Contains(TEXT("ila")) ? Figures[TEXT("ila")].Get() : CastAs(TEXT("ila"), TEXT("ila"), 9, 262, 0);
	Ila->Place(9, 262, 0); Ila->Face(9.3f, 260); Ila->SetPose("work");
	co_await FadeTo(0.f, 1.6f); bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D02.Close.Obj")));
	co_await Reach(8.6f, 263.3f, Story.Text(TEXT("D02.Open.Speak")));
	bControl = false; Player->Speed = 0.f; Player->Place(8.6f, 263.5f, PI); Ila->SetPose("stand"); Ila->Face(Player->Pos.X, Player->Pos.Y); Player->Face(Ila->Pos.X, Ila->Pos.Y); co_await Wait(0.5f); TwoShot(Player, Ila, 3.0f, FVector2D(0.75f, 0.45f)); Talk(Player, TEXT("arjuna"), Ila);
	co_await Say(TEXT("D02.Close.Ila.01"));
	if (bHome) Flags.Add(TEXT("cloth"), Standard(11.6f, 260.8f, true, 3.2f, 2.0f));
	co_await Say(bHome ? TEXT("D02.Close.Ila.Cloth") : TEXT("D02.Close.Ila.NoCloth"));
	const TArray<FString> Av = Story.Available(); TArray<FString> Opts = { TEXT("D02.Close.Choice.Named") }, Ids = { TEXT("named_him") };
	if (Av.Contains(TEXT("gave_the_cloth"))) { Opts.Add(TEXT("D02.Close.Choice.Cloth")); Ids.Add(TEXT("gave_the_cloth")); }
	Opts.Add(TEXT("D02.Close.Choice.Silent")); Ids.Add(TEXT("silent"));
	co_await Choose(TEXT(""), Opts); const FString Picked = Ids[FMath::Clamp(ChoiceIndex, 0, Ids.Num() - 1)];
	if (Picked == TEXT("named_him")) { co_await Say(TEXT("D02.Close.Arjuna.Named")); co_await Say(TEXT("D02.Close.Ila.Named")); }
	else co_await Say(Picked == TEXT("gave_the_cloth") ? TEXT("D02.Close.Ila.GaveCloth") : TEXT("D02.Close.Ila.Silent"));
	co_await Say(TEXT("D02.Close.Ila.02")); Talk(); co_await FadeTo(1.f, 1.4f); bCine = false;
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s, finished %d"), *Picked, R, *Story.Beat(), Story.Finished() ? 1 : 0);
}

// ---------- Day 3: When the Driver Steps Down (ported from Web/src/day03.js) ----------
static const float D3Left[2] = { -70, 44 }, D3Stand[2] = { -5, -4 }, D3Car[2] = { 0, -42 };

// The evening and morning word with Ila at the rope line: walk up, turn to each other, frame the two.
FKuruTask AKuruGameMode::IlaTalk(float FromX, float FromZ)
{
	AKuruFigure* Ila = Figures.Contains(TEXT("ila")) ? Figures[TEXT("ila")].Get() : CastAs(TEXT("ila"), TEXT("ila"), 9, 262, 0);
	Ila->Place(9, 262, 0); Ila->Face(9.3f, 260); Ila->SetPose("work");
	if (FromZ > 0.f) { Player->Place(FromX, FromZ, PI); CamYaw = PI; CamPitch = 0.12f; }
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.5f);
	bControl = true;
	co_await Reach(8.6f, 263.3f, Story.Text(TEXT("D02.Open.Speak")));
	bControl = false; Player->Speed = 0.f; Player->Place(8.6f, 263.5f, PI); Ila->SetPose("stand"); Ila->Face(Player->Pos.X, Player->Pos.Y); Player->Face(Ila->Pos.X, Ila->Pos.Y); co_await Wait(0.5f);
	// past Arjuna's shoulder onto her face: she is the one speaking
	{ const FVector HI = Ila->Head(); Shot(FVector(10.5f, HI.Y + 0.08f, 265.1f), FVector(8.85f, HI.Y - 0.14f, 262.f), 34.f); }
}

// Bhishma's car brought forward of its line for the day, with an escort and two elephants; the left company under Kanu.
void AKuruGameMode::D03Stage()
{
	if (Figures.Contains(TEXT("d3_bhishma"))) return;
	ApproachRanks();
	const float Cx = D3Car[0], Cz = D3Car[1];
	Spawn(TEXT("d3_car"), TEXT("chariot"), Cx, Cz, 0);
	static const float Xs[] = { -1.32f, -0.44f, 0.44f, 1.32f };
	for (int32 i = 0; i < 4; ++i) { AKuruFigure* Hs = Spawn(FString::Printf(TEXT("d3_horse%d"), i), TEXT("horse"), Cx + Xs[i], Cz + 3.0f, 0, 0.92f); Hs->bHorse = true; Hs->Off = i * 0.31f; Hs->Sway = i * 1.9f; }
	AKuruFigure* Bh = Spawn(TEXT("d3_bhishma"), TEXT("elder"), Cx - 0.24f, Cz - 0.42f, 0); Bh->Dy = Ground(Cx, Cz) + 0.87f - Ground(Bh->Pos.X, Bh->Pos.Y); Bh->SetPose("spear"); Bh->Apply();
	Flags.Add(TEXT("palm"), Standard(Cx + 1.6f, Cz - 1, false, 7.f, 2.4f));
	for (int32 i = 0; i < 8; ++i) { const float X = Cx + (i < 4 ? -5 - i * 2.4f : 5 + (i - 4) * 2.4f), Z = Cz + 4 + (i % 2) * 1.8f; AKuruFigure* H = Spawn(FString::Printf(TEXT("d3_kuru%d"), i), TEXT("soldier"), X, Z, 0); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); }
	Elephant(TEXT("d3_el0"), -10, -35, 0.1f, 1.05f, TEXT("soldier")); Elephant(TEXT("d3_el1"), 11, -38, -0.1f, 1.05f, TEXT("soldier"));
	const bool bStayed = Story.Value(TEXT("D02.Banner")) == TEXT("left_with_company");
	Flags.Add(TEXT("left"), Standard(D3Left[0] + 0.35f, D3Left[1] + 0.2f, bStayed, bStayed ? 6.5f : 3.4f, bStayed ? 2.4f : 1.0f));
	AKuruFigure* Kanu = Spawn(TEXT("kanu"), TEXT("boy"), D3Left[0], D3Left[1], 0, 0.9f); Kanu->Face(D3Left[0] + 20, D3Left[1] - 40); Kanu->SetPose("spear");
	for (int32 i = 0; i < 6; ++i) { const float X = D3Left[0] + (i - 2.5f) * 1.7f, Z = D3Left[1] + 2.4f + (i % 2) * 1.5f; AKuruFigure* H = Spawn(FString::Printf(TEXT("d3_left%d"), i), TEXT("soldier"), X, Z, 0); H->Face(X + 20, Z - 40); H->Give(2.3f, 0.02f, FLinearColor(0.2f, 0.12f, 0.06f)); H->SetPose("spear"); }
	// the discus: a bright edged wheel in Krishna's right hand, shown only while he is off the car
	if (!Discus)
	{
		AKuruFigure* Kr = Figures[TEXT("krishna")];
		Discus = NewObject<UStaticMeshComponent>(Kr); Discus->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"))); Discus->SetupAttachment(Kr->Body, TEXT("hand_r")); Discus->RegisterComponent();
		Discus->SetRelativeScale3D(FVector(0.46f, 0.46f, 0.012f)); Discus->SetRelativeLocation(FVector(0, 0, 22.f)); Discus->SetRelativeRotation(FRotator(90.f, 0, 0));
		if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Flat.M_Flat")), Discus)) { Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(5.f, 2.6f, 0.5f)); Discus->SetMaterial(0, Mat); }
		UPointLightComponent* L = NewObject<UPointLightComponent>(Kr);
		L->SetupAttachment(Discus); L->RegisterComponent();
		L->SetIntensity(180.f); L->SetAttenuationRadius(140.f); L->SetSourceRadius(22.f);
		L->SetLightColor(FLinearColor(1.f, 0.72f, 0.3f)); L->SetCastShadows(false);
	}
	Discus->SetVisibility(false, true);
}

FKuruTask AKuruGameMode::D03Open()
{
	Dusk(0.3f); PlaceCar(3, 196, PI);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D03.Open.Obj")));
	co_await IlaTalk(2, bRiding || FVector2D::Distance(Player->Pos, FVector2D(2, 286)) > 40.f ? 286.f : -1.f);
	const FString Roll = Story.Value(TEXT("D02.RollAnswer"));
	co_await Say(Roll == TEXT("named") ? TEXT("D03.Open.Ila.Named") : Roll == TEXT("cloth") ? TEXT("D03.Open.Ila.Cloth") : TEXT("D03.Open.Ila.Silent"));
	co_await Say(Story.Value(TEXT("D02.Banner")) == TEXT("left_with_company") ? TEXT("D03.Open.Ila.Stayed") : TEXT("D03.Open.Ila.Home"));
	for (const TCHAR* K : { TEXT("D03.Open.Ila.01"), TEXT("D03.Open.Arjuna.01"), TEXT("D03.Open.Ila.02"), TEXT("D03.Open.Ila.03") }) co_await Say(K);
	bCine = false; bControl = true; AKuruFigure* Ila = Figures[TEXT("ila")]; Ila->SetPose("work"); Ila->Face(9.3f, 260);
	AKuruFigure* Car = Figures[TEXT("chariot")]; const float Y = Car->YawRad;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("Action.Approach")));
	co_await Reach(Car->Pos.X + FMath::Cos(Y) * 1.7f - FMath::Sin(Y) * 1.5f, Car->Pos.Y - FMath::Sin(Y) * 1.7f - FMath::Cos(Y) * 1.5f, Story.Text(TEXT("D02.Open.Board")), 1.8f);
	co_await Say(TEXT("D03.Open.Krishna.01"));
	Mount();
	const int32 R = Story.Complete(TEXT("heard_ila"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete heard_ila -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D03Palm()
{
	Dusk(0.f); D03Stage(); AKuruFigure* Car = Figures[TEXT("chariot")]; AKuruFigure* Bh = Figures[TEXT("d3_bhishma")];
	if (!bRiding) { PlaceCar(3, 196, PI); Mount(); }
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	CamYaw = Car->YawRad; CamPitch = 0.1f;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D03.Palm.Obj")));
	CarPath = { FVector2D(2, 182), FVector2D(0, 170), FVector2D(-30, 140), FVector2D(-58, 122) }; CarMax = 9.f;
	co_await Say(TEXT("D03.Palm.Krishna.01")); co_await Until([this] { return CarPath.Num() == 0; }); co_await Say(TEXT("D03.Palm.Krishna.02"));
	// the habit the day is going to break: you call, he answers
	CamYaw = FMath::Atan2(D3Left[0] - Car->Pos.X, D3Left[1] - Car->Pos.Y);
	co_await Choose(TEXT(""), { TEXT("D03.Action.Left") });
	CarPath = { FVector2D(D3Left[0] + 9, D3Left[1] + 30), FVector2D(D3Left[0] + 7, D3Left[1] + 8) }; CarMax = 9.f;
	co_await Say(TEXT("D03.Palm.Krishna.Along")); co_await Until([this] { return CarPath.Num() == 0; });
	Figures[TEXT("kanu")]->Face(Car->Pos.X, Car->Pos.Y);
	co_await Say(Story.Value(TEXT("D02.Banner")) == TEXT("left_with_company") ? TEXT("D03.Palm.Kanu.Stayed") : TEXT("D03.Palm.Kanu.Home"));
	CamYaw = FMath::Atan2(D3Car[0] - Car->Pos.X, D3Car[1] - Car->Pos.Y); CamPitch = 0.04f;
	co_await Say(TEXT("D03.Palm.Arjuna.01")); co_await Say(TEXT("D03.Palm.Krishna.03"));
	co_await Choose(TEXT(""), { TEXT("D03.Action.Hold") });
	CarPath = { FVector2D(-44, 34), FVector2D(-14, 20), FVector2D(D3Stand[0], 8), FVector2D(D3Stand[0], D3Stand[1]) }; CarMax = 9.f;
	co_await Say(TEXT("D03.Palm.Krishna.Hold")); co_await Until([this] { return CarPath.Num() == 0; });
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D03.Palm.Obj.Stand")));
	Bh->SetPose("bow"); { const float G = Ground(D3Car[0], D3Car[1]); Shot(FVector(D3Car[0] + 3.4f, G + 1.9f, D3Car[1] + 10.5f), FVector(D3Car[0] + 0.3f, G + 2.5f, D3Car[1]), 34.f); }
	co_await Say(TEXT("D03.Palm.Krishna.04")); bCine = false;
	CamYaw = FMath::Atan2(D3Car[0] - Car->Pos.X, D3Car[1] - Car->Pos.Y); CamPitch = 0.06f;
	int32 Beat = 0;
	OnWindow = [&, this](const FString&)
	{
		// his shaft comes in at the car; the answering one goes high over him, and one more of the left company falls back
		const FVector B = Bh->Head() - FVector(0, 0.3f, 0), C(Car->Pos.X, Ground(Car->Pos.X, Car->Pos.Y) + 1.0f, Car->Pos.Y);
		Loose(B, C); Shake = 0.3f; Bh->SetPose("bow");
		Loose(Player->Head() - FVector(0, 0.3f, 0), B + FVector(0, 4.5f, 0));
		const FString Id = FString::Printf(TEXT("d3_left%d"), Beat); if (Figures.Contains(Id)) { AKuruFigure* M = Figures[Id]; M->SetPose("stand"); M->WalkTo = M->Pos + FVector2D(14, 60); M->WalkSpeed = 3.2f; }
		++Beat;
	};
	co_await Exchange({ TEXT("shaft"), TEXT("low"), TEXT("shaft"), TEXT("low"), TEXT("shaft") }, { 1400.f, 1100.f, 1000.f, 900.f, 800.f }, Bh);
	const bool bClean = ExStaggers == 0; Bh->SetPose("bow");
	co_await Say(bClean ? TEXT("D03.Palm.Krishna.Clean") : TEXT("D03.Palm.Krishna.Rough")); co_await Say(TEXT("D03.Palm.Arjuna.02")); co_await Say(TEXT("D03.Palm.Krishna.05"));
	const TCHAR* Done = bClean ? TEXT("held_clean") : TEXT("held_struggling");
	const int32 R = Story.Complete(Done);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), Done, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D03Down()
{
	Dusk(0.f); D03Stage(); AKuruFigure* Car = Figures[TEXT("chariot")]; AKuruFigure* Bh = Figures[TEXT("d3_bhishma")]; AKuruFigure* Kr = Figures[TEXT("krishna")];
	if (!bRiding || FVector2D::Distance(Car->Pos, FVector2D(D3Stand[0], D3Stand[1])) > 20.f) { PlaceCar(D3Stand[0], D3Stand[1], PI); Mount(); }
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	Bh->SetPose("bow"); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D03.Down.Obj")));
	const FString Silent = Story.Text(TEXT("Companion.Reason.NoOneAnswers"));
	// Arjuna is looking at his left when Krishna gets down; the player finds out by calling
	CamYaw = FMath::Atan2(D3Left[0] - Car->Pos.X, D3Left[1] - Car->Pos.Y); CamPitch = 0.08f;
	bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(D3Stand[0] + 1.6f, D3Stand[1] - 16, PI); Kr->Face(D3Car[0], D3Car[1]); Kr->SetPose("discus"); Discus->SetVisibility(true, true);
	co_await Say(TEXT("D03.Down.Arjuna.01"));
	co_await Choose(TEXT(""), { TEXT("D03.Action.Around") });
	if (Overlay) { Overlay->SetToast(Story.Text(TEXT("Action.Around")) + TEXT(" · ") + Silent); ToastUntil = Time + 3.f; }
	co_await Wait(1.6f); co_await Say(TEXT("D03.Down.Arjuna.02"));
	co_await Choose(TEXT(""), { TEXT("D03.Down.Obj") });
	if (Overlay)
	{
		Overlay->SetObjective(TEXT(""));
		Overlay->SetToast(Story.Text(TEXT("Speaker.krishna")) + TEXT(" · ") + Silent);
		ToastUntil = Time + 2.f;
	}
	Spawn(TEXT("tied_reins"), TEXT("tied_reins"), Car->Pos.X, Car->Pos.Y, Car->YawRad);
	Player->SetPose("stand");
	co_await Wait(2.f);
	if (Overlay) Overlay->SetToast(TEXT(""));
	// From the empty driver's side, across the knot to Arjuna.
	{
		const FVector Forward(FMath::Sin(Car->YawRad), 0, FMath::Cos(Car->YawRad));
		const FVector Side(Forward.Z, 0, -Forward.X);
		const FVector Axle(Car->Pos.X, Ground(Car->Pos.X, Car->Pos.Y), Car->Pos.Y);
		Shot(Axle + Side * 2.45 + Forward * 1.14 + FVector(0, 2.48, 0),
			 Axle + Forward * .18 + FVector(0, 1.95, 0), 39.f);
	}
	co_await Say(TEXT("D03.Down.Arjuna.03"), Player);
	// and where he has gone: small, on foot, under the palm and the elephants
	Kr->WalkTo = FVector2D(D3Car[0] + 0.6f, D3Car[1] + 10); Kr->WalkSpeed = 0.85f;
	{ const float Y = Ground(Kr->Pos.X, Kr->Pos.Y); Shot(FVector(Kr->Pos.X + 1.6f, Y + 0.5f, Kr->Pos.Y + 6.5f), FVector(Kr->Pos.X - 0.6f, Y + 2.6f, Kr->Pos.Y - 8), 40.f); }
	co_await Say(TEXT("D03.Down.Arjuna.04")); co_await Wait(0.6f); bCine = false;
	co_await Choose(TEXT(""), { TEXT("D18.Close.Obj") });
	bRiding = false; Player->Dy = 0.f; Player->SetPose("stand");
	{ const float Y = Car->YawRad; Player->Place(Car->Pos.X + 1.9f * FMath::Cos(Y) - 0.4f * FMath::Sin(Y), Car->Pos.Y - 1.9f * FMath::Sin(Y) - 0.4f * FMath::Cos(Y), PI); }
	bControl = true; CamDist = 7.5f; CamYaw = PI; CamPitch = 0.16f;
	if (Overlay) { Overlay->SetObjective(Story.Text(TEXT("D03.Down.Obj.Run"))); }
	// the ground between: the elephants cross it, and Bhishma has put his bow down
	Figures[TEXT("d3_el0")]->WalkTo = FVector2D(26, -30); Figures[TEXT("d3_el0")]->WalkSpeed = 2.4f; Figures[TEXT("d3_el1")]->WalkTo = FVector2D(-24, -38); Figures[TEXT("d3_el1")]->WalkSpeed = 2.2f; Bh->SetPose("glove");
	FKuruTask Line = Say(TEXT("D03.Down.Bhishma.01"), Bh); Line.Start();
	if (Marker) Marker->SetActorHiddenInGame(false);
	co_await Until([&]
	{
		const FVector2D At(Kr->Pos.X, Kr->Pos.Y + 1.2f); Nav = At; if (Marker) Marker->SetActorLocation(ToUE(At.X, Ground(At.X, At.Y) + 0.3f, At.Y));
		for (const TCHAR* E : { TEXT("d3_el0"), TEXT("d3_el1") }) if (FVector2D::Distance(Figures[E]->Pos, Player->Pos) < 9.f) Shake = FMath::Max(Shake, 0.16f);
		return FVector2D::Distance(Kr->Pos, Player->Pos) < 2.4f;
	});
	if (Marker) Marker->SetActorHiddenInGame(true); Nav.Reset();
	co_await Until([&] { return Line.Done(); });
	bControl = false; Player->Speed = 0.f; CamDist = 0.f;
	Kr->WalkTo.Reset(); Kr->Speed = 0.f;
	auto Behind = [&](float Gap)
	{
		Player->Place(Kr->Pos.X + .06f, Kr->Pos.Y + Gap, PI);
	};
	auto Track = [&]
	{
		const FVector Centre = (Kr->Head() + Player->Head()) * .5;
		const float Close = 1.f - FMath::SmoothStep(.56f, 1.5f, float(Player->Pos.Y - Kr->Pos.Y));
		const FVector Offset = FMath::Lerp(FVector(-3.65, .02, -.9), FVector(-1.94, .17, -2.1), Close);
		Shot(Centre + Offset, Centre - FVector(0, .25f, 0), 31.f);
	};
	Behind(1.5f); Track();
	if (Overlay) Overlay->SetObjective(TEXT(""));
	co_await Choose(Story.Text(TEXT("D03.Down.Heading")), { TEXT("D03.Down.Choice.Spoke"), TEXT("D03.Down.Choice.Held") });
	// Sample both walkers and the tracking camera together, not on separate actor ticks.
	const double StartZ = Kr->Pos.Y;
	const float StartTime = Time;
	auto Follow = [&](float Gap, float At)
	{
		const double EndZ = D3Car[1] + 6.5;
		Kr->Pos.Y = FMath::Max(EndZ, StartZ - (At - StartTime) * .75);
		Kr->Speed = Player->Speed = Kr->Pos.Y > EndZ ? .75f : 0.f;
		Kr->YawRad = PI;
		Kr->Apply();
		Behind(Gap);
		Track();
	};
	const bool bSpokeFirst = ChoiceIndex == 0;
	const FString Picked = bSpokeFirst ? TEXT("spoke_first") : TEXT("held_him_first");
	const float StopAt = bSpokeFirst ? .78f : 1.58f;
	auto Hold = [&](float Secs) -> FKuruUntil
	{
		const float T0 = Time;
		Player->ShoulderPartner = Kr;
		Player->AddTickPrerequisiteActor(Kr);
		return Until([&, T0, Secs] {
			const float Elapsed = Time - T0;
			const float Progress = FMath::SmoothStep(0.f, .78f, Elapsed);
			Follow(FMath::Lerp(1.5f, .56f, Progress), FMath::Min(Time, T0 + StopAt));
			Player->Reach = FMath::Clamp((Elapsed - .26f) / .56f, 0.f, 1.f);
			if (Elapsed >= StopAt)
			{
				Player->SetPose("restrain");
				Player->Speed = Kr->Speed = 0.f;
			}
			else Player->Speed += 1.88f * FMath::Sin(PI * FMath::Min(1.f, Elapsed / .78f));
			return Elapsed >= Secs;
		});
	};
	if (bSpokeFirst)
	{
		Player->SetPose("point"); FKuruTask Sp = Say(TEXT("D03.Down.Arjuna.Spoke"), Player); Sp.Start();
		co_await Until([&] { Follow(1.5f, Time); return Sp.Done(); });
		co_await Hold(1.8f); co_await Say(TEXT("D03.Down.Krishna.Spoke"), Kr);
	}
	else { Shake = 0.25f; co_await Hold(3.4f); co_await Say(TEXT("D03.Down.Arjuna.Held"), Player); }
	if (bAuto && Player->Body && Kr->Body)
	{
		auto Distance = [&](FName Hand, FName Knuckle, FName Shoulder)
		{
			const FVector Palm = FMath::Lerp(Player->Body->GetSocketLocation(Hand), Player->Body->GetSocketLocation(Knuckle), .78);
			return FVector::Distance(Palm, Kr->Body->GetSocketLocation(Shoulder));
		};
		UE_LOG(LogKuru, Display, TEXT("KURU shoulder contact: %.2f %.2f cm"),
			Distance("hand_l", "middle_01_l", "upperarm_l"), Distance("hand_r", "middle_01_r", "upperarm_r"));
	}
	Discus->SetVisibility(false, true);
	const float Release = Time;
	const float Facing = FMath::Atan2(.5f, 1.5f);
	co_await Until([&] {
		const float T = Time - Release;
		Player->Reach = 1.f - FMath::SmoothStep(0.f, .48f, T);
		if (T >= .24f) { Kr->SetPose("stand"); Player->SetPose("retreat"); }
		const float Step = FMath::SmoothStep(.32f, 1.58f, T);
		Kr->YawRad = FMath::Lerp(PI, Facing, FMath::SmoothStep(.5f, 1.72f, T));
		Kr->Apply();
		Player->Speed = 1.28f * FMath::Sin(PI * FMath::Clamp((T - .32f) / 1.26f, 0.f, 1.f));
		Player->Place(Kr->Pos.X + .06f + .44f * Step, Kr->Pos.Y + .56f + .94f * Step, PI + Facing * Step);
		Track();
		return T >= 1.72f;
	});
	Player->Speed = 0.f;
	Player->SetPose("stand");
	Player->RemoveTickPrerequisiteActor(Kr);
	Player->ShoulderPartner.Reset();
	Talk(Player, TEXT("arjuna"), Kr);
	const float Gaze = FMath::RadiansToDegrees(FMath::Atan2(Player->Eye().Y - Kr->Eye().Y, 1.58));
	Kr->HeadOffset.X = -Gaze;
	Player->HeadOffset.X = Gaze;
	for (const TCHAR* K : { TEXT("D03.Down.Krishna.Stop"), TEXT("D03.Down.Krishna.Promise"), TEXT("D03.Down.Arjuna.Promise"), TEXT("D03.Down.Krishna.Back") }) co_await Say(K);
	Player->HeadOffset.X = Kr->HeadOffset.X = 0.f;
	Talk();
	bCine = false; bControl = true;
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D03Return()
{
	Dusk(0.f); D03Stage(); AKuruFigure* Car = Figures[TEXT("chariot")]; AKuruFigure* Bh = Figures[TEXT("d3_bhishma")]; AKuruFigure* Kr = Figures[TEXT("krishna")]; Bh->SetPose("glove");
	if (bRiding || !bKrAfoot) { PlaceCar(D3Stand[0], D3Stand[1], PI); bRiding = false; Player->Dy = 0.f; Player->SetPose("stand"); Player->Place(1.1f, -30, 0); bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(0.6f, -31.5f, 0); Kr->SetPose("stand"); CamYaw = 0.f; }
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	Discus->SetVisibility(false, true); bControl = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D03.Return.Obj")));
	// he walks only while you are level with him
	const float Y = Car->YawRad; const FVector2D Wheel(Car->Pos.X + FMath::Cos(Y) * 1.7f - FMath::Sin(Y) * 1.5f, Car->Pos.Y - FMath::Sin(Y) * 1.7f - FMath::Cos(Y) * 1.5f), Goal(Car->Pos.X + 1.4f, Car->Pos.Y + 3.4f);
	Nav = Wheel; if (Marker) { Marker->SetActorLocation(ToUE(Wheel.X, Ground(Wheel.X, Wheel.Y) + 0.3f, Wheel.Y)); Marker->SetActorHiddenInGame(false); }
	co_await Until([&]
	{
		const float Left = FVector2D::Distance(Goal, Kr->Pos); const bool bNear = FVector2D::Distance(Player->Pos, Kr->Pos) < 4.2f || FVector2D::Distance(Goal, Player->Pos) < Left + 1;
		if (Left < 0.6f || !bNear) { Kr->WalkTo.Reset(); Kr->Speed = 0.f; } else { Kr->WalkTo = Goal; Kr->WalkSpeed = 1.5f; }
		// the unattended run waits for him instead of walking on ahead
		if (bAuto) Nav = Left < 0.6f ? Wheel : Kr->Pos + FVector2D(0.9f, 0.6f);
		const bool bAt = Left < 0.6f && FVector2D::Distance(Player->Pos, Wheel) < 2.2f;
		if (Overlay) Overlay->SetPrompt(bAt ? TEXT("E · ") + Story.Text(TEXT("D02.Open.Board")) : TEXT(""));
		return bAt && bInteract;
	});
	if (Overlay) Overlay->SetPrompt(TEXT("")); if (Marker) Marker->SetActorHiddenInGame(true); Nav.Reset();
	if (AKuruFigure* Reins = Figures.FindRef(TEXT("tied_reins"))) Reins->SetActorHiddenInGame(true);
	bKrAfoot = false; Mount(); co_await Wait(0.8f);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D03.Return.Obj.Call")));
	co_await Say(TEXT("D03.Return.Krishna.01"));
	co_await Choose(TEXT(""), { TEXT("D03.Action.Around") });
	// the line he breaks: three ranks of Bhishma's foot standing across the way round
	for (int32 i = 0; i < 27; ++i)
	{
		const FString Id = FString::Printf(TEXT("d3_rank%d"), i); if (Figures.Contains(Id)) continue;
		const float X = -21.f + (i % 9) * 2.1f + (i / 9) * 0.7f, Z = -40.f - (i / 9) * 2.6f;
		AKuruFigure* H = Spawn(Id, TEXT("soldier"), X, Z, 0); H->Face(X - 6, Z + 20); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear");
	}
	CarPath = { FVector2D(-16, -12), FVector2D(-26, -20), FVector2D(-25, -29) }; CarMax = 10.f;
	co_await Say(TEXT("D03.Return.Krishna.02")); co_await Until([this] { return CarPath.Num() == 0; });
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D03.Return.Obj.Loose")));
	CamYaw = FMath::Atan2(D3Car[0] - Car->Pos.X, D3Car[1] - Car->Pos.Y); CamPitch = 0.08f; Dusk(0.6f);
	int32 Beat = 0;
	OnWindow = [&, this](const FString& Cue)
	{
		if (Cue != TEXT("loosed")) return;
		for (int32 j = 0; j < 2; ++j)
		{
			const FString Id = FString::Printf(TEXT("d3_kuru%d"), Beat * 2 + j); if (!Figures.Contains(Id)) continue; AKuruFigure* M = Figures[Id];
			if (j == 0) Loose(Player->Head() - FVector(0, 0.3f, 0), M->Head() - FVector(0, 0.4f, 0));
			M->SetPose("stand"); M->WalkTo = M->Pos + FVector2D(M->Pos.X < 0 ? -10 : 10, -60); M->WalkSpeed = 4.f;
		}
		// each shaft takes a file out of the standing ranks: the nearest man goes down, the rest turn and go
		for (int32 j = 0; j < 7; ++j)
		{
			const FString Id = FString::Printf(TEXT("d3_rank%d"), (Beat * 7 + j) % 27); if (!Figures.Contains(Id)) continue; AKuruFigure* M = Figures[Id];
			if (j == 0) { Loose(Player->Head() - FVector(0, 0.3f, 0), M->Head() - FVector(0, 0.4f, 0)); M->WalkTo.Reset(); M->SetPose("lie"); continue; }
			if (M->WalkTo.IsSet()) continue;
			M->SetPose("stand"); M->WalkTo = M->Pos + FVector2D(-6.f + j * 2.f, -70); M->WalkSpeed = 3.6f + j * 0.15f;
		}
		if (Beat == 2) for (const TCHAR* E : { TEXT("d3_el0"), TEXT("d3_el1") }) { AKuruFigure* El = Figures[E]; El->WalkTo = FVector2D(El->Pos.X * 1.6f, -130); El->WalkSpeed = 3.6f; }
		++Beat;
	};
	co_await Exchange({ TEXT("draw"), TEXT("draw"), TEXT("draw"), TEXT("draw") }, { 1200.f, 1000.f, 900.f, 800.f }, nullptr);
	for (int32 i = 0; i < 8; ++i) { AKuruFigure* M = Figures[FString::Printf(TEXT("d3_kuru%d"), i)]; if (!M->WalkTo.IsSet()) { M->SetPose("stand"); M->WalkTo = M->Pos + FVector2D(M->Pos.X < 0 ? -10 : 10, -60); M->WalkSpeed = 3.4f; } }
	for (const TCHAR* K : { TEXT("D03.Return.Krishna.03"), TEXT("D03.Return.Arjuna.01"), TEXT("D03.Return.Krishna.04") }) co_await Say(K);
	co_await FadeTo(1.f, 1.2f);
	const int32 R = Story.Complete(TEXT("fought"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete fought -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D03Close()
{
	ResetStage(); ClearDayProps(); Dusk(1.f); PlaceCar(3, 196, 0);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D03.Close.Obj")));
	co_await IlaTalk(4, 278);
	co_await Say(TEXT("D03.Close.Ila.01")); co_await Say(TEXT("D03.Close.Ila.02"));
	co_await Choose(TEXT(""), { TEXT("D03.Close.Choice.Both"), TEXT("D03.Close.Choice.Own"), TEXT("D03.Close.Choice.Silent") });
	const FString Picked = ChoiceIndex == 0 ? TEXT("told_both") : ChoiceIndex == 1 ? TEXT("told_own") : TEXT("silent");
	co_await Say(ChoiceIndex == 0 ? TEXT("D03.Close.Ila.Both") : ChoiceIndex == 1 ? TEXT("D03.Close.Ila.Own") : TEXT("D03.Close.Ila.Silent")); co_await Say(TEXT("D03.Close.Ila.03"));
	co_await FadeTo(1.f, 1.4f); bCine = false;
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s, finished %d"), *Picked, R, *Story.Beat(), Story.Finished() ? 1 : 0);
}

FKuruTask AKuruGameMode::Vastness()
{
	StageTalk(true); if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	if (Overlay) Overlay->SetObjective(TEXT(""));
	AKuruFigure* Car = Figures[TEXT("chariot")]; const FVector C(Car->Pos.X, Ground(Car->Pos.X, Car->Pos.Y), Car->Pos.Y);
	Shot(C + FVector(-5.5f, 0.9f, 8.5f), C + FVector(0, 4.2f, -6), 46.f);
	auto Light = [this](float K) { if (SunLight) SunLight->SetIntensity(SunBase * K); if (SkyFill) SkyFill->SetIntensity(SkyBase * FMath::Lerp(0.12f, 1.f, K)); };
	float T0 = Time;
	co_await Until([&] { const float U = FMath::Min(1.f, (Time - T0) / 5.f); Light(FMath::Lerp(1.f, 0.03f, U * U * (3 - 2 * U))); return Time - T0 > 6.5f; });
	T0 = Time;
	co_await Until([&] { const float U = FMath::Min(1.f, (Time - T0) / 4.f); Light(FMath::Lerp(0.03f, 1.f, U * U * (3 - 2 * U))); return Time - T0 > 4.f; });
	Light(1.f);
	// his face, from over the horses, not his back
	{ const FVector H = Player->Head(); const float Yw = Car->YawRad + 0.95f; Shot(FVector(H.X + FMath::Sin(Yw) * 2.8f, H.Y + 0.3f, H.Z + FMath::Cos(Yw) * 2.8f), H - FVector(0, 0.08f, 0), 30.f); }
	co_await Say(TEXT("D01.Vastness.Arjuna.01"));
	KrPose = "reins"; KrYawOff = 0.f; bCine = false;
	const int32 R = Story.Complete(TEXT("held"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete held -> result %d, next beat %s"), R, *Story.Beat());
}

// ---- Day 4, "Another Sky": played as Bhima, closed as Arjuna. Ported from Web/src/day04.js.
static const float D4Cook[2] = { 20, 240 }, D4Rise[2] = { 78, 52 }, D4Vasu[2] = { 70, 66 }, D4Mitra[2] = { 92, 60 }, D4Foe[2] = { 80, 14 };

AKuruFigure* AKuruGameMode::D04Bhima(float X, float Z, bool bPlace)
{
	const bool bNew = !Figures.Contains(TEXT("bhima"));
	AKuruFigure* B = bNew ? Spawn(TEXT("bhima"), TEXT("bhima"), X, Z, 0) : Figures[TEXT("bhima")].Get();
	if (bNew) { B->Give(1.5f, 0.045f, FLinearColor(0.25f, 0.2f, 0.12f)); B->Give(0.36f, 0.13f, FLinearColor(0.16f, 0.13f, 0.1f), 0.86f); }
	if (bNew || bPlace) B->Place(X, Z, PI);
	// Arjuna waits at his car while the day is his brother's
	if (AKuruFigure* A = Figures[TEXT("arjuna")]) { A->Dy = 0.f; A->SetPose("stand"); A->Place(1.5f, 199, 0); }
	Player = B; bRiding = false; bMace = true; B->SetPose("stand"); CamDist = 5.2f;
	return B;
}

AKuruFigure* AKuruGameMode::D04Ghat(float X, float Z, float K)
{
	AKuruFigure* G = Figures.Contains(TEXT("ghatotkacha")) ? Figures[TEXT("ghatotkacha")].Get() : Spawn(TEXT("ghatotkacha"), TEXT("ghatotkacha"), X, Z, 0, 1.22f);
	G->WalkTo.Reset(); G->Speed = 0.f; G->Place(X, Z, 0); G->SetActorScale3D(FVector(1.22f * K)); G->Height = 1.7f * 1.22f * K; G->SetActorHiddenInGame(false); G->SetPose("stand");
	return G;
}

// the rise: the drummer, the lamp on its pole, Bhima's men on both shoulders, and the elephants below
void AKuruGameMode::D04Stage()
{
	if (Figures.Contains(TEXT("vasu"))) return;
	AKuruFigure* Va = CastAs(TEXT("vasu"), TEXT("vasu"), D4Vasu[0], D4Vasu[1], 0); Va->Face(D4Foe[0], D4Foe[1]); Va->SetPose("work");
	AKuruFigure* Mi = Spawn(TEXT("mitra"), TEXT("man"), D4Mitra[0], D4Mitra[1], 0, 0.97f); Mi->Face(D4Foe[0], D4Foe[1]); Mi->Give(4.2f, 0.03f, FLinearColor(0.29f, 0.19f, 0.12f)); Mi->SetPose("spear");
	if (!bD4Props)
	{
		bD4Props = true;
		const float Gv = Ground(D4Vasu[0], D4Vasu[1]);
		Prop(TEXT("Cylinder"), FVector(D4Vasu[0], Gv + 0.31f, D4Vasu[1] - 0.75f), FVector(0.64f, 0.64f, 0.62f), FLinearColor(0.16f, 0.07f, 0.03f));
		Prop(TEXT("Cylinder"), FVector(D4Vasu[0], Gv + 0.63f, D4Vasu[1] - 0.75f), FVector(0.62f, 0.62f, 0.02f), FLinearColor(0.75f, 0.64f, 0.42f));
	}
	// the signal lamp rides the head of Mitra's pole
	{
		UStaticMeshComponent* L = NewObject<UStaticMeshComponent>(Mi);
		L->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
		L->SetupAttachment(Mi->Body, TEXT("hand_r")); L->RegisterComponent(); L->SetRelativeScale3D(FVector(0.34f, 0.34f, 0.5f)); L->SetRelativeLocation(FVector(0, 0, 4.2f * 18.f + 205.f));
		if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Flat.M_Flat")), L)) { Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(120.f, 55.f, 9.f)); L->SetMaterial(0, Mat); }
		UPointLightComponent* Pl = NewObject<UPointLightComponent>(Mi); Pl->SetupAttachment(L); Pl->RegisterComponent(); Pl->SetIntensity(40000.f); Pl->SetLightColor(FLinearColor(1.f, 0.62f, 0.25f)); Pl->SetAttenuationRadius(3000.f); Pl->SetCastShadows(false);
	}
	for (int32 i = 0; i < 7; ++i) { const float X = D4Rise[0] - 9 + i * 3, Z = D4Rise[1] + 5 + (i % 2) * 1.7f; AKuruFigure* H = Spawn(FString::Printf(TEXT("d4_own%d"), i), TEXT("soldier"), X, Z, 0); H->Face(D4Foe[0], D4Foe[1]); H->Give(2.3f, 0.02f, FLinearColor(0.2f, 0.12f, 0.06f)); H->SetPose("spear"); }
	for (int32 Sd = -1; Sd <= 1; Sd += 2) for (int32 j = 0; j < 9; ++j)
	{
		const float X = D4Rise[0] + Sd * (11 + (j % 3) * 1.8f), Z = D4Rise[1] - 6 + (j / 3) * 1.7f + (j % 3) * 0.5f;
		AKuruFigure* H = Spawn(FString::Printf(TEXT("d4_wing%d_%d"), Sd > 0, j), j % 4 == 3 ? TEXT("man") : TEXT("soldier"), X, Z, 0); H->Face(D4Foe[0], D4Foe[1]); H->Give(2.3f, 0.02f, FLinearColor(0.2f, 0.12f, 0.06f)); H->SetPose("spear");
	}
	Flags.Add(TEXT("d4_own"), Standard(D4Rise[0] - 13, D4Rise[1] + 3, false, 6.f, 2.2f));
	static const float El[3][2] = { { 66, 10 }, { 80, 4 }, { 94, 12 } };
	for (int32 i = 0; i < 3; ++i) { AKuruFigure* E = Elephant(FString::Printf(TEXT("d4_el%d"), i), El[i][0], El[i][1], FMath::Atan2(D4Rise[0] - El[i][0], D4Rise[1] + 40 - El[i][1]), i == 1 ? 1.1f : 1.f, TEXT("soldier")); E->Side = i == 0 ? -1.f : 1.f; }
	for (int32 i = 0; i < 16; ++i) { const float X = D4Foe[0] - 15 + (i % 8) * 4.2f + (i / 8) * 1.3f, Z = D4Foe[1] - 8 - (i % 2) * 2 - (i / 8) * 4.5f; AKuruFigure* H = Spawn(FString::Printf(TEXT("d4_foe%d"), i), TEXT("soldier"), X, Z, 0); H->Face(D4Rise[0], D4Rise[1]); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); }
}

FKuruTask AKuruGameMode::D04Open()
{
	ResetStage(); Dusk(0.3f); PlaceCar(3, 196, PI);
	if (Figures.Contains(TEXT("ila"))) Figures[TEXT("ila")]->SetPose("work");
	AKuruFigure* B = D04Bhima(D4Cook[0] + 9, D4Cook[1] + 7, true); CamYaw = FMath::Atan2(D4Cook[0] - B->Pos.X, D4Cook[1] - B->Pos.Y); CamPitch = 0.12f;
	if (!bD4Pot) { bD4Pot = true; const float G = Ground(D4Cook[0], D4Cook[1]); const float X = D4Cook[0], Z = D4Cook[1];
		// a clay pot on three hearth stones over a low fire, on a patch of ash
		Prop(TEXT("Cylinder"), FVector(X, G + 0.015f, Z), FVector(1.1f, 1.1f, 0.03f), FLinearColor(0.07f, 0.06f, 0.055f));
		for (int32 i = 0; i < 3; ++i) { const float A = i * 2.094f + 0.4f; Prop(TEXT("Sphere"), FVector(X + FMath::Sin(A) * 0.3f, G + 0.1f, Z + FMath::Cos(A) * 0.3f), FVector(0.24f, 0.2f, 0.22f), FLinearColor(0.16f, 0.14f, 0.12f), i * 40.f); }
		for (int32 i = 0; i < 5; ++i) { const float A = i * 1.257f; Prop(TEXT("Sphere"), FVector(X + FMath::Sin(A) * 0.12f, G + 0.13f + 0.03f * (i % 2), Z + FMath::Cos(A) * 0.12f), FVector(0.09f, 0.09f, 0.2f + 0.06f * (i % 3)), FLinearColor(14.f, 4.2f - i * 0.5f, 0.35f)); }
		for (int32 i = 0; i < 4; ++i) { const float A = i * 1.571f + 0.7f; Prop(TEXT("Cylinder"), FVector(X + FMath::Sin(A) * 0.42f, G + 0.05f, Z + FMath::Cos(A) * 0.42f), FVector(0.6f, 0.08f, 0.07f), FLinearColor(0.09f, 0.05f, 0.03f), 90.f - A * 57.3f); }
		Prop(TEXT("Sphere"), FVector(X, G + 0.42f, Z), FVector(0.56f, 0.56f, 0.44f), FLinearColor(0.33f, 0.15f, 0.08f));
		Prop(TEXT("Cylinder"), FVector(X, G + 0.62f, Z), FVector(0.4f, 0.4f, 0.07f), FLinearColor(0.38f, 0.18f, 0.1f));
		Prop(TEXT("Cylinder"), FVector(X, G + 0.64f, Z), FVector(0.33f, 0.33f, 0.05f), FLinearColor(0.5f, 0.42f, 0.25f));
		Prop(TEXT("Cylinder"), FVector(D4Cook[0] + 1.75f, G + 0.2f, D4Cook[1] + 1.2f), FVector(0.62f, 0.62f, 0.4f), FLinearColor(0.12f, 0.07f, 0.04f)); Prop(TEXT("Cylinder"), FVector(D4Cook[0] - 2.05f, G + 0.25f, D4Cook[1] - 0.82f), FVector(0.7f, 0.7f, 0.5f), FLinearColor(0.12f, 0.07f, 0.04f)); }
	co_await FadeTo(0.f, 1.4f); bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D04.Open.Obj")));
	co_await Reach(D4Cook[0] + 1.1f, D4Cook[1] + 0.8f, Story.Text(TEXT("Action.Stir")), 1.8f);
	bControl = false; B->Speed = 0.f; B->Place(D4Cook[0] + 1.3f, D4Cook[1] + 0.9f, 0); B->Face(D4Cook[0], D4Cook[1]); B->SetPose("work");
	AKuruFigure* Gh = D04Ghat(D4Cook[0] - 9, D4Cook[1] - 6, 1.f); Gh->WalkTo = FVector2D(D4Cook[0] - 1.5f, D4Cook[1] - 0.6f); Gh->WalkSpeed = 2.2f;
	{ const float G = Ground(D4Cook[0], D4Cook[1]); Shot(FVector(D4Cook[0] + 4.6f, G + 1.7f, D4Cook[1] + 4.4f), FVector(D4Cook[0] - 1.2f, G + 1.5f, D4Cook[1] - 1.f), 40.f); }
	co_await Until([Gh] { return !Gh->WalkTo.IsSet(); });
	Gh->Face(B->Pos.X, B->Pos.Y); B->SetPose("stand"); B->Face(Gh->Pos.X, Gh->Pos.Y);
	TwoShot(B, Gh, 4.4f, FVector2D(-0.6f, -0.8f)); CineFov = 36.f;
	for (const TCHAR* K : { TEXT("D04.Open.Ghat.01"), TEXT("D04.Open.Bhima.01"), TEXT("D04.Open.Ghat.02") }) co_await Say(K);
	co_await Choose(TEXT(""), { TEXT("D04.Open.Choice.Eat"), TEXT("D04.Open.Choice.Send") });
	const FString Picked = ChoiceIndex == 0 ? TEXT("ate_with_him") : TEXT("sent_him_on");
	if (ChoiceIndex == 0) { Gh->SetPose("sit"); B->SetPose("sit"); Gh->Dy = -0.42f * 1.22f; B->Dy = -0.42f; B->Place(D4Cook[0] + 1.75f, D4Cook[1] + 1.2f, B->YawRad); Gh->Place(D4Cook[0] - 2.05f, D4Cook[1] - 0.82f, Gh->YawRad); TwoShot(B, Gh, 4.0f, FVector2D(-0.6f, -0.8f)); CineFov = 36.f; for (const TCHAR* K : { TEXT("D04.Open.Bhima.02"), TEXT("D04.Open.Ghat.03"), TEXT("D04.Open.Bhima.03") }) co_await Say(K); Gh->Dy = B->Dy = 0.f; Gh->SetPose("stand"); B->SetPose("stand"); }
	co_await Say(TEXT("D04.Open.Ghat.04")); co_await Say(TEXT("D04.Open.Bhima.04"));
	Gh->WalkTo = FVector2D(D4Cook[0] - 30, D4Cook[1] - 20); Gh->WalkSpeed = 2.4f;
	co_await FadeTo(1.f, 1.2f); bCine = false;
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D04Rise()
{
	Dusk(0.f); D04Stage(); AKuruFigure* B = D04Bhima(D4Rise[0], D4Rise[1] + 9, true); B->Face(D4Foe[0], D4Foe[1]); CamYaw = PI; CamPitch = 0.14f;
	if (Figures.Contains(TEXT("ghatotkacha"))) Figures[TEXT("ghatotkacha")]->SetActorHiddenInGame(true);
	AKuruFigure* Els[3] = { Figures[TEXT("d4_el0")], Figures[TEXT("d4_el1")], Figures[TEXT("d4_el2")] };
	AKuruFigure* Drummer = Figures[TEXT("vasu")];
	Drummer->SetPose("stand");
	Drummer->Face(B->Pos.X, B->Pos.Y);
	FrontShot(Drummer, 1.9f, -.82f, 27.f);
	co_await FadeTo(0.f, 1.2f);
	co_await Say(TEXT("D04.Rise.Vasu.01"), Drummer);
	Drummer->Face(D4Foe[0], D4Foe[1]);
	Drummer->SetPose("work");
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D04.Rise.Obj")));
	{ const float G = Ground(D4Rise[0], D4Rise[1]); Shot(FVector(D4Rise[0] + 6.5f, G + 2.4f, D4Rise[1] + 15.f), FVector(D4Vasu[0] + 6, G + 1.3f, D4Vasu[1] - 4), 40.f); }
	for (const TCHAR* K : { TEXT("D04.Rise.Mitra.01"), TEXT("D04.Rise.Bhima.01") }) co_await Say(K);
	bCine = false; bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D04.Rise.Obj.Go")));
	// they come up the slope at him and stop a mace's reach short
	for (int32 i = 0; i < 3; ++i) { Els[i]->WalkTo = FVector2D(D4Rise[0] - 7 + i * 7, D4Rise[1] - 9.5f - (i == 1 ? 0.f : 1.5f)); Els[i]->WalkSpeed = 2.4f; }
	for (int32 i = 0; i < 16; ++i) { AKuruFigure* F = Figures[FString::Printf(TEXT("d4_foe%d"), i)]; F->WalkTo = F->Pos + FVector2D(0, 20); F->WalkSpeed = 1.6f; }
	co_await Reach(D4Rise[0], D4Rise[1] - 4, TEXT(""), 3.f);
	if (Marker) Marker->SetActorHiddenInGame(true); Nav.Reset();
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D04.Rise.Obj")));
	FrontShot(B, 3.4f, 1.3f, 36.f); co_await Say(TEXT("D04.Rise.Bhima.02")); bCine = false;
	co_await Until([&] { return !Els[1]->WalkTo.IsSet(); });
	int32 Act = 0;
	auto Meet = [&, this](int32 i)
	{
		AKuruFigure* E = Els[FMath::Min(i, 2)]; const FVector2D Dn = FVector2D(FMath::Sin(E->YawRad), FMath::Cos(E->YawRad));
		// he goes to stand under its head
		B->Place(E->Pos.X + Dn.X * 3.4f + Dn.Y * 0.8f, E->Pos.Y + Dn.Y * 3.4f - Dn.X * 0.8f, 0); B->Face(E->Pos.X, E->Pos.Y);
		CamYaw = FMath::Atan2(E->Pos.X - B->Pos.X, E->Pos.Y - B->Pos.Y) + 0.5f; CamPitch = 0.02f; CamDist = 4.6f;
	};
	Meet(0); Els[0]->Rear = 1.f;
	OnWindow = [&, this](const FString& Cue)
	{
		AKuruFigure* E = Els[FMath::Min(Act, 2)];
		if (Cue == TEXT("tusk")) { E->Rear = 0.f; Shake = 0.5f; }
		else if (Cue == TEXT("trunk")) { E->Swing = 1.f; }
		else if (Cue == TEXT("open")) { E->Swing = 0.f; E->Rear = 0.f; }
		else if (Cue == TEXT("loosed"))
		{
			Shake = 0.4f; E->Swing = 0.f; E->Rear = 0.f;
			if (Act == 1) { E->WalkTo.Reset(); E->bFall = true; if (E->Rider) E->Rider->SetActorHiddenInGame(true); }
			else { E->WalkTo = FVector2D(E->Pos.X + (Act == 0 ? -30 : 30), E->Pos.Y - 50); E->WalkSpeed = 3.2f; }
			++Act; if (Act < 3) { Meet(Act); Els[Act]->Rear = 1.f; }
		}
	};
	co_await Exchange({ TEXT("tusk"), TEXT("open"), TEXT("trunk"), TEXT("open"), TEXT("tusk"), TEXT("open") }, { 1400.f, 1100.f, 1100.f, 950.f, 900.f, 850.f }, nullptr);
	const bool bClean = ExStaggers == 0; CamDist = 5.2f;
	// a missed blow still ends the press: whatever stands goes back down the slope
	for (int32 i = 0; i < 3; ++i) if (!Els[i]->bFall && !Els[i]->WalkTo.IsSet()) { Els[i]->Rear = 0.f; Els[i]->WalkTo = FVector2D(Els[i]->Pos.X + (i == 0 ? -30 : 30), Els[i]->Pos.Y - 50); Els[i]->WalkSpeed = 3.f; }
	B->SetPose("stand");
	co_await Say(bClean ? TEXT("D04.Rise.Bhima.Clean") : TEXT("D04.Rise.Bhima.Rough"));
	Dusk(1.f);
	co_await Say(TEXT("D04.Rise.Bhima.03")); co_await Wait(0.6f);
	const FString Picked = bClean ? TEXT("held_clean") : TEXT("held_rough");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D04Sky()
{
	const bool bFresh = !Figures.Contains(TEXT("vasu"));
	D04Stage(); AKuruFigure* B = D04Bhima(D4Rise[0], D4Rise[1] - 4, bFresh); Dusk(1.f);
	if (bFresh) { for (int32 i = 0; i < 16; ++i) { AKuruFigure* F = Figures[FString::Printf(TEXT("d4_foe%d"), i)]; F->Place(F->Pos.X, F->Pos.Y + 20, F->YawRad); } AKuruFigure* E = Figures[TEXT("d4_el1")]; E->Place(D4Rise[0], D4Rise[1] - 9.5f, E->YawRad); E->bFall = true; if (E->Rider) E->Rider->SetActorHiddenInGame(true); }
	if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	bControl = false; B->Speed = 0.f;
	// he comes when he is thought of: first a son at his father's shoulder, then the sky is his
	AKuruFigure* Gh = D04Ghat(B->Pos.X - 1.6f, B->Pos.Y - 1.2f, 1.f); Gh->Face(B->Pos.X, B->Pos.Y); B->Face(Gh->Pos.X, Gh->Pos.Y);
	TwoShot(B, Gh, 6.0f, FVector2D(0.5f, 0.85f)); CineFov = 36.f;
	co_await Say(TEXT("D04.Sky.Ghat.01"));
	// the other sky: a green-violet dark with the lamp the only warm thing in it
	if (SunLight) { SunLight->SetLightColor(FLinearColor(0.42f, 0.5f, 0.95f)); SunBase = 2.4f; SunLight->SetIntensity(SunBase); }
	if (SkyFill) { SkyBase = 0.35f; SkyFill->SetIntensity(SkyBase); SkyFill->SetLightColor(FLinearColor(0.45f, 0.8f, 0.7f)); }
	Gh->WalkTo = FVector2D(D4Foe[0], D4Foe[1] + 26); Gh->WalkSpeed = 3.f;
	float T = 0.f, Bar = 0.f; int32 Hit = 0;
	USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum"));
	TSharedRef<bool> Track = MakeShared<bool>(true);
	OnTick = [this, Gh, T, Bar, Hit, Drum, Track](float Dt) mutable
	{
		T += Dt;
		// the view stays on him as he grows, so his whole height is seen against the sky
		if (*Track) CineLook = FVector(Gh->Pos.X, Ground(Gh->Pos.X, Gh->Pos.Y) + Gh->Height * 0.6f, Gh->Pos.Y);
		// Vasu's count, three and one: louder the nearer Bhima is, and panned to the side it comes from
		static const float Beats[4] = { 0.f, 0.42f, 0.84f, 1.7f };
		Bar += Dt; if (Bar > 2.9f) { Bar = 0.f; Hit = 0; }
		if (Drum && Player && Hit < 4 && Bar >= Beats[Hit])
		{
			++Hit; const float D = FVector2D::Distance(Player->Pos, FVector2D(D4Vasu[0], D4Vasu[1]));
			{ const FVector2D At(D4Vasu[0], D4Vasu[1]); Sfx(Drum, FMath::Clamp(1.6f / (1.f + D * 0.09f), 0.12f, 1.4f), Hit == 4 ? 0.82f : 1.f, &At); }
			if (auto* V = Figures.Find(TEXT("vasu"))) (*V)->SetPose(Hit % 2 ? "strike" : "windup");
		} const float K = FMath::Min(1.f, T / 6.f), S = 1.f + 2.6f * K * K;
		Gh->SetActorScale3D(FVector(1.22f * S)); Gh->Height = 1.7f * 1.22f * S;
		FovWarp = FMath::Sin(T * 0.55f) * 12.f * K; MoveScale = 0.72f + 0.2f * FMath::Sin(T * 0.55f);
		if (bControl) CamDist = 5.2f + FMath::Sin(T * 0.4f + 1.f) * 2.2f * K;
		if (T > 6.f && !Gh->WalkTo.IsSet()) Gh->SetPose(FMath::Sin(T * 1.3f) > 0 ? "strike" : "windup");
	};
	{ const float G = Ground(B->Pos.X, B->Pos.Y); Shot(FVector(B->Pos.X + 5.f, G + 0.5f, B->Pos.Y + 10), FVector(Gh->Pos.X, G + 1.4f, Gh->Pos.Y), 50.f); }
	for (const TCHAR* E : { TEXT("d4_el0"), TEXT("d4_el2") }) { AKuruFigure* El = Figures[E]; El->Rear = 0.f; El->WalkTo = FVector2D(El->Pos.X * 1.2f, -90); El->WalkSpeed = 3.4f; }
	co_await Say(TEXT("D04.Sky.Bhima.01")); co_await Say(TEXT("D04.Sky.Ghat.02"));
	*Track = false; bCine = false; bControl = true;
	// no marker on the ground: the drum, then the lamp
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D04.Sky.Obj")));
	B->Place(D4Rise[0] + 14, D4Rise[1] - 16, 0.6f); CamYaw = 0.6f; CamPitch = 0.12f;
	co_await Say(TEXT("D04.Sky.Bhima.02"));
	AKuruFigure* Va = Figures[TEXT("vasu")]; AKuruFigure* Mi = Figures[TEXT("mitra")];
	Nav = FVector2D(D4Vasu[0], D4Vasu[1] + 1.4f);
	co_await Until([&] { return FVector2D::Distance(B->Pos, FVector2D(D4Vasu[0], D4Vasu[1] + 1.4f)) < 2.4f; });
	Nav.Reset(); bControl = false; B->Speed = 0.f; Va->SetPose("stand"); Va->Face(B->Pos.X, B->Pos.Y); B->Face(Va->Pos.X, Va->Pos.Y);
	TwoShot(B, Va, 3.4f, FVector2D(0.7f, 0.5f));
	co_await Say(TEXT("D04.Sky.Vasu.01")); co_await Say(TEXT("D04.Sky.Bhima.03"));
	bCine = false; bControl = true; Va->Face(D4Foe[0], D4Foe[1]); Va->SetPose("work");
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D04.Sky.Obj.Lamp")));
	Nav = FVector2D(D4Mitra[0] - 1.2f, D4Mitra[1] + 0.8f); CamYaw = FMath::Atan2(D4Mitra[0] - B->Pos.X, D4Mitra[1] - B->Pos.Y);
	co_await Until([&] { return FVector2D::Distance(B->Pos, FVector2D(D4Mitra[0] - 1.2f, D4Mitra[1] + 0.8f)) < 2.4f; });
	Nav.Reset(); bControl = false; B->Speed = 0.f; Mi->Face(B->Pos.X, B->Pos.Y); B->Face(Mi->Pos.X, Mi->Pos.Y);
	TwoShot(B, Mi, 3.4f, FVector2D(-0.7f, 0.5f));
	co_await Say(TEXT("D04.Sky.Mitra.01")); co_await Say(TEXT("D04.Sky.Bhima.04"));
	for (int32 i = 0; i < 16; ++i) { AKuruFigure* F = Figures[FString::Printf(TEXT("d4_foe%d"), i)]; F->SetPose("stand"); F->WalkTo = FVector2D(F->Pos.X + (F->Pos.X - D4Foe[0]) * 0.6f, -120); F->WalkSpeed = 4.2f; }
	{ const float G = Ground(D4Rise[0], D4Rise[1]); Shot(FVector(D4Rise[0] + 3, G + 1.2f, D4Rise[1] + 10), FVector(D4Foe[0], Ground(D4Foe[0], D4Foe[1]) + 5, D4Foe[1] + 20), 44.f); }
	co_await Say(TEXT("D04.Sky.Ghat.03")); co_await Wait(0.8f);
	co_await FadeTo(1.f, 1.4f); bCine = false; OnTick = nullptr; FovWarp = 0.f; MoveScale = 1.f; CamDist = 5.2f;
	if (SkyFill) SkyFill->SetLightColor(FLinearColor::White);
	const int32 R = Story.Complete(TEXT("found_both"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete found_both -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D04Farewell()
{
	D04Stage(); Dusk(1.f); if (SkyFill) SkyFill->SetLightColor(FLinearColor::White);
	AKuruFigure* B = D04Bhima(D4Mitra[0] - 1.2f, D4Mitra[1] + 0.8f, true);
	for (int32 i = 0; i < 16; ++i) Figures[FString::Printf(TEXT("d4_foe%d"), i)]->SetActorHiddenInGame(true);
	for (const TCHAR* E : { TEXT("d4_el0"), TEXT("d4_el2") }) { AKuruFigure* El = Figures[E]; El->SetActorHiddenInGame(true); if (El->Rider) El->Rider->SetActorHiddenInGame(true); }
	AKuruFigure* Gh = D04Ghat(D4Rise[0] + 4, D4Rise[1] - 10, 1.f); Gh->Face(B->Pos.X, B->Pos.Y);
	CamYaw = FMath::Atan2(Gh->Pos.X - B->Pos.X, Gh->Pos.Y - B->Pos.Y); CamPitch = 0.12f;
	co_await FadeTo(0.f, 1.4f); bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D04.Farewell.Obj")));
	co_await Say(TEXT("D04.Farewell.Bhima.01"));
	co_await Reach(D4Rise[0] + 5.6f, D4Rise[1] - 8.8f, Story.Text(TEXT("Action.Son")), 2.2f);
	bControl = false; B->Speed = 0.f; Gh->Face(B->Pos.X, B->Pos.Y); B->Face(Gh->Pos.X, Gh->Pos.Y);
	TwoShot(B, Gh, 4.6f, FVector2D(-0.3f, -1.f)); CineFov = 36.f;
	for (const TCHAR* K : { TEXT("D04.Farewell.Ghat.01"), TEXT("D04.Farewell.Bhima.02"), TEXT("D04.Farewell.Ghat.02"), TEXT("D04.Farewell.Ghat.03") }) co_await Say(K);
	Gh->WalkTo = Gh->Pos + FVector2D(-3, -5); Gh->WalkSpeed = 1.2f;
	co_await Choose(Story.Text(TEXT("D04.Farewell.Heading")), { TEXT("D04.Farewell.Choice.Called"), TEXT("D04.Farewell.Choice.Laugh") });
	const FString Picked = ChoiceIndex == 0 ? TEXT("called_back") : TEXT("let_him_go_laughing");
	if (ChoiceIndex == 0)
	{
		Gh->WalkTo.Reset(); Gh->Speed = 0.f; Gh->Face(B->Pos.X, B->Pos.Y);
		co_await Say(TEXT("D04.Farewell.Bhima.Called"));
		// father and son hold each other
		B->Place(Gh->Pos.X + 0.4f, Gh->Pos.Y + 0.4f, 0); B->Face(Gh->Pos.X, Gh->Pos.Y); Gh->Face(B->Pos.X, B->Pos.Y); B->SetPose("embrace"); Gh->SetPose("embrace_big");
		{ for (TWeakObjectPtr<UStaticMeshComponent>& C : B->Given) if (C.IsValid()) C->SetVisibility(false); bMace = false; }
		{ const float G = Ground(B->Pos.X, B->Pos.Y); const FVector2D Mid = (B->Pos + Gh->Pos) * 0.5f, Dn = (Gh->Pos - B->Pos).GetSafeNormal(); Shot(FVector(Mid.X - Dn.X * 3.3f + Dn.Y * 2.3f, G + 1.75f, Mid.Y - Dn.Y * 3.3f - Dn.X * 2.3f), FVector(Mid.X, G + 1.7f, Mid.Y), 34.f); }
		co_await Wait(2.2f); co_await Say(TEXT("D04.Farewell.Ghat.Called"));
		B->SetPose("stand"); Gh->SetPose("stand"); B->Place(Gh->Pos.X + 0.9f, Gh->Pos.Y + 0.9f, B->YawRad);
	}
	else { co_await Say(TEXT("D04.Farewell.Bhima.Laugh")); Gh->WalkTo.Reset(); Gh->Speed = 0.f; Gh->Face(B->Pos.X, B->Pos.Y); co_await Say(TEXT("D04.Farewell.Ghat.Laugh")); }
	Gh->WalkTo = Gh->Pos + FVector2D(8, -50); Gh->WalkSpeed = 2.2f; B->Face(Gh->Pos.X + 8, Gh->Pos.Y - 50);
	// Bhima watching his son go, his men behind him
	{ const float G = Ground(B->Pos.X, B->Pos.Y); Shot(FVector(B->Pos.X + 2.6f, G + 1.5f, B->Pos.Y - 7.5f), FVector(B->Pos.X, G + 1.5f, B->Pos.Y), 26.f); }
	co_await Wait(3.2f);
	co_await FadeTo(1.f, 1.4f); bCine = false;
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D04Close()
{
	ResetStage(); Dusk(1.f); PlaceCar(3, 196, 0);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D04.Close.Obj")));
	co_await IlaTalk(4, 278);
	for (const TCHAR* K : { TEXT("D04.Close.Ila.01"), TEXT("D04.Close.Arjuna.01"), TEXT("D04.Close.Ila.02"), TEXT("D04.Close.Ila.03") }) co_await Say(K);
	co_await FadeTo(1.f, 1.4f); bCine = false;
	const int32 R = Story.Complete(TEXT("heard_roll"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete heard_roll -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}


// ---- Day 5: "The Empty Bench", played as Satyaki. Three calls come at once; the order they are answered in is recorded. ----
static const float D5Bench[2] = { 26, 236 }, D5Home[2] = { 40, 46 }, D5Sons[2] = { 84, 22 }, D5Line[2] = { 2, 40 }, D5Run[2] = { 44, 80 }, D5Bhuri[2] = { 112, -18 };
static const float D6Start[2] = { 34, 62 }, D6Car[2] = { 30, 36 }, D6T1[2] = { 20, -4 }, D6T2[2] = { 42, -38 }, D6T3[2] = { 26, -68 }, D6Bhima[2] = { 34, -90 };

// only what the figure was handed: its eyes, lashes and teeth are static meshes too
static void KuruHeld(AKuruFigure* H, bool bShow) { for (TWeakObjectPtr<UStaticMeshComponent>& C : H->Given) if (C.IsValid()) C->SetVisibility(bShow); }

AKuruFigure* AKuruGameMode::D05Satyaki(float X, float Z, bool bSpear)
{
	const bool bNew = !Figures.Contains(TEXT("satyaki"));
	AKuruFigure* S = bNew ? Spawn(TEXT("satyaki"), TEXT("satyaki"), X, Z, 0, 1.03f) : Figures[TEXT("satyaki")].Get();
	if (bNew) S->Give(2.3f, 0.02f, FLinearColor(0.2f, 0.12f, 0.06f));
	KuruHeld(S, bSpear); S->Dy = 0.f; S->Place(X, Z, PI); S->SetPose(bSpear ? "spear" : "stand");
	if (AKuruFigure* A = Figures[TEXT("arjuna")]) { A->Dy = 0.f; A->SetPose("stand"); A->Place(1.5f, 199, 0); }
	Player = S; bRiding = false; bMace = bSpear; CamDist = 4.8f;
	return S;
}

// the long bench by the cooking fire: a sawn plank on four trestles, and at evening ten bowls set out along it
void AKuruGameMode::D05BenchProps(bool bBowls)
{
	const float G = Ground(D5Bench[0], D5Bench[1]);
	const FLinearColor Wood(0.2f, 0.115f, 0.055f), Leg(0.13f, 0.075f, 0.04f);
	if (!bD5Bench)
	{
		bD5Bench = true;
		Prop(TEXT("Cube"), FVector(D5Bench[0], G + 0.44f, D5Bench[1]), FVector(7.5f, 0.42f, 0.07f), Wood);
		for (float Sz : { -0.19f, 0.19f }) Prop(TEXT("Cube"), FVector(D5Bench[0], G + 0.335f, D5Bench[1] + Sz), FVector(7.3f, 0.035f, 0.15f), Leg);
		for (float X : { -3.3f, -1.1f, 1.1f, 3.3f }) for (float Sz : { -0.17f, 0.17f }) Prop(TEXT("Cylinder"), FVector(D5Bench[0] + X, G + 0.21f, D5Bench[1] + Sz), FVector(0.07f, 0.07f, 0.44f), Leg);
	}
	if (bBowls && !bD5Bowls)
	{
		bD5Bowls = true;
		for (int32 i = 0; i < 10; ++i) { Prop(TEXT("Sphere"), FVector(D5Bench[0] - 3.33f + i * 0.74f, G + 0.5f, D5Bench[1]), FVector(0.22f, 0.22f, 0.11f), FLinearColor(0.3f, 0.13f, 0.06f)); Prop(TEXT("Cylinder"), FVector(D5Bench[0] - 3.33f + i * 0.74f, G + 0.535f, D5Bench[1]), FVector(0.19f, 0.19f, 0.012f), FLinearColor(0.09f, 0.04f, 0.02f)); }
	}
}

UInstancedStaticMeshComponent* AKuruGameMode::RankGroup(const TCHAR* Mesh, FLinearColor Cloth)
{
	auto* Group = Scenery(Mesh, Mesh);
	if (!Group) return nullptr;
	for (int32 i=0; i<Group->GetNumMaterials(); ++i)
	{
		auto* Surface = Group->GetMaterial(i);
		if (!Surface || Surface->GetName() != TEXT("M_Cloth")) continue;
		auto* Dye = Group->CreateAndSetMaterialInstanceDynamic(i);
		if (Dye) Dye->SetVectorParameterValue(TEXT("Dye"), Cloth);
	}
	return Group;
}

// The original single mesh runs straight across both mounted approaches.
void AKuruGameMode::ApproachRanks()
{
	if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true);
	FRandomStream Rand(213);
	const FVector2D Road[] = {{3,196},{0,170},{-30,140},{-58,122},{-61,74},{-63,52},{-44,34},{-14,20},{-5,8},{-5,-4}};
	const bool bSecondDay = Story.Day() == 2;
	auto InRoad = [&](float X, float Z)
	{
		if (bSecondDay && X < -43.f && X > -151.f && Z < 137.f && Z > 42.f) return true;
		for (int32 i=1; i<UE_ARRAY_COUNT(Road); ++i)
			if (FMath::PointDistToSegment(FVector(X,Z,0), FVector(Road[i-1],0), FVector(Road[i],0)) < 9.f) return true;
		return false;
	};
	for (int32 Side : {-1,1})
	{
		const FLinearColor Cloth = Side < 0 ? FLinearColor(.12,.18,.23) : FLinearColor(.38,.10,.04);
		auto* Ready = RankGroup(TEXT("rank"), Cloth);
		auto* Rest = RankGroup(TEXT("rank_b"), Cloth*.74f);
		for (int32 Bay=-10; Bay<=10; ++Bay)
		{
			const float Centre = Side * Rand.FRandRange(103.f,118.f);
			const float Slope = Rand.FRandRange(-.31f,.31f);
			const int32 Rows = Rand.RandRange(3,7);
			for (int32 Row=0; Row<Rows; ++Row)
			for (int32 Col=-5; Col<=5; ++Col)
			{
				if (Rand.FRand() < .13f) continue;
				const float X = Bay*20 + Col*1.5f + Rand.FRandRange(-.37f,.37f);
				const float Z = Centre + Side*Row*2.f + Slope*Col + Rand.FRandRange(-.55f,.55f);
				if (Side > 0 && InRoad(X,Z)) continue;
				const float Yaw = (Side>0 ? 180.f : 0.f) + Rand.FRandRange(-22.f,22.f);
				const float Scale = Rand.FRandRange(.91f,1.08f);
				PlaceScenery(Rand.FRand() < .4f ? Rest : Ready, FVector(X, Ground(X,Z)-.02f,Z), Yaw, FVector(Scale));
			}
		}
		// Break the straight rear ranks into irregular files on the approach and two wings beyond.
		auto Wing = [&](float Cx, float Cz, float Angle, int32 Width, int32 Depth)
		{
			const float Facing = FMath::DegreesToRadians(Angle);
			for (int32 Row = 0; Row < Depth; ++Row)
			for (int32 Col = 0; Col < Width; ++Col)
			{
				if (Rand.FRand() < .18f) continue;
				const float Across = (Col - .5f*Width)*1.72f + Rand.FRandRange(-.39f,.39f);
				const float Back = Row*1.98f + .032f*Across*Across + Rand.FRandRange(-.48f,.48f);
				const float X = Cx + Across*FMath::Cos(Facing) + Back*FMath::Sin(Facing);
				const float Z = Cz + Across*FMath::Sin(Facing) - Back*FMath::Cos(Facing);
				if (InRoad(X,Z)) continue;
				PlaceScenery(Rand.FRand() < .55f ? Ready : Rest, FVector(X, Ground(X,Z)-.02f,Z),
					Angle + Rand.FRandRange(-32.f,32.f), FVector(Rand.FRandRange(.89f,1.13f)));
			}
		};
		if (Side > 0)
		{
			Wing(21,151,154,14,5);
			Wing(-36,167,202,13,3);
			Wing(-70,148,163,18,4);
			Wing(-29,82,188,11,4);
			Wing(-95,149,195,9,5);
			if (!bSecondDay) { Wing(-88,55,207,13,5); Wing(-21,51,147,14,3); }
		}
		else if (bSecondDay)
		{
			Wing(-95,27,8,24,6);
			Wing(-48,29,-18,15,4);
			Wing(-151,21,21,15,5);
		}
		else
		{
			Wing(-59,-17,-21,21,4);
			Wing(39,-13,27,17,6);
			Wing(4,-59,3,30,5);
		}
	}
}

// Keep the playable lanes open. Only the distant ranks use baked poses.
void AKuruGameMode::FieldCompanies(bool bSearch)
{
	FRandomStream Rand(bSearch ? 601 : 502);
	int32 Count = 0;
	// All six orders of the calls share the same sight lines. Keep the return camera clear too.
	const float* Calls[] = {D5Home, D5Sons, D5Line, D5Run};
	const float* Search[] = {D6Start, D6Car, D6T1, D6T2, D6T3, D6Bhima};
	auto InLane = [&](FVector2D P)
	{
		auto Near = [P](const float* A, const float* B)
		{
			const FVector2D Start(A[0], A[1]), D = FVector2D(B[0], B[1]) - Start;
			const double T = FMath::Clamp(((P - Start) | D) / D.SizeSquared(), 0., 1.);
			return (P - Start - T * D).SizeSquared() < 49.;
		};
		if (bSearch)
		{
			for (int32 i = 1; i < UE_ARRAY_COUNT(Search); ++i)
				if (Near(Search[i-1], Search[i])) return true;
		}
		else
		{
			for (int32 i = 0; i < UE_ARRAY_COUNT(Calls); ++i)
			{
				if (Near(Calls[i], D5Bhuri)) return true;
				for (int32 j = 0; j < i; ++j) if (Near(Calls[i], Calls[j])) return true;
			}
		}
		return false;
	};
	for (int32 Side : {-1, 1})
	{
		const FLinearColor Cloth = Side < 0 ? FLinearColor(.12f,.21f,.23f) : FLinearColor(.42f,.115f,.052f);
		auto* Ready = RankGroup(TEXT("rank"), Cloth);
		auto* Rest = RankGroup(TEXT("rank_b"), Cloth);
		if (!Ready || !Rest) return;
		for (int32 Bay=0; Bay<8; ++Bay)
		{
			const float Along = (bSearch ? -109.f : -15.f) + Bay*20.f;
			const float Depth = Rand.FRandRange(8.f,21.f);
			const float Hx = bSearch ? 31.f + Side*(19.f + Depth) : Along;
			const float Hz = bSearch ? Along : (Side<0 ? -20.f : 85.f) + Side*(Depth - 3.f);
			FDust& Haze = FieldHaze.AddDefaulted_GetRef();
			AddDust(Haze);
			Haze.Origin = ToUE(Hx, Ground(Hx,Hz) + .6f, Hz);
			Haze.Scale = DustRandom.FRandRange(19.f, 33.f);
			const float Bend = Rand.FRandRange(-.32f,.32f);
			const int32 Rows = Rand.RandRange(3,6);
			for (int32 Row=0; Row<Rows; ++Row)
			for (int32 Col=-6; Col<=6; ++Col)
			{
				if (Rand.FRand() < .14f) continue;
				const float U = Col*1.18f + Rand.FRandRange(-.36f,.36f);
				const float V = Depth + Row*1.45f + U*Bend + Rand.FRandRange(-.45f,.45f);
				const float X = bSearch ? 31.f + Side*(22.f + V) : Along + U;
				const float Z = bSearch ? Along + U : (Side<0 ? -20.f : 85.f) + Side*V;
				const float Yaw = (bSearch ? Side*90.f : Side>0 ? 180.f : 0.f) + Rand.FRandRange(-24.f,24.f);
				const float Scale = Rand.FRandRange(.92f,1.08f);
				PlaceScenery(Rand.FRand() < .42f ? Rest : Ready,
					FVector(X, Ground(X,Z)-.02f, Z), Yaw, FVector(Scale));
				++Count;
			}
		}
		const int32 Bands = bSearch ? 13 : 11;
		for (int32 Band = 0; Band < Bands; ++Band)
		{
			const float Along = (bSearch ? -95.f : -9.f) + Band * 12.f;
			const float Across = (bSearch ? 31.f : 46.f) + Side * Rand.FRandRange(13.f, 31.f);
			const float Curl = Rand.FRandRange(-.48f, .48f);
			const int32 Width = Rand.RandRange(3, 7);
			for (int32 Col = -Width; Col <= Width; ++Col)
			{
				const int32 Rows = Rand.RandRange(1,4);
				for (int32 Row = 0; Row < Rows; ++Row)
				{
					if (Rand.FRand() < .22f) continue;
					const float U = Along + Col * 1.32f + Rand.FRandRange(-.42f,.42f);
					const float V = Across + Side * (Row * 1.6f + Col * Curl + .07f * Col * Col + Rand.FRandRange(-.51f,.51f));
					const float X = bSearch ? V : U, Z = bSearch ? U : V;
					if (InLane({X,Z})) continue;
					const float Yaw = (bSearch ? Side*90.f : Side>0 ? 180.f : 0.f) + Rand.FRandRange(-37.f,37.f);
					const float Scale = Rand.FRandRange(.91f,1.09f);
					PlaceScenery(Rand.FRand() < .45f ? Rest : Ready, FVector(X,Ground(X,Z)-.02f,Z), Yaw, FVector(Scale));
					++Count;
				}
			}
		}
	}
	UE_LOG(LogKuru, Display, TEXT("KURU support ranks %d"), Count);
}

static void FieldDress(AKuruFigure* H, bool bRival, int32 Index)
{
	static constexpr uint32 Madder[] = {0x853c24,0xb7502b,0x612c21,0x9f643e};
	static constexpr uint32 Indigo[] = {0x344953,0x255853,0x3b4b67,0x365958};
	const uint32 Dye = bRival ? Madder[Index%4] : Indigo[Index%4];
	H->Dress(TEXT("Cast_Upper"), Dye);
	H->Dress(TEXT("Cast_Lower"), Index%3 ? 0xd1b88d : Dye);
	H->Dress(TEXT("Cast_Wrap"), Index%5 ? Dye : 0xdfaf60);
	H->HeadOffset = FVector(Index%7-2, (Index*13)%29-14, Index%5-2);
	H->Sway = .67f * (Index%16);
}

static void FieldMotion(const TArray<AKuruFigure*>& Pairs, float T)
{
	for (int32 i = 0; i < Pairs.Num(); ++i)
	{
		const int32 Pair = i / 2;
		const float Phase = T * (1.7f + .28f*((Pair*3)%5)) + Pair*1.9f + (i%2)*PI;
		const float Beat = FMath::Sin(Phase);
		Pairs[i]->SetPose(Beat < -.18f ? "brace" : FMath::Cos(Phase) > .1f ? "windup" : "strike");
	}
}

// the field: Satyaki's ten sons under their standard, the Vrishni line and the men pressing it, the runner, Bhurishravas and his guard, and companies of both hosts around them
void AKuruGameMode::D05Stage()
{
	if (Figures.Contains(TEXT("vcaptain"))) return;
	FieldCompanies(false);
	const FLinearColor Shaft(0.2f, 0.12f, 0.06f), Dark(0.1f, 0.07f, 0.05f);
	auto Spear = [&](const FString& Id, const TCHAR* Asset, float X, float Z, const float* Face, float Scale, const FLinearColor& C) { AKuruFigure* H = Spawn(Id, Asset, X, Z, 0, Scale); H->Face(Face[0], Face[1]); H->Give(2.3f, 0.02f, C); H->SetPose("spear"); return H; };
	static const TCHAR* SonAsset[3] = { TEXT("soldier"), TEXT("man"), TEXT("nakula") }; static const float SonScale[3] = { 0.98f, 0.96f, 0.97f };
	for (int32 i = 0; i < 10; ++i) Spear(FString::Printf(TEXT("son%d"), i), SonAsset[i % 3], D5Sons[0] - 4 + (i % 5) * 2, D5Sons[1] + (i > 4 ? 2 : 0), D5Bhuri, SonScale[i % 3], Shaft);
	const float South[2] = { D5Line[0], -40 };
	Spawn(TEXT("vcaptain"), TEXT("soldier"), D5Line[0], D5Line[1], 0)->Face(South[0], South[1]);
	for (int32 i = 0; i < 8; ++i) Spear(FString::Printf(TEXT("vr%d"), i), TEXT("soldier"), D5Line[0] - 10 + i * 2.6f, D5Line[1] - 2 - (i % 2) * 1.5f, South, 1.f, Shaft);
	for (int32 i = 0; i < 8; ++i) Spear(FString::Printf(TEXT("foe%d"), i), TEXT("soldier"), D5Line[0] - 10 + i * 2.8f, D5Line[1] - 16 - (i % 2) * 2, D5Line, 1.07f, Dark);
	AKuruFigure* Rn = Spawn(TEXT("runner"), TEXT("man"), D5Run[0], D5Run[1], 0, 0.98f); Rn->Face(D5Home[0], D5Home[1]); Rn->SetPose("point");
	Spear(TEXT("bhurishravas"), TEXT("shalya"), D5Bhuri[0], D5Bhuri[1], D5Sons, 1.06f, Dark);
	for (int32 i = 0; i < 6; ++i) Spear(FString::Printf(TEXT("bg%d"), i), TEXT("soldier"), D5Bhuri[0] - 8 + i * 3.2f, D5Bhuri[1] - 6, D5Sons, 1.07f, Dark);
	// standing companies of both hosts, so the ground between the three calls is not bare
	static const float Comp[7][5] = { { 30, 54, 40, -40, 0 }, { 46, 55, 40, -40, 0 }, { 58, 40, 70, -40, 0 }, { 18, 50, 10, -40, 0 }, { 30, 14, 40, 46, 1 }, { 48, 10, 40, 46, 1 }, { 64, 2, 40, 46, 1 } };
	FRandomStream Scatter(521);
	for (int32 c = 0; c < 7; ++c) for (int32 j = 0; j < 6; ++j)
	{
		const bool bRival = Comp[c][4] > 0;
		const float X = Comp[c][0]+(j%3)*1.7f+Scatter.FRandRange(-.46f,.46f);
		const float Z = Comp[c][1]+(j/3)*1.6f+Scatter.FRandRange(-.53f,.53f);
		auto* H = Spear(FString::Printf(TEXT("f5_%d_%d"), c, j), TEXT("soldier"), X,Z,
			&Comp[c][2], Scatter.FRandRange(.94f,1.08f), bRival ? Dark : Shaft);
		FieldDress(H,bRival,c*6+j);
	}
	// men fighting hand to hand across the field, and men lying where they fell
	static const float Pair[6][3] = { { 38, 36, 0.4f }, { 50, 30, 2.0f }, { 26, 28, 1.1f }, { 60, 44, 2.8f }, { 44, 22, 1.3f }, { 68, 26, 0.6f } };
	for (int32 i = 0; i < 6; ++i) for (int32 k = 0; k < 2; ++k)
	{
		const float Dx = FMath::Sin(Pair[i][2]) * 0.75f, Dz = FMath::Cos(Pair[i][2]) * 0.75f, Sg = k ? 1.f : -1.f;
		AKuruFigure* H = Spawn(FString::Printf(TEXT("m5_%d_%d"), i, k), TEXT("soldier"), Pair[i][0] + Dx * Sg, Pair[i][1] + Dz * Sg, 0, k ? 1.07f : 1.f); H->Face(Pair[i][0], Pair[i][1]); H->Give(1.1f, 0.018f, k ? Dark : Shaft); H->SetPose(k ? "windup" : "brace");
	}
	static const float Dead[5][3] = { { 36, 30, 0.6f }, { 45, 27, 2.4f }, { 28, 42, 4.0f }, { 55, 22, 1.2f }, { 66, 36, 5.1f } };
	for (int32 i = 0; i < 5; ++i) { AKuruFigure* H = Spawn(FString::Printf(TEXT("f5d%d"), i), TEXT("soldier"), Dead[i][0], Dead[i][1], Dead[i][2]); H->SetPose("lie"); }
	Flags.Add(TEXT("d5_sons"), Standard(D5Sons[0] - 6, D5Sons[1] + 3, false, 6.f, 2.2f));
	Flags.Add(TEXT("d5_line"), Standard(D5Line[0] + 3, D5Line[1] + 3, false, 6.f, 2.2f));
}

FKuruTask AKuruGameMode::D05Open()
{
	ResetStage(); Dusk(0.25f); PlaceCar(3, 196, PI); D05BenchProps(false);
	if (Figures.Contains(TEXT("ila"))) Figures[TEXT("ila")]->SetPose("work");
	const float G = Ground(D5Bench[0], D5Bench[1]);
	AKuruFigure* S = D05Satyaki(D5Bench[0] + 10, D5Bench[1] + 9, false); CamYaw = FMath::Atan2(D5Bench[0] - S->Pos.X, D5Bench[1] - S->Pos.Y); CamPitch = 0.12f;
	static const TCHAR* SonAsset[3] = { TEXT("soldier"), TEXT("man"), TEXT("nakula") }; static const float SonScale[3] = { 0.98f, 0.96f, 0.97f };
	TArray<AKuruFigure*> Sons;
	for (int32 i = 0; i < 10; ++i) { AKuruFigure* H = Spawn(FString::Printf(TEXT("son%d"), i), SonAsset[i % 3], D5Bench[0] - 3.33f + i * 0.74f, D5Bench[1] - 0.06f, 0, SonScale[i % 3]); H->SetPose("sit"); H->Dy = -0.40f; H->Apply(); Sons.Add(H); }
	AKuruFigure* Su = CastAs(TEXT("sudha"), TEXT("sudha"), D5Bench[0] - 1, D5Bench[1] - 3, 0); Su->SetPose("work");
	AKuruFigure* Ch = Spawn(TEXT("chitra"), TEXT("boy"), D5Bench[0] + 4.6f, D5Bench[1] + 1.2f, 0, 0.84f); Ch->Face(D5Bench[0], D5Bench[1]);
	// ten young men on one plank do not sit still
	float T = 0.f; bool bJostle = true;
	OnTick = [Sons, T, &bJostle](float Dt) mutable { if (!bJostle) return; T += Dt; for (int32 i = 0; i < Sons.Num(); ++i) { Sons[i]->YawRad = FMath::Sin(T * (1.3f + i * 0.17f) + i) * 0.35f; Sons[i]->Apply(); } };
	co_await FadeTo(0.f, 1.4f); bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D05.Open.Obj")));
	co_await Reach(D5Bench[0] + 0.6f, D5Bench[1] + 3.2f, Story.Text(TEXT("Action.Sons")), 2.f);
	if (Overlay) Overlay->SetObjective(TEXT(""));
	bControl = false; S->Speed = 0.f; S->Face(D5Bench[0], D5Bench[1]);
	Shot(FVector(D5Bench[0] + 5.2f, G + 1.7f, D5Bench[1] + 6.4f), FVector(D5Bench[0] - 0.6f, G + 0.95f, D5Bench[1]), 40.f);
	for (const TCHAR* K : { TEXT("D05.Open.Son.01"), TEXT("D05.Open.Son.02"), TEXT("D05.Open.Son.03") }) co_await Say(K);
	auto Wide = [&] { Shot(FVector(D5Bench[0] + 5.2f, G + 1.7f, D5Bench[1] + 6.4f), FVector(D5Bench[0] - 0.6f, G + 0.95f, D5Bench[1]), 40.f); };
	FrontShot(S, 2.8f, 1.2f, 34.f); co_await Say(TEXT("D05.Open.Satyaki.01"));
	Su->SetPose("stand"); Su->Face(S->Pos.X, S->Pos.Y);
	FrontShot(Su, 1.65f, -.55f, 25.f); co_await Say(TEXT("D05.Open.Sudha.01"), Su);
	Wide(); co_await Say(TEXT("D05.Open.Son.04"));
	FrontShot(S, 2.8f, 1.2f, 34.f); co_await Say(TEXT("D05.Open.Satyaki.02")); Wide(); co_await Say(TEXT("D05.Open.Son.05"));
	Ch->Face(S->Pos.X, S->Pos.Y); S->Face(Ch->Pos.X, Ch->Pos.Y); TwoShot(S, Ch, 3.4f, FVector2D(0.3f, 1.f));
	co_await Say(TEXT("D05.Open.Chitra.01")); co_await Say(TEXT("D05.Open.Chitra.02"));
	co_await Choose(TEXT(""), { TEXT("D05.Open.Choice.Yes"), TEXT("D05.Open.Choice.No") });
	const FString Picked = ChoiceIndex == 0 ? TEXT("promised_horses") : TEXT("no_promise");
	FrontShot(S, 2.8f, 1.2f, 34.f); co_await Say(ChoiceIndex == 0 ? TEXT("D05.Open.Satyaki.Yes") : TEXT("D05.Open.Satyaki.No"));
	// they get up and go, and the bench is empty with the boy beside it
	bJostle = false; OnTick = nullptr;
	for (int32 i = 0; i < Sons.Num(); ++i) { Sons[i]->Dy = 0.f; Sons[i]->SetPose("stand"); Sons[i]->WalkTo = Sons[i]->Pos + FVector2D(-6.f - i, 30.f); Sons[i]->WalkSpeed = 2.f + (i % 3) * 0.2f; }
	Shot(FVector(D5Bench[0] + 6.2f, G + 1.25f, D5Bench[1] + 2.3f), FVector(D5Bench[0] + 1, G + .82f, D5Bench[1] + .35f), 35.f);
	co_await Wait(1.6f); Ch->WalkTo = FVector2D(D5Bench[0] + 2.2f, D5Bench[1] + 0.9f); Ch->WalkSpeed = 1.2f;
	co_await Say(TEXT("D05.Open.Chitra.03")); co_await Wait(0.8f);
	co_await FadeTo(1.f, 1.2f); bCine = false;
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D05Calls()
{
	ResetStage(); Dusk(0.f); D05Stage();
	AKuruFigure* S = D05Satyaki(D5Home[0], D5Home[1], true); S->Face(D5Home[0], -40); CamYaw = PI; CamPitch = 0.14f;
	AKuruFigure* Bh = Figures[TEXT("bhurishravas")]; AKuruFigure* Cap = Figures[TEXT("vcaptain")]; AKuruFigure* Rn = Figures[TEXT("runner")];
	TArray<AKuruFigure*> Sons, Men, Foes, Fighters;
	for (int32 i = 0; i < 10; ++i) Sons.Add(Figures[FString::Printf(TEXT("son%d"), i)]);
	for (int32 i = 0; i < 8; ++i) { Men.Add(Figures[FString::Printf(TEXT("vr%d"), i)]); Foes.Add(Figures[FString::Printf(TEXT("foe%d"), i)]); }
	for (int32 i = 0; i < 6; ++i) for (int32 k = 0; k < 2; ++k) Fighters.Add(Figures[FString::Printf(TEXT("m5_%d_%d"), i, k)]);
	co_await FadeTo(0.f, 1.2f);
	static const TCHAR* Names[3] = { TEXT("sons"), TEXT("line"), TEXT("runner") };
	const float* Where[3] = { D5Sons, D5Line, D5Run }; AKuruFigure* Who[3] = { Sons[1], Cap, Rn };
	TArray<int32> Order;
	// Leave room between calls to hear the direction of each one.
	USoundWave* Snd[3] = { KuruSfx(TEXT("Sfx_Conch")), KuruSfx(TEXT("Sfx_Drum")), KuruSfx(TEXT("Sfx_Bell")) };
	float T = 0.f; int32 N = 0; bool bCalling = true;
	OnTick = [this, Fighters, T, N, &bCalling, &Order, Snd, Where, NextCall = 0.f](float Dt) mutable
	{
		T += Dt;
		FieldMotion(Fighters, T);
		if (!bCalling || !bControl || Order.Num() == 3 || (Voice && Voice->IsPlaying()) || T < NextCall) return;
		NextCall = T + 4.35f / (3 - Order.Num());
		while (Order.Contains(N % 3)) ++N;
		const int32 k = N++ % 3;
		if (Snd[k] && Player)
		{
			const float D = FVector2D::Distance(Player->Pos, FVector2D(Where[k][0], Where[k][1]));
			{ const FVector2D At(Where[k][0], Where[k][1]); Sfx(Snd[k], FMath::Clamp(1.2f / (1.f + D * 0.05f), 0.1f, 1.f), 1.f, &At); }
		}
	};
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D05.Calls.Obj")));
	co_await Say(TEXT("D05.Calls.Satyaki.01"));
	for (int32 i = 0; i < 10; ++i) if (i != 1) { Sons[i]->WalkTo = FVector2D(D5Bhuri[0] - 6 + (i * 37 % 10), D5Bhuri[1] + 6 + (i * 13 % 4)); Sons[i]->WalkSpeed = 1.1f; }
	bControl = true;
	int32 Want = 0; FParse::Value(FCommandLine::Get(), TEXT("KuruPick="), Want);
	const TCHAR* Calls[] = { TEXT("D05.Calls.Sons"), TEXT("D05.Calls.Line"), TEXT("D05.Calls.Runner") };
	const bool bTestGuide = bAuto && FParse::Param(FCommandLine::Get(), TEXT("KuruCallGuide"));
	auto Destination = [&](int32 Index) { return FVector2D(Where[Index][0], Where[Index][1] + 1.5f); };
	auto MarkCall = [&](int32 Index)
	{
		if (Marker)
		{
			Marker->SetActorHiddenInGame(Index < 0);
			if (Index >= 0)
			{
				const FVector2D P = Destination(Index);
				Marker->SetActorLocation(ToUE(P.X, Ground(P.X, P.Y) + .3f, P.Y));
			}
		}
		if (Index >= 0) UE_LOG(LogKuru, Display, TEXT("KURU marked call %s"), Names[Index]);
	};
	while (Order.Num() < 3)
	{
		TArray<int32> Remaining;
		for (int32 k = 0; k < 3; ++k) if (!Order.Contains(k)) Remaining.Add(k);
		const bool bLast = Remaining.Num() == 1;
		int32 Guide = bLast ? 0 : -1;
		MarkCall(bLast ? Remaining[0] : -1);
		if (bAuto)
		{
			int32 Next = Remaining[0];
			if (Order.IsEmpty()) Next = FMath::Clamp(Want, 0, 2);
			else if (!bLast && FVector2D::Distance(S->Pos, Destination(Remaining[1])) < FVector2D::Distance(S->Pos, Destination(Next)))
				Next = Remaining[1];
			Nav = Destination(Next);
		}
		int32 Hit = -1;
		co_await Until([&]
		{
			// Guidance never commits an answer. Walk to any caller, even while following another.
			for (int32 k : Remaining)
			{
				if (FVector2D::Distance(S->Pos, Destination(k)) >= 3.2f) continue;
				Hit = k;
				return true;
			}
			if (!bLast && (Pressed(EKeys::Tab) || (bTestGuide && Guide < 0)))
			{
				if (++Guide == Remaining.Num()) Guide = -1;
				MarkCall(Guide < 0 ? -1 : Remaining[Guide]);
			}
			FString Hint;
			if (Guide >= 0)
			{
				const int32 k = Remaining[Guide];
				Hint = Story.Text(Calls[k]) + TEXT("  ·  ") + SoundBearing(FVector2D(Where[k][0], Where[k][1]));
			}
			if (!bLast)
			{
				if (Guide >= 0) Hint += TEXT("     ");
				const TCHAR* Action = TEXT("D05.Calls.Next");
				if (Guide < 0) Action = TEXT("D05.Calls.Locate");
				else if (Guide + 1 == Remaining.Num()) Action = TEXT("D05.Calls.Hide");
				Hint += KeyName(EKeys::Tab) + TEXT(" · ") + Story.Text(Action);
			}
			if (Overlay) Overlay->SetPrompt(Hint);
			return false;
		});
		if (Overlay) Overlay->SetPrompt(TEXT(""));
		Nav.Reset();
		MarkCall(-1);
		bControl = false; S->Speed = 0.f; const bool bFirst = Order.Num() == 0; Order.Add(Hit);
		AKuruFigure* W = Who[Hit]; W->WalkTo.Reset(); W->Face(S->Pos.X, S->Pos.Y); S->Face(W->Pos.X, W->Pos.Y); TwoShot(S, W, 3.8f, FVector2D(0.3f, 1.f));
		UE_LOG(LogKuru, Display, TEXT("KURU call %s answered %d"), Names[Hit], Order.Num());
		if (Hit == 1)
		{
			if (bFirst) { for (AKuruFigure* F : Foes) { F->WalkTo = F->Pos + FVector2D(0, -30); F->WalkSpeed = 2.4f; } }
			else
			{
				for (int32 i = 0; i < 3; ++i) { Men[i]->SetPose("lie"); KuruHeld(Men[i], false); }
				const FVector Centre(Men[1]->Pos.X, Ground(Men[1]->Pos.X, Men[1]->Pos.Y), Men[1]->Pos.Y);
				Shot(Centre + FVector(-2, 3.4f, 5), Centre + FVector(0, .35f, 0), 44.f);
				co_await Wait(1.5f);
				TwoShot(S, W, 3.8f, FVector2D(0.3f, 1.f));
			}
			co_await Say(bFirst ? TEXT("D05.Calls.Line.01") : TEXT("D05.Calls.Line.Late"));
		}
		else if (Hit == 2) { Rn->SetPose("stand"); co_await Say(bFirst ? TEXT("D05.Calls.Runner.01") : TEXT("D05.Calls.Runner.Late")); }
		else
		{
			co_await Say(bFirst ? TEXT("D05.Calls.Son.01") : TEXT("D05.Calls.Son.Late")); co_await Say(TEXT("D05.Calls.Satyaki.02")); co_await Say(TEXT("D05.Calls.Son.02"));
			Sons[1]->WalkTo = FVector2D(D5Bhuri[0] - 2, D5Bhuri[1] + 8); Sons[1]->WalkSpeed = 2.6f;
		}
		bCine = false; bControl = true;
		if (Order.Num() < 3 && Overlay) Overlay->SetObjective(Story.Text(TEXT("D05.Calls.Obj.Next")));
	}
	bCalling = false;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D05.Calls.Obj.Bhuri")));
	if (Snd[0]) Sfx(Snd[0], 1.f, 0.6f);
	// fixed: by the time he comes, the ten are down around Bhurishravas
	for (int32 i = 0; i < 10; ++i) { AKuruFigure* H = Sons[i]; H->WalkTo.Reset(); H->Speed = 0.f; H->Place(D5Bhuri[0] - 7 + (i * 53 % 12), D5Bhuri[1] + 5 + (i * 29 % 7), i * 1.9f); H->SetPose("lie"); KuruHeld(H, false); }
	Bh->Place(D5Bhuri[0], D5Bhuri[1] + 3, 0);
	co_await Reach(D5Bhuri[0], D5Bhuri[1] + 15, TEXT(""), 2.6f);
	bControl = false; S->Speed = 0.f; Bh->Face(S->Pos.X, S->Pos.Y); S->Face(Bh->Pos.X, Bh->Pos.Y);
	{ const float G = Ground(Bh->Pos.X, Bh->Pos.Y), Gs = Ground(S->Pos.X, S->Pos.Y);
	  Shot(FVector(D5Bhuri[0] + 3.4f, G + 0.8f, D5Bhuri[1] + 2.2f), FVector(S->Pos.X - 1.5f, Gs + 0.9f, S->Pos.Y), 44.f); co_await Say(TEXT("D05.Calls.Bhuri.01"));
	  Shot(FVector(S->Pos.X + 2.6f, Gs + 1.9f, S->Pos.Y + 4), FVector(Bh->Pos.X, G + 0.4f, Bh->Pos.Y + 5), 42.f); co_await Say(TEXT("D05.Calls.Satyaki.03")); FrontShot(Bh, 3.2f, 1.3f, 34.f); co_await Say(TEXT("D05.Calls.Bhuri.02")); }
	bCine = false; bControl = true; Bh->WalkTo = FVector2D(S->Pos.X, S->Pos.Y - 2.2f); Bh->WalkSpeed = 2.6f;
	co_await Until([Bh] { return !Bh->WalkTo.IsSet(); }); Bh->Face(S->Pos.X, S->Pos.Y); S->Face(Bh->Pos.X, Bh->Pos.Y);
	CamYaw = FMath::Atan2(Bh->Pos.X - S->Pos.X, Bh->Pos.Y - S->Pos.Y) + 0.6f; CamPitch = 0.06f;
	OnWindow = [this](const FString& Cue) { if (Cue == TEXT("cut") || Cue == TEXT("thrust")) Shake = 0.3f; };
	co_await Exchange({ TEXT("cut"), TEXT("thrust"), TEXT("gap"), TEXT("cut") }, { 1300.f, 1100.f, 1000.f, 850.f }, Bh);
	// fixed: he cannot win this today; Bhima takes him up
	bControl = false; S->SetPose("slump"); KuruHeld(S, false); Shake = 0.5f;
	PlaceCar(S->Pos.X + 24, S->Pos.Y + 30, PI);
	AKuruFigure* Bm = Spawn(TEXT("bhima"), TEXT("bhima"), S->Pos.X + 22, S->Pos.Y + 28, 0); Bm->Give(1.5f, 0.045f, FLinearColor(0.25f, 0.2f, 0.12f)); Bm->Give(0.36f, 0.13f, FLinearColor(0.16f, 0.13f, 0.1f), 0.86f);
	Bm->WalkTo = FVector2D(S->Pos.X + 1.2f, S->Pos.Y + 1.4f); Bm->WalkSpeed = 4.2f;
	{ const float Gs = Ground(S->Pos.X, S->Pos.Y); Shot(FVector(S->Pos.X - 3.4f, Gs + 1.3f, S->Pos.Y - 4.2f), FVector(S->Pos.X + 4, Gs + 1.1f, S->Pos.Y + 6), 42.f); }
	co_await Until([Bm] { return !Bm->WalkTo.IsSet(); });
	Bh->WalkTo = Bh->Pos + FVector2D(0, -8); Bh->WalkSpeed = 1.4f; Bm->Face(S->Pos.X, S->Pos.Y); Bm->SetPose("support");
	{ const float Gs = Ground(S->Pos.X, S->Pos.Y); S->SetPose("slump"); S->Dy = -0.5f; S->Apply(); Shot(FVector(S->Pos.X + 3.6f, Gs + 1.1f, S->Pos.Y - 2.4f), FVector(S->Pos.X + 0.6f, Gs + 0.9f, S->Pos.Y + 0.7f), 40.f); }
	co_await Say(TEXT("D05.Calls.Bhima.01"));
	{ const float Gs = Ground(S->Pos.X, S->Pos.Y); Shot(FVector(S->Pos.X - 2.4f, Gs + 1.7f, S->Pos.Y + 3.2f), FVector(S->Pos.X - 0.6f, Gs + 0.5f, S->Pos.Y - 6.f), 40.f); }
	co_await Say(TEXT("D05.Calls.Satyaki.04")); co_await Wait(1.2f);
	co_await FadeTo(1.f, 1.6f); bCine = false; OnTick = nullptr; OnWindow = nullptr;
	const FString Picked = FString(Names[Order[0]]) + TEXT("_first");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D05Bench()
{
	ResetStage(); Dusk(1.f); PlaceCar(3, 196, 0); D05BenchProps(true);
	const float G = Ground(D5Bench[0], D5Bench[1]);
	AKuruFigure* S = D05Satyaki(D5Bench[0] + 10, D5Bench[1] + 9, false); CamYaw = FMath::Atan2(D5Bench[0] - S->Pos.X, D5Bench[1] - S->Pos.Y); CamPitch = 0.12f;
	const float SU[2] = { D5Bench[0] - 7, D5Bench[1] - 3 }, CH[2] = { D5Bench[0] + 4.2f, D5Bench[1] + 0.9f };
	AKuruFigure* Su = CastAs(TEXT("sudha"), TEXT("sudha"), SU[0], SU[1], 0); Su->Face(D5Bench[0], D5Bench[1]); Su->SetPose("work");
	AKuruFigure* Ch = Spawn(TEXT("chitra"), TEXT("boy"), CH[0], CH[1], 0, 0.84f); Ch->Face(S->Pos.X, S->Pos.Y);
	co_await FadeTo(0.f, 1.6f); bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D05.Bench.Obj")));
	co_await Reach(D5Bench[0] - 1, D5Bench[1] + 6, TEXT(""), 2.4f);
	bControl = false; S->Speed = 0.f; S->Face(D5Bench[0], D5Bench[1]);
	Shot(FVector(D5Bench[0] + 4.8f, G + 1.5f, D5Bench[1] + 7.5f), FVector(D5Bench[0] - 1.5f, G + 0.6f, D5Bench[1]), 38.f);
	co_await Say(TEXT("D05.Bench.Satyaki.01"));
	co_await Choose(Story.Text(TEXT("D05.Bench.Heading")), { TEXT("D05.Bench.Choice.Mother"), TEXT("D05.Bench.Choice.Youngest") });
	const bool bMotherFirst = ChoiceIndex == 0; const bool bPromised = Story.Has(TEXT("D05.Promised.Horses"));
	bCine = false;
	for (int32 Step = 0; Step < 2; ++Step)
	{
		const bool bFirst = Step == 0, bMother = bMotherFirst == bFirst;
		if (Overlay) Overlay->SetObjective(Story.Text(bFirst ? TEXT("D05.Bench.Obj") : TEXT("D05.Bench.Obj.Other")));
		bControl = true;
		if (bMother)
		{
			co_await Reach(SU[0] + 1.3f, SU[1] + 1, Story.Text(TEXT("Action.Sudha")), 1.8f);
			bControl = false; S->Speed = 0.f; Su->SetPose("stand"); Su->Face(S->Pos.X, S->Pos.Y); S->Face(SU[0], SU[1]); TwoShot(S, Su, 3.2f, FVector2D(0.3f, 1.f));
			if (bFirst) { co_await Say(TEXT("D05.Bench.Sudha.01")); co_await Say(TEXT("D05.Bench.Satyaki.Sudha")); co_await Say(TEXT("D05.Bench.Sudha.02")); } else co_await Say(TEXT("D05.Bench.Sudha.Second"));
			bCine = false; Su->WalkTo = FVector2D(D5Bench[0] - 3.2f, D5Bench[1] - 0.7f); Su->WalkSpeed = 1.f;
		}
		else
		{
			co_await Reach(CH[0] + 0.9f, CH[1] + 1.2f, Story.Text(TEXT("Action.Chitra")), 1.8f);
			bControl = false; S->Speed = 0.f; S->Place(CH[0] + 0.7f, CH[1] + 1.f, 0); Ch->Face(S->Pos.X, S->Pos.Y); S->Face(CH[0], CH[1]); TwoShot(S, Ch, 3.7f, FVector2D(0.3f, 1.f));
			if (bFirst) { co_await Say(TEXT("D05.Bench.Chitra.01")); co_await Say(TEXT("D05.Bench.Satyaki.Chitra")); co_await Say(TEXT("D05.Bench.Chitra.02")); } else co_await Say(TEXT("D05.Bench.Chitra.Second"));
			co_await Say(TEXT("D05.Bench.Chitra.Horses")); co_await Say(bPromised ? TEXT("D05.Bench.Satyaki.Horses") : TEXT("D05.Bench.Satyaki.NoHorses"));
			bCine = false;
		}
	}
	// ten bowls on the plank and nobody at them
	Shot(FVector(D5Bench[0] + 5, G + 1.5f, D5Bench[1] + 4.2f), FVector(D5Bench[0] - 1.2f, G + 0.5f, D5Bench[1]), 38.f);
	co_await Wait(3.f); co_await FadeTo(1.f, 1.6f); bCine = false;
	const FString Picked = bMotherFirst ? TEXT("mother_first") : TEXT("youngest_first");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s, finished %d"), *Picked, R, *Story.Beat(), Story.Finished());
}


// ---- Day 6: "Where Bhima Went", played as Dhrishtadyumna. Follow what Bhima broke, and keep his driver Visoka beside you: outpaced, he stops. ----

AKuruFigure* AKuruGameMode::D06Commander(float X, float Z)
{
	AKuruFigure* S = Figures.Contains(TEXT("dhrishtadyumna")) ? Figures[TEXT("dhrishtadyumna")].Get() : Spawn(TEXT("dhrishtadyumna"), TEXT("dhrishtadyumna"), X, Z, 0, 1.04f);
	S->Dy = 0.f; S->Place(X, Z, PI); S->SetPose("stand");
	if (AKuruFigure* A = Figures[TEXT("arjuna")]) { A->Dy = 0.f; A->SetPose("stand"); A->Place(1.5f, 199, 0); }
	Player = S; bRiding = false; bMace = false; CamDist = 4.8f;
	return S;
}

// the field along Bhima's trail: Kaurava companies standing either side of the lane he broke, men fighting in it, men lying in it
void AKuruGameMode::D06Stage()
{
	if (Figures.Contains(TEXT("f6_0_0"))) return;
	FieldCompanies(true);
	const FLinearColor Shaft(0.2f, 0.12f, 0.06f), Dark(0.1f, 0.07f, 0.05f);
	static const float Comp[9][5] = { { 14, 30, 20, -60, 0 }, { 40, 26, 40, -60, 0 }, { 2, -30, 30, -20, 1 }, { 58, -14, 30, -20, 1 }, { 4, -76, 34, -90, 1 }, { 56, -70, 34, -90, 1 }, { 28, -108, 34, -90, 1 }, { 8, -10, 20, -4, 1 }, { 52, -44, 42, -38, 1 } };
	FRandomStream Scatter(615);
	for (int32 c = 0; c < 9; ++c) for (int32 j = 0; j < 8; ++j)
	{
		const float X = Comp[c][0]+(j%4)*1.7f+Scatter.FRandRange(-.48f,.48f);
		const float Z = Comp[c][1]+(j/4)*1.6f+Scatter.FRandRange(-.52f,.52f);
		auto* H = Spawn(FString::Printf(TEXT("f6_%d_%d"), c, j), TEXT("soldier"), X,Z,0,Scatter.FRandRange(.94f,1.08f));
		FieldDress(H,Comp[c][4] > 0,c*8+j);
		H->Face(Comp[c][2], Comp[c][3]); H->Give(2.3f, 0.02f, Comp[c][4] > 0 ? Dark : Shaft); H->SetPose("spear");
	}
	static const float Pair[8][3] = { { 10, -2, 0.3f }, { 30, -8, 1.2f }, { 29, -20, 2.2f }, { 45, -30, 0.8f }, { 36, -46, 1.6f }, { 20, -62, 0.5f }, { 34, -72, 1.9f }, { 42, -86, 2.4f } };
	for (int32 i = 0; i < 8; ++i) for (int32 k = 0; k < 2; ++k)
	{
		const float Dx = FMath::Sin(Pair[i][2]) * 0.75f, Dz = FMath::Cos(Pair[i][2]) * 0.75f, Sg = k ? 1.f : -1.f;
		AKuruFigure* H = Spawn(FString::Printf(TEXT("m6_%d_%d"), i, k), TEXT("soldier"), Pair[i][0] + Dx * Sg, Pair[i][1] + Dz * Sg, 0, k ? 1.07f : 1.f); H->Face(Pair[i][0], Pair[i][1]); H->Give(1.1f, 0.018f, k ? Dark : Shaft); H->SetPose(k ? "windup" : "brace");
	}
	static const float Dead[8][3] = { { 24, 10, 0.5f }, { 30, -12, 2.2f }, { 36, -24, 4.4f }, { 44, -46, 1.0f }, { 33, -56, 3.1f }, { 22, -62, 5.3f }, { 30, -80, 0.9f }, { 38, -84, 2.8f } };
	for (int32 i = 0; i < 8; ++i) Spawn(FString::Printf(TEXT("f6d%d"), i), TEXT("soldier"), Dead[i][0], Dead[i][1], Dead[i][2])->SetPose("lie");
}

FKuruTask AKuruGameMode::D06Open()
{
	ResetStage(); Dusk(0.f); PlaceCar(D6Car[0], D6Car[1], PI); D06Stage();
	AKuruFigure* S = D06Commander(D6Start[0], D6Start[1]); S->Face(D6Car[0], D6Car[1]); CamYaw = PI; CamPitch = 0.12f;
	AKuruFigure* V = Spawn(TEXT("visoka"), TEXT("visoka"), D6Car[0] + 2.4f, D6Car[1] + 1.2f, 0, 0.97f); V->Face(D6Car[0], -60);
	co_await FadeTo(0.f, 1.4f); bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D06.Open.Obj")));
	co_await Say(TEXT("D06.Open.Dhrishta.01"));
	co_await Reach(D6Car[0] + 3.4f, D6Car[1] + 3.4f, Story.Text(TEXT("Action.Driver")), 2.4f);
	bControl = false; S->Speed = 0.f; V->Face(S->Pos.X, S->Pos.Y); S->Face(V->Pos.X, V->Pos.Y); TwoShot(S, V, 3.4f, FVector2D(0.3f, 1.f));
	for (const TCHAR* K : { TEXT("D06.Open.Visoka.01") }) co_await Say(K);
	FrontShot(S, 2.8f, 1.2f, 34.f); co_await Say(TEXT("D06.Open.Dhrishta.02")); TwoShot(S, V, 3.4f, FVector2D(0.3f, 1.f)); co_await Say(TEXT("D06.Open.Visoka.02")); co_await Say(TEXT("D06.Open.Visoka.03"));
	V->Face(D6Car[0], -60);
	Shot(FVector(D6Car[0] + 6, Ground(D6Car[0], D6Car[1]) + 1.9f, D6Car[1] + 7), FVector(D6T1[0], Ground(D6T1[0], D6T1[1]) + 1, D6T1[1]), 40.f);
	co_await Say(TEXT("D06.Open.Dhrishta.03")); co_await Say(TEXT("D06.Open.Visoka.04")); S->Face(V->Pos.X, V->Pos.Y); FrontShot(S, 2.8f, 1.2f, 34.f); co_await Say(TEXT("D06.Open.Dhrishta.04"));
	bCine = false;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D06Turn()
{
	const bool bFresh = !Figures.Contains(TEXT("visoka"));
	if (bFresh) { ResetStage(); Dusk(0.f); PlaceCar(D6Car[0], D6Car[1], PI); D06Stage(); }
	AKuruFigure* S = bFresh ? D06Commander(D6Car[0] + 3, D6Car[1] - 3) : Figures[TEXT("dhrishtadyumna")].Get(); if (bFresh) { S->Face(D6T1[0], D6T1[1]); CamYaw = PI; CamPitch = 0.12f; }
	AKuruFigure* V = bFresh ? Spawn(TEXT("visoka"), TEXT("visoka"), D6Car[0] + 4.4f, D6Car[1] - 2.2f, 0, 0.97f) : Figures[TEXT("visoka")].Get();
	// the three things Bhima left: his car on its side with the pole struck through, an elephant down, a broken spear with his sash on it
	{
		const float G = Ground(D6T1[0], D6T1[1]); const FLinearColor Wood(0.2f, 0.12f, 0.06f), Raw(0.6f, 0.45f, 0.26f);
		// Bhima's own car, thrown on its side
		if (!Figures.Contains(TEXT("f6_car"))) { AKuruFigure* Wreck = Spawn(TEXT("f6_car"), TEXT("chariot"), D6T1[0], D6T1[1], 0.7f); Wreck->Dy = 0.85f; Wreck->Apply(); Wreck->SetActorRotation(FRotator(0, Wreck->GetActorRotation().Yaw, 84.f)); }
		Prop(TEXT("Cube"), FVector(D6T1[0] + 2.2f, G + 0.06f, D6T1[1] + 1.4f), FVector(1.9f, 0.1f, 0.1f), Wood); Prop(TEXT("Cube"), FVector(D6T1[0] + 3.4f, G + 0.06f, D6T1[1] + 2.6f), FVector(0.1f, 1.5f, 0.1f), Wood);
		Prop(TEXT("Sphere"), FVector(D6T1[0] + 3.2f, G + 0.07f, D6T1[1] + 1.5f), FVector(0.16f, 0.16f, 0.12f), Raw);
		const float G3 = Ground(D6T3[0], D6T3[1]);
		Prop(TEXT("Cylinder"), FVector(D6T3[0], G3 + 0.62f, D6T3[1]), FVector(0.04f, 0.04f, 1.25f), FLinearColor(0.3f, 0.2f, 0.11f));
		Prop(TEXT("Cube"), FVector(D6T3[0] + 0.03f, G3 + 0.82f, D6T3[1] + 0.03f), FVector(0.1f, 0.03f, 0.62f), FLinearColor(0.42f, 0.04f, 0.03f));
		Prop(TEXT("Sphere"), FVector(D6T3[0], G3 + 1.12f, D6T3[1]), FVector(0.09f, 0.09f, 0.06f), FLinearColor(0.42f, 0.04f, 0.03f));
	}
	AKuruFigure* El = Elephant(TEXT("d6_el"), D6T2[0], D6T2[1], -0.6f, 1.05f, TEXT("")); El->bFall = true; El->FallK = 1.f;
	AKuruFigure* Bh = Spawn(TEXT("bhima"), TEXT("bhima"), D6Bhima[0], D6Bhima[1], 0); Bh->Face(D6T3[0], D6T3[1]);
	Bh->Give(1.5f, 0.045f, FLinearColor(0.25f, 0.2f, 0.12f)); Bh->Give(0.36f, 0.13f, FLinearColor(0.16f, 0.13f, 0.1f), 0.86f);
	TArray<AKuruFigure*> Fighters; for (int32 i = 0; i < 8; ++i) for (int32 k = 0; k < 2; ++k) Fighters.Add(Figures[FString::Printf(TEXT("m6_%d_%d"), i, k)]);
	if (bFresh) co_await FadeTo(0.f, 1.2f);
	bControl = true;
	// Visoka keeps to the commander's left shoulder while he is near; left behind, he stops where he is and will not come on alone
	bool bFollow = true, bStopped = false; float T = 0.f; USoundWave* Bell = KuruSfx(TEXT("Sfx_Bell"));
	OnTick = [this, S, V, Fighters, T, &bFollow, &bStopped, Bell](float Dt) mutable
	{
		T += Dt;
		FieldMotion(Fighters, T);
		if (!bFollow || !bControl) return;
		const float D = FVector2D::Distance(S->Pos, V->Pos);
		if (!bStopped && D > 12.f) { bStopped = true; V->WalkTo.Reset(); V->Speed = 0.f; V->SetPose("slump"); V->Dy = -0.5f; V->Apply(); if (Bell) Sfx(Bell, 0.7f, 0.75f); }
		else if (bStopped && D < 3.5f) { bStopped = false; V->SetPose("stand"); V->Dy = 0.f; V->Apply(); }
		if (!bStopped)
		{
			const float Y = S->YawRad; const FVector2D Want(S->Pos.X - FMath::Cos(Y) * 1.3f - FMath::Sin(Y) * 0.5f, S->Pos.Y + FMath::Sin(Y) * 1.3f - FMath::Cos(Y) * 0.5f);
			const float DD = FVector2D::Distance(Want, V->Pos);
			if (DD > 0.9f) { V->WalkTo = Want; V->WalkSpeed = DD > 5 ? 3.4f : DD > 2 ? 2.6f : 1.4f; }
		}
	};
	// walk to a place with Visoka beside you; if he has stopped, the way back to him is the only way on
	auto Go = [this, S, V, &bStopped](float X, float Z, FString Prompt) -> FKuruTask
	{
		bool bWas = false;
		for (;;)
		{
			if (Overlay) Overlay->SetObjective(Story.Text(bStopped ? TEXT("D06.Turn.Obj.Back") : TEXT("D06.Turn.Obj")));
			bWas = bStopped; bool bDone = false;
			co_await Until([&]
			{
				if (bStopped != bWas) return true;
				Nav = bStopped ? V->Pos : FVector2D(X, Z);
				if (Marker) { Marker->SetActorLocation(ToUE(Nav->X, Ground(Nav->X, Nav->Y) + 0.3f, Nav->Y)); Marker->SetActorHiddenInGame(bStopped); }
				const bool bNear = !bStopped && FVector2D::Distance(S->Pos, FVector2D(X, Z)) < 2.4f && FVector2D::Distance(S->Pos, V->Pos) < 6.f;
				if (Overlay) Overlay->SetPrompt(bNear ? TEXT("E · ") + Prompt : FString());
				bDone = bNear && bInteract; return bDone;
			});
			if (bDone) break;
			UE_LOG(LogKuru, Display, TEXT("KURU visoka %s"), bStopped ? TEXT("stopped") : TEXT("came on"));
			co_await Say(bStopped ? TEXT("D06.Turn.Visoka.Wait") : TEXT("D06.Turn.Dhrishta.Wait"));
		}
		if (Overlay) Overlay->SetPrompt(TEXT("")); if (Marker) Marker->SetActorHiddenInGame(true); Nav.Reset();
	};
	auto Look = [this, S, V](const float* P) { bControl = false; S->Speed = 0.f; V->WalkTo.Reset(); S->Face(P[0], P[1]); V->Face(P[0], P[1]); };
	co_await Go(D6T1[0] + 3.2f, D6T1[1] + 3.6f, TEXT("Ask Visoka to read it")); Look(D6T1);
	Shot(FVector(D6T1[0] + 6.5f, Ground(D6T1[0], D6T1[1]) + 1.7f, D6T1[1] + 7.5f), FVector(D6T1[0] + 1, Ground(D6T1[0], D6T1[1]) + 0.8f, D6T1[1]), 40.f);
	co_await Say(TEXT("D06.Turn.Trace1.Dhrishta")); co_await Say(TEXT("D06.Turn.Trace1.Visoka")); bCine = false; bControl = true;
	co_await Go(D6T2[0] - 3.6f, D6T2[1] + 5.4f, TEXT("Ask Visoka to read it")); Look(D6T2);
	Shot(FVector(D6T2[0] - 8, Ground(D6T2[0], D6T2[1]) + 2.2f, D6T2[1] + 10.5f), FVector(D6T2[0], Ground(D6T2[0], D6T2[1]) + 1.3f, D6T2[1]), 42.f);
	co_await Say(TEXT("D06.Turn.Trace2.Dhrishta")); co_await Say(TEXT("D06.Turn.Trace2.Visoka")); bCine = false; bControl = true;
	co_await Go(D6T3[0] + 1.4f, D6T3[1] + 2.2f, TEXT("Ask Visoka to read it")); Look(D6T3);
	Shot(FVector(D6T3[0] - 1.3f, Ground(D6T3[0], D6T3[1]) + 1.0f, D6T3[1] - 2.6f), FVector(D6T3[0] + 0.5f, Ground(D6T3[0], D6T3[1]) + 0.95f, D6T3[1] + 1.f), 42.f);
	co_await Say(TEXT("D06.Turn.Trace3.Dhrishta")); co_await Say(TEXT("D06.Turn.Trace3.Visoka")); co_await Say(TEXT("D06.Turn.Dhrishta.Near")); bCine = false; bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D06.Turn.Obj.Bhima")));
	co_await Go(D6Bhima[0] - 1.2f, D6Bhima[1] + 3.2f, TEXT("Speak to Bhima"));
	bFollow = false; bControl = false; S->Speed = 0.f; V->WalkTo.Reset(); V->Dy = 0.f; V->SetPose("stand");
	V->Place(D6Bhima[0] + 1.8f, D6Bhima[1] + 3.6f, 0); Bh->Face(S->Pos.X, S->Pos.Y); S->Face(D6Bhima[0], D6Bhima[1]); V->Face(D6Bhima[0], D6Bhima[1]);
	if (Overlay) Overlay->SetObjective(TEXT(""));
	TwoShot(S, Bh, 3.8f, FVector2D(-1.f, -0.3f));
	Talk(S, TEXT("dhrishtadyumna"), Bh);
	for (const TCHAR* K : { TEXT("D06.Turn.Bhima.01"), TEXT("D06.Turn.Dhrishta.Found"), TEXT("D06.Turn.Bhima.02") }) co_await Say(K);
	Talk();
	TwoShot(Bh, V, 3.6f, FVector2D(0.3f, 1.f)); co_await Say(TEXT("D06.Turn.Visoka.05")); co_await Say(TEXT("D06.Turn.Bhima.03"));
	// the three of them, so the choice is made looking at both men
	{ const float G = Ground(D6Bhima[0], D6Bhima[1]); Shot(FVector(D6Bhima[0] - 3.6f, G + 1.7f, D6Bhima[1] + 7.4f), FVector(D6Bhima[0] + 0.8f, G + 1.1f, D6Bhima[1] + 1.6f), 40.f); }
	co_await Choose(Story.Text(TEXT("D06.Turn.Heading")), { TEXT("D06.Turn.Choice.Driver"), TEXT("D06.Turn.Choice.Bhima") });
	const bool bDriver = ChoiceIndex == 0;
	TwoShot(S, bDriver ? V : Bh, 3.6f, bDriver ? FVector2D(0.3f, 1.f) : FVector2D(-1.f, -0.3f));
	if (bDriver) for (const TCHAR* K : { TEXT("D06.Turn.Dhrishta.Driver"), TEXT("D06.Turn.Bhima.Driver"), TEXT("D06.Turn.Visoka.Driver") }) co_await Say(K);
	else for (const TCHAR* K : { TEXT("D06.Turn.Dhrishta.Bhima"), TEXT("D06.Turn.Visoka.Bhima"), TEXT("D06.Turn.Bhima.Bhima") }) co_await Say(K);
	co_await FadeTo(1.f, 1.4f); bCine = false; OnTick = nullptr;
	const FString Picked = bDriver ? TEXT("believed_driver") : TEXT("believed_bhima");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D06Close()
{
	ResetStage(); ClearDayProps(); Dusk(1.f); PlaceCar(3, 196, 0);
	D06Commander(12, 271);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D06.Close.Obj")));
	co_await IlaTalk(12, 271);
	const bool bDriver = Story.Value(TEXT("D06.Account")) == TEXT("believed_driver");
	for (const TCHAR* K : { TEXT("D06.Close.Ila.01"), bDriver ? TEXT("D06.Close.Ila.Driver") : TEXT("D06.Close.Ila.Bhima"), TEXT("D06.Close.Dhrishta.01"), TEXT("D06.Close.Ila.02") }) co_await Say(K);
	co_await FadeTo(1.f, 1.6f); bCine = false;
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}


// ---- Day 7: "A Teacher's Habit". Drona's count, learned at the butts in the morning (two low, a breath, one high), comes back on the field with one beat changed. ----
static const float D7Yard[2] = { -13, 232 }, D7Butt[2] = { -16, 225.8f }, D7Stand[2] = { 26, -4 }, D7DCar[2] = { 30, -44 }, D7SCar[2] = { 35.5f, -2 };

// Drona's car brought forward of its line with an escort, and Shankha's car on Arjuna's right hand with the old king driving it
void AKuruGameMode::D07Stage()
{
	if (Figures.Contains(TEXT("d7_dcar"))) return;
	const FLinearColor Shaft(0.2f, 0.12f, 0.06f), Dark(0.1f, 0.07f, 0.05f), BowC(0.16f, 0.09f, 0.04f);
	static const float Xs[] = { -1.32f, -0.44f, 0.44f, 1.32f };
	auto Ride = [this](AKuruFigure* H, float CarX, float CarZ) { H->Dy = Ground(CarX, CarZ) + 0.87f - Ground(H->Pos.X, H->Pos.Y); H->Apply(); };
	Spawn(TEXT("d7_dcar"), TEXT("chariot"), D7DCar[0], D7DCar[1], 0);
	for (int32 h = 0; h < 4; ++h) { AKuruFigure* Hs = Spawn(FString::Printf(TEXT("d7_dh%d"), h), TEXT("horse"), D7DCar[0] + Xs[h], D7DCar[1] + 3.f, 0, 0.92f); Hs->bHorse = true; Hs->Off = h * 0.31f; Hs->Sway = h * 1.9f; }
	AKuruFigure* Dr = Spawn(TEXT("drona"), TEXT("drona"), D7DCar[0] - 0.24f, D7DCar[1] - 0.42f, 0); Ride(Dr, D7DCar[0], D7DCar[1]); Dr->Give(1.5f, 0.016f, BowC); Dr->SetPose("bow");
	Flags.Add(TEXT("d7_drona"), Standard(D7DCar[0] + 1.6f, D7DCar[1] - 1, false, 6.5f, 2.2f));
	for (int32 i = 0; i < 8; ++i) { const float X = D7DCar[0] + (i < 4 ? -5 - i * 2.4f : 5 + (i - 4) * 2.4f), Z = D7DCar[1] + 4 + (i % 2) * 1.8f; AKuruFigure* H = Spawn(FString::Printf(TEXT("kuru%d"), i), TEXT("soldier"), X, Z, 0, 1.07f); H->Give(2.3f, 0.02f, Dark); H->SetPose("spear"); }
	Spawn(TEXT("d7_scar"), TEXT("chariot"), D7SCar[0], D7SCar[1], PI);
	for (int32 h = 1; h < 3; ++h) { AKuruFigure* Hs = Spawn(FString::Printf(TEXT("d7_sh%d"), h), TEXT("horse"), D7SCar[0] + Xs[h], D7SCar[1] - 3.f, PI, 0.92f); Hs->bHorse = true; Hs->Off = h * 0.31f; Hs->Sway = h * 1.9f; }
	AKuruFigure* Sh = Spawn(TEXT("shankha"), TEXT("shankha"), D7SCar[0] + 0.24f, D7SCar[1] + 0.42f, PI); Ride(Sh, D7SCar[0], D7SCar[1]); Sh->Give(1.5f, 0.016f, BowC); Sh->SetPose("bow");
	AKuruFigure* Vi = Spawn(TEXT("virata"), TEXT("virata"), D7SCar[0] - 0.3f, D7SCar[1] - 0.3f, PI); Ride(Vi, D7SCar[0], D7SCar[1]); Vi->SetPose("reins");
	for (int32 i = 0; i < 6; ++i) { AKuruFigure* H = Spawn(FString::Printf(TEXT("mat%d"), i), TEXT("soldier"), D7SCar[0] + 3 + (i % 3) * 2.2f, D7SCar[1] + 3 + (i > 2 ? 2 : 0), PI); H->Give(2.3f, 0.02f, Shaft); H->SetPose("spear"); }
}

// the butt: a straw target on a post at the edge of the yard, with shafts in it
void AKuruGameMode::D07ButtProps()
{
	if (bD7Butt) return; bD7Butt = true;
	const float G = Ground(D7Butt[0], D7Butt[1]);
	Prop(TEXT("Cylinder"), FVector(D7Butt[0], G + 0.55f, D7Butt[1]), FVector(0.12f, 0.12f, 1.1f), FLinearColor(0.16f, 0.1f, 0.05f));
	Prop(TEXT("Cylinder"), FVector(D7Butt[0], G + 1.25f, D7Butt[1]), FVector(0.95f, 0.95f, 0.22f), FLinearColor(0.55f, 0.42f, 0.2f));
	Prop(TEXT("Sphere"), FVector(D7Butt[0], G + 1.37f, D7Butt[1]), FVector(0.3f, 0.3f, 0.03f), FLinearColor(0.42f, 0.06f, 0.04f));
	for (int32 i = 0; i < 5; ++i) Prop(TEXT("Cylinder"), FVector(D7Butt[0] - 0.3f + i * 0.15f, G + 1.62f, D7Butt[1] + 0.2f - (i % 2) * 0.3f), FVector(0.014f, 0.014f, 0.55f), FLinearColor(0.75f, 0.66f, 0.45f));
}

FKuruTask AKuruGameMode::D07Open()
{
	ResetStage(); Dusk(0.3f); PlaceCar(3, 196, PI); D07ButtProps();
	AKuruFigure* S = Player; S->Place(D7Yard[0] + 9, D7Yard[1] + 16, PI); CamYaw = FMath::Atan2(D7Yard[0] - S->Pos.X, D7Yard[1] - S->Pos.Y); CamPitch = 0.12f;
	AKuruFigure* Sh = Spawn(TEXT("shankha"), TEXT("shankha"), D7Yard[0] - 3, D7Yard[1] + 1.5f, 0); Sh->Face(D7Butt[0], D7Butt[1]); Sh->Give(1.5f, 0.016f, FLinearColor(0.16f, 0.09f, 0.04f)); Sh->SetPose("bow");
	AKuruFigure* Gi = Spawn(TEXT("girika"), TEXT("girika"), D7Butt[0] + 1.6f, D7Butt[1] + 1.2f, 0); Gi->Face(D7Yard[0], D7Yard[1] + 4); Gi->SetPose("work");
	co_await FadeTo(0.f, 1.4f); bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D07.Open.Obj")));
	co_await Reach(D7Yard[0] - 1.2f, D7Yard[1] + 3.2f, Story.Text(TEXT("Action.Shankha")), 2.4f);
	bControl = false; S->Speed = 0.f; Sh->SetPose("stand"); Sh->Face(S->Pos.X, S->Pos.Y); S->Face(Sh->Pos.X, Sh->Pos.Y); TwoShot(S, Sh, 3.2f, FVector2D(0.3f, 1.f));
	Talk(S, TEXT("arjuna"), Sh);
	for (const TCHAR* K : { TEXT("D07.Open.Shankha.01"), TEXT("D07.Open.Arjuna.01"), TEXT("D07.Open.Shankha.02"), TEXT("D07.Open.Arjuna.02"), TEXT("D07.Open.Shankha.03") }) if (!Story.Text(K).IsEmpty()) co_await Say(K);
	Talk(); Gi->SetPose("stand"); Gi->Face(Sh->Pos.X, Sh->Pos.Y); TwoShot(Sh, Gi, 3.4f, FVector2D(0.3f, 1.f)); co_await Say(TEXT("D07.Open.Girika.01")); bCine = false;
	// Shankha takes Drona's place at nine paces with wrapped reeds; Arjuna stands where a pupil stood
	co_await FadeTo(1.f, 0.5f);
	S->Place(D7Yard[0] + 4.6f, D7Yard[1], 0); Sh->Place(D7Yard[0] - 4.6f, D7Yard[1], 0); S->Face(Sh->Pos.X, Sh->Pos.Y); Sh->Face(S->Pos.X, S->Pos.Y); Sh->SetPose("bow"); S->SetPose("bow");
	CamYaw = FMath::Atan2(Sh->Pos.X - S->Pos.X, Sh->Pos.Y - S->Pos.Y) + 0.35f; CamPitch = 0.12f;
	co_await FadeTo(0.f, 0.5f);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D07.Open.Obj.Drill")));
	co_await Say(TEXT("D07.Open.Shankha.Count"));
	USoundWave* Twang = KuruSfx(TEXT("Sfx_Twang")); USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum")); int32 N = 0;
	RivalRest = "bow";
	OnWindow = [this, S, Sh, Twang, Drum, N](const FString& Cue) mutable
	{
		if (Cue == TEXT("graded") || Cue == TEXT("loosed")) return;
		if (Twang) Sfx(Twang, 0.8f);
		const bool bHigh = Cue == TEXT("dhigh"); ++N;
		Loose(Sh->Head() - FVector(0, 0.35f, 0), FVector(S->Pos.X, Ground(S->Pos.X, S->Pos.Y) + (bHigh ? 1.6f : 0.7f), S->Pos.Y));
	};
	{ TFunction<void(const FString&)> Keep = OnWindow;
	  co_await Exchange({ TEXT("dlow"), TEXT("dlow"), TEXT("dhigh") }, { 1100.f, 700.f, 1700.f }, Sh);
	  OnWindow = Keep; RivalRest = "bow";
	  co_await Exchange({ TEXT("dlow"), TEXT("dlow"), TEXT("dhigh") }, { 1100.f, 700.f, 1700.f }, Sh); }
	Sh->SetPose("stand"); S->SetPose("stand"); bControl = false; TwoShot(S, Sh, 5.2f, FVector2D(0.3f, 1.f));
	Talk(S, TEXT("arjuna"), Sh);
	for (const TCHAR* K : { TEXT("D07.Open.Shankha.04"), TEXT("D07.Open.Arjuna.03"), TEXT("D07.Open.Shankha.05") }) co_await Say(K);
	Talk();
	Shot(FVector(D7Butt[0] + 2.6f, Ground(D7Butt[0], D7Butt[1]) + 1.5f, D7Butt[1] + 3.4f), FVector(D7Butt[0], Ground(D7Butt[0], D7Butt[1]) + 1.2f, D7Butt[1]), 34.f);
	co_await Say(TEXT("D07.Open.Girika.02")); co_await FadeTo(1.f, 1.2f); bCine = false;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D07Turn()
{
	ResetStage(); Dusk(0.f); D07Stage();
	AKuruFigure* Dr = Figures[TEXT("drona")]; AKuruFigure* Sh = Figures[TEXT("shankha")]; AKuruFigure* Vi = Figures[TEXT("virata")];
	PlaceCar(D7Stand[0] - 4, 70, PI); Mount(); CamPitch = 0.1f;
	co_await FadeTo(0.f, 1.2f);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D07.Turn.Obj")));
	{ FKuruTask Line = Say(TEXT("D07.Turn.Krishna.01")); Line.Start();
	  co_await DriveTo({ FVector2D(D7Stand[0] - 3, 40), FVector2D(D7Stand[0], 12), FVector2D(D7Stand[0], D7Stand[1]) }, 9.f);
	  co_await Until([&Line] { return Line.Done(); }); }
	AKuruFigure* Car = Figures[TEXT("chariot")];
	CamYaw = FMath::Atan2(D7DCar[0] - Car->Pos.X, D7DCar[1] - Car->Pos.Y); CamPitch = 0.04f;
	co_await Say(TEXT("D07.Turn.Arjuna.01")); co_await Say(TEXT("D07.Turn.Krishna.02"));
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D07.Turn.Obj.Stand")));
	USoundWave* Twang = KuruSfx(TEXT("Sfx_Twang")); USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum")); USoundWave* Conch = KuruSfx(TEXT("Sfx_Conch"));
	const FVector CarAt(Car->Pos.X, Ground(Car->Pos.X, Car->Pos.Y) + 1.4f, Car->Pos.Y);
	RivalRest = "bow"; int32 N = 0;
	OnWindow = [this, Dr, Twang, Drum, CarAt, N](const FString& Cue) mutable
	{
		if (Cue == TEXT("loosed")) return;
		if (Cue == TEXT("graded"))
		{
			// the third answer is the one that matters: read the breath and Arjuna's shaft goes back over Drona's head; answer the old count and the car takes it
			if (ExGrades.Num() == 3) { if (ExGrades[2] == 0) { if (Twang) Sfx(Twang, 1.f, 1.1f); Loose(Player->Head() - FVector(0, 0.3f, 0), Dr->Head() + FVector(0, 1.8f, 0)); } else { Shake = 0.6f; if (Drum) Sfx(Drum, 1.f, 0.7f); } }
			return;
		}
		if (Twang) Sfx(Twang, 0.9f);
		Loose(Dr->Head() - FVector(0, 0.35f, 0), CarAt - FVector(0, 0.5f, 0)); if (++N < 3) { Shake = 0.3f; if (Drum) Sfx(Drum, 0.7f, 0.8f); }
	};
	co_await Exchange({ TEXT("dlow"), TEXT("dlow"), TEXT("breath") }, { 1100.f, 700.f, 1700.f }, Dr);
	const bool bSeen = ExGrades.Num() >= 3 && ExGrades[2] == 0; bControl = false; Dr->SetPose("windup");
	if (bSeen) { co_await Say(TEXT("D07.Turn.Arjuna.Seen")); co_await Say(TEXT("D07.Turn.Krishna.Seen")); }
	else for (const TCHAR* K : { TEXT("D07.Turn.Krishna.Old"), TEXT("D07.Turn.Arjuna.Old"), TEXT("D07.Turn.Krishna.Old2") }) co_await Say(K);
	// the high one: the fourth shaft of the count goes to the next car
	{ const FVector H = Sh->Head(); Shot(FVector(Sh->Pos.X + 1.4f, H.Y + 0.1f, Sh->Pos.Y - 4.4f), FVector(Sh->Pos.X - 0.2f, H.Y - 0.4f, Sh->Pos.Y), 40.f); }
	co_await Wait(0.7f);
	Dr->SetPose("bow"); if (Twang) Sfx(Twang, 1.f); Loose(Dr->Head() - FVector(0, 0.35f, 0), Sh->Head() - FVector(0, 0.3f, 0)); co_await Wait(0.14f);
	Shake = 0.4f; if (Drum) Sfx(Drum, 0.9f, 0.7f); Sh->SetPose("brace"); Vi->SetPose("stand"); Vi->Face(Sh->Pos.X, Sh->Pos.Y); co_await Wait(0.55f);
	// he goes over the side rail; the old king gets down after him
	const float Bx = D7SCar[0] - 2.f, Bz = D7SCar[1] + 0.5f, Gy = Ground(Bx, Bz);
	KuruHeld(Sh, false); Sh->Dy = 0.f; Sh->Place(Bx, Bz, PI * 0.62f); Sh->SetPose("lie"); Vi->Face(Bx, Bz); Vi->SetPose("rail");
	Shot(FVector(Bx - 3.4f, Gy + 1.f, Bz + 2.4f), FVector(Bx - 0.9f, Gy + 0.55f, Bz - 0.3f), 36.f); co_await Wait(0.6f);
	if (Conch) Sfx(Conch, 0.9f, 0.6f);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D07.Turn.Obj.Cover")));
	co_await Say(TEXT("D07.Turn.Arjuna.02"));
	{ const FVector H = Dr->Head(); Shot(FVector(D7DCar[0] - 1.9f, H.Y + 0.35f, D7DCar[1] + 4.4f), FVector(Dr->Pos.X, H.Y - 0.05f, Dr->Pos.Y), 34.f); }
	for (const TCHAR* K : { TEXT("D07.Turn.Drona.01"), TEXT("D07.Turn.Arjuna.03"), TEXT("D07.Turn.Drona.02") }) co_await Say(K);
	Vi->Dy = -0.45f; Vi->Place(Bx - 0.9f, Bz - 0.9f, 0); Vi->Face(Bx, Bz); Vi->SetPose("slump");
	Shot(FVector(Bx - 3.6f, Gy + 1.f, Bz + 2.6f), FVector(Bx - 0.6f, Gy + 0.5f, Bz - 0.4f), 36.f); co_await Say(TEXT("D07.Turn.Krishna.03")); bCine = false;
	Player->SetPose("bow");
	for (int32 i = 0; i < 3; ++i) { if (Twang) Sfx(Twang, 0.9f, 1.1f); AKuruFigure* M = Figures[FString::Printf(TEXT("kuru%d"), i + 2)]; Loose(Player->Head() - FVector(0, 0.3f, 0), M->Head() - FVector(0, 0.4f, 0)); M->SetPose("lie"); KuruHeld(M, false); co_await Wait(0.5f); }
	co_await FadeTo(1.f, 1.6f); OnWindow = nullptr;
	const FString Picked = bSeen ? TEXT("recognised_change") : TEXT("answered_old_rhythm");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D07Close()
{
	ResetStage(); Dusk(1.f); PlaceCar(3, 196, 0); D07ButtProps();
	AKuruFigure* A = Figures[TEXT("arjuna")]; A->Dy = 0.f; A->SetPose("stand"); A->Place(D7Yard[0] + 9, D7Yard[1] + 14, PI);
	AKuruFigure* S = Spawn(TEXT("girika"), TEXT("girika"), D7Yard[0] + 5, D7Yard[1] + 9, 0); S->Face(D7Butt[0], D7Butt[1]);
	Player = S; bRiding = false; bMace = false; CamDist = 4.6f; CamYaw = FMath::Atan2(D7Butt[0] - S->Pos.X, D7Butt[1] - S->Pos.Y); CamPitch = 0.12f;
	const float G = Ground(D7Butt[0], D7Butt[1]);
	co_await FadeTo(0.f, 1.6f); bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D07.Close.Obj")));
	co_await Reach(D7Butt[0] + 0.3f, D7Butt[1] + 1.3f, Story.Text(TEXT("Action.Draw")), 1.8f);
	bControl = false; S->Speed = 0.f; S->Face(D7Butt[0], D7Butt[1]); S->SetPose("work");
	FrontShot(S, 1.85f, -2.1f, 32.f); co_await Say(TEXT("D07.Close.Girika.01"));
	A->Place(D7Butt[0] + 2.4f, D7Butt[1] + 3.6f, 0); A->Face(S->Pos.X, S->Pos.Y); S->SetPose("stand"); S->Face(A->Pos.X, A->Pos.Y);
	{ const FVector2D M = (S->Pos + A->Pos) * 0.5f; FVector2D D = A->Pos - S->Pos; D.Normalize(); Shot(FVector(M.X - D.Y * 3.3f, G + 1.4f, M.Y + D.X * 3.3f), FVector(M.X, G + 0.95f, M.Y), 44.f); }
	const bool bSeen = Story.Value(TEXT("D07.Rhythm")) == TEXT("recognised_change");
	Talk(A, TEXT("arjuna"), S);
	for (const TCHAR* K : { TEXT("D07.Close.Arjuna.01"), TEXT("D07.Close.Girika.02"), bSeen ? TEXT("D07.Close.Arjuna.Seen") : TEXT("D07.Close.Arjuna.Old"), TEXT("D07.Close.Girika.03"), TEXT("D07.Close.Arjuna.02"), TEXT("D07.Close.Girika.04") }) co_await Say(K);
	Talk();
	{ const FVector2D C((S->Pos.X + D7Butt[0]) * 0.5f, (S->Pos.Y + D7Butt[1]) * 0.5f); FVector2D D(S->Pos.X - D7Butt[0], S->Pos.Y - D7Butt[1]); D.Normalize(); Shot(FVector(C.X + D.X * 2.6f + D.Y * 2.2f, G + 1.4f, C.Y + D.Y * 2.6f - D.X * 2.2f), FVector(C.X, G + 0.95f, C.Y), 36.f); } co_await Say(TEXT("D07.Close.Arjuna.03")); co_await Wait(1.2f);
	co_await FadeTo(1.f, 1.8f); bCine = false;
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}


// ---- Day 8: "A Son of Two Worlds", played as Iravan, then as Manika. Alambusha's false ground: reeds stand where there were none, and the dry edge is never where it was last seen. ----
static const float D8Margin[2] = { 74, 44 }, D8Out[2] = { 66, 36 }, D8Field[2] = { 30, -22 }, D8Edges[3][2] = { { 44, -30 }, { 22, -44 }, { 36, -12 } }, D8Fall[2] = { 33, -24 };

AActor* AKuruGameMode::Reeds(float Cx, float Cz, float R, int32 N, int32 Seed)
{
	FRandomStream Rs(Seed);
	const float Cy = Ground(Cx, Cz);
	AActor* A = GetWorld()->SpawnActor<AActor>();
	auto* BankRoot = NewObject<USceneComponent>(A);
	A->SetRootComponent(BankRoot);
	BankRoot->RegisterComponent();
	A->SetActorLocation(ToUE(Cx, Cy, Cz));
	DayProps.Add(A);
	auto Cluster = [A, BankRoot](const TCHAR* Path)
	{
		auto* Instances = NewObject<UInstancedStaticMeshComponent>(A);
		Instances->SetupAttachment(BankRoot);
		Instances->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Path));
		Instances->SetMobility(EComponentMobility::Movable);
		Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Instances->RegisterComponent();
		return Instances;
	};
	auto* Rush = Cluster(TEXT("/Game/Kuru/Reeds/Rush.Rush"));
	auto* Flower = Cluster(TEXT("/Game/Kuru/Reeds/Bulrush.Bulrush"));
	for (int32 i = 0; i < N; ++i)
	{
		const float An = Rs.FRand() * 2.f * PI, D = FMath::Sqrt(Rs.FRand()) * R;
		const float X = FMath::Cos(An) * D, Z = FMath::Sin(An) * D;
		const FVector2D At(Cx + X, Cz + Z);
		// Leave the dry bank and the last meeting with Tura open.
		const float Margin = FMath::PointDistToSegment(FVector(At, 0),
			FVector(D8Margin[0], D8Margin[1], 0), FVector(D8Out[0], D8Out[1], 0));
		const float Bank = FVector2D::Distance(At, FVector2D(D8Edges[2][0], D8Edges[2][1]));
		const float Edge = FMath::Clamp(FMath::Min(Margin - 1.5f, Bank - 5.5f) / 2.f, 0.f, 1.f);
		if (Edge < .1f) continue;
		const float Height = Rs.FRandRange(.57f, 1.15f) * Edge;
		const FRotator Lean(Rs.FRandRange(-11.f, 11.f), Rs.FRand() * 360.f, Rs.FRandRange(-8.f, 8.f));
		auto* Plants = i % 4 ? Rush : Flower;
		Plants->AddInstance(FTransform(Lean, ToUE(X, Ground(At.X, At.Y) - Cy, Z), FVector(.95, .95, Height)));
	}
	return A;
}

AKuruFigure* AKuruGameMode::D08Iravan(float X, float Z)
{
	AKuruFigure* S = Figures.Contains(TEXT("iravan")) ? Figures[TEXT("iravan")].Get() : Spawn(TEXT("iravan"), TEXT("iravan"), X, Z, 0);
	S->Dy = 0.f; S->Place(X, Z, PI); S->SetPose("stand"); S->Dress(TEXT("Cast_Upper"), 0x1f5a52); S->Dress(TEXT("Cast_Lower"), 0xe2d8c0); S->Dress(TEXT("Cast_Wrap"), 0xc9a23a);
	if (AKuruFigure* A = Figures[TEXT("arjuna")]) { A->Dy = 0.f; A->SetPose("stand"); A->Place(1.5f, 199, 0); }
	Player = S; bRiding = false; bMace = false; CamDist = 4.8f;
	return S;
}

FKuruTask AKuruGameMode::D08Open()
{
	ResetStage(); Dusk(0.35f); PlaceCar(3, 196, PI);
	Prop(TEXT("Cylinder"), FVector(D8Margin[0] + 3, Ground(D8Margin[0] + 3, D8Margin[1] + 2) + 0.04f, D8Margin[1] + 2), FVector(18.f, 11.f, 0.02f), FLinearColor(0.03f, 0.055f, 0.05f));
	Reeds(D8Margin[0] + 3, D8Margin[1] + 2, 12, 1500, 3); Reeds(D8Margin[0] - 9, D8Margin[1] + 4, 5, 260, 9);
	AKuruFigure* S = D08Iravan(D8Margin[0] - 1, D8Margin[1] + 1); S->Face(D8Out[0], D8Out[1]); CamYaw = FMath::Atan2(D8Out[0] - S->Pos.X, D8Out[1] - S->Pos.Y); CamPitch = 0.12f;
	AKuruFigure* M = Spawn(TEXT("manika"), TEXT("manika"), D8Out[0] - 2.f, D8Out[1] - 2.5f, 0); M->Dress(TEXT("Cast_Upper"), 0x3a5a4a); M->Dress(TEXT("Cast_Lower"), 0x8a9a80); M->Dress(TEXT("Cast_Wrap"), 0x2a3a34); M->Face(D8Margin[0], D8Margin[1]);
	AKuruFigure* Tu = Spawn(TEXT("tura"), TEXT("man"), D8Out[0] - 14, D8Out[1] - 10, 0); Tu->Dress(TEXT("Cast_Upper"), 0x1f5a52); Tu->Dress(TEXT("Cast_Lower"), 0xcbb890); Tu->Dress(TEXT("Cast_Wrap"), 0x2a3a34); Tu->Face(D8Out[0], D8Out[1]);
	co_await FadeTo(0.f, 1.6f); bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D08.Open.Obj")));
	co_await Reach(D8Out[0] - 1.1f, D8Out[1] - 1.3f, Story.Text(TEXT("Action.Manika")));
	bControl = false; S->Speed = 0.f; S->Face(M->Pos.X, M->Pos.Y); M->Face(S->Pos.X, S->Pos.Y); TwoShot(S, M, 3.2f, FVector2D(-0.3f, -1.f));
	for (const TCHAR* K : { TEXT("D08.Open.Manika.01"), TEXT("D08.Open.Iravan.01"), TEXT("D08.Open.Manika.02"), TEXT("D08.Open.Iravan.02"), TEXT("D08.Open.Manika.03"), TEXT("D08.Open.Iravan.03"), TEXT("D08.Open.Manika.04") }) co_await Say(K);
	bCine = false; Tu->WalkTo = FVector2D(D8Out[0] - 1.6f, D8Out[1] - 0.6f); Tu->WalkSpeed = 3.2f;
	co_await Until([Tu] { return !Tu->WalkTo.IsSet(); });
	Tu->Face(S->Pos.X, S->Pos.Y); S->Face(Tu->Pos.X, Tu->Pos.Y); TwoShot(S, Tu, 3.4f, FVector2D(0.3f, 1.f));
	co_await Say(TEXT("D08.Open.Tura.01")); co_await Say(TEXT("D08.Open.Iravan.04"));
	M->Face(S->Pos.X, S->Pos.Y); TwoShot(M, S, 3.2f, FVector2D(-0.3f, -1.f)); co_await Say(TEXT("D08.Open.Manika.05"));
	co_await FadeTo(1.f, 1.2f); bCine = false;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D08Turn()
{
	ResetStage(); ClearDayProps(); Dusk(0.f);
	AKuruFigure* S = D08Iravan(D8Field[0], D8Field[1]); CamYaw = PI; CamPitch = 0.12f;
	AKuruFigure* Tu = Spawn(TEXT("tura"), TEXT("man"), D8Field[0] + 2, D8Field[1] + 1.4f, 0); Tu->Dress(TEXT("Cast_Upper"), 0x1f5a52); Tu->Dress(TEXT("Cast_Lower"), 0xcbb890); Tu->Dress(TEXT("Cast_Wrap"), 0x2a3a34); Tu->Face(D8Field[0], D8Field[1]);
	for (int32 i = 0; i < 6; ++i) { const float A = i * 1.3f + 0.4f, X = D8Field[0] + FMath::Cos(A) * (5 + i * 1.7f), Z = D8Field[1] - 4 + FMath::Sin(A) * (4 + i); AKuruFigure* H = Spawn(FString::Printf(TEXT("sub%d"), i), TEXT("soldier"), X, Z, A * 3, 1.07f); H->SetPose("lie"); }
	co_await FadeTo(0.f, 1.2f);
	bControl = false; S->Face(Tu->Pos.X, Tu->Pos.Y); TwoShot(S, Tu, 3.4f, FVector2D(0.3f, 1.f)); co_await Say(TEXT("D08.Turn.Tura.01"));
	// Iravan sees the sun redden before the field changes beneath him.
	if (SunLight) { SunLight->SetLightColor(FLinearColor(1.f, .18f, .08f)); SunBase = 7.6f; SunLight->SetIntensity(SunBase); }
	if (SkyFill) { SkyBase = .94f; SkyFill->SetIntensity(SkyBase); SkyFill->SetLightColor(FLinearColor(.91f, .75f, .83f)); }
	if (FogC) FogC->SetFogInscatteringColor(FLinearColor(.54f, .145f, .092f));
	USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum")); USoundWave* Conch = KuruSfx(TEXT("Sfx_Conch")); USoundWave* Bell = KuruSfx(TEXT("Sfx_Bell"));
	if (Conch) Sfx(Conch, 0.5f, 0.45f);
	TArray<AActor*> Ring; for (int32 i = 0; i < 7; ++i) { const float A = i / 7.f * 6.283f; AActor* F = Reeds(D8Field[0] + FMath::Cos(A) * 13, D8Field[1] + FMath::Sin(A) * 13, 9, 420, 20 + i); F->SetActorScale3D(FVector(1, 1, 0.01f)); Ring.Add(F); }
	{ float K = 0.f; OnTick = [Ring, K](float Dt) mutable { if (K >= 1.f) return; K = FMath::Min(1.f, K + Dt / 3.f); for (AActor* F : Ring) if (IsValid(F)) F->SetActorScale3D(FVector(1, 1, FMath::Max(0.01f, K))); }; }
	for (const TCHAR* K : { TEXT("D08.Turn.Iravan.01"), TEXT("D08.Turn.Tura.02"), TEXT("D08.Turn.Iravan.02"), TEXT("D08.Turn.Tura.03") }) co_await Say(K);
	bCine = false; OnTick = nullptr; for (AActor* F : Ring) F->SetActorScale3D(FVector(1, 1, 1));
	AKuruFigure* Al = Spawn(TEXT("alambusha"), TEXT("alambusha"), D8Field[0] - 3, D8Field[1] - 11, 0, 1.22f); Al->Face(S->Pos.X, S->Pos.Y); Al->Give(1.35f, 0.04f, FLinearColor(0.05f, 0.04f, 0.035f)); Al->Dress(TEXT("Cast_Lower"), 0x2a2228); Al->Dress(TEXT("Cast_Wrap"), 0x4a1a4a); Al->Dress(TEXT("Cast_Leather"), 0x1a1414); Al->Dress(TEXT("Eye"), 0xff5a1a, 6.f);
	// two echoes of him that stand where he is not
	AKuruFigure* Echo[2]; for (int32 i = 0; i < 2; ++i) { Echo[i] = Spawn(FString::Printf(TEXT("alam_echo%d"), i), TEXT("alambusha"), D8Field[0], D8Field[1] - 30, 0, 1.22f); Echo[i]->Give(1.35f, 0.04f, FLinearColor(0.05f, 0.04f, 0.035f)); Echo[i]->Dress(TEXT("Cast_Lower"), 0x2a2228); Echo[i]->Dress(TEXT("Cast_Wrap"), 0x4a1a4a); Echo[i]->Dress(TEXT("Cast_Leather"), 0x1a1414); Echo[i]->Dress(TEXT("Eye"), 0xff5a1a, 6.f); Echo[i]->SetActorHiddenInGame(true); }
	// seen from above the reed tops, so the stems do not stand between the lens and the two of them
	auto Over = [&](AKuruFigure* P, AKuruFigure* Q) { const FVector2D M = (P->Pos + Q->Pos) * 0.5f; FVector2D D = Q->Pos - P->Pos; D.Normalize(); const FVector2D Sd(-D.Y, D.X); const float Gm = Ground(M.X, M.Y); Shot(FVector(M.X + Sd.X * 5.2f, Gm + 3.3f, M.Y + Sd.Y * 5.2f), FVector(M.X, Gm + 1.25f, M.Y), 44.f); };
	Al->Place(S->Pos.X - 2.f, S->Pos.Y - 4.f, 0); Al->Face(S->Pos.X, S->Pos.Y); S->Face(Al->Pos.X, Al->Pos.Y); Over(S, Al);
	for (const TCHAR* K : { TEXT("D08.Turn.Alambusha.01"), TEXT("D08.Turn.Iravan.03"), TEXT("D08.Turn.Alambusha.02") }) co_await Say(K);
	bCine = false; Al->SetActorHiddenInGame(true); co_await Say(TEXT("D08.Turn.Iravan.04"));
	// Tura is on dry ground, but each time the edge is nearly reached it is somewhere else
	bControl = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D08.Turn.Obj")));
	for (int32 i = 0; i < 3; ++i)
	{
		const float Ex = D8Edges[i][0], Ez = D8Edges[i][1]; Tu->Place(Ex, Ez, 0); Tu->Face(S->Pos.X, S->Pos.Y); Tu->SetPose(i == 2 ? "stand" : "point");
		if (i < 2) { co_await Reach(Ex, Ez, FString(), 7.f); Shake = 0.25f; if (Bell) Sfx(Bell, 0.6f, 0.6f - i * 0.1f); co_await FadeTo(0.6f, 0.15f); Ring[i * 2]->SetActorLocation(ToUE(Ex, Ground(Ex, Ez), Ez)); co_await FadeTo(0.f, 0.5f); }
		else co_await Reach(Ex + 1.2f, Ez + 1.2f, Story.Text(TEXT("Action.Tura")));
	}
	bControl = false; S->Speed = 0.f; S->Face(Tu->Pos.X, Tu->Pos.Y); Tu->Face(S->Pos.X, S->Pos.Y); TwoShot(S, Tu, 3.2f, FVector2D(0.3f, 1.f));
	if (Overlay) Overlay->SetObjective(TEXT(""));
	co_await Choose(Story.Text(TEXT("D08.Turn.Obj.Word")), { TEXT("D08.Turn.Choice.Pass"), TEXT("D08.Turn.Choice.Sign") });
	const bool bPass = ChoiceIndex == 0;
	if (bPass) { co_await Say(TEXT("D08.Turn.Iravan.Pass")); co_await Say(TEXT("D08.Turn.Tura.Pass")); bCine = false; Tu->SetPose("stand"); Tu->WalkTo = FVector2D(Tu->Pos.X + 30, Tu->Pos.Y + 50); Tu->WalkSpeed = 4.6f; }
	else
	{
		co_await Say(TEXT("D08.Turn.Iravan.Sign")); S->SetPose("work"); co_await Wait(0.9f);
		const float Rx = S->Pos.X + 0.7f, Rz = S->Pos.Y + 0.5f, Ry = Ground(Rx, Rz);
		PlaceScenery(Scenery(TEXT("Crossing"), TEXT("Reeds")), FVector(Rx, Ry, Rz), 35.f, FVector(1, 1, .82));
		S->SetPose("stand"); Shot(FVector(Rx + 2.1f, Ry + 1.1f, Rz + 2.6f), FVector(Rx, Ry + 0.72f, Rz), 44.f); co_await Say(TEXT("D08.Turn.Iravan.Sign2")); bCine = false;
		Tu->WalkTo = FVector2D(Tu->Pos.X + 4.f, Tu->Pos.Y + 2.f);
		Tu->WalkSpeed = 1.65f;
	}
	// Alambusha: the fight cannot be won; the source fixes how it ends
	Al->SetActorHiddenInGame(false); Al->Place(S->Pos.X - 2.5f, S->Pos.Y - 4.5f, 0); Al->Face(S->Pos.X, S->Pos.Y); S->Face(Al->Pos.X, Al->Pos.Y); Over(S, Al);
	for (const TCHAR* K : { TEXT("D08.Turn.Alambusha.03"), TEXT("D08.Turn.Iravan.05"), TEXT("D08.Turn.Alambusha.04") }) co_await Say(K);
	bCine = false; for (AKuruFigure* H : Echo) H->SetActorHiddenInGame(false);
	{ AKuruFigure* E0 = Echo[0]; AKuruFigure* E1 = Echo[1]; float T = 0.f;
	  OnTick = [S, Al, E0, E1, T](float Dt) mutable { T += Dt; int32 i = 0; for (AKuruFigure* H : { E0, E1 }) { const float A = T * 0.5f + i * 2.6f + FMath::Sin(T * 0.9f + i) * 0.6f, R = 4.2f + FMath::Sin(T * 0.7f + i * 2) * 1.2f; H->Place(S->Pos.X + FMath::Sin(A) * R, S->Pos.Y + FMath::Cos(A) * R, 0); H->Face(S->Pos.X, S->Pos.Y); H->SetPose(Al->PoseName); ++i; } }; }
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D08.Turn.Obj.Fight")));
	CamYaw = FMath::Atan2(Al->Pos.X - S->Pos.X, Al->Pos.Y - S->Pos.Y) + 0.4f; RivalRest = "stand";
	co_await Exchange({ TEXT("mhigh"), TEXT("msweep"), TEXT("mhigh") }, { 1000.f, 800.f, 650.f }, Al);
	if (Overlay) Overlay->SetObjective(TEXT(""));
	// he is not where he is seen
	OnTick = nullptr; for (AKuruFigure* H : Echo) H->SetActorHiddenInGame(true); bControl = false;
	const float Sx = S->Pos.X, Sz = S->Pos.Y, Sy = Ground(Sx, Sz);
	Al->Place(Sx + 0.4f, Sz + 1.5f, 0); Al->Face(Sx, Sz); Al->SetPose("windup");
	FKuruTask Cry = Say(TEXT("D08.Turn.Tura.04")); Cry.Start();
	Shot(FVector(Sx + 4.9f, Sy + 1.65f, Sz - 3.2f), FVector(Sx, Sy + Al->Height * .54f, Sz + .65f), 40.f); co_await Wait(0.8f);
	Al->SetPose("strike"); co_await Wait(0.22f); if (Drum) Sfx(Drum, 1.f, 0.6f); Shake = 0.7f; S->SetPose("slump"); co_await Wait(0.7f);
	Al->SetPose("stand"); Al->Place(Sx + 1.3f, Sz + 2.6f, 0); Al->Face(Sx, Sz); S->YawRad = PI * 0.6f; S->SetPose("lie"); S->Apply();
	if (Conch) Sfx(Conch, 0.8f, 0.55f);
	Shot(FVector(Sx - 4.1f, Sy + 1.1f, Sz - 2.7f), FVector(Sx + .3f, Sy + 1.18f, Sz + .6f), 40.f);
	co_await Until([&Cry] { return Cry.Done(); }); co_await Wait(1.4f);
	co_await FadeTo(1.f, 1.8f); bCine = false;
	const FString Picked = bPass ? TEXT("message_passed") : TEXT("sign_left");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D08Close()
{
	const bool bPass = Story.Value(TEXT("D08.Message")) == TEXT("message_passed");
	ResetStage(); ClearDayProps(); SetNight(0.f); Dusk(1.f);
	if (AKuruFigure* A = Figures[TEXT("arjuna")]) { A->Dy = 0.f; A->SetPose("stand"); A->Place(1.5f, 199, 0); }
	// the field emptying at dusk: both hosts drawn back, and what the day left on the ground between them
	const FLinearColor Shaft(0.2f, 0.12f, 0.06f), Dark(0.1f, 0.07f, 0.05f);
	for (int32 r = 0; r < 2; ++r) for (int32 i = 0; i < 22; ++i) { AKuruFigure* H = Spawn(FString::Printf(TEXT("d8p%d_%d"), r, i), TEXT("soldier"), -6 + i * 3.6f, 22 + r * 2.2f + (i % 2) * 0.5f, 0); H->Give(2.3f, 0.02f, Shaft); H->SetPose(i % 3 ? "spear" : "stand"); H->WalkTo = FVector2D(H->Pos.X, H->Pos.Y + 60); H->WalkSpeed = 0.9f + (i % 4) * 0.12f; }
	for (int32 r = 0; r < 2; ++r) for (int32 i = 0; i < 22; ++i) { AKuruFigure* H = Spawn(FString::Printf(TEXT("d8k%d_%d"), r, i), TEXT("soldier"), -8 + i * 3.8f, -62 - r * 2.4f - (i % 2) * 0.5f, PI, 1.07f); H->Give(2.3f, 0.02f, Dark); H->SetPose("spear"); H->WalkTo = FVector2D(H->Pos.X, H->Pos.Y - 60); H->WalkSpeed = 0.8f + (i % 3) * 0.15f; }
	static const float Carts[4][3] = { { 40, -14, 46 }, { 24, -20, 150 }, { 46, -30, 235 }, { 30, -6, 97 } };
	for (const auto& C : Carts)
		if (auto* Cart = PlaceCart(GetWorld(), C[0], C[1], -C[2], false)) DayProps.Add(Cart);
	static const float Dead[6][4] = { { 37, -17, 0.5f, 0 }, { 29, -27, 2.2f, 1 }, { 41, -25, 4.4f, 1 }, { 26, -15, 1.0f, 0 }, { 36, -33, 3.1f, 1 }, { 45, -19, 5.3f, 0 } };
	for (int32 i = 0; i < 6; ++i) { AKuruFigure* H = Spawn(FString::Printf(TEXT("f8d%d"), i), TEXT("soldier"), Dead[i][0], Dead[i][1], Dead[i][2], Dead[i][3] > 0 ? 1.07f : 1.f); H->SetPose("lie"); }
	AKuruFigure* S = Spawn(TEXT("manika"), TEXT("manika"), D8Fall[0] + 10, D8Fall[1] + 16, 0); S->Dress(TEXT("Cast_Upper"), 0x3a5a4a); S->Dress(TEXT("Cast_Lower"), 0x8a9a80); S->Dress(TEXT("Cast_Wrap"), 0x2a3a34); S->Face(D8Fall[0], D8Fall[1]);
	Player = S; bRiding = false; bMace = false; CamDist = 4.8f; CamYaw = FMath::Atan2(D8Fall[0] - S->Pos.X, D8Fall[1] - S->Pos.Y); CamPitch = 0.12f;
	AKuruFigure* Tu = Spawn(TEXT("tura"), TEXT("man"), D8Fall[0] + 1.6f, D8Fall[1] + 1.2f, 0); Tu->Dress(TEXT("Cast_Upper"), 0x1f5a52); Tu->Dress(TEXT("Cast_Lower"), 0xcbb890); Tu->Dress(TEXT("Cast_Wrap"), 0x2a3a34); Tu->Face(D8Fall[0], D8Fall[1]); Tu->SetPose("slump");
	const float Rx = D8Fall[0] - 0.8f, Rz = D8Fall[1] + 0.4f, Ry = Ground(Rx, Rz);
	if (!bPass) PlaceScenery(Scenery(TEXT("Crossing"), TEXT("Reeds")), FVector(Rx, Ry, Rz), 35.f, FVector(1, 1, .82));
	co_await FadeTo(0.f, 1.6f); bControl = true;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D08.Close.Obj")));
	FKuruTask Line = Say(TEXT("D08.Close.Manika.01")); Line.Start();
	co_await Reach(D8Fall[0] + 2.6f, D8Fall[1] + 2.6f, Story.Text(TEXT("Action.Tura")));
	co_await Until([&Line] { return Line.Done(); });
	bControl = false; S->Speed = 0.f; Tu->SetPose("stand"); Tu->Face(S->Pos.X, S->Pos.Y); S->Face(Tu->Pos.X, Tu->Pos.Y); TwoShot(S, Tu, 3.2f, FVector2D(0.3f, 1.f));
	for (const TCHAR* K : { TEXT("D08.Close.Tura.01"), TEXT("D08.Close.Manika.02"), bPass ? TEXT("D08.Close.Tura.Pass") : TEXT("D08.Close.Tura.Sign"), bPass ? TEXT("D08.Close.Manika.Pass") : TEXT("D08.Close.Manika.Sign") }) co_await Say(K);
	if (!bPass) Shot(FVector(Rx + 2.2f, Ry + 1.0f, Rz + 3.1f), FVector(Rx, Ry + 0.72f, Rz), 42.f);
	co_await Say(TEXT("D08.Close.Manika.03")); co_await Say(TEXT("D08.Close.Manika.04")); co_await Wait(1.f);
	co_await FadeTo(1.f, 1.8f); bCine = false;
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}


// ---- Day 9: "The Vow Strains". Krishna walks at Bhishma with the whip and is held at the tenth step; at night five walk to Bhishma's lamp and nobody leads. ----
static const float D9Stand[2] = { -5, -4 }, D9Car[2] = { 0, -46 }, D9PathA[2] = { -6, -70 }, D9Lamp[2] = { -6, -134 };

// the field: Bhishma on his car under the palm, his guard in front
AKuruFigure* AKuruGameMode::D09Field()
{
	const FLinearColor Dark(0.1f, 0.07f, 0.05f);
	static const float Xs[] = { -1.32f, -0.44f, 0.44f, 1.32f };
	Spawn(TEXT("d9_car"), TEXT("chariot"), D9Car[0], D9Car[1], 0);
	for (int32 h = 0; h < 4; ++h) { AKuruFigure* Hs = Spawn(FString::Printf(TEXT("d9_h%d"), h), TEXT("horse"), D9Car[0] + Xs[h], D9Car[1] + 3.f, 0, 0.92f); Hs->bHorse = true; Hs->Off = h * 0.31f; Hs->Sway = h * 1.9f; }
	AKuruFigure* Bh = Spawn(TEXT("bhishma"), TEXT("elder"), D9Car[0] - 0.24f, D9Car[1] - 0.42f, 0); Bh->Dy = Ground(D9Car[0], D9Car[1]) + 0.87f - Ground(Bh->Pos.X, Bh->Pos.Y); Bh->Give(1.5f, 0.016f, FLinearColor(0.16f, 0.09f, 0.04f)); Bh->SetPose("bow"); Bh->Apply();
	Flags.Add(TEXT("d9_palm"), Standard(D9Car[0] + 1.6f, D9Car[1] - 1, false, 6.5f, 2.2f));
	for (int32 i = 0; i < 8; ++i) { const float X = D9Car[0] + (i < 4 ? -5 - i * 2.4f : 5 + (i - 4) * 2.4f), Z = D9Car[1] + 4 + (i % 2) * 1.8f; AKuruFigure* H = Spawn(FString::Printf(TEXT("kuru%d"), i), TEXT("soldier"), X, Z, 0, 1.07f); H->Give(2.3f, 0.02f, Dark); H->SetPose("spear"); }
	for (int32 r = 0; r < 3; ++r) for (int32 i = 0; i < 16; ++i) { AKuruFigure* H = Spawn(FString::Printf(TEXT("d9k%d_%d"), r, i), TEXT("soldier"), -30 + i * 4.f + (r % 2) * 1.6f, D9Car[1] - 8 - r * 2.6f, 0, 1.07f); H->Give(2.3f, 0.02f, Dark); H->SetPose("spear"); }
	return Bh;
}

// the night: an unlit path, Bhishma seated by one lamp before his tent, and five who keep abreast
AKuruFigure* AKuruGameMode::D09Night(bool bBack)
{
	ResetStage(); ClearDayProps(); SetNight(1.f);
	if (SunLight) { SunLight->SetLightColor(FLinearColor(0.45f, 0.56f, 1.f)); SunBase = 0.3f; SunLight->SetIntensity(SunBase); }
	if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true);
	if (SkyFill) { SkyBase = 0.14f; SkyFill->SetIntensity(SkyBase); SkyFill->SetLightColor(FLinearColor(0.55f, 0.68f, 1.f)); }
	const float Lx = D9Lamp[0], Lz = D9Lamp[1], Ly = Ground(Lx, Lz);
	const FLinearColor Cloth(0.26f, 0.22f, 0.15f), Brass(0.45f, 0.3f, 0.1f), Wood(0.1f, 0.06f, 0.035f);
	Prop(TEXT("Cylinder"), FVector(Lx, Ly + 1.1f, Lz - 5.5f), FVector(7.f, 7.f, 2.2f), Cloth); Prop(TEXT("Cone"), FVector(Lx, Ly + 3.4f, Lz - 5.5f), FVector(7.8f, 7.8f, 2.4f), Cloth * 0.9f);
	Prop(TEXT("Cylinder"), FVector(Lx, Ly + 5.2f, Lz - 5.5f), FVector(0.1f, 0.1f, 1.4f), Wood); Prop(TEXT("Cube"), FVector(Lx + 0.55f, Ly + 5.6f, Lz - 5.5f), FVector(1.1f, 0.02f, 0.5f), FLinearColor(0.7f, 0.72f, 0.76f));
	Prop(TEXT("Cube"), FVector(Lx, Ly + 0.21f, Lz - 1.2f), FVector(1.1f, 0.7f, 0.42f), Wood * 1.4f);
	Prop(TEXT("Cylinder"), FVector(Lx + 1.3f, Ly + 0.62f, Lz - 0.6f), FVector(0.07f, 0.07f, 1.25f), Brass); Prop(TEXT("Cone"), FVector(Lx + 1.3f, Ly + 0.08f, Lz - 0.6f), FVector(0.4f, 0.4f, 0.16f), Brass); Prop(TEXT("Sphere"), FVector(Lx + 1.3f, Ly + 1.3f, Lz - 0.6f), FVector(0.28f, 0.28f, 0.12f), Brass);
	Prop(TEXT("Sphere"), FVector(Lx + 1.3f, Ly + 1.42f, Lz - 0.6f), FVector(0.06f, 0.06f, 0.13f), FLinearColor(140.f, 70.f, 14.f));
	auto Light = [this](FVector At, float Lumens, FLinearColor C, float Radius) { AActor* A = GetWorld()->SpawnActor<AActor>(ToUE(At.X, At.Y, At.Z), FRotator::ZeroRotator); UPointLightComponent* L = NewObject<UPointLightComponent>(A); A->SetRootComponent(L); L->RegisterComponent(); L->SetMobility(EComponentMobility::Movable); L->SetWorldLocation(ToUE(At.X, At.Y, At.Z)); L->SetIntensity(Lumens); L->SetLightColor(C); L->SetAttenuationRadius(Radius); DayProps.Add(A); return A; };
	Light(FVector(Lx + 1.3f, Ly + 1.6f, Lz - 0.6f), 11000.f, FLinearColor(1.f, 0.6f, 0.26f), 3200.f);
	// moonlight on the walkers: the path has no lamp, but five men under a moon are not black shapes
	if (UPointLightComponent* L = Cast<UPointLightComponent>(Light(FVector(Lx + 0.4f, Ly + 2.1f, Lz + 2.4f), 5200.f, FLinearColor(1.f, 0.62f, 0.3f), 1000.f)->GetRootComponent())) L->SetCastShadows(false);
	D9Moon = Light(FVector(D9PathA[0], Ly + 6.5f, D9PathA[1]), 60000.f, FLinearColor(0.6f, 0.7f, 1.f), 2600.f); if (UPointLightComponent* L = Cast<UPointLightComponent>(D9Moon->GetRootComponent())) L->SetCastShadows(false);
	AKuruFigure* Bh = Spawn(TEXT("bhishma"), TEXT("elder"), Lx, Lz - 1.05f, 0); Bh->SetPose("sit"); Bh->Dy = -0.08f; Bh->Apply();
	const float Dir = bBack ? 1.f : -1.f, Z0 = bBack ? D9Lamp[1] + 4.6f : D9PathA[1], X0 = D9PathA[0];
	AKuruFigure* A = Figures[TEXT("arjuna")]; Player = A; bRiding = false; A->Dy = 0.f; A->Place(X0, Z0, bBack ? 0 : PI); A->SetPose("stand"); KuruHeld(A, false);
	AKuruFigure* Kr = Figures[TEXT("krishna")]; bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(X0 + 4.2f, Z0, bBack ? 0 : PI); Kr->SetPose("stand"); KuruHeld(Kr, false);
	PlaceCar(3, 196, PI); bRiding = false; A->Dy = 0.f; A->Place(X0, Z0, bBack ? 0 : PI); A->SetPose("stand");
	D9Line.Reset(); D9Off.Reset();
	const struct { const TCHAR* Id; const TCHAR* Asset; float Off; } Men[] = { { TEXT("yudhishthira"), TEXT("yudhishthira"), -1.4f }, { TEXT("bhima"), TEXT("bhima"), -2.9f }, { TEXT("nakula"), TEXT("nakula"), 1.4f }, { TEXT("sahadeva"), TEXT("nakula"), 2.8f } };
	for (const auto& Mn : Men) { AKuruFigure* H = Spawn(Mn.Id, Mn.Asset, X0 + Mn.Off, Z0, bBack ? 0 : PI); H->SetPose("stand"); D9Line.Add(H); D9Off.Add(Mn.Off); }
	D9Line.Add(Kr); D9Off.Add(4.2f);
	CamDist = 5.2f; CamYaw = bBack ? 0.f : PI; CamPitch = 0.14f;
	return Bh;
}

// nobody leads: the line moves only while the player does, and each man keeps level with him
FKuruTask AKuruGameMode::D09Abreast(float ToZ, float Dir, const TCHAR* HaltLine)
{
	Nav = FVector2D(D9PathA[0], ToZ); float Still = 0.f, Last = Time; bool bTold = false; TOptional<FKuruTask> Halt;
	co_await Until([&]
	{
		const float Dt = Time - Last; Last = Time; const FVector2D P = Player->Pos; const bool bMoving = Player->Speed > 0.3f; Still = bMoving ? 0.f : Still + Dt;
		for (int32 i = 0; i < D9Line.Num(); ++i)
		{
			AKuruFigure* H = D9Line[i]; const FVector2D T(P.X + D9Off[i], P.Y + Dir * 0.3f); const float Gap = FVector2D::Distance(T, H->Pos);
			if (Gap > 0.35f && (bMoving || Gap > 1.2f)) { H->WalkTo = T; H->WalkSpeed = FMath::Min(3.2f, 1.2f + Gap); } else { H->WalkTo.Reset(); H->Speed = 0.f; H->Face(H->Pos.X, H->Pos.Y + Dir * 40); }
		}
		if (D9Moon.IsValid()) D9Moon->SetActorLocation(ToUE(P.X - 3, Ground(P.X, P.Y) + 6.5f, P.Y - Dir * 5));
		if (!bTold && HaltLine && Still > 2.5f && FMath::Abs(P.Y - ToZ) > 12.f) { bTold = true; Halt.Emplace(Say(HaltLine)); Halt->Start(); }
		return (P.Y - ToZ) * Dir > -1.2f;
	});
	if (Halt) co_await Until([&Halt] { return Halt->Done(); });
	Nav.Reset(); for (AKuruFigure* H : D9Line) { H->WalkTo.Reset(); H->Speed = 0.f; }
}

FKuruTask AKuruGameMode::D09Open()
{
	ResetStage(); ClearDayProps(); Dusk(0.f); AKuruFigure* Bh = D09Field();
	AKuruFigure* Kr = Figures[TEXT("krishna")]; AKuruFigure* Car = Figures[TEXT("chariot")];
	PlaceCar(D9Stand[0], D9Stand[1], PI); Mount(); CamPitch = 0.1f;
	co_await FadeTo(0.f, 1.2f);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D09.Open.Obj")));
	bControl = false;
	// the two of them on the car, from ahead of the team
	{ const float G = Ground(D9Stand[0], D9Stand[1]); Shot(FVector(D9Stand[0] + 3.6f, G + 2.4f, D9Stand[1] - 3.2f), FVector(D9Stand[0], G + 2.0f, D9Stand[1] + 0.6f), 34.f); }
	for (const TCHAR* K : { TEXT("D09.Open.Krishna.01"), TEXT("D09.Open.Arjuna.01"), TEXT("D09.Open.Krishna.02"), TEXT("D09.Open.Arjuna.02"), TEXT("D09.Open.Krishna.03") }) co_await Say(K);
	// he is down, with the whip, and already walking
	co_await FadeTo(1.f, 0.25f); bCine = false;
	bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(D9Stand[0] + 1.7f, D9Stand[1] - 5, PI); Kr->Face(D9Car[0], D9Car[1]); Kr->SetPose("stand");
	if (!bD9Whip) { bD9Whip = true; Kr->Give(0.62f, 0.014f, FLinearColor(0.045f, 0.02f, 0.01f), 0.2f); } KuruHeld(Kr, true); if (Discus) Discus->SetVisibility(false);
	Kr->WalkTo = FVector2D(D9Car[0] + 0.4f, D9Car[1] + 17); Kr->WalkSpeed = 1.25f;
	bRiding = false; Player->Dy = 0.f; Player->SetPose("stand"); Player->Place(D9Stand[0] + 1.3f, D9Stand[1] + 2.2f, PI);
	{ const float Y = Car->YawRad, Sn = FMath::Sin(Y), Cs = FMath::Cos(Y), Sx = Car->Pos.X + 0.27f * Cs + 0.36f * Sn, Sz = Car->Pos.Y - 0.27f * Sn + 0.36f * Cs, Sy = Ground(Car->Pos.X, Car->Pos.Y) + 0.87f;
		Shot(FVector(Sx + 1.5f, Sy + 1.5f, Sz + 2.3f), FVector(Sx - 0.1f, Sy + 0.75f, Sz - 0.6f), 34.f); }
	co_await FadeTo(0.f, 0.4f); co_await Say(TEXT("D09.Open.Arjuna.03"));
	{ FKuruTask L = Say(TEXT("D09.Open.Arjuna.04")); L.Start(); co_await Until([&] { const float Y = Ground(Kr->Pos.X, Kr->Pos.Y); Shot(FVector(Kr->Pos.X + 2.6f, Y + 1.3f, Kr->Pos.Y - 3.6f), FVector(Kr->Pos.X, Y + 1.2f, Kr->Pos.Y), 36.f); return L.Done(); }); }
	bCine = false; bControl = true; CamDist = 6.f; CamYaw = PI; CamPitch = 0.14f;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D09.Open.Obj.Run")));
	Bh->SetPose("glove"); FKuruTask Line = Say(TEXT("D09.Open.Bhishma.01")); Line.Start();
	if (Marker) Marker->SetActorHiddenInGame(false);
	co_await Until([&]
	{
		const FVector2D At(Kr->Pos.X, Kr->Pos.Y + 1.f); Nav = At; if (Marker) Marker->SetActorLocation(ToUE(At.X, Ground(At.X, At.Y) + 0.3f, At.Y));
		const bool bNear = FVector2D::Distance(Kr->Pos, Player->Pos) < 2.7f;
		if (!Kr->WalkTo.IsSet() && !bNear) { Kr->WalkTo = FVector2D(D9Car[0] + 0.4f, D9Car[1] + 13); Kr->WalkSpeed = 0.5f; }
		if (Overlay) Overlay->SetPrompt(bNear ? TEXT("E · ") + Story.Text(TEXT("Action.TakeHold")) : FString());
		return bNear && (bInteract || bAuto);
	});
	if (Overlay) Overlay->SetPrompt(TEXT("")); if (Marker) Marker->SetActorHiddenInGame(true); Nav.Reset();
	// ten steps
	bControl = false; Player->Speed = 0.f; CamDist = 0.f; Shake = 0.25f; USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum")); USoundWave* Bell = KuruSfx(TEXT("Sfx_Bell"));
	Kr->WalkTo = FVector2D(Kr->Pos.X, Kr->Pos.Y - 9); Kr->WalkSpeed = 0.6f; Player->SetPose("restrain");
	auto Behind = [&] { Player->Pos = FVector2D(Kr->Pos.X + 0.12f, Kr->Pos.Y + 0.47f); Player->Face(Kr->Pos.X, Kr->Pos.Y - 4); Player->Apply(); const float Y = Ground(Kr->Pos.X, Kr->Pos.Y); Shot(FVector(Kr->Pos.X - 3.2f, Y + 1.2f, Kr->Pos.Y - 4.4f), FVector(Kr->Pos.X, Y + 1.4f, Kr->Pos.Y + 0.3f), 36.f); };
	FKuruTask Cry = Say(TEXT("D09.Open.Arjuna.Hold")); Cry.Start();
	for (int32 n = 1; n <= 10; ++n)
	{
		if (Overlay) Overlay->SetObjective(FString::Printf(TEXT("%s · %d"), *Story.Text(TEXT("D09.Open.Obj.Hold")), n));
		if (Drum) Sfx(Drum, 0.5f, 0.9f + n * 0.03f);
		const float T1 = Time + 0.62f; co_await Until([&, T1] { Behind(); return Time > T1; });
	}
	co_await Until([&] { Behind(); return Cry.Done(); });
	Kr->WalkTo.Reset(); Kr->Speed = 0.f; Behind(); if (Bell) Sfx(Bell, 0.7f, 1.f);
	Player->SetPose("stand"); Player->Place(Kr->Pos.X + 0.5f, Kr->Pos.Y + 1.5f, PI); Kr->Face(Player->Pos.X, Player->Pos.Y); Player->Face(Kr->Pos.X, Kr->Pos.Y); co_await Wait(0.4f);
	TwoShot(Player, Kr, 3.2f, FVector2D(0.3f, 1.f));
	for (const TCHAR* K : { TEXT("D09.Open.Arjuna.05"), TEXT("D09.Open.Krishna.04"), TEXT("D09.Open.Arjuna.06"), TEXT("D09.Open.Krishna.05") }) co_await Say(K);
	KuruHeld(Kr, false);
	{ const FVector H = Bh->Head(); Shot(FVector(Bh->Pos.X + 2.4f, H.Y - 0.4f, Bh->Pos.Y + 5.2f), FVector(Bh->Pos.X, H.Y - 0.1f, Bh->Pos.Y), 30.f); }
	co_await Say(TEXT("D09.Open.Bhishma.02"));
	co_await FadeTo(1.f, 1.6f); bCine = false;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D09Turn()
{
	AKuruFigure* Bh = D09Night(false); const float Ly = Ground(D9Lamp[0], D9Lamp[1]), Py = Ground(D9PathA[0], D9PathA[1]);
	bControl = false; Shot(FVector(D9PathA[0] + 0.5f, Py + 1.5f, D9PathA[1] - 5.5f), FVector(D9PathA[0] + 0.6f, Py + 1.25f, D9PathA[1]), 44.f);
	co_await FadeTo(0.f, 2.f);
	for (const TCHAR* K : { TEXT("D09.Turn.Yudhishthira.01"), TEXT("D09.Turn.Bhima.01"), TEXT("D09.Turn.Krishna.01"), TEXT("D09.Turn.Bhima.02"), TEXT("D09.Turn.Yudhishthira.02") }) co_await Say(K);
	bCine = false; bControl = true; CamDist = 5.2f;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D09.Turn.Obj")));
	int32 Said = 0; TOptional<FKuruTask> Mid;
	OnTick = [this, &Said, &Mid](float) { if (Said == 0 && Player->Pos.Y < D9PathA[1] - 12) { Said = 1; Mid.Emplace(Say(TEXT("D09.Turn.Arjuna.01"))); Mid->Start(); } else if (Said == 1 && Mid->Done()) { Said = 2; Mid.Emplace(Say(TEXT("D09.Turn.Krishna.02"))); Mid->Start(); } };
	co_await D09Abreast(D9Lamp[1] + 4.6f, -1.f, TEXT("D09.Turn.Bhima.03"));
	co_await Until([&] { return Said == 0 || (Said == 2 && Mid->Done()); }); OnTick = nullptr;
	bControl = false; Player->Speed = 0.f; for (AKuruFigure* H : D9Line) H->Face(Bh->Pos.X, Bh->Pos.Y); Player->Face(Bh->Pos.X, Bh->Pos.Y);
	Shot(FVector(D9Lamp[0] + 3.2f, Ly + 1.1f, D9Lamp[1] + 2.6f), FVector(D9Lamp[0], Ly + 0.95f, D9Lamp[1] - 1), 34.f); co_await Say(TEXT("D09.Turn.Bhishma.01")); co_await Say(TEXT("D09.Turn.Bhishma.02"));
	Shot(FVector(D9Lamp[0] - 0.6f, Ly + 1.2f, D9Lamp[1] - 0.2f), FVector(Player->Pos.X - 0.4f, Ly + 1.35f, Player->Pos.Y), 44.f);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D09.Turn.Obj.Ask")));
	co_await Choose(Story.Text(TEXT("D09.Turn.Heading")), { TEXT("D09.Turn.Choice.Self"), TEXT("D09.Turn.Choice.Yudhi") });
	const bool bSelf = ChoiceIndex == 0; AKuruFigure* Asker = bSelf ? Player.Get() : D9Line[0]; const float Tz = D9Lamp[1] + 2.8f;
	Asker->WalkTo = FVector2D(Asker->Pos.X, Tz); Asker->WalkSpeed = 1.1f; co_await Until([Asker] { return !Asker->WalkTo.IsSet(); }); Asker->Face(Bh->Pos.X, Bh->Pos.Y);
	co_await Say(bSelf ? TEXT("D09.Turn.Arjuna.Ask") : TEXT("D09.Turn.Yudhishthira.Ask"));
	Shot(FVector(D9Lamp[0] + 2.4f, Ly + 1.0f, D9Lamp[1] + 1.8f), FVector(D9Lamp[0], Ly + 0.95f, D9Lamp[1] - 1), 30.f); co_await Say(bSelf ? TEXT("D09.Turn.Bhishma.Arjuna") : TEXT("D09.Turn.Bhishma.Yudhi"));
	const FString Picked = bSelf ? TEXT("asked_himself") : TEXT("let_yudhishthira_ask");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D09Close()
{
	const bool bSelf = Story.Value(TEXT("D09.Asked")) == TEXT("asked_himself");
	AKuruFigure* Bh = D09Night(true); const float Ly = Ground(D9Lamp[0], D9Lamp[1]);
	bControl = false; for (AKuruFigure* H : D9Line) H->Face(Bh->Pos.X, Bh->Pos.Y); Player->Face(Bh->Pos.X, Bh->Pos.Y);
	auto OnHim = [&] { Shot(FVector(D9Lamp[0] + 2.4f, Ly + 1.0f, D9Lamp[1] + 1.8f), FVector(D9Lamp[0], Ly + 0.95f, D9Lamp[1] - 1), 30.f); };
	OnHim(); if (Fade > 0.5f) co_await FadeTo(0.f, 1.2f);
	co_await Say(TEXT("D09.Close.Bhishma.01")); co_await Say(TEXT("D09.Close.Bhishma.02"));
	Shot(FVector(D9Lamp[0] - 0.6f, Ly + 1.2f, D9Lamp[1] - 0.2f), FVector(Player->Pos.X - 0.4f, Ly + 1.35f, Player->Pos.Y), 44.f); co_await Say(TEXT("D09.Close.Arjuna.01"));
	OnHim(); co_await Say(TEXT("D09.Close.Bhishma.03"));
	Shot(FVector(D9Lamp[0] + 3.4f, Ly + 1.3f, D9Lamp[1] + 0.6f), FVector(Player->Pos.X, Ly + 1.3f, Player->Pos.Y), 40.f);
	co_await Say(bSelf ? TEXT("D09.Close.Arjuna.Asked") : TEXT("D09.Close.Arjuna.Silent")); co_await Say(bSelf ? TEXT("D09.Close.Bhishma.Asked") : TEXT("D09.Close.Bhishma.Silent"));
	for (const TCHAR* K : { TEXT("D09.Close.Yudhishthira.01"), TEXT("D09.Close.Bhima.01"), TEXT("D09.Close.Krishna.01") }) co_await Say(K);
	bCine = false; CamYaw = 0.f; bControl = true; CamDist = 5.2f;
	for (AKuruFigure* H : D9Line) H->Face(H->Pos.X, H->Pos.Y + 40); Player->Face(Player->Pos.X, Player->Pos.Y + 40);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D09.Close.Obj")));
	co_await D09Abreast(D9Lamp[1] + 26, 1.f, nullptr);
	bControl = false; Player->Speed = 0.f; Shot(FVector(D9Lamp[0] - 5, Ly + 2.2f, D9Lamp[1] - 3), FVector(D9Lamp[0], Ly + 1.0f, D9Lamp[1] + 6), 40.f); co_await Wait(2.6f);
	co_await FadeTo(1.f, 1.8f); bCine = false; bKrAfoot = false; KuruHeld(Figures[TEXT("arjuna")], true);
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}


// ---- Day 10: "The Sky Above Bhishma". Shikhandi on foot in front of Bhishma's car; Arjuna on the car behind him; the bed of arrows at dusk. ----
static const float D10Stand[2] = { -3, -6 }, D10Mark[2] = { -1.2f, -27 }, D10Bed[2] = { 2.6f, -36.8f };

// one arrow, standing where it struck: At is its middle, Dir the way the point went
AActor* AKuruGameMode::D10Arrow(FVector At, FVector Dir, float Len)
{
	AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(ToUE(At.X, At.Y, At.Z), FRotationMatrix::MakeFromZ(FVector(Dir.X, Dir.Z, Dir.Y).GetSafeNormal()).Rotator());
	A->SetMobility(EComponentMobility::Movable); A->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"))); A->SetActorScale3D(FVector(0.011f, 0.011f, Len));
	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Flat.M_Flat")))
		if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Base, A)) { Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.2f, 0.14f, 0.08f)); A->GetStaticMeshComponent()->SetMaterial(0, Mat); }
	DayProps.Add(A); return A;
}

// arrows through him as he stands on the car, facing the men who loosed them
void AKuruGameMode::D10Stick(AKuruFigure* Bh, int32 N)
{
	const float Gy = Ground(Bh->Pos.X, Bh->Pos.Y) + Bh->Dy;
	for (int32 i = 0; i < N; ++i)
	{
		const bool bBody = D10Rand.FRand() < 0.72f; const float X = bBody ? (D10Rand.FRand() - 0.5f) * 0.3f : (D10Rand.FRand() < 0.5f ? -1 : 1) * (0.07f + D10Rand.FRand() * 0.07f), Y = bBody ? 0.95f + D10Rand.FRand() * 0.5f : 0.25f + D10Rand.FRand() * 0.6f;
		D10Stuck.Add(D10Arrow(FVector(Bh->Pos.X + X, Gy + Y, Bh->Pos.Y + 0.12f), FVector((D10Rand.FRand() - 0.5f) * 0.3f, (D10Rand.FRand() - 0.5f) * 0.3f, -1.f), 0.9f));
	}
}

// the bed: he lies on his back on the points, a hand's breadth clear of the ground
void AKuruGameMode::D10Bedded(AKuruFigure* Bh)
{
	for (const TWeakObjectPtr<AActor>& A : D10Stuck) if (A.IsValid()) A->Destroy(); D10Stuck.Reset();
	const float X = D10Bed[0], Z = D10Bed[1], Gy = Ground(X, Z);
	Bh->Dy = 0.3f; Bh->Place(X + 0.9f, Z, PI);   /* a laid figure pivots at the heels: his head lies to the east (-x) */ Bh->SetPose("lie"); Bh->Apply(); KuruHeld(Bh, false);
	for (int32 i = 0; i < 90; ++i) { const float U = D10Rand.FRand(); D10Arrow(FVector(X - 0.75f + U * 1.6f, Gy + 0.3f, Z + (D10Rand.FRand() - 0.5f) * 0.44f), FVector((D10Rand.FRand() - 0.5f) * 0.3f, -1.f, (D10Rand.FRand() - 0.5f) * 0.3f), 0.62f + D10Rand.FRand() * 0.7f); }
	for (int32 i = 0; i < 46; ++i) { const float Ang = D10Rand.FRand() * 6.283f, R = 1.3f + D10Rand.FRand() * 3.4f, Ax = X + FMath::Cos(Ang) * R * 1.3f, Az = Z + FMath::Sin(Ang) * R * 0.8f; D10Arrow(FVector(Ax, Ground(Ax, Az) + 0.3f, Az), FVector((D10Rand.FRand() - 0.5f) * 0.5f, -1.f, -0.5f - D10Rand.FRand() * 0.4f), 0.8f); }
}

AKuruFigure* AKuruGameMode::D10Shikhandi(float X, float Z)
{
	AKuruFigure* S = Figures.Contains(TEXT("shikhandi")) ? Figures[TEXT("shikhandi")].Get() : CastAs(TEXT("shikhandi"), TEXT("shikhandi"), X, Z, PI);
	if (!bD10Bow) { bD10Bow = true; S->Give(1.4f, 0.016f, FLinearColor(0.16f, 0.09f, 0.04f)); }
	
	S->Dy = 0.f; S->Place(X, Z, PI); S->SetPose("stand"); KuruHeld(S, true); return S;
}

FKuruTask AKuruGameMode::D10Open()
{
	ResetStage(); ClearDayProps(); Dusk(0.f); D10Stuck.Reset(); D10Rand.Initialize(7); bD10Bow = false; AKuruFigure* Bh = D09Field();
	PlaceCar(D10Stand[0], D10Stand[1], PI); Mount(); AKuruFigure* A = Figures[TEXT("arjuna")]; AKuruFigure* Car = Figures[TEXT("chariot")];
	AKuruFigure* S = D10Shikhandi(D10Stand[0] + 2.2f, D10Stand[1] - 2.5f); S->Face(Car->Pos.X, Car->Pos.Y);
	Player = S; bRiding = false; CamDist = 4.8f; bControl = false;
	USoundWave* Twang = KuruSfx(TEXT("Sfx_Twang")); USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum")); USoundWave* Bell = KuruSfx(TEXT("Sfx_Bell"));
	const float Sy = Ground(S->Pos.X, S->Pos.Y), Cy = Ground(Car->Pos.X, Car->Pos.Y);
	Shot(FVector(S->Pos.X + 2.2f, Sy + 1.5f, S->Pos.Y - 3.4f), FVector(Car->Pos.X + 0.4f, Cy + 1.5f, Car->Pos.Y), 40.f); co_await FadeTo(0.f, 1.2f);
	for (const TCHAR* K : { TEXT("D10.Open.Krishna.01"), TEXT("D10.Open.Shikhandi.01"), TEXT("D10.Open.Arjuna.01"), TEXT("D10.Open.Shikhandi.02"), TEXT("D10.Open.Krishna.02") }) co_await Say(K);
	bCine = false; CamYaw = PI; CamPitch = 0.12f; bControl = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D10.Open.Obj")));
	// Bhishma keeps shooting past him, at the line
	{ float Next = Time + 1.2f; OnTick = [this, Bh, Twang, Next](float) mutable { if (Time < Next) return; Next = Time + 2.2f; Bh->SetPose("bow"); if (Twang) Sfx(Twang, 0.35f); Loose(Bh->Head() - FVector(0, 0.3f, 0), FVector(Bh->Pos.X + 30, Bh->Head().Y - 1, Bh->Pos.Y + 60)); }; }
	co_await Reach(D10Mark[0], D10Mark[1], TEXT(""), 2.f); OnTick = nullptr;
	bControl = false; Player->Speed = 0.f; S->Face(Bh->Pos.X, Bh->Pos.Y); S->SetPose("stand");
	const FVector Bp(Bh->Pos.X, Ground(Bh->Pos.X, Bh->Pos.Y) + Bh->Dy, Bh->Pos.Y); const float My = Ground(S->Pos.X, S->Pos.Y);
	auto OverS = [&] { Shot(FVector(S->Pos.X + 1.6f, My + 1.55f, S->Pos.Y + 2.6f), FVector(Bp.X, Bp.Y + 1.2f, Bp.Z), 34.f); };
	auto OnBh = [&] { Shot(FVector(Bp.X + 3.7f, Bp.Y + 1.5f, Bp.Z + 3.3f), FVector(Bp.X, Bp.Y + 1.3f, Bp.Z), 30.f); };
	OverS(); co_await Say(TEXT("D10.Open.Shikhandi.03"));
	Bh->SetPose("glove"); if (Bell) Sfx(Bell, 0.6f); OnBh(); co_await Say(TEXT("D10.Open.Bhishma.01"));
	OverS(); co_await Say(TEXT("D10.Open.Shikhandi.04"));
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D10.Open.Obj.Shoot")));
	for (int32 n = 0; n < 3; ++n)
	{
		if (Overlay) Overlay->SetPrompt(TEXT("E · ") + Story.Text(TEXT("Action.Loose"))); co_await Wait(0.2f); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT(""));
		S->SetPose("windup"); co_await Wait(0.35f); S->SetPose("bow"); if (Twang) Sfx(Twang, 0.7f);
		Loose(S->Head() - FVector(0, 0.3f, 0), FVector(Bp.X, Bp.Y + 1.2f, Bp.Z)); co_await Wait(0.3f); if (Drum) Sfx(Drum, 0.35f, 1.5f); D10Stick(Bh, 1); co_await Wait(0.5f);
	}
	S->SetPose("stand"); Shot(FVector(S->Pos.X - 1.4f, My + 1.5f, S->Pos.Y - 2.6f), FVector(S->Pos.X, My + 1.45f, S->Pos.Y), 32.f); co_await Say(TEXT("D10.Open.Shikhandi.05"));
	OnBh(); co_await Say(TEXT("D10.Open.Bhishma.02"));
	// the switch: the view leaves Shikhandi along Bhishma's line of sight and arrives at the car behind
	{ const FVector From(S->Pos.X + 0.5f, My + 1.7f, S->Pos.Y - 1.6f), To(Car->Pos.X + 0.3f, Cy + 2.3f, Car->Pos.Y - 3.2f), Look(Car->Pos.X, Cy + 1.7f, Car->Pos.Y); const float T0 = Time;
		FKuruTask L = Say(TEXT("D10.Open.Shikhandi.06")); L.Start();
		co_await Until([&] { const float U = FMath::Clamp((Time - T0) / 3.2f, 0.f, 1.f), E = U * U * (3 - 2 * U); Shot(FMath::Lerp(From, To, E), Look, 36.f); return U >= 1.f && L.Done(); }); }
	co_await FadeTo(1.f, 0.5f); bCine = false;
	const int32 R = Story.Complete(TEXT("stood_in_front"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete stood_in_front -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D10Turn()
{
	ResetStage(); ClearDayProps(); Dusk(0.15f); D10Stuck.Reset(); D10Rand.Initialize(11); bD10Bow = false; AKuruFigure* Bh = D09Field(); Bh->SetPose("glove"); D10Stick(Bh, 3);
	PlaceCar(D10Stand[0], D10Stand[1], PI); Mount(); AKuruFigure* Car = Figures[TEXT("chariot")];
	AKuruFigure* S = D10Shikhandi(D10Mark[0], D10Mark[1]); S->Face(Bh->Pos.X, Bh->Pos.Y); S->SetPose("bow");
	USoundWave* Twang = KuruSfx(TEXT("Sfx_Twang")); USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum"));
	const FVector Bp(Bh->Pos.X, Ground(Bh->Pos.X, Bh->Pos.Y) + Bh->Dy, Bh->Pos.Y); const float Cy = Ground(Car->Pos.X, Car->Pos.Y);
	CamYaw = PI; CamPitch = 0.06f; bControl = false; co_await FadeTo(0.f, 0.8f); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D10.Turn.Obj")));
	co_await Say(TEXT("D10.Turn.Krishna.01"));
	Shot(FVector(Bp.X + 1.1f, Bp.Y + 1.25f, Bp.Z + 2.6f), FVector(Bp.X, Bp.Y + 1.2f, Bp.Z), 26.f);
	co_await Say(Story.Has(TEXT("Know.Gesture.Bhishma")) ? TEXT("D10.Turn.Arjuna.Gesture") : TEXT("D10.Turn.Arjuna.NoGesture"));
	// down the line from behind Arjuna's shoulder: Shikhandi's back, and Bhishma beyond him
	auto Aim = [&] { Shot(FVector(Car->Pos.X + 0.9f, Cy + 2.7f, Car->Pos.Y - 1.5f), FVector(Bp.X * 0.5f + S->Pos.X * 0.5f, Bp.Y + 1.0f, Bp.Z), 13.f); }; Aim();
	static const TCHAR* Said[8] = { nullptr, TEXT("D10.Turn.Bhishma.01"), nullptr, TEXT("D10.Turn.Bhishma.02"), TEXT("D10.Turn.Shikhandi.01"), nullptr, TEXT("D10.Turn.Bhishma.03"), nullptr };
	bool bNudged = false;
	for (int32 n = 1; n <= 7; ++n)
	{
		if (Overlay) Overlay->SetPrompt(TEXT("E · ") + Story.Text(TEXT("Action.Loose"))); const float T0 = Time; TOptional<FKuruTask> Nudge;
		co_await Wait(0.2f); co_await Until([&] { if (!bNudged && Time - T0 > 7.f) { bNudged = true; Nudge.Emplace(Say(TEXT("D10.Turn.Krishna.Wait"))); Nudge->Start(); } return bInteract && (!Nudge || Nudge->Done()); });
		if (Overlay) Overlay->SetPrompt(TEXT(""));
		Player->SetPose("windup"); co_await Wait(0.3f); Player->SetPose("bow"); if (Twang) Sfx(Twang, 0.7f);
		for (int32 i = 0; i < FMath::Min(n, 4); ++i) { Loose(Player->Head() - FVector(0, 0.3f, 0), FVector(Bp.X, Bp.Y + 0.9f + i * 0.15f, Bp.Z)); co_await Wait(0.07f); }
		co_await Wait(0.25f); if (Drum) Sfx(Drum, 0.4f, 1.5f - n * 0.05f); Shake = 0.12f + n * 0.03f; D10Stick(Bh, 2 + n);
		if (Said[n]) { if (FString(Said[n]).Contains(TEXT("Bhishma"))) Shot(FVector(Bp.X + 1.6f, Bp.Y + 1.0f, Bp.Z + 3.8f), FVector(Bp.X, Bp.Y + 1.2f, Bp.Z), 30.f); co_await Say(Said[n]); Aim(); } else co_await Wait(0.4f);
	}
	Player->SetPose("stand"); co_await Say(TEXT("D10.Turn.Arjuna.01"));
	// he goes over the side of the car and does not touch the ground
	const float Bx = D10Bed[0], Bz = D10Bed[1], By = Ground(Bx, Bz);
	Shot(FVector(Bx - 2.2f, By + 1.1f, Bz + 4.2f), FVector(Bx, By + 0.6f, Bz), 36.f);
	{ FKuruTask L = Say(TEXT("D10.Turn.Krishna.02")); L.Start(); Bh->SetPose("slump"); co_await Wait(0.9f); D10Bedded(Bh); if (Drum) Sfx(Drum, 0.8f, 0.7f); Shake = 0.3f; co_await Until([&L] { return L.Done(); }); }
	for (int32 i = 0; i < 8; ++i) if (TObjectPtr<AKuruFigure>* H = Figures.Find(FString::Printf(TEXT("kuru%d"), i))) { (*H)->Face(Bx, Bz); (*H)->SetPose("stand"); }
	co_await Wait(1.6f);
	Shot(FVector(Bx + 0.4f, By + 7, Bz + 9), FVector(Bx, By + 0.4f, Bz), 40.f); co_await Say(TEXT("D10.Turn.Shikhandi.02")); co_await Wait(1.2f);
	co_await FadeTo(1.f, 1.8f); bCine = false;
	const int32 R = Story.Complete(TEXT("fell"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete fell -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D10Close()
{
	ResetStage(); ClearDayProps(); Dusk(1.f); D10Stuck.Reset(); D10Rand.Initialize(23); bD10Bow = false; AKuruFigure* Bh = D09Field(); D10Bedded(Bh);
	const float Bx = D10Bed[0], Bz = D10Bed[1], By = Ground(Bx, Bz), Hx = Bx - 0.95f; const FLinearColor Dark(0.1f, 0.07f, 0.05f);
	for (int32 i = 0; i < 8; ++i) if (TObjectPtr<AKuruFigure>* H = Figures.Find(FString::Printf(TEXT("kuru%d"), i))) { (*H)->Face(Bx, Bz); (*H)->SetPose("stand"); }
	PlaceCar(D10Stand[0] + 14, D10Stand[1] + 6, PI);
	AKuruFigure* A = Figures[TEXT("arjuna")]; Player = A; bRiding = false; A->Dy = 0.f; A->Place(Bx + 1, Bz + 13, PI); A->SetPose("stand");
	const struct { const TCHAR* Id; const TCHAR* Asset; float Ox, Oz; } Ring[] = { { TEXT("yudhishthira"), TEXT("yudhishthira"), 2.6f, 3.4f }, { TEXT("bhima"), TEXT("bhima"), 4.2f, 2.6f }, { TEXT("nakula"), TEXT("nakula"), -2.6f, 3.6f }, { TEXT("drona"), TEXT("drona"), -2.2f, -3.2f }, { TEXT("kripa"), TEXT("kripa"), 0.4f, -3.6f }, { TEXT("shalya"), TEXT("shalya"), 3.0f, -3.2f } };
	for (const auto& M : Ring) { AKuruFigure* H = Spawn(M.Id, M.Asset, Bx + M.Ox, Bz + M.Oz, 0); H->Face(Bx, Bz); H->SetPose("stand"); KuruHeld(H, false); }
	{ AKuruFigure* S = D10Shikhandi(Bx + 5.6f, Bz + 4.6f); S->Face(Bx, Bz); KuruHeld(S, false); }
	// both armies have stopped and stand round at a distance
	for (int32 i = 0; i < 22; ++i)
	{
		const bool bOwn = i < 11; const int32 j = bOwn ? i : i - 11; const float Ang = (bOwn ? 0.25f : PI + 0.25f) + j * 0.26f + (D10Rand.FRand() - 0.5f) * 0.08f, R = 9.5f + (j % 3) * 1.5f + D10Rand.FRand();
		AKuruFigure* H = Spawn(FString::Printf(TEXT("%s%d"), bOwn ? TEXT("own") : TEXT("ring"), j), TEXT("soldier"), Bx + FMath::Cos(Ang) * R * 1.25f, Bz + FMath::Sin(Ang) * R, 0, bOwn ? 1.f : 1.07f); H->Face(Bx, Bz); H->Give(2.3f, 0.02f, Dark); H->SetPose("spear");
	}
	AKuruFigure* Kr = Figures[TEXT("krishna")]; bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(Bx + 4.4f, Bz + 5.6f, 0); Kr->Face(Bx, Bz); Kr->SetPose("stand"); KuruHeld(Kr, false);
	USoundWave* Twang = KuruSfx(TEXT("Sfx_Twang")); USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum"));
	CamYaw = PI; CamPitch = 0.14f; CamDist = 5.f; bControl = true; co_await FadeTo(0.f, 2.f); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D10.Close.Obj")));
	co_await Reach(Bx + 0.4f, Bz + 2.4f, TEXT(""), 1.8f); bControl = false; Player->Speed = 0.f; Player->Face(Bx, Bz);
	auto BedShot = [&] { Shot(FVector(Bx - 2.6f, By + 1.3f, Bz + 2.6f), FVector(Bx - 0.2f, By + 0.5f, Bz), 34.f); };
	BedShot(); co_await Say(TEXT("D10.Close.Bhishma.01")); co_await Say(TEXT("D10.Close.Bhishma.02"));
	Shot(FVector(Bx + 6.5f, By + 1.7f, Bz + 6.5f), FVector(Bx + 1.5f, By + 1.0f, Bz + 1), 40.f); co_await Say(TEXT("D10.Close.Yudhishthira.01")); BedShot(); co_await Say(TEXT("D10.Close.Bhishma.03"));
	bCine = false; bControl = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D10.Close.Obj.Pillow")));
	co_await Reach(Hx - 0.5f, Bz + 1.5f, TEXT(""), 1.5f); bControl = false; Player->Speed = 0.f; Player->Face(Hx, Bz);
	{ FKuruTask L = Say(TEXT("D10.Close.Arjuna.01")); L.Start();
		Shot(FVector(Hx - 1.7f, By + 1.5f, Bz - 2.6f), FVector(Hx, By + 0.6f, Bz + 0.2f), 36.f);
		for (int32 n = 0; n < 3; ++n)
		{
			if (Overlay) Overlay->SetPrompt(TEXT("E · ") + Story.Text(TEXT("Action.Ready"))); co_await Wait(0.2f); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT(""));
			Player->SetPose("windup"); co_await Wait(0.3f); Player->SetPose("bow"); if (Twang) Sfx(Twang, 0.7f);
			D10Arrow(FVector(Hx - 0.3f + (n - 1) * 0.04f, By + 0.25f, Bz + (n - 1) * 0.11f), FVector(-0.5f, -1.f, (n - 1) * 0.28f), 0.8f); if (Drum) Sfx(Drum, 0.3f, 1.6f); co_await Wait(0.5f);
		}
		Player->SetPose("stand"); co_await Until([&L] { return L.Done(); }); }
	co_await Say(TEXT("D10.Close.Bhishma.04"));
	Shot(FVector(Bx + 3.1f, By + 1.6f, Bz + 2.9f), FVector(Bx + 4.8f, By + 1.45f, Bz + 5), 36.f); co_await Say(TEXT("D10.Close.Shikhandi.01")); co_await Say(TEXT("D10.Close.Krishna.01")); BedShot(); co_await Say(TEXT("D10.Close.Bhishma.05"));
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D10.Close.Obj.Choose"))); Shot(FVector(Bx - 1.0f, By + 2.6f, Bz + 6.5f), FVector(Bx, By + 0.6f, Bz), 40.f);
	co_await Choose(Story.Text(TEXT("D10.Close.Heading")), { TEXT("D10.Close.Choice.Sit"), TEXT("D10.Close.Choice.Stand") });
	const bool bSat = ChoiceIndex == 0; const FVector2D T = bSat ? FVector2D(Bx + 0.1f, Bz + 1.25f) : FVector2D(Hx - 3.4f, Bz - 0.6f);
	Player->WalkTo = T; Player->WalkSpeed = 1.2f; co_await Until([this] { return !Player->WalkTo.IsSet(); }); Player->Face(Bx, Bz);
	if (bSat) { Player->SetPose("sit"); Player->Dy = -0.42f; Player->Apply(); KuruHeld(Player, false); /* an upturned arrow chest under him, so he is not sitting on air */ const float Sx = Player->Pos.X + FMath::Sin(Player->YawRad) * 0.4f, Sz = Player->Pos.Y + FMath::Cos(Player->YawRad) * 0.4f, Sy = Ground(Sx, Sz); Prop(TEXT("Cube"), FVector(Sx, Sy + 0.22f, Sz), FVector(0.46f, 0.46f, 0.44f), FLinearColor(0.11f, 0.07f, 0.04f), FMath::RadiansToDegrees(Player->YawRad)); Prop(TEXT("Cube"), FVector(Sx, Sy + 0.445f, Sz), FVector(0.5f, 0.5f, 0.03f), FLinearColor(0.06f, 0.04f, 0.025f), FMath::RadiansToDegrees(Player->YawRad)); } else Player->SetPose("stand");
	if (bSat) Shot(FVector(Bx - 2.4f, By + 0.9f, Bz + 3.4f), FVector((Bx + Player->Pos.X) / 2, By + 0.6f, (Bz + Player->Pos.Y) / 2), 38.f); else Shot(FVector(Bx + 2.2f, By + 2.4f, Bz + 6.2f), FVector((Bx + Player->Pos.X) / 2, By + 0.6f, (Bz + Player->Pos.Y) / 2), 38.f);
	co_await Say(bSat ? TEXT("D10.Close.Arjuna.Sat") : TEXT("D10.Close.Arjuna.Stood")); co_await Say(bSat ? TEXT("D10.Close.Bhishma.Sat") : TEXT("D10.Close.Bhishma.Stood"));
	Shot(FVector(Bx + 1, By + 9, Bz + 13), FVector(Bx, By + 0.4f, Bz), 38.f); co_await Say(TEXT("D10.Close.Krishna.02")); co_await Wait(2.f);
	co_await FadeTo(1.f, 2.f); bCine = false; bKrAfoot = false; Player->Dy = 0.f; KuruHeld(Figures[TEXT("arjuna")], true);
	const FString Picked = bSat ? TEXT("sat_with_him") : TEXT("stood_apart");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s, finished %d"), *Picked, R, *Story.Beat(), Story.Finished());
}


// ---- Day 11: "The Man They Must Bring Back". Yudhishthira inside a ring of guards that has to move with him; on the field Drona opens it man by man. ----
static const float D11Start[2] = { 4, 46 }, D11KCar[2] = { 4, 4 }, D11DCar[2] = { 0, -50 }; static const float D11R = 3.3f; static const FLinearColor D11Dark(0.1f, 0.07f, 0.05f);

void AKuruGameMode::D11Ring(float Cx, float Cz, int32 N)
{
	D11Men.Reset(); D11Slot.Reset();
	for (int32 i = 0; i < N; ++i) { const float A = i * 6.283f / N; AKuruFigure* H = CastAs(TEXT("guard"), FString::Printf(TEXT("own%d"), i), Cx + FMath::Sin(A) * D11R, Cz + FMath::Cos(A) * D11R, A); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); D11Men.Add(H); D11Slot.Add(A); }
}
// the slots are re-spread evenly over whoever is still standing
void AKuruGameMode::D11Spread()
{
	TArray<int32> Ord; for (int32 i = 0; i < D11Men.Num(); ++i) Ord.Add(i); Ord.Sort([this](int32 A, int32 B) { return D11Slot[A] < D11Slot[B]; });
	TArray<AKuruFigure*> M; for (int32 i : Ord) M.Add(D11Men[i]); D11Men = M; for (int32 i = 0; i < M.Num(); ++i) D11Slot[i] = i * 6.283f / M.Num();
}
// one step of the ring keeping its place round a centre; returns the widest gap between a man and his slot
float AKuruGameMode::D11Keep(float Cx, float Cz, bool bMoving)
{
	float Worst = 0.f;
	for (int32 i = 0; i < D11Men.Num(); ++i)
	{
		AKuruFigure* H = D11Men[i]; const FVector2D T(Cx + FMath::Sin(D11Slot[i]) * D11R, Cz + FMath::Cos(D11Slot[i]) * D11R); const float Gap = FVector2D::Distance(T, H->Pos); Worst = FMath::Max(Worst, Gap);
		if (Gap > 0.3f && (bMoving || Gap > 0.5f)) { H->WalkTo = T; H->WalkSpeed = FMath::Min(4.4f, 1.3f + Gap * 1.4f); }
		else if (!H->WalkTo.IsSet()) { H->Speed = 0.f; H->Face(Cx + FMath::Sin(D11Slot[i]) * 40, Cz + FMath::Cos(D11Slot[i]) * 40); }
	}
	return Worst;
}
void AKuruGameMode::D11Fall(AKuruFigure* H, FVector From)
{
	Loose(From, H->Head() - FVector(0, 0.4f, 0)); if (USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Drum, 0.5f, 1.4f);
	const int32 i = D11Men.Find(H); if (i >= 0) { D11Men.RemoveAt(i); D11Slot.RemoveAt(i); } H->WalkTo.Reset(); H->Speed = 0.f; H->SetPose("lie"); KuruHeld(H, false); Shake = 0.15f;
}
// the king's own car: two horses, no canopy on the browser side
AKuruFigure* AKuruGameMode::D11KingCar()
{
	AKuruFigure* C = Spawn(TEXT("d11_kcar"), TEXT("chariot"), D11KCar[0], D11KCar[1], PI);
	for (int32 h = 0; h < 2; ++h) { AKuruFigure* Hs = Spawn(FString::Printf(TEXT("d11_kh%d"), h), TEXT("horse"), D11KCar[0] + (h ? 0.44f : -0.44f), D11KCar[1] - 3.f, PI, 0.92f); Hs->bHorse = true; Hs->Off = h * 0.31f; Hs->Sway = h * 1.9f; }
	return C;
}
// Drona's car, team, standard and escort, moved together to a line across the field
void AKuruGameMode::D11Drona(float Z)
{
	static const float Xs[] = { -1.32f, -0.44f, 0.44f, 1.32f }; const float X = D11DCar[0];
	if (!Figures.Contains(TEXT("d11_dcar")))
	{
		Spawn(TEXT("d11_dcar"), TEXT("chariot"), X, Z, 0);
		for (int32 h = 0; h < 4; ++h) { AKuruFigure* Hs = Spawn(FString::Printf(TEXT("d11_dh%d"), h), TEXT("horse"), X + Xs[h], Z + 3.f, 0, 0.92f); Hs->bHorse = true; Hs->Off = h * 0.31f; Hs->Sway = h * 1.9f; }
		AKuruFigure* Dr = Spawn(TEXT("drona"), TEXT("drona"), X - 0.24f, Z - 0.42f, 0); Dr->Give(1.5f, 0.016f, FLinearColor(0.16f, 0.09f, 0.04f)); Dr->SetPose("bow");
		for (int32 i = 0; i < 6; ++i) { AKuruFigure* E = Spawn(FString::Printf(TEXT("kuru%d"), i), TEXT("soldier"), X, Z, 0, 1.07f); E->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); E->SetPose("spear"); }
		for (int32 r = 0; r < 3; ++r) for (int32 i = 0; i < 16; ++i) { AKuruFigure* H = Spawn(FString::Printf(TEXT("d11k%d_%d"), r, i), TEXT("soldier"), -30 + i * 4.f + (r % 2) * 1.6f, D11DCar[1] - 8 - r * 2.6f, 0, 1.07f); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); }
	}
	D11Z = Z; Figures[TEXT("d11_dcar")]->Place(X, Z, 0);
	for (int32 h = 0; h < 4; ++h) Figures[FString::Printf(TEXT("d11_dh%d"), h)]->Place(X + Xs[h], Z + 3.f, 0);
	AKuruFigure* Dr = Figures[TEXT("drona")]; Dr->Pos = FVector2D(X - 0.24f, Z - 0.42f); Dr->Dy = Ground(X, Z) + 0.87f - Ground(Dr->Pos.X, Dr->Pos.Y); Dr->Apply();
	for (int32 i = 0; i < 6; ++i) { AKuruFigure* E = Figures[FString::Printf(TEXT("kuru%d"), i)]; if (E->PoseName != FName("lie")) E->Place(X + (i < 3 ? -4 - i * 2.2f : 4 + (i - 3) * 2.2f), Z + 5 + (i % 2) * 1.6f, 0); }
}
FKuruTask AKuruGameMode::D11DronaTo(float Z1, float Sec)
{
	const float Z0 = D11Z, T0 = Time; for (int32 h = 0; h < 4; ++h) Figures[FString::Printf(TEXT("d11_dh%d"), h)]->Speed = 3.f;
	co_await Until([&] { const float U = FMath::Clamp((Time - T0) / Sec, 0.f, 1.f); D11Drona(Z0 + (Z1 - Z0) * U); return U >= 1.f; });
	for (int32 h = 0; h < 4; ++h) Figures[FString::Printf(TEXT("d11_dh%d"), h)]->Speed = 0.f;
}

FKuruTask AKuruGameMode::D11Open()
{
	ResetStage(); ClearDayProps(); Dusk(0.f); const float Sx = D11Start[0], Sz = D11Start[1];
	PlaceCar(Sx - 9, Sz - 2, PI); D11KingCar();
	AKuruFigure* Y = Spawn(TEXT("yudhishthira"), TEXT("yudhishthira"), Sx, Sz, PI); Y->SetPose("stand"); KuruHeld(Y, false); Player = Y; bRiding = false; CamDist = 5.6f;
	D11Ring(Sx, Sz, 10);
	AKuruFigure* A = Figures[TEXT("arjuna")]; A->Dy = 0.f; A->Place(Sx - 1.6f, Sz - 1.2f, 0); A->Face(Sx, Sz); A->SetPose("stand");
	AKuruFigure* Kr = Figures[TEXT("krishna")]; bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(Sx + 1.9f, Sz - 2.3f, 0); Kr->Face(Sx, Sz); Kr->SetPose("stand"); KuruHeld(Kr, false);
	AKuruFigure* Ha = CastAs(TEXT("harita"), TEXT("harita"), Sx - 0.3f, Sz - 1.9f, 0); AKuruFigure* Nk = Spawn(TEXT("nakula"), TEXT("nakula"), Sx - 2.5f, Sz + 0.5f, PI); Nk->Face(Sx, Sz); KuruHeld(Nk, false);
	Y->Face(Ha->Pos.X, Ha->Pos.Y); bControl = false; const float Gy = Ground(Sx, Sz);
	auto Group = [&] { Shot(FVector(Sx + 3.6f, Gy + 1.65f, Sz + 1.f), FVector(Sx - 0.2f, Gy + 1.35f, Sz - 1.f), 42.f); };
	Group(); co_await FadeTo(0.f, 1.2f);
	for (const TCHAR* K : { TEXT("D11.Open.Harita.01"), TEXT("D11.Open.Yudhishthira.01"), TEXT("D11.Open.Harita.02"), TEXT("D11.Open.Arjuna.01"), TEXT("D11.Open.Harita.03") }) co_await Say(K);
	Shot(FVector(Sx - 0.2f, Gy + 1.55f, Sz + 1.6f), FVector(A->Pos.X, Gy + 1.45f, A->Pos.Y), 30.f); co_await Say(TEXT("D11.Open.Arjuna.02"));
	Shot(FVector(Sx - 1.6f, Gy + 1.55f, Sz - 2.2f), FVector(Sx, Gy + 1.45f, Sz), 30.f); co_await Say(TEXT("D11.Open.Yudhishthira.02"));
	Group(); co_await Say(TEXT("D11.Open.Krishna.01")); bCine = false;
	// the walk: the ring keeps its place round him; if he outpaces it he has to stand until it closes
	AKuruFigure* Ku = CastAs(TEXT("kuvala"), TEXT("kuvala"), Sx + 1.2f, 31, 0); Ha->Place(Sx - 1.4f, 17, 0); AKuruFigure* Ve = CastAs(TEXT("vetra"), TEXT("vetra"), Sx - 2.3f, 16.6f, 0);
	CamYaw = PI; CamPitch = 0.2f; bControl = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D11.Open.Obj")));
	bool bWalk = false, bHeld = false, bWarned = false; float HeldAt = 0.f; TOptional<FKuruTask> Warn;
	OnTick = [&](float)
	{
		const float W = D11Keep(Y->Pos.X, Y->Pos.Y, Y->Speed > 0.3f);
		const FVector2D Nt(Y->Pos.X + 0.9f, Y->Pos.Y + 1.6f); if (FVector2D::Distance(Nk->Pos, Nt) > 0.5f) { Nk->WalkTo = Nt; Nk->WalkSpeed = 2.4f; }
		if (!bWalk) return;
		if (!bHeld && W > 3.f) { bHeld = true; HeldAt = Time; bControl = false; Y->Speed = 0.f; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D11.Open.Obj.Wait"))); UE_LOG(LogKuru, Display, TEXT("KURU ring left behind, he waits")); if (!bWarned) { bWarned = true; Warn.Emplace(Say(TEXT("D11.Open.Nakula.01"))); Warn->Start(); } }
		else if (bHeld && (W < 0.8f || Time - HeldAt > 8.f)) { bHeld = false; bControl = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D11.Open.Obj"))); }
	};
	auto Leg = [&](float X, float Z, float Rad) -> FKuruTask { bWalk = true; co_await Reach(X, Z, TEXT(""), Rad); bWalk = false; bHeld = false; bControl = false; Y->Speed = 0.f; { const float T0 = Time; co_await Until([&] { return (!Warn || Warn->Done()) && (D11Keep(Y->Pos.X, Y->Pos.Y, true) < 1.f || Time - T0 > 10.f); }); } };
	co_await Leg(Sx, 33.4f, 1.6f); Y->Face(Ku->Pos.X, Ku->Pos.Y); { const float G = Ground(Y->Pos.X, Y->Pos.Y);
		Ku->Face(Y->Pos.X, Y->Pos.Y); TwoShot(Y, Ku, 3.4f, FVector2D(-1.f, 0.3f)); } co_await Say(TEXT("D11.Open.Kuvala.01")); co_await Say(TEXT("D11.Open.Yudhishthira.03")); bCine = false; bControl = true;
	co_await Leg(Sx, 19.2f, 1.6f); Y->Face(Ha->Pos.X, Ha->Pos.Y); { const float G = Ground(Y->Pos.X, Y->Pos.Y);
		auto Both = [&] { TwoShot(Y, Ha, 3.8f, FVector2D(1.f, 0.3f)); CineFov = 38.f; };
		Both(); co_await Say(TEXT("D11.Open.Harita.04"));
		Shot(FVector(Ve->Pos.X + 0.9f, G + 1.55f, Ve->Pos.Y + 1.9f), FVector(Ve->Pos.X, G + 1.5f, Ve->Pos.Y), 28.f); co_await Say(TEXT("D11.Open.Vetra.01"));
		Both(); co_await Say(TEXT("D11.Open.Yudhishthira.04")); } bCine = false; bControl = true;
	Ha->WalkTo = FVector2D(D11KCar[0] - 3.2f, D11KCar[1] + 5.5f); Ha->WalkSpeed = 2.2f; Ve->WalkTo = FVector2D(D11KCar[0] - 4.f, D11KCar[1] + 6.4f); Ve->WalkSpeed = 2.2f;
	co_await Leg(D11KCar[0] + 2.2f, D11KCar[1] + 2.4f, 1.8f); OnTick = nullptr; Y->Face(D11KCar[0], -300);
	{ const float G = Ground(Y->Pos.X, Y->Pos.Y); Shot(FVector(Y->Pos.X + 3.6f, G + 2.2f, Y->Pos.Y + 6.2f), FVector(Y->Pos.X - 0.8f, G + 1.2f, Y->Pos.Y - 1), 40.f); } co_await Say(TEXT("D11.Open.Yudhishthira.05"));
	co_await FadeTo(1.f, 0.8f); bCine = false;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D11Turn()
{
	ResetStage(); ClearDayProps(); Dusk(0.1f); const float Cx = D11KCar[0], Cz = D11KCar[1], Gy = Ground(Cx, Cz);
	PlaceCar(60, 10, PI); D11KingCar();
	AKuruFigure* Y = Spawn(TEXT("yudhishthira"), TEXT("yudhishthira"), Cx + 0.24f, Cz + 0.42f, PI); KuruHeld(Y, false); Y->Dy = Gy + 0.87f - Ground(Y->Pos.X, Y->Pos.Y); Y->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); Y->SetPose("spear"); Y->Apply(); Player = Y; bRiding = false; bControl = false;
	D11Ring(Cx, Cz, 10); D11Drona(D11DCar[1]); AKuruFigure* Dr = Figures[TEXT("drona")];
	AKuruFigure* Nk = Spawn(TEXT("nakula"), TEXT("nakula"), Cx + 1.6f, Cz + 0.4f, PI); Nk->SetPose("bow");
	AKuruFigure* Ha = CastAs(TEXT("harita"), TEXT("harita"), Cx - 1.7f, Cz + 1.2f, PI); AKuruFigure* Ve = CastAs(TEXT("vetra"), TEXT("vetra"), Cx - 1.5f, Cz + 1.9f, PI); Ve->Face(Cx, Cz);
	USoundWave* Twang = KuruSfx(TEXT("Sfx_Twang")); USoundWave* Conch = KuruSfx(TEXT("Sfx_Conch"));
	auto Wide = [&] { Shot(FVector(Cx + 3.f, Gy + 5.2f, Cz + 9.6f), FVector(Cx - 0.6f, Gy + 0.6f, Cz - 6), 44.f); };
	auto Over = [&] { Shot(FVector(Cx + 0.5f, Gy + 3.2f, Cz - 1.5f), FVector(D11DCar[0], Gy + 1.2f, D11Z), 44.f); };
	auto OnVe = [&] { const FVector Hd = Ve->Head(); const float Fx = FMath::Sin(Ve->YawRad), Fz = FMath::Cos(Ve->YawRad); Shot(FVector(Hd.X + Fx * 1.3f - Fz * 0.8f, Hd.Y + 0.1f, Hd.Z + Fz * 1.3f + Fx * 0.8f), Hd - FVector(0, 0.1f, 0), 46.f); };
	auto OnY = [&] { const FVector Hd = Y->Head(); const float Sx = FMath::Sin(Y->YawRad), Sz = FMath::Cos(Y->YawRad); Shot(FVector(Hd.X + Sx * 3.4f + Sz * 1.1f, Hd.Y + 0.1f, Hd.Z + Sz * 3.4f - Sx * 1.1f), Hd - FVector(0, 0.12f, 0), 30.f); };
	auto Settle = [&]() -> FKuruTask { co_await Until([&] { return D11Keep(Cx, Cz, true) < 0.5f; }); for (AKuruFigure* H : D11Men) H->WalkTo.Reset(); D11Keep(Cx, Cz, false); };
	// the word that closes the ring over the gap
	auto Word = [&]() -> FKuruTask { Over(); if (Overlay) { Overlay->SetObjective(Story.Text(TEXT("D11.Turn.Obj"))); Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("D11.Turn.Prompt"))); } co_await Wait(0.3f); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT("")); if (Conch) Sfx(Conch, 0.5f, 1.2f); D11Spread(); Wide(); co_await Settle(); };
	auto Front = [&](AKuruFigure* Not) { AKuruFigure* B = nullptr; for (AKuruFigure* H : D11Men) if (H != Not && (!B || H->Pos.Y < B->Pos.Y)) B = H; return B; };
	auto Shoot = [&](AKuruFigure* Not) -> FKuruTask { Dr->SetPose("windup"); co_await Wait(0.3f); Dr->SetPose("bow"); if (Twang) Sfx(Twang, 0.7f); if (AKuruFigure* F = Front(Not)) D11Fall(F, Dr->Head() - FVector(0, 0.3f, 0)); };
	Wide(); co_await FadeTo(0.f, 1.f); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D11.Turn.Obj")));
	{ const float G = Ground(D11DCar[0], D11DCar[1]); Shot(FVector(D11DCar[0] + 3.5f, G + 1.4f, D11DCar[1] + 14), FVector(D11DCar[0], G + 1.5f, D11DCar[1]), 34.f); FKuruTask L = Say(TEXT("D11.Turn.Nakula.01")); L.Start(); co_await D11DronaTo(-34, 3.2f); co_await Until([&L] { return L.Done(); }); }
	Over(); co_await Say(TEXT("D11.Turn.Yudhishthira.01"));
	Wide(); co_await Shoot(nullptr); co_await Wait(0.9f); co_await Say(TEXT("D11.Turn.Nakula.02")); co_await Word();
	co_await D11DronaTo(-22, 2.6f); co_await Shoot(nullptr); co_await Wait(0.9f);
	// the man who wants his judgment now
	OnVe(); co_await Say(TEXT("D11.Turn.Vetra.01")); co_await Say(TEXT("D11.Turn.Harita.01"));
	co_await Choose(Story.Text(TEXT("D11.Turn.Heading")), { TEXT("D11.Turn.Choice.Now"), TEXT("D11.Turn.Choice.Night") }); const bool bNow = ChoiceIndex == 0;
	if (bNow)
	{
		OnY(); co_await Say(TEXT("D11.Turn.Yudhishthira.Now")); OnVe(); co_await Say(TEXT("D11.Turn.Vetra.Now"));
		Ve->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); Ve->SetPose("spear"); D11Men.Add(Ve); D11Slot.Add(PI); D11Spread(); Wide(); co_await Settle();
	}
	else
	{
		OnY(); co_await Say(TEXT("D11.Turn.Yudhishthira.Night")); OnVe(); co_await Say(TEXT("D11.Turn.Vetra.Night")); OnY(); co_await Say(TEXT("D11.Turn.Yudhishthira.Night2"));
		Ve->WalkTo = FVector2D(Cx + 0.2f, Cz + 2.6f); Ve->WalkSpeed = 2.f; co_await Word();
	}
	// he is through
	Wide(); co_await D11DronaTo(-11, 2.6f); for (int32 n = 0; n < 2; ++n) { co_await Shoot(Ve); Shake = 0.2f; co_await Wait(0.6f); }
	Shot(FVector(Cx - 2.6f, Gy + 2.6f, Cz + 1.6f), FVector(Dr->Pos.X, Gy + 2.1f, Dr->Pos.Y), 30.f); co_await Say(TEXT("D11.Turn.Drona.01"));
	Shot(FVector(Cx + 0.8f, Gy + 2.4f, Cz - 3.f), FVector(Y->Pos.X, Gy + 2.3f, Y->Pos.Y), 30.f); co_await Say(TEXT("D11.Turn.Yudhishthira.02")); co_await Say(TEXT("D11.Turn.Nakula.03"));
	// Arjuna is not away
	auto OnDr = [&] { Shot(FVector(D11DCar[0] - 3.2f, Gy + 1.4f, D11Z + 7.5f), FVector(Dr->Pos.X, Gy + 2.f, Dr->Pos.Y), 34.f); }; OnDr();
	for (int32 i = 0; i < 9; ++i) { const FVector To(D11DCar[0] + (i % 3 - 1) * 1.4f, Gy + 0.2f + (i % 2) * 1.2f, D11Z + 1.5f + (i % 4) * 0.5f); Loose(FVector(To.X + 26, To.Y + 3, To.Z + 9), To); if (i % 3 == 0 && Twang) Sfx(Twang, 0.5f); if (i == 4) { AKuruFigure* E = Figures[TEXT("kuru3")]; E->SetPose("lie"); KuruHeld(E, false); } co_await Wait(0.13f); }
	PlaceCar(Cx + 9, Cz - 4, PI * 0.82f); Mount(); Player = Y; bRiding = false; Figures[TEXT("arjuna")]->SetPose("bow");
	Shot(FVector(Cx + 6.2f, Gy + 1.7f, Cz + 0.6f), FVector(Cx + 9, Gy + 1.9f, Cz - 4), 34.f); co_await Say(TEXT("D11.Turn.Arjuna.01"));
	OnDr(); Dr->SetPose("stand"); co_await Say(TEXT("D11.Turn.Drona.02"));
	Dusk(0.8f); if (Conch) Sfx(Conch, 0.6f, 0.8f); Wide(); { FKuruTask L = Say(TEXT("D11.Turn.Krishna.01")); L.Start(); co_await D11DronaTo(-40, 5.f); co_await Until([&L] { return L.Done(); }); }
	co_await FadeTo(1.f, 1.2f); bCine = false; Player = Figures[TEXT("arjuna")];
	const FString Picked = bNow ? TEXT("judged_now") : TEXT("judged_at_night");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D11Close()
{
	ResetStage(); ClearDayProps(); Dusk(1.f); const bool bNow = Story.Value(TEXT("D11.Judgment")) == TEXT("judged_now"); const float Cx = D11KCar[0], Cz = D11KCar[1], Gy = Ground(Cx, Cz);
	D11KingCar(); D11Ring(Cx, Cz, 6); for (int32 i = 1; i < 6; i += 2) D11Men[i]->SetPose("stand");
	for (int32 i = 0; i < 4; ++i) { AKuruFigure* H = Spawn(FString::Printf(TEXT("dead%d"), i), TEXT("soldier"), Cx - 2.4f + i * 1.5f + (i % 2) * 0.4f, Cz - 4.6f - (i % 2) * 0.9f, 0.6f + i * 1.3f); H->SetPose("lie"); }
	AKuruFigure* Y = Spawn(TEXT("yudhishthira"), TEXT("yudhishthira"), Cx - 3.6f, Cz - 0.4f, 0); Y->Face(Cx - 2.4f, Cz - 5); Y->SetPose("stand"); KuruHeld(Y, false);
	AKuruFigure* Ve;
	if (bNow) { const float A = 2.5f / 6 * 6.283f; Ve = CastAs(TEXT("vetra"), TEXT("vetra"), Cx + FMath::Sin(A) * D11R, Cz + FMath::Cos(A) * D11R, A); Ve->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); Ve->SetPose("spear"); }
	else { Ve = CastAs(TEXT("vetra"), TEXT("vetra"), Cx - 6.f, Cz + 2.4f, 0); Ve->Face(Y->Pos.X, Y->Pos.Y); Ve->SetPose("stand"); }
	PlaceCar(Cx + 12, Cz + 8, PI); AKuruFigure* P = Figures[TEXT("arjuna")]; Player = P; bRiding = false; P->Dy = 0.f; P->Place(Cx + 9, Cz + 9, PI); P->SetPose("stand");
	AKuruFigure* Kr = Figures[TEXT("krishna")]; bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(Cx - 4.7f, Cz + 1.3f, 0); Kr->Face(Y->Pos.X, Y->Pos.Y); Kr->SetPose("stand"); KuruHeld(Kr, false);
	CamYaw = PI * 0.8f; CamPitch = 0.14f; CamDist = 4.8f; bControl = true; co_await FadeTo(0.f, 1.6f); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D11.Close.Obj")));
	co_await Reach(Cx - 2.7f, Cz + 1.3f, TEXT(""), 1.5f); bControl = false; P->Speed = 0.f; P->Face(Y->Pos.X, Y->Pos.Y); Y->Face(P->Pos.X, P->Pos.Y);
	auto Two = [&] { Shot(FVector(Cx - 7.2f, Gy + 1.6f, Cz - 2.6f), FVector((Y->Pos.X + P->Pos.X) / 2, Gy + 1.35f, (Y->Pos.Y + P->Pos.Y) / 2), 36.f); };
	auto OnY = [&] { Shot(FVector(P->Pos.X - 0.5f, Gy + 1.6f, P->Pos.Y + 0.9f), FVector(Y->Pos.X, Gy + 1.45f, Y->Pos.Y), 28.f); };
	Shot(FVector(Cx - 5.4f, Gy + 1.0f, Cz - 7.4f), FVector(Cx - 1.2f, Gy + 0.6f, Cz - 3.6f), 38.f); co_await Say(TEXT("D11.Close.Yudhishthira.01")); Two(); co_await Say(TEXT("D11.Close.Arjuna.01")); OnY(); co_await Say(TEXT("D11.Close.Yudhishthira.02"));
	if (bNow) { co_await Say(TEXT("D11.Close.Yudhishthira.Now")); Ve->Face(Y->Pos.X, Y->Pos.Y); { const FVector Hd = Ve->Head(); const float Fx = FMath::Sin(Ve->YawRad), Fz = FMath::Cos(Ve->YawRad); Shot(FVector(Hd.X + Fx * 2.6f + Fz * 0.9f, Hd.Y + 0.15f, Hd.Z + Fz * 2.6f - Fx * 0.9f), Hd - FVector(0, 0.12f, 0), 32.f); } co_await Say(TEXT("D11.Close.Vetra.Now")); }
	else
	{
		Ve->WalkTo = FVector2D(Y->Pos.X - 1.2f, Y->Pos.Y + 0.6f); Ve->WalkSpeed = 1.4f; Shot(FVector(Cx - 7.4f, Gy + 1.5f, Cz - 2.8f), FVector(Y->Pos.X, Gy + 1.3f, Y->Pos.Y), 36.f); co_await Until([Ve] { return !Ve->WalkTo.IsSet(); }); Ve->Face(Y->Pos.X, Y->Pos.Y);
		co_await Say(TEXT("D11.Close.Vetra.Night")); Y->Face(Ve->Pos.X, Ve->Pos.Y); co_await Say(TEXT("D11.Close.Yudhishthira.Night")); Y->SetPose("sit"); Y->Dy = -0.42f; Y->Apply(); Ve->SetPose("sit"); Ve->Dy = -0.42f; Ve->Apply(); co_await Wait(1.2f);
	}
	Two(); co_await Say(TEXT("D11.Close.Arjuna.02")); Shot(FVector(P->Pos.X - 1.4f, Gy + 1.6f, P->Pos.Y - 1.2f), FVector(Kr->Pos.X, Gy + 1.5f, Kr->Pos.Y), 28.f); co_await Say(TEXT("D11.Close.Krishna.01"));
	Two(); co_await Say(TEXT("D11.Close.Arjuna.03")); Shot(FVector(Cx + 3.4f, Gy + 4.6f, Cz + 9.5f), FVector(Cx - 0.6f, Gy + 0.8f, Cz - 2), 40.f); co_await Say(TEXT("D11.Close.Yudhishthira.03")); co_await Wait(1.4f);
	co_await FadeTo(1.f, 1.8f); bCine = false; bKrAfoot = false;
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}


// ---- Day 12: "The Distant Summons". Arjuna is called south by men sworn not to come back; the king's horn thins with the distance and then cannot be heard. ----
static const float D12Home[2] = { 4, 60 }, D12South[2] = { 150, 34 }, D12Mid[2] = { 22, 12 }; static const FLinearColor D12Grass(0.42f, 0.4f, 0.2f);

// the king's horn, as much of it as reaches the car
void AKuruGameMode::D12Horn(float Vol, const TCHAR* Obj, const TCHAR* Key)
{
	if (Vol > 0.f) if (USoundWave* C = KuruSfx(TEXT("Sfx_Conch"))) Sfx(C, Vol, 0.62f);
	if (Overlay) Overlay->SetObjective(Story.Text(Obj) + TEXT("  ·  ") + Story.Text(Key));
}
FKuruTask AKuruGameMode::D12Loose()
{
	if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("D12.Turn.Prompt"))); co_await Wait(0.25f); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT(""));
	Player->SetPose("windup"); co_await Wait(0.3f); Player->SetPose("bow"); if (USoundWave* T = KuruSfx(TEXT("Sfx_Twang"))) Sfx(T, 0.8f);
}

FKuruTask AKuruGameMode::D12Open()
{
	ResetStage(); ClearDayProps(); Dusk(0.f); const float Hx = D12Home[0], Hz = D12Home[1], Gy = Ground(Hx, Hz);
	PlaceCar(Hx, Hz, PI / 2); AKuruFigure* P = Figures[TEXT("arjuna")]; Player = P; bRiding = false; P->Dy = 0.f; P->Place(Hx + 1.2f, Hz + 3.2f, PI); P->SetPose("stand");
	AKuruFigure* Y = Spawn(TEXT("yudhishthira"), TEXT("yudhishthira"), Hx - 0.6f, Hz + 4.6f, 0); KuruHeld(Y, false); Y->Face(P->Pos.X, P->Pos.Y); P->Face(Y->Pos.X, Y->Pos.Y);
	AKuruFigure* Sj = CastAs(TEXT("satyajit"), TEXT("satyajit"), Hx - 2.2f, Hz + 4.f, 0); Sj->Face(P->Pos.X, P->Pos.Y); Sj->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); Sj->SetPose("spear");
	for (int32 i = 0; i < 6; ++i) { const float A = i * 1.047f; AKuruFigure* H = CastAs(TEXT("guard"), FString::Printf(TEXT("own%d"), i), Y->Pos.X - 1 + FMath::Sin(A) * 6.5f, Y->Pos.Y + 1 + FMath::Cos(A) * 6.5f, A); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); }
	auto Two = [&] { Shot(FVector(P->Pos.X + 2.6f, Gy + 1.6f, P->Pos.Y + 0.2f), FVector((Y->Pos.X + P->Pos.X) / 2, Gy + 1.4f, (Y->Pos.Y + P->Pos.Y) / 2), 34.f); };
	auto OnY = [&] { const FVector2D D = (P->Pos - Y->Pos).GetSafeNormal(); Shot(FVector(Y->Pos.X + D.X * 2.3f - D.Y * 0.8f, Gy + 1.6f, Y->Pos.Y + D.Y * 2.3f + D.X * 0.8f), FVector(Y->Pos.X, Gy + 1.5f, Y->Pos.Y), 28.f); };
	auto OnA = [&] { Shot(FVector(Y->Pos.X + 0.9f, Gy + 1.6f, Y->Pos.Y + 0.5f), FVector(P->Pos.X, Gy + 1.5f, P->Pos.Y), 28.f); };
	bControl = false; Two(); co_await FadeTo(0.f, 1.2f);
	// the summons: a hard high call, three times, from far to the right
	for (int32 i = 0; i < 3; ++i) { if (USoundWave* C = KuruSfx(TEXT("Sfx_Conch"))) Sfx(C, 0.35f, 1.7f); co_await Wait(0.9f); }
	Shot(FVector(P->Pos.X - 1.6f, Gy + 1.8f, P->Pos.Y + 1.4f), FVector(Hx + 60, Gy + 3, Hz - 10), 40.f); co_await Say(TEXT("D12.Open.Krishna.01"));
	OnY(); co_await Say(TEXT("D12.Open.Yudhishthira.01")); OnA(); co_await Say(TEXT("D12.Open.Arjuna.01")); OnY(); co_await Say(TEXT("D12.Open.Yudhishthira.02"));
	Two(); co_await Say(TEXT("D12.Open.Arjuna.02")); Shot(FVector(Sj->Pos.X + 1.6f, Gy + 1.6f, Sj->Pos.Y - 1.7f), FVector(Sj->Pos.X, Gy + 1.5f, Sj->Pos.Y), 30.f); co_await Say(TEXT("D12.Open.Satyajit.01"));
	OnY(); co_await Say(TEXT("D12.Open.Yudhishthira.03")); OnA(); co_await Say(TEXT("D12.Open.Arjuna.03")); OnY(); co_await Say(TEXT("D12.Open.Yudhishthira.04")); bCine = false;
	Mount(); if (Overlay) { Overlay->SetObjective(Story.Text(TEXT("D12.Open.Obj"))); Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("D12.Open.Prompt"))); }
	co_await Wait(0.3f); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT(""));
	auto L = [&](float K) { return FVector2D(Hx + (D12South[0] - 14 - Hx) * K, Hz + (D12South[1] + 6 - Hz) * K + FMath::Sin(K * 3.1f) * 8); };
	// the road south is not empty: the edge of the day's fighting falls behind on both sides of it
	{ int32 n = 0; for (float K = 0.08f; K < 0.8f; K += 0.06f) for (int32 Sd = -1; Sd <= 1; Sd += 2, ++n)
	  { const FVector2D At = L(K); const float Ox = At.X + (n % 3) * 3, Oz = At.Y + Sd * (8 + (n * 5) % 7); const int32 M = n % 6;
		if (M == 4) Elephant(FString::Printf(TEXT("d12_el%d"), n), Ox, Oz + Sd * 12, FMath::Atan2(Hx - Ox, Hz - Oz), 1.f, TEXT("soldier"));
		else if (M == 1) { Prop(TEXT("Cube"), FVector(Ox, Ground(Ox, Oz) + 0.5f, Oz + Sd * 2), FVector(2.2f, 1.2f, 0.5f), FLinearColor(0.2f, 0.12f, 0.07f), n * 37.f); Prop(TEXT("Cylinder"), FVector(Ox + 0.9f, Ground(Ox, Oz) + 0.6f, Oz + Sd * 2 + 0.8f), FVector(1.2f, 1.2f, 0.08f), FLinearColor(0.16f, 0.1f, 0.06f), n * 37.f); }
		else if (M == 2 || M == 5) for (int32 j = 0; j < 6; ++j) { AKuruFigure* H = Spawn(FString::Printf(TEXT("rd%d_%d"), n, j), TEXT("soldier"), Ox + (j % 3) * 1.5f, Oz + Sd * (1 + (j > 2) * 1.4f), Sd > 0 ? PI : 0, M == 2 ? 1.f : 1.07f); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); } } }
	D12Horn(1.f, TEXT("D12.Open.Obj"), TEXT("D12.Horn.Near")); { FKuruTask S1 = Say(TEXT("D12.Open.Krishna.02")); S1.Start(); co_await DriveTo({ L(0.12f), L(0.26f) }, 10.f); co_await Until([&S1] { return S1.Done(); }); }
	D12Horn(0.4f, TEXT("D12.Open.Obj"), TEXT("D12.Horn.Thin")); { FKuruTask S1 = Say(TEXT("D12.Open.Arjuna.04")); S1.Start(); co_await DriveTo({ L(0.4f), L(0.52f) }, 10.f); co_await Until([&S1] { return S1.Done(); }); }
	{ FKuruTask S1 = Say(TEXT("D12.Open.Krishna.03")); S1.Start(); co_await DriveTo({ L(0.62f), L(0.72f) }, 10.f); co_await Until([&S1] { return S1.Done(); }); }
	D12Horn(0.1f, TEXT("D12.Open.Obj"), TEXT("D12.Horn.Faint"));
	// the sworn men, waiting in grass cloth
	const FVector2D End = L(0.9f); AKuruFigure* Su = CastAs(TEXT("susharma"), TEXT("susharma"), D12South[0] + 6, D12South[1] - 2, 0); Su->Face(End.X, End.Y); Su->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); Su->SetPose("spear");
	for (int32 i = 0; i < 14; ++i) { const float A = (i / 13.f - 0.5f) * 2.2f, R = 10 + (i % 3) * 2.4f; AKuruFigure* H = CastAs(TEXT("sworn"), FString::Printf(TEXT("sw%d"), i), D12South[0] + 9 + FMath::Cos(A) * R * 0.6f, D12South[1] - 2 + FMath::Sin(A) * R, 0); H->Face(End.X, End.Y); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); }
	{ FKuruTask S1 = Say(TEXT("D12.Open.Arjuna.05")); S1.Start(); co_await DriveTo({ L(0.86f), L(1.f) }, 8.f); co_await Until([&S1] { return S1.Done(); }); }
	{ AKuruFigure* C = Figures[TEXT("chariot")]; Shot(FVector(C->Pos.X + 2.5f, Ground(C->Pos.X, C->Pos.Y) + 1.7f, C->Pos.Y + 2.5f), Su->Head() - FVector(0, 0.2f, 0), 30.f); } co_await Say(TEXT("D12.Open.Susharma.01"));
	co_await FadeTo(1.f, 0.8f); bCine = false;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D12Turn()
{
	ResetStage(); ClearDayProps(); Dusk(0.15f); const float Cx = D12South[0] - 14, Cz = D12South[1] + 6, Yaw = PI / 2 + 0.25f, Gy = Ground(Cx, Cz);
	PlaceCar(Cx, Cz, Yaw); Player = Figures[TEXT("arjuna")]; Mount(); Player->SetPose("bow"); bControl = false; AKuruFigure* A = Player; AKuruFigure* Kr = Figures[TEXT("krishna")];
	const float Ex = Cx + 11, Ez = Cz - 3; AKuruFigure* Su = CastAs(TEXT("susharma"), TEXT("susharma"), Ex + 3, Ez, 0); Su->Face(Cx, Cz); Su->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); Su->SetPose("spear");
	TArray<AKuruFigure*> Men; TArray<FVector2D> Home;
	for (int32 i = 0; i < 16; ++i) { const float An = (i / 15.f - 0.5f) * 2.4f, R = 9 + (i % 4) * 2.2f; AKuruFigure* H = CastAs(TEXT("sworn"), FString::Printf(TEXT("sw%d"), i), Ex + 2 + FMath::Cos(An) * R * 0.5f, Ez + FMath::Sin(An) * R, 0); H->Face(Cx, Cz); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); Men.Add(H); Home.Add(H->Pos); }
	auto Over = [&] { Shot(FVector(Cx - 2.6f, Gy + 2.5f, Cz + 2.6f), FVector(Ex - 5, Gy + 1.f, Ez + 0.5f), 46.f); };
	auto OnSu = [&] { Shot(FVector(Su->Pos.X - 3.2f, Gy + 1.6f, Su->Pos.Y + 1.4f), Su->Head() - FVector(0, 0.2f, 0), 30.f); };
	auto OnA = [&] { Shot(FVector(Cx + 2.2f, Gy + 2.f, Cz - 2.2f), A->Head() - FVector(0, 0.2f, 0), 28.f); };
	const FVector2D Cc(Cx, Cz);
	auto Near = [&](int32 N) { TArray<AKuruFigure*> S; for (AKuruFigure* H : Men) if (H->PoseName != FName("lie")) S.Add(H); S.Sort([&](const AKuruFigure& P, const AKuruFigure& Q) { return FVector2D::Distance(P.Pos, Cc) < FVector2D::Distance(Q.Pos, Cc); }); if (S.Num() > N) S.SetNum(N); return S; };
	auto Come = [&](int32 N) { for (AKuruFigure* H : Near(N)) { const float D = FVector2D::Distance(H->Pos, Cc), U = (3.2f + FMath::Fmod(FMath::Abs(H->Pos.Y) * 7, 2.f)) / D; H->WalkTo = Cc + (H->Pos - Cc) * U; H->WalkSpeed = 3.2f; } };
	auto LooseAt = [&](int32 N) -> FKuruTask { if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D12.Turn.Obj"))); Over(); co_await D12Loose(); for (AKuruFigure* H : Near(N)) { Loose(A->Head() - FVector(0, 0.3f, 0), H->Head() - FVector(0, 0.4f, 0)); H->WalkTo.Reset(); H->Speed = 0.f; H->SetPose("lie"); KuruHeld(H, false); co_await Wait(0.09f); } Shake = 0.12f; co_await Wait(0.5f); };
	Over(); co_await FadeTo(0.f, 1.f);
	OnSu(); co_await Say(TEXT("D12.Turn.Susharma.01")); Over(); co_await Say(TEXT("D12.Turn.Krishna.01"));
	Come(5); co_await Wait(1.6f); co_await LooseAt(3); Come(4); co_await Wait(1.2f); co_await LooseAt(3);
	// the rest run, and turn round
	for (int32 i = 0; i < Men.Num(); ++i) if (Men[i]->PoseName != FName("lie")) { Men[i]->WalkTo = Home[i] + FVector2D(16, -5); Men[i]->WalkSpeed = 4.2f; } co_await Wait(2.4f);
	for (int32 i = 0; i < Men.Num(); ++i) if (Men[i]->PoseName != FName("lie")) { Men[i]->WalkTo = Home[i] + FVector2D(-4, 1); Men[i]->WalkSpeed = 3.6f; }
	co_await Say(TEXT("D12.Turn.Arjuna.01")); co_await Say(TEXT("D12.Turn.Krishna.02")); Come(4); co_await Wait(1.f); co_await LooseAt(2);
	// the quarter passes and nothing comes
	D12Horn(0.f, TEXT("D12.Turn.Obj"), TEXT("D12.Horn.None")); OnA(); co_await Wait(1.6f); co_await Say(TEXT("D12.Turn.Arjuna.02")); co_await Say(TEXT("D12.Turn.Krishna.03"));
	co_await Wait(0.8f); if (USoundWave* C = KuruSfx(TEXT("Sfx_Conch"))) Sfx(C, 0.08f, 1.5f); co_await Wait(1.4f); co_await Say(TEXT("D12.Turn.Krishna.04")); Over(); co_await Say(TEXT("D12.Turn.Susharma.02"));
	co_await Choose(Story.Text(TEXT("D12.Turn.Heading")), { TEXT("D12.Turn.Choice.Back"), TEXT("D12.Turn.Choice.On") }); const bool bBack = ChoiceIndex == 0;
	if (bBack) { Shot(FVector(Cx - 5, Gy + 2.6f, Cz + 1.2f), FVector(Cx - 120, Gy + 9, Cz + 28), 30.f); co_await Wait(1.2f); co_await Say(TEXT("D12.Turn.Arjuna.Back")); OnSu(); co_await Say(TEXT("D12.Turn.Susharma.Back")); Over(); co_await Say(TEXT("D12.Turn.Arjuna.Back2")); }
	else { OnA(); co_await Say(TEXT("D12.Turn.Arjuna.On")); Shot(FVector(Cx + 2.4f, Gy + 1.9f, Cz + 1.4f), Kr->Head() - FVector(0, 0.2f, 0), 28.f); co_await Say(TEXT("D12.Turn.Krishna.On")); }
	Come(5); co_await Wait(1.f); co_await LooseAt(3); Come(3); co_await Wait(0.8f); co_await LooseAt(3);
	co_await Say(TEXT("D12.Turn.Krishna.05")); bCine = false; CamYaw = Yaw; A->SetPose("rail");
	{ FKuruTask S1 = Say(TEXT("D12.Turn.Arjuna.03")); S1.Start(); co_await DriveTo({ FVector2D(Cx + 8, Cz + 10), FVector2D(Cx - 4, Cz + 18), FVector2D(Cx - 40, Cz + 14) }, 10.f); co_await Until([&S1] { return S1.Done(); }); } co_await Say(TEXT("D12.Turn.Krishna.06"));
	co_await FadeTo(1.f, 0.9f); bCine = false;
	const FString Picked = bBack ? TEXT("looked_back") : TEXT("kept_on");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D12Close()
{
	ResetStage(); ClearDayProps(); Dusk(0.3f); const bool bBack = Story.Value(TEXT("D12.Return")) == TEXT("looked_back"); const float Cx = D12Mid[0], Cz = D12Mid[1], Gy = Ground(Cx, Cz);
	PlaceCar(Cx, Cz, PI); Player = Figures[TEXT("arjuna")]; Mount(); Player->SetPose("bow"); bControl = false; AKuruFigure* A = Player; AKuruFigure* Kr = Figures[TEXT("krishna")];
	const float Ex = Cx - 3, Ez = Cz - 12; AKuruFigure* E = Elephant(TEXT("supratika"), Ex, Ez, FMath::Atan2(Cx - Ex, Cz - Ez), 1.18f, TEXT("virata")); AKuruFigure* Bd = E->Rider; Bd->Dress(TEXT("Cast_Upper"), 0x5a2a5a); Bd->Dress(TEXT("Cast_Wrap"), 0xc9a23a); Bd->Dress(TEXT("Cast_Metal"), 0xc9a23a);
	// what he has walked through
	for (int32 i = 0; i < 9; ++i) { AKuruFigure* H = Spawn(FString::Printf(TEXT("dead%d"), i), TEXT("soldier"), Ex + (i % 3 - 1) * 5 + FMath::Fmod(i * 1.7f, 3.f), Ez - 4 - i * 3.4f, i * 1.9f); H->SetPose("lie"); }
	for (int32 i = 0; i < 6; ++i) { AKuruFigure* H = CastAs(TEXT("guard"), FString::Printf(TEXT("own%d"), i), Ex + (i < 3 ? -7 - i * 1.8f : 7 + (i - 3) * 1.8f), Ez + 6 + (i % 2) * 2, PI); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); H->WalkTo = H->Pos + FVector2D(i < 3 ? -9 : 9, 12); H->WalkSpeed = 3.4f; }
	auto HeadE = [&] { return FVector(E->Pos.X, Gy + 3.9f * 1.18f, E->Pos.Y); };
	auto Over = [&] { Shot(FVector(Cx + 1.9f, Gy + 2.6f, Cz + 3.2f), FVector(Ex, Gy + 3.f, Ez), 40.f); }; auto Low = [&] { Shot(FVector(Ex + 8, Gy + 1.f, Ez + 2.5f), FVector(Ex, Gy + 3.2f, Ez), 40.f); };
	auto OnK = [&] { Shot(FVector(Cx - 1.9f, Gy + 1.9f, Cz - 2.6f), Kr->Head() - FVector(0, 0.2f, 0), 28.f); }; auto OnA = [&] { Shot(FVector(Cx + 1.9f, Gy + 2.f, Cz - 2.4f), A->Head() - FVector(0, 0.2f, 0), 28.f); };
	auto OnBd = [&] { const FVector Hd = Bd->Head(); Shot(FVector(Hd.X + 2.2f, Hd.Y - 0.3f, Hd.Z + 3.4f), Hd - FVector(0, 0.5f, 0), 28.f); };
	USoundWave* Conch = KuruSfx(TEXT("Sfx_Conch")); USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum"));
	Low(); co_await FadeTo(0.f, 1.f); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D12.Close.Obj"))); if (Conch) Sfx(Conch, 0.5f, 1.5f); E->Rear = 1.f; co_await Wait(1.2f); E->Rear = 0.f; co_await Say(TEXT("D12.Close.Krishna.01"));
	OnBd(); co_await Say(TEXT("D12.Close.Bhagadatta.01"), Bd); OnA(); co_await Say(TEXT("D12.Close.Arjuna.01"));
	Over(); co_await D12Loose(); for (int32 i = 0; i < 4; ++i) { Loose(A->Head() - FVector(0, 0.3f, 0), HeadE() + FVector((i - 1.5f) * 0.4f, -1.2f, 0.8f)); co_await Wait(0.08f); } if (Drum) Sfx(Drum, 0.6f); E->Rear = 1.f; co_await Wait(0.9f); E->Rear = 0.f;
	// the weapon: thrown at Arjuna's chest; the driver stands into it
	OnBd(); co_await Say(TEXT("D12.Close.Bhagadatta.02"), Bd);
	Shot(FVector(Cx + 2.6f, Gy + 2.2f, Cz + 2.4f), FVector(Cx - 0.6f, Gy + 2.f, Cz - 5), 40.f); KrPose = "stand"; UpdateCar(0.f);
	{ AStaticMeshActor* W = GetWorld()->SpawnActor<AStaticMeshActor>(ToUE(Ex, Gy + 4.6f, Ez), FRotator::ZeroRotator); W->SetMobility(EComponentMobility::Movable); W->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); W->SetActorScale3D(FVector(0.3f)); W->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	  UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial")), W); W->GetStaticMeshComponent()->SetMaterial(0, M); DayProps.Add(W);
	  const FVector From = HeadE(); const float T0 = Time; co_await Until([&] { const float U = FMath::Clamp((Time - T0) / 1.1f, 0.f, 1.f); FVector At = FMath::Lerp(From, Kr->Head() - FVector(0, 0.35f, 0), U); At.Y += FMath::Sin(U * PI) * 1.4f; W->SetActorLocation(ToUE(At.X, At.Y, At.Z)); return U >= 1.f; }); W->Destroy(); }
	if (USoundWave* Bell = KuruSfx(TEXT("Sfx_Bell"))) Sfx(Bell, 0.8f); Shake = 0.25f;
	// it lies on him as a garland
	{ const FVector C = Kr->Head() - FVector(0, 0.42f, 0); const float Yw = Kr->YawRad; static const FLinearColor Cols[3] = { FLinearColor(0.87f, 0.36f, 0.02f), FLinearColor(1.f, 0.9f, 0.7f), FLinearColor(0.68f, 0.04f, 0.02f) };
	  for (int32 i = 0; i < 40; ++i) { const float An = i / 40.f * 6.283f, Lx = FMath::Sin(An) * 0.17f, Ly = FMath::Cos(An) * 0.3f - 0.12f, Lz = 0.13f + FMath::Abs(FMath::Sin(An)) * 0.03f - (FMath::Cos(An) > 0.6f ? 0.2f : 0.f); Prop(TEXT("Sphere"), FVector(C.X + Lx * FMath::Cos(Yw) + Lz * FMath::Sin(Yw), C.Y + Ly, C.Z - Lx * FMath::Sin(Yw) + Lz * FMath::Cos(Yw)), FVector(0.05f), Cols[i % 3]); } }
	OnK(); co_await Wait(1.4f); OnA(); co_await Say(TEXT("D12.Close.Arjuna.02")); OnK(); co_await Say(TEXT("D12.Close.Krishna.02")); OnA(); co_await Say(TEXT("D12.Close.Arjuna.03")); OnK(); co_await Say(TEXT("D12.Close.Krishna.03"));
	Over(); co_await Say(TEXT("D12.Close.Arjuna.04")); co_await D12Loose(); for (int32 i = 0; i < 5; ++i) { Loose(A->Head() - FVector(0, 0.3f, 0), HeadE() + FVector((i - 2) * 0.3f, -0.9f, 0.9f)); co_await Wait(0.07f); } if (Drum) Sfx(Drum, 0.8f); Shake = 0.3f; if (Conch) Sfx(Conch, 0.5f, 1.4f);
	Low(); E->bFall = true; co_await Wait(0.9f); E->Rider = nullptr; Bd->Dy = 0.f; Bd->Place(Ex + 3.4f, Ez + 1.5f, 1.f); Bd->SetPose("lie"); KuruHeld(Bd, false); if (Drum) Sfx(Drum, 0.8f, 0.8f); co_await Wait(2.2f);
	// the horn comes back
	Dusk(0.9f); co_await Wait(1.2f); OnK(); co_await Say(TEXT("D12.Close.Krishna.04")); D12Horn(0.8f, TEXT("D12.Close.Obj"), TEXT("D12.Horn.Near")); co_await Wait(2.4f);
	OnA(); co_await Say(TEXT("D12.Close.Arjuna.05")); co_await Say(bBack ? TEXT("D12.Close.Arjuna.Back") : TEXT("D12.Close.Arjuna.On")); OnK(); co_await Say(TEXT("D12.Close.Krishna.05"));
	Shot(FVector(Cx + 5, Gy + 3.2f, Cz + 7), FVector(Ex + 1, Gy + 1, Ez), 46.f); co_await Wait(1.6f);
	co_await FadeTo(1.f, 1.8f); bCine = false; KrPose = "reins"; ClearDayProps();
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}

// ---- the cast table of Web/src/game.js: who wears which model, at what height, in which cloth ----
struct FKuruRole
{
	const TCHAR* Role;
	const TCHAR* Asset;
	float Scale;
	uint32 Upper, Lower, Wrap, Metal, Leather;
	const TCHAR* Variant = nullptr;
};
static const FKuruRole GRoles[] = {
	{ TEXT("driver"), TEXT("visoka"), 1.0f, 0x5a3a2a, 0xb8a888, 0x3a2a20, 0, 0 },
	{ TEXT("kunti"), TEXT("manika"), 1.02f, 0xe8e2d4, 0xe2dccc, 0xd8d2c2, 0, 0 },
	{ TEXT("dhritarashtra"), TEXT("drona"), 1.03f, 0x3a2a3a, 0xd8d0bc, 0x4a2a2a, 0x8a7a4a, 0 },
	{ TEXT("sanjaya"), TEXT("girika"), 1.0f, 0xd8ccb0, 0xe2d8c0, 0x7a5a2a, 0, 0 },
	{ TEXT("ila"), TEXT("youth"), 1.17f, 0xb8553a, 0xd8c9a8, 0xa01818, 0, 0, TEXT("Ila") },
	{ TEXT("nakula"), TEXT("nakula"), 1.0f, 0x3f5f8a, 0xd8cdb4, 0x8a6a2a, 0, 0 },
	{ TEXT("boy1"), TEXT("man"), 0.74f, 0xb08a4a, 0xcbb890, 0x7a4a2a, 0, 0 },
	{ TEXT("boy2"), TEXT("man"), 0.7f, 0x7a8a5a, 0xc8b898, 0x5a3a2a, 0, 0 },
	{ TEXT("bhima"), TEXT("bhima"), 1.0f, 0x8a1f14, 0xd0b890, 0xb8892f, 0, 0 },
	{ TEXT("yudhishthira"), TEXT("yudhishthira"), 1.0f, 0xe8dcc0, 0xf0e8d4, 0xb8892f, 0, 0 },
	{ TEXT("bhishma"), TEXT("elder"), 1.0f, 0xcfc4a8, 0xf0ece0, 0xb8892f, 0xd8dae0, 0 },
	{ TEXT("ghatotkacha"), TEXT("ghatotkacha"), 1.24f, 0, 0x3a2a30, 0x7a1414, 0, 0x2a1a14 },
	{ TEXT("drona"), TEXT("drona"), 1.0f, 0xc9b48a, 0xe8dcc0, 0xd8a23a, 0xb89048, 0 },
	{ TEXT("kripa"), TEXT("kripa"), 1.0f, 0x5a3040, 0x7a2f4a, 0xe8dcc0, 0x8a8f98, 0 },
	{ TEXT("shalya"), TEXT("shalya"), 1.0f, 0x2a4a3e, 0x2f5a4a, 0xe8c468, 0x9a8a5a, 0 },
	{ TEXT("child"), TEXT("boy"), 0.78f, 0xe8c468, 0xe8dcc0, 0xa01818, 0, 0 },
	{ TEXT("dhruva"), TEXT("man"), 0.95f, 0x8a6a2a, 0xc8b898, 0x5a3a2a, 0, 0 },
	{ TEXT("mitra"), TEXT("man"), 0.97f, 0x5a6a7a, 0xb8a888, 0x4a3a2a, 0, 0 },
	{ TEXT("vasu"), TEXT("soldier"), 1.0f, 0x8a2a1a, 0xc8a860, 0xa01818, 0xb08a3a, 0 },
	{ TEXT("rival"), TEXT("soldier"), 1.07f, 0x3a2a2a, 0x6a2f2a, 0x2a2a2a, 0x3a3a42, 0 },
	{ TEXT("guard"), TEXT("soldier"), 1.0f, 0x7a3a22, 0xb0623a, 0x8a2a1a, 0xb08a4a, 0 },
	{ TEXT("hari"), TEXT("soldier"), 1.0f, 0x8a5a22, 0xc9a23a, 0x6a1210, 0xb08a3a, 0 },
	{ TEXT("kanu"), TEXT("boy"), 0.9f, 0xc9a23a, 0xcbb890, 0x6a1210, 0, 0 },
	{ TEXT("kalinga"), TEXT("soldier"), 1.0f, 0x3a2420, 0x6a2f2a, 0x1a1a1a, 0x4a4a52, 0 },
	{ TEXT("kalingaking"), TEXT("shalya"), 1.04f, 0x5a1a1a, 0x6a1a1a, 0xe8c468, 0xc9a23a, 0 },
	{ TEXT("satyaki"), TEXT("satyaki"), 1.03f, 0x2f5a4a, 0xe0d4b8, 0xc9a23a, 0xa8905a, 0 },
	{ TEXT("bhurishravas"), TEXT("shalya"), 1.06f, 0x3a2a4a, 0x4a2a5a, 0xd8d0c0, 0x5a5a66, 0 },
	{ TEXT("son0"), TEXT("soldier"), 0.98f, 0x2f4a40, 0xe0d4b8, 0x2f5a4a, 0x9a8a5a, 0 },
	{ TEXT("son1"), TEXT("man"), 0.96f, 0x2f5a4a, 0xd8cdb4, 0xc9a23a, 0, 0 },
	{ TEXT("son2"), TEXT("nakula"), 0.97f, 0x3a6a52, 0xe0d4b8, 0x8a6a2a, 0, 0 },
	{ TEXT("sudha"), TEXT("youth"), 1.14f, 0x2f5a4a, 0xd8c9a8, 0xc9a23a, 0, 0, TEXT("Sudha") },
	{ TEXT("chitra"), TEXT("boy"), 0.84f, 0x2f5a4a, 0xcbb890, 0xc9a23a, 0, 0 },
	{ TEXT("sworn"), TEXT("soldier"), 1.0f, 0xb8a878, 0xa89a6a, 0x5a4a2a, 0x6a6048, 0 },
	{ TEXT("susharma"), TEXT("shalya"), 1.04f, 0xb8a878, 0xa89a6a, 0x7a1a14, 0x8a7a4a, 0 },
	{ TEXT("satyajit"), TEXT("dhrishtadyumna"), 1.0f, 0x1f4a5a, 0xe0d0a8, 0x7a1a14, 0xb89a4a, 0 },
	{ TEXT("bhagadatta"), TEXT("virata"), 1.04f, 0x5a2a5a, 0xe8dcc0, 0xc9a23a, 0xc9a23a, 0 },
	{ TEXT("karna"), TEXT("karna"), 1.04f, 0x8a5a1a, 0xe8dcc0, 0xa82a14, 0xd8b24a, 0 },
	{ TEXT("abhimanyu"), TEXT("abhimanyu"), 1.0f, 0x2a3f7a, 0xefe4c8, 0xb01818, 0xc9a23a, 0 },
	{ TEXT("jayadratha"), TEXT("jayadratha"), 1.03f, 0x3a2a4a, 0xc8b898, 0x8a8a90, 0x9a9aa0, 0 },
	{ TEXT("sumitra"), TEXT("visoka"), 1.0f, 0x6a4a2a, 0xd8c9a8, 0x2a3f7a, 0, 0 },
	{ TEXT("roha"), TEXT("youth"), 1.0f, 0x8a1f14, 0xc8b898, 0x5a3a2a, 0, 0, TEXT("Roha") },
	{ TEXT("vetra"), TEXT("vetra"), 1.02f, 0x7a3a22, 0xb0623a, 0x8a2a1a, 0xb08a4a, 0 },
	{ TEXT("harita"), TEXT("harita"), 0.98f, 0x4a4a32, 0x8a7a5a, 0x3a2a1a, 0, 0 },
	{ TEXT("kuvala"), TEXT("kuvala"), 0.97f, 0xd8c9a8, 0xe0d4b8, 0x2f4a6a, 0, 0 },
	{ TEXT("shikhandi"), TEXT("shikhandi"), 1.0f, 0x7a1a14, 0xe0d0a8, 0x1f4a5a, 0xb89a4a, 0 },
	{ TEXT("iravan"), TEXT("iravan"), 1.0f, 0x1f5a52, 0xe2d8c0, 0xc9a23a, 0xb89a4a, 0 },
	{ TEXT("manika"), TEXT("manika"), 1.0f, 0x3a5a4a, 0x8a9a80, 0x2a3a34, 0, 0 },
	{ TEXT("alambusha"), TEXT("alambusha"), 1.22f, 0, 0x2a2228, 0x4a1a4a, 0, 0x1a1414 },
	{ TEXT("tura"), TEXT("man"), 1.0f, 0x1f5a52, 0xcbb890, 0x2a3a34, 0, 0 },
	{ TEXT("shankha"), TEXT("shankha"), 1.0f, 0x2f4a6a, 0xe0d4b8, 0xc9a23a, 0xb8a070, 0 },
	{ TEXT("girika"), TEXT("girika"), 0.95f, 0x8a7a5a, 0xbfae88, 0x5a4a3a, 0, 0 },
	{ TEXT("virata"), TEXT("virata"), 1.0f, 0x6a2a1e, 0xe6dcc4, 0x2f4a6a, 0xb89a4a, 0 },
	{ TEXT("arjuna_npc"), TEXT("arjuna"), 1.0f, 0, 0, 0, 0, 0 },
	{ TEXT("dhrishtadyumna"), TEXT("dhrishtadyumna"), 1.04f, 0x7a1a14, 0xe0d0a8, 0xc9a23a, 0xc9a23a, 0 },
	{ TEXT("visoka"), TEXT("visoka"), 0.97f, 0x6a4a2a, 0xcbb890, 0x8a1f14, 0, 0 },
	{ TEXT("vcaptain"), TEXT("soldier"), 1.0f, 0x2f4a40, 0xe0d4b8, 0x2f5a4a, 0x9a8a5a, 0 },
	{ TEXT("runner"), TEXT("man"), 0.98f, 0x8a1f14, 0xcbb890, 0x4a3a2a, 0, 0 },
	{ TEXT("duhshasana"), TEXT("jayadratha"), 1.03f, 0x3a1a2a, 0x5a2a1a, 0xa8843a, 0x9a7a3a, 0 },
	{ TEXT("duryodhana"), TEXT("jayadratha"), 1.05f, 0x5a1420, 0x7a1a1a, 0xe8c468, 0xe0b840, 0 },
	{ TEXT("sahadeva"), TEXT("nakula"), 0.99f, 0x4a6a4a, 0xd8cdb4, 0x8a6a2a, 0, 0 },
	{ TEXT("kdriver"), TEXT("visoka"), 1.0f, 0x5a2a20, 0xc8b890, 0x2a1a14, 0, 0 },
	{ TEXT("indrasena"), TEXT("visoka"), 1.0f, 0xd8c8a0, 0xe8dcc0, 0xb8892f, 0, 0 },
	{ TEXT("conchman"), TEXT("man"), 1.0f, 0xe0d4b8, 0xd8c8a0, 0xa82a14, 0, 0 },
	{ TEXT("mahout"), TEXT("man"), 0.96f, 0x4a5a3a, 0xa89a6a, 0x3a2a1a, 0, 0 },
	{ TEXT("camp"), TEXT("man"), 1.0f, 0xa87a4a, 0xcbb890, 0x7a4a2a, 0, 0 },
};
AKuruFigure* AKuruGameMode::CastAs(const TCHAR* Role, const FString& Id, float X, float Z, float Yaw)
{
	for (const FKuruRole& R : GRoles) if (FCString::Strcmp(R.Role, Role) == 0)
	{
		AKuruFigure* H = Spawn(Id, R.Asset, X, Z, Yaw, R.Scale);
		if (R.Variant && H->Body)
		{
			const FName Portrait(*FString::Printf(TEXT("Portrait%s"), R.Variant));
			if (H->Body->GetSkinnedAsset()->FindMorphTarget(Portrait))
			{
				H->Portrait = Portrait;
				H->AnimateFace(0.f);
				UE_LOG(LogKuru, Display, TEXT("KURU portrait %s"), R.Variant);
			}
			else { UE_LOG(LogKuru, Error, TEXT("Missing portrait: %s"), R.Variant); }
			TInlineComponentArray<UMeshComponent*> Meshes(H);
			auto Replace = [&Meshes](FName Slot, const TCHAR* Folder, const TCHAR* Name)
			{
				const FString Path = FString::Printf(TEXT("/Game/Kuru/%s/%s.%s"), Folder, Name, Name);
				auto* Material = LoadObject<UMaterialInterface>(nullptr, *Path);
				int32 Count = 0;
				for (UMeshComponent* Mesh : Meshes)
				{
					for (int32 i = 0; Material && i < Mesh->GetNumMaterials(); ++i)
					{
						auto* Original = Mesh->GetMaterial(i);
						if (Original && Original->GetFName() == Slot)
						{
							Mesh->SetMaterial(i, Material);
							++Count;
						}
					}
				}
				if (!Count) { UE_LOG(LogKuru, Error, TEXT("Missing material or slot: %s %s"), *Path, *Slot.ToString()); }
				return Count;
			};
			if (Replace(TEXT("Youth_Wrap"), TEXT("Drapes"), R.Variant))
				UE_LOG(LogKuru, Display, TEXT("KURU drape %s"), R.Variant);
			if (Portrait == TEXT("PortraitSudha") || Portrait == TEXT("PortraitRoha"))
			{
				Replace(TEXT("Youth_body"), TEXT("Portraits"), R.Variant);
				const bool bSudha = Portrait == TEXT("PortraitSudha");
				if (bSudha) Replace(TEXT("Youth_Hair1"), TEXT("Portraits"), TEXT("SudhaStrands"));
				const TCHAR* Name = bSudha ? TEXT("SudhaCoil") : TEXT("RohaFold");
				const FString Path = FString::Printf(TEXT("/Game/Kuru/Headwear/%s.%s"), Name, Name);
				auto* Mesh = LoadObject<UStaticMesh>(nullptr, *Path);
				const auto& Inv = H->Body->GetSkinnedAsset()->GetRefBasesInvMatrix();
				const int32 Head = H->Body->GetBoneIndex(TEXT("head"));
				if (Mesh && Inv.IsValidIndex(Head))
				{
					auto* Part = NewObject<UStaticMeshComponent>(H);
					Part->SetStaticMesh(Mesh);
					Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					Part->SetupAttachment(H->Body, TEXT("head"));
					Part->SetRelativeTransform(FTransform(FMatrix(Inv[Head])));
					Part->RegisterComponent();
					UE_LOG(LogKuru, Display, TEXT("KURU headwear %s"), Name);
				}
				else { UE_LOG(LogKuru, Error, TEXT("Missing head or mesh: %s"), *Path); }
			}
		}
		if (R.Upper) H->Dress(TEXT("Cast_Upper"), R.Upper); if (R.Lower) H->Dress(TEXT("Cast_Lower"), R.Lower); if (R.Wrap) H->Dress(TEXT("Cast_Wrap"), R.Wrap); if (R.Metal) H->Dress(TEXT("Cast_Metal"), R.Metal); if (R.Leather) H->Dress(TEXT("Cast_Leather"), R.Leather);
		if (FCString::Strcmp(Role, TEXT("dhritarashtra")) == 0) H->ShowSlot(TEXT("Cast_Metal"), false);
		return H;
	}
	return Spawn(Id, Role, X, Z, Yaw);
}


// ---- Day 13: "The Circle Closes". Abhimanyu opens Drona's wheel and the mouth shuts behind him. The death is not shown. ----
static const float D13Home[2] = { 6, 58 }, D13W[2] = { 10, -72 };
static float D13Wrap(float A) { return FMath::Fmod(FMath::Fmod(A + PI, 2 * PI) + 2 * PI, 2 * PI) - PI; }

// The wheel: rings of spearmen turning about W, alternate ways. Each ring has one slow place (a gap) that comes round.
void AKuruGameMode::D13Wheel(const TArray<FVector4>& Defs, const TArray<float>& A0)
{
	D13Rings.Reset(); if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true);
	for (int32 k = 0; k < Defs.Num(); ++k)
	{
		FD13Ring R; R.R = Defs[k].X; R.W = Defs[k].Z; R.Gw = Defs[k].W; R.A = A0[k]; R.To = -1.f;
		const uint32 Cloth[] = { 0x803423, 0x25374c, 0xb76b24 };
		for (int32 i = 0; i < int32(Defs[k].Y); ++i)
		{
			AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("wh%d_%d"), k, i), D13W[0], D13W[1], 0);
			H->Dress(TEXT("Cast_Lower"), Cloth[k]);
			H->Dress(TEXT("Cast_Wrap"), i == 0 || i == int32(Defs[k].Y)-1 ? 0xf2cd87 : Cloth[k]);
			H->Stride = (i * 47 % 11) * .16f;
			H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f));
			H->SetPose("spear");
			R.Men.Add(H);
		}
		D13Rings.Add(R);
	}
	// Leave the southern approach open and break the skyline behind the moving rings.
	FRandomStream Host(1313);
	auto* Reserves = RankGroup(TEXT("rank"), FLinearColor(.095f,.15f,.22f));
	auto* Relief = RankGroup(TEXT("rank_b"), FLinearColor(.21f,.11f,.074f));
	for (int32 Block = -7; Block <= 7; ++Block)
	{
		const float Angle = PI + Block * .34f;
		const float Front = Host.FRandRange(24.f, 31.f);
		const int32 Depth = Host.RandRange(4, 8);
		for (int32 Row = 0; Row < Depth; ++Row)
		for (int32 Col = -3; Col <= 3; ++Col)
		{
			if (Host.FRand() < .16f) continue;
			const float A = Angle + .037f * Col + Host.FRandRange(-.007f,.007f);
			const float Rad = Front + Row * 1.85f + Host.FRandRange(-.43f,.43f);
			const float X = D13W[0] + FMath::Sin(A)*Rad, Z = D13W[1] + FMath::Cos(A)*Rad;
			const float Yaw = 180.f - FMath::RadiansToDegrees(A) + Host.FRandRange(-16.f,16.f);
			const float Scale = Host.FRandRange(.92f,1.08f);
			PlaceScenery(Host.FRand() < .56f ? Reserves : Relief, FVector(X,Ground(X,Z)-.02f,Z), Yaw, FVector(Scale));
		}
	}
	// Drona's host stands close round the wheel in blocks, facing in, with the way in left open
	int32 Hn = 0;
	for (float Ang : { 1.05f, 2.f, 2.95f, -2.95f, -2.f, -1.05f })
		for (int32 r = 0; r < 2; ++r) for (int32 c = -1; c <= 1; ++c)
		{
			const float Rad = 16.5f + r * 1.7f + ((Hn * 7) % 5) * 0.12f, A = Ang + c * 1.6f / Rad;
			const float X = D13W[0] + FMath::Sin(A) * Rad, Z = D13W[1] + FMath::Cos(A) * Rad;
			AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("wo%d"), Hn++), X, Z, 0); H->Face(D13W[0], D13W[1]);
			H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear");
		}
	D13Turn_(0.f);
}
void AKuruGameMode::D13Turn_(float Dt)
{
	const FVector Lens(CinePos.X, CinePos.Z, 0), Subject(CineLook.X, CineLook.Z, 0);
	for (FD13Ring& R : D13Rings)
	{
		R.A += R.W * Dt; if (R.bShut) R.Gw = FMath::Max(0.f, R.Gw - Dt * 0.5f); if (R.To > 0.f) R.R += (R.To - R.R) * FMath::Min(1.f, Dt * 0.35f);
		const float V = FMath::Abs(R.W) * R.R;
		for (int32 i = 0; i < R.Men.Num(); ++i)
		{
			AKuruFigure* H = R.Men[i]; const float A = R.A + R.Gw / 2 + (i + 0.5f) / R.Men.Num() * (2 * PI - R.Gw);
			H->WalkTo.Reset(); H->Pos = FVector2D(D13W[0] + FMath::Sin(A) * R.R, D13W[1] + FMath::Cos(A) * R.R); H->Speed = V > 0.2f ? V : 0.f;
			H->SetActorHiddenInGame(bCine && CineFov <= 40.f &&
				FMath::PointDistToSegment(FVector(H->Pos, 0), Lens, Subject) < 2.15f);
			if (V > 0.2f) H->YawRad = A + FMath::Sign(R.W) * PI / 2; else H->Face(D13W[0], D13W[1]); H->Apply();
		}
	}
}
FVector2D AKuruGameMode::D13Gap(int32 K, float Off) const { const FD13Ring& R = D13Rings[K]; return FVector2D(D13W[0] + FMath::Sin(R.A) * (R.R + Off), D13W[1] + FMath::Cos(R.A) * (R.R + Off)); }
// a ring is a wall except at its slow place
bool AKuruGameMode::D13Blocked(FVector2D From, FVector2D To) const
{
	const FVector2D C(D13W[0], D13W[1]); const float R0 = FVector2D::Distance(From, C), R1 = FVector2D::Distance(To, C), A = FMath::Atan2(To.X - C.X, To.Y - C.Y);
	for (const FD13Ring& R : D13Rings) { const float M = 0.9f; if (((R0 < R.R - M) != (R1 < R.R - M)) || ((R0 > R.R + M) != (R1 > R.R + M))) if (FMath::Abs(D13Wrap(A - R.A)) * R.R > FMath::Max(0.f, R.Gw * R.R / 2 - 0.3f)) return true; }
	return false;
}
AActor* AKuruGameMode::D13Disc(FVector At, FVector Normal, float Rad, FLinearColor Col)
{
	AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(ToUE(At.X, At.Y, At.Z), FRotationMatrix::MakeFromZ(FVector(Normal.X, Normal.Z, Normal.Y).GetSafeNormal()).Rotator());
	A->SetMobility(EComponentMobility::Movable); A->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"))); A->SetActorScale3D(FVector(Rad * 2, Rad * 2, 0.06f)); A->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Flat.M_Flat")), A)) { M->SetVectorParameterValue(TEXT("Color"), Col); A->GetStaticMeshComponent()->SetMaterial(0, M); }
	DayProps.Add(A); return A;
}
// a hoop, arc or spoked wheel built of short rods in place of a solid disc; it moves with the disc's actor
AActor* AKuruGameMode::Hoop(FVector At, FVector Normal, float Rad, float Thick, FLinearColor Col, float ArcDeg, int32 Spokes)
{
	AStaticMeshActor* A = Cast<AStaticMeshActor>(D13Disc(At, Normal, Rad, Col)); A->SetActorScale3D(FVector(1.f)); A->GetStaticMeshComponent()->SetVisibility(false, false);
	UStaticMesh* Cyl = A->GetStaticMeshComponent()->GetStaticMesh(); UMaterialInterface* M = A->GetStaticMeshComponent()->GetMaterial(0);
	auto Rod = [&](FVector C, FVector Dir, float Len, float T)
	{
		UStaticMeshComponent* R = NewObject<UStaticMeshComponent>(A); R->SetStaticMesh(Cyl); R->SetMaterial(0, M); R->SetCollisionEnabled(ECollisionEnabled::NoCollision); R->SetupAttachment(A->GetRootComponent());
		R->SetRelativeLocationAndRotation(C * 100.f, FRotationMatrix::MakeFromZ(Dir).Rotator()); R->SetRelativeScale3D(FVector(T, T, Len)); R->RegisterComponent();
	};
	const int32 N = FMath::Max(8, int32(ArcDeg / 15.f)); const float Da = FMath::DegreesToRadians(ArcDeg) / N;
	for (int32 i = 0; i < N; ++i) { const float a = (i + 0.5f) * Da; Rod(FVector(FMath::Cos(a), FMath::Sin(a), 0) * Rad, FVector(-FMath::Sin(a), FMath::Cos(a), 0), 2.f * Rad * FMath::Sin(Da * 0.5f) * 1.25f, Thick); }
	for (int32 i = 0; i < Spokes; ++i) { const float a = i * 2.f * PI / Spokes; Rod(FVector(FMath::Cos(a), FMath::Sin(a), 0) * Rad * 0.5f, FVector(FMath::Cos(a), FMath::Sin(a), 0), Rad, Thick * 0.6f); }
	if (Spokes) Rod(FVector::ZeroVector, FVector(0, 0, 1), Thick * 2.2f, Thick * 2.6f);
	if (ArcDeg < 359.f) { const float a1 = FMath::DegreesToRadians(ArcDeg); const FVector P0(Rad, 0, 0), P1(FMath::Cos(a1) * Rad, FMath::Sin(a1) * Rad, 0); Rod((P0 + P1) * 0.5f, (P1 - P0).GetSafeNormal(), (P1 - P0).Size(), Thick * 0.25f); }   // the string
	return A;
}
AKuruFigure* AKuruGameMode::D13Abhi(float X, float Z)
{
	AKuruFigure* S = Figures.Contains(TEXT("abhimanyu")) ? Figures[TEXT("abhimanyu")].Get() : CastAs(TEXT("abhimanyu"), TEXT("abhimanyu"), X, Z, 0);
	S->Dy = 0.f; S->Place(X, Z, PI); S->SetPose("stand"); KuruHeld(S, false);
	if (AKuruFigure* A = Figures[TEXT("arjuna")]) { A->Dy = 0.f; A->SetPose("stand"); A->Place(1.5f, 199, 0); }
	Player = S; bRiding = false; bMace = false; CamDist = 4.8f; return S;
}

FKuruTask AKuruGameMode::D13Open()
{
	ResetStage(); ClearDayProps(); Dusk(0.f); const float Hx = D13Home[0], Hz = D13Home[1], Gy = Ground(Hx, Hz);
	PlaceCar(Hx + 30, Hz + 30, PI); AKuruFigure* S = D13Abhi(Hx, Hz); S->Give(1.4f, 0.016f, FLinearColor(0.16f, 0.09f, 0.04f)); S->Face(Hx - 1.4f, Hz - 1.2f);
	AKuruFigure* Y = Spawn(TEXT("yudhishthira"), TEXT("yudhishthira"), Hx - 1.5f, Hz - 1.3f, 0); KuruHeld(Y, false); Y->Face(Hx, Hz); AKuruFigure* Bh = Spawn(TEXT("bhima"), TEXT("bhima"), Hx + 1.6f, Hz - 1.5f, 0); Bh->Face(Hx, Hz);
	AKuruFigure* Su = CastAs(TEXT("sumitra"), TEXT("sumitra"), Hx + 1.8f, Hz + 1.6f, 0); Su->Face(Hx, Hz);
	auto At = [&](AKuruFigure* H, float Dx, float Dz, float Fov = 28.f) { const float Hy = H->Head().Y; Shot(FVector(H->Pos.X + Dx * 1.6f, Hy - 0.05f, H->Pos.Y + Dz * 1.6f), H->Head() - FVector(0, 0.1f, 0), Fov + 4.f); };
	auto Three = [&] { Shot(FVector(Hx + 0.6f, Gy + 1.7f, Hz + 4.2f), FVector(Hx, Gy + 1.35f, Hz - 1), 36.f); };
	bControl = false; Three(); co_await FadeTo(0.f, 1.2f);
	At(Y, 0.9f, 1.3f); co_await Say(TEXT("D13.Open.Yudhishthira.01")); At(Bh, -1.f, 1.4f); co_await Say(TEXT("D13.Open.Bhima.01")); At(Y, 0.9f, 1.3f); co_await Say(TEXT("D13.Open.Yudhishthira.02"));
	At(S, -0.5f, -1.5f, 26.f); co_await Say(TEXT("D13.Open.Abhimanyu.01")); At(Bh, -1.f, 1.4f); co_await Say(TEXT("D13.Open.Bhima.02")); At(S, -0.5f, -1.5f, 26.f); co_await Say(TEXT("D13.Open.Abhimanyu.02"));
	At(Su, -1.1f, -1.f); co_await Say(TEXT("D13.Open.Sumitra.01")); Three(); co_await Say(TEXT("D13.Open.Abhimanyu.03")); co_await FadeTo(1.f, 0.8f);
	// the mouth: the car before the outer ring
	Dusk(0.15f); D13Wheel({ FVector4(12, 30, 0.2f, 0.3f), FVector4(8.2f, 22, -0.2f, 0.4f), FVector4(4.6f, 13, 0.24f, 0.5f) }, { -1.6f, 4.f, 1.f });
	bool bApproach = true;
	OnTick = [this, &bApproach](float Dt)
	{
		if (bApproach && D13Rings[0].A >= -.48f) D13Rings[0].W = 0.f;
		D13Turn_(Dt);
	};
	const float Cx = D13W[0], Cz = D13W[1] + 23, Cy = Ground(Cx, Cz); AKuruFigure* Kr = Figures[TEXT("krishna")]; bKrAfoot = true; Kr->SetActorHiddenInGame(true);
	AKuruFigure* Father = Figures[TEXT("arjuna")];
	Father->SetActorHiddenInGame(true);
	auto PlaceAll = [&](float Z)
	{
		PlaceCar(Cx, Z, PI);
		const float Deck = Ground(Cx, Z) + .87f;
		auto Seat = [Deck](AKuruFigure* Rider, float X, float AtZ, FName Pose)
		{
			Rider->Dy = Deck - AKuruGameMode::Ground(X, AtZ);
			Rider->Place(X, AtZ, PI);
			Rider->SetPose(Pose);
		};
		Seat(Su, Cx - .27f, Z - .36f, "reins");
		Seat(S, Cx + .24f, Z + .42f, "rail");
	};
	PlaceAll(Cz);
	Y->Place(Cx + 2.5f, D13W[1] + 60, PI); Bh->Place(Cx - 1.5f, D13W[1] + 60, PI);
	const FVector High(Cx-3, Cy+37, D13W[1]+6), Centre(Cx,Cy+.5f,D13W[1]);
	const FVector Low(Cx+3.2f,Cy+7.5f,Cz+7), Mouth(Cx,Cy+.2f,D13W[1]+6);
	bControl = false;
	Shot(High,Centre,50.f);
	co_await FadeTo(0.f,1.f);
	const float Start = Time;
	FKuruTask Call = Say(TEXT("D13.Open.Abhimanyu.04")); Call.Start();
	co_await Until([&]
	{
		const float T = FMath::SmoothStep(Start+.55f,Start+4.8f,Time);
		const FVector Eye = FMath::Lerp(High,Low,T) + FVector(0,7,6)*FMath::Sin(T*PI);
		Shot(Eye,FMath::Lerp(Centre,Mouth,T),50.f);
		return T >= 1.f && Call.Done();
	});
	// Leave a full approach window even if the player held the subtitle.
	bApproach = false;
	D13Rings[0].W = .2f;
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D13.Open.Obj")));
	co_await Until([&] { const bool bOk = FMath::Abs(D13Wrap(D13Rings[0].A)) < 0.2f; if (Overlay) { Overlay->SetPrompt(bOk ? FString(TEXT("E · ")) + Story.Text(TEXT("D13.Open.Prompt")) : FString()); Overlay->SetObjective(Story.Text(TEXT("D13.Open.Obj")) + (bOk ? FString() : TEXT("  ·  ") + Story.Text(TEXT("D13.Open.Wait")))); } return bOk && bInteract; });
	if (Overlay) { Overlay->SetPrompt(TEXT("")); Overlay->SetObjective(TEXT("")); }
	D13Rings[0].W = 0.f; D13Rings[0].A = 0.f; if (USoundWave* C = KuruSfx(TEXT("Sfx_Conch"))) Sfx(C, 0.6f);
	{ FKuruTask L = Say(TEXT("D13.Open.Abhimanyu.05")); L.Start(); const float T0 = Time;
	  float Last = T0;
	  co_await Until([&]
	  {
		  const float U = FMath::Clamp((Time - T0) / 3.2f, 0.f, 1.f);
		  const float Z = Cz - 13.5f * U * U * (3.f - 2.f * U);
		  const float Speed = 6.f * 13.5f * U * (1.f - U) / 3.2f;
		  const FVector2D Previous = Figures[TEXT("chariot")]->Pos;
		  PlaceAll(Z);
		  for (int32 h = 0; h < 4; ++h) Figures[FString::Printf(TEXT("horse%d"), h)]->Speed = Speed;
		  RoadDust(Previous, Speed, Time - Last);
		  Last = Time;
		  Shot(FVector(Cx + 3.2f, Cy + 7.5f - U * 3.5f, Z + 7), FVector(D13W[0], Cy + 0.4f, Z - 10), 50.f);
		  return U >= 1.f;
	  });
	  if (USoundWave* D = KuruSfx(TEXT("Sfx_Drum"))) Sfx(D, 0.8f); Shake = 0.2f; co_await Until([&L] { return L.Done(); }); }
	// behind him: the ring shuts and one car stands in the gap
	D13Rings[0].bShut = true; D13Rings[0].W = 0.05f; const float Jx = Cx, Jz = D13W[1] + 14.5f; AKuruFigure* Ja = CastAs(TEXT("jayadratha"), TEXT("jayadratha"), Jx, Jz, 0); Ja->SetPose("stand");
	Bh->Place(Jx - 1.5f, Jz + 9, PI); Y->Place(Jx + 2.5f, Jz + 11, PI); for (int32 i = 0; i < 6; ++i) { AKuruFigure* H = CastAs(TEXT("guard"), FString::Printf(TEXT("own%d"), i), Jx - 6 + i * 2.4f, Jz + 12 + (i % 2) * 1.6f, PI); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); }
	Shot(FVector(Jx + 3.2f, Cy + 1.7f, Jz + 5.5f), Bh->Head() - FVector(0, 0.2f, 0), 34.f); co_await Say(TEXT("D13.Open.Bhima.03")); Shot(FVector(Jx - 1.2f, Cy + 1.6f, Jz + 3.6f), Ja->Head() - FVector(0, 0.15f, 0), 30.f); co_await Say(TEXT("D13.Open.Jayadratha.01"));
	const FVector Riders = (S->Head() + Su->Head()) * .5;
	Su->Face(Cx + 1.3f, Su->Pos.Y + .6f);
	S->Face(Cx + 1.2f, S->Pos.Y - 1.f);
	Shot(Riders + FVector(2.95, .12, -.45), Riders - FVector(0, .18, 0), 29.f);
	co_await Say(TEXT("D13.Open.Sumitra.02"));
	co_await FadeTo(1.f, 0.9f); bCine = false; OnTick = nullptr; bKrAfoot = false; Kr->SetActorHiddenInGame(false);
	Father->SetActorHiddenInGame(false);
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D13Turn()
{
	ResetStage(); ClearDayProps(); Dusk(0.2f); const float Wx = D13W[0], Wz = D13W[1], Gy = Ground(Wx, Wz);
	PlaceCar(Wx + 60, Wz + 90, PI); D13Wheel({ FVector4(12, 30, 0.1f, 0), FVector4(8.2f, 22, -0.11f, 0), FVector4(4.6f, 13, 0.13f, 0) }, { 2.2f, 4.f, 1.f });
	AKuruFigure* S = D13Abhi(Wx + 1, Wz + 2); AKuruFigure* Ro = CastAs(TEXT("roha"), TEXT("roha"), Wx + 2.2f, Wz + 2.6f, 0); Ro->Face(S->Pos.X, S->Pos.Y); S->Face(Ro->Pos.X, Ro->Pos.Y);
	// what is left of the car
	AActor* Rim = Hoop(FVector(Wx - 1.6f, Gy + 0.14f, Wz - 0.6f), FVector(0.2f, 1, 0.1f), 0.62f, 0.09f, FLinearColor(0.1f, 0.05f, 0.02f), 360.f, 8);
	AKuruFigure* Wreck = Spawn(TEXT("broken_car"), TEXT("chariot"), Wx - 2.25f, Wz - 1.5f, .55f);
	for (UStaticMeshComponent* Part : TInlineComponentArray<UStaticMeshComponent*>(Wreck))
	{
		const FString N = Part->GetStaticMesh()->GetName();
		Part->SetVisibility(N == TEXT("Chariot_Body") || N == TEXT("Chariot_Trim") ||
			N == TEXT("Chariot_Floor") || N == TEXT("Chariot_Panels"));
	}
	Wreck->Roll = 56.f;
	Wreck->Dy = .12f;
	Wreck->Apply();
	bool bFollow = false, bWalls = false, bWaiting = false; float Warned = -99.f; FVector2D Last = S->Pos; TOptional<FKuruTask> Bark;
	const bool bLagTest = bAuto && FParse::Param(FCommandLine::Get(), TEXT("KuruLagRoha"));
	// Follow the lane rather than cutting across a ring that has already closed.
	auto AlongLane = [&, Centre = FVector2D(Wx,Wz)](FVector2D From, FVector2D To)
	{
		if (!D13Rings[2].bShut) return To;
		const float R = D13Rings[D13Rings[1].bShut ? 0 : 1].R - 1.8f;
		const float A = FMath::Atan2(From.X - Wx, From.Y - Wz);
		const float Delta = D13Wrap(FMath::Atan2(To.X - Wx, To.Y - Wz) - A);
		if (FMath::Abs(Delta) * R < 2.4f) return To;
		const float Step = A + FMath::Sign(Delta) * 2.4f / R;
		return Centre + FVector2D(FMath::Sin(Step), FMath::Cos(Step)) * R;
	};
	OnTick = [&](float Dt)
	{
		D13Turn_(Dt);
		if (bFollow)
		{
			const bool bPauseRoha = bLagTest && Warned < 0 && D13Rings[2].bShut;
			if (!bPauseRoha && FVector2D::Distance(S->Pos, Ro->Pos) > 2.2f)
			{
				Ro->WalkTo = AlongLane(Ro->Pos, S->Pos);
				Ro->WalkSpeed = 1.9f;
			}
			else { Ro->WalkTo.Reset(); Ro->Speed = 0.f; Ro->Face(S->Pos.X, S->Pos.Y); }
		}
		if (bWalls && bControl)
		{
			bool bBack = D13Blocked(Last, S->Pos); const float D1 = FVector2D::Distance(S->Pos, Ro->Pos), D0 = FVector2D::Distance(Last, Ro->Pos);
			const float Spread = FMath::SmoothStep(2.8f,5.5f,D1);
			CamDist = FMath::FInterpTo(CamDist,7.5f+Spread*6.f,Dt,5.f);
			if (!bBack && (D1 > 5.5f || bWaiting) && D1 > D0)
			{
				bBack = true;
				if (!bWaiting)
				{
					bWaiting = true;
					Warned = Time;
					if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D13.Turn.Behind")));
					if (!Bark || Bark->Done()) { Bark.Emplace(Say(TEXT("D13.Turn.Roha.Behind"))); Bark->Start(); }
					UE_LOG(LogKuru, Display, TEXT("KURU Roha left behind"));
				}
			}
			if (bWaiting && D1 < 3.5f)
			{
				bWaiting = false;
				UE_LOG(LogKuru, Display, TEXT("KURU Roha caught up"));
				if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D13.Turn.Obj")));
			}
			if (bBack) { S->Pos = Last; S->Apply(); }
		}
		Last = S->Pos;
	};
	auto Two = [&] { TwoShot(S, Ro, 3.9f, FVector2D(1,-2)); };
	auto OnS = [&] { FrontShot(S, 1.85f, 1.3f, 32.f); };
	auto OnR = [&] { FrontShot(Ro, 1.65f, -1.25f, 25.f); };
	bControl = false; Shot(FVector(Wx + 4, Gy + 13, Wz + 15), FVector(Wx, Gy + 0.3f, Wz), 50.f); co_await FadeTo(0.f, 1.2f); co_await Say(TEXT("D13.Turn.Abhimanyu.01"));
	OnR(); co_await Say(TEXT("D13.Turn.Roha.01"), Ro);
	OnS(); co_await Say(TEXT("D13.Turn.Abhimanyu.02"));
	OnR(); co_await Say(TEXT("D13.Turn.Roha.02"), Ro);
	OnS(); co_await Say(TEXT("D13.Turn.Abhimanyu.03"));
	Two(); co_await Say(TEXT("D13.Turn.Roha.03")); co_await Say(TEXT("D13.Turn.Abhimanyu.04")); bCine = false;
	// walk: Roha keeps to him at a wounded man's pace
	WalkPartner = Ro;
	CamDist = 7.5f; CamPitch = 0.55f; bControl = true; bFollow = true; bWalls = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D13.Turn.Obj")));
	auto Pass = [&](int32 K) -> FKuruTask
	{
		D13Rings[K].Gw = 3.f / D13Rings[K].R;
		co_await Until([&, K] { const FVector2D G = D13Gap(K, -1.6f); Nav = bAuto ? AlongLane(S->Pos,G) : G; if (Marker) { Marker->SetActorLocation(ToUE(G.X, Ground(G.X, G.Y) + 0.3f, G.Y)); Marker->SetActorHiddenInGame(false); }
			const bool bOk = FVector2D::Distance(S->Pos, G) < 2.4f && FVector2D::Distance(S->Pos, Ro->Pos) < 4.5f; if (Overlay) Overlay->SetPrompt(bOk ? FString(TEXT("E · ")) + Story.Text(TEXT("D13.Turn.Gap")) : FString()); return bOk && bInteract; });
		if (Overlay) Overlay->SetPrompt(TEXT("")); if (Marker) Marker->SetActorHiddenInGame(true); Nav.Reset();
	};
	// through a ring together, then it shuts behind
	auto Thru = [&](int32 K) -> FKuruTask
	{
		bControl = false; bFollow = false; const FVector2D A = D13Gap(K, 2.f), B = D13Gap(K, 1.5f); const float W0 = D13Rings[K].W; D13Rings[K].W = 0.f;
		S->WalkTo = A; S->WalkSpeed = 2.2f; Ro->WalkTo = B + FVector2D(-0.8f, 0.6f); Ro->WalkSpeed = 2.2f; co_await Until([&] { return !S->WalkTo.IsSet(); }); co_await Wait(0.6f);
		D13Rings[K].W = W0; D13Rings[K].bShut = true; bFollow = true; bControl = true;
	};
	co_await Pass(2); { FKuruTask L = Say(TEXT("D13.Turn.Abhimanyu.05")); L.Start(); co_await Thru(2); co_await Until([&L] { return L.Done(); }); bCine = false; }
	co_await Pass(1); co_await Thru(1); co_await Pass(0); bFollow = false; bControl = false; Ro->WalkTo.Reset(); S->Speed = 0.f; Ro->Speed = 0.f; D13Rings[0].W = 0.f; if (Bark) co_await Until([&] { return Bark->Done(); });
	// the last ring: one thing to send out
	WalkPartner.Reset();
	const FVector2D Gp = D13Gap(0, -1.8f), Out = D13Gap(0, 5.f);
	{ const FVector2D In = (FVector2D(Wx, Wz) - S->Pos).GetSafeNormal(); Ro->Place(S->Pos.X - In.Y * 1.3f, S->Pos.Y + In.X * 1.3f, 0); } S->Face(Ro->Pos.X, Ro->Pos.Y); Ro->Face(S->Pos.X, S->Pos.Y);
	{ const FVector2D M = (S->Pos + Ro->Pos) / 2, In = (FVector2D(Wx, Wz) - M).GetSafeNormal(); const float G = Ground(M.X, M.Y); Shot(FVector(M.X + In.X * 3.1f, G + 1.6f, M.Y + In.Y * 3.1f), FVector(M.X, G + 1.3f, M.Y), 36.f); }
	co_await Say(TEXT("D13.Turn.Abhimanyu.06")); co_await Say(TEXT("D13.Turn.Roha.04")); co_await Say(TEXT("D13.Turn.Abhimanyu.07"));
	co_await Choose(Story.Text(TEXT("D13.Turn.Heading")), { TEXT("D13.Turn.Choice.Name"), TEXT("D13.Turn.Choice.Call") }); const bool bName = ChoiceIndex == 0;
	if (bName) { co_await Say(TEXT("D13.Turn.Abhimanyu.Name")); co_await Say(TEXT("D13.Turn.Roha.Name")); } else { co_await Say(TEXT("D13.Turn.Abhimanyu.Call")); co_await Say(TEXT("D13.Turn.Roha.Call")); }
	co_await Say(TEXT("D13.Turn.Abhimanyu.08")); Shot(FVector(Gp.X + (Wx - Gp.X) * 0.3f, Gy + 2.4f, Gp.Y + (Wz - Gp.Y) * 0.3f), FVector(Out.X, Gy + 1, Out.Y), 40.f);
	Ro->WalkTo = Out; Ro->WalkSpeed = 2.1f; co_await Wait(3.4f); D13Rings[0].bShut = true; D13Rings[0].W = 0.07f; co_await Wait(2.2f);
	if (!bName) { for (int32 i = 0; i < 4; ++i) { if (USoundWave* C = KuruSfx(TEXT("Sfx_Conch"))) Sfx(C, 0.3f, i < 3 ? 1.4f : 1.1f); co_await Wait(0.45f); } co_await Wait(1.6f); }
	// he goes back for the wheel; the rings draw in. Nothing after this is shown.
	S->WalkTo = FVector2D(Wx - 1.2f, Wz + 0.2f); S->WalkSpeed = 3.2f; Shot(FVector(Wx + 4, Gy + 9, Wz + 11), FVector(Wx, Gy + 0.4f, Wz), 46.f); for (FD13Ring& R : D13Rings) { R.Gw = 0.f; R.bShut = true; }
	co_await Until([&] { return !S->WalkTo.IsSet(); }); S->Speed = 0.f; S->Face(Wx, Wz + 30); if (Rim) Rim->Destroy();
	Hoop(S->Head() + FVector(0.5f, -0.95f, 0.25f), FVector(0.3f, 0.1f, 1), 0.62f, 0.09f, FLinearColor(0.1f, 0.05f, 0.02f), 360.f, 8); S->SetPose("windup");
	Shot(FVector(S->Pos.X + 0.6f, Gy + 1.5f, S->Pos.Y + 2.6f), FVector(S->Pos.X, Gy + 1.4f, S->Pos.Y), 32.f); co_await Say(TEXT("D13.Turn.Abhimanyu.09"));
	Shot(FVector(Wx + 2, Gy + 13, Wz + 8), FVector(Wx, Gy, Wz), 44.f); D13Rings[0].To = 5.4f; D13Rings[1].To = 3.9f; D13Rings[2].To = 2.4f; co_await FadeTo(1.f, 4.5f); co_await Wait(1.5f);
	bCine = false; OnTick = nullptr; D13Rings.Reset(); CamDist = 4.8f; CamPitch = 0.2f;
	const FString Picked = bName ? TEXT("passed_a_name") : TEXT("passed_the_call");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::D13Close()
{
	ResetStage(); ClearDayProps(); Dusk(1.f); const bool bName = Story.Value(TEXT("D13.Passed")) == TEXT("passed_a_name"); const float Sx = D13Home[0], Sz = D13Home[1] + 14, Gy = Ground(Sx, Sz);
	if (Figures.Contains(TEXT("abhimanyu"))) Figures[TEXT("abhimanyu")]->Place(300, 300, 0);
	const float Kx = D13Home[0] + 3, Kz = D13Home[1] - 16; PlaceCar(Kx, Kz, 0); AKuruFigure* A = Figures[TEXT("arjuna")]; Player = A; Mount(); AKuruFigure* Kr = Figures[TEXT("krishna")]; Kr->SetActorHiddenInGame(false);
	AKuruFigure* Y = Spawn(TEXT("yudhishthira"), TEXT("yudhishthira"), Sx - 0.9f, Sz + 0.4f, PI); KuruHeld(Y, false); Y->SetPose("sit"); Y->Dy = -0.4f; Y->Apply();
	AKuruFigure* Bh = Spawn(TEXT("bhima"), TEXT("bhima"), Sx + 1.3f, Sz + 0.8f, PI); Bh->SetPose("sit"); Bh->Dy = -0.4f; Bh->Apply();
	Prop(TEXT("Cylinder"), FVector(Sx + 0.2f, Gy + 0.2f, Sz + 0.75f), FVector(0.42f, 0.42f, 0.2f), FLinearColor(0.08f, 0.05f, 0.03f)); Prop(TEXT("Cube"), FVector(Sx + 0.2f, Gy + 0.2f, Sz + 0.75f), FVector(3.6f, 0.36f, 0.36f), FLinearColor(0.08f, 0.05f, 0.03f));
	AKuruFigure* Ro = CastAs(TEXT("roha"), TEXT("roha"), Sx + 3.4f, Sz - 0.6f, PI);
	for (int32 i = 0; i < 8; ++i) { const float An = i / 8.f * 6.283f + 0.3f; AKuruFigure* H = CastAs(TEXT("guard"), FString::Printf(TEXT("own%d"), i), Sx + FMath::Sin(An) * (6 + i % 3), Sz + 1 + FMath::Cos(An) * (5 + i % 2), An); H->SetPose("stand"); }
	bControl = false; Shot(FVector(Kx + 2.4f, Gy + 2.2f, Kz + 5.5f), A->Head() - FVector(0, 0.3f, 0), 34.f); co_await FadeTo(0.f, 1.6f); co_await Wait(1.2f); co_await Say(TEXT("D13.Close.Arjuna.01")); co_await Say(TEXT("D13.Close.Krishna.01")); bCine = false;
	bRiding = false; A->Dy = 0.f; A->Place(Kx - 1.6f, Kz + 1.5f, 0); A->SetPose("stand"); CamYaw = 0; CamPitch = 0.2f; bControl = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D13.Close.Obj")));
	MoveScale = 0.6f; co_await Reach(Sx, Sz - 2.4f, Story.Text(TEXT("D13.Close.Prompt")), 2.2f); MoveScale = 1.f; bControl = false; A->Speed = 0.f; A->Face(Y->Pos.X, Y->Pos.Y);
	auto OnA = [&] { Shot(FVector(Sx - 1.6f, Gy + 1.5f, Sz - 0.4f), FVector(A->Pos.X, Gy + 1.5f, A->Pos.Y), 30.f); };
	auto Sat = [&](AKuruFigure* H, float Dx) { Shot(FVector(H->Pos.X + Dx * 1.5f, Gy + H->Height * 0.6f, H->Pos.Y - 2.9f), FVector(H->Pos.X, Gy + H->Height * 0.56f, H->Pos.Y), 32.f); };
	auto OnR = [&] { Shot(FVector(Ro->Pos.X - 1.4f, Ro->Head().Y, Ro->Pos.Y - 2.3f), Ro->Head() - FVector(0, 0.1f, 0), 32.f); };
	OnA(); co_await Say(TEXT("D13.Close.Arjuna.02")); Sat(Y, 0.8f); co_await Say(TEXT("D13.Close.Yudhishthira.01")); Sat(Bh, -0.8f); co_await Say(TEXT("D13.Close.Bhima.01")); Sat(Y, 0.8f); co_await Say(TEXT("D13.Close.Yudhishthira.02")); OnA(); co_await Wait(2.2f);
	Ro->Face(A->Pos.X, A->Pos.Y);
	if (bName) { OnR(); co_await Say(TEXT("D13.Close.Roha.Name")); OnA(); co_await Say(TEXT("D13.Close.Arjuna.Name")); }
	else { OnR(); co_await Say(TEXT("D13.Close.Roha.Call")); Sat(Bh, -0.8f); co_await Say(TEXT("D13.Close.Bhima.Call")); OnA(); co_await Say(TEXT("D13.Close.Arjuna.Call")); }
	co_await Say(TEXT("D13.Close.Arjuna.03")); Shot(FVector(Kx - 2.f, Ground(Kx, Kz) + 1.9f, Kz + 2.6f), Kr->Head() - FVector(0, 0.2f, 0), 28.f); co_await Say(TEXT("D13.Close.Krishna.02"));
	Shot(FVector(Sx + 0.4f, Gy + 1.5f, Sz + 1.6f), FVector(A->Pos.X, Gy + 1.5f, A->Pos.Y), 28.f); co_await Wait(1.f); co_await Say(TEXT("D13.Close.Arjuna.04")); co_await Wait(1.2f);
	co_await FadeTo(1.f, 1.8f); bCine = false;
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}

// ---- Day 14: "The Sun's Edge". The sun is the clock; the one thing that cannot be hurried is the horses' water at noon. ----
static const float D14A[2] = { 4, 44 }, D14T[2] = { 0, -74 }, D14B[2] = { 0, -118 }, D14J[2] = { 0, -176 };

void AKuruGameMode::D14Sun(int32 N, const TCHAR* Obj)
{
	if (Overlay) Overlay->SetObjective(Story.Text(Obj) + TEXT("  ·  ") + Story.Text(FString::Printf(TEXT("D14.Sun.%d"), N)));
}
// a car of the other side, with its pair and a bowman in it
AKuruFigure* AKuruGameMode::D14Car(const FString& Id, float X, float Z, float Yaw, const TCHAR* Role)
{
	const float Sn = FMath::Sin(Yaw), Cs = FMath::Cos(Yaw), Y0 = Ground(X, Z);
	Spawn(Id + TEXT("_car"), TEXT("chariot"), X, Z, Yaw);
	for (int32 h = 0; h < 2; ++h) { const float Lx = h ? 0.5f : -0.5f; AKuruFigure* Hs = Spawn(FString::Printf(TEXT("%s_h%d"), *Id, h), TEXT("horse"), X + Lx * Cs + 3.f * Sn, Z - Lx * Sn + 3.f * Cs, Yaw, 0.92f); Hs->bHorse = true; Hs->Off = h * 0.31f; Hs->Sway = h * 1.9f; }
	AKuruFigure* R = CastAs(Role, Id, X + (-0.24f * Cs - 0.42f * Sn), Z + (0.24f * Sn - 0.42f * Cs), Yaw);
	R->Dy = Y0 + 0.87f - Ground(R->Pos.X, R->Pos.Y); R->Give(1.5f, 0.016f, FLinearColor(0.16f, 0.09f, 0.04f)); R->SetPose("bow"); R->Apply(); return R;
}
// the host on either side of the road, so the way through is a lane and not a plain
void AKuruGameMode::D14Host(const TArray<float>& Zs, FVector2D Face, const TCHAR* Tag)
{
	for (int32 i = 0; i < Zs.Num(); ++i) for (int32 Sd = -1; Sd <= 1; Sd += 2)
	{
		const float Z = Zs[i], X = Sd * (15.f + (i % 2) * 5); const FString Id = FString::Printf(TEXT("%s%d%s"), Tag, i, Sd > 0 ? TEXT("r") : TEXT("l"));
		if ((i + (Sd > 0)) % 3 == 0) Elephant(Id + TEXT("e"), X + Sd * 6, Z - 4, FMath::Atan2(Face.X - X, Face.Y - Z), 1.05f, TEXT("soldier"));
		else D14Car(Id + TEXT("c"), X + Sd * 4, Z - 3, FMath::Atan2(Face.X - X, Face.Y - Z), TEXT("rival"));
		for (int32 j = 0; j < 7; ++j) { AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("%s%d"), *Id, j), X + Sd * j * 1.9f, Z + (j % 2) * 1.4f, 0); H->Face(Face.X, Face.Y); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); }
	}
}
TArray<AKuruFigure*> AKuruGameMode::D14Line(const TCHAR* Tag, float X, float Z, int32 N, FVector2D Face)
{
	TArray<AKuruFigure*> Men;
	for (int32 i = 0; i < N; ++i) { AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("%s%d"), Tag, i), X + (i - (N - 1) / 2.f) * 2.1f, Z + (i % 2) * 1.5f, 0); H->Face(Face.X, Face.Y); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); Men.Add(H); }
	return Men;
}
FKuruTask AKuruGameMode::D14Loose(TArray<AKuruFigure*> Men, int32 N)
{
	if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("D14.Loose"))); co_await Wait(0.25f); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT(""));
	AKuruFigure* A = Figures[TEXT("arjuna")]; A->SetPose("windup"); co_await Wait(0.3f); A->SetPose("bow"); if (USoundWave* T = KuruSfx(TEXT("Sfx_Twang"))) Sfx(T, 0.8f);
	const float Cx = Figures[TEXT("chariot")]->Pos.X; TArray<AKuruFigure*> S; for (AKuruFigure* H : Men) if (H->PoseName != FName("lie")) S.Add(H);
	S.Sort([Cx](const AKuruFigure& P, const AKuruFigure& Q) { return FMath::Abs(P.Pos.X - Cx) < FMath::Abs(Q.Pos.X - Cx); }); if (S.Num() > N) S.SetNum(N);
	for (AKuruFigure* H : S) { Loose(A->Head() - FVector(0, 0.3f, 0), H->Head() - FVector(0, 0.4f, 0)); H->WalkTo.Reset(); H->Speed = 0.f; H->SetPose("lie"); KuruHeld(H, false); co_await Wait(0.08f); }
	if (USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Drum, 0.5f, 1.3f); Shake = 0.12f; co_await Wait(0.4f);
}
void AKuruGameMode::D14Light(float Sun, float Sky, FLinearColor Col)
{
	if (SunLight) { SunBase = Sun; SunLight->SetIntensity(Sun); SunLight->SetLightColor(Col); } if (SkyFill) { SkyBase = Sky; SkyFill->SetIntensity(Sky); }
}

// dawn to noon: round the teacher and through the lines, with the sun counted aloud
FKuruTask AKuruGameMode::D14Open()
{
	ResetStage(); ClearDayProps(); if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true); D14Light(6.f, 0.9f, FLinearColor(1.f, 0.5f, 0.3f));
	const float Ax = D14A[0], Az = D14A[1]; PlaceCar(Ax, Az, PI); Player = Figures[TEXT("arjuna")]; Mount(); Player->SetPose("rail"); bControl = false; AKuruFigure* A = Player; AKuruFigure* Kr = Figures[TEXT("krishna")]; AKuruFigure* C = Figures[TEXT("chariot")];
	AKuruFigure* Dr = D14Car(TEXT("drona"), 0, 10, FMath::Atan2(Ax - 0.f, Az - 10.f), TEXT("drona"));
	D14Host({ 8, -24, -50 }, FVector2D(Ax, 40), TEXT("ho"));
	TArray<AKuruFigure*> L0 = D14Line(TEXT("la"), 0, 5, 9, FVector2D(Ax, Az)), L1 = D14Line(TEXT("lb"), 2, -26, 9, FVector2D(2, 40)), L2 = D14Line(TEXT("lc"), -2, -52, 9, FVector2D(-2, 40));
	auto Gc = [&] { return Ground(C->Pos.X, C->Pos.Y); };
	auto OnK = [&] { Shot(FVector(C->Pos.X - 1.9f, Gc() + 1.9f, C->Pos.Y - 2.6f), Kr->Head() - FVector(0, 0.2f, 0), 28.f); }; auto OnA = [&] { Shot(FVector(C->Pos.X + 1.9f, Gc() + 2.f, C->Pos.Y - 2.4f), A->Head() - FVector(0, 0.2f, 0), 28.f); };
	auto Ride = [&] { bCine = false; CamYaw = C->YawRad; };
	Shot(FVector(Ax + 3, Gc() + 2.4f, Az + 6), FVector(Ax - 30, Gc() + 6, Az - 60), 40.f); co_await FadeTo(0.f, 1.4f); D14Sun(1, TEXT("D14.Open.Obj"));
	co_await Say(TEXT("D14.Open.Krishna.01")); OnA(); co_await Say(TEXT("D14.Open.Arjuna.01")); OnK(); co_await Say(TEXT("D14.Open.Krishna.02"));
	Ride(); D14Light(9.f, 1.1f, FLinearColor(1.f, 0.6f, 0.36f)); co_await DriveTo({ FVector2D(Ax, 32), FVector2D(3, 22) }, 8.f);
	Shot(FVector(C->Pos.X + 2.4f, Gc() + 2.2f, C->Pos.Y + 2), Dr->Head() - FVector(0, 0.15f, 0), 20.f); co_await Say(TEXT("D14.Open.Drona.01")); OnA(); co_await Say(TEXT("D14.Open.Arjuna.02"));
	// round him, not through him
	Ride(); co_await DriveTo({ FVector2D(9, 16), FVector2D(10, 8), FVector2D(5, 0) }, 7.f); Dr->Face(C->Pos.X, C->Pos.Y);
	{ FKuruTask S1 = Say(TEXT("D14.Open.Drona.02")); S1.Start(); co_await DriveTo({ FVector2D(2, -8), FVector2D(2, -14) }, 8.f); co_await Until([&S1] { return S1.Done(); }); }
	D14Sun(2, TEXT("D14.Open.Obj")); A->SetPose("bow");
	{ FKuruTask S1 = Say(TEXT("D14.Open.Krishna.03")); S1.Start(); co_await D14Loose(L1, 4); co_await D14Loose(L1, 3); Dusk(0.f); A->SetPose("rail"); co_await DriveTo({ FVector2D(2, -30), FVector2D(-2, -40) }, 9.f); co_await Until([&S1] { return S1.Done(); }); }
	A->SetPose("bow"); { FKuruTask S1 = Say(TEXT("D14.Open.Arjuna.03")); S1.Start(); co_await D14Loose(L2, 4); co_await Until([&S1] { return S1.Done(); }); }
	D14Sun(3, TEXT("D14.Open.Obj")); { FKuruTask S1 = Say(TEXT("D14.Open.Krishna.04")); S1.Start(); co_await D14Loose(L2, 3); A->SetPose("rail");
	  co_await DriveTo({ FVector2D(-2, -56), FVector2D(D14T[0], D14T[1] + 6), FVector2D(D14T[0], D14T[1]) }, 6.f); co_await Until([&S1] { return S1.Done(); }); }
	OnK(); co_await Say(TEXT("D14.Open.Krishna.05"));
	co_await FadeTo(1.f, 0.9f); bCine = false;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

// noon: water out of dry ground, and the time a horse takes to drink
FKuruTask AKuruGameMode::D14Turn()
{
	ResetStage(); ClearDayProps(); if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true); Dusk(0.f);
	const float Tx = D14T[0], Tz = D14T[1], Gy = Ground(Tx, Tz), Hz = Tz - 4.2f, Pz = Tz - 5.9f;
	PlaceCar(Tx, Tz, PI); Player = Figures[TEXT("arjuna")]; Mount(); Player->SetPose("rail"); bControl = false; AKuruFigure* A = Player; AKuruFigure* Kr = Figures[TEXT("krishna")];
	D14Line(TEXT("lw"), 0, Tz - 30, 11, FVector2D(Tx, Tz)); D14Host({ Tz - 30, Tz + 26 }, FVector2D(Tx, Tz), TEXT("hw"));
	auto OnK = [&] { Shot(FVector(Tx - 1.9f, Gy + 1.9f, Tz - 2.6f), Kr->Head() - FVector(0, 0.2f, 0), 28.f); }; auto OnA = [&] { Shot(FVector(Tx + 1.9f, Gy + 2.f, Tz - 2.4f), A->Head() - FVector(0, 0.2f, 0), 28.f); };
	auto Wide = [&] { Shot(FVector(Tx + 8, Gy + 2.4f, Tz + 1.5f), FVector(Tx, Gy + 0.9f, Tz - 5.5f), 42.f); };
	OnA(); co_await FadeTo(0.f, 1.f); D14Sun(3, TEXT("D14.Turn.Obj")); co_await Say(TEXT("D14.Turn.Arjuna.01")); OnK(); co_await Say(TEXT("D14.Turn.Krishna.01")); OnA(); co_await Say(TEXT("D14.Turn.Arjuna.02"));
	Wide(); if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("D14.Turn.Strike"))); co_await Wait(0.25f); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT(""));
	A->SetPose("windup"); co_await Wait(0.3f); A->SetPose("bow"); if (USoundWave* T = KuruSfx(TEXT("Sfx_Twang"))) Sfx(T, 0.8f);
	Loose(A->Head() - FVector(0, 0.3f, 0), FVector(Tx + 1.5f, Gy, Hz - 1.5f)); if (USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Drum, 0.7f, 0.7f); Shake = 0.3f;
	// the water rises round the horses' feet: a dark wet margin and the pool inside it
	AActor* Wet = D13Disc(FVector(Tx, Gy + 0.02f, Pz), FVector(0, 1, 0), 5.3f, FLinearColor(0.11f, 0.075f, 0.045f)); AActor* Pool = D13Disc(FVector(Tx, Gy + 0.035f, Pz), FVector(0, 1, 0), 4.6f, FLinearColor(0.035f, 0.07f, 0.075f));
	{ const FVector S0 = Wet->GetActorScale3D(), S1 = Pool->GetActorScale3D(); const float T0 = Time; co_await Until([&] { const float U = FMath::Clamp((Time - T0) / 3.f, 0.01f, 1.f); Wet->SetActorScale3D(FVector(S0.X * U, S0.Y * U, 0.01f)); Pool->SetActorScale3D(FVector(S1.X * U * U, S1.Y * U * U, 0.012f)); return U >= 1.f; }); }
	// the roof of arrows: four bundles of shafts and a lattice across them
	{ const FLinearColor Reed(0.25f, 0.17f, 0.07f); static const float Cn[4][2] = { { -3.4f, -3.4f }, { 3.4f, -3.4f }, { -3.4f, 3.4f }, { 3.4f, 3.4f } };
	  for (int32 c = 0; c < 4; ++c) for (int32 j = 0; j < 3; ++j) Prop(TEXT("Cylinder"), FVector(Tx + Cn[c][0] + j * 0.08f, Gy + 1.65f, Pz + Cn[c][1] + (j % 2) * 0.08f), FVector(0.04f, 0.04f, 3.3f), Reed);
	  for (int32 i = 0; i < 60; ++i) { const float U = i / 59.f * 6.8f - 3.4f; Prop(TEXT("Cube"), FVector(Tx + (i % 2 ? U : 0), Gy + 3.3f + (i % 3) * 0.02f, Pz + (i % 2 ? 0 : U)), FVector(7.2f, 0.022f, 0.022f), Reed, (i % 2 ? 90.f : 0.f) + (i * 7 % 5 - 2) * 1.2f); } }
	if (USoundWave* Bell = KuruSfx(TEXT("Sfx_Bell"))) Sfx(Bell, 0.4f, 0.6f);
	OnK(); co_await Say(TEXT("D14.Turn.Krishna.02"));
	// on foot: the team out of harness in the water, Krishna at the leader's head
	bRiding = false; bKrAfoot = true; static const float HS[4][3] = { { -2.6f, -5.0f, 0.5f }, { -0.9f, -6.8f, -0.3f }, { 0.9f, -5.0f, 0.25f }, { 2.4f, -6.6f, -0.6f } };
	for (int32 h = 0; h < 4; ++h) { AKuruFigure* Hs = Figures[FString::Printf(TEXT("horse%d"), h)]; Hs->Speed = 0.f; Hs->Place(Tx + HS[h][0], Tz + HS[h][1], PI + HS[h][2]); }
	Kr->Dy = 0.f; Kr->Place(Tx + 3.3f, Tz - 7.4f, 0); Kr->Face(Tx + 2.4f, Tz - 6.6f); Kr->SetPose("work"); KuruHeld(Kr, false);
	A->Dy = 0.f; A->Place(Tx + 3.2f, Tz + 0.5f, PI); A->Face(Tx, Hz); A->SetPose("stand"); CamYaw = PI; D14Sun(4, TEXT("D14.Turn.Obj"));
	Wide(); co_await Say(TEXT("D14.Turn.Arjuna.03")); co_await Say(TEXT("D14.Turn.Krishna.03"));
	Shot(FVector(Tx + 4.6f, Gy + 1.5f, Tz - 11.4f), FVector(Tx + 1.2f, Gy + 1.05f, Tz - 6.2f), 38.f);
	co_await Choose(Story.Text(TEXT("D14.Turn.Heading")), { TEXT("D14.Turn.Choice.Stay"), TEXT("D14.Turn.Choice.Watch") }); const bool bStay = ChoiceIndex == 0; bCine = false; bControl = true; CamYaw = PI;
	if (bStay)
	{
		co_await Reach(Tx + 3.4f, Tz - 5.9f, Story.Text(TEXT("D14.Turn.Hold")), 1.5f); bControl = false; A->Place(Tx + 3.3f, Tz - 5.8f, 0); A->Face(Tx + 2.4f, Tz - 6.6f); A->SetPose("support");
		Shot(FVector(Tx + 6.2f, Gy + 1.6f, Tz - 3.6f), FVector(Tx + 2.9f, Gy + 1.25f, Tz - 6.4f), 34.f); co_await Say(TEXT("D14.Turn.Krishna.Stay")); co_await Say(TEXT("D14.Turn.Arjuna.Stay")); co_await Wait(2.5f);
		if (USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Drum, 0.3f, 1.6f); co_await Say(TEXT("D14.Turn.Krishna.Stay2"));
	}
	else
	{
		{ FKuruTask S1 = Say(TEXT("D14.Turn.Arjuna.Watch")); S1.Start(); co_await Reach(Tx + 1, Tz - 12.5f, Story.Text(TEXT("D14.Turn.Stand")), 1.6f); bControl = false; A->Face(Tx, Tz - 40); A->SetPose("bow"); co_await Until([&S1] { return S1.Done(); }); }
		Shot(FVector(Tx + 3, Gy + 1.7f, Hz - 4.6f), A->Head() - FVector(0, 0.2f, 0), 36.f); co_await Say(TEXT("D14.Turn.Krishna.Watch"));
		Shot(FVector(A->Pos.X + 1.4f, Gy + 1.8f, A->Pos.Y + 2.6f), FVector(Tx, Gy + 1.2f, Tz - 34), 40.f); co_await Wait(3.5f); co_await Say(TEXT("D14.Turn.Arjuna.Watch2"));
	}
	// the time it takes
	Wide(); D14Sun(5, TEXT("D14.Turn.Obj")); D14Light(10.f, 1.1f, FLinearColor(1.f, 0.6f, 0.34f)); co_await Wait(5.f); co_await Say(TEXT("D14.Turn.Krishna.04")); A->SetPose("stand"); co_await Say(TEXT("D14.Turn.Arjuna.04")); co_await Say(TEXT("D14.Turn.Krishna.05"));
	co_await FadeTo(1.f, 0.9f); bCine = false; bKrAfoot = false;
	const FString Picked = bStay ? TEXT("stayed_with_horses") : TEXT("kept_watch");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

// afternoon to sunset: the arm, the covered sun, the shot
FKuruTask AKuruGameMode::D14Close()
{
	ResetStage(); ClearDayProps(); if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true); Dusk(0.35f); const bool bStay = Story.Value(TEXT("D14.Water")) == TEXT("stayed_with_horses");
	const float Bx = D14B[0], Bz = D14B[1], Jx = D14J[0], Jz = D14J[1], Gy = Ground(Bx, Bz);
	PlaceCar(Bx, Bz, PI); Player = Figures[TEXT("arjuna")]; Mount(); Player->SetPose("bow"); bControl = false; AKuruFigure* A = Player; AKuruFigure* Kr = Figures[TEXT("krishna")]; AKuruFigure* C = Figures[TEXT("chariot")];
	const float Sx = Bx + 5.5f, Sz = Bz - 4.5f; AKuruFigure* Sa = CastAs(TEXT("satyaki"), TEXT("satyaki"), Sx, Sz, 0); Sa->Face(Sx + 2, Sz); Sa->SetPose("slump"); KuruHeld(Sa, false);
	AKuruFigure* Bu = CastAs(TEXT("bhurishravas"), TEXT("bhurishravas"), Sx + 1.f, Sz + 0.3f, 0); Bu->Face(Sx, Sz); Bu->Give(0.9f, 0.014f, FLinearColor(0.6f, 0.6f, 0.64f)); Bu->SetPose("strike");
	D14Host({ Bz - 22, Jz + 34, Jz + 6 }, FVector2D(Bx, Bz), TEXT("hc"));
	for (int32 i = 0; i < 6; ++i) D14Car(FString::Printf(TEXT("sx%d"), i), Jx + (i - 2.5f) * 5.5f, Jz + 5 + (i % 2) * 2, 0, i == 0 ? TEXT("karna") : i == 1 ? TEXT("kripa") : i == 2 ? TEXT("shalya") : i == 3 ? TEXT("duryodhana") : i == 4 ? TEXT("duhshasana") : TEXT("rival"));
	TArray<AKuruFigure*> Six = D14Line(TEXT("six"), Jx, Jz + 9.5f, 12, FVector2D(Bx, Bz)); AKuruFigure* Ja = CastAs(TEXT("jayadratha"), TEXT("jayadratha"), Jx, Jz, 0); KuruHeld(Ja, false);
	for (int32 i = 0; i < 6; ++i) { AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("jg%d"), i), Jx + (i - 2.5f) * 1.6f, Jz + 2.5f, 0); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); }
	auto Gc = [&] { return Ground(C->Pos.X, C->Pos.Y); };
	auto OnK = [&] { Shot(FVector(C->Pos.X - 1.9f, Gc() + 1.9f, C->Pos.Y - 2.6f), Kr->Head() - FVector(0, 0.2f, 0), 28.f); }; auto OnA = [&] { Shot(FVector(C->Pos.X + 1.9f, Gc() + 2.f, C->Pos.Y - 2.4f), A->Head() - FVector(0, 0.2f, 0), 28.f); };
	auto Two = [&] { Shot(FVector(Sx - 2.2f, Gy + 1.5f, Sz + 3.2f), FVector(Sx + 0.6f, Gy + 1.f, Sz), 34.f); };
	USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum")); USoundWave* Twang = KuruSfx(TEXT("Sfx_Twang"));
	auto Press = [&]() -> FKuruTask { if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("D14.Loose"))); co_await Wait(0.25f); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT("")); A->SetPose("windup"); co_await Wait(0.3f); A->SetPose("bow"); if (Twang) Sfx(Twang, 0.8f); };
	Two(); co_await FadeTo(0.f, 1.f); D14Sun(5, TEXT("D14.Close.Obj")); co_await Say(TEXT("D14.Close.Krishna.01")); OnA(); co_await Say(TEXT("D14.Close.Arjuna.01")); OnK(); co_await Say(TEXT("D14.Close.Krishna.02"));
	Two(); co_await Press(); Loose(A->Head() - FVector(0, 0.3f, 0), Bu->Head() - FVector(0, 0.3f, 0)); if (Drum) Sfx(Drum, 0.6f); Bu->SetPose("stand"); KuruHeld(Bu, false);
	Prop(TEXT("Cube"), FVector(Sx + 1.5f, Gy + 0.03f, Sz + 1.f), FVector(0.9f, 0.05f, 0.012f), FLinearColor(0.6f, 0.6f, 0.64f), 35.f); Bu->Face(C->Pos.X, C->Pos.Y); co_await Wait(1.f);
	Shot(FVector(Sx - 0.8f, Gy + 1.6f, Sz + 2.f), Bu->Head() - FVector(0, 0.15f, 0), 28.f); co_await Say(TEXT("D14.Close.Bhurishravas.01")); OnA(); co_await Say(TEXT("D14.Close.Arjuna.02"));
	// he sits down to die; Satyaki gets up. Seen from the car, at a distance.
	Shot(FVector(Sx - 3, Gy + 1.9f, Sz + 4.5f), FVector(Sx + 2, Gy + 0.8f, Sz - 0.4f), 38.f); Bu->WalkTo = FVector2D(Sx + 4, Sz - 1); Bu->WalkSpeed = 1.2f; co_await Wait(2.6f); Bu->WalkTo.Reset(); Bu->Speed = 0.f; Bu->SetPose("sit"); co_await Say(TEXT("D14.Close.Krishna.03"));
	Sa->SetPose("stand"); co_await Wait(0.8f); Sa->WalkTo = FVector2D(Sx + 3.2f, Sz - 0.8f); Sa->WalkSpeed = 2.4f; OnK(); co_await Say(TEXT("D14.Close.Krishna.04"));
	Shot(FVector(Sx - 2, Gy + 1.8f, Sz + 3.6f), FVector(Sx + 3.4f, Gy + 0.9f, Sz - 0.8f), 34.f); Sa->WalkTo.Reset(); Sa->Speed = 0.f; Sa->Face(Bu->Pos.X, Bu->Pos.Y); Sa->SetPose("strike"); co_await Wait(0.7f); if (Drum) Sfx(Drum, 0.6f, 0.9f); Bu->SetPose("lie");
	Dusk(0.8f); OnA(); co_await Say(TEXT("D14.Close.Arjuna.03"));
	// on, to the six
	bCine = false; CamYaw = C->YawRad; A->SetPose("rail"); co_await DriveTo({ FVector2D(Bx - 2, Bz - 14), FVector2D(Jx, Jz + 30), FVector2D(Jx, Jz + 22) }, 10.f); D14Sun(6, TEXT("D14.Close.Obj")); A->SetPose("bow");
	const float Jy = Ground(Jx, Jz + 22); auto Far = [&] { Shot(FVector(Jx + 3, Jy + 2.6f, Jz + 26), FVector(Jx, Jy + 1.2f, Jz + 4), 30.f); };
	Far(); co_await Say(TEXT("D14.Close.Krishna.05")); OnA(); co_await Say(TEXT("D14.Close.Arjuna.04")); OnK(); co_await Say(TEXT("D14.Close.Krishna.06"));
	// the sun is covered
	Shot(FVector(Jx + 5, Jy + 2.f, Jz + 19.5f), FVector(Jx - 60, Jy + 20, Jz + 40), 44.f); D14Sun(7, TEXT("D14.Close.Obj"));
	{ const float T0 = Time; co_await Until([&] { const float U = FMath::Clamp((Time - T0) / 3.5f, 0.f, 1.f); D14Light(FMath::Lerp(5.8f, 0.25f, U), FMath::Lerp(0.8f, 0.22f, U), FMath::Lerp(FLinearColor(1.f, 0.42f, 0.2f), FLinearColor(0.4f, 0.5f, 0.8f), U)); return U >= 1.f; }); } co_await Wait(0.7f);
	for (AKuruFigure* H : Six) { H->SetPose("stand"); } Ja->WalkTo = FVector2D(Jx + 1, Jz + 15); Ja->WalkSpeed = 2.2f; Far(); co_await Wait(5.5f); Ja->WalkTo.Reset(); Ja->Speed = 0.f; Ja->Face(C->Pos.X, C->Pos.Y); Ja->SetPose("point");
	Shot(FVector(Ja->Pos.X + 1.f, Jy + 1.6f, Ja->Pos.Y + 2.4f), Ja->Head() - FVector(0, 0.1f, 0), 28.f); co_await Say(TEXT("D14.Close.Jayadratha.01"));
	Dusk(0.9f); D14Sun(8, TEXT("D14.Close.Obj")); OnK(); co_await Say(TEXT("D14.Close.Krishna.07"));
	Far(); co_await Press(); Loose(A->Head() - FVector(0, 0.3f, 0), Ja->Head() - FVector(0, 0.1f, 0)); if (Drum) Sfx(Drum, 0.8f); Shake = 0.3f;
	Shot(FVector(Jx + 2.6f, Jy + 1.6f, Jz + 17.5f), FVector(Ja->Pos.X, Jy + 1.f, Ja->Pos.Y), 34.f); Ja->SetPose("slump"); co_await Wait(0.6f); Ja->SetPose("lie"); co_await Wait(1.8f);
	OnA(); co_await Say(TEXT("D14.Close.Arjuna.05")); OnK(); co_await Say(TEXT("D14.Close.Krishna.08")); OnA(); co_await Say(bStay ? TEXT("D14.Close.Arjuna.Stay") : TEXT("D14.Close.Arjuna.Watch"));
	if (Drum) Sfx(Drum, 0.7f, 0.8f); Dusk(1.f); Shot(FVector(Jx + 5, Jy + 3, Jz + 30), FVector(Jx - 30, Jy + 4, Jz - 40), 42.f); co_await Wait(1.2f); co_await Say(TEXT("D14.Close.Krishna.09"));
	co_await FadeTo(1.f, 1.8f); bCine = false; ClearDayProps();
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}

// ---- Night of Day 14: "The Night That Continued". Vasu's count comes back; Ghatotkacha answers it until Karna's dart. ----
static const float DNHome[2] = { 6, 30 }, DNVasu[2] = { 9, 33 }, DNKarna[2] = { 2, -46 }, DNFall[2] = { 2, -30 };

AActor* AKuruGameMode::DNLight(FVector At, float Lumens, FLinearColor C, float Radius)
{
	AActor* A = GetWorld()->SpawnActor<AActor>(ToUE(At.X, At.Y, At.Z), FRotator::ZeroRotator); UPointLightComponent* L = NewObject<UPointLightComponent>(A); A->SetRootComponent(L); L->RegisterComponent(); L->SetMobility(EComponentMobility::Movable);
	L->SetWorldLocation(ToUE(At.X, At.Y, At.Z)); L->SetIntensity(Lumens); L->SetLightColor(C); L->SetAttenuationRadius(Radius); L->SetCastShadows(false); DayProps.Add(A); return A;
}
void AKuruGameMode::DNStage(float Night, const TArray<FVector>& Torches, bool bLit)
{
	ResetStage(); ClearDayProps(); SetNight(Night); if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true);
	if (SunLight) { SunLight->SetLightColor(FMath::Lerp(FLinearColor(1.f, 0.62f, 0.5f), FLinearColor(0.45f, 0.56f, 1.f), Night)); SunBase = FMath::Lerp(2.6f, 0.3f, Night); SunLight->SetIntensity(SunBase); }
	if (SkyFill) { SkyBase = FMath::Lerp(0.55f, 0.16f, Night); SkyFill->SetIntensity(SkyBase); SkyFill->SetLightColor(FMath::Lerp(FLinearColor(1.f, 0.85f, 0.8f), FLinearColor(0.55f, 0.68f, 1.f), Night)); }
	if (AKuruFigure* A = Figures[TEXT("arjuna")]) { bRiding = false; A->Dy = 0.f; A->SetPose("stand"); A->Place(1.5f, 199, 0); }
	for (const FVector& T : Torches)
	{
		const float Y = Ground(T.X, T.Y); Prop(TEXT("Cylinder"), FVector(T.X, Y + 1.15f, T.Y), FVector(0.07f, 0.07f, 2.3f), FLinearColor(0.045f, 0.022f, 0.01f)); Prop(TEXT("Cone"), FVector(T.X, Y + 2.35f, T.Y), FVector(0.2f, 0.2f, -0.3f), FLinearColor(0.01f, 0.007f, 0.005f));
		if (bLit) { Prop(TEXT("Sphere"), FVector(T.X, Y + 2.6f, T.Y), FVector(0.15f, 0.15f, 0.3f), FLinearColor(140.f, 60.f, 10.f)); DNLight(FVector(T.X, Y + 2.8f, T.Y), T.Z > 0 ? T.Z * 2600.f : 9000.f, FLinearColor(1.f, 0.55f, 0.22f), T.Z > 0 ? 3400.f : 1500.f); }
	}
}
AKuruFigure* AKuruGameMode::DNVasuDrum()
{
	const float Y = Ground(DNVasu[0], DNVasu[1]); Prop(TEXT("Cylinder"), FVector(DNVasu[0], Y + 0.31f, DNVasu[1] - 0.7f), FVector(0.64f, 0.64f, 0.62f), FLinearColor(0.14f, 0.045f, 0.012f)); Prop(TEXT("Cylinder"), FVector(DNVasu[0], Y + 0.625f, DNVasu[1] - 0.7f), FVector(0.6f, 0.6f, 0.012f), FLinearColor(0.74f, 0.62f, 0.38f));
	AKuruFigure* V = CastAs(TEXT("vasu"), TEXT("vasu"), DNVasu[0], DNVasu[1], PI); KuruHeld(V, false); V->SetPose("work"); return V;
}
// one bar of the count: three and one
FKuruTask AKuruGameMode::DNBar(float Vol)
{
	static const float W[4] = { 0.f, 0.32f, 0.32f, 0.66f }; USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum"));
	for (int32 i = 0; i < 4; ++i) { co_await Wait(W[i]); if (Drum) Sfx(Drum, Vol, i == 3 ? 0.75f : 1.f); }
}
AKuruFigure* AKuruGameMode::DNBody()
{
	AKuruFigure* G = D04Ghat(DNFall[0], DNFall[1], 3.4f); G->Face(DNFall[0] - 1, DNFall[1] - 30); G->SetPose("lie"); G->Dy = -0.25f; G->Apply(); KuruHeld(G, false); return G;
}

FKuruTask AKuruGameMode::D14NOpen()
{
	const float Hx = DNHome[0], Hz = DNHome[1], Kx = DNKarna[0], Kz = DNKarna[1], Gy = Ground(Hx, Hz), Ky = Ground(Kx, Kz);
	DNStage(1.f, { FVector(Hx + 3, Hz + 2.4f, 26), FVector(Hx - 4, Hz - 3, 0), FVector(12, 20, 0), FVector(-8, 16, 0), FVector(4, 6, 22), FVector(-6, -6, 0), FVector(10, -10, 0), FVector(0, -22, 22), FVector(-10, -30, 0), FVector(12, -34, 0), FVector(Kx + 4, Kz + 2, 26), FVector(Kx - 6, Kz - 2, 0), FVector(-16, -44, 0), FVector(18, -48, 0) }, true);
	AKuruFigure* Gh = D04Ghat(Hx - 1.4f, Hz, 1.f); Player = Gh; bRiding = false; bMace = false; CamDist = 5.6f; bControl = false;
	AKuruFigure* B = D04Bhima(Hx + 0.6f, Hz + 0.4f, true); Player = Gh; bMace = false; B->Face(Gh->Pos.X, Gh->Pos.Y); Gh->Face(B->Pos.X, B->Pos.Y);
	AKuruFigure* Kr = Figures[TEXT("krishna")]; bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(Hx + 1.8f, Hz - 1.4f, 0); Kr->Face(Gh->Pos.X, Gh->Pos.Y); Kr->SetPose("stand"); KuruHeld(Kr, false);
	AKuruFigure* V = DNVasuDrum();
	AKuruFigure* Ka = CastAs(TEXT("karna"), TEXT("karna"), Kx, Kz, 0); Ka->Give(1.5f, 0.016f, FLinearColor(0.16f, 0.09f, 0.04f)); Ka->SetPose("bow");
	TArray<AKuruFigure*> Foes; for (int32 r = 0; r < 3; ++r) for (int32 i = 0; i < 9; ++i) { AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("nf%d_%d"), r, i), Kx + (i - 4) * 2.2f + r * 0.6f, Kz + 8 + r * 7 + (i % 2), 0); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); Foes.Add(H); }
	for (int32 i = 0; i < 8; ++i) { AKuruFigure* H = CastAs(TEXT("guard"), FString::Printf(TEXT("np%d"), i), Hx - 9 + i * 2.6f, Hz - 8 - (i % 2) * 1.5f, PI); H->Give(2.3f, 0.02f, FLinearColor(0.1f, 0.07f, 0.05f)); H->SetPose("spear"); }
	auto Home = [&] { Shot(FVector(Hx - 0.1f, Gy + 1.8f, Hz + 4.8f), FVector(Hx - 0.2f, Gy + 1.55f, Hz), 40.f); };
	Home(); co_await FadeTo(0.f, 1.6f);
	co_await Say(TEXT("D14N.Open.Ghat.01")); co_await Say(TEXT("D14N.Open.Bhima.01")); Shot(FVector(Hx - 0.4f, Gy + 1.7f, Hz - 3.6f), Kr->Head() - FVector(0, 0.15f, 0), 30.f); co_await Say(TEXT("D14N.Open.Krishna.01")); Home(); co_await Say(TEXT("D14N.Open.Bhima.02")); co_await Say(TEXT("D14N.Open.Ghat.02"));
	Shot(FVector(DNVasu[0] - 2.2f, Gy + 1.5f, DNVasu[1] - 2.6f), FVector(V->Pos.X, Gy + 1.2f, V->Pos.Y), 34.f); co_await Say(TEXT("D14N.Open.Vasu.01")); co_await DNBar(0.6f); Home(); co_await Say(TEXT("D14N.Open.Ghat.03")); co_await Say(TEXT("D14N.Open.Bhima.03")); co_await Say(TEXT("D14N.Open.Ghat.04"));
	// out toward Karna: each answered count is heard at home, and the sky turns a little more his
	bCine = false; bControl = true; CamYaw = PI; static const float Marks[3][2] = { { 4, 8 }, { 0, -10 }, { DNFall[0], DNFall[1] + 4 } };
	for (int32 n = 1; n <= 3; ++n)
	{
		if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D14N.Open.Obj"))); co_await Reach(Marks[n - 1][0], Marks[n - 1][1], TEXT(""), 3.f);
		for (bool bGot = false; !bGot;) { co_await DNBar(0.45f); if (Overlay) { Overlay->SetObjective(Story.Text(TEXT("D14N.Count"))); Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("D14N.Answer"))); } const float T0 = Time; co_await Until([&] { if (bInteract) bGot = true; return bGot || Time - T0 > 1.5f; }); if (Overlay) Overlay->SetPrompt(TEXT("")); }
		Gh->SetPose("point"); if (USoundWave* C = KuruSfx(TEXT("Sfx_Conch"))) Sfx(C, 0.8f, 0.45f); Shake = 0.35f;
		{ const float K = 1.f + 0.5f * n; Gh->SetActorScale3D(FVector(1.22f * K)); Gh->Height = 1.7f * 1.22f * K; } CamDist = 5.6f + n * 0.9f; FovWarp = 5.f * n;
		if (n == 1) { if (SunLight) { SunLight->SetLightColor(FLinearColor(0.42f, 0.5f, 0.95f)); SunBase = 1.6f; SunLight->SetIntensity(SunBase); } if (SkyFill) { SkyBase = 0.3f; SkyFill->SetIntensity(SkyBase); SkyFill->SetLightColor(FLinearColor(0.45f, 0.8f, 0.7f)); } }
		FKuruTask S1 = Say(n == 1 ? TEXT("D14N.Open.Bhima.04") : TEXT("D14N.Open.Bhima.05")); if (n < 3) S1.Start();
		for (int32 i = (n - 1) * 9; i < n * 9; ++i) { AKuruFigure* F = Foes[i]; KuruHeld(F, false); F->SetPose("stand"); F->WalkTo = FVector2D(F->Pos.X * 1.8f + (F->Pos.X > Kx ? 9 : -9), Kz - 14); F->WalkSpeed = 3.6f; }
		co_await Wait(1.2f); Gh->SetPose("stand"); if (n < 3) co_await Until([&S1] { return S1.Done(); });
	}
	// Karna and the dart
	bControl = false; Gh->Speed = 0.f; Gh->Face(Kx, Kz); AKuruFigure* Cry = Foes[20]; Cry->WalkTo.Reset(); Cry->Speed = 0.f; Cry->Place(Kx + 1.8f, Kz + 1.6f, 0); Cry->Face(Kx, Kz); Ka->Face(Cry->Pos.X, Cry->Pos.Y);
	DNLight(FVector(Kx + 0.6f, Ky + 2.4f, Kz + 2.6f), 30000.f, FLinearColor(1.f, 0.6f, 0.3f), 1200.f);
	auto OnKa = [&] { Shot(FVector(Kx - 1.f, Ky + 1.7f, Kz + 3.2f), Ka->Head() - FVector(0, 0.15f, 0), 28.f); }; auto OnC = [&] { Shot(FVector(Kx - 1.4f, Ky + 1.7f, Kz - 1.2f), Cry->Head() - FVector(0, 0.15f, 0), 30.f); };
	OnC(); co_await Say(TEXT("D14N.Open.Kaurava.01"), Cry); OnKa(); co_await Say(TEXT("D14N.Open.Karna.01")); OnC(); co_await Say(TEXT("D14N.Open.Kaurava.02"), Cry); OnKa(); Ka->Face(Gh->Pos.X, Gh->Pos.Y); co_await Say(TEXT("D14N.Open.Karna.02"));
	const float Gz = Gh->Pos.Y, Gx = Gh->Pos.X, Gg = Ground(Gx, Gz); Shot(FVector(Gx + 3.5f, Gg + 1.4f, Gz + 7), FVector(Gx, Gg + 2.6f, Gz), 40.f); co_await Say(TEXT("D14N.Open.Ghat.05"));
	// the dart: one line of light across the dark, and the false sky goes out
	Shot(FVector((Kx + Gx) / 2 + 9, Ky + 1.5f, (Kz + Gz) / 2 + (Gz > Kz ? -1.f : 1.f) * 3), FVector((Kx + Gx) / 2, Ky + 2.4f, (Kz + Gz) / 2), 62.f); Ka->SetPose("windup"); co_await Wait(0.7f); Ka->SetPose("strike");
	{ AActor* L = DNLight(FVector(Kx, Ky + 1.8f, Kz), 90000.f, FLinearColor(1.f, 0.9f, 0.6f), 2400.f); const FVector A(Kx, Ky + 1.8f, Kz), C(Gx, Gg + 2.6f, Gz); AActor* Dart = D13Disc(A, (C - A).GetSafeNormal(), 0.03f, FLinearColor(30.f, 22.f, 8.f)); Dart->SetActorScale3D(FVector(0.14f, 0.14f, 4.f)); if (USoundWave* Bell = KuruSfx(TEXT("Sfx_Bell"))) Sfx(Bell, 0.7f, 1.8f);
	  const float T0 = Time; float Last = 0.f; co_await Until([&] { const float U = FMath::Clamp((Time - T0) / 2.4f, 0.f, 1.f); const FVector P = FMath::Lerp(A, C, U); L->SetActorLocation(ToUE(P.X, P.Y, P.Z)); Dart->SetActorLocation(ToUE(P.X, P.Y, P.Z)); if (U - Last > 0.04f) { Loose(FMath::Lerp(A, C, Last), P); Last = U; } return U >= 1.f; }); L->SetActorLocation(ToUE(0, -500, 0)); Dart->SetActorHiddenInGame(true); }
	if (USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Drum, 1.f, 0.6f); Shake = 0.6f; FovWarp = 0.f; Gh->SetPose("slump");
	if (SunLight) { SunLight->SetLightColor(FLinearColor(0.45f, 0.56f, 1.f)); SunBase = 0.3f; SunLight->SetIntensity(SunBase); } if (SkyFill) { SkyBase = 0.16f; SkyFill->SetIntensity(SkyBase); SkyFill->SetLightColor(FLinearColor(0.55f, 0.68f, 1.f)); } co_await Wait(1.f);
	Shot(FVector(Gx + 5, Gg + 1.2f, Gz + 9), FVector(Gx, Gg + 3, Gz), 44.f); co_await Say(TEXT("D14N.Open.Ghat.06"));
	{ const float T0 = Time; co_await Until([&] { const float U = FMath::Clamp((Time - T0) / 2.2f, 0.f, 1.f); Gh->SetActorScale3D(FVector(1.22f * (2.5f + 0.9f * U))); return U >= 1.f; }); } if (USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Drum, 1.f, 0.4f); Shake = 0.9f;
	co_await FadeTo(1.f, 0.5f); bCine = false; CamDist = 0.f;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

// the count, and no answer
FKuruTask AKuruGameMode::D14NTurn()
{
	const float Hx = DNHome[0], Hz = DNHome[1], Fx = DNFall[0], Fz = DNFall[1], Gy = Ground(DNVasu[0], DNVasu[1]), Fy = Ground(Fx, Fz);
	DNStage(1.f, { FVector(Hx + 3, Hz + 2.4f, 20), FVector(4, 6, 0), FVector(0, -22, 0), FVector(DNKarna[0] + 4, DNKarna[1] + 2, 0) }, true);
	if (Figures.Contains(TEXT("bhima"))) Figures[TEXT("bhima")]->Place(300, 300, 0); if (AKuruFigure* Kr = Figures[TEXT("krishna")]) { bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(302, 300, 0); }
	AKuruFigure* M = CastAs(TEXT("mitra"), TEXT("mitra"), DNVasu[0] - 2.2f, DNVasu[1] - 0.6f, 0); KuruHeld(M, false); Player = M; bRiding = false; bMace = false; CamDist = 4.4f; bControl = false; AKuruFigure* V = DNVasuDrum(); M->Face(V->Pos.X, V->Pos.Y); M->SetPose("support"); DNBody();
	// the hand lamp: a small flame and a real light, carried
	AActor* Lp = DNLight(FVector(M->Pos.X, Gy + 1.3f, M->Pos.Y), 16000.f, FLinearColor(1.f, 0.62f, 0.28f), 1500.f); AActor* Fl = D13Disc(FVector(M->Pos.X, Gy + 1.2f, M->Pos.Y), FVector(0, 1, 0), 0.05f, FLinearColor(140.f, 80.f, 20.f)); Fl->SetActorScale3D(FVector(0.07f, 0.07f, 0.12f));
	bool bCarry = true, bGoing = true; float BarT = 0.f; int32 Hit = 0; USoundWave* Drum = KuruSfx(TEXT("Sfx_Drum")); FVector Set(Fx + 1.6f, Fy + 0.12f, Fz + 2.6f);
	OnTick = [this, M, Lp, Fl, Drum, &bCarry, &bGoing, &Set, BarT, Hit](float Dt) mutable
	{
		const FVector P = bCarry ? M->Head() + FVector(FMath::Sin(M->YawRad) * 0.35f, -0.45f, FMath::Cos(M->YawRad) * 0.35f) : Set; Fl->SetActorLocation(ToUE(P.X, P.Y, P.Z)); Lp->SetActorLocation(ToUE(P.X, P.Y + 0.2f, P.Z));
		if (!bGoing) return; static const float Beats[4] = { 0.f, 0.32f, 0.64f, 1.3f }; BarT += Dt; if (BarT > 3.2f) { BarT = 0.f; Hit = 0; }
		if (Drum && Hit < 4 && BarT >= Beats[Hit]) { const float D = FVector2D::Distance(M->Pos, FVector2D(DNVasu[0], DNVasu[1])); Sfx(Drum, FMath::Max(0.08f, 0.6f * 14 / (D + 14)), Hit == 3 ? 0.75f : 1.f); ++Hit; }
	};
	bGoing = false; Shot(FVector(DNVasu[0] - 3.6f, Gy + 1.6f, DNVasu[1] - 3.4f), FVector(DNVasu[0] - 0.8f, Gy + 1.2f, DNVasu[1]), 36.f); co_await FadeTo(0.f, 1.6f);
	co_await DNBar(0.6f); co_await Say(TEXT("D14N.Turn.Vasu.01")); co_await Wait(1.6f); co_await DNBar(0.6f); co_await Wait(1.8f); V->Face(M->Pos.X, M->Pos.Y); co_await Say(TEXT("D14N.Turn.Vasu.02")); co_await Say(TEXT("D14N.Turn.Mitra.01"));
	bCine = false; bControl = true; CamYaw = PI; bGoing = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D14N.Turn.Obj")));
	co_await Reach(Fx + 4, Fz + 12, TEXT(""), 3.f); co_await Say(TEXT("D14N.Turn.Mitra.02")); co_await Reach(Fx + 2.2f, Fz + 3.4f, TEXT(""), 2.f); bControl = false; M->Speed = 0.f; M->Face(Fx, Fz);
	auto Wide = [&] { Shot(FVector(Fx + 6, Fy + 2.4f, Fz + 8), FVector(Fx, Fy + 0.8f, Fz), 44.f); };
	Wide(); co_await Say(TEXT("D14N.Turn.Vasu.03"));
	co_await Choose(Story.Text(TEXT("D14N.Turn.Heading")), { TEXT("D14N.Turn.Choice.Carry"), TEXT("D14N.Turn.Choice.Stay") }); const bool bWord = ChoiceIndex == 0;
	Shot(FVector(Fx + 4.6f, Fy + 1.5f, Fz + 6.4f), M->Head() - FVector(0, 0.2f, 0), 34.f);
	if (bWord) { co_await Say(TEXT("D14N.Turn.Mitra.Carry")); M->SetPose("work"); co_await Wait(0.8f); bCarry = false; M->SetPose("stand"); M->WalkTo = FVector2D(Hx, Hz); M->WalkSpeed = 1.6f; Wide(); co_await Wait(4.f); }
	else { co_await Say(TEXT("D14N.Turn.Mitra.Stay")); bCarry = false; M->SetPose("sit"); M->Dy = -0.52f; M->Apply(); Wide(); co_await Wait(4.f); }
	bGoing = false; co_await FadeTo(1.f, 1.4f); OnTick = nullptr; bCine = false; CamDist = 0.f;
	const FString Picked = bWord ? TEXT("carried_word_to_bhima") : TEXT("stayed_by_him");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

// dawn: Bhima at the place
FKuruTask AKuruGameMode::D14NClose()
{
	const float Fx = DNFall[0], Fz = DNFall[1], Fy = Ground(Fx, Fz); const bool bStay = Story.Value(TEXT("D14N.Dawn")) == TEXT("stayed_by_him");
	DNStage(0.f, { FVector(0, -22, 0), FVector(Fx - 9, Fz + 6, 0) }, false);
	AKuruFigure* B = D04Bhima(Fx + 5, Fz + 22, true); bControl = false; DNBody();
	Prop(TEXT("Sphere"), FVector(Fx + 1.6f, Fy + 0.06f, Fz + 2.6f), FVector(0.16f, 0.16f, 0.08f), FLinearColor(0.45f, 0.3f, 0.1f)); if (bStay) { Prop(TEXT("Sphere"), FVector(Fx + 1.6f, Fy + 0.14f, Fz + 2.6f), FVector(0.05f, 0.05f, 0.1f), FLinearColor(140.f, 80.f, 20.f)); DNLight(FVector(Fx + 1.6f, Fy + 0.4f, Fz + 2.6f), 9000.f, FLinearColor(1.f, 0.62f, 0.28f), 900.f); }
	AKuruFigure* M = CastAs(TEXT("mitra"), TEXT("mitra"), Fx + 2.6f, Fz + 3.4f, 0); KuruHeld(M, false); M->Face(Fx, Fz); if (bStay) { M->SetPose("sit"); M->Dy = -0.52f; M->Apply(); }
	const float Vx = Fx + 7, Vz = Fz + 9, Vy = Ground(Vx, Vz); AKuruFigure* V = CastAs(TEXT("vasu"), TEXT("vasu"), Vx, Vz, 0); KuruHeld(V, false); V->Face(Fx, Fz); V->SetPose("work"); Prop(TEXT("Cylinder"), FVector(Vx, Vy + 0.31f, Vz - 0.7f), FVector(0.64f, 0.64f, 0.62f), FLinearColor(0.14f, 0.045f, 0.012f)); Prop(TEXT("Cylinder"), FVector(Vx, Vy + 0.625f, Vz - 0.7f), FVector(0.6f, 0.6f, 0.012f), FLinearColor(0.74f, 0.62f, 0.38f));
	AKuruFigure* Kr = Figures[TEXT("krishna")]; bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(Fx + 9.5f, Fz + 20, 0); Kr->SetPose("stand"); KuruHeld(Kr, false);
	AKuruFigure* Ar = Figures[TEXT("arjuna")]; Ar->Place(Fx + 11, Fz + 20.6f, 0); Ar->Face(Kr->Pos.X, Kr->Pos.Y); Kr->Face(Ar->Pos.X, Ar->Pos.Y); KuruHeld(Ar, false); B->Face(Kr->Pos.X, Kr->Pos.Y);
	Shot(FVector(Kr->Pos.X - 2.2f, Fy + 1.7f, Kr->Pos.Y + 2.6f), FVector(Kr->Pos.X + 0.7f, Fy + 1.45f, Kr->Pos.Y + 0.3f), 34.f); co_await FadeTo(0.f, 1.8f);
	co_await Say(TEXT("D14N.Close.Krishna.01")); co_await Say(TEXT("D14N.Close.Arjuna.01")); Kr->Face(B->Pos.X, B->Pos.Y); co_await Say(TEXT("D14N.Close.Krishna.02"));
	bCine = false; bControl = true; CamYaw = PI; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D14N.Close.Obj")));
	{ FKuruTask S1 = Say(bStay ? TEXT("D14N.Close.Bhima.Stay") : TEXT("D14N.Close.Bhima.Carry")); S1.Start(); co_await Reach(Fx + 3.2f, Fz + 2.2f, Story.Text(TEXT("D14N.Close.Kneel")), 1.8f); bControl = false; B->Speed = 0.f; co_await Until([&S1] { return S1.Done(); }); }
	B->Face(Fx, Fz); B->SetPose("sit"); B->Dy = -0.52f; B->Apply(); bMace = false; KuruHeld(B, false);
	Shot(FVector(Fx + 7, Fy + 1.3f, Fz + 5.5f), FVector(Fx + 1.5f, Fy + 0.9f, Fz + 1), 40.f); if (bStay) { M->Dy = 0.f; M->SetPose("stand"); } co_await Say(bStay ? TEXT("D14N.Close.Mitra.Stay") : TEXT("D14N.Close.Mitra.Carry")); co_await Say(TEXT("D14N.Close.Bhima.01"));
	co_await Say(TEXT("D14N.Close.Bhima.02")); Shot(FVector(Fx + 5.2f, Fy + 1.5f, Fz + 6.6f), V->Head() - FVector(0, 0.2f, 0), 34.f); co_await Say(TEXT("D14N.Close.Vasu.01")); co_await Say(TEXT("D14N.Close.Bhima.03"));
	auto Wide = [&] { Shot(FVector(Fx + 9, Fy + 2.6f, Fz + 11), FVector(Fx + 1, Fy + 0.8f, Fz), 44.f); };
	Wide(); co_await DNBar(0.7f); co_await Wait(2.6f); co_await DNBar(0.7f); co_await Wait(2.6f);
	Shot(FVector(Fx + 0.6f, Fy + 0.8f, Fz + 4.4f), FVector(B->Pos.X, Fy + 0.95f, B->Pos.Y), 30.f); co_await Say(TEXT("D14N.Close.Bhima.04")); co_await Wait(1.2f); Shot(FVector(Fx + 1.4f, Fy + 1.5f, Fz + 6.4f), FVector(B->Pos.X, Fy + 1.2f, B->Pos.Y), 34.f); co_await Say(TEXT("D14N.Close.Krishna.03")); co_await Say(TEXT("D14N.Close.Bhima.05"));
	Wide(); co_await DNBar(0.7f); co_await Wait(1.8f);
	co_await FadeTo(1.f, 2.f); bCine = false; bKrAfoot = false; CamDist = 0.f; B->Dy = 0.f; if (Figures.Contains(TEXT("ghatotkacha"))) Figures[TEXT("ghatotkacha")]->SetActorHiddenInGame(true); ClearDayProps();
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}

// ---- Day 15: "What Was Heard". One sentence, and the three places it was heard from. Drona's death is not shown. ----
static const float D15C0[2] = { 6, 44 }, D15Conch[2] = { 11, 30 }, D15Ele[2] = { -9, 20 }, D15K[2] = { 4, 6 }, D15D[2] = { 2, -18 };

// the field between the two cars: the king's car (a hand's breadth clear of the ground until he speaks), Drona's, both lines, the flanks, the conches, the elephant
void AKuruGameMode::D15Stage(float Dusk_, float Lift, bool bDrona, bool bFlanks)
{
	ResetStage(); ClearDayProps(); Dusk(Dusk_); if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true);
	const float Kx = D15K[0], Kz = D15K[1], Ky = Ground(Kx, Kz);
	AKuruFigure* C = Spawn(TEXT("d15_kcar"), TEXT("chariot"), Kx, Kz, PI); C->Dy = Lift; C->Apply();
	for (int32 h = 0; h < 2; ++h) { AKuruFigure* Hs = Spawn(FString::Printf(TEXT("d15_kh%d"), h), TEXT("horse"), Kx + (h ? 0.5f : -0.5f), Kz - 3.f, PI, 0.92f); Hs->bHorse = true; Hs->Off = h * 0.31f; Hs->Sway = h * 1.9f; }
	AKuruFigure* Dv = CastAs(TEXT("indrasena"), TEXT("indrasena"), Kx - 0.27f, Kz - 0.1f, PI); KuruHeld(Dv, false); Dv->Dy = Ky + 0.87f + Lift - Ground(Dv->Pos.X, Dv->Pos.Y); Dv->SetPose("stand"); Dv->Apply();
	AKuruFigure* Y = CastAs(TEXT("yudhishthira"), TEXT("yudhishthira"), D15C0[0], D15C0[1], PI); KuruHeld(Y, false); Y->SetPose("stand"); Player = Y; bRiding = false; bMace = false; CamDist = 5.2f;
	if (bDrona) { AKuruFigure* Dr = D14Car(TEXT("drona"), D15D[0], D15D[1], 0, TEXT("drona")); Dr->Face(Kx, Kz); }
	for (int32 i = 0; i < 14; ++i) { const float X = D15D[0] + (i - 6.5f) * 2.4f; if (FMath::Abs(X - D15D[0]) < 3) continue; AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("kf%d"), i), X, D15D[1] - 7 - (i % 2) * 1.4f, 0); H->Give(2.3f, 0.02f, D11Dark); H->SetPose("spear"); }
	for (int32 i = 0; i < 14; ++i) { const float X = Kx + (i - 6.5f) * 2.4f; if (FMath::Abs(X - Kx) < 4) continue; AKuruFigure* H = CastAs(TEXT("guard"), FString::Printf(TEXT("pf%d"), i), X, Kz + 8 + (i % 2) * 1.4f, PI); H->Give(2.3f, 0.02f, D11Dark); H->SetPose("spear"); }
	if (bFlanks) { int32 n = 0; for (float Z = 14; Z <= 50; Z += 9) for (int32 s = -1; s <= 1; s += 2) { const float X = s * (17 + (n % 3) * 3); const int32 m = n++ % 4;
		if (m == 1) Elephant(FString::Printf(TEXT("d15_fe%d"), n), X + s * 7, Z + 2, PI, 1.05f, TEXT("soldier"));
		for (int32 j = 0; j < 6; ++j) { AKuruFigure* H = CastAs(TEXT("guard"), FString::Printf(TEXT("fl%d_%d"), n, j), X + s * (j % 3) * 1.7f, Z + (j > 2) * 1.5f, PI); H->Give(2.3f, 0.02f, D11Dark); H->SetPose("spear"); } } }
	for (int32 i = 0; i < 3; ++i) { AKuruFigure* H = CastAs(TEXT("conchman"), FString::Printf(TEXT("conch%d"), i), D15Conch[0] + i * 1.3f, D15Conch[1] + (i % 2) * 0.7f, PI); KuruHeld(H, false); H->Face(Kx, Kz); H->Give(0.2f, 0.05f, FLinearColor(0.9f, 0.84f, 0.7f), 0.0f); H->SetPose("stand"); }
	AKuruFigure* E = Elephant(TEXT("d15_ash"), D15Ele[0], D15Ele[1], FMath::Atan2(8.f, -3.f), 1.f, TEXT("soldier")); E->bFall = true; if (E->Rider) E->Rider->SetActorHiddenInGame(true);
}
void AKuruGameMode::D15Blow(bool bOn)
{
	for (int32 i = 0; i < 3; ++i) Figures[FString::Printf(TEXT("conch%d"), i)]->SetPose(bOn ? "windup" : "stand");
	if (bOn) if (USoundWave* C = KuruSfx(TEXT("Sfx_Conch"))) { Sfx(C, 0.9f, 1.f); Sfx(C, 0.7f, 1.33f); Sfx(C, 0.7f, 0.84f); }
}
// the king stands in his car
static void D15Mount(AKuruFigure* Y, float Lift)
{
	const float Kx = D15K[0], Kz = D15K[1]; Y->WalkTo.Reset(); Y->Speed = 0.f; Y->Pos = FVector2D(Kx + 0.24f, Kz + 0.42f); Y->Dy = AKuruGameMode::Ground(Kx, Kz) + 0.87f + Lift - AKuruGameMode::Ground(Y->Pos.X, Y->Pos.Y); Y->YawRad = PI; Y->SetPose("stand"); Y->Apply();
}

FKuruTask AKuruGameMode::D15Open()
{
	D15Stage(0.f, 0.16f, true, true); AKuruFigure* Y = Player; const float Cx = D15C0[0], Cz = D15C0[1], Gy = Ground(Cx, Cz), Kx = D15K[0], Kz = D15K[1], Ky = Ground(Kx, Kz), Ex = D15Ele[0], Ez = D15Ele[1], Ey = Ground(Ex, Ez);
	PlaceCar(Cx + 12, Cz + 4, PI); bControl = false;
	AKuruFigure* Kr = Figures[TEXT("krishna")]; bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(Cx - 1.6f, Cz - 1.8f, 0); Kr->Face(Cx, Cz); Kr->SetPose("stand"); KuruHeld(Kr, false);
	AKuruFigure* A = Figures[TEXT("arjuna")]; A->Dy = 0.f; A->Place(Cx + 1.7f, Cz - 1.6f, 0); A->Face(Cx, Cz); A->SetPose("stand"); KuruHeld(A, false);
	AKuruFigure* B = CastAs(TEXT("bhima"), TEXT("bhima"), Cx + 0.2f, Cz - 2.8f, 0); B->Face(Cx, Cz); B->Give(1.5f, 0.045f, FLinearColor(0.25f, 0.2f, 0.12f)); B->Give(0.36f, 0.13f, FLinearColor(0.16f, 0.13f, 0.1f), 0.86f);
	AKuruFigure* Mh = CastAs(TEXT("mahout"), TEXT("mahout"), Ex + 2.6f, Ez + 1.2f, 0); KuruHeld(Mh, false); Mh->Face(Ex, Ez);
	AKuruFigure* Ash = Figures[TEXT("d15_ash")]; Ash->SetActorHiddenInGame(true); Y->Face(Cx, Cz - 3);
	auto On = [&](AKuruFigure* H, float Dx, float Dz, float Fov) { Shot(H->Head() + FVector(Dx, 0.07f, Dz), H->Head() - FVector(0, 0.1f, 0), Fov); };
	auto OnY = [&] { Shot(FVector(Cx - 1.2f, Gy + 1.65f, Cz - 2.6f), Y->Head() - FVector(0, 0.1f, 0), 30.f); };
	Shot(FVector(Cx + 0.4f, Gy + 1.8f, Cz + 3.6f), FVector(Cx, Gy + 1.45f, Cz - 2), 40.f); co_await FadeTo(0.f, 1.6f);
	On(Kr, 1.0f, 2.8f, 30.f); co_await Say(TEXT("D15.Open.Krishna.01")); On(A, -1.0f, 2.8f, 30.f); co_await Say(TEXT("D15.Open.Arjuna.01")); On(B, 0.6f, 3.2f, 30.f); co_await Say(TEXT("D15.Open.Bhima.01")); OnY(); co_await Say(TEXT("D15.Open.Yudh.01"));
	On(Kr, 1.0f, 2.8f, 30.f); co_await Say(TEXT("D15.Open.Krishna.02")); OnY(); co_await Say(TEXT("D15.Open.Yudh.02")); On(Kr, 1.0f, 2.8f, 30.f); co_await Say(TEXT("D15.Open.Krishna.03"));
	B->WalkTo = FVector2D(Ex + 3.4f, Ez - 1.6f); B->WalkSpeed = 3.4f; Ash->SetActorHiddenInGame(false);
	auto Free = [&] { bCine = false; bControl = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D15.Open.Obj"))); };
	Free(); CamYaw = PI;
	// the conches
	AKuruFigure* M0 = Figures[TEXT("conch0")]; co_await Reach(D15Conch[0] - 1.6f, D15Conch[1] - 1.4f, Story.Text(TEXT("D15.Listen")), 2.6f); bControl = false; Y->Speed = 0.f; Y->Face(M0->Pos.X, M0->Pos.Y); for (int32 i = 0; i < 3; ++i) Figures[FString::Printf(TEXT("conch%d"), i)]->Face(Y->Pos.X, Y->Pos.Y);
	On(M0, 0.9f, -2.6f, 32.f); co_await Say(TEXT("D15.Open.Conch.01")); co_await Say(TEXT("D15.Open.Yudh.03")); co_await Say(TEXT("D15.Open.Conch.02")); for (int32 i = 0; i < 3; ++i) Figures[FString::Printf(TEXT("conch%d"), i)]->Face(Kx, Kz);
	Free();
	// the elephant
	co_await Reach(Ex + 5.2f, Ez + 2.4f, Story.Text(TEXT("D15.Listen")), 2.6f); bControl = false; Y->Speed = 0.f; B->WalkTo.Reset(); B->Speed = 0.f; B->Place(Ex + 3.4f, Ez - 1.6f, 0); B->Face(D15D[0], D15D[1]); B->SetPose("point"); Y->Face(Ex, Ez);
	Shot(FVector(Ex + 8.5f, Ey + 1.9f, Ez + 3.6f), FVector(Ex + 1.5f, Ey + 1.2f, Ez - 0.6f), 44.f); Shake = 0.2f; if (USoundWave* Dm = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Dm, 0.8f, 0.6f); co_await Say(TEXT("D15.Open.Bhima.02")); B->SetPose("stand");
	Mh->SetPose("slump"); Mh->Dy = -0.62f; Mh->Apply(); Shot(FVector(Mh->Pos.X + 1.8f, Ey + 1.05f, Mh->Pos.Y + 2.2f), FVector(Mh->Pos.X, Ey + 0.9f, Mh->Pos.Y), 32.f); co_await Say(TEXT("D15.Open.Mahout.01")); co_await Say(TEXT("D15.Open.Yudh.04"));
	Free();
	// the car
	co_await Reach(Kx + 2.6f, Kz + 1.2f, Story.Text(TEXT("D15.Listen")), 2.6f); bControl = false; Y->Speed = 0.f; Y->Face(Kx, Kz);
	Shot(FVector(Kx + 4.4f, Ky + 1.2f, Kz - 2.2f), FVector(Kx + 0.5f, Ky + 0.85f, Kz), 36.f); co_await Say(TEXT("D15.Open.Indra.01"));
	Shot(FVector(Kx + 4.6f, Ky + 1.8f, Kz + 4.4f), FVector(Kx, Ky + 1.5f, Kz), 36.f); co_await Say(TEXT("D15.Open.Yudh.05")); co_await FadeTo(1.f, 1.2f); bCine = false; bKrAfoot = false; CamDist = 0.f;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D15Turn()
{
	D15Stage(0.25f, 0.16f, true, false); AKuruFigure* Y = Player; const float Kx = D15K[0], Kz = D15K[1], Ky = Ground(Kx, Kz), Dx = D15D[0], Dz = D15D[1], Dy = Ground(Dx, Dz) + 0.87f, Sy = Ky + 0.97f, Mz = (Kz + Dz) / 2;
	D15Mount(Y, 0.16f); bControl = false; PlaceCar(Kx + 16, Kz + 8, PI);
	AKuruFigure* A = Figures[TEXT("arjuna")]; A->Dy = 0.f; A->Place(Kx + 9, Kz + 3, 0); A->Face(Dx, Dz); A->SetPose("stand"); KuruHeld(A, false);
	AKuruFigure* Kr = Figures[TEXT("krishna")]; bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(Kx + 10.4f, Kz + 3.6f, 0); Kr->Face(Dx, Dz); Kr->SetPose("stand"); KuruHeld(Kr, false);
	AKuruFigure* Dh = CastAs(TEXT("dhrishtadyumna"), TEXT("dhrishtadyumna"), Kx - 8, Kz + 2, PI); KuruHeld(Dh, false); AKuruFigure* B = CastAs(TEXT("bhima"), TEXT("bhima"), D15Ele[0] + 3.4f, D15Ele[1] - 1.6f, PI);
	AKuruFigure* Dr = Figures[TEXT("drona")]; AKuruFigure* Dv = Figures[TEXT("indrasena")]; AKuruFigure* Car = Figures[TEXT("d15_kcar")];
	auto OnD = [&] { Shot(FVector(Dx + 1.6f, Dy + 1.7f, Dz + 4.2f), FVector(Dr->Pos.X, Dy + 1.5f, Dr->Pos.Y), 30.f); };
	auto OnY = [&] { Shot(FVector(Kx - 1.8f, Sy + 1.7f, Kz - 4.4f), FVector(Y->Pos.X, Sy + 1.5f, Y->Pos.Y), 30.f); };
	auto Between = [&] { Shot(FVector(Kx + 15, Ky + 2.4f, Mz + 2), FVector(Kx + 1, Ky + 1.6f, Mz), 48.f); };
	auto Press = [&](const TCHAR* Key) -> FKuruTask { if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(Key)); co_await Wait(0.3f); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT("")); };
	auto Ear = [&](const TCHAR* Key) { if (Overlay) Overlay->SetObjective(Story.Text(FString(Key)) + TEXT("  ·  ") + Story.Text(FString(Key) + TEXT(".Sub"))); };
	Between(); co_await FadeTo(0.f, 1.6f); co_await Wait(1.2f); OnD(); co_await Say(TEXT("D15.Turn.Drona.01"));
	OnY(); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D15.Turn.Obj"))); co_await Press(TEXT("D15.Turn.Answer")); co_await Say(TEXT("D15.Turn.Yudh.Says")); co_await Press(TEXT("D15.Turn.Rest")); D15Blow(true); co_await Say(TEXT("D15.Turn.Yudh.Rest")); co_await Wait(1.6f); D15Blow(false);
	// heard again from Drona's car: the first four words, then conches
	co_await FadeTo(1.f, 0.5f); Ear(TEXT("D15.Ear.Drona")); Shot(FVector(Dx - 1.2f, Dy + 1.75f, Dz - 3.2f), FVector(Kx, Sy + 1.5f, Kz), 34.f); co_await FadeTo(0.f, 0.5f);
	co_await Say(TEXT("D15.Turn.Yudh.Says")); D15Blow(true); co_await Wait(3.f); D15Blow(false); OnD(); co_await Say(TEXT("D15.Turn.Drona.02")); KuruHeld(Dr, false); Dr->SetPose("sit"); Dr->Dy -= 0.45f; Dr->Apply(); if (USoundWave* Dm = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Dm, 0.6f, 0.7f); co_await Wait(1.8f);
	// from the conches: nothing but their own breath
	const float Cy = Ground(D15Conch[0], D15Conch[1]); AKuruFigure* M0 = Figures[TEXT("conch0")]; AKuruFigure* M1 = Figures[TEXT("conch1")];
	co_await FadeTo(1.f, 0.5f); Ear(TEXT("D15.Ear.Conch")); Shot(FVector(D15Conch[0] - 1.4f, Cy + 1.7f, D15Conch[1] + 3.4f), FVector(Kx + 2, Cy + 1.6f, Kz), 40.f); co_await FadeTo(0.f, 0.5f);
	D15Blow(true); co_await Wait(3.2f); D15Blow(false); M1->Face(M0->Pos.X, M0->Pos.Y); M0->Face(M1->Pos.X, M1->Pos.Y); Shot(FVector(D15Conch[0] + 0.4f, Cy + 1.65f, D15Conch[1] - 2.6f), FVector(D15Conch[0] + 0.6f, Cy + 1.5f, D15Conch[1] + 0.3f), 32.f); co_await Say(TEXT("D15.Turn.Conch.03")); co_await Say(TEXT("D15.Turn.Conch.04"));
	// from the driver's seat: all of it, and the wheels
	auto Seat = [&] { Shot(FVector(Kx + 0.25f, Sy + 1.65f, Kz - 3.4f), FVector(Kx, Sy + 1.45f, Kz + 0.2f), 30.f); };
	co_await FadeTo(1.f, 0.5f); Ear(TEXT("D15.Ear.Indra")); Seat(); co_await FadeTo(0.f, 0.5f);
	co_await Say(TEXT("D15.Turn.Yudh.Says")); D15Blow(true); co_await Say(TEXT("D15.Turn.Yudh.Rest")); D15Blow(false); Dv->YawRad = PI - 0.9f; Dv->Apply(); co_await Say(TEXT("D15.Turn.Indra.02")); Dv->YawRad = PI; Dv->Apply();
	Shot(FVector(Kx + 2.3f, Ky + 0.14f, Kz + 1.6f), FVector(Kx + 0.9f, Ky + 0.3f, Kz + 0.2f), 30.f); co_await Wait(2.2f);
	{ const float T0 = Time, V0 = Dv->Dy; co_await Until([&] { const float U = FMath::Clamp((Time - T0) / 1.1f, 0.f, 1.f), L = 0.16f * (1.f - U * U); Car->Dy = L; Car->Apply(); D15Mount(Y, L); Dv->Dy = V0 - 0.16f + L; Dv->Apply(); return U >= 1.f; }); }
	if (USoundWave* Dm = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Dm, 0.9f, 0.5f); Shake = 0.25f; co_await Wait(2.2f);
	Seat(); co_await Say(TEXT("D15.Turn.Indra.03")); co_await Say(TEXT("D15.Turn.Yudh.01"));
	// Dhrishtadyumna goes; nobody can call him back
	if (Overlay) Overlay->SetObjective(TEXT("")); Between(); Dh->SetPose("stand"); Dh->WalkTo = FVector2D(Dx - 1.6f, Dz + 3); Dh->WalkSpeed = 5.2f; A->SetPose("point"); co_await Say(TEXT("D15.Turn.Arjuna.01")); A->SetPose("stand"); A->WalkTo = FVector2D(Dx + 4, Dz + 8); A->WalkSpeed = 4.6f;
	Y->Dy = 0.f; Y->Place(Kx + 1.8f, Kz - 2, PI); bCine = false; bControl = true; CamYaw = PI; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D15.Turn.Down.Obj")));
	{ FKuruTask S1 = Say(TEXT("D15.Turn.Yudh.02")); S1.Start(); co_await Reach(Dx + 1.5f, Dz + 11, TEXT(""), 3.f); bControl = false; Y->Speed = 0.f; co_await Until([&S1] { return S1.Done(); }); }
	if (USoundWave* Bl = KuruSfx(TEXT("Sfx_Bell"))) Sfx(Bl, 0.5f, 0.4f); co_await FadeTo(1.f, 1.6f); co_await Wait(1.6f); bCine = false; bKrAfoot = false; CamDist = 0.f;
	const int32 R = Story.Complete(TEXT("heard"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete heard -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::D15Close()
{
	D15Stage(1.f, 0.f, false, false); AKuruFigure* Y = Player; const float Kx = D15K[0], Kz = D15K[1], Ky = Ground(Kx, Kz);
	Y->Place(Kx + 3, Kz + 20, PI); const float Gy = Ground(Kx + 3, Kz + 20); bControl = false; PlaceCar(Kx + 16, Kz + 22, PI);
	AKuruFigure* A = Figures[TEXT("arjuna")]; A->Dy = 0.f; A->Place(Kx + 4.6f, Kz + 17.4f, 0); A->Face(Y->Pos.X, Y->Pos.Y); A->SetPose("stand"); KuruHeld(A, false);
	AKuruFigure* Kr = Figures[TEXT("krishna")]; bKrAfoot = true; Kr->Dy = 0.f; Kr->Place(Kx + 6.4f, Kz + 18.6f, 0); Kr->Face(Y->Pos.X, Y->Pos.Y); Kr->SetPose("stand"); KuruHeld(Kr, false); Y->Face(A->Pos.X, A->Pos.Y);
	AKuruFigure* Dv = Figures[TEXT("indrasena")]; Dv->Dy = 0.f; Dv->Place(Kx + 2.0f, Kz + 2.2f, 0); Dv->Face(Kx + 0.9f, Kz + 0.2f); Dv->SetPose("work");
	Shot(FVector(Y->Pos.X - 2.4f, Gy + 1.7f, Y->Pos.Y + 1.6f), FVector(A->Pos.X, Gy + 1.5f, A->Pos.Y), 32.f); co_await FadeTo(0.f, 1.8f); co_await Say(TEXT("D15.Close.Arjuna.01")); A->Face(A->Pos.X + 4, A->Pos.Y - 9);
	Shot(FVector(Y->Pos.X - 0.4f, Gy + 1.7f, Y->Pos.Y - 3.4f), FVector(Kr->Pos.X, Gy + 1.5f, Kr->Pos.Y), 32.f); co_await Say(TEXT("D15.Close.Krishna.01"));
	bCine = false; bControl = true; CamYaw = PI; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D15.Close.Obj"))); co_await Reach(Kx + 4.4f, Kz + 1.0f, TEXT(""), 1.6f); bControl = false; Y->Speed = 0.f; Y->Face(Kx + 0.9f, Kz + 0.2f); Dv->SetPose("stand"); Dv->Face(Y->Pos.X, Y->Pos.Y);
	auto Wheel = [&] { Shot(FVector(Kx + 3.4f, Ky + 0.45f, Kz - 2.2f), FVector(Kx + 0.9f, Ky + 0.5f, Kz + 0.2f), 34.f); };
	auto OnY = [&] { Shot(FVector(Kx + 1.9f, Ky + 1.7f, Kz - 1.0f), FVector(Y->Pos.X, Ky + 1.5f, Y->Pos.Y), 30.f); };
	auto OnI = [&] { Shot(FVector(Kx + 4.2f, Ky + 1.65f, Kz - 0.2f), FVector(Dv->Pos.X, Ky + 1.5f, Dv->Pos.Y), 30.f); };
	Wheel(); co_await Wait(1.5f); OnI(); co_await Say(TEXT("D15.Close.Indra.01")); OnY(); co_await Say(TEXT("D15.Close.Yudh.01"));
	co_await Choose(Story.Text(TEXT("D15.Close.Heading")), { TEXT("D15.Close.Choice.Own"), TEXT("D15.Close.Choice.Alone") }); const bool bOwn = ChoiceIndex == 0;
	if (bOwn) { A->WalkTo.Reset(); A->Place(Y->Pos.X + 2.6f, Y->Pos.Y - 1.4f, 0); A->Face(Y->Pos.X, Y->Pos.Y); Y->Face(A->Pos.X, A->Pos.Y); auto Yo = [&] { Shot(FVector(A->Pos.X - 0.9f, Ky + 1.7f, A->Pos.Y + 1.4f), FVector(Y->Pos.X, Ky + 1.5f, Y->Pos.Y), 28.f); };
		Yo(); co_await Say(TEXT("D15.Close.Yudh.Own")); Shot(FVector(Y->Pos.X - 0.6f, Ky + 1.7f, Y->Pos.Y + 1.6f), FVector(A->Pos.X, Ky + 1.5f, A->Pos.Y), 28.f); co_await Say(TEXT("D15.Close.Arjuna.Own")); Yo(); co_await Say(TEXT("D15.Close.Yudh.Own.02")); }
	else { OnY(); co_await Say(TEXT("D15.Close.Yudh.Alone")); OnI(); co_await Say(TEXT("D15.Close.Indra.Alone")); OnY(); co_await Say(TEXT("D15.Close.Yudh.Alone.02")); }
	Wheel(); co_await Wait(1.6f); if (USoundWave* C = KuruSfx(TEXT("Sfx_Conch"))) Sfx(C, 0.5f, 0.7f); co_await Wait(1.4f); co_await Say(TEXT("D15.Close.Krishna.02")); co_await Wait(1.f);
	co_await FadeTo(1.f, 2.f); bCine = false; bKrAfoot = false; CamDist = 0.f; ClearDayProps();
	const FString Picked = bOwn ? TEXT("owned_it_aloud") : TEXT("carried_it_alone");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s, finished %d"), *Picked, R, *Story.Beat(), Story.Finished());
}

// ---- Day 16: "The Other Side of the Sun". Karna's morning in the Kaurava camp, Nakula stripped and let go, and the line round his neck at dusk. ----
static const float D16Tent[2] = { 0, -272 }, D16Fire[2] = { -5, -250 }, D16Ask[2] = { 4, -232 }, D16Car_[2] = { 0, -212 }, D16KF[2] = { 0, -34 }, D16NF[2] = { 0, -12 }, D16Home[2] = { -6, 276 };

AKuruFigure* AKuruGameMode::D16Car(const FString& Id, float X, float Z, float Yaw)
{
	const float Sn = FMath::Sin(Yaw), Cs = FMath::Cos(Yaw); AKuruFigure* C = Spawn(Id + TEXT("_car"), TEXT("chariot"), X, Z, Yaw);
	for (int32 h = 0; h < 2; ++h) { const float Lx = h ? 0.5f : -0.5f; AKuruFigure* Hs = Spawn(FString::Printf(TEXT("%s_h%d"), *Id, h), TEXT("horse"), X + Lx * Cs + 3.f * Sn, Z - Lx * Sn + 3.f * Cs, Yaw, 0.92f); Hs->bHorse = true; Hs->Off = h * 0.31f; Hs->Sway = h * 1.9f; }
	return C;
}
// stand a man in a car: the rider behind and to the left, the driver forward and to the right
void AKuruGameMode::D16Seat(AKuruFigure* H, AKuruFigure* C, bool bDriver)
{
	const float Yaw = C->YawRad, Sn = FMath::Sin(Yaw), Cs = FMath::Cos(Yaw), Lx = bDriver ? 0.27f : -0.24f, Fw = bDriver ? 0.1f : -0.42f;
	H->WalkTo.Reset(); H->Speed = 0.f; H->Pos = FVector2D(C->Pos.X + Lx * Cs + Fw * Sn, C->Pos.Y - Lx * Sn + Fw * Cs); H->Dy = Ground(C->Pos.X, C->Pos.Y) + 0.87f - Ground(H->Pos.X, H->Pos.Y); H->YawRad = Yaw; H->Apply();
}
void AKuruGameMode::D16Camp(float X0, float Z0, float Z1, const TCHAR* Role, bool bLit)
{
	int32 n = 0; for (float Z = Z0; Z < Z1; Z += 7.5f, ++n)
	{
		const float Sd = n % 2 ? 1.f : -1.f, X = X0 + Sd * (6.2f + (n % 3) * 0.7f), Tx = X + Sd * 2.5f, Ty = Ground(Tx, Z); const FLinearColor Cloth = n % 2 ? FLinearColor(0.6f, 0.5f, 0.32f) : FLinearColor(0.68f, 0.58f, 0.38f);
		Prop(TEXT("Cylinder"), FVector(Tx, Ty + 0.7f, Z), FVector(3.6f, 3.6f, 1.4f), Cloth); Prop(TEXT("Cone"), FVector(Tx, Ty + 2.3f, Z), FVector(4.2f, 4.2f, 1.8f), Cloth * 0.85f); Prop(TEXT("Cylinder"), FVector(Tx, Ty + 3.6f, Z), FVector(0.06f, 0.06f, 1.f), FLinearColor(0.1f, 0.06f, 0.035f));
		Prop(TEXT("Sphere"), FVector(X - Sd * 0.6f, Ground(X, Z + 2.2f) + 0.28f, Z + 2.2f), FVector(0.55f, 0.55f, 0.56f), FLinearColor(0.32f, 0.14f, 0.07f));
		if (n % 2 == 0) { const float Fx = X0 - Sd * 4.6f, Fz = Z + 3, Fy = Ground(Fx, Fz); for (int32 k = 0; k < 3; ++k) Prop(TEXT("Cylinder"), FVector(Fx, Fy + 0.07f, Fz), FVector(0.1f, 0.1f, 0.8f), FLinearColor(0.05f, 0.03f, 0.02f), k * 60.f);
			Prop(TEXT("Sphere"), FVector(Fx, Fy + 0.16f, Fz), FVector(0.3f, 0.3f, 0.16f), bLit ? FLinearColor(60.f, 18.f, 3.f) : FLinearColor(0.9f, 0.2f, 0.03f)); if (bLit) DNLight(FVector(Fx, Fy + 0.6f, Fz), 9000.f, FLinearColor(1.f, 0.5f, 0.2f), 900.f);
			for (int32 j = 0; j < 2; ++j) { AKuruFigure* M = CastAs(j ? Role : TEXT("son1"), FString::Printf(TEXT("cs%d_%d_%d"), int32(Z0), n, j), Fx + (j ? 1.3f : -1.2f), Fz + (j ? 0.6f : -0.5f), 0); KuruHeld(M, false); M->Face(Fx, Fz); M->SetPose("sit"); M->Dy = -0.52f; M->Apply(); } }
	}
}
AKuruFigure* AKuruGameMode::D16Karna(float X, float Z)
{
	if (AKuruFigure* A = Figures[TEXT("arjuna")]) { A->Dy = 0.f; A->SetPose("stand"); A->Place(60, 124, 0); } PlaceCar(60, 120, PI);
	AKuruFigure* K = CastAs(TEXT("karna"), TEXT("karna"), X, Z, 0); K->Give(1.5f, 0.016f, FLinearColor(0.16f, 0.09f, 0.04f)); KuruHeld(K, false); K->SetPose("stand"); Player = K; bRiding = false; bMace = false; CamDist = 5.f; return K;
}

FKuruTask AKuruGameMode::D16Open()
{
	ResetStage(); ClearDayProps(); Dusk(0.f); if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true);
	const float Tx = D16Tent[0], Tz = D16Tent[1], Fx = D16Fire[0], Fz = D16Fire[1], Ax = D16Ask[0], Az = D16Ask[1], Cx = D16Car_[0], Cz = D16Car_[1];
	AKuruFigure* K = D16Karna(Tx + 1.2f, Tz + 5); const float Gy = Ground(K->Pos.X, K->Pos.Y); bControl = false;
	AKuruFigure* Du = CastAs(TEXT("duryodhana"), TEXT("duryodhana"), Tx - 1.0f, Tz + 2.4f, 0); KuruHeld(Du, false); Du->Face(K->Pos.X, K->Pos.Y); K->Face(Du->Pos.X, Du->Pos.Y);
	{ const float Y = Ground(Tx, Tz); Prop(TEXT("Cylinder"), FVector(Tx, Y + 1.1f, Tz - 3), FVector(7.f, 7.f, 2.2f), FLinearColor(0.42f, 0.12f, 0.08f)); Prop(TEXT("Cone"), FVector(Tx, Y + 3.4f, Tz - 3), FVector(7.8f, 7.8f, 2.4f), FLinearColor(0.36f, 0.1f, 0.07f)); }
	for (int32 i = 0; i < 6; ++i) { AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("kg%d"), i), Tx + (i < 3 ? -4.5f : 4.5f), Tz + 3 + (i % 3) * 2.4f, 0); H->Face(Tx, Tz + 5 + (i % 3) * 2.4f); H->Give(2.3f, 0.02f, D11Dark); H->SetPose("spear"); }
	{ int32 n = 0; for (float U = 0.12f; U < 0.95f; U += 0.14f) for (int32 s = -1; s <= 1; s += 2) { const float X = Tx + (Cx - Tx) * U + s * (11 + (n % 3) * 2.5f), Z = Tz + 5 + (Cz - Tz - 5) * U; const int32 m = n++ % 4;
		if (m == 0) Elephant(FString::Printf(TEXT("d16_e%d"), n), X + s * 6, Z, 0, 1.f, TEXT("soldier"));
		for (int32 j = 0; j < 5; ++j) { AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("cw%d_%d"), n, j), X + s * (j % 3) * 1.6f, Z + (j > 2) * 1.5f, 0); H->Face(X - s * 8, Z); H->Give(2.3f, 0.02f, D11Dark); H->SetPose("spear"); } } }
	D16Camp(0, Tz + 12, Cz - 6, TEXT("rival"), false);
	const float Fy = Ground(Fx, Fz); for (int32 k = 0; k < 3; ++k) Prop(TEXT("Cylinder"), FVector(Fx, Fy + 0.07f, Fz), FVector(0.1f, 0.1f, 0.8f), FLinearColor(0.05f, 0.03f, 0.02f), k * 60.f); Prop(TEXT("Sphere"), FVector(Fx, Fy + 0.16f, Fz), FVector(0.3f, 0.3f, 0.16f), FLinearColor(60.f, 18.f, 3.f));
	AKuruFigure* S1 = CastAs(TEXT("rival"), TEXT("ksoldier"), Fx - 1.5f, Fz - 0.4f, 0); AKuruFigure* S2 = CastAs(TEXT("rival"), TEXT("ksoldier2"), Fx + 0.9f, Fz - 1.3f, 0); for (AKuruFigure* S : { S1, S2 }) { KuruHeld(S, false); S->Face(Fx, Fz); S->SetPose("sit"); S->Dy = -0.52f; S->Apply(); }
	AKuruFigure* Dh = CastAs(TEXT("dhruva"), TEXT("dhruva"), Ax, Az, 0); Dh->Face(0, Az); Dh->Give(2.3f, 0.02f, D11Dark); Dh->SetPose("spear");
	TArray<AKuruFigure*> L4; for (int32 i = 0; i < 7; ++i) { AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("kl%d"), i), Ax + 3.2f + (i % 2) * 1.6f, Az - 6 + i * 2, 0); H->Face(0, Az - 6 + i * 2); H->Give(2.3f, 0.02f, D11Dark); H->SetPose("spear"); L4.Add(H); }
	AKuruFigure* C = D16Car(TEXT("kcar"), Cx, Cz, 0); AKuruFigure* Dv = CastAs(TEXT("kdriver"), TEXT("kdriver"), Cx, Cz, 0); KuruHeld(Dv, false); D16Seat(Dv, C, true); Dv->SetPose("reins");
	// the ring: a plain gold band on his left arm until it is given
	AActor* Ring = Hoop(K->Head(), FVector(0, 1, 0), 0.065f, 0.028f, FLinearColor(1.6f, 0.95f, 0.16f)); AKuruFigure* RingOn = K; FVector RingAt(0, -50, 0);
	OnTick = [this, Ring, K, &RingOn, &RingAt](float) { FVector P = RingAt; if (RingOn) { const float Yw = RingOn->YawRad, Sd = RingOn == K ? -0.22f : 0.2f; P = RingOn->Head() + FVector(Sd * FMath::Cos(Yw) + (RingOn == K ? 0.f : 0.3f) * FMath::Sin(Yw), RingOn == K ? -0.42f : -0.35f, -Sd * FMath::Sin(Yw) + (RingOn == K ? 0.f : 0.3f) * FMath::Cos(Yw)); } Ring->SetActorLocation(ToUE(P.X, P.Y, P.Z)); };
	auto On = [&](AKuruFigure* H, float Dx, float Dz) { Shot(H->Head() + FVector(Dx, 0.07f, Dz), H->Head() - FVector(0, 0.1f, 0), 30.f); };
	auto Free = [&] { K->Face(K->Pos.X, 300); bCine = false; bControl = true; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D16.Open.Obj"))); };
	Shot(FVector(K->Pos.X + 2.6f, Gy + 1.7f, K->Pos.Y + 3.4f), FVector(Tx, Gy + 1.5f, Tz + 3.4f), 40.f); co_await FadeTo(0.f, 1.6f);
	On(Du, 1.4f, 2.4f); co_await Say(TEXT("D16.Open.Dur.01")); On(K, -1.3f, -2.4f); co_await Say(TEXT("D16.Open.Karna.01")); On(Du, 1.4f, 2.4f); co_await Say(TEXT("D16.Open.Dur.02")); On(K, -1.3f, -2.4f); co_await Say(TEXT("D16.Open.Karna.02"));
	Free(); CamYaw = 0.f;
	// the fire
	co_await Reach(Fx + 2.6f, Fz + 1.6f, TEXT(""), 2.4f); bControl = false; K->Speed = 0.f; K->Face(Fx, Fz); Shot(FVector(Fx + 1.6f, Fy + 1.1f, Fz + 3.2f), FVector(Fx - 0.6f, Fy + 0.8f, Fz - 0.4f), 38.f); co_await Say(TEXT("D16.Open.Fire.01")); co_await Say(TEXT("D16.Open.Fire.02"));
	for (AKuruFigure* S : { S1, S2 }) { S->Dy = 0.f; S->SetPose("stand"); S->Face(K->Pos.X, K->Pos.Y); } co_await Say(TEXT("D16.Open.Fire.03")); On(K, -1.4f, -2.4f); co_await Say(TEXT("D16.Open.Karna.03")); for (AKuruFigure* S : { S1, S2 }) { S->SetPose("sit"); S->Dy = -0.52f; S->Face(Fx, Fz); }
	Free();
	// Dhruva
	co_await Reach(Ax - 2.4f, Az - 0.4f, TEXT(""), 2.2f); bControl = false; K->Speed = 0.f; K->Face(Dh->Pos.X, Dh->Pos.Y); Dh->Face(K->Pos.X, K->Pos.Y); const float Ay = Ground(Ax, Az);
	auto Two = [&] { Shot(FVector(Ax - 1.6f, Ay + 1.6f, Az + 3.6f), FVector(Ax - 1.1f, Ay + 1.4f, Az - 0.2f), 34.f); }; auto OnD = [&] { Shot(FVector(K->Pos.X + 0.5f, Ay + 1.7f, K->Pos.Y + 1.5f), Dh->Head() - FVector(0, 0.1f, 0), 28.f); }; auto OnK = [&] { Shot(FVector(Dh->Pos.X - 0.5f, Ay + 1.7f, Dh->Pos.Y + 1.6f), K->Head() - FVector(0, 0.1f, 0), 28.f); };
	OnD(); co_await Say(TEXT("D16.Open.Dhruva.01")); OnK(); co_await Say(TEXT("D16.Open.Karna.04"));
	Two(); co_await Choose(Story.Text(TEXT("D16.Open.Choice")), { TEXT("D16.Open.Choice.Open"), TEXT("D16.Open.Choice.Unseen") }); const bool bOpen = ChoiceIndex == 0;
	if (bOpen) { Two(); K->SetPose("glove"); co_await Wait(0.9f); K->SetPose("point"); KuruHeld(Dh, false); Dh->SetPose("windup"); RingOn = Dh; co_await Wait(0.6f); for (AKuruFigure* H : L4) H->Face(Dh->Pos.X, Dh->Pos.Y); OnK(); co_await Say(TEXT("D16.Open.Karna.Open")); K->SetPose("stand");
		Shot(FVector(Ax - 4, Ay + 1.9f, Az + 5), FVector(Ax + 3, Ay + 1.3f, Az - 1), 42.f); co_await Say(TEXT("D16.Open.Dhruva.Open")); OnK(); co_await Say(TEXT("D16.Open.Karna.Open.02")); }
	else { OnK(); co_await Say(TEXT("D16.Open.Karna.Unseen")); OnD(); co_await Say(TEXT("D16.Open.Dhruva.Unseen")); Dh->Face(Dh->Pos.X + 6, Dh->Pos.Y); OnK(); K->SetPose("glove"); co_await Say(TEXT("D16.Open.Karna.Unseen.02")); K->SetPose("stand");
		RingOn = nullptr; const float Yw = Dh->YawRad; RingAt = FVector(Dh->Pos.X + 0.28f * FMath::Cos(Yw) + 0.2f * FMath::Sin(Yw), Ay + 1.52f, Dh->Pos.Y - 0.28f * FMath::Sin(Yw) + 0.2f * FMath::Cos(Yw)); Shot(RingAt + FVector(-0.9f, 0.1f, 1.1f), RingAt, 26.f); co_await Wait(2.4f); }
	Free();
	co_await Reach(Cx + 2.4f, Cz - 1, TEXT(""), 2.f); bControl = false; if (RingOn == K) { RingOn = nullptr; RingAt = FVector(0, -50, 0); } D16Seat(K, C, false); const float Sy = Ground(Cx, Cz) + 0.87f;
	Shot(FVector(Cx - 2.6f, Sy + 1.6f, Cz + 3.3f), FVector(Cx, Sy + 1.45f, Cz), 34.f); Dv->YawRad = 0.9f; Dv->Apply(); co_await Say(TEXT("D16.Open.Driver.01")); Dv->YawRad = 0.f; Dv->Apply(); co_await Say(TEXT("D16.Open.Karna.05"));
	co_await FadeTo(1.f, 1.2f); OnTick = nullptr; bCine = false; CamDist = 0.f; K->Dy = 0.f;
	const FString Picked = bOpen ? TEXT("gave_it_openly") : TEXT("gave_it_unseen");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

// the field: bow, car, driver; then the shot that is offered
FKuruTask AKuruGameMode::D16Turn()
{
	ResetStage(); ClearDayProps(); Dusk(0.3f); if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true);
	const float Kx = D16KF[0], Kz = D16KF[1], Nx0 = D16NF[0], Nz0 = D16NF[1];
	AKuruFigure* K = D16Karna(Kx, Kz); AKuruFigure* C = D16Car(TEXT("kcar"), Kx, Kz, 0); D16Seat(K, C, false); KuruHeld(K, true); K->SetPose("bow"); bControl = false;
	AKuruFigure* Dv = CastAs(TEXT("kdriver"), TEXT("kdriver"), Kx, Kz, 0); KuruHeld(Dv, false); D16Seat(Dv, C, true); Dv->SetPose("reins");
	AKuruFigure* NC = D16Car(TEXT("ncar"), Nx0, Nz0, PI); AKuruFigure* N = CastAs(TEXT("nakula"), TEXT("nakula"), Nx0, Nz0, PI); N->Give(1.5f, 0.016f, FLinearColor(0.16f, 0.09f, 0.04f)); D16Seat(N, NC, false); N->SetPose("bow");
	AKuruFigure* Nd = CastAs(TEXT("indrasena"), TEXT("ndriver"), Nx0, Nz0, PI); KuruHeld(Nd, false); D16Seat(Nd, NC, true); Nd->SetPose("reins");
	D14Host({ Kz - 14, Kz - 24 }, FVector2D(0, 1), TEXT("hk")); D14Host({ Nz0 + 14, Nz0 + 24 }, FVector2D(0, -1), TEXT("hp"));
	for (int32 i = 0; i < 12; ++i) { const float X = (i - 5.5f) * 2.6f; if (FMath::Abs(X) < 4) continue; AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("kl%d"), i), X, Kz - 9 - (i % 2) * 1.4f, 0); H->Give(2.3f, 0.02f, D11Dark); H->SetPose("spear"); H = CastAs(TEXT("guard"), FString::Printf(TEXT("pf%d"), i), X, Nz0 + 9 + (i % 2) * 1.4f, PI); H->Give(2.3f, 0.02f, D11Dark); H->SetPose("spear"); }
	const float Sy = Ground(Kx, Kz) + 0.87f, Ny = Ground(Nx0, Nz0) + 0.87f;
	auto Chest = [](AKuruFigure* H) { return H->Head() - FVector(0, 0.3f, 0); };
	auto OnK = [&] { Shot(FVector(K->Pos.X + 1.5f, Sy + 1.7f, K->Pos.Y + 4.6f), K->Head() - FVector(0, 0.1f, 0), 30.f); }; auto OnN = [&] { Shot(FVector(Nx0 - 1.5f, N->Eye().Y + 0.1f, Nz0 - 4.6f), N->Eye() - FVector(0, 0.06f, 0), 30.f); };
	auto Over = [&] { Shot(FVector(Kx + 1.5f, Sy + 2.5f, Kz - 3.4f), FVector(N->Pos.X, Ground(N->Pos.X, N->Pos.Y) + N->Dy + 1.f, N->Pos.Y), 22.f); }; auto Side = [&] { Shot(FVector(7, Sy + 2.7f, Kz - 6.5f), FVector(-1.5f, Sy + 1.f, (Kz + Nz0) / 2 + 4), 46.f); };
	auto Shoot = [&](FVector To) -> FKuruTask { if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("D16.Turn.Loose"))); co_await Wait(0.25f); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT("")); K->SetPose("windup"); co_await Wait(0.3f); K->SetPose("bow"); if (USoundWave* Tw = KuruSfx(TEXT("Sfx_Twang"))) Sfx(Tw, 0.8f); Loose(K->Head() - FVector(0, 0.3f, 0), To); co_await Wait(0.35f); };
	Side(); co_await FadeTo(0.f, 1.6f); OnN(); co_await Say(TEXT("D16.Turn.Nakula.01")); OnK(); co_await Say(TEXT("D16.Turn.Karna.01")); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D16.Turn.Obj")));
	Over(); N->SetPose("windup"); co_await Wait(0.4f); N->SetPose("bow"); Loose(Chest(N), Chest(K) + FVector(0.5f, 0.4f, 0)); if (USoundWave* Tw = KuruSfx(TEXT("Sfx_Twang"))) Sfx(Tw, 0.6f);
	co_await Shoot(Chest(N)); KuruHeld(N, false); N->SetPose("evade"); co_await Say(TEXT("D16.Turn.Driver.01")); N->SetPose("stand");
	co_await Shoot(Chest(Nd)); Nd->SetPose("slump"); Nd->Dy -= 0.5f; Nd->Apply(); Shake = 0.15f; co_await Shoot(FVector(Nx0, Ny - 0.3f, Nz0)); NC->Dy = -0.12f; NC->Apply(); Side(); co_await Say(TEXT("D16.Turn.Driver.02"));
	// on foot
	N->Dy = 0.f; N->Place(Nx0 + 2.4f, Nz0 + 1, PI); N->Give(0.9f, 0.018f, FLinearColor(0.7f, 0.72f, 0.76f)); N->SetPose("strike"); Over(); co_await Shoot(Chest(N) + FVector(0.3f, 0.2f, 0)); KuruHeld(N, false); N->SetPose("evade"); co_await Wait(0.5f); N->SetPose("stand"); N->WalkTo = FVector2D(Nx0 + 6, Nz0 + 7); N->WalkSpeed = 4.6f; co_await Say(TEXT("D16.Turn.Driver.03"));
	co_await FadeTo(1.f, 0.5f); const float Nx = Nx0 + 6, Nz = Nz0 + 7, Gn = Ground(Nx, Nz); N->WalkTo.Reset(); N->Speed = 0.f; N->Place(Nx, Nz, 0); N->Face(Nx + 2, Nz + 20); N->SetPose("brace");
	C->Place(Nx - 2.6f, Nz - 4.5f, 0.5f); for (int32 h = 0; h < 2; ++h) { AKuruFigure* Hs = Figures[FString::Printf(TEXT("kcar_h%d"), h)]; const float Lx = h ? 0.5f : -0.5f; Hs->Place(C->Pos.X + Lx * FMath::Cos(0.5f) + 3.f * FMath::Sin(0.5f), C->Pos.Y - Lx * FMath::Sin(0.5f) + 3.f * FMath::Cos(0.5f), 0.5f); }
	D16Seat(K, C, false); D16Seat(Dv, C, true); K->Face(Nx, Nz); const float S2y = Ground(C->Pos.X, C->Pos.Y) + 0.87f;
	// from beyond Nakula: he stands braced in the foreground, and Karna's drawn bow is behind
	const float Hd = FVector2D::Distance(FVector2D(Nx, Nz), K->Pos), Hx = (Nx - K->Pos.X) / Hd, Hz = (Nz - K->Pos.Y) / Hd;
	auto Aim = [&] { Shot(FVector(Nx + Hx * 2.6f - Hz * 1.3f, Gn + 1.55f, Nz + Hz * 2.6f + Hx * 1.3f), FVector(Nx * 0.45f + K->Pos.X * 0.55f, Gn + 1.6f, Nz * 0.45f + K->Pos.Y * 0.55f), 32.f); }; Aim(); co_await FadeTo(0.f, 0.5f);
	// the hold: the prompt is real, and the way through is not to answer it
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D16.Turn.Hold.Obj")) + TEXT("  ·  ") + Story.Text(TEXT("D16.Turn.Hold.Sub"))); K->SetPose("windup"); int32 Broke = 0; const bool bAutoRun = bAuto;
	for (float Held = 0.f; Held < 7.f && Broke < 3;)
	{
		const float T0 = Time; bool bHit = false; co_await Until([&] { const float H = Held + Time - T0; if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("D16.Turn.Loose")) + TEXT("  ") + FString::ChrN(FMath::Max(0, 7 - int32(H)), TEXT('·'))); bHit = bInteract && Time - T0 > 0.3f && !(bAutoRun && Broke >= 1); return bHit || H >= 7.f; });
		if (!bHit) break; ++Broke; Held = 0.f; if (Overlay) Overlay->SetPrompt(TEXT("")); K->SetPose("bow"); Shake = 0.2f; Shot(K->Head() + FVector(1.2f, 0.07f, 2.6f), K->Head() - FVector(0, 0.1f, 0), 28.f); co_await Say(Broke == 1 ? TEXT("D16.Turn.Karna.Hold") : TEXT("D16.Turn.Karna.Hold.02")); K->SetPose("windup"); Aim();
	}
	if (Overlay) { Overlay->SetPrompt(TEXT("")); Overlay->SetObjective(TEXT("")); } K->SetPose("stand"); UE_LOG(LogKuru, Display, TEXT("KURU wind hold broke %d"), Broke); co_await Wait(1.2f);
	// the bow about his neck
	K->Dy = 0.f; K->Place(Nx - 0.9f, Nz - 0.5f, 0); K->Face(Nx, Nz); N->SetPose("stand"); N->Face(K->Pos.X, K->Pos.Y); KuruHeld(K, false); K->SetPose("point");
	AActor* Bow = Hoop(FVector(Nx - 0.1f, Gn + 1.32f, Nz - 0.06f), FVector(0.5f, 1, 0.28f), 0.3f, 0.026f, FLinearColor(0.34f, 0.2f, 0.08f), 250.f);
	auto TwoS = [&] { TwoShot(N, K, 3.3f, FVector2D(-0.5f, 0.9f)); }; auto ToK = [&] { Shot(FVector(Nx - 0.6f, Gn + 1.6f, Nz + 1.7f), K->Head() - FVector(0, 0.3f, 0), 30.f); };
	TwoS(); co_await Say(TEXT("D16.Turn.Karna.02")); K->SetPose("stand"); ToK(); co_await Say(TEXT("D16.Turn.Karna.03")); Shot(FVector(Nx + 1.3f, N->Eye().Y + 0.04f, Nz - 2.4f), N->Eye() - FVector(0, 0.06f, 0), 30.f); co_await Say(TEXT("D16.Turn.Nakula.02")); ToK(); co_await Say(TEXT("D16.Turn.Karna.04"));
	Bow->SetActorHiddenInGame(true); KuruHeld(K, true); N->Face(Nx, Nz + 30); N->WalkTo = FVector2D(Nx + 1, Nz + 22); N->WalkSpeed = 1.5f; Shot(FVector(Nx + 2.4f, Gn + 1.5f, Nz + 9), FVector(Nx + 0.4f, Gn + 1.2f, Nz), 36.f); co_await Wait(3.f);
	D16Seat(K, C, false); Shot(FVector(K->Pos.X + 2.0f, S2y + 1.6f, K->Pos.Y + 2.8f), FVector(K->Pos.X, S2y + 1.45f, K->Pos.Y + 0.3f), 32.f); co_await Say(TEXT("D16.Turn.Driver.04")); co_await Say(TEXT("D16.Turn.Karna.05"));
	co_await FadeTo(1.f, 1.6f); bCine = false; CamDist = 0.f; K->Dy = 0.f;
	const int32 R = Story.Complete(TEXT("let_go"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete let_go -> result %d, next beat %s"), R, *Story.Beat());
}

// dusk, the other camp: Nakula walks in with a line round his neck
FKuruTask AKuruGameMode::D16Close()
{
	ResetStage(); ClearDayProps(); Dusk(1.f); const float Hx = D16Home[0], Hz = D16Home[1]; const bool bOpen = Story.Value(TEXT("D16.Gift")) == TEXT("gave_it_openly");
	if (AKuruFigure* A = Figures[TEXT("arjuna")]) { A->Dy = 0.f; A->SetPose("stand"); A->Place(Hx - 3.2f, Hz - 0.4f, 0); A->Face(Hx + 2, Hz - 26); }
	AKuruFigure* N = CastAs(TEXT("nakula"), TEXT("nakula"), Hx + 2, Hz - 26, 0); KuruHeld(N, false); N->SetPose("stand"); Player = N; bRiding = false; bMace = false; CamDist = 4.8f; bControl = false;
	AKuruFigure* S = CastAs(TEXT("sahadeva"), TEXT("sahadeva"), Hx + 1.6f, Hz - 1.8f, 0); AKuruFigure* Y = CastAs(TEXT("yudhishthira"), TEXT("yudhishthira"), Hx - 1.4f, Hz - 1.2f, 0); for (AKuruFigure* H : { S, Y }) { KuruHeld(H, false); H->Face(Hx + 2, Hz - 26); }
	D16Camp(Hx + 2, Hz - 30, Hz - 7, TEXT("guard"), true);
	AActor* Mark = D13Disc(N->Head(), FVector(0, 1, 0), 0.07f, FLinearColor(0.25f, 0.03f, 0.02f)); Mark->SetActorScale3D(FVector(0.125f, 0.125f, 0.006f)); OnTick = [this, N, Mark](float) { const FVector P = N->Eye() - FVector(0, 0.2f, 0); Mark->SetActorLocation(ToUE(P.X, P.Y, P.Z)); };
	const float Gy0 = Ground(N->Pos.X, N->Pos.Y); Shot(FVector(N->Pos.X + 1.0f, N->Eye().Y + 0.05f, N->Pos.Y + 2.6f), N->Eye() - FVector(0, 0.06f, 0), 30.f); co_await FadeTo(0.f, 1.8f); co_await Wait(1.2f);
	bCine = false; bControl = true; CamYaw = 0.f; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D16.Close.Obj"))); co_await Reach(Hx + 0.4f, Hz - 4.6f, TEXT(""), 1.8f); bControl = false; N->Speed = 0.f; N->Place(Hx + 0.4f, Hz - 4.6f, 0);
	N->Face(Hx, Hz - 1.5f); S->Face(N->Pos.X, N->Pos.Y); Y->Face(N->Pos.X, N->Pos.Y); const float Gy = Ground(N->Pos.X, N->Pos.Y);
	auto OnN = [&] { const FVector E = N->Eye(); Shot(FVector(Hx + 0.1f, E.Y + 0.04f, Hz - 2.4f), E - FVector(0, 0.06f, 0), 26.f); }; auto OnS = [&] { Shot(FVector(N->Pos.X - 0.9f, Gy + 1.7f, N->Pos.Y + 0.4f), S->Eye() - FVector(0, 0.06f, 0), 28.f); }; auto OnY = [&] { Shot(FVector(N->Pos.X + 0.9f, Gy + 1.7f, N->Pos.Y + 0.4f), Y->Head() - FVector(0, 0.1f, 0), 28.f); };
	OnS(); co_await Say(TEXT("D16.Close.Sahadeva.01")); OnN(); co_await Say(TEXT("D16.Close.Nakula.01")); OnY(); co_await Say(TEXT("D16.Close.Yudh.01")); OnN(); co_await Say(TEXT("D16.Close.Nakula.02")); OnS(); co_await Say(TEXT("D16.Close.Sahadeva.02"));
	OnN(); co_await Say(bOpen ? TEXT("D16.Close.Nakula.Open") : TEXT("D16.Close.Nakula.Unseen")); OnY(); co_await Say(TEXT("D16.Close.Yudh.02")); Shot(FVector(N->Pos.X + 2.6f, Gy + 1.7f, N->Pos.Y - 3.2f), FVector(Hx, Gy + 1.4f, Hz - 2.4f), 36.f); co_await Say(TEXT("D16.Close.Nakula.03")); co_await Wait(1.2f);
	co_await FadeTo(1.f, 2.f); OnTick = nullptr; bCine = false; CamDist = 0.f; ClearDayProps();
	const int32 R = Story.Complete(TEXT("returned"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete returned -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}

// ---- Day 17: "The Wheel in the Earth". Three raised hands: Bhima's vow seen from the car, Karna's wheel, and the last arrow that waits for the player's hand. ----
static const float D17A[2] = { 0, 10 }, D17K[2] = { 7, -7 }, D17L[2] = { -17, -4 };

TArray<AKuruFigure*> AKuruGameMode::D17Ranks(float ZK, float ZP, int32 N, float Gap)
{
	TArray<AKuruFigure*> Out;
	for (int32 i = 0; i < N; ++i) { const float X = (i - (N - 1) / 2.f) * 2.4f; if (FMath::Abs(X) < Gap) continue;
		AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("kl%d"), i), X, ZK - (i % 2) * 1.4f, 0); H->Give(2.3f, 0.02f, D11Dark); H->SetPose("spear"); Out.Add(H);
		H = CastAs(TEXT("guard"), FString::Printf(TEXT("pf%d"), i), X, ZP + (i % 2) * 1.4f, PI); H->Give(2.3f, 0.02f, D11Dark); H->SetPose("spear"); Out.Add(H); }
	return Out;
}
// both cars, both crews: Arjuna and Krishna on their own car, Karna with Shalya at the reins
void AKuruGameMode::D17Field(float Kx, float Kz)
{
	PlaceCar(D17A[0], D17A[1], PI); Player = Figures[TEXT("arjuna")]; Mount(); Player->SetPose("bow"); KuruHeld(Player, true); bControl = false;
	AKuruFigure* C = D16Car(TEXT("kcar"), Kx, Kz, 0); AKuruFigure* K = CastAs(TEXT("karna"), TEXT("karna"), Kx, Kz, 0); K->Give(1.5f, 0.016f, FLinearColor(0.16f, 0.09f, 0.04f)); D16Seat(K, C, false); K->SetPose("bow");
	AKuruFigure* Sh = CastAs(TEXT("shalya"), TEXT("shalya"), Kx, Kz, 0); KuruHeld(Sh, false); D16Seat(Sh, C, true); Sh->SetPose("reins");
}

// morning: the first hand. Bhima and Duhshasana, from the car
FKuruTask AKuruGameMode::D17Open()
{
	ResetStage(); ClearDayProps(); Dusk(0.15f); if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true);
	D17Field(8, -46); AKuruFigure* A = Player; AKuruFigure* Kr = Figures[TEXT("krishna")]; AKuruFigure* C = Figures[TEXT("chariot")]; const float Lx = D17L[0], Lz = D17L[1], Ly = Ground(Lx, Lz);
	TArray<AKuruFigure*> All = D17Ranks(-16, 22, 18, 3); D14Host({ -27, -38 }, FVector2D(0, 1), TEXT("hk")); D14Host({ 33, 44 }, FVector2D(0, -1), TEXT("hp"));
	AKuruFigure* B = CastAs(TEXT("bhima"), TEXT("bhima"), Lx + 1.6f, Lz + 2.2f, 0); AKuruFigure* Du = CastAs(TEXT("duhshasana"), TEXT("duhshasana"), Lx - 1.4f, Lz - 1.6f, 0); B->Face(Du->Pos.X, Du->Pos.Y); Du->Face(B->Pos.X, B->Pos.Y);
	B->Give(1.2f, 0.035f, FLinearColor(0.2f, 0.16f, 0.1f)); Du->Give(1.1f, 0.03f, FLinearColor(0.16f, 0.13f, 0.1f));
	auto OnA = [&](float Fov) { const FVector E = A->Eye(); Shot(E + FVector(1.5f, 0.15f, -2.3f), E - FVector(0, 0.05f, 0), Fov); }; auto OnK = [&] { const FVector E = Kr->Eye(); Shot(E + FVector(2.3f, 0.12f, -2.0f), E - FVector(0, 0.05f, 0), 30.f); };
	auto Far = [&](float Fov) { const FVector E = A->Eye(); Shot(E + FVector(-2.6f, 0.35f, 1.0f), FVector(Lx, Ly + 1.2f, Lz), Fov * 0.7f); }; auto Mid = [&] { Shot(FVector(Lx + 6, Ly + 1.7f, Lz + 6.5f), FVector(Lx, Ly + 1.3f, Lz), 34.f); };
	auto Press = [&](const TCHAR* Key, float Min) -> FKuruTask { co_await Wait(FMath::Max(Min, 0.25f)); if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(Key)); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT("")); };
	{ const FVector E = A->Eye(); Shot(E + FVector(3.4f, 0.5f, 5.f), FVector(8, E.Y - 0.4f, -46), 34.f); } co_await FadeTo(0.f, 1.6f);
	co_await Say(TEXT("D17.Open.Krishna.01")); OnA(30.f); co_await Say(TEXT("D17.Open.Arjuna.01")); OnK(); co_await Say(TEXT("D17.Open.Krishna.02")); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D17.Open.Obj")));
	co_await Say(TEXT("D17.Open.Krishna.03")); for (AKuruFigure* H : All) H->Face(Lx, Lz);
	Mid(); B->SetPose("point"); co_await Say(TEXT("D17.Open.Bhima.01")); Shot(FVector(Lx + 0.6f, Ly + 1.75f, Lz + 1.0f) + FVector(1.2f, 0, 1.2f), Du->Eye() - FVector(0, 0.05f, 0), 30.f); co_await Say(TEXT("D17.Open.Duh.01"));
	OnA(30.f); co_await Say(TEXT("D17.Open.Arjuna.02")); Far(30.f); co_await Press(TEXT("D17.Open.Raise"), 0.f); A->SetPose("point"); OnA(26.f); co_await Wait(1.4f); OnK(); co_await Say(TEXT("D17.Open.Krishna.04")); A->SetPose("bow");
	// the fight is kept at the far end of the lens; its end is not shown
	Far(22.f); for (int32 i = 0; i < 4; ++i) { B->SetPose("windup"); Du->SetPose(i % 2 ? "evade" : "strike"); co_await Wait(0.5f); B->SetPose("strike"); if (USoundWave* Dm = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Dm, 0.5f); Shake = 0.08f; if (i == 3) Du->SetPose("slump"); co_await Wait(0.6f); }
	co_await FadeTo(1.f, 0.9f); Du->SetPose("lie"); Du->Place(Lx - 1.0f, Lz - 1.0f, 0.7f); B->Place(Lx + 0.4f, Lz + 0.6f, 0); B->Face(Lx + 6, Lz + 20); B->SetPose("stand"); KuruHeld(B, false); co_await Wait(1.6f);
	Shot(FVector(Lx + 9, Ly + 1.5f, Lz + 12), FVector(Lx + 0.4f, Ly + 1.4f, Lz + 0.6f), 30.f); co_await FadeTo(0.f, 1.4f); B->SetPose("point"); co_await Say(TEXT("D17.Open.Bhima.02")); B->SetPose("stand");
	{ const FVector E = A->Eye(); Shot(E + FVector(4.f, 1.1f, 7.f), FVector(Lx / 2, Ly + 1.2f, 2), 46.f); } co_await Say(TEXT("D17.Open.Arjuna.03")); co_await Press(TEXT("D17.Open.Breath"), 2.5f); OnK(); co_await Say(TEXT("D17.Open.Krishna.05"));
	co_await FadeTo(1.f, 1.2f); bCine = false;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

// noon: the second hand and the third
FKuruTask AKuruGameMode::D17Turn()
{
	ResetStage(); ClearDayProps(); Dusk(0.3f); if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true);
	const float Kx = D17K[0], Kz = D17K[1], Ax = D17A[0], Az = D17A[1]; D17Field(Kx, Kz); AKuruFigure* A = Player; AKuruFigure* Kr = Figures[TEXT("krishna")]; AKuruFigure* K = Figures[TEXT("karna")]; AKuruFigure* Sh = Figures[TEXT("shalya")]; AKuruFigure* KC = Figures[TEXT("kcar_car")];
	TArray<AKuruFigure*> All = D17Ranks(-24, 20, 18, 5); D14Host({ -35, -46 }, FVector2D(0, 1), TEXT("hk")); D14Host({ 31, 42 }, FVector2D(0, -1), TEXT("hp"));
	auto Chest = [](AKuruFigure* H) { return H->Head() - FVector(0, 0.3f, 0); };
	auto OnA = [&](float Fov) { const FVector E = A->Eye(); Shot(E + FVector(1.5f, 0.15f, -2.3f), E - FVector(0, 0.05f, 0), Fov); }; auto OnKr = [&](float Fov) { const FVector E = Kr->Eye(); Shot(E + FVector(2.3f, 0.12f, -2.0f), E - FVector(0, 0.05f, 0), Fov); };
	auto OnK = [&](float Fov) { const FVector E = K->Eye(); Shot(E + FVector(1.5f, 0.15f, 4.0f), E - FVector(0, 0.05f, 0), Fov); };
	auto Over = [&] { const FVector E = A->Eye(); Shot(E + FVector(1.0f, 0.3f, 1.4f), K->Eye() - FVector(0.6f, 0.7f, 0), 18.f); }; auto Side = [&] { const float Y = Ground(0, (Az + Kz) / 2); Shot(FVector(16, Y + 2.8f, (Az + Kz) / 2), FVector(0, Y + 2.f, (Az + Kz) / 2), 52.f); };
	auto Twang = [&](float V) { if (USoundWave* Tw = KuruSfx(TEXT("Sfx_Twang"))) Sfx(Tw, V); };
	auto Press = [&](const TCHAR* Key) -> FKuruTask { co_await Wait(0.25f); if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(Key)); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT("")); };
	auto His = [&](float Dx) -> FKuruTask { const FVector E = K->Eye(); Shot(E + FVector(-2.6f, 0.1f, 3.4f), E - FVector(0, 0.1f, 0), 30.f); K->SetPose("windup"); co_await Wait(0.7f); K->SetPose("bow"); Twang(0.6f); Loose(Chest(K), Chest(A) + FVector(Dx, 0.5f, 0)); co_await Wait(0.3f); Over(); };
	auto Mine = [&](FVector To) -> FKuruTask { co_await Press(TEXT("D17.Turn.Loose")); A->SetPose("windup"); co_await Wait(0.3f); A->SetPose("bow"); Twang(0.8f); Loose(Chest(A), To); co_await Wait(0.35f); };
	Side(); co_await FadeTo(0.f, 1.6f); OnK(30.f); co_await Say(TEXT("D17.Turn.Karna.01")); OnA(30.f); co_await Say(TEXT("D17.Turn.Arjuna.01")); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D17.Turn.Obj")));
	Over(); for (int32 i = 0; i < 3; ++i) { co_await His(i % 2 ? -0.7f : 0.7f); co_await Mine(Chest(K) + FVector(i % 2 ? 0.6f : -0.6f, 0.4f, 0)); }
	// the serpent arrow: Krishna presses the car down and it takes the diadem
	OnK(24.f); K->SetPose("windup"); if (USoundWave* Cn = KuruSfx(TEXT("Sfx_Conch"))) Sfx(Cn, 0.25f, 1.6f); co_await Wait(1.0f); OnKr(30.f); co_await Say(TEXT("D17.Turn.Krishna.01")); Over(); co_await Press(TEXT("D17.Turn.Brace")); A->SetPose("brace");
	for (float T0 = Time; Time - T0 < 0.35f;) { RiderDrop = 0.3f * FMath::Min(1.f, (Time - T0) / 0.3f); co_await Wait(0.f); }
	K->SetPose("bow"); Twang(0.9f); Loose(Chest(K), Chest(A) + FVector(0, 0.95f, 0)); Shake = 0.3f; co_await Wait(0.22f);
	// the diadem goes with the arrow: off his head, over the back of the car, and down
	{ A->ShowSlot(TEXT("Crown"), false); const FVector E = A->Eye(), From = E + FVector(0, 0.2f, 0), Away = (FVector(Ax, 0, Az) - FVector(Kx, 0, Kz)).GetSafeNormal(); Shot(E + FVector(-Away.Z * 2.6f + Away.X * 1.2f, 0.25f, Away.X * 2.6f + Away.Z * 1.2f), E + FVector(0, 0.1f, 0), 30.f);
	  Prop(TEXT("Cylinder"), From, FVector(0.2f, 0.2f, 0.11f), FLinearColor(0.85f, 0.55f, 0.1f)); TWeakObjectPtr<AActor> Cr = DayProps.Last(); Prop(TEXT("Cone"), From, FVector(0.14f, 0.14f, 0.12f), FLinearColor(0.85f, 0.55f, 0.1f)); TWeakObjectPtr<AActor> Ct = DayProps.Last();
	  for (float T0 = Time; Time - T0 < 0.9f;) { const float U = (Time - T0) / 0.9f; const FVector P = From + Away * (3.2f * U) + FVector(0, 1.1f * U - 3.4f * U * U, 0); const FRotator R(U * 520.f, U * 200.f, U * 340.f);
		if (Cr.IsValid()) Cr->SetActorLocationAndRotation(ToUE(P.X, P.Y, P.Z), R); if (Ct.IsValid()) Ct->SetActorLocationAndRotation(ToUE(P.X, P.Y, P.Z) + R.RotateVector(FVector(0, 0, 11.f)), R); co_await Wait(0.f); }
	  if (Ct.IsValid()) Ct->Destroy(); if (Cr.IsValid()) { const FVector P = From + Away * 3.2f; Cr->SetActorLocationAndRotation(ToUE(P.X, Ground(P.X, P.Z) + 0.06f, P.Z), FRotator(0, 40, 14)); } }
	for (float T0 = Time; Time - T0 < 0.5f;) { RiderDrop = 0.3f * (1.f - FMath::Min(1.f, (Time - T0) / 0.5f)); co_await Wait(0.f); } RiderDrop = 0.f;
	A->SetPose("stand"); OnA(26.f); co_await Say(TEXT("D17.Turn.Arjuna.02")); OnKr(30.f); co_await Say(TEXT("D17.Turn.Krishna.02")); A->SetPose("bow"); Over(); co_await His(0.5f); co_await Mine(Chest(K) + FVector(0.5f, 0.3f, 0)); co_await Mine(Chest(Sh) + FVector(-0.7f, 0.2f, 0));
	// the wheel
	Shake = 0.2f; if (USoundWave* Dm = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Dm, 0.7f, 0.6f);
	for (float T0 = Time; Time - T0 < 1.2f;) { const float U = FMath::Min(1.f, (Time - T0) / 1.2f); KC->Dy = -0.42f * U; KC->Roll = -15.f * U; KC->Apply(); D16Seat(K, KC, false); D16Seat(Sh, KC, true); K->Dy -= 0.42f * U; Sh->Dy -= 0.42f * U; K->Roll = Sh->Roll = -9.f * U; K->Apply(); Sh->Apply(); co_await Wait(0.f); }
	const float Gk = Ground(Kx, Kz); Shot(FVector(Kx + 4.6f, Gk + 1.7f, Kz + 4.6f), FVector(Kx + 0.6f, Gk + 0.9f, Kz), 34.f); co_await Say(TEXT("D17.Turn.Shalya.01"));
	const float Wx = Kx + 1.75f, Wz = Kz + 0.9f, Gw = Ground(Wx, Wz); K->Dy = 0.f; K->Roll = 0.f; K->Place(Wx, Wz, 0); K->Face(Kx, Kz); KuruHeld(K, false); K->SetPose("work"); K->Dy = -0.4f; K->Apply(); co_await Wait(1.6f);
	K->Face(Ax, Az); K->SetPose("point"); Shot(FVector(Wx + 1.6f, Gw + 1.25f, Wz + 3.0f), FVector(Wx, Gw + 1.15f, Wz), 30.f); co_await Say(TEXT("D17.Turn.Karna.02")); OnKr(30.f); co_await Say(TEXT("D17.Turn.Krishna.03"));
	Shot(FVector(Wx + 0.8f, Gw + 1.3f, Wz + 1.9f), FVector(Wx, Gw + 1.25f, Wz), 26.f); co_await Say(TEXT("D17.Turn.Karna.03")); OnKr(30.f); co_await Say(TEXT("D17.Turn.Krishna.04")); OnA(30.f); co_await Say(TEXT("D17.Turn.Arjuna.03")); OnKr(26.f); co_await Say(TEXT("D17.Turn.Krishna.05"));
	// the last arrow: nothing forces it; it waits for the player's hand
	auto Aim = [&] { const FVector E = A->Eye(); Shot(E + FVector(3.0f, 0.35f, 2.6f), FVector(Wx, Gw + 0.9f, Wz), 24.f); }; Aim(); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D17.Turn.Last.Obj")) + TEXT("  ·  ") + Story.Text(TEXT("D17.Turn.Last.Sub"))); A->SetPose("windup");
	{ bool bSaid = false; int32 Waited = 0; for (;;) { const float T0 = Time; bool bHit = false; if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("D17.Turn.Loose")));
		co_await Until([&] { bHit = bInteract && Time - T0 > 0.3f && !(bAuto && !bSaid); return bHit || (!bSaid && Time - T0 > 9.f); }); if (bHit) break;
		bSaid = true; ++Waited; if (Overlay) Overlay->SetPrompt(TEXT("")); OnA(26.f); co_await Say(TEXT("D17.Turn.Arjuna.Wait")); Aim(); } UE_LOG(LogKuru, Display, TEXT("KURU wind last arrow waited %d"), Waited); }
	if (Overlay) { Overlay->SetPrompt(TEXT("")); Overlay->SetObjective(TEXT("")); } A->SetPose("bow"); Twang(1.f); Loose(Chest(A), FVector(Wx, Gw + 1.0f, Wz)); co_await Wait(0.2f); co_await FadeTo(1.f, 0.5f);
	K->SetPose("lie"); K->Dy = 0.f; K->Place(Wx + 0.5f, Wz + 1.2f, 0.6f); for (AKuruFigure* H : All) H->Face(Wx, Wz); co_await Wait(2.0f);
	A->SetPose("stand"); KuruHeld(A, false); OnKr(30.f); co_await FadeTo(0.f, 1.8f); co_await Say(TEXT("D17.Turn.Krishna.06")); OnA(26.f); co_await Say(TEXT("D17.Turn.Arjuna.04"));
	Shot(FVector(Wx + 5, Gw + 1.6f, Wz + 8), FVector(Wx, Gw + 0.4f, Wz + 0.6f), 36.f); co_await Wait(3.2f); OnKr(30.f); co_await Say(TEXT("D17.Turn.Krishna.07"));
	Side(); co_await Choose(Story.Text(TEXT("D17.Turn.Choice")), { TEXT("D17.Turn.Choice.Eyes"), TEXT("D17.Turn.Choice.Ahead") }); const bool bEyes = ChoiceIndex == 0;
	// the ride back, along the gap between the two lines
	co_await FadeTo(1.f, 0.6f); for (int32 i = 0; i < All.Num(); ++i) { const bool bKau = i % 2 == 0; const float X = -16 + (i / 2) * 2.6f, Z = bKau ? -8.5f : 0.5f; All[i]->Place(X, Z, 0); All[i]->Face(X, -4); }
	PlaceCar(-22, -4, PI / 2); A->SetPose("rail"); AKuruFigure* C = Figures[TEXT("chariot")]; const float T1 = Time;
	OnTick = [this, C, A, bEyes, T1](float Dt) { Fade = FMath::Max(0.f, Fade - Dt / 0.8f); const FVector E = A->Eye(); if (bEyes) { const bool bK = FMath::Fmod(Time - T1, 4.5f) < 2.25f; Shot(E + FVector(0.2f, 0.1f, bK ? -1.3f : 1.3f), FVector(E.X + 5.5f, E.Y - 0.35f, bK ? -8.5f : 0.5f), 40.f); } else Shot(E + FVector(0.2f, 0.9f, 1.5f), FVector(E.X + 14, E.Y - 0.6f, E.Z - 0.4f), 40.f); };
	co_await DriveTo({ FVector2D(-10, -4), FVector2D(2, -4) }, 2.8f); OnTick = nullptr;
	{ const FVector E = A->Eye(); Shot(E + FVector(3.3f, 0.25f, 1.1f), E - FVector(0, 0.15f, 0), 30.f); } co_await Say(bEyes ? TEXT("D17.Turn.Arjuna.Eyes") : TEXT("D17.Turn.Arjuna.Ahead"));
	co_await FadeTo(1.f, 1.6f); bCine = false;
	const FString Picked = bEyes ? TEXT("met_their_eyes") : TEXT("looked_ahead");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

// dusk: the camp
FKuruTask AKuruGameMode::D17Close()
{
	ResetStage(); ClearDayProps(); Dusk(1.f); const float Hx = D16Home[0], Hz = D16Home[1]; const bool bEyes = Story.Value(TEXT("D17.RideBack")) == TEXT("met_their_eyes");
	PlaceCar(60, 120, PI); AKuruFigure* A = Figures[TEXT("arjuna")]; bRiding = false; A->Dy = 0.f; A->Place(Hx + 2, Hz - 24, 0); A->SetPose("stand"); KuruHeld(A, false); Player = A; CamDist = 4.8f; bControl = false;
	AKuruFigure* Kr = Figures[TEXT("krishna")]; Kr->Dy = 0.f; Kr->SetPose("stand"); Kr->Place(Hx - 3.2f, Hz - 2.6f, 0);
	AKuruFigure* Y = CastAs(TEXT("yudhishthira"), TEXT("yudhishthira"), Hx - 1.6f, Hz - 1.2f, 0); AKuruFigure* N = CastAs(TEXT("nakula"), TEXT("nakula"), Hx + 1.8f, Hz - 1.6f, 0); AKuruFigure* B = CastAs(TEXT("bhima"), TEXT("bhima"), Hx + 3.6f, Hz + 0.6f, 0);
	for (AKuruFigure* H : { Y, N, B }) { KuruHeld(H, false); H->Face(Hx + 2, Hz - 24); } Kr->Face(Hx + 2, Hz - 24); B->Face(Hx + 9, Hz + 3); B->SetPose("sit"); B->Dy = -0.52f; B->Apply();
	D16Camp(Hx + 2, Hz - 30, Hz - 7, TEXT("guard"), true);
	Shot(A->Eye() + FVector(1.0f, 0.05f, 2.6f), A->Eye() - FVector(0, 0.06f, 0), 30.f); co_await FadeTo(0.f, 1.8f); co_await Wait(1.0f);
	bCine = false; bControl = true; CamYaw = 0.f; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D17.Close.Obj"))); co_await Reach(Hx + 0.2f, Hz - 4.8f, TEXT(""), 1.8f); bControl = false; A->Speed = 0.f; A->Place(Hx + 0.2f, Hz - 4.8f, 0);
	A->Face(Hx, Hz - 1.5f); for (AKuruFigure* H : { Y, N, Kr }) H->Face(A->Pos.X, A->Pos.Y);
	auto To = [&](AKuruFigure* H) { const FVector E = H->Eye(); Shot(FVector(A->Pos.X + (H->Pos.X > A->Pos.X ? -0.9f : 0.9f), A->Eye().Y + 0.05f, A->Pos.Y + 0.4f), E - FVector(0, 0.06f, 0), 28.f); }; auto OnA = [&] { const FVector E = A->Eye(); Shot(FVector(Hx + 0.1f, E.Y + 0.04f, Hz - 2.2f), E - FVector(0, 0.06f, 0), 26.f); };
	To(Y); co_await Say(TEXT("D17.Close.Yudh.01")); OnA(); co_await Say(TEXT("D17.Close.Arjuna.01")); To(N); co_await Say(TEXT("D17.Close.Nakula.01")); { const float Gb = Ground(B->Pos.X, B->Pos.Y); Shot(FVector(B->Pos.X + 2.6f, Gb + B->Height * 0.6f, B->Pos.Y + 0.6f), FVector(B->Pos.X, Gb + B->Height * 0.56f, B->Pos.Y), 32.f); } co_await Say(TEXT("D17.Close.Bhima.01"));
	OnA(); co_await Say(bEyes ? TEXT("D17.Close.Arjuna.Eyes") : TEXT("D17.Close.Arjuna.Ahead")); To(Kr); co_await Say(TEXT("D17.Close.Krishna.01")); const float Gy = Ground(A->Pos.X, A->Pos.Y); To(Y); co_await Say(TEXT("D17.Close.Yudh.02")); co_await Wait(1.2f);
	co_await FadeTo(1.f, 2.f); bCine = false; CamDist = 0.f; ClearDayProps();
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}

// ---- Day 18: "Water Without Wind". The dart, a field with almost nobody left to ask, the lake that does not move, the mace beside it, and the car that burns once Arjuna is down. ----
static const float D18Sh[2] = { 0, -10 }, D18Sp[2] = { -38, 26 }, D18Hu[2] = { -84, 62 }, D18Shore[2] = { -126, 90 }, D18Duel[2] = { -119, 92 }, D18Car[2] = { -6, 279 };
static constexpr float D18Level = -1.f;

// one flat sheet at a fixed level, so the low ground west of the shore is under it
UMaterialInstanceDynamic* AKuruGameMode::D18Lake()
{
	for (const auto& Cloth : BakedStandards) if (Cloth.IsValid()) Cloth->SetActorHiddenInGame(true);
	const float Sx = D18Shore[0], Sz = D18Shore[1];
	UMaterialInstanceDynamic* Water = nullptr;
	if (AStaticMeshActor* L = Cast<AStaticMeshActor>(D13Disc(FVector(LakeCentre.X, D18Level, LakeCentre.Y), FVector(0, 1, 0), LakeRadius, FLinearColor(0.012f, 0.022f, 0.02f))))
		if (auto* Surface = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Water.M_Water")))
			Water = L->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0, Surface);
	const float Rd[5][5] = { { -3, -9, 5, 420, 2 }, { -2, 10, 6, 520, 5 }, { -7, 22, 7, 600, 7 }, { -6, -24, 7, 600, 11 }, { 3, 17, 3, 160, 13 } };
	for (const auto& R : Rd) Reeds(Sx + R[0], Sz + R[1], R[2], int32(R[3]), int32(R[4]));
	Reeds(-147, 102, 4.8f, 510, 19);
	Reeds(-153, 106, 6.2f, 375, 23);
	PlaceScenery(Scenery(TEXT("Shoal"), TEXT("Reeds")), FVector(-182, D18Level, 140));
	Reeds(-162, 119, 7.f, 690, 29);
	Reeds(-184, 112, 8.f, 810, 31);
	return Water;
}
// the car and its crew are parked out of the day; Arjuna and Krishna walk
void AKuruGameMode::D18Setup(float DuskK)
{
	ResetStage(); ClearDayProps(); Dusk(DuskK); if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true); PlaceCar(160, 150, PI); bRiding = false; bMace = false; bControl = false; CamDist = 4.8f;
	for (const TCHAR* Id : { TEXT("arjuna"), TEXT("krishna") }) { AKuruFigure* H = Figures[Id]; H->Dy = 0.f; H->SetPose("stand"); KuruHeld(H, false); }
}

FKuruTask AKuruGameMode::D18Open()
{
	D18Setup(0.2f); const float Sx = D18Sh[0], Sz = D18Sh[1];
	AKuruFigure* Y = CastAs(TEXT("yudhishthira"), TEXT("yudhishthira"), 0, 16, 0); KuruHeld(Y, false); Y->Face(Sx, Sz); Player = Y; Figures[TEXT("arjuna")]->Place(150, 150, 0);
	AKuruFigure* Kr = Figures[TEXT("krishna")]; Kr->Place(-1.8f, 17, 0); Kr->Face(0, 16); AKuruFigure* Sa = CastAs(TEXT("sahadeva"), TEXT("sahadeva"), 1.9f, 16.6f, 0); KuruHeld(Sa, false); Sa->Face(0, 16); Sa->Give(2.1f, 0.018f, FLinearColor(0.12f, 0.07f, 0.03f)); Sa->SetPose("spear");
	D16Car(TEXT("shcar"), Sx + 3.2f, Sz - 3, 0); AKuruFigure* Sh = CastAs(TEXT("shalya"), TEXT("shalya"), Sx, Sz, 0); Sh->Face(0, 16);
	TArray<AKuruFigure*> Kl; for (int32 i = 0; i < 9; ++i) { const float X = (i - 4) * 3.4f + 1; if (FMath::Abs(X) < 5) continue; AKuruFigure* H = CastAs(TEXT("rival"), FString::Printf(TEXT("kl%d"), i), X, Sz - 6 - (i % 2) * 2, 0); H->Face(0, 16); H->Give(2.3f, 0.02f, D11Dark); H->SetPose("spear"); Kl.Add(H); }
	// a camera beside `From`, looking at `H`
	auto To = [&](AKuruFigure* From, AKuruFigure* H, float Fov) { H->Face(From->Pos.X, From->Pos.Y); From->Face(H->Pos.X, H->Pos.Y); const float Dx = H->Pos.X - From->Pos.X, Dz = H->Pos.Y - From->Pos.Y, L = FMath::Max(0.01f, FMath::Sqrt(Dx * Dx + Dz * Dz)); if (L > 3.f) { Shot(FVector(H->Pos.X - Dx / L * 2.8f - Dz / L * 0.6f, H->Eye().Y + 0.05f, H->Pos.Y - Dz / L * 2.8f + Dx / L * 0.6f), H->Eye() - FVector(0, 0.08f, 0), Fov + 6.f); return; } Shot(FVector(From->Pos.X - Dx / L * 0.9f - Dz / L * 1.7f, From->Eye().Y + 0.18f, From->Pos.Y - Dz / L * 0.9f + Dx / L * 1.7f), H->Eye() - FVector(0, 0.06f, 0), Fov + 4.f); };
	auto Press = [&](const TCHAR* Key) -> FKuruTask { co_await Wait(0.25f); if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(Key)); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT("")); };
	auto Walk = [&](float X, float Z, const TCHAR* Prompt, float R) -> FKuruTask { bCine = false; bControl = true; co_await Reach(X, Z, Prompt ? Story.Text(Prompt) : FString(), R); bControl = false; Y->Speed = 0.f; };
	const float Gy = Ground(0, 16); Shot(FVector(2.6f, Gy + 1.8f, 20), FVector(-0.6f, Gy + 1.4f, 12), 36.f); co_await FadeTo(0.f, 1.6f);
	To(Y, Kr, 28.f); co_await Say(TEXT("D18.Open.Krishna.01")); To(Kr, Y, 28.f); co_await Say(TEXT("D18.Open.Yudh.01")); To(Y, Kr, 28.f); co_await Say(TEXT("D18.Open.Krishna.02"));
	To(Y, Sa, 34.f); co_await Press(TEXT("D18.Open.Take")); Sa->Drop(); Sa->SetPose("stand"); Y->Give(2.1f, 0.018f, FLinearColor(0.12f, 0.07f, 0.03f)); Y->SetPose("spear");
	CamYaw = PI; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D18.Open.Obj"))); co_await Walk(Sx, Sz + 9, nullptr, 2.f);
	Y->Face(Sx, Sz); Sh->Face(Y->Pos.X, Y->Pos.Y); To(Y, Sh, 26.f); co_await Say(TEXT("D18.Open.Shalya.01")); To(Sh, Y, 26.f); co_await Say(TEXT("D18.Open.Yudh.02"));
	Shot(FVector(5.5f, Gy + 1.7f, Sz + 5), FVector(0, Gy + 1.2f, Sz + 4.5f), 44.f); co_await Press(TEXT("D18.Open.Throw")); Y->SetPose("windup"); co_await Wait(0.45f); Y->SetPose("strike"); Y->Drop();
	if (USoundWave* Tw = KuruSfx(TEXT("Sfx_Twang"))) Sfx(Tw, 0.7f, 0.6f); Loose(Y->Head() - FVector(0, 0.1f, 0), Sh->Head() - FVector(0, 0.4f, 0)); co_await Wait(0.3f); Shake = 0.12f; Sh->SetPose("slump"); co_await Wait(0.9f); Sh->SetPose("lie");
	Y->SetPose("stand"); { const float G2 = Ground(Sx, Sz); Shot(FVector(-3.2f, G2 + 1.0f, Sz + 3.4f), FVector(0, G2 + 0.3f, Sz), 34.f); } co_await Wait(1.4f); co_await Say(TEXT("D18.Open.Yudh.03"));
	co_await FadeTo(1.f, 1.2f); for (AKuruFigure* H : Kl) H->SetActorHiddenInGame(true); Sa->Place(Y->Pos.X + 1.6f, Y->Pos.Y + 1.4f, 0); Kr->Place(Y->Pos.X - 1.7f, Y->Pos.Y + 1.6f, 0); Sa->Face(Y->Pos.X, Y->Pos.Y); Kr->Face(Y->Pos.X, Y->Pos.Y); Y->Face(Sa->Pos.X, Sa->Pos.Y);
	To(Y, Sa, 28.f); co_await FadeTo(0.f, 1.4f); co_await Say(TEXT("D18.Open.Sahadeva.01")); To(Sa, Y, 28.f); co_await Say(TEXT("D18.Open.Yudh.04")); To(Y, Kr, 28.f); co_await Say(TEXT("D18.Open.Krishna.03"));
	// the search: testimony from the few who are left
	const float Px = D18Sp[0], Pz = D18Sp[1], Hx = D18Hu[0], Hz = D18Hu[1]; AKuruFigure* Sp = CastAs(TEXT("rival"), TEXT("spearman"), Px, Pz, 0); Sp->Face(0, 6); Sp->SetPose("sit"); Sp->Dy = -0.45f; Sp->Apply();
	AKuruFigure* H1 = CastAs(TEXT("camp"), TEXT("hunter1"), Hx, Hz, 0); AKuruFigure* H2 = CastAs(TEXT("mitra"), TEXT("hunter2"), Hx - 1.4f, Hz + 1.0f, 0); H1->Face(Px, Pz); H2->Face(Px, Pz);
	auto Voices = [&](const TCHAR* K) { if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D18.Open.Search.Obj")) + TEXT("  ·  ") + Story.Text(K)); };
	co_await FadeTo(1.f, 0.6f); Y->Place(Px + 16, Pz - 7, 0); Y->Face(Px, Pz); CamYaw = PI / 2; Voices(TEXT("D18.Open.Voices.3")); bCine = false; co_await FadeTo(0.f, 1.0f); co_await Walk(Px + 1.6f, Pz - 0.6f, TEXT("D18.Open.Ask"), 2.2f);
	Y->Face(Px, Pz); { const float G2 = Ground(Px, Pz); FVector2D D(Px - Y->Pos.X, Pz - Y->Pos.Y); D.Normalize(); Shot(FVector(Px - D.X * 1.6f - D.Y * 2.4f, G2 + 1.3f, Pz - D.Y * 1.6f + D.X * 2.4f), FVector(Px - D.X * 0.5f, G2 + 0.9f, Pz - D.Y * 0.5f), 34.f); } co_await Say(TEXT("D18.Open.Spear.01")); co_await Say(TEXT("D18.Open.Spear.02"));
	co_await FadeTo(1.f, 0.6f); Y->Place(Hx + 15, Hz - 8, 0); Y->Face(Hx, Hz); Voices(TEXT("D18.Open.Voices.2")); bCine = false; co_await FadeTo(0.f, 1.0f); co_await Walk(Hx + 1.6f, Hz - 0.8f, TEXT("D18.Open.Ask"), 2.2f);
	Y->Face(Hx, Hz); H1->Face(Y->Pos.X, Y->Pos.Y); H2->Face(Y->Pos.X, Y->Pos.Y); To(Y, H1, 30.f); co_await Say(TEXT("D18.Open.Hunter.01"), H1); H1->Face(D18Shore[0], D18Shore[1]); H1->SetPose("point"); { const FVector Hd = H1->Head(); const float Fx = FMath::Sin(H1->YawRad), Fz = FMath::Cos(H1->YawRad); Shot(FVector(Hd.X + Fx * 2.4f + Fz * 1.5f, Hd.Y + 0.1f, Hd.Z + Fz * 2.4f - Fx * 1.5f), Hd - FVector(0, 0.25f, 0), 34.f); } co_await Say(TEXT("D18.Open.Hunter.02"), H1); H1->SetPose("stand");
	// the lake: his own face and no wind
	co_await FadeTo(1.f, 0.8f); auto* Water = D18Lake(); const float Lx = D18Shore[0], Lz = D18Shore[1], Ly = Ground(Lx, Lz); Y->Place(Lx + 17, Lz + 2, 0); Y->Face(Lx, Lz); CamYaw = PI / 2; Kr->Place(Lx + 3.4f, Lz + 2.6f, 0); Kr->Face(Lx - 30, Lz);
	AKuruFigure* Bh = CastAs(TEXT("bhima"), TEXT("bhima"), Lx + 6, Lz - 3, 0); Bh->Face(Lx - 30, Lz); Bh->Give(1.2f, 0.035f, FLinearColor(0.2f, 0.16f, 0.1f)); AKuruFigure* Ar = Figures[TEXT("arjuna")]; Ar->Place(Lx + 6.5f, Lz + 5.5f, 0); Ar->Face(Lx - 30, Lz);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D18.Open.Lake.Obj")) + TEXT("  ·  ") + Story.Text(TEXT("D18.Open.Voices.0"))); bCine = false; co_await FadeTo(0.f, 1.4f); co_await Walk(Lx + 0.6f, Lz, TEXT("D18.Open.Look"), 1.8f);
	if (Overlay) Overlay->SetObjective(TEXT(""));
	Y->Face(Lx - 30, Lz); Shot(FVector(Lx + 0.2f, Ly + 1.75f, Lz + 0.25f), FVector(Lx - 7, D18Level, Lz + 0.2f), 46.f); co_await Wait(2.6f); co_await Say(TEXT("D18.Open.Yudh.05"));
	To(Y, Kr, 28.f); co_await Say(TEXT("D18.Open.Krishna.04")); Shot(FVector(Lx + 3.5f, Ly + 1.9f, Lz - 3.2f), FVector(Lx - 9, D18Level + 0.4f, Lz + 1), 40.f); co_await Press(TEXT("D18.Open.Call")); Y->SetPose("point"); co_await Say(TEXT("D18.Open.Yudh.06")); Y->SetPose("stand");
	const float Dx = Lx - 16, Dz = Lz + 1, Dg = Ground(Dx, Dz); AKuruFigure* Du = CastAs(TEXT("duryodhana"), TEXT("duryodhana"), Dx, Dz, 0); KuruHeld(Du, false); Du->Face(Lx, Lz); Du->Give(1.2f, 0.035f, FLinearColor(0.16f, 0.13f, 0.1f)); Du->Dy = D18Level - Du->Height - .32f - Dg; Du->Apply();
	Shot(FVector(Lx - 1, D18Level + 0.5f, Lz - 2.6f), FVector(Dx, D18Level + 0.5f, Dz), 34.f); co_await Say(TEXT("D18.Open.Dur.01")); To(Kr, Y, 28.f); co_await Say(TEXT("D18.Open.Yudh.07"));
	Shot(FVector(Dx + 6.5f, D18Level + 1.65f, Dz - 2.8f), FVector(Dx, D18Level + .54f, Dz), 27.f);
	const float D0 = Du->Dy, T0 = Time;
	co_await Until([&] {
		const float U = FMath::Min(1.f, (Time - T0) / 4.6f);
		Du->Dy = D0 * (1.f - FMath::SmoothStep(0.f, .86f, U));
		Du->Apply();
		if (Water) Water->SetVectorParameterValue(TEXT("Wake"), FLinearColor(Dx, Dz, 5.f*U));
		return U >= 1.f;
	});
	To(Kr, Y, 28.f); co_await Say(TEXT("D18.Open.Yudh.08")); To(Y, Kr, 28.f); co_await Say(TEXT("D18.Open.Krishna.05")); Shot(FVector(Dx + 4.5f, D18Level + 1.5f, Lz - 2.2f), Du->Eye(), 28.f); Du->Face(Bh->Pos.X, Bh->Pos.Y); Du->SetPose("point"); co_await Say(TEXT("D18.Open.Dur.02"));
	co_await FadeTo(1.f, 1.4f); bCine = false;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

// afternoon: the mace, beside the water
FKuruTask AKuruGameMode::D18Turn()
{
	D18Setup(0.35f); D18Lake(); const float X0 = D18Duel[0], Z0 = D18Duel[1], Gy = Ground(X0, Z0), Lx = D18Shore[0], Lz = D18Shore[1];
	AKuruFigure* B = CastAs(TEXT("bhima"), TEXT("bhima"), X0 + 1.6f, Z0, 0); AKuruFigure* Du = CastAs(TEXT("duryodhana"), TEXT("duryodhana"), X0 - 1.6f, Z0, 0); KuruHeld(B, false); KuruHeld(Du, false); B->Face(Du->Pos.X, Du->Pos.Y); Du->Face(B->Pos.X, B->Pos.Y);
	B->Give(1.2f, 0.035f, FLinearColor(0.2f, 0.16f, 0.1f)); Du->Give(1.2f, 0.035f, FLinearColor(0.16f, 0.13f, 0.1f)); Player = B;
	AKuruFigure* Y = CastAs(TEXT("yudhishthira"), TEXT("yudhishthira"), X0 + 7, Z0 - 5, 0); AKuruFigure* Kr = Figures[TEXT("krishna")]; Kr->Place(X0 + 8, Z0 - 1.5f, 0); AKuruFigure* Ar = Figures[TEXT("arjuna")]; Ar->Place(X0 + 8.2f, Z0 + 1.6f, 0);
	AKuruFigure* Na = CastAs(TEXT("nakula"), TEXT("nakula"), X0 + 7.4f, Z0 + 4.8f, 0); AKuruFigure* Sa = CastAs(TEXT("sahadeva"), TEXT("sahadeva"), X0 + 6.2f, Z0 + 7.6f, 0); TArray<AKuruFigure*> W = { Y, Kr, Ar, Na, Sa }; for (AKuruFigure* H : W) { KuruHeld(H, false); H->Face(X0, Z0); }
	auto To = [&](AKuruFigure* From, AKuruFigure* H, float Fov) { const float Dx = H->Pos.X - From->Pos.X, Dz = H->Pos.Y - From->Pos.Y, L = FMath::Max(0.01f, FMath::Sqrt(Dx * Dx + Dz * Dz)); Shot(FVector(From->Pos.X - Dx / L * 0.9f - Dz / L * 1.7f, From->Eye().Y + 0.18f, From->Pos.Y - Dz / L * 0.9f + Dx / L * 1.7f), H->Eye() - FVector(0, 0.06f, 0), Fov + 4.f); };
	auto Wide = [&] { Shot(FVector(X0 + 0.8f, Gy + 1.35f, Z0 - 6.6f), FVector(X0, Gy + 1.2f, Z0), 30.f); }; auto OnD = [&](float Fov) { Shot(FVector(B->Pos.X + 0.3f, B->Eye().Y + 0.1f, B->Pos.Y - 1.0f), Du->Eye(), Fov); }; auto OnB = [&](float Fov) { Shot(FVector(Du->Pos.X - 0.3f, Du->Eye().Y + 0.1f, Du->Pos.Y - 1.0f), B->Eye(), Fov); };
	auto Low = [&] { Shot(FVector(Du->Pos.X - 2.2f, Gy + 0.9f, Du->Pos.Y - 2.6f), FVector(Du->Pos.X + 0.5f, Gy + 0.25f, Du->Pos.Y), 40.f); };
	auto Press = [&](const TCHAR* Key) -> FKuruTask { co_await Wait(0.25f); if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(Key)); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT("")); };
	auto Thud = [&](float V, float P) { if (USoundWave* Dm = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Dm, V, P); };
	Wide(); co_await FadeTo(0.f, 1.6f); OnD(28.f); co_await Say(TEXT("D18.Turn.Dur.01")); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D18.Turn.Obj")));
	// he is quicker: every exchange ends with the player hit
	auto Exchange = [&](int32 i) -> FKuruTask { Wide(); co_await Press(TEXT("D18.Turn.Strike")); B->SetPose("windup"); co_await Wait(0.34f); Du->SetPose("evade"); B->SetPose("strike"); co_await Wait(0.3f); Du->SetPose("windup"); co_await Wait(0.22f); Du->SetPose("strike"); B->SetPose("brace"); Thud(0.6f, 1.f); Shake = 0.14f + i * 0.03f; co_await Wait(0.5f); B->SetPose("stand"); Du->SetPose("stand"); };
	co_await Exchange(0); co_await Exchange(1); OnB(28.f); co_await Say(TEXT("D18.Turn.Bhima.01")); co_await Exchange(2);
	To(Ar, Kr, 28.f); co_await Say(TEXT("D18.Turn.Krishna.01")); To(Kr, Ar, 28.f); Ar->Face(B->Pos.X, B->Pos.Y); Ar->SetPose("point"); co_await Say(TEXT("D18.Turn.Arjuna.01")); OnB(24.f); co_await Say(TEXT("D18.Turn.Bhima.02")); Ar->SetPose("stand");
	Wide(); co_await Press(TEXT("D18.Turn.Low")); B->SetPose("windup"); co_await Wait(0.4f); B->SetPose("strike"); Thud(0.9f, 0.6f); Shake = 0.3f; Du->SetPose("slump"); co_await Wait(0.9f); Du->SetPose("lie"); Du->Drop(); B->SetPose("stand"); co_await Wait(1.0f);
	Low(); co_await Say(TEXT("D18.Turn.Dur.02")); Y->Face(B->Pos.X, B->Pos.Y); FrontShot(Y, 2.6f, 1.1f, 32.f); Y->SetPose("point"); co_await Say(TEXT("D18.Turn.Yudh.01")); Y->SetPose("stand");
	B->Place(X0 + 1.9f, Z0 + 1.2f, 0); B->Face(Du->Pos.X, Du->Pos.Y); To(Y, Kr, 28.f); co_await Say(TEXT("D18.Turn.Krishna.02")); Low(); co_await Say(TEXT("D18.Turn.Dur.03"));
	Shot(FVector(X0 + 1.2f, Gy + 1.3f, Z0 - 6.2f), FVector(X0 + 0.1f, Gy + 0.7f, Z0 + 0.6f), 42.f);
	co_await Choose(Story.Text(TEXT("D18.Turn.Choice")), { TEXT("D18.Turn.Choice.Stay"), TEXT("D18.Turn.Choice.Away") }); const bool bStay = ChoiceIndex == 0;
	if (bStay)
	{
		co_await FadeTo(1.f, 0.8f); for (AKuruFigure* H : W) H->Place(150, 150, 0); B->Drop(); B->Place(Du->Pos.X + 0.3f, Du->Pos.Y + 1.5f, 0); B->Face(Lx - 30, Lz); B->SetPose("sit"); B->Dy = -0.45f; B->Apply(); Prop(TEXT("Sphere"), FVector(B->Pos.X, Gy + 0.16f, B->Pos.Y), FVector(0.62f, 0.56f, 0.5f), FLinearColor(0.2f, 0.17f, 0.14f)); Dusk(1.f);
		Shot(FVector(Du->Pos.X + 5.2f, Gy + 1.0f, Du->Pos.Y + 0.75f), FVector(Du->Pos.X + 0.15f, Gy + 0.75f, Du->Pos.Y + 0.75f), 34.f); co_await FadeTo(0.f, 1.6f); co_await Say(TEXT("D18.Turn.Stay.Bhima.01")); Low(); co_await Say(TEXT("D18.Turn.Stay.Dur.01"));
		Shot(FVector(Du->Pos.X + 4.5f, Gy + 1.3f, Du->Pos.Y + 2.5f), FVector(Lx - 12, D18Level, Lz), 40.f); co_await Wait(1.6f); co_await Say(TEXT("D18.Turn.Stay.Bhima.02")); co_await Wait(1.0f); B->Dy = 0.f;
	}
	else
	{
		OnB(26.f); co_await Say(TEXT("D18.Turn.Away.Bhima.01")); for (AKuruFigure* H : W) H->Place(150, 150, 0); bCine = false; bControl = true; CamYaw = -PI / 2; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D18.Turn.Choice.Away")));
		// the names follow him as he goes
		FKuruTask L = Say(TEXT("D18.Turn.Away.Dur.01")); L.Start(); co_await Reach(X0 + 22, Z0 + 3, TEXT(""), 2.5f); bControl = false; B->Speed = 0.f; co_await Until([&] { return L.Done(); });
		Shot(B->Eye() + FVector(2.4f, 0.1f, 1.2f), B->Eye(), 28.f); co_await Say(TEXT("D18.Turn.Away.Bhima.02"));
	}
	co_await FadeTo(1.f, 1.6f); bCine = false;
	const FString Picked = bStay ? TEXT("stayed") : TEXT("walked_away");
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

// dusk: the car
FKuruTask AKuruGameMode::D18Close()
{
	ResetStage(); ClearDayProps(); Dusk(1.f); const float Cx = D18Car[0], Cz = D18Car[1], Cy = Ground(Cx, Cz); const bool bStay = Story.Value(TEXT("D18.ByTheWater")) == TEXT("stayed");
	PlaceCar(Cx, Cz, 0); Player = Figures[TEXT("arjuna")]; Mount(); AKuruFigure* A = Player; A->SetPose("bow"); KuruHeld(A, true); bControl = false; AKuruFigure* Kr = Figures[TEXT("krishna")]; AKuruFigure* C = Figures[TEXT("chariot")];
	D16Camp(Cx + 2, Cz - 33, Cz - 10, TEXT("guard"), true);
	auto To = [&](AKuruFigure* From, AKuruFigure* H, float Fov) { const float Dx = H->Pos.X - From->Pos.X, Dz = H->Pos.Y - From->Pos.Y, L = FMath::Max(0.01f, FMath::Sqrt(Dx * Dx + Dz * Dz)); Shot(FVector(From->Pos.X - Dx / L * 0.9f - Dz / L * 1.7f, From->Eye().Y + 0.18f, From->Pos.Y - Dz / L * 0.9f + Dx / L * 1.7f), H->Eye() - FVector(0, 0.06f, 0), Fov + 4.f); };
	auto OnA = [&] { const FVector E = A->Eye(); Shot(E + FVector(2.6f, 0.2f, 1.6f), E - FVector(0, 0.05f, 0), 30.f); }; auto OnK = [&] { const FVector E = Kr->Eye(); Shot(E + FVector(-2.3f, 0.12f, 2.0f), E - FVector(0, 0.05f, 0), 30.f); };
	auto Whole = [&](float D) { Shot(FVector(Cx + D, Cy + 2.4f, Cz + D * 0.5f), FVector(Cx, Cy + 1.5f, Cz + 2), 40.f); };
	Whole(9); co_await FadeTo(0.f, 1.8f); OnK(); co_await Say(TEXT("D18.Close.Krishna.01")); OnA(); co_await Say(TEXT("D18.Close.Arjuna.01")); OnK(); co_await Say(TEXT("D18.Close.Krishna.02"));
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D18.Close.Obj"))); Whole(8); co_await Wait(0.25f); if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("D18.Close.Down"))); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT(""));
	const float Ax = Cx + 4.2f, Az = Cz - 1.5f; co_await FadeTo(1.f, 0.4f); bRiding = false; A->Dy = 0.f; A->Place(Ax, Az, 0); A->Face(Cx, Cz); A->SetPose("stand"); co_await FadeTo(0.f, 0.5f); co_await Wait(1.6f);
	co_await FadeTo(1.f, 0.4f); Kr->Dy = 0.f; Kr->SetPose("stand"); Kr->Place(Ax + 0.6f, Az + 1.8f, 0); Kr->Face(Cx, Cz); for (int32 h = 0; h < 4; ++h) if (AKuruFigure* Hs = Figures[FString::Printf(TEXT("horse%d"), h)]) Hs->Place(170 + h * 2, 150, PI); if (Overlay) Overlay->SetObjective(TEXT("")); co_await FadeTo(0.f, 0.5f);
	Shot(FVector(Ax + 1.2f, Cy + 1.6f, Az - 2.2f), FVector(Cx, Cy + 4.2f, Cz), 40.f); co_await Say(TEXT("D18.Close.Arjuna.02"));
	// it burns from nothing: flames climb, the car settles, and ash is left
	Whole(10); DNLight(FVector(Cx + 1.5f, Cy + 2.2f, Cz - 1.2f), 26000.f, FLinearColor(1.f, 0.42f, 0.12f), 2600.f); if (USoundWave* Dm = KuruSfx(TEXT("Sfx_Drum"))) Sfx(Dm, 0.5f, 0.4f);
	{ const float Fl[14][4] = { { 0, 0.2f, 0.5f, 0.8f }, { 0.7f, -0.5f, 0.42f, 1.0f }, { -0.7f, 0.6f, 0.42f, 1.0f }, { 0.9f, 0.3f, 0.4f, 0.3f }, { -0.9f, -0.2f, 0.4f, 0.3f }, { 0, 0, 0.38f, 2.2f }, { 0.6f, 0.5f, 0.3f, 2.5f }, { -0.5f, -0.4f, 0.32f, 2.4f }, { 0.2f, 1.7f, 0.36f, 0.6f }, { -0.3f, 2.5f, 0.3f, 0.5f }, { 0.2f, 3.3f, 0.28f, 0.45f }, { 0, -1.2f, 0.34f, 0.5f }, { 0.5f, -1.0f, 0.28f, 1.5f }, { -0.6f, 0.9f, 0.3f, 1.7f } };
	  TOptional<FKuruTask> L; const float T0 = Time; int32 Lit = 0; bool bSaid = false; const float Yaw0 = C->GetActorRotation().Yaw;
	  co_await Until([&] { const float U = FMath::Min(1.f, (Time - T0) / 6.f); while (Lit < 14 && U * 2.2f > Lit / 14.f) { const float* F = Fl[Lit++]; Prop(TEXT("Sphere"), FVector(Cx + F[0], Cy + F[3] + F[2], Cz + F[1]), FVector(F[2] * 0.5f, F[2] * 0.5f, F[2] * 2.4f), FLinearColor(5.f, 0.8f, 0.04f)); }
		if (U > 0.18f && !bSaid) { bSaid = true; L.Emplace(Say(TEXT("D18.Close.Arjuna.03"))); L->Start(); } if (U > 0.55f) { const float K = (U - 0.55f) / 0.45f; C->Dy = -0.5f * K; C->Apply(); C->SetActorRotation(FRotator(0, Yaw0, 9.f * K)); } return U >= 1.f && L.IsSet() && L->Done(); }); }
	D13Disc(FVector(Cx, Cy + 0.05f, Cz + 1.4f), FVector(0, 1, 0), 3.4f, FLinearColor(0.01f, 0.008f, 0.006f)); co_await Wait(1.2f);
	A->Face(Kr->Pos.X, Kr->Pos.Y); Kr->Face(A->Pos.X, A->Pos.Y); To(A, Kr, 28.f); co_await Say(TEXT("D18.Close.Krishna.03")); To(Kr, A, 28.f); co_await Say(TEXT("D18.Close.Arjuna.04")); To(A, Kr, 28.f); co_await Say(TEXT("D18.Close.Krishna.04"));
	// the others come up
	co_await FadeTo(1.f, 0.8f); AKuruFigure* Y = CastAs(TEXT("yudhishthira"), TEXT("yudhishthira"), Ax + 2.6f, Az - 2.2f, 0); AKuruFigure* B = CastAs(TEXT("bhima"), TEXT("bhima"), Ax + 3.6f, Az + 0.4f, 0); AKuruFigure* Na = CastAs(TEXT("nakula"), TEXT("nakula"), Ax + 2.2f, Az + 2.6f, 0); AKuruFigure* Sa = CastAs(TEXT("sahadeva"), TEXT("sahadeva"), Ax + 0.4f, Az + 3.6f, 0);
	for (AKuruFigure* H : { Y, B, Na, Sa }) { KuruHeld(H, false); H->Face(Ax, Az); } A->Face(Y->Pos.X, Y->Pos.Y);
	Shot(FVector(Ax - 3.5f, Cy + 1.9f, Az - 4.2f), FVector(Ax + 1.6f, Cy + 1.35f, Az + 0.6f), 42.f); co_await FadeTo(0.f, 1.2f); To(A, B, 28.f); co_await Say(bStay ? TEXT("D18.Close.Bhima.Stay") : TEXT("D18.Close.Bhima.Away")); To(A, Y, 28.f); co_await Say(TEXT("D18.Close.Yudh.01"));
	Kr->Face(Y->Pos.X, Y->Pos.Y); To(A, Kr, 28.f); co_await Say(TEXT("D18.Close.Krishna.05")); To(Kr, A, 28.f); co_await Say(TEXT("D18.Close.Arjuna.05")); To(A, Kr, 24.f); co_await Say(TEXT("D18.Close.Krishna.06"));
	Shot(FVector(Ax + 7, Cy + 2.6f, Az - 7), FVector(Cx, Cy + 0.6f, Cz + 2), 44.f); co_await Wait(3.0f); co_await FadeTo(1.f, 2.2f); bCine = false; C->Dy = 0.f; C->SetActorRotation(FRotator(0, C->GetActorRotation().Yaw, 0)); ClearDayProps();
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}


// ---- Aftermath 1: "Who Is Left to Tell It". The night raid is not shown. Ila walks the burnt camp at dawn with the one
// man who got out, and enters the dead by testimony and by objects. One line has no witness. At the water Kunti names Karna. ----
static const float A1Rope[2] = { 9, 263.4f }, A1T1[2] = { 13, 284 }, A1Helm[2] = { 3, 276 }, A1T2[2] = { -13, 266 }, A1Lines[2] = { -19, 251 };

// Seed the remnants by site so the camp is stable across save and reload.
void AKuruGameMode::A1Burnt(float X, float Z, float S, bool bLit)
{
	const float Y = Ground(X, Z);
	FRandomStream Rand(FMath::RoundToInt(100*X + 71*Z));
	auto* Spot = GetWorld()->SpawnActor<AActor>();
	auto* Ash = NewObject<UDecalComponent>(Spot);
	Spot->SetRootComponent(Ash);
	Ash->DecalSize = FVector(24, 310*S, 256*S);
	Ash->SetDecalMaterial(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Hall/M_Ash.M_Ash")));
	Ash->RegisterComponent();
	Spot->SetActorLocationAndRotation(ToUE(X,Y,Z), FRotator(-90,Rand.FRandRange(0,360),0));
	DayProps.Add(Spot);
	const int32 Count = Rand.RandRange(2,5);
	for (int32 i = 0; i < Count; ++i)
	{
		const float L = Rand.FRandRange(1.4f,3.1f)*S, Lean = Rand.FRandRange(31,79);
		const FVector At(X+Rand.FRandRange(-.8f,.8f),Y+L*.48f*FMath::Cos(FMath::DegreesToRadians(Lean)),Z+Rand.FRandRange(-.75f,.75f));
		Prop(TEXT("Cylinder"), At, FVector(.065f,.065f,L), FLinearColor(.017f,.012f,.01f));
		DayProps.Last()->SetActorRotation(FRotator(Lean,Rand.FRandRange(0,360),0));
	}
	PlaceScenery(Scenery(TEXT("BurntFold")), FVector(X,Y,Z), Rand.FRandRange(0,360), FVector(S,S,Rand.FRandRange(.62f,1.2f)));
	if (!bLit) return;
	auto* Embers = Scenery(TEXT("Wick"));
	for (int32 i=0; i<9; i++)
		PlaceScenery(Embers, FVector(X+Rand.FRandRange(.6f,1.12f),Y+.012f,Z+Rand.FRandRange(-.5f,.1f)),0,FVector(1,1,Rand.FRandRange(.16f,.63f)));
	DNLight(FVector(X+.8f,Y+.27f,Z-.2f), 135.f, FLinearColor(1.f,.19f,.035f), 180.f);
}

void AKuruGameMode::A1Setup(float DuskK, bool bCamp)
{
	ResetStage(); ClearDayProps(); Dusk(DuskK); if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true); PlaceCar(160, 150, PI); bRiding = false; bMace = false; bControl = false; CamDist = 4.4f;
	for (const TCHAR* Id : { TEXT("arjuna"), TEXT("krishna") }) { AKuruFigure* H = Figures[Id]; H->Dy = 0.f; H->SetPose("stand"); KuruHeld(H, false); H->Place(150, 150, 0); }
	// nobody is left in the lanes
	for (const auto& KV : Figures) if (KV.Key.StartsWith(TEXT("camp")) || KV.Key.StartsWith(TEXT("walker"))) KV.Value->SetActorHiddenInGame(true);
	if (bCamp)
	{
		for (auto& T : TentCloth) if (T.IsValid()) T->SetActorHiddenInGame(true);
		if (FogC) FogC->SetFogInscatteringColor(FLinearColor(.27f,.31f,.36f));
		const float B[][3] = { { A1T1[0], A1T1[1], 1.2f }, { A1T2[0], A1T2[1], .9f },
			{ -11, 280, 1 }, { 22, 276, 1.1f }, { -24, 280, 0.9f }, { -10, 250, 1 }, { 18, 228, 0.9f },
			{ 30, 258, 1.1f }, { -26, 258, 1.2f }, { -28, 222, 1 }, { 12, 216, .9f }, { -14, 204, 1 },
			{ 46, 230, 1 }, { -36, 244, 1.1f }, { -34, 270, .9f }, { 36, 222, 1 } };
		for (const auto& T : B) A1Burnt(T[0], T[1], T[2], DuskK > 0.5f);
	}
}

FKuruTask AKuruGameMode::A01Open()
{
	A1Setup(0.9f, true); SetNight(0.6f); if (FogC) FogC->SetFogInscatteringColor(FLinearColor(.15f,.18f,.23f)); if (SunLight) { SunBase = 2.2f; SunLight->SetIntensity(SunBase); SunLight->SetLightColor(FLinearColor(0.9f, 0.62f, 0.5f)); }
	AKuruFigure* Ila = Figures[TEXT("ila")]; Ila->SetActorHiddenInGame(false); Ila->Dy = 0.f; Ila->Place(A1Rope[0], A1Rope[1], 0); Ila->SetPose("stand"); Ila->Face(A1Rope[0], A1Rope[1] + 20); Player = Ila;
	AKuruFigure* Dr = CastAs(TEXT("driver"), TEXT("driver"), A1Rope[0] - 1.2f, A1Rope[1] + 2.6f, 0); KuruHeld(Dr, false); Dr->Face(A1Rope[0], A1Rope[1]);
	// the things that were left: a gilt helmet in the lane, five small bows, a red thread of bells at the horse lines
	{ const float X = A1Helm[0], Z = A1Helm[1], Y = Ground(X, Z); const FLinearColor Gilt(0.42f, 0.27f, 0.07f), Dark(0.2f, 0.12f, 0.04f);
	  // a bowl with a rolled brim, a knob, a neck plate and one cheek piece, lying where it was set down
	  Prop(TEXT("Sphere"), FVector(X, Y + 0.115f, Z), FVector(0.215f, 0.215f, 0.2f), Gilt); Prop(TEXT("Cylinder"), FVector(X, Y + 0.06f, Z), FVector(0.222f, 0.222f, 0.11f), Gilt);
	  Hoop(FVector(X, Y + 0.012f, Z), FVector(0, 1, 0), 0.115f, 0.014f, Dark); Hoop(FVector(X, Y + 0.112f, Z), FVector(0, 1, 0), 0.113f, 0.008f, Dark);
	  for (int32 i = 0; i < 18; ++i) { const float A = i * 2 * PI / 18; Prop(TEXT("Sphere"), FVector(X + FMath::Sin(A) * 0.113f, Y + 0.06f, Z + FMath::Cos(A) * 0.113f), FVector(0.018f, 0.018f, 0.018f), Dark); }
	  for (int32 i = 0; i < 6; ++i) { const float A = i * PI / 6; Hoop(FVector(X, Y + 0.115f, Z), FVector(FMath::Cos(A), 0, FMath::Sin(A)), 0.105f, 0.006f, Dark, 180.f); }
	  Prop(TEXT("Cone"), FVector(X, Y + 0.25f, Z), FVector(0.035f, 0.035f, 0.09f), Dark); Prop(TEXT("Sphere"), FVector(X, Y + 0.215f, Z), FVector(0.045f, 0.045f, 0.03f), Dark);
	  Prop(TEXT("Cube"), FVector(X + 0.02f, Y + 0.01f, Z + 0.2f), FVector(0.1f, 0.13f, 0.01f), Gilt, 0.f); Prop(TEXT("Cube"), FVector(X + 0.17f, Y + 0.02f, Z + 0.03f), FVector(0.09f, 0.1f, 0.012f), Gilt, 0.f); }
	{ const float X = A1T2[0] + 2.6f, Z = A1T2[1] + 1.6f, Y = Ground(X, Z); for (int32 i = 0; i < 5; ++i) { AActor* Bw = Hoop(FVector(X + (i - 2) * 0.5f, Y + 0.035f, Z + (i % 2) * 0.1f), FVector(0, 1, 0), 0.4f, 0.022f, FLinearColor(0.3f, 0.17f, 0.07f), 150.f); if (Bw) Bw->AddActorWorldRotation(FRotator(0, 70.f + i * 9.f, 0)); } }
	{ const float X = A1Lines[0], Z = A1Lines[1], Y = Ground(X, Z);
	  PlaceScenery(Scenery(TEXT("BrokenBells")), FVector(X,Y,Z), -18.f);
	  for (float Dx : { -1.6f, 1.6f }) Prop(TEXT("Cylinder"), FVector(X + Dx, Y + 0.65f, Z - 0.9f), FVector(0.1f, 0.1f, 1.3f), FLinearColor(0.1f, 0.065f, 0.035f)); Prop(TEXT("Cube"), FVector(X, Y + 1.1f, Z - 0.9f), FVector(3.2f, 0.07f, 0.07f), FLinearColor(0.1f, 0.065f, 0.035f)); }
	auto To = [&](AKuruFigure* From, AKuruFigure* H, float Fov) { const float Dx = H->Pos.X - From->Pos.X, Dz = H->Pos.Y - From->Pos.Y, L = FMath::Max(0.01f, FMath::Sqrt(Dx * Dx + Dz * Dz)); Shot(FVector(From->Pos.X - Dx / L * 0.9f - Dz / L * 1.7f, From->Eye().Y + 0.18f, From->Pos.Y - Dz / L * 0.9f + Dx / L * 1.7f), H->Eye() - FVector(0, 0.06f, 0), Fov + 4.f); };
	auto Press = [&](const TCHAR* Key) -> FKuruTask { co_await Wait(0.25f); if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(Key)); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT("")); };
	auto Sub = [&](const TCHAR* K) { if (Overlay) Overlay->SetObjective(Story.Text(TEXT("A01.Open.Obj")) + (K ? TEXT("  ·  ") + Story.Text(K) : FString())); };
	// the driver keeps a pace behind the keeper of the roll
	auto Walk = [&](float X, float Z, const TCHAR* Prompt, const TCHAR* K) -> FKuruTask { bCine = false; bControl = true; Sub(K); OnTick = [this, Dr, Ila](float Dt) { const FVector2D D = Ila->Pos - Dr->Pos; const float L = D.Size(); if (L > 2.f) { const float V = FMath::Min(3.4f, 1.4f + L * 0.4f); Dr->Pos += D / L * V * Dt; Dr->Speed = V; Dr->Face(Ila->Pos.X, Ila->Pos.Y); Dr->Apply(); } else Dr->Speed = 0.f; };
		co_await Reach(X, Z, Story.Text(Prompt), 2.f); OnTick = nullptr; bControl = false; Ila->Speed = 0.f; Dr->Speed = 0.f; Dr->Place(X - 1.3f, Z + 0.9f, 0); Dr->Face(Ila->Pos.X, Ila->Pos.Y); };
	auto Entered = [&](bool bOk) -> FKuruTask { if (USoundWave* Bl = KuruSfx(TEXT("Sfx_Bell"))) Sfx(Bl, 0.6f, bOk ? 1.f : 0.67f); if (Overlay) Overlay->SetToast(Story.Text(bOk ? TEXT("A01.Open.Entered") : TEXT("A01.Open.NotEntered"))); ToastUntil = Time + 2.6f; co_await Wait(1.2f); };
	const float Iy = Ground(A1Rope[0], A1Rope[1]); Shot(FVector(A1Rope[0] + 3.2f, Iy + 1.7f, A1Rope[1] - 2.4f), FVector(A1Rope[0] - 0.6f, Iy + 1.3f, A1Rope[1] + 1.6f), 36.f); co_await FadeTo(0.f, 2.f); co_await Say(TEXT("A01.Open.Ila.01"));
	Ila->Face(Dr->Pos.X, Dr->Pos.Y); Dr->Face(Ila->Pos.X, Ila->Pos.Y); To(Ila, Dr, 28.f); co_await Say(TEXT("A01.Open.Driver.01")); co_await Say(TEXT("A01.Open.Driver.02")); To(Dr, Ila, 28.f); co_await Say(TEXT("A01.Open.Ila.02")); CamYaw = 0;
	// the commander's tent: a name, on testimony
	co_await Walk(A1T1[0] - 2.4f, A1T1[1] - 2.6f, TEXT("A01.Open.Hear"), TEXT("A01.Open.Sub.1")); Ila->Face(A1T1[0], A1T1[1]); Dr->Face(A1T1[0], A1T1[1]); Shot(FVector(A1T1[0] - 6, Iy + 1.7f, A1T1[1] - 5.4f), FVector(A1T1[0], Iy + 0.8f, A1T1[1]), 40.f); co_await Wait(1.6f); Dr->HeadOffset = FVector(13,6,0); FrontShot(Dr, 2.6f, -1.6f, 32.f); co_await Say(TEXT("A01.Open.Driver.03")); Dr->HeadOffset = FVector::ZeroVector;
	Ila->Face(Dr->Pos.X, Dr->Pos.Y); Dr->Face(Ila->Pos.X, Ila->Pos.Y); To(Dr, Ila, 28.f); co_await Press(TEXT("A01.Open.Enter")); co_await Entered(true); co_await Say(TEXT("A01.Open.Ila.03"));
	// the helmet in the lane: an object, then testimony
	co_await Walk(A1Helm[0] + 1.0f, A1Helm[1] + 1.2f, TEXT("A01.Open.Look"), TEXT("A01.Open.Sub.2")); Ila->Face(A1Helm[0], A1Helm[1]); { const float Y = Ground(A1Helm[0], A1Helm[1]); Shot(FVector(A1Helm[0] + 0.8f, Y + 0.5f, A1Helm[1] - 0.9f), FVector(A1Helm[0], Y - 0.06f, A1Helm[1]), 26.f); }
	co_await Say(TEXT("A01.Open.Ila.04")); To(Ila, Dr, 28.f); co_await Say(TEXT("A01.Open.Driver.04")); co_await Press(TEXT("A01.Open.Enter")); co_await Entered(true);
	// the boys' tent: objects alone
	co_await Walk(A1T2[0] + 3.4f, A1T2[1] + 3.2f, TEXT("A01.Open.Look"), TEXT("A01.Open.Sub.3")); Ila->Face(A1T2[0] + 2.6f, A1T2[1] + 1.6f); { const float Y = Ground(A1T2[0] + 2.6f, A1T2[1] + 1.6f); Shot(FVector(A1T2[0] + 2.85f, Y + 1.75f, A1T2[1] + .48f), FVector(A1T2[0] + 2.6f, Y + 0.0f, A1T2[1] + 1.6f), 44.f); }
	co_await Wait(1.6f); co_await Say(TEXT("A01.Open.Ila.05")); To(Ila, Dr, 28.f); co_await Say(TEXT("A01.Open.Driver.05")); To(Dr, Ila, 28.f);
	co_await Press(TEXT("A01.Open.Enter"));
	for (int32 i = 0; i < 5; ++i) { if (USoundWave* Bl = KuruSfx(TEXT("Sfx_Bell"))) Sfx(Bl, 0.5f, 1.f - i * 0.035f); co_await Wait(0.5f); } co_await Say(TEXT("A01.Open.Ila.06"));
	// the horse lines: an object and no witness
	co_await Walk(A1Lines[0] + 1.2f, A1Lines[1] + 1.4f, TEXT("A01.Open.Look"), TEXT("A01.Open.Sub.4")); Ila->Face(A1Lines[0], A1Lines[1]); { const float Y = Ground(A1Lines[0], A1Lines[1]); Shot(FVector(A1Lines[0] - .45f, Y + .84f, A1Lines[1] + .78f), FVector(A1Lines[0], Y - .035f, A1Lines[1]), 26.f); }
	co_await Say(TEXT("A01.Open.Ila.07")); Ila->Face(Dr->Pos.X, Dr->Pos.Y); Dr->Face(Ila->Pos.X, Ila->Pos.Y); To(Ila, Dr, 28.f); co_await Say(TEXT("A01.Open.Driver.06")); To(Dr, Ila, 24.f); co_await Entered(false); co_await Say(TEXT("A01.Open.Ila.08"));
	co_await FadeTo(1.f, 1.6f); bCine = false;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

// morning: the one line with no witness
FKuruTask AKuruGameMode::A01Turn()
{
	A1Setup(0.15f, true); AKuruFigure* Ila = Figures[TEXT("ila")]; Ila->SetActorHiddenInGame(false); Ila->Dy = 0.f; Ila->Place(A1Rope[0] - 3.6f, A1Rope[1] - 4.8f, 0); Ila->SetPose("stand"); Ila->Face(A1Rope[0], 180); Player = Ila; const float Iy = Ground(Ila->Pos.X, Ila->Pos.Y);
	// the women, far out on the field, walking among the fallen
	for (int32 i = 0; i < 9; ++i) { const float X = -34 + i * 8 + (i % 3) * 2, Z = 236 - (i % 4) * 7; AKuruFigure* W = CastAs(TEXT("manika"), FString::Printf(TEXT("aw%d"), i), X, Z, 0); KuruHeld(W, false); W->Face(X + 3, Z - 20); }
	auto To = [&](AKuruFigure* From, AKuruFigure* H, float Fov) { const float Dx = H->Pos.X - From->Pos.X, Dz = H->Pos.Y - From->Pos.Y, L = FMath::Max(0.01f, FMath::Sqrt(Dx * Dx + Dz * Dz)); Shot(FVector(From->Pos.X - Dx / L * 0.9f - Dz / L * 1.7f, From->Eye().Y + 0.18f, From->Pos.Y - Dz / L * 0.9f + Dx / L * 1.7f), H->Eye() - FVector(0, 0.06f, 0), Fov + 4.f); };
	Shot(FVector(A1Rope[0] + 2.4f, Iy + 1.8f, A1Rope[1] + 1.4f), FVector(A1Rope[0] - 6, Iy + 1.2f, A1Rope[1] - 30), 40.f); co_await FadeTo(0.f, 1.8f); if (Overlay) Overlay->SetObjective(Story.Text(TEXT("A01.Turn.Obj"))); co_await Say(TEXT("A01.Turn.Ila.01"));
	AKuruFigure* Ar = Figures[TEXT("arjuna")]; Ar->Place(A1Rope[0] - 9, A1Rope[1] - 12, 0); Ar->Face(Ila->Pos.X, Ila->Pos.Y);
	{ const FVector2D Goal(Ila->Pos.X - 1.2f, Ila->Pos.Y - 1.9f); co_await Until([&] { const FVector2D D = Goal - Ar->Pos; const float L = D.Size(); if (L < 0.15f) return true; Ar->Pos += D / L * FMath::Min(L, 1.5f * GetWorld()->GetDeltaSeconds()); Ar->Speed = 1.5f; Ar->Face(Goal.X, Goal.Y); Ar->Apply(); return false; }); Ar->Speed = 0.f; }
	Ar->Face(Ila->Pos.X, Ila->Pos.Y); Ila->Face(Ar->Pos.X, Ar->Pos.Y);
	To(Ila, Ar, 28.f); co_await Say(TEXT("A01.Turn.Arjuna.01")); To(Ar, Ila, 28.f); co_await Say(TEXT("A01.Turn.Ila.02")); To(Ila, Ar, 28.f); co_await Say(TEXT("A01.Turn.Arjuna.02")); co_await Say(TEXT("A01.Turn.Arjuna.03"));
	const bool bCan = Story.Available().Contains(TEXT("closed_on_testimony")); To(Ar, Ila, 24.f); co_await Say(bCan ? TEXT("A01.Turn.Ila.Kept") : TEXT("A01.Turn.Ila.NotKept"));
	FString Picked = TEXT("left_open");
	if (bCan) { co_await Choose(Story.Text(TEXT("A01.Turn.Choice")), { TEXT("A01.Turn.Choice.Close"), TEXT("A01.Turn.Choice.Open") }); if (ChoiceIndex == 0) Picked = TEXT("closed_on_testimony"); }
	if (Picked == TEXT("closed_on_testimony")) { if (USoundWave* Bl = KuruSfx(TEXT("Sfx_Bell"))) Sfx(Bl, 0.6f); co_await Say(TEXT("A01.Turn.Closed.Ila.01")); To(Ila, Ar, 28.f); co_await Wait(0.8f); To(Ar, Ila, 24.f); co_await Say(TEXT("A01.Turn.Closed.Ila.02")); }
	else { if (bCan) co_await Say(TEXT("A01.Turn.Open.Ila.01")); Shot(FVector(A1Rope[0] - 3, Iy + 1.5f, A1Rope[1] + 2.6f), FVector(A1Rope[0] + 2, Iy + 1.3f, A1Rope[1]), 34.f); co_await Say(TEXT("A01.Turn.Open.Ila.02")); }
	To(Ila, Ar, 28.f); co_await Say(TEXT("A01.Turn.Arjuna.04")); co_await FadeTo(1.f, 1.4f); bCine = false;
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

// noon, at the water: four names poured for, then a fifth
FKuruTask AKuruGameMode::A01Close()
{
	A1Setup(0.f, false); D18Lake(); const bool bClosed = Story.Value(TEXT("A01.OpenEntry")) == TEXT("closed_on_testimony");
	const float Ex = D18Shore[0] + 0.4f, Ez = D18Shore[1], Gy = Ground(Ex, Ez), Wx = D18Shore[0] - 30, Wz = D18Shore[1];
	AKuruFigure* A = Figures[TEXT("arjuna")]; A->Place(D18Shore[0] + 15, D18Shore[1] + 3, 0); A->Face(Ex, Ez); Player = A;
	auto At = [&](const TCHAR* Role, const FString& Id, float Dx, float Dz) { AKuruFigure* H = CastAs(Role, Id, Ex + Dx, Ez + Dz, 0); KuruHeld(H, false); H->Face(Wx, Wz); return H; };
	AKuruFigure* Y = At(TEXT("yudhishthira"), TEXT("yudhishthira"), 0.3f, -2.2f); At(TEXT("bhima"), TEXT("bhima"), 0.9f, -4.4f); At(TEXT("nakula"), TEXT("nakula"), 0.8f, 2.4f); At(TEXT("sahadeva"), TEXT("sahadeva"), 1.3f, 4.4f);
	AKuruFigure* Kr = Figures[TEXT("krishna")]; Kr->Place(Ex + 3.2f, Ez + 1.4f, 0); Kr->Face(Wx, Wz); AKuruFigure* Ku = At(TEXT("kunti"), TEXT("kunti"), 3.4f, -1.4f);
	AKuruFigure* Ila = Figures[TEXT("ila")]; Ila->SetActorHiddenInGame(false); Ila->Dy = 0.f; Ila->SetPose("stand"); Ila->Place(Ex + 6.2f, Ez + 3.6f, 0); Ila->Face(Wx, Wz);
	const FVector2D Pairs[] = {{6,-8.3},{7.2,-8.9},{4.6,-14.3},{4.1,-15.6}};
	for (int32 i=0; i<4; ++i)
	{
		auto* Mourner = At(TEXT("manika"), FString::Printf(TEXT("aw%d"), i), Pairs[i].X, Pairs[i].Y);
		Mourner->HeadOffset = FVector(6+i*4, i%2 ? -12 : 6, i-2);
		Mourner->SetPose(i==1 ? "work" : "stand");
		if (i%2) Mourner->Face(Ex+Pairs[i-1].X,Ez+Pairs[i-1].Y);
	}
	auto To = [&](AKuruFigure* From, AKuruFigure* H, float Fov) { const float Dx = H->Pos.X - From->Pos.X, Dz = H->Pos.Y - From->Pos.Y, L = FMath::Max(0.01f, FMath::Sqrt(Dx * Dx + Dz * Dz)); Shot(FVector(From->Pos.X - Dx / L * 0.9f - Dz / L * 1.7f, From->Eye().Y + 0.18f, From->Pos.Y - Dz / L * 0.9f + Dx / L * 1.7f), H->Eye() - FVector(0, 0.06f, 0), Fov + 4.f); };
	// from the water side, looking back at a face
	auto Front = [&](AKuruFigure* H, float Fov) { const FVector E = H->Eye(); const float Yw = H->YawRad + 0.45f; Shot(FVector(H->Pos.X + FMath::Sin(Yw) * 2.5f, E.Y + 0.05f, H->Pos.Y + FMath::Cos(Yw) * 2.5f), E - FVector(0, 0.04f, 0), Fov); }; auto Row = [&] { Shot(FVector(Ex - 3.4f, Gy + 1.5f, Ez + 3.4f), FVector(Ex + 0.9f, Gy + 1.15f, Ez - 1.6f), 40.f); };
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("A01.Close.Obj"))); CamYaw = PI / 2; bCine = false; bControl = true; co_await FadeTo(0.f, 1.8f); co_await Reach(Ex, Ez, TEXT(""), 1.6f); bControl = false; A->Speed = 0.f; A->Face(Wx, Wz);
	auto Pour = [&](const TCHAR* Key) -> FKuruTask { Row(); co_await Wait(0.3f); if (Overlay) Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(Key)); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT("")); A->SetPose("work");
		const float By = Ground(A->Pos.X - 0.45f, A->Pos.Y), H = Gy + 0.95f - By; Prop(TEXT("Cylinder"), FVector(A->Pos.X - 0.45f, By + H / 2, A->Pos.Y), FVector(0.03f, 0.03f, H), FLinearColor(0.7f, 0.85f, 0.95f)); TWeakObjectPtr<AActor> S = DayProps.Last();
		if (USoundWave* Bl = KuruSfx(TEXT("Sfx_Bell"))) Sfx(Bl, 0.18f, 0.5f); co_await Wait(1.3f); if (S.IsValid()) S->Destroy(); A->SetPose("stand"); };
	Row(); co_await Wait(1.2f); Front(Y, 28.f); co_await Say(TEXT("A01.Close.Yudh.01")); Front(A, 28.f); { FKuruTask L = Say(TEXT("A01.Close.Arjuna.01")); L.Start(); co_await Wait(1.5f); co_await Until([&] { return L.Done(); }); } for (int32 i = 0; i < 4; ++i) co_await Pour(TEXT("A01.Close.Pour"));
	Ku->Face(A->Pos.X, A->Pos.Y); Front(Ku, 26.f); co_await Say(TEXT("A01.Close.Kunti.01")); Y->Face(Ku->Pos.X, Ku->Pos.Y); Front(Y, 28.f); co_await Say(TEXT("A01.Close.Yudh.02")); A->Face(Ku->Pos.X, Ku->Pos.Y); Front(Ku, 22.f); co_await Say(TEXT("A01.Close.Kunti.02"));
	Row(); co_await Wait(2.4f); Front(A, 24.f); co_await Say(TEXT("A01.Close.Arjuna.02")); Front(Y, 24.f); co_await Say(TEXT("A01.Close.Yudh.03")); Front(Ku, 24.f); co_await Say(TEXT("A01.Close.Kunti.03"));
	Kr->Face(A->Pos.X, A->Pos.Y); A->Face(Kr->Pos.X, Kr->Pos.Y); Front(Kr, 26.f); co_await Say(TEXT("A01.Close.Krishna.01")); A->Face(Wx, Wz); co_await Pour(TEXT("A01.Close.PourKarna")); Front(A, 22.f); co_await Say(TEXT("A01.Close.Arjuna.03"));
	A->Face(Ila->Pos.X, Ila->Pos.Y); Ila->Face(A->Pos.X, A->Pos.Y); To(A, Ila, 28.f); co_await Say(bClosed ? TEXT("A01.Close.Ila.Closed") : TEXT("A01.Close.Ila.Open")); To(Ila, A, 28.f); co_await Say(TEXT("A01.Close.Arjuna.04")); To(A, Ila, 24.f); co_await Say(TEXT("A01.Close.Ila.Last"));
	Shot(FVector(Ex + 9, Gy + 3.2f, Ez + 9), FVector(Ex - 6, D18Level, Ez - 2), 44.f); co_await Wait(3.2f); co_await FadeTo(1.f, 2.2f); bCine = false;
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}


// ---- Aftermath 2: "The Question". The blind king's hall, emptied. Sanjaya walks its length past a hundred seats made to
// one measure. The king asks whether there was a day he could have stopped it. The question is held in real time. ----
static const float A2X = 210, A2Z = 20, A2Len = 46, A2Hw = 6.5f, A2King[2] = { 210, 20 + 46 - 4 };
static FVector A2SeatAt(int32 i, float Gy)
{
	return FVector(A2X - 4.55f + (i % 2) * .92f, Gy + .398f + (1 - i % 2) * .22f, A2Z + .6f + (i / 2) * .84f);
}

// the hall is built level on its own floor, so nobody floats or sinks on it; returns the floor height
float AKuruGameMode::A2Hall()
{
	ResetStage(); ClearDayProps(); Dusk(1.f); SetNight(1.f); if (SunLight) { SunBase = 0.02f; SunLight->SetIntensity(SunBase); } if (SkyFill) { SkyBase = 0.03f; SkyFill->SetIntensity(SkyBase); }
	if (Ranks.IsValid()) Ranks->SetActorHiddenInGame(true); PlaceCar(160, 150, PI); bRiding = false; bMace = false; bControl = false; CamDist = 4.4f;
	for (const TCHAR* Id : { TEXT("arjuna"), TEXT("krishna") }) { AKuruFigure* H = Figures[Id]; H->Dy = 0.f; H->SetPose("stand"); KuruHeld(H, false); H->Place(150, 150, 0); }
	for (const auto& KV : Figures) if (KV.Key.StartsWith(TEXT("camp")) || KV.Key.StartsWith(TEXT("walker")) || KV.Key == TEXT("ila")) KV.Value->SetActorHiddenInGame(true);
	float Top = -1e9f; for (float Z = A2Z - 4; Z <= A2Z + A2Len + 4; Z += 2) for (float X = A2X - A2Hw - 1; X <= A2X + A2Hw + 1; X += 2) Top = FMath::Max(Top, Ground(X, Z)); const float Gy = Top + 0.1f, Zc = A2Z + A2Len / 2;
	auto& PP = Camera->GetCameraComponent()->PostProcessSettings;
	PP.AutoExposureMinBrightness = PP.AutoExposureMaxBrightness = ExteriorExposure - 1.94f;
	PP.bOverride_ColorGammaShadows = PP.bOverride_ColorGainHighlights = false;
	const FLinearColor Stone(.093f, .077f, .065f), Dark(.025f, .018f, .014f);
	for (float Side : {-1.f, 1.f})
	{
		Prop(TEXT("Cube"), FVector(A2X + Side * (A2Hw + .4f), Gy + 3, Zc), FVector(.8f, A2Len + 8, 8), Stone);
		Prop(TEXT("Cube"), FVector(A2X, Gy + 3, Zc + Side * (A2Len / 2 + 3.6f)), FVector(15, .8f, 8), Stone);
	}
	Prop(TEXT("Cube"), FVector(A2X, Gy + 6.52f, Zc), FVector(15, A2Len + 8, .5f), Dark);
	auto* Floor = Scenery(TEXT("Paving"));
	auto* Columns = Scenery(TEXT("LotusColumn"));
	auto* Lamps = Scenery(TEXT("LampStand"));
	auto* Flames = Scenery(TEXT("Wick"));
	auto Lamp = [&](FVector At, float Lm, bool bKey = false)
	{
		PlaceScenery(Flames, At);
		AActor* Source = DNLight(At + FVector(0,.15f,0), Lm, FLinearColor(1.f,.54f,.23f), bKey ? 810.f : 640.f);
		auto* Light = CastChecked<UPointLightComponent>(Source->GetRootComponent());
		Light->SetSourceRadius(bKey ? 22.f : 9.f);
		Light->SetCastShadows(bKey);
	};
	for (int32 i = 0; i < 9; ++i) PlaceScenery(Floor, FVector(A2X, Gy, Zc + (i-4)*6));
	for (int32 i = 0; i < 8; ++i)
	{
		const float Z = A2Z + 2 + i * 6;
		for (float Side : {-1.f, 1.f})
			PlaceScenery(Columns, FVector(A2X + Side * 5.8f, Gy, Z));
		const FVector Stand(A2X + (i%2 ? -5.25f : 4.62f), Gy, Z + 1.2f);
		PlaceScenery(Lamps, Stand);
		Lamp(Stand + FVector(0,1.35f,0), 2750.f);
	}
	for (int32 i = 0; i < 4; ++i)
	{
		auto* Source = GetWorld()->SpawnActor<AActor>();
		auto* Light = NewObject<URectLightComponent>(Source);
		Source->SetRootComponent(Light);
		Light->SetMobility(EComponentMobility::Movable);
		Light->RegisterComponent();
		Source->SetActorLocationAndRotation(ToUE(A2X + 3.9f, Gy + 4.8f, A2Z + 4 + i * 12), FRotator(-30, 180, 0));
		Light->SetSourceWidth(520.f);
		Light->SetSourceHeight(145.f);
		Light->SetAttenuationRadius(1500.f);
		Light->SetLightColor(FLinearColor(.43f,.6f,1.f));
		Light->SetIntensity(10500.f);
		Light->SetCastShadows(false);
		DayProps.Add(Source);
	}
	Prop(TEXT("Cube"), FVector(A2X - 4.55f, Gy + .11f, A2Z + 21.18f), FVector(.87f, 42, .22f), Stone);
	auto* Seats = Scenery(TEXT("EmptySeat"));
	for (int32 i = 0; i < 100; ++i) PlaceScenery(Seats, A2SeatAt(i,Gy), 90.f);
	const FVector Cup = A2SeatAt(97,Gy) + FVector(.06f,.048f,0);
	PlaceScenery(Scenery(TEXT("OilCup")), Cup);
	Lamp(Cup + FVector(0,.045f,0), 380.f);
	PlaceScenery(Scenery(TEXT("BurntFold")), A2SeatAt(60,Gy) + FVector(.03f,.05f,0), 84.f, FVector(.25f,.26f,.19f));
	const FVector Dais(A2X, Gy, A2King[1]);
	Prop(TEXT("Cube"), Dais + FVector(0,.15f,.4f), FVector(4.2f,3.4f,.3f), Stone);
	Prop(TEXT("Cube"), Dais + FVector(0,.07f,-1.48f), FVector(4.5f,.36f,.14f), Stone);
	PlaceScenery(Scenery(TEXT("RoyalSeat")), Dais + FVector(0,.3f,0));
	const FVector ThroneLamp = Dais + FVector(1.35f,.3f,-.68f);
	PlaceScenery(Lamps, ThroneLamp);
	Lamp(ThroneLamp + FVector(0,1.35f,0), 3800.f, true);
	return Gy;
}

FKuruTask AKuruGameMode::A02Open()
{
	const float Gy = A2Hall(); AKuruFigure* K = CastAs(TEXT("dhritarashtra"), TEXT("dhritarashtra"), A2King[0], A2King[1] + 0.25f, 0); KuruHeld(K, false); K->Face(A2X, A2Z); K->SetPose("sit"); K->HeadOffset = FVector(6,-9,5); K->Dy = Gy + 0.42f - Ground(K->Pos.X, K->Pos.Y); K->Apply();
	AKuruFigure* S = CastAs(TEXT("sanjaya"), TEXT("sanjaya"), A2X, A2Z + 1.5f, 0); KuruHeld(S, false); S->Face(A2King[0], A2King[1]); S->Dy = Gy - Ground(S->Pos.X, S->Pos.Y); S->Apply(); Player = S; MoveDy = Gy;
	K->RefreshPose(); S->RefreshPose();
	auto OnK = [&](float Fov) { Shot(FVector(A2King[0] - 1.1f, K->Eye().Y - 0.2f, A2King[1] - 2.6f), K->Eye() - FVector(0, 0.17f, 0), Fov); }; auto OnS = [&](float Fov) { Shot(FVector(A2King[0] + 0.9f, S->Eye().Y + 0.1f, A2King[1] - 0.6f), S->Eye(), Fov); };
	Shot(FVector(A2X + 1.6f, Gy + 2.0f, A2Z - 1.2f), FVector(A2X - 1.5f, Gy + 1.5f, A2Z + 22), 46.f); co_await FadeTo(0.f, 2.4f); co_await Wait(2.2f);
	bCine = false; bControl = true; CamYaw = 0; if (Overlay) Overlay->SetObjective(Story.Text(TEXT("A02.Open.Obj"))); co_await Reach(A2X, A2Z + A2Len * 0.45f, TEXT(""), 5.f); FKuruTask L = Say(TEXT("A02.Open.King.01")); L.Start();
	co_await Reach(A2King[0], A2King[1] - 3.2f, TEXT(""), 1.8f); bControl = false; S->Speed = 0.f; S->Face(A2King[0], A2King[1]); co_await Until([&] { return L.Done(); }); OnS(28.f); co_await Say(TEXT("A02.Open.Sanjaya.01"));
	OnK(26.f); co_await Say(TEXT("A02.Open.King.02")); { const FVector Ds = A2SeatAt(97, Gy); Shot(FVector(Ds.X + 3.4f, Ds.Y + 1.2f, Ds.Z - 7), FVector(Ds.X, Ds.Y + 0.2f, Ds.Z - 1), 34.f); S->Face(Ds.X, Ds.Z); } co_await Say(TEXT("A02.Open.Sanjaya.02")); S->Face(A2King[0], A2King[1]);
	OnK(26.f); co_await Say(TEXT("A02.Open.King.03")); OnS(28.f); co_await Say(TEXT("A02.Open.Sanjaya.03")); OnK(22.f); co_await Say(TEXT("A02.Open.King.04")); bCine = false;
	const int32 R = Story.Complete(TEXT("arrived"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete arrived -> result %d, next beat %s"), R, *Story.Beat());
}

FKuruTask AKuruGameMode::A02Turn()
{
	const float Gy = A2Hall(); AKuruFigure* K = CastAs(TEXT("dhritarashtra"), TEXT("dhritarashtra"), A2King[0], A2King[1] + 0.25f, 0); KuruHeld(K, false); K->Face(A2X, A2Z); K->SetPose("sit"); K->HeadOffset = FVector(6,-9,5); K->Dy = Gy + 0.42f - Ground(K->Pos.X, K->Pos.Y); K->Apply();
	AKuruFigure* S = CastAs(TEXT("sanjaya"), TEXT("sanjaya"), A2King[0], A2King[1] - 3.2f, 0); KuruHeld(S, false); S->Face(A2King[0], A2King[1]); S->Dy = Gy - Ground(S->Pos.X, S->Pos.Y); S->Apply(); Player = S; MoveDy = Gy;
	K->RefreshPose(); S->RefreshPose();
	if (Overlay) Overlay->SetObjective(TEXT(""));
	auto OnK = [&](float Fov) { Shot(FVector(A2King[0] - 1.1f, K->Eye().Y - 0.2f, A2King[1] - 2.6f), K->Eye() - FVector(0, 0.17f, 0), Fov); }; auto OnS = [&](float Fov) { Shot(FVector(A2King[0] + 0.9f, S->Eye().Y + 0.1f, A2King[1] - 0.6f), S->Eye(), Fov); };
	auto Down = [&] { Shot(FVector(A2X + 2.2f, Gy + 2.3f, A2King[1] - 9.5f), FVector(A2X - 0.8f, Gy + 1.2f, A2King[1]), 40.f); };
	Down(); co_await FadeTo(0.f, 1.2f); OnK(26.f); co_await Say(TEXT("A02.Turn.King.01")); OnK(20.f); co_await Say(TEXT("A02.Turn.King.02"));
	// the held silence: the clock runs and the prompt stays up the whole time; answering and waiting are both recorded
	if (Overlay) { Overlay->SetObjective(Story.Text(TEXT("A02.Turn.Obj"))); Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("A02.Turn.Answer"))); } S->HeadOffset = FVector(16, -4, 1); OnS(24.f);
	int32 Want = 0; FParse::Value(FCommandLine::Get(), TEXT("KuruPick="), Want); const TCHAR* Cues[3] = { TEXT("A02.Turn.King.Wait.01"), TEXT("A02.Turn.King.Wait.02"), TEXT("A02.Turn.King.Wait.03") }; const float When[3] = { 7, 15, 24 };
	FString Picked; const float T0 = Time;
	for (int32 Said = 0; Picked.IsEmpty();)
	{
		bool bHit = false; const float Next = Said < 3 ? When[Said] : 1e9f;
		co_await Until([&] { bHit = bInteract && Time - T0 > 0.6f && !(bAuto && Want != 0) && !(bAuto && Time - T0 < 3.f); return bHit || Time - T0 > Next; });
		if (bHit) { Picked = TEXT("answered"); break; }
		OnK(22.f - Said); FKuruTask L = Say(Cues[Said]); L.Start(); ++Said; co_await Until([&] { bHit = bInteract && !(bAuto && Want != 0) && !bAuto; return bHit || L.Done(); });
		if (Said >= 3) { co_await Until([&] { return L.Done(); }); if (!bHit) Picked = TEXT("waited"); else Picked = TEXT("answered"); } else if (bHit) { co_await Until([&] { return L.Done(); }); Picked = TEXT("answered"); } else OnS(24.f - Said * 2);
	}
	if (Overlay) Overlay->SetPrompt(TEXT(""));
	S->HeadOffset = FVector::ZeroVector;
	if (Picked == TEXT("answered")) { OnS(24.f); co_await Say(TEXT("A02.Turn.Sanjaya.Answer.01")); co_await Say(TEXT("A02.Turn.Sanjaya.Answer.02")); OnK(22.f); co_await Say(TEXT("A02.Turn.King.Answer.01")); }
	else { if (Overlay) Overlay->SetToast(Story.Text(TEXT("A02.Turn.Silence"))); ToastUntil = Time + 3.f; Down(); co_await Wait(3.f); }
	bCine = false;
	const int32 R = Story.Complete(Picked);
	UE_LOG(LogKuru, Display, TEXT("KURU complete %s -> result %d, next beat %s"), *Picked, R, *Story.Beat());
}

FKuruTask AKuruGameMode::A02Close()
{
	const float Gy = A2Hall(); const bool bAnswered = Story.Value(TEXT("A02.Answer")) == TEXT("answered");
	AKuruFigure* K = CastAs(TEXT("dhritarashtra"), TEXT("dhritarashtra"), A2King[0], A2King[1] + 0.25f, 0); KuruHeld(K, false); K->Face(A2X, A2Z); K->SetPose("sit"); K->HeadOffset = FVector(6,-9,5); K->Dy = Gy + 0.42f - Ground(K->Pos.X, K->Pos.Y); K->Apply();
	AKuruFigure* S = CastAs(TEXT("sanjaya"), TEXT("sanjaya"), A2King[0], A2King[1] - 3.2f, 0); KuruHeld(S, false); S->Face(A2King[0], A2King[1]); S->Dy = Gy - Ground(S->Pos.X, S->Pos.Y); S->Apply(); Player = S; MoveDy = Gy;
	K->RefreshPose(); S->RefreshPose();
	if (Overlay) Overlay->SetObjective(TEXT(""));
	auto OnK = [&](float Fov) { Shot(FVector(A2King[0] - 1.1f, K->Eye().Y - 0.2f, A2King[1] - 2.6f), K->Eye() - FVector(0, 0.17f, 0), Fov); }; auto OnS = [&](float Fov) { Shot(FVector(A2King[0] + 0.9f, S->Eye().Y + 0.1f, A2King[1] - 0.6f), S->Eye(), Fov); };
	auto Down = [&] { Shot(FVector(A2X + 2.2f, Gy + 2.3f, A2King[1] - 9.5f), FVector(A2X - 0.8f, Gy + 1.2f, A2King[1]), 40.f); };
	OnK(22.f); co_await FadeTo(0.f, 1.f); co_await Say(bAnswered ? TEXT("A02.Close.King.Answered") : TEXT("A02.Close.King.Waited")); OnS(28.f); co_await Say(TEXT("A02.Close.Sanjaya.01")); OnK(26.f); co_await Say(TEXT("A02.Close.King.01"));
	Down(); if (Overlay) { Overlay->SetObjective(Story.Text(TEXT("A02.Close.Obj"))); Overlay->SetPrompt(FString(TEXT("E · ")) + Story.Text(TEXT("A02.Close.Lead"))); } co_await Wait(0.25f); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT("")); co_await FadeTo(1.f, 0.6f);
	// he stands, and they go down the hall along the seats; Sanjaya carries the lamp
	const float Sx = A2SeatAt(99, Gy).X + 1.5f, Kz0 = A2King[1] - 5; K->HeadOffset = FVector::ZeroVector; K->SetPose("stand"); K->Place(Sx, Kz0, 0); K->Face(Sx, A2Z); K->Dy = Gy - Ground(Sx, Kz0); K->Apply(); S->Place(Sx + 0.9f, Kz0 - 0.4f, 0); S->Face(Sx, A2Z); S->Dy = Gy - Ground(S->Pos.X, S->Pos.Y); S->Apply();
	S->SetPose("lamp");
	S->RefreshPose(); K->RefreshPose();
	AActor* Carry = DNLight(FVector(S->Pos.X, Gy + 1.2f, S->Pos.Y), 55.f, FLinearColor(1.f, 0.6f, 0.26f), 350.f);
	CastChecked<UPointLightComponent>(Carry->GetRootComponent())->SetSourceRadius(7.f);
	// Follow the final animated palm, not the previous tick's world position.
	auto* Palm = NewObject<USceneComponent>(S);
	Palm->SetupAttachment(S->Body, TEXT("hand_l"));
	Palm->SetAbsolute(false, true, true);
	Palm->RegisterComponent();
	Carry->AttachToComponent(Palm, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Carry->SetActorRelativeLocation(FVector(0,-7,17));
	for (const TCHAR* Piece : {TEXT("OilCup"),TEXT("Wick")})
	{
		// Unlike the rows of stationary lamps, these pieces move with a skeletal socket.
		const FString Path = FString::Printf(TEXT("/Game/Kuru/Hall/%s.%s"), Piece, Piece);
		auto* Asset = LoadObject<UStaticMesh>(nullptr, *Path);
		if (!Asset) { UE_LOG(LogKuru, Error, TEXT("Missing lamp %s"), *Path); continue; }
		auto* Mesh = NewObject<UStaticMeshComponent>(Carry);
		Mesh->SetupAttachment(Carry->GetRootComponent());
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetStaticMesh(Asset);
		Mesh->SetRelativeLocation(FVector(0,0,FCString::Strcmp(Piece,TEXT("Wick")) == 0 ? -10 : -15));
		Mesh->RegisterComponent();
	}
	OnTick = [K, S, Gy](float Dt)
	{
		const float Gap = K->Pos.Y - S->Pos.Y - .5f;
		K->Speed = Gap > .1f ? FMath::Clamp(.8f + Gap, .8f, 1.75f) : 0.f;
		K->Pos.Y -= FMath::Min(K->Speed * Dt, FMath::Max(0.f,Gap));
		K->Dy = Gy - Ground(K->Pos.X, K->Pos.Y);
		K->Apply();
	};
	MoveScale = .35f;
	bCine = false; bControl = true; CamYaw = PI; co_await FadeTo(0.f, 0.8f); const float Mid = A2Z + A2Len * 0.5f; co_await Reach(Sx + 0.9f, Mid + 5, TEXT(""), 2.2f); bControl = false; S->Speed = 0.f;
	MoveScale = 1.f;
	co_await Until([K,S] { return K->Pos.Y - S->Pos.Y < .8f; });
	Shot(FVector(Sx + .65f, Gy + 1.48f, K->Pos.Y - 4.f), FVector(Sx + .45f, Gy + 1.29f, K->Pos.Y), 31.f); co_await Say(TEXT("A02.Close.Sanjaya.02")); co_await Say(TEXT("A02.Close.King.02"));
	Shot(FVector(A2X + 2.4f, Gy + 1.9f, K->Pos.Y - 10), FVector(Sx + 0.4f, Gy + 1.0f, K->Pos.Y), 38.f);
	OnTick = [K, S, Gy](float Dt) { for (AKuruFigure* H : { K, S }) if (H->Pos.Y > A2Z + 6) { H->Pos.Y -= 0.55f * Dt; H->Speed = 0.55f; H->Dy = Gy - Ground(H->Pos.X, H->Pos.Y); H->Apply(); } };
	co_await Wait(6.5f); co_await FadeTo(1.f, 3.f); OnTick = nullptr; bCine = false; MoveDy = -1e9f;
	const int32 R = Story.Complete(TEXT("ended"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete ended -> result %d, next beat %s, finished %d"), R, *Story.Beat(), Story.Finished());
}
