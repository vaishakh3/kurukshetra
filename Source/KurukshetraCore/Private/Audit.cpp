#include "kuru/Audit.h"
#include <algorithm>
#include <deque>
#include <filesystem>
#include <fstream>
#include <unordered_map>

namespace kuru {

int AuditReport::Errors() const { return static_cast<int>(std::count_if(findings.begin(), findings.end(), [](const Finding& f) { return f.severity == Finding::Error; })); }
int AuditReport::Warnings() const { return static_cast<int>(findings.size()) - Errors(); }

namespace {

struct Node {
    CampaignState state;
    int parent = -1;
    std::string via;
};

std::string KeyOf(const CampaignState& s) {
    Json j = ToJson(s);
    j.erase("appliedTransitions");
    j.erase("checkpointId");
    return j.dump();
}

std::vector<std::string> TraceOf(const std::vector<Node>& nodes, int i) {
    std::vector<std::string> t;
    for (; i >= 0; i = nodes[i].parent) if (!nodes[i].via.empty()) t.push_back(nodes[i].via);
    std::reverse(t.begin(), t.end());
    return t;
}

void CollectClears(const Json& writes, std::set<std::string>& out) {
    if (writes.is_object() && writes.contains("clear")) for (const auto& f : writes.at("clear")) out.insert(f.get<std::string>());
}

} // namespace

AuditReport RunAudit(const AuditInput& in) {
    AuditReport rep;
    auto add = [&](Finding::Severity sev, std::string code, std::string where, std::string msg, std::vector<std::string> trace = {}) {
        rep.findings.push_back(Finding{sev, std::move(code), std::move(where), std::move(msg), std::move(trace)});
    };
    const Content& content = *in.content;

    // --- Static structure -------------------------------------------------
    std::set<std::string> chapterIds, beatIds, usedKeys, fixedFacts, clearedFacts;
    std::map<int, int> dayCount;
    for (const auto& c : content.Chapters()) {
        if (!chapterIds.insert(c.id).second) add(Finding::Error, "duplicate-chapter", c.id, "chapter id used twice");
        if (c.day >= 1 && c.day <= 18 && c.order == c.day) ++dayCount[c.day];
        usedKeys.insert(c.titleKey);
        if (!c.FindBeat(c.startBeat)) add(Finding::Error, "bad-start", c.id, "start beat not found: " + c.startBeat);
        if (c.next != "@credits" && !content.Find(c.next)) add(Finding::Error, "bad-next-chapter", c.id, "next chapter not found: " + c.next);
        if (c.sourceLedger.empty()) add(Finding::Warning, "no-source", c.id, "chapter has no source ledger ids");
        bool anyAnchor = false;
        for (const auto& b : c.beats) {
            if (!beatIds.insert(b.id).second) add(Finding::Error, "duplicate-beat", b.id, "beat id used twice");
            if (b.placeholder) rep.placeholderBeats.push_back(b.id);
            if (!b.saveAnchor.empty()) anyAnchor = true;
            for (const auto& k : {b.objectiveKey, b.fallbackKey, b.skipSummaryKey}) if (!k.empty()) usedKeys.insert(k);
            if (b.completions.empty()) add(Finding::Error, "no-completion", b.id, "beat has no completions");
            std::set<std::string> seen;
            bool skipFound = b.skipCompletion.empty();
            for (const auto& k : b.completions) {
                if (!seen.insert(k.id).second) add(Finding::Error, "duplicate-completion", b.id, k.id);
                if (k.next != "@end" && !c.FindBeat(k.next)) add(Finding::Error, "bad-next-beat", b.id, k.id + " -> " + k.next);
                if (k.id == b.skipCompletion) skipFound = true;
                CollectClears(k.writes, clearedFacts);
            }
            if (!skipFound) add(Finding::Error, "bad-skip", b.id, "skip completion not found: " + b.skipCompletion);
            if (!b.skipCompletion.empty() && b.skipSummaryKey.empty()) add(Finding::Warning, "no-skip-summary", b.id, "skippable beat has no summary");
            for (const auto& f : b.fixedFacts) fixedFacts.insert(f);
        }
        if (!anyAnchor) add(Finding::Error, "no-checkpoint", c.id, "chapter has no save anchor");
    }
    for (int d = 1; d <= 18; ++d)
        if (dayCount[d] != 1) add(Finding::Error, "day-order", "Day " + std::to_string(d), "expected exactly one primary chapter, found " + std::to_string(dayCount[d]));
    for (const auto& f : fixedFacts)
        if (clearedFacts.count(f)) add(Finding::Error, "fixed-fact-cleared", f, "a fixed epic fact is cleared by some completion");

    // --- Reachability, per chapter, carrying exit states forward -----------
    std::map<std::string, std::vector<CampaignState>> entries;
    if (!content.Chapters().empty()) {
        CampaignState fresh;
        entries[content.Chapters().front().id].push_back(fresh);
    }
    for (const auto& c : content.Chapters()) {
        auto& starts = entries[c.id];
        if (starts.empty()) { add(Finding::Error, "unreachable-chapter", c.id, "no route from the start of the story enters this chapter"); continue; }
        std::vector<Node> nodes;
        std::unordered_map<std::string, int> index;
        std::deque<int> queue;
        std::vector<std::vector<int>> children;
        std::set<std::string> visitedBeats, exitKeys;
        bool truncated = false;

        auto push = [&](CampaignState s, int parent, std::string via) {
            std::string key = KeyOf(s);
            auto it = index.find(key);
            int id;
            if (it == index.end()) {
                id = static_cast<int>(nodes.size());
                index.emplace(std::move(key), id);
                nodes.push_back(Node{std::move(s), parent, std::move(via)});
                children.emplace_back();
                queue.push_back(id);
            } else id = it->second;
            if (parent >= 0) children[parent].push_back(id);
        };

        for (const auto& s0 : starts) {
            CampaignState s = s0;
            Director d(content, s);
            std::string err;
            if (!d.StartChapter(c.id, err)) { add(Finding::Error, "entry-fact-missing", c.id, err); continue; }
            push(std::move(s), -1, "");
        }
        while (!queue.empty()) {
            if (nodes.size() > in.maxStatesPerChapter) { truncated = true; break; }
            int i = queue.front(); queue.pop_front();
            if (nodes[i].state.beatId == "@end") continue;
            CampaignState base = nodes[i].state;
            Director probe(content, base);
            const BeatDef* b = probe.Beat();
            if (!b) continue;
            visitedBeats.insert(b->id);
            std::vector<const Completion*> avail;
            try { avail = probe.Available(); }
            catch (const std::exception& ex) { add(Finding::Error, "bad-condition", b->id, ex.what()); continue; }
            if (avail.empty())
                add(Finding::Error, "dead-end", b->id, "no completion is available in this state", TraceOf(nodes, i));
            for (const Completion* k : avail) {
                CampaignState s = base;
                Director d(content, s);
                try { d.Complete(k->id); }
                catch (const std::exception& ex) { add(Finding::Error, "bad-writes", b->id + "/" + k->id, ex.what()); continue; }
                push(std::move(s), i, b->id + ":" + k->id);
            }
        }
        if (truncated) add(Finding::Warning, "truncated", c.id, "state limit reached; coverage is partial");
        rep.statesExplored += nodes.size();

        // Every reachable state must be able to reach the chapter end.
        std::vector<char> canEnd(nodes.size(), 0);
        bool changed = true;
        for (size_t i = 0; i < nodes.size(); ++i) if (nodes[i].state.beatId == "@end") canEnd[i] = 1;
        while (changed) {
            changed = false;
            for (size_t i = 0; i < nodes.size(); ++i)
                if (!canEnd[i]) for (int ch : children[i]) if (canEnd[ch]) { canEnd[i] = 1; changed = true; break; }
        }
        if (!truncated) {
            std::set<std::string> reported;
            for (size_t i = 0; i < nodes.size(); ++i)
                if (!canEnd[i] && reported.insert(nodes[i].state.beatId).second)
                    add(Finding::Error, "no-exit", nodes[i].state.beatId, "the chapter end cannot be reached from this state", TraceOf(nodes, static_cast<int>(i)));
            for (const auto& b : c.beats)
                if (!visitedBeats.count(b.id)) add(Finding::Error, "unreachable-beat", b.id, "no route reaches this beat");
        }

        for (size_t i = 0; i < nodes.size(); ++i) {
            if (nodes[i].state.beatId != "@end") continue;
            ++rep.endStates;
            CampaignState s = nodes[i].state;
            // Chapter-local traversal history does not distinguish later play.
            s.appliedTransitions.clear();
            if (!exitKeys.insert(KeyOf(s)).second) continue;
            if (c.next != "@credits" && content.Find(c.next)) entries[c.next].push_back(std::move(s));
        }
        rep.exitsPerChapter[c.id] = exitKeys.size();
    }

    // --- Knowledge: nobody speaks from knowledge they cannot yet have -------
    for (const auto& l : in.dialogue) {
        const ChapterDef* c = content.Find(l.chapter);
        if (!c) { add(Finding::Error, "dialogue-chapter", l.key, "unknown chapter " + l.chapter); continue; }
        if (!l.beat.empty() && !c->FindBeat(l.beat)) add(Finding::Error, "dialogue-beat", l.key, "unknown beat " + l.beat);
        if (l.kind != "original" && l.source.empty()) add(Finding::Error, "dialogue-source", l.key, l.kind + " line has no source reference");
        usedKeys.insert(l.key);
        for (const auto& secret : l.knows) {
            auto it = in.earliestKnowledge.find(secret);
            if (it == in.earliestKnowledge.end()) { add(Finding::Error, "unknown-secret", l.key, secret); continue; }
            auto who = it->second.find(l.speaker);
            if (who == it->second.end() || who->second > c->order)
                add(Finding::Error, "illegal-knowledge", l.key, l.speaker + " cannot know " + secret + " in " + c->id);
        }
    }

    // --- Localisation -------------------------------------------------------
    auto checkLang = [&](const std::string& lang, Finding::Severity sev) {
        auto it = in.strings.find(lang);
        size_t missing = 0;
        std::string first;
        for (const auto& k : usedKeys)
            if (it == in.strings.end() || !it->second.count(k) || it->second.at(k).empty()) { if (!missing++) first = k; }
        if (missing) add(sev, "missing-localisation", lang, std::to_string(missing) + " keys missing, first: " + first);
    };
    for (const auto& l : in.requiredLanguages) checkLang(l, Finding::Error);
    for (const auto& l : in.advisoryLanguages) checkLang(l, Finding::Warning);
    return rep;
}

bool LoadDialogue(const std::string& dir, std::vector<DialogueLine>& out, std::string& error) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return true;
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(dir)) if (e.path().extension() == ".json") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    for (const auto& f : files) {
        try {
            std::ifstream in(f);
            Json j = Json::parse(in);
            const std::string chapter = j.at("chapter").get<std::string>();
            for (const auto& lj : j.at("lines")) {
                DialogueLine l;
                l.key = lj.at("key").get<std::string>();
                l.speaker = lj.at("speaker").get<std::string>();
                l.chapter = chapter;
                l.beat = lj.value("beat", "");
                l.kind = lj.value("kind", "original");
                l.source = lj.value("source", "");
                if (lj.contains("knows")) for (const auto& k : lj.at("knows")) l.knows.push_back(k.get<std::string>());
                out.push_back(std::move(l));
            }
        } catch (const std::exception& ex) { error = f.string() + ": " + ex.what(); return false; }
    }
    return true;
}

bool LoadStrings(const std::string& file, std::map<std::string, std::string>& out, std::string& error) {
    try {
        std::ifstream in(file);
        if (!in) { error = "cannot open " + file; return false; }
        out = Json::parse(in).get<std::map<std::string, std::string>>();
    } catch (const std::exception& ex) { error = file + ": " + ex.what(); return false; }
    return true;
}

} // namespace kuru
