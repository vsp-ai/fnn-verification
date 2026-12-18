//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2021) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_SUCCESSOR_GENERATOR_PA_H
#define PLAJA_SUCCESSOR_GENERATOR_PA_H

#include "engines/verification/successor_generation/successor_generator_abstract.h"
#include "engines/verification/smt/forward_smt_pa.h"
#include "engines/verification/forward_pa.h"
#include "engines/verification/using_predicate_abstraction.h"
#include "engines/verification/successor_generation/forward_succ_gen_pa.h"

class SuccessorGeneratorPA: public SuccessorGeneratorAbstract {

private:
    std::unique_ptr<PredicateDependencyGraph> predDepGraph;
    PredicatesNumber_type lastNumPreds; // Number of predicates at last increment.

    void initialize_action_ops_pa();

    SuccessorGeneratorPA(const ModelZ3& model_z3, const PLAJA::Configuration& config);
public:
    ~SuccessorGeneratorPA() override;
    static std::unique_ptr<SuccessorGeneratorPA> construct(const ModelZ3PA& model_z3, const PLAJA::Configuration& config); // hack to allow splitting construction in derived classes

    DELETE_CONSTRUCTOR(SuccessorGeneratorPA)

    [[nodiscard]] const ModelZ3PA& get_model_z3_pa() const;

    void increment();

    /* Iterators. */

    [[nodiscard]] inline auto init_action_it_pa() const { return ActionLabelIteratorBase<ActionOpPA, ActionOpAbstract*, std::list>(silentOps, labeledOps); }

};

#endif //PLAJA_SUCCESSOR_GENERATOR_PA_H
