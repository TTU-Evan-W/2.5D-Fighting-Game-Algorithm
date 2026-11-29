/**
 * @file      Persist.cpp
 * @brief     See Persist.h.
 */
#include "include/Persist.h"

#include <cstdio>
#include <filesystem>
#include <fstream>

using json = nlohmann::json;
namespace fs = std::filesystem;

std::string finalPath(const std::string& dir, const Brain& brain, const std::string& character)
{
    return (fs::path(dir) / (brain.name() + "_" + character + ".json")).string();
}

std::string checkpointPath(const std::string& dir, const Brain& brain, const std::string& character)
{
    return (fs::path(dir) / (brain.name() + "_" + character + "_ckpt.json")).string();
}

bool saveBrain(const Brain& brain, const std::vector<Action>& actions,
    const std::string& character, const std::string& path)
{
    json blob;
    blob["format"] = 1;
    blob["algorithm"] = brain.name();
    blob["character"] = character;
    blob["actions"] = actionNames(actions);
    blob["data"] = brain.toJson();

    std::error_code ec;
    fs::path target(path);
    if (target.has_parent_path()) fs::create_directories(target.parent_path(), ec);
    fs::path tmp = target;
    tmp.replace_extension(".tmp");
    {
        std::ofstream f(tmp);
        if (!f.is_open()) return false;
        f << blob.dump();
        if (!f.good()) return false;
    }
    fs::rename(tmp, target, ec);          // replaces an existing file
    if (ec) {
        fs::remove(target, ec);
        fs::rename(tmp, target, ec);
    }
    return !ec;
}

std::string loadBrain(Brain& brain, const std::vector<Action>& actions,
    const std::string& character, const std::string& path)
{
    std::ifstream f(path);
    if (!f.is_open()) return "no file at " + path;
    json blob;
    try { f >> blob; }
    catch (const std::exception& e) { return std::string("not valid JSON: ") + e.what(); }

    if (blob.value("algorithm", "") != brain.name())
        return "file is for " + blob.value("algorithm", std::string("?")) + ", not " + brain.name();
    if (blob.value("character", "") != character)
        return "file is for character " + blob.value("character", std::string("?"));
    if (!blob.contains("actions") || blob["actions"].get<std::vector<std::string>>() != actionNames(actions))
        return "the action list changed since this file was saved";
    try { brain.loadJson(blob.at("data")); }
    catch (const std::exception& e) { return e.what(); }
    return "";
}