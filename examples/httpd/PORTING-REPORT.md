# `examples/httpd` porting and blocker report

This report records every compiler/stdlib/FFI blocker hit while implementing
`docs/plans/example-httpd.md`, the minimal repro under `repros/`, the exact
diagnostic, the required feature, and what the example does instead. Nothing
here is hidden with `unsafe` in core or with a fake pass.

## Blocker summary

| # | Area | Repro | Status / workaround |
|---|---|---|---|
| 1 | `scope timeout` body deadline | `repros/scope_timeout_body.craft` | Runtime/compiler gap; workaround: run dispatch in a `start` child task (`dispatch.craft`) |
| 2 | `scope` + generic `std/sync`/`atomic` C prototype clash | `repros/sync_scope_header_conflict.craft` | Compiler/stdlib gap; workaround: concrete non-generic wrappers in `sync_support.craft` |
| 3 | `usize`/`c_int` integer literal range | `repros/usize_literal_range.craft` | Compiler gap; workaround: constant expressions / fixed-width `u64` |
| 4 | top-level `const str` C emission | `repros/top_level_const_str.craft` | Compiler gap; workaround: byte arrays/local `str` |
| 5 | nested Drop fields skipped | `repros/nested_drop_field.craft` | Compiler gap; workaround: explicit `take`+drop in FFI Drop |
| 6 | hand-written opaque `extern "C"` type C name | `repros/opaque_extern_type_c_name.craft` | Compiler gap; workaround: minimal cinclude header (`ffi/h2_abi.h`) |
| 7 | cinclude C function-pointer typedefs / union typedefs | `repros/nghttp2_callback_cinclude.craft` | cinclude gap; workaround: hand-written prototypes + minimal ABI header for nghttp2; OpenSSL ALPN setter hand-written |
| 8 | ngtcp2/nghttp3 cinclude macros/structs/duplicates | `repros/h3_ngtcp2_macro.craft`, `repros/h3_cinclude_duplicate_headers.craft` | **H3 variant blocked**, reported unavailable |
| 9 | contract in one unit vs prelude hash in another | `repros/contract_prelude_hash/` | Compiler gap; workaround: keep contracts/theorems in standalone `proofs.craft` |
| 10 | `--proof-report`/`--require=tested` on std/io imports | `repros/std_error_proof_report.craft` | Proof checker/stdlib gap; standalone `proofs.craft` report passes |
| 11 | `String`/`Vec` lack `Send`/`Sync` | `repros/string_send_sync.craft` | Stdlib gap; workaround: `dyn_own(Handler)` without `+Send+Sync` |
| 12 | `Signals.take` collides with prelude `take` | `repros/signals_take_builtin.craft` | Stdlib/compiler gap; workaround: `Signals.pending().is_empty()` |
| 13 | default GC binding `posix` has no archive for `Dyn` | build output (`unresolved sc_gc_alloc`) | Build uses `--gc-binding=boehm`, linking `libgc.so`; base binary is protocol-dependency-free but not libc/libgc-free |

## Details and exact diagnostics

### 1. `scope timeout(d)` does not bound the scope body

Repro: `repros/scope_timeout_body.craft` (`craft build` + run).

Expected: `scope timeout(200ms) { slow() }` cancels `sleep(1000)` and prints
`cancelled` after ~200 ms. Actual: prints `slept` after ~1000 ms. Generated C
calls `sc_scope_enter(&scope, 200)` but the current body task's deadline is
never set in the posix binding; only child tasks launched by `sc_task_start`
receive `ps->deadline_ms`.

Workaround used: `dispatch.craft` enforces the per-request timeout by starting
`dispatch_one` as a child task and joining it inside `scope timeout(ms)`;
timeout/cancel tests pass (504 in ~300 ms). Required feature: apply the scope
deadline/cancellation flag to the scope body task as specified in
`spec/concurrency.md` §2/§4.

### 2. `scope` plus generic std/sync or std/atomic in one unit

Repro: `repros/sync_scope_header_conflict.craft`.

Diagnostic (`craft build`):

```
E405: C compiler rejected generated C file
conflicting types for 'sc_chan_new'; have 'int(void **, size_t, size_t, size_t)'
  previous declaration in craft_thread.h: 'int(sc_chan_t **, ...)'
... sc_chan_free, sc_chan_send, sc_chan_close, sc_atomic*_load/fetch_add ...
```

