# Proposal: Grammar Simplification and Surface Reduction

Status: **Partially adopted**: Tier 1 implemented (retired `fn @`/`@`, `law`, `switch` syntax removed); Tier 2 items 2.1 (remove C-style `for`), 2.3 option B (`where R(T)` only), and 2.6 (uniform `[...]` / `{...}` dynamic literals) implemented. Other Tier 2–3 items remain draft.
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
- **Drop:** `default => { ... }` in `arm_head` (`NF_DEFAULT`).
- **Note:** If `select` also uses `_ => { ... }` instead of `default => { ... }`, `KW_DEFAULT` can be dropped from the reserved keyword list entirely.

### 2.3 Unify `where` constraint syntax
- **Current:** Both `where R(T)` and `where T: R` (`NF_SUGAR`).
- **Proposed:**
  - **Option A (Recommended):** Keep `T: R` for single-parameter requirements and `R(T, U)` only for multi-parameter requirements — *or* keep `R(T)` universally if uniformity is preferred over Rust-style familiarity.
  - Pick **one** canonical rule and remove `NF_SUGAR` ambiguity from `parse_req.c` and formatter/docs.

### 2.4 Unify Result type and `or` fallback forms
- **Current:** Two type spellings (`Result(T, E)` and `T or E`) plus three expression error operators (`e?`, `e or fallback`, `e or else (err) { ... }`).
- **Proposed:**
  - **Types:** Keep `Result(T, E)` only (drops `result_type` precedence level in `parse_type.c` and eliminates disambiguation rule #10 for `or`).
  - **Expressions:** Keep `e?` for propagation and `match e { Ok(v) => ..., Err(err) => ... }` (or a single `e or fallback` / `e or (err) { ... }` form instead of two separate `or` / `or else` productions).
  - Dropping `or` in types and collapsing `or`/`or else` removes `KW_OR` if `match` + `?` + `.unwrap_or(...)` are used, or reduces `or_level` to a single clean production.

### 2.5 Unify pointer/borrow type prefixes (`&`, `^`, `own`, `ptr`, `gc`)
- **Current:** `prefix_op = "const" | "&" | "^" | ident` where `own`, `ptr`, `gc`, `ref`, `mut` are magic contextual prefix words, while `&T` / `^T` duplicate `ref T` / `mut T`.
- **Proposed:**
  - Drop `ref T` and `mut T` prefix-word aliases; keep `&T` / `^T` (and `&a T` / `^a T` or `ref(a, T)` / `mut(a, T)` only when an explicit lifetime is named).
  - Evaluate writing `own(T)`, `ptr(T)`, `ptr(const T)`, `gc(T)` as ordinary `path(type_arg_list)` type constructors instead of `prefix_op` words — this removes `TYPFX_WORD` guesswork from `parse_type.c` completely!

### 2.6 Remove the dynamic-only lexical mode (`list[...]` / `map{...}`)
- **Current:** `list` and `map` are ordinary identifiers in normal Craft files, but become reserved keywords in `pragma(dynamic)` files solely to parse `list[...]` and `map{...}` (`NK_DYN_LIST`, `NK_DYN_MAP`, `NK_MAP_ENTRY`, disambiguation rule #12).
- **Proposed:** Replace with either:
  - macro/constructor syntax (`dyn.list(...)`, `dyn.map(...)`, or `list!(...)` / `map!{...}` using the existing `!` token-tree macro sugar), **or**
  - make `[a, b]` / `{ k: v }` work uniformly without context-sensitive keyword reservation.
- **Why:** Eliminates the only file-mode-dependent lexical rule in Craft, simplifying both `lexer.c` and `libcraft_syntax` / `std/vm`.

---

## 5. Tier 3 — Deeper Structural Simplifications (Evaluate Before Adopting)

These are higher-impact syntax changes; they simplify the grammar significantly but touch more existing code and `book/` examples.

### 3.1 Move call-shaped primitives out of `primary` into prelude/std intrinsics
- `sizeof(T)`, `alignof(T)`, `typeof(e)` -> prelude/meta intrinsics (already parsed like calls in `arg_term`!). Drops `KW_SIZEOF`, `KW_ALIGNOF`, `NK_SIZEOF`, `NK_ALIGNOF`, `NK_TY_TYPEOF`, and contextual `typeof`.
- `forall(x: T, p)` / `exists(x: T, p)` -> could remain special forms (since `x: T` is a binder), or use closure syntax `forall((x: T) => p)` which parses as an ordinary call with zero grammar special cases!

### 3.2 Unify `block_stmt` and `expr_stmt`
- In `spec/grammar.md` §2.6, `if`, `match`, `block`, `unsafe`, and `scope` appear in both `block_stmt` (no `;` required) and `primary` (expression).
- Keep one rule: any expression whose syntactic form ends in `}` needs no trailing `;` in statement position (the same rule Rust uses). This removes the duplicated `block_stmt` list.

### 3.3 Separate generic arguments from call arguments (`[T]` vs `(T)`) *(Exploratory)*
- Overloading `(...)` for grouping, tuples, closures, function types, *and* generic arguments is the root cause of neutral `arg_term` parsing (disambiguation rules #4, #5, #6).
- Using `[T]` for generics (e.g., `Vec[i32]`, `map[K, V]`) would eliminate neutral `arg_term` completely, at the cost of a major syntax migration across all tests, `std/`, and `book/`. Recorded here for completeness; **not recommended** unless a major edition boundary is planned.

---

## 6. Estimated Complexity Reduction (Tiers 1 + 2)

| Metric | Current (`spec/grammar.md`) | After Tier 1 + Tier 2 |
|---|---|---|
| Reserved keywords | 39 | ~35 (`-switch`, `-default`, `-or` optional, `-sizeof`/`-alignof` in Tier 3) |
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
