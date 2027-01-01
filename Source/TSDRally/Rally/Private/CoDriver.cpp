#include "../Public/CoDriver.h"
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <map>
#include <mutex>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <sapi.h>
#pragma comment(lib, "ole32.lib")
#endif

namespace rally
{
namespace codriver_impl
{
/// Off with the silence at both ends, and evened out so it carries over the engine.
inline std::vector<float> Tidy(const std::vector<int16_t>& b)
{
    std::vector<float> x(b.size()); float pk = 1e-6f;
    for (size_t i = 0; i < b.size(); i++) { x[i] = b[i] / 32768.0f; pk = std::max(pk, std::fabs(x[i])); }
    auto loud = [pk](float v) { return std::fabs(v) > pk * 0.02f; };
    size_t a = 0, z = x.size(); while (a < z && !loud(x[a])) a++;
    if (a == z) return x;
    while (!loud(x[z - 1])) z--;
    std::vector<float> o(x.begin() + (ptrdiff_t)a, x.begin() + (ptrdiff_t)z); for (float& v : o) v = std::tanh(v / pk * 2.6f) * 0.95f;
    return o;
}

/// The recorded phrases: 44.1 kHz, 16 bit, mono. A name ending in a comma is said as if more follows, one ending in a full stop closes the call.
struct Bank
{
    std::map<std::string, std::vector<int16_t>> All;

    /// File: "TSDV", then for each phrase the length of its name, the name, the number of samples, the samples.
    void Load(const std::filesystem::path& file)
    {
        std::ifstream f(file, std::ios::binary); char id[4] = {}; if (!f.read(id, 4) || std::memcmp(id, "TSDV", 4) != 0) return;
        for (uint32_t n = 0; f.read((char*)&n, 4) && n < 200;)
        {
            std::string name(n, ' '); uint32_t len = 0; if (!f.read(name.data(), n) || !f.read((char*)&len, 4) || len > 44100u * 20) return;
            std::vector<int16_t> x(len); if (!f.read((char*)x.data(), (std::streamsize)len * 2)) return;
            All[name] = std::move(x);
        }
    }

    /// False if any part of it was never recorded.
    bool Say(const std::string& text, std::vector<int16_t>& out) const
    {
        if (const auto whole = All.find(text + "."); whole != All.end()) { out = whole->second; return true; }
        constexpr size_t breath = 44100 * 9 / 100; out.clear();
        for (size_t a = 0; a < text.size();)
        {
            const size_t z = text.find(", ", a); const bool end = z == std::string::npos;
            const auto it = All.find(text.substr(a, end ? z : z - a) + (end ? "." : ",")); if (it == All.end()) { out.clear(); return false; }
            out.insert(out.end(), it->second.begin(), it->second.end()); if (end) break;
            out.insert(out.end(), breath, 0); a = z + 2;
        }
        return !out.empty();
    }
};

#ifdef _WIN32
template <class T> struct Com
{
    T* I = nullptr;
    Com() = default;
    Com(const Com&) = delete;
    Com& operator=(const Com&) = delete;
    ~Com() { Drop(); }
    void Drop() { if (I) { I->Release(); I = nullptr; } }
    T* operator->() const { return I; }
};

/// The Windows voice. Made, used and released on one thread.
struct Voice
{
    Com<ISpVoice> V; const char* Doing = "";

    HRESULT Open()
    {
        if (V.I) return S_OK;
        Doing = "opening the voice"; Com<ISpVoice> made; HRESULT hr = CoCreateInstance(__uuidof(SpVoice), nullptr, CLSCTX_ALL, __uuidof(ISpVoice), (void**)&made.I); if (FAILED(hr)) return hr;
        Doing = "looking for an English voice"; Com<ISpObjectTokenCategory> cat; hr = CoCreateInstance(__uuidof(SpObjectTokenCategory), nullptr, CLSCTX_ALL, __uuidof(ISpObjectTokenCategory), (void**)&cat.I); if (FAILED(hr)) return hr;
        Com<IEnumSpObjectTokens> all; hr = cat->SetId(SPCAT_VOICES, FALSE); if (FAILED(hr)) return hr;
        hr = cat->EnumTokens(L"Language=409", L"", &all.I); if (FAILED(hr)) return hr;
        Com<ISpObjectToken> en; if (all.I && all->Next(1, &en.I, nullptr) == S_OK && en.I) { hr = made->SetVoice(en.I); if (FAILED(hr)) return hr; }
        hr = made->SetRate(3); if (FAILED(hr)) return hr;
        V.I = made.I; made.I = nullptr; return S_OK;
    }

