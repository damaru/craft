# Plan: Lazy Declaration-Granularity Analysis & Debug/Release Backend Split

Status: **Proposed** (long-term incremental compilation & fast dev-loop architecture).
Relates: `docs/plans/multi-backend-codegen.md`, `docs/plans/interface-cache-and-build-id.md`, `refs/zig/src/InternPool.zig`, `refs/zig/src/Compilation/Config.zig`.
Motivation: Craft currently checks, lowers, and compiles at **whole-unit granularity**, and spawns external `cc -c` + `ld` subprocesses on every build. Adopting Zig's lazy declaration-level analysis, fine-grained dependency graph, and Debug-vs-Release backend split enables sub-100ms edit-compile-run cycles on large projects.

---

## 1. Lazy, Demand-Driven Declaration Analysis

- Do **not** type-check, borrow-check, or lower unreferenced functions or types — even inside imported `std/` modules or the current file (except in `--check-all` / library export modes).
- Start from roots (`main`, `export` functions, `test` functions, `theorem` items) and pull in referenced declarations transitively on demand.
- **Immediate win**: importing `std/str.craft` (1,300 lines) or `std/regex.craft` (1,400 lines) only checks and lowers the ~5 functions actually called.

---

## 2. Fine-Grained Declaration Dependency Graph

Mirroring `refs/zig/src/InternPool.zig` (`src_hash_deps`, `nav_val_deps`, `nav_ty_deps`, `type_layout_deps`, `namespace_name_deps`):
- Track dependencies per **declaration** (`DeclId`), separated into:
  - `sig_hash(DeclId)`: parameter/return types, generics, `where` clauses, visibility.
  - `body_hash(DeclId)`: function body tokens.
  - `layout_hash(TypeId)`: struct/enum fields and `repr`/alignment pragmas.
- **Invalidation rules**:
  - Editing a function's *body* invalidates only that function (plus any `comptime`/`@inline`/`meta.item_of` callers that explicitly recorded a `body_hash` dependency).
  - Editing a function's *signature* invalidates direct callers.
  - Adding an unrelated function to a module invalidates nothing unless a caller depends on the module's full namespace.

---

## 3. Debug vs. Release Backend Split

Mirroring `refs/zig/src/Compilation/Config.zig` (`use_llvm` default policy):

| Build Mode | Default Backend | Linker | Goal |
|---|---|---|---|
| **Debug (default `craft build` / `craft test`)** | In-process native backend (`x86_64` / `aarch64` / `wasm32`) | In-process incremental linker (in-place function patching) | Millisecond edit-compile-run loop, zero `cc`/`ld` subprocess overhead |
| **Release (`--release`)** | C99 (`gcc`/`clang -O2/-O3`) or LLVM (`libLLVM`) | System `ld`/`lld` | Maximum runtime performance, auto-vectorization, LTO |

- Provide explicit overrides (`--backend=native|c|llvm`) so users can force the C99 or LLVM backend in debug mode or the native backend in release mode.

---

## 4. Phased Delivery

1. **Phase 1 — Demand-driven lowering**: Skip SIR/borrowck/lowering for unreachable private functions in `std/` units (while keeping full checking for user units under `craft check`).
2. **Phase 2 — Declaration-level dependency graph**: Track `(DeclId, sig_hash, body_hash)` in the persistent compiler daemon / watch mode (`craft watch` / `craft lsp`).
3. **Phase 3 — Debug native backend + incremental linking**: Integrate with `docs/plans/multi-backend-codegen.md` so debug builds bypass `cc`/`ld` and patch modified functions in place.
