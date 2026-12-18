//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2022) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "engines/verification/match_tree/pa_match_tree.h"
#include "model/ast/expression/non_standard/predicates_expression.h"
#include "engines/verification/pa_options.h"
#include "core/configuration.h"
#include "engines/verification/optimization/predicate_relations.h"
#include "engines/verification/pa_states/predicate_state.h"
#include "engines/verification/match_tree/mt_size.h"

namespace PA_MATCH_TREE {

#ifndef NDEBUG

    template<typename Container>
    void dump_closure(const Container& closure) {

        std::stringstream ss;
        ss << "Closure:";

        for (auto pred: closure) { ss << PLAJA_UTILS::spaceString << pred; }

        PLAJA_LOG_DEBUG(ss.str())

    }

#endif

}

/**********************************************************************************************************************/

PaMtNodeInformation::PaMtNodeInformation() = default;

PaMtNodeInformation::~PaMtNodeInformation() = default;

/**********************************************************************************************************************/

PAMatchTree::Node::Node() = default;

PAMatchTree::Node::~Node() = default;

PAMatchTree::Node& PAMatchTree::Node::add_successor(bool value) {
    auto& node = value ? posNode : negNode;
    if (not node) { node = std::make_unique<Node>(); }
    return *node;
}

void PAMatchTree::Node::compute_size(PA_MATCH_TREE::MtSize& mt_size, unsigned depth) const { // NOLINT(misc-no-recursion)

    mt_size.inc_size();

    bool leaf = true;

    if (posNode) {
        posNode->compute_size(mt_size, depth + 1);
        leaf = false;
    }

    if (negNode) {
        negNode->compute_size(mt_size, depth + 1);
        leaf = false;
    }

    if (leaf) { mt_size.update_depth(depth); }

}

/**********************************************************************************************************************/

PAMatchTree::PAMatchTree(const PLAJA::Configuration& config, const PredicatesExpression& predicates):
    predicates(&predicates)
    , predicateRelations(nullptr)
    , root(new Node()) {

    if (config.get_bool_option(PLAJA_OPTION::predicate_relations)) {

        if (not config.has_sharable(PLAJA::SharableKey::PREDICATE_RELATIONS)) {
            config.set_sharable(PLAJA::SharableKey::PREDICATE_RELATIONS, std::shared_ptr<PredicateRelations>(PredicateRelations::construct(config, nullptr).release()));
        }

        predicateRelations = config.get_sharable<PredicateRelations>(PLAJA::SharableKey::PREDICATE_RELATIONS);

        PLAJA_ASSERT(predicateRelations->has_empty_ground_truth())

    }

}

PAMatchTree::~PAMatchTree() = default;

/**********************************************************************************************************************/

std::size_t PAMatchTree::get_size_predicates() const { return get_predicates().get_number_predicates(); }

void PAMatchTree::increment() { if (predicateRelations) { predicateRelations->increment(); } }

PA_MATCH_TREE::MtSize PAMatchTree::compute_size() const {
    PA_MATCH_TREE::MtSize mt_size;
    root->compute_size(mt_size, 0);
    return mt_size;
}

/**********************************************************************************************************************/

PA_MATCH_TREE::Traverser::Traverser(const PAMatchTree& match_tree):
    matchTree(&match_tree)
    , currentNode(matchTree->root.get())
    , mtPrefix(PLAJA_GLOBAL::debug or matchTree->predicateRelations ? new PredicateState(match_tree.get_size_predicates(), 0, &match_tree.get_predicates()) : nullptr)
    , currentIndex(0) {}

PA_MATCH_TREE::Traverser::~Traverser() = default;

