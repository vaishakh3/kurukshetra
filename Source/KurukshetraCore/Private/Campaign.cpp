#include "kuru/Campaign.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace kuru {

static const char* kPromiseNames[] = {"None", "Accepted", "Entrusted", "Deferred", "Fulfilled", "Failed"};

const char* ToString(PromiseState s) { return kPromiseNames[static_cast<int>(s)]; }

PromiseState PromiseStateFromString(const std::string& s) {
    for (int i = 0; i < 6; ++i)
        if (s == kPromiseNames[i]) return static_cast<PromiseState>(i);
    throw std::runtime_error("unknown promise state: " + s);
}

template <class C> static Json SetToJson(const C& c) { return Json(std::vector<std::string>(c.begin(), c.end())); }

static std::set<std::string> SetFrom(const Json& j, const char* key) {
    std::set<std::string> out;
    if (j.contains(key)) for (const auto& v : j.at(key)) out.insert(v.get<std::string>());
    return out;
}

static std::vector<std::string> VecFrom(const Json& j, const char* key) {
    std::vector<std::string> out;
    if (j.contains(key)) for (const auto& v : j.at(key)) out.push_back(v.get<std::string>());
    return out;
}

Json ToJson(const CampaignState& s) {
    Json j;
    j["schemaVersion"] = s.schemaVersion;
    j["contentVersion"] = s.contentVersion;
    j["chapterId"] = s.chapterId;
    j["beatId"] = s.beatId;
    j["checkpointId"] = s.checkpointId;
    j["viewpoint"] = s.viewpoint;
    j["day"] = s.day;
    j["facts"] = SetToJson(s.facts);
    j["values"] = s.values;
    Json promises = Json::object();
    for (const auto& [id, p] : s.promises) {
        promises[id] = {{"state", ToString(p.state)}, {"method", p.method}, {"holder", p.holder},
                        {"knownBy", SetToJson(p.knownBy)}, {"witnesses", SetToJson(p.witnesses)},
                        {"dayTaken", p.dayTaken}, {"dayResolved", p.dayResolved}};
    }
    j["promises"] = promises;
    Json roll = Json::object();
    for (const auto& [id, r] : s.roll) roll[id] = {{"status", r.status}, {"testimony", r.testimony}, {"day", r.day}};
    j["roll"] = roll;
    Json rec = Json::object();
    for (const auto& [vp, people] : s.recognised) rec[vp] = SetToJson(people);
    j["recognised"] = rec;
    j["learnedVerbs"] = SetToJson(s.learnedVerbs);
    j["appliedTransitions"] = SetToJson(s.appliedTransitions);
    j["completedChapters"] = s.completedChapters;
    return j;
}

CampaignState StateFromJson(const Json& j) {
    if (!j.is_object()) throw std::runtime_error("campaign state is not an object");
    CampaignState s;
    s.schemaVersion = j.at("schemaVersion").get<int>();
    s.contentVersion = j.value("contentVersion", "");
    s.chapterId = j.at("chapterId").get<std::string>();
    s.beatId = j.at("beatId").get<std::string>();
    s.checkpointId = j.value("checkpointId", "");
    s.viewpoint = j.value("viewpoint", "");
    s.day = j.value("day", 0);
    s.facts = SetFrom(j, "facts");
    if (j.contains("values")) s.values = j.at("values").get<std::map<std::string, std::string>>();
    if (j.contains("promises")) {
        for (const auto& [id, p] : j.at("promises").items()) {
            Promise pr;
            pr.state = PromiseStateFromString(p.at("state").get<std::string>());
            pr.method = p.value("method", "");
            pr.holder = p.value("holder", "");
            pr.knownBy = SetFrom(p, "knownBy");
            pr.witnesses = SetFrom(p, "witnesses");
            pr.dayTaken = p.value("dayTaken", 0);
            pr.dayResolved = p.value("dayResolved", 0);
            s.promises[id] = pr;
        }
    }
    if (j.contains("roll"))
        for (const auto& [id, r] : j.at("roll").items())
            s.roll[id] = RollEntry{r.value("status", ""), r.value("testimony", ""), r.value("day", 0)};
    if (j.contains("recognised"))
        for (const auto& [vp, people] : j.at("recognised").items())
            for (const auto& p : people) s.recognised[vp].insert(p.get<std::string>());
    s.learnedVerbs = SetFrom(j, "learnedVerbs");
    s.appliedTransitions = SetFrom(j, "appliedTransitions");
    s.completedChapters = VecFrom(j, "completedChapters");
    return s;
}

