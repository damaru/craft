# PRD: M9, structured concurrency for `safec` (`scope`/`start`/`spawn`/`select`, `Task`, cancellation, locks, the `single` thread binding, `std/atomic` and `std/sync`)

Status: draft (reviews R3, R4, R5 applied; decisions R2-9, R3-10, R5-2, R5-4, R5-9, R5-10, R5-12)
Workspace: existing (`compiler/`, C11)
Parent: `docs/plans/safec-compiler.md` (milestone M9; requirement 26; pipeline, SIR, key data structures)
Depends on: `compiler-m0-scaffold.md` (build layout, runner, lint table), `compiler-m1-front-end.md` (`scope`/`start`/`spawn`/`select` nodes, duration literals), `compiler-m2-resolve-modules-ct.md` (HIR with `HX_OTHER` for these forms, `HirCapture`, `SemaPlugin`, `cinclude`), `compiler-m3-core-types.md` (typer registration, closures, exhaustiveness), `compiler-m4-generics-requirements.md` (prelude `Task`, `Cancelled`, `AtomicValue`, `sleep`, `checkpoint`), `compiler-m5-sir-borrowck.md` (intrinsic rows `IN_*`, `bld_register_ext`, `bld_scope_pre_exit`, regions, E304), `compiler-m6-emit-build.md` (`intrin_register_emit`, allocation helper, minimal `single`, `sc_rt_archive`, `sc_trap_deadlock`), `compiler-m8-link-bindings.md` (`posix` and `c11` bindings, capability summaries, link)
Related: `spec/concurrency.md` (all), `spec/bindings.md` §1, §2 (thread binding), §3.4 (cancellation points), §6 (platform hooks), `spec/lib/sync.md`, `spec/lib/atomic.md`, `spec/lib/time.md`, `spec/language.md` Annex A rows Q61, Q62, Q86, Q112, Q125, Q126, Q132, Q142, Q143, Q144, Q148, Q150, Q155, Q162, Q170, Q173, Q175, Q176, Q182; `spec/borrow-checker.md` §10.4, §10.5, §10.11; `book/examples/ch-11/`

## Problem

After M8 the compiler can build and link multi-unit programs, but it does not know concurrency:

- `scope`, `start`, `spawn`, `select`, `scope timeout(d)` are parsed (M1) and kept by M2 as `HX_OTHER` nodes with resolved children, but nothing types them, builds SIR for them or lowers them (`spec/concurrency.md` §2 to §4). M5 already reserves the intrinsic rows they lower to (`IN_SCOPE_*`, `IN_TASK_*`, `IN_SLEEP`, `IN_CHECKPOINT`) and gives those rows their region, liveness, fact and `Send`/`Sync` meaning; nothing produces them yet.
- The `single` thread binding has only M6r1's minimal subset (`sc_thread_init`, the ABI object, six cancellation hooks): no scopes, tasks, locks, condition variables, atomics, channels, `sc_select`, and no deadlock trap.
- `book/examples/ch-11/scoped_sum.sc` and `actor_channel.sc` need `std/atomic.sc` and `std/sync.sc`, which exist only as specs. They are the surface of the thread binding; decision R5-4 makes them the first two library modules and places them here.

## Goal

`safec` compiles and runs programs that use `scope`, `start`, `spawn`, `select`, `Task.join/cancel`, `sleep`, `checkpoint`, `scope timeout(d)`, `Mutex`, `RwLock`, `Condvar`, `Channel` and `Atomic`, on the `single` binding (M9d) and the `posix` binding (M8b), with the semantics of `spec/concurrency.md` §2 to §6 and `spec/bindings.md` §2. `book/examples/ch-11` runs on both bindings (`actor_channel.sc` is rewritten by G0 to run on `single`, user decision D4).

## Non-goals

- The `posix` and `c11` thread bindings: M8b builds both against M9.0's ABI-1 header (reconcile decision D2). M9 tests `posix` end to end in M9g.
- The interpreter's cooperative scheduler (`spec/bindings.md` §2.5): M10.
- Readiness arms of `select` and OS-handle cancellation (`spec/concurrency.md` §5.5 "Waiting for an OS handle", `spec/bindings.md` §3.4): the OS binding (M6, M8) only consumes the hooks.
- `Rc`/`Arc`, `Cell`/`RefCell`, `std/time`, `std/error`. The `Error` satisfactions of `RecvErr`, `SendErr`, `TryRecvErr` wait for `std/error` (Open question 19).
- Optimisation of channels and locks.
- GC thread registration: M8b's `posix`/`c11` bindings call M6's `safec_gc.h` functions (`sc_gc_thread_register`/`unregister`); the `single` binding has one thread and calls nothing.
- The "emit C11 atomics inline" option (`spec/concurrency.md` §1).
- New SIR kinds, new passes or hook protocols in M5 (decision R5-2): every construct is an intrinsic call of M5's `intrin.def`.

## Requirements

Numbered, each checkable by a test or a command. "Row" means an Annex A row of `spec/language.md`.

### Typing (stage M9a)

