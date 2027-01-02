// What crashes do to a car: dents for the picture, and bent, leaking or flat parts for the driving.
#pragma once
#include "Num.h"
#include <string>
#include <vector>

namespace rally
{
struct CarSpec;
/// A blow to the body in car coordinates: where, which way it pushed, and how fast.
struct Hit { Vec3 P, Dir; float V; };
/// A dent for the picture: same coordinates, how deep and how wide in metres.
struct Dent { Vec3 P, Dir; float Depth, Width; };

class RALLYCORE_API Damage
{
public:
    enum Level { Off, Looks, Real };
    enum Zone { FrontLeft, Front, FrontRight, Left, Right, RearLeft, Rear, RearRight, Roof, Floor, Zones };
    enum class Part : uint8_t { Whole, Loose, Gone };
    struct Corner
    {
        float Toe = 0;                               // bent steering or suspension arm [rad], + points right
        float Tired = 0;                             // lost damping, 0 to 1
        float Hole = 0, Flat = 0;                    // how fast the tyre leaks, how empty it is, 0 to 1
    };

    int Mode = Real;
    float Crush[Zones] = {};                         // depth in metres
    Corner Corners[4];                               // FL FR RL RR
    Part BumperF = Part::Whole, BumperR = Part::Whole;
    bool Lamp[4] = {}, Glass[4] = {};                // broken: FL FR RL RR, and front, left, right, rear
    float Leak = 0, Water = 1, Heat = 0.5f, Engine = 0;     // radiator; Heat 0.5 is normal and 1 is boiling; Engine: lost for good, 0 to 1
    std::vector<Dent> Dents; int Serial = 0;         // Serial counts up with every change the picture has to show
    std::vector<std::string> News;                   // for the driver; emptied by whoever shows them

    void Repair();
    void Take(const Hit& h, const CarSpec& s);
    /// A bush or a young tree went down under the car: one does little, many of them at speed leave small dents and broken lamps. tough: the work in it [J].
    void Brush(const Hit& h, float tough, const CarSpec& s);
    /// A wheel driven hard into its bump stop, v in m/s.
    void Bottom(int wheel, float v);
    void Step(float dt, float throttle, float rpmShare, float speed);

    bool Drives() const { return Mode == Real; }
    float Power() const;                             // share of the engine's torque that is left
    float Drag() const;                              // factor on air drag
    float Down() const;                              // factor on downforce
    float Total() const;                             // 0 whole, 1 wreck: for the display
private:
    void Tell(const char* what, int corner = -1);
    unsigned told = 0; float worn = 0;
};
}
