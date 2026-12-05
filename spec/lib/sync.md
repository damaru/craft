# std/sync: `Mutex`, `RwLock`, `Condvar`, `Channel`

- **Date:** 2026-12-05
- **Status:** Specified-anchor. `spec/concurrency.md` §5 governs; additions marked **(new)**.
- **Tier:** 2 (`Channel(T)` allocates; Q171). Nothing here is binding-backed in the E214 sense: the thread binding always exists (`single` is the fallback, `spec/bindings.md` §2.6), so a use is never E214; importing links the thread binding when used (Q158).
- **Anchor:** `spec/concurrency.md` §1 (model, bindings), §3 (`Send`/`Sync`, `unsafe satisfy`, globals), §4 (cancellation), §5.1 to §5.6 (the primitives, `select`, constant initializers), §7 (thread binding interface, Q132); `spec/language.md` §6.4 (globals), §9.8 (`Drop`), §14.4, Annex A Q125, Q132; `spec/stdlib.md` §1 (prelude task operations).
- **Depends on:** `std/error` (`Error`), `std/atomic` (`Atomic`, `Ordering`; Q170: atomics moved out of this module, which imports but does not re-export them). Uses the prelude `Send`, `Sync`, `Drop`, `Task`, `Cancelled`, `sleep`, `checkpoint` (not redeclared here; `t.join()` and `t.cancel()` are methods of the prelude `Task`, L-sync-1, Q142). `std/rc`'s `Arc(T)` uses `Atomic(usize)` from `std/atomic`, not this module (L-sync-2).
- **Replaces:** `<threads.h>` (`mtx_t`, `thrd_t`-adjacent synchronisation); POSIX `pthread_mutex_t`/`pthread_rwlock_t` usage. (`<stdatomic.h>` is replaced by `std/atomic`.)

## 1. Purpose and scope

The shared-state and message-passing primitives of structured concurrency: data-owning locks, the condition variable `Condvar` (Q182) and typed channels, plus `select` (a special form, not a function). `Atomic(T)` and `Ordering` are in `std/atomic` (Tier 1, `atomic.md`). Tasks, `scope`, `start`, `spawn`, `t.join()`, `t.cancel()`, `sleep`, `checkpoint` and the `Cancelled` result are language and prelude (`concurrency.md` §2, §4); this module does not redeclare them.

Not provided: barriers, once-initialisation, semaphores, lock timeouts, poisoning (there is no unwinding, so a lock is never left "poisoned": a trap ends the process, `concurrency.md` §6), thread-local storage, detached threads (none exist in safe code). Candidates are listed as L-sync-6.

## 2. Import

```
use sync = include(std/sync.sc);
include(std/sync.sc);              // Mutex, RwLock, Condvar, Channel, SendErr, RecvErr, TryRecvErr, guards
```

A program that uses `scope` or any type below is in the platform-binding tier; a program that does not links nothing for concurrency (`concurrency.md` §1).

## 3. Types

```
pub struct Mutex(T: type)   { /* private: sc_mutex_t lock; T value */ }
pub struct RwLock(T: type)  { /* private: sc_rwlock_t lock; T value */ }
pub struct Condvar          { /* private: sc_cond_t cond */ }                     // (new, Q182)
pub struct Channel(T: type) { /* private: sc_chan_t *chan; capacity */ }
pub struct MutexGuard(a: lifetime, T: type) { /* private: m: ref(a, Mutex(T)) */ }
pub struct ReadGuard(a: lifetime, T: type)  { /* private: l: ref(a, RwLock(T)) */ }
pub struct WriteGuard(a: lifetime, T: type) { /* private: l: ref(a, RwLock(T)) */ }
pub enum SendErr(T: type) { Closed(T), Cancelled(T) }
pub enum RecvErr { Closed, Cancelled }
pub enum TryRecvErr { Empty, Closed }          // (new)
```

