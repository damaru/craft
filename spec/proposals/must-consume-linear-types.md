# Proposal: Opt-In Linear Resources via `pragma(must_consume)`

Status: **Adopted and implemented (2026-12-20)** — `pragma(must_consume)` implemented in `sema/pragma.c`, `sema/adt_host.c`, `check/elab.c` (`borrow/{ok,err}_must_consume.sc`).
Amends: `spec/language.md` §3.1 (pragmas), §10.2–§10.3 (ownership), §15.2 (diagnostics); `spec/grammar.md` §2.1 (`pragma_name`); `spec/borrow-checker.md` §10.7 (control-flow joins and drops).
Source: Pomarlang linear `own` types (`research-docs/pomar.md` §3.3), Austral linear types, Rust "Must Move" / linear-type RFC discussions.

---

## 1. Problem

SafeC's core ownership model is **affine**: every owner (`own(T)` or `Drop`) may be used *at most once* and is automatically dropped on scope exit (and on unmatched control-flow join edges, with zero drop flags).

Affine `Drop` is ideal for memory (`Vec`, `String`, `own(T)`, `Arena`) and locks (`MutexGuard`), whose cleanup cannot fail. However, a small class of systems resources have **fallible or semantically required teardown**:
- `File.close(self: File) -> Result(void, IoErr)` (flushing/closing can fail on NFS or full disks);
- `BufWriter.finish(self: BufWriter) -> Result(void, IoErr)` (dropping silently discards unflushed errors);
- `DbTx.commit(self: DbTx) -> Result(void, DbErr)` / `DbTx.rollback(self: DbTx)`;
- `Task(s, R).join(self: Task(s, R)) -> Result(R, Cancelled)` (currently only a `warn` lint `unwaited_child`).

Because `Drop.drop(self: ^T) -> void` cannot return a `Result`, affine types must either silently swallow teardown errors or trap. Making *all* types linear (like Pomarlang) would burden ordinary code with manual cleanup on every early return; making linearity **opt-in per type** gives library authors hard compile-time guarantees only where teardown must not be silently skipped.

---

## 2. Design

Introduce an item pragma **`pragma(must_consume)`** applicable to `struct` and `enum` declarations:

```safec
pragma(must_consume)
pub struct Tx {
    /* private fields */
}

pub fn Tx.commit(self: Tx) -> Result(void, DbErr) {
    // consumes `self` by destructuring / inner unsafe teardown
}

pub fn Tx.rollback(self: Tx) -> void {
    // consumes `self`
}
```

### 2.1 Rules

1. **Non-`Copy`, non-`Zeroable`, non-`Drop`:**
   - A `pragma(must_consume)` type is an **owner** (non-`Copy`, non-`Zeroable`).
   - Satisfying `Drop` for a `pragma(must_consume)` type is a compile error (**E3xx**: a linear type has no implicit destructor).
2. **Structural propagation:**
   - Any `struct`, `enum`, tuple, or fixed array containing a `must_consume` type is itself `must_consume` (unless inside `Option`/`Result`, which is also `must_consume` when instantiated with a `must_consume` payload!).
   - A `must_consume` type may **not** be placed inside `own(T)` (since `free`/`Drop` would implicitly drop it), `gc(T)` (**E013**), `Arena` (**E320**), `Rc`/`Arc`, or `dyn_own` unless a consuming destructor exists. (v1 recommendation: forbid `must_consume` inside `own`/`Rc`/`Arc`/`gc`/`Arena`/`dyn_own`, keeping linearity strictly stack/by-value.)
3. **Consumption requirement (Step 5 borrow checker):**
   - Every local binding of a `must_consume` type must be in state `Moved` along **every reachable exit path** of its enclosing block — normal fall-through, `return`, `break`, `continue`, and `?`.
   - Reaching a block exit (or a control-flow join where one branch consumed `x` and another did not) while `x` is still `Owned` is a **compile error** (no edge-inserted implicit drop is permitted for `must_consume` types!).
   - Calling `drop(x)` on a `must_consume` type is rejected.
4. **How the declaring unit consumes a `must_consume` value:**
   - Outside the declaring unit, callers consume the value by passing it to a by-value method (`tx.commit()?`, `tx.rollback()`) or returning it.
   - Inside the declaring unit, a by-value function consumes `self` by destructuring its fields (`const Tx { handle } = self;`), leaving no `must_consume` value unconsumed.
5. **Early exits (`?` and `defer`):**
   - If a function holds a `must_consume` `tx` and uses `?` on a fallible operation before `tx.commit()?`, the borrow checker flags `tx` as unconsumed on the `?` error edge.
   - The caller must either handle the error with `or else (e) { tx.rollback(); return Err(e); }` or register a `defer (e) { ... }` (note: moving `tx` inside `defer (e)` would require linear-aware `defer`, see §4).

### 2.2 Example

```safec
fn transfer(a: u64, b: u64, amt: u64) -> void or DbErr {
    var tx = db.begin()?;
    tx.debit(a, amt) or else (e) {
        tx.rollback();
        return Err(e);
    };
    tx.credit(b, amt) or else (e) {
        tx.rollback();
        return Err(e);
    };
    tx.commit()?;          // `tx` is Moved on both Ok and Err of commit()
    return Ok(void);
}
```

Forgetting `tx.rollback()` on either `or else` branch — or forgetting `tx.commit()` before returning — is a hard compile error naming the unconsumed binding and the exact exit path.

---

## 3. Interaction with Existing Subsystems

- **Borrow checker (`spec/borrow-checker.md`):** Step 5 already tracks `Owned` / `Moved` states on every CFG edge with zero runtime drop flags. `must_consume` simply turns "insert implicit drop on `Owned` edge" into a compile error for `must_consume` types.
- **Generics (`spec/generics.md`):** Abstract `T: type` in a generic function assumes affine (`Drop`-able) by default, so `must_consume` types cannot be passed to unconstrained `Vec(T)` or `fn ignore(T: type, x: T)` unless a future `where Linear(T)` opt-in is added. This preserves backwards compatibility for all generic containers.
- **C99 lowering:** Zero runtime cost, zero drop flags, identical C99 struct layout to ordinary structs.
- **Proofs:** No impact on `spec/rules.md` or `judge`.

---

## 4. Open Questions

1. **Should `defer (e)` be allowed to consume a `must_consume` local?** Allowing `defer (e) { tx.rollback(); }` on the error edge would make `?` ergonomic alongside `must_consume` without repeating `or else (e) { tx.rollback(); return Err(e); }` at every line, while still guaranteeing consumption statically.
2. **Trapping paths (`trap(msg)`, out-of-bounds index):** Trapping aborts the process (no normal return), so `must_consume` obligations are trivially satisfied on trap edges (consistent with Pomar and Austral).
3. **Standard library candidates:** Which `std/` types (if any) should adopt `pragma(must_consume)` in v1 vs staying affine? (Strongest candidate: a new `BufWriter.finish` or `Tx`-style wrappers; `File` should likely stay `Drop` by default so simple scripts aren't burdened, while offering an explicit `File.close(self) -> Result(void, IoErr)`.)
