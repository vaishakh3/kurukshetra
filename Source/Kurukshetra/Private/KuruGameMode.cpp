#include "KuruGameMode.h"
#include "KuruOverlay.h"
#include "kuru/Exchange.h"
#include "KuruPoses.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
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
			C->SetStaticMesh(St); C->SetupAttachment(RootComponent); C->RegisterComponent();
			C->SetRelativeRotation(FRotator(0, MeshYaw, 0));
			Loose.Add(C); ++NumMeshes;
		}
	}
	if (Body)
	{
		// eyes, lashes and teeth are exported unskinned; carry them on the head
		for (UStaticMeshComponent* C : Loose) C->AttachToComponent(Body, FAttachmentTransformRules::KeepWorldTransform, TEXT("head"));
		Sway = FMath::FRand() * 10.f;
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
	Body->RefreshBoneTransforms();
	Body->MarkRenderDynamicDataDirty();
}

void AKuruFigure::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bHorse) { HorseTick(Dt); return; }
	if (WalkTo)
	{
		FVector2D D = *WalkTo - Pos;
		if (D.Size() < 0.25f) { WalkTo.Reset(); Speed = 0.f; }
		else { D.Normalize(); Pos += D * WalkSpeed * Dt; Speed = WalkSpeed; YawRad += FMath::FindDeltaAngleRadians(YawRad, FMath::Atan2(D.X, D.Y)) * FMath::Min(1.f, Dt * 8.f); Apply(); }
	}
	Sway += Dt; Stride += Dt * Speed * 2.6f;
	const float ARM = 38.f, Br = FMath::Sin(Sway * 1.3f), Sw = FMath::Sin(Sway * 0.31f);
	const TMap<FName, TMap<FName, FVector>>& T = KuruPoses();
	TMap<FName, FVector> P = T[FName("stand")];
	if (const TMap<FName, FVector>* Over = T.Find(PoseName)) for (const auto& KV : *Over) P.Add(KV.Key, KV.Value);
	// breath and a slow weight shift over whatever pose is held
	P.FindOrAdd("spine_02") += FVector(Br * 1.4f, Sw * 1.5f, 0); P.FindOrAdd("spine_03") += FVector(Br * 1.2f, 0, 0);
	if (PoseName == FName("stand")) P.FindOrAdd("pelvis") += FVector(0, 0, Sw * 2.2f);
	if (Speed > 0.2f)
	{
		const float Sn = FMath::Sin(Stride), Cs = FMath::Cos(Stride), Amp = 24.f + 8.f * FMath::Min(Speed / 4.6f, 1.f);
		P = { { "upperarm_l", FVector(Sn * Amp * 0.62f, 0, -ARM) }, { "upperarm_r", FVector(-Sn * Amp * 0.62f, 0, ARM) }, { "lowerarm_l", FVector(-14 - FMath::Max(0.f, -Sn) * 24, 0, 0) }, { "lowerarm_r", FVector(-14 - FMath::Max(0.f, Sn) * 24, 0, 0) },
			{ "thigh_l", FVector(-Sn * Amp, 0, 0) }, { "thigh_r", FVector(Sn * Amp, 0, 0) }, { "calf_l", FVector(FMath::Max(0.f, Cs) * Amp * 1.5f + 4, 0, 0) }, { "calf_r", FVector(FMath::Max(0.f, -Cs) * Amp * 1.5f + 4, 0, 0) },
			{ "spine_01", FVector(4, Sn * 4, 0) }, { "spine_03", FVector(2, -Sn * 5, 0) } };
	}
	// ease every bone toward the wanted pose so changes of stance are movements, not cuts
	const float K = Speed > 0.2f ? 1.f : FMath::Min(1.f, Dt * 7.f);
	for (auto& KV : Cur) if (!P.Contains(KV.Key)) P.Add(KV.Key, FVector::ZeroVector);
	for (const auto& KV : P) { FVector& C = Cur.FindOrAdd(KV.Key); C = FMath::Lerp(C, KV.Value, Cur.Num() && Sway > Dt * 1.5f ? K : 1.f); }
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
		auto Leg = [&](const TCHAR* Side, bool Front, float Offs)
		{
			float U = FMath::Fmod(Ph - Offs, 1.f); if (U < 0) U += 1.f;
			const float* V = Front ? F : Hd; float Sw, Fold = 0.f;
			if (U < Duty) Sw = V[0] + (V[1] - V[0]) * (U / Duty);
			else { const float T = (U - Duty) / (1.f - Duty), E = T * T * (3.f - 2.f * T); Sw = V[1] + (V[0] - V[1]) * E; Fold = (Gal ? (T < 0.78f ? FMath::Pow(FMath::Sin(PI * T / 0.78f), 1.4f) : 0.f) : FMath::Sin(PI * FMath::Pow(T, 0.8f))) * V[2]; }
			Sw *= W; Fold *= W; const FString Sd(Side);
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

void AKuruFigure::Give(float Length, float Radius, FLinearColor Colour)
{
	if (!Body) return;
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	C->SetupAttachment(Body, TEXT("hand_r")); C->RegisterComponent();
	// the pole runs along the forearm's cross axis, gripped a third of the way up
	C->SetRelativeScale3D(FVector(Radius * 2.f, Radius * 2.f, Length)); C->SetRelativeLocation(FVector(0, 0, Length * 18.f));
	if (UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Flat.M_Flat")), C)) { Mat->SetVectorParameterValue(TEXT("Color"), Colour); C->SetMaterial(0, Mat); }
}

void AKuruFigure::Apply()
{
	SetActorLocationAndRotation(FVector(Pos.X * 100.f, Pos.Y * 100.f, (AKuruGameMode::Ground(Pos.X, Pos.Y) + Dy) * 100.f), FRotator(0.f, 90.f - FMath::RadiansToDegrees(YawRad), 0.f));
}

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

bool AKuruGameMode::Pressed(const FKey& Key) const
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	return PC && PC->WasInputKeyJustPressed(Key);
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
}

void AKuruGameMode::BuildWorld()
{
	UWorld* W = GetWorld();
	// dawn: a low warm sun from the browser build's dawn direction (0.75, 0.22, 0.45)
	const FVector SunDir = ToUE(0.75f, 0.24f, 0.45f).GetSafeNormal();
	ADirectionalLight* Sun = W->SpawnActor<ADirectionalLight>(FVector::ZeroVector, (-SunDir).Rotation());
	Sun->GetRootComponent()->SetMobility(EComponentMobility::Movable);
	UDirectionalLightComponent* SunC = Cast<UDirectionalLightComponent>(Sun->GetLightComponent());
	SunC->SetIntensity(11.f); SunC->SetLightColor(FLinearColor(1.f, 0.66f, 0.40f)); SunC->SetAtmosphereSunLight(true);

	AActor* Sky = W->SpawnActor<AActor>();
	USkyAtmosphereComponent* Atmo = NewObject<USkyAtmosphereComponent>(Sky); Sky->SetRootComponent(Atmo); Atmo->RegisterComponent();
	ASkyLight* SkyLight = W->SpawnActor<ASkyLight>();
	SkyLight->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	SkyLight->GetLightComponent()->bRealTimeCapture = true;
	SkyLight->GetLightComponent()->SetIntensity(0.7f);
	AExponentialHeightFog* Fog = W->SpawnActor<AExponentialHeightFog>();
	Fog->GetComponent()->SetFogDensity(0.012f); Fog->GetComponent()->SetFogHeightFalloff(0.12f);
	Fog->GetComponent()->SetFogInscatteringColor(FLinearColor(0.62f, 0.44f, 0.24f));

	// the browser build's Day 1 camp, baked to static meshes by Tools/unreal/export_world.mjs
	FAssetRegistryModule& Reg = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FAssetData> Found; Reg.Get().GetAssetsByPath(TEXT("/Game/Kuru/world_d01"), Found, true);
	float WorldYaw = 0.f; FParse::Value(FCommandLine::Get(), TEXT("KuruWorldYaw="), WorldYaw);
	int32 Parts = 0;
	for (const FAssetData& D : Found)
		if (UStaticMesh* St = Cast<UStaticMesh>(D.GetAsset()))
		{
			AStaticMeshActor* A = W->SpawnActor<AStaticMeshActor>(FVector::ZeroVector, FRotator(0, WorldYaw, 0));
			A->SetMobility(EComponentMobility::Movable); A->GetStaticMeshComponent()->SetStaticMesh(St); ++Parts;
		}
	UE_LOG(LogKuru, Display, TEXT("KURU world: %d scenery meshes"), Parts);
	if (!Parts) Prop(TEXT("Plane"), FVector(0, 0, 0), FVector(1400, 1400, 1), FLinearColor(0.30f, 0.19f, 0.10f));
	// cook fires
	static const float Fires[][2] = { {36.9f, 250.6f}, {-24.8f, 262.6f}, {9.6f, 259.4f} };
	for (const float* F : Fires)
	{
		AActor* A = W->SpawnActor<AActor>(ToUE(F[0], 0.5f, F[1]), FRotator::ZeroRotator);
		UPointLightComponent* L = NewObject<UPointLightComponent>(A); A->SetRootComponent(L); L->RegisterComponent();
		L->SetWorldLocation(ToUE(F[0], 0.5f, F[1])); L->SetIntensity(9000.f); L->SetLightColor(FLinearColor(1.f, 0.5f, 0.2f)); L->SetAttenuationRadius(1200.f);
	}
}

AKuruFigure* AKuruGameMode::Spawn(const FString& Id, const FString& Asset, float X, float Z, float Yaw, float Scale)
{
	AKuruFigure* H = GetWorld()->SpawnActor<AKuruFigure>();
	FParse::Value(FCommandLine::Get(), TEXT("KuruMeshYaw="), H->MeshYaw);
	H->Build(Asset); H->SetActorScale3D(FVector(Scale)); H->Height = 1.7f * Scale; H->Place(X, Z, Yaw);
	Figures.Add(Id, H);
	return H;
}

void AKuruGameMode::BeginPlay()
{
	Super::BeginPlay();
	bAuto = FParse::Param(FCommandLine::Get(), TEXT("KuruAuto"));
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
		float Exposure = 2.4f; FParse::Value(FCommandLine::Get(), TEXT("KuruExposure="), Exposure);
		PP.bOverride_AutoExposureMinBrightness = PP.bOverride_AutoExposureMaxBrightness = true;
		PP.AutoExposureMinBrightness = PP.AutoExposureMaxBrightness = Exposure;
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
	Time += Dt;
	bInteract = Pressed(EKeys::E) || Pressed(EKeys::Enter) || Pressed(EKeys::SpaceBar) || Pressed(EKeys::Gamepad_FaceButton_Bottom);
	if (bAuto) { AutoPress += Dt; if (AutoPress > 0.9f) { AutoPress = 0.f; bInteract = true; } }
	if (Pressed(EKeys::Escape)) FGenericPlatformMisc::RequestExit(false);
	UpdatePlayer(Dt);
	UpdateCar(Dt);
	Scheduler.Tick();
	UpdateCamera(Dt);
	if (Overlay) Overlay->SetFade(Fade);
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
	if (!Player || !bControl || bRiding) return;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;
	float MX = 0, MY = 0; PC->GetInputMouseDelta(MX, MY);
	CamYaw -= MX * 0.004f; CamPitch = FMath::Clamp(CamPitch + MY * 0.003f, -0.2f, 0.6f);
	float F = (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up) ? 1.f : 0.f) - (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down) ? 1.f : 0.f);
	float R = (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right) ? 1.f : 0.f) - (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left) ? 1.f : 0.f);
	FVector2D Dir(FMath::Sin(CamYaw) * F - FMath::Cos(CamYaw) * R, FMath::Cos(CamYaw) * F + FMath::Sin(CamYaw) * R);
	if (bAuto && Nav) { Dir = *Nav - Player->Pos; if (Dir.Size() < 0.6f) Dir = FVector2D::ZeroVector; }
	if (Dir.SizeSquared() > 0.01f)
	{
		Dir.Normalize();
		const float Speed = PC->IsInputKeyDown(EKeys::LeftShift) || bAuto ? 4.6f : 2.2f;
		Player->Pos += Dir * Speed * Dt; Player->Speed = Speed;
		const float Want = FMath::Atan2(Dir.X, Dir.Y);
		Player->YawRad += FMath::FindDeltaAngleRadians(Player->YawRad, Want) * FMath::Min(1.f, Dt * 10.f);
		if (bAuto) CamYaw += FMath::FindDeltaAngleRadians(CamYaw, Want) * FMath::Min(1.f, Dt * 2.f);
		Player->Apply();
	}
	else Player->Speed = 0.f;
}

