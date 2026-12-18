//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2020) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "smt/solution_enumerator/solution_enumerator_td.h"
#include "core/state_values.h"
#include "smt/model/model_z3.h"
#include "smt/solver/smt_solver_z3.h"
#include "smt/solver/solution_z3.h"
#include "smt/vars_in_z3.h"

SolutionEnumeratorTD::SolutionEnumeratorTD(Z3_IN_PLAJA::SMTSolver& solver_ref, const ModelZ3& model_z3):
    SolutionEnumeratorBase(model_z3.get_model_info())
    , solver(&solver_ref)
    , stateIndexes(model_z3.get_src_vars().cache_state_indexes(false)) {
    PLAJA_ASSERT(static_cast<const z3::context&>(solver->get_context_z3()) == model_z3.get_context_z3())
}

SolutionEnumeratorTD::~SolutionEnumeratorTD() = default;

/* */

void SolutionEnumeratorTD::enumerate(StateValues& state_values) { // NOLINT(misc-no-recursion)
    if (solver->check()) {
        auto solution = solver->get_solution();
        /* Extract solution. */
        stateIndexes->extract_solution(*solution, state_values);
        /* Add solution. */
        solutions.emplace_back(state_values);
        /* Proceed excluding solution (i.e., distribute or-not-disjunction over recursion tree). */
        for (auto it = stateIndexes->iterator(); !it.end(); ++it) {
            solver->push();
            solver->add(it.state_index_z3() != solution->eval(it.state_index_z3(), true));
            enumerate(state_values);
            solver->pop();
        }
    }
}

/* */

void SolutionEnumeratorTD::initialize() {
    solutions.clear();
    auto constructor = get_constructor();
    enumerate(constructor);
    set_initialized();
}

/* */

