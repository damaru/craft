# Craft Standard Library Status (`compiler/std/`)

Tracks the implementation and verification status of the runtime units in
`compiler/std/` and their relationship to `spec/stdlib.md` / `spec/lib/`.

> [!NOTE]
> The 38 runtime units below are all directly `craft check`-clean and pass the
> `tests/stdlib/` script suite (isolated `--sci-dir` / `--out-dir` builds,
> hard assertions). The `STATUS: EARLY DRAFT` / `REVISIT-M7-RULES` headers are
> retained pending the M7 rules/proofs pass. `std/induct` and `std/derive`
> from `spec/stdlib.md` §5 are compile-time/proof modules and are still absent
> (blocked on M7).

## Module Status Matrix (38 runtime units)

Tiers and binding-backed status are defined by `spec/stdlib.md`; there is no
Tier 3 (Q171). "check + runtime" means a direct `tests/stdlib` fixture builds
and executes the module's public surface; "check + indirect runtime" means the
module is exercised through other modules' fixtures.

| # | Module | File | Status | Notes / Runtime coverage |
|---|---|---|---|---|
| 1 | `std/error` | `compiler/std/error.craft` | check + runtime | `ok_std_error`, `ok_std_user_error` |
| 2 | `std/encoding` | `compiler/std/encoding.craft` | check + runtime | `ok_std_encoding_{hex,base64,percent,int}` |
| 3 | `std/meta` | `compiler/std/meta.craft` | check + runtime | `ok_std_meta`, `ok_std_meta_macro`; compiler-provided types |
| 4 | `std/target` | `compiler/std/target.craft` | check + runtime | `ok_std_target`; compiler-provided |
| 5 | `std/assert` | `compiler/std/assert.craft` | check + runtime | `ok_std_assert*` |
| 6 | `std/mem` | `compiler/std/mem.craft` | check + runtime | `ok_std_mem` |
| 7 | `std/rw` | `compiler/std/rw.craft` | check + indirect runtime | exercised through `io`, `fmt`, `fs`, `process` |
| 8 | `std/fmt` | `compiler/std/fmt.craft` | check + runtime | `ok_std_fmt`; SIR lowering + trait objects |
| 9 | `std/utf8` | `compiler/std/utf8.craft` | check + runtime | `ok_std_utf8` |
| 10 | `std/cell` | `compiler/std/cell.craft` | check + indirect runtime | used by `std/dyn`/`std/json` |
| 11 | `std/slice` | `compiler/std/slice.craft` | check + indirect runtime | used through `str`/`fmt`/`io` |
| 12 | `std/hash` | `compiler/std/hash.craft` | check + runtime | `ok_std_hash_vectors`, `ok_std_hash_generic`, `ok_std_core_modules`; generic `log_of`/`hash_with`/`write_*` covered |
| 13 | `std/num` | `compiler/std/num.craft` | check + runtime | `ok_std_num_p2` |
| 14 | `std/rand` | `compiler/std/rand.craft` | check + runtime | `ok_std_core_modules` |
| 15 | `std/vec` | `compiler/std/vec.craft` | check + runtime | `ok_std_vec` (value/index/iter/consuming iteration) |
| 16 | `std/str` | `compiler/std/str.craft` | check + indirect runtime | exercised through `fmt`, `json`, `io` |
| 17 | `std/map` | `compiler/std/map.craft` | check + indirect runtime | exercised through `cli`/`log`/containers |
| 18 | `std/arena` | `compiler/std/arena.craft` | check + runtime | `ok_std_arena` |
| 19 | `std/errobj` | `compiler/std/errobj.craft` | check + runtime | `ok_std_errobj` |
| 20 | `std/path` | `compiler/std/path.craft` | check + runtime | `ok_std_path` |
| 21 | `std/atomic` | `compiler/std/atomic.craft` | check + indirect runtime | used by `sync`/`rc` |
| 22 | `std/rc` | `compiler/std/rc.craft` | check (`craft check`) | no direct runtime fixture yet |
| 23 | `std/sync` | `compiler/std/sync.craft` | check + runtime | `ok_std_sync`; binding-backed (`sc_mutex_*`, `sc_cond_*`, `sc_rwlock_*`, `sc_chan_*`) |
| 24 | `std/setjmp` | `compiler/std/setjmp.craft` | check (`craft check`) | compiler-provided intrinsic; needs target `c_setjmp` |
| 25 | `std/math` | `compiler/std/math.craft` | check + runtime | `ok_std_math`, `ok_std_math_p2`; binding-backed (`sc_math_*`) |
| 26 | `std/time` | `compiler/std/time.craft` | check + runtime | `ok_std_time`; binding-backed (`sc_time_*`, `c_time`) |
| 27 | `std/io` | `compiler/std/io.craft` | check + runtime | `ok_std_io`, `ok_std_io_streams`; standard streams use C stdio (`cinclude`), files `sc_fs_*`, print lock `sc_stdio_*` |
| 28 | `std/os` | `compiler/std/os.craft` | check + runtime | `ok_std_os`; binding-backed (`sc_os_*`, `sc_env_*`, `sc_sig_*`) |
| 29 | `std/fs` | `compiler/std/fs.craft` | check + runtime | `ok_std_fs`; binding-backed (`sc_fs_*`) |
| 30 | `std/process` | `compiler/std/process.craft` | check + runtime | `ok_std_process`; binding-backed (`sc_proc_*`) |
| 31 | `std/net` | `compiler/std/net.craft` | check + runtime | `ok_std_net` (address surface); binding-backed (`sc_net_*`) |
| 32 | `std/cli` | `compiler/std/cli.craft` | check + runtime | `ok_std_cli` |
| 33 | `std/log` | `compiler/std/log.craft` | check + runtime | `ok_std_log` |
| 34 | `std/test` | `compiler/std/test.craft` | check + runtime | `ok_std_test` |
| 35 | `std/dyn` | `compiler/std/dyn.craft` | check + runtime | `ok_std_dyn`, `ok_std_dyn_literals`; includes host vtable dispatch, dynamic literals and `Dyn` indexing |
| 36 | `std/json` | `compiler/std/json.craft` | check + runtime | `ok_std_json` |
| 37 | `std/poll` | `compiler/std/poll.craft` | check + runtime | `ok_std_poll`, `ok_std_poll_poller`; `Poller` timeout/modify/deregister/readiness |
| 38 | `std/proof` | `compiler/std/proof.craft` | check + runtime | `ok_std_proof` |

### Not yet present (spec catalogue, compile-time/proof modules)

| Module | Status | Reason |
|---|---|---|
| `std/induct` | blocked-M7 | proof engine (`theorem` / `by proof`) |
| `std/derive` | blocked-M7 | generated Q178 proofs + multi-item `-> decl` quote macros |

## Verification Commands

- Direct `craft check` of all 38 units + header conventions:
  ```sh
  sh compiler/tests/stdlib-check/check_all.sh
  ```
- Multi-module cross-import smoke test (all 38 units):
  ```sh
  compiler/build/craft check compiler/tests/stdlib-check/ok_import_all.craft
  ```
- Runtime script suite (isolated sci/out dirs, exact stdout/exit checks):
  ```sh
  sh compiler/tests/run.sh -j 4 stdlib
  ```

Known remaining gaps are tracked in `compiler/docs/stdlib-v3-issues.md`.
