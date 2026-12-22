# M3d stage review (D21, D22)

Scope: the sugar and receiver layer added by M3d (`autoderef`, `adjust`,
`method`, `index`, `index_set`, `range_idx`, `cmp`, `sugar_try`, `sugar_or`,
`sugar_for`, `sat_simple`, `reg_d`), reviewed against the plan's D21 and D22
criteria and the tests merged in D14-D20, D23, D25.

## D21 — Q140, Q139, Q155 against the dumps

**Q140 (comparisons through requirements).** Verified in
`tests/compare/ok_satisfy_partial_eq.hir`, `ok_satisfy_partial_ord.hir` and
`tests/desugar/ok_cmp_req.hir`: `==`/`!=` become `reqcall PartialEq.equals`,
`<`/`<=` become `PartialOrd.lt`/`le`, `>`/`>=` swap the operands and set
`RQ_SWAP|RQ_ORDER_AB`, and `!=` carries `RQ_NEGATE` **only** (the synthetic
`unop !` was removed in c9). A non-place operand becomes
`(temp stmt (call …))`. `ok_cmp_primitive.hir` is the negative control: a
primitive comparison emits **no** `reqcall` and stays `HX_BINARY`, which is why
Requirement 37 exempts that form.

**Q139 (range indexing base rule).** `range_idx.c` resolves the view on the
base type: array → `[]T`, exclusive context or `mut` base → `^[]T` (after c2,
a nameable `slice_mut`), `str` → `str`, library types through
`AsSlice`/`AsSliceMut`/`AsStr` with E505/E506, non-place base E306, constant
bounds range-checked with E300. Goldens in `tests/desugar/ok_index.hir` show
`(view …)` and `(index array …)`.

**Q155 (deref ordering).** `autoderef.c` follows the specified order: the own
type first, then built-ins (`ref`, `mut`, `own`, `gc`, `ptr`, and `[N]T` →
slice view), then **at most one** user `Deref` step, and it never takes a second
one. c10 added `ADJ_VIEW` and `ADJ_USER_DEREF` so an array view and a user
`Deref` are distinguishable from a pointer deref. `tests/methods/ok_deref.craft`
exercises the chain end to end.

Deviations recorded:

- `method.c` keeps its own copy of the walk; `autoderef()` has no in-tree
  caller yet, so the new steps are recorded but not consumed. When `method.c`
  is switched over, the duplicate walk should be deleted.
- No dump prints `AdjStep`, so the adjustment is not visible in a golden.

## D22 — `?`, `or`, `for` against errors.md §2, §8.5, Q85, Q126, Q169, Q185

**§2.1 type sugar.** `T or E` is `Result(T, E)`; `or` chaining in type position
and in expressions is E106, matching "non-associative".

**§2.2 `?`.** Identity is decided before any lookup (Q169): `ok_try_identity`
shows a `Result(i32, bool)` `?` inside a `Result(i32, bool)` function emitting
no requirement call. A differing error type converts through `ErrFrom` (Q126) —
`ok_try_errfrom` satisfies `ErrFrom(AppErr, u8)` and the Err arm re-wraps
through `from_err`; a missing satisfaction is E505 naming
`ErrFrom('<target>', '<source>')` at the `?`. `?` never converts between
`Option` and `Result` (E300, with a message pointing at `ok_or`/`ok`),
`Result(void, E)` is supported, and `?` inside a `defer` body is E300 only.

**§2.3 `or` / `or else`.** The fallback is evaluated only on `Err`/`None` and
yields `T`; `or else (e) { … }` binds the error and its handler is a block
whose `return` leaves the enclosing function, so a diverging handler is dropped
from the arm join. On an `Option` the binder is E300. `or` is the loosest
operator: `o or 1 + 2` parses as `o or (1 + 2)`.

**Q85 (iterator `for`).** The chain is `Iterator(T, ?)` → `IntoIter(T, ?)` →
`Iterator(I, ?)` on `SAT_NOMATCH`/`SAT_WHERE_FAILED`, with `SAT_STUCK` passed
through; `str` iterates its `u8` bytes; an array/slice element binds as `T`
when `Copy` and `ref(_, T)` otherwise, and `^s` binds `mut(_, T)`. A broken
chain is E505 naming `IntoIter(…)`. Per the deviation documented in
`docs/lowering.md`, the loop is **not** desugared at M3: `HS_FOR` survives and
`hir_verify_core` exempts it.

**§8.5 termination.** Not implemented at M3: `decreases` is parsed and ignored,
and the termination obligations belong to M4's law/proof machinery. Recorded,
not silently skipped.

## Defects found by this review and fixed

1. **`or` on a parameter was broken.** `fn f(o: Option(i32)) -> i32 { return o
   or 1; }` failed with `variant 'Some' expects 1 payload value, found 0`,
   because an enum reached through a *parameter annotation* never went through
   `tc_item_enum`, so its payload `HirTy.ty` stayed NULL and the arm builder saw
   a `void` payload. `ty_elab`'s ADT path now elaborates an enum's payloads on
   use, in the **declaring** unit (elaborating them in the using unit picked the
   wrong parameter index and turned `Err`'s `bool` payload into `T`).
2. **The prelude requirement was misnamed.** The spec says `ErrFrom(E, F)`
   throughout; the prelude said `ErrorFrom(T, E)`. Renamed, argument order kept.
3. **`IntoIterator` was misnamed.** Q85 and the whole `spec/lib` tree say
   `IntoIter(C, I)`. Renamed in the prelude and in the checker.

Gates after the fixes: `make`, `make hdrcheck`, full `make test` (558 passed,
0 failed, 4 xfail), CLI 38, and `ci.sh` ok on gcc/clang × debug/opt.
