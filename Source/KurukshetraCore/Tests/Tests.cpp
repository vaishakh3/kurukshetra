#include <cstdio>
#include <filesystem>
#include <fstream>
#include "kuru/Audit.h"
#include "kuru/Campaign.h"
#include "kuru/Companion.h"
#include "kuru/Exchange.h"
#include "kuru/Recognition.h"
#include "kuru/Save.h"

using namespace kuru;
namespace fs = std::filesystem;

static int g_fail = 0, g_checks = 0;
#define CHECK(x) do { ++g_checks; if (!(x)) { ++g_fail; std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #x); } } while (0)

static Content TinyContent() {
    Json j = Json::parse(R"({
      "id":"T1","order":1,"day":1,"titleKey":"T1.Title","perspective":"arjuna","startBeat":"T1.A","next":"@credits",
      "sourceLedger":["test"],
      "beats":[
        {"id":"T1.A","objective":"T1.A.Obj","saveAnchor":"T1.AfterA","skip":"quiet","skipSummary":"T1.A.Skip",
         "completions":[
           {"id":"promise","writes":{"facts":["Met.Ila"],"promises":[{"id":"Promise.Bells","op":"accept","knownBy":["ila"]}]},"next":"T1.B"},
           {"id":"quiet","writes":{"facts":["Met.Ila"]},"next":"T1.B"}]},
        {"id":"T1.B","precondition":"Met.Ila","fixedFacts":["Fixed.UttaraFalls"],
         "completions":[
           {"id":"personal","requires":{"promise":"Promise.Bells","is":"Accepted"},
            "writes":{"promises":[{"id":"Promise.Bells","op":"fulfil","method":"personally","witnesses":["nanda"]}],
                      "roll":[{"id":"ila.brother","status":"present","testimony":"Roll.Brother.Seen"}]},"next":"@end"},
           {"id":"entrust","requires":{"promise":"Promise.Bells","is":"Accepted"},
            "writes":{"promises":[{"id":"Promise.Bells","op":"entrust","holder":"mitra"}]},"next":"@end"},
           {"id":"none","requires":{"not":{"promise":"Promise.Bells","is":"Accepted"}},"next":"@end"}]}
      ]})");
    Content c;
    c.AddChapter(ChapterFromJson(j));
    return c;
}

static void TestDirector() {
    Content content = TinyContent();
    CampaignState s;
    Director d(content, s);
    std::string err;
    CHECK(d.StartChapter("T1", err));
    CHECK(d.Available().size() == 2);
    CHECK(d.Complete("promise") == ApplyResult::Applied);
    CHECK(s.promises["Promise.Bells"].state == PromiseState::Accepted);
    CHECK(s.promises["Promise.Bells"].dayTaken == 1);
    CHECK(s.checkpointId == "T1.AfterA");
    CHECK(d.Available().size() == 2);                       // personal, entrust; "none" is hidden
    CHECK(d.Complete("none") == ApplyResult::NotAvailable);
    CHECK(d.Complete("personal") == ApplyResult::Applied);
    CHECK(s.promises["Promise.Bells"].state == PromiseState::Fulfilled);
    CHECK(s.promises["Promise.Bells"].witnesses.count("nanda") == 1);
    CHECK(s.Has("Fixed.UttaraFalls"));
    CHECK(s.roll["ila.brother"].status == "present");
    CHECK(d.ChapterFinished());
    CHECK(!d.Advance(err));
    CHECK(s.beatId == "@credits");
    CHECK(s.completedChapters.size() == 1);

    // Replaying a beat after a reload must not write twice.
    CampaignState r;
    Director d2(content, r);
    d2.StartChapter("T1", err);
    d2.Complete("promise");
    r.beatId = "T1.A";                                      // simulate retry from the earlier anchor
    r.promises["Promise.Bells"].witnesses.insert("marker");
    CHECK(d2.Complete("promise") == ApplyResult::AlreadyApplied);
    CHECK(r.promises["Promise.Bells"].witnesses.count("marker") == 1);
    CHECK(r.beatId == "T1.B");

    // Skip uses the declared completion.
    CampaignState k;
    Director d3(content, k);
    d3.StartChapter("T1", err);
    CHECK(d3.Skip() == ApplyResult::Applied);
    CHECK(k.promises.count("Promise.Bells") == 0);
    CHECK(d3.Skip() == ApplyResult::NotAvailable);
    CHECK(d3.Complete("none") == ApplyResult::Applied);
}

