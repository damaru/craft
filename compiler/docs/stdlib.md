# SafeC Standard Library Status (`compiler/std/`)

Tracks the implementation and verification status of all **38** modules defined in `spec/stdlib.md` and `spec/lib/`.

> [!WARNING]
> All `checked-draft` modules below were authored during the M6 stdlib prototype pass and verified with **`safec check` only** (parse, resolve, typecheck, trait/coherence check, SIR lowering, and M5 borrowck). They are **NOT yet runtime-tested** and carry a `STATUS: EARLY DRAFT` header plus `REVISIT-M7-RULES` / `// TODO(M7-RULES):` annotations for the M7 rules/proofs pass and M8/M9/M10 runtime verification.

## Module Status Matrix (38 Total: 35 Green, 1 Pre-existing v1 Issue, 2 Blocked on M7)

| # | Module | File | Tier | Status | Notes / Known Issues |
|---|---|---|---|---|---|
| 1 | `std/error` | `compiler/std/error.sc` | T1 | `shipped-v1` | Green (`safec check`) |
| 2 | `std/encoding` | `compiler/std/encoding.sc` | T1 | `shipped-v1` | Pre-existing M5 borrowck `E001` on `dst: slice_mut(a, u8)` (CB-008) |
| 3 | `std/meta` | `compiler/std/meta.sc` | T1 | `shipped-v1` | Compiler-provided; green via importer |
| 4 | `std/target` | `compiler/std/target.sc` | T1 | `shipped-v1` | Compiler-provided; green via importer |
| 5 | `std/assert` | `compiler/std/assert.sc` | T1 | `checked-draft` | Updated with `assert_eq`/`assert_ne` (CB-007 workaround); green |
| 6 | `std/mem` | `compiler/std/mem.sc` | T1 | `checked-draft` | Green |
| 7 | `std/rw` | `compiler/std/rw.sc` | T1 | `checked-draft` | Green |
| 8 | `std/fmt` | `compiler/std/fmt.sc` | T1 | `checked-draft` | Manual 2-ptr fat pointer workaround for `dyn_mut` (CB-004); green |
| 9 | `std/utf8` | `compiler/std/utf8.sc` | T1 | `checked-draft` | Green |
| 10 | `std/cell` | `compiler/std/cell.sc` | T1 | `checked-draft` | Green |
| 11 | `std/slice` | `compiler/std/slice.sc` | T1 | `checked-draft` | Green |
| 12 | `std/hash` | `compiler/std/hash.sc` | T1 | `checked-draft` | `where Eq(T)` on `Hash` deferred pending `Eq(str(a))` in prelude (CB-011); green |
| 13 | `std/num` | `compiler/std/num.sc` | T1 | `checked-draft` | Green |
| 14 | `std/rand` | `compiler/std/rand.sc` | T1 | `checked-draft` | `shuffle` named `shuffle_slice` pending Q204 conflict (CB-010); green |
| 15 | `std/vec` | `compiler/std/vec.sc` | T2 | `checked-draft` | Green |
| 16 | `std/str` | `compiler/std/str.sc` | T2 | `checked-draft` | Green |
| 17 | `std/map` | `compiler/std/map.sc` | T2 | `checked-draft` | Green |
| 18 | `std/arena` | `compiler/std/arena.sc` | T2 | `checked-draft` | Green |
| 19 | `std/errobj` | `compiler/std/errobj.sc` | T2 | `checked-draft` | Green |
| 20 | `std/path` | `compiler/std/path.sc` | T2 | `checked-draft` | Green |
| 21 | `std/atomic` | `compiler/std/atomic.sc` | T2 | `checked-draft` | Green |
| 22 | `std/rc` | `compiler/std/rc.sc` | T2 | `checked-draft` | Green |
| 23 | `std/sync` | `compiler/std/sync.sc` | T3 | `checked-draft` | Binding-backed (`sc_mutex_*`, `sc_condvar_*`, `sc_rwlock_*`); green |
| 24 | `std/setjmp` | `compiler/std/setjmp.sc` | T1 | `checked-draft` | Compiler-provided; green via importer |
| 25 | `std/math` | `compiler/std/math.sc` | T1/T3 | `checked-draft` | Binding-backed (`sc_math_*`); green |
| 26 | `std/time` | `compiler/std/time.sc` | T1/T3 | `checked-draft` | Binding-backed (`sc_time_*`); green |
| 27 | `std/io` | `compiler/std/io.sc` | T3 | `checked-draft` | Binding-backed (`sc_stdio_*`, `sc_fs_*`), CB-013 workaround; green |
| 28 | `std/os` | `compiler/std/os.sc` | T3 | `checked-draft` | Binding-backed (`sc_os_*`, `sc_env_*`, `sc_sig_*`); green |
| 29 | `std/fs` | `compiler/std/fs.sc` | T3 | `checked-draft` | Binding-backed (`sc_fs_*`); green |
| 30 | `std/process` | `compiler/std/process.sc` | T3 | `checked-draft` | `Command.spawn` named `Command.launch` pending CB-014; green |
| 31 | `std/net` | `compiler/std/net.sc` | T3 | `checked-draft` | Binding-backed (`sc_net_*`); green |
| 32 | `std/cli` | `compiler/std/cli.sc` | T2/T3 | `checked-draft` | Pure `Cmd.parse` + binding-backed `parse_or_exit`; green |
| 33 | `std/log` | `compiler/std/log.sc` | T2/T3 | `checked-draft` | `log.error` named `log.err` pending CB-015; green |
| 34 | `std/test` | `compiler/std/test.sc` | T3 | `checked-draft` | Recoverable test harness; green |
| 35 | `std/dyn` | `compiler/std/dyn.sc` | T4 | `checked-draft` | `Dyn.null` named `Dyn.nil` pending CB-016; green |
| 36 | `std/json` | `compiler/std/json.sc` | T4 | `checked-draft` | Recursive-descent parser + serializer; green |
| 37 | `std/induct` | *(not yet created)* | T1 | `blocked-M7` | Blocked on M7 proof engine (`theorem` / `by proof`) |
| 38 | `std/derive` | *(not yet created)* | T1 | `blocked-M7` | Blocked on M7 generated Q178 proofs + multi-item `-> decl` quote macros |

## Verification Commands

- Check all 36 modules + early-draft/M7-RULES banners:
  ```sh
  sh compiler/tests/stdlib-check/check_all.sh
  ```
- Multi-module cross-import smoke test (all 35 green modules imported together):
  ```sh
  compiler/build/safec check compiler/tests/stdlib-check/ok_import_all.sc
  ```
- Compiler bugs & workarounds discovered during this pass: see `compiler/docs/stdlib-v2-compiler-bugs.md`.
