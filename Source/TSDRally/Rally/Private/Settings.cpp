#include "../Public/Settings.h"
#include "Json.h"      // event: Node moved there, so that results.json can use this code too
#include <charconv>
#include <cstdio>
#include <cstring>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace rally
{
namespace settingsjson
{
void AppendUtf8(std::string& s, uint32_t c)
{
    if (c < 0x80) s += (char)c;
    else if (c < 0x800) { s += (char)(0xC0 | c >> 6); s += (char)(0x80 | (c & 63)); }
    else if (c < 0x10000) { s += (char)(0xE0 | c >> 12); s += (char)(0x80 | (c >> 6 & 63)); s += (char)(0x80 | (c & 63)); }
    else { s += (char)(0xF0 | c >> 18); s += (char)(0x80 | (c >> 12 & 63)); s += (char)(0x80 | (c >> 6 & 63)); s += (char)(0x80 | (c & 63)); }
}

/// Strict JSON: no comments, no trailing commas, at most 64 levels.
class Reader
{
    const char* P;
    const char* End;
    void Space() { while (P < End && (*P == ' ' || *P == '\t' || *P == '\r' || *P == '\n')) P++; }
    bool Word(const char* w) { size_t n = std::strlen(w); if ((size_t)(End - P) < n || std::memcmp(P, w, n) != 0) return false; P += n; return true; }
    bool Digits() { const char* a = P; while (P < End && *P >= '0' && *P <= '9') P++; return P > a; }
    bool Hex4(uint32_t& v)
    {
        if (End - P < 4) return false;
        v = 0;
        for (int i = 0; i < 4; i++, P++)
        {
            char c = *P; int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
            if (d < 0) return false;
            v = v * 16 + (uint32_t)d;
        }
        return true;
    }
    bool Str(std::string& out)
    {
        if (P >= End || *P != '"') return false;
        P++; out.clear();
        while (P < End)
        {
            char c = *P++;
            if (c == '"') return true;
            if ((unsigned char)c < 0x20) return false;
            if (c != '\\') { out += c; continue; }
            if (P >= End) return false;
            switch (*P++)
            {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '/': out += '/'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u':
            {
                uint32_t u, low;
                if (!Hex4(u) || (u >= 0xDC00 && u < 0xE000)) return false;
                if (u >= 0xD800 && u < 0xDC00)
                {
                    if (!Word("\\u") || !Hex4(low) || low < 0xDC00 || low > 0xDFFF) return false;
                    u = 0x10000 + ((u - 0xD800) << 10) + (low - 0xDC00);
                }
                AppendUtf8(out, u); break;
            }
            default: return false;
            }
        }
        return false;
    }
    bool Value(Node& n, int depth)
    {
        Space(); if (P >= End) return false;
        if (*P == '"') { n.Type = Kind::String; return Str(n.Text); }
        if (*P == '{' || *P == '[')
        {
            bool obj = *P == '{'; char close = obj ? '}' : ']'; n.Type = obj ? Kind::Object : Kind::Array;
            if (depth >= 64) return false;
            P++; Space(); if (P < End && *P == close) { P++; return true; }
            for (;;)
            {
                if (obj) { std::string key; Space(); if (!Str(key)) return false; Space(); if (P >= End || *P++ != ':') return false; n.Keys.push_back(std::move(key)); }
                n.Items.emplace_back(); if (!Value(n.Items.back(), depth + 1)) return false;
                Space(); if (P >= End) return false;
                char c = *P++; if (c == close) return true;
                if (c != ',') return false;
            }
        }
        if (*P == 't') { n.Type = Kind::True; return Word("true"); }
        if (*P == 'f') { n.Type = Kind::False; return Word("false"); }
        if (*P == 'n') { n.Type = Kind::Null; return Word("null"); }
        const char* a = P; n.Type = Kind::Number;
        if (*P == '-') P++;
        if (P < End && *P == '0') P++; else if (!Digits()) return false;
        if (P < End && *P == '.') { P++; if (!Digits()) return false; }
        if (P < End && (*P == 'e' || *P == 'E')) { P++; if (P < End && (*P == '+' || *P == '-')) P++; if (!Digits()) return false; }
        n.Text.assign(a, P); return true;
    }
public:
    explicit Reader(const std::string& s) : P(s.data()), End(s.data() + s.size()) { if (s.size() >= 3 && std::memcmp(P, "\xEF\xBB\xBF", 3) == 0) P += 3; }
    bool Read(Node& root) { if (!Value(root, 0)) return false; Space(); return P == End; }
};

/// Quotes and escapes the way .NET does: everything outside plain ASCII, and the characters HTML cares about, as \uXXXX.
void WriteString(std::string& o, const std::string& s)
{
    auto unit = [&](uint32_t v) { char b[8]; std::snprintf(b, sizeof b, "\\u%04X", v); o += b; };
    o += '"';
    for (size_t i = 0; i < s.size();)
    {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x80)
        {
            i++;
            switch (c)
            {
            case '\b': o += "\\b"; break;
            case '\t': o += "\\t"; break;
            case '\n': o += "\\n"; break;
            case '\f': o += "\\f"; break;
            case '\r': o += "\\r"; break;
            case '\\': o += "\\\\"; break;
            default: if (c < 0x20 || c == 0x7F || std::strchr("\"&'+<>`", c)) unit(c); else o += (char)c;
            }
            continue;
        }
        int more = c >= 0xF0 && c < 0xF5 ? 3 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xC2 && c < 0xE0 ? 1 : 0; uint32_t v = more == 3 ? c & 7 : more == 2 ? c & 15 : c & 31; bool ok = more > 0 && i + more < s.size();
        for (int k = 1; ok && k <= more; k++) { unsigned char d = (unsigned char)s[i + k]; if ((d & 0xC0) != 0x80) ok = false; else v = v << 6 | (d & 63); }
        if (ok && ((more == 2 && (v < 0x800 || (v >= 0xD800 && v < 0xE000))) || (more == 3 && (v < 0x10000 || v > 0x10FFFF)))) ok = false;
        if (!ok) { unit(0xFFFD); i++; continue; }
        i += 1 + more;
        if (v < 0x10000) unit(v); else { v -= 0x10000; unit(0xD800 + (v >> 10)); unit(0xDC00 + (v & 0x3FF)); }
    }
    o += '"';
}

/// Shortest text that reads back as the same float, laid out like .NET's (0.80000013, 48, 1E-05).
std::string FloatText(float f)
{
    char b[32]; auto r = std::to_chars(b, b + sizeof b, f, std::chars_format::scientific); std::string s(b, r.ptr), sign, digits;
    size_t e = s.find('e'); if (e == std::string::npos) return "0";
    int exp = std::atoi(s.c_str() + e + 1);
    for (size_t i = 0; i < e; i++) if (s[i] == '-') sign = "-"; else if (s[i] != '.') digits += s[i];
    int point = exp + 1, n = (int)digits.size();
    if (f == 0) return sign + "0";
    if (point > 9 || point < -3)
    {
        std::string o = sign + digits.substr(0, 1); if (n > 1) o += "." + digits.substr(1);
        char x[8]; std::snprintf(x, sizeof x, "E%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp); return o + x;
    }
    if (point <= 0) return sign + "0." + std::string((size_t)-point, '0') + digits;
    if (n <= point) return sign + digits + std::string((size_t)(point - n), '0');
    return sign + digits.substr(0, (size_t)point) + "." + digits.substr((size_t)point);
}

class Writer
{
    int Depth = 0;
    bool First = true;
public:
    std::string Out;
    void Line() { if (!First) Out += ','; First = false; Out += "\r\n"; Out.append((size_t)Depth * 2, ' '); }
    void Open(char c) { Out += c; Depth++; First = true; }
    void Close(char c) { Depth--; if (!First) { Out += "\r\n"; Out.append((size_t)Depth * 2, ' '); } Out += c; First = false; }
    void Key(const std::string& k) { Line(); WriteString(Out, k); Out += ": "; }
    void Put(const std::string& v) { WriteString(Out, v); }
    void Put(bool v) { Out += v ? "true" : "false"; }
    void Put(int v) { Out += std::to_string(v); }
    void Put(float v) { Out += FloatText(v); }
    template <class T> void Put(const Shared<T>& v) { Put((T)v); }
    void Put(const Node& n)
    {
        switch (n.Type)
        {
        case Kind::Null: Out += "null"; break;
        case Kind::True: Out += "true"; break;
        case Kind::False: Out += "false"; break;
        case Kind::Number: Out += n.Text; break;
        case Kind::String: Put(n.Text); break;
        case Kind::Array: Open('['); for (const Node& i : n.Items) { Line(); Put(i); } Close(']'); break;
        case Kind::Object: Open('{'); for (size_t i = 0; i < n.Items.size(); i++) { Key(n.Keys[i]); Put(n.Items[i]); } Close('}'); break;
        }
    }
};

// Reading one value. False means the wrong type, which counts as a damaged file. null keeps the default for text.
bool Get(const Node& n, std::string& v) { if (n.Type == Kind::Null) return true; if (n.Type != Kind::String) return false; v = n.Text; return true; }
bool Get(const Node& n, int& v)
{
    if (n.Type != Kind::Number) return false;
    const char *a = n.Text.data(), *b = a + n.Text.size(); auto r = std::from_chars(a, b, v); return r.ec == std::errc() && r.ptr == b;
}
bool Get(const Node& n, bool& v) { if (n.Type != Kind::True && n.Type != Kind::False) return false; v = n.Type == Kind::True; return true; }
bool Get(const Node& n, float& v)
{
    if (n.Type != Kind::Number) return false;
    const char *a = n.Text.data(), *b = a + n.Text.size(); float f = 0; auto r = std::from_chars(a, b, f);
    if (r.ec == std::errc::result_out_of_range)             // too large is damage, too small is just zero
    { double d = 0; auto q = std::from_chars(a, b, d); if (q.ec != std::errc() || std::fabs(d) > 1) return false; f = 0; }
    else if (r.ec != std::errc()) return false;
    v = f; return true;
}
template <class T> bool Get(const Node& n, Shared<T>& v) { T t = v; if (!Get(n, t)) return false; v = t; return true; }

/// Every known field, in the order the original game writes them.
template <class S, class F> void Fields(S& s, F f)
{
    f("TelemetryIp", s.TelemetryIp); f("TelemetryPort", s.TelemetryPort); f("TelemetryHz", s.TelemetryHz);
    f("InvertLateralG", s.InvertLateralG); f("InvertLongitudinalG", s.InvertLongitudinalG); f("InvertSuspension", s.InvertSuspension); f("MirrorWorldX", s.MirrorWorldX);
    f("FfbGain", s.FfbGain); f("FfbInvert", s.FfbInvert); f("WheelDegrees", s.WheelDegrees); f("CarDegrees", s.CarDegrees);
    f("Volume", s.Volume); f("FovDegrees", s.FovDegrees); f("Car", s.Car); f("AutoGearbox", s.AutoGearbox); f("CoDriver", s.CoDriver);
    f("Drive", s.Drive); f("Level", s.Level); f("Computer", s.Computer); f("Station", s.Station); f("Music", s.Music); f("MusicVolume", s.MusicVolume); f("Damage", s.Damage); f("Style", s.Style); f("Livery", s.Livery); f("DamageLevel", s.DamageLevel); f("FfbOn", s.FfbOn); f("FfbMeasured", s.FfbChecked); f("Weather", s.Weather); f("Hour", s.Hour); f("PadSteer", s.PadSteer); f("PadRumble", s.PadRumble); f("Vr", s.Vr); f("VrLevel", s.VrLevel); f("VrQuality", s.VrQuality); f("VrSharp", s.VrSharp); f("Miles", s.Miles);
    f("IntroFilmSeen", s.IntroSeen);      // another name than for the first film, so that everybody sees the new one once
    f("Wheels", s.Wheels); f("Lamps", s.Lamps); f("Credits", s.Credits); f("StagesDone", s.StagesDone);
    { static const char* const Names[5][2] = { { "TuneCoupe1", "TuneCoupe2" }, { "TuneSuv1", "TuneSuv2" }, { "TuneHatch1", "TuneHatch2" }, { "TuneTruck1", "TuneTruck2" }, { "TuneBuggy1", "TuneBuggy2" } }; for (int i = 0; i < 5; i++) for (int j = 0; j < 2; j++) f(Names[i][j], s.Tuned[i][j]); }
    f("OwnPaints", s.OwnPaints); f("OwnWheels", s.OwnWheels); f("OwnLamps", s.OwnLamps);
}
template <class B, class F> void BindingFields(B& b, F f)
{ f("Device", b.Device); f("Kind", b.Kind); f("Index", b.Index); f("Rest", b.Rest); f("Full", b.Full); f("Pov", b.Pov); }

void Keep(Node& to, const std::string& key, const Node& v)
{
    for (size_t i = 0; i < to.Keys.size(); i++) if (to.Keys[i] == key) { to.Items[i] = v; return; }
    to.Keys.push_back(key); to.Items.push_back(v);
}

bool GetBinding(const Node& n, Binding& b, Node& unknown)
{
    if (n.Type != Kind::Object) return false;
    for (size_t i = 0; i < n.Items.size(); i++)
    {
        bool known = false, ok = true; const Node& v = n.Items[i];
        BindingFields(b, [&](const char* name, auto& field) { if (n.Keys[i] == name) { known = true; ok = Get(v, field); } });
        if (!ok) return false;
        if (!known) Keep(unknown, n.Keys[i], v);
    }
    return true;
}

bool ReadFile(const std::wstring& path, std::string& text, bool& missing)
{
    missing = false;
    for (int attempt = 0; attempt < 10; attempt++)          // another program may hold it for a moment
    {
        HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) { DWORD e = GetLastError(); if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) { missing = true; return false; } Sleep(20); continue; }
        text.clear(); char b[8192]; DWORD n = 0; BOOL ok;
        while ((ok = ::ReadFile(h, b, sizeof b, &n, nullptr)) != 0 && n > 0) text.append(b, n);
        CloseHandle(h); if (ok) return true;
    }
    return false;
}

