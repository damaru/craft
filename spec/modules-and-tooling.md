# Craft Modules, Standard Library Overview, Diagnostics, and Tooling


Related: `spec/language.md` (§1.4, §2.1, §2.2, §3.3, §6.6, §15), `spec/grammar.md`, `spec/rules.md` (§B.2, §B.9, §D.2, §H.2, §H.3, §I.5).

---

## 1. File-based modules and `use` aliasing

Each `.craft` file is a module and its own compilation unit, with an interface read by importers (`spec/language.md` §2.1):

- **Plain import:** `include(std/io.craft);` brings the `pub` items of `std/io.craft` into scope unqualified. It imports; it does not paste or merge the file, and the module is compiled once as its own unit.

- **Namespaced import:** `use io = include(std/io.craft);` brings the `pub` items of `std/io.craft` into scope under the qualifier `io` (`io.println(...)`).
- **Qualified C headers:** `use c = cinclude(stdlib.h);` brings the foreign declarations of a C header into scope under the qualifier `c` only (`c.free(p)`). It is the only way to reach a C name that is also a prelude name, such as C `free` (`spec/language.md` §13.1); the output still `#include`s the header as for a plain `cinclude`.
- **Include-once deduplication:** each canonical file path is compiled and loaded once per program, however many units import it; a repeated import in one unit is a no-op.
- **Cycles:** any cycle of imports (`include` or `use ... = include`) is a compile-time error naming the cycle.
- **Conditional imports:** an item-level `when` branch may contain `include`, `cinclude`, and `use name = include/cinclude` (as well as declarations). Only the selected branch is resolved: its imports enter the unit's dependency graph, interface, and C header list, while imports in an untaken branch are not loaded or emitted. Changing a condition constant or target configuration changes the selected imports and makes the unit stale.
- **Qualified names:** a qualifier shares the unit's namespace with locals, items and types, so it cannot be shadowed; `io.println(...)` resolves `io` first and then finds the `pub` item (`spec/language.md` §6.2).

---

## 2. Core `libcraft` standard library modules

See `spec/stdlib.md` for the full tiered module catalogue (including C99/POSIX coverage and exclusions). Modules have two tiers only, 1 (no allocator) and 2 (allocator), and the items that reach a binding family or a target C-library capability are marked **binding-backed**: importing a module is never an error, and using such an item whose binding or capability is not selected is E214 at the use (§5).