    /// Speaks into memory: 44.1 kHz, 16 bit, mono. Never touches a sound device.
    HRESULT Speak(const std::string& text, std::vector<int16_t>& out)
    {
        Doing = "speaking"; static const GUID waveFormat = { 0xC31ADBAE, 0x527F, 0x4ff5, { 0xA2, 0x30, 0xF6, 0x2B, 0xB6, 0x1F, 0xF7, 0x0C } };
        WAVEFORMATEX wf = {}; wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 1; wf.nSamplesPerSec = 44100; wf.wBitsPerSample = 16; wf.nBlockAlign = 2; wf.nAvgBytesPerSec = 88200;
        Com<IStream> mem; HRESULT hr = CreateStreamOnHGlobal(nullptr, TRUE, &mem.I); if (FAILED(hr)) return hr;
        Com<ISpStream> st; hr = CoCreateInstance(__uuidof(SpStream), nullptr, CLSCTX_ALL, __uuidof(ISpStream), (void**)&st.I); if (FAILED(hr)) return hr;
        hr = st->SetBaseStream(mem.I, waveFormat, &wf); if (FAILED(hr)) return hr;
        hr = V->SetOutput(st.I, TRUE); if (FAILED(hr)) return hr;
        std::wstring wide((size_t)MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0), L'\0'); MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, wide.data(), (int)wide.size());
        hr = V->Speak(wide.c_str(), SPF_DEFAULT, nullptr); if (FAILED(hr)) return hr;
        STATSTG stat = {}; hr = mem->Stat(&stat, STATFLAG_NONAME); if (FAILED(hr)) return hr;
        LARGE_INTEGER zero = {}; hr = mem->Seek(zero, STREAM_SEEK_SET, nullptr); if (FAILED(hr)) return hr;
        out.resize((size_t)(stat.cbSize.QuadPart / 2)); ULONG got = 0; if (!out.empty()) hr = mem->Read(out.data(), (ULONG)(out.size() * 2), &got);
        out.resize(got / 2); return hr;
    }
};
#endif

inline std::string Lower(std::string t) { for (char& c : t) if (c >= 'A' && c <= 'Z') c = (char)(c + 32); return t; }

inline std::string Words(const CallNote& n)
{
    if (n.Dir == 0) return n.Text == "ICE LEFT" ? "ice on the left" : n.Text == "ICE RIGHT" ? "ice on the right" : n.Text == "SAND LEFT" ? "sand on the left" : n.Text == "SAND RIGHT" ? "sand on the right" : Lower(n.Text);
    static const char* const num[] = { "one", "two", "three", "four", "five", "six" }; std::string o;
    for (char c : Lower(n.Text)) if (c >= '1' && c <= '6') o += num[c - '1']; else o += c;
    return o;
}
}

struct CoDriver::Impl
{
    std::vector<Call> calls; size_t next = 0; double last = -1e9;

    mutable std::mutex gate; std::condition_variable wake;
    std::map<std::string, SpeechClip> clips; std::string error; std::deque<std::vector<Call>> jobs; bool busy = false, stop = false;      // all behind gate
    std::thread speaker; std::filesystem::path file; int spoken = 0;      // spoken is behind gate too

    // One thread owns the voice for good: Windows takes a voice away from everybody when the thread that made it ends.
    void Run()
    {
#ifdef _WIN32
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
        const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        { codriver_impl::Voice voice; Serve([&voice](const std::string& text, std::vector<int16_t>& out, std::string& why)
        {
            HRESULT hr = voice.Open(); if (SUCCEEDED(hr)) hr = voice.Speak(text, out);
            if (SUCCEEDED(hr)) return true;
            char s[96]; std::snprintf(s, sizeof s, "Windows voice: error %08lX while %s", (unsigned long)hr, voice.Doing); why = s; return false;
        }); }
        if (SUCCEEDED(com)) CoUninitialize();
#else
        Serve([](const std::string&, std::vector<int16_t>&, std::string& why) { why = "no voice on this system"; return false; });
#endif
    }
    template <class F> void Serve(F speak)
    {
        codriver_impl::Bank bank; bank.Load(file); std::unique_lock<std::mutex> l(gate);
        for (;;)
        {
            busy = false; wake.wait(l, [this] { return stop || !jobs.empty(); }); if (stop) return;
            busy = true; const std::vector<Call> job = std::move(jobs.front()); jobs.pop_front();
            for (const Call& c : job)
            {
                if (stop) return;
                if (clips.count(c.Text)) continue;
                l.unlock(); std::vector<int16_t> raw; std::string why; const bool kept = bank.Say(c.Text, raw), ok = kept || speak(c.Text, raw, why); SpeechClip clip; if (ok) clip = std::make_shared<const std::vector<float>>(codriver_impl::Tidy(raw)); l.lock();
                if (!ok) { error = why; break; }
                clips[c.Text] = clip; spoken += !kept;
            }
        }
    }
};

