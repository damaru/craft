# Proposal: Concurrency, Async, and Trap Recovery

Status: **Open (needs a decision)**
Affects: `spec/language.md` §14.2, Annex A (T), Annex B; `spec/borrow-checker.md` §10.11; `spec/dyn.md`.

## Problem

SafeC is currently single-threaded (`borrow-checker.md` §10.11) and traps abort the process immediately. To support servers, desktop apps, and embedded hosts, three execution questions need answers:

1. **Threads & data-race safety:** how to pass values across OS threads without data races, and how `gc(T)` interacts with threads.
2. **Async / concurrency model:** whether to add `async`/`await`, fibers, or stick to OS threads + channels.
3. **Trap recovery:** whether traps always abort or can be caught at a task/host boundary.

## Options

### A. OS threads + `Send`/`Sync` requirements + channels (no `async` syntax)
- Add prelude marker requirements `Send(T)` and `Sync(T)` (compiler-satisfied like `Copy`, excluding `gc(T)` unless the collector is thread-safe, and excluding `ptr(T)`).
- Provide `std/thread` (`spawn`, `Mutex(T)`, `Channel(T)`) and `std/atomic` lowering to C11 `<stdatomic.h>` / POSIX threads.
- Keep traps fatal per-process (or caught only at a `thread.spawn` boundary via `setjmp`/`longjmp` with `own(T)` cleanup).
- Pros: zero new keywords; reuses `requirement` and `borrow-checker.md`; lowers cleanly to C99/C11; avoids function colouring.
- Cons: high-concurrency I/O needs an explicit event loop or thread pool.

### B. Stackless `async`/`await` (Rust-style)
- Add `async fn` and `.await`, lowering each `async fn` to a C99 state-machine `struct`.
- Pros: zero-overhead cooperative concurrency, works on embedded without OS threads.
- Cons: huge complexity in `borrow-checker.md` (self-referential borrows across `await`, `Pin`), function colouring, and complex C99 codegen.

### C. Structured fibers / green threads (Go-style)
- Provide a runtime scheduler with stackful coroutines and channels.
- Pros: no function colouring; ergonomic I/O.
- Cons: requires assembly context switching and a runtime scheduler, breaking SafeC's minimal C99 lowering.

## Recommendation

**Option A** (OS threads + `Send`/`Sync` requirements + C11 atomics + channels). Defer `async`/`await` until struct lifetimes and trait objects exist. For trap recovery, add an opt-in `catch_trap` boundary only for `--dynamic` host calls (`spec/dyn.md` §4) so a bad script does not crash the host.