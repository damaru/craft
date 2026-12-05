# SafeC candidate features

Status: remaining uncovered candidates (pruned on 2026-12-05; the 30 covered candidates — F1–F6, F8–F9, G1–G8, G10–G11, H1, H4, H6–H9, H12–H14, H16, H19, H21 — are now specified in `spec/*.md`).
Each candidate must be checked against the design rules in `spec/requirements.md` §0 before adoption.

## Remaining from Bend2 (bend2.md)

### F7. Split borrows of disjoint ranges
- Two exclusive borrows of non-overlapping slices of one buffer (Bend's `Array.fork` idea, checked).
- Currently arrays/slices collapse to `[*]` in `spec/borrow-checker.md` §10.1; a `split_at_mut` library helper is the practical alternative.
- Con: the checker must reason about index ranges, which is hard in general; start with constant or provably disjoint ranges.

## Remaining from Marvin (marvin.md), H-series

- **H2.** Unused-copy lint: a copy of a field or element that is only assigned and never read is a compile error. Pro: catches lost writes. Con: needs a precise definition of "read" for aliasing and pointers.
- **H3.** Typed memory rule: a location written as one scalar type must not be read as another, except through `u8`. Pro: defines a C undefined-behaviour case. Con: blocks some C type punning; needs an explicit `cast` escape under `unsafe`. (Still tracked in `spec/language.md` Annex B.)
- **H5.** Runtime stack traces: traps print the call stack with file and line. Pro: diagnosis of run-time failures. Con: needs a debug-information scheme that fits C99 output (for example `__LINE__` and a shadow stack, which costs time).
- **H15.** Canonical formatter: `safec fmt` enforces one layout; markers turn it off. Pro: removes style debate, helps tooling. Con: a tooling decision, not a language rule.
- **H17.** Language server and query commands: `lsp`, `query`, `sigs` subcommands. Pro: tooling for editors and agents. Con: tooling scope; not needed for the language core.
- **H18.** Machine-readable capabilities: `capabilities` prints keywords, types, limits and codes as JSON. Pro: tools and agents can read the language surface. Con: must be kept in sync with the spec.
- **H20.** Explicit unchecked memory builtins: `mkslice(ptr, len)` (slice from raw pointer + length) and unchecked `memcopy`/`memfill` under `unsafe` (FR-9.2).
- **H23.** Built-in vector and matrix types: `vec2`, `vec3`, `vec4`, `quat`, `mat4` as `f32` values. Pro: graphics support, C-compatible layout. Con: specialized; belongs in an external library unless graphics is a target.

## Superseded by other SafeC designs (kept for reference)

- **G9:** replaced by `Result(T, E)` + `or`/`?` (`spec/errors.md`) instead of `(T, str)` error tuples.
- **G12:** replaced by explicit-capture closures `use [&x, ^y]` (`spec/language.md` §7.6).
- **H10:** replaced by definition-checked `where`-bounded generics (`spec/generics.md`), plus HM call-site monomorphisation for private `fn` (`spec/type-inference.md`).
- **H11:** no ad-hoc function overloading by parameter type.
- **H22:** closures eliminate the need for manual `ctx` arguments in `sort_by`.

## Not selected

- GPU dispatch (`f!(x)`): conflicts with C99 output.