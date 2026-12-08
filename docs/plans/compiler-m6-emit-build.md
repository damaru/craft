# PRD: M6, C emission and build for `safec` (monomorphiser, C emitter, target configuration, `compile`/`build`/`link`, libsafec core)

Status: draft
Workspace: existing (`compiler/` on master at commit 96188d7 has only `src/base/`; M0 to M5 are planned in parallel and are assumed merged when the stages that need them run)
Parent: docs/plans/safec-compiler.md (milestone M6; Requirements 2, 14, 21 to 25 and 29, the M6 part)
Depends on: docs/plans/compiler-base.md and compiler-m0-scaffold.md (M0), compiler-m1-front-end.md (M1), and the M2 to M5 plan files `docs/plans/compiler-m2-*.md` to `compiler-m5-*.md` (names assigned by the orchestrator). Exact stage prerequisites are in the stage table below (index §3 copies them): M6r1 needs M0a and M0b; M6a also needs M0c and M2a (`tcfg.h`); M6d1 needs M2c (interface registry, staleness); only M6c1 onward needs M3, M4 and M5.
Related: spec/language.md §0.3, §2.1, §2.3, §2.4, §4.1, §4.3 to §4.4, §6.4, §6.8, §7.1, §9.5, §13.1 to §13.3, §14.4, Annex A rows Q50, Q63, Q65, Q68, Q70, Q71, Q72, Q73, Q83, Q98, Q102, Q145, Q146, Q148, Q155, Q158, Q160, Q161, Q171, Q172, Q199 to Q205 (adopted proposals, 2026-12-07); spec/bindings.md; spec/modules-and-tooling.md §4, §5; spec/generics.md §1, §5; spec/lib/target.md; spec/lib/os.md, fs.md, process.md, net.md, time.md §9; spec/borrow-checker.md §10.3 (drop order); experiments/prototype/src/lower.c; experiments/prototype/docs/prototype-results.md §§1 to 14

## Problem

M0 to M5 produce a checked, typed, borrow-checked program in SIR form and nothing that can run. Nothing turns SIR into C99, nothing builds more than one unit, nothing defines a target configuration, and nothing exists on the C side of `spec/bindings.md`. Concretely, in the repo today:

- **No emitter.** `experiments/prototype/src/lower.c` (1,628 lines) prints C from a type-annotated AST. It models one unit, no generics, no `#line`, no mangling (`TypeName_method`, `c_reserved` list at lower.c:66), helper functions emitted ad hoc into the output (HELP_BASE, lower.c:76), traps that call `fprintf` and `exit` (lower.c:76 to 116), and `main` that casts `argv` instead of copying it (lower.c:1413 to 1460, against `language.md` §2.3). The prototype's own review (`prototype-results.md` §7) lists what that cost: signed overflow, unguarded division, undefined shifts, POSIX headers in the output.
- **No monomorphiser.** Generic bodies are checked once (`generics.md` §1, Q99). Someone must produce one C definition per instantiation, with the linkage rule of Q71 (static copies per unit, identical type tags).
- **No target configuration.** Q158 defines a configuration (target file, overrides, bindings, capabilities, C compiler identity, floating-point flags) that is hashed into every interface. Nothing implements it, and M2's `std/target` constants (`spec/lib/target.md` §3) and the layout model of Q146 need it.
- **No build step.** `safec compile` writes `FILE.c` and `FILE.sci`; `safec build` and `safec link` rebuild stale units, check the program, generate `sc_program_init` (Q148) and call the C compiler and linker. M2 owns the `.sci` file, its section registry (`iface_register_kind`), the `@config`, `@decls`, `@embeds` and `@cincs` sections and staleness (`ensure_current`, `StaleWhy`); M4 writes `@sats` and `@inline`. Nothing writes the C-side sections (`@fnsum`, `@layout`, `@cexports`) or builds a program.
- **No libsafec.** `spec/bindings.md` fixes the C contract of the thread, OS, GC and math bindings and the platform hooks (§6), and `language.md` §14.4 and Q160 fix the trap line. The directory `compiler/runtime/` does not exist.

## Goal

At the end of M6, `safec build spec/examples/cat.sc` produces an executable that behaves like `/bin/cat` on the prototype's `tests/m3` cases, and every C file the compiler writes compiles with `-std=c99 -Wall -Wextra -pedantic -Werror` under GCC and Clang and runs clean under ASan and UBSan. M6 delivers:

1. a monomorphiser and a C emitter from SIR with the lowering rules of `language.md` (mangling, keyword escaping, `#line`, layout checks, constants, traps);
2. the target configuration (target files, three presets, overrides, configuration hash, C compiler probe, floating-point flags) that M2 also consumes;
3. `safec compile`, `build` and `link`, the C-side `.sci` sections, every driver mechanism of the build (C compiler probe and invocation, floating-point flags and E409, presets, the linked set, `sc_program_init`, the link-check table, linker-message mapping, freestanding link), and the program checks M6 can own (decision R4-2);
4. libsafec's core: headers, trap routines, platform hooks, freestanding `mem*`, a minimal `single` thread binding, and the `posix` and `stdc` OS bindings.

The work is split so that everything that does not need SIR (target configuration, runtime, emission foundations, build driver) runs beside M1 to M5, and only the SIR emitter waits for M5.

## Non-goals

- **No concurrency lowering and no full thread bindings.** `scope`, `start`, `spawn`, `select`, `Task` and the full `single` binding (locks, condition variables, atomics, channels) are M9 (`docs/plans/compiler-m9-concurrency.md`); the `posix` and `c11` thread bindings are M8's, built against M9.0's ABI-1 `safec_thread.h` (decision D2). M6 writes the initial `safec_thread.h` and the minimal `single` subset that `sc_program_init` and the OS binding need (`sc_thread_init`, `sc_thread_abi_1`, the six cancellation hooks of `bindings.md` §2.4). M9 lowers its constructs to M5's intrinsic calls (`IN_SCOPE_*`, `IN_TASK_*`, `IN_SLEEP`, `IN_CHECKPOINT`) and registers their C lowering with `intrin_register_emit`; SIR has no extension kinds.
- **No GC or math implementation, no `none` stubs, no E214, no link-time coherence, no pairing check.** They are M8 (math from CORE-MATH, decision R4-1). M6 writes the headers `safec_gc.h` (the complete GC name set, below) and `safec_math.h` (declarations only), M8 implements both, and M6 leaves rows in the link check table: `lchk_coh.c` (M8), `lchk_proofdeps.c` and `lchk_gate.c` (program checks 3 and 5, filled by M7e, decision R4-4). With a binding unselected, a program that uses it fails at link with E406 until M8 lands.
- **No `Dyn`, dynamic files or `safec test`** (M10). The configuration records the test-mode flag in the hash; nothing consumes it yet.
- **No proof work** (M7). M6 only calls `proof_discharged` through a hook for `requires` checks (default: emit every check).
- **No Windows, no macOS** (parent Decision 6, Linux only). The `windows` OS binding is out. The MSVC rows of Q172 (`/fp:precise`, `CC_MSVC`) are kept as table data only, inactive until the Windows plan, with no MSVC test infrastructure. The `OsKind` variants for other systems exist only because `target.md` §3 fixes the enum order.
- **No standard library modules.** `std/*` is a separate plan after M6. Libsafec shims that library modules need but M6 does not (`ct_eq`, `std/error` shims beyond `sc_errno_get`/`sc_errno_set`) wait for it.
- **No optimiser, no cross-unit sharing of instantiations** (allowed by Q71 but not needed).
- **No new language design.** Gaps go to `compiler/docs/spec-issues.md` (Open questions below).
- **No second backend.** M6 ships `--emit=c` only. The emitter nevertheless sits behind the backend interface described in `docs/design/backends.md` (one vtable, one `--emit` option row, backend-neutral `LowerOut`), so an SIR-to-LLVM backend is an addition later and never a restructure. Shared pieces the second backend needs (mangler, layout model, constants, traps) are factored from the start; `tests/emit/` goldens stay C-specific while semantic tests stay backend-agnostic.

## Requirements

Each is checkable by a command or a test. Paths are relative to `compiler/`.

### Emission (parent Requirements 2, 14, 21)

