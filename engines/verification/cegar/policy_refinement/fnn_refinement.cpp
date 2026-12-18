//
// This file is part of the PlaJA code base.
// See README.md in the top-level directory for licensing information.
//

#include "engines/verification/cegar/policy_refinement/fnn_refinement.h"
#include "engines/verification/cegar/policy_refinement/split_refinement.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <functional>
#include <list>
#include <string>
#include <unordered_map>
#include <z3++.h>
#include "core/state_base.h"
#include "core/utils/floating_utils.h"
#include "engines/verification/cegar/contextual_wp.h"
#include "engines/verification/cegar/path_existence_checker.h"
#include "engines/verification/cegar/spuriousness_result.h"
#include "engines/verification/pa_states/abstract_path.h"
#include "engines/verification/pa_states/abstract_state.h"
#include "engines/verification/smt/model_z3_pa.h"
#include "model/ast/expression/binary_op_expression.h"
#include "model/ast/expression/expression_utils.h"
#include "model/ast/expression/lvalue_expression.h"
#include "policies/fnn/formularized_network.h"
#include "policies/fnn/jani_2_fnn.h"
#include "policies/using_nn.h"
#include "smt/constraint_z3.h"
#include "smt/context_z3.h"
#include "smt/solver/smt_solver_z3.h"

namespace FNN_REFINEMENT {

    constexpr double budgetMs = 60000; // Time to compute a selection formula.
    constexpr std::size_t maxValuations = 4096;
    constexpr std::size_t maxLiterals = 3;

    enum class TruthValue { False, True, Open };

    /** Predicates are of the form sum <= c, sum >= c or sum = c. Atoms with operator <, > or != are the negation of the predicate. */
    bool is_negated(const PLAJA::BinFeature& atom) { return atom.op == PLAJA::PredicateOp::LT or atom.op == PLAJA::PredicateOp::GT or atom.op == PLAJA::PredicateOp::NEQ; }

    /** Atom (or its negation) as predicate; nullptr if it is not linear over integer variables. */
    std::unique_ptr<Expression> to_predicate(const PLAJA::BinFeature& atom, const std::unordered_map<VariableIndex_type, const LValueExpression*>& var_of_index) {

        const auto make_binary = [](BinaryOpExpression::BinaryOp op, std::unique_ptr<Expression>&& left, std::unique_ptr<Expression>&& right) {
            auto expr = std::make_unique<BinaryOpExpression>(op);
            expr->set_left(std::move(left));
            expr->set_right(std::move(right));
            expr->determine_type();
            return expr;
        };

        std::unique_ptr<Expression> sum;
        for (const auto& term: atom.terms) {
            const auto var_it = var_of_index.find(term.stateIndex);
            if (var_it == var_of_index.end() or var_it->second->is_floating() or not PLAJA_FLOATS::is_integer(term.coeff, PLAJA::floatingPrecision)) { return nullptr; }
            auto addend = make_binary(BinaryOpExpression::TIMES, PLAJA_EXPRESSION::make_int(static_cast<PLAJA::integer>(std::round(term.coeff))), var_it->second->deepCopy_Exp());
            if (sum) { sum = make_binary(BinaryOpExpression::PLUS, std::move(sum), std::move(addend)); }
            else { sum = std::move(addend); }
        }
        if (not sum) { return nullptr; }

        BinaryOpExpression::BinaryOp op = BinaryOpExpression::EQ;
        double bound = std::round(atom.constant);
        switch (atom.op) {
            case PLAJA::PredicateOp::EQ:
            case PLAJA::PredicateOp::NEQ: {
                if (not PLAJA_FLOATS::is_integer(atom.constant, PLAJA::floatingPrecision)) { return nullptr; }
                break;
            }
            case PLAJA::PredicateOp::LEQ:
            case PLAJA::PredicateOp::GT: {
                op = BinaryOpExpression::LE;
                bound = std::floor(atom.constant + PLAJA::floatingPrecision);
                break;
            }
            case PLAJA::PredicateOp::GEQ:
            case PLAJA::PredicateOp::LT: {
                op = BinaryOpExpression::GE;
                bound = std::ceil(atom.constant - PLAJA::floatingPrecision);
                break;
            }
        }
        return make_binary(op, std::move(sum), PLAJA_EXPRESSION::make_int(static_cast<PLAJA::integer>(bound)));
    }