1. `start e` or `spawn e` outside any `scope` block (also inside a closure body or nested function that is itself outside a scope) is a compile-time error with the provisional code 399 (decision R5-12; Open question 6).
2. A `scope [timeout(d)] block` is an expression. Without `Result`-typed `start` children it has the body's type `V` (`void` for no tail value); with at least one, it has type `Result(V, E)` (`concurrency.md` §2 "Value of a scope", Q125).
3. `start` children of one scope with different `Result` error types are E317, naming the children. Nested scopes are independent.
4. `d` in `scope timeout(d)` has type `u64`; a duration literal (`250ms`, `5s`) is a `u64` of milliseconds (M2 `HirLit.u.dur_ms`; `concurrency.md` §2, Q112). A `Duration` where `u64` is expected is E300 (M3; M9 adds a test).
5. `start e`/`spawn e` has type `Task(s, R)` (M4's prelude type `Task(s: lifetime, R: type)`), where `s` is the region of the innermost scope and `R` the type of `e` as written. `Task(s, R)` is opaque, not `Copy`, not `Send`, `Sync` when `R: Sync`, on the interior-mutability list (Q162, Q142). `Cancelled` is a `Copy`, `Zeroable`, `Send`, `Sync`, `PartialEq`/`Eq` unit struct (Q142; declared by M4 P01).
6. `t.join()` has type `Result(R, Cancelled)` with no flattening and consumes the handle (a second use is E002); `t.cancel()` takes `ref(Task(s, R))` and leaves the handle joinable; `Task.join(t)` and `t.join()` are the same. `join`, `cancel`, `sleep` and `checkpoint` are prelude intrinsic declarations (M4 P01/P03) that M5 maps to `IN_TASK_JOIN`, `IN_TASK_CANCEL`, `IN_SLEEP`, `IN_CHECKPOINT` with `intrin_by_name`; M9 tests their typing.
7. `sleep(dur)` and `checkpoint()` have type `Result(void, Cancelled)`; `Ok()` constructs the `void` payload (Q126). A user item named `sleep`, `checkpoint`, `Task` or `Cancelled` is E209 (Q86, Q142; the rule is M2's, M9 adds tests).
8. Without the capability `SC_HAS_CLOCK` (`target_cap(cfg, "HAS_CLOCK")`), `sleep`, `scope timeout(...)` and a timed `select` arm are E200 at the use, naming the capability; everything else stays available (`concurrency.md` §2, `bindings.md` §2.1, Q142).
9. `select` is recognised only where an expression or statement starts and `select` is followed by `{` (Q125; parsed by M1). An arm is `[pattern =] op => block` with `op` one of `recv()` or `send(v)` called on an expression of type `ref(_, Channel(T))`, `timeout(d)` with `d: u64`, `cancelled`, `default`. A `select` with no `default` arm and no `cancelled` arm is E316; so is an arm with another operation (`language.md` §15.2). A second `timeout`, `cancelled` or `default` arm is E316 with its own message (decision R5-12; Open question 5).
10. In a `recv` arm the pattern binds a `Result(T, RecvErr)`; in a `send` arm a `Result(void, SendErr(T))`. Exhaustiveness is ordinary (Open question 7). `select` is an expression when every arm block has a tail value of one type, otherwise it has type `void`.
11. A constant memory ordering that breaks the C11 rules for `Atomic(T).load`, `store`, `cas` is E318 (`concurrency.md` §5.3, Q125, Q162). The check runs on SIR (M9b, a pass registered with M5's `check_register_pass`), so M3's `method.c` is not edited.
12. `Atomic.new`, `Mutex.new`, `RwLock.new` (with a constant argument) and `Condvar.new()` are accepted as constant expressions for a top-level `const`; no other function and not `Channel.new` is (`concurrency.md` §5.6). The predicate is registered with M3's `tc_set_const_ctor` (requested from M3, see "Consumes").
13. A scope of type `Result(V, E)` whose value is discarded produces the lint `unused_scope_result` (M0's lint table row, default `warn`; `modules-and-tooling.md` §3).
14. The four AST forms reach the typer as M2 `HX_OTHER` nodes. M9 registers a lifting function per AST kind with M3's `tc_register_other` (requested from M3) that turns the node into an M9 extension kind (`HK_CONC_SCOPE`, `HK_CONC_TASK`, `HK_CONC_SELECT`, all in M9's range `HK_EXT_BASE + 0..15`) with its payload in `HirExpr.ext`, then types it through `tc_register_ext`. Neither `hir.h`, `hir_build_expr.c`, `check_expr.c` nor `method.c` is edited.

### SIR and checks (stage M9b)

15. The SIR of the new forms uses only M5's closed kinds and intrinsic calls: `IN_SCOPE_ENTER` (scope token), `IN_TASK_START` (token, child closure, captures as `REF` temps), `IN_SCOPE_BARRIER`, `IN_SCOPE_TAKE_ERR`, `IN_TASK_JOIN`, `IN_TASK_CANCEL`, `IN_SLEEP`, `IN_CHECKPOINT`, and `IN_SELECT` (arm-array call whose result index feeds a `TM_SWITCH`; the row is added to M5's `intrin.def`, see "Consumes"). The builders are registered with `bld_register_ext` for the three kinds plus the internal kind `HK_CONC_BARRIER`. `--dump-sir` prints them with M5's generic call printer.
16. **Barrier before defers and drops.** On every exit edge of a `scope` body (fall-through, `return`, `?`, `break`, `continue`, a labelled jump, a failure or timeout) the barrier runs, then the scope body's own `defer` blocks, then the locals declared inside the scope are dropped in reverse declaration order (`concurrency.md` §4 steps 1 to 3). The barrier is registered with `bld_scope_pre_exit(Bld*, const HirExpr*)` as a synthetic `HK_CONC_BARRIER` node; M5 runs pre-exit calls, then defers, then local drops. The defer position is a reading the spec does not state (Open question 22; G20 tests it). Traps and `diverges` calls run no barrier (`concurrency.md` §6, Q133, Q149).
17. Borrows captured by a child are live from the `start`/`spawn` until the scope's barrier, on every path, also when the task was joined earlier (Open question 11), also for tasks started in a loop. Two children holding `mut(s, T)` to the same place, or one `mut` and one `ref`, are E001; disjoint fields are accepted; many `ref(s, T)` are accepted (`concurrency.md` §3, `borrow-checker.md` §10.4). This is M5's meaning of `IN_SCOPE_ENTER`, `IN_TASK_START` and `IN_SCOPE_BARRIER`; M9 builds the calls and tests the result end to end (G12).
18. A local declared inside the scope body may be borrowed by a child; it is dropped after the barrier.
19. `Task(s, R)` cannot escape its scope: returning it, storing it in an outer place, or moving it out of the scope is E017 (M5's error for a borrow of a body-local region that reaches a longer-lived place), because `Task(s, R)` carries the scope region.
20. At `start`/`spawn` every moved-in value is `Send`, every captured borrow has a `Send` type, and `R` is `Send`; a violation is E304 (`concurrency.md` §3). The check is M5's at `IN_TASK_START`; M9 adds the end-to-end tests (G11) and adds no check of its own.
21. A `start`/`spawn` `mut` capture creates an ordinary `Mut` loan (`REF` temp moved into the task), so M5's facts contain an `FEV_MUT_LOAN` and M7's C.3a rule 2 sees it (M7 e53; G18 removes its `xfail`).

### Lowering (stage M9c)

22. Generated C for a program using concurrency includes only `safec_thread.h` (never `<threads.h>`, `<stdatomic.h>`, `<pthread.h>`) and compiles with `-std=c99 -Wall -Wextra -pedantic -Werror` on GCC and Clang (`concurrency.md` §1, `language.md` §0.3, Q61, Q62). Every C compile of such a unit passes `-I runtime/thread/<binding>` for `safec_thread_conf.h` (D13).
23. A program that uses any concurrency intrinsic links the selected thread binding: M8g's capability summary classifies `IN_*` intrinsic calls as thread use (`summary_set_intrin_fn`), and M6's `sc_program_init` references `sc_thread_abi_1`, so a binding of another ABI fails to link (E406; `bindings.md` §1.2, §2.1).
24. `IN_SCOPE_ENTER` lowers to `sc_scope_enter(&f->sc, d)`; `IN_SCOPE_BARRIER` to `sc_scope_exit(&f->sc)` followed by the cleanup of D4. `timeout(0)` is passed as 1 (Open question 9); `now + d` saturates, so a large `d` (up to `u64::MAX`) is a deadline at the end of time, not a wrapped one (Q173).
25. `IN_TASK_START` lowers to a per-site environment type, a task function of type `sc_task_fn`, and a call to `sc_task_start`; a non-`SC_OK` status is a trap (`bindings.md` §2.4 "Resource failure"). A site inside a CFG cycle allocates its node and environment with M6's allocation helper (`intrin_alloc.c`, trap on failure), never bare `calloc` (D3).
26. A `start` child whose type is `Result(T, E)` lowers its wrapper so that the first child to fail claims the scope error with `sc_atomic32_cas` on the scope frame, stores the `E` value, and calls `sc_scope_cancel`; later failures drop their `E` (`concurrency.md` §2).
27. `IN_TASK_JOIN` lowers to `sc_task_join` and maps `SC_OK` to `Ok(result)` and `SC_CANCELLED` to `Err(Cancelled)`; `IN_TASK_CANCEL` to `sc_task_cancel`; `IN_SLEEP`, `IN_CHECKPOINT` to `sc_sleep_ms`, `sc_checkpoint` with the same mapping (`bindings.md` §2.3, §2.4).
28. `IN_SELECT` lowers to an array of `sc_select_arm`, one `sc_select` call, and the `switch` M5 built on its result (arm index, `SC_SELECT_TIMEOUT`, `SC_SELECT_CANCELLED`, `SC_SELECT_DEFAULT`); values of `send` arms that did not run are dropped at the end of the select in reverse arm order (`concurrency.md` §5.5).
29. A top-level `const` of `Atomic(T)`, `Mutex(T)`, `RwLock(T)` or `Condvar` initialised by a constant constructor lowers to a C99 static initializer using `SC_ATOMICn_INIT(v)`, `SC_MUTEX_INIT`, `SC_RWLOCK_INIT`, `SC_COND_INIT`; no code runs before `main`; the object is a non-const C static; no destroy function ever runs for it (`concurrency.md` §5.6, Q143). The initializer callback is registered with M6's `lower_register_const_init` (requested from M6).
30. Generic functions that contain scopes need nothing extra: M6's monomorphiser substitutes types in the intrinsic calls like any other call, and the M9 emit callbacks read types through `mono_ty`.

### Runtime (stage M9d; `posix` and `c11` are M8b's)

31. The `single` binding implements every function and macro of `bindings.md` §2.2 to §2.4 as C99-callable code, one function per object file (`bindings.md` §1.6, Q172), against `runtime/include/safec_thread.h` (created by M6r1 r03, completed to ABI-1 by M9.0) and `runtime/thread/single/safec_thread_conf.h`. The functions M6r1 already wrote (`sc_thread_init.c`, `sc_thread_abi.c`, the six `sc_task_*` hook files) are edited in place, never duplicated under another name.
32. All-zero storage is the initial state of every storage type; `SC_*_INIT` macros are constant initializers; destroy functions accept never-used storage (`bindings.md` §2.2). The atomic storage unions have a first member `uintN_t v` so `SC_ATOMICn_INIT(v)` can hold the integer (decision R5-9; `bindings.md` §2.2 is amended).
33. Status codes and ordering constants are as `bindings.md` §2.3.
34. **Cancellation.** After the flag of a task is set (by `sc_task_cancel`, `sc_scope_cancel`, a deadline, or a `start` failure through the wrapper), every later cancellable operation of that task returns its cancelled result without blocking, also when the lock is free or the channel ready (`spec/lib/sync.md` §5); non-cancellable operations (`_nc`, `try_*`, atomics, `close`, `sc_scope_exit`) never do.
35. **Hooks (Q144).** `sc_task_cancelled`, `sc_task_budget_ms`, `sc_task_on_cancel` (one-shot, called once from the thread that sets the flag, returns `SC_CANCELLED` without registering when the flag is already set), `sc_task_off_cancel` (waits for a running hook), `sc_task_slot`, `sc_task_slot_dtor` behave as `bindings.md` §2.4; the scope body counts as a task; `sc_scope_cancel` and a sibling failure reach tasks of nested scopes. **Deadlines are lazy** (decision R5-10): an expired deadline is seen by `sc_task_cancelled`, every wait and `sc_task_budget_ms`, but it does not fire the hooks at expiry; the spec text is amended, and M8b's `posix` tests assert the same behaviour.
36. **`single`.** `sc_task_start` runs the child to completion before returning. A blocking operation that no other task can satisfy traps through M6's `sc_trap_deadlock(op)`: `lock` and `_nc` forms on a held mutex, a nested `read` or `write` on a held `RwLock`, `sc_cond_wait`, `recv` on an empty open channel, `send` on a full channel (or an unbuffered one with no receiver), and a `select` with no ready arm and no `default` that has neither a `timeout` nor a scope deadline. The last two go beyond `bindings.md` §2.6 item 3; `docs/concurrency.md` states the rule (one rule: "no other task can ever make it ready") and S18 tests the empty-queue case. `sc_cond_wait_timeout` and a timed `sc_select` block for the time (with `SC_HAS_CLOCK`) and return `SC_TIMEOUT` / `SC_SELECT_TIMEOUT`; `sleep` returns cancelled early when the scope deadline passes.
37. **`posix` (built by M8b, tested end to end in M9g).** Tasks run on their own OS threads; `RwLock` has writer preference and non-reentrant reads (Q182); a `Condvar` binds to the first mutex it waits with and traps on a different one; condition waits and `Mutex.lock` return `SC_CANCELLED` when the task is cancelled while waiting; `sc_cond_wait` always returns with the mutex held again.
38. The `single` binding passes its C tests (`tests/runtime/test_single_*.c`) under `-fsanitize=address,undefined` with `make -C compiler test-rt`. The `posix` C suite and its TSan run are M8b's; M9g runs the threaded `.sc` end-to-end tests under TSan (G16).

### Library modules and conformance (stages M9f and M9g)

39. `compiler/std/atomic.sc` and `compiler/std/sync.sc` implement `spec/lib/atomic.md` and `spec/lib/sync.md` over the binding (Atomic, Ordering, fence, `is_lock_free`, `fetch_*` including `fetch_min`/`fetch_max`; Mutex, RwLock, Condvar, Channel, guards with `Deref`/`DerefMut`/`Drop`, `_nc` twins, `try_*`, `unsafe satisfy Send/Sync` lines), except the `Error` satisfactions. They are the first two modules of the standard library (decision R5-4), scoped to the compiler-tied surface. `Atomic(bool).fetch_add` does not exist. `Channel.new` of a non-`Send` `T` is E505. `MutexGuard(a, T)` carries a private `ptr(u8)` marker (not `Send`) and the explicit line `unsafe satisfy(a, T) Sync(MutexGuard(a, T)) where Sync(T)`.
40. **ch-11.** `book/examples/ch-11/scoped_sum.sc` exits with 21 on `single` and on `posix`. `actor_channel.sc` is rewritten (G0, user decision D4) so the three messages are sent into the buffered channel before `start`; it exits with 42 on `single` and `posix`.
41. A test names each of the rows Q61, Q62, Q125, Q132, Q142, Q143, Q144, Q148, Q150, Q162, Q170, Q173, Q182 through a `// q: Qnnn` tag; `tests/qrows.d/m9.txt` lists them as `Qn due M9` (plus `Qn n/a` waivers with reasons), and the gate is `make -C compiler qcheck STRICT=1 DUE=M9`.
42. A trap inside a task ends the process with the trap message; nothing catches it (`concurrency.md` §6).
43. A deterministic-drop test shows: on cancel and on finish, a task's locals drop in reverse declaration order before the scope's barrier completes (`concurrency.md` §4 "Deterministic drops").
44. `start e` evaluates all of `e`, its arguments included, in the child (D1). This reading is logged prominently in `docs/concurrency.md` and `spec-issues.md` (Open question 2), and G20 has a test that shows the order (`start f(next_id())`).

## Design / Approach

### Where M9 plugs into the pipeline

```
AST (M1: scope/start/spawn/select nodes)
  -> HIR (M2: HX_OTHER with resolved children)
  -> typer (M3) --tc_register_other--> M9 lift: HK_CONC_SCOPE / HK_CONC_TASK / HK_CONC_SELECT (ext payload)
                --tc_register_ext-->  M9 typing
  -> SIR (M5) --bld_register_ext--> M9 builders: IN_* intrinsic calls, bld_scope_pre_exit(HK_CONC_BARRIER)
  -> borrow check (M5: regions, E001, E017, E304 from the IN_* flags) + M9 pass conc_atomic (E318, check_register_pass)
  -> mono (M6, generic) -> C emit (M6) --intrin_register_emit--> M9 emit callbacks -> safec_thread.h calls
  -> link (M8): capability = thread, archive libsc_thread_<binding>.a, sc_thread_init, sc_thread_abi_1
```

M9 adds no pass, no SIR kind and no edit of another milestone's source file. Every connection is a registration call (decision R2-9). One SemaPlugin, `conc_plugin` (`src/sema/conc_plugin.c`), named by one `pipeline.c` Stage row `conc`, calls three registration functions at session init: `conc_sema_register` (M9a), `conc_sir_register` (M9b) and `conc_lower_register` (M9c). M9.0 writes them as empty stubs in three separate files, and each stage replaces its own stub, so the stages merge in any order.

### Decisions

- **D1. `start e` is a closure body run on a new task.** `start e`/`spawn e` is typed as the zero-argument closure `() -> typeof(e)` called on a child task, with M3's capture analysis (M2 `HirCapture`, modes `CAP_*`). All of `e`, arguments included, runs in the child (Open question 2, requirement 44).
- **D2. Scope frame.** Each `scope` site gets a C struct in the enclosing function's frame: `struct F_scopeN { sc_scope_t sc; sc_atomic32_t failed; E err; <per non-loop site: struct TaskNode_R node; struct Env_k env;> TaskNode_any *heap_list; }`. `failed` and `err` exist only when some `start` child has a `Result` type. The frame is zero-initialised.
- **D3. Task nodes and handles.** `Task(s, R)` lowers to `struct Task_R { struct TaskNode_R *n; }` and `struct TaskNode_R { sc_task_t t; R result; unsigned char done, taken, heap; struct TaskNode_R *next; }`. A site outside any CFG cycle keeps its node and environment in the scope frame. A site inside a cycle (computed in lowering by `conc_site_in_loop`, an SCC over the `SirBody`) allocates node plus environment with M6's allocation helper (trap on failure), links the node into `heap_list`, and the barrier cleanup frees it (Open question 1).
- **D4. Barrier cleanup.** `IN_SCOPE_BARRIER` lowers to `sc_scope_exit(&f->sc)`; then for each site in reverse start order: if `done && !taken`, drop `R`; free heap nodes; then, on a non-value exit (`return`, `break`, `?`), drop an unclaimed scope error. Only then do the scope's defers and local drops run (requirement 16).
- **D5. Barrier ordering in SIR.** The scope body is built as an M5 drop scope whose pre-exit list holds a synthetic `HK_CONC_BARRIER` node (`bld_scope_pre_exit`); its registered builder emits the `IN_SCOPE_BARRIER` call with the scope token and the task handles, and on a value exit `IN_SCOPE_TAKE_ERR`. M5 orders pre-exit, defers, drops.
- **D6. Liveness of captured borrows** is M5's (`IN_TASK_START` captures must contain the scope region; `IN_SCOPE_BARRIER` uses every handle). M9 only builds the calls.
- **D7. Failure claim.** The wrapper of a `start` child of type `Result(T, E)`: on `Err(e)`: `uint32_t z = 0; if (sc_atomic32_cas(&f->failed, &z, 1, SC_ACQ_REL, SC_ACQUIRE)) { f->err = e; sc_scope_cancel(&f->sc); } else drop(e);` and the node is marked `taken`, so `join` on it returns `Err(Cancelled)` (Open question 3). `f->err` is read only after `sc_scope_exit`.
- **D8. `posix` and `c11` are M8b's** (reconcile decision D2), built against M9.0's ABI-1 header over M8's own `runtime/thread/common/{tcb.h,impl.h,prim.h}` and their `.c` files. M9 owns only `runtime/thread/common/{sc_ring.h,sc_util.h,ring.c,util.c}`, which only the `single` archive lists.
- **D9. Deadlines are lazy** (decision R5-10). `sc_scope_enter(s, ms)` stores a deadline relative to the call (Open question 9). `sc_task_cancelled()` and every wait compare against the effective deadline (earliest of the scope and its enclosing scopes); waits are timed by the remaining budget. No timer thread; hooks do not fire on expiry; the OS binding sees the deadline through `sc_task_budget_ms()` (`bindings.md` §3.4 step 4).
- **D10. `single` binding.** One global current-task control block stack, no threads. `sc_task_start` pushes a child control block, calls `fn(env)`, pops it, marks the task done. Every wait that cannot succeed traps with `sc_trap_deadlock(op)` (M6 r12; message `deadlock: <op> would block forever (single thread binding)`, Open question 12). `SC_HAS_CLOCK` is 1 on the Linux host build (`clock_gettime`, `nanosleep` in `common/util.c`), 0 for the freestanding preset.
- **D11. Library modules.** `std/atomic.sc` and `std/sync.sc` bind through `cinclude(safec_thread.h)` (M2 translates the storage unions and declarations; the library wraps them in `unsafe`). Fallback if `cinclude` cannot translate the unions: compiler-known opaque C types with sizes from the selected conf header (Open question 17).
- **D12. Atomic ordering errors.** E318 is the SIR pass `conc_atomic` (`src/check/conc_atomic_pass.c`, `check_register_pass("conc_atomic", ..., CP_AFTER_ELAB)`): it looks at calls of `std/atomic`'s `Atomic.load`/`store`/`cas` (by unit-qualified name) whose ordering operands are constants. A non-constant ordering that breaks the rule traps in the library.
- **D13. Storage sizes.** `sc_max_align_t` contains `long double`, so every storage union, the atomic ones included, is 16 bytes and 16-aligned on x86-64 (the `bytes[]` arrays are smaller). The conf header gives `SC_ATOMICn_SIZE` = n/8; layout checks (Q146) use `sizeof` of the union.

### Staged delivery and parallelism

```
 M9.0 runtime contracts (header ABI-1, conf header, mk fragments, ring/util)   needs M0a, M0b, M6r1
   |                                         \
   |                                          +--> M8b posix + c11 bindings (M8)
   +--> M9d runtime `single`             (needs M9.0)
   +--> M9a typing (+ conc.h, plugin)    (needs M9.0, M3e, M4d)
   +--> M9b SIR + E318 (+ conc_sir/chk)  (needs M9.0, M9a, M5e)   --+
   +--> M9c lowering (+ conc.h, hdrtest) (needs M9.0, M9a, M9b, M6c2) +--> M9g integration: ch-11, e2e, traps, errors, Q rows
   +--> M9f std/atomic.sc, std/sync.sc   (needs M9.0, M2g, M3e, M4d, M6c2)  (needs M8b, M8h; G18 needs M7e)
```

M9a, M9b, M9c, M9d and M9f touch disjoint files after M9.0 and can run at the same time once their prerequisites are merged. M9b and M9c test with hand-built fixtures (`sirfix.h`, `tyfix.h`); end-to-end `.sc` tests are in M9g.

## Interfaces

### Owned: `runtime/include/safec_thread.h` (M6r1 r03 creates it; M9.0 Z1 completes it to ABI-1; M8b builds `posix` and `c11` against it)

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
typedef union { uint8_t v;  unsigned char bytes[SC_ATOMIC8_SIZE];  sc_max_align_t align; } sc_atomic8_t;   /* first member v: decision R5-9 */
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
void sc_scope_enter(sc_scope_t *s, uint64_t deadline_ms);      /* relative to the call; 0 = no deadline */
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

The conf header is the one exception to "includes only `<stddef.h>`/`<stdint.h>`" (`bindings.md` §1.1): it holds only macros, and M6's `tests/runtime/hdrcheck.sh` checks it as a binding conf header. Sizes for `single` (Z2): scope 160, task 128, mutex 32, rwlock 48, cond 32, `SC_ATOMICn_SIZE` n/8 (union size 16, D13); each implementation file guards its state with `_Static_assert(sizeof(struct impl) <= SC_X_SIZE)`.

### Owned: `runtime/thread/common/sc_ring.h`, `sc_util.h` (M9.0; listed only by the `single` archive; M8's `tcb.h`, `impl.h`, `prim.h` live beside them and are not M9's)

```c
typedef struct sc_ring { unsigned char *buf; size_t esz, cap, head, count; } sc_ring;      /* cap 0: no storage */
int    sc_ring_init(sc_ring *r, size_t esz, size_t eal, size_t cap);                         /* SC_OK / SC_NOMEM */
int    sc_ring_push(sc_ring *r, const void *e);   int sc_ring_pop(sc_ring *r, void *out);     /* SC_OK / SC_BUSY (full or empty) */
size_t sc_ring_count(const sc_ring *r);           void sc_ring_free(sc_ring *r);

uint64_t sc_now_ms(void);                       /* monotonic; 0 when SC_HAS_CLOCK is 0 */
uint64_t sc_deadline_add(uint64_t now, uint64_t d);   /* saturating, requirement 24 */
void     sc_sleep_real_ms(uint64_t ms);         /* uninterruptible sleep, used by `single` */
void     sc_thread_misuse(const char *what);    /* "thread binding misuse: <what>" via sc_platform_trap */
```

### Owned: `src/sema/conc.h` (M9a; payloads in `HirExpr.ext`)

```c
#include "sema/hir.h"
#include "sema/typer.h"
enum { HK_CONC_SCOPE = HK_EXT_BASE + 0, HK_CONC_TASK, HK_CONC_SELECT, HK_CONC_BARRIER };  /* M9 range: HK_EXT_BASE + 0..15 */
typedef enum { SEL_RECV, SEL_SEND, SEL_TIMEOUT, SEL_CANCELLED, SEL_DEFAULT } SelKind;
typedef struct ConcScope ConcScope;
typedef struct ConcTask {
    HirExpr *expr;                  /* the child expression, D1 */
    bool is_start, fails;           /* start/spawn; start child of type Result(T, E) */
    const Type *res_ty, *handle_ty; /* R; Task(s, R) */
    HirCapture *caps; uint32_t ncaps;   /* M2's HirCapture {var, mode CAP_*} */
    ConcScope *scope; uint32_t site;    /* site index in the scope, source order */
} ConcTask;
struct ConcScope {
    HirExpr *body, *timeout;            /* timeout: u64 expression or NULL */
    const Type *value_ty, *err_ty, *result_ty;
    Sym region;                         /* lifetime s */
    ConcTask **tasks; uint32_t ntasks;
    ConcScope *outer;
};
typedef struct ConcArm { SelKind kind; HirExpr *chan, *val; HirPat *pat; HirExpr *body; const Type *elem, *res_ty; } ConcArm;
typedef struct ConcSelect { ConcArm *arms; uint32_t n; HirExpr *timeout; bool has_default, has_cancelled; const Type *ty; } ConcSelect;
typedef struct ConcBarrier { ConcScope *scope; bool value_exit; } ConcBarrier;

/* lifting (tc_register_other) and typing (tc_register_ext, ExtCheck signature of M3) */
const Type *conc_lift_scope (struct Tc *tc, HirExpr *e, const struct Expect *ex);   /* HX_OTHER(scope) -> HK_CONC_SCOPE */
const Type *conc_lift_task  (struct Tc *tc, HirExpr *e, const struct Expect *ex);   /* start, spawn */
const Type *conc_lift_select(struct Tc *tc, HirExpr *e, const struct Expect *ex);
const Type *conc_check_scope (struct Tc *tc, HirExpr *e, const struct Expect *ex);
const Type *conc_check_task  (struct Tc *tc, HirExpr *e, const struct Expect *ex);
const Type *conc_check_select(struct Tc *tc, HirExpr *e, const struct Expect *ex);
bool        conc_is_const_ctor(const HirDef *callee);     /* Atomic.new, Mutex.new, RwLock.new, Condvar.new by home unit and name */
ConcScope  *conc_scope_current(struct Tc *tc);
const Type *conc_task_type(struct Tc *tc, Sym region, const Type *res);   /* Task(s, R) via wk_get */
bool        conc_is_task_type(const Type *t);
bool        conc_clock_available(const struct Tc *tc);    /* target_cap(cfg, "HAS_CLOCK") */
void        conc_dump_hir(Sb *out, const HirExpr *e, int indent);
void        conc_sema_register(void);                     /* stub in M9.0, filled by A15 */
#define CONC_E_NO_SCOPE 399                               /* provisional, decision R5-12 */
```

### Owned: `src/sir/conc_sir.h` (M9b; `BldExtFn` signature of M5)

```c
#include "sir/sirbuild.h"
void conc_sir_build_scope  (Bld *b, const HirExpr *e, SirPlace *dst);   /* IN_SCOPE_ENTER, drop scope, pre-exit barrier */
void conc_sir_build_task   (Bld *b, const HirExpr *e, SirPlace *dst);   /* closure value + IN_TASK_START */
void conc_sir_build_select (Bld *b, const HirExpr *e, SirPlace *dst);   /* IN_SELECT + TM_SWITCH */
void conc_sir_build_barrier(Bld *b, const HirExpr *e, SirPlace *dst);   /* IN_SCOPE_BARRIER (+ IN_SCOPE_TAKE_ERR on value exit) */
void conc_sir_register(void);                                            /* stub in M9.0, filled by B6 */
```

### Owned: `src/check/conc_check.h` (M9b)

```c
#include "check/check.h"
void conc_atomic_pass(CheckCx *cx, SirBody *body);     /* E318, registered with check_register_pass(CP_AFTER_ELAB) */
```

### Owned: `src/lower/conc.h` (M9c; `IntrinEmitFn` signature of M6)

```c
#include "lower/emit.h"
void conc_emit_scope_enter(Emit *e, const SirCall *c, const char *dst);
void conc_emit_barrier    (Emit *e, const SirCall *c, const char *dst);   /* D4 */
void conc_emit_take_err   (Emit *e, const SirCall *c, const char *dst);
void conc_emit_task_start (Emit *e, const SirCall *c, const char *dst);   /* env, task fn, D7 wrapper, in_loop nodes */
void conc_emit_task_join  (Emit *e, const SirCall *c, const char *dst);
void conc_emit_task_cancel(Emit *e, const SirCall *c, const char *dst);
void conc_emit_sleep      (Emit *e, const SirCall *c, const char *dst);
void conc_emit_checkpoint (Emit *e, const SirCall *c, const char *dst);
void conc_emit_select     (Emit *e, const SirCall *c, const char *dst);
void conc_emit_status_result(Emit *e, const char *status_expr, const Type *ok_ty, const Type *err_ty, const char *dst);
bool conc_emit_const_init (Emit *e, const HirExpr *init, const Type *ty);  /* SC_*_INIT; registered with lower_register_const_init */
void conc_emit_task_types (Emit *e, const Type *r);                       /* Task_R, TaskNode_R once per Emit (M0 Map keyed by Emit*) */
bool conc_site_in_loop    (const SirBody *b, uint32_t block);             /* SCC of the CFG */
char *conc_mangle_frame(Mangler *m, const char *fn, unsigned scope_idx);  /* F_scopeN */
char *conc_mangle_env  (Mangler *m, const char *fn, unsigned scope_idx, unsigned site);
char *conc_mangle_task (Mangler *m, const char *fn, unsigned scope_idx, unsigned site);
void conc_lower_register(void);                                           /* stub in M9.0, filled by L12 */
```

### Owned: `src/sema/conc_plugin.c` (M9.0)

`const SemaPlugin conc_plugin = { "conc", conc_install };` where `conc_install(Sema*)` calls `conc_sema_register()`, `conc_sir_register()`, `conc_lower_register()`. The three are defined in `src/sema/conc_reg_sema.c`, `src/sir/conc_reg_sir.c`, `src/lower/conc_reg_lower.c` (empty bodies in M9.0; each stage replaces its own file).

### Consumes (reconciled with the M0 to M8 plans)

| From | What | Used for |
|---|---|---|
| M0 | build layout (`libcomp.a`, unit tests `$(B)/unit/test_X` via `make -C compiler test-unit ONLY=test_X`); `diag_add`, `diag_note`, `diag_lint` with the lint row `unused_scope_result` (already in M0's table); codes from `base/codes.h`; `Sb`, `VEC`, `Map`; `pipeline.c` Stage table (one row, Z9); runner directives `expect`, `run`, `exit`, `trap`, `bindings`, `flags`, `args`, `stdin`, `timeout`, `xfail`, `requires`, `q` (M9 adds no directive and edits neither `run.sh` nor `tests/lib/mode.sh`); `tests/qrows.d/m9.txt`; `compiler/docs/spec-issues.md` (G17 only) | everything |
| M1 | `NK_*` kinds of `scope`, `start`, `spawn`, `select` and their arms (Z5 binds the names) | lifting |
| M2 | `hir.h`: `HX_OTHER` with the AST kind in `.other`, `HirExpr.ext`/`flags2`, `HirCapture`, `HirLit.u.dur_ms`, `HK_EXT_BASE`; `SemaPlugin`; `wk_get(Sema*, WkId)` for `Task`, `Cancelled`, `sleep`, `checkpoint`; `cinclude`; `script` test mode | A-stage, M9f, tests |
| M3 | `typer.h`: `tc_register_ext(kind, ExtCheck)`; **requested from M3** (added to M3's plan by the orchestrator): `tc_register_other(uint32_t ast_kind, ExtCheck)` (dispatch of `HX_OTHER` by AST kind), `tc_set_const_ctor(bool (*)(const HirDef*))` (constant-constructor predicate for top-level `const`), `hir_dump_register_ext(uint32_t kind, HirDumpFn)`; closure capture analysis; exhaustiveness; `typeck` test mode; `tests/unit/tyfix.h` | A-stage |
| M4 | prelude (P01/P03): `Task(s: lifetime, R: type)` with intrinsic methods `join`, `cancel` (**requested**: P01 declares them), `Cancelled`, `sleep`, `checkpoint`, `AtomicValue`, `Send`, `Sync`, `Drop`, `Deref`, `DerefMut`, `Integer`; `unsafe satisfy`; E505 | typing, library |
| M5 | `src/sir/intrin.h`/`intrin.def` rows `IN_SCOPE_ENTER`, `IN_SCOPE_BARRIER`, `IN_SCOPE_TAKE_ERR`, `IN_TASK_START`, `IN_TASK_JOIN`, `IN_TASK_CANCEL`, `IN_CHECKPOINT`, `IN_SLEEP`, and **requested** `IN_SELECT` (`IF_SCOPE_ARG|IF_MAY_BLOCK`; added to M5's a01 by the orchestrator); `intrin_by_name`; `sirbuild.h`: `Bld`, `bld_register_ext`, `bld_scope_pre_exit`, primitives; `SirBody`, `SirCall`, `SirPlace`, `TM_SWITCH`, `CL_INTRINSIC`; `check.h`: `CheckCx`, `check_register_pass`; regions, E001, E017, E304 at `IN_TASK_START`; `borrowck` test mode; `tests/unit/sirfix.h` | B-stage |
| M6 | `lower/emit.h` (`Emit`, `emit_printf`, `emit_type_name`, `emit_drop`, `mono_ty`); `intrin_register_emit(uint16_t, IntrinEmitFn)`; **requested** `lower_register_const_init(bool (*)(Emit*, const HirExpr*, const Type*))`; `Mangler`; `intrin_alloc.c` allocation helper; `target_cap(cfg, "HAS_CLOCK")`; `sc_trap_deadlock`, `sc_platform_trap`; the initial `safec_thread.h`, `single/safec_thread_conf.h`, `single/single.h` and the eight `single` files of r15; `mk/runtime.mk` (`sc_rt_archive`, `test-rt`); `tests/runtime/rt.h`, `tests/runtime/hdrcheck.sh` | C-stage, runtime |
| M7 | the e53 test carrying `// xfail: needs M9b` (G18 removes the mark) | requirement 21 |
| M8 | `posix` and `c11` bindings (`$(B)/rt/libsc_thread_posix.a`, `libsc_thread_c11.a`, built by M8b against M9.0's header); `--thread-binding=single|posix|c11`; M8g's classification of `IN_*` calls as thread use; link step (M8h) | requirement 23, ch-11, M9g posix runs |

## Execution plan

Paths are relative to `compiler/`. A task writes nothing outside the files it lists. Build rules come from M0's layout (compiler sources go into `libcomp.a` by wildcard) and the runtime fragments below; M9 never edits the Makefile, `tests/run.sh` or `tests/lib/mode.sh`. Test areas use existing modes: `typeck` (M3) for typing, `borrowck` (M5) for checks, M2's `script` mode for shell-driven tests, and the run modes of M0/M6 for end-to-end tests.

Stage order and overlap:

| Stage | Content | Needs | Pool | Tasks |
|---|---|---|---|---|
| M9.0 | contracts, plugin and stubs, mk fragments, ring/util | M0a, M0b, M0c, M6r1 | 4 | 15 |
| M9a | typing (`src/sema/conc_*`) | M9.0, M3e, M4d | 6 | 19 |
| M9b | SIR builders and the E318 pass | M9.0, M5e | 5 | 11 |
| M9c | lowering (`src/lower/conc_*`) | M9.0, M6c2 | 6 | 17 |
| M9d | runtime `single` | M9.0 | 5 | 20 |
| M9f | `std/atomic.sc`, `std/sync.sc` | M9.0, M2g, M3e, M4d, M6c2 | 4 | 14 |
| M9g | integration (ch-11, e2e, Q rows) | M9a, M9b, M9c, M9d, M9f, M8b, M8h; G18 also M7e | 6 | 22 plus fix batches |

Total: 118 planned tasks. Maximum width inside one batch: 17 (M9g `[test]`). **Critical path:** M9.0 -> M9c (needs M6c2, the latest prerequisite of the middle stages) -> M9g (needs M8h) with two or three fix batches. Within a stage the batch order is `[scaffold]` -> `[code-1]` -> `[code-2]` (only the task that fills the stage's registration stub) -> `[test]` -> `[test-2]` -> `[review]`.

### Stage M9.0: runtime contracts (pool 4)

Runtime ABI-1 only (Wave 3; compiler headers and plugin live in M9a–M9c where M1–M6 headers exist).

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| Z1 | scaffold | EDIT `runtime/include/safec_thread.h` (created by M6r1 r03): complete it to ABI-1 with all declarations of "Interfaces" (atomic unions with first member `v`, R5-9) | none | `sh compiler/tests/runtime/hdrcheck.sh` |
| Z2 | scaffold | EDIT `runtime/thread/single/safec_thread_conf.h` (created by M6r1 r03): final sizes (D13) | none | `sh compiler/tests/runtime/hdrcheck.sh` |
| Z4 | scaffold | CREATE `runtime/thread/common/sc_ring.h`, `runtime/thread/common/sc_util.h` | none | `sh compiler/tests/runtime/hdrcheck.sh` |
| Z10 | scaffold | EDIT `mk/runtime.mk` (one line, rule 8: remove `thread_single` from M6r1's archive list); CREATE `mk/rt_thread_single.mk`: `$(call sc_rt_archive,thread_single,$(wildcard runtime/thread/single/*.c runtime/thread/single/atomic/*.c) runtime/thread/common/ring.c runtime/thread/common/util.c,-Iruntime/thread/single)` (M6r1's eight files are in the wildcard; M8's `common/` files are not listed) and target `test-rt-single` appended to `TEST_TARGETS`; CREATE `mk/conc.mk` (target `conc-tsan` for G16) | none | `make -C compiler test-rt` |
| Z12 | scaffold | CREATE `docs/concurrency.md`: decisions D1 to D13, frame and node layouts, the intrinsic table M9 lowers, the ABI-1 contract M8b implements, the `single` trap rule (requirement 36), the lazy-deadline rule (R5-10), the start-evaluation reading (requirement 44), the barrier/defer order (requirement 16), `-I runtime/thread/<binding>` | none | file exists, reviewed in Z17 |
| Z13 | code-1 | CREATE `runtime/thread/common/ring.c` | Z4 | `make -C compiler` |
| Z14 | code-1 | CREATE `runtime/thread/common/util.c` (`sc_now_ms`, `sc_deadline_add`, `sc_sleep_real_ms`, `sc_thread_misuse`) | Z4 | `make -C compiler` |
| Z16 | test | CREATE `tests/runtime/test_single_ring.c`, `tests/runtime/test_single_util.c` (ring order, wrap, cap 0, full/empty; `sc_now_ms` monotonic; `sc_deadline_add` saturates; misuse trap through M6's `tests/runtime/rt.h` capture hook) | Z10, Z13, Z14 | `make -C compiler test-rt-single ONLY=test_single_ring` and `ONLY=test_single_util` |
| Z17 | review | read Z1 to Z16 against `bindings.md` §2 and the M6r1 runtime interfaces | all | review notes only |

Width: scaffold 5, code-1 2, test 1, review 1.

### Stage M9a: typing (pool 6)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| Z5 | scaffold | CREATE `src/sema/conc.h` (bind the real `NK_*` names of M1 and the `ExtCheck`/`Expect` names of M3) | M9.0, M3e, M4d | `make -C compiler` |
| Z9 | scaffold | CREATE `src/sema/conc_plugin.c` and the empty registration stubs `src/sema/conc_reg_sema.c`, `src/sir/conc_reg_sir.c`, `src/lower/conc_reg_lower.c`; EDIT `src/driver/pipeline.c` (M9's one driver task: Stage row `conc` naming `conc_plugin`, after `typeck`) | Z5 | `make -C compiler test-cli` |
| A1 | code-1 | CREATE `src/sema/conc_ctx.c`: scope context stack, `conc_scope_current`, region naming, task-site list | Z5 | `make -C compiler` |
| A2 | code-1 | CREATE `src/sema/conc_scope.c`: `conc_check_scope` (V and `Result(V,E)`, E317, `timeout` as `u64`, clock gate call) | Z5 | `make -C compiler` |
| A3 | code-1 | CREATE `src/sema/conc_task.c`: `conc_check_task` (`E_399` from `base/codes.h` outside a scope, D1 closure typing, `Task(s,R)`, `fails` flag) | Z5 | `make -C compiler` |
| A5 | code-1 | CREATE `src/sema/conc_arm.c`: select arm recognition and typing | Z5 | `make -C compiler` |
| A6 | code-1 | CREATE `src/sema/conc_select.c`: whole `select` (E316 including duplicate arms, value type, send-value evaluation order) | Z5 | `make -C compiler` |
| A7 | code-1 | CREATE `src/sema/conc_gate.c`: `conc_clock_available`, E200 for `sleep`, `timeout`, timed arm | Z5 | `make -C compiler` |
| A8 | code-1 | CREATE `src/sema/conc_constctor.c`: `conc_is_const_ctor` by home unit and name | Z5 | `make -C compiler` |
| A9 | code-1 | CREATE `src/sema/conc_types.c`: `conc_task_type`, `conc_is_task_type`, `Result(void, Cancelled)` helper (names through `wk_get`) | Z5 | `make -C compiler` |
| A10 | code-1 | CREATE `src/sema/conc_dump.c`: `conc_dump_hir` for the three kinds | Z5 | `make -C compiler` |
| A11 | code-1 | CREATE `src/sema/conc_lint.c`: `unused_scope_result` through `diag_lint` | Z5 | `make -C compiler` |
| A13 | code-1 | CREATE `src/sema/conc_lift.c`: `conc_lift_*` (turn `HX_OTHER` of the four AST kinds into `HK_CONC_*` with the `ext` payload; durations from `HirLit`) | Z5 | `make -C compiler` |
| A14 | code-1 | CREATE `src/sema/conc_captures.c`: capture list for D1 on M3's closure analysis | Z5 | `make -C compiler` |
| A15 | code-2 | EDIT `src/sema/conc_reg_sema.c` (M9's own stub): `tc_register_other` for the four AST kinds, `tc_register_ext` for the three kinds, `tc_set_const_ctor`, `hir_dump_register_ext` | Z9, A1 to A14 | `make -C compiler test` |
| A17 | test | CREATE `tests/conc/typing/` (mode `typeck`) `ok_scope_value.sc`, `ok_scope_result.sc`, `ok_scope_nested.sc` with `// dump: hir` goldens | A15 | `sh compiler/tests/run.sh conc/typing` |
| A18 | test | CREATE `tests/conc/typing/err_e317.sc`, `err_start_outside_scope.sc` (399), `err_e200_clock.sc` (freestanding preset), `err_e300_duration.sc` | A15 | `sh compiler/tests/run.sh conc/typing` |
| A19 | test | CREATE `tests/conc/typing/ok_select_forms.sc`, `ok_select_expr.sc`, `ok_taskops.sc` (`join`, `cancel`, `Task.join(t)`, `sleep`, `checkpoint` typing; stub `Channel` declared in the test) | A15 | `sh compiler/tests/run.sh conc/typing` |
| A20 | test | CREATE `tests/conc/typing/err_e316.sc`, `err_select_arm_op.sc`, `err_select_dup_arms.sc`, `err_join_twice.sc` (E002), `err_e209_sleep.sc`, `warn_unused_scope_result.sc` | A15 | `sh compiler/tests/run.sh conc/typing` |
| A21 | test | CREATE `tests/unit/test_conc_ctx.c`, `tests/unit/test_conc_lift.c` (uses `tyfix.h`) | A1, A13 | `make -C compiler test-unit ONLY=test_conc_ctx` and `ONLY=test_conc_lift` |
| A22 | review | review Z5, Z9, A1 to A21 against `concurrency.md` §2, Q125, Q142 | all | review notes only |

Width: scaffold 2, code-1 12, code-2 1, test 5, review 1.

### Stage M9b: SIR builders and E318 (pool 5)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| Z6 | scaffold | CREATE `src/sir/conc_sir.h` | M9.0, M9a, M5e | `make -C compiler` |
| Z7 | scaffold | CREATE `src/check/conc_check.h` | M9.0, M9a, M5e | `make -C compiler` |
| B1 | code-1 | CREATE `src/sir/conc_sir_scope.c`: `conc_sir_build_scope` (`IN_SCOPE_ENTER`, drop scope, `bld_scope_pre_exit` with a synthetic `HK_CONC_BARRIER` node) | Z6 | `make -C compiler` |
| B2 | code-1 | CREATE `src/sir/conc_sir_task.c`: `conc_sir_build_task` (closure value, borrow captures as `REF` temps, `IN_TASK_START` with the token) | Z6 | `make -C compiler` |
| B3 | code-1 | CREATE `src/sir/conc_sir_barrier.c`: `conc_sir_build_barrier` (`IN_SCOPE_BARRIER` with token and handles; `IN_SCOPE_TAKE_ERR` on a value exit) | Z6 | `make -C compiler` |
| B4 | code-1 | CREATE `src/sir/conc_sir_select.c`: `conc_sir_build_select` (send-value temporaries with conditional drop, `IN_SELECT`, `TM_SWITCH` to the arm blocks) | Z6 | `make -C compiler` |
| B5 | code-1 | CREATE `src/check/conc_atomic_pass.c`: `conc_atomic_pass` (E318) | Z7 | `make -C compiler` |
| B6 | code-2 | EDIT `src/sir/conc_reg_sir.c` (M9's own stub): `bld_register_ext` for the four kinds, `check_register_pass("conc_atomic", conc_atomic_pass, CP_AFTER_ELAB)` | B1 to B5 | `make -C compiler test` |
| B15 | test | CREATE `tests/unit/test_conc_scope_sir.c`: barrier, then the scope's defers, then local drops on fall-through, `return`, `break`, `?`; no barrier on trap | B6 | `make -C compiler test-unit ONLY=test_conc_scope_sir` |
| B16 | test | CREATE `tests/unit/test_conc_task_sir.c`: `IN_TASK_START` operands, `REF` capture temps, the loan stays live to the barrier after an early join (M5 regions on M9-built SIR) | B6 | `make -C compiler test-unit ONLY=test_conc_task_sir` |
| B17 | test | CREATE `tests/unit/test_conc_select_sir.c`: switch shape, arm order, send-value drops | B6 | `make -C compiler test-unit ONLY=test_conc_select_sir` |
| B18 | test | CREATE `tests/unit/test_conc_atomic_pass.c`: E318 for each bad constant ordering of `load`, `store`, `cas`; no report for a non-constant ordering | B6 | `make -C compiler test-unit ONLY=test_conc_atomic_pass` |
| B19 | review | review Z6, Z7, B1 to B18 against `borrow-checker.md` §10.4, §10.5, D5, D6 and M5's intrinsic flags | all | review notes only |

Width: scaffold 2, code-1 5, code-2 1, test 4, review 1. The unit tests use `sirfix.h` and `tyfix.h`.

### Stage M9c: lowering (pool 6)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| Z8 | scaffold | CREATE `src/lower/conc.h` | M9.0, M9a, M9b, M6c2 | `make -C compiler` |
| L1 | code-1 | CREATE `src/lower/conc_names.c`: `conc_mangle_*` | Z8 | `make -C compiler` |
| L2 | code-1 | CREATE `src/lower/conc_types.c`: `conc_emit_task_types`, frame and environment structs | Z8 | `make -C compiler` |
| L3 | code-1 | CREATE `src/lower/conc_scope.c`: `conc_emit_scope_enter` (saturating deadline), `conc_emit_barrier` (D4), `conc_emit_take_err` | Z8 | `make -C compiler` |
| L4 | code-1 | CREATE `src/lower/conc_task.c`: `conc_emit_task_start` (environment fill, task function with the D7 wrapper, loop-site nodes through M6's allocation helper, trap on a failed start) | Z8 | `make -C compiler` |
| L5 | code-1 | CREATE `src/lower/conc_join.c`: `conc_emit_task_join`, `conc_emit_task_cancel` | Z8 | `make -C compiler` |
| L6 | code-1 | CREATE `src/lower/conc_select.c`: `conc_emit_select` (arm array, `sc_select`, per-arm status to `Result`) | Z8 | `make -C compiler` |
| L7 | code-1 | CREATE `src/lower/conc_cur.c`: `conc_emit_sleep`, `conc_emit_checkpoint` | Z8 | `make -C compiler` |
| L8 | code-1 | CREATE `src/lower/conc_status.c`: `conc_emit_status_result` | Z8 | `make -C compiler` |
| L9 | code-1 | CREATE `src/lower/conc_const.c`: `conc_emit_const_init` | Z8 | `make -C compiler` |
| L10 | code-1 | CREATE `src/lower/conc_loops.c`: `conc_site_in_loop` | Z8 | `make -C compiler` |
| L12 | code-2 | EDIT `src/lower/conc_reg_lower.c` (M9's own stub): `intrin_register_emit` for the nine rows, `lower_register_const_init(conc_emit_const_init)` | L1 to L10 | `make -C compiler test` |
| Z15 | test | CREATE `tests/unit/test_conc_headers.c` (includes the four M9 compiler headers together with M1, M2, M3, M5 and M6 headers; no name clash) | Z8 | `make -C compiler test-unit ONLY=test_conc_headers` |
| L15 | test | CREATE `tests/conc/lower/ok_scope_start.sc` + `.c.golden` (scoped_sum shape), `ok_spawn_join.sc` + golden | L12 | `sh compiler/tests/run.sh conc/lower` |
| L16 | test | CREATE `tests/conc/lower/ok_select.sc` + golden (all arm kinds), `ok_loop_start.sc` + golden (heap nodes through the allocation helper) | L12 | `sh compiler/tests/run.sh conc/lower` |
| L17 | test | CREATE `tests/conc/lower/ok_start_result.sc` + golden (failure claim), `ok_scope_exit_paths.sc` + golden (`return`, `break`, `?`) | L12 | `sh compiler/tests/run.sh conc/lower` |
| L18 | test | CREATE `tests/conc/lower/ok_const_locks.sc` + golden (static initializers, no code before `main`), `ok_generic_scope.sc` + golden (two instances) | L12 | `sh compiler/tests/run.sh conc/lower` |
| L19 | test-2 | CREATE `tests/conc/lower/check_c99.sh` (run by M2's `script` mode): every `conc/lower/*.c.golden` with `cc -std=c99 -Wall -Wextra -pedantic -Werror -fsyntax-only -Iruntime/include -Iruntime/thread/single`, and a `grep` that no `<pthread.h>`, `<threads.h>`, `<stdatomic.h>` appears | L15 to L18 | `sh compiler/tests/run.sh conc/lower` |
| L20 | review | review Z8, Z15, L1 to L19 against requirements 22 to 30 | all | review notes only |

Width: scaffold 1, code-1 10, code-2 1, test 5, test-2 1, review 1. Goldens use stub declarations for `Channel`, `Mutex`, `Atomic` (a test-local `include`), not M9f.

### Stage M9d: runtime `single` (pool 5)

Every function is its own `.c` file under `runtime/thread/single/` (requirement 31). Each file includes `safec_thread.h` and M6r1's internal `single.h`. Files that M6r1 r15 created are EDITed, not recreated.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| S1 | scaffold | EDIT `runtime/thread/single/single.h` (M6r1): `struct sc_ctl { int cancelled; uint64_t deadline; void (*hook)(void*); void *harg; void *slot; void (*slot_dtor)(void*); struct sc_ctl *parent; struct sc_scope_impl *scope; }`, `struct sc_scope_impl`, `struct sc_task_impl`, `extern struct sc_ctl *sc_cur;`, `sc_eff_deadline()`, `_Static_assert` macros, state structs of mutex, rwlock, cond | M9.0 | `make -C compiler test-rt` |
| S2 | code-1 | CREATE `scope_enter.c`, `scope_cancel.c`, `scope_exit.c`, `ctl_core.c` (current-task stack, effective deadline, cancel propagation to nested scopes) | S1 | `make -C compiler test-rt` |
| S3 | code-1 | CREATE `task_start.c`, `task_join.c`, `task_cancel.c` | S1 | `make -C compiler test-rt` |
| S4 | code-1 | EDIT `sc_thread_init.c`, `sc_thread_abi.c` (M6r1); CREATE `checkpoint.c`, `sleep_ms.c` | S1 | `make -C compiler test-rt` |
| S5 | code-1 | CREATE `mutex_lock.c`, `mutex_lock_nc.c`, `mutex_trylock.c`, `mutex_unlock.c`, `mutex_destroy.c` | S1 | `make -C compiler test-rt` |
| S6 | code-1 | CREATE `rwlock_read.c`, `rwlock_write.c`, `rwlock_read_nc.c`, `rwlock_write_nc.c`, `rwlock_try_read.c`, `rwlock_try_write.c` | S1 | `make -C compiler test-rt` |
| S7 | code-1 | CREATE `rwlock_read_unlock.c`, `rwlock_write_unlock.c`, `rwlock_destroy.c`, `cond_destroy.c`, `cond_notify_one.c`, `cond_notify_all.c` | S1 | `make -C compiler test-rt` |
| S8 | code-1 | CREATE `cond_wait.c`, `cond_wait_timeout.c` | S1 | `make -C compiler test-rt` |
| S9 | code-1 | CREATE `atomic/load.c`, `atomic/store.c`, `atomic/swap.c`, `atomic/cas.c`, `atomic/is_lock_free.c`, `fence.c` (template over `SC_W`) | S1 | `make -C compiler test-rt` |
| S10 | code-1 | CREATE `atomic/fetch_add.c`, `atomic/fetch_sub.c`, `atomic/fetch_and.c`, `atomic/fetch_or.c`, `atomic/fetch_xor.c` | S1 | `make -C compiler test-rt` |
| S11 | code-1 | CREATE `chan_new.c`, `chan_free.c`, `chan_close.c`, `chan_try_recv.c` | S1 | `make -C compiler test-rt` |
| S12 | code-1 | CREATE `chan_send.c`, `chan_recv.c` (cancellable entry check, deadlock traps) | S1 | `make -C compiler test-rt` |
| S13 | code-1 | CREATE `select.c` | S1 | `make -C compiler test-rt` |
| S14 | code-1 | EDIT `sc_task_cancelled.c`, `sc_task_budget_ms.c`, `sc_task_on_cancel.c`, `sc_task_off_cancel.c`, `sc_task_slot.c`, `sc_task_slot_dtor.c` (M6r1): per-task state, nested scopes, lazy deadlines | S1 | `make -C compiler test-rt` |
| S15 | test | CREATE `tests/runtime/test_single_scope_task.c` (start runs child to completion, order, nested scopes, cancel flag, `sc_scope_cancel` reaches nested, `join` status) | S2 to S4 | `make -C compiler test-rt ONLY=test_single_scope_task` |
| S16 | test | CREATE `tests/runtime/test_single_sync_traps.c` (relock mutex, nested read, `sc_cond_wait`; trap capture of `tests/runtime/rt.h`), `test_single_sync_ok.c` (try forms, unlock, destroy of zero storage, `wait_timeout` with clock) | S5 to S8 | `make -C compiler test-rt ONLY=test_single_sync_traps` and `ONLY=test_single_sync_ok` |
| S17 | test | CREATE `tests/runtime/test_single_atomic.c` (all widths and ops, cas failure writes `*expected`, `is_lock_free` is 1, `SC_ATOMICn_INIT`) | S9, S10 | `make -C compiler test-rt ONLY=test_single_atomic` |
| S18 | test | CREATE `tests/runtime/test_single_chan_select.c` (ring order, close drain, empty recv trap, full send trap, select arm order, timeout, default, cancelled-only trap, empty-queue select with no timeout and no deadline traps) | S11 to S13 | `make -C compiler test-rt ONLY=test_single_chan_select` |
| S19 | test | CREATE `tests/runtime/test_single_hooks_time.c` (hook registration returns `SC_CANCELLED` when set, slot dtor at task end, `budget_ms`, `sleep` returns cancelled at the deadline, an expired deadline does not call the hook) | S14, S4 | `make -C compiler test-rt ONLY=test_single_hooks_time` |
| S20 | review | review S1 to S19 against `bindings.md` §2.4 and §2.6 | all | review notes only |

Width: scaffold 1, code-1 13, test 5.

### Stage M9f: library modules (pool 4)

Files are SafeC under `std/` (toolchain std directory, so compiler-provided, decision R2-3). Each is checked by `safec check` and by emitting C that is syntax-checked as C99. All use `cinclude(safec_thread.h)` (D11) and mark the unsafe surface (`spec/lib/sync.md` §8). Whether an included part re-exports its `pub` items through the module is Open question 14.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| Y1 | scaffold | CREATE `std/sync/bind.sc` (`cinclude(safec_thread.h)` aliases, status constants, `Cancelled` mapping helpers), `std/atomic/bind.sc` | M9.0 | `safec check std/sync/bind.sc` |
| Y2 | code-1 | CREATE `std/atomic.sc`: `Ordering`, `Atomic(T)` (storage by width through `sizeof`), `new`, `load`, `store`, `swap`, `cas`, `fence`, `is_lock_free`, run-time ordering traps, `Zeroable`, `unsafe satisfy Send/Sync` | Y1 | `sh compiler/tests/run.sh conc/lib` |
| Y3 | code-1 | CREATE `std/atomic/sat.sc`: `AtomicValue` satisfactions for the integer types, `bool` and `c_*` types by `fn @` expansion (Q152) | Y1 | `sh compiler/tests/run.sh conc/lib` |
| Y4 | code-1 | CREATE `std/atomic/ops_int.sc`: `fetch_add`, `fetch_sub`, `fetch_and`, `fetch_or`, `fetch_xor`, `fetch_min`, `fetch_max` | Y1 | `sh compiler/tests/run.sh conc/lib` |
| Y5 | code-1 | CREATE `std/atomic/ops_bool.sc`: `fetch_and`, `fetch_or`, `fetch_xor`, `fetch_not` for `Atomic(bool)` | Y1 | `sh compiler/tests/run.sh conc/lib` |
| Y6 | code-1 | CREATE `std/sync/mutex.sc`: `Mutex(T)`, `MutexGuard(a,T)` (private `ptr(u8)` marker; explicit `unsafe satisfy(a, T) Sync(MutexGuard(a, T)) where Sync(T)`), `new`, `lock`, `try_lock`, `lock_nc`, `into_inner`, `inner_mut`, `unlock`, `Deref`/`DerefMut`/`Drop` | Y1 | `sh compiler/tests/run.sh conc/lib` |
| Y7 | code-1 | CREATE `std/sync/rwlock.sc`: `RwLock(T)`, `ReadGuard`, `WriteGuard`, all methods of `sync.md` §6.2 | Y1 | `sh compiler/tests/run.sh conc/lib` |
| Y8 | code-1 | CREATE `std/sync/condvar.sc`: `Condvar`, `wait`, `wait_while`, `wait_timeout`, `notify_*`, `Drop` | Y1 | `sh compiler/tests/run.sh conc/lib` |
| Y9 | code-1 | CREATE `std/sync/channel.sc`: `Channel(T)`, `SendErr`, `RecvErr`, `TryRecvErr`, `new`, `send`, `recv`, `close`, `try_recv`, `capacity`, `Drop` | Y1 | `sh compiler/tests/run.sh conc/lib` |
| Y10 | code-1 | CREATE `std/sync.sc`: aggregator and the `unsafe satisfy Send/Sync` lines of `sync.md` §8 | Y1 | `sh compiler/tests/run.sh conc/lib` |
| Y11 | test | CREATE `tests/conc/lib/ok_atomic_surface.sc` (every operation of `atomic.md` §6 on `i32`, `u64`, `bool`, `c_int`), `err_atomic_bool_fetch_add.sc` | Y2 to Y5 | `sh compiler/tests/run.sh conc/lib` |
| Y12 | test | CREATE `tests/conc/lib/ok_sync_surface.sc` (compile-only), `err_channel_nonsend.sc` (E505), `err_guard_write_through_read.sc` | Y6 to Y10 | `sh compiler/tests/run.sh conc/lib` |
| Y13 | test | CREATE `tests/conc/lib/emit_c99.sh` (M2's `script` mode): `--emit-c` of `std/atomic.sc` and `std/sync.sc`, compiled as C99 with `-Werror` against the `single` conf header | Y2 to Y10 | `sh compiler/tests/run.sh conc/lib` |
| Y15 | review | review Y1 to Y13 against `spec/lib/sync.md`, `spec/lib/atomic.md` | all | review notes only |

Width: scaffold 1, code-1 9, test 3.

### Stage M9g: integration (pool 6)

All end-to-end tests run on the bindings named in a `// bindings:` line (M0's runner contract). Expect two or three fix batches; fixes in another milestone's code go to that milestone's owner rules (rule 8).

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| G0 | scaffold | EDIT `book/examples/ch-11/actor_channel.sc`: send `Msg.Add(12)`, `Msg.Add(30)`, `Msg.Stop` into the buffered channel (capacity 8) before `start worker(&ch, &out)`, then `w.join()`; keep the actor shape; update the chapter text if it describes the old order | none | `safec check book/examples/ch-11/actor_channel.sc` |
| G1 | test | CREATE `tests/conc/e2e/book.expect`, `tests/conc/e2e/run_book.sh` (M2's `script` mode): `scoped_sum.sc` exit 21 and `actor_channel.sc` exit 42, on `single` and `posix` | G0 | `sh compiler/tests/run.sh conc/e2e` |
| G2 | test | CREATE `tests/conc/e2e/ok_start_fail.sc`, `ok_spawn_fail.sc`, `ok_start_two_errors.sc` | none | `sh compiler/tests/run.sh conc/e2e` |
| G3 | test | CREATE `tests/conc/e2e/ok_scope_timeout.sc`, `ok_sleep_cancel.sc`, `ok_checkpoint.sc`, `ok_timeout_saturates.sc` (`timeout(u64::MAX)`) | none | `sh compiler/tests/run.sh conc/e2e` |
| G4 | test | CREATE `tests/conc/e2e/ok_scope_exit_order.sc`, `ok_drop_order.sc` (drop log for `return`, `break`, `continue`, `?`) | none | `sh compiler/tests/run.sh conc/e2e` |
| G5 | test | CREATE `tests/conc/e2e/ok_nested_scopes.sc`, `ok_cancel_nested.sc` | none | `sh compiler/tests/run.sh conc/e2e` |
| G6 | test | CREATE `tests/conc/e2e/ok_loop_start.sc`, `ok_unjoined_value_dropped.sc` | none | `sh compiler/tests/run.sh conc/e2e` |
| G7 | test | CREATE `tests/conc/e2e/ok_mutex_counter.sc`, `ok_rwlock_policy.sc` (posix), `ok_lock_nc_cleanup.sc` | none | `sh compiler/tests/run.sh conc/e2e` |
| G8 | test | CREATE `tests/conc/e2e/ok_condvar_queue.sc` (posix), `trap_condvar_single.sc`, `trap_condvar_other_mutex.sc` (posix), `ok_condvar_timeout.sc` | none | `sh compiler/tests/run.sh conc/e2e` |
| G9 | test | CREATE `tests/conc/e2e/ok_channel_pipeline.sc`, `ok_select_forms.sc`, `ok_select_timeout.sc`, `trap_single_recv_empty.sc`, `trap_single_select_empty.sc` | none | `sh compiler/tests/run.sh conc/e2e` |
| G10 | test | CREATE `tests/conc/e2e/trap_single_mutex_relock.sc`, `trap_single_rw_nested_read.sc`, `trap_task_trap_ends_process.sc` (posix) | none | `sh compiler/tests/run.sh conc/e2e` |
| G11 | test | CREATE `tests/conc/check/` (mode `borrowck`) `err_e304_ptr.sc`, `err_e304_guard.sc`, `err_e304_gc.sc`, `err_e304_result.sc`, `ok_sync_ref.sc`, `ok_guard_ref_sync.sc` and `err_guard_ref_nonsync.sc` (`ref(a, MutexGuard(a, T))` into a task only when `T: Sync`) | none | `sh compiler/tests/run.sh conc/check` |
| G12 | test | CREATE `tests/conc/check/err_two_mut_children.sc` (E001), `ok_disjoint_fields.sc`, `ok_shared_refs.sc`, `ok_borrow_scope_local.sc`, `err_task_escape.sc` (E017) | none | `sh compiler/tests/run.sh conc/check` |
| G13 | test | CREATE `tests/conc/e2e/ok_global_atomic.sc`, `ok_global_mutex_table.sc`, `ok_global_condvar.sc` (static init; the C has no run-time init) | none | `sh compiler/tests/run.sh conc/e2e` |
| G14 | test | CREATE `tests/conc/e2e/ok_program_init.sc` (`sc_thread_init` runs before `main`), `tests/conc/e2e/abi_mismatch.sh` (links a unit against a thread archive whose ABI object has another name: E406), `ok_thread_linked.sc` (a program whose only thread use is a `scope` links the selected thread binding) | none | `sh compiler/tests/run.sh conc/e2e` |
| G19 | test | CREATE `tests/conc/lib/ok_global_locks.sc` (`const HITS`, `const TABLE`, `const CACHE: Mutex(Option(own(Table)))`, `Condvar.new()` in a `const`) | none | `sh compiler/tests/run.sh conc/lib` |
| G20 | test | CREATE `tests/conc/e2e/ok_scope_defer_order.sc` (`scope { defer ...; start ...; }`: barrier, then defer, then drops), `ok_start_arg_eval.sc` (requirement 44, `start f(next_id())`) | none | `sh compiler/tests/run.sh conc/e2e` |
| G21 | test | CREATE `tests/conc/lib/emit_c99_posix.sh`: Y13's check against M8b's `posix` conf header | none | `sh compiler/tests/run.sh conc/lib` |
| G15 | test-2 | CREATE `tests/qrows.d/m9.txt`: `Qn due M9` for Q61, Q62, Q125, Q132, Q142, Q143, Q144, Q148, Q150, Q162, Q170, Q173, Q182, plus `Qn n/a` waivers with reasons; the tests above carry the `// q: Qnnn` tags | G1 to G14, G19 to G21 | `make -C compiler qcheck STRICT=1 DUE=M9` |
| G16 | test-2 | CREATE `tests/conc/e2e/tsan.sh`, run by `make -C compiler conc-tsan` (`mk/conc.mk`): the threaded posix e2e tests under `-fsanitize=thread`, linking M8b's TSan archive | G1 to G14 | `make -C compiler conc-tsan` |
| G18 | test-2 | EDIT the M7 e53 test files carrying `// xfail: needs M9b` (`grep -rl 'xfail: needs M9b' compiler/tests/proof`) and the M5 d48 `tests/borrow/*.pending` files carrying `// skip: needs M9`: delete those directive lines and rename `*.pending` to `*.sc` (rule 8) | M7e merged | `sh compiler/tests/run.sh proof/c3a borrow` |
| G17 | review | final review against requirements 1 to 44; append M9's Open questions to `docs/spec-issues.md` (M9's one spec-issues task) | all | review notes only |

Width: scaffold 1, test 17, test-2 3, plus fix batches decided at run time.

## Open questions

Each goes to `compiler/docs/spec-issues.md` (G17). "Implemented as" is the reading the plan uses.

1. **Environment storage for tasks started in loops.** `bindings.md` §2.4 puts the environment "in the parent's frame", which cannot hold N environments for a site that runs N times. Implemented as: frame storage for non-loop sites, nodes from M6's allocation helper for loop sites (D3).
2. **What runs in the parent for `start e`.** The spec does not say whether the operands of `start worker(&ch)` are evaluated before the launch or in the child. Implemented as: all of `e` runs in the child (D1). `start f(next_id())` therefore runs `next_id` in the child, which many readers will not expect; logged prominently (requirement 44).
3. **`join` result when the scope took the error, and when the task was cancelled.** Implemented as: `Err(Cancelled)` when the joiner is cancelled while waiting, and for a failed `start` child whose `E` was moved to the scope (D7); a cancelled child that returns normally gives `Ok(its value)`.
4. **`actor_channel.sc` on `single`.** **Resolved (user decision D4):** G0 rewrites the example; it exits with 42 on both bindings.
5. **Duplicate `timeout`/`cancelled`/`default` arms.** **Decided (R5-12):** E316 with a distinct message, provisional.
6. **`start`/`spawn` outside a scope has no code** in `language.md` §15.2. **Decided (R5-12):** provisional code 399.
7. **Type of the `select` arm result.** §5.5 says `Result(Job, RecvErr)` with "Cancelled excluded", but `RecvErr` has a `Cancelled` variant. Implemented as: ordinary exhaustiveness.
8. **`SC_ATOMICn_INIT(v)` with a bytes-first union.** **Decided (R5-9):** first member `uintN_t v`; `bindings.md` §2.2 is amended.
9. **`sc_scope_enter(s, deadline_ms)`:** relative or absolute, and `0` means no timeout while `timeout(0)` means poll (Q173). Implemented as: relative to the call; the lowering passes 1 for `timeout(0)` and saturates large values.
10. **Timeout and hooks.** **Decided (R5-10):** deadlines are lazy; hooks do not fire at expiry; the spec text is amended and M8b's `posix` tests assert the same.
11. **Does `t.join()` end the child's loans?** Implemented as: loans last until the barrier.
12. **Deadlock trap message and position.** Implemented as: `deadlock: OP would block forever (single thread binding)` through M6's `sc_trap_deadlock`, without file:line.
13. **How a library type opts out of the structural `Send`/`Sync` rule.** Implemented as: a private `ptr(u8)` marker field in guards, plus the explicit `unsafe satisfy Sync` lines the table asks for (G11 tests them).
14. **Module parts and `pub` re-export.** Whether an `include` inside a module makes the part's `pub` items part of that module is not stated in `modules-and-tooling.md` §3. If not, the parts are concatenated by a generated step.
15. **`unused_scope_result`.** Resolved: M0's lint table has the row.
16. **Ownership of `runtime/thread/*`.** **Resolved (D2, R4-11):** M6r1 writes the initial header, conf header, `single.h` and eight files; M9.0 completes the header and moves the `thread_single` archive to `mk/rt_thread_single.mk`; M9d edits M6r1's files in place; M8b owns `posix`, `c11` and `common/{tcb,impl,prim}`; M9 owns `common/{ring,util}`.
17. **`cinclude` of `safec_thread.h`.** The plan relies on M2 translating the storage unions and `sc_task_fn`; the fallback is compiler-known opaque C types (D11).
18. **`c11` thread binding.** Resolved: M8b.
19. **`Error` satisfactions of `RecvErr`, `SendErr(T)`, `TryRecvErr`** wait for `std/error`.
20. **Test directives.** Resolved: M0's runner contract.
21. **`Task(s, R)` is "not `Send`" but `Sync` when `R: Sync`** (§3 table): implemented as written.
22. **Scope barrier versus the scope body's own `defer` blocks.** §4 orders wait, join, then local drops, but does not place the scope's defers. Implemented as: barrier, then defers, then drops (M5's pre-exit order); G20 tests it.
23. **`single` traps beyond `bindings.md` §2.6.** `send` on a full channel and a `select` with no ready arm, no `default`, no `timeout` and no deadline also trap. Implemented as one rule ("no other task can ever make it ready"), stated in `docs/concurrency.md` and tested (S18, G9).
