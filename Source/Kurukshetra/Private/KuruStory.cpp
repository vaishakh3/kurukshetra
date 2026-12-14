#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include "kuru/Campaign.h"
#include "kuru/Save.h"
#include "KuruStory.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

namespace
{
	std::string S(const FString& In) { return std::string(TCHAR_TO_UTF8(*In)); }
	FString F(const std::string& In) { return FString(UTF8_TO_TCHAR(In.c_str())); }
	bool ReadJson(const std::string& Path, kuru::Json& Out)
	{
		std::ifstream File(Path);
		if (!File) return false;
		try { File >> Out; } catch (...) { return false; }
		return true;
	}
}

struct FKuruStory::FImpl
{
	kuru::Content Content;
	kuru::CampaignState State;
	TUniquePtr<kuru::Director> Director;
	TUniquePtr<kuru::SaveStore> Saves;
	std::map<std::string, std::string> Text, Speaker, Source;
};

FKuruStory::FKuruStory() : Impl(MakeUnique<FImpl>()) {}
FKuruStory::~FKuruStory() {}

FString FKuruStory::Init(const FString& ContentDir, const FString& SaveDir)
{
	std::string Err;
	if (!Impl->Content.LoadDirectory(S(ContentDir / TEXT("Chapters")), Err)) return F(Err);
	Dir = ContentDir;
	if (!SetLanguage(TEXT("en"))) return TEXT("Localization/en.json could not be read");
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(ContentDir / TEXT("Dialogue/*.json")), true, false);
	for (const FString& Name : Files)
	{
		kuru::Json D;
		if (!ReadJson(S(ContentDir / TEXT("Dialogue") / Name), D) || !D.contains("lines")) continue;
		for (const kuru::Json& L : D["lines"])
		{
			const std::string Key = L.value("key", "");
			Impl->Speaker[Key] = L.value("speaker", "");
			if (L.contains("source"))
			{
				const std::string Ref = L.value("source", "");
				Impl->Source[Key] = "Source." + L.value("kind", "") + "." + Ref.substr(0, Ref.find(':'));
			}
		}
	}
	IFileManager::Get().MakeDirectory(*SaveDir, true);
	Impl->Saves = MakeUnique<kuru::SaveStore>(S(SaveDir));
	Impl->Director = MakeUnique<kuru::Director>(Impl->Content, Impl->State);
	return FString();
}

