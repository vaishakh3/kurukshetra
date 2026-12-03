#include "kuru/Save.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#ifndef _WIN32
#include <fcntl.h>
#include <unistd.h>
#endif

namespace kuru {
namespace fs = std::filesystem;

const char* ToString(LoadStatus s) {
    switch (s) {
        case LoadStatus::Ok: return "Ok";
        case LoadStatus::RecoveredFromBackup: return "RecoveredFromBackup";
        case LoadStatus::Missing: return "Missing";
        case LoadStatus::Corrupt: return "Corrupt";
        case LoadStatus::NewerVersion: return "NewerVersion";
    }
    return "?";
}

static unsigned int Crc32(const std::string& data) {
    unsigned int crc = 0xFFFFFFFFu;
    for (unsigned char c : data) {
        crc ^= c;
        for (int i = 0; i < 8; ++i) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

SaveStore::SaveStore(std::string directory) : dir_(std::move(directory)) {}

std::string SaveStore::PathFor(const std::string& slot) const { return (fs::path(dir_) / (slot + ".kurusave")).string(); }

static bool WriteDurably(const std::string& path, const std::string& bytes) {
#ifndef _WIN32
    int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    size_t off = 0;
    while (off < bytes.size()) {
        ssize_t n = ::write(fd, bytes.data() + off, bytes.size() - off);
        if (n <= 0) { ::close(fd); return false; }
        off += static_cast<size_t>(n);
    }
    bool ok = ::fsync(fd) == 0;
    return ::close(fd) == 0 && ok;
#else
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.flush();
    return out.good();
#endif
}

LoadResult SaveStore::ReadFile(const std::string& path, unsigned long long* seqOut) const {
    LoadResult r;
    std::error_code ec;
    if (!fs::exists(path, ec)) { r.status = LoadStatus::Missing; return r; }
    r.status = LoadStatus::Corrupt;
    try {
        std::ifstream in(path, std::ios::binary);
        std::stringstream buf;
        buf << in.rdbuf();
        Json env = Json::parse(buf.str());
        if (env.value("magic", "") != "KURU") { r.detail = "bad magic"; return r; }
        const std::string payload = env.at("payload").get<std::string>();
        if (env.at("crc").get<unsigned int>() != Crc32(payload)) { r.detail = "checksum mismatch"; return r; }
        r.storedSchema = env.at("schema").get<int>();
        if (seqOut) *seqOut = env.value("seq", 0ull);
        if (r.storedSchema > kSchemaVersion) {
            r.status = LoadStatus::NewerVersion;
            r.detail = "save schema " + std::to_string(r.storedSchema) + " is newer than this build (" + std::to_string(kSchemaVersion) + ")";
            return r;
        }
        Json body = Json::parse(payload);
        for (int v = r.storedSchema; v < kSchemaVersion; ++v) {
            auto it = migrations_.find(v);
            if (it == migrations_.end()) { r.detail = "no migration from schema " + std::to_string(v); return r; }
            body = it->second(body);
            body["schemaVersion"] = v + 1;
        }
        r.state = StateFromJson(body);
        r.status = LoadStatus::Ok;
    } catch (const std::exception& ex) {
        r.status = LoadStatus::Corrupt;
        r.detail = ex.what();
    }
    return r;
}

unsigned long long SaveStore::NextSequence() const {
    unsigned long long best = 0;
    for (const auto& info : List()) best = std::max(best, info.sequence);
    return best + 1;
}

bool SaveStore::Save(const std::string& slot, const CampaignState& state, std::string& error) {
    std::error_code ec;
    fs::create_directories(dir_, ec);
    if (ec) { error = "cannot create save directory: " + ec.message(); return false; }
    const std::string path = PathFor(slot), tmp = path + ".tmp", bak = path + ".bak";

    const std::string payload = ToJson(state).dump();
    Json env = {{"magic", "KURU"}, {"schema", state.schemaVersion}, {"seq", NextSequence()}, {"crc", Crc32(payload)}, {"payload", payload}};
    if (!WriteDurably(tmp, env.dump())) { fs::remove(tmp, ec); error = "storage unavailable while writing " + slot; return false; }
    if (!ReadFile(tmp, nullptr).Usable()) { fs::remove(tmp, ec); error = "verification of new save failed"; return false; }

    // Only a file that still verifies may replace the last-known-good copy.
    if (ReadFile(path, nullptr).status == LoadStatus::Ok) {
        fs::copy_file(path, bak, fs::copy_options::overwrite_existing, ec);
        if (ec) { fs::remove(tmp, ec); error = "cannot keep backup: " + ec.message(); return false; }
    }
    fs::rename(tmp, path, ec);
    if (ec) { error = "cannot replace save: " + ec.message(); return false; }
    return true;
}

std::string SaveStore::Autosave(const CampaignState& state, std::string& error) {
    std::string target = AutoSlot(0);
    unsigned long long oldest = ~0ull;
    for (int i = 0; i < kAutoSlots; ++i) {
        unsigned long long seq = 0;
        LoadResult r = ReadFile(PathFor(AutoSlot(i)), &seq);
        if (r.status == LoadStatus::NewerVersion) continue;   // never overwrite a save we cannot read
        if (!r.Usable()) seq = 0;
        if (seq < oldest) { oldest = seq; target = AutoSlot(i); }
    }
    return Save(target, state, error) ? target : std::string();
}

LoadResult SaveStore::Load(const std::string& slot) const {
    const std::string path = PathFor(slot);
    LoadResult r = ReadFile(path, nullptr);
    if (r.status == LoadStatus::Corrupt) {
        LoadResult b = ReadFile(path + ".bak", nullptr);
        if (b.status == LoadStatus::Ok) {
            b.status = LoadStatus::RecoveredFromBackup;
            b.detail = "latest save unreadable (" + r.detail + "); restored previous checkpoint";
            return b;
        }
    }
    return r;
}

std::vector<SlotInfo> SaveStore::List() const {
    std::vector<SlotInfo> out;
    auto add = [&](const std::string& slot) {
        SlotInfo info;
        info.slot = slot;
        LoadResult r = ReadFile(PathFor(slot), &info.sequence);
        info.status = r.status;
        if (r.Usable()) { info.chapterId = r.state.chapterId; info.checkpointId = r.state.checkpointId; info.day = r.state.day; }
        out.push_back(info);
    };
    for (int i = 1; i <= kManualSlots; ++i) add(ManualSlot(i));
    for (int i = 0; i < kAutoSlots; ++i) add(AutoSlot(i));
    return out;
}

LoadResult SaveStore::LoadLatest(std::string* slotOut) const {
    LoadResult best;
    unsigned long long bestSeq = 0;
    for (const auto& info : List()) {
        if (info.status == LoadStatus::Missing || info.status == LoadStatus::NewerVersion) continue;
        LoadResult r = Load(info.slot);
        if (!r.Usable()) continue;
        // A slot recovered from backup is older than its sequence number claims.
        unsigned long long seq = info.sequence;
        if (r.status == LoadStatus::RecoveredFromBackup) ReadFile(PathFor(info.slot) + ".bak", &seq);
        if (seq >= bestSeq) { bestSeq = seq; best = r; if (slotOut) *slotOut = info.slot; }
    }
    return best;
}

} // namespace kuru
