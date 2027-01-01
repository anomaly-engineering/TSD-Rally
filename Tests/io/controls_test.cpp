// Setting up single controls, buttons for shortcuts, and keyboard keys in the settings file. Needs no data and no device.
//   controls_test <work folder>
#include "Input.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace rally;
static int Failures = 0;
static void Report(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what); if (!ok) Failures++; }

struct Rig
{
    Settings S; InputSystem In{ S }; int64_t Now = 0;
    Rig() { S.ReadOnly = true; for (const char* id : { "wheel", "pedals" }) { Pad p; p.Id = p.Name = id; p.Ok = true; p.HasFfb = p.Id == "wheel"; for (int i = 0; i < 8; i++) { p.Axis[i] = 100; p.Live[i] = true; } p.Axis[0] = p.HasFfb ? 32767 : 100; for (auto& v : p.Pov) v = UINT32_MAX; In.TestPads().push_back(p); } }
    void Run(int ms) { for (int i = 0; i < ms; i += 2) { Now += 2; In.Wizard(Now); } }
    void Button(int i) { Run(20); In.TestPads()[0].Btn[i] = 128; Run(40); In.TestPads()[0].Btn[i] = 0; Run(40); }
    void Pedal(int a) { Run(20); for (int v = 100; v < 60000; v += 3000) { In.TestPads()[1].Axis[a] = v; Run(4); } In.TestPads()[1].Axis[a] = 100; Run(500); }
};
struct FakeMotor : ForceMotor { float Sent = 0, Most = 0; bool Open(std::string&) override { return true; } void Set(float f) override { Sent = f; Most = std::max(Most, std::fabs(f)); } };
static std::string On(Rig& r, const char* key) { return r.In.Describe(key); }

