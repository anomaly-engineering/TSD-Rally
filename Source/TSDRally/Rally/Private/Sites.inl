// Side roads and places beside the road: farms, filling stations, houses, power lines. Part of Stage.cpp.
// All of it comes from the stage's seed with random numbers of its own, so the road is the same with or without it. What is drawn (RallyRoadside.cpp) and what is solid (Blocks) come from the same list of Props.
namespace rally
{
namespace roadside      // its short names must not meet those of the cars
{
/// A solid part of a thing, in its own axes: x to the right seen from its front, z towards whoever looks at the front.
struct Solid { float X, Z, Hx, Hz, Top, Give; };
struct ThingInfo { const char* Name; std::vector<Solid> Solids; };
enum T { LogCabin, FarmHouse, Barn, Silo, MillShed, LogStack, Lumber, Firewood, Shop, Canopy, Pumps, PriceSign, BusStop, StoneHouse, StoneBarn, Cafe, Chapel, VineWall, Vines, WayCross, RedHouse, RedBarn, BoatShed, Boat, DesertShop, OldCanopy, OldPump, Motel, MotelSign, Trailer, WaterTower, WindPump, RanchGate, Adobe, Billboard, AlpHut, HayBarn, Refuge, LiftStation, LiftPylon,
    Pole, Wire, Mailbox, SignPost, RoadClosed, Cone, Tape, Bale, RailFence, WireFence, Table, PicnicTable, Tractor, Caravan, Tank, HighSeat, SnowPole, Drums, Tyres, Pallets, Car, CrowdBarrier, GatePost, TownSign, LiftCable, LiftChair, Sawdust, Cart, Things };
const ThingInfo& Info(int kind)
{
    // Half sizes in metres, measured on the models in Tools/roadside/models.py.
    static const ThingInfo t[Things] = {
        { "LogCabin", { { 0, 0, 4.3f, 3.2f, 5, 1 }, { 0, 4.1f, 3.9f, .9f, 1.0f, .8f } } },
        { "FarmHouse", { { 0, 0, 5.5f, 4, 7, 1 }, { 0, 4.9f, 2.6f, .95f, 1.0f, .8f } } },
        { "Barn", { { 0, 0, 9, 5.5f, 9, 1 } } },
        { "Silo", { { 0, 0, 2.1f, 2.1f, 11, 1 } } },
        { "MillShed", { { -9.7f, 4.2f, .16f, .16f, 4, .9f }, { -4.85f, 4.2f, .16f, .16f, 4, .9f }, { 0, 4.2f, .16f, .16f, 4, .9f }, { 4.85f, 4.2f, .16f, .16f, 4, .9f }, { 9.7f, 4.2f, .16f, .16f, 4, .9f }, { 0, -4.2f, 9.8f, .2f, 4, .9f }, { -2, 0, 4.6f, .7f, 1.2f, 1 } } },
        { "LogStack", { { 0, 0, 5.2f, 2.3f, 2.2f, 1 } } },
        { "Lumber", { { 0, 0, 2.1f, .62f, 1.5f, .8f } } },
        { "Firewood", { { 0, 0, 1.6f, .45f, 1.5f, .7f } } },
        { "Shop", { { 0, 0, 6, 3.5f, 3.9f, 1 } } },
        { "Canopy", { { -3.6f, 0, .2f, .2f, 4.6f, 1 }, { 3.6f, 0, .2f, .2f, 4.6f, 1 } } },
        { "Pumps", { { 0, 0, 2.4f, .6f, .16f, .6f }, { -1.1f, 0, .48f, .30f, 1.75f, .75f }, { 1.1f, 0, .48f, .30f, 1.75f, .75f } } },
        { "PriceSign", { { 0, 0, .95f, .18f, 5.6f, .9f } } },
        { "BusStop", { { 0, -.72f, 1.7f, .1f, 2.5f, .7f }, { -1.62f, 0, .08f, .75f, 2.5f, .7f }, { 1.62f, 0, .08f, .75f, 2.5f, .7f } } },
        { "StoneHouse", { { 0, 0, 5, 3.9f, 8, 1 } } },
        { "StoneBarn", { { 0, 0, 6, 3.6f, 6, 1 } } },
        { "Cafe", { { 0, 0, 5.5f, 4, 7.5f, 1 } } },
        { "Chapel", { { 0, 0, 3, 4.9f, 9, 1 } } },
        { "VineWall", { { 0, 0, 1.5f, .26f, 1.05f, 1 } } },
        { "Vines", { { 0, 0, 3, .22f, 1.5f, .25f } } },
        { "Cross", { { 0, 0, .55f, .55f, 3.2f, 1 } } },
        { "RedHouse", { { 0, 0, 4.9f, 3.6f, 7, 1 }, { 0, 4.35f, 1.3f, .8f, 1.0f, .8f } } },
        { "RedBarn", { { 0, 0, 7, 4, 7.5f, 1 } } },
        { "BoatShed", { { 0, 0, 2.5f, 3.5f, 4.2f, 1 } } },
        { "Boat", { { 0, 0, 2.3f, .78f, .9f, .6f } } },
        { "DesertShop", { { 0, 0, 5.2f, 3.5f, 4.3f, 1 } } },
        { "OldCanopy", { { -2.7f, 1.9f, .14f, .14f, 3.9f, .9f }, { 2.7f, 1.9f, .14f, .14f, 3.9f, .9f } } },
        { "OldPump", { { 0, 0, .8f, .5f, .2f, .6f }, { 0, 0, .32f, .27f, 2.0f, .6f } } },
        { "Motel", { { 0, -.7f, 12, 2.9f, 3.6f, 1 } } },
        { "MotelSign", { { -1.05f, 0, .13f, .13f, 7.4f, 1 }, { 1.05f, 0, .13f, .13f, 7.4f, 1 } } },
        { "Trailer", { { 0, 0, 6.1f, 1.55f, 3.5f, .9f } } },
        { "WaterTower", { { -1.65f, -1.65f, .2f, .2f, 9, 1 }, { 1.65f, -1.65f, .2f, .2f, 9, 1 }, { -1.65f, 1.65f, .2f, .2f, 9, 1 }, { 1.65f, 1.65f, .2f, .2f, 9, 1 } } },
        { "WindPump", { { 0, 0, 1.15f, 1.15f, 7, .8f } } },
        { "RanchGate", { { -3.5f, 0, .2f, .2f, 4.8f, 1 }, { 3.5f, 0, .2f, .2f, 4.8f, 1 } } },
        { "Adobe", { { 0, 0, 5, 3.8f, 3.9f, 1 } } },
        { "Billboard", { { -2.9f, 0, .13f, .13f, 5.6f, .9f }, { 0, 0, .13f, .13f, 5.6f, .9f }, { 2.9f, 0, .13f, .13f, 5.6f, .9f } } },
        { "AlpHut", { { 0, 0, 5.2f, 4.2f, 7.5f, 1 } } },
        { "HayBarn", { { 0, 0, 2.8f, 2.4f, 4.5f, 1 } } },
        { "Refuge", { { 0, 0, 3.2f, 2.3f, 3.2f, 1 } } },
        { "LiftStation", { { 0, -.6f, 4, 3.4f, 5, 1 }, { 0, -6.6f, .4f, .4f, 4.3f, 1 } } },
        { "LiftPylon", { { 0, 0, .36f, .36f, 9.5f, 1 } } },
        { "Pole", { { 0, 0, .14f, .14f, 8.4f, .9f } } },
        { "Wire", {} },
        { "Mailbox", { { 0, 0, .07f, .07f, 1.2f, .12f } } },
        { "SignPost", { { 0, 0, .05f, .05f, 2.9f, .2f } } },
        { "RoadClosed", { { 0, 0, .75f, .12f, 1.2f, .3f } } },
        { "Cone", {} },
        { "Tape", { { -1.25f, 0, .03f, .03f, 1.1f, .04f } } },
        { "Bale", { { 0, 0, .74f, .62f, 1.45f, .55f } } },
        { "RailFence", { { 0, 0, 1.5f, .07f, 1.15f, .35f } } },
        { "WireFence", { { 0, 0, 1.5f, .04f, 1.1f, .25f } } },
        { "Table", { { 0, 0, .75f, .75f, .75f, .15f } } },
        { "PicnicTable", { { 0, 0, .9f, .75f, .75f, .5f } } },
        { "Tractor", { { 0, 0, .92f, 1.75f, 2.4f, .9f } } },
        { "Caravan", { { 0, 0, 2.3f, 1.05f, 2.5f, .7f } } },
        { "Tank", { { 0, 0, 1.5f, .55f, 1.5f, .9f } } },
        { "HighSeat", { { 0, 0, .8f, .95f, 4.5f, .7f } } },
        { "SnowPole", {} },
        { "Drums", { { 0, 0, .85f, .6f, .9f, .4f } } },
        { "Tyres", { { 0, 0, .75f, .55f, .95f, .35f } } },
        { "Pallets", { { 0, 0, .62f, .52f, .95f, .4f } } },
        { "Car", { { 0, 0, .9f, 2.1f, 1.5f, .8f } } },
        { "CrowdBarrier", { { 0, 0, .05f, 1.16f, 1.1f, .85f } } },
        { "GatePost", { { 0, 0, .28f, .28f, 1.7f, 1 } } },
        { "TownSign", { { -.45f, 0, .04f, .04f, 1.9f, .2f }, { .45f, 0, .04f, .04f, 1.9f, .2f } } },
        { "LiftCable", {} },
        { "LiftChair", {} },
        { "Sawdust", { { 0, 0, 1.7f, 1.7f, .9f, .5f } } },
        { "Cart", { { 0, 0, 1.0f, 2.1f, 1.5f, .7f } } },
    };
    return t[kind];
}
/// Distance to a rectangle with round corners, less than 0 inside.
double RectDist(double x, double z, double cx, double cz, double angle, double hx, double hz, double round)
{
    const double c = std::cos(angle), s = std::sin(angle), dx = x - cx, dz = z - cz, u = std::abs(dx * c + dz * s) - hx + round, v = std::abs(dz * c - dx * s) - hz + round;
    return std::sqrt(std::pow(std::max(u, 0.0), 2) + std::pow(std::max(v, 0.0), 2)) + std::min(std::max(u, v), 0.0) - round;
}
enum Place { AtJunction, AtFuel, AtFarm, AtCabin, AtSawmill, AtLogs, AtStoneFarm, AtChapel, AtVines, AtCafe, AtRedFarm, AtBoats, AtMotel, AtRanch, AtTrailer, AtWater, AtBoard, AtHut, AtHay, AtRefuge, AtLift, AtView, Places };
const char* const placeNames[Places] = { "junction", "fuel", "farm", "cabin", "sawmill", "logs", "stone farm", "chapel", "vineyard", "cafe", "red farm", "boats", "motel", "ranch", "trailer", "water tower", "billboard", "hut", "hay meadow", "refuge", "lift", "viewpoint" };
/// Room a place needs: half its width along the road and half its depth, from the road's edge to its yard, and how much earth may be moved.
struct Need { float Hx, Hz, Gap, Dig; };
const Need needs[Places] = { { 6, 10, 0, 2 }, { 17, 11.5f, 4.2f, 2 }, { 21, 14, 9, 2.4f }, { 10, 8, 9, 2.2f }, { 21, 14, 7, 2.2f }, { 11, 5, 6.5f, 1.8f }, { 17, 11, 7, 2.4f }, { 9, 9, 7.5f, 2.2f }, { 24, 15, 6.8f, 6 }, { 15, 10, 4.5f, 2 }, { 18, 11, 9, 2.2f }, { 12, 8, 7, 2.2f }, { 21, 11, 5, 1.8f }, { 18, 13, 11, 2 }, { 13, 7, 10, 2 }, { 9, 8, 9, 2 }, { 5, 2, 8.5f, 2 }, { 13, 8, 5.5f, 5 }, { 12, 6, 7, 5 }, { 7, 5, 6.5f, 5 }, { 11, 7, 6, 5 }, { 11, 4, 3.5f, 4 } };
}

const char* Stage::Thing(int kind) { using namespace roadside; return kind >= 0 && kind < Things ? Info(kind).Name : nullptr; }
const char* Stage::PlaceName(int kind) { using namespace roadside; return kind >= 0 && kind < Places ? placeNames[kind] : nullptr; }

/// What breaks: the work it takes in joules, or else the weight of what flies away in kilos.
static bool Yields(int kind, float& tough, float& mass, Stuff& of)
{
    using namespace roadside; tough = mass = 0; of = Stuff::Wood;
    switch (kind)
    {
    case Mailbox: tough = 450; of = Stuff::Metal; return true;
    case SignPost: tough = 900; of = Stuff::Metal; return true;
    case TownSign: tough = 1500; of = Stuff::Metal; return true;
    case RailFence: tough = 1700; return true;
    case WireFence: tough = 900; return true;
    case Vines: tough = 1400; of = Stuff::Leaves; return true;
    case Tape: tough = 60; of = Stuff::Metal; return true;
    case SnowPole: tough = 90; return true;
    case Cone: mass = 4; of = Stuff::Metal; return true;
    case RoadClosed: mass = 22; return true;
    case Table: mass = 14; return true;
    case PicnicTable: mass = 65; return true;
    case Pallets: mass = 70; return true;
    case Bale: mass = 260; of = Stuff::Straw; return true;
    case Drums: mass = 75; of = Stuff::Metal; return true;
    case Tyres: mass = 55; of = Stuff::Metal; return true;
    default: return false;
    }
}
void Stage::Stand(Scatter& to, std::vector<int>& of) const
{
    using namespace roadside; float tough, mass; Stuff stuff;
    for (const Block& b : Blocks)
    {
        const int k = Props[b.Of].Kind; if (Yields(k, tough, mass, stuff) || b.Top < .3f) continue;      // a low kerb is driven over
        Snag p; p.X = (float)b.X; p.Y = b.Y; p.Z = (float)b.Z; p.R = 0; p.Top = b.Top; p.Kind = PropKind::Wall; p.Hx = b.Hx; p.Hz = b.Hz; p.C = std::cos(b.Angle); p.S = std::sin(b.Angle); p.Give = b.Give;
        p.Of = k == LogCabin || k == FarmHouse || k == Barn || k == MillShed || k == LogStack || k == Lumber || k == Firewood || k == RedHouse || k == RedBarn || k == BoatShed || k == Boat || k == WaterTower || k == RanchGate || k == Billboard || k == AlpHut || k == HayBarn || k == Pole || k == HighSeat || k == Cart || k == Sawdust ? Stuff::Wood : k == Canopy || k == Pumps || k == PriceSign || k == OldPump || k == MotelSign || k == Trailer || k == WindPump || k == Tractor || k == Caravan || k == Tank || k == Car || k == CrowdBarrier || k == Silo || k == LiftPylon || k == BusStop ? Stuff::Metal : Stuff::Stone;
        to.Add(p); of.push_back(b.Of);
    }
    // What breaks does so as one piece, however many legs it has.
    for (int i = 0; i < (int)Props.size(); i++)
    {
        const Prop& q = Props[i]; if (!Yields(q.Kind, tough, mass, stuff)) continue; float x0 = 9, x1 = -9, z0 = 9, z1 = -9, top = 0;
        for (const Solid& o : Info(q.Kind).Solids) { x0 = std::min(x0, o.X - o.Hx); x1 = std::max(x1, o.X + o.Hx); z0 = std::min(z0, o.Z - o.Hz); z1 = std::max(z1, o.Z + o.Hz); top = std::max(top, o.Top); }
        if (top == 0) { const float h = q.Kind == Cone ? .17f : .03f; x0 = z0 = -h; x1 = z1 = h; top = q.Kind == Cone ? .5f : 1.5f; } if (q.Kind == Tape) x1 = 1.25f;      // the ribbon too, not only its stake
        Snag p; p.C = std::cos(q.Angle); p.S = std::sin(q.Angle); const float mx = (x0 + x1) / 2, mz = (z0 + z1) / 2; p.X = (float)q.X + mx * p.C - mz * p.S; p.Z = (float)q.Z + mx * p.S + mz * p.C; p.Y = q.Y; p.R = 0; p.Top = top; p.Hx = (x1 - x0) / 2 * q.Long; p.Hz = (z1 - z0) / 2;
        p.Kind = tough > 0 ? PropKind::Post : PropKind::Crate; p.Tough = tough; p.Mass = mass; p.Of = stuff; p.White = q.Snow > .55f; to.Add(p); of.push_back(i);
    }
}

double Stage::LaneDist(const Lane& l, double x, double z, double* y, double* across, double* along) const
{
    double best = 1e18, bt = 0, side = 0; int bi = 0; const int n = (int)l.X.size() - 1;
    for (int i = 0; i < n; i++)
    {
        const double ax = l.X[i], az = l.Z[i], ex = l.X[i + 1] - ax, ez = l.Z[i + 1] - az, px = x - ax, pz = z - az, t = Clampd((px * ex + pz * ez) / (ex * ex + ez * ez), 0, 1), qx = px - t * ex, qz = pz - t * ez, d2 = qx * qx + qz * qz;
        if (d2 < best) { best = d2; bi = i; bt = t; side = ex * pz - ez * px; }
    }
    const double d = std::sqrt(best), t = (bi + bt) * 2; if (y) *y = l.Y[bi] + (l.Y[bi + 1] - l.Y[bi]) * bt; if (across) *across = side < 0 ? -d : d; if (along) *along = t;
    return d - l.HW - 3.4 * std::exp(-t / 3.2);      // the mouth is splayed
}

/// The land with yards and side roads cut into it and banked up. Ad: metres from the middle of the stage road, which with its verge stays as it is.
double Stage::Shaped(double x, double z, double ad) const
{
    const double b = BaseAt(x, z); const int p = PatchAt(x, z); if (p < 0 || ad <= 9) return b;
    double h = b; // Cut into the hill above and filled up below; in the mountains steep, as in rock. Further than 24 m away the land is always its own.
    const bool rock = Country == Land::Alpine; auto bank = [&](double to, double d) { d = std::max(0.0, d); const double far = std::max(0.0, d - 24) * 4; h = Clampd(h, to - d * (rock ? 1.1 : 0.5) - far, to + d * (rock ? 2.2 : 0.5) + far); };
    for (int id : patches[p]) if (!(id & 1)) { const Yard& y = Yards[id / 2]; if (y.Flat) bank(y.Y, roadside::RectDist(x, z, y.X, y.Z, y.Angle, y.Hx, y.Hz, 2) - 1.5); }
    for (int id : patches[p]) if (id & 1) { double y; const double d = LaneDist(Lanes[id / 2], x, z, &y, nullptr, nullptr); bank(y, d - 1.2); }
    return b + (h - b) * SmoothStep(9, 12.5, ad);
}

double Stage::PaveDist(double x, double z, Paving* lay) const
{
    const int p = PatchAt(x, z); double best = 99; if (p < 0) return best;
    for (int id : patches[p])
        if (id & 1)
        {
            double a, t; const Lane& l = Lanes[id / 2]; const double d = LaneDist(l, x, z, nullptr, &a, &t); if (d >= best) continue;
            best = d; if (lay) *lay = { a, t, l.Road };
        }
        else { const Yard& y = Yards[id / 2]; if (y.Road == Surf::Grass) continue; const double d = roadside::RectDist(x, z, y.X, y.Z, y.Angle, y.Hx, y.Hz, 2.5); if (d < best - .3) { best = d; if (lay) *lay = { 50 + x, z, y.Road }; } }
    return best;
}
double Stage::Wild(double s, double d) const
{
    if (std::abs(d) < 2) return 1; double x, z; At(s, d, x, z); if (PatchAt(x, z) < 0) return 1;
    return SmoothStep(-.35, .55, PaveDist(x, z) + .35 * Noise(x / 1.1, z / 1.1, 62));
}
bool Stage::Built(double x, double z, double room) const
{
    const int p = PatchAt(x, z); if (p < 0) return false; if (PaveDist(x, z) < room) return true;
    for (int id : patches[p]) if (!(id & 1)) { const Yard& y = Yards[id / 2]; if (roadside::RectDist(x, z, y.X, y.Z, y.Angle, y.Hx, y.Hz, 1) < (y.Flat ? room : 0)) return true; }
    bool hit = false; BlocksNear(x, z, [&](const Block& b) { hit |= roadside::RectDist(x, z, b.X, b.Z, b.Angle, b.Hx, b.Hz, 0) < room; }); return hit;
}
void Stage::Cover(int id, double x0, double z0, double x1, double z1)
{
    for (int j = std::max(0, (int)((z0 - GZ) / Patch)); j <= std::min(PH - 1, (int)((z1 - GZ) / Patch)); j++) for (int i = std::max(0, (int)((x0 - GX) / Patch)); i <= std::min(PW - 1, (int)((x1 - GX) / Patch)); i++)
    { int16_t& q = patchOf[(size_t)j * PW + i]; if (q < 0) { q = (int16_t)patches.size(); patches.push_back({}); } auto& l = patches[q]; if (id >= 0 && std::find(l.begin(), l.end(), id) == l.end()) l.push_back(id); }
}

namespace roadside
{
/// Lays out one place after the other. Places are measured in their own axes: a to the right seen from the stage road, b away from it, both from the middle of the yard.
struct Builder
{
    Stage& S; NetRandom r; int Map; double Cx = 0, Cz = 0, A = 0, Y = 0, At = 0; int Side = 1; bool Snowy = false;
    Builder(Stage& s, int map, int seed) : S(s), r(seed * 7919 + map * 31 + 17), Map(map) {}
    double R(double a, double b) { return a + (b - a) * r.NextDouble(); }
    bool Chance(double p) { return r.NextDouble() < p; }
    void Point(double a, double b, double& x, double& z) const { x = Cx + a * std::cos(A) + b * std::sin(A); z = Cz + a * std::sin(A) - b * std::cos(A); }
    double Ground(double x, double z) const { Contact c; return S.Height(x, z, c, false); }
    /// Metres past the edge of the stage road.
    double Off(double x, double z, double* s = nullptr) const { int n; double q, d, over; S.Locate(x, z, n, q, d, over); if (s) *s = q; return std::max(std::abs(d), over) - S.HW[n]; }

