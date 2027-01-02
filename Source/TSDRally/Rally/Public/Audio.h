// Synthesised engine, surface and tyre sound, mixed with the radio and the co-driver. No sound device in here: Render fills a buffer.
#pragma once
#include "Num.h"
#include "Radio.h"
#include <memory>
#include <vector>

namespace rally
{
/// A co-driver call: 44.1 kHz mono samples.
using SpeechClip = std::shared_ptr<const std::vector<float>>;

/// Same order as the stage's surfaces.
enum class AudioSurface : uint8_t { Gravel, Tarmac, Grass, Snow, Ice, Sand };
enum class EngineNote : uint8_t { FlatFour, V6, InlineFour };

struct AudioWheel
{
    bool Ground = false;
    float Slip = 0;             // combined slip, 1 = peak grip
    float Load = 0;             // vertical load, N
    float SuspSpeed = 0;        // suspension speed, m/s
    AudioSurface Surface = AudioSurface::Gravel;
};

/// What the sound needs to know of the car, once a picture frame. Wheels: front left, front right, rear left, rear right.
struct AudioFrame
{
    AudioWheel Wheels[4];
    float Rpm = 1100;
    float Throttle = 0;         // 0..1
    float Speed = 0;            // length of the velocity vector, m/s
    float Boost = 0;            // turbo, 0..1
    float Impact = 0;           // the car's decaying impact strength; above 0.3 it thumps
    float Rustle = 0, Snap = 0, Clank = 0;      // branches along the body, wood breaking, stone on metal: 0..1
    EngineNote Engine = EngineNote::FlatFour;
};

/// What the synthesis itself runs on, worked out from an AudioFrame. The defaults are a car idling before the first frame.
struct AudioInputs
{
    float Rpm = 1100, Load = 0, Speed = 0, Scrub = 0, Squeal = 0, Slide = 0, Soft = 0, Tarmac = 0, Ground = 1, Boost = 0, Bump = 0, Hit = 0, Rustle = 0, Snap = 0, Clank = 0;
    EngineNote Engine = EngineNote::FlatFour;
};

/// Render belongs to one audio thread, everything else to one game thread. Neither ever waits for the other.
class RALLYCORE_API Audio
{
public:
    /// The synthesis always runs at 44.1 kHz, which its filters are tuned for; any other rate is resampled from that.
    explicit Audio(int sampleRate = 44100, int station = 0, int firstTrack = 0);
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    /// Audio thread. Writes frames * 2 floats, within -1..1. Takes no locks and allocates nothing.
    void Render(float* interleavedStereo, int frames);

    void SetFrame(const AudioFrame& frame);
    static AudioInputs Derive(const AudioFrame& frame);
    void SetInputs(const AudioInputs& inputs);

    /// Volumes 0..1 as the player sets them. Mute (menu, pause) also holds the radio and a co-driver call until it is lifted.
    void SetMix(float volume, bool mute, bool musicOn, float musicVolume);

    /// Plays a co-driver call over the car, which drops back a little meanwhile. Null stops it.
    void Say(SpeechClip clip);
    bool Talking() const;

    Radio& Tuner();

    /// For tests, before the first Render: level of the exhaust, tyre grip and combustion parts.
    void SetParts(float exhaust, float grip, float rasp);

private:
    struct Impl;
    std::unique_ptr<Impl> P;
};
}
