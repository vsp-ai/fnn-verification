//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2022) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "model/ast/non_standard/properties.h"
#include "model/visitor/ast_visitor.h"
#include "model/visitor/ast_visitor_const.h"
#include "model/ast/property.h"

Properties::Properties() = default;

Properties::~Properties() = default;

// construction:

void Properties::reserve(std::size_t props_cap) { properties.reserve(props_cap); }

void Properties::add_property(std::unique_ptr<Property>&& property) { properties.push_back(std::move(property)); }

void Properties::add_property(const Property& property) { add_property(property.deepCopy()); }

// setter:

void Properties::set_property(std::unique_ptr<Property>&& property, std::size_t index) {
    PLAJA_ASSERT(index < properties.size())
    properties[index] = std::move(property);
}

//

void Properties::accept(AstVisitor* ast_visitor) { ast_visitor->visit(this); }
void Properties::accept(AstVisitorConst* ast_visitor) const { ast_visitor->visit(this); }
