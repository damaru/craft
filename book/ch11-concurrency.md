# Chapter 11. Structured Concurrency

SafeC provides lexical structured concurrency without `async`/`await` function colouring and without detached threads (`spec/concurrency.md`).

## 11.1 `scope`, `start`, and `spawn`

Every concurrent task is owned by its innermost enclosing `scope { ... }` block and cannot outlive it (`book/examples/ch-11/scoped_sum.sc`):

```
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

- **`scope` and `timeout`:** leaving `scope` (normally, on early exit, on timeout, or on child error) cancels unfinished children, waits for every child to exit, and runs deterministic owner drops. Duration literals (`250ms`, `5s`, `2m`, `1h`) are `u64` milliseconds.
- **Task handles:** `Task`, `Cancelled`, `sleep` and `checkpoint` are prelude names, so they need no import and are not part of `std/sync`. `t.join()` consumes the handle and returns `Result(R, Cancelled)`, which is why the example writes `a.join() or 0`; `t.cancel()` sets the task's cancellation flag and leaves the handle joinable. `sleep(ms)` and `checkpoint()` act on the calling task and return `Result(void, Cancelled)`. A timed scope, `sleep` and a timed `select` arm need a thread binding with a clock (E200 at the use otherwise).
- **`start` vs `spawn`:** both are equally bounded by the enclosing `scope`. They differ only in error ownership: a failure in `start` cancels siblings and fails the scope; a failure in `spawn` is delivered only to `t.join()`.
- **Scoped borrows:** because `scope` joins before `}`, tasks `a` and `b` safely borrow slices of stack local `data` (`ref(s, ...)`) without `Arc` or static lifetimes. Multiple tasks may share `ref(s, T)` (requiring `T: Sync`); at most one task may hold `mut(s, T)` (requiring `T: Send`).
- **C99 lowering:** generated C stays C99 by calling into `libsafec`'s platform thread binding (no `<threads.h>` or `<pthread.h>` in emitted C).

## 11.2 `Send`, `Sync`, and Globals

`Send(T)` (safe to move across threads) and `Sync(T)` (safe to share via `ref(_, T)`) are structural prelude requirements; being `Copy` implies neither (`ptr(T)`, `gc(T)`, `Dyn`, and `Rc(T)` are neither `Send` nor `Sync`). Synchronization types whose thread safety relies on `unsafe` declare `unsafe satisfy Send(T) { }` / `unsafe satisfy Sync(T) { }`. Top-level `const` bindings must be `Sync`; top-level `var` globals require `unsafe` (Chapter 12).
Safe code shares mutable global state only through a top-level `const` of a `Sync` interior-mutability type such as `const HITS: Atomic(u64) = Atomic.new(0);` or `const TABLE: Mutex([16]u32) = Mutex.new([..]);` (`Atomic.new`, `Mutex.new`, `RwLock.new` and `Condvar.new` are constant constructors). `Arc(T)` from `std/rc` shares ownership across tasks when borrowing from the `scope` is not enough; like `Rc(T)` it has no `Deref`, so every read is `r.get()`.

## 11.3 Channels, `select`, `Mutex`, `RwLock`, and `Atomic`

`std/sync` provides data-owning locks, the condition variable and Go-style channels; `std/atomic` provides the atomic cells and is imported separately (`std/sync` imports it but does not re-export it) (`book/examples/ch-11/actor_channel.sc`):

```
use sync = include(std/sync.sc);
use atomic = include(std/atomic.sc);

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

- `Channel(T).new(cap)` needs `T: Send`; `send`, `recv` and `close` take the channel by `ref`, so tasks share it through `ref(s, ...)`. `ch.recv()` returns `Result(T, RecvErr)` (`Closed` once the channel is closed and drained, `Cancelled` when the task is cancelled), and `ch.send(v)` returns `Result(void, SendErr(T))`, handing the value back in the error. `try_recv()` never blocks.
- `Mutex(T)` and `RwLock(T)` own their protected `T`. `m.lock()` returns `Result(MutexGuard(a, T), Cancelled)` (a cancelled task gets `Err(Cancelled)`; `lock_nc()` ignores cancellation for cleanup code), and `read()`/`write()` of an `RwLock` likewise return `ReadGuard`/`WriteGuard`. The guards are non-`Send` `Drop` types that release automatically on scope exit and satisfy `Deref`/`DerefMut`: `&g` is `ref(_, T)`, `^g` is `mut(_, T)` (the guard must be a `var`), and the guards have no methods of their own. An `RwLock` prefers writers and its reads are not reentrant. `Condvar` (`wait`, `wait_while`, `wait_timeout`, `notify_one`, `notify_all`) pairs with a `MutexGuard`.
- `Atomic(T)` (in `std/atomic`, always available, Tier 1) supports `Relaxed`, `Acquire`, `Release`, `AcqRel`, and `SeqCst` orderings: `load`, `store`, `swap`, `cas` (returning `Result(T, T)`, `Ok(previous)` on success), `fetch_add`, `fetch_sub`, `fetch_and`, `fetch_or`, `fetch_xor`, `fetch_min` and `fetch_max` on integers, and the free function `fence(ord)`.
- `select { ... }` waits across `r = ch.recv()`, `ch.send(v)`, `timeout(ms)`, `cancelled`, and `default` arms; the `recv` arm binds the whole `Result(T, RecvErr)`. A `select` that can wait must have a `cancelled` arm (E316).