//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#include "engines/verification/cegar/policy_refinement/policy_refinement.h"
#include "core/configuration.h"
#include "core/exception/constructor_exception.h"
#include "engines/verification/cegar/path_existence_checker.h"
#include "engines/verification/cegar/policy_refinement/fnn_refinement.h"
#include "engines/verification/cegar/policy_refinement/interpolation_refinement.h"
#include "engines/verification/cegar/policy_refinement/split_refinement.h"
#include "engines/verification/pa_options.h"
#include "policies/fnn/jani_2_fnn.h"

PolicyRefinement::~PolicyRefinement() = default;

std::unique_ptr<PolicyRefinement> PolicyRefinement::construct(const PLAJA::Configuration& config, const PathExistenceChecker& checker) {
    PLAJA_ASSERT(checker.get_interface())
    const bool interpolation = config.get_bool_option(PLAJA_OPTION::interpolation_refinement);
    const bool fnn = config.get_bool_option(PLAJA_OPTION::fnn_refinement);
    if (not interpolation and not fnn) { return std::make_unique<SplitRefinement>(config, *checker.get_interface()); }

    const auto* fnn_interface = PLAJA_UTILS::cast_ptr_if<Jani2FNN>(checker.get_interface());
    if (not fnn_interface) { throw ConstructorException(__PRETTY_FUNCTION__, "interpolation() and fnn() need an FNN policy."); }
    if (interpolation) { return std::make_unique<InterpolationRefinement>(config, checker); }
    return std::make_unique<FnnRefinement>(config, checker, *fnn_interface);
}
