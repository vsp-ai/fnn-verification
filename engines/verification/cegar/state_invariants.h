//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_STATE_INVARIANTS_H
#define PLAJA_STATE_INVARIANTS_H

#include "core/forward_factories.h"

class PredicatesExpression;

namespace STATE_INVARIANTS {

    /**
     * Prove that the conjunction of the invariants holds in every start state (including the model's initial state), and
     * after every operator applied to a state in which it holds (for any policy). Operators applied to terminal states or
     * to reach states are left out: a shortest path to a reach state contains neither before its end.
     * Throws a RuntimeException otherwise, since a wrong invariant would make the verification unsound.
     * @param config: model and property information, the latter without the invariants.
     */
    extern void check_inductive(const PredicatesExpression& invariants, const PLAJA::Configuration& config);

}

#endif //PLAJA_STATE_INVARIANTS_H
