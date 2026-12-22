# Safe examples — compiler & stdlib bugs found

The six `spec/examples/*.sc` were moved to `examples/<name>/<name>.sc` and rewritten
toward **100% safe SafeC** (no `unsafe`, no `cinclude`, no raw pointers) except where the
language spec itself mandates otherwise. Builds were run with
`compiler/build/safec check|build`. Everything below is a bug or gap found while doing so.

Status key: ✅ safe & checks clean · ⚠️ safe source, build blocked by a compiler/stdlib bug · ❌ spec stress test (expected to reveal gaps).

---

## Status update (2026-12-20, verified on SIR backend)

All runnable examples now build and run cleanly on the SIR backend:

| example | safe? | check | build & run | notes |
|---|---|---|---|---|
| `cat/cat.sc` | ✅ 100% safe | ✅ pass | ✅ pass | `fs.File` drop prototype + `rw.copy_all` fixed |
| `print/print.sc` | ✅ 100% safe | ✅ pass | ✅ pass | comptime `Tokens`/`block!` type specialization writing via `io.Stdout` and `rw.Writer`; all integer widths, floats, bool, char and strings |
| `print-types/print-types.sc` | ✅ 100% safe | ✅ pass | ✅ pass | prints `42`, `hello` |
| `json_rpc/json_rpc.sc` | ✅ 100% safe | ✅ pass | ✅ pass | build with `--gc-binding=boehm`; tested end-to-end against HTTP JSON-RPC server |
| `srg/main.sc` | ⚠️ `cinclude` + `unsafe` | ✅ pass | ✅ pass | `-w`, single-`*` glob, `free()`, `realloc` OOM checks fixed |
| `map/map.sc` | ✅ 100% safe | ✅ pass | — (library, no `main`) | `Hash.consistent` law checks clean |
| `tensor/tensor.sc` | ✅ 100% safe | 1 intentional err | — | only `[GAP 4]` (`E002: move of moved value 'self'` at line 91); all 9 const-generic/`Ok(())` errors resolved |

Resolved sections below (kept for historical context):
- **§1 (`fmt.sc` / `format` lowering)** — **FIXED**. Cross-unit generics and `std/fmt.sc` lower on SIR.
- **§2 (`cat.sc` / `io.sc` / `fs.sc` generic writers)** — **FIXED**. `cat.sc` builds and runs cleanly.
- **§3 (`map.sc` `E508 Hash.consistent`)** — **FIXED**. `map.sc` passes `safec check` (exit 0).
- **§4 (`tensor.sc` const-generics)** — **9 of 10 errors FIXED**; only the documented `[GAP 4]` move check remains.
- **§5 (`json_rpc.sc` + `http_client.sc`)** — **FIXED**. `http_client.sc` shipped; `json_rpc.sc` builds with `--gc-binding=boehm` and passes end-to-end HTTP JSON-RPC tests (also fixed SIR `CV_STR` >128-byte buffer overflow in `emit_sir_stmt.c` and `Result.ok`/`Option.ok_or` lowering in `emit_call.c`).
- **§6 (cross-unit generic methods)** — **FIXED** on SIR; legacy emitter is now explicit opt-in (`--emit=legacy`).

## 1. `fmt.sc` cannot be lowered — blocks all safe integer printing  ⚠️ (HIGH)

`examples/print/print.sc` and `examples/print-types/print-types.sc` were rewritten to print a
computed `i32` through the safe path `text.String.format(&v)` + `io.println(...)`. Both `check`
clean but `build` fails:

```
safec: error: E600-slice: cannot lower fmt.sc
safec: error: E600-slice: call to generic function 'format' is not lowered yet
```

**Impact:** there is currently *no* safe way to print a computed integer. The only working path
is a host-provided foreign `print_i32`, which spec §13.3 makes necessarily `unsafe`. So the
"maximum safety" goal is blocked by this gap. `std/fmt.sc` (and the generic `format` dispatch)
must be lowered before safe numeric output exists.

**Root cause (located).** The compiler has two call-lowering paths and only one handles generics:
- `lower/emit_call.c:273` (`emit_call_direct`, the SIR path) monomorphizes correctly: when `e->mono`
  is set and the callee satisfies `lv_fn_needs_mono`, it calls `mono_request(...)` for an instantiated
  instance and emits a call to it. (The `repros/r02` generic baseline goes through here and builds.)
- `lower/emit_expr.c:1178` (`ex_call`, the HIR path) has **no** monomorphization handling and just
  bails: `if (lv_fn_needs_mono(cd)) → "call to generic function '%s' is not lowered yet"`.

