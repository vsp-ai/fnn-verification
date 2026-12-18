//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2019) Marcel Vinzent and (2023 - 2024) Chaahat Jain.
// See README.md in the top-level directory for licensing information.
//


#include "model/property_information.h"
#include "core/exception/property_analysis_exception.h"
#include "include/ct_config_const.h"
#include "core/option_parser/plaja_options.h"
#include "model/ast/expression/non_standard/objective_expression.h"
#include "model/ast/expression/non_standard/predicate_abstraction_expression.h"
#include "model/ast/expression/non_standard/problem_instance_expression.h"
#include "model/ast/expression/bool_value_expression.h"
#include "model/ast/expression/filter_expression.h"
#include "model/ast/expression/state_predicate_expression.h"
#include "model/ast/expression/path_expression.h"
#include "model/ast/expression/expectation_expression.h"
#include "model/ast/expression/qfied_expression.h"
#include "model/ast/non_standard/reward_accumulation.h"
#include "model/ast/property.h"
#include "model/visitor/to_normalform.h"
#include "model/jani_words.h"
#include "core/configuration.h"
#include "core/search_engine_factory.h"
#include "policies/nn/jani_2_nnet.h"
#include "policies/fnn/jani_2_fnn.h"

#include "model/ast/expression/non_standard/predicates_expression.h"
#include "model/ast/expression/binary_op_expression.h"

PropertyInformation::PropertyInformation(const PLAJA::Configuration& config, PropertyType property_type, const Property* property_, const Model* model):
    propertyType(property_type)
    , property(property_)
    , model(model)
    , propertyOwn(nullptr)
    , startExp(nullptr)
    , reachExp(nullptr)
#ifdef ENABLE_TERMINAL_STATE_SUPPORT
    , terminalExp(nullptr)
#endif
    , predicates(nullptr)
    , learningObjective(nullptr) { load_interface(config); }

PropertyInformation::~PropertyInformation() = default;

void PropertyInformation::load_interface(const PLAJA::Configuration& config) {
    if (config.has_value_option(PLAJA_OPTION::fnn)) {
        interface = Jani2FNN::load_from_model(*model);
    } else if (config.has_value_option(PLAJA_OPTION::nn) or config.has_value_option(PLAJA_OPTION::expert_policy)) {
        interface = Jani2NNet::load_from_model(*model);
    }
}

bool PropertyInformation::has_nn_interface() const { auto nn_interface = dynamic_cast<Jani2NNet*>(interface.get()); return nn_interface; }

Jani2NNet* PropertyInformation::get_nn_interface() const { auto nn_interface = dynamic_cast<Jani2NNet*>(interface.get()); PLAJA_ASSERT(nn_interface); return nn_interface; }

const std::string& PropertyInformation::get_property_name() const {
    if (property) { return property->get_name(); }
    else { return PLAJA_UTILS::emptyString; }
}

/**********************************************************************************************************************/

std::unique_ptr<PropertyInformation> PropertyInformation::analyse_property(const Property& property, const Model& model) {
    const PLAJA::Configuration config(*PLAJA_GLOBAL::optionParser);
    return analyse_property(config, property, model);
}

