# PRD: `examples/httpd` — safe concurrent HTTP server with C interop for TLS/HTTP2/HTTP3, dynamic apps, and proofs

Status: draft
Workspace: existing
Depends on: `docs/plans/compiler-m9-concurrency.md` (remaining Task/join lowering gaps), dynamic-file lowering fixes (`examples/BUGS.md` and `docs/plans/compiler-m10-dyn-test-conformance.md` follow-ups), safe `std/net` readiness/timeout APIs, and `docs/plans/compiler-m7-proofs.md` for advanced proof/strict-gate work where not yet available.
Related: `spec/language.md` §13.3 (foreign functions) and §13.4 (safe wrappers), `spec/concurrency.md`, `spec/dyn.md`, `spec/lib/net.md`, `spec/lib/io.md`, `spec/lib/fs.md`, `spec/lib/sync.md`, `spec/lib/poll.md`, `spec/rules.md`, `examples/BUGS.md`, `examples/srg/` (ripgrep port; contrast: `srg` currently uses `cinclude`/`unsafe`, while `httpd` must keep safe application code free of them).

## Problem

`examples/` currently demonstrates individual pieces of SafeC—`cat` (files/IO), `print`/`print-types` (fmt/trait objects), `map` (generics), `tensor` (const generics), `json_rpc` (dynamic `Dyn` + networking), and `srg` (ripgrep port)—but there is no realistic, multi-layer application that combines networking, structured concurrency, lifecycle safety, dynamic configuration/apps, C interop, and contracts/proofs in one place.

Specifically, from the current tree:

- `compiler/std/net.sc` exposes blocking `TcpListener.accept` (`net.sc:306-329`) and blocking `TcpStream.read`/`write` (`net.sc:237-256`); `TcpStream.set_read_timeout` and `set_write_timeout` are no-op stubs (`net.sc:554-562`), and the socket descriptors are private fields (`net.sc:210-212`, `net.sc:275-277`). There is no safe accessor for a poller handle/nonblocking mode, so a safe event-driven server or per-connection timeout cannot yet be built on top of `std/net` + `std/poll` alone.
- `std/poll.sc` (`Poller.register`/`wait`, lines 84-155) takes a raw `PollFd.handle: i64`, but `TcpStream` does not expose a safe handle; using it from an example would require either an `unsafe`/private-field escape or new safe `std/net` API.
- Dynamic-file lowering currently has gaps for general dynamic method/index/operator lowering and dynamic integer-key boxing (see the status notes in `compiler/docs/stdlib-v3-issues.md`, and the `E600-slice` observed when building dynamic operator/index probes). A dynamic app layer therefore cannot be claimed until those lowering paths work safely.
- `Task.join` result lowering and opaque `Task` handle storage are incomplete (documented in `examples/BUGS.md` and the stdlib status notes); concurrency code must not depend on that gap or paper over it with unsafe code.
- There is no example showing how to wrap external C protocol libraries (TLS/HTTP2/HTTP3) behind narrow safe SafeC APIs, nor one showing contracts/laws/proofs on a realistic request parser and router.

The goal is to make these gaps visible and drive them to real fixes, rather than shipping an example that hides them with unsafe code or silent shortcuts.

## Goal

Build `examples/httpd/` as a complete, runnable SafeC HTTP server demonstrating:

1. A safe HTTP/1.1 core (parser, request/response model, routing, static files, JSON endpoints, limits, keep-alive, chunked transfer, timeouts, graceful shutdown).
2. Structured concurrency and synchronization using `scope`, `start`/`spawn`, `Channel`, `Mutex`/`RwLock`, `Atomic`, `select`, and cancellation/timeouts, with deterministic cleanup.
3. A safe `Handler`/`Router` API and a `pragma(dynamic)` app layer where dynamic app modules can register routes and handle requests with `Dyn` configuration/data.
4. A clearly isolated C-interop boundary (`examples/httpd/ffi/`) that integrates external protocol libraries:
   - OpenSSL for TLS 1.2/1.3 and ALPN,
   - `nghttp2` for HTTP/2,
   - `ngtcp2` + `nghttp3` (with TLS 1.3 crypto from OpenSSL/quictls-compatible APIs) for HTTP/3,
   - optional `brotli`/compression helper.
   Safe application/core code uses 100% safe SafeC; `unsafe`/foreign calls exist only inside documented, audited FFI adapter modules and never leak raw pointers into the core.
