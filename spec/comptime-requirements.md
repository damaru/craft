# Compile-Time Requirements for Shader and Kernel Tooling

Date: 2026-12-05. Status: **Decided 2026-12-05** (Q168).
Related: `language.md` §0.3, §3.1–3.5, §9.8, §13.3, Annex A Q168; `spec/lib/meta.md`; `spec/lib/target.md`;
`spec/modules-and-tooling.md` §5; `spec/lib/DECISIONS-A.md` A10 (embed), A11 (`sizeof`/`alignof`), A18 (`text_of`);
`research-docs/metaprogramming-survey.md`; `research-docs/candidates.md`.

This note records the requirements analysis and the decisions taken on it. The normative text is
in `language.md` (§3.2, §3.5, §15.2, Annex A Q168 and Annex B), `spec/lib/meta.md` and
`spec/modules-and-tooling.md` §5; where this note and those differ, they win.

## Decisions

1. **Architecture A1/B1 adopted.** Shaders and kernels are built by external toolchains, brought
   in with `meta.embed`/`meta.embed_str`, run through an FFI wrapper, with a SafeC `comptime fn` module
   for host glue. The language gains no GPU backend, address spaces or shader dialect (the
   address-space argument is only reserved, Q204; CPU SIMD `vec(T, N)` is Q202). A2
   (in-language `glsl({...})`) and B2 (kernels in SafeC) are not pursued.
2. **CR-1 adopted, in `std/meta`.** A small compile-time string facility, usable only in
   compile-time code (`comptime fn` bodies, `eval`, `when` conditions, and initialisers of top-level
   `const`s evaluated at compile time): `meta.concat(parts: ...expr) -> str(static)` (one variadic
   form, Q167; there is no separate binary form), `meta.to_text(v)` and `meta.to_hex(v)`
   (integer, `bool`, `char` to text), `meta.bytes(s)` and `meta.from_bytes(b)` (`str` and bytes),
   and `meta.ident(s: str) -> ident`. `meta.ident` is an error (E607) if `s` is not a valid
   identifier or is a reserved word. **Hygiene:** an identifier produced by `meta.ident` and
   spliced counts as a spliced name under Q152, so a generated item named with it binds in the
   calling unit. A `comptime fn` may return a computed `str`, materialised as a static byte array of type
   `str(static)` with no implicit NUL (`cstr`, Q161, makes a C string); a computed `[N]u8`
   likewise becomes a static array. All of it is deterministic and counted against the fuel
   budget; strings have no length limit beyond fuel. This also resolves the Q152 gap: a macro
   builds a public name as `meta.ident(meta.concat(meta.type_name(T), "_eq"))`.
3. **CR-2 rejected for now.** Q46 stays: floats are still excluded from compile-time code, and
   Q119 folding is unchanged. Generators pass float literals through as tokens without evaluating
   them (`meta.literal_text` reads one as text). Recorded in `language.md` Annex B as
   "compile-time float arithmetic and formatting (CR-2), deferred".
4. **Token inspection added now.** `meta.token_kind(t: token) -> TokenKind` (a plain enum),
   `meta.children(t: token) -> []token`, and `meta.ident_text(t)` / `meta.literal_text(t)`. Children
   keep the positions and hygiene of their source tokens (Q113, Q153). The spec names the kind
   function `token_kind` because `kind_of(T: type) -> TypeKind` already exists in `std/meta`
   (`kind_of` cannot be overloaded).
5. **No build hook.** SafeC specifies no codegen or pre-build hook. Converters (glslang, nvcc,
   ...) run in the user's external build system, and `safec` only reads their outputs through
   `embed`, whose recorded hashes already trigger rebuilds (Q145).
6. **Packaging.** A wrapper library is a directory of `.sc` modules found through `-I` and
   imported in the bare form (Q157), plus foreign objects or libraries that the build driver
   links when they are named on the command line or in the target file (Q158). There is no
   package manifest; package management is out of scope.
