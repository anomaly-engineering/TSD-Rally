// What a finished stage pays. Credits only buy looks, so nothing here may ever change how a car drives.
#pragma once
#include "Stage.h"
#include <algorithm>
#include <cmath>

namespace rally
{
struct Prize
{
    enum Reason { Paid, AutoDriven, Skipped };
    int Finish = 0, OnTime = 0, Bonus = 0, Extra = 0, Total = 0;   // for arriving, for the controls, for the medal, for a harder run
    int Medal = 0;                                                 // 0 none, 1 bronze, 2 silver, 3 gold
    int Controls = 0, Spot = 0;                                    // controls passed, and how many of them without a point
    double Points = 0;
    Reason Why = Paid;
};

/// score: a stage that was just finished. count: also pay runs that were not driven by the player, for tests.
inline Prize Reward(const Tsd& score, int level, bool wet, bool count = false)
{
    Prize p; p.Points = score.Points(); p.Controls = (int)score.Passed.size(); double each = 0;
    for (const auto& c : score.Passed) { if (c.Points <= 0) p.Spot++; each += std::max(0.0, 30 - 6 * c.Points); }
    if (!count && score.Auto) { p.Why = Prize::AutoDriven; return p; }
    if (!count && score.Practice) { p.Why = Prize::Skipped; return p; }
    if (!p.Controls) return p;
    const double mean = p.Points / p.Controls; p.Medal = mean <= 1 ? 3 : mean <= 2.5 ? 2 : mean <= 5 ? 1 : 0;
    static const int bonus[] = { 0, 25, 75, 150 }; static const double harder[] = { 0, .15, .30, .50 };
    auto five = [](double v) { return (int)std::lround(v / 5) * 5; };
    p.Finish = 100; p.OnTime = five(each); p.Bonus = bonus[p.Medal];
    p.Extra = five((p.Finish + p.OnTime + p.Bonus) * (harder[Clampi(level, 0, 3)] + (wet ? .10 : 0)));
    p.Total = p.Finish + p.OnTime + p.Bonus + p.Extra; return p;
}
}
