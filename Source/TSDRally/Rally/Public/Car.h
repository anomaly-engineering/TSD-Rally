// The car: 6-DOF body, four unsprung wheels, relaxation-length tyres, three limited-slip differentials. Steps at 1 kHz.
#pragma once
#include "Stage.h"
#include "Damage.h"
#include "Scatter.h"

namespace rally
{
enum class Axles : uint8_t { All, Front, Rear };
struct Controls { float Steer = 0, Throttle = 0, Brake = 0, Clutch = 0, Handbrake = 0; };

struct Wheel
{
    bool Front = false; float X = 0, Z = 0;          // body position (right +, forward is -Z)
    float C = 0, Cv = 0;                             // suspension compression [m], velocity [m/s]
    float W = 0, Spin = 0;                           // angular speed, visual angle
    float Sx = 0, Sy = 0, Rho = 0;                   // tyre deflection states, combined slip (1 = peak grip)
    float Fz = 0, Fx = 0, Fy = 0, PrevPen = 0, Steer = 0;
    Contact Ct; bool Ground = false;
};

struct TorquePoint { float Rpm, Nm; };
/// What the player set up on a car, in steps from -5 to 5 with 0 as it came. Tyres is a choice from 0 to 3.
struct Tune
{
    enum What { Height, SpringF, SpringR, Damp, BarF, BarR, CamberF, CamberR, ToeF, ToeR, Brakes, Final, Tyres, Pressure, Count };
    int V[Count] = {};
    static constexpr int Least(int i) { return i == Tyres ? 0 : -5; }
    static constexpr int Most(int i) { return i == Tyres ? 3 : 5; }
    bool Plain() const { for (int v : V) if (v) return false; return true; }
    /// Seven settings in each of two whole numbers, for the settings file. 0 is a car as it came.
    void Unpack(int a, int b) { for (int i = 0; i < Count; i++) { int q = (i < 7 ? a : b) >> (i % 7 * 4) & 15; q = q > 7 ? q - 16 : q; V[i] = q < Least(i) ? Least(i) : q > Most(i) ? Most(i) : q; } }
    int Pack(int half) const { int o = 0; for (int i = 0; i < 7; i++) o |= (V[half * 7 + i] & 15) << (i * 4); return o; }
};
/// Everything that differs between the cars. Lengths in metres, masses in kg.
struct RALLYCORE_API CarSpec
{
    std::string Name, Blurb; bool V6 = false, I4 = false;
    float Radius = 0.325f, Ms = 1190, Mu = 32, HubY0 = -0.253f, WheelX = 0.775f, WheelF = -1.15f, WheelR = 1.40f, Travel = 0.25f, RideY = 0.52f, StaticF = 0.0891f, StaticR = 0.0877f;
    float WheelI = 1.15f, EngI = 0.17f, IdleRpm = 1100, MaxRpm = 7800, UpRpm = 7200, UpMin = 5200, DownRpm = 5100, SpoolAt = 1800, SpoolOver = 2000, SpoolRate = 4.5f, Clutch = 780, EngBrake = 1, FrontShare = 0.45f, Final = 4.9f, Reverse = 3.0f;
    float SpringF = 36000, SpringR = 30000, BarF = 9000, BarR = 6500, Damp = 1, BrakeF = 2150, BrakeR = 1250, HandB = 2600, Drag = 0.46f, Down = 0.38f, Rack = 330;
    Vec3 Inertia{ 1700, 2000, 560 }, BodyScale{ 1, 1, 1 }; float BodyY = 0, BodyR = 0.85f, BodyStep = 1.15f;
    std::vector<float> Ratios{ 3.0f, 2.12f, 1.60f, 1.27f, 1.04f, 0.87f };
    std::vector<TorquePoint> Torque{ { 0, 80 }, { 1000, 150 }, { 2000, 255 }, { 3000, 400 }, { 4000, 470 }, { 5000, 465 }, { 6000, 430 }, { 7000, 375 }, { 7800, 310 }, { 8500, 100 } };
    // Only a tuned car has anything else here. Pre: keeps the car at its height on other springs [N]. Camber in degrees against standard, toe in radians, in is +.
    float PreF = 0, PreR = 0, CamF = 0, CamR = 0, ToeF = 0, ToeR = 0, Slack = 1, RollK = 1, Firm = 1, Grip[6] = { 1, 1, 1, 1, 1, 1 };      // Grip: for each Surf
    CarSpec With(const Tune& t) const;
    float Mt() const { return Ms + 4 * Mu; }
    static const std::vector<CarSpec>& All();
};

class RALLYCORE_API Car
{
public:
    static constexpr float G = 9.81f, Lock = 0.46f, LockMore = 0.14f;
    /// The front wheels' angle [rad] for a steering position from -1 to 1: calm around the middle, more towards the ends to catch a slide with.
    static constexpr float LockAt(float steer) { return steer * (Lock + LockMore * steer * steer); }
    static double SteerFor(double angle) { double x = angle / Lock; for (int i = 0; i < 5; i++) x -= (x * (Lock + LockMore * x * x) - angle) / (Lock + 3 * LockMore * x * x); return x; }
    const CarSpec Spec; const Stage& St; const Axles Driven;
    double Px = 0, Py = 0, Pz = 0; Quat Q; Vec3 V, Wv, Right, Up, Fwd, Acc, Alpha;
    Wheel Wh[4];                                     // FL FR RL RR
    float EngW = 115, Boost = 0, GLat = 0, GLon = 0, GVert = 0, FfbRaw = 0, Impact = 0, SteerPos = 0;
    int Gear = 1; bool AutoBox = true, Limiter = false; Controls In;
    double S = 0, D = 0; float AirTime = 0, SpeedMs = 0;
    std::vector<Hit> Hits;                           // filled by Step, emptied by its user
    std::shared_ptr<Scatter> Around;                 // what stands beside the road, once the picture has planted it; until then only the stage's own trees count
    float Rustle = 0, Snap = 0, Clank = 0;           // for the sound: branches along the body (dies away), wood breaking and stone on metal (taken by whoever plays them)
    Damage Harm;                                     // what the blows did; Reset leaves it, Harm.Repair mends it

    explicit Car(const Stage& st, int kind = 0, Axles drive = Axles::All, const Tune& tune = {});
    float Rpm() const { return EngW * 9.5493f; }
    float Power() const;                             // speed of the driven wheels
    void Reset(double s);
    void RequestGear(int g);
    /// H-pattern lever, -1 reverse, 0 neutral. In automatic only reverse counts, and only when nearly stopped.
    void Lever(int g);
    void SetAuto(bool on);
    void ShiftUp() { RequestGear((shiftT > 0 ? pendingGear : Gear) + 1); }
    void ShiftDown() { RequestGear((shiftT > 0 ? pendingGear : Gear) - 1); }
    void Step(float dt, const Controls& c);

private:
    float shiftT = 0, autoHold = 0, push = 1; int pendingGear = 1, leverSeen = -99; bool scraped[8] = {}, bottomed[4] = {};
    void Scenery(float dt, Vec3& F, Vec3& T); void Axes(); float EngineTorque(float rpm) const; float EngBrake() const; float Ratio(int g) const;
    void Drivetrain(float dt, const Controls& c); void Spin(Wheel& w, float drive, float brake, float h); void Local(const Vec3& r, const Vec3& dir, float v);
};

/// Simple path follower: used for tests and the hands-free auto-drive mode. cap is a speed to hold where the road allows it, in m/s.
struct RALLYCORE_API AutoDriver { static Controls Drive(const Car& c, float pace, float& steer, float dt, double cap = 1e9); };
}
