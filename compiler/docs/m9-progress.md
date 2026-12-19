# M9 Structured Concurrency — Progress Report

Branch: `m9-conc` (`7ccf304`, in `/home/damaru/Projects/safec-stdlib-2`)
Reference: `spec/concurrency.md`, `spec/borrow-checker.md` §10.4

## Completed

| Stage | Scope | Files | Verification |
|---|---|---|---|
| **M9a** | Typing for `scope [timeout(d)]`, `start`, `spawn`, `select`; `Task(s, R)`, `Result(V, E)` error unification (`E317`), outside-scope (`E399`), `select` arm validation (`E316`), const ctors (`Atomic`/`Mutex`/`RwLock`/`Condvar.new`) | `src/sema/hir_build_expr.c`, `src/conc/conc.h`, `conc_type.c`, `conc_plugin.c`, `src/driver/cmd_check.c` | `sh tests/run.sh conc` 6/6 PASS, `hdrcheck` PASS, `qcheck` PASS |
| **M9b** | SIR lowering via `bld_register_ext` + `bld_scope_pre_exit` (`IN_SCOPE_ENTER`, `IN_TASK_START`, `IN_SCOPE_BARRIER`, `IN_SELECT` + `TM_SWITCH`) + `conc_ordering` pass slot (`CP_AFTER_ELAB`) | `src/conc/conc_sir.c` | `--dump-sir` verified (`scope_enter` / `task_start` / `scope_barrier`), `sir_verify` clean |
| **M9d** | Full `single` thread binding (`sc_scope_*`, `sc_task_*`, `sc_mutex_*`, `sc_rwlock_*`, `sc_cond_*`, `sc_chan_*`, `sc_select`, `sc_atomic{8,16,32,64}_*`, deadlock traps) | `runtime/thread/single/{single_scope.c,single_sync.c,single_chan.c,atomic_ops.c}`, `mk/z_rt_single.mk`, `tests/runtime/test_thread_single.c` | `make test-rt-thread-single` PASS (ASan+UBSan+LSan) |

### Conformance Tests (`compiler/tests/conc/`)
- `ok_scope_basic.sc`, `ok_select_basic.sc`
- `err_start_outside_scope.sc` (`E399`), `err_select_no_default_or_cancelled.sc` (`E316`), `err_select_dup_timeout.sc` (`E316`), `err_scope_result_err_mismatch.sc` (`E317`)

## Remaining
- Full `start`/`spawn` closure capture lowering for borrowck `E001`/`E017`/`E304` end-to-end tests and `E318` constant ordering validation once `std/atomic.sc` / `std/sync.sc` are wired.
- M9c C99 lowering (`intrin_register_emit` for `IN_SCOPE_*`, `IN_TASK_*`, `IN_SELECT` — waits on M6c2/M6e).
- M9d `single` thread binding (`runtime/thread/single/`).
- `std/atomic.sc` & `std/sync.sc` full runtime wiring + `book/examples/ch-11/`.
