// Builds roads and drives them hands-free, printing numbers to compare with the original game.
// drive <map> <seed> <level> <car> <axles> <wet> [<setting> <step>]   one full run, with one tuning setting changed
#include "../../Source/TSDRally/Rally/Public/Car.h"
#include <cstdio>
#include <cstdlib>
using namespace rally;

int main(int argc, char** argv)
{
    auto arg = [&](int i, int d) { return argc > i ? std::atoi(argv[i]) : d; };
    int map = arg(1, 0), seed = arg(2, 1), level = arg(3, 0), kind = arg(4, 0), ax = arg(5, 0); Tune tn; if (argc > 8) tn.V[arg(7, 0)] = arg(8, 0);
    auto st = Stage::Make(map, seed, level, arg(6, 0) != 0); double hx = 0, hs = 0, hn = 0, ht = 0;
    for (int i = 0; i < st->N; i++) { hx += st->X[i] - st->Z[i]; hs += st->Y[i]; }
    for (auto& t : st->Trees) ht += t.X + t.Y + t.Z + t.Scale;
    Contact c; for (int i = 0; i < 4000; i++) { double s = (i + 0.37) * st->N / 4001.0; int n = (int)s; double d = -9 + 18 * Stage::R01(i, 7), ch = std::cos((double)st->H[n]), sh = std::sin((double)st->H[n]); double y = st->Height(st->X[n] + ch * d, st->Z[n] + sh * d, c); hn += y + c.Mu + (int)c.Type; }
    std::printf("road N=%d parts=%d feats=%d notes=%d trees=%d xz=%.4f y=%.4f height=%.4f treesum=%.1f\n", st->N, (int)st->Parts.size(), (int)st->Feats.size(), (int)st->Notes.size(), (int)st->Trees.size(), hx, hs, hn, ht);
    std::printf("casts"); for (auto& k : st->Casts) std::printf(" %.3f:%d", k.S, k.Kmh); std::printf("\ncontrols"); for (double k : st->Controls) std::printf(" %.3f", k); std::printf("\n");
    Car car(*st, kind, (Axles)ax, tn); Tsd tsd(*st); Tsd::Pass p; float steer = 0; double t = 0, started = -1; double most = 0; int off = 0; bool wasOff = false; float skill = Tsd::Skill(level);
    double end = map == Stage::Lab ? st->N - 40 : st->FinishS;
    for (int i = 0; i < 1200000 && car.S < end; i++)
    {
        Controls in = AutoDriver::Drive(car, map == Stage::Lab ? 0.8f : skill, steer, 0.001f, st->Timed() ? tsd.Cap(car.S) : 1e9); car.Step(0.001f, in); t += 0.001; car.Hits.clear();
        if (started < 0 && car.S > st->StartS) started = t;
        if (st->Timed() && started >= 0) tsd.Step(car.S, t - started, p), most = std::max(most, tsd.Late);
        bool o = std::abs(car.D) > st->HW[(int)car.S] + 1.5; if (o && !wasOff) off++; wasOff = o;
        if (i == 999 || i == 4999 || i == 19999 || i == 59999) std::printf("t=%d s=%.3f d=%.3f v=%.4f y=%.4f rpm=%.1f gear=%d ffb=%.4f\n", (i + 1) / 1000, car.S, car.D, car.SpeedMs, car.Py, car.Rpm(), car.Gear, car.FfbRaw);
    }
    std::printf("run %.1f s to %.0f m, %.1f points over %d controls, off %d, most late %.1f\n", t, car.S, tsd.Points(), (int)tsd.Passed.size(), off, most);
}
