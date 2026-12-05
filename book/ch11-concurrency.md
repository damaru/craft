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
        total = a.join() + b.join();
    }
    return total;
}
```

- **`scope` and `timeout`:** leaving `scope` (normally, on early exit, on timeout, or on child error) cancels unfinished children, waits for every child to exit, and runs deterministic owner drops. Duration literals (`250ms`, `5s`, `2m`, `1h`) are `u64` milliseconds.
- **`start` vs `spawn`:** both are equally bounded by the enclosing `scope`. They differ only in error ownership: a failure in `start` cancels siblings and fails the scope; a failure in `spawn` is delivered only to `t.join()`.
- **Scoped borrows:** because `scope` joins before `}`, tasks `a` and `b` safely borrow slices of stack local `data` (`ref(s, ...)`) without `Arc` or static lifetimes. Multiple tasks may share `ref(s, T)` (requiring `T: Sync`); at most one task may hold `mut(s, T)` (requiring `T: Send`).
- **C99 lowering:** generated C stays C99 by calling into `libsafec`'s platform thread binding (no `<threads.h>` or `<pthread.h>` in emitted C).

## 11.2 `Send`, `Sync`, and Globals

`Send(T)` (safe to move across threads) and `Sync(T)` (safe to share via `ref(_, T)`) are structural prelude requirements; being `Copy` implies neither (`ptr(T)`, `gc(T)`, `Dyn`, and `Rc(T)` are neither `Send` nor `Sync`). Synchronization types whose thread safety relies on `unsafe` declare `unsafe satisfy Send(T) { }` / `unsafe satisfy Sync(T) { }`. Top-level `const` bindings must be `Sync`; top-level `var` globals require `unsafe` (Chapter 12).

## 11.3 Channels, `select`, `Mutex`, `RwLock`, and `Atomic`

`std/sync` provides data-owning locks and Go-style channels, and `std/atomic` the atomic cells (`book/examples/ch-11/actor_channel.sc`):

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
            Some(Msg.Add(n)) = ch.recv() => { acc += n; }
            Some(Msg.Stop) = ch.recv() => { break; }
            None = ch.recv() => { break; }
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

- `Mutex(T)` and `RwLock(T)` own their protected `T` and return non-`Send` `Drop` guards (`MutexGuard`, `ReadGuard`, `WriteGuard`) that release automatically on scope exit.
- `Atomic(T)` (in `std/atomic`, always available, Tier 1) supports `Relaxed`, `Acquire`, `Release`, `AcqRel`, and `SeqCst` orderings (`load`, `store`, `swap`, `fetch_add`, `fetch_sub`, `cas`).
- `select { ... }` waits across `.recv()`, `.send(v)`, `timeout(dur)`, `cancelled`, and `default` arms.