5. A proof/safety showcase: bounds- and resource-safe parser, contracts/laws for routing and HTTP semantics, and `Drop`/ownership cleanup for sockets, buffers, tasks, and FFI handles.

The example must build in a dependency-free HTTP/1.1 mode by default, with TLS/HTTP2/HTTP3 variants built and tested when the corresponding system C libraries are present. It must report missing SafeC features as blockers rather than working around them.

## Non-goals

- **No reimplementation of nginx configuration language, module ABI, caching subsystem, rewrite/PCRE engine, upstream balancing, FastCGI/uwsgi, mail proxy, or stream proxy.** External protocol libraries provide protocol mechanics; this example owns a small, well-tested HTTP server and adapter layer, not an nginx clone.
- **No unsafe code in the core**: `http`, `router`, `server`, `config`, `apps/`, and tests must contain no `unsafe` blocks, raw-pointer casts, or unisolated `cinclude`/foreign calls. Only `examples/httpd/ffi/*` may use `cinclude`/`extern "C"`/`unsafe`, and those files must expose safe APIs and document every invariant.
- **No silent fallback for broken SafeC features.** If `Task.join`, dynamic lowering, safe `std/net` readiness/timeouts, `std/io`/`std/fs` lowering, or a proof feature is required and broken, record a minimal repro and stop that path; do not replace it with `unsafe`, C stdio, a stub handler, or a test that skips without reporting.
- **No runtime evaluation of SafeC source / hot code reload.** “Dynamic scriptable app” means compile-time `pragma(dynamic)` modules and `Dyn` values/config, not an embedded interpreter or live source loader.
- **No promise of full nginx feature parity.** The acceptance target is protocol interoperability (HTTP/1.1, TLS, HTTP/2, HTTP/3 where libraries exist) and the defined server features, not every nginx directive or module.
- **No TLS/HTTP2/HTTP3 required for the base example.** The base HTTP/1.1 server must build/run without any external C library; protocol variants are capability-gated and reported in the build matrix.
- **No changes to `refs/` or compiler internals under this example plan.** Compiler/stdlib fixes needed to remove blockers should be separate tracked changes (with minimal repros in `examples/BUGS.md` / `compiler/docs/spec-issues.md` if needed); this example consumes them once fixed.

## Requirements

1. **Directory and build modes.** `examples/httpd/` contains `main.sc`, `server.sc`, `router.sc`, `http/request.sc`, `http/response.sc`, `http/limits.sc`, `static_files.sc`, `config.sc`, `apps/*.sc`, `ffi/*.sc`, `tests/`, `build.sh`, and `README.md`. `build.sh` builds:
   - `httpd_h1` with zero external C dependencies;
   - `httpd_tls_h2` when OpenSSL and `nghttp2` are detected via `pkg-config`;
   - `httpd_h3` when OpenSSL, `ngtcp2`, and `nghttp3` are detected;
   - optional compression when `libbrotlidec`/`libbrotlicommon` are detected.
   `build.sh` passes detected compiler/linker flags via `--cc-flag`/`--ld-flag` (supported by `compiler/src/driver/options.c:501-526`) and reports a capability table without failing the base build when optional libraries are absent.
