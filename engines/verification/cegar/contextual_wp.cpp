//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#include "engines/verification/cegar/contextual_wp.h"
#include <list>
#include <z3++.h>
#include "engines/verification/cegar/path_existence_checker.h"
#include "engines/verification/pa_states/abstract_path.h"
#include "engines/verification/pa_states/abstract_state.h"
#include "engines/verification/smt/model_z3_pa.h"
#include "model/ast/expression/expression.h"
#include "model/ast/expression/expression_utils.h"
#include "model/visitor/variable_substitution.h"
#include "smt/solver/smt_solver_z3.h"
#include "smt/vars_in_z3.h"

namespace CONTEXTUAL_WP {

    constexpr double timeoutMs = 60000;

    /** Solver over step 0 that contains the variable bounds and the abstract state. */
    z3::solver make_solver(const PathExistenceChecker& checker, const AbstractState& abstract_state) {
        const auto& model_z3 = checker.get_model_z3();
        Z3_IN_PLAJA::SMTSolver collector(model_z3.share_context());
        model_z3.add_bounds(collector, 0, model_z3.ignore_locs());
        model_z3.add_to(abstract_state, collector, 0);
        z3::solver solver(model_z3.get_context_z3());
        solver.add(collector.collect_assertions());
        PathExistenceChecker::set_timeout(solver, timeoutMs);
        return solver;
    }

}

ContextualWp::ContextualWp(const AbstractPath& path, const PathExistenceChecker& checker):
    path(&path)
    , checker(&checker)
    , numSimplified(0) {}

ContextualWp::~ContextualWp() = default;

const std::unordered_map<VariableID_type, PLAJA::integer>& ContextualWp::get_fixed_values(StepIndex_type step) {

    const auto [it, is_new] = fixedValues.try_emplace(step);
    auto& fixed = it->second;
    if (not is_new) { return fixed; }

    auto solver = CONTEXTUAL_WP::make_solver(*checker, path->get_pa_state(step));
    if (solver.check() != z3::sat) { return fixed; } // Empty or undecided: nothing is simplified.

    /* A variable is fixed iff there is no state with a value different from the one in the model. */
    const auto solution = solver.get_model();
    for (auto var_it = checker->get_model_z3().get_state_vars(0).varIterator(); !var_it.end(); ++var_it) {
        const auto& var = var_it.var_z3_expr();
        if (not var.is_int()) { continue; }
        const auto value = solution.eval(var, true);
        int64_t value_int = 0;
        if (not value.is_numeral_i64(value_int)) { continue; }
        solver.push();
        solver.add(var != value);
        if (solver.check() == z3::unsat) { fixed.emplace(var_it.var(), static_cast<PLAJA::integer>(value_int)); }
        solver.pop();
    }

    return fixed;
}

std::unique_ptr<Expression> ContextualWp::simplify(const Expression& pred, StepIndex_type step, bool& is_constant) {

    const auto& fixed = get_fixed_values(step);
    if (fixed.empty()) { return nullptr; }

    std::list<std::unique_ptr<Expression>> values;
    std::unordered_map<VariableID_type, const Expression*> substitution;
    for (const auto& [var, value]: fixed) {
        values.push_back(PLAJA_EXPRESSION::make_int(value));
        substitution.emplace(var, values.back().get());
    }

    auto simplified = VariableSubstitution::substitute(substitution, pred);
    if (not simplified) { return nullptr; }

    /* Equivalent in the abstract state? */
    const auto& model_z3 = checker->get_model_z3();
    const auto pred_z3 = model_z3.to_z3_condition(pred, 0);
    const auto simplified_z3 = model_z3.to_z3_condition(*simplified, 0);
    auto solver = CONTEXTUAL_WP::make_solver(*checker, path->get_pa_state(step));
    solver.add(pred_z3 != simplified_z3);
    if (solver.check() != z3::unsat) { return nullptr; }

    ++numSimplified;
    const auto truth_value = simplified_z3.simplify();
    is_constant = truth_value.is_true() or truth_value.is_false();
    return simplified;
}
