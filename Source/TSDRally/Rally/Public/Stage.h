// The road: centreline, height, surfaces, bumps, trees, pace notes, and the average-speed scoring.
#pragma once
#include "Num.h"
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace rally
{
enum class Surf : uint8_t { Gravel, Tarmac, Grass, Snow, Ice, Sand };
/// What the country is like.
enum class Land : uint8_t { Forest, Desert, Alpine };
enum class FK : uint8_t { Washboard, Potholes, Ridge, Stones, Jump, Cobbles, Joints, LooseGravel, Smooth, Ice, Sand };

/// A stretch of road with a deliberate bump pattern. Side: -1 left half, 0 both, +1 right half.
struct Feat { FK Kind; double S0, S1, Amp, Lam = 1; int Side = 0; std::string Name; };
struct Note { double S; std::string Text; int Dir = 0, Severity = 0; double End = 0; };
struct Contact { Surf Type = Surf::Gravel; double S = 0, D = 0; float Mu = 0, Px = 0, Py = 0, Slide = 0, Roll = 0; };
struct Tree { float X, Y, Z, Scale; };
/// Something solid at the start or finish: a round bar of radius R from A to B, reaching up to Top. Give: how hard it is on the car, 1 like a tree.
struct Fence { enum Sort { Barrier, ArchLeg } Kind; double Ax, Az, Bx, Bz, S; float R, Top, Give; int Side; };
/// What stands beside the road away from start and finish: see Private/Sites.inl. Angle is a turn about the vertical like H: a thing's own x axis points along (cos, sin) in X and Z, its z axis, where its front is, along (-sin, cos).
/// Something solid there: middle on the ground, half sizes, top above Y. Give: 1 hard as a wall, less for what yields, like a fence.
struct Block { double X, Z; float Y, Hx, Hz, Angle, Top, Give; int Of = -1; };      // Of: its Prop
/// One thing of a kind (an index into Stage::Thing). Pitch: how it leans to follow the ground along its x axis, radians. Look: colour or design. Snow: how white it is, 0 to 1.
struct Prop { int Kind; double X, Z; float Y, Angle, Pitch; int Look; float Snow, Long; };
/// A side road or a drive: points 2 m apart, the first on the edge of the stage road. Half width without the splay at its mouth.
struct Lane { double S; int Side; float HW; Surf Road; std::vector<float> X, Z, Y; };
/// A rounded rectangle of flat ground. Road Grass: flat, but not paved.
struct Yard { double X, Z; float Y, Hx, Hz, Angle; Surf Road; bool Flat; };
/// A place: where its drive or side road leaves the stage road, and the middle of its yard.
struct Site { int Kind; double S; int Side; double X, Z; float Angle, R; };
struct Cast { double S; int Kmh; };
struct Part { double S; Surf Road; std::string Name; };
struct Seg { double Len, Ang; };

namespace roadside { struct Builder; }
class Scatter;

class RALLYCORE_API Stage
{
public:
    static constexpr double Cell = 4, JumpH = 0.70, JumpL = 1.6, MixLen = 1000;
    static constexpr int Lab = 4, Desert = 5, Mountain = 6, Maps = 7;

    std::string Name, Blurb;
    int N = 0;
    std::vector<double> X, Z;
    std::vector<float> Y, H, K, HW;                  // height, heading, curvature, half width
    Surf Road = Surf::Gravel;
    std::vector<Feat> Feats;
    std::vector<Note> Notes;
    std::vector<Tree> Trees;
    std::vector<Fence> Fences;                       // sorted by S; what is drawn there is placed from the same list
    std::vector<Site> Sites; std::vector<Lane> Lanes; std::vector<Yard> Yards; std::vector<Prop> Props;
    std::vector<Block> Blocks;                       // everything solid among the Props; BlocksNear finds them by place
    static constexpr double GridS = 63;                // where the car stands before the start, with real road behind it
    double StartS = GridS + 9, FinishS = 0;
    std::vector<Cast> Casts;
    std::vector<double> Controls;
    int Seed = 0, Pace = 0;
    bool Wet = false;                                // it rains: tarmac, gravel and grass give less grip
    Land Country = Land::Forest;
    double TreeLine = 1e9, SnowLine = 1e9;           // heights above which no tree grows and snow lies all year
    std::vector<Part> Parts;                         // empty unless the surface changes along the way
    double GX = 0, GZ = 0;
    int GW = 0, GH = 0;
    std::vector<float> Base;                         // height of the land away from the road

    bool Timed() const { return !Casts.empty(); }
    /// For free driving: the same road without average speeds and controls.
    void Untime() { Casts.clear(); Controls.clear(); Notes.erase(std::remove_if(Notes.begin(), Notes.end(), [](const Note& n) { return n.Text.rfind("AVERAGE ", 0) == 0; }), Notes.end()); }
    bool Mixed() const { return !Parts.empty(); }
    int CastAt(double s) const;
    Surf RoadAt(double s, double d = 0) const;
    /// The slipperier of the surfaces around s, for judging speed.
    Surf LowRoad(double s) const;
    /// How much of its dry grip a surface keeps in the rain. Snow and ice stay as they are: there it snows.
    static float Soaked(Surf r) { return r == Surf::Tarmac ? 0.76f : r == Surf::Gravel ? 0.86f : r == Surf::Grass ? 0.80f : 1; }
    /// The grip to count on around s, for judging speed.
    double GripAt(double s) const { Surf l = LowRoad(s); double mu = l == Surf::Tarmac ? 0.95 : l == Surf::Snow ? 0.52 : 0.7; return Wet ? mu * Soaked(l) * (l == Surf::Gravel ? 0.94 : 1) : mu; }
    /// How much of one surface shows at a place, 0 to 1, patch by patch.
    double Share(Surf r, double s, double d, double soft = 0.1) const;
    /// The same without patches: an even fade along each mixed stretch.
    double Trend(Surf r, double s) const;
    /// How icy the road is, 0 packed snow to 1 bare ice. Graphics and physics share it.
    double IceAt(double s, double d) const { return Spread(FK::Ice, s, d); }
    /// How deep in blown sand the road is, 0 to 1.
    double SandAt(double s, double d) const { return Country == Land::Desert ? Spread(FK::Sand, s, d) : 0; }
    /// Old snow on open mountain land, 0 to 1.
    double SnowOn(double x, double z, double y) const;
    /// How many of the trees of the valley still grow at this height, 0 to 1.
    double Growth(double x, double z, double y) const;
    /// Flat-topped hills of the desert, metres.
    static double Mesa(double x, double z);
    const std::vector<int>& Near(double s) const;    // indices into Feats

    void Locate(double x, double z, int& n, double& s, double& d, double& over) const;
    double Height(double x, double z, Contact& c, bool fine = true) const;
    double HeightSD(double s, double d, double x, double z, bool fine, double over = 0) const;
    template <class F> void TreesNear(double x, double z, F&& f) const
    {
        for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++)
        { auto it = treeHash.find(HashKey(x + a * 8, z + b * 8)); if (it != treeHash.end()) for (int i : it->second) f(Trees[i]); }
    }
    /// Everything solid that reaches to within 4 m of a place, each once.
    template <class F> void BlocksNear(double x, double z, F&& f) const
    { auto it = blockHash.find(HashKey(x, z)); if (it != blockHash.end()) for (int i : it->second) f(Blocks[i]); }
    /// Adds all that stands beside the road to what a car can hit. Of: which of the Props each one is, and which are the knocked over or away.
    void Stand(Scatter& to, std::vector<int>& of) const;
    /// The name of a kind of thing, which is also that of its model; null past the last one.
    static const char* Thing(int kind);
    static const char* PlaceName(int kind);
    /// Metres to the nearest side road, drive or yard, less than 0 on it, 99 when far. Lay, if asked for: how far across and along the lane, its surface.
    struct Paving { double Across = 50, Along = 0; Surf Road = Surf::Gravel; };
    double PaveDist(double x, double z, Paving* lay = nullptr) const;
    /// How much of the verge is left at a place beside the road, 1 away from side roads.
    double Wild(double s, double d) const;
    /// True in or near anything built, with this much room round it.
    bool Built(double x, double z, double room) const;
    const std::string* FeatureAt(double s) const;

    double BaseAt(double x, double z) const;         // height of the land, without the road
    static double Noise(double x, double y, int seed = 0);
    static double R01(int a, int b, int c = 0);
    /// The arches are stretched sideways by this much to fit the road.
    static double ArchWide(double hw) { return std::max(0.8, (hw + 1.1) / 5.2); }
    /// Where to stop after the finish: the red board. Far enough to get there gently, even on ice.
    double StopS() const { return FinishS + 130; }
    /// Straight road left after the finish, to stop on.
    static double RunOff(const std::string& name) { return name == MapName(Lab) ? 90 : 200; }
    void At(double s, double d, double& x, double& z) const;
    template <class F> void FencesNear(double s, F&& f) const { if (s < StartS + 60 || s > FinishS - 60) for (auto& w : Fences) if (std::abs(w.S - s) < 12) f(w); }
    static const char* MapName(int id);
    static const char* MapBlurb(int id);
    /// Rally stages with a new road for every seed, except Lab: that is the haptics strip.
    static std::unique_ptr<Stage> Make(int id, int seed, int pace = 0, bool wet = false);

private:
    std::vector<int> nearest;
    std::vector<std::vector<int>> featIdx;
    std::unordered_map<int64_t, std::vector<int>> treeHash, blockHash;
    // Which yards (even numbers) and lanes (odd) shape the land in each square of 32 m.
    static constexpr double Patch = 32; int PW = 0, PH = 0; std::vector<int16_t> patchOf; std::vector<std::vector<int>> patches;
    int PatchAt(double x, double z) const { const int i = (int)((x - GX) / Patch), j = (int)((z - GZ) / Patch); return patchOf.empty() || i < 0 || j < 0 || i >= PW || j >= PH ? -1 : patchOf[(size_t)j * PW + i]; }
    void Cover(int id, double x0, double z0, double x1, double z1); double LaneDist(const Lane& l, double x, double z, double* y, double* across, double* along) const; double Shaped(double x, double z, double ad) const;
    void PlaceSites(int map, int seed);
    friend struct roadside::Builder;

    Stage(std::string name, std::string blurb, Surf road, const std::vector<Seg>& segs, float hw, const std::function<double(double)>& elev, std::vector<Feat> feats,
          double hills, double treeDensity, const std::function<float(double)>& width, std::vector<Part> parts, Land country = Land::Forest, double treeLine = 1e9, double snowLine = 1e9, int map = Lab, int seed = 0);
    double Into(int i, double s, double d, double soft) const;
    double Spread(FK kind, double s, double d) const;
    void IndexFeats(); void BuildGrid(double hills); void BuildNotes(); void PlantTrees(double density); void PutFences();
    double D2(int n, double x, double z) const { double a = X[n] - x, b = Z[n] - z; return a * a + b * b; }
    double YAt(double s) const; double Relief(double s, double d, double hw, bool fine) const;
    static int64_t HashKey(double x, double z) { return (int64_t)(((uint64_t)(int64_t)std::floor(x / 8) << 32) ^ (uint32_t)(int)std::floor(z / 8)); }
    static std::unique_ptr<Stage> Generate(int map, int seed, int pace, bool wet);
    static bool Clear(const std::vector<Seg>& segs);
};