2. **HTTP/1.1 request parsing is safe and bounded.** `http/request.sc` parses request line, method, target, HTTP version, headers, `Content-Length`, and chunked bodies using slices/arrays/enums only. It enforces configurable limits (request line/header/body/count, timeout, concurrent connections), rejects malformed/duplicate/conflicting framing (including conflicting `Content-Length` and `Transfer-Encoding`), and returns typed `Result` errors or appropriate HTTP statuses without panics/OOB.
3. **HTTP/1.1 response writing is complete for the supported surface.** `http/response.sc` supports status lines, headers, `Content-Length`, chunked responses, HEAD, `Connection: keep-alive`/`close`, clean `100-continue` handling where implemented, and correct byte counts; writes use buffered output and `flush` before close.
4. **Request/core model is transport-independent.** `HttpRequest`/`HttpResponse`/`Handler` types are independent of HTTP version and socket implementation so the same router/apps run on HTTP/1.1, HTTP/2 streams, and HTTP/3 streams.
5. **Router and handler API are typed and safe.** `router.sc` provides `Router.register(method, path_pattern, Handler)` and `Router.dispatch(&Request) -> Response` (or typed error), supports path params and exact/prefix/static routes, has deterministic conflict detection (first/priority rule documented), and returns 404/405/400 with typed errors. No route/handler code uses `unsafe`.
6. **Static files and JSON endpoints.** `static_files.sc` serves files under a configured root with safe path resolution (reject `..`, absolute escapes, symlink policy documented), MIME types, ETag/Last-Modified where implemented, `HEAD`, `Range` if implemented, and structured `IoErr` mapping. `apps/hello.sc` and `apps/api.sc` demonstrate JSON responses/requests via `std/json` and `Dyn` conversions.
7. **Concurrency and shutdown use SafeC structured concurrency.** `server.sc` runs accept/worker loops using `scope`, `start`/`spawn` (or bounded worker tasks with `Channel`), `Mutex`/`RwLock` for shared state, `Atomic` counters, `Condvar`/`select` for shutdown, and `scope timeout(...)`/cancellation for per-connection and idle timeouts. Shutdown is deterministic: stop accepting, cancel or join workers, close sockets, flush/log, and return a `Result`/exit status with no leaked tasks.
8. **Safe `std/net` prerequisites are used, not bypassed.** If `std/net` cannot provide safe nonblocking/readiness (`poll` handle or accept/read/write timeouts) and safe close/shutdown semantics needed by the chosen architecture, implementation adds/reuses safe APIs in `std/net` (or another safe binding) and tests them; it must not reach into private fields or use `unsafe`/raw syscalls in `examples/httpd` core. If the required stdlib change is blocked, report the exact missing API and repro.
9. **Dynamic app layer.** `apps/dynamic_app.sc` uses `pragma(dynamic);` and `include(std/dyn.sc)` to read dynamic JSON config and register routes/handlers through a documented dynamic API. It must build and run with the same router semantics as static apps. If current dynamic method/index/operator lowering prevents this, the plan requires fixing those lowering paths first (with tests) or reporting the `E600-slice`/mis-typing blocker; no static-only workaround may be presented as the final dynamic deliverable.
10. **Safe FFI boundary for TLS/HTTP2/HTTP3.**
    - `ffi/tls_openssl.sc` exposes safe `TlsConfig`/`TlsStream` (creation from cert/key paths, handshake over a safe `TcpStream`, ALPN selection, read/write, shutdown, `Drop`) with `Result` errors; all OpenSSL calls and `unsafe` pointer conversions stay inside this module.
    - `ffi/h2_nghttp2.sc` exposes safe HTTP/2 connection/session/stream operations over the transport interface; handles settings, HPACK via nghttp2, flow control, GOAWAY, stream errors, and limits; C callback entry points are `pub extern "C" fn` with C-ABI types, and no raw callback pointer is exposed to core.
    - `ffi/h3_ngtcp2.sc` exposes safe HTTP/3 session integration over UDP sockets for the supported optional variant; handles QUIC/TLS 1.3 via ngtcp2 and HTTP/3 via nghttp3, ALPN `h3`, stream mapping, GOAWAY/close, and error mapping. If QUIC/TLS APIs are unavailable or unsupported on the target, the variant is reported unavailable rather than faked.
    - All FFI modules document ownership/lifetime rules, use safe wrappers for callbacks, and have unit/integration tests for success/error/cleanup paths. `cinclude`/`extern "C"`/`unsafe` must occur nowhere outside `examples/httpd/ffi/*` and the optional build glue.