    Prop& AddAt(int kind, double x, double z, double angle, int look = 0)
    {
        double s; Off(x, z, &s); Prop p{}; p.Kind = kind; p.X = x; p.Z = z; p.Y = (float)Ground(x, z); p.Angle = (float)angle; p.Look = look; p.Long = 1;
        p.Snow = (float)(S.Country == Land::Alpine ? S.SnowOn(x, z, p.Y) : S.Trend(Surf::Snow, s)); S.Props.push_back(p);
        const double c = std::cos(angle), q = std::sin(angle);
        for (const Solid& o : Info(kind).Solids)
        {
            Block b{}; b.X = x + o.X * c - o.Z * q; b.Z = z + o.X * q + o.Z * c; b.Y = p.Y; b.Hx = o.Hx; b.Hz = o.Hz; b.Angle = p.Angle; b.Top = o.Top; b.Give = o.Give; b.Of = (int)S.Props.size() - 1;
            // Known in every square of 8 m that it or 4 m round it reaches.
            const int id = (int)S.Blocks.size(); S.Blocks.push_back(b); const double ex = std::abs(c) * o.Hx + std::abs(q) * o.Hz + 4, ez = std::abs(q) * o.Hx + std::abs(c) * o.Hz + 4;
            for (int j = (int)std::floor((b.Z - ez) / 8); j <= (int)std::floor((b.Z + ez) / 8); j++) for (int i = (int)std::floor((b.X - ex) / 8); i <= (int)std::floor((b.X + ex) / 8); i++) S.blockHash[Stage::HashKey(i * 8 + 4, j * 8 + 4)].push_back(id);
            S.Cover(-1, b.X - ex, b.Z - ez, b.X + ex, b.Z + ez);
        }
        return S.Props.back();
    }
    Prop& Add(int kind, double a, double b, double turn = 0, int look = 0) { double x, z; Point(a, b, x, z); return AddAt(kind, x, z, A + turn * HalfTurn / 180, look); }