void PA_MATCH_TREE::Traverser::next(const PaStateBase& pa_state) {
    PLAJA_ASSERT(not end())
    PLAJA_ASSERT(predicate_index() == PREDICATE::none or predicate_index() < pa_state.get_size_predicates())
    PLAJA_ASSERT(not mtPrefix or pa_state.get_size_predicates() <= mtPrefix->get_size_predicates())

    if (traversed(pa_state)) { currentNode = nullptr; }
    else {

        const auto current_index = predicate_index();
        PLAJA_ASSERT(current_index < pa_state.get_size_predicates())
        const bool truth_value = pa_state.predicate_value(current_index);
        PLAJA_ASSERT(std::all_of(get_prefix().begin(), get_prefix().end(), [current_index](PredicateIndex_type other_index) { return current_index != other_index; }))
        STMT_IF_DEBUG(closurePrefix.push_back(current_index);)

        if (PLAJA_GLOBAL::debug or matchTree->predicateRelations) {
            PLAJA_ASSERT(not mtPrefix->is_entailed(current_index))

            mtPrefix->set(predicate_index(), truth_value);

            if (not PLAJA_GLOBAL::debug or matchTree->get_predicate_relations()) {
                matchTree->get_predicate_relations()->fix_predicate_state_asc_if_non_lazy(*mtPrefix, predicate_index());
            }

        }

        currentNode = currentNode->access_successor(truth_value);

        if (not currentNode) { return; }

        if (not mtPrefix) {
            if (++currentIndex == matchTree->get_size_predicates()) { currentIndex = PREDICATE::none; }
            return;
        }

        while (++currentIndex < mtPrefix->get_size_predicates()) {
            PLAJA_ASSERT(not mtPrefix->is_set(currentIndex))
            if (not mtPrefix->is_entailed(currentIndex)) { break; }
        }
        if (currentIndex == mtPrefix->get_size_predicates()) { currentIndex = PREDICATE::none; }

    }
}

/**********************************************************************************************************************/

#ifndef NDEBUG

bool PA_MATCH_TREE::Traverser::is_final() const {
    return currentNode and predicate_index() == PREDICATE::none;
}

std::size_t PA_MATCH_TREE::Traverser::get_prefix_size() const {

    if (not matchTree->get_predicate_relations()) { return get_prefix().size(); }

    PLAJA_ASSERT(mtPrefix)

    /* additional sanity check */
    PredicatesNumber_type num_set_or_entailed_preds = 0;

    for (auto it = mtPrefix->init_pred_state_iterator(); !it.end(); ++it) { num_set_or_entailed_preds += it.is_defined(); }

    PLAJA_ASSERT(num_set_or_entailed_preds >= get_prefix().size())
    /* */

    return get_prefix().size();
}

std::size_t PA_MATCH_TREE::Traverser::get_path_size() const {
    PLAJA_ASSERT(mtPrefix)

    PredicatesNumber_type num_set_preds = 0;

    for (auto it = mtPrefix->init_pred_state_iterator(); !it.end(); ++it) { num_set_preds += it.is_set(); }

    PLAJA_ASSERT((matchTree->predicateRelations and num_set_preds <= get_prefix().size()) or num_set_preds == get_prefix().size())

    return num_set_preds;
}

std::size_t PA_MATCH_TREE::Traverser::get_size_entailed_closure_predicates() const {

    if (not matchTree->get_predicate_relations()) { return 0; }

    PLAJA_ASSERT(mtPrefix)

    const auto entailed_closure_preds = get_prefix().size() - get_path_size();

    /* additional sanity check */
    PredicatesNumber_type num_entails = 0;

    for (auto it = mtPrefix->init_pred_state_iterator(); !it.end(); ++it) { num_entails += it.is_entailed(); }

    PLAJA_ASSERT(num_entails >= entailed_closure_preds)
    /* */

    return entailed_closure_preds;

}

bool PA_MATCH_TREE::Traverser::matches_prefix(const PaStateBase& pa_state) const {
    PLAJA_ASSERT(mtPrefix)

    PLAJA_ASSERT(is_final()) // expected

    for (const PredicateIndex_type pred: get_prefix()) { // NOLINT(readability-use-anyofallof)

        PLAJA_ASSERT(mtPrefix->is_defined(pred))

        if (not pa_state.is_set(pred)) { return false; }

        if (mtPrefix->is_set(pred)) { if (mtPrefix->predicate_value(pred) != pa_state.predicate_value(pred)) { return false; } }
        else {

            return false;

        }

    }

    return true;

}

