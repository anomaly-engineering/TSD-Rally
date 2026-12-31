// Small maths used by the whole core. No Unreal types here, so the core also builds and tests on its own.
// Axes match the original game: X right, Y up, forward is -Z. Metres, seconds, kilograms.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// Nothing to export: all of it is built into the game's own module.
#define RALLYCORE_API

namespace rally
{
constexpr double Tau = 6.283185307179586, HalfTurn = 3.141592653589793;

inline double Clampd(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
inline float Clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline int Clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
inline int Signd(double v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }
inline double SmoothStep(double a, double b, double x) { x = Clampd((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }

struct Vec3
{
    float X = 0, Y = 0, Z = 0;
    Vec3() = default;
    Vec3(float x, float y, float z) : X(x), Y(y), Z(z) {}
    Vec3 operator+(const Vec3& o) const { return { X + o.X, Y + o.Y, Z + o.Z }; }
    Vec3 operator-(const Vec3& o) const { return { X - o.X, Y - o.Y, Z - o.Z }; }
    Vec3 operator*(const Vec3& o) const { return { X * o.X, Y * o.Y, Z * o.Z }; }
    Vec3 operator/(const Vec3& o) const { return { X / o.X, Y / o.Y, Z / o.Z }; }
    Vec3 operator*(float s) const { return { X * s, Y * s, Z * s }; }
    Vec3 operator/(float s) const { return { X / s, Y / s, Z / s }; }
    Vec3 operator-() const { return { -X, -Y, -Z }; }
    Vec3& operator+=(const Vec3& o) { X += o.X; Y += o.Y; Z += o.Z; return *this; }
    Vec3& operator-=(const Vec3& o) { X -= o.X; Y -= o.Y; Z -= o.Z; return *this; }
    Vec3& operator*=(float s) { X *= s; Y *= s; Z *= s; return *this; }
    float Length() const { return std::sqrt(X * X + Y * Y + Z * Z); }
};
inline float Dot(const Vec3& a, const Vec3& b) { return a.X * b.X + a.Y * b.Y + a.Z * b.Z; }
inline Vec3 Cross(const Vec3& a, const Vec3& b) { return { a.Y * b.Z - a.Z * b.Y, a.Z * b.X - a.X * b.Z, a.X * b.Y - a.Y * b.X }; }
inline Vec3 Normalize(const Vec3& a) { return a / a.Length(); }

struct Quat
{
    float X = 0, Y = 0, Z = 0, W = 1;
    Quat() = default;
    Quat(float x, float y, float z, float w) : X(x), Y(y), Z(z), W(w) {}
    static Quat AxisAngle(const Vec3& a, float ang) { float s = std::sin(ang * 0.5f), c = std::cos(ang * 0.5f); return { a.X * s, a.Y * s, a.Z * s, c }; }
    /// a * b turns by b first, then a.
    Quat operator*(const Quat& b) const
    { return { X * b.W + b.X * W + Y * b.Z - Z * b.Y, Y * b.W + b.Y * W + Z * b.X - X * b.Z, Z * b.W + b.Z * W + X * b.Y - Y * b.X, W * b.W - X * b.X - Y * b.Y - Z * b.Z }; }
    Quat Conj() const { return { -X, -Y, -Z, W }; }
    Quat Unit() const { float l = 1 / std::sqrt(X * X + Y * Y + Z * Z + W * W); return { X * l, Y * l, Z * l, W * l }; }
    Vec3 Turn(const Vec3& v) const { Vec3 u(X, Y, Z), t = Cross(u, v) * 2.0f; return v + t * W + Cross(u, t); }
};

/// The seeded random generator of .NET, reproduced so that a seed gives the same road as in the original game.
class NetRandom
{
    int a[56] = {}, in = 0, ip = 21;
    static constexpr int Big = 2147483647;
    int Sample()
    {
        if (++in >= 56) in = 1;
        if (++ip >= 56) ip = 1;
        int64_t v = (int64_t)a[in] - a[ip]; int r = (int)(uint32_t)(uint64_t)v;
        if (r == Big) r--;
        if (r < 0) r = (int)((uint32_t)r + (uint32_t)Big);
        return a[in] = r;
    }
public:
    explicit NetRandom(int seed)
    {
        auto sub = [](int x, int y) { return (int)((uint32_t)x - (uint32_t)y); };
        auto add = [](int x, int y) { return (int)((uint32_t)x + (uint32_t)y); };
        int s = seed == INT32_MIN ? Big : seed < 0 ? -seed : seed, mj = sub(161803398, s), mk = 1, ii = 0; a[55] = mj;
        for (int i = 1; i < 55; i++) { if ((ii += 21) >= 55) ii -= 55; a[ii] = mk; mk = sub(mj, mk); if (mk < 0) mk = add(mk, Big); mj = a[ii]; }
        for (int k = 1; k < 5; k++) for (int i = 1; i < 56; i++) { int n = i + 30; if (n >= 55) n -= 55; a[i] = sub(a[i], a[1 + n]); if (a[i] < 0) a[i] = add(a[i], Big); }
    }
    double NextDouble() { return Sample() * (1.0 / Big); }
    int Next() { return Sample(); }
    int Next(int max) { return (int)(NextDouble() * max); }
    int Next(int min, int max) { return (int)(NextDouble() * ((double)max - min)) + min; }
    template <class T> void Shuffle(std::vector<T>& v) { int n = (int)v.size(); for (int i = 0; i < n - 1; i++) { int j = Next(i, n); if (j != i) std::swap(v[i], v[j]); } }
};
}
