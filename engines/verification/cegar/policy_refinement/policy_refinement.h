//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_POLICY_REFINEMENT_H
#define PLAJA_POLICY_REFINEMENT_H

#include <memory>
#include "core/forward_states.h"
#include "core/using_core.h"
#include "core/utils/default_constructors.h"
#include "engines/verification/cegar/forward_cegar.h"

namespace PLAJA { class Configuration; }

/**
 * Refinement of a spurious path at a step where the policy does not select the label of the path (--policy-refinement).
 * The subclasses are the classes of the option: split(), and for FNN policies interpolation() and fnn().
 */
class PolicyRefinement {

public:
    PolicyRefinement() = default;
    virtual ~PolicyRefinement() = 0;
    DELETE_CONSTRUCTOR(PolicyRefinement)

    [[nodiscard]] static std::unique_ptr<PolicyRefinement> construct(const PLAJA::Configuration& config, const PathExistenceChecker& checker);

    /** Whether the refinement uses a witness, i.e., a state of the abstract state in which the policy selects the label. */
    [[nodiscard]] virtual bool needs_witness() const = 0;

    virtual void add_refinement_preds(SpuriousnessResult& result, ActionLabel_type action, const StateBase* witness, const StateBase* concretization) const = 0;

};

#endif //PLAJA_POLICY_REFINEMENT_H
