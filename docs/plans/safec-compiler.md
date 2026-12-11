# PRD: SafeC compiler (`safec`), a spec-compliant replacement for the prototype

Status: draft
Workspace: existing (new top-level `compiler/` beside the frozen `experiments/prototype/`; C11; both decided 2026-12-06)
Depends on: the normative spec (`spec/language.md` Annex A to Q205: Q187–Q198 added by the plan reviews and Q199–Q205 from the adopted Dec 7 proposals, logged in `docs/plans/review/spec-changes.md`, `spec/grammar.md`, `spec/rules.md`, `spec/borrow-checker.md`, `spec/generics.md`, `spec/type-inference.md`, `spec/modules-and-tooling.md`, `spec/bindings.md`, `spec/concurrency.md`, `spec/errors.md`, `spec/memory.md`, `spec/dyn.md`, `spec/control-flow.md`); the library specs `spec/lib/*.md`
Related: `experiments/prototype/docs/prototype-plan.md`, `prototype-results.md`, `grammar-conformance-plan.md`; `spec/rules.md` §D (checker phases), §E (verifier sketch and milestones)

## Problem

The prototype in `experiments/prototype/` (C11, about 12,200 lines in `src/`) was built as a throwaway research tool. Its own plan says so (`docs/prototype-plan.md` §1). Since then the parser was brought up to `spec/grammar.md` (stages G1–G8), but everything after parsing still models only a small, non-generic, single-unit subset:

- **Parsed but not modelled.** `src/check.c` (1,788 lines) rejects 104 constructs with E499 through `ast_gate` (`src/ast.c`). None of the five `spec/examples/*.sc` gets through `--check`: `cat.sc`/`map.sc` stop at a bare `include(std/…)`, `print-types.sc` at a `use` import, `json_rpc.sc` at `pragma(dynamic)`.
- **No typed intermediate form.** `check.c` writes `Type *` back onto AST nodes (`Node.ty`, `src/ast.h`), and `src/lower.c` reads them to print C. Generics, closures, temporaries (Q140), drop elaboration (Q137, Q143) and monomorphisation all need a separate lowered form.
- **No real control-flow graph.** `src/borrow_oblig.c` works on statement trees. It handles straight-line code and `if`, and rejects `break`/`continue` while owners are live because it has no jump edges (G6 notes). The full borrow rules need a CFG: lifetimes across calls, variance, two-phase borrows, reborrows through `Deref` (Q155), drops on every exit.
- **One unit only.** There are no interfaces (`.sci`), no staleness, no link step, no target configuration (Q102, Q158). The binding and capability summaries that E214 depends on (Q171, Q172) are absent.
- **No generics or requirements.** The type representation in `src/types.c` has no type parameters. There is no satisfaction table, coherence or dispatch (rules.md H.2–H.5). Almost every library module and the prelude itself (`PartialEq`/`Ord` with borrowed operands, `Iterator`/`IntoIter`, `Index*`, `AsSlice`, `Deref`; `Hash` is a library requirement in `std/hash`) depend on this.
- **Proof checking is the old design.** `src/oblig.c`/`laws.c` check `bool` laws by enumeration in the prototype's own `law … over T` syntax. The spec now has propositions, proof terms, a normaliser, C.3a facts and a second checker (`rules.md` §C, §D, §E.1 components 2–4 and 7–8 marked "none").

The prototype's own assessment, and the comparison done on 2026-12-06, conclude that generics, modules and the CFG borrow checker each touch every pass, so extending the prototype costs more than building a compiler designed for them. Meanwhile about 203 spec decisions and 38 library specs have never run against real code.

## Goal

A compiler, `safec`, that accepts exactly the language of the spec and produces conforming C99. It is built so the spec's own pipeline (`language.md` §2.2, steps 1–8) and build model (`modules-and-tooling.md` §5) are its architecture.