7. **CR-8.** Compile-time code sees only a deterministic iteration order for `Map` and `Set`
   (insertion order, which is also the run-time order since Q175). Compile-time code also has no
   `time`, `rand`, environment, network or process access (A10).
8. **File status.** This file is a tracked, decided record.

## 1. Purpose and principle

The design principle is: **the language provides the minimum tools a use case needs; domain
libraries provide the rest.** This note asks what minimum compile-time features are needed so
that a shader layer and a compute-kernel layer can be built as FFI wrapper libraries, without
adding GLSL, CUDA, SPIR-V or a GPU backend to the language.

Two proposals were assessed:

- **Shaders:** a convenience macro over a C++/CUDA FFI wrapper. `glsl(...)` is not part of the
  language or the standard library; the wrapper library ships it.
- **Kernels:** the same shape, with kernels compiled by the external toolchain and dispatched
  from SafeC.

A constraint that shapes both: **a C++ library cannot define a SafeC macro.** Macros are `comptime fn`
functions written in SafeC (`language.md` §3.5). A wrapper library is therefore two parts: the
C++ runtime exposed through `cinclude`/`extern "C"`, and a SafeC binding module that contains the
`comptime fn` helpers. "The library provides a macro" means the library ships that `.sc` module; it does
not mean C++ introduces syntax.

## 2. Findings in brief

| Question | Answer |
|---|---|
| Could a shader macro emit GLSL text before Q168? | **No.** No compile-time string builder, no token-stream inspection, floats excluded from compile-time code. Q168 adds the strings and the inspection; floats stay excluded (CR-2 deferred), so a generator passes float literals through as text. |
| Can a shader wrapper use `embed` instead? | **Yes.** A build tool emits GLSL/SPIR-V, `meta.embed`/`embed_str` brings it in, the FFI wrapper compiles/loads it. No new language feature. This is the adopted route (A1). |
| Can kernels be written in SafeC today? | **No.** No device backend, address spaces (reserved only, Q204), device vector types (CPU SIMD `vec(T, N)` exists, Q202), workgroup builtins, barriers or device ABI; lowering is C99 only (`language.md` §0.3). Not pursued (B2). |
| Can kernels stay foreign and be wrapped? | **Yes.** External CUDA/OpenCL build produces PTX/cubin/SPIR-V; `embed` carries it; a SafeC `comptime fn` generates host launch stubs and argument layouts. This is the adopted route (B1). |
| Is a full SafeC interpreter or full stdlib in `comptime fn` needed? | **No.** It is the wrong switch for determinism, security and cross-compilation, and does not add a GPU backend. |

## 3. What the language provides (after Q168)

- `comptime fn` definitions, `quote`, `$name` splices, hygiene (including unsafe hygiene), refined
  categories (`token`, `expr`, `stmt`, `decl`, `type`, `ident`), and post-splice type/borrow
  checking (`language.md` §3.5).
- **Rest parameters** (`name: ...C`, Q167), **multi-item expansion** of a `decl` quote and
  **sequence splices** (`$xs` with `xs: []token`, Q152): a macro accepts a variable number of
  arguments and emits N nodes.
- `when` for target-conditional code, `eval`, and a fuel budget (no unbounded compile-time work).
- Compile-time values: types, integer/`bool` constants, `str`, syntax nodes, `prop`, and structs,
  enums, fixed arrays and read-only slices of those. **Floats are excluded** (Q46, kept by Q168).
- `std/meta`: `fields_of`, `variants_of`, `params_of`, `type_name`, `kind_of`, `static_assert`,
  `embed`, `embed_str`, `offset_of`, `text_of`, `column` (`compile_error` is dropped, Q147;
  positions and `text_of`, Q153), and, from Q168, the string facility (`concat`, `to_text`,
  `to_hex`, `bytes`, `from_bytes`, `ident`) and token inspection (`token_kind`, `children`,
  `ident_text`, `literal_text`).
