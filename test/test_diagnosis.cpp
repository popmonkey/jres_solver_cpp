/**
 * @author popmonkey+jres@gmail.com
 * @file test/test_diagnosis.cpp
 * @brief Tests for the solver's diagnostic output capability.
 */

#include "gtest/gtest.h"
#include "jres_solver/jres_solver.hpp"
#include <string>

namespace {
    const char* UNAVAILABLE_V2_JSON = R"({
      "teamMembers": [
        { "name": "Ayrton", "isDriver": true }
      ],
      "availability": {
        "Ayrton": { "1973-06-09T14:00:00.000Z": "Unavailable" }
      },
      "stints": [
        { "id": 1, "startTime": "1973-06-09T14:00:00.000Z", "endTime": "1973-06-09T15:00:00.000Z" }
      ]
    })";
    TEST(DiagnosisTest, UnavailableDriver) {
        JresSolverOptions options = {};
        options.timeLimit = 10;
        options.spotterMode = JRES_SPOTTER_MODE_NONE;
        JresSolverInput* input = jres_input_from_json(UNAVAILABLE_V2_JSON);
        ASSERT_NE(input, nullptr);
        JresSolverOutput* output = diagnose_race_schedule(input, &options);
        ASSERT_NE(output, nullptr);
        ASSERT_GT(output->diagnosis_len, 0);
        std::string msg(output->diagnosis[0]);
        bool correctMsg = (msg.find("Insufficient driver capacity") != std::string::npos);
        EXPECT_TRUE(correctMsg) << "Expected diagnosis to contain 'Insufficient driver capacity', got: " << msg;
        EXPECT_TRUE(msg.find("Ayrton: 0 stints") != std::string::npos);
        
        free_jres_solver_input(input);
        free_jres_solver_output(output);
    }

    const char* UNAVAILABLE_SPOTTER_INTEGRATED_V2_JSON = R"({
      "teamMembers": [
        { "name": "Lauda", "isDriver": true },
        { "name": "Prost", "isSpotter": true }
      ],
      "availability": {
        "Lauda": { "1973-06-09T14:00:00.000Z": "Available" },
        "Prost": { "1973-06-09T14:00:00.000Z": "Unavailable" }
      },
      "stints": [
        { "id": 1, "startTime": "1973-06-09T14:00:00.000Z", "endTime": "1973-06-09T14:30:00.000Z" }
      ]
    })";
    TEST(DiagnosisTest, UnavailableSpotterIntegrated) {
        JresSolverOptions options = {};
        options.timeLimit = 10;
        options.spotterMode = JRES_SPOTTER_MODE_INTEGRATED;
        options.allowNoSpotter = false;
        JresSolverInput* input = jres_input_from_json(UNAVAILABLE_SPOTTER_INTEGRATED_V2_JSON);
        ASSERT_NE(input, nullptr);
        JresSolverOutput* output = diagnose_race_schedule(input, &options);
        ASSERT_NE(output, nullptr);
        ASSERT_GT(output->diagnosis_len, 0);
        bool found = false;
        for (int i = 0; i < output->diagnosis_len; ++i) {
            std::string msg(output->diagnosis[i]);
            if (msg.find("No one could spot without being Unavailable") != std::string::npos) {
                found = true;
                break;
            }
        }
        EXPECT_TRUE(found) << "Expected diagnosis to contain 'No one could spot without being Unavailable'";
        free_jres_solver_input(input);
        free_jres_solver_output(output);
    }

    const char* SEQUENTIAL_SPOTTER_MODE_V2_JSON = R"({
      "teamMembers": [
        { "name": "Lauda", "isDriver": true, "isSpotter": true },
        { "name": "Prost", "isDriver": true, "isSpotter": true },
        { "name": "Senna", "isDriver": false, "isSpotter": true }
      ],
      "availability": {
        "Lauda": { "1973-06-09T14:00:00.000Z": "Available" },
        "Prost": { "1973-06-09T14:00:00.000Z": "Available" },
        "Senna": { "1973-06-09T14:00:00.000Z": "Available" }
      },
      "stints": [
        { "id": 1, "startTime": "1973-06-09T14:00:00.000Z", "endTime": "1973-06-09T14:30:00.000Z" },
        { "id": 2, "startTime": "1973-06-09T14:30:00.000Z", "endTime": "1973-06-09T15:00:00.000Z" }
      ]
    })";
    TEST(DiagnosisTest, SequentialSpotterMode) {
        JresSolverOptions options = {};
        options.timeLimit = 10;
        options.spotterMode = JRES_SPOTTER_MODE_SEQUENTIAL;
        options.allowNoSpotter = false;
        JresSolverInput* input = jres_input_from_json(SEQUENTIAL_SPOTTER_MODE_V2_JSON);
        ASSERT_NE(input, nullptr);
        JresSolverOutput* output = diagnose_race_schedule(input, &options);
        ASSERT_NE(output, nullptr);
        EXPECT_GT(output->schedule_len, 0);
        EXPECT_EQ(output->diagnosis_len, 0);
        
        free_jres_solver_input(input);
        free_jres_solver_output(output);
    }

    TEST(DiagnosisTest, ElasticMaxBusyTimeInDiagnosticMode) {
        // 1 driver, 3x 1h stints, consecutiveStints=3, maximumBusyHours=2
        // Normal solve is hard-infeasible; diagnose_race_schedule should pinpoint Max Busy Time.
        const char* json_str = R"({
          "consecutiveStints": 3,
          "maximumBusyHours": 2,
          "teamMembers": [
            { "name": "DriverA", "isDriver": true }
          ],
          "availability": {},
          "stints": [
            { "id": 1, "startTime": "2024-01-01T12:00:00Z", "endTime": "2024-01-01T13:00:00Z" },
            { "id": 2, "startTime": "2024-01-01T13:00:00Z", "endTime": "2024-01-01T14:00:00Z" },
            { "id": 3, "startTime": "2024-01-01T14:00:00Z", "endTime": "2024-01-01T15:00:00Z" }
          ]
        })";

        JresSolverOptions options = {};
        options.timeLimit = 5;
        options.spotterMode = JRES_SPOTTER_MODE_NONE;

        JresSolverInput* input = jres_input_from_json(json_str);
        ASSERT_NE(input, nullptr);

        JresSolverOutput* solveOut = solve_race_schedule(input, &options);
        ASSERT_NE(solveOut, nullptr);
        EXPECT_EQ(solveOut->schedule_len, 0);
        ASSERT_GT(solveOut->diagnosis_len, 0);
        free_jres_solver_output(solveOut);

        JresSolverOutput* diagOut = diagnose_race_schedule(input, &options);
        ASSERT_NE(diagOut, nullptr);
        bool foundMaxBusy = false;
        for (int i = 0; i < diagOut->diagnosis_len; ++i) {
            if (std::string(diagOut->diagnosis[i]).find("Max Busy Time exceeded (DriverA)") != std::string::npos) {
                foundMaxBusy = true;
                break;
            }
        }
        EXPECT_TRUE(foundMaxBusy) << "Diagnostic mode should explain Max Busy Time violation";
        free_jres_solver_output(diagOut);
        free_jres_solver_input(input);
    }

    TEST(DiagnosisTest, MultiStintBlockAndAlternativesAnalysis) {
        // 2 drivers, 4x 1h stints, consecutiveStints=2.
        // DriverA is available for stints 1-2 (12:00-14:00), DriverB is unavailable for stint 2 (13:00)
        // and both are unavailable for stint 3 (14:00), forcing an unavailable block on stints 3-4.
        // Total capacity: DriverA = 3 stints (1,2,4), DriverB = 2 stints (1,4) -> 5 >= 4 (passes capacity check).
        const char* json_str = R"({
          "consecutiveStints": 2,
          "teamMembers": [
            { "name": "DriverA", "isDriver": true },
            { "name": "DriverB", "isDriver": true }
          ],
          "availability": {
            "DriverA": { "2024-01-01T14:00:00Z": "Unavailable" },
            "DriverB": { "2024-01-01T13:00:00Z": "Unavailable", "2024-01-01T14:00:00Z": "Unavailable" }
          },
          "stints": [
            { "id": 1, "startTime": "2024-01-01T12:00:00Z", "endTime": "2024-01-01T13:00:00Z" },
            { "id": 2, "startTime": "2024-01-01T13:00:00Z", "endTime": "2024-01-01T14:00:00Z" },
            { "id": 3, "startTime": "2024-01-01T14:00:00Z", "endTime": "2024-01-01T15:00:00Z" },
            { "id": 4, "startTime": "2024-01-01T15:00:00Z", "endTime": "2024-01-01T16:00:00Z" }
          ]
        })";

        JresSolverOptions options = {};
        options.timeLimit = 5;
        options.spotterMode = JRES_SPOTTER_MODE_NONE;

        JresSolverInput* input = jres_input_from_json(json_str);
        ASSERT_NE(input, nullptr);

        JresSolverOutput* diagOut = diagnose_race_schedule(input, &options);
        ASSERT_NE(diagOut, nullptr);

        bool foundBothStints = false;
        bool foundAlternatives = false;
        for (int i = 0; i < diagOut->diagnosis_len; ++i) {
            std::string msg(diagOut->diagnosis[i]);
            if (msg.find("Stints 3-4:") != std::string::npos) {
                foundBothStints = true;
            }
            if (msg.find("Alternatives Analysis:") != std::string::npos) {
                foundAlternatives = true;
            }
        }
        EXPECT_TRUE(foundBothStints) << "Should report full block range 'Stints 3-4:' instead of only the last stint";
        EXPECT_TRUE(foundAlternatives) << "Diagnostic mode should include Alternatives Analysis";

        free_jres_solver_output(diagOut);
        free_jres_solver_input(input);
    }
}
