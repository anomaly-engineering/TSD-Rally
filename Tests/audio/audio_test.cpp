// Checks the sound code without a sound device.
//   audio_test check         self-contained checks
//   audio_test tracks <dir>  plays every radio track through and writes a checksum of each
//   audio_test render <dir>  plays back the .trace files written by the C# reference and writes .cpp.f32 (stereo floats) beside them
#include "Audio.h"
#include "CoDriver.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <new>
#include <thread>

using namespace rally;

static thread_local bool noAlloc = false; static std::atomic<int> allocs{ 0 };
void* operator new(size_t n) { if (noAlloc) allocs++; if (void* p = std::malloc(n ? n : 1)) return p; std::abort(); }
void operator delete(void* p) noexcept { if (noAlloc) allocs++; std::free(p); }
void operator delete(void* p, size_t) noexcept { if (noAlloc) allocs++; std::free(p); }

static int failed = 0;
static void Expect(bool ok, const char* what, double v = 0) { std::printf("  [%s] %s (%.4g)\n", ok ? "ok" : "FAIL", what, v); if (!ok) failed++; }
static void WaitFor(const CoDriver& m) { while (!m.Ready()) std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
static double Rms(const std::vector<float>& x, size_t from = 0) { double e = 0; for (size_t i = from; i < x.size(); i++) e += (double)x[i] * x[i]; return std::sqrt(e / (double)std::max<size_t>(1, x.size() - from)); }
static AudioFrame Driving(EngineNote e = EngineNote::FlatFour)
{
    AudioFrame f; f.Engine = e; f.Rpm = 5500; f.Throttle = 1; f.Speed = 30; f.Boost = 0.9f;
    for (AudioWheel& w : f.Wheels) { w.Ground = true; w.Slip = 0.6f; w.Load = 3200; w.SuspSpeed = 0.1f; }
    return f;
}
static std::vector<float> Play(Audio& a, int frames, int chunk) { std::vector<float> o((size_t)frames * 2); for (int i = 0; i < frames; i += chunk) a.Render(&o[(size_t)i * 2], std::min(chunk, frames - i)); return o; }
static void Write(const std::filesystem::path& p, const std::vector<float>& x) { std::ofstream f(p, std::ios::binary); f.write((const char*)x.data(), (std::streamsize)(x.size() * 4)); }

static int Check()
{
    std::printf("Rates and buffers\n"); double level = 0;
    for (int rate : { 44100, 48000, 96000, 32000 })
    {
        Audio a(rate, 2); a.SetFrame(Driving()); a.SetMix(0.5f, false, true, 0.5f); noAlloc = true; allocs = 0;
        std::vector<float> o; noAlloc = false; o.resize((size_t)rate * 10 * 2); noAlloc = true;
        const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < rate * 10; i += 480) a.Render(&o[(size_t)i * 2], std::min(480, rate * 10 - i));
        const double us = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); noAlloc = false;
        const double db = 20 * std::log10(Rms(o, (size_t)rate * 2)); if (rate == 44100) level = db;
        float pk = 0; bool fine = true; for (float v : o) { pk = std::max(pk, std::fabs(v)); fine &= std::isfinite(v); }
        std::printf(" %d Hz\n", rate); Expect(std::fabs(db - level) < 0.3, "level against 44.1 kHz, dB", db - level); Expect(fine && pk <= 1, "peak", pk); Expect(allocs == 0, "allocations while rendering", allocs); Expect(us < 2.5, "seconds to make 10 s", us);
    }
    {
        // A resampled steady tone must stay clean: play a sine as if it were a co-driver call over a silent car.
        auto sine = std::make_shared<std::vector<float>>(44100 * 3); for (size_t i = 0; i < sine->size(); i++) (*sine)[i] = 0.02f * (float)std::sin(Tau * 5000 * (double)i / 44100);
        AudioInputs q; q.Rpm = 0; q.Ground = 0; Audio a(48000); a.SetParts(0, 0, 0); a.SetInputs(q); Audio b(48000); b.SetParts(0, 0, 0); b.SetInputs(q);
        a.Say(sine); auto x = Play(a, 48000 * 2, 441), y = Play(b, 48000 * 2, 441);
        double re = 0, im = 0, e = 0; const int n = 48000; for (int i = 0; i < n; i++) { const double v = x[(size_t)(48000 + i) * 2] - y[(size_t)(48000 + i) * 2] * 0.23, w = Tau * 5000 * i / 48000; re += v * std::cos(w); im += v * std::sin(w); e += v * v; }
        const double tone = (re * re + im * im) * 2 / n; std::printf("Resampling\n"); Expect(tone / e > 0.9, "share of the 5 kHz tone in the output", tone / e);
    }
    {
        std::printf("Buffer size does not matter\n"); Audio a, b; a.SetFrame(Driving(EngineNote::V6)); b.SetFrame(Driving(EngineNote::V6)); const auto x = Play(a, 44100, 512), y = Play(b, 44100, 333); Expect(x == y, "512 against 333 frames, samples equal");
        Audio c(48000), d(48000); c.SetFrame(Driving()); d.SetFrame(Driving()); const auto z = Play(c, 48000, 1024), w = Play(d, 48000, 77); double m = 0; for (size_t i = 0; i < z.size(); i++) m = std::max(m, (double)std::fabs(z[i] - w[i])); Expect(m < 1e-5, "same at 48 kHz, largest difference", m);
    }
    {
        std::printf("Mute and co-driver\n"); auto beep = std::make_shared<std::vector<float>>(4410, 0.5f); Audio a; a.SetFrame(Driving()); a.SetMix(0.5f, false, false, 0.5f); Play(a, 22050, 512);
        a.Say(beep); Play(a, 1024, 512); a.SetMix(0.5f, true, true, 0.5f); Play(a, 44100, 512); Expect(a.Talking(), "a call waits while paused"); const auto q = Play(a, 4410, 512); Expect(Rms(q) < 1e-6, "silent while paused", Rms(q));
        a.SetMix(0.5f, false, false, 0.5f); Play(a, 8820, 512); Expect(!a.Talking(), "then it ends"); a.Say(beep); Expect(a.Talking(), "talking at once"); a.Say(nullptr); Expect(!a.Talking(), "stopped by null"); a.Tuner().Tune(-1); Expect(a.Tuner().Station() == 3, "stations wrap round"); std::printf("  %s\n", a.Tuner().Title().c_str());
    }
    {
        std::printf("Two threads at once\n"); Audio a(48000); std::atomic<bool> stop{ false }, fine{ true }; std::thread t([&] { std::vector<float> o(480 * 2); while (!stop) { a.Render(o.data(), 480); for (float v : o) if (!std::isfinite(v)) fine = false; } });
        int freed = 0; const auto t0 = std::chrono::steady_clock::now(); int i = 0;
        for (; std::chrono::steady_clock::now() - t0 < std::chrono::seconds(3); i++)
        {
            a.SetFrame(Driving((EngineNote)(i % 3))); a.SetMix(0.5f, i % 50 == 0, true, 0.5f); if (i % 7 == 0) { a.Say(SpeechClip(new std::vector<float>(300, 0.1f), [&freed](const std::vector<float>* v) { freed++; delete v; })); } if (i % 31 == 0) a.Tuner().NextTrack(); if (i % 97 == 0) a.Tuner().Tune(i); (void)a.Tuner().Title(); if (i % 100 == 0) std::this_thread::yield();
        }
        stop = true; t.join(); a.Say(nullptr); Expect(fine, "every sample finite, rounds played", i); Expect(freed == (i + 6) / 7, "every call freed", freed);
    }
    {
        std::printf("Co-driver\n"); CoDriver m; m.Warm(); WaitFor(m); const std::string e = m.Error(); if (!e.empty()) std::printf("  %s\n", e.c_str()); const SpeechClip c = m.Clip("control, zero"); Expect(c && c->size() > 8000, "a verdict is recorded, samples", c ? (double)c->size() : 0);
        CoDriver quick; quick.Warm();      // must be able to go away while still speaking
    }
    return failed;
}

