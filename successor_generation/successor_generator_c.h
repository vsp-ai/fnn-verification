//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2020) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_SUCCESSOR_GENERATOR_C_H
#define PLAJA_SUCCESSOR_GENERATOR_C_H

#include <list>
#include <memory>
#include <unordered_set>
#include <vector>
#include "assertions.h"
#include "core/forward_states.h"
#include "successor_generation/forward_successor_generation.h"
#include "successor_generation/base/iterators.h"
#include "successor_generation/base/successor_generator_base.h"

struct ActionOpStructure;

namespace MARABOU_IN_PLAJA { class SuccessorGenerator; }


/** caching ActionOps at initialization/construction time */
class SuccessorGeneratorC final: public SuccessorGeneratorBase {
    friend class SuccessorGeneratorAbstract; //
    friend class SuccessorGeneratorPA; //
    friend class SuccessorGeneratorToZ3; //
    friend MARABOU_IN_PLAJA::SuccessorGenerator; //

private:
    // action op construction structures
    std::vector<std::unique_ptr<ActionOp>> nonSyncOps;
    std::vector<std::vector<std::unique_ptr<ActionOp>>> syncOps;

    // Actual operator list at exploration time.
    std::list<const ActionOp*> silentOps; // operators with silent label
    std::vector<std::list<const ActionOp*>> labeledOps; // labeled (non-silent) operators per action label

    // Per state exploration.
    const StateBase* cached_exploration_state;
    std::vector<unsigned int> enabledSynchronisations; // number of (enabled) operators per sync
    std::vector<std::vector<std::list<EdgeID_type>>> enabledEdges; // enabled edges per automaton and per non-silent action label

    // Action op construction sub-routines.
    void initialize_action_ops();

    void compute_enabled_synchronisations(); // compute number of enabled operators per sync

    // Exploration time routines.
    void reset_exploration_structures();
    void compute_enabled_sync_ops(SyncIndex_type sync_index, const std::vector<AutomatonSyncAction>& condition, ActionOpIndex_type action_op_index, std::size_t condition_index); // recursively compute enabled synchronisation ops

    // Internal auxiliaries for extraction.

    [[nodiscard]] const ActionOp& get_action_op(SyncID_type sync_id, ActionOpIndex_type action_op_index) const;

public:
    explicit SuccessorGeneratorC(const PLAJA::Configuration& config, const Model& model);
    ~SuccessorGeneratorC() override;
    DELETE_CONSTRUCTOR(SuccessorGeneratorC)

    void explore(const StateBase& state);
    [[nodiscard]] bool is_applicable(ActionLabel_type action_label) const; // with respect to explore

    /** Extraction (invalidates iterators if non-const): */

    [[nodiscard]] const ActionOp& get_action_op(ActionOpID_type action_op_id) const;

    [[nodiscard]] ActionLabel_type get_action_label(ActionOpID_type action_op_id) const;

    using SuccessorGeneratorBase::compute_successor;

    [[nodiscard]] bool is_applicable(const StateBase& state, ActionLabel_type action_label) const;
    [[nodiscard]] std::list<const ActionOp*> get_action(const StateBase& state, ActionLabel_type action_label) const;

};

/**********************************************************************************************************************/

// extern for interfacing with Marabou-related structures:


#endif //PLAJA_SUCCESSOR_GENERATOR_C_H
