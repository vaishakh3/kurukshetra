#include "kuru/Companion.h"

namespace kuru {

const char* ToString(Intent i) {
    switch (i) {
        case Intent::ComeAlongside: return "ComeAlongside";
        case Intent::HoldHere: return "HoldHere";
        case Intent::TakeUsAround: return "TakeUsAround";
        case Intent::BringMeBack: return "BringMeBack";
        case Intent::LetMeDown: return "LetMeDown";
    }
    return "?";
}

const char* ToString(RequestState s) {
    switch (s) {
        case RequestState::Pending: return "Pending";
        case RequestState::Accepted: return "Accepted";
        case RequestState::Progressing: return "Progressing";
        case RequestState::Deferred: return "Deferred";
        case RequestState::Completed: return "Completed";
        case RequestState::Superseded: return "Superseded";
        case RequestState::Failed: return "Failed";
    }
    return "?";
}

Request* CompanionChannel::Mutable(int id) {
    for (auto& r : log_) if (r.id == id) return &r;
    return nullptr;
}

const Request* CompanionChannel::Find(int id) const {
    for (const auto& r : log_) if (r.id == id) return &r;
    return nullptr;
}

const Request* CompanionChannel::Active() const {
    for (auto it = log_.rbegin(); it != log_.rend(); ++it) if (it->Active()) return &*it;
    return nullptr;
}

int CompanionChannel::Issue(const std::string& issuer, Intent intent, const std::string& target, double now,
                            double lifetimeSec, int priority) {
    Request r;
    r.id = nextId_++;
    r.issuer = issuer; r.companion = companion_; r.target = target; r.intent = intent;
    r.priority = priority; r.issuedAt = now; r.expiresAt = now + lifetimeSec;

    if (!silentReason_.empty()) { r.state = RequestState::Failed; r.reason = silentReason_; log_.push_back(r); return r.id; }
    if (scripted_) { r.state = RequestState::Failed; r.reason = "Companion.Reason.InScene"; log_.push_back(r); return r.id; }

    if (const Request* active = Active()) {
        if (priority < active->priority) {
            r.state = RequestState::Failed; r.reason = "Companion.Reason.Busy"; log_.push_back(r); return r.id;
        }
        Request* a = Mutable(active->id);
        a->state = RequestState::Superseded;
        a->reason = "Companion.Reason.Superseded";
    }
    Verdict v = rule_ ? rule_(r) : Verdict{};
    r.reason = v.reason;
    r.state = v.kind == Verdict::Accept ? RequestState::Accepted
            : v.kind == Verdict::Defer ? RequestState::Deferred : RequestState::Failed;
    log_.push_back(r);
    return r.id;
}

void CompanionChannel::Tick(double now) {
    for (auto& r : log_) {
        if (!r.Active() || r.state == RequestState::Progressing) continue;
        if (now >= r.expiresAt) { r.state = RequestState::Failed; r.reason = "Companion.Reason.Expired"; continue; }
        if (r.state == RequestState::Deferred && rule_) {
            Verdict v = rule_(r);
            if (v.kind == Verdict::Accept) { r.state = RequestState::Accepted; r.reason.clear(); }
            else if (v.kind == Verdict::Refuse) { r.state = RequestState::Failed; r.reason = v.reason; }
        }
    }
}

bool CompanionChannel::BeginProgress(int id) {
    Request* r = Mutable(id);
    if (!r || r->state != RequestState::Accepted) return false;
    r->state = RequestState::Progressing;
    return true;
}

bool CompanionChannel::Complete(int id) {
    Request* r = Mutable(id);
    if (!r || (r->state != RequestState::Progressing && r->state != RequestState::Accepted)) return false;
    r->state = RequestState::Completed;
    return true;
}

bool CompanionChannel::Fail(int id, const std::string& reason) {
    Request* r = Mutable(id);
    if (!r || !r->Active()) return false;
    r->state = RequestState::Failed; r->reason = reason;
    return true;
}

void CompanionChannel::BeginScripted() {
    scripted_ = true;
    if (const Request* a = Active()) Fail(a->id, "Companion.Reason.InScene");
}

bool CompanionChannel::EndScripted() {
    if (!scripted_) return false;
    scripted_ = false;
    return true;
}

bool CompanionChannel::MaySpeak(const std::string& lineKey, double now, double cooldownSec) {
    auto it = lastSpoken_.find(lineKey);
    if (it != lastSpoken_.end() && now - it->second < cooldownSec) return false;
    lastSpoken_[lineKey] = now;
    return true;
}

std::string CompanionChannel::DebugString() const {
    const Request* r = log_.empty() ? nullptr : &log_.back();
    if (!r) return companion_ + ": no requests";
    return companion_ + ": #" + std::to_string(r->id) + " " + ToString(r->intent) + " -> " + r->target +
           " [" + ToString(r->state) + "] " + r->reason;
}

} // namespace kuru
