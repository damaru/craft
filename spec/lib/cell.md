# std/cell: single-threaded interior-mutability cells

Date: 2026-12-05
Status: Specified-anchor
Tier: 1
Anchor: `spec/memory.md` §2b (normative); `spec/language.md` §11.4, §9.8; `spec/borrow-checker.md` §10.4, §10.6; `spec/concurrency.md` §3; `spec/rules.md` B.4, C.5; `spec/dyn.md` §2.2
Depends on: `std/error` (`BorrowErr` satisfies `Error`)
Replaces: none (C has no equivalent; stands in for mutable globals and shared mutable state under shared borrows)

## Purpose and scope

A shared borrow never permits a write (`borrow-checker.md` §10.4). Data reachable only through shared access (the target of a `gc(T)` handle, the payload of an `Rc(T)`, the internals of `Dyn`) is mutated through a cell. `std/cell` supplies the two single-threaded cells:

- `Cell(T)`: copy-in, copy-out cell for `Copy` types; hands out values, never borrows.
- `RefCell(T)`: any `T`, with a run-time borrow state checked by guards `Ref(a, T)`, `RefMut(a, T)`.

Not in scope: thread-safe sharing (`Mutex(T)`, `RwLock(T)`, `Atomic(T)` in `std/sync`, `memory.md` §2b), reference counting (`std/mem`), and lazily initialised cells (not specified; no `OnceCell`).

## Import

```
use cell = include("std/cell.sc");
```

After the import: `cell.Cell`, `cell.RefCell`, `cell.Ref`, `cell.RefMut`, `cell.BorrowErr`. The guards are normally obtained from `RefCell` methods and named only in type annotations.

## Types

All types are library types built with `unsafe` (`memory.md` §2b).

```
pub struct Cell(T: type) where Copy(T) { /* private: T */ }
pub struct RefCell(T: type) { /* private: T value; isize state */ }
pub struct Ref(a: lifetime, T: type)    { /* private: ref(a, RefCell(T)) */ }
pub struct RefMut(a: lifetime, T: type) { /* private: ref(a, RefCell(T)) */ }
pub enum BorrowErr { SharedLive, ExclusiveLive }
```

| Property | `Cell(T)` | `RefCell(T)` | `Ref(a, T)`, `RefMut(a, T)` | `BorrowErr` |
|---|---|---|---|---|
| `Copy` | no | no | no | yes (plain enum) |
| Owner / needs a drop | exactly when `T` is / does (`language.md` §9.8); in practice only `Copy` `T`, so never | exactly when `T` is / does | owner, `Drop` | no |
| `Zeroable` | when `T` is (new, L-cell-5) | when `T` is; all-zero state is unborrowed | no | yes (zero is `SharedLive`; no state is derived from it) |
| `Send` | when `T` is `Send` | when `T` is `Send` | no | yes |
| `Sync` | never | never | no | yes |
| Variance in `T` | invariant (`borrow-checker.md` §10.6) | invariant | follows the guard's `T` (invariant) | n/a |
| GC-carrying | when `T` is | when `T` is | when `T` is | no |
| C layout | struct with one member of type `T` (same size and alignment as `T`) | struct `{ T v; ptrdiff_t state; }` (new; field order and names not guaranteed) | struct holding one pointer | enum tag |

- `Cell(T)` exists only for `T` satisfying `Copy`: the declaration is `pub struct Cell(T: type) where Copy(T)` (`grammar.md` §2.2, `generics.md` §1, Q156). A `Cell` of a non-`Copy` `T` is **E505** where the type `Cell(String)` is written (no satisfaction of `Copy(String)`), not only at construction; a type that holds a `Cell(T)` repeats `where Copy(T)`.
- `RefCell(T)`'s borrow state is a signed count: `0` unborrowed, `n > 0` for `n` shared borrows, `-1` one exclusive borrow. The all-zero value is therefore the unborrowed state (`memory.md` §2b).
- `BorrowErr` is the plain enum `{ SharedLive, ExclusiveLive }` naming the borrow that blocked the request (`memory.md` §2b). As a plain enum it is `Zeroable` (zero is the first variant) and `Send`/`Sync`.
- A guard holds a shared borrow of the cell for its lifetime `a`, so the cell cannot be moved, dropped or reassigned while a guard is live (`borrow-checker.md` §10.4). `Ref` and `RefMut` are neither `Send` nor `Sync` (`concurrency.md` §3 table).
- A place of a cell type is interior-mutable: it may not be read in a `requires`/`ensures` expression (**E513**, `rules.md` B.4), in a C.3a fact term, or in a proof (**E503**, `rules.md` C.5). Both cells are on the closed interior-mutability list (`language.md` §7.2, Q155, Q162): a place of a cell type is never emitted as a C `const`-defined object and a pointer to it is never `restrict`-qualified.
- A cell may be the target of a `gc` handle (`gc(RefCell(Node))`, `language.md` §11.4): the checked way to mutate GC-managed data in safe code. A `RefCell` or `Cell` of a GC-carrying `T` is GC-carrying and thus neither `Send` nor `Sync` (`concurrency.md` §3).

## Requirements

