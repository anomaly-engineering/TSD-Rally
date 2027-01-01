#include "../Public/Input.h"
#include <algorithm>
#include <array>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <utility>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <objbase.h>
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <dinput.h>
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "winmm.lib")

namespace rally
{
// ---- plain maths ----------------------------------------------------------
float SteerValue(int axis, int full, int wheelDegrees, int carDegrees)
{ return Clampf(((float)axis - 32767.5f) / 32767.5f * (full >= 0 ? 1.0f : -1.0f) * (float)wheelDegrees / (float)std::max(90, carDegrees), -1.2f, 1.2f); }

float PedalValue(int axis, int rest, int full)
{
    if (full == rest) return 0;                 // only from a damaged settings file
    float v = (float)((int64_t)axis - rest) / (float)((int64_t)full - rest); return Clampf((v - 0.03f) / 0.94f, 0, 1);
}

float WheelForce(float f, float steer, float gain, float ramp)
{
    if (std::fabs(steer) > 1) f -= (steer - (float)Signd(steer)) * 8;
    return Clampf(Clampf(f, -1, 1) * gain, -1, 1) * ramp;      // gain may be above 1
}

int ForceUnits(float f) { return std::isfinite(f) ? (int)(Clampf(f, -1, 1) * 10000) : 0; }

float DrivingForce(float ffbRaw, float impact, double seconds) { return ffbRaw + impact * 0.25f * std::sin((float)seconds * 190); }

float ForceFeel::Run(float raw, float impact, float steer, double seconds)
{
    if (!std::isfinite(raw) || !std::isfinite(impact) || !std::isfinite(steer)) return 0;
    const float dt = Then < 0 ? 0.001f : Clampf((float)(seconds - Then), 0, 0.05f); if (Then < 0) { Slow = raw; Last = steer; } Then = seconds;
    if (dt > 0) { Slow += (raw - Slow) * (1 - std::exp(-dt / 0.06f)); Speed += ((steer - Last) / dt - Speed) * (1 - std::exp(-dt / 0.012f)); Last = steer; }
    return std::tanh(Body * Slow) + Bumps * (raw - Slow) + impact * Shake * std::sin((float)seconds * 190) - Damp * Clampf(Speed, -4, 4);
}

float WheelFollow::Run(std::optional<float> want, float steer, float feel, float dt)
{
    dt = Clampf(dt, 0.0005f, 0.05f); Speed += ((steer - Last) / dt - Speed) * (1 - std::exp(-dt / 0.010f)); Last = steer; SlowFeel += (feel - SlowFeel) * (1 - std::exp(-dt / 0.08f));
    if (!want) { On = false; Rest = Off = 0; Ease = std::max(0.0f, Ease - dt / 0.6f); return feel * (1 - Ease); }      // the player's own steering comes back gently
    if (!On) { On = true; Aim = Target = steer; Speed = AimSpeed = 0; Ease = 0; }
    if (Rest > 0) { Rest -= dt; if (Rest <= 0) { Aim = Target = steer; AimSpeed = 0; Ease = 0; Off = 0; } return 0; }
    Ease = std::min(1.0f, Ease + dt / 1.0f); Aim += Clampf(Clampf(*want, -1, 1) - Aim, -TurnRate * dt, TurnRate * dt);
    float was = Target; Target += (Aim - Target) * (1 - std::exp(-dt / 0.035f)); AimSpeed += ((Target - was) / dt - AimSpeed) * (1 - std::exp(-dt / 0.010f));
    float gap = Target - steer; Off = std::fabs(gap) > 0.30f ? Off + dt : 0; if (Off > 0.4f) { Rest = 2; return 0; }
    return (Clampf(gap * 2.2f + (AimSpeed - Speed) * 0.24f, -Cap, Cap) + Clampf((feel - SlowFeel) * 0.2f, -FeelCap, FeelCap)) * Ease;
}

void KeyboardDriver::Apply(InputState& c, const Keys& k, float speedMs, bool hasWheel, float dt)
{
    auto toward = [](float v, float t, float r) { return v < t ? std::min(t, v + r) : std::max(t, v - r); };
    float want = (k.Right ? 1.0f : 0.0f) - (k.Left ? 1.0f : 0.0f), lim = 1 / (1 + std::max(0.0f, speedMs) * 0.035f);      // less lock at speed
    Steer = toward(Steer, want * lim, dt * (want == 0 ? 4 : 2.4f)); Throttle = toward(Throttle, k.Up ? 1.0f : 0.0f, dt * 5); Brake = toward(Brake, k.Down ? 0.85f : 0.0f, dt * 5);
    if (Steer != 0 && (std::fabs(c.Steer) < 0.02f || !hasWheel)) c.Steer = Steer;
    c.Throttle = std::max(c.Throttle, Throttle); c.Brake = std::max(c.Brake, Brake); if (k.Space) c.Handbrake = 1;
}

float StickValue(float raw) { const float a = std::fabs(raw); return std::isfinite(raw) && a > 0.12f ? std::min(1.0f, (a - 0.12f) / 0.86f) * (raw < 0 ? -1.0f : 1.0f) : 0.0f; }

void PadDriver::Apply(InputState& c, const PadSticks& p, float speedMs, float gain, float dt)
{
    const bool used = p.Steer != 0 || p.Throttle > 0.05f || p.Brake > 0.05f || p.Handbrake;
    if (used) { On = true; WheelAt = c.Steer; } else if (On && std::fabs(c.Steer - WheelAt) > 0.04f) On = false;      // the real wheel was turned
    if (!On) { Steer = 0; return; }
    // Fine near the middle, and less lock at speed: a thumb moves a stick far quicker than hands turn a wheel.
    const float a = std::min(1.0f, std::fabs(p.Steer)), lim = std::min(1.0f, gain / (1 + std::max(0.0f, speedMs) * 0.022f)), want = std::pow(a, 1.6f) * lim * (p.Steer < 0 ? -1.0f : 1.0f), step = dt * (std::fabs(want) < std::fabs(Steer) ? 7.0f : 4.5f);
    Steer += Clampf(want - Steer, -step, step); c.Steer = Steer;
    c.Throttle = std::max(c.Throttle, Clampf(p.Throttle, 0, 1)); c.Brake = std::max(c.Brake, Clampf(p.Brake, 0, 1)); if (p.Handbrake) c.Handbrake = 1;
}

// ---- force feedback decisions ---------------------------------------------
bool ForceControl::Step(const Tick& t, ForceMotor* wheel, Settings& cfg)
{
    if (t.Want && Phase == 0)
    {
        if (!wheel) { Status = "bound wheel has no force feedback"; return false; }
        if (!t.Focused) return true;
        std::string error; if (!wheel->Open(error)) { Status = "failed: " + error; return false; }
        Motor = wheel; Phase = 1; T0 = t.Now; X0 = t.Steer; Status = "checking direction: hands off the wheel";
        if (t.Known) { Status = "on"; Ramp = 0; Phase = 2; }
    }
    if (Phase == 1)
    {
        if (!t.Focused || !t.Want) { Motor->Set(0); Phase = 0; Back = false; Status = "off"; return true; }
        // A push one way and then the other. Only a wheel that answers both, in opposite directions, tells which way it turns: a hand on it does not.
        // With the wrong direction every force would push away from the middle, so without an answer there is no force at all.
        const int64_t since = t.Now - T0; const float moved = t.Steer - X0; const bool hit = std::fabs(moved) > 0.012f;
        auto push = [&](float way) { Motor->Set(way * (since < 1900 ? 0.12f * std::min(1.0f, (float)(since - 1200) / 600.0f) : 0.12f + 0.10f * std::min(1.0f, (float)(since - 1900) / 900.0f))); };
        auto end = [&](bool ok)
        {
            Motor->Set(0); char b[96]; std::snprintf(b, sizeof b, "pushed +: %.3f, pushed -: %.3f", First, moved); Motor->Note = b; Back = false;
            if (!ok) { Phase = 0; Status = "off, direction not found"; return false; }
            cfg.FfbInvert = First < 0; cfg.FfbChecked = true; cfg.Save(); Status = "on"; Ramp = 0; Phase = 2; return true;
        };
        if (!Back)
        {
            if (since < 1200) { X0 = t.Steer; return true; }
            if (!hit && since < 3000) { push(1); return true; }
            First = moved; if (!hit) return end(false);
            Motor->Set(0); Back = true; X0 = t.Steer; T0 = t.Now; return true;
        }
        if (since < 1200) { X0 = t.Steer; return true; }        // let it come to rest
        if (!hit && since < 3000) { push(-1); return true; }
        if (!end(hit && moved * First < 0)) return false;
    }
    if (Phase == 2)
    {
        if (!t.Want) { Motor->Set(0); Phase = 0; Status = "off"; Force = 0; return true; }
        Ramp = t.Focused ? std::min(1.0f, Ramp + t.Dt / 2) : 0;
        std::optional<float> follow; if (t.Focused && Follow) follow = Follow();
        float feel = Source ? Source() : 0; if (!std::isfinite(feel)) feel = 0;      // one bad number must not reach the motor or stay in the filters
        if (follow && !std::isfinite(*follow)) follow = 0.0f;
        Force = WheelForce(Follower.Run(follow, t.Steer, feel, t.Dt), t.Steer, cfg.FfbGain, Ramp); Motor->Set(cfg.FfbInvert ? -Force : Force);
    }
    return true;
}

// ---- devices --------------------------------------------------------------
namespace inputdevice
{
constexpr GUID Interface8W = { 0xBF798031, 0x483A, 0x4DA2, { 0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00 } };
constexpr GUID ConstantForce = { 0x13541C20, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } };

struct Raw { LONG Axis[8]; DWORD Pov[4]; BYTE Btn[128]; };
static_assert(sizeof(Raw) == 176);

std::string Hex(const char* what, HRESULT hr) { char b[64]; std::snprintf(b, sizeof b, "%s 0x%08X", what, (unsigned)hr); return b; }

std::string Utf8(const wchar_t* w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr); if (n <= 1) return {};
    std::string s((size_t)n, '\0'); WideCharToMultiByte(CP_UTF8, 0, w, -1, s.data(), n, nullptr, nullptr); s.resize((size_t)n - 1);
    size_t a = s.find_first_not_of(" \t\r\n"), z = s.find_last_not_of(" \t\r\n"); return a == std::string::npos ? std::string() : s.substr(a, z - a + 1);
}

