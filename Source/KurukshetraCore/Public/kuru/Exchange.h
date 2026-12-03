// The three-beat exchange: read a rival's intent, answer it, regain initiative.
// Time is passed in milliseconds, so behaviour is independent of frame rate.
#pragma once
#include <string>
#include <vector>

namespace kuru {

enum class Assist { Story, Heroic, Challenge };
enum class Answer { None, Brace, Evade, Act, Call };
enum class Phase { Idle, Anticipation, Response, Resolution, Recovery, Staggered, Finished };
enum class Grade { Clean, Imperfect, Missed };

struct RivalIntent {
    std::string cue;            // animation / sound / shape cue id
    Answer answer = Answer::Brace;
    Answer partial = Answer::None;  // an answer that works imperfectly
    float anticipationMs = 900;
};

struct ExchangeTuning {
    float responseWindowMs = 450;
    float inputBufferMs = 120;
    float resolutionMs = 350;
    float recoveryMs = 500;
    float staggerMs = 1200;
    int composureSegments = 3;
    bool autoRecover = false;       // Story: composure never empties
    int failsBeforeSkipOffer = 0;   // 0 = never offered
    static ExchangeTuning For(Assist a, bool firstLesson = false);
};

struct ExchangeEvent {
    enum Kind { CueStarted, WindowOpened, Graded, Staggered, Recovered, StillnessReady, Finished } kind;
    int beat = 0;
    Grade grade = Grade::Clean;
};

class Exchange {
public:
    Exchange(std::vector<RivalIntent> pattern, ExchangeTuning tuning);

    void Start();
    void Tick(float dtMs);
    // Records a press. Presses up to inputBufferMs before the window count.
    void Press(Answer a);
    // Spends earned stillness. Returns false if it is not ready.
    bool SpendStillness();
    void SetTuning(const ExchangeTuning& t) { tuning_ = t; }   // assists may change mid-encounter

    Phase CurrentPhase() const { return phase_; }
    int Beat() const { return beat_; }
    int Composure() const { return composure_; }
    bool StillnessReady() const { return stillness_; }
    bool SkipOffered() const { return tuning_.failsBeforeSkipOffer > 0 && staggers_ >= tuning_.failsBeforeSkipOffer; }
    bool Finished() const { return phase_ == Phase::Finished; }
    int CleanCount() const { return clean_; }
    int Staggers() const { return staggers_; }
    // True when the previous answer was imperfect: the rival presses, shortening this cue.
    bool Pressed() const { return pressed_; }
    std::vector<ExchangeEvent> DrainEvents();

private:
    void Enter(Phase p);
    void Resolve();
    std::vector<RivalIntent> pattern_;
    ExchangeTuning tuning_;
    Phase phase_ = Phase::Idle;
    float t_ = 0;                   // time in the current phase
    float bufferedAge_ = -1;        // ms since the buffered press, <0 when empty
    Answer buffered_ = Answer::None, given_ = Answer::None;
    int beat_ = 0, composure_ = 3, streak_ = 0, clean_ = 0, staggers_ = 0;
    bool stillness_ = false, pressed_ = false;
    std::vector<ExchangeEvent> events_;
};

} // namespace kuru
