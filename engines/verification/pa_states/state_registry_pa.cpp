
#include "engines/verification/pa_states/state_registry_pa.h"
#include "model/ast/expression/non_standard/predicates_expression.h"
#include "core/configuration.h"
#include "model/model_information.h"
#include "engines/verification/match_tree/predicate_traverser.h"
#include "engines/verification/pa_states/abstract_state.h"
#include "engines/verification/pa_states/predicate_state.h"

StateRegistryPa::StateRegistryPa(const PredicatesExpression& predicates, const ModelInformation& model_info_concrete):
    predicates(&predicates)
    , witnessRegistry(new StateRegistry(model_info_concrete.get_ranges_int(), model_info_concrete.get_lower_bounds_int(), model_info_concrete.get_upper_bounds_int(), model_info_concrete.get_floating_state_size())) {

    automataLocations.reserve(model_info_concrete.get_number_automata_instances());
    for (auto it = model_info_concrete.locationIndexIterator(); !it.end(); ++it) { automataLocations.push_back(it.range()); }

}

StateRegistryPa::~StateRegistryPa() = default;

/**********************************************************************************************************************/

PredicatesNumber_type StateRegistryPa::get_predicates_size() const { return predicates->get_number_predicates(); }

PredicateTraverser StateRegistryPa::init_predicate_traverser() const {
    return PredicateTraverser::init(get_predicates_size());
}

/**********************************************************************************************************************/

void StateRegistryPa::add_registry(PredicatesNumber_type num_preds) {
    PLAJA_ASSERT(num_preds <= predicates->get_number_predicates())

    PLAJA_ASSERT(num_preds == predicates->get_number_predicates()) // expected behavior

    if (not stateRegistries.count(num_preds)) {

        const std::vector<PLAJA::integer> lower_bounds(automataLocations.size() + num_preds, 0);

        std::vector<PLAJA::integer> upper_bounds;
        std::vector<Range_type> ranges;
        upper_bounds.reserve(automataLocations.size() + num_preds);
        ranges.reserve(automataLocations.size() + num_preds);
        // set locations
        for (auto num_locs: automataLocations) {
            upper_bounds.push_back(PLAJA_UTILS::cast_numeric<PLAJA::integer>(num_locs) - 1);
            ranges.push_back(num_locs);
        }
        // set preds
        for (auto i = 0; i < num_preds; ++i) {
            upper_bounds.push_back(1);
            ranges.push_back(2);
        }

        stateRegistries.emplace(num_preds, std::make_unique<StateRegistry>(ranges, lower_bounds, upper_bounds));
    }

}

//

std::unique_ptr<AbstractState> StateRegistryPa::get_pa_state(PredicatesNumber_type pred_num, StateID_type state_id) { // NOLINT(*-easily-swappable-parameters)
    auto& state_reg = get_registry(pred_num);
    return AbstractState::make_ptr(state_reg.get_state_buffer(state_id), *this, state_reg.get_int_packer(), state_id, nullptr);
}

std::unique_ptr<AbstractState> StateRegistryPa::get_pa_state(StateID_type state_id) { return get_pa_state(predicates->get_number_predicates(), state_id); }

StateID_type StateRegistryPa::add_pa_state(const PaStateValues& pa_state_values) {
    const auto num_locs = automataLocations.size();
    const auto num_preds = pa_state_values.get_size_predicates();

    auto& state_reg = get_registry(num_preds);

    auto buffer = state_reg.push_state_construct();
    auto& packer = state_reg.get_int_packer();

    /* Set location values. */
    const auto& location_state = pa_state_values.get_location_state();
    PLAJA_ASSERT(location_state.size() == num_locs)
    VariableIndex_type state_index = 0;
    for (; state_index < num_locs; ++state_index) { packer.set(buffer.g_int(), state_index, location_state.get_int(state_index)); }

    /* Set predicate values. */
    for (PredicateIndex_type pred_index = 0; pred_index < num_preds; ++pred_index) {
        packer.set(buffer.g_int(), state_index++, pa_state_values.predicate_value(pred_index));
    }

    return state_reg.insert_id_or_pop_state();
}

std::unique_ptr<AbstractState> StateRegistryPa::add_pa_state(const PredicateState& pa_state_values) {
    const auto& location_state = pa_state_values.get_location_state();

    PLAJA_ASSERT(location_state.size() == automataLocations.size())
    const auto num_locs = automataLocations.size();
    const auto num_preds = pa_state_values.get_size_predicates();

    auto& state_reg = get_registry(num_preds);

    auto buffer = state_reg.push_state_construct();
    auto& packer = state_reg.get_int_packer();

    // set location values
    VariableIndex_type state_index = 0;
    for (; state_index < num_locs; ++state_index) { packer.set(buffer.g_int(), state_index, location_state.get_int(state_index)); }

    // set predicate values
    for (PredicateIndex_type pred_index = 0; pred_index < num_preds; ++pred_index) {
        packer.set(buffer.g_int(), state_index++, pa_state_values.predicate_value(pred_index));
    }

    auto state_id = state_reg.insert_id_or_pop_state();

    return AbstractState::make_ptr(state_reg.get_state_buffer(state_id), *this, packer, state_id, &pa_state_values);
}

std::unique_ptr<AbstractState> StateRegistryPa::add_pa_state(const StateBase& concrete_state) {

    auto& state_reg = get_registry(get_predicates_size());
    auto& packer = state_reg.get_int_packer();
    auto buffer = state_reg.push_state_construct();

    auto pa_state_view = AbstractState::make_ptr(buffer, *this, packer, STATE::none, nullptr);
    const auto num_locs = automataLocations.size();

    /* Set location values. */
    VariableIndex_type state_index = 0;
    for (; state_index < num_locs; ++state_index) { packer.set(buffer.g_int(), state_index, concrete_state.get_int(state_index)); }

    /* Simply iterate all predicates. */
    for (auto it = predicates->predicatesIterator(); !it.end(); ++it) {
        packer.set(buffer.g_int(), state_index++, it->evaluate_integer(concrete_state));
    }

    /* Finalize abstract state. */
    pa_state_view->id = state_reg.insert_id_or_pop_state();
    pa_state_view->buffer = state_reg.get_state_buffer(pa_state_view->id); // Update buffer.

    return pa_state_view;
}

void StateRegistryPa::unregister_state_if_possible(StateID_type id) { stateRegistries[predicates->get_number_predicates()]->unregister_state_if_possible(id); }

void StateRegistryPa::drop_coarse_registries() {

    const auto num_preds = predicates->get_number_predicates();

    for (auto it = stateRegistries.begin(); it != stateRegistries.end();) {

        if (it->first != num_preds) { it = stateRegistries.erase(it); }

        else { ++it; }

    }

}

//

std::size_t StateRegistryPa::get_max_num_bytes_per_state() const {
    std::size_t max_num_bytes = 0;
    for (auto& preds_reg: stateRegistries) { max_num_bytes = std::max(max_num_bytes, preds_reg.second->get_num_bytes_per_state()); }
    return max_num_bytes;
}

std::size_t StateRegistryPa::size() const {
    std::size_t num_states = 0;
    for (auto& preds_reg: stateRegistries) { num_states += preds_reg.second->size(); }
    return num_states;
}