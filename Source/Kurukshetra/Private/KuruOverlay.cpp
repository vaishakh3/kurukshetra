#include "KuruOverlay.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Colors/SColorBlock.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor Ink = FColor(11, 10, 9);
	const FLinearColor Bone = FColor(236, 227, 207);
	const FLinearColor Ash = FColor(163, 154, 136);
	const FLinearColor Ver = FColor(224, 67, 27);
	const FLinearColor Panel(Ink.R, Ink.G, Ink.B, 0.86f);

	FSlateFontInfo Serif(float Size) { return FSlateFontInfo(FPaths::ProjectContentDir() / TEXT("Kurukshetra/Fonts/Eczar.ttf"), Size); }
	FSlateFontInfo Label(float Size, int32 Spacing = 160) { FSlateFontInfo F(FPaths::ProjectContentDir() / TEXT("Kurukshetra/Fonts/AnekLatin.ttf"), Size); F.LetterSpacing = Spacing; return F; }
	const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("GenericWhiteBox"); }

	// A flat panel hung from a rule: the rule is the top edge, in bone or vermilion.
	TSharedRef<SWidget> Hung(const TSharedRef<SWidget>& Content, const FLinearColor& Rule = Bone, const FMargin& Pad = FMargin(26, 10, 26, 16))
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(2)[SNew(SColorBlock).Color(Rule)]]
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Panel).Padding(Pad)[Content]];
	}
}

