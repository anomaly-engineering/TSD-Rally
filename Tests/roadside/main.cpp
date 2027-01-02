// What stands beside the roads: checks that nothing reaches the road, floats, or has a tree in it, and counts the places.
// roadside [map seed [level]]   without numbers: all maps with many seeds
#include "../../Source/TSDRally/Rally/Public/Stage.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <chrono>
using namespace rally;

static int Check(int map, int seed, bool show, int level)
{
    const auto t0 = std::chrono::steady_clock::now(); auto st = Stage::Make(map, seed, level); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    int bad = 0, near = 0, lanes = 0, places = 0; double nearest = 99, tilt = 0; std::map<std::string, int> kinds; auto cry = [&](const char* what, double x, double z, double v) { if (bad++ < 12) { int n; double s, d, o; st->Locate(x, z, n, s, d, o); std::printf("  BAD map %d seed %d: %s at s %.0f d %.1f (%.2f)\n", map, seed, what, s, d, v); } };
    for (auto& s : st->Sites) { kinds[Stage::PlaceName(s.Kind)]++; (s.Kind == 0 ? lanes : places)++; if (show) std::printf("  %-12s s %.0f side %d\n", Stage::PlaceName(s.Kind), s.S, s.Side); if (std::abs(s.S - st->StartS) < 60 || s.S > st->FinishS - 200) cry("too near start or finish", s.X, s.Z, s.S); }
    for (auto& b : st->Blocks)
    {
        const double c = std::cos(b.Angle), q = std::sin(b.Angle); double lo = 1e9, hi = -1e9;
        for (int i = -2; i <= 2; i++) for (int j = -2; j <= 2; j++)
        {
            const double u = i * b.Hx / 2, v = j * b.Hz / 2, x = b.X + u * c - v * q, z = b.Z + u * q + v * c; int n; double s, d, o; st->Locate(x, z, n, s, d, o); const double off = std::max(std::abs(d), o) - st->HW[n]; nearest = std::min(nearest, off); if (off < 1.2) cry("reaches the road", x, z, off); if (off < 6.5 && b.Top > 2.95f) { near++; cry("tall thing near the road", x, z, off); }
            Contact k; const double y = st->Height(x, z, k, false); lo = std::min(lo, y); hi = std::max(hi, y);
        }
        if (std::max(b.Hx, b.Hz) > 2.2f && b.Top > 2.3f) { tilt = std::max(tilt, hi - lo); if (hi - lo > .5) cry("building on a slope", b.X, b.Z, hi - lo); }
        st->TreesNear(b.X, b.Z, [&](const Tree& t) { const double dx = t.X - b.X, dz = t.Z - b.Z, u = std::abs(dx * c + dz * q) - b.Hx, v = std::abs(dz * c - dx * q) - b.Hz; if (u < 1.5 && v < 1.5) cry("tree in something", t.X, t.Z, std::max(u, v)); });
    }
    for (auto& t : st->Trees) if (st->PaveDist(t.X, t.Z) < 1.5) cry("tree on a side road", t.X, t.Z, 0);
    for (size_t a = 0; a < st->Blocks.size(); a++) for (size_t b = a + 1; b < st->Blocks.size() && b < a + 400; b++)
    { const Block &p = st->Blocks[a], &q = st->Blocks[b]; if (p.Hx * p.Hz < .2f || q.Hx * q.Hz < .2f) continue; const double dx = q.X - p.X, dz = q.Z - p.Z, c = std::cos(p.Angle), s = std::sin(p.Angle); if (std::abs(dx * c + dz * s) < p.Hx - .1 && std::abs(dz * c - dx * s) < p.Hz - .1) cry("one thing inside another", q.X, q.Z, 0); }
    std::printf("map %d seed %d: %.0f ms, %.1f km, %d side roads, %d places, %d props, %d blocks, nearest %.1f m, steepest under a building %.2f |", map, seed, ms, st->N / 1000.0, lanes, places, (int)st->Props.size(), (int)st->Blocks.size(), nearest, tilt); for (auto& k : kinds) std::printf(" %s %d", k.first.c_str(), k.second); std::printf("\n"); return bad;
}

int main(int argc, char** argv)
{
    if (argc > 2) return Check(std::atoi(argv[1]), std::atoi(argv[2]), true, argc > 3 ? std::atoi(argv[3]) : 2) ? 1 : 0;
    int bad = 0; for (int map = 0; map < Stage::Maps; map++) for (int seed : { 1, 7, 42, 101, 5, 999, 1234, 77777 }) bad += Check(map, seed, false, seed % 4); std::printf("%d bad\n", bad); return bad ? 1 : 0;
}
