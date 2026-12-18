//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2022) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "engines/verification/checkers/nn/search_statistics_nn_sat.h"
#include "include/ct_config_const.h"
#include "core/stats/stats_base.h"

void NN_SAT::add_stats(PLAJA::StatsBase& stats) {

    stats.add_unsigned_stats(
        std::list<PLAJA::StatsUnsigned> {
            PLAJA::StatsUnsigned::NN_SAT_QUERIES_Z3, PLAJA::StatsUnsigned::NN_SAT_QUERIES_Z3_UNSAT, PLAJA::StatsUnsigned::NN_SAT_QUERIES_Z3_UNDECIDED
        },
        std::list<std::string> {
            "NNSatQueriesZ3", "NNSatQueriesZ3Unsat", "NNSatQueriesZ3Undecided"
        },
        0
    );

}
