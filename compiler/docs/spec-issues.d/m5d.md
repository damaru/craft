# M5d spec-issues fragment (ISS-454)

Findings and decisions of the M5d closures/intrinsic-rules/goto/unsafe/
Send-Sync/GC-roots/events stage (`docs/plans/compiler-m5-sir-borrowck.md`,
tasks d01-d20 and d40-d50). `e60` merges this fragment into
`compiler/docs/spec-issues.md`; entry numbers are local to this fragment
until that merge, continuing after SI-092 in `m5a.md`.

## SI-093. M5d stage review: coverage, verified tests and residual baseline (ISS-454)

Status: decided 2026-12-18

Spec: plan Design items 20-26 and 33, rows d40-d50; `compiler/docs/testing.md`;
`compiler/docs/spec-issues.md` SI-075/SI-091/SI-036.

Implementation covered by the review:

- **Send/Sync (`sendsync.c`, `sendsync_check.c`, `tab/sendsync.def`).** The
  13 structural rows of concurrency.md §3 are represented in the table and
  exercised in `test_chk_sendsync.c` (every row, nested aggregates/arrays/
  tuples/enums/recursive ADTs, `Task(s,T)`, guards, `Cell`/`RefCell`/`Rc`,
  `dyn_*` bounds, explicit `unsafe satisfy Send/Sync` and its propagation
  through a containing aggregate/borrow, the M4 `GenHooks` installation and
  multiple E304 violations in one hand-built `IN_TASK_START`).
- **Unsafe boundary, target features and setjmp (`unsafe.c`,
  `unsafe_setjmp.c`, `unsafe_ops.def`).** `test_chk_unsafe.c` now exercises
  every operation class both outside and inside `unsafe`, including
  `SCK_BORROW_TO_RAW` and `SCK_OTHER` pointer reinterpretation, all
  `IF_UNSAFE` intrinsic rows, `var` global read/write/borrow vs `const`,
  unsafe markers carried across a terminator, the `target_features` target/
  caller-superset/in-unsafe cases, and an `unsafe fn` body proving that the
  body is not an unsafe region. The E407 position/transparent-unsafe/owner/
  `defer` rules are covered in `test_chk_unsafe.c` and in the new
  `tests/unsafe/` fixtures.
- **Facts (`facts.c`, `facts_dump.c`).** The new `test_chk_facts.c` covers
  two-phase Mut loan events at the activation call terminator, raw exposure
  from both `RV_CAST` and `raw_ptr`, unsafe enter/exit markers, closure and
  task capture Mut loans, CSR ordering, deterministic dump, block-entry
  replay of ownership and loans (including RV_CLOSURE moves and a deref
  kill) and natural-loop invalidation from statements and call terminators.
  The earlier `test_m5d_facts.c` remains as the d19/d20 dump/kill suite.
- **Conformance wave d43-d49.** New `tests/unsafe` fixtures cover review6
  R6-08 (3) and R6-14 call (2), E400 variants (extern call, unsafe-fn body,
  raw-to-owner conversion, union read, volatile write, reinterpret cast),
  E401 globals and Q143 drop behavior, E403 goto variants and goto exit
  drops, E407 setjmp forms, E400 vec-unchecked and target-features forms.
  New `tests/borrow` fixtures cover E013 (owner payload in `gc`), E320/E013
  arena calls and the drop-free accept side; `tests/borrow/*.pending` park
  the E304/scope cases with `// skip: needs M9`. New `tests/sir` closure
  goldens cover `ref`, `mut`, `own`, `gc` and a multi-entry capture list.

Commands run at review time (branch `safec-m5-d40`, base `4444bf8` plus the
task changes):

- `make -C compiler -j8` — pass (`-std=c11 -Wall -Wextra -Wpedantic -Werror`
  with ASan/UBSan; no leaks).
- `make -C compiler hdrcheck` — pass.
- `make -C compiler test-unit -j8` — **171 passed, 0 failed** (includes the
  new `test_chk_facts`, and the extended `test_chk_sendsync` /
  `test_chk_unsafe`).
- `sh compiler/tests/run.sh unsafe sir borrow` — **115 passed, 0 failed**
  (unsafe 58, sir 38, borrow 19).
- `sh compiler/tests/run.sh --selftest` — all nine runner selftests ok.
- `make -C compiler qcheck` — exit 0, no unknown rows (rows: 205 total,
  125 covered, 80 untested; the pre-existing `// q: Q143 Q401` typo in
  `tests/sir/ok_global_var.sc` was corrected to Q53 with the same header
  length so the SIR golden offsets stay unchanged).
