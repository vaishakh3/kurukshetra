#include "kuru/Exchange.h"
#include <algorithm>

namespace kuru {

ExchangeTuning ExchangeTuning::For(Assist a, bool firstLesson) {
    ExchangeTuning t;
    switch (a) {
        case Assist::Story: t.responseWindowMs = 900; t.autoRecover = true; t.failsBeforeSkipOffer = 2; break;
        case Assist::Heroic: t.responseWindowMs = 450; t.failsBeforeSkipOffer = 4; break;
        case Assist::Challenge: t.responseWindowMs = 300; t.inputBufferMs = 90; break;
    }
    if (firstLesson) t.responseWindowMs = std::max(t.responseWindowMs, 700.f);
    return t;
}

Exchange::Exchange(std::vector<RivalIntent> pattern, ExchangeTuning tuning)
    : pattern_(std::move(pattern)), tuning_(tuning), composure_(tuning.composureSegments) {}

void Exchange::Enter(Phase p) { phase_ = p; t_ = 0; }

void Exchange::Start() {
    beat_ = 0; composure_ = tuning_.composureSegments; streak_ = clean_ = 0;
    stillness_ = pressed_ = false; buffered_ = given_ = Answer::None; bufferedAge_ = -1;
    if (pattern_.empty()) { Enter(Phase::Finished); events_.push_back({ExchangeEvent::Finished, 0, Grade::Clean}); return; }
    Enter(Phase::Anticipation);
    events_.push_back({ExchangeEvent::CueStarted, 0, Grade::Clean});
}

void Exchange::Press(Answer a) {
    if (a == Answer::None) return;
    if (phase_ == Phase::Response) { if (given_ == Answer::None) given_ = a; return; }
    if (phase_ == Phase::Anticipation) { buffered_ = a; bufferedAge_ = 0; }
    // Presses during resolution, recovery or stagger are dropped, never queued into the next beat.
}

bool Exchange::SpendStillness() {
    if (!stillness_ || phase_ == Phase::Finished) return false;
    stillness_ = false; streak_ = 0;
    return true;
}

void Exchange::Resolve() {
    const RivalIntent& intent = pattern_[beat_];
    Grade g = given_ == intent.answer ? Grade::Clean
            : (given_ != Answer::None && given_ == intent.partial) ? Grade::Imperfect : Grade::Missed;
    events_.push_back({ExchangeEvent::Graded, beat_, g});
    pressed_ = g == Grade::Imperfect;
    if (g == Grade::Clean) {
        ++clean_;
        if (++streak_ >= 3 && !stillness_) { stillness_ = true; events_.push_back({ExchangeEvent::StillnessReady, beat_, g}); }
    } else {
        streak_ = 0;
        if (g == Grade::Missed) {
            composure_ = std::max(composure_ - 1, tuning_.autoRecover ? 1 : 0);
            if (composure_ == 0) {
                ++staggers_;
                events_.push_back({ExchangeEvent::Staggered, beat_, g});
                Enter(Phase::Staggered);
                return;
            }
        }
    }
    Enter(Phase::Resolution);
}

void Exchange::Tick(float dtMs) {
    // Consume time across as many phase boundaries as dt covers, so a long frame
    // behaves like several short ones.
    while (dtMs > 0 && phase_ != Phase::Idle && phase_ != Phase::Finished) {
        float limit = 0;
        switch (phase_) {
            case Phase::Anticipation: limit = pattern_[beat_].anticipationMs * (pressed_ ? 0.75f : 1.f); break;
            case Phase::Response: limit = tuning_.responseWindowMs; break;
            case Phase::Resolution: limit = tuning_.resolutionMs; break;
            case Phase::Recovery: limit = tuning_.recoveryMs; break;
            case Phase::Staggered: limit = tuning_.staggerMs; break;
            default: return;
        }
        if (phase_ == Phase::Response && given_ != Answer::None) { Resolve(); continue; }
        const float step = std::min(dtMs, limit - t_);
        t_ += step; dtMs -= step;
        if (bufferedAge_ >= 0) bufferedAge_ += step;
        if (t_ < limit) break;

        switch (phase_) {
            case Phase::Anticipation:
                Enter(Phase::Response);
                given_ = (bufferedAge_ >= 0 && bufferedAge_ <= tuning_.inputBufferMs) ? buffered_ : Answer::None;
                buffered_ = Answer::None; bufferedAge_ = -1;
                events_.push_back({ExchangeEvent::WindowOpened, beat_, Grade::Clean});
                break;
            case Phase::Response: Resolve(); break;
            case Phase::Staggered:
                // Guaranteed way out: composure returns and the rival moves to the next
                // intent. Repeating the missed beat would trap a player who cannot answer it.
                composure_ = 1; pressed_ = false;
                events_.push_back({ExchangeEvent::Recovered, beat_, Grade::Clean});
                Enter(Phase::Recovery);
                break;
            case Phase::Resolution: Enter(Phase::Recovery); break;
            case Phase::Recovery:
                if (++beat_ >= static_cast<int>(pattern_.size())) {
                    Enter(Phase::Finished);
                    events_.push_back({ExchangeEvent::Finished, beat_, Grade::Clean});
                } else {
                    given_ = Answer::None;
                    Enter(Phase::Anticipation);
                    events_.push_back({ExchangeEvent::CueStarted, beat_, Grade::Clean});
                }
                break;
            default: break;
        }
    }
}

std::vector<ExchangeEvent> Exchange::DrainEvents() {
    std::vector<ExchangeEvent> out;
    out.swap(events_);
    return out;
}

} // namespace kuru