std::string GuidText(const GUID& g)
{
    char b[40]; std::snprintf(b, sizeof b, "%08lx-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x", g.Data1, g.Data2, g.Data3, g.Data4[0], g.Data4[1], g.Data4[2], g.Data4[3], g.Data4[4], g.Data4[5], g.Data4[6], g.Data4[7]);
    return b;
}

struct Device : ForceMotor
{
    IDirectInputDevice8W* Dev = nullptr;
    IDirectInputEffect* Effect = nullptr;
    HWND Window = nullptr;
    bool Background = false, Exclusive = false;

    void SetFormat()
    {
        static const DWORD ids[8] = { 0xA36D02E0, 0xA36D02E1, 0xA36D02E2, 0xA36D02F4, 0xA36D02F5, 0xA36D02E3, 0xA36D02E4, 0xA36D02E4 };
        GUID g[8]; DIOBJECTDATAFORMAT o[140] = {}; int n = 0;
        for (int i = 0; i < 8; i++) { g[i] = { ids[i], 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }; o[n++] = { &g[i], (DWORD)(i * 4), 0x80000000 | DIDFT_AXIS | DIDFT_ANYINSTANCE, DIDOI_ASPECTPOSITION }; }
        for (int i = 0; i < 4; i++) o[n++] = { nullptr, (DWORD)(32 + i * 4), 0x80000000 | DIDFT_POV | DIDFT_ANYINSTANCE, 0 };
        for (int i = 0; i < 128; i++) o[n++] = { nullptr, (DWORD)(48 + i), 0x80000000 | DIDFT_BUTTON | DIDFT_ANYINSTANCE, 0 };
        DIDATAFORMAT f = { sizeof(DIDATAFORMAT), sizeof(DIOBJECTDATAFORMAT), DIDF_ABSAXIS, sizeof(Raw), (DWORD)n, o }; Dev->SetDataFormat(&f);
    }

