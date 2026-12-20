# Proposal: Always Type-Check and Borrow-Check Unused Private Inferred Functions

Status: **Adopted and implemented (ISS-684, M4, 2026-12-20)** — implemented in `compiler/src/sema/unit.c`.
Target phase: **M4 (`generics-requirements` — Tier 1, pick up now, order #4)** — ensure Step 4 HM inference checks uncalled private inferred functions before M5 assumes all functions are typed.
Amends: `spec/type-inference.md` §5; `spec/modules-and-tooling.md` §3.

---

## 1. Problem

`spec/type-inference.md` §5 currently states that an **unused private inferred function** (a private `fn` with omitted parameter/return types that is never called in its unit) is checked for syntax and name resolution only ("or emits a warning"), without full type checking, borrow checking, or contract checking.

This creates a silent code-rot hazard:
1. A developer refactors a struct field or changes a helper signature, and an uncalled private inferred helper (or one only called inside a `when` branch or `test` block not currently active) silently accumulates broken types, borrow errors, or invalid `requires` calls—passing `safec check` with exit 0!
2. It contradicts SafeC's own **definition-site checking** principle (`spec/generics.md` §1, Q99): private HM-inferred functions *already* generalize to polymorphic schemes checked once at definition site (`type-inference.md` §5), so there is **no technical reason** to skip checking them when they have zero call sites!

---

## 2. Design

Because SafeC's private HM inference (`type-inference.md` §3–§5) already checks inferred functions **at definition site** (solving `TyEq`, `Req`, `HasField`, `HasMethod` and generalizing unconstrained type variables into polymorphic parameters):

1. **Always run Step 4 (HM type inference) and Step 5 (borrow checking) on every private inferred function in the unit, even if it has zero call sites:**
   - Any type error, missing field/method on an unconstrained `?T` (already an error at definition site per `type-inference.md` §5), ownership/borrow error, or invalid contract is reported immediately!
   - Mode-inference rules (Q100: omitted param/return types cannot solve to `own`/`ref`/`mut`/`ptr`/`gc`) are enforced at definition site.
   - If the function has unconstrained polymorphic type parameters and zero call sites, it is simply **not monomorphised** in Step 6 (zero dead C99 code emitted), while still having been 100% type- and borrow-checked!
2. **Emit an `unused_fn` lint (default `warn`):**
   - If a private function (inferred or explicitly typed) is unreferenced in non-test mode, emit a standard `unused_fn` warning (suppressible via `--lint unused_fn=allow` or `_`-prefix convention if adopted).

---

## 3. Proposed Specification Changes

1. **`spec/type-inference.md` §5:**
   - Remove the clause permitting unused private inferred functions to skip type/borrow checking.
   - Specify that every private inferred function undergoes full Step 4 (HM inference + generalization) and Step 5 (borrow checking) at its definition site regardless of call-site count; Step 6 (monomorphisation) emits C99 code only for reachable instantiations.
2. **`spec/modules-and-tooling.md` §3:** Add `unused_fn` (default `warn`) to the lint table.

---

## 4. Examples

```safec
// Unused private helper with a bug:
fn dead_helper(x) {
    return x + "bad"; // Now caught IMMEDIATELY by `safec check`, even with 0 callers!
}
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Only surfaces real latent type/borrow bugs in dead private functions that previously slipped past `safec check`.
- **Open Question:** What if a private inferred function has an un-inferable local (e.g., `const v = Vec.new();` never pushed to)? Under full Step 4 checking, `v`'s element type remains an unresolved metavariable (`E305: cannot infer type`), which is the right behavior—just as in Rust and OCaml.
