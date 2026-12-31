#include "../Public/Radio.h"
#include <atomic>
#include <cstring>

namespace rally
{
namespace radio_impl
{
constexpr int Rate = 44100;
constexpr float dt = 1.0f / Rate;
constexpr int Rest = -128;

inline float Sin(double p) { return (float)std::sin(p * Tau); }

struct NoiseGen
{
    uint32_t S;
    float Next() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return S / 2147483648.0f - 1; }
};

/// Reads "0 . 3 -2": a number is a note, a dot is a rest.
inline void ParseBar(const char* s, int8_t out[16])
{
    for (int i = 0; i < 16; i++)
    {
        while (*s == ' ') s++;
        if (*s == '.' || !*s) { out[i] = (int8_t)Rest; if (*s) s++; continue; }
        const bool neg = *s == '-'; if (neg) s++;
        int v = 0; while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
        out[i] = (int8_t)(neg ? -v : v);
    }
}

/// One station's band: plays its songs in turn, for ever.
struct Player
{
    std::atomic<int> Song{ 0 };
    virtual ~Player() = default;
    virtual void Cue(int k) = 0;
    virtual void Sample(float& l, float& r) = 0;
};

// ---------------------------------------------------------------- phonk

/// Bell: four bars of sixteen steps, in semitones from the root. Roots: the bass note of each bar. Kick: x on the steps that hit.
struct PhonkSong { const char* Name; float Bpm, Root; int Roots[4]; const char *Kick, *Clap, *Hat; const char* Bell[4]; };
constexpr PhonkSong PhonkSongs[] =
{
    { "Night Stage", 138, 46.25f, { 0, 0, 0, -4 }, "x..x..x.x..x..x.", "....x.......x...", "x.x.x.x.x.x.x.xx", { "0 . . 0 . . 3 . . . 2 . 0 . -2 .", "0 . . 0 . . 3 . . . 5 . 3 . 2 .", "0 . . 0 . . 3 . . . 2 . 0 . -2 .", "-4 . . -4 . . 0 . . . -2 . . . -1 ." } },
    { "Black Ice", 130, 43.65f, { 0, 1, 0, 1 }, "x...x...x...x...", "....x.......x...", "..x...x...x...x.", { "12 . 12 . . 8 . . 7 . . 8 . . 7 .", "5 . 5 . . 3 . . 1 . . 3 . . 0 .", "12 . 12 . . 8 . . 7 . . 8 . . 7 .", "5 . 5 . . 3 . . 1 . 1 . 3 . 4 ." } },
    { "Handbrake", 145, 41.20f, { 0, 0, -4, -5 }, "x...x...x...x..x", "....x.......x...", "x.xxx.x.x.xxx.x.", { "0 . 3 . 7 . . 8 . . 7 . 3 . . .", "0 . 3 . 7 . . 10 . . 8 . 7 . . .", "-4 . 0 . 3 . . 8 . . 7 . 3 . . .", "-1 . 2 . 7 . . 8 . . 7 . 5 . 2 ." } },
    { "Midnight Service", 126, 49.00f, { 0, 3, -4, -5 }, "x.....x...x.....", "....x.......x..x", "x.x.x.xxx.x.x.x.", { "7 . . . 6 . . 7 . . 3 . . . 0 .", "7 . . . 6 . . 7 . . 10 . . . 8 .", "3 . . . 2 . . 3 . . 0 . . . -2 .", "-5 . . . -1 . . 2 . . -1 . . . . ." } },
    { "Redline", 150, 51.91f, { 0, 0, 0, -2 }, "x..x..x...x.x...", "....x.......x...", "x.x.x.x.x.x.xxxx", { "0 0 . 0 . 0 . 0 . . 1 . . 0 . .", "0 0 . 0 . 0 . 0 . . 3 . . 1 . .", "0 0 . 0 . 0 . 0 . . 1 . . 0 . .", "-2 -2 . -2 . -2 . -2 . . 2 . . 1 . ." } },
};
constexpr int PhonkCount = (int)(sizeof(PhonkSongs) / sizeof(PhonkSongs[0]));

enum class Part : uint8_t { Intro, Build, Drop, Break, Out };      // Drop is also the full part of the other stations
struct Section { Part What; int Bars; };
constexpr Section PhonkForm[] = { { Part::Intro, 4 }, { Part::Build, 4 }, { Part::Drop, 16 }, { Part::Break, 8 }, { Part::Drop, 16 }, { Part::Break, 8 }, { Part::Drop, 16 }, { Part::Out, 4 } };
constexpr int PhonkBars = 76;

/// Pitched cowbell lead, driven 808 bass, hard kick, clap and hats.
struct Phonk final : Player
{
    static constexpr int EchoLen = 32768;
    struct BellVoice { double A = 0, B = 0; float F = 0, Env = 0, Tap = 0, On = 0, Pan = 0; };
    int8_t bells[PhonkCount][4][16];
    int step = -1, bar = 0; double left = 0; int song = 0; float cut = 1; Part part = Part::Intro;
    NoiseGen rng{ 2463534242u };
    BellVoice bell[4]; int nextBell = 0;
    double kickPh = 0, bassPh = 0, padPh[6] = {};
    float kickT = 9, bassF = 45, bassTo = 45, bassEnv = 0, bassOn = 0, bassLp = 0, clapT = 9, hatEnv = 0, hatLen = 0, padEnv = 0, padTo = 0, padLp1 = 0, padLp2 = 0, hl = 0, hr = 0, padF[6] = {};
    float c1 = 0, c2 = 0, c3 = 0, n1 = 0, n2 = 0, lpL = 0, lpR = 0, dcL = 0, dcR = 0;
    float dl[EchoLen] = {}, dr[EchoLen] = {}; int di = 0;