bool Evaluate(const Json& e, const CampaignState& s) {
    if (e.is_null()) return true;
    if (e.is_boolean()) return e.get<bool>();
    if (e.is_string()) return s.Has(e.get<std::string>());
    if (!e.is_object()) throw std::runtime_error("bad condition: " + e.dump());
    if (e.contains("all")) {
        for (const auto& c : e.at("all")) if (!Evaluate(c, s)) return false;
        return true;
    }
    if (e.contains("any")) {
        for (const auto& c : e.at("any")) if (Evaluate(c, s)) return true;
        return false;
    }
    if (e.contains("not")) return !Evaluate(e.at("not"), s);
    if (e.contains("promise")) {
        auto it = s.promises.find(e.at("promise").get<std::string>());
        PromiseState actual = it == s.promises.end() ? PromiseState::None : it->second.state;
        const Json& is = e.at("is");
        if (is.is_array()) {
            for (const auto& v : is) if (PromiseStateFromString(v.get<std::string>()) == actual) return true;
            return false;
        }
        return PromiseStateFromString(is.get<std::string>()) == actual;
    }
    if (e.contains("value")) {
        auto it = s.values.find(e.at("value").get<std::string>());
        return it != s.values.end() && it->second == e.at("is").get<std::string>();
    }
    if (e.contains("recognised")) {
        auto it = s.recognised.find(e.value("by", s.viewpoint));
        return it != s.recognised.end() && it->second.count(e.at("recognised").get<std::string>()) != 0;
    }
    throw std::runtime_error("bad condition: " + e.dump());
}

void CollectRefs(const Json& e, std::set<std::string>& facts, std::set<std::string>& promises) {
    if (e.is_string()) { facts.insert(e.get<std::string>()); return; }
    if (!e.is_object()) return;
    for (const char* k : {"all", "any"})
        if (e.contains(k)) for (const auto& c : e.at(k)) CollectRefs(c, facts, promises);
    if (e.contains("not")) CollectRefs(e.at("not"), facts, promises);
    if (e.contains("promise")) promises.insert(e.at("promise").get<std::string>());
}

const BeatDef* ChapterDef::FindBeat(const std::string& beatId) const {
    for (const auto& b : beats) if (b.id == beatId) return &b;
    return nullptr;
}

ChapterDef ChapterFromJson(const Json& j) {
    ChapterDef c;
    c.id = j.at("id").get<std::string>();
    c.order = j.at("order").get<int>();
    c.day = j.at("day").get<int>();
    c.titleKey = j.at("titleKey").get<std::string>();
    c.timeBlock = j.value("timeBlock", "");
    c.perspective = j.at("perspective").get<std::string>();
    c.map = j.value("map", "");
    c.lighting = j.value("lighting", "");
    c.uniqueRule = j.value("uniqueRule", "");
    c.startBeat = j.at("startBeat").get<std::string>();
    c.next = j.at("next").get<std::string>();
    c.entersWith = VecFrom(j, "entersWith");
    c.sourceLedger = VecFrom(j, "sourceLedger");
    for (const auto& bj : j.at("beats")) {
        BeatDef b;
        b.id = bj.at("id").get<std::string>();
        b.perspective = bj.value("perspective", c.perspective);
        b.precondition = bj.value("precondition", Json());
        b.objectiveKey = bj.value("objective", "");
        b.verbs = VecFrom(bj, "verbs");
        b.saveAnchor = bj.value("saveAnchor", "");
        b.fixedFacts = VecFrom(bj, "fixedFacts");
        b.fallbackKey = bj.value("fallback", "");
        b.skipCompletion = bj.value("skip", "");
        b.skipSummaryKey = bj.value("skipSummary", "");
        b.placeholder = bj.value("placeholder", false);
        for (const auto& cj : bj.at("completions")) {
            Completion k;
            k.id = cj.at("id").get<std::string>();
            k.requires_ = cj.value("requires", Json());
            k.writes = cj.value("writes", Json::object());
            k.next = cj.at("next").get<std::string>();
            k.optionalPath = cj.value("optional", false);
            b.completions.push_back(std::move(k));
        }
        c.beats.push_back(std::move(b));
    }
    return c;
}

void Content::AddChapter(ChapterDef c) {
    chapters_.push_back(std::move(c));
    std::sort(chapters_.begin(), chapters_.end(), [](const ChapterDef& a, const ChapterDef& b) { return a.order < b.order; });
}

bool Content::LoadDirectory(const std::string& dir, std::string& error) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) { error = "not a directory: " + dir; return false; }
    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(dir))
        if (entry.path().extension() == ".json") files.push_back(entry.path());
    std::sort(files.begin(), files.end());
    for (const auto& f : files) {
        try {
            std::ifstream in(f);
            AddChapter(ChapterFromJson(Json::parse(in)));
        } catch (const std::exception& ex) {
            error = f.string() + ": " + ex.what();
            return false;
        }
    }
    return true;
}

const ChapterDef* Content::Find(const std::string& id) const {
    for (const auto& c : chapters_) if (c.id == id) return &c;
    return nullptr;
}

const BeatDef* Director::Beat() const {
    const ChapterDef* c = Chapter();
    return c ? c->FindBeat(state_.beatId) : nullptr;
}

