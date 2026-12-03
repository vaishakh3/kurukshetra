// Campaign authority: serialisable story state, chapter/beat definitions and the
// director that applies beat completions. No engine headers; the UE runtime module
// wraps this in a GameInstance subsystem.
#pragma once
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "nlohmann/json.hpp"

namespace kuru {

using Json = nlohmann::json;

constexpr int kSchemaVersion = 1;

enum class PromiseState { None, Accepted, Entrusted, Deferred, Fulfilled, Failed };
const char* ToString(PromiseState s);
PromiseState PromiseStateFromString(const std::string& s);

struct Promise {
    PromiseState state = PromiseState::None;
    std::string method;                 // how it was handled ("personally", "entrusted:mitra", ...)
    std::string holder;                 // who currently carries it
    std::set<std::string> knownBy;
    std::set<std::string> witnesses;
    int dayTaken = 0;
    int dayResolved = 0;
};

struct RollEntry {
    std::string status;                 // "present", "lost", "unknown", "unresolved"
    std::string testimony;              // localisation key of what was said about them
    int day = 0;
};

// Semantic facts only. Crowds, transforms and actors are rebuilt from this on load.
struct CampaignState {
    int schemaVersion = kSchemaVersion;
    std::string contentVersion;
    std::string chapterId;
    std::string beatId;
    std::string checkpointId;
    std::string viewpoint;
    int day = 0;
    std::set<std::string> facts;
    std::map<std::string, std::string> values;
    std::map<std::string, Promise> promises;
    std::map<std::string, RollEntry> roll;
    std::map<std::string, std::set<std::string>> recognised;   // viewpoint -> person ids
    std::set<std::string> learnedVerbs;
    std::set<std::string> appliedTransitions;                  // idempotency ledger
    std::vector<std::string> completedChapters;

    bool Has(const std::string& fact) const { return facts.count(fact) != 0; }
};

Json ToJson(const CampaignState& s);
// Throws std::runtime_error on malformed input.
CampaignState StateFromJson(const Json& j);

// Condition language used by preconditions and completion requirements.
//   "Fact.Id"                      fact is set
//   {"all":[...]} {"any":[...]} {"not": x}
//   {"promise":"Id","is":"Accepted"}   {"value":"k","is":"v"}   {"recognised":"person"}
bool Evaluate(const Json& expr, const CampaignState& s);
// Collects every fact / promise id an expression mentions (for the audit).
void CollectRefs(const Json& expr, std::set<std::string>& facts, std::set<std::string>& promises);

struct Completion {
    std::string id;
    Json requires_;                     // null = always
    Json writes;                        // see Director::ApplyWrites
    std::string next;                   // beat id, or "@end" to finish the chapter
    bool optionalPath = false;
};

struct BeatDef {
    std::string id;
    std::string perspective;
    Json precondition;
    std::string objectiveKey;
    std::vector<std::string> verbs;
    std::vector<Completion> completions;
    std::string saveAnchor;
    std::vector<std::string> fixedFacts;
    std::string fallbackKey;
    std::string skipCompletion;         // completion used when a viewed scene is skipped
    std::string skipSummaryKey;
    bool placeholder = false;           // production flag: not at Day 1 standard
};

struct ChapterDef {
    std::string id;
    int order = 0;                      // 1..18 for days; 141 = Day 14 night; 190 = aftermath
    int day = 0;
    std::string titleKey;
    std::string timeBlock;
    std::string perspective;
    std::string map;
    std::string lighting;
    std::string uniqueRule;
    std::string startBeat;
    std::string next;                   // chapter id or "@credits"
    std::vector<std::string> entersWith;   // facts required on entry
    std::vector<std::string> sourceLedger;
    std::vector<BeatDef> beats;

    const BeatDef* FindBeat(const std::string& id) const;
};

ChapterDef ChapterFromJson(const Json& j);

class Content {
public:
    void AddChapter(ChapterDef c);
    // Loads every *.json in dir. Returns false and fills error on failure.
    bool LoadDirectory(const std::string& dir, std::string& error);
    const ChapterDef* Find(const std::string& id) const;
    const std::vector<ChapterDef>& Chapters() const { return chapters_; }
    std::string version = "dev";
private:
    std::vector<ChapterDef> chapters_;
};

enum class ApplyResult { Applied, AlreadyApplied, NotAvailable, UnknownBeat, UnknownCompletion };

class Director {
public:
    Director(const Content& content, CampaignState& state) : content_(content), state_(state) {}

    bool StartChapter(const std::string& chapterId, std::string& error);
    const ChapterDef* Chapter() const { return content_.Find(state_.chapterId); }
    const BeatDef* Beat() const;
    std::vector<const Completion*> Available() const;
    // Completes the current beat. Each (chapter, beat, completion) can only write once,
    // so a skip, an interrupted save or a retry never awards the same result twice.
    ApplyResult Complete(const std::string& completionId);
    ApplyResult Skip();
    bool ChapterFinished() const { return state_.beatId == "@end"; }
    // Moves to the chapter's declared next destination. Returns false at credits.
    bool Advance(std::string& error);

    static void ApplyWrites(const Json& writes, CampaignState& s);
private:
    const Content& content_;
    CampaignState& state_;
};

} // namespace kuru
