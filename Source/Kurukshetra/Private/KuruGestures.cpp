#include "KuruGameMode.h"

// Additive keys in seconds. The hand follows the shoulder; the gaze leads both.
struct FKuruGesture
{
	struct FKeyframe
	{
		float At;
		FVector Head, Chest;
		float Shoulder, Elbow, Turn;
	};
	TArray<FKeyframe> Keys;
};

void AKuruFigure::StartGesture(const FString& Line)
{
	static const TMap<FString, FKuruGesture> Clips = {
		{TEXT("D01.Knot.Ila.01"), {{
			{.32f, {4,2,0}, {0,0,0}, -3,2,9},
			{.78f, {6,5,0}, {0,0,0}, 2,-4,-8},
			{1.17f, {3,1,0}, {0,0,0}, -2,1,6},
			{1.84f, {-8,-2,2}, {0,0,0}, 0,0,0}
		}}},
		{TEXT("D01.Knot.Ila.02"), {{
			{.4f, {-14,3,2}, {-3,0,0}, 1,4,6},
			{1.6f, {-22,4,-4}, {-6,0,0}, 5,3,-3},
			{2.8f, {-12,1,-1}, {-2,0,0}, 0,0,0}
		}}},
		{TEXT("D01.Knot.Ila.Face"), {{
			{.55f, {1,7,1}, {0,0,0}, -4,1,8},
			{1.22f, {3,8,0}, {0,0,0}, -3,0,-11},
			{2.04f, {0,3,1}, {0,0,0}, -2,0,7},
			{3.28f, {-5,0,0}, {0,0,0}, 0,0,0}
		}}},
		{TEXT("D02.Open.Ila.00"), {{
			{.49f, {1,-22,1}, {0,-5,0}, 0,0,0},
			{1.32f, {4,-19,1}, {1,-10,2}, -14,-42,-8},
			{2.64f, {11,-8,-3}, {2,-6,1}, -4,-14,0},
			{4.1f, {5,2,-3}, {0,0,0}, 0,0,0}
		}}},
		{TEXT("D02.Open.Ila.03"), {{
			{.5f, {-2,6,1}, {1,2,1}, 0,0,0},
			{2.2f, {1,0,0}, {0,-1,0}, 0,0,0},
			{3.2f, {14,-9,0}, {4,1,1}, -19,-78,15},
			{3.75f, {13,-11,0}, {3,3,2}, -24,-84,31},
			{4.6f, {1,1,4}, {1,0,1}, -20,-81,12},
			{5.5f, {0,0,1}, {0,0,0}, 0,0,0}
		}}},
		{TEXT("D02.Turn.Kanu.01"), {{
			{.32f, {-5,3,0}, {0,-1,0}, 0,0,0},
			{1.4f, {5,-19,1}, {2,-5,0}, 0,0,0},
			{2.5f, {14,-11,3}, {5,-4,-1}, 1,-4,0},
			{3.8f, {6,1,2}, {3,0,0}, 0,0,0}
		}}},
		{TEXT("D02.Turn.Kanu.02"), {{
			{.44f, {-9,0,0}, {-3,0,0}, -9,-36,4},
			{.92f, {-3,2,0}, {-2,1,0}, -15,-68,12},
			{1.81f, {-12,9,-2}, {-4,4,0}, -8,-24,0},
			{2.68f, {-6,0,2}, {-1,0,0}, 0,0,0}
		}}},
		{TEXT("D03.Down.Arjuna.03"), {{
			{.32f, {20,5,0}, {4,1,0}, -3,-4,0},
			{.86f, {23,4,1}, {8,3,1}, -33,-23,8},
			{1.46f, {12,1,0}, {5,1,0}, -29,-19,4},
			{2.15f, {0,0,0}, {0,0,0}, 0,0,0}
		}}},
		{TEXT("D03.Down.Krishna.Stop"), {{
			{.4f, {9,7,0}, {1,3,0}, 0,0,0},
			{1.15f, {6,7,0}, {0,3,0}, 0,0,0},
			{1.57f, {-2,0,-3}, {2,1,0}, -12,-38,7},
			{2.63f, {3,0,-1}, {4,0,0}, -30,-62,17},
			{3.7f, {1,0,1}, {1,0,0}, 0,0,0}
		}}},
		{TEXT("D03.Down.Krishna.Promise"), {{
			{.66f, {1,-3,2}, {0,3,0}, -16,-83,24},
			{1.93f, {4,0,2}, {0,1,0}, -14,-79,22},
			{2.69f, {-2,0,0}, {1,-3,0}, -35,-58,3},
			{3.17f, {3,0,0}, {4,-5,1}, -44,-47,-9},
			{4.2f, {1,0,0}, {1,-1,0}, -4,-19,0},
			{5.8f, {2,-6,-2}, {0,0,0}, 0,0,0}
		}}},
		{TEXT("D03.Down.Arjuna.Promise"), {{
			{.34f, {11,0,0}, {3,0,0}, 0,0,0},
			{.88f, {1,-1,1}, {1,0,0}, -13,-70,21},
			{1.7f, {-2,1,0}, {2,-4,1}, -32,-49,-6},
			{2.7f, {1,12,0}, {0,6,0}, 0,0,0}
		}}},
		{TEXT("D03.Down.Krishna.Back"), {{
			{.52f, {0,21,0}, {1,7,0}, -14,-35,12},
			{1.07f, {-1,2,-4}, {0,5,0}, -8,-27,9},
			{1.65f, {4,-3,1}, {1,1,0}, 0,0,0}
		}}}
	};
	Gesture = Clips.Find(Line);
	GestureStart = Sway;
}

void AKuruFigure::ApplyGesture(TMap<FName, FVector>& Bones) const
{
	const float Time = Sway - GestureStart;
	FKuruGesture::FKeyframe Prev{0, FVector::ZeroVector, FVector::ZeroVector, 0,0,0};
	for (const auto& Next : Gesture->Keys)
	{
		if (Time > Next.At) { Prev = Next; continue; }
		const float T = FMath::SmoothStep(Prev.At, Next.At, Time);
		Bones.FindOrAdd("head", FVector::ZeroVector) += FMath::Lerp(Prev.Head, Next.Head, T);
		Bones["spine_03"] += FMath::Lerp(Prev.Chest, Next.Chest, T);
		Bones["upperarm_l"].X += FMath::Lerp(Prev.Shoulder, Next.Shoulder, T);
		Bones["lowerarm_l"].X += FMath::Lerp(Prev.Elbow, Next.Elbow, T);
		Bones.FindOrAdd("hand_l", FVector::ZeroVector).Z += FMath::Lerp(Prev.Turn, Next.Turn, T);
		break;
	}
}
