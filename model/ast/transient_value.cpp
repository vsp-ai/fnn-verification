//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2019) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "model/ast/transient_value.h"
#include "model/visitor/ast_visitor.h"
#include "model/visitor/ast_visitor_const.h"
#include "model/ast/expression/lvalue_expression.h"

TransientValue::TransientValue():
    ref()
    , value() {
}

TransientValue::~TransientValue() = default;

// setter:

void TransientValue::set_ref(std::unique_ptr<LValueExpression>&& ref_) { ref = std::move(ref_); }

void TransientValue::set_value(std::unique_ptr<Expression>&& val) { value = std::move(val); }

//

//

// source is typically just a const view of target, this is valid as transient variables are assigned by transient-variable-free expressions
void TransientValue::evaluate(const StateBase* source, StateBase* target) const {
    PLAJA_ASSERT(target)
    ref->assign(*target, source, value.get());
}

// override:

void TransientValue::accept(AstVisitor* astVisitor) { astVisitor->visit(this); }

void TransientValue::accept(AstVisitorConst* astVisitor) const { astVisitor->visit(this); }



