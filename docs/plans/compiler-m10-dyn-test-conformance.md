# PRD: SafeC compiler M10, dynamic files, `safec test`, Q-row conformance

Status: draft (reviews R1 and R5 applied, decisions R5-1 to R5-12)
Workspace: existing (`compiler/`, C11; M0 done, M1-M9 planned)
Parent: `docs/plans/safec-compiler.md` (milestone M10; Requirements 27, 28, 30 as split by decision R5-3; Requirement 4 for the Q-row index)
Depends on: the M0-M9 plans (`docs/plans/compiler-m0-scaffold.md` ... `compiler-m9-concurrency.md`). Every name taken from them is listed under "Assumed from MK" with the owning plan.
Related: `spec/dyn.md`, `spec/lib/dyn.md`, `spec/lib/json.md`, `spec/lib/test.md`, `spec/language.md` Annex A (203 rows), `spec/modules-and-tooling.md` §5, `spec/bindings.md` §1.7, §4, `spec/examples/*.sc`, `book/examples/**`

## Problem

M10 closes the compiler. Four things are still missing after M9:

1. **Dynamic files do not exist.** `pragma(dynamic)` (`spec/dyn.md` §3, Q101) needs two things the compiler has never had: the `Dyn` value type with its C runtime (16-byte tagged union, insertion-ordered maps, exact `Int`/`Float` comparison, `<safec_dyn.h>` host API, `spec/dyn.md` §2, §4, `spec/lib/dyn.md` §6) and the desugaring of `spec/dyn.md` §3 rules 1-4 (default type `Dyn`, implicit boxing, `list[...]`/`map{...}`, dynamic operators, truthiness, method and property dispatch, nested-write rewrite, gradual typing). `std/json` (`spec/lib/json.md`) is the first real consumer.
2. **`safec test` does not exist.** `test "name" { ... }` items parse (M1) and are checked structurally (M2, E211-E213), but nothing compiles, collects or runs them. The runner (`spec/lib/test.md` §6.4-§6.5, Q158) needs a generated driver, per-test child processes with a record pipe, timeouts, TAP output, an in-process fallback with "not run" reporting, and a minimal `std/test` (`fail`, `skip`).
3. **Annex A is not audited.** Annex A has 203 rows (Q1-Q13, Q18-Q158, Q160-Q186, Q187-Q205, Q-P1..Q-P3; Q187-Q198 record the plan-review decisions, Q199-Q205 the adopted proposals). M1-M9 declare and test the rows they own (`tests/qrows.d/<milestone>.txt`); the rows nobody declares are due at M10 (index rule 3), and nothing yet checks the whole table.
4. **The examples have never been run.** `spec/examples/` (6 files, with `tensor.sc` from Q205) and `book/examples/` (39 files in 13 directories) carry no machine-readable expected output; their chapters state almost none (`book/ch01-introduction.md:7` is the only explicit one). Many examples import library modules (`std/io`, `std/str`, `std/vec`, ...) that only the library plan provides.

## Goal

At the end of M10:

- `safec compile`/`build` accept dynamic files and produce C99 that runs under ASan/UBSan with `--gc-binding=boehm`; with `--gc-binding=none` the first use of `Dyn` or a dynamic file is E214 (Q158, Q171), raised by M8's `gcuse.c`.
- `safec test [UNIT...] [--filter=SUBSTR] [--list] [--no-isolate] [--test-timeout=MS] [--test-seed=N]` works as `spec/lib/test.md` §6.3-§6.5 specifies and reports pass, fail, crash and not-run.
- `make -C compiler qcheck STRICT=1 DUE=M10` exits 0: every Annex A row is tagged by a test (`// q: Qnnn`) or waived (`Qn n/a reason`) in a `tests/qrows.d/` file; the rows other milestones declare are audited, not re-tested.
- `make -C compiler examples` passes for every example whose imports exist without the library plan; every other example is listed in `tests/examples/DEFERRED` with the modules it needs, and the library plan's exit gate runs it (decision R5-3, parent Requirement 30 split). `make -C compiler echeck` shows every code of `language.md` §15.2 tested or deferred with an owner.

## Non-goals

- **No `safec run`, REPL or interpreter.** `spec/dyn.md` §3 mentions them; they are not in the parent plan. See Open question 12.
- **No NaN-boxed `Dyn`.** The 16-byte tagged layout is the only one (`dyn.md` §2.1 allows either).
- **No thread-aware GC for `Dyn`.** `Dyn` stays neither `Send` nor `Sync` (`lib/dyn.md` §3, L-dyn-8).
- **No parallel test execution, fixtures, mocking, output capture, `--deep`** (`lib/test.md` §1, L-test-7, L-test-8).
- **Library modules (decision R5-4).** M10 writes `std/dyn.sc` (every name of `lib/dyn.md` whose signature needs only the prelude), `std/json.sc` (the parse side, the error types and `json.lit`) and a minimal `std/test.sc` (`fail`, `skip`, the driver bridge). Not M10: `std/assert.sc`, the `expect*`/`require*` family, `check_at`/`check_eq_at`/`check_ne_at`, `Error(DynErr)`, `Error(JsonErr)`, the `String`-returning JSON writer functions (`stringify`, `stringify_pretty`, `try_stringify`, `write_into`); the library plan adds them over the C functions M10 ships. `std/sync.sc` and `std/atomic.sc` are M9's.
- **No spec, book or example edits.** The spec changes of decisions R5-6 (`json_rpc.sc:45`), R5-7 (`ScDyn` length) and R5-8 (`Dyn` contracts) are made by the orchestrator's spec pass before M10 runs; M9's task G0 owns the `actor_channel.sc` change. Support files live in `compiler/tests/examples/support/`.

## Requirements

Numbered, each checkable with yes/no.

### Dyn C runtime (stage M10a)