bool Parse(const std::string& text, Node& root) { root = Node(); return Reader(text).Read(root); }      // event:
std::string Print(const Node& root) { Writer w; w.Put(root); return w.Out; }      // event:
}

using namespace settingsjson;

struct Settings::Extra
{
    Node Root;                                              // unknown top-level fields
    std::vector<std::pair<std::string, Node>> Bindings;     // unknown fields per control
};

Settings::Settings() : Bound(std::make_shared<BindingMap>()), Unknown(std::make_unique<Extra>()) {}
Settings::~Settings() = default;

std::shared_ptr<const BindingMap> Settings::Bindings() const { std::lock_guard<std::mutex> l(Gate); return Bound; }
void Settings::SetBindings(BindingMap map)
{
    auto p = std::make_shared<const BindingMap>(std::move(map)); std::lock_guard<std::mutex> l(Gate); Bound = std::move(p); Unknown->Bindings.clear();
}

Settings::KeyList Settings::Keys() const { std::lock_guard<std::mutex> l(Gate); return KeyNames; }
void Settings::SetKeys(KeyList list) { std::lock_guard<std::mutex> l(Gate); KeyNames = std::move(list); }

bool Settings::FromJson(const std::string& text)
{
    Node root; SettingsData data; BindingMap map; KeyList keys; auto extra = std::make_unique<Extra>(); bool ok = Reader(text).Read(root);
    if (ok && root.Type != Kind::Object && root.Type != Kind::Null) ok = false;
    for (size_t i = 0; ok && i < root.Items.size(); i++)
    {
        const std::string& key = root.Keys[i]; const Node& v = root.Items[i]; bool known = false;
        if (key == "Bindings")
        {
            map.Items.clear(); extra->Bindings.clear(); if (v.Type == Kind::Null) continue;
            if (v.Type != Kind::Object) { ok = false; break; }
            for (size_t k = 0; ok && k < v.Items.size(); k++)
            {
                if (v.Items[k].Type == Kind::Null) continue;
                Binding b; Node other; ok = GetBinding(v.Items[k], b, other); map.Set(v.Keys[k], b);
                if (!other.Keys.empty()) extra->Bindings.emplace_back(v.Keys[k], std::move(other));
            }
            continue;
        }
        if (key == "Keys")
        {
            keys.clear(); if (v.Type == Kind::Null) continue;
            if (v.Type != Kind::Object) { ok = false; break; }
            for (size_t k = 0; ok && k < v.Items.size(); k++) { std::string to; ok = Get(v.Items[k], to); keys.emplace_back(v.Keys[k], to); }
            continue;
        }
        Fields(data, [&](const char* name, auto& field) { if (key == name) { known = true; ok = Get(v, field); } });
        if (!known) Keep(extra->Root, key, v);
    }
    if (!ok) { data = SettingsData(); map = BindingMap(); keys.clear(); extra = std::make_unique<Extra>(); }
    std::lock_guard<std::mutex> l(Gate);
    static_cast<SettingsData&>(*this) = data; Bound = std::make_shared<const BindingMap>(std::move(map)); KeyNames = std::move(keys); Unknown = std::move(extra); Testing = false;
    return ok;
}

