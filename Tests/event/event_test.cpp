// The rally weekend, its rivals and service, and the results file. Needs no data and no game.
//   event_test <work folder>      all checks
//   event_test spread             only prints how rivals and players compare
#include "Car.h"
#include "Event.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

using namespace rally;
static int Failures = 0;
static void Report(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what); if (!ok) Failures++; }
static std::string Slurp(const std::string& p) { std::ifstream f(p, std::ios::binary); return { std::istreambuf_iterator<char>(f), {} }; }
static void Spill(const std::string& p, const std::string& t) { std::ofstream f(p, std::ios::binary); f << t; }

static Damage Wreck()
{
    Damage d; for (int i = 0; i < 3; i++) d.Crush[i] = 0.6f; d.Crush[Damage::Left] = 0.3f; for (int i = 0; i < 4; i++) { d.Corners[i].Toe = i & 1 ? -0.09f : 0.05f; d.Corners[i].Tired = 0.8f; } d.Corners[1].Hole = 1; d.Corners[1].Flat = 1; d.Leak = 1; d.Water = 0; d.Heat = 1; d.Engine = 0.55f;
    d.Lamp[0] = d.Lamp[1] = d.Glass[0] = true; d.BumperF = Damage::Part::Gone; d.BumperR = Damage::Part::Loose; d.Dents.push_back({ { 0.5f, 0.1f, -1.9f }, { 0, 0, 1 }, 0.4f, 0.7f }); d.Serial = 7; d.News.push_back("old"); return d;
}
/// A player who loses about this many points at a control, as seconds early or late.
static Prize Drive(double mean, int controls, NetRandom& r) { Prize p; p.Controls = controls; for (int i = 0; i < controls; i++) { const double q = Tsd::Score(std::sqrt(-2 * std::log(std::max(1e-9, r.NextDouble()))) * std::cos(Tau * r.NextDouble()) * mean / 0.798); p.Points += q; p.Spot += q <= 0; } return p; }
static std::string Str(const Weekend& w) { Book b; b.Event = std::make_unique<Weekend>(w); return b.ToJson(); }
static double Mean(int crew, Outing o, int level) { double t = 0; for (int s = 1; s <= 1500; s++) t += Crew::Points(crew, s, 0, o, 8, level) / 8; return t / 1500; }

static void Spread()
{
    std::printf("points for each control, dry day at the first speed level\n%-22s", ""); for (const char* n : { "gravel", "tarmac", "snow", "mixed", "desert", "mountain", "rain", "night", "expert" }) std::printf("%9s", n); std::printf("\n");
    for (int c = 0; c < Crew::Many; c++) { std::printf("%-22s", Crew::All[c].Name); for (int m : { 0, 1, 2, 3, 5, 6 }) std::printf("%9.2f", Mean(c, { m, 1, 0, 0 }, 0)); std::printf("%9.2f%9.2f%9.2f\n", Mean(c, { 0, 1, 1, 0 }, 0), Mean(c, { 0, 1, 0, 2 }, 0), Mean(c, { 0, 1, 0, 0 }, 3)); }
    for (int level : { 0, 3 }) for (double mean : { 0.5, 1.0, 1.5, 2.0, 2.5, 3.5, 5.0, 8.0 })
    {
        double place = 0; int won = 0, podium = 0, last = 0; const int many = 2000; for (int s = 1; s <= many; s++) { Weekend w = Weekend::Plan(s, 4, level); NetRandom r(s * 7 + 1); for (int i = 0; i < 4; i++) { w.Now = Weekend::Step::Drive; w.Finish(Drive(mean, 7 + s % 3, r), 300, {}); } const int p = w.Place(); place += p; won += p == 1; podium += p <= 3; last += p == 8; }
        std::printf("speed %d, a player at %.1f a control: place %.1f on average, wins %2.0f%%, first three %2.0f%%, last %2.0f%%\n", level, mean, place / many, won * 100.0 / many, podium * 100.0 / many, last * 100.0 / many);
    }
}

