//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2022) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include <cmath>
#include "engines/verification/cegar/policy_refinement/split_refinement.h"
#include "core/exception/constructor_exception.h"
#include "core/option_parser/option_parser_aux.h"
#include "model/ast/expression/binary_op_expression.h"
#include "model/ast/expression/constant_value_expression.h"
#include "model/ast/expression/expression_utils.h"
#include "model/ast/expression/variable_expression.h"
#include "model/ast/type/declaration_type.h"
#include "core/stats/stats_base.h"
#include "core/utils/floating_utils.h"
#include "core/utils/rng.h"
#include "core/configuration.h"
#include "model/model_information.h"
#include "policies/policy.h"
#include "core/state_values.h"
#include "engines/verification/pa_states/pa_state_base.h"
#include "engines/verification/cegar/spuriousness_result.h"
#include "engines/verification/cegar/variable_selection.h"

/**********************************************************************************************************************/

namespace PLAJA_OPTION_DEFAULTS {

    const std::string selection_refinement("all"); // NOLINT(cert-err58-cpp)
    const std::string split_point("bs"); // NOLINT(cert-err58-cpp)
    const std::string entailment_mode("entailment-only"); // NOLINT(cert-err58-cpp)

}

namespace PLAJA_OPTION {

    const std::string selection_refinement("selection-refinement"); // NOLINT(cert-err58-cpp)
    const std::string split_point("split-point"); // NOLINT(cert-err58-cpp)
    const std::string entailment_mode("entailment-mode"); // NOLINT(cert-err58-cpp)

    namespace SPLIT_REFINEMENT {

        const std::unordered_map<std::string, SplitRefinement::Mode> stringToSelectionRefinement { // NOLINT(cert-err58-cpp)
            { "concretization-exclusion", SplitRefinement::ConcretizationExclusion },
            { "ws-all",                   SplitRefinement::WsAll },
            { "ws-max-abs",               SplitRefinement::WsMaxAbs },
            { "ws-max-rel",               SplitRefinement::WsMaxRel },
            { "ws-min-abs",               SplitRefinement::WsMinAbs },
            { "ws-min-rel",               SplitRefinement::WsMinRel },
            { "ws-var-sel",               SplitRefinement::WsVarSel },
            { "ws-sensitive",             SplitRefinement::WsSensitiveOne },
            { "ws-search-smt-c",          SplitRefinement::WsSmtSearchC },
            { "ws-search-smt-pa",         SplitRefinement::WsSmtSearchPa },
            { "ws-search-smt",            SplitRefinement::WsSmtSearch },
            { "ws-random-one",            SplitRefinement::WsRandomOne },
            { "ws-random",                SplitRefinement::WsRandom },
            { "all",                      SplitRefinement::All },
            { "ws-interval",              SplitRefinement::WsInterval},
            { "interval-exclusion",       SplitRefinement::IntervalExclusion},
        };

        const std::unordered_map<std::string, SplitRefinement::SplitPoint> stringToSplitPosition { // NOLINT(cert-err58-cpp)
            { "near-concretization",   SplitRefinement::NearConcretization },
            { "near-witness",          SplitRefinement::NearWitness },
            { "middle",                SplitRefinement::Middle },
            { "random",                SplitRefinement::Random },
            { "ws-search",             SplitRefinement::WsSearch },
            { "var-sel-eps",           SplitRefinement::VarSelEps },
            { "global-split-ws",       SplitRefinement::GlobalSplitWs },
            { "global-split-pa-state", SplitRefinement::GlobalSplitPaState },
            { "bs",                    SplitRefinement::BinarySplit },
        };

        const std::unordered_map<std::string, SplitRefinement::EntailmentMode> stringToEntailmentMode { // NOLINT(cert-err58-cpp)
            { "none",            SplitRefinement::EntailmentMode::None },
            { "use-entailment",  SplitRefinement::EntailmentMode::UseEntailment },
            { "entailment-only", SplitRefinement::EntailmentMode::EntailmentOnly },
        };

        void add_options(PLAJA::OptionParser& option_parser) {
            OPTION_PARSER::add_option(option_parser, PLAJA_OPTION::selection_refinement, PLAJA_OPTION_DEFAULTS::selection_refinement);
            OPTION_PARSER::add_option(option_parser, PLAJA_OPTION::split_point, PLAJA_OPTION_DEFAULTS::split_point);
            OPTION_PARSER::add_option(option_parser, PLAJA_OPTION::entailment_mode, PLAJA_OPTION_DEFAULTS::entailment_mode);
            PLAJA_OPTION::VARIABLE_SELECTION::add_options(option_parser);
        }

