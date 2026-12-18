//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2020) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include <iostream>
#include "smt/visitor/restrictions_smt_checker.h"
#include "core/exception/not_supported_exception.h"
#include "model/jani_words.h"
#include "core/utils/utils.h"

#include "model/ast/assignment.h"
#include "model/ast/variable_declaration.h"

#include "model/ast/expression/lvalue_expression.h"
#include "model/ast/expression/binary_op_expression.h"
#include "model/ast/expression/unary_op_expression.h"

RestrictionsSMTChecker::RestrictionsSMTChecker() = default;

RestrictionsSMTChecker::~RestrictionsSMTChecker() = default;

void RestrictionsSMTChecker::visit(const Assignment* assignment) {
    if (assignment->get_index() > 0) { throw NotSupportedException(assignment->to_string(), JANI::INDEX); }
    AstVisitorConst::visit(assignment);
}

void RestrictionsSMTChecker::visit(const VariableDeclaration* var_decl) {
    if (var_decl->is_transient()) { throw NotSupportedException(var_decl->to_string(), JANI::TRANSIENT); }
}

void RestrictionsSMTChecker::visit(const BinaryOpExpression* exp) {
    if (exp->get_op() == BinaryOpExpression::LOG) { throw NotSupportedException(exp->to_string(), BinaryOpExpression::binary_op_to_str(BinaryOpExpression::LOG)); }
    AstVisitorConst::visit(exp);
}

void RestrictionsSMTChecker::visit(const UnaryOpExpression* exp) {
    switch (exp->get_op()) {
        case UnaryOpExpression::SGN: throw NotSupportedException(exp->to_string(), UnaryOpExpression::unary_op_to_str(UnaryOpExpression::SGN));
        case UnaryOpExpression::TRC: throw NotSupportedException(exp->to_string(), UnaryOpExpression::unary_op_to_str(UnaryOpExpression::TRC));
        default: break;
    }
    AstVisitorConst::visit(exp);
}
