// Drives cars into trees and prints what broke.
// crash <car>              runs into trees at rising speeds, then tries to drive on
// crash clean <map> <car>  a hands-free run: normal driving must not damage anything
#include "../../Source/TSDRally/Rally/Public/Car.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace rally;

static void Show(const Car& c)
{
    const Damage& d = c.Harm; std::printf("  crush"); for (float q : d.Crush) std::printf(" %.2f", q);
    std::printf(" | toe"); for (auto& w : d.Corners) std::printf(" %.3f", w.Toe); std::printf(" tired"); for (auto& w : d.Corners) std::printf(" %.2f", w.Tired); std::printf(" flat"); for (auto& w : d.Corners) std::printf(" %.2f", w.Flat);
    std::printf(" | bumpers %d %d lamps %d%d%d%d glass %d%d%d%d leak %.2f water %.2f heat %.2f power %.2f total %.2f dents %d\n", (int)d.BumperF, (int)d.BumperR, d.Lamp[0], d.Lamp[1], d.Lamp[2], d.Lamp[3], d.Glass[0], d.Glass[1], d.Glass[2], d.Glass[3], d.Leak, d.Water, d.Heat, d.Power(), d.Total(), (int)d.Dents.size());
}
static bool Sane(const Car& c) { return std::isfinite(c.Px) && std::isfinite(c.Py) && std::isfinite(c.V.Length()) && c.V.Length() < 90 && std::abs(c.Py) < 5000; }

int main(int argc, char** argv)
{
    if (argc > 3 && !std::strcmp(argv[1], "clean"))
    {
        int map = std::atoi(argv[2]), kind = std::atoi(argv[3]); auto st = Stage::Make(map, 101, 0); Car car(*st, kind); Tsd tsd(*st); float steer = 0; double end = map == Stage::Lab ? st->N - 40 : st->FinishS; int off = 0; float cv = 0; double t = 0;
        for (; t < 1200 && car.S < end; t += 0.001) { car.Step(0.001f, AutoDriver::Drive(car, map == Stage::Lab ? 0.8f : Tsd::Skill(0), steer, 0.001f, st->Timed() ? tsd.Cap(car.S) : 1e9)); car.Hits.clear(); for (auto& w : car.Wh) if (w.C > car.Spec.Travel - 0.01f) cv = std::max(cv, w.Cv); if (std::abs(car.D) > st->HW[(int)car.S] + 1.5) off++; }
        std::printf("clean map %d car %d: %.0f m in %.0f s, hardest bottoming %.1f m/s, damage %.3f\n", map, kind, car.S, t, cv, car.Harm.Total()); if (car.Harm.Total() > 0.0001f) Show(car); return 0;
    }
    int kind = argc > 1 ? std::atoi(argv[1]) : 0; auto st = Stage::Make(0, 101, 0); std::printf("== %s\n", CarSpec::All()[kind].Name.c_str());
    const struct { float V, Side, Turn; const char* Name; } runs[] = { { 4, 0, 0, "14 km/h head-on" }, { 8, 0, 0, "29 km/h head-on" }, { 14, 0, 0, "50 km/h head-on" }, { 14, 0.75f, 0, "50 km/h, right front corner" }, { 25, 0.6f, 0, "90 km/h, right front corner" }, { 14, 0, 1.57f, "50 km/h sideways" }, { 10, 0, 3.14f, "36 km/h backwards" }, { 30, 0, 0, "108 km/h head-on" } };
    for (auto& r : runs)
    {
        // A tree well away from others, so that only one blow counts.
        const Tree* tree = nullptr; for (auto& a : st->Trees) { bool alone = true; for (auto& b : st->Trees) if (&a != &b && std::hypot(a.X - b.X, a.Z - b.Z) < 7) { alone = false; break; } Contact q; if (alone && std::abs(st->Height(a.X, a.Z + 8, q) - st->Height(a.X, a.Z, q)) < 0.4) { tree = &a; break; } }
        if (!tree) { std::printf("no tree\n"); return 1; }
        Car car(*st, kind); Contact q; car.Px = tree->X - r.Side; car.Pz = tree->Z + 5.5; car.Py = st->Height(car.Px, car.Pz, q) + car.Spec.RideY + 0.05; car.Q = Quat::AxisAngle({ 0, 1, 0 }, r.Turn); car.V = Vec3(0, 0, -r.V); for (auto& w : car.Wh) w.W = r.V * std::cos(r.Turn) / car.Spec.Radius;
        Controls none; bool ok = true; for (int i = 0; i < 1500; i++) { car.Step(0.001f, none); car.Hits.clear(); ok &= Sane(car); }
        std::printf("%s%s\n", r.Name, ok ? "" : "  NOT SANE"); Show(car); for (auto& n : car.Harm.News) std::printf("  \"%s\"\n", n.c_str());
        // Put it back on the road and see what is left of it.
        car.Reset(400); float steer = 0, top = 0; double off = 0; for (int i = 0; i < 90000; i++) { car.Step(0.001f, AutoDriver::Drive(car, 1.0f, steer, 0.001f, 24)); car.Hits.clear(); top = std::max(top, car.SpeedMs); ok &= Sane(car); if (std::abs(car.D) > st->HW[(int)car.S] + 1.5) off += 0.001; }
        std::printf("  then in 90 s: %.0f m, top %.0f km/h, off the road %.1f s, steering held at %.2f, water %.2f heat %.2f power %.2f%s\n", car.S - 400, top * 3.6f, off, steer, car.Harm.Water, car.Harm.Heat, car.Harm.Power(), ok ? "" : "  NOT SANE");
    }
}
