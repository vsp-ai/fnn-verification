//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2019) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "model/ast/composition_element.h"

#include <utility>
#include "model/visitor/ast_visitor.h"
#include "model/visitor/ast_visitor_const.h"

CompositionElement::CompositionElement(std::string element_automaton):
    elementAutomaton(std::move(element_automaton)) {
}

CompositionElement::~CompositionElement() = default;

// override:

void CompositionElement::accept(AstVisitor* ast_visitor) { ast_visitor->visit(this); }

void CompositionElement::accept(AstVisitorConst* ast_visitor) const { ast_visitor->visit(this); }







