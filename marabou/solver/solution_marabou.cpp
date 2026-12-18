//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2023) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "marabou/solver/solution_marabou.h"
#include "core/utils/floating_utils.h"
#include "core/utils/utils.h"
#include "marabou/constraints_in_marabou.h"
#include "marabou/marabou_query.h"

MARABOU_IN_PLAJA::Solution::Solution(const MARABOU_IN_PLAJA::MarabouQuery& query_):
    query(&query_)
    , assignment()
    , clippedAssignment() {
}

MARABOU_IN_PLAJA::Solution::~Solution() = default;

void MARABOU_IN_PLAJA::Solution::set_value(MarabouVarIndex_type var, MarabouFloating_type val) {
    PLAJA_ASSERT(not assignment.count(var))

    /*
     * OOB solutions are possible due to numeric issues.
     * We only clip if val violates bounds beyond tolerance however.
     */
    if constexpr (PLAJA_GLOBAL::marabouHandleNumericIssues) {

        const auto lb = query->get_lower_bound(var);
        const auto ub = query->get_upper_bound(var);
        if (FloatUtils::lt(val, lb)) {
            clippedAssignment.emplace(var, val);
            val = lb;
        } else if (FloatUtils::gt(val, ub)) {
            clippedAssignment.emplace(var, val);
            val = ub;
        }

    }

    assignment.emplace(var, val);
}

/**********************************************************************************************************************/

FCT_IF_DEBUG(void MARABOU_IN_PLAJA::Solution::dump() const {

    std::stringstream ss;

    const auto end = assignment.cend();
    for (MarabouVarIndex_type var = 0; var < query->_query().getNumberOfVariables(); ++var) { // To preserve order.
        const auto it = assignment.find(var);
        if (it != end) { ss << "[" << var << ": " << it->second << "]" << PLAJA_UTILS::commaString << PLAJA_UTILS::spaceString; }
    }

    PLAJA_LOG_DEBUG(ss.str())

})
