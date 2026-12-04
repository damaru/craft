# Proposal: Which Index Requirement a Subscript Uses

Status: **Decided: Option C with Option B coherence (2026-12-04)**
Affects: `spec/language.md` §7.1, §4.3; `spec/rules.md` §B.7, §H.2, "Still open".

## Problem

`spec/language.md` §7.1 now defines four related requirements:

- `Index(T, K, V)` — `get` returns `V` by value;
- `IndexRef(T, K, V)` — `get` returns `ref(a, V)`;
- `IndexMut(T, K, V)` — `get_mut` returns `mut(a, V)` (added for `^a[i]` and `a[i].f = v`);
- `IndexSet` — `x[k] = e` writes through the index.

§7.1 gives no priority when a type satisfies more than one. `rules.md` "Still open" already flags `Index` against `IndexRef`; with `IndexMut` in the language the question is now three-way, and `x[k] = e` must choose between `IndexSet` and `IndexMut`.

Arrays, slices and `str` sidestep the question because their satisfactions are prelude-only (§G.4.0), but a user struct with an array field, or a new container type, must pick, and a reader must know what `x[k]` means for it.

## Options

### A. Context chooses, by a fixed priority

Reading `x[k]` prefers `IndexRef`, then `Index`; exclusive contexts (`^x[k]`, or an assignment target) prefer `IndexMut`; `x[k] = e` prefers `IndexSet`, then `IndexMut`.

- Pros: one syntax, no annotation; the common case (a borrow) is what a reader expects; a copy is used only when no borrow exists.
- Cons: implicit preference, which design rule 2 discourages; whether a program compiles depends on which satisfactions happen to exist elsewhere; a type that satisfies both gets a silently different meaning for the same syntax.

### B. Coherence: at most one `Index*` per `(T, K)`

Extend H.2 to the four requirements: a type may satisfy at most one of `Index`, `IndexRef`, `IndexMut` (and `IndexSet` independently) for a given key type. A second satisfaction is an error, as for any requirement, and the existing coherence rules apply.

- Pros: no priority rule; every `x[k]` has exactly one meaning; errors are explicit and local to the satisfaction.
- Cons: a container cannot offer both a copy and a borrow view; `IndexSet` as a separate requirement would still coexist with `IndexMut`, so its own rule is needed.

### C. Syntax selects the requirement

`x[k]` means `Index`; `&x[k]` means `IndexRef`; `^x[k]` means `IndexMut`; `x[k] = e` means `IndexSet`. A missing satisfaction is an error that names the operator and the requirement.

- Pros: fully explicit (design rule 2); borrow mode is written by the operator, exactly as `&x`/`^x` for places (§4.2); one rule for all types; matches the existing borrow operators.
- Cons: `&x[k]` and `^x[k]` are new expression forms (or readings of existing ones) that must be added to §7.1 and Annex C; a type that only satisfies `Index` cannot be read through `&x[k]` even though a copy would do.

### D. `x[k]` always copies (`Index`); borrows need an explicit method

`x[k]` is `Index` only; a borrowed element is `x.get_ref(k)` or `&x[k]` under option C's rule.

- Pros: one meaning for the operator; simple.
- Cons: containers of `own(T)` cannot be indexed for reading at all, because `Index` returns by copy and `own(T)` is not copyable; `IndexRef` then has no syntax, which is why it was added.

## Recommendation

**Option C**, with **Option B** as a coherence check where syntax does not disambiguate.

Concretely:

- `x[k]` in value position requires `Index(T, K, V)` and yields `V` by copy;
- `&x[k]`, or `x[k].field` / `x[k].method()` in shared-place position, requires `IndexRef(T, K, V)` and yields `ref(_, V)`;
- `^x[k]`, or `x[k].field = v` / `x[k].mut_method()` in exclusive-place position, requires `IndexMut(T, K, V)` and yields `mut(_, V)`;
- `x[k] = e` requires `IndexSet(T, K, V)`;
- a type may satisfy any subset of the four without error, because the syntax and place context choose; it may satisfy at most one of each requirement for a given `(T, K)`.

Prelude satisfactions: `str` and `[]T` (read-only slices) satisfy only `Index` and `IndexRef` (not `IndexMut` or `IndexSet`); arrays, `^[]T` (`slice_mut`), and mutable hashtables satisfy all four (with `Index` only when `V: Copy`). This keeps `spec/examples/cat.sc` and §B.7 unchanged.

If explicit operators are too much new syntax, **Option B** is the smallest consistent alternative and must then state that `IndexSet` is independent.

## Spec changes required

- §7.1: the four bullet points above, and the coherence sentence.
- §4.3: say that range indexing `a[i..j]` and `^a[i..j]` are the slice constructions and are not `Index*` satisfaction calls.
- §B.7: the `directory["John"]` example uses `Index` (a `u32` copy); confirm and mark the requirement.
- `rules.md` "Still open": remove the `Index`/`IndexRef` item once decided.