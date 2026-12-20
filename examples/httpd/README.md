# `examples/httpd` — safe concurrent HTTP server with isolated C interop

`examples/httpd` is a runnable SafeC HTTP server demonstrating a safe HTTP/1.1
core (parser, response writer, router, static files, JSON apps, limits,
keep-alive, chunked transfer, timeouts, graceful shutdown), structured
concurrency (`scope`, `spawn`/`start`, `Channel`, `RwLock`, `Atomic`,
`Condvar`-free signal polling), a dynamic `pragma(dynamic)` app layer, and a
narrow C-interop boundary for TLS and HTTP/2.

Application and core code is **100% safe SafeC**: no `unsafe` blocks, no
`cinclude`, no `extern "C"` calls, no raw pointers, and no `null` outside
`ffi/` (enforced by `tests/safety_scan.sh`). All C interop is confined to
`examples/httpd/ffi/*`.

## Layout

```text
examples/httpd/
  README.md
  PORTING-REPORT.md
  build.sh
  main.sc                 # base HTTP/1.1 entry (no protocol libraries)
  main_tls_h2.sc          # TLS + HTTP/2 entry (OpenSSL + nghttp2)
  config.sc               # CLI + JSON config (Dyn)
  server.sc               # accept loop, worker pool, metrics, shutdown
  server_tls.sc           # TLS accept/worker loop + ALPN h2 dispatch
  transport.sc            # safe Transport requirement + TcpStream impl
  router.sc               # Handler trait object, Router, SharedRouter (RwLock)
  dispatch.sc             # request dispatch with per-request timeout
  metrics.sc              # atomic counters + JSON rendering
  sync_support.sc         # concrete wrappers over std/sync + std/atomic
  static_files.sc         # safe static file handler (canonical root policy)
  proofs.sc               # pure contracts/laws/theorems for core invariants
  http/
    request.sc            # shared Request model + bounded HTTP/1.1 parser
    response.sc           # shared Response model + HTTP/1.1 serializer
    limits.sc             # limits/timeouts/error kinds/status mapping
    chunked.sc            # bounded chunked request decoder + encoder
    util.sc               # safe byte/string/number helpers
  apps/
    hello.sc              # static typed routes (GET/HEAD, params, chunked, slow)
    api.sc                # JSON endpoints using std/json + Dyn
    dynamic_app.sc        # pragma(dynamic) JSON-config route registration
  ffi/
    tls_openssl.sc        # safe OpenSSL TLS 1.2/1.3 wrapper + ALPN + Drop
    h2_nghttp2.sc         # safe nghttp2 session/stream adapter + callbacks
    h2_abi.h              # minimal opaque nghttp2 ABI typedefs
    h3_ngtcp2.sc          # HTTP/3 capability gate (blocked; see report)
    compress_brotli.sc    # optional bounded Brotli helper
  tests/
    http1.sh tls_h2.sh h3.sh stress.sh safety_scan.sh proofs.sh
    brotli_selftest.sc dynamic_config.json
  repros/                 # minimal compiler/stdlib blocker repros
```

## Build and run

```sh
# from examples/httpd
sh build.sh                # probes pkg-config, builds build/httpd_h1,
                           # build/httpd_tls_h2 when OpenSSL+nghttp2 exist,
                           # build/brotli_selftest when Brotli exists, prints
                           # a capability table (HTTP/3 is reported blocked)
build/httpd_h1 --port 8080 --root ./tests --config tests/dynamic_config.json
```

`build.sh` uses the absolute path to `compiler/build/safec`, target
`linux-x86_64`/`linux-aarch64`, `-I .`, `--gc-binding=boehm`,
`--thread-binding=posix`, and passes detected `pkg-config` flags through
`--cc-flag`/`--ld-flag`.

Dependency matrix:

| Variant | Requirement | Status |
|---|---|---|
| `httpd_h1` | no protocol library; std/json+Dyn needs the Boehm GC binding (`libgc.so`) | built/run/tested |
| `httpd_tls_h2` | OpenSSL + nghttp2 (`pkg-config openssl libnghttp2`) | built/run/tested |
| `brotli_selftest` | `libbrotlienc` + `libbrotlidec` + `libbrotlicommon` | built/run/tested |
| `httpd_h3` | OpenSSL + ngtcp2 + nghttp3 | **blocked** by SafeC cinclude limitations (see `PORTING-REPORT.md`) |

Note on "zero external dependencies": the base binary links no protocol C
library, but because `apps/api.sc` and `config.sc` use `std/json`/`Dyn`, the
current toolchain requires `--gc-binding=boehm` and therefore `libgc.so`; the
default target `gc_binding=posix` has no runtime archive in this tree. This is
recorded in `PORTING-REPORT.md`.

## HTTP/1.1 core

* `http/request.sc` parses incrementally from a bounded buffer: request line
  (single spaces, token method, origin-form target, HTTP/1.0 or HTTP/1.1),
  headers (token names, OWS trim, no obs-fold/bare LF), `Content-Length`,
  `Transfer-Encoding: chunked`, `Connection`, and `Expect: 100-continue`.
  It rejects duplicate/conflicting framing, oversized lines/headers/body,
  too many headers, and unsupported versions with typed `HttpErr` values
  mapped to 400/408/413/414/431/501/505.
* `http/response.sc` serializes status line, headers, `Content-Length` or
  `Transfer-Encoding: chunked`, `Connection: keep-alive`/`close`, HEAD
  (headers only, representation length preserved), and 100-continue.
* `http/chunked.sc` decodes bounded chunked bodies (hex size, extensions,
  trailers, max body) and encodes chunked responses.