bool Director::StartChapter(const std::string& chapterId, std::string& error) {
    const ChapterDef* c = content_.Find(chapterId);
    if (!c) { error = "unknown chapter: " + chapterId; return false; }
    for (const auto& f : c->entersWith)
        if (!state_.Has(f)) { error = "chapter " + chapterId + " requires fact " + f; return false; }
    state_.chapterId = c->id;
    state_.beatId = c->startBeat;
    state_.viewpoint = c->perspective;
    state_.day = c->day;
    state_.checkpointId = c->id + ".Start";
    state_.contentVersion = content_.version;
    if (const BeatDef* b = c->FindBeat(c->startBeat)) state_.viewpoint = b->perspective;
    return true;
}

std::vector<const Completion*> Director::Available() const {
    std::vector<const Completion*> out;
    const BeatDef* b = Beat();
    if (!b || !Evaluate(b->precondition, state_)) return out;
    for (const auto& k : b->completions)
        if (Evaluate(k.requires_, state_)) out.push_back(&k);
    return out;
}

void Director::ApplyWrites(const Json& w, CampaignState& s) {
    if (w.is_null()) return;
    if (w.contains("facts")) for (const auto& f : w.at("facts")) s.facts.insert(f.get<std::string>());
    if (w.contains("clear")) for (const auto& f : w.at("clear")) s.facts.erase(f.get<std::string>());
    if (w.contains("set")) for (const auto& [k, v] : w.at("set").items()) s.values[k] = v.get<std::string>();
    if (w.contains("learn")) for (const auto& v : w.at("learn")) s.learnedVerbs.insert(v.get<std::string>());
    if (w.contains("recognise"))
        for (const auto& [vp, people] : w.at("recognise").items())
            for (const auto& p : people) s.recognised[vp].insert(p.get<std::string>());
    if (w.contains("promises")) {
        for (const auto& pj : w.at("promises")) {
            Promise& p = s.promises[pj.at("id").get<std::string>()];
            const std::string op = pj.at("op").get<std::string>();
            if (op == "accept") { p.state = PromiseState::Accepted; p.dayTaken = s.day; p.holder = s.viewpoint; }
            else if (op == "entrust") { p.state = PromiseState::Entrusted; p.holder = pj.at("holder").get<std::string>(); }
            else if (op == "defer") p.state = PromiseState::Deferred;
            else if (op == "fulfil") { p.state = PromiseState::Fulfilled; p.dayResolved = s.day; }
            else if (op == "fail") { p.state = PromiseState::Failed; p.dayResolved = s.day; }
            else if (op != "note") throw std::runtime_error("unknown promise op: " + op);
            if (pj.contains("method")) p.method = pj.at("method").get<std::string>();
            for (const auto& k : SetFrom(pj, "knownBy")) p.knownBy.insert(k);
            for (const auto& k : SetFrom(pj, "witnesses")) p.witnesses.insert(k);
        }
    }
    if (w.contains("roll"))
        for (const auto& rj : w.at("roll"))
            s.roll[rj.at("id").get<std::string>()] = RollEntry{rj.at("status").get<std::string>(), rj.value("testimony", ""), s.day};
}

ApplyResult Director::Complete(const std::string& completionId) {
    const BeatDef* b = Beat();
    if (!b) return ApplyResult::UnknownBeat;
    const Completion* k = nullptr;
    for (const auto& c : b->completions) if (c.id == completionId) k = &c;
    if (!k) return ApplyResult::UnknownCompletion;
    if (!Evaluate(b->precondition, state_) || !Evaluate(k->requires_, state_)) return ApplyResult::NotAvailable;

    const std::string transition = state_.chapterId + "/" + b->id + "/" + k->id;
    const bool fresh = state_.appliedTransitions.insert(transition).second;
    if (fresh) {
        ApplyWrites(k->writes, state_);
        for (const auto& f : b->fixedFacts) state_.facts.insert(f);
    }
    if (!b->saveAnchor.empty()) state_.checkpointId = b->saveAnchor;
    state_.beatId = k->next;
    if (const BeatDef* nb = Beat()) state_.viewpoint = nb->perspective;
    return fresh ? ApplyResult::Applied : ApplyResult::AlreadyApplied;
}

ApplyResult Director::Skip() {
    const BeatDef* b = Beat();
    if (!b) return ApplyResult::UnknownBeat;
    if (b->skipCompletion.empty()) return ApplyResult::NotAvailable;
    return Complete(b->skipCompletion);
}

bool Director::Advance(std::string& error) {
    const ChapterDef* c = Chapter();
    if (!c) { error = "no active chapter"; return false; }
    if (!ChapterFinished()) { error = "chapter not finished"; return false; }
    if (std::find(state_.completedChapters.begin(), state_.completedChapters.end(), c->id) == state_.completedChapters.end())
        state_.completedChapters.push_back(c->id);
    if (c->next == "@credits") { state_.beatId = "@credits"; return false; }
    return StartChapter(c->next, error);
}

} // namespace kuru