/// How hard a run is. Times is against an easy cruise; Push is how much faster in the bends a tidy driver must be to keep up; Open is how wide the bends are drawn.
struct Pace { const char* Name; double Times, Push, Open; };

/// Time-Speed-Distance scoring: hidden controls compare your time with the perfect time, and every second early or late costs a point.
class RALLYCORE_API Tsd
{
public:
    static constexpr double Zero = 0.25, Most = 60;
    static constexpr int Levels = 4;
    static const Pace Paces[Levels];
    struct Pass { double S, Late, Points; };
    std::vector<Pass> Passed;
    double Late = 0, Time = 0;
    bool Practice = false, Auto = false;

    explicit Tsd(const Stage& s);
    double Points() const { double t = 0; for (auto& p : Passed) t += p.Points; return t; }
    bool Done() const { return next >= (int)st.Controls.size(); }
    double Ideal(double s) const;
    static float Skill(int pace);
    static double Score(double late);
    /// Call every step. Returns true, and fills p, when a control was just passed.
    bool Step(double s, double time, Pass& p);
    /// The speed in m/s that brings a driver back to the perfect time from here.
    double Cap(double s) const;
    void Jump(double s, double time);
    /// The clock runs from the word go, and a car needs a moment to get going: this many seconds are not counted.
    static constexpr double Launch = 1.6; void Standing() { offset = Launch; }
    static void Lay(Stage& st, int seed, int pace);

private:
    const Stage& st; std::vector<double> ideal; double offset = 0; int next = 0;
};
}
