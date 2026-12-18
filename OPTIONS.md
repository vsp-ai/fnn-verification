# Options of PA_CEGAR

PA_CEGAR verifies a policy with policy predicate abstraction (PPA) and counterexample-guided refinement. Each
iteration has these steps, and each step has one option:

| Step | Option |
|---|---|
| 1. Search the abstract state space for a path to an unsafe state | `--heuristic` |
| 2. Compute the successors of an abstract state | `--expansion` |
| 3. Answer the queries with the policy (used in steps 2 and 4) | `--policy-solver` |
| 4. Check whether the abstract path exists in the concrete model | `--concretization` |
| 5. If not, add predicates and carry them back along the path | `--weakest-precondition`, `--policy-refinement` |

The value of each option is a class with its parameters, in quotes:

```
--policy-solver "pb(incremental=label, state=onehot)"
--policy-refinement "split(vars=all, at=bs)"
--weakest-precondition "standard()"
```

`--config` gives every step the classes of a version (default: `dev`). A step option replaces the class of that step.
Parameters that are not given keep the value of the version if the class has them, and otherwise their default.
Examples:

```
./PlaJA --engine PA_CEGAR --model-file model.jani --policy "fnn(file=policy.json)"
./PlaJA --engine PA_CEGAR --model-file model.jani --policy "fnn(file=policy.json)" --policy-solver "smt()"
./PlaJA --engine PA_CEGAR --model-file model.jani --policy "nn(file=policy.nnet)" --policy-solver "marabou(solver=reluplex, lp=native)"
./PlaJA --engine PA_CEGAR --model-file model.jani --policy "fnn(file=policy.json)" --policy-refinement "split(vars=ws-max-abs, at=near-witness)"
./PlaJA --engine PA_CEGAR --model-file model.jani --policy "fnn(file=policy.json)" --weakest-precondition "contextual()" --policy-refinement "interpolation()"
```

`./PlaJA --help --engine PA_CEGAR` lists the classes and parameters. The other options of PA_CEGAR (limits, output,
initial predicates) are single options and are listed there too.

## Versions (`--config`)

| Step | `socs26` | `icaps27` | `dev` |
|---|---|---|---|
| `--heuristic` | `hamming()` | `hamming()` | `hamming()` |
| `--expansion` | `per_state(app_cache=false)` | `per_state(app_cache=true)` | `per_branch(app_cache=true)` |
| `--policy-solver` | smt() for FNNs, marabou() for NNs | smt() for FNNs, marabou() for NNs | smt() for FNNs, marabou() for NNs |
| `--concretization` | `witness(state_aware=true)` | `witness(state_aware=true)` | `solver(state_aware=true)` |
| `--weakest-precondition` | `standard()` | `standard()` | `standard()` |
| `--policy-refinement` | `split(vars=all, at=bs, entailed=first)` | `split(vars=all, at=bs, entailed=first)` | `split(vars=all, at=bs, entailed=first)` |

## 1. Heuristic (`--heuristic`)

| Class | What it does |
|---|---|
| `hamming()` | Expands first the abstract states with the smallest Hamming distance to the unsafe states. |
| `none()` | No heuristic: breadth-first search. |
| `constant()` | The same heuristic value for every state. |
| `pa()` | Heuristic from a smaller predicate abstraction (see `--max-num-preds-heu`). |

## 2. Expansion (`--expansion`)

| Class | What it does |
|---|---|
| `per_state(...)` | The solver checks each complete successor state. As in the ICAPS27 version. |
| `per_branch(...)` | The solver checks each predicate value on its own, and drops impossible values with all states that contain them. Same states, much faster on models with many related predicates. |

| Parameter | Values (default) | What it does |
|---|---|---|
| `app_cache` | `true`, `false` (`true`) | Caches the applicability tests of operators per iteration. |
| `invariants` | `true`, `false` (`false`) | Adds the invariants of the property (key `invariants`) to every Z3 and PB query, after proving that they are inductive. |

## 3. Policy solver (`--policy-solver`)

| Class | Policy | Solver |
|---|---|---|
| `smt()` | FNN | Z3 |
| `milp()` | FNN | Gurobi |
| `pb(...)` | FNN | RoundingSat, if PlaJA is built with it |
| `marabou(...)` | NN | Marabou |

| Parameter of `pb` | Values (default) | What it does |
|---|---|---|
| `incremental` | `off`, `label`, `operator` (`label`) | `off`: a new solver for each query; `label`, `operator`: one solver per label or operator, kept between queries. |
| `state` | `onehot`, `binary`, `thermometer` (`onehot`) | Encoding of an integer variable x: `[x = v]`, the bits of `x - lb`, or `[x >= v]`. |

| Parameter of `marabou` | Values (default) | What it does |
|---|---|---|
| `solver` | `soi`, `reluplex`, `milp` (`soi`) | Solver inside Marabou. |
| `tightening` | `none`, `lp`, `lp-inc`, `mip`, `mip-inc` (`none`) | Bound tightening of the NN at the start (all but `none` need Gurobi). |
| `lp` | `gurobi`, `native` (`gurobi`) | LP solver of Marabou. `native` needs no Gurobi license, with `solver=reluplex`. |

## 4. Concretization (`--concretization`)

| Class | What it does |
|---|---|
| `witness(...)` | The policy is checked on the concrete states found for the path. |
| `solver(...)` | A solver also looks for a concrete path on which the policy selects the actions of the path, and refines at the longest prefix. |

| Parameter | Values (default) | What it does |
|---|---|---|
| `state_aware` | `true`, `false` (`true`) | The concrete states must stay in the abstract states of the path. |

