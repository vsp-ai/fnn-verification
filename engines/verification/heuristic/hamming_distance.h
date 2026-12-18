//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2022) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_HAMMING_DISTANCE_H
#define PLAJA_HAMMING_DISTANCE_H

#include <list>
#include "core/utils/default_constructors.h"
#include "engines/verification/optimization/forward_optimization_pa.h"
#include "engines/verification/smt/forward_smt_pa.h"
#include "engines/verification/using_predicate_abstraction.h"
#include "engines/verification/heuristic/abstract_heuristic.h"

class HammingDistance final: public AbstractHeuristic {
private:
    std::unique_ptr<PaEntailments> entailments;

public:
    explicit HammingDistance(const PLAJA::Configuration& config, const ModelZ3PA& model_pa);
    ~HammingDistance() final;
    DELETE_CONSTRUCTOR(HammingDistance)

    void increment() override;

    [[nodiscard]] HeuristicValue_type _evaluate(const AbstractState& state) final;
    [[nodiscard]] HeuristicValue_type _evaluate(const AbstractState& state) const final;

};

#endif //PLAJA_HAMMING_DISTANCE_H