    static bool Ours(HWND w) { DWORD id = 0; return w && IsWindow(w) && GetWindowThreadProcessId(w, &id) && id == GetCurrentProcessId(); }
    static HWND Own(HWND given)
    {
        if (HWND top = GetForegroundWindow(); Ours(top)) return GetAncestor(top, GA_ROOT);
        if (Ours(given)) return GetAncestor(given, GA_ROOT);
        HWND found = nullptr; EnumWindows([](HWND w, LPARAM p) -> BOOL { if (!Ours(w) || !IsWindowVisible(w) || GetWindow(w, GW_OWNER)) return TRUE; *(HWND*)p = w; return FALSE; }, (LPARAM)&found); return found;
    }

    HRESULT Share(bool exclusive)
    {
        // The motor is only ours with a window of our own, and the one the game gave at its start may be missing or gone by now.
        if (exclusive) if (HWND own = Own(Window)) Window = own;
        Dev->Unacquire(); HRESULT hr = Dev->SetCooperativeLevel(Window, exclusive ? DISCL_EXCLUSIVE | (Background ? DISCL_BACKGROUND : DISCL_FOREGROUND) : DISCL_NONEXCLUSIVE | DISCL_BACKGROUND);
        Exclusive = exclusive && SUCCEEDED(hr); const HRESULT got = Dev->Acquire(); return FAILED(hr) ? hr : got;
    }

    bool Read(Raw& r)
    {
        Dev->Poll(); if (SUCCEEDED(Dev->GetDeviceState(sizeof r, &r))) return true;
        Dev->Acquire(); return false;           // unplugged, or lost while the window was in the background: keep trying
    }

    struct Params
    {
        DWORD Axis = 0; LONG Direction = 1; DICONSTANTFORCE Constant; DIEFFECT E = {};
        explicit Params(int units)
        {
            Constant.lMagnitude = units; E.dwSize = sizeof E; E.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS; E.dwDuration = INFINITE; E.dwGain = DI_FFNOMINALMAX; E.dwTriggerButton = DIEB_NOTRIGGER;
            E.cAxes = 1; E.rgdwAxes = &Axis; E.rglDirection = &Direction; E.cbTypeSpecificParams = sizeof Constant; E.lpvTypeSpecificParams = &Constant;
        }
    };

    bool Open(std::string& error) override
    {
        if (Effect) return true;
        char from[100]; std::snprintf(from, sizeof from, "window %p%s", (void*)Window, !Window ? " (none)" : !Ours(Window) ? " (gone)" : ""); const HRESULT taken = Share(true);
        DIPROPDWORD centre = {}; centre.diph.dwSize = sizeof centre; centre.diph.dwHeaderSize = sizeof centre.diph; centre.diph.dwHow = DIPH_DEVICE; centre.dwData = DIPROPAUTOCENTER_OFF;
        // The wheel keeps the overall level the last program gave it, so another game can leave it turned down. Ours is the strength in the settings.
        DIPROPDWORD level = centre, was = centre; level.dwData = DI_FFNOMINALMAX; was.dwData = 0; Dev->Unacquire(); const HRESULT got = Dev->GetProperty(DIPROP_FFGAIN, &was.diph), set = Dev->SetProperty(DIPROP_FFGAIN, &level.diph);
        Dev->SetProperty(DIPROP_AUTOCENTER, &centre.diph); Dev->Acquire(); Note = "overall level of the wheel was " + (SUCCEEDED(got) ? std::to_string(was.dwData / 100) + "%" : Hex("unreadable", got)) + (SUCCEEDED(set) ? ", now 100%" : ", " + Hex("could not be set", set)) + "; " + from + ", used " + std::to_string((unsigned long long)Window) + ", " + Hex("taken over", taken);
        Params p(0); IDirectInputEffect* e = nullptr; HRESULT hr = Dev->CreateEffect(ConstantForce, &p.E, &e, nullptr);
        if (FAILED(hr) || !e) { error = Hex("effect", hr); return false; }
        Effect = e; Effect->Start(1, 0); return true;
    }

