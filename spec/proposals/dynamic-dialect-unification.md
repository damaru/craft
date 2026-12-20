# Proposal: Narrow and Unify `pragma(dynamic)` to Eliminate Dialect Divergence

Status: **Adopted and implemented (Q196, 2026-12-20)** — `DynStr` >2^32-1 spill implemented in `compiler/runtime/dyn/scd_core.c`.
Target phase: **Pre-M10 (`dyn-test-conformance` — Tier 6, order #21)** — decide whether Layer 2 (`pragma(dynamic)`) is deferred to post-v1.0 and adopt unified macro syntax + Q196 `DynStr` spill before M10 starts.
Amends: `spec/dyn.md` §1–§5; `spec/grammar.md`; `spec/language.md` §1.4.

---

## 1. Problem

`spec/dyn.md` defines a two-layer dynamic system:
- **Layer 1 (`std/dyn.Dyn`):** A clean, `Copy`, `Zeroable` tagged value type usable in ordinary static SafeC.
- **Layer 2 (`pragma(dynamic);`):** A per-file dialect that changes lexer keywords (`list` and `map` become reserved keywords *only* in `pragma(dynamic)` files), defaults omitted types to `Dyn`, enables implicit boxing/unboxing, adds dynamic truthiness and method dispatch, and rewrites nested index writes `d[k][j] = v` (which are **E505** in static files).

This creates three concrete problems:
1. **Two languages in one:** Copy-pasting code between a `pragma(dynamic)` file and a normal `.sc` file silently changes syntax (`list[1, 2]`, `map{"a": 1}`), semantics (`if d` truthiness, `d[k][j] = v`), and performance (hidden GC allocations via `Dyn.str_copy`).
2. **Implementation-dependent runtime traps (`dyn.md` §2.1 Q196):** In the 16-byte `Dyn` layout, `Dyn.from(s)` on a `str(static)` longer than $2^{32}-1$ bytes traps, whereas the 8-byte NaN-boxed layout does not share that 32-bit inline length cap—leaking representation details into observable trap semantics.
3. **v1.0 scope bloat:** Maintaining a second type-desugaring dialect, RTTI, and cooperative VM reactor alongside a zero-runtime C99 compiler competes directly with shipping a rock-solid static systems language.

---

## 2. Design Options

### Option A: Defer Layer 2 (`pragma(dynamic);`) to Post-v1; Polish Layer 1 (`std/dyn.Dyn`) — **Recommended**
1. **Keep Layer 1 (`std/dyn.Dyn` + `std/json`) in v1.0** as a normal library type with zero special compiler dialect:
   - Provide clean constructors/macros in `std/dyn` (`dyn.list(...)`, `dyn.map(...)`) using SafeC's existing hygienic macros—**no** dialect-specific reserved keywords `list`/`map`!
   - Support nested mutation cleanly via an explicit method `d.set_path(&["a", "b"], v)` or `d.at_mut("a")?.set("b", v)` (working identically in every `.sc` file).
2. **Fix Q196 layout-dependent trap semantics in Layer 1:**
   - Specify that `Dyn.from(s)` for `s: str(static)` **never traps** on length > $2^{32}-1$ bytes: if `s.len() > 0xFFFFFFFF`, fall back transparently to allocating a `DynStr` (which stores a full `usize` length), so the 16-byte and NaN-boxed representations have **100% identical observable semantics**.
3. **Scope `pragma(dynamic);` as an explicitly experimental / post-v1.0 feature (or separate `safec-script` frontend):**
   - If kept in the spec for v2, eliminate its lexer divergence: use `dyn.list[...]` / `dyn.map{...}` (or standard macro syntax) instead of conditionally reserving `list` and `map`, and require explicit `.as_bool()` or `dyn.is_truthy(d)` rather than altering `if` condition rules.

### Option B: Keep Layer 2 in v1.0, But Unify Syntax & Indexing
Keep `pragma(dynamic);` in v1.0, remove conditional `list`/`map` keywords (use `dyn.list(...)` / `dyn.map(...)` everywhere), and fix Q196's fallback to `DynStr`.
- **Pros:** Removes the lexer split and Q196 inconsistency while keeping scripting mode in v1.0.
- **Cons:** Still carries the full pre-typecheck desugaring pass, RTTI, and VM reactor in v1.0.

---

## 3. Proposed Specification Changes

1. **`spec/dyn.md` §2.1 (Amends Q196):** Require `Dyn.from(s: str(static))` to spill strings with `len > 0xFFFFFFFF` to `DynStr` rather than trapping, guaranteeing identical semantics across 16-byte and NaN-boxed `Dyn` layouts.
2. **`spec/grammar.md` & `spec/dyn.md` §3:** Remove conditional `list` / `map` reserved-keyword status in `pragma(dynamic)` files; replace with standard `std/dyn` hygienic macros (`dyn.list(...)`, `dyn.map(...)`) that work identically in static and dynamic files.
3. **`spec/dyn.md` §1 & §3:** Mark Layer 2 (`pragma(dynamic);`) as **Post-v1.0 / Optional Extension** while keeping Layer 1 (`std/dyn.Dyn` + `std/json`) normative for v1.0.

---

## 4. Examples

```safec
use dyn = include(std/dyn.sc);

// Works identically in EVERY SafeC file — no dialect split, no conditional keywords:
const cfg = dyn.map(
    "host", "localhost",
    "ports", dyn.list(8080, 8443),
);
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Eliminates lexer/grammar divergence between static and dynamic files and fixes a representation-leaking trap in `Dyn.from`.
- **Open Question:** If Layer 2 is deferred to post-v1.0, should `pragma(dynamic);` remain reserved in the parser with a clear diagnostic ("`pragma(dynamic)` is not enabled in v1.0; use `std/dyn.Dyn`")? Recommendation: yes.
