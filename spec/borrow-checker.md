# SafeC Borrow Checker

Status: draft, extracted from `spec/language.md` section 10 on 2026-12-01. Section numbers
are kept so that citations such as `§10.4` remain valid. The language document refers
here for these rules. This document is replaced as the checker design is refined.

Related: `spec/language.md` (the language), `spec/proofs.md` (proof and law syntax, not
yet written), `experiments/prototype/docs/prototype-plan.md` (the obligation engine that implements these rules in the
prototype).

## 10. Ownership, borrowing, and lifetimes

The borrow checker enforces the rules of this section. It is built in stages, as described in `research-docs/plan.md`.

### 10.1 Owned values
- `own(T)` is an owned pointer. It is the only type that may be freed.
- An owned value is declared with its constructor: `const p: own(T) = ...;`.
- At every program point each owned value is in one of four states: owned, moved, borrowed, or freed.

### 10.2 Moves
- Assigning an owned value, initializing a variable with it, or passing it to an `own(T)` parameter moves it.
- After a move the source is unusable until it is reassigned. Any use is error E002, reported with the location of the move.
- Moving an `own(T)` into the GC arena is an explicit conversion (§11.4).
- A field cannot be moved out of a struct. An `own(T)` field is used only through its struct as a whole, and a use of the field to move it is error E002 (Q36).
- A move needs ownership of the place moved from. Moving out of a place reached through a `ref` or `mut` borrow is an error (Q37).

### 10.3 Freeing
- An owned allocation is freed exactly once. It is freed by an explicit `free(p)` if the program makes one; otherwise it is freed when its scope ends. An allocation that has been moved is not freed by its former owner.
- `free(p)` requires `p` to be an owned pointer. On a borrow, a raw pointer, or a `gc` pointer it is error E012.
- Freeing an owned value while a borrow of it is live is error E001.
- A second `free` of the same value is error E002.
- Releasing a struct releases its `own(T)` fields first, recursively, in reverse declaration order. This applies to `free(p)` and to the scope-end drop (Q41).
- Every value whose type contains `own(T)` is an owner: a struct, an array, or a value containing one. Moving out of an indexed place `a[i]`, or out of a place reached through `*p`, is error E002 (Q42).
- The point at which a value is freed is visible in the source or in the diagnostic.
- At a `return` or `break`, the owned values of the scopes being left are dropped in reverse declaration order.
- Assigning to a live owner drops the value it held, as in a `free` of that value, and takes the new value (Q43). Assigning to an owner that holds no live value (after a move) is an initialization.

### 10.4 Borrows and liveness
- `ref(T)` is a shared borrow. `mut(T)` is an exclusive borrow.
- Any number of shared borrows may be live at once.
- An exclusive borrow is error E001 while another borrow of the same value is live.
- A shared borrow is error E001 while an exclusive borrow is live.
- Writing through a shared borrow is error E003.
- A borrow is live from its creation to its last possible use on each path. A drop at the end of a scope counts as a use.
- A borrow whose last use has passed does not conflict with a later access.
- Reborrowing a `mut(a, T)` with `&m` or `^m` creates a `ref(b, T)` or `mut(b, T)` whose lifetime `b` is bounded by `a`; `m` is frozen (cannot be used) while `b` is live.
- A conflict diagnostic names the owned value, every conflicting borrow, the lines where each borrow is used again, and the control-flow path to the conflict.

### 10.5 Lifetimes inside bodies
- Lifetimes of borrows inside a function body are inferred from their uses.
- A returned or stored borrow is an error if its source may be freed or moved before the borrow's last use.
- Returning a borrow of a local value is an error.

### 10.6 Named lifetimes
- A lifetime is a compile-time parameter declared as `a: lifetime`, in the same way a type is declared as `T: type`.
- A lifetime is passed to a constructor as its first argument: `ref(a, T)`.
- A lifetime is written only where a relation must be named. Otherwise it is inferred.
- A lifetime shared by a parameter and a result ties the result to that parameter (§9.3).
- A captured borrow carries the lifetime of the borrow it captures (§7.6).
- Lifetime parameters on `struct` and `union` declarations are TBD.

### 10.7 Control flow
A borrow used on one branch of a conditional keeps the borrow live at the join. Liveness follows the paths of the program.

### 10.8 Program arguments
The `argv` parameter of `main` (§2.3) is a slice of raw C strings. Its lifetime covers the whole of `main`.

### 10.9 Static data
String literals and `const` data have static storage. They are static shared borrows. Writing to static data outside `unsafe` is an error.

### 10.10 Regions
Arena regions are described in §11.3.

### 10.11 Concurrency
There are no threads in v0.x. Data races are undefined inside `unsafe` (for example via FFI).