    void AddYard(double a, double b, double hx, double hz, Surf road, bool flat, double turn = 0)
    {
        Yard y{}; Point(a, b, y.X, y.Z); y.Y = (float)Y; y.Hx = (float)hx; y.Hz = (float)hz; y.Angle = (float)(A + turn * HalfTurn / 180); y.Road = road; y.Flat = flat; S.Yards.push_back(y);
        const double e = std::sqrt(hx * hx + hz * hz) + (flat ? 32 : 6); S.Cover((int)S.Yards.size() * 2 - 2, y.X - e, y.Z - e, y.X + e, y.Z + e);
    }
    /// A straight piece of side road with a soft bend from the stage road to a point of the yard.
    Lane* Drive(double a, double b, double hw, Surf road, double skew = 0)
    {
        double ex, ez, mx, mz, s; Point(a, b, ex, ez); Point(a + skew, -needs[0].Hz, mx, mz); Off(ex, ez, &s); s += skew; double sx, sz; S.At(s, Side * (S.HW[(int)s] - .1), sx, sz);
        Lane l; l.S = s; l.Side = Side; l.HW = (float)hw; l.Road = road; const double len = std::hypot(ex - sx, ez - sz); const int n = std::max(3, (int)std::ceil(len / 2)); const double y0 = S.YAt(s) - .12;
        for (int i = 0; i <= n; i++) { const double t = (double)i / n; l.X.push_back((float)(sx + (ex - sx) * t)); l.Z.push_back((float)(sz + (ez - sz) * t)); l.Y.push_back((float)(y0 + (Y - y0) * SmoothStep(.15, .9, t))); }
        return Keep(l);
    }
    Lane* Keep(Lane& l)
    {
        double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; for (size_t i = 0; i < l.X.size(); i++) { x0 = std::min<double>(x0, l.X[i]); x1 = std::max<double>(x1, l.X[i]); z0 = std::min<double>(z0, l.Z[i]); z1 = std::max<double>(z1, l.Z[i]); }
        S.Lanes.push_back(l); S.Cover((int)S.Lanes.size() * 2 - 1, x0 - 26, z0 - 26, x1 + 26, z1 + 26); return &S.Lanes.back();
    }
    /// Closes a lane T metres from the road: barriers across it for a side road, tape for a drive.
    void Close(const Lane& l, double t, bool barriers)
    {
        const int i = std::min((int)(t / 2), (int)l.X.size() - 2); const double f = t / 2 - i, x = l.X[i] + (l.X[i + 1] - l.X[i]) * f, z = l.Z[i] + (l.Z[i + 1] - l.Z[i]) * f, h = std::atan2((double)l.Z[i + 1] - l.Z[i], (double)l.X[i + 1] - l.X[i]), px = -std::sin(h), pz = std::cos(h);
        const double wide = l.HW + 3.4 * std::exp(-t / 3.2) + .3;
        if (barriers)
        {
            const double len = 2.32; const int n = std::max(2, (int)std::ceil(2 * wide / len));
            for (int k = 0; k < n; k++) { const double q = (k - (n - 1) / 2.0) * len, turn = R(-.05, .05); AddAt(CrowdBarrier, x + px * q, z + pz * q, h + turn, r.Next(14)); }
            AddAt(RoadClosed, x - std::cos(h) * 1.5 + px * R(-.6, .6), z - std::sin(h) * 1.5 + pz * R(-.6, .6), h + HalfTurn / 2 + R(-.1, .1), r.Next(3));
            for (int q = -1; q <= 1; q += 2) AddAt(Cone, x - std::cos(h) * R(1.6, 2.4) + px * q * (wide - .5), z - std::sin(h) * R(1.6, 2.4) + pz * q * (wide - .5), R(0, 6));
        }
        else
        {
            const int n = std::max(2, (int)std::ceil(2 * wide / 2.5)); for (int k = 0; k < n; k++) { const double q = (k - (n - 1) / 2.0) * 2.5; AddAt(Tape, x + px * q, z + pz * q, h + HalfTurn / 2, k == n - 1); }
        }
    }
    /// Panels of a fence or wall end to end, each following the ground. Leaves gaps where there is a lane or something else.
    void Fence(int kind, double a0, double b0, double a1, double b1, double len = 3, double most = 7)
    {
        double x0, z0, x1, z1; Point(a0, b0, x0, z0); Point(a1, b1, x1, z1); const double all = std::hypot(x1 - x0, z1 - z0); const int n = std::max(1, (int)std::nearbyint(all / len)); const double h = std::atan2(z1 - z0, x1 - x0), step = all / n;
        for (int i = 0; i < n; i++)
        {
            const double t = (i + .5) / n, x = x0 + (x1 - x0) * t, z = z0 + (z1 - z0) * t, ux = std::cos(h) * step / 2, uz = std::sin(h) * step / 2; if (S.PaveDist(x, z) < 1.2 || S.PaveDist(x - ux, z - uz) < .3 || S.PaveDist(x + ux, z + uz) < .3 || Off(x, z) < most) continue;
            bool hit = false; for (double q : { -1.0, 0.0, 1.0 }) S.BlocksNear(x + ux * q, z + uz * q, [&](const Block& b) { if (b.Top > 1.6f) hit |= RectDist(x + ux * q, z + uz * q, b.X, b.Z, b.Angle, b.Hx, b.Hz, 0) < .2; }); if (hit) continue;
            const double ya = Ground(x - ux, z - uz), yb = Ground(x + ux, z + uz); Prop& p = AddAt(kind, x, z, h, r.Next(1000)); p.Y = (float)((ya + yb) / 2); p.Pitch = (float)std::atan2(yb - ya, step); p.Long = (float)(step / len); if (!S.Blocks.empty() && !Info(kind).Solids.empty()) S.Blocks.back().Y = p.Y;
        }
    }

