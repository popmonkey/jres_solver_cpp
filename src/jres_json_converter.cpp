/**
 * @author popmonkey+jres@gmail.com
 * @file src/jres_json_converter.cpp
 * @brief JSON conversion functions for the JRES Solver library.
 */
#include "jres_solver/jres_solver.hpp"
#include "nlohmann/json.hpp"
#include <iostream>
#include <cstring>
#include <stdexcept> // Needed for std::runtime_error

thread_local std::string last_error_message;

using json = nlohmann::json;

// Helper function to convert string to JresSpotterMode
JresSpotterMode to_jres_spotter_mode(const std::string& s) {
    if (s == "integrated") {
        return JRES_SPOTTER_MODE_INTEGRATED;
    } else if (s == "sequential") {
        return JRES_SPOTTER_MODE_SEQUENTIAL;
    }
    return JRES_SPOTTER_MODE_NONE;
}

// Helper function to convert JresSpotterMode to string
std::string to_string(JresSpotterMode mode) {
    switch (mode) {
        case JRES_SPOTTER_MODE_INTEGRATED:
            return "integrated";
        case JRES_SPOTTER_MODE_SEQUENTIAL:
            return "sequential";
        case JRES_SPOTTER_MODE_NONE:
            return "none";
        default:
            return "none"; // Should not happen
    }
}

// Helper function to convert JresRoleCouplingMode to string
std::string to_string(JresRoleCouplingMode mode) {
    switch (mode) {
        case JRES_ROLE_COUPLING_DRIVER_TO_SPOTTER:
            return "driver-to-spotter";
        case JRES_ROLE_COUPLING_SPOTTER_TO_DRIVER:
            return "spotter-to-driver";
        case JRES_ROLE_COUPLING_BOTH:
            return "both";
        default:
            return "driver-to-spotter";
    }
}

// Helper function to convert string to JresAvailability
JresAvailability to_jres_availability(const std::string& s) {
    if (s == "Available") {
        return JRES_AVAILABILITY_AVAILABLE;
    } else if (s == "Unavailable") {
        return JRES_AVAILABILITY_UNAVAILABLE;
    } else if (s == "Preferred") {
        return JRES_AVAILABILITY_PREFERRED;
    }
    // Default to unavailable
    return JRES_AVAILABILITY_UNAVAILABLE;
}

// Helper to allocate and copy a string
char* allocate_and_copy(const std::string& s) {
    char* cstr = new char[s.length() + 1];
    std::strcpy(cstr, s.c_str());
    return cstr;
}

