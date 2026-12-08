// Unreal-side face of the engine-free story core (Source/KurukshetraCore). Every story result is
// written by the core; the Unreal runtime only stages scenes and reports completions to it.
#pragma once
#include "CoreMinimal.h"

class FKuruStory
{
public:
	FKuruStory();
	~FKuruStory();
	// Returns an empty string on success, otherwise the reason.
	FString Init(const FString& ContentDir, const FString& SaveDir);
	FString NewGame(const FString& ChapterId);
	FString Chapter() const;
	FString Beat() const;
	FString ChapterTitleKey() const;
	int32 Day() const;
	bool Finished() const;
	TArray<FString> Available() const;
	int32 Complete(const FString& CompletionId);   // kuru::ApplyResult
	FString Advance();
	FString Autosave();
	bool SetLanguage(const FString& Code);   // "en" or "hi"; text only
	FString Dir;
	bool Continue();
	// a day played again: the player's own state as they entered it; saves go to a slot Continue never reads
	bool bReplay = false;
	bool Mark(); bool OpenMark(const FString& ChapterId); bool HasMark(const FString& ChapterId) const;
	bool Keep(int32 Slot);            // manual place 0..2, at the start of the current scene
	bool OpenKept(int32 Slot);
	FString KeptAt(int32 Slot) const; // chapter title in that place, or empty
	FString SavedAt() const;   // title of the chapter the latest save is in, or empty
	bool Has(const FString& Fact) const;
	FString Value(const FString& Key) const;
	// 0 None, 1 Accepted, 2 Entrusted, 3 Deferred, 4 Fulfilled, 5 Failed
	int32 PromiseState(const FString& Id) const;
	FString Text(const FString& Key) const;
	FString SpeakerOf(const FString& Key) const;
	FString SourceOf(const FString& Key) const;
	int32 NumChapters() const;
	int32 NumLines() const;
private:
	struct FImpl;
	TUniquePtr<FImpl> Impl;
};
