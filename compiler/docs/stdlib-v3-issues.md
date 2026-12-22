# `compiler/std/` sweep — issues to fix (stdlib-v3)

Date: 2026-12-20
Scope: `compiler/std/*.craft` (38 units, 10,790 lines), `compiler/tests/stdlib/`,
`compiler/tests/stdlib-check/`, and `compiler/docs/stdlib.md`.
Method: `craft check` on every unit, `tests/run.sh stdlib`, API diff against
`spec/lib/*.md`, and extern-vs-runtime symbol/signature comparison against
`spec/bindings.md` and `runtime/include/*.h`.

Runtime coverage today: only 10 script tests in `tests/stdlib/`, exercising 6
modules (`error`, `encoding`, `meta`, `assert`, `rand`, `hash`). Every
binding-backed module is `craft check`-only.

---

## P0 — currently broken

### 1. `std/fmt.craft` fails `craft check`

- `std/fmt.craft:332-333` — `E002: write of moved value self`.
  `const res: Result(void, FmtErr) = v.format(self);` moves `self`, then
  `self.cur_spec = saved;` uses it again. Fix the call/reborrow or the
  borrow-checker handling of `^Formatter` passed to a requirement operation.

### 2. `std/poll.craft` fails `craft check`

- `std/poll.craft:21` — `E002: use of moved value fds`.
  `sc_poll_wait(raw_ptr(fds), fds.len, ...)` moves `fds` in `raw_ptr` before
  reading `fds.len`. Save `const n: usize = fds.len;` first.

### 3. `std/poll.craft` is not implemented to its proposal

- `sc_poll_wait` is declared only in `runtime/include/craft_poll.h`; there is
  **no definition** anywhere in `runtime/` or `src/` → link failure for any
  user that calls it.
- `spec/proposals/concurrency-io-readiness-and-deadlines.md` specifies
  `Poller`, `PollEvent`, `Interest`, `PollFd`, `Poller.new`, `register`,
  `modify`, `deregister`, `wait -> Result(usize, IoErrOrCancelled)`,
  `Option(u64)` timeout, and cancellation wake-up. Current `poll.craft` is a bare
  `wait(^[]PollFd, timeout_ms: u64) -> i32` with no `Poller` and no cancellation.
- The proposal says to add `spec/lib/poll.md` and a `spec/bindings.md` entry;
  neither exists.
- `poll.craft` has no `STATUS: EARLY DRAFT` / `REVISIT-M7-RULES` header, is absent
  from `tests/stdlib-check/check_all.sh`, and is absent from
  `compiler/docs/stdlib.md`.

### 4. `std/meta.craft` fails direct `craft check`

- `std/meta.craft:40-41` — `E308: 'ident' is not a type` for `Field.id` and
  `Variant.id`. It only appears to pass because `check_all.sh` checks
  `meta.craft` through `include(std/meta.craft)` (the compiler-provided path).
  Either the compiler must accept these compile-time types here, or the check
  script must stop masking the direct failure.

---

## P1 — binding ABI drift vs `spec/bindings.md` / `runtime/`

Every binding-backed draft declares externs that do not match the implemented
runtime headers. These pass `craft check` but will not link, or will call with
the wrong ABI.

| Module | Problem |
|---|---|
| `vec.craft`, `arena.craft`, `rc.craft` | `sc_rt_alloc`, `sc_rt_realloc`, `sc_rt_free` are declared nowhere in `runtime/` or `src/`. |
| `io.craft` | `sc_stdio_read/write/flush` do not exist. `sc_fs_open/close/read/write` use old signatures (`c_int` fd, no `cancellable`/handle args) conflicting with `runtime/include/craft_os.h` (`sc_handle_t`, `int cancellable`, `size_t *got`). Missing `sc_stdio_lock/unlock`. |
| `os.craft` | `sc_env_count`, `sc_env_entry`, `sc_env_unset` do not exist (runtime has `sc_env_each`, `sc_env_remove`). `sc_os_argv` prototype is wrong (runtime returns `const uint8_t *`). `sc_sig_watch/unwatch/take/wait` have mismatched pointer types/return conventions (`int *id` vs `ptr usize`, etc.). `sc_os_exit`, `sc_os_abort`, `sc_slice_from_raw_u8` do not exist. Verify `sc_os_cwd`'s `need` vs length-written semantics. |
| `fs.craft` | `sc_fs_flush` (runtime `sc_fs_sync`), `sc_fs_canonicalize` (runtime `sc_fs_realpath`), `sc_fs_stat` layout (`sc_stat *out` vs four out params), `sc_fs_dir_*` (`sc_dir_t`/`sc_dirent` vs `ptr void`), and `sc_fs_open/close/read/write` signatures all differ; `sc_fs_read/write` lack `cancellable`. |
| `net.craft` | `sc_net_tcp_*`, `sc_net_read/write`, `sc_net_udp_send_to/recv_from`, `sc_net_udp_bind` do not exist; runtime has `sc_net_listen/accept/connect/recv/send/udp_bind/recvfrom/sendto` with `sc_sockaddr`, `sc_handle_t`, timeout/cancellable arguments. `sc_net_close` return type differs (`void` vs `int`). |
| `process.craft` | Old flat `sc_proc_spawn/wait/try_wait/kill` signatures vs runtime `sc_proc_spawn(const sc_proc_spec *, sc_child_t *, sc_handle_t pipes[3], uint32_t *pid)` and timeout/cancellable waits; `sc_proc_pipe_read/write/close` do not exist. |
| `time.craft` | `sc_time_monotonic_ns`, `sc_time_wall_ns`, `sc_time_cpu_ns` do not exist; runtime exports `sc_time_mono(uint64_t *, uint32_t *)`, `sc_time_wall(int64_t *, uint32_t *, uint32_t *)` and local-offset support. |
| `sync.craft` | `sc_mutex_try_lock` vs runtime `sc_mutex_trylock`; `sc_rwlock_unlock` vs `sc_rwlock_read_unlock`/`sc_rwlock_write_unlock`; `sc_chan_new` returns `ptr void` with `(elem_size, cap)` instead of `int` with an out pointer and `elem_align`; `sc_chan_*` signatures differ. |
| `atomic.craft` | `sc_atomic_is_lock_free` does not exist (runtime has per-width `sc_atomicN_is_lock_free(void)`). All `Atomic(T)` operations hardcode `sc_atomic64_*` instead of 8/16/32/64 dispatch. `sc_atomic64_cas` returns `int` at runtime vs `bool`. |
| `dyn.craft` | All `sc_dyn_list_*`, `sc_dyn_map_*`, `sc_dyn_str_*`, `sc_dyn_map_entry`, `sc_dyn_str_view`, `sc_slice_from_raw_u8` come from an old pointer-based API; `runtime/include/craft_dyn.h` uses `sc_dyn` by value and different functions. `sc_gc_alloc` is declared with 2 args but runtime has `void *sc_gc_alloc(size_t n)`. |
| `str.craft` | `sc_slice_from_raw_u8` does not exist. |
| `math.craft` | Used wrappers match `craft_math.h`; the module only wraps a subset of the binding surface (see P2). |

---

## P2 — spec surface gaps (draft modules are far from `spec/lib/*.md`)

Public-API diff against `spec/lib/*.md`; these are missing or renamed public
names, beyond the P1 binding blockers:

- `log`: nearly all of the spec (`Logger`, `Record`, `Field`, `Filter`,
  `WriterSink`, `format_text`, `format_json`, `kv_*`, `init`, `flush`,
  `Level.name/parse`, `emit*`, `enabled`, `max_level`, `LogErr`).
- `cli`: `Arg`, `ArgKind`, `FromArg`, `Cmd.add`, `usage`, `help_text`,
  `version`, `subcommand`, `subcommand_optional`, `parse_args`.
- `fs`: `list_dir`, `metadata`, `mkdir_all`, `remove_dir_all`, `symlink`,
  `read_link`, `hard_link`, `set_permissions`, `try_exists`, `TempDir`,
  `OpenOptions` methods, `File` methods (`close`, `len`, `sync_*`, `read_at`,
  `write_at`, `try_clone`, ...).
- `net`: address methods (`parse`, `to_string`, `is_loopback`, `segments`,
  ...), `LOCALHOST_V4`/`LOCALHOST_V6`, `UNSPECIFIED_V4`, `NetErr`, `Shutdown`,
  `ReadHalf`/`WriteHalf`, timeout and address methods on streams/sockets.
- `path`: entire `Path`/`PathBuf`/`Component`/`Components` API is absent; only
  free helpers exist.
- `process`: `Child.id`, `kill_and_wait`, `terminate`, `wait_timeout`,
  `wait_output`; `Command.args/env/env_clear/env_remove/output`; `has_shell`,
  `shell`.