void SKuruOverlay::Construct(const FArguments& Args)
{
	SetVisibility(EVisibility::HitTestInvisible);
	ChildSlot
	[
		// sizes are authored for a 720-line screen
		SNew(SDPIScaler).DPIScale_Lambda([this] { return FMath::Max(0.5f, GetTickSpaceGeometry().GetLocalSize().Y / 720.f) * Scale; })
		[
		SNew(SOverlay)
		// A small rule under the cloth fills as the player holds their gaze.
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SAssignNew(GazeRule, SBox).WidthOverride(54).HeightOverride(5).Visibility(EVisibility::Collapsed)
			[
				SNew(SBorder).BorderImage(White()).BorderBackgroundColor(Panel).Padding(1)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[SNew(SColorBlock).Color(Bone)]
					+ SOverlay::Slot().HAlign(HAlign_Left)
					[
						SAssignNew(GazeFill, SBox)[SNew(SColorBlock).Color(Ver)]
					]
				]
			]
		]
		// objective, top left
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(28, 26)
		[
			SAssignNew(ObjectiveBox, SBox).MinDesiredWidth(260).MaxDesiredWidth(430)
			[
				Hung(SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[SAssignNew(ObjectiveHeading, STextBlock).ColorAndOpacity(Ver)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)[SAssignNew(Objective, STextBlock).Font(Serif(15)).ColorAndOpacity(Bone).AutoWrapText(true)],
					Bone, FMargin(16, 8, 16, 10))
			]
		]
		// save notice, top centre
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 18)
		[
			SAssignNew(ToastBox, SBox)[Hung(SAssignNew(Toast, STextBlock).Font(Label(10, 200)).ColorAndOpacity(Bone), Ver, FMargin(18, 6, 18, 7))]
		]
		// sound captions, top right
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(18, 18)
		[
			SAssignNew(CaptionBox, SBox)[Hung(SAssignNew(Caption, STextBlock).Font(Label(14, 60)).ColorAndOpacity(Bone), Ver, FMargin(16, 6, 16, 7))]
		]
		// fade
		+ SOverlay::Slot()
		[
			SNew(SColorBlock).Color_Lambda([this] { return FLinearColor(Ink.R, Ink.G, Ink.B, Fade); }).Visibility_Lambda([this] { return Fade > 0.001f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		]
		+ SOverlay::Slot()
		[
			SNew(SColorBlock).Color(FLinearColor(Ink.R, Ink.G, Ink.B, .64f))
			.Visibility_Lambda([this] { return CardBox.IsValid() && CardBox->GetVisibility().IsVisible() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		]
		// Centre the title in the space above the menu, including continued and kept games.
		+ SOverlay::Slot().Padding(0, 0, 0, 30)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().FillHeight(1).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				// The spacer must still take the free height when the card is collapsed.
				SNew(SBox)
				[
					SAssignNew(CardBox, SBox).MinDesiredWidth(560)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SAssignNew(CardLabel, STextBlock).Font(Label(12, 320)).ColorAndOpacity(Ver)]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[SNew(SBox).HeightOverride(3)[SNew(SColorBlock).Color(Bone)]]
						+ SVerticalBox::Slot().AutoHeight()[SAssignNew(CardTitle, STextBlock).Font(Serif(46)).ColorAndOpacity(Bone)]
						+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)[SAssignNew(CardLine, STextBlock).Font(Serif(16)).ColorAndOpacity(Ash)]
					]
				]
			]
			// prompt, choices and subtitle stack up from the bottom
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 14)
			[
				SAssignNew(PromptBox, SBox)[Hung(SAssignNew(Prompt, STextBlock).WrapTextAt(860).Justification(ETextJustify::Center).ColorAndOpacity(Bone), Ver, FMargin(18, 7, 18, 8))]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 14)
			[
				SAssignNew(ChoiceBox, SBox).MinDesiredWidth(560).MaxDesiredWidth(760)
				[
					Hung(SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SAssignNew(Question, STextBlock).Font(Label(10, 220)).ColorAndOpacity(Ver)]
						+ SVerticalBox::Slot().AutoHeight()[SAssignNew(ChoiceList, SVerticalBox)],
						Bone, FMargin(0, 8, 0, 4))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SAssignNew(SubBox, SBox).MinDesiredWidth(525).MaxDesiredWidth(840)
				[
					Hung(SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SAssignNew(WhoDeva, STextBlock).Font(Serif(12)).ColorAndOpacity(Bone)]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6,0)[SAssignNew(Who, STextBlock).Font(Label(10, 140)).ColorAndOpacity(Ver)]
							+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center).Padding(8,0)[SAssignNew(SubSrc, STextBlock).Font(Label(8, 50)).ColorAndOpacity(Ash).AutoWrapText(true)]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16,0,0,0)[SAssignNew(SubAdv, STextBlock).Font(Label(9, 100)).ColorAndOpacity(Ash)]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)[SAssignNew(SubText, STextBlock).Font(Serif(16)).ColorAndOpacity(Bone)
							.WrapTextAt_Lambda([this] {
								const FVector2D Size = GetTickSpaceGeometry().GetLocalSize();
								return FMath::Clamp(float(Size.X / (FMath::Max(.5, Size.Y / 720.) * Scale)) - 90.f, 360.f, 794.f);
							})],
						Ver, FMargin(17,5,17,8))
				]
			]
		]
		// build notice, bottom right
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(18, 12)
		[
			SNew(STextBlock).Visibility(FParse::Param(FCommandLine::Get(), TEXT("KuruBuildLabel")) ? EVisibility::HitTestInvisible : EVisibility::Collapsed).Text(FText::FromString(TEXT("UNREAL BUILD · DAYS 1 TO 18 AND AFTER · IN PROGRESS"))).Font(Label(8, 200)).ColorAndOpacity(FLinearColor(Ash.R, Ash.G, Ash.B, 0.8f))
		]
		// the held game: a dark wash, and two lines hung from one rule
		+ SOverlay::Slot()
		[
			SAssignNew(PauseBox, SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(Ink.R, Ink.G, Ink.B, 0.72f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).MinDesiredWidth(420)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[SAssignNew(PauseHead, STextBlock).Text(FText::FromString(TEXT("THE TELLING IS HELD"))).Font(Label(11, 320)).ColorAndOpacity(Ver)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)[SNew(SBox).HeightOverride(3)[SNew(SColorBlock).Color(Bone)]]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)[SAssignNew(PauseA, STextBlock).Text(FText::FromString(TEXT("१   Go on"))).Font(Serif(22))]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)[SAssignNew(PauseK, STextBlock).Text(FText::FromString(TEXT("२   Keep this scene"))).Font(Serif(22))]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)[SAssignNew(PauseC, STextBlock).Text(FText::FromString(TEXT("३   Keys"))).Font(Serif(22))]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)[SAssignNew(PauseB, STextBlock).Text(FText::FromString(TEXT("४   Leave. The last scene reached is kept"))).Font(Serif(22))]
					+ SVerticalBox::Slot().AutoHeight()[SAssignNew(PauseList, SVerticalBox)]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)[SAssignNew(PauseKeys, STextBlock).AutoWrapText(true).Font(Label(8, 180)).ColorAndOpacity(Ash)]
				]
			]
		]
		]
	];
	SetSubtitle(TEXT(""), TEXT(""), TEXT(""), TEXT(""), TEXT(""));
	SetChoices(TEXT(""), {}, 0);
	SetObjective(TEXT("")); SetPrompt(TEXT("")); SetCard(TEXT(""), TEXT(""), TEXT("")); SetToast(TEXT("")); SetCaption(TEXT("")); SetPause(false, 0);
}