CoDriver::CoDriver(std::filesystem::path recordings) : P(std::make_unique<Impl>()) { P->file = std::move(recordings); }
CoDriver::~CoDriver()
{
    { std::lock_guard<std::mutex> l(P->gate); P->stop = true; }
    P->wake.notify_all(); if (P->speaker.joinable()) P->speaker.join();
}

std::vector<CoDriver::Call> CoDriver::Plan(const std::vector<CallNote>& notes, double finishS)
{
    std::vector<Call> o; std::vector<const CallNote*> ns; for (const CallNote& n : notes) if (n.S < finishS) ns.push_back(&n);
    for (size_t i = 0; i < ns.size();)
    {
        const CallNote& a = *ns[i]; std::string t = codriver_impl::Words(a); double end = std::max(a.S, a.End); size_t k = i + 1;
        while (k < ns.size() && k < i + 3 && ns[k]->S - end < 30) { const CallNote& b = *ns[k++]; t += (b.Dir == 0 ? ", " : ", into ") + codriver_impl::Words(b); end = std::max(end, std::max(b.S, b.End)); }
        const double gap = (k < ns.size() ? ns[k]->S : finishS) - end; const int d = (int)std::nearbyint(gap / 50) * 50;      // to the nearest even number at a half, as .NET rounds
        if (d >= 50) t += ", " + (d == 50 ? std::string("fifty") : d == 100 ? "one hundred" : d == 150 ? "one fifty" : d == 200 ? "two hundred" : d == 250 ? "two fifty" : std::to_string(d / 100) + " hundred");
        o.push_back({ a.S, t }); i = k;
    }
    o.push_back({ finishS, "finish" }); return o;
}

std::string CoDriver::Verdict(double late)
{
    constexpr double onTime = 0.25;      // closer than this is a perfect score, as in the time trial rules
    const int n = (int)std::nearbyint(std::fabs(late)); const std::string way = late > 0 ? "late" : "early";
    return std::fabs(late) < onTime ? "control, zero" : n == 0 ? "control, just " + way : n > 10 ? "control, very " + way : "control, " + std::to_string(n) + " " + way;
}

void CoDriver::Use(const std::vector<CallNote>& notes, double finishS) { P->calls = Plan(notes, finishS); P->next = 0; P->last = -1e9; Prepare(P->calls); }
const std::vector<CoDriver::Call>& CoDriver::Calls() const { return P->calls; }

const CoDriver::Call* CoDriver::Step(double s, double speed, bool busy)
{
    Impl& p = *P; const std::vector<Call>& c = p.calls;
    if (std::fabs(s - p.last) > 12) { p.next = 0; while (p.next < c.size() && !(c[p.next].S > s + 5)) p.next++; }
    p.last = s;
    while (p.next < c.size() && c[p.next].S < s + 3) p.next++;
    if (busy || p.next >= c.size()) return nullptr;
    const Call& q = c[p.next]; const SpeechClip clip = Clip(q.Text); const double len = (clip ? (double)clip->size() : 66150.0) / 44100.0;
    if (s < q.S - 15 - std::max(0.0, speed) * (len + 2.2)) return nullptr;
    p.next++; return &q;
}

void CoDriver::Warm()
{
    std::vector<Call> l;
    for (int g : { 1, -1 }) { l.push_back({ 0, Verdict(0.3 * g) }); l.push_back({ 0, Verdict(20.0 * g) }); for (int i = 1; i <= 10; i++) l.push_back({ 0, Verdict(i * g) }); }
    l.push_back({ 0, Verdict(0) }); for (const char* w : { "five", "four", "three", "two", "one", "go", "good luck", "stop at the red board", "well done" }) l.push_back({ 0, w }); Prepare(l);
}
void CoDriver::Prepare(const std::vector<Call>& calls)
{
    { std::lock_guard<std::mutex> l(P->gate); P->jobs.push_back(calls); }
    if (!P->speaker.joinable()) P->speaker = std::thread([p = P.get()] { p->Run(); });
    P->wake.notify_all();
}
bool CoDriver::Ready() const { std::lock_guard<std::mutex> l(P->gate); return P->jobs.empty() && !P->busy; }
SpeechClip CoDriver::Clip(const std::string& text) const { std::lock_guard<std::mutex> l(P->gate); const auto it = P->clips.find(text); return it == P->clips.end() ? nullptr : it->second; }
std::string CoDriver::Error() const { std::lock_guard<std::mutex> l(P->gate); return P->error; }
int CoDriver::Spoken() const { std::lock_guard<std::mutex> l(P->gate); return P->spoken; }
}