11. **Protocol compatibility matrix and tests.**
    - Base HTTP/1.1 tests with a small scripted client and `curl`: GET/HEAD/POST, keep-alive, chunked request/response, header limits, malformed requests, 404/405/500 paths, static traversal rejection, JSON round-trip, concurrency stress, timeout/cancel, graceful shutdown.
    - TLS tests with `openssl s_client`/`curl --tlsv1.3 --tlsv1.2`, verifying ALPN (`http/1.1` and `h2`), handshake failure, certificate/key config, and clean close.
    - HTTP/2 tests with `curl --http2`/`curl --http2-prior-knowledge` or `nghttp` where available: multiplexed streams, headers, uploads, flow control limits, GOAWAY, ALPN negotiation, keep-alive.
    - HTTP/3 tests via `curl --http3` or an `ngtcp2` client example if available; otherwise the test suite records a capability skip with exact command/output, not a fake pass.
    - Each protocol test is deterministic, uses ephemeral ports and temp directories, has timeouts, and asserts status/headers/body/exit codes.
12. **Safety/proof showcase.**
    - Core parser/router/server/apps pass a repository check verifying zero `unsafe` blocks/unsafe intrinsics/foreign calls outside `ffi/`.
    - Add `requires`/`ensures` and `law` declarations where the current SafeC proof implementation supports them: parser input bounds/progress and limits; router matching determinism/conflict laws; `HttpResponse` framing invariants; cleanup/cancellation invariants. Document status with `--proof-report`/test evidence where available.
    - If a planned proof construct (e.g. `derive`/`induct` or advanced `by proof` machinery) is unavailable, implement the supported subset and record the blocker with a minimal repro; do not weaken safety checks or delete proof tests silently.
13. **Documentation and status reporting.** `examples/httpd/README.md` documents architecture, threat model, supported protocol matrix, build flags/dependencies, route API, dynamic app contract, FFI safety boundary, limits, and known gaps. `examples/httpd/PORTING-REPORT.md` (or an update to `examples/BUGS.md` where appropriate) records every compiler/stdlib feature blocker with minimal `.sc` repro, diagnostic, and required feature; final acceptance is not claimed while required paths are blocked.

## Design / Approach

### File layout

```text
examples/httpd/
  README.md
  PORTING-REPORT.md
  build.sh                    # dependency probing + safec build variants
  main.sc                     # CLI/config bootstrap, selects transport variant
  config.sc                   # CLI flags + JSON config (safe parsing/limits)
  server.sc                   # accept loop, worker pool, shutdown, metrics
  router.sc                   # Router, Handler requirement/trait object, dispatch
  http/
    request.sc                # HTTP/1.1-safe request parser + shared Request model
    response.sc               # Response builder/writer + shared Response model
    limits.sc                 # limits/timeouts/error kinds
    chunked.sc                # chunked transfer codec (HTTP/1.1)
  static_files.sc             # safe static file serving + path normalization
  apps/
    hello.sc                  # static typed route example
    api.sc                    # JSON / handler middleware example
    dynamic_app.sc            # pragma(dynamic) + Dyn config/routes (once lowering fixed)
  ffi/
    tls_openssl.sc            # safe TLS wrapper (ALPN, handshake, read/write, Drop)
    h2_nghttp2.sc             # safe HTTP/2 session/stream wrapper
    h3_ngtcp2.sc              # safe HTTP/3/QUIC wrapper (optional variant)
    compress_brotli.sc         # optional content-encoding wrapper
  tests/
    http1.sh                  # curl/scripted HTTP/1.1 conformance
    tls_h2.sh                 # openssl/curl HTTP/2 + TLS checks
    h3.sh                     # curl-http3 or ngtcp2 client checks
    safety_scan.sh            # no unsafe/cinclude/extern outside ffi/
    stress.sh                 # concurrency/timeout/shutdown stress
```

### Transport architecture

