// Call and Answer: the life of one request from the player to a companion.
#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace kuru {

enum class Intent { ComeAlongside, HoldHere, TakeUsAround, BringMeBack, LetMeDown };
const char* ToString(Intent i);

enum class RequestState { Pending, Accepted, Progressing, Deferred, Completed, Superseded, Failed };
const char* ToString(RequestState s);

struct Request {
    int id = 0;
    std::string issuer, companion, target;
    Intent intent = Intent::HoldHere;
    int priority = 0;
    double issuedAt = 0, expiresAt = 0;
    RequestState state = RequestState::Pending;
    std::string reason;         // localisation key explaining a delay, refusal or failure
    bool Active() const { return state == RequestState::Pending || state == RequestState::Accepted ||
                                 state == RequestState::Progressing || state == RequestState::Deferred; }
};

struct Verdict {
    enum Kind { Accept, Defer, Refuse } kind = Accept;
    std::string reason;
};

// Decides whether the companion can act on a request right now.
using Eligibility = std::function<Verdict(const Request&)>;

class CompanionChannel {
public:
    explicit CompanionChannel(std::string companion, Eligibility rule = nullptr)
        : companion_(std::move(companion)), rule_(std::move(rule)) {}

    // Returns the request id. An equal-or-higher priority request supersedes the active one.
    // While a scripted sequence owns the companion the request fails with a reason.
    int Issue(const std::string& issuer, Intent intent, const std::string& target, double now,
              double lifetimeSec = 12.0, int priority = 0);
    void Tick(double now);                      // expires stale requests, retries deferred ones
    bool BeginProgress(int id);
    bool Complete(int id);
    bool Fail(int id, const std::string& reason);

    // The companion does not answer (story silence). Requests fail with this reason until cleared.
    void SetSilent(const std::string& reasonKey) { silentReason_ = reasonKey; }
    void ClearSilent() { silentReason_.clear(); }

    void BeginScripted();                       // a sequence takes the companion
    bool EndScripted();                         // returns authority; true only the first time

    // Rate limit for spoken acknowledgements so lines do not repeat.
    bool MaySpeak(const std::string& lineKey, double now, double cooldownSec = 20.0);

    const Request* Active() const;
    const Request* Find(int id) const;
    const std::vector<Request>& History() const { return log_; }
    std::string DebugString() const;
private:
    Request* Mutable(int id);
    std::string companion_;
    Eligibility rule_;
    std::vector<Request> log_;
    std::map<std::string, double> lastSpoken_;
    std::string silentReason_;
    bool scripted_ = false;
    int nextId_ = 1;
};

} // namespace kuru
