#include "../Public/Event.h"
#include "Json.h"
#include <charconv>
#include <cstdio>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace rally
{
// ---- the plan

const char* Outing::Ground() const
{
    static const char* const names[Stage::Maps] = { "Gravel", "Tarmac", "Snow and ice", "Mixed", "Smooth", "Gravel and sand", "Tarmac, then gravel" };
    return names[Clampi(Map, 0, Stage::Maps - 1)];
}

/// What a weekend is made of. Home: the country of most stages; Away: where the others can be. Rain: how likely it is at all.
struct Theme { const char* Name; const char* Blurb; std::vector<int> Home, Away; double Rain; };
static const std::vector<Theme>& Themes()
{
    static const std::vector<Theme> all = {
        { "Pinewood Rally", "Mostly forest gravel: loose, narrow and never straight for long.", { 0 }, { 3, 6, 1 }, 0.50 },
        { "Frostlight Rally", "Snow and ice nearly all the way. Brake early and stay gentle.", { 2 }, { 6, 3 }, 0.55 },
        { "Silver Coast Rally", "Mostly tarmac: a lot of grip, until the rain comes.", { 1 }, { 6, 0, 3 }, 0.55 },
        { "Red Mesa Rally", "Desert roads: wide and fast, with blown sand across them.", { 5 }, { 3, 0 }, 0.12 },
        { "High Passes Rally", "Up into the mountains, from tarmac to gravel.", { 6 }, { 1, 0, 2 }, 0.40 },
        { "Four Seasons Rally", "Something different on every stage.", { 0, 1, 2, 3, 5, 6 }, {}, 0.45 } };
    return all;
}

/// Mixes numbers into a seed for the random generator.
static int Blend(int a, int b, int c) { uint32_t h = 2166136261u; for (uint32_t v : { (uint32_t)a, (uint32_t)b, (uint32_t)c }) { h ^= v + 0x9E3779B9u + (h << 6) + (h >> 2); h *= 16777619u; h ^= h >> 15; } return (int)(h & 0x3FFFFFFF); }

Weekend Weekend::Plan(int seed, int stages, int level)
{
    Weekend w; w.Seed = seed; w.Level = Clampi(level, 0, Tsd::Levels - 1); const int n = Clampi(stages, Shortest, Longest);
    NetRandom kind(Blend(seed, 1, 0)), r(Blend(seed, 2, n)); const Theme& t = Themes()[kind.Next((int)Themes().size())]; w.Name = t.Name; w.Blurb = t.Blurb;
    std::vector<int> maps(n, t.Home[0]);
    if (t.Away.empty()) { std::vector<int> all = t.Home; r.Shuffle(all); for (int i = 0; i < n; i++) maps[i] = all[i]; }
    else
    {
        // It starts and ends at home; one stage in the middle is somewhere else, two in the longest.
        std::vector<int> away = t.Away, mid; r.Shuffle(away); for (int i = 1; i < n - 1; i++) mid.push_back(i); r.Shuffle(mid);
        for (int i = 0; i < (n >= 5 ? 2 : 1); i++) maps[mid[i]] = away[i];
    }
    // Rain comes in once and stays for a while. The light only ever fades: a weekend may end at dusk or at night.
    const bool rain = r.NextDouble() < t.Rain; const int from = r.Next(n), to = from + 1 + r.Next(2); const double late = r.NextDouble();
    for (int i = 0; i < n; i++)
    {
        Outing o; o.Map = maps[i]; o.Seed = 1 + Blend(seed, 100 + i, n) % ((1 << 28) - 2); o.Weather = rain && i >= from && i < to;
        const int left = n - 1 - i; o.Hour = late < 0.30 ? 0 : late < 0.60 ? left == 0 : left == 0 ? 2 : left == 1 ? 1 : 0; w.Stages.push_back(o);
    }
    return w;
}

// ---- the rivals

//                                                                                                              gravel tarmac snow  mixed  lab  desert mountain   rain  dark
const Crew Crew::All[Crew::Many] = {
    { "Varnholt / Meddes", "Never the quickest, never in a ditch.",                          1.55, 0.005, { 1.00, 1.00, 1.05, 1.00, 1, 1.00, 1.00 }, 1.05, 1.05 },
    { "Quenti / Larrisk", "Very sharp on a good day. Not every day is good.",                 0.85, 0.095, { 1.00, 0.95, 1.20, 1.00, 1, 0.95, 1.05 }, 1.25, 1.20 },
    { "Kettunvik / Osmo", "Grew up on frozen lakes. Nobody is better on snow.",               2.45, 0.015, { 0.95, 1.20, 0.42, 0.95, 1, 1.20, 1.00 }, 1.00, 0.90 },
    { "Brezelin / Corvay", "Strong in the dry, and hates the rain.",                          1.60, 0.020, { 1.00, 0.90, 1.25, 1.00, 1, 0.95, 1.00 }, 2.30, 1.05 },
    { "Osheko / Farrowin", "Wakes up when the lamps go on.",                                  2.50, 0.015, { 1.00, 1.00, 1.00, 1.00, 1, 1.00, 1.00 }, 1.00, 0.45 },
    { "Pellowby / Hatchet", "Loves loose ground, and sand most of all.",                      2.90, 0.025, { 0.75, 1.30, 1.00, 0.90, 1, 0.45, 0.95 }, 1.10, 1.15 },
    { "Montrask / Dunnivar", "Neat on tarmac and high roads, lost on the rest.",              4.40, 0.020, { 1.10, 0.42, 1.25, 1.00, 1, 1.15, 0.50 }, 1.00, 1.10 } };

double Crew::Points(int crew, int weekendSeed, int index, const Outing& at, int controls, int level)
{
    static const double harder[Tsd::Levels] = { 1, 1.06, 1.13, 1.22 }; const Crew& c = All[Clampi(crew, 0, Many - 1)];
    NetRandom form(Blend(weekendSeed, 7000, crew)), r(Blend(weekendSeed, 8000 + index, crew));
    // A weekend has its own form, and a stage its own day. Dusk counts for half.
    const double day = (0.85 + 0.30 * form.NextDouble()) * (0.85 + 0.30 * r.NextDouble()), dark = 1 + (c.Dark - 1) * (at.Hour == 2 ? 1 : at.Hour == 1 ? 0.5 : 0);
    const double mean = c.Skill * c.On[Clampi(at.Map, 0, Stage::Maps - 1)] * (at.Wet() ? c.Rain : 1) * dark * harder[Clampi(level, 0, Tsd::Levels - 1)] * day; double sum = 0;
    for (int i = 0; i < controls; i++)
    {
        // Seconds early or late at a control spread like a bell; its mean distance from zero is .8 of the spread. Scored as the player is.
        const double a = std::max(1e-9, r.NextDouble()), b = r.NextDouble(), slip = r.NextDouble(), size = r.NextDouble(); double late = std::sqrt(-2 * std::log(a)) * std::cos(Tau * b) * mean / 0.798;
        if (slip < c.Wild * (at.Wet() ? 1.4 : 1)) late = std::abs(late) + 6 + 14 * size; sum += Tsd::Score(late);
    }
    return std::min(sum, Weekend::Retired(controls));
}

// ---- driving it

void Weekend::Close(Run r, const Damage& harm)
{
    if (Last() || Now != Step::Drive) return; Outing& o = Stages[Done.size()]; if (r.Controls > 0) o.Controls = r.Controls;
    for (int i = 0; i < Crew::Many; i++) r.Rivals[i] = Crew::Points(i, Seed, (int)Done.size(), o, r.Controls, Level);
    Done.push_back(r); const int mode = Harm.Mode; Harm = harm; Harm.Mode = mode; Harm.News.clear(); Restarts = 0; Begun = false; Now = Last() ? Step::Over : Step::Standings;
}
void Weekend::Finish(const Prize& p, double time, const Damage& harm)
{
    Run r; r.Clean = p.Points; r.Controls = p.Controls; r.Spot = p.Spot; r.Medal = p.Medal; r.Time = time; r.Restarts = Restarts;
    // Going on is never worse than giving up.
    r.Points = std::min(p.Points + Again * Restarts, Retired(p.Controls)); Close(r, harm);
}
void Weekend::Retire(int controls, double time, const Damage& harm) { Run r; r.Retired = true; r.Controls = controls; r.Time = time; r.Restarts = Restarts; r.Points = r.Clean = Retired(controls); Close(r, harm); }

void Weekend::Onward()
{
    if (Now == Step::Standings) { if (Jobs().empty()) { Basics(Harm); Now = Step::Drive; } else Now = Step::Service; }
}

// ---- the service

static float Bent(const Damage::Corner& c) { return std::max(std::abs(c.Toe) / 0.09f, c.Tired / 0.8f); }

std::vector<Job> Weekend::Jobs() const
{
    std::vector<Job> l; const Damage& d = Harm; if (d.Mode == Damage::Off) return l; auto add = [&l](Job::What what, const char* name, std::string state, double minutes) { l.push_back({ what, name, std::move(state), (int)std::ceil(minutes) }); };
    auto bad = [](float q) { return q > 0.66f ? "badly bent" : q > 0.33f ? "bent" : "a little out of line"; };
    if (d.Mode == Damage::Real)
    {
        int flat = 0; for (auto& c : d.Corners) flat += c.Hole > 0 || c.Flat > 0.02f; if (flat) add(Job::Tyres, "Tyres", flat == 1 ? "1 puncture" : std::to_string(flat) + " punctures", 2 + 3 * flat);
        const float f = std::max(Bent(d.Corners[0]), Bent(d.Corners[1])), r = std::max(Bent(d.Corners[2]), Bent(d.Corners[3]));
        if (f > 0.04f) add(Job::Front, "Steering and front suspension", bad(f), 4 + 12 * f);
        if (d.Leak > 0) add(Job::Radiator, "Radiator", d.Leak > 0.5f ? "leaking fast" : "leaking", 5 + 10 * d.Leak);
        if (d.Engine > 0.01f) { char b[48]; std::snprintf(b, sizeof b, "%.0f%% of its power lost", std::max(1.0f, d.Engine * 100)); add(Job::Engine, "Engine", b, 8 + 30 * d.Engine); }
        if (r > 0.04f) add(Job::Rear, "Rear suspension", bad(r), 4 + 12 * r);
    }
    int lamps = 0; for (bool b : d.Lamp) lamps += b; if (lamps) add(Job::Lights, "Lights", lamps == 1 ? "1 broken" : std::to_string(lamps) + " broken", 2 * lamps);
    float crush = 0; for (float q : d.Crush) crush += q; int glass = 0; for (bool b : d.Glass) glass += b; const bool loose = d.BumperF != Damage::Part::Whole || d.BumperR != Damage::Part::Whole;
    if (crush > 0.01f || glass || loose || !d.Dents.empty()) add(Job::Body, "Bodywork and glass", crush > 0.9f ? "crumpled" : loose ? "a bumper is off or hanging" : glass ? "broken glass" : "dents", 4 + 16 * std::min(1.0f, crush / 1.5f) + glass);
    return l;
}

void Weekend::Mend(Damage& d, Job::What what)
{
    d.Serial++;
    switch (what)
    {
    case Job::Tyres: for (auto& c : d.Corners) c.Hole = c.Flat = 0; break;
    case Job::Front: for (int i = 0; i < 2; i++) d.Corners[i].Toe = d.Corners[i].Tired = 0; break;
    case Job::Rear: for (int i = 2; i < 4; i++) d.Corners[i].Toe = d.Corners[i].Tired = 0; break;
    case Job::Radiator: d.Leak = 0; d.Water = 1; d.Heat = 0.5f; break;
    case Job::Engine: d.Engine = 0; break;
    case Job::Lights: for (bool& b : d.Lamp) b = false; break;
    case Job::Body: for (float& q : d.Crush) q = 0; for (bool& b : d.Glass) b = false; d.BumperF = d.BumperR = Damage::Part::Whole; d.Dents.clear(); break;
    default: break;
    }
}
/// The worst is made good enough to drive on: an old tyre for a flat one, water, a patch on the radiator, and arms knocked nearly straight.
void Weekend::Basics(Damage& d)
{
    for (auto& c : d.Corners) { if (c.Hole > 0 || c.Flat > 0) { c.Hole = 0; c.Flat = std::min(c.Flat, 0.30f); } c.Toe = Clampf(c.Toe, -0.025f, 0.025f); c.Tired = std::min(c.Tired, 0.45f); }
    d.Leak = std::min(d.Leak, 0.15f); d.Engine = std::min(d.Engine, 0.25f); d.Water = 1; d.Heat = 0.5f; d.News.clear();
}
void Weekend::Serve(const std::vector<Job::What>& jobs)
{
    if (Now != Step::Service) return; int left = ServiceTime;
    for (const Job& j : Jobs()) if (std::find(jobs.begin(), jobs.end(), j.Do) != jobs.end() && j.Minutes <= left) { left -= j.Minutes; Mend(Harm, j.Do); }
    Basics(Harm); Now = Step::Drive;
}

// ---- the standings

std::vector<Weekend::Row> Weekend::Table(int after) const
{
    const int n = after < 0 ? (int)Done.size() : std::min(after, (int)Done.size()); std::vector<Row> l;
    for (int c = -1; c < Crew::Many; c++) { Row r{ c, 0, 0, 0, 0 }; for (int i = 0; i < n; i++) { r.Last = c < 0 ? Done[i].Points : Done[i].Rivals[c]; r.Total += r.Last; } r.Total = std::round(r.Total * 10) / 10; l.push_back(r); }
    std::stable_sort(l.begin(), l.end(), [](const Row& a, const Row& b) { return a.Total < b.Total; });      // level on points: the player first
    for (size_t i = 0; i < l.size(); i++) l[i].Place = (int)i + 1;
    if (n > 1) for (const Row& w : Table(n - 1)) for (Row& r : l) if (r.Crew == w.Crew) r.Was = w.Place;
    return l;
}
int Weekend::Place() const { for (const Row& r : Table()) if (r.Crew < 0) return r.Place; return 0; }
double Weekend::Total() const { double t = 0; for (auto& r : Done) t += r.Points; return std::round(t * 10) / 10; }
/// A good place is worth about two good stages. Each stage that was given up takes its share away.
int Weekend::Pays(int place, int level, int stages, int finished)
{
    static const int pays[Crew::Many + 1] = { 900, 600, 450, 300, 225, 150, 100, 75 }; static const double harder[] = { 1, 1.15, 1.30, 1.50 };
    if (place < 1 || place > Crew::Many + 1 || finished <= 0) return 0; return (int)std::lround(pays[place - 1] * (stages / 4.0) * harder[Clampi(level, 0, 3)] * finished / stages / 5) * 5;
}

// ---- results

std::string RoadMark(const Stage& s)
{
    uint32_t h = 2166136261u; auto mix = [&h](double v) { h ^= (uint32_t)(int64_t)std::llround(v); h *= 16777619u; };
    for (auto& c : s.Casts) { mix(c.S / 5); mix(c.Kmh); } for (double c : s.Controls) mix(c / 5); for (int i = 0; i < s.N; i += 400) { mix(s.X[i] / 5); mix(s.Z[i] / 5); mix(s.Y[i] / 2); }
    char b[64]; std::snprintf(b, sizeof b, "%.0f-%d-%08x", s.FinishS, (int)s.Controls.size(), h); return b;
}

bool Book::Add(const Result& r)
{
    Recent.insert(Recent.begin(), r); if (Recent.size() > Most) Recent.resize(Most);
    for (Result& b : Bests) if (b.Map == r.Map && b.Level == r.Level) { if (r.Mean() > b.Mean() || (r.Mean() == b.Mean() && r.Controls <= b.Controls)) return false; b = r; return true; }
    Bests.push_back(r); std::stable_sort(Bests.begin(), Bests.end(), [](const Result& a, const Result& b) { return a.Map != b.Map ? a.Map < b.Map : a.Level < b.Level; }); return true;
}
const Result* Book::Best(int map, int level) const { for (auto& b : Bests) if (b.Map == map && b.Level == level) return &b; return nullptr; }
const Result* Book::ToBeat(const Result& like) const
{
    const Result* top = nullptr; for (const auto* l : { &Recent, &Bests }) for (const Result& r : *l) if (r.SameRoad(like) && (!top || r.Points < top->Points)) top = &r; return top;
}
bool Book::Check(int map, int seed, int level, bool wet, const std::string& road)
{
    bool any = false; for (auto* l : { &Recent, &Bests }) for (Result& r : *l) if (r.Map == map && r.Seed == seed && r.Level == level && r.Wet() == wet) { const bool gone = r.Road != road; if (gone != r.Gone) any = true; r.Gone = gone; } return any;
}

// ---- the file

using namespace settingsjson;
struct Book::Extra { Node Root; };
Book::Book() : Unknown(std::make_unique<Extra>()) {}
Book::~Book() = default;

namespace
{
Node Make(Kind k) { Node n; n.Type = k; return n; }
Node Of(double v) { Node n = Make(Kind::Number); char b[40]; if (!std::isfinite(v)) v = 0; auto r = std::to_chars(b, b + sizeof b, v); n.Text.assign(b, r.ptr); return n; }
Node Of(float v) { Node n = Make(Kind::Number); char b[40]; if (!std::isfinite(v)) v = 0; auto r = std::to_chars(b, b + sizeof b, v); n.Text.assign(b, r.ptr); return n; }
Node Of(int64_t v) { Node n = Make(Kind::Number); n.Text = std::to_string(v); return n; }
Node Of(int v) { return Of((int64_t)v); }
Node Of(bool v) { return Make(v ? Kind::True : Kind::False); }
Node Of(const std::string& v) { Node n = Make(Kind::String); n.Text = v; return n; }

bool To(const Node& n, bool& v) { if (n.Type != Kind::True && n.Type != Kind::False) return false; v = n.Type == Kind::True; return true; }
bool To(const Node& n, std::string& v) { if (n.Type != Kind::String) return false; v = n.Text; return true; }
template <class T> bool To(const Node& n, T& v) { if (n.Type != Kind::Number) return false; const char *a = n.Text.data(), *b = a + n.Text.size(); auto r = std::from_chars(a, b, v); if constexpr (std::is_floating_point_v<T>) if (r.ec == std::errc::result_out_of_range) { double d = 0; if (std::from_chars(a, b, d).ec != std::errc() || std::abs(d) > 1) return false; v = 0; return true; } return r.ec == std::errc() && r.ptr == b; }

/// Writes fields into a node, or reads them from one: the lists of fields below serve both. Fields that are missing keep their value, a wrong type is damage.
struct Out
{
    static constexpr bool Reading = false; Node N = Make(Kind::Object); bool Ok = true;
    template <class T> void operator()(const char* key, T& v) { N.Keys.push_back(key); N.Items.push_back(Of(v)); }
    template <class T, size_t M> void operator()(const char* key, T (&v)[M]) { Node l = Make(Kind::Array); for (T& q : v) l.Items.push_back(Of(q)); N.Keys.push_back(key); N.Items.push_back(std::move(l)); }
};
struct In
{
    static constexpr bool Reading = true; const Node& N; bool Ok;
    explicit In(const Node& n) : N(n), Ok(n.Type == Kind::Object) {}
    const Node* Find(const char* key) const { for (size_t i = 0; i < N.Keys.size(); i++) if (N.Keys[i] == key) return &N.Items[i]; return nullptr; }
    template <class T> void operator()(const char* key, T& v) { if (const Node* n = Find(key)) Ok &= To(*n, v); }
    template <class T, size_t M> void operator()(const char* key, T (&v)[M]) { if (const Node* n = Find(key)) { if (n->Type != Kind::Array) { Ok = false; return; } for (size_t i = 0; i < M && i < n->Items.size(); i++) Ok &= To(n->Items[i], v[i]); } }
};
template <class F, class T> void List(F& f, const char* key, std::vector<T>& l)
{
    if constexpr (F::Reading) { l.clear(); if (const Node* n = f.Find(key)) { if (n->Type != Kind::Array) { f.Ok = false; return; } for (const Node& i : n->Items) { In in(i); T t; Fields(in, t); f.Ok &= in.Ok; l.push_back(std::move(t)); } } }
    else { Node n = Make(Kind::Array); for (T& t : l) { Out o; Fields(o, t); n.Items.push_back(std::move(o.N)); } f.N.Keys.push_back(key); f.N.Items.push_back(std::move(n)); }
}
template <class F, class T> void Inner(F& f, const char* key, T& t)
{
    if constexpr (F::Reading) { if (const Node* n = f.Find(key)) { In in(*n); Fields(in, t); f.Ok &= in.Ok; } }
    else { Out o; Fields(o, t); f.N.Keys.push_back(key); f.N.Items.push_back(std::move(o.N)); }
}

template <class F> void Fields(F& f, Result& r)
{
    f("Map", r.Map); f("Seed", r.Seed); f("Level", r.Level); f("Weather", r.Weather); f("Hour", r.Hour); f("Car", r.Car); f("Style", r.Style); f("Drive", r.Drive); f("Points", r.Points); f("Controls", r.Controls); f("Spot", r.Spot);
    f("Time", r.Time); f("Medal", r.Medal); f("Date", r.Date); f("Road", r.Road); f("InWeekend", r.InWeekend); f("Gone", r.Gone);
}
template <class F> void Fields(F& f, Outing& o) { f("Map", o.Map); f("Seed", o.Seed); f("Weather", o.Weather); f("Hour", o.Hour); f("Length", o.Length); f("Controls", o.Controls); }
template <class F> void Fields(F& f, Weekend::Run& r) { f("Points", r.Points); f("Clean", r.Clean); f("Time", r.Time); f("Restarts", r.Restarts); f("Controls", r.Controls); f("Spot", r.Spot); f("Medal", r.Medal); f("Retired", r.Retired); f("Rivals", r.Rivals); }
template <class F> void Fields(F& f, Damage::Corner& c) { f("Toe", c.Toe); f("Tired", c.Tired); f("Hole", c.Hole); f("Flat", c.Flat); }
template <class F> void Fields(F& f, Dent& d) { float p[3] = { d.P.X, d.P.Y, d.P.Z }, q[3] = { d.Dir.X, d.Dir.Y, d.Dir.Z }; f("At", p); f("Way", q); f("Depth", d.Depth); f("Width", d.Width); d.P = { p[0], p[1], p[2] }; d.Dir = { q[0], q[1], q[2] }; }
template <class F> void Fields(F& f, Damage& d)
{
    f("Mode", d.Mode); f("Crush", d.Crush); std::vector<Damage::Corner> c(d.Corners, d.Corners + 4); List(f, "Corners", c); for (size_t i = 0; i < 4 && i < c.size(); i++) d.Corners[i] = c[i]; int b[2] = { (int)d.BumperF, (int)d.BumperR }; f("Bumpers", b);
    d.BumperF = (Damage::Part)Clampi(b[0], 0, 2); d.BumperR = (Damage::Part)Clampi(b[1], 0, 2); f("Lamps", d.Lamp); f("Glass", d.Glass); f("Leak", d.Leak); f("Water", d.Water); f("Heat", d.Heat); f("Engine", d.Engine); List(f, "Dents", d.Dents);
}
template <class F> void Fields(F& f, Weekend& w)
{
    int now = (int)w.Now; f("Seed", w.Seed); f("Level", w.Level); f("Car", w.Kind); f("Drive", w.Drive); f("Name", w.Name); f("Blurb", w.Blurb); f("Step", now); w.Now = (Weekend::Step)Clampi(now, 0, 3); f("Restarts", w.Restarts); f("Begun", w.Begun); f("Paid", w.Paid);
    List(f, "Stages", w.Stages); List(f, "Done", w.Done); Inner(f, "Damage", w.Harm);
}
template <class F> void Fields(F& f, Book::Choices& c) { f("Lent", c.Lent); f("Weather", c.Weather); f("Level", c.Level); f("Damage", c.Damage); f("Car", c.Car); f("Drive", c.Drive); f("Hour", c.Hour); }

bool Drivable(int map) { return map >= 0 && map < Stage::Maps && map != Stage::Lab; }
/// Values that a text editor may have bent: kept within what the game can show, or thrown out.
bool Sound(Result& r) { r.Weather = Clampi(r.Weather, 0, 1); r.Hour = Clampi(r.Hour, 0, 2); r.Medal = Clampi(r.Medal, 0, 3); r.Car = Clampi(r.Car, 0, 4); r.Style = Clampi(r.Style, 0, 2); r.Drive = Clampi(r.Drive, 0, 2); return Drivable(r.Map) && r.Seed > 0 && r.Level >= 0 && r.Level < Tsd::Levels && r.Controls > 0 && r.Points >= 0; }
bool Sound(Weekend& w)
{
    if (w.Stages.size() < (size_t)Weekend::Shortest || w.Stages.size() > (size_t)Weekend::Longest || w.Done.size() > w.Stages.size()) return false; for (Outing& o : w.Stages) { if (!Drivable(o.Map) || o.Seed <= 0) return false; o.Weather = Clampi(o.Weather, 0, 1); o.Hour = Clampi(o.Hour, 0, 2); }
    w.Level = Clampi(w.Level, 0, Tsd::Levels - 1); w.Kind = Clampi(w.Kind, 0, 4); w.Drive = Clampi(w.Drive, 0, 2); w.Restarts = Clampi(w.Restarts, 0, 999); Damage& d = w.Harm; d.Mode = Clampi(d.Mode, 0, 2);
    for (float& q : d.Crush) q = Clampf(q, 0, 0.75f); for (auto& c : d.Corners) { c.Toe = Clampf(c.Toe, -0.09f, 0.09f); c.Tired = Clampf(c.Tired, 0, 0.8f); c.Hole = Clampf(c.Hole, 0, 1); c.Flat = Clampf(c.Flat, 0, 1); }
    d.Leak = Clampf(d.Leak, 0, 1); d.Water = Clampf(d.Water, 0, 1); d.Heat = Clampf(d.Heat, 0, 1.2f); d.Engine = Clampf(d.Engine, 0, 0.55f); if (d.Dents.size() > 24) d.Dents.resize(24);
    if (w.Last()) w.Now = Weekend::Step::Over; else if (w.Now == Weekend::Step::Over || (w.Done.empty() && w.Now != Weekend::Step::Drive)) return false; return true;
}
}

std::string Book::ToJson() const
{
    Book& b = const_cast<Book&>(*this); Out o; int version = 1; o("Version", version); o("Weekends", b.Weekends); o("BestPlace", b.BestPlace); if (b.Own.Lent) Inner(o, "OwnChoices", b.Own); if (b.Event) Inner(o, "Weekend", *b.Event);
    List(o, "Bests", b.Bests); List(o, "Recent", b.Recent); const Node& more = Unknown->Root; for (size_t i = 0; i < more.Keys.size(); i++) { o.N.Keys.push_back(more.Keys[i]); o.N.Items.push_back(more.Items[i]); } return Print(o.N);
}

bool Book::FromJson(const std::string& text)
{
    Recent.clear(); Bests.clear(); Event.reset(); Weekends = BestPlace = 0; Own = Choices(); Unknown->Root = Node(); Node root; if (!Parse(text, root) || root.Type != Kind::Object) return false;
    In f(root); std::vector<Result> recent, bests; int version = 1, many = 0, best = 0; Choices own; std::unique_ptr<Weekend> event; f("Version", version); f("Weekends", many); f("BestPlace", best); Inner(f, "OwnChoices", own); List(f, "Recent", recent); List(f, "Bests", bests);
    if (const Node* n = f.Find("Weekend"); n && n->Type != Kind::Null) { event = std::make_unique<Weekend>(); Inner(f, "Weekend", *event); if (!Sound(*event)) event.reset(); }
    if (!f.Ok) return false; std::erase_if(recent, [](Result& r) { return !Sound(r); }); std::erase_if(bests, [](Result& r) { return !Sound(r); }); if (recent.size() > Most) recent.resize(Most);
    Recent = std::move(recent); Bests = std::move(bests); Event = std::move(event); Weekends = std::max(0, many); BestPlace = Clampi(best, 0, Crew::Many + 1); Own = own;
    Own.Weather = Clampi(Own.Weather, 0, 1); Own.Level = Clampi(Own.Level, 0, 3); Own.Damage = Clampi(Own.Damage, 0, 2); Own.Car = Clampi(Own.Car, 0, 4); Own.Drive = Clampi(Own.Drive, 0, 2); Own.Hour = Clampi(Own.Hour, 0, 2);
    static const char* const known[] = { "Version", "Weekends", "BestPlace", "OwnChoices", "Weekend", "Recent", "Bests" };
    for (size_t i = 0; i < root.Keys.size(); i++) if (std::none_of(std::begin(known), std::end(known), [&](const char* k) { return root.Keys[i] == k; })) { Unknown->Root.Keys.push_back(root.Keys[i]); Unknown->Root.Items.push_back(root.Items[i]); }
    return true;
}

Book::Loaded Book::Load(const std::wstring& path)
{
    { std::lock_guard<std::mutex> l(Gate); Path = path; } std::string text; bool missing = false;
    if (!settingsjson::ReadFile(path, text, missing)) { FromJson("{}"); if (missing) return Loaded::Missing; ReadOnly = true; return Loaded::Unreadable; }
    if (FromJson(text)) return Loaded::Fine; CopyFileW(path.c_str(), (path + L".bad").c_str(), FALSE); return Loaded::Damaged;
}

bool Book::Write(const std::string& text)
{
    if (ReadOnly) return false; std::lock_guard<std::mutex> l(Gate); if (Path.empty()) return false;
    // Written beside the file and swapped in, as the settings are.
    std::wstring tmp = Path + L".tmp"; HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr); if (h == INVALID_HANDLE_VALUE) return false;
    DWORD n = 0; bool ok = WriteFile(h, text.data(), (DWORD)text.size(), &n, nullptr) != 0 && n == text.size() && FlushFileBuffers(h); CloseHandle(h);
    ok = ok && MoveFileExW(tmp.c_str(), Path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0; if (!ok) DeleteFileW(tmp.c_str()); return ok;
}
}
