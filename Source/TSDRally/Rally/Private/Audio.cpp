#include "../Public/Audio.h"
#include <atomic>
#include <cstring>

namespace rally
{
namespace audio_impl
{
constexpr int Rate = 44100, Block = 512;
constexpr float TauF = 6.28318530717958647692f;
constexpr float MusicMix = 1.0f, DirtVol = 0.66f, StoneVol = 1.78f;
constexpr double OutputScale = 30000.0 / 32768;      // the original wrote 16-bit samples up to 30000

struct Reso
{
    float x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    float Run(float x, float f, float q)
    {
        const float w = f / Rate * TauF, r = 1 - w / (2 * q), y = (1 - r * r) * 0.5f * (x - x2) + 2 * r * std::cos(w) * y1 - r * r * y2;
        x2 = x1; x1 = x; y2 = y1; y1 = y; return y;
    }
};

struct NoiseGen
{
    uint32_t S;
    float Next() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return (S / 2147483648.0f) - 1; }
    float Unit() { return (Next() + 1) * 0.5f; }
};

// Where in a turn each cylinder fires, and how hard.
constexpr float FireFlat[] = { 0.02f, 0.235f, 0.50f, 0.775f }, AmpFlat[] = { 1.0f, 0.78f, 0.94f, 0.72f };
constexpr float Fire4[] = { 0.02f, 0.27f, 0.52f, 0.77f }, Amp4[] = { 0.90f, 0.82f, 0.88f, 0.84f };
constexpr float Fire6[] = { 0.02f, 0.187f, 0.353f, 0.52f, 0.687f, 0.853f }, Amp6[] = { 0.74f, 0.60f, 0.72f, 0.58f, 0.75f, 0.61f };
// Tyre carcass.
constexpr float CarcHz[] = { 88, 176, 305, 515, 830 }, CarcQ[] = { 3, 3.5f, 3.5f, 3.5f, 3 }, CarcAmp[] = { 0.60f, 0.85f, 0.95f, 0.80f, 0.60f };
// Three sizes of stone: thump, knock and tick. Each is a smooth push of a given length; the car's floor does the rest.
constexpr float StoneRate[] = { 30, 230, 660 }, StoneMs[] = { 1.0f, 0.30f, 0.09f }, StoneAmp[] = { 1.10f, 0.72f, 0.46f };
constexpr float FloorHz[] = { 74, 128, 211, 337, 523, 742, 1060, 1480, 2250 }, FloorQ[] = { 3.5f, 4.5f, 5.5f, 6, 6, 6, 5.5f, 5, 4 }, FloorAmp[] = { 0.70f, 0.85f, 0.90f, 0.95f, 0.95f, 0.90f, 0.78f, 0.62f, 0.42f };

/// The car's sound, one sample at a time. Audio thread only.
struct CarSynth
{
    AudioInputs In; float Volume = 0.5f; bool Mute = false;
    float ExhaustVol = 1, GripVol = 0.58f, RaspVol = 1;
    float Side = 0, eSide = 0, volNow = 0;
    float thump = 0; double tp = 0;
    float snap = 0, clank = 0, brush = 0, twig1 = 0, twig2 = 0; int snapAt = 0, snapLeft = 0; Reso wood[3], metal[4];      // hitting what stands beside the road

    double ph = 0, whistle = 0, sq1 = 0, sq2 = 0, whine = 0;
    float rpm = 1100, load = 0, lpE = 0, g1 = 0, g2 = 0, g3 = 0, kn = 0, bNow = 0, bAvg = 0, sideLp = 0, squeal = 0, slide = 0, soft = 0, pitch = 800, jit = 0, drift = 0, rough = 0;
    float rollNow = 0, boost = 0, rl1 = 0, rl2 = 0, rl3 = 0, wob = 0, wob2 = 0, crack = 0, thin = 0, cabLp = 0;
    float scrub = 0, tarNow = 0, catchTo = 1, catchNow = 1, st1 = 0, st2 = 0, sp1 = 0, sp2 = 0, gLp = 0, patch = 1, patchTo = 1, patchFast = 1, bite = 0.8f, biteTo = 0.8f;
    float puff = 0, popE = 0, heat = 0, exLp = 0; int fired = 0;
    float ra[4] = {}, rb[4] = {}, push1[3] = {}, push2[3] = {}, cab[2048] = {}, echo[1024] = {}; int ci = 0, ei = 0;
    Reso rasp1, rasp2, rasp3, pipe1, pipe2, pipe3, carcass[5], floor[9];
    NoiseGen dirtNoise{ 1 }, engNoise{ 77 };      // the engine has its own, so it never disturbs the dirt