    /// Only the strength is sent. The effect is started once and again after the wheel was lost: a start with every update makes the base begin its
    /// own smoothing anew each time, hundreds of times a second, and then hardly any force is left.
    void Set(float force) override
    {
        if (!Effect) return; Params p(ForceUnits(force)); const HRESULT hr = Effect->SetParameters(&p.E, DIEP_TYPESPECIFICPARAMS);
        Sent++; Sum += std::fabs(force); Most = std::max(Most, std::fabs(force)); const bool lost = FAILED(hr) || hr == DI_DOWNLOADSKIPPED; if (lost) { Failed++; LastBad = hr; }
        if (!lost && ++Since < 100) return;
        Since = 0; DWORD state = 0; if (!lost && SUCCEEDED(Effect->GetEffectStatus(&state)) && (state & DIEGES_PLAYING)) return;
        if (lost) { const ULONGLONG now = GetTickCount64(); if (now < Retry) return; Retry = now + 50; }      // in the background this goes on for a while
        Starts++; if (FAILED(Effect->Start(1, 0)) && Ours(GetForegroundWindow())) { LastShare = Share(true); Effect->Start(1, 0); }      // refused although we are in front: take it over again
    }
    int Since = 0; ULONGLONG Retry = 0; HRESULT LastShare = 0;
    std::string Report() override
    {
        if (!Sent) return {}; char b[200]; std::snprintf(b, sizeof b, "%d updates, force %.0f%% on average and %.0f%% at most, %d refused (last 0x%08X), started again %d times, take-over 0x%08X", Sent, 100 * Sum / Sent, 100 * Most, Failed, (unsigned)LastBad, Starts, (unsigned)LastShare);
        Deaf = Failed > Sent / 2; Sent = Failed = Starts = 0; Sum = Most = 0; LastBad = 0; return b;
    }
    int Sent = 0, Failed = 0, Starts = 0; float Sum = 0, Most = 0; HRESULT LastBad = 0;

    ~Device() override
    {
        if (Effect) { Set(0); Effect->Stop(); Effect->Release(); }
        if (Dev) { Dev->Unacquire(); Dev->Release(); }
    }
};
}
using namespace inputdevice;

const SetupStep InputSystem::Steps[InputSystem::StepCount] = {
    { "steer", "Feet off the pedals, wheel straight. Then turn the wheel about a quarter turn RIGHT" }, { "throttle", "Press the THROTTLE fully, then release it" }, { "brake", "Press the BRAKE fully, then release it" },
    { "clutch", "Press the CLUTCH fully, then release it" }, { "handbrake", "Pull the HANDBRAKE fully, then release it" },
    { "up", "SHIFT UP (paddle or sequential lever)" }, { "down", "SHIFT DOWN (paddle or sequential lever)" },
    { "g1", "H-pattern: select 1st, then back to neutral" }, { "g2", "H-pattern: 2nd, then neutral" }, { "g3", "H-pattern: 3rd, then neutral" }, { "g4", "H-pattern: 4th, then neutral" },
    { "g5", "H-pattern: 5th, then neutral" }, { "g6", "H-pattern: 6th, then neutral" }, { "gr", "H-pattern: REVERSE, then neutral" } };

struct InputSystem::Impl
{
    Settings& Cfg;
    InputOptions Opt;
    HWND Window = nullptr;
    std::thread Worker;
    std::atomic<bool> Stop{false}, Focused{true}, FfbOn{false}, FfbKnown{false}; std::string MotorNote, ForceReport;
    std::atomic<int> Gear{NoLever}, UpEdges{0}, DownEdges{0}, Step{-1};
    std::atomic<float> Level{0}, ForceNow{0}; std::atomic<bool> ForceRefused{false};

    mutable std::mutex StateGate;                       // State, Error, Status
    InputState State;
    std::string Error, Status = "off";

    mutable std::mutex PadGate;                         // Pads and everything the setup uses: its keys arrive on another thread
    std::vector<Pad> Pads;
    std::vector<std::unique_ptr<Device>> Devices;       // same order as Pads; input thread only

    struct Travel { std::array<uint8_t, 144> Btn{}; int Min[8], Max[8]; int64_t Home[8]; int At[8] = {}; };
    using RestPoints = std::array<std::optional<int>, 8>;
    bool Snapped = false, AxisOnly = false;
    std::vector<std::optional<Travel>> Snap;
    std::vector<std::optional<RestPoints>> Rest;
    int HitPad = -1, HitIndex = 0;
    BindingMap NewB;
    bool One = false; int Last = StepCount - 1; std::string OneKey, OneText;     // setting up a single control
    std::vector<std::string> Ran, Lost;
    std::vector<std::string> Presses;                   // under StateGate
    static int StepOf(const std::string& key) { for (int i = 0; i < StepCount; i++) if (key == Steps[i].Key) return i; return -1; }
    static bool SameInput(const Binding& a, const Binding& b) { return a.Device == b.Device && a.Kind == b.Kind && a.Index == b.Index && (a.Kind != 2 || a.Pov == b.Pov); }
    static bool IsGear(const std::string& key) { return key.size() == 2 && key[0] == 'g'; }
    void Put(const std::string& key, const Binding& b) { NewB.Set(key, b); Ran.push_back(key); }
    static constexpr int MinTravel = 12000;

    explicit Impl(Settings& s) : Cfg(s) {}

    void Fail(const std::string& text) { std::lock_guard<std::mutex> l(StateGate); Error = text; }