- `std/target`: `ARCH`, `OS`, `ENDIAN`, `PTR_BITS`, `USIZE_BITS`, `HOSTED`, `HAS_*`.
- `sizeof(T)` / `alignof(T)` as language forms (A11), replacing `meta.size_of`/`align_of`.
- FFI: `cinclude`, `extern "C"`, opaque types, pointers, and transparent foreign aggregates
  (struct-by-value at the foreign boundary, `language.md` §13.3).
- **No compile-time I/O** (A10): the only files a compilation reads are sources, interfaces,
  `cinclude`d headers, and `embed`/`embed_str`; `embed` is sandboxed, hashed and recorded.
- **C99-only output** (design rule 5); GPU dispatch was explicitly not selected
  (`research-docs/candidates.md`).

## 4. Use cases and architectures

### 4.1 Shaders

**A1. Build tool + embed (adopted).** An external converter (`glslang`, `naga`,
`SPIRV-Cross`, or a project tool) compiles the shader dialect to GLSL or `.spv`. SafeC embeds the
result with `meta.embed_str` / `meta.embed`; the FFI wrapper compiles or loads it. A SafeC `comptime fn`
may select the artifact by stage/name and generate the host-side binding structs and calls.
**New language features: none** (embed is already decided in A10).

**A2. In-language source macro (`glsl({...}) -> str`) (not pursued).** The macro would receive a
dialect block and return the shader text. It would lose validation: the SafeC compiler cannot
check the emitted GLSL. The Q168 string and inspection functions are sufficient to write small
generators, but a shader dialect compiler is not a goal.

### 4.2 Kernels

**B1. Foreign kernels + embedded binary (adopted).** CUDA/OpenCL source is built by the external
toolchain; the PTX/cubin/SPIR-V is embedded. The SafeC side is a `comptime fn` that emits launch stubs,
argument structs and descriptor layouts, plus the FFI declarations. This is the only kernel route
that does not require a new backend.

**B2. Kernels written in SafeC (not pursued).** Requires a device target and execution model:
address spaces, vector/matrix types, workgroup/thread builtins, barriers, device atomics, a launch
ABI, and a float mode compatible with GPU precision. This is a compiler/backend project, not a
compile-time feature project; out of scope.

## 5. Requirements

Each requirement states the minimum addition, the use cases that need it, the acceptance
criterion, and its decision.

### CR-1. Compile-time strings and literal construction

**Decision: adopted (Q168), in `std/meta`.** A small compile-time string facility, not the full
runtime `std/str`:

- concatenation: `meta.concat(parts: ...expr) -> str(static)`;
- formatting of integers (decimal, `to_text`; hex, `to_hex`), `bool` and `char` (floats are not
  formatted, they stay outside compile-time code, CR-2);
- conversion between `str` and `[N]u8`: `meta.bytes(s)` and `meta.from_bytes(b)`;
- `meta.ident(s: str) -> ident`, with the Q152 hygiene rule (a spliced name);
- a `comptime fn` may return a computed `str` or `[N]u8`, materialised as a `static const` byte array
  (`str(static)`, no NUL).

Needed by: generated names and generated text in wrapper modules (including B1 stubs).
Acceptance: a `comptime fn` builds a multi-line string from parts, returns it, and
`const S: str = f(...)` produces the expected static array; output is deterministic under the
fuel budget. Specified in `spec/lib/meta.md` §5.7 and `language.md` §3.2.

### CR-2. Compile-time floats

**Decision: rejected for now.** Q46 stays: floats are excluded from compile-time code, and the
Q119 folding of float constant expressions is unchanged. Generators pass float literals through
as tokens without evaluating them (reading one with `meta.literal_text` is text, not a float
value). Deferred in `language.md` Annex B as "compile-time float arithmetic and formatting
(CR-2)". Revisit only if a use needs float arithmetic or formatting in a generator.

