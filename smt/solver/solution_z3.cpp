//
// This file is part of the PlaJA code base.
// Copyright (c) (2019 - 2023) Marcel Vinzent.
// See README.md in the top-level directory for licensing information.
//

#include "smt/solver/solution_z3.h"
#include "model/ast/expression/expression.h"
#include "model/ast/expression/expression_utils.h"
#include "smt/context_z3.h"
#include "smt/solver/smt_solver_z3.h"

Z3_IN_PLAJA::Solution::Solution(const Z3_IN_PLAJA::SMTSolver& solver):
    solver(&solver)
    , modelZ3(solver.get_model()) {}

Z3_IN_PLAJA::Solution::~Solution() = default;

/* */