    // ---- reading ----
    static float Val(const std::vector<Pad>& pads, const BindingMap& map, const Settings& cfg, const char* key)
    {
        const Binding* b = map.Find(key); if (!b) return 0;
        const Pad* p = nullptr; for (const Pad& q : pads) if (q.Id == b->Device) { p = &q; break; }
        if (!p || !p->Ok) return 0;
        if (b->Index < 0 || b->Index >= (b->Kind == 1 ? 128 : b->Kind == 2 ? 4 : 8)) return 0;      // only from a damaged settings file
        if (b->Kind == 1) return (p->Btn[b->Index] & 0x80) != 0 ? 1.0f : 0.0f;
        if (b->Kind == 2) return p->Pov[b->Index] == (uint32_t)b->Pov ? 1.0f : 0.0f;
        if (std::strcmp(key, "steer") == 0) return SteerValue(p->Axis[b->Index], b->Full, cfg.WheelDegrees, cfg.CarDegrees);
        if (!p->Live[b->Index]) return 0;               // Windows reports half travel until a pedal first moves
        const float v = PedalValue(p->Axis[b->Index], b->Rest, b->Full); if (std::strcmp(key, "throttle") != 0) return v;
        return std::max(0.0f, (v - 0.08f) / 0.92f);     // a pedal does not always come all the way back, and a throttle a few per cent open takes the engine braking away
    }

    static BOOL CALLBACK OnDevice(const DIDEVICEINSTANCEW* d, void* list) { static_cast<std::vector<DIDEVICEINSTANCEW>*>(list)->push_back(*d); return DIENUM_CONTINUE; }

