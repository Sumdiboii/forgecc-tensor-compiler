<p align="center">
  <img src="https://readme-typing-svg.demolab.com?font=Fira+Code&size=22&pause=1000&color=4F8CC9&center=true&vCenter=true&width=720&lines=Build+a+Tensor+Compiler+in+C%2B%2B20;Parse.+Optimize.+Lower.+Execute.;From+Tensor+Expressions+to+Native+CPU+Code" alt="ForgeCC typing introduction" />
</p>


<h1 align="center">⚒️ ForgeCC</h1>

<p align="center">
  A small, ahead-of-time tensor expression compiler that turns a custom source language into native C++20 CPU executables.
</p>

<p align="center">
  <a href="https://github.com/Sumdiboii/forgecc-tensor-compiler/actions/workflows/ci.yml">
    <img src="https://github.com/Sumdiboii/forgecc-tensor-compiler/actions/workflows/ci.yml/badge.svg" alt="CI" />
  </a>
  <img src="https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white" alt="C++20" />
  <img src="https://img.shields.io/badge/build-CMake-064F8C?logo=cmake&logoColor=white" alt="CMake" />
  <img src="https://img.shields.io/badge/platform-Linux-333333?logo=linux&logoColor=white" alt="Linux" />
</p>

---

## 📚 Table of Contents

