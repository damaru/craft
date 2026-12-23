# Craft vs Odin

Status: comparison draft, 2026-12-23.

Sources:
- Craft: `spec/language.md`, `spec/grammar.md`, `spec/rules.md`, `spec/memory.md`, `spec/generics.md`, `spec/concurrency.md`, `spec/modules-and-tooling.md`, and the compiler implementation in `compiler/`.
- Odin: public Odin language overview, package `core`/`vendor` documentation, and Odin's design notes as generally published. Odin is still evolving; check the current Odin documentation for version-specific details. Statements about Odin below describe its general design, not a pinned release.

This is a non-normative comparison. Where a topic is absent from a source, "absent" means absent from the material consulted, not necessarily impossible in the language.

---

## 1. Scope and goal

**Craft** is a systems language that compiles to portable C99 and treats safety, diagnostics, and the specification as primary design concerns. Its low-level model stays close to C — raw pointers, explicit allocation, C ABI, and `unsafe` — while ownership, borrowing, lifetimes, drops, and type checking are performed by the compiler. Above that core it adds structured concurrency, contracts, theorems, proofs/tests, generics with requirements, hygienic compile-time macros, and an optional dynamic subsystem.

**Odin** is a general-purpose systems programming language intended as a practical C replacement. It emphasizes performance, data-oriented programming, simple syntax, explicit allocator/context control, and direct compilation through LLVM. Odin provides modern batteries-included `core` and `vendor` collections, strong C ABI interop, compile-time conditionals, and parametric polymorphism, but does not center its design on a borrow checker or formal proof system.

**Overlap.** Both are statically typed, compiled, systems-oriented languages with no C preprocessor. Both support fixed-width integers, slices, structs, tagged unions or unions, explicit pointers, C interop, compile-time constants/conditionals, and deterministic cleanup idioms (`defer` in Odin; `defer` and scope drops in Craft). Both reject implicit narrowing conversions in their ordinary type rules.

**Main difference in direction.** Craft is closer to Rust in its static safety model plus a formal specification/proof layer, while Odin is closer to C/Zig in its allocator-and-context model with an emphasis on pragmatic control and data-oriented ergonomics.

---

## 2. At a glance

| Area | Craft | Odin |
|---|---|---|
| Primary goal | Safe systems language with formal spec, ownership, and verification | Pragmatic, high-performance C replacement |
| Compilation target | Portable C99, then the system C compiler | LLVM-based native code generation |
| Memory model | Affine ownership, `own(T)`, `ref`/`mut` borrows, lifetimes, borrow checker, deterministic drops; optional GC | Explicit allocators and implicit `context`; `new`/`make`/`free`; `defer`; no borrow checker |
| Default memory safety | Compile-time ownership and borrow checking; unchecked operations isolated in `unsafe` | Bounds checks and language safety checks where enabled; pointer/allocator correctness largely by discipline |
| Generics | `(T: type)`, lifetime/const params, `where` constraints, `requirement`/`satisfy`, dynamic dispatch | Parametric polymorphism with `$T` type parameters and specialization; no trait/interface system like Craft |
| Metaprogramming | Hygienic `quote`/`$splice` macros, `comptime fn`, `std/meta`, derives, token sequences | Compile-time constants/evaluation, `when`, attributes, parametric specialization; no comparable hygienic quote/splice macro system in the core language |
| Error handling | `Option`/`Result`, `?`, `or`, `or else`, `defer (e)`, `ErrFrom`/`TryFrom` | Multiple returns, `or_return`, `or_else`, `or_break`; no exceptions |
| Concurrency | Language-level structured `scope`, `start`/`spawn`, cancellation, `select`, `Cancelled`, `checkpoint` | Threads, mutexes, condition variables, channels via `core:thread`/`core:sync`; concurrency is library-level |
| C interop | `cinclude` translates C headers; C99 library table; `unsafe` boundary; `extern "C"` | `foreign` blocks, `foreign import`, direct C ABI calls, usually hand-written or vendor bindings |
| Tooling | `craft` driver with `fmt`, `lsp`, `doc`; conformance suite; proof/test gates | Single `odin` driver with `build`/`run`/`test`/`doc`; `core` and `vendor` packages |
| Formal verification | `requires`/`ensures`, `theorem`, `by proof`/`by test`/`by assume`, contracts, laws | Not a built-in part of the language/toolchain |
| Ecosystem | Young compiler and small curated standard library | Larger ecosystem, especially graphics, games, audio, and data-oriented libraries |

---

