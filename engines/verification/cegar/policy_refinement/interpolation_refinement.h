//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_INTERPOLATION_REFINEMENT_H
#define PLAJA_INTERPOLATION_REFINEMENT_H

#include <chrono>
#include <memory>
#include <vector>
#include <z3++.h>
#include "core/using_core.h"
#include "core/utils/default_constructors.h"
#include "engines/verification/cegar/forward_cegar.h"
#include "engines/verification/cegar/policy_refinement/policy_refinement.h"
#include "engines/verification/pa_states/forward_pa_states.h"
#include "engines/verification/using_predicate_abstraction.h"
#include "model/ast/expression/forward_expression.h"
#include "model/ast/forward_ast.h"

/**
 * Policy refinement by interpolation (--policy-refinement "interpolation()"), for FNN policies.
 *
 * Let the concretization of an abstract path fail at step k, since the policy does not select the label of the path.
 * If the states reachable along the abstract path prefix (A) and the states in which the label is selected (B) are disjoint
 * in step k, then a linear predicate w.s <= c over the integer state variables is computed that holds in A and not in B.
 * The coefficients w are kept small and c is the weakest valid threshold. The predicate and its weakest preconditions are
 * added to the abstraction if they eliminate the abstract path prefix. Otherwise, split() with its default parameters is used.
 */
class InterpolationRefinement final: public PolicyRefinement {

private:
    using Clock = std::chrono::steady_clock;

    const PathExistenceChecker* checker;
    std::unique_ptr<SplitRefinement> fallback;
    std::vector<const VariableDeclaration*> vars; // Variables of the interpolant: integer state variables, no arrays.

    [[nodiscard]] z3::expr_vector encode_prefix(const AbstractPath& path, StepIndex_type step) const;
    [[nodiscard]] z3::expr_vector encode_selection(const AbstractPath& path, StepIndex_type step, ActionLabel_type label) const;

    /** Weakest interpolant; nullptr if there is none of the supported shape or the time is exceeded. */
    [[nodiscard]] std::unique_ptr<Expression> compute_interpolant(const AbstractPath& path, StepIndex_type step, ActionLabel_type label) const;

    [[nodiscard]] std::unique_ptr<Expression> to_expression(const std::vector<long long>& coefficients, long long threshold) const;

public:
    InterpolationRefinement(const PLAJA::Configuration& config, const PathExistenceChecker& checker);
    ~InterpolationRefinement() override;
    DELETE_CONSTRUCTOR(InterpolationRefinement)

    /** @return true iff predicates were added to the result; otherwise the result is unchanged. */
    [[nodiscard]] bool refine(SpuriousnessResult& result, ActionLabel_type label) const;

    [[nodiscard]] bool needs_witness() const override;
    void add_refinement_preds(SpuriousnessResult& result, ActionLabel_type action, const StateBase* witness, const StateBase* concretization) const override;

};

#endif //PLAJA_INTERPOLATION_REFINEMENT_H