    /// True if a place of this size fits here on this side; sets the axes and the height of its yard.
    bool Fits(const Need& n, double s, int side, bool flat)
    {
        if (s - n.Hx < S.StartS + 75 || s + n.Hx > S.FinishS - 215) return false;
        // Never where a driver has to look through it or may come off: inside of bends, outside of tight ones, where cars land after a jump.
        for (double q = s - n.Hx - 35; q < s + n.Hx + 35; q += 3) { const double k = S.K[Clampi((int)q, 0, S.N - 1)] * side; if (k > .0075 || k < -.0145) return false; }
        for (auto& o : S.Notes) if (o.Dir && o.Severity <= 4 && s > o.S - n.Hx - 30 && s < o.End + n.Hx + 32) return false;
        for (auto& f : S.Feats) if (f.Kind == FK::Jump && s > f.S0 - n.Hx - 12 && s < f.S0 + n.Hx + 75) return false;
        const int i = (int)s; Side = side; At = s; A = S.H[i] + side * HalfTurn / 2; const double d = side * (S.HW[i] + n.Gap + n.Hz); S.At(s, d, Cx, Cz); const double road = S.YAt(s); double lo = 1e9, hi = -1e9, sum = 0; int many = 0;
        for (int p = -3; p <= 3; p++) for (int q = -2; q <= 2; q++)
        {
            double x, z, at; Point(p * (n.Hx + 2) / 3, q * (n.Hz + 2) / 2, x, z); const double off = Off(x, z, &at); if (std::abs(at - s) > n.Hx + 30 || off < n.Gap - 2.6) return false;
            if (x < S.GX + 30 || z < S.GZ + 30 || x > S.GX + S.GW * 4 - 34 || z > S.GZ + S.GH * 4 - 34 || S.Built(x, z, 6)) return false; const double y = S.BaseAt(x, z); lo = std::min(lo, y); hi = std::max(hi, y); sum += y; many++;
        }
        const bool high = S.Country == Land::Alpine; Y = high ? Clampd(sum / many, road - 1.8, road + 1.3) : Clampd(sum / many, road - 1.1, road + .9); if (flat ? hi - Y > n.Dig * (high ? 1.7 : 1) || Y - lo > n.Dig * (high ? 2 : 1) : hi - lo > n.Dig) return false;
        // No bump between the road and the yard.
        for (double a = -n.Hx; a <= n.Hx; a += n.Hx / 3) { double x, z; S.At(s + a, side * (S.HW[i] + 5.6), x, z); const double y = Ground(x, z) - road; if (y > (high ? 1.3 : .9) || y < (high ? -1.9 : -.9)) return false; }
        Snowy = S.Trend(Surf::Snow, s) > .5; return true;
    }

