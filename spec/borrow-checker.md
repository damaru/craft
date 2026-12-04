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
- Any value whose type is `own(T)`, or an aggregate (struct, array, or tagged union) containing an `own(T)` at any nesting depth, is an **owner** and is not `Copy` (`spec/rules.md` §G.4).
- `ptr(T)` and `gc(T)` are `Copy` and have no drop semantics (`spec/language.md` §4.2, §11.4).
- **Mutability and deep `const`:**
  - `var x: T` is a mutable place; `const x: T` is an immutable place.
  - `const` on an `own(T)` binding is **deep**: `const p: own(T)` forbids `^p`, field writes `p.f = v`, and `self: mut(T)` method calls. Only `var p: own(T)` permits mutation of the owned `T` (`spec/language.md` §7.2).
- **Place grammar:** a *place* `pi` is a rooted access path:
  - `x` (local variable or parameter),
  - `pi.f` (struct field projection),
  - `pi[*]` (array/slice element projection — runtime index `a[i]` collapses to the whole container `a` for conflict checking),
  - `*pi` (dereference of `own(T)`, `ref(T)`, `mut(T)`, `gc(T)`, or `ptr(T)`).
- **Disjoint paths:** because runtime indices collapse to `[*]`, two places `pi1` and `pi2` **overlap** if and only if one is a prefix of the other (`a[*]` overlaps `a[*]` and `a[*].x`; distinct concrete struct fields `s.a` and `s.b`, or `a[*].x` and `a[*].y`, are **disjoint** and may be borrowed independently).
- **Ownership states:** at every CFG point, each owned local `x` is in one of three static states:
  - `Owned`: holds a live owned value; must be dropped on scope exit unless moved or freed.
  - `Moved`: value was moved out; unusable until reassigned (use is E002); not dropped on scope exit.
  - `Freed`: explicitly freed via `free(x)`; unusable until reassigned (use is E002); not dropped on scope exit.
  (Borrowing does not change the ownership state; active borrows are tracked separately in the loan set `L`, §10.4.)

### 10.2 Moves

- Assigning an owner, initializing a binding with it, returning it, or passing it to a by-value parameter moves it and transitions its state from `Owned` to `Moved`.
- After a move, any read, borrow, move, or `free` of the source is error **E002**, reporting the location of the move. Reassigning a `var` owner transitions it back to `Owned` (initialization, §10.3).
- Moving an `own(T)` into the GC arena is an explicit conversion (`spec/language.md` §11.4).
- **No partial moves out of aggregates:**
  - Moving an `own(T)` field out of a struct (`s.f`) is error **E002** (Q36). An `own(T)` field is moved only by moving the whole struct `s`, or exchanged via `swap(^s.f, ^other)`.
  - Moving out of an indexed place `a[i]` or through a dereference `*p` is error **E002** (Q42).
  - Moving out of a place reached through a `ref(T)` or `mut(T)` borrow is error **E002** (Q37).
- **`swap(a, b)`:** built-in `swap(a: mut(_, T), b: mut(_, T))` exchanges two values of type `T` without leaving a moved-out hole. Because both arguments are `mut` borrows, §10.4 guarantees `a` and `b` are disjoint.
- **Tagged-union `match` (`spec/language.md` §4.3b):**
  - `match s { Tag(v) => ... }` on an owned value `s` moves non-`Copy` payloads into `v` and consumes `s` (transitioning `s` to `Moved` on arms that bind a non-`Copy` payload, and dropping `s` on arms that do not).
  - `match &s { Tag(v) => ... }` borrows `s` as `ref` and binds `v: ref(_, P)` without moving `s`.
  - `match ^s { Tag(v) => ... }` borrows `s` as `mut` and binds `v: mut(_, P)` without moving `s`.

### 10.3 Freeing and drops

- Every owned allocation is released exactly once: either by an explicit `free(p)` or by automatic scope-end drop. A moved allocation is not dropped by its former owner.
- `free(p)` requires `p` to be a live `own(T)` binding (`Owned`). Applying `free` to a `ref`, `mut`, `ptr`, or `gc` value is error **E012**.
- Freeing an owned value while any loan overlapping `p` is live is error **E001**.
- A second `free` (or `free` after a move) is error **E002**.
- **Recursive drop order:** dropping or freeing a struct releases its owned fields recursively in reverse declaration order (Q41). Dropping an array drops elements in reverse index order. Dropping a tagged union drops the active variant's owned payload, if any.
- **Early exits and `defer`:** at `return`, `?`, `break`, or `continue` (including labelled loops), all `Owned` locals and executed `defer` blocks (`spec/control-flow.md` §1) in every scope being exited run in reverse declaration order before transferring control.
- **Assignment to a live owner:** `p = e;` where `p` is `Owned` drops the old value of `p` (requiring no live loan overlapping `p`, else **E001**) and then takes the new value (Q43). Assigning to a `Moved` or `Freed` `var` owner initializes it without dropping.
- **`unsafe` blocks (`spec/language.md` §8.9):** inside `unsafe { ... }`, ownership and borrow checks are suspended for unsafe operations, but automatic scope-end drops **still run** for `own(T)` locals declared inside the block unless moved or explicitly freed.
- **`goto` (`spec/language.md` §8.6):** `goto` is allowed only inside `unsafe` and may never jump into the scope of an owned declaration.