        void print_options() {
            PLAJA_OPTION::VARIABLE_SELECTION::print_options();
        }

    }

}

/**********************************************************************************************************************/

namespace SPLIT_REFINEMENT {

    struct SplitVarsSelection {

        template<bool relative>
        inline static double diff(VariableIndex_type state_index, const StateBase& witness, const StateBase& concretization, const ModelInformation& model_info) {
            const double diff = std::abs(concretization[state_index] - witness[state_index]);
            PLAJA_ASSERT(PLAJA_FLOATS::lt(model_info.get_lower_bound(state_index), model_info.get_upper_bound(state_index), PLAJA::floatingPrecision))
            if constexpr (relative) { return diff / (model_info.get_upper_bound(state_index) - model_info.get_lower_bound(state_index)); }
            else { return diff; }
        }

        template<bool max, bool relative>
        inline static void witness_split_priority(SpuriousnessResult& result, const SplitRefinement& parent, ActionLabel_type action, const StateBase& witness, const StateBase& concretization) {
            auto candidates = parent.witness_split_candidates(witness, concretization);
            PLAJA_ASSERT(not candidates.empty())

            const auto& model_info = parent.policyInterface->get_model_info();
            auto it = candidates.cbegin();
            const auto end = candidates.cend();
            //
            auto* candidate = *it;
            auto priority = diff<relative>(candidate->get_variable_index(), witness, concretization, model_info);
            //
            for (++it; it != end; ++it) {
                auto priority_n = diff<relative>((*it)->get_variable_index(), witness, concretization, model_info);
                if constexpr (max) {
                    if (priority_n > priority) {
                        candidate = *it;
                        priority = priority_n;
                    }
                } else {
                    if (priority_n < priority) {
                        candidate = *it;
                        priority = priority_n;
                    }
                }
            }

            return parent.add_refinement_preds(result, { candidate }, action, witness, concretization);
        }

    };

    template<bool witness_lt>
    struct SplitBinarySearch {

    private:
        const Policy* policy;
        const LValueExpression* var;
        const VariableIndex_type stateIndex; // NOLINT(*-avoid-const-or-ref-data-members)
        const bool isFloating; // NOLINT(*-avoid-const-or-ref-data-members)
        const ActionLabel_type action; // NOLINT(*-avoid-const-or-ref-data-members)
        StateValues tmpState;
        const PLAJA::floating concreteValue; // NOLINT(*-avoid-const-or-ref-data-members)
        const PLAJA::floating splitInterval; // NOLINT(*-avoid-const-or-ref-data-members)

        static const unsigned relativeSplitPrecision = 100;

        /*
         * Invariant: witness[stateIndex] = witness_lt ? lb : ub and policy(witness) = action.
         */
        std::unique_ptr<Expression> bs_search_split(PLAJA::floating lb, PLAJA::floating ub) { // NOLINT(*-no-recursion)
            PLAJA_ASSERT(isFloating or (PLAJA_FLOATS::is_integer(lb) and PLAJA_FLOATS::is_integer(ub)))
            PLAJA_ASSERT(PLAJA_FLOATS::equal(witness_lt ? lb : ub, tmpState[stateIndex]))
            PLAJA_ASSERT(policy->is_chosen(tmpState, action))

            if (PLAJA_FLOATS::equal(lb, ub, splitInterval)) { return tmpState.get_value(*var); }

            auto candidate = (ub + lb) / 2;
            if (not isFloating) { candidate = witness_lt ? std::floor(candidate) : std::ceil(candidate); }
            PLAJA_ASSERT(isFloating or PLAJA_FLOATS::is_integer(candidate))
            tmpState.assign<false>(stateIndex, candidate);
            const bool is_selected = policy->is_chosen(tmpState, action);

            if (is_selected) {

                if (witness_lt) { return bs_search_split(candidate, ub); }
                else { return bs_search_split(lb, candidate); }

            } else {

                if (witness_lt) {

                    tmpState.assign<false>(stateIndex, lb);
                    return bs_search_split(lb, candidate);

                } else {

                    tmpState.assign<false>(stateIndex, ub);
                    return bs_search_split(candidate, ub);

                }

            }

            PLAJA_ABORT

        }

