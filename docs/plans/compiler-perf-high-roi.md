# Plan: High-ROI Compiler Speed & Memory Optimizations

Status: **Proposed** (targets the current C11 compiler without an IR rewrite).
Relates: `docs/plans/interface-cache-and-build-id.md`, `compiler/src/sema/`, `compiler/src/driver/`, `compiler/src/check/`, `compiler/src/lower/`.
Motivation: Massif profiling of `craft build ok_std_regex.craft` (after fixing `sattab.c` O(1) lookups and early `Sema` release) shows peak useful heap at **79.6 MB** (release RSS **116 MB**, debug+ASan RSS **256 MB**). The top remaining allocators are `ast_alloc` (**11.3 MB**), `sexp.c` interface parsing (**9.8 MB**), and retained per-function SIR/lowering state. Inspired by `refs/zig`, three targeted changes can cut both memory and compile time by another **2–3×** incrementally.

---

## 1. Scratch-Arena Staleness & Binary `.crafti` + Precompiled Prelude

### Problem
- `stale.c` (`includes_stale` → `iface_load` → `sci_read` → `sexp_read`) parses entire `.crafti` S-expression files into `sema->arena` just to read header hashes, leaking **9.8 MB** of dead `SexpNode` trees until `sema_free`.
- Every `craft` invocation and every per-unit `unit_compile_rel` re-reads and re-parses all **3,149 lines** of `compiler/prelude/*.craft` (`ints.craft`, `laws.craft`, `core.craft`, etc.) from scratch.

### Design
1. **Phase 1a — Scratch Arena for Staleness Checks (Immediate, ~20 lines)**:
   - Give `sci_read_header_only` / `iface_load_for_stale` a local `Arena *tmp = arena_new();` freed immediately after `sci_stale` finishes.
   - Add a fast header-only reader for `.crafti` (reading only `(sci N)`, `(build ...)`, `(unit ...)`, `(imports ...)`, `(cincludes ...)`, `(embeds ...)`) that stops before the large `(exports ...)` / `(sats ...)` / `(inline ...)` sections.
2. **Phase 1b — Precompiled Binary Prelude Blob**:
   - Build a single binary prelude image (`build/prelude.craftb`) at compiler build time (keyed by `sc_compiler_build_id`).
   - Load prelude declarations directly into `Sema` without lexing or parsing 3,149 lines of `.craft` source.
3. **Phase 1c — Binary `.crafti` v4 Format**:
   - Replace text S-expressions in the content-addressed cache (`~/.cache/craft/interfaces/`) with a compact binary section table (`magic`, `version`, `build_id`, section offsets, flat string table, flat records) — mirroring Zig's `Zir.Header`.
   - Keep text `.crafti` dumping available via `craft inspect-iface` for debugging and golden tests.

### Expected Impact
- Eliminates **~10 MB** of `SexpNode` heap immediately (Phase 1a) and cuts startup cost of every `craft check` / `craft build` unit by **~50%** (Phases 1b–1c).

---

## 2. Lazy AST Parsing for Imported Modules

### Problem
- `modules_load` (`compiler/src/sema/modules.c:268`) unconditionally calls `fs_read_all` + `parse_file` on every imported `.craft` file, allocating **~11 MB** of AST nodes and tokens into `sema->arena` even when the module's `.crafti` is already cached and current and its AST is never needed.

### Design
1. Split `modules_load` from AST parsing:
   - `modules_load` creates the `Module` and `HirUnit` shell (`path`, `real`, `rel`, `provided`, `in_std`) without reading or parsing source.
   - Add `module_ensure_ast(Sema *s, Module *m, Pos at)` that lazily reads and parses `m->real` into `m->unit->ast` on demand.
2. Call `module_ensure_ast` only when genuinely needed:
   - Inside `ensure_current` (`build_order.c`) when `.crafti` is missing or stale and `m` must be rebuilt from source.
   - Inside `meta.item_of` (`ct/meta_tok.c`) when compile-time reflection inspects an imported item's AST.
3. Lightweight import scanner for `iface_cache_key` (`sema/cache.c`):
   - Instead of requiring a full parsed `NK_FILE` AST to find `include(...)` paths, scan only top-level `include(...)` directives directly from the source buffer (or read the cached `.crafti` header's import list).

### Expected Impact
- Cuts `ast_alloc` memory by **60–80%** on multi-unit and `std`-heavy builds (such as `examples/httpd`, `examples/llm`, and `compiler/tests/stdlib/`).

---

## 3. Per-Function SIR & Lowering Disposal

### Problem
- Currently `check_unit` builds and keeps every function's `SirBody` in `sema->arena`, and `lower_unit` emits all functions while keeping all `SirBody`s, `SirBoundsPlan`s, and `emit_c.c` temporary strings (`em_fmt`) alive in `s->arena` until the entire unit finishes.
- In `refs/zig`, `Air` is strictly **per-function**: each function is lowered to output code and its `Air` is freed immediately before moving to the next function.

### Design
1. **Per-function `emit_c` scratch arena**:
   - Add `Arena *fn_scratch` on `Emit` (reset/freed in `emit_fn_end`), and route temporary `em_fmt`, `emitx_operand`, `emit_match`, `emit_index_expr`, and `sir_bounds_analyze` allocations into `fn_scratch` instead of `e->a` (`s->arena`).
   - Only persistent C declarations/keys (`cw_once` keys, `Cw` chunks, `LayoutChk`, `CExport`) allocate in `e->a`.
2. **Streamed per-function SIR build → check → lower → free** (for non-proof units):
   - When a unit has no whole-unit proof obligations requiring cross-function `SirBody` inspection, build each function's `SirBody` in a per-function `Arena`, run `check_fn` + `emit_fn`, and `arena_free` the `SirBody` arena immediately.

### Expected Impact
- Bounds peak lowering memory to **O(largest function)** instead of **O(entire unit + all monomorphisations)**, eliminating memory spikes on large units like `std/regex.craft`, `std/json.craft`, and `examples/llm/llm.craft`.

---

## 4. Phased Delivery & Verification

1. **Step 1**: `stale.c` scratch arena + header-only `.crafti` read (`make -C compiler test-unit test-conf`, measure massif).
2. **Step 2**: `Emit.fn_scratch` per-function scratch arena for `em_fmt` + `sir_bounds_analyze` (`emit` + `stdlib` + ASan/LSan).
3. **Step 3**: Lazy `module_ensure_ast` + lightweight `include(...)` scanner for `cache.c`.
4. **Step 4**: Precompiled binary prelude + binary `.crafti` v4.
