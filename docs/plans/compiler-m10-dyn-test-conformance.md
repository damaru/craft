# PRD: SafeC compiler M10, dynamic files, `safec test`, Q-row conformance

Status: draft
Workspace: existing (`compiler/`, C11; M0 done, M1-M9 planned in parallel)
Parent: `docs/plans/safec-compiler.md` (milestone M10; Requirements 27, 28, 30; Requirement 4 for the Q-row index)
Depends on: `docs/plans/compiler-base.md` (M0); the M1-M9 plan files (`docs/plans/compiler-m1-*.md` ... `compiler-m9-*.md`, names fixed by their authors). Everything taken from them is listed under "Assumed from MK" in Interfaces.
Related: `spec/dyn.md`, `spec/lib/dyn.md`, `spec/lib/json.md`, `spec/lib/test.md`, `spec/lib/assert.md`, `spec/language.md` Annex A (Q1-Q186), `spec/modules-and-tooling.md` §5, `spec/bindings.md` §1.7, §4, `spec/examples/*.sc`, `book/examples/**`

## Problem

M10 closes the compiler. Four things are still missing after M9:

1. **Dynamic files do not exist.** `pragma(dynamic)` (`spec/dyn.md` §3, Q101) needs two things the compiler has never had: the `Dyn` value type with its C runtime (16-byte tagged union, insertion-ordered maps, exact `Int`/`Float` comparison, `<safec_dyn.h>` host API, `spec/dyn.md` §2, §4, `spec/lib/dyn.md` §6) and a front-end desugaring pass (default type `Dyn`, implicit boxing, `list[...]`/`map{...}`, dynamic operators, truthiness, method and property dispatch, nested-write rewrite, gradual typing, `spec/dyn.md` §3 rules 1-4). `std/json` (`spec/lib/json.md`) is the first real consumer, and `spec/examples/json_rpc.sc` and `book/examples/ch-12/dynamic_script.sc` cannot compile without it.
2. **`safec test` does not exist.** `test "name" { ... }` items parse but nothing collects, lowers or runs them. The runner (`spec/lib/test.md` §6.4-§6.5, Q158) needs test mode in the configuration, a generated driver, per-test child processes with a record pipe, timeouts, TAP output, an in-process fallback with "not run" reporting, and `std/test` and `std/assert`.
3. **Annex A is untested.** Annex A has 184 rows (Q1-Q13, Q18-Q158, Q160-Q186, Q-P1..Q-P3; Q14-Q17 and Q159 do not exist). Parent Requirement 4 says every row with an observable effect has a test naming it, and nothing checks that. There is no `make qcheck`, no row index and no list of rows exempt as non-observable.
4. **The examples have never been run.** `spec/examples/` (5 files) and `book/examples/` (39 files in 13 directories) carry no machine-readable expected output. Their chapters state almost none (`book/ch01-introduction.md:7` "prints a line and exits with status 0" is the only explicit one). Most examples report through the exit status of `main` (for example `ch-12/unsafe_mmio.sc` returns 42). Requirement 30 needs those expectations written down, an oracle checked by a second reader, and a runner.

## Goal

At the end of M10:

