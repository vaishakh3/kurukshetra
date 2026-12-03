// Versioned save slots with safe replacement, integrity check, last-known-good
// backup and rotating autosaves. Plain files; the UE layer points it at the
// platform save directory.
#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "kuru/Campaign.h"

namespace kuru {

enum class LoadStatus { Ok, RecoveredFromBackup, Missing, Corrupt, NewerVersion };
const char* ToString(LoadStatus s);

struct LoadResult {
    LoadStatus status = LoadStatus::Missing;
    CampaignState state;
    int storedSchema = 0;
    std::string detail;
    bool Usable() const { return status == LoadStatus::Ok || status == LoadStatus::RecoveredFromBackup; }
};

struct SlotInfo {
    std::string slot;
    LoadStatus status = LoadStatus::Missing;
    std::string chapterId, checkpointId;
    int day = 0;
    unsigned long long sequence = 0;
};

// Upgrades a payload from schema `from` to `from + 1`.
using Migration = std::function<Json(const Json&)>;

class SaveStore {
public:
    static constexpr int kManualSlots = 3;
    static constexpr int kAutoSlots = 3;

    explicit SaveStore(std::string directory);

    // Writes to a temp file, verifies it reads back, keeps the previous valid file
    // as <slot>.bak, then renames into place. On any failure the previous file is
    // untouched and false is returned with a reason.
    bool Save(const std::string& slot, const CampaignState& state, std::string& error);
    // Writes to the oldest autosave slot. Returns the slot name used, or "" on failure.
    std::string Autosave(const CampaignState& state, std::string& error);
    LoadResult Load(const std::string& slot) const;
    // Most recent usable slot across manual and autosaves ("Continue").
    LoadResult LoadLatest(std::string* slotOut = nullptr) const;
    std::vector<SlotInfo> List() const;

    // Chapter replay works on a separate snapshot so the main campaign is preserved.
    bool SaveReplaySnapshot(const CampaignState& state, std::string& error) { return Save("replay", state, error); }

    void RegisterMigration(int fromSchema, Migration m) { migrations_[fromSchema] = std::move(m); }

    static std::string ManualSlot(int i) { return "manual" + std::to_string(i); }
    static std::string AutoSlot(int i) { return "auto" + std::to_string(i); }
    std::string PathFor(const std::string& slot) const;

private:
    LoadResult ReadFile(const std::string& path, unsigned long long* seqOut) const;
    unsigned long long NextSequence() const;
    std::string dir_;
    std::map<int, Migration> migrations_;
};

} // namespace kuru
