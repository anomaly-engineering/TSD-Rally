// Compares input, force feedback, telemetry and settings with data recorded from the original C# classes.
//   io_test <data folder> <work folder>    compare; the reference program is unreal\Tests\io\RefIo.cs.txt
//   io_test --devices [seconds]            list controllers; reads only, shared with other programs, never any force
#include "Input.h"
#include "Telemetry.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <thread>
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

using namespace rally;
static int Failures = 0;
static void Report(bool ok, const std::string& what) { std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what.c_str()); if (!ok) Failures++; }

static std::string Slurp(const std::string& path) { std::ifstream f(path, std::ios::binary); return { std::istreambuf_iterator<char>(f), {} }; }
static void Spill(const std::string& path, const std::string& s) { std::ofstream f(path, std::ios::binary); f.write(s.data(), (std::streamsize)s.size()); }

/// Reads what .NET's BinaryWriter wrote.
struct Data
{
    std::string B; size_t At = 0; bool Short = false;
    explicit Data(const std::string& path) : B(Slurp(path)) { if (B.empty()) { std::printf("missing %s\n", path.c_str()); std::exit(2); } }
    template <class T> T Get() { T v{}; if (At + sizeof v > B.size()) { Short = true; return v; } std::memcpy(&v, B.data() + At, sizeof v); At += sizeof v; return v; }
    int I() { return Get<int>(); }
    float F() { return Get<float>(); }
    double D() { return Get<double>(); }
    bool Bit() { return Get<char>() != 0; }
    Vec3 V() { float x = F(), y = F(), z = F(); return { x, y, z }; }
    std::string Bytes(int n) { std::string s = B.substr(At, (size_t)n); At += (size_t)n; return s; }
    std::string Str() { int n = 0, shift = 0; for (;;) { int b = (unsigned char)Get<char>(); n |= (b & 127) << shift; shift += 7; if (b < 128) break; } return Bytes(n); }
    bool Done() const { return !Short && At == B.size(); }
};

/// Counts values that differ, and by how much.
struct Diff
{
    int N = 0, Bad = 0; double Worst = 0;
    void Add(float a, float b) { N++; if (std::memcmp(&a, &b, 4) != 0) { Bad++; double d = std::fabs((double)a - b); Worst = d > Worst || d != d ? d : Worst; } }
    std::string Text() const { char b[120]; std::snprintf(b, sizeof b, "%d values, %d not bit-identical, largest difference %.3g", N, Bad, Worst); return b; }
};

static TelemetryFrame ReadFrame(Data& d)
{
    TelemetryFrame f; f.RunTime = d.F(); f.LapTime = d.F(); f.Paused = d.Bit(); f.S = d.D(); f.StartS = d.D(); f.FinishS = d.D(); f.Px = d.D(); f.Py = d.D(); f.Pz = d.D(); f.V = d.V(); f.Right = d.V(); f.Fwd = d.V();
    for (auto& w : f.Wheels) { w.C = d.F(); w.Cv = d.F(); w.W = d.F(); }
    f.StaticF = d.F(); f.StaticR = d.F(); f.Radius = d.F(); f.Throttle = d.F(); f.SteerPos = d.F(); f.Brake = d.F(); f.Clutch = d.F(); f.Gear = d.I(); f.GearCount = d.I(); f.GLat = d.F(); f.GLon = d.F(); f.EngW = d.F(); f.MaxRpm = d.F(); f.IdleRpm = d.F();
    return f;
}