### CR-3. Token-stream construction and inspection

**Decision: construction is decided (Q152, Q167); inspection is added (Q168).**

- Token lists and multi-item expansion: a `decl` quote holds any number of items, and `$xs`
  with `xs: []token` splices zero or more elements in a sequence position (Q152).
- Variadic `comptime fn` parameters: the rest parameter `name: ...C` (Q167), the only variadic form.
- `meta.text_of(e: token) -> str(static)` (A18, Q153) and, from Q168, `meta.token_kind`,
  `meta.children`, `meta.ident_text`, `meta.literal_text`: a minimal inspection surface to walk
  a dialect block, not a full AST API.
- `quote` remains a template; list construction is by sequence splices, not arbitrary syntax
  generation from strings. The one construction from a string is `meta.ident`.

Acceptance: a macro emits a list of declarations; a macro with a rest parameter expands to one
call per argument; a dialect block can be walked and re-emitted. Specified in `language.md`
§3.5 and `spec/lib/meta.md` §5.8.

### CR-4. Artifact embedding

`meta.embed` / `meta.embed_str` (decided, A10, Q145): sandboxed, regular files only, path +
length + SHA-256 recorded in the interface; `[N]u8` / `str(static)` results; size limit and
`--embed-allow`/`--embed-max`. No other compile-time file I/O.

Needed by: A1, B1.
Acceptance: a changed embedded file marks the unit stale; a sandbox escape is E611 (E610 to E613
by cause); the build report lists the artifact.

### CR-5. Reflection

`fields_of`, `variants_of`, `params_of`, `type_name` (`std/meta`), and `sizeof`/`alignof` as
language forms (A11). Enough to generate host binding structs, argument layouts and per-field
code. No reflection on expressions or function bodies.

Needed by: A1 (bindings), B1 (argument structs).
Acceptance: a `comptime fn` generates one field assignment per struct field and the generated code
type-checks.

### CR-6. Target selection

`when` plus `std/target` constants, including `HOSTED` and the `HAS_*` capabilities. No new
"device" target constant is required for the wrapper route; add one only if SafeC later emits
device code.

Needed by: A1, B1 (select host API/backend).
Acceptance: the same source selects the correct backend per target; untaken branches are not
name-resolved.

### CR-7. FFI completeness

**Decided (before Q168).** `cinclude`, `extern "C"`, opaque types, pointers and C-ABI integers,
plus transparent foreign aggregates: a foreign struct can be passed and returned by value
(`language.md` §13.3; `spec/proposals/fix-language-spec-ffi-structs-and-cinclude.md`). Enough
for CUDA runtime, OpenGL/Vulkan/WebGPU APIs and driver calls.

Needed by: A1, B1.
Acceptance: a wrapper can pass a descriptor struct and a pointer to a device buffer by value
without a hand-written marshalling layer.

### CR-8. Determinism and provenance

**Decision: adopted (Q168).** Compile-time code is deterministic: no `time`, `rand`,
environment, network or process access (A10). Compile-time code sees `Map` and `Set` only in a
deterministic order, **insertion order**, which is also the run-time order (Q175, resolving Q17;
`language.md` §3.2). The build report records generated artifacts, their inputs and hashes, and diagnostics
name both the macro definition and the call site.

Needed by: all paths.
Acceptance: two builds of the same source produce byte-identical output; a non-deterministic
input is a build error or is recorded and hashed.

## 6. Non-requirements

- **No full stdlib in `comptime fn`.** No `std/fs`, `std/net`, `std/io`, `std/process`, `std/time`,
  `std/rand`, `std/os` env or `std/sync`. A10's rule ("compile-time code performs no I/O") stays.
- **No ambient filesystem or process execution.** The only inputs are sources, interfaces,
  `cinclude` headers and `embed` files.