- `time`: many `Duration` names (`new`, `from_ms`, `from_ns`, `as_ms`,
  `checked_*`, `sat_*`, ...), `DateTime` methods (`validate`, `weekday`,
  `day_of_year`, `write_rfc3339`, ...), `SystemTime` methods, `SystemTimeErr`,
  `UNIX_EPOCH`, `ZERO`, `MAX`.
- `json`: `ParseOpts`, `default_opts`, `parse_str`, `parse_with`,
  `stringify_pretty`, `try_stringify`, `write_into`, `IntOverflow`.
- `dyn`: `DynFn`, `DynIter`, `HostVtable`, `DynStr`, `DynTag`, `DynErrKind`,
  `Dyn.from`, `at/call/has/keys/len/...`, arithmetic/equality helpers.
- `str`: `split`, `split_once`, `lines`, `Lines`, `join`, ASCII helpers,
  `Bytes`, `CString.from_string`, `String.from_bytes`, `String.from_utf8_lossy`,
  `String.into_cstring`, `String.try_format`, `String.format`.
- `map`: `Set(K)` and iterators (`MapIter`, `MapKeys`, `MapValues`,
  `SetIter`, ...).
- `math`: `FloatClass`, `classify`, `to_bits`/`from_bits`, `copysign`,
  `fmin`/`fmax`/`fmod`/`fma`, `frexp`/`ldexp`/`modf`, `exp2`/`expm1`/`log1p`,
  `sinh`/`cosh`/`tanh`/`asinh`/`acosh`/`atanh`, `powi`, `sin_cos`,
  `to_radians`/`to_degrees`, `round_even`, `is_normal`, `is_sign_negative`,
  `fclamp`.
- `slice`: `chunks_mut`, `split_at_mut`, `par_chunks`.
- `arena`: `alloc_slice`, `try_alloc_slice`.
- `test`: `require*`, `fail`, `skip`, `check_at`, `check_eq_at`,
  `expect_near`, `seed`.
- `sync`: `Condvar.wait_while`, `MutexGuard.unlock`.
- `errobj`: `here`, `ErrObj.new/code/cause/file/line/from_errno/from_error`.
- `hash`: `SipHash13`, `SipHash24`, `Sha256.reset`, `ct_eq`, `hash_with`,
  `log_of`.
- `num`: `parse_int`, `parse_int_radix`, `sat_float_to_int`,
  `try_float_to_int`.
- `vec`: `VecIntoIter`.
- `os`: `exe_path`, `home_dir`, `hostname`, `temp_dir`, `set_cwd`, `RawPrev`.
- `io`: `flush_stdout`, `Lines`, `Printer`, `read_to_end`, `try_print`,
  `try_println`.

### Missing modules

- `std/derive.craft` and `std/induct.craft` are specified in `spec/lib/` and the
  catalogue (`spec/stdlib.md`) but do not exist. `compiler/docs/stdlib.md`
  lists both as `blocked-M7`.
- `spec/lib/poll.md` does not exist despite the adopted proposal requiring it.

### Renamed/extra names

Extra names exist (`Dyn.nil`, `Command.launch`, `log.err`,
`rand.shuffle_slice`, plus implementation helpers such as `fmt_u32`, `vec_drop`,
`CountWriter`, `ByteLog`, `NullSink`, `StderrSink`). The four spec-vs-language
renames were aligned in `spec/lib/`, but `compiler/docs/stdlib.md` and
`compiler/docs/stdlib-v2-compiler-bugs.md` still describe them as pending
workarounds.

---

## P3 — tests, tooling, documentation

- **Runtime coverage**: `sh compiler/tests/run.sh stdlib` is 10/10 but covers
  only 6 modules. No runtime test exists for any binding-backed module.
  `craft build` probes for `vec`, `time`, and `io` currently fail with
  `E600-slice` lowering errors before linking.
- **`compiler/tests/stdlib-check/check_all.sh`**:
  - omits `poll.craft` and `proof.craft`;
  - checks `meta`, `target`, `setjmp` through `include(...)`, masking the
    direct-check `E308` failure in `meta.craft`;
  - its `V1_MODS` exemption lets `encoding`, `error`, `meta`, `target` (and
    `poll`, which is simply not listed) skip the `STATUS: EARLY DRAFT` /
    `REVISIT-M7-RULES` header checks.
- **`compiler/docs/stdlib.md` is stale**:
  - says 38 modules / 36 green / 2 blocked, never mentions `poll` or `proof`;
  - claims `fmt` is green while it fails `craft check`;
  - still describes the CB-004 manual fat-pointer workaround for `fmt` and
    lists `shuffle_slice`/`launch`/`err`/`nil` as pending CB workarounds;
  - uses Tier 3 columns though `spec/stdlib.md` removed Tier 3.
- **Ignored `.crafti` artifacts**: generated `compiler/std/*.crafti` files exist in
  the working tree (`*.crafti` is gitignored). `craft check` of the import-all
  smoke test passes through `include` even while direct
  `craft check compiler/std/fmt.craft` fails, so the two verification paths
  disagree. Verify with fresh interfaces / `--force` rather than relying only
  on the import smoke test.
- **`ok_import_all.craft`** does not import `poll.craft` or `proof.craft`.

---

## Suggested fix order

1. Fix the three check failures (`fmt.craft`, `poll.craft`, `meta.craft`/check script).
2. Reconcile every extern declaration in
   `std/{io,fs,os,process,net,time,sync,atomic,dyn,str,vec,arena,rc}.sc`
   against `spec/bindings.md` and `runtime/include/*.h`; add the missing
   runtime implementations (`sc_poll_wait`, allocation wrappers, etc.).
3. Update `check_all.sh`, `ok_import_all.craft`, and `compiler/docs/stdlib.md`;
   add per-module build/runtime tests as modules become lowerable.
4. Fill the public API gaps module by module against `spec/lib/*.md`
   (start with `log`, `cli`, `path`, `fs`, `net`, `time`, `json`); decide
   whether `std/proof.craft` and `std/poll.craft` belong in the catalogue and
   `spec/lib/`.

---

## Status after P0 pass (2026-12-20)

### Fixed

- **P0.1 `std/fmt.craft`** — `put_with` now passes `^(*self)` to `v.format`
  (`compiler/std/fmt.craft:332`); direct `craft check` passes.
- **P0.2/P0.3 `std/poll.craft`** — moved-slice read fixed by capturing `len`
  before the pointer; `sc_poll_wait` implemented in
  `compiler/runtime/craft_poll.c` and linked into native `libcraft.a` via
  `compiler/mk/runtime.mk`; header conventions added; added to
  `tests/stdlib-check/check_all.sh` and `ok_import_all.craft`.
  The flat `wait` surface remains; the full `Poller`/`PollEvent`/`Interest`
  cancellation API from the proposal is still a follow-up (the proposal's
  `IoErrOrCancelled` type is also not specified in `spec/lib/`).
- **P0.4 `std/meta.craft` direct check** — compiler type elaboration now lets a
  prelude compile-time refinement type (`ident`, `expr`, ...) win over a
  same-named non-type declaration in type position
  (`compiler/src/sema/hir_build_ty.c`); direct `craft check std/meta.craft`
  passes and `check_all.sh` checks every unit directly (no `include` wrapper).
- **Zero-initialized locals** — found by the new `std/math` runtime test:
  `var acc: [8]f64;` lowered to an uninitialized C array despite §6.1 Q29/Q52.
  `compiler/src/lower/emit_stmt.c` now emits `= {0}` for declarations without
  an initializer.
- **Native math runtime** — `runtime/math/core/*.c` and
  `runtime/math/exact/*.c` are now linked into native `libcraft.a`, so
  `std/math` builds and runs.

### Runtime tests added

| Test | Module(s) |
|---|---|
| `ok_std_poll` | `std/poll` (timeout on ignored handle, readiness on stdin; harness gained `--stdin`) |
| `ok_std_math` | `std/math` (exact ops, transcendentals, predicates, `sum`/`dot`) |
| `ok_std_target` | `std/target` (constant ranges, `USIZE_BITS == PTR_BITS`, hosted stdio capability) |
| `ok_std_proof` | `std/proof` (descriptor names, verdict tags) |
| `ok_std_check_all` | runs direct `craft check` for all 38 `compiler/std/*.craft` |

Existing runtime tests: `ok_std_error`, `ok_std_encoding_{hex,base64,percent,int}`,
`ok_std_assert*`, `ok_std_meta*`, `ok_std_core_modules` (`rand` + `hash`),
`ok_std_user_error`.

### Still blocked on compiler lowering (runtime tests not yet possible)

The remaining 29 modules fail `craft build` before execution because lowering
still lacks generic item/method lowering and several SIR/HIR constructs:

