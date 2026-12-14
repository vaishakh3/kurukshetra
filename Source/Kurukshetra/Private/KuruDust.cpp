#include "KuruGameMode.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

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
	if (Travel <= .001f) return;
	const FVector2D Forward(FMath::Sin(Car->YawRad), FMath::Cos(Car->YawRad));
	for (int32 h = 0; h < 4; ++h)
	{
		const AKuruFigure* Horse = Figures[FString::Printf(TEXT("horse%d"), h)];
		if (FMath::Fmod(Horse->Phase, 2.f * PI) < Dt * (5.f + Speed * .9f))
			LiftDust(Horse->Pos - Forward * .93, 1.6f);
	}
	AxleTravel += Travel;
	if (AxleTravel < 1.15f) return;
	AxleTravel = FMath::Fmod(AxleTravel, 1.15f);
	for (float Offset : {-.86f, .86f})
		LiftDust(Car->Pos + FVector2D(Forward.Y, -Forward.X) * Offset, 1.28f);
}

void AKuruGameMode::LiftDust(FVector2D At, float Size)
{
	if (!FApp::CanEverRender()) return;
	if (NextDust == Trail.Num()) AddDust(Trail.AddDefaulted_GetRef());
	FDust& Puff = Trail[NextDust];
	NextDust = (NextDust + 1) % 36;
	Puff.Origin = ToUE(At.X, Ground(At.X, At.Y) + .08f, At.Y);
	Puff.Age = 0.f;
	Puff.Scale = Size * DustRandom.FRandRange(.79f, 1.31f);
	if (Puff.Surface.IsValid())
		Puff.Surface->SetVectorParameterValue(TEXT("Loam"), FLinearColor(.58f,.37f,.19f) * FMath::Clamp(SunBase / 11.f, .2f, 1.f));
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
		Puff.Age = FMath::Min(1.f, Puff.Age + Dt / 1.42f);
		const float T = Puff.Age, Size = Puff.Scale * (.45f + 2.5f*T);
		const FVector Drift(86.f*T, 12.f*T, 98.f*T*(1.f-.42f*T));
		Draw(Puff, Puff.Origin + Drift, Size, Size*.72f, .88f*(1-T)*(1-T), T);
	}
	for (FDust& Haze : FieldHaze)
	{
		const float Phase = Time*.24f + Haze.Seed;
		const FVector Drift(390.f*FMath::Sin(Phase), 0.f, 19.f*FMath::Cos(Phase*1.5f));
		Draw(Haze, Haze.Origin + Drift, Haze.Scale, Haze.Scale*.26f, .46f + .15f*FMath::Sin(Phase), Time*.12f);
	}
}
