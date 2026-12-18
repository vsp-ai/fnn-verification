//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2019) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "model/ast/model.h"
#include "core/exception/plaja_exception.h"
#include "include/ct_config_const.h"
#include "model/model_information.h"
#include "core/utils/utils.h"
#include "model/visitor/variables_of.h"
#include "model/visitor/ast_visitor.h"
#include "model/visitor/ast_visitor_const.h"
#include "model/ast/expression/non_standard/location_value_expression.h"
#include "model/ast/expression/array_access_expression.h"
#include "model/ast/expression/variable_expression.h"
#include "model/ast/type/declaration_type.h"
#include "model/ast/action.h"
#include "model/ast/automaton.h"
#include "model/ast/composition.h"
#include "model/ast/constant_declaration.h"
#include "model/ast/edge.h"
#include "model/ast/property.h"
#include "model/ast/variable_declaration.h"

Model::Model(ModelType model_type):
    janiVersion(1)
    , name(PLAJA_UTILS::emptyString)
    , modelType(model_type)
    , modelFeatures()
    , actions()
    , constants()
    , variables()
    , restrictInitialExpression()
    , properties()
    , system()
    , automata()
    , automataInstances() {
}

Model::~Model() = default;

// static:

namespace MODEL {

    const std::string modelTypeToStr[] { "lts", /*"dtmc", "ctmc",*/ "mdp", /*"ctmdp", "ma", "ta", "pta", "sta", "ha", "pha", "sha"*/ }; // NOLINT(cert-err58-cpp)
    const std::unordered_map<std::string, Model::ModelType> strToModelType { { "lts", Model::LTS }, /*{"dtmc", Model::DTMC}, {"ctmc", Model::CTMC},*/
                                                                             { "mdp", Model::MDP }, /*{"ctmdp", Model::CTMDP}, {"ma", Model::MA}, {"ta", Model::TA},  {"pta", Model::PTA}, {"sta", Model::STA}, {"ha", Model::HA}, {"pha", Model::PHA}, {"sha", Model::SHA}*/ }; // NOLINT(cert-err58-cpp)

    const std::string modelFeatureToStr[] { "arrays", /*"datatypes",*/ "derived-operators", /*"edge-priorities", "functions", "hyperbolic-functions", "named-expressions", "nondet-selections",*/ "state-exit-rewards", /*"tradeoff-properties", "trigonometric-functions"*/ }; // NOLINT(cert-err58-cpp)
    const std::unordered_map<std::string, Model::ModelFeature> strToModelFeature { { "arrays",             Model::ARRAYS }, /*{"datatypes", Model::DATATYPES},*/
                                                                                   { "derived-operators",  Model::DERIVED_OPERATORS }, /*{"edge-priorities", Model::EDGE_PRIORITIES}, {"functions", FUNCTIONS} , {"hyperbolic-functions", Model::HYPERBOLIC_FUNCTIONS}, {"named-expressions", Model::NAMED_EXPRESSIONS}, {"nondet-selections", NONDET_SELECTION},*/
                                                                                   { "state-exit-rewards", Model::STATE_EXIT_REWARDS }, /*{"tradeoff-properties", Model::TRADEOFF_PROPERTIES}, {"trigonometric-functions", Model::TRIGONOMETRIC_FUNCTIONS}*/ }; // NOLINT(cert-err58-cpp)
}

const std::string& Model::model_type_to_str(Model::ModelType type) { return MODEL::modelTypeToStr[type]; }

std::unique_ptr<Model::ModelType> Model::str_to_model_type(const std::string& type_str) {
    auto it = MODEL::strToModelType.find(type_str);
    if (it == MODEL::strToModelType.end()) { return nullptr; }
    else { return std::make_unique<ModelType>(it->second); }
}

const std::string& Model::model_feature_to_str(Model::ModelFeature feature) { return MODEL::modelFeatureToStr[feature]; }

std::unique_ptr<Model::ModelFeature> Model::str_to_model_feature(const std::string& feature_str) {
    auto it = MODEL::strToModelFeature.find(feature_str);
    if (it == MODEL::strToModelFeature.end()) { return nullptr; }
    else { return std::make_unique<ModelFeature>(it->second); }
}

// construction:

void Model::reserve(std::size_t model_features_cap, std::size_t actions_cap, std::size_t constants_cap, std::size_t variables_cap, std::size_t properties_cap) {
    modelFeatures.reserve(model_features_cap);
    actions.reserve(actions_cap);
    constants.reserve(constants_cap);
    variables.reserve(variables_cap);
    properties.reserve(properties_cap);
}

void Model::reserve_automata(std::size_t automata_cap, std::size_t automata_instances_cap) {
    automata.reserve(automata_cap);
    automataInstances.reserve(automata_instances_cap);
}

void Model::add_model_feature(ModelFeature model_feature) { modelFeatures.push_back(model_feature); }

void Model::add_action(std::unique_ptr<Action>&& action) { actions.push_back(std::move(action)); }

void Model::add_constant(std::unique_ptr<ConstantDeclaration>&& constant) { constants.push_back(std::move(constant)); }

void Model::add_variable(std::unique_ptr<VariableDeclaration>&& variable) { variables.push_back(std::move(variable)); }

void Model::add_property(std::unique_ptr<Property>&& prop) { properties.push_back(std::move(prop)); }

void Model::add_automaton(AutomatonIndex_type instance_index) {
    PLAJA_ASSERT(0 <= instance_index && instance_index < automataInstances.size())
    automata.push_back(instance_index);
}

void Model::add_automatonInstance(std::unique_ptr<Automaton>&& automaton_instance) {
    PLAJA_ASSERT(automaton_instance->get_index() == automataInstances.size())
    automataInstances.push_back(std::move(automaton_instance));
}


