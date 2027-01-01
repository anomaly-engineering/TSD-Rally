// The rally weekend: several stages in a row with the same car, its damage, a service in between and rival crews. And the book of results.
#pragma once
#include "Damage.h"
#include "Rewards.h"
#include "Stage.h"
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace rally
{
/// What a stage is driven under. Seed makes the road. Hour: 0 day, 1 dusk, 2 night.
struct Outing
{
    int Map = 0, Seed = 1, Weather = 0, Hour = 0;
    double Length = 0; int Controls = 0;             // metres and controls, known once the road was built
    bool Wet() const { return Weather == 1 && Map != 2; }      // on snow it snows, which changes nothing for the grip
    const char* Sky() const { return Weather == 0 ? "Dry" : Map == 2 ? "Snowfall" : "Rain"; }
    const char* Light() const { return Hour == 2 ? "Night" : Hour == 1 ? "Dusk" : "Day"; }
    const char* Ground() const;
};

/// A rival crew, all invented. Skill: points they usually lose at a control in the dry by day; the factors say where they are better (below 1) or worse.
struct Crew
{
    const char* Name; const char* Nature;
    double Skill, Wild;                              // Wild: how often a control goes badly wrong, 0 to 1
    double On[Stage::Maps]; double Rain, Dark;
    static constexpr int Many = 7; static const Crew All[Many];
    /// Points on a stage. The same every time for the same weekend, stage and number of controls.
    static double Points(int crew, int weekendSeed, int index, const Outing& at, int controls, int level);
};

/// One thing the service crew can do to the car.
struct Job { enum What { Tyres, Front, Rear, Radiator, Engine, Lights, Body, Whats } Do; const char* Name; std::string State; int Minutes; };

class RALLYCORE_API Weekend
{
public:
    static constexpr int Shortest = 3, Longest = 5, ServiceTime = 30;
    static constexpr double Again = 10, Missed = 15;       // points for starting a stage again, and for each control of a stage that is given up
    enum class Step { Drive, Standings, Service, Over };
    /// How a stage went for the player. Clean: the points on the road, before anything for restarts.
    struct Run { double Points = 0, Clean = 0, Time = 0; int Restarts = 0, Controls = 0, Spot = 0, Medal = 0; bool Retired = false; double Rivals[Crew::Many] = {}; };
    struct Row { int Crew; double Total, Last; int Place, Was; };      // Crew -1 is the player; Was: place after the stage before, 0 if there was none

    int Seed = 0, Level = 0, Kind = 0, Drive = 0;    // Kind and Drive: the vehicle, the same all weekend
    std::string Name, Blurb;
    std::vector<Outing> Stages; std::vector<Run> Done;
    Step Now = Step::Drive;
    Damage Harm;                                     // the car as it stands, or as it was when the stage began
    int Restarts = 0; bool Begun = false;            // of the stage that is being driven; Begun: past its start line
    bool Paid = false;                               // the prize was handed out

    static Weekend Plan(int seed, int stages, int level);

    int At() const { return (int)Done.size(); }      // the stage to drive next
    bool Last() const { return Done.size() >= Stages.size(); }
    /// The car is at the start of the stage again, whatever the reason. Costs points once the start line was passed.
    void Restart() { if (Begun) Restarts++; Begun = false; }
    void Finish(const Prize& p, double time, const Damage& harm);
    void Retire(int controls, double time, const Damage& harm);
    static double Retired(int controls) { return Missed * controls; }
    /// On from the standings: to the service if there is anything to do, else to the next stage.
    void Onward();
    /// What can be mended now, the most useful first.
    std::vector<Job> Jobs() const;
    static void Mend(Damage& d, Job::What what);
    /// Does the jobs, then what every crew does for free, so that any car can reach the finish.
    void Serve(const std::vector<Job::What>& jobs);
    static void Basics(Damage& d);

    std::vector<Row> Table(int after = -1) const;    // after: how many stages count, all that were driven if below 0
    int Place() const; double Total() const;
    int Purse() const { int n = 0; for (auto& r : Done) n += !r.Retired; return Pays(Place(), Level, (int)Stages.size(), n); }
    static int Pays(int place, int level, int stages, int finished);
private:
    void Close(Run r, const Damage& harm);
};

/// A finished stage that the player drove.
struct Result
{
    int Map = 0, Seed = 0, Level = 0, Weather = 0, Hour = 0, Car = 0, Style = 0, Drive = 0;
    double Points = 0, Time = 0; int Controls = 0, Spot = 0, Medal = 0;
    int64_t Date = 0;                                // seconds since 1970, UTC
    std::string Road;                                // RoadMark of the road it was driven on
    bool InWeekend = false, Gone = false;            // Gone: this version of the game builds another road from the same seed
    double Mean() const { return Controls > 0 ? Points / Controls : 1e9; }
    bool Wet() const { return Weather == 1 && Map != 2; }
    bool SameRoad(const Result& o) const { return Map == o.Map && Seed == o.Seed && Level == o.Level && Wet() == o.Wet() && Road == o.Road; }
};

/// Tells whether a seed still gives the same road.
RALLYCORE_API std::string RoadMark(const Stage& s);

/// Everything in results.json.
class RALLYCORE_API Book
{
public:
    static constexpr size_t Most = 200;
    enum class Loaded { Fine, Missing, Damaged, Unreadable };
    std::vector<Result> Recent, Bests;               // newest first; the best for each map and speed level, by points for each control
    std::unique_ptr<Weekend> Event;                  // the one in progress
    int Weekends = 0, BestPlace = 0;                 // finished so far
    /// The player's own choices, while a weekend or an old stage has put others in their place.
    struct Choices { bool Lent = false; int Weather = 0, Level = 0, Damage = 2, Car = 0, Drive = 0, Hour = 0; } Own;

    /// True if it is a new best for its map and level.
    bool Add(const Result& r);
    const Result* Best(int map, int level) const;
    /// The fewest points on exactly this road, null if it was never finished.
    const Result* ToBeat(const Result& like) const;
    /// Marks every entry of this road that no longer fits. True if there was one.
    bool Check(int map, int seed, int level, bool wet, const std::string& road);

    std::string ToJson() const;
    /// False if the text is damaged; everything is then empty.
    bool FromJson(const std::string& text);
    /// A damaged file is copied to <path>.bad. One that exists but cannot be read blocks saving.
    Loaded Load(const std::wstring& path);
    /// Writes a text made by ToJson. Safe from any thread.
    bool Write(const std::string& text);
    bool ReadOnly = false;

    Book(); ~Book();
private:
    struct Extra; std::unique_ptr<Extra> Unknown;    // fields this version does not know
    std::wstring Path; std::mutex Gate;
};
}