From the user's side:
- `safec compile FILE.sc` checks one unit and writes `FILE.c` plus `FILE.sci`.
- `safec build MAIN.sc` compiles the stale units of the program and links it, generating `sc_program_init`.
- `safec test` runs test items, with process isolation where available (Q158).
- `safec --judge` runs the second proof checker.

All five `spec/examples/*.sc` and all `book/examples/**/*.sc` compile and run. Every diagnostic the spec names is produced with its code (`language.md` §15.2).

The work proceeds in milestones, each ending with a runnable compiler and a growing conformance suite. Early milestones put the least-tested parts of the spec (generics and dispatch, the CFG borrow checker, modules) under real code first.

## Non-goals

- **No new language design.** Where the spec is silent or contradictory, the compiler records the issue in `compiler/docs/spec-issues.md` and implements the most faithful reading. It does not invent semantics. Spec changes go through the normal decision process.
- **Not a production optimiser.** Output is straightforward C99; optimisation is the C compiler's job.
- **No IDE or LSP server, no package manager, no build-system integration** beyond `safec build`/`link`/`test`.
- **The prototype is not extended.** It stays frozen as a reference and keeps its tests. The small prototype catch-up items (g11–g13) are not required by this plan.
- **No self-hosting** in this plan. The compiler is written so that a later SafeC port is possible (see Open questions), but that is not a milestone.
- **The standard library is not written in full here.** The compiler ships the prelude and the compiler-provided units (`prelude/*`, `std/meta`, `std/target`, `std/setjmp`) and the libsafec C runtime. It also ships the first library modules that its own milestones need (R5-4): `std/atomic.sc` and `std/sync.sc` (M9), and minimal `std/dyn.sc`, `std/json.sc` (parse side and `json.lit`) and `std/test.sc` (M10). Every other module, including `std/assert` and the `expect*` family, is built on top as a separate plan, once M6 exists.

## Requirements

### General

1. The compiler is written in C11 and builds with `cc -std=c11 -Wall -Wextra -Wpedantic -Werror` on Linux (GCC and Clang), with no dependencies beyond the C standard library and POSIX (macOS and Windows are a separate plan).
2. Generated C is C99 and compiles with `-std=c99 -Wall -Wextra -pedantic -Werror` under GCC and Clang. With the driver flags of Q172 (`-ffp-contract=off`), it runs under UBSan and ASan with no reports for every accepted conformance test.
3. Every diagnostic carries the code, span and format of `language.md` §15.1–§15.2, including `--json` output and the 1-based UTF-8 byte columns of Q153.
4. The conformance suite `compiler/tests/` holds one directory per spec area. Each test is `ok_*` (must compile, and run with expected output if `// run:` is given), `err_*` (`// expect: Ennn line N`), or `trap_*` (must trap with the given kind). Every Annex A row (Q1–Q205 without Q14–Q17 and Q159, plus Q-P1..Q-P3) that has an observable effect has at least one test naming the row.
5. The prototype's grammar suite (`experiments/prototype/tests/grammar`, 190+ cases) passes unchanged against the new parser (golden dumps may be regenerated once in the new AST format).

### Front end (M1)

6. The lexer and parser accept exactly `spec/grammar.md`, including Q164 array literals, Q141 raw strings, Q146 `sizeof`/`alignof`, the Q151 quantifier, Q167 rest parameters, Q156 type `where`, `diverges` (Q149), and contextual words (Q112). Reject what it rejects, with E100–E117.
7. The AST is immutable after parsing. Every node has a stable id and a span into a source map that also covers spliced code (both positions, AC-18.4).

### Names, modules and compile time (M2)

