#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "json.hpp"

using json = nlohmann::json;

// Each top-level JSON key maps to its complete JSON value.
// The value may itself contain objects, arrays, strings, numbers, booleans, or null.
using JsonMap = std::map<std::string, json>;

int main(int argc, char* argv[])
{
    // Pass a filename as the first command-line argument, or use the default.
    const std::string filename =
        (argc > 1) ? argv[1] : "bane.json";

    // Open and parse the JSON file.
    std::ifstream inputFile(filename);

    if (!inputFile.is_open()) {
        std::cerr << "Error: could not open JSON file: " << filename << '\n';
        return 1;
    }

    json document;

    try {
        inputFile >> document;
    }
    catch (const json::parse_error& e) {
        std::cerr << "JSON parse error: " << e.what() << '\n';
        return 1;
    }

    if (!document.is_object()) {
        std::cerr << "Error: expected the top level of the JSON file to be an object.\n";
        return 1;
    }

    // Populate a map with every top-level key and its complete value.
    JsonMap baneData;

    for (auto it = document.begin(); it != document.end(); ++it) {
        baneData.emplace(it.key(), it.value());
    }

    std::cout << "Loaded " << baneData.size()
              << " top-level entries from " << filename << "\n\n";

    // Display each top-level entry and its JSON type.
    for (const auto& [key, value] : baneData) {
        std::cout << key << " : " << value.type_name();

        if (value.is_array()) {
            std::cout << " (" << value.size() << " entries)";
        } else if (value.is_object()) {
            std::cout << " (" << value.size() << " keys)";
        }

        std::cout << '\n';
    }

    // Example: access a category containing an array of move objects.
    const auto basicAttacksIt = baneData.find("basic_attacks");

    if (basicAttacksIt != baneData.end() && basicAttacksIt->second.is_array()) {
        std::cout << "\nBasic attacks:\n";

        for (const json& move : basicAttacksIt->second) {
            // Check the type and presence of each field before accessing it.
            if (move.is_object() &&
                move.contains("move_name") &&
                move["move_name"].is_string() &&
                move.contains("command") &&
                move["command"].is_string()) {

                std::cout << "  " << move["move_name"].get<std::string>()
                          << " - " << move["command"].get<std::string>()
                          << '\n';
            }
        }
    }

    // Example: access a nested directional-mapping array.
    // The field is optional, so check it before using it.
    if (basicAttacksIt != baneData.end() && basicAttacksIt->second.is_array()) {
        for (const json& move : basicAttacksIt->second) {
            if (!move.is_object() ||
                !move.contains("directional_mappings") ||
                !move["directional_mappings"].is_object()) {
                continue;
            }

            const json& directionalMappings = move["directional_mappings"];

            std::cout << "\nDirectional mappings for "
                      << move.value("move_name", std::string("Unknown move"))
                      << ":\n";

            for (auto mappingGroup = directionalMappings.begin();
                 mappingGroup != directionalMappings.end();
                 ++mappingGroup) {

                std::cout << "  " << mappingGroup.key() << ":\n";

                if (mappingGroup.value().is_array()) {
                    for (const json& mapping : mappingGroup.value()) {
                        if (mapping.is_object()) {
                            std::cout << "    hex: "
                                      << mapping.value("hex", std::string("N/A"))
                                      << ", binary: "
                                      << mapping.value("binary", std::string("N/A"))
                                      << '\n';
                        }
                    }
                }
            }
        }
    }

    return 0;
}
