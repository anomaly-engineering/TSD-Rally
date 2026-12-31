// Drives cars into the barriers and arches of every stage: nothing may get through, and nothing may blow up.
// fence            all head-on and glancing hits
// fence auto <map> <seed> <level> <car> [wet]   a hands-free run through start and finish until it stands: it must not touch anything
#include "../../Source/TSDRally/Rally/Public/Car.h"
#include <cstdio>
#include <cstdlib>
using namespace rally;

int main(int argc, char** argv)
{
    if (argc > 5)
    {
        int map = std::atoi(argv[2]), seed = std::atoi(argv[3]), level = std::atoi(argv[4]), kind = std::atoi(argv[5]); auto st = Stage::Make(map, seed, level, argc > 6); Tsd tsd(*st); int bad = 0; double far = 0;
        for (int part = 0; part < 2; part++)
        {
            Car car(*st, kind); car.Reset(part ? st->FinishS - 700 : Stage::GridS); float steer = 0; int hits = 0;
            for (int i = 0; i < 90000; i++) { car.Step(0.001f, AutoDriver::Drive(car, Tsd::Skill(level), steer, 0.001f, st->Timed() ? tsd.Cap(car.S) : 1e9)); if (car.Impact > 0.05f && (car.S < st->StartS + 30 || car.S > st->FinishS - 40)) for (auto& h : car.Hits) if (std::abs(h.Dir.Y) < 0.3f) hits++; car.Hits.clear(); if (!part && car.S > st->StartS + 60) break; if (part && car.S > st->FinishS && car.SpeedMs < 0.2f) break; }
            if (part) far = car.S - st->FinishS; bad += hits;
        }
        std::printf("map %d seed %d level %d car %d: %d hits, stands %.0f m past the finish\n", map, seed, level, kind, bad, far); return bad ? 1 : 0;
    }
    int bad = 0, n = 0; double worst = 0;
    for (int map = 0; map < 4; map++)
    {
        auto st = Stage::Make(map, 101, 0); std::printf("map %d: %d solid things\n", map, (int)st->Fences.size());
        for (int kind = 0; kind < 5; kind++) for (float v : { 3.f, 12.f, 25.f, 45.f }) for (float ang : { 0.15f, 0.7f, 1.57f }) for (size_t k = 1; k < st->Fences.size(); k += 13)
        {
            const Fence& w = st->Fences[k]; double mx = (w.Ax + w.Bx) / 2, mz = (w.Az + w.Bz) / 2; int i = (int)w.S; double h = st->H[i], side = w.Side ? w.Side : 0;
            // heading: along the road, turned toward the thing; the row across the road is met straight on
            double a = w.Side ? h + side * ang : h, fx = std::sin(a), fz = -std::cos(a); double back = 4.5; if (w.Kind == Fence::ArchLeg && ang < 1) continue;
            Car car(*st, kind); Contact q; car.Px = mx - fx * back; car.Pz = mz - fz * back; car.Py = st->Height(car.Px, car.Pz, q) + car.Spec.RideY + 0.02; car.Q = Quat::AxisAngle({ 0, 1, 0 }, (float)-a); car.V = Vec3((float)fx * v, 0, (float)fz * v); car.S = w.S; for (auto& o : car.Wh) o.W = v / car.Spec.Radius;
            double rx = std::cos(h), rz = std::sin(h), top = 0; Controls none; bool ok = true, hit = false; double was = w.Side ? side * ((car.Px - mx) * rx + (car.Pz - mz) * rz) : 0;
            for (int t = 0; t < 1500; t++)
            {
                car.Step(0.001f, none); hit |= car.Impact > 0.02f; car.Hits.clear(); ok &= std::isfinite(car.Px + car.Py + car.V.Length()) && car.V.Length() < v + 6; top = std::max(top, (double)car.Wv.Length());
                double lx = car.Px - mx, lz = car.Pz - mz, along = lx * -rz + lz * rx; if (w.Kind == Fence::Barrier && w.Side && std::abs(along) < 1.0) worst = std::max(worst, side * (lx * rx + lz * rz)); if (!w.Side) worst = std::max(worst, lx * std::sin(h) - lz * std::cos(h));
            }
            // A slow car may come to rest in the snow bank before it gets there.
            n++; const bool stopped = v < 5 && was < 0 && car.V.Length() < 0.8f;
            if (!ok || (!hit && !stopped)) { bad++; if (bad < 12) std::printf("  BAD map %d car %d v %.0f angle %.2f fence %d kind %d: %s\n", map, kind, v, ang, (int)k, (int)w.Kind, ok ? "never touched" : "blew up"); }
        }
    }
    std::printf("%d crashes, %d bad, deepest the middle of a car got past a barrier: %.2f m\n", n, bad, worst); return bad ? 1 : 0;
}
