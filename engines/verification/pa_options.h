//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2022) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_PA_OPTIONS_H
#define PLAJA_PA_OPTIONS_H

#include <string>
#include "include/ct_config_const.h"

namespace PLAJA_OPTION {

    // (Policy) Predicate Abstraction
    extern const std::string explicit_initial_state_enum;
    extern const std::string inc_op_app_test;
    extern const std::string query_per_branch;
    extern const std::string pa_app_cache;
    extern const std::string lazyNonTerminalPush;
    extern const std::string lazyPolicyInterfacePush;

    // PACegar
    extern const std::string max_num_preds;
    extern const std::string guards_as_preds;
    extern const std::string terminal_as_preds;
    extern const std::string pa_state_aware;
    extern const std::string check_policy_spuriousness;
    extern const std::string compute_wp;
    extern const std::string state_invariants;
    extern const std::string interpolation_refinement;
    extern const std::string fnn_refinement;
    extern const std::string contextual_wp;
    extern const std::string add_guards;
    extern const std::string add_predicates;
    extern const std::string exclude_entailments;
    extern const std::string re_sub;
    extern const std::string predicates_file;
    extern const std::string save_intermediate_predicates;

    extern const std::string cacheWitnesses; // only used internally

}

namespace PLAJA_OPTION_DEFAULT {

    constexpr bool inc_op_app_test(true);
    constexpr bool query_per_branch(true);
    constexpr bool pa_app_cache(true);
    constexpr bool lazyNonTerminalPush(true);
    constexpr bool lazyPolicyInterfacePush(false);

    constexpr int max_num_preds(16777216); // Just a large number, 2^24.
    constexpr bool guards_as_preds(false);
    constexpr bool terminal_as_preds(false);
    constexpr bool pa_state_aware(false);
    constexpr bool check_policy_spuriousness(true);
    constexpr bool compute_wp(true);
    constexpr bool state_invariants(false);
    constexpr bool interpolation_refinement(false);
    constexpr bool fnn_refinement(false);
    constexpr bool contextual_wp(false);
    constexpr bool exclude_entailments(true);
}

/* Fixed settings. They were options, but all versions use the same value, so they are fixed for simplicity. */
namespace PLAJA_FIXED {

    constexpr bool incremental_search(true); // Reuse the search space between CEGAR iterations.
    constexpr bool predicate_relations(true); // Use implications between predicates (x <= 3 implies x <= 5) when enumerating states.
    constexpr bool predicate_entailments(true); // Take predicate values that the operator and the source state entail without a solver call.
    constexpr bool check_for_pa_terminal_states(PLAJA_GLOBAL::enableTerminalStateSupport); // Drop abstract states that are terminal.

}

#endif //PLAJA_PA_OPTIONS_H