    Phonk() { for (int s = 0; s < PhonkCount; s++) for (int b = 0; b < 4; b++) ParseBar(PhonkSongs[s].Bell[b], bells[s][b]); }
    static float Semi(float n) { return std::pow(2.0f, n / 12); }

    void SetSong(int k) { song = k; Song.store(k, std::memory_order_relaxed); }
    void Cue(int k) override
    {
        SetSong(k); step = -1; bar = 0; left = 0; bassEnv = padEnv = 0;
        std::memset(dl, 0, sizeof dl); std::memset(dr, 0, sizeof dr);
    }

    void Step()
    {
        if (++step >= 16) { step = 0; bar++; }
        if (bar >= PhonkBars) { SetSong((song + 1) % PhonkCount); bar = 0; }
        const PhonkSong& s = PhonkSongs[song];
        int b = bar, k = 0; while (b >= PhonkForm[k].Bars) b -= PhonkForm[k++].Bars;
        part = PhonkForm[k].What; const bool lastBar = b == PhonkForm[k].Bars - 1; const int four = bar & 3; left += Rate * 15.0 / s.Bpm;
        const bool drop = part == Part::Drop, fill = lastBar && step >= 12 && part != Part::Out;      // the beat drops out just before each change, so the change lands
        const float barRoot = Semi((float)s.Roots[four]);
        if (step == 0)
        {
            const float r = s.Root * 4 * barRoot, iv[3] = { 0, s.Roots[four] == 0 ? 3.0f : 4.0f, 7 };
            for (int i = 0; i < 6; i++) padF[i] = r * Semi(iv[i % 3]) * (i < 3 ? 0.9965f : 1.0035f);
        }
        padTo = part == Part::Break ? 1.0f : part == Part::Intro ? 0.8f : part == Part::Out ? 0.7f : part == Part::Build ? 0.6f : 0.35f;
        if (s.Kick[step] == 'x' && !fill && (drop || (part == Part::Out && b < 2)))
        {
            kickT = 0; kickPh = 0; const float to = s.Root * barRoot; bassTo = to; if (step == 0 || bassEnv < 0.1f) bassF = to; bassEnv = 1;
        }
        else if (drop && !fill && step == 14 && (bar & 1) == 1) { bassTo = s.Root * barRoot * 1.5f; bassEnv = std::max(bassEnv, 0.8f); }      // the slide up that 808 lines do at the end of a phrase
        if (part == Part::Break && step == 0) { bassTo = bassF = s.Root * barRoot; bassEnv = 0.75f; }
        if (s.Clap[step] == 'x' && (drop || part == Part::Build) && !fill) clapT = 0;
        if (part == Part::Build && lastBar && (step & 1) == 0 && step < 12) clapT = 0;
        if (s.Hat[step] == 'x' && (drop || part == Part::Build) && !fill) { const bool off = (step & 3) == 2; hatEnv = off ? 1.0f : 0.62f; hatLen = off ? 0.055f : 0.022f; }
        const int note = bells[song][four][step];
        if (note != Rest && !(part == Part::Break && b < 4 && (step & 1) == 1))
        {
            Hit(s.Root * 8 * Semi((float)note), 1, 0);
            if (drop && b >= 8 && (bar & 4) != 0) Hit(s.Root * 8 * Semi((float)note + 12), 0.35f, 0.5f);      // second half of a drop answers itself an octave up
        }
    }
    void Hit(float f, float vol, float pan) { BellVoice& v = bell[nextBell]; nextBell = (nextBell + 1) & 3; v.F = f; v.Env = vol; v.Tap = vol; v.On = 0; v.Pan = pan; }

