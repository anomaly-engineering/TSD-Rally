// Motion and haptics telemetry over UDP, in the DiRT Rally 2.0 "extradata=3" format that SimHub reads.
#pragma once
#include "Settings.h"
#include <atomic>
#include <string>

namespace rally
{
struct TelemetryWheel
{
    float C = 0, Cv = 0;                // suspension compression [m] and its speed [m/s]
    float W = 0;                        // angular speed [rad/s]
};

/// What the packet is made from. Fill it straight from the car; signs and units are handled by Telemetry.
struct TelemetryFrame
{
    float RunTime = 0, LapTime = 0;
    bool Paused = false;                // sends a car that stands still, so nothing keeps shaking
    double S = 0, StartS = 0, FinishS = 1;      // distance along the stage, and where it starts and ends
    double Px = 0, Py = 0, Pz = 0;
    Vec3 V, Right, Fwd;
    TelemetryWheel Wheels[4];           // FL FR RL RR
    float StaticF = 0, StaticR = 0;     // compression at rest
    float Radius = 0;
    float Throttle = 0, SteerPos = 0, Brake = 0, Clutch = 0;    // steering: where the car's wheel is, -1 to 1
    int Gear = 0, GearCount = 0;        // -1 reverse, 0 neutral
    float GLat = 0, GLon = 0;
    float EngW = 0;                     // engine speed [rad/s]
    float MaxRpm = 0, IdleRpm = 0;
    float Note1 = 0, Note2 = 0, Tank = 30;      // for the cat dashboard, see DashNotes.h
};

class RALLYCORE_API Telemetry
{
public:
    static constexpr int Count = 66;    // little-endian floats, 264 bytes

    /// port 0 uses the one in the settings. Sends to this PC only: an address outside 127.x.x.x is replaced by 127.0.0.1.
    explicit Telemetry(const Settings& s, int port = 0);
    ~Telemetry();
    Telemetry(const Telemetry&) = delete;
    Telemetry& operator=(const Telemetry&) = delete;

    void Fill(const TelemetryFrame& f);
    void Send();
    /// True when the next packet is due at the TelemetryHz rate. now is in seconds.
    bool Due(double now);
    /// Call once when the game closes: leaves SimHub on a car that stands still. Takes about 50 ms.
    void Finish(TelemetryFrame last);

    const float* Packet() const { return Data; }
    int64_t Sent() const { return SentCount; }
    /// Empty when the last send worked.
    std::string Error() const;

private:
    const Settings& Cfg;
    float Data[Count] = {};
    uintptr_t Sock;
    uint32_t Address = 0;               // network byte order
    uint16_t Port = 0;
    bool Started = false;
    double Next = 0;
    std::atomic<int64_t> SentCount{0};
    std::atomic<int> Code{0};
};
}