- `E600-slice` generic calls / unsupported constructs: `vec`, `str`, `map`,
  `slice`, `cell`, `arena`, `rc`, `sync`, `hash`, `rand` (probe), `fmt`, `rw`,
  `io`, `fs`, `os`, `path`, `net`, `process`, `cli`, `dyn`, `json`, `errobj`,
  `log`, `test`, `time`, `num`, `utf8`.
- `setjmp` builds but the imported intrinsic is emitted as a plain C call and
  lacks `#include <setjmp.h>`.
- `mem`/`arena` expose duplicate C method names (`sc_M4used`, `sc_M7message`)
  because method mangling dropped the receiver type.

These need compiler work (monomorphised generic lowering, SIR construct
coverage, method C-name receiver qualification) before per-module runtime
fixtures can pass; `check_all.sh` covers their compile-time surface in the
meantime.

---

## Status after P1 pass (2026-12-20)

Committed as `16c597b` (`fix(std): align P1 stdlib bindings to runtime ABI`).

### P1 ABI drift fixed

- **Allocation (`vec`, `arena`, `rc`, `str`)** — added native runtime helpers
  in `compiler/runtime/craft_rt.c`: `sc_rt_alloc`, `sc_rt_realloc`,
  `sc_rt_free` (checked multiplication, prefix-preserving resize) and
  `sc_slice_from_raw_u8` (ptr+len layout). Covered by new `test_rt` cases.
- **`std/io.craft`** — extern declarations aligned to `runtime/include/craft_os.h`
  (`sc_stdio_lock`/`unlock`, `sc_fs_open`/`close`/`read`/`write`/`sync` with
  `sc_handle_t`, out-parameters and `cancellable`); file helpers call the real
  `sc_fs_*` ABI. Standard-stream writes use direct descriptor I/O; flush is a
  no-op rather than `fsync` on stdout/stderr.
- **`std/fs.craft`** — `sc_fs_sync`/`sc_fs_realpath`/`sc_fs_stat` (`ScStat` layout)
  and `sc_fs_dir_*` (`ScDirent` layout, `sc_dir_t` 64-byte handle) aligned to
  the runtime; file-kind codes fixed to runtime order (`File=0`, `Dir=1`,
  `Symlink=2`); `Metadata.modified_ns` now converts seconds + nanoseconds.
- **`std/os.craft`** — `sc_os_argv` pointer return, `sc_env_each` iteration and
  `sc_env_remove`, signal signatures, `sc_platform_abort`; signal variant
  indices fixed to `0..8` matching runtime bit positions and
  `sc_sig_take`/`sc_sig_wait` returns; `Signals` tracks a separate `active`
  flag so valid watch id `0` unwatches correctly.
- **`std/time.craft`** — `Instant.now`/`SystemTime.now` use `sc_time_mono` and
  `sc_time_wall`; `cpu_time` uses C `clock()`.
- **`std/net.craft`** — sockaddr layout matches `sc_sockaddr` (private
  `SockAddr`), calls `sc_net_listen`/`accept`/`connect`/`recv`/`send`/
  `udp_bind`/`recvfrom`/`sendto`/`resolve`/`close` with timeout/handle ABI.
- **`std/process.craft`** — private `ScProcSpec`/`ScBytes` match
  `sc_proc_spec`; spawn/wait/try_wait/kill/detach use `sc_child_t` handles and
  pipe I/O uses `sc_fs_read`/`write`/`close`; `Stdio` codes fixed to
  `SC_STDIO_INHERIT=0`, `SC_STDIO_NULL=1`, `SC_STDIO_PIPED=2`; public
  `Command.launch`/`Command.status` signatures restored.
- **`std/sync.craft`** — `sc_mutex_trylock`, separate `sc_rwlock_read_unlock` /
  `sc_rwlock_write_unlock`, `sc_chan_new` out-pointer + `elem_align`.
- **`std/atomic.craft`** — per-width `sc_atomic8/16/32/64_*` dispatch for
  load/store/swap/cas/fetch ops, per-width `is_lock_free`, `cas` returns
  `c_int` as the runtime declares.
- **`std/dyn.craft`** — rewritten to the real `craft_dyn.h` by-value `sc_dyn` API
  and `craft_gc.h` `sc_gc_alloc(size)`; `Dyn` layout matches `sc_dyn`
  (`tag:u32`, `aux:u32`, union payload).
- **`std/rw.craft`** — `IoErr.from_status` now maps the spec's `SC_E_*` numbers
  (1=NotFound, 2=PermissionDenied, 3=AlreadyExists, 7=InvalidInput,
  8=Interrupted, 9=WouldBlock, 10=TimedOut, 11=BrokenPipe, 18=Cancelled) and
  accepts the negative status the bindings return.

### P1 verification

- `tests/unit/test_rt.c`: added `test_stdlib_rt` covering `sc_rt_alloc`,
  `sc_rt_realloc` (prefix preservation, zero-count handling), `sc_rt_free` and
  `sc_slice_from_raw_u8`.
- `sh compiler/tests/stdlib-check/check_all.sh`: **38/38** modules pass direct
  `craft check`.
- `sh compiler/tests/run.sh stdlib`: **15 passed, 0 failed**.

### Still open after P1

- Runtime *module* tests for the 29 binding/generic-heavy modules listed above
  remain blocked on compiler lowering (`E600-slice`, generic method lowering,
  duplicate C method names, setjmp intrinsic/header); the ABI changes are
  verified by `craft check` plus the native `test_rt` helper tests, not yet by
  end-to-end module execution.
- `std/io` standard streams currently write/read descriptors through
  `sc_fs_*` rather than the C `stdio` objects described in `spec/lib/io.md`
  §9, because the C99 prelude table has no `fread`/`fwrite`/`fseek` entries
  yet.
- The full `std/poll` `Poller`/`PollEvent`/`Interest` cancellation API from the
  proposal remains a follow-up (flat `wait` is implemented and tested).

---

## Bugs reported in `examples/BUGS.md` (triaged into this list)

Source: `examples/BUGS.md`, found while rewriting the standalone examples toward
100% safe Craft. These are additional compiler/lowering and stdlib gaps; they
are not all fixed by the P0/P1 passes above.

| # | Area | Issue | Status / relation to this list |
|---|---|---|---|
| E1 | `std/fmt.craft` lowering | `examples/print` and `examples/print-types` pass `craft check` but fail `craft build` with `E600-slice: call to generic function 'format' is not lowered yet`. Only the safe `String.format`/`io.println` path is blocked; no safe way to print a computed integer exists without an `unsafe` foreign declaration. The located gap is `lower/emit_expr.c` `ex_call`: unlike `emit_call_direct` in `lower/emit_call.c`, it has no monomorphization handling and bails when `lv_fn_needs_mono()` is true (fmt/Formatter lifetime-parameterized generic method / `String.format`). | Open compiler-lowering work. Related to the P0.1 `fmt.craft` borrow fix (check-only) and the `E600-slice` blocker listed above. Repro direction from BUGS.md: start from passing repro C/D and morph toward `Formatter(a: lifetime)` / `String.format`. |
| E2 | `std/io.craft`, `std/fs.craft` | `examples/cat` checks clean but `build` fails inside stdlib with `E300: cannot unify 'mut(_, File)' with 'mut(_, W)'` at `fs.craft:385` and `E300: cannot unify 'mut(_, Stdout)' with 'mut(_, W)'` at `io.craft:262,263,268,269,274,279` (calls to `rw.write_str`/`write_all`/`copy_all`). Also exposes a check/build inconsistency: `check` does not catch what lowering surfaces. | **Fixed in wave 2 (2026-12-20):** function-owned `T: type` parameters are now indexed in the M4 `Generics` layout in both `ty_param_index` and `m3_param_index` (only single-parameter functions had worked by index-0 accident), method C names include their receiver type even for interface stubs, requirement-operation calls on `T` bind the designator as a type argument and resolve own generic params from the call, and bound generic functions infer their type params from value arguments. `std/io`/`std/fs` now build cleanly once the sibling-owned `fmt.craft`/dyn lowering lands; see the wave-2 status section below. |
| E3 | `std/hash.craft` | `examples/map` fails with `E508: 'consistent' is not a law of requirement 'Hash'`. `std/hash.craft` declares `pub requirement Hash(T) where Eq(T)` with no laws (`// TODO(M7-RULES): Attach Hash consistency law in M7`), although `spec/lib/hash.md` and the example use `law consistent`. | Open stdlib/M7 gap. Add the Hash consistency law to `std/hash.craft` (or reconcile with the spec). |
| E4 | const generics | `examples/tensor` is a deliberate spec stress test (`❌ expected`): 10 errors covering const type params as values (`for k in 0..R` → `E308`), const-type-param values/arguments (`E511`/`E308`), const-param arithmetic width (`u64` vs `usize`), and `Ok(())` / zero-element tuple handling (`E399`, `E319` `void` payload). | **Fixed (wave 2, Q205, SI-105):** all listed compiler gaps are closed; `examples/tensor` now reports only its own missing `Index.has` binding (`E508`, rules.md B.5). See “Status after wave2 const-generic fixes” below. |
| E5 | `examples/json_rpc` | `craft check` reports 8 errors: missing local module `http_client.craft` (`E200`, described as example-local but never shipped) and unresolved `Dyn`/`String`/`Vec`/`http` names once it resolves. Also needs a decision on whether `pragma(dynamic)` auto-imports `Dyn` or the example must import it explicitly. | Open example/tooling gap: ship a minimal `http_client.craft` over `std/net.craft` and clarify `Dyn` scoping for `pragma(dynamic)`. |

