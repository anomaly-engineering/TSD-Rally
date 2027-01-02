// What grows and lies beside the road and can be hit: trunks, young trees, bushes and rocks. The picture fills the list, so what is seen is what is hit.
#pragma once
#include "Num.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <vector>

namespace rally
{
/// Trunk: a grown tree, it never gives. Young: bends, then goes down. Bush: the same but soft. Pulp: a cactus. Rock: solid when heavy, otherwise knocked away.
/// Wall: what people built, it never gives. Post: a sign or a fence, it breaks and falls over. Crate: knocked away like a stone.
enum class PropKind : uint8_t { Trunk, Young, Bush, Pulp, Rock, Wall, Post, Crate };
enum class Stuff : uint8_t { Wood, Metal, Straw, Leaves, Stone };
struct Snag
{
    float X = 0, Y = 0, Z = 0, R = 0.2f, Top = 6;    // foot, radius, height above the foot; metres
    float Tough = 0, Mass = 0;                       // work it takes to bend it over [J]; kg of something that can be knocked away. Both 0: it stays where it is.
    PropKind Kind = PropKind::Trunk; bool White = false;
    float Hx = 0, Hz = 0, C = 1, S = 0, Give = 1; Stuff Of = Stuff::Stone;      // Hx > 0: a box, half sizes, its own x axis along (C, S) in X and Z. Give: how hard a wall is on the car.
    // what has happened to it so far
    float Bend = 0, Dx = 0, Dz = 0, V = 0; bool Down = false, Moved = false;
    /// How far a place is from its edge, less than 0 inside, and which way out.
    double Gap(double x, double z, float& nx, float& nz) const
    {
        const double dx = x - X, dz = z - Z; if (Hx <= 0) { const double d = std::max(1e-4, std::hypot(dx, dz)); nx = (float)(dx / d); nz = (float)(dz / d); return d - R; }
        const double u = dx * C + dz * S, v = dz * C - dx * S, a = std::abs(u) - Hx, b = std::abs(v) - Hz; double p, q, d;
        if (a > 0 || b > 0) { p = std::max(a, 0.0); q = std::max(b, 0.0); d = std::max(1e-4, std::hypot(p, q)); p /= d; q /= d; } else { p = a > b; q = !(a > b); d = std::max(a, b); }
        if (u < 0) p = -p; if (v < 0) q = -q; nx = (float)(p * C - q * S); nz = (float)(p * S + q * C); return d;
    }
    bool Solid() const { return Tough <= 0 && Mass <= 0; }
};
/// Something was just hit: for splinters, leaves and sounds.
struct Strike { int Prop; float X, Y, Z, Dx, Dz, V; bool Broke; };

class Scatter
{
public:
    std::vector<Snag> All;
    std::vector<int> Touched;                        // everything that no longer stands as it was planted
    std::vector<Strike> Strikes;                     // emptied by whoever shows them
    int Serial = 0;                                  // counts up when everything stands again

    int Add(const Snag& p) 
    {
        const int id = (int)All.size(); All.push_back(p); if (p.Hx <= 0) { hash[Key(p.X, p.Z)].push_back(id); return id; }
        const double c = std::abs(p.C), s = std::abs(p.S), ex = c * p.Hx + s * p.Hz, ez = s * p.Hx + c * p.Hz;
        for (int j = (int)std::floor((p.Z - ez) / 8); j <= (int)std::floor((p.Z + ez) / 8); j++) for (int i = (int)std::floor((p.X - ex) / 8); i <= (int)std::floor((p.X + ex) / 8); i++) hash[Key(i * 8 + 4, j * 8 + 4)].push_back(id);
        return id;
    }
    /// Everything within reach of a car at this place. Looked up again only after a metre or so.
    const std::vector<int>& Near(double x, double z)
    {
        if (std::abs(x - atX) + std::abs(z - atZ) < 1) return close; atX = x; atZ = z; close.clear();
        for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++)
        { auto it = hash.find(Key(x + a * 8, z + b * 8)); if (it == hash.end()) continue; for (int i : it->second) { float nx, nz; if (All[i].Gap(x, z, nx, nz) < 4 && (All[i].Hx <= 0 || std::find(close.begin(), close.end(), i) == close.end())) close.push_back(i); } }
        return close;
    }
    void Move(int i) { if (!All[i].Moved) { All[i].Moved = true; Touched.push_back(i); } }
    void Tell(const Strike& s) { if (Strikes.size() < 48) Strikes.push_back(s); }
    void Restore() { for (int i : Touched) { Snag& p = All[i]; p.Bend = p.Dx = p.Dz = p.V = 0; p.Down = p.Moved = false; } Touched.clear(); Strikes.clear(); Serial++; }

private:
    std::unordered_map<int64_t, std::vector<int>> hash; std::vector<int> close; double atX = 1e18, atZ = 1e18;
    static int64_t Key(double x, double z) { return (int64_t)(((uint64_t)(int64_t)std::floor(x / 8) << 32) ^ (uint32_t)(int)std::floor(z / 8)); }
};
}
