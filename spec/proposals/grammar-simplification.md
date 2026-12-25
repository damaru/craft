# Proposal: Grammar Simplification and Surface Reduction

Status: **Partially adopted**: Tier 1 implemented; Tier 2 items 2.1 (remove C-style `for`), 2.3 option B (`where R(T)` only), and 2.6 (uniform `[...]` / `{...}` dynamic literals) implemented. Item 2.4 is **skipped** (retain current `Result`/`or` forms). Item 2.5 is **implemented**: every surface pointer/borrow spelling is retained and normalized in the parser to ordinary type-constructor application AST. Item 2.2 (remove `default`; scalar `_` wildcard everywhere, including `select` fallback) implemented. Tier 3.2 is implemented (brace-ending expressions need no trailing `;`; block constructs may stand as tail values); Tier 3.1 and 3.3 are deferred.
Amends/relates: `spec/grammar.md`, `spec/language.md` §1.4–§1.5, §4.2, §6–§8, `compiler/src/syntax/tok.h`, `compiler/src/syntax/ast.h`, `compiler/src/syntax/parse_*.c`, `book/`.
Motivation: Craft's grammar has accumulated **39 reserved keywords**, **~28 contextual keywords**, **13 disambiguation rules**, and multiple synonymous spellings for the same construct. Trimming redundant grammar branches shrinks the parser, simplifies error recovery, reduces the surface area for `libcraft_syntax`, `std/vm`, and future `craft fmt`/`craft lsp` tooling, and makes the language easier for both humans and LLMs to read and write.

---

## 1. Problem

A review of `spec/grammar.md` and `compiler/src/syntax/` shows four sources of unnecessary grammar branching:

1. **Retired migration aliases still accepted by the lexer/parser** (`fn @name`, `@`, `law`, `switch`). *(Note: `macro` and `theorem` are intentionally kept.)*
2. **Duplicate spellings for identical semantics** (C-style `for` vs `for-in`/`while`, `default` vs `_` in `match`, `T or E` vs `Result(T, E)`, `where R(T)` vs `where T: R`, `ref T`/`mut T` vs `&T`/`^T`, `e or f` vs `e or else`).
3. **Lexical mode splits** (`list[...]` and `map{...}` turning `list`/`map` into reserved keywords only inside `pragma(dynamic)` files).
4. **Special-case expression/type productions** that behave like ordinary calls or constructors (`own T`/`ptr T`/`gc T` prefix-word guessing, `sizeof`/`alignof`/`typeof`, `start`/`spawn`).

Every redundant branch must be parsed, represented in the AST (`NodeKind`/`NF_*`), checked in `sema`, lowered in `sir`/`codegen`, documented in `book/`, and mirrored in `libcraft_syntax` and `std/vm`.

---

## 2. Design Principle: One Canonical Form Per Concept

> If two syntactic forms have identical semantics and identical runtime behavior, keep the single clearest form and remove the synonym.

Changes are grouped into **three tiers** by migration impact so they can be adopted incrementally.

---

## 3. Tier 1 — Zero-Risk Cleanup (Retire Deprecated Aliases)

These forms are already marked deprecated or unused in `spec/grammar.md` and `book/verify.sh`. Removing them loses **zero** expressive power.

| # | Remove | Canonical Replacement | Grammar / Parser Impact |
|---|---|---|---|
| 1.1 | `fn @name(...)` and `@` punctuator | `comptime fn name(...)` | Drops `P_AT` from `tok.h`, removes alias branch in `parse_item.c`. |
| 1.2 | `law name(...) -> prop by ...;` | `theorem name(...) -> prop by ...;` | Drops `law_decl`, `NK_LAW`/`NK_SAT_LAW` alias branches in `parse_req.c`/`parse_item.c`, and contextual word `law`. (`theorem` is kept as the single canonical form.) |
| 1.3 | `switch` reserved keyword | `match` | Drops `KW_SWITCH` from `tok.h` (unused in `spec/grammar.md`). |

**Explicitly kept:** `macro` (clear visual distinction for syntax-returning compile-time functions) and `theorem` (canonical proof/law declaration).

**Net effect:** −1 reserved keyword (`switch`), −1 punctuator (`@`), −1 contextual word (`law`), −1 item production (`law_decl`).

---

## 4. Tier 2 — Collapse Redundant Dual Spellings (High Value, Moderate Migration)

Each item below removes a duplicate syntax where Craft currently maintains two ways to write the exact same thing.

### 2.1 Remove C-style `for (init; cond; step)`
- **Keep:** `for x in iter` (ranges `0..n`, `0..=n`, slices/iterables) and `while cond`.
- **Drop:** `for (for_init; cond; for_step)` (`NK_FOR_C`, `for_init`, `for_step`, special assignment-in-header parsing in `parse_loop.c`, and `build_for.c` C-for lowering).
- **Why:** C-style `for` is the single largest unnecessary loop branch in the parser and SIR builder; every non-range loop is already clearer as `var i = ...; while cond { ...; i += step; }`.

### 2.2 Remove `default` in `match` arms
- **Keep:** `_ => { ... }` (the universal wildcard pattern already allowed at every pattern depth).
- **Drop:** the `default` keyword and `default => { ... }` arms in `match` and `select`; the select fallback is the bare wildcard arm `_ => { ... }`.
- **Status:** implemented. `default` is an ordinary identifier and `KW_DEFAULT` is removed.

### 2.3 Unify `where` constraint syntax
- **Decision:** Option B — universal `where R(T)` only; the former `where T: R` sugar and `NF_SUGAR` ambiguity are removed.
- **Status:** implemented.

