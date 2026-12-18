//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2019) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "model/ast/location.h"
#include "model/visitor/ast_visitor.h"
#include "model/visitor/ast_visitor_const.h"
#include "model/ast/expression/expression.h"
#include "model/ast/transient_value.h"

Location::Location():
    name(PLAJA_UTILS::emptyString)
    , locationValue(AUTOMATON::invalidLocation)
    , timeProgressCondition()
    , transientValues() {
}

Location::~Location() = default;

/* construction */

void Location::reserve(std::size_t tval_cap) { transientValues.reserve(tval_cap); }

void Location::add_transient_value(std::unique_ptr<TransientValue>&& trans_val) { transientValues.push_back(std::move(trans_val)); }

/* setter */

void Location::set_timeProgressExpression(std::unique_ptr<Expression>&& exp) { timeProgressCondition = std::move(exp); }

/* override */

void Location::accept(AstVisitor* ast_visitor) { ast_visitor->visit(this); }

void Location::accept(AstVisitorConst* ast_visitor) const { ast_visitor->visit(this); }