    void Hit(float hit) { if (hit > thump || (hit > 0 && tp > 0.25)) { thump = hit; tp = 0; } }

    void Break(float wood_, float stone) { if (wood_ > snap * 0.5f && wood_ > 0.05f) { snap = wood_; snapLeft = 2 + (int)(wood_ * 4); snapAt = 0; } if (stone > 0.05f) clank = std::max(clank, stone); }

    /// Wood that breaks is a few dry cracks one after the other; twigs along the doors are many small taps; stone rings the floor once. Single pushes again and no noise.
    float Scenery()
    {
        brush += (In.Rustle - brush) * 0.0015f; float w = 0, m = 0;
        if (snapLeft > 0 && --snapAt <= 0) { w = snap * (0.6f + 0.6f * engNoise.Unit()) * 22; snapLeft--; snapAt = (int)(Rate * (0.008f + 0.045f * engNoise.Unit())); snap *= 0.8f; }
        if (brush > 0.01f && engNoise.Unit() < brush * (14 + 1.2f * std::min(In.Speed, 30.0f)) / Rate) { const float u = engNoise.Unit(); w += brush * (0.5f + 3.5f * u * u * u); }
        if (clank > 0) { m = clank * 16; clank = 0; }
        twig1 += (w - twig1) * 0.30f; twig2 += (twig1 - twig2) * 0.30f;
        const float a = wood[0].Run(twig2, 310, 2.5f) + 0.8f * wood[1].Run(twig2, 720, 3) + 0.45f * wood[2].Run(twig2, 1450, 3), b = metal[0].Run(m, 145, 6) + 0.7f * metal[1].Run(m, 390, 9) + 0.5f * metal[2].Run(m, 870, 12) + 0.3f * metal[3].Run(m, 1630, 14);
        return 0.8f * std::tanh(a * 1.6f + b * 1.5f);
    }