* `server.sc` uses `scope` + `spawn` worker tasks pulling
  `Option(TcpStream)` jobs from a bounded `Channel`, `Atomic` counters,
  `RwLock` route table reads, signal polling, per-socket read/write timeouts,
  per-request timeout, and graceful shutdown (stop accepting, wake workers,
  drain up to grace, join at the scope barrier). `/metrics` exposes JSON
  counters; `POST /shutdown` requests a clean stop.
* `static_files.sc` serves under a canonicalized root; percent-decoded path
  segments with `..`, NUL or backslash are rejected; canonical target must
  remain under the root (so symlinks cannot escape); files are bounded,
  MIME-typed, ETag'd, and support `If-None-Match` → 304 and HEAD.
* `router.sc` provides `Handler` as a trait object (`dyn_own(Handler)` /
  `dyn_ref(_, Handler)`), `Router.register/get/head/post/put/delete`,
  exact/`:param`/trailing `*` patterns, deterministic specificity (literal
  segment = 2, param = 1, wildcard = 0, tie = registration order), duplicate
  registration rejection, 404/405 (with `Allow`)/400 mapping, and a
  `SharedRouter` protected by `std/sync.RwLock`.
* `dispatch.sc` runs handler dispatch in a `scope timeout(d)` child task so
  timeouts return 504 (workaround for the body-deadline runtime gap; see
  report).
* Limits are configurable via CLI/JSON: request line/header bytes/header
  count/body bytes/connections/workers/timeouts/max streams/static size/
  shutdown grace (`http/limits.sc`).

## Route API and apps

Handlers are safe functions with the signature
`(ref(Request), ref(Params)) -> Response`; `Params.find(name)` reads `:name`
and `*` captures. Static apps register in `apps/hello.sc` and `apps/api.sc`:
`/`, `/hello`, `/hello/:name`, `/slow?ms=N`, `/chunked`, `/echo`, `/error`,
`/api/status`, `/api/echo`, `/api/sum`, `/api/meta`, `/static/*`.

`apps/dynamic_app.sc` is a `pragma(dynamic)` module. It reads the `--config`
JSON file into `Dyn`, iterates `cfg["routes"]` with dynamic indexing, and
registers typed handlers through the same `Router.register` API. Contract:
the config object has a `routes` list; each entry has `method`, `path`, and
`handler` (`"info"` or `"echo"`). Dynamic and static routes share router
matching, conflict detection, limits, and response handling.

## FFI safety boundary

Only `ffi/` may contain `cinclude`, `extern "C"`, raw pointers and `unsafe`.
Each adapter exposes safe `Result`-returning APIs and owns its C resources:

* `tls_openssl.sc`: `TlsConfig` owns `SSL_CTX` (freed in Drop; immutable after
  setup and documented Send/Sync for sharing across workers); `TlsStream`
  owns `SSL` + the `TcpStream` (shutdown/free/take-drop in Drop). ALPN
  selection is a `pub extern "C" fn` thunk choosing `h2` or `http/1.1`;
  `TlsStream` satisfies the safe `Transport` requirement. Handshake/read/write
  map OpenSSL and `errno` failures to typed errors; timeouts map to
  `IoErrKind.TimedOut`.
* `h2_nghttp2.sc`: `H2Conn` owns the nghttp2 session + callback table (freed
  in Drop) and an `H2State` of per-stream request/response buffers. C
  callbacks are `pub extern "C" fn` thunks with C-ABI types; they receive a
  `user_data` pointer to the `H2State` only for the duration of the
  synchronous `mem_recv`/`mem_send` call, copy all C buffers into safe
  `String`/`Vec`, and never expose a callback pointer to core. It enforces
  max streams/headers/header bytes/body, maps streams to `Request`/`Response`
  through `SharedRouter`, supports response DATA via a provider callback,
  SETTINGS/GOAWAY/RST, and satisfies safe `H2Conn.feed/drain/dispatch_ready`.
* `compress_brotli.sc`: bounded 64 KiB `compress`/`decompress` wrappers.
* `h3_ngtcp2.sc`: safe capability gate reporting HTTP/3 unavailable with the
  exact compiler blockers; no fake transport.

## Threat model / assumptions

* Untrusted network input is untrusted bytes: every parse is length-checked
  and bounded; no pointer arithmetic or unchecked indexing in core.
* `--root` is trusted configuration; the static handler still enforces
  canonical containment and refuses traversal/escapes.
* TLS identity comes from configured PEM cert/key; peer certificates are not
  requested (`SSL_VERIFY_NONE` default), matching a server-side TLS endpoint.
* Dynamic app config is trusted configuration (admin-provided); malformed
  config fails startup rather than enabling arbitrary code.
* `unsafe` is limited to `ffi/`; C libraries (OpenSSL/nghttp2/Brotli) are
  trusted for memory safety within their documented APIs.

## Known gaps

See `PORTING-REPORT.md` for exact blockers and minimal repros. Highlights:
HTTP/3 is unavailable due to cinclude limitations; `--proof-report` on the
full binary fails inside `std/error` (standalone `proofs.sc` report passes);
`scope timeout` does not bound the scope body task (worked around on a child
task); `scope` + generic `std/sync`/`std/atomic` in one unit collides with
`safec_thread.h` prototypes (worked around with concrete wrappers in
`sync_support.sc`); `usize`/`c_int` literals are range-limited to 65535;
top-level `const str` emits malformed C; nested Drop fields are not dropped
after a custom Drop; hand-written opaque `extern "C"` types emit bare C names
(worked around with minimal headers); `String`/`Vec` lack `Send`/`Sync`
satisfactions; `Signals.take` collides with the prelude `take` builtin.
`Range` and `Last-Modified` static responses are not implemented; HTTP/2
metrics count connections rather than individual streams.
