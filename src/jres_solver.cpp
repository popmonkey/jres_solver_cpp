/**
 * @author popmonkey+jres@gmail.com
 * @file src/jres_solver.cpp
 * @brief C-API implementation for the JRES Solver library.
 */
#include "jres_solver/jres_solver.hpp"
#include "jres_internal_types.hpp"
#include "jres_standard_solver.hpp"
#include "version.h"

JRES_SOLVER_API const char* jres_get_version() {
    return JRES_VERSION_STRING;
}

namespace {
JresSolverOutput* make_error_output(const std::string& message) {
    JresSolverOutput* error_output = new JresSolverOutput();
    error_output->schedule_len = 0;
    error_output->schedule = nullptr;
    error_output->diagnosis_len = 1;
    error_output->diagnosis = new const char*[1];
    error_output->diagnosis[0] = jres::internal::allocate_and_copy(message);
    return error_output;
}
} // namespace

JRES_SOLVER_API JresSolverOutput* solve_race_schedule(const JresSolverInput* input, const JresSolverOptions* options) {
    if (!input) {
        return make_error_output("Input pointer is null");
    }
    if (!options) {
        return make_error_output("Options pointer is null");
    }
    try {
        jres::internal::SolverInput internal_input = jres::internal::from_c_input(input);
        JresStandardSolver solver(internal_input, *options, false);
        jres::internal::SolverOutput internal_output = solver.solve();
        return jres::internal::to_c_output(internal_output, *options);
    } catch (const std::exception& e) {
        return make_error_output(e.what());
    } catch (...) {
        return make_error_output("Unknown internal error in solve_race_schedule");
    }
}

JRES_SOLVER_API JresSolverOutput* diagnose_race_schedule(const JresSolverInput* input, const JresSolverOptions* options) {
    if (!input) {
        return make_error_output("Input pointer is null");
    }
    if (!options) {
        return make_error_output("Options pointer is null");
    }
    try {
        jres::internal::SolverInput internal_input = jres::internal::from_c_input(input);
        JresStandardSolver solver(internal_input, *options, true);
        jres::internal::SolverOutput internal_output = solver.solve();
        return jres::internal::to_c_output(internal_output, *options);
    } catch (const std::exception& e) {
        return make_error_output(e.what());
    } catch (...) {
        return make_error_output("Unknown internal error in diagnose_race_schedule");
    }
}

JRES_SOLVER_API void free_json_string(char* json_string) {
    delete[] json_string;
}