    void Sample(float& l, float& r) override
    {
        if (--left <= 0) Step();

        // kick: a sine that falls fast, then holds low
        float kick = 0; kickT += dt;
        if (kickT < 0.35f) { kickPh += (47 + 150 * std::exp(-kickT * 38)) * dt; kick = std::tanh(2.3f * Sin(kickPh) * std::exp(-kickT * 9.5f)) * std::min(1.0f, (0.35f - kickT) * 20); }
        const float duck = 1 - 0.75f * std::exp(-kickT * 11);      // everything else ducks under the kick: the pumping is half the style

        // 808: a sine pushed hard into distortion, gliding between notes
        bassF += (bassTo - bassF) * 0.0009f; bassEnv *= 1 - 2.6f * dt; bassOn += (bassEnv - bassOn) * 0.01f; bassPh += bassF * dt; if (bassPh > 1) bassPh -= 1;
        const float bs = Sin(bassPh); bassLp += (std::tanh(3.8f * bs * bassOn + 0.35f * bassOn) * std::min(1.0f, bassOn * 2) - bassLp) * 0.17f; const float bass = bassLp * (0.4f + 0.6f * duck);

        // clap: three quick bursts and a tail, in one mid band
        float clap = 0; clapT += dt;
        if (clapT < 0.25f)
        {
            const float e = clapT < 0.027f ? std::exp(-std::fmod(clapT, 0.009f) * 260) : std::exp(-(clapT - 0.027f) * 26);
            c1 += (rng.Next() * e - c1) * 0.26f; c2 += (c1 - c2) * 0.26f; c3 += (c2 - c3) * 0.09f; clap = (c2 - c3) * 2.0f;
        }
        float hat = 0;
        if (hatEnv > 0.001f) { hatEnv *= 1 - dt / hatLen; const float n = rng.Next(); n1 += (n - n1) * 0.62f; n2 += (n1 - n2) * 0.45f; hat = (n1 - n2) * hatEnv; }

        // cowbell: two rounded square waves a fifth apart, a hard tap and a short ring
        float bl = 0, br = 0;
        for (BellVoice& v : bell)
        {
            if (v.Env < 0.0005f) continue;
            v.On += (1 - v.On) * 0.03f; v.Env *= 1 - 8.5f * dt; v.Tap *= 1 - 55 * dt; v.A += v.F * dt; v.B += v.F * 1.4983 * dt; if (v.A > 1) v.A -= 1; if (v.B > 1) v.B -= 1;
            const float x = (std::tanh(3 * Sin(v.A)) + 0.62f * std::tanh(3 * Sin(v.B))) * (0.55f * v.Env + 0.6f * v.Tap) * v.On; bl += x * (1 - v.Pan); br += x * (1 + v.Pan);
        }
        const float cutTo = part == Part::Intro ? 0.07f : part == Part::Build ? 0.16f : part == Part::Break ? 0.10f : part == Part::Out ? 0.08f : 0.66f;
        cut += (cutTo - cut) * 0.00004f; lpL += (bl - lpL) * cut; lpR += (br - lpR) * cut; hl += (lpL - hl) * 0.03f; hr += (lpR - hr) * 0.03f; bl = std::tanh((lpL - hl) * 1.5f); br = std::tanh((lpR - hr) * 1.5f);
        const int d = std::min(EchoLen - 1, (int)(Rate * 45 / PhonkSongs[song].Bpm)); const float el = dl[(di - d) & (EchoLen - 1)], er = dr[(di - d) & (EchoLen - 1)];
        dl[di] = bl * 0.5f + er * 0.42f; dr[di] = er * 0.1f + el * 0.42f; di = (di + 1) & (EchoLen - 1);

        // dark chord behind it all
        padEnv += (padTo - padEnv) * 0.00005f; float pl = 0, pr = 0;
        for (int i = 0; i < 6; i++) { padPh[i] += padF[i] * dt; if (padPh[i] > 1) padPh[i] -= 1; const float x = std::tanh(1.8f * Sin(padPh[i])); if (i < 3) pl += x; else pr += x; }
        padLp1 += (pl - padLp1) * 0.05f; padLp2 += (pr - padLp2) * 0.05f; const float pad = padEnv * duck * 0.075f;

        const float mid = kick * 0.56f + bass * 0.29f + clap * 0.66f, side = 0.6f + 0.4f * duck;
        l = mid + hat * 0.22f + (bl * 0.48f + el * 0.30f) * side + padLp1 * pad; r = mid + hat * 0.28f + (br * 0.48f + er * 0.30f) * side + padLp2 * pad;
        dcL += (l - dcL) * 0.003f; dcR += (r - dcR) * 0.003f; l = std::tanh((l - dcL) * 1.15f); r = std::tanh((r - dcR) * 1.15f);
    }
};

// ---------------------------------------------------------------- lo-fi, trance and house

constexpr int8_t ChordTypes[6][4] = { { 0, 3, 7, 12 }, { 0, 4, 7, 12 }, { 0, 3, 7, 10 }, { 0, 4, 7, 11 }, { 0, 4, 7, 10 }, { 3, 7, 10, 14 } };
enum ChordType : uint8_t { Min, Maj, Min7, Maj7, Dom7, Min9 };
struct Chord { int Root; ChordType Type; };
/// Key: midi note of the root. Chords: one a bar, as semitones above the root and a type. Lead: sixteen steps a bar, in semitones above the root.
struct BandSong { const char* Name; float Bpm; int Key; Chord Chords[4]; const char *Bass, *Stab; const char* Lead[4]; };
constexpr int BookSize = 3;
constexpr BandSong Books[3][BookSize] =
{
    { // lo-fi
        { "Rainy Service Park", 80, 38, { { 2, Min7 }, { 7, Dom7 }, { 0, Maj7 }, { 9, Min7 } }, "x......x..x.....", "x.........x.....", { ". . 9 . . . 5 . 2 . . . 5 . . .", "4 . . . 2 . . . -1 . . . . . . .", ". . 7 . . . 4 . 2 . . . 4 . . .", "0 . . . . . -3 . . . . . . . . ." } },
        { "Night Transit", 76, 45, { { 0, Min9 }, { 5, Min7 }, { 8, Maj7 }, { 7, Min7 } }, "x.....x...x.....", "x......x........", { "7 . . 3 . . 0 . . . 3 . . . . .", "5 . . 8 . . 7 . . . 5 . . . . .", "3 . . 0 . . . . 3 . 7 . . . . .", "2 . . . 5 . . . 2 . . . -2 . . ." } },
        { "Idle Hours", 84, 41, { { 0, Maj7 }, { 4, Min7 }, { 5, Maj7 }, { 5, Min7 } }, "x..x......x.....", "x.....x.........", { ". . 4 . 7 . . 11 . . 7 . . . 4 .", ". . 7 . . . 4 . 2 . . . . . . .", ". . 9 . . 7 . 5 . . . . 4 . . .", ". . 8 . . 5 . . 3 . . . . . . ." } },
    },
    { // trance
        { "Apex Horizon", 138, 45, { { 0, Min }, { 8, Maj }, { 3, Maj }, { 10, Maj } }, ".xxx.xxx.xxx.xxx", "x.xx.xx.x.xx.xx.", { "12 . . 7 . . 12 . . . 10 . 7 . . .", "8 . . 12 . . 8 . . . 7 . 8 . . .", "7 . . 10 . . 15 . . . 14 . 10 . . .", "10 . . 14 . . 10 . . . 14 . 17 . . ." } },
        { "Daybreak Stage", 140, 42, { { 0, Min }, { 8, Maj }, { 10, Maj }, { 7, Min } }, "..x...x...x...x.", "x..x..x.x..x..x.", { "15 . . . 14 . 12 . . . 7 . 12 . . .", "15 . . . 12 . 8 . . . 12 . 15 . . .", "14 . . . 17 . 14 . . . 10 . 14 . . .", "14 . . . 10 . 7 . . . 10 . 14 . . ." } },
        { "Long Straight", 136, 40, { { 0, Min }, { 5, Min }, { 8, Maj }, { 10, Maj } }, ".xxx.xxx.xxx.xxx", "x..x..x...x.x...", { "7 . 12 . 15 . 12 . 7 . 12 . 15 . . .", "8 . 12 . 17 . 12 . 8 . 12 . 17 . . .", "8 . 12 . 15 . 12 . 8 . 12 . 15 . . .", "10 . 14 . 17 . 14 . 10 . 14 . 19 . . ." } },
    },
    { // rally house
        { "Full Send", 128, 36, { { 0, Min7 }, { 0, Min7 }, { 5, Min7 }, { 10, Maj } }, "x.x...x...x..x..", "x..x..x...x.x...", { "12 . . 12 . . 15 . . . 12 . 10 . 7 .", "12 . . 12 . . 15 . . . 17 . 15 . 12 .", "12 . . 12 . . 15 . . . 12 . 8 . 5 .", "14 . . 14 . . 17 . . . 14 . 10 . 14 ." } },
        { "Flat Over Crest", 126, 43, { { 8, Maj7 }, { 10, Maj }, { 0, Min7 }, { 0, Min7 } }, "..x...x...x..xx.", "..x..x....x..x..", { "15 . 12 . . 15 . . 12 . . 8 . . 7 .", "14 . 10 . . 14 . . 17 . . 14 . . 10 .", "15 . 12 . . 10 . . 7 . . 10 . . 12 .", "7 . . . 10 . . . 12 . . . 15 . . ." } },
        { "Service Crew", 124, 45, { { 0, Min7 }, { 3, Maj7 }, { 5, Min7 }, { 7, Min7 } }, "x..x..x...x...x.", "x...x..x..x.x...", { "7 . . . . 10 . 12 . . . . 10 . 7 .", "7 . . . . 10 . 14 . . . . 10 . 7 .", "8 . . . . 12 . 15 . . . . 12 . 8 .", "7 . . . . 10 . 14 . . 12 . 10 . 5 ." } },
    },
};
constexpr Section LofiForm[] = { { Part::Intro, 4 }, { Part::Drop, 16 }, { Part::Break, 8 }, { Part::Drop, 16 }, { Part::Out, 4 } };
constexpr Section TranceForm[] = { { Part::Intro, 8 }, { Part::Build, 8 }, { Part::Drop, 16 }, { Part::Break, 8 }, { Part::Build, 8 }, { Part::Drop, 24 }, { Part::Out, 8 } };
constexpr Section HouseForm[] = { { Part::Intro, 8 }, { Part::Drop, 16 }, { Part::Break, 8 }, { Part::Drop, 24 }, { Part::Break, 8 }, { Part::Drop, 16 }, { Part::Out, 8 } };
constexpr const Section* BandForms[3] = { LofiForm, TranceForm, HouseForm };
constexpr int BandBars[3] = { 48, 80, 88 };

struct Mix { float Kick, Bass, Snare, Hat, Chord, Pluck; };
constexpr Mix BandMix[3] = { { 0.62f, 0.34f, 0.60f, 0.16f, 0.120f, 0.24f }, { 0.55f, 0.36f, 0.55f, 0.22f, 0.090f, 0.21f }, { 0.58f, 0.40f, 0.62f, 0.24f, 0.105f, 0.17f } };

/// The three styles share the instruments; the style (0 lo-fi, 1 trance, 2 house) decides how each is played.
struct Band final : Player
{
    static constexpr int EchoLen = 65536;
    struct Voice { double A = 0, B = 0; float F = 0, Env = 0, On = 0, Pan = 0, Amp = 0; };
    const int style; const BandSong* const book; const Section* const form; const int bars;
    int8_t leads[BookSize][4][16];
    int song = 0, step = -1, bar = 0; double left = 0; Part part = Part::Intro;
    NoiseGen rng{ 88172645u };
    float cf[4] = {}; double cp[4] = {}, cq[4] = {}, cr[4] = {}; float stab = 0, stabOn = 0, held = 0, heldTo = 0, open = 0, openTo = 0, sL1 = 0, sL2 = 0, sR1 = 0, sR2 = 0;
    double kickPh = 0, bassPh = 0, wow = 0;
    float kickT = 9, bassF = 50, bassEnv = 0, bassOn = 0, b1 = 0, b2 = 0, snT = 9, hatEnv = 0, hatLen = 0, n1 = 0, n2 = 0, c1 = 0, c2 = 0, c3 = 0, shakeEnv = 0, tone = 0, dcL = 0, dcR = 0, wL = 0, wR = 0;
    Voice pluck[8]; int nextV = 0; float dl[EchoLen] = {}, dr[EchoLen] = {}; int di = 0;