fmt.sc's `format` call reaches the HIR path (`ex_call`) and bails. `lv_fn_needs_mono`
(`lower/view.c:73`) is true for any function with a type/const parameter (lifetime params are erased
and don't count). **Fix direction:** route these calls through the SIR/mono path, or give `ex_call`
the same instantiation handling `emit_call_direct` has — noting the HIR call site may lack the type
arguments monomorphization needs, which is likely why the SIR path exists at all.

---

## 2. `io.sc` / `fs.sc` generic writer helpers fail at build with E300  ⚠️ (HIGH)

`examples/cat/cat.sc` (safe rewrite using `rw.copy_all`, `fs.File`, `io.eprintln`) `check`s clean
but `build` fails inside the stdlib:

```
compiler/std/fs.sc:385:28: error: E300: cannot unify 'mut(_, File)'  with 'mut(_, W)'
compiler/std/io.sc:262:28: error: E300: cannot unify 'mut(_, Stdout)' with 'mut(_, W)'
compiler/std/io.sc:263,268,269,274,279: same
```

These are the stdlib's own calls to `rw.write_str(^out, s)`, `rw.write_all(^dst, ...)`, and
`rw.copy_all(...)`. The generic parameter `W` in `mut(W)` is not being bound during lowering.

**Two findings here:**
- **check/build inconsistency:** `safec check` on `cat.sc` passes, but `safec build` surfaces these
  E300s. `check` is not validating the imported units' bodies the way `build`/lowering does.
- `io.sc`'s own header says *"EARLY DRAFT — verified with `safec check` only (NOT runtime-tested)"*,
  which is exactly why this was never caught: these helpers were never lowered.

**Impact:** any program that calls `io.println/eprintln/print/eprint`, `fs.copy`, or `rw.copy_all`
fails to build. This is the core I/O surface, so it blocks cat.sc and most real programs.

---

## 3. `Hash` requirement declares no laws — `law consistent` is E508  ⚠️ (MEDIUM)

`examples/map/map.sc` ends with:

```
satisfy Hash(Key) { const hash = hash_key; law consistent by test(sample(256)); }
```

`check` reports:

```
examples/map/map.sc:130:44: error: E508: `consistent` is not a law of requirement `Hash`
```

Root cause: `std/hash.sc` declares `pub requirement Hash(T) where Eq(T) { fn hash(...) }` with
**no laws**, and carries `// TODO(M7-RULES): Attach Hash consistency law in M7`. So the example
(which is *correct* per `spec/lib/hash.md`) cannot state the law until the requirement gains it.
The example is left as-is (faithful to the spec); the gap is in `std/hash.sc` / the M7 law work.

---

## 4. `tensor.sc` — const-generic stress test reveals real gaps  ❌ (expected)

`examples/tensor/tensor.sc` is explicitly *"Not compiled. It is a stress test of the spec"*
(see `spec/proposals/tensor-view-stress-test.md`, gaps resolved by Q205). `check` reports 10
errors, which are the very gaps it was written to expose:

- `E308: 'R' is a type and cannot be used as a value` — `for k in 0..R` where `R` is a `const` type param.
- `E511: 'R' has no compile-time value` / `E308: argument 3 of TensorView must be a constant` — using `R` as a const argument.
- `E300: cannot unify 'u64' with 'usize'` — const-param arithmetic width.
- `E399: tuple literal with 0 elements` / `E319: variant 'Ok' has a 'void' payload` — `Ok(())` handling.

These are documented spec-stress items (Q205 / `[GAP n]` markers in the file), not new bugs, but
they confirm the const-generic machinery is still incomplete. Left as-is on purpose.

---

## 5. `json_rpc.sc` — missing local module + dynamic names unresolved  ⚠️ (MEDIUM)

`examples/json_rpc/json_rpc.sc` `check` reports 8 errors:

```
error: E200: cannot find module 'http_client.sc'   (searched examples/json_rpc, compiler/std)
error: E200: unresolved name 'Dyn'   (and String, Vec, http ...)
```

- `http_client.sc` is described in the file as *"an example-local module, not part of libsafec"*,
  but it was never shipped with the example. It needs to be created (a minimal `post(url, body)`
  over `std/net.sc` `TcpStream` would do).
- Once the module resolves, `Dyn` / `map{...}` / `list[...]` (the `pragma(dynamic)` features) still
  need to resolve — either `Dyn` must be imported or `pragma(dynamic)` must bring it into scope.
  Worth confirming whether `pragma(dynamic)` is supposed to auto-import `Dyn`.

---

## Summary table

| example | safe? | check | build | blocking bug |
|---|---|---|---|---|
| cat | ✅ rewritten | pass | **fail** | #2 E300 generic `mut(W)` in io/fs |
| print | ✅ rewritten | pass | **fail** | #1 fmt.sc not lowered |
| print-types | ✅ rewritten | pass | **fail** | #1 fmt.sc not lowered |
| map | ✅ (already) | 1 err | — | #3 Hash has no laws |
| tensor | ✅ (already) | 10 err | — | #4 const-generic stress (expected) |
| json_rpc | ✅ (already) | 8 err | — | #5 missing http_client + Dyn |

### Priority for fixing (compiler/stdlib side)
1. **#2** — generic `mut(W)` inference for `rw.write_str/write_all/copy_all` (blocks all I/O). Also make `check` catch what `build` catches.
2. **#1** — lower `fmt.sc` + generic `format` (blocks safe integer printing).
3. **#3** — add the `Hash` consistency law to `std/hash.sc` (M7).
4. **#5** — ship a minimal `http_client.sc`; clarify `pragma(dynamic)` / `Dyn` scoping.

---

## Repro findings — the bug is stdlib-specific, not a fundamental generics gap

Minimal user-level programs were written to isolate each bug. **Basic generic machinery works:**

| repro | shape | result |
|---|---|---|
| A | `fn g(W: type, w: mut(W))` called with explicit type arg | ✅ builds |
| B | same, type arg **inferred** from `^s` | ✅ builds |
| C | `fn render(T: type, v: &T) where Show(T)` calling `v.show()` (requirement dispatch) | ✅ builds |
| D | `fn g(W: type, w: mut(W), n) where Writ(W)` — `mut(W)` **plus** a `where` clause | ✅ builds |

So generic `mut(W)` params, type inference, `where`-clause constraints, and requirement-dispatched
calls all lower fine in isolation. **The failures are specific to the stdlib modules and their import
graph**, which narrows the search:

- **#2 (E300 in `io.sc`/`fs.sc`):** repro D has the exact shape of `rw.write_str` (`mut(W)` + `where`)
  and passes. So the E300 is *not* generic inference per se — it is triggered by something specific to
  `std/rw.sc`'s `Writer(W)` satisfaction, the `str` argument, or the lifetime of the `^out` borrow when
  the whole std import graph is lowered together. Reproduce by building anything that imports `std/io.sc`.
- **#1 (`fmt.sc` not lowered):** repro C (requirement dispatch) passes, so the trigger is `fmt.sc`'s
  specific structure — most likely the lifetime-parameterized generic struct method
  `Formatter(a: lifetime).put(T: type, ...) where Format(T)` (and/or `str.sc`'s `String.format(T, v)`),
  not requirement dispatch in general.

**Practical upshot for fixing:** start from a passing repro (D or C) and morph it toward the stdlib
shape (add the lifetime param / `str` arg / `Writer`-style satisfaction) until it breaks — that will
pinpoint the exact lowering gap faster than reading the stdlib top-down.

---

## 6. ROOT CAUSE found: cross-unit generic methods are never monomorphized  🔴 (the real bug behind #1, #2, and Vec)

Isolated with a minimal two-file repro: **`examples/repros/r03_cross_unit_generic/`**
(`mybag.sc` + `imp_main.sc`). Build it:

```
safec build examples/repros/r03_cross_unit_generic/imp_main.sc -o /tmp/r03
# mybag.sc: error: E405: cannot build the body of instantiation 'new'
# safec: error: E600-slice: call to generic function 'read' is not lowered yet
# safec: error: E406: link failed: unresolved symbol '...internal_use'
```

**The boundary is precise:**
- A generic struct + generic methods + `where Copy(T)` + `Option(T)` returns **all lower and run
  fine when defined in the same unit as the caller** (`repros/r02`, and `sig_push`/`sig_rett`/`sig_opt`).
- The **same** generic methods **fail when the type comes from an imported unit** (`include(...)`):
  the calling function's body does not lower ("call to generic function 'X' is not lowered yet") and
  is not emitted, so the link step reports an unresolved symbol. This holds whether the call site is
  in the importer **or inside the imported module itself** (a non-generic fn in `mybag.sc` that calls
  the generic methods fails identically).

**So the defect is:** generic-method monomorphization/lowering is not performed for generics whose
defining unit is imported. Same-unit generics work; cross-unit generics do not.

**This one bug explains all three observed failures:**
- **Vec** (`std/vec.sc` is imported): every method (`push`/`pop`/`get`/`next`/…) is a generic method
  on an imported type → none lower → "cannot lower vec.sc".
- **fmt.sc / io.sc** (#1, #2): they call generics across module lines (`String.format`→fmt, `io`→`rw`),
  the same cross-unit path.
- The `E300` in #2 and the `not lowered` in #1 are two symptoms of generics not being monomorphized
  across units.

**Where to look:** the monomorphization request path — `lower/emit_call.c:273` (`mono_request`, which
only fires when `e->mono` is set) vs the HIR bail at `lower/emit_expr.c:1178`; plus how an imported
unit's generic instantiations are (or aren't) registered before lowering (`driver/unit_pipe.c`,
`lower/lower_api.c`, `sema/gen_hooks.c` — all currently modified in the working tree).

**Fix shape:** ensure generic instantiations reachable from an imported unit are monomorphized the
same way as same-unit ones — i.e. when lowering a call whose callee is generic and whose defining
unit ≠ the current unit, still emit/lookup the monomorphized instance instead of bailing.