    void Park(double a, double b, double turn) { static const int looks[] = { 0, 2, 10, 11, 20, 22, 30, 31 }; Add(Car, a, b, turn, looks[r.Next(8)] + 100 * r.Next(7)); }

    /// What grows or stands on open ground beside a farm: a field without trees, with a fence round it.
    void Field(double a, double hx, double hz, double b, int fence, bool bales)
    {
        for (double q : { -1.0, 0.0, 1.0 }) for (double w : { -1.0, 1.0 }) { double x, z, s; Point(a + q * hx, b + w * hz, x, z); if (Off(x, z, &s) < 6.5 || std::abs(s - At) > std::abs(a) + hx + 25 || S.Built(x, z, 1) || s > S.FinishS - 210 || s < S.StartS + 70) return; }
        AddYard(a, b, hx, hz, Surf::Grass, false); const double f = b - hz;
        Fence(fence, a - hx, f, a + hx, f); Fence(fence, a + hx, f, a + hx, b + hz); Fence(fence, a - hx, f, a - hx, b + hz); Fence(fence, a - hx, b + hz, a + hx, b + hz);
        if (bales) for (int i = 0; i < 7; i++) { double x, z; Point(a + R(-.85, .85) * hx, b + R(-.7, .8) * hz, x, z); if (!S.Built(x, z, 0) || true) { bool hit = false; S.BlocksNear(x, z, [&](const Block& q) { hit |= RectDist(x, z, q.X, q.Z, q.Angle, q.Hx, q.Hz, 0) < 1.6; }); if (!hit) AddAt(Bale, x, z, R(0, 6)); } }
    }