    explicit Band(int s) : style(s), book(Books[s]), form(BandForms[s]), bars(BandBars[s]) { for (int k = 0; k < BookSize; k++) for (int b = 0; b < 4; b++) ParseBar(book[k].Lead[b], leads[k][b]); }
    static float Hz(float midi) { return 440 * std::pow(2.0f, (midi - 69) / 12); }
    static float Hz(int midi) { return Hz((float)midi); }

    void SetSong(int k) { song = k; Song.store(k, std::memory_order_relaxed); }
    void Cue(int k) override
    {
        SetSong(k); step = -1; bar = 0; left = 0; stab = held = bassEnv = 0; for (Voice& v : pluck) v.Env = 0;
        std::memset(dl, 0, sizeof dl); std::memset(dr, 0, sizeof dr);
    }

    void Step()
    {
        if (++step >= 16) { step = 0; bar++; }
        if (bar >= bars) { SetSong((song + 1) % BookSize); bar = 0; }
        const BandSong& s = book[song];
        int b = bar, k = 0; while (b >= form[k].Bars) b -= form[k++].Bars;
        part = form[k].What; const int len = form[k].Bars, four = bar & 3, root = s.Chords[four].Root; const bool last = b == len - 1;
        double wait = Rate * 15.0 / s.Bpm; if (style == 0) wait *= (step & 1) == 0 ? 1.16 : 0.84; left += wait;      // lo-fi swings
        const bool full = part == Part::Drop, build = part == Part::Build, brk = part == Part::Break, intro = part == Part::Intro, out = part == Part::Out;
        const bool fill = last && step >= 12 && (full || build);
        int bass = s.Key + root; while (bass > (style == 0 ? 45 : 43)) bass -= 12;
        if (step == 0) for (int i = 0; i < 4; i++) { int m = s.Key + root + ChordTypes[s.Chords[four].Type][i]; while (m < 53) m += 12; while (m > 66) m -= 12; cf[i] = Hz(m); }
        openTo = intro || out ? 0.25f : build ? 0.3f + 0.7f * (b + step / 16.0f) / len : brk ? (style == 1 ? 0.35f + 0.4f * b / len : 0.35f) : 1.0f;
        // drums
        const bool kickNow = style == 0 ? step == 0 || step == 10 || (step == 7 && (bar & 1) == 1) : (step & 3) == 0;
        if (kickNow && !fill && (full || build || out || (style == 2 && intro && b >= 4))) { kickT = 0; kickPh = 0; }
        if ((step == 4 || step == 12) && (full || (style == 0 && out) || (style == 2 && build)) && !fill) snT = 0;
        if (build && b >= len - 2 && (last || (step & 1) == 0) && step < 14) snT = 0.012f;
        if (style == 0) { if ((step & 1) == 0 && (full || out)) { hatEnv = (step & 3) == 2 ? 0.7f : 0.42f; hatLen = 0.028f; } }
        else if ((step & 3) == 2 && !fill && (full || build || (style == 2 && !brk))) { hatEnv = 1; hatLen = style == 1 ? 0.075f : 0.060f; }
        else if (full && !fill) shakeEnv = (step & 1) == 1 ? 0.5f : 0.3f;
        // bass
        if (s.Bass[step] == 'x' && !fill && (full || (build && b >= 4) || (style == 0 && out))) { bassF = Hz(bass + (style == 2 && (step == 13 || step == 14) ? 12 : 0)); bassEnv = 1; }
        if (brk && step == 0 && style != 1) { bassF = Hz(bass); bassEnv = 0.8f; }
        // chords: struck, held, or chopped in time
        const bool hit = s.Stab[step] == 'x';
        if (style == 1) heldTo = intro ? 0.35f : brk ? 0.9f : hit ? 1.0f : 0.18f; else heldTo = brk && style == 2 ? 0.55f : 0.0f;
        if (style != 1 && hit && !(fill && style == 2) && !(style == 2 && intro && b < 4)) { stab = brk ? 0.7f : 1.0f; stabOn = 0; }
        // tune
        int top = s.Key; while (top < 55) top += 12;
        const bool sing = intro ? style == 0 && b >= 2 : build ? style != 1 || b >= 4 : brk ? true : out ? false : style != 2 || b >= 8;
        const int note = leads[song][four][step];
        if (sing && note != Rest) Hit(Hz(top + note), 1, (step & 4) == 0 ? -0.15f : 0.15f);
        if (style == 1 && (full || build) && (step & 1) == 1) { const float c = cf[(step >> 1) & 3]; Hit(c * ((step & 8) == 0 ? 2 : 4) / (c > 330 ? 2 : 1), 0.30f, (step & 2) == 0 ? 0.6f : -0.6f); }      // the rolling arpeggio under it
    }
    void Hit(float f, float amp, float pan) { Voice& v = pluck[nextV]; nextV = (nextV + 1) & 7; v.F = f; v.Env = 1; v.Amp = amp; v.On = 0; v.Pan = pan; }
    /// A sawtooth with its corner rounded off, so high notes stay clean.
    static float Saw(double& p, float inc)
    {
        p += inc; if (p >= 1) p -= 1; double x = 2 * p - 1;
        if (p < inc) { const double t = p / inc; x -= t + t - t * t - 1; } else if (p > 1 - inc) { const double t = (p - 1) / inc; x -= t * t + t + t + 1; }
        return (float)x;
    }

