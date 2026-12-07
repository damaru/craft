# PRD: M6, C emission and build for `safec` (monomorphiser, C emitter, target configuration, `compile`/`build`/`link`, libsafec core)

Status: draft
Workspace: existing (`compiler/` on master at commit 96188d7 has only `src/base/`; M0 to M5 are planned in parallel and are assumed merged when the stages that need them run)
Parent: docs/plans/safec-compiler.md (milestone M6; Requirements 2, 14, 21 to 25 and 29, the M6 part)
Depends on: docs/plans/compiler-base.md and compiler-m0-scaffold.md (M0), compiler-m1-front-end.md (M1), and the M2 to M5 plan files `docs/plans/compiler-m2-*.md` to `compiler-m5-*.md` (names assigned by the orchestrator). Stages M6a, M6r1, M6r2, M6b and M6d1 need only M0 (M6d1 also needs M2's interface and module API). Only M6c1 onward needs M3, M4 and M5.
Related: spec/language.md §0.3, §2.1, §2.3, §2.4, §4.1, §4.3 to §4.4, §6.4, §6.8, §7.1, §9.5, §13.1 to §13.3, §14.4, Annex A rows Q50, Q65, Q68, Q70, Q71, Q72, Q73, Q83, Q98, Q102, Q145, Q146, Q148, Q155, Q158, Q160, Q161, Q171, Q172; spec/bindings.md; spec/modules-and-tooling.md §4, §5; spec/generics.md §1, §5; spec/lib/target.md; spec/lib/os.md, fs.md, process.md, net.md, time.md §9; spec/borrow-checker.md §10.3 (drop order); experiments/prototype/src/lower.c; experiments/prototype/docs/prototype-results.md §§1 to 14

## Problem

M0 to M5 produce a checked, typed, borrow-checked program in SIR form and nothing that can run. Nothing turns SIR into C99, nothing builds more than one unit, nothing defines a target configuration, and nothing exists on the C side of `spec/bindings.md`. Concretely, in the repo today:

- **No emitter.** `experiments/prototype/src/lower.c` (1,628 lines) prints C from a type-annotated AST. It models one unit, no generics, no `#line`, no mangling (`TypeName_method`, `c_reserved` list at lower.c:66), helper functions emitted ad hoc into the output (HELP_BASE, lower.c:76), traps that call `fprintf` and `exit` (lower.c:76 to 116), and `main` that casts `argv` instead of copying it (lower.c:1413 to 1460, against `language.md` §2.3). The prototype's own review (`prototype-results.md` §7) lists what that cost: signed overflow, unguarded division, undefined shifts, POSIX headers in the output.
- **No monomorphiser.** Generic bodies are checked once (`generics.md` §1, Q99). Someone must produce one C definition per instantiation, with the linkage rule of Q71 (static copies per unit, identical type tags).
- **No target configuration.** Q158 defines a configuration (target file, overrides, bindings, capabilities, C compiler identity, floating-point flags) that is hashed into every interface. Nothing implements it, and M2's `std/target` constants (`spec/lib/target.md` §3) and the layout model of Q146 need it.
- **No build step.** `safec compile` writes `FILE.c` and `FILE.sci`; `safec build` and `safec link` rebuild stale units, check the program, generate `sc_program_init` (Q148) and call the C compiler and linker. M2 writes `.sci` declarations only.
- **No libsafec.** `spec/bindings.md` fixes the C contract of the thread, OS, GC and math bindings and the platform hooks (§6), and `language.md` §14.4 and Q160 fix the trap line. The directory `compiler/runtime/` does not exist.

## Goal

At the end of M6, `safec build spec/examples/cat.sc` produces an executable that behaves like `/bin/cat` on the prototype's `tests/m3` cases, and every C file the compiler writes compiles with `-std=c99 -Wall -Wextra -pedantic -Werror` under GCC and Clang and runs clean under ASan and UBSan. M6 delivers:

1. a monomorphiser and a C emitter from SIR with the lowering rules of `language.md` (mangling, keyword escaping, `#line`, layout checks, constants, traps);
2. the target configuration (target files, three presets, overrides, configuration hash, C compiler probe, floating-point flags) that M2 also consumes;
3. `safec compile`, `build` and `link`, the full `.sci` write, the program checks M6 can own, and `sc_program_init`;
4. libsafec's core: headers, trap routines, platform hooks, freestanding `mem*`, a minimal `single` thread binding, and the `posix` and `stdc` OS bindings.

The work is split so that everything that does not need SIR (target configuration, runtime, emission foundations, build driver) runs beside M1 to M5, and only the SIR emitter waits for M5.

## Non-goals

- **No concurrency lowering and no full thread bindings.** `scope`, `start`, `spawn`, `select`, `Task`, the full `single` binding (locks, condition variables, atomics, channels) and the `posix` and `c11` thread bindings are M9 (`docs/plans/compiler-m9-concurrency.md`). M6 writes `safec_thread.h` and the minimal `single` subset that `sc_program_init` and the OS binding need (`sc_thread_init`, `sc_thread_abi_1`, the six cancellation hooks of `bindings.md` §2.4).
- **No GC binding, no fdlibm, no `none` stubs, no E214, no link-time coherence.** They are M8. M6 writes the headers `safec_gc.h` (the complete GC name set, below) and `safec_math.h` (declarations only), M8 implements both, and M6 leaves slots in the link check table (`lchk_coh.c`, `lchk_proofdeps.c`, `lchk_gate.c`). With a binding unselected, a program that uses it fails at link with E406 until M8 lands.
- **No `Dyn`, dynamic files or `safec test`** (M10). The configuration records the test-mode flag in the hash; nothing consumes it yet.
- **No proof work** (M7). M6 only calls `proof_discharged` through a hook for `requires` checks (default: emit every check).
- **No Windows, no macOS, no `c11` thread binding** (parent Decision 6). The `windows` OS binding is out.
- **No standard library modules.** `std/*` is a separate plan after M6. Libsafec shims that library modules need but M6 does not (`ct_eq`, `std/error` shims beyond `sc_errno_get`/`sc_errno_set`) wait for it.
- **No optimiser, no cross-unit sharing of instantiations** (allowed by Q71 but not needed).
- **No new language design.** Gaps go to `compiler/docs/spec-issues.md` (Open questions below).

## Requirements

Each is checkable by a command or a test. Paths are relative to `compiler/`.

### Emission (parent Requirements 2, 14, 21)

1. **C99 clean.** Every `.c` the compiler writes for the conformance tests compiles with `$CC -std=c99 -Wall -Wextra -pedantic -Werror` under GCC and Clang, at `-O0` and `-O2`, with `-ffp-contract=off`. Checked by `tests/matrix/run.sh` and by the `compile` and `run` modes of `tests/run.sh`.
2. **Sanitizers.** Every `ok_*` and `trap_*` test of `tests/emit/` and `tests/build/` and the cat cases run with `-fsanitize=address,undefined -fno-sanitize-recover=all` (passed through `SAFEC_CFLAGS`) with no report; leak detection is on.
3. **Headers.** The output includes only the headers of `language.md` §13.3 "Headers in the output" plus, as recorded in Open questions 2, `<math.h>` (for `INFINITY`/`NAN`, Q161), `safec_base.h` and `safec_trap.h`. No POSIX header appears unless a `cinclude` names it.
4. **Wrapping and checks.** `+ - *`, unary `-` and `~` on every integer type (the eight fixed-width types, `usize`, `isize`, `char`, the `c_*` types) wrap (§4.1) with no C signed overflow and no `int` promotion effect; `/` and `%` trap on a zero divisor and on `MIN / -1` and `MIN % -1`; a shift count that is negative or not below the width traps (Q35); `as` follows §4.8 including float-to-integer traps on NaN and range (Q34). Tested exhaustively for 8-bit types against a reference model in `tests/unit/test_lw_chelp_*.c`.
5. **Bounds.** An index of any integer type is compared by mathematical value with the length (§4.3 "Index type"); a failing index traps with `index N out of range for length L` (Q160). `--f-disable-boundscheck` removes only the bounds checks.
6. **Types** (§2.4, §4.3 to §4.3d, §4.4, §9.5): structs keep field names and order; `[N]T` is a struct holding the C array except as a field of a C-ABI struct; `[0]T` and a field-less struct are one-byte structs (Q68); slices and `str` are `{ptr, len}` structs; tuples have members `_0`, `_1`; enums are a tag (`uint8_t`, `uint16_t` or `uint32_t` by variant count, Q50) plus a union with one struct per payload variant; plain enums keep integer meaning; `char` is `uint32_t`; `void` payloads have no storage (Q126); closures and function pointers follow §9.5 and §4.6.
7. **Names** (§6.8, Q70). The mangled names of the two examples of §6.8 are produced byte for byte (`sc_U4geomU6shapesU2scT6CircleM4area`, `sc_U4mainU2scF3int`); foreign names, `main` and `pub extern "C"` names stay exact; locals, parameters, labels and fields that are C keywords, reserved identifiers, `sc_`-prefixed or defined by an included header become `sc_X` plus the name; `safec --demangle` reverses every mangled name the compiler emits (round trip tested over all names of the emit tests).
8. **Linkage** (§6.8, `generics.md` §1, Q71). Each instantiation of a generic function or method, and each inferred private polymorphic function, is one `static` C definition in each unit that uses it, named with its `G...E` encoding; generic type instantiations and helper types are emitted in every using unit with identical tags and members; only non-generic `pub` items have external linkage; private items are `static`. Only entities reachable from `pub` items, `main`, statics and `extern "C"` exports are emitted. Test: two units instantiate the same generic function; `nm` shows no duplicate external symbol and the link succeeds.
9. **Constants** (§6.4, Q155, Q161). A top-level `const` is a C `static const` (a non-const static if the type contains interior mutability); a `var` is a static with no run-time initialiser; struct-literal constants use designated initialisers; finite float constants are hexadecimal float literals, non-finite ones are `INFINITY`, `-INFINITY` and `NAN`, never a division; a string literal is a static `const uint8_t` array with one trailing NUL excluded from `len`.
10. **Layout checks** (Q146, Q158). For every compile-time `sizeof`, `alignof` and `meta.offset_of`, and for the pointer width, `size_t` and each primitive size and alignment the unit mentions, the C output holds `typedef char sc_layout_chk_N[(EXPR == V) ? 1 : -1];`. A failing width check is reported as E405 and a failing layout-model value as E408 naming the type, the target and both values (tested by feeding a target file with wrong values).
11. **Traps** (§14.4, Q160, Q172). Every trap site calls a libsafec routine that composes the one-line report (`FILE:LINE:COL: trap: KIND`, bounds with index and length, explicit with the escaped and truncated message) and calls `sc_platform_trap` then `sc_platform_abort`. The generated code contains neither `stdio.h` nor `abort`. A trap in a `drop` runs no further drop. The exit status of a trapping program is that of `abort` (134 under `sh`).
12. **`#line`** (`modules-and-tooling.md` §4). On by default and off with `--no-line-directives`; every emitted statement maps to the SafeC line of its SIR origin; paths are escaped.
13. **`main`** (§2.3, Q148). Both forms lower to `int main(int argc, char **argv)` whose first statement is `sc_program_init(argc, argv);`; the second form copies `argv` into an automatic array of `argc` (at least 1) elements of `uint8_t *` by value and builds the slice over it; a `void` `main` returns 0.
14. **Foreign declarations** (§13.3, Q65, Q73). Headers named by `cinclude` are included first, in order and in the same form; a name that the C99 library table declares gets its standard header and no prototype; any other foreign name gets exactly one prototype from the SafeC signature; variadic calls pass extra arguments as declared; the unit emits a declaration only for foreign names it uses.
15. **Floating point** (§4.1, Q72, Q172). Each file starts with `#pragma STDC FP_CONTRACT OFF`; the driver passes `-ffp-contract=off` for GCC and Clang; `-ffast-math`, `-Ofast`, `-funsafe-math-optimizations`, `-ffinite-math-only`, `-fassociative-math` and `/fp:fast` anywhere in the options (command line, `SAFEC_CFLAGS`, target file) stop the build with E409 naming the option; an unknown compiler family builds with the warning of `modules-and-tooling.md` §5 in the build report.
16. **Requires.** For each call whose callee has a `requires` clause the emitter emits the run-time trap (`SC_TRAP_REQUIRES`) after the arguments are evaluated and before the body, unless the hook `Emit.discharged(call_id)` says the call is discharged (M7). Default: emit all (`rules.md` B.4).

### Target configuration (parent Requirement 24, Q158)

17. **Target files.** `key = value` lines over a fixed key set; `#` starts a comment; an unknown key, a value of the wrong kind, `poll_interval_ms = 0` and a duplicate key are errors with the file and line. `--target=NAME` resolves `NAME` in the toolchain target directory; a value containing `/` is a user file; the default is the host preset (`linux-x86_64` or `linux-aarch64` by `uname`).
18. **Presets.** `targets/linux-x86_64.target`, `targets/linux-aarch64.target` and `targets/arm32-none.target` exist and parse; their layout-model values equal what GCC reports for the host (tested for the host preset by compiling the generated layout checks).
19. **Overrides.** `--endian`, `--ptr-bits`, `--usize-bits`, `--freestanding`, `--release`, `--gc-binding`, `--thread-binding`, `--os-binding` and `--math-binding` change the matching fields; every override also exists as a target-file key.
20. **Configuration hash.** One SHA-256 over a canonical text of all fields, the C compiler identity, the SHA-256 of its predefined-macro set (`-dM -E`), the floating-point flags, the release flag, the test-mode flag and the C99 table hash. It is deterministic and changes when any one of them changes (a test flips each field).
21. **`std/target` constants.** `target_const(cfg, "ARCH")` and the other names of `target.md` §3 give the values M2's `when` needs, `HAS_THREADS` from `SC_THREAD_PARALLEL` of the selected thread binding and the OS capabilities from the selected OS binding; with `os = none` or `hosted = false` all OS capabilities are false.

### Interfaces and build (parent Requirements 22, 23)

22. **`.sci` full write.** The interface holds, as versioned text sections, every section of `language.md` §2.1 and `modules-and-tooling.md` §5: exports (M2), satisfactions with full argument tuples, inline bodies of `pub` generics and `fn @`, embed records (resolved path, length, SHA-256), the whole configuration and its hash, the C compiler identity and macro-set hash, floating-point flags, source hash, hashes of the interfaces read, the list of external C names defined, the layout checks, and per-function capability summaries. `safec compile` writes it next to `FILE.c` (or into `--outdir`).
23. **Staleness** (§5, Q158, Q145). An interface is stale when its source hash, any recorded dependency hash, any embed record (re-resolved) or the configuration hash differs; a configuration mismatch rebuilds; E404 is raised instead of rebuilding with `--no-rebuild`; E406 is raised when a unit cannot be rebuilt (prebuilt object, no source) and configurations differ. Tests change each input in turn.
24. **`safec build MAIN.sc [-o PROG]`** compiles every missing or stale unit of the import closure in dependency order, compiles each `.c` with the configured C compiler, runs the program checks, generates `sc_program_init`, links, and exits 0, 1 or 2 per `rules.md` D.2. **`safec link`** does the last three steps over compiled units. `SAFEC_CFLAGS` and `--cflags` reach the C compiler (E409 check applies).
25. **Program checks owned by M6.** Uniqueness of external C names across units (reported with both units named, E406) and equality of the `prelude/laws.sc` hash recorded in every unit (`rules.md` B.9). The check table also has slots for coherence, proof dependencies and the gate (M7, M8). No executable is written when a check fails.
26. **Linked set and `sc_program_init`** (Q148, Q158). The set is selected ∩ used, computed from the per-function summaries over the functions reachable from `main`, plus a thread binding (`single` when nothing else) when an OS binding is used. The generated C file defines `void sc_program_init(int argc, char **argv)` and calls `sc_gc_init()`, `sc_thread_init()` and `sc_os_init(argc, argv)` in that order for the linked bindings only, casts unused parameters to `void`, and references each linked binding's ABI object (`sc_thread_abi_1`, `sc_os_abi_1`) so a mismatch fails at link (E406).
27. **Hooks and `mem*`.** The link adds libsafec's hosted `sc_platform_trap` and `sc_platform_abort` when the program has a trap site and the target is hosted, and the four freestanding `mem*` functions unless `c_mem` is true. A missing hook on a freestanding target is E406 naming the hook (read from the linker's error text).
28. **Build report.** Lists the configuration, the C compiler and flags, the linked bindings and the math binding, the name and SHA-256 of `prelude/c99.sc` and `prelude/laws.sc`, embedded files with size and hash, and the contraction warning for an unknown compiler family. `--report=FILE` writes it.

