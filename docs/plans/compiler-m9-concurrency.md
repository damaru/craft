# PRD: M9, structured concurrency for `safec` (`scope`/`start`/`spawn`/`select`, `Task`, cancellation, locks, `single` and `posix` thread bindings)

Status: draft
Workspace: existing (`compiler/`, C11)
Parent: `docs/plans/safec-compiler.md` (milestone M9; requirement 26; pipeline, SIR, key data structures)
Depends on: `docs/plans/compiler-base.md` (M0), `docs/plans/compiler-m1-*.md` (parser nodes for `scope`/`start`/`spawn`/`select`, duration literals), `compiler-m2-*.md` (resolver, HIR, `cinclude`, CT, driver CLI), `compiler-m3-*.md` (typer, closures, exhaustiveness), `compiler-m4-*.md` (generics, requirements, prelude), `compiler-m5-*.md` (SIR, borrow checker, `Send`/`Sync`), `compiler-m6-*.md` (monomorphiser, C emitter, `single` runtime, platform hooks, target files), `compiler-m8-*.md` (link step, capability summaries, binding selection)
Related: `spec/concurrency.md` (all), `spec/bindings.md` §1, §2 (thread binding), §3.4 (cancellation points), §6 (platform hooks), `spec/lib/sync.md`, `spec/lib/atomic.md`, `spec/lib/time.md`, `spec/language.md` Annex A rows Q61, Q62, Q86, Q112, Q125, Q126, Q132, Q142, Q143, Q144, Q148, Q150, Q155, Q162, Q170, Q173, Q175, Q176, Q182; `spec/borrow-checker.md` §10.4, §10.5, §10.11; `book/examples/ch-11/`

## Problem

After M8 the compiler can build and link multi-unit programs, but it does not know concurrency at all:

- `scope`, `start`, `spawn`, `select`, `scope timeout(d)`, `t.join()`, `t.cancel()`, `sleep`, `checkpoint` are parsed (M1) and reserved (M2), but nothing types them, builds SIR for them, borrow-checks the scoped lifetime `s`, or lowers them (`spec/concurrency.md` §2, §3, §4).
- Nothing implements the thread binding contract of `spec/bindings.md` §2 beyond whatever M6/M8 needed for `Atomic` and plain locks: no scopes, tasks, cancellation hooks (Q144), channels, `sc_select`, `Condvar` (Q182), writer-preference `RwLock`, and no deadlock trap under `single`.
- `book/examples/ch-11/scoped_sum.sc` and `actor_channel.sc` need `std/atomic.sc` and `std/sync.sc` (`Channel`, `Atomic`, `Ordering`), which exist only as specs (`spec/lib/atomic.md`, `spec/lib/sync.md`). The parent plan defers the rest of the standard library, but these two modules are the surface of the thread binding and cannot be left out of this milestone.

## Goal

`safec` compiles and runs programs that use `scope`, `start`, `spawn`, `select`, `Task.join/cancel`, `sleep`, `checkpoint`, `scope timeout(d)`, `Mutex`, `RwLock`, `Condvar`, `Channel` and `Atomic`, on the `single` and `posix` thread bindings, with the semantics of `spec/concurrency.md` §2 to §6 and `spec/bindings.md` §2. `book/examples/ch-11` runs on both bindings (with the one deliberate exception of `actor_channel.sc` on `single`, see Requirement 40 and Open question 4).

## Non-goals

- The `c11` thread binding (`spec/bindings.md` §2.6 item 1). Requirement 25 of the parent plan lists it; no milestone owns it. It is a later runtime-only task (Open question 18).
- The interpreter's cooperative scheduler (`spec/bindings.md` §2.5, `spec/dyn.md`): M10.
- Readiness arms of `select` and OS-handle cancellation (`spec/concurrency.md` §5.5 "Waiting for an OS handle", `spec/bindings.md` §3.4): the OS binding is M6/M8 and only consumes the hooks this milestone provides (`sc_task_*`).
- `Rc`/`Arc`, `Cell`/`RefCell`, `std/time`, `std/error` (`Error` satisfactions of `RecvErr`, `SendErr`, `TryRecvErr` are left out until `std/error` exists, Open question 19).
- Optimisation of channels and locks (the `posix` binding uses one binding-global lock, see Design D8).
- The thread binding's GC thread registration (`spec/bindings.md` §2.4 "GC cooperation"): the call sites are left as weak hooks, the GC binding is M8.
- The "emit C11 atomics inline" option (`spec/concurrency.md` §1, third bullet).

## Requirements

Numbered, each checkable by a test or a command. "Row" means an Annex A row of `spec/language.md`.

### Typing (stage M9a)

1. `start e` or `spawn e` outside any `scope` block (also inside a closure body or nested function that is itself outside a scope) is a compile-time error (`concurrency.md` §2 "`start` vs `spawn`"). The code is provisional (Open question 6).
2. A `scope [timeout(d)] block` is an expression. Without `Result`-typed `start` children it has the body's type `V` (`void` for no tail value); with at least one, it has type `Result(V, E)` (`concurrency.md` §2 "Value of a scope", Q125).
3. `start` children of one scope with different `Result` error types are E317, naming the children. Nested scopes are independent: an inner scope's children do not take part in the outer scope's rule.
4. `d` in `scope timeout(d)` is an expression of type `u64`; a duration literal (`250ms`, `5s`) has type `u64` in milliseconds (`concurrency.md` §2, Q112, `spec/lib/time.md` "Consistency with duration literals"). A `Duration` where `u64` is expected is E300 (already M3; M9 adds a test).
5. `start e`/`spawn e` has type `Task(s, R)` where `s` is the lifetime of the innermost scope and `R` is the type of `e` exactly as written. `Task(s, R)` is opaque, not `Copy`, not `Send`, `Sync` when `R: Sync`, on the interior-mutability list (Q162, Q142). `Cancelled` is a `Copy`, `Zeroable`, `Send`, `Sync`, `PartialEq`/`Eq` unit struct (Q142).
6. `t.join()` has type `Result(R, Cancelled)` with no flattening and consumes the handle (a second use is E002); `t.cancel()` takes `ref(Task(s, R))` and leaves the handle joinable; `Task.join(t)` and `t.join()` are the same (`concurrency.md` §2, Q142, `language.md` §6.7).
7. `sleep(dur)` and `checkpoint()` have type `Result(void, Cancelled)`; `Ok()` constructs the `void` payload (Q126). A user item named `sleep`, `checkpoint`, `Task` or `Cancelled` is E209 (Q86, Q142; test only, the rule is M2).
8. Without the thread binding capability `SC_HAS_CLOCK` (`target.HAS_CLOCK`), `sleep`, `scope timeout(...)` and a timed `select` arm are E200 at the use, naming the capability; everything else stays available (`concurrency.md` §2, `bindings.md` §2.1, Q142).
9. `select` is recognised only where an expression or statement starts and `select` is followed by `{` (Q125). An arm is `[pattern =] op => block` with `op` one of `recv()` or `send(v)` called on an expression of type `ref(_, Channel(T))`, `timeout(d)` with `d: u64`, `cancelled`, `default`. At most one `timeout`, one `cancelled`, one `default` (violations: Open question 5). A `select` with no `default` arm and no `cancelled` arm is E316; so is an arm with another operation (`language.md` §15.2).
10. In a `recv` arm the pattern binds a `Result(T, RecvErr)`; in a `send` arm a `Result(void, SendErr(T))`; the `Cancelled` case is never produced (`concurrency.md` §5.5; exhaustiveness: Open question 7). `select` is an expression when every arm block has a tail value of one type, otherwise it has type `void`.
11. A constant memory ordering that breaks the C11 rules for `load`, `store`, `cas` is E318 (`concurrency.md` §5.3, Q125, Q162).
12. `Atomic.new`, `Mutex.new`, `RwLock.new` (with a constant argument) and `Condvar.new()` are accepted as constant expressions for a top-level `const`; no other function (user or library) and not `Channel.new` is (`concurrency.md` §5.6).
13. A scope of type `Result(V, E)` whose value is discarded (statement position or `_`) produces the lint `unused_scope_result` (a named warning without a code, `modules-and-tooling.md` §3).

### SIR and checks (stage M9b)

14. SIR has explicit forms for scope entry, task start, task join, task cancel, the scope barrier, `sleep`, `checkpoint` and `select` (a multi-way terminator); `--dump-sir` prints them in a documented format (`compiler/docs/concurrency.md` §SIR).
15. **Barrier before drops.** On every exit edge of a `scope` body (fall-through, `return`, `?`, `break`, `continue`, a labelled jump, a failure or timeout) the barrier (join of all children) runs before any local declared inside the scope is dropped, then the locals are dropped in reverse declaration order (`concurrency.md` §4 "Scope exit order", steps 1 to 3). Traps and `diverges` calls run no barrier (`concurrency.md` §6, Q133, Q149).
16. Borrows captured by a child are live from the `start`/`spawn` until the scope's barrier, on every path, also when the task was joined earlier (Open question 11), also for tasks started in a loop. Two children holding `mut(s, T)` to the same place, or one `mut` and one `ref`, are E001; disjoint fields are accepted; many `ref(s, T)` are accepted (`concurrency.md` §3, `borrow-checker.md` §10.4).
17. A local declared inside the scope body may be borrowed by a child; it is dropped after the barrier (`concurrency.md` §5.5 example with `events`).
18. `Task(s, R)` cannot escape its scope: returning it, storing it in an outer place, or moving it out of the scope is rejected with the lifetime error of `borrow-checker.md` §10.5 (code E00x as for other escaping borrows).
19. At `start`/`spawn`: every moved-in value is `Send`; every captured borrow has a `Send` type (so a captured `ref(s, T)` needs `Sync(T)`, a captured `mut(s, T)` needs `Send(T)`); `R` is `Send`. A violation is E304 naming the value, its type and the missing requirement (`concurrency.md` §3 "Where they are checked", `language.md` §15.2).
20. A `start`/`spawn` site inside a CFG cycle of the same scope is marked `in_loop` in SIR (used by lowering for heap nodes, Design D3).
21. SIR for generic functions that contain scopes is substituted by the monomorphiser through callbacks of this milestone (`conc_sir_subst`).

### Lowering (stage M9c)