    float Sample()
    {
        rpm += (In.Rpm - rpm) * 0.004f; load += (In.Load - load) * 0.002f; volNow += ((Mute ? 0 : Volume) - volNow) * 0.001f;
        ph += rpm / 120.0 / Rate; if (ph >= 1) ph -= 1; const float n = dirtNoise.Next();
        // No two firings are alike. Timing and strength wander a little, which blurs each note the way a real engine does; without it the sound is an organ.
        const float n2 = engNoise.Next(); wob += (n2 - wob) * 0.012f; wob2 += (engNoise.Next() - wob2) * 0.004f;
        const double a = ph * 2 * HalfTurn + (wob * 1.5 + wob2 * 1.4) * std::min(1.0f, rpm / 800);
        using std::sin; double e;
        if (In.Engine == EngineNote::V6)      // smooth and even, growling at three pulses a turn
            e = 0.52 * sin(a * 6) + 0.38 * sin(a * 3 + 0.5) + 0.16 * sin(a * 2 + 2.2) + 0.20 * sin(a * 5 + 0.9) + 0.18 * sin(a * 7 + 1.6) + 0.12 * sin(a * 8 + 2.7) + 0.22 * sin(a * 12 + 1.9) + 0.18 * sin(a * 9 + 0.8) + 0.15 * sin(a * 1.0 + 0.3) + 0.12 * sin(a * 4 + 1.2) + 0.10 * sin(a * 18 + 0.6);
        else if (In.Engine == EngineNote::InlineFour)      // even firing, a harder, buzzier note without the burble
            e = 0.60 * sin(a * 4) + 0.20 * sin(a * 2 + 0.6) + 0.12 * sin(a * 6 + 0.3) + 0.30 * sin(a * 8 + 2) + 0.16 * sin(a * 12 + 0.7) + 0.08 * sin(a * 3 + 1.1) + 0.09 * sin(a * 16 + 1) + 0.07 * sin(a + 0.4);
        else      // flat-four with uneven manifold: strong half orders give the burble
            e = 0.50 * sin(a * 4) + 0.42 * sin(a * 2 + 0.6) + 0.30 * sin(a * 3 + 1.1) + 0.26 * sin(a * 6 + 0.3) + 0.2 * sin(a + 0.4) + 0.22 * sin(a * 8 + 2) + 0.13 * sin(a * 12) + 0.10 * sin(a * 5) + 0.07 * sin(a * 16 + 1);
        const float sway = Clampf(1 + 5.5f * wob2 * std::min(1.0f, rpm / 800), 0.55f, 1.45f);      // applied after the shaping: before it, the loud moments were squared off and crackled
        const float en = (float)std::tanh(e * (0.62 + 0.22 * load) + n * 0.05f * load) * (1.18f + 0.42f * load) * sway; lpE += (en - lpE) * (0.10f + 0.30f * load);
        const float grit = std::min(1.0f, In.Speed / 32) * In.Ground;
        rollNow += (grit * (1 - 0.8f * In.Tarmac) - rollNow) * 0.0025f; boost += (In.Boost - boost) * 0.002f;      // eased over about 10 ms: a wheel lifting or changing surface used to switch the level in one step, which clicks
        // The order of these calls matters: they share the random numbers, and the exhaust sets off the rasp.
        const float stones = Dirt(n, rollNow), dirt = stones * DirtVol + Grip();
        whistle += (2600 + boost * 5200) / Rate; if (whistle > 1) whistle -= 1; const float tw = (float)sin(whistle * 6.2832) * 0.018f * boost;
        tp += 1.0 / Rate; const float th2 = thump * (float)(sin(2 * HalfTurn * 62 * tp) * std::exp(-tp * 16)); if (tp > 0.4) thump = 0;
        const float pipe = Exhaust(), rasp = Rasp(n2);
        float engine = Cabin(lpE * (0.29f + 0.20f * load) * 1.06f + pipe * ExhaustVol * 1.06f + rasp); engine = 1.7f * std::tanh(engine / 1.7f);
        return engine + dirt + Tyres(n) + tw + th2 * 0.7f + Scenery() * 0.6f;
    }

    /// What each firing adds above the note: combustion crack, valve gear and intake. It comes in bursts at the firing rate, so it reads as engine and not as hiss. Plus the faint whine of rally gears.
    float Rasp(float n)
    {
        crack *= 1 - (330 + rpm * 0.05f) / Rate; const float x = n * crack * (0.35f + 0.65f * load) * std::min(1.0f, rpm / 2600);
        whine += (In.Speed * 41 + 20) / Rate; if (whine > 1) whine -= 1;
        const float w = (float)(std::sin(whine * Tau) + 0.4 * std::sin(whine * 2 * Tau + 1)) * 0.002f * std::min(1.0f, In.Speed / 10) * (0.4f + 0.6f * load) * std::min(1.0f, rpm / 2600);
        const float y = std::tanh(rasp1.Run(x, 800, 0.9f) * 1.0f + rasp2.Run(x, 1500, 1.0f) * 1.25f + rasp3.Run(x, 2400, 1.2f) * 0.75f) * 0.42f;
        rl1 += (y - rl1) * 0.30f; rl2 += (rl1 - rl2) * 0.30f; rl3 += (rl2 - rl3) * 0.42f; return rl3 * RaspVol + w;      // nothing left above about 4 kHz, where noise turns to hiss
    }

