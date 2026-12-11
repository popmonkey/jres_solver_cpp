/**
 * @author popmonkey+jres@gmail.com
 * @file src/constraints/balancing.cpp
 * @brief Implementation of load balancing constraints.
 */
#include "balancing.hpp"
#include "Highs.h"
#include <cmath>

namespace jres::constraints {

static const double kCostFairness = 10.0; 

void add_role_coupling_incentive(
    Highs* highs,
    const std::vector<jres::internal::TeamMember>& pool,
    const std::map<std::pair<jres::internal::ID, int>, int>& driverVars,
    const std::map<std::pair<jres::internal::ID, int>, int>& spotterVars,
    size_t numStints,
    double weight,
    JresRoleCouplingMode mode)
{
    if (numStints < 2 || std::abs(weight) < 1e-6) return;

    const bool coupleD2S = (mode == JRES_ROLE_COUPLING_DRIVER_TO_SPOTTER || mode == JRES_ROLE_COUPLING_BOTH);
    const bool coupleS2D = (mode == JRES_ROLE_COUPLING_SPOTTER_TO_DRIVER || mode == JRES_ROLE_COUPLING_BOTH);

    auto add_transition = [&](int v1, int v2) {
        int coupling_var = highs->getNumCol();
        // Continuous [0, 1] is exact: v1 and v2 are binary.
        highs->addVar(0.0, 1.0);
        highs->changeColCost(coupling_var, -weight);

        if (weight > 0.0) {
            // Rewarding transition (minimizing -weight * z): z <= v1, z <= v2
            highs->addRow(-kHighsInf, 0.0, 2, std::vector<int>{coupling_var, v1}.data(), std::vector<double>{1.0, -1.0}.data());
            highs->addRow(-kHighsInf, 0.0, 2, std::vector<int>{coupling_var, v2}.data(), std::vector<double>{1.0, -1.0}.data());
        } else {
            // Penalizing transition (minimizing |weight| * z): z >= v1 + v2 - 1
            highs->addRow(-1.0, kHighsInf, 3, std::vector<int>{coupling_var, v1, v2}.data(), std::vector<double>{1.0, -1.0, -1.0}.data());
        }
    };

    for (const auto &p : pool) {
        for (size_t s = 0; s < numStints - 1; ++s) {
            // Skip intra-block transitions where s and s+1 share the same block variable
            if (driverVars.count({p.nameId, (int)s}) && driverVars.count({p.nameId, (int)s + 1}) &&
                driverVars.at({p.nameId, (int)s}) == driverVars.at({p.nameId, (int)s + 1})) {
                continue;
            }

            if (coupleD2S) {
                auto dIt = driverVars.find({p.nameId, (int)s});
                auto sIt = spotterVars.find({p.nameId, (int)s + 1});
                if (dIt != driverVars.end() && sIt != spotterVars.end()) {
                    add_transition(dIt->second, sIt->second);
                }
            }

            if (coupleS2D) {
                auto sIt = spotterVars.find({p.nameId, (int)s});
                auto dIt = driverVars.find({p.nameId, (int)s + 1});
                if (sIt != spotterVars.end() && dIt != driverVars.end()) {
                    add_transition(sIt->second, dIt->second);
                }
            }
        }
    }
}

void add_balancing_constraints(
    Highs &highs,
    const std::vector<jres::internal::TeamMember> &participants,
    const jres::internal::SolverInput& input,
    const std::map<std::pair<jres::internal::ID, int>, int>& workVars,
    double avgStints)
{
    for (const auto &p : participants) {
        std::vector<int> stint_indices;
        std::vector<double> stint_values;
        
        std::map<int, double> varCounts;
        for (size_t s = 0; s < input.stints.size(); ++s) {
            if (workVars.count({p.nameId, (int)s})) {
                int v = workVars.at({p.nameId, (int)s});
                varCounts[v] += 1.0;
            }
        }
        for(auto const& [v, count] : varCounts) {
            stint_indices.push_back(v);
            stint_values.push_back(count);
        }

        if (stint_indices.empty()) continue;

        int total_stints_var = highs.getNumCol();
        highs.addVar(0.0, kHighsInf);
        stint_indices.push_back(total_stints_var);
        stint_values.push_back(-1.0);
        highs.addRow(0.0, 0.0, (int)stint_indices.size(), stint_indices.data(), stint_values.data());

        int over_avg_var = highs.getNumCol();
        highs.addVar(0.0, kHighsInf);
        int under_avg_var = highs.getNumCol();
        highs.addVar(0.0, kHighsInf);
        
        std::vector<int> idx_over = {over_avg_var, total_stints_var};
        std::vector<double> val_over = {1.0, -1.0};
        highs.addRow(0.0, kHighsInf, 2, idx_over.data(), val_over.data());
        highs.changeRowBounds(highs.getNumRow() - 1, -avgStints, kHighsInf);
        
        std::vector<int> idx_under = {under_avg_var, total_stints_var};
        std::vector<double> val_under = {1.0, 1.0};
        highs.addRow(0.0, kHighsInf, 2, idx_under.data(), val_under.data());
        highs.changeRowBounds(highs.getNumRow() - 1, avgStints, kHighsInf);

        highs.changeColCost(over_avg_var, kCostFairness);
        highs.changeColCost(under_avg_var, kCostFairness);
    }
}

} // namespace jres::constraints
