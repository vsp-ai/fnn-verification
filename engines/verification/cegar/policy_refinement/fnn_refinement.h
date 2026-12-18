//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_FNN_REFINEMENT_H
#define PLAJA_FNN_REFINEMENT_H

#include <memory>
#include <set>
#include <vector>
#include "core/forward_states.h"
#include "core/using_core.h"
#include "core/utils/default_constructors.h"
#include "engines/verification/cegar/forward_cegar.h"
#include "engines/verification/cegar/policy_refinement/policy_refinement.h"
#include "engines/verification/pa_states/forward_pa_states.h"
#include "engines/verification/using_predicate_abstraction.h"
#include "model/ast/expression/forward_expression.h"

class Jani2FNN;

/**
 * Policy refinement by atoms of the FNN (--policy-refinement "fnn()").
 *
 * Let the concretization of an abstract path fail at step k, since the policy does not select the label of the path.
 * In the abstract state at k, the selection of the label is described by a formula with at most 3 literals over the input
 * atoms of the FNN (and the applicability of actions), if there is one. The formula is certified by SMT. If one of its atoms
 * separates the witness (label selected) from the concretization (label not selected), then the atoms and their weakest
 * preconditions are added to the abstraction. Otherwise, split() with its default parameters is used.
 */
class FnnRefinement final: public PolicyRefinement {

private:
    const PathExistenceChecker* checker;
    const Jani2FNN* interface;
    std::unique_ptr<SplitRefinement> fallback;
    std::vector<std::unique_ptr<Expression>> atoms; // FNN atoms as predicates; empty if one is not linear over integer variables.

    /** Atoms of the selection formula; empty if there is none or the budget is exceeded. */
    [[nodiscard]] std::set<std::size_t> compute_selection_atoms(const AbstractPath& path, StepIndex_type step, ActionLabel_type label) const;

public:
    FnnRefinement(const PLAJA::Configuration& config, const PathExistenceChecker& checker, const Jani2FNN& interface);
    ~FnnRefinement() override;
    DELETE_CONSTRUCTOR(FnnRefinement)

    /** @return true iff predicates were added to the result; otherwise the result is unchanged. */
    [[nodiscard]] bool refine(SpuriousnessResult& result, ActionLabel_type label, const StateBase& witness, const StateBase& concretization) const;

    [[nodiscard]] bool needs_witness() const override;
    void add_refinement_preds(SpuriousnessResult& result, ActionLabel_type action, const StateBase* witness, const StateBase* concretization) const override;

};

#endif //PLAJA_FNN_REFINEMENT_H