    public:
        SplitBinarySearch(const Policy& policy, const LValueExpression& var, ActionLabel_type action, const StateBase& witness, PLAJA::floating concrete_value): // NOLINT(*-easily-swappable-parameters)
            policy(&policy)
            , var(&var)
            , stateIndex(var.get_variable_index())
            , isFloating(var.is_floating())
            , action(action)
            , tmpState(witness.to_state_values())
            , concreteValue(concrete_value)
            , splitInterval(isFloating ? std::abs(witness[stateIndex] - concrete_value) / relativeSplitPrecision : 1) {
            PLAJA_ASSERT(PLAJA_FLOATS::gte(splitInterval, PREDICATE::predicateSplitPrecision))
            PLAJA_ASSERT(witness_lt ? PLAJA_FLOATS::lt(witness[stateIndex], concrete_value, PLAJA::floatingPrecision) : PLAJA_FLOATS::gt(witness[stateIndex], concrete_value, PLAJA::floatingPrecision))
        }

        std::unique_ptr<Expression> search_split() { return witness_lt ? bs_search_split(tmpState[stateIndex], concreteValue) : bs_search_split(concreteValue, tmpState[stateIndex]); }

    };
}

/**********************************************************************************************************************/

SplitRefinement::SplitRefinement(const PLAJA::Configuration& config, const Jani2Interface& policy_interface):
    policyInterface(&policy_interface)
    , policy(&policyInterface->load_policy(config))
    , mode(config.get_option(PLAJA_OPTION::SPLIT_REFINEMENT::stringToSelectionRefinement, PLAJA_OPTION::selection_refinement))
    , splitPoint(config.get_option(PLAJA_OPTION::SPLIT_REFINEMENT::stringToSplitPosition, PLAJA_OPTION::split_point))
    , entailmentMode(config.get_option(PLAJA_OPTION::SPLIT_REFINEMENT::stringToEntailmentMode, PLAJA_OPTION::entailment_mode))
    , varSelection()
    , rng(has_random_mode() or has_random_split_point() ? PLAJA_GLOBAL::rng.get() : nullptr)
    , stats(config.get_sharable_ptr<PLAJA::StatsBase>(PLAJA::SharableKey::STATS))
    , accumulatedDistanceWsStates(0)
    , wsStatsCounter(0) {

    if (std::unordered_set<SplitRefinement::Mode> { Mode::WsVarSel, Mode::WsSensitiveOne, Mode::WsSmtSearchC, Mode::WsSmtSearchPa, Mode::WsSmtSearch }.count(mode)) { varSelection = std::make_unique<VariableSelection>(config); }

    if (std::unordered_set<SplitRefinement::Mode> { Mode::WsSmtSearchC, Mode::WsSmtSearchPa, Mode::WsSmtSearch }.count(mode)) {
        PLAJA_LOG_IF(splitPoint != SplitPoint::VarSelEps, PLAJA_UTILS::string_f("Warning: Split point is fixed for ws-search-smt mode(s)."))
        splitPoint = SplitPoint::VarSelEps;
    }

    if (splitPoint == SplitRefinement::VarSelEps and not std::unordered_set<SplitRefinement::Mode> { Mode::WsVarSel, Mode::WsSmtSearchC, Mode::WsSmtSearchPa, Mode::WsSmtSearch }.count(mode)) { throw ConstructorException(__PRETTY_FUNCTION__, "var-sel-eps split only for var-sel or ws-search-smt modes."); }

    if (std::unordered_set<SplitRefinement::Mode> { Mode::WsSmtSearchC, Mode::WsSmtSearchPa, Mode::WsSmtSearch }.count(mode)) {
        if (entailmentMode == UseEntailment) { throw ConstructorException(__PRETTY_FUNCTION__, "When using ws-search-smt use-entailment mode is not supported."); }
    }

    if (stats) {
        stats->add_unsigned_stats(PLAJA::StatsUnsigned::EntailedSplits, "EntailedSplits", 0);
    }

    if (needs_witness() and stats) {
        stats->add_unsigned_stats(PLAJA::StatsUnsigned::WsFallBack, "WsFallBack", 0);
        stats->add_unsigned_stats(PLAJA::StatsUnsigned::WsCandidates, "WsCandidates", 0);
        stats->add_unsigned_stats(PLAJA::StatsUnsigned::WsVars, "WsVars", 0);
        stats->add_double_stats(PLAJA::StatsDouble::AvDistanceWsState, "AvSDistanceWsState", 0);
        stats->add_double_stats(PLAJA::StatsDouble::AvDistanceWsStateCandidates, "AvSDistanceWsStateCandidates", 0);
    }

}