static void TestTelemetry(const std::string& dir)
{
    Data d(dir + "/tele.bin"); int n = d.I(), bad = 0; TelemetryFrame f; Settings s; Telemetry t(s, 49666); Diff diff;
    for (int i = 0; i < n; i++)
    {
        s.InvertLateralG = d.Bit(); s.InvertLongitudinalG = d.Bit(); s.InvertSuspension = d.Bit(); s.MirrorWorldX = d.Bit(); f = ReadFrame(d); t.Fill(f);
        std::string want = d.Bytes(264); if (std::memcmp(want.data(), t.Packet(), 264) != 0) bad++;
        for (int k = 0; k < 66; k++) { float x; std::memcpy(&x, want.data() + k * 4, 4); diff.Add(t.Packet()[k], x); }
    }
    Report(d.Done() && n > 1000 && bad == 0, "telemetry: " + std::to_string(n) + " packets, " + std::to_string(bad) + " differ; " + diff.Text());

    // over a real socket, on a test port
    SOCKET rx = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = htons(49666); DWORD wait = 2000; setsockopt(rx, SOL_SOCKET, SO_RCVTIMEO, (const char*)&wait, sizeof wait);
    bool bound = bind(rx, (sockaddr*)&a, sizeof a) == 0; char b[1024]; t.Send(); int got = recv(rx, b, sizeof b, 0);
    Report(bound && got == 264 && std::memcmp(b, t.Packet(), 264) == 0 && t.Sent() == 1 && t.Error().empty(), "telemetry: a sent packet arrives whole");
    Settings away; away.TelemetryIp = "192.0.2.1"; Telemetry t2(away, 49666); t2.Fill(f); t2.Send(); Report(recv(rx, b, sizeof b, 0) == 264, "telemetry: an outside address is replaced by this PC");
    t.Finish(f); int stopped = 0; for (int i = 0; i < 5; i++) if (recv(rx, b, sizeof b, 0) == 264) { float v; std::memcpy(&v, b + 7 * 4, 4); if (v == 0) stopped++; }
    Report(stopped == 5, "telemetry: closing leaves five frames of a car that stands still"); closesocket(rx);
    int due = 0; for (int i = 0; i < 10000; i++) if (t.Due(i * 0.001)) due++;
    Report(due > 1100 && due <= 1300, "telemetry: 120 Hz setting gives " + std::to_string(due / 10) + " packets a second in a 1 ms loop");
}

static void TestMaths(const std::string& dir)
{
    Data d(dir + "/maths.bin"); int n = d.I(), units = 0; Diff steer, pedal, force, drive;
    for (int i = 0; i < n; i++)
    {
        int ax = d.I(), rest = d.I(), full = d.I(), wd = d.I(), cd = d.I(), dir1 = d.I(); steer.Add(SteerValue(ax, dir1, wd, cd), d.F()); pedal.Add(PedalValue(ax, rest, full), d.F());
        float f = d.F(), st = d.F(), gain = d.F(), ramp = d.F(), g = WheelForce(f, st, gain, ramp); force.Add(g, d.F()); if (ForceUnits(g) != d.I()) units++;
        if (ForceUnits(f) != d.I()) units++;
        float imp = d.F(); double sec = d.D(); drive.Add(DrivingForce(f, imp, sec), d.F());
    }
    Report(d.Done() && steer.Bad == 0, "steering axis: " + steer.Text()); Report(pedal.Bad == 0, "pedals with dead zones: " + pedal.Text()); Report(force.Bad == 0, "force value with soft lock, gain, fade-in: " + force.Text());
    Report(units == 0, "force in DirectInput units: " + std::to_string(units) + " differ"); Report(drive.Worst < 1e-6, "impact shake: " + drive.Text());
    float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity(); Report(ForceUnits(nan) == 0 && ForceUnits(inf) == 0 && PedalValue(5, 7, 7) == 0, "bad numbers give no force and no pedal");
}

static void TestFollow(const std::string& dir)
{
    Data d(dir + "/follow.bin"); int n = d.I(), rest = 0, wrong = 0; WheelFollow w; Diff diff;
    for (int i = 0; i < n; i++) { bool on = d.Bit(); float want = d.F(), steer = d.F(), feel = d.F(), dt = d.F(); diff.Add(w.Run(on ? std::optional<float>(want) : std::nullopt, steer, feel, dt), d.F()); bool let = d.Bit(); if (let != w.LetGo()) wrong++; rest += let; }
    Report(d.Done() && diff.Worst < 1e-5 && wrong == 0 && rest > 0, "wheel follows auto-driver: " + diff.Text() + ", lets go at the same moments (" + std::to_string(wrong) + " differ)");
}

