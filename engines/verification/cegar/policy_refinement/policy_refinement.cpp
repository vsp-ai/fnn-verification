//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#include "engines/verification/cegar/policy_refinement/policy_refinement.h"
#include "engines/verification/cegar/path_existence_checker.h"
#include "engines/verification/cegar/policy_refinement/split_refinement.h"

PolicyRefinement::~PolicyRefinement() = default;

std::unique_ptr<PolicyRefinement> PolicyRefinement::construct(const PLAJA::Configuration& config, const PathExistenceChecker& checker) {
    PLAJA_ASSERT(checker.get_interface())
    return std::make_unique<SplitRefinement>(config, *checker.get_interface());
}
