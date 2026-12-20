# Proposal: Allow Local Variables to Shadow Prelude Names

Status: **Adopted and implemented (ISS-685, SI-016, 2026-12-20)** — implemented in `compiler/src/sema/hir_build_pat.c`.
Target phase: **M4 (`generics-requirements` — Tier 1, pick up now, order #5)** — quick fix in `src/sema/scope.c` while M4 populates `prelude/`, preventing new prelude additions from breaking user locals.
Amends: `spec/language.md` §6.2 (Q128), §13.1; resolves `compiler/docs/spec-issues.md` SI-016.

---

## 1. Problem

Under `spec/language.md` §6.2 (Q128) and the compiler's reading in `compiler/docs/spec-issues.md` **SI-016**:
- SafeC has a single namespace and forbids shadowing (**E201**) along the **entire lookup chain**, including prelude names.

This creates a **severe forward-compatibility hazard** and immediate ergonomic friction:

1. **Every new prelude addition is a breaking change:** If SafeC adds a new prelude function or type in v0.2 or v1.1 (e.g., `min`, `max`, `swap`, `sleep`, `checkpoint`, `Result`, `Task`, `Cancelled`, `Ordering`), every existing user function that happened to have a local variable or parameter named `const min = ...;` or `var sleep: u64 = ...;` suddenly fails to compile with **E201**!
2. **Everyday variable names collide with prelude items:** Common systems variable names like `min`, `max`, `swap`, `take`, `replace`, `box`, `free`, `sleep`, `ok`, `err`, `str`, `len` can collide with prelude functions/types, forcing awkward renames (`min_val`, `sleep_ms`) even inside tiny helper functions that never call the prelude function.

---

## 2. Design

Preserve SafeC's anti-bug no-shadowing rule **within a unit's own code**, while placing the **prelude in an outer ambient scope** that local bindings and parameters may shadow:

### 2.1 Three-Tier Scope Shadowing Rule
1. **Local vs. Local (FORBIDDEN — E201):** A local variable, parameter, or `match`/`for` binder **cannot** shadow another local variable, parameter, or module qualifier (`use io = ...`) in an enclosing block of the same function. *(Preserves the core safety benefit of Q128: preventing accidental shadowing bugs inside a function body.)*
2. **Local vs. Same-Unit Item (FORBIDDEN — E201):** A local variable **cannot** shadow a top-level item or unqualified imported item declared in the same unit.
3. **Local / Own Item vs. Prelude (ALLOWED):**
   - A local variable or parameter **may** shadow a prelude item (except reserved keywords like `true`, `false`, `null`, `void`, and primitive type keywords `i8`..`u64`, `isize`, `usize`, `f32`, `f64`, `bool`, `char`).
   - A top-level item in a user unit **may** shadow a prelude item (with an optional `prelude_shadow` lint if desired, default `allow`), and users can always reach a shadowed prelude item via explicit qualification `prelude.name` (e.g., `prelude.sleep(10ms)`).

### 2.2 Unqualified Imports vs. Own Items
Keep **E201** when a unit's own top-level item collides with an **explicit unqualified `include(...)`** in the same unit (matching SI-016's second half), because the user explicitly requested both names in the same file.

---

## 3. Proposed Specification Changes

1. **`spec/language.md` §6.2 (Amends Q128):**
   - Clarify that the no-shadowing rule (**E201**) applies within a unit's lexical scopes (locals, parameters, qualifiers, unit top-level items, and explicit unqualified imports).
   - Specify that the implicit **prelude scope** sits outside the unit scope and **may be shadowed** by unit items, parameters, and local bindings (excluding reserved keywords and primitive scalar types `i8`..`u64`, `isize`, `usize`, `f32`, `f64`, `bool`, `char`, `void`).
   - Reserve `prelude.<name>` as an always-available qualified path to any shadowed prelude symbol.
2. **`compiler/docs/spec-issues.md` SI-016:** Mark SI-016 resolved by this rule and update `src/sema/scope.c:scope_declare` to stop the shadowing walk at the unit root (before the prelude scope).

---

## 4. Examples

```safec
// Now valid even though `sleep` and `replace` are in the prelude:
fn backoff(sleep: u64, retries: u32) -> u64 {
    const replace = sleep * 2;
    prelude.sleep(replace); // Still reachable via `prelude.` if needed!
    return replace;
}

// Still rejected (E201) — prevents local-in-local bugs:
fn bad() -> i32 {
    const x = 1;
    {
        const x = 2; // ERROR E201: shadows local `x`
        return x;
    }
}
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Strictly relaxes an overly rigid rule; zero existing valid programs break, and SafeC's prelude can now grow across minor releases without breaking user code.
- **Open Question:** Should primitive scalar names (`i32`, `u8`, `bool`, `char`, `f64`) remain unshadowable? Yes—allowing `const i32 = 5;` would cause extreme readability and parser confusion with zero benefit.