### Suggested priority from `examples/BUGS.md`

1. **E2** — generic `mut(W)` inference for `rw.write_str`/`write_all`/`copy_all`,
   and make `craft check` validate imported unit bodies the way `build` does
   (blocks all safe I/O).
2. **E1** — lower `std/fmt.craft` and generic `format` dispatch (blocks safe
   integer printing).
3. **E3** — add the `Hash` consistency law to `std/hash.craft` (M7).
4. **E5** — ship minimal `http_client.craft`; clarify `pragma(dynamic)` / `Dyn`
   scoping.
5. **E4** — const-generic stress items remain expected compiler gaps (Q205).

---

## Status after wave1 spec/hash/poll/E5 fixes (2026-12-20)

- **E3 `std/hash.craft`** — added the `Hash` consistency law required by
  `spec/lib/hash.md` (`law consistent(a, b, h) -> eq(ByteLog, log_of(a), log_of(b))`)
  with `ByteLog` equality, `log_of`, and `law consistent by test(sample(256))`
  on every `Hash` satisfaction. `examples/map` now checks clean of E508.
  Also added the P2 hash surface: `Hasher.keyed`, `SipHash13`, `SipHash24/13`
  `keyed`/`from_key`/one-shot forms, `Sha256.reset`, `ct_eq`, `write_u8/u32/u64/str`,
  `hash_with`, and fixed `Fnv1a64.keyed` (ignores the key), `hash_bytes`/`hash_str`
  (`mix64(fnv1a64(...))`).
- **`std/poll.craft`** — implemented `Poller`, `PollEvent`, `Interest`, `PollFd`,
  `PollErr`/`PollErrKind`, `Poller.new/register/modify/deregister/wait`,
  and preserved the flat `wait`; added `spec/lib/poll.md`, the `spec/bindings.md`
  §3.8 polling entry/row, and the `spec/stdlib.md` catalogue row. Cancellation
  wake-up remains a documented limitation: `sc_poll_wait` honours timeouts only
  until the M9 task wake-object backend exists.
- **E5 `examples/json_rpc`** — shipped `examples/json_rpc/http_client.craft`
  (`post(url, body)` over `std/net.TcpStream`), and added explicit
  `include(std/dyn.craft)`, `include(std/str.craft)` to the example:
  `pragma(dynamic)` does **not** auto-import `Dyn` (`spec/lib/dyn.md` says a
  dynamic file imports it like any file). The example was aligned with the
  actual `io.read_file`/`json.parse`/`http.post` `String` signatures. All
  unresolved-name errors are gone; the remaining 8 errors are the separate
  compiler gap that dynamic `Dyn` indexing (`cfg["key"]`) is typed as a `str`
  index rather than dynamic dispatch.
- **Runtime tests added** — `ok_std_hash_vectors` (FNV-1a/SipHash-2-4/SipHash-1-3/SHA-256
  known vectors, chunking, reset, ct_eq, mix64/combine, hash_bytes/hash_str) and
  `ok_std_poll_poller` (Poller timeout, modify/deregister, stdin readiness, flat wait).

---

## Status after cross-unit generic lowering fix (2026-12-20)

The `examples/BUGS.md` §6 root cause — generic methods on imported types were
never monomorphized — is fixed in the SIR lowering path.

- **Type arguments reach mono from HIR** — `sema/gen_hooks.c`
  (`record_call_targs`) now records the solved type arguments of every generic
  call on the HIR call node; `sir/build_call.c` consumes them before the old
  value-argument-only inference.  This covers type-application calls
  (`Vec(i32).new()`, `Bag(i32).new()`), whose head parameter never appears in a
  value argument, and generic functions inferred from arguments.
- **Imported generic bodies are checked on first instantiation** —
  `lower/mono_subst.c` typechecks an imported canonical generic body in the
  importing unit's Sema before `sir_build_body`, so cross-unit instantiation no
  longer fails with "cannot build the body of instantiation".
- **Nested generic calls substitute the enclosing instance** —
  `lower/emit_call.c` applies the current instance substitution to inner call
  type arguments (`push` -> `reserve` -> `try_reserve`), so inner instances are
  keyed by the concrete element type instead of a leftover parameter.
- **Raw pointer indexing keeps its offset** — `sir/build_place.c` lowers
  `p[k]` to a temporary `p + k` pointer followed by `PJ_DEREF` (preserving the
  `*p` loan/unsafe rules); it previously emitted `*p`, which broke Vec's
  data accesses.
- **Generic `for x in c` bound functions instantiate** — `sir/build_for.c`
  infers the bound function's type arguments from the concrete receiver and
  substitutes `Option(T)` for the iterator item type.
- **Verification** — `examples/repros/r03_cross_unit_generic` builds and runs;
  `std/vec` now builds and runs end-to-end (`ok_std_vec`: new/push/get/set/pop/
  len/iter with checked output), and conformance tests
  `emit/ok_cross_unit_generic` and `emit/ok_same_unit_generic` cover cross-unit
  and same-unit generic structs/methods/functions, `where Copy(T)`, `Option(T)`
  and generic iteration.

### Still open

- **E1 (`std/fmt.craft`) and E2 (`std/io.craft`/`std/fs.craft`)** are only partially
  resolved: cross-unit generic methods/functions now instantiate, but
  `examples/print` and `examples/cat` still fail `craft build` on remaining
  `E600-slice` lowering gaps inside `fmt.craft`/`io.craft` (other unsupported
  constructs and the `mut(W)` binding issue are separate from
  monomorphization).  `std/vec`, `std/arena` and other generic modules can now
  be runtime-tested; the rest of the 29-module list still needs per-module
  lowerability work.
- `Vec.into_iter` moves `self` by value while `Vec(T)` has a `Drop`
  satisfaction; the generated drop at the end of `into_iter` frees the buffer
  now owned by `VecIntoIter` (consuming `for x in vec` therefore reads freed
  memory).  `Vec.iter()`/`VecIter.next` iteration works and is what
  `ok_std_vec` exercises.  This is a consume/drop interaction in the
  `VecIntoIter` implementation, not a generic-instantiation failure.

---

## Status after wave-1 integration (2026-12-20)

All wave-1 work is integrated in the working tree.  Verification on the
combined tree: `make -C compiler` and `build` succeed; `hdrcheck` passes;
`stdlib-check/check_all.sh` is **38/38**; `tests/run.sh stdlib` is **32/32**;
`generics` is **107/107**; `emit` is **41/41**.

### P2 API implementation

- **Containers/strings** — `std/vec.craft` (`VecIntoIter`, `Vec.into_iter`),
  `std/str.craft` (`Split`, `Lines`, `Bytes`, `split`/`split_once`/`lines`/`join`,
  ASCII helpers, `String.from_bytes`/`from_utf8_lossy`/`into_cstring`/
  `try_format`/`iter`/`bytes`, `CString.from_string`), `std/map.craft`
  (`MapIter`/`MapKeys`/`MapValues`/`SetIter` + iterator satisfactions),
  `std/slice.craft` (`ChunksMut`, `split_at_mut`, `chunks_mut`, `par_chunks`), and
  `std/arena.craft` (`alloc_slice`, `try_alloc_slice`).
- **I/O, filesystem, OS, CLI, log** — `std/io.craft` (`flush_stdout`, `Lines`,
  `Printer`, `read_to_end`, `try_print`/`try_println`), `std/fs.craft` (`list_dir`,
  `metadata`, `mkdir_all`, `remove_dir_all`, symlink/hardlink helpers,
  `set_permissions`, `try_exists`, `TempDir`, `OpenOptions`/`File` methods),
  `std/os.craft` (`exe_path`, `home_dir`, `hostname`, `temp_dir`, `set_cwd`,
  `RawPrev`), `std/path.craft` (Path/PathBuf/Component/Components API),
  `std/cli.craft` (`Arg`/`ArgKind`/`FromArg`/`Cmd` methods/`parse_args`), and
  `std/log.craft` (`Logger`/`Record`/`Field`/`Filter`/`WriterSink`/formatters/
  `kv_*`/level helpers/`LogErr`).  Supporting compiler changes: `str.from_bytes`
  conversion in `lower/emit_operand.c`, plus modular allocation helpers in
  `runtime/platform/sc_rt_std.c` (`sc_rt_alloc`/`sc_rt_realloc`/`sc_rt_free`/
  `sc_slice_from_raw_u8`) so SIR modular links work without `libcraft.a`.