SplitRefinement::~SplitRefinement() = default;

bool SplitRefinement::needs_witness() const {
    return mode != SplitRefinement::ConcretizationExclusion and mode != SplitRefinement::All;
}

bool SplitRefinement::needs_concretization() const {
    return mode != SplitRefinement::All or (splitPoint != SplitRefinement::BinarySplit and splitPoint != SplitRefinement::GlobalSplitPaState);
}

/**********************************************************************************************************************/

void SplitRefinement::update_ws_stats(const StateBase& witness, const StateBase& concretization) const { // NOLINT(*-easily-swappable-parameters)

    wsStatsCounter += 1;

    if (not stats) { return; }

    for (auto it = policyInterface->get_model_info().stateIndexIteratorInt(true); !it.end(); ++it) {

        const auto state_index = it.state_index();
        const auto concretization_value = concretization.get_int(state_index);
        const auto witness_value = witness.get_int(state_index);

        if (concretization_value != witness_value) {

            stats->inc_attr_unsigned(PLAJA::StatsUnsigned::WsCandidates);

            accumulatedDistanceWsStates += std::abs(concretization_value - witness_value) / it.range(); // NOLINT(*-integer-division)

        }

    }

    for (auto it = policyInterface->get_model_info().stateIndexIteratorFloat(); !it.end(); ++it) {

        const auto state_index = it.state_index();
        const auto concretization_value = concretization.get_float(state_index);
        const auto witness_value = witness.get_float(state_index);

        if (PLAJA_FLOATS::non_equal(concretization_value, witness_value, PLAJA::floatingPrecision)) {

            stats->inc_attr_unsigned(PLAJA::StatsUnsigned::WsCandidates);

            accumulatedDistanceWsStates += std::abs(concretization_value - witness_value) / (it.upper_bound_float() - it.lower_bound_float());

        }

    }

    stats->set_attr_double(PLAJA::StatsDouble::AvDistanceWsState, accumulatedDistanceWsStates / PLAJA_UTILS::cast_numeric<double>(concretization.size() * wsStatsCounter));
    stats->set_attr_double(PLAJA::StatsDouble::AvDistanceWsStateCandidates, accumulatedDistanceWsStates / PLAJA_UTILS::cast_numeric<double>(stats->get_attr_unsigned(PLAJA::StatsUnsigned::WsCandidates)));

}

/**********************************************************************************************************************/

std::list<const LValueExpression*> SplitRefinement::witness_split_candidates(const StateBase& witness, const StateBase& concretization) const {
    std::list<const LValueExpression*> candidates;

    PLAJA_ASSERT(concretization != witness and concretization.size() == witness.size())

    for (auto it = policyInterface->init_input_feature_iterator(true); !it.end(); ++it) {

        const auto* var = it.get_input_feature_expression();
        PLAJA_ASSERT(PLAJA_UTILS::is_dynamic_ptr_type<VariableExpression>(var)) // sanity
        PLAJA_ASSERT(var->get_variable_index() == it.get_input_feature_index()) // sanity
        const auto state_index = it.get_input_feature_index();

        if (concretization.non_equal(witness, state_index)) { candidates.push_back(var); }
    }

    PLAJA_ASSERT(not candidates.empty())

    return candidates;
}

