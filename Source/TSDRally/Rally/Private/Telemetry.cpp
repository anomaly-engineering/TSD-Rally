#include "../Public/Telemetry.h"
#include <cstring>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")

namespace rally
{
static_assert(sizeof(float) * Telemetry::Count == 264);

Telemetry::Telemetry(const Settings& s, int port) : Cfg(s), Sock((uintptr_t)INVALID_SOCKET)
{
    WSADATA data; int e = WSAStartup(MAKEWORD(2, 2), &data); if (e != 0) { Code = e; return; }
    Started = true; Port = (uint16_t)(port != 0 ? port : (int)s.TelemetryPort);
    in_addr a{}; if (inet_pton(AF_INET, s.TelemetryIp.c_str(), &a) != 1 || (ntohl(a.s_addr) >> 24) != 127) a.s_addr = htonl(INADDR_LOOPBACK);
    Address = a.s_addr; SOCKET k = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); if (k == INVALID_SOCKET) Code = WSAGetLastError();
    Sock = (uintptr_t)k;
}

Telemetry::~Telemetry()
{
    if ((SOCKET)Sock != INVALID_SOCKET) closesocket((SOCKET)Sock);
    if (Started) WSACleanup();
}

void Telemetry::Fill(const TelemetryFrame& c)
{
    float* p = Data; std::memset(Data, 0, sizeof Data); float mx = Cfg.MirrorWorldX ? -1.0f : 1.0f, live = c.Paused ? 0.0f : 1.0f;
    p[0] = c.RunTime; p[1] = c.LapTime; p[2] = (float)c.S; p[3] = (float)Clampd((c.S - c.StartS) / (c.FinishS - c.StartS), 0, 1);
    p[4] = (float)c.Px * mx; p[5] = (float)c.Py; p[6] = (float)c.Pz; p[7] = c.V.Length() * live;
    p[8] = c.V.X * mx * live; p[9] = c.V.Y * live; p[10] = c.V.Z * live;
    p[11] = c.Right.X * mx; p[12] = c.Right.Y; p[13] = c.Right.Z; p[14] = c.Fwd.X * mx; p[15] = c.Fwd.Y; p[16] = c.Fwd.Z;
    float si = Cfg.InvertSuspension ? -1000.0f : 1000.0f;
    for (int i = 0; i < 4; i++)
    {
        int from = (i + 2) & 3; const TelemetryWheel& w = c.Wheels[from];       // packet order RL RR FL FR
        p[17 + i] = (w.C - (from < 2 ? c.StaticF : c.StaticR)) * si; p[21 + i] = w.Cv * si * live; p[25 + i] = w.W * c.Radius * live;
        p[51 + i] = 200; p[55 + i] = 28;                                        // brake temperature, tyre pressure
    }
    p[29] = c.Throttle; p[30] = c.SteerPos; p[31] = c.Brake; p[32] = c.Clutch; p[33] = (float)c.Gear;
    p[34] = c.GLat * live * (Cfg.InvertLateralG ? -1.0f : 1.0f); p[35] = c.GLon * live * (Cfg.InvertLongitudinalG ? -1.0f : 1.0f);
    p[37] = c.EngW * live;                                                      // engine speeds are rad/s: SimHub turns 780 into 7448 rpm
    p[39] = 1; p[45] = c.Tank; p[46] = 60; p[49] = c.Note1; p[50] = c.Note1 + c.Note2; p[60] = 1; p[61] = (float)(c.FinishS - c.StartS);
    p[63] = c.MaxRpm / 9.5493f; p[64] = c.IdleRpm / 9.5493f; p[65] = (float)c.GearCount;
}

void Telemetry::Send()
{
    if ((SOCKET)Sock == INVALID_SOCKET) return;
    sockaddr_in to{}; to.sin_family = AF_INET; to.sin_addr.s_addr = Address; to.sin_port = htons(Port);
    if (sendto((SOCKET)Sock, (const char*)Data, sizeof Data, 0, (const sockaddr*)&to, sizeof to) == SOCKET_ERROR) Code = WSAGetLastError();
    else { SentCount++; Code = 0; }
}

bool Telemetry::Due(double now)
{
    if (now < Next) return false;
    Next = now + 1.0 / Clampi(Cfg.TelemetryHz, 20, 500) - 0.0005; return true;
}

void Telemetry::Finish(TelemetryFrame last)
{
    last.Paused = true; Fill(last); for (int i = 0; i < 5; i++) { Send(); Sleep(10); }
}

std::string Telemetry::Error() const { int e = Code; return e == 0 ? std::string() : "socket error " + std::to_string(e); }
}