static void TestStateRoundTrip() {
    Content content = TinyContent();
    CampaignState s;
    Director d(content, s);
    std::string err;
    d.StartChapter("T1", err);
    d.Complete("promise");
    s.values["Tune.Heard"] = "three-note";
    s.recognised["arjuna"].insert("bhishma");
    CampaignState t = StateFromJson(Json::parse(ToJson(s).dump()));
    CHECK(ToJson(t) == ToJson(s));
    CHECK(Evaluate(Json::parse(R"({"all":["Met.Ila",{"value":"Tune.Heard","is":"three-note"},{"recognised":"bhishma"}]})"), t));
    CHECK(!Evaluate(Json::parse(R"({"recognised":"drona"})"), t));
}

static std::string TempDir(const char* name) {
    fs::path p = fs::temp_directory_path() / (std::string("kuru_test_") + name);
    fs::remove_all(p);
    return p.string();
}

static void Corrupt(const std::string& path) {
    std::fstream f(path, std::ios::in | std::ios::out | std::ios::binary);
    f.seekp(40);
    f.write("XXXXXXXX", 8);
}

static void TestSaves() {
    Content content = TinyContent();
    CampaignState s;
    Director d(content, s);
    std::string err;
    d.StartChapter("T1", err);
    SaveStore store(TempDir("saves"));
    CHECK(store.Load("manual1").status == LoadStatus::Missing);
    CHECK(!store.LoadLatest().Usable());

    CHECK(store.Save("manual1", s, err));
    d.Complete("promise");
    CHECK(store.Save("manual1", s, err));
    LoadResult r = store.Load("manual1");
    CHECK(r.status == LoadStatus::Ok);
    CHECK(r.state.promises["Promise.Bells"].state == PromiseState::Accepted);   // the red thread survives reload

    // Damaged latest save: the previous valid checkpoint is restored, nothing is deleted.
    Corrupt(store.PathFor("manual1"));
    r = store.Load("manual1");
    CHECK(r.status == LoadStatus::RecoveredFromBackup);
    CHECK(r.state.beatId == "T1.A");
    CHECK(fs::exists(store.PathFor("manual1")));

    // Saving over a damaged file must not replace the good backup with the damaged one.
    CHECK(store.Save("manual1", s, err));
    CHECK(store.Load("manual1").status == LoadStatus::Ok);
    Corrupt(store.PathFor("manual1"));
    CHECK(store.Load("manual1").status == LoadStatus::RecoveredFromBackup);

    // Unsupported future version is reported as such and never overwritten by autosave.
    CampaignState future = s;
    future.schemaVersion = kSchemaVersion + 1;
    CHECK(store.Save("auto1", future, err) == false);       // verification refuses to read it back
    {
        // write a future-version file by hand, as a newer build would
        SaveStore other(TempDir("future"));
        CampaignState ok = s;
        other.Save("auto1", ok, err);
        std::ifstream in(other.PathFor("auto1"));
        Json env = Json::parse(in);
        env["schema"] = kSchemaVersion + 5;
        std::ofstream(store.PathFor("auto1")) << env.dump();
    }
    CHECK(store.Load("auto1").status == LoadStatus::NewerVersion);
    for (int i = 0; i < 8; ++i) {                            // rapid repeated saving
        std::string slot = store.Autosave(s, err);
        CHECK(!slot.empty() && slot != "auto1");
    }
    CHECK(store.Load("auto1").status == LoadStatus::NewerVersion);
    CHECK(store.Load("auto0").status == LoadStatus::Ok);
    CHECK(store.Load("auto2").status == LoadStatus::Ok);

    // Continue picks the most recent usable slot.
    d.Complete("personal");
    std::string used = store.Autosave(s, err), latest;
    r = store.LoadLatest(&latest);
    CHECK(r.Usable() && latest == used && r.state.beatId == "@end");

    // Unavailable storage: reported, no crash, nothing lost.
    {
        std::string blocker = TempDir("blocker");
        std::ofstream(blocker) << "file, not a directory";
        SaveStore bad(blocker + "/saves");
        CHECK(!bad.Save("manual1", s, err));
        CHECK(!err.empty());
    }

    // Interrupted write: a stray temp file never shadows the real save.
    std::ofstream(store.PathFor("manual2") + ".tmp") << "{\"magic\":\"KU";
    CHECK(store.Load("manual2").status == LoadStatus::Missing);

    // Replay snapshot is separate from the campaign slots.
    CampaignState replay = s;
    replay.beatId = "T1.A";
    CHECK(store.SaveReplaySnapshot(replay, err));
    CHECK(store.LoadLatest().state.beatId == "@end");

    // Older-format save goes through a registered migration.
    {
        SaveStore old(TempDir("old"));
        CampaignState v = s;
        old.Save("manual1", v, err);
        std::ifstream in(old.PathFor("manual1"));
        Json env = Json::parse(in);
        in.close();
        Json body = Json::parse(env["payload"].get<std::string>());
        body["schemaVersion"] = 0;
        body["flags"] = body["facts"];                       // schema 0 fixture called facts "flags"
        body.erase("facts");
        std::string payload = body.dump();
        SaveStore writer(TempDir("old2"));
        // recompute envelope through the store by round-tripping a migrated state is not possible for
        // schema 0, so build the envelope with the documented CRC.
        unsigned crc = 0xFFFFFFFFu;
        for (unsigned char ch : payload) { crc ^= ch; for (int i = 0; i < 8; ++i) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u))); }
        env["schema"] = 0; env["crc"] = ~crc; env["payload"] = payload;
        std::ofstream(old.PathFor("manual1")) << env.dump();
        CHECK(old.Load("manual1").status == LoadStatus::Corrupt);    // no migration registered yet
        old.RegisterMigration(0, [](const Json& b) { Json o = b; o["facts"] = o["flags"]; o.erase("flags"); return o; });
        LoadResult m = old.Load("manual1");
        CHECK(m.status == LoadStatus::Ok);
        CHECK(m.state.Has("Met.Ila"));
    }
}