    IDirectInput8W* Init()
    {
        IDirectInput8W* di = nullptr; HRESULT hr = DirectInput8Create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION, Interface8W, (void**)&di, nullptr);
        if (FAILED(hr) || !di) { Fail(Hex("DirectInput", hr)); return nullptr; }
        std::vector<DIDEVICEINSTANCEW> found; di->EnumDevices(DI8DEVCLASS_GAMECTRL, OnDevice, &found, DIEDFL_ATTACHEDONLY); std::vector<Pad> pads;
        for (const DIDEVICEINSTANCEW& f : found)
        {
            auto d = std::make_unique<Device>(); if (FAILED(di->CreateDevice(f.guidInstance, &d->Dev, nullptr)) || !d->Dev) continue;
            d->Window = Window; d->Background = Opt.Background; d->SetFormat();
            DIDEVCAPS caps = {}; caps.dwSize = sizeof caps; d->Dev->GetCapabilities(&caps);
            hr = d->Share(false); if (FAILED(hr)) Fail(Hex("coop", hr));
            Pad p; p.Name = Utf8(f.tszInstanceName); p.Id = GuidText(f.guidInstance); p.HasFfb = (caps.dwFlags & DIDC_FORCEFEEDBACK) != 0; pads.push_back(std::move(p)); Devices.push_back(std::move(d));
        }
        std::lock_guard<std::mutex> l(PadGate); Pads = std::move(pads); return di;
    }

    static void Take(Pad& p, const Raw& r)
    {
        for (int i = 0; i < 8; i++) { if (!p.Seen) p.First[i] = r.Axis[i]; p.Axis[i] = r.Axis[i]; if (p.Axis[i] != p.First[i]) p.Live[i] = true; }
        for (int i = 0; i < 4; i++) p.Pov[i] = r.Pov[i];
        std::memcpy(p.Btn, r.Btn, 128); p.Seen = p.Ok = true;
    }

    void Loop()
    {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
        bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));       // the makers' force feedback drivers are COM objects
        timeBeginPeriod(1); IDirectInput8W* di = Init(); ForceControl control; control.Source = Opt.ForceSource; control.Follow = Opt.FollowSource;
        LARGE_INTEGER freq, start, t; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&start); double last = 0; std::vector<std::pair<std::string, bool>> held; bool wasUp = false, wasDown = false; int64_t nextReport = 15000; std::vector<Raw> raw(Devices.size()); std::vector<char> ok(Devices.size());
        while (di && !Stop)
        {
            Sleep(2); QueryPerformanceCounter(&t); double sec = (double)(t.QuadPart - start.QuadPart) / (double)freq.QuadPart; float dt = (float)(sec - last); last = sec; int64_t now = (int64_t)(sec * 1000);
            for (size_t i = 0; i < Devices.size(); i++) ok[i] = Devices[i]->Read(raw[i]);
            InputState s; bool up, down, wheelBound; int gear = NoLever, wheel = -1;
            {
                std::lock_guard<std::mutex> l(PadGate);
                for (size_t i = 0; i < Pads.size(); i++) { if (ok[i]) Take(Pads[i], raw[i]); else Pads[i].Ok = false; Pads[i].Exclusive = Devices[i]->Exclusive; }
                if (Step >= 0) Wizard(now);
                auto map = Cfg.Bindings(); auto val = [&](const char* key) { return Val(Pads, *map, Cfg, key); };
                s = { val("steer"), val("throttle"), val("brake"), val("clutch"), val("handbrake") }; up = val("up") > 0.5f; down = val("down") > 0.5f;
                if (map->Find("g1"))
                {
                    static const char* const gears[6] = { "g1", "g2", "g3", "g4", "g5", "g6" };
                    gear = 0; for (int i = 0; i < 6; i++) if (val(gears[i]) > 0.5f) gear = i + 1;
                    if (val("gr") > 0.5f) gear = -1;
                }
                for (const auto& item : map->Items)          // buttons for the camera, the radio and so on
                {
                    if (StepOf(item.first) >= 0) continue;
                    const bool on = val(item.first.c_str()) > 0.5f; auto h = std::find_if(held.begin(), held.end(), [&](const auto& q) { return q.first == item.first; });
                    if (h == held.end()) { held.emplace_back(item.first, on); continue; }
                    if (on && !h->second && Step < 0) { std::lock_guard<std::mutex> g(StateGate); Presses.push_back(item.first); }
                    h->second = on;
                }
                const Binding* b = map->Find("steer"); wheelBound = b != nullptr;
                if (b) for (size_t i = 0; i < Pads.size(); i++) if (Pads[i].Id == b->Device) { if (Pads[i].HasFfb) wheel = (int)i; break; }
            }
            float steer = s.Steer; s.Steer = Clampf(steer, -1, 1); { std::lock_guard<std::mutex> l(StateGate); State = s; }
            if (up && !wasUp) UpEdges++;
            if (down && !wasDown) DownEdges++;
            wasUp = up; wasDown = down; Gear = gear;

            ForceControl::Tick tick; tick.Now = now; tick.Dt = dt; tick.Steer = steer; tick.Want = Opt.AllowForce && FfbOn && wheelBound && Step < 0; tick.Focused = Focused; tick.Known = FfbKnown;
            if (!control.Step(tick, wheel >= 0 ? Devices[(size_t)wheel].get() : nullptr, Cfg)) FfbOn = false;
            if (now >= nextReport) { nextReport = now + 15000; if (wheel >= 0) if (std::string r = Devices[(size_t)wheel]->Report(); !r.empty()) { ForceRefused = Focused && Devices[(size_t)wheel]->Deaf; std::lock_guard<std::mutex> l(StateGate); ForceReport = r; } }
            ForceNow = control.Force; { std::lock_guard<std::mutex> l(StateGate); if (Status != control.Status) { Status = control.Status; if (wheel >= 0) MotorNote = Devices[(size_t)wheel]->Note; } }
        }
        Devices.clear(); if (di) di->Release();
        timeEndPeriod(1); if (com) CoUninitialize();
    }

    // ---- control setup; PadGate is held ----
    void NextStep() { Snapped = false; HitPad = -1; AxisOnly = false; Level = 0; if (Step >= Last) Done(); else Step++; }
    void Done()
    {
        { const auto now = Cfg.Bindings(); const Binding *a = now->Find("steer"), *b = NewB.Find("steer"); if (b && (!a || a->Device != b->Device || a->Full != b->Full)) Cfg.FfbChecked = false; }     // another wheel, or turned the other way
        if (One)
        {
            if (!Ran.empty())
            {
                auto ran = [&](const std::string& k) { return std::find(Ran.begin(), Ran.end(), k) != Ran.end(); };
                // A button or pedal does one thing: whatever had it before loses it.
                for (size_t i = 0; i < NewB.Items.size();)
                {
                    const auto& item = NewB.Items[i]; bool gone = false; if (!ran(item.first)) for (const std::string& k : Ran) if (SameInput(*NewB.Find(k.c_str()), item.second)) gone = true;
                    if (gone) { Lost.push_back(item.first); NewB.Items.erase(NewB.Items.begin() + (std::ptrdiff_t)i); } else i++;
                }
                Cfg.SetBindings(NewB); if (ran("g1")) Cfg.AutoGearbox = false; Cfg.Save();
            }
            Step = -1; return;
        }
        for (const auto& item : Cfg.Bindings()->Items) if (StepOf(item.first) < 0 && !NewB.Items.empty()) NewB.Set(item.first, item.second);       // the setup only asks for the driving controls
        if (!NewB.Items.empty()) { bool gears = NewB.Find("up") || NewB.Find("g1"); Cfg.SetBindings(NewB); if (gears) Cfg.AutoGearbox = false; Cfg.Save(); }
        Step = -1;
    }
    static std::array<uint8_t, 144> Buttons(const Pad& p)       // the hats count as buttons 128 and up, four each
    {
        std::array<uint8_t, 144> b{}; std::memcpy(b.data(), p.Btn, 128);
        for (int i = 0; i < 4; i++) for (int k = 0; k < 4; k++) b[(size_t)(128 + i * 4 + k)] = p.Pov[i] == (uint32_t)k * 9000u ? 128 : 0;
        return b;
    }
    bool Taken(const Pad& p, int i) const { if (One) { const Binding* w = NewB.Find("steer"); return w && w->Kind == 0 && w->Device == p.Id && w->Index == i; } for (const auto& b : NewB.Items) if (b.second.Kind == 0 && b.second.Device == p.Id && b.second.Index == i) return true; return false; }

    struct Moved { int Pad = -1, Axis = 0, Span = 0; };
    /// Follows every axis not yet assigned and returns the one that has travelled furthest in this step.
    Moved Track()
    {
        Moved best;
        for (size_t n = 0; n < Pads.size(); n++)
        {
            const Pad& p = Pads[n]; if (!p.Ok || !Snap[n] || !Rest[n]) continue;
            Travel& s = *Snap[n];
            for (int i = 0; i < 8; i++)
            {
                const auto& r = (*Rest[n])[(size_t)i]; if (!r || Taken(p, i)) continue;
                int v = p.Axis[i]; s.Min[i] = std::min(s.Min[i], std::min(*r, v)); s.Max[i] = std::max(s.Max[i], std::max(*r, v));
                int span = s.Max[i] - s.Min[i]; if (span > best.Span) best = { (int)n, i, span };
            }
        }
        Level = best.Pad < 0 ? 0.0f : std::min(1.0f, (float)std::abs(Pads[(size_t)best.Pad].Axis[best.Axis] - *(*Rest[(size_t)best.Pad])[(size_t)best.Axis]) / 60000.0f);
        return best;
    }

    void Wizard(int64_t now)
    {
        // Where each axis sits untouched is noted once, when setup starts. Windows reports half travel until a control first
        // moves, so for those the first real reading is used instead: it comes in at the resting end.
        if (Step < 0) return;
        Rest.resize(Pads.size()); Snap.resize(Pads.size());
        for (size_t n = 0; n < Pads.size(); n++)
        {
            const Pad& p = Pads[n]; if (!p.Ok) continue;
            if (!Rest[n]) Rest[n].emplace();
            for (int i = 0; i < 8; i++) { auto& r = (*Rest[n])[(size_t)i]; if (!r && (p.Live[i] || (p.Axis[i] != 32767 && p.Axis[i] != 32768))) r = p.Axis[i]; }
        }
        if (!Snapped)
        {
            for (size_t n = 0; n < Pads.size(); n++) { Travel s; s.Btn = Buttons(Pads[n]); for (int i = 0; i < 8; i++) { s.Min[i] = INT_MAX; s.Max[i] = INT_MIN; s.Home[i] = -1; } Snap[n] = s; }
            Snapped = true; return;
        }
        const std::string key = Step < StepCount ? Steps[Step].Key : OneKey; const bool pedal = key == "throttle" || key == "brake" || key == "clutch" || key == "handbrake", button = key != "steer" && (!pedal || key == "handbrake") && !AxisOnly;
        if (HitPad >= 0)
        {
            const Pad& p = Pads[(size_t)HitPad];
            if (Buttons(p)[(size_t)HitIndex] != 0) { if (pedal) Track(); return; }      // wait for release
            if (pedal) { Moved m = Track(); if (m.Pad == HitPad && m.Span > MinTravel) { HitPad = -1; AxisOnly = true; return; } }     // a handbrake that sends both: use its axis
            Binding b; b.Device = p.Id; if (HitIndex < 128) { b.Kind = 1; b.Index = HitIndex; } else { b.Kind = 2; b.Index = (HitIndex - 128) / 4; b.Pov = (HitIndex - 128) % 4 * 9000; }
            Put(key, b); NextStep(); return;
        }
        if (key == "steer")
        {
            float level = 0;
            for (size_t n = 0; n < Pads.size(); n++)
            {
                const Pad& p = Pads[n]; if (!p.Ok || !p.HasFfb) continue;
                for (int i = 0; i < 8; i++)
                {
                    const auto& r = (*Rest[n])[(size_t)i]; if (!r) continue;
                    int m = p.Axis[i] - *r; level = std::max(level, std::min(1.0f, (float)std::abs(m) / 9000.0f));
                    if (std::abs(m) > 9000) { Binding b; b.Device = p.Id; b.Index = i; b.Full = m > 0 ? 1 : -1; Put(key, b); NextStep(); return; }
                }
            }
            Level = level; return;
        }
        if (pedal)
        {
            Moved m = Track();
            if (m.Pad >= 0 && m.Span > MinTravel)
            {
                // Finished only once the control has gone out and come back to its resting end, however long it was held.
                const Pad& p = Pads[(size_t)m.Pad]; Travel& s = *Snap[(size_t)m.Pad]; const int i = m.Axis, lo = s.Min[i], hi = s.Max[i], v = p.Axis[i], first = *(*Rest[(size_t)m.Pad])[(size_t)i]; const float span = (float)m.Span, r = (float)(first - lo) / span;
                const bool unsure = r > 0.35f && r < 0.65f, low = unsure ? v - lo < hi - v : r <= 0.5f, home = (float)(low ? v - lo : hi - v) < span * 0.2f;
                if (!home) s.Home[i] = -1; else if (s.Home[i] < 0 || (float)std::abs(v - s.At[i]) > span * 0.03f) { s.Home[i] = now; s.At[i] = v; }
                // Some pedals do not come back all the way: rest is the less released of before and after, so the car never creeps.
                if (home && now - s.Home[i] > (unsure ? 3000 : 200))
                { Binding b; b.Device = p.Id; b.Index = i; b.Rest = unsure ? v : low ? std::max(first, v) : std::min(first, v); b.Full = low ? hi : lo; Put(key, b); NextStep(); return; }
            }
        }
        if (button) for (size_t n = 0; n < Pads.size(); n++)
        {
            if (!Pads[n].Ok || !Snap[n]) continue;
            auto b = Buttons(Pads[n]); auto& before = Snap[n]->Btn;
            for (size_t i = 0; i < b.size(); i++) if (b[i] != 0 && before[i] == 0) { HitPad = (int)n; HitIndex = (int)i; return; } else if (b[i] == 0) before[i] = 0;
        }
    }
};