static void Drive(const std::filesystem::path& trace)
{
    std::filesystem::path base = trace; base.replace_extension(); std::ifstream f(trace, std::ios::binary); float r[32]; Audio a(44100, 0, 0); CoDriver mate; bool talk = false;
    std::ifstream notes(base.string() + ".notes");
    if (notes)
    {
        std::vector<CallNote> ns; double fin = 0; std::string line; std::getline(notes, line); fin = std::atof(line.c_str());
        while (std::getline(notes, line)) { if (!line.empty() && line.back() == '\r') line.pop_back(); CallNote n; const size_t p = line.find('\t'), q = line.find('\t', p + 1), s = line.find('\t', q + 1); n.S = std::atof(line.c_str()); n.End = std::atof(line.c_str() + p + 1); n.Dir = std::atoi(line.c_str() + q + 1); n.Text = line.substr(s + 1); ns.push_back(n); }
        mate.Use(ns, fin); WaitFor(mate); talk = true; std::ofstream o(base.string() + ".cpp.plan"); char s[64]; for (const auto& c : mate.Calls()) { std::snprintf(s, sizeof s, "%.3f\t", c.S); o << s << c.Text << "\n"; }
    }
    std::ofstream said; if (talk) said.open(base.string() + ".cpp.said"); std::vector<float> out; int station = 0, block = 0;
    while (f.read((char*)r, sizeof r))
    {
        AudioFrame g; int k = 0; for (AudioWheel& w : g.Wheels) { w.Ground = r[k++] > 0; w.Slip = r[k++]; w.Load = r[k++]; w.SuspSpeed = r[k++]; w.Surface = (AudioSurface)(int)r[k++]; }
        g.Rpm = r[20]; g.Throttle = r[21]; g.Speed = r[22]; g.Boost = r[23]; g.Impact = r[24]; g.Engine = (EngineNote)(int)r[25];
        if (r[28] >= 0 && (int)r[28] != station) a.Tuner().Tune(station = (int)r[28]);
        if (r[31] > 0) a.Tuner().NextTrack();
        a.SetMix(0.5f, r[30] > 0, r[29] > 0, 0.5f);
        if (talk) if (const CoDriver::Call* c = mate.Step(r[26], r[27], a.Talking())) { a.Say(mate.Clip(c->Text)); said << block << " " << c->Text << "\n"; }
        a.SetFrame(g); out.resize(out.size() + 1024); a.Render(&out[out.size() - 1024], 512); block++;
    }
    Write(base.string() + ".cpp.f32", out);
}

