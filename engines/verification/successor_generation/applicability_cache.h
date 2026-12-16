#ifndef PLAJA_APPLICABILITY_CACHE_H
#define PLAJA_APPLICABILITY_CACHE_H

#include "core/using_core.h"
#include "engines/verification/pa_states/forward_pa_states.h"
#include "engines/verification/using_predicate_abstraction.h"
#include "model/using_parser.h"
#include "smt/forward_smt_z3.h"

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

/**
 * Caches the outcome of operator applicability tests during the expansion of abstract states.
 *
 * Whether the guard of an operator is satisfiable (or entailed) in an abstract state depends only on the location values
 * and on the predicates connected to the guard's variables: those sharing a variable with the guard, closed transitively
 * over shared variables. The variables of the terminal condition are added, as the solver may also contain "not terminal"
 * for the source state. The other predicates share no variable with these, so (the abstract state being satisfiable) they
 * cannot change the outcome. The cache maps (operator, location values, values of the connected predicates) to the
 * outcome, so a question answered before is not passed to the solver again.
 *
 * The connected predicates are computed per operator; the cache is cleared whenever the number of predicates changes,
 * i.e., per CEGAR iteration.
 */
class ApplicabilityCache final {

public:
    enum Outcome: int { Infeasible = 0, Feasible = 1, Entailed = 2 };

private:
    const ModelZ3* modelZ3;
    std::size_t numPredicates;
    std::vector<std::unordered_set<VariableID_type>> predicateVars; // per predicate (predicates are only appended)
    std::unordered_set<VariableID_type> terminalVars;
    std::unordered_map<ActionOpID_type, std::vector<PredicateIndex_type>> connectedPredicates; // per operator
    std::unordered_map<std::string, Outcome> outcomes;

    void update_predicates();
    const std::vector<PredicateIndex_type>& compute_connected_predicates(ActionOpID_type op_id, const std::vector<VariableID_type>& guard_vars);

public:
    explicit ApplicabilityCache(const ModelZ3& model_z3);
    ~ApplicabilityCache();
    ApplicabilityCache(const ApplicabilityCache&) = delete;
    ApplicabilityCache& operator=(const ApplicabilityCache&) = delete;

    /** Key of the applicability test of the operator in the abstract state; with_entailment: the outcome distinguishes Entailed from Feasible. */
    [[nodiscard]] std::string compute_key(ActionOpID_type op_id, const std::vector<VariableID_type>& guard_vars, const AbstractState& state, bool with_entailment);

    /** @return true and sets outcome if the key was answered before. */
    [[nodiscard]] bool lookup(const std::string& key, Outcome& outcome) const;

    void store(const std::string& key, Outcome outcome) { outcomes.emplace(key, outcome); }

};

#endif //PLAJA_APPLICABILITY_CACHE_H
