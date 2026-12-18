//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2019) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#ifndef PLAJA_ASSERTIONS_H
#define PLAJA_ASSERTIONS_H

#include <cassert>
#include <cstdlib>
#include <limits>
#include "core/utils/default_constructors.h"

//#define NDEBUG // no debugging assertions, set via cmake for release mode

// General assertion, e.g., for invariants, preconditions ...
#define MAYBE_UNUSED(var) static_cast<void>(var);
#define PLAJA_ASSERT(expr) assert(expr);
#define PLAJA_ASSERT_EXPECT(expr) assert(expr); /** Intended for assertions set due to intended behavior (e.g., implicit invariance) not due to hard assumptions of the asserted code fragment. */
#define PLAJA_STATIC_ASSERT(expr) static_assert(expr);
#define PLAJA_ABORT_IF(condition) if (condition) { abort(); }
#define PLAJA_ABORT_IF_CONST(condition) if constexpr(condition) { abort(); }

// Abort, e.g., to prevent non-void function compilation Werror in release mode.
#ifdef NDEBUG
// Some syntactic sugar for debugging dependent behavior:
#define FIELD_IF_DEBUG(FIELD)
#define FCT_IF_DEBUG(FCT)
#define STMT_IF_DEBUG(STMT)
#define CONSTRUCT_IF_DEBUG(CONSTRUCT)
#else
// Some syntactic sugar for debugging dependent behavior:
#define FIELD_IF_DEBUG(FIELD) FIELD
#define FCT_IF_DEBUG(FCT) FCT
#define STMT_IF_DEBUG(STMT) STMT
#define CONSTRUCT_IF_DEBUG(CONSTRUCT) ,CONSTRUCT
#endif
//
#define PLAJA_ABORT PLAJA_ABORT_IF_CONST(true)

// Legacy general assertion, now assertion to emphasise assumption about the JANI input.
#define JANI_ASSERT(expr) assert(expr);

#endif //PLAJA_ASSERTIONS_H