- [Project Overview](#-project-overview)
- [Key Capabilities](#-key-capabilities)
- [Compiler Architecture](#-compiler-architecture)
- [Language and Functional Requirements](#-language-and-functional-requirements)
- [Quick Start](#-quick-start)
  - [Requirements](#requirements)
  - [Configure, build, and test](#configure-build-and-test)
  - [Compile and execute a program](#compile-and-execute-a-program)
- [Project Modules and Internal Design](#-project-modules-and-internal-design)
- [Development Roadmap](#-development-roadmap)
- [Correctness and Testing](#-correctness-and-testing)
- [Performance Engineering and Benchmark Results](#-performance-engineering-and-benchmark-results)
- [Technology Stack](#-technology-stack)
- [Design Decisions and Trade-offs](#-design-decisions-and-trade-offs)
- [Current Scope and Limitations](#-current-scope-and-limitations)
- [Future Directions](#-future-directions)

## 🎯 Project Overview

ForgeCC is a portfolio-scale compiler project for exploring how tensor programs move from source text to executable CPU code. A program such as `out = relu(matmul(A, B) + bias)` is lexed, parsed into an AST, checked for identifiers and shapes, lowered into a computation graph, optimized, converted into explicit loop-oriented IR, emitted as C++, compiled with the system C++ compiler, and executed.

That makes ForgeCC different from a conventional tensor library. A library provides prewritten operations over runtime tensors; ForgeCC compiles a small tensor language and exposes the intermediate representations, analyses, transformations, and backend boundaries involved in producing native code. The implementation is intentionally small enough to inspect while still covering compiler frontend, IR, optimization, systems integration, correctness testing, and performance measurement.

## 🧩 Key Capabilities

- Custom `.fcc` tensor language with declarations, assignments, calls, parentheses, and binary arithmetic expressions.
- C++20 lexer, recursive-descent parser, AST, source locations, and diagnostics.
- Semantic analysis for `f32` tensors, identifier resolution, operation arity, and tensor-shape inference.
- Computation Graph IR with values, producers, consumers, graph inputs, outputs, validation, dumps, and topological traversal.
- Graph optimization infrastructure with dead-code elimination and common-subexpression elimination.
- Loop-oriented IR for loops, tensor indexing, arithmetic, unary ReLU, stores, and tiled matrix multiplication.
- Graph-to-loop lowering with deterministic value-to-tensor mappings.
- Memory liveness analysis and deterministic intermediate-buffer planning with reuse checks.
- Native C++20 emission, standalone executable wrapping, safe Linux compiler invocation, and direct executable execution.
- Independent numerical correctness tests, end-to-end examples, CPU benchmarks, CSV samples, and Markdown performance reports.
- Opt-in tiled matrix multiplication with configurable tile sizes 8, 16, and 32.

## 🏗️ Compiler Architecture

```mermaid
flowchart LR
    S[.fcc source] --> L[Lexer]
    L --> P[Parser / AST]
    P --> A[Semantic analysis]
    A --> G[Computation Graph IR]
    G --> O[DCE / CSE optimization]
    O --> LR[Loop IR lowering]
    LR --> C[Standalone C++ generation]
    C --> N[NativeCompiler]
    N --> X[NativeExecutor]
    X --> E[CPU executable output]

    G -. optional analysis .-> M[Liveness / memory planning]
```

The active driver pipeline is:

| Stage              | Responsibility                                                                                            | Relevant module                                                                                                                                                          |
| ------------------ | --------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------ |
| Source input       | Reads the complete `.fcc` file and retains its path and contents.                                         | [`src/cli/source_file.cpp`](src/cli/source_file.cpp), [`include/forgecc/driver/compiler.hpp`](include/forgecc/driver/compiler.hpp)                                       |
| Lexing             | Converts identifiers, literals, punctuation, operators, and EOF into tokens.                              | [`include/forgecc/frontend/lexer.hpp`](include/forgecc/frontend/lexer.hpp)                                                                                               |
| Parsing            | Builds expressions, assignments, declarations, and complete programs.                                     | [`include/forgecc/frontend/parser.hpp`](include/forgecc/frontend/parser.hpp), [`include/forgecc/frontend/ast.hpp`](include/forgecc/frontend/ast.hpp)                     |
| Semantic analysis  | Registers tensors, resolves identifiers, validates operations, and infers shapes.                         | [`include/forgecc/frontend/semantic_analyzer.hpp`](include/forgecc/frontend/semantic_analyzer.hpp), [`include/forgecc/semantic/`](include/forgecc/semantic/)             |
| Graph construction | Converts the AST into values and operation nodes while preserving dependencies.                           | [`include/forgecc/lowering/lowerer.hpp`](include/forgecc/lowering/lowerer.hpp), [`src/lowering/lowerer.cpp`](src/lowering/lowerer.cpp)                                   |
| Graph optimization | Runs validated optimization passes, currently DCE and CSE.                                                | [`include/forgecc/optimizer/pass_manager.hpp`](include/forgecc/optimizer/pass_manager.hpp), [`include/forgecc/optimizer/`](include/forgecc/optimizer/)                   |
| Loop lowering      | Produces explicit loop IR in dependency order; supports baseline and opt-in tiled matmul.                 | [`include/forgecc/lowering/loop_lowerer.hpp`](include/forgecc/lowering/loop_lowerer.hpp), [`include/forgecc/lowering/loop_ir.hpp`](include/forgecc/lowering/loop_ir.hpp) |
| Memory planning    | Computes value lifetimes and plans reusable intermediate buffers.                                         | [`include/forgecc/memory/memory_plan.hpp`](include/forgecc/memory/memory_plan.hpp)                                                                                       |
| C++ generation     | Emits readable C++20 for graph or loop IR; standalone emission adds `main()`, initialization, and output. | [`src/codegen/cpp_emitter.cpp`](src/codegen/cpp_emitter.cpp), [`src/codegen/standalone_emitter.cpp`](src/codegen/standalone_emitter.cpp)                                 |
| Native compilation | Writes generated source to a temporary file and invokes `g++` through a POSIX process boundary.           | [`src/native/native_compiler.cpp`](src/native/native_compiler.cpp)                                                                                                       |
| Execution          | Runs the resulting binary directly and captures stdout, stderr, and exit status.                          | [`src/native/native_executor.cpp`](src/native/native_executor.cpp)                                                                                                       |

The current `CompilerDriver` coordinates the active source-to-executable path from lexing through native execution. Memory planning is implemented and tested as an independent analysis component, but it is not yet consumed by the end-to-end driver or used to rewrite generated storage. This keeps the current backend behavior explicit while leaving a clean integration point for later work.

## 🧾 Language and Functional Requirements

ForgeCC currently supports one tensor element type, `f32`, with statically declared dimensions:

```text
A: f32[2, 2]
B: f32[2, 2]
bias: f32[2, 2]
out = relu(matmul(A, B) + bias)
```

The language supports:

- Tensor declarations such as `A: f32[128, 256]`.
- Assignments such as `out = A + B`.
- Assignment results can be referenced by later statements; each tensor binding name is defined once.
- Identifiers and parenthesized expressions.
- Function calls `relu(x)` and `matmul(a, b)`.
- Binary tensor arithmetic: `+`, `-`, `*`, and `/`.
- Rank-2 matrix multiplication with compatible inner dimensions.

Semantic analysis checks declared identifiers, duplicate declarations, operation arity, elementwise shape compatibility, matrix-multiplication ranks and dimensions, and recursively inferred expression shapes.

Standalone executables currently initialize every input tensor deterministically with the sequence `[-1, 2, -3, 4, ...]`, print output elements one per line, and exit. Arbitrary interactive or file-based runtime tensor input is not supported yet. Numeric literals are lexed and parsed, but they are not currently lowered as tensor-graph values.

## 🚀 Quick Start

### Requirements

- Linux or another POSIX-like environment for the current native process implementation.
- A C++20 compiler, typically `g++`.
- CMake 3.20 or newer.
- Ninja is selected by the default CMake preset.

### Configure, build, and test

```sh
git clone https://github.com/Sumdiboii/forgecc-tensor-compiler.git
cd forgecc-tensor-compiler
cmake --preset default -DFORGECC_BUILD_TESTS=ON -DFORGECC_BUILD_BENCHMARKS=ON
cmake --build build -j2
ctest --test-dir build --output-on-failure
```

The repository's latest verification reports 5/5 CTest tests passing. The main `forgecc_tests` executable contains the broader unit, lowering, native-execution, and correctness coverage; the remaining CTest entries exercise CLI and report-generator integration.

### Compile and execute a program

The CLI accepts:

```text
forgecc compile <input.fcc> [-o <output>]
```

The output directory must already exist. For example:

```sh
mkdir -p build/e2e
./build/forgecc compile examples/e2e/combined.fcc \
  -o build/e2e/combined
./build/e2e/combined
```

The `compile` command runs the complete current pipeline and also executes the generated binary. It prints the program's numeric output followed by the executable location. The standalone generated C++ source is temporary and removed after native compilation; the executable remains at the requested output path.

## 🧱 Project Modules and Internal Design

| Area                                                       | Design focus                                                                                                            |
| ---------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------- |
| [`include/forgecc/frontend/`](include/forgecc/frontend/)   | Source-language tokens, lexer, AST, parser, and semantic analyzer.                                                      |
| [`include/forgecc/semantic/`](include/forgecc/semantic/)   | `TensorType`, `ElementType::F32`, and the declaration symbol table.                                                     |
| [`include/forgecc/ir/`](include/forgecc/ir/)               | Graph values, operation nodes, validation, topological traversal, printing, and mutation APIs used by optimization.     |
| [`include/forgecc/optimizer/`](include/forgecc/optimizer/) | Pass interface, pass manager, DCE, and CSE. Passes validate the graph before and after transformations.                 |
| [`include/forgecc/lowering/`](include/forgecc/lowering/)   | Graph lowering plus a separate loop-oriented representation for indexing, expressions, stores, loops, and tiled matmul. |
| [`include/forgecc/memory/`](include/forgecc/memory/)       | Topological lifetime analysis and deterministic buffer-capacity planning for intermediate values.                       |
| [`include/forgecc/codegen/`](include/forgecc/codegen/)     | Source emission, graph/Loop IR C++ emission, and standalone executable wrappers.                                        |
| [`include/forgecc/native/`](include/forgecc/native/)       | Safe compiler-process invocation and direct POSIX executable execution.                                                 |
| [`include/forgecc/driver/`](include/forgecc/driver/)       | Orchestrates the source-to-executable pipeline and propagates stage diagnostics.                                        |
| [`benchmarks/`](benchmarks/)                               | Reproducible CPU workloads, raw CSV measurements, and Markdown report generation.                                       |
| [`tests/`](tests/)                                         | Unit tests, CTest integration, independent numerical references, and native execution checks.                           |

The graph IR and Loop IR deliberately have different responsibilities. The graph captures tensor-operation dependencies; the Loop IR makes iteration, indexing, and stores explicit for CPU code generation. This separation allows graph-level transformations and loop-oriented lowering to evolve independently.

## 🗺️ Development Roadmap

ForgeCC was implemented incrementally from frontend foundations to native execution:

| Phase                                      | Completed scope                                                                                                                    |
| ------------------------------------------ | ---------------------------------------------------------------------------------------------------------------------------------- |
| Phase 2 — Frontend                         | Lexer, tokens, source locations, diagnostics, parser, AST, expressions, declarations, and program parsing.                         |
| Phase 3 — Semantic analysis                | `f32` tensor types, symbol-table foundations, identifier and operation validation, shape inference, and compatibility diagnostics. |
| Phase 4 — Computation Graph IR             | Graph values and nodes, graph validation/dumps, topological traversal, and AST-to-graph lowering.                                  |
| Phase 5 — Graph optimization               | Pass infrastructure, validation around passes, dead-code elimination, and common-subexpression elimination.                        |
| Phase 6 — CPU backend foundations          | C++ source-emission infrastructure and operation-aware CPU code generation for graph/Loop IR.                                      |
| Phase 7 — Loop lowering and memory         | Loop-oriented IR, graph-to-loop lowering, liveness analysis, and intermediate buffer planning/reuse.                               |
| Phase 8 — Native compilation and execution | CLI foundation, generated-source compilation with the system C++ compiler, standalone wrapping, and direct executable execution.   |
| Phase 9 — Correctness and benchmarking     | Independent numerical references, end-to-end correctness tests, reproducible CPU benchmarks, CSV samples, and Markdown reports.    |
| Phase 10 — Advanced CPU optimization       | Baseline matmul, opt-in tiled matmul, and measured comparison of tile sizes and workloads.                                         |

The repository history includes the staged implementation commits for these milestones. The exact implementation order of code-generation and loop-lowering work evolved as the backend was made executable, but the resulting component boundaries remain explicit.

CUDA/GPU support is optional future work and has deliberately not been implemented.

## ✅ Correctness and Testing

Testing covers both isolated compiler components and real native execution:

- Lexer, parser, AST, diagnostics, and semantic-analysis tests validate normal and malformed source programs.
- Graph, optimization, Loop IR, lowering, memory planning, and code-generation tests inspect actual intermediate structures and invariants.
- Native compiler tests cover successful compilation and compiler failures.
- Correctness tests compare generated executable output with independent C++ reference calculations for elementwise arithmetic, ReLU, rectangular matmul, and combined expressions.
- CLI and report-generator integration are registered with CTest.

The latest project verification reports **5/5 CTest tests passed**. This is distinct from the broader set of tests invoked inside `forgecc_tests`.

The additional end-to-end fixtures under [`examples/e2e/`](examples/e2e/) are:

| Fixture                                                         | Purpose                                                             |
| --------------------------------------------------------------- | ------------------------------------------------------------------- |
| [`addition.fcc`](examples/e2e/addition.fcc)                     | Elementwise addition.                                               |
| [`relu.fcc`](examples/e2e/relu.fcc)                             | ReLU over negative, positive, and zero-valued deterministic inputs. |
| [`matmul_rectangular.fcc`](examples/e2e/matmul_rectangular.fcc) | Rectangular matrix multiplication.                                  |
| [`combined.fcc`](examples/e2e/combined.fcc)                     | Matrix multiplication, bias addition, and ReLU.                     |
| [`larger_rectangular.fcc`](examples/e2e/larger_rectangular.fcc) | Larger rectangular computation.                                     |
| [`invalid_shape.fcc`](examples/e2e/invalid_shape.fcc)           | Invalid matrix dimensions and semantic diagnostics.                 |

The five valid fixtures compiled into native executables and produced exact matches against independently calculated expected outputs. The invalid fixture failed with `matmul inner dimensions are incompatible`, returned a nonzero status, and did not produce an executable.

## 📈 Performance Engineering and Benchmark Results

The benchmark executable in [`benchmarks/cpu_benchmarks.cpp`](benchmarks/cpu_benchmarks.cpp) compares equivalent deterministic workloads using:

1. A straightforward C++ baseline.
2. Graph IR after the existing DCE/CSE passes.
3. Baseline Loop IR code generation.
4. Tiled Loop IR with tile sizes 8, 16, and 32.

Each benchmark session uses five warmup iterations and thirty measured iterations unless overridden. Timing wraps each operation call and excludes input setup, output formatting, and native compilation. Timed calls include result allocation and copying to the caller output; the straightforward baseline uses a temporary result and copy to match the generated implementations' allocation/copy boundary. Warm-up and measured calls use a rotating implementation order with a workload-specific starting offset to reduce position bias. Checksums keep computed outputs observable, and the raw CSV records every sample plus summary statistics and compilation metadata. Regeneration instructions are documented in [`benchmarks/README.md`](benchmarks/README.md).

### Fresh build verification (2026-11-28)

After selecting the `default` CMake configure preset, the current working-tree sources configured and built successfully with tests and benchmarks enabled. CTest discovered and passed all five registered tests: `forgecc_tests`, `forgecc_cli_compile`, `forgecc_cli_missing_source`, `forgecc_report_valid`, and `forgecc_report_malformed` (5/5 passed).

The checked-in benchmark runs below were captured before the baseline allocation/copy behavior and rotating implementation order were added. Treat those measurements as historical; regenerate the benchmark CSV and report before comparing results under the current methodology.

The freshly built CLI compiled and executed [`combined.fcc`](examples/e2e/combined.fcc), producing `0, 8, 0, 14`. The invalid-shape fixture failed during semantic analysis with `matmul inner dimensions are incompatible`, as expected.

The freshly built benchmark ran 14 workloads with 5 warmups and 30 measured iterations, recording 2,160 raw samples. All implementation checksums matched the baseline. Representative median kernel times from this run, in nanoseconds:

| Workload | Baseline | Graph IR | Loop IR | Tiled-32 |
| -------- | -------: | -------: | ------: | -------: |
| add-1024 | 17,210 | 16,520 | 12,793 | n/a |
| relu-4096 | 53,049.5 | 61,328 | 71,936.5 | n/a |
| matmul-32 | 262,040 | 265,190.5 | 588,234.5 | 334,760.5 |
| matmul-128 | 15,902,873.5 | 16,454,605.5 | 35,618,351 | 22,637,780 |

These figures are suitable for a transparent project report, but they are not evidence of a generally faster backend. On 128×128 matmul, Loop IR took about 2.24× the baseline time and tiled-32 about 1.42×. On add-1024, Loop IR was about 1.34× as fast as baseline. A second run of the freshly built benchmark showed 128×128 medians of 10,238,950.5 ns (baseline), 23,321,708.5 ns (Loop IR), and 14,534,481.5 ns (tiled-32). Absolute timings shifted between runs, but the relative result was similar: tiled-32 was around 1.6× faster than Loop IR and still around 1.42× slower than the baseline. This confirms the build, test, CLI, and benchmark paths work in this checkout, while showing performance depends on operation and workload size. The [first raw CSV](benchmarks/results/fresh_build_2026-11-28_cpu_benchmarks.csv), [first report](benchmarks/results/fresh_build_2026-11-28_performance_report.md), [repeat raw CSV](benchmarks/results/fresh_build_2026-11-28_cpu_benchmarks_repeat.csv), and [repeat report](benchmarks/results/fresh_build_2026-11-28_performance_report_repeat.md) contain both complete runs. Kernel time excludes input setup, output formatting, and native compilation. **Generated kernels are currently compiled without an optimization flag**: the native compiler passes `-std=c++20` but no `-O` option ([implementation](src/native/native_compiler.cpp)). Treat the measurements as the current unoptimized baseline, not the backend's optimized performance ceiling. Results are host- and load-dependent.

## 🛠️ Technology Stack

| Technology           | Role                                                                          |
| -------------------- | ----------------------------------------------------------------------------- |
| C++20                | Compiler, IR, backend, CLI support, tests, and reference calculations.        |
| CMake 3.20+          | Project configuration and target organization.                                |
| Ninja                | Default generator in [`CMakePresets.json`](CMakePresets.json).                |
| CTest                | Build-integrated unit, CLI, and report-generator tests.                       |
| Standard C++ library | Filesystem, containers, process-adjacent utilities, timing, and formatting.   |
| Linux/POSIX APIs     | Safe `fork`/`exec`, pipes, `waitpid`, and direct native executable execution. |
| System C++ compiler  | Native compilation of generated C++20; `g++` is the default.                  |

## ⚖️ Design Decisions and Trade-offs

- **Separate IRs:** the computation graph represents dependencies and tensor operations; Loop IR represents explicit iteration and memory accesses. This makes graph optimization independent from backend loop structure.
- **Validated boundaries:** graph validation, pass-manager validation, Loop IR validation, and native compiler result checks prevent later stages from silently consuming malformed data.
- **Opt-in tiling:** tiled matmul is selected through `LoopLowererOptions` rather than replacing the baseline. This preserves a measurable reference implementation and makes tile-size trade-offs visible.
- **Independent correctness:** expected outputs come from simple reference calculations rather than reusing generated kernels, reducing the chance that the same bug exists in both the implementation and its test oracle.
- **Compilation versus execution:** native compilation is intentionally separate from executable execution, so compiler diagnostics and steady-state operation-call timings are not conflated.
- **Explicit current limits:** memory planning is available as a standalone analysis/planning component but is not yet integrated into the active driver storage path. That boundary avoids pretending that planned buffer reuse already changes generated execution.

## 🚧 Current Scope and Limitations

- CPU backend only; there is no CUDA or GPU backend.
- Only `f32` tensors are supported.
- Supported operations are ReLU, rank-2 matrix multiplication, and elementwise `+`, `-`, `*`, and `/`.
- Standalone inputs use deterministic initialization; arbitrary runtime tensor loading is not implemented.
- Generated `compute` functions validate each input tensor's shape and element count, throwing `std::invalid_argument` when either does not match the compiled program.
- Tiled Loop IR code generation rejects matrix multiplication when its output aliases either operand.
- Generated C++ source is temporary and removed after native compilation, so persistent generated-source inspection is not currently part of the CLI workflow.
- Memory planning validates lifetimes and buffer reuse decisions but is not yet connected to executable storage allocation.
- The native process implementation targets Linux/POSIX behavior and uses the system C++ compiler.
- Benchmark results are environment-specific. Hardware-counter access was unavailable in the recorded environment.
- Generated C++ is currently compiled without an optimization level; benchmark timings reflect the compiler's current default invocation.

## 🔭 Future Directions

- Integrate memory-plan allocations into generated storage and execution.
- Add more tensor operations and richer runtime input handling.
- Preserve generated C++ as an optional inspection artifact.
- Add additional CPU optimization strategies and broader workload analysis.
- Make native compiler optimization levels configurable and compare `-O0` with `-O2` against the same correctness suite and workloads.
- Explore a CUDA backend only after the CPU pipeline and measurements justify it.

---

## Notice

Built with the help of AI pair-programming to move faster on syntax, with all architecture, problem-solving, and final code decisions handled by me.

---

<p align="center">
  <strong>Sumdiboii</strong><br />
  <a href="https://www.linkedin.com/in/sumedh-pimplikar">LinkedIn</a>
</p>
