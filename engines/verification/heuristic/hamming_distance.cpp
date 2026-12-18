//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2022) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "engines/verification/heuristic/hamming_distance.h"
#include "core/configuration.h"
#include "smt/solver/smt_solver_z3.h"
#include "engines/verification/optimization/pa_entailments.h"
#include "engines/verification/optimization/predicate_relations.h"
#include "engines/verification/pa_states/abstract_state.h"
#include "engines/verification/smt/model_z3_pa.h"
#include "engines/verification/heuristic/heuristic_state_queue.h"

HammingDistance::HammingDistance(const PLAJA::Configuration& config, const ModelZ3PA& model_pa):
    entailments(new PaEntailments(config, model_pa, model_pa.get_reach())) {

    PLAJA_LOG_DEBUG_IF(not entailments->has_stats(), PLAJA_UTILS::to_red_string("Hamming distance without stats."))

    increment();
}

HammingDistance::~HammingDistance() = default;

/* */

HeuristicValue_type HammingDistance::_evaluate(const AbstractState& state) { return static_cast<const HammingDistance*>(this)->_evaluate(state); }

HeuristicValue_type HammingDistance::_evaluate(const AbstractState& state) const {

    /* |p_unsafe - s_p| where p_unsafe(i) = 1 if "unsafe => p_i" and p_unsafe(p_i) = 0 "if unsafe => !p_i". */
    int distance = 0;

    for (const auto& [pred_index, value]: entailments->get_entailments()) {

        PLAJA_ASSERT(state.is_set(pred_index))

        /* We distinguish matched truth values (distance 0) and unmatched truth values (1). */
        distance += (value != state.predicate_value(pred_index) ? 1 : 0);
    }

    return distance;
}

void HammingDistance::increment() { entailments->increment(); }