8. Name resolution implements the single namespace (Q128), prelude reservation (Q86/E209, with the Q181 method exception), `include`/`use`/`cinclude` with the search order of §3.3 and bare std paths (Q157). Resolution through a type, module or value follows `a.b` resolution (Q128) and transparent aliases (Q175).
9. Steps 3 and 4 of §2.2 run interleaved on demand (Q118). `fn @` calls, `when`, `quote`/`$splice` (including multi-item and list splices, Q152), `eval`, `std/meta` intrinsics, `embed` with its sandbox (Q145), compile-time strings (Q168) and `static_assert` (Q147) run in a deterministic interpreter with fuel.
10. `cinclude` translates C headers (§3.3, §13.3, Q65, Q74) through the configured C compiler's preprocessor, and records the macro-set hash (Q158).

### Types and generics (M3–M4)

11. Type checking and inference follow `spec/type-inference.md` (the Step-4 obligation solver), covering every type of §4, including tuples, enums with payloads and underlying types/discriminants (Q200), `T or E`, closures, trait objects (`dyn_ref`/`dyn_mut`/`dyn_own`, Q135, Q154), `str(a)`, `usize`/`c_*`, `typeof(e)` (Q199), `vec(T, N)`/`mask(N)` (Q202), `Held(a, T)` and const arithmetic in type arguments (Q205).
12. Generic functions, types (with `where`, Q156), methods and associated functions are checked once at the definition (Q99). Implied bounds hold only in the type's own methods and satisfactions (Q156).
13. Requirements, satisfactions, laws in requirements, coherence (H.2, overlap by unification, determining requirements), the orphan rule with wrapper stripping (H.3, Q138), dispatch (H.4) including the §8.5 query exception (Q185) and generic requirement operations (Q175) are implemented. Coherence is checked per unit and again at link.
14. Monomorphisation produces one C definition per instantiation, with the linkage rule of generics.md §1 (Q71) across units.
15. The prelude (`prelude/*.sc`) is real SafeC, compiled by the compiler with intrinsic declarations (Q147) and checked like any unit. It holds every prelude requirement and builtin named in §13.1 and Annex A.

### Ownership, borrows and drops (M5)

16. Every function body is lowered to a typed mid-level IR (SIR) with an explicit CFG, places, temporaries (Q140 scopes), drop and `defer` points and unwinding-free exits (traps and `diverges` have no drop edges, Q133, Q149).
17. The borrow checker runs on SIR and implements `spec/borrow-checker.md` §10 in full: moves, partial moves, conditional drops with static drop elaboration (Q82, Q137), loans with lifetimes inferred as sets of CFG points, outlives and variance (§10.6), elision including requirement operations (Q154), two-phase borrows (§7.5), reborrows through `Deref` (Q155), globals (Q143, E401), GC roots (§11.4), `Send`/`Sync` (concurrency.md §3).
18. The unsafe-boundary check (§12) runs after the borrow check and before laws, with E400–E409.

### Proofs and contracts (M7)

19. Laws, `requires`/`ensures`, satisfaction laws and call-site `requires` are elaborated to propositions and checked as `rules.md` §C/§D specify. This covers:
    - the normaliser, with C.3 equality and C.3a facts read from the borrow checker's events;
    - proof terms (C.2), including `forall`/`exists` (Q151) and termination by SCC (C.4);
    - `by test` with the SplitMix64 generator (Q92), `by check`, `by assume`;
    - generated derive proofs (Q178);
    - the gate levels and the report format of D.2.
20. `safec --judge` emits the core file and runs a separate `judge` executable (its own small source directory) that re-checks every `by proof` law and the derivation of every `requires` discharge certificate (D.3). The walk over the discharge path is deferred to a later spec mechanism; such discharges are reported as checked by the main checker only (R5-1, Q198).

### Lowering, runtime and build (M6, M8)

21. C emission follows the lowering rules of `language.md` and `spec/lib/*.md`:
    - mangling (Q70), keyword escaping, `#line` directives (modules-and-tooling.md §4);
    - layout checks (Q146) and constants (Q161, Q155 `const` rule);
    - traps through `sc_platform_trap` (Q172) with the Q160 message format.