Cause: `std/sync.craft` and `std/atomic.craft` declare the runtime functions with
`ptr void`; the generic functions are monomorphised into the scope unit,
whose generated C also includes `craft_thread.h` with the real `sc_chan_t *` /
`sc_atomic*_t *` prototypes. Workaround: all generic `Channel`/`Atomic` use
is wrapped by concrete non-generic functions in `sync_support.craft` (no scope in
that unit); scope units call only those wrappers. Required feature: stdlib
declarations or emitter must not emit conflicting prototypes.

### 3. Integer literal range for `usize`/`c_int`

Repro: `repros/usize_literal_range.craft`.

```
E313: integer literal 65536 is out of range for type 'usize'
```

Observed limit is 65535 (C99 minimum range) even on 64-bit targets; `u64`
literals accept full range. Workarounds: write `1024 * 1024` / `64 * 1024`,
or cast from a `u64` constant. Required feature: per `spec/language.md` Q69,
literal range check should accept the target `usize`/`c_int` range or at least
the C99 fixed-width range expected on the target.

### 4. Top-level `const str` emits malformed C

Repro: `repros/top_level_const_str.craft`.

Generated C contains:

```
static const sc_str X = static const uint8_t data[...] = { ... };
```

and the C compiler rejects it (E405). Workaround: use `[N]u8` byte arrays or
local `str` views (`ffi/tls_openssl.craft` ALPN constants). Required feature:
emit a valid `static const sc_str` initializer referencing a separately
declared byte array.

### 5. Custom `Drop` does not drop fields

Repro: `repros/nested_drop_field.craft` (build + run).

Expected per spec §9.8/Q75: own `drop`, then fields in reverse declaration
order. Actual output: `outer drop 1 2` only; `inner drop` never runs.
Workaround: FFI wrappers explicitly `take(^self.stream)` + `drop(...)` for
owned fields and overwrite Vec fields in `h2_conn_drop`. Required feature:
emit field drop glue after the custom `drop` call.

### 6. Hand-written opaque `extern "C"` type uses bare C name

Repro: `repros/opaque_extern_type_c_name.craft`.

```
E405: C compiler rejected generated C file
error: unknown type name 'Foo'
extern Foo * foo_new(void);
```

Spec Q74 says `extern "C" { type Foo; }` emits `struct Foo;` and spells the
type `struct Foo`. Generated C used bare `Foo`. Workaround: minimal cinclude
header with opaque typedefs (`ffi/h2_abi.h`) so typedef names exist in C; no
header leak into core because FFI structs store `ptr void` fields.

### 7. cinclude function-pointer typedefs and anonymous union typedefs

Repro: `repros/nghttp2_callback_cinclude.craft`.

```
E000: C declaration 'nghttp2_session_callbacks_set_on_frame_recv_callback'
      in header 'nghttp2.h' has no Craft translation (Q65)
```

Also, `nghttp2_frame` (typedef of an anonymous union) is emitted as a
Craft-mangled C type (`sc_...nghttp2_frame`) instead of the C typedef name, so
a hand-written callback declaration conflicts with the header's prototype.
Workarounds used: `ffi/h2_abi.h` declares only opaque typedefs
(`nghttp2_session`, `nghttp2_session_callbacks`, `nghttp2_frame`); all nghttp2
functions are hand-written with C-ABI-compatible Craft types and a hand-written
frame-header layout read through `unsafe`; `nghttp2.h` is not included. For
OpenSSL, `cinclude("openssl/ssl.h")` works for the ordinary functions and only
`SSL_CTX_set_alpn_select_cb` (function-pointer parameter) is hand-written.
Required feature: translate C function-pointer typedefs to safe function
pointer types (or provide a documented opaque-callback form), and emit exact C
typedef names for transparent aggregates.

### 8. HTTP/3 (`ngtcp2` + `nghttp3`) is blocked

Repros: `repros/h3_ngtcp2_macro.craft`, `repros/h3_cinclude_duplicate_headers.craft`.

* `ngtcp2_conn_server_new`, `ngtcp2_conn_read_pkt`, `ngtcp2_conn_writev_stream`,
  `nghttp3_conn_server_new`, `nghttp3_settings_default` are function-like C
  macros:

  ```
  E000: C macro 'ngtcp2_conn_server_new' in header 'ngtcp2/ngtcp2.h'
        has no Craft translation (Q67)
  ```

