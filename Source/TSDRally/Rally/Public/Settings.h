// The settings file (settings.json). Same format and names as the original game, so control bindings carry over.
#pragma once
#include "Num.h"
#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace rally
{
/// A plain value that several threads may read and write.
template <class T> class Shared
{
    std::atomic<T> Value;
public:
    Shared(T v = T()) : Value(v) {}
    Shared(const Shared& o) : Value(o.Value.load(std::memory_order_relaxed)) {}
    Shared& operator=(const Shared& o) { Value.store(o.Value.load(std::memory_order_relaxed), std::memory_order_relaxed); return *this; }
    Shared& operator=(T v) { Value.store(v, std::memory_order_relaxed); return *this; }
    operator T() const { return Value.load(std::memory_order_relaxed); }
};

/// One control. Kind: 0 axis, 1 button, 2 POV hat.
struct Binding
{
    std::string Device;
    int Kind = 0, Index = 0, Rest = 0, Full = 0, Pov = 0;
};

/// Control name to binding, in the order the controls were set up.
/// Names: steer throttle brake clutch handbrake up down g1..g6 gr
struct BindingMap
{
    std::vector<std::pair<std::string, Binding>> Items;
    const Binding* Find(const char* key) const { for (const auto& i : Items) if (i.first == key) return &i.second; return nullptr; }
    void Set(const std::string& key, const Binding& b) { for (auto& i : Items) if (i.first == key) { i.second = b; return; } Items.emplace_back(key, b); }
};

struct SettingsData
{
    std::string TelemetryIp = "127.0.0.1";
    Shared<int> TelemetryPort = 20791;              // where SimHub listens on this PC
    Shared<int> TelemetryHz = 120;
    Shared<bool> InvertLateralG = false, InvertLongitudinalG = false, InvertSuspension = false;
    Shared<bool> MirrorWorldX = false;              // flips yaw/roll direction seen by motion software
    Shared<float> FfbGain = 0.50f;
    Shared<bool> FfbInvert = false;
    Shared<bool> FfbOn = false, FfbChecked = false;  // switched on by the player, and which way it turns was measured on this wheel
    Shared<int> WheelDegrees = 540;                 // steering range set in Pit House
    Shared<int> CarDegrees = 540;                   // lock to lock of the virtual car
    Shared<float> Volume = 0.5f;
    Shared<float> FovDegrees = 48.0f;               // vertical
    Shared<int> Car = 0;
    Shared<int> Style = 0, Livery = 0;              // body style 0 to 2 of the vehicle type, and its paint
    Shared<bool> AutoGearbox = true;
    Shared<bool> CoDriver = true;
    Shared<int> Drive = 0;                          // 0 all wheels, 1 front, 2 rear
    Shared<int> Level = 0;                          // speed level, 0 to 3
    Shared<bool> Computer = true;
    Shared<bool> Miles = false;                      // speeds and distances in miles
    Shared<int> Station = 0;
    Shared<bool> Music = true;
    Shared<float> MusicVolume = 0.5f;
    Shared<bool> Damage = true;                      // from the original game, kept for its file
    Shared<int> DamageLevel = 2;                     // 0 off, 1 looks only, 2 realistic
    Shared<int> Weather = 0;                         // 0 dry, 1 rain
    Shared<int> Hour = 0;                            // 0 day, 1 dusk, 2 night
    Shared<float> PadSteer = 1.0f, PadRumble = 0.6f; // game controller: how far the stick steers at speed, and how strongly it shakes
    Shared<bool> Vr = false, VrLevel = false;       // look for a headset when the game starts; keep the horizon level in it
    Shared<int> VrQuality = 0; Shared<float> VrSharp = 1.0f; // 0 simple to 2 as on the monitor; size of the picture against the headset's own
    Shared<bool> IntroSeen = false;                  // the film plays by itself only once
    Shared<int> Wheels = 0, Lamps = 0;               // finish of the wheels and colour of the headlights, 0 as the car came
    Shared<int> Tuned[5][2] = {};                    // how each vehicle type is set up, see Tune in Car.h; 0 as it came
    Shared<int> Credits = 0, StagesDone = 0;         // earned by finishing stages; they buy looks and nothing else
    Shared<int> OwnPaints = 0, OwnWheels = 0, OwnLamps = 0;      // what was bought, a bit for each
};

enum class LoadResult { Loaded, Missing, Damaged, Unreadable };

class RALLYCORE_API Settings : public SettingsData
{
public:
    Settings();
    ~Settings();
    Settings(const Settings&) = delete;
    Settings& operator=(const Settings&) = delete;

    /// Reads the file and remembers its path for Save. A damaged file gives defaults and is copied to <path>.bad.
    /// A file that exists but cannot be opened gives defaults and blocks saving, so it is not overwritten.
    LoadResult Load(const std::wstring& path);
    /// Changes where Save writes, e.g. after importing the original game's file.
    void SetPath(const std::wstring& path);
    /// Safe from any thread. False if nothing was written.
    bool Save();

    /// False if the text is damaged; everything is then at its default.
    bool FromJson(const std::string& text);
    /// Fields this version does not know are written back after the known ones.
    std::string ToJson() const;

    /// The current bindings; never null, and never changed after being handed out.
    std::shared_ptr<const BindingMap> Bindings() const;
    void SetBindings(BindingMap map);
    /// Keyboard keys the player changed: action name to key name, empty for none. Actions not listed use their standard key.
    using KeyList = std::vector<std::pair<std::string, std::string>>;
    KeyList Keys() const;
    void SetKeys(KeyList list);

    /// Test runs use their own port and no sound; what gets saved keeps the real values.
    void UseForTest(int port);
    Shared<bool> ReadOnly = false;

private:
    struct Extra;                                   // unknown fields from the file
    mutable std::mutex Gate;                        // held only briefly
    std::mutex SaveGate;                            // held during disk writes
    std::shared_ptr<const BindingMap> Bound;
    KeyList KeyNames;
    std::unique_ptr<Extra> Unknown;
    std::wstring Path;
    bool Testing = false;
    int RealPort = 0;
    float RealVolume = 0;
};
}