    /// Rubber working against the road before it lets go: it grabs and slips in small jerks, never evenly, and each jerk shakes the tyre and the floor.
    /// More grip used means more, sharper jerks. No steady pitch, which sounds like an electric motor, and no noise, which sounds like static.
    float Grip()
    {
        scrub += (In.Scrub - scrub) * 0.0016f; tarNow += (In.Tarmac - tarNow) * 0.002f; if (scrub < 0.003f) return 0;
        const float rate = 34 + 14 * tarNow + 52 * scrub + 0.25f * std::min(In.Speed, 45.0f), a = 0.030f + 0.045f * scrub; float hit = 0;
        if (--st1 <= 0) { const float u = engNoise.Unit(), w = engNoise.Unit(); st1 = Rate / rate * (0.35f + 1.3f * u); hit += 0.45f + 1.0f * w * w; }
        if (--st2 <= 0) { const float u = engNoise.Unit(), w = engNoise.Unit(); st2 = Rate / (rate * 0.71f) * (0.35f + 1.3f * u); hit -= 0.45f + 1.0f * w * w; }
        sp1 += (hit / a - sp1) * a; sp2 += (sp1 - sp2) * a; float o = 0;
        for (int k = 0; k < 5; k++) o += carcass[k].Run(sp2, CarcHz[k] * (1 + 0.12f * scrub), CarcQ[k]) * CarcAmp[k] * (k < 3 ? 1 : 0.4f + 0.6f * tarNow);
        if (engNoise.Unit() < 9.0f / Rate) catchTo = 0.55f + 0.95f * (engNoise.Next() + 1) * 0.5f;      // the tread catches and lets go, a few times a second
        catchNow += (catchTo - catchNow) * 0.002f;
        gLp += (o - gLp) * 0.4f; return catchNow * scrub * (1 - 0.45f * squeal) * GripVol * std::tanh(gLp * 4.5f);
    }

    /// The engine as heard inside: boom below about 90 Hz held back, and a late echo off the glass that differs from ear to ear.
    float Cabin(float x)
    {
        thin += (x - thin) * 0.0085f; x -= thin * 0.62f; cab[ci] = x; auto tap = [this](int d) { return cab[(ci - d) & 2047]; };
        const float e = 0.55f * tap(197) - 0.48f * tap(431) + 0.42f * tap(709) - 0.30f * tap(1187); ci = (ci + 1) & 2047;
        cabLp += (e - cabLp) * 0.45f; eSide = cabLp * 0.56f; return x;
    }

    /// One puff per firing, unevenly spaced as on a rally flat-four, ringing the pipe. Lifting off at high revs lets it pop and crackle.
    float Exhaust()
    {
        const bool six = In.Engine == EngineNote::V6, four = In.Engine == EngineNote::InlineFour; const int count = six ? 6 : 4;
        const float *at = six ? Fire6 : four ? Fire4 : FireFlat, *amp = six ? Amp6 : four ? Amp4 : AmpFlat;
        if (fired >= count && ph < 0.02) fired = 0;
        while (fired < count && ph >= at[fired]) { const float hit = amp[fired++] * (1 + 0.30f * engNoise.Next()); puff += hit; crack += hit; }
        puff *= 1 - (420 + rpm * 0.06f) / Rate; heat += (load - heat) * 0.00004f;
        if (load < 0.12f && heat > 0.15f && rpm > 3000 && dirtNoise.Unit() < 30 * heat / Rate) popE += 0.5f + 0.5f * std::fabs(dirtNoise.Next());
        popE *= 1 - 190.0f / Rate; const float n = dirtNoise.Next(), x = puff * (1 + 0.22f * n), k = 0.6f + 0.4f * load;
        const float y = pipe1.Run(x, 92, 1.6f) * 1.5f + pipe2.Run(x + popE * n * 2.2f, 235, 1.5f) * 1.5f + pipe3.Run(x * (0.4f + 0.6f * load) + popE * n * 2.6f, 520, 1.3f) * 1.3f;
        exLp += (std::tanh(y * (0.8f + 0.8f * load) * 0.62f) * 1.45f - exLp) * 0.22f; return exLp * (k + 0.6f * std::min(1.0f, popE)) * 0.97f;
    }