### 2.4 Unify Result type and `or` fallback forms
- **Current:** Two type spellings (`Result(T, E)` and `T or E`) plus three expression error operators (`e?`, `e or fallback`, `e or else (err) { ... }`).
- **Decision:** **skipped**. Retain the current type and expression spellings; no grammar or keyword changes.

### 2.5 Unify pointer/borrow type prefixes (`&`, `^`, `own`, `ptr`, `gc`)
- **Decision (implemented):** keep **all** surface forms:
  `&T`, `^T`, `ref T`, `mut T`, `ref(a, T)`, `mut(a, T)`,
  `own T`, `own(T)`, `ptr T`, `ptr(T)`, `gc T`, `gc(T)`, and
  `ptr const T`.
- **Parser/AST design (implemented):** the parser still recognizes the contextual prefix spellings, but normalizes every form to an ordinary type-constructor application AST:
  `&T` → `ref(T)`, `^T` → `mut(T)`, prefix words → their constructor
  applications, and `ptr const T` → `ptr(const(T))`. Type elaboration then
  resolves `ref`, `mut`, `own`, `ptr`, `gc`, and `const` as ordinary
  constructors rather than special `TYPFX_WORD` forms.
- `NK_TY_PREFIX`/`TYPFX_WORD` are removed; `ref`, `mut`, `own`, `ptr`, `gc`
  and `const` resolve as builtin DK_CTOR constructors throughout parsing,
  HIR, interfaces, layout, proofs, and tests. Source surface spellings remain
  unchanged.

### 2.6 Remove the dynamic-only lexical mode (`list[...]` / `map{...}`)
- **Current:** `list` and `map` were literal prefixes only in `pragma(dynamic)` files.
- **Decision:** use uniform `[a, b]` / `{ k: v }` dynamic literals; `list` and `map` are ordinary identifiers in every file. No context-sensitive keyword reservation remains.
- **Status:** implemented (with `spec/dyn.md`, parser, tests, examples, and docs updated).

---

## 5. Tier 3 — Deeper Structural Simplifications (Evaluate Before Adopting)

These are higher-impact syntax changes; they simplify the grammar significantly but touch more existing code and `book/` examples.

### 3.1 Move call-shaped primitives out of `primary` into prelude/std intrinsics
- **Status: Deferred.** Keep `sizeof`, `alignof`, and `typeof` as grammar forms; moving them to prelude intrinsics does not remove compiler layout/typeof support and adds type-vs-value and shadowing complexity.
- `sizeof(T)`, `alignof(T)`, `typeof(e)` -> prelude/meta intrinsics (already parsed like calls in `arg_term`!). Drops `KW_SIZEOF`, `KW_ALIGNOF`, `NK_SIZEOF`, `NK_ALIGNOF`, `NK_TY_TYPEOF`, and contextual `typeof`.
- `forall(x: T, p)` / `exists(x: T, p)` -> could remain special forms (since `x: T` is a binder), or use closure syntax `forall((x: T) => p)` which parses as an ordinary call with zero grammar special cases!

### 3.2 Unify `block_stmt` and `expr_stmt`
- **Status: Implemented.**
- In `spec/grammar.md` §2.6, `if`, `match`, `block`, `unsafe`, and `scope` appear in both `block_stmt` (no `;` required) and `primary` (expression).
- Keep one rule: any expression whose syntactic form ends in `}` needs no trailing `;` in statement position (the same rule Rust uses). This removes the duplicated `block_stmt` list.

### 3.3 Separate generic arguments from call arguments (`[T]` vs `(T)`) *(Exploratory)*
- **Status: Deferred.** Not recommended without a major edition boundary.
- Overloading `(...)` for grouping, tuples, closures, function types, *and* generic arguments is the root cause of neutral `arg_term` parsing (disambiguation rules #4, #5, #6).
- Using `[T]` for generics (e.g., `Vec[i32]`, `map[K, V]`) would eliminate neutral `arg_term` completely, at the cost of a major syntax migration across all tests, `std/`, and `book/`. Recorded here for completeness; **not recommended** unless a major edition boundary is planned.

---

## 6. Estimated Complexity Reduction (Tiers 1 + 2)

| Metric | Current (`spec/grammar.md`) | After Tier 1 + Tier 2 |
|---|---|---|
| Reserved keywords | 39 | ~36 (`-switch`, `-default`, `-or` optional, `-sizeof`/`-alignof` in Tier 3) |
| Contextual keywords | ~28 | ~18–20 |
| Lexical modes | 2 (normal vs `pragma(dynamic)`) | **1** (uniform lexer) |
| Disambiguation rules (§3) | 13 | ~8–9 |
| AST node kinds (`ast.h`) | ~112 | ~100 (−`NK_FOR_C`, `NK_TY_RESULT`, `NK_DYN_LIST`, `NK_DYN_MAP`, `NK_MAP_ENTRY`, `NK_OR`, `NK_OR_ELSE`, `NK_LAW`/`NK_SAT_LAW` aliases) |

---

## 7. Migration & Verification Plan

1. **Tier 1 first (single PR):**
   - Update `spec/grammar.md` and `spec/language.md`.
   - Remove `fn @`, `@`, `law`, `switch` from `compiler/src/syntax/` (keeping `macro` and `theorem`) and update any remaining legacy tests.
   - Run `sh compiler/ci.sh` + `bash book/verify.sh` + `sh ext-tests/run.sh`.
2. **Tier 2 one item per PR:**
   - Decide each item (2.1–2.6) explicitly before editing.
   - Provide a small mechanical migration script (`sed`/AST rewriter) for `compiler/tests/`, `compiler/std/`, `examples/`, and `book/`.
   - Keep `libcraft_syntax` oracle and full CI green at each step.
3. **Defer Tier 3** until after `libcraft_syntax` and multi-backend codegen are stable, or bundle into a Craft 1.0 grammar freeze.
