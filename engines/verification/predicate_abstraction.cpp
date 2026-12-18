//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2020) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include <memory>
#include "engines/verification/predicate_abstraction.h"
#include "core/option_parser/option_parser.h"
#include "core/option_parser/plaja_options.h"
#include "core/stats/stats_base.h"
#include "engines/verification/pa_states/abstract_path.h"
#include "engines/verification/search_space/search_space_pa_base.h"

PredicateAbstraction::PredicateAbstraction(const SearchEngineConfigPA& config):
    SearchPABase(config, false, false) {
}

PredicateAbstraction::~PredicateAbstraction() = default;

/**********************************************************************************************************************/

SearchEngine::SearchStatus PredicateAbstraction::finalize() {
    return SearchStatus::FINISHED; // when only computing reachability, not all goal paths are preserved
}

HeuristicValue_type PredicateAbstraction::get_goal_distance(const AbstractState& pa_state) {
    auto node = searchSpace->add_node_info(searchSpace->set_abstract_state(pa_state)->get_id_value());
    PLAJA_ASSERT(node.known_goal_distance())
    return node.get_goal_distance();
}

/**********************************************************************************************************************/

void PredicateAbstraction::print_statistics() const {
    std::cout << "Goal path states: " << searchSpace->number_of_goal_path_states() << std::endl;
    std::cout << "Initial states with goal path: " << (SearchStatus::FINISHED == get_status() ? static_cast<int>(searchSpace->number_of_initial_goal_path_states()) : -1) << std::endl; // Warning: this is a lower bound
    SearchPABase::print_statistics();
}

void PredicateAbstraction::stats_to_csv(std::ofstream& file) const {
    file << PLAJA_UTILS::commaString << searchSpace->number_of_goal_path_states();
    file << PLAJA_UTILS::commaString << (SearchStatus::FINISHED == get_status() ? static_cast<int>(searchSpace->number_of_initial_goal_path_states()) : -1);
    SearchPABase::stats_to_csv(file);
}

void PredicateAbstraction::stat_names_to_csv(std::ofstream& file) const {
    file << PLAJA_UTILS::commaString << "goal_path_states";
    file << PLAJA_UTILS::commaString << "initial_states_value";
    SearchPABase::stat_names_to_csv(file);
}
