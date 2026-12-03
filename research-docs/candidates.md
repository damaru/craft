# SafeC candidate features

Status: candidates only. Not yet in `requirements.md`, `spec/language.md`, or `plan.md`.
Source: the Bend2 note (https://bend2.dev/notes/what-is-bend2/), read 2026-11-29.
Each candidate must be checked against the design rules in `requirements.md` §0 before adoption.

## F1. Exhaustive `match` on tagged data
- Rule: a `match` over an enum or tagged union must handle every case, or it is an error.
- Lowering: C99 `switch` or `if` chain.
- Pro: removes a common C bug class; fits rule 1 (correctness first).
- Con: a new construct; needs a diagnostic that lists the missing cases.

## F2. Termination or fuel for compile-time code
- Needed for compiler-context code (REQ-1, Q3): compile-time loops and recursion must terminate, or the compiler can hang.
- Options: structural termination check (as in Bend), or a fuel limit that fails with a diagnostic.
- Pro: a safe compile-time interpreter.
- Con: a structural check restricts what compile-time code can express; fuel is simpler but less precise.

## F3. `@unsafe` marker on definitions that escape checks
- Bend uses it to disable the termination check and to mark dependent definitions.
- SafeC already has the `unsafe` declaration form (FR-9.4). This candidate would extend it to termination and contract checks (F2, F4).
- Pro: consistent with existing rules.

## F4. Laws as checked contracts
- A `law` states a property; a same-named definition supplies its proof (Bend).
- Start with checked contracts (tested at compile time where possible, otherwise at run time). Real proofs later.
- Pro: states invariants explicitly (rule 2).
- Con: a full proof system is a large project; contracts without proofs are only tests.

## F5. `rc T *` reference-counted mechanism
- A fourth allocation mechanism (REQ-12): shared ownership with a count, freed when the count reaches zero.
- Bend uses counted sharing for reusable data.
- Pro: deterministic reclamation for shared data, with no collector.
- Con: reference cycles leak; counting has a runtime cost; the checker must model shared ownership.

## F6. Explicit parallel calls
- Bend: `a b = f(x) g(y)` evaluates both calls in parallel; disjoint ownership prevents races.
- Conflict: C99 has no threads. This needs a threads library, which conflicts with rule 5 unless it is an explicit libsafec opt-in.
- Status: deferred, listed for completeness. The user selected it, so the conflict with rule 5 must be resolved before adoption.

## F7. Split borrows of disjoint ranges
- Two exclusive borrows of non-overlapping slices of one buffer (Bend's `Array.fork` idea, checked).
- Fits the borrow checker as a later stage (Stage 3 or 4).
- Con: the checker must reason about index ranges, which is hard in general; start with constant or provably disjoint ranges.

## F8. Pure versus `IO` effect separation
- Functions are either pure or effectful. Pure functions can be checked by laws (F4).
- Pro: makes pure code verifiable; fits rule 2.
- Con: a second function colour; C code does not separate effects, so C interop needs wrappers.

## F9. Value-indexed dependent types
- Example: `Vec(A, n)`, so `first` cannot be called on an empty vector.
- Pro: removes runtime failure paths.
- Con: a large type-system addition; hard to combine with C-style declarations.

## Candidates from Marvin (marvin.md)
Source: https://github.com/Jamination/Marvin/blob/master/docs/LANGUAGE.md, read 2026-11-29. Status: candidates only; not selected by the user yet.

G1. `defer` blocks: run when the enclosing scope is left, in reverse order, also on break, continue and return. Pro: deterministic cleanup that fits REQ-8 drop rules and explicit `free`. Con: interaction with move semantics must be specified (a deferred free of a moved value is an error).
G2. Runtime bounds and division checks, with `--unchecked` to remove them. Pro: C's out-of-bounds and division-by-zero undefined behaviour becomes a defined panic. Con: runtime cost; conflicts with REQ-2's "no runtime cost" only for borrow checks, not for bounds checks. Needs a rule for which checks stay in unchecked builds.
G3. Defined integer wrap-around (no undefined signed overflow). Pro: removes a C undefined-behaviour source (rule 1). Con: differs from C; rule 4 requires that C operations remain expressible, so the wrapping form must still be a legal C-like operator.
G4. Exhaustive `match` with diagnostics that list the missing cases (for example `missing: Some(Rect(_, _))`), plus an error for unreachable arms that names the covering arm. Corroborates F1.
G5. Compile-time `when` branches and `-D NAME=VALUE` defines, with branches parsed but not type-checked when not taken. Corroborates Q5 and REQ-1 (@if). Con: must define what an unchecked branch still needs to lex.
G6. `embed("file")`: a file read at compile time as a constant. Pro: useful for data tables; fits compile-time evaluation (REQ-1). Con: needs path and reproducibility rules.
G7. `priv` file-private declarations (a naming rule, explicitly not protection). Pro: simple file scoping without header hiding. Con: must not be confused with `unsafe` or access control.
G8. Labelled `break` and `continue`, the label on the same line. Pro: removes goto-style code for nested loops (rule 2 explicit flow). Con: small new syntax.
G9. Errors as return tuples `(T, bool)` or `(T, str)`, with no exceptions. Pro: explicit error paths (rule 2). Con: callers can ignore a result unless the checker requires the result to be used (`must_use`).
G10. Regions: `enter`/`leave` dynamic scope with `reset`, plus `clone` to copy results out. Direct comparison for the Stage 3 arena design (REQ-12). Marvin does not check use after `release`; SafeC's arena rules (E011) would check it, which is the difference to record.
G11. Diagnostics with stable codes (E0301 style), a `fix` suggestion, and `--json` output; `marvin explain CODE`. Corroborates the Stage 5 diagnostics requirement.
G12. Nested functions do not capture enclosing locals; state is passed as parameters. Pro: no closure environments, simpler lowering to C99.

Rejected by SafeC rules (noted, not candidates): data races as undefined behaviour (conflicts with correctness); no implicit conversions is a question for rule 4, to decide with the C conversion rules; slices sharing storage on copy is already the borrow model's concern.

## Further candidates from Marvin (marvin.md), H1 onwards
Source: marvin.md, read 2026-11-29. Status: candidates only; not yet evaluated.

H1. Zero-initialized declarations: every type has a zero value; `x: T` declares a zeroed variable. Pro: removes reads of uninitialized variables, which C leaves undefined (rule 1). Con: zeroing costs time; pointers become `nil`, which must be checked.
H2. Unused-copy lint: a copy of a field or element that is only assigned and never read is a compile error. Pro: catches lost writes. Con: needs a precise definition of "read" for aliasing and pointers.
H3. Typed memory rule: a location written as one scalar type must not be read as another, except through `u8`. Pro: defines a C undefined-behaviour case. Con: blocks some C type punning; needs an explicit `cast` escape under `unsafe`.
H4. Warnings with `--deny-warnings`: warnings can be made to fail the build. Pro: a clean-build policy without changing the language. Con: a tooling feature, not a language rule.
H5. Runtime stack traces: panics print the call stack with file and line. Pro: diagnosis of run-time failures. Con: needs a debug-information scheme that fits C99 output (for example `__LINE__` and a shadow stack, which costs time).
H6. Threads with join and region ownership: `thread_spawn`, `thread_join`, `Mutex`, `Cond`; each thread has its own arena. Pro: a concrete concurrency model. Con: C99 has no threads, so this needs a libsafec opt-in (rule 5); data races must be checked, not left undefined.
H7. Sequentially consistent atomic builtins: `atomic_load`, `atomic_store`, `atomic_cas`, `atomic_add`, `atomic_fence`, in one total order. Pro: a practical concurrency primitive, and a concrete form for F6. Con: depends on H6 and on a memory model that C99 does not provide; needs libsafec or C11 atomics.
H8. Expected-type inference of enum variants: `None` or `Red` resolves from the expected type; `x := None` is an error. Pro: less qualification without ambiguity. Con: inference rules must be written precisely (rule 2 prefers explicit).
H9. Literal typing from context: untyped integer literals take the type the context asks for. Pro: no surprising widening. Con: must decide the default for float literals (Marvin uses `f32`, which is a trap for C programmers used to `double`).
H10. Per-instantiation generics: generic code is type-checked for each combination of type arguments; unused generics are only parsed. Pro: simple implementation, full use of operations valid for each type. Con: errors appear only when instantiated; compile time grows with instantiations.
H11. Overloading by parameter type: functions may share a name when parameter types differ; user definitions win over library ones. Pro: readable APIs. Con: overload resolution rules need to be explicit (rule 2) and interact with C linkage names.
H12. Method-call syntax: `x.f(a)` means `f(x, a)` for any function, with automatic address-of or dereference on the receiver. Pro: readable chaining. Con: hides which function is called; the receiver adjustment interacts with the borrow checker and must be explicit about `&`.
H13. Pattern bindings: `name` binds a copy, `&name` binds a pointer into the matched value. Pro: explicit about copy versus aliasing (rule 2). Con: adds a syntax that interacts with borrows (a `&name` binding is a borrow).
H14. Iteration forms: `for x in items`, `for i, x in items`, `for i in lo..hi by step`. Pro: concise, safe loops with bounds evaluated once. Con: more syntax than C `for`; the copy in `for x in` needs the copy rule stated.
H15. Canonical formatter: `marvin fmt` enforces one layout; markers turn it off. Pro: removes style debate, helps tooling. Con: a tooling decision, not a language rule.
H16. Built-in tests: `test "name" { ... }` blocks in source, run by the tool in separate processes. Pro: tests live next to code. Con: test code must be excluded from production builds, which needs a rule.
H17. Language server and query commands: `lsp`, `query`, `sigs` subcommands. Pro: tooling for editors and agents. Con: tooling scope; not needed for the language core.
H18. Machine-readable capabilities: `capabilities` prints keywords, types, limits and codes as JSON. Pro: tools and agents can read the language surface. Con: must be kept in sync with the spec.
H19. Variadic C functions and C globals in `extern`: calls with more arguments, and C variables. Pro: needed for real C interop (for example `printf`). Con: variadic calls are not type-checked; mark them `unsafe` (rule 9).
H20. Explicit memory and cast builtins: `cast`, `ptr`, `mkslice`, `memcopy`, `memfill`, all listed as unchecked. Pro: low-level access with a visible marker. Con: must sit under `unsafe` (FR-9.2).
H21. Strings and collections as library types: `str` is `[]u8`; `Vec` and `Map` are library types; `Map` keeps insertion order. Pro: no hidden allocation in the core. Con: a standard library must be specified (§13).
H22. Stable sort with a context argument: `sort_by(a, ctx, less)` passes state to the comparison instead of closures. Pro: no closure environments (matches G12). Con: a library API decision.
H23. Built-in vector and matrix types: `vec2`, `vec3`, `vec4`, `quat`, `mat4` as `f32` values. Pro: graphics support, C-compatible layout. Con: specialized; belongs in a library unless graphics is a target.

## Not selected
- GPU dispatch (`f!(x)`): not in the user's selection; conflicts with C99 output.