static int RenderAll(const std::filesystem::path& dir)
{
    std::vector<std::filesystem::path> traces; for (const auto& e : std::filesystem::directory_iterator(dir)) if (e.path().extension() == ".trace") traces.push_back(e.path());
    std::atomic<size_t> next{ 0 }; std::vector<std::thread> pool; for (int i = 0; i < 4; i++) pool.emplace_back([&] { for (size_t k; (k = next++) < traces.size();) Drive(traces[k]); }); for (std::thread& t : pool) t.join();
    CoDriver m; m.Warm(); m.Prepare({ { 0, "finish" } }); WaitFor(m); std::ofstream v(dir / "verdict.cpp.txt"); char s[32];
    for (double d = -13; d <= 13; d += 0.125) { const std::string x = CoDriver::Verdict(d); const SpeechClip c = m.Clip(x); std::snprintf(s, sizeof s, "%.3f\t", d); v << s << x << "\t" << (c ? (int)c->size() : -1) << "\n"; }
    for (const char* x : { "finish", "control, zero" }) { std::vector<float> o; if (const SpeechClip c = m.Clip(x)) for (float q : *c) { o.push_back(q); o.push_back(q); } std::string n = x; if (const size_t p = n.find(", "); p != std::string::npos) n.replace(p, 2, "_"); Write(dir / ("clip_" + n + ".cpp.f32"), o); }
    std::printf("%d files, speech error: %s\n", (int)traces.size(), m.Error().empty() ? "none" : m.Error().c_str()); return 0;
}

/// Every track of every station from start to end, as one checksum each.
static int Tracks(const std::filesystem::path& dir)
{
    struct Job { int S, K; std::string Line; }; std::vector<Job> jobs; for (int s = 0; s < Radio::StationCount; s++) for (int k = 0; k < Radio::TrackCount(s); k++) jobs.push_back({ s, k, "" });
    std::atomic<size_t> next{ 0 }; std::vector<std::thread> pool;
    for (int i = 0; i < 4; i++) pool.emplace_back([&]
    {
        for (size_t q; (q = next++) < jobs.size();)
        {
            Job& j = jobs[q]; int first = 0; while ((first + j.S) % Radio::TrackCount(j.S) != j.K) first++;
            Radio m(j.S, first); m.SetLevel(0.5f); const int n = (int)(44100 * Radio::BarSeconds(j.S, j.K) * (Radio::TrackBars(j.S, j.K) + 4)); uint32_t h = 2166136261u;
            for (int x = 0; x < n; x++) { float v[2]; m.Sample(v[0], v[1]); for (float y : v) { uint32_t b; std::memcpy(&b, &y, 4); h = (h ^ b) * 16777619u; } }
            char s[128]; std::snprintf(s, sizeof s, "%s: %s %d %08X", Radio::StationName(j.S), Radio::TrackName(j.S, j.K), n, h); j.Line = s;
        }
    });
    for (std::thread& x : pool) x.join();
    std::ofstream o(dir / "tracks.cpp.said"); for (const Job& j : jobs) o << j.Line << "\n"; return 0;
}

int main(int n, char** a) { if (n > 2 && !std::strcmp(a[1], "tracks")) return Tracks(a[2]); return n > 2 && !std::strcmp(a[1], "render") ? RenderAll(a[2]) : Check(); }