- **No GPU backend, address spaces or shader dialect in the core language.** CPU SIMD vectors `vec(T, N)` (`spec/language.md` §4.2, Q202) are host-side types, not device types, and address-space arguments are only reserved (Q204).
  Those belong to a backend project or the wrapper library.
- **No requirement that emitted GLSL/SPIR-V be type-checked by SafeC.** Validation is the
  external toolchain's job; the SafeC side only guarantees the host code.
- **No codegen or pre-build hook** and **no package manifest** (decisions 5 and 6).

## 7. Minimum set per path

| Path | Required | Optional / already decided |
|---|---|---|
| A1 shaders: build tool + embed (adopted) | **CR-4**, CR-7 | CR-1, CR-5, CR-6 |
| A2 shaders: source macro (not pursued) | would need CR-1, CR-2, CR-3 | CR-2 is deferred, so floats pass through as tokens |
| B1 kernels: foreign + embed + host stubs (adopted) | **CR-3, CR-4, CR-7** | CR-1, CR-5, CR-6, CR-8 |
| B2 kernels in SafeC (not pursued) | none of these is sufficient | needs a device backend (out of scope) |

The new language features of Q168 are **CR-1** (strings and `meta.ident`), **token inspection**
(the inspection half of CR-3) and **CR-8** (deterministic `Map`/`Set` order). CR-2 is deferred.
CR-3's construction half was decided by Q152 and Q167; CR-4 to CR-7 are decided; CR-8 is a
correctness rule, not a feature.

## 8. Open questions

All answered by the decisions above.

1. **Comptime floats.** Resolved: Q46 is not amended; generators print float literals as opaque
   tokens (`meta.literal_text`) without evaluating them (CR-2 deferred, Annex B).
2. **Token lists.** Resolved before this note (Q152): a `decl` quote holds N items and `$xs` with
   `xs: []token` splices a list in a sequence position; item position is the items of a `decl`
   quote.
3. **Variadics.** Resolved before this note (Q167): the rest parameter `name: ...C`, last
   parameter of a `comptime fn` only; `...` stays foreign-only elsewhere (`grammar.md`).
4. **Computed `str` results.** Resolved (Q168): a computed `str` is materialised as a static byte
   array of type `str(static)`, no implicit NUL (`cstr`, Q161, for C strings); a computed `[N]u8`
   likewise becomes a static array. Both are allowed return types.
5. **Build tool.** Resolved (Q168): no build or codegen hook; converters run in the user's
   external build system and `safec` reads their outputs through `embed`, whose recorded hashes
   trigger rebuilds (Q145).
6. **Library packaging.** Resolved (Q168): a wrapper is a directory of `.sc` modules found
   through `-I` and imported in the bare form (Q157), plus foreign objects or libraries linked by
   the build driver when named on the command line or in the target file (Q158); no package
   manifest (`spec/modules-and-tooling.md` §5).

## 9. Outcome

- **A1 and B1 are the target architectures:** external toolchain + `embed` + FFI wrapper + a
  SafeC `comptime fn` module for host glue. This satisfies the "minimum tools" principle with the
  smallest language surface.
- **CR-1, token inspection and CR-8 are adopted**, small and deterministic; they are not a
  general interpreter or a stdlib port. **CR-2 is deferred**; A2-style generation of
  float-heavy source text is not a goal.
- **A10's no-I/O rule and the C99-only backend are kept.** A convenience macro never executes
  build code at compile time.
- The shader/kernel converter is a normal program or build tool in the user's build system; it
  does not run inside the fuel-budgeted compile-time interpreter.

## 10. Consequences

The language gains a small, well-scoped compile-time string and identifier library and a minimal
token-inspection surface, and loses nothing: macros remain pure, deterministic and sandboxed.
Shader and kernel support lives in libraries and external toolchains, which is where domain
semantics belong. The converter cannot be called by `safec`; the only lost convenience is
in-language source-to-source translation of a shader dialect with float arithmetic.
