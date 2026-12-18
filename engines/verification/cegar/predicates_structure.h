//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2022) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_PREDICATES_STRUCTURE_H
#define PLAJA_PREDICATES_STRUCTURE_H

#include <list>
#include <memory>
#include "model/ast/expression/non_standard/expression_set.h"
#include "model/ast/expression/non_standard/predicates_expression.h"
#include "core/stats/forward_stats.h"
#include "core/forward_factories.h"
#include "core/using_core.h"
#include "engines/verification/optimization/forward_optimization_pa.h"
#include "engines/verification/pa_states/forward_pa_states.h"
#include "engines/verification/smt/forward_smt_pa.h"
#include "engines/verification/using_predicate_abstraction.h"

struct PredicatesStructure {

private:
    std::shared_ptr<ModelZ3PA> modelZ3;
    PLAJA::StatsBase* stats;
    PredicatesExpression* predicates;
    ExpressionSet predicateSet;
    std::shared_ptr<PredicateRelations> predicateRelations;

    // config:
    bool computeWp;
    bool contextualWp;
    bool addGuards; // whether to compute WP of *all* guards on the path
    bool addPredicates; // whether to compute WP of each predicate value (respectively its negation) on the path
    bool excludeEntailments; // exclude the guards and predicates above if entailed on the path (in this case: the guards/predicates are to be checked and added externally)
    bool reSub; // re-substitute wp-predicates, i.e., a predicate already substituted during wp computation is also substituted in the next step

    bool add_predicate_splits_aux(std::unique_ptr<Expression>&& predicate);

    PredicateIndex_type add_prepared_predicate(std::unique_ptr<Expression>&& predicate);

    // cache for propose split:
    mutable const StateBase* splitLb; // i.e, the interval in which a chosen split point must be contained, not the binary search interval. The latter is globally standardized on purpose.
    mutable const StateBase* splitUb;
    mutable PLAJA::integer interestLbInt;
    mutable PLAJA::integer interestUbInt;
    mutable PLAJA::floating interestLbFloat;
    mutable PLAJA::floating interestUbFloat;

    [[nodiscard]] bool propose_split(class BinaryOpExpression& bound, PLAJA::integer lower_bound, PLAJA::integer upper_bound) const;
    [[nodiscard]] bool propose_split(class BinaryOpExpression& bound, PLAJA::floating lower_bound, PLAJA::floating upper_bound) const;

public:
    PredicatesStructure(const PLAJA::Configuration& config, PredicatesExpression& predicates_);
    ~PredicatesStructure();
    DELETE_CONSTRUCTOR(PredicatesStructure)

    [[nodiscard]] const ModelZ3PA& prepare_model_z3(StepIndex_type max_step) const;

    [[nodiscard]] inline PLAJA::StatsBase* share_stats() const { return stats; }

    [[nodiscard]] inline bool do_compute_wp() const { return computeWp; }

    [[nodiscard]] inline bool do_contextual_wp() const { return contextualWp; }

    [[nodiscard]] inline bool do_add_guards() const { return addGuards; }

    [[nodiscard]] inline bool do_add_predicates() const { return addPredicates; }

    [[nodiscard]] inline bool do_exclude_entailments() const { return excludeEntailments; }

    [[nodiscard]] inline bool do_re_sub() const { return reSub; }

    [[nodiscard]] inline std::size_t size() const { return predicates->get_number_predicates(); };

    [[nodiscard]] inline const Expression* operator[](std::size_t index) const {
        PLAJA_ASSERT(index < size())
        return predicates->get_predicate(index);
    }

    [[nodiscard]] inline AstConstIterator<Expression> init_predicate_it() const { return static_cast<const PredicatesExpression*>(predicates)->predicatesIterator(); }

    inline void reserve(std::size_t predicates_cap) { predicates->reserve(predicates_cap); }

    bool add_predicate(std::unique_ptr<Expression>&& predicate);

    [[nodiscard]] std::list<std::unique_ptr<Expression>> prepare_predicate(std::unique_ptr<Expression>&& predicate) const;

    void add_prepared_predicates(std::list<std::unique_ptr<Expression>>&& prepared_predicates);

    /** To prepare predicates externally. */
    [[nodiscard]] bool check_equivalence(const Expression& pred1, const Expression& pred2) const;

    void set_interval_for_propose_split(const StateBase* lower_bounds = nullptr, const StateBase* upper_bounds = nullptr) const { // NOLINT(*-easily-swappable-parameters)
        splitLb = lower_bounds;
        splitUb = upper_bounds;
    }

    [[nodiscard]] std::unique_ptr<Expression> propose_split(const class LValueExpression& var) const;

    FCT_IF_DEBUG(void dump() const;)

};

#endif //PLAJA_PREDICATES_STRUCTURE_H
