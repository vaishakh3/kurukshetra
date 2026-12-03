#include "kuru/Recognition.h"
#include <algorithm>

namespace kuru {

static std::vector<Label> LabelsFrom(const Json& arr) {
    std::vector<Label> out;
    for (const auto& l : arr) out.push_back(Label{l.at("key").get<std::string>(), l.value("kind", "name"), l.value("requires", Json())});
    return out;
}

bool Knowledge::Load(const Json& j, std::string& error) {
    try {
        for (const auto& pj : j.at("people")) {
            PersonDef p;
            p.id = pj.at("id").get<std::string>();
            if (pj.contains("labels"))
                for (const auto& [vp, arr] : pj.at("labels").items()) {
                    if (vp == "*") p.fallback = LabelsFrom(arr);
                    else p.labels[vp] = LabelsFrom(arr);
                }
            people_.push_back(std::move(p));
        }
    } catch (const std::exception& ex) { error = ex.what(); return false; }
    return true;
}

const PersonDef* Knowledge::Find(const std::string& id) const {
    for (const auto& p : people_) if (p.id == id) return &p;
    return nullptr;
}

Label Knowledge::Resolve(const std::string& viewpoint, const std::string& personId, const CampaignState& s) const {
    Label unknown{kUnknownKey, "unknown", Json()};
    const PersonDef* p = Find(personId);
    if (!p) return unknown;
    auto it = p->labels.find(viewpoint);
    const std::vector<Label>& labels = it != p->labels.end() ? it->second : p->fallback;
    Label best = unknown;
    for (const auto& l : labels) if (Evaluate(l.requires_, s)) best = l;
    return best;
}

const std::string& RecognitionSelector::Update(float dt, const std::vector<Candidate>& inView) {
    const Candidate* current = nullptr;
    const Candidate* best = nullptr;
    for (const auto& c : inView) {
        if (c.personId == selected_) current = &c;
        if (!c.lineOfSight || c.angleDeg > cfg_.maxAngleDeg || c.distance > cfg_.maxDistance) continue;
        if (!best || Score(c) < Score(*best)) best = &c;
    }
    const bool currentValid = current && current->lineOfSight && current->distance <= cfg_.maxDistance &&
                              current->angleDeg <= cfg_.maxAngleDeg + cfg_.switchMarginDeg;
    if (selected_.empty()) {
        if (best) { selected_ = best->personId; dwell_ = 0; fired_ = false; manual_ = false; }
        return selected_;
    }
    if (!currentValid) {
        occludedTime_ += dt;
        if (occludedTime_ >= cfg_.occlusionGraceSec || !current) {
            selected_ = best ? best->personId : std::string();
            dwell_ = 0; fired_ = false; occludedTime_ = 0; challenger_.clear(); manual_ = false;
        }
        return selected_;
    }
    occludedTime_ = 0;
    dwell_ += dt;
    // A manually cycled choice stays until the player cycles again or releases.
    if (!manual_ && best && best->personId != selected_ && Score(*best) + cfg_.switchMarginDeg < Score(*current)) {
        if (challenger_ != best->personId) { challenger_ = best->personId; challengerTime_ = 0; }
        challengerTime_ += dt;
        if (challengerTime_ >= cfg_.switchDwellSec) {
            selected_ = challenger_; challenger_.clear(); dwell_ = 0; fired_ = false;
        }
    } else {
        challenger_.clear();
    }
    return selected_;
}

const std::string& RecognitionSelector::Cycle(const std::vector<Candidate>& inView, int direction) {
    std::vector<const Candidate*> ok;
    for (const auto& c : inView)
        if (c.lineOfSight && c.distance <= cfg_.maxDistance) ok.push_back(&c);
    if (ok.empty()) return selected_;
    std::sort(ok.begin(), ok.end(), [](const Candidate* a, const Candidate* b) { return a->personId < b->personId; });
    int idx = -1;
    for (size_t i = 0; i < ok.size(); ++i) if (ok[i]->personId == selected_) idx = static_cast<int>(i);
    const int n = static_cast<int>(ok.size());
    idx = idx < 0 ? 0 : ((idx + (direction >= 0 ? 1 : -1)) % n + n) % n;
    selected_ = ok[idx]->personId;
    dwell_ = 0; fired_ = false; manual_ = true; challenger_.clear();
    return selected_;
}

void RecognitionSelector::Release() {
    selected_.clear(); challenger_.clear();
    dwell_ = challengerTime_ = occludedTime_ = 0; fired_ = false; manual_ = false;
}

bool RecognitionSelector::ConsumeRecognised() {
    if (selected_.empty() || fired_ || dwell_ < cfg_.recogniseDwellSec) return false;
    fired_ = true;
    return true;
}

} // namespace kuru