- **Net/process/sync/time/test/errobj** — `std/net.craft` (address methods,
  constants, `NetErr`, `Shutdown`, stream halves/timeouts), `std/process.craft`
  (`Child.id`/`kill_and_wait`/`terminate`/`wait_timeout`/`wait_output`,
  `Command` args/env/output/shell helpers), `std/sync.craft`
  (`Condvar.wait_while`, `MutexGuard.unlock`), `std/time.craft` (full Duration,
  DateTime, SystemTime, `SystemTimeErr`, `UNIX_EPOCH`/`ZERO`/`MAX`), `std/test.craft`
  (`require*`/`fail`/`skip`/`check_at`/`expect_near`/`seed`), and
  `std/errobj.craft` (`here`, `ErrObj` constructors/accessors, `with_cause`).

### Runtime-test reality (important)

The 32 stdlib scripts all exit successfully, but only the following **actually
build and execute** end-to-end in out-dir mode:

- Existing core tests (`encoding_*`, `error`, `math`, `meta*`, `target`,
  `proof`, `assert`, `arena`, `mem`, `poll`).
- `ok_std_hash_vectors` — FNV-1a/SipHash-2-4/SipHash-1-3/SHA-256 known vectors,
  chunking, reset, `ct_eq`, `mix64`/`combine`, `hash_bytes`/`hash_str`.
- `ok_std_poll_poller` — Poller timeout, modify/deregister, stdin readiness,
  flat wait.
- `ok_std_vec` — `new/push/get/set/pop/len/iter` with varied values and exact
  output (`len0=0`, get/set/pop sequence, 10-element iteration sum/count).

The new probes `ok_std_cli`, `ok_std_errobj`, `ok_std_fs`, `ok_std_io`,
`ok_std_log`, `ok_std_net`, `ok_std_os`, `ok_std_path`, `ok_std_process`,
`ok_std_sync`, `ok_std_test`, and `ok_std_time` attempt a real `craft build`
but currently print `SKIP` and exit 0 on known lowering blockers (so the
harness counts them as passed).  Current observed skips:

- `cli`: `std/map.craft:66` E300 coercion (`ref(_, ?540)` / map iterator shape).
- `errobj`, `fs`, `io`, `log`, `net`, `os`, `path`, `process`, `test`:
  `E600-slice: cannot lower fmt.craft`.
- `sync`: `E600-slice: call to generic function 'drop' is not lowered yet`.
- `time`: `E600-slice: unsupported construct HX_MATCH`.

These probes must be switched from skip-on-blocker to hard failures once the
underlying lowering/linkage issues are fixed.

### Wave-2 data: math, num, utf8, dyn, json (2026-12-20)

- **`std/math.craft`** — full P2 surface: `FloatClass`, `classify`/`classifyf`,
  `to_bits`/`from_bits` (`f32` twins), `copysign`, `fmin`/`fmax`/`fmod`/`fma`,
  `frexp`/`ldexp`/`modf`, `exp2`/`expm1`/`log1p`, hyperbolic and inverse
  functions, `powi`, `sin_cos`, `to_radians`/`to_degrees`, `round_even`,
  `is_normal`, `is_sign_negative`, `fclamp`, and all `f`-suffix twins plus
  `sumf`/`sum_orderedf`/`dotf`/`norm2f`; constants per spec (`FRAC_PI_2`,
  `LN_2`, `F64_*`, `F32_*`; legacy `LN2`/`SQRT2` kept).
  Runtime test: `tests/stdlib/ok_std_math_p2.sh` (execute, out-dir; exact
  stdout over 16 lines, all APIs exercised).
- **`std/num.craft`** — spec types `ParseErrKind` (non-exhaustive), `ParseErr`,
  `parse_int`/`parse_int_radix`, `try_float_to_int`/`sat_float_to_int`
  (declared as intrinsics in the toolchain unit and lowered by
  `src/lower/intrin_num.c` to concrete `T`), concrete wrappers
  (`parse_i32`/`i64`/`u32`/`u64`/`usize`), and portable `parse_f64`/`parse_f32`.
  Runtime test: `tests/stdlib/ok_std_num_p2.sh` (execute, out-dir; exact
  stdout with boundary/overflow/underflow/radix/float-conversion/parse errors).
- **`std/utf8.craft`** — error offsets at the start of the ill-formed sequence,
  spec example messages, non-exhaustive `Utf8ErrKind`, and Unicode maximal-
  subpart replacement in `Utf8Chars.next`.  Runtime test:
  `tests/stdlib/ok_std_utf8.sh` (execute, out-dir; maximal subparts, overlong,
  surrogate, out-of-range, truncated, encode/decode/validate/boundaries).
- **`std/dyn.craft`** — spec surface `DynTag`, `DynFn`, `DynIter`, `HostObj`,
  `DynStr`, `HostVtable`, non-exhaustive `DynErrKind` + `DynErr` Error message,
  `IntoDyn`/`FromDyn` satisfactions (bool, i64, u64, f64, static str), `Dyn.from`,
  tag predicates/extractors (`as_*`/`try_as_*`/`to_f64`), container methods
  (`len`, `push`, `pop`, `insert_at`, `remove`, `keys`, `at`, `has`, `get`,
  `set`, `deep_copy`), `iter`/`DynIter.next`, `call`/`invoke`,
  `Dyn.from_fn`/`from_closure` and host vtable dispatch, indexing/iteration/
  `PartialEq` satisfactions, and the
  `dyn_*` arithmetic/equality/truthiness helpers.  Runtime test:
  `tests/stdlib/ok_std_dyn.sh` (execute, out-dir; exact stdout including host
  callback, GC closure and dynamic function call).  Runtime additions:
  `sc_dyn_call`, `sc_dyn_fn_new_raw`, `sc_dyn_fn_new_closure`,
  `sc_dyn_host_new_vt`, `sc_dyn_host_parts`; capability
  leaf mapping `sc_dyn_` -> GC.
- **`std/json.craft`** — spec types `JsonErrKind`/`JsonErr`/`IntOverflow`/
  `ParseOpts`, `default_opts`, `parse`, `parse_str`, `parse_with`,
  `parse_str_with`, `stringify`, `stringify_pretty`, `try_stringify`,
  `write_into`, over the C99 runtime `sc_json_parse`/`sc_json_write` (fixes:
  boolean keywords/output, pretty mode when indent is 0, partial prefix
  returned for `write_into`, `+1`/`.5` classified `BadNumber`, `sc_json_free`).
  `libsc_json.a` is linked before `libsc_dyn.a`, and `sc_json_`/`sc_dyn_`
  capabilities map to GC so `--gc-binding` selection works.
  Test: `tests/stdlib/ok_std_json.sh` is committed with the full fixture
  (including pretty/compact/error/options/cycle/not-serializable/write_into
  expectations).  After rebasing onto the wave-2 fmt/trait-object lowering
  commit, `fmt.craft` lowers normally, so the script executes end-to-end with no
  skip and passes with the rest of the stdlib suite (`stdlib` 38/38).

Supporting compiler/runtime fixes landed with this slice (all SIR/out-dir):
- `emit_rv_slice.c`: `TY_STR` range views (use `str` byte slices).
- `emit_sir_stmt.c`/`sir/build_call.c`: f32 literal emission from binary64
  bits; function designator opaque values; requirement-op resolution through
  the GenCtx (`req_by_decl`/`gen_collect_req`); no receiver injection for
  `T.op(...)`; indirect calls through function-pointer struct fields.
- `emit_unit.c`/`emit_place.c`/`emit_operand.c`: public constant external
  linkage + extern declaration for imported public constants; function-value
  reachability; field names through `const` pointees; complete aggregate
  definitions for pointer roots/field access; prototype signature elaboration
  for imported satisfaction bound functions.
- `consts.c` public constants external linkage; pointer aggregate definitions
  forced through `cty_define` at field access; legacy HIR tuple results/params
  use the named tuple typedef (`emit_item.c`); `caps/capmap.c`/`driver/sumry.c`
  sc_dyn_/sc_json_ -> GC;
  `driver/link_run.c` libsc_json.a; `lower/intrin_num.c` num intrinsics.

Verification for this slice: `make -C compiler` (clean build), `craft build`
out-dir fixtures above, `make -C compiler test-rt-json`/`test-rt-dyn`,
`tests/stdlib-check/check_all.sh`, and `tests/run.sh -j 4 stdlib`.
Also fixed on rebase integration: plain-enum `E.from_int` builtin calls stay
on the pre-existing template path in `sir/build_call.c` rather than being
misrouted as indirect calls by the requirement-call restriction (which had
broken `emit/ok_enum_repr` with an invalid switch discriminator).

