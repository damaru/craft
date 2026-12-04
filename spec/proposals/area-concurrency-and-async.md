# Proposal: Concurrency, Structured Scopes, and Trap Recovery

Status: **Open (needs a decision)**
Affects: `spec/language.md` §14.2, Annex A (T), Annex B; `spec/borrow-checker.md` §10.11; `spec/dyn.md`.

## Problem

SafeC is currently single-threaded (`borrow-checker.md` §10.11) and traps abort the process immediately. To support servers, desktop apps, and embedded hosts, three execution questions need answers:

1. **Threads & data-race safety:** how to run concurrent tasks without data races, and how `gc(T)` interacts with concurrency.
2. **Concurrency model:** unstructured OS threads, `async`/`await`, fibers, or lexical structured concurrency (`scope` / `start` / `spawn`, as in `../claw/docs/claw-spec.md` §15).
3. **Trap recovery:** whether traps always abort or can be caught at a scope/host boundary.

## Options

### A. Unstructured OS threads + `Send`/`Sync` + channels
- Add prelude marker requirements `Send(T)` and `Sync(T)` (compiler-satisfied like `Copy`, excluding `ptr(T)` and non-thread-safe `gc(T)`).
- Provide `std/thread` (`spawn`, `Mutex(T)`, `Channel(T)`) and `std/atomic` lowering to C11 `<stdatomic.h>` / POSIX threads.
- Pros: zero new keywords; lowers directly to C11/POSIX.
- Cons: detached threads cannot borrow stack locals (require `own(T)` / `Arc` moves); manual join/cancellation is error-prone.

### B. Stackless `async`/`await` (Rust-style)
- Add `async fn` and `.await`, lowering each `async fn` to a C99 state-machine `struct`.
- Pros: zero-overhead cooperative concurrency on embedded targets.
- Cons: heavy complexity in `borrow-checker.md` (self-referential borrows across `await`, `Pin`), function colouring, and complex C99 codegen.

### C. Unstructured fibers / green threads (Go-style)
- Runtime scheduler with stackful coroutines and channels.
- Pros: no function colouring; ergonomic I/O.
- Cons: requires assembly context switching and a mandatory runtime scheduler; detached goroutines can leak.

### D. Structured Concurrency (`scope`, `start`, `spawn`, inspired by Claw §15)
- Reserve `scope`, `start`, `spawn` (with contextual `timeout` after `scope`), and provide `join`, `cancel`, `select`, `sleep` as library functions:
  ```
  scope timeout(5s) {
      const a = start fetch(&cfg, "a");
      const b = spawn fetch(&cfg, "b");
      const (x, y) = (join(a), join(b));
  }
  ```
- **Ownership & lifetime rule:** every task belongs to its innermost enclosing `scope` and cannot outlive it. Leaving `scope` waits for all children to finish or cancel, and runs deterministic `own(T)` drops.
- **Natural fit with `borrow-checker.md`:** because `scope` joins before exiting, child tasks can safely borrow outer locals (`ref(s, T)` shared across tasks, `mut(s, T)` exclusive to at most one task) tied to the scope's lifetime `s` — no `'static` / `Arc` ceremony needed.
- **Error ownership (`start` vs `spawn`):** `start` links failure to the scope (cancelling siblings); `spawn` delivers failure only to `join(t)` (as `Result`).
- **Two backends, one syntax:** in static C99, `scope` can lower to scoped OS threads (enforcing `Send`/`Sync` + §10.4 exclusivity for data-race-free parallelism); in `--dynamic` / interpreter mode, it can run on a cooperative scheduler (matching Claw §15).
- Pros: no function colouring; no detached/leaked tasks; borrows of stack locals work naturally with `borrow-checker.md`; deterministic cleanup.
- Cons: adds 3 keywords (`scope`, `start`, `spawn`) and requires a small runtime for cancellation/timeouts/select.

## Recommendation

**Option D (Structured Concurrency)** backed by `Send`/`Sync` requirements for parallel C99 execution (and cooperative scheduling in `--dynamic`/VM mode). It aligns directly with SafeC's lexical ownership model (`borrow-checker.md` §10) and avoids `async`/`await` function colouring. For trap recovery, allow an opt-in `catch_trap` boundary for `--dynamic` host calls (`spec/dyn.md` §4).