//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2019) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "model/ast/automaton.h"
#include "include/ct_config_const.h"
#include "model/visitor/ast_visitor.h"
#include "model/visitor/ast_visitor_const.h"
#include "model/ast/edge.h"
#include "model/ast/expression/expression.h"
#include "model/ast/location.h"
#include "model/ast/variable_declaration.h"

Automaton::Automaton():
    name(PLAJA_UTILS::emptyString)
    , automatonIndex(AUTOMATON::invalid)
    , variables()
    , restrictInitialExpression()
    , locations()
    , initialLocations()
    , edges() {
}

Automaton::~Automaton() = default;

/* construction */

void Automaton::reserve(std::size_t vars_cap, std::size_t locs_cap, std::size_t init_locs_cap, std::size_t edges_cap) {
    variables.reserve(vars_cap);
    locations.reserve(locs_cap);
    initialLocations.reserve(init_locs_cap);
    edges.reserve(edges_cap);
}

void Automaton::add_variable(std::unique_ptr<VariableDeclaration>&& var) { variables.push_back(std::move(var)); }

void Automaton::add_location(std::unique_ptr<Location>&& loc) { locations.push_back(std::move(loc)); }

void Automaton::add_initialLocation(PLAJA::integer init_loc) {
    PLAJA_ASSERT(0 <= init_loc && init_loc < locations.size())
    initialLocations.push_back(init_loc);
}

void Automaton::add_edge(std::unique_ptr<Edge>&& edge) {
    PLAJA_ASSERT(0 <= edge->get_location_value() and edge->get_location_value() < locations.size())
    edges.push_back(std::move(edge));
}

/* setter */

void Automaton::set_restrictInitialExpression(std::unique_ptr<Expression>&& restrict_init_exp) { restrictInitialExpression = std::move(restrict_init_exp); }

void Automaton::set_edges(std::vector<std::unique_ptr<Edge>>&& edges_) { edges = std::move(edges_); }

/* auxiliaries */

const Location* Automaton::get_location_by_name(const std::string& location_name) const {
    for (const auto& location: locations) { if (location->get_name() == location_name) { return location.get(); } }
    return nullptr;
}

/**/

std::unique_ptr<VariableDeclaration> Automaton::remove_variable(std::size_t index) {
    PLAJA_ASSERT(get_variable(index))
    auto it = variables.begin() + PLAJA_UTILS::cast_numeric<long>(index);
    PLAJA_ASSERT(it->get() == get_variable(index))
    std::unique_ptr<VariableDeclaration> var_removed = std::move(*it);
    variables.erase(it);
    return var_removed;
}

/* override */

void Automaton::accept(AstVisitor* ast_visitor) { ast_visitor->visit(this); }

void Automaton::accept(AstVisitorConst* ast_visitor) const { ast_visitor->visit(this); }