Remaining blockers after rebase: other module probes may still hit independent
SIR/legacy gaps; legacy `--build-dir` HIR fallback still cannot lower generic
functions (use `--out-dir`).

### Remaining open items after wave 1

- **E1 `std/fmt.craft` lowering** is now the widest blocker: `fmt.craft` still fails
  SIR build, which blocks `str`-dependent modules (`io`, `fs`, `path`, `log`,
  `errobj`, `net`, `process`, `test`, `os` probes).  `examples/print` still
  fails; `dyn_mut` trait-object dispatch and remaining `E600-slice`
  constructs need implementing.
- **E2 `std/io.craft`/`fs.craft` `mut(W)` generic binding** and the `check`/`build`
  body-validation inconsistency remain beyond the canonicalization fixes.
- **Per-module lowering gaps:** `sync` generic `drop`, `time` `HX_MATCH`
  plus native time-clock archive linkage (`E406`), `cli` map E300 coercion.
- **`std/poll` Poller** timeout/modify/deregister/readiness works; cancellation
  wake-up awaits the task wake-object backend.
- **E5 `examples/json_rpc`:** unresolved names are fixed by explicit
  `Dyn`/`String` imports and `http_client.craft`, but dynamic `Dyn` indexing
  (`cfg["key"]`) is still typed as a `str` index and `http_client.craft` hits an
  `HK_VIEW` lowering gap.
- **`std/hash.craft`** has the consistency law and P2 APIs; generic hash helpers
  (`hash_with`, etc.) are still non-lowerable at build time, so runtime tests
  use concrete hashers.
- **`VecIntoIter` consume/drop interaction** noted above; `Vec.iter()` works
  and is tested, consuming `for x in vec` still risks a use-after-free.
- **Legacy HIR fallback path (`--build-dir` / `craft build --build-dir`)**
  still lacks monomorphization; the normal SIR path (`--out-dir`/default) is
  fixed.  Issue doc and tests should avoid relying on the legacy path.
- **Issue-list/status documents:** `compiler/docs/stdlib.md` is still stale;
  `spec/lib/derive.md`/`induct.md` modules remain absent (blocked-M7).

---

## Vec index operator (`v[i]`) fix (2026-12-20)

The remaining `examples/repros/r04_index_access` failure (`v[i]` breaks the
program while other Vec methods work) had two root causes:

- **Receiver component missing from the first naming of a requirement-bound
  method.**  `Index.get` dispatches to Vec's satisfaction-bound `Vec.get`, but
  that imported method's `self_ty` (receiver type `Vec`) is attached only when
  its generic body is first checked.  `mono_reqcall` named the instance before
  that check, producing `...scM3get...` while body emission later produced
  `...scT3VecM3get...`.  `mono_request` now calls `mono_prepare_def` (split out
  of `mono_body`) to attach/typecheck an imported generic body before any
  instance name is computed.
- **Unresolved literal index key stayed `i32`.**  `v[1]` passes sema through
  the satisfaction query (the host matches the key against `usize`), but the
  literal's integer variable was not committed to the matched key type, so SIR
  built `Index(Vec(i32), i32, i32)` instead of `(Vec(i32), usize, i32)`.
  `sema/index.c` now captures the matched key type from the satisfaction tuple
  and binds unresolved key variables to it.  Shared/`&v[i]` lowering in
  `sir/build_place.c` also selects `IndexRef`/`IndexMut` from the result type
  (`ref`/`mut`) rather than re-querying the imported satisfaction.

Verification:

- `examples/repros/r04_index_access/main.craft` builds and exits `20` (reads
  `v[1] == 20`); value, assignment (`v[1] = 25`) and shared read (`&v[1]`) all
  build and run.
- `ok_std_vec` now exercises literal and `usize` variable index reads, index
  assignment, and shared-place read through `&v[1]`, with exact output:
  `idx=10,20,30`, `setidx=25 ref=25`.
- `make -C compiler`, `hdrcheck`, `check_all` 38/38, `stdlib` 32/32,
  `emit` 41/41, and `generics` 107/107 pass.

### Directory-input robustness fix (2026-12-20)

`craft build <directory>` previously opened the directory with `fopen`, read a
huge/undefined `ftell` size, and aborted in `xmalloc` under ASan.
`fs_read_all` (`compiler/src/sema/fsutil.c`) now requires a regular file via
`fstat` and bounds-checks the measured length before allocating, so a directory
argument produces the normal `craft: error: cannot read <path>` diagnostic and
exit 2.  `compiler/tests/cli/build.sh` covers this regression.

---

## Status after wave2 const-generic fixes (2026-12-20; E4 / Q205)

E4's compiler-side gaps are fixed (details in `compiler/docs/spec-issues.md`
SI-105).  `craft check examples/tensor/tensor.craft` now reports only the
example's own incomplete `Index` satisfaction (`E508`: operation `has` not
bound), which is a spec requirement (rules.md B.5), not a compiler gap.

- **Const parameters as values and const arguments.** `fn offset_of(R: u64)`
  is accepted as the legacy spelling of `const R: u64`; `for k in 0..R`,
  `k == axis` and `axis < R` type an integer const parameter as an integer
  constant at the context type (or `usize` by default).  Const-expression
  argument evaluation is typed and function/struct/requirement-op call sites
  now accept `R`, `R - 1`, `2 + 2` and mixed const-parameter expressions
  (no E511/E308, no internal E399 on untyped literal children).
- **Const-parameter arithmetic in type arguments and monomorphisation.** A
  `ConstTerm` inference variable with binding/pruning lets head `const R`
  parameters be inferred from a struct/method receiver (`m.split_axis_mut`),
  and const terms are now recorded on `HirExpr`, carried on `SirCallee`, and
  substituted (including normal-form rebuilding of `R - 1`) per instantiation,
  so `Box(N - 1)` and const-parameter array lengths lower to distinct concrete
  C instantiations instead of `C0E`.
- **Unit handling.** `()` is an empty `void` value (`Result((), ())` is
  `Result(void, void)`); `Ok(())` is accepted for a `void` payload, and
  `return ();` is accepted in a `void` function.  `Ok(x)` with a non-unit
  value for a `void` payload remains E319.
- **Tests added:** `tests/generics/ok_const_param_range_run.craft`,
  `ok_const_param_args_run.craft`, `ok_const_param_arith_run.craft`,
  `ok_unit_ok_run.craft` (all `// q: Q205`, `Q126` for the unit case).
- **Verification:** `make -C compiler`, `hdrcheck`, `qcheck`,
  `tests/run.sh -j 8 ct`, `generics`, `emit`, `stdlib-check/check_all.sh`
  (38/38) and `test-unit` pass.  Full `tests/run.sh -j 8` is 1564 passed, 1
  failed; the single failure (`sci/ok_iface_all_decls` golden method cexport)
  is present unchanged at the wave-2 base commit and is unrelated to E4.

---

## Status after wave-2 fmt / trait-object lowering (2026-12-20)

E1 (`std/fmt.craft` and `examples/print`) is fixed on the normal SIR build path.
`examples/print` and `examples/print-types` build and run without `--target`
(`42`, `7`, `84` and `42`, `hello`).

### Compiler fixes in this wave

- **Trait-object vtables and dispatch (`lower/vtable.c`, `lower/ctype.c`)** —
  `dyn_ref`/`dyn_mut`/`dyn_own` now lower as the two-word `{data, vt}` structs
  (per-requirement vtable struct and per-access-mode object typedefs).  For
  each concrete `(requirement, payload)` the emitter builds the vtable
  constant and one static call thunk per requirement operation, resolving the
  bound function through the satisfaction (instantiating generic bound
  functions when needed) and dispatching `d.<op>(...)`/qualified requirement
  calls through the vtable slot.  Imported bound functions are type-elaborated
  before prototype emission; thunk definitions are queued until the enclosing
  function body closes so they never interleave inside a body.
- **Trait-object reborrow (`sir/build_borrow.c`, `lower/emit_rv_ref.c`,
  `check/conflict_rules.c`)** — a `dyn_mut` reborrow is a value copy of the
  data/vtable pointers rather than a pointer dereference, and root places of
  exclusive-view type (`mut`, `dyn_mut`, ...) count as mutable for the
  exclusive-borrow rules.
- **Method C names (`lower/names.c`)** — method mangling recovers the receiver
  type head from the method AST or first parameter type when an interface stub
  or satisfaction binding arrives without `parent`/`self_ty`, so method names
  include the receiver type consistently (`...T5PointM6origin`).
