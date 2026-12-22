# M9 Structured Concurrency — Progress Report

Branch: `master` (completed after M6e, M7e & M8)
Reference: `spec/concurrency.md`, `spec/borrow-checker.md` §10.4

## Completed

| Stage | Scope | Files | Verification |
|---|---|---|---|
| **M9a** | Typing for `scope [timeout(d)]`, `start`, `spawn`, `select`; `Task(s, R)`, `Result(V, E)` error unification (`E317`), outside-scope (`E399`), `select` arm validation (`E316`), const ctors (`Atomic`/`Mutex`/`RwLock`/`Condvar.new`) | `src/sema/hir_build_expr.c`, `src/conc/conc.h`, `conc_type.c`, `conc_plugin.c`, `src/driver/cmd_check.c` | `sh tests/run.sh conc` 6/6 PASS, `hdrcheck` PASS, `qcheck` PASS |
| **M9b** | SIR lowering via `bld_register_ext` + `bld_scope_pre_exit` (`IN_SCOPE_ENTER`, `IN_TASK_START`, `IN_SCOPE_BARRIER`, `IN_SELECT` + `TM_SWITCH`) + `conc_ordering` pass slot (`CP_AFTER_ELAB`) | `src/conc/conc_sir.c` | `--dump-sir` verified (`scope_enter` / `task_start` / `scope_barrier`), `sir_verify` clean |
| **M9c** | C99 lowering for all 9 concurrency SIR intrinsics (`IN_SCOPE_ENTER`, `IN_SCOPE_BARRIER`, `IN_SCOPE_TAKE_ERR`, `IN_TASK_START`, `IN_TASK_JOIN`, `IN_TASK_CANCEL`, `IN_CHECKPOINT`, `IN_SLEEP`, `IN_SELECT`) emitting real `craft_thread.h` calls (`sc_scope_enter`/`exit`, `sc_task_start`/`join`/`cancel`, `sc_checkpoint`, `sc_sleep_ms`, `sc_select`) linked against `libsc_thread_posix.a -lpthread` / `single` | `src/conc/{conc_emit,conc_sir,conc_plugin}.c`, `src/lower/{intrin.{h,c},emit_call.c,emit_fn.c}`, `src/driver/{ccinv,unit_pipe,cmd_build}.c` | `tests/build/m9_conc_e2e/run.sh` PASS (`--strict-c` build & run, real `sc_scope_*`/`sc_select` symbols verified via `nm`), `build`: 23/0 |
| **M9d** | Full `single` thread binding (`sc_scope_*`, `sc_task_*`, `sc_mutex_*`, `sc_rwlock_*`, `sc_cond_*`, `sc_chan_*`, `sc_select`, `sc_atomic{8,16,32,64}_*`, deadlock traps) + POSIX thread binding (`libsc_thread_posix.a`) | `runtime/thread/single/{single_scope.c,single_sync.c,single_chan.c,atomic_ops.c}`, `mk/z_rt_single.mk`, `tests/runtime/test_thread_single.c` | `make test-rt-thread-single` & `make test-rt-thread-posix` PASS (ASan+UBSan+LSan) |

### Conformance & E2E Tests
- `compiler/tests/conc/` (8/8 PASS): `ok_scope_basic.craft`, `ok_select_basic.craft`, `ok_task_closure_thunk.craft` (strict C99 closure/fn-ptr task thunks), `err_atomic_ordering.craft` (`E318` constant atomic-ordering validation), `err_start_outside_scope.craft` (`E399`), `err_select_no_default_or_cancelled.craft` (`E316`), `err_select_dup_timeout.craft` (`E316`), `err_scope_result_err_mismatch.craft` (`E317`).
- `compiler/tests/build/m9_conc_e2e/run.sh` (PASS): end-to-end `scope` + `select` (with `sc_select_arm` channel-arm dispatch) compiled under `--strict-c`, linked, and executed.