    /// Loose ground is stones hitting the car from below. Each hit is one push, passed through the ringing of the floor and arches, as it is heard from the seat.
    /// There is no noise in it: noise bursts, however short, run together into static when there are enough of them.
    float Dirt(float n, float roll)
    {
        slide += (In.Slide - slide) * 0.001f; soft += (In.Soft - soft) * 0.001f;
        g1 += (n - g1) * 0.016f; g2 += (g1 - g2) * 0.016f; g3 += (g2 - g3) * 0.016f;
        // The road itself drives the crunch: what the wheels are hitting right now, against the last second or two.
        bNow += (In.Bump - bNow) * 0.006f; bAvg += (In.Bump - bAvg) * 0.00002f;
        const float bump = bAvg > 1e-4f ? Clampf(bNow / bAvg, 0.1f, 3.0f) : 1, push = (0.18f + 0.82f * bump) * Patch(), sl = slide * std::min(1.0f, In.Speed / 12), act = (roll + sl) * push; float x = 0, o = 0;
        for (int k = 0; k < 3; k++)
        {
            const float a = 1000.0f / (StoneMs[k] * (1 + 0.8f * soft) * Rate); float hit = 0;
            if (dirtNoise.Unit() < act * StoneRate[k] * (1 - 0.3f * k * soft) / Rate)
            {
                const float u = dirtNoise.Unit(); float big = u * u * u * u; big *= big; big *= big;
                hit = (0.20f + 1.1f * u * u * u + 2.0f * big * big) * (dirtNoise.Next() > 0 ? 1 : -1) / a;
            }
            push1[k] += (hit - push1[k]) * a; push2[k] += (push1[k] - push2[k]) * a; x += push2[k] * StoneAmp[k];
        }
        for (int k = 0; k < 9; k++) o += floor[k].Run(x, FloorHz[k] * (1 - 0.12f * soft), FloorQ[k]) * FloorAmp[k] * (1 - 0.09f * k * soft);
        echo[ei] = o; ei = (ei + 1) & 1023; sideLp += (echo[(ei - 371) & 1023] - sideLp) * 0.3f;
        kn += (o + 0.10f * x - kn) * 0.60f; const float size = (roll + 1.20f * sl) / std::max(0.3f, roll + sl) * StoneVol * (1 + 0.3f * soft) * std::sqrt(push);
        const float mid = kn * size + g3 * act * 0.12f; Side = sideLp * size * 0.8f; return 1.3f * std::tanh(mid / 1.3f);      // now and then several big stones land at once; hold that back so it never bangs
    }

    /// A real road is never evenly loose: stones lie in drifts with packed ground between, so gravel swells and thins out several times a second. An even patter sounds like static.
    float Patch()
    {
        if (dirtNoise.Unit() < (3 + 0.32f * std::min(In.Speed, 40.0f)) / Rate) { const float u = dirtNoise.Next(), v = dirtNoise.Next(); patchTo = std::exp(0.32f * (u + v) - 0.06f); }
        if (dirtNoise.Unit() < (9 + 0.8f * std::min(In.Speed, 40.0f)) / Rate) patchFast = 0.72f + 0.56f * (dirtNoise.Next() + 1) * 0.5f;
        patch += (patchTo * patchFast - patch) * 0.0014f; return patch;
    }

    /// One narrow band of noise around f: a pitch that is never quite steady, like real rubber.
    float Band(int i, double f, float n)
    {
        const double w = f / Rate * 2 * HalfTurn; const float y = n + 2 * 0.9955f * (float)std::cos(w) * ra[i] - 0.9955f * 0.9955f * rb[i];
        rb[i] = ra[i]; ra[i] = y; return y * (float)std::sin(w) * 0.23f;
    }