    void Sample(float& l, float& r) override
    {
        if (--left <= 0) Step();
        float kick = 0; kickT += dt;
        if (kickT < 0.35f)
        {
            const float low = style == 0 ? 52.0f : 49.0f; kickPh += (low + (style == 0 ? 70 : 165) * std::exp(-kickT * 40)) * dt;
            kick = std::tanh((style == 0 ? 1.2f : 2.0f) * Sin(kickPh) * std::exp(-kickT * (style == 0 ? 11 : 9))) * std::min(1.0f, (0.35f - kickT) * 20) * std::min(1.0f, kickT * 900);
        }
        const float pump = 1 - (style == 0 ? 0.30f : style == 1 ? 0.80f : 0.62f) * std::exp(-kickT * (style == 1 ? 8 : 11));
        // slow wobble of a worn tape, lo-fi only
        float bend = 1; if (style == 0) { wow += 0.55 * dt; if (wow > 1000) wow = 0; bend = 1 + 0.0032f * Sin(wow) + 0.0011f * Sin(wow * 7.3); }
        // bass
        bassEnv *= 1 - (style == 0 ? 2.2f : style == 1 ? 9.0f : 6.0f) * dt; bassOn += (bassEnv - bassOn) * 0.012f; const float inc = bassF * bend * dt; float bs;
        if (style == 0) { bassPh += inc; if (bassPh >= 1) bassPh -= 1; bs = std::tanh(1.5f * Sin(bassPh)) * bassOn; }
        else { const float w = Saw(bassPh, inc), cut = 0.018f + (style == 1 ? 0.060f : 0.085f) * bassOn * bassOn; b1 += (w - b1) * cut; b2 += (b1 - b2) * cut; bs = std::tanh(b2 * 1.9f + 0.55f * Sin(bassPh)) * bassOn; }
        // snare or clap
        float sn = 0; snT += dt;
        if (snT < 0.28f)
        {
            const float e = style == 0 ? std::exp(-snT * 30) : snT < 0.024f ? std::exp(-std::fmod(snT, 0.008f) * 240) : std::exp(-(snT - 0.024f) * 24), k = style == 0 ? 0.17f : 0.27f;
            c1 += (rng.Next() * e - c1) * k; c2 += (c1 - c2) * k; c3 += (c2 - c3) * 0.08f; tone += 185 * dt; if (tone > 1) tone -= 1;
            sn = (c2 - c3) * 1.9f + (style == 0 ? 0.30f * Sin(tone) * std::exp(-snT * 38) * std::min(1.0f, snT * 700) : 0.0f);
        }
        float hat = 0;
        if (hatEnv > 0.001f || shakeEnv > 0.001f) { hatEnv *= 1 - dt / std::max(0.01f, hatLen); shakeEnv *= 1 - dt / 0.022f; const float n = rng.Next(); n1 += (n - n1) * (style == 0 ? 0.45f : 0.66f); n2 += (n1 - n2) * 0.45f; hat = (n1 - n2) * (hatEnv + 0.45f * shakeEnv); }
        // chords
        open += (openTo - open) * 0.00003f; stab *= 1 - (style == 0 ? 1.5f : 6.5f) * dt; stabOn += (1 - stabOn) * 0.008f; held += (heldTo - held) * 0.0016f; float L = 0, R = 0;
        for (int i = 0; i < 4; i++)
        {
            const float f = cf[i] * bend * dt;
            if (style == 1) { const float m = Saw(cp[i], f), a = Saw(cq[i], f * 1.0062f), b = Saw(cr[i], f * 0.9941f); L += m * 0.6f + a; R += m * 0.6f + b; }
            else if (style == 0)      // electric piano
            {
                cp[i] += f; if (cp[i] >= 1) cp[i] -= 1; const float x = (float)std::sin(cp[i] * Tau + 0.75 * stab * stab * std::sin(cp[i] * 2 * Tau));
                L += x * (i % 2 == 0 ? 1.1f : 0.8f); R += x * (i % 2 == 0 ? 0.8f : 1.1f);
            }
            else      // house piano
            {
                cp[i] += f; if (cp[i] >= 1) cp[i] -= 1; cq[i] += f * 1.003; if (cq[i] >= 1) cq[i] -= 1;
                L += std::tanh(2.2f * Sin(cp[i])) + 0.45f * Sin(cq[i] * 2) + 0.30f * Sin(cp[i] * 4) * stab; R += std::tanh(2.2f * Sin(cq[i])) + 0.45f * Sin(cp[i] * 2) + 0.30f * Sin(cq[i] * 4) * stab;
            }
        }
        const float amp = style == 1 ? held : style == 0 ? stab * stabOn : stab * stabOn + held * 0.35f, cu = style == 1 ? 0.035f + 0.30f * open * open : style == 0 ? 0.16f : 0.10f + 0.25f * open;
        sL1 += (L * amp - sL1) * cu; sL2 += (sL1 - sL2) * cu; sR1 += (R * amp - sR1) * cu; sR2 += (sR1 - sR2) * cu;
        // plucked tune, with echo
        float pl = 0, pr = 0;
        for (Voice& v : pluck)
        {
            if (v.Env < 0.001f) continue;
            v.Env *= 1 - (style == 0 ? 3.2f : style == 1 ? 6.0f : 5.0f) * dt; v.On += (1 - v.On) * (style == 0 ? 0.006f : 0.02f); const float f = v.F * bend * dt; float x;
            v.A += f; if (v.A >= 1) v.A -= 1;
            if (style == 0) x = Sin(v.A) + 0.22f * Sin(v.A * 3) * v.Env * v.Env;
            else { v.B += f * 1.0045; if (v.B >= 1) v.B -= 1; const float bright = 0.8f + 2.0f * v.Env * v.Env; x = 0.62f * (std::tanh(bright * Sin(v.A)) + std::tanh(bright * Sin(v.B))) + 0.35f * v.Env * Sin(v.A * 2) + (style == 1 ? 0.28f * v.Env * Sin(v.B * 3) : 0.0f); }
            x *= v.Env * v.On * v.Amp; pl += x * (1 - v.Pan); pr += x * (1 + v.Pan);
        }
        const int d = std::min(EchoLen - 1, (int)(Rate * 45 / book[song].Bpm)); const float el = dl[(di - d) & (EchoLen - 1)], er = dr[(di - d) & (EchoLen - 1)], fb = style == 1 ? 0.46f : 0.32f;
        dl[di] = pl * 0.5f + er * fb; dr[di] = pr * 0.32f + el * fb; di = (di + 1) & (EchoLen - 1);

        const Mix& g = BandMix[style]; const float mid = kick * g.Kick + bs * g.Bass * pump + sn * g.Snare, sp = 0.35f + 0.65f * pump;
        l = mid + hat * g.Hat * 0.9f + sL2 * g.Chord * pump + (pl + el * 0.8f) * g.Pluck * sp; r = mid + hat * g.Hat * 1.1f + sR2 * g.Chord * pump + (pr + er * 0.8f) * g.Pluck * sp;
        if (style == 0) { wL += (l - wL) * 0.42f; wR += (r - wR) * 0.42f; l = wL; r = wR; }      // tape has no sparkle
        dcL += (l - dcL) * 0.003f; dcR += (r - dcR) * 0.003f; const float push = style == 0 ? 1.70f : 1.55f; l = std::tanh((l - dcL) * push); r = std::tanh((r - dcR) * push);
    }
};

constexpr const char* StationNames[Radio::StationCount] = { "Phonk", "Lo-fi", "Trance", "Rally house" };
constexpr float Trim[Radio::StationCount] = { 0.97f, 1.08f, 1.04f, 1.03f };
}

