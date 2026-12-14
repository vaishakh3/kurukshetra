// The interface, in the same style as the browser build: every block of text hangs from one
// horizontal rule. Lamp-black, bone and a single vermilion accent; Eczar for reading, Anek for labels.
#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class STextBlock;
class SBox;
class SVerticalBox;
class SBorder;

class SKuruOverlay : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKuruOverlay) {}
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);

	void SetSubtitle(const FString& Who, const FString& WhoDeva, const FString& Text, const FString& Source, const FString& Advance);
	void SetChoices(const FString& Question, const TArray<FString>& Options, int32 Selected);
	void SetObjective(const FString& Text);
	void SetPrompt(const FString& Text);
	void SetGazeProgress(float Progress, FVector2D ScreenFraction = FVector2D::ZeroVector);
	void SetActKey(const FString& Key);
	void SetCard(const FString& Label, const FString& Title, const FString& Line);
	void SetToast(const FString& Text);
	void SetCaption(const FString& Text);   // a sound named in words, top right
	void SetPause(bool bOn, int32 Selected, const FString& A = FString(), const FString& K = FString(), const FString& B = FString(), const FString& Head = FString(), const FString& Keys = FString(), const FString& C = FString());
	void SetPauseRows(const TArray<FString>& Rows, int32 Selected);
	void SetFade(float Alpha) { Fade = Alpha; }
	void SetTypography(float InScale, bool bHindi, const FString& Heading);

private:
	void RefreshObjective();
	TSharedPtr<STextBlock> ObjectiveHeading;
	TSharedPtr<SBox> GazeRule, GazeFill;
	TSharedPtr<STextBlock> Who, WhoDeva, SubText, SubSrc, SubAdv, Objective, Prompt, CardLabel, CardTitle, CardLine, Toast, Question, PauseA, PauseB, PauseK, PauseC, PauseHead, PauseKeys; TArray<TSharedPtr<STextBlock>> PauseRows; TSharedPtr<SVerticalBox> PauseList;
	TSharedPtr<SWidget> SubBox, ObjectiveBox, PromptBox, CardBox, ToastBox, ChoiceBox, PauseBox, CaptionBox; TSharedPtr<STextBlock> Caption;
	TSharedPtr<SVerticalBox> ChoiceList;
	float Fade = 0.f, Scale = 1.f;
	FString ActKey = TEXT("E"), RawPrompt, RawAdvance;
	FString ActionLabel(const FString& Text) const;
};