## 3. Memory and ownership

### Craft

Craft's defining feature is its ownership and borrow model. Values have explicit modes: owned values (`own(T)`), shared borrows (`ref(a, T)`), exclusive borrows (`mut(a, T)`), raw pointers (`ptr(T)`), and an optional GC mode (`gc(T)`). The borrow checker enforces aliasing and lifetime rules across function calls, branches, loops, closures, and async/structured-concurrency scopes.

Drops are deterministic and compile-time scheduled at scope exits and control-flow joins. `defer` is block-scoped, and error-exit `defer (e)` participates in cleanup paths. There are no hidden GC pauses in the core language; GC is opt-in via a selected binding.

### Odin

Odin's memory management is explicit and allocator-oriented. Operations such as `new`, `make`, dynamic arrays, maps, and strings take an allocator from the implicit `context`. Programs can define custom allocators, arenas, tracking allocators, and temporary storage; `defer` is the primary scoped-cleanup tool.

Odin does not have a borrow checker or lifetime parameters for ordinary references. Memory correctness relies on API contracts, allocator discipline, and the programmer's use of pointers, slices, and `defer`. This makes Odin flexible and low-ceremony for data-oriented code, but it does not statically prevent use-after-free, aliasing violations, or forgotten frees the way Craft's safe subset does.

### Practical consequence

- Craft code tends to make ownership and lifetime relationships visible in signatures and is checked mechanically.
- Odin code tends to make allocation strategy visible through `context` and allocator parameters, with fewer type-level restrictions on aliasing and lifetimes.

---

## 4. Generics and abstraction

Craft has one generic mechanism used across structs, enums, functions, methods, and requirements. Type parameters are written as ordinary parenthesized parameters such as `(T: type, a: lifetime, const N: usize)`. Requirements (`requirement`/`satisfy`) act as trait-like contracts with global coherence and orphan rules; `dyn_ref`/`dyn_mut`/`dyn_own` provide dynamic dispatch. Compiler-provided operator requirements (`Add`, `IndexRef`, `Iterator`, etc.) make overloaded syntax library-driven.

Odin uses parametric polymorphism: procedures and types can take compile-time type parameters (`$T`), and compile-time specialization generates concrete instances. Odin deliberately avoids a trait/interface hierarchy; generic behavior is expressed through explicit procedures, `using` composition, and dynamic dispatch via `any`/type switches or user-defined vtables where needed.

**Trade-off.** Craft has more machinery for abstract interfaces and constraints, with stronger checking of generic code. Odin is simpler and less ceremony-heavy, but generic constraints are expressed more through convention and interfaces are more ad hoc.

---

## 5. Metaprogramming

Craft has a hygienic syntax metaprogramming system:

- `macro` or `comptime fn` declarations,
- typed syntax parameters (`expr`, `token`, `ident`, `stmt`, `decl`, `type`),
- `quote { ... }` with `$splice`,
- token-sequence builders (`meta.Tokens`),
- compile-time reflection in `std/meta`,
- `when` for compile-time conditionals,
- `comptime fn` execution under the compiler's interpreter.

This supports generated functions/declarations, token transformations, variadic macros, reflection-driven derives, and compile-time assertions. Hygiene applies to names and safety contexts.

Odin's metaprogramming is primarily compile-time evaluation of constants and procedures, `when` conditional compilation, parametric specialization, attributes (`@(...)`), and built-in compile-time facilities such as loading files or querying caller location. It does not center on a hygienic token-tree macro and quote/splice system like Craft's; code generation is usually done through parametric abstractions, compile-time procedures/constants, or external generation.

**Trade-off.** Craft can express syntax-level macros and DSLs directly in the language with hygiene. Odin keeps metaprogramming smaller and more value-oriented, which is simpler to learn but less expressive for token-level code generation.

---

## 6. Error handling

Craft models recoverable errors with `Option(T)` and `Result(T, E)` (`T or E`). It provides `?` propagation, fallback expressions, `or else (e) { ... }`, error conversion via `ErrFrom`/`TryFrom`, and error-exit `defer (e)`. Runtime-check failures such as bounds and overflow policies are specified and produce diagnostics/traps rather than undefined behaviour in safe code.

Odin uses multiple returns and explicit error handling idioms: procedures commonly return `(value, ok)` or an error value, and `or_return`, `or_else`, `or_break`, and `or_continue` provide concise propagation/fallback. There are no exceptions.

**Trade-off.** Craft has a more uniform algebraic error type and structured cleanup on error paths. Odin's multiple-return style is flexible and avoids wrapper types for simple cases, but error conventions vary by API.

