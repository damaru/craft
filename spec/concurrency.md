# SafeC Structured Concurrency

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md`, `spec/borrow-checker.md`, `spec/rules.md`, and `spec/dyn.md`.

Related: `spec/language.md` (§1.4, §14.2, Annex A), `spec/borrow-checker.md` (§10.4, §10.6, §10.11), `spec/dyn.md` (§4).

---

## 1. Model and goals

SafeC uses **lexical structured concurrency** without `async`/`await` function colouring or detached tasks:

- Every concurrent task has a lexical owner: its innermost enclosing `scope { ... }` block.
- No task may outlive its enclosing `scope`. Leaving `scope` (normally, by `return`/`break`/`continue`, by timeout, or by child failure) cancels unfinished children, waits for all children to exit, and runs deterministic owner drops (`own(T)` and `Drop` types).
- No detached task primitive exists in safe code.
- **Dual execution backend:**
  - In **static C99** output, `scope` runs its children on scoped OS threads, giving true CPU parallelism with compile-time data-race freedom. The generated code stays C99: `scope`, `start`, `spawn`, `t.join()`, `t.cancel()`, `checkpoint`, timeouts, and the primitives of §5 lower to calls into the **libsafec thread binding**, and the generated C never includes `<threads.h>`, `<stdatomic.h>`, or `<pthread.h>` (language.md §0.3, Q62).
  - **Thread binding.** The binding is a platform-specific part of libsafec, compiled separately and linked explicitly, like the GC binding (language.md §11.4). It is implemented with C11 `<threads.h>` and `<stdatomic.h>`, with POSIX threads, or with another platform API; that choice is internal to the binding. Its interface header is C99: it declares opaque storage types (for a task, a mutex, a reader-writer lock, a channel, and an atomic cell of each width) whose size and alignment the binding fixes for its platform, and it declares every operation as an ordinary C99 function; the names, storage types and initializers are fixed in `spec/bindings.md` §2 (Q132, Q176; §7 is a pointer stub). A program that uses `scope` or any type of §5 is in the platform-binding portability tier of language.md §0.3 (Q61); a program that does not links nothing for concurrency.
  - An implementation may offer an option to emit C11 atomics or thread calls inline instead of binding calls. Output built with that option is C11, outside design rule 5, and the build report says so.
  - For a program run in the interpreter (dynamic files, `spec/dyn.md`), `scope` runs on a cooperative scheduler with non-blocking reactor I/O.

---

## 2. Syntax and keywords

- **Reserved keywords (3):** `scope`, `start`, `spawn`.
- **Contextual keyword (1):** `timeout`, recognised only immediately after `scope` (`scope timeout(dur) { ... }`).
- **Duration literals:** a decimal integer literal immediately followed by `ms`, `s`, `m`, or `h` (e.g. `250ms`, `5s`) is a duration value in milliseconds (`u64`); the lexical rule is `spec/language.md` §5 (Q112).
- **Contextual special form:** `select { ... }` (§5.5), recognised where an expression or statement starts and `select` is followed by `{` (Q125).
- **Prelude items (not keywords, no import, Q142):** the task operations are methods of the prelude type `Task(s, R)`: `t.join()` and `t.cancel()` (qualified form `Task.join(t)`, by the method desugaring of `spec/language.md` §6.7). The current-task operations `sleep(dur: u64)` and `checkpoint()` are bare prelude names reserved under Q86 (E209 for a user item of that name); POSIX `sleep` is reached only through a qualified `cinclude`. `Task` and the unit-like struct `Cancelled` are compiler-known prelude declarations, like `Option` and `Result`, and reserved type names. None of them is declared in `std/sync`. They need only a thread binding (the `single` fallback suffices, §7.6); `sleep`, `scope timeout(...)` and a timed `select` arm also need a clock (§7.1).

```
const r = scope timeout(5s) {
    const a = start fetch(&cfg, "a");    // fetch returns Result(Page, NetErr)
    const b = spawn fetch(&cfg, "b");
    // join gives Result(Result(Page, NetErr), Cancelled)
    match (a.join(), b.join()) {
        (Ok(Ok(x)), Ok(Ok(y))) => { merge(x, y) }
        default => { Merged.empty() }
    }
};                                       // r: Result(Merged, NetErr), Err when the start child failed
```

### `start` vs `spawn` (error ownership)
- `start expr` launches a child task in the innermost enclosing `scope` whose failure is **owned by the scope**. A `start` child *fails* when its expression has type `Result(T, E)` and it returns `Err(e)`; the scope then cancels all sibling tasks and its own body (§4), waits for them, and evaluates to `Err(e)`. A child whose type is not a `Result` cannot fail this way. A trap ends the process (§6).
- `spawn expr` launches a child task in the innermost enclosing `scope` whose failure is **owned by the task handle**: a failure does not cancel siblings and is delivered only to the caller of `t.join()`, inside the task's result value.
- Both `start` and `spawn` are equally bounded by the enclosing `scope`. Calling `start` or `spawn` outside any `scope` is a compile-time error.

### Value of a `scope` (Q125)
- `scope [timeout(d)] block` is an expression. Its body is an ordinary block (§7.7): its value is the block's tail value, of type `V` (`void` when there is no tail).
- If no `start` child of the scope has a `Result` type, the scope has type `V` and evaluates to the body's value.
- If at least one `start` child has type `Result(T_i, E)`, every such child must have the same error type `E` (error E317 otherwise, naming the children), and the scope has type `Result(V, E)`. It evaluates to `Err(e)`, where `e` is the error of the first `start` child to fail in completion order, or to `Ok(v)` with the body's value `v` when no `start` child failed. Errors of children that fail after the first are dropped.
- The body keeps running after a failure until it reaches the end of the scope: every cancellable operation it then performs returns `Err(Cancelled)` (§4), so the body leaves through its ordinary paths. Reaching the end of the body gives the scope its value; `return`, `?`, and `break`/`continue` to an enclosing loop leave the scope and the enclosing function or loop, and the scope then has no value. On every exit, the scope exit order of §4 applies.
- A scope of type `Result(V, E)` whose value is discarded (in statement position, or bound to `_`) is a warning (lint `unused_scope_result`). Propagating it from a function returning `Result(U, E)` is written `scope { ... }?`.
- A `timeout(d)` that expires cancels the scope's tasks and body in the same way, but is not a failure: the scope's value is still determined by the rules above, and the body sees `Err(Cancelled)` from its cancellable operations.
- **Deadlines are lazy (Q197).** No timer thread watches a deadline. Expiry is noticed when a task of the scope next reaches a cancellable operation (`checkpoint`, `sleep`, a blocking lock, channel or `select` operation, or `join`), which then sees the deadline as passed and the scope as cancelled; a blocking wait is bounded by the time left (`spec/bindings.md` §2.4). The cancellation hooks of `spec/bindings.md` §2.4 (Q144) therefore do not fire at the instant of expiry: a task that runs without reaching a cancellable operation is not interrupted.

### Task operations: `t.join()` and `t.cancel()` (Q125, Q142)
- `fn Task.join(self: Task(s, R)) -> Result(R, Cancelled)` consumes the handle. `R` is the task's result type exactly as written, with no flattening: a task returning `Result(T, E)` gives `Result(Result(T, E), Cancelled)`.
- It returns `Err(Cancelled)` when the task was cancelled before producing its value (by `t.cancel()`, a timeout, or a sibling `start` failure), and also when the joining task is itself cancelled while it waits. A task that is never joined is joined, and its value dropped, at the scope's barrier (§4).
- `fn Task.cancel(self: ref(Task(s, R)))` sets the task's cancellation flag; the handle stays joinable.
- `sleep(dur: u64) -> Result(void, Cancelled)` and `checkpoint() -> Result(void, Cancelled)` (§4) act on the calling task. **Clock capability:** the binding declares `SC_HAS_CLOCK` (`target.HAS_CLOCK`, §7.1); without it, `sleep`, `scope timeout(...)` and a timed `select` arm are E200 at the use site, naming the capability, and everything else stays available. Under `single` with a clock, `sleep` blocks the only thread and returns `Err(Cancelled)` early if the scope deadline passes (§7.6).

---

## 3. Borrow-checker integration and data-race freedom

A `scope` introduces a lexical lifetime `s` covering the scope block up to its implicit join barrier at `}`:

- **Task handle type:** `start` / `spawn` return `Task(s, T)` (non-`Copy`, bound to lifetime `s`). A `Task(s, T)` cannot escape `scope` (enforced by `borrow-checker.md` §10.5).
- **Scoped borrows:** because `scope` joins all children before exiting `}`, a child task may capture outer locals by `ref(s, T)` or `mut(s, T)` without requiring static lifetimes or `Arc`:
  - Multiple sibling tasks may hold `ref(s, T)` to the same outer place simultaneously (`Sync(T)` required for parallel threads).
  - At most one task (or the parent) may hold `mut(s, T)` to a given place at a time (`borrow-checker.md` §10.4 conflict matrix). Disjoint struct fields (`^st.a` in task 1, `^st.b` in task 2) are allowed.
- **`Send(T)` and `Sync(T)` requirements.** `Send(T)` means a value of type `T` may be moved into a task that runs on another thread. `Sync(T)` means a `ref(_, T)` may be shared between such tasks; equivalently, `Sync(T)` holds exactly when `Send(ref(_, T))` holds. Both are prelude requirements with no operations, like `Copy` (`spec/language.md` §9.8). They are **structural**: the compiler satisfies them by the table below, and being `Copy` implies neither.

  | Type | `Send` | `Sync` |
  |---|---|---|
  | integers, floats, `bool`, `char`, plain enums, `void` | yes | yes |
  | `str(a)`, `slice(a, T)`, `ref(a, T)`, `dyn_ref(a, R)` | when `T: Sync` (for `str`: yes) | when `T: Sync` (for `str`: yes) |
  | `mut(a, T)`, `slice_mut(a, T)`, `dyn_mut(a, R)` | when `T: Send` | when `T: Sync` |
  | `own(T)`, `dyn_own(R)`, arrays `[N]T`, structs, enums, tuples | when every part is `Send` | when every part is `Sync` |
  | capture-free function values | yes | yes |
  | closures (`ref`/`mut`/`own((A) -> R)`) | when every captured value (or captured borrow) is `Send` | when every captured value is `Sync` |
  | `ptr(T)` | no | no |
  | `gc(T)` and every GC-carrying type (containing `gc(U)`, including `Dyn`; `spec/language.md` §11.4) | no, unless a thread-aware GC binding states otherwise | no, under the same condition |
  | `Task(s, T)` | no (a handle stays in its `scope`'s task) | when `T: Sync` |
  | single-threaded cells `Cell(T)`, `RefCell(T)` (`spec/memory.md` §2b), `Rc(T)` | no (`Rc`); cells: when `T` is `Send` | no |
  | `RefCell` guards `Ref(a, T)`, `RefMut(a, T)` | no | no |
  | `MutexGuard`, `ReadGuard`, `WriteGuard` | no | when `T: Sync` |
  | `JmpBuf` (`std/setjmp`, `spec/errors.md` §5) | no | no |

  For a trait object, the payload type is erased, so `dyn_ref(a, R)`, `dyn_mut(a, R)` and `dyn_own(R)` are `Send`/`Sync` only when written with the bound in the type: `dyn_own(R + Send)`, `dyn_ref(a, R + Sync)`; coercion to such a type requires the source type to satisfy the bound (`spec/generics.md` §5).
- **Who may satisfy them.** User code may not write `satisfy Send(T)` or `satisfy Sync(T)` for a type the table already covers. A library type whose thread safety rests on `unsafe` code (`Mutex(T)`, `RwLock(T)`, `Atomic(T)`, `Channel(T)`, `Arc(T)`) states it with `unsafe satisfy Send(T) { }` / `unsafe satisfy Sync(T) { }` in the unit that declares the type (`spec/rules.md` H.3); the `unsafe` marks the claim as unchecked, like an `unsafe` block (`spec/language.md` §12). Without such a line, a struct is `Send`/`Sync` only by the structural rule, so a struct holding a `ptr(T)` is neither.
- **Where they are checked.** At `start e` / `spawn e`: every value moved into the task must be `Send`, and every borrow captured by the task must have a `Send` type (so a captured `ref(s, T)` requires `Sync(T)`, and a captured `mut(s, T)` requires `Send(T)`); the result type `T` of the task must be `Send`. A violation is error E304 (`spec/language.md` §15.2), naming the value, its type, and the missing requirement.
- In the interpreter's cooperative mode (single-threaded VM), `Send`/`Sync` are trivially satisfied.
- **Globals:** any task may call any function, so globals are shared by every task. A top-level `var` is accessible only inside `unsafe` (E401, `spec/language.md` §6.4), and a top-level `const` must satisfy `Sync(T)`. Safe code shares mutable global state only through a `const` of a `Sync` interior-mutability type (`Atomic(T)`, `Mutex(T)`).

---

## 4. Cancellation, timeouts, and cleanup

- **Cooperative cancellation:** `t.cancel()`, a scope timeout, or a `start` failure (§2) sets the cancellation flag of the affected tasks and, for a scope-wide cancellation, of the scope's body. The body of a `scope` counts as a task: it has its own flag, hook and slot (§7.4), and `sc_scope_cancel`, a timeout or a sibling failure fires the hooks of every task of the scope and of nested scopes (Q144). There is no unwinding: cancellation is observed only at the *cancellable operations*, which report it in their result (Q125):
  - `t.join() -> Result(R, Cancelled)` (§2);
  - `sleep(d: u64) -> Result(void, Cancelled)` (a `void` payload, constructed `Ok()`, `spec/language.md` §4.3c, Q126);
  - `checkpoint() -> Result(void, Cancelled)`, which returns at once;
  - `Channel` `send` and `recv`, `Mutex.lock`, `RwLock.read`/`write` (§5), and the `cancelled` arm of `select` (§5.5);
  - `libsafec` I/O functions that are cancellation points. The OS binding contract, `spec/bindings.md` §3.4, defines which operations those are (Q175), and the documentation of every library function states whether it is one.
  The non-cancellable twins `Mutex.lock_nc`, `RwLock.read_nc` and `RwLock.write_nc` (§5.1, §5.2, Q144) never report cancellation.
  Once the flag is set, every later cancellable operation in that task returns its cancelled result without blocking. A task that never performs one runs to completion. The task code propagates cancellation with `?` or handles it.
- **Blocking foreign calls are not cancellable.** A foreign function (§13.3 of `spec/language.md`) or a non-cancellable `libsafec` call that blocks does not observe the flag, so a `scope timeout(d)` waits at its barrier until such a call returns, which may be never. A program that needs a bounded wait uses non-blocking foreign calls, or a cancellable `libsafec` wrapper.
- **Deterministic drops:** when a task is cancelled or finishes, its local owners (`own(T)` and `Drop` types) are dropped in reverse declaration order (`borrow-checker.md` §10.3) before the scope's join barrier completes.
- **Scope exit order:**
  1. Wait for all children (or cancel unfinished children if exiting early via `return`, `break`, `continue`, timeout, or `start` failure).
  2. Join all children so no child borrow of lifetime `s` remains live.
  3. Drop locals declared inside `scope` in reverse declaration order.

---

## 5. Synchronization primitives (`libsafec`)

All synchronization primitives are library types in `libsafec` (no new keywords). Each states its thread safety with `unsafe satisfy` lines (§3): `Mutex(T)` and `Channel(T)` are `Send` and `Sync` when `T: Send`; `RwLock(T)` is `Send` when `T: Send` and `Sync` when `T: Send` and `T: Sync`; `Condvar` (§5.2a) and `Atomic(T)` are always both. So multiple tasks in a `scope` can share them via `ref(s, ...)`. `Atomic(T)`, `Ordering` and `fence` live in the Tier 1 module `std/atomic` (always available; a binding without native atomics implements them with a lock, Q170); `Mutex`, `RwLock`, `Condvar` and `Channel` live in `std/sync`, which imports `std/atomic`.

### 5.1 `Mutex(T)`
Data-owning mutual exclusion lock (lowers to a C struct holding the thread binding's opaque mutex storage and an inline `T`; locking and unlocking are binding calls, §1):
- `Mutex.new(val: T) -> Mutex(T)` — moves `val` into the mutex.
- `m.lock() -> Result(MutexGuard(a, T), Cancelled)` (receiver `self: ref(a, Mutex(T))`) — blocks until acquired, or returns `Err(Cancelled)` if the task is cancelled while it waits (§4); the guard is tied to `a`.
- `m.try_lock() -> Option(MutexGuard(a, T))` — non-blocking acquisition.
- `m.lock_nc() -> MutexGuard(a, T)` (Q144) — the non-cancellable twin of `lock`: it returns the guard directly and never reports cancellation. It can block a cancelled task indefinitely, so it is for short critical sections and logging. **Caller obligation:** every holder of a lock taken with `lock_nc` must release it in bounded time, so no code may block on a cancellable wait (`recv`, `send`, `lock`, `read`, `write`, a socket or pipe read) while holding such a guard; the library cannot check this (`spec/lib/sync.md` §6.1).
- `MutexGuard(a, T)` satisfies `Deref(MutexGuard(a, T), T)` and `DerefMut` (`spec/language.md` §7.2, Q155): `&g` yields `ref(_, T)` and `^g` yields `mut(_, T)` (requiring a `var` binding, as in `var g = m.lock()?;`), a shared or exclusive loan on the place `g` for the result's lifetime; field access, indexing and method calls on `g` resolve on `T` after the guard's own type. The guard declares no `self` methods (E321): its operations are consuming associated functions such as `MutexGuard.unlock(g)`. `MutexGuard` satisfies `Drop` (`spec/language.md` §9.8): dropping `g` at scope exit (`borrow-checker.md` §10.3), or with `drop(g)`, releases the lock. Because `T` is unreachable except through a live guard, unsynchronized access is a compile-time error.
- `MutexGuard(a, T)` is **not** `Send`: a lock must be released by the same task that acquired it.

### 5.2 `RwLock(T)`
Reader-writer lock (lowers to a C struct holding the thread binding's opaque reader-writer lock storage and an inline `T`, §1):
- `RwLock.new(val: T) -> RwLock(T)` (requires `T: Send` and `T: Sync` for `RwLock(T): Sync`).
- `rw.read() -> Result(ReadGuard(a, T), Cancelled)` — shared access: `ReadGuard` satisfies `Deref` only (`&g` is `ref(_, T)`).
- `rw.write() -> Result(WriteGuard(a, T), Cancelled)` — exclusive access: `WriteGuard` satisfies `Deref` and `DerefMut` (`^g` is `mut(_, T)`).
- `rw.read_nc() -> ReadGuard(a, T)` and `rw.write_nc() -> WriteGuard(a, T)` (Q144) — the non-cancellable twins of `read` and `write`, with the same properties as `Mutex.lock_nc` (§5.1). Every blocking lock acquisition has a `_nc` twin; channel operations and `join` do not (`sc_scope_exit` is already non-cancellable, and cleanup uses `try_send`).
- Guards declare no `self` methods (E321); see §5.1 and `spec/language.md` §7.2 (Q155).
- Guards satisfy `Drop`, unlock on scope-end drop or `drop(g)`, and are not `Send`.
- **Policy (Q182).** Writers have preference: while a writer waits, new readers block, so a writer is never starved. Reads are not reentrant: a task that holds a `ReadGuard` and calls `read` or `read_nc` again can deadlock behind a waiting writer, and under the `single` binding the nested read traps (`spec/bindings.md` §2.4, §2.6). The `posix` binding must request writer preference explicitly (`PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP`) or build the lock from a mutex and condition variable, and the `c11` binding builds it from `mtx` and `cnd` (§1).

### 5.2a `Condvar` (Q182)
Condition variable (lowers to a C struct holding the thread binding's opaque `sc_cond_t` storage, §1; it holds no `T`). It is always used with a `Mutex(T)` and a held `MutexGuard`:
- `Condvar.new() -> Condvar` — a constant constructor (§5.6).
- `cv.wait(g: MutexGuard(a, T)) -> Result(MutexGuard(a, T), MutexGuard(a, T))` (receiver `self: ref(Condvar)`) — consumes the guard, releases the mutex and blocks until notified, then re-acquires the mutex and returns the guard. `Ok(g)` means woken; `Err(g)` means the task was cancelled while it waited (§4). Both hand back the guard, and the mutex is re-acquired without cancellation (as `lock_nc`), so the caller always holds the lock again and can finish its critical section. **Spurious wakeups are allowed**: the caller re-checks its condition in a loop, or uses `wait_while`.
- `cv.wait_while(g, pred) -> Result(MutexGuard(a, T), MutexGuard(a, T))` — waits while `pred(ref(T))` is true, with the same results as `wait`.
- `cv.wait_timeout(g, ms: u64) -> Result((MutexGuard(a, T), bool), MutexGuard(a, T))` — as `wait` with a time limit in milliseconds; the `bool` is true when the wait timed out. It needs only the thread binding (`single` suffices); `Err(g)` is cancellation.
- `cv.notify_one()` and `cv.notify_all()` take `self: ref(Condvar)` and wake one or every waiter; they need no guard.
- **Mutex binding.** A condvar binds to the first mutex it waits with; waiting with a different mutex traps. Under the `single` binding a wait that no other task can satisfy traps with the deadlock message (`spec/bindings.md` §2.4, §2.6).
- **Type properties.** `Condvar` satisfies `Drop` (it calls `sc_cond_destroy`), so it is not `Zeroable`; it is `Send` and `Sync` and is on the interior-mutability list (`spec/language.md` §7.2). A wait is a cancellation point (§4).

### 5.3 `Atomic(T)`
Declared in `std/atomic` (Tier 1, Q170), not in `std/sync`; the module is always available and using it links the thread binding (`single` suffices). Atomic cell for `bool` and the integer types: `i8`..`i64`, `u8`..`u64`, `usize`, `isize`, and the integer C-ABI types `c_*` of `spec/language.md` §13.2 (an atomic of a `c_*` type uses the storage of that type's width on the target). Any other `T` is error E505 (no satisfaction of the prelude requirement `AtomicValue(T)`, which only `libsafec` satisfies). It lowers to the thread binding's opaque atomic storage of the matching width, and every operation is a binding call (§1). The binding implements it with lock-free atomics where the platform has them (for example C11 `<stdatomic.h>` inside the binding) and may fall back to a lock otherwise; `Atomic.is_lock_free(T: type) -> bool` reports which:
- **Memory orderings:** `enum Ordering { Relaxed, Acquire, Release, AcqRel, SeqCst }`.
- **Operations** (all take `self: ref(_, Atomic(T))`):
  - `Atomic.new(val: T) -> Atomic(T)`
  - `a.load(ord: Ordering) -> T`
  - `a.store(val: T, ord: Ordering)`
  - `a.swap(val: T, ord: Ordering) -> T`
  - `a.cas(expected: T, desired: T, ok_ord: Ordering, fail_ord: Ordering) -> Result(T, T)`: `Ok(previous)` on success (`previous == expected`), `Err(actual)` on failure; there is no weak form in v1 (Q162)
  - integer `T` only: `a.fetch_add(delta: T, ord) -> T` / `a.fetch_sub(delta: T, ord) -> T` (wrapping, `spec/language.md` §4.1), and `fetch_and`, `fetch_or`, `fetch_xor`;
  - integer `T` only: `a.fetch_min(val: T, ord) -> T` and `a.fetch_max(val: T, ord) -> T` (Q182), library CAS loops over `cas`; they return the previous value and add no binding operation;
  - `bool` only: `fetch_and`, `fetch_or`, `fetch_xor` (logical), and `fetch_not`.
  - The free function `fence(ord: Ordering)` of `std/atomic` (Q182) is a thread fence (C11 `atomic_thread_fence`; `Relaxed` is a no-op), lowered to the binding operation `sc_atomic_fence`. Atomics of pointers and floats are deferred (`spec/lib/atomic.md` L-atomic-2).
  Calling an operation that is not listed for `T` (for example `fetch_add` on `Atomic(bool)`) is an error: the method does not exist for that `T` (`spec/language.md` §6.7).
- **Ordering rules (as C11):** `load` accepts `Relaxed`, `Acquire`, `SeqCst`; `store` accepts `Relaxed`, `Release`, `SeqCst`; `cas`'s `fail_ord` may not be `Release` or `AcqRel` and may not be stronger than `ok_ord`. A constant ordering that breaks these rules is error E318; a run-time ordering value that breaks them traps.
- `Atomic(T)` is always `Send` and `Sync`. It never blocks when `Atomic.is_lock_free(T)` is `true`; otherwise an operation may wait briefly on the binding's internal lock, but it never observes scope cancellation and never deadlocks. The binding's capability macro `SC_HAS_LOCK_FREE_ATOMIC64` (`target.HAS_LOCK_FREE_ATOMIC64`, §7.1) reports whether the 64-bit operations are lock-free; it is information only and gates nothing (Q170).

### 5.4 `Channel(T)`
Typed Go-style CSP channel (requires `T: Send`), usable for both pipelines and actor inboxes:
- `Channel.new(cap: usize) -> Channel(T)` (`cap == 0` for unbuffered rendezvous; `cap > 0` for bounded ring buffer).
- `send`, `recv` and `close` take `self: ref(Channel(T))` (Q162): the channel is interior-mutable (`spec/language.md` §7.2), so tasks share it through `ref`. `Channel(T)` is `Send` and `Sync` when `T: Send`.
- `ch.send(val: T) -> Result(void, SendErr(T))` — moves `val` into the channel; blocks while it is full. On failure the value is handed back: `enum SendErr(T: type) { Closed(T), Cancelled(T) }`.
- `ch.recv() -> Result(T, RecvErr)` — receives the next value; blocks while the channel is empty and open. `enum RecvErr { Closed, Cancelled }`: `Closed` once the channel is closed and drained, `Cancelled` when the task is cancelled while it waits (§4).
- `ch.close()` — marks the channel closed, so waiting receivers wake with `Err(Closed)` and waiting senders with `Err(Closed(v))`.

### 5.5 `select` (Q125)
`select` is a contextual special form (§2), not a function, because its arms are syntax:

```
select {
    r = jobs.recv() => { ... }          // r: Result(Job, RecvErr), Cancelled excluded
    out.send(item) => { ... }           // runs when item was sent
    s = out2.send(x) => { ... }         // s: Result(void, SendErr(T)), Cancelled excluded
    timeout(250ms) => { ... }
    cancelled => { ... }
    default => { ... }                  // optional: do not wait
}
```

- An arm is `[pattern =] op => block`, where `op` is a `recv()` or `send(v)` call on an expression of type `ref(_, Channel(T))` (written as a method call), `timeout(d)` with `d: u64`, the word `cancelled`, or `default`. At most one `timeout`, one `cancelled` and one `default` arm.
- Evaluation: the channel expressions and the values of `send` arms are evaluated once, left to right, before waiting. The select then waits until some `recv` arm has a value or sees its channel closed, some `send` arm can complete or sees its channel closed, the timeout expires, or the task is cancelled. If several are ready, the first ready arm in source order runs. With a `default` arm, the select does not wait: if nothing is ready, `default` runs.
- A `recv` arm's pattern binds the `recv` result without its `Cancelled` case; a `send` arm's pattern binds the `send` result in the same way. A `send` value whose arm does not run is dropped at the end of the select, in reverse arm order.
- Cancellation is observed only through the `cancelled` arm. A `select` that can wait (it has no `default` arm) must have a `cancelled` arm; omitting it is error E316. `select` is an expression when every arm block has a tail value of one type (§7.7).
- In lowering, `select` is a call into the thread binding's multi-wait operation (§1).

**Waiting for an OS handle and a channel (Q150).** `select` waits on channels, timeouts and cancellation only; there is no arm for "socket readable" (Annex B of `spec/language.md` records the design for readiness arms). The pattern for v1 is one **reader task** per source that feeds a channel. The reader returns `void` and reports errors as data on the channel (`Channel(Result(Bytes, IoErr))`, or an `enum Event { Data(...), Eof, Failed(IoErr) }`), so its death does not fail the scope:

```
scope {
    const events = Channel(Event).new(16);
    const reader = spawn pump(&sock, &events);      // loops on sock.read, sends Data / Eof / Failed
    loop {
        select {
            ev = events.recv() => { handle(ev) }
            cmd = cmds.recv() => { apply(cmd) }
            cancelled => { break; }
        }
    }
    reader.cancel();                                 // explicit: the scope joins every child at its end
}
```

- Use `spawn` and call `reader.cancel()` before leaving the scope: scope exit joins every child, and a reader blocked in a socket read ends only when it is cancelled. Since Q144 socket reads are cancellable through the OS binding's wake object, so `cancel()` returns the reader promptly (`spec/bindings.md` §3.4).
- Alternative shape: a `start` reader whose function returns `Err` when the connection fails cancels its siblings and ends the session, which is what a program wants when the reader's death should end everything.
- Only wakeable handles (sockets, pipes) are cancellation points. Reads of regular files and `getaddrinfo` are not (`spec/bindings.md` §3.4), so a reader on them is not cancelled until the call returns.
- Cost: one OS thread per source under `c11` and `posix` (tens to low hundreds of connections). A server with very many connections needs the readiness arms of Annex B, or an external event loop reached through FFI.

### 5.6 Constant initializers (Q125)
A top-level `const` of `Atomic(T)`, `Mutex(T)`, `RwLock(T)` or `Condvar` is how safe code shares mutable global state (`spec/language.md` §6.4, Q53). For that, the four constructors are *constant constructors*: `Atomic.new(c)`, `Mutex.new(c)` and `RwLock.new(c)` are compile-time constant expressions when their argument `c` is one, and `Condvar.new()` (Q182, no argument) always is, so they may initialize a top-level `const`:

```
const HITS: Atomic(u64) = Atomic.new(0);
const TABLE: Mutex([16]u32) = Mutex.new([..]);
```

- The compiler knows these four constructors by name (`Atomic.new` of `std/atomic`, `Mutex.new`, `RwLock.new` and `Condvar.new` of `std/sync`, Q170, Q182); no other function, user or library, is a constant constructor.
- The lowering emits a C99 static initializer for the object. The thread binding's interface header provides one constant-initializer C macro for each opaque storage type (for example `SC_ATOMIC_U64_INIT(v)`, `SC_MUTEX_INIT`, `SC_RWLOCK_INIT`, `SC_COND_INIT`), each expanding to a C99 constant initializer, so no code runs before `main`. A binding that cannot initialize a lock statically does so lazily on first use, inside the binding.
- `Channel.new` allocates and is never a constant constructor.
- **Global locks are never destroyed (Q143).** No drop runs for a top-level `const` or `var` (`spec/language.md` §6.4), so `sc_mutex_destroy`, `sc_rwlock_destroy` and `sc_cond_destroy` never run for a global lock. The payload `T` need not be `Zeroable` and may need a drop or contain `own(U)`; the constant initializer restricts the value, not the type, so `const CACHE: Mutex(Option(own(Table))) = Mutex.new(None);` is legal.

---

## 6. Trap recovery

- In static SafeC, a trap inside a task ends the whole process as any trap does (`spec/language.md` §14.4): the message is written and `abort()` is called; there is no way to catch it. Only `Result` errors returned by a task take part in the `start`/`spawn` failure rules of §2.
- When dynamic files run embedded in a C host (`spec/dyn.md` §4), `sc_vm_call` acts as a `catch_trap` boundary so a failing script task cancels its scope cleanly and returns an error to the C host without crashing the host process.
---

## 7. Thread binding interface (Q132)

The C99 interface between generated code and the libsafec thread binding of §1 is normative in `spec/bindings.md` §2 (Q176). This section is a stub that keeps the old subsection numbers, so citations of `concurrency.md` §7.x in Annex A and in the library files still resolve. Old §7.k is `spec/bindings.md` §2.k:

| Old section | Subject | Now |
|---|---|---|
| §7.1 | Header and ABI check, ABI policy (Q144), capability C macros | `spec/bindings.md` §2.1 (with §1.2, §1.4) |
| §7.2 | Opaque storage types, all-zero state, static initializers, destruction | `spec/bindings.md` §2.2 |
| §7.3 | Status codes and orderings | `spec/bindings.md` §2.3 |
| §7.4 | Operations; `_nc` lock twins, cancellation hooks (Q144), `sc_thread_init` and startup (Q148), GC cooperation | `spec/bindings.md` §2.4 |
| §7.5 | Interpreter backend | `spec/bindings.md` §2.5 |
| §7.6 | Reference bindings `c11`, `posix`, `single` | `spec/bindings.md` §2.6 |