struct Radio::Impl
{
    radio_impl::Phonk phonk; radio_impl::Band lofi{ 0 }, trance{ 1 }, house{ 2 };
    radio_impl::Player* const bands[StationCount] = { &phonk, &lofi, &trance, &house };
    int on = 0; float gain = 0;      // audio thread only
    std::atomic<int> to{ 0 }, cue{ -1 }; std::atomic<float> level{ 0 };
};

const char* Radio::StationName(int station) { return radio_impl::StationNames[Clampi(station, 0, StationCount - 1)]; }
int Radio::TrackCount(int station) { return station == 0 ? radio_impl::PhonkCount : radio_impl::BookSize; }
const char* Radio::TrackName(int station, int track) { return station == 0 ? radio_impl::PhonkSongs[track].Name : radio_impl::Books[station - 1][track].Name; }
int Radio::TrackBars(int station, int) { return station == 0 ? radio_impl::PhonkBars : radio_impl::BandBars[station - 1]; }
float Radio::BarSeconds(int station, int track) { return 240 / (station == 0 ? radio_impl::PhonkSongs[track].Bpm : radio_impl::Books[station - 1][track].Bpm); }

Radio::Radio(int station, int firstTrack) : P(std::make_unique<Impl>())
{
    for (int i = 0; i < StationCount; i++) P->bands[i]->Cue((firstTrack + i) % TrackCount(i));
    P->on = Clampi(station, 0, StationCount - 1); P->to = P->on;
}
Radio::~Radio() = default;

