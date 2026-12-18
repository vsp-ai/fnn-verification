//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2019) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "model/ast/constant_declaration.h"
#include "model/visitor/ast_visitor.h"
#include "model/visitor/ast_visitor_const.h"
#include "model/ast/type/declaration_type.h"
#include "model/ast/expression/expression.h"

ConstantDeclaration::ConstantDeclaration(ConstantIdType id):
    name(PLAJA_UTILS::emptyString)
    , id(id)
    , declarationType()
    , value() {
}

ConstantDeclaration::~ConstantDeclaration() = default;

/* Setter .*/

void ConstantDeclaration::set_declaration_type(std::unique_ptr<DeclarationType>&& decl_type) { declarationType = std::move(decl_type); }

void ConstantDeclaration::set_value(std::unique_ptr<Expression>&& val) { value = std::move(val); }

/* Override. */

void ConstantDeclaration::accept(AstVisitor* ast_visitor) { ast_visitor->visit(this); }

void ConstantDeclaration::accept(AstVisitorConst* ast_visitor) const { ast_visitor->visit(this); }