void SplitRefinement::add_refinement_preds(SpuriousnessResult& result, const std::list<const LValueExpression*>& split_vars, ActionLabel_type action, const StateBase& witness, const StateBase& concretization) const {
    const auto entailed_vars = entailmentMode != EntailmentMode::None ? result.compute_entailments_set(concretization, false) : std::unordered_set<VariableID_type> {};

    // first add entailed splits:
    if (not entailed_vars.empty()) {
        for (const auto* var: split_vars) {
            if (entailed_vars.count(var->get_variable_index())) {
                add_entailed_refinement_preds(result, *var, concretization, witness);
            }
        }
    }

    // non-entailed splits:
    if (entailmentMode == EntailmentMode::EntailmentOnly and result.has_new_predicates()) { return; }

    if (std::unordered_set<SplitPoint> { BinarySplit, GlobalSplitPaState, GlobalSplitWs }.count(splitPoint)) {

        const auto& predicates = result.get_predicates();
        std::unique_ptr<std::pair<StateValues, StateValues>> state_bounds(nullptr);

        if (splitPoint == GlobalSplitPaState) {
            const auto& pa_state = result.get_pa_state(result.get_spurious_prefix_length());
            state_bounds = std::make_unique<std::pair<StateValues, StateValues>>(pa_state.compute_bounds(policyInterface->get_model_info()));
            predicates.set_interval_for_propose_split(&state_bounds->first, &state_bounds->second);
        }

        for (const auto* var: split_vars) {
            if (not entailed_vars.count(var->get_variable_index())) {

                if (splitPoint == GlobalSplitWs) {
                    if (concretization.lt(witness, var->get_variable_index())) { predicates.set_interval_for_propose_split(&concretization, &witness); }
                    else { predicates.set_interval_for_propose_split(&witness, &concretization); }
                }

                // TODO might want option to add split only locally, i.p., for GlobalSplitPaState, GlobalSplitWs
                auto split = predicates.propose_split(*var, result.get_used_predicates(result.get_spurious_prefix_length()), result.get_pa_state_if_local(result.get_spurious_prefix_length()));
                if (split) {
                    result.add_refinement_predicate(std::move(split));
                    stats->inc_attr_unsigned(PLAJA::StatsUnsigned::WsVars);
                }
            }
        }

        predicates.set_interval_for_propose_split();

    } else {

        for (const auto* var: split_vars) {
            if (not entailed_vars.count(var->get_variable_index())) {
                result.add_refinement_predicate_wp(create_split(*var, action, witness, concretization));
                stats->inc_attr_unsigned(PLAJA::StatsUnsigned::WsVars);
            }
        }
    }
}

std::unique_ptr<Expression> SplitRefinement::create_split(const LValueExpression& var, ActionLabel_type action, const StateBase& witness, const StateBase& concretization) const {

    const VariableIndex_type state_index = var.get_variable_index();
    PLAJA_ASSERT(witness.non_equal(concretization, state_index))

    const auto value_witness = witness.get_value(var);
    auto value_concrete = concretization.get_value(var);
    const auto value_witness_float = value_witness->evaluate_floating_const();
    const auto value_concrete_float = value_concrete->evaluate_floating_const();
    PLAJA_ASSERT(PLAJA_FLOATS::non_equal(value_witness_float, value_concrete_float, PREDICATE::predicateSplitPrecision))

    // independent of split position, the added constraint expresses "within witness split"

    std::unique_ptr<Expression> split_point(nullptr);

    if (concretization.lt(witness, state_index)) {

        switch (splitPoint) {

            case SplitPoint::NearConcretization: {
                return BinaryOpExpression::construct_bound(var.deepCopy_Exp(), concretization.get_value(var), BinaryOpExpression::GT);
            }

            case SplitPoint::NearWitness: {
                return BinaryOpExpression::construct_bound(var.deepCopy_Exp(), witness.get_value(var), BinaryOpExpression::GE);
            }

            case SplitPoint::Middle: {
                const auto middle_point = (value_concrete_float + value_witness_float) / 2;
                split_point = var.is_floating() ? PLAJA_EXPRESSION::make_real(middle_point) : PLAJA_EXPRESSION::make_int(static_cast<PLAJA::integer>(std::ceil(middle_point)));
                break;
            }

            case SplitPoint::Random: {
                if (var.is_floating()) {
                    split_point = PLAJA_EXPRESSION::make_real(rng->sample_float_inverse(concretization.get_float(state_index), witness.get_float(state_index)));
                } else {
                    split_point = PLAJA_EXPRESSION::make_int(rng->sample_signed(concretization.get_int(state_index) + 1, witness.get_int(state_index)));
                }
                break;
            }

            case SplitPoint::WsSearch: {
                auto ws_search = SPLIT_REFINEMENT::SplitBinarySearch<false>(*policy, var, action, witness, value_concrete_float);
                split_point = ws_search.search_split();
                break;
            }

            case SplitPoint::VarSelEps: {
                split_point = varSelection->get_last_lower_perturbation_bound(state_index);
                PLAJA_ASSERT(value_witness_float >= split_point->evaluate_floating_const())
                break;
            }

            default: PLAJA_ABORT

        }

        if (PLAJA_FLOATS::equal(split_point->evaluate_floating_const(), value_concrete_float, PREDICATE::predicateSplitPrecision)) { // fall-back to near-concretization
            return BinaryOpExpression::construct_bound(var.deepCopy_Exp(), std::move(value_concrete), BinaryOpExpression::GT);
        }
        return BinaryOpExpression::construct_bound(var.deepCopy_Exp(), std::move(split_point), BinaryOpExpression::GE);

    } else {
        PLAJA_ASSERT(witness.lt(concretization, state_index))

        switch (splitPoint) {

            case SplitPoint::NearConcretization: {
                return BinaryOpExpression::construct_bound(var.deepCopy_Exp(), concretization.get_value(var), BinaryOpExpression::LT);
            }

            case SplitPoint::NearWitness: {
                return BinaryOpExpression::construct_bound(var.deepCopy_Exp(), witness.get_value(var), BinaryOpExpression::LE);
            }

            case SplitPoint::Middle: {
                const auto middle_point = (value_concrete_float + value_witness_float) / 2;
                split_point = var.is_floating() ? PLAJA_EXPRESSION::make_real(middle_point) : PLAJA_EXPRESSION::make_int(static_cast<PLAJA::integer>(std::ceil(middle_point)));
                break;
            }

            case SplitPoint::Random: {
                if (var.is_floating()) {
                    split_point = PLAJA_EXPRESSION::make_real(rng->sample_float(witness.get_float(state_index), concretization.get_float(state_index)));
                } else {
                    split_point = PLAJA_EXPRESSION::make_int(rng->sample_signed(witness.get_int(state_index), concretization.get_int(state_index) - 1));
                }
                break;
            }

            case SplitPoint::WsSearch: {
                auto ws_search = SPLIT_REFINEMENT::SplitBinarySearch<true>(*policy, var, action, witness, value_concrete_float);
                split_point = ws_search.search_split();
                break;
            }

            case SplitPoint::VarSelEps: {
                split_point = varSelection->get_last_upper_perturbation_bound(state_index);
                PLAJA_ASSERT(value_witness_float <= split_point->evaluate_floating_const())
                break;
            }

            default: PLAJA_ABORT

        }

        if (PLAJA_FLOATS::equal(split_point->evaluate_floating_const(), value_concrete_float, PREDICATE::predicateSplitPrecision)) { // fall-back to near-concretization
            return BinaryOpExpression::construct_bound(var.deepCopy_Exp(), std::move(value_concrete), BinaryOpExpression::LT);
        } // else:
        return BinaryOpExpression::construct_bound(var.deepCopy_Exp(), std::move(split_point), BinaryOpExpression::LE);
    }

}

