# Proposal: General `From`/`TryFrom` Conversions and Ergonomic `?` Error Plumbing

Status: **Adopted and implemented**: `std/convert.craft` (`From`, `TryFrom`), the
`?` fallback through `From`, `derive.Error`/`derive.ErrFrom` in `std/derive`,
`Result.map_err`, `errobj.with_context`, and `meta.implements`.
Amends/relates: `spec/errors.md` §2.2–§2.3, `spec/lib/error.md`, `spec/lib/errobj.md`, `compiler/prelude/core.craft`, `compiler/src/sema/sugar_try.c`, `spec/proposals/item-and-derive-macros.md`.
Motivation: Craft already has the prelude `ErrFrom(E, F)` protocol used by `?` (`sugar_try.c`) and `own(ErrObj)` in `std/errobj`. However, writing typed application error enums still requires repetitive manual `implement ErrFrom(AppErr, LibErr)` blocks, and Craft lacks general value-conversion requirements (`From`/`TryFrom`) and lightweight error context attachment.

---

## 1. Problem

In real Craft applications combining multiple modules (`std/rw`, `std/json`, `std/net`, `std/cli`, user errors):

1. **Repetitive `ErrFrom` boilerplate:** Every single-payload variant of an application error enum requires a hand-written `implement` block:
   ```craft
   pub enum AppErr {
       Io(rw.IoErr),
       Json(json.JsonErr),
       Net(net.NetErr),
   }
   implement ErrFrom(AppErr, rw.IoErr)     { const from_err = (e: rw.IoErr) -> AppErr => AppErr.Io(e); }
   implement ErrFrom(AppErr, json.JsonErr) { const from_err = (e: json.JsonErr) -> AppErr => AppErr.Json(e); }
   implement ErrFrom(AppErr, net.NetErr)   { const from_err = (e: net.NetErr) -> AppErr => AppErr.Net(e); }
   ```
2. **No standard `From` / `TryFrom` value conversions:** Converting between domain types (`SocketAddr`, `Path`, `String`, `c_int`, custom wrappers) has no canonical protocol, leading to inconsistent `from_*` / `to_*` method names.
3. **Error context attachment is verbose:** Adding a static or formatted context message before `?` requires manual `or else (e) { return Err(...); }` or `.map_err(...)`.

---

## 2. Proposed Additions

### 2.1 Standard `From` and `TryFrom` Requirements (`std/convert.craft` or Prelude)

```craft
pub protocol From(T: type, U: type) {
    fn from(v: U) -> T;
}

pub protocol TryFrom(T: type, U: type, out E: type) {
    fn try_from(v: U) -> Result(T, E);
}
```

**Relationship to `ErrFrom`:**
- `ErrFrom(E, F)` remains the protocol `?` tries first (`sugar_try.c`),
  preserving coherence and the orphan rule (`spec/rules.md` H.3).
- When no `ErrFrom(E, F)` implementation exists, `?` falls back to the
  `From(E, F)` protocol declared in `std/convert.craft` and calls
  `From.from(f)`. A blanket `implement(E, F) ErrFrom(E, F) where From(E, F)`
  was rejected: by H.2 it would overlap every concrete `ErrFrom`
  implementation. The fallback keeps the two requirements independent, and
  `ErrFrom` wins when both are implemented. Identity `?` (`E == F`) still
  bypasses both lookups.

### 2.2 Automatic `ErrFrom` & `Error` Derivation (`derive(d.Error)`)

Using `spec/proposals/item-and-derive-macros.md`, `std/derive.craft` provides `derive.Error` (and `derive.ErrFrom`):

```craft
use d = include(std/derive.craft);

derive(d.Error)
pub enum AppErr {
    Io(rw.IoErr),
    Json(json.JsonErr),
    Net(net.NetErr),
    BadConfig(str(static)),
}
```

Rules for `derive(d.Error)`:
1. Generates `implement error.Error(AppErr)` forwarding `.message()` for variants whose single payload implements `error.Error`, or returning the variant's string/name otherwise.
2. For every single-payload variant `V(P)` whose payload type `P` is **unique** among single-payload variants of `AppErr` and implements `error.Error(P)`, generates:
   ```craft
   implement ErrFrom(AppErr, P) {
       const from_err = (e: P) -> AppErr => AppErr.V(e);
   }
   ```
3. If two variants share the same payload type `P` (e.g., two `IoErr` variants), `derive(d.Error)` skips automatic `ErrFrom(AppErr, P)` (avoiding ambiguity) and lets the user construct those variants explicitly.

### 2.3 Ergonomic `Result` Context Helpers

- `r.map_err(f)` is a prelude `Result` method in `prelude/core.craft`:
  `Ok(v)` passes through and `Err(e)` becomes `Err(f(e))`, with
  `f: (E) -> F` (a named function or capture-free closure).
- `errobj.with_context(r, msg: str(static)) -> Result(T, own(ErrObj))` in
  `std/errobj.craft` wraps a failed `Result(T, E)` (`where Error(E)`) in an
  outer `ErrObj` with `msg` and the original error's message as its cause.
  It is a module function rather than a `Result` method because methods are
  declared in the unit that declares `Result` (`spec/rules.md` H.3).

---

## 3. Coherence & Orphan Rule Check

- `derive(d.Error)` emits `implement ErrFrom(AppErr, P)` in `AppErr`'s defining unit, which always implements the orphan rule (`spec/rules.md` H.3) because `AppErr` is local.
- Library modules continue to avoid cross-library `ErrFrom` implementations (preserving `spec/lib/README.md`'s rule).

---

## 4. Staged Delivery

All three stages are implemented:

1. **Stage 1:** `compiler/std/convert.craft` declares `From(T, U)` and
   `TryFrom(T, U, out E)`; `?` in `sema/sugar_try.c` falls back from
   `ErrFrom` to `From`, and no overlapping blanket implementation is needed.
2. **Stage 2:** `std/derive.craft` exposes `derive.Error`/`Error` and
   `derive.ErrFrom`/`ErrFrom`; `Error` emits the `error.Error` message and
   unique single-payload `ErrFrom` conversions (duplicate payload types are
   skipped). `meta.implements(T, R)` answers the payload `Error` check at
   expansion time.
3. **Stage 3:** `Result.map_err` and `errobj.with_context` are available, with
   end-to-end conformance tests under `tests/meta`, `tests/sugar` and
   `tests/stdlib`.