A path can be spurious at a step for five reasons: the concrete state leaves its abstract state (only with
`state_aware=true`), the guard of the operator is false, the state is terminal, the last state is not unsafe, or the
policy selects another action. The first four add fixed predicates (the violated predicates, the guard, "not terminal",
the unsafe condition). Only the last one is refined by `--policy-refinement`.

## 5a. Weakest precondition (`--weakest-precondition`)

| Class | What it does |
|---|---|
| `standard()` | Adds the weakest preconditions of the new predicates along the path. |
| `contextual()` | As `standard()`, but simplifies each weakest precondition with the variable values that are fixed in the abstract states of the path. Needs `state_aware=true`, `interpolation()` or `fnn()`. |
| `off()` | Adds the new predicates only at their step. |

## 5b. Policy refinement (`--policy-refinement`)

Used where the policy does not select the action of the path. The witness is a state of the same abstract state in
which the policy selects the action.

| Class | What it does |
|---|---|
| `split(...)` | Splits the domains of policy input variables (`x <= c`). |
| `interpolation()` | Learns one linear inequality that holds in the states reachable along the path and not where the policy selects the action. If there is none, `split()` with its defaults. |
| `fnn()` | Uses the conditions the FNN tests on its inputs that separate the witness from the path state. If there are none, `split()` with its defaults. |

| Parameter of `split` | Values (default) | What it does |
|---|---|---|
| `vars` | `all`, `ws-all`, `ws-max-abs`, `ws-max-rel`, `ws-min-abs`, `ws-min-rel`, `ws-var-sel`, `ws-sensitive`, `ws-search-smt`, `ws-search-smt-c`, `ws-search-smt-pa`, `ws-random`, `ws-random-one`, `ws-interval`, `concretization-exclusion`, `interval-exclusion` (`all`) | Which variables get a new predicate. `all`: every input of the policy. `ws-*`: chosen with the witness, e.g. `ws-max-abs` takes the variable where the witness and the path state differ most. |
| `at` | `bs`, `middle`, `near-witness`, `near-concretization`, `random`, `var-sel-eps`, `global-split-ws`, `global-split-pa-state`, `ws-search` (`bs`) | Where `c` goes. `bs`: the middle of the remaining interval that is not split yet. `near-witness`: between the values of the path state and the witness, near the witness. |
| `entailed` | `first`, `both`, `none` (`first`) | Values entailed along the path (`x <= v`, `x >= v`): `first` adds them first and splits only if none is new, `both` adds both, `none` only splits. |

## Fixed settings

These were options. All versions use the same value, so they are fixed (`PLAJA_FIXED` in
`engines/verification/pa_options.h` and `core/option_parser/plaja_options.h`):

| Former option | Value |
|---|---|
| `--incremental-search` | `true`: the search space is reused between iterations |
| `--search-per-start` | `false`: one search for all start states |
| `--predicate-relations` | `true`: implications between predicates are used |
| `--predicate-entailments` | `true`: predicate values entailed by the operator need no solver call |
| `--check-for-pa-terminal-states` | `true`: terminal abstract states are dropped |
| `--set-pa-goal-objective-terminal` | `false` |

## Former options

| Former option | Now |
|---|---|
| `--heuristic-search X` | `--heuristic "X()"` |
| `--query-per-branch true/false` | `--expansion "per_branch()"` / `"per_state()"` |
| `--pa-app-cache X` | `--expansion "per_state(app_cache=X)"` |
| `--state-invariants true` | `--expansion "...(invariants=true)"` |
| `--fnn-sat smt` | `--policy-solver "smt()"` |
| `--fnn-sat milp` | `--policy-solver "milp()"` |
| `--fnn-sat pseudo_boolean` | `--policy-solver "pb(...)"` |
| `--use-incremental-pb`, `--incremental-pb-granularity` | `pb(incremental=...)` |
| `--pb-int-encoding X` | `pb(state=X)` |
| `--marabou-solver X`, `--nn-tightening Y` | `--policy-solver "marabou(solver=X, tightening=Y)"` |
| `--marabou-options "--lp-solver native"` | `marabou(lp=native)` (`--marabou-options` still exists for other Marabou options) |
| `--check-policy-spuriousness false/true` | `--concretization "witness()"` / `"solver()"` |
| `--pa-state-aware X` | `--concretization "...(state_aware=X)"` |
| `--compute-wp true/false` | `--weakest-precondition "standard()"` / `"off()"` |
| `--contextual-wp true` | `--weakest-precondition "contextual()"` |
| `--policy-interpolation true` | `--policy-refinement "interpolation()"` |
| `--fnn-wp true` | `--policy-refinement "fnn()"` |
| `--selection-refinement X` | `--policy-refinement "split(vars=X)"` |
| `--split-point X` | `--policy-refinement "split(at=X)"` |
| `--entailment-mode entailment-only/use-entailment/none` | `split(entailed=first/both/none)` |

## In the code

Each option is read by the classes of its step: `engines/verification/heuristic/` (search),
`engines/verification/successor_generation/` and `base/expansion_pa_base.cpp` (expansion),
`engines/verification/checkers/` (policy solver), `engines/verification/cegar/spuriousness_checker.cpp`
(concretization), `engines/verification/cegar/predicates_structure.cpp` and `contextual_wp.cpp` (weakest precondition), and
`engines/verification/cegar/policy_refinement/` (policy refinement: `PolicyRefinement` with the subclass
`SplitRefinement`, `InterpolationRefinement` and `FnnRefinement`). `engines/verification/pa_modules.cpp` translates the options into the
internal settings of these classes.
