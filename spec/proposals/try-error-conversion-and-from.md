# Proposal: General `From`/`TryFrom` Conversions and Ergonomic `?` Error Plumbing

Status: **Draft proposal** (not adopted).
Amends/relates: `spec/errors.md` §2.2–§2.3, `spec/lib/error.md`, `spec/lib/errobj.md`, `compiler/prelude/core.craft`, `compiler/src/sema/sugar_try.c`, `spec/proposals/item-and-derive-macros.md`.
Motivation: Craft already has the prelude `ErrFrom(E, F)` requirement used by `?` (`sugar_try.c`) and `own(ErrObj)` in `std/errobj`. However, writing typed application error enums still requires repetitive manual `satisfy ErrFrom(AppErr, LibErr)` blocks, and Craft lacks general value-conversion requirements (`From`/`TryFrom`) and lightweight error context attachment.

---

## 1. Problem

In real Craft applications combining multiple modules (`std/rw`, `std/json`, `std/net`, `std/cli`, user errors):

1. **Repetitive `ErrFrom` boilerplate:** Every single-payload variant of an application error enum requires a hand-written `satisfy` block:
   ```craft
   pub enum AppErr {
       Io(rw.IoErr),
       Json(json.JsonErr),
       Net(net.NetErr),
   }
   satisfy ErrFrom(AppErr, rw.IoErr)     { const from_err = (e: rw.IoErr) -> AppErr => AppErr.Io(e); }
   satisfy ErrFrom(AppErr, json.JsonErr) { const from_err = (e: json.JsonErr) -> AppErr => AppErr.Json(e); }
   satisfy ErrFrom(AppErr, net.NetErr)   { const from_err = (e: net.NetErr) -> AppErr => AppErr.Net(e); }
   ```
2. **No standard `From` / `TryFrom` value conversions:** Converting between domain types (`SocketAddr`, `Path`, `String`, `c_int`, custom wrappers) has no canonical requirement, leading to inconsistent `from_*` / `to_*` method names.
3. **Error context attachment is verbose:** Adding a static or formatted context message before `?` requires manual `or else (e) { return Err(...); }` or `.map_err(...)`.

---

## 2. Proposed Additions

### 2.1 Standard `From` and `TryFrom` Requirements (`std/convert.craft` or Prelude)

```craft
pub requirement From(T: type, U: type) {
    fn from(v: U) -> T;
}

pub requirement TryFrom(T: type, U: type, out E: type) {
    fn try_from(v: U) -> Result(T, E);
}
```

**Relationship to `ErrFrom`:**
- `ErrFrom(E, F)` remains the requirement queried by `?` (`sugar_try.c`), preserving coherence and the orphan rule (`spec/rules.md` H.3).
- A blanket satisfaction bridges `From` to `ErrFrom` automatically (or `ErrFrom` is unified with `From` where coherence permits):
  ```craft
  satisfy(E: type, F: type) ErrFrom(E, F) where From(E, F) {
      const from_err = (f: F) -> E => From(E, F).from(f);
  }
  ```
  *(Note: Identity `?` where `E == F` continues to bypass `ErrFrom` directly in `sugar_try.c` so `From(T, T)` never collides with blanket rules.)*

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
1. Generates `satisfy error.Error(AppErr)` forwarding `.message()` for variants whose single payload satisfies `error.Error`, or returning the variant's string/name otherwise.
2. For every single-payload variant `V(P)` whose payload type `P` is **unique** among single-payload variants of `AppErr` and satisfies `error.Error(P)`, generates:
   ```craft
   satisfy ErrFrom(AppErr, P) {
       const from_err = (e: P) -> AppErr => AppErr.V(e);
   }
   ```
3. If two variants share the same payload type `P` (e.g., two `IoErr` variants), `derive(d.Error)` skips automatic `ErrFrom(AppErr, P)` (avoiding ambiguity) and lets the user construct those variants explicitly.

### 2.3 Ergonomic `Result` Context Helpers

Add lightweight methods to `Result(T, E)` / `std/errobj`:
- `r.map_err(f)` (ensure full generic closure support in `core.craft` / SIR lowering).
- `r.with_context(msg: str(static)) -> Result(T, own(ErrObj))` (in `std/errobj`) to wrap any `Error(E)` with a zero-boilerplate cause chain before `?`.

---

## 3. Coherence & Orphan Rule Check

- `derive(d.Error)` emits `satisfy ErrFrom(AppErr, P)` in `AppErr`'s defining unit, which always satisfies the orphan rule (`spec/rules.md` H.3) because `AppErr` is local.
- Library modules continue to avoid cross-library `ErrFrom` satisfactions (preserving `spec/lib/README.md`'s rule).

---

## 4. Staged Delivery

1. **Stage 1:** Add `std/convert.craft` (`From`, `TryFrom`) and verify coherence with `ErrFrom` in `sema/coherence.c`.
2. **Stage 2:** Implement `derive.Error` / `derive.ErrFrom` in `std/derive.craft` (depends on Stage 1 of `spec/proposals/item-and-derive-macros.md`).
3. **Stage 3:** Add `with_context` helpers in `std/errobj.craft` and end-to-end multi-module `?` conformance tests.
