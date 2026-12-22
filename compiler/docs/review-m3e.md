# M3 milestone close-out (M3e)

M3 is "core types": the type layer (M3a), the typer (M3b), patterns,
closures and builtins (M3c) and sugar, receivers, indexing and `for` (M3d).
This document closes the milestone: it maps the plan's 55 requirements onto
the evidence that exists, and states what is deferred and to which stage.

Gate at close-out: `make`, `make hdrcheck`, full `make test`
(**559 conformance passed, 0 failed, 4 xfail**, CLI 38),
`sh ci.sh` green on gcc/clang x debug/opt, and
`STRICT=1 DUE=M3 sh tests/qcheck.sh` exit 0 (66 rows covered, 1 waived:
Q179, integer methods, see below).

## Requirements 1-12: representation and inference

| # | Status | Evidence |
|---|---|---|
| 1 | met | `test_ty_intern`: 10k random types built twice, pointer-equal |
| 2 | met | `types.h` kinds; a closure is `ref`/`mut`/`own`/`gc` of a function type (`tests/closures/ok_kind_*`) |
| 3 | met | `types/err_e300_c_int`, `err_e300_c_long`, `ok_c_prims` |
| 4 | met | `shape` in the intern table; `test_ty_print`, `test_unify` (regions ignored) |
| 5 | met | `test_ty_print` (one golden per kind) |
| 6 | met | `test_ty_traits`: 65 triples, Q77/Q52/Q75 lists, `pragma(no_copy)` |
| 7-8 | met | `test_unify`, `tests/infer` (defaulting, E313 incl. C99 minimums) |
| 9 | met with a deviation | E311 covered; scheme variables left free for M4 by design |
| 10 | met | `infer/err_three_errors` (three diagnostics, line order) |
| 11 | met | `flow/ok_diverge_*`, `desugar/ok_cmp_req` |
| 12 | met | `infer/ok_holes`, `ok_body_determines_types`, `err_e305_omitted_mode` |

## Requirements 13-19: declarations, aggregates, literals

13 met (`tests/demand`: `when`, array length, re-entrant item type), with one
**deviation**: M2's `demand` never sets `DS_TYPE_RESOLVING`, so a re-entrant
`NEED_TYPE` cycle is caught by the 256-frame cap rather than immediately.
14-19 met (`tests/aggregates`, `tests/types`), with one **deviation**: the
unqualified prelude variants `Some`/`None`/`Ok`/`Err` resolve only in patterns
and variant construction, not as bare path expressions (E200).

## Requirements 20-23: operators, casts, borrows

20-23 met (`tests/ops`, `tests/compare`, `types/ok_cast_rows`,
`ops/ok_borrow_q122`). `cast_class` still lacks a `TY_FN -> TY_FN` row, so a
capture-free closure cannot be cast to a plain function pointer and
`closures/err_e016_capture_to_fn` stays xfail.

## Requirements 24-27: control flow and patterns

24-26 met (`tests/matchval`, `tests/patterns`, `tests/exhaust`,
`tests/nonexh`); E303 is a warning per §15.2 (12 warn fixtures).
27 met except `defer (e)`: the builder drops the binder name, so the binder can
be bound in principle but is not declared anywhere; only the `Result`-shape and
jump-out rules are checked.

## Requirements 28-33: closures, calls, receivers, deref, indexing, comparisons

28-33 met (`tests/closures`, `tests/builtins`, `tests/methods`, `tests/index`,
`tests/desugar`, `tests/compare`). Deviations: `gc.*` is not implemented
(E200 at resolution); a capturing closure's capture set is recorded but not
printed by the dump; `method.c` keeps its own autoderef walk (`autoderef()` has
no in-tree caller).

## Requirements 34-36: result sugar and `for`

34-36 met (`tests/sugar`, `tests/flow/ok_for_user_iter`). The iterator `for` is
**not desugared** at M3 — `HS_FOR` survives and `hir_verify_core` exempts it —
because placing `next()`, the `Some`/`None` test and the break edge is M5's SIR
builder's job (documented in `docs/lowering.md`).

