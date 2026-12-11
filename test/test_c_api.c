/**
 * @file test/test_c_api.c
 * @brief Pure C11 compilation and runtime smoke test for the public C-API.
 */

#include "jres_solver/jres_solver.h"

#include <stdio.h>
#include <string.h>

static int check(int cond, const char* msg) {
    if (!cond) {
        fprintf(stderr, "C API test failed: %s\n", msg);
        return 1;
    }
    return 0;
}

int main(void) {
    const char* version = jres_get_version();
    if (check(version != NULL && strlen(version) > 0, "jres_get_version non-empty")) {
        return 1;
    }

    const char* json =
        "{"
        "  \"consecutiveStints\": 1,"
        "  \"minimumRestHours\": 0,"
        "  \"maximumBusyHours\": 8,"
        "  \"teamMembers\": ["
        "    {\"name\": \"Driver1\", \"isDriver\": true, \"isSpotter\": false, \"tzOffset\": 0.0}"
        "  ],"
        "  \"availability\": {},"
        "  \"stints\": ["
        "    {\"id\": 1, \"startTime\": \"2024-01-01T12:00:00Z\", \"endTime\": \"2024-01-01T13:00:00Z\"}"
        "  ]"
        "}";

    JresSolverInput* input = jres_input_from_json(json);
    if (check(input != NULL, "jres_input_from_json succeeded")) {
        fprintf(stderr, "Error: %s\n", jres_get_last_error());
        return 1;
    }

    JresSolverOptions options;
    memset(&options, 0, sizeof(options));
    options.timeLimit = 5;
    options.spotterMode = JRES_SPOTTER_MODE_NONE;
    options.allowNoSpotter = true;
    options.optimalityGap = 0.0;
    options.roleCouplingMode = JRES_ROLE_COUPLING_SPOTTER_TO_DRIVER;

    JresSolverOutput* output = solve_race_schedule(input, &options);
    if (check(output != NULL, "solve_race_schedule returned output")) {
        free_jres_solver_input(input);
        return 1;
    }
    if (check(output->schedule_len == 1, "schedule has 1 stint") ||
        check(output->diagnosis_len == 0, "no diagnosis errors") ||
        check(strcmp(output->schedule[0].driver, "Driver1") == 0, "Driver1 assigned")) {
        free_jres_solver_output(output);
        free_jres_solver_input(input);
        return 1;
    }

    char* out_json = jres_output_to_json(output);
    if (check(out_json != NULL && strstr(out_json, "Driver1") != NULL &&
              strstr(out_json, "spotter-to-driver") != NULL,
              "jres_output_to_json contains Driver1 and roleCouplingMode")) {
        free_json_string(out_json);
        free_jres_solver_output(output);
        free_jres_solver_input(input);
        return 1;
    }

    free_json_string(out_json);
    free_jres_solver_output(output);
    free_jres_solver_input(input);
    return 0;
}