FString FKuruStory::NewGame(const FString& ChapterId)
{
	Impl->State = kuru::CampaignState{};
	Impl->State.contentVersion = Impl->Content.version;
	std::string Err;
	Impl->Director->StartChapter(S(ChapterId), Err);
	return F(Err);
}
// English is always loaded first, so a key the other language lacks still reads
bool FKuruStory::SetLanguage(const FString& Code)
{
	kuru::Json En; if (!ReadJson(S(Dir / TEXT("Localization/en.json")), En)) return false;
	for (auto It = En.begin(); It != En.end(); ++It) if (It.value().is_string()) Impl->Text[It.key()] = It.value().get<std::string>();
	if (Code == TEXT("en")) return true;
	kuru::Json Lo; if (!ReadJson(S(Dir / TEXT("Localization") / (Code + TEXT(".json"))), Lo)) return false;
	for (auto It = Lo.begin(); It != Lo.end(); ++It) if (It.value().is_string()) Impl->Text[It.key()] = It.value().get<std::string>();
	return true;
}
// "Continue": the most recent usable save, manual or automatic
bool FKuruStory::Continue()
{
	kuru::LoadResult R = Impl->Saves->LoadLatest();
	if (!R.Usable() || !Impl->Content.Find(R.state.chapterId)) return false;
	Impl->State = R.state; return true;
}
bool FKuruStory::Keep(int32 Slot) { std::string E; return Impl->Saves->Save(kuru::SaveStore::ManualSlot(Slot + 1), Impl->State, E); }
bool FKuruStory::OpenKept(int32 Slot)
{
	kuru::LoadResult R = Impl->Saves->Load(kuru::SaveStore::ManualSlot(Slot + 1));
	if (!R.Usable() || !Impl->Content.Find(R.state.chapterId)) return false;
	Impl->State = R.state; return true;
}
FString FKuruStory::KeptAt(int32 Slot) const
{
	const kuru::LoadResult R = Impl->Saves->Load(kuru::SaveStore::ManualSlot(Slot + 1)); if (!R.Usable()) return FString();
	const kuru::ChapterDef* C = Impl->Content.Find(R.state.chapterId); return C ? Text(F(C->titleKey)) : FString();
}
FString FKuruStory::SavedAt() const
{
	const kuru::LoadResult R = Impl->Saves->LoadLatest(); if (!R.Usable()) return FString();
	const kuru::ChapterDef* C = Impl->Content.Find(R.state.chapterId); return C ? Text(F(C->titleKey)) : FString();
}
FString FKuruStory::Chapter() const { return F(Impl->State.chapterId); }
FString FKuruStory::Beat() const { return F(Impl->State.beatId); }
FString FKuruStory::ChapterTitleKey() const { const kuru::ChapterDef* C = Impl->Director->Chapter(); return C ? F(C->titleKey) : FString(); }
int32 FKuruStory::Day() const { const kuru::ChapterDef* C = Impl->Director->Chapter(); return C ? C->day : 0; }
bool FKuruStory::Finished() const { return Impl->Director->ChapterFinished(); }
TArray<FString> FKuruStory::Available() const
{
	TArray<FString> Out;
	for (const kuru::Completion* C : Impl->Director->Available()) Out.Add(F(C->id));
	return Out;
}
int32 FKuruStory::Complete(const FString& Id) { return static_cast<int32>(Impl->Director->Complete(S(Id))); }
FString FKuruStory::Advance() { std::string E; Impl->Director->Advance(E); return F(E); }
bool FKuruStory::Mark() { std::string E; return !bReplay && Impl->Saves->Save("start_" + Impl->State.chapterId, Impl->State, E); }
bool FKuruStory::HasMark(const FString& Id) const { const kuru::LoadResult R = Impl->Saves->Load("start_" + S(Id)); return R.Usable() && R.state.chapterId == S(Id); }
bool FKuruStory::OpenMark(const FString& Id)
{
	kuru::LoadResult R = Impl->Saves->Load("start_" + S(Id));
	if (!R.Usable() || R.state.chapterId != S(Id) || !Impl->Content.Find(R.state.chapterId)) return false;
	Impl->State = R.state; return true;
}
FString FKuruStory::Autosave() { std::string E; if (bReplay) { Impl->Saves->SaveReplaySnapshot(Impl->State, E); return E.empty() ? FString(TEXT("replay")) : FString(TEXT("!")) + F(E); } const std::string Slot = Impl->Saves->Autosave(Impl->State, E); return E.empty() ? F(Slot) : FString(TEXT("!")) + F(E); }
bool FKuruStory::Has(const FString& Fact) const { return Impl->State.Has(S(Fact)); }
int32 FKuruStory::PromiseState(const FString& Id) const { auto It = Impl->State.promises.find(S(Id)); return It == Impl->State.promises.end() ? 0 : int32(It->second.state); }
FString FKuruStory::Value(const FString& Key) const { auto It = Impl->State.values.find(S(Key)); return It == Impl->State.values.end() ? FString() : F(It->second); }
FString FKuruStory::Text(const FString& Key) const { auto It = Impl->Text.find(S(Key)); return It == Impl->Text.end() ? Key : F(It->second); }
FString FKuruStory::SpeakerOf(const FString& Key) const { auto It = Impl->Speaker.find(S(Key)); return It == Impl->Speaker.end() ? FString() : F(It->second); }
FString FKuruStory::SourceOf(const FString& Key) const { auto It = Impl->Source.find(S(Key)); return It == Impl->Source.end() ? FString() : Text(F(It->second)); }
int32 FKuruStory::NumChapters() const { return static_cast<int32>(Impl->Content.Chapters().size()); }
int32 FKuruStory::NumLines() const { return static_cast<int32>(Impl->Speaker.size()); }