static void TestRecognition() {
    Knowledge k;
    std::string err;
    CHECK(k.Load(Json::parse(R"({"people":[
      {"id":"bhishma","labels":{
         "arjuna":[{"key":"Person.Bhishma.Grandfather","kind":"association"},
                   {"key":"Person.Bhishma.Name","kind":"name","requires":"D01.Recognised.Bhishma"}],
         "*":[{"key":"Person.Bhishma.VowKeeper","kind":"association"}]}},
      {"id":"karna","labels":{
         "arjuna":[{"key":"Person.Karna.Name"},
                   {"key":"Person.Karna.Brother","kind":"association","requires":"Know.Arjuna.KarnaKinship"}]}}
    ]})"), err));
    CampaignState s;
    CHECK(k.Resolve("arjuna", "bhishma", s).key == "Person.Bhishma.Grandfather");
    CHECK(k.Resolve("shikhandi", "bhishma", s).key == "Person.Bhishma.VowKeeper");
    CHECK(k.Resolve("arjuna", "karna", s).key == "Person.Karna.Name");            // kinship cannot leak early
    CHECK(k.Resolve("nakula", "karna", s).key == std::string(Knowledge::kUnknownKey));
    s.facts.insert("D01.Recognised.Bhishma");
    CHECK(k.Resolve("arjuna", "bhishma", s).key == "Person.Bhishma.Name");

    RecognitionSelector sel;
    std::vector<Candidate> view{{"bhishma", 6, 200, true}, {"drona", 8, 220, true}};
    CHECK(sel.Update(0.016f, view) == "bhishma");
    // Neighbour slightly closer to centre: no flicker.
    view[0].angleDeg = 8; view[1].angleDeg = 6;
    for (int i = 0; i < 60; ++i) sel.Update(0.016f, view);
    CHECK(sel.Selected() == "bhishma");
    CHECK(sel.ConsumeRecognised());
    CHECK(!sel.ConsumeRecognised());                         // fires once
    // Clearly better for long enough: switches.
    view[0].angleDeg = 15; view[1].angleDeg = 2;
    sel.Update(0.1f, view);
    CHECK(sel.Selected() == "bhishma");
    sel.Update(0.1f, view); sel.Update(0.1f, view);
    CHECK(sel.Selected() == "drona");
    // Brief occlusion keeps the selection, long occlusion drops it.
    view[1].lineOfSight = false; view[0].angleDeg = 30;
    sel.Update(0.3f, view);
    CHECK(sel.Selected() == "drona");
    sel.Update(0.4f, view);
    CHECK(sel.Selected().empty());
    // Accessible cycling ignores aim and holds until released.
    view[1].lineOfSight = true;
    CHECK(sel.Cycle(view, +1) == "bhishma");
    CHECK(sel.Cycle(view, +1) == "drona");
    view[0].angleDeg = 0;
    for (int i = 0; i < 60; ++i) sel.Update(0.016f, view);
    CHECK(sel.Selected() == "drona");
    sel.Release();
    CHECK(sel.Selected().empty());
}