| Property | `Mutex(T)` | `RwLock(T)` | `Condvar` (Q182) | `Channel(T)` | Guards |
|---|---|---|---|---|---|
| `Copy` | no | no | no | no | no |
| `Zeroable` | no (needs a drop: it drops `T` and destroys the lock, `concurrency.md` §7.2) | no | no (needs a drop) | no | no |
| `Drop` | yes: drops the inline `T`, then `sc_mutex_destroy` | yes, `sc_rwlock_destroy` | yes, `sc_cond_destroy` | yes: drains remaining elements, drops each, `sc_chan_free` | yes: releases the lock |
| `Send` | `unsafe satisfy` when `T: Send` | when `T: Send` | always | when `T: Send` | **never** (a lock is released by the task that took it) |
| `Sync` | when `T: Send` | when `T: Send` and `T: Sync` | always | when `T: Send` | `MutexGuard`: when `T: Sync`; read/write guards: when `T: Sync` (`concurrency.md` §3 table) |
| GC-carrying | when `T` is; then neither `Send` nor `Sync` (`language.md` §11.4) | same | no | same | same |
| Variance | invariant in `T` (interior mutability, `borrow-checker.md` §10.6) | invariant | not generic | invariant | covariant in `a`, invariant in `T` |
| C layout | `struct { sc_mutex_t lock; T value; }` | `struct { sc_rwlock_t lock; T value; }` | `struct { sc_cond_t cond; }` | `struct { sc_chan_t *c; ... }` | pointer to the lock |

The `Send`/`Sync` facts of `Mutex`, `RwLock`, `Condvar`, `Channel` are stated with `unsafe satisfy(T: type) Send(Mutex(T)) where Send(T) { }` and the like, in this unit (`concurrency.md` §3). A top-level `const` of one of these types needs `Sync` (`language.md` §6.4), which they provide. `Atomic(T)` and `Ordering` are declared in `std/atomic` (`atomic.md`, Q170).

`Cancelled` is the prelude unit-like struct of `t.join()`/`sleep` (Q142); `SendErr(T)`'s variant also named `Cancelled` is always written qualified (`SendErr.Cancelled(v)`).

## 4. Requirements and satisfactions

- `std/sync` declares no requirement. It satisfies `Error` for `RecvErr` and `TryRecvErr`, and `satisfy(T: type) Error(SendErr(T))` (message: `channel closed` or `cancelled`), so these work with `?` conversions through user `ErrFrom` satisfactions (`spec/errors.md` §2.2).
- Guards (Q155): `satisfy(a: lifetime, T: type) Deref(MutexGuard(a, T), T)` and `DerefMut(MutexGuard(a, T), T)`, `Deref(ReadGuard(a, T), T)`, `Deref(WriteGuard(a, T), T)` and `DerefMut(WriteGuard(a, T), T)`, each binding a qualified associated function (`const deref = MutexGuard(a, T).deref;`, as `cell.md` does for `Ref`); the guards satisfy `Drop` and declare no `self` methods (E321). `ReadGuard` has no `DerefMut`.
- `Channel.new` requires `Send(T)`; `RwLock(T): Sync` additionally requires `Sync(T)` (§3).
- `Mutex.new`, `RwLock.new` and `Condvar.new` are **constant constructors** known to the compiler by name, like `Atomic.new` of `std/atomic` (§6.6, Q170, Q182).
- `Condvar` is on the closed interior-mutability list (`language.md` §7.2, Q182) and satisfies `Drop`; `unsafe satisfy Send(Condvar)` and `unsafe satisfy Sync(Condvar)` are written in this unit.

## 5. Semantics shared by all operations