| Module | Contents |
|---|---|
| `std/atomic` | `Atomic(T)`, `Ordering`, `is_lock_free()` (`spec/concurrency.md` §5.3; Tier 1, always available) |
| `std/rc` | `Rc(T)`, `Arc(T)`, `Weak(T)`, `ArcWeak(T)` (`spec/memory.md` §2; Tier 2) |
| `std/arena` | `Arena` (`spec/memory.md` §1; Tier 2) |
| `std/mem` | slice helpers `copy`, `copy_within`, `fill`, `zero` and `AllocErr { size: usize }`. The ownership builtins `swap`, `replace`, `take`, `unbox`, `drop`, `free`, the allocation builtins (`box`, `box_zeroed`, `try_box`, `try_box_zeroed`) and the `gc` associated functions (`gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box`) are prelude builtins (`spec/language.md` §13.1), not part of `std/mem`, and need no import. |
| `std/vec` | `Vec(T)` growable array (`Index`/`IndexRef`/`IndexMut`/`IndexSet`; `IntoIter` for `Vec(T)`, `ref(a, Vec(T))` and `mut(a, Vec(T))` yielding `T`, `ref(a, T)` and `mut(a, T)`, language §8.5) |
| `std/hash` | The streaming `Hash(K)` protocol (`hash(H: type, x: ref(K), h: mut(H)) where Hasher(H)`, `where Eq(K)`), the `Hasher` protocol (`keyed(k0, k1)`, `write`, `finish`) with `SipHash13`, `SipHash24`, `Fnv1a64` and the recording hasher `ByteLog`, `StrKey(K)` for borrowed string lookups, and the generic implementations for primitives and headless builtins (integers, `bool`, `char`, `str`, `[]T`, `[N]T`, tuples, `Option(T)`, `Result(T, E)`) with prefix-free encodings. Tier 1: it imports nothing above Tier 1; `std/str` and `std/vec` import it and implement `Hash` for `String` and `Vec(T)` |
| `std/map` | `HashMap(K, V, H) where Hash(K), Hasher(H)` hashtable and the alias `type Map(K: type, V: type) = HashMap(K, V, SipHash13);`; it imports `std/hash` (`Hash` is not declared in `std/map`), and keys implement `Hash(K)` and `Eq(K)` (illustrated in `examples/map/map.craft`) (`Index`/`IndexRef`/`IndexMut`/`IndexSet`; lookups take `ref(K)`, string keys also `*_str` methods; `IntoIter` for `ref(a, Map(K, V))` yielding `(ref(a, K), ref(a, V))`, insertion order) |
| `std/utf8` | UTF-8 validation and `char` decoding over `str` (`spec/memory.md` §4) |
| `std/cell` | `Cell(T)`, `RefCell(T)` with guards `Ref(a, T)`, `RefMut(a, T)` and `BorrowErr` (`spec/memory.md` §2b) |
| `std/str` | `String` owned text, `CString` and `CStr(a)` for C strings (`spec/memory.md` §4a) |
| `std/io` | (Tier 2; the file and standard-stream items are binding-backed; `IoErr`, `Reader`, `Writer` are in `std/rw`) `read_file(path: str) -> Result(Vec(u8), IoErr)`, `write_file(path: str, data: []u8) -> Result(void, IoErr)`, `print`, `println`, `eprint`, `eprintln` (variadic `comptime fn` over `fmt.Format` arguments, separated by a space; `println(s)` is the one-argument case) |
| `std/rw` | `Reader`, `Writer`, `IoErr`/`IoErrKind`, `SliceReader`, `SliceWriter`, and the allocation-free helpers `read_exact`, `write_all`, `write_str`, `copy_all` (`spec/lib/rw.md`; Tier 1, imports only `std/error`). `std/fmt` formats into any `Writer`; there is no `FmtSink` or `IoSink` |
| `std/convert` | `From(T, U)` and `TryFrom(T, U, out E)` value-conversion protocols; `?` falls back to `From` after `ErrFrom` (`spec/errors.md` §2.2; Tier 1, imports only the prelude) |
| `std/error` | `Error` protocol, `Errno` and `errno` (`spec/errors.md` §3; Tier 1, imports nothing beyond the prelude) |
| `std/errobj` | `ErrObj` owned error object, `ErrFrom(own(ErrObj), F) where Error(F)`, the `errobj.here` front-end (`spec/errors.md` §3; Tier 2, imports `std/error`, `std/str`, `std/meta`) |
| `std/dyn` | `Dyn` dynamic value, `DynList`, `DynMap`, `DynFn`, `HostObj` and `DynErr` (Specified, anchored in `spec/dyn.md`, `spec/lib/dyn.md`; Tier 2, needs the GC binding; `std/json` and `std/derive` depend on it) |
| `std/json` | `Dyn`-backed `json.parse(text: []u8) -> Result(Dyn, JsonErr)`, `json.stringify(d: Dyn) -> String`, and the literal macro `json.lit(...)`, a `comptime fn` taking a compile-time constant string (`spec/dyn.md`, `spec/lib/json.md` §6.3) |
| `std/setjmp` | `JmpBuf`, the `setjmp` intrinsic and `longjmp`, all `unsafe` (`spec/errors.md` §5) |
| `std/sync` | `Mutex(T)`, `RwLock(T)`, `Condvar`, `Channel(T)` (`spec/concurrency.md` §5); it imports `std/atomic` for `Atomic(T)`. The task operations (`Task`, `t.join()`, `t.cancel()`, `Cancelled`, `sleep`, `checkpoint`) are prelude names, not part of this module, and need no import. |
| `std/test` | assertions and the test runner, run by `craft test` (§5); the `test "name" {... }` item itself is language syntax (`spec/language.md` §1.4) |

---

## 3. Diagnostic code ranges and `--json` output (§15.1)

