# Chapter 11. Structured Concurrency

Craft provides lexical **structured concurrency** with zero `async`/`await` function colouring, zero detached threads, and compile-time data-race freedom (`spec/concurrency.md`).

## 11.1 `scope`, `start`, and `spawn`

Every concurrent task is owned by its innermost enclosing `scope { ... }` block and is **guaranteed to exit before the scope closes** (`book/examples/ch-11/scoped_sum.craft`):

```craft
fn sum_range(xs: []i32) -> i32 {
    var acc: i32 = 0;
    for x in xs {
        acc += x;
    }
    return acc;
}

fn main() -> i32 {
    const data: [6]i32 = [1, 2, 3, 4, 5, 6];
    var total: i32 = 0;
    scope timeout(5s) {
        const a = start sum_range(data[0..3]);
        const b = start sum_range(data[3..6]);
        total = (a.join() or 0) + (b.join() or 0);
    }
    return total;
}
```

### Why Structured Concurrency Eliminates Common Thread Bugs

- **Lexical lifetime & scoped borrows:** because `scope` waits for `a` and `b` before `}`, both tasks safely borrow slices of the stack-local array `data` (`ref(s, ...)`) without `Arc`, heap allocation, or `'static` bounds. Multiple tasks may share `ref(s, T)` (requiring `T: Sync`), while at most one task may hold `mut(s, T)` (requiring `T: Send`).
- **Deterministic teardown and `timeout`:** leaving `scope` — whether normally, via early `return`/`?`, on `timeout(5s)`, or on a child failure — cancels all unfinished children, waits for every child to exit, and runs their `own(T)` / `Drop` destructors. Duration literals (`250ms`, `5s`, `2m`, `1h`) are `u64` milliseconds.
- **Prelude task primitives:** `Task(s, R)`, `Cancelled`, `sleep(ms)`, and `checkpoint()` live in the prelude (no import required).
  - `t.join()` consumes the handle and returns `Result(R, Cancelled)` (hence `a.join() or 0`).
  - `t.cancel()` sets the child's cancellation flag while leaving `t` joinable.
  - `sleep(ms)` and `checkpoint()` check the calling task's cancellation flag and return `Result(void, Cancelled)`.
  - Timed `scope timeout(...)`, `sleep`, and timed `select` arms require a thread binding with a clock.
  - Dropping a `Task` handle without joining triggers the `unwaited_child` lint (default `warn`), and ignoring a scope's result triggers `unused_scope_result` (default `warn`).

### `start` vs `spawn`

Both `start` and `spawn` launch a task bounded by the enclosing `scope`. They differ only in **error propagation**:

| Form | On child `Err(e)` | Use when |
|---|---|---|
| `start f(...)` | Cancels all siblings and fails the enclosing `scope` (all `start` children in one scope must share the same `Result` error type, **E317**) | All tasks are part of one atomic operation |
| `spawn f(...)` | Does **not** cancel siblings; error is delivered only to `t.join()` | Independent tasks whose failures are handled individually |

- **Portable C99 lowering:** emitted C99 never includes `<pthread.h>` or `<threads.h>` directly; it calls into `libcraft`'s selected thread binding (`--thread-binding=c11|posix|single|PATH`), falling back to `single` when no OS threads are available.

## 11.2 `Send`, `Sync`, and Shared Globals

Data-race freedom is enforced through two structural prelude protocols:

- **`Send(T)`:** safe to transfer ownership of `T` to another task (and to capture `mut(s, T)` across a task boundary).
- **`Sync(T)`:** safe to share `ref(s, T)` concurrently across multiple tasks.

Moving a non-`Send` value into a task, returning a non-`Send` task result, or sharing a non-`Sync` value across tasks is error **E304**.

Notice that **`Copy` implies neither `Send` nor `Sync`**: `ptr(T)`, `gc(T)`, `Dyn`, `Rc(T)`, `Cell(T)`, and `RefCell(T)` are all neither `Send` nor `Sync`. Synchronization primitives whose thread safety is established with `unsafe` code declare `unsafe implement Send(T) { }` / `unsafe implement Sync(T) { }` in their own unit (**E507**).

### Global State

- **Top-level `const`:** must implement `Sync`. Safe code shares mutable global state exclusively through a `const` holding a `Sync` interior-mutability type whose constructor is `const`:
  ```craft
  const HITS: atomic.Atomic(u64) = atomic.Atomic.new(0);
  const TABLE: sync.Mutex([16]u32) = sync.Mutex.new([..]);
  ```
  (`Atomic.new`, `Mutex.new`, `RwLock.new`, and `Condvar.new` are all constant constructors.)
