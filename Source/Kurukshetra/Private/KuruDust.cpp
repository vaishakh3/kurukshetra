#include "KuruGameMode.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

void AKuruGameMode::BuildClouds()
{
	if (!FApp::CanEverRender()) return;
	auto* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	auto* Clouds = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Clouds.M_Clouds"));
	if (!Plane || !Clouds) return;
	auto* Actor = GetWorld()->SpawnActor<AActor>();
	auto* Layer = NewObject<UStaticMeshComponent>(Actor);
	Actor->SetRootComponent(Layer);
	Layer->SetStaticMesh(Plane);
	Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Layer->SetCastShadow(false);
	Layer->SetTranslucentSortPriority(-10);
	// The horizon fade completes before the edges of this 60 km sheet.
	Layer->SetWorldTransform(FTransform(FQuat::Identity, FVector(0, 0, 95000), FVector(60000, 60000, 1)));
	Layer->RegisterComponent();
	CloudLayer = Layer->CreateDynamicMaterialInstance(0, Clouds);
}

void AKuruGameMode::AddDust(FDust& Puff)
{
	if (!FApp::CanEverRender()) return;
	auto* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	auto* Dust = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Kuru/Core/M_Dust.M_Dust"));
	if (!Dust || !Plane) return;
	auto* Actor = GetWorld()->SpawnActor<AActor>();
	DayProps.Add(Actor);
	auto* Sheet = NewObject<UStaticMeshComponent>(Actor);
	Actor->SetRootComponent(Sheet);
	Sheet->SetMobility(EComponentMobility::Movable);
	Sheet->SetStaticMesh(Plane);
	Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sheet->SetCastShadow(false);
	Sheet->SetVisibility(false);
	Sheet->RegisterComponent();
	Puff.Sheet = Sheet;
	Puff.Surface = Sheet->CreateDynamicMaterialInstance(0, Dust);
	Puff.Seed = DustRandom.FRandRange(0.f, 79.f);
}

void AKuruGameMode::RoadDust(FVector2D Previous, float Speed, float Dt)
{
	if (Speed <= 4.5f || SunBase <= 2.f || !FApp::CanEverRender()) return;
	const AKuruFigure* Car = Figures[TEXT("chariot")];
	const float Travel = FVector2D::Distance(Previous, Car->Pos);
	if (Travel <= .001f || Dt <= 0.f || Travel > Speed * Dt + 1.f) return;
	const FVector2D Forward(FMath::Sin(Car->YawRad), FMath::Cos(Car->YawRad));
	const FVector2D Across(Forward.Y, -Forward.X);
	const float Stride = Dt * (5.f + Speed * .9f) / (2.f * PI);
	for (int32 h = 0; h < 4; ++h)
	{
		const AKuruFigure* Horse = Figures[FString::Printf(TEXT("horse%d"), h)];
		// Match the two rear contacts in HorseTick, even across a long frame.
		for (int32 Foot = 0; Foot < 2; ++Foot)
		{
			const float Phase = Horse->Phase / (2.f * PI) - Foot * .10f;
			const float Since = Phase - FMath::FloorToFloat(Phase);
			if (Since >= Stride) continue;
			const FVector2D At = Horse->Pos - Forward * .93 + Across * (Foot ? .19 : -.19);
			LiftDust(At - (Car->Pos - Previous) * (Since / Stride), 1.65f);
		}
	}
	AxleTravel += Travel;
	while (AxleTravel >= 1.15f)
	{
		AxleTravel -= 1.15f;
		const FVector2D At = Car->Pos - (Car->Pos - Previous) * (AxleTravel / Travel);
		for (float Offset : {-.86f, .86f}) LiftDust(At + Across * Offset, 1.55f);
	}
}

void AKuruGameMode::LiftDust(FVector2D At, float Size)
{
	if (!FApp::CanEverRender()) return;
	if (NextDust == Trail.Num()) AddDust(Trail.AddDefaulted_GetRef());
	FDust& Puff = Trail[NextDust];
	NextDust = (NextDust + 1) % 64;
	Puff.Origin = ToUE(At.X, Ground(At.X, At.Y) + .13f, At.Y);
	Puff.Age = 0.f;
	Puff.Scale = Size * DustRandom.FRandRange(.79f, 1.31f);
	if (Puff.Surface.IsValid())
		Puff.Surface->SetVectorParameterValue(TEXT("Loam"), FLinearColor(.86f,.58f,.33f) * FMath::Clamp(SunBase / 11.f, .2f, 1.f));
}

void AKuruGameMode::UpdateDust(float Dt)
{
	if (!Camera || (Trail.IsEmpty() && FieldHaze.IsEmpty())) return;
	const FVector Eye = Camera->GetActorLocation();
	auto Draw = [&](FDust& Puff, FVector At, float Width, float Height, float Opacity, float Drift)
	{
		if (!Puff.Sheet.IsValid() || !Puff.Surface.IsValid()) return;
		const FVector ToEye = Eye - At;
		Opacity *= FMath::SmoothStep(80.f, 340.f, float(ToEye.Size()));
		Puff.Sheet->SetVisibility(Opacity > .002f);
		if (Opacity <= .002f) return;
		const auto Face = FRotationMatrix::MakeFromZY(ToEye.GetSafeNormal(), FVector::UpVector);
		Puff.Sheet->SetWorldTransform(FTransform(Face.ToQuat(), At, FVector(Width, Height, 1)));
		Puff.Surface->SetVectorParameterValue(TEXT("Drift"), FLinearColor(Opacity, Puff.Seed, Drift));
	};
	for (FDust& Puff : Trail)
	{
		if (Puff.Age >= 1.f) continue;
		Puff.Age = FMath::Min(1.f, Puff.Age + Dt / 1.66f);
		const float T = Puff.Age, Size = Puff.Scale * (.58f + 2.6f*T);
		const FVector Drift(110.f*T, 18.f*T, 147.f*T*(1.f-.42f*T));
		Draw(Puff, Puff.Origin + Drift, Size, Size*.76f, .92f*(1-T), T);
	}
	for (FDust& Haze : FieldHaze)
	{
		const float Phase = Time*.24f + Haze.Seed;
		const FVector Drift(390.f*FMath::Sin(Phase), 0.f, 19.f*FMath::Cos(Phase*1.5f));
		Draw(Haze, Haze.Origin + Drift, Haze.Scale, Haze.Scale*.26f, .46f + .15f*FMath::Sin(Phase), Time*.12f);
	}
}
