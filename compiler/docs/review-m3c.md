# M3c stage review (exhaustiveness, Q173, closures)

Reviews C22 and C23 of the M3 core-types milestone, done against
`spec/language.md` §8.4, §15.2, §7.6, §9.5, §4.6, `spec/borrow-checker.md`
§10.6 and Q84/Q123/Q173, with the behaviour verified by compiling real
programs with `safec check`.

## C22 — exhaustiveness diagnostics and Q173

### Fixed during the review

**E303 was an error, not a warning.** `spec/language.md` §15.2 and
`requirements.md` FR-14.5 / AC-14.3 define E303 (a redundant `default` arm, or
an arm after a catch-all) as a *warning*, but `pat_dpat.c` reported it through
`tc_err`, so a valid program with a redundant `default` exited 1. Added
`tc_warn()` (severity warning, no error count) and used it for both E303 sites.

    match e { E.A => 1, default => 2, _ => 3 }
    warning: E303: default arm is redundant          exit 0

    match x { 1 => 10, 1 => 20 }                     (no default, i32)
    error:   E302: match is not exhaustive; missing i32 -2147483648..=0, ...
    warning: E303: arm 2 is unreachable              exit 1

The five `tests/exhaust/err_e303_*` fixtures became `ok_e303_*` with a
`// warn:` line; `err_e303_duplicate` keeps its genuine E302 and now expects
both. `tests/patterns/err_e303_duplicate_literal` likewise became a warn case.

### Verified behaviour

- E302 names every missing variant (`match` on a three-variant enum omitting
  one reports `missing E.C`).
- Integer complements are correct: covering `0..=127` and `128..=254` on a `u8`
  reports `missing u8 255..=255`, and covering `0..=255` reports nothing.
- Negative and inclusive range arms are accepted (`-1 => ...`, `0..=127 => ...`).
- Guards never count as coverage; a guarded arm needs a catch-all.
- E322 (foreign match on a `non_exhaustive` enum without a catch-all) works
  across a unit boundary, and only outside the declaring unit (Q173),
  because `pragma(non_exhaustive)` now reaches `HirDef`
  (`ADF_NONEXH_OUTSIDE`) — the aggregate-pragma fix in 780258e.

### Documented deviations, not fixed

1. E302/E303 are positioned at the `match` expression, not at the offending
   arm or the redundant `default`. The wording names the arm ("arm 2 is
   unreachable"), but the position does not point at it.
2. A `bool` literal pattern is rejected at parse time as a reserved word
   (E113), so an E302 for a non-exhaustive `bool` match cannot be produced
   (`tests/exhaust/err_e302_bool_missing` is xfail for this reason).

## C23 — closure typing

### Verified behaviour

| Rule | Evidence |
|---|---|
| five kinds (plain, `ref`, `mut`, `own`, `gc`) | `tests/closures/ok_kind_*`; the typed dump shows `ref(_, (i32) -> i32)`, `mut(_, …)`, `own(…)`, `gc(…)`, and a bare `(i32) -> i32` for a capture-free literal |
| a closure type is a *type constructor applied to a function type* (Q123), never a pointer to a function-pointer variable | dumps above; a capture-free literal satisfies a `(i32) -> i32` parameter (`ok_fn_expected`) |
| `&f` on a function pointer yields a closure with a null environment | `const h: ref((i32) -> i32) = &g;` exits 0 and calls through |
| capture modes follow the kind (Q84/§7.6) | implicit capture records `copy` for a `Copy` read, `move` for a non-`Copy` by-value use, exclusive borrow for a write; `tests/closures/ok_implicit_capture` |
| an explicit list must agree with the kind and the body | `use [^n]` on a `ref` closure reports E300 naming both modes and E018 "an exclusive capture does not fit a shared closure" |
| E014 | `use [&n]` on an `own` closure reports "a borrow cannot be captured by an own or gc closure" |
| E016 | a capturing literal where a plain function type is expected reports "a closure that captures is not a plain function pointer" — in a declaration *and* in argument position (fixed in cb00c9b) |
| a capture list is written between the parameters and `->` | `() use [^c] -> i32 => …` |

The capture analysis itself is exercised by `tests/unit/test_capture.c` and by
the area; it is linked for real since the weak-reference fix in cb00c9b.

### Documented deviations, not fixed

1. E016 needs a `TY_FN` → `TY_FN` row in `cast_class`, which does not exist, so
   a *cast* of a capturing closure to a plain function pointer reports E314
   first. The direct case (a literal in a function-typed position) is covered.
2. The HIR dump prints a closure's type but not its capture set, so the
   captures are only observable sideways (through the mode recorded on the
   local, and through E018/E300 diagnostics).
3. A closure literal with an explicit return type in argument position
   (`run((x: i32) -> i32 => …)`) is parsed as a type argument and reports
   E114; the tests use the expected parameter type instead.
4. Contravariance in parameters and covariance in the result and region
   (Q123/§10.6) belongs to the borrow checker's region subsumption (M5) and is
   not type-checked here.

## State after the reviews

`make`, `make -C compiler hdrcheck` and the full suite pass; 469 conformance
cases pass with four xfails, each of which is one of the deviations recorded
above or a known gap of a later milestone (E606 item/CT cycles, the grammar
pragma fixture).