/**********************************************************************************************************************/

void SplitRefinement::add_entailed_refinement_preds(SpuriousnessResult& result, const LValueExpression& var, const StateBase& concretization) const {
    if (stats) { stats->inc_attr_unsigned(PLAJA::StatsUnsigned::EntailedSplits); }
    // var <= val
    std::unique_ptr<BinaryOpExpression> split(new BinaryOpExpression(BinaryOpExpression::LE));
    split->set_left(var.deepCopy_Exp());
    split->set_right(concretization.get_value(var));
    split->determine_type();
    result.add_refinement_predicate_wp(split->deepCopy_Exp());
    // var >= val
    split->set_op(BinaryOpExpression::GE);
    result.add_refinement_predicate_wp(std::move(split));
}

void SplitRefinement::add_entailed_refinement_preds(SpuriousnessResult& result, const LValueExpression& var, const StateBase& concretization, const StateBase& witness) const {
    if (stats) { stats->inc_attr_unsigned(PLAJA::StatsUnsigned::EntailedSplits); }
    const auto state_index = var.get_variable_index();
    PLAJA_ASSERT(concretization.non_equal(witness, state_index))
    if (concretization.lt(witness, state_index)) {
        // var <= val
        std::unique_ptr<BinaryOpExpression> split(new BinaryOpExpression(BinaryOpExpression::LE));
        split->set_left(var.deepCopy_Exp());
        split->set_right(concretization.get_value(var));
        split->determine_type();
        result.add_refinement_predicate_wp(std::move(split));
    } else {
        PLAJA_ASSERT(witness.lt(concretization, state_index))
        // var >= val
        std::unique_ptr<BinaryOpExpression> split(new BinaryOpExpression(BinaryOpExpression::GE));
        split->set_left(var.deepCopy_Exp());
        split->set_right(concretization.get_value(var));
        split->determine_type();
        result.add_refinement_predicate_wp(std::move(split));
    }
}

std::pair<bool, std::unordered_set<VariableIndex_type>> SplitRefinement::add_entailed_refinement_preds(SpuriousnessResult& result, const StateBase& concretization) const {

    if (entailmentMode == EntailmentMode::None) { return { false, {} }; }

    const auto entailed_vars = result.compute_entailments_set(concretization, true);

    if (entailed_vars.empty()) { return { false, {} }; }

    for (auto it = policyInterface->init_input_feature_iterator(true); !it.end(); ++it) {
        if (entailed_vars.count(it.get_input_feature_index())) { add_entailed_refinement_preds(result, *it.get_input_feature_expression(), concretization); }
    }

    return { entailmentMode == EntailmentMode::EntailmentOnly and result.has_new_predicates(), std::move(entailed_vars) };

}

