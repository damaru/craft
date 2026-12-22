# Proposal: Developer Tooling Suite (`safec fmt`, `safec lsp`, `safec doc`)

Status: **Draft proposal** (not adopted).
Amends/relates: `spec/modules-and-tooling.md`, `docs/plans/syntax-lib-and-dyn-vm.md`, `compiler/src/driver/cmds.c`, `compiler/src/driver/cmd_api.c`, `spec/proposals/safec-api-cli.md`.
Motivation: A systems language needs first-party formatting, editor intelligence, and documentation generation to be productive at scale. SafeC already has `--json` diagnostics, `.sci` interfaces, and `safec api`; pairing them with the planned `libsafec_syntax` library unlocks `safec fmt`, `safec lsp`, and `safec doc` with one shared frontend.

---

## 1. Problem

Today developers working in SafeC have:
- `safec check --json` (machine-readable diagnostics),
- `safec api` (public API dump),
- `safec test` (test runner).

They lack:
1. **A canonical formatter (`safec fmt`)** — code style is enforced manually; diffs accumulate formatting noise.
2. **An IDE language server (`safec lsp`)** — no go-to-definition, hover types, signature help, live diagnostics, or rename refactoring in editors (VS Code, Neovim, Helix, Zed).
3. **A documentation generator (`safec doc`)** — stdlib and user packages have no automated HTML/Markdown API reference built from doc comments and `.sci` interfaces.

---

## 2. Shared Frontend Foundation (`libsafec_syntax`)

All three tools share `libsafec_syntax` (`docs/plans/syntax-lib-and-dyn-vm.md`) with one small extension:
- **Lossless trivia mode (`SC_SYNTAX_KEEP_TRIVIA`):** records leading/trailing comments (`//`, `/* ... */`, doc comments `///`) and blank-line counts attached to tokens/nodes so `safec fmt` and `safec doc` never lose comments or formatting intent.
- **Error-tolerant partial ASTs:** already supported by `parse_recover.c` (`NK_ERROR`), allowing `safec lsp` to provide completions and hover even while the user is mid-edit.

---

## 3. Tool Specifications

### 3.1 `safec fmt` — Canonical Code Formatter
- **CLI:**
  - `safec fmt [FILE|DIR...]` — formats in place (defaults to workspace/current directory).
  - `safec fmt --check` — exits `1` if any file differs (CI gate).
  - `safec fmt --stdin` — reads stdin, writes formatted source to stdout (editor format-on-save).
- **Guarantees:**
  - **Idempotent:** `fmt(fmt(src)) == fmt(src)`.
  - **Comment-preserving:** never drops or reorders comments (`SC_SYNTAX_KEEP_TRIVIA`).
  - **AST-preserving:** verifies formatted output re-parses to an equivalent AST before overwriting.
  - **Zero-config default style:** 4-space indentation, 100-char line width, trailing commas on multiline lists (matches `book/` and `compiler/std/`).

### 3.2 `safec lsp` — Language Server Protocol Daemon
- **Transport:** JSON-RPC 2.0 over `stdio` (`safec lsp`), compatible with Neovim, VS Code, Zed, Helix, Emacs.
- **Architecture:**
  - Maintains an in-memory `SrcMap` overlay for open dirty buffers, backed by on-disk `.sci` interfaces for unchanged dependencies (fast incremental re-check on edit!).
  - **Phase 1 capabilities:**
    - Live diagnostics (`textDocument/publishDiagnostics`) directly from `Diags` (including quick-fix suggestions already carried by `diag_note.c`!).
    - Go-to-definition (`textDocument/definition`) from resolved `HirDef` spans (including `std/` and `cinclude` headers).
    - Hover (`textDocument/hover`) showing resolved `Type`, `doc` comment, `requires`/`ensures` contracts, and layout (`sizeof`/`alignof`).
    - Document symbols (`textDocument/documentSymbol`) and workspace symbol search.
  - **Phase 2 capabilities:**
    - Autocomplete (`textDocument/completion`) for locals, fields, methods, enum variants, module exports, and `std/meta` intrinsics.
    - Find references (`textDocument/references`), rename (`textDocument/rename`), inlay hints (inferred local types, implicit borrows), and `textDocument/formatting` (delegating to `safec fmt`).

### 3.3 `safec doc` — Documentation Generator
- **Doc comment convention:** `///` (item doc comment) and `//!` (module-level doc comment), parsed as structured trivia in `libsafec_syntax`.
- **CLI:** `safec doc [--out DIR] [--format html|md] [--open] [PATH|WORKSPACE]`.
- **Output:**
  - Reads public items, signatures, `where` bounds, `requires`/`ensures`/`theorem` contracts, and `satisfy` relationships from `.sci` / `Sema` (reusing `cmd_api.c` data structures).
  - Emits static searchable HTML (or Markdown) with cross-linked types, requirement implementors, and runnable doc-test extraction (`safec test --doc`).

---

## 4. Staged Delivery

1. **Stage 1 (`SC_SYNTAX_KEEP_TRIVIA` + `safec fmt`):** Add trivia preservation to `libsafec_syntax` and ship `safec fmt` + `--check` CI gate over `compiler/std/` and `examples/`.
2. **Stage 2 (`safec doc`):** Add `///`/`//!` doc-comment attachment and generate HTML/Markdown docs for `compiler/std/`.
3. **Stage 3 (`safec lsp` Phase 1):** Ship `stdio` JSON-RPC server with live diagnostics, hover, go-to-definition, and document symbols.
4. **Stage 4 (`safec lsp` Phase 2):** Add completion, references, rename, inlay hints, and format-on-save integration.
