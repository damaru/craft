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
  - **Thread binding.** The binding is a platform-specific part of libsafec, compiled separately and linked explicitly, like the GC binding (language.md §11.4). It is implemented with C11 `<threads.h>` and `<stdatomic.h>`, with POSIX threads, or with another platform API; that choice is internal to the binding. Its interface header is C99: it declares opaque storage types (for a task, a mutex, a reader-writer lock, a channel, and an atomic cell of each width) whose size and alignment the binding fixes for its platform, and it declares every operation as an ordinary C99 function; the names, storage types and initializers are fixed in §7 (Q132). A program that uses `scope` or any type of §5 is in the platform-binding portability tier of language.md §0.3 (Q61); a program that does not links nothing for concurrency.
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
  - `libsafec` I/O functions that are documented as cancellable.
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

All synchronization primitives are library types in `libsafec` (no new keywords). Each states its thread safety with `unsafe satisfy` lines (§3): `Mutex(T)` and `Channel(T)` are `Send` and `Sync` when `T: Send`; `RwLock(T)` is `Send` when `T: Send` and `Sync` when `T: Send` and `T: Sync`; `Atomic(T)` is always both. So multiple tasks in a `scope` can share them via `ref(s, ...)`. `Atomic(T)` and `Ordering` live in the Tier 1 module `std/atomic` (always available; a binding without native atomics implements them with a lock, Q170); `Mutex`, `RwLock` and `Channel` live in `std/sync`, which imports `std/atomic`.

