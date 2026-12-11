/**
 * @author popmonkey+jres@gmail.com
 * @file src/constraints/balancing.hpp
 * @brief Header for load balancing constraints.
 */
#pragma once
#include "../jres_internal_types.hpp"
#include "jres_solver/jres_solver.hpp"
#include <map>
#include <vector>

class Highs;

namespace jres::constraints {

    void add_role_coupling_incentive(
        Highs* highs,
        const std::vector<jres::internal::TeamMember>& pool,
        const std::map<std::pair<jres::internal::ID, int>, int>& driverVars,
        const std::map<std::pair<jres::internal::ID, int>, int>& spotterVars,
        size_t numStints,
        double weight,
        JresRoleCouplingMode mode = JRES_ROLE_COUPLING_DRIVER_TO_SPOTTER);

    void add_balancing_constraints(
        Highs &highs,
        const std::vector<jres::internal::TeamMember> &participants,
        const jres::internal::SolverInput& input,
        const std::map<std::pair<jres::internal::ID, int>, int>& workVars,
        double avgStints);

}