JRES_SOLVER_API JresSolverInput* jres_input_from_json(const char* jsonData) {
    last_error_message.clear(); // Clear previous error
    if (!jsonData) {
        last_error_message = "Input JSON data is nullptr.";
        return nullptr;
    }
    JresSolverInput* input = nullptr;
    try {
        json j = json::parse(jsonData);
        if (!j.is_object()) {
            throw std::runtime_error("Top-level JSON must be an object.");
        }
        input = new JresSolverInput();

        if (j.find("teamMembers") == j.end() || !j["teamMembers"].is_array()) {
            throw std::runtime_error("Missing or invalid 'teamMembers' array in input JSON.");
        }
        if (j.find("stints") == j.end() || !j["stints"].is_array()) {
            throw std::runtime_error("Missing or invalid 'stints' array in input JSON.");
        }
        if (j.find("availability") == j.end() || !j["availability"].is_object()) {
            throw std::runtime_error("Missing or invalid 'availability' object in input JSON.");
        }

        // Global Constraints
        input->consecutiveStints = j.value("consecutiveStints", 1);
        input->minimumRestHours = j.value("minimumRestHours", 0);
        input->maximumBusyHours = j.value("maximumBusyHours", 8);
        
        if (j.contains("firstStintDriver") && !j["firstStintDriver"].is_null()) {
            input->firstStintDriver = allocate_and_copy(j["firstStintDriver"]);
        } else {
            input->firstStintDriver = nullptr;
        }

        // Team Members
        input->teamMembers_len = static_cast<int>(j["teamMembers"].size());
        input->teamMembers = new JresTeamMember[input->teamMembers_len]();
        for (int i = 0; i < input->teamMembers_len; ++i) {
            auto& member_json = j["teamMembers"][i];
            if (!member_json.is_object()) {
                throw std::runtime_error("Team member entry must be an object.");
            }
            input->teamMembers[i].name = allocate_and_copy(member_json.at("name").get<std::string>());
            input->teamMembers[i].isDriver = member_json.value("isDriver", true);
            input->teamMembers[i].isSpotter = member_json.value("isSpotter", false);
            input->teamMembers[i].tzOffset = member_json.value("tzOffset", 0.0);
        }

        // Stints
        input->stints_len = static_cast<int>(j["stints"].size());
        input->stints = new JresStint[input->stints_len]();
        for (int i = 0; i < input->stints_len; ++i) {
            auto& stint_json = j["stints"][i];
            if (!stint_json.is_object()) {
                throw std::runtime_error("Stint entry must be an object.");
            }
            input->stints[i].id = stint_json.at("id").get<int>();
            input->stints[i].startTime = allocate_and_copy(stint_json.at("startTime").get<std::string>());
            input->stints[i].endTime = allocate_and_copy(stint_json.at("endTime").get<std::string>());
        }

        // Availability
        input->availability_len = static_cast<int>(j["availability"].size());
        input->availability = new JresMemberAvailability[input->availability_len]();
        int member_idx = 0;
        for (auto& [name, avail_map] : j["availability"].items()) {
            if (!avail_map.is_object()) {
                throw std::runtime_error("Availability entry for '" + name + "' must be an object.");
            }
            input->availability[member_idx].name = allocate_and_copy(name);
            input->availability[member_idx].availability_len = static_cast<int>(avail_map.size());
            input->availability[member_idx].availability = new JresAvailabilityEntry[avail_map.size()]();
            int avail_idx = 0;
            for (auto& [time, availability] : avail_map.items()) {
                input->availability[member_idx].availability[avail_idx].time = allocate_and_copy(time);
                input->availability[member_idx].availability[avail_idx].availability = to_jres_availability(availability.get<std::string>());
                avail_idx++;
            }
            member_idx++;
        }

        return input;

    } catch (const json::parse_error& e) {
        last_error_message = "JSON parse error: " + std::string(e.what());
        if (input) free_jres_solver_input(input);
        return nullptr;
    } catch (const std::exception& e) {
        last_error_message = "Error: " + std::string(e.what());
        if (input) free_jres_solver_input(input);
        return nullptr;
    }
}