### libsafec (parent Requirement 25, M6 part)

29. **Headers.** `runtime/include/safec_base.h`, `safec_platform.h`, `safec_trap.h`, `safec_thread.h`, `safec_os.h`, `safec_gc.h` and `safec_math.h` each compile alone under `-std=c99 -pedantic -Werror`, include only `<stddef.h>` and `<stdint.h>` (and another `safec_*.h`), and declare only names starting with `sc_` or `SC_` (`bindings.md` §1.1). A per-binding header (`runtime/thread/single/safec_thread_conf.h`, `runtime/os/posix/safec_os_conf.h`, `runtime/os/stdc/safec_os_conf.h`) supplies sizes and capability macros and is found by `-I`.
30. **One function per object.** Every function of `runtime/` is in its own `.c`; linking a program that references one function pulls in one object of that archive (test with the link map).
31. **Trap and platform.** `sc_trap*` produce the lines of Requirement 11 (escape of C0 bytes and DEL as `\xNN`, 1024-byte truncation with `...`, no allocation); the hosted hooks write with `fwrite` and call `abort`; `memcpy`, `memmove`, `memset` and `memcmp` are correct (tested with the names redefined) and are compiled so the optimiser does not turn them into calls to themselves.
32. **Minimal `single`.** `sc_thread_init`, `sc_thread_abi_1` and the six hooks (`sc_task_cancelled`, `sc_task_budget_ms`, `sc_task_on_cancel`, `sc_task_off_cancel`, `sc_task_slot`, `sc_task_slot_dtor`) behave as `bindings.md` §2.4 and §2.6 state for a program without scopes.
33. **OS bindings.** The `posix` binding implements every function of `bindings.md` §3.7 and of the tables in `fs.md` §9, `process.md` §9, `net.md` §9 and `time.md` §9 with the status scheme of §3.2, the environment snapshot (Q174), WTF-8 pass-through, the buffer protocol, and the wake-object cancellation pattern of §3.4 (inert under `single`). The `stdc` binding implements the C99 profile of `os.md` §9.1 (arguments, `getenv`, signal polling, `system`, wall clock in whole seconds, no-op stdio lock).

### Conformance (parent Requirement 29)

34. **cat.** `safec build spec/examples/cat.sc -o cat` builds under `--strict-c` (adds `-Wall -Wextra -pedantic -Werror`), and `tests/cat/run.sh` passes the eight cases of the prototype's `tests/m3` (stdin, `-`, one small file, 100 KB file, two files, empty file, 10-byte file, missing file with exit 1 and the name on stderr), plain and under ASan and UBSan.
35. **Q rows.** Every test of M6 carries `// q:` lines for the rows it covers; `make qcheck` reports no uncovered row among Q50, Q68, Q70, Q71, Q72, Q146, Q148, Q155, Q158, Q160, Q161, Q172 (observable parts) except those listed as waived in Open questions.
36. **Build discipline.** Each stage ends with `make -C compiler test` green; new C follows the repo conventions (C11 for the compiler, C99 for `runtime/` and generated code, short Unix names, no comments that restate code, no mention of plan files in code).

## Design / Approach

### Stage map

```
         src/lower  (emitter)                         src/driver (target, cc, build, link, .sci)         runtime/  (libsafec)
M6a  layout model, target config, cc probe  --------------------------------------------------------------
M6r1                                                                                                       headers, trap, platform, mem, min. single
M6b  foundations: mangle, cnames, cwriter, #line, layout checks, literals, arithmetic helpers
M6r2                                                                                                       posix + stdc OS bindings
M6d1                                             compile/build/link, .sci sections, link checks, program init
M6c1  (needs M3 M4 M5)  mono, C types, SIR emission, driver glue for `compile`
M6c2                    intrinsics, drop glue, closures, trait objects, requires, foreign, main
M6d2                                             unit pipeline, satisfactions and inline bodies in .sci, summaries
M6e   conformance: cat, matrix, error codes, Q rows, docs
```

### Decisions

**D1. SIR to C is a goto program.** One C function per SIR body. Locals are declared at the top of the function, every one zero-initialised (a policy of the emitter, not a language rule, so `-Wmaybe-uninitialized` never fires), and each basic block that is a jump target is a label `sc_bbN:`; terminators become `goto`, `if (c) goto A; else goto B;`, `switch` with one `goto` per case, `return`, or a noreturn trap call. Locals never read get `(void)x;`, parameters never read too (`-Wunused-parameter` is in `-Wextra`), and a label is emitted only if targeted. Rationale: SIR already linearised evaluation order (§7.5), match lowering, drops and defers, so C expression nesting buys nothing and every C evaluation-order question disappears. `match` on integers needs no special case because M3/M5 already produce `switch` terminators; the C `switch` is the emitted form (§8.4). The zero-initialiser form (`= {0}` on nested aggregates, versus a `static const` zero object) is decided by `test_lw_zeroinit.c` under `-Wall -Wextra -pedantic -Wmissing-braces` on both compilers; the emitter uses whichever passes (b46).

**D2. One adapter header.** `src/lower/view.h` is the only header through which `src/lower/*.c` reach `sir/sir.h` and `sema/hir.h`; the other `src/lower` headers include `sema/types.h` (and `sir/sir.h` for prototypes only). It holds static inline accessors with `lv_` names over M3 to M5 (local count and types, blocks, statements, terminators, places and projections, operands, constants, origin spans). The M5 and M3 plans are written in parallel, so the names are reconciled once, in task c01. Everything else in `src/lower/` speaks `lv_*` and the types of `layout.h`, `cint.h`, and `Type *`.

**D3. Monomorphiser.** `mono.c` keeps a worklist of instances keyed by (definition id, tuple of `Type *` arguments). Types are hash-consed (M3), so the key is a pointer tuple and equality is pointer equality. The generic SIR body is not copied: the emitter reads each type through `mono_ty(m, t)` which applies the current substitution (`ty_subst`), and the emitted C name comes from the instance key (Q70 `G...E`). Roots of a unit: its `pub` non-generic functions and statics, `main`, `pub extern "C"` exports, and the bodies of test items in test mode. New instances found while emitting a body (call targets, drop glue, vtables, closure entry functions, constants) are appended to the worklist; an instance already present is a name lookup. A generic body defined in an imported unit is rebuilt into SIR from the inline HIR of the `.sci` (`sir_build_body`, no borrow check, because the body was checked once at its definition). Per-kind substitution hooks (`mono_register_subst`) let M9 add its SIR kinds. Instances are `static`; their types are emitted in every using unit (Q71).

**D4. Helpers and traps.** Operations C leaves undefined or implementation-defined are emitted as `static inline` helpers, once per unit and per (operation, type) through `cw_once`, with names built by the mangler (`sc_H...` is the reserved kind `H`, so a helper never clashes with a user entity or with libsafec's lower-case names): `sc_H3div3i32(a, b, file, line, col)`, shifts, `as` conversions of §4.8 (a table by source and target kind), float to integer, checked index. Wrapping `+ - *`, `-`, `~` are inline expressions through the unsigned type of at least 32 bits, as in the prototype (lower.c:784 to 800), so `int8_t + int8_t` never reaches `int` promotion. The helpers call `sc_trap*` from `safec_trap.h`. `file` is a per-unit `static const char sc_H4file[]` with the display path. This follows Q160 ("a libsafec routine formats integers") and §14.4 and is logged in Open questions 1 because `bindings.md` §1.1 lists no `sc_trap*` name.

**D5. Type lowering table.** `ctype.c` maps each `Type` to a C spelling and a definition record `{tag, members, deps[]}`; `ctype_order.c` forward-declares every tag and defines types in by-value dependency order (pointers need only the forward declaration). Spellings: `i8..u64` and `usize`/`isize` and the `c_*` types per §4.1 and §13.2; `bool` from `<stdbool.h>`; `char` as `uint32_t`; `own/ref/mut/gc/ptr(T)` as `T *` or `const T *` (a write through a `ref` to an interior-mutable type casts, Q155; `restrict` is never emitted); `ref/mut/own/gc` of a function type as the closure structs of §9.5; `slice(T)` and `slice_mut(T)` as one struct per element type `{T *ptr; size_t len;}`; `str` as one struct `{const uint8_t *ptr; size_t len;}`; arrays as `struct { T a[N]; }`; tuples `_0`..; enums `{uint8_t tag; union {...} u;}`; unions as C unions; function pointers as typedefs of the C function-pointer type. Helper type names use the `H` mangling kind and are identical in every unit.

**D6. Names and linkage.** `mangle.c` builds names from a component list (`mg_unit_path`, `mg_comp`, `mg_gen_begin/_arg_*/_end`) so tests need no `Type`; `names.c` (M6c1) maps items and instances to components through `view.h`. Identifier length is the length of the encoded text (so `my-lib.sc` gives `U6my_2dlibU2sc`, Open question 4). `cnames.c` decides `sc_X` escaping against four sets: C99 keywords, reserved identifiers (`_` plus uppercase or `_`, `__`), the `sc_` prefix, and names the output's headers define (a static table for the always-included headers in `cnames_std.c`, plus the declared names and macros M2's `cinclude` reports). Exported names of `pub extern "C" fn` are checked by M2 (E402) and kept.

**D7. Constants.** `consts.c` turns an M2 `CtVal` tree into a C initialiser: integers with the right suffix and the `(-MAX-1)` spelling for each signed minimum (the prototype review found the `INT_MIN` literal bug), floats as `%a` hexadecimal literals that round-trip, `INFINITY`/`-INFINITY`/`NAN`, strings as `{0x68, 0x69, 0}` initialiser lists (no char signedness or escape issues, NUL-safe), aggregates with designated initialisers.

**D8. Layout model and checks.** `layout.h` has the model (`LayoutModel`: size and alignment per primitive, from the target file), the C struct rule (`layout_struct`, `layout_union`, `layout_enum`), and `layout_type` over a small ops vtable (`LayoutTypeOps`) so it can walk M3's `Type` without including it; M2's compile-time interpreter uses it for `sizeof`, `alignof` and `meta.offset_of`. `cwriter` registers every claim as `LayoutChk {id, kind, c_expr, expect, what}` and prints it as a typedef in the CHECKS section; the `.sci` keeps the list (`sci_layout.c`). When the C compiler rejects the file, `ccerr.c` finds `sc_layout_chk_N` in the diagnostic text (GCC and Clang both print the identifier), looks the id up, and reports E405 (width checks) or E408 (model values) with the type, target and both values; any other C error is E405 with the compiler text attached.

**D9. Target configuration.** `target.h` (`TargetCfg`) is plain data built from presets, files and options through one key table (`target_keys.c`), so the file, the options and `target_const` cannot drift. Bindings are names or paths; `target_caps.c` has built-in capability tables for the reference bindings (`posix`, `stdc`, `none`, `single`) and reads `SC_THREAD_PARALLEL`, `SC_HAS_CLOCK` and the OS macros from the binding header (`cc -dM -E`) for a `PATH` binding. `ccprobe.c` probes with `$CC -dM -E -x c /dev/null`, which gives the family (`__clang__`, `__GNUC__`, `_MSC_VER`), version and the macro-set hash. The configuration hash is M2's `iface_config_hash` (one implementation, key-sorted `key=value` text); M6 contributes only the C-compiler identity text (`cc_canon.c`). The thread-binding default of a preset falls back to `single` when `libsafec_thread_<name>.a` is not built (`bindings.md` §2.6), with a note in the report.

**D10. `.sci` sections.** Text, versioned, one section per concern so staleness and link checks read only what they need: `[source]`, `[deps]`, `[config]`, `[embed]`, `[layout]`, `[cexports]`, `[summary]` (M6d1), `[sat]`, `[inline]` (M6d2); exports are M2's. M2's `interface.c` owns the file framing and calls the section functions of `src/driver/sci_ext.h`. Inline bodies of `pub` functions that pass C.5 are written through a predicate that is false until M7 supplies `c5_admissible`.

**D11. Build and link.** `build_plan.c` computes the import closure from interfaces (M2 `modules.h`), the topological order and staleness; `build_run.c` compiles each stale unit by running a fresh `Session` through `unit_compile` (D12), then `cc -c`; `link_set.c` computes the linked set from `[summary]` sections: each function lists the capabilities it uses directly (leaf rule: a call to a foreign or intrinsic function whose C name has a binding-family prefix, Open question 5) and its callees; the closure from `main` gives the set; `link_init.c` writes the C text of `sc_program_init`; `link_chk.c` runs the check table; `link_run.c` assembles objects, archives (trap, platform when hosted and trap sites exist, mem unless `c_mem`, thread and OS per linked set), foreign objects and runs the linker. Archive search is in `paths.c`: `$SAFEC_HOME`, else relative to the executable, `build/` in a development tree.

**D12. Unit pipeline file.** `src/driver/unit_pipe.c` runs steps 5 to 8 of §2.2 after M2 to M4's stages: borrow check (M5), unsafe check (M5), the proof hook (M7 adds one guarded line), lowering, `.c` and `.sci` write. It is a stage function in M0's `Stage` table (`pipeline.c`).

**D13. libsafec layout.** `runtime/<group>/<name>/*.c` is one archive per directory, `build/libsafec_<group>_<name>.a`, one object per `.c`; a sibling `common/` directory of the group is added to each archive (M9 uses it). The groups of M6: `trap`, `platform`, `mem`, `thread/single`, `os/posix`, `os/stdc`. The atomic operations of M9 use a template mechanism the Makefile rule supports (a file `atomic_X.c` compiled for each width with `-DSC_W=n`). Compile flags: `-std=c99 -Wall -Wextra -pedantic -Werror -O2 -g` and, for `os/posix`, `-D_GNU_SOURCE`; `mem` adds `-fno-builtin -fno-tree-loop-distribute-patterns` where supported. The archives that `safec build` links are built without sanitizers; runtime unit tests (`tests/rt/`) compile the same sources with `-fsanitize=address,undefined` into a separate directory.