    void Lay(int k)
    {
        const Need n = needs[k]; S.Sites.push_back({ k, At, Side, Cx, Cz, (float)A, n.Hx }); const Surf lr = S.LowRoad(At); const Surf gravel = lr == Surf::Snow ? Surf::Snow : Surf::Gravel, hard = lr == Surf::Snow ? Surf::Snow : Surf::Tarmac; const int look = r.Next(1000); const int flip = Chance(.5) ? 1 : -1;
        auto flat = [&](double hx, double hz) { AddYard(0, 0, hx, hz, Surf::Grass, true); }; auto shut = [&](Lane* l, double t) { const Lane c = *l; Close(c, t, false); };
        auto mail = [&](double a) { Add(Mailbox, a, -n.Hz - n.Gap + 2.4, 0, r.Next(1000)); };
        switch (k)
        {
        case AtFuel:
            AddYard(0, 0, n.Hx, n.Hz, Map == Stage::Desert ? Surf::Gravel : hard, true); { Lane* l = Drive(-10.5, -8, 3.2, Map == Stage::Desert ? Surf::Gravel : hard); shut(l, 4.8); l = Drive(10.5, -8, 3.2, Map == Stage::Desert ? Surf::Gravel : hard); shut(l, 4.8); }
            if (Map == Stage::Desert) { Add(DesertShop, 0, 5.6, 0, look); Add(OldCanopy, 0, -.3, 0, look); Add(OldPump, -1.2, -3.6, 0, 0); Add(OldPump, 1.4, -3.6, 0, 1); Add(Tank, -9, 8, 90); Add(Drums, 7.2, 3.4, 20); Add(Tyres, 8.8, 6.0, 0, 1); Add(Tyres, -6.9, 3.2, 40); Park(12, 2, R(60, 120)); Add(PriceSign, 14 * flip, -6.6, 0, 1); }
            else { Add(Shop, 0, 5.8, 0, look); Add(Canopy, 0, -3.6, 0, look); Add(Pumps, 0, -3.6); Add(PriceSign, 14.2 * flip, -7.2, 0, 0); Add(Tyres, 8.0, 3.4, 0); Add(Drums, -8, 7.5, 10); Add(Tank, 11.5, 8.6, 0); Park(-12, 4, R(-8, 8)); if (Chance(.5)) Park(1.5, -.9, 90 + R(-5, 5)); }
            break;
        case AtFarm:
            flat(n.Hx, n.Hz); AddYard(1, -4.5, 14, 6, gravel, false); { Lane* l = Drive(-2, -7, 2.0, gravel); shut(l, 7.5); } mail(-6); Add(FarmHouse, -12.5, 5.2, 0, look); Add(Barn, 6.5, 7.6, 0, look); Add(Silo, 18.6, 8.5); if (Chance(.6)) Add(Silo, 18.4, 3.4);
            Add(Tractor, 4, -3.5, R(-50, 50), look); Add(Cart, 9.5, -3.6, R(-20, 20)); Park(-8.5, -3.6, R(70, 110)); Add(Firewood, -5.6, 9.6, 90); Add(Pallets, 14.5, -1.0, 12); for (int i = 0; i < 4; i++) Add(Bale, 16.6 + i % 2 * 1.5, -5.6 + i / 2 * 1.45, R(-4, 4)); Fence(RailFence, -20, -11, -7, -11); Fence(RailFence, -20, -11, -20, 6);
            Field(n.Hx + 27, 23, 15, 2, RailFence, lr != Surf::Snow); if (Chance(.6)) Field(-n.Hx - 25, 21, 14, 1, WireFence, lr != Surf::Snow); break;
        case AtCabin:
            flat(n.Hx, n.Hz); AddYard(3.5, -4, 5, 2.8, gravel, false); { Lane* l = Drive(4, -4, 1.8, gravel); shut(l, 7); } mail(7.5); Add(Map == 2 || lr == Surf::Snow ? RedHouse : LogCabin, -2.5, 2.8, R(-8, 8), look); Add(Firewood, 6.3, 5.0, R(-6, 6)); Park(5.5, -3.9, R(80, 100)); Add(PicnicTable, -7.5, -4.2, R(-20, 20)); if (Chance(.5)) Fence(RailFence, -10, -8, 0, -8); break;
        case AtSawmill:
            flat(n.Hx, n.Hz); AddYard(0, -1, n.Hx - 1, n.Hz - 2, gravel, false); { Lane* l = Drive(-8, -9, 2.6, gravel); shut(l, 5.5); } Add(MillShed, 3, 8, 0, look); for (int i = 0; i < 2; i++) Add(LogStack, -13.5, 9 - i * 8.0, R(-3, 3), i); Add(LogStack, 14, -8, R(-3, 3), 2);
            for (int i = 0; i < 6; i++) Add(Lumber, -1.5 + i % 3 * 4.9, -4.0 - i / 3 * 1.9, R(-2, 2), i); Add(Sawdust, 16.5, 4, 0); Add(Tractor, -3.5, .5, 70, look + 1); Add(Pallets, 16.5, -.5, 8); Park(-4.5, -10, 90); break;
        case AtLogs:
            flat(n.Hx, n.Hz); AddYard(0, -2, 9.5, 3, gravel, false); { Lane* l = Drive(-9.5 * flip, -2.4, 1.8, gravel); shut(l, 5.5); } Add(LogStack, 0, 2.6, R(-3, 3), look); if (Chance(.5)) Add(Tractor, 7.5 * flip, -2.3, 90 * flip + R(-10, 10), look + 1); else Add(Cart, 7.5 * flip, -2, 80); if (Chance(.5)) Add(HighSeat, -9.5, 3.5, 20); break;
        case AtStoneFarm:
            flat(n.Hx, n.Hz); AddYard(1, -4.5, 12, 4.5, gravel, false); { Lane* l = Drive(3, -5, 2.0, gravel); shut(l, 6.5); } Add(StoneHouse, -8.5, 4.5, 0, look); Add(StoneBarn, 7.5, 6.2, R(-4, 4), look); Add(Tractor, 10.5, -3.5, -60, look); Park(-3.5, -3.4, R(80, 100)); Add(Firewood, 15.4, 5, 90); Add(Drums, 0, 4.6, 15); Add(GatePost, .2, -n.Hz + .8); Add(GatePost, 5.8, -n.Hz + .8); Fence(VineWall, -16.5, -n.Hz + .8, -.2, -n.Hz + .8); Fence(VineWall, 6.2, -n.Hz + .8, 16.5, -n.Hz + .8); break;
        case AtChapel:
            flat(n.Hx, n.Hz); AddYard(0, -3.6, 2.2, 4.5, gravel, false); { Lane* l = Drive(0, -5, 1.4, gravel); shut(l, 6.8); } if (Country(At) == 6) Add(Chapel, 0, 3.6, 0, 1); else Add(Chapel, 0, 3.6, 0, 0); Add(WayCross, 6, -4.5, 0); if (Country(At) != 6) { Fence(VineWall, -n.Hx, -n.Hz + .6, -2.4, -n.Hz + .6); Fence(VineWall, 2.4, -n.Hz + .6, n.Hx, -n.Hz + .6); Fence(VineWall, -n.Hx, -n.Hz + .6, -n.Hx, n.Hz - 1); Fence(VineWall, n.Hx, -n.Hz + .6, n.Hx, n.Hz - 1); } break;
        case AtVines:
            AddYard(0, 0, n.Hx, n.Hz, Surf::Grass, false); { double x, z; Point(0, 0, x, z); Y = Ground(x, z); } Fence(VineWall, -n.Hx, -n.Hz + .6, n.Hx, -n.Hz + .6, 3, 6); for (double a = -n.Hx + 2; a < n.Hx - 1; a += 2.3) Fence(Vines, a, -n.Hz + 3.4, a, n.Hz - 1, 6, 7); if (Chance(.6)) { double x, z; Point(n.Hx + 7, 2, x, z); if (Off(x, z) > 9 && !S.Built(x, z, 5) && std::abs(Ground(x, z) - Y) < 2.5) { Y = Ground(x, z); AddYard(n.Hx + 7, 2, 4, 3.6, Surf::Grass, true); Add(HayBarn, n.Hx + 7, 2, 180, 1); } } break;
        case AtCafe:
            AddYard(0, 0, n.Hx, n.Hz, hard, true); { Lane* l = Drive(9, -7, 3, hard); shut(l, 5); } Add(Cafe, -3, 5.2, 0, look); for (int i = 0; i < 4; i++) Add(Table, -8.2 + i * 2.9, -1.6 + (i % 2) * -.9, R(0, 90), look + i); Park(8.5, 3.6, R(-6, 6)); Park(11.6, 3.4, 180 + R(-6, 6)); Add(TownSign, -13.5, -8.6, 0, look % 6); Add(GatePost, -14, -4); Add(Tyres, 13.6, 8, 0, 1); break;
        case AtRedFarm:
            flat(n.Hx, n.Hz); AddYard(0, -4, 12, 4, gravel, false); { Lane* l = Drive(0, -5, 2.0, gravel); shut(l, 7.5); } mail(3.6); Add(RedHouse, -10, 4, 0, look); Add(RedBarn, 8.2, 5.4, R(-3, 3), look); Add(Tractor, 3, -3.6, 55, look); Park(-5, -3.6, 90); Add(Firewood, -16.2, 5, 90); Add(Cart, 11.5, -3.6, 90); Field(n.Hx + 23, 19, 13, 2, RailFence, false); break;
        case AtBoats:
            flat(n.Hx, n.Hz); AddYard(0, -3, 10, 3, gravel, false); { Lane* l = Drive(3, -3.5, 1.9, gravel); shut(l, 6); } for (int i = 0; i < 3; i++) Add(BoatShed, -7 + i * 6.2, 3.2, 0, look + i); Add(Boat, 9.8, -3.5, 100); Add(Boat, -9.6, -3.8, R(60, 80), 1); Add(Drums, 10.6, 3, 0); break;
        case AtMotel:
            AddYard(0, 0, n.Hx, n.Hz, gravel, true); { Lane* l = Drive(12, -8, 3.2, gravel); shut(l, 5.2); } Add(Motel, -4, 6, 0, look); Add(MotelSign, 13.5, -5.8, R(-20, 20), look); Park(-11, 0, R(-6, 6)); if (Chance(.7)) Park(-1, .2, 180 + R(-6, 6)); Park(6, 0, R(-6, 6)); Add(Tank, 13, 8.6, 0); Add(Caravan, 16.5, 2.5, 85, 1); break;
        case AtRanch:
            flat(n.Hx, n.Hz); AddYard(2, -3, 14, 6.5, gravel, false); { Lane* l = Drive(0, -7, 2.2, gravel); shut(l, 5.5); } Add(RanchGate, 0, -n.Hz - .6, 0, look); Fence(RailFence, -30, -n.Hz - .6, -3.9, -n.Hz - .6); Fence(RailFence, 3.9, -n.Hz - .6, 30, -n.Hz - .6); Add(Adobe, -9, 6, 0, look); Add(HayBarn, 9, 7.5, 0, 2); Add(WindPump, 15.5, 4.5, 30); Add(Tank, 1.5, 9.5, 0, 1); Park(-2.5, -2, R(0, 180)); Add(Cart, 12, -4, 60); for (int i = 0; i < 3; i++) Add(Bale, 5.0 + i * 1.5, 3.6, R(-4, 4)); break;
        case AtTrailer:
            flat(n.Hx, n.Hz); AddYard(0, -3, 10, 3, gravel, false); { Lane* l = Drive(5, -3.5, 1.9, gravel); shut(l, 7); } mail(8); Add(Trailer, -2, 2.6, R(-5, 5), look); Park(7, -2.6, R(50, 130)); Add(Tank, 7.6, 3.6, 90); Add(Tyres, -9.5, -1, 0); Add(Drums, -8.8, -3.6, 30); Add(PicnicTable, .5, -3.4, 15); Fence(WireFence, -n.Hx, -n.Hz - 2, n.Hx, -n.Hz - 2); break;
        case AtWater:
            flat(n.Hx, n.Hz); AddYard(0, -2, 6, 4, gravel, false); { Lane* l = Drive(-3, -4, 1.7, gravel); shut(l, 6.5); } Add(WaterTower, -3, 2.5, 0, look); Add(WindPump, 5.5, 3.5, 40); Add(Tank, 3.5, -3, 0, 1); Fence(WireFence, -n.Hx, -n.Hz, n.Hx, -n.Hz); Add(Billboard, n.Hx + 9, -n.Hz + 1, -18 * Side, r.Next(4)); break;
        case AtBoard: Add(Billboard, 0, 0, -24 * Side, r.Next(4)); break;
        case AtHut:
            flat(n.Hx, n.Hz); AddYard(0, -4, n.Hx - 1, 3.4, gravel, false); { Lane* l = Drive(7, -4.5, 2.2, gravel); shut(l, 4.5); } Add(AlpHut, -3.5, 3.2, 0, look); Park(7, -3, 95); Park(10.6, -3.2, 85); Add(PicnicTable, -9.6, -4, 0); Add(PicnicTable, -6, -4.6, 8); Add(Firewood, 3.8, 5.2, 90); Add(SignPost, 3, -7.2, 0, 12 + r.Next(2)); break;
        case AtHay: flat(n.Hx, n.Hz); Add(HayBarn, -5, 1.5, R(-12, 12), 0); Add(HayBarn, 6.5, 2.2, R(-15, 15), 0); Fence(RailFence, -n.Hx, -n.Hz + .3, n.Hx, -n.Hz + .3); Add(Cart, 1, -1.5, 75); break;
        case AtRefuge: flat(n.Hx, n.Hz); AddYard(0, -3, 3, 2.6, gravel, false); { Lane* l = Drive(0, -3, 1.3, gravel); shut(l, 5.8); } Add(Refuge, 0, 1.6, 0, look); Add(SignPost, 4.5, -3.5, 0, 13); Add(Firewood, 5.2, 1.8, 90); break;
        case AtLift:
        {
            flat(n.Hx, n.Hz); AddYard(0, -3.5, n.Hx - 1, 3, gravel, false); { Lane* l = Drive(-6, -4, 2.2, gravel); shut(l, 5); } Add(LiftStation, 3, 2, 0, look); Park(-7, -1.5, 5); Park(-3.8, -1.4, 0); Add(TownSign, 8.8, -5.6, 0, 7);
            // The rope goes straight up (or down) the mountain behind the house.
            double lx, lz; Point(3, 8.6, lx, lz); double ly = Y + 4.5; for (int i = 0; i < 4; i++) { double x, z; Point(3, 2.2 + (i + 1) * 44, x, z); if (Off(x, z) < 12 || x < S.GX + 20 || x > S.GX + S.GW * 4 - 24 || z < S.GZ + 20 || z > S.GZ + S.GH * 4 - 24) break; AddYard(3, 2.2 + i * 44 + 22, 4.5, 22, Surf::Grass, false); const double gy = Ground(x, z); Prop& py = AddAt(LiftPylon, x, z, A); py.Y = (float)gy; const double ty = gy + 9.2, run = i ? 44 : 37.6; Prop& c = AddAt(LiftCable, lx, lz, A - HalfTurn / 2); c.Y = (float)ly; c.Pitch = (float)std::atan2(ty - ly, run); c.Long = (float)std::hypot(run, ty - ly);
                for (int q = 0; q < 2; q++) for (double t : { .25, .75 }) { const double tt = t + (q ? .12 : 0), side = q ? 1.6 : -1.6; Prop& h = AddAt(LiftChair, lx + (x - lx) * tt + std::cos(A) * side, lz + (z - lz) * tt + std::sin(A) * side, A); h.Y = (float)(ly + (ty - ly) * tt - .75 * 4 * tt * (1 - tt)); } lx = x; lz = z; ly = ty; }
            break;
        }
        case AtView: AddYard(0, 0, n.Hx, n.Hz, gravel, true); { Lane* l = Drive(-7, -1, 2.6, gravel); shut(l, 3.6); l = Drive(7, -1, 2.6, gravel); shut(l, 3.6); } Add(PicnicTable, -3, 1.6, 4); Add(PicnicTable, 2, 1.8, -7); Park(6.6, 1.4, 90); Add(WayCross, -8.6, 2.6, 0); Add(TownSign, 0, 3.4, 0, 6); Fence(RailFence, -n.Hx, n.Hz - .4, n.Hx, n.Hz - .4); break;
        default: break;
        }
    }