    /** Open atoms on which the outputs depend. */
    std::vector<std::size_t> compute_relevant_atoms(const PLAJA::FormularizedNetwork& fnn, const std::vector<TruthValue>& atom_values) {

        const auto& nodes = fnn.get_nodes();
        const auto first_logical = static_cast<std::size_t>(fnn.get_init_logical_idx());
        const auto first_linear = static_cast<std::size_t>(fnn.get_init_linear_idx());

        auto values = atom_values;
        values.resize(nodes.size(), TruthValue::Open);
        for (std::size_t i = first_logical; i < first_linear; ++i) {
            const auto& inputs = nodes[i].preds;
            const auto has = [&](TruthValue value) { return std::any_of(inputs.cbegin(), inputs.cend(), [&](int input) { return values[input] == value; }); };
            switch (nodes[i].type) {
                case PLAJA::NodeType::AND: { values[i] = has(TruthValue::False) ? TruthValue::False : (has(TruthValue::Open) ? TruthValue::Open : TruthValue::True); break; }
                case PLAJA::NodeType::OR: { values[i] = has(TruthValue::True) ? TruthValue::True : (has(TruthValue::Open) ? TruthValue::Open : TruthValue::False); break; }
                case PLAJA::NodeType::NOT: { values[i] = has(TruthValue::Open) ? TruthValue::Open : (has(TruthValue::True) ? TruthValue::False : TruthValue::True); break; }
                default: PLAJA_ABORT
            }
        }

        std::vector<bool> relevant(nodes.size(), false);
        for (std::size_t i = nodes.size(); i-- > first_logical;) {
            if (i < first_linear and not relevant[i]) { continue; }
            for (const int input: nodes[i].preds) { if (values[input] == TruthValue::Open) { relevant[input] = true; } }
        }

        std::vector<std::size_t> relevant_atoms;
        for (std::size_t i = 0; i < atom_values.size(); ++i) { if (relevant[i]) { relevant_atoms.push_back(i); } }
        return relevant_atoms;
    }

    /**
     * Search for a conjunction or disjunction of at most maxLiterals literals with a given truth table.
     * Literal 2i is variable i, and literal 2i+1 its negation.
     */
    class FormulaSearch final {

    private:
        using Bits = std::vector<std::uint64_t>;
        std::vector<Bits> literals; // Truth value per valuation.
        Bits target;
        Bits all;
        std::vector<std::size_t> formula;
        bool disjunction = false;

        [[nodiscard]] bool matches() {
            bool is_and = true;
            bool is_or = true;
            for (std::size_t i = 0; i < target.size() and (is_and or is_or); ++i) {
                std::uint64_t and_bits = all[i];
                std::uint64_t or_bits = 0;
                for (const auto literal: formula) {
                    and_bits &= literals[literal][i];
                    or_bits |= literals[literal][i];
                }
                is_and = is_and and and_bits == target[i];
                is_or = is_or and or_bits == target[i];
            }
            disjunction = not is_and;
            return is_and or is_or;
        }

        bool extend(std::size_t size, const std::function<bool()>& is_timeout) { // NOLINT(*-no-recursion)
            if (formula.size() == size) { return matches(); }
            for (std::size_t literal = formula.empty() ? 0 : formula.back() + 1; literal < literals.size(); ++literal) {
                if (formula.empty() and is_timeout()) { return false; }
                if (not formula.empty() and literal / 2 == formula.back() / 2) { continue; } // Same variable.
                formula.push_back(literal);
                if (extend(size, is_timeout)) { return true; }
                formula.pop_back();
            }
            return false;
        }

    public:
        FormulaSearch(const std::vector<std::vector<bool>>& valuations, const std::vector<bool>& truth_values) {
            const std::size_t num_words = (valuations.size() + 63) / 64;
            target.resize(num_words, 0);
            all.resize(num_words, 0);
            literals.resize(2 * valuations.front().size(), Bits(num_words, 0));
            for (std::size_t i = 0; i < valuations.size(); ++i) {
                const auto bit = std::uint64_t(1) << (i % 64);
                all[i / 64] |= bit;
                if (truth_values[i]) { target[i / 64] |= bit; }
                for (std::size_t var = 0; var < valuations[i].size(); ++var) { literals[2 * var + (valuations[i][var] ? 0 : 1)][i / 64] |= bit; }
            }
        }

        [[nodiscard]] bool search(const std::function<bool()>& is_timeout) {
            for (std::size_t size = 1; size <= maxLiterals; ++size) { if (extend(size, is_timeout)) { return true; } }
            return false;
        }

        [[nodiscard]] const std::vector<std::size_t>& get_formula() const { return formula; }

        [[nodiscard]] bool is_disjunction() const { return disjunction; }

    };

}

/**********************************************************************************************************************/

