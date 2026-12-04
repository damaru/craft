# Proposal: Modules, Standard Library, and Tooling

Status: **Open (needs a decision)**
Affects: `spec/language.md` §1.4, §3.3, §6.6, §15.1, Annex B, Annex C.

## Problem

Five ecosystem/tooling areas are not yet specified:
1. **Module / package system:** `include("file.sc")` is currently the only mechanism; `use` is reserved with no meaning (§1.4); cyclic includes and namespaces are unspecified.
2. **Standard library (`libsafec`):** `Vec`, `Map`, `io`, `fs`, `net`, `json`, `test` are referenced in examples but have no formal API spec.
3. **Full formal grammar:** Annex C covers only `examples/cat.sc`.
4. **Diagnostics catalogue & `--json`:** exact error codes beyond `E001`–`E012` / `E500`–`E512` and the machine-readable JSON schema (§15.1) are **TBD**.
5. **Debugging / source maps:** generated C99 needs `#line` directives so `gdb`/`lldb` step through `.sc` source.

## Options

### A. Minimal file-based modules + `use` aliasing + `#line` C99 emission
- **Modules:** each `.sc` file is a module; `use mod = include("path/mod.sc");` binds its `pub` items under namespace `mod` (preventing name collisions and handling include-once deduplication automatically). Cyclic `include` of value/type definitions is a compile-time error.
- **Standard library:** specify a small core `libsafec` (`std/mem`, `std/vec`, `std/map`, `std/io`, `std/json`, `std/test`) in a new `spec/stdlib.md`.
- **Full grammar:** expand Annex C into a complete EBNF covering `pub`, methods, `fn @`, `enum`, `extern "C"`, `unsafe`, `law`/`requirement`/`satisfy`, and `Dyn`.
- **Diagnostics:** assign stable code ranges (`E0xx` borrow, `E1xx` syntax, `E2xx` names/modules, `E3xx` types/inference, `E4xx` unsafe/FFI, `E5xx` proofs/contracts) and define a flat `--json` schema (`{ code, severity, message, span, notes, fix }`).
- **Debugging:** emit C99 `#line N "file.sc"` directives by default (disabled with `--no-line-directives`).
- Pros: solves namespace collisions without inventing a heavy build system; `#line` gives instant `gdb`/`lldb` support for free.
- Cons: package management / dependency resolution remains external.

### B. Full Cargo-style package & build graph
- Pros: turnkey multi-package builds.
- Cons: contradicts SafeC's goal of a small, self-contained C99 compiler without a mandatory build system (`rules.md` §I.5).

## Recommendation

**Option A.** File-based `use` aliasing, `#line` emission, stable diagnostic ranges, and a dedicated `spec/stdlib.md` + full EBNF Annex C.