- **Cancellation points** (`concurrency.md` §4, Q125). `Mutex.lock`, `RwLock.read`, `RwLock.write`, `Condvar.wait`, `Condvar.wait_while`, `Condvar.wait_timeout`, `Channel.send`, `Channel.recv` and the `cancelled` arm of `select` are cancellation points. Once the task's cancellation flag is set, **each of these returns its cancelled result immediately, without blocking and even when the lock is free or the channel ready**; a task that never calls one runs to completion. `lock_nc`, `try_lock`, `try_read`, `try_write`, `try_recv`, `close`, every `Atomic` operation (`std/atomic`), guard drops and constructors are **not** cancellation points and never return a cancelled result. Cleanup code that must still take a lock after cancellation uses `lock_nc` (or, when it may skip the work, `try_lock`).
- **Blocking and fairness.** A blocked operation waits until it can complete, the flag is set, or (for `select`) its timeout expires. **Timeouts (Q173):** the `timeout(d)` arm of `select` takes `u64` milliseconds; `0` means poll and never means "forever", no value (`u64::MAX` included) is advertised as infinite, and waiting without a limit is a `select` with no `timeout` arm or the plain `recv`/`send`/`lock` (separate operations); a `Duration` is converted with `as_ms_ceil()`, which rounds up and saturates (`std/time` §Timeout convention). Wake-up order and fairness are unspecified, except that an `RwLock` has writer preference (§6.2, Q182). Locks are not recursive: taking a lock the calling task already holds deadlocks, except that the `single` binding traps with a deadlock message (`concurrency.md` §7.6).
- **Allocation.** Only `Channel.new` allocates (its ring buffer, in the binding). Locks are inline. `Channel.new` aborts on `SC_NOMEM` like `box`.
- **Memory ordering.** Lock acquire/release synchronise (the guard drop happens-before the next acquisition). Channel `send` happens-before the matching `recv`.
- **No poisoning, no unwinding.** A trap aborts the process (`concurrency.md` §6); there is no lock state to recover.
- Receivers are shared borrows (`self: ref(a, Mutex(T))`): the primitives are shared between tasks by `ref(s, ...)` captures of a `scope` (`concurrency.md` §3).

## 6. Functions and methods

### 6.1 `Mutex(T)`

```
pub fn Mutex(T: type).new(val: T) -> Mutex(T);                                             // constant constructor
pub fn Mutex(T: type).lock(a: lifetime, self: ref(a, Mutex(T))) -> Result(MutexGuard(a, T), Cancelled);
pub fn Mutex(T: type).try_lock(a: lifetime, self: ref(a, Mutex(T))) -> Option(MutexGuard(a, T));
pub fn Mutex(T: type).lock_nc(a: lifetime, self: ref(a, Mutex(T))) -> MutexGuard(a, T);   // (new) non-cancellable lock, binding op sc_mutex_lock_nc
pub fn Mutex(T: type).into_inner(self: Mutex(T)) -> T;                                     // (new)
pub fn Mutex(T: type).inner_mut(a: lifetime, self: mut(a, Mutex(T))) -> mut(a, T);        // (new)
pub fn MutexGuard.unlock(a: lifetime, T: type, g: MutexGuard(a, T));                       // (new, Q155) consuming associated function, same as drop(g)
```