FnnRefinement::FnnRefinement(const PLAJA::Configuration& config, const PathExistenceChecker& checker, const Jani2FNN& interface):
    checker(&checker)
    , interface(&interface)
    , fallback(std::make_unique<SplitRefinement>(config, interface)) {

    std::unordered_map<VariableIndex_type, const LValueExpression*> var_of_index;
    for (auto it = interface.init_input_feature_iterator(true); !it.end(); ++it) { var_of_index.emplace(it.get_input_feature_index(), it.get_input_feature_expression()); }

    for (const auto& atom: interface.load_fnn().get_bin_features()) {
        atoms.push_back(FNN_REFINEMENT::to_predicate(atom, var_of_index));
        if (not atoms.back()) {
            PLAJA_LOG("Warning: FNN atoms are not linear over integer variables, using split().")
            atoms.clear();
            return;
        }
    }
}

FnnRefinement::~FnnRefinement() = default;

bool FnnRefinement::needs_witness() const { return fallback->needs_witness(); }

void FnnRefinement::add_refinement_preds(SpuriousnessResult& result, ActionLabel_type action, const StateBase* witness, const StateBase* concretization) const {
    if (not witness or not refine(result, action, *witness, *concretization)) { fallback->add_refinement_preds(result, action, witness, concretization); }
}

/**********************************************************************************************************************/

std::set<std::size_t> FnnRefinement::compute_selection_atoms(const AbstractPath& path, StepIndex_type step, ActionLabel_type label) const {
    using namespace FNN_REFINEMENT;

    const auto start_time = std::chrono::steady_clock::now();
    const auto time_left = [start_time]() { return budgetMs - std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start_time).count(); };
    const auto is_timeout = [&time_left]() { return time_left() <= 0; };

    const auto& model_z3 = checker->get_model_z3();
    auto& context = model_z3.get_context_z3();
    const auto& fnn = interface->load_fnn();
    const std::size_t num_outputs = interface->get_num_output_features();
    const std::size_t label_output = interface->get_output_index(label);

    /* Abstract state. */
    Z3_IN_PLAJA::SMTSolver collector(model_z3.share_context());
    model_z3.add_bounds(collector, 0, model_z3.ignore_locs());
    model_z3.add_to(path.get_pa_state(step), collector, 0);
    z3::solver solver(context);
    solver.add(collector.collect_assertions());

    const auto evaluate = [&](const z3::expr& condition) {
        const auto is_unsat = [&](const z3::expr& expr) {
            PathExistenceChecker::set_timeout(solver, std::max(1.0, time_left()));
            solver.push();
            solver.add(expr);
            const auto rlt = solver.check();
            solver.pop();
            return rlt == z3::unsat;
        };
        return is_unsat(!condition) ? TruthValue::True : (is_unsat(condition) ? TruthValue::False : TruthValue::Open);
    };

    /* Truth values of the atoms and of the applicability of the actions in the abstract state. */
    std::vector<z3::expr> atoms_z3;
    std::vector<TruthValue> atom_values;
    for (std::size_t i = 0; i < atoms.size(); ++i) {
        const auto predicate = model_z3.to_z3_condition(*atoms[i], 0);
        atoms_z3.push_back(is_negated(fnn.get_bin_features()[i]) ? !predicate : predicate);
        atom_values.push_back(evaluate(atoms_z3.back()));
    }
    std::vector<z3::expr> applicable_z3;
    std::vector<TruthValue> applicable_values;
    for (std::size_t i = 0; i < num_outputs; ++i) {
        applicable_z3.push_back(model_z3.guards_to_smt(interface->get_output_label(i), 0)->to_expr());
        applicable_values.push_back(evaluate(applicable_z3.back()));
    }

    /* Variables of the formula: open atoms, then open applicability. */
    const auto open_atoms = compute_relevant_atoms(fnn, atom_values);
    std::vector<std::size_t> open_outputs;
    for (std::size_t i = 0; i < num_outputs; ++i) { if (applicable_values[i] == TruthValue::Open) { open_outputs.push_back(i); } }
    std::vector<z3::expr> vars_z3;
    for (const auto atom: open_atoms) { vars_z3.push_back(atoms_z3[atom]); }
    for (const auto output: open_outputs) { vars_z3.push_back(applicable_z3[output]); }
    if (vars_z3.empty()) { return {}; }

    const auto is_selected = [&](const std::vector<bool>& valuation) {
        std::vector<bool> atoms_bool(atoms.size());
        std::vector<bool> applicable(num_outputs);
        for (std::size_t i = 0; i < atoms.size(); ++i) { atoms_bool[i] = atom_values[i] == TruthValue::True; }
        for (std::size_t i = 0; i < num_outputs; ++i) { applicable[i] = applicable_values[i] == TruthValue::True; }
        for (std::size_t i = 0; i < open_atoms.size(); ++i) { atoms_bool[open_atoms[i]] = valuation[i]; }
        for (std::size_t i = 0; i < open_outputs.size(); ++i) { applicable[open_outputs[i]] = valuation[open_atoms.size() + i]; }
        if (not applicable[label_output]) { return false; }
        const auto outputs = fnn.evaluate(atoms_bool);
        for (std::size_t i = 0; i < num_outputs; ++i) {
            if (i == label_output or (interface->_do_applicability_filtering() and not applicable[i])) { continue; }
            if (outputs[label_output] + PLAJA_NN::argMaxPrecision < outputs[i]) { return false; }
        }
        return true;
    };

    /* Truth table of the selection. */
    std::vector<std::vector<bool>> valuations;
    std::vector<bool> selected;
    const auto add_valuation = [&](const z3::model& solution) {
        valuations.emplace_back();
        for (const auto& var: vars_z3) { valuations.back().push_back(solution.eval(var, true).is_true()); }
        selected.push_back(is_selected(valuations.back()));
    };
    bool is_complete = false;
    while (valuations.size() < maxValuations and not is_timeout()) {
        PathExistenceChecker::set_timeout(solver, time_left());
        const auto rlt = solver.check();
        is_complete = rlt == z3::unsat;
        if (rlt != z3::sat) { break; }
        add_valuation(solver.get_model());
        z3::expr_vector other(context);
        for (std::size_t i = 0; i < vars_z3.size(); ++i) { other.push_back(valuations.back()[i] ? !vars_z3[i] : vars_z3[i]); }
        solver.add(z3::mk_or(other));
    }
    if (valuations.empty()) { return {}; }

    /* Certification: the formula is equivalent to the selection by the original FNN. */
    model_z3.add_fnn(collector, 0);
    z3::solver certification(context);
    certification.add(collector.collect_assertions());
    Z3_IN_PLAJA::SMTSolver output_interface(model_z3.share_context());
    model_z3.add_output_interface(output_interface, label, 0);
    const z3::expr selection = applicable_z3[label_output] && z3::mk_and(output_interface.collect_assertions());

    while (not is_timeout()) {

        const auto num_selected = std::count(selected.cbegin(), selected.cend(), true);
        if (is_complete and (num_selected == 0 or num_selected == static_cast<std::ptrdiff_t>(selected.size()))) { return {}; } // Constant.

        FormulaSearch formula_search(valuations, selected);
        if (not formula_search.search(is_timeout)) { return {}; }

        z3::expr_vector literals(context);
        for (const auto literal: formula_search.get_formula()) { literals.push_back(literal % 2 == 0 ? vars_z3[literal / 2] : !vars_z3[literal / 2]); }
        const z3::expr formula = formula_search.is_disjunction() ? z3::mk_or(literals) : z3::mk_and(literals);

        PathExistenceChecker::set_timeout(certification, std::max(1.0, time_left()));
        certification.push();
        certification.add(formula != selection);
        const auto rlt = certification.check();

        if (rlt == z3::unsat) {
            std::set<std::size_t> selection_atoms;
            for (const auto literal: formula_search.get_formula()) { if (literal / 2 < open_atoms.size()) { selection_atoms.insert(open_atoms[literal / 2]); } }
            return selection_atoms;
        }
        if (rlt != z3::sat) { return {}; }

        add_valuation(certification.get_model()); // Counterexample.
        certification.pop();
    }

    return {};
}