22. Generated C for a program using concurrency includes only `safec_thread.h` (never `<threads.h>`, `<stdatomic.h>`, `<pthread.h>`) and compiles with `-std=c99 -Wall -Wextra -pedantic -Werror` on GCC and Clang (`concurrency.md` §1, `language.md` §0.3, Q62).
23. A unit that uses any concurrency feature references `sc_thread_abi_1` through a non-static object, so a binding of another ABI fails to link (E406; `bindings.md` §1.2, §2.1).
24. `scope [timeout(d)] body` lowers to `sc_scope_enter(&f->sc, d)`, the body, and on every exit edge `sc_scope_exit(&f->sc)` followed by the cleanup of Design D4 (drop of unjoined results, release of heap nodes, drop of an unclaimed scope error). `timeout(0)` is passed as 1 (Open question 9).
25. `start`/`spawn e` lowers to a per-site environment type, a task function of type `sc_task_fn`, and a call to `sc_task_start`; a non-`SC_OK` status is a trap (`bindings.md` §2.4 "Resource failure").
26. A `start` child whose type is `Result(T, E)` lowers its wrapper so that the first child to fail claims the scope error with `sc_atomic32_cas` on the scope frame, stores the `E` value, and calls `sc_scope_cancel`; later failures drop their `E` (`concurrency.md` §2).
27. `t.join()` lowers to `sc_task_join` and maps `SC_OK` to `Ok(result)` and `SC_CANCELLED` to `Err(Cancelled)`; `t.cancel()` to `sc_task_cancel`; `sleep`, `checkpoint` to `sc_sleep_ms`, `sc_checkpoint` with the same mapping (`bindings.md` §2.3, §2.4).
28. `select` lowers to an array of `sc_select_arm`, one `sc_select` call, and a `switch` on its result (arm index, `SC_SELECT_TIMEOUT`, `SC_SELECT_CANCELLED`, `SC_SELECT_DEFAULT`); values of `send` arms that did not run are dropped at the end of the select in reverse arm order (`concurrency.md` §5.5).
29. A top-level `const` of `Atomic(T)`, `Mutex(T)`, `RwLock(T)` or `Condvar` initialised by a constant constructor lowers to a C99 static initializer using `SC_ATOMICn_INIT(v)`, `SC_MUTEX_INIT`, `SC_RWLOCK_INIT`, `SC_COND_INIT`; no code runs before `main`; the object is a non-const C static; no destroy function ever runs for it (`concurrency.md` §5.6, Q143).
30. The per-function capability summary of every function that emits a thread-binding call records the thread binding as used (`bindings.md` §1.4, §1.6; consumed by the link step of M8 to link the archive and emit `sc_thread_init`).

### Runtime (stage M9d; `posix` and `c11` are M8b's, decision D2 of the reconcile)

31. The `single` binding (M9d) implements every function and macro of `bindings.md` §2.2 to §2.4 as C99-callable code, built one function per object file (`bindings.md` §1.6, Q172), with the header `runtime/include/safec_thread.h` (created by M6r1, completed to ABI-1 by M9.0; M8b builds `posix` and `c11` against it) including only `<stddef.h>` and `<stdint.h>` (§1.1).
32. All-zero storage is the initial state of every storage type; `SC_*_INIT` macros are constant initializers; destroy functions accept never-used storage (`bindings.md` §2.2).
33. Status codes and ordering constants are as `bindings.md` §2.3.
34. **Cancellation.** After the flag of a task is set (by `sc_task_cancel`, `sc_scope_cancel`, a deadline, or a `start` failure through the wrapper), every later cancellable operation of that task returns its cancelled result without blocking, also when the lock is free or the channel ready (`spec/lib/sync.md` §5); non-cancellable operations (`_nc`, `try_*`, atomics, `close`, `sc_scope_exit`) never do.
35. **Hooks (Q144).** `sc_task_cancelled`, `sc_task_budget_ms`, `sc_task_on_cancel` (one-shot, called once from the thread that sets the flag, returns `SC_CANCELLED` without registering when the flag is already set), `sc_task_off_cancel` (waits for a running hook), `sc_task_slot`, `sc_task_slot_dtor` behave as `bindings.md` §2.4 "Cancellation hooks"; the scope body counts as a task; `sc_scope_cancel` and a sibling failure reach tasks of nested scopes.
36. **`single`.** `sc_task_start` runs the child to completion before returning. A blocking operation that no other task can satisfy traps with a deadlock message: `lock` and `_nc` forms on a held mutex, a nested `read` or `write` on a held `RwLock`, `sc_cond_wait`, `recv` on an empty open channel, `send` on a full channel (or an unbuffered one with no receiver), and a `select` with no ready arm and no `default` that has neither `timeout` nor a scope deadline (`bindings.md` §2.6 item 3). `sc_cond_wait_timeout` and `sc_select` with a timeout block for the time (with `SC_HAS_CLOCK`) and return `SC_TIMEOUT` / `SC_SELECT_TIMEOUT`. `sleep` blocks the only thread and returns cancelled early when the scope deadline passes.
37. **`posix` (built by M8b, tested end to end here in M9g).** Tasks run on their own OS threads (`SC_THREAD_PARALLEL` is 1); `RwLock` has writer preference and non-reentrant reads (Q182); a `Condvar` binds to the first mutex it waits with and traps on a different one; condition waits and `Mutex.lock` return `SC_CANCELLED` when the task is cancelled while waiting; `sc_cond_wait` always returns with the mutex held again.
38. The `single` binding passes its C test suite under `-fsanitize=address,undefined` in `make -C compiler test`. The `posix` C suite and its `-fsanitize=thread` run are M8b's (`test-thread-tsan`); M9g runs the threaded `.sc` end-to-end tests under TSan (G16).

### Library modules and conformance (stages M9f and M9g)

39. `compiler/std/atomic.sc` and `compiler/std/sync.sc` implement `spec/lib/atomic.md` and `spec/lib/sync.md` over the binding (Atomic, Ordering, fence, `is_lock_free`, `fetch_*` including `fetch_min`/`fetch_max`; Mutex, RwLock, Condvar, Channel, guards with `Deref`/`DerefMut`/`Drop`, `_nc` twins, `try_*`, `unsafe satisfy Send/Sync` lines), except the `Error` satisfactions (Non-goals). `Atomic(bool).fetch_add` does not exist (error at the call). `Channel.new` of a non-`Send` `T` is E505.
40. **ch-11.** `book/examples/ch-11/scoped_sum.sc` compiles and exits with 21 on `single` and on `posix`. `actor_channel.sc` is rewritten so that it runs on `single` too (G0, user decision): the three messages are sent into the buffered channel before `start`, so the worker, which runs to completion at `start` on `single`, finds them; it exits with 42 on `single` and on `posix`. Open question 4 is resolved.
41. At least one test names each of the rows Q125, Q132, Q142, Q143, Q144, Q148, Q150, Q162, Q170, Q173, Q182 through a `// q: Qnnn` tag, where the row has an observable effect in this milestone; waivers go in `tests/qrows.d/m9.txt`.
42. A trap inside a task ends the process with the trap message; nothing catches it (`concurrency.md` §6).
43. A deterministic-drop test shows: on cancel and on finish, a task's locals drop in reverse declaration order before the scope's barrier completes (`concurrency.md` §4 "Deterministic drops").

## Design / Approach

### Where M9 plugs into the pipeline

```
AST (M1: scope/start/spawn/select nodes)
  -> HIR (M2 hir_build + M9 conc_hirbuild)      Typer (M3) + M9 conc_* typing hooks
  -> SIR (M5 build.c + M9 sir/conc_*: scope frame, barrier, task start, select terminator)
  -> borrow check (M5) + M9 hooks: barrier pseudo-use, E304, handle escape
  -> mono (M6) + conc_sir_subst  ->  C emit (M6) + lower/conc_*  ->  safec_thread.h calls
  -> link (M8): archive libsc_thread_{single,posix,c11}.a, sc_thread_init, sc_thread_abi_1
```

M9 adds no new pass. Every new code file is a plug-in of an existing pass: a function table registered through one hook per pass (`conc_install_sema`, `conc_install_sir`, `conc_install_check`, `conc_install_lower`), so the earlier milestones' dispatchers need a single-line edit each (tasks A15, A16, B12, B13, B14, L13, L14). New HIR kinds are M3 extension kinds (`HK_EXT_BASE + 0..3`, registered with `tc_register_ext`), so `hir.h` is not edited.

### Decisions

- **D1. `start e` is a closure body run on a new task.** The spec says that values "moved into the task" and "borrows captured by the task" are checked (`concurrency.md` §3), and the closure row of the `Send` table. So `start e`/`spawn e` is typed as the zero-argument closure `() -> typeof(e)` called on a child task, with the capture analysis of M3/M5 (move, shared borrow, exclusive borrow per use). For `start worker(&ch, &out)` this means `&ch` and `&out` are evaluated in the child. It is a reading, not stated in the spec (Open question 2).
- **D2. Scope frame.** Each `scope` site gets a C struct in the enclosing function's frame:
  `struct F_scopeN { sc_scope_t sc; sc_atomic32_t failed; E err; <per non-loop site: struct TaskNode_R node; struct Env_k env;> TaskNode_any *heap_list; }`.
  `failed` and `err` exist only when some `start` child has a `Result` type. The frame is zero-initialised (all-zero is the valid initial state, `bindings.md` §2.2).