- **Inline generic parameters (`sema/ty_elab.c`, `sema/check_call.c`,
  `sema/sig.c`)** — type/const/lifetime parameters written in a function's
  parameter list are indexed in the same one generic index space
  `collect_gen.c` records; signatures elaborated on demand (imported stubs)
  elaborate with the function as the current signature owner.  Multi-parameter
  inline generics such as `fmt.write(T, W)` now infer and substitute both
  parameters (this was also the root of the remaining `mut(W)`/`String.format`
  mismatch seen by `fmt`).
- **Range-view fallback (`lower/emit_rv_slice.c`)** — `str` views now lower
  (an element type is supplied for the otherwise element-less `str` type),
  pointer/borrow bases are auto-dereferenced, and binary bound expressions in
  the preserved `HK_VIEW` HIR are emitted.  This fixes `std/path` slicing and
  `Path`/`PathBuf` views.
- **Match discriminant scratch (`sir/build_match.c`)** — the match scratch
  local is chosen from the scrutinee/pattern type instead of preferring any
  `bool` local in the body.  Enum matches in functions with bool locals (e.g.
  `fmt`'s radix selection and alignment switches) previously truncated the
  discriminant to `bool` and took the wrong arm.
- **Default host OS binding include (`driver/ccinv.c`)** — with no `--target`
  preset naming a binding, the host `os` binding defaults to the `posix`
  include directory, matching `link_set`'s default archive selection so
  `sc_program_init.c` can find `craft_os_conf.h` for stdio programs.

### Tests and verification

- Added `tests/stdlib/ok_std_fmt` (fixture `ok_std_fmt.craft`): runtime formatting
  of positive/negative/minimum integers and strings, width/fill/left/right/
  center alignment, plus/alt/zero flags, lower/upper hex, binary and octal,
  `format_len`, `format_to_str`, and the `str`/`io` printing path
  (`String.format` + `io.println`, `fmt.write` to `Stdout` and `SliceWriter`).
- Converted `ok_std_os` and `ok_std_path` from skip-on-blocker probes to hard
  `std_case` assertions; `ok_std_path` exercises the fixed `str` views and
  `ok_std_os` exercises host paths/search with the default target config.
- Updated the two SIR goldens whose match scratch type changed from `bool` to
  `i32` (`sir/ok_assign_guard`, `sir/ok_defer_err`) and the interface golden
  whose method C export now includes the receiver type
  (`sci/ok_iface_all_decls`).

Verification: `make -C compiler`, `make -C compiler hdrcheck`,
`tests/stdlib-check/check_all.sh` (38/38), `tests/run.sh stdlib` (33/33),
`emit` (41/41), `generics` (107/107), targeted `dyn` (4/4), `dynobj` (17/17),
`matchval` (15/15), `sir` (38/38), and the full conformance run (all suites
green).  The compiled runtime fixtures `ok_dyn_methods` (returns 35),
`ok_dyn_coerce_mut` (21), `ok_dyn_reborrow` (14), `ok_dyn_coerce_own` (12),
`ok_dyn_coerce_ref` (6) and `ok_dyn_mut_generic_coerce` (0) also run correctly.

### Still open after wave 2

`std/fmt.craft` itself is no longer an `E600-slice` blocker, but other probe
modules still hit independent SIR/legacy gaps and remain skip-on-blocker:
`cli` (map/lowering), `errobj` (`from_error`), `fs`/`process` (`len`), `io`
(`next`), `log`/`test` (link/legacy fallback), `net` (`raw_ptr`), `sync`
(`drop`), `time` (legacy `HX_MATCH`).  `dyn_own` vtables carry a NULL `drop`
slot (payload destruction on `dyn_own` drop still needs drop-glue wiring), and
the legacy `--build-dir` path remains without monomorphization.  E2 (`mut(W)`
bindings in `io.craft`/`fs.craft`) is narrowed by the generic parameter-index fix
but its remaining stdlib lowering gaps are separate from E1.

---

---

## Status after wave-2 io/fs/generic/linkage fixes (2026-12-20)

Wave 2 fixed the io/fs-related blockers and the remaining probe lowering/link
gaps.  `std/io.craft`, `std/fs.craft` and `std/cli.craft` still compile behind the
sibling-owned `fmt.craft`/dyn trait-object dispatch (`cannot lower fmt.craft`); with
that isolated they compile and (fs/cli) run with the real stdlib code.

Root causes fixed:

- **Function-owned generic parameter indices (E2):** `ty_param_index` and
  `m3_param_index` now count head parameters followed by the function's own
  `T: type`/`const`/lifetime parameters in `as.fn.params`, matching M4's
  `Generics` layout.  Two-type-parameter generics (`T`, `W`) previously both
  got index 0, so `rw.write_str`/`write_all`/`copy_all`, `fmt.write` and
  `map.insert` unified against the wrong parameter.  Source generic parameters
  also record their owning function, fixing the same lookup from imported and
  re-checked bodies (also removes the check/build divergence for these
  instantiations).
- **Method receiver naming:** `name_method_recv` derives the receiver type
  from `parent`, `self_ty`, or the method's type-head AST and unit scope, so
  imported generic methods (`Vec.get<V>`, `Satisfy` bound methods) share one
  mangled name across units (`sc_U3vec...T3VecM3get...`).  The interface golden
  for `Point.origin` was updated to its receiver-qualified cexport name.
- **Requirement-operation lowering:** qualified `Req.op(...)` calls resolve the
  operation through the canonical requirement table; calls on a type-parameter
  designator (`T.from_arg(...)`, `T.conv(...)`) pass the designator's type as
  the requirement type argument; abstract `x.op(...)` calls resolve the op
  from the body's `where` environment; bound generic functions infer their
  own type parameters from the call's value arguments (e.g. `Hash.hash` bound
  to `string_hash(H)`).
