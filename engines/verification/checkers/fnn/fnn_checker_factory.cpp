#include <memory>
#include "engines/verification/checkers/fnn/fnn_checker_factory.h"
#include "engines/verification/checkers/fnn/fnn_checker_z3.h"
#include "core/exception/constructor_exception.h"
#include "include/ct_config_const.h"
#include "include/pa_config_const.h"
#include "core/option_parser/option_parser_aux.h"
#include "core/option_parser/option_parser.h"
#include "core/configuration.h"
#include "model/model_information.h"
#include "engines/verification/smt/model_z3_pa.h"

namespace PLAJA_OPTION_DEFAULT {
    const std::string fnn_sat("smt"); // NOLINT(cert-err58-cpp)
}

namespace PLAJA_OPTION {

    const std::string fnn_sat("fnn-sat"); // NOLINT(cert-err58-cpp)

    namespace FNN_CHECKER_PA {

        void add_options(PLAJA::OptionParser& option_parser) {
            OPTION_PARSER::add_option(option_parser, PLAJA_OPTION::fnn_sat, PLAJA_OPTION_DEFAULT::fnn_sat);
        }

        void print_options() {
            OPTION_PARSER::print_option(PLAJA_OPTION::fnn_sat, OPTION_PARSER::valueStr, PLAJA_OPTION_DEFAULT::fnn_sat, "Set mode for FNN-satisfiability check to compute (relaxed) PPA):", true);
            OPTION_PARSER::print_additional_specification(FNN_CHECKER_PA::print_supported_fnn_sat_modes());
        }

        const std::unordered_map<std::string, FNN_CHECKER::FnnSatMode> stringToFnnSatMode { // NOLINT(cert-err58-cpp)
            { "smt", FNN_CHECKER::FnnSatMode::SMT },
        };

        std::string print_supported_fnn_sat_modes() { return PLAJA::OptionParser::print_supported_options(stringToFnnSatMode); }
    }
}

/**********************************************************************************************************************/

std::unique_ptr<PolicyChecker> FNN_CHECKER::construct_checker(const Jani2FNN& jani_2_fnn, const PLAJA::Configuration& config) {
    PLAJA_LOG("Constructing FNN-SAT checker ...")

    PLAJA_ASSERT(config.has_sharable(PLAJA::SharableKey::MODEL_Z3))
    const auto* predicates = config.get_sharable<ModelZ3>(PLAJA::SharableKey::MODEL_Z3)->_predicates();
    if (predicates) { PolicyChecker::check_linear(*predicates); }

    const auto fnn_sat_mode = config.get_option(PLAJA_OPTION::FNN_CHECKER_PA::stringToFnnSatMode, PLAJA_OPTION::fnn_sat);

    switch (fnn_sat_mode) {
        case FNN_CHECKER::FnnSatMode::SMT: { return std::unique_ptr<PolicyChecker>(new FnnCheckerZ3(jani_2_fnn, config)); }
        default: { PLAJA_ABORT }
    }
    PLAJA_ABORT
}