- `new` moves `val` into the mutex; O(1), no allocation.
- `lock` blocks until the lock is acquired, or returns `Err(Cancelled)` at once if the task is cancelled (before or while waiting). A cancellation point. The guard is tied to `a`: the mutex cannot move or drop while a guard lives.
- `try_lock` returns `None` when the lock is held (including by the calling task); never blocks.
- **`lock_nc` (new, requested by `std/log` L-log-2; resolved in consistency pass).** Blocks until the lock is acquired and **ignores the cancellation flag**: it returns the guard directly (no `Result`), it is **not** a cancellation point, and it never returns `Cancelled` even in a cancelled task. It exists for code that must run during cancellation cleanup (logging, flushing a sink, releasing a resource under a lock), where `lock` would return `Err(Cancelled)` at once and `try_lock` can fail spuriously under contention. Obligation on callers: a lock taken with `lock_nc` must have holders that release in bounded time, so no code may block on a cancellable wait (`recv`, `send`, `lock`, `read`, `write`, a socket or pipe read) while holding such a guard; the library cannot check this, and a violation is a deadlock of the cleanup path, not unsafety. Same guard type, same `Drop`, same non-recursive rule as `lock`. The name is `lock_nc`; the binding operation is `int sc_mutex_lock_nc(sc_mutex_t *)` (always `SC_OK`; it waits without observing the task's wake object), in `safec_thread.h` and `concurrency.md` §7.4 next to `sc_mutex_lock`, part of `sc_thread_abi_1` (L-sync-9, Q144). It never returns `SC_CANCELLED`; under `single` it traps on a deadlock like `lock`. `RwLock` has the twins `read_nc` and `write_nc` (§6.2).
- **Guard (Q155).** `MutexGuard(a, T)` satisfies `Deref` and `DerefMut` (`language.md` §7.2): `&g` gives `ref(_, T)` and `^g` gives `mut(_, T)` (the latter needs `var g = m.lock()?;`), and field access, indexing and method calls on `g` resolve on `T` after the guard's own type. The guard declares no `self` methods (E321); `MutexGuard.unlock(g)` is a consuming associated function. Dropping the guard (scope end in reverse declaration order, or `drop(g)`) releases the lock; `T` is unreachable except through a live guard, so unsynchronised access is a compile-time error (`concurrency.md` §5.1). `MutexGuard` is not `Send`.
- `into_inner` consumes the mutex and returns the value (exclusive ownership needs no lock); `inner_mut` gives `mut(a, T)` through an exclusive borrow of the mutex without locking. Neither blocks.

### 6.2 `RwLock(T)`

```
pub fn RwLock(T: type).new(val: T) -> RwLock(T);                                           // constant constructor
pub fn RwLock(T: type).read(a: lifetime, self: ref(a, RwLock(T))) -> Result(ReadGuard(a, T), Cancelled);
pub fn RwLock(T: type).write(a: lifetime, self: ref(a, RwLock(T))) -> Result(WriteGuard(a, T), Cancelled);
pub fn RwLock(T: type).read_nc(a: lifetime, self: ref(a, RwLock(T))) -> ReadGuard(a, T);              // (new, Q144) non-cancellable
pub fn RwLock(T: type).write_nc(a: lifetime, self: ref(a, RwLock(T))) -> WriteGuard(a, T);           // (new, Q144) non-cancellable
pub fn RwLock(T: type).try_read(a: lifetime, self: ref(a, RwLock(T))) -> Option(ReadGuard(a, T));      // (new)
pub fn RwLock(T: type).try_write(a: lifetime, self: ref(a, RwLock(T))) -> Option(WriteGuard(a, T));    // (new)
pub fn RwLock(T: type).into_inner(self: RwLock(T)) -> T;                                   // (new)
```

`read` gives shared access (`ReadGuard` satisfies `Deref`, so `&g` is `ref(_, T)`), any number at once; `write` gives exclusive access (`WriteGuard` satisfies `Deref` and `DerefMut`, so `^g` is `mut(_, T)`), no other guard (Q155; guards declare no `self` methods, E321). Both are cancellation points; `read_nc` and `write_nc` are their non-cancellable twins (the same properties and caller obligation as `Mutex.lock_nc`, §6.1; bindings `sc_rwlock_read_nc`, `sc_rwlock_write_nc`). Guards satisfy `Drop`, unlock at scope end or `drop(g)`, and are not `Send`.

**Policy (Q182).** Writers have preference: while a writer waits, new `read` calls block until it has run, so a writer is never starved. Reads are **not reentrant**: a task that holds a `ReadGuard` and calls `read` or `write` again can deadlock behind a waiting writer, and under the `single` binding the nested read traps with the deadlock message. The binding obligations are in `bindings.md` §2.4: `posix` requests `PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP` (or builds the lock from a mutex and condition variable) and `c11` builds the lock from `mtx` and `cnd`. `try_read` returns `None` while a writer holds or waits for the lock.

### 6.2a `Condvar` (Q182)

```
pub fn Condvar.new() -> Condvar;                                                           // constant constructor
pub fn Condvar.wait(a: lifetime, T: type, self: ref(Condvar), g: MutexGuard(a, T)) -> Result(MutexGuard(a, T), MutexGuard(a, T));
pub fn Condvar.wait_while(a: lifetime, T: type, self: ref(Condvar), g: MutexGuard(a, T), pred: (ref(T)) -> bool) -> Result(MutexGuard(a, T), MutexGuard(a, T));
pub fn Condvar.wait_timeout(a: lifetime, T: type, self: ref(Condvar), g: MutexGuard(a, T), ms: u64) -> Result((MutexGuard(a, T), bool), MutexGuard(a, T));
pub fn Condvar.notify_one(self: ref(Condvar));
pub fn Condvar.notify_all(self: ref(Condvar));
```

A condition variable is used with a `Mutex(T)` whose guard the waiter holds. `cv.wait(g)` consumes the guard, releases the mutex, blocks until `notify_one` or `notify_all` wakes it, and returns the guard with the mutex re-acquired. `Ok(g)` means woken and `Err(g)` means the task was cancelled while it waited (`concurrency.md` §4); both hand back the guard, and the re-acquisition is not cancellable (it behaves as `lock_nc` and so has the `lock_nc` caller obligation of §6.1 on the other holders), so the caller holds the lock again in every case and can finish its critical section. **Spurious wakeups are allowed**: test the condition in a loop, or use `wait_while(g, pred)`, which waits while `pred(&*g)` is true and returns with the guard once it is false (or on cancellation). `wait_timeout(g, ms)` is `wait` with a limit of `ms` milliseconds (`0` polls, the convention of §5): `Ok((g, timed_out))` where `timed_out` is true when the limit passed without a wakeup, and `Err(g)` on cancellation. `notify_one` and `notify_all` take `self: ref(Condvar)`, need no guard, are not cancellation points and wake nobody when there are no waiters (a notification is not remembered).

```
const ready = Mutex.new(false);
const cv = Condvar.new();
// waiter
var g = ready.lock()?;
while !*g {
    g = match cv.wait(g) { Ok(g2) => g2, Err(g2) => { return Err(Cancelled); } };
}
// notifier
{ var g = ready.lock()?; *g = true; }
cv.notify_all();
```

- **Properties.** `Condvar` has `Drop` (`sc_cond_destroy`), so it is not `Zeroable` and is built with `Condvar.new()`, a constant constructor (§6.6). It is `Send` and `Sync`, on the interior-mutability list, and not `Copy`.
- **Binding to a mutex.** A condvar binds to the first mutex it waits with. Waiting with a different mutex traps.
- **Under `single`.** A wait that no other task can satisfy traps with the deadlock message; `wait_timeout` can be satisfied by its timeout (it blocks for `ms` when the binding has a clock, and traps otherwise, `bindings.md` §2.6).

### 6.3 `Atomic(T)` and `Ordering` (moved)

`Atomic(T)`, `Ordering` and `is_lock_free()` moved to the Tier 1 module `std/atomic` (`atomic.md` §6, Q170). The operations, the ordering rules (E318) and the semantics are unchanged; they are not cancellation points and never deadlock.

### 6.4 `Channel(T)`

```
pub fn Channel(T: type).new(cap: usize) -> Channel(T) where Send(T);
pub fn Channel(T: type).send(self: ref(Channel(T)), val: T) -> Result(void, SendErr(T));
pub fn Channel(T: type).recv(self: ref(Channel(T))) -> Result(T, RecvErr);
pub fn Channel(T: type).close(self: ref(Channel(T)));
pub fn Channel(T: type).try_recv(self: ref(Channel(T))) -> Result(T, TryRecvErr);          // (new)
pub fn Channel(T: type).capacity(self: ref(Channel(T))) -> usize;                          // (new)
```

- `new(0)` is an unbuffered rendezvous: `send` completes when a receiver takes the value. `new(cap > 0)` is a bounded FIFO ring of `cap` elements. Allocates (binding heap object); aborts on out-of-memory.
- `send` moves `val` into the channel and blocks while the channel is full (or, for `cap == 0`, until a receiver arrives). `Err(SendErr.Closed(v))` when the channel is closed (before or while waiting), `Err(SendErr.Cancelled(v))` when the task is cancelled; **the value is handed back in both cases**, so no owner is lost. A cancellation point.
- `recv` returns the next value, blocking while the channel is empty and open. `Err(Closed)` once the channel is closed and drained, `Err(Cancelled)` when the task is cancelled. Values sent before `close` are still delivered. A cancellation point.
- `close` marks the channel closed: waiting receivers wake with `Err(Closed)` once the buffer is drained, waiting senders with `Err(Closed(v))`. Idempotent; not a cancellation point.
- `try_recv` never blocks: `Err(Empty)` when open and empty, `Err(Closed)` when closed and drained. A sender equivalent is `select { out.send(v) => ...; default => ... }`.
- Channels move elements by bytes (`sc_chan_send` copies `sizeof(T)` bytes, the source is treated as moved, `concurrency.md` §7.4). Ordering: FIFO per channel; with several senders the interleaving is unspecified.
- The `Drop` of `Channel(T)` drains and drops the remaining elements, then frees it. A channel is shared by `ref(s, Channel(T))`; it cannot outlive its `scope` borrow.
- Complexity: O(1) per operation plus the binding's blocking.

### 6.5 `select` (special form, anchor)

`select { ... }` is the contextual form of `concurrency.md` §5.5 (grammar `grammar.md` §2.8 `select_expr`); it is documented there and in E316, not declared here. Cancellation is observed through its `cancelled` arm; a `select` that can wait needs one (E316). It lowers to `sc_select`. `recv`/`send` arms are method calls on a `ref(_, Channel(T))` of this module.

### 6.6 Constant initializers (anchor, restated)

`Atomic.new(c)` (declared in `std/atomic`, Q170), `Mutex.new(c)`, `RwLock.new(c)` and `Condvar.new()` (Q182) are compile-time constant expressions when `c` is one, so they can initialise a top-level `const`, the safe way to share mutable global state (`language.md` §6.4, Q53, Q125):

```
const TABLE: Mutex([16]u32) = Mutex.new([..]);
```

No other function is a constant constructor; `Channel.new` is not (it allocates). The lowering is a C99 static initializer through the binding's `SC_ATOMIC<N>_INIT(v)`, `SC_MUTEX_INIT`, `SC_RWLOCK_INIT`, `SC_COND_INIT` macros, so no code runs before `main`. A `const` of `Mutex`/`RwLock`/`Condvar` type lives in static storage as a non-const C static (it is interior-mutable, `language.md` §6.4, §7.2), and its `Drop` never runs: static globals are never dropped and global locks are never destroyed (Q143). The payload `T` need not be `Zeroable` and may contain `own(U)`, as in `const CACHE: Mutex(Option(own(Table))) = Mutex.new(None);`.

**Note for C programmers (Q143).** All-zero storage is a valid unlocked mutex in C (`PTHREAD_MUTEX_INITIALIZER` is often all zeros), but a SafeC `Mutex(T)` is not `Zeroable`: there is no bare `var m: Mutex(T);`, no `box_zeroed(Mutex(T))`, and a struct holding a `Mutex` is not `Zeroable`. Build the lock with `Mutex.new(v)`, which lowers to the static initializer and runs no code.

## 7. Errors

- `SendErr(T)`, `RecvErr`, `TryRecvErr` (§3), plus the prelude `Cancelled`. `SendErr`'s payload carries the unsent value; its `Error` message does not mention it.
- Diagnostics: E304 (a value moved into, or a borrow captured by, a task whose type is not `Send`/`Sync`, e.g. an `Rc`, a `MutexGuard`, a `gc` value); E505 (`Channel.new` of a non-`Send` `T`); E316 (a waiting `select` without `cancelled`); E401 (use of a top-level `var` instead of a `const` primitive); E001/E003 (using the data of a `Mutex` without a guard, writing through a `ReadGuard`). The `Atomic` diagnostics (E505 for an unsupported `T`, E318) belong to `std/atomic`.
- Traps: failure of the binding's task creation (`concurrency.md` §7.4); deadlock under the `single` binding; allocation failure of `Channel.new`.

## 8. Safety

- The `unsafe` surface is the module's internals: calls into the thread binding with pointers to the inline lock storage, the byte copy of channel elements, and the `unsafe satisfy Send/Sync` lines. Public API is safe.
- Invariants: a lock is only unlocked by the task that locked it (guards are not `Send`); `T` inside `Mutex`/`RwLock` is reachable only through a guard of the matching mode, or through an exclusive owner (`into_inner`, `inner_mut`); a channel element is moved exactly once (to a receiver, back to the sender in `Err`, or dropped by the channel's `Drop`); the all-zero storage of the opaque types is a valid initial state (`concurrency.md` §7.2).
- `unsafe satisfy`: `Send(Mutex(T))` and `Sync(Mutex(T))` where `T: Send`; `Send(RwLock(T))` where `T: Send`; `Sync(RwLock(T))` where `T: Send` and `T: Sync`; `Send`, `Sync` of `Condvar` (always); `Send`, `Sync` of `Channel(T)` where `T: Send` (those of `Atomic(T)` are written in `std/atomic`). These assert that the binding serialises access correctly.

## 9. C lowering and platform

- Each type embeds the binding's opaque storage of `concurrency.md` §7.2 (`sc_mutex_t`, `sc_rwlock_t`, `sc_cond_t`; `sc_chan_t` is heap-allocated and held by pointer). Generated code never includes `<threads.h>`, `<stdatomic.h>` or `<pthread.h>`; every operation is a call of `safec_thread.h` (`sc_mutex_lock`, `sc_rwlock_read`, `sc_chan_send`, `sc_select`, ...), whose ABI is checked at link time (`sc_thread_abi_1`, E406).
- Status codes map to results: `SC_OK` to `Ok`, `SC_CANCELLED` to `Err(Cancelled)`/`SendErr.Cancelled`/`RecvErr.Cancelled`, `SC_CLOSED` to `Closed`, `SC_BUSY` to `None`/`Empty` (`concurrency.md` §7.3).
- Bindings: `c11`, `posix`, `single` (`--thread-binding=`, `concurrency.md` §7.6). Under `single`, locks record state and a wait no other task can satisfy traps (atomics: `atomic.md` §9).
- An implementation option may emit C11 atomics inline instead of binding calls; that output is C11, outside design rule 5, and the build report says so (`concurrency.md` §1).
- Interpreter (dynamic files): the cooperative scheduler keeps the semantics of §5, §6 (`concurrency.md` §7.5).
- Freestanding targets without threads: only the `single` binding is meaningful.

## 10. Examples

```
include(std/atomic.sc);                            // Atomic, Ordering
include(std/sync.sc);                              // unqualified: Channel, Mutex, RecvErr

const HITS: Atomic(u64) = Atomic.new(0);

fn worker(jobs: ref(Channel(i32)), total: ref(Mutex(i64))) -> Result(void, Cancelled) {
    while true {
        match jobs.recv() {
            Ok(n) => {
                var g = total.lock()?;                 // cancelled lock gives Err(Cancelled), propagated by ?
                *g += n as i64;                        // ^g deref-borrow: g must be a var
                HITS.fetch_add(1, Ordering.Relaxed);
            }
            Err(RecvErr.Closed) => { return Ok(); }
            Err(RecvErr.Cancelled) => { return Err(Cancelled); }
        }
    }
    return Ok();
}

fn run() -> i64 {
    const jobs = Channel(i32).new(8);
    const total = Mutex.new(0 as i64);
    scope {
        const w1 = spawn worker(&jobs, &total);
        const w2 = spawn worker(&jobs, &total);
        for i in 0..100 {
            match jobs.send(i as i32) {
                Ok() => {}
                Err(e) => { break; }                   // closed or cancelled: the value came back in e
            }
        }
        jobs.close();
        w1.join();
        w2.join();
    }
    const g = total.lock() or else (e) { return -1; };     // Err(Cancelled) only if the caller was cancelled
    return *g;
}
```

## 11. Open questions

1. **L-sync-1: home of `join`/`cancel`/`sleep`/`checkpoint` and `Cancelled`.** **Resolved (Q142):** `t.join()` and `t.cancel()` are methods of the prelude type `Task(s, R)`; `sleep` and `checkpoint` are bare prelude names; `Task` and `Cancelled` are prelude types; none is declared in `std/sync` (`concurrency.md` §2).
2. **L-sync-2: tier of `Arc`.** **Resolved (Q170):** `Atomic` and `Ordering` moved to the Tier 1 module `std/atomic` (always available: a lock fallback in the binding, plain loads and stores under `single`), and `Arc` to the Tier 2 module `std/rc` with an `Atomic(usize)` count; `std/sync` imports `std/atomic` and stays Tier 3.
3. **L-sync-3: `cas` result and weak form.** Moved to `atomic.md` (L-atomic-1, resolved Q162).
4. **L-sync-4: `Mutex(T)` and `Zeroable`.** **Resolved (Q143):** `Mutex(T)`/`RwLock(T)` are not `Zeroable` (they need a drop) and are built with `Mutex.new`/`RwLock.new`; `concurrency.md` §7.2 says so.
5. **L-sync-5: guard method for `RwLock` reentrancy and writer starvation.** Unspecified (§6.2). Options: specify writer preference and non-reentrant reads (recommended, matches common bindings); leave to the binding. **Resolved (Q182):** writers have preference and reads are not reentrant (§6.2); `posix` must request `PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP` or build the lock from a mutex and condition variable, `c11` builds it from `mtx` and `cnd`.
6. **L-sync-6: missing primitives.** Condition variable (wait/notify), once/lazy cell, barrier, semaphore, lock timeouts (`lock_for(ms)`); `fetch_min`/`fetch_max`, atomic fences and `Atomic` of pointers and floats are in `atomic.md` (L-atomic-2). `Channel` plus `select` cover many uses; `Condvar` is the main gap for code ported from C. Recommended: add `Condvar(T)` tied to `MutexGuard` in a later revision (needs a binding operation, a new `safec_thread.h` version). **Resolved (Q182):** `Condvar` (not generic) is in v1 (§6.2a), with the `sc_cond_*` operations added to ABI 1 before the freeze (`bindings.md` §2.4); once/lazy cells, barriers, semaphores and lock timeouts stay out of v1.
7. **L-sync-7: `Channel` receiver mode.** **Resolved (Q162):** `send`/`recv`/`close` take `self: ref(Channel(T))`; `Channel(T)` is `Send` and `Sync` when `T: Send` (`concurrency.md` §5.4).
8. **L-sync-8: `std/time` `Duration`.** `sleep(d: u64)` and `select` `timeout(d)` take `u64` milliseconds (duration literals, `language.md` §5). Resolved in consistency pass: the library-wide convention is `u64` milliseconds in a parameter named `timeout_ms` (`lib/README.md`); `std/time` owns the explicit conversions (`Duration.from_ms`, `as_ms_ceil`); no dependency is created here. If lock timeouts are added (L-sync-6) they are `lock_for(self, timeout_ms: u64)`. **Resolved (Q173):** `u64` milliseconds named `timeout_ms` is kept; `0` polls, nothing means "forever", the untimed operation is separate, and `as_ms_ceil()` is the saturating bridge.
9. **L-sync-9: `lock_nc` and the binding ABI.** **Resolved (Q144):** `sc_mutex_lock_nc`, `sc_rwlock_read_nc` and `sc_rwlock_write_nc` are part of `sc_thread_abi_1` (`concurrency.md` §5.1, §5.2, §7.4); ABI 1 freezes at the first libsafec release.
