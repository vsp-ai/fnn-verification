//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2020) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "engines/verification/smt/action_op_marabou_pa.h"
#include "model/ast/expression/expression.h"
#include "model/visitor/variables_of.h"
#include "core/utils/utils.h"
#include "marabou/visitor/extern/to_marabou_visitor.h"
#include "marabou/constraints_in_marabou.h"
#include "successor_generation/action_op.h"
#include "engines/verification/pa_states/abstract_state.h"
#include "engines/verification/successor_generation/action_op/action_op_pa.h"
#include "engines/verification/smt/model_marabou_pa.h"

UpdateMarabouPA::UpdateMarabouPA(const Update& parent_, const ModelMarabouPA& model_):
    UpdateMarabou(parent_, model_) {
    step_predicates(true);
}

UpdateMarabouPA::~UpdateMarabouPA() = default;

//

const ModelMarabouPA& UpdateMarabouPA::get_model_marabou_pa() const { return PLAJA_UTILS::cast_ref<ModelMarabouPA>(model); }

//

void UpdateMarabouPA::generate_steps() {
    step_updates();
    step_predicates(false);
}

void UpdateMarabouPA::increment() {
    step_predicates(false);
}

//

void UpdateMarabouPA::step_predicates(bool reset) {

    const auto updated_state_indexes = collect_updated_state_indexes(false);
    const auto& model_pa = get_model_marabou_pa();
    const auto num_preds_in_model = model_pa.get_number_predicates();

    // cache affected preds
    std::vector<bool> affected_by_update(num_preds_in_model, false);
    for (PredicateIndex_type i = 0; i < num_preds_in_model; ++i) {
        const auto& predicate = model_pa.get_predicate(i);
        if (VARIABLES_OF::contains_state_indexes(predicate, updated_state_indexes, false, true)) { affected_by_update[i] = true; }
    }

    auto& predicates_in_marabou = predicatesInMarabou;

    if (reset) { predicates_in_marabou.clear(); }

    // set updated state variables in mapping for predicates:
    auto target_predicate_state_indexes = model.get_state_indexes(0);
    const auto& target_vars = model.get_state_indexes(1);
    for (const VariableIndex_type target_index: updated_state_indexes) { target_predicate_state_indexes.set(target_index, target_vars.to_marabou(target_index)); }

    // construct target predicates
    const auto l = model_pa.get_number_predicates();
    for (PredicateIndex_type i = predicates_in_marabou.size(); i < l; ++i) {
        const auto& predicate = model_pa.get_predicate(i);
        if (affected_by_update[i]) { predicates_in_marabou.push_back(MARABOU_IN_PLAJA::to_predicate_constraint(*predicate, target_predicate_state_indexes)); }
        else { predicates_in_marabou.emplace_back(nullptr); }
    }

}

void UpdateMarabouPA::add_target_predicate_state(const AbstractState& target, MARABOU_IN_PLAJA::QueryConstructable& query) const {
    // add predicate constraints
    PLAJA_ASSERT(target.has_entailment_information())
    for (auto pred_it = target.init_pred_state_iterator(); !pred_it.end(); ++pred_it) {

        const auto* predicate_in_marabou = predicatesInMarabou[pred_it.predicate_index()].get();

        // Entailed target predicates are still added if they are encoded in Marabou.
        if (pred_it.is_entailed() and not predicate_in_marabou) { continue; }

        PLAJA_ASSERT(pred_it.is_set())
        PLAJA_ASSERT(predicate_in_marabou)

        if (pred_it.predicate_value()) { predicate_in_marabou->add_to_query(query); }
        else { predicate_in_marabou->add_negation_to_query(query); }

    }
}

/**********************************************************************************************************************/


ActionOpMarabouPA::ActionOpMarabouPA(const ActionOp& parent_, const ModelMarabouPA& model_marabou):
    ActionOpMarabou(parent_, model_marabou, false) {
    updates.reserve(_concrete().size());
    for (auto update_it = parent_.updateIterator(); !update_it.end(); ++update_it) { updates.emplace_back(new UpdateMarabouPA(update_it.update(), model_marabou)); }
}

ActionOpMarabouPA::~ActionOpMarabouPA() = default;
