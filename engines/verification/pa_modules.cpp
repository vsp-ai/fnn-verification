//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#include <algorithm>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>
#include "engines/verification/pa_modules.h"
#include "core/exception/option_parser_exception.h"
#include "core/option_parser/option_parser.h"
#include "core/option_parser/option_parser_aux.h"
#include "core/utils/utils.h"

namespace PA_MODULES {

    using Settings = std::vector<std::pair<std::string, std::string>>; // single (internal) option, value

    struct Param {
        std::string name;
        std::string defaultValue;
        std::vector<std::pair<std::string, Settings>> values;
    };

    struct Class {
        std::string name;
        Settings settings;
        std::vector<Param> params;
    };

    struct Module {
        std::string name;
        std::string description;
        std::vector<Class> classes;
    };

    /** Each module is a step of PPA; its classes are the implementations of that step, with their parameters. */
    const std::vector<Module>& modules() {
        static const std::vector<Module> modules { // NOLINT(cert-err58-cpp)
            Module { "heuristic", "Heuristic of the abstract search", {
                Class { "hamming", { { "heuristic-search", "hamming" } }, { } },
                Class { "none", { { "heuristic-search", "none" } }, { } },
                Class { "constant", { { "heuristic-search", "constant" } }, { } },
                Class { "pa", { { "heuristic-search", "PA" } }, { } } } },
            Module { "expansion", "Successors of abstract states; the solver checks complete states (per_state) or each predicate value (per_branch)", {
                Class { "per_state", { { "query-per-branch", "false" } }, { 
                    Param { "app_cache", "true", { { "false", { { "pa-app-cache", "false" } } }, { "true", { { "pa-app-cache", "true" } } } } },
                    Param { "invariants", "false", { { "false", { { "state-invariants", "false" } } }, { "true", { { "state-invariants", "true" } } } } } } },
                Class { "per_branch", { { "query-per-branch", "true" } }, { 
                    Param { "app_cache", "true", { { "false", { { "pa-app-cache", "false" } } }, { "true", { { "pa-app-cache", "true" } } } } },
                    Param { "invariants", "false", { { "false", { { "state-invariants", "false" } } }, { "true", { { "state-invariants", "true" } } } } } } } } },
            Module { "policy-solver", "Solver for the queries with the policy; marabou for NNs, the others for FNNs", {
                Class { "smt", { { "fnn-sat", "smt" } }, { } },
                Class { "milp", { { "fnn-sat", "milp" } }, { } },
                Class { "pb", { { "fnn-sat", "pseudo_boolean" } }, { 
                    Param { "incremental", "label", { { "off", { { "use-incremental-pb", "false" } } }, { "label", { { "use-incremental-pb", "true" }, { "incremental-pb-granularity", "label" } } }, { "operator", { { "use-incremental-pb", "true" }, { "incremental-pb-granularity", "operator" } } } } },
                    Param { "state", "onehot", { { "onehot", { { "pb-int-encoding", "onehot" } } }, { "binary", { { "pb-int-encoding", "binary" } } }, { "thermometer", { { "pb-int-encoding", "thermometer" } } } } } } },
                Class { "marabou", Settings {}, { 
                    Param { "solver", "soi", { { "soi", { { "marabou-solver", "soi" } } }, { "reluplex", { { "marabou-solver", "reluplex" } } }, { "milp", { { "marabou-solver", "milp" } } } } },
                    Param { "tightening", "none", { { "none", { { "nn-tightening", "none" } } }, { "lp", { { "nn-tightening", "lp" } } }, { "lp-inc", { { "nn-tightening", "lp-inc" } } }, { "mip", { { "nn-tightening", "mip" } } }, { "mip-inc", { { "nn-tightening", "mip-inc" } } } } },
                    Param { "lp", "gurobi", { { "gurobi", Settings {} }, { "native", { { "marabou-options", "--lp-solver native" } } } } } } } } },
            Module { "concretization", "Check of abstract paths; the policy is checked on the witness states (witness) or by a solver (solver)", {
                Class { "witness", { { "check-policy-spuriousness", "false" } }, { 
                    Param { "state_aware", "true", { { "false", { { "pa-state-aware", "false" } } }, { "true", { { "pa-state-aware", "true" } } } } } } },
                Class { "solver", { { "check-policy-spuriousness", "true" } }, { 
                    Param { "state_aware", "true", { { "false", { { "pa-state-aware", "false" } } }, { "true", { { "pa-state-aware", "true" } } } } } } } } },
            Module { "weakest-precondition", "How new predicates are carried back along the spurious path", {
                Class { "standard", { { "compute-wp", "true" }, { "contextual-wp", "false" } }, { } },
                Class { "contextual", { { "compute-wp", "true" }, { "contextual-wp", "true" } }, { } },
                Class { "off", { { "compute-wp", "false" }, { "contextual-wp", "false" } }, { } } } },
            Module { "policy-refinement", "Refinement where the policy does not select the action of the path; interpolation() and fnn() fall back to split()", {
                Class { "split", { { "interpolation-refinement", "false" }, { "fnn-refinement", "false" } }, { 
                    Param { "vars", "all", { { "all", { { "selection-refinement", "all" } } }, { "concretization-exclusion", { { "selection-refinement", "concretization-exclusion" } } }, { "interval-exclusion", { { "selection-refinement", "interval-exclusion" } } }, { "ws-all", { { "selection-refinement", "ws-all" } } }, { "ws-interval", { { "selection-refinement", "ws-interval" } } }, { "ws-max-abs", { { "selection-refinement", "ws-max-abs" } } }, { "ws-max-rel", { { "selection-refinement", "ws-max-rel" } } }, { "ws-min-abs", { { "selection-refinement", "ws-min-abs" } } }, { "ws-min-rel", { { "selection-refinement", "ws-min-rel" } } }, { "ws-random", { { "selection-refinement", "ws-random" } } }, { "ws-random-one", { { "selection-refinement", "ws-random-one" } } }, { "ws-search-smt", { { "selection-refinement", "ws-search-smt" } } }, { "ws-search-smt-c", { { "selection-refinement", "ws-search-smt-c" } } }, { "ws-search-smt-pa", { { "selection-refinement", "ws-search-smt-pa" } } }, { "ws-sensitive", { { "selection-refinement", "ws-sensitive" } } }, { "ws-var-sel", { { "selection-refinement", "ws-var-sel" } } } } },
                    Param { "at", "bs", { { "bs", { { "split-point", "bs" } } }, { "global-split-pa-state", { { "split-point", "global-split-pa-state" } } }, { "global-split-ws", { { "split-point", "global-split-ws" } } }, { "middle", { { "split-point", "middle" } } }, { "near-concretization", { { "split-point", "near-concretization" } } }, { "near-witness", { { "split-point", "near-witness" } } }, { "random", { { "split-point", "random" } } }, { "var-sel-eps", { { "split-point", "var-sel-eps" } } }, { "ws-search", { { "split-point", "ws-search" } } } } },
                    Param { "entailed", "first", { { "first", { { "entailment-mode", "entailment-only" } } }, { "both", { { "entailment-mode", "use-entailment" } } }, { "none", { { "entailment-mode", "none" } } } } } } },
                Class { "interpolation", { { "interpolation-refinement", "true" }, { "fnn-refinement", "false" }, { "selection-refinement", "all" }, { "split-point", "bs" }, { "entailment-mode", "entailment-only" } }, { } },
                Class { "fnn", { { "interpolation-refinement", "false" }, { "fnn-refinement", "true" }, { "selection-refinement", "all" }, { "split-point", "bs" }, { "entailment-mode", "entailment-only" } }, { } } } }
        };
        return modules;
    }

