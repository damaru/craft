# SafeC Standard Library (`compiler/std/`) Review — v4 Issues & Resolution Status

**Scope:** All 38 modules in `compiler/std/` (14,191 LOC), cross-checked against `spec/lib/*.md`, `compiler/runtime/`, and `compiler/tests/stdlib/`.

---

## Resolution Summary (Waves 1–5 Landed on `master`)

| Wave | Commit(s) | Status | Resolved Items |
|---|---|---|---|
| **Wave 1** | `6186ff0` | ✅ Merged | `os.exit` (`sc_platform_exit`), `os.cwd`/`fs.canonicalize` >4096 OOB, `arena.try_alloc_slice`/`slice.ChunksMut` byte-vs-element `.len` & overflow, `vec`/`rc`/`cell` overflow guards, `errobj.cause` double-ptr deref & `strerror` NULL check, `atomic` `no_copy` + size/ordering guards, `sync` `Condvar.wait_timeout` (`SC_TIMEOUT=4`) + `*_nc` ABI + `Channel.send` forget, `dyn` `sc_dyn_raw_fn_tramp` + spilled-string handling in `sc_dyn_try_str`/`sc_dyn_str_copy`/`sc_json_write`. |
| **Wave 2** | `2ab19e7` | ✅ Merged | `map.sc` `Option(K)/Option(V)` + `map_rehash` + tombstone dedup + drop on remove, `process.sc` signaled `ExitStatus` + `cancellable=1` non-blocking pipes, `io.sc` `BufReader` 0-len + `BufWriter` flush/Drop/`EINTR`/compaction + `write_file`/`append_file` + stdio lock, `fs.sc` `set_readonly` bitmask + `seek` bounds, `time.sc` `Duration`/`SystemTime`/`Instant`/`DateTime`, `net.sc` `set_nodelay`/`set_broadcast`/`UdpSocket.connect`, `log.sc` `format_json` + 9-digit `nanos`. |
| **Wave 3** | `6036836`, `2436293` | ✅ Merged | `str.sc` `is_ascii_punct`/`from_utf8_lossy`/`split` lifetime, `path.sc` `set_file_name`/`set_extension`, `math.sc` exact `FLT_MIN` (`1.17549435e-38`) + `powif`, `hash.sc` prefix-free `str` + fixed-width ints + `ByteLog.write` trap, `mem.sc` exact `copy`, `poll.sc` dup-fd & `u64::MAX` clamp, `cli.sc` `help_text` short char, `fmt.sc` padded `fmt_char` & whole-value `fmt_f64`, plus `ok_std_v4_fixes.sh`. |
| **Wave 4** | `f60a07d` | ✅ Merged | SI-106 `drop(*p)` in `rc_drop`/`arc_drop`/`Vec.set`/`channel_drop`, `process.sc` `env`/`env_remove`/`env_clear`/`cwd`/dynamic `argv`/`Command.output` piping, `log.sc` `WriterSink` + atomic globals + `Filter.parse` syntax check + `Target.*_kv`, `cli.sc` short flags/`--opt=val`/`default_value`/`parse_or_exit`, `json.sc` 1024 print depth bound + control-char/`\uXXXX`/leading-zero validation, `net.sc` `count == 0` check, `test.sc` `Crashed` count & `f.at.file`. |
| **Wave 5** | `342135d` | ✅ Merged | `setjmp.sc` `longjmp(&JmpBuf)`, `hash.sc` + `sc_rt_std.c` non-inlined `sc_ct_eq` barrier + `ByteLog.bytes()` + `Sha256.update` `2^61-1` trap, `net.sc` `TcpStream.split` + `ReadHalf`/`WriteHalf` (`Reader`/`Writer`), `cli.sc` repeated flag counts + repeated option values + `--version` + subcommands, `test.sc` TAP-13 output + `CURRENT_SEED`. |

Also landed on `master` in parallel: `83b523c` (`Vec`/`VecIntoIter` element drops), `88c12dc` (`std/io` C stdio streams), `b31136c`/`728a6ed`/`13bfdd3` (`Dyn` hooks/compound assign), `net.sc` `TcpStream` timeouts + `local_addr`/`peer_addr`.

---

## Remaining Open Items (Future / Low Priority)

1. **`proof.sc`:** `ring` and `calc` tactics remain placeholders (`TODO(M7e)`).
2. **`json.sc`:** `json.lit` returns validated `str(static)` rather than `expr` expanding to `Dyn` constructors; `sc_json_write` `w_json_float` still uses `snprintf`/`strtod`.
3. **`fmt.sc`:** Full Ryu/Dragonbox shortest-roundtrip float formatting, signed two's-complement hex/bin/oct, `FmtKind.Debug` escaping for `str`/`char`, and `Format` for slices/arrays/`Option`/`ptr`.
4. **`num.sc`:** Eisel-Lemire + big-decimal float parsing (currently iterative `10^22` scaling; `parse_f32` via `parse_f64 as f32`).
5. **`error.sc` / `rw.sc`:** Cross-OS errno mapping (ISS-695) and threading `sc_os_raw_error()` through callers.
6. **`arena.sc` / `vec.sc` / `map.sc` / `slice.sc`:** Multi-chunk growing `Arena`, `VecIterMut`, O(n log n) `slice.sort*`, `HashMap(K, V, H)` custom-hasher parameterization, and randomized SipHash13 keys in `Map.new()`.
7. **`log.sc`:** Global `log.init(logger)` storage (currently returns `Ok()` while global facade writes to `StderrSink`).
8. **`test.sc`:** Converting `expect*` from plain functions to `comptime fn` macros capturing `file()`/`line()`/`meta.column()` and process-isolated test execution.