1. `sizeof(ScDyn) == 16`, and a zeroed `ScDyn` has tag `SC_DYN_NULL` (`dyn.md` §2.1, `lib/dyn.md` §3 table row Zeroable). Tag order is `Null, Bool, Int, Float, Str, List, Map, Fn, Host` with `Null == 0` (`lib/dyn.md` §3).
2. Construction, inspection and extraction behave as `lib/dyn.md` §6.1-§6.2: `as_*` and `to_f64` trap on a tag mismatch with a message naming the expected and the found tag (§5); `try_*` return failure instead; `as_f64` of an `Int` traps; `to_f64` widens both. `str_copy` copies bytes; a `str(static)` boxes without allocation; a static string longer than 2^32-1 bytes traps (decision R5-7). `scd_float_text` builds a `Float` from decimal text without locale dependence (used by `json.lit`, Requirement 15).
3. `DynMap` keeps insertion order: `keys`, iteration and JSON output follow first-set order, replacing a value keeps the position, `remove` keeps the order of the rest (`dyn.md` §2.2, Q175, `lib/dyn.md` §6.4). Keys are `Str` only: `set` with another tag traps (L-dyn-2). Expected O(1) lookup (10 000-key test).
4. `DynList`/`DynMap`/`DynFn`/`HostObj` handles are shared: mutation through one copy is visible through all (`lib/dyn.md` §5). `get` of an absent key and `insert_at(i, v)` with `i > len` trap in the runtime; neither has a `requires` clause (decision R5-8). `remove` on a list shifts, on a map keeps order, `at` returns "absent" instead of trapping.
5. `deep_eq` follows `lib/dyn.md` §6.5: different tags unequal except `Int`/`Float`, which compare by exact mathematical value (`Int(9007199254740993)` is not equal to `Float(9007199254740992.0)`; NaN, infinities and non-integral floats equal no `Int`); `Float`/`Float` is IEEE `==`; maps compare as sets of pairs regardless of order; `Fn`/`Host` by identity; nesting deeper than 1024 traps with `cyclic structure`. `lt`/`le` order two numbers (exact across `Int`/`Float`) or two strings byte-wise, other tags trap naming both tags (§6.8, L-dyn-7).
6. Arithmetic follows `lib/dyn.md` §6.8: `Int op Int` wraps like `i64`, `/` and `%` by zero trap, `Int op Float` promotes to `f64`, `Str + Str` concatenates into a new GC string, anything else traps naming both tags. `truthy` is false exactly for `Null` and `Bool(false)`.
7. Iteration follows `lib/dyn.md` §6.6: list iterators re-read the length each step, map iterators snapshot the keys at `iter`, string iterators yield bytes as `Int`, other tags trap naming the tag; mutation never traps.
8. `<safec_dyn.h>` provides exactly the host API of `dyn.md` §4 (`sc_vm_new`, `sc_vm_free`, `sc_dyn_int`, `sc_dyn_float`, `sc_dyn_str`, `sc_dyn_map`, `sc_dyn_list`, `sc_dyn_host`, `sc_vm_call`); `sc_vm_call` finds a function in the name tables registered by dynamic units and traps on an unknown name. A host finalizer is recorded and never run synchronously by the runtime (`dyn.md` §4).
9. All runtime C is C99 (`-std=c99 -Wall -Wextra -pedantic -Werror`), one function per object file (`bindings.md` §1.6), built with M6's `sc_rt_archive` into `$(B)/rt/libsc_dyn.a`, `libsc_json.a` and `libsc_testrun.a` (decision R4-11); the C unit tests in `tests/runtime/` are clean under ASan and UBSan. Allocation goes through `sc_gc_alloc` of M6's `safec_gc.h` (M8 implements it); the runtime tests link a calloc shim instead. Traps go through M6's `sc_trap_explicit` (decision R4-6), so the line format is libsafec's.
10. `sc_json_parse` implements `lib/json.md` §5-§6.1: RFC 8259 grammar, no BOM skipping (`UnexpectedChar` at offset 0), surrogate pairs combined and lone surrogates `BadSurrogate`, raw bytes UTF-8-validated (`BadUtf8`), depth limit (`max_depth == 0` means 1, `TooDeep`), integers outside `i64` become `Float` or `BadNumber` by `int_overflow`, a number that overflows to infinity is `BadNumber`, duplicate keys keep the last value at the first position, empty input is `UnexpectedEof`, trailing data is `TrailingData`. Errors carry 0-based `offset` and 1-based byte `line`/`col`. It never traps on malformed input.
11. `sc_json_write` implements `lib/json.md` §6.2: compact and pretty (`indent` spaces, `": "` after keys, `[]`/`{}` for empty, no trailing newline); `Int` in decimal; `Float` as the shortest decimal that parses back to the same `f64`, fixed notation for `1e-6 <= |x| < 1e21`, lowercase exponent form without `+` or leading zeros outside it, `.0` appended to integral values, `-0.0` prints `-0.0`, locale independent; non-finite `Float`, `Fn`, `Host` give `NotSerializable`; a list or map that contains itself on the current path gives `Cycle`; strings use the JSON escapes with `\u00XX` below 0x20 and `\ufffd` for invalid UTF-8; members in `DynMap` order. (The SafeC `stringify` wrappers over it are the library plan's.)

### `std/dyn`, `std/json`, `json.lit` (stage M10b)

12. `compiler/std/dyn.sc` (found through the toolchain std directory, so M3 marks `Dyn`, `DynList`, `DynMap` GC-carrying with `ADF_GC_CARRYING`) declares every `pub` name of `lib/dyn.md` §3-§6 whose signature needs only the prelude and `std/dyn` itself, with the signatures written there, and the satisfactions of §4 (`IntoDyn` for `bool`, `i64`, `f64`, `str(static)`, `gc(DynList)`, `gc(DynMap)`, `gc(DynFn)`, `gc(HostObj)`; `FromDyn` for `bool`, `i64`, `u64`, `f64`; `Index`/`IndexSet`/`IntoIter`/`Iterator`/`PartialEq` for `Dyn`) and no `IndexMut`, `Eq`, `Ord`, `Hash` for `Dyn`. It imports no other `std` unit; the names left out (at least `Error(DynErr)`) are listed in its header comment for the library plan. `DynErrKind` is `pragma(non_exhaustive)`: a `match` on it outside the unit without `default` is E322 (Q173). No function of `std/dyn` has a `requires` clause (decision R5-8).
13. Static-file misuse gives the stated codes: `Dyn.from(x)` for a type without `IntoDyn` is E505 (Q177); `d[k][j] = v` is E505 and `var inner = d[k]; inner[j] = v;` works and is visible through `d` (`dyn.md` §2.3 Nested writes, Q128); a `Dyn` in an arena is E013; `^d` on a `gc` object is E001 (`lib/dyn.md` §7); `Dyn`, `gc(...)` or a dynamic file with `--gc-binding=none` (the default, Q158) is E214 at the first use, never at the import (Q171). E214 is M8's (`gcuse.c`); M10 only tests it end to end.
14. `compiler/std/json.sc` declares from `lib/json.md` §3, §4, §6: `JsonErrKind`, `JsonErr`, `IntOverflow`, `ParseOpts`, `default_opts`, `parse`, `parse_str`, `parse_with` (over `sc_json_parse`) and `lit`. It imports only `std/dyn`. The writer side and `Error(JsonErr)` are the library plan's (decision R5-4).
15. `json.lit(text)` is an ordinary `fn @` with a body in `std/json.sc` (decision R5-5; `std/json` is not compiler-provided, so it declares no intrinsic). It takes a compile-time `str` (raw string or not), parses it in compile-time code over the compile-time strings of Q168, and expands to a block of `Dyn.map()`/`Dyn.list()`/`Dyn.from`/`Dyn.str_copy` calls in source order with hygienic temporaries (`lib/json.md` §6.3, `dyn.md` §5, Q141). An integer literal that fits `i64` is spliced as an integer constant; any other number is spliced as its text and boxed at run time by `Dyn.float_text` (`scd_float_text`), because compile-time code has no floats (Q46). It works in static files. Invalid JSON is E601 at the call, with the line and column inside the text in the message; fuel exhaustion is E600; a non-constant argument is an error at the call. The compile-time parser and the runtime parser agree on accept/reject for a shared corpus.

### Dynamic files (stage M10c)

16. A file is dynamic iff its first item is `pragma(dynamic);` (M1 sets `NF_DYNAMIC` on `NK_FILE` and parses with `ParseOpts.dynamic`; M2 copies it to `HirUnit.dynamic`); there is no flag (Q101). `pragma(dynamic)` not first is E205, given twice E207 (M2). A static file is untouched by other files being dynamic: `list` and `map` stay identifiers in it, bare `[..]` and `{..}` never form `Dyn` literals. In a dynamic file `list`/`map` as identifiers is E113 (M1 parser).
17. Rule 1 (`dyn.md` §3): an unannotated parameter, return type, `var` or `const` of a dynamic file has type `Dyn` (through M3's `DynHooks.omitted`, requested from M3); an annotated binding stays native and takes part in Steps 4-5 unchanged. A `pub fn` of a dynamic file with an omitted parameter or result type is E311 (provisional, decision R5-12).
18. Rule 2: literals in `Dyn` positions lower to `Dyn.from(...)` (`Int` for integers, `Float` for floats, `Str` for strings, `Bool`, `Null` for `null`); `list[e1, ...]` (`NK_DYN_LIST`) and `map{k: v, ...}` (`NK_DYN_MAP`) lower to `Dyn.list()`/`Dyn.map()` followed by one `push`/`set` per element in source order, keys boxed to `Dyn`, trailing commas and empty forms allowed. Evaluation order of the elements is source order.
19. Rule 3: with a `Dyn` operand, `+ - * / %`, `== < <=` lower to the `dyn_*` helpers, `!=` to the negation of `dyn_eq`, `>` and `>=` to `dyn_lt`/`dyn_le` with swapped operands **after** both operands are evaluated left to right into temporaries (Q81), `!d` to `!dyn_truthy(d)`, `if`/`while` conditions of type `Dyn` use `dyn_truthy`, compound assignment `d op= e` is `d = dyn_op(d, e)`. `d.m(args)` calls the inherent `Dyn.m` when it exists (`as_i64`, `is_null`, `len`, ...) and otherwise `dyn_invoke(d, "m", args)` (Open question 2, with a test where the runtime knows a method of the same name); `d.name` without a call is `dyn_get_prop(d, "name")`; `for x in d` uses the `IntoIter` satisfaction; `d[k][j] = v` and `d[k][j] += v` bind each intermediate handle to a fresh `var` first (through `DynHooks.index` in assignment context, requested from M3; `dyn.md` §3 rule 3, Q128). In a static file a `Dyn` condition is E300 (Q128).
20. Rule 4: crossing from a static `T` to `Dyn` inserts `Dyn.from(x)` (`Dyn.str_copy(x)` for a non-literal `str(a)`); a `T` without `IntoDyn` is E505; crossing from `Dyn` to `i64`, `f64`, `bool` or `str` inserts the checked `as_T` (Open question 3).
21. Run-time traps raised by the dynamic operator helpers in a dynamic file name both tags and the source position of the operator (`dyn.md` §3 rule 3, Q153 column unit).
22. Every dynamic unit emits the table of its `pub` functions that `sc_vm_call` searches (`dyn.md` §5): one entry per function whose parameter and result types are all `Dyn`, `bool`, `i64`, `f64` or `str` (with a trampoline that unboxes and boxes with checked conversions); a function with other types is left out and named in the build report. The unit's `.sci` carries an `@dyn` section (registered by M10 with M2's `iface_register_kind`) naming its `ScDynUnit` symbol; the link step reads it and `sc_program_init` registers every dynamic unit. The build report lists every dynamic unit (`dyn.md` §5).

### `safec test` (stage M10d)

23. `test "name" { ... }` items (`DK_TEST` in M2's HIR) are typed, checked, lowered and run only in test mode (`--test-mode`/`safec test`, `TargetCfg.test_mode` and `HirUnit.test_mode` of M2, part of the configuration hash, so a test build's interface differs from a normal build's; `modules-and-tooling.md` §5, Q158, `lib/test.md` §3 rule 4). A normal build skips their bodies after resolution (a type error inside one is not reported) and never records them in the `.sci`. (M3 and M5 skip `DK_TEST` bodies unless `test_mode`, requested from them; M6 roots them in test mode.)
24. E211 (duplicate name), E212 (name not a string literal) and E213 (not at item level) are M2's (decision R1-D3); M10 adds no second check.
25. Each test lowers to a `static void` C function and a `ScTestCase { name, file, line, run }` entry in source order; in test mode the entry point comes from the main emitter M10 installs with M6's `lower_set_main_emitter`: it calls `sc_program_init`, then `sc_test_run_all`; the unit's own `main` is compiled under another name and not called; tests of imported units are not run (`lib/test.md` §6.5).
26. Where `SC_HAS_PROCESS` (Q158), each test runs in its own child (re-exec of the test binary with `--sc-run-test=ID`, record pipe, no `setjmp`/`longjmp`); the parent reports **pass**, **fail** (recorded failures, or a trap with its message and location) or **crash** (killed by another signal, or by `--test-timeout=MS`). `--test-timeout=0` is a usage error. `--no-isolate` or no process support runs all tests in one process: `# running: NAME` is written and flushed before each test, recorded failures are reported in place, a trap ends the run, and the tests after it are reported `not ok N - name # NOT RUN` (`lib/test.md` §6.2, §6.4). The runner's `sc_platform_trap`/`sc_platform_abort` objects are passed to the linker as objects, before every archive (M6's link-plan rule), so they replace the hosted hooks; a unit that defines the platform hooks itself cannot be built in test mode and fails with E406 (duplicate definition).
27. Output is TAP exactly as `lib/test.md` §6.2: `TAP version 13`, `1..N`, one `ok`/`not ok` record per test with `#` lines for each recorded failure (file and line of the call site, Q153), `# SKIP reason`, and the last line `# passed P, failed F, crashed C, skipped S, not run R`.
28. Exit status is 0 when every selected test passed or was skipped, 1 when any failed, crashed or was not run, 2 for input errors (unknown option, a unit that does not compile, `--filter` selecting no test, `--test-timeout=0`) (`rules.md` D.2, `lib/test.md` §6.5). Ids are `unit-path::name`; `--filter` is a substring of the id.
29. `compiler/std/test.sc` provides the minimal bridge of decision R5-4: `fail(msg)` and `skip(reason)` as `fn @` front-ends that record `file()`, `line()` and `meta.column()` of the call (Q153, L-test-5) through `sc_test_fail_at`/`sc_test_skip`, and `seed()`. `fail` is non-fatal: the body continues and owners and `defer` run at its end. The `expect*`/`require*` family, `check_at` and `std/assert` are the library plan's.
30. (Removed: `std/assert.sc` is the library plan's, decision R5-4.)

### Q-row coverage (stages M10e, M10f, M10g)

31. The row universe (203 ids) is read from `spec/language.md` by M0's `qcheck`. `make qrows-sync` (M10) is a drift report: every id is in exactly one of the 47 group lists of `tests/qrows-m10/areas.txt`.
32. Rows declared `due Mk` or `n/a` by another milestone's `tests/qrows.d/<mk>.txt` (for example the M7 rows Q46, Q87-Q92, Q96, Q98, Q146, Q149, Q151, Q178, Q-P1..Q-P3 and M7's `Q124 n/a`) are **audited** by the group that lists them: the task checks with `tests/tools/qrows_of.sh` that each is tagged or waived and records a missing one in `compiler/docs/m10-gaps.d/<group>.md` with the owning milestone; it writes no test and no waiver for it. Every other row is due M10 (index rule 3).
33. Every row due M10 is tagged by at least one test or waived in the group's own `tests/qrows.d/m10-<group>.txt` (M0's line format `Qn n/a reason`). A waiver is allowed only for a row with no run-time, layout or diagnostic effect, cites the Annex A clause it relies on, and a group writes at most two; a second reader confirms each (F91, G91).
34. A test that finds a compiler bug is kept and marked with M0's `// xfail: bug:<group>-<n>` directive; Q-row tasks never edit `compiler/src/`. Fixing is bounded: after each of M10f, M10g and M10h the orchestrator adds at most three fix batches, each fix task names the owning milestone's file it changes (and is briefed from that milestone's plan); an `xfail` left after the third batch is escalated to the user with the list, not worked around.

### Examples and conformance (stage M10h)

35. Every file of `spec/examples/` (6) and `book/examples/` (39) has a manifest `tests/examples/<same relative path>.expect` giving either `run` (expected stdout, exit status, optional stdin, args, files, extra C, support units) or `error: Ennn line N`, or `compile` (a unit without `main`, `spec/examples/map.sc`), plus `needs:` naming every `std` module it imports that the toolchain does not ship.
36. Support files an example needs but the spec does not ship live in `tests/examples/support/`: the `http_client.sc` stub that `json_rpc.sc` includes (`spec/examples/json_rpc.sc` lines 6-11), the host C runtime that provides `print_i32` and the second foreign function of `print-types.sc` (`print.sc:12`, `print-types.sc:4-5`), fixtures `config.json`, `in.txt`.
37. Each manifest was derived by one worker and re-derived independently by a second worker who did not see the first (the [review] batch); differences are resolved before the gate counts the example.
38. `make -C compiler examples` compiles and runs, under ASan/UBSan, every example whose `needs:` list is empty and compares stdout and exit status; it lists every other example as `deferred` with its modules, and writes `tests/examples/DEFERRED`. M10's part of parent Requirement 30 holds when every non-deferred example passes with an empty `tests/examples/XFAIL`; the deferred list is the library plan's exit gate (decision R5-3).
39. `spec/examples/cat.sc` passes the eight `experiments/prototype/tests/m3` inputs against `/bin/cat` (parent Requirement 29, rechecked here) if its imports exist, else it is deferred like any other example; `map.sc` compiles as a unit; `json_rpc.sc` (as corrected by decision R5-6) runs against the stub with a canned reply when its imports exist.
41. `make -C compiler echeck` lists every code of `language.md` §15.2 with no `err_` test. Before the final gate each listed code is either tested or named in `tests/qrows-m10/ecodes-deferred.txt` with its owning milestone and a reason (Q116).

### Every stage

40. Each stage ends with `make -C compiler test` green, ASan/UBSan clean, and no new warning under `-Wall -Wextra -Wpedantic -Werror` (parent Requirement 1). Known failures carry `// xfail:` (examples: `tests/examples/XFAIL`), never deleted or weakened. M10 follows M0's build layout contract: compiler sources (`src/dyn/`, `src/testmode/`) go into `libcomp.a` by wildcard; compiler unit tests are `tests/unit/test_X.c`, run with `make -C compiler test-unit ONLY=test_X`; runtime tests are `tests/runtime/test_{dyn,json,testrun}_*.c`, run with `make -C compiler test-rt-dyn ONLY=test_X`; codes come from `base/codes.h`, notes from `diag_note`.

## Design / Approach

### D1. Layering

```
 runtime/dyn/, runtime/json/  C99, one function per file; scd_* internal API, sc_dyn_*/sc_vm_* host API (M10a)
 std/dyn.sc, std/json.sc      SafeC: Dyn struct + extern "C" scd_*/sc_json_* + satisfactions; json.lit fn @ (M10b)
 src/dyn/                     m10 plugin; DynHooks rules 1-4; ext kinds for list/map; @dyn; name table (M10b scaffold, M10c)
 runtime/testrun/             runner: record, TAP, isolation, in-process, trap hook objects                    (M10d)
 src/testmode/                collect DK_TEST, test-mode main emitter, cmd_test body                            (M10d)
 std/test.sc                  fail, skip, seed                                                                  (M10d)
```

The runtime has no dependency on the compiler and the compiler none on the runtime: they meet in the generated C and in the `extern "C"` declarations of `std/*.sc`. That is why M10a needs only M0 and M6r1.

Every compiler hook is installed by registration (decision R2-9). One `SemaPlugin`, `m10_plugin` (`src/dyn/m10_plugin.c`, created by M10's one driver task B04 with a `pipeline.c` row), calls `dyn_register(Sema*)` (M10c) and `testmode_register(Sema*)` (M10d); both start as stubs, so M10c and M10d never touch the driver files or each other's files. No file of M1-M9 is edited except the one link-step task C21 (D5).

### D2. `ScDyn` layout (decision R5-7)

`dyn.md` §2.1 says "16-byte tagged union" and a `Str` variant "inline slice header for `str(static)`". A tag plus a `ptr,len` header is 24 bytes. The decision keeps 16 bytes and the no-allocation promise (`lib/dyn.md` §6.1) with a 32-bit static length:

```c
typedef struct ScDyn {
    uint8_t  tag;      /* ScDynTag, Null == 0                          */
    uint8_t  flags;    /* SC_DYN_STATIC_STR: as.sp/slen, else as.gc -> ScDynStr */
    uint16_t pad;      /* zero                                          */
    uint32_t slen;     /* byte length of a static string                */
    union { int64_t i; double f; const uint8_t *sp; void *gc; } as;
} ScDyn;
```

A static string longer than 2^32-1 bytes traps at boxing ("string too long"); the spec pass records this in `spec/dyn.md`. `Bool` stores 0/1 in `as.i`. The all-zero value is `Null` (`Zeroable`). `std/dyn.sc` declares `pub struct Dyn` with the same field layout and a `sc_layout_chk` (Q158) ties it to `sizeof(ScDyn)`. Generated C passes it by value to the `extern "C"` declarations of `std/dyn.sc`, which M6 emits with the SafeC struct's C name; generated C never includes `<safec_dyn.h>`, so the two struct types never meet in one translation unit, and the layout check guarantees the ABI (both eightbytes are INTEGER class on x86-64 SysV and aarch64). Hosts use `<safec_dyn.h>` only.

### D3. Internal API versus host API

Internal runtime functions (called by generated C and by `std/dyn.sc`) have the prefix `scd_`; the host functions fixed by `dyn.md` §4 keep their `sc_dyn_*`/`sc_vm_*` names and are thin wrappers. Every operation that can trap takes an optional `const ScLoc *at`; plain `Dyn` API functions pass NULL, the desugared dynamic-file operators pass the operator's position, which is how Requirement 21 gets the span without changing the public signatures of `lib/dyn.md` §6.8 (Open question 4). `scd_trap` composes the message and calls M6's `sc_trap_explicit` with the position (decision R4-6), so no drop or `defer` runs and the line format is libsafec's.

### D4. Dynamic-file desugaring

`dyn.md` §3 says the desugaring runs between Step 3 and Step 4, but rules 2-4 depend on operand types. The plan uses M3's `DynHooks` (installed with `tc_set_dyn_hooks` by `dyn_register`, for every unit; each hook returns NULL at once when `HirUnit.dynamic` is false): `ops_bin`, `ops_un`, `call`, `method`, `index`, `strukt` (property access), `coerce` (boxing, unboxing, and truthiness with an expected `bool`), plus two hooks requested from M3: `omitted` (rule 1: the type of an omitted annotation in a dynamic unit is `Dyn`) and an assignment-context flag on `index` (nested writes). The typer keeps owning inference and expected-type propagation; M10 owns the meaning of the four rules, as pure functions over typed HIR, unit-testable with M3's `tyfix.h`.

`list[...]` and `map{...}` reach the typer as M2 `HX_OTHER` nodes. `dyn_register` lifts them with `tc_register_other(NK_DYN_LIST|NK_DYN_MAP, …)` into M10's extension kinds `HK_DYN_LIST = HK_EXT_BASE + 16` and `HK_DYN_MAP = HK_EXT_BASE + 17` (M10's range is `HK_EXT_BASE + 16..31`; M9 uses `+0..15`), types them with `tc_register_ext` (result `Dyn`), builds their SIR with M5's `bld_register_ext` (`scd_list()`/`scd_map()` then one `push`/`set` call per element, in source order) and dumps them with `hir_dump_register_ext`.

Decisions the plan fixes (each listed in Open questions): `d.m(args)` resolves an inherent `Dyn.m` first, else `dyn_invoke` (the examples call `.as_i64()`, `.as_str()` and `.is_null()` on `Dyn`, `json_rpc.sc` lines 36, 45, 49, 50, 53, `dynamic_script.sc:18`); comparison swaps never swap evaluation order (`a > b` becomes `{ t1 = a; t2 = b; dyn_lt(t2, t1) }`, Q81; `a >= b` is `dyn_le(b, a)`, which differs from `!dyn_lt(a, b)` for NaN); `&&`/`||`, shifts and bitwise operators on `Dyn` are E300 (Open question 5).

### D5. Per-unit name table and host calls

For every dynamic unit `dyn_emit_unit` (registered with M6's `unit_pipe_hook(UP_AFTER_LOWER, …)`) appends to the lowered C `static const ScDynEntry <unit>_dyn_tab[]` with `{ "name", argc, trampoline }` and an external `ScDynUnit <mangled-unit>_dyn` descriptor, and writes the descriptor's C name into the unit's `@dyn` section. The link step is M6's; task C21 is M10's one edit of it (after M8h, which also edits these files): `link_set.c` collects the `@dyn` names of the program's units and marks the program as using the `dyn`/`json` archives when the toolchain `std/dyn`/`std/json` unit is in the closure; `link_init.c` emits one `sc_dyn_register_unit(&X)` per name in `sc_program_init`; `link_run.c` puts `libsc_json.a` and `libsc_dyn.a` after the program objects and before the thread, GC, OS, math, trap, platform and mem archives (both use GC and trap names), and in test mode passes the runner's hook objects `$(B)/rt/obj/testrun/test_trap.o` and `test_abort.o` as objects before every archive. Trampolines unbox each argument with the checked `scd_as_*` and box the result. `sc_vm_call(vm, "f", args, argc)` looks the name up, checks arity (traps on mismatch) and calls. The runtime does not catch traps: a trap is `abort` (`language.md` §14.4); `book/ch12-unsafe-ffi-and-dynamic.md:95` contradicts that (Open question 9).

### D6. `json.lit` as a SafeC `fn @` (decision R5-5)

`std/json.sc` defines `pub fn @lit(text: str) -> expr { ... }` with a body: a recursive-descent JSON parser over the compile-time string (byte positions, the RFC grammar, depth counted against fuel) written with Q168's facilities (`meta.bytes`, `meta.concat`, `meta.to_text`), and an emitter that builds the expansion with `quote` and splices: a block that creates `Dyn.map()`/`Dyn.list()` temporaries (hygienic, Q113), one `set`/`push` per member in source order, `Dyn.from(true|false)`, `Dyn.null()`, `Dyn.from(<integer constant>)` for integers that fit `i64`, `Dyn.str_copy(<compile-time string>)` for strings (materialised as `str(static)`, Q168), and `Dyn.float_text(<compile-time string>)` for every other number, because compile-time code has no floats (Q46 unchanged). An error raises the compile-time error of `meta.md` (E601) at the call, naming the line and column inside the text. The runtime parser stays the C one; a shared corpus in `tests/json/corpus/` is run through both (B40): the C parser directly, `json.lit` through one generated test program per corpus file.

### D7. Test runner in C, `std/test` as a thin SafeC layer

`lib/test.md` §9 describes the runner as SafeC over `std/process`. M10 implements it in libsafec C (`runtime/testrun/`, POSIX `fork`/`execv`/`pipe`/`poll`/`waitpid`, guarded by `SC_HAS_PROCESS` from M6's `safec_os.h`) and `std/test.sc` declares the `extern "C"` bridge. Reasons: the library plan's `std/process` does not exist yet and exposes no `fork`/`exec`/`poll`, and the trap hook must be replaced at link time (Open question 11).

How a trap becomes a "fail with message" and not a "crash": the runner's `test_trap.o` and `test_abort.o` define `sc_platform_trap` and `sc_platform_abort` (`bindings.md` §6.1) and are linked as objects before the archives (D5), so the hosted defaults are never pulled. In a child the hook writes a `T` record (message) to the record pipe, then aborts; the parent sees SIGABRT plus a `T` record and reports Failed with the message. Any other signal, SIGABRT without a record, or a timeout kill is Crashed. In-process mode, the same hook prints the failing test's record, then `not ok N - name # NOT RUN` for each later test and the summary line, flushes, and aborts.

Record channel: a per-process fixed-capacity buffer (`lib/test.md` §6.4 item 1), serialised as text lines `F file line col msg`, `S reason`, `T msg` on the pipe when the test ends (or at trap time). A failure raised from a task thread appends under the runner's own `sc_mutex_t` from the thread binding (`single` suffices; M9's `SC_MUTEX_INIT`).

### D8. Test mode in the compiler

Test mode is M2's (`--test-mode`, `TargetCfg.test_mode`, `HirUnit.test_mode`, in `iface_config_hash`), set by `cmd_test`. `testmode_register` installs `testmode_main` with M6's `lower_set_main_emitter`; in test mode it emits `static void sc_test_N(void)` per `DK_TEST` (bodies lowered by M6, which roots them in test mode), `const ScTestCase sc_test_table[]` in source order, and `int main(int argc, char **argv)` that calls `sc_program_init` then `sc_test_run_all`; the unit's own `main` is emitted under the name `sc_unit_main` and never called. `cmd_test` (the body of M6's `cmd_test.c` stub) builds each unit in test mode with M6's build functions, runs the binary with the forwarded runner options and maps the exit status. In a normal build `DK_TEST` bodies are skipped after resolution (M3/M5 skip them unless `test_mode`).

### D9. Q-row coverage design

- **Tag, not index file.** Tests carry `// q: Qnnn ...`; M0's `qcheck`/`qindex` build the index; each group writes its waivers in its own `tests/qrows.d/m10-<group>.txt`.
- **One task = one area group** of at most seven rows, writing only files with its own row numbers in the name: `tests/<area>/ok_q020_<slug>.sc`, `err_q020_...`, `trap_q020_...`.
- **Owner first.** A row another milestone declares `due Mk` or `n/a` is audited only (Requirement 32). The others are due M10: tested, or waived (at most two per group, each citing the Annex A clause).
- **The row text is the oracle.** Each test quotes the row's decision in a comment and uses the example the spec section gives; a row with several clauses gets one test per clause.
- **Findings do not block.** The compiler is not edited by these tasks; a failing test carries `// xfail:`, and the fix budget of Requirement 34 applies. A spec question goes in the task's own `compiler/docs/spec-issues.d/<group>.md`, merged into `spec-issues.md` by the one designated task H73.
- **The group list is fixed here** and checked by script: it covers each of the 203 rows exactly once.

### D10. Examples design

`.expect` format (one file per example, plain `key: value` lines, multi-line values indented):

```
kind: run                 # run | compile | error
needs: std/io std/str     # std modules the toolchain does not ship; non-empty = deferred to the library plan
exit: 42
stdout: |
  hello, world
stdin: |                  # optional
args: a b                 # optional
files: in.txt=fixtures/in.txt   # copied into the cwd of the run
units: http_client.sc=support/http_client.sc   # extra units placed beside the example
c: support/rt.c           # extra C linked in
flags: --gc-binding=boehm
error: E010 line 45       # for kind: error
source: book/ch-04.md#4.1  # where the expectation comes from, or "derived from source"
```

Because the examples state almost nothing, the worker derives each expectation by reading the program, and a second worker, given only the source and the chapter text, derives it again; the orchestrator compares (Requirement 37). A deferred example still gets a full manifest, so the library plan's gate only removes `needs:` entries.

## Interfaces

### Headers and files M10 owns

**`compiler/runtime/include/safec_dyn.h`** (C99, includes `<stddef.h> <stdint.h>`):

```c
typedef enum { SC_DYN_NULL = 0, SC_DYN_BOOL, SC_DYN_INT, SC_DYN_FLOAT, SC_DYN_STR,
               SC_DYN_LIST, SC_DYN_MAP, SC_DYN_FN, SC_DYN_HOST } ScDynTag;
#define SC_DYN_STATIC_STR 1u
typedef struct ScDyn { uint8_t tag, flags; uint16_t pad; uint32_t slen;
    union { int64_t i; double f; const uint8_t *sp; void *gc; } as; } ScDyn;
typedef struct ScLoc { const char *file; uint32_t line, col; } ScLoc;
typedef struct ScVm ScVm;
typedef struct ScHostVtable { ScDyn (*invoke)(void *p, const char *name, ScDyn *args, size_t argc);
                              void (*finalize)(void *p); } ScHostVtable;
typedef ScDyn (*ScDynCFn)(void *env, const ScDyn *args, size_t argc);
typedef struct ScDynEntry { const char *name; size_t argc;
                            ScDyn (*tramp)(const ScDyn *args, size_t argc); } ScDynEntry;
typedef struct ScDynUnit { const char *unit; const ScDynEntry *entries; size_t n; } ScDynUnit;
typedef struct ScDynIter { ScDyn src, keys; size_t idx; } ScDynIter;

/* host API, dyn.md section 4 */
ScVm *sc_vm_new(void);                       void sc_vm_free(ScVm *);
ScDyn sc_dyn_int(int64_t);                   ScDyn sc_dyn_float(double);
ScDyn sc_dyn_str(ScVm *, const char *, size_t);
ScDyn sc_dyn_map(ScVm *);                    ScDyn sc_dyn_list(ScVm *);
ScDyn sc_dyn_host(ScVm *, void *, const ScHostVtable *);
ScDyn sc_vm_call(ScVm *, const char *fn_name, ScDyn *args, size_t argc);
void  sc_dyn_register_unit(const ScDynUnit *);

/* internal API (generated C, std/dyn.sc); every trapping function takes `at` (may be NULL) */
ScDyn scd_null(void);  ScDyn scd_bool(int);  ScDyn scd_int(int64_t);  ScDyn scd_float(double);
ScDyn scd_str_static(const uint8_t *p, size_t n);   ScDyn scd_str_copy(const uint8_t *p, size_t n);
ScDyn scd_list(void);  ScDyn scd_map(void);
ScDyn scd_from_fn(ScDynCFn f, const char *name);    ScDyn scd_from_closure(ScDynCFn f, void *env);
ScDyn scd_host(void *p, const ScHostVtable *vt);
int   scd_tag(ScDyn);  int scd_is_null(ScDyn);
int   scd_as_bool(ScDyn, const ScLoc *);    int64_t scd_as_i64(ScDyn, const ScLoc *);
double scd_as_f64(ScDyn, const ScLoc *);    double  scd_to_f64(ScDyn, const ScLoc *);
const uint8_t *scd_as_str(const ScDyn *, size_t *len, const ScLoc *);
int   scd_try_as_bool(ScDyn, int *);  int scd_try_as_i64(ScDyn, int64_t *);
int   scd_try_as_f64(ScDyn, double *); int scd_try_to_f64(ScDyn, double *);
int   scd_try_as_str(const ScDyn *, const uint8_t **p, size_t *n);
size_t scd_len(ScDyn, const ScLoc *);        void scd_push(ScDyn, ScDyn, const ScLoc *);
int   scd_pop(ScDyn, ScDyn *out, const ScLoc *);
void  scd_insert_at(ScDyn, size_t, ScDyn, const ScLoc *);
int   scd_remove(ScDyn, ScDyn key, ScDyn *out, const ScLoc *);
ScDyn scd_keys(ScDyn, const ScLoc *);        int scd_at(ScDyn, ScDyn key, ScDyn *out);
int   scd_has(ScDyn, ScDyn key);             ScDyn scd_get(ScDyn, ScDyn key, const ScLoc *);
void  scd_set(ScDyn, ScDyn key, ScDyn v, const ScLoc *);
ScDyn scd_deep_copy(ScDyn, const ScLoc *);   int scd_deep_eq(ScDyn, ScDyn, const ScLoc *);
ScDynIter scd_iter(ScDyn, const ScLoc *);    int scd_iter_next(ScDynIter *, ScDyn *out);
ScDyn scd_add(ScDyn, ScDyn, const ScLoc *);  /* sub mul div rem same shape; */ ScDyn scd_neg(ScDyn, const ScLoc *);
int   scd_eq(ScDyn, ScDyn, const ScLoc *);   int scd_lt(ScDyn, ScDyn, const ScLoc *);
int   scd_le(ScDyn, ScDyn, const ScLoc *);   int scd_truthy(ScDyn);
ScDyn scd_call(ScDyn, const ScDyn *args, size_t argc, const ScLoc *);
ScDyn scd_invoke(ScDyn, const char *name, size_t nlen, const ScDyn *args, size_t argc, const ScLoc *);
ScDyn scd_get_prop(ScDyn, const char *name, size_t nlen, const ScLoc *);
const char *scd_tagname(int tag);
ScDyn scd_float_text(const uint8_t *p, size_t n);   /* json.lit numbers; locale independent */
```

**`compiler/runtime/dyn/dynint.h`** (private): `ScDynStr { size_t len; uint8_t bytes[]; }`, `ScDynList { size_t len, cap; ScDyn *items; }`, `ScDynEntry2 { ScDyn key, val; uint8_t live; }`, `ScDynMap { size_t len, used, cap; ScDynEntry2 *ents; uint32_t *index; size_t icap; }`, `ScDynFnObj { ScDynCFn fn; void *env; const char *name; }`, `ScDynHostObj { void *p; const ScHostVtable *vt; }`; `void *scd_alloc(size_t)` (GC collected allocation, zeroed, aborts on failure); `void scd_trap(const ScLoc *at, const char *fmt, ...)` (noreturn); the map-core and list-core functions (`scdl_*`, `scdm_*`) the other files call. `scd_alloc` calls `sc_gc_alloc` (M6's `safec_gc.h`); `scd_trap` calls M6's `sc_trap_explicit`.

**`compiler/runtime/include/safec_json.h`**:

```c
enum { SC_JSON_UNEXPECTED_EOF = 0, SC_JSON_UNEXPECTED_CHAR, SC_JSON_BAD_NUMBER, SC_JSON_BAD_ESCAPE,
       SC_JSON_BAD_SURROGATE, SC_JSON_BAD_UTF8, SC_JSON_TOO_DEEP, SC_JSON_TRAILING_DATA,
       SC_JSON_NOT_SERIALIZABLE, SC_JSON_CYCLE };                 /* JsonErrKind order, lib/json.md section 3 */
typedef struct ScJsonErr { uint32_t kind; size_t offset; uint32_t line, col; } ScJsonErr;
typedef struct ScJsonOpts { uint32_t max_depth; uint32_t int_overflow; } ScJsonOpts; /* 0 Float, 1 Error */
typedef int (*ScJsonWrite)(void *ctx, const uint8_t *p, size_t n);  /* nonzero: stop, error is propagated */
int  sc_json_parse(const uint8_t *text, size_t n, const ScJsonOpts *o, ScDyn *out, ScJsonErr *err); /* 0 ok */
int  sc_json_write(ScDyn d, int pretty, uint32_t indent, ScJsonWrite w, void *ctx, ScJsonErr *err);
size_t sc_json_fmt_f64(double x, char out[40]);                    /* JSON spelling of a finite f64 */
const char *sc_json_errmsg(uint32_t kind);                         /* "unexpected end of input", ... */
```

**`compiler/runtime/include/safec_test.h`**:

```c
typedef struct ScTestCase { const char *name, *file; uint32_t line; void (*run)(void); } ScTestCase;
typedef struct ScTestOpts { const char *filter; int list_only, isolate; uint64_t timeout_ms /* 0 = none */;
                            uint64_t seed; const char *unit_id; } ScTestOpts;
int  sc_test_run_all(const ScTestCase *cases, size_t n, ScTestOpts defaults, int argc, char **argv);
void sc_test_fail_at(const char *file, uint32_t line, uint32_t col, const char *msg, size_t len);
void sc_test_skip(const char *reason, size_t len);
int  sc_test_active(void);          uint64_t sc_test_seed(void);
```

`sc_test_run_all` parses `--filter=`, `--list`, `--no-isolate`, `--test-timeout=`, `--test-seed=` and the hidden `--sc-run-test=ID --sc-test-fd=N` from `argv` over `defaults`, returns the exit status. A failure recorded when no test is active traps (`lib/test.md` §8).

**`compiler/src/dyn/dyn.h`** (names from M2 `hir.h`/`sema.h`, M3 `typer.h`/`types.h`, M5 `sirbuild.h`, M6 `lower.h`/`unit_pipe.h`):

```c
enum { HK_DYN_LIST = HK_EXT_BASE + 16, HK_DYN_MAP = HK_EXT_BASE + 17 };   /* M10 range: +16..31 */
void m10_plugin_install(Sema *s);              /* m10_plugin.c: calls dyn_register, testmode_register */
void dyn_register(Sema *s);                    /* tc_set_dyn_hooks, tc_register_other/ext, bld_register_ext,
                                                  hir_dump_register_ext, iface_register_kind("@dyn"),
                                                  unit_pipe_hook(UP_AFTER_LOWER, dyn_emit_unit) */
/* rule functions, one per M3 DynHooks member, each returning NULL for "no change" or for a static unit:
   dyn_omitted, dyn_coerce, dyn_ops_bin, dyn_ops_un, dyn_call, dyn_method, dyn_index, dyn_prop
   (signatures exactly those of M3's DynHooks in typer.h) */
const Type *dyn_type(Tc *tc);                  /* the Dyn type of the toolchain std/dyn (wk lookup) */
int  dyn_emit_unit(Session *s, const HirUnit *u, LowerOut *out);   /* name table, trampolines, @dyn */
```

**`compiler/src/dyn/names.h`**: `Sym` constants interned once per session for `Dyn`, `from`, `str_copy`, `float_text`, `list`, `map`, `push`, `set`, `null`, `as_bool/i64/f64/str`, `dyn_add dyn_sub dyn_mul dyn_div dyn_rem dyn_neg dyn_eq dyn_lt dyn_le dyn_truthy dyn_invoke dyn_get_prop` and their `_at` forms.

**`compiler/src/testmode/testmode.h`**:

```c
void   testmode_register(Sema *s);                                   /* lower_set_main_emitter(testmode_main) */
size_t testmode_collect(const HirUnit *u, const HirDef ***items);    /* DK_TEST defs in source order */
/* testmode_main has M6's MainEmitFn signature: test mode -> test functions, table, driver main,
   unit main as sc_unit_main; normal mode -> M6's default main */
```

**New SafeC units** in the toolchain std directory `compiler/std/` (ordinary units, not compiler-provided: no intrinsic declarations): `dyn.sc`, `json.sc`, `test.sc`.

**Driver (task B04, M10's one designated driver task):** `src/driver/options.h` (M10's marked `Options` section: `filter`, `list_only`, `no_isolate`, `test_timeout_ms`), `options.c` rows `--filter=`, `--list`, `--no-isolate`, `--test-timeout=` (`--test-seed` is M7's row, `--test-mode` M2's), `pipeline.c` Stage row `m10` naming `m10_plugin_install` (after M3's `typeck` plugin row and before M5's `borrowck`). The `test` command row in `cmds.c` is M6's; M10 fills `cmd_test.c` (D18). `main.c` is not edited.

**Makefile fragments:** `mk/rt_dyn.mk` (runtime fragment: `$(call sc_rt_archive,dyn,…)`, `json`, `testrun`; target `test-rt-dyn` building `tests/runtime/test_{dyn,json,testrun}_*.c` with sanitizers and the GC shim, honouring `ONLY=`, appended to `TEST_TARGETS`), `mk/m10.mk` (targets `qrows-sync`, `echeck`, `examples`). The Makefile is not edited.

**Test layout:** `tests/runtime/test_dyn_*.c`, `test_json_*.c`, `test_testrun_*.c`, `tests/runtime/dyn_shim.c` (calloc-based `sc_gc_alloc` for the tests); areas `tests/dyn/`, `tests/json/`, `tests/dyn_file/`, `tests/test_mode/` (each with a `mode` file); `tests/tools/*.sh`, `tests/qrows-m10/{areas.txt,ecodes.txt,ecodes-deferred.txt}`, `tests/examples/**/*.expect`, `tests/examples/{XFAIL,DEFERRED}`, `tests/examples/support/`.

### Assumed from MK

**M0.** `tests/run.sh` with the directive set of `docs/testing.md` (`expect warn run args stdin exit trap timeout flags mode dump skip xfail requires files bindings q`); areas with a `mode` file; waivers `tests/qrows.d/*.txt` (`Qn due Mk`, `Qn n/a reason`); `make qcheck`/`qindex` with `STRICT=1 DUE=Mk`; `-include mk/*.mk`; `test-unit ONLY=`; `tests/unit/harness.h`; `base/codes.h`; `diag_note`; `cmds.c`/`options.c`/`pipeline.c` tables. M10 adds no directive and edits neither `run.sh` nor `qcheck.sh`; task E13 is M10's one edit of `tests/lib/mode.sh` (mode `testmode`).

**M1.** `NK_FILE` with `NF_DYNAMIC`, `ParseOpts.dynamic` (`list`/`map` contextual in a dynamic file, E113 as identifiers), `NK_DYN_LIST`, `NK_DYN_MAP` (trailing commas, empty forms), `NK_TEST` (any expression as the name, statement level), raw strings (Q141).

**M2.** `HirUnit.dynamic`, `HirUnit.test_mode`, `DK_TEST`, `HX_OTHER` with the AST kind, `HirExpr.ext`; E205/E207, E211-E213; `SemaPlugin` and Stage rows naming install functions; `iface_register_kind`; `unit_in_std_dir` and `compiler/std/` as the toolchain std directory; `--test-mode`, `TargetCfg.test_mode` in `iface_config_hash`; compile-time strings (Q168: `meta.bytes`, `meta.concat`, `meta.to_text`), `quote`/splices, hygiene, fuel (E600), compile-time errors (E601); `wk_get`.

**M3.** `DynHooks` and `tc_set_dyn_hooks` (`ops_bin`, `ops_un`, `call`, `method`, `index`, `strukt`, `coerce`); requested by this plan: `DynHooks.omitted`, an assignment-context argument on `DynHooks.index`, `DK_TEST` bodies typed only in test mode; `tc_register_ext`, `tc_register_other` and `hir_dump_register_ext` (the latter two requested by M9 as well); `ADF_GC_CARRYING` on `Dyn`/`DynList`/`DynMap` of the toolchain `std/dyn` (requested: decided with `unit_in_std_dir`, since `std/dyn` is not compiler-provided); E300 for a `Dyn` condition in a static file; `tyfix.h`.

**M4.** Requirements, satisfactions, coherence and the orphan rule (`satisfy IntoDyn(bool)` in `std/dyn`), `where IntoDyn(T)` generic functions, `Index`, `IndexSet`, `IntoIter`, `Iterator`, `PartialEq`, `Option`/`Result`/`or`/`?`, prelude `trap`, `unreachable`; E505.

**M5.** `bld_register_ext(uint32_t hir_kind, BldExtFn)`; borrow check, drop elaboration, Q140 temporaries (E010), E013; `DK_TEST` bodies checked only in test mode (requested).

**M6.** `lower_set_main_emitter` (`MainEmitFn`), `unit_pipe_hook(UP_AFTER_LOWER, …)` with `LowerOut`, the `cmd_test.c` stub and `test` command row, the build functions `cmd_build` uses, `link_set.c`/`link_init.c`/`link_run.c` (task C21 edits them once), the link-plan rule "program objects before archives", `sc_layout_chk`, `safec_gc.h` names, `safec_trap.h` (`sc_trap_explicit`), `safec_os.h` (`SC_HAS_PROCESS`), `sc_rt_archive`, `tests/runtime/rt.h`, `tests/runtime/hdrcheck.sh`, E406 for duplicate definitions at link.

**M7.** `--test-seed=N` (M7's option row) feeding the `by test` generator (`rules.md` B.2); used by D50 only.

**M8.** `gcuse.c` (E214 for GC features, including `ADF_GC_CARRYING` types and `HirUnit.dynamic`), the Boehm GC binding implementing `safec_gc.h`, the posix OS binding with `SC_HAS_PROCESS`, the link-step edits of M8h (C21 runs after them).

**M9.** `sc_mutex_t`/`SC_MUTEX_INIT` of the thread binding (`single`) for the runner's record lock; `HK_EXT_BASE + 0..15` reserved.

**Library plan** (after M6; `docs/plans/safec-compiler.md` Non-goals): `std/io`, `std/rw`, `std/str`, `std/vec`, `std/fmt`, `std/error`, `std/cell`, `std/mem`, `std/utf8`, `std/hash`, `std/map`, `std/fs`, `std/arena`, `std/derive`, `std/meta` helpers (`text_of`, `Location`), `std/time`, `std/assert`, the rest of `std/test`, `Error(DynErr)`, `Error(JsonErr)`, the JSON writer wrappers. A test that needs one carries `// requires: std/x` and is reported as `skip`; an example that needs one is deferred (Requirement 38).

### What M10 leaves for later

The library plan consumes `std/dyn.sc`, `std/json.sc`, `std/test.sc` as written here and adds the names listed above; its exit gate runs `tests/examples/DEFERRED`.

## Execution plan

### Stages

Eight stages. Each is one `/execute` run (10-40 tasks), ends with `make -C compiler test` green and is mergeable alone.

| Stage | Content | Tasks | Needs (exact stages) | Pool |
|---|---|---|---|---|
| M10a | Dyn and JSON C runtime, runtime tests | 31 | M0a, M0b, M6r1 | 6 |
| M10b | `std/dyn.sc`, `std/json.sc` with `json.lit`, the m10 plugin and driver rows, library-level tests | 22 | M10a, M2g, M3e, M4d, M5e, M6e, M8a | 5 |
| M10c | Dynamic-file rules, extension kinds, name table, link-step edit, tests | 29 | M10b, M8h, M8i | 5 |
| M10d | `safec test`: runner, test-mode main, `cmd_test`, `std/test`, tests | 24 | M10b, M6e, M7e, M8i | 6 |
| M10e | Q-row extras over M0's runner/qcheck: group lists, `qrows-sync`, `echeck`, `testmode` mode, examples runner | 14 | M0a, M0b, M0c, M1a | 4 |
| M10f | Q-row tests, part 1 (25 area groups, 114 rows) | 29 | M10e, M1c, M2g, M3e, M4d, M5e, M6e, M7e, M8i, M9g | 6 |
| M10g | Q-row tests, part 2 (22 area groups, 89 rows) | 26 | as M10f; G18 also M10b, M10c, M10d; G21 also M10b | 6 |
| M10h | Examples: manifests, support files, oracle re-derivation, gates | 26 | all of M10a-M10g | 5 |

**Order and overlap.** Wave 1: M10a and M10e (no front end needed). Then M10b. Then M10c, M10d, M10f and M10g together (disjoint files: M10c owns `src/dyn/` and C21's three link files, M10d owns `src/testmode/`, `runtime/testrun/`, `cmd_test.c`, the Q-row stages only `tests/`). M10g's G18 goes last in its batch. Then M10h.

**Critical path:** M10a -> M10b (scaffold, `std/dyn.sc` chain, test) -> M10c (scaffold, code-1, test) -> M10h (manifests, review, gates) plus the bounded fix batches of Requirement 34.

**Sequential by nature.** `std/dyn.sc` (B01, B10, B20), `std/json.sc` (B11, B21, B23), `std/test.sc` (D22), `tests/lib/mode.sh` (E13), C21. Each is chained across batches.

**Conventions for every task.** Short Unix-C names, no comments that restate code, no reference to plan files in code; compiler C is C11, runtime C is C99; one function per file in `runtime/`; a task lists its tests only if it is in a [test] batch; every task runs its `done when` command and does not commit.

---

### Stage M10a: Dyn and JSON C runtime

Entry: M0a, M0b, M6r1 merged. Pool 6. Exit: `make -C compiler test-rt-dyn` passes under ASan/UBSan.

Batches: [scaffold] 3, [code-1] 15, [test] 11, [review] 2. Max width 15.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| A01 | scaffold | CREATE `runtime/include/safec_dyn.h`, `runtime/dyn/dynint.h` (Interfaces text) | - | `sh compiler/tests/runtime/hdrcheck.sh` |
| A02 | scaffold | CREATE `runtime/include/safec_json.h`, `runtime/json/jsonint.h` (scanner state, `scj_*` internal prototypes) | - | `sh compiler/tests/runtime/hdrcheck.sh` |
| A03 | scaffold | CREATE `mk/rt_dyn.mk` (archives `dyn`, `json`, `testrun` via `sc_rt_archive` over explicit source lists read with `$(wildcard runtime/dyn/*.c)` etc.; target `test-rt-dyn` with `ONLY=`; appended to `TEST_TARGETS`), `tests/runtime/dyn_shim.c` (calloc-based `sc_gc_alloc`, `sc_gc_init`), the M6 `rt.h` trap capture is reused for `RT_EXPECT_TRAP` | - | `make -C compiler && make -C compiler test-rt-dyn` |
| A10 | code-1 | CREATE `runtime/dyn/dyn_{null,bool,int,float,tag,is_null,as_bool,as_i64,as_f64,to_f64,try_as_bool,try_as_i64,try_as_f64,try_to_f64}.c`, `dyn_tagname.c` | A01-A03 | `make -C compiler` |
| A11 | code-1 | CREATE `runtime/dyn/dyn_{str_static,str_copy,as_str,try_as_str,str_concat,str_cmp}.c`, `dynstr_new.c` (static string longer than 2^32-1 traps) | A01-A03 | `make -C compiler` |
| A12 | code-1 | CREATE `runtime/dyn/dynlist_{new,push,pop,insert,remove,get,set,len}.c`, `dyn_list.c`, `dyn_push.c`, `dyn_pop.c`, `dyn_insert_at.c` | A01-A03 | `make -C compiler` |
| A13 | code-1 | CREATE `runtime/dyn/dynmap_{new,find,get,set,remove,keys,len,grow}.c` (entries array in insertion order plus open-addressing index of positions; FNV-1a 64; remove tombstones and compacts), `dyn_map.c` | A01-A03 | `make -C compiler` |
| A14 | code-1 | CREATE `runtime/dyn/dyn_{len,has,get,set,at,remove,keys}.c` (dispatch on tag to the list and map cores; `Str` key check; traps per `lib/dyn.md` §6.4) | A01-A03 | `make -C compiler` |
| A15 | code-1 | CREATE `runtime/dyn/dyn_{numcmp_exact,deep_eq,eq,lt,le}.c` (exact `int64`/`double` comparison without `i as f64`; depth limit 1024; map equality order independent) | A01-A03 | `make -C compiler` |
| A16 | code-1 | CREATE `runtime/dyn/dyn_{deep_copy,iter,iter_next}.c` (cycle trap by depth; map iterator snapshots keys) | A01-A03 | `make -C compiler` |
| A17 | code-1 | CREATE `runtime/dyn/dyn_{add,sub,mul,div,rem,neg}.c` (wrap through unsigned arithmetic, `INT64_MIN / -1` wraps, divide by zero traps) | A01-A03 | `make -C compiler` |
| A18 | code-1 | CREATE `runtime/dyn/dyn_{truthy,invoke,get_prop,call,from_fn,from_closure,host}.c` (`invoke` resolves the §6.3 method names; unknown name traps `no method`; `get_prop` supports `len`) | A01-A03 | `make -C compiler` |
| A19 | code-1 | CREATE `runtime/dyn/sc_vm_{new,free,call}.c`, `sc_dyn_{int,float,str,map,list,host}.c`, `sc_dyn_register_unit.c` (registry is a linked list of `ScDynUnit`; `sc_vm_call` arity and unknown-name traps) | A01-A03 | `make -C compiler` |
| A20 | code-1 | CREATE `runtime/dyn/dyn_trap.c` (`scd_trap`: formats the message and calls M6's `sc_trap_explicit` with the position of `at`, or with an empty position when `at` is NULL), `runtime/dyn/dyn_float_text.c` (`scd_float_text`: `strtod` on a copy with the decimal point forced to `.`) | A01-A03 | `make -C compiler` |
| J10 | code-1 | CREATE `runtime/json/json_{scan_str,scan_utf8,scan_ws,line_col}.c` (strings with escapes and surrogates, UTF-8 validation, line/column of an offset) | A02, A03 | `make -C compiler` |
| J11 | code-1 | CREATE `runtime/json/json_{scan_num,fmt_f64}.c` (RFC number grammar; overflow to `Float`/`BadNumber`; shortest round-trip digits by trying `%.{p}e` for p = 0..16 and checking `strtod`, then JSON fixed/exponent spelling, decimal point forced to `.` independent of locale) | A02, A03 | `make -C compiler` |
| J12 | code-1 | CREATE `runtime/json/json_{parse,parse_value,parse_array,parse_object}.c` (recursive, depth counted, duplicate key last-wins-first-position) | A02, A03 | `make -C compiler` |
| J13 | code-1 | CREATE `runtime/json/json_{write,write_value,write_str,write_pretty}.c`, `json_errmsg.c` (cycle detection with a path stack of containers; `\ufffd` for invalid UTF-8 using the `utf8.chars` rule) | A02, A03 | `make -C compiler` |
| A30 | test | CREATE `tests/runtime/test_dyn_scalar.c`: layout (`sizeof == 16`, zero is Null, `Dyn`-struct field offsets), constructors, `as_*`/`try_*`/`to_f64`, trap messages name both tags | A10, A20 | `make -C compiler test-rt-dyn ONLY=test_dyn_scalar` |
| A31 | test | CREATE `tests/runtime/test_dyn_str.c`: static vs copied, `as_str`, concat, byte comparison, long static string trap, embedded NUL | A11 | `make -C compiler test-rt-dyn ONLY=test_dyn_str` |
| A32 | test | CREATE `tests/runtime/test_dyn_list.c`: push/pop/insert_at/remove/get/set, bounds traps, shared handle visibility, self-containing list | A12, A14 | `make -C compiler test-rt-dyn ONLY=test_dyn_list` |
| A33 | test | CREATE `tests/runtime/test_dyn_map.c`: insertion order, replace keeps position, remove keeps order, 10 000 keys, non-`Str` key trap, `keys` snapshot, tombstone compaction | A13, A14 | `make -C compiler test-rt-dyn ONLY=test_dyn_map` |
| A34 | test | CREATE `tests/runtime/test_dyn_eq.c`: `Int`/`Float` exact comparison (`9007199254740993` vs `9007199254740992.0`, NaN, infinities, `-0.0`, `2` vs `2.0`), map equality ignoring order, `Fn`/`Host` identity, cycle at depth 1024, ordering of mixed tags | A15 | `make -C compiler test-rt-dyn ONLY=test_dyn_eq` |
| A35 | test | CREATE `tests/runtime/test_dyn_arith.c`: each operator over each tag pair (generated table), `i64` wrap, `INT64_MIN / -1`, `/ 0`, promotion, `Str + Str` | A17, A20 | `make -C compiler test-rt-dyn ONLY=test_dyn_arith` |
| A36 | test | CREATE `tests/runtime/test_dyn_iter.c`: list growing and shrinking during iteration, map snapshot, `Str` bytes, other tags trap, `deep_copy` independence and cycle trap | A16 | `make -C compiler test-rt-dyn ONLY=test_dyn_iter` |
| A37 | test | CREATE `tests/runtime/test_dyn_vm.c`: `sc_vm_call` with a registered table, arity trap, unknown name trap, host vtable `invoke`, `call` on `Fn`, `invoke` on built-ins, `get_prop len` | A18, A19 | `make -C compiler test-rt-dyn ONLY=test_dyn_vm` |
| A38 | test | CREATE `tests/runtime/test_json_parse.c`: accept/reject table over RFC 8259 and every `JsonErrKind` with offset/line/col, depth, BOM, `int_overflow`, lone surrogates, control characters | J10-J12 | `make -C compiler test-rt-dyn ONLY=test_json_parse` |
| A39 | test | CREATE `tests/runtime/test_json_write.c`: compact/pretty layout, float spellings at the thresholds `1e-6`, `1e21`, `5e-324`, `1.7976931348623157e308`, `-0.0`, escapes, order, `NotSerializable`, `Cycle`, sink failure propagation | J11, J13 | `make -C compiler test-rt-dyn ONLY=test_json_write` |
| A40 | test | CREATE `tests/runtime/test_json_roundtrip.c`: 5 000 SplitMix64-generated values (`rules.md` Q92 generator copied into the test), `parse(write(v))` deep-equal, `write(parse(t))` stable | J12, J13 | `make -C compiler test-rt-dyn ONLY=test_json_roundtrip` |
| A50 | review | Read-only review of `runtime/dyn/` against `spec/dyn.md` §2, §4 and `spec/lib/dyn.md` §5-§6; CREATE `compiler/docs/reviews/m10a-dyn.md` listing each deviation with file and line | A30-A37 | the file exists and lists "no deviations" or numbered deviations |
| A51 | review | Same for `runtime/json/` against `spec/lib/json.md` §5-§6; CREATE `compiler/docs/reviews/m10a-json.md` | A38-A40 | the file exists |

---

### Stage M10b: `std/dyn.sc`, `std/json.sc`, `json.lit`, the m10 plugin

Entry: M10a, M2g, M3e, M4d, M5e, M6e, M8a merged. Pool 5. Batches: [scaffold] 3, [scaffold-2] 1, [code-1] 2, [code-2] 2, [code-3] 1, [test] 11, [review] 2. Max width 11.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| B01 | scaffold | CREATE `compiler/std/dyn.sc`: header comment (names left to the library plan), `pub struct Dyn` with the `ScDyn` fields and its `sc_layout_chk`, `DynTag`, `DynErrKind` (`pragma(non_exhaustive)`), `DynErr`, opaque `DynList DynMap DynFn HostObj DynStr DynIter HostVtable`, the `extern "C"` block declaring every `scd_*` function of `safec_dyn.h`, `IntoDyn`, `FromDyn`, the `IntoDyn` satisfactions (§4), `Dyn.null/from/str_copy/float_text/list/map` | A01 | `safec compile std/dyn.sc` |
| B02 | scaffold | CREATE `tests/dyn/mode`, `tests/json/mode` (`run`), `tests/json/corpus/README` (verdict format: file name prefix `y_`/`n_` plus expected kind) | - | `make -C compiler test` |
| B03 | scaffold | CREATE `src/dyn/dyn.h`, `src/dyn/names.h`, `src/testmode/testmode.h` (Interfaces), `src/dyn/m10_plugin.c` (`m10_plugin_install` calls `dyn_register` and `testmode_register`), stubs `src/dyn/dyn_register.c` and `src/testmode/tm_register.c` (empty bodies; M10c and M10d replace them) | - | `make -C compiler` |
| B04 | scaffold-2 | EDIT M0c's driver (M10's one designated driver task): `src/driver/options.h` (M10 section), `options.c` (rows `--filter=`, `--list`, `--no-isolate`, `--test-timeout=`), `pipeline.c` (Stage row `m10` naming `m10_plugin_install`, after `typeck`, before `borrowck`) | B03 | `make -C compiler test` |
| B10 | code-1 | EDIT `std/dyn.sc`: §6.1 `from_fn`, `from_closure`, `host`; §6.2 inspection and `try_*`; §6.3 container operations (`len`, `push`, `pop`, `insert_at` and `get` without `requires`, `remove`, `keys`, `at`, `deep_copy`) | B01 | `safec compile std/dyn.sc` |
| B11 | code-1 | CREATE `std/json.sc` part 1: `JsonErrKind`, `JsonErr`, `IntOverflow`, `ParseOpts`, `default_opts`, `parse`, `parse_str`, `parse_with` over `sc_json_parse` (imports only `std/dyn`) | A02, B01 | `safec compile std/json.sc` |
| B20 | code-2 | EDIT `std/dyn.sc`: §6.4 indexing satisfactions, §6.5 `deep_eq`, `PartialEq(Dyn)`, §6.6 `iter`, `DynIter.next`, `IntoIter`/`Iterator`, §6.7 `call`/`invoke`, `FromDyn` satisfactions, §6.8 helper functions (`dyn_add` ... forwarding to `scd_*` with NULL location, plus the `_at` forms) | B10 | `safec compile std/dyn.sc` |
| B21 | code-2 | EDIT `std/json.sc`: `json.lit` part 1, the compile-time JSON scanner and parser as private `fn @` helpers over compile-time strings (byte positions, RFC grammar, depth, error line/column) | B11 | `safec compile std/json.sc` |
| B23 | code-3 | EDIT `std/json.sc`: `json.lit` part 2, `pub fn @lit` and the expansion emitter (quote and splices, hygienic temporaries, integers as constants, other numbers through `Dyn.float_text`, E601 at the call) | B21 | `safec compile std/json.sc` |
| B30 | test | CREATE `tests/dyn/ok_dyn_construct.sc`, `ok_dyn_extract.sc` (`lib/dyn.md` §10 example with its result), `trap_dyn_wrong_tag.sc` (all `// flags: --gc-binding=boehm`) | B20 | `sh compiler/tests/run.sh dyn` |
| B31 | test | CREATE `tests/dyn/ok_dyn_containers.sc`, `ok_dyn_iter.sc`, `trap_dyn_oob.sc`, `trap_dyn_absent_key.sc`, `trap_dyn_no_method.sc` | B20 | `sh compiler/tests/run.sh dyn` |
| B32 | test | CREATE `tests/dyn/ok_dyn_eq_numeric.sc` (generic `fn same(T: type, a: T, b: T) where PartialEq(T)` over `Dyn`; exact `Int`/`Float`), `ok_dyn_order.sc` (Q175 order through `keys` and `for`) | B20 | `sh compiler/tests/run.sh dyn` |
| B33 | test | CREATE `tests/dyn/err_dyn_from_struct.sc` (E505), `err_dyn_nested_write.sc` (E505), `ok_dyn_nested_via_var.sc`, `err_dyn_borrow_write.sc` (E505) | B20 | `sh compiler/tests/run.sh dyn` |
| B34 | test | CREATE `tests/dyn/ok_dyn_gc_boehm.sc`, `err_dyn_in_arena.sc` (E013), `err_dyn_mut_borrow_gc.sc` (E001), `err_dynerrkind_match.sc` (E322) | B20 | `sh compiler/tests/run.sh dyn` |
| B35 | test | CREATE `tests/dyn/ok_intodyn_user.sc` (user `satisfy IntoDyn`/`FromDyn` in its own unit, orphan place 2), `ok_fromdyn_errors.sc` (all four `DynErrKind`, negative `u64`), `err_intodyn_u64.sc` (E505) | B20 | `sh compiler/tests/run.sh dyn` |
| B36 | test | CREATE `tests/json/ok_parse.sc`, `err_cases.sc` (table of inputs to `JsonErrKind` with offset/line/col via `ok_` run output), `ok_parse_opts.sc` | B11 | `sh compiler/tests/run.sh json` |
| B38 | test | CREATE `tests/json/ok_lit.sc` (static file, nested, raw string `r#"..."#`, floats through `float_text`, equals `parse` of the same text), `err_lit_syntax.sc` (E601, line/col in the message), `err_lit_nonconst.sc`, `err_lit_fuel.sc` (E600), `ok_lit_hygiene.sc` | B23 | `sh compiler/tests/run.sh json` |
| B40 | test | CREATE `tests/json/corpus/y_*.json`, `n_*.json` (at least 60 files, with kind in the name), `tests/runtime/test_json_corpus.c` (C parser verdicts), `tests/json/lit_corpus.sh` (one generated `json.lit` program per corpus file; the verdicts must match) | B23, J12 | `make -C compiler test-rt-dyn ONLY=test_json_corpus && sh compiler/tests/json/lit_corpus.sh` |
| B41 | test | CREATE `tests/dyn/ok_dyn_abi.sc` + `tests/dyn/abi_check.c`: the `sc_layout_chk` of `Dyn` against `ScDyn`, a by-value round trip through `extern "C"` `scd_int`/`scd_as_i64` under ASan; the generated C does not include `safec_dyn.h` | B20 | `sh compiler/tests/run.sh dyn` |
| B42 | test | CREATE `tests/dyn/ok_dyn_no_requires.sh` (`std/dyn.sc` has no `requires`; with M7 merged `safec compile --require=tested std/dyn.sc` reports no E513) | B20 | `sh compiler/tests/dyn/ok_dyn_no_requires.sh` |
| B50 | review | Read-only review of `std/dyn.sc` and `std/json.sc` against `lib/dyn.md` §3-§6 and `lib/json.md` §3-§6, signature by signature, including the list of names left to the library plan; CREATE `compiler/docs/reviews/m10b-std.md` | B30-B42 | the file exists |
| B51 | review | Review of `json.lit` against `lib/json.md` §6.3, `dyn.md` §5 and Q46/Q168; CREATE `compiler/docs/reviews/m10b-lit.md` | B38, B40 | the file exists |

---

### Stage M10c: dynamic-file rules

Entry: M10b, M8h, M8i merged. Pool 5. Batches: [scaffold] 2, [code-1] 9, [code-2] 1, [test] 15, [review] 2. Max width 15.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| C02 | scaffold | CREATE `tests/dyn_file/mode` (`run`), `tests/dyn_file/support/` | - | `make -C compiler` |
| C03 | scaffold | CREATE `compiler/docs/dyn-desugar.md`: hook contract (NULL = no change, static units untouched), extension kinds, `@dyn`, the decisions of D4 | - | file exists |
| C10 | code-1 | CREATE `src/dyn/dyn_unit.c`: `dyn_type`, the names table, the per-unit dynamic check | - | `make -C compiler` |
| C11 | code-1 | CREATE `src/dyn/dyn_omitted.c`: rule 1 (`dyn_omitted`), `pub fn` completeness (E311) | - | `make -C compiler` |
| C12 | code-1 | CREATE `src/dyn/dyn_lit.c`: the `tc_register_other` lift of `NK_DYN_LIST`/`NK_DYN_MAP` into `HK_DYN_LIST`/`HK_DYN_MAP`, their `ExtCheck`, their `BldExtFn` (one `push`/`set` per element in source order, key boxed) and dump | - | `make -C compiler` |
| C13 | code-1 | CREATE `src/dyn/dyn_coerce.c`: `dyn_coerce` (literal kinds, `str(a)` -> `str_copy`, `T` -> `Dyn.from` with the `IntoDyn` query, `Dyn` -> `i64`/`f64`/`bool`/`str` through `as_T`, truthiness for an expected `bool`) | - | `make -C compiler` |
| C14 | code-1 | CREATE `src/dyn/dyn_ops.c`: `dyn_ops_bin`/`dyn_ops_un` incl. compound assignment, `!=`, `>`, `>=` by negation and swap after left-to-right temporaries, `!d`; E300 for `&&`, `||`, bitwise and shifts on `Dyn` | - | `make -C compiler` |
| C16 | code-1 | CREATE `src/dyn/dyn_method.c`: `dyn_method` (inherent first, else `dyn_invoke` with a slice of boxed args), `dyn_prop`, `dyn_call` | - | `make -C compiler` |
| C17 | code-1 | CREATE `src/dyn/dyn_index.c`: `dyn_index` incl. the assignment context (`d[k][j] = v`, `+=`, any depth, fresh `var` per intermediate handle, evaluation order) | - | `make -C compiler` |
| C18 | code-1 | CREATE `src/dyn/dyn_table.c`: `dyn_emit_unit` (collect `pub` functions, table membership, `ScDynEntry` table, trampolines, `ScDynUnit`, the `@dyn` section writer and reader), `src/dyn/dyn_report.c` (build report lists dynamic units and omitted `pub` functions) | - | `make -C compiler` |
| C19 | code-2 | EDIT `src/dyn/dyn_register.c` (replaces the B03 stub): `dyn_register` installs every hook of D4 and D5 | C10-C18 | `make -C compiler test` (the existing suite stays green) |
| C20 | test | CREATE `tests/unit/test_dyn_rules.c`: each rule function on hand-built typed HIR (`tyfix.h`): static unit gives NULL, `Dyn + i64`, swap order, nested write, omitted type | C10-C19 | `make -C compiler test-unit ONLY=test_dyn_rules` |
| C21 | code-1 | EDIT M6's `src/driver/link_set.c`, `link_init.c`, `link_run.c` (M10's one edit of another milestone's code, after M8h): `@dyn` names collected, `sc_dyn_register_unit` calls in `sc_program_init`, archives `json` and `dyn` after the program objects, test-mode hook objects before every archive (D5) | - | `make -C compiler test` |
| C40 | test | CREATE `tests/dyn_file/ok_defaults.sc` (unannotated parameters, returns, `var`, `const`, closure parameters), `ok_typed_stays_native.sc`, `err_pub_unannotated.sc` (E311) | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C41 | test | CREATE `tests/dyn_file/ok_boxing.sc` (all literal kinds, `null`, non-literal `i64`, borrowed `str` parameter via `str_copy`), `err_box_struct.sc` (E505), `ok_unbox.sc` | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C42 | test | CREATE `tests/dyn_file/ok_list_map_lit.sc` (order of element evaluation with side effects, trailing commas, empty, nested), `ok_bare_brackets.sc` (`[1,2]` is an array literal, `{...}` a block), `err_list_ident.sc` (E113), `ok_static_list_ident.sc` (static file) | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C43 | test | CREATE `tests/dyn_file/ok_ops_matrix.sc`, `trap_op_tags.sc` (message names both tags and `file:line:col`), `trap_div_zero.sc`, `ok_int_wrap.sc`, `err_dyn_andand.sc` (E300) | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C44 | test | CREATE `tests/dyn_file/ok_cmp_order.sc` (`f() > g()` evaluates `f` first), `ok_cmp_nan.sc` (`>=` with NaN false), `ok_ne_gt_ge.sc` | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C45 | test | CREATE `tests/dyn_file/ok_truthy.sc` (null, false, 0, "", list, map), `ok_while_dyn.sc`, `err_static_dyn_cond.sc` (E300, in a static file) | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C46 | test | CREATE `tests/dyn_file/ok_method_static_first.sc` (`as_i64`, `is_null`, `len()`; a runtime method of the same name as an inherent one is not reached), `ok_prop_len.sc`, `ok_invoke_builtin.sc` (`push`, `keys`), `trap_no_method.sc` | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C47 | test | CREATE `tests/dyn_file/ok_nested_write.sc` (`d[k][j] = v`, `+=`, three levels, shared visibility, evaluation order), `err_nested_write_static.sc` (E505, same text in a static file) | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C48 | test | CREATE `tests/dyn_file/mixed/` (static unit calling a dynamic unit's `pub fn`, dynamic calling static, `1 + 2` stays `i32` in the static file) with `ok_mixed.sc` | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C49 | test | CREATE `tests/dyn_file/err_pragma_late.sc` (E205), `err_pragma_twice.sc` (E207), `ok_pragma_after_comment.sc`, `err_dyn_flag.sc` (no `--dynamic` flag exists: usage error) | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C50 | test | CREATE `tests/dyn_file/ok_report_lists_dynamic.sc` (report text checked), `err_dyn_gc_none.sc` (E214 at the first use, M8's check end to end), `ok_link_has_gc.sc` | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C51 | test | CREATE `tests/dyn_file/host/` (`script.sc` with `pub fn add(a, b)`, `pub fn greet(name: str)`, a `pub fn` with a non-boxable parameter that must be omitted; `host.c` using only `<safec_dyn.h>`: `sc_vm_new`, `sc_vm_call`, `sc_dyn_host`; run under ASan) | C18, C21 | `sh compiler/tests/run.sh dyn_file` |
| C52 | test | CREATE `tests/dyn_file/ok_for_dyn.sc` (`for x in d` over list, map, string; mutation during the loop), `trap_for_int.sc` | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C53 | test | CREATE `tests/dyn_file/ok_dynamic_script.sc` (the logic of `book/examples/ch-12/dynamic_script.sc` with its output written through a test-local `extern "C"` `puts`, since `std/io` is the library plan's; expected `{"total":45,"ok":true}` built with `sc_json_write` through an `extern "C"` sink, exit 0) | C10-C19, C21 | `sh compiler/tests/run.sh dyn_file` |
| C60 | review | Rule-by-rule review of `src/dyn/` against `dyn.md` §3 rules 1-4 and §5; CREATE `compiler/docs/reviews/m10c-rules.md` | C40-C53 | file exists |
| C61 | review | Regression review: run the whole `make -C compiler test` before and after C19 and C21, compare the list of tests; CREATE `compiler/docs/reviews/m10c-regress.md` | C40-C53 | file exists and states "no regression" |

---

### Stage M10d: `safec test`

Entry: M10b, M6e, M7e, M8i merged. Pool 6. Batches: [scaffold] 2, [code-1] 10, [test] 10, [review] 2. Max width 10.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| D01 | scaffold | CREATE `runtime/include/safec_test.h`, `runtime/testrun/testint.h` (record struct, run state, record line grammar `F file line col msg`, `S reason`, `T msg`) | - | `sh compiler/tests/runtime/hdrcheck.sh` |
| D03 | scaffold | CREATE `tests/test_mode/mode` (`testmode`), `tests/test_mode/support/` | - | `make -C compiler` |
| D10 | code-1 | CREATE `runtime/testrun/test_{record,active,skip,fail_at,lock}.c` (fixed capacity record, `... and N more`, the runner's own `sc_mutex_t`) | D01 | `make -C compiler` |
| D11 | code-1 | CREATE `runtime/testrun/test_{report,summary,tap_header}.c` (TAP as `lib/test.md` §6.2) | D01 | `make -C compiler` |
| D12 | code-1 | CREATE `runtime/testrun/test_{opts,select,list,seed}.c` (option parsing incl. hidden ones, `--test-timeout=0` usage error, substring filter over the id) | D01 | `make -C compiler` |
| D13 | code-1 | CREATE `runtime/testrun/test_{trap,abort}.c` (`sc_platform_trap`/`sc_platform_abort` for test builds: `T` record in a child, the NOT RUN cascade in-process) | D01 | `make -C compiler` |
| D14 | code-1 | CREATE `runtime/testrun/test_{isolate,spawn,wait,classify}.c` (`fork`+`execv("/proc/self/exe")`, pipe, `poll` with deadline, kill on timeout, classify pass/fail/crash) | D01 | `make -C compiler` |
| D15 | code-1 | CREATE `runtime/testrun/test_{child,inproc,main}.c` (`--sc-run-test` child entry, in-process loop with `# running:` flush, `sc_test_run_all`, exit status 0/1/2) | D01 | `make -C compiler` |
| D16 | code-1 | CREATE `src/testmode/collect.c` (`testmode_collect`: `DK_TEST` defs in source order) | - | `make -C compiler` |
| D17 | code-1 | CREATE `src/testmode/main_emit.c` (`testmode_main`: `static void sc_test_N(void)`, `ScTestCase` table, driver `main`, unit `main` as `sc_unit_main`, `file`/`line` of each item), EDIT `src/testmode/tm_register.c` (replaces the B03 stub: `lower_set_main_emitter(testmode_main)`) | - | `make -C compiler` |
| D18 | code-1 | EDIT M6's `src/driver/cmd_test.c` (the stub body): parse units, set `test_mode`, build each unit with M6's build functions, run the binary with the forwarded options (`--filter`, `--list`, `--no-isolate`, `--test-timeout`, M7's `--test-seed`), ids `unit-path::name`, map exit status | - | `make -C compiler` |
| D22 | code-1 | CREATE `std/test.sc`: `fail` and `skip` `fn @` front-ends over `sc_test_fail_at`/`sc_test_skip` with `file()`, `line()`, `meta.column()`; `seed()`; the `extern "C"` block of `safec_test.h` | D01 | `safec compile std/test.sc` |
| D40 | test | CREATE `tests/test_mode/pass_fail/`: units with all-pass, one `fail`, several `fail` calls in one test (all listed), a trap, `skip`; expected TAP stdout exact (`// run:` blocks), exit 0/1 | D10-D22 | `sh compiler/tests/run.sh test_mode` |
| D41 | test | CREATE `tests/test_mode/nonfatal/`: the body continues after `fail`, `defer` and `Drop` run at its end | D22 | `sh compiler/tests/run.sh test_mode` |
| D43 | test | CREATE `tests/test_mode/isolation/`: a trap fails only its test and shows the message with location, a null write (`unsafe`) is Crashed, `abort` is Crashed, `--test-timeout=200` kills a sleeping test, other tests still run | D14, D15, D18 | `sh compiler/tests/run.sh test_mode` |
| D44 | test | CREATE `tests/test_mode/select/`: `--filter`, `--list`, ids with the unit path, exit statuses 0/1/2 (unknown option, unit that does not compile, filter selecting nothing, `--test-timeout=0`) | D18 | `sh compiler/tests/run.sh test_mode` |
| D45 | test | CREATE `tests/test_mode/inproc/`: `--no-isolate` and `--os-binding=none` give in-process mode, `# running: NAME` lines, trap ends the run, later tests `NOT RUN`, exit status | D13, D15, D18 | `sh compiler/tests/run.sh test_mode` |
| D46 | test | CREATE `tests/test_mode/structure/`: `ok_normal_build_skips.sc` (a type error in a test body is silent in `safec compile`, an error in `safec test`), `ok_interface_differs.sh` (normal and test-mode `.sci` differ in the configuration hash) | D17, D18 | `sh compiler/tests/run.sh test_mode` |
| D47 | test | CREATE `tests/test_mode/units/`: unit's own `main` not called, imported unit's tests not run, two units on one command line; `err_user_hook.sc` (a unit defining `sc_platform_trap` cannot be built in test mode: E406) | D17, D18 | `sh compiler/tests/run.sh test_mode` |
| D49 | test | CREATE `tests/test_mode/location/`: the `#` line names the test file and the line of the `fail` call (Q153), from a helper function and from a nested block | D22 | `sh compiler/tests/run.sh test_mode` |
| D50 | test | CREATE `tests/test_mode/seed/`: `--test-seed=7` gives `seed() == 7` and reaches the `by test` generator; default seed `0x5AFEC0DE5AFEC0DE` | D12, D18 | `sh compiler/tests/run.sh test_mode` |
| D51 | test | CREATE `tests/runtime/test_testrun_record.c` (capacity, `... and N more`, report formatting against golden strings), `test_testrun_opts.c` (option grammar, filter, list, usage errors), `test_testrun_isolate.c` + `tests/runtime/fixtures/child_*.c` (pass, fail, abort, segv, hang) | D10-D15 | `make -C compiler test-rt-dyn ONLY=test_testrun_record` (and the other two) |
| D60 | review | Review `runtime/testrun/`, `src/testmode/` and `std/test.sc` against `lib/test.md` §3-§6 line by line; CREATE `compiler/docs/reviews/m10d-test.md` | D40-D51 | file exists |
| D61 | review | Review of the link-plan behaviour in test mode (objects before archives, E406 for user hooks) against `bindings.md` §6.1; CREATE `compiler/docs/reviews/m10d-link.md` | D43, D47 | file exists |

---

### Stage M10e: Q-row infrastructure

Entry: M0a, M0b, M0c, M1a merged (M1a so `E13` does not edit `tests/lib/mode.sh` concurrently with M1a `A05`). Pool 4. Batches: [scaffold] 2, [code-1] 7, [test] 4, [review] 1. Max width 7.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| E01 | scaffold | CREATE `compiler/docs/testing-m10.md` (points to M0's normative `docs/testing.md` for the header grammar; adds the Q-row group procedure D9, the owner-first rule, the waiver cap, the `tests/qrows.d/m10-<group>.txt` naming, the fix budget and the `.expect` format of D10) | - | file exists |
| E02 | scaffold | CREATE `mk/m10.mk` with targets `qrows-sync`, `echeck`, `examples`; each calls `tests/tools/<name>.sh`, which does not exist yet (target fails with "not implemented") | - | `make -C compiler -n qrows-sync` |
| E10 | code-1 | CREATE `tests/tools/qrows_sync.sh` (every id M0's `qcheck` reports is in exactly one group of `tests/qrows-m10/areas.txt`, exit 1 otherwise) | E02 | `make -C compiler qrows-sync` |
| E11 | code-1 | CREATE `tests/tools/qrows_of.sh ROWS...`: filters M0's `make qindex` output to the given rows and reports for each: tagged, waived, declared due by `Mk`, or missing; exits 1 if a row due M10 is missing | E02 | `sh tests/tools/qrows_of.sh Q1` returns 1 before any tests exist |
| E12 | code-1 | CREATE `tests/tools/echeck.sh`, `tests/qrows-m10/ecodes.txt` (every code of `language.md` §15.2), `tests/qrows-m10/ecodes-deferred.txt` (empty, format `Ennn Mk reason`); `echeck` reports codes with no `err_` test and not deferred, and with `GATE=1` exits 1 if any (Requirement 41) | E02 | `make -C compiler echeck` |
| E13 | code-1 | EDIT `tests/lib/mode.sh` (M10's single mode task): add mode `testmode` (`safec test` on the area's files, compare the TAP output against `// run:`) | E01 | `make -C compiler test` |
| E14 | code-1 | CREATE `tests/tools/run_examples.sh`: reads `tests/examples/**/*.expect` (D10 format), defers manifests with a non-empty `needs:` into `tests/examples/DEFERRED`, builds the others with `safec`, runs under ASan/UBSan with a timeout of 10 s, compares stdout and exit, prints a table; `EX=path` restricts; honours `tests/examples/XFAIL` | E01 | `make -C compiler examples EX=none` returns 0 |
| E15 | code-1 | CREATE `tests/qrows-m10/areas.txt` (the 47 groups F01-F25, G01-G22 with their rows and area directory, from this plan), `tests/tools/qreport.sh` (per group: due-M10 rows uncovered, audited rows missing) | E02 | `tests/tools/qreport.sh` lists 47 groups |
| E16 | code-1 | CREATE `compiler/docs/m10-gaps.d/README.md` (one file per group: audited rows another milestone left uncovered, with the owner) | E01 | file exists |
| E20 | test | CREATE `tests/tools/selftest/qrows/` fixtures (covered, uncovered, waived, declared by another milestone, malformed tag) and `tests/tools/selftest.sh` driver | E11 | `make -C compiler test` |
| E21 | test | CREATE `tests/tools/selftest/testmode/` fixtures for the `testmode` mode, run against `tests/tools/selftest/fake_safec.sh` (prints canned TAP), so the selftest does not need `safec test` | E13 | `make -C compiler test` |
| E22 | test | CREATE `tests/tools/selftest/examples/` (fake examples: pass, wrong stdout, wrong exit, deferred) | E14 | `make -C compiler test` |
| E23 | test | CREATE `tests/tools/selftest/sync/` (group lists with a missing and a duplicated row) for `qrows-sync` | E10 | `make -C compiler test` |
| E30 | review | Check that `areas.txt` covers each of the 203 ids exactly once (script plus eyeballing), CREATE `compiler/docs/reviews/m10e.md` | E15, E20-E23 | file exists |

---

### Stages M10f and M10g: Q-row tests

Each task is one area group of at most seven rows. All tasks of a stage are in one [test] batch; the pool of 6 works through them.

**Procedure for every group task** (written in `compiler/docs/testing-m10.md`, E01):

1. `sh tests/tools/qrows_of.sh <rows>` shows, per row, whether it is tagged, waived, declared due by another milestone, or missing.
2. A row declared by another milestone is audited only: if it is missing, add one line to `compiler/docs/m10-gaps.d/<group>.md` naming the row and the owning milestone; write no test and no waiver for it.
3. For each row due M10, read its Annex A text and the sections it cites. Decide: **tested** (a diagnostic code, a run-time result, a trap, a layout, a generated-C property) or **waived** (no run-time, layout or diagnostic effect; at most two per group; `Qn n/a <reason citing the Annex A clause>` in `tests/qrows.d/m10-<group>.txt`).
4. Write tests named `ok_q<NNN>_<slug>.sc`, `err_q<NNN>_<slug>.sc`, `trap_q<NNN>_<slug>.sc` in the area directory, header `// q: Q<NNN>`, expected result in the header (`// expect:`, `// run:`, `// trap:`), one clause of the row per test.
5. Run `sh compiler/tests/run.sh <area>`. A failure is not fixed here: add `// xfail: bug:<group>-<n>` to the failing test's header, and append a spec question to `compiler/docs/spec-issues.d/<group>.md` if the spec is unclear.
6. `sh tests/tools/qrows_of.sh <rows>` must return 0.

`done when` for every group task: `sh tests/tools/qrows_of.sh <its rows> && make -C compiler test`. Files: CREATE `tests/<dir>/*q<NNN>*.sc`, optional CREATE `tests/qrows.d/m10-<group>.txt`, `compiler/docs/m10-gaps.d/<group>.md`, `compiler/docs/spec-issues.d/<group>.md`.

#### Stage M10f: part 1 (114 rows)

Entry: M10e, M1c, M2g, M3e, M4d, M5e, M6e, M7e, M8i, M9g merged. Pool 6. Batches: [scaffold] 1, [test] 25, [review] 3. Max width 25.

| id | batch | rows | area dir | depends on | done when |
|---|---|---|---|---|---|
| F00 | scaffold | CREATE the area directories that earlier milestones have not created, each with a `mode` file (`check`, `compile` or `run`; existing areas are reused as they are) (`tests/ct`, `modules`, `names`, `build`, `borrow`, `moves`, `drops`, `types`, `syntax`, `arrays`, `aggregates`, `closures`, `functions`, `ffi`, `layout`) ; CREATE `compiler/docs/spec-issues.d/.gitkeep` | - | `make -C compiler test` |
| F01 | test | Q3 Q4 Q5 Q20 Q46 (compile-time language, macros, `when`, compile-time calls, floats) | `tests/ct` | F00, E-stage | rows covered, suite green |
| F02 | test | Q48 Q110 Q113 Q118 (token parameters, `when` and `quote`, `$`, expansion order) | `tests/ct` | F00 | same |
| F03 | test | Q145 Q147 Q152 (`embed` and its sandbox, intrinsics, several-item and sequence splices) | `tests/ct` | F00 | same |
| F04 | test | Q153 Q167 Q168 (call-site positions, `text_of`, rest parameters, compile-time strings and identifier construction) | `tests/ct` | F00 | same |
| F05 | test | Q1 Q2 Q39 Q45 Q47 (computed include, search order, forms, include once) | `tests/modules` | F00 | same |
| F06 | test | Q49 Q86 Q111 Q181 (visibility and methods, prelude names E209, pragma placement, E209 exception) | `tests/names` | F00 | same |
| F07 | test | Q98 Q102 Q148 Q174 (units, building and linking, `main` lowering, environment snapshot) | `tests/build` | F00 | same |
| F08 | test | Q6 Q7 Q9 Q26 Q30 (borrow end, pointer results, `ref`/`mut`, borrow expressions, field borrows) | `tests/borrow` | F00 | same |
| F09 | test | Q76 Q81 Q122 Q155 (interprocedural lifetimes, evaluation order and two-phase borrows, borrow operators, guards and `Deref`) | `tests/borrow` | F00 | same |
| F10 | test | Q36 Q37 Q38 Q41 Q42 Q77 (moves out of a struct and through borrows, owned fields, struct release, owner places, `Copy` list and exclusive views) | `tests/moves` | F00 | same |
| F11 | test | Q43 Q44 Q60 Q82 (assignment to a live owner, owned elements, small soundness gaps, drop elaboration at joins) | `tests/moves` | F00 | same |
| F12 | test | Q75 Q79 Q137 Q143 (destructors, `defer` checking, `Vec`/`Map` and `Drop`, `Zeroable`/`Drop` for locks and static globals) | `tests/drops` | F00 | same |
| F13 | test | Q13 Q19 Q34 Q35 (integer and float types, primitive table, pointer arithmetic and division, string equality and shifts) | `tests/types` | F00 | same |
| F14 | test | Q66 Q69 Q72 Q117 Q119 (C-ABI integer types, lengths and sizes, floating-point evaluation, `char`, float constants) | `tests/types` | F00 | same |
| F15 | test | Q24 Q25 Q27 Q83 Q112 (operators/loops/bounds, slice literals, cast and borrow mode, block values and `as`, keywords and duration literals) | `tests/syntax` | F00 | same |
| F16 | test | Q103 Q104 Q105 Q114 Q134 (struct literals in conditions, precedence, mixed bitwise, grammar, `as` and range index precedence) | `tests/syntax` | F00 | same |
| F17 | test | Q22 Q51 Q80 (arrays and slices, indexing, indexing signatures and place context) | `tests/arrays` | F00 | same |
| F18 | test | Q52 Q68 Q106 Q139 Q164 (zero initialisation, zero-length arrays, range indexing, `AsSlice`, array literals) | `tests/arrays` | F00 | same |
| F19 | test | Q12 Q50 Q108 Q121 Q173 (`match`, tagged unions, tuples, `default` and `_`, `pragma(non_exhaustive)` and timeouts) | `tests/aggregates` | F00 | same |
| F20 | test | Q8 Q28 Q29 Q31 Q120 Q184 (pointer types, builtin reference types, struct literals, bindings, `const(T)`, `pragma(no_copy)`) | `tests/aggregates` | F00 | same |
| F21 | test | Q10 Q11 Q84 Q100 Q107 Q123 (closure capture and environment, overloading, inferred parameter modes, capture list syntax, closure types) | `tests/closures` | F00 | same |
| F22 | test | Q109 Q133 Q149 Q160 (types as arguments, explicit traps, `diverges`, run-time values in trap messages) | `tests/functions` | F00 | same |
| F23 | test | Q18 Q23 Q33 Q40 Q64 (declarations and FFI, `cat` entry and externs, foreign functions, variadics, foreign signatures) | `tests/ffi` | F00 | same |
| F24 | test | Q65 Q67 Q74 (foreign declaration sources, `cinclude` configuration and macros, foreign types) | `tests/ffi` | F00 | same |
| F25 | test | Q32 Q61 Q63 Q70 Q71 Q73 Q146 (lowering gaps, C99 conformance target, layout pragmas, C names, linkage of instantiations, C99 library table, `sizeof`/`alignof`) | `tests/layout` | F00 | same |
| F90 | review | Run `make -C compiler qcheck` restricted to part 1 and list gaps; CREATE `compiler/docs/reviews/m10f-gaps.md` | F01-F25 | file exists and lists no uncovered row |
| F91 | review | Audit the exemptions of part 1: each exempt row has a reason that is true (second reader checks the row text); CREATE `compiler/docs/reviews/m10f-exempt.md` | F01-F25 | file exists |
| F92 | review | Audit a sample (every 5th test) for "test checks what the row says": CREATE `compiler/docs/reviews/m10f-sample.md` | F01-F25 | file exists |

#### Stage M10g: part 2 (89 rows)

Entry: as M10f; G18 also needs M10b, M10c and M10d merged, and G21 needs M10b merged. Pool 6. Batches: [scaffold] 1, [test] 22, [review] 3. Max width 22. Schedule G18 and G21 after M10b–M10d.

| id | batch | rows | area dir | depends on | done when |
|---|---|---|---|---|---|
| G00 | scaffold | CREATE area directories `tests/generics`, `dispatch`, `prelude`, `errors`, `memory`, `unsafe`, `concurrency`, `proofs`, `judge`, `bindings`, `docs`, `tooling`, `decisions`, `proposals` where missing, each with a `mode` file; CREATE `compiler/docs/spec-issues.d/.gitkeep` if absent | - | `make -C compiler test` |
| G01 | test | Q21 Q99 Q136 Q156 (generics, one mechanism, follow-ups, `where` on type declarations and `Hash`) | `tests/generics` | G00 | group rule (qcheck + suite) |
| G02 | test | Q93 Q94 Q95 Q97 Q138 (`eq` clash, partial and total orders, satisfaction placement, generic satisfactions and overlap, orphan rule through wrappers) | `tests/generics` | G00 | same |
| G03 | test | Q54 Q135 Q154 Q185 (trait objects: modes, lifetimes and object safety, static code, iterating through `mut`) | `tests/dispatch` | G00 | same |
| G04 | test | Q78 Q85 Q162 Q163 (prelude `Option`/`Result`, iterator protocol, anchor wording and cell list, borrowed-key lookup) | `tests/prelude` | G00 | same |
| G05 | test | Q140 (content equality and order, borrowed operands, `Ord` needs `Eq`, temporaries; one test per clause) | `tests/prelude` | G00 | same |
| G06 | test | Q175 Q179 Q180 Q183 (insertion order, streaming `Hash`, prelude integer methods, `Weak`, float `max`/`min`) | `tests/prelude` | G00 | same |
| G07 | test | Q126 Q161 Q169 (error conversion, `or else`, assumed behaviours, `std/error` split) | `tests/errors` | G00 | same |
| G08 | test | Q127 Q129 Q165 Q166 (arena elements, owned and C strings, owned and GC allocation names) | `tests/errors` | G00 | same |
| G09 | test | Q53 Q55 Q56 Q59 (mutable globals, GC roots and owners, string lifetimes, disabling bounds checks) | `tests/memory` | G00 | same |
| G10 | test | Q58 Q130 Q131 Q157 Q186 (unsafe hygiene, interior-mutability cells, `setjmp`/`longjmp` and its precondition and unit) | `tests/unsafe` | G00 | same |
| G11 | test | Q57 Q62 Q125 Q142 Q150 (`Send`/`Sync`, concurrency lowering, results and `select`, task operations, `select` over OS handles) | `tests/concurrency` | G00 | same |
| G12 | test | Q132 Q144 Q170 Q182 (thread binding interface and ABI additions, module split of atomics, `Condvar` and `RwLock`) | `tests/concurrency` | G00 | same |
| G13 | test | Q89 Q90 Q92 Q151 Q178 (contract purity, termination, `sample(n)`, quantifiers, generated `Eq` proofs): all declared due M7, so audit only | `tests/proofs` | G00 | group rule (audit) |
| G14 | test | Q-P1 Q-P2 Q-P3 Q91 Q96 Q124 (propositions, equality, induction, loops in proofs, `judge` and static `requires`, borrow certificates): due M7, and `Q124 n/a` waived by M7 (spec M14); audit only | `tests/judge` | G00 | group rule (audit) |
| G15 | test | Q87 Q88 Q115 Q116 (Q87 and Q88 are due M7: audit; Q115 is due M10; Q116 is covered by `tests/docs/ok_q116_ecodes.sc` carrying `// q: Q116` alongside the `echeck` gate of Requirement 41 so M0's `qcheck.sh` sees it in a conformance area) | `tests/docs` | G00, E12 | group rule |
| G16 | test | Q171 (tiers, binding-backed items and summaries, `std/rw`, E214 at the use: one test per clause) | `tests/bindings` | G00 | same |
| G17 | test | Q172 Q176 (target C-library capabilities, math binding, platform hooks, floating-point flags; `bindings.md` ownership) | `tests/bindings` | G00 | same |
| G18 | test | Q101 Q128 Q141 Q158 Q177 (dynamic files, `Dyn` writes, raw strings and `json.lit`, target configuration and `safec test`, `IntoDyn`/`FromDyn`): audit which rows M10b-d already tag, top up the rest | `tests/dyn`, `tests/test_mode` | G00, M10b, M10c, M10d merged | group rule |
| G19 | test | Q187 Q189 Q193 Q194 (CORE-MATH binding `core-math`, compiler-provided toolchain copy, stale `.sci` versions, E214 library exemption, `sc_trap*` and the Q160 bounds message, CLI spellings, lint JSON, output channel, exit codes 0/1/2): top up rows no milestone declares | `tests/tooling` | G00 | group rule |
| G20 | test | Q188 Q190 Q191 Q192 Q195 (compile-time visibility and hidden exports, provisional codes, prelude laws in `laws.sc`, Index* E311, no `bool` ordering, E001/E017 split, drop-liveness, `unreachable_code`, BOM, `test` items, `diverges` E114, `$` E103): audit rows already due at M1-M5, top up the rest | `tests/decisions` | G00 | group rule |
| G21 | test | Q196 Q197 Q198 (`Dyn` 32-bit inline length, `get`/`insert_at` without `requires`, `json.lit` floats as text, the corrected `json_rpc.sc` and `map.sc`; atomic unions and lazy deadlines; `judge` discharge scope): audit Q197 (M9) and Q198 (M7), top up Q196 | `tests/dyn`, `tests/decisions` | G00, M10b | group rule |
| G22 | test | Q199 Q200 Q201 Q202 Q203 Q204 Q205 (adopted proposals: `typeof`, enum underlying types, `restrict`, `vec`/`mask`, FP relaxation, reservations and attributes, `Held`): due M3 (Q199 Q200 Q202), M5 (Q205), M6 (Q201-Q204); audit only | `tests/proposals` | G00 | group rule (audit) |
| G90 | review | `make -C compiler qcheck` over the whole table must exit 0 (parts 1 and 2 together); CREATE `compiler/docs/reviews/m10g-gaps.md` | G01-G22, M10f | file exists, qcheck exit 0 |
| G91 | review | Audit part-2 exemptions as in F91; CREATE `compiler/docs/reviews/m10g-exempt.md` | G01-G22 | file exists |
| G92 | review | Sample audit as in F92; CREATE `compiler/docs/reviews/m10g-sample.md` | G01-G22 | file exists |

Group check (script, run in E30): the 47 groups above contain 203 distinct ids.

---

### Stage M10h: examples and conformance gates

Entry: M10a-M10g merged. Pool 5. Batches: [scaffold] 2, [test] 16, [review] 4, [gate] 1 (H70), [gate-2] 1 (H71), [gate-3] 1 (H72), [gate-4] 1 (H73). Max width 16.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| H01 | scaffold | CREATE `tests/examples/README.md` (the D10 format), the directory tree mirroring `spec/examples` and `book/examples/ch-*`, empty `tests/examples/XFAIL` | E14 | `make -C compiler examples EX=none` |
| H02 | scaffold | CREATE `tests/examples/support/http_client.sc` (`post(url, body)` returning a canned reply and the `HttpErr` type, using only the prelude, `std/dyn` and `std/json`), `support/rt.c` (`print_i32`, the second foreign function of `print-types.sc`), `support/fixtures/` | - | `make -C compiler examples EX=none` |
| H10 | test | CREATE `tests/examples/spec/cat.expect` (with `needs:` as found), fixtures for the eight inputs of `experiments/prototype/tests/m3/run.sh`, comparison with `/bin/cat` | H01, H02 | `make -C compiler examples EX=spec/cat` |
| H11 | test | CREATE `tests/examples/spec/json_rpc.expect` (the corrected file of decision R5-6; two scenarios: success with canned `{"result":"pong","error":null}`, then a failure reply; `needs:` as found), `fixtures/config.json` | H01, H02 | `make -C compiler examples EX=spec/json_rpc` |
| H12 | test | CREATE `tests/examples/spec/map.expect` (`kind: compile`), `tensor.expect` (`kind: compile`, `needs:` for `std/slice` if its imports are missing; Q205), `print.expect`, `print-types.expect` (`kind: run`, with `support/rt.c`) | H01, H02 | `make -C compiler examples EX=spec/map,spec/tensor,spec/print,spec/print-types` |
| H13 | test | CREATE `tests/examples/book/ch-01/{hello,fahr,sum_slice}.expect` (`hello`: `hello, world` and exit 0) | H01 | `make -C compiler examples EX=book/ch-01` |
| H14 | test | CREATE `tests/examples/book/ch-02/{casts,zeroable}.expect` | H01 | `make -C compiler examples EX=book/ch-02` |
| H15 | test | CREATE `tests/examples/book/ch-03/{defer_loop,labelled_loop,match_patterns}.expect` | H01 | `make -C compiler examples EX=book/ch-03` |
| H16 | test | CREATE `tests/examples/book/ch-04/{closures,inference,methods}.expect` (`inference.sc` calls `add` at `i32` and at `f64`, exit 25) | H01 | `make -C compiler examples EX=book/ch-04` |
| H17 | test | CREATE `tests/examples/book/ch-05/{disjoint_borrows,lifetimes,own_and_unbox}.expect` | H01 | `make -C compiler examples EX=book/ch-05` |
| H18 | test | CREATE `tests/examples/book/ch-06/{arena,layout_union,tagged_union}.expect` | H01 | `make -C compiler examples EX=book/ch-06` |
| H19 | test | CREATE `tests/examples/book/ch-07/{err_from_defer,parse_port}.expect`, fixtures `in.txt` | H01 | `make -C compiler examples EX=book/ch-07` |
| H20 | test | CREATE `tests/examples/book/ch-08/{drop_guard,generic_stack,trait_objects}.expect` | H01 | `make -C compiler examples EX=book/ch-08` |
| H21 | test | CREATE `tests/examples/book/ch-09/{hygienic_macro,std_meta,when_config}.expect` (`hygienic_macro.sc` declares `print_i32` foreign: `support/rt.c`) | H01, H02 | `make -C compiler examples EX=book/ch-09` |
| H22 | test | CREATE `tests/examples/book/ch-10/{contracts,hypothesis,induction}.expect` (`flags: --require=tested`) | H01 | `make -C compiler examples EX=book/ch-10` |
| H23 | test | CREATE `tests/examples/book/ch-10.1/{01..06}.expect` | H01 | `make -C compiler examples EX=book/ch-10.1` |
| H24 | test | CREATE `tests/examples/book/ch-11/{actor_channel,scoped_sum}.expect` (`actor_channel.sc` as changed by M9 G0: exit 42; `scoped_sum`: 21; both on `single` and `posix`) | H01 | `make -C compiler examples EX=book/ch-11` |
| H25 | test | CREATE `tests/examples/book/ch-12/{c_ffi,dynamic_script,unsafe_mmio}.expect` (`c_ffi`: exit 42, `dynamic_script`: `{"total":45,"ok":true}`, `unsafe_mmio`: exit 42; `--gc-binding=boehm` for the dynamic one; `needs:` as found) | H01 | `make -C compiler examples EX=book/ch-12` |
| H40 | review | Independent re-derivation for `spec/*` and `ch-01..ch-03`: a worker who has not read the manifests reads source and chapter and writes `compiler/docs/reviews/m10h-a.md` with expected stdout/exit and `needs:` per example; diff against the manifests | H10-H15 | file exists |
| H41 | review | Same for `ch-04..ch-07` -> `m10h-b.md` | H16-H19 | file exists |
| H42 | review | Same for `ch-08..ch-10.1` -> `m10h-c.md` | H20-H23 | file exists |
| H43 | review | Same for `ch-11`, `ch-12` and the three `spec/` examples that need support files -> `m10h-d.md` | H11, H12, H21, H24, H25 | file exists |
| H70 | gate | Run `make -C compiler examples`; CREATE `compiler/docs/conformance.md` with one row per example (pass, XFAIL id, or deferred with its modules) and the open spec issues each depends on | H40-H43 | the file exists |
| H71 | gate-2 | Run `make -C compiler test qcheck STRICT=1 DUE=M10 examples echeck GATE=1`; CREATE `compiler/docs/m10-status.md` (counts, XFAIL lists, DEFERRED list, audited gaps from `m10-gaps.d/`, echeck result) | H70, F90, G90 | the file exists |
| H72 | gate-3 | EDIT `compiler/docs/m10-status.md`: for every `// xfail:` test and every entry of `tests/examples/XFAIL`, one line naming the owning milestone and the compiler file that must change; the orchestrator turns the lines into the fix batches of Requirement 34 | H71 | milestone closes when `make -C compiler test qcheck examples` exits 0 with empty `tests/examples/XFAIL`, or the remaining list is escalated |
| H73 | gate-4 | EDIT `compiler/docs/spec-issues.md` (M10's one designated edit): append the fragments of `compiler/docs/spec-issues.d/*.md` and M10's open questions under one M10 heading | H72 | the file contains the M10 heading |

### Totals

| Stage | Tasks | Max batch width |
|---|---|---|
| M10a | 31 | 15 |
| M10b | 22 | 11 |
| M10c | 29 | 15 |
| M10d | 24 | 10 |
| M10e | 14 | 7 |
| M10f | 29 | 25 |
| M10g | 26 | 22 |
| M10h | 26 | 16 |
| **Total** | **201** | **25** |

Recommended pools: 6 for M10a, M10d, M10f, M10g; 5 for M10b, M10c, M10h; 4 for M10e.

## Open questions

Each goes to `compiler/docs/spec-issues.md` (task H73). The reading M10 implements is given after the arrow.

1. **`ScDyn` size versus inline `str(static)`.** -> decided (R5-7): 16 bytes with a 32-bit static length, trap above 4 GiB; the spec pass records it in `spec/dyn.md`.
2. **`d.m(args)` always `dyn_invoke` (`dyn.md` §3 rule 3) versus the examples** that call `.as_i64()`, `.as_str()`, `.is_null()` on `Dyn` (`spec/examples/json_rpc.sc` lines 36, 45, 49, 50, 53; `book/examples/ch-12/dynamic_script.sc:18`). -> inherent `Dyn` method first, else `dyn_invoke`; test C46 shows a runtime method of the same name is not reached.
3. **Implicit unboxing.** Is `var x: i64 = d;` legal in a dynamic file, and for which `T`? -> implicit for `i64`, `f64`, `bool`, `str` only; any other `T` is E300.
4. **Trap position in the dynamic helpers.** -> internal `_at` forms with `ScLoc`, public signatures unchanged.
5. **Operators on `Dyn` not in the list** (`&&`, `||`, bitwise, shifts, `~`). -> E300; compound assignment is `d = dyn_op(d, e)`; `!d` is `!dyn_truthy(d)`.
6. **Codes without a catalogue entry** (unannotated `pub fn` in a dynamic file, `list`/`map` as identifier, non-constant `json.lit` argument, `--dynamic` flag). -> decided (R5-12, provisional): E311, E113, E601, usage error (exit 2).
7. **`E212` versus the grammar** (`test_item = "test" string_literal block`). -> decided (R1-D3): M1 parses any expression name, M2 reports E212/E213.
8. **`json_rpc.sc:45`** borrowed a temporary `Dyn`. -> decided (R5-6): the spec pass binds `const e = cfg["endpoint"];` first; H11 uses the corrected file.
9. **Host boundary traps** (`book/ch12-unsafe-ffi-and-dynamic.md:95` "script traps are caught cleanly at the host boundary" versus `language.md` §14.4). -> no catching, a trap aborts.
10. **`pub` functions of a dynamic unit with non-boxable types and the name table.** -> table includes functions whose parameters and result are `Dyn`/`bool`/`i64`/`f64`/`str`; others are listed in the build report.
11. **`std/test` implementation language.** `lib/test.md` §9 names `std/process`; M10 uses direct POSIX in libsafec C guarded by `SC_HAS_PROCESS`. Behaviour is as specified.
12. **`safec run`, the REPL and script mode** (`dyn.md` §3, Q101): not part of the parent plan; unimplemented.
13. **`unit-path` in test ids.** -> path as given on the command line without `.sc`.
14. **GC binding names.** -> resolved: M6's `safec_gc.h`.
15. **How a library function declares GC capability use** (Q171). -> resolved: M8's `gcuse.c` treats `ADF_GC_CARRYING` types (M3) and dynamic units as GC use; `std/dyn` needs no marking.
16. **`Dyn` passed by value to `extern "C"`.** -> by value; generated C never includes `<safec_dyn.h>`, the layout check ties the two (D2, B41).
17. **`DynMap` key-hash.** FNV-1a 64 over the key bytes, no seed (order is insertion order, Q175).
18. **Q116 as a row.** -> the `echeck` gate of Requirement 41 (tested or deferred with an owner).
19. **`json.lit` and compile-time floats.** Q46 keeps floats out of compile-time code, so `json.lit` passes non-integer numbers to run time as text (`Dyn.float_text`). The value is the same as `parse` gives (both use correctly rounded decimal conversion); the spec pass may want to say so in `lib/json.md` §6.3.
20. **Error position of `json.lit`.** E601 is reported at the call with the line and column inside the text in the message; a sub-span of a string literal would need a `meta` position API that the spec does not have.
21. **`Error(DynErr)` and `Error(JsonErr)`** need `std/error` and are the library plan's (R5-4); until then `DynErr`/`JsonErr` cannot be used with `?` into an `Error`-bounded result.
