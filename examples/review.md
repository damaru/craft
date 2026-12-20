# Code Review: `examples/`

Date: 2026-12-20
Baseline: `master` (`7f3c538`)

---

## 1. Bugs in Example Code

### `examples/srg/` (SafeC ripgrep port)

1. **Broken single-`*` glob matcher (`examples/srg/ignore.sc:75-84`)** — **HIGH**
   - When `k == slen`, `k < slen` is false, so `gm(..., slen)` is never called: patterns ending in `*` (e.g. `foo*`) fail to match `foo`.
   - When `*(s + k) == 47` (`/`), it skips calling `gm` at `k`, then increments `k` and **continues past `/`**: `a*b` incorrectly matches `a/x/b`.
   - **Fix:** Check `if gm(p, plen, j, s, slen, k) { return true; }` first (including at `k == slen` and at `/`), then `if k >= slen || *(s + k) == 47 { break; }`.

2. **`-w` whole-word check only tests the first match on a line (`examples/srg/main.sc:148-167`)** — **MEDIUM**
   - On a line like `foobar foo`, `srg -w foo` finds `foo` inside `foobar` at offset 0, fails the word-boundary check, and immediately returns `false` without scanning further on the line.

3. **Non-portable `mem_release` via `realloc(p, 0)` (`examples/srg/main.sc:59-67`)** — **MEDIUM**
   - `realloc(p, 0)` is implementation-defined in C99/C11 and undefined behavior in C23, and calling `realloc(q, 0)` a second time when non-null does not guarantee freeing.
   - `sl = cinclude(stdlib.h)` is already imported, so `sl.free(p)` can be called directly.

4. **Unchecked `realloc` returns (`examples/srg/regex.sc:52-55, 91-94, 106-109`)** — **MEDIUM**
   - `Prog.emit`, `Buf.push`, and `I32.push` overwrite `data` without checking for `null` on OOM before writing `(data + n)[0]`.

5. **Hardcoded Linux x86-64 struct offsets (`examples/srg/main.sc:25-27`)** — **LOW**
   - `D_NAME_OFF = 19`, `ST_SIZE_OFF = 48`, and `ST_MODE_OFF = 24` are Linux x86-64 glibc-specific and will silently misread fields on ARM64, 32-bit targets, musl, or macOS.

6. **`parse_int` silently skips non-digits and ignores overflow (`examples/srg/main.sc:135-145`)** — **LOW**
   - Invalid numeric arguments such as `-A 1x2` silently parse as `12` instead of reporting an error.

---

### `examples/json_rpc/`

1. **`http_client.post` returns raw HTTP headers + body (`examples/json_rpc/http_client.sc:133-146`)** — **HIGH**
   - The doc comment states it returns the raw response *body*, and `examples/json_rpc/json_rpc.sc:26` passes the result directly to `json.parse(...)`, but `post` never strips the `HTTP/1.1 200 OK\r\n...\r\n\r\n` header block — so `json.parse` will always fail on real HTTP responses.

2. **Short-write bug on TCP send (`examples/json_rpc/http_client.sc:127-130`)** — **MEDIUM**
   - `stream.write(req.as_bytes())` is called once and its returned byte count is ignored; partial writes on TCP sockets will silently truncate large requests. Should loop until all bytes are written.

3. **Unused `HttpErrKind.TooLarge` / unbounded response read (`examples/json_rpc/http_client.sc:12, 135-145`)** — **LOW**
   - `HttpErrKind.TooLarge` is declared in the error enum, but the read loop grows `out` without any size cap.

4. **`Dyn` string indexing fails `safec check` (`examples/json_rpc/json_rpc.sc:40-58`)** — **MEDIUM**
   - Fails with 8 `E300: index has type 'str(static)', which is not an integer type` errors because `Dyn` does not yet satisfy `Index`/`IndexSet` for `str` keys (or the example should use `Dyn` map accessors).

---

### `examples/cat/cat.sc`

- Clean, idiomatic 100% safe SafeC.
- **Minor UX issues:**
  - `copy_file` reports `"read error"` even when `rw.copy_all` failed on writing to stdout (e.g. `EPIPE` or disk full).
  - `copy_stdin` returns `false` without printing an error via `report("-", ...)`.

---

### `examples/tensor/tensor.sc`

- Intentional const-generic stress test (`10` errors on `safec check`), but contains two syntax/type bugs in the file itself alongside the expected const-generic gaps:
  - **Line 38:** `fn offset_of(R: u64)` is missing the `const` keyword (`const R: u64`), causing `E308: 'R' is a type and cannot be used as a value`.
  - **Line 108:** Uses Rust-style `Result((), ())` and `Ok(())`; SafeC has no `()` unit tuple (it uses `void` / bare `Ok`, producing `E399`/`E319`).

---

## 2. Live `safec check` / `safec build` Status vs `examples/BUGS.md`

| Example | `safec check` | `safec build` | Notes |
|---|---|---|---|
| `examples/cat/cat.sc` | **PASS** | FAIL | `E600-slice: cannot lower fmt.sc` + `call to generic function 'copy_all' is not lowered yet` |
| `examples/print/print.sc` | **PASS** | FAIL | `E600-slice: cannot lower fmt.sc` + `call to generic function 'format' is not lowered yet` |
| `examples/print-types/print-types.sc` | **PASS** | FAIL | Same as `print.sc` |
| `examples/map/map.sc` | **PASS** | — (no `main`) | `BUGS.md` §3 (`E508`) is now **resolved** |
| `examples/json_rpc/http_client.sc` | **PASS** | — | `BUGS.md` §5 ("missing `http_client.sc`") is now **stale** |
| `examples/json_rpc/json_rpc.sc` | FAIL (8× `E300`) | — | `Dyn[str]` indexing not satisfied |
| `examples/srg/main.sc` | **PASS** | — | Builds via `examples/srg/build.sh` |
| `examples/tensor/tensor.sc` | FAIL (10 errs) | — | Expected const-generic stress test + 2 syntax typos above |

---

## 3. Hygiene & Stale Artifacts

- **Generated artifacts in `examples/`:** Compiled binary `examples/srg/srg` and 8 generated `.sci` cache files (`examples/*/*.sci`, `examples/repros/*/*.sci`) are present in the working tree and should be cleaned up or gitignored.
- **Stale entries in `examples/BUGS.md`:**
  - §3 (`map.sc` `E508` on `Hash.consistent`) is fixed (`map.sc` now passes `safec check`).
  - §5 (`http_client.sc` missing) is fixed (`http_client.sc` now exists and passes `safec check`).
  - §2 (`cat.sc` `E300 mut(W)` in `io.sc`/`fs.sc`) no longer reproduces; `cat.sc` now fails at build with `E600-slice: cannot lower fmt.sc` and `call to generic function 'copy_all' is not lowered yet`.
