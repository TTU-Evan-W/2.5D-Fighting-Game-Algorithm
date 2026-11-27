// Persist.cpp
#include "include/Persist.h"
#include <fstream>
#include "include/json.hpp"
using json = nlohmann::json;

std::vector<std::string> actionNames(const std::vector<Action>& actions)
{
    std::vector<std::string> n;
    for (const auto& a : actions) n.push_back(a.name);
    return n;
}

bool saveModel(const std::string& path, const std::string& type, const std::string& character,
    const std::vector<Action>& actions, const std::vector<float>& data)
{
    json j;
    j["type"] = type;
    j["character"] = character;
    j["actions"] = actionNames(actions);
    j["data"] = data;
    std::ofstream f(path);
    if (!f.is_open()) return false;
    f << j.dump(1);
    return true;
}

bool loadModel(const std::string& path, const std::string& type, const std::string& character,
    const std::vector<Action>& actions, std::vector<float>& data)
{
    std::ifstream f(path);
    if (!f.is_open()) return false;
    json j;
    try { f >> j; }
    catch (...) { return false; }
    if (j.value("type", "") != type) return false;
    if (j.value("character", "") != character) return false;
    if (!j.contains("actions") || j["actions"].get<std::vector<std::string>>() != actionNames(actions)) return false;
    if (!j.contains("data") || !j["data"].is_array()) return false;
    data = j["data"].get<std::vector<float>>();
    return true;
}