None declared. Satisfactions provided:

- `Drop(Ref(a, T))` and `Drop(RefMut(a, T))`: dropping a guard restores the borrow state (shared count decremented, or exclusive state cleared). There is no operation that ends a guard without dropping it.
- `Error(BorrowErr)`: `message` returns a `str(static)` literal per variant (`spec/errors.md` §3, `std/error`).
- `RefCell(T)` and `Cell(T)` get `Send` structurally from the table (`concurrency.md` §3: "cells: when `T` is `Send`"); no `unsafe satisfy` is written.

## Functions and methods

### Cell(T) (`memory.md` §2b)

```
pub fn Cell(T: type).new(v: T) -> Cell(T);   // Copy(T) is the type's where clause (implied bound)
pub fn Cell(T: type).get(self: ref(Cell(T))) -> T;
pub fn Cell(T: type).set(self: ref(Cell(T)), v: T);
pub fn Cell(T: type).replace(self: ref(Cell(T)), v: T) -> T;
```

- `new`: wraps `v`. O(1), no allocation.
- `get`: returns a copy of the current value. `set`: stores `v`, discarding the old value (no drop is needed: `T` is `Copy`). `replace`: stores `v`, returns the old value. All O(1), no allocation, never trap. They take `self: ref(...)`, so they work through any shared borrow, including `&g` of a `gc(Cell(T))`.
- No operation lends a borrow of the contents, so no borrow into a `Cell` can be invalidated.

(new) One consuming accessor, the analogue of `RefCell.into_inner`:

```
pub fn Cell(T: type).into_inner(self: Cell(T)) -> T;
```

### RefCell(T) (`memory.md` §2b)

```
pub fn RefCell(T: type).new(v: T) -> RefCell(T);
pub fn RefCell(T: type).borrow(a: lifetime, self: ref(a, RefCell(T))) -> Ref(a, T);
pub fn RefCell(T: type).borrow_mut(a: lifetime, self: ref(a, RefCell(T))) -> RefMut(a, T);
pub fn RefCell(T: type).try_borrow(a: lifetime, self: ref(a, RefCell(T))) -> Result(Ref(a, T), BorrowErr);
pub fn RefCell(T: type).try_borrow_mut(a: lifetime, self: ref(a, RefCell(T))) -> Result(RefMut(a, T), BorrowErr);
pub fn RefCell(T: type).into_inner(self: RefCell(T)) -> T;
```

- State machine: `borrow` succeeds unless an exclusive borrow is live and increments the shared count; `borrow_mut` succeeds only when no borrow (shared or exclusive) is live and sets the exclusive state.
- `borrow` / `borrow_mut`: a conflicting request **traps** (`language.md` §14.4, kind `explicit`), with a message naming the cell's type and the conflicting borrow (L-cell-3). Shared-count overflow traps (new). O(1), no allocation.
- `try_borrow` returns `Err(BorrowErr.ExclusiveLive)` when an exclusive borrow is live; `try_borrow_mut` returns `Err(BorrowErr.SharedLive)` when shared borrows are live and `Err(BorrowErr.ExclusiveLive)` when an exclusive borrow is. Neither traps; O(1).
- `into_inner`: consumes the cell and returns the value. It needs no check: a guard's lifetime ties it to a shared borrow of the cell, so a cell with a live guard cannot be moved (`borrow-checker.md` §10.4).
- **Guards (Q155).** `Ref(a, T)` satisfies `Deref` and `RefMut(a, T)` satisfies `Deref` and `DerefMut` (`language.md` §7.2, `memory.md` §2b): `&g` is `ref(_, T)`, `^g` is `mut(_, T)` (needs a `var` guard binding, as for `MutexGuard`, `concurrency.md` §5), and field access, indexing and method calls on `g` resolve on `T` after the guard's own type. The satisfactions bind qualified associated functions (not `self` methods: a `Deref` type declares none, E321):

```
pub fn Ref(a: lifetime, T: type).deref(b: lifetime, g: ref(b, Ref(a, T))) -> ref(b, T);
pub fn RefMut(a: lifetime, T: type).deref(b: lifetime, g: ref(b, RefMut(a, T))) -> ref(b, T);
pub fn RefMut(a: lifetime, T: type).deref_mut(b: lifetime, g: mut(b, RefMut(a, T))) -> mut(b, T);
satisfy(a: lifetime, T: type) Deref(Ref(a, T), T)         { const deref = Ref(a, T).deref; }
satisfy(a: lifetime, T: type) Deref(RefMut(a, T), T)      { const deref = RefMut(a, T).deref; }
satisfy(a: lifetime, T: type) DerefMut(RefMut(a, T), T)   { const deref_mut = RefMut(a, T).deref_mut; }
```

  The result borrows the guard (lifetime `b`), so the guard cannot be dropped, moved or reassigned while a derived borrow is live. O(1). No user expression has type `ref(_, Ref(a, T))`: guard operations are consuming associated functions or live on the cell.
- (new) One more operation, the safe form of "swap the whole value":