std::unique_ptr<PropertyInformation> PropertyInformation::analyse_property(const PLAJA::Configuration& config, const Property& property, const Model& model) {
    const PropertyExpression* property_exp = property.get_propertyExpression();
    JANI_ASSERT(property_exp)

    const auto* filter_exp = PLAJA_UTILS::cast_ptr_if<FilterExpression>(property_exp);
    if (filter_exp) {

        /* Check "states". */
        const auto* states = PLAJA_UTILS::cast_ptr_if<StatePredicateExpression>(filter_exp->get_states());
        if (not states or StatePredicateExpression::INITIAL != states->get_op()) { throw PropertyAnalysisException(property.get_name(), JANI::STATES); }

        /* Check "fun" and "values". */

        // Reachability & BFS
        const auto* path_exp = PLAJA_UTILS::cast_ptr_if<PathExpression>(filter_exp->get_values());
        if (path_exp) { // currently this may only be plain reachability checked by BFS
            if ((FilterExpression::EXISTS == filter_exp->get_fun() or FilterExpression::VALUES == filter_exp->get_fun())) {
                auto prop_info = std::make_unique<PropertyInformation>(config, PropertyInformation::GOAL, &property, &model);
                prop_info->set_reach(extract_goal_exp(path_exp, property));
                return prop_info;
            } else { throw PropertyAnalysisException(property.get_name(), JANI::FUN); }
        }

        /* Probability property. */
        const auto* qfied_exp = PLAJA_UTILS::cast_ptr_if<QfiedExpression>(filter_exp->get_values());
        if (qfied_exp) {
            if (FilterExpression::MIN == filter_exp->get_fun() or FilterExpression::MAX == filter_exp->get_fun() or FilterExpression::VALUES == filter_exp->get_fun()) {
                return analyse_prob_prop(config, qfied_exp, property, model);
            } else { throw PropertyAnalysisException(property.get_name(), JANI::FUN); }
        }

        /* Expected cost. */
        const auto* exp_exp = PLAJA_UTILS::cast_ptr_if<ExpectationExpression>(filter_exp->get_values());
        if (exp_exp) {
            if (FilterExpression::AVG == filter_exp->get_fun() or FilterExpression::MIN == filter_exp->get_fun() or FilterExpression::MAX == filter_exp->get_fun()) {
                return analyse_cost_prop(config, exp_exp, property, model);
            } else { throw PropertyAnalysisException(property.get_name(), JANI::FUN); }
        }

    } else {

        const auto* pa_exp = PLAJA_UTILS::cast_ptr_if<PAExpression>(property_exp);
        if (pa_exp) {

            auto prop_info = std::make_unique<PropertyInformation>(config, PropertyInformation::PA_PROPERTY, &property, &model);
            prop_info->set_start(pa_exp->get_start());
            prop_info->set_predicates(pa_exp->get_predicates());

            if (config.is_flag_set(PLAJA_OPTION::pa_objective) and pa_exp->get_objective() and pa_exp->get_objective_goal()) {
                PLAJA_ASSERT(not PLAJA_GLOBAL::enableTerminalStateSupport or not config.get_bool_option(PLAJA_OPTION::set_pa_goal_objective_terminal))
                prop_info->set_reach(pa_exp->get_objective()->get_goal());
            } else {
                prop_info->set_reach(pa_exp->get_reach());
                prop_info->set_learning_objective(pa_exp->get_objective());

                if (pa_exp->get_objective() and PLAJA_GLOBAL::enableTerminalStateSupport and config.get_bool_option(PLAJA_OPTION::set_pa_goal_objective_terminal)) {
                    prop_info->set_terminal(pa_exp->get_objective_goal());
                }

            }

            return prop_info;
        }

        const auto* problem_instance_exp = PLAJA_UTILS::cast_ptr_if<ProblemInstanceExpression>(property_exp);
        if (problem_instance_exp) {
            auto prop_info = std::make_unique<PropertyInformation>(config, PropertyInformation::ProblemInstanceProperty, &property, &model);
            prop_info->set_start(problem_instance_exp->get_start());
            prop_info->set_reach(problem_instance_exp->get_reach());
            prop_info->set_predicates(problem_instance_exp->get_predicates());
            return prop_info;
        }

    }

    throw PropertyAnalysisException(property.get_name(), PLAJA_UTILS::emptyString);
}