    /// Rubber sticking and letting go. Pitch wanders at random (a regular wobble sounds like a cartoon) and the loudness flutters.
    float Tyres(float n)
    {
        squeal += (In.Squeal - squeal) * (In.Squeal > squeal ? 0.0012f : 0.0005f); if (squeal < 0.002f) return 0;
        if ((n + 1) * 0.5f < 6.0f / Rate) biteTo = 0.45f + 0.70f * (engNoise.Next() + 1) * 0.5f;
        bite += (biteTo - bite) * 0.0015f;
        pitch += (760 + 9 * std::min(In.Speed, 40.0f) + 90 * squeal - pitch) * 0.0003f; jit += (n - jit) * 0.005f; drift += (n - drift) * 0.0005f; rough += (n - rough) * 0.004f;
        const double f = pitch * (1 + 0.8 * jit + 2.6 * drift); sq1 += f / Rate; sq2 += f * 1.19 / Rate; if (sq1 > 1) sq1 -= 1; if (sq2 > 1) sq2 -= 1;
        const double x = sq1 * 2 * HalfTurn, y = sq2 * 2 * HalfTurn; const float tone = (float)(std::sin(x + 0.9 * std::sin(x)) + 0.25 * std::sin(3 * x + 1.2) + 0.45 * std::sin(y + 0.7 * std::sin(y)));
        const float b0 = Band(0, f, n), b1 = Band(1, f * 1.23, n), b2 = Band(2, f * 2.04, n), b3 = Band(3, f * 2.95, n), bands = b0 + 0.75f * b1 + 0.5f * b2 + 0.3f * b3;
        return squeal * bite * 1.2f * (1 + 0.35f * std::tanh(18 * rough)) * 0.40f * std::tanh(tone * 0.20f + bands * 0.34f);      // eased off at the top, so it never spikes
    }
};

/// From 44.1 kHz to the device's rate, with a windowed sinc.
struct Resampler
{
    static constexpr int Taps = 32, Phases = 256, Chunk = 256, Room = 2048;
    double Step = 1, Pos = 0; int Have = Taps - 1;
    float L[Room] = {}, R[Room] = {}, Table[Phases + 1][Taps] = {};

    explicit Resampler(int rate) : Step((double)Rate / rate)
    {
        const double cut = 0.95 * std::min(1.0, 1 / Step);
        for (int p = 0; p <= Phases; p++)
        {
            double sum = 0, t[Taps];
            for (int i = 0; i < Taps; i++)
            {
                const double d = i - (Taps / 2 - 1) - (double)p / Phases, x = d * cut * HalfTurn, w = d / (Taps / 2);
                const double window = std::fabs(w) >= 1 ? 0 : 0.42 + 0.5 * std::cos(HalfTurn * w) + 0.08 * std::cos(Tau * w);
                sum += t[i] = (std::fabs(x) < 1e-9 ? 1 : std::sin(x) / x) * window;
            }
            for (int i = 0; i < Taps; i++) Table[p][i] = (float)(t[i] / sum);
        }
    }
    int Needed(int frames) const { return std::max(0, (int)(Pos + (frames - 1) * Step) + Taps - Have); }
    void Read(float* out, int frames)
    {
        for (int i = 0; i < frames; i++)
        {
            const double at = Pos + i * Step; const int n = (int)at; const double ph = (at - n) * Phases; const int p = (int)ph; const float f = (float)(ph - p);
            const float *a = Table[p], *b = Table[p + 1]; float l = 0, r = 0;
            for (int k = 0; k < Taps; k++) { const float c = a[k] + (b[k] - a[k]) * f; l += L[n + k] * c; r += R[n + k] * c; }
            out[i * 2] = Clampf(l, -1, 1); out[i * 2 + 1] = Clampf(r, -1, 1);
        }
        Pos += frames * Step; const int used = std::min((int)Pos, Have); Pos -= used; Have -= used;
        std::memmove(L, L + used, Have * sizeof(float)); std::memmove(R, R + used, Have * sizeof(float));
    }
};

struct Speech { SpeechClip Clip; const float* X; size_t Length, At; };
}

struct Audio::Impl
{
    audio_impl::CarSynth car; Radio radio; std::unique_ptr<audio_impl::Resampler> resampler; float duck = 1;

    std::atomic<float> rpm, load, speed, scrub, squeal, slide, soft, tarmac, ground, boost, bump, hit{ 0 }, rustle{ 0 }, snap{ 0 }, clank{ 0 }, volume{ 0.5f };
    std::atomic<EngineNote> engine; std::atomic<bool> mute{ false };

