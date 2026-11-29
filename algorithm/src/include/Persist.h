#pragma once
/**
 * @file      Persist.h
 * @brief     Save and load a trained brain as JSON:
 *            {"format":1, "algorithm", "character", "actions":[names], "data":{...}}
 *            so a model trained here could be loaded in a project made in python.
 *            Files: <algorithm>_<character>.json (final) and <algorithm>_<character>_ckpt.json.
 */
#include <string>
#include <vector>

#include "Action.h"
#include "Brain.h"

std::string finalPath(const std::string& dir, const Brain& brain, const std::string& character);
std::string checkpointPath(const std::string& dir, const Brain& brain, const std::string& character);

// Writes to a temp file first, then replaces, so a crash never leaves half a file. False on failure.
bool saveBrain(const Brain& brain, const std::vector<Action>& actions,
    const std::string& character, const std::string& path);

// Empty string on success, otherwise why it was refused (missing file, other algorithm,
// other character, the action list changed, wrong shape).
std::string loadBrain(Brain& brain, const std::vector<Action>& actions,
    const std::string& character, const std::string& path);