1. **C99 clean.** Every `.c` the compiler writes for the conformance tests compiles with `$CC -std=c99 -Wall -Wextra -pedantic -Werror` under GCC and Clang, at `-O0` and `-O2`, with `-ffp-contract=off`. Checked by `tests/matrix/run.sh` and by the `compile` and `run` modes of `tests/run.sh`.
2. **Sanitizers.** Every `ok_*` and `trap_*` test of `tests/emit/` and `tests/build/` and the cat cases run with `-fsanitize=address,undefined -fno-sanitize-recover=all` (passed through `SAFEC_CFLAGS`) with no report; leak detection is on.
3. **Headers.** The output includes only the headers of `language.md` §13.3 "Headers in the output" plus `safec_base.h` and `safec_trap.h` (the spec edit of decision R4-6 adds them and the `sc_trap*` names to `bindings.md` §1.1), `<setjmp.h>` only in a unit that uses `std/setjmp` (Q172), and `<math.h>` only when the program names a C99 `math.h` function. Non-finite float constants never need `<math.h>` (Requirement 9, decision R4-7), so freestanding output stays within the freestanding headers. No POSIX header appears unless a `cinclude` names it.
4. **Wrapping and checks.** `+ - *`, unary `-` and `~` on every integer type (the eight fixed-width types, `usize`, `isize`, `char`, the `c_*` types) wrap (§4.1) with no C signed overflow and no `int` promotion effect; `/` and `%` trap on a zero divisor and on `MIN / -1` and `MIN % -1`; a shift count that is negative or not below the width traps (Q35); `as` follows §4.8 including float-to-integer traps on NaN and range (Q34). Tested exhaustively for 8-bit types against a reference model in `tests/unit/test_lw_chelp_*.c`.
5. **Bounds.** An index of any integer type is compared by mathematical value with the length (§4.3 "Index type"); a failing index traps with `index N out of range for length L` (Q160). `--f-disable-boundscheck` removes only the bounds checks.
6. **Types** (§2.4, §4.3 to §4.3d, §4.4, §9.5): structs keep field names and order; `[N]T` is a struct holding the C array except as a field of a C-ABI struct; `[0]T` and a field-less struct are one-byte structs (Q68); slices and `str` are `{ptr, len}` structs; tuples have members `_0`, `_1`; enums are a tag (`uint8_t`, `uint16_t` or `uint32_t` by variant count, Q50) plus a union with one struct per payload variant; plain enums keep integer meaning; `char` is `uint32_t`; `void` payloads have no storage (Q126); closures and function pointers follow §9.5 and §4.6.
7. **Names** (§6.8, Q70). The mangled names of the two examples of §6.8 are produced byte for byte (`sc_U4geomU6shapesU2scT6CircleM4area`, `sc_U4mainU2scF3int`); foreign names, `main` and `pub extern "C"` names stay exact; locals, parameters, labels and fields that are C keywords, reserved identifiers, `sc_`-prefixed or defined by an included header become `sc_X` plus the name; `safec --demangle` reverses every mangled name the compiler emits (round trip tested over all names of the emit tests).
8. **Linkage** (§6.8, `generics.md` §1, Q71). Each instantiation of a generic function or method, and each inferred private polymorphic function, is one `static` C definition in each unit that uses it, named with its `G...E` encoding; generic type instantiations and helper types are emitted in every using unit with identical tags and members; only non-generic `pub` items have external linkage; private items are `static`. Only entities reachable from `pub` items, `main`, statics and `extern "C"` exports are emitted. Test: two units instantiate the same generic function; `nm` shows no duplicate external symbol and the link succeeds.
9. **Constants** (§6.4, Q155, Q161). A top-level `const` is a C `static const` (a non-const static if the type contains interior mutability); a `var` is a static with no run-time initialiser; struct-literal constants use designated initialisers; finite float constants are hexadecimal float literals, non-finite ones are `SC_INF_F64`, `SC_NAN_F64` (and the `F32` forms) from `safec_base.h`, never a division and never `<math.h>` (decision R4-7: under GCC and Clang these are the constant expressions `__builtin_inf()`/`__builtin_nan("")`; for any other compiler a non-finite static initialiser is emitted as a bit-pattern union object `{ .u = 0x7ff0000000000000 }` read through `.d`); a string literal is a static `const uint8_t` array with one trailing NUL excluded from `len`.
10. **Layout checks** (Q146, Q158). For every compile-time `sizeof`, `alignof` and `meta.offset_of`, and for the pointer width, `size_t` and each primitive size and alignment the unit mentions, the C output holds `typedef char sc_layout_chk_N[(EXPR == V) ? 1 : -1];`. A failing width check is reported as E405 and a failing layout-model value as E408 naming the type, the target and both values (tested by feeding a target file with wrong values).
11. **Traps** (§14.4, Q160, Q172; decision R4-6). Every trap site calls a libsafec `sc_trap*` routine that composes the one-line report (`FILE:LINE:COL: trap: KIND`, bounds with index and length in the Q160 form `index 7 out of range for length 4`, explicit with the escaped and truncated message) and calls `sc_platform_trap` then `sc_platform_abort`. A `none` stub (M8) traps through `sc_trap_stub(family, fn)` with the line `FN: trap: binding not selected: FAMILY`; there is no other stub routine and no `safec_none.h`. The generated code contains neither `stdio.h` nor `abort`. A trap in a `drop` runs no further drop. The exit status of a trapping program is that of `abort` (134 under `sh`).
12. **`#line`** (`modules-and-tooling.md` §4). On by default and off with `--no-line-directives`; every emitted statement maps to the SafeC line of its SIR origin; paths are escaped.
13. **`main`** (§2.3, Q148). Both forms lower to `int main(int argc, char **argv)` whose first statement is `sc_program_init(argc, argv);`; the second form copies `argv` into an automatic array of `argc` (at least 1) elements of `uint8_t *` by value and builds the slice over it; a `void` `main` returns 0.
14. **Foreign declarations** (§13.3, Q65, Q73). Headers named by `cinclude` are included first, in order and in the same form; a name that the C99 library table declares gets its standard header and no prototype; any other foreign name gets exactly one prototype from the SafeC signature; variadic calls pass extra arguments as declared; the unit emits a declaration only for foreign names it uses.
15. **Floating point** (§4.1, Q72, Q172). Each file starts with `#pragma STDC FP_CONTRACT OFF`; the driver passes `-ffp-contract=off` for GCC and Clang; `-ffast-math`, `-Ofast`, `-funsafe-math-optimizations`, `-ffinite-math-only`, `-fassociative-math` and `/fp:fast` anywhere in the options (`--cc-flag`, `SAFEC_CFLAGS`, the target file's `cflags`) stop the build with E409 naming the option and its source; an unknown compiler family builds with the warning of `modules-and-tooling.md` §5 in the build report. A C compiler whose probe reports `__FLT_EVAL_METHOD__` other than 0 for the target is refused (Q72) with E409 (provisional code, logged as a spec change).
16. **Requires.** For each call whose callee has a `requires` clause the emitter emits the run-time trap (`SC_TRAP_REQUIRES`) after the arguments are evaluated and before the body, unless the hook `Emit.discharged(call_id)` says the call is discharged (M7). Default: emit all (`rules.md` B.4).

### Target configuration (parent Requirement 24, Q158)

17. **Target files.** `key = value` lines over a fixed key set; `#` starts a comment; an unknown key, a value of the wrong kind, `poll_interval_ms = 0` and a duplicate key are errors with the file and line. `--target=NAME` resolves `NAME` in the toolchain target directory; a value containing `/` is a user file; the default is the host preset (`linux-x86_64` or `linux-aarch64` by `uname`).
18. **Presets.** `targets/linux-x86_64.target`, `targets/linux-aarch64.target` and `targets/arm32-none.target` exist and parse; their layout-model values equal what GCC reports for the host (tested for the host preset by compiling the generated layout checks).
19. **Overrides.** Every target-file key can be overridden on the command line. The override option rows (`--target-key=K=V` and the named shortcuts such as `--ptr-bits`, `--endian`, `--freestanding`, `--release` and the four `--*-binding` options) are M2's (b21) over `tcfg_set`; M6a adds only `--target`, `--cc` and `--cc-flag` (decision R4-8). A test sets each key through a file and through an option and compares the configuration text.
20. **Configuration hash.** M2's `iface_config_hash(cfg, extra, n, out)` is the one implementation. M6 passes the extra keys `cc` (`target_cc_canon`: family, version, SHA-256 of the predefined-macro set), `fp-flags`, `release` and `c99` (the table hash); M8 adds binding keys. Deterministic, and it changes when any one input changes (a test flips each field and each extra key).
21. **`std/target` constants.** `target_const(cfg, "ARCH")` and the other names of `target.md` §3 give the values M2's `when` needs, `HAS_THREADS` from `SC_THREAD_PARALLEL` of the selected thread binding and the OS capabilities from the selected OS binding; with `os = none` or `hosted = false` all OS capabilities are false.

### Interfaces and build (parent Requirements 22, 23)

22. **`.sci` C-side sections** (decision R4-3). One `.sci` format: M2's s-expression file with `(@NAME …)` sections. M6 registers three sections with `iface_register_kind`: `@fnsum` (per-function capability uses and call edges; M8 adds capability bits to the same records), `@layout` (the layout checks) and `@cexports` (external C names defined, including hidden exports of private items named by imported quotes, decision R2-2). It reads `@sats` and `@inline` through M4's readers and writes neither; exports, configuration, embeds and cinclude records are M2's sections. `safec compile` writes the file next to `FILE.c` (or into `--out-dir`).
23. **Staleness** (§5, Q158, Q145). Decided by M2's `ensure_current`/`StaleWhy` (source, dependency, embed, configuration, version, decision R2-4); M6's build plan only acts on the answer: a stale unit is rebuilt, `--no-rebuild` (M2's option row) turns that into E404, and a unit that cannot be rebuilt (prebuilt object, no source) with a different configuration is E406. Tests change each input in turn through whole builds.
24. **`safec build MAIN.sc [-o PROG]`** compiles every missing or stale unit of the import closure in dependency order, compiles each `.c` with the configured C compiler, runs the program checks, generates `sc_program_init`, links, and exits 0, 1 or 2 per `rules.md` D.2. **`safec link`** does the last three steps over compiled units. `SAFEC_CFLAGS` and the repeatable `--cc-flag` reach the C compiler, `--ld-flag` the linker (E409 check applies; spellings of decision R4-8).
25. **Program checks.** M6 owns the check table and two rows: uniqueness of external C names across units (reported with both units named, E406) and equality of the `prelude/laws.sc` hash recorded in every unit (`rules.md` B.9). The other rows are stubs that return 0 until their owner fills them: `coherence` (`lchk_coh.c`, M8h), `proofdeps` and `gate` (`lchk_proofdeps.c`, `lchk_gate.c`, program checks 3 and 5 of `modules-and-tooling.md` §5, filled by M7e from M7's `@laws` records, decisions R4-4 and R5-11). M8 adds its pairing row by one EDIT of `link_checks.c`. No executable is written when a check fails.
26. **Linked set and `sc_program_init`** (Q148, Q158). The set is selected ∩ used, computed from the per-function summaries over the functions reachable from `main`, plus a thread binding (`single` when nothing else) when an OS binding is used. The generated C file defines `void sc_program_init(int argc, char **argv)` and calls `sc_gc_init()`, `sc_thread_init()` and `sc_os_init(argc, argv)` in that order for the linked bindings only, casts unused parameters to `void`, and references each linked binding's ABI object (`sc_thread_abi_1`, `sc_os_abi_1`) so a mismatch fails at link (E406).
27. **Hooks and `mem*`.** The link adds libsafec's hosted `sc_platform_trap` and `sc_platform_abort` when the program has a trap site and the target is hosted, and the four freestanding `mem*` functions unless `c_mem` is true. A missing hook on a freestanding target is E406 naming the hook (read from the linker's error text).
28. **Build report.** Lists the configuration, the C compiler and flags, the linked bindings and the math binding, the name and SHA-256 of `prelude/c99.sc` and `prelude/laws.sc`, embedded files with size and hash, every use of a target extension (`pragma(packed)`, `pragma(align(N))`, `asm`, Requirement 38), and the contraction warning for an unknown compiler family. `--report=FILE` writes it (the bare `--report` is M6's build report; M7's proof report is `--proof-report=`).

### libsafec (parent Requirement 25, M6 part)

29. **Headers.** `runtime/include/safec_base.h`, `safec_platform.h`, `safec_trap.h`, `safec_thread.h`, `safec_os.h`, `safec_gc.h` and `safec_math.h` each compile alone under `-std=c99 -pedantic -Werror`, include only `<stddef.h>` and `<stdint.h>` (and another `safec_*.h`), and declare only names starting with `sc_` or `SC_` (`bindings.md` §1.1). A per-binding header (`runtime/thread/single/safec_thread_conf.h`, `runtime/os/posix/safec_os_conf.h`, `runtime/os/stdc/safec_os_conf.h`) supplies sizes and capability macros and is found by `-I`.
30. **One function per object.** Every function of `runtime/` is in its own `.c`; linking a program that references one function pulls in one object of that archive (test with the link map).
31. **Trap and platform.** `sc_trap*` (including `sc_trap_stub` and `sc_trap_unreachable`, the wrapper named by M5's invariant I5) produce the lines of Requirement 11 (escape of C0 bytes and DEL as `\xNN`, 1024-byte truncation with `...`, no allocation); the hosted hooks write with `fwrite` and call `abort`; `memcpy`, `memmove`, `memset` and `memcmp` are correct (tested with the names redefined) and are compiled so the optimiser does not turn them into calls to themselves.
32. **Minimal `single`.** `sc_thread_init`, `sc_thread_abi_1` and the six hooks (`sc_task_cancelled`, `sc_task_budget_ms`, `sc_task_on_cancel`, `sc_task_off_cancel`, `sc_task_slot`, `sc_task_slot_dtor`) behave as `bindings.md` §2.4 and §2.6 state for a program without scopes.
33. **OS bindings.** The `posix` binding implements every function of `bindings.md` §3.7 and of the tables in `fs.md` §9, `process.md` §9, `net.md` §9 and `time.md` §9 with the status scheme of §3.2, the environment snapshot (Q174), WTF-8 pass-through, the buffer protocol, and the wake-object cancellation pattern of §3.4 (inert under `single`). The `stdc` binding implements the C99 profile of `os.md` §9.1 (arguments, `getenv`, signal polling, `system`, wall clock in whole seconds, no-op stdio lock).

### Conformance (parent Requirement 29)

34. **cat.** `safec build spec/examples/cat.sc -o cat` builds under `--strict-c` (adds `-Wall -Wextra -pedantic -Werror`), and `tests/cat/run.sh` passes the eight cases of the prototype's `tests/m3` (stdin, `-`, one small file, 100 KB file, two files, empty file, 10-byte file, missing file with exit 1 and the name on stderr), plain and under ASan and UBSan.
35. **Q rows.** Every test of M6 carries `// q:` lines for the rows it covers; task e21 writes `Qn due M6` for each of Q50, Q63, Q68, Q70, Q71, Q72, Q146, Q148, Q155, Q158, Q160, Q161, Q172, Q201, Q202, Q203, Q204 (and `Qn n/a` with a reason for waived parts) into `tests/qrows.d/m6.txt`; `make qcheck STRICT=1 DUE=M6` passes.
36. **Build discipline.** Each stage ends with `make -C compiler test` green; new C follows the repo conventions (C11 for the compiler, C99 for `runtime/` and generated code, short Unix names, no comments that restate code, no mention of plan files in code). The build follows M0's layout contract: compiler sources go into `libcomp.a` by wildcard, unit tests are `$(B)/unit/test_X` run with `make -C compiler test-unit ONLY=test_X`, M6 adds only `mk/*.mk` fragments, codes come from `base/codes.h`, notes only through `diag_note`, and cross-milestone hooks are registration functions, never weak symbols (decision R2-9).

### Additions after review R4 (Requirements 37 to 40)

37. **Requirement dispatch at monomorphisation.** For each instance, every requirement-operation call (`CL_FN` to a requirement operation, or a call carrying `RQ_USER_WRITTEN`) is resolved with M4's `req_resolve` under the instance substitution (const arguments `Inst.cargs` included). A built-in satisfaction (`Ord(i32)`, `PartialEq(bool)`, integer `Hash`, …) lowers to the C operator or the intrinsic it names; a user or generic satisfaction (with its `where`) lowers to a call of the bound function's instance; `Drop` resolves to the drop glue; a `dyn` coercion builds its vtable from the same resolution. Test: `tests/emit/ok_reqdispatch.sc` (primitive, user and generic satisfaction, `Drop`, `Iterator` in `for`).
38. **Layout pragmas and `asm`** (§0.3, Q63; decision R4-9). `pragma(packed)` and `pragma(align(N))` on a struct lower to `__attribute__((packed))` and `__attribute__((aligned(N)))`, the layout model honours them (`layout_struct` takes the pragma bits and `align_req` from M3's `LayoutTypeOps`), and compile-time `sizeof`/`alignof`/`offset_of` agree with the C compiler (layout checks). `asm("...")` inside `unsafe` lowers to a GNU `__asm__ volatile` statement. Each use is listed in the build report; a target whose compiler family has no such extension rejects the use with E405 (provisional code, logged as a spec change).
39. **`std/setjmp`** (Q172, `errors.md` §5; decisions R2-10, R4-9). M6 owns the compiler-provided unit `std/setjmp.sc` (`JmpBuf`, the `setjmp` intrinsic, `longjmp`, all `unsafe`) and its lowering: `<setjmp.h>` is included only by units that use it, `JmpBuf` is `jmp_buf` wrapped in a struct, and every local of a function that calls `setjmp` is declared `volatile` (exception to D1) so values modified between `setjmp` and `longjmp` are defined. M5 reports E407 positions; M6 needs no extra check.
40. **`FLT_EVAL_METHOD`** (Q72). The C compiler probe records `__FLT_EVAL_METHOD__`; a value other than 0 stops the build (Requirement 15).

### Additions for the adopted proposals (Requirements 41 to 46; Q199 to Q205)

`typeof` (Q199) is resolved by M3 before lowering and needs no M6 work; the requirements below cover the other rows.

41. **Enum underlying types** (Q200). A plain enum with `: T` lowers to `typedef T' E;` (`T'` the C type of `T`), each use of a variant to the literal `((T')V)` of its discriminant, `match` to a `switch` on the discriminant, `as` to the value itself and `from_int` to a `switch` over the written discriminants (sparse values included). A payload enum with `: T` has the tag type `T'` with the written tags and the layout `{ T' tag; union u; }`. Enums without `: T` keep Requirement 6 (tag by variant count, Q50). C-ABI compatibility is tested against a C file that declares the same type and values.
42. **`restrict` on parameters** (Q201). With the default `--restrict=on`, a `mut(a, T)` parameter is `T *restrict`, a `ref(a, T)` parameter with a freeze `T` (no interior-mutable type of the Q155 list inside it, decided per instance) is `const T *restrict`, and a `slice_mut` or freeze `slice` parameter keeps its struct and the prologue hoists `T *restrict p_N = s.ptr;` that the body uses. Nothing else gets `restrict`: locals, fields, results, closure environments, `own`, `gc` and `ptr`. `--restrict=off` (recorded in the configuration hash) and `pragma(no_restrict)` on a function (`HirDef.attrs`) remove every qualifier. The conformance tests run with and without it and must give identical output (task e23).
43. **`vec(T, N)` and `mask(N)`** (Q202). The target key `simd` selects the lowering: `portable` (default in every preset) is a C99 struct `{ T' lane[N]; }` with element loops, and `vector_size` is the GCC/Clang `__attribute__((vector_size(N * sizeof(T))))` type with native operators (a listed target extension; E410 on a family without it). Lane-wise operations are one IEEE operation per lane, comparisons give `mask(N)` (portable: one byte per lane, 0 or 0xFF), `shuffle` indices are constants, checked `load`/`store` trap with the bounds message of Requirement 5, `reduce_add` uses the fixed balanced tree and `reduce_add_ordered` the left fold, and both lowerings give bit-identical results (tested). The size of `vec(T, N)` is `N * sizeof(T)`; its alignment is `alignof(T)` in `portable` mode and the compiler's in `vector_size` mode, and the layout checks cover both.
44. **Item attributes and target features** (Q202, Q204). `HirDef.attrs` lowers per compiler family: `inline` to C99 `inline` (with a `static` or `extern` definition by linkage), `noinline`, `cold`, `hot`, `section("x")`, `naked`, `interrupt`, `weak`, `used` to the GCC/Clang `__attribute__` forms, and `target_features("a", ...)` to `__attribute__((target("a,...")))`. An attribute the family cannot lower is E410, except the hints `cold` and `hot`, which are dropped with a build-report note. Every target-extension attribute is listed in the build report. The target key `features` lists the features the target guarantees (read by M5's unsafe check).
45. **Floating-point relaxation** (Q203). A unit whose `HirUnit.fp_mode` is `contract` or `reassoc` is compiled with the driver-owned relaxed flag set of its compiler family (`cc_fp_relaxed`; GCC/Clang `contract`: `-ffp-contract=fast` within the unit's file; `reassoc`: additionally `-fassociative-math -fno-signed-zeros -fno-trapping-math`; never `-ffinite-math-only`, reciprocal approximations or `-Ofast`; E410 for MSVC `reassoc` and for an unknown family), and the file's `#pragma STDC FP_CONTRACT` follows the mode. Only the unit's non-generic functions are relaxed: every generic instance the unit requests is emitted into a second file `FILE.strict.c`, compiled with the strict flags. The relaxed flags are a per-unit key of the configuration hash and are listed in the build report. E409 still applies to user-supplied flags only.
46. **`Held(a, T)`** (Q205). A field of type `Held` has no storage: it is omitted from the C struct, and a struct whose only fields are `Held` gets the one-byte member of Q68. `sizeof` and the layout checks agree.

## Design / Approach

### Stage map

```
         src/lower  (emitter)                         src/driver (target, cc, build, link, .sci)         runtime/  (libsafec)
M6a  layout model, target config, cc probe  --------------------------------------------------------------
M6r1                                                                                                       headers, trap, platform, mem, min. single
M6b  foundations: mangle, cnames, cwriter, #line, layout checks, literals, arithmetic helpers
M6r2                                                                                                       posix + stdc OS bindings
M6d1                                             compile/build/link, C-side .sci sections (@fnsum @layout @cexports), link checks, program init
M6c1  (needs M3 M4 M5)  mono, C types, SIR emission, driver glue for `compile`
M6c2                    intrinsics, drop glue, closures, trait objects, requires, foreign, main
M6d2                                             unit pipeline and .sci write (M2 file, M4 @sats/@inline), summaries
M6e   conformance: cat, matrix, error codes, Q rows, docs
```

### Decisions

**D1. SIR to C is a goto program.** One C function per SIR body. Locals are declared at the top of the function, every one zero-initialised (a policy of the emitter, not a language rule, so `-Wmaybe-uninitialized` never fires; in a function that calls `setjmp` every local is also `volatile`, Requirement 39), and each basic block that is a jump target is a label `sc_bbN:`; terminators become `goto`, `if (c) goto A; else goto B;`, `switch` with one `goto` per case, `return`, or a noreturn trap call. Locals never read get `(void)x;`, parameters never read too (`-Wunused-parameter` is in `-Wextra`), and a label is emitted only if targeted. Rationale: SIR already linearised evaluation order (§7.5), match lowering, drops and defers, so C expression nesting buys nothing and every C evaluation-order question disappears. `match` on integers needs no special case because M3/M5 already produce `switch` terminators; the C `switch` is the emitted form (§8.4). The zero-initialiser form (`= {0}` on nested aggregates, versus a `static const` zero object) is decided by `test_lw_zeroinit.c` under `-Wall -Wextra -pedantic -Wmissing-braces` on both compilers; the emitter uses whichever passes (b46).

**D2. One adapter header.** `src/lower/view.h` is the only header through which `src/lower/*.c` reach `sir/sir.h` and `sema/hir.h`; the other `src/lower` headers include `sema/types.h` (and `sir/sir.h` for prototypes only). It holds static inline accessors with `lv_` names over M3 to M5 (local count and types, blocks, statements, terminators, places and projections, operands, constants, origin spans). The names are those of the reconciled M3 and M5 plans (`SirUnit`, `SirBody`, `SirTerm` `TM_*`, `SirStmtKind` `ST_*`, `SirOpKind` `SO_*`, `SirBorrowKind` `SB_*`, `SirCastKind` `SCK_*`, `SirAggKind` `SAG_*`, `SirCalleeKind` `CL_*`, `RV_*`, `PJ_*`, `SirTy` `STK_*`, intrinsic ids `IN_*` from `sir/intrin.h`); task c01 binds them once against the merged headers. Everything else in `src/lower/` speaks `lv_*` and the types of `layout.h`, `cint.h`, and `Type *`.

**D3. Monomorphiser.** `mono.c` keeps a worklist of instances keyed by (definition id, tuple of `Type *` arguments, tuple of const arguments, M4's `Inst.cargs`). Types are hash-consed (M3), so the key is a pointer tuple and equality is pointer equality. The generic SIR body is not copied: the emitter reads each type through `mono_ty(m, t)` which applies the current substitution (`ty_subst`), and the emitted C name comes from the instance key (Q70 `G...E`). Roots of a unit: its `pub` non-generic functions and statics, `main`, `pub extern "C"` exports, and the bodies of test items in test mode. New instances found while emitting a body (call targets, drop glue, vtables, closure entry functions, constants) are appended to the worklist; an instance already present is a name lookup. A generic body defined in an imported unit is rebuilt into SIR from the inline HIR of the `.sci` (read through M4's `@inline` reader, then M5's `sir_build_body(CheckCx*, const HirDef*)`, no borrow check, because the body was checked once at its definition). SIR kinds are closed (M5), so there is no per-kind substitution table: M9's constructs reach M6 as intrinsic calls and M9 registers their C lowering with `intrin_register_emit`. Every requirement-operation call is resolved per instance with M4's `req_resolve` (Requirement 37, D14). Instances are `static`; their types are emitted in every using unit (Q71). The whole unit is lowered into memory (`LowerOut`) before anything is written, so post-lowering checks (M8's E214) can stop the build first (D12).

**D4. Helpers and traps.** Operations C leaves undefined or implementation-defined are emitted as `static inline` helpers, once per unit and per (operation, type) through `cw_once`, with names built by the mangler (`sc_H...` is the reserved kind `H`, so a helper never clashes with a user entity or with libsafec's lower-case names). The helper grammar follows §6.8 (every component has a kind tag): `H` + operation identifier + the operand types as generic-argument components, for example `sc_H3divGP3i32E(a, b, file, line, col)`, so `--demangle` needs no extra rule (fixed before task b10): shifts, `as` conversions of §4.8 (a table by source and target kind), float to integer, checked index. Wrapping `+ - *`, `-`, `~` are inline expressions through the unsigned type of at least 32 bits, as in the prototype (lower.c:784 to 800), so `int8_t + int8_t` never reaches `int` promotion. The helpers call `sc_trap*` from `safec_trap.h`. `file` is a per-unit `static const char sc_H4file[]` with the display path. This follows Q160 ("a libsafec routine formats integers"), decision R4-6 and the spec edit that adds the `sc_trap*` names to `bindings.md` §1.1.

**D5. Type lowering table.** `ctype.c` maps each `Type` to a C spelling and a definition record `{tag, members, deps[]}`; `ctype_order.c` forward-declares every tag and defines types in by-value dependency order (pointers need only the forward declaration). Spellings: `i8..u64` and `usize`/`isize` and the `c_*` types per §4.1 and §13.2; `bool` from `<stdbool.h>`; `char` as `uint32_t`; `own/ref/mut/gc/ptr(T)` as `T *` or `const T *` (a write through a `ref` to an interior-mutable type casts, Q155; `restrict` is never emitted); `ref/mut/own/gc` of a function type as the closure structs of §9.5; `slice(T)` and `slice_mut(T)` as one struct per element type `{T *ptr; size_t len;}`; `str` as one struct `{const uint8_t *ptr; size_t len;}`; arrays as `struct { T a[N]; }`; tuples `_0`..; enums `{uint8_t tag; union {...} u;}`; unions as C unions; function pointers as typedefs of the C function-pointer type. Helper type names use the `H` mangling kind and are identical in every unit.

**D6. Names and linkage.** `mangle.c` builds names from a component list (`mg_unit_path`, `mg_comp`, `mg_gen_begin/_arg_*/_end`) so tests need no `Type`; `names.c` (M6c1) maps items and instances to components through `view.h`. Identifier length is the length of the encoded text (so `my-lib.sc` gives `U6my_2dlibU2sc`, Open question 4). `cnames.c` decides `sc_X` escaping against four sets: C99 keywords, reserved identifiers (`_` plus uppercase or `_`, `__`), the `sc_` prefix, and names the output's headers define (a static table for the always-included headers in `cnames_std.c`, plus the declared names and macros M2's `cinclude` reports). Exported names of `pub extern "C" fn` are checked by M2 (E402) and kept.

**D7. Constants.** `consts.c` turns an M2 `CtVal` tree into a C initialiser: integers with the right suffix and the `(-MAX-1)` spelling for each signed minimum (the prototype review found the `INT_MIN` literal bug), floats as `%a` hexadecimal literals that round-trip, `INFINITY`/`-INFINITY`/`NAN`, strings as `{0x68, 0x69, 0}` initialiser lists (no char signedness or escape issues, NUL-safe), aggregates with designated initialisers.

**D8. Layout model and checks.** `layout.h` has the model (`LayoutModel`, built by `layout_model_from(cfg)` from the `prim[]` table of M2's `TargetCfg`), the C struct rule (`layout_struct`, `layout_union`, `layout_enum`, with the packed and `align(N)` attributes of Requirement 38), and `layout_type` over M3's `LayoutTypeOps` (declared once in `sema/layout_ops.h`, generic `(void *cx, const void *ty)` form with `pragmas` and `align_req`; M3's B39 is the adapter over `Type`, M2's `hir_layout.c` the adapter over `HirTy`). M2's compile-time interpreter uses `layout_type` for `sizeof`, `alignof` and `meta.offset_of`. `cwriter` registers every claim as `LayoutChk {id, kind, c_expr, expect, what}` and prints it as a typedef in the CHECKS section; the `.sci` keeps the list (`sci_layout.c`). When the C compiler rejects the file, `ccerr.c` finds `sc_layout_chk_N` in the diagnostic text (GCC and Clang both print the identifier), looks the id up, and reports E405 (width checks) or E408 (model values) with the type, target and both values; any other C error is E405 with the compiler text attached.

**D9. Target configuration.** `TargetCfg` is M2's (`sema/tcfg.h`, the one definition); task a02 adds by EDIT exactly the fields listed in Interfaces. `target.h` declares the file loader, presets and the capability and constant API; every key goes through M2's `tcfg_set`, so the file, the options and `target_const` cannot drift. Bindings are names or paths; `target_caps.c` has built-in capability tables for the reference bindings (`posix`, `stdc`, `none`, `single`) and reads `SC_THREAD_PARALLEL`, `SC_HAS_CLOCK` and the OS macros from the binding header (`cc -dM -E`) for a `PATH` binding. `ccprobe.c` probes with `$CC -dM -E -x c /dev/null`, which gives the family (`__clang__`, `__GNUC__`, `_MSC_VER`), version, `__FLT_EVAL_METHOD__` (Requirement 40) and the macro-set hash. This is the only C-compiler probe in the project (decision R2-9): M2's `cinclude` runs the preprocessor through `cc_run` and reads the identity from `CcInfo`; M8 extends the probe (binding headers, `--check-target`) by editing M6's files in named tasks. The configuration hash is M2's `iface_config_hash` (one implementation, key-sorted `key=value` text); M6 contributes only the C-compiler identity text (`cc_canon.c`). The thread-binding default of a preset falls back to `single` when `libsc_thread_<name>.a` is not built (`bindings.md` §2.6), with a note in the report. The three presets (`linux-x86_64`, `linux-aarch64`, `arm32-none`) are M6's; M8 never creates a preset file again.

**D10. `.sci` sections** (decision R4-3). One format, M2's: an s-expression file of `(@NAME …)` sections registered with `iface_register_kind(name, write, read)`; unknown sections are kept on rewrite. M6 registers `@fnsum`, `@layout` and `@cexports` (`sci_m6.c`) and writes no file framing of its own. Source, dependency, configuration, embed and cinclude records and staleness are M2's; `@sats` and `@inline` are written by M4 (M6 reads them through M4's readers); `@laws` is M7's; M8 adds `@defs` and capability bits inside `@fnsum` records. Whether an inline body passes C.5 is M7's `c5_admissible`, consulted by M4's `@inline` writer.

**D11. Build and link.** `build_plan.c` computes the import closure from interfaces (M2 `modules.h`), the topological order, and asks M2's `ensure_current` for staleness; `build_run.c` compiles each stale unit by running a fresh `Session` through `unit_compile` (D12), then `cc -c`; `link_set.c` computes the linked set from `@fnsum` sections: each function lists the capabilities it uses directly (leaf rule: a call to a foreign or intrinsic function whose C name has a binding-family prefix; M8g replaces the leaf table through `summary_set_leaf_fn` with its `capmap`, Open question 5) and its callees; the closure from `main` gives the set; `link_init.c` writes the C text of `sc_program_init`; `link_chk.c` runs the check table; `link_run.c` assembles objects, archives in the order thread, GC, OS, math, trap, platform, mem (trap always when a trap site exists; platform when hosted; mem unless `c_mem`), foreign objects, and runs the linker; `ldmsg.c` maps linker text to E406 (hooks, ABI objects, duplicates); freestanding links (no hosted platform archive, user hooks required) are handled here too (decision R4-2). Archive search is in `paths.c`: `$SAFEC_HOME`, else relative to the executable, `$(B)/rt/` in a development tree.

**D12. Unit pipeline file.** `src/driver/unit_pipe.c` runs steps 5 to 8 of §2.2 after M2 to M4's stages: borrow check and unsafe check (M5), the registered hooks, lowering into memory, the registered post-lowering checks, then the `.c` and `.sci` write (nothing is written when a check fails). Other milestones never edit it: they call `unit_pipe_hook(UP_AFTER_CHECKS, fn)` (M7's proof stage) or `unit_pipe_hook(UP_AFTER_LOWER, fn)` (M8's E214, which reads the in-memory `Summary`) at session init. It is a stage function in M0c's `Stage` table (`pipeline.c`).

**D13. libsafec layout** (decision R4-11). Archives are `$(B)/rt/libsc_<family>.a` for families without bindings (`libsc_trap.a`, `libsc_platform.a`, `libsc_mem.a`) and `$(B)/rt/libsc_<family>_<binding>.a` for bindings (`libsc_thread_single.a`, `libsc_os_posix.a`, `libsc_os_stdc.a`; M8 and M9 add theirs), one object per `.c`. `mk/runtime.mk` defines the macro `$(call sc_rt_archive,NAME,SRCS,FLAGS)`; every archive lists its sources explicitly (no implicit `common/` fold), so `libsc_thread_single.a` gets M9's `common/{ring,util}.c` and M8's posix and c11 archives get M8's `common/{tcb,impl,prim}` sources. M8 (`mk/rt_*.mk`) and M9 (`mk/rt_thread_single.mk`) only call the macro. Object files live in `$(B)/rt/obj/<archive>/` so equal basenames in different archives never collide. A template rule compiles `atomic_X.c` once per width with `-DSC_W=n`. Compile flags: `-std=c99 -Wall -Wextra -pedantic -Werror -O2 -g` and, for `os/posix`, `-D_GNU_SOURCE`; `mem` adds `-fno-builtin -fno-tree-loop-distribute-patterns` where supported. The linked archives are built without sanitizers; runtime unit tests (`tests/runtime/`) compile the same sources with `-fsanitize=address,undefined` into `$(B)/rt-san/`. One header-check script (`tests/runtime/hdrcheck.sh`, task r33) checks every `runtime/include` header; M8 and M9 add no second one.

**D14. Requirement dispatch** (Requirement 37). `reqcall.c` runs inside the instance walk: for a call whose callee is a requirement operation it calls `req_resolve(gen, req, args, …)` with the substituted arguments, then emits by the answer: built-in satisfaction → the C operator or the intrinsic of the prelude declaration; satisfaction with a bound function → `mono_request` of that function's instance and a direct call; `Drop` → glue; `dyn` → the vtable entry (i25). A failed resolution at this point is an internal error (M4 already checked the generic body).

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
#if defined(__GNUC__) || defined(__clang__)                            /* constant expressions, no <math.h> (R4-7) */
#define SC_INF_F64 (__builtin_inf())
#define SC_NAN_F64 (__builtin_nan(""))
#define SC_INF_F32 (__builtin_inff())
#define SC_NAN_F32 (__builtin_nanf(""))
#endif
typedef union { uint64_t u; double d; } sc_f64_bits;                   /* other compilers: the emitter writes a bit-pattern object */
typedef union { uint32_t u; float f; } sc_f32_bits;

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
SC_NORETURN void sc_trap_stub(const char *family, const char *fn); /* M8 none stubs: "FN: trap: binding not selected: FAMILY" */
SC_NORETURN void sc_trap_deadlock(const char *what);              /* single binding (M9) */
#define sc_trap_unreachable(f, l, c) sc_trap((f), (l), (c), SC_TRAP_UNREACHABLE)   /* name used by M5 invariant I5 */
```

`safec_thread.h` declares exactly the names, types and macros of `bindings.md` §2.1 to §2.4 and includes `safec_thread_conf.h` from the binding directory (`SC_*_SIZE`, `SC_THREAD_PARALLEL`, `SC_HAS_CLOCK`, `SC_HAS_LOCK_FREE_ATOMIC64`, which M9's plan also names). `safec_os.h` declares `sc_handle_t`, the `SC_E_*` kinds, `sc_os_*`, `sc_env_*`, `sc_sig_*`, `sc_stdio_*`, and the structs and functions of the fs, proc, net and time tables (`sc_stat`, `sc_dirent`, `sc_dir_t`, `sc_child_t`, `sc_proc_spec`, `sc_bytes`, `sc_sockaddr`, `sc_fs_*`, `sc_proc_*`, `sc_io_wait_any`, `sc_net_*`, `sc_time_*`) and includes `safec_os_conf.h` (the `SC_HAS_*` macros). It is the only declaration of the OS binding (M8 adds no `safec_os_*.h`); every prototype is on one line, so M8's `none`-stub generator can read it. `safec_gc.h` is complete when M6 writes it, so M6's lowering of `gc.*` and of a GC-carrying `box`, M8's adapter and M10's Dyn runtime all use one set of names (bindings.md §4.2 to §4.4 leave them open; these are the fixed choice):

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

M6 only declares them; M8 implements them. A `gc.*` use under `--gc-binding=none` is E214 (M8), so no GC stub exists. The spec edit of decision R4-6 records these names in `bindings.md` §4. `safec_math.h` declares the math binding interface, the `sc_math_*` and `sc_math_*f` names of `bindings.md` §5.2; M8 implements them and may only add declarations.

### Owned: `src/driver/target.h`, `ccdrv.h`, `paths.h` (stage M6a)

`TargetCfg` is declared once, in M2's `src/sema/tcfg.h` (M2 owns it, the host preset, `tcfg_set`, `tcfg_text` and the single configuration hash `iface_config_hash`). M2's fields stay as they are (`int arch, os, endian`, `ptr_bits`, `usize_bits`, `hosted`, `debug`, `test_mode`, `int gc_binding, thread_binding, os_binding, math_binding`, the `c_*` flags, `entropy`, `poll_interval_ms`, `has[32]`, `prim[24]`). Task a02 adds by EDIT exactly these fields and their `tcfg_set` keys, nothing else:

```c
/* added to M2's struct TargetCfg by M6 task a02 */
char *name;                                            /* preset name or file path */
char *binding_path[4];                                 /* PATH bindings (gc, thread, os, math) when *_binding == BIND_PATH */
bool c_char_signed; bool has_c_ssize; uint32_t max_align;   /* layout model beyond prim[] */
char **cflags; uint32_t ncflags;                       /* target-file `cflags`, appended to the C compiler line (E409 source) */
char **link;   uint32_t nlink;                         /* foreign objects and libraries named in the file */
int simd;                                              /* SIMD_PORTABLE (default) | SIMD_VECTOR_SIZE (Q202, key `simd`) */
char **features; uint32_t nfeatures;                   /* target features the target guarantees (Q202, key `features`; M5's unsafe rule) */
```

`target.h` declares only the API over that struct; the enums below give names to M2's `int arch, os, endian` values (variant order = `std/target`, `spec/lib/target.md` §3):

```c
typedef enum { ARCH_X86, ARCH_X86_64, ARCH_ARM32, ARCH_AARCH64, ARCH_RISCV32, ARCH_RISCV64, ARCH_WASM32, ARCH_OTHER } Arch;
typedef enum { OS_FREESTANDING, OS_LINUX, OS_MACOS, OS_WINDOWS, OS_FREEBSD, OS_NETBSD, OS_OPENBSD, OS_OTHER } OsKind;
typedef enum { END_LITTLE, END_BIG } Endian;

typedef union { bool b; uint32_t u; int e; } TargetVal;                /* e: variant index of Arch, Os, Endian */
typedef struct { enum { TC_BOOL, TC_U32, TC_ARCH, TC_OS, TC_ENDIAN } kind; TargetVal v; } TargetConst;

bool target_load(const Paths *p, const char *name_or_path, TargetCfg *out, Diags *d);   /* preset or file; NULL name = host */
bool target_parse_text(const char *text, size_t n, const char *origin, TargetCfg *io, Diags *d);
bool target_cap(const TargetCfg *c, const char *name);                                  /* "HAS_GC", "HAS_CLOCK", ... */
bool target_const(const TargetCfg *c, const char *name, TargetConst *out);              /* every constant of target.md §3 */
void target_cc_canon(const CcInfo *cc, Sb *out);   /* C-compiler identity text; M2's iface_config_hash hashes it with the TargetCfg keys */
void target_free(TargetCfg *c);

typedef enum { CC_UNKNOWN, CC_GCC, CC_CLANG, CC_MSVC } CcFamily;             /* the one family enum; M8 uses it (CC_MSVC is data only) */
typedef struct { CcFamily fam; char *path, *name, *version; int major, minor; int flt_eval_method; char macro_hash[65]; } CcInfo;
typedef struct { int status; char *out, *err; size_t nerr; } CcRun;                    /* status: exit code, 128+sig, or -1 */
bool cc_probe(const char *cc, CcInfo *out, Diags *d);
int cc_run(char *const argv[], CcRun *r);                                              /* fork/exec, capture stdout and stderr */
const char *const *cc_fp_flags(const CcInfo *c, size_t *n);                            /* {"-ffp-contract=off"} for GCC, Clang */
const char *cc_refused(size_t argc, const char *const *argv);                          /* offending option or NULL (E409) */
bool cc_options(const TargetCfg *c, const Options *o, char ***argv, size_t *n, Diags *d);  /* --cc-flag (repeatable), SAFEC_CFLAGS, target cflags; E409 names the source */
bool cc_fp_relaxed(const CcInfo *c, int fp_mode, const char *const **flags, size_t *n, Diags *d);  /* Q203: driver-owned set for M2's FPM_CONTRACT/FPM_REASSOC; E410 when the family has none */

typedef struct { char *root, *target_dir, *std_dir, *prelude_dir, *rt_include, *rt_lib; } Paths;
bool paths_find(const char *argv0, Paths *out);                                        /* $SAFEC_HOME, exe-relative, dev tree */
char *paths_rt_archive(const Paths *p, const char *group, const char *name);            /* NULL if not built */
```

Target-file key set (documented in `docs/target-format.md`; the spellings the spec lacks are recorded by the spec edits of decision R4-8): `arch os endian ptr_bits usize_bits hosted debug gc_binding thread_binding os_binding math c_setjmp c_stdio c_stdlib c_time c_mem entropy poll_interval_ms cflags link` and the layout keys `size_<p>` and `align_<p>` for `p` in `i16 i32 i64 f32 f64 ptr fnptr usize isize c_char c_short c_int c_long c_longlong c_ssize bool char`, plus `c_char_signed`, `max_align`, `simd` (`portable` or `vector_size`) and `features` (comma list) (Q202).

### Owned: `src/lower/layout.h`, `cint.h` (stages M6a, M6b)

```c
typedef enum { LP_I8, LP_I16, LP_I32, LP_I64, LP_F32, LP_F64, LP_BOOL, LP_CHAR, LP_PTR, LP_FNPTR, LP_USIZE, LP_ISIZE,
               LP_C_CHAR, LP_C_SHORT, LP_C_INT, LP_C_LONG, LP_C_LLONG, LP_C_SSIZE, LP_COUNT } LayoutPrim;   /* unsigned share the signed entry */
typedef struct { uint32_t size, align; } SzAl;
typedef struct LayoutModel { SzAl p[LP_COUNT]; bool c_char_signed, has_c_ssize; uint32_t max_align; } LayoutModel;
void layout_model_from(const TargetCfg *c, LayoutModel *out);                       /* from M2's prim[] and M6's fields */
typedef struct { uint64_t size, align; uint64_t *off; size_t n; } Layout;           /* off: field offsets, arena-owned */
typedef struct { bool packed; uint32_t align; } LayoutAttr;                         /* pragma(packed), pragma(align(N)); align 0 = none */
bool layout_struct(const LayoutModel *m, const SzAl *items, size_t n, LayoutAttr at, Arena *a, Layout *out);  /* C rule; n == 0 gives size 1 (Q68) */
bool layout_union(const LayoutModel *m, const SzAl *items, size_t n, Layout *out);
bool layout_enum(const LayoutModel *m, size_t nvariants, const SzAl *tag, const Layout *payload, Arena *a, Layout *out);  /* tag NULL: by count (Q50); else the underlying T (Q200) */
bool layout_vec(const SzAl *lane, uint32_t n, bool vector_size, uint32_t cc_vec_align, SzAl *out);  /* Q202: size n*lane; align lane or the compiler's */
bool layout_mask(uint32_t n, SzAl *out);                                           /* Q202 portable mask: n bytes */
bool layout_array(const SzAl *elem, uint64_t n, SzAl *out);                         /* n == 0 gives size 1 */
/* LayoutTypeOps and LayoutKind (LK_*) are M3's, declared once in sema/layout_ops.h (generic (void *cx, const void *ty)
   form with pragmas and align_req); layout.h includes it and declares no second struct. */
bool layout_type(const LayoutModel *m, const LayoutTypeOps *ops, const void *ty, Arena *a, Layout *out);  /* reads ops->pragmas, ops->align_req */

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
void mg_helper(Mangler *m, const char *op);                   /* H + op; operand types follow as generic arguments: sc_H3divGP3i32E */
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
                 const char *display_path; bool (*discharged)(void *cx, uint32_t call_id); void *discharged_cx;
                 GenCtx *gen; CheckCx *chk; } LowerOpts;                      /* gen: req_resolve, @inline; chk: sir_build_body */
typedef struct { Cw *cw; Cw *strict_cw; Summary *sum; const CExport *exports; size_t nexports; } LowerOut;  /* in memory; strict_cw non-NULL for a relaxed unit: its generic instances (Q203) */
int lower_unit(const LowerOpts *o, const SirUnit *u, Arena *a, Diags *d, LowerOut *out);          /* 0 ok */
typedef void (*MainEmitFn)(Emit *e, const char *main_cname);                                       /* M10: test-mode entry */
void lower_set_main_emitter(MainEmitFn fn);                                                        /* default emits int main(...) */
/* M9: initialiser of a top-level const whose value is a call of a constant constructor (Atomic/Mutex
   storage, Q143). consts.c asks each registered function first; true = it emitted the initialiser. */
typedef bool (*ConstInitFn)(struct Emit *e, const struct HirExpr *init, const Type *ty);
void lower_register_const_init(ConstInitFn fn);

void emit_printf(Emit *e, const char *fmt, ...);                                  /* into the current function body, tracks #line */
const char *emit_type_name(Emit *e, Type *t);                                     /* C spelling, emits the definition once */
void emit_drop(Emit *e, Type *t, const char *place);                              /* calls (and requests) the drop glue */

/* restrict.h (Q201) */
typedef enum { RSQ_NONE, RSQ_RESTRICT, RSQ_CONST_RESTRICT, RSQ_HOIST } RestrictQual;
RestrictQual restrict_param(Emit *e, const HirDef *fn, const Type *param_ty);     /* RSQ_NONE under --restrict=off or pragma(no_restrict) */
bool ty_is_freeze(Emit *e, const Type *t);                                        /* no Q155 interior-mutable type inside, per instance */
/* emit.h additions (Q202, Q204) */
const char *emit_fn_attrs(Emit *e, const HirDef *fn);                             /* attribute text per CcFamily; E410; build-report entries */
const char *emit_vec_type(Emit *e, const Type *t);                                /* TY_VEC / TY_MASK in the selected simd mode */

Mono *mono_new(Arena *a, const LowerOpts *o);
const Inst *mono_request(Mono *m, const HirDef *def, const Type *const *targs, size_t n,
                         const ConstTerm *const *cargs, size_t nc);              /* idempotent; M4's Inst with its C name */
const Type *mono_ty(const Mono *m, const Type *t);                                /* substitute the current instance */
const char *mono_reqcall(Mono *m, Emit *e, const SirCall *c);                     /* D14: req_resolve, then operator, intrinsic or instance call */
const Inst *mono_next(Mono *m);                                                   /* worklist pop, NULL when empty */

typedef struct { const char *name; Type *ty; bool pub; } CExport;                 /* external C names defined, for [cexports] */

typedef void (*IntrinEmitFn)(Emit *e, const SirCall *c, const char *dst);
typedef struct IntrinDef { const char *unit, *name; IntrinEmitFn emit; bool ct_only; } IntrinDef;
const IntrinDef *intrin_find(const char *unit, const char *name);                 /* by (compiler-provided unit, intrinsic name) */
extern const IntrinDef *const intrin_groups[];                                    /* table of arrays, NULL ends each, written once */
void intrin_register_emit(uint16_t intrin_id, IntrinEmitFn fn);                   /* lowering of M5 rows owned elsewhere (M9: IN_SCOPE_*, IN_TASK_*, IN_SLEEP, IN_CHECKPOINT) */
```

`view.h` exposes (all `static inline`, `lv_` prefix): `lv_body_*` (local count, local type, param count, return type, block count), `lv_block_*` (statement count, statement i, terminator), `lv_stmt_kind`, `lv_term_kind`, `lv_place_*` (local, projection count, projection kind and operand), `lv_operand_*`, `lv_const`, `lv_origin_pos`, `lv_call_*` (callee kind, callee def, type arguments, destination, next block), and `lv_unit_*` (bodies, statics, test items, imports, foreign declarations with header source).

### Owned: `src/driver/{build,link,sumry,report,unit_pipe,cmd_build}.h` (stages M6d1, M6d2)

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
Cap summary_leaf_cap(const char *foreign_cname);                   /* sc_os_ -> CAP_OS ... or CAP_COUNT (stub table) */
typedef Cap (*LeafCapFn)(const char *foreign_cname);
void summary_set_leaf_fn(LeafCapFn fn);                            /* M8g installs its capmap (exact libc names) */
void sci_m6_register(void);                                        /* iface_register_kind for @fnsum, @layout, @cexports */

/* link.h */
typedef struct LinkSet { bool gc, thread, os, math; char *thread_name, *os_name; bool fell_back; } LinkSet;
bool link_set_compute(const Summary *const *units, size_t n, const char *entry, const TargetCfg *c, LinkSet *out);
char *link_init_source(const LinkSet *s);                          /* the C text of sc_program_init */
typedef struct LinkCtx { const BuildPlan *plan; const TargetCfg *cfg; const LinkSet *set; Diags *d; } LinkCtx;
typedef struct { const char *name; int (*run)(LinkCtx *c); } LinkCheck;      /* 0 ok */
extern const LinkCheck link_checks[];                              /* cnames, prelude (M6); coherence (M8h); proofdeps, gate (M7e) */

/* unit_pipe.h */
typedef enum { UP_AFTER_CHECKS, UP_AFTER_LOWER } UnitPipePoint;
typedef int (*UnitPipeFn)(Session *s, const SirUnit *u, const LowerOut *lo);   /* nonzero stops the unit, nothing is written */
void unit_pipe_hook(UnitPipePoint at, UnitPipeFn fn);              /* M7 (proof) and M8 (E214) register at session init */
int unit_compile(Session *s, FileId root, UnitOut *out);           /* steps 5-8 of §2.2 */

/* cmd_build.h: M6's command functions; rows in M0c's cmds.c (compile and check are M2's rows, cmd_sema.h) */
int cmd_build(Session *s);  int cmd_link(Session *s);  int cmd_demangle(Session *s);  int cmd_test(Session *s);   /* cmd_test: stub, M10 replaces the body */
```

The CLI flags M6 adds to M0c's `options.c` table (M6's marked section of `Options` in `options.h`), in M6's one designated driver task (a03), with the spellings of decision R4-8: `--target`, `--cc`, `--cc-flag` (repeatable), `-o`, `--out-dir` (default `sc-out/`), `--ld-flag` (repeatable), `--link`, `--strict-c`, `--no-line-directives`, `--f-disable-boundscheck`, `--report[=FILE]`, `--keep-c`, `--emit-c`, `--demangle`, `--restrict=on|off`; the environment variables `CC` and `SAFEC_CFLAGS` (M6 owns both, read in `cc_options`). Not M6's: `--no-rebuild`, `--test-mode` and every `tcfg_set` override (M2's rows), the binding-table options and `--check-target` (M8f rows).

### Consumes (reconciled with M0 to M5 and M7)

| From | Header: symbol | Used by |
|---|---|---|
| M0 | `base/hash.h` (`sha256_*`, `sha256_hex`), `base/vec.h`, `base/map.h`, `base/strbuf.h` (`Sb`), `base/codes.h` (`E_404` … `E_409`), `base/diag.h` (`diag_add` returning `DiagId`, `diag_note`, `diag_fix`; `Pos{0,0}` = no position) | everything |
| M0c | `driver/options.h` (M6's marked `Options` section), `options.c` (`OptRow`), `pipeline.c` (`Stage`), `cmds.h`/`cmds.c` (`Cmd` rows), `session.h` (`Session`) | CLI (task a03) |
| M0 | `tests/run.sh` directives and modes, `tests/lib/mode.sh` (task c52 is M6's one edit: real `compile` and `run` modes), `tests/qrows.d/` | tests |
| M2 | `sema/tcfg.h` (`TargetCfg`, `tcfg_set`, `tcfg_text`, `tcfg_host`), `sema/interface.h` (`iface_register_kind`, `IfaceWriteFn`/`IfaceReadFn`, `iface_load`, `ensure_current`, `StaleWhy`, `iface_config_hash`, `CfgKV`), `sema/modules.h` (closure, canonical paths, `unit_is_compiler_provided`), `sema/cinclude.h` (header text, form, order, declared names and macros, source of each foreign declaration), `ct/value.h` (`CtVal`), embed records, hidden-export records in `@decls` (decision R2-2), `driver/cmd_sema.h` (`cmd_compile`, which M6c1 EDITs) | target, build plan, `.sci`, constants, foreign emission |
| M3 | `sema/types.h` (`TyCtx`, `const Type *`, `TY_*`, `Type.shape`, `ConstKind`, `ty_subst`), `sema/traits.h` (`ty_is_copy`, `ty_needs_drop`, `ty_is_gc_carrying`), `sema/layout_ops.h` (`LayoutTypeOps`, `LK_*`, `LP_PACKED`/`LP_ALIGN`), `typer.h` (`tc_layout_ops`) | `view.h`, `ctype`, `layout_type` |
| M4 | `sema/generics.h` (`GenCtx`, `gen_ctx`, `Inst` with `cargs`/`ncargs`, `inst_intern`), `sema/reqs.h` (`req_resolve`, `req_get`, satisfaction iteration, `Drop` lookup), M4's `@sats` and `@inline` readers (`iface_sats.c`, `iface_inline.c`), `prelude/*.sc` intrinsic declarations | mono, requirement dispatch, imported bodies, intrinsics |
| M5 | `sir/sir.h` (`SirUnit`, `SirBody`, `SirLocalDecl`, `SirBlock`, `SirStmt` `ST_*`, `SirTerm` `TM_*` with `cond`/`cond_whole`, `SirRvalue` `RV_*`, `SirOperand` `SO_*`, `SirPlace`/`SirProj` `PJ_*`, `SirCallee` `CL_*` with `def` and `intrinsic`, `SirBorrowKind` `SB_*`, `SirCastKind` `SCK_*`, `SirAggKind` `SAG_*`, `DROP_*`), `sir/tyview.h` (`SirTy`, `STK_*`), `sir/intrin.h` (`IN_*`, `intrin_flags`, `intrin_name`), `check/check.h` (`CheckCx`, `sir_build_body(CheckCx*, const HirDef*)`, `check_unit`), invariants I1 to I7. SIR kinds are closed: no `SIR_EXT_BASE`. Bounds, division, shift and conversion checks are not SIR statements; the emitter inserts them | `view.h`, emitter |
| M7 | `proof_discharged(res, call_id)` (default: emit every `requires` check), `c5_admissible(fn)` (used by M4's `@inline` writer); M7e fills `lchk_proofdeps.c`/`lchk_gate.c`; M7 registers its proof stage with `unit_pipe_hook` | requires, link checks |

### Provided to other milestones

- **To M2:** `cc_probe`, `cc_run`, `CcInfo`, `target_cc_canon` (the one C-compiler probe, decision R2-9), `target_const`, `target_cap`, `target_load` (target-file parser over `tcfg_set`), `layout_type`/`layout_model_from` (compile-time `sizeof`, `alignof`, `meta.offset_of` through M2's `hir_layout_ops`), `Paths`; `@layout`, `@cexports`, `@fnsum` registered with M2's registry. Hidden exports get external linkage under the `cname` recorded in `@decls`.
- **To M4:** nothing new; M6 reads `@sats`/`@inline` through M4's readers and calls `req_resolve`.
- **To M7:** `unit_pipe_hook(UP_AFTER_CHECKS, …)` (no edit of `unit_pipe.c`), `LowerOpts.discharged`, the `lchk_proofdeps.c` and `lchk_gate.c` rows of the link-check table (M7e fills them), `--report` is the build report (M7 uses `--proof-report=`).
- **To M8** (decision R4-2: M6 owns the mechanisms, M8 extends them by EDIT in named tasks; these files exist): `src/driver/ccprobe.c`, `ccrun.c`, `ccflags.c` (`cc_refused`, `cc_fp_flags`), `ccinv.c` (`cc_options`), `ldmsg.c`, `link_set.c`, `link_init.c`, `link_checks.c` (pairing row added by M8h), `lchk_coh.c` (M8h fills), `link_run.c`, `report.c`, `target_caps.c`, `paths.c`, `sumry.c` (`Summary`, `Cap`, `summary_set_leaf_fn` for M8g's `capmap`), `sci_m6.c` (`@fnsum` records gain M8's capability bits), `unit_pipe_hook(UP_AFTER_LOWER, …)` for E214 over the in-memory `Summary`; `targets/*.target` (all three presets are M6's); `runtime/include/safec_gc.h` and `safec_math.h` (M8 implements, may only add declarations), `safec_os.h` (one prototype per line, read by M8's `none`-stub generator), `sc_trap_stub(family, fn)`, `mk/runtime.mk` with `sc_rt_archive` (M8 adds `mk/rt_*.mk`), `tests/runtime/hdrcheck.sh`.
- **To M9:** `Emit`, `emit_printf`, `emit_type_name`, `emit_drop`, `intrin_register_emit` (lowering of the concurrency intrinsics), `Mangler`, `lower_register_const_init` (constant-constructor initialisers of top-level `const`), `target_cap(cfg, "HAS_CLOCK")`, the initial `safec_thread.h` (M9.0 completes it) and the minimal `runtime/thread/single/` (M9d replaces the files), `sc_trap_deadlock`, `sc_rt_archive` with explicit source lists, M6's allocation helper (`intrin_alloc.c`: `box` lowering with the trap on failure) for heap task nodes.
- **To M10:** `lower_set_main_emitter` (test-mode entry, no edit of M6's emitter), the `cmd_test.c` stub and `test` row (M10 EDITs the body), `test_mode` in the configuration hash, the link-plan rule that program objects come before libsafec archives (a user `sc_platform_trap` overrides the hosted one).

## Execution plan

Paths are relative to `compiler/`. A header-only scaffold task may exceed 150 changed lines. M6 follows M0's build layout contract: compiler sources go into `libcomp.a` by wildcard, M6 adds only `mk/*.mk` fragments and never edits the `Makefile`; task a03 is M6's one designated driver task (`options.h` M6 section, `options.c`, `pipeline.c`, `cmds.c`); `main.c` is never edited. A `[test]` task that creates `tests/unit/test_X.c` is done when `make -C compiler test-unit ONLY=test_X` passes. Tests use M0's runner (`tests/run.sh`, area directories with a `mode` file, `// q:` lines). Runtime tests: `tests/runtime/test_<archive>_*.c` links the archive named by its prefix (`core`, `single`, `posix`, `stdc`) and is built with sanitizers by the `test-rt` rule of `mk/runtime.mk`.

### Stage order and overlap

| Stage | Content | Needs | Can run beside | Pool | Tasks | Max width |
|---|---|---|---|---|---|---|
| M6a | target configuration, layout model, C compiler driver, M6's driver rows | M0a, M0b, M0c, M2a (`tcfg.h`), M3a (`layout_ops.h`) | M6r1 | 6 | 24 | 13 |
| M6r1 | libsafec headers, trap, platform, `mem*`, minimal `single` | M0a, M0b | M6a | 5 | 17 | 6 |
| M6b | emission foundations: mangling, C names, writer, literals, helpers | M6a | M6r2 | 6 | 27 | 16 |
| M6r2 | `posix` and `stdc` OS bindings | M6r1 | M6b, M6d1 | 6 | 31 | 21 |
| M6d1 | C-side `.sci` sections, build plan, link, `sc_program_init`, link checks, commands | M6a, M6b, M6r1, M2c | M6r2 | 5 | 25 | 14 |
| M6c1 | mono, requirement dispatch, C types, names, constants, SIR emission, `compile` glue, enum underlying types, `restrict`, `vec`, attributes, relaxed units | M3e, M4d, M5e, M6a, M6b, M6d1 | none | 6 | 51 | 26 |
| M6c2 | intrinsics, drop glue, closures, trait objects, requires, foreign, `main`, `std/setjmp`, pragmas and `asm`, `vec` methods | M6c1 | M6d2 | 6 | 39 | 22 |
| M6d2 | unit pipeline and `.sci` write, summaries | M6c1, M4d | M6c2 | 3 | 12 | 7 |
| M6e | conformance: cat, matrix, error codes, Q rows, docs, with/without `restrict` | M6c2, M6d2, M6r2 | none | 4 | 17 | 14 |

Total 243 tasks. **Waves:** (1) M6a with M6r1; (2) M6b, M6r2 and M6d1 together; (3) after M3 to M5 merge, M6c1; (4) M6c2 with M6d2; (5) M6e. Waves 1 and 2 need no SIR, so they run while M1 to M5 are in progress. M6c1's `[scaffold]` task c01 needs only the headers of M3 and M5, so the orchestrator may start it as soon as those scaffolds merge. M7 and M8 register their pipeline steps through `unit_pipe_hook`, so no later stage rewrites a file another milestone edited.

**Critical path:** M5 merged → M6c1 (scaffold → code-1 → code-2 → test → review) → M6c2 → M6e. M6d2 runs beside M6c2. Everything before M6c1 is off the critical path if it finishes before M5.

Batch order inside every stage is `[scaffold]` → `[code-1]` → `[code-2]` → `[test]` → `[review]`; fix batches are added at run time. `done when` is `make -C compiler` unless stated; test tasks use `make -C compiler test` or the named script.

### Stage M6a: target configuration, layout model, C compiler driver

Pool 6. Widths: scaffold 3, code-1 13, code-2 1, test 6, review 1.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| a01 | scaffold | CREATE `tests/unit/cctest.h` (helpers: write a C string to a temp file, run `$CC` with flags, capture diagnostics, run the result) | none | `make -C compiler` |
| a02 | scaffold | CREATE `src/lower/layout.h` (includes M3's `sema/layout_ops.h`, declares no `LayoutTypeOps`), `src/driver/target.h`, `src/driver/ccdrv.h`, `src/driver/paths.h` (declarations exactly as in Interfaces); EDIT M2's `src/sema/tcfg.h` and `src/sema/tcfg.c` (exactly the fields and `tcfg_set` keys listed in Interfaces, including `simd` and `features` of Q202; M2's fields unchanged) | none | `make -C compiler` |
| a03 | scaffold | EDIT M0c's driver (M6's one designated driver task): `src/driver/options.h` (M6's marked `Options` section: every M6 option of Interfaces), `options.c` (rows `--target`, `--cc`, `--cc-flag`, `-o`, `--out-dir`, `--ld-flag`, `--link`, `--strict-c`, `--no-line-directives`, `--f-disable-boundscheck`, `--report`, `--keep-c`, `--emit-c`, `--demangle`, `--restrict=on|off` (Q201)), `pipeline.c` (Stage row `lower` → `unit_pipe` after M5's `borrowck`), `cmds.c` (rows `build`, `link`, `test`, `demangle`); CREATE `src/driver/cmd_build.h`, `src/driver/unit_pipe.h`, stubs `cmd_build.c`, `cmd_link.c`, `cmd_test.c` ("not implemented", exit 2), `cmd_demangle.c`, `unit_pipe.c` (later tasks replace the bodies) | none | `make -C compiler` |
| a10 | code-1 | CREATE `src/driver/target_parse.c` (`target_parse_text`: lines, comments, key kinds, errors with file and line; every key through M2's `tcfg_set`) | a02 | `make -C compiler` |
| a12 | code-1 | CREATE `src/driver/target_preset.c` (`target_load`: toolchain target dir, path with `/`, host by `uname`; `target_free`) | a02 | `make -C compiler` |
| a13 | code-1 | CREATE `src/driver/target_caps.c` (`target_cap`, `target_const`, built-in tables for `posix`, `stdc`, `none`, `single`, PATH probing through `cc -dM -E`) | a02 | `make -C compiler` |
| a14 | code-1 | CREATE `src/driver/cc_canon.c` (`target_cc_canon`; extra hash keys `restrict` (Q201) and the per-unit `fp` key with the unit's mode and relaxed flag set (Q203); the configuration hash itself is M2's `iface_config_hash`) | a02 | `make -C compiler` |
| a15 | code-1 | CREATE `src/driver/ccrun.c` (`cc_run`: fork, exec, capture, signal status) | a02 | `make -C compiler` |
| a16 | code-1 | CREATE `src/driver/ccprobe.c` (`cc_probe`: family, version, `__FLT_EVAL_METHOD__`, macro-set hash; the project's only probe) | a02 | `make -C compiler` |
| a17 | code-1 | CREATE `src/driver/ccflags.c` (`cc_fp_flags`, `cc_refused` with the six refused options, `cc_options`: `--cc-flag`, `SAFEC_CFLAGS`, target `cflags`, E409 naming the source; E409 for `flt_eval_method != 0`; `cc_fp_relaxed`: the driver-owned relaxed sets of Requirement 45, E410 for MSVC `reassoc` and an unknown family) | a02 | `make -C compiler` |
| a18 | code-1 | CREATE `src/driver/paths.c` (`paths_find`, `paths_rt_archive`) | a02 | `make -C compiler` |
| a19 | code-1 | CREATE `src/lower/layout_model.c` (`layout_model_from` over M2's `prim[]` and M6's fields, `cint` inputs, accessors) | a02 | `make -C compiler` |
| a20 | code-1 | CREATE `src/lower/layout_struct.c` (`layout_struct` with `LayoutAttr` packed and `align(N)`, `layout_union`, `layout_array`) | a02 | `make -C compiler` |
| a21 | code-1 | CREATE `src/lower/layout_type.c` (`layout_type` over M3's `LayoutTypeOps`, reading `pragmas` and `align_req`) | a02 | `make -C compiler` |
| a22 | code-1 | CREATE `targets/linux-x86_64.target`, `targets/linux-aarch64.target`, `targets/arm32-none.target` (all three presets are M6's; `arm32-none` values from the AAPCS tables; every preset has `simd = portable` and an empty `features`) | a02 | `make -C compiler` |
| a23 | code-1 | CREATE `src/lower/layout_vec.c` (`layout_vec`, `layout_mask` of Requirement 43; `cc_vec_align` from the probe for `vector_size`) | a02 | `make -C compiler` |
| a31 | code-2 | CREATE `src/lower/layout_enum.c` (`layout_enum`: tag by variant count, or the underlying `T` when given (Q200), union of payloads, one struct per variant) | a20 | `make -C compiler` |
| a40 | test | CREATE `tests/unit/test_drv_target.c` (file and preset parsing; the `arm32-none` layout values compared with a table of documented AAPCS sizes and alignments, independent of the host compiler); CREATE `tests/target/` fixtures (`ok_*.target`, `err_unknown_key.target`, `err_poll0.target`, `err_dup.target`) | a10, a12, a22 | `make -C compiler test-unit ONLY=test_drv_target` |
| a41 | test | CREATE `tests/unit/test_drv_caps.c` (every `HAS_*` for all four bindings and `hosted = false`) | a13 | `make -C compiler test-unit ONLY=test_drv_caps` |
| a42 | test | CREATE `tests/unit/test_drv_hash.c` (M6's extra keys `cc`, `fp-flags`, `release`, `c99` through M2's `iface_config_hash`: deterministic, flipping each changes the hash) | a14 | `make -C compiler test-unit ONLY=test_drv_hash` |
| a43 | test | CREATE `tests/unit/test_drv_cc.c` (probe `$CC`, canned probe texts with `__FLT_EVAL_METHOD__` 0 and 2, fp flags, six refused options from each source, `cc_run` exit and signal status, `cc_fp_relaxed` per family including E410 for MSVC `reassoc` and an unknown family) | a15..a17 | `make -C compiler test-unit ONLY=test_drv_cc` |
| a44 | test | CREATE `tests/unit/test_lw_layout.c` (C struct rule against the compiler's `offsetof` and `sizeof` for random field lists, `[0]T`, empty struct, enum tag by count, enum with underlying `u8`/`i16`/`c_int` and a payload enum with tag `u16`, `vec`/`mask` in both modes against the compiler's `sizeof`/`_Alignof` of the C types, host preset equals `cc` values) | a19..a21, a23, a31 | `make -C compiler test-unit ONLY=test_lw_layout` |
| a45 | test | CREATE `docs/target-format.md` (key set including `simd` and `features`, defaults, presets, hash input) | a22 | `test -s docs/target-format.md` |
| a50 | review | review the stage against `modules-and-tooling.md` §5, `target.md` §3, `bindings.md` §1.4 | all | reviewer notes |

### Stage M6r1: libsafec core

Pool 5. Widths: scaffold 5, code-1 6, test 5, review 1. Starts at once, beside M6a.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| r01 | scaffold | CREATE `mk/runtime.mk` (M6r1 owns the libsafec build; M8a and M9 only add `mk/rt_*.mk` fragments that call its macro): `$(call sc_rt_archive,NAME,SRCS,FLAGS)` building `$(B)/rt/libsc_NAME.a` from an explicit source list, objects in `$(B)/rt/obj/NAME/`, one object per `.c`; archives `trap`, `platform`, `mem`, `thread_single` (its rule moves to M9's `mk/rt_thread_single.mk` in M9.0 task Z10; until then it lives here), `os_posix`, `os_stdc`; `RTFLAGS` (C99 flags of D13); template rule for `atomic_*.c` with `-DSC_W`; targets `test-rt-core` (explicit `tests/runtime/test_core_*.c` and `test_single_hooks.c` plus `hdrcheck.sh`) and `test-rt-os` (explicit `tests/runtime/test_posix_*.c` and `test_stdc_*.c`, guarded by `$(wildcard ...)` until M6r2 creates them) built with sanitizers into `$(B)/rt-san/` and appended to `TEST_TARGETS` (M0's `Makefile` owns the top-level `test-rt` dispatcher over all `test-rt-*` targets; `mk/runtime.mk` never redefines `test-rt` or globs all `test_*.c`); CREATE `tests/runtime/rt.h` (C99 CHECK macros, a capture hook for `sc_platform_trap` with `longjmp`) | none | `make -C compiler` |
| r02 | scaffold | CREATE `runtime/include/safec_base.h` (with `SC_INF_*`/`SC_NAN_*` and the bit-pattern unions), `safec_platform.h`, `safec_trap.h`, `runtime/trap/trapfmt.h` (internal: `trapfmt_line`), `runtime/mem/mem.h` (`SC_MEMFN(name)` renaming macro for tests) | none | `make -C compiler` |
| r03 | scaffold | CREATE the initial `runtime/include/safec_thread.h` (all of `bindings.md` §2.1 to §2.4; M9.0 completes it as ABI-1 and M8 builds `posix`/`c11` against it), `runtime/thread/single/safec_thread_conf.h` (`SC_THREAD_PARALLEL 0`, `SC_HAS_CLOCK 1`, `SC_HAS_LOCK_FREE_ATOMIC64 1`, sizes), `runtime/thread/single/single.h` (internal main-task state) | none | `make -C compiler` |
| r04 | scaffold | CREATE `runtime/include/safec_os.h` (§3.1 to §3.7 and the fs, proc, net, time tables; one prototype per line), `runtime/os/posix/safec_os_conf.h`, `runtime/os/stdc/safec_os_conf.h` (capability macros of `target.md` §3 last bullet) | none | `make -C compiler` |
| r05 | scaffold | CREATE `runtime/include/safec_gc.h`, `runtime/include/safec_math.h` | none | `make -C compiler` |
| r10 | code-1 | CREATE `runtime/trap/trapfmt.c` (compose line, decimal formatting, `\xNN` escape, 1024 truncation with `...`, no allocation, bounded buffer) | r02 | `make -C compiler` |
| r11 | code-1 | CREATE `runtime/trap/sc_trap.c`, `sc_trap_bounds.c`, `sc_trap_op.c` (kind texts table lives in `sc_trap.c`) | r02 | `make -C compiler` |
| r12 | code-1 | CREATE `runtime/trap/sc_trap_explicit.c`, `sc_trap_startup.c`, `sc_trap_stub.c` (`FN: trap: binding not selected: FAMILY`), `sc_trap_deadlock.c` | r02 | `make -C compiler` |
| r13 | code-1 | CREATE `runtime/platform/sc_platform_trap.c`, `sc_platform_abort.c` (hosted: `fwrite` to `stderr`, `abort`), `sc_errno_get.c`, `sc_errno_set.c` | r02 | `make -C compiler` |
| r14 | code-1 | CREATE `runtime/mem/memcpy.c`, `memmove.c`, `memset.c`, `memcmp.c` (plain byte loops through `SC_MEMFN`) | r02 | `make -C compiler` |
| r15 | code-1 | CREATE `runtime/thread/single/sc_thread_init.c`, `sc_thread_abi.c`, `sc_task_cancelled.c`, `sc_task_budget_ms.c`, `sc_task_on_cancel.c`, `sc_task_off_cancel.c`, `sc_task_slot.c`, `sc_task_slot_dtor.c` (main-task semantics only) | r03 | `make -C compiler` |
| r30 | test | CREATE `tests/runtime/test_core_trap.c` (exact lines for bounds with signed and unsigned index, explicit message with NUL, `\n`, DEL, 2000-byte message, op values, startup) | r10..r12 | `make -C compiler test-rt` |
| r31 | test | CREATE `tests/runtime/test_core_mem.c` (the four functions against a model, overlap cases, sizes 0 to 300, alignment offsets) | r14 | `make -C compiler test-rt` |
| r32 | test | CREATE `tests/runtime/test_core_platform.c` (child process: stderr bytes equal the line, status SIGABRT; errno shim) | r13 | `make -C compiler test-rt` |
| r33 | test | CREATE `tests/runtime/test_single_hooks.c`, `tests/runtime/hdrcheck.sh` (the one header check for every `runtime/include` header and every binding conf header: each alone under `-std=c99 -pedantic -Werror`, no platform header included, every declared name starts with `sc_` or `SC_`; M8 and M9 add no second script) | r15, r02..r05 | `make -C compiler test-rt` |
| r34 | test | CREATE `docs/runtime.md` (archive layout, flags, hook contract, header and conf rules, how to add a binding) | r01 | `test -s docs/runtime.md` |
| r40 | review | review against `bindings.md` §1, §2.1, §2.4, §2.6, §6 and `language.md` §14.4 | all | reviewer notes |

### Stage M6b: emission foundations

Pool 6. Widths: scaffold 2, code-1 16, test 8, review 1. Starts after M6a.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| b01 | scaffold | CREATE `src/lower/cint.h`, `src/lower/mangle.h`, `src/lower/cnames.h` | M6a | `make -C compiler` |
| b02 | scaffold | CREATE `src/lower/cwriter.h`, `src/lower/cconst.h`, `src/lower/chelp.h` | M6a | `make -C compiler` |
| b10 | code-1 | CREATE `src/lower/mangle.c` (components, unit path, generic arguments, helper names `mg_helper` with typed operand components, `mg_finish`) | b01 | `make -C compiler` |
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
| b40 | test | CREATE `tests/unit/test_lw_mangle.c` (the two examples of §6.8 byte for byte, generic `G..E`, helper names, `-` to `_2d`, round trip over 10,000 random paths and every helper name) | b10, b11 | `make -C compiler test-unit ONLY=test_lw_mangle` |
| b41 | test | CREATE `tests/unit/test_lw_cnames.c` (`int` to `sc_Xint`, `errno` to `sc_Xerrno`, `sc_`-prefixed, `_Foo`, `__x`; mangled names never reserved) | b12, b13 | `make -C compiler test-unit ONLY=test_lw_cnames` |
| b42 | test | CREATE `tests/unit/test_lw_cwriter.c` (section order, include dedupe, `#line` change-only, path escaping, layout check text and classification) | b14..b16 | `make -C compiler test-unit ONLY=test_lw_cwriter` |
| b43 | test | CREATE `tests/unit/test_lw_cconst.c` (every signed minimum compiles under `-pedantic -Werror`; random doubles round-trip through `strtod`; NUL and 0xFF string bytes) | b17..b19 | `make -C compiler test-unit ONLY=test_lw_cconst` |
| b44 | test | CREATE `tests/unit/test_lw_chelp_arith.c` (generate helpers for all `IntKind`, compile with `cctest.h` at `-O0` and `-O2` under UBSan, exhaustive 8-bit and sampled wider checks against a reference model for wrap, div, rem) | b17, b20, b21 | `make -C compiler test-unit ONLY=test_lw_chelp_arith` |
| b45 | test | CREATE `tests/unit/test_lw_chelp_conv.c` (shifts, casts, f2i, index: exhaustive 8-bit, boundary values for wider; trap sites call a recording `sc_trap*` stub) | b22..b25 | `make -C compiler test-unit ONLY=test_lw_chelp_conv` |
| b46 | test | CREATE `tests/unit/test_lw_zeroinit.c` (nested aggregate zero-initialiser forms under `-Wall -Wextra -pedantic -Wmissing-braces` on GCC and Clang; fails when neither form is clean, and prints the winning form on success) | b14 | `make -C compiler test-unit ONLY=test_lw_zeroinit` |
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
| s40 | test | CREATE `tests/runtime/test_posix_os.c` (args, env snapshot, cwd, chdir, pid, hostname, entropy, buffer protocol with `need`) | s10, s12..s15 | `make -C compiler test-rt` |
| s41 | test | CREATE `tests/runtime/test_posix_fs.c` (temp dir round trip: open, write, read, seek, stat, rename, copy, dir iteration, remove tree, error kinds) | s19..s23 | `make -C compiler test-rt` |
| s42 | test | CREATE `tests/runtime/test_posix_proc.c` (spawn `/bin/sh -c`, pipes, wait, timeout, kill, detach reaping) | s24, s25 | `make -C compiler test-rt` |
| s43 | test | CREATE `tests/runtime/test_posix_net.c` (loopback TCP and UDP, accept timeout, resolve `localhost`) | s26..s28 | `make -C compiler test-rt` |
| s44 | test | CREATE `tests/runtime/test_posix_sig_time.c` (watch, raise, take, wait with timeout; mono and wall clocks monotonic and sane) | s16..s18 | `make -C compiler test-rt` |
| s45 | test | CREATE `tests/runtime/test_stdc_os.c` (profile subset, polling slice from `poll_interval_ms`) | s29, s30 | `make -C compiler test-rt` |
| s46 | test | CREATE `docs/runtime-os.md` (status mapping, wake object, WTF-8 notes, stdc profile) | s10..s30 | `test -s docs/runtime-os.md` |
| s47 | test | CREATE `tests/runtime/test_posix_link.sh` (links a program using one function and checks the link map pulls one object) | s12 | `make -C compiler test-rt` |
| s50 | review | review against `bindings.md` §3 and the function tables of `fs.md`, `process.md`, `net.md`, `time.md` §9 | all | reviewer notes |

### Stage M6d1: interface data sections, build plan, link, program init, CLI

Pool 5. Widths: scaffold 2, code-1 14, test 8, review 1. Starts after M6a, M6b (for `mangle.h` used by `cmd_demangle.c`), M6r1 and M2c (interface registry, staleness) are merged; beside M6r2.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| d01 | scaffold | CREATE `src/driver/build.h`, `src/driver/link.h`, `src/driver/sumry.h`, `src/driver/report.h` (declarations of Interfaces) | M6a | `make -C compiler` |
| d02 | scaffold | CREATE stubs `src/driver/lchk_coh.c` (M8h fills it), `lchk_proofdeps.c`, `lchk_gate.c` (M7e fills them; program checks 3 and 5), each returning 0 | M6a | `make -C compiler` |
| d10 | code-1 | CREATE `src/driver/ccinv.c` (command lines for `cc -c` and the link: `-std=c99`, fp flags, `-I` runtime include and binding dirs, `cc_options`, `--ld-flag`, `--strict-c`; refusal check) | d01 | `make -C compiler` |
| d11 | code-1 | CREATE `src/driver/ccerr.c` (C compiler text: layout check ids to E405 or E408, other to E405) and `src/driver/ldmsg.c` (linker text: `sc_platform_*` unresolved to E406 naming the hook, ABI object missing, duplicate symbol) | d01 | `make -C compiler` |
| d14 | code-1 | CREATE `src/driver/sci_m6.c` (`sci_m6_register`: `@layout` and `@cexports` writers and readers through M2's `iface_register_kind`; hidden exports listed with their `cname`) | d01 | `make -C compiler` |
| d15 | code-1 | CREATE `src/driver/sci_fnsum.c` (`@fnsum`: one record per function with capability bits and callees; the record keeps room for M8's bits) | d01 | `make -C compiler` |
| d17 | code-1 | CREATE `src/driver/build_plan.c` (closure, topological order, staleness from M2's `ensure_current`/`StaleWhy`, propagation, `--no-rebuild` E404, E406 for an unrebuildable mismatch) | d01 | `make -C compiler` |
| d18 | code-1 | CREATE `src/driver/build_run.c` (per-unit `Session`, `unit_compile`, `cc -c`, object paths, `--out-dir` layout, `--keep-c`; a relaxed unit's `FILE.c` gets `cc_fp_relaxed` flags and its `FILE.strict.c` the strict flags (Q203)) | d01 | `make -C compiler` |
| d19 | code-1 | CREATE `src/driver/link_set.c` (`link_set_compute`: closure over summaries from `main`, OS implies thread, `single` fallback when the archive is missing) | d01 | `make -C compiler` |
| d20 | code-1 | CREATE `src/driver/link_init.c` (`link_init_source`: includes for linked bindings, order, `(void)` casts, volatile ABI reads, no calls for an empty set) | d01 | `make -C compiler` |
| d21 | code-1 | CREATE `src/driver/link_checks.c` (the table), `src/driver/lchk_cnames.c` (duplicate external names, both units named) | d01 | `make -C compiler` |
| d22 | code-1 | CREATE `src/driver/lchk_prelude.c` (one laws hash across units), `src/driver/link_run.c` (objects before archives, archive order thread, GC, OS, math, trap, platform, mem; freestanding links; link command; exit status 0, 1, 2) | d01 | `make -C compiler` |
| d23 | code-1 | CREATE `src/driver/report.c` (build report, `--report`; lists `restrict` off, relaxed units with their flags, `vector_size` use and target-extension attributes) | d01 | `make -C compiler` |
| d24 | code-1 | EDIT `src/driver/cmd_build.c`, `src/driver/cmd_link.c` (replace a03's stubs) | d01 | `make -C compiler` |
| d25 | code-1 | EDIT `src/driver/cmd_demangle.c` (replaces a03's stub; stdin or arguments; calls M6b's demangler) | d01, M6b | `make -C compiler` |
| d26 | code-1 | CREATE `src/driver/sumry.c` (`Summary` implementation, `summary_leaf_cap` stub prefix table, `summary_set_leaf_fn`) | d01 | `make -C compiler` |
| d40 | test | CREATE `tests/unit/test_drv_opts.c` (every M6 flag row, `SAFEC_CFLAGS`, E409 through options) | d10 | `make -C compiler test-unit ONLY=test_drv_opts` |
| d41 | test | CREATE `tests/unit/test_drv_ccinv.c` and `test_drv_ccerr.c` (canned GCC and Clang texts for each classification, plus a real failing compile of a bad layout check) | d10, d11 | `make -C compiler test-unit ONLY=test_drv_ccinv` |
| d42 | test | CREATE `tests/unit/test_drv_sci.c` (round trip of `@layout`, `@cexports`, `@fnsum` through M2's registry; an unknown foreign section survives a rewrite) | d14, d15 | `make -C compiler test-unit ONLY=test_drv_sci` |
| d43 | test | CREATE `tests/unit/test_drv_plan.c` (fake interfaces and a stubbed `ensure_current`: closure, order, propagation, E404, E406) | d17, d18 | `make -C compiler test-unit ONLY=test_drv_plan` |
| d44 | test | CREATE `tests/unit/test_drv_linkset.c` (summaries to sets, OS implies thread, fallback, empty set) | d15, d19, d26 | `make -C compiler test-unit ONLY=test_drv_linkset` |
| d45 | test | CREATE `tests/unit/test_drv_init.c` (generated `sc_program_init` compiles under `-std=c99 -Werror` against the runtime headers and runs against `libsc_thread_single.a` with stub OS functions defined by the test; the posix archive variant is `tests/build/summary/` of M6d2) | d20, M6r1 | `make -C compiler test-unit ONLY=test_drv_init` |
| d46 | test | CREATE `tests/build/run.sh`, `tests/build/link_e2e/` (hand-written C units and `.sci` fixtures built through M2's writer: link succeeds, duplicate external name fails with both units, missing hook fails naming it) | d17..d24 | `make -C compiler test` |
| d47 | test | CREATE `docs/build.md` (commands, flags, outdir layout, exit statuses, link checks table) | d10..d25 | `test -s docs/build.md` |
| d50 | review | review against `modules-and-tooling.md` §5 and `language.md` §2.1, §2.4, Q148, Q158 | all | reviewer notes |

### Stage M6c1: monomorphiser, C types, SIR emission, `compile` glue

Pool 6. Widths: scaffold 4, code-1 26, code-2 4, test 15, review 2. Starts after M3e, M4d, M5e and M6a, M6b, M6d1 are merged. The test tasks use `safec build` and M0's `run` and `compile` modes.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| c01 | scaffold | CREATE `src/lower/view.h` (the `lv_` adapter over the merged M3 and M5 headers, names as in Consumes; a comment block lists the mapping) | M3, M5 | `make -C compiler` |
| c02 | scaffold | CREATE `src/lower/mono.h`, `src/lower/ctype.h`, `src/lower/names.h` | M3, M4 | `make -C compiler` |
| c03 | scaffold | CREATE `src/lower/emit.h`, `src/lower/intrin.h`, `src/lower/lower.h`, `src/lower/restrict.h` (and the per-kind emitter declarations `emit_rv_*`, `emit_term_*`, `emit_stmt_*`, `emit_vec_*`, `emit_fn_attrs`, `emit_vec_type`) | M3, M5 | `make -C compiler` |
| c04 | scaffold | CREATE `tests/emit/mode` (`run`), `tests/emit/lib/out.sc` (decimal and string output through a hand-declared `write`), `tests/build/mode` | none | `make -C compiler` |
| c10 | code-1 | CREATE `src/lower/mono.c` (worklist, instance keys, `mono_request`, `mono_next`) | c02 | `make -C compiler` |
| c11 | code-1 | CREATE `src/lower/mono_subst.c` (`mono_ty`, instance keys with const arguments, imported generic bodies from M4's `@inline` reader through `sir_build_body`) | c02 | `make -C compiler` |
| c12 | code-1 | CREATE `src/lower/ctype.c` (scalars, pointers and borrows, function pointers, `emit_type_name`) | c02 | `make -C compiler` |
| c13 | code-1 | CREATE `src/lower/ctype_agg.c` (structs with `pragma(packed)`/`align(N)` attributes from `LayoutTypeOps.pragmas`, unions, tuples, array wrappers, `[0]T`, empty structs, slices, `str`, enums with tag and payload structs; enums with an underlying `T`: `typedef T' E;` for plain enums and tag type `T'` for payload enums (Q200); `Held` fields omitted (Q205)) | c02 | `make -C compiler` |
| c14 | code-1 | CREATE `src/lower/ctype_order.c` (forward tags, dependency order, cycles through pointers) | c02 | `make -C compiler` |
| c15 | code-1 | CREATE `src/lower/names.c` (item and instance names through `Mangler`, field escaping, exact names, `H` helper names) | c02 | `make -C compiler` |
| c16 | code-1 | CREATE `src/lower/consts.c` (`CtVal` to initialiser, statics, the `const` rules of Q155 and Q161, string data; `lower_register_const_init` table consulted first for the const-global path) | c02 | `make -C compiler` |
| c17 | code-1 | CREATE `src/lower/emit_fn.c` (prototype, parameter list, local declarations with zero-init, `volatile` locals in a function that calls `setjmp`, used-local and label analysis, `(void)` casts, function frame; parameter qualifiers and the slice prologue through `restrict.h`; attribute text through `emit_fn_attrs`) | c03 | `make -C compiler` |
| c18 | code-1 | CREATE `src/lower/emit_operand.c` (operands, constants, copy and move) | c03 | `make -C compiler` |
| c19 | code-1 | CREATE `src/lower/emit_place.c` (field, deref with `->`, array wrapper `.a`, checked index through `chelp_index`, enum payload access, slice element) | c03 | `make -C compiler` |
| c20 | code-1 | CREATE `src/lower/emit_rv_arith.c` (binop on integers with wrap, div, shift; floats; comparisons; bool; pointer comparison) | c03 | `make -C compiler` |
| c21 | code-1 | CREATE `src/lower/emit_rv_unop.c` (neg, not, bitnot) | c03 | `make -C compiler` |
| c22 | code-1 | CREATE `src/lower/emit_rv_cast.c` (`as` conversions by kind through `chelp_cast_int`, `chelp_f2i`, float widths, pointer casts, enum to integer: the discriminant for enums with `= e` (Q200)) | c03 | `make -C compiler` |
| c23 | code-1 | CREATE `src/lower/emit_rv_ref.c` (borrow, address, `raw_ptr`, deref of borrows, interior-mutable cast) | c03 | `make -C compiler` |
| c24 | code-1 | CREATE `src/lower/emit_rv_aggr.c` (struct, tuple, array literal with `..`, enum variant construction with the written tag value, designated initialisers) | c03 | `make -C compiler` |
| c25 | code-1 | CREATE `src/lower/emit_rv_slice.c` (range indexing with bounds, `.len`, `str` literal, slice of array) | c03 | `make -C compiler` |
| c26 | code-1 | CREATE `src/lower/emit_term.c` (goto, branch, switch with typed case values (the discriminants of Q200), return, trap, diverge) | c03 | `make -C compiler` |
| c27 | code-1 | CREATE `src/lower/emit_call.c` (direct, function pointer, foreign with variadics, `pub` imports as extern prototypes; summary and call-edge notes) | c03 | `make -C compiler` |
| c28 | code-1 | CREATE `src/lower/emit_stmt.c` (assign, storage marks, no-op markers, `#line` before each statement) | c03 | `make -C compiler` |
| c29 | code-1 | CREATE `src/lower/sumry_note.c` (collects per-function leaf capabilities and call edges during emission into a `Summary`) | c03 | `make -C compiler` |
| c30 | code-1 | CREATE `src/lower/emit_hdrs.c` (headers in the output: `cinclude` in order, C99 table headers, the generated set; layout checks for configuration claims) | c03 | `make -C compiler` |
| c31 | code-1 | CREATE `src/lower/reqcall.c` (`mono_reqcall`: `req_resolve` per instance, built-in satisfaction to operator or intrinsic, bound function to instance call, `Drop` to glue; D14) | c02 | `make -C compiler` |
| c32 | code-1 | CREATE `src/lower/ctype_vec.c` (`emit_vec_type`: `vec(T, N)` and `mask(N)` C types in `portable` and `vector_size` mode, one typedef per instance, layout checks; Requirement 43) | c02 | `make -C compiler` |
| c33 | code-1 | CREATE `src/lower/emit_vec.c` (lane-wise `SO_*` operations on `TY_VEC` operands, comparisons to `mask`, in both modes) | c03 | `make -C compiler` |
| c34 | code-1 | CREATE `src/lower/restrict.c` (`ty_is_freeze` per instance, `restrict_param`, prologue hoist text; `--restrict=off` and `pragma(no_restrict)`) | c03 | `make -C compiler` |
| c35 | code-1 | CREATE `src/lower/emit_attrs.c` (`emit_fn_attrs`: Requirement 44 table per `CcFamily`, E410, hints dropped with a report note, build-report entries) | c03 | `make -C compiler` |
| c40 | code-2 | CREATE `src/lower/emit_c.c` (`Emit`, `emit_printf`, the dispatch tables by closed SIR kind, `vec` operands routed to `emit_vec.c`) | c10..c35 | `make -C compiler` |
| c41 | code-2 | CREATE `src/lower/emit_unit.c` (section assembly, roots, worklist loop, reachability, `CExport` list; for a relaxed unit, generic instances go to `LowerOut.strict_cw` and the main file's `FP_CONTRACT` pragma follows the mode (Q203)) | c10..c35 | `make -C compiler` |
| c42 | code-2 | CREATE `src/lower/lower_api.c` (`lower_unit`, options, diagnostics) | c10..c35 | `make -C compiler` |
| c43 | code-2 | EDIT M2's `src/driver/cmd_compile.c` and `src/driver/unit_pipe.c` (replace a03's stub: stages up to SIR and the borrow check, `UP_AFTER_CHECKS` hooks, `lower_unit` into memory, `UP_AFTER_LOWER` hooks, then write `FILE.c` and, for a relaxed unit, `FILE.strict.c`; `--out-dir`, `--emit-c`, `--no-line-directives`, `--strict-c` check of the result) | c10..c35 | `make -C compiler` |
| c50 | test | CREATE `tests/emit/ok_int_wrap.sc`, `ok_int_wrap.out` (wrap on every integer type, `// q: Q83`) | c43 | `make -C compiler test` |
| c51 | test | CREATE `tests/emit/ok_div_shift_cast.sc`, `trap_div0.sc`, `trap_div_min.sc`, `trap_shift.sc`, `trap_f2i.sc`, `trap_char_cast.sc` | c43 | `make -C compiler test` |
| c52 | test | EDIT `tests/lib/mode.sh` (M6's one edit of `mode.sh`: real command lines for `compile` and `run`: `--out-dir`, `-o`, `SAFEC_CFLAGS`, `--strict-c`) | c43 | `make -C compiler test` |
| c53 | test | CREATE `tests/emit/ok_struct_array.sc`, `ok_zero_len.sc` (arrays, `[0]T`, empty struct, nested arrays, assignment copies; `// q: Q68`) | c43 | `make -C compiler test` |
| c54 | test | CREATE `tests/emit/ok_slice_str.sc`, `trap_bounds.sc`, `trap_bounds_neg.sc` (`index 7 out of range for length 4` exact; `// q: Q160`) | c43 | `make -C compiler test` |
| c55 | test | CREATE `tests/emit/ok_enum_match.sc`, `ok_tuple.sc` (payload and plain enums, `switch` and `if` forms, `// q: Q50`) | c43 | `make -C compiler test` |
| c56 | test | CREATE `tests/emit/ok_const_static.sc`, `ok_float_const.sc` (Q155 const and non-const statics via `--emit-c` grep, Q161 float constants, struct-literal const; `// q: Q155 Q161`) | c43 | `make -C compiler test` |
| c58 | test | CREATE `tests/emit/ok_reqdispatch.sc` (primitive, user and generic satisfaction with `where`, `Drop`, `Iterator` in `for`; `// q: Q71`) | c43 | `make -C compiler test` |
| c57 | test | CREATE `tests/emit/ok_names.sc`, `ok_main_forms.sc`, `ok_foreign.sc` (keyword locals, `errno`, `sc_` names, `pub extern "C"`, both `main` forms, variadic foreign, hand prototype versus `cinclude`; `// q: Q70 Q148`) | c43 | `make -C compiler test` |
| c59 | test | CREATE `tests/emit/ok_enum_repr.sc` (`: u8` with sparse values, `as`, `from_int`, `match`, `c_int` and `i16` underlying, payload enum with tag `u16`; `// q: Q200`) and `tests/build/enum_cabi/` (a C file declares the same types and values; sizes, values and payload layout agree across the call boundary) | c43 | `make -C compiler test` |
| c60 | test | CREATE `tests/emit/ok_restrict.sc` (through `--emit-c`: `restrict` on `mut` and freeze `ref` parameters, none on a `ref` of a type containing a `Cell`, the slice prologue, none at all with `--restrict=off` and on a `pragma(no_restrict)` function; run output identical in both builds; `// q: Q201`) | c43 | `make -C compiler test` |
| c61 | test | CREATE `tests/emit/ok_vec_ops.sc` (lane-wise arithmetic on every element kind, comparisons, `select`; built with `simd = portable` and with `--target-key=simd=vector_size`, outputs identical; `// q: Q202`) | c43 | `make -C compiler test` |
| c62 | test | CREATE `tests/emit/ok_attrs.sc` (each attribute on GCC/Clang through `--emit-c`, report entries, `target_features`) and `tests/unit/test_lw_attrs.c` (the family table: E410 cases for `CC_MSVC` and `CC_UNKNOWN`, hints dropped; `// q: Q204`) | c43 | `make -C compiler test` |
| c63 | test | CREATE `tests/emit/ok_held.sc` (structs with `Held` fields: `sizeof` equals the struct without them, a struct of only `Held` fields has size 1, layout checks pass; `// q: Q205`) | c43 | `make -C compiler test` |
| c64 | test | CREATE `tests/build/fp_relax/` (a `pragma(fp(contract))` unit and a `fp(reassoc)` unit: the cc lines carry the relaxed sets, the generic instance in `FILE.strict.c` is compiled strict, the configuration hash differs from the strict build, the report lists the flags; `// q: Q203`) | c43 | `make -C compiler test` |
| c70 | review | review emitted C for the sample tests under GCC and Clang `-Wall -Wextra -pedantic -Werror -O2`; compare lowering rules of §4.3 to §4.4, §6.4, §7.1, §8.4 | all | reviewer notes |
| c71 | review | review `view.h` against the merged M3 and M5 headers; check that no `src/lower/*.c` includes `sir/sir.h` or `sema/hir.h` (only `view.h` does) | all | reviewer notes |

### Stage M6c2: intrinsics, drop glue, closures, trait objects, requires, foreign, `main`

Pool 6. Widths: scaffold 3, code-1 22, code-2 2, test 11, review 1.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| i01 | scaffold | CREATE `src/lower/glue.h`, `src/lower/closure.h`, `src/lower/vtable.h` | M6c1 | `make -C compiler` |
| i02 | scaffold | CREATE `tests/emit/intrin_cov.sh` (lists every run-time intrinsic declaration of `prelude/*.sc`, `std/setjmp` and the run-time parts of `std/target`, skipping `ct_only` entries such as `meta.*`, and fails when `intrin_find` has no entry and no registered emitter); CREATE `mk/emit.mk` (target `test-intrin` running it, appended to `TEST_TARGETS`) | M6c1 | `make -C compiler` |
| i03 | scaffold | CREATE `src/lower/requires.h` (the call-site check, `Emit.discharged`) | M6c1 | `make -C compiler` |
| i10 | code-1 | CREATE `src/lower/intrin.c` (`intrin_find`, group table `intrin_groups`, `intrin_register_emit` by M5 intrinsic id) | i01 | `make -C compiler` |
| i11 | code-1 | CREATE `src/lower/intrin_alloc.c` (`box`, `box_zeroed`, `try_box`, `try_box_zeroed`, `free`, `unbox`: `calloc` with the trap on failure; the allocation helper M9 uses for heap task nodes) | i01 | `make -C compiler` |
| i12 | code-1 | CREATE `src/lower/intrin_mem.c` (`swap`, `replace`, `take`, `volatile_read`, `volatile_write`, `get_unchecked`, `get_unchecked_mut`) | i01 | `make -C compiler` |
| i13 | code-1 | CREATE `src/lower/intrin_trap.c` (`trap(msg)`, `unreachable()`, `sizeof` and `alignof` run-time forms with `SC_ALIGNOF`, compile-time forms with layout checks) | i01 | `make -C compiler` |
| i14 | code-1 | CREATE `src/lower/intrin_int_checked.c` (`checked_*` for every kind, `Option(T)` results) | i01 | `make -C compiler` |
| i15 | code-1 | CREATE `src/lower/intrin_int_sat.c` | i01 | `make -C compiler` |
| i16 | code-1 | CREATE `src/lower/intrin_int_wrap.c` (`wrapping_*`, `abs` family, `unsigned_abs`) | i01 | `make -C compiler` |
| i17 | code-1 | CREATE `src/lower/intrin_int_bits.c` (`count_ones`, `leading_zeros`, `trailing_zeros`, rotates, `swap_bytes`, `to_le`, `to_be`, `from_le`, `from_be`) | i01 | `make -C compiler` |
| i18 | code-1 | CREATE `src/lower/intrin_int_misc.c` (`pow`, `checked_pow`, `isqrt`, `gcd`, `abs_diff`, trap messages with operands, Q160) | i01 | `make -C compiler` |
| i19 | code-1 | CREATE `src/lower/intrin_conv.c` (`checked_from`, `min_value`, `max_value`, plain enum `from_int` as a `switch` over the discriminants (Q200)) | i01 | `make -C compiler` |
| i20 | code-1 | CREATE `src/lower/glue.c` (needs-drop, per-type glue naming and worklist, reverse declaration order of fields, reverse index order of arrays, active variant of enums, `Drop` call first, `own(T)` free) | i01 | `make -C compiler` |
| i21 | code-1 | CREATE `src/lower/glue_emit.c` (glue bodies, `emit_drop`) | i01 | `make -C compiler` |
| i22 | code-1 | CREATE `src/lower/emit_stmt_drop.c` (SIR drop with drop flags, no drop after a trap) | i01 | `make -C compiler` |
| i23 | code-1 | CREATE `src/lower/closure_ty.c` (two-pointer, three-pointer and GC forms of §9.5, environment structs) | i01 | `make -C compiler` |
| i24 | code-1 | CREATE `src/lower/closure_emit.c` (creation, call, entry thunk, drop of captures in reverse order) | i01 | `make -C compiler` |
| i25 | code-1 | CREATE `src/lower/vtable.c` (fat-pointer types, vtable structs and constant tables per (requirement, type), `drop` entry) | i01 | `make -C compiler` |
| i26 | code-1 | CREATE `src/lower/dyn_emit.c` (coercion to `dyn_*`, call through the table, `dyn_own` consumption, call thunks) | i01 | `make -C compiler` |
| i27 | code-1 | CREATE `src/lower/requires.c` (call-site run-time check, `SC_TRAP_REQUIRES` with operands where cheap, discharge hook) | i03 | `make -C compiler` |
| i28 | code-1 | CREATE `src/lower/emit_foreign.c` (foreign prototypes for source 3, `pub extern "C"` definitions and hidden exports with external linkage, variadic prototypes) and `src/lower/emit_main.c` (`main` forms, `sc_program_init` call, `argv` copy, `lower_set_main_emitter`) | i01 | `make -C compiler` |
| i29 | code-1 | CREATE `src/lower/intrin_asm.c` (`asm("...")` to `__asm__ volatile`, build-report entry, E405 when the compiler family has no form; needs the `IN_ASM` row requested from M5) | i01 | `make -C compiler` |
| i30 | code-1 | CREATE `std/setjmp.sc` (compiler-provided unit: `JmpBuf`, intrinsic `setjmp`, `longjmp`, all `unsafe`) and `src/lower/intrin_setjmp.c` (`jmp_buf` wrapper, `<setjmp.h>` only in using units, calls) | i01 | `make -C compiler` |
| i31 | code-1 | CREATE `src/lower/intrin_vec.c` (emitters for M5's `IN_VEC_METHOD` (`splat`, `select`, `fma`, `abs`, `min`, `max`, `shuffle` with constant indices, checked `load`/`store` with the bounds trap, `to_array`, `reduce_add` balanced tree, `reduce_add_ordered` left fold) and `IN_VEC_LOAD_UNCHECKED`/`IN_VEC_STORE_UNCHECKED`, both `simd` modes) | i01 | `make -C compiler` |
| i40 | code-2 | CREATE `src/lower/intrin_tab.c` (the group table), EDIT `src/lower/emit_c.c` (register the drop statement, closure and dyn emitters, and i31's `vec` intrinsic emitters with `intrin_register_emit`) | i10..i31 | `make -C compiler` |
| i41 | code-2 | EDIT `src/lower/emit_unit.c` (call glue, vtable, foreign and main emission, requires hook) | i10..i31 | `make -C compiler` |
| i50 | test | CREATE `tests/emit/ok_int_methods.sc` (checked, saturating, wrapping, bit methods; exhaustive for `u8` and `i8`) | i40, i41 | `make -C compiler test` |
| i51 | test | CREATE `tests/emit/ok_box_free.sc`, `trap_alloc_unused.sc` (ASan: no leak, no double free; `try_box`) | i40, i41 | `make -C compiler test` |
| i52 | test | CREATE `tests/emit/ok_drop_order.sc`, `ok_defer.sc` (fields in reverse declaration order, arrays reverse, `Drop` first, early return and `break`, defers LIFO) | i40, i41 | `make -C compiler test` |
| i53 | test | CREATE `tests/emit/ok_closure.sc` (stack and owned closures, capture drops) | i40, i41 | `make -C compiler test` |
| i54 | test | CREATE `tests/emit/ok_dyn.sc` (`dyn_ref`, `dyn_mut`, `dyn_own`) | i40, i41 | `make -C compiler test` |
| i55 | test | CREATE `tests/emit/ok_option_result.sc` (`Option`, `Result`, `?`, `or else`, `or`) | i40, i41 | `make -C compiler test` |
| i56 | test | CREATE `tests/emit/trap_drop.sc`, `trap_explicit.sc`, `trap_unreachable.sc`, `trap_requires.sc` (messages with escape and truncation, no drop after a trap; `// q: Q160`) | i40, i41 | `make -C compiler test` |
| i57 | test | CREATE `tests/emit/ok_generic_nested.sc` (generic types with `where`, nested instantiation, drop glue per instance, shared helper types; `// q: Q71`) | i40, i41 | `make -C compiler test` |
| i58 | test | CREATE `tests/emit/ok_setjmp.sc` (`setjmp`/`longjmp` round trip with modified locals, `<setjmp.h>` absent from units that do not use it; `// q: Q172`) | i40, i41 | `make -C compiler test` |
| i59 | test | CREATE `tests/emit/ok_packed_align.sc`, `ok_asm.sc` (layout checks of packed and aligned structs agree with the compiler; report lists each use; `// q: Q63`) | i40, i41 | `make -C compiler test` |
| i60 | test | CREATE `tests/emit/ok_vec_methods.sc`, `trap_vec_load.sc` (every method in both `simd` modes with identical output, `reduce_add` order on values where reassociation would change the sum, the bounds message; `// q: Q202`) | i40, i41 | `make -C compiler test` |
| i70 | review | review intrinsics against `language.md` §13.1, Q179, `num.md` §6; glue against `borrow-checker.md` §10.3 | all | reviewer notes |

### Stage M6d2: unit pipeline, `.sci` write, summaries

Pool 3. Widths: scaffold 1, code-1 1, code-2 1, test 8, review 1. Beside M6c2.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| g01 | scaffold | CREATE `tests/build/stale/` skeleton (units, a driver `run.sh` listing the cases; staleness itself is M2's, these cases check the whole build) | M6c1 | `make -C compiler` |
| g12 | code-1 | CREATE `src/driver/sumry_emit.c` (turns the emitter's notes into `@fnsum` records; generic summaries per instance) | M6c1 | `make -C compiler` |
| g14 | code-2 | EDIT `src/driver/unit_pipe.c` and `src/driver/cmd_compile.c` (write `FILE.sci` through M2's writer with M6's sections, after the `UP_AFTER_LOWER` hooks; `--force`) | g12 | `make -C compiler` |
| g40 | test | CREATE `tests/build/stale/` cases: source change, dependency change, configuration change (`--release`), embed change (content and removal), include re-resolution | g14 | `make -C compiler test` |
| g41 | test | CREATE `tests/build/err_e404/`, `err_e406_cfg/` (`--no-rebuild`, prebuilt object without source with different configuration) | g14 | `make -C compiler test` |
| g42 | test | CREATE `tests/unit/test_drv_sci_full.c` (a compiled unit's `.sci` holds M2's, M4's and M6's sections and reads back) | g12, g14 | `make -C compiler test-unit ONLY=test_drv_sci_full` |
| g43 | test | CREATE `tests/build/summary/` (pure program has no init calls; a program calling a foreign `sc_os_pid` links the OS and thread bindings and `sc_program_init` calls `sc_thread_init` then `sc_os_init`; `// q: Q148 Q158`) | g12, g14 | `make -C compiler test` |
| g44 | test | CREATE `tests/build/dup_cname/` (two units define the same external name: E406 names both) | g14 | `make -C compiler test` |
| g45 | test | CREATE `tests/build/two_units/` (pub function and struct across units, `pub extern "C"` export called from C) | g14 | `make -C compiler test` |
| g47 | test | CREATE `tests/build/gen2/` (units `a.sc`, `b.sc`, `main.sc` instantiate one generic function: `nm` shows no duplicate external symbol, link succeeds; `// q: Q71`) | g14 | `make -C compiler test` |
| g46 | test | CREATE `tests/build/laws_hash/` (units compiled against different `prelude/laws.sc` fail the program check) | g14 | `make -C compiler test` |
| g50 | review | review `.sci` contents against `language.md` §2.1 and `modules-and-tooling.md` §5 field by field | all | reviewer notes |

### Stage M6e: conformance

Pool 4. Widths: scaffold 1, test 14, review 2. Starts after M6c2, M6d2 and M6r2.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| e01 | scaffold | CREATE `tests/cat/` and `tests/matrix/` skeleton (`run.sh` stubs, case lists); CREATE `mk/conf6.mk` (target `test-cat` appended to `TEST_TARGETS`; target `test-matrix` NOT in `make test`: it is the slow sanitizer matrix, run by hand or nightly) | M6c2, M6d2 | `make -C compiler` |
| e10 | test | CREATE `tests/cat/run.sh` (port of `experiments/prototype/tests/m3/run.sh` cat part: eight cases against `/bin/cat`, built from `spec/examples/cat.sc`) | e01 | `sh tests/cat/run.sh` |
| e11 | test | CREATE `tests/cat/run_san.sh` (the same cases under `-fsanitize=address,undefined -fno-sanitize-recover=all`, `--strict-c`) | e01 | `sh tests/cat/run_san.sh` |
| e12 | test | CREATE `tests/matrix/run.sh` (every `ok_*` and `trap_*` of `tests/emit` and `tests/build` under GCC and Clang when installed, `-O0` and `-O2`, `--strict-c`, sanitizers, `--restrict=on` and `off`, `simd = portable` and `vector_size`; missing compilers are reported as skipped, not failed; run by `make -C compiler test-matrix`) | e01 | `sh tests/matrix/run.sh` |
| e13 | test | CREATE `tests/build/err_e409/` (each of the six options through `--cc-flag`, `SAFEC_CFLAGS` and a target file's `cflags`; the message names the source) | e01 | `make -C compiler test` |
| e14 | test | CREATE `tests/build/err_e405_e408/` (a target file with a wrong `ptr_bits`: E405; a wrong `size_c_long`: E408 naming type, target and both values; `// q: Q146`) | e01 | `make -C compiler test` |
| e15 | test | CREATE `tests/build/err_e406/` (missing `sc_platform_trap` with `--freestanding` links to E406 naming it; ABI object mismatch with a stub archive; duplicate symbol) | e01 | `make -C compiler test` |
| e16 | test | CREATE `tests/emit/trap_msgs/` (exact §14.4 lines for every kind of Requirement 11 through the trap test mode; `// q: Q160 Q172`) | e01 | `make -C compiler test` |
| e17 | test | CREATE `tests/emit/names/` (mangled names of every entity kind through `nm` and `--demangle`; keyword and header-defined escapes; `// q: Q70`) | e01 | `make -C compiler test` |
| e18 | test | CREATE `tests/build/q158_config/` (configuration hash differences, report content, `--target=arm32-none` emits C only with `--emit-c`, preset parse; `// q: Q158 Q172`) | e01 | `make -C compiler test` |
| e19 | test | CREATE `tests/emit/ok_fp_flags.sc` (a `NaN != NaN` and `0.1 + 0.2` program run at `-O2` with contraction off; checks the cc command line carries `-ffp-contract=off`; `// q: Q72 Q172`) | e01 | `make -C compiler test` |
| e20 | test | CREATE `tests/diff/run.sh` (differential run against the prototype on every file both accept; prints the count compared and skipped) | e01 | `sh tests/diff/run.sh` |
| e21 | test | EDIT `docs/lowering.md`, CREATE `docs/emit-build-status.md` (what M6 covers per Q row) and CREATE `tests/qrows.d/m6.txt` (the single designated task: `Qn due M6` for Q50 Q63 Q68 Q70 Q71 Q72 Q146 Q148 Q155 Q158 Q160 Q161 Q172 Q201 Q202 Q203 Q204, `Qn n/a` with reasons for waived parts) | e01 | `make -C compiler qcheck STRICT=1 DUE=M6` |
| e22 | test | EDIT `docs/spec-issues.md` (append the Open questions of this plan in its entry format) | none | `test -s docs/spec-issues.md` |
| e23 | test | CREATE `tests/emit/norestrict.sh` (runs every `ok_*` and `trap_*` of `tests/emit` and `tests/build` with `--restrict=off` and compares output and status with the default build) and EDIT `mk/conf6.mk` (target `test-norestrict` appended to `TEST_TARGETS`; Q201) | e01 | `make -C compiler test-norestrict` |
| e50 | review | review `cat` and the matrix output; run the whole suite from a clean tree | all | reviewer notes |
| e51 | review | review Requirements 1 to 46 one by one against test names; list any unverified line | all | reviewer notes |

## Open questions

Each goes to `compiler/docs/spec-issues.md` (task e22) with the reading implemented. Items marked **decided** record the user's decision; their spec text is changed by the spec edits of this review round and is listed in `docs/plans/review/spec-changes.md`.

1. **Who composes the trap line. Decided (R4-6).** libsafec's `sc_trap*` routines compose the line and call the hooks; the bounds message is the Q160 form; the spec edit adds `safec_base.h`, `safec_trap.h` and the `sc_trap*` names to `bindings.md` §1.1 and fixes the §14.4 example (`index out of bounds` versus Q160).
2. **Headers in the output and non-finite constants. Decided (R4-7).** No `<math.h>` for `INFINITY`/`NAN`: GCC and Clang builtins, else bit-pattern objects (Requirement 9). `target.md` §5 uses `CHAR_BIT`; `<limits.h>` is a freestanding header, but the check is implemented with byte sizes and needs no header.
3. **Target-file keys and CLI spellings. Decided (R4-8).** The spec fixes `c_setjmp c_stdio c_stdlib c_time c_mem math entropy poll_interval_ms`; the other key spellings (layout keys `size_*`, `align_*`, `c_char_signed`, `max_align`, `cflags`, `link`) and the options `--cc-flag`, `--ld-flag`, `--link`, `--out-dir`, `--keep-c`, `--emit-c`, `--report`, `--strict-c` and `SAFEC_CFLAGS` are this plan's and are recorded in the spec.
4. **Mangling gaps.** (a) The length prefix counts the encoded text (`my_2dlib` is 8). (b) `-` and a genuine `_2d` in a file name decode alike, so unit components are not fully reversible; the spec wording "reversible" needs a qualification or a rule rejecting `_2d` in unit file names. (c) Helper names now follow the §6.8 grammar (`sc_H3divGP3i32E`, D4); nested functions, local items and closures still have no spec rule. (d) `--demangle` joins unit components with `.`.
5. **What "uses a capability" means.** `bindings.md` §1.4 defines summaries but not the leaf rule. M6 ships a prefix table (`sc_os_`, `sc_fs_`, … per family) as a stub; M8g installs the real `capmap` with exact libc names (`exit`, `fwrite`, `setjmp`, `clock`) through `summary_set_leaf_fn`.
6. **Text of trap kinds.** The spec gives the line for bounds, explicit and unreachable only; the other kind texts (`division by zero`, `division overflow (MIN / -1)`, `remainder by zero`, `remainder overflow (MIN % -1)`, `shift count out of range`, `float to integer conversion out of range or NaN`, `integer conversion out of range`, `requires failed`, `key not found`, `trap in drop`, `allocation failed`, `integer overflow`) are chosen here.
7. **Payload drop order inside one enum variant** is not stated. Implemented: reverse declaration order.
8. **External identifier length.** C99 guarantees 31 significant characters for external names; mangled names are longer. Implemented: no truncation, relying on GCC and Clang (Linux only); a long-name test records the limit.
9. **Diagnostics without a position.** Build and link errors use `Pos{0,0}` with the unit or file in the message (M0's `diag.h` accepts it).
10. **Thread header and `single`. Decided (D2).** M6 writes the initial `safec_thread.h` and a minimal `single`; M9.0 completes the header (ABI-1), M9d replaces `single`, M8 builds `posix` and `c11`; every conf header is `safec_thread_conf.h`.
11. **Summary and driver ownership. Decided (R4-2).** M6 owns `Summary`, the `@fnsum` record and every build mechanism; M8 adds capability bits, E214, `@defs`, coherence and pairing by EDIT of M6's files or through `unit_pipe_hook`.
12. **`stdc` file system.** `HAS_FS_STDC` is a `std/fs` subset over C99 `FILE *` (`fs.md` §9) that the library lowers itself; the `stdc` binding defines no `sc_fs_*`. Confirm with the library plan.
13. **Where outputs go.** Next to the source for `compile`; `--out-dir` (default `sc-out/`) for `build`; `-o` names the executable.
14. **Test items and `test_mode`.** Compiled only in test mode (M10, through `lower_set_main_emitter` and the `cmd_test.c` body); M6 records the flag in the configuration hash.
15. **M2 compile-time `sizeof`. Resolved.** `LayoutTypeOps` is M3's (`sema/layout_ops.h`); M6a's `layout_type` and M2's `hir_layout.c` use it, so M2e needs M3a and M6a.
16. **`requires` at call sites versus in the callee.** `rules.md` B.4 fixes the evaluation point but not who emits the check. Implemented at the call site; a callee-side check would also cover calls through function pointers.
17. **Strict C and C flags. Decided (R4-8).** `SAFEC_CFLAGS`, `--cc-flag` and `--strict-c` are M6's.
18. **Target extensions without a code.** A `pragma(packed)`, `pragma(align(N))` or `asm` on a compiler family without the extension, and a compiler with `FLT_EVAL_METHOD != 0` (Q72), have no code in §15.2; provisional E405 and E409, recorded as spec changes.
19. **`asm` in SIR.** M5's intrinsic table has no `asm` row; M6 requests `IN_ASM` (one row in `sir/intrin.def`, through the orchestrator) so `asm` reaches the emitter as an intrinsic call.
20. **Per-unit ABI object reference.** `bindings.md` §1.2 says every unit that uses a binding references `sc_os_abi_1`; M6 references it only from `sc_program_init`. Same effect for a closed program; a unit embedded in a C host without `sc_program_init` is unchecked (deliberate deviation).
21. **GC names.** `bindings.md` §4 leaves the `sc_gc_*` names open; this plan fixes the eight names of Interfaces and the spec edit records them.
22. **`mask(N)` representation** (Q202 says opaque). Implemented: one byte per lane (0 or 0xFF) in `portable` mode; in `vector_size` mode comparisons keep the compiler's integer vector and convert to bytes only when a mask is stored or passed. Revisit if `svec` arrives.
23. **Relaxed flag sets** (Q203) are this plan's choice (Requirement 45); the spec names the forbidden flags only. The sets are documented in `docs/build.md` and hashed per unit.
24. **Hint attributes.** `cold` and `hot` on a family without them are dropped with a report note rather than E410, reading Q204's "unless it is a hint".