    /// Which country it looks like at a place: the number of a map. All Surfaces has some of each.
    int Country(double s) const { if (Map != 3) return Map; return S.Trend(Surf::Snow, s) > .5 ? 2 : S.Trend(Surf::Tarmac, s) > .5 ? 1 : 0; }

    /// A side road that leaves the stage road here, bends away and ends out of sight.
    bool Junction(double s, int side)
    {
        if (s < S.StartS + 110 || s > S.FinishS - 240) return false; const bool high = S.Country == Land::Alpine, dry = S.Country == Land::Desert;
        for (double q = s - 45; q < s + 45; q += 3) { const double k = S.K[Clampi((int)q, 0, S.N - 1)] * side; if (k > .009 || k < -.02) return false; }
        for (auto& f : S.Feats) if (f.Kind == FK::Jump && s > f.S0 - 25 && s < f.S0 + 90) return false;
        for (auto& o : S.Notes) if (o.Dir && o.Severity <= 4 && s > o.S - 22 && s < o.End + 22) return false;
        const int i = (int)s; double h = S.H[i] + side * HalfTurn / 2 + (high ? (Chance(.5) ? 1 : -1) * R(.35, .85) : R(-.42, .42)), x, z; S.At(s, side * (S.HW[i] - .1), x, z); const double len = dry ? R(95, 150) : R(62, 92), turn = (Chance(.5) ? 1 : -1) * R(.010, .026), from = R(16, 26), fall = R(-.05, .02);
        const Surf lr = S.LowRoad(s); Lane l; l.S = s; l.Side = side; l.HW = (float)(lr == Surf::Tarmac ? R(2.1, 2.7) : R(1.9, 2.5)); l.Road = lr == Surf::Tarmac ? Chance(.6) ? Surf::Tarmac : Surf::Gravel : lr; double y = S.YAt(s) - .10, grade = 0;
        for (double t = 0; t <= len; t += 2)
        {
            double at; const double off = Off(x, z, &at); if (t > 2 && off < std::min(t * (high ? .42 : .62), high ? 13.0 : 20.0)) return false; if (x < S.GX + 40 || z < S.GZ + 40 || x > S.GX + S.GW * 4 - 44 || z > S.GZ + S.GH * 4 - 44 || S.Built(x, z, 9)) return false;
            const double b = S.BaseAt(x, z); if (t > 6 && std::abs(b - y) > (high ? t < 16 ? 5 : 10 : 2.6)) return false; if (high && t > 4) for (int e : { -1, 1 }) if (S.BaseAt(x + std::cos(h) * e * 5, z + std::sin(h) * e * 5) - y > 2.4) return false;      // no deep cuttings into the mountain
            l.X.push_back((float)x); l.Z.push_back((float)z); l.Y.push_back((float)y);
            const double most = high ? t < 14 ? .08 : .15 : .10, want = Clampd((b - y) / 14 + (t > 20 ? fall : 0), -most, most); grade += Clampd(want - grade, -.018, .018); if (t > 4) y += grade * 2;
            h += t > from ? turn * 2 : 0; x += std::sin(h) * 2; z -= std::cos(h) * 2;
        }
        const int c = Country(s); Side = side; At = s; A = S.H[i] + side * HalfTurn / 2; S.At(s, side * (S.HW[i] + 10), Cx, Cz); Y = l.Y[5]; double cx, cz; S.At(s, side * (S.HW[i] + 12), cx, cz); S.Sites.push_back({ AtJunction, s, side, cx, cz, (float)A, 8 });
        const Lane k = *Keep(l); Close(k, 7.2, true);
        auto on = [&](double t, double across, double& px, double& pz) { const int q = Clampi((int)(t / 2), 0, (int)k.X.size() - 2); const double e = std::atan2((double)k.Z[q + 1] - k.Z[q], (double)k.X[q + 1] - k.X[q]); px = k.X[q] - std::sin(e) * across; pz = k.Z[q] + std::cos(e) * across; return e; };
        double px, pz; const int e = Chance(.5) ? 1 : -1;
        if (Chance(.75)) for (int q = 0; q < 6; q++)
        {
            const double a = on(R(13, 17), -e * .5, px, pz) + HalfTurn / 2 + R(-.25, .25) + (Chance(.3) ? 1.2 : 0); double lo = 1e9, hi = -1e9; for (int u : { -1, 1 }) for (int v : { -1, 1 }) { const double w = Ground(px + std::cos(a) * u - std::sin(a) * v * 2.2, pz + std::sin(a) * u + std::cos(a) * v * 2.2); lo = std::min(lo, w); hi = std::max(hi, w); }
            if (hi - lo < .65) { AddAt(Car, px, pz, a, (Chance(.5) ? 11 : 31) + 100 * r.Next(7) + 10000); break; }      // with all its wheels on the ground
        }
        // The post with the arrows stands in the corner, its face to the cars that come.
        S.At(s - 7.2, side * (S.HW[i] + 2.6), px, pz); AddAt(SignPost, px, pz, S.H[i], (c == 1 ? 4 : c == 2 ? 8 : c == 5 ? 16 : c == 6 ? 12 : 0) + (side > 0 ? 0 : 1) + 2 * r.Next(2));
        if (c == 1 && Chance(.6)) { S.At(s + 9.5, side * (S.HW[i] + 7.4), px, pz); if (!S.Built(px, pz, 1)) AddAt(WayCross, px, pz, A); } if ((c == 0 || c == 2) && Chance(.55)) { S.At(s + 12, side * (S.HW[i] + 8.2), px, pz); if (!S.Built(px, pz, 1.4) && std::abs(Ground(px, pz) - S.YAt(s)) < 1) AddAt(BusStop, px, pz, A, r.Next(100)); }
        if (c == 5 || c == 0) for (int q = 0; q < 1 + r.Next(3); q++) { on(4.2, 0, px, pz); const double a = S.H[i]; AddAt(Mailbox, px + std::sin(a) * (5.6 + q * .5) * 1, pz - std::cos(a) * (5.6 + q * .5), A, r.Next(1000)); }
        return true;
    }