* `ngtcp2_callbacks` / `nghttp3_callbacks` contain C function-pointer fields
  that cinclude does not translate; the structs cannot be constructed
  (`E301: ... is not Zeroable`, `E308: struct literal head ... is not a struct
  type`) and settings/transport params typedefs are not usable as struct types.
* Including both headers with unqualified cinclude + an `extern "C"` block
  produces `E201: 'wchar_t' is already declared` and many duplicates for shared
  system declarations.

Libraries are installed (`openssl 4.1.1`, `libngtcp2 1.26.0`,
`libnghttp3 1.19.0`) and `curl` reports HTTP/3 support, but the adapter cannot
be written faithfully in Craft FFI without a C shim (not used). `build.sh`
reports `httpd_h3: BLOCKED` and `tests/h3.sh` records an explicit capability
skip with probe commands/output; no fake pass. Required features: cinclude
translation of function-like macros (or documented versioned wrappers),
function-pointer struct fields, and duplicate-free multi-header translation.

### 9. Contract in one unit breaks multi-unit prelude hash check

Repro: `repros/contract_prelude_hash/` (`a.craft` has `ensures ... by runtime`,
`b.craft` has none, `main.craft` imports both).

```
E406: program check prelude failed: unit 'b.craft' recorded no prelude/laws.craft
hash, but unit 'a.craft' recorded 000...000
```

Workaround: real-code contracts are documented in `proofs.craft` and run there
standalone; the HTTPD build has no contracts in imported units. Required
feature: every unit should record the same prelude/laws hash regardless of
whether it contains a contract.

### 10. `--proof-report` / `--require=tested` fails on `std/error`

Repro: `repros/std_error_proof_report.craft`.

```
$ craft build --require=tested --proof-report=text repro.craft -o /tmp/x
compiler/std/error.craft:36:28: error: E503: foreign function `sc_errno_get` is not admissible in proofs or contracts
compiler/std/error.craft:42:21: error: E503: foreign function `sc_errno_set` is not admissible in proofs or contracts
compiler/std/error.craft:78:5: error: E503: `own` type is not admissible in `own_message` (rules.md C.5)
```

`craft check` with the same flags passes. Required feature: proof report/gate
should not reject stdlib functions that are not part of the proved units, or
`std/error` should be admissible. Workaround/evidence: `tests/proofs.sh` runs
`--proof-report=text` on the standalone `proofs.craft` (no std imports) and all
theorems/laws/contracts report clean.

### 11. `String`/`Vec` are not `Send`/`Sync`

Repro: `repros/string_send_sync.craft`.

```
E505: no satisfaction of Send(String)
E505: no satisfaction of Sync(String)
E505: no satisfaction of Send(Vec(u8))
```

Spec `spec/memory.md` §2 states `String` is `Send` and `Sync` as `Vec(u8)` is;
`std/vec.craft`/`std/str.craft` do not declare `unsafe satisfy Send/Sync`. Workaround:
`Router` stores `dyn_own(Handler)` without `+ Send + Sync`; concrete handlers
with `String` fields still build and run. Required feature: add the stdlib
`Send`/`Sync` satisfactions for `Vec(T)`/`String`.

### 12. `Signals.take` collides with prelude `take`

Repro: `repros/signals_take_builtin.craft`.

```
E300: builtin 'take' expects an exclusive borrow of an Option
```

`std/os.craft` defines `pub fn Signals.take(self: &Signals)`, but `sig.take()`
resolves to the prelude builtin `take`. Workaround: poll
`signals.pending().is_empty()` in the accept loop. Required feature: method
resolution for a prelude-named method on a declared type (or rename the stdlib
method).

### 13. GC binding / libgc dependency for base binary

`std/dyn.craft` and `std/json.craft` are GC-carrying; with the default target
`gc_binding = posix` there is no `libsc_gc_posix.a` archive and linking fails
with `unresolved symbol 'sc_gc_alloc'`. Building with `--gc-binding=boehm`
succeeds but links `libgc.so.1`. Thus `httpd_h1` has zero protocol-library
dependencies but is not fully dependency-free at the OS C level. Decision:
keep JSON/Dyn in the base example per plan requirement 6, build with
`--gc-binding=boehm`, and report the dependency here. Open question: whether a
GC-free `std/json` path or a default POSIX GC archive should be provided.

