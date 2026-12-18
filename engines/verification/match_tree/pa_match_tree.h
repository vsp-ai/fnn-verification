//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2022) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_PA_MATCH_TREE_H
#define PLAJA_PA_MATCH_TREE_H

#include <list>
#include <memory>
#include <vector>
#include "core/utils/utils.h"
#include "assertions.h"
#include "core/forward_factories.h"
#include "engines/verification/optimization/forward_optimization_pa.h"
#include "engines/verification/pa_states/abstract_state.h"
#include "engines/verification/match_tree/forward_match_tree_pa.h"

/**********************************************************************************************************************/

struct PaMtNodeInformation {
public:
    PaMtNodeInformation();
    virtual ~PaMtNodeInformation() = 0;
    DELETE_CONSTRUCTOR(PaMtNodeInformation)
};

/**********************************************************************************************************************/

class PAMatchTree final {
    friend PA_MATCH_TREE::Traverser;

    friend class PredicateTraverser;

public:

    struct Node final {
        friend PAMatchTree;
        friend PA_MATCH_TREE::TraverserConstructor;

    private:
        std::unique_ptr<PaMtNodeInformation> information;
        std::unique_ptr<Node> posNode;
        std::unique_ptr<Node> negNode;

    public:
        Node();
        ~Node();
        DELETE_CONSTRUCTOR(Node)

        inline void set_information(std::unique_ptr<PaMtNodeInformation>&& info) { information = std::move(info); }

        [[nodiscard]] Node& add_successor(bool value);

        template<typename PaMtNodeInformation_t = PaMtNodeInformation>
        [[nodiscard]] inline const PaMtNodeInformation_t* get_information() const { return PLAJA_UTILS::cast_ptr<PaMtNodeInformation_t>(information.get()); }

        template<typename PaMtNodeInformation_t = PaMtNodeInformation>
        [[nodiscard]] inline PaMtNodeInformation_t* get_information() { return PLAJA_UTILS::cast_ptr<PaMtNodeInformation_t>(information.get()); }

        [[nodiscard]] inline Node* access_successor(bool value) { return value ? posNode.get() : negNode.get(); }

        /** Some stats. */
        void compute_size(PA_MATCH_TREE::MtSize& mt_size, unsigned depth) const;

    };

private:
    const PredicatesExpression* predicates;
    std::shared_ptr<PredicateRelations> predicateRelations;
    std::unique_ptr<Node> root;

public:
    explicit PAMatchTree(const PLAJA::Configuration& config, const PredicatesExpression& predicates);
    ~PAMatchTree();
    DELETE_CONSTRUCTOR(PAMatchTree)

    [[nodiscard]] std::size_t get_size_predicates() const;

    [[nodiscard]] inline const PredicatesExpression& get_predicates() const {
        PLAJA_ASSERT(predicates)
        return *predicates;
    }

    [[nodiscard]] inline const PredicateRelations* get_predicate_relations() const { return predicateRelations.get(); }

    void increment();

    /** Some stats. Time consumption linear in size of tree. */
    [[nodiscard]] PA_MATCH_TREE::MtSize compute_size() const;

    /******************************************************************************************************************/

    [[nodiscard]] Node& add_path(const AbstractState& abstract_state);

    [[nodiscard]] Node& access_node(const AbstractState& abstract_state);

    template<typename PaMtNodeInformation_t = PaMtNodeInformation>
    [[nodiscard]] inline PaMtNodeInformation_t* get_information(const AbstractState& abstract_state) { return access_node(abstract_state).get_information<PaMtNodeInformation_t>(); }

    template<typename PaMtNodeInformation_t = PaMtNodeInformation>
    [[nodiscard]] inline PaMtNodeInformation_t& access_information(const AbstractState& abstract_state) {
        auto* info = get_information<PaMtNodeInformation_t>(abstract_state);
        PLAJA_ASSERT(info)
        return *info;
    }

};

/** iterators *********************************************************************************************************/

namespace PA_MATCH_TREE {

    class Traverser {
        friend PAMatchTree;

    protected:
        const PAMatchTree* matchTree;
        PAMatchTree::Node* currentNode;
        std::unique_ptr<PredicateState> mtPrefix;

        PredicateIndex_type currentIndex;
        FIELD_IF_DEBUG(std::list<PredicateIndex_type> closurePrefix;)