std::string Settings::ToJson() const
{
    std::lock_guard<std::mutex> l(Gate); SettingsData data = *this; if (Testing) { data.TelemetryPort = RealPort; data.Volume = RealVolume; }
    Writer w; w.Open('{');
    Fields(data, [&](const char* name, const auto& field) { w.Key(name); w.Put(field); });
    w.Key("Bindings"); w.Open('{');
    for (const auto& item : Bound->Items)
    {
        w.Key(item.first); w.Open('{'); BindingFields(item.second, [&](const char* name, const auto& field) { w.Key(name); w.Put(field); });
        for (const auto& u : Unknown->Bindings) if (u.first == item.first) for (size_t i = 0; i < u.second.Items.size(); i++) { w.Key(u.second.Keys[i]); w.Put(u.second.Items[i]); }
        w.Close('}');
    }
    w.Close('}');
    if (!KeyNames.empty()) { w.Key("Keys"); w.Open('{'); for (const auto& k : KeyNames) { w.Key(k.first); w.Put(k.second); } w.Close('}'); }
    for (size_t i = 0; i < Unknown->Root.Items.size(); i++) { w.Key(Unknown->Root.Keys[i]); w.Put(Unknown->Root.Items[i]); }
    w.Close('}'); return w.Out;
}

void Settings::UseForTest(int port)
{
    std::lock_guard<std::mutex> l(Gate); RealPort = TelemetryPort; RealVolume = Volume; Testing = true; TelemetryPort = port; Volume = 0.0f;
}

