//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2019) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "model/ast/edge.h"
#include "model/visitor/ast_visitor.h"
#include "model/visitor/ast_visitor_const.h"
#include "model/ast/expression/expression.h"
#include "model/ast/automaton.h"
#include "model/ast/destination.h"

Edge::Edge(const Automaton* automaton):
    id(EDGE::nullEdge)
    , automaton(automaton)
    , location(nullptr)
    , action(nullptr)
    , rateExpression()
    , guardExpression()
    , destinations() {
}

Edge::~Edge() = default;

/* Construction. */

void Edge::reserve(std::size_t dest_cap) { destinations.reserve(dest_cap); }

void Edge::add_destination(std::unique_ptr<Destination>&& dest) { destinations.push_back(std::move(dest)); }

/* Setter. */

void Edge::set_rateExpression(std::unique_ptr<Expression>&& rate_exp) { rateExpression = std::move(rate_exp); }

void Edge::set_guardExpression(std::unique_ptr<Expression>&& guard_exp) { guardExpression = std::move(guard_exp); }

void Edge::set_destinations(std::vector<std::unique_ptr<Destination>>&& destinations_) { destinations = std::move(destinations_); }

/* Getter. */

VariableIndex_type Edge::get_location_index() const {
    PLAJA_ASSERT(automaton)
    return automaton->get_index();
}

/* override */

void Edge::accept(AstVisitor* ast_visitor) { ast_visitor->visit(this); }

void Edge::accept(AstVisitorConst* ast_visitor) const { ast_visitor->visit(this); }
