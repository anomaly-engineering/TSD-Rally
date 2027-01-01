// The JSON code of Settings.cpp, for other files that are saved the same way.
#pragma once
#include <string>
#include <vector>

namespace rally::settingsjson
{
enum class Kind { Null, True, False, Number, String, Array, Object };

struct Node
{
    Kind Type = Kind::Null;
    std::string Text;                   // string contents (UTF-8), or a number exactly as written in the file
    std::vector<std::string> Keys;      // objects only, same length as Items
    std::vector<Node> Items;
};

/// False if the text is damaged.
bool Parse(const std::string& text, Node& root);
std::string Print(const Node& root);
/// False with missing set if there is no such file, false without it if the file is there but cannot be read.
bool ReadFile(const std::wstring& path, std::string& text, bool& missing);
}
