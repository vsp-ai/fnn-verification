//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_CONTEXTUAL_WP_H
#define PLAJA_CONTEXTUAL_WP_H

#include <memory>
#include <unordered_map>
#include "core/using_core.h"
#include "core/utils/default_constructors.h"
#include "engines/verification/cegar/forward_cegar.h"
#include "engines/verification/pa_states/forward_pa_states.h"
#include "engines/verification/using_predicate_abstraction.h"
#include "model/ast/expression/forward_expression.h"

/**
 * Contextual weakest precondition (--weakest-precondition "contextual()").
 * A wp predicate generated at a step of an abstract path is simplified in the abstract state of that step:
 * variables that have a unique value in the abstract state are replaced by this value.
 */
class ContextualWp final {

private:
    const AbstractPath* path;
    const PathExistenceChecker* checker;
    std::unordered_map<StepIndex_type, std::unordered_map<VariableID_type, PLAJA::integer>> fixedValues; // Cache per step.
    std::size_t numSimplified;

    [[nodiscard]] const std::unordered_map<VariableID_type, PLAJA::integer>& get_fixed_values(StepIndex_type step);

public:
    ContextualWp(const AbstractPath& path, const PathExistenceChecker& checker);
    ~ContextualWp();
    DELETE_CONSTRUCTOR(ContextualWp)

    /**
     * @param is_constant: set to true iff the result has the same truth value in every state of the abstract state.
     * @return predicate equivalent to pred in the abstract state at step (checked by SMT); nullptr if there is nothing to simplify.
     */
    [[nodiscard]] std::unique_ptr<Expression> simplify(const Expression& pred, StepIndex_type step, bool& is_constant);

    [[nodiscard]] inline std::size_t get_num_simplified() const { return numSimplified; }

};

#endif //PLAJA_CONTEXTUAL_WP_H
