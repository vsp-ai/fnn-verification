//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2020) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_USING_PREDICATE_ABSTRACTION_H
#define PLAJA_USING_PREDICATE_ABSTRACTION_H

#include "include/ct_config_const.h"
#include "assertions.h"

#include "core/using_core.h"
#include "smt/using_smt.h"

class StateValues;

using PredicatesNumber_type = unsigned int;
using PredicateIndex_type = unsigned int;

namespace PREDICATE {

    constexpr PredicateIndex_type none = static_cast<PredicateIndex_type>(-1);

    constexpr PLAJA::floating predicateSplitPrecision = 1.0e-3;

}

namespace PA {

    using TruthValueType = bool;
    using EntailmentValueType = bool;

    constexpr TruthValueType False = false;
    constexpr TruthValueType True = true;

    inline constexpr bool is_unknown(TruthValueType /*value*/) { return false; } // "return false" is a hard assumption throughout the code base

}

#endif //PLAJA_USING_PREDICATE_ABSTRACTION_H