- `sh compiler/tests/run.sh -j 8` — **1315 passed, 18 failed, 0 skipped,
  0 xfail**. The 18 residual failures are all pre-existing and outside M5d
  diagnostics (none is E304/E400/E401/E403/E407):
  - E399 SIR verification after the builder (M5a/b builder or generic-body
    lowering): `builtins/ok_from_int`, `generics/ok_for_iterator_next`,
    `generics/ok_index_constraint_has`, `generics/ok_iterator_next`,
    `generics/ok_out_two_improve`, `generics/ok_qualified_op`,
    `generics/ok_qualified_op_user_requirement`,
    `generics/ok_unqualified_req_op`, and `scripts/ok_map_check`
    (`spec/examples/map.sc` `slot_of`/`hash_key`).
  - E002 ownership false positives on generic bodies (M5b/M3 boundary):
    `generics/ok_add_constraint`, `generics/ok_generic_construct`,
    `generics/ok_index_generic_types`,
    `generics/ok_methods_generic_type`, `generics/ok_smoke_generic_fn`.
  - E010 lifetime inference in an M3 method body: `methods/ok_str_result`.
  - C-emission name collision and a where-body E399:
    `stdlib/ok_std_user_error`.
  - ASan stack overflow in recursive GC-carrying ADT classification:
    `types/ok_rec_adt_indirect`.
  Eight earlier E400 false failures (cinclude/quote/resolve tests calling
  foreign functions without `unsafe`) were fixed by wrapping the calls in
  `unsafe`, per §12.2.

## SI-094. `--target-key=K=V` was documented in M2's plan but not implemented (ISS-454; Q204, Q202)

Status: decided 2026-12-18 (driver gap fixed here)

Spec: `spec/memory.md` §3, `spec/modules-and-tooling.md` §5, Q158;
`docs/plans/compiler-m2-resolve-modules-ct.md` b21 lists
`--target-key=K=V` overrides; M5d d49 uses
`--target-key=features=avx2,fma`.

Reading implemented: `Options` in `src/driver/options.h` had `--ptr-bits`
but no `target_keys`, and no option row existed. `options.c` now has a
repeatable `--target-key=K=V` row, and `cmd_target_cfg` applies every
override through `tcfg_set` after the host defaults, `--release`,
`--freestanding`, `--test-mode` and `--ptr-bits`. A malformed key/value is
a usage error (exit 2). Because `tcfg_set` allocates lists/strings, all
three commands that build a `TargetCfg` (`check`, `compile`, `build`) and
the error paths of `cmd_target_cfg` now call `target_free`; this keeps the
ASan leak checks clean.

Assumption: the M2 plan's other target-file overrides named in SI-044
(`--endian`, `--usize-bits`, named binding options) remain unimplemented;
only `--target-key` is added because d49 requires it.

## SI-095. Imported compiler-provided unit stubs lost `provided`, so `std/setjmp` intrinsics became foreign calls (ISS-454; Q157, E407)

Status: decided 2026-12-18 (M2/M5 boundary bug fixed)

Spec: `spec/modules-and-tooling.md` §5, `spec/lib/setjmp.md`,
`spec/language.md` §3.1/Q147; plan `check/tab`, d15/d16.

Reading implemented: `exports_from_sci` builds `HirDef` stubs in a fresh
`HirUnit` but never copied `mod->provided` to `e.unit->provided`. A unit
imported from its `.sci` therefore had `unit->provided == false` even when
`modules_load` had read `(provided yes)`. `build_call.c:def_intrin` tests
`d->unit && d->unit->provided || d->flags & DF_INTRINSIC`; a bodiless
`pub unsafe fn setjmp` has `DF_UNSAFE` but not `DF_INTRINSIC`, so the call
lowered as `CL_FN` (a foreign/unsafe call) instead of `CL_INTRINSIC
IN_SETJMP`. E407 checks never ran and the call carried the wrong lowering.
`exports.c` now sets `e.unit->provided = mod->provided`.

Notes:

- `std/setjmp.sc` itself is M6's unit (SI-036); M5d's E407 conformance
  fixtures use a test-local stub at `compiler/tests/lib/std/setjmp.sc`
  reached with `-I tests/lib -I compiler/tests/lib`. The current
  `mod_path_is_toolchain` heuristic classifies any path whose directory
  ends in `/std` or `/prelude` as provided; the stub relies on that
  heuristic. When M6 adds the real `compiler/std/setjmp.sc`, the fixtures
  can drop the test-local stub and flags.
- The same flag gap would affect any other intrinsic declaration imported
  from a compiler-provided unit through its interface; the one-line fix is
  in the shared export path, not in setjmp.