### 5.1 `Mutex(T)`
Data-owning mutual exclusion lock (lowers to a C struct holding the thread binding's opaque mutex storage and an inline `T`; locking and unlocking are binding calls, §1):
- `Mutex.new(val: T) -> Mutex(T)` — moves `val` into the mutex.
- `m.lock() -> Result(MutexGuard(a, T), Cancelled)` (receiver `self: ref(a, Mutex(T))`) — blocks until acquired, or returns `Err(Cancelled)` if the task is cancelled while it waits (§4); the guard is tied to `a`.
- `m.try_lock() -> Option(MutexGuard(a, T))` — non-blocking acquisition.
- `m.lock_nc() -> MutexGuard(a, T)` (Q144) — the non-cancellable twin of `lock`: it returns the guard directly and never reports cancellation. It can block a cancelled task indefinitely, so it is for short critical sections and logging.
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
  - `bool` only: `fetch_and`, `fetch_or`, `fetch_xor` (logical), and `fetch_not`.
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

- Use `spawn` and call `reader.cancel()` before leaving the scope: scope exit joins every child, and a reader blocked in a socket read ends only when it is cancelled. Since Q144 socket reads are cancellable through the OS binding's wake object, so `cancel()` returns the reader promptly (`spec/lib/os.md` §9.2).
- Alternative shape: a `start` reader whose function returns `Err` when the connection fails cancels its siblings and ends the session, which is what a program wants when the reader's death should end everything.
- Only wakeable handles (sockets, pipes) are cancellation points. Reads of regular files and `getaddrinfo` are not (`spec/lib/os.md` §9.2), so a reader on them is not cancelled until the call returns.
- Cost: one OS thread per source under `c11` and `posix` (tens to low hundreds of connections). A server with very many connections needs the readiness arms of Annex B, or an external event loop reached through FFI.

### 5.6 Constant initializers (Q125)
A top-level `const` of `Atomic(T)`, `Mutex(T)` or `RwLock(T)` is how safe code shares mutable global state (`spec/language.md` §6.4, Q53). For that, the three constructors are *constant constructors*: `Atomic.new(c)`, `Mutex.new(c)` and `RwLock.new(c)` are compile-time constant expressions when their argument `c` is one, so they may initialize a top-level `const`:

```
const HITS: Atomic(u64) = Atomic.new(0);
const TABLE: Mutex([16]u32) = Mutex.new([..]);
```

- The compiler knows these three constructors by name (`Atomic.new` of `std/atomic`, `Mutex.new` and `RwLock.new` of `std/sync`, Q170); no other function, user or library, is a constant constructor.
- The lowering emits a C99 static initializer for the object. The thread binding's interface header provides one constant-initializer macro for each opaque storage type (for example `SC_ATOMIC_U64_INIT(v)`, `SC_MUTEX_INIT`, `SC_RWLOCK_INIT`), each expanding to a C99 constant initializer, so no code runs before `main`. A binding that cannot initialize a lock statically does so lazily on first use, inside the binding.
- `Channel.new` allocates and is never a constant constructor.
- **Global locks are never destroyed (Q143).** No drop runs for a top-level `const` or `var` (`spec/language.md` §6.4), so `sc_mutex_destroy` and `sc_rwlock_destroy` never run for a global lock. The payload `T` need not be `Zeroable` and may need a drop or contain `own(U)`; the constant initializer restricts the value, not the type, so `const CACHE: Mutex(Option(own(Table))) = Mutex.new(None);` is legal.

---

## 6. Trap recovery

- In static SafeC, a trap inside a task ends the whole process as any trap does (`spec/language.md` §14.4): the message is written and `abort()` is called; there is no way to catch it. Only `Result` errors returned by a task take part in the `start`/`spawn` failure rules of §2.
- When dynamic files run embedded in a C host (`spec/dyn.md` §4), `sc_vm_call` acts as a `catch_trap` boundary so a failing script task cancels its scope cleanly and returns an error to the C host without crashing the host process.
---

## 7. Thread binding interface (Q132)

This section fixes the C99 interface between generated code and the libsafec thread binding of §1. Generated code calls only the names below; how a binding implements them is internal to it.

### 7.1 Header and ABI check
- The interface header is `safec_thread.h`. It is C99, includes only `<stddef.h>` and `<stdint.h>`, and every name it declares starts with `sc_` or `SC_`.
- It defines `SC_THREAD_ABI` (an integer, `1` for this version) and declares the object `extern const int sc_thread_abi_1;`. Every unit that uses concurrency references that object, so linking against a binding built for another ABI version fails at link time (a build failure of `spec/language.md` §15.2, E406). The OS binding's object references `sc_thread_abi_1` as well (`spec/lib/os.md` §9.2), so an OS binding built against another thread ABI is E406 too (Q144).
- **ABI policy (Q144).** ABI 1 is frozen at the first libsafec release. Additions made before then keep `sc_thread_abi_1`; after the freeze any change or addition defines `sc_thread_abi_2` and a new `SC_THREAD_ABI` value, and a binding may define several markers (`sc_thread_abi_1`, `sc_thread_abi_2`) to serve units built for either.
- A program selects one binding at link time with `safec build --thread-binding=NAME` (`spec/modules-and-tooling.md` §5); the default comes from the target preset, and the `single` fallback is last in the order of §7.6. Using any OS-binding module links a thread binding too (Q144).
- **Capability macros.** The header defines `SC_THREAD_PARALLEL` (1 when tasks run on more than one thread; `target.HAS_THREADS` is derived from it) and `SC_HAS_CLOCK` (1 when the binding can sleep and measure a deadline; `target.HAS_CLOCK`). Without `SC_HAS_CLOCK`, `sleep`, `scope timeout(...)` and a timed `select` arm are E200 at the use site, naming the capability (§2, Q142). It also defines `SC_HAS_LOCK_FREE_ATOMIC64` (1 when the `sc_atomic64_*` operations are lock-free; `target.HAS_LOCK_FREE_ATOMIC64`), which is information only and gates nothing (Q170). The table of all capability macros is in `spec/modules-and-tooling.md` §5.

### 7.2 Opaque storage types
Each concurrency object has an opaque storage type, embedded inline in the generated C struct of its SafeC type (for example `Mutex(T)` lowers to `struct { sc_mutex_t lock; T value; }`):

| Type | Storage of | Size macro |
|---|---|---|
| `sc_scope_t` | one `scope` (children, cancellation flag, deadline) | `SC_SCOPE_SIZE` |
| `sc_task_t` | one child task handle (`Task(s, T)`) | `SC_TASK_SIZE` |
| `sc_mutex_t` | `Mutex(T)` lock | `SC_MUTEX_SIZE` |
| `sc_rwlock_t` | `RwLock(T)` lock | `SC_RWLOCK_SIZE` |
| `sc_atomic8_t`, `sc_atomic16_t`, `sc_atomic32_t`, `sc_atomic64_t` | `Atomic(T)` cell of that width | `SC_ATOMIC8_SIZE` ... `SC_ATOMIC64_SIZE` |
| `sc_chan_t` | a channel; always heap-allocated by the binding and held by pointer | none (incomplete type) |

- Each sized type is declared as `typedef union { unsigned char bytes[SC_X_SIZE]; sc_max_align_t align; } sc_x_t;`, where `sc_max_align_t` is a union of `long double`, `void *`, `void (*)(void)`, `uint64_t` and `double`. This gives every storage type the strictest alignment of the platform in C99, without `_Alignas`. The binding fixes the sizes for its platform; generated code never reads the bytes.
- **All-zero is the initial state.** A storage object whose bytes are all zero is a valid, unlocked, unused object: an unlocked mutex, a free reader-writer lock, an atomic holding `0`, an empty scope. A binding whose platform lock needs explicit initialization performs it lazily on first use, inside the binding. All-zero C storage is valid, so the constant initializers below are all-zero and `Mutex.new`, `RwLock.new` and `Atomic.new` need no run-time code. Among SafeC types, `Atomic(T)` is `Zeroable`; `Mutex(T)` and `RwLock(T)` are not, because they need a drop (`spec/language.md` §9.8, Q143), and are built only with their constructors (no bare `var m: Mutex(T);`, no `box_zeroed(Mutex(T))`, and a struct holding one is not `Zeroable`).
- **Static initializers.** The header defines `SC_MUTEX_INIT`, `SC_RWLOCK_INIT`, `SC_SCOPE_INIT` and `SC_ATOMICn_INIT(v)` for n in 8, 16, 32, 64, each a C99 constant initializer. The first three are equivalent to all-zero; `SC_ATOMICn_INIT(v)` holds the integer constant `v`. They are the initializers of §5.6.
- **Destruction.** `sc_mutex_destroy`, `sc_rwlock_destroy` and `sc_chan_free` release platform resources; they accept a never-used, all-zero object. Atomics and scopes need no destruction. The `Drop` of `Mutex(T)` and `RwLock(T)` drops the inline `T` and then calls the destroy function.

### 7.3 Status codes and orderings
- Every operation that can fail or be cancelled returns `int`: `SC_OK` (0), `SC_CANCELLED`, `SC_CLOSED`, `SC_BUSY` (a `try_` operation that would wait), `SC_TIMEOUT`, `SC_NOMEM`. The generated code turns them into the `Result` values of §2, §4 and §5.
- Memory orderings are `int` constants `SC_RELAXED`, `SC_ACQUIRE`, `SC_RELEASE`, `SC_ACQ_REL`, `SC_SEQ_CST`, numbered like the variants of `Ordering` (§5.3). The binding may rely on the ordering rules of §5.3 already being checked.

### 7.4 Operations
Task entry functions have type `typedef void (*sc_task_fn)(void *env);`. The generated code packs a child's captures and its result slot into an environment object in the parent's frame, which outlives the child because a scope joins all children before it exits (§3).

| Group | Functions |
|---|---|
| Scope | `void sc_scope_enter(sc_scope_t *s, uint64_t deadline_ms)` (0 for no timeout); `void sc_scope_cancel(sc_scope_t *s)`; `void sc_scope_exit(sc_scope_t *s)` (joins every child; never cancellable, never fails) |
| Task | `int sc_task_start(sc_scope_t *s, sc_task_t *t, sc_task_fn fn, void *env)`; `int sc_task_join(sc_task_t *t)` (waits for the child; `SC_CANCELLED` if the caller is cancelled while it waits, the child is then joined at scope exit); `void sc_task_cancel(sc_task_t *t)` |
| Current task | `int sc_checkpoint(void)` (`SC_OK` or `SC_CANCELLED`); `int sc_sleep_ms(uint64_t ms)` |
| Initialisation (Q148) | `void sc_thread_init(void)`: called once by `sc_program_init` (`spec/language.md` §2.4); sets up the main task's flag and slot (below) and registers the main thread with the GC binding when one is linked |
| Mutex | `int sc_mutex_lock(sc_mutex_t *m)`; `int sc_mutex_lock_nc(sc_mutex_t *m)`; `int sc_mutex_trylock(sc_mutex_t *m)`; `void sc_mutex_unlock(sc_mutex_t *m)`; `void sc_mutex_destroy(sc_mutex_t *m)` |
| Reader-writer lock | `sc_rwlock_read`, `sc_rwlock_write`, `sc_rwlock_read_nc`, `sc_rwlock_write_nc`, `sc_rwlock_try_read`, `sc_rwlock_try_write` (each `int f(sc_rwlock_t *)`); `sc_rwlock_read_unlock`, `sc_rwlock_write_unlock`, `sc_rwlock_destroy` (each `void f(sc_rwlock_t *)`) |
| Atomic, for n in 8, 16, 32, 64 | `uintN_t sc_atomicN_load(const sc_atomicN_t *a, int ord)`; `void sc_atomicN_store(sc_atomicN_t *a, uintN_t v, int ord)`; `uintN_t sc_atomicN_swap(...)`; `int sc_atomicN_cas(sc_atomicN_t *a, uintN_t *expected, uintN_t desired, int ok, int fail)` (1 on success; on failure stores the current value in `*expected` and returns 0); `sc_atomicN_fetch_add`, `_fetch_sub`, `_fetch_and`, `_fetch_or`, `_fetch_xor` (each returns the previous value); `int sc_atomicN_is_lock_free(void)` |
| Channel | `int sc_chan_new(sc_chan_t **out, size_t elem_size, size_t elem_align, size_t cap)`; `int sc_chan_send(sc_chan_t *c, const void *elem)`; `int sc_chan_recv(sc_chan_t *c, void *out)`; `int sc_chan_try_recv(sc_chan_t *c, void *out)`; `void sc_chan_close(sc_chan_t *c)`; `void sc_chan_free(sc_chan_t *c)` |
| Cancellation hooks (for other bindings, Q144) | `int sc_task_cancelled(void)`; `int64_t sc_task_budget_ms(void)`; `int sc_task_on_cancel(void (*hook)(void *), void *arg)`; `void sc_task_off_cancel(void)`; `void **sc_task_slot(void)`; `void sc_task_slot_dtor(void (*dtor)(void *))` (semantics in the list below) |
| Select | `int sc_select(sc_select_arm *arms, size_t n, uint64_t timeout_ms, int has_timeout, int has_default)`, where `sc_select_arm` is `struct { int kind; sc_chan_t *chan; void *buf; int status; }` with `kind` `SC_ARM_RECV` or `SC_ARM_SEND`; it returns the index of the arm that completed (with that arm's `status` set), or `SC_SELECT_TIMEOUT`, `SC_SELECT_CANCELLED` or `SC_SELECT_DEFAULT` (all negative) |

- **Signed and narrow types.** Atomics operate on unsigned bit patterns; the generated code converts signed values with the two's-complement rule of `spec/language.md` §4.1. `Atomic(bool)` uses `sc_atomic8_t` holding 0 or 1, and `fetch_not` is `fetch_xor` with 1. An atomic of a `c_*` type uses the width of that type on the target.
- **Channels move by bytes.** `send` copies `elem_size` bytes from the sender's value, which the generated code then treats as moved; `recv` copies them into the receiver's slot. Before `sc_chan_free`, the `Drop` of `Channel(T)` drains the remaining elements with `sc_chan_try_recv` and drops each one.
- **Resource failure.** `sc_task_start` returns `SC_NOMEM` when no thread can be created, and `sc_chan_new` when no memory is available. The generated code traps on `sc_task_start` failure (`spec/language.md` §14.4); `Channel.new` aborts on `SC_NOMEM` like `box` (§11.2 of `spec/language.md`).
- **Traps in tasks.** A trap in any thread runs the trap routine of `spec/language.md` §14.4 and ends the process (§6). The binding does not catch it.
- **GC cooperation.** When the program also links the GC binding (`spec/language.md` §11.4), the thread binding registers each thread it creates with the GC binding before running the task and unregisters it after, through the GC binding's thread-registration operations. A pairing of thread and GC bindings that cannot do this is rejected at link time.
- **Non-cancellable acquisitions (Q144).** `sc_mutex_lock_nc`, `sc_rwlock_read_nc` and `sc_rwlock_write_nc` never return `SC_CANCELLED`; under `single` they trap on a deadlock like the cancellable forms (§7.6). Every blocking lock acquisition has a `_nc` twin; the channel operations and `sc_task_join` do not (`sc_scope_exit` is already non-cancellable, and cleanup uses `try_send`).
- **Cancellation hooks (Q144).** They let a binding other than the thread binding (the OS binding, `spec/lib/os.md` §9.2) make a blocking operation cancellable without a shared clock or thread-local storage:
  - `int sc_task_cancelled(void)`: 1 if the calling task's flag is set or its effective deadline has passed; non-consuming; 0 outside any scope.
  - `int64_t sc_task_budget_ms(void)`: milliseconds until the effective deadline (the earliest of its scope and the enclosing scopes); -1 for none, 0 when passed. It is relative, so the OS binding needs no shared clock.
  - `int sc_task_on_cancel(void (*hook)(void *), void *arg)`: registers a one-shot hook, called exactly once from the thread that sets the flag. It returns `SC_CANCELLED` without registering if the flag is already set, which closes the race. One hook per task (a second registration replaces the first). The hook must not block or call into the thread binding.
  - `void sc_task_off_cancel(void)`: on return the hook is neither running nor will run (it waits if the hook is running on another thread).
  - `void **sc_task_slot(void)`: a per-task pointer slot for the OS binding, initialised to `NULL`, valid for the task's life (and the main task's); `void sc_task_slot_dtor(void (*dtor)(void *))` is registered once per program and called on a non-NULL slot when the task ends. No C99 thread-local storage is needed.
  - **The scope body counts as a task**: it has its own flag, hook and slot. `sc_scope_cancel`, a timeout and a sibling failure fire the hooks of every task in the scope and in nested scopes.
- **Startup (Q148).** `sc_thread_init` is part of ABI 1. It is called by the generated `sc_program_init` after the GC binding's `sc_gc_init` and before the OS binding's `sc_os_init` (`spec/language.md` §2.4, `spec/modules-and-tooling.md` §5). A binding must also initialise itself lazily on first use, for a library embedded in a C host that never calls `sc_program_init`.

### 7.5 Interpreter backend
Dynamic files run in the interpreter use the cooperative scheduler of §1, not this interface; the operations keep the semantics of §2 to §5.

### 7.6 Reference bindings
libsafec ships three bindings that implement this interface:
1. **`c11`**: C11 `<threads.h>` and `<stdatomic.h>`. Atomics are lock-free where the platform's are.
2. **`posix`**: POSIX threads. Atomics use the platform's atomic instructions where the binding has them, otherwise a lock (`is_lock_free` then returns 0).
3. **`single`**: no threads, for targets without them. `sc_task_start` runs the child to completion before it returns, atomics are plain loads and stores (lock-free), and locks only record their state. A blocking operation that could only be satisfied by another task (receiving on an empty open channel, locking a held mutex) traps with a deadlock message instead of waiting forever. Programs whose tasks must run at the same time to make progress therefore trap under this binding, and the build report names the binding. `Send` and `Sync` are still checked, so a program correct under `single` stays race-free under the other bindings. With a clock (`SC_HAS_CLOCK`), `sleep` blocks the only thread and returns `Err(Cancelled)` early if the scope deadline passes; without one, `sleep`, `scope timeout(...)` and timed `select` arms are E200 (§2, Q142). Cancellation hooks (§7.4) never fire from another thread, but `sc_task_budget_ms` still covers timeouts; the `_nc` acquisitions trap on a deadlock like the cancellable ones. `single` is the fallback when no other binding is available, and satisfies the thread-binding requirement of every OS-binding module (Q144).
