# Craft candidate features

Status: reviewed 2026-12-23. Still-relevant uncovered candidates are **F7** (narrow: arbitrary range split borrows beyond library helpers), **H2**, **H5**, **H18**, **H20** (partial), and **H23** (graphics-only unless it becomes a core target).
The 30 candidates covered by the 2026-12-05 pass — F1–F6, F8–F9, G1–G8, G10–G11, H1, H4, H6–H9, H12–H14, H16, H19, H21 — are specified in `spec/*.md`.
Each candidate must be checked against the design rules in `spec/requirements.md` §0 before adoption.

## Remaining from Bend2 (bend2.md)

### F7. Split borrows of disjoint ranges
- Status: **open, narrow**. `slice.split_at_mut` and `chunks_mut` cover the standard library cases; the borrow checker already treats distinct constant indices as disjoint and uses the `Held` range-disjointness contract for views built in `unsafe`.
- General checked splitting for two exclusive borrows of arbitrary non-overlapping ranges (Bend's `Array.fork` idea) is still not implemented.
- Pro: lets safe code split a buffer by runtime ranges without an `unsafe` library helper.
- Con: the checker must reason about index ranges, which is hard in general; start with constant or provably disjoint ranges.

## Remaining from Marvin (marvin.md), H-series

- **H2. Unused-copy lint** — **open**. A copy of a field or element that is only assigned and never read could be a lint/error. Pro: catches lost writes. Con: needs a precise definition of "read" for aliasing and pointers. Not in `LINT_LIST` today.
- **H5. Runtime stack traces** — **open**. Traps report one source line (`file:line:col`); there is no shadow-stack/call-stack report. Pro: better diagnosis of run-time failures. Con: needs a debug-information scheme that fits C99 output (for example `__LINE__` and a shadow stack, which costs time). `craft --demangle` only maps mangled C names.
- **H18. Machine-readable capabilities** — **open**. A `capabilities` command could print keywords, types, limits and diagnostic codes as JSON for tools and agents. Pro: tools can discover the language surface mechanically. Con: must be kept in sync with the spec. Current coverage is partial: `craft --json` emits diagnostics and `craft api --json` emits public API signatures, but neither exposes the full keyword/type/limit/code catalog.
- **H20. Explicit unchecked memory builtins** — **partial**. `get_unchecked` / `get_unchecked_mut`, `std/mem` safe bulk operations, and prelude C99 `memcpy`/`memmove`/`memset` declarations exist, but there is no language-level `mkslice(ptr, len)` builtin or generic unchecked `memcopy`/`memfill` builtin. The standard library currently builds slices from raw pointers through libcraft's internal `sc_slice_from_raw_u8` helper.
- **H23. Built-in vector and matrix types** — **open but narrow**. Craft has SIMD `vec(T, N)` and `mask(N)`, not graphics-oriented `vec2`/`vec3`/`vec4`/`quat`/`mat4` types. Pro: C-compatible graphics convenience. Con: specialized; belongs in an external library unless graphics becomes a core target.

## Resolved or superseded since the 2026-12-05 pass

- **H3. Typed memory rule** — superseded by the current unsafe-boundary model in `spec/language.md` §14.2. Safe code cannot perform raw alias/type-punning; typed-memory aliasing is undefined only inside `unsafe`, as in C. There is no longer a separate Annex B item.
- **H15. Canonical formatter** — implemented as `craft fmt`.
- **H17. Language server and query commands** — implemented in part: `craft lsp` provides the language server, and `craft api` (including `--json`) inspects public signatures, types, functions, methods, requirements, and laws. There are no separate `query`/`sigs` command names.

## Superseded by other Craft designs (kept for reference)

- **G9:** replaced by `Result(T, E)` + `or`/`?` (`spec/errors.md`) instead of `(T, str)` error tuples.
- **G12:** replaced by explicit-capture closures `use [&x, ^y]` (`spec/language.md` §7.6).
- **H10:** replaced by definition-checked `where`-bounded generics (`spec/generics.md`), plus HM call-site monomorphisation for private `fn` (`spec/type-inference.md`).
- **H11:** no ad-hoc function overloading by parameter type.
- **H22:** closures eliminate the need for manual `ctx` arguments in `sort_by`.

## Not selected

- GPU dispatch (`f!(x)`): conflicts with C99 output.