```
pub fn RefCell(T: type).replace(self: &RefCell(T), v: T) -> T;
```

  Moves `v` in and returns the old value, trapping like `borrow_mut` if any borrow is live. The old value is returned, not dropped, so it works for `T` that needs a drop. O(1).

## Errors

- `BorrowErr { SharedLive, ExclusiveLive }` satisfies `Error` (`spec/errors.md` §3); `message` returns a `str(static)` literal: `"cell is shared-borrowed"` for `SharedLive` and `"cell is exclusively borrowed"` for `ExclusiveLive` (new texts).
- Traps: `borrow`/`borrow_mut`/`replace` on a conflicting state; shared-count overflow.
- Diagnostics raised by misuse: **E505** (`Cell` of a non-`Copy` `T`), **E513** (cell place read in a contract), **E503** (cell place in a proof), **E013** (a cell holding a type that needs a drop inside `gc`, e.g. `gc(RefCell(own(U)))`), **E001** (a guard live across a move, drop or reassignment of the cell), **E003** (writing through a shared borrow of a cell instead of using `set`/`borrow_mut`), **E304** (a `Ref`/`RefMut`, a `gc` holding cell, or `Sync`-needing capture moved into a task).

## Safety

- `unsafe` surface: writing through a `ref` to the cell storage (`set`, `replace`, `RefMut` access) and the guards' pointer-to-borrow conversions. The signatures expose none of it.
- Invariants: (1) `Cell` never exposes a borrow of its contents; (2) `RefCell`'s state always equals the number and kind of live guards, because guards are `Drop` owners that cannot be forgotten or duplicated (not `Copy`, no operation ends one except drop); (3) a `RefMut` guard is the only path to the contents while its state is set; (4) a cell is never `Sync`, so no cell is observable from two threads (`Send` moves the whole cell, which is sound because it carries no borrows); (5) no cell-typed object is emitted as a C `const` object or placed in read-only storage (see lowering).
- `unsafe satisfy Send` is not written: `Send` follows the structural rule of `concurrency.md` §3.

## C lowering and platform

- `Cell(T)` lowers to a struct with the single member of type `T`; a read or write goes through a pointer to that member. `RefCell(T)` lowers to a struct holding the value and a `ptrdiff_t` state. Guards lower to a struct holding a pointer to the cell. `BorrowErr` lowers as a plain enum.
- A `ref(a, Cell(T))` lowers to a C pointer; a write through it is a write through a cast away from `const`. This is defined behaviour in C99 only when the pointed-to object is not itself defined `const` (C99 6.7.3p5). The C output must therefore never define a cell-typed local, field or static as a C `const` object (`language.md` §6.1: the output may omit `const` on `const` bindings, which is what this requires of cells) and must not place them in read-only data (new, binding on the C lowering).
- Pure C99, no allocation, no platform dependency; available on freestanding targets.

## Examples

```
use cell = include("std/cell.sc");

struct Counter { hits: cell.Cell(u32) }

fn bump(c: &Counter) {
    c.hits.set(c.hits.get() + 1);              // mutation through a shared borrow
}

struct Node { val: i32, next: Option(gc(cell.RefCell(Node))) }

fn push(n: gc(cell.RefCell(Node)), v: i32) {
    var g = n.borrow_mut();                    // traps if already borrowed
    g.val = v;                                 // field resolved on Node through DerefMut; g is var
}                                              // g dropped: state restored

fn probe(c: &cell.RefCell(i32)) -> bool {
    const g = c.borrow();
    match c.try_borrow_mut() {                 // Err(SharedLive) while g is live
        Ok(_) => { return false; }
        Err(_) => { return true; }
    }
}
```

## Open questions

- **L-cell-1** Guard deref. **Resolved (Q155):** prelude `Deref(T, U)`/`DerefMut(T, U)` requirements used by `&g`, `^g`, `*g` and one uniform resolution step for `g.field`, `g.m()` and `g[k]`; the guards satisfy them and declare no `self` methods (E321).
- **L-cell-2** `RefMut(a, T)` from a shared borrow of the cell. **Resolved (Q155):** confirmed, no `borrow-checker.md` §10.4 rule is needed (the library is `unsafe` inside, with a run-time flag).
- **L-cell-3** The anchor wants the trap message to name the cell's type. `trap(msg)` takes a `str(static)`, and naming `T` needs `type_name(T)` from the Candidate `std/meta`. Options: fixed texts ("RefCell already borrowed", "RefCell already mutably borrowed") or depend on `std/meta`. Recommend fixed texts until `std/meta` is Specified.
- **L-cell-4** **Resolved (Q156):** `struct`, `enum` and `union` declarations take a `where` clause of requirement constraints (`grammar.md` §2.2); `Cell(T: type) where Copy(T)` rejects `Cell(String)` at the type expression, and the methods need no repeated constraint (implied bound).
- **L-cell-5** **Resolved (Q162):** `Cell(T)` is `Zeroable` iff `T` is, and is on the interior-mutability list (`language.md` §7.2).
- **L-cell-6** Guard thread safety. **Resolved (Q155):** `Ref`/`RefMut` are neither `Send` nor `Sync` (`concurrency.md` §3); the cells are `Send` when `T` is and never `Sync`.