    // The game thread owns every Speech and frees it only once the audio thread has let go of it, which `held` shows.
    std::atomic<audio_impl::Speech*> speech{ nullptr }, held{ nullptr };
    std::vector<std::unique_ptr<audio_impl::Speech>> kept;

    Impl(int station, int firstTrack) : radio(station, firstTrack) {}

    void Pull()
    {
        constexpr auto rx = std::memory_order_relaxed; AudioInputs& i = car.In;
        i.Rpm = rpm.load(rx); i.Load = load.load(rx); i.Speed = speed.load(rx); i.Scrub = scrub.load(rx); i.Squeal = squeal.load(rx); i.Slide = slide.load(rx); i.Soft = soft.load(rx);
        i.Tarmac = tarmac.load(rx); i.Ground = ground.load(rx); i.Boost = boost.load(rx); i.Bump = bump.load(rx); i.Engine = engine.load(rx);
        car.Volume = volume.load(rx); car.Mute = mute.load(rx); car.Hit(hit.exchange(0, rx)); i.Rustle = rustle.load(rx); car.Break(snap.exchange(0, rx), clank.exchange(0, rx));
    }

    /// Writes n samples of the finished mix at 44.1 kHz, `step` floats apart.
    void Synth(float* l, float* r, int step, int n)
    {
        Pull();
        audio_impl::Speech* sp = speech.load();
        for (;;) { held.store(sp); audio_impl::Speech* now = speech.load(); if (now == sp) break; sp = now; }
        for (int i = 0; i < n; i++)
        {
            const float c = car.Sample(); float talk = 0; const bool talking = sp != nullptr;
            if (sp && !car.Mute) { if (sp->At < sp->Length) talk = sp->X[sp->At++]; else { audio_impl::Speech* old = sp; speech.compare_exchange_strong(old, nullptr); sp = nullptr; } }
            duck += ((talking ? 0.23f : 1) - duck) * 0.0004f; const float s = c * duck + talk * 1.32f, vol = car.volNow;
            float ml, mr; radio.Sample(ml, mr); const float under = audio_impl::MusicMix * (0.35f + 0.65f * duck);      // the music steps back for the co-driver too
            const float side = (car.Side * audio_impl::DirtVol + car.eSide) * duck;
            l[i * step] = (float)(std::tanh((s + side) * vol * 1.2 + ml * under) * audio_impl::OutputScale); r[i * step] = (float)(std::tanh((s - side) * vol * 1.2 + mr * under) * audio_impl::OutputScale);
        }
        held.store(nullptr);
    }
};

Audio::Audio(int sampleRate, int station, int firstTrack) : P(std::make_unique<Impl>(station, firstTrack))
{
    SetInputs(AudioInputs());
    if (sampleRate != audio_impl::Rate) P->resampler = std::make_unique<audio_impl::Resampler>(Clampi(sampleRate, 8000, 384000));
}
Audio::~Audio() = default;

void Audio::Render(float* out, int frames)
{
    Impl& p = *P;
    if (!p.resampler) { for (int n; frames > 0; frames -= n, out += n * 2) { n = std::min(frames, audio_impl::Block); p.Synth(out, out + 1, 2, n); } return; }
    audio_impl::Resampler& q = *p.resampler;
    for (int n; frames > 0; frames -= n, out += n * 2)
    {
        n = std::min(frames, audio_impl::Resampler::Chunk); const int need = q.Needed(n);
        if (need > 0) { p.Synth(q.L + q.Have, q.R + q.Have, 1, need); q.Have += need; }
        q.Read(out, n);
    }
}