- **Cross-unit runtime linkage:** imported generic bodies mark their private
  helper callees reachable with external linkage, instance call sites emit
  external prototypes, public top-level `const`/`var` definitions get external
  linkage in every unit and references emit `extern` declarations, and
  `build`/`link` compute the archive set from all functions in linked objects
  (an object file's unreachable functions still need their binding archive).
  `time` now links `sc_time_mono`/`sc_time_wall` without `E406`; `rw`/`io`/`fs`
  resolve cross-unit bound methods and private helpers.
- **Str range views and intrinsics:** `str` slices have no `elem` field, so
  `emit_view` uses `u8`; `mut_elem_ty`/`volatile_elem_ty` apply the current
  monomorphisation and prefer operand/place types; intrinsic calls copy their
  recorded type arguments; memory intrinsics use the SIR declarator
  (`em_type_decl`) so cross-unit ADTs spell their declaring unit.
- **Driver/interface fixes:** the `@sats` section writer emits `(args "T" ...)`
  matching its reader (previously imported modules with satisfactions failed
  with `E114: malformed @sats record`); default built-in binding include paths
  are found without a PATH binding; `sync` opaque lock/condvar buffers are
  sized for all reference bindings (96/192/128 bytes: `[12]u64`, `[24]u64`,
  `[16]u64`).
- **`std/io.craft`:** `BufReader`/`BufWriter` methods carry the same
  `where rw.Reader/Writer` constraint as their structs so qualified dispatch
  typechecks in the method bodies.

Runtime tests converted and strengthened (isolated `--sci-dir`/`--out-dir`,
exact stdout checks, no silent pass-on-blocker for fixed issues):

- `ok_std_sync` — Mutex lock/try_lock/unlock/lock_nc, Condvar, RwLock guard
  mode exclusion, buffered Channel send/try_recv/recv/close with exact output
  `sync ok 2 5 7` (passes; formerly skipped on generic `drop`).
- `ok_std_time` — Duration conversions/ceil/checked/saturating arithmetic,
  SystemTime, RFC-3339 parse/validate/offset, Instant/SystemTime/cpu_time
  bindings with exact output `time ok 1500 1501 2024 -300 100250` (passes;
  formerly skipped on `HX_MATCH`/`E406`).
- `ok_std_fs` — TempDir, File read/read_at/write/len/sync/close, `fs.copy`
  through `rw.write_all`, metadata, permissions, hard/sym links, sorted
  `list_dir`; exact output `fs ok 5 3`.
- `ok_std_cli` — flags/options/required option error/typed `get`/positionals;
  exact output `cli ok 3 fast 1`.
- `ok_std_io` — `read_to_end`, `try_print*`, `Printer`, `BufWriter`,
  `BufReader.lines` CRLF stripping; exact output `n=42
7 8
a 7 9
buf`.
- The last three still SKIP only on the sibling-owned `cannot lower fmt.craft`
  error (their E2/generic blockers are gone); their fixtures compile with a
  diagnostic `fmt.craft` stub and fs/cli run to the exact expected output.  Once
  the fmt/dyn sibling lands they execute end-to-end without skip.
- Additional emit regression tests: `emit/ok_cross_unit_two_tparams` (two
  independent type params across units) and `emit/ok_str_range` (`str` range
  slicing).

### Rebase integration with fmt/data/constgen (2026-12-20)

On rebasing onto `1c03858`/`9c74a2b`, conflicts in driver/lowering were resolved
preserving all wave-2 behavior:

- `ccinv.c`: kept the built-in default config-dir fallback (`os` -> `posix`,
  `gc` -> `boehm`) and the `none` slot guard.
- `emit_c.c`: imported user Drop prototypes use the unified
  `emit_import_proto` helper (supersedes the earlier special-case).
- `names.c`: kept both `name_method_recv` (scope lookup) and
  `method_recv_text` (AST/first-parameter fallback used by mangling).
- `reqcall.c`: kept `ensure_bound_typed`, `emit_pub_import_proto`, the
  `satisfaction`-inferred bound generic type arguments, and the fmt vtable
  include.
- `sema/ty_elab.c` and `sema/check_call.c`: unified M3/M4 generic parameter
  indexing over head generics plus function-owned `T`/`const`/lifetime
  params with duplicate suppression.
- `sir/build_call.c`: combined requirement-op lookup / type-designator
  handling / abstract `req_op_by_param` with the data fix keeping builtin
  enum `E.from_int` on its legacy fallback path.
- `lower/emit_unit.c`: function-designator edge marking passes the merged
  `from_generic` flag to `mark_def_reach`.
- `lower/emit_place.c`: removed the duplicate data `pub_global_extern` once
  the unified `emit_global_ref` emits the declaring-unit-qualified type.
- `lower/emit_rv_slice.c`: `hv_name` resolves shadowed locals by SIR binding
  id / declaration position rather than first matching symbol, fixing the NUL
  separator observed in `Printer.arg` (`sp` vs `sp_20`).

After the fmt merge, `ok_std_io`, `ok_std_fs`, and `ok_std_cli` no longer hit
`cannot lower fmt.craft` and execute end-to-end with their exact assertions.

Verification after rebase/integration: `make -C compiler`, `hdrcheck`,
`stdlib-check/check_all.sh` 38/38, `tests/run.sh stdlib` 38/38, `emit` 44/44,
`generics` 111/111, `dyn` 4/4, `dynobj` 18/18, `tests/cli/build.sh` 19/19 and
`tests/cli/run.sh` 96/96. Wave-2 branch pre-rebase also passed full conformance
(1563/1563).

---

## Status after wave-3 cleanup (2026-12-20)

- **Runtime probes are hard assertions.** `tests/stdlib/ok_std_{cli,errobj,fs,io,json,log,net,process,test}.sh`
  now build in isolated `--sci-dir` / `--out-dir` directories and fail on any
  build error (no `SKIP` branches).  This also avoids stale ignored
  `compiler/std/*.crafti` artifacts and the root `build/` directory.  `tests/run.sh stdlib`
  is **38/38**.
- **`VecIntoIter` ownership fixed.** `Vec.into_iter` now moves the fields out
  of its by-value `self` (nulling them before the Vec's own drop runs), and
  `VecIntoIter(T)` satisfies `Drop` (frees the buffer).  `ok_std_vec` covers
  both exhausted and `break`-dropped consuming iteration (`consume sum`, `consume break`).
  Element drop loops for non-`Copy`/Drop elements remain unimplemented in
  `vec_drop`/`vec_into_iter_drop`.
- **`own(T)` and `dyn_own` drop glue.** `emit_drop` now releases `own(T)`
  (payload `Drop` + `free`) and `dyn_own(R)` (vtable `drop` slot).  Trait-object
  vtables now carry a drop thunk (`lower/vtable.c`) that runs the payload's
  `Drop` satisfaction, if any, and frees the boxed allocation.  New runtime
  test `tests/emit/ok_dyn_own_drop.craft` checks scope drop and consuming
  `self: own(T)` operation behavior.
- **Dynamic `Dyn` method resolution.** A dynamic file's `d.m(args)` now
  resolves a real static `Dyn` method first (e.g. `as_i64`, `as_str`, `get`)
  and only falls back to the dynamic hook when no such method exists.
  `examples/json_rpc/json_rpc.craft` now passes `craft check` and builds.
- **Long string literal overflow fixed.** `const_expr` in
  `lower/emit_sir_stmt.c` copied `snprintf`'s would-be length out of a
  fixed 128-byte stack buffer; it now uses arena formatting.  The default
  aggregate literal branch uses the same safe helper.
- **Still open:** `std/hash.log_of` generic `Hash.hash` requirement call still
  fails SIR lowering (`hash_with` and `write_u64` now build); element drop
  loops; dynamic method/index/operator *lowering* for receivers that are not
  static `Dyn` methods; `std/poll` cancellation wake-up (M9); `std/io`
  standard-stream C stdio objects; `--emit=legacy` monomorphization;
  `std/derive`/`std/induct` (M7).

---

## Status after generic requirement-call and dynamic-literal fixes (2026-12-20)

- **Requirement-operation type arguments (`std/hash.log_of`).** SIR call
  lowering now recognises a qualified type name used as an operation type
  argument (`Hash.hash(ByteLog, ...)`) and records it in the call's type
  arguments instead of passing it as a fake value.  `reqcall` now infers the
  requirement tuple from the operation's parameter patterns after
  substituting the operation's own type parameters, with call type arguments
  (designators such as `T.from_arg`) and finally the first-argument heuristic
  as fallbacks.  `std/hash.log_of`, `hash_with`, `write_u64`, `write_str` and
  direct `Hash.hash(ByteLog, ...)` now build and run; covered by the new
  `tests/stdlib/ok_std_hash_generic`.
- **Dynamic `list[...]` / `map{...}` literals.** `dyn_emit.c` updated from the
  old pointer-result ABI to the current 16-byte `sc_dyn` value ABI: literal
  results are copied into the `Dyn` destination, nested `Dyn` operands pass
  through by value, and scalar/string elements box through the current
  `sc_dyn_*` constructors.  Covered by `tests/stdlib/ok_std_dyn_literals`.
- **Non-integer user `Index` keys.** `sema/index.c` now requires an integer
  key only for built-in array/slice/str/pointer indexing; a user type with
  `satisfy Index(T, K, V)` takes a key of type `K` (so `Dyn[idx]` for
  `Index(Dyn, Dyn, Dyn)` checks and lowers). Covered by `ok_std_dyn_literals`.
- **`std/poll` cancellation wake-up.** `sc_poll_wait` now uses the task wake
  object (`sc_wake_poll`) with the cancel hook on the POSIX archive (and
  `poll_interval_ms` cancellation slices on the `stdc` profile), returning
  `-SC_E_CANCELLED`; `std/poll.Poller.wait` maps that to
  `PollErrKind.Cancelled`. Added `tests/runtime/test_posix_poll.c` covering
  timeout, readiness, and wake cancellation.
- **Vec element drop loops.** `drop(*p)` on a raw `ptr(T)` dereference in
  `unsafe` now drops the pointee in place (recorded as SI-106; borrow
  dereferences still report E002). `vec_drop`, `vec_into_iter_drop`,
  `Vec.clear` and `Vec.truncate` drop live elements in reverse index order
  before freeing/reducing. Covered by `tests/stdlib/ok_std_vec_drop` (exact
  drop order across drop, clear, truncate, and `VecIntoIter` drop).
- **Still open:** general dynamic method/operator lowering and dynamic
  integer-key boxing, `std/io` C stdio objects, `--emit=legacy`
  monomorphization, `Task.join` result lowering and opaque `Task` handle
  storage, and `std/derive`/`std/induct` (M7).


## Status after Vec drops and C stdio streams (2026-12-20)

- **C stdio standard streams (`std/io`).** The prelude C99 table now exposes
  `fread`, `fwrite`, `fputc`, `feof` and `ferror` (`compiler/prelude/c99.craft`).
  `io.Stdin`/`Stdout`/`Stderr` are zero-sized markers; `Stdin.read`,
  `Stdout.write`/`flush` and `Stderr.write`/`flush` call the C `stdin`,
  `stdout` and `stderr` objects through `cinclude("stdio.h")` (errors map via
  `sc_errno_get` / `IoErr.from_errno`).  This makes `print*`, `Printer`, `fmt`
  and `log` use C stdio buffering and locking as `spec/lib/io.md` §9 requires.
  Covered by `tests/stdlib/ok_std_io_streams` (stdin read, stdout write/flush,
  stderr).
- **Still open:** `std/io` whole-file helpers (`read_file`/`write_file`/
  `append_file`) still use `sc_fs_*` instead of C `fopen`/`fread`/`fwrite`/
  `fclose`; general dynamic method/index/operator lowering and dynamic
  integer-key boxing; `--emit=legacy` monomorphization; `Task.join` result
  lowering and opaque `Task` handle storage; and `std/derive`/`std/induct`
  (M7).