## SI-096. GC/arena conformance stand-ins and M3/M6/M8 boundary gaps (ISS-454; Q55, Q127, Q143)

Status: open (boundary notes for d44/d48/e60)

Spec: `spec/language.md` §11.4, `spec/memory.md` §1,
`spec/lib/arena.md`, `spec/lib/setjmp.md`.

Reading implemented and test coverage:

- `gc(own(i32))` and `gc(Holder)` with an owner field are E013 at the
  type use; `tests/borrow/err_gc_owner_payload.sc` asserts both. A
  drop-free `gc(i32)` shared borrow/read is accepted
  (`ok_gc_no_owner.sc`).
- M3 has no Q166 associated-function resolution for the builtin type
  constructor `gc` (`src/sema/builtin_ty.c` says `gc.new(x)` stops at E200
  before a builtin rule). Consequently the M5d conformance tests cannot
  construct a `gc(T)` value with `gc.new`/`gc.zeroed`/`gc.try_new`, and
  `gc.from_box` is likewise unreachable from `.sc`. The d48 tests use `gc`
  only as parameter/local types and for E013/E320 type-level checks; the
  value-level GC rules remain unit-tested (`test_chk_gcroots.c`).
- E012 (`free` applied to a `gc` value) still cannot be observed from a
  `.sc` fixture because M3 types `free` as taking `own(T)` and reports
  E300 first (the same boundary recorded for M5b in `m5b.md` SI-073). The
  d48 E012 expectation is therefore covered by `test_chk_gcroots.c`, not
  by a conformance `err_e012_*` fixture.
- `std/arena.sc` is the real library unit's job (M8, currently blocked in
  `compiler/docs/stdlib.md`). The d48 arena fixtures use the test-local
  stub `compiler/tests/lib/std/arena.sc` with `-I tests/lib -I
  compiler/tests/lib`; `gcroots.c` recognizes `Arena.alloc`/`alloc_slice`
  by the qualified name and accepts the stub because its path contains
  `std/arena`. `alloc` E320 (`own(i32)`) and E013 (`gc(i32)`) are asserted,
  plus a plain `alloc(i32)` accept. `alloc_slice` first requires
  `Zeroable(T)` (E505 for `gc(T)`), so the GC arena E013 case is tested
  through `alloc`; an `Option(own(i32))` `alloc_slice` E320 case is not
  written because the allocator stub's body is `unreachable()` and the
  type is only needed at the call; the covered `alloc` E320 already
  exercises the same `needs_drop` predicate.

## SI-097. Facts replay remains entry-only and may over-report loans (ISS-454; §10.12 phase 6, SI-080)

Status: open (M5e e21 handoff)

Spec: `spec/borrow-checker.md` §10.12 phase 6; plan Design "The M7 event
interface"; `m5c.md` SI-080.

Reading implemented: `facts_build` scans events and precomputes loop
invalidation from the final numbered SIR; `facts_state` and
`facts_loan_live` copy the block-entry tables from `OwnInfo`/`LoanFlow`
and replay statements to the queried point. `test_chk_facts.c` verifies the
event kinds, activation timing, capture loans, raw exposure, CSR ordering,
dump determinism, replay and loop roots.

Assumptions / gaps (unchanged from SI-080, now covered by new tests):

- `facts_loan_live` replays `RV_REF` creation and deref-prefix kills but
  not the per-point solved-region filter; a loan created inside a block can
  be reported live after its solved region ends. e21 must reconcile this
  (replay the region value, store per-point loan sets, or expose that M7
  must also consult `BodyFacts`/`SirLoanInfo`).
- `facts_build(NULL, body, NULL, NULL)` remains valid for unit tests and
  means "zero entry tables, empty loan flow", not a complete M7 fact set.
- `facts_state` replays assignment/move/free/drop/consume and `RV_CLOSURE`
  operands; call-terminator transfers are reflected in successor block
  entries, so a query at the call point sees the pre-call state. This
  matches "State[P] before the point executes".
- Loop invalidation collects the natural loop of back edges and includes
  call-destination assignments and activated Mut loans (the new
  `test_chk_facts.c` covers both); condition-provenance fields on SWITCH
  are populated by the builder and are not additional M5d fact events.

## SI-098. Unsafe/goto/setjmp review notes and remaining diagnostic gaps (ISS-454; §8.6, §12.2-§12.4, §15.2)

Status: decided 2026-12-18 (with open M3 gaps)

Spec: `spec/language.md` §8.6, §12.2-§12.4, §15.2; `spec/errors.md` §5;
`spec/control-flow.md` §1.