Diagnostic codes and their ranges are defined in one place, `spec/language.md` §15.2: E001–E099 ownership and borrows, E100–E199 lexical and syntax, E200–E299 names, modules, imports and pragmas, E300–E399 types and inference, E400–E499 `unsafe`, FFI and building, E500–E599 laws, contracts, proofs and the gate, E600–E699 compile-time evaluation. This document adds no codes.

Lints are named warnings without codes. Each lint has a level `allow`, `note`, `warn` or `deny`, set with `--lint NAME=LEVEL`:
- `implicit_drop` (default `note`): a drop the compiler inserted at a join (`spec/borrow-checker.md` §10.7). `craft --explain-drops` lists every inserted drop with its position.
- `unreachable_code` (default `warn`): a statement or `match` arm that no path reaches (`spec/language.md` §8.2).
- `unused_scope_result` (default `warn`) and `unwaited_child` (default `warn`): the concurrency lints of `spec/concurrency.md`.
- `unused_fn` (default `warn`): a private function (inferred or explicitly typed) that is unreferenced in non-test mode (`spec/type-inference.md` §5).

A `deny` lint is reported with severity `error` and counts as an error for the exit status. When `--lint` names the same lint twice, the last one wins.

`craft --json` emits one JSON object per diagnostic (NDJSON):
`{ "code": "E001", "severity": "error", "message": "...", "span": { "file": "...", "line": 1, "col": 1 }, "notes": [...], "fix": null }`

The fields are fixed as follows:
- A note is `{ "message": "...", "span": { "file", "line", "col" } }`.
- A fix is one replacement, `{ "message": "...", "span": { ... }, "end": { "line": L, "col": C }, "replacement": "..." }`, or `null`.
- A lint has `"code": null` and an extra field `"lint": "NAME"`.

**Output channel and exit status.** The human form of the diagnostics goes to the standard error stream. With `--json` the NDJSON records go to the standard output stream and nothing else is written there. `craft` exits with status 0 when there is no error, 1 when at least one error was reported (including a `deny` lint), and 2 for a usage error or an I/O failure of the tool itself.

`line` and `col` are 1-based. `col` is the UTF-8 byte offset within the line; a tab counts as one byte, and a `\r` before the `\n` is part of the line terminator, so CRLF and LF files give the same columns (`spec/language.md` §15.1). `meta.column()` uses the same unit.

---

## 4. C99 `#line` debugging directives

By default, C99 lowering (§2.2 step 8) emits `#line N "file.craft"` directives so `gdb`, `lldb`, and C compiler diagnostics map directly back to `.craft` source lines. Pass `--no-line-directives` to omit them.

`#line` maps source positions, not names. Debuggers, profilers, linker messages and stack traces show the mangled C names of `spec/language.md` §6.8, for example `sc_...` for a Craft function. `craft --demangle` reads text on standard input, or names given as arguments, and replaces each mangled name with its Craft path (`unit.Type.method`, with generic arguments); unmangled names (foreign functions, `main`, `extern "C"` exports) pass through unchanged. The demangling is defined entirely by the reversible encoding of §6.8, so other tools may implement it.
---

## 5. Building and linking a program

This section fixes the minimum a conforming implementation does between units and before it produces an executable. It is not a build system: there are no build files, targets or package versions.

