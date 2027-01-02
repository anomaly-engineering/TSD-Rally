#include "../Public/Car.h"

namespace rally
{
static std::vector<CarSpec> MakeCars()
{
    CarSpec a; a.Name = "Coupe"; a.Blurb = "Light turbo four, six gears, lots of grip.";
    // From the 2015 Macan S: its wheelbase, height, 3.0 twin-turbo V6 and seven gears. Rally tuning: stripped, more boost, short gearing, long travel, drive biased to the rear.
    CarSpec m; m.Name = "Compact SUV"; m.Blurb = "3.0 twin-turbo V6, seven gears, taller and heavier."; m.V6 = true;
    m.Radius = 0.365f; m.Ms = 1500; m.Mu = 40; m.HubY0 = -0.300f; m.WheelX = 0.825f; m.WheelF = -1.265f; m.WheelR = 1.54f; m.Travel = 0.28f; m.RideY = 0.60f; m.StaticF = 0.1000f; m.StaticR = 0.0980f;
    m.WheelI = 1.9f; m.EngI = 0.21f; m.IdleRpm = 900; m.MaxRpm = 6800; m.UpRpm = 6400; m.UpMin = 4600; m.DownRpm = 4200; m.SpoolAt = 1200; m.SpoolOver = 1300; m.SpoolRate = 5.5f; m.Clutch = 1000; m.EngBrake = 1.35f; m.FrontShare = 0.34f; m.Final = 5.2f;
    m.SpringF = 40400; m.SpringR = 33900; m.BarF = 12500; m.BarR = 10500; m.Damp = 1.22f; m.BrakeF = 3000; m.BrakeR = 1800; m.HandB = 3700; m.Drag = 0.55f; m.Down = 0.15f; m.Rack = 420;
    m.Inertia = { 2600, 3000, 850 }; m.BodyScale = { 1.07f, 1.20f, 1.10f }; m.BodyY = -0.014f; m.BodyR = 0.92f; m.BodyStep = 1.27f;
    m.Ratios = { 3.0f, 2.05f, 1.52f, 1.20f, 1.0f, 0.85f, 0.73f };
    m.Torque = { { 0, 90 }, { 1000, 220 }, { 2000, 470 }, { 3000, 600 }, { 4000, 610 }, { 5000, 590 }, { 6000, 520 }, { 6700, 450 }, { 7200, 340 }, { 8000, 100 } };
    CarSpec h; h.Name = "Hatchback"; h.Blurb = "1.6 turbo, six gears, small and light."; h.I4 = true;
    h.Radius = 0.315f; h.Ms = 1040; h.Mu = 28; h.HubY0 = -0.248f; h.WheelX = 0.755f; h.WheelF = -1.127f; h.WheelR = 1.372f; h.RideY = 0.506f; h.StaticF = 0.0881f; h.StaticR = 0.0878f;
    h.WheelI = 0.98f; h.EngI = 0.14f; h.IdleRpm = 1000; h.MaxRpm = 7500; h.UpRpm = 6900; h.UpMin = 5000; h.DownRpm = 4900; h.SpoolAt = 1700; h.SpoolOver = 1900; h.SpoolRate = 5; h.Clutch = 680; h.EngBrake = 0.9f; h.FrontShare = 0.50f; h.Final = 5.1f;
    h.SpringF = 31800; h.SpringR = 26200; h.BarF = 7800; h.BarR = 6200; h.Damp = 0.88f; h.BrakeF = 1850; h.BrakeR = 1050; h.HandB = 2300; h.Drag = 0.42f; h.Down = 0.32f; h.Rack = 290;
    h.Inertia = { 1450, 1700, 490 }; h.BodyScale = { 0.98f, 1.0f, 0.95f }; h.BodyR = 0.83f; h.BodyStep = 1.08f;
    h.Torque = { { 0, 75 }, { 1000, 135 }, { 2000, 225 }, { 3000, 345 }, { 4000, 390 }, { 5000, 385 }, { 6000, 360 }, { 7000, 315 }, { 7500, 270 }, { 8300, 90 } };
    // A desert-style pickup: long, heavy and tall, with a big lazy V6 and soft springs.
    CarSpec t; t.Name = "Truck"; t.Blurb = "Long and heavy, soaks up bumps. Big V6, six gears."; t.V6 = true;
    t.Radius = 0.385f; t.Ms = 1650; t.Mu = 46; t.HubY0 = -0.340f; t.WheelX = 0.860f; t.WheelF = -1.42f; t.WheelR = 1.73f; t.Travel = 0.33f; t.RideY = 0.655f; t.StaticF = 0.1058f; t.StaticR = 0.1000f;
    t.WheelI = 2.5f; t.EngI = 0.25f; t.IdleRpm = 800; t.MaxRpm = 6400; t.UpRpm = 6000; t.UpMin = 4300; t.DownRpm = 3900; t.SpoolAt = 1100; t.SpoolOver = 1300; t.SpoolRate = 5; t.Clutch = 1150; t.EngBrake = 1.45f; t.FrontShare = 0.38f; t.Final = 5.3f;
    t.SpringF = 42000; t.SpringR = 36500; t.BarF = 14500; t.BarR = 11500; t.Damp = 1.30f; t.BrakeF = 3450; t.BrakeR = 2050; t.HandB = 4200; t.Drag = 0.68f; t.Down = 0.10f; t.Rack = 460;
    t.Inertia = { 3500, 4000, 1050 }; t.BodyScale = { 1.12f, 1.25f, 1.235f }; t.BodyY = -0.042f; t.BodyR = 0.98f; t.BodyStep = 1.42f;
    t.Ratios = { 3.0f, 2.05f, 1.50f, 1.17f, 0.95f, 0.79f };
    t.Torque = { { 0, 100 }, { 1000, 270 }, { 2000, 560 }, { 3000, 680 }, { 4000, 680 }, { 5000, 630 }, { 6000, 530 }, { 6400, 460 }, { 7000, 300 }, { 7600, 100 } };
    // An open buggy: hardly any weight, engine behind the seats, long travel.
    CarSpec b; b.Name = "Buggy"; b.Blurb = "Open, feather-light, engine in the back. Slides easily.";
    b.Radius = 0.360f; b.Ms = 820; b.Mu = 30; b.HubY0 = -0.300f; b.WheelX = 0.800f; b.WheelF = -1.35f; b.WheelR = 1.15f; b.Travel = 0.36f; b.RideY = 0.595f; b.StaticF = 0.0949f; b.StaticR = 0.0965f;
    b.WheelI = 1.4f; b.EngI = 0.13f; b.IdleRpm = 1100; b.MaxRpm = 7600; b.UpRpm = 7000; b.UpMin = 5000; b.DownRpm = 4900; b.SpoolAt = 1700; b.SpoolOver = 1800; b.SpoolRate = 5; b.Clutch = 600; b.EngBrake = 0.8f; b.FrontShare = 0.44f; b.Final = 5.4f;
    b.SpringF = 19500; b.SpringR = 22500; b.BarF = 5200; b.BarR = 3600; b.Damp = 0.72f; b.BrakeF = 1450; b.BrakeR = 1150; b.HandB = 2100; b.Drag = 0.60f; b.Down = 0.20f; b.Rack = 270;
    b.Inertia = { 1050, 1250, 390 }; b.BodyScale = { 0.96f, 1.05f, 0.92f }; b.BodyR = 0.80f; b.BodyStep = 1.02f;
    b.Torque = { { 0, 70 }, { 1000, 125 }, { 2000, 205 }, { 3000, 300 }, { 4000, 335 }, { 5000, 330 }, { 6000, 310 }, { 7000, 270 }, { 7600, 230 }, { 8400, 80 } };
    return { a, m, h, t, b };
}
const std::vector<CarSpec>& CarSpec::All() { static const std::vector<CarSpec> cars = MakeCars(); return cars; }

CarSpec CarSpec::With(const Tune& t) const
{
    CarSpec c = *this; if (t.Plain()) return c; auto v = [&t](int i) { return (float)t.V[i]; };
    const float up = 0.01f * v(Tune::Height); c.HubY0 -= up; c.RideY += up;
    c.SpringF *= 1 + 0.08f * v(Tune::SpringF); c.SpringR *= 1 + 0.08f * v(Tune::SpringR); c.PreF = (SpringF - c.SpringF) * StaticF; c.PreR = (SpringR - c.SpringR) * StaticR;
    c.Damp *= 1 + 0.08f * v(Tune::Damp); c.BarF *= 1 + 0.15f * v(Tune::BarF); c.BarR *= 1 + 0.15f * v(Tune::BarR);
    c.CamF = 0.3f * v(Tune::CamberF); c.CamR = 0.3f * v(Tune::CamberR); c.ToeF = 0.0017453f * v(Tune::ToeF); c.ToeR = 0.0017453f * v(Tune::ToeR);
    const float all = BrakeF + BrakeR, front = BrakeF / all + 0.015f * v(Tune::Brakes); c.BrakeF = all * front; c.BrakeR = all * (1 - front); c.Final *= 1 + 0.03f * v(Tune::Final);
    //                                 gravel tarmac grass  snow   ice    sand
    static const float kinds[4][6] = { { 1, 1, 1, 1, 1, 1 }, { 1.05f, 0.95f, 1.03f, 0.98f, 0.97f, 1.05f }, { 0.88f, 1.07f, 0.85f, 0.80f, 0.90f, 0.86f }, { 0.96f, 0.90f, 0.98f, 1.08f, 1.15f, 0.94f } };
    // Soft tyres spread out on loose ground but roll worse and answer later. On tarmac either way costs a little.
    const float p = v(Tune::Pressure); for (int i = 0; i < 6; i++) c.Grip[i] = kinds[t.V[Tune::Tyres]][i] * (i == (int)Surf::Tarmac ? 1 - 0.004f * std::abs(p) : 1 - 0.006f * p);
    c.Slack = 1 - 0.05f * p; c.RollK = 1 - 0.05f * p; c.Firm = 1 + 0.05f * p; return c;
}

Car::Car(const Stage& st, int kind, Axles drive, const Tune& tune) : Spec(CarSpec::All()[kind].With(tune)), St(st), Driven(drive)
{
    for (int i = 0; i < 4; i++) { Wh[i].Front = i < 2; Wh[i].X = (i & 1) == 0 ? -Spec.WheelX : Spec.WheelX; Wh[i].Z = i < 2 ? Spec.WheelF : Spec.WheelR; }
    Reset(Stage::GridS);
}
float Car::Power() const { return Driven == Axles::All ? (Wh[0].W + Wh[1].W + Wh[2].W + Wh[3].W) / 4 : Driven == Axles::Front ? (Wh[0].W + Wh[1].W) / 2 : (Wh[2].W + Wh[3].W) / 2; }

void Car::Reset(double s)
{
    s = Clampd(s, 2, St.N - 5); int n = (int)s; Px = St.X[n]; Pz = St.Z[n]; Contact ct;
    Py = St.Height(Px, Pz, ct) + Spec.RideY; Q = Quat::AxisAngle({ 0, 1, 0 }, -St.H[n]);
    double g = (St.Y[std::min(n + 2, St.N - 1)] - St.Y[std::max(n - 2, 0)]) / 4; Q = (Q * Quat::AxisAngle({ 1, 0, 0 }, (float)std::atan(g))).Unit();
    V = Wv = Acc = Alpha = {}; EngW = 125; Boost = 0; Gear = 1; pendingGear = 1; shiftT = 0; S = s; D = 0; Impact = 0; AirTime = 0;
    for (auto& w : Wh) { w.C = Spec.StaticF; w.Cv = w.W = w.Sx = w.Sy = w.PrevPen = 0; }
    Axes();
}
void Car::Axes() { Right = Q.Turn({ 1, 0, 0 }); Up = Q.Turn({ 0, 1, 0 }); Fwd = Q.Turn({ 0, 0, -1 }); }

void Car::RequestGear(int g) { g = Clampi(g, -1, (int)Spec.Ratios.size()); if (g == Gear || (shiftT > 0 && g == pendingGear)) return; pendingGear = g; shiftT = 0.075f; }
void Car::Lever(int g)
{
    if (g == leverSeen) return;
    if (!AutoBox) RequestGear(g); else if (g == -1) { if (std::abs(SpeedMs) > 2) return; RequestGear(-1); } else if (Gear < 0) RequestGear(1);
    leverSeen = g;
}
void Car::SetAuto(bool on) { if (on == AutoBox) return; AutoBox = on; leverSeen = -99; if (on && Gear < 0) RequestGear(1); }

float Car::EngineTorque(float rpm) const
{
    auto& t = Spec.Torque; for (size_t i = 1; i < t.size(); i++) if (rpm < t[i].Rpm) return t[i - 1].Nm + (t[i].Nm - t[i - 1].Nm) * (rpm - t[i - 1].Rpm) / (t[i].Rpm - t[i - 1].Rpm);
    return 0;
}
/// Pumping and friction with the throttle shut, on top of the light drag it always has. Grows with revs, gone at idle.
/// Stronger for a driver who picks the gears: the automatic keeps the revs up by itself, a person often lifts in a higher gear.
float Car::EngBrake() const { return Spec.EngBrake * (AutoBox ? 22 + 0.095f * EngW : 46 + 0.105f * EngW) * Clampf((Rpm() - Spec.IdleRpm - 150) / (AutoBox ? 900 : 500), 0, 1); }
float Car::Ratio(int g) const { return g == 0 ? 0 : g < 0 ? -Spec.Reverse * Spec.Final : Spec.Ratios[g - 1] * Spec.Final; }

void Car::Step(float dt, const Controls& c)
{
    const float Ms = Spec.Ms, Mu = Spec.Mu, Mt = Spec.Mt(), Travel = Spec.Travel; const Vec3 Inertia = Spec.Inertia;
    In = c; Axes(); SteerPos = c.Steer; Impact *= std::exp(-dt * 12); Rustle *= std::exp(-dt * 9);
    Vec3 F, T, Fs; float rack = 0; bool anyGround = false; Contact skip;       // F: in-plane forces, Fs: suspension forces

    for (int i = 0; i < 4; i++)
    {
        const Damage::Corner& bent = Harm.Corners[i]; const bool hurt = Harm.Drives(); const float flat = hurt ? bent.Flat : 0, Radius = Spec.Radius - 0.045f * flat;
        Wheel& w = Wh[i]; w.Steer = (w.Front ? LockAt(Clampf(c.Steer, -1, 1)) : 0) + (hurt ? bent.Toe : 0) + (w.X < 0 ? 1 : -1) * (w.Front ? Spec.ToeF : Spec.ToeR);
        Vec3 rh = Right * w.X + Up * (Spec.HubY0 + w.C) - Fwd * w.Z;
        double hx = Px + rh.X, hz = Pz + rh.Z, hy = Py + rh.Y, g0 = St.Height(hx, hz, w.Ct); const double e = 0.12;
        const double h1 = St.Height(hx + e, hz, skip), h2 = St.Height(hx - e, hz, skip), h3 = St.Height(hx, hz + e, skip), h4 = St.Height(hx, hz - e, skip), gx = (h1 - h2) / (2 * e), gz = (h3 - h4) / (2 * e);
        g0 += 0.5 * ((h1 + h2 + h3 + h4) / 4 - g0);              // a tyre rests on a patch and not on a point, so it rolls over small stones instead of hopping
        Vec3 n = Normalize(Vec3((float)-gx, 1, (float)-gz)); float pen = (float)(g0 + Radius - hy) * n.Y; w.Ground = pen > 0;
        float penV = Clampf((pen - w.PrevPen) / dt, -4, 4); w.PrevPen = pen;
        w.Fz = pen > 0 ? Clampf(190000 * Spec.Firm * pen + (pen > 0.055f ? 500000 * (pen - 0.055f) : 0) + 420 * penV, 0, 45000) : 0;
        if (pen > 0.16f) Py += pen - 0.16;
        anyGround |= w.Ground;

        // suspension (independent of the tyre)
        float other = Wh[i ^ 1].C, k = w.Front ? Spec.SpringF : Spec.SpringR, pre = w.Front ? Spec.PreF : Spec.PreR, hold = pre < 0 ? std::max(k * w.C + pre, std::min(0.0f, k * w.C)) : k * w.C + pre, f = hold + (w.Front ? Spec.BarF : Spec.BarR) * (w.C - other);
        f += Spec.Damp * (hurt ? 1 - 0.8f * bent.Tired : 1) * (w.Cv > 0 ? (w.Cv < 0.35f ? 4000 * w.Cv : 1400 + 1700 * (w.Cv - 0.35f)) : 4300 * w.Cv);
        if (w.C > Travel - 0.04f) { float q = w.C - Travel + 0.04f; f += 90000 * q + 2.2e6f * q * q + 1500 * w.Cv; }
        if (w.C < Travel - 0.03f) bottomed[i] = false; else if (!bottomed[i] && w.C > Travel - 0.01f) { bottomed[i] = true; Harm.Bottom(i, w.Cv); }
        if (w.C < 0) f += 140000 * w.C + 900 * w.Cv;
        Vec3 aPt = Acc + Cross(Alpha, rh) + Cross(Wv, Cross(Wv, rh)); float upY = std::max(Up.Y, 0.2f);
        w.Cv += dt * ((w.Fz * Dot(n, Up) - f) / Mu - G * upY - Clampf(Dot(aPt, Up), -150, 150));
        w.Cv = Clampf(w.Cv, -12, 12); w.C = Clampf(w.C + w.Cv * dt, -0.03f, Travel + 0.03f);
        Fs += Up * f; T += Cross(rh, Up * f);

        // tyre
        Vec3 rc = rh - Up * (Radius - Clampf(pen, 0, 0.05f)), vp = V + Cross(Wv, rc); float sn = std::sin(w.Steer), cs = std::cos(w.Steer);
        Vec3 fd = Fwd * cs + Right * sn; fd = Normalize(fd - n * Dot(fd, n)); Vec3 rd = Cross(fd, n);
        float vx = Dot(vp, fd), vy = Dot(vp, rd), av = std::abs(vx), vsx = w.W * Radius - vx, vsy = -vy; const float Lx = 0.17f * Spec.Slack, Ly = 0.26f * Spec.Slack;
        w.Sx = (w.Sx + dt * vsx / Lx) / (1 + dt * av / Lx); w.Sy = (w.Sy + dt * vsy / Ly) / (1 + dt * av / Ly);
        float nx = w.Sx / w.Ct.Px, ny = w.Sy / w.Ct.Py, rho = std::sqrt(nx * nx + ny * ny);
        if (rho > 6) { w.Sx *= 6 / rho; w.Sy *= 6 / rho; nx *= 6 / rho; ny *= 6 / rho; rho = 6; }
        w.Rho = w.Ground ? rho : 0;
        float curve = rho < 1 ? rho * (1.5f - 0.5f * rho * rho) : w.Ct.Slide + (1 - w.Ct.Slide) * std::exp(-(rho - 1) * 0.9f);
        float rear = w.Ct.Type == Surf::Gravel ? 0.98f : w.Ct.Type == Surf::Grass ? 1.03f : w.Ct.Type == Surf::Tarmac ? 1.06f : 1.01f;
        float mu = w.Ct.Mu * Spec.Grip[(int)w.Ct.Type] * (w.Front ? 1 : rear) * Clampf(1 - 0.06f * (w.Fz / 3500 - 1), 0.6f, 1.08f) * (1 - 0.42f * flat), lim = mu * w.Fz;
        float m = rho > 1e-5f ? lim * curve / rho : lim * 1.5f, slow = 1 / (1 + av * 0.6f);
        float fx = m * nx + 700 * slow * Clampf(vsx, -1, 1), fy = m * ny + 1400 * slow * Clampf(vsy, -1, 1);
        float mag = std::sqrt(fx * fx + fy * fy); if (mag > lim) { fx *= lim / mag; fy *= lim / mag; }
        if (const float cam = w.Front ? Spec.CamF : Spec.CamR; cam != 0)
        {
            // Leaning in helps the outer wheel once the body rolls, and costs braking and traction on the straight. Everything is measured against the standard setting.
            const float was = -1.5f + 40 * (w.C - other) / (2 * Spec.WheelX), now = was + cam; auto side = [](float a) { return 1 - 0.015f * std::min(16.0f, (a + 0.5f) * (a + 0.5f)); }; auto along = [](float a) { return 1 - 0.004f * std::min(25.0f, a * a); };
            fy *= side(now) / side(was); fx *= along(now) / along(was);
        }
        w.Fx = fx; w.Fy = fy;
        float roll = (w.Ct.Roll * Spec.RollK + 0.045f * flat) * w.Fz * Clampf(vx, -1, 1);
        Vec3 tilt = n - Up * Dot(n, Up); float tl = tilt.Length(); if (tl > 0.35f) tilt *= 0.35f / tl;
        Vec3 fc = fd * (fx - roll) + rd * fy + tilt * w.Fz; F += fc; T += Cross(rc, fc);
        if (w.Front)
        {
            float trail = 0.024f + 0.034f * std::max(0.0f, 1 - 0.85f * rho);
            rack += -fy * trail + (w.X > 0 ? 1 : -1) * (fx - tilt.Length() * Signd(vx) * w.Fz * 0.5f) * 0.016f;
        }
    }
    FfbRaw += (rack / Spec.Rack - FfbRaw) * (1 - std::exp(-dt * 750));       // about 120 Hz bandwidth, +1 pushes right
    Drivetrain(dt, c);

    // chassis against ground, then trees, then barriers and arches
    for (int i = 0; i < 8; i++)
    {
        Vec3 r = Right * ((i & 1) == 0 ? -0.82f : 0.82f) * Spec.BodyScale.X + Up * (((i & 2) == 0 ? -0.27f : 0.80f) * Spec.BodyScale.Y + Spec.BodyY) - Fwd * ((i & 4) == 0 ? -1.75f : 1.85f) * ((i & 2) == 0 ? 1 : 0.45f) * Spec.BodyScale.Z;
        if ((i & 2) != 0 && Up.Y > 0.6f) { scraped[i] = false; continue; }
        double y = St.Height(Px + r.X, Pz + r.Z, skip, false); float p = (float)(y - (Py + r.Y)); if (p <= 0) { scraped[i] = false; continue; }
        Vec3 vp = V + Cross(Wv, r); if (!scraped[i]) { scraped[i] = true; Local(r, { 0, 1, 0 }, -vp.Y); }
        p = std::min(p, 0.25f); float fn = Clampf(110000 * p - 5000 * vp.Y, 0, 60000); Vec3 vt(vp.X, 0, vp.Z); float vl = vt.Length();
        Vec3 fc = Vec3(0, fn, 0) - vt * (0.45f * fn / std::max(vl, 0.5f)); Fs += fc; T += Cross(r, fc); Impact = std::max(Impact, fn / 40000);
    }
    for (int j = -1; j <= 1; j++)
    {
        Vec3 o = Fwd * (j * Spec.BodyStep);
        if (!Around) St.TreesNear(Px, Pz, [&](const Tree& t)
        {
            float dx = (float)(Px + o.X - t.X), dz = (float)(Pz + o.Z - t.Z), d2 = dx * dx + dz * dz, rr = Spec.BodyR + 0.2f;
            if (d2 > rr * rr || d2 < 1e-6f || Py > t.Y + 6) return;
            float d = std::sqrt(d2); Vec3 n(dx / d, 0, dz / d), r = o - n * Spec.BodyR; float vn = Dot(V + Cross(Wv, r), n);
            Px += n.X * (rr - d); Pz += n.Z * (rr - d); if (vn >= 0) return;
            Local(r, n, -vn); float rn = Cross(r, n).Y, J = -1.15f * vn / (1 / Mt + rn * rn / Inertia.Y);
            V += n * (J / Mt); Wv += Vec3(0, rn * J / Inertia.Y, 0); Impact = std::max(Impact, std::min(2.0f, -vn / 6)); Acc += n * std::min(120.0f, -vn * 12);
        });
        St.FencesNear(S, [&](const Fence& w)
        {
            // The nearest place along the bar. Steel and cloth drag at the car as it scrapes along.
            const double ex = w.Bx - w.Ax, ez = w.Bz - w.Az, ll = ex * ex + ez * ez, cx = Px + o.X, cz = Pz + o.Z, q = ll > 0 ? Clampd(((cx - w.Ax) * ex + (cz - w.Az) * ez) / ll, 0, 1) : 0;
            float dx = (float)(cx - w.Ax - q * ex), dz = (float)(cz - w.Az - q * ez), d2 = dx * dx + dz * dz, rr = Spec.BodyR + w.R;
            if (d2 > rr * rr || d2 < 1e-6f || Py + o.Y - 0.3f > w.Top) return;
            float d = std::sqrt(d2); Vec3 n(dx / d, 0, dz / d), r = o - n * Spec.BodyR, vp = V + Cross(Wv, r); float vn = Dot(vp, n);
            Px += n.X * (rr - d); Pz += n.Z * (rr - d); if (vn >= 0) return;
            Local(r, n, -vn * w.Give); float rn = Cross(r, n).Y, J = -(1 + 0.15f * w.Give) * vn / (1 / Mt + rn * rn / Inertia.Y);
            Vec3 e(-n.Z, 0, n.X); float vt = Dot(vp, e), rt = Cross(r, e).Y, Jt = -Clampf(vt / (1 / Mt + rt * rt / Inertia.Y), -0.25f * J, 0.25f * J);
            V += n * (J / Mt) + e * (Jt / Mt); Wv += Vec3(0, (rn * J + rt * Jt) / Inertia.Y, 0); Impact = std::max(Impact, std::min(2.0f, -vn * w.Give / 6)); Acc += n * std::min(120.0f, -vn * 12);
        });
    }

    if (Around) Scenery(dt, F, T);

    float sp = V.Length(); if (anyGround) T -= Up * (0.3f * Inertia.Y * Dot(Wv, Up)); F -= V * (Spec.Drag * Harm.Drag() * sp); Fs -= Up * (Spec.Down * Harm.Down() * sp * sp);
    Vec3 acc = F / Mt + Fs / Ms, net = acc - Vec3(0, G, 0); Acc = Acc * 0.5f + net * 0.5f; V += net * dt;
    Quat iq = Q.Conj(); Vec3 tb = iq.Turn(T), wb = iq.Turn(Wv), ab = (tb - Cross(wb, wb * Inertia)) / Inertia; wb += ab * dt; Alpha = Q.Turn(ab); Wv = Q.Turn(wb);
    float wl = Wv.Length(); if (wl > 12) Wv *= 12 / wl;
    Px += V.X * dt; Py += V.Y * dt; Pz += V.Z * dt;
    if (wl > 1e-6f) Q = (Quat::AxisAngle(Wv / Wv.Length(), Wv.Length() * dt) * Q).Unit();

    float a = 1 - std::exp(-dt * 200);                                   // about 32 Hz, motion-rig friendly
    GLat += (Dot(Acc, Right) / G - GLat) * a; GLon += (Dot(Acc, Fwd) / G - GLon) * a; GVert += (Dot(Acc, Up) / G - GVert) * a;
    AirTime = anyGround ? 0 : AirTime + dt; SpeedMs = Dot(V, Fwd); S = Wh[0].Ct.S; D = (Wh[0].Ct.D + Wh[1].Ct.D) / 2;
}
/// Trees, bushes and rocks. What is solid stops the car; what bends takes work out of it until it goes down; a loose stone is knocked away.
void Car::Scenery(float dt, Vec3& F, Vec3& T)
{
    Scatter& A = *Around; const float Mt = Spec.Mt(), Iy = Spec.Inertia.Y;
    for (int id : A.Near(Px, Pz))
    {
        Snag& p = A.All[id]; if (p.Down) continue;
        for (int j = -1; j <= 1; j++)
        {
            const Vec3 o = Fwd * (j * Spec.BodyStep); float nx, nz; const float rr = Spec.BodyR, d = (float)p.Gap(Px + o.X, Pz + o.Z, nx, nz);
            if (d > rr || Py + o.Y - 0.30f > p.Y + p.Top) continue;
            const Vec3 n(nx, 0, nz), r = o - n * Spec.BodyR; const float vn = Dot(V + Cross(Wv, r), n), rn = Cross(r, n).Y, give = 1 / (1 / Mt + rn * rn / Iy);
            if (p.Solid())
            {
                const float out = std::min(rr - d, 0.05f); Px += n.X * out; Pz += n.Z * out; if (vn >= 0) continue;      // one that came down on top of it is moved aside quickly, not at once
                // Something lower than the bumper meets the sill and the wheels.
                Local(p.Top < 0.7f ? r - Up * 0.15f : r, n, -vn * p.Give); const float J = -1.15f * vn * give; V += n * (J / Mt); Wv += Vec3(0, rn * J / Iy, 0);
                Impact = std::max(Impact, std::min(2.0f, -vn / 6)); Acc += n * std::min(120.0f, -vn * 12);
                if (vn < -1.2f) { A.Tell({ id, (float)(Px + o.X) - n.X * d, p.Y + std::min(0.5f, p.Top), (float)(Pz + o.Z) - n.Z * d, n.X, n.Z, -vn, false }); if (p.Kind == PropKind::Rock || p.Kind == PropKind::Wall && p.Of != Stuff::Wood) Clank = std::max(Clank, std::min(1.0f, -vn / 10)); else Snap = std::max(Snap, std::min(1.0f, -vn / 16)); if (p.Kind == PropKind::Trunk) { A.Move(id); p.V = std::min(1.0f, -vn / 18); p.Dx = -n.X; p.Dz = -n.Z; } }
                continue;
            }
            if (p.Tough <= 0)
            {
                // A loose stone: the two share the speed, and the stone flies ahead. A low one goes partly under the car.
                if (vn > -0.15f) continue; const float low = Clampf((p.Top - 0.05f) / 0.40f, 0.25f, 1), J = -1.2f * vn * low / (1 / give + 1 / p.Mass), v = -vn * std::sqrt(p.Mass / (p.Mass + Mt)) * (0.5f + 0.5f * low);
                Local(r - Up * 0.15f, n, v); V += n * (J / Mt) + Vec3(0, std::min(0.6f, (1 - low) * v * 0.15f), 0); Wv += Vec3(0, rn * J / Iy, 0); Impact = std::max(Impact, std::min(1.2f, v / 5)); Acc += n * std::min(60.0f, J / Mt * 12); (p.Of == Stuff::Straw ? Rustle : p.Of == Stuff::Wood ? Snap : Clank) = std::max(p.Of == Stuff::Straw ? Rustle : p.Of == Stuff::Wood ? Snap : Clank, std::min(1.0f, v / 6));
                p.Down = true; p.Dx = -n.X * 0.6f + V.X / std::max(1.0f, V.Length()) * 0.4f; p.Dz = -n.Z * 0.6f + V.Z / std::max(1.0f, V.Length()) * 0.4f; p.V = -vn * 0.9f; A.Move(id); A.Tell({ id, p.X, p.Y + p.Top * 0.5f, p.Z, n.X, n.Z, -vn, true }); break;
            }
            // Wood bends over about half a metre of pushing. A car that leans on it with its engine gets it down slowly.
            const float in = std::max(-vn, In.Throttle > 0.2f || In.Brake > 0.2f && Gear < 0 ? 0.15f : 0); if (in <= 0.01f) break;
            if (p.Bend <= 0) { p.Dx = -n.X; p.Dz = -n.Z; if (p.Hx > 3 * p.Hz) { const float q = -n.Z * p.C + n.X * p.S < 0 ? -1.0f : 1.0f; p.Dx = -p.S * q; p.Dz = p.C * q; } A.Move(id); if (-vn > 2) A.Tell({ id, p.X, p.Y + 0.5f * std::min(1.2f, p.Top), p.Z, n.X, n.Z, -vn, false }); }
            p.Bend += in * dt / 0.5f; const float f = vn < 0 ? std::min(p.Tough / 0.42f * std::min(1.0f, 0.35f + p.Bend), -vn * give / dt * 0.5f) : 0; F += n * f; T += Cross(r, n * f);
            const float hard = f / 30000; Impact = std::max(Impact, std::min(0.45f, hard)); if (p.Kind != PropKind::Post || p.Of == Stuff::Leaves) Rustle = std::max(Rustle, std::min(1.0f, (0.25f + p.Tough / 6000) * std::min(1.0f, in / 9)));
            if (p.Bend >= 1)
            {
                const float v = V.Length(); p.Down = true; p.V = std::max(1.5f, v);
                if (p.Kind == PropKind::Young || p.Kind == PropKind::Pulp || p.Kind == PropKind::Post) { float& Loud = p.Of == Stuff::Metal ? Clank : Snap; Loud = std::max(Loud, std::min(1.0f, (0.2f + p.Tough / 8000) * std::min(1.0f, v / 8))); Local(r, n, std::sqrt(2 * p.Tough / Mt) * std::min(1.0f, v / 8)); }
                Harm.Brush({ Q.Conj().Turn(r), Q.Conj().Turn(n), v }, p.Tough, Spec); if (v > 3) A.Tell({ id, p.X, p.Y + 0.5f * std::min(1.2f, p.Top), p.Z, n.X, n.Z, v, true });
            }
            break;
        }
    }
}
void Car::Local(const Vec3& r, const Vec3& dir, float v) { if (v < 1.5f || Hits.size() >= 64) return; Quat iq = Q.Conj(); Hits.push_back({ iq.Turn(r), iq.Turn(dir), v }); Harm.Take(Hits.back(), Spec); }

void Car::Drivetrain(float dt, const Controls& c)
{
    const float Radius = Spec.Radius, IdleRpm = Spec.IdleRpm, MaxRpm = Spec.MaxRpm;
    if (shiftT > 0)
    {
        shiftT -= dt; if (shiftT <= 0.03f) Gear = pendingGear;
        // Match revs to the new gear during the change. Otherwise the clutch drags all four wheels past their grip.
        if (pendingGear != 0) { float to = Clampf(Power() * Ratio(pendingGear), IdleRpm / 9.5493f, MaxRpm / 9.5493f); EngW += (to - EngW) * (1 - std::exp(-dt * 60)); }
    }
    float rpm = Rpm(); autoHold -= dt;
    // How hard it is being driven, over the last second or so. On a light, steady throttle the automatic changes up early and cruises; pushing on or braking brings the sporty shift points back.
    if (c.Brake > 0.1f) push += (1 - push) * dt * 6; else if (c.Throttle > 0.03f) push += (c.Throttle - push) * dt * (c.Throttle > push ? 2.5f : 0.9f);
    bool easy = push < 0.42f; int top = (int)Spec.Ratios.size();
    if (AutoBox && shiftT <= 0 && autoHold <= 0)
    {
        auto at = [&](int g) { return SpeedMs * 9.5493f / Radius * Ratio(g); };
        if (Gear == 0) { RequestGear(1); autoHold = 0.3f; }
        else if (Gear > 0 && Gear < top && rpm > (easy && c.Throttle > 0.03f ? 4300 : c.Throttle > 0.15f ? Spec.UpRpm : MaxRpm - 60) && at(Gear) > (easy ? 4200 : Spec.UpMin)) { ShiftUp(); autoHold = 0.35f; }
        else if (Gear > 1 && at(Gear - 1) < (easy ? std::min(3300.0f, Spec.DownRpm) : Spec.DownRpm)) { ShiftDown(); autoHold = 0.25f; }
        else if (Gear == 1 && c.Brake > 0.5f && SpeedMs < 0.3f && c.Throttle < 0.05f) autoHold += dt;
    }
    float thr = shiftT > 0 ? 0 : c.Throttle;
    if (rpm > MaxRpm) Limiter = true; else if (rpm < MaxRpm - 180) Limiter = false;
    if (Limiter) thr = 0;
    Boost += (thr * Clampf((rpm - Spec.SpoolAt) / Spec.SpoolOver, 0, 1) - Boost) * dt * (thr > 0.3f ? Spec.SpoolRate : 2.2f);
    float ratio = shiftT > 0 ? 0 : Ratio(Gear), h = dt / 4, cap = Spec.Clutch * (1 - Clampf(c.Clutch * 1.15f, 0, 1)); if (c.Handbrake > 0.3f) cap *= 0.05f;
    // Anti-stall: slip the clutch when revs drop near idle.
    // Getting away in first or reverse, it also waits for the revs the pedal asks for, or a turbo engine bogs down and the car only crawls. Gone at about 20 km/h.
    const float away = ratio == 0 || Gear > 1 ? 0 : Clampf(1.6f - std::abs((Wh[0].W + Wh[1].W + Wh[2].W + Wh[3].W) / 4 * ratio) * 9.5493f / 1900, 0, 1), hold = 2200 * std::sqrt(thr) * away;
    thr += away * (std::pow(thr, 0.6f) - thr);
    cap *= Clampf((rpm - IdleRpm + 50 - hold) / (IdleRpm + 800), 0, 1);
    Wheel &fl = Wh[0], &fr = Wh[1], &rl = Wh[2], &rr = Wh[3]; const bool all = Driven == Axles::All, front = Driven == Axles::Front;
    Harm.Step(dt, thr, rpm / MaxRpm, SpeedMs); const float power = Harm.Power();
    for (int n = 0; n < 4; n++)
    {
        float wf = (fl.W + fr.W) / 2, wr = (rl.W + rr.W) / 2, wg = (all ? (wf + wr) / 2 : front ? wf : wr) * ratio, tc = ratio == 0 ? 0 : Clampf(26 * (EngW - wg), -cap, cap);
        float te = EngineTorque(Rpm()) * power * thr * (0.45f + 0.55f * Boost) - (18 + 0.055f * EngW) * (1 - thr) - EngBrake() * std::max(0.0f, 1 - thr * 5);      // full engine braking with the pedal up, none once it is a fifth down
        if (Rpm() < IdleRpm) te += (IdleRpm - Rpm()) * 0.5f;
        EngW = std::max(60.0f, EngW + h * (te - tc) / Spec.EngI);
        float td = tc * ratio, at = std::abs(td), share = !all ? (front ? 1.0f : 0.0f) : td < 0 ? 0.56f : Spec.FrontShare;      // off the throttle the front takes a little more, so engine braking steadies the car
        float ctr = c.Handbrake > 0.3f || !all ? 0 : Clampf(90 * (wr - wf), -(120 + 0.4f * at), 120 + 0.4f * at), tf = td * share + ctr, tr = td * (1 - share) - ctr;
        // An axle that is not driven has no differential at all; the other one then carries everything through a tighter one.
        float pf = Driven == Axles::Rear ? 0 : 40 + (front ? 0.30f : 0.22f) * at, pr = front ? 0 : 70 + 0.35f * at, lf = Clampf(45 * (fr.W - fl.W), -pf, pf), lr = Clampf(60 * (rr.W - rl.W), -pr, pr);
        float bf = Spec.BrakeF * c.Brake, br = Spec.BrakeR * c.Brake + Spec.HandB * c.Handbrake;
        Spin(fl, tf / 2 + lf, bf, h); Spin(fr, tf / 2 - lf, bf, h); Spin(rl, tr / 2 + lr, br, h); Spin(rr, tr / 2 - lr, br, h);
    }
    for (auto& w : Wh) { w.Spin += w.W * dt; if (w.Spin > 6283) w.Spin -= 6283.185f; }
}
void Car::Spin(Wheel& w, float drive, float brake, float h)
{ w.W += h * (drive - w.Fx * Spec.Radius) / Spec.WheelI; float b = h * (brake + 3) / Spec.WheelI; w.W = w.W > b ? w.W - b : w.W < -b ? w.W + b : 0; }

/// Loose gravel or broken tarmac, worth slowing for when driving hard.
static bool Rough(const Stage& st, int q)
{
    if (st.LowRoad(q) != Surf::Tarmac) return false;
    for (int i : st.Near(q)) { auto& f = st.Feats[i]; if ((f.Kind == FK::LooseGravel || f.Kind == FK::Potholes) && q >= f.S0 - 2 && q <= f.S1 + 2) return true; }
    return false;
}
Controls AutoDriver::Drive(const Car& c, float pace, float& steer, float dt, double cap)
{
    if (pace > 1.185f && c.Driven == Axles::Front) pace *= 0.95f;      // pulled by its front wheels a car cannot be steered out of trouble with the throttle, so leave more in hand
    const Stage& st = c.St; double v = std::max(c.SpeedMs, 0.0f), look = 5 + v * 0.55; auto bendAt = [&](double s) { return (double)st.K[(int)Clampd(s, 0, st.N - 1)]; };
    int n = (int)std::min(c.S + look, st.N - 1.0); double dx = st.X[n] - c.Px, dz = st.Z[n] - c.Pz, lx = dx * c.Right.X + dz * c.Right.Z, lz = dx * c.Fwd.X + dz * c.Fwd.Z;
    double want = std::atan2(2 * (c.Spec.WheelR - c.Spec.WheelF) * lx, lx * lx + lz * lz) * 1.15;
    // countersteer from body slip
    double side = std::atan2((double)Dot(c.V, c.Right), std::max(3.0, v)), yaw = -Dot(c.Wv, c.Up); want += (side * 0.55 - (yaw - v * bendAt(c.S + 2)) * 0.10);
    // At speed a car slides a few degrees through every bend, which is not a skid to catch; and small errors carry it wide, so hold the middle of the road.
    double quick = Clampd((v - 23) / 8, 0, 1); if (quick > 0) want += quick * (0.55 * 0.0035 * bendAt(c.S + 0.2 * v) * v * v - 0.0055 * Clampd(c.D, -3, 3));
    want = Car::SteerFor(Clampd(want, -0.8, 0.8)); steer += (float)Clampd(want - steer, -5 * dt, 5 * dt); steer = Clampf(steer, -1, 1);
    auto Grip = [&st](double s) { return st.GripAt(s); };
    double mu = Grip(c.S), target = std::min(49.0, 46.0 * pace); if (st.Mixed() && st.IceAt(c.S, 0) > 0.4) mu = 0.27;
    for (int i = 0; i < 150; i += 3)
    {
        int q = (int)std::min(c.S + i, st.N - 1.0); double k = std::abs(st.K[q]), here = st.LowRoad(q) == Surf::Snow && st.IceAt(q, 0) > 0.4 ? 0.27 : st.Mixed() ? Grip(q) : mu; if (pace > 1.18f && here > 0.6 && Rough(st, q)) here = st.Wet ? 0.55 * Stage::Soaked(Surf::Gravel) : 0.55;
        double vc = std::sqrt(here * 0.62 * 9.81 * pace * pace / std::max(k, 1e-4)); target = std::min(target, std::sqrt(vc * vc + 2 * std::min(mu, here) * 0.5 * 9.81 * std::max(0, i - 4)));
    }
    target = std::min(target, cap); if (c.S > st.FinishS + 10) { const double left = st.StopS() - c.S; target = cap < 1e8 && left > .3 ? std::min(target, std::sqrt(2 * 2.5 * left)) : 0; }      // timed stages end at the red board
    float e = (float)(target - v), ease = 1, slip = 0; bool snow = st.LowRoad(c.S) == Surf::Snow;
    if (snow) { for (auto& w : c.Wh) slip = std::max(slip, w.Rho); ease = Clampf(1.9f - 0.6f * slip, 0.15f, 1); }
    else if (c.Driven != Axles::All) { int i = c.Driven == Axles::Front ? 0 : 2; slip = std::max(c.Wh[i].Rho, c.Wh[i + 1].Rho); ease = Clampf(2.2f - slip, 0.1f, 1); }
    Controls o; o.Steer = steer; o.Throttle = Clampf(e * 0.35f, 0, 1) * ease; o.Brake = (target == 0 ? 0.6f : Clampf(-e * 0.22f, 0, 1)) * (c.Driven == Axles::All || snow ? ease : 1); return o;
}
}
