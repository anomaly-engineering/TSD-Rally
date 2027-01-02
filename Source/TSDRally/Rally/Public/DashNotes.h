// The next two pace notes and the time-trial state, packed into spare numbers of the telemetry packet for the cat dashboard on the wheel.
#pragma once
#include "Stage.h"
#include <cstdlib>

namespace rally
{
struct DashNotes
{
    static constexpr int Mark = 1 << 22;      // always set, so a real DiRT Rally 2.0 sector time is never taken for a note
    enum Kind { None = 0, Bend = 1, Jump = 29, Sand = 30, Ice = 33, Mixed = 36, Onto = 45, Finish = 48, Average = 49, Other = 127 };

    /// What a note is, as one number below 128.
    static int KindOf(const Note& n)
    {
        const std::string& t = n.Text; auto Has = [&t](const char* w) { return t.find(w) != std::string::npos; };
        auto Road = [&t](size_t at) { return t.compare(at, 6, "GRAVEL") == 0 ? 0 : t.compare(at, 6, "TARMAC") == 0 ? 1 : 2; };
        if (n.Dir != 0) return Bend + (n.Dir > 0 ? 14 : 0) + (Has(" LONG") ? 7 : 0) + (Has("HAIRPIN") ? 6 : Clampi(n.Severity, 1, 6) - 1);
        const int side = Has(" LEFT") ? 1 : Has(" RIGHT") ? 2 : 0;
        if (t == "JUMP") return Jump;
        if (t.rfind("SAND", 0) == 0) return Sand + side;
        if (t.rfind("ICE", 0) == 0) return Ice + side;
        if (const size_t a = t.find(" AND "); t.rfind("MIXED ", 0) == 0 && a != std::string::npos) return Mixed + Road(6) * 3 + Road(a + 5);
        if (t.rfind("ONTO ", 0) == 0) return Onto + Road(5);
        if (t.rfind("AVERAGE ", 0) == 0) return Average + Clampi((std::atoi(t.c_str() + 8) - 30) / 5, 0, 26);
        return Other;
    }

    /// A whole number below 2^23, which a float holds exactly: mark, place in metres (14 bits), said in one breath with the note before it, kind.
    static float Pack(double s, bool joined, int kind) { return (float)(Mark | (((int)std::nearbyint(s) & 16383) << 8) | (joined ? 128 : 0) | kind); }

    /// The next note and the one after it, as the picture at the top of the screen picks them. Notes said in one call are joined by the same rule as CoDriver::Plan.
    static void Next(const std::vector<Note>& notes, double finishS, double s, float& first, float& second)
    {
        float* to[] = { &first, &second }; int found = 0; double end = -1e9; int run = 0;
        for (const Note& n : notes)
        {
            if (n.S >= finishS) break;
            const bool joined = run > 0 && run < 3 && n.S - end < 30; run = joined ? run + 1 : 1; end = joined ? std::max(end, std::max(n.S, n.End)) : std::max(n.S, n.End);
            if (n.S <= s - 3) continue;
            *to[found] = Pack(n.S, joined, KindOf(n)); if (++found == 2) return;
        }
        if (s < finishS) *to[found++] = Pack(finishS, false, Finish);
        while (found < 2) *to[found++] = Pack(0, false, None);
    }

    /// Litres "in the tank": 30 and a bit. The bit holds the average to keep and how late the car is, in tenths of a second. Exactly 30 when nothing is timed. 3 more when the player reads miles.
    static float Tank(bool timed, int kmh, double late, bool miles = false) { return (float)(30 + (miles ? 3 : 0) + (timed ? (Clampi(kmh, 1, 250) * 1000 + Clampi((int)std::nearbyint(late * 10) + 500, 0, 999)) * 1e-5 : 0)); }
};
}