22. Each unit's interface (`.sci`) records exported declarations, satisfactions, inline bodies for C.5 unfolding, embed records, the target configuration and its hash, and per-function binding and capability summaries (Q171, Q172). The compiler reads only interfaces of imports and treats a stale interface as Q158 specifies.
23. `safec build` and `safec link` resolve the program closure, rebuild stale units, re-check coherence (H.3 link check), compute the linked binding set (selected ∩ used), generate `sc_program_init` (Q148) and invoke the C compiler and linker with the recorded flags (`restrict` on by default, Q201; unit-level `pragma(fp(...))` with strict generic instances, Q203; item attributes and E410, Q204). Fast-math options are refused (E409).
24. Target-description files (Q158) are parsed with the fixed key set. The toolchain ships host presets for linux-x86_64 and linux-aarch64, plus one freestanding preset (arm32-none).
25. `libsafec` (C99, under `compiler/runtime/`) implements `spec/bindings.md`:
    - thread bindings: `single`, `posix`, `c11`;
    - OS bindings: `posix`, `stdc`, `none` stubs;
    - the GC binding as a Boehm adapter;
    - the math binding: bundled CORE-MATH (`core-math`, MIT, correctly rounded; Q187), or `system`;
    - platform hooks and freestanding `mem*`.

    Each binding is built one function per object file.

### Concurrency, dynamic files, tests (M9–M10)

26. `scope`/`start`/`spawn`/`select`, `Task.join`/`cancel`, `sleep`/`checkpoint`, cancellation hooks (Q144) and the `single` deadlock trap work as concurrency.md specifies, on the `single` and `posix` bindings.
27. Dynamic files (`pragma(dynamic)`, dyn.md) desugar to `Dyn` operations, with the GC binding required (E214 otherwise).
28. `safec test` compiles test items in test mode only and runs each test in a child process where `HAS_PROCESS` (Q158). It reports pass/fail/crash/not-run.

### Conformance milestones

29. At the end of M6, `spec/examples/cat.sc` compiles, links and behaves like `/bin/cat` on the prototype's `tests/m3` cases.
30. At the end of M10, every file in `spec/examples/` and `book/examples/` that needs no unimplemented library module either compiles and runs with the output stated in its chapter, or is an intentional error example that produces the stated code. Examples that need a library module are listed in `tests/examples/DEFERRED`; the library plan's gate covers them (R5-3).

## Design / Approach

### Pipeline

The compiler follows `language.md` §2.2 one-to-one. Steps 3 and 4 interleave through a query mechanism.

```
source ──lex──▶ tokens ──parse──▶ AST (immutable, spans, node ids)
   │
   ▼ step 3+4, demand-driven (Q118)
 Resolver ◀──▶ CT interpreter (fn @, when, quote, eval, meta, embed)
   │              ▲
   ▼              │ needs types of arguments
 Typer + generics (HIR: resolved, typed, generic; requirement/satisfaction tables)
   │
   ▼ per function body
 SIR builder (CFG, places, temporaries, drops, defers)
   │
   ├─▶ Borrow checker (step 5)   ──events──▶ C.3a facts
   ├─▶ Unsafe check (step 6)
   ├─▶ Laws/contracts/proofs (step 7) ──▶ core file ──▶ judge
   │
   ▼ per instantiation
 Monomorphiser ──▶ C emitter (step 8) ──▶ FILE.c + FILE.sci
                                   │
 safec build/link: interfaces ─▶ link checks, binding set, sc_program_init ─▶ cc/ld
```

**Three representations:**
- **AST:** syntax only, produced by the parser and by splices.
- **HIR:** resolved names, types, generic parameters and constraints, and desugaring of surface sugar. HIR desugars `or`/`?`/`or else`, `for`, comparison operators (Q140), indexing (§7.1, Q139), `Deref` adjustment (Q155) and method calls (H.5).
- **SIR:** a CFG of basic blocks over places and operands, with explicit storage-live/storage-dead, drop, defer-run, loan-start points and terminators (`goto`, `switch`, `call`, `return`, `trap`, `diverge`).

