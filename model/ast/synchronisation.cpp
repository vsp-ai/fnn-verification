//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2019) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "model/ast/synchronisation.h"
#include "model/visitor/ast_visitor.h"
#include "model/visitor/ast_visitor_const.h"

Synchronisation::Synchronisation():
    synchronise()
    , resultAction(PLAJA_UTILS::emptyString)
    , resultActionID(ACTION::silentAction)
    , syncID(SYNCHRONISATION::nonSyncID /*invalid for syncs*/) {
}

Synchronisation::~Synchronisation() = default;

// construction:

void Synchronisation::add_sync(const std::string& sync_action, ActionID_type sync_action_id) { synchronise.emplace_back(sync_action, sync_action_id); }

// override:

void Synchronisation::accept(AstVisitor* ast_visitor) { ast_visitor->visit(this); }

void Synchronisation::accept(AstVisitorConst* ast_visitor) const { ast_visitor->visit(this); }
