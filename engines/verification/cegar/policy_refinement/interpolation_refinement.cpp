//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#include "engines/verification/cegar/policy_refinement/interpolation_refinement.h"
#include "engines/verification/cegar/policy_refinement/split_refinement.h"
#include <algorithm>
#include "core/search_engine.h"
#include "engines/verification/cegar/path_existence_checker.h"
#include "engines/verification/cegar/policy_refinement/interpolation_refinement_aux.h"
#include "engines/verification/cegar/spuriousness_result.h"
#include "engines/verification/pa_states/abstract_path.h"
#include "engines/verification/pa_states/abstract_state.h"
#include "engines/verification/smt/model_z3_pa.h"
#include "model/ast/expression/binary_op_expression.h"
#include "model/ast/expression/expression_utils.h"
#include "model/ast/expression/variable_expression.h"
#include "model/ast/model.h"
#include "model/ast/type/declaration_type.h"
#include "model/ast/variable_declaration.h"
#include "smt/context_z3.h"
#include "smt/solver/smt_solver_z3.h"

namespace POLICY_INTERPOLATION {

    constexpr double budgetMs = 10000; // For the computation of an interpolant, and for the check that it eliminates the path.

}

/**********************************************************************************************************************/

InterpolationRefinement::InterpolationRefinement(const PLAJA::Configuration& config, const PathExistenceChecker& checker):
    checker(&checker)
    , fallback(std::make_unique<SplitRefinement>(config, *checker.get_interface())) {
    PLAJA_ASSERT(checker.has_fnn())
    const auto& model = checker.get_model_z3().get_model();
    for (std::size_t i = 0; i < model.get_number_variables(); ++i) {
        const auto* var = model.get_variable(i);
        if (not var->is_transient() and var->get_type()->is_integer_type() and not var->get_type()->is_array_type()) { vars.push_back(var); }
    }
}

InterpolationRefinement::~InterpolationRefinement() = default;

bool InterpolationRefinement::needs_witness() const { return fallback->needs_witness(); }

void InterpolationRefinement::add_refinement_preds(SpuriousnessResult& result, ActionLabel_type action, const StateBase* witness, const StateBase* concretization) const {
    if (not refine(result, action)) { fallback->add_refinement_preds(result, action, witness, concretization); }
}

/**********************************************************************************************************************/

z3::expr_vector InterpolationRefinement::encode_prefix(const AbstractPath& path, StepIndex_type step) const {
    const auto& model_z3 = checker->get_model_z3();
    const bool do_locs = not model_z3.ignore_locs();
    Z3_IN_PLAJA::SMTSolver collector(model_z3.share_context());
    for (StepIndex_type i = 0; i <= step; ++i) { model_z3.add_bounds(collector, i, not do_locs); }
    model_z3.add_start(collector, true);
    for (StepIndex_type i = 0; i <= step; ++i) { model_z3.add_to(path.get_pa_state(i), collector, i); }
    for (auto it = path.init_prefix_iterator(step); !it.end(); ++it) {
        if (checker->encode_non_terminal()) { model_z3.exclude_terminal(collector, it.get_step()); }
        model_z3.add_action_op(collector, it.get_op_id(), it.get_update_index(), do_locs, true, it.get_step());
        model_z3.add_fnn(collector, it.get_step());
        model_z3.add_output_interface(collector, it.retrieve_label(), it.get_step());
    }
    return collector.collect_assertions();
}

z3::expr_vector InterpolationRefinement::encode_selection(const AbstractPath& path, StepIndex_type step, ActionLabel_type label) const {
    const auto& model_z3 = checker->get_model_z3();
    Z3_IN_PLAJA::SMTSolver collector(model_z3.share_context());
    model_z3.add_bounds(collector, step, model_z3.ignore_locs());
    model_z3.add_to(path.get_pa_state(step), collector, step);
    model_z3.add_fnn(collector, step);
    model_z3.add_output_interface(collector, label, step);
    return collector.collect_assertions();
}