void AKuruGameMode::UpdateCamera(float Dt)
{
	if (!Camera) return;
	FVector Pos, Look; float Fov = 55.f;
	if (bCine) { Pos = CinePos; Look = CineLook; Fov = CineFov; }
	else if (Player)
	{
		const FVector H = Player->Head();
		const float D = bRiding ? 7.5f : 4.4f, C = FMath::Cos(CamPitch);
		Pos = FVector(H.X - FMath::Sin(CamYaw) * D * C + FMath::Cos(CamYaw) * 0.55f, H.Y + 0.35f + FMath::Sin(CamPitch) * D, H.Z - FMath::Cos(CamYaw) * D * C - FMath::Sin(CamYaw) * 0.55f);
		Look = FVector(H.X + FMath::Sin(CamYaw) * 6.f, H.Y - 0.1f, H.Z + FMath::Cos(CamYaw) * 6.f);
	}
	else { Pos = FVector(2, 3.2f, 296); Look = FVector(4, 1.6f, 262); Fov = 40.f; }
	const FVector P = ToUE(Pos.X, Pos.Y, Pos.Z), L = ToUE(Look.X, Look.Y, Look.Z);
	Camera->SetActorLocationAndRotation(P, (L - P).Rotation());
	// the browser build's fov is vertical; Unreal's is horizontal
	const float Aspect = GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport && GEngine->GameViewport->Viewport->GetSizeXY().Y > 0 ? float(GEngine->GameViewport->Viewport->GetSizeXY().X) / GEngine->GameViewport->Viewport->GetSizeXY().Y : 16.f / 9.f;
	Camera->GetCameraComponent()->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Fov) * 0.5f) * Aspect)));
}