- **D3. Task nodes and handles.** `Task(s, R)` lowers to `struct Task_R { struct TaskNode_R *n; }` and `struct TaskNode_R { sc_task_t t; R result; unsigned char done, taken, heap; struct TaskNode_R *next; }`. A site outside any CFG cycle puts its node and environment in the scope frame (as the spec's "parent's frame" says, `bindings.md` §2.4). A site inside a cycle (flag `in_loop`, requirement 20) allocates node plus environment with `calloc`, links the node into `heap_list`, and the barrier cleanup frees it. The handle is a pointer so moving it never moves `sc_task_t`, which the binding keeps in its child list. This is needed because the spec's "environment in the parent's frame" cannot give N environments to a site that runs N times (Open question 1).
- **D4. Barrier cleanup (the part after `sc_scope_exit`).** `SIR_SCOPE_BARRIER` lowers to: `sc_scope_exit(&f->sc)`; then for each site in reverse start order: if `done && !taken`, drop `R` (this is "a task that is never joined is joined, and its value dropped, at the scope's barrier", §2); free heap nodes; then, on a non-value exit (`return`, `break`, `?`), drop an unclaimed scope error. Only after this do the drops of the scope's locals run (requirement 15). Task handles have no `Drop` and are never used after the barrier because `s` has ended.
- **D5. Barrier ordering in SIR.** The SIR builder of M5 expands drop scopes into exit edges. M9 needs an exit action that runs before the scope's local drops, while `defer` actions and locals interleave in reverse declaration order. So the scope body is built as a drop scope whose `pre_exit` list holds the barrier, registered with M5's `bld_scope_pre_exit(Bld*, const HirExpr*)` (M5 runs pre_exit calls, then defers, then local drops on every exit edge). M9 does not edit M5's data structures.
- **D6. Liveness of captured borrows.** `SIR_SCOPE_BARRIER` carries a pseudo-use of every task environment created in its scope. NLL liveness of M5 then keeps every captured loan live from the `start` to the barrier on all paths, which also covers loops. The region `s` is the set of points from `SIR_SCOPE_ENTER` to the barriers; `Task(s, R)` and every environment type mention `s`.
- **D7. Failure claim.** The wrapper of a `start` child of type `Result(T, E)`: on `Err(e)`: `uint32_t z = 0; if (sc_atomic32_cas(&f->failed, &z, 1, SC_ACQ_REL, SC_ACQUIRE)) { f->err = e; sc_scope_cancel(&f->sc); } else drop(e);` and the node is marked `taken` so `join` on it returns `Err(Cancelled)` (the value moved to the scope; Open question 3). The write of `f->err` is read only after `sc_scope_exit`, which joins every child, so no further synchronisation is needed.
- **D8. `posix` and `c11` bindings are M8's (reconcile decision D2).** M8b builds them against the ABI-1 header of M9.0, over its own internal `prim` layer (`runtime/thread/common/{tcb.h,impl.h,prim.h}`). M9's requirements 34, 35 and 37 are the behaviour they must show; M9g tests it end to end. The one-global-lock design that this plan first proposed is recorded in `docs/concurrency.md` as a reference only.
- **D9. Deadlines are lazy.** `sc_scope_enter(s, ms)` stores a deadline measured from the call (Open question 9). `sc_task_cancelled()` and every wait loop compare against the effective deadline (earliest of the scope and its enclosing scopes), and waits use timed waits no longer than the remaining budget. No timer thread exists. Hooks therefore do not fire on deadline expiry; the OS binding learns about the deadline through `sc_task_budget_ms()`, which `bindings.md` §3.4 step 4 already uses (Open question 10).
- **D10. `single` binding.** One global "current task" control block stack, no threads. `sc_task_start` pushes a child control block, calls `fn(env)`, pops it, and marks the task done. Mutex, rwlock and condvar storage hold plain state; every wait that cannot succeed traps through `sc_thread_trap(op)`, which calls `sc_platform_trap` with a message `deadlock: <op> would block forever (single thread binding)` and then `sc_platform_abort` (Open question 12). Time: `SC_HAS_CLOCK` is 1 on the Linux host build (`clock_gettime`, `nanosleep` inside `common/util.c`), 0 for the freestanding preset.
- **D11. Library modules.** `std/atomic.sc` and `std/sync.sc` bind to the binding through `cinclude(safec_thread.h)` (M2 translates the storage unions and function declarations; the library wraps them in `unsafe`). If M2's `cinclude` cannot translate the opaque unions, fallback: the compiler registers `sc_mutex_t`, `sc_rwlock_t`, `sc_cond_t`, `sc_atomicN_t`, `sc_scope_t`, `sc_task_t` as named opaque C types with sizes read from the selected binding's configuration header (Open question 17).
- **D12. Atomic ordering errors.** E318 is a compiler-known check on the calls `Atomic(T).load/store/cas` with constant ordering arguments (`sema/conc_atomic.c`); a non-constant ordering that breaks the rule traps in the library.

### Staged delivery and parallelism

```
 M9.0 contracts (ABI-1 header, mk fragments, common C helpers)   needs only M0 + M6r1; runs early
   |                                         \
   |                                          +--> M8b posix + c11 bindings (M8)
   +--> M9a typing   (src/sema)         ---+
   +--> M9b SIR + checks (src/sir,check) ---+--> M9g integration: ch-11, e2e, trap and error tests, Q rows
   +--> M9c lowering (src/lower)        ---+     (posix runs need M8b merged)
   +--> M9d runtime `single`  (runtime/thread/single)  --+
   +--> M9f library modules (std/atomic.sc, std/sync.sc)-+
```

M9.0 has no compiler dependency: it needs only M0 and the initial `safec_thread.h` of M6r1, so it runs early, and M8b (posix, c11) depends on it. M9a, M9b, M9c, M9d and M9f touch disjoint directories after M9.0 and can run at the same time (M9a, M9b, M9c also need M3, M5, M6 merged); M9b and M9c test with hand-built fixtures plus unit tests, and the end-to-end `.sc` tests that need the whole chain are in M9g. Merge order into master is free; the only rule is that M9.0 merges first and M9g last.

## Interfaces

Types named below that belong to earlier milestones are listed in "assumed from MK". Names marked (provisional) are the plan's guess and are reconciled by tasks Z5 to Z8 when the real headers are read.

### Owned: `runtime/include/safec_thread.h` (stage M9.0 completes M6r1's initial header to ABI-1; spec `bindings.md` §2; M8b builds `posix` and `c11` against it)

```c
#include <stddef.h>
#include <stdint.h>
#include "safec_thread_conf.h"   /* from -I runtime/thread/<binding>: SC_*_SIZE, SC_THREAD_PARALLEL, SC_HAS_CLOCK, SC_HAS_LOCK_FREE_ATOMIC64 */
#define SC_THREAD_ABI 1
extern const int sc_thread_abi_1;
typedef union { void *p; void (*f)(void); long double ld; uint64_t u; double d; } sc_max_align_t;
typedef union { unsigned char bytes[SC_SCOPE_SIZE];  sc_max_align_t align; } sc_scope_t;
typedef union { unsigned char bytes[SC_TASK_SIZE];   sc_max_align_t align; } sc_task_t;
typedef union { unsigned char bytes[SC_MUTEX_SIZE];  sc_max_align_t align; } sc_mutex_t;
typedef union { unsigned char bytes[SC_RWLOCK_SIZE]; sc_max_align_t align; } sc_rwlock_t;
typedef union { unsigned char bytes[SC_COND_SIZE];   sc_max_align_t align; } sc_cond_t;
typedef union { uint8_t v;  unsigned char bytes[SC_ATOMIC8_SIZE];  sc_max_align_t align; } sc_atomic8_t;   /* first member v: see Open question 8 */
typedef union { uint16_t v; unsigned char bytes[SC_ATOMIC16_SIZE]; sc_max_align_t align; } sc_atomic16_t;
typedef union { uint32_t v; unsigned char bytes[SC_ATOMIC32_SIZE]; sc_max_align_t align; } sc_atomic32_t;
typedef union { uint64_t v; unsigned char bytes[SC_ATOMIC64_SIZE]; sc_max_align_t align; } sc_atomic64_t;
typedef struct sc_chan sc_chan_t;
enum { SC_OK = 0, SC_CANCELLED, SC_CLOSED, SC_BUSY, SC_TIMEOUT, SC_NOMEM };
enum { SC_RELAXED, SC_ACQUIRE, SC_RELEASE, SC_ACQ_REL, SC_SEQ_CST };
enum { SC_ARM_RECV = 1, SC_ARM_SEND = 2 };
enum { SC_SELECT_TIMEOUT = -1, SC_SELECT_CANCELLED = -2, SC_SELECT_DEFAULT = -3 };
#define SC_MUTEX_INIT  {{0}}
#define SC_RWLOCK_INIT {{0}}
#define SC_COND_INIT   {{0}}
#define SC_SCOPE_INIT  {{0}}
#define SC_ATOMIC8_INIT(v)  {(uint8_t)(v)}      /* likewise 16, 32, 64 */
typedef void (*sc_task_fn)(void *env);
typedef struct { int kind; sc_chan_t *chan; void *buf; int status; } sc_select_arm;
void sc_scope_enter(sc_scope_t *s, uint64_t deadline_ms);
void sc_scope_cancel(sc_scope_t *s);
void sc_scope_exit(sc_scope_t *s);
int  sc_task_start(sc_scope_t *s, sc_task_t *t, sc_task_fn fn, void *env);
int  sc_task_join(sc_task_t *t);
void sc_task_cancel(sc_task_t *t);
int  sc_checkpoint(void);
int  sc_sleep_ms(uint64_t ms);
void sc_thread_init(void);
int  sc_mutex_lock(sc_mutex_t *m);  int sc_mutex_lock_nc(sc_mutex_t *m);  int sc_mutex_trylock(sc_mutex_t *m);
void sc_mutex_unlock(sc_mutex_t *m);  void sc_mutex_destroy(sc_mutex_t *m);
int  sc_rwlock_read(sc_rwlock_t *l);  int sc_rwlock_write(sc_rwlock_t *l);
int  sc_rwlock_read_nc(sc_rwlock_t *l);  int sc_rwlock_write_nc(sc_rwlock_t *l);
int  sc_rwlock_try_read(sc_rwlock_t *l);  int sc_rwlock_try_write(sc_rwlock_t *l);
void sc_rwlock_read_unlock(sc_rwlock_t *l);  void sc_rwlock_write_unlock(sc_rwlock_t *l);  void sc_rwlock_destroy(sc_rwlock_t *l);
int  sc_cond_wait(sc_cond_t *c, sc_mutex_t *m);
int  sc_cond_wait_timeout(sc_cond_t *c, sc_mutex_t *m, uint64_t ms);
void sc_cond_notify_one(sc_cond_t *c);  void sc_cond_notify_all(sc_cond_t *c);  void sc_cond_destroy(sc_cond_t *c);
void sc_atomic_fence(int ord);
/* for N in 8,16,32,64: */
uint32_t sc_atomic32_load(const sc_atomic32_t *a, int ord);
void     sc_atomic32_store(sc_atomic32_t *a, uint32_t v, int ord);
uint32_t sc_atomic32_swap(sc_atomic32_t *a, uint32_t v, int ord);
int      sc_atomic32_cas(sc_atomic32_t *a, uint32_t *expected, uint32_t desired, int ok, int fail);
uint32_t sc_atomic32_fetch_add(sc_atomic32_t *a, uint32_t v, int ord);   /* _sub _and _or _xor likewise */
int      sc_atomic32_is_lock_free(void);
int  sc_chan_new(sc_chan_t **out, size_t elem_size, size_t elem_align, size_t cap);
int  sc_chan_send(sc_chan_t *c, const void *elem);   int sc_chan_recv(sc_chan_t *c, void *out);
int  sc_chan_try_recv(sc_chan_t *c, void *out);      void sc_chan_close(sc_chan_t *c);   void sc_chan_free(sc_chan_t *c);
int  sc_select(sc_select_arm *arms, size_t n, uint64_t timeout_ms, int has_timeout, int has_default);
int  sc_task_cancelled(void);   int64_t sc_task_budget_ms(void);
int  sc_task_on_cancel(void (*hook)(void *), void *arg);   void sc_task_off_cancel(void);
void **sc_task_slot(void);      void sc_task_slot_dtor(void (*dtor)(void *));
```

`sc_max_align_t` is a union of the five types of `bindings.md` §2.2. The per-binding configuration headers `runtime/thread/{single,posix}/safec_thread_conf.h` define `SC_THREAD_PARALLEL`, `SC_HAS_CLOCK`, `SC_HAS_LOCK_FREE_ATOMIC64` and the sizes (provisional: scope 160, task 128, mutex 32, rwlock 48, cond 32, atomic 1/2/4/8 bytes; each implementation file guards its size with `_Static_assert(sizeof(struct impl) <= SC_X_SIZE)`).

### Owned: `runtime/thread/common/sc_ring.h`, `sc_util.h` (implemented in M9.0; M8b may use them, and M8's own `common/{tcb.h,impl.h,prim.h}` live beside them; the `single` archive lists `common/ring.c` and `common/util.c` by name, not `common/*.c`)

```c
typedef struct sc_ring { unsigned char *buf; size_t esz, cap, head, count; } sc_ring;      /* cap 0: no storage */
int    sc_ring_init(sc_ring *r, size_t esz, size_t eal, size_t cap);                         /* SC_OK / SC_NOMEM */
int    sc_ring_push(sc_ring *r, const void *e);   int sc_ring_pop(sc_ring *r, void *out);     /* SC_OK / SC_BUSY (full or empty) */
size_t sc_ring_count(const sc_ring *r);           void sc_ring_free(sc_ring *r);

uint64_t sc_now_ms(void);                       /* monotonic; 0 when SC_HAS_CLOCK is 0 */
void     sc_sleep_real_ms(uint64_t ms);         /* uninterruptible sleep, used by `single` */
void     sc_thread_trap(const char *op);        /* message "deadlock: <op> ..." via sc_platform_trap + sc_platform_abort */
void     sc_thread_misuse(const char *what);    /* "thread binding misuse: <what>" same path */
```

### Owned: `src/sema/conc.h` (typing; M9a)

```c
typedef enum { SEL_RECV, SEL_SEND, SEL_TIMEOUT, SEL_CANCELLED, SEL_DEFAULT } SelKind;
typedef enum { CAP_MOVE, CAP_REF, CAP_MUT } CapMode;
typedef struct HirCapture { Sym name; HirLocal *local; Type *ty; CapMode mode; } HirCapture;      /* HirLocal: assumed from M2 */
typedef struct HirTask {
    HirExpr *expr;              /* the child expression, D1 */
    bool is_start;              /* start (true) / spawn (false) */
    bool fails;                 /* start child whose type is Result(T, E) */
    Type *res_ty;               /* R */
    Type *handle_ty;            /* Task(s, R) */
    HirCapture *caps; size_t ncaps;
    struct HirScope *scope;
    unsigned site;              /* index inside the scope, source order */
} HirTask;
typedef struct HirScope {
    HirExpr *body;  HirExpr *timeout;           /* timeout: u64 expression or NULL */
    Type *value_ty; Type *err_ty;               /* V; E or NULL when no start child fails */
    Type *result_ty;                            /* V or Result(V, E) */
    Sym region;                                 /* lifetime s */
    HirTask **tasks; size_t ntasks;
    struct HirScope *outer;
} HirScope;
typedef struct HirSelArm { SelKind kind; HirExpr *chan; HirExpr *val; HirPat *pat; HirExpr *body; Type *elem; Type *res_ty; } HirSelArm;
typedef struct HirSelect { HirSelArm *arms; size_t n; HirExpr *timeout; bool has_default, has_cancelled; Type *ty; } HirSelect;

/* typing entry points, installed into the checker of M3 */
HirExpr *conc_check_scope (Cx *cx, const Ast *n, Type *expect);
HirExpr *conc_check_task  (Cx *cx, const Ast *n, Type *expect);        /* start and spawn */
HirExpr *conc_check_select(Cx *cx, const Ast *n, Type *expect);
HirExpr *conc_check_taskop(Cx *cx, const Ast *call, Type *expect);    /* join, cancel, sleep, checkpoint */
void     conc_check_atomic_call(Cx *cx, const HirExpr *call);          /* E318 */
bool     conc_is_const_ctor(const HirFn *f);                           /* Atomic.new, Mutex.new, RwLock.new, Condvar.new by home unit and name */
HirScope *conc_scope_current(Cx *cx);                                  /* innermost scope or NULL */
Type    *conc_task_type(Cx *cx, Sym region, Type *res);                /* Task(s, R) */
bool     conc_is_task_type(const Type *t);
bool     conc_clock_available(const Cx *cx);                           /* target.HAS_CLOCK */
void     conc_dump_hir(FILE *out, const HirExpr *e, int indent);
void     conc_install_sema(Cx *cx);
#define CONC_E_NO_SCOPE 399     /* provisional, Open question 6 */
```

### Owned: `src/sir/conc_sir.h` (M9b)

```c
enum { SIR_SCOPE_ENTER = SIR_EXT_BASE, SIR_SCOPE_BARRIER, SIR_SCOPE_TAKE_ERR, SIR_TASK_START,
       SIR_TASK_JOIN, SIR_TASK_CANCEL, SIR_CHECKPOINT, SIR_SLEEP };            /* statement kinds; SIR_EXT_BASE assumed from M5 */
enum { SIR_T_SELECT = SIR_TERM_EXT_BASE };                                      /* terminator kind */
typedef struct SirScopeEnter  { unsigned frame; SirOperand timeout; bool has_timeout; HirScope *hir; } SirScopeEnter;
typedef struct SirScopeBarrier{ unsigned frame; bool value_exit;  /* false: leaving by return/break/?: drop the unclaimed error */
                                SirLocal *envs; size_t nenvs; /* pseudo-use list, D6 */ } SirScopeBarrier;
typedef struct SirScopeTakeErr{ unsigned frame; SirPlace dst; /* Option(E)-like: flag + payload */ } SirScopeTakeErr;
typedef struct SirTaskStart   { unsigned frame; unsigned site; bool is_start, fails, in_loop;
                                SirBody *child; SirOperand *caps; CapMode *modes; size_t ncaps; Type *res_ty; SirPlace handle; } SirTaskStart;
typedef struct SirTaskOp      { unsigned frame; unsigned site; SirOperand handle; SirPlace dst; Type *res_ty; } SirTaskOp;     /* join, cancel */
typedef struct SirCurOp       { SirOperand arg; SirPlace dst; } SirCurOp;                                                     /* sleep, checkpoint */
typedef struct SirSelArm      { SelKind kind; SirOperand chan; SirLocal val_tmp; SirPlace res; unsigned target; Type *elem; } SirSelArm;
typedef struct SirSelect      { SirSelArm *arms; size_t n; SirOperand timeout; bool has_timeout, has_default;
                                unsigned timeout_bb, cancelled_bb, default_bb; } SirSelect;

void conc_sir_build_scope (SirBuilder *b, HirScope *s, SirPlace dst);
void conc_sir_build_task  (SirBuilder *b, HirTask *t, SirPlace dst);
void conc_sir_build_taskop(SirBuilder *b, const HirExpr *call, SirPlace dst);
void conc_sir_build_select(SirBuilder *b, HirSelect *s, SirPlace dst);
void conc_sir_mark_loops  (SirBody *body);                       /* sets SirTaskStart.in_loop */
void conc_sir_uses  (const SirStmt *s, void (*cb)(void *, SirLocal), void *ud);   /* liveness */
void conc_sir_defs  (const SirStmt *s, void (*cb)(void *, SirLocal), void *ud);
void conc_sir_succs (const SirTerm *t, unsigned *out, size_t *n);
void conc_sir_subst (Mono *m, SirStmt *s);                        /* substitute types for generic instantiation */
void conc_sir_dump  (FILE *out, const SirStmt *s);
void conc_install_sir(SirBuilder *b);
```

### Owned: `src/check/conc.h` (M9b)

```c
void conc_check_regions(BorrowCx *bc, SirBody *body);             /* barrier pseudo-uses, region s */
void conc_check_sendsync(BorrowCx *bc, const SirTaskStart *t, Pos at);   /* E304 */
void conc_check_handle_escape(BorrowCx *bc, SirBody *body);       /* Task(s, R) must not outlive s */
void conc_install_check(BorrowCx *bc);
```

### Owned: `src/lower/conc.h` (M9c)

```c
typedef struct ConcLower ConcLower;                                    /* per function: site counters, emitted type names */
ConcLower *conc_lower_new(Emit *e, const SirBody *fn);
void conc_lower_free(ConcLower *c);
void conc_emit_scope_enter  (ConcLower *c, const SirScopeEnter *s);
void conc_emit_barrier      (ConcLower *c, const SirScopeBarrier *s);
void conc_emit_take_err     (ConcLower *c, const SirScopeTakeErr *s);
void conc_emit_task_start   (ConcLower *c, const SirTaskStart *s);
void conc_emit_task_op      (ConcLower *c, int kind, const SirTaskOp *s);
void conc_emit_cur_op       (ConcLower *c, int kind, const SirCurOp *s);
void conc_emit_select       (ConcLower *c, const SirSelect *s);
void conc_emit_status_result(ConcLower *c, const char *status_expr, Type *ok_ty, Type *err_ty, SirPlace dst);
void conc_emit_const_init   (Emit *e, const HirExpr *init, Type *ty);            /* SC_MUTEX_INIT etc. */
void conc_emit_abi_ref      (Emit *e, const char *unit_mangled);                 /* const int *const sc_thread_abi_ref_<unit> = &sc_thread_abi_1; */
void conc_emit_task_types   (Emit *e, Type *r);                                  /* struct Task_R, struct TaskNode_R, once per R */
char *conc_mangle_frame(Mangler *m, const char *fn, unsigned scope_idx);         /* F_scopeN */
char *conc_mangle_env  (Mangler *m, const char *fn, unsigned scope_idx, unsigned site);
char *conc_mangle_task (Mangler *m, const char *fn, unsigned scope_idx, unsigned site);
void conc_install_lower(Emit *e);
```

### Consumes (reconciled with the M0 to M8 plans)

| From | What (header: symbol) | Used for |
|---|---|---|
| M0 | `base/diag.h`: `diag_add`, `diag_note`, `diag_lint` with the lint table (row `unused_scope_result` added by A11); `strbuf.h`, `vec.h` | E3xx diagnostics, lint |
| M0 | `tests/run.sh` directives `expect`, `run`, `exit`, `trap`, `bindings`, `flags`, `args`, `stdin`, `timeout`, `xfail`, `requires`, `q` (M0's runner contract; M9 adds no directive and does not edit `run.sh` or `tests/lib/mode.sh`); `make qcheck`; waivers in `tests/qrows.d/m9.txt`; `mk/<area>.mk` fragments, no Makefile edits | conformance tests, build |
| M0 | `compiler/docs/spec-issues.md` (one designated task, G17) | Open questions |
| M1 | AST kinds for `scope [timeout(e)] block`, `start e`, `spawn e`, `select { arms }` in `syntax/ast.h` (Z5 binds the real `NK_*` names); duration literals as `u64` ms (Q112) | typing |
| M2 | `sema/hir.h`: `HirExpr` (`HX_*` kinds), `HirDef`/`HirItem`, `HirLocal`, `HirPat`, `HirUnit`; `wk_get` for the prelude names `sleep`, `checkpoint`, `Task`, `Cancelled` (Q86/E209); the AST-to-HIR expression builder `src/sema/hir_build_expr.c` (one-line dispatch, A16); `cinclude` of `safec_thread.h`; driver rows `--check`, `--dump-hir`; `cmds.h` | A, D11 |
| M3 | `typer.h`: `tc_register_ext(ExtCheck)` with `HK_EXT_BASE` (0x200) for the four new kinds; `tests/unit/tyfix.h`; closure capture analysis; `Result`/`Option` helpers; exhaustiveness; method typing in `src/sema/method.c` (one-line call of `conc_check_atomic_call`, A15); `TyCtx`, `const Type*` | A-stage |
| M4 | `prelude/core.sc` and `prelude/reqs.sc`: `Task(s, R)` (opaque), `Cancelled`, `sleep`/`checkpoint` intrinsics, `Send`, `Sync`, `AtomicValue`, `Drop`, `Deref`, `DerefMut`, `Integer`; `unsafe satisfy`; `req_resolve`; E505 | typing, library |
| M5 | `sir/sir.h`: `SirBody`, `ST_*`, `SirTerm`, `RV_*`, `SirTy`, `SIR_EXT_BASE`; `sirbuild.h`: `bld_scope_pre_exit(Bld*, const HirExpr*)` (barrier before defers and local drops); `tests/unit/sirfix.h`; `check.h`: `sendsync_is_send` / `sendsync_is_sync(CheckCx*, const Type*, const char **reason)`; borrow and liveness hook points; closure bodies as separate `SirBody` with capture modes | B-stage |
| M6 | `lower/emit.h` (`Emit`, `emit_printf`, `emit_type_name`, `emit_drop`) and the dispatch in `src/lower/emit_c.c` (L13); `lower/mono.h` (`Mono`, `mono_register_subst`, L14); `lower/mangle.h` (`Mangler`); layout checks (Q146); `sc_platform_trap`, `sc_platform_abort`; the initial `runtime/include/safec_thread.h` and minimal `single` of M6r1; `mk/runtime.mk`; `target_cap(cfg, "HAS_CLOCK")` | C-stage, runtime |
| M6/M8 | `std/target` constants `HAS_THREADS`, `HAS_CLOCK`, `HAS_LOCK_FREE_ATOMIC64` from the selected binding's `safec_thread_conf.h` | E200 gate (A7) |
| M8 | `posix` and `c11` bindings (`libsc_thread_posix.a`, `libsc_thread_c11.a`, built by M8b against M9.0's header); link step `--thread-binding=single|posix|c11`, `sc_program_init` calling `sc_thread_init`, capability bits on M6's `sumry.h` | requirement 30, ch-11, M9g posix runs |

`runtime/thread/single/*` is M9's: M9d replaces the minimal `single` files of M6r1 ("CREATE (EDIT if present)"). `runtime/thread/{posix,c11}/*` is M8b's; M9 creates nothing there.

## Execution plan

Paths are relative to `compiler/`. Every task also writes or updates nothing outside the files listed. M9 never edits the Makefile, `tests/run.sh` or `tests/lib/mode.sh`: build rules are the `mk/` fragments created in M9.0 (wildcards), and every test directive comes from M0's runner contract.

Stage order and overlap:

| Stage | Content | Runs | Pool | Tasks |
|---|---|---|---|---|
| M9.0 | contracts and common C helpers | early: needs only M0 and M6r1; M8b depends on it | 4 | 14 |
| M9a | typing (`src/sema/conc_*`) | after M9.0 and M3, beside b, c, d, f | 6 | 22 |
| M9b | SIR and checks (`src/sir/conc_*`, `src/check/conc_*`) | after M9.0 and M5, beside a, c, d, f | 6 | 22 |
| M9c | lowering (`src/lower/conc_*`) | after M9.0 and M6c1, beside a, b, d, f | 6 | 20 |
| M9d | runtime `single` | after M9.0, beside all | 5 | 20 |
| M9f | library modules `std/atomic.sc`, `std/sync.sc` | after M9.0, beside all | 4 | 15 |
| M9g | integration (ch-11, e2e, Q rows) | after a to d and f merged, and M8b (posix) | 6 | 18 plus fix batches |

Total: 131 planned tasks (the `posix` runtime stage moved to M8b, reconcile decision D2). Maximum parallel width inside one batch: 15 (M9g `[test]`); with the five middle stages in flight at once, about 50 tasks are runnable. **Critical path:** M9.0 -> M9b (SIR barrier ordering and D5 hook into M5, the longest chain: scaffold, two code batches, test) -> M9g (end-to-end integration with 2 to 3 fix batches).

Within a stage the batch order is `[scaffold]` -> `[code-1]` -> `[code-2]` (only edits to files owned by earlier milestones, so that new files exist before the dispatcher references them) -> `[test]` -> `[test-2]` (only where a test task depends on other tests) -> `[review]`. Fix batches are added at run time.

### Stage M9.0: contracts (pool 4)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| Z1 | scaffold | EDIT `runtime/include/safec_thread.h` (created by M6r1 task r03): complete it to ABI-1 with all declarations of "Interfaces" | none | `make -C compiler` |
| Z2 | scaffold | CREATE `runtime/thread/single/safec_thread_conf.h` (`SC_THREAD_PARALLEL 0`, `SC_HAS_CLOCK 1`, `SC_HAS_LOCK_FREE_ATOMIC64 1`, sizes) | none | `make -C compiler` |
| Z4 | scaffold | CREATE `runtime/thread/common/sc_ring.h`, `runtime/thread/common/sc_util.h` | none | `make -C compiler` |
| Z5 | scaffold | CREATE `src/sema/conc.h` (read M2's real `hir.h` and M3's `typer.h`; the four kinds are `HK_EXT_BASE + 0..3`, registered with `tc_register_ext`; no `hir.h` edit) | none | `make -C compiler` |
| Z6 | scaffold | CREATE `src/sir/conc_sir.h` (SIR extension kinds from M5's `SIR_EXT_BASE`; no `sir.h` edit; barrier through `bld_scope_pre_exit`) | none | `make -C compiler` |
| Z7 | scaffold | CREATE `src/check/conc.h` | none | `make -C compiler` |
| Z8 | scaffold | CREATE `src/lower/conc.h` | none | `make -C compiler` |
| Z10 | scaffold | CREATE `mk/rt_thread_single.mk` (archive `libsc_thread_single.a` from `runtime/thread/common/ring.c`, `runtime/thread/common/util.c` and `runtime/thread/single/*.c`, one object each, `-Iruntime/include -Iruntime/thread/single`; width template: `runtime/thread/single/atomic/OP.c` compiled with `-DSC_W=8,16,32,64`; test rule `tests/rt/single/test_*.c` and `tests/rt/test_common_*.c` appended to `TEST_TARGETS`) and `mk/conc.mk` (target `conc-tsan` for G16) | none | `make -C compiler test` |
| Z12 | scaffold | CREATE `docs/concurrency.md`: decisions D1 to D12, frame and node layouts, SIR instruction table, `--dump-sir` format, the ABI-1 contract M8b implements (with the global-lock design kept as a reference), the `single` trap list | none | file exists, reviewed in Z17 |
| Z13 | code-1 | CREATE `runtime/thread/common/ring.c` | Z4 | `make -C compiler` |
| Z14 | code-1 | CREATE `runtime/thread/common/util.c` (`sc_now_ms`, `sc_sleep_real_ms`, `sc_thread_trap`, `sc_thread_misuse`) | Z4 | `make -C compiler` |
| Z15 | test | CREATE `tests/unit/test_conc_headers.c` (includes all four M9 headers and `safec_thread.h` with the `single` conf header; `-std=c99 -pedantic` syntax check of `safec_thread.h` through `cc -std=c99 -fsyntax-only` in the test) | Z1, Z2, Z4 to Z8 | `make -C compiler test` |
| Z16 | test | CREATE `tests/rt/test_common_ring.c`, `tests/rt/test_common_util.c` (ring order, wrap, cap 0, full/empty; `sc_now_ms` monotonic; trap helper with a test-defined `sc_platform_trap`/`sc_platform_abort`) and `tests/rt/rt_harness.h` (run a function in a forked child, capture the trap message and the abort) | Z13, Z14 | `make -C compiler test` |
| Z17 | review | read all of Z1 to Z16 against `bindings.md` §2 | all | review notes only |

Width: scaffold 9, code-1 2, test 2. Z13 and Z14 are in `[code-1]` because they depend on Z4 only. M9.0 needs only M0 and M6r1 merged.

### Stage M9a: typing (pool 6)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| A1 | code-1 | CREATE `src/sema/conc_ctx.c`: scope context stack, `conc_scope_current`, region naming, task-site list | M9.0 | `make -C compiler` |
| A2 | code-1 | CREATE `src/sema/conc_scope.c`: `conc_check_scope` (V and `Result(V,E)`, E317, `timeout` as `u64`, E200 clock gate call) | M9.0 | `make -C compiler` |
| A3 | code-1 | CREATE `src/sema/conc_task.c`: `conc_check_task` (outside-scope error, D1 closure typing, `Task(s,R)`, `fails` flag) | M9.0 | `make -C compiler` |
| A4 | code-1 | CREATE `src/sema/conc_taskops.c`: `join`, `cancel`, `sleep`, `checkpoint` typing and the qualified `Task.join(t)` form | M9.0 | `make -C compiler` |
| A5 | code-1 | CREATE `src/sema/conc_arm.c`: select arm recognition and typing (recv/send on `ref(_, Channel(T))`, timeout, cancelled, default) | M9.0 | `make -C compiler` |
| A6 | code-1 | CREATE `src/sema/conc_select.c`: whole `select` (E316, arm counts, value type, send-value evaluation order) | M9.0 | `make -C compiler` |
| A7 | code-1 | CREATE `src/sema/conc_gate.c`: `conc_clock_available`, E200 for `sleep`, `timeout`, timed arm | M9.0 | `make -C compiler` |
| A8 | code-1 | CREATE `src/sema/conc_constctor.c`: `conc_is_const_ctor` registry by home unit and name; hook for the const-evaluator | M9.0 | `make -C compiler` |
| A9 | code-1 | CREATE `src/sema/conc_types.c`: `conc_task_type`, `conc_is_task_type`, `Cancelled`, `Result(void, Cancelled)` helper | M9.0 | `make -C compiler` |
| A10 | code-1 | CREATE `src/sema/conc_dump.c`: `--dump-hir` text of the four new node kinds | M9.0 | `make -C compiler` |
| A11 | code-1 | CREATE `src/sema/conc_lint.c`: `unused_scope_result` | M9.0 | `make -C compiler` |
| A12 | code-1 | CREATE `src/sema/conc_atomic.c`: `conc_check_atomic_call` (E318 rules for load, store, cas) | M9.0 | `make -C compiler` |
| A13 | code-1 | CREATE `src/sema/conc_hirbuild.c`: AST to HIR for the four forms, duration literal pass-through | M9.0 | `make -C compiler` |
| A14 | code-1 | CREATE `src/sema/conc_captures.c`: capture list for D1 on top of M3's closure analysis (`HirCapture[]`) | M9.0 | `make -C compiler` |
| A15 | code-2 | CREATE `src/sema/conc_install.c` (`conc_install_sema`: `tc_register_ext` for the four kinds) and EDIT `src/sema/method.c` (M3): one line calling `conc_check_atomic_call` after method resolution; no `infer.c` edit | A1 to A14 | `make -C compiler test` |
| A16 | code-2 | EDIT `src/sema/hir_build_expr.c` (M2): one-line dispatch of the four AST kinds to `conc_hirbuild` | A13 | `make -C compiler test` |
| A17 | test | CREATE `tests/conc/typing/ok_scope_value.sc`, `ok_scope_result.sc`, `ok_scope_nested.sc` with `--dump-hir` goldens (V, `Result(V,E)`, nested scopes) | A15, A16 | `make -C compiler test` |
| A18 | test | CREATE `tests/conc/typing/err_e317.sc`, `err_start_outside_scope.sc`, `err_e200_clock.sc` (preset without clock), `err_e300_duration.sc` | A15, A16 | `make -C compiler test` |
| A19 | test | CREATE `tests/conc/typing/ok_select_forms.sc`, `ok_select_expr.sc`, `ok_taskops.sc` (stub `Channel` declared in the test with `ref` receivers) | A15, A16 | `make -C compiler test` |
| A20 | test | CREATE `tests/conc/typing/err_e316.sc`, `err_select_arm_op.sc`, `err_select_dup_arms.sc`, `err_join_twice.sc` (E002), `err_e209_sleep.sc`, `err_e318.sc` | A15, A16 | `make -C compiler test` |
| A21 | test | CREATE `tests/unit/test_conc_ctx.c`, `tests/unit/test_conc_constctor.c` | A1, A8 | `make -C compiler test` |
| A22 | review | review A1 to A21 against `concurrency.md` §2 and Q125, Q142 | all | review notes only |

Width: code-1 14, code-2 2, test 5. Fixture note: tests that need `Channel` before M9f lands declare a small stub struct in the test file.

### Stage M9b: SIR and checks (pool 6)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| B1 | code-1 | CREATE `src/sir/conc_scope.c`: `conc_sir_build_scope` (enter, body as drop scope with `pre_exit` barrier on every exit edge, take-err on value exit) | M9.0 | `make -C compiler` |
| B2 | code-1 | CREATE `src/sir/conc_task.c`: `conc_sir_build_task` (child `SirBody` from the closure, capture operands and modes, `SIR_TASK_START`) | M9.0 | `make -C compiler` |
| B3 | code-1 | CREATE `src/sir/conc_join.c`: `conc_sir_build_taskop` for `join` (consume) and `cancel` | M9.0 | `make -C compiler` |
| B4 | code-1 | CREATE `src/sir/conc_select.c`: `conc_sir_build_select` (send-value temporaries with conditional-move drop, arm blocks, result places) | M9.0 | `make -C compiler` |
| B5 | code-1 | CREATE `src/sir/conc_cur.c`: `sleep`, `checkpoint` statements | M9.0 | `make -C compiler` |
| B6 | code-1 | CREATE `src/sir/conc_loops.c`: `conc_sir_mark_loops` (SCC of the CFG, per scope) | M9.0 | `make -C compiler` |
| B7 | code-1 | CREATE `src/sir/conc_dump.c`: `conc_sir_dump` | M9.0 | `make -C compiler` |
| B8 | code-1 | CREATE `src/sir/conc_ops.c`: `conc_sir_uses`, `conc_sir_defs`, `conc_sir_succs`, `conc_sir_subst` | M9.0 | `make -C compiler` |
| B9 | code-1 | CREATE `src/check/conc_regions.c`: region `s`, barrier pseudo-uses (D6), joins do not shorten loans | M9.0 | `make -C compiler` |
| B10 | code-1 | CREATE `src/check/conc_send.c`: E304 at `SIR_TASK_START` (moved values, captured borrows, result type; reason text from M5's `sendsync_is_send`/`sendsync_is_sync(CheckCx*, const Type*, const char **reason)`) | M9.0 | `make -C compiler` |
| B11 | code-1 | CREATE `src/check/conc_escape.c`: `Task(s,R)` and scope-bound borrow escape rules | M9.0 | `make -C compiler` |
| B12 | code-2 | EDIT M5's builder dispatch (the expression-kind switch in `src/sir/build_ctrl.c`, bound by M5 a02): one line calling `conc_sir_build_*` for `HK_EXT_BASE` kinds; the barrier goes through `bld_scope_pre_exit` (no `pre_exit` work here) | B1 to B8 | `make -C compiler test` |
| B13 | code-2 | EDIT `src/check/check_fn.c` (M5's pass driver): call `conc_check_regions`, `conc_check_sendsync`, `conc_check_handle_escape` | B9 to B11 | `make -C compiler test` |
| B14 | code-2 | EDIT `src/check/liveness.c`: use `conc_sir_uses`/`conc_sir_defs`/`conc_sir_succs` for the new kinds | B8 | `make -C compiler test` |
| B15 | test | CREATE `tests/unit/test_conc_scope_sir.c`: barrier precedes local drops on fall-through, `return`, `break`, `?`; no barrier on trap | B12 | `make -C compiler test` |
| B16 | test | CREATE `tests/unit/test_conc_task_sir.c`: environment, capture modes, `fails`, `in_loop` | B12 | `make -C compiler test` |
| B17 | test | CREATE `tests/unit/test_conc_select_sir.c`: terminator shape, arm order, send-value drops | B12 | `make -C compiler test` |
| B18 | test | CREATE `tests/unit/test_conc_regions.c`: loan live to barrier in straight line, in a loop, after an early join | B13, B14 | `make -C compiler test` |
| B19 | test | CREATE `tests/unit/test_conc_send.c`: E304 for `ptr`, `gc`, guard, non-`Sync` shared borrow, non-`Send` result | B13 | `make -C compiler test` |
| B20 | test | CREATE `tests/unit/test_conc_escape.c`, `tests/unit/test_conc_loops.c` | B13, B6 | `make -C compiler test` |
| B21 | test | CREATE `tests/unit/test_conc_subst.c` (generic scope substituted, types replaced in every new payload) | B8 | `make -C compiler test` |
| B22 | review | review B1 to B21 against `borrow-checker.md` §10.4, §10.5 and D5, D6 | all | review notes only |

Width: code-1 11, code-2 3, test 7. The unit tests use the SIR and type fixtures of M5 and M3 (`tests/unit/sirfix.h`, `tyfix.h`, assumed). End-to-end `.sc` tests of this stage are in M9g.

### Stage M9c: lowering (pool 6)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| L1 | code-1 | CREATE `src/lower/conc_names.c`: `conc_mangle_*` | M9.0 | `make -C compiler` |
| L2 | code-1 | CREATE `src/lower/conc_types.c`: `conc_emit_task_types` (`Task_R`, `TaskNode_R`), frame struct emission, environment structs | M9.0 | `make -C compiler` |
| L3 | code-1 | CREATE `src/lower/conc_scope.c`: `conc_emit_scope_enter`, `conc_emit_barrier` (D4), `conc_emit_take_err` | M9.0 | `make -C compiler` |
| L4 | code-1 | CREATE `src/lower/conc_task.c`: environment fill, task function with the D7 wrapper, node allocation for `in_loop` sites, `sc_task_start` and the trap on failure | M9.0 | `make -C compiler` |
| L5 | code-1 | CREATE `src/lower/conc_join.c`: `conc_emit_task_op` for join and cancel | M9.0 | `make -C compiler` |
| L6 | code-1 | CREATE `src/lower/conc_select.c`: arm array, `sc_select`, result switch, per-arm status to `Result` | M9.0 | `make -C compiler` |
| L7 | code-1 | CREATE `src/lower/conc_cur.c`: `sleep`, `checkpoint` | M9.0 | `make -C compiler` |
| L8 | code-1 | CREATE `src/lower/conc_status.c`: `conc_emit_status_result` (`SC_OK`, `SC_CANCELLED`, `SC_CLOSED`, `SC_BUSY` mapping) | M9.0 | `make -C compiler` |
| L9 | code-1 | CREATE `src/lower/conc_const.c`: static initializers for the four constant constructors | M9.0 | `make -C compiler` |
| L10 | code-1 | CREATE `src/lower/conc_abi.c`: `conc_emit_abi_ref`, `#include "safec_thread.h"` once per unit, thread capability summary entry | M9.0 | `make -C compiler` |
| L11 | code-1 | CREATE `src/lower/conc_mono.c`: instantiation of scopes in generic functions (calls `conc_sir_subst`, names per instance) | M9.0 | `make -C compiler` |
| L12 | code-1 | CREATE `src/lower/conc_install.c`: `conc_install_lower` (table of emit callbacks by SIR kind) | M9.0 | `make -C compiler` |
| L13 | code-2 | EDIT `src/lower/emit_c.c`: dispatch of the new SIR kinds, includes, the `const` global path calling `conc_emit_const_init` | L1 to L12 | `make -C compiler test` |
| L14 | code-2 | EDIT `src/lower/mono.c`: call the substitution callback for the new kinds | L11 | `make -C compiler test` |
| L15 | test | CREATE `tests/conc/lower/ok_scope_start.sc` + `.c.golden` (scoped_sum shape) and `ok_spawn_join.sc` + golden | L13, L14 | `make -C compiler test` |
| L16 | test | CREATE `tests/conc/lower/ok_select.sc` + golden (all arm kinds), `ok_loop_start.sc` + golden (heap nodes) | L13, L14 | `make -C compiler test` |
| L17 | test | CREATE `tests/conc/lower/ok_start_result.sc` + golden (failure claim), `ok_scope_exit_paths.sc` + golden (`return`, `break`, `?` barrier order) | L13, L14 | `make -C compiler test` |
| L18 | test | CREATE `tests/conc/lower/ok_const_locks.sc` + golden (static initializers, no code before `main`), `ok_generic_scope.sc` + golden | L13, L14 | `make -C compiler test` |
| L19 | test-2 | CREATE `tests/conc/lower/check_c99.sh`, called by `tests/run.sh` on every `lower/*.c.golden`: `cc -std=c99 -Wall -Wextra -pedantic -Werror -fsyntax-only -Iruntime/include -Iruntime/thread/single`, and a `grep` that no `<pthread.h>`, `<threads.h>`, `<stdatomic.h>` appears | L15 to L18 | `make -C compiler test` |
| L20 | review | review L1 to L19 against requirements 22 to 30 | all | review notes only |

Width: code-1 12, code-2 2, test 4, test-2 1. Goldens use stub declarations for `Channel`, `Mutex`, `Atomic` (a test-local `include`), not M9f.

### Stage M9d: runtime `single` (pool 5)

Every function is its own `.c` file (one function per object, requirement 31); a task lists a group of tiny files. Each file starts with `#include "safec_thread.h"` and `#include "single_internal.h"`.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| S1 | scaffold | CREATE `runtime/thread/single/single_internal.h`: `struct sc_ctl { int cancelled; uint64_t deadline; void (*hook)(void*); void *harg; void *slot; struct sc_ctl *parent; struct sc_scope *scope; }`, `struct sc_scope_impl`, `struct sc_task_impl`, `extern struct sc_ctl sc_cur;`, `sc_eff_deadline()` declaration, `_Static_assert` macros against `SC_*_SIZE`; state structs of mutex, rwlock, cond | M9.0 | `make -C compiler` |
| S2 | code-1 | CREATE `scope_enter.c`, `scope_cancel.c`, `scope_exit.c`, `ctl_core.c` (current-task stack, effective deadline, cancel propagation to nested scopes) | S1 | `make -C compiler` |
| S3 | code-1 | CREATE `task_start.c`, `task_join.c`, `task_cancel.c` (all under `runtime/thread/single/`) | S1 | `make -C compiler` |
| S4 | code-1 | CREATE `checkpoint.c`, `sleep_ms.c`, `thread_init.c`, `abi.c` (`const int sc_thread_abi_1 = 1;`) | S1 | `make -C compiler` |
| S5 | code-1 | CREATE `mutex_lock.c`, `mutex_lock_nc.c`, `mutex_trylock.c`, `mutex_unlock.c`, `mutex_destroy.c` | S1 | `make -C compiler` |
| S6 | code-1 | CREATE `rwlock_read.c`, `rwlock_write.c`, `rwlock_read_nc.c`, `rwlock_write_nc.c`, `rwlock_try_read.c`, `rwlock_try_write.c` | S1 | `make -C compiler` |
| S7 | code-1 | CREATE `rwlock_read_unlock.c`, `rwlock_write_unlock.c`, `rwlock_destroy.c`, `cond_destroy.c`, `cond_notify_one.c`, `cond_notify_all.c` | S1 | `make -C compiler` |
| S8 | code-1 | CREATE `cond_wait.c`, `cond_wait_timeout.c` (traps; timeout form blocks for `ms` with a clock) | S1 | `make -C compiler` |
| S9 | code-1 | CREATE `atomic/load.c`, `atomic/store.c`, `atomic/swap.c`, `atomic/cas.c`, `atomic/is_lock_free.c`, `fence.c` (template over `SC_W`, plain loads and stores) | S1 | `make -C compiler` |
| S10 | code-1 | CREATE `atomic/fetch_add.c`, `fetch_sub.c`, `fetch_and.c`, `fetch_or.c`, `fetch_xor.c` | S1 | `make -C compiler` |
| S11 | code-1 | CREATE `chan_new.c`, `chan_free.c`, `chan_close.c`, `chan_try_recv.c` | S1 | `make -C compiler` |
| S12 | code-1 | CREATE `chan_send.c`, `chan_recv.c` (cancellable entry check, deadlock traps) | S1 | `make -C compiler` |
| S13 | code-1 | CREATE `select.c` | S1 | `make -C compiler` |
| S14 | code-1 | CREATE `hook_cancelled.c`, `hook_budget.c`, `hook_on_cancel.c`, `hook_off_cancel.c`, `hook_slot.c`, `hook_slot_dtor.c` | S1 | `make -C compiler` |
| S15 | test | CREATE `tests/rt/single/test_scope_task.c` (start runs child to completion, order, nested scopes, cancel flag, `sc_scope_cancel` reaches nested, `join` status) | S2 to S4 | `make -C compiler test` |
| S16 | test | CREATE `tests/rt/single/test_sync_traps.c` (relock mutex, nested read, `sc_cond_wait`, with `rt_harness.h`), `test_sync_ok.c` (try forms, unlock, destroy of zero storage, `wait_timeout` with clock) | S5 to S8 | `make -C compiler test` |
| S17 | test | CREATE `tests/rt/single/test_atomic.c` (all widths and ops, cas failure writes `*expected`, `is_lock_free` is 1) | S9, S10 | `make -C compiler test` |
| S18 | test | CREATE `tests/rt/single/test_chan_select.c` (ring order, close drain, empty recv trap, full send trap, select arm order, timeout, default, cancelled-only trap) | S11 to S13 | `make -C compiler test` |
| S19 | test | CREATE `tests/rt/single/test_hooks_time.c` (hook registration returns `SC_CANCELLED` when set, slot dtor at task end, `budget_ms`, `sleep` returns cancelled at the deadline) | S14, S4 | `make -C compiler test` |
| S20 | review | review S1 to S19 against `bindings.md` §2.4 and §2.6 | all | review notes only |

Width: scaffold 1, code-1 13, test 5.

### Stage M9e: removed

The `posix` runtime stage moved to M8b (reconcile decision D2): M8b builds `posix` and `c11` against M9.0's ABI-1 header, with its own C test suites and TSan run. M9g tests both bindings end to end.

### Stage M9f: library modules (pool 4)

Files are SafeC under `std/`; each is checked by `safec compile --check` and by emitting C that is syntax-checked as C99. All use `cinclude(safec_thread.h)` for the binding (D11) and mark the unsafe surface (`spec/lib/sync.md` §8). The aggregating files include the parts; whether an included part re-exports through the module is Open question 14.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| Y1 | scaffold | CREATE `std/sync/bind.sc` (`cinclude(safec_thread.h)` aliases, status constants, the `Cancelled` mapping helpers), `std/atomic/bind.sc` | M9.0 | `make -C compiler test` |
| Y2 | code-1 | CREATE `std/atomic.sc`: `Ordering`, `AtomicValue`, `Atomic(T)` (storage by width through `sizeof`), `new`, `load`, `store`, `swap`, `cas`, `fence`, `is_lock_free`, run-time ordering traps, `Zeroable`, `unsafe satisfy Send/Sync` | Y1 | `make -C compiler test` |
| Y3 | code-1 | CREATE `std/atomic/sat.sc`: `AtomicValue` satisfactions for the integer types, `bool` and `c_*` types by `fn @` expansion (Q152) | Y1 | `make -C compiler test` |
| Y4 | code-1 | CREATE `std/atomic/ops_int.sc`: `fetch_add`, `fetch_sub`, `fetch_and`, `fetch_or`, `fetch_xor`, `fetch_min`, `fetch_max` (CAS loops) | Y1 | `make -C compiler test` |
| Y5 | code-1 | CREATE `std/atomic/ops_bool.sc`: `fetch_and`, `fetch_or`, `fetch_xor`, `fetch_not` for `Atomic(bool)` | Y1 | `make -C compiler test` |
| Y6 | code-1 | CREATE `std/sync/mutex.sc`: `Mutex(T)`, `MutexGuard(a,T)` (private `ptr` marker field so the structural rule does not make it `Send`, Open question 13), `new`, `lock`, `try_lock`, `lock_nc`, `into_inner`, `inner_mut`, `unlock`, `Deref`/`DerefMut`/`Drop` satisfactions | Y1 | `make -C compiler test` |
| Y7 | code-1 | CREATE `std/sync/rwlock.sc`: `RwLock(T)`, `ReadGuard`, `WriteGuard`, all methods of `sync.md` §6.2 | Y1 | `make -C compiler test` |
| Y8 | code-1 | CREATE `std/sync/condvar.sc`: `Condvar`, `wait`, `wait_while`, `wait_timeout`, `notify_*`, `Drop` | Y1 | `make -C compiler test` |
| Y9 | code-1 | CREATE `std/sync/channel.sc`: `Channel(T)`, `SendErr`, `RecvErr`, `TryRecvErr`, `new`, `send`, `recv`, `close`, `try_recv`, `capacity`, `Drop` (drain with `sc_chan_try_recv`) | Y1 | `make -C compiler test` |
| Y10 | code-1 | CREATE `std/sync.sc`: aggregator and the `unsafe satisfy Send/Sync` lines of `sync.md` §8 | Y1 | `make -C compiler test` |
| Y11 | test | CREATE `tests/conc/lib/ok_atomic_surface.sc` (every operation of `atomic.md` §6 on `i32`, `u64`, `bool`, `c_int`), `err_atomic_bool_fetch_add.sc` | Y2 to Y5 | `make -C compiler test` |
| Y12 | test | CREATE `tests/conc/lib/ok_sync_surface.sc` (Mutex, RwLock, Condvar, Channel API compile-only), `err_channel_nonsend.sc` (`Channel.new` of a `ptr` type is E505), `err_guard_write_through_read.sc` | Y6 to Y10 | `make -C compiler test` |
| Y13 | test | CREATE `tests/conc/lib/emit_c99.sh` (run by M2's `script` mode, no `run.sh` edit): `--emit-c` of `std/atomic.sc` and `std/sync.sc`, compile as C99 with `-Werror` against the `single` conf header and, when M8b is merged, the `posix` one | Y2 to Y10 | `make -C compiler test` |
| Y14 | test | CREATE `tests/conc/lib/ok_global_locks.sc` (`const HITS`, `const TABLE`, `const CACHE: Mutex(Option(own(Table)))`, `Condvar.new()` in a `const`) | Y2 to Y10, A8 data in M9a | `make -C compiler test` |
| Y15 | review | review Y1 to Y14 against `spec/lib/sync.md`, `spec/lib/atomic.md` | all | review notes only |

Width: scaffold 1, code-1 9, test 4. Y14 depends on stage M9a being merged for the constant-constructor hook; if M9a is not merged, the task is deferred to M9g.

### Stage M9g: integration (pool 6)

Runs after M9a to M9d and M9f are merged, and after M8b (posix) for the `posix` runs. All tests run on the bindings named in a `// bindings:` line (M0's runner contract). Expect two or three fix batches.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| G0 | scaffold | EDIT `book/examples/ch-11/actor_channel.sc`: send `Msg.Add(12)`, `Msg.Add(30)`, `Msg.Stop` into the buffered channel (capacity 8) before `start worker(&ch, &out)`, then `w.join()`; keep the actor shape (worker loops on `select` with a `cancelled` arm); the program exits with 42 on `single` and `posix`; update the chapter text if it describes the old order | none | `safec --check book/examples/ch-11/actor_channel.sc` |
| G1 | test | CREATE `tests/conc/e2e/book.expect`, `tests/conc/e2e/run_book.sh` (run by M2's `script` mode): `scoped_sum.sc` exit 21 and `actor_channel.sc` exit 42, both on `single` and `posix` | G0, M9a to M9f | `make -C compiler test` |
| G2 | test | CREATE `tests/conc/e2e/ok_start_fail.sc`, `ok_spawn_fail.sc`, `ok_start_two_errors.sc` (first failing `start` child wins, scope value `Err(e)`, siblings cancelled, later errors dropped, `spawn` failure only through `join`) | all stages | `make -C compiler test` |
| G3 | test | CREATE `tests/conc/e2e/ok_scope_timeout.sc`, `ok_sleep_cancel.sc`, `ok_checkpoint.sc` (timeout cancels body and children, `sleep` returns `Err(Cancelled)` at the deadline), bindings `single posix` | all stages | `make -C compiler test` |
| G4 | test | CREATE `tests/conc/e2e/ok_scope_exit_order.sc`, `ok_drop_order.sc` (drop log: children locals reverse order, barrier, then scope locals reverse order; `return`, `break`, `continue`, `?` paths) | all stages | `make -C compiler test` |
| G5 | test | CREATE `tests/conc/e2e/ok_nested_scopes.sc`, `ok_cancel_nested.sc` (outer cancel reaches inner scope tasks; scope body is a task) | all stages | `make -C compiler test` |
| G6 | test | CREATE `tests/conc/e2e/ok_loop_start.sc`, `ok_unjoined_value_dropped.sc` (tasks started in a loop, results dropped at the barrier) | all stages | `make -C compiler test` |
| G7 | test | CREATE `tests/conc/e2e/ok_mutex_counter.sc`, `ok_rwlock_policy.sc` (posix only), `ok_lock_nc_cleanup.sc` | all stages | `make -C compiler test` |
| G8 | test | CREATE `tests/conc/e2e/ok_condvar_queue.sc` (posix), `trap_condvar_single.sc` (single, deadlock), `trap_condvar_other_mutex.sc` (posix), `ok_condvar_timeout.sc` (single and posix) | all stages | `make -C compiler test` |
| G9 | test | CREATE `tests/conc/e2e/ok_channel_pipeline.sc`, `ok_select_forms.sc`, `ok_select_timeout.sc`, `trap_single_recv_empty.sc` | all stages | `make -C compiler test` |
| G10 | test | CREATE `tests/conc/e2e/trap_single_mutex_relock.sc`, `trap_single_rw_nested_read.sc`, `trap_task_trap_ends_process.sc` (posix: trap in a child ends the process with the message) | all stages | `make -C compiler test` |
| G11 | test | CREATE `tests/conc/check/err_e304_ptr.sc`, `err_e304_guard.sc`, `err_e304_gc.sc`, `err_e304_result.sc`, `ok_sync_ref.sc` | all stages | `make -C compiler test` |
| G12 | test | CREATE `tests/conc/check/err_two_mut_children.sc` (E001), `ok_disjoint_fields.sc`, `ok_shared_refs.sc`, `ok_borrow_scope_local.sc`, `err_task_escape.sc` | all stages | `make -C compiler test` |
| G13 | test | CREATE `tests/conc/e2e/ok_global_atomic.sc`, `ok_global_mutex_table.sc`, `ok_global_condvar.sc` (static init, check the C has no run-time init) | all stages | `make -C compiler test` |
| G14 | test | CREATE `tests/conc/e2e/ok_abi_ref.sc` plus a driver-level test that links a unit against a binding with another `sc_thread_abi_1` (E406), and `ok_program_init.sc` (`sc_thread_init` runs before `main`) | all stages | `make -C compiler test` |
| G15 | test-2 | CREATE `tests/qrows.d/m9.txt` (waivers only, with reasons); the tests of G1 to G14 carry `// q: Qnnn` tags for Q125, Q132, Q142, Q143, Q144, Q148, Q150, Q162, Q170, Q173, Q182 | G1 to G14 | `make -C compiler qcheck` (reports no unmapped M9 row) |
| G16 | test-2 | CREATE `tests/conc/e2e/tsan.sh`, run by `make -C compiler conc-tsan` (`mk/conc.mk`): the posix e2e tests that use threads under `-fsanitize=thread`, linking M8b's TSan archive | G1 to G14 | `make -C compiler conc-tsan` |
| G17 | review | final review against requirements 1 to 43; list of Open questions for `spec-issues.md` | all | review notes only |

Width: scaffold 1, test 15, test-2 2, plus fix batches decided at run time.

## Open questions

Each goes to `compiler/docs/spec-issues.md`. "Implemented as" is the reading the plan uses.

1. **Environment storage for tasks started in loops.** `bindings.md` §2.4 puts the environment "in the parent's frame", which cannot hold N environments for a site that runs N times. Implemented as: frame storage for non-loop sites, `calloc` nodes for loop sites (D3).
2. **What runs in the parent for `start e`.** The spec does not say whether the operands of `start worker(&ch)` are evaluated before the launch or in the child. Implemented as: all of `e` runs in the child, captures by the closure rules (D1).
3. **`join` result when the scope took the error, and when the task was cancelled.** §2 says `join` gives `Err(Cancelled)` "when the task was cancelled before producing its value". With one thread per task and `sc_task_start` always running the function, such a state does not exist. Implemented as: `Err(Cancelled)` when the joiner is cancelled while waiting, and for a failed `start` child whose `E` was moved to the scope (D7); a cancelled child that returns normally gives `Ok(its value)`.
4. **`actor_channel.sc` on `single`.** Requirement 26 and the milestone pass condition say ch-11 runs on `single`; `bindings.md` §2.6 item 3 says tasks that must run at the same time trap. The worker waits on an empty channel at `start`. **Resolved (user):** the example is changed so it runs on `single` (task G0: messages are sent before `start`); it exits with 42 on both bindings.
5. **Duplicate `timeout`/`cancelled`/`default` arms.** §5.5 says "at most one" but E316 names only a missing `cancelled` and a bad operation. Implemented as: reported as E316 with a distinct message.
6. **`start`/`spawn` outside a scope has no error code** in `language.md` §15.2. Provisional code 399 (`CONC_E_NO_SCOPE`).
7. **Type of the `select` arm result.** §5.5 says `Result(Job, RecvErr)` with "Cancelled excluded", but `RecvErr` has a `Cancelled` variant. Implemented as: the type is `Result(T, RecvErr)` with ordinary exhaustiveness, so `Err(RecvErr.Cancelled)` or `Err(_)` must be covered (`actor_channel.sc` uses `Err(_)`).
8. **`SC_ATOMICn_INIT(v)` with a bytes-first union.** `bindings.md` §2.2 declares the storage as `union { unsigned char bytes[N]; sc_max_align_t align; }`, in which a C99 initializer cannot hold the integer `v`. Implemented as: the atomic unions get a first member `uintN_t v`.
9. **`sc_scope_enter(s, deadline_ms)`:** relative or absolute, and `0` means no timeout while `timeout(0)` means poll (Q173). Implemented as: relative to the call; the lowering passes 1 for `timeout(0)`.
10. **Timeout and hooks.** §4 says a timeout fires the hooks of every task of the scope; D9 makes deadlines lazy, so hooks do not fire at expiry (the OS binding sees the deadline through `sc_task_budget_ms`, which it already polls). Needs confirmation.
11. **Does `t.join()` end the child's loans?** §4 says all children are joined at scope exit "so no child borrow of lifetime `s` remains live"; an explicit earlier join is not mentioned. Implemented as: loans last until the barrier.
12. **Deadlock trap message and position.** `bindings.md` §2.6 says "the deadlock message" without text, and the binding has no source position. Implemented as: `deadlock: OP would block forever (single thread binding)` through `sc_platform_trap`, without file:line.
13. **How a library type opts out of the structural `Send`/`Sync` rule.** The table of §3 lists `MutexGuard`, `RefCell` guards, `JmpBuf` as not `Send`, but a struct holding `ref(a, Mutex(T))` is structurally `Send`. Implemented as: a private `ptr(u8)` marker field in guards (a `ptr` is neither `Send` nor `Sync`); `unsafe satisfy Sync` for guards is written where the table says "when T: Sync".
14. **Module parts and `pub` re-export.** `std/sync.sc` and `std/atomic.sc` are split into parts for parallel work; whether an `include` inside a module makes the part's `pub` items part of that module is not stated in `modules-and-tooling.md` §3. If not, the parts are concatenated by a generated step.
15. **`unused_scope_result` and codeless lints.** Resolved: M0b provides `diag_lint` and the lint table.
16. **Ownership of `runtime/thread/{single,posix}` between M6, M8 and M9.** The parent plan assigns the `single` thread binding to M6, the `posix` thread binding to M8 and "`runtime/thread/`" to M9. **Resolved (reconcile D2):** M6r1 writes the initial header and a minimal `single`; M9.0 completes the header to ABI-1 and M9d replaces `single`; M8b owns `posix` and `c11`.
17. **`cinclude` of `safec_thread.h`.** The plan relies on M2 translating the storage unions and the `sc_task_fn` function pointer type; the fallback is opaque C types known to the compiler (D11).
18. **`c11` thread binding.** Resolved: M8b owns it.
19. **`Error` satisfactions of `RecvErr`, `SendErr(T)`, `TryRecvErr`** (`spec/lib/sync.md` §4) wait for `std/error`; no milestone owns that module before M10.
20. **The `// exit:`, `// bindings:` and `// trap:` test directives** Resolved: they are part of M0's runner contract; M9 adds no directive.
21. **`Task(s, R)` is "not `Send`" but a `Task` handle is `Sync` when `R: Sync`** (§3 table): a shared `ref(s, Task)` is only useful for `cancel()`; the plan implements the table as written.