/**********************************************************************************************************************/

void SplitRefinement::witness_split_random_one(SpuriousnessResult& result, ActionLabel_type action, const StateBase& witness, const StateBase& concretization) const {
    auto candidates = witness_split_candidates(witness, concretization);
    // add exactly one candidate
    auto index = rng->index(candidates.size());
    const auto end = candidates.end();
    for (auto it = candidates.begin(); it != end; ++it) {
        if (index-- == 0) {
            add_refinement_preds(result, { *it }, action, witness, concretization);
            return;
        }
    }
    PLAJA_ABORT
}

void SplitRefinement::witness_split_random(SpuriousnessResult& result, ActionLabel_type action, const StateBase& witness, const StateBase& concretization) const {
    auto candidates = witness_split_candidates(witness, concretization);

    if (candidates.size() > 1) { // nothing to be done if there is only a single candidate
        const auto* fall_back_var = candidates.front();
        auto fall_back_var_index = rng->index(candidates.size()); // candidate to be used in case all other candidates are randomly dropped

        auto end = candidates.cend();
        for (auto it = candidates.cbegin(); it != end;) {
            if (fall_back_var_index-- == 0) { fall_back_var = *it; }
            if (rng->flag()) { it = candidates.erase(it); }
            else { ++it; }
        }

        PLAJA_ASSERT(fall_back_var)
        if (candidates.empty()) {
            add_refinement_preds(result, { fall_back_var }, action, witness, concretization);
            return;
        }
    }

    add_refinement_preds(result, candidates, action, witness, concretization);
}

void SplitRefinement::perform_non_ws_refinement(SpuriousnessResult& result, const StateBase& concretization) const {

    const auto finished_entails = add_entailed_refinement_preds(result, concretization);
    if (finished_entails.first) { return; }
    const auto& entailed_vars = finished_entails.second;

    const auto& predicates = result.get_predicates();
    std::unique_ptr<std::pair<StateValues, StateValues>> state_bounds(nullptr);

    if (splitPoint == GlobalSplitPaState) { // TODO might use/or-not-use in fall-back mode.
        const auto& pa_state = result.get_pa_state(result.get_spurious_prefix_length());
        state_bounds = std::make_unique<std::pair<StateValues, StateValues>>(pa_state.compute_bounds(policyInterface->get_model_info()));
        predicates.set_interval_for_propose_split(&state_bounds->first, &state_bounds->second);
    }

    for (auto it = policyInterface->init_input_feature_iterator(true); !it.end(); ++it) {

        const auto* var = it.get_input_feature_expression();
        PLAJA_ASSERT(PLAJA_UTILS::is_dynamic_ptr_type<VariableExpression>(var)) // sanity
        const auto state_index = it.get_input_feature_index();
        PLAJA_ASSERT(var->get_variable_index() == state_index) // sanity

        if (entailed_vars.count(state_index)) { continue; }

        if (mode == Mode::ConcretizationExclusion) {

            auto value = concretization.get_value(*var);
            /* v < state(v) */
            result.add_refinement_predicate_wp(BinaryOpExpression::construct_bound(var->deepCopy_Exp(), value->deepCopy_Exp(), BinaryOpExpression::LT));
            /* v > state(v) */
            result.add_refinement_predicate_wp(BinaryOpExpression::construct_bound(var->deepCopy_Exp(), std::move(value), BinaryOpExpression::GT));

        } else {
            PLAJA_ASSERT(mode == Mode::All)
            PLAJA_ASSERT(splitPoint == SplitPoint::BinarySplit or splitPoint == SplitPoint::GlobalSplitPaState)

            // TODO might want option to add split only locally, i.p., for GlobalSplitPaState, GlobalSplitWs
            auto split = predicates.propose_split(*var, result.get_used_predicates(result.get_spurious_prefix_length()), result.get_pa_state_if_local(result.get_spurious_prefix_length()));
            if (split) { result.add_refinement_predicate(std::move(split)); }
        }

    }

    predicates.set_interval_for_propose_split();

}

/**********************************************************************************************************************/