int main(int argc, char** argv)
{
    if (argc < 2) return 2;
    {
        Rig r; r.In.StartOne("throttle"); r.Pedal(3); r.In.StartOne("brake"); r.Pedal(4); Report(On(r, "throttle") == "Axis RX" && On(r, "brake") == "Axis RY" && r.In.SetupIndex() < 0, "one pedal at a time, the other stays");
        r.In.StartOne("steer"); r.Run(20); r.In.TestPads()[0].Axis[0] = 45000; r.Run(20); r.In.TestPads()[0].Axis[0] = 32767; Report(On(r, "steer") == "Axis X", "the wheel by itself");
        r.In.StartOne("camera", "text"); Report(r.In.SetupText() == "text" && r.In.SetupIsOne(), "a shortcut shows its own text"); r.Button(6); Report(On(r, "camera") == "Button 7" && r.In.SetupIndex() < 0, "a shortcut on a wheel button");
        r.In.StartOne("up"); r.Button(6); auto lost = r.In.TakeLost(); Report(On(r, "up") == "Button 7" && On(r, "camera").empty() && lost.size() == 1 && lost[0] == "camera" && r.In.TakeLost().empty(), "a button moves to its new job and the old one is reported");
        r.In.StartOne("throttle"); r.Pedal(4); lost = r.In.TakeLost(); Report(On(r, "throttle") == "Axis RY" && On(r, "brake").empty() && lost.size() == 1 && lost[0] == "brake", "a pedal can move too");
        bool was = r.S.AutoGearbox; r.In.StartOne("g1"); for (int i = 0; i < 7; i++) r.Button(20 + i); Report(On(r, "g1") == "Button 21" && On(r, "g6") == "Button 26" && On(r, "gr") == "Button 27" && On(r, "up") == "Button 7" && was && !r.S.AutoGearbox, "all gears in one go");
        r.In.StartOne("g1"); r.Run(20); r.In.SkipStep(); Report(r.In.SetupIndex() < 0 && On(r, "g3") == "Button 23", "leaving the gear setup at once changes nothing");
        r.In.StartOne("radio"); r.Run(20); r.In.CancelSetup(); Report(On(r, "radio").empty() && On(r, "steer") == "Axis X", "cancelling changes nothing");
        r.In.StartOne("radio"); r.Button(9); r.In.StartSetup(); r.Run(20); r.In.TestPads()[0].Axis[0] = 45000; r.Run(20); for (int i = 0; i < 7; i++) r.In.SkipStep(); Report(r.In.SetupIndex() < 0 && On(r, "radio") == "Button 10" && On(r, "steer") == "Axis X" && On(r, "throttle").empty(), "the full setup keeps the shortcuts");
        r.In.Clear("radio"); Report(On(r, "radio").empty() && On(r, "steer") == "Axis X", "clearing one");
    }
    {
        std::string path = std::string(argv[1]) + "/controls.json"; std::remove(path.c_str()); std::wstring wide(path.begin(), path.end()); { Settings s; s.Load(wide); Report(s.ToJson().find("\"Keys\"") == std::string::npos, "standard keys leave the file as it was"); s.SetKeys({ { "camera", "V" }, { "radio", "" } }); Report(s.Save(), "saved"); }
        Settings t; bool ok = t.Load(wide) == LoadResult::Loaded; auto k = t.Keys(); Report(ok && k.size() == 2 && k[0].first == "camera" && k[0].second == "V" && k[1].second.empty(), "changed keys come back from the file"); Settings u; Report(u.FromJson("{\"Keys\": null}") && u.Keys().empty() && !u.FromJson("{\"Keys\": 5}"), "empty and damaged key lists");
    }
    {
        // Force feedback that comes back by itself: no nudge, a gentle fade-in, the measured direction, and the strength that is shown.
        Settings s; s.ReadOnly = true; s.FfbGain = 0.85f; s.FfbInvert = true; FakeMotor m; ForceControl c; c.Source = [] { return 0.5f; }; ForceControl::Tick t; t.Want = t.Known = true; float early = 0;
        for (int i = 0; i < 2000; i++) { t.Now = i * 2; t.Dt = 0.002f; c.Step(t, &m, s); if (i == 50) early = std::fabs(m.Sent); }
        Report(c.Status == "on" && early < 0.05f && std::fabs(m.Sent + 0.425f) < 0.002f && s.FfbInvert, "remembered force feedback fades in at its full strength");
        t.Focused = false; for (int i = 0; i < 5; i++) c.Step(t, &m, s); Report(m.Sent == 0, "no force while another window is in front"); t.Focused = true; t.Want = false; c.Step(t, &m, s); Report(m.Sent == 0 && c.Status == "off", "switching it off");
        t.Known = false; t.Want = true; t.Steer = 0; m.Most = 0; for (int i = 0; i < 700; i++) { t.Now += 2; c.Step(t, &m, s); } Report(m.Most <= 0.12f && !s.FfbChecked, "switched on by hand: only the small nudge at first");
    auto check = [](float way, float hand, bool& on) { Settings q; q.ReadOnly = true; q.FfbInvert = way > 0; FakeMotor w; ForceControl k; k.Source = [] { return 0.5f; }; ForceControl::Tick u; u.Want = true; bool go = true; w.Most = 0; float most = 0;
        for (int i = 0; i < 5000 && go && k.Status != "on"; i++) { u.Now += 2; u.Dt = 0.002f; u.Steer += (std::fabs(w.Sent) > 0.08f ? w.Sent * way * 0.002f : 0) + hand * 0.002f; go = k.Step(u, &w, q); most = std::max(most, std::fabs(w.Sent)); }
        on = go && k.Status == "on" && q.FfbChecked && most <= 0.221f; return (bool)q.FfbInvert; };
    bool on = false; bool inv = check(1, 0, on); Report(on && !inv, "the measured direction is remembered"); inv = check(-1, 0, on); Report(on && inv, "a wheel that takes the force the other way round");
    check(0, 0, on); Report(!on, "no force on a wheel that did not move"); check(0, 0.05f, on); Report(!on, "no force when only a hand turned it"); s.FfbChecked = true;
        Settings u; u.FromJson("{\"FfbGain\": 0.85}"); Report(!u.FfbOn && !u.FfbChecked, "an older settings file does not switch it on"); s.FfbOn = true; u.FromJson(s.ToJson()); Report(u.FfbOn && u.FfbChecked && std::fabs(u.FfbGain - 0.85f) < 1e-5f, "on, direction and strength come back from the file");
        Rig r; r.S.FfbChecked = true; r.In.StartOne("throttle"); r.Pedal(3); Report(r.S.FfbChecked, "setting up a pedal keeps the direction"); r.In.StartOne("steer"); r.Run(20); r.In.TestPads()[0].Axis[0] = 45000; r.Run(20); Report(!r.S.FfbChecked, "a new wheel has to be measured again");
    }
    {
        // The game controller.
        Report(StickValue(0.1f) == 0 && StickValue(-0.1f) == 0 && StickValue(1) == 1 && StickValue(-1) == -1 && StickValue(NAN) == 0 && StickValue(0.5f) > 0.3f, "play in the middle of the stick, full at the end");
        PadDriver d; InputState c; PadSticks p; auto run = [&](float wheel, float speed, float secs) { for (int i = 0; i < (int)(secs * 1000); i++) { c = {}; c.Steer = wheel; d.Apply(c, p, speed, 1, 0.001f); } };
        run(0.3f, 0, 1); Report(!d.Driving() && c.Steer == 0.3f, "an untouched controller leaves the wheel alone");
        p.Steer = 1; run(0.3f, 0, 0.1f); Report(c.Steer > 0.4f && c.Steer < 0.5f, "the stick turns the wheels quickly but not at once"); run(0.3f, 0, 1); Report(std::fabs(c.Steer - 1) < 1e-4f, "full lock when standing"); run(0.3f, 30, 1); Report(c.Steer > 0.5f && c.Steer < 0.7f, "less lock at speed");
        p.Steer = 0; run(0.3f, 30, 1); Report(d.Driving() && c.Steer == 0, "letting go of the stick goes straight, whatever the wheel does"); run(0.5f, 30, 0.5f); Report(!d.Driving() && c.Steer == 0.5f, "turning the real wheel takes over again");
        p.Throttle = 0.6f; p.Brake = 0.3f; p.Handbrake = true; run(0, 10, 0.1f); Report(std::fabs(c.Throttle - 0.6f) < 1e-5f && std::fabs(c.Brake - 0.3f) < 1e-5f && c.Handbrake == 1, "triggers and handbrake");
        Settings s; s.PadSteer = 0.8f; s.PadRumble = 0; Settings u; Report(u.FromJson(s.ToJson()) && std::fabs(u.PadSteer - 0.8f) < 1e-5f && u.PadRumble == 0, "its settings come back from the file");
    }
    std::printf("%s\n", Failures ? "SOME CHECKS FAILED" : "all checks passed"); return Failures != 0;
}