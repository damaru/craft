# Proposal: Structural Equality of Aggregate Compile-Time Values

Status: **Decided: Option A (2026-12-04)**
Affects: `spec/rules.md` §C.3, §C.5, §B.8, §B.9; `spec/language.md` §3.2, §4.3, §4.3a, §4.3b, §4.4, §9.8.

## Problem

§C.3 says normal forms "are compared structurally, up to renaming of bound variables". §3.2 of `spec/language.md` admits structs, enum variants, fixed arrays and read-only slices as compile-time values, and §C.5 excludes only `unsafe`, foreign code, `ptr`/`own`/`gc` values, allocation, `mut` writes, `var` globals and floats. So `eq` can be applied to aggregates, and the worked examples already evaluate over `[N]i32` and over slices (`is_sorted(xs)`, `sort_sorted`).

Nothing defines what "structurally" means for those values:

1. **Arrays:** is the length part of the value, and are elements compared left to right? Does `[3]i32{1,2,3}` equal `[3]i32{1,2,3}` produced by a function? (Presumably yes, but "structural" must say it.)
2. **Structs:** by field order, by field names, or by the declared order? Trailing zero fields?
3. **Enums:** tag first, then payload; and how a payload of aggregate type compares.
4. **Slices and `str`:** by borrowed contents at the moment of comparison, or by pointer plus length? Pointer identity would make many true equalities unprovable and depends on allocation, which §C.5 bars.
5. **Cost:** element-wise comparison is O(n) and must be charged to the fuel budget; §C.3 does not say so.

The alternative reading, that `eq` is only for primitives and enum tags, is not stated either, and would make `law sort_sorted` in §B.8 invalid as written (it applies `is_sorted`, a function over a slice, so it does *not* use aggregate `eq`; but nothing stops a user from writing `eq([]i32, a, b)`).

## Options

### A. Structural by contents, with type

Two values are equal when they have the same type and: primitives compare by value; arrays by length then elements in order; structs field by field in declaration order (all fields are present, so no trailing-field question); enums by tag then payload; slices and `str` by length then elements/bytes. Never by pointer identity. Cost is charged to the fuel budget.

- Pros: makes `eq` a congruence, so `cong`-style library lemmas work; matches how a reader expects `eq` on `[N]i32` to behave; no dependence on allocation.
- Cons: O(n) comparison must be in the trusted core (and in `judge`); a slice's equality depends on the memory it borrows, so the same slice value can compare differently at two points in a proof — acceptable for compile-time values but must be stated.

### B. Restricted to primitives, `bool`, `char` and enum tags

`eq` over aggregates is an error; aggregate equality is a library predicate (`same_elements`, `is_sorted`, `is_perm`) proved by induction.

- Pros: core stays tiny; aggregate reasoning is explicit and visible in the proof; no O(n) core comparison.
- Cons: `eq` becomes a partial constructor with a type-directed restriction the user must know; §3.2's aggregate compile-time values are then only useful as arguments to functions, not as `eq` subjects; needs an error code for the restriction.

### C. Canonical serialisation

Compare by a canonical byte sequence of the normal form.

- Pros: one comparison routine for all aggregates.
- Cons: makes layout (§14.3 is implementation-defined) part of proof meaning; padding and field order leak into equality; rejected.

## Recommendation

**Option A**, with these statements in §C.3:

- comparison is by type, then recursively by normal form of each element/field in declaration/iteration order, never by pointer identity;
- neutral aggregates compare structurally as well (e.g. `[3]i32{x, 1, 2}` equals `[3]i32{x, 1, 2}` for free `x`);
- `union` and any aggregate containing a non-C.5 type (`own`, `gc`, `ptr`, `f32`, `f64`, `union`) are excluded from `eq` (same C.5 error as using those types directly);
- the length of an array is part of the type, so equal types imply equal lengths; the length of a slice or `str` is compared as data;
- the comparison costs fuel, charged per element/field compared;
- `eq` over a slice compares the borrowed contents at the time of comparison (C.5 bars writes through `mut` in proofs, so a slice's contents are immutable within a proof def).

Option B is defensible if the core size is the priority; it then needs an explicit statement that `eq` on aggregates is an error, and §3.2 should say aggregates are compile-time values only as arguments to pure functions.

## Spec changes required

- §C.3: the paragraph on structural comparison, expanded per the recommendation.
- §C.5: note that a slice value in a proof is read-only by construction.
- §B.8: unchanged if option A is taken; if B is taken, check that no example uses aggregate `eq`.
- `spec/language.md` §3.2: reference the comparison rule from the compile-time value list.