### C99 conformance checklist (from prototype-results §§1 to 14 and the review)

The emitter and the helpers obey these, each with a test in M6b or M6c1:
1. No C signed overflow: wrap through unsigned (lower.c:784 to 800); the unsigned→signed conversion after wrapping is implementation-defined, not undefined, and §0.3 assumes two's complement.
2. Shifts and division through the checked helpers (lower.c:802 to 851); `as` through tested conversions (§4.8), never a bare C cast where the value can be out of range.
3. Spell signed minimum literals as `(-MAX-1)`; suffix 64-bit literals `ULL`/`LL`.
4. Fully parenthesise generated expressions (`-Wparentheses`); cast the result of every discarded expression to `void` (`-Wunused-value`).
5. Emit only reachable functions, used locals and targeted labels (`-Wunused-function`, `-Wunused-variable`, `-Wunused-label`); never leave a non-void function without `return` or a noreturn call (`-Wreturn-type`; `SC_NORETURN` is defined by `safec_base.h`).
6. Foreign prototypes only for names no header declares; no POSIX header unless named; `restrict` dropped (lower.c:122 table, §11 of the results).
7. Zero-length arrays and empty structs as one-byte structs; no empty initialiser `{}`; no VLA except the `argv` copy; no `typeof`, no statement expressions, no designated array initialisers beyond C99.
8. External names are at most as long as the toolchains accept; C99 only promises 31 significant characters for external identifiers (Open question 8).
9. `main` copies `argv` (the prototype cast it, lower.c:1460).

### What carries over from the prototype

Knowledge, not code: the wrapping and trap helper shapes, the C99 library table idea (now `prelude/c99.sc` from M2/M4), the `ent_find` once-per-key helper pattern (now `cw_once`), the cat checks (`tests/m3/run.sh` is ported to `tests/cat/run.sh`), the sanitizer pass idea (`tests/san/run.sh`, now in `tests/matrix/run.sh`). The prototype's drop and loop handling (`scope_drop`, `loop_jump`, lower.c:560 to 680) is replaced by SIR's explicit drops and CFG.

## Interfaces

Includes use the M0 style (`"lower/mangle.h"`, `"driver/target.h"`, base headers by bare name). All structs below are written out so the stages can start from them; field layouts may gain members but not lose or rename any.

### Owned: `runtime/include/safec_*.h` (stage M6r1, spec `bindings.md`)

```c
/* safec_base.h */
#include <stddef.h>
#include <stdint.h>
#if defined(__GNUC__) || defined(__clang__)
#define SC_NORETURN __attribute__((noreturn))
#else
#define SC_NORETURN
#endif
#define SC_ALIGNOF(T) offsetof(struct { char c; T t; }, t)
typedef union { long double ld; void *p; void (*fp)(void); uint64_t u; double d; } sc_max_align_t;

/* safec_platform.h */
void sc_platform_trap(const uint8_t *msg, size_t len);           /* one line, ends with \n, may be called from any thread */
SC_NORETURN void sc_platform_abort(void);
int sc_platform_entropy(uint8_t *buf, size_t n);                  /* optional, entropy = hook */

/* safec_trap.h: the routines generated code calls (D4) */
typedef enum { SC_TRAP_DIV_ZERO = 1, SC_TRAP_DIV_OVERFLOW, SC_TRAP_REM_ZERO, SC_TRAP_REM_OVERFLOW,
               SC_TRAP_SHIFT, SC_TRAP_FLOAT_CONV, SC_TRAP_INT_CONV, SC_TRAP_REQUIRES,
               SC_TRAP_KEY_ABSENT, SC_TRAP_DROP, SC_TRAP_ALLOC, SC_TRAP_UNREACHABLE,
               SC_TRAP_OVERFLOW, SC_TRAP_BOUNDS } sc_trap_kind;
typedef struct { uint64_t mag; int neg; } sc_val;                  /* a signed or unsigned operand for messages */
static inline sc_val sc_val_u(uint64_t v) { sc_val r; r.mag = v; r.neg = 0; return r; }
static inline sc_val sc_val_s(int64_t v) { sc_val r; r.neg = v < 0; r.mag = r.neg ? 0 - (uint64_t)v : (uint64_t)v; return r; }
SC_NORETURN void sc_trap(const char *file, unsigned line, unsigned col, int kind);
SC_NORETURN void sc_trap_bounds(const char *file, unsigned line, unsigned col, sc_val idx, uint64_t len);
SC_NORETURN void sc_trap_op(const char *file, unsigned line, unsigned col, int kind, const char *what,
                            int nvals, sc_val a, sc_val b);       /* overflow and requires with operands, Q160 */
SC_NORETURN void sc_trap_explicit(const char *file, unsigned line, unsigned col, const uint8_t *msg, size_t len);
SC_NORETURN void sc_trap_startup(const char *binding, const char *reason);   /* "startup: OS binding init failed: ..." */
SC_NORETURN void sc_trap_stub(const char *family);                /* M8 none stubs */
SC_NORETURN void sc_trap_deadlock(const char *what);              /* single binding (M9) */
```