static void TestCompanion() {
    bool pathClear = false;
    CompanionChannel krishna("krishna", [&](const Request& r) {
        if (r.intent == Intent::LetMeDown && r.target == "moving") return Verdict{Verdict::Refuse, "Companion.Reason.TooFast"};
        if (r.intent == Intent::ComeAlongside && !pathClear) return Verdict{Verdict::Defer, "Companion.Reason.CrowdAhead"};
        return Verdict{};
    });
    int a = krishna.Issue("arjuna", Intent::ComeAlongside, "standard.bhishma", 0.0);
    CHECK(krishna.Find(a)->state == RequestState::Deferred);
    CHECK(krishna.Find(a)->reason == "Companion.Reason.CrowdAhead");
    pathClear = true;
    krishna.Tick(1.0);
    CHECK(krishna.Find(a)->state == RequestState::Accepted);
    CHECK(krishna.BeginProgress(a));
    int b = krishna.Issue("arjuna", Intent::HoldHere, "", 2.0);
    CHECK(krishna.Find(a)->state == RequestState::Superseded);
    CHECK(krishna.Find(b)->state == RequestState::Accepted);
    CHECK(krishna.Complete(b));
    CHECK(!krishna.Complete(b));
    int c = krishna.Issue("arjuna", Intent::LetMeDown, "moving", 3.0);
    CHECK(krishna.Find(c)->state == RequestState::Failed && krishna.Find(c)->reason == "Companion.Reason.TooFast");

    pathClear = false;
    int e = krishna.Issue("arjuna", Intent::ComeAlongside, "x", 10.0, 5.0);
    krishna.Tick(16.0);
    CHECK(krishna.Find(e)->state == RequestState::Failed && krishna.Find(e)->reason == "Companion.Reason.Expired");

    // A scene takes the companion and returns authority exactly once.
    int f = krishna.Issue("arjuna", Intent::HoldHere, "", 20.0);
    krishna.BeginScripted();
    CHECK(krishna.Find(f)->state == RequestState::Failed);
    int g = krishna.Issue("arjuna", Intent::HoldHere, "", 21.0);
    CHECK(krishna.Find(g)->reason == "Companion.Reason.InScene");
    CHECK(krishna.EndScripted());
    CHECK(!krishna.EndScripted());

    // Day 18: the ordinary call is met with silence that belongs to the story.
    krishna.SetSilent("Companion.Reason.NoOneAnswers");
    int h = krishna.Issue("arjuna", Intent::BringMeBack, "", 30.0);
    CHECK(krishna.Find(h)->state == RequestState::Failed && krishna.Find(h)->reason == "Companion.Reason.NoOneAnswers");
    CHECK(krishna.Active() == nullptr);

    CHECK(krishna.MaySpeak("Krishna.Ack.Alongside", 0));
    CHECK(!krishna.MaySpeak("Krishna.Ack.Alongside", 5));
    CHECK(krishna.MaySpeak("Krishna.Ack.Alongside", 25));
}

