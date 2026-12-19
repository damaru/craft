# M6c1 c71 / ISS-591 — `src/lower/view.h` review

Scope: review `compiler/src/lower/view.h` against merged M3 (`sema/types.h`,
`sema/hir.h`, `sema/hir_core.h`) and M5 (`sir/sir.h`, `sir/tyview.h`) headers,
and audit `compiler/src/lower/*.c` / `*.h` for forbidden includes.

## Commands run

- `grep -RnE '#include "(sir/sir\.h|sema/hir\.h)"' compiler/src/lower --include='*.c' --include='*.h'`
- `grep -c 'static inline' compiler/src/lower/view.h` -> **243**
- `make -C compiler -j8` -> OK (nothing to rebuild; rc 0)
- `make -C compiler hdrcheck` -> OK (rc 0)

Counts: 61 `lower/*.c`, 29 `lower/*.h`.
- `.c` including `sir/sir.h`: **0** (PASS).
- `.c` including `sema/hir.h`: **13** (FAIL).
- `.h` including `sema/hir.h` other than `view.h`: **2** actual `#include`s (FAIL).
- `.h` including `sir/sir.h` other than `view.h`: **4** (allowed by plan D2 for
  prototypes only; noted below).

## Forbidden include audit

Rule: only `view.h` may include `sema/hir.h`; no `lower/*.c` may include
`sir/sir.h` or `sema/hir.h`. Plan D2 additionally permits other lower headers
to include `sir/sir.h` for prototypes only.

### `.c` files including `sema/hir.h` (13 violations)

- `compiler/src/lower/restrict.c:9`
- `compiler/src/lower/emit_cinclude.c:11`
- `compiler/src/lower/emit_unit.c:28`
- `compiler/src/lower/mono.c:7`
- `compiler/src/lower/emit_foreign.c:10`
- `compiler/src/lower/reqcall.c:13`
- `compiler/src/lower/mono_subst.c:8`
- `compiler/src/lower/emit_attrs.c:11`
- `compiler/src/lower/emit_call.c:11`
- `compiler/src/lower/emit_hdrs.c:9`
- `compiler/src/lower/names.c:12`
- `compiler/src/lower/emit_expr.c:18`
- `compiler/src/lower/emit_sir_stmt.c:18`

### `.h` files including `sema/hir.h` other than `view.h` (2 violations)

- `compiler/src/lower/cinc_headers.h:4` — only uses `Sema *`; include is unneeded.
- `compiler/src/lower/consts.h:11` — needs `HirDef`; should include `lower/view.h`.

`emit.h:6` only mentions `sema/hir.h` in a comment ("it never includes
sema/hir.h"); it is not an include.

### Headers including `sir/sir.h` other than `view.h` (4, allowed for prototypes)

- `compiler/src/lower/emit_int.h:34`
- `compiler/src/lower/names.h:11`
- `compiler/src/lower/lower.h:14`
- `compiler/src/lower/mono.h:12`

### Expected includes in `view.h`

- `compiler/src/lower/view.h:12` `#include "sema/hir.h"`
- `compiler/src/lower/view.h:16` `#include "sir/sir.h"`

## Accessor coverage / gaps

`view.h` provides 243 `static inline` accessors plus the out-of-line helpers
in `view.c`. Spot-checking against `sir.h`, `hir.h`, `hir_core.h` and
`types.h` found **no wrong or stale field mappings** in the accessors:
origin (5 fields), place/projection, operand/constant, rvalue, stmt, term
(goto/switch/call/trap), callee/call aliases, block data, body locals/return
ty/entry, unit items/hidden/name/test/imports/cincs/foreign all map to the
current fields (e.g. `Type.elem` for `TY_FN` result, `Type.kids[i]` for tuple
and fn params, `ConstTerm.val` for `CONST_VAL` lengths, `HirCore.u.view` /
`u.coerce` for `HK_VIEW` / `HK_COERCE`).

Concrete gaps where emitters still read fields with no `lv_*` accessor:

1. **`SirBody.globals` / `nglobals`** — no `lv_body_nglobals`, `lv_body_global`
   or `lv_global_*` accessors. Direct reads: `emit_sir_stmt.c:140-141,196-201`,
   `emit_place.c:48,271`, `emit_rv_slice.c:76`.
2. **`HirDef.ast`** — no `lv_def_ast`. Direct reads: `emit_call.c:66-67`
   (`NK_FN`, `NF_VARIADIC`), `emit_unit.c:78` (`d->ast->id`).
3. **`HirExpr.ast`** — no `lv_expr_ast`. Direct read: `emit_expr.c:978-979`.
4. **`HirExpr.tyarg`** — no `lv_expr_tyarg`. Direct read: `emit_expr.c:593`.
5. **`HirUnit.scope`** — no `lv_unit_scope`. Direct reads: `emit_foreign.c:124`,
   `emit_cinclude.c:85`.
6. **HIR aggregate/variant/const-type internals** — `consts.c` reads
   `def->as.agg.fields` (464-471), `def->as.en.variants` (518-553),
   `var->as.variant.{payload,has_disc,disc}` (530-590), and
   `def->as.cnst.ty` (685); `view.h` only exposes `lv_def_type` /
   `lv_def_init`. Either add `lv_def_*` accessors or route these through
   `TyHost`.
7. **Bypassed accessors (not gaps)** — emitters read `SirPlace.base/id/nproj`
   (`emit_sir_stmt.c:32,137,190`) and `SirStmt.kind` / `SirTerm.kind`
   (`emit_hdrs.c:211-235`) directly even though `lv_place_*` / `lv_stmt_kind` /
   `lv_term_kind` exist.

Note: `view.h` transitively includes `sema/hir.h` and `sir/sir.h`, so replacing
the violating `.c` includes with `lower/view.h` will compile; the direct field
reads above still bypass the adapter contract unless accessors are added.

## Recommendation

**Fix list — do not treat as PASS yet.**

1. Replace the 13 `.c` `#include "sema/hir.h"` lines with
   `#include "lower/view.h"` (or drop where another included header already
   provides types; `emit_cinclude.c` and `emit_foreign.c` already include
   `lower/view.h`).
2. Change `cinc_headers.h:4` to drop `sema/hir.h`; change `consts.h:11` to
   include `lower/view.h`.
3. Add accessors for the concrete gaps above (at minimum `lv_body_nglobals`,
   `lv_body_global`, `lv_def_ast`, `lv_expr_ast`, `lv_expr_tyarg`,
   `lv_unit_scope`) or replace direct reads in emitters with existing `lv_*`
   accessors and `TyHost`.
4. Re-run `make -C compiler -j8` and `hdrcheck`; re-run the include audit and
   expect only `view.h:12` and `view.h:16` (plus prototype-only `sir/sir.h`
   includes in lower headers if retained per D2).
