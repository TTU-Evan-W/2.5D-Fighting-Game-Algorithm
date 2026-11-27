
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <optional>
#include <limits>
#include <algorithm>
#include "include/json.hpp"

using namespace std;
using json = nlohmann::json;

// Information extracted from a JSON move
struct Move {
    string name;
    string category;
    string command;
    string type;

    optional<double> damage;
    optional<double> startup;
    optional<double> hitAdvantage;
    optional<double> blockAdvantage;

    bool requiresAirborne = false;
    bool hasDirectionalMapping = false;

    vector<string> binaryInputs;
    vector<string> hexInputs;
};

// Current fighting-game situation
struct GameState {
    bool opponentBlocking = false;
    bool playerAirborne = false;
};

// Safely retrieve a numeric JSON value.
// Returns nullopt if the field is missing or null.
optional<double> getNumber(const json& data, const string& key) {
    if (!data.contains(key) || data[key].is_null()) {
        return nullopt;
    }

    if (data[key].is_number()) {
        return data[key].get<double>();
    }

    return nullopt;
}

// Extract binary and hexadecimal values from a mapping object
void extractMapping(
    const json& mapping,
    Move& move
) {
    if (!mapping.is_object()) {
        return;
    }

    if (mapping.contains("binary") &&
        mapping["binary"].is_string()) {
        move.binaryInputs.push_back(
            mapping["binary"].get<string>()
        );
    }

    if (mapping.contains("hex") &&
        mapping["hex"].is_string()) {
        move.hexInputs.push_back(
            mapping["hex"].get<string>()
        );
    }
}

// Extract an array of mapping objects
void extractMappingArray(
    const json& mappings,
    Move& move
) {
    if (!mappings.is_array()) {
        return;
    }

    for (const auto& mapping : mappings) {
        extractMapping(mapping, move);
    }
}

// Convert one JSON move into the C++ Move structure
Move parseMove(
    const json& data,
    const string& category
) {
    Move move;

    move.name = data.value("move_name", "Unknown Move");
    move.category = category;
    move.command = data.value("command", "");
    move.type = data.value("type", "");

    move.damage = getNumber(data, "damage");
    move.startup = getNumber(data, "startup_frames");
    move.hitAdvantage = getNumber(data, "hit_advantage");
    move.blockAdvantage = getNumber(data, "block_advantage");

    // Read ordinary button mappings
    if (data.contains("command_mappings")) {
        extractMappingArray(
            data["command_mappings"],
            move
        );
    }

    // Read directional mappings, if present
    if (data.contains("directional_mappings") &&
        data["directional_mappings"].is_object()) {

        move.hasDirectionalMapping = true;

        const json& directions = data["directional_mappings"];

        if (directions.contains("before_direction_input")) {
            extractMappingArray(
                directions["before_direction_input"],
                move
            );
        }

        if (directions.contains("after_or_with_direction_input")) {
            extractMappingArray(
                directions["after_or_with_direction_input"],
                move
            );
        }

        if (directions.contains("complete_sequence")) {
            extractMappingArray(
                directions["complete_sequence"],
                move
            );
        }
    }

    // Read airborne requirements, if present
    if (data.contains("air_movement_mapping") &&
        data["air_movement_mapping"].is_object()) {

        move.requiresAirborne =
            data["air_movement_mapping"].value(
                "requires_airborne", false
            );

        extractMapping(
            data["air_movement_mapping"],
            move
        );
    }

    return move;
}

// Load all move categories from a character JSON file
vector<Move> loadCharacter(const string& filename) {

    ifstream file(filename);

    if (!file.is_open()) {
        throw runtime_error("Could not open " + filename);
    }

    json characterData;
    file >> characterData;

    vector<Move> moves;

    vector<string> categories = {
        "basic_attacks",
        "combo_attacks",
        "special_moves",
        "character_power",
        "super_move"
    };

    for (const string& category : categories) {

        if (!characterData.contains(category) ||
            !characterData[category].is_array()) {
            continue;
        }

        for (const auto& moveData : characterData[category]) {
            moves.push_back(parseMove(moveData, category));
        }
    }

    cout << "Loaded character: "
         << characterData.value("character", "Unknown")
         << endl;

    return moves;
}

// Determine whether a move can currently be performed
bool isValidMove(
    const Move& move,
    const GameState& state
) {
    if (!move.damage.has_value()) {
        return false;
    }

    if (move.requiresAirborne && !state.playerAirborne) {
        return false;
    }

    return true;
}

// Calculate a move's decision score
double evaluateMove(
    const Move& move,
    const GameState& state
) {
    if (!isValidMove(move, state)) {
        return -numeric_limits<double>::infinity();
    }

    double score = move.damage.value();

    // Prefer faster attacks
    if (move.startup.has_value()) {
        score -= move.startup.value() * 0.1;
    }

    // Reward positive hit advantage
    if (move.hitAdvantage.has_value()) {
        score += move.hitAdvantage.value() * 0.05;
    }

    // Consider opponent blocking
    if (state.opponentBlocking) {

        if (move.type == "Throw") {
            score += 10;
        }

        if (move.blockAdvantage.has_value()) {
            score += move.blockAdvantage.value() * 0.5;
        }
    }

    return score;
}

// Brute-force evaluation of every loaded move
void bruteForceCPU(
    const vector<Move>& moves,
    const GameState& state
) {
    double highestScore = -numeric_limits<double>::infinity();
    int bestMove = -1;

    cout << "\nEvaluating available moves:\n\n";

    for (int i = 0; i < moves.size(); i++) {

        double score = evaluateMove(moves[i], state);

        if (!isValidMove(moves[i], state)) {
            cout << moves[i].name << " - Not currently valid\n";
            continue;
        }

        cout << moves[i].name
             << " | Score: " << score << endl;

        if (score > highestScore) {
            highestScore = score;
            bestMove = i;
        }
    }

    if (bestMove != -1) {

        cout << "\nBest move selected: "
             << moves[bestMove].name << endl;

        cout << "Command: "
             << moves[bestMove].command << endl;

        cout << "Category: "
             << moves[bestMove].category << endl;

        cout << "Damage: "
             << moves[bestMove].damage.value() << endl;

        cout << "Score: "
             << highestScore << endl;
    }
    else {
        cout << "\nNo valid moves. CPU should defend.\n";
    }
}

int brute_main_v1() {

    try {
        string filename;
        int characterChoice;

        cout << "Select a character:\n";
        cout << "1. Batman\n";
        cout << "2. Bane\n";
        cout << "Choice: ";

        cin >> characterChoice;

        if (characterChoice == 1) {
            filename = "batman_moves_with_binary(2).json";
        }
        else if (characterChoice == 2) {
            filename = "bane_moves_with_directional_mappings(2).json";
        }
        else {
            cout << "Invalid character selection.\n";
            return 1;
        }

        // Load the selected character's moves
        vector<Move> moves = loadCharacter(filename);

        cout << "Total moves loaded: " << moves.size() << endl;

        // Example game situation
        GameState currentState;

        currentState.opponentBlocking = true;
        currentState.playerAirborne = false;

        // Run the CPU
        bruteForceCPU(moves, currentState);
    }
    catch (const exception& error) {
        cerr << "Error: " << error.what() << endl;
        return 1;
    }

    return 0;
}