const Expression* PropertyInformation::extract_goal_exp(const PathExpression* values, const Property& property) {

    /* Check that "bounds" fields are not specified, we do not handle them ... */
    if (values->get_step_bounds()) { throw PropertyAnalysisException(property.get_name(), JANI::STEP_BOUNDS); }
    if (values->get_time_bounds()) { throw PropertyAnalysisException(property.get_name(), JANI::TIME_BOUNDS); }
    if (values->get_number_reward_bounds() != 0) { throw PropertyAnalysisException(property.get_name(), JANI::REWARD_BOUNDS); }

    /* Only "F" or "U" ... */
    if (values->get_op() != PathExpression::EVENTUALLY and values->get_op() != PathExpression::UNTIL) { throw PropertyAnalysisException(property.get_name(), JANI::OP); }
    if (values->get_op() == PathExpression::UNTIL) {
        if (not PLAJA_UTILS::is_derived_ptr_type<BoolValueExpression>(values->get_left()) or not PLAJA_UTILS::cast_ptr<BoolValueExpression>(values->get_left())->evaluate_integer_const()) { throw PropertyAnalysisException(property.get_name(), JANI::LEFT); }
    }

    const auto* goal = PLAJA_UTILS::cast_ptr_if<Expression>(values->get_right());
    if (not values->get_right()->is_proposition() or not goal) { throw PropertyAnalysisException(property.get_name(), JANI::RIGHT); }

    PLAJA_ASSERT(goal)
    return goal;
}

std::unique_ptr<PropertyInformation> PropertyInformation::analyse_prob_prop(const PLAJA::Configuration& config, const QfiedExpression* values, const Property& property, const Model& model) {

    if (values->get_op() != QfiedExpression::PMIN and values->get_op() != QfiedExpression::PMAX) { throw PropertyAnalysisException(property.get_name(), JANI::OP); }

    const auto* path_exp = PLAJA_UTILS::cast_ptr_if<PathExpression>(values->get_path_formula());
    if (not path_exp) { throw PropertyAnalysisException(property.get_name(), JANI::EXP); }

    /* We only have to extract the goal ... */
    auto prop_info = std::make_unique<PropertyInformation>(config, values->get_op() == QfiedExpression::PMIN ? PropertyInformation::PROBMIN : PropertyInformation::PROBMAX, &property, &model);
    prop_info->set_reach(extract_goal_exp(path_exp, property));
    return prop_info;

}

std::unique_ptr<PropertyInformation> PropertyInformation::analyse_cost_prop(const PLAJA::Configuration& config, const ExpectationExpression* values, const Property& property, const Model& model) {

    /* Check that "instant" fields are not specified, we do not handle them ... */
    if (values->get_step_instant()) { throw PropertyAnalysisException(property.get_name(), JANI::STEP_INSTANT); }
    if (values->get_time_instant()) { throw PropertyAnalysisException(property.get_name(), JANI::TIME_INSTANT); }
    if (values->get_number_reward_instants() != 0) { throw PropertyAnalysisException(property.get_name(), JANI::REWARD_INSTANTS); }

    /* Only minimal expected cost ... */
    if (values->get_op() != ExpectationExpression::EMIN) { throw PropertyAnalysisException(property.get_name(), JANI::OP); }

    /* Check reward acc, currently only on exit (otherwise we would have to store accumulate-vector) ... */
    if (values->get_reward_accumulation()->size() != 1 or not values->get_reward_accumulation()->accumulate_exit()) { throw PropertyAnalysisException(property.get_name(), JANI::ACCUMULATE); }

    /* (value) exp must be a proposition ... */
    JANI_ASSERT(values->get_value())
    if (!values->get_value()->is_proposition()) { throw PropertyAnalysisException(property.get_name(), values->get_value()->to_string()); }

    /* ... finally, reach must be the goal expression: */
    const auto* goal = PLAJA_UTILS::cast_ptr_if<Expression>(values->get_reach());
    if (not values->get_reach()->is_proposition() or not goal) { throw PropertyAnalysisException(property.get_name(), JANI::REACH); }

    auto prop_info = std::make_unique<PropertyInformation>(config, PropertyInformation::MINCOST, &property, &model);
    prop_info->set_reach(goal);
    return prop_info;
}