    /** The classes of each version (--config); the policy solver is chosen by the policy type: smt() for FNNs, marabou() for NNs. */
    const std::map<std::string, std::map<std::string, std::string>>& presets() {
        static const std::map<std::string, std::map<std::string, std::string>> presets { // NOLINT(cert-err58-cpp)
            { "socs26", {
                { "heuristic", "hamming()" },
                { "expansion", "per_state(app_cache=false)" },
                { "concretization", "witness(state_aware=true)" },
                { "weakest-precondition", "standard()" },
                { "policy-refinement", "split(vars=all, at=bs, entailed=first)" } } },
            { "icaps27", {
                { "heuristic", "hamming()" },
                { "expansion", "per_state(app_cache=true)" },
                { "concretization", "witness(state_aware=true)" },
                { "weakest-precondition", "standard()" },
                { "policy-refinement", "split(vars=all, at=bs, entailed=first)" } } },
            { "dev", {
                { "heuristic", "hamming()" },
                { "expansion", "per_branch(app_cache=true)" },
                { "concretization", "solver(state_aware=true)" },
                { "weakest-precondition", "standard()" },
                { "policy-refinement", "split(vars=all, at=bs, entailed=first)" } } }
        };
        return presets;
    }

    const std::string defaultPreset("dev"); // NOLINT(cert-err58-cpp)