The borrow checker, unsafe check, C.3a facts and the C emitter all read SIR. Generic SIR is checked once; the monomorphiser substitutes types into SIR before emission.

### Directory layout

```
compiler/
  Makefile                 # cc -std=c11 ..., targets: safec, judge, libsafec, test
  src/
    base/      arena.c, intern.c (string/ident interning), vec.h, map.c, hash.c, diag.c, srcmap.c, json.c
    syntax/    lexer.c, parser*.c, ast.h, ast_dump.c     # lifted from experiments/prototype/src/{lexer,parser,ast}.c
    sema/      resolve.c, modules.c, interface.c (.sci read/write), cinclude.c,
               types.c (interned types), infer.c (Step-4 solver), generics.c,
               reqs.c (requirements, satisfactions, coherence, dispatch), hir.h, hir_build.c, prelude.c
    ct/        interp.c (CT evaluator over HIR), quote.c (token trees, splices, hygiene), meta.c (intrinsics), embed.c
    sir/       sir.h, build.c (HIR→SIR, temporaries, drops, defer), cfg.c, dataflow.c
    check/     borrow.c, liveness.c, regions.c (lifetimes, outlives, variance), moves.c, unsafe.c, sendsync.c
    proof/     prop.c (elaboration), normalize.c, facts.c (C.3a), proof.c (C.2–C.6), testgen.c (SplitMix64), report.c, core_emit.c
    lower/     mono.c, mangle.c, emit_c.c, layout.c, lines.c
    driver/    main.c (compile/build/link/test), target.c (target files), config.c, link.c, cc.c (invoke C compiler)
  judge/       judge.c and friends: independent core-file checker (no shared code with src/proof except the core-file format doc)
  runtime/     include/safec_*.h, thread/{single,posix,c11}, os/{posix,stdc,none}, gc/boehm, math/{core,exact,system} (CORE-MATH), platform/
  prelude/     ints.sc, laws.sc, c99.sc, core.sc (Option, Result, requirements, intrinsics)
  std/         meta.sc, target.sc, setjmp.sc (compiler-provided units)
  targets/     linux-x86_64.target, ..., arm32-none.target
  tests/       one directory per area, plus run.sh driver; grammar/ copied from the prototype
  docs/        architecture.md, sir.md, interface-format.md, core-format.md, spec-issues.md
```

### Key data structures

- **`Type`:** a hash-consed node, so equality is pointer equality, with variants:
  - prim, struct/enum/union ref with args, `ref/mut/own/gc/ptr/slice/slice_mut/str` with region, array with length (const term), tuple, fn, closure, dyn, param, inference var, alias (resolved eagerly but kept for printing).
  - Regions are `static`, a named param, or an inference region.
- **`Req`/`Sat` tables:**
  - satisfactions are indexed by requirement and by first-argument head after wrapper stripping (Q138);
  - unification for overlap (H.2);
  - one-way matching for dispatch (H.4);
  - a query API that distinguishes "no match", "match, `where` failed" and "match" (needed for Q185).
- **SIR:** `Body { locals[], blocks[] }`; `Block { stmts[], term }`; `Place { local, projections[] (field, index, deref, downcast) }`. Each statement and terminator carries a span and a HIR origin for diagnostics and C.3a.
- **Interface (`.sci`):** a versioned text format (inspectable, diffable) documented in `compiler/docs/interface-format.md`. It records exports, satisfactions with full argument tuples, inline C.5 bodies as serialised HIR, embed records, configuration hash, binding/capability summaries, the hashes of imported interfaces and the source hash.

### Order of milestones

Each milestone ends with `make test` green and a commit. The ordering puts generics, dispatch and the CFG borrow checker early, because they are the riskiest parts and the most decided-but-untested parts of the spec.