    /// Poles with wires along one side of the road.
    void Line(double s0, double s1, int side)
    {
        int last = -1; const bool cross = false; (void)cross;
        for (double s = s0; s < s1; s += R(40, 47))
        {
            bool ok = false; double x = 0, z = 0; for (double q : { 0.0, 5.0, -5.0, 10.0, -10.0 }) { const int i = (int)(s + q); S.At(s + q, side * (S.HW[i] + 8.6), x, z); const double k = S.K[i] * side; if (k < .012 && !S.Built(x, z, 1.6) && std::abs(Ground(x, z) - S.YAt(s + q)) < 4) { ok = true; break; } }
            if (!ok) { last = -1; continue; } const int id = (int)S.Props.size(); double a = S.H[(int)s]; const double y = Ground(x, z);
            if (last >= 0)
            {
                const Prop was = S.Props[last]; const double dx = x - was.X, dz = z - was.Z, run = std::hypot(dx, dz), ty = y - was.Y; a = std::atan2(dx, -dz); AddAt(Pole, x, z, a, r.Next(1000));
                Prop& w = AddAt(Wire, was.X, was.Z, std::atan2(dz, dx)); w.Y = was.Y + 7.72f; w.Pitch = (float)std::atan2(ty, run); w.Long = (float)std::hypot(run, ty);
                Yard g{}; g.X = (x + was.X) / 2; g.Z = (z + was.Z) / 2; g.Y = was.Y; g.Hx = (float)(run / 2); g.Hz = 2.4f; g.Angle = (float)std::atan2(dz, dx); g.Road = Surf::Grass; g.Flat = false; S.Yards.push_back(g); S.Cover((int)S.Yards.size() * 2 - 2, std::min(x, was.X) - 3, std::min(z, was.Z) - 3, std::max(x, was.X) + 3, std::max(z, was.Z) + 3);
            }
            else AddAt(Pole, x, z, a, r.Next(1000)); last = id;
        }
    }

    void All()
    {
        static const std::vector<int> deck0{ AtFarm, AtFuel, AtCabin, AtSawmill, AtLogs, AtCabin, AtFarm, AtLogs, AtCabin }, deck1{ AtStoneFarm, AtFuel, AtChapel, AtVines, AtCafe, AtStoneFarm, AtVines, AtVines, AtCafe }, deck2{ AtRedFarm, AtFuel, AtCabin, AtBoats, AtLogs, AtRedFarm, AtCabin, AtLogs }, deck5{ AtFuel, AtMotel, AtRanch, AtTrailer, AtWater, AtBoard, AtTrailer, AtRanch, AtBoard, AtWater }, deck6{ AtHut, AtHay, AtRefuge, AtLift, AtView, AtHay, AtChapel, AtHay, AtView, AtRefuge };
        auto deck = [&](int c) { std::vector<int> d = c == 1 ? deck1 : c == 2 ? deck2 : c == 5 ? deck5 : c == 6 ? deck6 : deck0; r.Shuffle(d); return d; };
        const double a0 = S.StartS + 90, a1 = S.FinishS - 240; std::vector<double> taken; auto far = [&](double s, double least) { for (double t : taken) if (std::abs(t - s) < least) return false; return true; };
        // Side roads first: they need the most room. Then the places, each in a stretch of its own, with empty country between.
        const int roads = 2 + r.Next(4); for (int i = 0, tries = 0; i < roads && tries < (Map == 6 ? 3000 : 900); tries++) { const double s = R(a0, a1); if (far(s, 620) && Junction(s, Chance(.5) ? 1 : -1)) { taken.push_back(s); i++; } }
        const int want = (int)Clampd((a1 - a0) / R(740, 1050), 6, 13); std::vector<int> decks[7]; std::vector<int> once;
        for (int i = 0; i < want; i++)
        {
            bool done = false; const double s0 = a0 + (a1 - a0) * i / want, s1 = a0 + (a1 - a0) * (i + 1) / want;
            for (int pass = 0; pass < 4 && !done; pass++)
            {
                const int c = Country((s0 + s1) / 2); if (decks[c].empty()) decks[c] = deck(c); const int k = decks[c].back(); bool again = k == AtFuel || k == AtMotel || k == AtCafe || k == AtSawmill || k == AtLift || k == AtBoats; if (again) again = std::find(once.begin(), once.end(), k * 10 + c) != once.end(); if (again) { decks[c].pop_back(); pass--; continue; }
                for (int q = 0; q < 46 && !done; q++) { const double s = R(s0, s1); const int sd = Chance(.5) ? 1 : -1; if (Country(s) != c || !far(s, 260)) continue; if (k == AtView) { double vx, vz; S.At(s, sd * 45, vx, vz); if (S.BaseAt(vx, vz) > S.YAt(s) - 6) continue; } if (!Fits(needs[k], s, sd, k != AtVines)) continue;      // a view looks down into the valley
                    Lay(k); taken.push_back(s); once.push_back(k * 10 + c); done = true; }
                if (done) decks[c].pop_back(); else if (decks[c].size() > 1) std::swap(decks[c].back(), decks[c][r.Next((int)decks[c].size() - 1)]);
            }
        }
        // Power lines for part of the way, and single things in between.
        if (Map != Stage::Mountain || true) for (double s = a0 + R(0, 900); s < a1 - 300;) { const double len = R(350, 1250); Line(s, std::min(s + len, a1), Chance(.5) ? 1 : -1); s += len + R(500, 1900); }
        for (double s = a0 + R(50, 400); s < a1; s += R(260, 800))
        {
            const int side = Chance(.5) ? 1 : -1, i = (int)s, c = Country(s); if (!far(s, 70) || S.K[i] * side > .01) continue; double x, z; const double out = R(7.6, 11); S.At(s, side * (S.HW[i] + out), x, z); if (S.Built(x, z, 2.5) || std::abs(Ground(x, z) - S.YAt(s)) > 1.3) continue; A = S.H[i] + side * HalfTurn / 2; const double q = r.NextDouble();
            switch (c)
            {
            case 1: AddAt(q < .5 ? WayCross : q < .75 ? Firewood : TownSign, x, z, A + (q >= .75 ? -side * HalfTurn / 2 : 0), r.Next(1000) % 6); break;
            case 2: AddAt(q < .5 ? Firewood : q < .8 ? HighSeat : Lumber, x, z, A + R(-.2, .2), r.Next(1000)); break;
            case 5: AddAt(q < .35 ? Drums : q < .7 ? Tyres : Cart, x, z, A + R(-1, 1), r.Next(1000)); break;
            case 6: AddAt(q < .5 ? WayCross : Firewood, x, z, A, r.Next(1000)); break;
            default: AddAt(q < .45 ? Firewood : q < .8 ? HighSeat : Lumber, x, z, A + R(-.2, .2), r.Next(1000)); break;
            }
        }
        // Tall stakes that show the snow plough the way.
        if (Map == 2 || Map == 6) for (double s = a0 + R(0, 300); s < a1;) { const double to = s + R(300, 900); for (; s < to && s < a1; s += 28) { const int i = (int)s; if (Map == 6 && S.YAt(s) < S.TreeLine * .8) continue; for (int side = -1; side <= 1; side += 2) { double x, z; S.At(s, side * (S.HW[i] + 1.5), x, z); if (!S.Built(x, z, .8)) AddAt(SnowPole, x, z, S.H[i]); } } s += R(200, 900); }
    }
};
}

void Stage::PlaceSites(int map, int seed)
{
    if (map == Lab) return; PW = (int)((GW - 1) * Cell / Patch) + 1; PH = (int)((GH - 1) * Cell / Patch) + 1; patchOf.assign((size_t)PW * PH, -1);
    roadside::Builder(*this, map, seed).All(); std::sort(Sites.begin(), Sites.end(), [](const Site& a, const Site& b) { return a.S < b.S; });
}
}