InputSystem::InputSystem(Settings& s) : Me(std::make_unique<Impl>(s)) {}
InputSystem::InputSystem(void* window, Settings& s, InputOptions options) : Me(std::make_unique<Impl>(s))
{
    Me->Opt = std::move(options); Me->Window = (HWND)window; Me->Worker = std::thread([m = Me.get()] { m->Loop(); });
}
InputSystem::~InputSystem() { Me->Stop = true; if (Me->Worker.joinable()) Me->Worker.join(); }

InputState InputSystem::Get() const { std::lock_guard<std::mutex> l(Me->StateGate); return Me->State; }
int InputSystem::Lever() const { return Me->Gear; }
int InputSystem::TakeUp() { return Me->UpEdges.exchange(0); }
int InputSystem::TakeDown() { return Me->DownEdges.exchange(0); }
bool InputSystem::HasWheel() const { return Me->Cfg.Bindings()->Find("steer") != nullptr; }
std::vector<Pad> InputSystem::Pads() const { std::lock_guard<std::mutex> l(Me->PadGate); return Me->Pads; }
std::string InputSystem::LastError() const { std::lock_guard<std::mutex> l(Me->StateGate); return Me->Error; }
void InputSystem::SetFocused(bool on) { Me->Focused = on; }
void InputSystem::SetForceOn(bool on, bool known) { Me->FfbKnown = known; Me->FfbOn = on; }
std::string InputSystem::MotorNote() const { std::lock_guard<std::mutex> l(Me->StateGate); return Me->MotorNote; }
bool InputSystem::ForceRefused() const { return Me->ForceRefused; }
std::string InputSystem::TakeForceReport() { std::lock_guard<std::mutex> l(Me->StateGate); return std::exchange(Me->ForceReport, {}); }
bool InputSystem::ForceOn() const { return Me->FfbOn; }
std::string InputSystem::ForceStatus() const { std::lock_guard<std::mutex> l(Me->StateGate); return Me->Status; }
float InputSystem::Force() const { return Me->ForceNow; }

