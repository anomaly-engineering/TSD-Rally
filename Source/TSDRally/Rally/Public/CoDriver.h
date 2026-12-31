// Turns a stage's notes into spoken calls and decides when to say them. Speech is put together from recordings that come with the game; anything they lack is spoken by the voice built into Windows.
#pragma once
#include "Num.h"
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace rally
{
/// 44.1 kHz mono samples. The same type as in Audio.h.
using SpeechClip = std::shared_ptr<const std::vector<float>>;

/// One pace note as the co-driver needs it. Dir 0 is not a corner. Text as on screen, in capitals: "LEFT 4", "JUMP", "ICE LEFT".
struct CallNote { double S = 0, End = 0; int Dir = 0; std::string Text; };

/// All of it belongs to the game thread. The voice runs on its own quiet thread, which starts when first needed.
class RALLYCORE_API CoDriver
{
public:
    struct Call { double S; std::string Text; };

    /// recordings: the file made by Tools/voice.py. Without it the Windows voice says everything.
    explicit CoDriver(std::filesystem::path recordings = {});
    /// Waits for the phrase being spoken into memory, usually well under half a second.
    ~CoDriver();
    CoDriver(const CoDriver&) = delete;
    CoDriver& operator=(const CoDriver&) = delete;

    /// Notes in driving order.
    static std::vector<Call> Plan(const std::vector<CallNote>& notes, double finishS);
    /// What is said on passing a control, by how many seconds late (or early, below zero).
    static std::string Verdict(double late);

    /// Takes on a new stage and starts recording its calls.
    void Use(const std::vector<CallNote>& notes, double finishS);
    const std::vector<Call>& Calls() const;
    /// The call to start now, or null. Timed so it ends about two seconds before the corner. s: metres along the stage, speed: m/s, busy: still talking. Valid until the next Use.
    const Call* Step(double s, double speed, bool busy);

    /// Records every possible Verdict.
    void Warm();
    /// Records calls ahead of time, for the stages still to come.
    void Prepare(const std::vector<Call>& calls);
    /// True when everything asked for so far has been recorded, or has failed.
    bool Ready() const;
    /// The recording of a phrase, or null if it is not ready.
    SpeechClip Clip(const std::string& text) const;
    /// Empty when all is well; otherwise why there is no voice.
    std::string Error() const;
    /// How many phrases had to be spoken by the Windows voice.
    int Spoken() const;

private:
    struct Impl;
    std::unique_ptr<Impl> P;
};
}