struct FakeMotor : ForceMotor
{
    bool CanOpen = true; float Sent = 0; int Calls = 0;
    bool Open(std::string& e) override { if (!CanOpen) e = "x"; return CanOpen; }
    void Set(float f) override { Sent = f; Calls++; }
};
static void TestForce(const std::string& dir)
{
    Data d(dir + "/force.bin"); int runs = d.I(), ticks = d.I(), wrong = 0; Diff diff; bool bad = false; float most = 0; std::string seen;
    for (int r = 0; r < runs; r++)
    {
        Settings s; s.ReadOnly = true; s.FfbGain = d.F(); s.FfbInvert = d.Bit(); FakeMotor m; ForceControl c; bool drives = false; float wish = 0, feel = 0; c.Source = [&] { return feel; }; c.Follow = [&] { return drives ? std::optional<float>(wish) : std::nullopt; };
        for (int i = 0; i < ticks; i++)
        {
            ForceControl::Tick t; t.Now = d.Get<int64_t>(); t.Dt = d.F(); t.Steer = d.F(); t.Want = d.Bit(); t.Focused = d.Bit(); drives = d.Bit(); wish = d.F(); feel = d.F(); m.CanOpen = d.Bit(); bool on = c.Step(t, &m, s);
            diff.Add(m.Sent, d.F()); int calls = d.I(); diff.Add(c.Force, d.F()); std::string status = d.Str(); bool inv = d.Bit(), stay = d.Bit(); if (calls != m.Calls || status != c.Status || inv != s.FfbInvert || (t.Want && stay != on)) wrong++;
            most = std::max(most, std::fabs(m.Sent)); if (seen.find("[" + status + "]") == std::string::npos) seen += "[" + status + "]";
        }
    }
    Report(d.Done() && wrong == 0 && diff.Worst < 1e-5, "force feedback sequence: " + std::to_string(runs * ticks) + " updates, " + std::to_string(wrong) + " wrong; " + diff.Text() + ", strongest " + std::to_string(most) + "\n      states reached: " + seen);

    Settings s; s.ReadOnly = true; FakeMotor m; ForceControl c; float feel = 0.5f; c.Source = [&] { return feel; }; ForceControl::Tick t; t.Want = true;
    for (int i = 0; i < 4000; i++) { t.Now = i * 2; t.Dt = 0.002f; if (i == 3000) feel = std::numeric_limits<float>::quiet_NaN(); if (i == 3001) feel = 0.5f; c.Step(t, &m, s); if (!std::isfinite(m.Sent)) bad = true; }
    Report(!bad && std::fabs(m.Sent - 0.15f) < 0.001f, "one bad number from the car does not reach the motor or stick");
    ForceControl none; Report(!none.Step(t, nullptr, s) && none.Status == "bound wheel has no force feedback", "a wheel without a motor switches force feedback off");
}

static void TestKeys(const std::string& dir)
{
    Data d(dir + "/keys.bin"); int n = d.I(); KeyboardDriver k; Diff diff;
    for (int i = 0; i < n; i++)
    {
        InputState c; c.Steer = d.F(); c.Throttle = d.F(); c.Brake = d.F(); c.Clutch = d.F(); c.Handbrake = d.F(); KeyboardDriver::Keys q; q.Left = d.Bit(); q.Right = d.Bit(); q.Up = d.Bit(); q.Down = d.Bit(); q.Space = d.Bit(); float v = d.F(); bool wheel = d.Bit();
        k.Apply(c, q, v, wheel, 0.001f); for (float x : { c.Steer, c.Throttle, c.Brake, c.Clutch, c.Handbrake }) diff.Add(x, d.F());
    }
    Report(d.Done() && diff.Bad == 0, "keyboard driving: " + diff.Text());
}

/// The original drops fields it does not know and writes null for a missing device; apart from that the texts must match line by line.
static bool SameButKept(const std::string& got, std::string want)
{
    auto lines = [](const std::string& s) { std::vector<std::string> v; size_t a = 0; while (a < s.size()) { size_t e = s.find("\r\n", a); if (e == std::string::npos) e = s.size(); std::string l = s.substr(a, e - a); if (!l.empty() && l.back() == 0x2C) l.pop_back(); v.push_back(l); a = e + 2; } return v; };
    for (size_t k; (k = want.find("\"Device\": null")) != std::string::npos;) want.replace(k, 14, "\"Device\": \"\"");
    auto g = lines(got), w = lines(want); size_t k = 0; for (const auto& l : g) if (k < w.size() && l == w[k]) k++;
    return k == w.size();
}