**Compiling one unit.** `craft compile FILE.craft` checks one unit (`spec/language.md` §2.2, steps 1 to 8) and writes two outputs: `FILE.c`, the C99 translation, and the unit's interface (`spec/language.md` §2.1; the conventional name is `FILE.crafti`, and the format is an implementation detail).
- An import is resolved by reading the imported unit's interface, never its source text, except to compile it.
- Before reading an interface, the compiler checks that it is current. An interface is **stale** when the recorded hash of its source differs from the source found by the search order of `spec/language.md` §3.3, or when the hash of any interface it was compiled against differs from that interface's current hash. An interface is also stale when the **target configuration** it was compiled under (below) differs from the current one: the comparison is of the configuration hash recorded in the interface. A missing or stale interface is compiled first (and so, in turn, are the units it imports). An implementation may instead report a stale interface as an error (E404); it may never use one. A configuration mismatch is a **rebuild**, not an error: E406 is raised only when the unit cannot be rebuilt (a prebuilt interface and object without source) or when a hand-assembled link mixes units of different configurations.
- The compiler records in each interface the hashes of the interfaces it read, so staleness propagates along imports. Each `Drop` implementation in an interface also records its `may_dangle` parameter bitmask (`spec/language.md` §2.1), so a drop in an importing unit uses exactly the lifetimes the declaring unit's implementation uses (`spec/borrow-checker.md` §10.4).
- **Embedded files.** The check also re-resolves each file the unit embedded with `meta.embed`/`meta.embed_str` (`spec/lib/meta.md` §5.4) and compares the resolved root, the relative path and the content hash with the interface's embed record; a difference, or a file that is gone, makes the unit stale. The same re-resolution applies to a file found through `include` (the search order of `spec/language.md` §3.3), so staleness of both is defined here once. A tool may skip rehashing a file whose size and modification time match the record; the cache is unobservable.
- **Interface records for `embed`.** For each embedded file the interface holds the resolved path relative to its search root, the length and the SHA-256 hash. A constant defined by `embed` in one unit and used by another is emitted once, by the defining unit, as a C static array; its interface carries the type `[N]u8`, the embed record and a reference to the array. An importer that needs the contents at compile time (an array length from `.len` needs only the type; a `match` on the bytes needs the contents) reads the recorded file and checks its hash, and a mismatch means the defining unit is stale.
- **Embed options and sandbox.** The roots searched for an embedded path are the directory of the file that contains the outermost call in run-time code (the unit whose output holds the bytes), then the `-I` directories in the order given, and never the system directories. `--embed-allow=DIR` (repeatable) permits one more root and is the only escape from the sandbox. Only regular files are read: symlinks are followed, and the target must be a regular file inside a permitted root. `--embed-max=BYTES` (default 16 MiB) limits each file; there is no limit on the total per unit. The violations are E610 (not found), E611 (outside the roots), E612 (not a regular file) and E613 (too large). The build report lists the embedded files of each unit with their size and hash.
- **Layout checks.** For every compile-time-evaluated `sizeof`, `alignof` and `meta.offset_of`, the unit's C output contains a layout check in the form `typedef char sc_layout_chk_N[(sizeof(T') == V) ? 1: -1];` (and the `SC_ALIGNOF` and `offsetof` equivalents); the driver reports a failure of such a check as E408, naming the type, the target and both values.

**Target configuration.** A build has one *target configuration*, given to the Craft compiler and to the C compiler alike (`spec/language.md`) and the same in every unit of the program. It is the values of the `std/target` constants (`spec/lib/target.md` §3), the layout model, the binding selection below and the test-mode flag.
- **Presets are target-description files.** `--target=NAME` resolves `NAME` in the toolchain's target directory; a value that contains `/` (`--target=./board.target`) is a user file. A file is `key = value` lines over a fixed key set (the architecture, OS, byte order, pointer and `usize` widths, hosted or freestanding, debug or release, the layout-model sizes and alignments of the primitive and pointer types, the four binding names, and the **capability fields** below); an unknown key is an error, and `#` starts a comment. The default is the **host preset**.
- **Capability fields.** The boolean keys `c_setjmp`, `c_stdio`, `c_stdlib`, `c_time` and `c_mem` say which C-library facilities the toolchain provides (`spec/bindings.md` §1.4): `c_setjmp` is true by default on hosted presets and on newlib and picolibc; a preset says false where the toolchain lacks the facility. `c_mem` true means the toolchain provides `memcpy`, `memmove`, `memset` and `memcmp`, so libcraft's freestanding implementations are not linked (default true for hosted presets, false for `--freestanding`; `spec/bindings.md` §6.5). The keys `math = core-math|system` (§5, "Bindings") and `entropy = none|hook` (`spec/bindings.md` §6.3) complete the set. Each capability is exposed as a `std/target` constant (`HAS_C_SETJMP`,...), the selected math binding is exposed as `MATH_BINDING_SYSTEM`, `MATH_BINDING_CORE_MATH` and `MATH_BINDING_NONE`, and all of them are part of the configuration hash. A use of an item that needs a capability whose field is false is E214 at the use (the target capabilities have no stub).
- **`poll_interval_ms`.** A numeric key of the target file, default 10, recorded in the configuration hash like the other fields. It is the slice of the polling fallbacks of the OS binding: the cancellation fallback when no wake object can be made, and the `stdc` profile's signal polling (`spec/bindings.md` §3.4). A value of 0 is an error in the target file. The value replaces the former fixed bound of 50 ms; it appears in no `std/target` constant.
- **Overrides.** `--endian`, `--ptr-bits`, `--usize-bits`, `--freestanding`, `--release` and the binding options (`--gc-binding`, `--thread-binding`, `--os-binding`, `--math-binding`) override fields of the preset. `--release` (and so `DEBUG`) is a recorded configuration field.
- **What is recorded.** Each interface records the whole configuration (including the math binding and the capability fields) and the **floating-point flags** the driver passes to the C compiler (below), **the identity of the C compiler (name and version) and a hash of its predefined-macro set** (which decides how `cinclude` headers translate, `spec/language.md` §3.3), and a hash of all of it; this is the hash that staleness compares. The core file of a proof (`spec/rules.md` D.3) takes its target widths from the same record. For `cinclude` the build report records both sides (the Craft configuration and the C compiler's macros); the macro-set hash enters staleness and no stricter agreement check exists in v1.
- **Every C-checkable claim is checked.** For the pointer width, `size_t` and each primitive size and alignment of the configuration, the generated C carries an `sc_layout_chk` typedef of the form of the layout checks above; a failure is E405 for a width check and E408 for a layout-model value.

**Bindings and "linked".** The four runtime bindings are selected by the configuration:
- `--gc-binding=NAME|none`: default `none`. With `none` selected, a use of `gc(T)`, `gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box`, `Dyn` or a dynamic file is error E214 at its first use, with a fix-it naming the option.
- `--thread-binding=c11|posix|single|PATH`: the default comes from the preset; `single` is the fallback when no other binding is available (`spec/bindings.md` §2.6).
- `--os-binding=posix|windows|stdc|none|PATH`: the hosted presets default to `posix` or `windows`, a freestanding preset to `none`. With `none` selected, a **use** of a binding-backed item (of `std/os`, `std/fs`, `std/process`, `std/net`, `std/time`, `std/io`, `std/cli`, `std/log` and the others, `spec/bindings.md` §1.4) is E214 at the use; importing a module is never E214, and the link step adds the `none` stub of the family (`spec/bindings.md` §1.5).
- `--math-binding=core-math|system`: default `system` (platform libm, linked with `-lm` when math is used); `core-math` uses libcraft's bundled CORE-MATH code and exact bit-wise operations (plain C99 and correctly rounded, identical results on every target). The choice is recorded in the configuration hash, is reported as `std/target.MATH_BINDING_*`, and math is never E214 (`spec/bindings.md` §5).
- A binding is **linked** when it is selected *and* used by some unit of the program; use of any OS-binding module implies use of a thread binding (`spec/bindings.md` §1.6, §2.1). Selection alone links nothing. The `HAS_*` constants report **selection** (availability), never use, so `when (target.HAS_GC) { ... }` branches that are not taken are tokens only (`spec/language.md` §3.4). Each interface records the capabilities each function uses transitively (**per-function summaries**, from the call graph and the imported interfaces; a generic function is summarised at instantiation, and taking a function's address counts as using it; `spec/bindings.md` §1.4), and a binding is used when a function the program reaches has it in its summary.
- **`sc_program_init`** (`spec/language.md` §2.4) is generated by the link step from the linked set, which is selected ∩ used, computed from the configuration and the recorded interfaces. It calls, in this fixed order, `sc_gc_init()` (GC), `sc_thread_init()` (thread), `sc_os_init(argc, argv)` (OS), for the bindings in the set only (`spec/bindings.md` §1.7).

**Capability C macros and binding interfaces.** The capability C macros that each binding header defines, their `std/target` constants (`HAS_THREADS`, `HAS_CLOCK`, `HAS_LOCK_FREE_ATOMIC64`, `HAS_ARGS`... `HAS_NET`, `HAS_GC`), and the C interface of every binding (thread, OS, GC, math, platform hooks) are specified in `spec/bindings.md`; the capability table is its §1.4. This section keeps the target-file format and the selection options above, and refers there for capability names. `HAS_THREADS` is derived from `SC_THREAD_PARALLEL` of the selected thread binding, not from its name. With no OS binding (`none`, or freestanding) every OS capability is false.

**Compiler-provided units.** An intrinsic declaration (`fn` or `comptime fn` with `;` in place of a body, `spec/language.md` §3.1) is legal only in a compiler-provided unit. The compiler-provided units are the prelude units (`prelude/*`: `prelude/core.craft`, `prelude/reqs.craft`, `prelude/builtins.craft`, `prelude/ints.craft`, `prelude/floats.craft`, `prelude/cmp.craft`, `prelude/index.craft`, `prelude/laws.craft`, `prelude/c99.craft`), `std/meta`, `std/target` and `std/setjmp`, and any unit the specification adds to this list. Only the copies in the toolchain's own `prelude` and `std` directories are compiler-provided; a file with the same path found through `-I` is an ordinary unit. Every law of the prelude is declared in `prelude/laws.craft`, and the prelude units together count as one unit for place 1 of the coherence rule (`spec/rules.md` H.3). The compiler binds each intrinsic by unit and name; the unit still has an interface and a hash like any other, and its non-intrinsic helpers are ordinary Craft. An intrinsic declaration anywhere else is E116.

**Standard library path.** The toolchain's `std` directory is the first of the system directories (`spec/language.md` §3.3, search order). The standard library is imported with the bare form, `include(std/vec.craft)`, because the relative/quoted forms search the directory of the including file first and could pick up a local `std/vec.craft`; a `-I` directory that holds its own `std/vec.craft` overrides the toolchain's deliberately, since `-I` directories come before the system directories. Project files use the quoteless relative form, `include(./vec.craft)`. Embed roots are unaffected.

**Wrapper libraries and external code generators.** Craft specifies no codegen or pre-build hook. A converter (`glslang`, `nvcc`, a project tool) runs in the user's own build system, before `craft`; `craft` reads only its outputs, through `meta.embed`/`embed_str`, and the SHA-256 hashes recorded in the interface (above) make a changed output mark the unit stale and trigger the rebuild. A **wrapper library** is a directory of `.craft` modules, found through `-I` and imported in the bare form (`include(gpu/shader.craft)`), plus foreign objects or libraries that the build driver links when they are named on the command line or in the target file; its `comptime fn` modules supply the host glue and macros, and its `cinclude`/`extern "C"` part supplies the foreign runtime. There is no package manifest, no version resolution and no fetching: package management is out of scope, and a project's build system places the directories on `-I` and the objects on the link line. The rationale and the shader and kernel use cases are in `spec/language.md`.

**Interface versions.** An interface records the version of its format. An interface whose version the compiler does not know (older or newer) is stale and is rebuilt from its source like any other stale interface; it is not an error unless the source is missing.

**Command line.** The driver commands are `craft compile`, `craft check`, `craft build`, `craft link`, `craft test`, `craft api`, `craft fmt`, `craft doc`, and `craft lsp`. Besides the options named elsewhere in this document, the spellings are:
Developer-tooling options are `craft fmt [FILE|DIR...]` (`--check` exits 1 if a file differs, `--stdin` reads source from stdin), `craft doc [--out DIR] [--format html|md] [--open] [PATH|WORKSPACE]`, and `craft lsp [--stdio]` (JSON-RPC 2.0 over stdio; the language server maintains in-memory overlays for live diagnostics, hover, definition, document/workspace symbols, completion, references, rename, inlay hints and formatting). `craft doc` reads `///` item doc comments and `//!` module doc comments and emits public items from the Sema/HIR view.
- `--target=NAME|FILE`: the target configuration.
- `--cc=PATH`: the C compiler.
- `--cc-flag=FLAG`: one extra C compiler flag; it may be repeated, and the environment variable `CRAFT_CFLAGS` adds flags (split at spaces) before them. The flags are recorded in the configuration hash and are checked against the refused list (E409).
- `--out-dir=DIR`: where outputs go.
- `--keep-c`: keep the generated C of a build.
- `--emit-c`: stop after writing C.
- `--no-rebuild`: report stale units instead of rebuilding them.
- `--report[=FILE]`: write the build report.
- `-j N`, `--jobs N` (also `-jN`): build up to `N` independent units in parallel (1..256, default 1); dependencies are ordered first and diagnostics from concurrent units may interleave.
- `--strict-c`: compile the generated C with the strict warning flags of conformance testing.
- `--json`: NDJSON diagnostics (§3).
- `--restrict=on|off`: emit C99 `restrict` on parameters (default `on` in every build mode, `spec/language.md` §13.3); recorded in the configuration hash.

**Building a program.** `craft build MAIN.craft` compiles every unit of the program that is missing or stale (the program is the import closure of the unit that defines `main`, `spec/language.md` §2.1), then links it. `craft link` links units that are already compiled.

**Program checks.** Linking first reads the interfaces of all units of the program and runs these checks. Each is part of conformance: an implementation must not produce an executable for a program that fails one.
1. Coherence (`spec/rules.md` H.2, H.3): at most one implementation of each protocol for each argument tuple, no two overlapping implementations (compared by their argument tuples and parameters), and, for a protocol with `out` parameters (functional dependencies), at most one implementation per input argument tuple — the `out` parameters are not compared. The `out` parameter mask of each protocol is recorded in its interface (language §2.1), so the same generalized C2 overlap check runs per unit and again over all interfaces at link.
2. Uniqueness of external C names: no two units emit an external definition of the same C name (`spec/language.md` §2.1, §6.8).
3. Proof dependencies across units: for every law whose proof unfolds a `pub` function of another unit, the body hash recorded with the law equals the hash in that unit's current interface (`spec/rules.md` B.2). A mismatch makes the law **open** (it is reported, and it is below every gate level).
4. Prelude: every unit was compiled against the same `prelude/laws.craft` hash (`spec/rules.md` B.9).
5. Gate: the obligation statuses recorded in the interfaces meet the gate level `--require=LEVEL` (`spec/rules.md` G.4.5), counted over the whole program.

**Producing the executable.** After the checks pass, `craft` invokes the target C99 compiler and linker on the program's `.c` files. libcraft, and a runtime binding such as the GC, thread or OS binding (`spec/language.md` §11.4, `spec/concurrency.md` §1), is linked only when it is selected and used by a unit of the program (the "linked" rule above). The link step first generates the C file defining `sc_program_init` for the linked set and compiles it with the program. The C compiler and its options are chosen by the user; `craft` passes the options that the lowering requires (`spec/language.md` §4.1 float policy, the floating-point flags below, the include paths of `cinclude`). The thread binding is chosen with `--thread-binding=c11|posix|single|PATH` (default from the target preset, `single` as the fallback); the interface every binding implements is in `spec/bindings.md` (§2 for the thread binding), and a binding built for another interface version fails at link with E406. Using any OS-binding module links a thread binding as well, `single` when nothing else is selected.

**Floating-point flags.** The lowering keeps `#pragma STDC FP_CONTRACT OFF` (`spec/language.md` §4.1), but GCC ignores the pragma and Clang's C default contracts within a statement, so the pragma alone does not give one IEEE operation per operator. The driver therefore passes flags per C compiler family, identified from the predefined macros recorded in the configuration:

| Family (C compiler macro) | Flags |
|---|---|
| GCC, Clang (`__GNUC__`, `__clang__`) | `-ffp-contract=off` |
| MSVC (`_MSC_VER` at least 1930, Visual Studio 2022 17.0) | `/fp:precise`, and never `/fp:contract` (from 17.0 `/fp:precise` generates no contractions by default) |
| MSVC (`_MSC_VER` below 1930) | `/fp:strict`, the only mode in which contraction cannot occur there |

- The flags are recorded in the configuration hash (above), so a different compiler or version rebuilds.
- **Refused options.** If the options given to the C compiler (the command line, the user's flags, the target file) contain an option that breaks IEEE semantics, the driver stops with the build error **E409**, naming the option and `spec/language.md` §4.1: `-ffast-math`, `-Ofast`, `-funsafe-math-optimizations`, `-ffinite-math-only`, `-fassociative-math` and `/fp:fast`. They break language semantics (for example `NaN != NaN` and the float `PartialEq` of), not only reproducibility, so no opt-out exists.
- **Relaxed units.** A unit whose first item is `pragma(fp(contract));` or `pragma(fp(reassoc));` is compiled with the driver's relaxed set for its family instead of the strict flags above: `-ffp-contract=fast` for `contract`; for `reassoc` additionally `-fassociative-math -fno-signed-zeros -fno-trapping-math` (GCC, Clang); MSVC `/fp:contract` for `contract`; MSVC has no matching set for `reassoc`, so that pragma is E410 there, and a compiler of no known family is E410 for both. The driver owns this set; user flags that ask for it are still E409. The relaxed set is recorded per unit in the configuration hash. Generic instantiations emitted into a relaxed unit's C file are placed in a separate strict C file (`spec/language.md` §4.1).
- **SIMD lowering.** The target-file key `simd` is `portable` (default: C99 structs and loops) or `vector_size` (the GCC/Clang extension, a target extension listed in the build report). `target_features` attributes are lowered only for the GCC and Clang families; elsewhere they are E410. The key is recorded in the configuration hash.
- **Unknown compiler.** For a C compiler of no known family the driver cannot pass a flag; it builds and writes a warning in the build report: "floating-point contraction not controlled: results may differ from the IEEE semantics of §4.1". The refused-option check still applies to the options it recognises.

**libcraft build and platform support.** libcraft is built with **one function per object file**, so an archive pulls in only what a program uses (`spec/bindings.md` §1.6). The link step also adds libcraft's freestanding `memcpy`, `memmove`, `memset` and `memcmp` unless the target file's `c_mem` is true, and requires the platform hooks `sc_platform_trap` and `sc_platform_abort` (supplied by libcraft on hosted targets, by the user or board support package on freestanding ones; a missing hook is E406; `spec/bindings.md` §6). The build report lists "constant time: best effort" for a program that uses `hash.ct_eq`, and the math binding in force.

**Exit status.** The exit status follows `spec/rules.md` D.2: 0 when every unit compiles and every program check passes, 1 when a check or an obligation fails, is open, or is below the gate level, and 2 for input errors (a missing file, an unreadable interface, a C compiler or linker failure).

**`craft test`.** `craft test [UNIT...] [--filter=SUBSTR]` builds each named unit (default: the unit of the current directory's main file) in **test mode** and runs its `test "name" {... }` items (`spec/lib/test.md`). Test mode is a field of the target configuration: `test` items are compiled only in test mode, so they never appear in the interface or output of a non-test build, and the interfaces of a test build are distinct from those of a normal build (they differ in the configuration hash). A test is identified as `unit-path::name`; `--filter` keeps the tests whose id contains the substring. Duplicate names in one unit, a non-literal name and a `test` item that is not at item level are E211, E212 and E213.
- **Isolation.** On hosted targets with process support (`HAS_PROCESS`), each test runs in its own child process: the test binary re-executes itself with the hidden option `--sc-run-test=ID`. The parent reports each test as **pass**, **fail** (the trap message with its location, or the recorded `expect` failures) or **crash** (killed by a signal); an optional `--test-timeout=MS` kills a child that runs too long. `--no-isolate` runs the tests in one process, for debugging.
- **Without process support** (or with `--no-isolate`), the tests run in order in one process: non-fatal failures are reported in place and the run continues; a trap ends the run, and the tests after it are reported **not run**.
- **Exit status** follows `spec/rules.md` D.2: 0 when every selected test passed, 1 when a test failed or crashed, 2 for input errors.