std::unique_ptr<Expression> InterpolationRefinement::to_expression(const std::vector<long long>& coefficients, long long threshold) const {
    const auto make_binary = [](BinaryOpExpression::BinaryOp op, std::unique_ptr<Expression>&& left, std::unique_ptr<Expression>&& right) {
        auto expr = std::make_unique<BinaryOpExpression>(op);
        expr->set_left(std::move(left));
        expr->set_right(std::move(right));
        expr->determine_type();
        return expr;
    };
    std::unique_ptr<Expression> sum;
    for (std::size_t i = 0; i < vars.size(); ++i) {
        if (coefficients[i] == 0) { continue; }
        std::unique_ptr<Expression> addend = std::make_unique<VariableExpression>(*vars[i]);
        if (coefficients[i] != 1) { addend = make_binary(BinaryOpExpression::TIMES, PLAJA_EXPRESSION::make_int(static_cast<PLAJA::integer>(coefficients[i])), std::move(addend)); }
        sum = sum ? make_binary(BinaryOpExpression::PLUS, std::move(sum), std::move(addend)) : std::move(addend);
    }
    PLAJA_ASSERT(sum)
    return make_binary(BinaryOpExpression::LE, std::move(sum), PLAJA_EXPRESSION::make_int(static_cast<PLAJA::integer>(threshold)));
}

/**********************************************************************************************************************/

std::unique_ptr<Expression> InterpolationRefinement::compute_interpolant(const AbstractPath& path, StepIndex_type step, ActionLabel_type label) const {

    const auto& model_z3 = checker->get_model_z3();
    auto& context = model_z3.get_context_z3();

    const auto deadline = Clock::now() + std::chrono::duration<double, std::milli>(POLICY_INTERPOLATION::budgetMs);
    const POLICY_INTERPOLATION::Checker check { context, [deadline]() {
        const double left = std::min(std::chrono::duration<double, std::milli>(deadline - Clock::now()).count(), SearchEngine::time_left() * 1000);
        return left <= 1 ? 0 : static_cast<unsigned int>(left);
    } };

    std::vector<z3::expr> state_vars;
    state_vars.reserve(vars.size());
    for (const auto* var: vars) { state_vars.push_back(model_z3.get_var(var->get_id(), step)); }

    const auto selection = encode_selection(path, step, label);
    z3::solver solver_prefix(context);
    z3::solver solver_selection(context);
    solver_prefix.add(encode_prefix(path, step));
    solver_selection.add(selection);

    /* Both sides must be satisfiable, but not together. */
    POLICY_INTERPOLATION::Samples samples;
    z3::model solution(context);
    if (check(solver_prefix, nullptr, &solution) != z3::sat) { return nullptr; }
    samples.add(true, POLICY_INTERPOLATION::project(solution, state_vars));
    if (check(solver_selection, nullptr, &solution) != z3::sat) { return nullptr; }
    samples.add(false, POLICY_INTERPOLATION::project(solution, state_vars));
    const z3::expr selection_expr = z3::mk_and(selection);
    if (check(solver_prefix, &selection_expr, nullptr) != z3::unsat) { return nullptr; }

    const auto separator = POLICY_INTERPOLATION::synthesize(check, solver_prefix, solver_selection, state_vars, samples);
    if (separator.status != "certified") { return nullptr; }

    /* Weakest threshold: w.s <= c holds in the prefix states for the threshold of the synthesis, hence also for any larger one. */
    long long min_selection = 0;
    const auto sum = POLICY_INTERPOLATION::term(context, state_vars, separator.w);
    if (POLICY_INTERPOLATION::extremum(check, solver_selection, sum, false, POLICY_INTERPOLATION::value(separator.w, samples.b.front()), min_selection) != z3::sat) { return nullptr; }

    return to_expression(separator.w, min_selection - 1);
}

bool InterpolationRefinement::refine(SpuriousnessResult& result, ActionLabel_type label) const {

    const auto& path = result.get_path();
    const StepIndex_type step = result.get_spurious_prefix_length();
    PLAJA_ASSERT(path.retrieve_label(path.get_op_id(step)) == label)
    checker->get_model_z3().generate_steps(step + 1);

    auto interpolant = compute_interpolant(path, step, label);
    if (not interpolant) {
        PLAJA_LOG("Policy interpolation: no interpolant, using the standard refinement.")
        return false;
    }

    const auto interpolant_str = interpolant->to_string();
    result.add_refinement_predicate_wp(std::move(interpolant));
    const auto new_preds = result.get_wp_predicates();

    if (new_preds.empty() or checker->check_refined_prefix(path, step, new_preds, true, &label, POLICY_INTERPOLATION::budgetMs) != PathExistenceChecker::RefinedPrefix::Eliminated) {
        result.discard_wp_predicates();
        PLAJA_LOG("Policy interpolation: " + interpolant_str + " does not eliminate the path, using the standard refinement.")
        return false;
    }

    PLAJA_LOG("Policy interpolation: " + interpolant_str)
    return true;
}