void Settings::SetPath(const std::wstring& path) { std::lock_guard<std::mutex> l(Gate); Path = path; }

LoadResult Settings::Load(const std::wstring& path)
{
    SetPath(path); std::string text; bool missing;
    if (!settingsjson::ReadFile(path, text, missing)) { FromJson("{}"); if (missing) return LoadResult::Missing; ReadOnly = true; return LoadResult::Unreadable; }
    bool ok = FromJson(text); Level = Clampi(Level, 0, 3); if (ok) return LoadResult::Loaded;
    CopyFileW(path.c_str(), (path + L".bad").c_str(), FALSE); return LoadResult::Damaged;
}

bool Settings::Save()
{
    if (ReadOnly) return false;
    std::lock_guard<std::mutex> l(SaveGate); std::string text = ToJson(); std::wstring path; { std::lock_guard<std::mutex> g(Gate); path = Path; }
    if (path.empty()) return false;
    // Written beside the file and swapped in, so a crash halfway cannot damage the bindings.
    std::wstring tmp = path + L".tmp"; HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr); if (h == INVALID_HANDLE_VALUE) return false;
    DWORD n = 0; bool ok = WriteFile(h, text.data(), (DWORD)text.size(), &n, nullptr) != 0 && n == text.size() && FlushFileBuffers(h); CloseHandle(h);
    ok = ok && MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0; if (!ok) DeleteFileW(tmp.c_str());
    return ok;
}
}
