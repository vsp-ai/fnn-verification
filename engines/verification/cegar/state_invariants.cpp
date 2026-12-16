//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#include "engines/verification/cegar/state_invariants.h"
#include "core/configuration.h"
#include "core/exception/runtime_exception.h"
#include "model/ast/expression/non_standard/predicates_expression.h"
#include "model/ast/model.h"
#include "smt/constraint_z3.h"
#include "smt/model/model_z3.h"
#include "smt/solver/smt_solver_z3.h"
#include "smt/successor_generation/action_op_to_z3.h"
#include "smt/successor_generation/successor_generator_to_z3.h"
#include "successor_generation/action_op.h"
#include "successor_generation/successor_generator_c.h"

void STATE_INVARIANTS::check_inductive(const PredicatesExpression& invariants, const PLAJA::Configuration& config) {

    const ModelZ3 model_z3(config);
    const bool do_locs = not model_z3.ignore_locs();

    const auto conjunction = [&](StepIndex_type step) {
        z3::expr_vector conjuncts(model_z3.get_context_z3());
        for (auto it = invariants.predicatesIterator(); !it.end(); ++it) { conjuncts.push_back(model_z3.to_z3_condition(*it, step)); }
        return z3::mk_and(conjuncts);
    };

    /* Start states. */
    {
        Z3_IN_PLAJA::SMTSolver solver(model_z3.share_context());
        model_z3.add_bounds(solver, 0, not do_locs);
        model_z3.add_start(solver, true);
        solver.add(!conjunction(0));
        if (solver.check() or solver.is_unknown()) { throw RuntimeException("State invariants: could not prove that they hold in every start state."); }
    }

    /* Transitions. */
    Z3_IN_PLAJA::SMTSolver solver(model_z3.share_context());
    model_z3.add_bounds(solver, 0, not do_locs);
    model_z3.add_bounds(solver, 1, not do_locs);
    model_z3.exclude_terminal(solver, 0);
    model_z3.exclude_reach(solver, 0);
    solver.add(conjunction(0));
    solver.add(!conjunction(1));

    const SuccessorGeneratorToZ3 successor_generator(model_z3);
    const auto check_label = [&](ActionLabel_type label) {
        for (const auto* action_op: successor_generator.get_action_structure(label)) {
            for (UpdateIndex_type update = 0; update < action_op->size(); ++update) {
                solver.push();
                action_op->to_z3(update, model_z3.get_src_vars(), model_z3.get_target_vars(), do_locs, true)->add_to_solver(solver);
                const bool violated = solver.check_pop() or solver.is_unknown();
                if (violated) { throw RuntimeException("State invariants: could not prove that they are preserved by " + action_op->_concrete().label_to_str(&model_z3.get_model()) + " (update " + std::to_string(update) + ")."); }
            }
        }
    };
    check_label(ACTION::silentAction);
    for (ActionLabel_type label = 0; label < static_cast<ActionLabel_type>(model_z3.get_model().get_number_actions()); ++label) { check_label(label); }

}