Start with a **thread-per-connection worker model** for the base HTTP/1.1 server: `scope` opens a server scope, a bounded `Channel(ConnJob)` carries accepted connections, and a fixed number of worker tasks (`start`) pull jobs and run the blocking `TcpStream.read`/`write` with cancellation/timeouts. This maps directly onto `std/sync.sc` (`Channel`, `Mutex`, `RwLock`, `Atomic`) and avoids requiring a nonblocking `std/net` API on day one. A `select`/`Condvar` shutdown path closes the listener, stops workers, and drains the channel.

For TLS/HTTP2/HTTP3, the FFI adapters need a readiness/event loop (`std/poll.sc`) or blocking wrappers with explicit cancellation/timeouts. The required safe `std/net` surface should be added/verified as a prerequisite: safe access to a poller handle (`TcpStream.handle() -> PollHandle` or `i64`), `set_nonblocking(bool)`, real `set_read_timeout`/`set_write_timeout` or timeout-bearing operations, `TcpListener` accept timeout/close-aware wait, and `local_addr`/`peer_addr` where needed. If these cannot be added safely yet, the TLS/HTTP2/HTTP3 variants block and the blocker is reported rather than adding raw `unsafe` code to core.

### Safe wrapper and FFI rules

- `examples/httpd/core` (`main.sc`, `server.sc`, `router.sc`, `http/`, `static_files.sc`, `apps/`) is **100% safe SafeC**: no `unsafe`, no `cinclude`, no `extern "C"` calls, no raw-pointer escape.
- `examples/httpd/ffi/` is the only place with foreign declarations, `cinclude`, raw pointers, and `unsafe`. Each module exposes:
  - opaque SafeC handle structs with private fields and `Drop` implementations;
  - `Result`-returning constructors/operations with mapped error types;
  - `pub extern "C" fn` callback thunks where C libraries need callbacks, converting into safe callback interfaces (e.g. `RequestHandler` trait object/reference) and catching/recording errors;
  - documented ownership/lifetime, thread-safety (`Send`/`Sync`), and shutdown rules.
- Compile-time C-interop model: `cinclude("openssl/ssl.h")`, `cinclude("nghttp2/nghttp2.h")`, `cinclude("ngtcp2/ngtcp2.h")`, `cinclude("nghttp3/nghttp3.h")` (or hand-written `extern "C"` opaque declarations when headers expose unsupported macros/types). `build.sh` probes `pkg-config` and passes `--cc-flag`/`--ld-flag`; no external C library is required for the base binary.
- Memory rule: C-allocated objects are owned by a SafeC wrapper, freed exactly once in `Drop`/`close`; borrowed C buffers are copied into safe `str`/`[]u8`/`Vec(u8)` before escaping an FFI call; callbacks never retain pointers to stack temporaries.

### HTTP core, routing, and apps

- `http/limits.sc` defines defaults/maxima as named constants and config structs (header count, line length, body bytes, idle/read/write/keep-alive timeouts, max concurrent connections, max streams per h2/h3 connection).
- `http/request.sc` parses incrementally into a bounded buffer, returns typed errors with HTTP status mapping, and validates framing before handler dispatch. Parsing uses only safe slices/arrays/loops/matches; no raw-pointer indexing.
- `router.sc` defines a `Handler` requirement/trait object (`dyn_ref(_, Handler)` or `dyn_own(Handler)`) taking a `Request` and returning `Response`/`Result`; a `Router` holds route entries protected for reads by `RwLock` or immutable snapshot, with deterministic matching and conflict detection at registration. Static apps and dynamic apps register through the same `Router` API.
- `static_files.sc` resolves paths under `root`, rejects traversal and unsupported symlinks, reads via `std/fs`, and streams/copies with `std/io`/`std/rw`; responses include content type, length, and optional ETag/Range.
- `apps/dynamic_app.sc` (`pragma(dynamic)`) imports `std/dyn.sc`/`std/str.sc`/`std/json.sc`, parses dynamic JSON config into `Dyn`, reads typed values via `Dyn.get`/`try_as_*`, and registers handlers (the simplest faithful form is a dynamic-config router that maps route strings to handler callbacks; if dynamic method/index/operator lowering is required by the app style, it is explicitly tested and must be fixed first rather than emulated via unsafe).

