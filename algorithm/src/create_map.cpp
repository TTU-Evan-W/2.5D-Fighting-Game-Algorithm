#include "include/create_map.h"
#include "include/json.hpp"

#include <fstream>
#include <map>
#include <string>
#include <iostream>

using json = nlohmann::json;

void load_json(std::string file_name) {
    std::ifstream json_file(file_name);
    json j = json::parse(json_file);

    // Map string keys to generic json values
    std::map<std::string, json> data_map = j.get<std::map<std::string, json>>();

    // Access values by casting them when needed
    std::string name = data_map["name"].get<std::string>();
    int count = data_map["count"].get<int>();

    return;
}