AudioInputs Audio::Derive(const AudioFrame& f)
{
    AudioInputs o; float hard = 0, loose = 0, gr = 0, use = 0, load = 1, top = 0, bump = 0;
    for (const AudioWheel& w : f.Wheels)
    {
        bump += std::fabs(w.SuspSpeed); if (!w.Ground) continue;
        gr += 0.25f; const float r = std::min(w.Slip, 1.3f); use += w.Load * r * r; load += w.Load; top = std::max(top, r);
        if (w.Surface == AudioSurface::Tarmac) hard = std::max(hard, w.Slip); else loose = std::max(loose, w.Slip);
    }
    o.Engine = f.Engine; o.Rpm = f.Rpm; o.Load = f.Throttle; o.Speed = f.Speed; const float moving = std::min(1.0f, f.Speed / 6 + f.Throttle * 0.3f);
    // Grip use: 0 rolling free, 1 at the limit. All four tyres by the load they carry, plus the hardest worked one. It starts almost at once, so light cornering and braking can be heard.
    o.Scrub = std::pow(Clampf((0.6f * std::sqrt(use / load) + 0.4f * top - 0.06f) / 0.84f, 0, 1), 0.85f) * moving;
    o.Squeal = Clampf((hard - 0.85f) * 0.7f, 0, 1) * moving; o.Slide = Clampf((loose - 0.8f) * 0.7f, 0, 1) * moving;
    switch (f.Wheels[2].Surface)
    {
    case AudioSurface::Snow: o.Soft = 1; o.Tarmac = 0.55f; break;
    case AudioSurface::Ice: o.Soft = 0.8f; o.Tarmac = 0.85f; break;
    case AudioSurface::Grass: o.Soft = 0.5f; break;
    case AudioSurface::Sand: o.Soft = 0.7f; o.Tarmac = 0.25f; break;
    case AudioSurface::Tarmac: o.Tarmac = 1; break;
    case AudioSurface::Gravel: break;
    }
    o.Ground = gr; o.Bump = bump / 4; o.Boost = f.Boost; o.Hit = f.Impact > 0.3f ? std::min(1.0f, f.Impact) : 0; o.Rustle = f.Rustle; o.Snap = f.Snap; o.Clank = f.Clank; return o;
}
void Audio::SetFrame(const AudioFrame& frame) { SetInputs(Derive(frame)); }
void Audio::SetInputs(const AudioInputs& i)
{
    constexpr auto rx = std::memory_order_relaxed; Impl& p = *P;
    p.rpm.store(i.Rpm, rx); p.load.store(i.Load, rx); p.speed.store(i.Speed, rx); p.scrub.store(i.Scrub, rx); p.squeal.store(i.Squeal, rx); p.slide.store(i.Slide, rx); p.soft.store(i.Soft, rx);
    p.tarmac.store(i.Tarmac, rx); p.ground.store(i.Ground, rx); p.boost.store(i.Boost, rx); p.bump.store(i.Bump, rx); p.engine.store(i.Engine, rx); if (i.Hit > 0) p.hit.store(i.Hit, rx); p.rustle.store(i.Rustle, rx); if (i.Snap > 0) p.snap.store(i.Snap, rx); if (i.Clank > 0) p.clank.store(i.Clank, rx);
}
void Audio::SetMix(float volume, bool mute, bool musicOn, float musicVolume)
{
    P->volume.store(volume, std::memory_order_relaxed); P->mute.store(mute, std::memory_order_relaxed); P->radio.SetLevel(mute || !musicOn ? 0 : volume * musicVolume * 2);
}

void Audio::Say(SpeechClip clip)
{
    Impl& p = *P; std::unique_ptr<audio_impl::Speech> next;
    if (clip) { const float* x = clip->data(); const size_t n = clip->size(); next.reset(new audio_impl::Speech{ std::move(clip), x, n, 0 }); }
    p.speech.store(next.get());
    const audio_impl::Speech* busy = p.held.load();
    p.kept.erase(std::remove_if(p.kept.begin(), p.kept.end(), [busy](const std::unique_ptr<audio_impl::Speech>& s) { return s.get() != busy; }), p.kept.end());
    if (next) p.kept.push_back(std::move(next));
}
bool Audio::Talking() const { return P->speech.load() != nullptr; }
Radio& Audio::Tuner() { return P->radio; }
void Audio::SetParts(float exhaust, float grip, float rasp) { P->car.ExhaustVol = exhaust; P->car.GripVol = grip; P->car.RaspVol = rasp; }
}