    template<typename T>
    const T* find(const std::vector<T>& elements, const std::string& name) {
        auto it = std::find_if(elements.begin(), elements.end(), [&name](const T& element) { return element.name == name; });
        return it == elements.end() ? nullptr : &*it;
    }

    std::string join(const std::vector<std::string>& strs, const std::string& delimiter) {
        std::string str;
        for (const auto& s: strs) { str += (str.empty() ? "" : delimiter) + s; }
        return str;
    }

    template<typename T>
    std::string names(const std::vector<T>& elements, const std::string& delimiter = ", ") {
        std::vector<std::string> strs;
        for (const auto& element: elements) { strs.push_back(element.name); }
        return join(strs, delimiter);
    }

    std::string trim(const std::string& str) {
        const auto begin = str.find_first_not_of(" \t");
        if (begin == std::string::npos) { return ""; }
        return str.substr(begin, str.find_last_not_of(" \t") - begin + 1);
    }

    struct Spec {
        std::string name;
        std::vector<std::pair<std::string, std::string>> params;
    };

    /** Parse "class(param=value, ...)"; the parentheses may be missing if there are no parameters. */
    Spec parse(const std::string& module, const std::string& text) {
        Spec spec;
        const auto str = trim(text);
        const auto open = str.find('(');
        spec.name = trim(str.substr(0, open));
        if (open == std::string::npos) { return spec; }
        if (str.back() != ')') { throw OptionParserException(module, "missing ) in " + text); }
        const auto inner = trim(str.substr(open + 1, str.size() - open - 2));
        if (inner.empty()) { return spec; }
        for (const auto& pair: PLAJA_UTILS::split(inner, ",")) {
            const auto equal = pair.find('=');
            if (equal == std::string::npos) { throw OptionParserException(module, "expected param=value instead of " + trim(pair)); }
            spec.params.emplace_back(trim(pair.substr(0, equal)), trim(pair.substr(equal + 1)));
        }
        return spec;
    }

    const Settings* find_value(const Param& param, const std::string& value) {
        auto it = std::find_if(param.values.begin(), param.values.end(), [&value](const auto& entry) { return entry.first == value; });
        return it == param.values.end() ? nullptr : &it->second;
    }

    /** The settings of a module: its class from the user or else the preset, with the parameter values of the class, then of the preset, then of the user. */
    Settings resolve(const Module& module, const std::optional<Spec>& preset, const std::optional<Spec>& user) {
        const auto& class_name = user ? user->name : preset->name;
        const auto* cls = find(module.classes, class_name);
        if (not cls) { throw OptionParserException(module.name, "unknown class " + class_name + ", use " + names(module.classes)); }

        std::map<std::string, std::string> values;
        for (const auto& param: cls->params) { values[param.name] = param.defaultValue; }
        if (preset) { for (const auto& [param, value]: preset->params) { if (values.count(param)) { values[param] = value; } } } // Parameters with the same name are kept when the user changes the class.
        if (user) {
            for (const auto& [param, value]: user->params) {
                if (not values.count(param)) { throw OptionParserException(module.name, "unknown parameter " + param + " of " + class_name + (cls->params.empty() ? ", it has none" : ", use " + names(cls->params))); }
                values[param] = value;
            }
        }

        Settings settings(cls->settings);
        for (const auto& param: cls->params) {
            const auto* value = find_value(param, values.at(param.name));
            if (not value) {
                std::vector<std::string> allowed;
                for (const auto& [name, value_settings]: param.values) { allowed.push_back(name); }
                throw OptionParserException(module.name, "unknown value " + values.at(param.name) + " of " + param.name + ", use " + join(allowed, ", "));
            }
            settings.insert(settings.end(), value->begin(), value->end());
        }
        return settings;
    }