static std::vector<RivalIntent> Pattern() {
    return {{"cue.high", Answer::Brace, Answer::Evade, 900}, {"cue.sweep", Answer::Evade, Answer::Brace, 900},
            {"cue.open", Answer::Act, Answer::None, 900}, {"cue.high", Answer::Brace, Answer::None, 900}};
}

// Plays the pattern at a given frame step, pressing `delay` ms after each window opens.
static Exchange Play(float stepMs, float delayMs, const std::vector<Answer>& answers, ExchangeTuning tuning, int* frames = nullptr) {
    Exchange ex(Pattern(), tuning);
    ex.Start();
    float sinceOpen = -1;
    int guard = 0;
    while (!ex.Finished() && ++guard < 200000) {
        ex.Tick(stepMs);
        for (const auto& ev : ex.DrainEvents()) if (ev.kind == ExchangeEvent::WindowOpened) sinceOpen = 0;
        if (sinceOpen >= 0) {
            if (sinceOpen >= delayMs && ex.CurrentPhase() == Phase::Response) {
                Answer a = ex.Beat() < static_cast<int>(answers.size()) ? answers[ex.Beat()] : Answer::None;
                ex.Press(a);
                sinceOpen = -1;
            } else sinceOpen += stepMs;
        }
    }
    if (frames) *frames = guard;
    return ex;
}

static void TestExchange() {
    const std::vector<Answer> right{Answer::Brace, Answer::Evade, Answer::Act, Answer::Brace};
    ExchangeTuning heroic = ExchangeTuning::For(Assist::Heroic);
    // Same result at 30, 60 and 240 fps, and with a 100 ms hitch-sized step.
    for (float step : {33.333f, 16.667f, 4.1667f, 100.f}) {
        Exchange ex = Play(step, 100, right, heroic);
        CHECK(ex.Finished());
        CHECK(ex.CleanCount() == 4);
        CHECK(ex.Composure() == 3);
        CHECK(ex.StillnessReady());
    }
    // An imperfect answer continues the encounter and makes the rival press.
    {
        Exchange ex(Pattern(), heroic);
        ex.Start();
        ex.Tick(900); ex.Press(Answer::Evade); ex.Tick(1);
        CHECK(ex.Pressed());
        CHECK(ex.Composure() == 3);
        CHECK(ex.CurrentPhase() == Phase::Resolution);
    }
    // No answers at all: staggers, always recovers, still reaches the end. No stun loop.
    {
        Exchange ex = Play(16.667f, 100, {}, heroic);
        CHECK(ex.Finished());
        CHECK(ex.Staggers() >= 1);
        CHECK(ex.SkipOffered() == (ex.Staggers() >= 4));
    }
    // Story assist: composure never empties, wider window accepts a slow answer.
    {
        ExchangeTuning story = ExchangeTuning::For(Assist::Story);
        Exchange none = Play(16.667f, 100, {}, story);
        CHECK(none.Finished() && none.Staggers() == 0 && none.Composure() == 1);
        Exchange slow = Play(16.667f, 800, right, story);
        CHECK(slow.CleanCount() == 4);
        Exchange slowHeroic = Play(16.667f, 800, right, heroic);
        CHECK(slowHeroic.CleanCount() == 0);
    }
    // Input buffer: a press 100 ms early counts, 300 ms early does not.
    {
        Exchange ex(Pattern(), heroic);
        ex.Start();
        ex.Tick(800); ex.Press(Answer::Brace); ex.Tick(101);
        CHECK(ex.CurrentPhase() == Phase::Resolution && ex.CleanCount() == 1);
        Exchange early(Pattern(), heroic);
        early.Start();
        early.Tick(600); early.Press(Answer::Brace); early.Tick(301);
        CHECK(early.CurrentPhase() == Phase::Response && early.CleanCount() == 0);
    }
    CHECK(ExchangeTuning::For(Assist::Heroic, true).responseWindowMs == 700);
    // Stillness is earned by three clean answers and spent once.
    {
        Exchange ex = Play(16.667f, 100, right, heroic);
        CHECK(!ex.SpendStillness());                         // finished: nothing to spend on
    }
}