## Verification results (this environment)

Environment: Linux x86_64, `craft 0.1.0` built from this checkout, OpenSSL
4.1.1, nghttp2 1.71.0, ngtcp2 1.26.0, nghttp3 1.19.0, Brotli 1.2.1, curl
8.23.0 (HTTP2 yes, HTTP3 yes), no `nghttp`/`ngtcp2-client` binaries.

| Check | Result |
|---|---|
| `sh examples/httpd/build.sh` | `httpd_h1` built, `httpd_tls_h2` built, `brotli_selftest` built, `httpd_h3` reported BLOCKED (libraries detected) |
| `sh examples/httpd/tests/http1.sh` | all 24 checks PASS (GET/HEAD/POST, path params, JSON, dynamic routes, static/ETag/304, traversal/encoded traversal, 404/405/500, chunked req/resp, 100-continue, keep-alive, malformed/duplicate/conflicting framing, header limit, timeout 504, metrics, 20 concurrent requests, SIGTERM graceful shutdown) |
| `sh examples/httpd/tests/tls_h2.sh` | all 14 checks PASS (TLS 1.2/1.3, ALPN h2/http1.1, HTTP/2 GET/POST/HEAD/static/32KiB upload/parallel, plaintext rejection, bad cert config, graceful shutdown) |
| `sh examples/httpd/tests/stress.sh` | PASS (60 concurrent requests, 6 concurrent timeouts → 504, metrics drained, `POST /shutdown` exits 0 with shutdown log) |
| `sh examples/httpd/tests/safety_scan.sh` | PASS (20 core `.craft` files: no unsafe/cinclude/extern/raw_ptr/ptr/null tokens) |
| `sh examples/httpd/tests/proofs.sh` | PASS (3 theorems tested, 1 law tested, 2 runtime contracts checked, no failures) |
| `sh examples/httpd/tests/h3.sh` | SKIP with exact probe commands/output; HTTP/3 not built (blocker #8) |
| `build/brotli_selftest` | PASS (`brotli roundtrip ok`) |
| `craft build --proof-report=text` on full HTTPD | **blocked** by #10 (std/error E503); standalone `proofs.craft` report used instead |

Not available/not exercised: `nghttp` and `ngtcp2-client` binaries; HTTP/3
transport (blocked); `Range` and `Last-Modified` static responses (not
implemented, documented); HTTP/2 per-stream metrics (counts connection as one
request); HTTP/2 explicit GOAWAY observation by client (server sends GOAWAY on
shutdown and exits cleanly, but no client-side GOAWAY assertion).

## Decisions and open questions

1. **Timeout workaround**: per-request timeout is enforced via a `start` child
   task because the scope body deadline is not applied by the current runtime.
   This preserves the safe `scope timeout` API; if the runtime is fixed,
   `dispatch_with_timeout` can simplify to a body-only scope.
2. **Sync wrappers**: concrete wrappers in `sync_support.craft` isolate generic
   `Channel`/`Atomic` instantiations from scope units to avoid the C prototype
   clash. A compiler/stdlib fix removes the need for this module split.
3. **Hand-written ABI headers**: `ffi/h2_abi.h` and hand-written nghttp2
   prototypes are used because cinclude cannot translate callback typedefs or
   anonymous-union frame typedefs. Struct layouts passed to nghttp2
   (`H2Nv`, `H2Setting`, `H2DataProvider`, `H2FrameHd`) match the library's
   C ABI on x86_64/aarch64; this is FFI-internal and documented in the module.
4. **HTTP/3**: not built; libraries exist but the Craft FFI surface is blocked.
   If the project accepts a small C shim under `ffi/` or fixes cinclude, the
   adapter can be added; the plan currently forbids working around missing
   features.
5. **GC**: `httpd_h1` requires `--gc-binding=boehm`/`libgc.so` because JSON/Dyn
   are required by the plan. If "zero external dependencies" is meant to
   include `libgc`, a GC-free JSON or default GC archive is needed.
6. **Proof scope**: `requires`/`ensures`/`law`/`by test` work in standalone
   `proofs.craft`; `derive`/`induct` are absent as noted in the plan. Contracts
   inside imported multi-unit code hit blocker #9, and `--proof-report` on
   std-importing programs hits #10.
