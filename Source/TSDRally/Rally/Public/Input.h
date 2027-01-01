// Wheels, pedals, shifters and handbrakes through DirectInput 8, force feedback, and the control setup wizard.
#pragma once
#include "Settings.h"
#include <functional>
#include <optional>

namespace rally
{
/// What the player is doing. Steer -1 (left) to 1 (right), the rest 0 to 1.
struct InputState { float Steer = 0, Throttle = 0, Brake = 0, Clutch = 0, Handbrake = 0; };

/// The last readings of one controller.
struct Pad
{
    std::string Name, Id;                       // Id is what bindings refer to
    bool HasFfb = false, Exclusive = false;
    bool Ok = false;                            // false while it is unplugged or taken by another program
    int Axis[8] = {}, First[8] = {};            // 0 to 65535: X Y Z RX RY RZ slider slider
    bool Seen = false, Live[8] = {};            // Live: the axis has moved since the start
    uint32_t Pov[4] = {};                       // hundredths of a degree
    uint8_t Btn[128] = {};
};

// ---- the plain maths, usable without a device ----
RALLYCORE_API float SteerValue(int axis, int full, int wheelDegrees, int carDegrees);
RALLYCORE_API float PedalValue(int axis, int rest, int full);
/// Soft lock past the car's own range, gain, and the fade-in.
RALLYCORE_API float WheelForce(float f, float steer, float gain, float ramp);
/// DirectInput units, -10000 to 10000. Anything that is not a number gives 0.
RALLYCORE_API int ForceUnits(float f);
/// The usual ForceSource while driving: steering rack force plus a shake after an impact.
RALLYCORE_API float DrivingForce(float ffbRaw, float impact, double seconds);

/// The same, made to fill the range of a real wheel. The car's force is only 0.4 in an ordinary gravel bend: the steady part is raised about
/// twofold and levels off towards the limit, and the quick part, the bumps, is raised apart from it so that it still comes through in a hard bend.
class RALLYCORE_API ForceFeel
{
public:
    static constexpr float Body = 2.3f, Bumps = 1.9f, Shake = 0.40f, Damp = 0.12f;
    float Run(float ffbRaw, float impact, float steer, double seconds);
private:
    float Slow = 0, Last = 0, Speed = 0; double Then = -1;
};

/// Turns the real wheel to where the auto-driver steers: a soft, damped spring towards a target that starts wherever the wheel is
/// and moves at a limited speed. The force is capped low, and it lets go if the wheel is held or runs the wrong way.
class RALLYCORE_API WheelFollow
{
public:
    static constexpr float Cap = 0.30f, FeelCap = 0.08f, TurnRate = 1.8f;
    /// want: where the auto-driver steers, or empty when the player drives. feel: the car's own steering force. It is passed on
    /// whole to a player; while following only its quick kicks are kept.
    float Run(std::optional<float> want, float steer, float feel, float dt);
    bool LetGo() const { return Rest > 0; }
private:
    float Last = 0, Speed = 0, Aim = 0, Target = 0, AimSpeed = 0, Ease = 0, Off = 0, Rest = 0, SlowFeel = 0;
    bool On = false;
};

/// Arrow keys and space, blended over the wheel and pedals.
class RALLYCORE_API KeyboardDriver
{
public:
    struct Keys { bool Left = false, Right = false, Up = false, Down = false, Space = false; };
    void Apply(InputState& c, const Keys& k, float speedMs, bool hasWheel, float dt);
private:
    float Steer = 0, Throttle = 0, Brake = 0;
};

/// The sticks and triggers of a game controller. Steer -1 to 1 straight from the stick, the triggers 0 to 1.
struct PadSticks { float Steer = 0, Throttle = 0, Brake = 0; bool Handbrake = false; };
/// Takes out the play in the middle of a stick.
RALLYCORE_API float StickValue(float raw);

/// Drives with a controller beside a wheel: whichever was used last steers.
class RALLYCORE_API PadDriver
{
public:
    /// gain: how far the stick steers at speed, 1 is normal.
    void Apply(InputState& c, const PadSticks& p, float speedMs, float gain, float dt);
    bool Driving() const { return On; }
private:
    float Steer = 0, WheelAt = 0;
    bool On = false;
};

/// The part of a wheel that force feedback talks to.
class ForceMotor
{
public:
    virtual ~ForceMotor() = default;
    virtual bool Open(std::string& error) = 0;  // takes the wheel for this program and starts a zero force
    virtual void Set(float force) = 0;          // -1 to 1
    bool Deaf = false;                          // most of what was sent before the last report was refused
    virtual std::string Report() { return {}; } // what was sent since the last call, for the log
    std::string Note;                           // what Open found, for the log
};

/// Decides the force for each input update: a small nudge first to learn which way the wheel turns, then a two second fade-in.
class RALLYCORE_API ForceControl
{
public:
    std::function<float()> Source;                              // the car's steering force, -1 to 1
    std::function<std::optional<float>()> Follow;               // where the auto-driver steers, if it drives