void SplitRefinement::add_refinement_preds(class SpuriousnessResult& result, ActionLabel_type action, const StateBase* witness, const StateBase* concretization) const {

    PLAJA_ASSERT(concretization) // We can always obtain a concretization from z3.
    PLAJA_ASSERT(not concretization or not policy->is_chosen(*concretization, action, PLAJA_NN::argMaxPrecision))
    PLAJA_ASSERT(not witness or not concretization or *witness != *concretization)
    PLAJA_ASSERT(not witness or policy->is_chosen(*witness, action, PLAJA_NN::argMaxPrecision))

    /* Do need no witness. */
    if (not needs_witness()) {
        perform_non_ws_refinement(result, *concretization);
        return;
    }

    /* Fall back. */
    if (not witness) {
        if (stats) { stats->inc_attr_unsigned(PLAJA::StatsUnsigned::WsFallBack); }
        perform_non_ws_refinement(result, *concretization);
        return;
    }

    /* Perform witness-based refinement. */

    update_ws_stats(*witness, *concretization);

    switch (mode) {
        case WsAll: {
            add_refinement_preds(result, witness_split_candidates(*witness, *concretization), action, *witness, *concretization);
            return;
        }
        case WsMaxAbs: {
            SPLIT_REFINEMENT::SplitVarsSelection::witness_split_priority<true, false>(result, *this, action, *witness, *concretization);
            return;
        }
        case WsMaxRel: {
            SPLIT_REFINEMENT::SplitVarsSelection::witness_split_priority<true, true>(result, *this, action, *witness, *concretization);
            return;
        }
        case WsMinAbs: {
            SPLIT_REFINEMENT::SplitVarsSelection::witness_split_priority<false, false>(result, *this, action, *witness, *concretization);
            return;
        }
        case WsMinRel: {
            SPLIT_REFINEMENT::SplitVarsSelection::witness_split_priority<false, true>(result, *this, action, *witness, *concretization);
            return;
        }
        case WsVarSel: {
            add_refinement_preds(result, varSelection->compute_relevant_vars(*witness, *concretization, action), action, *witness, *concretization);
            return;
        }
        case WsSensitiveOne: {
            add_refinement_preds(result, { varSelection->compute_most_sensitive_variable(*witness, *concretization) }, action, *witness, *concretization);
            return;
        }
        case WsSmtSearchC: {
            add_refinement_preds(result, varSelection->compute_decision_boundary(*witness, *concretization, action), action, *witness, *concretization);
            return;
        }
        case WsSmtSearch:
        case WsSmtSearchPa: {

            // Use entailment ?
            PLAJA_ASSERT(entailmentMode != EntailmentMode::UseEntailment)
            if (entailmentMode == EntailmentMode::EntailmentOnly) {
                auto entailed_vars = result.compute_entailments_set(*concretization, true);

                if (not entailed_vars.empty()) {
                    for (auto it = policyInterface->init_input_feature_iterator(true); !it.end(); ++it) {
                        const auto state_index = it.get_input_feature_index();
                        if (entailed_vars.count(it.get_input_feature_index()) and concretization->non_equal(*witness, state_index)) { add_entailed_refinement_preds(result, *it.get_input_feature_expression(), *concretization, *witness); }
                    }
                }

                if (result.has_new_predicates()) { return; }

            }

            const auto split_vars = varSelection->compute_decision_boundary(*witness, mode == WsSmtSearchPa ? &result.get_pa_state(result.get_spurious_prefix_length()) : nullptr, action);

            // TODO If perturbation bound is (due to) abstract state boundary we might not want to add the corresponding constraint as new predicate -> no "actual" policy decision boundary.
            //  This especially applies to wp-computation based refinement.

            for (const auto* var: split_vars) {
                const auto state_index = var->get_variable_index();
                result.add_refinement_predicate_wp(BinaryOpExpression::construct_bound(var->deepCopy_Exp(), varSelection->get_last_lower_perturbation_bound(state_index), BinaryOpExpression::GE));
                result.add_refinement_predicate_wp(BinaryOpExpression::construct_bound(var->deepCopy_Exp(), varSelection->get_last_upper_perturbation_bound(state_index), BinaryOpExpression::LE));
            }

            return;
        }
        case WsRandomOne: {
            witness_split_random_one(result, action, *witness, *concretization);
            return;
        }
        case WsRandom: {
            witness_split_random(result, action, *witness, *concretization);
            return;
        }
        default: { PLAJA_ABORT } // Non-witness based cases should be covered if if condition above.
    }

    PLAJA_ABORT

}

