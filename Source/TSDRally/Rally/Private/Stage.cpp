#include "../Public/Stage.h"
#include "../Public/Scatter.h"
#include <thread>

namespace rally
{
static uint32_t Hash(int a, int b, int c)
{ uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u + (uint32_t)c * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
double Stage::R01(int a, int b, int c) { return Hash(a, b, c) / 4294967296.0; }
double Stage::Noise(double x, double y, int seed)
{
    int ix = (int)std::floor(x), iy = (int)std::floor(y); double fx = x - ix, fy = y - iy;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    double a = R01(ix, iy, seed), b = R01(ix + 1, iy, seed), c = R01(ix, iy + 1, seed), d = R01(ix + 1, iy + 1, seed);
    return (a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy) * 2 - 1;
}

int Stage::CastAt(double s) const { int k = Casts.empty() ? 50 : Casts[0].Kmh; for (auto& c : Casts) if (s >= c.S) k = c.Kmh; else break; return k; }

/// How far part i has taken over at this place, 0 to 1. Patches are about 20 m long and part of a lane wide.
double Stage::Into(int i, double s, double d, double soft) const
{
    double t = (s - Parts[i].S) / MixLen; if (t <= 0) return 0; if (t >= 1) return 1;
    double u = 2 * t - 1, edge = Signd(u) * (0.52 * std::abs(u) + 0.58 * std::pow(std::abs(u), 14)), wide = std::abs(d) < 5 ? d : Signd(d) * (5 + (std::abs(d) - 5) / 5);
    return SmoothStep(-soft, soft, edge - 0.78 * Noise(s / 19, wide / 2.3, 71) - 0.22 * Noise(s / 8, wide / 1.4, 72));
}
Surf Stage::RoadAt(double s, double d) const
{
    if (Parts.empty()) return Road;
    for (int i = (int)Parts.size() - 1; i > 0; i--) if (s > Parts[i].S && Into(i, s, d, 0.1) > 0.5) return Parts[i].Road;
    return Parts[0].Road;
}
Surf Stage::LowRoad(double s) const
{
    if (Parts.empty()) return Road;
    int i = (int)Parts.size() - 1; while (i > 0 && s < Parts[i].S) i--;
    Surf a = Parts[i].Road; if (i == 0 || s > Parts[i].S + MixLen) return a;
    Surf b = Parts[i - 1].Road; return a == Surf::Snow || b == Surf::Snow ? Surf::Snow : Surf::Gravel;
}
double Stage::Share(Surf r, double s, double d, double soft) const
{
    if (Parts.empty()) return Road == r ? 1 : 0;
    double w = Parts[0].Road == r ? 1 : 0;
    for (size_t i = 1; i < Parts.size() && s > Parts[i].S; i++) w += ((Parts[i].Road == r ? 1 : 0) - w) * Into((int)i, s, d, soft);
    return w;
}
double Stage::Trend(Surf r, double s) const
{
    if (Parts.empty()) return Road == r ? 1 : 0;
    double w = Parts[0].Road == r ? 1 : 0;
    for (size_t i = 1; i < Parts.size() && s > Parts[i].S; i++) w += ((Parts[i].Road == r ? 1 : 0) - w) * SmoothStep(Parts[i].S, Parts[i].S + MixLen, s);
    return w;
}
void Stage::IndexFeats()
{
    featIdx.assign(N / 32 + 2, {}); int last = (int)featIdx.size() - 1;
    for (int k = 0; k < (int)Feats.size(); k++) for (int i = std::max(0, (int)((Feats[k].S0 - 5) / 32)); i <= std::min(last, (int)((Feats[k].S1 + 5) / 32)); i++) featIdx[i].push_back(k);
}
const std::vector<int>& Stage::Near(double s) const { return featIdx[Clampi((int)(s / 32), 0, (int)featIdx.size() - 1)]; }

Stage::Stage(std::string name, std::string blurb, Surf road, const std::vector<Seg>& segs, float hw, const std::function<double(double)>& elev, std::vector<Feat> feats,
             double hills, double treeDensity, const std::function<float(double)>& width, std::vector<Part> parts, Land country, double treeLine, double snowLine, int map, int seed)
    : Name(std::move(name)), Blurb(std::move(blurb)), Road(road), Feats(std::move(feats)), Country(country), TreeLine(treeLine), SnowLine(snowLine), Parts(std::move(parts))
{
    std::vector<double> k; for (auto& g : segs) for (int i = 0; i < g.Len; i++) k.push_back(g.Ang * HalfTurn / 180 / g.Len);
    N = (int)k.size(); FinishS = N - RunOff(Name);
    // Box blur twice: gives clothoid-like corner entries.
    for (int pass = 0; pass < 2; pass++)
    {
        std::vector<double> o(N); const int r = 6;
        for (int i = 0; i < N; i++) { double t = 0; for (int j = -r; j <= r; j++) t += k[Clampi(i + j, 0, N - 1)]; o[i] = t / (2 * r + 1); }
        k.swap(o);
    }
    X.resize(N); Z.resize(N); Y.resize(N); H.resize(N); K.resize(N); HW.resize(N);
    double x = 0, z = 0, h = 0;
    for (int i = 0; i < N; i++)
    {
        X[i] = x; Z[i] = z; H[i] = (float)h; K[i] = (float)k[i]; HW[i] = width ? width(i) : hw;
        h += k[i]; x += std::sin(h - k[i] / 2); z -= std::cos(h - k[i] / 2);
        double e = (elev(i) - elev(GridS + 7)) * SmoothStep(GridS + 7, GridS + 80, i);      // level where the car waits
        for (auto& f : Feats) if (f.Kind == FK::Jump) e += JumpH * f.Amp * SmoothStep(f.S0, f.S0 + 22, i) * (1 - SmoothStep(f.S0 + 23, f.S0 + 23 + f.Lam * JumpL, i));
        Y[i] = (float)e;
    }
    IndexFeats(); BuildGrid(hills); BuildNotes(); PlaceSites(map, seed); PlantTrees(treeDensity); PutFences();
}

void Stage::BuildGrid(double hills)
{
    const double m = 260;
    GX = *std::min_element(X.begin(), X.end()) - m; GZ = *std::min_element(Z.begin(), Z.end()) - m;
    GW = (int)((*std::max_element(X.begin(), X.end()) - GX + m) / Cell) + 1; GH = (int)((*std::max_element(Z.begin(), Z.end()) - GZ + m) / Cell) + 1;
    Base.resize((size_t)GW * GH); nearest.resize((size_t)GW * GH);
    // The road always leads away from its start, so every row of the land crosses it once: that tells the mountain's side from the valley's.
    std::vector<double> cross(GH); { int n = N - 1; for (int j = 0; j < GH; j++) { const double pz = GZ + j * Cell; while (n > 0 && Z[n] < pz) n--; cross[j] = X[n]; } }
    auto rows = [&](int from, int step)
    {
        for (int j = from; j < GH; j += step) for (int i = 0; i < GW; i++)
        {
            double px = GX + i * Cell, pz = GZ + j * Cell, best = 1e18, sw = 0, sy = 0; int bi = 0;
            for (int n = 0; n < N; n += 6)
            {
                double dx = X[n] - px, dz = Z[n] - pz, d2 = dx * dx + dz * dz;
                if (d2 < best) { best = d2; bi = n; }
                double w = 1 / ((d2 + 30) * (d2 + 30)); sw += w; sy += w * Y[n];
            }
            nearest[(size_t)j * GW + i] = bi;
            double dist = std::sqrt(best), hill = 0.6 + 0.5 * Noise(px / 170, pz / 170, 5) + 0.22 * Noise(px / 60, pz / 60, 6);
            double land = sy / sw + hills * hill * SmoothStep(12, 230, dist) + 0.35 * Noise(px / 14, pz / 14, 7) * SmoothStep(8, 25, dist);
            if (Country == Land::Desert) land += Mesa(px, pz) * SmoothStep(45, 150, dist);
            if (Country == Land::Alpine)
            {
                // Rock on the left, a long way down on the right.
                const double far = std::max(0.0, dist - 9), side = Clampd((px - cross[j]) / (14 + far * 0.8), -1, 1), rough = Noise(px / 75, pz / 75, 15), crag = Noise(px / 23, pz / 23, 16);
                const double up = 6.5 * SmoothStep(5, 13, dist) * SmoothStep(-0.55, 0.35, Noise(px / 55, pz / 55, 17)) + 460 * (1 - std::exp(-far * (0.72 + 0.22 * rough) / 460)) + 7 * crag * SmoothStep(14, 60, dist);
                const double down = 2.5 * SmoothStep(6, 14, dist) + 300 * (1 - std::exp(-far * (0.52 + 0.20 * rough) / 300)) - 5 * crag * SmoothStep(14, 60, dist);
                land += side < 0 ? -side * up : -side * down;
            }
            Base[(size_t)j * GW + i] = (float)land;
        }
    };
    int cores = Clampi((int)std::thread::hardware_concurrency() - 2, 1, 16); std::vector<std::thread> t;
    for (int i = 1; i < cores; i++) t.emplace_back(rows, i, cores);
    rows(0, cores); for (auto& q : t) q.join();
}

void Stage::BuildNotes()
{
    for (int i = 20; i < N - 60;)
    {
        if (std::abs(K[i]) < 0.006) { i++; continue; }
        int j = i, sg = Signd(K[i]); double mx = 0, ang = 0;
        while (j < N - 1 && Signd(K[j]) == sg && std::abs(K[j]) >= 0.006) { mx = std::max(mx, (double)std::abs(K[j])); ang += std::abs(K[j]); j++; }
        double rad = 1 / mx; int sev = rad < 20 ? 1 : rad < 32 ? 2 : rad < 50 ? 3 : rad < 80 ? 4 : rad < 120 ? 5 : 6;
        std::string t = sev == 1 && ang > 1.9 ? "HAIRPIN" : std::to_string(sev);
        if (j - i > 75) t += " LONG";
        Notes.push_back({ (double)i, (sg > 0 ? "RIGHT " : "LEFT ") + t, sg, sev, (double)j }); i = j;
    }
    for (auto& f : Feats)
        if (f.Kind == FK::Jump) Notes.push_back({ f.S0 + 15, "JUMP" });
        else if (f.Kind == FK::Sand) Notes.push_back({ f.S0, f.Side < 0 ? "SAND LEFT" : f.Side > 0 ? "SAND RIGHT" : "SAND" });
        else if (f.Kind == FK::Ice && f.Name.empty() && f.Amp == 0) Notes.push_back({ f.S0, f.Side < 0 ? "ICE LEFT" : f.Side > 0 ? "ICE RIGHT" : "ICE" });
    for (size_t i = 1; i < Parts.size(); i++) { Notes.push_back({ Parts[i].S, "MIXED " + Parts[i - 1].Name + " AND " + Parts[i].Name }); Notes.push_back({ Parts[i].S + MixLen, "ONTO " + Parts[i].Name }); }
    std::stable_sort(Notes.begin(), Notes.end(), [](const Note& a, const Note& b) { return a.S < b.S; });
}

void Stage::PlantTrees(double density)
{
    const double c = 6.5;
    for (int j = 0; j < GH * Cell / c - 1; j++) for (int i = 0; i < GW * Cell / c - 1; i++)
    {
        double px = GX + (i + 0.1 + 0.8 * R01(i, j, 11)) * c, pz = GZ + (j + 0.1 + 0.8 * R01(i, j, 12)) * c;
        double keep = density * (0.75 + 0.9 * Noise(px / 45, pz / 45, 13));
        if (R01(i, j, 14) > keep) continue;
        int n; double s, d, over; Locate(px, pz, n, s, d, over);
        double ad = std::max(std::abs(d), over); if (ad < HW[n] + 5.5 || ad > 170 || Built(px, pz, 2.6)) continue;
        Contact ct; Tree t{ (float)px, (float)Height(px, pz, ct), (float)pz, (float)(0.7 + 0.75 * R01(i, j, 15)) };
        if (Built(px, pz, 16)) { const double e = 1.3; Contact q; const double a = Height(px - e, pz, q), b = Height(px + e, pz, q), f = Height(px, pz - e, q), g = Height(px, pz + e, q); if (std::hypot(b - a, g - f) > 1.1) continue; }      // not on the banks of a yard, where its foot would hang in the air
        if (Country == Land::Alpine && R01(i, j, 18) > Growth(px, pz, t.Y)) continue;
        treeHash[HashKey(px, pz)].push_back((int)Trees.size()); Trees.push_back(t);
    }
}

void Stage::At(double s, double d, double& x, double& z) const
{
    s = Clampd(s, 0, N - 1.001); const int i = (int)s; const double t = s - i, h = H[i] + (H[i + 1] - H[i]) * t;
    x = X[i] + (X[i + 1] - X[i]) * t + std::cos(h) * d; z = Z[i] + (Z[i + 1] - Z[i]) * t + std::sin(h) * d;
}

/// Crowd barriers and arches at the start and the finish, and a row across the road where it ends.
void Stage::PutFences()
{
    if (Name == MapName(Lab)) return;
    const double len = 2.32; Contact ct;
    auto put = [&](Fence::Sort kind, double s0, double d0, double s1, double d1, float r, float high, float give, int side)
    {
        Fence f{}; f.Kind = kind; At(s0, d0, f.Ax, f.Az); At(s1, d1, f.Bx, f.Bz); f.S = (s0 + s1) / 2; f.R = r; f.Give = give; f.Side = side;
        f.Top = (float)std::max(Height(f.Ax, f.Az, ct, false), Height(f.Bx, f.Bz, ct, false)) + high; Fences.push_back(f);
    };
    auto row = [&](double from, double to) { for (int q = -1; q <= 1; q += 2) for (double s = from; s + len <= to; s += len) put(Fence::Barrier, s, q * (HW[(int)s] + 2.7), s + len, q * (HW[(int)(s + len)] + 2.7), 0.05f, 1.1f, 0.85f, q); };
    auto arch = [&](double s) { for (int q = -1; q <= 1; q += 2) { const double w = ArchWide(HW[(int)s]), d = q * 5.75 * w; put(Fence::ArchLeg, s, d, s, d, (float)(0.55 * (1 + w) / 2), 5.4f, 0.45f, q); } };
    row(StartS - 21, StartS + 26); arch(StartS + 2); row(FinishS - 34, FinishS + 24); arch(FinishS + 1);
    const double e = FinishS + RunOff(Name) - 6; const int many = (int)std::ceil(2 * (HW[(int)e] + 1.6) / len); for (int i = 0; i < many; i++) put(Fence::Barrier, e, (i - many / 2.0) * len, e, (i + 1 - many / 2.0) * len, 0.05f, 1.1f, 0.85f, 0);
}

/// Project a world point on the road: nearest sample n, distance s, signed offset d (+ = right).
void Stage::Locate(double x, double z, int& n, double& s, double& d, double& over) const
{
    int gi = Clampi((int)((x - GX) / Cell + 0.5), 0, GW - 1), gj = Clampi((int)((z - GZ) / Cell + 0.5), 0, GH - 1);
    n = nearest[(size_t)gj * GW + gi]; double best = D2(n, x, z);
    while (true)
    {
        int b = n;
        for (int o = -5; o <= 5; o++) { int m = n + o; if (m < 0 || m >= N) continue; double q = D2(m, x, z); if (q < best) { best = q; b = m; } }
        if (b == n) break; n = b;
    }
    double sh = std::sin((double)H[n]), ch = std::cos((double)H[n]), dx = x - X[n], dz = z - Z[n];
    d = dx * ch + dz * sh; double t = dx * sh - dz * ch;
    double sc = std::max(0.35, 1 - K[n] * d); s = n + t / sc;   // arc-length correction keeps s continuous in corners
    over = s < 0 ? -s : s > N - 1 ? s - (N - 1) : 0; s = Clampd(s, 0, N - 1.001);
}

double Stage::Mesa(double x, double z)
{ const double m = Noise(x / 430, z / 430, 8) + 0.22 * Noise(x / 95, z / 95, 9) + 0.075 * Noise(x / 27, z / 27, 11); return 62 * SmoothStep(0.22, 0.30, m) + 20 * SmoothStep(0.00, 0.20, m) + 3 * Noise(x / 40, z / 40, 10) * SmoothStep(0.33, 0.40, m); }
double Stage::SnowOn(double x, double z, double y) const
{ return Country != Land::Alpine ? 0 : SmoothStep(SnowLine - 40, SnowLine + 150, y + 55 * Noise(x / 60, z / 60, 19) + 30 * Noise(x / 17, z / 17, 20)); }
double Stage::Growth(double x, double z, double y) const { return Country != Land::Alpine ? 1 : 1 - SmoothStep(TreeLine - 90, TreeLine + 25, y + 45 * Noise(x / 80, z / 80, 24)); }
double Stage::Spread(FK kind, double s, double d) const
{
    double ice = 0;
    for (int i : Near(s))
    {
        auto& f = Feats[i]; if (f.Kind != kind || s < f.S0 - 3 || s > f.S1 + 3) continue;
        double w = SmoothStep(f.S0 - 1.5, f.S0 + 1.5, s + 1.5 * Noise(s / 2, d / 1.1, 51)) * (1 - SmoothStep(f.S1 - 1.5, f.S1 + 1.5, s + 1.5 * Noise(s / 2, d / 1.1, 52)));
        if (f.Side != 0) w *= SmoothStep(-0.2, 0.2, d * f.Side + 0.25 * Noise(s / 1.7, 9, 53));
        ice = std::max(ice, w);
    }
    return ice;
}
double Stage::YAt(double s) const
{
    int i = (int)s; double t = s - i, a = Y[std::max(i - 1, 0)], b = Y[i], c = Y[std::min(i + 1, N - 1)], e = Y[std::min(i + 2, N - 1)];
    return b + 0.5 * t * (c - a + t * (2 * a - 5 * b + 4 * c - e + t * (3 * (b - c) + e - a)));
}
double Stage::BaseAt(double x, double z) const
{
    double u = Clampd((x - GX) / Cell, 0, GW - 1.001), v = Clampd((z - GZ) / Cell, 0, GH - 1.001); int i = (int)u, j = (int)v; u -= i; v -= j; size_t q = (size_t)j * GW + i;
    return (Base[q] * (1 - u) + Base[q + 1] * u) * (1 - v) + (Base[q + GW] * (1 - u) + Base[q + GW + 1] * u) * v;
}

/// Road-only relief, including features and, when fine is set, grain too small to draw.
double Stage::Relief(double s, double d, double hw, bool fine) const
{
    double ad = std::abs(d), h = 0, calm = 1, on = 1 - SmoothStep(hw - 0.3, hw + 0.5, ad);
    for (int fi : Near(s))
    {
        auto& f = Feats[fi]; if (s < f.S0 || s > f.S1) continue;
        double w = SmoothStep(f.S0, f.S0 + 1.5, s) * (1 - SmoothStep(f.S1 - 1.5, f.S1, s)) * on;
        if (f.Side != 0) w *= SmoothStep(-0.15, 0.15, d * f.Side);
        switch (f.Kind)
        {
        case FK::Washboard: h += w * f.Amp * std::sin(2 * HalfTurn * (s - f.S0) / f.Lam); break;
        case FK::Ridge: { double q = std::fmod(s - f.S0, f.Lam) - f.Lam / 2; h += w * f.Amp * std::exp(-q * q / 0.02); break; }
        case FK::Joints: { double q = std::fmod(s - f.S0, f.Lam) - f.Lam / 2; h -= w * f.Amp * std::exp(-q * q / 0.004); break; }
        case FK::Cobbles: h += w * f.Amp * std::abs(std::sin(HalfTurn * s / f.Lam)) * std::abs(std::sin(HalfTurn * (d / f.Lam + 0.5 * std::floor(s / f.Lam)))); break;
        case FK::Potholes: case FK::Stones:
        {
            int ci = (int)std::floor(s / f.Lam), cj = (int)std::floor(d / f.Lam); double r = f.Kind == FK::Potholes ? 0.38 : 0.13, t = 0;
            for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++)
            {
                if (R01(ci + a, cj + b, 21) > 0.6) continue;
                double qs = (ci + a + R01(ci + a, cj + b, 22)) * f.Lam - s, qd = (cj + b + R01(ci + a, cj + b, 23)) * f.Lam - d;
                double q = (qs * qs + qd * qd) / (r * r); if (q < 1) t = std::max(t, (1 - q) * (1 - q));
            }
            h += w * (f.Kind == FK::Potholes ? -1 : 1) * f.Amp * t; break;
        }
        case FK::Smooth: calm = std::min(calm, 1 - 0.95 * w); break;
        default: break;
        }
    }
    double wS = Share(Surf::Snow, s, d), wG = Share(Surf::Gravel, s, d), wT = Share(Surf::Tarmac, s, d), h0 = h;
    if (wS > 0)
    {
        // packed snow: soft and quiet, two polished ruts; bare ice is nearly glass-smooth
        h = 0; double ice = IceAt(s, d), soft = 1 - 0.92 * ice, c = d - 0.3 * std::sin(s / 41), q = (std::abs(c) - 0.8) / 0.26;
        h -= 0.030 * soft * std::exp(-q * q) * on * (0.6 + 0.4 * Noise(s / 13, 3, 31)); h += soft * 0.011 * Noise(s / 2.6, d / 1.5, 32) * on; h -= 0.012 * ice * on;
        if (fine) h += on * (soft * 0.0030 * Noise(s / 0.55, d / 0.5, 33) + 0.0004 * Noise(s / 0.2, d / 0.3, 34));
        h0 += h * wS;
    }
    if (wG > 0)
    {
        const double sand = SandAt(s, d); calm *= 1 - 0.75 * sand;
        h = 0; double c = d - 0.35 * std::sin(s / 37), q = (std::abs(c) - 0.8) / 0.24;
        // Blown sand: soft waves with ripples on them.
        if (sand > 0) h += sand * on * (0.05 + 0.045 * Noise(s / 3.4, d / 2.2, 35) + 0.007 * std::sin(s / 0.085 + 2 * Noise(s / 2, d, 36)));
        h -= 0.035 * calm * std::exp(-q * q) * on * (0.6 + 0.4 * Noise(s / 11, 3, 31)); h += calm * 0.013 * Noise(s / 1.9, d / 1.3, 32) * on;
        if (fine) h += calm * on * (0.0065 * Noise(s / 0.45, d / 0.4, 33) + 0.0025 * Noise(s / 0.17, d / 0.2, 34));
        h0 += h * wG;
    }
    if (wT > 0)
    {
        h = 0; h -= 0.004 * d * d / hw * on; h += calm * 0.005 * Noise(s / 3.1, d / 2, 32) * on;
        if (fine) h += calm * on * (0.0011 * Noise(s / 0.4, d / 0.4, 33) + 0.0006 * Noise(s / 0.15, d / 0.2, 34));
        h0 += h * wT;
    }
    return h0;
}

double Stage::HeightSD(double s, double d, double x, double z, bool fine, double over) const
{
    int n = Clampi((int)(s + 0.5), 0, N - 1); double hw = HW[n], ad = std::max(std::abs(d), over > 0 ? over + hw : 0);
    double bank = Clampd(K[n] * 1.3, -0.055, 0.055), dc = Clampd(d, -hw - 1, hw + 1), r = YAt(s) - dc * bank, wb = Trend(Surf::Snow, s);
    if (wb > 0) r += wb * 0.42 * SmoothStep(hw + 0.1, hw + 1.3, ad) * (1 - SmoothStep(hw + 1.7, hw + 3.6, ad));
    if (wb < 1) r -= (1 - wb) * (Country == Land::Desert ? 0.07 : 0.22) * SmoothStep(hw, hw + 1.6, ad) * (1 - SmoothStep(hw + 1.6, hw + 4, ad));
    if (ad < hw + 0.6) r += Relief(s, d, hw, fine);
    double off = SmoothStep(hw, hw + 1.5, ad);
    if (off > 0) { r += off * 0.05 * Noise(x / 2.3, z / 2.3, 41); if (fine) r += off * 0.011 * Noise(x / 0.6, z / 0.6, 42); }
    double b = SmoothStep(hw + 1.5, hw + 8, ad);
    return b <= 0 ? r : r + (Shaped(x, z, ad) - r) * b;
}

double Stage::Height(double x, double z, Contact& c, bool fine) const
{
    int n; double s, d, over; Locate(x, z, n, s, d, over); c = {}; c.S = s; c.D = d;
    bool onRoad = std::abs(d) < HW[n] + 0.2 && over == 0; Surf road = RoadAt(s, d);
    c.Type = onRoad ? road : road == Surf::Snow ? Surf::Snow : Country == Land::Desert ? Surf::Sand : Surf::Grass; if (onRoad && Country == Land::Desert && SandAt(s, d) > 0.5) c.Type = Surf::Sand; if (onRoad && road == Surf::Snow && IceAt(s, d) > 0.5) c.Type = Surf::Ice;
    if (onRoad) for (int i : Near(s)) { auto& f = Feats[i]; if (f.Kind == FK::LooseGravel && s >= f.S0 && s <= f.S1) c.Type = Surf::Gravel; }
    bool paved = false; if (!onRoad && Sites.size()) { Paving lay; if (PaveDist(x, z, &lay) < 0) { paved = true; c.Type = road = lay.Road; } }      // side roads and yards
    auto set = [&c](float mu, float px, float py, float slide, float roll) { c.Mu = mu; c.Px = px; c.Py = py; c.Slide = slide; c.Roll = roll; };
    switch (c.Type)
    {
    case Surf::Tarmac: set(1.24f, 0.072f, 0.095f, 0.87f, 0.013f); break;
    case Surf::Gravel: set(road == Surf::Tarmac ? 0.76f : 0.98f, 0.100f, 0.115f, 0.96f, 0.028f); break;
    // winter grip assumes studded rally tyres
    case Surf::Snow: if (onRoad || paved) set(0.66f, 0.115f, 0.130f, 0.96f, 0.030f); else set(0.52f, 0.16f, 0.18f, 0.97f, 0.16f); break;
    // Sand: the tyre digs in, so it needs more slip and rolls heavily; packed desert floor beside the road less so than a drift on it.
    case Surf::Sand: set(0.76f, 0.135f, 0.150f, 0.98f, onRoad ? 0.085f : 0.070f); break;
    case Surf::Ice: set(0.24f, 0.085f, 0.105f, 0.82f, 0.011f); break;
    default: set(0.90f, 0.110f, 0.130f, 0.97f, 0.040f); break;
    }
    // Rubber that slides over wet tarmac loses more than it does on a dry road. The tyres give a little more than Soaked, which the average speeds are planned with: that is the driver's margin.
    if (Wet) { c.Mu *= c.Type == Surf::Gravel ? 0.92f : c.Type == Surf::Tarmac ? 0.82f : c.Type == Surf::Grass ? 0.90f : Soaked(c.Type); if (c.Type == Surf::Tarmac) c.Slide = 0.83f; }
    c.Slide = 1 - 0.3f * (1 - c.Slide);                          // past its limit a tyre lets go gently, so there is still something left to steer with
    return HeightSD(s, d, x, z, fine, over);
}
const std::string* Stage::FeatureAt(double s) const { for (auto& f : Feats) if (!f.Name.empty() && s >= f.S0 - 1 && s <= f.S1 + 1) return &f.Name; return nullptr; }

static const char* const names[] = { "Pine Ridge", "Col de Pierre", "Frostvatn", "All Surfaces", "Haptics Lab", "Mesa Roja", "Falcon Pass" };
static const char* const blurbs[] = { "Gravel forest. Ruts, washboard, stones, jumps.", "Tarmac mountain road. Hairpins, joints, loose patches.", "Snow forest. Snowbanks and occasional ice patches.", "Gravel, tarmac and icy snow, blending together.", "Practice strip, no timing. One haptic effect at a time.", "Fast desert road. Blown sand, washboard, big jumps.", "Climb to the snow line. Tarmac hairpins, then gravel." };
const char* Stage::MapName(int id) { return names[id]; }
const char* Stage::MapBlurb(int id) { return blurbs[id]; }

/// Random rally stage, 7 to 12 km. Map 0 gravel, 1 tarmac, 2 snow, 3 all of them in random order with a kilometre of both surfaces mixed between, Desert sand and gravel, Mountain tarmac that turns to gravel on the way up.
/// The heading stays within 80 degrees of one direction, so the road can never cross itself; layouts whose bends come too close are thrown away.
/// The order in which random numbers are drawn matters: it is what makes a seed give the same road as in the original game.
std::unique_ptr<Stage> Stage::Generate(int map, int seed, int pace, bool wet)
{
    NetRandom r(seed * 5 + map); auto R = [&r](double a, double b) { return a + (b - a) * r.NextDouble(); };
    static const char* const kinds[] = { "GRAVEL", "TARMAC", "SNOW" };
    const bool dry = map == Desert, high = map == Mountain; const int count = map == 3 ? 3 : high ? 2 : 1;
    double open = Tsd::Paces[pace].Open, bend = 80 / std::pow(open, 0.25), wave = std::pow(open, 0.3), low = std::pow(open, -0.75);
    while (true)
    {
        std::vector<int> order{ 0, 1, 2 }; if (map < 3) order = { map }; else if (dry) order = { 0 }; else if (high) order = { 1, 0 }; else r.Shuffle(order);
        double goal = R(7100, 11500), each = count == 1 ? goal : (goal - (count - 1) * MixLen) / count;
        std::vector<Seg> segs{ { 150, 0 } }; std::vector<Feat> feats; std::vector<Part> parts; double s = 150, h = 0, start = 0;
        auto Go = [&](double len, double ang) { len = std::nearbyint(len); segs.push_back({ len, ang }); s += len; h += ang; };
        for (int part = 0; part < (int)order.size(); part++)
        {
            int k = order[part]; parts.push_back({ start, k == 0 ? Surf::Gravel : k == 1 ? Surf::Tarmac : Surf::Snow, kinds[k] });
            double pure = part > 0 ? start + MixLen : start, end = pure + each * R(0.97, 1.03), jump = high ? 1e9 : pure + R(450, 800); bool slick = k == 2 || (part > 0 && order[part - 1] == 2);
            std::vector<std::pair<double, double>> busy;
            while (s < end - 60)
            {
                if (s > jump)
                {
                    double amp = (k == 0 ? R(0.9, dry ? 1.45 : 1.3) : 0.8) * low; feats.push_back({ FK::Jump, s + 45, s + 85, amp, 14 }); busy.push_back({ s + 10, s + 150 });
                    Go(170 * std::sqrt(open), 0); jump = s + (k == 0 ? R(700, 1400) : R(2500, 4000));
                }
                if (dry)
                {
                    // Wide open: long straights and quick, sweeping bends, now and then a tight one round a wash.
                    double to; do to = R(-62, 62); while (std::abs(to - h) < 14);
                    const double ang = to - h, rad = R(0, 1) < 0.22 ? R(38, 70) : R(85, 240); Go(std::max(32.0, rad * open * std::abs(ang) * HalfTurn / 180), ang); Go(R(70, 330) * std::sqrt(open), 0); continue;
                }
                if (high && R(0, 1) < 0.45)
                {
                    // Switchback: right round to the other side.
                    const double to = -Signd(h) * R(0.72, 1) * bend, ang = to - h; Go(std::max(32.0, R(20, 34) * open * std::abs(ang) * HalfTurn / 180), ang); Go(R(60, 190) * std::sqrt(open), 0); continue;
                }
                double to; do to = R(-bend, bend); while (std::abs(to - h) < bend * 0.275);
                double ang = to - h, sharp = std::abs(ang) * HalfTurn / 180;
                double rad = k == 2 || (slick && s < pure) ? R(42, 140) : sharp > 1.9 ? (k == 1 ? R(22, 38) : R(25, 45)) : R(34, 130);
                Go(std::max(32.0, rad * open * sharp), ang); Go(R(35, 130) * std::sqrt(open), 0);
            }
            auto Put = [&](double gapA, double gapB, const std::vector<std::function<Feat(double)>>& make)
            {
                double at = pure + R(part > 0 ? 40 : 110, 160);
                for (int i = 0;; i++)
                {
                    Feat f = make[i % make.size()](at); if (f.S1 > s - 40) break;
                    if (std::any_of(busy.begin(), busy.end(), [&f](auto& b) { return f.S0 < b.second && f.S1 > b.first; })) { at += 45; i--; continue; }
                    feats.push_back(f); at = f.S1 + R(gapA, gapB);
                }
            };
            // Braced initialisers draw left to right, as the original does.
            auto F = [&R](FK kind, double la, double lb, double amp, double wa, double wb) { return [&R, kind, la, lb, amp, wa, wb](double a) { return Feat{ kind, a, a + R(la, lb), amp, wa == wb ? wa : R(wa, wb) }; }; };
            if (dry) Put(70, 190, { F(FK::Sand, 24, 60, 0, 1, 1), F(FK::Washboard, 35, 60, 0.020, 0.7, 1.1), [&](double a) { return Feat{ FK::Sand, a, a + R(30, 70), 0, 1, r.Next(2) * 2 - 1 }; }, F(FK::Stones, 60, 110, 0.030, 0.9, 1.2), F(FK::Sand, 18, 40, 0, 1, 1), F(FK::Potholes, 40, 60, 0.050, 1.7, 2.1) });
            else if (k == 0) Put(80, 170, { F(FK::Washboard, 28, 42, 0.018, 0.7, 1.1), F(FK::Stones, 80, 130, 0.033, 0.9, 1.1), F(FK::Potholes, 50, 75, 0.057, 1.6, 1.9) });
            if (k == 1) Put(90, 180, { F(FK::Joints, 90, 130, 0.016, 5, 7), F(FK::LooseGravel, 24, 34, 0, 1, 1), F(FK::Potholes, 45, 60, 0.038, 2.1, 2.1), F(FK::Cobbles, 45, 60, 0.022, 0.32, 0.32) });
            if (k == 2) Put(90, 170, { F(FK::Ice, 25, 40, 0, 1, 1), F(FK::Washboard, 28, 38, 0.016, 0.7, 0.9), F(FK::Ice, 20, 32, 0, 1, 1), F(FK::Stones, 60, 80, 0.032, 1.05, 1.05),
                [&](double a) { return Feat{ FK::Ice, a, a + R(40, 55), 0, 1, r.Next(2) * 2 - 1 }; }, F(FK::Potholes, 35, 45, 0.045, 1.8, 1.8) });
            start = s;
        }
        Go(200 + 110, 0); if (s - 212 < 7000 || s - 212 > 12000 || !Clear(segs)) continue;
        double p1 = R(0, 6), p2 = R(0, 6), p3 = R(0, 6); std::function<double(double)> elev;
        if (dry) elev = [=](double x) { x /= wave; return 3.4 * std::sin(x / 120 + p1) + 0.8 * std::sin(x / 41 + p2) + 15 * std::sin(x / 1100 + p3); };
        else if (high) elev = [=](double x) { x /= wave; return 0.060 * x + 24 * std::sin(x / 640 + p3) + 1.9 * std::sin(x / 92 + p1) + 0.4 * std::sin(x / 29 + p2); };
        else if (map == 0) elev = [=](double x) { x /= wave; return 5.5 * std::sin(x / 97 + p1) + 1.3 * std::sin(x / 33 + p2) + 0.17 * std::sin(x / 9.5) + 14 * std::sin(x / 900 + p3); };
        else if (map == 1) elev = [=](double x) { x /= wave; return 95 * (std::sin(x / 2300 + p3) - std::sin(p3)) + 2.2 * std::sin(x / 88 + p1) + 0.5 * std::sin(x / 27 + p2); };
        else if (map == 2) elev = [=](double x) { x /= wave; return 3.6 * std::sin(x / 105 + p1) + 0.9 * std::sin(x / 37 + p2) + 10 * std::sin(x / 1000 + p3); };
        else elev = [=](double x) { x /= wave; return 4.6 * std::sin(x / 101 + p1) + 1.1 * std::sin(x / 35 + p2); };
        static const double hills[] = { 26, 55, 30, 28, 14, 12, 14 }, trees[] = { 0.58, 0.30, 0.50, 0.46, 0.22, 0.045, 0.62 }; Surf first = parts[0].Road; if (count == 1) parts.clear(); const double top = high ? 0.060 * s / wave : 0;
        std::unique_ptr<Stage> st(new Stage(names[map], blurbs[map], first, segs, (map == 0 ? 3.1f : map == 3 ? 3.3f : dry ? 3.9f : 3.4f) + 0.2f * (float)(open - 1), elev, std::move(feats), hills[map], trees[map], nullptr, std::move(parts), dry ? Land::Desert : high ? Land::Alpine : Land::Forest, high ? top * 0.62 : 1e9, high ? top * 0.95 : 1e9, map, seed));
        st->Wet = wet && map != 2; Tsd::Lay(*st, seed, pace); return st;
    }
}
/// True when no two bends of the road come within 32 m of each other.
bool Stage::Clear(const std::vector<Seg>& segs)
{
    std::vector<std::pair<double, double>> p; double x = 0, z = 0, h = 0;
    for (auto& g : segs) for (int i = 0; i < g.Len; i++) { if (i % 4 == 0) p.push_back({ x, z }); h += g.Ang * HalfTurn / 180 / g.Len; x += std::sin(h); z -= std::cos(h); }
    for (size_t a = 0; a < p.size(); a++) for (size_t b = a + 20; b < p.size() && p[a].second - p[b].second < 32; b++) { double dx = p[a].first - p[b].first, dz = p[a].second - p[b].second; if (dx * dx + dz * dz < 1024) return false; }
    return true;
}

std::unique_ptr<Stage> Stage::Make(int id, int seed, int pace, bool wet)
{
    if (id != Lab) return Generate(id, seed, pace, wet);
    std::vector<Feat> lab{ { FK::Smooth, 0, 1000, 0 } }; double p = GridS + 57;
    auto Add = [&](FK k, double len, double amp, double lam, int side, const char* n) { lab.push_back({ k, p, p + len, amp, lam, side, n }); p += len + 35; };
    Add(FK::Joints, 60, 0.016, 6, 0, "ROAD JOINTS"); Add(FK::Washboard, 50, 0.010, 0.5, 0, "FINE WASHBOARD  0.5 m"); Add(FK::Washboard, 50, 0.020, 1.2, 0, "COARSE WASHBOARD  1.2 m");
    Add(FK::Ridge, 50, 0.040, 5, -1, "LEFT WHEELS ONLY"); Add(FK::Ridge, 50, 0.040, 5, 1, "RIGHT WHEELS ONLY"); Add(FK::Cobbles, 60, 0.022, 0.32, 0, "COBBLES");
    Add(FK::Potholes, 60, 0.060, 1.8, 0, "POTHOLES"); Add(FK::Stones, 60, 0.040, 0.9, 0, "STONES"); Add(FK::LooseGravel, 80, 0, 1, 0, "LOOSE GRAVEL - BRAKE OR SPIN HERE"); Add(FK::Jump, 45, 1.7, 9, 0, "JUMP AND LANDING");
    double skid = p + 20; lab[0] = { FK::Smooth, 0, skid + 260, 0 }; lab.push_back({ FK::Smooth, skid, skid + 200, 0, 1, 0, "SKIDPAD - SLIDES AND DONUTS" });
    std::unique_ptr<Stage> st(new Stage(names[Lab], blurbs[Lab], Surf::Tarmac, { { skid + 260, 0 } }, 4.5f, [](double) { return 0.0; }, lab, 14, 0.22,
        [skid](double s) { return (float)(4.5 + 14 * SmoothStep(skid - 15, skid + 20, s) * (1 - SmoothStep(skid + 190, skid + 215, s))); }, {})); st->Wet = wet; return st;
}

// ---- average speeds and scoring

const Pace Tsd::Paces[Levels] = { { "Relaxed", 1.5, 1.42, 1.5 }, { "Beginner", 1.52, 1.43, 2.0 }, { "Intermediate", 1.55, 1.44, 2.7 }, { "Advanced", 1.56, 1.45, 3.1 } };

Tsd::Tsd(const Stage& s) : st(s), ideal(s.N)
{ double t = 0; for (int i = 1; i < s.N; i++) { if (i > s.StartS) t += std::min(1.0, i - s.StartS) / (s.CastAt(i - 0.5) / 3.6); ideal[i] = t; } }
double Tsd::Ideal(double s) const { s = Clampd(s, 0, st.N - 1.001); int i = (int)s; return ideal[i] + (ideal[i + 1] - ideal[i]) * (s - i); }
/// How hard the auto-driver has to drive to keep to a pace. It has no feel for a slide, so it goes no harder than this even if that makes it a little late.
float Tsd::Skill(int pace) { return 0.82f * (float)std::min(1.46, Paces[pace].Push); }
double Tsd::Score(double late) { double a = std::abs(late); return a < Zero ? 0 : std::min(Most, std::nearbyint(a * 10) / 10); }
bool Tsd::Step(double s, double time, Pass& p)
{
    if (Done()) return false; Time = time; Late = s <= st.StartS ? 0 : time - offset - Ideal(s); if (s < st.Controls[next]) return false;
    p = { st.Controls[next++], Late, Score(Late) }; Passed.push_back(p); return true;
}
double Tsd::Cap(double s) const { return st.CastAt(s) / 3.6 * Clampd(1 + 0.07 * Late, 0.6, 1.7); }
void Tsd::Jump(double s, double time) { Practice = true; offset = time - Ideal(s); while (next < (int)st.Controls.size() - 1 && st.Controls[next] <= s) next++; Late = 0; }

/// Picks the average speeds and the control places for a generated road: brisk, but with room to make up time.
void Tsd::Lay(Stage& st, int seed, int pace)
{
    const Pace& pc = Paces[pace]; double top = 37 * std::min(1.25, std::pow(pc.Open, 0.18)); st.Seed = seed; st.Pace = pace;
    auto& notes = st.Notes; notes.erase(std::remove_if(notes.begin(), notes.end(), [](const Note& x) { return x.Text.rfind("AVERAGE ", 0) == 0; }), notes.end());
    NetRandom r(seed ^ 0x5D3); auto R = [&r](double a, double b) { return a + (b - a) * r.NextDouble(); }; int n = st.N; std::vector<double> easy(n), hard(n);
    auto Profile = [&](std::vector<double>& v, double q)
    {
        for (int i = 0; i < n; i++) { double mu = st.GripAt(i); v[i] = std::min(top * std::min(q, 1.1), q * std::sqrt(mu * 0.62 * 9.81 * 0.67 / std::max((double)std::abs(st.K[i]), 1e-4))); }
        for (int i = 1; i < n; i++) v[i] = std::min(v[i], std::sqrt(v[i - 1] * v[i - 1] + 2 * 2.6 * q));
        for (int i = n - 2; i >= 0; i--) v[i] = std::min(v[i], std::sqrt(v[i + 1] * v[i + 1] + 2 * 3.2 * q));
    };
    Profile(easy, 1); Profile(hard, pc.Push);
    std::vector<Cast> casts; double at = st.StartS; int was = 0;
    while (at < st.FinishS)
    {
        double end = at + R(1000, 2300); if (st.FinishS - end < 900) end = st.FinishS;
        double t = 0; for (int i = (int)at; i < (int)end; i++) t += 1 / easy[i];
        bool snow = st.LowRoad((int)at) == Surf::Snow || st.LowRoad((int)std::min(end, n - 1.0)) == Surf::Snow;
        int k = (int)std::nearbyint((end - at) / t * 3.6 * R(0.74, 0.86) * pc.Times * (snow ? 0.915 - 0.015 * pace : 1) / 5) * 5; k = Clampi(k, 35, pace == 3 ? 150 : 145);
        // Twisty parts of a stretch put anyone behind for a while. Keep the speed low enough that a tidy driver is never more than about three seconds down.
        auto Lag = [&](double kmh) { double lag = 0, most = 0; for (int i = (int)at; i < (int)end; i++) { lag = std::max(0.0, lag + 1 / (hard[i] * (st.LowRoad(i) == Surf::Snow ? 0.86 : st.Wet && st.LowRoad(i) == Surf::Tarmac ? 0.93 - 0.02 * pace : 0.93)) - 3.6 / kmh); most = std::max(most, lag); } return most; };
        while (k > 35 && (Lag(k) > (snow ? 2.2 : 3.2) || k == was)) k -= 5;
        if (k == was) k += 5; casts.push_back({ at, k }); was = k; at = end;
    }
    st.Casts = casts; for (size_t i = 1; i < casts.size(); i++) notes.push_back({ casts[i].S, "AVERAGE " + std::to_string(casts[i].Kmh) });
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.S < b.S; });
    // Controls are never in the first stretch, never just after a speed change, and never close together. The finish is always the last one.
    std::vector<double> cs; at = st.StartS + R(700, 1100);
    while (at < st.FinishS - 650) { for (auto& c : casts) if (at > c.S - 20 && at < c.S + 300) at = c.S + 300 + R(0, 60); if (at < st.FinishS - 500) cs.push_back(at); at += R(800, 1700); }
    cs.push_back(st.FinishS); st.Controls = cs;
}
}
#include "Sites.inl"
