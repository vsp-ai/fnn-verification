//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2021) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_PA_CONFIG_CONST_H
#define PLAJA_PA_CONFIG_CONST_H

#pragma GCC diagnostic push
#pragma ide diagnostic ignored "Simplify"

#include "include/pa_config.h"

/** const expr in C++ for easier usage */

namespace PLAJA_GLOBAL {

#ifdef ENABLE_HEURISTIC_SEARCH_PA
    constexpr bool enableHeuristicSearchPA = true;
#else
    constexpr bool enableHeuristicSearchPA = false;
#endif

#ifdef QUERY_PER_BRANCH_INIT
    constexpr bool queryPerBranchInit = true;
#else
    constexpr bool queryPerBranchInit = false;
#endif

#ifdef QUERY_PER_BRANCH_EXPANSION
    constexpr bool queryPerBranchExpansion = true;
#else
    constexpr bool queryPerBranchExpansion = false;
#endif

    /******************************************************************************************************************/

#ifdef REUSE_SOLUTIONS
    constexpr bool reuseSolutions = true;
#else
    constexpr bool reuseSolutions = false;
#endif
    static_assert(reuseSolutions); // assumption for now, related to incremental search option

#ifdef ROUND_RELAXED_SOLUTIONS
    constexpr bool roundRelaxedSolutions = true;
#else
    constexpr bool roundRelaxedSolutions = false;
#endif

    // always rounding solutions of relaxed queries if reusing solutions
    static_assert(not reuseSolutions or roundRelaxedSolutions);

    /******************************************************************************************************************/

    // not set via cmake
#define USE_MATCH_TREE

#ifdef USE_MATCH_TREE
    constexpr bool useIncMt = true;
#else
    constexpr bool useIncMt = false;
#endif

    constexpr bool useRefReg = false;

    static_assert(useIncMt);
}

#pragma GCC diagnostic pop

#endif //PLAJA_PA_CONFIG_CONST_H