int main(int argc, char** argv)
{
    if (argc < 2) return 2; if (!std::strcmp(argv[1], "spread")) { Spread(); return 0; }
    {
        bool ok = true, light = true, home = true; std::set<std::string> names; int nights = 0, rains = 0; std::set<int> seeds;
        for (int s = 1; s <= 3000; s++) for (int n = 3; n <= 5; n++)
        {
            const Weekend w = Weekend::Plan(s, n, s % 4); ok &= (int)w.Stages.size() == n && !w.Name.empty() && w.Now == Weekend::Step::Drive; names.insert(w.Name); int was = 0; bool rain = false; std::map<int, int> maps;
            for (auto& o : w.Stages) { ok &= o.Map >= 0 && o.Map < Stage::Maps && o.Map != Stage::Lab && o.Seed > 0 && o.Seed < (1 << 28); light &= o.Hour >= was && o.Hour <= 2; was = o.Hour; rain |= o.Wet(); maps[o.Map]++; if (n == 4) seeds.insert(o.Seed); ok &= !(o.Map == 2 && o.Wet()); }
            nights += was == 2; rains += rain; int most = 0; for (auto& m : maps) most = std::max(most, m.second); home &= w.Name.find("Four") == 0 ? (int)maps.size() == n : most >= (n + 1) / 2;
        }
        Report(ok, "3 to 5 stages, never the haptics strip, no rain on snow"); Report(light, "it only ever gets darker"); Report(home, "most stages are in the weekend's own country, or all are different"); Report(names.size() == 6, "every kind of weekend turns up");
        std::printf("      nights at the end %.0f%%, some rain %.0f%%, different roads %d of 12000\n", nights / 90.0, rains / 90.0, (int)seeds.size()); Report(nights > 2700 && nights < 4500 && rains > 2000 && seeds.size() > 11900, "a fair share of night and rain, and new roads");
        Report(Str(Weekend::Plan(77, 4, 2)) == Str(Weekend::Plan(77, 4, 2)) && Str(Weekend::Plan(77, 4, 2)) != Str(Weekend::Plan(78, 4, 2)), "the same seed plans the same weekend");
        Report(Weekend::Plan(5, 1, 9).Stages.size() == 3 && Weekend::Plan(5, 9, -1).Stages.size() == 5 && Weekend::Plan(5, 9, 9).Level == 3, "odd choices are kept within bounds");
    }
    {
        Outing o{ 0, 1, 0, 0 }; bool same = true, sane = true; for (int c = 0; c < Crew::Many; c++) for (int s = 1; s < 300; s++) { const double p = Crew::Points(c, s, 1, o, 8, 1); same &= p == Crew::Points(c, s, 1, o, 8, 1); sane &= p >= 0 && p <= Weekend::Retired(8) && std::abs(p * 10 - std::round(p * 10)) < 1e-6; }
        Report(same && sane, "rivals do the same every time, in tenths of a point, and stay below giving up");
        const Outing gravel{ 0, 1, 0, 0 }, snow{ 2, 1, 0, 0 }, rain{ 0, 1, 1, 0 }, night{ 0, 1, 0, 2 }, sand{ 5, 1, 0, 0 }, tarmac{ 1, 1, 0, 0 }; bool snowy = true; for (int c = 0; c < Crew::Many; c++) if (c != 2) snowy &= Mean(c, snow, 0) > Mean(2, snow, 0);
        Report(snowy, "the snow crew is the best on snow"); Report(Mean(3, rain, 0) > 1.8 * Mean(3, gravel, 0), "one hates the rain"); Report(Mean(4, night, 0) < 0.6 * Mean(4, gravel, 0), "one is strong at night"); Report(Mean(5, sand, 0) < 0.7 * Mean(5, gravel, 0) && Mean(6, tarmac, 0) < 0.6 * Mean(6, gravel, 0), "one likes sand, one likes tarmac");
        auto away = [&](int c) { double a = 0, b = 0; for (int s = 1; s < 1500; s++) { const double p = Crew::Points(c, s, 0, gravel, 8, 0); a += p; b += p * p; } a /= 1499; return std::sqrt(b / 1499 - a * a) / a; }; Report(away(1) > 1.5 * away(0), "the wild crew varies far more than the steady one"); Report(Mean(0, gravel, 3) > 1.15 * Mean(0, gravel, 0), "faster averages cost everyone points");
        auto place = [](double mean, int level) { double t = 0; for (int s = 1; s <= 800; s++) { Weekend w = Weekend::Plan(s, 4, level); NetRandom r(s * 7 + 1); for (int i = 0; i < 4; i++) { w.Now = Weekend::Step::Drive; w.Finish(Drive(mean, 8, r), 300, {}); } t += w.Place(); } return t / 800; };
        for (int level : { 0, 3 }) Report(place(2.3, level) > 2.6 && place(2.3, level) < 6.2 && place(0.8, level) < 1.9 && place(6, level) > 7.5, level ? "the same at the highest speed level" : "a silver driver ends up in the middle, a very good one can win, a poor one is last");
    }
    {
        Weekend w = Weekend::Plan(4, 3, 1); w.Harm.Mode = Damage::Real; w.Restart(); Report(w.Restarts == 0, "starting again before the start line is free"); w.Begun = true; w.Restart(); Report(w.Restarts == 1 && !w.Begun, "after it, it counts"); w.Restart(); Report(w.Restarts == 1, "but only once for each start");
        Prize p; p.Points = 12.3; p.Controls = 8; p.Spot = 2; p.Medal = 2; w.Begun = true; w.Finish(p, 400, Wreck()); Report(w.Done.size() == 1 && std::abs(w.Done[0].Points - 22.3) < 1e-9 && w.Done[0].Clean == 12.3 && w.Now == Weekend::Step::Standings && w.Restarts == 0 && !w.Begun, "a stage is booked with its restarts"); Report(w.Harm.Leak == 1 && w.Harm.Engine > 0.5f && w.Harm.Mode == Damage::Real && w.Harm.News.empty(), "the damage carries over");
        const int had = (int)w.Done.size(); w.Finish(p, 400, {}); Report((int)w.Done.size() == had && w.Harm.Leak == 1, "a stage is booked only once");
        w.Onward(); Report(w.Now == Weekend::Step::Service, "a broken car goes to the service"); const auto jobs = w.Jobs(); int all = 0, most = 0; for (auto& j : jobs) { all += j.Minutes; most = std::max(most, j.Minutes); std::printf("      %-32s %-28s %2d min\n", j.Name, j.State.c_str(), j.Minutes); } Report(jobs.size() == 7 && all > 2 * Weekend::ServiceTime && most <= Weekend::ServiceTime, "a wreck needs choices, but any single job fits");
        Weekend q = w; q.Serve({ Job::Radiator, Job::Engine }); Report(q.Now == Weekend::Step::Drive && q.Harm.Leak == 0 && q.Harm.Engine > 0.24f && q.Harm.Engine <= 0.25f, "what does not fit in the time is not done"); Report(q.Harm.Crush[1] == 0.6f && q.Harm.Lamp[0] && q.Harm.Corners[0].Tired == 0.45f && q.Harm.Corners[1].Toe == -0.025f && q.Harm.Corners[1].Hole == 0 && q.Harm.Water == 1 && q.Harm.Serial != w.Harm.Serial, "the rest stays broken, but good enough to drive on");
        Weekend clean = w; clean.Harm = Damage(); clean.Now = Weekend::Step::Standings; clean.Onward(); Report(clean.Now == Weekend::Step::Drive, "a whole car needs no service"); Weekend off = w; off.Harm.Mode = Damage::Off; Report(off.Jobs().empty(), "nor one that cannot be damaged"); Weekend look = w; look.Harm.Mode = Damage::Looks; Report(look.Jobs().size() == 2, "with damage for looks only the lights and the body can be mended");
        Damage d = Wreck(); for (int i = 0; i < Job::Whats; i++) Weekend::Mend(d, (Job::What)i); Report(d.Total() == 0 && d.Dents.empty() && !d.Lamp[0] && !d.Glass[0] && d.Power() == 1, "all jobs together make it as new");
        q.Retire(9, 100, Wreck()); Report(q.Done[1].Retired && q.Done[1].Points == 135 && q.Done[1].Controls == 9, "giving up a stage costs 15 points a control"); Weekend bad = q; bad.Onward(); bad.Serve({}); p.Points = 400; bad.Begun = true; bad.Finish(p, 999, {}); Report(bad.Done[2].Points == 120 && bad.Now == Weekend::Step::Over, "and finishing never costs more than that");
        const auto t = bad.Table(); bool order = t.size() == 8; for (size_t i = 1; i < t.size(); i++) order &= t[i].Total >= t[i - 1].Total && t[i].Place == (int)i + 1 && t[i].Was >= 1; Report(order && bad.Table(1)[0].Was == 0, "the standings are in order and know the places before"); double sum = 0; for (auto& r : bad.Done) sum += r.Points; Report(std::abs(bad.Total() - sum) < 0.051, "the total adds up");
        Report(Weekend::Pays(1, 0, 4, 4) == 900 && Weekend::Pays(1, 3, 5, 5) > Weekend::Pays(1, 0, 3, 3) && Weekend::Pays(8, 0, 3, 0) == 0 && Weekend::Pays(8, 0, 3, 3) < 100 && Weekend::Pays(2, 1, 4, 2) * 2 <= Weekend::Pays(2, 1, 4, 4) + 5 && Weekend::Pays(0, 0, 4, 4) == 0, "prizes: by place, length and speed, less for stages that were given up, none for only giving up");
    }
    {
        // The crew's free repairs must be enough for the auto-driver to reach the finish, in every vehicle and at the highest speed.
        Damage d = Wreck(); d.Mode = Damage::Real; Weekend::Basics(d); auto st = Stage::Make(0, 101, 3); bool ok = true;
        for (int kind = 0; kind < 5; kind++) { Car car(*st, kind); car.Harm = d; Tsd tsd(*st); Tsd::Pass p; float steer = 0, stuck = 0; double t = 0; int resets = 0; while (t < 900 && car.S < st->FinishS) { car.Step(0.001f, AutoDriver::Drive(car, Tsd::Skill(3), steer, 0.001f, tsd.Cap(car.S))); car.Hits.clear(); car.Harm.News.clear(); if (car.S > st->StartS) t += 0.001; tsd.Step(car.S, t, p); stuck = car.V.Length() < 1 || car.Up.Y < 0.3f || std::abs(car.D) > st->HW[(int)car.S] + 4 ? stuck + 0.001f : 0; if (stuck > 3) { stuck = steer = 0; car.Reset(car.S + 3); resets++; } }
            std::printf("      vehicle %d after the free repairs: %.0f s, %.1f points at %d controls, put back %d times\n", kind, t, tsd.Points(), (int)tsd.Passed.size(), resets); ok &= car.S >= st->FinishS && tsd.Points() < Weekend::Retired((int)st->Controls.size()); }
        Report(ok, "a wreck with only the free repairs still finishes, for less than giving up"); Report(RoadMark(*st) == RoadMark(*Stage::Make(0, 101, 3)) && RoadMark(*st) != RoadMark(*Stage::Make(0, 102, 3)) && RoadMark(*st) != RoadMark(*Stage::Make(0, 101, 2)) && RoadMark(*st) != RoadMark(*Stage::Make(0, 101, 3, true)), "the road's mark is the same for the same road only");
    }
    {
        Book b; auto run = [](int map, int level, double points, int controls, int seed) { Result r; r.Map = map; r.Level = level; r.Points = points; r.Controls = controls; r.Seed = seed; r.Road = "a"; r.Date = 1700000000LL + seed; return r; };
        Report(b.Add(run(0, 0, 16, 8, 1)) && b.Best(0, 0)->Seed == 1 && !b.Best(0, 1), "a first result is a best"); Report(!b.Add(run(0, 0, 15, 6, 2)) && b.Add(run(0, 0, 17, 10, 3)) && b.Best(0, 0)->Seed == 3, "bests go by points for each control"); Report(b.Add(run(0, 1, 50, 8, 4)) && b.Bests.size() == 2, "each speed has its own");
        b.Add(run(0, 0, 12.5, 6, 2)); for (int i = 0; i < 300; i++) b.Add(run(1, 2, 90, 6, 1000 + i)); Report(b.Recent.size() == Book::Most && b.Recent[0].Seed == 1299 && b.Best(0, 0) && b.Best(0, 1), "200 recent ones, and the bests stay");
        Book c; c.Add(run(0, 0, 15, 6, 2)); c.Add(run(0, 0, 9, 6, 2)); c.Add(run(0, 0, 11, 6, 2)); Report(c.ToBeat(run(0, 0, 0, 6, 2))->Points == 9 && !c.ToBeat(run(0, 1, 0, 6, 2)) && !c.ToBeat(run(0, 0, 0, 6, 5)), "the result to beat is the best on that very road"); Result other = run(0, 0, 0, 6, 2); other.Road = "b"; Report(!c.ToBeat(other), "and never one from another road");
        Report(c.Check(0, 2, 0, false, "b") && c.Recent[0].Gone && c.Bests[0].Gone && !c.Check(0, 2, 0, false, "b") && !c.Check(0, 3, 0, false, "b"), "a road that changed is marked");
    }
    {
        const std::string path = std::string(argv[1]) + "/results.json"; const std::wstring wide(path.begin(), path.end()); for (const char* e : { "", ".bad", ".tmp" }) std::remove((path + e).c_str());
        Book b; Report(b.Load(wide) == Book::Loaded::Missing && b.Recent.empty() && !b.Event, "no file yet"); Weekend w = Weekend::Plan(9, 4, 2); w.Kind = 3; w.Drive = 2; w.Harm.Mode = Damage::Real; w.Begun = true; w.Restart(); Prize p; p.Points = 7.7; p.Controls = 8; w.Finish(p, 321.5, Wreck()); w.Onward(); b.Event = std::make_unique<Weekend>(w); b.Own = { true, 1, 2, 1, 4, 1, 2 }; Result r; r.Map = 6; r.Seed = 42; r.Points = 7.7; r.Controls = 8; r.Time = 321.5; r.Road = "x\"y"; r.Date = 1798761600; b.Add(r);
        Report(b.Write(b.ToJson()), "written"); Book c; Report(c.Load(wide) == Book::Loaded::Fine && c.ToJson() == b.ToJson(), "comes back the same"); Report(c.Event && c.Event->Now == Weekend::Step::Service && c.Event->Kind == 3 && c.Event->Harm.Dents.size() == 1 && c.Event->Harm.BumperF == Damage::Part::Gone && c.Event->Harm.Corners[1].Toe == -0.09f && c.Event->Done[0].Rivals[3] == w.Done[0].Rivals[3] && c.Event->Table()[2].Crew == w.Table()[2].Crew, "a weekend goes on with its damage and standings"); Report(c.Own.Lent && c.Own.Car == 4 && c.Recent[0].Date == 1798761600, "and the player's own choices");
        std::string text = Slurp(path); text.insert(text.rfind('}'), ", \"Later\": { \"a\": [1, 2.50] }"); const size_t at = text.find("\"Seed\""); text.insert(at, "\"New\": null, "); Spill(path, text); Book d; Report(d.Load(wide) == Book::Loaded::Fine && d.Recent.size() == 1 && d.ToJson().find("\"Later\"") != std::string::npos && d.ToJson().find("2.50") != std::string::npos, "unknown fields do no harm and are kept");
        bool held = true; for (size_t cut : { text.size() / 2, text.size() - 3, (size_t)5, (size_t)0 }) { const std::string half = text.substr(0, cut); Spill(path, half); std::remove((path + ".bad").c_str()); Book e; held &= e.Load(wide) == Book::Loaded::Damaged && e.Recent.empty() && !e.Event && Slurp(path + ".bad") == half && e.Write(e.ToJson()); } Report(held, "a damaged file is set aside and a fresh one starts"); Book e; Report(!e.FromJson("{\"Recent\": 5}") && !e.FromJson("{\"Recent\": [{\"Map\": \"x\"}]}") && !e.FromJson("[]") && e.FromJson("{}"), "wrong types are damage");
        Report(e.FromJson("{\"Recent\": [{\"Map\": 4, \"Seed\": 1, \"Controls\": 5}, {\"Map\": 99, \"Seed\": 1, \"Controls\": 5}, {\"Map\": 1, \"Seed\": 1, \"Controls\": 5, \"Car\": 77}], \"Weekend\": {\"Stages\": []}}") && e.Recent.size() == 1 && e.Recent[0].Car == 4 && !e.Event, "impossible entries are left out");
        b.Write(b.ToJson()); const std::string before = Slurp(path); HANDLE h = CreateFileW(wide.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr); Book f; const bool shut = f.Load(wide) == Book::Loaded::Unreadable; CloseHandle(h); Report(shut && !f.Write(f.ToJson()) && Slurp(path) == before, "a file that cannot be read is never overwritten"); Report(!std::ifstream(path + ".tmp").good(), "nothing is left behind");
    }
    std::printf("%s\n", Failures ? "FAILED" : "all fine"); return Failures ? 1 : 0;
}