### Protocol adapter boundaries

Define a transport-neutral core interface:

```text
TransportConn: read -> Result(bytes), write(bytes) -> Result(n), close/shutdown
Request parser: HTTP/1.1 stream adapter (http/request.sc)
HTTP/2 adapter: nghttp2 session maps streams to Request/Response through Handler
HTTP/3 adapter: ngtcp2 + nghttp3 maps streams to Request/Response through Handler
```

- **HTTP/1.1 + TLS:** OpenSSL adapter handles handshake/ALPN; `http/1.1` runs over either `TcpStream` or `TlsStream`. TLS config supports cert/key, ALPN protocols (`h2`, `http/1.1`), handshake/read/write timeout, error mapping, and clean `Drop`.
- **HTTP/2:** `nghttp2` adapter owns `nghttp2_session`, feeds received bytes, drains outbound frames, maps streams to request/response tasks; enforces max concurrent streams, header list limits, flow-control windows, GOAWAY/RST_STREAM handling. TLS ALPN `h2` or h2c prior-knowledge mode if enabled.
- **HTTP/3:** optional adapter uses ngtcp2/nghttp3 over UDP; TLS 1.3/QUIC handshake, ALPN `h3`, stream mapping, connection close; tests only run when client/library support is available and the capability report records the exact reason if skipped.
- **Compression:** optional Brotli wrapper (`compress_brotli.sc`) for `Accept-Encoding`/`Content-Encoding` negotiation, with strict size limits and no unsafe outside FFI.

### Build and verification strategy

1. Build and run the dependency-free HTTP/1.1 engine first with safe `std/net` + `std/io` + `std/fs` + `std/json` + `std/cli` + `std/log`/`std/fmt`.
2. Add concurrency worker pool, timeouts/shutdown, metrics, and stress tests; verify no leaked tasks/sockets and deterministic drop ordering.
3. Add safe FFI TLS + HTTP/2 adapters with `--cc-flag`/`--ld-flag` and `pkg-config` detection; test TLS/ALPN/h2 with `openssl s_client`, `curl --http2`, and/or `nghttp`.
4. Add HTTP/3 adapter and capability-gated tests; verify with local `curl --http3` if built with HTTP/3, otherwise an `ngtcp2` client test and explicit capability report.
5. Add dynamic app layer once dynamic lowering is fixed; add tests that run the same handler scenarios on static and dynamic apps.
6. Add/enable supported contracts/laws/proofs for parser/router/response invariants and record proof status; any unavailable M7 proof construct is recorded as a blocker with minimal repro.
7. Add `tests/safety_scan.sh` enforcing zero `unsafe`/`cinclude`/`extern "C"`/raw-pointer operations outside `examples/httpd/ffi/` and documenting any allowed exception in `README.md`.

### Failure/blocker policy (must be enforced during implementation)

Whenever a required SafeC feature fails:

- record a minimal `.sc` repro under `examples/httpd/repros/` or in `examples/BUGS.md`;
- include the exact `safec check`/`build` diagnostic and whether it is a typecheck, SIR lowering, codegen, or runtime issue;
- stop that feature path and continue independent safe work only;
- do **not** introduce `unsafe`, raw syscalls, C header bypasses, a fake/stub handler, or a test marked pass while the feature is missing.

Known candidates to verify early and report if still broken:

- dynamic `Dyn` method/index/operator lowering and integer-key boxing;
- `Task.join` result/opaque `Task` handle lowering;
- safe `std/net` readiness handles, nonblocking mode, real timeout methods, listener shutdown/accept cancellation;
- any `std/fs`/`std/io` lowering issue exposed by serving static files/JSON;
- proof/law features (`derive`/`induct`, `by proof`, contract discharge) not yet available or limited.

## Open questions