    void expand(PLAJA::OptionParser& option_parser) {
        auto& commandline = option_parser.access_commandline();

        std::unordered_map<std::string, std::string> module_of_option;
        for (const auto& module: modules()) {
            for (const auto& cls: module.classes) {
                for (const auto& [option, value]: cls.settings) { module_of_option.emplace(option, module.name); }
                for (const auto& param: cls.params) { for (const auto& [name, settings]: param.values) { for (const auto& [option, value]: settings) { module_of_option.emplace(option, module.name); } } }
            }
        }

        /* Take --config and the modules from the command line. */
        std::string preset_name(defaultPreset);
        std::map<std::string, std::string> given;
        bool fnn(false);
        bool nn(false);
        for (auto it = commandline.begin(); it != commandline.end();) {
            if (it->size() < 2 or (*it)[0] != '-') {
                ++it;
                continue;
            }
            const auto option = it->substr((*it)[1] == '-' ? 2 : 1);
            if (option != "config" and not find(modules(), option)) {
                if (module_of_option.count(option) and option != "marabou-options") { throw OptionParserException(option, "is set by --" + module_of_option.at(option)); }
                fnn = fnn or option == "fnn";
                nn = nn or option == "nn";
                ++it;
                continue;
            }
            const auto value = std::next(it);
            if (value == commandline.end()) { throw OptionParserException(option, "value option without value"); }
            if (not given.emplace(option, *value).second) { throw OptionParserException(option, "duplicate option"); }
            if (option == "config") { preset_name = *value; }
            it = commandline.erase(it, std::next(value));
        }

        const auto preset = presets().find(preset_name);
        if (preset == presets().end()) {
            std::vector<std::string> preset_names;
            for (const auto& [name, modules]: presets()) { preset_names.push_back(name); }
            throw OptionParserException("config", "unknown value " + preset_name + ", use " + join(preset_names, ", "));
        }

        for (const auto& module: modules()) {
            std::optional<Spec> preset_spec;
            if (preset->second.count(module.name)) { preset_spec = parse(module.name, preset->second.at(module.name)); }
            else if (module.name == "policy-solver" and (fnn or nn)) { preset_spec = Spec { fnn ? "smt" : "marabou", {} }; }
            std::optional<Spec> user_spec;
            if (given.count(module.name)) { user_spec = parse(module.name, given.at(module.name)); }
            if (not preset_spec and not user_spec) { continue; }
            if (module.name == "policy-solver" and user_spec and (user_spec->name == "marabou" ? fnn : nn)) { throw OptionParserException(module.name, user_spec->name + (fnn ? "() does not verify FNN policies, use smt()" : "() does not verify NN policies, use marabou()")); }

            for (const auto& [option, value]: resolve(module, preset_spec, user_spec)) {
                if (option == "marabou-options") {
                    auto it = std::find(commandline.begin(), commandline.end(), "--marabou-options");
                    if (it != commandline.end() and ++it != commandline.end()) {
                        *it += " " + value;
                        continue;
                    }
                }
                commandline.push_back("--" + option);
                commandline.push_back(value);
            }
        }
    }

    void print_options() {
        OPTION_PARSER::print_options_headline("PPA steps (see OPTIONS.md)");
        std::vector<std::string> preset_names;
        for (const auto& [name, modules]: presets()) { preset_names.push_back(name); }
        OPTION_PARSER::print_option("config", join(preset_names, "|"), defaultPreset, "Classes of a version. The options below replace the class of a step or single parameters.", false);
        for (const auto& module: modules()) {
            OPTION_PARSER::print_option(module.name, "\"" + names(module.classes, "() | ") + "()\"", module.description + ".", true);
            for (const auto& cls: module.classes) {
                if (cls.params.empty()) { continue; }
                std::vector<std::string> params;
                for (const auto& param: cls.params) {
                    std::vector<std::string> values;
                    for (const auto& [name, settings]: param.values) { values.push_back(name); }
                    params.push_back(param.name + "=" + join(values, "|") + " (" + param.defaultValue + ")");
                }
                OPTION_PARSER::print_additional_specification(cls.name + "(" + join(params, ", ") + ")", true);
            }
            const auto& preset = presets().at(defaultPreset);
            OPTION_PARSER::print_additional_specification("Default: " + (preset.count(module.name) ? preset.at(module.name) : std::string("smt() for FNNs, marabou() for NNs")) + ".");
        }
        OPTION_PARSER::print_options_footline();
    }

}
