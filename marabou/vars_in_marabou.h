//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2022) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_VARS_IN_MARABOU_H
#define PLAJA_VARS_IN_MARABOU_H

#include <memory>
#include <unordered_map>
#include "model/using_parser.h"
#include "assertions.h"
#include "model/model_information.h"
#include "core/forward_states.h"
#include "marabou/forward_marabou_in_plaja.h"
#include "marabou/using_marabou.h"

class StateIndexesInMarabou final {

private:
    const ModelInformation* modelInfo;
    MARABOU_IN_PLAJA::Context* context;

    /* Mapping information. */
    std::unordered_map<VariableIndex_type, MarabouVarIndex_type> stateIndexToMarabou;
    std::unordered_map<MarabouVarIndex_type, VariableIndex_type> marabouToStateIndex;

    /* To reduce code duplication. */
    void extract_solution(const MARABOU_IN_PLAJA::Solution& solution, StateValues& solution_state, VariableIndex_type state_index, MarabouVarIndex_type marabou_var) const;

public:
    StateIndexesInMarabou(const ModelInformation& model_info, MARABOU_IN_PLAJA::Context& c);
    FCT_IF_DEBUG(explicit StateIndexesInMarabou(MARABOU_IN_PLAJA::Context&c);)
    ~StateIndexesInMarabou();

    StateIndexesInMarabou(const StateIndexesInMarabou& other) = default;
    StateIndexesInMarabou(StateIndexesInMarabou&& other) = delete;
    DELETE_ASSIGNMENT(StateIndexesInMarabou)

    [[nodiscard]] inline MARABOU_IN_PLAJA::Context& get_context() const { return *context; }

    /* retrieve information */

    [[nodiscard]] inline bool exists(VariableIndex_type state_index) const { return stateIndexToMarabou.count(state_index); }

    [[nodiscard]] inline MarabouVarIndex_type to_marabou(VariableIndex_type state_index) const {
        PLAJA_ASSERT(exists(state_index))
        return stateIndexToMarabou.at(state_index);
    }

    [[nodiscard]] inline bool exists_reverse(MarabouVarIndex_type marabou_index) const { return marabouToStateIndex.count(marabou_index); }

    [[nodiscard]] inline VariableIndex_type to_state_index(MarabouVarIndex_type marabou_index) const {
        PLAJA_ASSERT(exists_reverse(marabou_index))
        return marabouToStateIndex.at(marabou_index);
    }

    /* add information */

    MarabouVarIndex_type add(VariableIndex_type state_index, bool mark_integer, bool is_input);

    void set(VariableIndex_type state_index, MarabouVarIndex_type marabou_var);


    /* */

    void extract_solution(const MARABOU_IN_PLAJA::Solution& solution, StateValues& solution_state, VariableIndex_type state_index) const;
    void extract_solution(const MARABOU_IN_PLAJA::Solution& solution, StateValues& solution_state, bool include_locs) const;
    [[nodiscard]] std::unique_ptr<MarabouConstraint> encode_state(const StateValues& state) const;

};

#endif //PLAJA_VARS_IN_MARABOU_H
