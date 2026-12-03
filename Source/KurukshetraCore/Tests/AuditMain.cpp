// Story audit entry point. Usage: kuru_audit <Content/Kurukshetra dir>
// Exit code 0 = no errors, 1 = errors found, 2 = could not load content.
#include <cstdio>
#include <fstream>
#include "kuru/Audit.h"

using namespace kuru;

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: kuru_audit <content dir>\n"); return 2; }
    const std::string root = argv[1];
    Content content;
    std::string err;
    if (!content.LoadDirectory(root + "/Chapters", err)) { std::fprintf(stderr, "load failed: %s\n", err.c_str()); return 2; }
    AuditInput in;
    in.content = &content;
    if (!LoadDialogue(root + "/Dialogue", in.dialogue, err)) { std::fprintf(stderr, "load failed: %s\n", err.c_str()); return 2; }
    for (const char* lang : {"en", "hi"}) {
        std::map<std::string, std::string> table;
        if (LoadStrings(root + "/Localization/" + lang + ".json", table, err)) in.strings[lang] = std::move(table);
        else std::fprintf(stderr, "note: %s\n", err.c_str());
    }
    try {
        std::ifstream k(root + "/Knowledge/secrets.json");
        if (k) in.earliestKnowledge = Json::parse(k).get<std::map<std::string, std::map<std::string, int>>>();
    } catch (const std::exception& ex) { std::fprintf(stderr, "load failed: secrets.json: %s\n", ex.what()); return 2; }

    try {
        std::ifstream pf(root + "/Knowledge/people.json");
        if (pf) for (const auto& person : Json::parse(pf).at("people"))
            for (const auto& vp : person.at("labels")) for (const auto& label : vp) if (label.contains("requires")) in.extraConditions.push_back(label.at("requires"));
    } catch (const std::exception& ex) { std::fprintf(stderr, "load failed: people.json: %s\n", ex.what()); return 2; }
    AuditReport rep = RunAudit(in);
    for (const auto& f : rep.findings) {
        std::printf("%s [%s] %s: %s\n", f.severity == Finding::Error ? "ERROR" : "warn ", f.code.c_str(), f.where.c_str(), f.message.c_str());
        if (!f.trace.empty()) { std::printf("      trace:"); for (const auto& t : f.trace) std::printf(" %s", t.c_str()); std::printf("\n"); }
    }
    std::printf("\nchapters %zu | states explored %zu | dialogue lines %zu | placeholder beats %zu\n",
                content.Chapters().size(), rep.statesExplored, in.dialogue.size(), rep.placeholderBeats.size());
    for (const auto& c : content.Chapters()) std::printf("  %-6s endings %5zu   carried forward %3zu\n", c.id.c_str(), rep.exitsPerChapter[c.id], rep.carriedPerChapter[c.id]);
    std::printf("errors %d, warnings %d\n", rep.Errors(), rep.Warnings());
    return rep.Errors() ? 1 : 0;
}