    struct Tick { int64_t Now = 0; float Dt = 0, Steer = 0; bool Want = false, Focused = true, Known = false; };      // Known: the direction was measured before, so no nudge
    /// wheel: the bound wheel, or null if it is missing or has no motor. False: switch force feedback off.
    bool Step(const Tick& t, ForceMotor* wheel, Settings& cfg);

    std::string Status = "off";
    float Force = 0;
private:
    WheelFollow Follower;
    ForceMotor* Motor = nullptr;
    int Phase = 0;
    int64_t T0 = 0;
    float X0 = 0, Ramp = 0, First = 0;
    bool Back = false;
};

struct InputOptions
{
    std::function<float()> ForceSource;                         // both are called from the input thread
    std::function<std::optional<float>()> FollowSource;
    bool Background = false;                                    // keep force feedback when the window is not in front
    bool AllowForce = true;                                     // false: read only, no device is ever taken exclusively
};

struct SetupStep { const char* Key; const char* Text; };

class RALLYCORE_API InputSystem
{
public:
    static constexpr int NoLever = -99, StepCount = 14;
    static const SetupStep Steps[StepCount];

    /// window: the native handle of the game's own top-level window. Starts the input thread, which waits 2 ms between updates.
    InputSystem(void* window, Settings& s, InputOptions options = {});
    /// For tests: no devices and no thread. Fill TestPads and call Wizard.
    explicit InputSystem(Settings& s);
    ~InputSystem();                                             // stops the force and frees the devices
    InputSystem(const InputSystem&) = delete;
    InputSystem& operator=(const InputSystem&) = delete;

    InputState Get() const;
    /// H-pattern lever: 1 to 6, -1 reverse, 0 neutral, NoLever when none is set up.
    int Lever() const;
    int TakeUp();                                               // shift presses since the last call
    int TakeDown();
    bool HasWheel() const;
    std::vector<Pad> Pads() const;
    std::string LastError() const;

    void SetFocused(bool on);                                   // tell it when the window gains or loses focus
    void SetForceOn(bool on, bool known = false);              // known: go straight on with the direction in the settings
    std::string MotorNote() const;                              // what was found when the wheel was taken over
    bool ForceRefused() const;                                  // the wheel takes none of it
    std::string TakeForceReport();                               // every 15 s while it is on, for the log
    bool ForceOn() const;                                       // goes back to false by itself if the wheel cannot do it
    std::string ForceStatus() const;
    float Force() const;

    // Control setup. SetupIndex is -1 when it is not running, otherwise the index in Steps.
    void StartSetup();
    /// Sets up one control and keeps the rest. Any name that is not in Steps is a plain button and shows this text; "g1" goes through all gears.
    void StartOne(const std::string& key, const std::string& text = "");
    void Clear(const std::string& key);                         // takes the control off the wheel; "g1" clears all gears
    std::string SetupText() const;
    bool SetupIsOne() const;
    /// After StartOne: the controls that had the same button or pedal and lost it, once.
    std::vector<std::string> TakeLost();
    /// What a control is on: "Button 5", "Pedal or axis RZ"; empty when it is not set. device: the controller's name.
    std::string Describe(const std::string& key, std::string* device = nullptr) const;
    /// Presses since the last call of buttons that are bound to something other than driving, by name.
    std::vector<std::string> TakePresses();
    void SkipStep();                                            // skipping 1st gear ends the setup: no H-pattern shifter
    void CancelSetup();
    int SetupIndex() const;
    float SetupLevel() const;                                   // 0 to 1, how far the control has moved

    std::vector<Pad>& TestPads();
    void Wizard(int64_t nowMs);
    float Value(const char* key) const;

private:
    struct Impl;
    std::unique_ptr<Impl> Me;
};
}