static void TestAudit() {
    Content content = TinyContent();
    AuditInput in;
    in.content = &content;
    in.strings["en"] = {{"T1.Title", "t"}, {"T1.A.Obj", "o"}, {"T1.A.Skip", "s"}};
    AuditReport rep = RunAudit(in);
    bool onlyDayOrder = true;
    for (const auto& f : rep.findings)
        if (f.severity == Finding::Error && f.code != "day-order") { onlyDayOrder = false; std::printf("  unexpected %s %s %s\n", f.code.c_str(), f.where.c_str(), f.message.c_str()); }
    CHECK(onlyDayOrder);
    CHECK(rep.exitsPerChapter["T1"] == 3);                   // fulfilled, entrusted, never promised

    // Break it: a beat that can strand the player, a bad reference, illegal knowledge.
    Json j = Json::parse(R"({
      "id":"T2","order":2,"day":2,"titleKey":"T2.Title","perspective":"arjuna","startBeat":"T2.A","next":"Nowhere",
      "beats":[{"id":"T2.A","completions":[
          {"id":"go","next":"T2.B"},{"id":"loop","next":"T2.C"}]},
        {"id":"T2.B","completions":[{"id":"x","requires":"Never.Set","next":"@end"}]},
        {"id":"T2.C","completions":[{"id":"back","next":"T2.C"}]},
        {"id":"T2.D","completions":[{"id":"x","next":"T2.Missing"}]}]})");
    Content broken;
    broken.AddChapter(ChapterFromJson(j));
    AuditInput bin;
    bin.content = &broken;
    bin.dialogue.push_back({"L1", "arjuna", "T2", "T2.A", "original", "", {"Karna.Kinship"}});
    bin.dialogue.push_back({"L2", "krishna", "T2", "T2.A", "quotation", "", {}});
    bin.earliestKnowledge["Karna.Kinship"] = {{"krishna", 0}, {"arjuna", 190}};
    AuditReport bad = RunAudit(bin);
    auto has = [&](const char* code) { for (const auto& f : bad.findings) if (f.code == code) return true; return false; };
    for (const char* code : {"bad-next-chapter", "dead-end", "no-exit", "unreachable-beat", "bad-next-beat", "no-checkpoint",
                             "illegal-knowledge", "dialogue-source", "missing-localisation"})
        if (!has(code)) { ++g_fail; std::printf("FAIL audit did not report %s\n", code); }
    ++g_checks;
    for (const auto& f : bad.findings) if (f.code == "dead-end") CHECK(!f.trace.empty());
}

int main() {
    TestDirector();
    TestStateRoundTrip();
    TestSaves();
    TestRecognition();
    TestCompanion();
    TestExchange();
    TestAudit();
    std::printf("%d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
