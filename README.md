# PlaJA

Repository of the ***PlaJA*** (*Planning in JANI*) code base.

This is a copy of the [original PlaJA code base](https://gitlab.cs.uni-saarland.de/fai/code/plaja),
reduced to what is needed to verify and evaluate FNN and NN policies.

## Input 

Models are to be provided in the automata-based input langauge [JANI](https://jani-spec.org).\
Neural networks (where applicable) are to be provided in [NNet](https://github.com/sisl/nnet) format,
formularized neural networks (FNNs) in the JSON format read by the [FNN parser](policies/fnn).\
The interface between a JANI model and a policy is a top-level field of the model,
```
"policy": {"inputs": ["x", "automaton.y"], "labels": ["a", "b"]}
```
where `inputs` are the variables fed to the policy, in order (`automaton.variable` for a local variable), and
`labels` the actions of the policy outputs, in order.
[tools/convert_benchmarks.py](tools/convert_benchmarks.py) moves the interface and property files of a benchmark instance into its model.
Benchmarks in this format: [fnn-benchmarks](https://github.com/vsp-ai/fnn-benchmarks), see [Branches](#branches) for the branch to use;
the older format on its `master` branch is converted with this script.

## Branches

Each PlaJA branch has a matching branch of the benchmarks repository.

| PlaJA | Benchmarks | Content |
|---|---|---|
| `SOCS26-fnn-verification` | `socs26` | Version of the SOCS26 paper: verification of FNN policies. |
| `ICAPS27-effective-fnn-verification` | `icaps27` | SOCS26 plus the ICAPS27 work: PB encoding with quantized integer outputs, applicability cache, code cleanup. The regression tests use the FNN policies of `socs26`. |
| `dev-pred-refinement` | `dev-new-instances`, or `icaps27` | Development on top of ICAPS27: predicate refinement options (`--state-invariants`, `--contextual-wp`, `--policy-interpolation`, `--fnn-wp`, `--query-per-branch`). |


## Reference results

A few runs of the ICAPS27 experiments (`fnn-pipeline`, run `fnn-a12`, cluster, 12 h and 16 GB per run): one instance
per domain, its best selected FNN (12-bit integer outputs) with `pb-inc` and
`--pa-app-cache true`, and its best NN with Marabou. Config: the engines of `tests/regression/run.py`.

| Config | Policy | Outcome | Time (s) |
|---|---|---|---|
| pb-inc | [beluga_5_2_2/fnn/fnn-nn-32_32-s2020-onehot-128-ce.json](https://github.com/vsp-ai/fnn-benchmarks/blob/ca40e8f/beluga_5_2_2/fnn/fnn-nn-32_32-s2020-onehot-128-ce.json) | unsafe | 103 |
| marabou | [beluga_5_2_2/nn-64_64.nnet](https://github.com/vsp-ai/fnn-benchmarks/blob/ca40e8f/beluga_5_2_2/nn-64_64.nnet) | timeout | – |
| pb-inc | [blocksworld_ci_5_4/fnn/fnn-nn-32_32-s2020-onehot-32-ce.json](https://github.com/vsp-ai/fnn-benchmarks/blob/ca40e8f/blocksworld_ci_5_4/fnn/fnn-nn-32_32-s2020-onehot-32-ce.json) | unsafe | 1638 |
| marabou | [blocksworld_ci_5_4/nn-32_32.nnet](https://github.com/vsp-ai/fnn-benchmarks/blob/ca40e8f/blocksworld_ci_5_4/nn-32_32.nnet) | safe | 1434 |
| pb-inc | [transport_10_8/fnn/fnn-Transport-s2026-onehot-32-ce.json](https://github.com/vsp-ai/fnn-benchmarks/blob/ca40e8f/transport_10_8/fnn/fnn-Transport-s2026-onehot-32-ce.json) | safe | 747 |
| marabou | [transport_10_8/cls-nn-32_32-s1998-lr0.001.nnet](https://github.com/vsp-ai/fnn-benchmarks/blob/ca40e8f/transport_10_8/cls-nn-32_32-s1998-lr0.001.nnet) | safe | 26859 |
| pb-inc | [owl_icy-fixed_nop_10_8/fnn/fnn-nn-32_32-s2026-predicates-128-mse.json](https://github.com/vsp-ai/fnn-benchmarks/blob/ca40e8f/owl_icy-fixed_nop_10_8/fnn/fnn-nn-32_32-s2026-predicates-128-mse.json) | unsafe | 2807 |
| marabou | [owl_icy-fixed_nop_10_8/nn-32_32.nnet](https://github.com/vsp-ai/fnn-benchmarks/blob/ca40e8f/owl_icy-fixed_nop_10_8/nn-32_32.nnet) | timeout | – |
| pb-inc | [twl_icy-fixed_park_10_8/fnn/fnn-nn-32_32-s2026-predicates-64-kl5.json](https://github.com/vsp-ai/fnn-benchmarks/blob/ca40e8f/twl_icy-fixed_park_10_8/fnn/fnn-nn-32_32-s2026-predicates-64-kl5.json) | safe | 3481 |
| marabou | [twl_icy-fixed_park_10_8/nn-64_64.nnet](https://github.com/vsp-ai/fnn-benchmarks/blob/ca40e8f/twl_icy-fixed_park_10_8/nn-64_64.nnet) | timeout | – |

## Dependencies

PlaJA uses the [nlohmann JSON library](https://github.com/nlohmann/json) for parsing JANI inputs.\
The [predicate abstraction module](engines/verification) (and other SMT modules) depend on
[Z3](https://github.com/Z3Prover/z3) and 
a [modified version](https://gitlab.cs.uni-saarland.de/vinzent/MarabouPublic.git) of [Marabou](https://github.com/NeuralNetworkVerification/Marabou).\
Marabou depends on [Boost](https://www.boost.org) & [CxxTest](https://github.com/CxxTest/cxxtest),
[OpenBLAS](https://www.openblas.net) & [Gurobi](https://www.gurobi.com).
Gurobi is also used for FNN verification with `--fnn-sat milp`. Its library is always needed to build and start PlaJA, a license
only for `--fnn-sat milp` and for Marabou, unless Marabou runs with `--marabou-solver reluplex --marabou-options "--lp-solver native"`.\
FNN verification with `--fnn-sat pseudo_boolean` uses RoundingSat with the IPASIR-PB interface (not public yet).

PlaJA has been successfully build & run with the following versions of the dependencies listed above (on Linux and MacOS):
- nlohmann JSON library version [3.11.2](https://github.com/nlohmann/json/tree/v3.11.2)
- Z3 version [4.8.12](https://github.com/Z3Prover/z3/tree/z3-4.8.12) 
commit [3a402ca2c14c3891d24658318406f80ce59b719f](https://github.com/Z3Prover/z3/tree/3a402ca2c14c3891d24658318406f80ce59b719f)
(July 13, 2021)
- Boost version [1.81.0](https://sourceforge.net/projects/boost/files/boost/1.81.0/boost_1_81_0.tar.gz) on Linux and on MacOS.
- OpenBlas version [0.3.19](https://github.com/xianyi/OpenBLAS/releases/download/v0.3.19/OpenBLAS-0.3.19.tar.gz).
- Gurobi version [12.0.0](https://www.gurobi.com/downloads/gurobi-optimizer-eula/).
- CxxTest version [4.4](https://github.com/CxxTest/cxxtest/tree/4.4) commit [191adddb3876ab389c0c856e1c03874bf70f8ee4](https://github.com/CxxTest/cxxtest/tree/191adddb3876ab389c0c856e1c03874bf70f8ee4) (June 4, 2014).

## Building

The code base is built using [CMake](https://cmake.org).
See [CMakeLists.txt](CMakeLists.txt) and [DependenciesConfig.cmake](DependenciesConfig.cmake) for configuration.
A typical build is
```
mkdir -p build && cd build && cmake -DCMAKE_BUILD_TYPE=Release .. && make PlaJA
```
The [Dockerfile](Dockerfile) provides an image with the dependencies (except Gurobi), expected in `/workspace/dependencies`.
With Gurobi in `../.cache/gurobi` and RoundingSat in `../.cache/roundingsat`, a build in Docker is
```
docker run --rm -u $(id -u):$(id -g) -v "$PWD:$PWD" -w "$PWD" \
  -v "$PWD/../.cache/gurobi:/workspace/dependencies/gurobi:ro" \
  -v "$PWD/../.cache/roundingsat:/workspace/dependencies/roundingsat:ro" faisaarlab/fnn2026-deps:v1 \
  sh -c "cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_PB_CONSTRAINTS=ON && make -C build -j4 PlaJA"
```

| CMake option | Default | Meaning |
|---|---|---|
| `BUILD_PB_CONSTRAINTS` | `OFF` | support `--fnn-sat pseudo_boolean`; needs RoundingSat |
| `ROUNDINGSAT_DIR`, `ROUNDINGSAT_BUILD_DIR` | `/workspace/dependencies/roundingsat`, its `build` | source folder, and folder with `librsipasir.so` |
| `BUILD_TESTS` | `OFF` | build the PB unit tests (`make pb_formula_test pb_ipasir_test && ctest`) |

## Testing

```
python3 tests/regression/run.py --plaja build/PlaJA --bench ../benchmarks --quick
```
runs PlaJA on the benchmarks and compares all statistics with the saved results. Without `--quick` it runs all cases
(about 20 minutes). Cases that need a Gurobi license or PB are skipped if these are missing.

The cmake infrastructure has been successfully tested on Linux and MacOS.


## Running

After building, the ***PlaJA*** executable is in the `build` folder.

To see basic commandline options you can run
```
./PlaJA --help
```
If you **additionally** set the engine option then commandline options specific to that engine will be provided.
For instance,
```
./PlaJA --help --engine PA_CEGAR
```
will additionally output the commandline options specific to the PA_CEGAR engine.

PlaJA provides two engines: `PA_CEGAR` verifies the safety of a policy (NN or FNN) by predicate abstraction
with counterexample-guided refinement, and `POLICY_EVALUATION` simulates a policy (NN, FNN or a built-in expert policy).
For instance,
```
./PlaJA --model-file model.jani --engine PA_CEGAR --fnn policy.json
```
runs PA_CEGAR for each property of the model, and `--prop 1` picks the property with index 1.

`--fnn-sat` sets the solver for FNNs: `smt` (Z3), `milp` (Gurobi) or `pseudo_boolean` (RoundingSat). For the last one,
`--use-incremental-pb true` keeps one solver between the queries instead of starting a new one for each. NNs are verified with Marabou.

`--stats-file <file>` appends the main statistics of each run to a CSV file; with `--stats-verbose` it writes all statistics.


## Layout

- [core](core): search engine base and factory, configuration, states, options, statistics, timer, exceptions and utilities.
- [model](model): JANI parser, AST, visitors, and model, property and synchronisation information.
- [successor_generation](successor_generation): explicit successor generation.
- [policies](policies): policy interface, NN, FNN and expert policies; no solver needed.
- [smt](smt): Z3 layer, with encodings of the model and FNNs; [smt/base](smt/base) and the base solution enumerators are solver-agnostic, Marabou builds on the former.
- [marabou](marabou): Marabou layer.
- [pseudo_boolean](pseudo_boolean): pseudo-Boolean formulas and the RoundingSat solver.
- [milp](milp): Z3 queries translated to Gurobi.
- [engines](engines): start-state enumeration, policy evaluation (`POLICY_EVALUATION`) and predicate abstraction (`PA_CEGAR`) with its NN and FNN checkers.
- [include](include): compile-time configuration and Marabou headers.
- [tests](tests): regression suite and PB unit tests.
- [tools](tools): conversion of benchmark instances to the format above.


## References & Credits

PlaJA implements a basic search engine infrastructure adapting an [extract](core/REFERENCES.md) of a [stripped Fast Downward code base](https://gitlab.cs.uni-saarland.de/fai/teaching/FD-Stripped.git) (non-public).

The [successor generation](successor_generation) has been designed under the impression of [PRISM](https://github.com/prismmodelchecker/prism).

PlaJA contains a reimplementation of Marabou's [neural network parsing functionality](policies/nn/neural_network.cpp).\
Moreover, for customization purposes, PlaJA also adapts Marabou's [input query generation](marabou/nn_in_marabou.cpp).

Some [auxiliary classes](core/utils/fd_imports) are plain [Fast Downward](https://github.com/aibasel/downward) imports,
while other adapt from similar routines [Fast Downward](core/utils/priority_queue.h) and [Marabou](core/utils/floating_utils.h).

For further notes see the reference files in the respective directories.


## LICENSE

PlaJA is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version.

PlaJA is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <http://www.gnu.org/licenses/>.