### 10.4 Borrows, loans, and liveness

- `ref(a, T)` (`&T`) is a shared borrow; `mut(a, T)` (`^T`) is an exclusive borrow.
- A **loan** is a tuple `(id, kind, pi, origin)` where `kind in {Shared, Mut}`, `pi` is the borrowed place, and `origin` is the source span.
- **Formation rules:**
  - `&pi` creates a `Shared` loan on `pi`. Requires `pi` to be `Owned` (or a valid borrow) and no live `Mut` loan overlapping `pi` (else **E001**).
  - `^pi` creates a `Mut` loan on `pi`. Requires `pi` to be mutable (`var` root, not `const`, not `const own(T)`), `Owned` (or a `mut` borrow), and no live `Shared` or `Mut` loan overlapping `pi` (else **E001**).
  - Forming `^g` directly on a `gc(T)` value in safe code is error **E001** (`spec/language.md` §11.4). Only `&g` (`ref(T)`) is permitted; checked mutation uses an interior-mutability cell in `libsafec` or `unsafe`.
  - Writing through a `ref(T)` borrow is error **E003**.
- **Deref-borrowing (`spec/language.md` §7.2):** applying `&p` or `^p` to an `own(T)` place borrows `*p` (yielding `ref(_, T)` or `mut(_, T)`), creating a loan on `p` (with `^p` requiring `var p`). Applying `&g` to `gc(T)` yields `ref(_, T)`.
- **Reborrowing (`spec/language.md` §7.2):** applying `&m` or `^m` to `m: mut(a, T)` creates `ref(b, T)` or `mut(b, T)` with `b <= a` (`b` does not outlive `a`) and adds a loan on `*m` that **freezes** `m` (any access to `m` while `b` is live is **E001**).
- **Access conflict matrix:** at any program point with live loan set `L`, an action on place `pi` is checked against every live loan `l = (_, kind, pi_l, _)` in `L` where `pi` and `pi_l` overlap:

  | Action on `pi` | Live `Shared` loan on `pi_l` | Live `Mut` loan on `pi_l` |
  |---|---|---|
  | Read `pi` | allowed | **E001** |
  | Shared borrow `&pi` | allowed | **E001** |
  | Write `pi = e` | **E001** (or **E003** if through `ref`) | **E001** |
  | Exclusive borrow `^pi` | **E001** | **E001** |
  | Move or `free` `pi` | **E001** | **E001** |
  | Scope-end drop of `pi` | **E001** | **E001** |

- **Non-lexical liveness (NLL):** a loan `l` is live at CFG point `P` if and only if some borrow variable (or closure) whose lifetime includes `l` has a path from `P` to a future use (read, call, return, or drop that uses the borrow) without being overwritten. A borrow whose last use has passed is dead and does not conflict with later accesses.
- **Diagnostics:** a conflict diagnostic (**E001**) names the root place, the conflicting loan(s), the source lines of their creation and next use, and the CFG path to the conflict.

### 10.5 Lifetimes inside bodies

- Lifetimes of local borrows inside a function body are inferred as sets of CFG points (liveness regions) via backward dataflow analysis (§10.12).
- A borrow passed as a call argument is live for the duration of the call, and longer if the return value (or a `mut` out-parameter) carries its lifetime.
- Returning a borrow of a local variable, or storing a borrow whose source is dropped or moved before the borrow's last use, is a compile-time error (**E001** / lifetime outlives source).

### 10.6 Named lifetimes and closures

- A lifetime is a compile-time parameter declared as `a: lifetime`, passed as the first argument to `ref(a, T)` or `mut(a, T)`.
- A lifetime shared by a parameter and a result ties the result's region to that parameter (`spec/language.md` §9.3). Inside the callee, a named parameter lifetime `a` is treated as live for the entire function body (and beyond `return`).
- Lifetime parameters on `struct` and `enum` declarations (`struct S(a: lifetime, ...)`) are specified in `spec/generics.md` §2; any instance cannot outlive `a`.
- **Closures (`spec/language.md` §7.6):**
  - `ref(a, (A) -> R)` (`&((A) -> R)`): non-escaping stack closure; captures each referenced outer place by `Shared` loan with lifetime `a`.
  - `mut(a, (A) -> R)` (`^((A) -> R)`): non-escaping stack closure; captures mutated outer places by `Mut` loan (and read-only ones by `Shared` loan) with lifetime `a`. Because the closure holds `Mut` loans, it cannot be aliased or called re-entrantly (**E001**).
  - `own((A) -> R)` and `gc((A) -> R)`: heap-allocated closures; move captured values into the closure environment (applying §10.2 move rules). Capturing a local borrow that would escape its source's scope is an error (§10.5).

