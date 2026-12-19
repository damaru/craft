# M7 Proofs & Contracts — Issues Log

Branch: `m7-proofs` (worktree `/home/damaru/Projects/safec-stdlib-2`)

Tracks compiler bugs, header/API mismatches, or spec ambiguities discovered while implementing M7a–M7d.

---

### M7-001: `Options` in `src/driver/options.h` is an anonymous typedef struct
- **Location:** `compiler/src/driver/options.h:7`
- **Symptom:** Forward-declaring `struct Options;` in `src/proof/pcx.h` fails to match `typedef struct { ... } Options;`.
- **Resolution:** `proof_opts_from` in `pcx.h` takes `const void *driver_opts` and casts to `const Options *` inside `pcx.c`, keeping `pcx.h` decoupled from `driver/options.h`.

### M7-002: `HirDef.as.law.prop` stores raw AST (`const Node *`) rather than typed `HirExpr *`
- **Location:** `compiler/src/sema/hir.h:84`
- **Symptom:** M2 preserves `DK_LAW` propositions as raw AST (`const Node *prop`) without type-checking parameters or expressions inside the proposition.
- **Resolution:** Implemented both `tr_prop` (typed `HirExpr *`) and `tr_prop_node` (raw AST `const Node *`) in `src/proof/from_hir_prop.c`; full type-checking of law parameter types and proposition expressions will be tightened in M7e when integrating with `sema/tc.h`.

### M7-003: `HS_WHILE` in `HirStmt` does not yet carry a dedicated `decreases` HIR field
- **Location:** `compiler/src/sema/hir.h:137`
- **Symptom:** `HirStmt` has `e` (condition), `init`, `step`, `then`, `els`, but no dedicated `decreases` `HirExpr *` slot for `while c decreases(e) { ... }`.
- **Resolution:** `from_hir_stmt.c` currently sets `CK_WHILE` decreases child to `0` (`none`); M7e will extract `decreases` from `s->ast` (or add a slot to `HirStmt`) once M1/M2 loop-decreases HIR lowering is wired.
