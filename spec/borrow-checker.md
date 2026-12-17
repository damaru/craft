# SafeC Borrow Checker

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md` and `spec/rules.md`.
Section numbers `§10.1` to `§10.11` are kept so that citations in `spec/language.md` and `spec/rules.md` remain valid.

Related: `spec/language.md` (the language), `spec/rules.md` (propositions, contracts, obligations, and `judge`), `spec/requirements.md` (design rules).

---

## 10. Ownership, borrowing, and lifetimes

The borrow checker runs as step 5 of the compilation pipeline (`spec/language.md` §2.2), after type checking/inference (`spec/type-inference.md`) and before unsafe-boundary checking, the proof/obligation checker (`spec/rules.md` §D.1), and C99 lowering. It operates per function on the typed control-flow graph (CFG).

Every check is static and emits no hidden runtime state (no drop flags, no reference counts).

### 10.1 Owned values and places

- `own(T)` is an owned pointer. It is the only pointer type that may be freed.
- Any value whose type is `own(T)`, a type that satisfies `Drop` (`spec/language.md` §9.8, Q75), or an aggregate (struct, array, or tagged union) containing either at any nesting depth, is an **owner**: it *needs a drop* and is not `Copy` (`spec/rules.md` §G.4).
- `ptr(T)` and `gc(T)` are `Copy` and have no drop semantics (`spec/language.md` §4.2, §11.4). The full `Copy` list is in `spec/language.md` §9.8 (Q77): shared views (`ref`, `[]T`, `str(a)`, `dyn_ref`) are `Copy`, so copying one copies its origins (§10.12); exclusive views (`mut`, `slice_mut`, `dyn_mut`) and mutating or owned closures are **move-only but not owners**: they move like owners and are tracked in the `Owned`/`Moved` states below, but they need no drop.
- **Mutability and deep `const`:**
  - `var x: T` is a mutable place; `const x: T` is an immutable place.
  - `const` on an `own(T)` binding is **deep**: `const p: own(T)` forbids `^p`, field writes `p.f = v`, and `self: mut(T)` method calls. Only `var p: own(T)` permits mutation of the owned `T` (`spec/language.md` §7.2).
- **Place grammar:** a *place* `pi` is a rooted access path:
  - `x` (local variable or parameter),
  - `pi.f` (struct field projection),
  - `pi[*]` (array/slice element projection — a non-constant index `a[i]` collapses to the whole container `a` for conflict checking),
  - `pi[K]` (constant-index element projection — the built-in index `a[K]` of a fixed-size array `[N]T` or of a slice `[]T` / `slice_mut(a, T)` when `K` is a compile-time constant integer expression, ISS-706),
  - `*pi` (dereference of `own(T)`, `ref(T)`, `mut(T)`, `gc(T)`, or `ptr(T)`).
- **Constant-index places (ISS-706):** `pi[K]` applies to the built-in array and slice indexing of `spec/language.md` §4.3 only. Indexing a type that satisfies `Index`/`IndexSet` (`spec/language.md` §7.1) is the method call it is defined to be and borrows the base place `a` as a whole; raw-pointer indexing `p[k]` is the dereference `*(p + k)` of §7.2. Neither forms `pi[K]`.
  - `K` is the constant index of §4.3: a literal or a constant expression the compiler evaluates to an integer. For a fixed-size array `[N]T`, `K` is checked statically like any constant index (`0 <= K < N`; an out-of-range or negative constant is a compile error, and `[0]T` has no valid index, Q35). The checker adds no run-time check and no run-time state for an array `a[K]`.
  - For a slice (`[]T`, `slice_mut(a, T)`) there is no static length: `K` must still be a non-negative compile-time constant (a constant negative index is the constant out-of-range error of `spec/language.md` §4.3), and the run-time bounds check `K < a.len()` is kept unchanged. The place is still the constant segment `pi[K]`.
  - Disjointness holds for slices too (the proposal's open question, answered yes): two distinct constant indices of one slice name different offsets in the same buffer and can never alias, so `s[K1]` and `s[K2]` with `K1 != K2` are disjoint after their own bounds checks.
- **Disjoint paths:** two places **overlap** if and only if they have the same root and, at every segment position up to the shorter path's length, the segments agree. Segments agree when they are the same field, the same constant index `K`, the same `[*]`, or a `[*]` against any `[K]` (a run-time index may equal any constant). So `a[*]` overlaps `a[*]`, `a[*].x` and every `a[K]`; `a[K]` overlaps `a[K]` and `a[K].x`; `pi` and a strict extension of it overlap. Distinct concrete struct fields `s.a` and `s.b`, `a[*].x` and `a[*].y`, `a[K].x` and `a[K].y`, and places with distinct constant indices (`a[K1]` and `a[K2]`, `a[K1].f` and `a[K2].g` for `K1 != K2`) are **disjoint** and may be borrowed independently.
- **Ownership states:** at every CFG point, each owned local `x` is in one of three static states:
  - `Owned`: holds a live owned value; must be dropped on scope exit unless moved or freed.
  - `Moved`: value was moved out; unusable until reassigned (use is E002); not dropped on scope exit.
  - `Freed`: explicitly freed via `free(x)`; unusable until reassigned (use is E002); not dropped on scope exit.
  (Borrowing does not change the ownership state; active borrows are tracked separately in the loan set `L`, §10.4.)

### 10.2 Moves

- Assigning an owner or another non-`Copy` value, initializing a binding with it, returning it, or passing it to a by-value parameter moves it and transitions its state from `Owned` to `Moved`.
- **Implicit reborrow of exclusive views at calls (Q77):** a place `m` of type `mut(a, T)`, `slice_mut(a, T)` or `dyn_mut(a, R)` passed directly as a call argument (or receiver) to a parameter of the same exclusive type is not moved: the call forms the reborrow `^*m` with a fresh region `b` (`b` outlived by `a`), which freezes `m` (§10.4) for the call, or for as long as the result carries `b` (§10.6). After that `m` is usable again. Everywhere else (initialization, assignment, return, struct field, escaping capture) the exclusive view moves; writing `^m` reborrows explicitly.
- After a move, any read, borrow, move, or `free` of the source is error **E002**, reporting the location of the move. Reassigning a `var` owner transitions it back to `Owned` (initialization, §10.3).
- Moving an `own(T)` into the GC arena is the explicit conversion `gc.from_box(p)`, which moves `p` (`spec/language.md` §11.4). Its `T` must contain no owner.
- **No partial moves out of aggregates:**
  - Moving an individual `own(T)` (or other owner) field out of a struct (`s.f`) remains error **E002** (Q36). An owned field is moved only by moving the whole struct `s`, by whole-struct destructuring (below), or taken out through a borrow of the field with `replace`, `take` or `swap` (below).
  - Moving out of an indexed place `a[i]` or through a dereference `*p` is error **E002** (Q42).
  - Moving out of a place reached through a `ref(T)` or `mut(T)` borrow is error **E002** (Q37).
- **Whole-struct destructuring moves (ISS-706):**
  - A `const` or `var` binding whose binder is an irrefutable struct pattern `S { f1, f2: b2, .. }` (`spec/language.md` §4.3a, §6.1; field-pattern syntax of `spec/control-flow.md` §2) consumes the source place `src` of type `S` in **one atomic move**: `State[src] = Moved`, checked exactly as a move of the whole struct `src` (it must be `Owned` with no live overlapping loan, else **E002**/**E001**). There is no partial-move state: after the statement `src` and every place projected from it is `Moved` (use is **E002**), and no scope-end drop of `src` runs.
  - Each field the pattern binds by value becomes a fresh `Owned` local (`const` or `var` according to the binder's keyword) that owns that field. A field bound by a plain name is taken whole; a nested pattern destructures that field by the same rule. A part the pattern does not bind by value — a `_` sub-pattern or a field omitted with `..` — that is an owner is dropped at the destructuring statement in reverse field order (the Q124 rule below). Every part is moved or dropped exactly once, with zero drop flags and no partial-move tracking in the CFG.
  - The same atomic move is what a by-value `match` on a struct pattern does (§10.2, Q124).
  - **No destructuring of a `Drop` type:** a struct whose type satisfies `Drop` (`spec/language.md` §9.8, Q75) may not be destructured by value, in a `const`/`var` binding or in a by-value `match` pattern; moving fields out of it is error **E002** (it would bypass its `drop`). Move or bind the whole value so that `drop` runs, declare the field `Option(own(T))` and use `take`, or use `replace`/`swap`. A struct with no `Drop` satisfaction of its own may be destructured even when its fields are owners or types that need a drop (each part is moved or dropped by the rules above). Every field the pattern names must be accessible in the current unit (`spec/language.md` §6.6, **E204**).
- **`swap(a, b)`, `replace(dst, v)`, `take(dst)`** (`spec/language.md` §13.1, Q78): the three builtins that move a value out of a place without leaving a moved-out hole. `swap(a: mut(_, T), b: mut(_, T))` exchanges two values; because both arguments are `mut` borrows, §10.4 guarantees `a` and `b` are disjoint. `replace(dst: mut(_, T), v: T) -> T` moves `v` into the place and returns the old value. `take(dst: mut(_, Option(T))) -> Option(T)` is `replace(dst, None)`. Each needs a `Mut` loan on the place (so the place must be mutable and not borrowed, §10.4), moves its value arguments, and leaves the place `Owned`. No drop runs inside them: the returned value is a new owner in the caller.
  - Idiom: an optional owned field is declared `f: Option(own(T))`, and `take(^s.f)` moves it out, leaving `None`.
- **Tagged-union `match` (`spec/language.md` §4.3b):**
  - `match s { Tag(v) => ... }` on an owned value `s` moves non-`Copy` payloads into `v` and consumes `s` (transitioning `s` to `Moved` on arms that bind a non-`Copy` payload, and dropping `s` on arms that do not).
  - `match &s { Tag(v) => ... }` borrows `s` as `ref` and binds `v: ref(_, P)` without moving `s`.
  - `match ^s { Tag(v) => ... }` borrows `s` as `mut` and binds `v: mut(_, P)` without moving `s`.
- **Unbound parts and guards in by-value `match` and destructuring (Q124):** this applies to `match s` on an owner and to `const`/`var` destructuring (`spec/language.md` §4.3a, §4.3d, §6.1, `spec/control-flow.md` §2).
  - When an arm is selected, every owner part of the selected value that the pattern does not bind by value (a `_` sub-pattern, a field omitted with `..`, or a payload of a variant matched without bindings) is dropped at the start of the arm body, after the guard and before the body, in reverse field order (reverse payload order for a variant). Bound parts move into their bindings. A `const`/`var` destructuring does the same at the destructuring statement, after the whole-source atomic move above.
  - A guard `if cond` is evaluated before anything moves: inside the guard each by-value binding is available only as a shared borrow of the corresponding part of the scrutinee (the guard is read-only, `spec/control-flow.md` §2). If the guard is false, nothing has moved and the next arm is tried. The moves into the bindings, and the drops of unbound parts, happen only when the guard succeeds.
  - A guard may not move, `free` or `drop` any binding or the scrutinee (**E002**), and may not form `^` on them (**E001**).

### 10.3 Freeing and drops

- Every owner is released exactly once, or lives in static storage until exit (a value in a top-level `var` or `const` is never dropped, `spec/language.md` §6.4, Q143): by an explicit `free(p)` (for `own(T)`), by the builtin `drop(x)` (any owner; it consumes `x` and moves it to `Freed`), or by automatic scope-end drop. A moved owner is not dropped by its former holder. `drop(x)` and `free(p)` follow the same rules below (E001 with a live overlapping loan, E002 after a move or a previous release).
- `free(p)` requires `p` to be a live `own(T)` binding (`Owned`). Applying `free` to a `ref`, `mut`, `ptr`, or `gc` value is error **E012**.
- Freeing an owned value while any loan overlapping `p` is live is error **E001**.
- A second `free` (or `free` after a move) is error **E002**.
- **Recursive drop order:** dropping a value of a type that satisfies `Drop` first calls its `drop` with an exclusive borrow of the value, and then drops its fields. Dropping or freeing a struct releases its owned fields recursively in reverse declaration order (Q41). Dropping an array drops elements in reverse index order. Dropping a tagged union drops the active variant's owned payload, if any. Freeing `own(T)` drops the `T` in this order and then releases the allocation. A trap inside a `drop` aborts the program.
- **Early exits and `defer`:** at `return`, `?`, `break`, `continue` (including labelled loops), or a `goto` that leaves blocks, all `Owned` locals and executed `defer` blocks (`spec/control-flow.md` §1) in every scope being exited run in reverse declaration order before transferring control.
- **`defer` bodies are checked on exit edges (Q79):** a `defer` statement creates no loan and changes no ownership state where it is written. Its body is inlined on each exit edge of its block on which the statement has executed, at its LIFO position among that block's drops, and the ownership and borrow rules apply there: its loans live only during the body, places it uses must not be `Moved` or `Freed` on that edge (else **E002** at the `defer`), and an owner it moves or releases is not dropped again by scope exit. A forward `goto` that skips a `defer` statement of the label's block is error **E403** (`spec/language.md` §8.6), so whether the statement has executed ("executed on the path") is statically determined at every edge.
- **Assignment to a live owner:** `p = e;` where `p` is `Owned` drops the old value of `p` (requiring no live loan overlapping `p`, else **E001**) and then takes the new value (Q43). Assigning to a `Moved` or `Freed` `var` owner initializes it without dropping.
- **`unsafe` blocks (`spec/language.md` §8.9):** inside `unsafe { ... }`, ownership and borrow checks are suspended for unsafe operations, but automatic scope-end drops **still run** for owner locals declared inside the block unless moved, freed or dropped.
- **`goto` (`spec/language.md` §8.6, Q86):** `goto` is allowed only inside `unsafe` and may never jump into the scope of an owned declaration. A `goto` that leaves blocks is an early exit like `break`: the owners and executed `defer` blocks of every block it leaves run as above. A backward `goto` over an owner declaration or a `defer` statement of the label's block is an error, and so is a forward `goto` over a `defer` statement of that block to a later label (both **E403**). With these rules the active `defer` stack is unique at every CFG point, so exit-edge checking and the borrow certificate stay linear in CFG size.
- **Traps (`spec/language.md` §14.4):** a trap ends the program with `abort()`; no drop or `defer` runs after it, so a trap edge leaves the CFG without drop points. A call of `trap(msg)` or `unreachable()` is such an edge (Q133).
- **Diverging calls and `diverges` functions (Q149).** A call of a function declared `diverges` (`spec/language.md` §6.3, §8.2), like a call of `trap`, `unreachable` or `longjmp`, has no successor in the CFG and no drop points: no `defer` runs and owners live in the caller or callee are leaked by design. A `while` with the literal condition `true` and no `break` that targets it has no exit edge. A function marked `diverges` is well formed when its body has no `return` and the exit node of its CFG is unreachable; otherwise the declaration is error **E019**, and the diagnostic names one path that reaches the exit. Infinite recursion passes the check. The marker of a foreign or intrinsic declaration is trusted and not checked.

### 10.4 Borrows, loans, and liveness

- `ref(a, T)` (`&T`) is a shared borrow; `mut(a, T)` (`^T`) is an exclusive borrow.
- A **loan** is a tuple `(id, kind, pi, origin)` where `kind in {Shared, Mut}`, `pi` is the borrowed place, and `origin` is the source span.
- **Disjoint constant-index loans (ISS-706):** the formation and conflict rules below use the overlap test of §10.1, so a `Shared` or `Mut` loan on `a[K]` and one on `a[J]` with `K != J` do not overlap and may be live together (for example the two arguments of `swap(^a[0], ^a[1])`); a loan on `a[*]` overlaps every `a[K]`, so a dynamic index conflicts with any constant-index loan on the same array or slice. Constant-index disjointness is the same for slices as for fixed-size arrays (§10.1).
- **Formation rules:**
  - `&pi` creates a `Shared` loan on `pi`. Requires `pi` to be `Owned` (or a valid borrow) and no live `Mut` loan overlapping `pi` (else **E001**).
  - `^pi` creates a `Mut` loan on `pi`. Requires `pi` to be mutable (`var` root, not `const`, not `const own(T)`), `Owned` (or a `mut` borrow), and no live `Shared` or `Mut` loan overlapping `pi` (else **E001**).
  - Forming `^g` directly on a `gc(T)` value in safe code is error **E001** (`spec/language.md` §11.4). Only `&g` (`ref(T)`) is permitted; checked mutation uses a cell (`Cell(T)`, `RefCell(T)`, `spec/memory.md` §2b) or `unsafe`.
  - Writing through a `ref(T)` borrow is error **E003**.
- **Deref-borrowing (`spec/language.md` §7.2):** applying `&p` or `^p` to an `own(T)` place borrows `*p` (yielding `ref(_, T)` or `mut(_, T)`), creating a loan on `p` (with `^p` requiring `var p`). Applying `&g` to `gc(T)` yields `ref(_, T)`.
- **Raw pointers (`spec/language.md` §7.2, §7.3, §12.3):** a raw `ptr(T)` is not auto-dereferenced. `(*p).f`, `(*p).m()` and the built-in index `p[i]` (which is `*(p + i)`, with no bounds check) are `unsafe` operations; a `ptr(const(T))` place is read-only (E003). Inside `unsafe` they form places whose loan rules are those of `*p` in this section.
- **Deref through a guard or smart pointer (`spec/language.md` §7.2, Q155):** for a place `g` whose type satisfies `Deref(T, U)`, `&g` creates a `Shared` loan and `^g` a `Mut` loan on the place `g` for the lifetime of the resulting `ref(b, U)` or `mut(b, U)` (the lifetime parameter of `deref`/`deref_mut`); `^g` needs a `var` root and `DerefMut`. While such a derived borrow lives, `g` cannot be moved, dropped or reassigned (the matrix below, E001). An exclusive guard produced from a shared borrow of its cell (`RefMut` from `ref(a, RefCell(T))`, `MutexGuard` from `ref(a, Mutex(T))`) needs no rule here: the library is `unsafe` inside and keeps a run-time flag or lock. Only one user `Deref` step applies per resolution.
- **Reborrowing (`spec/language.md` §7.2, Q124):** applying `&m` or `^m` to `m: mut(a, T)` creates `ref(b, T)` or `mut(b, T)` with `b <= a` (`b` does not outlive `a`) and adds a loan on `*m` of the same kind. A shared reborrow `&m` adds a `Shared` loan on `*m`: while `b` is live, reads of `*m` (and of `m` itself, and further shared reborrows) are allowed, and writes through `m`, `^m`, moving `m` and `^*m` are **E001** by the matrix below. An exclusive reborrow `^m` adds a `Mut` loan on `*m` that **freezes** `m`: any access to `m` or `*m` while `b` is live is **E001**.
- **Two-phase loans (Q81, `spec/language.md` §7.5):** a `Mut` loan that the compiler forms for a call (a `self: mut(T)` receiver adjustment, the `^x` passed by an indexing desugaring to `get_mut` or `set`, or the implicit reborrow of an exclusive view argument, §10.2) is created *reserved* at the point where its operand is evaluated. A reserved loan is checked as a `Shared` loan by the matrix below, and its formation requires only that no `Mut` loan overlaps the place. It is *activated* at the call instruction, after the remaining arguments have been evaluated; activation is checked as forming `^pi` at that point: no other live `Shared` or `Mut` loan may overlap `pi`, and a shared borrow of `pi` passed as another argument of the same call is live at the call, so `v.push(&v[0])` is E001. A `Mut` loan written in the source (`^pi`) is active at once. Two-phase loans are recorded in the certificate (§10.12) with their reserve and activation points.
- **Access conflict matrix:** at any program point with live loan set `L`, an action on place `pi` is checked against every live loan `l = (_, kind, pi_l, _)` in `L` where `pi` and `pi_l` overlap:

  | Action on `pi` | Live `Shared` loan on `pi_l` | Live `Mut` loan on `pi_l` |
  |---|---|---|
  | Read `pi` | allowed | **E001** |
  | Shared borrow `&pi` | allowed | **E001** |
  | Write `pi = e` | **E001** (or **E003** if through `ref`) | **E001** |
  | Exclusive borrow `^pi` | **E001** | **E001** |
  | Move or `free` `pi` | **E001** | **E001** |
  | Scope-end drop of `pi` | **E001** | **E001** |

- **Non-lexical liveness (NLL):** a loan `l` is live at CFG point `P` if and only if some borrow variable (or closure) whose lifetime includes `l` has a path from `P` to a future use (read, call, return, or drop that uses the borrow) without being overwritten. **Which drops use a borrow (Q192, Drop-Check Rule; Q207):** dropping a value of type `X` uses a lifetime `a` (keeps every loan in `a` live at the drop point) if and only if:
  1. `X` is a struct, enum, tagged union, tuple or array with a field or element whose type `F` uses `a` on drop (this rule, applied recursively); or
  2. `X` has a `Drop` satisfaction `satisfy (...) Drop(C(args...))` and `a` appears in:
     - a lifetime argument `b` of `C` (a `Drop` satisfaction's lifetime parameters are always used; `pragma(may_dangle)` names type parameters only, `spec/language.md` §9.8); or
     - a type argument `Ti` of `C` that is **not** `may_dangle`; or
     - a type argument `Ti` of `C` that **is** `may_dangle` and `Ti` itself uses `a` on drop (rule 1 applied to `Ti`).

  A type parameter `P` of a `Drop` satisfaction is `may_dangle` if and only if either (i) the satisfaction is declared `unsafe satisfy` and carries `pragma(may_dangle(P))` (`spec/language.md` §3.1, §9.8), or (ii) `P` appears in no `where` constraint of the satisfaction and the body of its bound `drop` contains no `unsafe` block. The compiler records the `may_dangle` bitmask of each `Drop` satisfaction in the unit's interface (§10.12, `spec/language.md` §2.1) so cross-unit drop-checking is exact. **Built-in types:** `own(T)` treats `T` as `may_dangle(T)` (dropping `own(ref(a, U))` frees the box without reading the `ref(a, U)`); `ref(a, T)`, `mut(a, T)`, slices, `str(a)`, `dyn_ref` and `dyn_mut` have no `Drop` satisfaction and use no lifetimes on drop. Arena regions and a `Scratch(a)` guard are never `may_dangle`: the guard's `Drop` mutates the parent arena, so a borrow in `a` stays live until the guard is dropped. A borrow whose last use has passed is dead and does not conflict with later accesses.
- **Diagnostics:** a conflict diagnostic (**E001**) names the root place, the conflicting loan(s), the source lines of their creation and next use, and the CFG path to the conflict.

### 10.5 Lifetimes inside bodies

- Lifetimes of local borrows inside a function body are inferred as sets of CFG points (liveness regions) via backward dataflow analysis (§10.12).
- A borrow passed as a call argument is live for the duration of the call, and longer if the return value (or a `mut` out-parameter) carries its lifetime.
- Returning a borrow of a local variable, or storing a borrow whose source is dropped or moved before the borrow's last use, is error **E017** (borrow outlives its source).

### 10.6 Named lifetimes, outlives, variance, and closures

- A lifetime is a compile-time parameter declared as `a: lifetime`, passed as the first argument to `ref(a, T)`, `mut(a, T)`, `slice(a, T)`, `slice_mut(a, T)`, `str(a)`, `dyn_ref(a, R)`, `dyn_mut(a, R)`, or to a type declared with lifetime parameters (`spec/generics.md` §2). `static` is the lifetime of the whole program (§10.9).
- Lifetime parameters on `struct` and `enum` declarations (`struct S(a: lifetime, ...)`) are specified in `spec/generics.md` §2; any instance cannot outlive `a`.
- A field of the prelude marker type `Held(a, T)` (Q205) is treated as a `mut(a, T)` field for loans, liveness and variance: the struct holds an exclusive right for `a`, has no data for it, and is not `Copy`. A lifetime parameter that no field uses is E332 (`spec/generics.md` §2).

**Implicit lifetime arguments (Q76).** Lifetime parameters of a function are never passed at a call. They are written in the signature only, in any position among the parameters (conventionally first), and each call instantiates them with fresh region variables that the checker solves from the argument and result types. `filled(a: lifetime, chunk: ref(a, Chunk), n: usize)` is called `filled(&chunk, n)`. An explicit lifetime argument at a call is an error.

**Outlives.** `a: b` ("`a` outlives `b`") means every point of region `b` is in region `a`.
- `static: a` holds for every `a`. Every lifetime parameter of a function outlives the whole body of that function.
- A signature may state bounds after the lifetime parameter: `(a: lifetime, b: lifetime + a, ...)` reads "`b` outlives `a`"; the general form `x: lifetime + y + z` lists every lifetime that `x` outlives. Bounds are assumptions inside the body and obligations at each call.
- Well-formedness gives implied bounds: a type `ref(a, T)` (and every borrow constructor) requires every lifetime appearing in `T` to outlive `a`; `S(a, ...)` requires what `S`'s fields require. Implied bounds of parameter types are assumptions in the body; nothing else is assumed.

**Region subsumption (the one subtyping).** Types are equal under `spec/language.md` §4.8, with one exception: a value whose type mentions a longer region may be used where the same type with a shorter region is expected, as given by variance. This is the only subtyping in SafeC, and it relates regions only, never two different type constructors.
- `ref(a, T)`, `slice(a, T)`, `str(a)`, `dyn_ref(a, R)`: covariant in `a` and in `T`. A `ref(a, T)` is accepted as `ref(b, T)` when `a: b`; in particular `str(static)` and `ref(static, T)` are accepted for any `str(b)` / `ref(b, T)`.
- `mut(a, T)`, `slice_mut(a, T)`, `dyn_mut(a, R)`: covariant in `a`, invariant in `T` (a `mut(a, ref(long, X))` is never accepted as `mut(a, ref(short, X))`, since the callee could store a short borrow through it).
- `dyn_own(R + a)`: covariant in `a`; the object may not outlive `a`. A `dyn_own(R)` without a lifetime bound holds no borrow (its payload lifetimes are `static`, `spec/generics.md` §5).
- `own(T)`, `gc(T)`, arrays, tuples, `Option`, `Result`: covariant in `T`. `ptr(T)` is invariant in `T` (raw pointers are unchecked, so no region is ever inferred through them).
- Function types `(A) -> R` and closures: contravariant in parameter types, covariant in the result.
- A struct or enum with lifetime or type parameters has the variance computed from its field types: a parameter is covariant if it appears only in covariant positions, contravariant if only in contravariant positions, and invariant otherwise (`spec/generics.md` §2). `Mutex(T)`, `Atomic(T)` and other interior-mutability types are invariant in `T`.

**Checking a body against its signature.** Inside a function, every named lifetime is an opaque region that contains the whole body; the only relations known between them are the stated and implied bounds. The checker generates a constraint `x: y` for every flow of a borrow-typed value into a place or result whose type names a region (assignment, argument passing, field store, return), taking variance into account, and solves the constraints together with the liveness regions of §10.5. The body is rejected when:
- a returned value needs a region relation between named lifetimes that the bounds do not give (for example returning `ref(b, T)` where the result is `ref(a, T)` without `b: a`) — error **E010**, naming the two lifetimes and suggesting the bound;
- a borrow of a local, or a borrow whose region is a body-local region, flows into a result or into a place that outlives the body — error **E017** (borrow outlives its source).

**Storing borrows through parameters.** A borrow stored into a place reached through a `mut` parameter or a field of one (for example `it.data = &buf` with `it: mut(a, Iter(b))`, or `v.push(&x)` with `push(self: mut(Vec(ref(b, T))), x: ref(b, T))`) generates the constraint that the stored borrow's region outlives the region named by the place's type (`b`). A local borrow can never satisfy it, because the caller's region `b` contains the whole body; storing one is **E001**. The caller sees the store through the signature only: the region `b` of its argument carries the stored loan for as long as `b` is live (§10.12 phase 3).

**Elision.** In a function signature, a borrow constructor whose lifetime is omitted (`ref(T)`, `&T`, `str`, `[]T`, `^T`, ...) gets:
- in a parameter, a fresh lifetime parameter of its own; this also applies to each elided lifetime inside an aggregate parameter type, so `self: ref(SliceIter(_, T))` gets two fresh lifetimes, one for the `ref` and one for `SliceIter`;
- in the result, the lifetime of the only borrow parameter, if exactly one parameter type contains a borrow lifetime (after the rule above); otherwise the lifetime of `self` when the function is a method whose receiver is `self: ref(T)` or `self: mut(T)`; otherwise the omission is error **E010**, and the diagnostic suggests naming the source.
- `own(T)`, `ptr(T)`, `gc(T)`, and value results hold no borrow of an argument and need no lifetime (§9.3). A result type that contains a borrow inside an aggregate (`Option(ref(T))`, `SliceIter(_, T)`) follows the same rules for each elided lifetime in it.
- Inside a body, every omitted lifetime is inferred (§10.5).

**Closures (`spec/language.md` §7.6):**
  - `ref(a, (A) -> R)` (`&((A) -> R)`): non-escaping stack closure; captures each referenced outer place by `Shared` loan with lifetime `a`.
  - `mut(a, (A) -> R)` (`^((A) -> R)`): non-escaping stack closure; captures mutated outer places by `Mut` loan (and read-only ones by `Shared` loan) with lifetime `a`. Because the closure holds `Mut` loans, it cannot be aliased or called re-entrantly (**E001**).
  - `own((A) -> R)` and `gc((A) -> R)`: heap-allocated closures; move captured values into the closure environment (applying §10.2 move rules). Capturing a local borrow that would escape its source's scope is an error (§10.5).
  - An explicit capture list (`spec/language.md` §7.6, Q84) overrides these defaults entry by entry: `&x` forms a `Shared` loan and `^x` a `Mut` loan with lifetime `a` (stack closures only), and a by-value entry `x` copies or moves `x` into the environment (§10.2), after which `x` is `Moved` if it is not `Copy`. An entry that disagrees with the closure kind is rejected before borrow checking.

### 10.7 Control flow, joins, and loops

- **Branches and joins (static drop elaboration, no drop flags):** at a CFG join (after `if`/`else`, `match`, a labelled or plain `break` out of a loop, or any other merge of control flow), the states of each owner `x` on the incoming reachable edges are combined as follows:
  - `Owned` + `Owned` -> `Owned`.
  - `Moved` + `Moved` -> `Moved`.
  - `Freed` + `Freed` -> `Freed`.
  - `Moved` + `Freed` -> `Moved` (unusable, not dropped).
  - `Owned` + (`Moved` or `Freed`) -> `Moved`, with an **inserted drop**: the compiler places a static drop of `x` (§10.3: its `Drop` operation, if any, then its owned parts) on every incoming edge where `x` is `Owned`, after the scopes that edge leaves have run their drops and `defer` blocks and before the join. The drop is an ordinary instruction in the lowered code on that edge only, so no run-time drop flag exists (Q82).
  - An inserted drop is checked like a scope-end drop: a live loan overlapping `x` on that edge is **E001**, reported at the inserted drop with the branch that kept `x` and the branch that moved or freed it.
  - Each inserted drop is reported as a note (`drop of x inserted at end of branch ...`, lint `implicit_drop`, warning only when the lint is raised to `warn`), and `safec --explain-drops` lists every drop point of a function, so the drop point stays visible in the diagnostics (FR-8.2).
  - After the join, `x` is `Moved`: any use is **E002**, reported with both the move and the inserted drop. Reassigning a `var` owner returns it to `Owned` as usual.
  - **Diagnostic note for use after a join-edge drop (ISS-706):** when a use, borrow, move or `free` of `x` is rejected **E002** because `x` was statically dropped at a conditional join edge (the `Owned` + `Moved`/`Freed` rule above), the E002 diagnostic must carry a note that points at the join and the inserted drop (naming the branch on which `x` stayed `Owned`), and, when conditional lifetime extension is intended, suggests holding the value in an `Option`: `var opt = Some(x);` and moving it out later with `opt.take()`. The note is diagnostic only: it adds no code, kind, lint or runtime state, and the rules above are unchanged.
- **Loan-set join:** the live loan set at a join is the union of loans live on any outgoing path from the join (equivalently, a borrow used on one branch stays live up to the branch, and if used after the join stays live across both branches).
- **Loops (`while`, `for`):**
  - The loop header is a join of the entry edge and the back-edges. Moving or freeing an outer `Owned` variable `x` inside a loop body without reassigning `x` on every path back to the loop header is error **E002**: the join rule above would drop `x` on the entry edge, so the move in the body becomes a use of a moved value. The diagnostic names the back-edge on which `x` is `Moved`/`Freed` and suggests reassigning `x` or moving it out only on a path that leaves the loop.
  - Exits from a loop (`break`, labelled `break`, the loop condition becoming false) join with the ordinary rule, so an owner moved on one exit path and still `Owned` on another is dropped statically on the `Owned` exits.
  - A loan created inside a loop body whose borrow does not escape the iteration dies before the back-edge. A loan that escapes into an outer borrow variable stays live across the back-edge and conflicts (**E001**) with any conflicting access on the next iteration.

### 10.8 Program arguments

The `argv` parameter of `main` (`spec/language.md` §2.3) is a slice of raw C strings, built over a copy of C's argument vector (`spec/language.md` §2.3). Its lifetime covers the whole of `main`.

### 10.9 Static data

String literals and top-level `const` data have static storage (the lifetime `static`, outliving every function call). They behave as static shared borrows: a string literal has type `str(static)`, and `&G` of a top-level `const` has type `ref(static, T)` (`spec/language.md` §4.4). A `str(a)` that is not a literal is a shared borrow with the loan rules of `slice(a, u8)`; it may not outlive its source (§10.5). Writing to static data outside `unsafe` is an error (**E003**). Static globals are never dropped (`spec/language.md` §6.4, Q143): no drop runs for a top-level `var` or `const`, so their types may need a drop and may contain `own(T)`; an overwriting assignment to a `var` global drops the old value (§10.3). Every read, write, or borrow of a `var` global is an `unsafe` operation (E401, `spec/language.md` §6.4, §12.3), so this per-function checker never needs to track loans on globals across calls; inside `unsafe`, exclusivity of a global is the programmer's responsibility. A top-level `const` must be `Sync`; a borrow `&G` of it has static lifetime.

### 10.10 Regions

Arena regions are specified in `spec/memory.md` §1. For an arena variable `ar` borrowed with lifetime `a`, `ar.alloc(val)` returns `mut(a, T)` tied to the receiver `ref(a, Arena)`; `ar.reset()` requires `^ar`, so use-after-reset is statically rejected as **E001** under §10.4.

### 10.11 Concurrency

Structured concurrency (`scope`, `start`, `spawn`) is specified in `spec/concurrency.md`. A `scope` introduces a lexical lifetime `s` joined before `}`, allowing child tasks to hold `ref(s, T)` (requiring `Sync(T)`) or exclusive `mut(s, T)` borrows of outer locals under §10.4, and moving `Send(T)` values. Data races are prevented statically in safe code and remain undefined behaviour inside `unsafe` (for example via FFI).

---

## 10.12 Formal checking algorithm and `judge` certificates

This section specifies the per-function checker and its integration with `spec/rules.md` §D.1 and §G.4.3.

### Phases (per function)

1. **CFG construction:** lower the typed function body to basic blocks with explicit edges for `if`, `match`, `while`, `for`, `break`, `continue`, `return`, and implicit scope-exit drop points. Each executed `defer` body is copied onto every exit edge of its block that passes through it, in LIFO order with the drops of that block (§10.3, Q79). Because a forward `goto` over a `defer` is error E403 (§10.3, `spec/language.md` §8.6), the active `defer` stack is statically unique at every CFG point: exit edges are never split per conditional path, no run-time flag exists, and exit-edge checking and the borrow certificate stay linear in CFG size. Instructions within an expression follow the evaluation order of `spec/language.md` §7.5 (Q81); compiler-formed call borrows get a reserve point and an activation point (§10.4).
2. **Ownership dataflow (forward):** compute `State[P](x) in {Owned, Moved, Freed}` at each point `P`. Reject **E002** on use of `Moved`/`Freed` and on partial moves. At an `Owned`/`Moved` join, mark each `Owned` incoming edge for a static drop and continue with `Moved` (§10.7, Q82).
3. **Origin propagation and borrow liveness (flow-sensitive, Q124):** compute `Origins[P](r)` (the set of loans a borrow variable `r` may hold at point `P`) by a forward dataflow over the CFG, with union at joins: `r = &pi` or `r = ^pi` *replaces* `Origins(r)` with the new loan `{l}` (an assignment kills the loans `r` held before); `r2 = r1` sets `Origins(r2)` to `Origins(r1)`; a call returning a borrow tied to parameter `p` (§10.6) propagates `Origins(p)` into the result's origins; a call whose signature stores an argument's borrow into a place reached through a `mut` argument `m` (an outlives constraint between their regions, §10.6) propagates the stored argument's origins into `Origins(m)` and into the origins of the variable `m` borrows from. Region variables of each call (implicit lifetime arguments, §10.6) are solved from the outlives constraints of the call's signature, with variance. Then compute `LiveVars[P]` by standard backward liveness over the CFG. A loan `l` is in `L[P]` if any `r` with `l in Origins[P](r)` is in `LiveVars[P]`, or if `l` is tied to a named parameter/return lifetime. Because origins are per point, `r = &a; use(r); r = &b; ^a; use(r);` is accepted: after the second assignment `r` no longer holds the loan on `a`. Origins stored into a place through a `mut` argument are not killed by a later assignment to the local (the place may still hold them), so that propagation stays a union.
4. **Conflict check (per instruction):** at each point `P`, check the instruction's place accesses against `L[P]` using the conflict matrix of §10.4, treating a reserved two-phase loan as `Shared` until its activation point, where activation is checked as `^pi`. Emit **E001** / **E003** / **E012** with full path diagnostics.
5. **Drop insertion:** at every scope exit, `return`, `break`, `continue`, and overwriting assignment, record a drop for every local `x` with `State[P](x) == Owned` and verify no loan in `L[P]` overlaps `x`, where the loans a drop of `x` uses are given by the Drop-Check Rule of §10.4 (for a `Drop` satisfaction, its recorded `may_dangle` bitmask). At every join where `x` is `Owned` on some incoming edges and `Moved`/`Freed` on others, record a drop of `x` on each `Owned` incoming edge (§10.7) and verify the same loan condition there. The certificate lists every drop with its edge.
6. **Loan events for C.3a:** record, for each CFG point, every `Mut` loan created there (a two-phase loan counts as created at its activation point; the call's own `requires` is judged at that point before the loan's facts are dropped, because while the loan was reserved no argument could write the place and the callee has not yet run) and every conversion of a borrow to a raw pointer, with the root of the place. The static `requires` judgment (`spec/rules.md` C.3a) uses these events to drop facts, so a write through a borrow formed earlier cannot leave a stale fact.

### Obligation report and `judge` certificate (`spec/rules.md` §G.4.3)

- Each function's borrow checks are reported in the obligation engine as `checked by borrow rules (§10)`.
- For `safec --judge` (M14), the compiler emits a per-function **borrow certificate** into the core file containing:
  1. the function's place-access annotations, keyed to the core AST of the function body (the core file holds the body in the core language, `spec/rules.md` D.3); a constant-index place `a[K]` is represented directly as the constant-index place segment `(idx-const K)`, not as `[*]`, so checking two places disjoint is a constant-time comparison of their segment lists (§10.1, ISS-706);
  2. the inferred ownership state map `State[P]` at each basic-block entry;
  3. the inferred origins `Origins[P]` and live loan set `L[P]` at each basic-block entry;
  4. the loan events of phase 6 (every `Mut` loan creation, with two-phase activation points, and every raw-pointer exposure, each with its root), every assignment with the root of its place, and the CFG regions inside `unsafe` blocks;

  5. the `may_dangle` parameter bitmask of every `Drop` satisfaction of the program (bit `i` is the `i`-th parameter of the satisfaction's parameter list; absent or zero means no parameter is `may_dangle`), so `judge` applies the identical Drop-Check Rule of §10.4 to every drop point without inspecting `Drop` bodies;
  6. from M15, one discharge certificate per statically discharged `requires` (`spec/rules.md` C.3a), keyed to these CFG points.
- Whole-struct destructuring (`const`/`var` struct-pattern binding, §10.2, ISS-706) needs nothing extra in the certificate: it is recorded as one atomic `Owned -> Moved` state transition of the source place in `State[P]`, the fresh `Owned` locals it introduces, and the ordinary drops of its unbound parts at the destructuring statement, which `judge` re-checks with the move and drop rules it already verifies.
- `judge` does not trust the compiler's CFG: it rebuilds the CFG of each function from the core AST, with its own lowering of `if`, `match`, loops, early exits, `defer` edges and evaluation order, and maps the certificate's annotations onto it. A certificate whose points do not map onto `judge`'s CFG, or that omits an edge `judge` finds, is rejected. `judge` then verifies the certificate in a single linear pass per basic block (no fixed-point iteration needed): it checks that `State`, `Origins` and `L` are consistent with every instruction, every edge/join, and the conflict matrix of §10.4. Any mismatch rejects the certificate. The translation from SafeC source to the core AST stays the known gap of `spec/rules.md` D.3. It also checks that the recorded loan events and assignments agree with the instructions, so that the discharge certificates of C.3a are re-checked against facts `judge` has itself confirmed.