bool FnnRefinement::refine(SpuriousnessResult& result, ActionLabel_type label, const StateBase& witness, const StateBase& concretization) const {

    if (atoms.empty()) { return false; }

    const auto& path = result.get_path();
    const StepIndex_type step = result.get_spurious_prefix_length();

    const auto selection_atoms = compute_selection_atoms(path, step, label);
    if (std::none_of(selection_atoms.cbegin(), selection_atoms.cend(), [&](std::size_t atom) { return (atoms[atom]->evaluate_integer(witness) != 0) != (atoms[atom]->evaluate_integer(concretization) != 0); })) {
        PLAJA_LOG("FNN refinement: no separating atom, using the standard refinement.")
        return false;
    }

    ContextualWp contextual_wp(path, *checker);
    std::list<std::unique_ptr<Expression>> predicates;
    std::string predicates_str;
    for (const auto atom: selection_atoms) {
        bool is_constant = false;
        auto simplified = contextual_wp.simplify(*atoms[atom], step, is_constant);
        predicates.push_back(simplified and not is_constant ? std::move(simplified) : atoms[atom]->deepCopy_Exp());
        predicates_str += (predicates_str.empty() ? "" : ", ") + predicates.back()->to_string();
    }

    result.add_refinement_predicates_wp(std::move(predicates), *checker, label);
    if (not result.has_new_predicates()) {
        PLAJA_LOG("FNN refinement: " + predicates_str + " adds no new predicate, using the standard refinement.")
        return false;
    }

    PLAJA_LOG("FNN refinement: " + predicates_str)
    return true;
}
