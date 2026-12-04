# SafeC Structured Concurrency

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md`, `spec/borrow-checker.md`, `spec/rules.md`, and `spec/dyn.md`.

Related: `spec/language.md` (§1.4, §14.2, Annex A), `spec/borrow-checker.md` (§10.4, §10.6, §10.11), `spec/dyn.md` (§4).

---

## 1. Model and goals

SafeC uses **lexical structured concurrency** without `async`/`await` function colouring or detached tasks:

- Every concurrent task has a lexical owner: its innermost enclosing `scope { ... }` block.
- No task may outlive its enclosing `scope`. Leaving `scope` (normally, by `return`/`break`/`continue`, by timeout, or by child failure) cancels unfinished children, waits for all children to exit, and runs deterministic `own(T)` drops.
- No detached task primitive exists in safe code.
- **Dual execution backend:**
  - In **static C99** output, `scope` lowers to scoped OS threads (C11 `<threads.h>` / POSIX `pthreads` + `<stdatomic.h>`), giving true CPU parallelism with compile-time data-race freedom.
  - In **`--dynamic` / interpreter** mode (`spec/dyn.md`), `scope` runs on a cooperative scheduler with non-blocking reactor I/O.

---

## 2. Syntax and keywords

- **Reserved keywords (3):** `scope`, `start`, `spawn`.
- **Contextual keyword (1):** `timeout`, recognised only immediately after `scope` (`scope timeout(dur) { ... }`).
- **Duration literals:** an integer literal immediately followed by `ms`, `s`, `m`, or `h` (e.g. `250ms`, `5s`) is a duration value in milliseconds (`u64`).
- **Library functions (not keywords):** `join(t)`, `cancel(t)`, `select(a, b, ...)`, `sleep(dur)`, `checkpoint()`.

```
scope timeout(5s) {
    const a = start fetch(&cfg, "a");
    const b = spawn fetch(&cfg, "b");
    const x = join(a);
    const y = join(b);
}
```

### `start` vs `spawn` (error ownership)
- `start expr` launches a child task in the innermost enclosing `scope` whose failure is **owned by the scope**: if the child returns an error or traps, the scope cancels all sibling tasks, waits for them, and propagates the failure out of the scope.
- `spawn expr` launches a child task in the innermost enclosing `scope` whose failure is **owned by the task handle**: a failure does not cancel siblings and is delivered only to the caller of `join(t)` (as `Result(T, Err)`).
- Both `start` and `spawn` are equally bounded by the enclosing `scope`. Calling `start` or `spawn` outside any `scope` is a compile-time error.

---

## 3. Borrow-checker integration and data-race freedom

A `scope` introduces a lexical lifetime `s` covering the scope block up to its implicit join barrier at `}`:

- **Task handle type:** `start` / `spawn` return `Task(s, T)` (non-`Copy`, bound to lifetime `s`). A `Task(s, T)` cannot escape `scope` (enforced by `borrow-checker.md` §10.5).
- **Scoped borrows:** because `scope` joins all children before exiting `}`, a child task may capture outer locals by `ref(s, T)` or `mut(s, T)` without requiring static lifetimes or `Arc`:
  - Multiple sibling tasks may hold `ref(s, T)` to the same outer place simultaneously (`Sync(T)` required for parallel threads).
  - At most one task (or the parent) may hold `mut(s, T)` to a given place at a time (`borrow-checker.md` §10.4 conflict matrix). Disjoint struct fields (`^st.a` in task 1, `^st.b` in task 2) are allowed.
- **`Send(T)` and `Sync(T)` requirements:**
  - `Send(T)`: values of type `T` may be moved into another thread. Compiler-satisfied for primitives, `own(T)` (when `T: Send`), and aggregates whose fields are `Send`; excluded for `ptr(T)` and non-thread-safe `gc(T)`.
  - `Sync(T)`: values of type `T` may be shared via `ref(s, T)` across threads. Compiler-satisfied for `Copy` value types, `own(T)` (when `T: Sync`), and `libsafec` synchronization primitives (`Mutex(T)`, `Atomic(T)`, `Channel(T)`).
  - In `--dynamic` cooperative mode (single-threaded VM), `Send`/`Sync` are trivially satisfied.

---

## 4. Cancellation, timeouts, and cleanup

- **Cooperative cancellation:** `cancel(t)` or scope timeout sets the task's cancellation flag. Cancellation is observed at blocking operations (`join`, `select`, `sleep`, I/O) and explicit `checkpoint()` calls.
- **Deterministic drops:** when a task is cancelled or finishes, its local `own(T)` values are dropped in reverse declaration order (`borrow-checker.md` §10.3) before the scope's join barrier completes.
- **Scope exit order:**
  1. Wait for all children (or cancel unfinished children if exiting early via `return`, `break`, `continue`, timeout, or `start` failure).
  2. Join all children so no child borrow of lifetime `s` remains live.
  3. Drop locals declared inside `scope` in reverse declaration order.

---

## 5. Synchronization primitives (`libsafec`)

All synchronization primitives are library types in `libsafec` (no new keywords). They satisfy `Sync(Self)` when their payload satisfies `Send(T)` (or `Send(T)` + `Sync(T)` for `RwLock(T)`), so multiple tasks in a `scope` can share them via `ref(s, ...)`.

### 5.1 `Mutex(T)`
Data-owning mutual exclusion lock (lowers to C11 `mtx_t` / POSIX `pthread_mutex_t` + inline `T`):
- `Mutex.new(val: T) -> Mutex(T)` — moves `val` into the mutex.
- `m.lock() -> MutexGuard(a, T)` (receiver `self: ref(a, Mutex(T))`) — blocks until acquired; returns an owned guard tied to `a`.
- `m.try_lock() -> Option(MutexGuard(a, T))` — non-blocking acquisition.
- Deref-borrowing on `MutexGuard(a, T)` yields `ref(_, T)` or `mut(_, T)` (requiring `var g = m.lock()`). Dropping `g` at scope exit (`borrow-checker.md` §10.3) releases the lock. Because `T` is unreachable except through a live guard, unsynchronized access is a compile-time error.
- `MutexGuard(a, T)` is **not** `Send`: a lock must be released by the same task that acquired it.

### 5.2 `RwLock(T)`
Reader-writer lock (lowers to POSIX `pthread_rwlock_t` + inline `T`):
- `RwLock.new(val: T) -> RwLock(T)` (requires `T: Send` and `T: Sync` for `RwLock(T): Sync`).
- `rw.read() -> ReadGuard(a, T)` — shared access (`ref(_, T)`).
- `rw.write() -> WriteGuard(a, T)` — exclusive access (`mut(_, T)`).
- Guards unlock on scope-end drop and are not `Send`.

### 5.3 `Atomic(T)`
Lock-free atomic cell for `bool` and integer types (`i8`..`i64`, `u8`..`u64`), lowering to C11 `<stdatomic.h>`:
- **Memory orderings:** `enum Ordering { Relaxed, Acquire, Release, AcqRel, SeqCst }`.
- **Operations** (all take `self: ref(_, Atomic(T))`):
  - `Atomic.new(val: T) -> Atomic(T)`
  - `a.load(ord: Ordering) -> T`
  - `a.store(val: T, ord: Ordering)`
  - `a.swap(val: T, ord: Ordering) -> T`
  - `a.fetch_add(delta: T, ord: Ordering) -> T` / `a.fetch_sub(delta: T, ord: Ordering) -> T` (wrapping, §4.1)
  - `a.cas(expected: T, desired: T, ok_ord: Ordering, fail_ord: Ordering) -> Result(T, T)`
- `Atomic(T)` is always `Send` and `Sync` and never blocks.

### 5.4 `Channel(T)`
Typed Go-style CSP channel (requires `T: Send`), usable for both pipelines and actor inboxes:
- `Channel.new(cap: u64) -> Channel(T)` (`cap == 0` for unbuffered rendezvous; `cap > 0` for bounded ring buffer).
- `ch.send(val: T) -> Result(void, ClosedErr)` — moves `val` into the channel; blocks if full (and observes scope cancellation).
- `ch.recv() -> Option(T)` — receives next value, or `None` once closed and drained (observes scope cancellation).
- `ch.close()` — marks channel closed so waiting receivers wake with `None`.
- `select(arms...)` — waits until one of several `recv`/`send`/`timeout` operations is ready, then runs that arm.

---

## 6. Trap recovery

- In static SafeC, traps inside a task abort the process by default.
- In `--dynamic` host-embedded mode (`spec/dyn.md` §4), `sc_vm_call` acts as a `catch_trap` boundary so a failing script task cancels its scope cleanly and returns an error to the C host without crashing the host process.