void InputSystem::StartSetup()
{
    std::lock_guard<std::mutex> l(Me->PadGate); Me->NewB = {}; Me->Snapped = false; Me->Rest.clear(); Me->Snap.clear(); Me->HitPad = -1; Me->AxisOnly = false; Me->Level = 0; Me->One = false; Me->Last = StepCount - 1; Me->Ran.clear(); Me->Step = 0;
}
void InputSystem::StartOne(const std::string& key, const std::string& text)
{
    std::lock_guard<std::mutex> l(Me->PadGate); const int at = Impl::StepOf(key); const bool gears = key == "g1";
    Me->NewB = {}; for (const auto& item : Me->Cfg.Bindings()->Items) if (item.first != key && !(gears && Impl::IsGear(item.first))) Me->NewB.Set(item.first, item.second);
    Me->Snapped = false; Me->Rest.clear(); Me->Snap.clear(); Me->HitPad = -1; Me->AxisOnly = false; Me->Level = 0; Me->One = true; Me->OneKey = key; Me->OneText = text; Me->Ran.clear(); Me->Lost.clear();
    Me->Last = gears ? StepCount - 1 : at < 0 ? StepCount : at; Me->Step = at < 0 ? StepCount : at;
}
void InputSystem::Clear(const std::string& key)
{
    BindingMap map; for (const auto& item : Me->Cfg.Bindings()->Items) if (item.first != key && !(key == "g1" && Impl::IsGear(item.first))) map.Set(item.first, item.second);
    Me->Cfg.SetBindings(map); Me->Cfg.Save();
}
std::string InputSystem::SetupText() const { std::lock_guard<std::mutex> l(Me->PadGate); const int i = Me->Step; return i < 0 ? std::string() : i < StepCount ? std::string(Steps[i].Text) : Me->OneText; }
bool InputSystem::SetupIsOne() const { std::lock_guard<std::mutex> l(Me->PadGate); return Me->Step >= 0 && Me->One; }
std::vector<std::string> InputSystem::TakeLost() { std::lock_guard<std::mutex> l(Me->PadGate); return std::exchange(Me->Lost, {}); }
std::vector<std::string> InputSystem::TakePresses() { std::lock_guard<std::mutex> l(Me->StateGate); return std::exchange(Me->Presses, {}); }
std::string InputSystem::Describe(const std::string& key, std::string* device) const
{
    const auto map = Me->Cfg.Bindings(); const Binding* b = map->Find(key.c_str()); if (!b) return "";
    if (device) { *device = "not connected"; std::lock_guard<std::mutex> l(Me->PadGate); for (const Pad& p : Me->Pads) if (p.Id == b->Device) *device = p.Name; }
    static const char* const axes[8] = { "X", "Y", "Z", "RX", "RY", "RZ", "slider 1", "slider 2" };
    if (b->Kind == 1) return "Button " + std::to_string(b->Index + 1);
    if (b->Kind == 2) return b->Pov == 0 ? "Hat up" : b->Pov == 9000 ? "Hat right" : b->Pov == 18000 ? "Hat down" : "Hat left";
    return b->Index >= 0 && b->Index < 8 ? std::string("Axis ") + axes[b->Index] : "Axis";
}
void InputSystem::SkipStep()
{
    std::lock_guard<std::mutex> l(Me->PadGate); if (Me->Step < 0) return;
    if (Me->One && (Me->Step >= StepCount || Me->Last == Me->Step || std::strcmp(Steps[Me->Step].Key, "g1") == 0)) { if (Me->Ran.empty()) Me->Step = -1; else Me->Done(); return; }
    if (std::strcmp(Steps[Me->Step].Key, "g1") == 0) Me->Done(); else Me->NextStep();
}
void InputSystem::CancelSetup() { std::lock_guard<std::mutex> l(Me->PadGate); Me->Step = -1; }
int InputSystem::SetupIndex() const { return Me->Step; }
float InputSystem::SetupLevel() const { return Me->Level; }

std::vector<Pad>& InputSystem::TestPads() { return Me->Pads; }
void InputSystem::Wizard(int64_t nowMs) { std::lock_guard<std::mutex> l(Me->PadGate); Me->Wizard(nowMs); }
float InputSystem::Value(const char* key) const { std::lock_guard<std::mutex> l(Me->PadGate); return Impl::Val(Me->Pads, *Me->Cfg.Bindings(), Me->Cfg, key); }
}
