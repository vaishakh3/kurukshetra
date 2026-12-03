// Recognition: what a viewpoint is entitled to call a person, and a stable
// selection among the people currently in view.
#pragma once
#include <string>
#include <vector>
#include "kuru/Campaign.h"

namespace kuru {

struct Label {
    std::string key;        // localisation key
    std::string kind;       // "association" (Grandfather) or "name" (Bhishma)
    Json requires_;         // condition on campaign state; null = always
};

struct PersonDef {
    std::string id;
    // viewpoint -> ordered labels; the last one whose condition holds is shown.
    std::map<std::string, std::vector<Label>> labels;
    std::vector<Label> fallback;    // used by viewpoints with no entry of their own
};

class Knowledge {
public:
    static constexpr const char* kUnknownKey = "Person.Unknown";
    bool Load(const Json& j, std::string& error);
    const PersonDef* Find(const std::string& id) const;
    const std::vector<PersonDef>& People() const { return people_; }
    // Never returns a label whose condition is unmet, so future knowledge cannot leak.
    Label Resolve(const std::string& viewpoint, const std::string& personId, const CampaignState& s) const;
private:
    std::vector<PersonDef> people_;
};

struct Candidate {
    std::string personId;
    float angleDeg = 0;     // angular distance from the camera centre
    float distance = 0;     // metres
    bool lineOfSight = true;
};

struct SelectorConfig {
    float maxAngleDeg = 18.f;
    float maxDistance = 400.f;
    float switchMarginDeg = 4.f;    // a rival must be this much closer to centre...
    float switchDwellSec = 0.25f;   // ...for this long before selection changes
    float occlusionGraceSec = 0.6f; // keep the selection through brief occlusion
    float recogniseDwellSec = 0.8f; // looking this long completes a recognition
};

class RecognitionSelector {
public:
    explicit RecognitionSelector(SelectorConfig cfg = {}) : cfg_(cfg) {}
    // Call each frame while Look is held. Returns the selected person id or "".
    const std::string& Update(float dt, const std::vector<Candidate>& inView);
    // Accessible alternative to aiming: step to the next/previous candidate.
    const std::string& Cycle(const std::vector<Candidate>& inView, int direction);
    void Release();
    const std::string& Selected() const { return selected_; }
    // True once, when the dwell on the current selection completes.
    bool ConsumeRecognised();
    float Dwell() const { return dwell_; }
    SelectorConfig& Config() { return cfg_; }
private:
    static float Score(const Candidate& c) { return c.angleDeg + c.distance * 0.01f; }
    SelectorConfig cfg_;
    std::string selected_, challenger_;
    float dwell_ = 0, challengerTime_ = 0, occludedTime_ = 0;
    bool fired_ = false, manual_ = false;
};

} // namespace kuru