        explicit Traverser(const PAMatchTree& match_tree);
    public:
        virtual ~Traverser();
        DELETE_CONSTRUCTOR(Traverser)

        virtual void next(const PaStateBase& pa_state);

        [[nodiscard]] inline bool end() const { return not currentNode; }

        [[nodiscard]] inline bool traversed(const PaStateBase& /*pa_state*/) const { return predicate_index() == PREDICATE::none; }

        [[nodiscard]] inline PredicateIndex_type predicate_index() const {
            return currentIndex;
        }

        [[nodiscard]] inline const PredicateState& get_prefix_state() const {
            PLAJA_ASSERT(mtPrefix)
            return *mtPrefix;
        }

        [[nodiscard]] inline const PAMatchTree::Node& node() const {
            PLAJA_ASSERT(currentNode)
            return *currentNode;
        }

        template<typename PaMtNodeInformation_t = PaMtNodeInformation>
        [[nodiscard]] inline const PaMtNodeInformation_t* get_information() const { return node().template get_information<PaMtNodeInformation_t>(); }

        // debug:

        FCT_IF_DEBUG([[nodiscard]] bool is_final() const;)

        FCT_IF_DEBUG([[nodiscard]] inline const std::list<PredicateIndex_type>& get_prefix() const { return closurePrefix; })

        FCT_IF_DEBUG([[nodiscard]] std::size_t get_prefix_size() const;)

        FCT_IF_DEBUG([[nodiscard]] std::size_t get_path_size() const;) // i.e., the size of the node path (possibly skipping entailed closure predicates contributing to prefix size)

        FCT_IF_DEBUG([[nodiscard]] std::size_t get_size_entailed_closure_predicates() const;)

        FCT_IF_DEBUG([[nodiscard]] inline bool is_sane() const { return get_path_size() + get_size_entailed_closure_predicates() == get_prefix_size(); })

        FCT_IF_DEBUG([[nodiscard]] bool matches_prefix(const PaStateBase& pa_state) const;)

        FCT_IF_DEBUG([[nodiscard]] bool equals_prefix(const PaStateBase& pa_state) const;)

        FCT_IF_DEBUG(void dump_predicates_prefix() const;)

        FCT_IF_DEBUG(void dump_prefix_state() const;)

    };

    class TraverserConst final: public Traverser {
        friend PAMatchTree;

        explicit TraverserConst(const PAMatchTree& match_tree);
    public:
        ~TraverserConst() final;
        DELETE_CONSTRUCTOR(TraverserConst)

        [[nodiscard]] inline static TraverserConst init(const PAMatchTree& mt) { return TraverserConst(mt); }

    };

    class TraverserModifier final: public Traverser {
        friend PAMatchTree;

        explicit TraverserModifier(PAMatchTree& match_tree);
    public:
        ~TraverserModifier() final;
        DELETE_CONSTRUCTOR(TraverserModifier)

        [[nodiscard]] inline static TraverserModifier init(PAMatchTree& mt) { return TraverserModifier(mt); }

        [[nodiscard]] inline PAMatchTree::Node& node() {
            PLAJA_ASSERT(currentNode)
            return *currentNode;
        }

        template<typename PaMtNodeInformation_t = PaMtNodeInformation>
        [[nodiscard]] inline PaMtNodeInformation_t* get_information() { return node().template get_information<PaMtNodeInformation_t>(); }

    };

    class TraverserConstructor final: public Traverser {
        friend PAMatchTree;

    private:

        void update();

        explicit TraverserConstructor(PAMatchTree& match_tree);
    public:
        ~TraverserConstructor() final;
        DELETE_CONSTRUCTOR(TraverserConstructor)

        [[nodiscard]] inline static TraverserConstructor init(PAMatchTree& mt) { return TraverserConstructor(mt); }

        void next(const PaStateBase& pa_state) final;

        [[nodiscard]] inline PAMatchTree::Node& node() {
            PLAJA_ASSERT(currentNode)
            return *currentNode;
        }

        template<typename PaMtNodeInformation_t = PaMtNodeInformation>
        [[nodiscard]] inline PaMtNodeInformation_t* get_information() { return node().template get_information<PaMtNodeInformation_t>(); }

    };

}

#endif //PLAJA_PA_MATCH_TREE_H