- **Top-level `var`:** reading, writing, or borrowing a `var` global always requires `unsafe` (**E401**, Chapter 12).
- **Dynamic shared ownership:** when borrows tied to a `scope` are not flexible enough, share ownership across tasks with `Arc(T)` from `std/rc` (reads are explicit via `a.get()`).

## 11.3 Channels, `select`, Locks, and Atomics

`std/sync` provides data-owning locks, condition variables, and bounded channels; `std/atomic` (Tier 1, always available) provides atomic cells and fences and is imported separately (`book/examples/ch-11/actor_channel.craft`):

```craft
use sync = include(std/sync.craft);
use atomic = include(std/atomic.craft);

enum Msg {
    Add(i32),
    Stop,
}

fn worker(ch: ref(sync.Channel(Msg)), out: ref(atomic.Atomic(i32))) -> void {
    var acc: i32 = 0;
    while true {
        select {
            r = ch.recv() => {
                match r {
                    Ok(Msg.Add(n)) => { acc += n; }
                    Ok(Msg.Stop) => { break; }
                    Err(_) => { break; }
                }
            }
            cancelled => { break; }
        }
    }
    out.store(acc, atomic.Ordering.Release);
}

fn main() -> i32 {
    const ch = sync.Channel(Msg).new(8);
    const out = atomic.Atomic(i32).new(0);
    scope {
        const w = start worker(&ch, &out);
        ch.send(Msg.Add(12));
        ch.send(Msg.Add(30));
        ch.send(Msg.Stop);
        w.join();
    }
    return out.load(atomic.Ordering.Acquire);
}
```

### Synchronization Primitives

- **`Channel(T)` (`std/sync`):** `Channel(T).new(cap)` requires `T: Send`. `send`, `recv`, `try_recv`, and `close` take `ref(_, Channel(T))`, so tasks share a channel via `&ch`. `ch.recv()` returns `Result(T, RecvErr)` (`Closed` or `Cancelled`); `ch.send(v)` returns `Result(void, SendErr(T))`, returning `v` inside the error if the channel is closed or the task is cancelled so no owner is lost.
- **`select { ... }`:** multiplexes across `r = ch.recv()`, `ch.send(v)`, `timeout(ms)`, `cancelled`, and `_` fallback arms. The `recv` arm binds the entire `Result(T, RecvErr)`. Any `select` that can block (no `_` fallback arm) **must** include a `cancelled` arm (**E316**) so structured cancellation is never ignored.
- **`Mutex(T)` and `RwLock(T)` (`std/sync`):** own the data they protect — you cannot access `T` without locking.
  - `m.lock()` returns `Result(MutexGuard(a, T), Cancelled)` (`lock_nc()` ignores cancellation for cleanup code; `try_lock()` never blocks).
  - `rw.read()` / `rw.write()` return `ReadGuard` / `WriteGuard` (`RwLock` prefers writers and reads are non-reentrant).
  - Guards are non-`Send` `Drop` types that unlock automatically on scope exit and implement `Deref` / `DerefMut` (`&g` borrows `T`, `^g` mutably borrows `T` when `g` is `var`, and guards have no `self` methods, **E321**).
  - `Condvar` (`wait`, `wait_while`, `wait_timeout`, `notify_one`, `notify_all`) pairs with a `MutexGuard`.
- **`Atomic(T)` (`std/atomic`):** supports `Relaxed`, `Acquire`, `Release`, `AcqRel`, and `SeqCst` orderings (invalid orderings for an operation, such as `Release` on `load`, are **E318**). Operations: `load`, `store`, `swap`, `cas` (returning `Result(T, T)`, `Ok(prev)` on success), integer `fetch_add`/`fetch_sub`/`fetch_and`/`fetch_or`/`fetch_xor`/`fetch_min`/`fetch_max`, `is_lock_free()`, and the free function `atomic.fence(ord)`.

## 11.4 Exercises

1. In `scoped_sum.craft`, split `data` into three concurrent tasks (`0..2`, `2..4`, `4..6`) and sum all three results.
2. In `actor_channel.craft`, add a `Mul(i32)` variant to `Msg` and send `Msg.Mul(2)` before `Msg.Stop`.
3. Why does Craft require a `cancelled` arm in a blocking `select` (**E316**)? What would happen on `scope timeout(1s)` without it?
4. Try moving an `Rc(i32)` into a `start` task. Which error code is emitted, and which type should replace `Rc(i32)`?

---
[← Chapter 10.1. A Programmer's Guide to Verified Software](ch10.1-laws-and-proofs.md) | [Index](index.md) | [Next: Chapter 12. Unsafe Code, C Interop, and Dynamic Files →](ch12-unsafe-ffi-and-dynamic.md)