---

## 7. Concurrency

Craft makes structured concurrency a language feature: `scope` creates a lifetime-bounded region for `start`/`spawn` tasks, cancellation and deadlines propagate through scopes, `select` handles channels/cancellation, and `Cancelled` is a prelude type. The borrow checker ties task lifetimes and captured borrows to their scope.

Odin offers concurrency through `core:thread`, `core:sync`, channels, atomics, and related library facilities. Threads and synchronization are explicit library constructs; structured cancellation and scoped task lifetimes are not built into the language in the way Craft's `scope`/`start`/`spawn` are.

**Trade-off.** Craft makes safe scoped concurrency and cancellation the default model. Odin gives low-level control with fewer language-level constraints and a smaller concurrency surface.

---

## 8. C interop and FFI

Craft treats C interop as a first-class boundary:

- `cinclude(header)` parses/translates a C99 header into Craft foreign declarations;
- a built-in C99 library prototype table checks hand-written declarations;
- `cinclude` records the header in generated C output;
- `extern "C"`, `export "C"`, opaque foreign types, and ABI-compatible structs are supported;
- all raw pointer/foreign activity is constrained by `unsafe`.

Odin also has strong C interop through `foreign` blocks, `foreign import`, C ABI-compatible types, and direct linking. Bindings are commonly provided as `vendor` packages or hand-written declarations. Odin does not generally translate arbitrary C headers in the compiler the way Craft's `cinclude` does, though its C ABI support is direct and well suited to wrapping libraries.

**Trade-off.** Craft's `cinclude` reduces hand-written binding boilerplate and keeps C header compatibility checked, at the cost of a more complex FFI boundary. Odin's foreign declarations are simpler and let the programmer model C APIs directly.

---

## 9. Compilation and performance

Craft compiles to C99 and invokes the target C compiler. This gives:

- broad portability through existing C toolchains,
- easy integration into C build systems,
- inspectable generated C,
- dependence on C compiler optimization quality for final performance.

Odin compiles through LLVM directly. That generally gives Odin stronger optimization, native debug info, and a more direct path to LLVM features (SIMD, target-specific codegen, wasm/other LLVM backends). Odin also exposes data-oriented features and low-level controls that are well suited to performance-sensitive graphics/audio/game workloads.

**Trade-off.** Craft's C99 backend is simple and portable but inherits C compiler limits and ABI details. Odin's LLVM backend is more powerful for optimization and target control but adds LLVM toolchain weight and complexity.

---

## 10. Tooling and ecosystem

Craft's toolchain is a C11 compiler plus runtime/library. It has a conformance suite, formal proof/test checks, formatter/LSP/doc commands, and an emphasis on deterministic diagnostics and machine-readable output. Its standard library is compact and specified; ecosystem size is currently small.

Odin ships as a single compiler driver with `core` and `vendor` libraries, tests, docs, and a larger community ecosystem, especially around graphics, game development, audio, emulators, and data-oriented programming. Odin's tooling and third-party packages are generally more mature.

**Trade-off.** Craft favors a tightly specified, verification-oriented core with a small surface. Odin favors practical breadth and a curated set of real-world libraries.

---

## 11. When to choose which

Choose **Odin** when:

- the priority is graphics, games, audio, emulators, or data-oriented engine work;
- manual allocator/context control is preferred over a borrow checker;
- LLVM-native optimization and a mature vendor-library ecosystem matter;
- fast iteration and C-like flexibility are more important than static proof of memory safety.

Choose **Craft** when:

- static ownership/borrowing and lifetime checking are central to correctness;
- contracts, theorems, laws, and proof/test gates are part of the project;
- structured concurrency with cancellation and scoped tasks is required;
- compiling to portable C99 and integrating with C build systems is valuable;
- a normative specification and deterministic diagnostics matter.

---

## 12. Summary

Craft and Odin share the systems-language baseline: no preprocessor, fixed-width integers, slices/pointers, C interop, compile-time evaluation, and low-level control. They diverge on what they make the programmer prove:

- **Craft** asks the compiler to prove ownership, borrowing, lifetimes, and (optionally) contracts/proofs; it pays for that with more type-system machinery and a C99 lowering layer.
- **Odin** asks the programmer to manage allocators and lifetimes by discipline while the compiler focuses on specialization, performance, and practical ergonomics; it pays for that with less static memory-safety enforcement but a simpler, more flexible model and a larger ecosystem.
