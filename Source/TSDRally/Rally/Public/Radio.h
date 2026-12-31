// The car radio: four stations of original music, all played live from written patterns.
#pragma once
#include "Num.h"
#include <memory>
#include <string>

namespace rally
{
/// Makes 44.1 kHz stereo. Sample belongs to the audio thread; everything else may be called from the game thread.
/// Changing station or track dips to silence first, so nothing clicks.
class RALLYCORE_API Radio
{
public:
    static constexpr int StationCount = 4;
    static const char* StationName(int station);
    static int TrackCount(int station);
    static const char* TrackName(int station, int track);
    static int TrackBars(int station, int track);
    static float BarSeconds(int station, int track);

    /// Every station starts on track firstTrack, wrapped to how many it has. Pass a random number for variety.
    explicit Radio(int station = 0, int firstTrack = 0);
    ~Radio();
    Radio(const Radio&) = delete;
    Radio& operator=(const Radio&) = delete;

    /// 0 for silent. At silence the music waits, and carries on from the same beat.
    void SetLevel(float level);
    /// Any number; wraps round the stations.
    void Tune(int station);
    void NextTrack();
    int Station() const;
    int Track() const;
    /// "Station: track", as shown to the player.
    std::string Title() const;

    void Sample(float& l, float& r);

private:
    struct Impl;
    std::unique_ptr<Impl> P;
};
}