bool PA_MATCH_TREE::Traverser::equals_prefix(const PaStateBase& pa_state) const {

    PLAJA_ASSERT(pa_state.get_size_predicates() <= mtPrefix->get_size_predicates())

    if (not matches_prefix(pa_state)) { return false; }

    for (auto it = pa_state.init_pred_state_it(); !it.end(); ++it) {

        const auto pred_index = it.predicate_index();

        if (it.is_set() and not mtPrefix->is_set(pred_index)) {

            if (not mtPrefix->is_entailed(pred_index) or mtPrefix->predicate_value(pred_index) != it.predicate_value()) { return false; }

        }

    }

    return matches_prefix(pa_state);

}

void PA_MATCH_TREE::Traverser::dump_predicates_prefix() const { PA_MATCH_TREE::dump_closure(get_prefix()); }

void PA_MATCH_TREE::Traverser::dump_prefix_state() const { if (mtPrefix) { mtPrefix->dump(); } }

#endif

/**********************************************************************************************************************/

PA_MATCH_TREE::TraverserConst::TraverserConst(const PAMatchTree& match_tree):
    Traverser(match_tree) {}

PA_MATCH_TREE::TraverserConst::~TraverserConst() = default;

//

PA_MATCH_TREE::TraverserModifier::TraverserModifier(PAMatchTree& match_tree):
    Traverser(match_tree) {}

PA_MATCH_TREE::TraverserModifier::~TraverserModifier() = default;

//

PA_MATCH_TREE::TraverserConstructor::TraverserConstructor(PAMatchTree& match_tree):
    Traverser(match_tree) {

    if (not PLAJA_GLOBAL::debug and not matchTree->get_predicate_relations()) {
        PLAJA_ASSERT(not mtPrefix)
        mtPrefix = std::make_unique<PredicateState>(match_tree.get_size_predicates(), 0, &match_tree.get_predicates());
    }

}

PA_MATCH_TREE::TraverserConstructor::~TraverserConstructor() = default;

/**********************************************************************************************************************/


inline void PA_MATCH_TREE::TraverserConstructor::update() {

    PLAJA_ASSERT(currentNode)

    while (++currentIndex < mtPrefix->get_size_predicates()) {
        PLAJA_ASSERT(not mtPrefix->is_set(currentIndex))
        if (not mtPrefix->is_entailed(currentIndex)) { break; }
    }

    if (currentIndex == mtPrefix->get_size_predicates()) { currentIndex = PREDICATE::none; }

}

void PA_MATCH_TREE::TraverserConstructor::next(const PaStateBase& pa_state) {
    PLAJA_ASSERT(not end())
    PLAJA_ASSERT(predicate_index() == PREDICATE::none or predicate_index() < pa_state.get_size_predicates())
    PLAJA_ASSERT(pa_state.get_size_predicates() <= mtPrefix->get_size_predicates())

    if (traversed(pa_state)) { currentNode = nullptr; }
    else {

        const auto current_index = predicate_index();
        PLAJA_ASSERT(current_index < pa_state.get_size_predicates())
        const bool truth_value = pa_state.predicate_value(current_index);
        PLAJA_ASSERT(std::all_of(get_prefix().begin(), get_prefix().end(), [current_index](PredicateIndex_type other_index) { return current_index != other_index; }))
        STMT_IF_DEBUG(closurePrefix.push_back(current_index);)

        PLAJA_ASSERT(not mtPrefix->is_entailed(current_index))

        mtPrefix->set(predicate_index(), truth_value);

        if (matchTree->get_predicate_relations()) { matchTree->get_predicate_relations()->fix_predicate_state_asc_if_non_lazy(*mtPrefix, predicate_index()); }

        currentNode = &currentNode->add_successor(truth_value);

        update();

    }

}

/**********************************************************************************************************************/

PAMatchTree::Node& PAMatchTree::add_path(const AbstractState& abstract_state) {

    auto it = PA_MATCH_TREE::TraverserConstructor::init(*this);

    while (not it.traversed(abstract_state)) { it.next(abstract_state); }

    return it.node();

}

PAMatchTree::Node& PAMatchTree::access_node(const AbstractState& abstract_state) {

    auto it = PA_MATCH_TREE::TraverserModifier::init(*this);

    while (not it.traversed(abstract_state)) { it.next(abstract_state); }

    return it.node();

}
