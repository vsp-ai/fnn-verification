#include "engines/verification/successor_generation/applicability_cache.h"

#include "engines/verification/pa_states/abstract_state.h"
#include "include/ct_config_const.h"
#include "model/visitor/variables_of.h"
#include "smt/model/model_z3.h"

ApplicabilityCache::ApplicabilityCache(const ModelZ3& model_z3):
    modelZ3(&model_z3)
    , numPredicates(0) {
    if constexpr (PLAJA_GLOBAL::enableTerminalStateSupport) {
        if (const auto* non_terminal = modelZ3->get_non_terminal()) { terminalVars = VARIABLES_OF::vars_of(non_terminal, false); }
    }
}

ApplicabilityCache::~ApplicabilityCache() = default;

void ApplicabilityCache::update_predicates() {
    const auto num_predicates = modelZ3->get_number_predicates();
    if (num_predicates == numPredicates) { return; }
    numPredicates = num_predicates;
    while (predicateVars.size() < numPredicates) { predicateVars.push_back(VARIABLES_OF::vars_of(modelZ3->get_predicate(predicateVars.size()), false)); }
    connectedPredicates.clear();
    outcomes.clear();
}

const std::vector<PredicateIndex_type>& ApplicabilityCache::compute_connected_predicates(ActionOpID_type op_id, const std::vector<VariableID_type>& guard_vars) {
    const auto it = connectedPredicates.find(op_id);
    if (it != connectedPredicates.end()) { return it->second; }

    std::unordered_set<VariableID_type> vars(guard_vars.cbegin(), guard_vars.cend());
    vars.insert(terminalVars.cbegin(), terminalVars.cend());
    std::vector<bool> connected(numPredicates, false);
    for (bool changed = true; changed;) { // Closure over shared variables.
        changed = false;
        for (PredicateIndex_type pred_index = 0; pred_index < numPredicates; ++pred_index) {
            if (connected[pred_index]) { continue; }
            for (const auto var: predicateVars[pred_index]) {
                if (vars.count(var)) {
                    connected[pred_index] = true;
                    vars.insert(predicateVars[pred_index].cbegin(), predicateVars[pred_index].cend());
                    changed = true;
                    break;
                }
            }
        }
    }

    std::vector<PredicateIndex_type> pred_indexes;
    for (PredicateIndex_type pred_index = 0; pred_index < numPredicates; ++pred_index) { if (connected[pred_index]) { pred_indexes.push_back(pred_index); } }
    return connectedPredicates.emplace(op_id, std::move(pred_indexes)).first->second;
}

std::string ApplicabilityCache::compute_key(ActionOpID_type op_id, const std::vector<VariableID_type>& guard_vars, const AbstractState& state, bool with_entailment) {
    update_predicates();
    std::string key = std::to_string(op_id) + (with_entailment ? "e" : "f");
    for (std::size_t automaton_index = 0; automaton_index < modelZ3->get_number_automata_instances(); ++automaton_index) { key += ":" + std::to_string(state.location_value(automaton_index)); }
    key += "|";
    for (const auto pred_index: compute_connected_predicates(op_id, guard_vars)) { key += static_cast<char>('0' + state.predicate_value(pred_index)); }
    return key;
}

bool ApplicabilityCache::lookup(const std::string& key, Outcome& outcome) const {
    const auto it = outcomes.find(key);
    if (it == outcomes.end()) { return false; }
    outcome = it->second;
    return true;
}
