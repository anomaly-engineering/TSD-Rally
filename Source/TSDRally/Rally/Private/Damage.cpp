#include "../Public/Damage.h"
#include "../Public/Car.h"
#include <algorithm>
#include <cmath>

namespace rally
{
static const char* const Where[4] = { "front left", "front right", "rear left", "rear right" };
void Damage::Tell(const char* what, int corner) { if (Mode != Real || News.size() > 6) return; std::string s = what; if (corner >= 0) { s += ", "; s += Where[corner]; } News.push_back(s); }
void Damage::Repair() { const int mode = Mode, serial = Serial; *this = Damage(); Mode = mode; Serial = serial + 1; }

void Damage::Take(const Hit& h, const CarSpec& s)
{
    if (Mode == Off || !(h.V > 2.5f)) return;
    const float hx = s.WheelX, front = s.WheelF, rear = s.WheelR;
    const bool below = h.Dir.Y > 0.7f && h.P.Y < 0.2f, above = h.P.Y > 0.45f * s.BodyScale.Y;
    // A car body folds about 3.5 cm for every m/s. From below it lands on the skid plate, which is there for that.
    float d = below ? Clampf(0.02f * (h.V - 5), 0, 0.15f) : Clampf(0.035f * (h.V - 2), 0, 0.60f); if (d <= 0) return;

    int z; const bool left = h.P.X < 0, f = h.P.Z < front * 0.75f, r = h.P.Z > rear * 0.75f, side = std::abs(h.P.X) > hx * 0.45f;
    if (below) z = Floor; else if (above) z = Roof; else if (f) z = !side ? Front : left ? FrontLeft : FrontRight; else if (r) z = !side ? Rear : left ? RearLeft : RearRight; else z = left ? Left : Right;
    // Metal that is already folded gives less.
    const float add = d * Clampf(1 - Crush[z] / 0.8f, 0.2f, 1); Crush[z] = std::min(0.75f, Crush[z] + add);
    if (!below)
    {
        // The same spot again makes the dent deeper instead of adding another one.
        Dent* same = nullptr; for (auto& q : Dents) if ((q.P - h.P).Length() < 0.25f && Dot(q.Dir, h.Dir) > 0.7f) same = &q;
        if (same) { same->Depth = std::min(0.6f, same->Depth + add * 0.7f); same->Width = std::max(same->Width, 0.35f + add); }
        else { if (Dents.size() >= 24) Dents.erase(std::min_element(Dents.begin(), Dents.end(), [](const Dent& a, const Dent& b) { return a.Depth < b.Depth; })); Dents.push_back({ h.P, h.Dir, add, 0.35f + add }); }
    }
    Serial++;

    if (f && !below && !above)
    {
        if (d > 0.06f) { if (h.P.X < hx * 0.5f) Lamp[0] = true; if (h.P.X > -hx * 0.5f) Lamp[1] = true; }
        const float c = std::max({ Crush[FrontLeft], Crush[Front], Crush[FrontRight] }); if (c > 0.32f) BumperF = Part::Gone; else if (c > 0.12f && BumperF == Part::Whole) BumperF = Part::Loose;
        if (c > 0.30f) Glass[0] = true;
        const float deep = Crush[Front] + 0.5f * (Crush[FrontLeft] + Crush[FrontRight]); if (deep > 0.14f) { const float was = Leak; Leak = std::max(Leak, Clampf((deep - 0.14f) * 2.5f, 0, 1)); if (was == 0 && Leak > 0) Tell("Radiator leaking"); }
        if (deep > 0.45f) Engine = std::max(Engine, Clampf((deep - 0.45f) * 1.2f, 0, 0.45f));
    }
    if (r && !below && !above)
    {
        if (d > 0.06f) { if (h.P.X < hx * 0.5f) Lamp[2] = true; if (h.P.X > -hx * 0.5f) Lamp[3] = true; }
        const float c = std::max({ Crush[RearLeft], Crush[Rear], Crush[RearRight] }); if (c > 0.32f) BumperR = Part::Gone; else if (c > 0.12f && BumperR == Part::Whole) BumperR = Part::Loose;
        if (c > 0.25f) Glass[3] = true;
    }
    if (z == Left || z == Right) { if (d > 0.14f) Glass[z == Left ? 1 : 2] = true; }
    if (above && d > 0.05f) { Glass[0] = true; if (d > 0.10f) Glass[left ? 1 : 2] = true; if (d > 0.20f) Glass[3] = true; }
    if (below && d > 0.07f) { const float was = Leak; Leak = std::max(Leak, (d - 0.07f) * 2.5f); if (was == 0) Tell("Radiator leaking"); }

    // Wheels close to the blow: arms bend, rims crack.
    if (!below && !above) for (int i = 0; i < 4; i++)
    {
        const float wx = i & 1 ? hx : -hx, wz = i < 2 ? front : rear, dx = h.P.X - wx, dz = h.P.Z - wz, near = Clampf(1.25f - std::sqrt(dx * dx + dz * dz), 0, 1) * d; if (near < 0.03f) continue;
        Corner& w = Corners[i]; const float was = std::abs(w.Toe); w.Toe = Clampf(w.Toe + (wx > 0 ? -1 : 1) * (dz < 0 ? 1 : -1) * (near - 0.03f) * 0.35f, -0.09f, 0.09f);
        if (was < 0.012f && std::abs(w.Toe) >= 0.012f) Tell(i < 2 ? "Steering bent" : "Suspension bent", i);
        w.Tired = std::min(0.8f, w.Tired + near * 1.2f); if (near > 0.22f && w.Hole == 0) { w.Hole = Clampf(near, 0.25f, 1); Tell("Puncture", i); }
    }
}

void Damage::Brush(const Hit& h, float tough, const CarSpec& s)
{
    if (Mode == Off) return; worn += std::min(0.3f, tough / 14000 * (h.V / 15) * (h.V / 15)); if (worn < 1) return; worn -= 1; Take({ h.P, h.Dir, 4.2f }, s);
}

void Damage::Bottom(int i, float v)
{
    if (Mode != Real || v < 3.5f) return; Corner& w = Corners[i];
    w.Tired = std::min(0.8f, w.Tired + 0.06f * (v - 3.5f)); if (v > 7 && w.Hole == 0) { w.Hole = 0.4f; Tell("Puncture", i); }
}

void Damage::Step(float dt, float throttle, float rpmShare, float speed)
{
    if (Mode != Real) return;
    for (auto& w : Corners) if (w.Hole > 0 && w.Flat < 1) w.Flat = std::min(1.0f, w.Flat + dt * w.Hole * 0.35f);
    if (Leak > 0) Water = std::max(0.0f, Water - dt * Leak / 45);
    // Without water the engine warms with the work it does and cools with the wind, over a minute or two.
    const float dry = Clampf((0.6f - Water) / 0.6f, 0, 1), to = 0.5f + dry * (0.45f + 0.55f * throttle * rpmShare - 0.25f * Clampf(speed / 30, 0, 1)); Heat += (to - Heat) * dt / 25;
    if (Heat > 0.85f && !(told & 1)) { told |= 1; Tell("Engine overheating"); }
    if (Heat > 0.95f) Engine = std::min(0.55f, Engine + dt * (Heat - 0.95f) * 0.12f);
}

float Damage::Power() const { return Mode != Real ? 1 : (1 - Engine) * (1 - 0.45f * Clampf((Heat - 0.85f) / 0.25f, 0, 1)); }
float Damage::Drag() const { if (Mode != Real) return 1; float c = 0; for (int i = 0; i < Floor; i++) c += Crush[i]; return 1 + std::min(0.5f, c * 0.35f); }
float Damage::Down() const { return Mode != Real ? 1 : 1 - 0.25f * (BumperF == Part::Gone) - 0.15f * (BumperR == Part::Gone) - std::min(0.3f, Crush[Roof]); }
float Damage::Total() const
{
    float c = 0; for (float q : Crush) c += q; for (auto& w : Corners) c += std::abs(w.Toe) * 2 + w.Tired * 0.2f + w.Flat * 0.25f; return Clampf(c * 0.5f + Engine * 0.7f + (1 - Water) * 0.2f, 0, 1);
}
}