// setter:

void Model::set_restrict_initial_expression(std::unique_ptr<Expression>&& restrict_init_exp) { restrictInitialExpression = std::move(restrict_init_exp); }

void Model::set_system(std::unique_ptr<Composition>&& sys) { system = std::move(sys); }

/* getter */

const Automaton* Model::get_automaton(std::size_t index) const {
    const AutomatonIndex_type automaton_index = automata[index];
    PLAJA_ASSERT(automaton_index != AUTOMATON::invalid)
    PLAJA_ASSERT(0 <= automaton_index && automaton_index < automataInstances.size())
    return automataInstances[automaton_index].get();
}

#ifndef NDEBUG

const Automaton* Model::get_automaton_by_name(const std::string& automaton_name) const {
    for (const auto& automaton: automataInstances) {
        if (automaton->get_name() == automaton_name) { return automaton.get(); }
    }
    throw PlajaException("No automaton with name: " + automaton_name);
}

#endif

//

void Model::compute_model_information() { modelInformation = std::make_unique<ModelInformation>(*this); }

/* override */

void Model::accept(AstVisitor* ast_visitor) { ast_visitor->visit(this); }

void Model::accept(AstVisitorConst* ast_visitor) const { ast_visitor->visit(this); }

/* further auxiliaries */

const std::string& Model::get_action_name(ActionID_type action_id) const {
    return ACTION::silentAction == action_id ? ACTION::silentName : get_action(action_id)->get_name();
}

VariableDeclaration* Model::get_variable_by_id(VariableID_type id) {
    VariableID_type id_tmp = id;
    /* Globals. */
    if (id_tmp < variables.size()) { return variables[id_tmp].get(); }
    /* Locals. */
    id_tmp = id_tmp - variables.size();
    const std::size_t l = automataInstances.size();
    for (std::size_t i = 0; i < l; ++i) {
        if (id_tmp < automataInstances[i]->get_number_variables()) { return automataInstances[i]->get_variable(id_tmp); }
        id_tmp = id_tmp - automataInstances[i]->get_number_variables();
    }
    return nullptr;
}

std::unique_ptr<VariableDeclaration> Model::remove_variable(std::size_t index) {
    PLAJA_ASSERT(get_variable(index))
    auto it = variables.begin() + PLAJA_UTILS::cast_numeric<long>(index);
    PLAJA_ASSERT(it->get() == get_variable(index))
    std::unique_ptr<VariableDeclaration> var_removed = std::move(*it);
    variables.erase(it);
    return var_removed;
}

std::unique_ptr<VariableDeclaration> Model::remove_variable(AutomatonIndex_type automaton_index, std::size_t index) {
    auto* automaton = get_automatonInstance(automaton_index);
    return automaton->remove_variable(index);
}

std::unique_ptr<ConstantDeclaration> Model::transform_variable_to_const(VariableDeclaration& var, ConstantIdType id) {
    auto transformed_const = std::make_unique<ConstantDeclaration>(id);
    transformed_const->set_name(var.get_name());
    transformed_const->set_declaration_type(var.set_declarationType(nullptr));
    transformed_const->set_value(var.set_initialValue(nullptr));
    return transformed_const;
}

const ConstantDeclaration* Model::transform_variable_to_const(VariableDeclaration& var) {
    auto transformed_const = transform_variable_to_const(var, constants.size());
    add_constant(std::move(transformed_const));
    return constants.back().get();
}

std::size_t Model::get_number_all_variables() const {
    std::size_t rlt = variables.size();
    for (const auto& automaton: automataInstances) {
        rlt += automaton->get_number_variables();
    }
    return rlt;
}

const VariableDeclaration* Model::get_variable_by_id(VariableID_type id) const {
    VariableID_type id_tmp = id;
    // globals:
    if (id_tmp < variables.size()) { return variables[id_tmp].get(); }
    // locals:
    id_tmp = id_tmp - variables.size();
    const auto l = automataInstances.size();
    for (std::size_t i = 0; i < l; ++i) {
        if (id_tmp < automataInstances[i]->get_number_variables()) { return automataInstances[i]->get_variable(id_tmp); }
        id_tmp = id_tmp - automataInstances[i]->get_number_variables();
    }
    return nullptr;
}

VariableIndex_type Model::get_variable_index_by_id(VariableID_type id) const { return get_variable_by_id(id)->get_index(); }

#ifndef NDEBUG

const VariableDeclaration& Model::get_variable_by_name(const std::string& var_name) const {
    for (auto it = variableIterator(); !it.end(); ++it) {
        const auto* var = it.variable();
        if (var->get_name() == var_name) { return *var; }
    }
    throw PlajaException("No variable with name: " + var_name);
}

VariableID_type Model::get_variable_index_by_name(const std::string& var_name) const {
    return get_variable_by_name(var_name).get_index();
}

#endif

std::unordered_set<VariableIndex_type> Model::collect_guard_variables(bool include_locs) const {

    std::unordered_set<VariableIndex_type> guard_vars;

    for (const auto& automaton_instance: automataInstances) {

        for (auto it = automaton_instance->edgeIterator(); !it.end(); ++it) {
            PLAJA_ASSERT(it())

            if (include_locs) { guard_vars.insert(it->get_location_index()); }

            if (it->get_guardExpression()) {
                guard_vars.merge(VARIABLES_OF::state_indexes_of(it->get_guardExpression(), false, false));
            }

        }

    }

    return guard_vars;

}

// const VariableIndex_type iterators

VariableIndex_type Model::VariableIterator::variable_index() const { return variable()->get_index(); }


