#include "KuruGameMode.h"
#include "KuruOverlay.h"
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
	Sway += Dt; Stride += Dt * Speed * 2.6f;
	const float ARM = 38.f, Br = FMath::Sin(Sway * 1.3f), Sw = FMath::Sin(Sway * 0.31f);
	// relaxed stand from the browser build's POSES.stand, with breath and a slow weight shift
	TMap<FName, FVector> P = {
		{ "upperarm_l", FVector(8, 0, -ARM + 2) }, { "upperarm_r", FVector(4, 0, ARM) }, { "lowerarm_l", FVector(14, 0, 0) }, { "lowerarm_r", FVector(26, 0, 0) },
		{ "thigh_l", FVector(-6, 0, -7) }, { "thigh_r", FVector(0, 0, 5) }, { "calf_l", FVector(12, 0, 0) }, { "pelvis", FVector(0, 4, 3 + Sw * 2.2f) },
		{ "spine_01", FVector(2, -3, -2) }, { "spine_02", FVector(Br * 1.4f, Sw * 1.5f, 0) }, { "spine_03", FVector(1 + Br * 1.2f, -2, -2) }, { "foot_l", FVector(0, 14, 0) }, { "foot_r", FVector(0, -8, 0) } };
	if (Speed > 0.2f)
	{
		const float Sn = FMath::Sin(Stride), Cs = FMath::Cos(Stride), Amp = 24.f + 8.f * FMath::Min(Speed / 4.6f, 1.f);
		P = { { "upperarm_l", FVector(Sn * Amp * 0.62f, 0, -ARM) }, { "upperarm_r", FVector(-Sn * Amp * 0.62f, 0, ARM) }, { "lowerarm_l", FVector(-14 - FMath::Max(0.f, -Sn) * 24, 0, 0) }, { "lowerarm_r", FVector(-14 - FMath::Max(0.f, Sn) * 24, 0, 0) },
			{ "thigh_l", FVector(-Sn * Amp, 0, 0) }, { "thigh_r", FVector(Sn * Amp, 0, 0) }, { "calf_l", FVector(FMath::Max(0.f, Cs) * Amp * 1.5f + 4, 0, 0) }, { "calf_r", FVector(FMath::Max(0.f, -Cs) * Amp * 1.5f + 4, 0, 0) },
			{ "spine_01", FVector(4, Sn * 4, 0) }, { "spine_03", FVector(2, -Sn * 5, 0) } };
	}
	Pose(P);
}

void AKuruFigure::Apply()
{
	SetActorLocationAndRotation(FVector(Pos.X * 100.f, Pos.Y * 100.f, 0.f), FRotator(0.f, 90.f - FMath::RadiansToDegrees(YawRad), 0.f));
}

FVector AKuruFigure::Head() const { return FVector(Pos.X, Height * 0.93f, Pos.Y); }   // browser units: x, up, z

// ---------- game ----------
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
	Scheduler.Tick();
	UpdateCamera(Dt);
	if (Overlay) Overlay->SetFade(Fade);
	if (ShotEvery > 0.f && Time >= ShotAt)
	{
		ShotAt = Time + ShotEvery;
		FScreenshotRequest::RequestScreenshot(ShotDir / FString::Printf(TEXT("ue_%03d.png"), ShotIndex++), true, false);
	}
}

void AKuruGameMode::UpdatePlayer(float Dt)
{
	if (Player && !bControl) Player->Speed = 0.f;
	if (!Player || !bControl) return;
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
		const float D = 4.4f, C = FMath::Cos(CamPitch);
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
	if (Marker) { Marker->SetActorLocation(ToUE(X, 0.03f, Z)); Marker->SetActorHiddenInGame(false); }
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
	Spawn(TEXT("nakula"), TEXT("nakula"), -8.5f, 233.5f, PI * 0.5f);
	static const float Men[][3] = { {-13, 214, 0.4f}, {-14.2f, 214.9f, 2.6f}, {6, 211, 1.0f}, {7.2f, 211.8f, 4.0f}, {-9, 206, 2.0f}, {-10.2f, 206.6f, 5.2f}, {21.6f, 242.6f, 3.0f}, {19, 243, 0.2f}, {-6.8f, 217, 1.4f}, {-12, 232, 2.2f}, {11, 224, 4.4f}, {16, 262, 5.6f}, {5.5f, 250, 3.3f}, {-3.5f, 271, 0.9f} };
	int32 i = 0; for (const float* M : Men) Spawn(FString::Printf(TEXT("man%d"), i), (i % 3 == 2) ? TEXT("soldier") : TEXT("man"), M[0], M[1], M[2]), ++i;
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

	if (Story.Beat() == TEXT("D01.Knot")) co_await Knot();

	UE_LOG(LogKuru, Display, TEXT("KURU reached beat %s; saved %s"), *Story.Beat(), *Story.Autosave());
	if (Overlay) { Overlay->SetToast(TEXT("Saved")); Overlay->SetObjective(TEXT("")); }
	co_await Wait(1.5f);
	co_await FadeTo(1.f, 1.2f);
	if (Overlay) { Overlay->SetToast(TEXT("")); Overlay->SetCard(TEXT("Unreal build"), TEXT("Here this build ends"), TEXT("The rest of Day 1 and the other days are playable in the browser build.")); }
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