// Two people in profile; `Toward` picks the side the camera stands on (ported from the browser build's twoShot).
void AKuruGameMode::TwoShot(AKuruFigure* A, AKuruFigure* B, float Dist, FVector2D Toward)
{
	const FVector HA = A->Head(), HB = B->Head();
	FVector D = HB - HA; D.Y = 0; D.Normalize();
	FVector Perp(-D.Z, 0, D.X);
	if (Perp.X * Toward.X + Perp.Z * Toward.Y < 0) Perp = -Perp;
	FVector Mid = FMath::Lerp(HA, HB, 0.58f);
	CinePos = Mid + Perp * Dist * 0.93f - D * Dist * 0.36f; CinePos.Y = FMath::Max(CinePos.Y + 0.05f, 0.4f);
	Mid.Y -= 0.2f; CineLook = Mid; CineFov = 32.f; bCine = true;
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

FKuruTask AKuruGameMode::Say(FString Key)
{
	static const TMap<FString, FString> Deva = { {TEXT("arjuna"), TEXT("अर्जुन")}, {TEXT("krishna"), TEXT("कृष्ण")}, {TEXT("ila"), TEXT("इला")}, {TEXT("nakula"), TEXT("नकुल")}, {TEXT("bhima"), TEXT("भीम")}, {TEXT("yudhishthira"), TEXT("युधिष्ठिर")} };
	const FString Sp = Story.SpeakerOf(Key), Text = Story.Text(Key);
	const FString Who = Sp.IsEmpty() ? FString() : Story.Text(TEXT("Speaker.") + Sp);
	const FString* Dv = Deva.Find(Sp);
	if (Overlay) Overlay->SetSubtitle(Who.StartsWith(TEXT("Speaker.")) ? Sp : Who, Dv ? *Dv : FString(), Text, Story.SourceOf(Key), TEXT("E · continue"));
	// draft synthetic voice, where one was imported
	if (USoundWave* Wave = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Kuru/Voice/%s.%s"), *Key.Replace(TEXT("."), TEXT("_")), *Key.Replace(TEXT("."), TEXT("_"))), nullptr, LOAD_NoWarn | LOAD_Quiet))
		Voice = UGameplayStatics::SpawnSound2D(this, Wave);
	else Voice = nullptr;
	UE_LOG(LogKuru, Display, TEXT("KURU say %s [%s] voice=%d"), *Key, *Sp, Voice ? 1 : 0);
	const float T0 = Time, Dur = Voice ? 30.f : 1.3f + Text.Len() * 0.058f;
	co_await Until([this, T0, Dur] { const float E = Time - T0; if (E > 0.35f && bInteract && !(bAuto && Voice && Voice->IsPlaying())) return true; return E > Dur || (Voice && E > 0.8f && !Voice->IsPlaying()); });
	if (Voice) Voice->Stop();
	if (Overlay) Overlay->SetSubtitle(TEXT(""), TEXT(""), TEXT(""), TEXT(""), TEXT(""));
	co_await Wait(0.12f);
}

FKuruTask AKuruGameMode::Choose(FString Question, TArray<FString> Keys)
{
	TArray<FString> Texts; for (const FString& K : Keys) Texts.Add(Story.Text(K));
	const bool bWas = bControl; bControl = false; ChoiceIndex = 0;
	if (Overlay) Overlay->SetChoices(Question, Texts, 0);
	const float T0 = Time; int32 Done = -1;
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
	UE_LOG(LogKuru, Display, TEXT("KURU choose %s"), *Pick);
	if (Overlay) Overlay->SetChoices(TEXT(""), {}, 0);
	bControl = bWas;
}

FKuruTask AKuruGameMode::Reach(float X, float Z, FString Prompt, float Radius)
{
	Nav = FVector2D(X, Z);
	if (Marker) { Marker->SetActorLocation(ToUE(X, Ground(X, Z) + 0.3f, Z)); Marker->SetActorHiddenInGame(false); }
	co_await Until([this, X, Z, Radius, Prompt]
	{
		const bool bNear = FVector2D::Distance(Player->Pos, FVector2D(X, Z)) < Radius;
		if (Overlay) Overlay->SetPrompt(bNear ? TEXT("E · ") + Prompt : FString());
		return bNear && bInteract;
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
	if (Overlay) Overlay->SetCard(TEXT("An original retelling"), TEXT("Kurukshetra"), TEXT("Eighteen days. One field."));
	Spawn(TEXT("ila"), TEXT("youth"), 9, 262, 0, 1.17f);
	Spawn(TEXT("krishna"), TEXT("krishna"), 4.6f, 197, PI);
	Spawn(TEXT("chariot"), TEXT("chariot"), 3, 196, PI);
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
	co_await FadeTo(0.f, 1.5f);
	co_await Wait(bAuto ? 3.f : 0.5f);
	if (!bAuto) { if (Overlay) Overlay->SetPrompt(TEXT("E · Begin")); co_await Until([this] { return bInteract; }); if (Overlay) Overlay->SetPrompt(TEXT("")); }
	co_await FadeTo(1.f, 0.8f);
	if (Overlay) Overlay->SetCard(TEXT(""), TEXT(""), TEXT(""));

	const FString Err = Story.NewGame(TEXT("D01"));
	UE_LOG(LogKuru, Display, TEXT("KURU new game: chapter %s beat %s %s"), *Story.Chapter(), *Story.Beat(), *Err);
	Player = Spawn(TEXT("arjuna"), TEXT("arjuna"), 2, 286, PI);
	CamYaw = PI;
	if (Overlay) Overlay->SetCard(FString::Printf(TEXT("Day %d"), Story.Day()), Story.Text(Story.ChapterTitleKey()), TEXT(""));
	co_await FadeTo(0.f, 1.2f);
	co_await Wait(2.6f);
	if (Overlay) Overlay->SetCard(TEXT(""), TEXT(""), TEXT(""));

	auto Save = [this] { UE_LOG(LogKuru, Display, TEXT("KURU reached beat %s; saved %s"), *Story.Beat(), *Story.Autosave()); if (Overlay) Overlay->SetToast(TEXT("Saved")); ToastUntil = Time + 2.2f; };
	if (Story.Beat() == TEXT("D01.Knot")) { co_await Knot(); Save(); }
	if (Story.Beat() == TEXT("D01.Yard")) { co_await Yard(); Save(); }
	if (Story.Beat() == TEXT("D01.Board")) { co_await Board(); Save(); }
	if (Story.Beat() == TEXT("D01.Alongside")) { co_await Alongside(); Save(); }
	if (Overlay) Overlay->SetObjective(TEXT(""));
	co_await Wait(1.5f);
	co_await FadeTo(1.f, 1.2f);
	if (Overlay) { Overlay->SetToast(TEXT("")); Overlay->SetCard(TEXT("Unreal build"), TEXT("Here this build ends"), TEXT("Day 1 from the drive out between the armies, and the other days, are playable in the browser build.")); }
	UE_LOG(LogKuru, Display, TEXT("KURU end of staged content"));
	co_await Wait(bAuto ? 4.f : 600.f);
	FGenericPlatformMisc::RequestExit(false);
}

// Day 1, first beat: the attendant and the red thread. Ported from Web/src/day01.js 'D01.Knot'.
FKuruTask AKuruGameMode::Knot()
{
	AKuruFigure* Ila = Figures[TEXT("ila")];
	Ila->Face(9.3f, 260);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Knot.Obj")));
	bControl = true;
	co_await Reach(9 - 0.4f, 262 + 1.3f, TEXT("Speak to the attendant"));
	bControl = false;
	Player->Place(9 - 0.4f, 262 + 1.3f, 0); Player->Face(Ila->Pos.X, Ila->Pos.Y); Ila->Face(Player->Pos.X, Player->Pos.Y);
	co_await Wait(0.5f);
	TwoShot(Player, Ila, 3.0f, FVector2D(0.75f, 0.45f));
	for (const TCHAR* K : { TEXT("D01.Knot.Ila.01"), TEXT("D01.Knot.Arjuna.01"), TEXT("D01.Knot.Ila.02"), TEXT("D01.Knot.Ila.03"), TEXT("D01.Knot.Ila.04"), TEXT("D01.Knot.Arjuna.02"), TEXT("D01.Knot.Ila.05") }) co_await Say(K);
	co_await Choose(TEXT(""), { TEXT("D01.Knot.Choice.Tune"), TEXT("D01.Knot.Choice.Face") });
	const bool bTune = Pick.EndsWith(TEXT("Tune"));
	co_await Say(bTune ? TEXT("D01.Knot.Ila.Tune") : TEXT("D01.Knot.Ila.Face"));
	co_await Choose(TEXT(""), { TEXT("D01.Knot.Choice.Promise"), TEXT("D01.Knot.Choice.NoPromise") });
	const bool bPromise = Pick.EndsWith(TEXT(".Promise"));
	co_await Say(bPromise ? TEXT("D01.Knot.Ila.Promise") : TEXT("D01.Knot.Ila.NoPromise"));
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
		{ 16.f, 262.f, TEXT("work") },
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
	for (int32 i = 0; i < Cues.Num(); ++i) { kuru::RivalIntent R; R.cue = TCHAR_TO_UTF8(*Cues[i]); R.answer = Cues[i] == TEXT("step") ? kuru::Answer::Evade : kuru::Answer::Brace; R.anticipationMs = AnticipationMs[i]; Pattern.push_back(R); }
	kuru::Exchange Ex(Pattern, kuru::ExchangeTuning::For(kuru::Assist::Heroic, true));
	Ex.Start();
	const bool bWas = bControl; bControl = false;
	float Last = Time, Feedback = 0.f, PoseT = 0.f; FString Grade; bool bAnswered = false;
	co_await Until([&]
	{
		const float Dt = Time - Last; Last = Time;
		const int32 Beat = FMath::Min(Ex.Beat(), Cues.Num() - 1); const bool bEvade = Cues[Beat] == TEXT("step");
		bool bBrace = Pressed(EKeys::SpaceBar) || Pressed(EKeys::Gamepad_FaceButton_Left), bStep = Pressed(EKeys::LeftShift) || Pressed(EKeys::RightShift) || Pressed(EKeys::Gamepad_FaceButton_Right);
		// the unattended run answers each cue as its window opens
		if (bAuto && Ex.CurrentPhase() == kuru::Phase::Response && !bAnswered) { bAnswered = true; (bEvade ? bStep : bBrace) = true; }
		if (bBrace) { Ex.Press(kuru::Answer::Brace); Player->SetPose("brace"); PoseT = 0.45f; }
		if (bStep) { Ex.Press(kuru::Answer::Evade); Player->SetPose("evade"); PoseT = 0.45f; }
		Ex.Tick(Dt * 1000.f);
		for (const kuru::ExchangeEvent& E : Ex.DrainEvents())
		{
			if (E.kind == kuru::ExchangeEvent::CueStarted) { bAnswered = false; if (Rival) Rival->SetPose("windup"); }
			if (E.kind == kuru::ExchangeEvent::WindowOpened && Rival) Rival->SetPose("strike");
			if (E.kind == kuru::ExchangeEvent::Graded) { Grade = E.grade == kuru::Grade::Clean ? TEXT("Clean") : E.grade == kuru::Grade::Imperfect ? TEXT("Held, barely") : TEXT("Struck"); Feedback = 0.9f; if (Rival) Rival->SetPose("spear"); UE_LOG(LogKuru, Display, TEXT("KURU exchange beat %d: %s"), E.beat, *Grade); }
			if (E.kind == kuru::ExchangeEvent::Staggered) { Player->SetPose("slump"); PoseT = 1.f; }
		}
		if (PoseT > 0.f && (PoseT -= Dt) <= 0.f) Player->SetPose("bow");
		Feedback -= Dt;
		const kuru::Phase Ph = Ex.CurrentPhase();
		const FString Hint = bEvade ? TEXT("His front foot turns") : TEXT("His shoulder goes first"), Key = bEvade ? TEXT("Shift · Step aside") : TEXT("Space · Brace");
		if (Overlay) Overlay->SetPrompt(Feedback > 0.f ? Grade : Ph == kuru::Phase::Response ? Key : Ph == kuru::Phase::Anticipation ? Hint + TEXT("   ·   ") + Key : Ph == kuru::Phase::Staggered ? TEXT("Breathe") : FString());
		return Ex.Finished();
	});
	ExClean = Ex.CleanCount(); ExStaggers = Ex.Staggers();
	if (Overlay) Overlay->SetPrompt(TEXT(""));
	if (Rival) Rival->SetPose("spear");
	Player->SetPose("bow"); bControl = bWas;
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
		if (Overlay && (!Line || Line->Done())) Overlay->SetPrompt(D < 2.4f ? TEXT("E · Step into the ring") : FString());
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
	co_await Reach(BX, BZ, TEXT("Step up behind the wheel"), 1.8f);
	Mount();
	co_await Wait(2.5f);
	const int32 R = Story.Complete(TEXT("boarded"));
	UE_LOG(LogKuru, Display, TEXT("KURU complete boarded -> result %d, next beat %s"), R, *Story.Beat());
}

// ---------- the car ----------
void AKuruGameMode::Mount()
{
	bRiding = true; Player->Speed = 0.f; Player->SetPose("rail"); Figures[TEXT("krishna")]->SetPose("reins");
	CamYaw = Figures[TEXT("chariot")]->YawRad; CamPitch = 0.2f; UpdateCar(0.f);
}

// Moves the car along its path, and carries the team and the two riders with it (seats as in Web/src/actors.js Chariot).
void AKuruGameMode::UpdateCar(float Dt)
{
	if (!bRiding) return;
	AKuruFigure* Car = Figures[TEXT("chariot")];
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
	for (int32 h = 0; h < 4; ++h) if (AKuruFigure* Hs = Figures[FString::Printf(TEXT("horse%d"), h)]) { Hs->Speed = CarSpeed; At(Hs, Xs[h], 3.0f, -1.f); }
	At(Figures[TEXT("krishna")], 0.27f, 0.36f, 0.87f);
	At(Player, -0.24f, -0.42f, 0.87f);
	// the view swings round behind the car as it turns, unless the player is looking about
	if (CarSpeed > 0.5f) CamYaw += FMath::FindDeltaAngleRadians(CamYaw, Yaw) * FMath::Min(1.f, Dt * 0.9f);
}

FKuruTask AKuruGameMode::DriveTo(TArray<FVector2D> Points, float MaxSpeed)
{
	CarPath = MoveTemp(Points); CarMax = MaxSpeed;
	co_await Until([this] { return CarPath.Num() == 0; });
}

// Day 1, coming alongside a brother's standard. Ported from Web/src/day01.js 'D01.Alongside'; the browser build's look-and-call
// on a standard and its request ledger are a plain choice here for now.
FKuruTask AKuruGameMode::Alongside()
{
	if (!bRiding) { Figures[TEXT("chariot")]->Place(3, 196, PI); Mount(); }
	AKuruFigure* Bh = Spawn(TEXT("bhima"), TEXT("bhima"), -46, 121, 0), *Yu = Spawn(TEXT("yudhishthira"), TEXT("yudhishthira"), 38, 127, 0);
	if (Overlay) Overlay->SetObjective(Story.Text(TEXT("D01.Alongside.Obj")));
	co_await DriveTo({ FVector2D(2, 182), FVector2D(0, 170) }, 5.f);
	FString Chosen;
	{
		TArray<FString> Keys = { TEXT("D01.Alongside.Arjuna.Bhima"), TEXT("D01.Alongside.Arjuna.Yudhishthira") };
		co_await Choose(Story.Text(TEXT("D01.Alongside.Obj")), Keys);
		Chosen = ChoiceIndex == 0 ? TEXT("bhima") : TEXT("yudhishthira");
		UE_LOG(LogKuru, Display, TEXT("KURU alongside: %s"), *Chosen);
	}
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
