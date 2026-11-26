// Persist.h
#pragma once
#include <string>
#include <vector>
#include "Action.h"

std::vector<std::string> actionNames(const std::vector<Action>& actions);

// type: "genetic" or "qlearning". `data` is the flat genome or Q-table.
bool saveModel(const std::string& path, const std::string& type, const std::string& character,
    const std::vector<Action>& actions, const std::vector<float>& data);

// Returns false (and leaves `data` untouched) on a missing file or any mismatch.
bool loadModel(const std::string& path, const std::string& type, const std::string& character,
    const std::vector<Action>& actions, std::vector<float>& data);