`safec_thread.h` declares exactly the names, types and macros of `bindings.md` §2.1 to §2.4 and includes `safec_thread_conf.h` from the binding directory (`SC_*_SIZE`, `SC_THREAD_PARALLEL`, `SC_HAS_CLOCK`, `SC_HAS_LOCK_FREE_ATOMIC64`, which M9's plan also names). `safec_os.h` declares `sc_handle_t`, the `SC_E_*` kinds, `sc_os_*`, `sc_env_*`, `sc_sig_*`, `sc_stdio_*`, and the structs and functions of the fs, proc, net and time tables (`sc_stat`, `sc_dirent`, `sc_dir_t`, `sc_child_t`, `sc_proc_spec`, `sc_bytes`, `sc_sockaddr`, `sc_fs_*`, `sc_proc_*`, `sc_io_wait_any`, `sc_net_*`, `sc_time_*`) and includes `safec_os_conf.h` (the `SC_HAS_*` macros). `safec_gc.h` is complete when M6 writes it, so M6's lowering of `gc.*` and of a GC-carrying `box`, M8's adapter and M10's Dyn runtime all use one set of names (bindings.md §4.2 to §4.4 leave them open; these are the fixed choice):

```c
void  sc_gc_init(void);
void *sc_gc_alloc(size_t n);                              /* traps on exhaustion */
void *sc_gc_try_alloc(size_t n);                          /* NULL on exhaustion */
void *sc_gc_alloc_traced(size_t n);                       /* may contain GC pointers */
void *sc_gc_try_alloc_traced(size_t n);
void  sc_gc_free_traced(void *p);
void  sc_gc_thread_register(void);
void  sc_gc_thread_unregister(void);
```

M6 only declares them (and the `none` GC binding traps through `sc_trap_stub("gc")`); M8 implements them. `safec_math.h` declares the math binding interface, the `sc_math_*` and `sc_math_*f` names of `bindings.md` §5.2; M8 implements them and may only add declarations.

### Owned: `src/driver/target.h`, `ccdrv.h`, `paths.h` (stage M6a)

`TargetCfg` itself is declared in M2's `src/sema/tcfg.h` (M2 owns it, the host preset and the single configuration-hash implementation `iface_config_hash`). The fields below are the set M6 needs; task a02 EDITs `tcfg.h` to add any field M2 does not yet have, and `target.h` declares only the loader, capability and constant API over M2's struct. Every key goes through M2's `tcfg_set`; M6's target-file parser feeds it.

```c
typedef enum { ARCH_X86, ARCH_X86_64, ARCH_ARM32, ARCH_AARCH64, ARCH_RISCV32, ARCH_RISCV64, ARCH_WASM32, ARCH_OTHER } Arch;
typedef enum { OS_FREESTANDING, OS_LINUX, OS_MACOS, OS_WINDOWS, OS_FREEBSD, OS_NETBSD, OS_OPENBSD, OS_OTHER } OsKind;
typedef enum { END_LITTLE, END_BIG } Endian;          /* variant order = std/target enums, spec/lib/target.md §3 */

typedef struct TargetCfg {
    char *name;                                        /* preset name or file path */
    Arch arch; OsKind os; Endian endian;
    uint32_t ptr_bits, usize_bits;
    bool hosted, debug, test_mode;
    char *gc, *thread, *osb, *math;                    /* binding names or PATHs; gc "none" by default */
    bool c_setjmp, c_stdio, c_stdlib, c_time, c_mem, entropy_hook;
    uint32_t poll_interval_ms;                         /* default 10, 0 is an error */
    LayoutModel lm;                                    /* layout.h */
    char **cflags; size_t ncflags;                     /* from the file, appended to the C compiler line */
    char **link;   size_t nlink;                       /* foreign objects and libraries named in the file */
} TargetCfg;

typedef union { bool b; uint32_t u; int e; } TargetVal;                /* e: variant index of Arch, Os, Endian */
typedef struct { enum { TC_BOOL, TC_U32, TC_ARCH, TC_OS, TC_ENDIAN } kind; TargetVal v; } TargetConst;

bool target_load(const Paths *p, const char *name_or_path, TargetCfg *out, Diags *d);   /* preset or file; NULL name = host */
bool target_parse_text(const char *text, size_t n, const char *origin, TargetCfg *io, Diags *d);
bool target_set(TargetCfg *c, const char *key, const char *val, char *err, size_t errn);
bool target_apply_options(TargetCfg *c, const Options *o, Diags *d);                    /* --endian ... --os-binding */
bool target_cap(const TargetCfg *c, const char *name);                                  /* "HAS_GC", "HAS_CLOCK", ... */
bool target_const(const TargetCfg *c, const char *name, TargetConst *out);              /* every constant of target.md §3 */
void target_cc_canon(const CcInfo *cc, Sb *out);   /* C-compiler identity text; M2's iface_config_hash hashes it with the TargetCfg keys */
void target_free(TargetCfg *c);

typedef enum { CC_UNKNOWN, CC_GCC, CC_CLANG, CC_MSVC } CcFamily;
typedef struct { CcFamily fam; char *path, *name, *version; int major, minor; char macro_hash[65]; } CcInfo;
typedef struct { int status; char *out, *err; size_t nerr; } CcRun;                    /* status: exit code, 128+sig, or -1 */
bool cc_probe(const char *cc, CcInfo *out, Diags *d);
int cc_run(char *const argv[], CcRun *r);                                              /* fork/exec, capture stdout and stderr */
const char *const *cc_fp_flags(const CcInfo *c, size_t *n);                            /* {"-ffp-contract=off"} for GCC, Clang */
const char *cc_refused(size_t argc, const char *const *argv);                          /* offending option or NULL (E409) */

typedef struct { char *root, *target_dir, *std_dir, *prelude_dir, *rt_include, *rt_lib; } Paths;
bool paths_find(const char *argv0, Paths *out);                                        /* $SAFEC_HOME, exe-relative, dev tree */
char *paths_rt_archive(const Paths *p, const char *group, const char *name);            /* NULL if not built */
```

Target-file key set (documented in `docs/target-format.md`, spellings are Open question 3): `arch os endian ptr_bits usize_bits hosted debug gc_binding thread_binding os_binding math c_setjmp c_stdio c_stdlib c_time c_mem entropy poll_interval_ms cflags link` and the layout keys `size_<p>` and `align_<p>` for `p` in `i16 i32 i64 f32 f64 ptr fnptr usize isize c_char c_short c_int c_long c_longlong c_ssize bool char`, plus `c_char_signed` and `max_align`.

### Owned: `src/lower/layout.h`, `cint.h` (stages M6a, M6b)

```c
typedef enum { LP_I8, LP_I16, LP_I32, LP_I64, LP_F32, LP_F64, LP_BOOL, LP_CHAR, LP_PTR, LP_FNPTR, LP_USIZE, LP_ISIZE,
               LP_C_CHAR, LP_C_SHORT, LP_C_INT, LP_C_LONG, LP_C_LLONG, LP_C_SSIZE, LP_COUNT } LayoutPrim;   /* unsigned share the signed entry */
typedef struct { uint32_t size, align; } SzAl;
typedef struct LayoutModel { SzAl p[LP_COUNT]; bool c_char_signed, has_c_ssize; uint32_t max_align; } LayoutModel;
typedef struct { uint64_t size, align; uint64_t *off; size_t n; } Layout;           /* off: field offsets, arena-owned */
bool layout_struct(const LayoutModel *m, const SzAl *items, size_t n, Arena *a, Layout *out);  /* C rule; n == 0 gives size 1 (Q68) */
bool layout_union(const LayoutModel *m, const SzAl *items, size_t n, Layout *out);
bool layout_enum(const LayoutModel *m, size_t nvariants, const Layout *payload, Arena *a, Layout *out);  /* tag by count, Q50 */
bool layout_array(const SzAl *elem, uint64_t n, SzAl *out);                         /* n == 0 gives size 1 */
typedef struct LayoutTypeOps {                                                      /* M3 supplies one adapter */
    int  (*kind)(void *cx, const void *ty);         /* LK_PRIM, LK_STRUCT, LK_UNION, LK_ENUM, LK_TUPLE, LK_ARRAY, LK_PTRLIKE, LK_SLICE, LK_FNPTR, LK_CLOSURE, LK_VOID */
    LayoutPrim (*prim)(void *cx, const void *ty);
    size_t (*nfields)(void *cx, const void *ty);
    const void *(*field)(void *cx, const void *ty, size_t i);
    size_t (*nvariants)(void *cx, const void *ty);
    const void *(*variant_payload)(void *cx, const void *ty, size_t i);               /* a tuple type or NULL for no payload */
    bool (*array_len)(void *cx, const void *ty, uint64_t *n);
    const void *(*elem)(void *cx, const void *ty);
} LayoutTypeOps;
bool layout_type(const LayoutModel *m, const LayoutTypeOps *ops, void *cx, const void *ty, Arena *a, Layout *out);

typedef enum { IK_I8, IK_I16, IK_I32, IK_I64, IK_U8, IK_U16, IK_U32, IK_U64, IK_USIZE, IK_ISIZE, IK_CHAR,
               IK_C_CHAR, IK_C_SCHAR, IK_C_UCHAR, IK_C_SHORT, IK_C_USHORT, IK_C_INT, IK_C_UINT,
               IK_C_LONG, IK_C_ULONG, IK_C_LLONG, IK_C_ULLONG, IK_C_SSIZE, IK_COUNT } IntKind;
typedef struct { const char *ctype, *wide; const char *min_c, *max_c; int bits; bool is_signed; } CInt;
const CInt *cint_get(const LayoutModel *m, IntKind k);   /* wide: uint32_t or uint64_t, the unsigned type of >= 32 bits */
```

### Owned: `src/lower/mangle.h`, `cnames.h`, `cwriter.h`, `cconst.h`, `chelp.h` (stage M6b)

```c
typedef struct Mangler Mangler;                              /* M9 uses this name */
typedef enum { MK_UNIT = 'U', MK_FN = 'F', MK_TYPE = 'T', MK_METHOD = 'M', MK_HELPER = 'H' } MangleKind;
Mangler *mg_new(Arena *a);
void mg_reset(Mangler *m);
void mg_unit_path(Mangler *m, const char *canon);            /* "geom/shapes.sc" -> U4geomU6shapesU2sc; '-' -> _2d */
void mg_comp(Mangler *m, MangleKind k, const char *ident);
void mg_gen_begin(Mangler *m);
void mg_arg_type(Mangler *m, const char *mangled_no_prefix); /* a type argument by its own path without "sc_" */
void mg_arg_prim(Mangler *m, const char *name);              /* P3i32 */
void mg_arg_const(Mangler *m, int64_t v, bool is_unsigned);  /* C42, Cn5 */
void mg_gen_end(Mangler *m);
const char *mg_finish(Mangler *m);                           /* "sc_" + encoding, arena-owned */
size_t demangle(const char *name, char *out, size_t cap);    /* unit.Type.method<args>; unmangled names pass through */

bool cname_reserved(const char *id);                         /* keyword, reserved, sc_ prefix, header macro or file-scope name */
const char *cname_escape(Arena *a, const char *id, const NameSet *hdr);   /* "int" -> "sc_Xint" */
NameSet *nameset_new(Arena *a);
void nameset_add(NameSet *s, const char *id);
extern const char *const cnames_std_always[];               /* identifiers of stdint.h stdbool.h stddef.h stdlib.h the output always includes */

typedef enum { CW_INCLUDES, CW_CHECKS, CW_TYPES_FWD, CW_TYPES, CW_HELPERS, CW_FOREIGN, CW_PROTOS, CW_DATA, CW_FUNCS, CW_NSEC } CwSec;
typedef enum { LC_WIDTH, LC_SIZE, LC_ALIGN, LC_OFFSET } LchkKind;
typedef struct { unsigned id; LchkKind kind; char *c_expr; uint64_t expect; char *what; } LayoutChk;   /* what: type, target, text for E408 */
typedef struct Cw Cw;
Cw *cw_new(Arena *a, const SrcMap *sm, const char *display_path, bool line_directives);
void cw_printf(Cw *w, CwSec s, const char *fmt, ...);
bool cw_once(Cw *w, const char *key);                        /* true the first time */
void cw_include(Cw *w, const char *hdr, bool angle);         /* dedupe, keep first order */
void cw_line(Cw *w, CwSec s, Pos p);                         /* #line N "file" when it changes */
unsigned cw_layout_chk(Cw *w, LchkKind k, const char *c_expr, uint64_t expect, const char *what);  /* returns N */
const LayoutChk *cw_checks(const Cw *w, size_t *n);
void cw_write(Cw *w, FILE *out);                             /* sections in CwSec order, FP_CONTRACT pragma first */

const char *cint_lit(Cw *w, IntKind k, uint64_t mag, bool neg);          /* 42u8 -> ((uint8_t)42), minimum spelled (-MAX-1) */
const char *cfloat_lit(Cw *w, double v, bool is_f32);                    /* %a, INFINITY, -INFINITY, NAN */
const char *cstr_bytes(Cw *w, const uint8_t *p, size_t n);               /* "{0x68, 0x69, 0}" body, NUL appended */

/* chelp: expressions and on-demand static inline helpers */
const char *chelp_wrap(Cw *w, IntKind k, char op, const char *l, const char *r);   /* inline expr for + - * */
const char *chelp_neg(Cw *w, IntKind k, const char *x);
const char *chelp_not(Cw *w, IntKind k, const char *x);
const char *chelp_div(Cw *w, IntKind k, bool rem);        /* helper name; (a, b, file, line, col) */
const char *chelp_shift(Cw *w, IntKind val, IntKind cnt, bool left);
const char *chelp_cast_int(Cw *w, IntKind from, IntKind to);              /* NULL when a plain C cast is exact */
const char *chelp_f2i(Cw *w, IntKind to, bool from_f32);
const char *chelp_index(Cw *w, IntKind idx);              /* returns size_t, traps with sc_trap_bounds */
```

### Owned: `src/lower/{view,mono,ctype,names,emit,intrin,glue,closure,vtable,lower}.h` (stages M6c1, M6c2)

```c
typedef struct Emit Emit;                                  /* one per unit; M9 names: Emit, emit_printf, emit_type_name, emit_drop */
typedef struct Mono Mono;
typedef struct { const TargetCfg *cfg; const CcInfo *cc; bool line_directives, test_mode, bounds_checks;
                 const char *display_path; bool (*discharged)(void *cx, uint32_t call_id); void *discharged_cx; } LowerOpts;
typedef struct { Cw *cw; Summary *sum; const CExport *exports; size_t nexports; } LowerOut;       /* c text via cw_write */
int lower_unit(const LowerOpts *o, const SirUnit *u, Arena *a, Diags *d, LowerOut *out);          /* 0 ok */

void emit_printf(Emit *e, const char *fmt, ...);                                  /* into the current function body, tracks #line */
const char *emit_type_name(Emit *e, Type *t);                                     /* C spelling, emits the definition once */
void emit_drop(Emit *e, Type *t, const char *place);                              /* calls (and requests) the drop glue */
typedef void (*EmitStmtFn)(Emit *e, const SirStmt *s);
typedef void (*EmitTermFn)(Emit *e, const SirTerm *t);
void emit_install_stmt(Emit *e, int kind, EmitStmtFn fn);                         /* extension kinds (SIR_EXT_BASE...) */
void emit_install_term(Emit *e, int kind, EmitTermFn fn);

Mono *mono_new(Arena *a, const LowerOpts *o);
typedef Type *(*MonoSubstFn)(Mono *m, const void *node, const Subst *s);
void mono_register_subst(Mono *m, int sir_kind, MonoSubstFn fn);                  /* per-kind substitution table */
const Inst *mono_request(Mono *m, const void *def, Type *const *targs, size_t n); /* idempotent; returns the instance with its C name */
Type *mono_ty(const Mono *m, Type *t);                                            /* substitute the current instance */
const Inst *mono_next(Mono *m);                                                   /* worklist pop, NULL when empty */

typedef struct { const char *name; Type *ty; bool pub; } CExport;                 /* external C names defined, for [cexports] */

typedef struct IntrinDef { const char *unit, *name; void (*emit)(Emit *e, const SirCall *c, const char *dst); } IntrinDef;
const IntrinDef *intrin_find(const char *unit, const char *name);                 /* by (compiler-provided unit, intrinsic name) */
extern const IntrinDef *const intrin_groups[];                                    /* table of arrays, NULL ends each, written once */
```

`view.h` exposes (all `static inline`, `lv_` prefix): `lv_body_*` (local count, local type, param count, return type, block count), `lv_block_*` (statement count, statement i, terminator), `lv_stmt_kind`, `lv_term_kind`, `lv_place_*` (local, projection count, projection kind and operand), `lv_operand_*`, `lv_const`, `lv_origin_pos`, `lv_call_*` (callee kind, callee def, type arguments, destination, next block), and `lv_unit_*` (bodies, statics, test items, imports, foreign declarations with header source).

### Owned: `src/driver/{build,link,sumry,sci_ext,report,unit_pipe}.h`, additions to M2's `cmds.h` (stages M6d1, M6d2)

```c
/* sumry.h: THE summary data model and the @fnsum section writer/reader. M8g adds capability
   analysis (E214, linked set checks) on top of it and must not redefine Summary. */
typedef enum { CAP_THREAD, CAP_OS, CAP_FS, CAP_PROC, CAP_NET, CAP_TIME, CAP_GC, CAP_MATH,
               CAP_C_SETJMP, CAP_C_STDIO, CAP_C_STDLIB, CAP_C_TIME, CAP_COUNT } Cap;
typedef struct Summary Summary;
Summary *summary_new(Arena *a);
void summary_fn(Summary *s, const char *cname);                    /* start a function */
void summary_use(Summary *s, Cap c);                               /* the current function uses c directly */
void summary_call(Summary *s, const char *callee_cname);           /* call edge; taking an address counts */
Cap summary_leaf_cap(const char *foreign_cname);                   /* sc_os_ -> CAP_OS ... or CAP_COUNT */

/* sci_ext.h: sections (M2's interface.c calls them in this order) */
typedef struct { const char *name; int (*write)(FILE *out, const void *unit_ctx); int (*read)(FILE *in, void *unit_ctx, Diags *d); } SciSection;
extern const SciSection sci_sections[];                            /* source deps config embed layout cexports summary sat inline */
bool sci_is_stale(const SciRead *r, const TargetCfg *cfg, const CcInfo *cc, const Paths *p, StaleWhy *why);   /* why: SRC, DEP, EMBED, CONFIG, MISSING */

/* link.h */
typedef struct LinkSet { bool gc, thread, os, math; char *thread_name, *os_name; bool fell_back; } LinkSet;
bool link_set_compute(const Summary *const *units, size_t n, const char *entry, const TargetCfg *c, LinkSet *out);
char *link_init_source(const LinkSet *s);                          /* the C text of sc_program_init */
typedef struct LinkCtx { const BuildPlan *plan; const TargetCfg *cfg; const LinkSet *set; Diags *d; } LinkCtx;
typedef struct { const char *name; int (*run)(LinkCtx *c); } LinkCheck;      /* 0 ok */
extern const LinkCheck link_checks[];                              /* cnames, prelude (M6); coherence, proofdeps, gate (M7, M8 slots) */

/* added to M2's src/driver/cmds.h (no separate cmd.h; M2 already declares cmd_check and cmd_compile) */
int cmd_compile(Session *s);  /* M2 declares it; M6 replaces M2's body with the full pipeline */  int cmd_build(Session *s);  int cmd_link(Session *s);  int cmd_demangle(Session *s);
int unit_compile(Session *s, FileId root, UnitOut *out);           /* steps 5-8 of §2.2; M7 adds the proof hook here */
```

The CLI flags M6 adds to M0's `options.c` table (and the matching `Options` fields, one EDIT task): `-o`, `--outdir`, `--target`, `--endian`, `--ptr-bits`, `--usize-bits`, `--freestanding`, `--release`, `--gc-binding`, `--thread-binding`, `--os-binding`, `--math-binding`, `--cc`, `--cflags`, `--ldflags`, `--link`, `--strict-c`, `--no-line-directives`, `--f-disable-boundscheck`, `--no-rebuild`, `--report`, `--keep-c`, `--emit-c`, `--demangle`; the environment variable `CC`. `SAFEC_CFLAGS` and `--cc-flag` are defined by M8f (it owns the FP-flag policy and the E409 sources); until M8f merges, `ccinv.c` reads `SAFEC_CFLAGS` directly as a provisional default and M8f takes the variable over without changing its meaning.

### Consumes (assumed from MK)

| From | Header: symbol | Used by | Fallback if different |
|---|---|---|---|
| M0 | `base/hash.h`: `Sha256`, `sha256_init/update/final`, `sha256_hex` | config hash, source and embed hashes | none, required |
| M0 | `base/vec.h` (`VEC`, `vec_push`), `base/map.h` (insertion-ordered maps, pointer and string keys) | mono, cwriter, sci | none, required |
| M0 | `base/strbuf.h`: `Sb` (`sb_putc/puts/putn/printf/str/len/free`) | everything that prints | none, M0b provides it |
| M0 | `base/diag.h`: `diag_add` (returns `DiagId`), `diag_note`, `diag_fix`; `Pos{0,0}` accepted as "no position" for build and link errors | E404 to E409 | open question 9 |
| M0 | `driver/options.h` flag table, `driver/session.h` (`Session`), `driver/pipeline.h` (`Stage` table), `main.c` | CLI | EDIT of one row per flag |
| M0 | `tests/run.sh` modes (`compile`, `run`, `trap_`, `// run:`, `// args:`, `// exit:`, `// q:`, `SAFEC_CFLAGS`) and `tests/lib/mode.sh` | tests | task c52 fixes `mode.sh` for `compile` and `run` |
| M2 | `sema/interface.h`: reader and writer with section hooks (`sci_ext.h` is the other half), source hash, list of imported interface hashes | `.sci`, staleness | M6d1 scaffold adapts |
| M2 | `sema/modules.h`: search order, canonical unit path, import closure, include re-resolution | build plan | none, required |
| M2 | `sema/cinclude.h`: per `cinclude` the header text, form (angle or quote) and order, the declared names and macros; per foreign declaration its source (`cinclude`, C99 table, none) | foreign emission, `cnames` | none, required |
| M2 | `ct/ctval.h`: `CtVal` trees for constant and static initialisers, `EmbedRec` list per unit | `consts.c`, `[embed]` | none, required |
| M2 | `std/target` intrinsic constants are read from `target_const` | `when` | M2 plan names the call |
| M3 | `sema/types.h` (`TyCtx`, `const Type *`, `TY_*` kinds, `Type.shape`), `typer.h` (`LayoutTypeOps`, `tc_layout_ops`): hash-consed `Type`, kind accessors, `ty_subst`, `ty_is_copy`, `ty_needs_drop`, field and variant iteration | `view.h`, `ctype`, `layout_type` adapter | adapter only in `view.h` |
| M4 | `sema/generics.h`: `Subst`, instance walk of call targets; `sema/reqs.h`: satisfaction iteration and `Drop` lookup; `prelude/*.sc` intrinsic declarations (the list of names M6c2 implements) | `mono`, `[sat]`, intrinsics | none, required |
| M5 | `sir/sir.h` (names as in M5's Interfaces: `SirBody`, `SirLocal`/`SirLocalDecl`, `SirBlock`, `SirStmt` `ST_*`, `SirTerm` with `cond`/`cond_whole`, `SirRvalue` `RV_*`, `SirOperand`, `SirPlace` with `SirProj` `PJ_*`, `SirTy`; ST_DROP unconditional after elaboration, invariants I1 to I7): `SirUnit`, `SirBody`, `SirLocal`, `SirBlock`, `SirStmt`, `SirTerm`, `SirOperand`, `SirPlace` with projections; statement kinds assign, drop (with flag), storage marks, defer-run marker; terminators goto, branch, switch, call, return, trap, diverge; rvalue kinds use, binop, unop, cast, ref, raw pointer, aggregate (struct, tuple, array, enum variant, closure), len, discriminant, slice range, string literal; origin positions; `SIR_EXT_BASE` | `view.h` | adapter only |
| M5 | `sir_build_body(Ctx*, const HirItem*)` (M2's `HirItem` = `HirDef`) callable without the borrow check for imported generic bodies; a synthesised pure `requires` body per function with a contract | mono, requires | task c01 records the final names |
| M5 | Checks of bounds, division, shifts and conversions are **not** SIR statements (the emitter inserts them); if M5 does emit an `Assert` terminator, `emit_term.c` maps it to the same trap routine | `chelp` | one extra case |
| M7 | `proof_discharged(res, call_id)` | `LowerOpts.discharged` | default: emit every `requires` check |
| M7 | `c5_admissible(fn)` | `[inline]` | false until then |

### Provided to other milestones

- **To M2:** `target_const`, `target_cap`, `target_load`, `layout_type`/`LayoutTypeOps` (compile-time `sizeof`, `alignof`, `meta.offset_of`), `Paths`, the `sci_ext.h` section contract.
- **To M7:** `src/driver/unit_pipe.c` (one guarded hunk for `proof_hook_run`), `LowerOpts.discharged`.
- **To M8:** `Summary` and `summary_leaf_cap`, `link_checks[]` slots, `LinkSet`, `safec_gc.h` and `safec_math.h`, `runtime/os/*` and the none-stub names `sc_trap_stub`, the archive rule in `mk/runtime.mk` (M8a adds fragments, never a second runtime build).
- **To M9:** `Emit`, `emit_install_stmt/term`, `mono_register_subst`, `Mangler`, `target_cap(cfg, "HAS_CLOCK")`, `safec_thread.h` and the minimal `runtime/thread/single/` (M9 owns the directory afterwards), the archive rule with a `common/` sibling.
- **To M10:** nothing new beyond the above.

## Execution plan

Paths are relative to `compiler/`. A header-only scaffold task may exceed 150 changed lines. M6 never edits the `Makefile` (M0 rule: each area adds `mk/<area>.mk`); only `[scaffold]` tasks edit shared driver files (`options.h`, `options.c`, `pipeline.c`, the command table in `main.c`, M2's `cmds.h`); all later rules are wildcards. Tests use M0's runner (`tests/run.sh`, area directories with a `mode` file, `// q:` lines) and the unit harness. The three conventions of runtime tests: `tests/rt/test_<archive>_*.c` links the archive named by its prefix (`core`, `single`, `posix`, `stdc`) and is built with sanitizers by a rule in the Makefile.

### Stage order and overlap

| Stage | Content | Needs | Can run beside | Pool | Tasks | Max width |
|---|---|---|---|---|---|---|
| M6a | target configuration, layout model, C compiler driver | M0, M2a (`tcfg.h`) | M6r1 | 6 | 24 | 13 |
| M6r1 | libsafec headers, trap, platform, `mem*`, minimal `single` | M0 | M6a | 5 | 17 | 6 |
| M6b | emission foundations: mangling, C names, writer, literals, helpers | M6a | M6r2, M6d1 | 6 | 27 | 16 |
| M6r2 | `posix` and `stdc` OS bindings | M6r1 | M6b, M6d1 | 6 | 31 | 21 |
| M6d1 | `.sci` data sections, staleness, build plan, link, `sc_program_init`, CLI | M6a, M6r1, M2 | M6b, M6r2 | 5 | 28 | 17 |
| M6c1 | mono, C types, names, constants, SIR emission, `compile` glue | M3, M4, M5, M6a, M6b, M6d1 | none | 6 | 40 | 22 |
| M6c2 | intrinsics, drop glue, closures, trait objects, requires, foreign, `main` | M6c1 | M6d2 | 6 | 33 | 19 |
| M6d2 | unit pipeline, satisfactions and inline bodies in `.sci`, summaries | M6c1, M4 | M6c2 | 3 | 15 | 8 |
| M6e | conformance: cat, matrix, error codes, Q rows, docs | all | none | 4 | 16 | 13 |

Total 231 tasks. **Waves:** (1) M6a with M6r1; (2) M6b, M6r2 and M6d1 together; (3) after M3 to M5 merge, M6c1; (4) M6c2 with M6d2; (5) M6e. Waves 1 and 2 need no SIR, so they run while M1 to M5 are in progress. M6c1's `[scaffold]` task c01 needs only the headers of M3 and M5, so the orchestrator may start it as soon as those scaffolds merge.

**Critical path:** M5 merged → M6c1 (scaffold → code-1 → code-2 → test → review) → M6c2 → M6e. M6d2 runs beside M6c2. Everything before M6c1 is off the critical path if it finishes before M5.

Batch order inside every stage is `[scaffold]` → `[code-1]` → `[code-2]` → `[test]` → `[review]`; fix batches are added at run time. `done when` is `make -C compiler` unless stated; test tasks use `make -C compiler test` or the named script.

### Stage M6a: target configuration, layout model, C compiler driver

Pool 6. Widths: scaffold 2, code-1 13, code-2 2, test 7, review 1.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| a01 | scaffold | CREATE `tests/unit/cctest.h` (helpers: write a C string to a temp file, run `$CC` with flags, capture diagnostics, run the result) | none | `make -C compiler` |
| a02 | scaffold | CREATE `src/lower/layout.h`, `src/driver/target.h`, `src/driver/ccdrv.h`, `src/driver/paths.h` (declarations exactly as in Interfaces); EDIT M2's `src/sema/tcfg.h` (add any `TargetCfg` field listed in Interfaces that M2 lacks) | none | `make -C compiler` |
| a10 | code-1 | CREATE `src/driver/target_parse.c` (`target_parse_text`: lines, comments, key kinds, errors with file and line) | a02 | `make -C compiler` |
| a11 | code-1 | CREATE `src/driver/target_keys.c` (the one key table: name, kind, setter, getter, option spelling; `target_set`, `target_free`) | a02 | `make -C compiler` |
| a12 | code-1 | CREATE `src/driver/target_preset.c` (`target_load`: toolchain target dir, path with `/`, host by `uname`) | a02 | `make -C compiler` |
| a13 | code-1 | CREATE `src/driver/target_caps.c` (`target_cap`, `target_const`, built-in tables for `posix`, `stdc`, `none`, `single`, PATH probing through `cc -dM -E`) | a02 | `make -C compiler` |
| a14 | code-1 | CREATE `src/driver/cc_canon.c` (`target_cc_canon`; the configuration hash itself is M2's `iface_config_hash`) | a02 | `make -C compiler` |
| a15 | code-1 | CREATE `src/driver/ccrun.c` (`cc_run`: fork, exec, capture, signal status) | a02 | `make -C compiler` |
| a16 | code-1 | CREATE `src/driver/ccprobe.c` (`cc_probe`: family, version, macro-set hash) | a02 | `make -C compiler` |
| a17 | code-1 | CREATE `src/driver/ccflags.c` (`cc_fp_flags`, `cc_refused` with the six refused options) | a02 | `make -C compiler` |
| a18 | code-1 | CREATE `src/driver/paths.c` (`paths_find`, `paths_rt_archive`) | a02 | `make -C compiler` |
| a19 | code-1 | CREATE `src/lower/layout_model.c` (defaults, `cint` inputs, accessors) | a02 | `make -C compiler` |
| a20 | code-1 | CREATE `src/lower/layout_struct.c` (`layout_struct`, `layout_union`, `layout_array`) | a02 | `make -C compiler` |
| a21 | code-1 | CREATE `src/lower/layout_type.c` (`layout_type` over `LayoutTypeOps`) | a02 | `make -C compiler` |
| a22 | code-1 | CREATE `targets/linux-x86_64.target`, `targets/linux-aarch64.target`, `targets/arm32-none.target` | a02 | `make -C compiler` |
| a30 | code-2 | CREATE `src/driver/target_args.c` (`target_apply_options`: option to key mapping, `--freestanding` implications: `hosted = false`, `c_mem = false`, `os = none`) | a11, a12 | `make -C compiler` |
| a31 | code-2 | CREATE `src/lower/layout_enum.c` (`layout_enum`: tag by variant count, union of payloads, one struct per variant) | a20 | `make -C compiler` |
| a40 | test | CREATE `tests/unit/test_drv_target.c`; CREATE `tests/target/` fixtures (`ok_*.target`, `err_unknown_key.target`, `err_poll0.target`, `err_dup.target`) | a10..a12, a22, a30 | `make -C compiler test` |
| a41 | test | CREATE `tests/unit/test_drv_caps.c` (every `HAS_*` for all four bindings and `hosted = false`) | a13 | `make -C compiler test` |
| a42 | test | CREATE `tests/unit/test_drv_hash.c` (deterministic, flips every field) | a14 | `make -C compiler test` |
| a43 | test | CREATE `tests/unit/test_drv_cc.c` (probe `$CC`, fp flags, six refused options, `cc_run` exit and signal status) | a15..a17 | `make -C compiler test` |
| a44 | test | CREATE `tests/unit/test_lw_layout.c` (C struct rule against the compiler's `offsetof` and `sizeof` for random field lists, `[0]T`, empty struct, enum tag by count, host preset equals `cc` values) | a19..a21, a31 | `make -C compiler test` |
| a45 | test | CREATE `docs/target-format.md` (key set, defaults, presets, hash input) | a22 | `test -s docs/target-format.md` |
| a50 | review | review the stage against `modules-and-tooling.md` §5, `target.md` §3, `bindings.md` §1.4 | all | reviewer notes |

### Stage M6r1: libsafec core

Pool 5. Widths: scaffold 5, code-1 6, test 5, review 1. Starts at once, beside M6a.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| r01 | scaffold | CREATE `mk/runtime.mk` (M0's `-include mk/*.mk` rule; M6r1 owns the libsafec build, M8a only adds `mk/rt_*.mk` fragments): archive rule `build/libsafec_<group>_<name>.a` per `runtime/<group>/<name>/` (and `runtime/<group>/` for one-level groups), a `common/` sibling folded into each archive of its group, one object per `.c`, `RTFLAGS` (C99 flags of D13), template rule for `atomic_*.c` with `-DSC_W`, `test-rt` target (builds `tests/rt/test_*.c` with sanitizers and the archive named by the prefix) appended to `TEST_TARGETS`; CREATE `tests/rt/rt.h` (C99 CHECK macros, a capture hook for `sc_platform_trap` with `longjmp`) | none | `make -C compiler` |
| r02 | scaffold | CREATE `runtime/include/safec_base.h`, `safec_platform.h`, `safec_trap.h`, `runtime/trap/trapfmt.h` (internal: `trapfmt_line`), `runtime/mem/mem.h` (`SC_MEMFN(name)` renaming macro for tests) | none | `make -C compiler` |
| r03 | scaffold | CREATE the initial `runtime/include/safec_thread.h` (all of `bindings.md` §2.1 to §2.4; M9.0 completes it as ABI-1 and M8 builds `posix`/`c11` against it), `runtime/thread/single/safec_thread_conf.h` (`SC_THREAD_PARALLEL 0`, `SC_HAS_CLOCK 1`, `SC_HAS_LOCK_FREE_ATOMIC64 1`, sizes), `runtime/thread/single/single.h` (internal main-task state) | none | `make -C compiler` |
| r04 | scaffold | CREATE `runtime/include/safec_os.h` (§3.1 to §3.7 and the fs, proc, net, time tables), `runtime/os/posix/safec_os_conf.h`, `runtime/os/stdc/safec_os_conf.h` (capability macros of `target.md` §3 last bullet) | none | `make -C compiler` |
| r05 | scaffold | CREATE `runtime/include/safec_gc.h`, `runtime/include/safec_math.h` | none | `make -C compiler` |
| r10 | code-1 | CREATE `runtime/trap/trapfmt.c` (compose line, decimal formatting, `\xNN` escape, 1024 truncation with `...`, no allocation, bounded buffer) | r02 | `make -C compiler` |
| r11 | code-1 | CREATE `runtime/trap/sc_trap.c`, `sc_trap_bounds.c`, `sc_trap_op.c` (kind texts table lives in `sc_trap.c`) | r02 | `make -C compiler` |
| r12 | code-1 | CREATE `runtime/trap/sc_trap_explicit.c`, `sc_trap_startup.c`, `sc_trap_stub.c`, `sc_trap_deadlock.c` | r02 | `make -C compiler` |
| r13 | code-1 | CREATE `runtime/platform/sc_platform_trap.c`, `sc_platform_abort.c` (hosted: `fwrite` to `stderr`, `abort`), `sc_errno_get.c`, `sc_errno_set.c` | r02 | `make -C compiler` |
| r14 | code-1 | CREATE `runtime/mem/memcpy.c`, `memmove.c`, `memset.c`, `memcmp.c` (plain byte loops through `SC_MEMFN`) | r02 | `make -C compiler` |
| r15 | code-1 | CREATE `runtime/thread/single/sc_thread_init.c`, `sc_thread_abi.c`, `sc_task_cancelled.c`, `sc_task_budget_ms.c`, `sc_task_on_cancel.c`, `sc_task_off_cancel.c`, `sc_task_slot.c`, `sc_task_slot_dtor.c` (main-task semantics only) | r03 | `make -C compiler` |
| r30 | test | CREATE `tests/rt/test_core_trap.c` (exact lines for bounds with signed and unsigned index, explicit message with NUL, `\n`, DEL, 2000-byte message, op values, startup) | r10..r12 | `make -C compiler test-rt` |
| r31 | test | CREATE `tests/rt/test_core_mem.c` (the four functions against a model, overlap cases, sizes 0 to 300, alignment offsets) | r14 | `make -C compiler test-rt` |
| r32 | test | CREATE `tests/rt/test_core_platform.c` (child process: stderr bytes equal the line, status SIGABRT; errno shim) | r13 | `make -C compiler test-rt` |
| r33 | test | CREATE `tests/rt/test_single_hooks.c`, `tests/rt/test_core_headers.c` (each header alone under `-std=c99 -pedantic -Werror`, no platform header included, every declared name starts with `sc_` or `SC_`, `SC_ALIGNOF` on a struct type) | r15, r02..r05 | `make -C compiler test-rt` |
| r34 | test | CREATE `docs/runtime.md` (archive layout, flags, hook contract, header and conf rules, how to add a binding) | r01 | `test -s docs/runtime.md` |
| r40 | review | review against `bindings.md` §1, §2.1, §2.4, §2.6, §6 and `language.md` §14.4 | all | reviewer notes |

### Stage M6b: emission foundations

Pool 6. Widths: scaffold 2, code-1 16, test 8, review 1. Starts after M6a.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| b01 | scaffold | CREATE `src/lower/cint.h`, `src/lower/mangle.h`, `src/lower/cnames.h` | M6a | `make -C compiler` |
| b02 | scaffold | CREATE `src/lower/cwriter.h`, `src/lower/cconst.h`, `src/lower/chelp.h` | M6a | `make -C compiler` |
| b10 | code-1 | CREATE `src/lower/mangle.c` (components, unit path, generic arguments, `mg_finish`) | b01 | `make -C compiler` |
| b11 | code-1 | CREATE `src/lower/demangle.c` (`demangle`, `cmd_demangle` helper `demangle_text`) | b01 | `make -C compiler` |
| b12 | code-1 | CREATE `src/lower/cnames.c` (`cname_reserved`, `cname_escape`, `NameSet`) | b01 | `make -C compiler` |
| b13 | code-1 | CREATE `src/lower/cnames_std.c` (identifiers and macros of `stdint.h stdbool.h stddef.h stdlib.h math.h` and the C99 headers of `prelude/c99.sc`) | b01 | `make -C compiler` |
| b14 | code-1 | CREATE `src/lower/cwriter.c` (sections, `cw_once`, `cw_include`, `cw_write` with the `FP_CONTRACT` pragma first) | b02 | `make -C compiler` |
| b15 | code-1 | CREATE `src/lower/lines.c` (`cw_line`: `#line` state, path escaping, `--no-line-directives`) | b02 | `make -C compiler` |
| b16 | code-1 | CREATE `src/lower/lchk.c` (`cw_layout_chk`, `cw_checks`, `lchk_classify` from C compiler text to a `LayoutChk` id) | b02 | `make -C compiler` |
| b17 | code-1 | CREATE `src/lower/cint.c` (`cint_get`, `cint_lit`) | b01, b02 | `make -C compiler` |
| b18 | code-1 | CREATE `src/lower/cfloat.c` (`cfloat_lit`: `%a`, f32 suffix, specials) | b02 | `make -C compiler` |
| b19 | code-1 | CREATE `src/lower/cstr.c` (`cstr_bytes`) | b02 | `make -C compiler` |
| b20 | code-1 | CREATE `src/lower/chelp_arith.c` (`chelp_wrap`, `chelp_neg`, `chelp_not`) | b02 | `make -C compiler` |
| b21 | code-1 | CREATE `src/lower/chelp_div.c` | b02 | `make -C compiler` |
| b22 | code-1 | CREATE `src/lower/chelp_shift.c` | b02 | `make -C compiler` |
| b23 | code-1 | CREATE `src/lower/chelp_cast.c` (§4.8 table: int to int, unsigned to narrower signed, `char` range) | b02 | `make -C compiler` |
| b24 | code-1 | CREATE `src/lower/chelp_f2i.c` (bounds as exclusive doubles, from f32 and f64) | b02 | `make -C compiler` |
| b25 | code-1 | CREATE `src/lower/chelp_index.c` | b02 | `make -C compiler` |
| b40 | test | CREATE `tests/unit/test_lw_mangle.c` (the two examples of §6.8 byte for byte, generic `G..E`, `-` to `_2d`, round trip over 10,000 random paths) | b10, b11 | `make -C compiler test` |
| b41 | test | CREATE `tests/unit/test_lw_cnames.c` (`int` to `sc_Xint`, `errno` to `sc_Xerrno`, `sc_`-prefixed, `_Foo`, `__x`; mangled names never reserved) | b12, b13 | `make -C compiler test` |
| b42 | test | CREATE `tests/unit/test_lw_cwriter.c` (section order, include dedupe, `#line` change-only, path escaping, layout check text and classification) | b14..b16 | `make -C compiler test` |
| b43 | test | CREATE `tests/unit/test_lw_cconst.c` (every signed minimum compiles under `-pedantic -Werror`; random doubles round-trip through `strtod`; NUL and 0xFF string bytes) | b17..b19 | `make -C compiler test` |
| b44 | test | CREATE `tests/unit/test_lw_chelp_arith.c` (generate helpers for all `IntKind`, compile with `cctest.h` at `-O0` and `-O2` under UBSan, exhaustive 8-bit and sampled wider checks against a reference model for wrap, div, rem) | b17, b20, b21 | `make -C compiler test` |
| b45 | test | CREATE `tests/unit/test_lw_chelp_conv.c` (shifts, casts, f2i, index: exhaustive 8-bit, boundary values for wider; trap sites call a recording `sc_trap*` stub) | b22..b25 | `make -C compiler test` |
| b46 | test | CREATE `tests/unit/test_lw_zeroinit.c` (nested aggregate zero-initialiser forms under `-Wall -Wextra -pedantic -Wmissing-braces` on GCC and Clang; fails when neither form is clean, and prints the winning form on success) | b14 | `make -C compiler test` |
| b47 | test | CREATE `docs/lowering.md` (D1 to D8 as implemented, the checklist, naming of helpers) | b10..b25 | `test -s docs/lowering.md` |
| b50 | review | review against `language.md` §6.8, §4.1, §4.8, §7.1, Q70, Q146, Q161 and the prototype results | all | reviewer notes |

### Stage M6r2: OS bindings

Pool 6. Widths: scaffold 1, code-1 21, test 8, review 1. Starts after M6r1; beside M6b and M6d1. Every file is one function per object; a task writes the listed small files.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| s01 | scaffold | CREATE `runtime/os/posix/internal.h` (errno mapping, `sc_pathz`, wake object, snapshot, sigtab), `runtime/os/stdc/internal.h` | M6r1 | `make -C compiler` |
| s10 | code-1 | CREATE `runtime/os/posix/sc_errmap.c`, `sc_os_raw_error.c`, `sc_pathz.c` | s01 | `make -C compiler` |
| s11 | code-1 | CREATE `runtime/os/posix/wake.c`, `wake_wait.c` (eventfd or self-pipe in the task slot, `poll` on handle and wake, budget, hook registration, polling fallback) | s01 | `make -C compiler` |
| s12 | code-1 | CREATE `runtime/os/posix/sc_os_init.c`, `sc_os_argc.c`, `sc_os_argv.c`, `sc_os_abi.c`, `envsnap.c` | s01 | `make -C compiler` |
| s13 | code-1 | CREATE `runtime/os/posix/sc_env_get.c`, `sc_env_each.c`, `sc_env_set.c`, `sc_env_remove.c` | s01 | `make -C compiler` |
| s14 | code-1 | CREATE `runtime/os/posix/sc_os_cwd.c`, `sc_os_chdir.c`, `sc_os_exe_path.c`, `sc_os_temp_dir.c`, `sc_os_home_dir.c` | s01 | `make -C compiler` |
| s15 | code-1 | CREATE `runtime/os/posix/sc_os_pid.c`, `sc_os_hostname.c`, `sc_os_parallelism.c`, `sc_os_entropy.c`, `sc_stdio_lock.c`, `sc_stdio_unlock.c` | s01 | `make -C compiler` |
| s16 | code-1 | CREATE `runtime/os/posix/sc_time_mono.c`, `sc_time_wall.c`, `sc_time_local_offset.c` | s01 | `make -C compiler` |
| s17 | code-1 | CREATE `runtime/os/posix/sc_sig_watch.c`, `sc_sig_unwatch.c`, `sc_sig_pending.c`, `sc_sig_take.c`, `sc_sig_wait.c`, `sigtab.c` | s01 | `make -C compiler` |
| s18 | code-1 | CREATE `runtime/os/posix/sc_sig_ignore.c`, `sc_sig_default.c`, `sc_sig_raise.c`, `sc_sig_raw_install.c`, `sc_sig_raw_restore.c` | s01 | `make -C compiler` |
| s19 | code-1 | CREATE `runtime/os/posix/sc_fs_open.c`, `sc_fs_close.c`, `sc_fs_dup.c`, `sc_fs_read.c`, `sc_fs_write.c` (cancellable path through the wake object for non-regular files) | s01 | `make -C compiler` |
| s20 | code-1 | CREATE `runtime/os/posix/sc_fs_pread.c`, `sc_fs_pwrite.c`, `sc_fs_seek.c`, `sc_fs_truncate.c`, `sc_fs_sync.c`, `sc_fs_is_regular.c` | s01 | `make -C compiler` |
| s21 | code-1 | CREATE `runtime/os/posix/sc_fs_stat.c`, `sc_fs_fstat.c`, `sc_fs_mkdir.c`, `sc_fs_remove_file.c`, `sc_fs_remove_dir.c`, `sc_fs_remove_tree.c` | s01 | `make -C compiler` |
| s22 | code-1 | CREATE `runtime/os/posix/sc_fs_dir_open.c`, `sc_fs_dir_next.c`, `sc_fs_dir_close.c`, `sc_fs_rename.c`, `sc_fs_copy.c`, `sc_fs_chmod.c` | s01 | `make -C compiler` |
| s23 | code-1 | CREATE `runtime/os/posix/sc_fs_link.c`, `sc_fs_symlink.c`, `sc_fs_readlink.c`, `sc_fs_realpath.c` | s01 | `make -C compiler` |
| s24 | code-1 | CREATE `runtime/os/posix/sc_proc_spawn.c`, `sc_proc_detach.c`, `sc_proc_system.c`, `sc_proc_reap.c` | s01 | `make -C compiler` |
| s25 | code-1 | CREATE `runtime/os/posix/sc_proc_wait.c`, `sc_proc_try_wait.c`, `sc_proc_kill.c`, `sc_io_wait_any.c` | s01 | `make -C compiler` |
| s26 | code-1 | CREATE `runtime/os/posix/sc_net_listen.c`, `sc_net_accept.c`, `sc_net_connect.c`, `sc_net_recv.c`, `sc_net_send.c` | s01 | `make -C compiler` |
| s27 | code-1 | CREATE `runtime/os/posix/sc_net_udp_bind.c`, `sc_net_recvfrom.c`, `sc_net_sendto.c`, `sc_net_connect_udp.c`, `sc_net_shutdown.c`, `sc_net_close.c` | s01 | `make -C compiler` |
| s28 | code-1 | CREATE `runtime/os/posix/sc_net_sockname.c`, `sc_net_peername.c`, `sc_net_setopt.c`, `sc_net_resolve.c` (helper thread only when `SC_THREAD_PARALLEL`) | s01 | `make -C compiler` |
| s29 | code-1 | CREATE `runtime/os/stdc/sc_os_init.c`, `sc_os_argc.c`, `sc_os_argv.c`, `sc_os_abi.c`, `sc_env_get.c`, `sc_env_each.c`, `sc_stdio_lock.c`, `sc_stdio_unlock.c`, `sc_os_raw_error.c` | s01 | `make -C compiler` |
| s30 | code-1 | CREATE `runtime/os/stdc/sc_sig_watch.c`, `sc_sig_unwatch.c`, `sc_sig_pending.c`, `sc_sig_take.c`, `sc_sig_wait.c`, `sc_time_wall.c`, `sc_proc_system.c`, `sc_os_entropy.c` (polling in `poll_interval_ms` slices; entropy through `sc_platform_entropy`) | s01 | `make -C compiler` |
| s40 | test | CREATE `tests/rt/test_posix_os.c` (args, env snapshot, cwd, chdir, pid, hostname, entropy, buffer protocol with `need`) | s10, s12..s15 | `make -C compiler test-rt` |
| s41 | test | CREATE `tests/rt/test_posix_fs.c` (temp dir round trip: open, write, read, seek, stat, rename, copy, dir iteration, remove tree, error kinds) | s19..s23 | `make -C compiler test-rt` |
| s42 | test | CREATE `tests/rt/test_posix_proc.c` (spawn `/bin/sh -c`, pipes, wait, timeout, kill, detach reaping) | s24, s25 | `make -C compiler test-rt` |
| s43 | test | CREATE `tests/rt/test_posix_net.c` (loopback TCP and UDP, accept timeout, resolve `localhost`) | s26..s28 | `make -C compiler test-rt` |
| s44 | test | CREATE `tests/rt/test_posix_sig_time.c` (watch, raise, take, wait with timeout; mono and wall clocks monotonic and sane) | s16..s18 | `make -C compiler test-rt` |
| s45 | test | CREATE `tests/rt/test_stdc_os.c` (profile subset, polling slice from `poll_interval_ms`) | s29, s30 | `make -C compiler test-rt` |
| s46 | test | CREATE `docs/runtime-os.md` (status mapping, wake object, WTF-8 notes, stdc profile) | s10..s30 | `test -s docs/runtime-os.md` |
| s47 | test | CREATE `tests/rt/test_posix_link.sh` (links a program using one function and checks the link map pulls one object) | s12 | `make -C compiler test-rt` |
| s50 | review | review against `bindings.md` §3 and the function tables of `fs.md`, `process.md`, `net.md`, `time.md` §9 | all | reviewer notes |

### Stage M6d1: interface data sections, build plan, link, program init, CLI

Pool 5. Widths: scaffold 2, code-1 17, test 8, review 1. Starts after M6a and M6r1, with M2's interface and module API merged; beside M6b and M6r2.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| d01 | scaffold | EDIT `src/driver/options.h`, `src/driver/options.c` (fields and flag rows listed in Interfaces), one row each in M0c's command table in `src/driver/main.c` (`build`, `link`, `test`, `--demangle`; `compile` is M2's row; M6 never creates `main.c`); EDIT M2's `src/driver/cmds.h` (declare `cmd_build`, `cmd_link`, `cmd_demangle`, `unit_compile`); CREATE `src/driver/report.h`, stubs `src/driver/cmd_build.c`, `src/driver/cmd_link.c`, `src/driver/unit_pipe.c` (M6c1 and M6d2 replace them; `cmd_compile.c` is M2's file and M6c1 EDITs it), `src/driver/cmd_test.c` (message "not implemented", exit 2) | M6a | `make -C compiler` |
| d02 | scaffold | CREATE `src/driver/build.h`, `src/driver/link.h`, `src/driver/sumry.h`, `src/driver/sci_ext.h` (declarations of Interfaces), stubs `src/driver/lchk_coh.c`, `lchk_proofdeps.c`, `lchk_gate.c` (each returns 0; M7 and M8 own them) | M6a | `make -C compiler` |
| d10 | code-1 | CREATE `src/driver/ccinv.c` (command lines for `cc -c` and the link: `-std=c99`, fp flags, `-I` runtime include and binding dirs, `SAFEC_CFLAGS`, `--cflags`, `--strict-c`; refusal check) | d02 | `make -C compiler` |
| d11 | code-1 | CREATE `src/driver/ccerr.c` (classify C compiler and linker text: layout check ids to E405 or E408, `sc_platform_*` unresolved to E406 naming the hook, ABI object missing to E406, duplicate symbol to E406, other to E405) | d02 | `make -C compiler` |
| d12 | code-1 | CREATE `src/driver/sci_cfg.c` (`[source]`, `[deps]`, `[config]` read and write) | d02 | `make -C compiler` |
| d13 | code-1 | CREATE `src/driver/sci_embed.c` (`[embed]`) | d02 | `make -C compiler` |
| d14 | code-1 | CREATE `src/driver/sci_layout.c` (`[layout]`, `[cexports]`) | d02 | `make -C compiler` |
| d15 | code-1 | CREATE `src/driver/sci_sum.c` (`[summary]`: one line per function with capability bits and callees) | d02 | `make -C compiler` |
| d16 | code-1 | CREATE `src/driver/sci_stale.c` (`sci_is_stale`: source hash, dependency hashes, embed re-resolution with size and mtime shortcut, include re-resolution, configuration hash) | d02 | `make -C compiler` |
| d17 | code-1 | CREATE `src/driver/build_plan.c` (closure, topological order, staleness propagation, `--no-rebuild` E404, E406 for unrebuildable mismatch) | d02 | `make -C compiler` |
| d18 | code-1 | CREATE `src/driver/build_run.c` (per-unit `Session`, `unit_compile`, `cc -c`, object paths, `--outdir` layout, `--keep-c`) | d02 | `make -C compiler` |
| d19 | code-1 | CREATE `src/driver/link_set.c` (`link_set_compute`: closure over summaries from `main`, OS implies thread, `single` fallback when the archive is missing) | d02 | `make -C compiler` |
| d20 | code-1 | CREATE `src/driver/link_init.c` (`link_init_source`: includes for linked bindings, order, `(void)` casts, volatile ABI reads, no calls for an empty set) | d02 | `make -C compiler` |
| d21 | code-1 | CREATE `src/driver/link_checks.c` (the table), `src/driver/lchk_cnames.c` (duplicate external names, both units named) | d02 | `make -C compiler` |
| d22 | code-1 | CREATE `src/driver/lchk_prelude.c` (one laws hash across units), `src/driver/link_run.c` (objects, archives, foreign objects, link command, error mapping, exit status 0, 1, 2) | d02 | `make -C compiler` |
| d23 | code-1 | CREATE `src/driver/report.c` (build report, `--report`) | d02 | `make -C compiler` |
| d24 | code-1 | CREATE `src/driver/cmd_build.c`, `src/driver/cmd_link.c` | d02 | `make -C compiler` |
| d25 | code-1 | CREATE `src/driver/cmd_demangle.c` (stdin or arguments) | d02 | `make -C compiler` |
| d26 | code-1 | CREATE `src/driver/sumry.c` (`Summary` implementation, `summary_leaf_cap` prefix table) | d02 | `make -C compiler` |
| d40 | test | CREATE `tests/unit/test_drv_opts.c` (every flag row, `SAFEC_CFLAGS`, E409 through options) | d01, d10 | `make -C compiler test` |
| d41 | test | CREATE `tests/unit/test_drv_ccinv.c` and `test_drv_ccerr.c` (canned GCC and Clang texts for each classification, plus a real failing compile of a bad layout check) | d10, d11 | `make -C compiler test` |
| d42 | test | CREATE `tests/unit/test_drv_sci.c` (round trip of every data section, staleness for each cause) | d12..d16 | `make -C compiler test` |
| d43 | test | CREATE `tests/unit/test_drv_plan.c` (fake interfaces: closure, order, propagation, E404, E406) | d17, d18 | `make -C compiler test` |
| d44 | test | CREATE `tests/unit/test_drv_linkset.c` (summaries to sets, OS implies thread, fallback, empty set) | d15, d19, d26 | `make -C compiler test` |
| d45 | test | CREATE `tests/unit/test_drv_init.c` (generated `sc_program_init` compiles under `-std=c99 -Werror` against the runtime headers and runs against `libsafec_thread_single.a` with stub OS functions defined by the test; the posix archive variant is `tests/build/summary/` of M6d2) | d20, M6r1 | `make -C compiler test` |
| d46 | test | CREATE `tests/build/run.sh`, `tests/build/link_e2e/` (hand-written C units and `.sci` fixtures built through M2's writer: link succeeds, duplicate external name fails with both units, missing hook fails naming it) | d17..d24 | `make -C compiler test` |
| d47 | test | CREATE `docs/build.md` (commands, flags, outdir layout, exit statuses, link checks table) | d10..d25 | `test -s docs/build.md` |
| d50 | review | review against `modules-and-tooling.md` §5 and `language.md` §2.1, §2.4, Q148, Q158 | all | reviewer notes |

### Stage M6c1: monomorphiser, C types, SIR emission, `compile` glue

Pool 6. Widths: scaffold 4, code-1 22, code-2 4, test 8, review 2. Starts after M3, M4 and M5 and M6a, M6b, M6d1 are merged. The test tasks use `safec build` and M0's `run` and `compile` modes.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| c01 | scaffold | CREATE `src/lower/view.h` (the `lv_` adapter over the final M3 and M5 headers; a `view.md` comment block lists the name mapping) | M3, M5 | `make -C compiler` |
| c02 | scaffold | CREATE `src/lower/mono.h`, `src/lower/ctype.h`, `src/lower/names.h` | M3, M4 | `make -C compiler` |
| c03 | scaffold | CREATE `src/lower/emit.h`, `src/lower/intrin.h`, `src/lower/lower.h` (and the per-kind emitter declarations `emit_rv_*`, `emit_term_*`, `emit_stmt_*`) | M3, M5 | `make -C compiler` |
| c04 | scaffold | CREATE `tests/emit/mode` (`run`), `tests/emit/lib/out.sc` (decimal and string output through a hand-declared `write`), `tests/build/mode` | none | `make -C compiler` |
| c10 | code-1 | CREATE `src/lower/mono.c` (worklist, instance keys, `mono_request`, `mono_next`) | c02 | `make -C compiler` |
| c11 | code-1 | CREATE `src/lower/mono_subst.c` (`mono_ty`, per-kind substitution table, imported generic bodies through `sir_build_body`) | c02 | `make -C compiler` |
| c12 | code-1 | CREATE `src/lower/ctype.c` (scalars, pointers and borrows, function pointers, `emit_type_name`) | c02 | `make -C compiler` |
| c13 | code-1 | CREATE `src/lower/ctype_agg.c` (structs, unions, tuples, array wrappers, `[0]T`, empty structs, slices, `str`, enums with tag and payload structs) | c02 | `make -C compiler` |
| c14 | code-1 | CREATE `src/lower/ctype_order.c` (forward tags, dependency order, cycles through pointers) | c02 | `make -C compiler` |
| c15 | code-1 | CREATE `src/lower/names.c` (item and instance names through `Mangler`, field escaping, exact names, `H` helper names) | c02 | `make -C compiler` |
| c16 | code-1 | CREATE `src/lower/consts.c` (`CtVal` to initialiser, statics, the `const` rules of Q155 and Q161, string data) | c02 | `make -C compiler` |
| c17 | code-1 | CREATE `src/lower/emit_fn.c` (prototype, parameter list, local declarations with zero-init, used-local and label analysis, `(void)` casts, function frame) | c03 | `make -C compiler` |
| c18 | code-1 | CREATE `src/lower/emit_operand.c` (operands, constants, copy and move) | c03 | `make -C compiler` |
| c19 | code-1 | CREATE `src/lower/emit_place.c` (field, deref with `->`, array wrapper `.a`, checked index through `chelp_index`, enum payload access, slice element) | c03 | `make -C compiler` |
| c20 | code-1 | CREATE `src/lower/emit_rv_arith.c` (binop on integers with wrap, div, shift; floats; comparisons; bool; pointer comparison) | c03 | `make -C compiler` |
| c21 | code-1 | CREATE `src/lower/emit_rv_unop.c` (neg, not, bitnot) | c03 | `make -C compiler` |
| c22 | code-1 | CREATE `src/lower/emit_rv_cast.c` (`as` conversions by kind through `chelp_cast_int`, `chelp_f2i`, float widths, pointer casts, enum to integer) | c03 | `make -C compiler` |
| c23 | code-1 | CREATE `src/lower/emit_rv_ref.c` (borrow, address, `raw_ptr`, deref of borrows, interior-mutable cast) | c03 | `make -C compiler` |
| c24 | code-1 | CREATE `src/lower/emit_rv_aggr.c` (struct, tuple, array literal with `..`, enum variant construction, designated initialisers) | c03 | `make -C compiler` |
| c25 | code-1 | CREATE `src/lower/emit_rv_slice.c` (range indexing with bounds, `.len`, `str` literal, slice of array) | c03 | `make -C compiler` |
| c26 | code-1 | CREATE `src/lower/emit_term.c` (goto, branch, switch with typed case values, return, trap, diverge) | c03 | `make -C compiler` |
| c27 | code-1 | CREATE `src/lower/emit_call.c` (direct, function pointer, foreign with variadics, `pub` imports as extern prototypes; summary and call-edge notes) | c03 | `make -C compiler` |
| c28 | code-1 | CREATE `src/lower/emit_stmt.c` (assign, storage marks, no-op markers, `#line` before each statement) | c03 | `make -C compiler` |
| c29 | code-1 | CREATE `src/lower/sumry_note.c` (collects per-function leaf capabilities and call edges during emission into a `Summary`) | c03 | `make -C compiler` |
| c30 | code-1 | CREATE `src/lower/emit_hdrs.c` (headers in the output: `cinclude` in order, C99 table headers, the generated set; layout checks for configuration claims) | c03 | `make -C compiler` |
| c31 | code-1 | CREATE `src/lower/layout_view.c` (the `LayoutTypeOps` adapter over `Type` for M2 and for emitted `sizeof`) | c01 | `make -C compiler` |
| c40 | code-2 | CREATE `src/lower/emit_c.c` (`Emit`, `emit_printf`, `emit_install_*`, the dispatch tables by SIR kind) | c10..c31 | `make -C compiler` |
| c41 | code-2 | CREATE `src/lower/emit_unit.c` (section assembly, roots, worklist loop, reachability, `CExport` list) | c10..c31 | `make -C compiler` |
| c42 | code-2 | CREATE `src/lower/lower_api.c` (`lower_unit`, options, diagnostics) | c10..c31 | `make -C compiler` |
| c43 | code-2 | EDIT `src/driver/cmd_compile.c` and `src/driver/unit_pipe.c` (replace the stubs: run stages up to SIR and the borrow check, `lower_unit`, write `FILE.c` with `--outdir`, `--emit-c`, `--no-line-directives`, `--strict-c` check of the result) | c10..c31 | `make -C compiler` |
| c50 | test | CREATE `tests/emit/ok_int_wrap.sc`, `ok_int_wrap.out` (wrap on every integer type, `// q: Q83`) | c43 | `make -C compiler test` |
| c51 | test | CREATE `tests/emit/ok_div_shift_cast.sc`, `trap_div0.sc`, `trap_div_min.sc`, `trap_shift.sc`, `trap_f2i.sc`, `trap_char_cast.sc` | c43 | `make -C compiler test` |
| c52 | test | EDIT `tests/lib/mode.sh` (real command lines for `compile` and `run`: `--outdir`, `-o`, `SAFEC_CFLAGS`, `--strict-c`) | c43 | `make -C compiler test` |
| c53 | test | CREATE `tests/emit/ok_struct_array.sc`, `ok_zero_len.sc` (arrays, `[0]T`, empty struct, nested arrays, assignment copies; `// q: Q68`) | c43 | `make -C compiler test` |
| c54 | test | CREATE `tests/emit/ok_slice_str.sc`, `trap_bounds.sc`, `trap_bounds_neg.sc` (`index 7 out of range for length 4` exact; `// q: Q160`) | c43 | `make -C compiler test` |
| c55 | test | CREATE `tests/emit/ok_enum_match.sc`, `ok_tuple.sc` (payload and plain enums, `switch` and `if` forms, `// q: Q50`) | c43 | `make -C compiler test` |
| c56 | test | CREATE `tests/emit/ok_const_static.sc`, `ok_float_const.sc` (Q155 const and non-const statics via `--emit-c` grep, Q161 float constants, struct-literal const; `// q: Q155 Q161`) | c43 | `make -C compiler test` |
| c57 | test | CREATE `tests/emit/ok_names.sc`, `ok_main_forms.sc`, `ok_foreign.sc` (keyword locals, `errno`, `sc_` names, `pub extern "C"`, both `main` forms, variadic foreign, hand prototype versus `cinclude`; `// q: Q70 Q148`) | c43 | `make -C compiler test` |
| c70 | review | review emitted C for the sample tests under GCC and Clang `-Wall -Wextra -pedantic -Werror -O2`; compare lowering rules of §4.3 to §4.4, §6.4, §7.1, §8.4 | all | reviewer notes |
| c71 | review | review `view.h` against the merged M3 and M5 headers; check that no `src/lower/*.c` except `layout_view.c` includes `sir/sir.h` or `sema/hir.h` | all | reviewer notes |

### Stage M6c2: intrinsics, drop glue, closures, trait objects, requires, foreign, `main`

Pool 6. Widths: scaffold 3, code-1 19, code-2 2, test 8, review 1.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| i01 | scaffold | CREATE `src/lower/glue.h`, `src/lower/closure.h`, `src/lower/vtable.h` | M6c1 | `make -C compiler` |
| i02 | scaffold | CREATE `tests/emit/intrin_cov.sh` (lists every intrinsic declaration of `prelude/*.sc`, `std/meta`, `std/target`, `std/setjmp` and fails when `intrin_find` has no entry); CREATE `mk/emit.mk` (target `test-intrin` running it, appended to `TEST_TARGETS`) | M6c1 | `make -C compiler` |
| i03 | scaffold | CREATE `src/lower/requires.h` (the call-site check, `Emit.discharged`) | M6c1 | `make -C compiler` |
| i10 | code-1 | CREATE `src/lower/intrin.c` (`intrin_find`, group table `intrin_groups`) | i01 | `make -C compiler` |
| i11 | code-1 | CREATE `src/lower/intrin_alloc.c` (`box`, `box_zeroed`, `try_box`, `try_box_zeroed`, `free`, `unbox`: `calloc` with the trap on failure) | i01 | `make -C compiler` |
| i12 | code-1 | CREATE `src/lower/intrin_mem.c` (`swap`, `replace`, `take`, `volatile_read`, `volatile_write`, `get_unchecked`, `get_unchecked_mut`) | i01 | `make -C compiler` |
| i13 | code-1 | CREATE `src/lower/intrin_trap.c` (`trap(msg)`, `unreachable()`, `sizeof` and `alignof` run-time forms with `SC_ALIGNOF`, compile-time forms with layout checks) | i01 | `make -C compiler` |
| i14 | code-1 | CREATE `src/lower/intrin_int_checked.c` (`checked_*` for every kind, `Option(T)` results) | i01 | `make -C compiler` |
| i15 | code-1 | CREATE `src/lower/intrin_int_sat.c` | i01 | `make -C compiler` |
| i16 | code-1 | CREATE `src/lower/intrin_int_wrap.c` (`wrapping_*`, `abs` family, `unsigned_abs`) | i01 | `make -C compiler` |
| i17 | code-1 | CREATE `src/lower/intrin_int_bits.c` (`count_ones`, `leading_zeros`, `trailing_zeros`, rotates, `swap_bytes`, `to_le`, `to_be`, `from_le`, `from_be`) | i01 | `make -C compiler` |
| i18 | code-1 | CREATE `src/lower/intrin_int_misc.c` (`pow`, `checked_pow`, `isqrt`, `gcd`, `abs_diff`, trap messages with operands, Q160) | i01 | `make -C compiler` |
| i19 | code-1 | CREATE `src/lower/intrin_conv.c` (`checked_from`, `min_value`, `max_value`, plain enum `from_int`) | i01 | `make -C compiler` |
| i20 | code-1 | CREATE `src/lower/glue.c` (needs-drop, per-type glue naming and worklist, reverse declaration order of fields, reverse index order of arrays, active variant of enums, `Drop` call first, `own(T)` free) | i01 | `make -C compiler` |
| i21 | code-1 | CREATE `src/lower/glue_emit.c` (glue bodies, `emit_drop`) | i01 | `make -C compiler` |
| i22 | code-1 | CREATE `src/lower/emit_stmt_drop.c` (SIR drop with drop flags, no drop after a trap) | i01 | `make -C compiler` |
| i23 | code-1 | CREATE `src/lower/closure_ty.c` (two-pointer, three-pointer and GC forms of §9.5, environment structs) | i01 | `make -C compiler` |
| i24 | code-1 | CREATE `src/lower/closure_emit.c` (creation, call, entry thunk, drop of captures in reverse order) | i01 | `make -C compiler` |
| i25 | code-1 | CREATE `src/lower/vtable.c` (fat-pointer types, vtable structs and constant tables per (requirement, type), `drop` entry) | i01 | `make -C compiler` |
| i26 | code-1 | CREATE `src/lower/dyn_emit.c` (coercion to `dyn_*`, call through the table, `dyn_own` consumption, call thunks) | i01 | `make -C compiler` |
| i27 | code-1 | CREATE `src/lower/requires.c` (call-site run-time check, `SC_TRAP_REQUIRES` with operands where cheap, discharge hook) | i03 | `make -C compiler` |
| i28 | code-1 | CREATE `src/lower/emit_foreign.c` (foreign prototypes for source 3, `pub extern "C"` definitions, variadic prototypes) and `src/lower/emit_main.c` (`main` forms, `sc_program_init` call, `argv` copy) | i01 | `make -C compiler` |
| i40 | code-2 | CREATE `src/lower/intrin_tab.c` (the group table), EDIT `src/lower/emit_c.c` (register the drop statement, closure and dyn emitters) | i10..i28 | `make -C compiler` |
| i41 | code-2 | EDIT `src/lower/emit_unit.c` (call glue, vtable, foreign and main emission, requires hook) | i10..i28 | `make -C compiler` |
| i50 | test | CREATE `tests/emit/ok_int_methods.sc` (checked, saturating, wrapping, bit methods; exhaustive for `u8` and `i8`) | i40, i41 | `make -C compiler test` |
| i51 | test | CREATE `tests/emit/ok_box_free.sc`, `trap_alloc_unused.sc` (ASan: no leak, no double free; `try_box`) | i40, i41 | `make -C compiler test` |
| i52 | test | CREATE `tests/emit/ok_drop_order.sc`, `ok_defer.sc` (fields in reverse declaration order, arrays reverse, `Drop` first, early return and `break`, defers LIFO) | i40, i41 | `make -C compiler test` |
| i53 | test | CREATE `tests/emit/ok_closure.sc` (stack and owned closures, capture drops) | i40, i41 | `make -C compiler test` |
| i54 | test | CREATE `tests/emit/ok_dyn.sc` (`dyn_ref`, `dyn_mut`, `dyn_own`) | i40, i41 | `make -C compiler test` |
| i55 | test | CREATE `tests/emit/ok_option_result.sc` (`Option`, `Result`, `?`, `or else`, `or`) | i40, i41 | `make -C compiler test` |
| i56 | test | CREATE `tests/emit/trap_drop.sc`, `trap_explicit.sc`, `trap_unreachable.sc`, `trap_requires.sc` (messages with escape and truncation, no drop after a trap; `// q: Q160`) | i40, i41 | `make -C compiler test` |
| i57 | test | CREATE `tests/emit/ok_generic_nested.sc` (generic types with `where`, nested instantiation, drop glue per instance, shared helper types; `// q: Q71`) | i40, i41 | `make -C compiler test` |
| i70 | review | review intrinsics against `language.md` §13.1, Q179, `num.md` §6; glue against `borrow-checker.md` §10.3 | all | reviewer notes |

### Stage M6d2: unit pipeline, satisfactions and inline bodies, summaries

Pool 3. Widths: scaffold 1, code-1 4, code-2 1, test 8, review 1. Beside M6c2.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| g01 | scaffold | CREATE `tests/build/stale/` skeleton (units, a driver `run.sh` listing the cases) | M6c1 | `make -C compiler` |
| g10 | code-1 | CREATE `src/driver/sci_sat.c` (`[sat]` write and read: requirement, full argument tuple, parameters, `Drop`, `unsafe satisfy`, determining requirements, through M4's table) | M6c1, M4 | `make -C compiler` |
| g11 | code-1 | CREATE `src/driver/sci_inline.c` (`[inline]`: serialised checked HIR of `pub` generics, `fn @`, and functions passing `c5_admissible`) | M6c1, M2 | `make -C compiler` |
| g12 | code-1 | CREATE `src/driver/sumry_emit.c` (turns the emitter's notes into `[summary]`; generic summaries per instance) | M6c1 | `make -C compiler` |
| g13 | code-1 | CREATE `src/driver/sci_write.c` (assemble all sections in order, write through a temp file and rename, read all with diagnostics) | M6d1 | `make -C compiler` |
| g14 | code-2 | EDIT `src/driver/unit_pipe.c` and `src/driver/cmd_compile.c` (write `FILE.sci`, record deps and configuration, `--force`) | g10..g13 | `make -C compiler` |
| g40 | test | CREATE `tests/build/stale/` cases: source change, dependency change, configuration change (`--release`), embed change (content and removal), include re-resolution | g14 | `make -C compiler test` |
| g41 | test | CREATE `tests/build/err_e404/`, `err_e406_cfg/` (`--no-rebuild`, prebuilt object without source with different configuration) | g14 | `make -C compiler test` |
| g42 | test | CREATE `tests/unit/test_drv_sci_full.c` (round trip of every section including `[sat]` and `[inline]`) | g10, g11, g13 | `make -C compiler test` |
| g43 | test | CREATE `tests/build/summary/` (pure program has no init calls; a program calling a foreign `sc_os_pid` links the OS and thread bindings and `sc_program_init` calls `sc_thread_init` then `sc_os_init`; `// q: Q148 Q158`) | g12, g14 | `make -C compiler test` |
| g44 | test | CREATE `tests/build/dup_cname/` (two units define the same external name: E406 names both) | g14 | `make -C compiler test` |
| g45 | test | CREATE `tests/build/two_units/` (pub function and struct across units, `pub extern "C"` export called from C) | g14 | `make -C compiler test` |
| g47 | test | CREATE `tests/build/gen2/` (units `a.sc`, `b.sc`, `main.sc` instantiate one generic function: `nm` shows no duplicate external symbol, link succeeds; `// q: Q71`) | g14 | `make -C compiler test` |
| g46 | test | CREATE `tests/build/laws_hash/` (units compiled against different `prelude/laws.sc` fail the program check) | g14 | `make -C compiler test` |
| g50 | review | review `.sci` contents against `language.md` §2.1 and `modules-and-tooling.md` §5 field by field | all | reviewer notes |

### Stage M6e: conformance

Pool 4. Widths: scaffold 1, test 13, review 2. Starts after M6c2, M6d2 and M6r2.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| e01 | scaffold | CREATE `tests/cat/` and `tests/matrix/` skeleton (`run.sh` stubs, case lists); CREATE `mk/conf6.mk` (targets `test-cat`, `test-matrix`, appended to `TEST_TARGETS`) | all | `make -C compiler` |
| e10 | test | CREATE `tests/cat/run.sh` (port of `experiments/prototype/tests/m3/run.sh` cat part: eight cases against `/bin/cat`, built from `spec/examples/cat.sc`) | e01 | `sh tests/cat/run.sh` |
| e11 | test | CREATE `tests/cat/run_san.sh` (the same cases under `-fsanitize=address,undefined -fno-sanitize-recover=all`, `--strict-c`) | e01 | `sh tests/cat/run_san.sh` |
| e12 | test | CREATE `tests/matrix/run.sh` (every `ok_*` and `trap_*` of `tests/emit` and `tests/build` under GCC and Clang when installed, `-O0` and `-O2`, `--strict-c`, sanitizers; missing compilers are reported as skipped, not failed) | e01 | `sh tests/matrix/run.sh` |
| e13 | test | CREATE `tests/build/err_e409/` (each of the six options on the command line, in `SAFEC_CFLAGS` and in a target file) | e01 | `make -C compiler test` |
| e14 | test | CREATE `tests/build/err_e405_e408/` (a target file with a wrong `ptr_bits`: E405; a wrong `size_c_long`: E408 naming type, target and both values; `// q: Q146`) | e01 | `make -C compiler test` |
| e15 | test | CREATE `tests/build/err_e406/` (missing `sc_platform_trap` with `--freestanding` links to E406 naming it; ABI object mismatch with a stub archive; duplicate symbol) | e01 | `make -C compiler test` |
| e16 | test | CREATE `tests/emit/trap_msgs/` (exact §14.4 lines for every kind of Requirement 11 through the trap test mode; `// q: Q160 Q172`) | e01 | `make -C compiler test` |
| e17 | test | CREATE `tests/emit/names/` (mangled names of every entity kind through `nm` and `--demangle`; keyword and header-defined escapes; `// q: Q70`) | e01 | `make -C compiler test` |
| e18 | test | CREATE `tests/build/q158_config/` (configuration hash differences, report content, `--target=arm32-none` emits C only with `--emit-c`, preset parse; `// q: Q158 Q172`) | e01 | `make -C compiler test` |
| e19 | test | CREATE `tests/emit/ok_fp_flags.sc` (a `NaN != NaN` and `0.1 + 0.2` program run at `-O2` with contraction off; checks the cc command line carries `-ffp-contract=off`; `// q: Q72 Q172`) | e01 | `make -C compiler test` |
| e20 | test | CREATE `tests/diff/run.sh` (differential run against the prototype on every file both accept; prints the count compared and skipped) | e01 | `sh tests/diff/run.sh` |
| e21 | test | EDIT `docs/lowering.md`, CREATE `docs/emit-build-status.md` (what M6 covers per Q row, waivers) and CREATE `tests/qrows.d/m6.txt` (waivers listed in Open questions only; the single designated task) | e01 | `make -C compiler qcheck` |
| e22 | test | EDIT `docs/spec-issues.md` (append the Open questions of this plan in its entry format) | none | `test -s docs/spec-issues.md` |
| e50 | review | review `cat` and the matrix output; run the whole suite from a clean tree | all | reviewer notes |
| e51 | review | review Requirements 1 to 36 one by one against test names; list any unverified line | all | reviewer notes |

## Open questions

Each goes to `compiler/docs/spec-issues.md` (task e22) with the reading implemented.

1. **Who composes the trap line.** `language.md` §14.4 says the generated trap routine composes the line in a local buffer; Q160 says a libsafec routine (`sc_trap_bounds`) formats the integers; `bindings.md` §1.1 says generated code calls only names the document lists, and lists no `sc_trap*`. Implemented: libsafec routines in `safec_trap.h` compose the whole line and call the hooks; the generated code passes file, line, column and values.
2. **Headers in the output.** `language.md` §13.3 lists the generated headers and omits `<math.h>` (needed for `INFINITY` and `NAN`, Q161), `safec_base.h` (`SC_NORETURN`, `SC_ALIGNOF`) and `safec_trap.h`. `target.md` §5 uses `CHAR_BIT` in a check, which needs `<limits.h>`; implemented with byte sizes instead (a `uint8_t` implies 8-bit `char`).
3. **Target-file keys.** The spec fixes `c_setjmp c_stdio c_stdlib c_time c_mem math entropy poll_interval_ms` and describes the others in prose. The spellings of the rest, the layout-model keys (`size_*`, `align_*`, `c_char_signed`, `max_align`), `cflags` and `link` (Q168 "named in the target file") are invented here.
4. **Mangling gaps.** (a) Does the length prefix count the encoded text (`my_2dlib` is 8) or the identifier? Implemented: encoded text. (b) `-` and a genuine `_2d` in a file name decode to the same name, so the encoding is not fully reversible for unit components. (c) No rule for nested functions, local items, closures and helper types beyond the kind letter `H`. (d) `--demangle` display of a unit path (`geom.shapes.sc` or `geom/shapes.sc`) is unspecified; implemented: components joined by `.`.
5. **What "uses a capability" means.** `bindings.md` §1.4 defines summaries but not the leaf rule. Implemented: a call to a foreign or intrinsic function whose C name starts with `sc_os_`, `sc_env_`, `sc_sig_`, `sc_stdio_` (OS), `sc_fs_`, `sc_proc_`, `sc_net_`, `sc_time_`, `sc_task_`/`sc_scope_`/`sc_mutex_`/`sc_rwlock_`/`sc_cond_`/`sc_atomic`/`sc_chan_`/`sc_select`/`sc_sleep_ms`/`sc_checkpoint` (thread), `sc_gc_` (GC), `sc_math_` (math).
6. **Text of trap kinds.** The spec gives the line for bounds, explicit and unreachable only; the texts for division, shift, conversion, requires, key, drop, allocation and overflow are chosen here (`division by zero`, `division overflow (MIN / -1)`, `remainder by zero`, `remainder overflow (MIN % -1)`, `shift count out of range`, `float to integer conversion out of range or NaN`, `integer conversion out of range`, `requires failed`, `key not found`, `trap in drop`, `allocation failed`, `integer overflow`).
7. **Field drop order of a struct that satisfies `Drop`** is "drop first, then fields in reverse declaration order" (`borrow-checker.md` §10.3, Q41); the order of payload fields inside one enum variant is not stated. Implemented: reverse declaration order.
8. **External identifier length.** C99 5.2.4.1 guarantees 31 significant characters for external names; mangled names are longer. Implemented: no truncation, relying on GCC and Clang; a long-name test records the limit.
9. **Diagnostics without a position.** Build and link errors (E404 to E409) name a unit or a file, not a source position. M0's `diag_add` takes a `Pos`; implemented: `Pos{0,0}` with the unit in the message. If M0 prefers a no-position API, one EDIT in `src/driver/ccerr.c` and `link_run.c`.
10. **Thread header and `single` ownership.** Resolved: M6 writes the initial `safec_thread.h` and a minimal `single` (init, ABI object, hooks) because `sc_program_init` and the OS binding need them; M9.0 completes the header as ABI-1 and M9d replaces `single`; the `posix` and `c11` bindings are M8's. Every binding's configuration header is named `safec_thread_conf.h`.
11. **Summary ownership.** The parent plan puts per-function summaries in M6's `.sci` write and "binding/capability summaries and E214" in M8; M9 refers to `summary_use` as M8's. This plan implements `Summary` (record, write, read, closure) and leaves E214 to M8.
12. **`stdc` file system.** `HAS_FS_STDC` is a "`std/fs` subset over C99 `FILE *`" (`fs.md` §9), which the library lowers itself; the `stdc` binding therefore defines no `sc_fs_*` function. Confirm with the library plan.
13. **Where outputs go.** `modules-and-tooling.md` §5 gives `FILE.c` and `FILE.sci` names only. Implemented: next to the source for `compile`, `--outdir` (default `sc-out/`) for `build`; `-o` names the executable.
14. **Test items and `test_mode`.** Compiled only in test mode (M10); M6 records the flag in the configuration hash and emits no test items.
15. **M2 compile-time `sizeof`.** M2 needs `layout_type` before M3's `Type` is final. This plan delivers it over `LayoutTypeOps` in M6a so M3 supplies a 20-line adapter; if M2 ships earlier, its `sizeof` of an aggregate returns "not yet" until the adapter exists.
16. **`requires` at call sites versus in the callee.** `rules.md` B.4 fixes the evaluation point (after arguments and two-phase loans, before the body) but not who emits the check. Implemented at the call site from M5's synthesised `requires` body; a callee-side check would also cover calls through function pointers.
17. **Strict C flag spelling.** Resolved: `SAFEC_CFLAGS` and `--cc-flag` are M8f's; `--strict-c` stays M6's.