static EVisibility Shown(bool b) { return b ? EVisibility::HitTestInvisible : EVisibility::Collapsed; }
static void Put(const TSharedPtr<STextBlock>& T, const FString& S) { T->SetText(FText::FromString(S)); T->SetVisibility(Shown(!S.IsEmpty())); }

void SKuruOverlay::SetTypography(float InScale, bool bHindi, const FString& Heading)
{
	Scale = InScale;
	// Anek Latin has no Devanagari glyphs. Do not track conjuncts apart.
	auto Face = [bHindi](float Size, int32 Spacing)
	{
		return bHindi ? Serif(Size + 2.f) : Label(Size, Spacing);
	};
	ObjectiveHeading->SetFont(Face(9, 220));
	Put(ObjectiveHeading, Heading.ToUpper());
	Toast->SetFont(Face(10, 200));
	Caption->SetFont(Face(14, 60));
	CardLabel->SetFont(Face(12, 320));
	Prompt->SetFont(Face(11, 180));
	Question->SetFont(Face(10, 220));
	Who->SetFont(Face(11, 140));
	SubSrc->SetFont(Face(9, 50));
	SubAdv->SetFont(Face(10, 100));
	PauseHead->SetFont(Face(11, 320));
	PauseKeys->SetFont(Face(8, 180));
}

void SKuruOverlay::SetSubtitle(const FString& InWho, const FString& InDeva, const FString& Text, const FString& Source, const FString& Advance)
{
	RawAdvance = Advance;
	Put(Who, InWho.ToUpper()); Put(WhoDeva, InDeva); Put(SubText, Text); Put(SubSrc, Source.ToUpper()); Put(SubAdv, ActionLabel(Advance));
	SubBox->SetVisibility(Shown(!Text.IsEmpty()));
	RefreshObjective();
}

void SKuruOverlay::SetChoices(const FString& InQuestion, const TArray<FString>& Options, int32 Selected)
{
	const float RowPad = Options.Num() > 8 ? 1.5f : Options.Num() >= 6 ? 4.f : 9.f;
	ChoiceList->ClearChildren();
	Question->SetText(FText::FromString(InQuestion.ToUpper()));
	Question->SetVisibility(Shown(!InQuestion.IsEmpty()));
	Question->SetMargin(FMargin(26, 0, 26, 6));
	for (int32 i = 0; i < Options.Num(); ++i)
	{
		const bool bSel = i == Selected;
		FString Number = FString::FromInt(i + 1);
		for (TCHAR& Digit : Number) Digit += TEXT('०') - TEXT('0');
		ChoiceList->AddSlot().AutoHeight()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(1).Visibility(Shown(i > 0))[SNew(SColorBlock).Color(FLinearColor(Bone.R, Bone.G, Bone.B, 0.22f))]]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBorder).BorderImage(White()).BorderBackgroundColor(bSel ? FLinearColor(Ver.R, Ver.G, Ver.B, 0.16f) : FLinearColor::Transparent).Padding(FMargin(26, RowPad))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0, 0, 16, 0)[SNew(SBox).MinDesiredWidth(Options.Num() > 9 ? 28.f : 14.f)[SNew(STextBlock).Text(FText::FromString(Number)).Font(Serif(16)).ColorAndOpacity(Ver)]]
					+ SHorizontalBox::Slot().FillWidth(1)[SNew(STextBlock).Text(FText::FromString(Options[i])).Font(Serif(16)).ColorAndOpacity(bSel ? Bone : FLinearColor(Bone.R, Bone.G, Bone.B, 0.78f)).AutoWrapText(true)]
				]
			]
		];
	}
	ChoiceBox->SetVisibility(Shown(Options.Num() > 0));
	RefreshObjective();
}

void SKuruOverlay::SetObjective(const FString& Text) { Put(Objective, Text); RefreshObjective(); }
void SKuruOverlay::RefreshObjective()
{
	ObjectiveBox->SetVisibility(Shown(!Objective->GetText().IsEmpty() &&
		!SubBox->GetVisibility().IsVisible() && !ChoiceBox->GetVisibility().IsVisible()));
}
FString SKuruOverlay::ActionLabel(const FString& Text) const
{
	return (Text.StartsWith(TEXT("E · ")) ? ActKey + Text.Mid(1) : Text).ToUpper();
}