1. **HTTP/3 library choice and test client:** `ngtcp2` + `nghttp3` with OpenSSL 3.5+/QUIC APIs vs a vendored/quictls build; local `curl` may not have `--http3`, and `ngtcp2` client tool availability must be probed. Should HTTP/3 be in the first TLS/HTTP2 delivery or a follow-up variant after TLS+HTTP2 is green?
2. **Safe `std/net` API shape:** should the prerequisite expose a safe `Handle`/`PollHandle` type for `std/poll`, or add timeout/nonblocking methods directly on `TcpStream`/`TcpListener`? The answer determines whether the example can use an event loop without any raw handle.
3. **Thread-per-connection vs event loop:** thread-per-connection is simplest and exercises `scope`/`Channel`/`Mutex`; HTTP/2/3 adapters likely need a poll/event loop. Do we standardize on one architecture for all transports (e.g. poll reactor + worker tasks) or keep the base server thread-per-connection and share only the HTTP core/router?
4. **Dynamic app semantics:** should a dynamic app be (a) a compiled `pragma(dynamic)` module with JSON-`Dyn` config and statically typed handlers, or (b) a `Dyn`-driven generic handler registration API that itself relies on dynamic method/index/operator syntax? Option (b) is a stronger showcase but is blocked until those lowering gaps are fixed.
5. **Proof scope:** how much of `docs/plans/compiler-m7-proofs.md` is implemented and available to examples today? Which contracts/laws should be mandatory in the first milestone (`requires`/`ensures` on parser/router, `law` determinism/coverage) versus deferred until M7's `derive`/`induct`/strict gate work?
6. **External dependency policy:** system `pkg-config` libraries only vs optional vendored build directory; should `build.sh` auto-detect and skip unavailable variants, while CI installs OpenSSL/nghttp2/ngtcp2/nghttp3/brotli to exercise the full matrix?


## Blocker status (2026-12-20)

The compiler/stdlib blockers identified above have been addressed in the current tree:

- **Dynamic-file lowering** (`564976e`, plus `728a6ed` for legacy fallback): dynamic operators, truthiness, calls, method/property fallbacks, indexing (including nested writes and compound assignment), implicit boxing/unboxing, and unannotated `Dyn` locals now lower and are covered by `compiler/tests/stdlib/ok_std_dyn_ops`.
- **Task handles and start expressions** (`e3d5120`): `Task(s, R)` is a move-only handle with a real C representation; `start e`/`spawn e` wrap `e` in a zero-arg closure so arguments/captures run in the child; `Task.join` returns `Result(R, Cancelled)` with result storage/cancellation; start/join runtime coverage is in `compiler/tests/stdlib/ok_std_task_join`.
- **Safe `std/net` readiness/timeouts** (`74608e1`): `TcpStream`/`TcpListener`/`UdpSocket` expose safe `handle()`, `TcpListener`/`TcpStream` expose `local_addr`/`peer_addr`, `TcpListener.accept_timeout` maps expiry to `Ok(None)`, and `TcpStream` stores/uses read and write timeouts. Coverage is in `compiler/tests/stdlib/ok_std_net_timeout` (including `std/poll` readiness).
- **Prior lowering fixes still in place:** C stdio streams for `std/io`, cross-unit public constants, drop prototypes/glue, Vec element drops, and trait-object/dynamic wrappers.

Verification after these changes: full conformance `1589 passed, 2 failed`; both failures are the pre-existing tests whose fixtures depend on the removed `spec/examples/*` files (`native/ok_spec_print`, `scripts/ok_map_check`). `proof` suite is `16/16`.

Remaining non-blocking gaps for the first HTTPD milestone:

- `std/derive.sc` and `std/induct.sc` are still absent; HTTPD's initial proof scope uses the working `requires`/`ensures`/`law`/`by test`/`by proof` subset and should record any deferred `derive`/`induct` usage rather than claim it.
- `std/net` still keeps the existing `bind(host, port)`/`connect(host, port)` helpers alongside the new timeout/handle APIs; SocketAddr-shaped `bind`/`connect`, `bind_backlog`, and `connect_timeout` remain optional follow-up work.
- OpenSSL, nghttp2, ngtcp2, and nghttp3 headers all pass `safec check` via `cinclude`; TLS/HTTP2/HTTP3 adapters still need implementation and link-flag testing in `examples/httpd/ffi/`.