## Requirements 37-41: output, tests, process

37 met: `hir_verify_core` enforces `TF_HAS_VAR` groundness and the elimination of
`HX_OR`/`HX_ORELSE`/`HX_TRY`/`HX_SLICEOP`, skipped on a unit that already has
errors, with four documented exemptions.
38 met: `craft --check --dump-hir FILE` plus 46 typed-HIR goldens (44 in
`tests/goldens`, 2 in `tests/types`).
39 met: every required code has an `err_` test (audited: E003 6, E014 1, E016 1,
E018 2, E204 5, E300 68, E301 11, E302 13, E305 2, E306 2, E307 1, E308 6,
E311 4, E312 2, E313 2, E314 2, E315 2, E319 4, E322 1, E505 4) and E303 has 12
warning fixtures; `tests/qrows.d/M3.txt` declares the typer-observable rows due
M3.
40 **deferred**: `spec/examples/print.craft` needs M2's `comptime fn print*` expansion,
i.e. M2e. It is M3e task E08 and runs when M2e lands.
41 met: `ci.sh` green on gcc/clang x debug/opt, and every build carries
ASan/UBSan.

## Requirements 42-49: hooks for later milestones

42-43 met (`test_tc_hooks`, `test_tc_hooks_sugar`): `param_use` from unary,
binary, field, method, index, `for` and deref; `tc_check_fn_body` under
`tc_set_genv`; the param oracle; every `DynHooks` entry with counters;
`DK_TEST` gated on `test_mode`.
44 met: `ty_is_gc_carrying` (traits), `tc_layout_ops` (`layout_ops.c` + `test_layout_ops`),
and `tyfix.h` as the shared fixture.
45 met: no weak symbols remain in our own objects (`nm build/craft` shows only
libc boilerplate); the M3c capture bug was exactly a weak reference and was
fixed by making the reference strong.
46 met: `HK_BORROW_CORE` origins print (`user`, `recv`, `index`,
`arg-reborrow`, `deref-call` all appear in goldens) and a user-written
comparison now carries `RQ_USER_WRITTEN`, printed as `user-written`.
47 met: `TY_ADT` carries const arguments (`types/ok_*`, `ct/*`).
48 **deferred**: `std/dyn` does not exist yet, so `ADF_GC_CARRYING` for
`Dyn`/`DynList`/`DynMap` has no unit to fire on; `adt_host` implements the rule.
49 met: `ct_fold_float` folds and M3 stores no value (`tests/ct`).

## Requirements 50-55: adopted proposals

50 met: `tests/typeof` (E323 reachable; E324 has no test because a signature
cannot yet spell a non-elided region; E325 covered by the demand cycle).
51 met: `tests/enumrepr` (E326-E329, discriminants, `from_int`, Zeroable).
52 met: `tests/vec`, `tests/vecmethods` (E330, lane rules, the whole method
table, E331, `needs_unsafe` flags).
53 met: `tests/lifetime_use` (E332).
54 **deferred**: the prelude has no `Held` yet (M4's prelude work), so
`ADF_HELD` is implemented in `adt_host` but unreachable from source.
55 met: `test_cterm_arith` (polynomial normal form, neutral nodes, pointer
equality, E300 on overflow).

## What M3 does not close, and where it goes

| Item | Stage |
|---|---|
| E324's positive test, `Held`, `gc.*`, integer methods (Q179) | M4 / M2b prelude |
| `DS_TYPE_RESOLVING` on demand; duplicate-`HirDef` identity at the M2 predeclare site | M2 (small fixes) |
| `TY_FN -> TY_FN` cast row (E016) | M3a `traits.c` (small fix) |
| `HS_FOR` desugaring, `defer (e)` binder, capture set in the dump | M5, M1 builder, M3 dump |
| `spec/examples/print.craft` (requirement 40 / E08) | M2e |
| `std/dyn` GC-carrying check | M2's std tree |
