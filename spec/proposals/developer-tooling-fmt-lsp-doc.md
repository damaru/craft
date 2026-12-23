# Proposal: Developer Tooling Suite (`craft fmt`, `craft lsp`, `craft doc`)

Status: **Adopted and implemented in the driver tooling**: `craft fmt`, `craft doc`, and `craft lsp` ship in `compiler/src/driver/cmd_fmt.c`, `cmd_doc.c`, `cmd_lsp.c`, with shared source/token helpers in `compiler/src/tools/`. The staged `libcraft_syntax` public C library in `docs/plans/syntax-lib-and-dyn-vm.md` is still a separate plan; the driver tools use the existing lexer plus a lossless gap-comment scanner (`tools/fmt.c`) so comments and blank lines are retained.
Amends/relates: `spec/modules-and-tooling.md`, `docs/plans/syntax-lib-and-dyn-vm.md`, `compiler/src/driver/cmds.c`, `compiler/src/driver/cmd_api.c`, `spec/proposals/craft-api-cli.md`.
Motivation: A systems language needs first-party formatting, editor intelligence, and documentation generation to be productive at scale. Craft already has `--json` diagnostics, `.crafti` interfaces, and `craft api`.

---

## 1. Problem

Today developers working in Craft have:
- `craft check --json` (machine-readable diagnostics),
- `craft api` (public API dump),
- `craft test` (test runner).

They lack:
1. **A canonical formatter (`craft fmt`)** — code style is enforced manually; diffs accumulate formatting noise.
2. **An IDE language server (`craft lsp`)** — no go-to-definition, hover types, signature help, live diagnostics, or rename refactoring in editors (VS Code, Neovim, Helix, Zed).
3. **A documentation generator (`craft doc`)** — stdlib and user packages have no automated HTML/Markdown API reference built from doc comments and `.crafti` interfaces.

---

## 2. Shared Frontend Foundation (`libcraft_syntax`)

All three tools share `libcraft_syntax` (`docs/plans/syntax-lib-and-dyn-vm.md`) with one small extension:
- **Lossless trivia mode (`SC_SYNTAX_KEEP_TRIVIA`):** records leading/trailing comments (`//`, `/* ... */`, doc comments `///`) and blank-line counts attached to tokens/nodes so `craft fmt` and `craft doc` never lose comments or formatting intent.
- **Error-tolerant partial ASTs:** already supported by `parse_recover.c` (`NK_ERROR`), allowing `craft lsp` to provide completions and hover even while the user is mid-edit.

---

## 3. Tool Specifications

### 3.1 `craft fmt` — Canonical Code Formatter
- **CLI:**
  - `craft fmt [FILE|DIR...]` — formats in place (defaults to workspace/current directory).
  - `craft fmt --check` — exits `1` if any file differs (CI gate).
  - `craft fmt --stdin` — reads stdin, writes formatted source to stdout (editor format-on-save).
- **Guarantees:**
  - **Idempotent:** `fmt(fmt(src)) == fmt(src)`.
  - **Comment-preserving:** never drops or reorders comments (`SC_SYNTAX_KEEP_TRIVIA`).
  - **AST-preserving:** verifies formatted output re-parses to an equivalent AST before overwriting.
  - **Zero-config default style:** 4-space indentation, 100-char line width, trailing commas on multiline lists (matches `book/` and `compiler/std/`).

### 3.2 `craft lsp` — Language Server Protocol Daemon
- **Transport:** JSON-RPC 2.0 over `stdio` (`craft lsp`), compatible with Neovim, VS Code, Zed, Helix, Emacs.
- **Architecture:**
  - Maintains an in-memory `SrcMap` overlay for open dirty buffers, backed by on-disk `.crafti` interfaces for unchanged dependencies (fast incremental re-check on edit!).
  - **Phase 1 capabilities:**
    - Live diagnostics (`textDocument/publishDiagnostics`) directly from `Diags` (including quick-fix suggestions already carried by `diag_note.c`!).
    - Go-to-definition (`textDocument/definition`) from resolved `HirDef` spans (including `std/` and `cinclude` headers).
    - Hover (`textDocument/hover`) showing resolved `Type`, `doc` comment, `requires`/`ensures` contracts, and layout (`sizeof`/`alignof`).
    - Document symbols (`textDocument/documentSymbol`) and workspace symbol search.
  - **Phase 2 capabilities:**
    - Autocomplete (`textDocument/completion`) for locals, fields, methods, enum variants, module exports, and `std/meta` intrinsics.
    - Find references (`textDocument/references`), rename (`textDocument/rename`), inlay hints (inferred local types, implicit borrows), and `textDocument/formatting` (delegating to `craft fmt`).

### 3.3 `craft doc` — Documentation Generator
- **Doc comment convention:** `///` (item doc comment) and `//!` (module-level doc comment), parsed as structured trivia in `libcraft_syntax`.
- **CLI:** `craft doc [--out DIR] [--format html|md] [--open] [PATH|WORKSPACE]`.
- **Output:**
  - Reads public items, signatures, `where` bounds, `requires`/`ensures`/`theorem` contracts, and `satisfy` relationships from `.crafti` / `Sema` (reusing `cmd_api.c` data structures).
  - Emits static searchable HTML (or Markdown) with cross-linked types, requirement implementors, and runnable doc-test extraction (`craft test --doc`).

---

## 4. Staged Delivery

1. **Stage 1 (`SC_SYNTAX_KEEP_TRIVIA` + `craft fmt`):** Add trivia preservation to `libcraft_syntax` and ship `craft fmt` + `--check` CI gate over `compiler/std/` and `examples/`.
2. **Stage 2 (`craft doc`):** Add `///`/`//!` doc-comment attachment and generate HTML/Markdown docs for `compiler/std/`.
3. **Stage 3 (`craft lsp` Phase 1):** Ship `stdio` JSON-RPC server with live diagnostics, hover, go-to-definition, and document symbols.
4. **Stage 4 (`craft lsp` Phase 2):** Add completion, references, rename, inlay hints, and format-on-save integration.
