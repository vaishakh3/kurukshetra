// Story audit: walks every reachable branch of the authored chapters and reports
// structural, knowledge and localisation faults with the trace that reaches them.
#pragma once
#include <map>
#include <string>
#include <vector>
#include "kuru/Campaign.h"

namespace kuru {

struct DialogueLine {
    std::string key, speaker, chapter, beat, kind;   // kind: original | paraphrase | quotation
    std::string source;                              // required unless kind == original
    std::vector<std::string> knows;                  // secrets the line presumes the speaker knows
};

struct AuditInput {
    const Content* content = nullptr;
    std::vector<DialogueLine> dialogue;
    // secret -> speaker -> earliest chapter order at which they may know it
    std::map<std::string, std::map<std::string, int>> earliestKnowledge;
    std::map<std::string, std::map<std::string, std::string>> strings;   // language -> key -> text
    std::vector<std::string> requiredLanguages{"en"};
    std::vector<std::string> advisoryLanguages{"hi"};
    std::vector<Json> extraConditions;   // conditions outside the chapters (recognition labels, dialogue variants)
    size_t maxStatesPerChapter = 200000;
};

struct Finding {
    enum Severity { Error, Warning } severity = Error;
    std::string code, where, message;
    std::vector<std::string> trace;      // beat/completion sequence that reaches the fault
};

struct AuditReport {
    std::vector<Finding> findings;
    size_t statesExplored = 0;
    size_t endStates = 0;
    std::map<std::string, size_t> exitsPerChapter;     // distinct ending states of the chapter
    std::map<std::string, size_t> carriedPerChapter;   // of those, states later chapters can tell apart
    std::vector<std::string> placeholderBeats;
    int Errors() const;
    int Warnings() const;
};

AuditReport RunAudit(const AuditInput& in);

// Loaders for the authored data files.
bool LoadDialogue(const std::string& dir, std::vector<DialogueLine>& out, std::string& error);
bool LoadStrings(const std::string& file, std::map<std::string, std::string>& out, std::string& error);

} // namespace kuru