| # | Milestone | Content | Pass condition |
|---|---|---|---|
| M0 | Scaffold | `compiler/` layout, Makefile, `base/`, diagnostics with codes and `--json`, test driver, CI script | `make test` runs an empty suite on Linux |
| M1 | Front end | Lift lexer/parser/AST from the prototype into `syntax/`; complete the grammar gaps (Q164 literals, raw strings, `sizeof`/`alignof`, quantifiers, rest params, `diverges`, expression type args); immutable AST with source map | the prototype grammar suite plus new grammar tests pass; every `spec/examples` and `book/examples` file parses |
| M2 | Resolve, modules, CT | Resolver, single namespace, prelude reservation, `include`/`use`/bare std paths, `.sci` read/write (declarations only), CT interpreter over HIR for `fn @`, `when`, `quote`, splices (Q152), hygiene (Q58, Q113), `meta` intrinsics, `embed`, `cinclude` | the prototype `m4` (compile-time) tests ported pass; a two-unit program resolves through interfaces; staleness test |
| M3 | Core types, non-generic — **DONE** (`compiler/docs/review-m3e.md`) | Typer and inference for all non-generic types: structs, enums with payloads, tuples, patterns and exhaustiveness (incl. Q173), `T or E`/`?`/`or`/`or else`, closures, methods, `if`/`match`/blocks as values, `Zeroable`/`Copy`/`no_copy` | typed HIR dump tests (46 goldens); E3xx tests (all 20 codes plus the E303 warning); 559 conformance cases. `print.sc`/`print-types.sc` are deferred to M2e, which supplies the `fn @print*` expansion they need (requirement 40 of the M3 plan, task E08) |
| M4 | Generics and requirements | Generic fns/types/aliases, `where` and implied bounds, requirements with laws (laws parsed, not yet checked), satisfactions, coherence, orphan rule, dispatch, determining requirements, prelude requirements (`PartialEq`/`Ord` by borrow, `Iterator`/`IntoIter`, `Index*`, `AsSlice`, `Deref`, `Integer`), trait objects; real `prelude/*.sc` | E505/E506/E507 suites; `map.sc` type-checks against a stub `std/vec`/`std/hash` written for the tests |
| M5 | SIR and borrow checker | HIR→SIR with temporaries, drops, defers, traps; liveness; region inference; full §10 rules; unsafe check; `Send`/`Sync` | the prototype `moves`, `matchb`, `review6`, `q41` borrow tests pass; new tests for loops, `break` with live owners, two-phase borrows, `Deref` guards, conditional drops |
| M6 | C emission and build | Monomorphiser, mangling, C emitter, layout checks, traps, `#line`; `safec compile/build/link`; target files and presets; every driver mechanism (C compiler probe, FP flags and E409, linked set, `sc_program_init`, link checks, ld-message mapping); `libsafec` minimal `single` thread, full `posix`/`stdc` OS bindings, platform hooks, `mem*`; summary data model | `cat.sc` builds and passes the m3 cat cases; all generated C compiles with `-Werror` and runs clean under UBSan/ASan |
| M7 | Proofs and contracts | Proposition elaboration, normaliser, C.3a facts from SIR events, proof checker, `by test` generator (Q92), gate and report; derive proofs (Q178); core file and `judge` | the prototype law tests ported to the grammar.md law syntax pass; `book/examples/ch-10*` check; `judge` agrees on every `by proof` law and on the assumption sets, and re-checks discharge derivations; derive proofs are tested on hand-written expansions until the library plan |
| M8 | Linking and bindings at scale | Link-time coherence (check 1, in M6's link-check table), capability bits on M6's summaries and E214 (Q171/Q172), `none` stubs, `posix` and `c11` thread bindings (against M9.0's header), Boehm GC adapter, CORE-MATH math binding | multi-unit programs; E214 suite; freestanding preset builds `cat`-free examples with user trap hooks |
| M9 | Concurrency | `scope`/`start`/`spawn`/`select` as intrinsic calls, `Task` methods, cancellation hooks (Q144), `single` thread binding and task runtime, `std/atomic.sc`, `std/sync.sc`, `single` deadlock traps | `book/examples/ch-11` run on `single` and `posix` |
| M10 | Dynamic files, tests, conformance | `pragma(dynamic)` desugaring and `Dyn` runtime, `safec test` with process isolation, remaining Q-row tests | requirement 30: every spec and book example that needs no library module compiles and runs as stated; the rest is listed in `tests/examples/DEFERRED` |

M3 and M4 can overlap once HIR exists. `runtime/` (libsafec C) can be developed in parallel from M2, because `spec/bindings.md` fixes its interface.

### What carries over from the prototype

- **`src/lexer.c`, `src/parser.c`, `src/ast.c`/`ast.h` (about 3,800 lines):** moved into `syntax/` and adapted to the new AST (node ids, source map, immutable). The grammar tests carry over.
- **`src/vm.c`:** its value model and fuel handling inform `ct/interp.c`, but the interpreter is rewritten over HIR.
- **`src/lower.c` knowledge** (C99 conformance traps, standard-name table, variadic handling, `#line`), recorded in `prototype-results.md` §§1–14: reused as reference, not code.
- **Not carried over:** `check.c`, `borrow_oblig.c`, `oblig.c`, `laws.c`, `range_oblig.c`, `obcheck.c`. They are superseded by `sema/`, `check/` and `proof/`.

### Testing strategy

- **Golden tests** per stage (`--dump-ast`, `--dump-hir`, `--dump-sir`) for the front end and lowering.
- **Behaviour tests** (`ok_*` with `// run:` and expected stdout; `trap_*`) compiled and executed under UBSan/ASan.
- **Error tests** (`err_*`) that check code and line.
- **Annex A rows:** each test names the rows it covers with a `// q: Qnnn` header, and `make qindex` builds the row-to-test index. Each milestone lists the rows it commits to in `tests/qrows.d/<milestone>.txt` (`Qn due Mk`, or `Qn n/a REASON`); a row is due at the earliest milestone that declares it, else at M10. Each milestone ends with `make qcheck STRICT=1 DUE=Mk`.
- **Differential testing:** for the subset the prototype supports, compile with both and compare program output.
- **Proof checking:** `judge` runs on every test containing `by proof`.

### Spec feedback loop

When implementation finds a spec gap or contradiction, it is logged in `compiler/docs/spec-issues.md` with the location and the reading implemented. It is resolved through the existing decision process (designer session, Annex A row), and the test is updated when the row lands.

## Decisions (formerly open questions)

1. **Implementation language: decided, C11** (user, 2026-12-06). It lifts the prototype's parser and tests directly, uses the same toolchain as the output, and keeps a later self-host path open.
2. **Location: decided, `compiler/` at top level** (user, 2026-12-06). The prototype stays frozen in `experiments/prototype/` as a reference.
3. **Region inference: decided, NLL-style** (user, 2026-12-06). Lifetimes are sets of SIR points, solved by a fixed point over outlives constraints. A location-insensitive pass is kept only for diagnostics. Details go in `compiler/docs/sir.md` at M5 start.
4. **Interface format: decided, text** (user, 2026-12-06). It is versioned, inspectable and diffable, and documented in `compiler/docs/interface-format.md`. Revisit only if build times suffer.
5. **Boehm: decided, system library** (user, 2026-12-06). The GC binding links the installed libgc. `--gc-binding=none` stays the default (Q158), so most programs never need it.
6. **Platforms: decided, Linux only** (user, 2026-12-06). This plan targets Linux (x86_64, aarch64) for the compiler, the bindings and the presets, plus the freestanding arm32-none preset. macOS and Windows support are a separate plan.
7. **Standard library: decided, separate plan after M6** (user, 2026-12-06). It starts with the Tier 1 pure modules (`mem`, `slice`, `rw`, `fmt`, `num`, `hash`).
