// What each tuning setting does to the car: height at rest, time to 100 km/h, braking distance, and a steady bend.
// tune <map> <car> <axles>
#include "../../Source/TSDRally/Rally/Public/Car.h"
#include <cstdio>
#include <cstdlib>
using namespace rally;

static void Measure(const Stage& st, int kind, Axles ax, const Tune& t, const char* name, int step)
{
    Car car(st, kind, ax, t); float steer = 0; auto run = [&](Controls c) { car.Step(0.001f, c); car.Hits.clear(); };
    Controls hold; hold.Brake = 1; for (int i = 0; i < 3000; i++) run(hold); Contact ct; const double high = car.Py - st.Height(car.Px, car.Pz, ct);
    double to100 = 0; for (; car.SpeedMs < 27.78f && to100 < 40; to100 += 0.001) { Controls c = AutoDriver::Drive(car, 1, steer, 0.001f); c.Throttle = 1; c.Brake = 0; run(c); }
    const double s0 = car.S; for (int i = 0; car.SpeedMs > 1 && i < 20000; i++) { Controls c = AutoDriver::Drive(car, 1, steer, 0.001f); c.Throttle = 0; c.Brake = 1; run(c); } const double stop = car.S - s0;
    car.Reset(st.N / 3.0); car.V = car.Fwd * 20; for (auto& w : car.Wh) w.W = 20 / car.Spec.Radius; double yaw = 0, slip = 0, lat = 0, roll = 0; int n = 0;
    for (int i = 0; i < 1300; i++) { Controls c; c.Steer = 0.18f; c.Throttle = 0.25f; run(c); if (i >= 600) { yaw += -Dot(car.Wv, car.Up); slip += std::atan2(Dot(car.V, car.Right), Dot(car.V, car.Fwd)); lat += car.GLat; roll += std::asin(car.Right.Y); n++; } }
    std::printf("%-9s %2d  height %.1f cm  0-100 %5.2f s  stop %5.1f m  turn %5.1f deg/s  slide %5.1f deg  side %.3f g  lean %5.2f deg\n", name, step, high * 100, to100, stop, yaw / n * 57.3, slip / n * 57.3, lat / n, roll / n * 57.3);
}
int main(int argc, char** argv)
{
    auto arg = [&](int i, int d) { return argc > i ? std::atoi(argv[i]) : d; }; auto st = Stage::Make(arg(1, 1), 101, 1, false); const int kind = arg(2, 0); const Axles ax = (Axles)arg(3, 0);
    static const char* const names[] = { "height", "spring F", "spring R", "damping", "bar F", "bar R", "camber F", "camber R", "toe F", "toe R", "brakes", "final", "tyres", "pressure" };
    Measure(*st, kind, ax, {}, "standard", 0);
    for (int i = 0; i < Tune::Count; i++) for (int v : { -5, 1, 2, 3, 5 }) if (i == Tune::Tyres ? v > 0 && v < 4 : v == -5 || v == 5) { Tune t; t.V[i] = v; Measure(*st, kind, ax, t, names[i], v); }
    for (int a = -7; a < 8; a++) { Tune t, u; for (int i = 0; i < Tune::Count; i++) t.V[i] = i == Tune::Tyres ? (a + 7) % 4 : Clampi(a + i % 3, -5, 5); u.Unpack(t.Pack(0), t.Pack(1)); for (int i = 0; i < Tune::Count; i++) if (t.V[i] != u.V[i]) std::printf("PACKING WRONG\n"); }
}
