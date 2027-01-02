// Drives cars into the houses, walls, fences and signs beside real stages.
// stand <map>        nothing may get into a wall or blow up; what breaks has to break; prints what it costs on average
#include "../../Source/TSDRally/Rally/Public/Car.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
using namespace rally;

int main(int n, char** a)
{
    const int map = n > 1 ? std::atoi(a[1]) : 0; int bad = 0, runs = 0; double deepest = 9; struct Sum { int N = 0, Down = 0, Dents = 0; double V = 0, G = 0, Harm = 0; }; std::map<std::string, Sum> all;
    for (int seed : { 101, 7 })
    {
        auto st = Stage::Make(map, seed, 0); auto sc = std::make_shared<Scatter>(); std::vector<int> of; st->Stand(*sc, of); std::map<std::string, int> done;
        for (int i = 0; i < (int)sc->All.size(); i++)
        {
            const Snag p = sc->All[i]; const std::string name = Stage::Thing(st->Props[of[i]].Kind); if (done[name]++ >= 3) continue;
            for (float v : { 6.f, 16.f, 30.f }) for (int from = 0; from < 2; from++)
            {
                // At the long side or the short one, from the side of the road, a little off the middle; alone, so that it is this one that gets hit.
                int m; double s, d, ov; st->Locate(p.X, p.Z, m, s, d, ov); double rx, rz; st->At(s, 0, rx, rz); float fx = from ? p.C : -p.S, fz = from ? p.S : p.C; if (fx * (p.X - rx) + fz * (p.Z - rz) < 0) { fx = -fx; fz = -fz; }
                Car car(*st, runs % 5); car.Reset(s); const double away = (from ? p.Hx : p.Hz) + 3.4, off = ((runs % 3) - 1) * 0.5 * std::min(0.8f, from ? p.Hz : p.Hx); Contact c; car.Px = p.X - fx * away - fz * off; car.Pz = p.Z - fz * away + fx * off; car.Py = st->Height(car.Px, car.Pz, c) + car.Spec.RideY; car.Q = Quat::AxisAngle({ 0, 1, 0 }, (float)std::atan2(-(double)fx, -(double)fz)); car.V = Vec3(fx, 0, fz) * v; for (auto& w : car.Wh) w.W = v / car.Spec.Radius;
                auto one = std::make_shared<Scatter>(); Snag q = p; q.Y = (float)st->Height(p.X, p.Z, c); one->Add(q); car.Around = one; Controls none; double deep = 9; float g = 0; bool ok = true;
                for (int k = 0; k < 900; k++) { car.Step(0.001f, none); car.Hits.clear(); g = std::max(g, std::abs(car.GLon)); ok &= std::isfinite(car.Px + car.Py + car.V.Length()) && car.V.Length() < v + 9; if (!one->All[0].Down && car.Py - 0.3 < q.Y + q.Top) for (int j = -1; j <= 1; j++) { float nx, nz; deep = std::min(deep, one->All[0].Gap(car.Px + car.Fwd.X * j * car.Spec.BodyStep, car.Pz + car.Fwd.Z * j * car.Spec.BodyStep, nx, nz) - car.Spec.BodyR); } }
                const bool through = p.Solid() && deep < -0.25; if (p.Solid()) deepest = std::min(deepest, deep); Sum& t = all[name]; runs++; if (!ok || through) { bad++; if (bad < 12) std::printf("  %s seed %d v %.0f side %d: %s, %.2f m in\n", name.c_str(), seed, v, from, ok ? "got in" : "blew up", -deep); }
                if (v == 16) { t.N++; t.Down += one->All[0].Down; t.Dents += !car.Harm.Dents.empty(); t.V += car.V.Length() * 3.6; t.G += g; t.Harm += car.Harm.Total(); }
            }
        }
    }
    for (auto& [k, t] : all) std::printf("%-13s after 58 km/h: %5.1f km/h left, %.1f g, damage %.2f, dented %3d%%, down %3d%%\n", k.c_str(), t.V / t.N, t.G / t.N, t.Harm / t.N, 100 * t.Dents / t.N, 100 * t.Down / t.N);
    std::printf("map %d: %d crashes, %d bad, deepest into a wall %.2f m\n", map, runs, bad, -deepest); return bad != 0;
}