- `safec compile`/`build` accept dynamic files and produce C99 that runs under ASan/UBSan with `--gc-binding=boehm`; with `--gc-binding=none` the first use of `Dyn` or a dynamic file is E214 (Q158, Q171).
- `safec test [UNIT...] [--filter=SUBSTR] [--list] [--no-isolate] [--test-timeout=MS] [--test-seed=N]` works as `spec/lib/test.md` §6.3-§6.5 specifies, and reports pass, fail, crash and not-run.
- `make -C compiler qcheck` exits 0: every Annex A row is either named by a test (`// q: Qnnn`) or waived in a `tests/qrows.d/m10-<group>.txt` file (M0's waiver line format) with a one-line reason of why it has no observable effect. `qcheck` is M0's (`tests/qcheck.sh`); M10 adds no second implementation.
- `make -C compiler examples` compiles and runs all 44 example files against `tests/examples/**/*.expect` and passes. Requirement 30 holds.

## Non-goals

- **No `safec run`, REPL or interpreter.** `spec/dyn.md` §3 mentions the REPL and `safec run` treating a pragma-less script as dynamic; neither command is in the parent plan (Goal lists compile/build/test/--judge). The Dyn runtime is the compiled one only. See Open question 12.
- **No NaN-boxed `Dyn`.** The 16-byte tagged layout is the only one (`dyn.md` §2.1 allows either).
- **No thread-aware GC for `Dyn`.** `Dyn` stays neither `Send` nor `Sync` (`lib/dyn.md` §3, L-dyn-8).
- **No parallel test execution, fixtures, mocking, output capture, `--deep`** (`lib/test.md` §1, L-test-7, L-test-8).
- **No stdlib beyond what M10 needs to own.** M10 writes `std/dyn.sc`, `std/json.sc`, `std/test.sc`, `std/assert.sc` (the four modules whose behaviour M10 defines). Every other `std/*` module the examples import is "assumed from the library plan" (Interfaces).
- **No E-code coverage gate.** `make echeck` only reports `E` codes of `language.md` §15.2 with no `err_` test; it never fails the build (Q116 is a row of the Q-row work, the gate is Q rows only).
- **No spec edits.** Gaps go to `compiler/docs/spec-issues.md`; examples in `spec/` and `book/` are not edited, support files live in `compiler/tests/examples/support/`.

## Requirements

Numbered, each checkable with yes/no.

### Dyn C runtime (stage M10a)

1. `sizeof(ScDyn) == 16`, and a zeroed `ScDyn` has tag `SC_DYN_NULL` (`dyn.md` §2.1, `lib/dyn.md` §3 table row Zeroable). Tag order is `Null, Bool, Int, Float, Str, List, Map, Fn, Host` with `Null == 0` (`lib/dyn.md` §3).
2. Construction, inspection and extraction behave as `lib/dyn.md` §6.1-§6.2: `as_*` and `to_f64` trap on a tag mismatch with a message naming the expected and the found tag (§5); `try_*` return failure instead; `as_f64` of an `Int` traps; `to_f64` widens both. `str_copy` copies bytes; a `str(static)` boxes without allocation.
3. `DynMap` keeps insertion order: `keys`, iteration and JSON output follow first-set order, replacing a value keeps the position, `remove` keeps the order of the rest (`dyn.md` §2.2, Q175, `lib/dyn.md` §6.4). Keys are `Str` only: `set` with another tag traps (L-dyn-2). Expected O(1) lookup (10 000-key test).
4. `DynList`/`DynMap`/`DynFn`/`HostObj` handles are shared: mutation through one copy is visible through all (`lib/dyn.md` §5). `insert_at(i, v)` with `i > len` traps (its `requires`), `remove` on a list shifts, on a map keeps order, `at` returns "absent" instead of trapping.
5. `deep_eq` follows `lib/dyn.md` §6.5: different tags unequal except `Int`/`Float`, which compare by exact mathematical value (`Int(9007199254740993)` is not equal to `Float(9007199254740992.0)`; NaN, infinities and non-integral floats equal no `Int`); `Float`/`Float` is IEEE `==`; maps compare as sets of pairs regardless of order; `Fn`/`Host` by identity; nesting deeper than 1024 traps with `cyclic structure`. `lt`/`le` order two numbers (exact across `Int`/`Float`) or two strings byte-wise, other tags trap naming both tags (§6.8, L-dyn-7).
6. Arithmetic follows `lib/dyn.md` §6.8: `Int op Int` wraps like `i64`, `/` and `%` by zero trap, `Int op Float` promotes to `f64`, `Str + Str` concatenates into a new GC string, anything else traps naming both tags. `truthy` is false exactly for `Null` and `Bool(false)`.
7. Iteration follows `lib/dyn.md` §6.6: list iterators re-read the length each step, map iterators snapshot the keys at `iter`, string iterators yield bytes as `Int`, other tags trap naming the tag; mutation never traps.
8. `<safec_dyn.h>` provides exactly the host API of `dyn.md` §4 (`sc_vm_new`, `sc_vm_free`, `sc_dyn_int`, `sc_dyn_float`, `sc_dyn_str`, `sc_dyn_map`, `sc_dyn_list`, `sc_dyn_host`, `sc_vm_call`); `sc_vm_call` finds a function in the name tables registered by dynamic units and traps on an unknown name. A host finalizer is recorded and never run synchronously by the runtime (`dyn.md` §4).
9. All runtime C is C99 (`-std=c99 -Wall -Wextra -pedantic -Werror`), one function per object file (`bindings.md` §1.6), and the C unit tests are clean under ASan and UBSan. Allocation goes through the GC binding's collected allocation (`bindings.md` §4.2); tests use a shim.
10. `sc_json_parse` implements `lib/json.md` §5-§6.1: RFC 8259 grammar, no BOM skipping (`UnexpectedChar` at offset 0), surrogate pairs combined and lone surrogates `BadSurrogate`, raw bytes UTF-8-validated (`BadUtf8`), depth limit (`max_depth == 0` means 1, `TooDeep`), integers outside `i64` become `Float` or `BadNumber` by `int_overflow`, a number that overflows to infinity is `BadNumber`, duplicate keys keep the last value at the first position, empty input is `UnexpectedEof`, trailing data is `TrailingData`. Errors carry 0-based `offset` and 1-based byte `line`/`col`. It never traps on malformed input.
11. `sc_json_write` implements `lib/json.md` §6.2: compact and pretty (`indent` spaces, `": "` after keys, `[]`/`{}` for empty, no trailing newline); `Int` in decimal; `Float` as the shortest decimal that parses back to the same `f64`, fixed notation for `1e-6 <= |x| < 1e21`, lowercase exponent form without `+` or leading zeros outside it, `.0` appended to integral values, `-0.0` prints `-0.0`, locale independent; non-finite `Float`, `Fn`, `Host` give `NotSerializable`; a list or map that contains itself on the current path gives `Cycle`; strings use the JSON escapes with `\u00XX` below 0x20 and `\ufffd` for invalid UTF-8; members in `DynMap` order.

### `std/dyn`, `std/json`, `json.lit` (stage M10b)

12. `compiler/std/dyn.sc` declares every `pub` name of `lib/dyn.md` §3-§6 with the signatures written there, the satisfactions of §4 (`IntoDyn` for `bool`, `i64`, `f64`, `str(static)`, `gc(DynList)`, `gc(DynMap)`, `gc(DynFn)`, `gc(HostObj)`; `FromDyn` for `bool`, `i64`, `u64`, `f64`; `Error(DynErr)`; `Index`/`IndexSet`/`IntoIter`/`Iterator`/`PartialEq` for `Dyn`) and no `IndexMut`, `Eq`, `Ord`, `Hash` for `Dyn`. `DynErrKind` is `pragma(non_exhaustive)`: a `match` on it outside the unit without `default` is E322 (Q173).
13. Static-file misuse gives the stated codes: `Dyn.from(x)` for a type without `IntoDyn` is E505 (Q177); `d[k][j] = v` is E505 and `var inner = d[k]; inner[j] = v;` works and is visible through `d` (`dyn.md` §2.3 Nested writes, Q128); a `Dyn` in an arena is E013; `^d` on a `gc` object is E001 (`lib/dyn.md` §7); `Dyn`, `gc(...)` or a dynamic file with `--gc-binding=none` (the default, Q158) is E214 at the first use, never at the import (Q171).
14. `compiler/std/json.sc` declares `lib/json.md` §3, §4, §6 (`parse`, `parse_str`, `parse_with`, `default_opts`, `stringify`, `stringify_pretty`, `try_stringify`, `write_into`, `JsonErr`, `ParseOpts`, `IntOverflow`, `@lit`); `JsonErr` satisfies `Error` with the fixed messages.
15. `json.lit(text)` takes a compile-time `str` (raw string or not), parses it itself, and expands to a block of `Dyn.map()`/`Dyn.list()`/`Dyn.from`/`Dyn.str_copy` calls in source order (`lib/json.md` §6.3, `dyn.md` §5, Q141). It works in static files, has no splice of caller names (hygienic temporaries), reads an integer literal that fits `i64` as `Int` and any other number as `Float`. Invalid JSON is E601 at the exact position inside the string; fuel exhaustion is E600; a non-constant argument is an error at the call. The compile-time parser and the runtime parser agree on accept/reject for a shared corpus.

### Dynamic files (stage M10c)

16. A file is dynamic iff its first item is `pragma(dynamic);`; there is no flag (Q101). `pragma(dynamic)` not first is E205, given twice E207 (`language.md` §15.2). A static file is untouched by other files being dynamic: `list` and `map` stay identifiers in it, bare `[..]` and `{..}` never form `Dyn` literals anywhere. In a dynamic file `list`/`map` as identifiers is E113.
17. Rule 1 (`dyn.md` §3): an unannotated parameter, return type, `var` or `const` of a dynamic file has type `Dyn`; an annotated binding stays native and takes part in Steps 4-5 unchanged. A `pub fn` of a dynamic file with an omitted parameter or result type is an error (`type-inference.md` §2; code: Open question 6).
18. Rule 2: literals in `Dyn` positions lower to `Dyn.from(...)` (`Int` for integers, `Float` for floats, `Str` for strings, `Bool`, `Null` for `null`); `list[e1, ...]` and `map{k: v, ...}` lower to `Dyn.list()`/`Dyn.map()` followed by one `push`/`set` per element in source order, keys boxed to `Dyn`, trailing commas and empty forms allowed. Evaluation order of the elements is source order.
19. Rule 3: with a `Dyn` operand, `+ - * / %`, `== < <=` lower to the `dyn_*` helpers, `!=` to the negation of `dyn_eq`, `>` and `>=` to `dyn_lt`/`dyn_le` with swapped operands **after** both operands are evaluated left to right into temporaries (Q81), `!d` to `!dyn_truthy(d)`, `if`/`while` conditions of type `Dyn` use `dyn_truthy`, compound assignment `d op= e` is `d = dyn_op(d, e)`. `d.m(args)` calls the inherent `Dyn.m` when it exists (`as_i64`, `is_null`, `len`, ...) and otherwise `dyn_invoke(d, "m", args)`; `d.name` without a call is `dyn_get_prop(d, "name")`; `for x in d` uses the `IntoIter` satisfaction; `d[k][j] = v` and `d[k][j] += v` bind each intermediate handle to a fresh `var` first (`dyn.md` §3 rule 3, Q128). In a static file a `Dyn` condition is E300 (Q128).
20. Rule 4: crossing from a static `T` to `Dyn` inserts `Dyn.from(x)` (`Dyn.str_copy(x)` for a non-literal `str(a)`); a `T` without `IntoDyn` is E505; crossing from `Dyn` to `i64`, `f64`, `bool` or `str` inserts the checked `as_T` (Open question 3).
21. Run-time traps raised by the dynamic operator helpers in a dynamic file name both tags and the source position of the operator (`dyn.md` §3 rule 3, Q153 column unit).
22. Every dynamic unit emits the table of its `pub` functions that `sc_vm_call` searches (`dyn.md` §5): one entry per function whose parameter and result types are all `Dyn`, `bool`, `i64`, `f64` or `str` (with a trampoline that unboxes and boxes with checked conversions); a function with other types is left out and named in the build report. `sc_program_init` registers every dynamic unit. The build report lists every dynamic unit (`dyn.md` §5).

### `safec test` (stage M10d)

23. `test "name" { ... }` items are compiled only in test mode, a field of the configuration whose hash is part of the interface (`modules-and-tooling.md` §5, Q158, `lib/test.md` §3 rule 4). A normal build skips the item after grammar checking (a type error inside it is not reported) and never records it in the `.sci`. A test build's interface differs from a normal build's.
24. E211 (duplicate name in one unit, reported at the second), E212 (name not a string literal), E213 (not at item level) are reported with their spans (`language.md` §15.2, `lib/test.md` §3 rule 3).
25. Each test lowers to a `static void` C function and a `ScTestCase { name, file, line, run }` entry in source order; the compiler emits a driver `main` calling `sc_test_run_all`; the unit's own `main` is compiled but not called; tests of imported units are not run (`lib/test.md` §6.5).
26. Where `SC_HAS_PROCESS` (Q158), each test runs in its own child (re-exec of the test binary with `--sc-run-test=ID`, record pipe, no `setjmp`/`longjmp`); the parent reports **pass**, **fail** (recorded failures, or a trap with its message and location) or **crash** (killed by another signal, or by `--test-timeout=MS`). `--test-timeout=0` and `Some(0)` are usage errors. `--no-isolate` or no process support runs all tests in one process: `# running: NAME` is written and flushed before each test, non-fatal failures are reported in place, a trap ends the run, and the tests after it are reported `not ok N - name # NOT RUN` (`lib/test.md` §6.2, §6.4).
27. Output is TAP exactly as `lib/test.md` §6.2: `TAP version 13`, `1..N`, one `ok`/`not ok` record per test with `#` lines for each recorded failure (file and line of the assertion call site, Q153), `# SKIP reason`, and the last line `# passed P, failed F, crashed C, skipped S, not run R`.
28. Exit status is 0 when every selected test passed or was skipped, 1 when any failed, crashed or was not run, 2 for input errors (unknown option, a unit that does not compile, `--filter` selecting no test, `--test-timeout=0`) (`rules.md` D.2, `lib/test.md` §6.5). Ids are `unit-path::name`; `--filter` is a substring of the id.
29. `compiler/std/test.sc` provides `lib/test.md` §4 and §6 (`TestCase`, `RunOpts`, `Outcome`, `Failure`, the `expect*` family returning `bool`, the fatal `require*` family, `fail`, `skip`, `check_at`, `check_eq_at`, `check_ne_at`, `report`, `run_all`, `default_opts`, `seed`). A failed `expect*` never skips owners or `defer` of the body. A failed check reports the call site of the macro, not a line of `std/test` (Q153, L-test-5).
30. `compiler/std/assert.sc` provides `lib/assert.md` (`assert`, `assert_msg`, `assert_eq`, `assert_ne`, `debug_assert*`, `fail_eq`, `fail_ne`, `DEBUG_ASSERTIONS`): operands evaluated once left to right, the Q160 message layout (`assertion failed: TEXT`, `  left: A`, ` right: B`), `debug_assert*` operands not evaluated when `DEBUG` is false, E300/E310/E512/E505 for misuse.

### Q-row coverage (stages M10e, M10f, M10g)

31. The row universe (184 ids) is read from `spec/language.md` by M0's `qcheck`. M10 adds `make qrows-sync` only as a drift report: it compares the ids M0's `qcheck` reports with `tests/qrows-m10/areas.txt` (not under `tests/qrows.d/`, which holds only waiver files) (the 43 group lists) and exits 1 when a row is in no group or in two.
32. A test names the rows it checks with header lines `// q: Q12 Q50` (M0's tag). M0's `make -C compiler qcheck` reads the tags of every test and the waiver files `tests/qrows.d/*.txt`; with `STRICT=1 DUE=M10` it exits 1 listing every row that is neither tagged nor waived. Each M10 group writes its waivers only to its own `tests/qrows.d/m10-<group>.txt` (M0 line format, reason of at most 100 characters). Restricting the check to some rows uses M0's `qcheck` options; if M0 has no row filter, the group task greps `make qindex` output for its rows (`tests/tools/qrows_of.sh`, E11).
33. Every one of the 184 rows is tagged by at least one test or waived with a reason in a `tests/qrows.d/` file. A row may be exempt only if it has no run-time, layout or diagnostic effect (rows of pure documentation structure, for example Q87, Q88, Q115); a reviewer confirms each exemption (tasks F91, G91).
34. A test that finds a compiler bug is kept and marked with M0's `// xfail: <bug or spec-issue id>` directive in its own header; M0's `tests/run.sh` reports it as XFAIL and fails on an unexpected pass (XPASS). Q-row tasks never edit `compiler/src/`. `grep -rl '// xfail:' tests/` is the input of the fix batches. (The examples runner, which is M10's own, keeps a `tests/examples/XFAIL` list.)

### Examples and conformance (stage M10h)

35. Every file of `spec/examples/` (5) and `book/examples/` (39) has a manifest `tests/examples/<same relative path>.expect` giving either `run` (expected stdout, exit status, optional stdin, args, files, extra C, support units) or `error: Ennn line N`, or `compile` (a unit without `main`, `spec/examples/map.sc`).
36. Support files an example needs but the spec does not ship live in `tests/examples/support/`: the `http_client.sc` stub that `json_rpc.sc` includes (`spec/examples/json_rpc.sc` lines 6-11), the host C runtime that provides `print_i32` and the second foreign function of `print-types.sc` (`print.sc:12`, `print-types.sc:4-5`), fixtures `config.json`, `in.txt`.
37. Each manifest was derived by one worker and re-derived independently by a second worker who did not see the first (the [review] batch); differences are resolved before the gate counts the example.
38. `make -C compiler examples` compiles each example (`safec compile`/`build`), runs it under ASan/UBSan, and compares stdout and exit status. The final run has an empty examples `XFAIL`. This is parent Requirement 30.
39. `spec/examples/cat.sc` passes the eight `experiments/prototype/tests/m3` inputs against `/bin/cat` (parent Requirement 29, rechecked here), `json_rpc.sc` runs against the stub with a canned reply, `map.sc` compiles as a unit.

### Every stage

40. Each stage ends with `make -C compiler test` green, ASan/UBSan clean, and no new warning under `-Wall -Wextra -Wpedantic -Werror` (parent Requirement 1). Test files that are known failures carry `// xfail:` (examples: `tests/examples/XFAIL`), never deleted or weakened.

## Design / Approach

### D1. Layering

```
 compiler/runtime/dyn/   C99, one function per file, scd_* internal API + sc_dyn_*/sc_vm_* host API   (M10a)
 compiler/runtime/json/  C99 parser/writer over ScDyn                                                   (M10a)
 compiler/std/dyn.sc     SafeC declarations: opaque Dyn + extern "C" scd_* + satisfactions              (M10b)
 compiler/std/json.sc    SafeC declarations over sc_json_*; @lit intrinsic -> src/ct/jsonlit_*.c        (M10b)
 compiler/src/dyn/       dynamic-file desugaring: AST rule 1, typer hooks (rules 2-4), name table       (M10c)
 compiler/runtime/test/  runner (record, TAP, isolation, in-process, trap hook)                          (M10d)
 compiler/src/testmode/  collect + lower test items                                                      (M10d)
 compiler/std/test.sc, std/assert.sc                                                                     (M10d)
```

The runtime has no dependency on the compiler and the compiler none on the runtime: the two meet in the generated C and in `std/*.sc` `extern "C"` declarations. That is what lets stage M10a start before M2.

### D2. `ScDyn` layout (resolves a spec tension, Open question 1)

`dyn.md` §2.1 says "16-byte tagged union" and a `Str` variant "inline slice header for `str(static)`". A tag plus a `ptr,len` header is 24 bytes. The plan keeps 16 bytes and the no-allocation promise (`lib/dyn.md` §6.1 "performs no allocation for ... `str(static)`") with:

```c
typedef struct ScDyn {
    uint8_t  tag;      /* ScDynTag, Null == 0                          */
    uint8_t  flags;    /* SC_DYN_STATIC_STR: as.sp/slen, else as.gc -> ScDynStr */
    uint16_t pad;      /* zero                                          */
    uint32_t slen;     /* byte length of a static string                */
    union { int64_t i; double f; const uint8_t *sp; void *gc; } as;
} ScDyn;
```

A static string longer than 2^32-1 bytes traps at boxing ("string too long"). `Bool` stores 0/1 in `as.i`. The all-zero value is `Null` (`Zeroable`). `std/dyn.sc` declares `pub struct Dyn` with the same field layout so the compiler lowers it as an ordinary struct; a `sc_layout_chk` (Q158) ties it to `sizeof(ScDyn)`. Passing it by value to `extern "C"` functions is ABI-compatible on x86-64 SysV and aarch64 (both eightbytes are INTEGER class). The host API of `dyn.md` §4 takes and returns `ScDyn` by value.

### D3. Internal API versus host API

Internal runtime functions (called by generated C and by `std/dyn.sc`) have the prefix `scd_`; the host functions fixed by `dyn.md` §4 keep their `sc_dyn_*`/`sc_vm_*` names and are thin wrappers (`sc_dyn_list(vm)` calls `scd_list()`). Every operation that can trap takes an optional `const ScLoc *at`; plain `Dyn` API functions pass NULL, the desugared dynamic-file operators pass the operator's position, which is how requirement 21 gets the span without changing the public signatures of `lib/dyn.md` §6.8 (Open question 4). The trap goes through `sc_platform_trap`/`sc_platform_abort` (`bindings.md` §6.1) with the Q160 message shape, so no drop or `defer` runs.

### D4. Dynamic-file desugaring: what is syntactic and what needs types

`dyn.md` §3 says the desugaring runs between Step 3 and Step 4, but rules 2-4 depend on operand types ("where either operand has type `Dyn`"). Options considered:

- **A. Purely syntactic pass before typing.** Rule 1 and list/map literals fit. Operators cannot: `i64 + i64` in a dynamic file must stay native (rule 4, `book/examples/ch-12/dynamic_script.sc:19` `total += ...` with `total: i64`).
- **B. Typed-HIR rewrite after a lenient typing run.** The typer would have to accept `Dyn + i64` and `1` against expected `Dyn`, which is a mode of the typer in any case.
- **C. Syntactic pass for rule 1 and a hook table the typer calls for rules 2-4 (chosen).** `src/dyn/dyn.h` owns a `DynRules` table of pure functions: each takes the already-typed operand HIR plus types and returns replacement HIR or "no change". The typer calls them only when `unit->dynamic`. The typer keeps owning inference and expected-type propagation; M10 owns the meaning of the four rules. M3 already calls its `DynHooks` at seven points (M3 Requirement 43); task C20 adapts `DynRules` to them through `tc_set_dyn_hooks`, so no M3 file is edited.

Recommendation: **C**. It keeps the rewrite local to one directory, keeps static files untouched (no `if dynamic` inside the typer beyond the call sites), and is testable as pure functions.

Decisions the plan fixes (each is a spec reading, listed in Open questions):
- `d.m(args)` resolves an inherent `Dyn.m` first (static call), else `dyn_invoke`. The examples call `.as_i64()`, `.as_str()` and `.is_null()` on `Dyn` in dynamic files (`json_rpc.sc:38,45,53,58`, `dynamic_script.sc:18`), none of which is among the built-in method names of `lib/dyn.md` §6.3, so the literal reading ("always `dyn_invoke`") would trap `no method` on every example.
- Comparison swaps never swap evaluation order: `a > b` becomes `{ t1 = a; t2 = b; dyn_lt(t2, t1) }` (Q81). `a >= b` is `dyn_le(b, a)`, not `!dyn_lt(a, b)`, which differs for NaN.
- `&&`/`||` on `Dyn`, shifts and bitwise operators on `Dyn` are not in the spec's operator list: E300 (Open question 5).

### D5. Per-unit name table and host calls

For every dynamic unit the emitter appends `static const ScDynEntry <unit>_dyn_tab[]` with `{ "name", argc, trampoline }` and a `ScDynUnit` descriptor; `sc_program_init` (generated by the link step, `bindings.md` §1.7) calls `sc_dyn_register_unit` for each. Trampolines unbox each argument with the checked `scd_as_*` and box the result. `sc_vm_call(vm, "f", args, argc)` looks the name up, checks arity (traps on mismatch) and calls. The runtime does not catch traps: a trap is `abort` (`language.md` §14.4); `book/ch12-unsafe-ffi-and-dynamic.md:95` ("script traps are caught cleanly at the host boundary") contradicts that and is logged (Open question 9).

### D6. `json.lit` as an intrinsic

`std/json.sc` declares `pub fn @lit(text: str) -> expr;` as an intrinsic (Q147, E116 allows it in a compiler-provided unit). The implementation is `src/ct/jsonlit_*.c`: a small JSON parser that produces a tree with byte positions, and an emitter that renders the expansion as SafeC source text which M2's splice engine parses and hygienises (`ct_splice_source`, assumed from M2). This keeps M10 independent of the HIR constructors. The parser is a second implementation of the runtime parser's grammar; a shared corpus in `tests/json/corpus/` (accept/reject and error kind) is run through both (task B40) so they cannot drift.

### D7. Test runner in C, `std/test` as a thin SafeC layer

`lib/test.md` §9 describes the runner as SafeC over `std/process`. M10 implements it in libsafec C (`runtime/test/`, POSIX `fork`/`execv`/`pipe`/`poll`/`waitpid`, guarded by `SC_HAS_PROCESS` from `safec_os.h`) and `std/test.sc` declares `run_all`, `report`, `seed` and the failure recording over `extern "C"`. Reasons: the isolation path must work when `std/process` is not yet written (library plan), it needs `fork`/`exec`/`poll`, which `std/process` does not expose (`Command.status`/`output` only), and a C runner can override the trap hook (below) by link order. `report` and the assertion macros stay SafeC, as the spec shows. The behaviour is the spec's; only the implementation language differs (Open question 11).

How a trap becomes a "fail with message" and not a "crash": the runner object `test_trap.o` defines `sc_platform_trap` and `sc_platform_abort` (`bindings.md` §6.1). libsafec is one function per object, so the archive member for the default hook is never pulled. In a child the hook writes a `T` record (message) to the record pipe, then aborts; the parent sees SIGABRT plus a `T` record and reports Failed with the message. Any other signal, or SIGABRT without a record, or a timeout kill, is Crashed. In-process mode, the same hook prints the failing test's record, then `not ok N - name # NOT RUN` for each later test and the summary line, flushes, and aborts.

Record channel: a per-process fixed-capacity buffer (`lib/test.md` §6.4 item 1), serialised as text lines `F file line col msg`, `S reason`, `T msg` on the pipe when the test ends (or at trap time). A failure raised from a task thread appends to the same record under the thread binding's lock (assumed from M9; under the `single` binding no lock).

### D8. Test mode in the compiler

Test mode is `Config.test_mode` (assumed from M6's `driver/config.c`; hashed like every other field, so `.sci` staleness works, Q158). In test mode the root unit is compiled as: all items, plus `test` bodies each lowered to `static void sc_test_N(void)`, plus `const ScTestCase sc_test_table[]`, plus `int main(...)` that calls `sc_program_init` then `sc_test_run_all`. The unit's own `main` is emitted under the name `sc_unit_main` and never called. In a normal build `test` items are dropped after the parser (they are checked only by the grammar). Collection (`src/testmode/collect.c`) reports E211-E213 in both modes, because they are structural.

### D9. Q-row coverage design

The widest work. Rules:

- **Tag, not index file.** A hand-edited `tests/qrows.txt` would be a merge conflict for 43 parallel tasks. Tests carry `// q: Qnnn ...`; M0's `qcheck`/`qindex` build the index; waivers go in one file per group under `tests/qrows.d/` (M0's convention for parallel milestones).
- **One task = one area group** of at most seven rows (five on average), each group writing only files with its own row numbers in the name: `tests/<area>/ok_q020_<slug>.sc`, `err_q020_...`, `trap_q020_...`. Two tasks never write the same file, and an area directory is shared safely.
- **Each task first asks what is already covered** (`make qcheck ROWS="..."`; M1-M9 tag their own tests), writes tests only for the uncovered rows, and decides per row: tested, or exempt with a reason. Waived rows go in the task's own file `tests/qrows.d/m10-<group>.txt`.
- **The row text is the oracle.** Each test quotes the row's decision in a comment and uses the example the spec section gives. A row with several clauses (for example Q140, Q171, Q172, Q158) gets several tests, one per clause.
- **Findings do not block.** The compiler is not edited by these tasks. A failing test is marked `// xfail: bug:<group>-<n>` in its own header, a spec question goes in `compiler/docs/spec-issues.md` by appending one line under the task's own heading file `compiler/docs/spec-issues.d/<group>.md` (merged into `spec-issues.md` by the orchestrator at the barrier, to avoid a shared file).
- **The group list is fixed here** (below) and checked by script: it covers each of the 184 rows exactly once.

### D10. Examples design

`.expect` format (one file per example, plain `key: value` lines, multi-line values indented):

```
kind: run                 # run | compile | error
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

Because the examples state almost nothing, the worker derives each expectation by reading the program, and a second worker, given only the source and the chapter text, derives it again; the orchestrator compares (requirement 37). Where the source contains a spec problem the example cannot run as written (below), the manifest says `kind: error` with the code the compiler must produce if the spec reading is final, and an Open question tracks it.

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
```

**`compiler/runtime/dyn/dynint.h`** (private): `ScDynStr { size_t len; uint8_t bytes[]; }`, `ScDynList { size_t len, cap; ScDyn *items; }`, `ScDynEntry2 { ScDyn key, val; uint8_t live; }`, `ScDynMap { size_t len, used, cap; ScDynEntry2 *ents; uint32_t *index; size_t icap; }`, `ScDynFnObj { ScDynCFn fn; void *env; const char *name; }`, `ScDynHostObj { void *p; const ScHostVtable *vt; }`; `void *scd_alloc(size_t)` (GC collected allocation, zeroed, aborts on failure); `void scd_trap(const ScLoc *at, const char *fmt, ...)` (noreturn); the map-core and list-core functions (`scdl_*`, `scdm_*`) the other files call.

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

**`compiler/src/dyn/dyn.h`**:

```c
typedef struct DynCtx DynCtx;                    /* per-unit: interner, arena, diags, names */
bool  dyn_unit_is_dynamic(const Ast *ast);       /* first item is pragma(dynamic) */
Ast  *dyn_desugar_syntax(DynCtx *c, const Ast *in);              /* rule 1: default types; checks pub fn */
void  dyn_gate(DynCtx *c, const Config *cfg);                    /* E214 at first use with --gc-binding=none */
typedef struct DynRules {                         /* M10's rule functions; NULL result = no change.
                                                     dyn_install (C20) adapts them to M3's DynHooks
                                                     (typer.h: binary unary call method index field coerce):
                                                     binop->binary, unop->unary, method->method, prop->field,
                                                     coerce/cond (want = bool)->coerce; list_lit/map_lit are
                                                     HK_EXT_BASE kinds via tc_register_ext; nested_write is
                                                     handled by the rule-1 syntactic pass (dyn_set_path call) */
    HirExpr *(*coerce)(DynCtx *, HirExpr *e, Type *have, Type *want);       /* T <-> Dyn, literals */
    HirExpr *(*list_lit)(DynCtx *, Span, HirExpr **elems, size_t n);
    HirExpr *(*map_lit)(DynCtx *, Span, HirExpr **keys, HirExpr **vals, size_t n);
    HirExpr *(*binop)(DynCtx *, Span, int op, HirExpr *l, HirExpr *r);      /* also compound assign */
    HirExpr *(*unop)(DynCtx *, Span, int op, HirExpr *x);
    HirExpr *(*cond)(DynCtx *, HirExpr *c);                                 /* if/while truthiness */
    HirExpr *(*method)(DynCtx *, Span, HirExpr *recv, Sym name, HirExpr **args, size_t n);
    HirExpr *(*prop)(DynCtx *, Span, HirExpr *recv, Sym name);
    HirStmt *(*nested_write)(DynCtx *, Span, HirExpr *lhs, int op, HirExpr *rhs); /* d[k][j] = v */
} DynRules;
extern const DynRules dyn_rules;
void dyn_install(struct Tc *tc);                   /* C20: fills M3's DynHooks, tc_set_dyn_hooks */
void dyn_emit_name_table(const Unit *u, CWriter *cw);             /* ScDynEntry table + trampolines */
void dyn_report_units(const Program *p, Report *r);               /* build report lists dynamic units */
```

(`Ast`, `Hir*`, `Type`, `Span`, `Unit`, `CWriter`, `Config`, `Report`, `Program` are names assumed from M1/M2/M3/M6/M8; task C01 replaces them by the real names found in the merged tree and records them in a comment block at the top of `dyn.h`.)

**`compiler/src/dyn/names.h`**: `Sym` constants interned once per `DynCtx` for `Dyn`, `from`, `str_copy`, `list`, `map`, `push`, `set`, `null`, `as_bool/i64/f64/str`, `dyn_add dyn_sub dyn_mul dyn_div dyn_rem dyn_neg dyn_eq dyn_lt dyn_le dyn_truthy dyn_invoke dyn_get_prop` and their `_at` forms.

**`compiler/src/testmode/testmode.h`**:

```c
typedef struct TestItem { Sym name; Span span; const Node *body; } TestItem;
size_t testmode_collect(const Ast *unit, Diags *d, TestItem **items);   /* E211 E212 E213; items in source order */
void   testmode_lower(const Unit *u, const TestItem *items, size_t n, bool test_mode, CWriter *cw);
/* test mode: tests + table + driver main, unit main emitted as sc_unit_main; normal mode: nothing */
```

**`compiler/src/ct/jsonlit.h`**:

```c
typedef struct JNode JNode;                                   /* kind, i64/double/str, children, byte span */
JNode *jsonlit_parse(Arena *a, const char *text, size_t n, size_t *err_off, const char **err_msg);
char  *jsonlit_emit(Arena *a, const JNode *root, Sym (*gensym)(void *ctx), void *ctx); /* SafeC expression source */
int    jsonlit_intrinsic(CtCtx *c, const CtValue *args, size_t nargs, CtValue *result); /* registered as std/json::lit */
```

**New SafeC units** (compiler-provided, in `compiler/std/`): `dyn.sc`, `json.sc`, `test.sc`, `assert.sc`.

**New Makefile fragments** (one per stage, created in its [scaffold]): `mk/rt_dyn.mk`, `mk/std.mk`, `mk/dyn.mk`, `mk/test.mk`, `mk/m10.mk` (targets `echeck`, `examples`, `qrows-sync`). The Makefile's `-include mk/*.mk` line is M0's (only M0 edits the Makefile); M10 never edits it.

**Test layout** (all new): `tests/rt/test_*.c` (C unit tests of the runtimes, linked with `tests/rt/gc_shim.c`), `tests/dyn/`, `tests/json/`, `tests/dyn_file/`, `tests/test_mode/`, `tests/tools/*.sh`, `tests/qrows/{rows.txt,areas.txt,exempt/*.txt}`, `tests/examples/**/*.expect`, `tests/examples/support/`.

### Assumed from MK

Names are as the parent plan's layout gives them; the scaffold task named in brackets reconciles each with the merged tree at run time (it greps the real name and fixes the declaration in its header, or writes the adapter).

**M0.** `tests/run.sh` with the full directive set of `docs/testing.md` (`expect warn run args stdin exit trap timeout flags mode dump skip xfail requires files bindings q`; unknown keys ignored), areas with a `mode` file, waivers `tests/qrows.d/*.txt`, `make qcheck`/`qindex` (184 rows), `-include mk/*.mk`; M10 adds no directive and does not edit `run.sh` or `qcheck.sh`; one designated M10 task (E13) edits `tests/lib/mode.sh` if M10 needs a new mode (`testmode` for `safec test` runs). `tests/unit/harness.h` (`CHECK`, `CHECK_EQ_STR`, `TEST_MAIN_END`). The Makefile wildcard layout. The `Diags` API. `base/vec.h` and `base/json.c` are not needed. [E01, E13 adapt]

**M1.** `pragma(dynamic)` visible as `Ast.dynamic` (first-item lookahead, set before lexing the rest, so `list`/`map` are contextual words (Q112) and `list`/`map` as an identifier in a dynamic file is E113). Parser nodes `N_LIST_LIT {elems}`, `N_MAP_LIT {keys, vals}` with trailing commas and the empty forms, produced only in dynamic files. A node `N_TEST {name_expr, block}` where `name_expr` is any expression (so the E212 non-literal case parses) and a `test` item is accepted wherever a statement or item may appear (so E213 is reportable). Raw strings (Q141). [C01, D02]

**M2.** The resolver reads `Ast.dynamic`, validates pragma placement (E205, E207) and gives the pragma list per unit. An intrinsic registry for `fn @` declarations without a body (Q147), `ct_register_intrinsic(const char *unit_path, const char *name, CtIntrinsic fn)` (called from the table in `src/ct/meta.c`). `ct_splice_source(CtCtx*, const char *src, Span origin)` (parse and splice source text with both positions kept) and `ct_gensym(CtCtx*)` (hygiene). The module loader finds compiler-provided units in `compiler/std/` (`std/meta`, `std/target` already live there per the layout). `Unit` carries `dynamic` and `test_mode`. HIR constructors. The driver pipeline: a place after step 3 expansion and before typing where a per-unit pass can run (`src/driver/compile.c`). [B03, C01, C22]

**M3.** The typer in `src/sema/infer.c` propagates an expected type into literals, call arguments, `let`/`const`/`var` initialisers, returns, struct fields and index/assignment right-hand sides (bidirectional, `type-inference.md`); it types `or else`, `?`, `for` through `IntoIter`, closures. M3 already calls `DynHooks` (installed with `tc_set_dyn_hooks`) at its seven points and offers `tc_register_ext` for new HIR kinds from `HK_EXT_BASE`; M10 edits no M3 file. E300 for a `Dyn` condition in a static file. [C20 installs]

**M4.** Requirements, satisfactions and coherence including the orphan rule (so `satisfy IntoDyn(bool)` in `std/dyn` compiles), `where IntoDyn(T)` generic functions, `Index`, `IndexSet`, `IntoIter`, `Iterator`, `PartialEq`, `Error`, `ErrFrom`; `Option`/`Result`/`or`/`?`; prelude `trap`, `unreachable`; E505. Real `prelude/*.sc`. [B01, B10, B20]

**M5.** Borrow check and drop elaboration, `defer`, the temporaries rule of Q140 (E010 for a borrow that escapes its temporary), `Copy` and GC-carrying (E013) classification of `Dyn` once it is declared. [tests only]

**M6.** The C emitter and its writer (`CWriter`), struct and `extern "C"` lowering, `sc_layout_chk`, the `main` lowering of Q148 with a way to rename the unit's `main` (M6's plan has no `main_name`; task D21 makes the one M6-file edit that adds it, in M6's emitter), the trap routine and the platform hooks `sc_platform_trap`/`sc_platform_abort` (`bindings.md` §6.1), `safec compile/build/link`, `Config` and its hash, the `libsafec` build rules (wildcard over `runtime/*/*.c`, one function per object), C99 flags. [A03, D20, D21]

**M7.** Plumbing of `--test-seed=N` to the `by test` generator (`rules.md` B.2), the report object, the gate. Used only by task D50 and `dyn_report_units`. [D18]

**M8.** The GC binding: `sc_gc_init`, a collected zero-initialised allocation of a byte count (names fixed by M6's `runtime/include/safec_gc.h`: `sc_gc_init`, `sc_gc_alloc`, `sc_gc_try_alloc`, `sc_gc_alloc_traced`, `sc_gc_try_alloc_traced`, `sc_gc_free_traced`, `sc_gc_thread_register`, `sc_gc_thread_unregister`; M8 implements them), `--gc-binding`, E214 with the per-function capability summaries (Q171: how a library function declares that it uses the GC capability must be available to `std/dyn.sc`), `safec_os.h` with `SC_HAS_PROCESS`, the link step that generates `sc_program_init` with a way to add per-unit init calls (task C21 adds the `ScDynUnit` registration), the `none` stubs, `std/target` with `HAS_GC`, `HAS_PROCESS`, `DEBUG`. [A01, C21, D01]

**M9.** `sc_thread_lock`-style mutex of the thread binding (the test record lock; absent under `single`). Optional. [D10]

**Library plan** (a separate plan after M6, `docs/plans/safec-compiler.md` Non-goals): `std/io`, `std/rw`, `std/str` (`String`), `std/vec`, `std/fmt` (`Format`, float digits), `std/error`, `std/cell`, `std/mem`, `std/utf8`, `std/hash`, `std/map`, `std/fs`, `std/arena`, `std/sync`, `std/atomic`, `std/derive` (`derive_dyn`), `std/meta` helpers (`text_of`, `Location`), `std/time`. The M10 examples need, by file: io (7 files), str (2), vec/hash (`map.sc`), fs/rw (`ch-07/err_from_defer.sc`), arena (`ch-06/arena.sc`), sync/atomic (`ch-11/actor_channel.sc`), meta/derive (`ch-09/std_meta.sc`), json/dyn (M10). A stage task whose test needs a missing module is marked `// requires: std/xxx` in its header and run.sh reports it as `skip`, never as pass; the final gate (H70) fails while any example is skipped.

### What M10 leaves for later

Nothing in the parent plan depends on M10. The library plan consumes `std/dyn.sc`, `std/json.sc`, `std/test.sc`, `std/assert.sc` as written here (it may move them; the task that moves them updates `mk/std.mk` only).

## Execution plan

### Stages

Eight stages. Each is one `/execute` run (10-40 tasks), ends with `make -C compiler test` green and is mergeable alone.

| Stage | Content | Tasks | Needs | Pool |
|---|---|---|---|---|
| M10a | Dyn and JSON C runtime, C unit tests | 31 | M0 (GC shim stands in for M8) | 6 |
| M10b | `std/dyn.sc`, `std/json.sc`, `json.lit`, library-level tests | 25 | M10a merged; M2, M4, M6 for the tests | 5 |
| M10c | Dynamic-file desugaring, typer hooks, name table, tests | 32 | M10b merged; M3, M8 | 5 |
| M10d | `safec test`: runner, test mode, `std/test`, `std/assert`, tests | 34 | M2, M6, M8 (M1 for N_TEST); not M10a-c | 6 |
| M10e | Q-row extras over M0's runner/qcheck: group lists, `qrows-sync` drift report, `echeck`, `testmode` mode, examples runner | 13 | M0 | 4 |
| M10f | Q-row tests, part 1 (25 area groups, 114 rows) | 29 | M10e merged; M1-M9 | 6 |
| M10g | Q-row tests, part 2 (18 area groups, 70 rows) | 22 | M10e merged; M1-M9; G18 after M10b-d | 6 |
| M10h | Examples: manifests, support files, oracle re-derivation, final gate | 25 | everything above | 5 |

**Order and overlap.**
- **Wave 1, at the same time:** M10a, M10e. Neither needs a front end. M10a can even start before M2 is finished.
- **Wave 2, at the same time:** M10b (after M10a), M10d (after M6 and M8), M10f and M10g (after M10e and M9). They edit disjoint files. M10b edits `src/ct/meta.c` (one line), M10d edits `src/driver/main.c`, `src/driver/config.c`, `src/lower/emit_c.c` and nothing M10b or M10c edits. M10g's group G18 should be scheduled last in its batch because it audits tests from M10b-d.
- **Wave 3:** M10c (after M10b). It installs M3's `DynHooks` (no `infer.c` edit) and edits `src/driver/link.c`, `src/driver/compile.c`; none of them is touched by M10d.
- **Wave 4:** M10h (after all).

**Not M10's:** `std/sync.sc` and `std/atomic.sc` are written by M9 (stage M9f); M10 never creates them, and tests that need them carry `// requires: std/sync` or `// requires: std/atomic`.

**Critical path:** M10a (scaffold, code-1, test) -> M10b (scaffold, code-1, code-2 on `std/dyn.sc`, test) -> M10c (scaffold, code-1, test) -> M10h (scaffold, manifests, review, gate) plus the fix batches the run adds after the first failing example run.

**Parallel width.** Per-batch widths are in the tables. Overall maximum width: **25** (M10f [test]). Typical code batches are 11-17 wide. Never more than 6 workers: the pool is always the cap, and batches wider than the pool are simply queued.

**Sequential by nature.** `std/dyn.sc` (3 tasks over 3 batches), `std/json.sc` (3), `std/test.sc` (2), `tests/lib/mode.sh` (one task in M10e), `src/driver/link.c` edit (one task). Each is a single file, so its tasks are chained across batches.

**Conventions for every task.** Short Unix-C names, no comments that restate code, no reference to plan files in code; C code of the compiler is C11 and of the runtime C99; one function per file in `runtime/`; a task lists its tests only if it is in a [test] batch; every task finishes by running its `done when` command and does not commit (the orchestrator merges).

---

### Stage M10a: Dyn and JSON C runtime

Entry: M0 merged. Pool 6. Exit: `make -C compiler test` runs all `tests/rt/test_*.c` under ASan/UBSan.

Batches: [scaffold] 3, [code-1] 15, [test] 11, [review] 2. Max width 15.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| A01 | scaffold | CREATE `runtime/include/safec_dyn.h`, `runtime/dyn/dynint.h` (Interfaces text; replace `sc_gc_alloc` by M8's real name) | - | `make -C compiler rt-hdrcheck` |
| A02 | scaffold | CREATE `runtime/include/safec_json.h`, `runtime/json/jsonint.h` (scanner state, `scj_*` internal prototypes) | - | `make -C compiler rt-hdrcheck` |
| A03 | scaffold | CREATE `mk/rt_dyn.mk`, `tests/rt/gc_shim.c` (calloc-based `scd_alloc` backend, trap capture with `setjmp` for tests), `tests/rt/rt.h` (`RT_EXPECT_TRAP(stmt, "substring")`), `tests/rt/hdrcheck.c` (no Makefile edit: M0's `-include mk/*.mk` picks the fragment up). Rules: `build/libscdyn.a` from `runtime/dyn/*.c runtime/json/*.c` with `-std=c99 -Wall -Wextra -pedantic -Werror`; `tests/rt/test_*.c` linked with it and the shim; `rt-hdrcheck` target | - | `make -C compiler && make -C compiler test` |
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
| A20 | code-1 | CREATE `runtime/dyn/dyn_trap.c` (`scd_trap`: composes `file:line:col: trap: explicit: msg` shape of `language.md` §14.4 and calls `sc_platform_trap` then `sc_platform_abort`; without `at`, no position) | A01-A03 | `make -C compiler` |
| J10 | code-1 | CREATE `runtime/json/json_{scan_str,scan_utf8,scan_ws,line_col}.c` (strings with escapes and surrogates, UTF-8 validation, line/column of an offset) | A02, A03 | `make -C compiler` |
| J11 | code-1 | CREATE `runtime/json/json_{scan_num,fmt_f64}.c` (RFC number grammar; overflow to `Float`/`BadNumber`; shortest round-trip digits by trying `%.{p}e` for p = 0..16 and checking `strtod`, then JSON fixed/exponent spelling, decimal point forced to `.` independent of locale) | A02, A03 | `make -C compiler` |
| J12 | code-1 | CREATE `runtime/json/json_{parse,parse_value,parse_array,parse_object}.c` (recursive, depth counted, duplicate key last-wins-first-position) | A02, A03 | `make -C compiler` |
| J13 | code-1 | CREATE `runtime/json/json_{write,write_value,write_str,write_pretty}.c`, `json_errmsg.c` (cycle detection with a path stack of containers; `\ufffd` for invalid UTF-8 using the `utf8.chars` rule) | A02, A03 | `make -C compiler` |
| A30 | test | CREATE `tests/rt/test_dyn_scalar.c`: layout (`sizeof == 16`, zero is Null, `Dyn`-struct field offsets), constructors, `as_*`/`try_*`/`to_f64`, trap messages name both tags | A10, A20 | `make -C compiler test` |
| A31 | test | CREATE `tests/rt/test_dyn_str.c`: static vs copied, `as_str`, concat, byte comparison, long static string trap, embedded NUL | A11 | `make -C compiler test` |
| A32 | test | CREATE `tests/rt/test_dyn_list.c`: push/pop/insert_at/remove/get/set, bounds traps, shared handle visibility, self-containing list | A12, A14 | `make -C compiler test` |
| A33 | test | CREATE `tests/rt/test_dyn_map.c`: insertion order, replace keeps position, remove keeps order, 10 000 keys, non-`Str` key trap, `keys` snapshot, tombstone compaction | A13, A14 | `make -C compiler test` |
| A34 | test | CREATE `tests/rt/test_dyn_eq.c`: `Int`/`Float` exact comparison (`9007199254740993` vs `9007199254740992.0`, NaN, infinities, `-0.0`, `2` vs `2.0`), map equality ignoring order, `Fn`/`Host` identity, cycle at depth 1024, ordering of mixed tags | A15 | `make -C compiler test` |
| A35 | test | CREATE `tests/rt/test_dyn_arith.c`: each operator over each tag pair (generated table), `i64` wrap, `INT64_MIN / -1`, `/ 0`, promotion, `Str + Str` | A17, A20 | `make -C compiler test` |
| A36 | test | CREATE `tests/rt/test_dyn_iter.c`: list growing and shrinking during iteration, map snapshot, `Str` bytes, other tags trap, `deep_copy` independence and cycle trap | A16 | `make -C compiler test` |
| A37 | test | CREATE `tests/rt/test_dyn_vm.c`: `sc_vm_call` with a registered table, arity trap, unknown name trap, host vtable `invoke`, `call` on `Fn`, `invoke` on built-ins, `get_prop len` | A18, A19 | `make -C compiler test` |
| A38 | test | CREATE `tests/rt/test_json_parse.c`: accept/reject table over RFC 8259 and every `JsonErrKind` with offset/line/col, depth, BOM, `int_overflow`, lone surrogates, control characters | J10-J12 | `make -C compiler test` |
| A39 | test | CREATE `tests/rt/test_json_write.c`: compact/pretty layout, float spellings at the thresholds `1e-6`, `1e21`, `5e-324`, `1.7976931348623157e308`, `-0.0`, escapes, order, `NotSerializable`, `Cycle`, sink failure propagation | J11, J13 | `make -C compiler test` |
| A40 | test | CREATE `tests/rt/test_json_roundtrip.c`: 5 000 SplitMix64-generated values (`rules.md` Q92 generator copied into the test), `parse(write(v))` deep-equal, `write(parse(t))` stable | J12, J13 | `make -C compiler test` |
| A50 | review | Read-only review of `runtime/dyn/` against `spec/dyn.md` §2, §4 and `spec/lib/dyn.md` §5-§6; CREATE `compiler/docs/reviews/m10a-dyn.md` listing each deviation with file and line | A30-A37 | the file exists and lists "no deviations" or numbered deviations |
| A51 | review | Same for `runtime/json/` against `spec/lib/json.md` §5-§6; CREATE `compiler/docs/reviews/m10a-json.md` | A38-A40 | the file exists |

---

### Stage M10b: `std/dyn.sc`, `std/json.sc`, `json.lit`

Entry: M10a merged, M2-M4 and M6 available. Pool 5. Batches: [scaffold] 3, [code-1] 5, [code-2] 3, [test] 12, [review] 2. Max width 12.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| B01 | scaffold | CREATE `compiler/std/dyn.sc`: header comment, `pub struct Dyn` with the `ScDyn` fields, `DynTag`, `DynErrKind` (`pragma(non_exhaustive)`), `DynErr`, opaque `DynList DynMap DynFn HostObj DynStr DynIter HostVtable`, the `extern "C"` block declaring every `scd_*` function of `safec_dyn.h`, `IntoDyn`, `FromDyn`, the `IntoDyn` satisfactions (§4), `Dyn.null/from/str_copy/list/map` | A01 | `safec compile std/dyn.sc` |
| B02 | scaffold | CREATE `mk/std.mk` (installs `std/*.sc` to `build/std/`, adds `tests/dyn`, `tests/json` to the conformance run); CREATE `tests/json/corpus/README` (verdict format: file name prefix `y_`/`n_` plus expected kind) | - | `make -C compiler test` |
| B03 | scaffold | CREATE `src/ct/jsonlit.h` (Interfaces; real `Arena`, `CtCtx`, `CtValue` names from M2) | - | `make -C compiler` |
| B10 | code-1 | EDIT `std/dyn.sc`: §6.1 `from_fn`, `from_closure`, `host`; §6.2 inspection and `try_*`; §6.3 container operations (`len`, `push`, `pop`, `insert_at` with its `requires`, `remove`, `keys`, `at`, `deep_copy`) | B01 | `safec compile std/dyn.sc` |
| B11 | code-1 | CREATE `std/json.sc` part 1: `JsonErrKind`, `JsonErr`, `IntOverflow`, `ParseOpts`, `Error(JsonErr)` with the messages, `parse`, `parse_str`, `parse_with`, `default_opts` over `sc_json_parse` | A02 | `safec compile std/json.sc` |
| B12 | code-1 | CREATE `src/ct/jsonlit_parse.c`: JSON tree with byte spans, RFC grammar, error offset and message, depth limit for fuel (E600) | B03 | `make -C compiler` |
| B13 | code-1 | CREATE `src/ct/jsonlit_emit.c`: render a tree as SafeC source (`{ const t0 = Dyn.map(); t0.set(Dyn.str_copy("k"), ...); ... t0 }` shape with gensym'd names), integer-fits-`i64` rule, string escapes | B03 | `make -C compiler` |
| B14 | code-1 | CREATE `src/ct/jsonlit_intrinsic.c`: argument check (compile-time `str`), call parse and emit, `ct_splice_source`, diagnostics E601/E600 at the position inside the literal | B03 | `make -C compiler` |
| B20 | code-2 | EDIT `std/dyn.sc`: §6.4 indexing satisfactions, §6.5 `deep_eq`, `PartialEq(Dyn)`, §6.6 `iter`, `DynIter.next`, `IntoIter`/`Iterator`, §6.7 `call`/`invoke`, `FromDyn` satisfactions, `Error(DynErr)`, §6.8 helper functions (`dyn_add` ... each forwarding to `scd_*` with NULL location, plus the `_at` forms) | B10 | `safec compile std/dyn.sc` |
| B21 | code-2 | EDIT `std/json.sc`: §6.2 `stringify`, `stringify_pretty`, `try_stringify`, `write_into` (sink callback appending to `String`), the `@lit` intrinsic declaration | B11 | `safec compile std/json.sc` |
| B22 | code-2 | EDIT `src/ct/meta.c`: register `jsonlit_intrinsic` as `std/json::lit` | B14 | `make -C compiler test` |
| B30 | test | CREATE `tests/dyn/ok_dyn_construct.sc`, `ok_dyn_extract.sc` (`lib/dyn.md` §10 example verbatim with its result), `trap_dyn_wrong_tag.sc` | B20 | `make -C compiler test` |
| B31 | test | CREATE `tests/dyn/ok_dyn_containers.sc`, `ok_dyn_iter.sc`, `trap_dyn_oob.sc`, `trap_dyn_absent_key.sc`, `trap_dyn_no_method.sc` | B20 | `make -C compiler test` |
| B32 | test | CREATE `tests/dyn/ok_dyn_eq_numeric.sc` (generic `fn same(T: type, a: T, b: T) where PartialEq(T)` over `Dyn`; exact `Int`/`Float`), `ok_dyn_order.sc` (Q175 order through `keys` and `for`) | B20 | `make -C compiler test` |
| B33 | test | CREATE `tests/dyn/err_dyn_from_struct.sc` (E505), `err_dyn_nested_write.sc` (E505), `ok_dyn_nested_via_var.sc`, `err_dyn_borrow_write.sc` (E505) | B20 | `make -C compiler test` |
| B34 | test | CREATE `tests/dyn/err_dyn_gc_none.sc` (`// flags: --gc-binding=none`, E214 at first use, not at the import), `ok_dyn_gc_boehm.sc`, `err_dyn_in_arena.sc` (E013), `err_dyn_mut_borrow_gc.sc` (E001), `err_dynerrkind_match.sc` (E322) | B20 | `make -C compiler test` |
| B35 | test | CREATE `tests/dyn/ok_intodyn_user.sc` (user `satisfy IntoDyn`/`FromDyn` in its own unit, orphan place 2), `ok_fromdyn_errors.sc` (all four `DynErrKind`, negative `u64`), `err_intodyn_u64.sc` (E505) | B20 | `make -C compiler test` |
| B36 | test | CREATE `tests/json/ok_parse.sc`, `err_cases.sc` (table of inputs to `JsonErrKind` with offset/line/col via `ok_` run output), `ok_parse_opts.sc` | B21 | `make -C compiler test` |
| B37 | test | CREATE `tests/json/ok_stringify.sc`, `ok_pretty.sc`, `ok_float_spelling.sc`, `trap_stringify_fn.sc`, `ok_try_stringify_cycle.sc` | B21 | `make -C compiler test` |
| B38 | test | CREATE `tests/json/ok_lit.sc` (static file, nested, raw string `r#"..."#`, equals `parse` of the same text), `err_lit_syntax.sc` (E601 line/col inside the string), `err_lit_nonconst.sc`, `err_lit_fuel.sc` (E600), `ok_lit_hygiene.sc` | B22 | `make -C compiler test` |
| B39 | test | CREATE `tests/json/ok_derive_roundtrip.sc` (`// requires: std/derive`: struct and enum, Q177 two-line pattern), `trap_derive_u64_overflow.sc` | B21 | `make -C compiler test` |
| B40 | test | CREATE `tests/json/corpus/y_*.json`, `n_*.json` (at least 60 files, with kind in the name), `tests/unit/test_jsonlit.c` and `tests/rt/test_json_corpus.c` (each reads the corpus; verdict and error kind must match) | B12, J12 | `make -C compiler test` |
| B41 | test | CREATE `tests/dyn/ok_dyn_abi.sc` + `tests/dyn/abi_check.c`: the `sc_layout_chk` of `Dyn` against `ScDyn`, a by-value round trip through `extern "C"` `scd_int`/`scd_as_i64` under ASan | B20 | `make -C compiler test` |
| B50 | review | Read-only review of `std/dyn.sc` and `std/json.sc` against `lib/dyn.md` §3-§6 and `lib/json.md` §3-§6, signature by signature; CREATE `compiler/docs/reviews/m10b-std.md` | B30-B41 | the file exists |
| B51 | review | Review of `src/ct/jsonlit_*.c` against `lib/json.md` §6.3 and `dyn.md` §5; CREATE `compiler/docs/reviews/m10b-lit.md` | B38, B40 | the file exists |

---

### Stage M10c: dynamic-file desugaring

Entry: M10b merged, M3 and M8 available. Pool 5. Batches: [scaffold] 3, [code-1] 13, [test] 14, [review] 2. Max width 14.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| C01 | scaffold | CREATE `src/dyn/dyn.h`, `src/dyn/names.h` (Interfaces; replace assumed type names by the real ones, listing each in a comment) | - | `make -C compiler` |
| C02 | scaffold | CREATE `mk/dyn.mk` (`src/dyn/*.c` into `build/libdyn.a`, linked into `safec` by a wildcard rule), CREATE `tests/dyn_file/` with `support/` | - | `make -C compiler` |
| C03 | scaffold | CREATE `compiler/docs/dyn-desugar.md`: pass order (rule 1 syntactic pass after expansion, hooks during typing, name table at emission), hook contract (no change = NULL), the decisions of D4 | - | file exists |
| C10 | code-1 | CREATE `src/dyn/dyn_unit.c`: `dyn_unit_is_dynamic`, per-unit `DynCtx` creation and names interning | C01 | `make -C compiler` |
| C11 | code-1 | CREATE `src/dyn/dyn_syntax.c`: rule 1 over the AST (parameters, returns, `var`/`const`, closure parameters, `for` bindings left to inference), `pub fn` completeness check | C01 | `make -C compiler` |
| C12 | code-1 | CREATE `src/dyn/dyn_lit.c`: `list_lit`, `map_lit` (hygienic temporary, one `push`/`set` per element in source order, key boxed) | C01 | `make -C compiler` |
| C13 | code-1 | CREATE `src/dyn/dyn_coerce.c`: `coerce` (literal kinds, `str(a)` -> `str_copy`, `T` -> `Dyn.from` with the `IntoDyn` query, `Dyn` -> `i64`/`f64`/`bool`/`str` through `as_T`) | C01 | `make -C compiler` |
| C14 | code-1 | CREATE `src/dyn/dyn_ops.c`: `binop`/`unop` incl. compound assignment, `!=`, `>`, `>=` by negation and swap after left-to-right temporaries, `!d`; static fallthrough returns NULL | C01 | `make -C compiler` |
| C15 | code-1 | CREATE `src/dyn/dyn_cond.c`: `cond` truthiness for `if`/`while`/`!` | C01 | `make -C compiler` |
| C16 | code-1 | CREATE `src/dyn/dyn_method.c`: `method` (inherent first, else `dyn_invoke` with a slice of boxed args) and `prop` | C01 | `make -C compiler` |
| C17 | code-1 | CREATE `src/dyn/dyn_index.c`: `nested_write` for `d[k][j] = v`, `+=`, and any depth, fresh `var` per intermediate handle, evaluation order | C01 | `make -C compiler` |
| C18 | code-1 | CREATE `src/dyn/dyn_table.c`: collect `pub` functions, decide table membership, emit `ScDynEntry` table, trampolines and `ScDynUnit` | C01 | `make -C compiler` |
| C19 | code-1 | CREATE `src/dyn/dyn_gate.c` (E214 at first use, naming the item and `--gc-binding`), `src/dyn/dyn_report.c` (`dyn_report_units`, lists omitted `pub` functions), `src/dyn/dyn_hooks.c` (the `dyn_hooks` table tying C12-C17 together) | C01 | `make -C compiler` |
| C20 | code-1 | CREATE `src/dyn/dyn_install.c`: `dyn_install(Tc*)` fills M3's `DynHooks` (binary, unary, call, method, index, field, coerce) from the M10 rule functions and calls `tc_set_dyn_hooks` when the unit is dynamic; registers the list/map literal kinds with `tc_register_ext(HK_EXT_BASE+k, ...)`; no M3 file is edited | C01 | `make -C compiler test` (the existing suite stays green) |
| C21 | code-1 | EDIT `src/driver/link.c` (M8): per dynamic unit add `sc_dyn_register_unit(&unit_dyn)` to `sc_program_init`, mark the GC binding as used when a dynamic unit is linked | C01 | `make -C compiler test` |
| C22 | code-1 | EDIT `src/driver/compile.c` (M6): after expansion run `dyn_desugar_syntax` for dynamic units, call `dyn_gate`, emit the name table, add dynamic units to the report | C01 | `make -C compiler test` |
| C40 | test | CREATE `tests/dyn_file/ok_defaults.sc` (unannotated parameters, returns, `var`, `const`, closure parameters), `ok_typed_stays_native.sc`, `err_pub_unannotated.sc` | C19-C22 | `make -C compiler test` |
| C41 | test | CREATE `tests/dyn_file/ok_boxing.sc` (all literal kinds, `null`, non-literal `i64`, borrowed `str` parameter via `str_copy`), `err_box_struct.sc` (E505), `ok_unbox.sc` | C19-C22 | `make -C compiler test` |
| C42 | test | CREATE `tests/dyn_file/ok_list_map_lit.sc` (order of element evaluation with side effects, trailing commas, empty, nested), `ok_bare_brackets.sc` (`[1,2]` is an array literal, `{...}` a block), `err_list_ident.sc` (E113), `ok_static_list_ident.sc` (static file) | C19-C22 | `make -C compiler test` |
| C43 | test | CREATE `tests/dyn_file/ok_ops_matrix.sc`, `trap_op_tags.sc` (message names both tags and `file:line:col`), `trap_div_zero.sc`, `ok_int_wrap.sc` | C19-C22 | `make -C compiler test` |
| C44 | test | CREATE `tests/dyn_file/ok_cmp_order.sc` (`f() > g()` evaluates `f` first), `ok_cmp_nan.sc` (`>=` with NaN false), `ok_ne_gt_ge.sc` | C19-C22 | `make -C compiler test` |
| C45 | test | CREATE `tests/dyn_file/ok_truthy.sc` (null, false, 0, "", list, map), `ok_while_dyn.sc`, `err_static_dyn_cond.sc` (E300, in a static file) | C19-C22 | `make -C compiler test` |
| C46 | test | CREATE `tests/dyn_file/ok_method_static_first.sc` (`as_i64`, `is_null`, `len()`), `ok_prop_len.sc`, `ok_invoke_builtin.sc` (`push`, `keys`), `trap_no_method.sc` | C19-C22 | `make -C compiler test` |
| C47 | test | CREATE `tests/dyn_file/ok_nested_write.sc` (`d[k][j] = v`, `+=`, three levels, shared visibility, evaluation order), `err_nested_write_static.sc` (E505, same text in a static file) | C19-C22 | `make -C compiler test` |
| C48 | test | CREATE `tests/dyn_file/mixed/` (static unit calling a dynamic unit's `pub fn`, dynamic calling static, `1 + 2` stays `i32` in the static file) with `ok_mixed.sc` | C19-C22 | `make -C compiler test` |
| C49 | test | CREATE `tests/dyn_file/err_pragma_late.sc` (E205), `err_pragma_twice.sc` (E207), `ok_pragma_after_comment.sc`, `err_dyn_flag.sc` (no `--dynamic` flag exists: usage error) | C19-C22 | `make -C compiler test` |
| C50 | test | CREATE `tests/dyn_file/ok_report_lists_dynamic.sc` (report text checked), `err_dyn_gc_none.sc` (E214), `ok_link_has_gc.sc` | C19-C22 | `make -C compiler test` |
| C51 | test | CREATE `tests/dyn_file/host/` (`script.sc` with `pub fn add(a, b)`, `pub fn greet(name: str)`, a `pub fn` with a `String` parameter that must be omitted; `host.c` using only `<safec_dyn.h>`: `sc_vm_new`, `sc_vm_call`, `sc_dyn_host`; run under ASan) | C18, C21, C22 | `make -C compiler test` |
| C52 | test | CREATE `tests/dyn_file/ok_for_dyn.sc` (`for x in d` over list, map, string; mutation during the loop), `trap_for_int.sc` | C19-C22 | `make -C compiler test` |
| C53 | test | CREATE `tests/dyn_file/ok_dynamic_script.sc` (the program of `book/examples/ch-12/dynamic_script.sc`, expected `{"total":45,"ok":true}` and exit 0) | C19-C22 | `make -C compiler test` |
| C60 | review | Rule-by-rule review of `src/dyn/` against `dyn.md` §3 rules 1-4 and §5; CREATE `compiler/docs/reviews/m10c-rules.md` | C40-C53 | file exists |
| C61 | review | Regression review: run the whole `make -C compiler test` before and after C20-C22, compare the list of tests; CREATE `compiler/docs/reviews/m10c-regress.md` | C40-C53 | file exists and states "no regression" |

---

### Stage M10d: `safec test`

Entry: M2, M6, M8 merged (M1's `N_TEST`). Independent of M10a-c; runs beside them. Pool 6. Batches: [scaffold] 3, [code-1] 14, [code-2] 1, [test] 14, [review] 2. Max width 14.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| D01 | scaffold | CREATE `runtime/include/safec_test.h`, `runtime/test/testint.h` (record struct, run state, record line grammar `F file line col msg`, `S reason`, `T msg`) | - | `make -C compiler rt-hdrcheck` |
| D02 | scaffold | CREATE `src/testmode/testmode.h` (Interfaces; real AST names from M1/M2) | - | `make -C compiler` |
| D03 | scaffold | CREATE `mk/test.mk` (`runtime/test/*.c` into `build/libsctest.a` linked by `safec test`, `tests/test_mode/` into the conformance run, `src/testmode/*.c` into the compiler), `tests/test_mode/support/` | - | `make -C compiler` |
| D10 | code-1 | CREATE `runtime/test/test_{record,active,skip,fail_at}.c` (fixed capacity record, `... and N more`, lock via thread binding if linked) | D01 | `make -C compiler` |
| D11 | code-1 | CREATE `runtime/test/test_{report,summary,tap_header}.c` (TAP as `lib/test.md` §6.2) | D01 | `make -C compiler` |
| D12 | code-1 | CREATE `runtime/test/test_{opts,select,list,seed}.c` (option parsing incl. hidden ones, `--test-timeout=0` usage error, substring filter over the id) | D01 | `make -C compiler` |
| D13 | code-1 | CREATE `runtime/test/test_{trap,abort}.c` (`sc_platform_trap`/`sc_platform_abort` for test builds: `T` record in a child, the NOT RUN cascade in-process) | D01 | `make -C compiler` |
| D14 | code-1 | CREATE `runtime/test/test_{isolate,spawn,wait,classify}.c` (`fork`+`execv("/proc/self/exe")`, pipe, `poll` with deadline, kill on timeout, classify pass/fail/crash) | D01 | `make -C compiler` |
| D15 | code-1 | CREATE `runtime/test/test_{child,inproc,main}.c` (`--sc-run-test` child entry, in-process loop with `# running:` flush, `sc_test_run_all`, exit status 0/1/2) | D01 | `make -C compiler` |
| D16 | code-1 | CREATE `src/testmode/collect.c` (item scan, E211 at the second, E212, E213 with spans) | D02 | `make -C compiler` |
| D17 | code-1 | CREATE `src/testmode/lower.c` (`static void sc_test_N(void)`, `ScTestCase` table, driver `main`, rename of the unit's `main`, `file`/`line` of each item) | D02 | `make -C compiler` |
| D18 | code-1 | CREATE `src/driver/cmd_test.c` (parse `safec test` arguments, unit ids `unit-path::name`, build in test mode, run the binary with forwarded options, map exit status, `--test-seed` also to the `by test` generator) | D02, D03 | `make -C compiler` |
| D19 | code-1 | EDIT `src/driver/main.c`: add the `test` command to the dispatch table and the usage text | D02 | `make -C compiler test` |
| D20 | code-1 | EDIT `src/driver/config.c` (and `config.h` field only if the struct lives there): `test_mode` field, in the configuration hash and in the interface file name suffix | D02 | `make -C compiler test` |
| D21 | code-1 | EDIT M6's main lowering (the file M6 names for Q148 `main`, e.g. `src/lower/emit.c`): call `testmode_lower`, accept a `main_name` for the unit (the only M10 edit of an M6 file) | D02 | `make -C compiler test` |
| D22 | code-1 | CREATE `std/test.sc` part 1: types of `lib/test.md` §4, `check_at`, `check_eq_at`, `check_ne_at`, `report`, `run_all`, `default_opts`, `seed`, `extern "C"` block of `safec_test.h` | D01 | `safec compile std/test.sc` |
| D23 | code-1 | CREATE `std/assert.sc` (macros, `fail_eq`, `fail_ne` with a 256-byte `SliceWriter`, `DEBUG_ASSERTIONS`) | - | `safec compile std/assert.sc` |
| D30 | code-2 | EDIT `std/test.sc`: the `fn @` macros `expect*`, `require*`, `fail`, `skip` with the call-site `Location` (Q153) | D22 | `safec compile std/test.sc` |
| D40 | test | CREATE `tests/test_mode/pass_fail/` : units with all-pass, one failing `expect_eq`, several failing checks in one test (all listed), skip; expected TAP stdout exact (`// run:` blocks), exit 0/1 | D18-D21, D30 | `make -C compiler test` |
| D41 | test | CREATE `tests/test_mode/nonfatal/`: `expect` returns the bool and guards later code, body continues after a failure, `defer` and `Drop` run after a failed check, `fail` and `skip` | D30 | `make -C compiler test` |
| D42 | test | CREATE `tests/test_mode/require/`: `require`, `require_eq`, `require_some`/`ok`/`err` payload forms, fatal behaviour, record before trap | D30 | `make -C compiler test` |
| D43 | test | CREATE `tests/test_mode/isolation/`: a trap (`assert(false)`) fails only its test and shows the message with location, a null write (`unsafe`) is Crashed, `abort` is Crashed, `--test-timeout=200` kills a sleeping test, other tests still run | D14, D15 | `make -C compiler test` |
| D44 | test | CREATE `tests/test_mode/select/`: `--filter`, `--list`, ids with the unit path, exit statuses 0/1/2 (unknown option, unit that does not compile, filter selecting nothing, `--test-timeout=0`) | D18 | `make -C compiler test` |
| D45 | test | CREATE `tests/test_mode/inproc/`: `--no-isolate` and `--os-binding=none` give in-process mode, `# running: NAME` lines, trap ends the run, later tests `NOT RUN`, exit status | D13, D15 | `make -C compiler test` |
| D46 | test | CREATE `tests/test_mode/structure/`: `err_dup_name.sc` (E211), `err_nonliteral_name.sc` (E212), `err_nested_test.sc` (E213), `ok_normal_build_skips.sc` (type error in a test body is silent in `safec compile`, an error in `safec test`), `ok_interface_differs.sc` (config hash) | D16, D20 | `make -C compiler test` |
| D47 | test | CREATE `tests/test_mode/units/`: unit's own `main` not called, imported unit's tests not run, two units on one command line | D17, D18 | `make -C compiler test` |
| D48 | test | CREATE `tests/test_mode/assert/`: `assert`, `assert_msg`, `assert_eq` message layout with `left:`/`right:` and `\x0a` escaping, `debug_assert` under `--release` evaluates nothing, E300, E310, E512, E505 | D23 | `make -C compiler test` |
| D49 | test | CREATE `tests/test_mode/location/`: the `#` line names the test file and the line of the assertion call (Q153), from a helper function and from a nested block | D30 | `make -C compiler test` |
| D50 | test | CREATE `tests/test_mode/seed/`: `--test-seed=7` gives `seed() == 7`; default seed `0x5AFEC0DE5AFEC0DE` (`// requires: M7` for the `by test` half) | D12, D18 | `make -C compiler test` |
| D51 | test | CREATE `tests/rt/test_runner_record.c` (capacity, `... and N more`, report formatting against golden strings) | D10, D11 | `make -C compiler test` |
| D52 | test | CREATE `tests/rt/test_runner_opts.c` (option grammar, filter, list, usage errors) | D12 | `make -C compiler test` |
| D53 | test | CREATE `tests/rt/test_runner_isolate.c`, `tests/rt/fixtures/child_*.c` (tiny C test programs for pass, fail, abort, segv, hang) | D13-D15 | `make -C compiler test` |
| D60 | review | Review `runtime/test/` and `std/test.sc` against `lib/test.md` §3-§6 line by line; CREATE `compiler/docs/reviews/m10d-test.md` | D40-D53 | file exists |
| D61 | review | Review `std/assert.sc` against `lib/assert.md`; CREATE `compiler/docs/reviews/m10d-assert.md` | D48 | file exists |

---

### Stage M10e: Q-row infrastructure

Entry: M0 merged. Pool 4. Batches: [scaffold] 2, [code-1] 6, [test] 4, [review] 1. Max width 6.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| E01 | scaffold | CREATE `compiler/docs/testing-m10.md`: header grammar for all tests (`// q: Q12 Q50`, `// expect: Ennn line N`, `// run:`, `// exit: N`, `// stdin:`, `// args:`, `// flags:`, `// files:`, `// requires: std/x`, `// xfail:`), as a pointer to M0's normative `docs/testing.md` (this file only adds the Q-row group procedure D9, the waiver file naming `tests/qrows.d/m10-<group>.txt` and the examples `.expect` format) | - | file exists |
| E02 | scaffold | CREATE `mk/m10.mk` with targets `qrows-sync`, `echeck`, `examples` (`qcheck` is M0's); each calls `tests/tools/<name>.sh` which does not exist yet (target fails with "not implemented") | - | `make -C compiler -n qcheck` |
| E10 | code-1 | CREATE `tests/tools/qrows_sync.sh` (`qrows-sync`: every id M0's `qcheck` reports is in exactly one group of `tests/qrows-m10/areas.txt`, exit 1 otherwise; reads the file at run time, so it needs no merged E15) | E02 | `make -C compiler qrows-sync` |
| E11 | code-1 | CREATE `tests/tools/qrows_of.sh ROWS...`: filters M0's `make qcheck`/`qindex` output to the given rows and exits 1 if any is neither tagged nor waived (used by the group tasks) | E02 | `sh tests/tools/qrows_of.sh Q1` returns 1 before any tests exist |
| E12 | code-1 | CREATE `tests/tools/echeck.sh`, `tests/qrows/ecodes.txt` (every code of `language.md` §15.2): report-only | E02 | `make -C compiler echeck` |
| E13 | code-1 | EDIT `tests/lib/mode.sh` (M10's single designated mode task): add mode `testmode` (`safec test` on the file, compare the TAP summary against `// run:`); no `run.sh` edit, all directives are M0's | E01 | `make -C compiler test` |
| E14 | code-1 | CREATE `tests/tools/run_examples.sh`: reads `tests/examples/**/*.expect` (D10 format), builds with `safec`, runs under ASan/UBSan with a timeout of 10 s, compares stdout and exit, prints a table; `EX=path` restricts; honours `tests/examples/XFAIL` | E01 | `make -C compiler examples EX=none` returns 0 |
| E15 | code-1 | CREATE `tests/qrows-m10/areas.txt` (the 43 groups F01-F25, G01-G18 with their rows and area directory, from this plan), `tests/tools/qreport.sh` (per-group uncovered rows) | E02 | `tests/tools/qreport.sh` lists 43 groups |
| E20 | test | CREATE `tests/tools/selftest/qcheck/` fixtures (covered, uncovered, exempt, malformed tag, empty reason) and `tests/tools/selftest.sh` driver | E11 | `make -C compiler test` |
| E21 | test | CREATE `tests/test_mode/selftest/` fixtures for the `testmode` mode (pass, fail, `// xfail:`) | E13 | `make -C compiler test` |
| E22 | test | CREATE `tests/tools/selftest/examples/` (three fake examples: pass, wrong stdout, wrong exit) | E14 | `make -C compiler test` |
| E23 | test | CREATE `tests/tools/selftest/sync/` (group lists with a missing and a duplicated row) for `qrows-sync` | E10 | `make -C compiler test` |
| E30 | review | Check that `areas.txt` covers each of the 184 ids M0's `qcheck` reports exactly once (script plus eyeballing), CREATE `compiler/docs/reviews/m10e.md` | E15, E20-E23 | file exists |

(`echeck` has no selftest because it is report-only.)

---

### Stages M10f and M10g: Q-row tests

**This is the widest work in the project.** Each task is one area group of at most seven rows. All tasks of a stage are in one [test] batch (nothing depends on anything else but the scaffold), so the stage width is the number of groups; the pool of 6 works through them.

**Procedure for every group task** (written in `compiler/docs/testing.md`, E01):

1. `sh tests/tools/qrows_of.sh <rows>` (over M0's `qcheck`) shows which rows already have tests (M1-M9 tag theirs).
2. Read each uncovered row's Annex A text and the sections it cites. Decide per row: **tested** (observable: a diagnostic code, a run-time result, a trap, a layout, a generated-C property) or **exempt** (pure document structure, no run-time or diagnostic effect; reason of at most 100 characters in `tests/qrows.d/m10-<group>.txt`).
3. Write tests named `ok_q<NNN>_<slug>.sc`, `err_q<NNN>_<slug>.sc`, `trap_q<NNN>_<slug>.sc` in the area directory, header `// q: Q<NNN>`, expected result in the header (`// expect:`, `// run:`, `// trap:`), one clause of the row per test. Multi-clause rows get several tests.
4. Run `make -C compiler test AREA=<dir>`. A failure is not fixed here: add `// xfail: bug:<group>-<n>` to the failing test's own header, and append the question to `compiler/docs/spec-issues.d/<group>.md` if the spec is unclear.
5. `sh tests/tools/qrows_of.sh <rows>` must return 0.

`done when` for every group task: `sh tests/tools/qrows_of.sh <its rows> && make -C compiler test`. Files: CREATE `tests/<dir>/*q<NNN>*.sc` (known failures carry `// xfail:`), CREATE `tests/qrows.d/m10-<group>.txt` (waivers, M0 line format), optional CREATE `compiler/docs/spec-issues.d/<group>.md`.

#### Stage M10f: part 1 (114 rows)

Pool 6. Batches: [scaffold] 1, [test] 25, [review] 3. Max width 25.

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

#### Stage M10g: part 2 (70 rows)

Pool 6. Batches: [scaffold] 1, [test] 18, [review] 3. Max width 18. Schedule G18 last.

| id | batch | rows | area dir | depends on | done when |
|---|---|---|---|---|---|
| G00 | scaffold | CREATE area directories `tests/generics`, `dispatch`, `prelude`, `errors`, `memory`, `unsafe`, `concurrency`, `proofs`, `judge`, `bindings`, `docs` where missing, each with a `mode` file; CREATE `compiler/docs/spec-issues.d/.gitkeep` if absent | - | `make -C compiler test` |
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
| G13 | test | Q89 Q90 Q92 Q151 Q178 (contract purity, termination, `sample(n)`, quantifiers, generated `Eq` proofs) | `tests/proofs` | G00 | same |
| G14 | test | Q-P1 Q-P2 Q-P3 Q91 Q96 Q124 (propositions, equality, induction, loops in proofs, `judge` and static `requires`, borrow certificates) | `tests/judge` | G00 | same |
| G15 | test | Q87 Q88 Q115 Q116 (documentation rows; each is exempt unless it states a checkable rule; Q116 tests that every code in `ecodes.txt` is spelled in the diagnostic catalogue output of `safec --list-codes` if M2 provides it) | `tests/docs` | G00 | same |
| G16 | test | Q171 (tiers, binding-backed items and summaries, `std/rw`, E214 at the use: one test per clause) | `tests/bindings` | G00 | same |
| G17 | test | Q172 Q176 (target C-library capabilities, math binding, platform hooks, floating-point flags; `bindings.md` ownership) | `tests/bindings` | G00 | same |
| G18 | test | Q101 Q128 Q141 Q158 Q177 (dynamic files, `Dyn` writes, raw strings and `json.lit`, target configuration and `safec test`, `IntoDyn`/`FromDyn`): audit which rows M10b-d already tag, top up the rest | `tests/dyn`, `tests/test_mode` | G00, M10b, M10c, M10d merged | same |
| G90 | review | `make -C compiler qcheck` over the whole table must exit 0 (parts 1 and 2 together); CREATE `compiler/docs/reviews/m10g-gaps.md` | G01-G18, M10f | file exists, qcheck exit 0 |
| G91 | review | Audit part-2 exemptions as in F91; CREATE `compiler/docs/reviews/m10g-exempt.md` | G01-G18 | file exists |
| G92 | review | Sample audit as in F92; CREATE `compiler/docs/reviews/m10g-sample.md` | G01-G18 | file exists |

Group check (script, run in E30): the 43 groups above contain 184 distinct ids, equal to `rows.txt`.

---

### Stage M10h: examples and conformance gate

Entry: M10a-g merged. Pool 5. Batches: [scaffold] 2, [test] 16, [review] 4, [gate] 1 (H70), [gate-2] 1 (H71, needs H70), [gate-3] 1 (H72, after H71 because both write `compiler/docs/m10-status.md`). Max width 16.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| H01 | scaffold | CREATE `tests/examples/README.md` (the D10 format), the directory tree mirroring `spec/examples` and `book/examples/ch-*`, an empty `tests/examples/XFAIL` | E14 | `make -C compiler examples EX=none` |
| H02 | scaffold | CREATE `tests/examples/support/http_client.sc` (`pub fn post(url: str, body: []u8) -> Result(Vec(u8), HttpErr)` returning a canned reply; the `HttpErr` type), `support/rt.c` (`print_i32`, the second foreign function of `print-types.sc`), `support/fixtures/` | - | `make -C compiler examples EX=none` |
| H10 | test | CREATE `tests/examples/spec/cat.expect`, fixtures for the eight inputs of `experiments/prototype/tests/m3/run.sh`, comparison with `/bin/cat` | H01, H02 | `make -C compiler examples EX=spec/cat` |
| H11 | test | CREATE `tests/examples/spec/json_rpc.expect` (two scenarios: success with canned `{"result":"pong","error":null}`, then failure reply), `fixtures/config.json`; includes the `const url ... .as_str()` borrow question | H01, H02 | `make -C compiler examples EX=spec/json_rpc` |
| H12 | test | CREATE `tests/examples/spec/map.expect` (`kind: compile`, `map.sc` has no `main`) and `print.expect`, `print-types.expect` (`kind: run`, with `support/rt.c`) | H01, H02 | `make -C compiler examples EX=spec/map,spec/print,spec/print-types` |
| H13 | test | CREATE `tests/examples/book/ch-01/{hello,fahr,sum_slice}.expect` (`hello`: `hello, world` and exit 0) | H01 | `make -C compiler examples EX=book/ch-01` |
| H14 | test | CREATE `tests/examples/book/ch-02/{casts,zeroable}.expect` | H01 | `make -C compiler examples EX=book/ch-02` |
| H15 | test | CREATE `tests/examples/book/ch-03/{defer_loop,labelled_loop,match_patterns}.expect` | H01 | `make -C compiler examples EX=book/ch-03` |
| H16 | test | CREATE `tests/examples/book/ch-04/{closures,inference,methods}.expect` (`inference.sc` calls `add` at `i32` and at `f64`: a check of generalisation, exit 25) | H01 | `make -C compiler examples EX=book/ch-04` |
| H17 | test | CREATE `tests/examples/book/ch-05/{disjoint_borrows,lifetimes,own_and_unbox}.expect` | H01 | `make -C compiler examples EX=book/ch-05` |
| H18 | test | CREATE `tests/examples/book/ch-06/{arena,layout_union,tagged_union}.expect` | H01 | `make -C compiler examples EX=book/ch-06` |
| H19 | test | CREATE `tests/examples/book/ch-07/{err_from_defer,parse_port}.expect`, fixtures `in.txt` (non-empty and empty cases: exit 2 path) | H01 | `make -C compiler examples EX=book/ch-07` |
| H20 | test | CREATE `tests/examples/book/ch-08/{drop_guard,generic_stack,trait_objects}.expect` | H01 | `make -C compiler examples EX=book/ch-08` |
| H21 | test | CREATE `tests/examples/book/ch-09/{hygienic_macro,std_meta,when_config}.expect` (`hygienic_macro.sc` declares `print_i32` foreign: `support/rt.c`) | H01, H02 | `make -C compiler examples EX=book/ch-09` |
| H22 | test | CREATE `tests/examples/book/ch-10/{contracts,hypothesis,induction}.expect` (`flags: --require=tested`) | H01 | `make -C compiler examples EX=book/ch-10` |
| H23 | test | CREATE `tests/examples/book/ch-10.1/{01..06}.expect` | H01 | `make -C compiler examples EX=book/ch-10.1` |
| H24 | test | CREATE `tests/examples/book/ch-11/{actor_channel,scoped_sum}.expect` (runs on `single` and on `posix`: two scenarios) | H01 | `make -C compiler examples EX=book/ch-11` |
| H25 | test | CREATE `tests/examples/book/ch-12/{c_ffi,dynamic_script,unsafe_mmio}.expect` (`c_ffi`: exit 42, `dynamic_script`: `{"total":45,"ok":true}`, `unsafe_mmio`: exit 42; flags `--gc-binding=boehm` for the dynamic one) | H01 | `make -C compiler examples EX=book/ch-12` |
| H40 | review | Independent re-derivation for `spec/*` and `ch-01..ch-03`: a worker who has not read the manifests reads source and chapter and writes `compiler/docs/reviews/m10h-a.md` with expected stdout/exit per example; diff against the manifests | H10-H15 | file exists |
| H41 | review | Same for `ch-04..ch-07` -> `m10h-b.md` | H16-H19 | file exists |
| H42 | review | Same for `ch-08..ch-10.1` -> `m10h-c.md` | H20-H23 | file exists |
| H43 | review | Same for `ch-11`, `ch-12` and the three `spec/` examples that need support files -> `m10h-d.md` | H11, H12, H21, H24, H25 | file exists |
| H70 | gate | Run `make -C compiler examples`; CREATE `compiler/docs/conformance.md` with one row per example (pass, XFAIL id, skip reason) and the open spec issues each depends on | H40-H43 | the file exists |
| H71 | gate-2 | Run `make -C compiler test qcheck examples`; CREATE `compiler/docs/m10-status.md` (counts, XFAIL lists, issues) | H70, F90, G90 | the file exists |
| H72 | gate-3 | Fix-batch driver note: for every `// xfail:` test of M10-owned areas and every entry of `tests/examples/XFAIL`, one line in `compiler/docs/m10-status.md` naming the compiler file that must change; the orchestrator turns each line into a fix task | H71 | milestone closes when `make -C compiler test qcheck examples` exits 0 with an empty `tests/examples/XFAIL` |

(Gate tasks write only their own files; fix batches are added at run time, not planned here.)

### Totals

| Stage | Tasks | Max batch width |
|---|---|---|
| M10a | 31 | 15 |
| M10b | 25 | 12 |
| M10c | 32 | 14 |
| M10d | 34 | 14 |
| M10e | 13 | 6 |
| M10f | 29 | 25 |
| M10g | 22 | 18 |
| M10h | 25 | 16 |
| **Total** | **211** | **25** |

Recommended pools: 6 for M10a, M10d, M10f, M10g; 5 for M10b, M10c, M10h; 4 for M10e. Stages that can share a calendar window (two pools in use): M10a with M10e; M10b with M10d, M10f, M10g.

## Open questions

Each goes to `compiler/docs/spec-issues.md`. The reading M10 implements is given after the arrow.

1. **`ScDyn` size versus inline `str(static)`.** `dyn.md` §2.1 (16-byte tagged union) and §2.1 table (`Str` as an inline slice header) cannot both hold: tag plus `ptr,len` is 24 bytes. -> 16 bytes with a 32-bit length for static strings, trap above 4 GiB (D2).
2. **`d.m(args)` always `dyn_invoke` (`dyn.md` §3 rule 3) versus the examples** that call `.as_i64()`, `.as_str()`, `.is_null()` on `Dyn` in dynamic files (`spec/examples/json_rpc.sc:38,45,53,58`, `book/examples/ch-12/dynamic_script.sc:18`), which are not built-in method names (`lib/dyn.md` §6.3). -> inherent `Dyn` method first, else `dyn_invoke`.
3. **Implicit unboxing.** Rule 4 says crossing "inserts `d.as_T()`" but the examples write `.as_i64()` explicitly. Is `var x: i64 = d;` legal in a dynamic file, and for which `T`? -> implicit for `i64`, `f64`, `bool`, `str` only; any other `T` is E300.
4. **Trap position in the dynamic helpers.** `dyn.md` §3 rule 3 wants the source span in the trap message; the helper signatures of `lib/dyn.md` §6.8 (`dyn_add(a, b)`) carry none. -> internal `_at` forms with `ScLoc`, public signatures unchanged.
5. **Operators on `Dyn` not in the list** (`dyn.md` §3 rule 3): `&&`, `||`, bitwise, shifts, unary `-` is `dyn_neg` but unary `~`, compound assignment. -> `&&`, `||`, bitwise and shifts: E300; compound assignment is `d = dyn_op(d, e)`; `!d` is `!dyn_truthy(d)` (no `dyn_not`).
6. **Error codes without a catalogue entry:** `pub fn` of a dynamic file with an omitted type (`type-inference.md` §2 line 37 says required, `language.md` §15.2 has no row; E311 and E305 do not fit), `list`/`map` used as an identifier in a dynamic file (E113 is the nearest), a `json.lit` argument that is not a compile-time `str` ("an error at the call", `lib/json.md` §6.3), `safec` `--dynamic` flag usage error, E214 position for a dynamic file with `--gc-binding=none` (`language.md` §15.2 E214 says "first use"). -> E311, E113, E601, usage error (exit 2), the `pragma(dynamic)` line.
7. **`E212` versus the grammar.** `grammar.md` §2.4 says `test_item = "test" string_literal block`, but E212 reports a non-literal name, so the parser must accept something wider. -> M1 accepts any expression as the name (assumed from M1).
8. **`json_rpc.sc:45`** `const url: str = cfg["endpoint"].as_str();` takes a `ref(a, Dyn)` of the temporary `cfg["endpoint"]` and stores the `str(a)` in a binding that outlives the statement. Q140 states "no `let` extension" and "a borrow that escapes its temporary's scope is E010"; `Dyn` is `Copy`, not an owner, so whether the temporary rule applies is unclear. The example comment claims the borrow is of `cfg`. -> H11 expects what the compiler decides under Q140; if E010, the manifest says `kind: error` and the example needs a spec or example fix.
9. **Host boundary traps.** `book/ch12-unsafe-ffi-and-dynamic.md:95` says "script traps are caught cleanly at the host boundary"; `language.md` §14.4 and `dyn.md` have traps end the process. -> no catching, a trap aborts.
10. **`pub` functions of a dynamic unit with non-boxable types** and the name table (`dyn.md` §5 "names of the script's `pub` functions"): which functions get an entry and how arguments convert are unspecified. -> table includes functions whose parameters and result are `Dyn`/`bool`/`i64`/`f64`/`str`; others are listed in the build report.
11. **`std/test` implementation language.** `lib/test.md` §9 names `std/process` as the isolation mechanism; M10 uses direct POSIX in libsafec C guarded by `SC_HAS_PROCESS`. Behaviour is as specified; the spec sentence is out of date if `std/process` lacks `fork`/`exec`/`poll`.
12. **`safec run`, the REPL and script mode** (`dyn.md` §3, Q101): not part of the parent plan; unimplemented.
13. **`unit-path` in test ids** (`modules-and-tooling.md` §5: "a test is identified as `unit-path::name`"): the form of `unit-path` (cwd-relative path without `.sc`, or the module path) is unspecified. -> path as given on the command line without `.sc`.
14. **`GC binding` names** (`bindings.md` §4: "exact names and signatures ... are not fixed by a decision yet"): M10 needs a byte-count collected allocation (§4.2). -> resolved: M6's `safec_gc.h` fixes the eight names (`sc_gc_init`, `sc_gc_alloc`, ...); M8 implements them.
15. **How a library function declares its capability use** (Q171, `std/dyn.sc` must mark the GC capability so `--gc-binding=none` is E214 at the use and "linked = selected ∩ used" works): the surface syntax is not fixed in the spec text read. -> assumed from M8.
16. **`Dyn` passed by value to `extern "C"`** relies on matching layouts between `std/dyn.sc`'s `Dyn` and `ScDyn` (D2). If M6's `extern "C"` lowering rejects struct parameters, the internal API switches to pointer parameters (`const ScDyn *`) with no change to the host API.
17. **`DynMap` key-hash.** Not specified; FNV-1a 64 over the key bytes, no seed. A seeded hash is not needed because map order is insertion order, not hash order (Q175).
18. **Q116 as a row** ("diagnostic catalogue"): the observable part is that every code in §15.2 can be produced. M10 only reports (`make echeck`); a gate on it needs a decision on which codes are testable without the unimplemented features of other areas.
