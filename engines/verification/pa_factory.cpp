//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2021) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "engines/verification/pa_factory.h"
#include "include/ct_config_const.h"
#include "core/option_parser/option_parser_aux.h"
#include "core/option_parser/plaja_options.h"
#include "model/property_information.h"
#include "engines/verification/cegar/pa_cegar.h"
#include "engines/verification/cegar/restrictions_checker_cegar.h"
#include "core/configuration.h"
#include "engines/verification/pa_modules.h"
#include "engines/verification/pa_options.h"
#include "engines/verification/search_engine_config_pa.h"

namespace PLAJA_OPTION {

    namespace SMT_SOLVER_MARABOU { extern void add_options(PLAJA::OptionParser& option_parser); extern void print_options(); }
    namespace SMT_SOLVER_Z3 { extern void add_options(PLAJA::OptionParser& option_parser); extern void print_options(); }

    namespace OP_APPLICABILITY {
        extern void add_options(PLAJA::OptionParser& option_parser);
        extern void print_options();
    }

    namespace ABSTRACT_HEURISTIC {
        extern void add_options(PLAJA::OptionParser& option_parser);
        extern void print_options();
    }

    namespace NN_CHECKER_PA {
        extern void add_options(PLAJA::OptionParser& option_parser);
        extern void print_options();
    }

    namespace FNN_CHECKER_PA {
        extern void add_options(PLAJA::OptionParser& option_parser);
        extern void print_options();
    }

    namespace SPLIT_REFINEMENT {
        extern void add_options(PLAJA::OptionParser& option_parser);
        extern void print_options();
    }

}

/**********************************************************************************************************************/

PACegarFactory::PACegarFactory():
    SearchEngineFactory(SearchEngineFactory::PaCegarType) {}

PACegarFactory::~PACegarFactory() = default;

void PACegarFactory::supports_model(const Model& model) const { RestrictionsCheckerCegar::check_restrictions(&model, false); }

void PACegarFactory::add_options(PLAJA::OptionParser& option_parser) const {
    OPTION_PARSER::add_value_option(option_parser, PLAJA_OPTION::savePath);
    //
    SearchEngineFactory::add_options(option_parser);
#ifdef USE_Z3
    PLAJA_OPTION::SMT_SOLVER_Z3::add_options(option_parser);
#endif
#ifdef USE_MARABOU
    PLAJA_OPTION::SMT_SOLVER_MARABOU::add_options(option_parser);
#endif
    // PA general
    OPTION_PARSER::add_flag(option_parser, PLAJA_OPTION::explicit_initial_state_enum);
    PLAJA_OPTION::add_initial_state_enum(option_parser);
    OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::inc_op_app_test, PLAJA_OPTION_DEFAULT::inc_op_app_test);
    OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::query_per_branch, PLAJA_OPTION_DEFAULT::query_per_branch);
    OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::pa_app_cache, PLAJA_OPTION_DEFAULT::pa_app_cache);
    if constexpr (PLAJA_GLOBAL::enableTerminalStateSupport) { OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::lazyNonTerminalPush, PLAJA_OPTION_DEFAULT::lazyNonTerminalPush); }
    if constexpr (PLAJA_GLOBAL::enableApplicabilityFiltering) { OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::lazyPolicyInterfacePush, PLAJA_OPTION_DEFAULT::lazyPolicyInterfacePush); }
    if constexpr (PLAJA_GLOBAL::enableApplicabilityFiltering) { PLAJA_OPTION::OP_APPLICABILITY::add_options(option_parser); }
    if constexpr (PLAJA_GLOBAL::enableHeuristicSearchPA) { PLAJA_OPTION::ABSTRACT_HEURISTIC::add_options(option_parser); }
    // NN-SAT
    PLAJA_OPTION::NN_CHECKER_PA::add_options(option_parser);
    PLAJA_OPTION::FNN_CHECKER_PA::add_options(option_parser);
    //
    OPTION_PARSER::add_int_option(option_parser, PLAJA_OPTION::max_num_preds, PLAJA_OPTION_DEFAULT::max_num_preds);
    OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::guards_as_preds, PLAJA_OPTION_DEFAULT::guards_as_preds);
    if constexpr (PLAJA_GLOBAL::enableTerminalStateSupport) { OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::terminal_as_preds, PLAJA_OPTION_DEFAULT::terminal_as_preds); }
    OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::pa_state_aware, PLAJA_OPTION_DEFAULT::pa_state_aware);
    OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::check_policy_spuriousness, PLAJA_OPTION_DEFAULT::check_policy_spuriousness);
    OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::compute_wp, PLAJA_OPTION_DEFAULT::compute_wp);
    OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::state_invariants, PLAJA_OPTION_DEFAULT::state_invariants);
    OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::interpolation_refinement, PLAJA_OPTION_DEFAULT::interpolation_refinement);
    OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::fnn_refinement, PLAJA_OPTION_DEFAULT::fnn_refinement);
    OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::contextual_wp, PLAJA_OPTION_DEFAULT::contextual_wp);
    PLAJA_OPTION::SPLIT_REFINEMENT::add_options(option_parser);
    OPTION_PARSER::add_flag(option_parser, PLAJA_OPTION::add_guards);
    OPTION_PARSER::add_flag(option_parser, PLAJA_OPTION::add_predicates);
    OPTION_PARSER::add_bool_option(option_parser, PLAJA_OPTION::exclude_entailments, PLAJA_OPTION_DEFAULT::exclude_entailments);
    OPTION_PARSER::add_flag(option_parser, PLAJA_OPTION::re_sub);
    OPTION_PARSER::add_value_option(option_parser, PLAJA_OPTION::predicates_file);
    OPTION_PARSER::add_flag(option_parser, PLAJA_OPTION::save_intermediate_predicates);
    OPTION_PARSER::add_flag(option_parser, PLAJA_OPTION::local_backup);
    PA_MODULES::expand(option_parser);
}