JRES_SOLVER_API char* jres_output_to_json(const JresSolverOutput* output) {
    last_error_message.clear(); // Clear previous error
    if (!output) {
        last_error_message = "Output is nullptr.";
        return nullptr;
    }

    try {
        json j;
        j["version"] = jres_get_version();
        j["schedule"] = json::array();
        for (int i = 0; i < output->schedule_len; ++i) {
            json entry;
            entry["id"] = output->schedule[i].id;
            entry["startTime"] = output->schedule[i].startTime;
            entry["endTime"] = output->schedule[i].endTime;
            entry["driver"] = output->schedule[i].driver;
            entry["spotter"] = output->schedule[i].spotter;
            j["schedule"].push_back(entry);
        }

        j["diagnosis"] = json::array();
        for (int i = 0; i < output->diagnosis_len; ++i) {
            j["diagnosis"].push_back(output->diagnosis[i]);
        }
        
        if (output->teamMembers) {
            j["teamMembers"] = json::array();
            for (int i = 0; i < output->teamMembers_len; ++i) {
                json member_entry;
                member_entry["name"] = output->teamMembers[i].name;
                member_entry["isDriver"] = output->teamMembers[i].isDriver;
                member_entry["isSpotter"] = output->teamMembers[i].isSpotter;
                member_entry["tzOffset"] = output->teamMembers[i].tzOffset;
                j["teamMembers"].push_back(member_entry);
            }
        }
        
        if (output->stats) {
            json stats_json;
            stats_json["modelColumns"] = output->stats->modelColumns;
            stats_json["modelRows"] = output->stats->modelRows;
            stats_json["searchNodes"] = output->stats->searchNodes;
            stats_json["finalGap"] = output->stats->finalGap;
            stats_json["setupDurationMs"] = output->stats->setupDurationMs;
            stats_json["driverSolveDurationMs"] = output->stats->driverSolveDurationMs;
            stats_json["spotterSolveDurationMs"] = output->stats->spotterSolveDurationMs;
            j["stats"] = stats_json;
        }

        if (output->options) {
            json options_json;
            options_json["timeLimit"] = output->options->timeLimit;
            options_json["spotterMode"] = to_string(output->options->spotterMode);
            options_json["allowNoSpotter"] = output->options->allowNoSpotter;
            options_json["optimalityGap"] = output->options->optimalityGap;
            options_json["roleCouplingWeight"] = output->options->roleCouplingWeight;
            options_json["roleCouplingMode"] = to_string(output->options->roleCouplingMode);
            options_json["rotationBeatWeight"] = output->options->rotationBeatWeight;
            j["options"] = options_json;
        }

        if (output->config) {
            json config_json;
            config_json["consecutiveStints"] = output->config->consecutiveStints;
            config_json["minimumRestHours"] = output->config->minimumRestHours;
            config_json["maximumBusyHours"] = output->config->maximumBusyHours;
            if (output->config->firstStintDriver) {
                config_json["firstStintDriver"] = output->config->firstStintDriver;
            }
            j["configuration"] = config_json;
        }

        std::string json_str = j.dump();
        return allocate_and_copy(json_str);

    } catch (const std::exception& e) {
        last_error_message = "Error converting output to JSON: " + std::string(e.what());
        return nullptr;
    }
}

JRES_SOLVER_API const char* jres_get_last_error() {
    return last_error_message.c_str();
}

JRES_SOLVER_API void free_jres_solver_output(JresSolverOutput* output) {
    if (!output) {
        return;
    }

    for (int i = 0; i < output->schedule_len; ++i) {
        delete[] output->schedule[i].startTime;
        delete[] output->schedule[i].endTime;
        delete[] output->schedule[i].driver;
        delete[] output->schedule[i].spotter;
    }
    delete[] output->schedule;

    for (int i = 0; i < output->diagnosis_len; ++i) {
        delete[] output->diagnosis[i];
    }
    delete[] output->diagnosis;

    if (output->teamMembers) {
        for (int i = 0; i < output->teamMembers_len; ++i) {
            delete[] output->teamMembers[i].name;
        }
        delete[] output->teamMembers;
    }

    if (output->stats) {
        delete output->stats;
    }
    if (output->options) {
        delete output->options;
    }
    if (output->config) {
        if (output->config->firstStintDriver) {
             delete[] output->config->firstStintDriver; // allocated via allocate_and_copy
        }
        delete output->config;
    }
    delete output;
}

JRES_SOLVER_API void free_jres_solver_input(JresSolverInput* input) {
    if (!input) return;

    if (input->firstStintDriver) {
        delete[] input->firstStintDriver;
    }

    if (input->teamMembers) {
        for (int i = 0; i < input->teamMembers_len; ++i) {
            delete[] input->teamMembers[i].name;
        }
        delete[] input->teamMembers;
    }

    if (input->stints) {
        for (int i = 0; i < input->stints_len; ++i) {
            delete[] input->stints[i].startTime;
            delete[] input->stints[i].endTime;
        }
        delete[] input->stints;
    }

    if (input->availability) {
        for (int i = 0; i < input->availability_len; ++i) {
            for (int j = 0; j < input->availability[i].availability_len; ++j) {
                delete[] input->availability[i].availability[j].time;
            }
            delete[] input->availability[i].availability;
            delete[] input->availability[i].name;
        }
        delete[] input->availability;
    }

    delete input;
}