static std::wstring Wide(const std::string& s) { return { s.begin(), s.end() }; }
static void TestSettings(const std::string& dir, const std::string& work)
{
    Data d(dir + "/json.bin"); int n = d.I(), wrong = 0, verdict = 0, kept = 0;
    for (int i = 0; i < n; i++)
    {
        std::string text = d.Bytes(d.I()); bool good = d.Bit(); std::string want = d.Bytes(d.I()); Settings s; bool ok = s.FromJson(text);
        if (ok != good) { if (++verdict <= 12) std::printf("      verdict %d instead of %d: %.150s\n", ok, good, text.c_str()); } else if (ok && s.ToJson() != want) { if (SameButKept(s.ToJson(), want)) kept++; else if (++wrong <= 10) { std::string got = s.ToJson(); size_t k = 0; while (k < got.size() && k < want.size() && got[k] == want[k]) k++; k = k > 40 ? k - 40 : 0; std::printf("      case %d got <%.70s> want <%.70s>\n", i, got.c_str() + k, want.c_str() + k); } }
    }
    Report(d.Done() && wrong == 0 && verdict == 0, "settings text: " + std::to_string(n) + " files, " + std::to_string(verdict) + " judged differently, " + std::to_string(wrong) + " written differently, " + std::to_string(kept) + " differ only by a kept unknown field or missing device");

    std::string path = work + "/settings.json", real = Slurp(dir + "/real-settings.json"); std::remove((path + ".bad").c_str()); std::remove(path.c_str());
    { Settings s; Report(s.Load(Wide(path)) == LoadResult::Missing && s.ToJson() == Slurp(dir + "/defaults.json") && s.Level == 0, "a missing file gives the original's defaults, with level 0"); Report(s.Save() && Slurp(path) == s.ToJson(), "and saving creates it"); }
    Spill(path, real); { Settings s; bool ok = s.Load(Wide(path)) == LoadResult::Loaded && s.Bindings()->Items.size() == 12 && s.Save(); Report(ok && Slurp(path) == real, "a copy of the real settings file comes back byte for byte"); }
    Spill(path, real.substr(0, 700)); { Settings s; bool ok = s.Load(Wide(path)) == LoadResult::Damaged && s.Bindings()->Items.empty(); Report(ok && Slurp(path + ".bad") == real.substr(0, 700), "a damaged file gives defaults and is kept as .bad"); }

    std::string extra = "{\"New\": {\"a\": [1, 2.50, \"x\", null, {}], \"b\": []}, \"Level\": 3, \"Bindings\": {\"steer\": {\"Device\": \"w\", \"Curve\": 1.10}}, \"Big\": 123456789012345678901}";
    { Settings s; bool ok = s.FromJson(extra); std::string out = s.ToJson(); Settings again; ok = ok && again.FromJson(out) && again.ToJson() == out; Report(ok && out.find("2.50") != std::string::npos && out.find("\"Curve\": 1.10") != std::string::npos && out.find("\"Big\": 123456789012345678901") != std::string::npos && s.Level == 3, "unknown fields are kept when saving, also inside a binding"); Spill(work + "/unknown.json", out); }
    { Settings s; s.UseForTest(49555); std::string js = s.ToJson(); Report(js.find("\"TelemetryPort\": 20791") != std::string::npos && js.find("\"Volume\": 0.5") != std::string::npos && s.TelemetryPort == 49555 && s.Volume == 0, "a test run does not save its port or its silence"); }
    Spill(path, real); HANDLE h = CreateFileW(Wide(path).c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    { Settings s; bool ok = s.Load(Wide(path)) == LoadResult::Unreadable && !s.Save(); CloseHandle(h); Report(ok && !s.Save() && Slurp(path) == real, "a file locked by another program is not overwritten with defaults"); }
    std::string deep(100000, '['); { Settings s; Report(!s.FromJson(deep), "a hostile, deeply nested file is refused"); }
    { Settings s; s.FromJson("{\"Bindings\":{\"steer\":{\"Device\":\"a\",\"Index\":99},\"brake\":{\"Device\":\"a\",\"Kind\":1,\"Index\":-1},\"clutch\":{\"Device\":\"a\",\"Kind\":2,\"Index\":4}}}"); InputSystem in(s); Pad p; p.Id = "a"; p.Ok = true; in.TestPads().push_back(p); Report(in.Value("steer") == 0 && in.Value("brake") == 0 && in.Value("clutch") == 0, "bindings that point outside a controller read as nothing"); }
}

static void TestWizard(const std::string& dir)
{
    Data d(dir + "/wizard.bin"); int runs = d.I(), total = 0, wrong = 0, files = 0; Diff level, value;
    for (int r = 0; r < runs; r++)
    {
        Settings s; s.ReadOnly = true; InputSystem in(s); for (const char* id : { "wheel", "pedals", "hb" }) { Pad p; p.Id = id; p.Ok = true; p.HasFfb = p.Id == "wheel"; for (int& x : p.Axis) x = 32767; for (uint32_t& x : p.Pov) x = UINT32_MAX; in.TestPads().push_back(p); }
        int n = d.I(); int64_t now = 0; in.StartSetup();
        for (int i = 0; i < n; i++, total++)
        {
            for (int e = d.I(); e > 0; e--) { int kind = d.I(); Pad& p = in.TestPads()[(size_t)d.I()]; int k = d.I(), v = d.I(); if (kind == 0) { p.Axis[k] = v; p.Live[k] = true; } else if (kind == 1) p.Btn[k] = (uint8_t)v; else if (kind == 2) p.Pov[k] = (uint32_t)v; else p.Ok = v != 0; }
            if (d.I() == 1) in.SkipStep(); else { now += 2; in.Wizard(now); }
            if (in.SetupIndex() != d.I()) wrong++;
            level.Add(in.SetupLevel(), d.F());
        }
        if (d.Str() != s.ToJson()) files++;
        for (const char* k : { "steer", "throttle", "brake", "clutch", "handbrake", "up", "g3" }) value.Add(in.Value(k), d.F());
    }
    Report(d.Done() && wrong == 0 && level.Bad == 0 && files == 0 && value.Bad == 0, "control setup: " + std::to_string(runs) + " setups, " + std::to_string(total) + " updates, " + std::to_string(wrong) + " wrong steps, " + std::to_string(files) + " different results; level " + level.Text());
}

static int Devices(int seconds)
{
    HWND w = CreateWindowExW(0, L"STATIC", L"io_test", WS_OVERLAPPED, 0, 0, 10, 10, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr); Settings s; s.ReadOnly = true; InputOptions o; o.Background = true; o.AllowForce = false;
    auto t0 = std::chrono::steady_clock::now(); { InputSystem in(w, s, o); std::this_thread::sleep_for(std::chrono::milliseconds(1500 + seconds * 1000));
    for (const Pad& p : in.Pads())
    {
        std::printf("%s|%s|ffb %d|excl %d|ok %d|", p.Name.c_str(), p.Id.c_str(), p.HasFfb, p.Exclusive, p.Ok); for (int i = 0; i < 8; i++) std::printf("%s%d", i ? " " : "", p.Axis[i]);
        std::printf("|"); for (int i = 0; i < 4; i++) std::printf("%s%u", i ? " " : "", p.Pov[i]);
        std::printf("|"); bool first = true; for (int i = 0; i < 128; i++) if (p.Btn[i]) { std::printf("%s%d", first ? "" : ",", i); first = false; }
        std::printf("\n");
    }
    std::printf("error: %s\n", in.LastError().c_str()); }
    std::fprintf(stderr, "closed cleanly after %.2f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count()); DestroyWindow(w); return 0;
}

int main(int argc, char** argv)
{
    if (argc > 1 && std::strcmp(argv[1], "--devices") == 0) return Devices(argc > 2 ? std::atoi(argv[2]) : 0);
    if (argc < 3) { std::printf("io_test <data folder> <work folder> | --devices\n"); return 2; }
    WSADATA w; if (WSAStartup(MAKEWORD(2, 2), &w) != 0) return 2;
    std::string dir = argv[1]; TestTelemetry(dir); TestMaths(dir); TestFollow(dir); TestForce(dir); TestKeys(dir); TestSettings(dir, argv[2]); TestWizard(dir);
    std::printf("%s\n", Failures ? "SOME CHECKS FAILED" : "all checks passed"); return Failures != 0;
}
