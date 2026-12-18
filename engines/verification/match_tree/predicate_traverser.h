//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2023) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//


#ifndef PLAJA_PREDICATE_TRAVERSER_H
#define PLAJA_PREDICATE_TRAVERSER_H

#include "include/ct_config_const.h"
#include "core/utils/default_constructors.h"
#include "engines/verification/pa_states/pa_state_base.h"
#include "engines/verification/using_predicate_abstraction.h"

class PredicateTraverser final {

    PredicatesNumber_type numPreds;
    PredicateIndex_type predIndex;

    explicit PredicateTraverser(const PredicatesNumber_type num_preds):
        numPreds(num_preds)
        , predIndex(0) {}

public:
    ~PredicateTraverser() = default;
    DELETE_CONSTRUCTOR(PredicateTraverser)

    [[nodiscard]] inline static PredicateTraverser init(const PredicatesNumber_type num_preds) { return PredicateTraverser(num_preds); }

    inline void next(const PaStateBase& /*pa_state*/) { ++predIndex; }

    inline void previous() { --predIndex; }

    [[nodiscard]] inline bool end() const { return predIndex >= numPreds; }

    [[nodiscard]] inline bool traversed(const PaStateBase& pa_state) const { return predicate_index() >= pa_state.get_size_predicates(); }

    [[nodiscard]] inline PredicateIndex_type predicate_index() const { return predIndex; }

};

#endif //PLAJA_PREDICATE_TRAVERSER_H
