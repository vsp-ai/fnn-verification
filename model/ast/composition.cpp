//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2019) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "model/ast/composition.h"
#include "model/visitor/ast_visitor.h"
#include "model/visitor/ast_visitor_const.h"
#include "model/ast/composition_element.h"
#include "model/ast/synchronisation.h"

Composition::Composition() = default;

Composition::~Composition() = default;

// construction:

void Composition::reserve(std::size_t elements_cap, std::size_t syncs_cap) {
    elements.reserve(elements_cap);
    syncs.reserve(syncs_cap);
}

void Composition::add_element(std::unique_ptr<CompositionElement>&& element) {
    elements.push_back(std::move(element));
}

void Composition::add_synchronisation(std::unique_ptr<Synchronisation>&& sync) {
    syncs.push_back(std::move(sync));
}

// override:

void Composition::accept(AstVisitor* ast_visitor) { ast_visitor->visit(this); }

void Composition::accept(AstVisitorConst* ast_visitor) const { ast_visitor->visit(this); }
