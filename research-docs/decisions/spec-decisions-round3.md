# Spec decisions, round 3

Status: DECIDED 2026-12-01: all five recommended options (1A, 2A, 3A, 4A, 5A). Written into spec/language.md as Q36 to Q40 and requirements.md Q2. Prototype implemented (suite spec3, 10 checks). Source: `reviews/opus-review-5.md`, `notes.md`. Each item gives options and a recommendation. Nothing here is decided until the user answers.

Design rule 5 was updated in `requirements.md` (SafeC is its own language; C99 is the output target, not a C11 source).

## 1. Partial moves (R5-02)

Moving a field out of a struct: `eat(s.c);` where `s.c` is `own(Cell)`.

- **A. Forbid moving a field out of a struct.** Owned fields can be read or freed only through the whole struct. Recommended: simplest to check, matches the prototype's per-name tracking, and the common case (`cat.sc`) doesn't need it.
- **B. Track moves per field path.** After `eat(s.c)`, `s.c` is moved and `s` is partially moved: using `s` whole is an error, using other fields is allowed. Needs per-path state in the checker.
- **C. Allow moves and make the struct unusable until reassigned.** Simplest rule, but reading the other fields after a move is refused even though it is safe.

Recommendation: A for this round; B later if the spike needs it.

## 2. Moving out through a `mut` borrow (R5-03)

`fn f(m: mut(Box)) { eat(m.c); }` moves a field out of memory the caller still owns.

- **A. Forbidden.** A move needs ownership; a borrow never owns. Recommended, and it follows directly from §10.2 (a move requires owning the place).
- **B. Allowed, and the caller's place is moved.** Unsound unless the caller's value is also marked moved at the call; hard to state.

Recommendation: A. It is a rule, not a trade-off.

## 3. Owned fields left null by `alloc_own` (R5-05)

`alloc_own(Box)` returns zeroed storage (§11.2), so an `own(T)` field is null. `s.c.v = 1` then dereferences null in safe code.

- **A. Owned fields must be initialised in the struct literal.** `alloc_own` takes a value, `alloc_own(Box { c: alloc_own(Cell) })`, and a zero-initialised own field is a compile error when it is not given (Q29 zero-initialises other fields, so this is an exception). Recommended.
- **B. Null own fields are allowed and a dereference of one is a run-time trap.** Keeps Q29 as written, but makes every field access on an own field a check.
- **C. Null own fields are allowed and dereferencing one is undefined.** Consistent with unsafe C, but breaks §14.2's rule that a null dereference outside `unsafe` is a compile error.

Recommendation: A, with the exception stated in §4.3a.

## 4. `include` with and without angle brackets (notes.md)

Notes ask: can we have `include(file)` without angle brackets, and `cinclude(stdio.h)` like Zig?

- **A. One `include("file")` form for SafeC source; C headers through `cinclude("stdio.h")`.** `cinclude` brings in a C header as an extern block of declarations (Zig's `@cInclude`). Recommended: one rule for SafeC files, and C headers are visibly different.
- **B. Keep both forms.** `include("file")` and `include(<file>)` as now.
- **C. One `include` for everything, C headers recognised by extension.** Hides the difference; I don't recommend it.

Recommendation: A. Note this changes Q2 and §3.3 and the table in §3.1.

## 5. Variadic function syntax (notes.md)

§13.3 specifies only foreign variadic declarations (`...` after the fixed parameters). The notes ask that variadic function syntax be specified. Two readings:

- **A. Foreign only.** SafeC does not define variadic functions. Callers of C variadic functions use the foreign form in §13.3. Recommended for now: SafeC's own functions take fixed parameters, and `...` is a foreign-only form. Nothing else needs specifying.
- **B. SafeC variadic functions.** Add `fn f(a: i32, ...)` with a way to read the extra arguments (for example `next!` or a `va` iterator). This needs a SafeC rule for the type of each extra argument and how many there are, and it lowers to `<stdarg.h>` (C99).

Recommendation: A now; B only if the design needs it. The existing rule in §13.3 already covers A, so the spec needs only one sentence saying SafeC functions cannot be variadic.

## What I need from you

For each of 1 to 5, pick A, B or C (or propose something else). Items 1, 2 and 3 are also needed for R5-02, R5-03 and R5-05 before those fixes can be written.