void Radio::SetLevel(float level) { P->level.store(level, std::memory_order_relaxed); }
void Radio::Tune(int station) { P->cue = -1; P->to = (station % StationCount + StationCount) % StationCount; }
int Radio::Station() const { return P->to; }
int Radio::Track() const { const int c = P->cue; return c >= 0 ? c : P->bands[P->to]->Song.load(); }
void Radio::NextTrack() { P->cue = (Track() + 1) % TrackCount(P->to); }
std::string Radio::Title() const { const int s = Station(); return std::string(radio_impl::StationNames[s]) + ": " + TrackName(s, Clampi(Track(), 0, TrackCount(s) - 1)); }

void Radio::Sample(float& l, float& r)
{
    Impl& p = *P; l = r = 0; float want = p.level.load(std::memory_order_relaxed); int c = p.cue.load(std::memory_order_acquire); const int to = p.to.load(std::memory_order_acquire);
    if (p.on != to || c >= 0)
    {
        want = 0;
        if (p.gain < 0.0005f) { p.on = to; if (c >= 0) { p.bands[to]->Cue(c % TrackCount(to)); p.cue.compare_exchange_strong(c, -1); } }
    }
    p.gain += (want - p.gain) * 0.00035f; if (want <= 0 && p.gain < 0.0004f) return;
    p.bands[p.on]->Sample(l, r); const float g = p.gain * radio_impl::Trim[p.on]; l *= g; r *= g;
}
}