Reading implemented:

- **E400.** All `unsafe_ops.def` rows are reachable from hand-built SIR
  and the source fixtures: unsafe/foreign calls, raw dereference (also
  through indexing), pointer arithmetic, ordered pointer comparison,
  pointer-to-borrow/owner conversion, reinterpretation casts, union field
  read, volatile read/write, unchecked element access, asm, unchecked vec
  load/store and target-features calls. The body of an `unsafe fn` is not
  an unsafe region (unit test plus `err_e400_unsafe_fn_*`/`ok_e400_unsafe_fn_block`).
- **E401.** A `var` global read/write/borrow outside `unsafe` is E401; a
  `const` global is readable/borrowable in safe code; globals are never
  dropped at exit while an overwriting assignment to a `var` global drops
  the old value (`ok_global_never_dropped`, `ok_global_overwrite_drop`).
- **E403.** `goto` outside `unsafe` is reported by M3; the builder reports
  a forward jump into an owner's scope, forward/backward over a `defer`,
  backward over an owner declaration, and a jump to a sibling block's
  label. Leaving an inner block runs its owner drops/defer copies on the
  exit edge (`ok_goto_runs_drops.drops`).
- **E407.** `setjmp` outside the allowed controlling-expression/statement
  positions, an owner local or `defer` in the same function, and a
  non-transparent `unsafe` block are E407; transparent `unsafe { setjmp }`
  forms are accepted (`err_e407_setjmp_*`, `ok_setjmp_*`). The fixture
  stub is described in SI-095.
- **asm variant.** `asm(...)` parses (`grammar/ok_stmts.sc`) but lowering
  is M6 (E499 in `grammar/unsup_asm.sc`); the E400 asm row is covered by
  hand-built SIR in `test_chk_unsafe.c` only.

Remaining gaps (not closed by M5d tests):

- **Undefined `goto` labels.** M3 does not resolve labels or reject an
  undefined label; the builder leaves a structurally valid trap and reports
  no diagnostic (`test_m5d_goto.c` documents this). A later sema pass
  should report the unresolved label.
- **`goto` scope diagnostics depend on the builder's lexical notes.** The
  builder handles the shapes the unit tests cover, but M3 still does not
  resolve `goto` targets, so malformed label uses outside those shapes may
  silently fall back to the placeholder trap.
- **`longjmp` has no position rule of its own:** E400 covers calls outside
  `unsafe`, and the C99 position restrictions are for `setjmp`; the
  owner/defer ban is function-wide once any `setjmp` is present. Q186's
  `longjmp` preconditions remain caller obligations, not E407.

## SI-099. Send/Sync closure captures and top-level `const` Sync handoff (ISS-454; Q57, §10.9)

Status: open (e22 handoff; no M5d conformance E304 yet)

Spec: `spec/concurrency.md` §3, `spec/borrow-checker.md` §10.9;
plan Design item 23; d16/d17/d40.

Reading implemented: `sendsync.c` answers the structural table for types;
a non-GC closure type is accepted structurally because `TyView`/`Type`
carry only the signature, and `sendsync_run` checks every task capture
operand and the child/result value at `IN_TASK_START`. The unit tests cover
`ref`/`mut`/`own`/`gc` closure values, all table rows, explicit `unsafe
satisfy` and E304 naming value/type/reason.

Gaps:

- **Top-level `const` must be `Sync` (E304)** is a unit-level declaration
  obligation assigned to `unit_checks` (e22); `stub_unit.c` is still a
  no-op, so no `.sc` fixture can assert it yet. The `sendsync_run` body
  check intentionally does not report it per referencing function.
- **Task surface is M9's.** M9 lowers `scope`/`start`/`spawn` to
  `IN_SCOPE_*`/`IN_TASK_START`; the E304 conformance cases are parked as
  `tests/borrow/*.pending` with `// skip: needs M9` (and are not enumerated
  by the runner until renamed to `.sc` by M9's G18). Until then E304 is
  covered by hand-built SIR in `test_chk_sendsync.c`.
- **GC binding Send/Sync override.** `tab/sendsync.def` has the
  `SS_F_GC_BINDING` flag, but no thread-aware binding override is modelled
  in the structural engine; a GC-carrying type is always `Send == false`,
  `Sync == false` unless explicitly satisfied. This matches the default
  binding and Q55; a future binding-provided answer is not wired.
- **Closure capture modes inside nested closures.** The task capture check
  inspects the immediate `IN_TASK_START` operands; captures already
  flattened into the child closure's own capture list by M9 are not
  re-walked. Type-level non-GC closures still answer Send/Sync yes.