void PACegarFactory::print_options() const {
    PA_MODULES::print_options();
    // Predicate Abstraction
    OPTION_PARSER::print_options_headline("Predicate Abstraction");
    OPTION_PARSER::print_flag(PLAJA_OPTION::explicit_initial_state_enum, "Use explicit state enumeration to compute abstract initial states (if compactly represented).");
    PLAJA_OPTION::print_initial_state_enum();
    OPTION_PARSER::print_bool_option(PLAJA_OPTION::inc_op_app_test, PLAJA_OPTION_DEFAULT::inc_op_app_test, "Apply operator applicability tests incrementally, i.e, per-operator expansion.", true);
    OPTION_PARSER::print_additional_specification("For selection tests or applicability filtering, it may improve performance to check applicability for all operators per-abstract-source-state expansion at once.");
    // TODO might add information on lazyNonTerminalPush and PLAJA_OPTION::lazyPolicyInterfacePush.
    if constexpr (PLAJA_GLOBAL::enableApplicabilityFiltering) { PLAJA_OPTION::OP_APPLICABILITY::print_options(); }
    if constexpr (PLAJA_GLOBAL::enableHeuristicSearchPA) { PLAJA_OPTION::ABSTRACT_HEURISTIC::print_options(); }
    OPTION_PARSER::print_options_footline();

    // NN-SAT
    OPTION_PARSER::print_options_headline("NN-SAT (PA)");
    PLAJA_OPTION::NN_CHECKER_PA::print_options();

    // FNN-SAT
    OPTION_PARSER::print_options_headline("Solvers");
    PLAJA_OPTION::FNN_CHECKER_PA::print_options();

#ifdef USE_Z3
    PLAJA_OPTION::SMT_SOLVER_Z3::print_options();
#endif
#ifdef USE_MARABOU
    PLAJA_OPTION::SMT_SOLVER_MARABOU::print_options();
#endif
    OPTION_PARSER::print_options_footline();
    // PACegar
    OPTION_PARSER::print_options_headline("PA CEGAR");
    OPTION_PARSER::print_int_option(PLAJA_OPTION::max_num_preds, PLAJA_OPTION_DEFAULT::max_num_preds, "Maximal number of predicates.");
    OPTION_PARSER::print_bool_option(PLAJA_OPTION::guards_as_preds, PLAJA_OPTION_DEFAULT::guards_as_preds, "Add transition guards to the initial predicate set.");
    if constexpr (PLAJA_GLOBAL::enableTerminalStateSupport) { OPTION_PARSER::print_bool_option(PLAJA_OPTION::terminal_as_preds, PLAJA_OPTION_DEFAULT::terminal_as_preds, "Add terminal state condition to the initial predicate set."); }
    PLAJA_OPTION::SPLIT_REFINEMENT::print_options();
    OPTION_PARSER::print_flag(PLAJA_OPTION::add_guards, "Add (wp of) guards of spurious paths.");
    OPTION_PARSER::print_flag(PLAJA_OPTION::add_predicates, "Add (path wp of) predicates (already present).");
    OPTION_PARSER::print_bool_option(PLAJA_OPTION::exclude_entailments, PLAJA_OPTION_DEFAULT::exclude_entailments, "Do not add sub-predicates entailed on the spurious paths.");
    OPTION_PARSER::print_flag(PLAJA_OPTION::re_sub, "Resubstitute predicates during WP computation.");
    OPTION_PARSER::print_option(PLAJA_OPTION::predicates_file, OPTION_PARSER::fileStr, "Save (final) predicate set to file (as PA property)."); // "The reach expression of the input property will be included."
    OPTION_PARSER::print_flag(PLAJA_OPTION::save_intermediate_predicates, "Save (per-refinement) predicate sets as well.");
    OPTION_PARSER::print_local_backup();
    OPTION_PARSER::print_options_footline();
}

std::unique_ptr<SearchEngine> PACegarFactory::construct(const PLAJA::Configuration& config) const {
    return std::make_unique<PACegar>(PLAJA_UTILS::cast_ref<SearchEngineConfigPA>(config));
}

bool PACegarFactory::supports_property_sub(const PropertyInformation& prop_info) const { return prop_info.get_reach(); }

std::unique_ptr<PLAJA::Configuration> PACegarFactory::init_configuration(const PLAJA::OptionParser& option_parser, const PropertyInformation* property_info) const {
    auto config = std::make_unique<SearchEngineConfigPA>(option_parser);
    if (property_info) { config->set_sharable_const(PLAJA::SharableKey::PROP_INFO, property_info); }
    return config;
}

namespace SEARCH_ENGINE_FACTORY {
    std::unique_ptr<SearchEngineFactory> construct_pa_cegar_factory() { return std::make_unique<PACegarFactory>(); }
}