void SKuruOverlay::SetActKey(const FString& Key)
{
	ActKey = Key;
	Put(Prompt, ActionLabel(RawPrompt));
	Put(SubAdv, ActionLabel(RawAdvance));
}

void SKuruOverlay::SetGazeProgress(float Progress, FVector2D ScreenFraction)
{
	GazeRule->SetVisibility(Shown(Progress > 0.f));
	if (Progress <= 0.f) return;
	const FVector2D Size = GetTickSpaceGeometry().GetLocalSize();
	const double Dpi = FMath::Max(.5, Size.Y / 720.) * Scale;
	const FVector2D Centre = (ScreenFraction - FVector2D(.5, .5)) * Size / Dpi;
	GazeRule->SetRenderTransform(FSlateRenderTransform(FVector2f(Centre.X, Centre.Y + 32.f)));
	GazeFill->SetWidthOverride(52.f * FMath::Clamp(Progress, 0.f, 1.f));
}

void SKuruOverlay::SetPrompt(const FString& In)
{
	RawPrompt = In;
	Put(Prompt, ActionLabel(In));
	PromptBox->SetVisibility(Shown(!In.IsEmpty()));
}
void SKuruOverlay::SetPause(bool bOn, int32 Selected, const FString& A, const FString& K, const FString& B, const FString& Head, const FString& Keys, const FString& C)
{
	if (!A.IsEmpty()) PauseA->SetText(FText::FromString(TEXT("१   ") + A)); if (!K.IsEmpty()) PauseK->SetText(FText::FromString(TEXT("२   ") + K)); if (!B.IsEmpty()) PauseB->SetText(FText::FromString(TEXT("४   ") + B)); if (!C.IsEmpty()) PauseC->SetText(FText::FromString(TEXT("३   ") + C)); if (!Head.IsEmpty()) PauseHead->SetText(FText::FromString(Head)); if (!Keys.IsEmpty()) PauseKeys->SetText(FText::FromString(Keys));
	PauseK->SetColorAndOpacity(Selected == 1 ? Bone : FLinearColor(Bone.R, Bone.G, Bone.B, 0.45f));
	PauseBox->SetVisibility(Shown(bOn));
	PauseA->SetColorAndOpacity(Selected == 0 ? Bone : FLinearColor(Bone.R, Bone.G, Bone.B, 0.45f)); PauseC->SetColorAndOpacity(Selected == 2 ? Bone : FLinearColor(Bone.R, Bone.G, Bone.B, 0.45f)); PauseB->SetColorAndOpacity(Selected == 3 ? Bone : FLinearColor(Bone.R, Bone.G, Bone.B, 0.45f));
}
void SKuruOverlay::SetToast(const FString& Text) { Put(Toast, Text.ToUpper()); ToastBox->SetVisibility(Shown(!Text.IsEmpty())); }
void SKuruOverlay::SetCard(const FString& InLabel, const FString& Title, const FString& Line)
{
	Put(CardLabel, InLabel.ToUpper()); Put(CardTitle, Title); Put(CardLine, Line);
	CardBox->SetVisibility(Shown(!Title.IsEmpty()));
}

void SKuruOverlay::SetPauseRows(const TArray<FString>& Rows, int32 Selected)
{
	const bool bList = Rows.Num() > 0;
	for (const TSharedPtr<STextBlock>& T : { PauseA, PauseK, PauseC, PauseB }) T->SetVisibility(bList ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
	while (PauseRows.Num() < Rows.Num()) { TSharedPtr<STextBlock> T; PauseList->AddSlot().AutoHeight().Padding(0, 1)[SAssignNew(T, STextBlock).Font(Serif(16))]; PauseRows.Add(T); }
	for (int32 i = 0; i < PauseRows.Num(); ++i)
	{
		PauseRows[i]->SetVisibility(i < Rows.Num() ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
		if (i < Rows.Num()) { PauseRows[i]->SetText(FText::FromString(Rows[i])); PauseRows[i]->SetColorAndOpacity(i == Selected ? Bone : FLinearColor(Bone.R, Bone.G, Bone.B, 0.45f)); }
	}
}
void SKuruOverlay::SetCaption(const FString& Text) { Put(Caption, Text); CaptionBox->SetVisibility(Shown(!Text.IsEmpty())); }