### 10.7 Control flow, joins, and loops

- **Branches and joins (no drop flags):** at a CFG join (after `if`/`else` or `match`), every owned local `x` must be either `Owned` on all incoming reachable paths, or non-owning (`Moved` or `Freed`) on all incoming reachable paths:
  - `Owned` + `Owned` -> `Owned`.
  - `Moved` + `Moved` -> `Moved`.
  - `Freed` + `Freed` -> `Freed`.
  - `Moved` + `Freed` -> `Moved` (unusable, not dropped).
  - `Owned` + (`Moved` or `Freed`) -> **compile-time error** (conditionally moved/freed owner at join; SafeC emits no hidden runtime drop flags). To satisfy the checker, either move/free on all branches or reassign before the join.
- **Loan-set join:** the live loan set at a join is the union of loans live on any outgoing path from the join (equivalently, a borrow used on one branch stays live up to the branch, and if used after the join stays live across both branches).
- **Loops (`while`, `for`):**
  - Moving or freeing an outer `Owned` variable `x` inside a loop body without reassigning `x` on every path back to the loop header is error **E002** (on the back-edge, `x` is `Moved`/`Freed` while the loop header requires `Owned`).
  - A loan created inside a loop body whose borrow does not escape the iteration dies before the back-edge. A loan that escapes into an outer borrow variable stays live across the back-edge and conflicts (**E001**) with any conflicting access on the next iteration.

### 10.8 Program arguments

The `argv` parameter of `main` (`spec/language.md` §2.3) is a slice of raw C strings. Its lifetime covers the whole of `main`.

### 10.9 Static data

String literals and top-level `const` data have static storage (static lifetime, outliving every function call). They behave as static shared borrows. Writing to static data outside `unsafe` is an error (**E003**). Top-level `var` globals may not have type `own(T)` (`spec/language.md` §6.4).

### 10.10 Regions

Arena regions are specified in `spec/memory.md` §1. `a.alloc(val)` returns `mut(a, T)` tied to `ref(a, Arena)`; `a.reset()` requires `^a`, so use-after-reset is statically rejected as **E001** under §10.4.

### 10.11 Concurrency

Structured concurrency (`scope`, `start`, `spawn`) is specified in `spec/concurrency.md`. A `scope` introduces a lexical lifetime `s` joined before `}`, allowing child tasks to hold `ref(s, T)` (requiring `Sync(T)`) or exclusive `mut(s, T)` borrows of outer locals under §10.4, and moving `Send(T)` values. Data races are prevented statically in safe code and remain undefined behaviour inside `unsafe` (for example via FFI).

---

## 10.12 Formal checking algorithm and `judge` certificates

This section specifies the per-function checker and its integration with `spec/rules.md` §D.1 and §G.4.3.

### Phases (per function)

1. **CFG construction:** lower the typed function body to basic blocks with explicit edges for `if`, `match`, `while`, `for`, `break`, `continue`, `return`, and implicit scope-exit drop points.
2. **Ownership dataflow (forward):** compute `State[P](x) in {Owned, Moved, Freed}` at each point `P`. Reject **E002** on use of `Moved`/`Freed`, partial moves, and `Owned`/`Moved` join mismatches (§10.7).
3. **Origin propagation and borrow liveness:** compute `Origins(r)` (the set of loans a borrow variable `r` may hold) as a fixed point: `r = &pi` or `r = ^pi` adds the new loan `l` to `Origins(r)`; `r2 = r1` propagates `Origins(r1)` into `Origins(r2)`; a call returning a borrow tied to parameter `p` (§10.6) propagates `Origins(p)` into the result's origins. Then compute `LiveVars[P]` by standard backward liveness over the CFG. A loan `l` is in `L[P]` if any `r` with `l in Origins(r)` is in `LiveVars[P]`, or if `l` is tied to a named parameter/return lifetime.
4. **Conflict check (per instruction):** at each point `P`, check the instruction's place accesses against `L[P]` using the conflict matrix of §10.4. Emit **E001** / **E003** / **E012** with full path diagnostics.
5. **Drop insertion:** at every scope exit, `return`, `break`, `continue`, and overwriting assignment, record a drop for every local `x` with `State[P](x) == Owned` and verify no loan in `L[P]` overlaps `x`.

### Obligation report and `judge` certificate (`spec/rules.md` §G.4.3)

- Each function's borrow checks are reported in the obligation engine as `checked by borrow rules (§10)`.
- For `safec --judge` (M14), the compiler emits a per-function **borrow certificate** into the core file containing:
  1. the function's CFG and place-access annotations;
  2. the inferred ownership state map `State[P]` at each basic-block entry;
  3. the inferred live loan set `L[P]` at each basic-block entry.
- `judge` verifies the certificate in a single linear pass per basic block (no fixed-point iteration needed): it checks that `State` and `L` are consistent with every instruction, every edge/join, and the conflict matrix of §10.4. Any mismatch rejects the certificate.