// Browser bridge: exposes the same KurukshetraCore authority to JavaScript. Values cross as JSON strings.
#include <emscripten/bind.h>
#include <fstream>
#include <memory>
#include <sstream>
#include "kuru/Campaign.h"
#include "kuru/Companion.h"
#include "kuru/Exchange.h"
#include "kuru/Recognition.h"
#include "kuru/Save.h"

using namespace kuru;
namespace {
Content gContent;
Knowledge gKnowledge;
CampaignState gState;
std::unique_ptr<Director> gDirector;
std::unique_ptr<SaveStore> gSaves;
std::unique_ptr<Exchange> gExchange;
std::unique_ptr<CompanionChannel> gKrishna;
RecognitionSelector gSelector;
Verdict gNextVerdict;

std::string Slurp(const std::string& p) { std::ifstream f(p); std::stringstream s; s << f.rdbuf(); return s.str(); }

std::string Init() {
    std::string err;
    if (!gContent.LoadDirectory("/content/Chapters", err)) return err;
    if (!gKnowledge.Load(Json::parse(Slurp("/content/Knowledge/people.json")), err)) return err;
    gSaves = std::make_unique<SaveStore>("/saves");
    gDirector = std::make_unique<Director>(gContent, gState);
    gKrishna = std::make_unique<CompanionChannel>("krishna", [](const Request&) { return gNextVerdict; });
    return "";
}
std::string NewGame(const std::string& chapter) {
    gState = CampaignState{}; gState.contentVersion = gContent.version;
    std::string err; gDirector->StartChapter(chapter, err); return err;
}
std::string State() { return ToJson(gState).dump(); }
std::string Beat() {
    Json j = Json::object();
    j["chapter"] = gState.chapterId; j["beat"] = gState.beatId; j["finished"] = gDirector->ChapterFinished();
    if (const BeatDef* b = gDirector->Beat()) {
        j["objective"] = b->objectiveKey; j["fallback"] = b->fallbackKey; j["verbs"] = b->verbs; j["placeholder"] = b->placeholder;
        j["skip"] = b->skipCompletion; j["skipSummary"] = b->skipSummaryKey; j["saveAnchor"] = b->saveAnchor;
        Json av = Json::array();
        for (const Completion* c : gDirector->Available()) av.push_back(c->id);
        j["available"] = av;
    }
    return j.dump();
}
int Complete(const std::string& id) { return static_cast<int>(gDirector->Complete(id)); }
int Skip() { return static_cast<int>(gDirector->Skip()); }
std::string Advance() { std::string e; gDirector->Advance(e); return e; }
bool Check(const std::string& exprJson) { return Evaluate(Json::parse(exprJson), gState); }

std::string Autosave() { std::string e; std::string slot = gSaves->Autosave(gState, e); return e.empty() ? slot : "!" + e; }
std::string SaveSlot(const std::string& slot) { std::string e; gSaves->Save(slot, gState, e); return e; }
std::string LoadSlot(const std::string& slot) {
    LoadResult r = slot.empty() ? gSaves->LoadLatest() : gSaves->Load(slot);
    if (r.Usable()) gState = r.state;
    return ToString(r.status);
}
std::string ListSaves() {
    Json a = Json::array();
    for (const SlotInfo& s : gSaves->List())
        a.push_back({{"slot", s.slot}, {"status", ToString(s.status)}, {"chapter", s.chapterId}, {"checkpoint", s.checkpointId}, {"day", s.day}, {"sequence", s.sequence}});
    return a.dump();
}

std::string LabelFor(const std::string& person) {
    Label l = gKnowledge.Resolve(gState.viewpoint.empty() ? "arjuna" : gState.viewpoint, person, gState);
    return Json({{"key", l.key}, {"kind", l.kind}}).dump();
}
std::vector<Candidate> Candidates(const std::string& json) {
    std::vector<Candidate> v;
    for (const Json& c : Json::parse(json)) v.push_back({c.at("id").get<std::string>(), c.value("angle", 0.f), c.value("distance", 0.f), c.value("los", true)});
    return v;
}
std::string LookUpdate(float dt, const std::string& candidates) {
    std::string sel = gSelector.Update(dt, Candidates(candidates));
    return Json({{"selected", sel}, {"dwell", gSelector.Dwell() / gSelector.Config().recogniseDwellSec}, {"recognised", gSelector.ConsumeRecognised()}}).dump();
}
std::string LookCycle(const std::string& candidates, int dir) { return gSelector.Cycle(Candidates(candidates), dir); }
void LookRelease() { gSelector.Release(); }

Answer AnswerFrom(const std::string& s) { return s == "brace" ? Answer::Brace : s == "evade" ? Answer::Evade : s == "act" ? Answer::Act : s == "call" ? Answer::Call : Answer::None; }
void ExchangeStart(const std::string& patternJson, int assist, bool firstLesson) {
    std::vector<RivalIntent> p;
    for (const Json& j : Json::parse(patternJson)) {
        RivalIntent r; r.cue = j.value("cue", ""); r.answer = AnswerFrom(j.value("answer", "brace")); r.partial = AnswerFrom(j.value("partial", ""));
        r.anticipationMs = j.value("anticipationMs", 900.f); p.push_back(r);
    }
    gExchange = std::make_unique<Exchange>(p, ExchangeTuning::For(static_cast<Assist>(assist), firstLesson));
    gExchange->Start();
}
void ExchangeAssist(int assist, bool firstLesson) { if (gExchange) gExchange->SetTuning(ExchangeTuning::For(static_cast<Assist>(assist), firstLesson)); }
void ExchangePress(const std::string& a) { if (gExchange) gExchange->Press(AnswerFrom(a)); }
bool ExchangeStillness() { return gExchange && gExchange->SpendStillness(); }
std::string ExchangeTick(float dtMs) {
    if (!gExchange) return "{}";
    gExchange->Tick(dtMs);
    static const char* kinds[] = {"cue", "window", "graded", "staggered", "recovered", "stillness", "finished"};
    static const char* grades[] = {"clean", "imperfect", "missed"};
    static const char* phases[] = {"idle", "anticipation", "response", "resolution", "recovery", "staggered", "finished"};
    Json ev = Json::array();
    for (const ExchangeEvent& e : gExchange->DrainEvents()) ev.push_back({{"kind", kinds[e.kind]}, {"beat", e.beat}, {"grade", grades[static_cast<int>(e.grade)]}});
    return Json({{"phase", phases[static_cast<int>(gExchange->CurrentPhase())]}, {"beat", gExchange->Beat()}, {"composure", gExchange->Composure()},
                 {"stillness", gExchange->StillnessReady()}, {"skipOffered", gExchange->SkipOffered()}, {"finished", gExchange->Finished()},
                 {"clean", gExchange->CleanCount()}, {"staggers", gExchange->Staggers()}, {"events", ev}}).dump();
}

std::string RequestJson(const Request* r) {
    if (!r) return "null";
    return Json({{"id", r->id}, {"intent", ToString(r->intent)}, {"target", r->target}, {"state", ToString(r->state)}, {"reason", r->reason}}).dump();
}
// verdict: 0 accept, 1 defer, 2 refuse (decided by the world: crowd ahead, horses cannot cross, ...)
std::string CompanionIssue(int intent, const std::string& target, double now, int verdict, const std::string& reason) {
    gNextVerdict.kind = static_cast<Verdict::Kind>(verdict); gNextVerdict.reason = reason;
    int id = gKrishna->Issue("arjuna", static_cast<Intent>(intent), target, now);
    return RequestJson(gKrishna->Find(id));
}
std::string CompanionTick(double now, int verdict, const std::string& reason) {
    gNextVerdict.kind = static_cast<Verdict::Kind>(verdict); gNextVerdict.reason = reason;
    gKrishna->Tick(now); return RequestJson(gKrishna->Active());
}
bool CompanionProgress(int id) { return gKrishna->BeginProgress(id); }
bool CompanionComplete(int id) { return gKrishna->Complete(id); }
bool CompanionFail(int id, const std::string& reason) { return gKrishna->Fail(id, reason); }
std::string CompanionFind(int id) { return RequestJson(gKrishna->Find(id)); }
void CompanionSilent(const std::string& reason) { if (reason.empty()) gKrishna->ClearSilent(); else gKrishna->SetSilent(reason); }
void CompanionScripted(bool on) { if (on) gKrishna->BeginScripted(); else gKrishna->EndScripted(); }
bool CompanionMaySpeak(const std::string& key, double now) { return gKrishna->MaySpeak(key, now); }
}  // namespace

EMSCRIPTEN_BINDINGS(kuru) {
    using emscripten::function;
    function("init", &Init); function("newGame", &NewGame); function("state", &State); function("beat", &Beat);
    function("complete", &Complete); function("skip", &Skip); function("advance", &Advance); function("check", &Check);
    function("autosave", &Autosave); function("saveSlot", &SaveSlot); function("loadSlot", &LoadSlot); function("listSaves", &ListSaves);
    function("labelFor", &LabelFor); function("lookUpdate", &LookUpdate); function("lookCycle", &LookCycle); function("lookRelease", &LookRelease);
    function("exchangeStart", &ExchangeStart); function("exchangeAssist", &ExchangeAssist); function("exchangePress", &ExchangePress);
    function("exchangeStillness", &ExchangeStillness); function("exchangeTick", &ExchangeTick);
    function("companionIssue", &CompanionIssue); function("companionTick", &CompanionTick); function("companionProgress", &CompanionProgress);
    function("companionComplete", &CompanionComplete); function("companionFail", &CompanionFail); function("companionFind", &CompanionFind);
    function("companionSilent", &CompanionSilent); function("companionScripted", &CompanionScripted); function("companionMaySpeak", &CompanionMaySpeak);
}
