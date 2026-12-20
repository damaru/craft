# Proposal: Mitigate Silent Runtime Deadlocks Under `--thread-binding=single`

Status: **Adopted and implemented (2026-12-20)** — `target.HAS_THREADS` and `single_thread_deadlock` lint implemented.
Target phase: **M8/M9 (`link-bindings` / `concurrency` — Tier 5, order #18)** — add `target.HAS_THREADS`, `single_thread_deadlock` lint, and explicit-`single` check when implementing M8's `single` thread binding.
Amends: `spec/bindings.md` §2.6; `spec/concurrency.md` §1, §5; `spec/modules-and-tooling.md` §3, §5.

---

## 1. Problem

Under `--thread-binding=single` (`spec/bindings.md` §2.6):
- `sc_task_start` runs the child task synchronously to completion on the current thread before returning.
- Any blocking synchronization operation that requires another task to make progress (receiving on an empty open `Channel`, sending on a full `Channel`, locking a held `Mutex`, `Condvar.wait`) traps at runtime with a deadlock message (Q182).

This creates a **silent runtime cliff**: a completely valid, race-free SafeC program using `scope` + `Channel` (e.g., a standard producer/consumer pipeline) passes every static check (`Send`, `Sync`, borrow checking, `--require=proved`) and compiles cleanly under `--thread-binding=single`, only to **abort at runtime** the first time the producer or consumer blocks.

```safec
scope {
    const ch = sync.Channel.new(i32, 4);
    start producer(&ch);  // Runs to completion BEFORE consumer even starts!
                          // Traps on 5th send() because channel is full!
    start consumer(&ch);
}
```

Even worse, `single` is the **automatic fallback** when no OS thread binding is available (`bindings.md` §2.6), so users cross-compiling to a single-threaded target can hit this cliff without ever explicitly passing `--thread-binding=single`.

---

## 2. Design Options

### Option A: Static Opt-In Capability (`HAS_PREEMPTIVE_THREADS`) + Lint/Error for Blocking Primitives Under `single` — **Recommended**
Distinguish **fork-join task parallelism** (which degrades gracefully to synchronous execution under `single`) from **concurrent inter-task communication** (which requires concurrent execution to avoid deadlock):

1. Add a target/binding capability flag `target.HAS_THREADS` (`true` for `c11` and `posix`, `false` for `single`).
2. Add a named lint **`single_thread_deadlock`** (default **`warn`** when `--thread-binding=single`, **`allow`** otherwise):
   - Emitted when a `scope` contains both `start`/`spawn` *and* captures or creates a blocking inter-task primitive (`Channel`, `Condvar`, `Mutex`, `RwLock`) across child tasks while targeting `--thread-binding=single`.
   - Emits a clear note: *"Under `--thread-binding=single`, `start`/`spawn` runs children synchronously to completion; inter-task `Channel`/`Condvar` waits will trap with deadlock. Guard with `when (target.HAS_THREADS)` or select `--thread-binding=posix|c11`."*
3. Require `--thread-binding=single` to be **explicitly selected** when a program uses `Channel` or `Condvar` (do not silently fall back from missing `posix`/`c11` to `single` when `Channel`/`Condvar` is linked; emit a clear build error telling the user to pass `--thread-binding=single` explicitly if they intend single-threaded execution).

### Option B: Ban `Channel` / `Condvar` Under `single` (E214)
Make `Channel` and `Condvar` require a multi-threaded binding (`E214` under `single`).
- **Pros:** Impossible to hit the producer/consumer deadlock at runtime.
- **Cons:** Prevents valid non-blocking uses (e.g., bounded `try_send`/`try_recv` queues, `select` with `default`, or library code that instantiates a `Channel` in a single-threaded test).

### Option C: Cooperative Coroutines / Fibers in `single`
Implement stackful coroutines in `single` so `start` yields on `Channel` waits.
- **Pros:** Producer/consumer programs work on single-threaded targets.
- **Cons:** Violates Design Rule 5 (portable C99 cannot implement stackful coroutines without assembly or POSIX `ucontext`).

---

## 3. Proposed Specification Changes

### 3.1 `spec/bindings.md` §2.6
- Define `target.HAS_THREADS: bool` (`true` for `c11` and `posix`; `false` for `single`) in `std/target`.
- Clarify fallback policy: auto-selecting `single` as a fallback when neither `c11` nor `posix` is available is allowed **only** if the program does not link `sc_chan_*` or `sc_cond_*`; otherwise, `safec build` fails with a diagnostic instructing the user to either configure a thread binding or pass `--thread-binding=single` explicitly.

### 3.2 `spec/modules-and-tooling.md` §3
- Add lint `single_thread_deadlock` (default `warn` under `--thread-binding=single`, `allow` otherwise) to the normative lint table (`src/base/lint.h`).

### 3.3 `spec/concurrency.md` §1
- Document the fork-join vs. communicating-tasks portability distinction and show the idiomatic `when (target.HAS_THREADS)` guard.

---

## 4. Examples

```safec
use target = include(std/target.sc);

fn run_pipeline(items: []i32) -> i32 {
    when (target.HAS_THREADS) {
        scope {
            const ch = sync.Channel.new(i32, 64);
            start producer(&ch, items);
            return consumer(&ch);
        }
    } else {
        return run_sequential(items);
    }
}
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Programs explicitly passing `--thread-binding=single` still compile (with a suppressible `single_thread_deadlock` warning if they share channels across `start`/`spawn`). Programs that accidentally fell back to `single` now fail loudly at build time instead of deadlocking at runtime.
- **Open Question:** Should `Mutex` alone trigger `single_thread_deadlock`? Only when a `Mutex` is captured by a `start`/`spawn` child *and* locked by the parent concurrently (rare under `single` since child finishes first). Focusing the lint on `Channel` and `Condvar` (plus `Mutex` held across `start`) avoids false positives on simple shared-counter fork-join patterns.
