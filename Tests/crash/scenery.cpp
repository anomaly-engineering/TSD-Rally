// Drives cars into what stands beside the road, one thing at a time.
// scenery            every kind of thing at several speeds: what it costs, what breaks, and that nothing gets through a trunk or a big rock
#include "../../Source/TSDRally/Rally/Public/Car.h"
#include <cstdio>
using namespace rally;

int main()
{
    auto st = Stage::Make(0, 101, 0); int bad = 0; struct Kind { const char* Name; Snag P; bool Stops; };
    auto thing = [](PropKind k, float r, float top, float tough, float mass) { Snag p; p.Kind = k; p.R = r; p.Top = top; p.Tough = tough; p.Mass = mass; return p; };
    const Kind kinds[] = { { "fern-sized fir", thing(PropKind::Young, 0.04f, 1, 300, 0), false }, { "bush", thing(PropKind::Bush, 0.3f, 1.3f, 1300, 0), false }, { "young fir 3.6 m", thing(PropKind::Young, 0.1f, 3.6f, 6000, 0), false }, { "young fir 4.9 m", thing(PropKind::Young, 0.13f, 4.8f, 14800, 0), false }, { "cactus", thing(PropKind::Pulp, 0.45f, 1, 1600, 0), false },
        { "stone 45 kg", thing(PropKind::Rock, 0.2f, 0.25f, 0, 45), false }, { "stone 250 kg", thing(PropKind::Rock, 0.36f, 0.45f, 0, 250), false }, { "boulder", thing(PropKind::Rock, 0.8f, 1, 0, 0), true }, { "tree", thing(PropKind::Trunk, 0.17f, 7, 0, 0), true } };
    // A flat place on the straight before the start, without the stage's own trees.
    for (const Kind& k : kinds) for (float v : { 4.f, 12.f, 20.f, 35.f }) for (float side : { 0.f, 0.7f })
    {
        Car car(*st, 2); car.Reset(20); Controls none; for (int i = 0; i < 800; i++) { Controls b; b.Brake = b.Handbrake = 1; car.Step(0.001f, b); } car.Harm.Repair();
        auto all = std::make_shared<Scatter>(); Snag p = k.P; const Vec3 f = car.Fwd, r = car.Right; p.X = (float)(car.Px + f.X * 5 + r.X * side); p.Z = (float)(car.Pz + f.Z * 5 + r.Z * side); Contact c; p.Y = (float)st->Height(p.X, p.Z, c); all->Add(p); car.Around = all;
        car.V = Vec3(f.X, 0, f.Z) * v; for (auto& w : car.Wh) w.W = v / car.Spec.Radius; const double x0 = car.Px, z0 = car.Pz; float g = 0, spin = 0; bool ok = true; double deep = 1e9;
        for (int i = 0; i < 1200; i++)
        {
            car.Step(0.001f, none); car.Hits.clear(); g = std::max(g, std::abs(car.GLon)); spin = std::max(spin, car.Wv.Length()); ok &= std::isfinite(car.Px + car.Py + car.V.Length()) && car.V.Length() < v + 3;
            for (int j = -1; j <= 1; j++) deep = std::min(deep, std::hypot(car.Px + car.Fwd.X * j * car.Spec.BodyStep - p.X, car.Pz + car.Fwd.Z * j * car.Spec.BodyStep - p.Z) - car.Spec.BodyR - p.R);
        }
        const bool through = k.Stops && deep < -0.15; if (!ok || through || (k.Stops && v > 5 && car.Harm.Dents.empty())) bad++;
        std::printf("%-16s %3.0f km/h %s: after %5.1f km/h, went %4.1f m, %4.1f g, turned %.1f, damage %.2f, dents %d, lamps %d%d, flat %d%s%s\n", k.Name, v * 3.6f, side > 0 ? "corner" : "middle", car.V.Length() * 3.6f, std::hypot(car.Px - x0, car.Pz - z0), g, spin, car.Harm.Total(), (int)car.Harm.Dents.size(), car.Harm.Lamp[0], car.Harm.Lamp[1], car.Harm.Corners[1].Hole > 0, all->All[0].Down ? ", it is down" : "", !ok ? "  BLEW UP" : through ? "  WENT THROUGH" : "");
    }
    // A car that stands against a young tree and pushes gets past it; one that stands against a trunk does not.
    for (int solid = 0; solid < 2; solid++)
    {
        Car car(*st, 2); car.Reset(20); auto all = std::make_shared<Scatter>(); Snag p = kinds[solid ? 8 : 2].P; p.X = (float)(car.Px + car.Fwd.X * 2.3); p.Z = (float)(car.Pz + car.Fwd.Z * 2.3); Contact c; p.Y = (float)st->Height(p.X, p.Z, c); all->Add(p); car.Around = all; Controls go; go.Throttle = 1;
        double t = 0; for (; t < 15 && std::hypot(car.Px - p.X, car.Pz - p.Z) < 8 && !(t > 1 && all->All[0].Down); t += 0.001) { car.Step(0.001f, go); car.Hits.clear(); } std::printf("pushing against %s: %s after %.1f s\n", solid ? "a tree" : "a young fir", all->All[0].Down ? "down" : "still stands", t); if (solid == (int)all->All[0].Down) bad++;
    }
    std::printf(bad ? "%d BAD\n" : "all fine\n", bad); return bad != 0;
}
