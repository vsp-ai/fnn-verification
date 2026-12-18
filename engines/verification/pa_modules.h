//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_PA_MODULES_H
#define PLAJA_PA_MODULES_H

#include "core/option_parser/forward_option_parser.h"

/** Options for the steps of PPA (--heuristic, --expansion, --policy-solver, --concretization, --weakest-precondition,
 * --policy-refinement), each the class of the step with its parameters, and the classes of each version (--config).
 * They are translated into internal options before the command line is parsed. */
namespace PA_MODULES {
    extern void expand(PLAJA::OptionParser& option_parser);
    extern void print_options();
}

#endif //PLAJA_PA_MODULES_H
