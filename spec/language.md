# Craft Language Specification

This document specifies the Craft language. The normative companion documents listed below govern the areas they cover; this document states each such area and points to the companion.

Companion documents:
- `grammar.md`: the complete lexical and syntactic grammar (normative for syntax).
- `bindings.md`: the C contracts of the libcraft bindings (thread, OS, GC, math, platform hooks): header naming, ABI markers, status codes, capability C macros, linking and initialisation (normative).
- `requirements.md`: protocols (REQ-n), functional protocols (FR-n.m), acceptance criteria (AC-n.m), and design rules.

Normative companions: `borrow-checker.md` (§10), `rules.md` (§9.9), `type-inference.md`, `generics.md`, `control-flow.md`, `errors.md`, `memory.md`, `concurrency.md`, `dyn.md`, `modules-and-tooling.md`, `bindings.md` (the C interfaces of the libcraft bindings). Where a companion and this document disagree, the more specific rule governs; a disagreement is a defect to be fixed. See `spec/README.md` for the normative map and reading order.

## 0. Conventions

### 0.1 Scope
Everything in this document is part of the language unless it is explicitly marked as library or runtime behaviour.

### 0.2 Normative terms
- **must** and **is an error**: a conforming implementation rejects the program at compile time with a diagnostic from §15.
- **is undefined**: behaviour the language does not define. It can occur only inside `unsafe` (§12), or in a build that disables the run-time bounds checks with `--f-disable-boundscheck` (§4.3, §14.1).
- **may**: permitted, but not required.

### 0.3 Lowering target
Every Craft program is translated to conforming C99 (C99 §4p7) targeting hosted or freestanding C99 implementations with two's-complement integers and IEEE-754 `float` and `double` (design rule 5 of `requirements.md`). The translation needs nothing beyond the C runtime startup (crt) and the platform hooks of §14.4. Where this document says a construct lowers to C, the translation preserves the behaviour stated here.

**Freestanding assumptions.** A freestanding C99 implementation (C99 4p6) guarantees only the headers `<float.h>`, `<iso646.h>`, `<limits.h>`, `<stdarg.h>`, `<stdbool.h>`, `<stddef.h>` and `<stdint.h>`; the generated C stays within them. Three things outside that set are assumed, and each has one stated provider (`spec/bindings.md` §6, `spec/modules-and-tooling.md` §5): (1) the C compiler may emit calls to `memcpy`, `memmove`, `memset` and `memcmp` whatever the source says, so libcraft ships freestanding implementations that the link step adds unless the target file says the toolchain provides them (`c_mem`); (2) the trap routine of §14.4 calls `sc_platform_trap` and `sc_platform_abort`, which libcraft supplies on hosted targets and the user or board support package supplies on freestanding ones (a missing one is the link error E406); (3) `<setjmp.h>`, `<stdio.h>`, `<stdlib.h>` and `<time.h>` facilities are used only by library items that declare the matching target capability (`c_setjmp`, `c_stdio`, `c_stdlib`, `c_time`), and using one without it is E214 at the use. The math functions of `std/math` use the selected math binding (`--math-binding`): hosted presets default to the platform libm, while `--math-binding=core-math` uses libcraft's bundled plain-C99 CORE-MATH code and needs no libm.

A dynamic file (`spec/dyn.md`) needs libcraft runtime services (the collector, `Dyn` dispatch, and a name table for the host API); it is in the platform-binding tier below and is the one stated exception to design rule 5's ban on runtime type information (`spec/dyn.md` §5).

The portability of the output has three tiers:
- **Core Craft.** A program that declares no foreign function, uses no `cinclude`, and links no libcraft platform binding lowers to C99 whose behaviour depends on no unspecified, undefined, or implementation-defined behaviour beyond the target assumptions above and the sizes and alignments of §14.3. Such output behaves the same on every C99 implementation that meets those assumptions. It is not claimed to be *strictly* conforming in the sense of C99 §4p5, because the two's-complement and IEEE-754 assumptions and `<stdint.h>` exact-width types are themselves implementation-dependent.
- **Foreign code.** A program that declares foreign functions (§13.3) or uses `cinclude` (§3.3) is as portable as the C it calls. The Craft side of each call is translated as above; whether the called function exists and what it does are properties of the platform, not of Craft.
- **libcraft platform bindings.** The optional library libcraft is linked only by programs that use it, and its portable part is C99. A binding is selected by the build's *target configuration* (a preset or target-description file with option overrides: `--gc-binding`, `--thread-binding`, `--os-binding`; `spec/modules-and-tooling.md` §5) and is *linked* when it is selected and used by some unit; use of an OS-binding module implies use of a thread binding. Its platform bindings (the garbage collector, §11.4; threads and atomics, `spec/concurrency.md` §1) are platform-specific and are outside the core guarantee; a program that uses one is as portable as that binding. A binding may use C11 or platform APIs internally, but it is compiled separately and its interface header is C99, so the generated code of every program stays C99 and never includes `<threads.h>`, `<stdatomic.h>`, or `<pthread.h>`. The thread binding's interface (`craft_thread.h`) is fixed in `spec/bindings.md` §2 (every binding's C contract is `spec/bindings.md`).

**Target extensions.** These constructs cannot be expressed in C99: over-alignment (`pragma(align(N))` with `N` above the largest standard alignment), `pragma(packed)`, inline assembly (`asm`, inside `unsafe`) (`spec/memory.md` §3), the extension lowering of `vec(T, N)` (§4.2), and the item attributes `target_features`, `section`, `naked`, `interrupt`, `weak` and `used` (§3.1). They are the only constructs whose generated code goes beyond C99. They lower through the target's extension (`_Alignas`, a packing attribute, the compiler's `asm` form, `vector_size`, a function attribute), each use is listed in the build report, and a target without the extension rejects them (E410); the optimisation hints `cold` and `hot` are dropped instead. An attribute never changes the meaning of safe code, only layout, placement and optimisation. A program that uses none of them stays within the tiers above.

## 1. Lexical structure

### 1.1 Source text
- Source files are UTF-8 text. A byte order mark at the start is ignored.
- Line endings are LF or CRLF.
- Identifiers are ASCII letters, digits, and underscores, and do not begin with a digit.

### 1.2 Comments
- `// text` runs to the end of the line.
- `/* text */` does not nest.

### 1.3 Statements
Statements end with `;`. A block-bodied statement needs no `;`, except where a function literal is the right-hand side of a `const` binding (§6.3). Whitespace separates tokens and is otherwise insignificant.

### 1.4 Keywords
**Reserved words.** A reserved word cannot be used as an identifier anywhere:

`alignof`, `as`, `asm`, `break`, `const`, `continue`, `defer`, `else`, `enum`, `extern`, `false`, `fn`, `for`, `goto`, `if`, `in`, `match`, `null`, `or`, `pub`, `quote`, `return`, `scope`, `sizeof`, `spawn`, `start`, `static`, `struct`, `test`, `true`, `type`, `union`, `unsafe`, `use`, `var`, `when`, `while`

Each has one meaning:

| Word | Meaning |
|---|---|
| `const`, `var` | bindings and globals (§6.1, §6.4); `const` is also the type qualifier (§4.7) and introduces `const n` parameters (§9.8) |
| `fn`, `return` | functions (§6.3, §8.7) |
| `if`, `else`, `while`, `for`, `in`, `break`, `continue`, `match` | control flow (§7.7, §8); `else` also continues a `when` form (§3.4) |
| `goto` | allowed only inside an `unsafe` block (§8.6) |
| `defer` | block-scoped `defer { ... }` and error-exit `defer (e) { ... }` (§8.8) |
| `unsafe` | unsafe blocks, `unsafe fn`, and `unsafe implement` (§12) |
| `struct`, `enum`, `union`, `type` | type declarations (§4.3a, §4.3b, §6.5); `type Name = T;` is a type alias, and `type NAME;` inside an `extern "C"` block declares an opaque foreign type (§13.3). `type` is also the kind of a type parameter, `T: type` (§9.8) |
| `extern` | foreign blocks `extern "C" { ... }` and exports `pub extern "C" fn` (§13.3, §6.8) |
| `pub` | the visibility keyword (§6.6) |
| `use` | named imports `use name = include(...)` and `use name = cinclude(...)` (§2.1, §3.3), and closure capture lists `(params) use [...]` (§7.6) |
| `as` | explicit conversion (§4.8) |
| `true`, `false`, `null` | literals (§5) |
| `static` | the program-long lifetime, used as a lifetime argument (`str(static)`, `ref(static, T)`; §4.4, §10.9); it cannot be declared as a lifetime parameter |
| `when`, `quote` | special forms with their own syntax (§3.4, §3.5), not compile-time functions: they are not declared in the prelude, cannot be named as values, passed, or shadowed, and are never written with a call's argument list alone |
| `scope`, `start`, `spawn` | structured concurrency (`spec/concurrency.md` §2) |
| `or` | `T or E` result type sugar and `expr or fallback` (`spec/errors.md` §2) |
| `test` | the discharge mode `by test(D)` (§9.9) and the unit-test item `test "name" { ... }`, recognised only at the start of an item; the runner and assertions are in `std/test` (`spec/modules-and-tooling.md` §2). The two uses never occur in the same position |
| `asm` | inline assembly `asm("...")`, a statement allowed only inside an `unsafe` block. It is a target extension outside core C99 (§0.3): its operand syntax is the target compiler's, each use is listed in the build report, and a target without an `asm` form rejects it (`spec/memory.md` §3) |
| `sizeof`, `alignof` | the size and alignment queries `sizeof(T)` and `alignof(T)`: language forms with a type argument and a `usize` result (§7.1). Sizes and alignments of C types are implementation-defined (§14.3) |

- `own`, `ref`, `mut`, `ptr`, `gc`, `slice`, `slice_mut`, `array`, `str`, `dyn_ref`, `dyn_mut`, and `dyn_own` are not keywords. They are builtin type constructors (§4.2), and like every prelude name no item may be declared with them (§13.1).
- `case`, `do`, `let`, `impl`, and `trait` are not keywords; a diagnostic for `let` or `impl` at the start of a statement or item names the Craft form (`const`/`var`, `implement`).

**Contextual words.** A contextual word is an ordinary identifier except in the positions listed; it may be used as a name elsewhere:
- `protocol`, `implement`: at the start of an item (§9.9).
- `theorem`: at the start of an item and inside a `protocol` or `implement` block, the declaration positions of §9.9.
- `comptime`: immediately before `fn` in a function declaration, after an optional `pub`: `comptime fn name(...)` names a compile-time function (§3.1). Elsewhere it is an ordinary identifier.
- `macro`: at the head of a declaration, `macro name(...) -> R { ... }`: a checked synonym of `comptime fn` that may not return `prop` (§3.1). Elsewhere it is an ordinary identifier.
- `requires`, `ensures`, `by`: after a function signature or in an implementation (§9.9). `old` is recognised only inside `ensures`.
- `decreases`: in a `while` or iterator-`for` loop header (§8.5).
- `diverges`: in the result position of an `fn` signature, in place of `-> type` (§6.3, §8.2).
- `where`: after a signature, a protocol head, or an implementation head (§9.8, §9.9).
- `timeout`: immediately after `scope` (`scope timeout(d) { ... }`, `spec/concurrency.md` §2), and as an arm operation inside `select`.
- `select`: at the start of an expression or statement when followed by `{` (`spec/concurrency.md` §5.5); `cancelled` as an arm operation inside `select`.
- `list`, `map` are ordinary identifiers in every file (the former literal prefixes were removed by grammar simplification Tier 2; dynamic literals use `[...]` and `{...}`, `spec/dyn.md` §3).
- `pragma`: at the start of an item, as a file or item pragma (§3.1). The pragma names `dynamic`, `comptime_type_args`, `packed`, `align`, `non_exhaustive`, `no_copy`, `fp`, `no_restrict` and `target_features` (and the reserved pragma names of §13.1) are recognised only inside `pragma(...)`.
- `exists`, `forall`: as quantifiers `exists(x: T, P(x))` and `forall(x: T, P(x))`, only when the word is immediately followed by `(`. Both are also prelude names (E209), not keywords, so no other declaration of them exists.
- `typeof`: in a type position, only when immediately followed by `(`: `typeof(e)` is the type of the expression `e` (§4.2). Elsewhere it is an ordinary identifier.
- `vec`, `mask`: in a type position, only when immediately followed by `(`: the SIMD types `vec(T, N)` and `mask(N)` (§4.2). Elsewhere they are ordinary identifiers (`use vec = include(std/vec.craft);` is unaffected).
- The duration suffixes `ms`, `s`, `m`, `h` are part of a duration literal token (§5), not identifiers.

### 1.5 Literals and `$`
Literal forms are defined in §5.

The character `$` is the splice token. It has no other meaning in Craft.
- `$` followed immediately by an identifier, with no space, is one token, `$name`. It is valid only inside the token tree of a `quote_form` (§3.5). A `$` anywhere else, including outside a quote in compile-time code, is an error.
- `$name` is the only splice form. `name` must be a parameter or a `const` binding of the enclosing `comptime fn` whose value is a token (of any refined category, §3.5), a `[]token` in a sequence position (§3.5), or a compile-time constant (§3.2); any other name is an error at the quote. A computed splice is written by binding the value to a `const` first. There is no `$(expr)` or `${expr}` form.
- A `$` not followed by an identifier is an error. Because `$` has no other use, no escape for a literal `$` is needed; a `$` inside a string or character literal is an ordinary character.
- A splice is replaced by the syntax or constant it names. What follows it binds as it would after any primary expression: `$block(x)` calls the spliced expression, and `$t.len` reads a field of it.
- Splicing is hygienic for names and for safety context (§3.5).

## 2. Program model

### 2.1 Translation unit and modules
- **One file, one unit.** Every Craft source file is a module and a translation unit (also called a unit): it is compiled once, to one C file and one interface (below). An item belongs to the unit of the file that declares it, wherever it is used. "The unit that declares T" (§6.6, §6.7, §9.9, rules.md B.2, H.3) means that file.
- **Imports, not merging.** `include(file)` and `use name = include(file)` (§3.3, `spec/modules-and-tooling.md` §1) import another module. They make the imported module's `pub` items visible, unqualified for `include` and under the qualifier `name` for `use`. Nothing is pasted or merged: the imported module's private items stay invisible, and its definitions are not compiled again into the importer. C headers are not imported this way: `cinclude(file)` or `cinclude("file")` brings their declarations in as foreign declarations (§3.3, §13.3), and `use name = cinclude(file)` does so under a qualifier.
- **Interfaces.** Compiling a unit produces its interface, a file the compiler reads when another unit imports it. The interface lists:
  - every `pub` declaration with its full signature (types, lifetimes, contracts);
  - the checked bodies (as checked syntax trees) of every `pub` generic function, method and type, every `pub` `comptime fn`, and every `pub` function that the proof checker may unfold (a `pub` function that passes C.5 of rules.md), so that importers can instantiate, expand and unfold them;
 - every protocol's `out` parameter mask (rules.md H.2), so importers keep the functional dependency and the input-tuple coherence check;
 - every implementation the unit writes, with its protocol, its full argument tuple and its parameters (rules.md H.2, H.3), including `Drop`, `unsafe implement Send/Sync` and the determining protocols, and the `may_dangle` parameter bitmask of every `Drop` implementation (`spec/borrow-checker.md` §10.4);
  - every `pub` law with its proposition and status, and its assumption set (rules.md C.6);
  - the hash of the unit's source, and the hashes of the interfaces it was compiled against (so that a stale interface is detected, `spec/modules-and-tooling.md` §5).
  The interface format is an implementation detail; its contents are not.
- **Order.** A unit is compiled after every unit it imports. Import cycles are error E202, which names the cycle. Each imported file is loaded once per program, however many units import it.
- **Visibility and linkage.** Every top-level item is private to its unit unless it is marked `pub` (§6.6). A `pub` item is visible to importing units and lowers to a C name with external linkage; a private item lowers to a `static` C name. C names are given by §6.8. Two units that both emit an external definition of the same C name are a link error, reported with both units named.
- **Program checks.** Checks that need more than one unit run over the interfaces when the program is linked: coherence of implementations (rules.md H.2, H.3), the uniqueness of `pub` C names, the body hashes of laws that unfold functions of other units, the prelude hash, and the gate over the whole program. A program is the set of units reachable by imports from the unit that defines `main`. A conforming implementation performs these checks before it produces an executable; how units are compiled, when an interface is stale, and how the program is linked are given in `spec/modules-and-tooling.md` §5.

### 2.2 Processing order
A translation unit is processed in this order:
1. Read the source. No text is substituted.
2. Lex into tokens (§1).
3. Parse, resolve names, and expand compile-time calls in an interleaved phase (§3.2, §3.5): parse items, statements, and expressions into a syntax tree; whenever a `when` form (§3.4) or a call resolving to a `comptime fn` in scope is encountered, evaluate it under the interpreter in source order and splice the returned syntax node into the enclosing tree.
4. Check and infer types via the Step-4 obligation solver (`spec/type-inference.md`, §4 to §9), including the signatures of protocols and implementations (§9.9). Each `typeof(e)` type (§4.2) is resolved here: `e` is type-checked, never run, and the form is replaced by `e`'s type.
5. Check ownership and borrows (§10).
6. Check unsafe boundaries (§12).
7. Check laws, contracts, implementations, and proofs (§9.9).
8. Lower to C99 and emit, together with the unit's interface (§2.1).

Steps 3 and 4 are not two passes over the whole unit; they run on demand. Expanding a compile-time call can need types: a refined syntax argument (`expr`, `type`,...) is parsed in its category, `eval(e)` and a `when` condition evaluate a typed expression, and a type constructor's arguments are typed terms. When an expansion needs the type of an item, signature or constant, that item is checked first (step 4 for that item only), and the expansion resumes with the result. Generic bodies are checked once at their definition (§9.8) and are never re-expanded at instantiation. A demand that leads back to the expansion that raised it (an item whose type depends on the output of a `comptime fn` that needs that type) is a cycle and is error E606, naming the items in the cycle. Expansion results are spliced in source order, so the meaning of a unit does not depend on the order in which demands are served. **Visibility.** Compile-time code sees the items of its own unit declared before the point where it is evaluated, plus every imported item; signatures and run-time bodies see every item of the unit wherever it is declared.

There is no preprocessing phase (REQ-1). The checks that need the whole program run afterwards, when the program is linked (§2.1, `spec/modules-and-tooling.md` §5).

### 2.3 Entry point
A program begins execution at `main`. Two forms are accepted:

```
fn main() -> void { ... }
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 { ... }
```

The second form receives the command-line arguments. The lifetime of `argv` is inferred and covers the whole of `main`. In C99 output both forms lower to `int main(int argc, char **argv)`, and the first statement of the generated `main` is `sc_program_init(argc, argv);` (§2.4). For the second form, the generated `main` then copies the C argument vector into an automatic array (a C99 variable-length array of `argc` elements, at least one) of `uint8_t *`, converting each `char *` element by value with an explicit cast, and builds the `argv` slice over that array with length `argc`, converted to the slice's length type. The copy is needed because reading the `char *` objects of C's `argv` through a `uint8_t *` lvalue would violate the C99 aliasing rules (6.5p7); converting each pointer value is defined (6.3.2.3p7), since `char` and `uint8_t` have the same alignment. The copy uses no heap allocation. The returned `i32` is the exit status. A `void` `main` returns 0 from the same `int main(int argc, char **argv)` after its body.

### 2.4 Linking and ABI
- Functions with C linkage (§13.3) use the C calling convention of the target.
- Owned and borrowed pointers have the same representation as the raw pointer they wrap, except when the pointee is a function type: `ref(a, F)`, `mut(a, F)`, `own(F)` and `gc(F)` with `F` a function type are closures and lower to the structs of §9.5. Slices, `str` and trait objects are the structs of §4.3, §4.4 and `spec/generics.md` §5. Ownership and borrow constructors do not appear in the ABI otherwise.
- Fixed-width integer types have the representation of the C99 types of the same width from `<stdint.h>`.
- The lowering of `main` is given in §2.3.
- **Program initialisation.** The link step (`spec/modules-and-tooling.md` §5) generates one C99 file defining `void sc_program_init(int argc, char **argv)`, which calls in a fixed order the initialiser of every linked binding: the GC binding's `sc_gc_init()` first (§11.4), then the thread binding's `sc_thread_init()` (`spec/bindings.md` §2.4), then the OS binding's `sc_os_init(argc, argv)` (`spec/bindings.md` §3.5), in the order of `spec/bindings.md` §1.7; parameters a linked set does not use are cast to `void`. An initialiser that fails traps with the routine of §14.4 before any user code, naming the binding (for example `startup: OS binding init failed: out of memory`), with the exit status of §14.4. There is no teardown sequence (no `atexit`), consistent with.
- **Hosts other than `main`.** For a library used from a C host, or a dynamic file embedded as in `spec/dyn.md` §4, `sc_program_init` is an exported, stable entry that the host should call first (otherwise, for example, `os.args()` is empty). Every binding also initialises itself lazily on first use, so a host that never calls it still works.


## 3. Compile-time evaluation

Craft has no preprocessor. Work done before run time is written as compile-time calls and compile-time code.

### 3.1 Compile-time calls
A compile-time call has the form `name(args)`, with no `@`. A builtin compile-time function is declared in the prelude with `comptime fn name`, as a user one is. The compile-time conditional `when` (§3.4) and the quotation `quote` (§3.5) are special forms, not calls; they are listed in the table below for comparison with C only. A name cannot be both a runtime function and a compile-time function in one scope; that is an error. The one exception is a law and its proof def, which are one entity and share a name (see below).

**Intrinsic declarations.** The prelude is real, parsed Craft (`prelude/ints.craft`, `prelude/laws.craft`, `prelude/c99.craft`), and so are the other compiler-provided units. A `fn` or `comptime fn` declaration written with `;` in place of its body is an *intrinsic declaration*: the compiler binds it by unit and name to a behaviour that has no Craft body (`include`, `error`, `eval`, `box`, `drop`, `swap`, the `std/meta` queries). It is legal only in a **compiler-provided unit**: the prelude (`prelude/*`), `std/meta`, `std/target` and `std/setjmp` (the list is in `spec/modules-and-tooling.md` §5). Anywhere else it is E116. The declared signature is normative and is type-checked like any other; an intrinsic declaration the compiler does not implement is an error when the unit is built. In a compiler-provided unit a constant may likewise be declared without an initializer, `pub const NAME: T;`: an *intrinsic constant* whose value the compiler supplies (the target configuration, for `std/target`); its type is mandatory, and the declaration is E116 anywhere else. `extern "C"` declarations are unaffected. A compiler-provided unit keeps its interface and hash like every unit, and its non-intrinsic helpers are ordinary Craft beside the intrinsic declarations.

**Intrinsic type declarations.** In a compiler-provided unit, `pub struct JmpBuf;` (a `struct` with `;` in place of the field list) is an *intrinsic type declaration*: the compiler gives the type its representation and its implementations by unit and name (`JmpBuf`: `Zeroable`; not `Copy`, `Send` or `Sync`; no `Drop`; lowered to a C struct wrapping `jmp_buf`), and the type can be used like any struct, for example as an argument of `Atomic(T)` or `Task(s, R)`. `struct S;` does not collide with the unit struct `struct S {}`, which has braces. The form is legal only in a compiler-provided unit; elsewhere it is E116. `std/setjmp` is on the list of compiler-provided units above.

| Call | Meaning | C equivalent |
|---|---|---|
| `include(file)`, `include(./file)`, or `include("file")` | Import the Craft module `file`: its `pub` items become visible in this unit (§2.1). No text is pasted, and the module is compiled as its own unit. | `#include "file"` (quoted form) |
| `cinclude(file)`, `cinclude(./file)`, or `cinclude("file")` | Brings a C header in as foreign declarations (the C types are mapped by §13.2). The bare form searches like `<file>`; the relative and quoted forms search like `"file"`. | `#include <file>` or `#include "file"` |
| `when (cond) { ... } else { ... }` | Special form (§3.4): keep the first branch whose condition holds. | `#if`, `#else` |
| `error("msg")` | Stop compilation with `msg` at the call site. | `#error` |
| `file()` | The file name, as a `str(static)` literal: the path relative to its search root (the project root, or the `-I` directory it was found through), `/` separators, never absolute. Which position it denotes is the position rule of §3.5. | `__FILE__` |
| `line()` | The line number, as a `u32` literal; the position rule of §3.5 applies. | `__LINE__` |
| `pragma(...)` | A compiler directive with a fixed placement; see the pragma table below. An unknown pragma is an error. | `#pragma` |
| `comptime fn name(params) -> R { ... }` | Defines a compile-time function, run by the interpreter. | function-like `#define`, typed |
| `quote { ... }` | Special form (§3.5): builds a `token` inside compile-time code. `$x` splices a token or constant into it. | none |

**Pragmas.** A pragma is a directive, not a call: its argument is a fixed name, optionally with constant arguments, and it is never evaluated as an expression. Every pragma has exactly one placement:
- **File pragma:** written as `pragma(name);`, and it must be the first item of the file. It applies to the whole file.
- **Item pragma:** written as `pragma(name)` with no `;`, immediately before the item it applies to. Several item pragmas may precede one item. Comments may come between a pragma and its item; no other item may. It applies to that item only.

| Pragma | Placement | Target | Meaning |
|---|---|---|---|
| `dynamic` | file | the file | The file is a dynamic file (`spec/dyn.md` §3). |
| `comptime_type_args` | item | a type constructor: a `comptime fn` definition whose result is `type`, or a generic `struct` or `enum` declaration with value parameters | That one constructor accepts compile-time calls in its value arguments (§4.2, rules.md G.5). The opt-in is named by the constructor it precedes, so it never applies to any other constructor; the proof report lists it. |
| `packed` | item | a `struct` declaration | No padding between fields (`spec/memory.md` §3). |
| `align(N)` | item | a `struct` declaration | Alignment at least `N`, a power of two given as a compile-time constant (`spec/memory.md` §3). |
| `non_exhaustive` | item | an `enum` declaration | The enum may gain variants later. Outside the declaring unit (§2.1), a `match` on it needs a `_` arm (§8.4, E322); inside the unit exhaustive matches are allowed. Constructing variants and `==` are unaffected. |
| `no_copy` | item | a `struct` or `enum` declaration | The type is not `Copy` even when its fields are, so it is move-only (§9.8). It implies no `Drop`; `Zeroable`, `Send` and `Sync` are unaffected. |
| `may_dangle(P,...)` | item | an `unsafe implement` of `Drop` | The named type parameters of the implementation may dangle when the type is dropped (`spec/borrow-checker.md` §10.4). Every `P` is a type parameter of the implementation and appears in no `where` constraint of it; a violation is E505 (§9.8, `spec/generics.md` §4). |
| `fp(contract)`, `fp(reassoc)` | file | the file | Relaxed floating-point evaluation for the functions written in this file (§4.1). |
| `no_restrict` | item | an `fn` declaration | No `restrict` qualifier on this function's parameters (§13.3). |
| `inline` | item | an `fn` or method declaration | A C `inline` hint. For a `pub` function or method with a body that the interface body codec supports, the body is recorded in the `@inline` interface section and emitted as a `static inline` definition in each importing unit that calls it, allowing cross-unit inlining and C compiler builtin recognition (for example `std/math`'s system libm wrappers lowering to hardware `sqrt`). The declaring unit keeps an external definition for callers that do not inline it. |
| `target_features("f",...)` | item | an `fn` declaration | The function may use the named ISA features; calling it is `unsafe` unless the build target guarantees them (§4.2). A target extension (§0.3). |

A pragma written in a placement or before a target that its row does not allow is an error, and so is a pragma not in the table. A pragma written twice for one target is an error. Pragmas are not inherited: a pragma on a `struct` does not apply to the structs of its fields.

A `comptime fn` whose result type is `prop` is a proof def. It is checked by the checker (§9.9) and never run, and it may share its name with its `law`.

Constants are not defined with a string form. Use `const NAME: T = expr;` (§6.4).

**Three heads, one mechanism.** `comptime fn` is the canonical declaration of a compile-time function (§9.8). `macro` and `theorem` are surface heads over the same mechanism, and are syntax only: the checker, the report, `judge` and `spec/rules.md` see the canonical form.
- `comptime fn name(params) -> R { ... }` declares a compile-time function of any result kind: a refined `token` (`expr`, `stmt`, `decl`, `pattern`, `block`), a `type`, a `prop`, or a value (`i32`, `str`, `[]u8`, ...). A `prop` result is a proof def; it may share its name with its `law`. The `;` form is an intrinsic declaration, legal only in a compiler-provided unit (E116 elsewhere); rest parameters are allowed here only (E117); `unsafe` is not available. `comptime` is a contextual word (§1.4).
- `macro name(params) -> R { ... }` is a checked synonym of `comptime fn`: its call is replaced by its result. It may not return `prop` (E112, which names `theorem`) and may not be body-less (a body-less macro is E116, which names the canonical form).
- `theorem name(params) -> P [by mode] (; | block)` (§9.9) declares a proposition and, when it has a body, its proof def. A body implies `by proof`; a body with any other mode is E515. With no body and no mode the theorem is open.
The old spelling `fn @name(...)` is not part of the language (it is rejected by the lexer). The canonical proof-def form `comptime fn name(params) -> prop { ... }` stays legal. There is one mechanism, not two: a macro is a compile-time function whose call is replaced by its result; a theorem is a compile-time function checked against a proposition. The result type decides what happens to a call (§3.5). C macros (§3.3) are unrelated and are always written "C macros" here.

### 3.2 Evaluation
`comptime fn`, `macro` and `theorem` are surface heads over one mechanism (§3.1): one compile-time function, run by the interpreter when the result is not a `prop` and checked by the checker when it is.
- Compile-time code is written in Craft, possibly a subset of it. The Craft compiler contains an interpreter that runs it.
- A compile-time value is a type, an integer or `bool` constant, a `str`, a syntax node, a `prop` (§9.9), the prelude existential pair (§9.9), or a struct, enum variant (§4.3b), fixed array, or read-only slice built from compile-time values. Floating-point values are not part of the compile-time subset; a float in compile-time code is an error. **Float constants.** One narrow form is not compile-time code in this sense: a *float constant expression*, built only from floating literals, translated float C macro constants (§3.3), other float constants, unary `-`, the binary operators `+ - * /` on operands of one float type, and `as` between `f32` and `f64` or from an integer constant. The compiler folds it with the IEEE 754 semantics of §4.1 (round to nearest, ties to even, each operation in its operand type), not with the interpreter. Float constant expressions may initialize a top-level `const` or `var` of type `f32` or `f64` (or an aggregate of them, §6.4) and appear wherever such a constant is used at run time. They may not reach the interpreter: a float constant used in `comptime fn` code, in a `when` condition, in a type argument, in a pattern, in an array length, or in a proposition is E603.
- **No I/O.** Compile-time code performs no I/O. The only files a compilation reads are its sources, the interfaces of imported units, headers named by `cinclude`, and files named by `std/meta`'s `embed`/`embed_str` (`spec/modules-and-tooling.md` §5, `spec/lib/meta.md` §5.4).
- **Computed strings and arrays.** A compile-time function may compute a `str` (built with the string facility of `std/meta`, `spec/lib/meta.md` §5.7) or a `[N]u8`, and return it, for example as the value of a top-level `const` or of a spliced constant. When the value reaches run-time code it is **materialised as a static array**: a `str` is a `str(static)` over a `static const` byte array of exactly its length, with **no implicit NUL** (a C string is made with `cstr` of `std/str`); a `[N]u8` is a `static const` array of `N` bytes (the same lowering as an `embed` result, `spec/lib/meta.md` §8). There is no length limit apart from the fuel budget. The string facility, `meta.ident` and the token inspection functions are usable only in compile-time code (`comptime fn` bodies, `eval`, `when` conditions, and top-level `const` initialisers evaluated at compile time) and are deterministic.
- **Deterministic iteration (CR-8).** Compile-time code that iterates a `Map` or `Set` always sees insertion order, which is also the order of run-time iteration (§4.5). Compile-time code has no clock, random source, environment, network or process access. Two builds of one source therefore produce byte-identical output.
- **Syntax from text and compile-time evaluation.** A compile-time function may turn a computed `str` into syntax with `meta.parse(text, cat)` and evaluate one expression of a token with `meta.eval(t)` (`spec/lib/meta.md` §5.11). `parse` uses the same lexer and parser as source, with splices off and no intrinsic declarations; its failure is E614 at the call site. Parsed text is not a quote: names declared in it are hygienic (private to the expansion) and free names resolve at the macro's definition site, exactly as for a name written in a quote; `meta.ident` remains the way to make a caller-visible name. Each parse call registers a synthetic virtual file `<meta.parse:FILE:LINE:COL#N>` whose `N` is a deterministic per-call-site count, so the build stays deterministic and diagnostics on generated code name the generated position with the usual call-path notes. `eval` runs in the enclosing expansion's interpreter context: the same fuel budget, the same frame depth, and an eval-nesting limit (`--ct-eval-depth`, default 32; E616). An expansion's emitted syntax nodes, including duplicated splice trees, are bounded per outer expansion (`--ct-nodes`; E617). There is no language feature gate in v1, matching `embed`.
- **Compile-time-only types.** The types `type`, `token` (with its refinements), and `prop`, and any struct, enum, tuple or array that contains one at any depth, are *compile-time-only*. They can be declared anywhere (a `struct Field { ty: type,... }` is legal), but their values exist only in compile-time code: `comptime fn` bodies and parameters, `eval`, `when` conditions, and compile-time `const` initialisers. They have no C layout and are never lowered; they are trivially `Copy`, and have no `Drop`, `Send` or `Sync` implementation. A use at run time is E608: a run-time local, a run-time function parameter or result, a field of a type that is not itself compile-time-only, `sizeof` or `alignof` of one, an allocation of one, or an instantiation of a run-time generic with one. Run-time code may use a compile-time-only `const` only through a projection that yields a run-time value: `F.name` (a `str(static)`) or `F.index` (a `usize`) of a `Field` constant, for example; the constant itself never reaches C. Of the types of `std/meta`, `Field`, `Variant` and `Param` hold a `type` or an `ident` and are compile-time-only; `Location` holds only run-time values and is an ordinary type (§3.5).
- **Folded prelude intrinsics.** A call of a pure prelude intrinsic that the compiler folds, `T.min_value()` and `T.max_value()` of every integer type (§13.1), is a compile-time constant expression: it may appear wherever an integer constant is required, in a top-level `const` initializer (§6.4), an array length, a `when` condition, a type argument (`rules.md` G.5.1) and `comptime fn` code. It is not a pattern: a `match` pattern takes literals only (§8.4), so a call there is E114, and the comparison is written with a guard or an `if`.
- Compile-time calls are evaluated in source order within a translation unit.
- A failing compile-time call reports an error at the call site.
- Code produced by a compile-time call is type-checked and borrow-checked like any other code.
- Compile-time code runs under a fuel budget. When the budget is used up, compilation stops with a diagnostic naming the function. Running out of fuel is never success: in a proof, a test, or a type comparison it is reported by its own diagnostic from the E500 range (§15.3), and a type comparison that needs such a term is reported as "type not comparable" (§4.8).

### 3.3 Include
- `include` is a compile-time function, declared `comptime fn include` in the prelude. A call is written `include(...)`, with no marker at the call (§3.1).
- The argument of `include` may be a computed `str`, evaluated at compile time.
- An included file is a Craft module, compiled as its own unit (§2.1). Its conventional extension is `.craft`, and the extension is part of the name given to `include`: `include("libcraft/io.craft")`. Headers are not a separate language, so no `.h` or `.sh` form exists for Craft modules; the importer reads the module's interface (§2.1).
- `include(file)` makes the module's `pub` items visible unqualified; `use name = include(file)` makes them visible only as `name.item` (`spec/modules-and-tooling.md` §1). Two unqualified imports that make the same name visible are an error at the first use of that name, naming both modules.
- `include(file)`, `include(./file)`, and `include("file")` name Craft source; `cinclude(file)`, `cinclude(./file)`, and `cinclude("file")` name C headers, whose declarations are read as foreign declarations (§13.3). Craft source is never included with `cinclude`. A bare name is a path made of identifiers, `/`, `.` and `-`; a relative path begins with one or more `./` or `../` segments (`grammar.md`). Leading `./` segments are normalized away.
- **Search order (normative).** Both `include` and `cinclude` use the same two orders. The quoted form and the quoteless relative form (`./...`, `../...`) search the directory of the including file, then the `-I` directories in the order given, then the system directories. The bare form searches the `-I` directories in the order given, then the system directories. Every other mention of the search order in the specification refers to this bullet.
- **Style note.** Standard library imports use the bare form with the extension, `include(std/vec.craft)`: the bare form does not search the including file's directory first, so it cannot pick up a local `std/vec.craft`. Project files use the quoteless relative form, `include(./math.craft)` or `include(../common/util.craft)`; quoting the same path, `include("math.craft")`, remains equivalent and supported. The extension is part of the name given to `include` (above), so `include(std/setjmp)` is not a valid spelling. The toolchain's `std` directory is the first system directory, and `-I` can override it deliberately (`spec/modules-and-tooling.md` §5).
- `cinclude` runs a C99 preprocessor and declaration translator on the named C header, mapping C99 types, structs, enums, and function prototypes into Craft foreign declarations (§13.2, §13.3). C constructs that have no Craft foreign representation (such as function-like C macros or non-standard compiler extensions) are skipped or reported; a wrapper in libcraft handles those cases (§13.4).
- **Target of translation.** `cinclude` preprocesses and translates the header for the same target, with the same predefined C macros, `-D`/`-U` definitions and `-I` directories, as the C compiler that compiles the output. The build passes one configuration to both. A header translated under one configuration and compiled under another is a build error that the compiler cannot detect; the build report records the configuration used.
- **Object-like C macros.** After the header is preprocessed, each object-like C macro defined by it is translated by the form of its full expansion:
 - an integer constant expression (C99 6.6), including character constants and enumeration constants, becomes `const NAME: T = v;`, where `T` is the Craft type of the expression's C type (`int` is `c_int`, `unsigned long` is `c_ulong`, `int32_t` is `i32`, and so on, §13.2, §13.3) and `v` is its value computed with the target's C semantics. `EOF`, `O_RDONLY`, `SEEK_SET` and `INT_MAX` are of this form;
  - a single string literal becomes `const NAME: str(static) = "...";` holding its bytes without the terminating NUL (§4.4). Passing it to C needs an explicit C-string conversion;
 - a floating constant, or a float constant expression of floating constants (§3.2), becomes `const NAME: T = v;` with `T` the Craft float type of its C type (`double` is `f64`, `float` is `f32`; `long double` is not translated) and `v` folded as §3.2 states. `HUGE_VAL` and `FLT_MAX` are of this form when their expansion is a constant;
  - any other expansion (expressions with side effects or run-time values such as `errno`, `stdin` and `stdout`, types, keywords, and every function-like C macro) is not translated. Naming such a C macro in Craft is an error that names the C macro and its header and suggests the libcraft wrapper (§13.4).
 - A translated integer or string C macro constant is a compile-time constant: it may appear in `match` patterns and array lengths, and it lowers to its value, not to the C macro name. A translated float C macro constant is a float constant (§3.2): it lowers to its folded value and is not usable where the interpreter runs.
- The C output `#include`s every `cinclude`d header, in the same form and order (§13.3). The header, not the compiler, provides the C declarations of the names it declares: the compiler emits no prototype, struct, enum, or typedef of its own for them, so the generated code and the C compiler see one declaration of each name. The C compiler must find the header with the same search directories that `cinclude` used; the build passes the `-I` directories through.
- Note: Zig's `@import` names modules from the build graph. It is not adopted here, because it needs a build system, which Craft does not define.

### 3.4 Conditional compilation
`when` is a special form, not a compile-time call:

```
when_form = "when" "(" const_expr ")" block [ "else" ( when_form | block ) ] ;
```

- It may stand where an item, a statement, or an expression stands. At item and statement level the `else` part is optional; in expression position it is required, and the selected branch is a block whose tail expression is the value (§7.7).
- `const_expr` is evaluated at compile time under the fuel budget (§3.2) and must yield a `bool`; any other type, or an expression with no compile-time value, is an error at the condition.
- Exactly one branch enters the syntax tree, so `when` may change the declarations visible to later code. The branches not taken are lexed and must be balanced token trees (every `(`, `[` and `{` closed by its partner), but they are not parsed and their names are not resolved. A branch may therefore contain code that is only valid on another target.
- Branch contents are spliced into the enclosing item list, block, or expression with no new scope at item and statement level: an item or binding declared in the selected branch is visible after the `when` as if written in its place.
- **Conditional imports.** At item level, a branch is an item list and may contain imports (`include`, `cinclude`, and `use name = include/cinclude`) as well as declarations. The selected branch's imports resolve in source order exactly like top-level imports; the untaken branch contributes no imports, dependencies, headers, aliases, or names. Thus `when (target.PTR_BITS == 64) { use impl = include(./impl64.craft); } else { use impl = include(./impl32.craft); }` resolves only the selected module, and `impl` is visible after the `when`. Two mutually exclusive branches may declare the same item or import-alias name; only the selected declaration exists.

### 3.5 Compile-time functions, tokens, and syntax nodes

**Definition and call.** `comptime fn name(params) -> R { ... }` defines a compile-time function. The `comptime` marks the definition only. A call is written `name(args)`, and it may appear in compile-time code or in a `const` initializer. Whether a call is compile-time or runtime is fixed by the definition.

**Rest parameters.** The last parameter of a `comptime fn` may be a *rest parameter*, written `name:...C` where `C` is `token` or one of its refinements (`expr`, `type`, `stmt`,...). It takes the remaining arguments of the call, zero or more, each parsed in category `C` (a mismatch is E605 naming the argument), and binds them in order as a compile-time slice `[]C`: `name.len` is the count and `name[i]` the `i`-th argument. A rest parameter is spliced with the sequence splices of (`$name` in a sequence position) or element by element. It is the only variadic form in Craft: run-time functions have no variadic parameters (foreign `...` declarations aside, §13.3), and a rest parameter anywhere else (not last, in a run-time `fn`, in a protocol operation) is E117. Each spliced argument keeps its call-site hygiene and safety context, as a single `$x` does. Example: `std/io`'s `io.println("x =", x)` (`spec/lib/io.md` §6.1).

**Tokens.** `token` is a compiler-defined type whose values are typed syntax objects. A token is built with `quote { ... }`, `meta.parse(text, cat)`, or the token-tree call sugar `callee!(...)` / `callee!{...}` / `callee![...]` (which desugars in the parser to `callee(quote { ... })` with balanced delimiters and `$` splices, `spec/grammar.md` §2.8), and inspected by compile-time code. It is never a string. Tokens are refined by syntactic category: `expr`, `stmt`, `decl`, `type`, and `ident`. `token` is the general form. A refined token is checked when its quote is built, so a `stmt` quote where an `expr` is required is an error at the quote.

**`quote` is a special form.** `quote_form = "quote" "{" token_tree "}";` is an expression of compile-time code only. Its body is a balanced token tree; the outer braces delimit the quote and are not part of the result. The category of the result is the expected type at the quote (a `return` of a function whose result is `stmt`, a binding annotated `expr`, a parameter typed `decl`, and so on); the body is parsed in that category when the quote is built, and a body that does not parse in it is an error at the quote. With no refined expected type the result is a `token`, parsed in the category of the context where it is spliced. `$name` is the only splice form inside a quote (§1.5; Splicing, below). There is no double-brace or parameterised `quote(...)` form: templates were removed.

**Splicing and hygiene.** `$x` inside a quote splices a token or constant into the generated code. An identifier written in a quote resolves at the definition site. A name at the call site is bound only by an explicit capture, which diagnostics report. The parameter of a block literal passed as a token is bound hygienically: it cannot capture a caller's name. A call-site name needs `$name`.

**Unsafe hygiene.** Safety context is hygienic, like names. Every token carries the safety context of the place where it was written: tokens written in a quote carry the context of the quote (inside or outside an `unsafe` block of the compile-time function's output), and tokens that reach the output through `$x` carry the context of the call site. An `unsafe {... }` block written in a quote therefore covers only the operations whose tokens the quote itself wrote. An unsafe operation (§12.3) whose tokens came from the call site is allowed only when the call site is itself inside an `unsafe` block; otherwise it is an unsafe operation outside `unsafe` (§12.4), and the diagnostic names the quote, the splice, and the call site. A compile-time function cannot make its caller's code unsafe, and it cannot grant `unsafe` to tokens it did not write.

**Result kinds.** A compile-time function may return one syntax node: a type, an expression, a statement, a declaration, a pattern, or a block; or, for a `decl` quote, a sequence of items; or a compile-time value such as an integer, a computed `str` or a computed `[N]u8` (§3.2). The kind is chosen by the context of the call and checked there.

**Several items.** A `decl` quote may hold any number of items. An item-level call of a `comptime fn` that returns such a quote expands to all of them, in order, and each is checked where it lands. An item declared by an item-level expansion binds its name in the calling unit only if the name came from a splice (`$name`); a name written literally in the quote is hygienic: private to the expansion and not nameable by the caller. Implementations have no name and are unaffected. **Constructed names.** An `ident` made by `meta.ident(s)` (`spec/lib/meta.md` §5.7) from a computed string and spliced as `$name` counts as a spliced name: a generated item named with it binds in the calling unit, so a macro builds a public name as `meta.ident(meta.concat(meta.type_name(T), "_eq"))`. `meta.ident` is an error (E607) when its string is not a valid identifier or is a reserved word (§1.4). A literal name in the quote stays hygienic.

**Inspecting syntax.** A compile-time function can read the shape of a syntax node with `meta.token_kind(t) -> TokenKind` (a plain enum: `Ident`, `Literal`, `Keyword`, `Punct`, `Group`, `Expr`, `Stmt`, `Decl`, `Type`, `Pattern`, `Block`), `meta.children(t) -> []token` (the immediate sub-nodes in source order), `meta.ident_text` and `meta.literal_text` (`spec/lib/meta.md` §5.8). The children keep the source positions and the hygiene of their tokens. Nodes cannot be built from strings except identifiers, and reading a float literal as text is not evaluating it.

**Parsed and evaluated syntax.** `meta.parse(text, cat) -> token` (`spec/lib/meta.md` §5.11) parses one fragment of a computed `str` into a token of category `Expr`, `Type`, `Stmt`, `Item` or `Pattern` (with splices off; a `$` is E614), and the token splices exactly as a quote result does. Its names have no splice provenance, so they behave as names written in the macro: declared names are hygienic (private to the expansion), and free names resolve at the definition site. `meta.eval(t) -> expr` evaluates one expression of a token written by the macro (parsed or quoted) at that same definition-site item scope, never the macro's local frame and never the caller's; a caller-supplied `expr` token is refused with E605. It shares the enclosing expansion's fuel and depth (E600), bounds eval nesting with E616, and returns a value from the materialisable compile-time subset or a token (a struct, tuple or payload-carrying enum value is E605 in expression position). A token result of either facility used at run time is E608.

**Sequence splices.** `$xs` with `xs: []token` (of any refinement) stands, in a sequence position, for zero or more elements. The sequence positions are the comma lists (generic parameters, call arguments, type arguments, `where` constraints, struct and array literal elements, tuple elements, `match` arms) and the juxtaposed sequences (the items of a `decl` quote, the statements of a block). Each element is parsed in the category of the list position when the quote is built; an element that does not parse there is E605, naming the element's index. A library `join` helper is not provided. Elements keep the safety context and the name resolution of the place where their tokens were written; identifiers that arrive through splices bind each other by name within one expansion (a spliced binder and a spliced use of it match), while the literal identifiers of the quote stay hygienic at the definition site.

*Empty splices.* A comma list may be empty where the grammar allows an empty list. A group the grammar requires to be non-empty is dropped, with its brackets or keyword, when every element in it was spliced and the result is empty: the generic parameter group (of `implement(...)`, the compile-time group of a `fn`, `struct S(...)`), a `where` clause (the keyword too), and the type-argument list of an applied type (`Pair($args)` becomes `Pair`). Elsewhere an empty splice that leaves a required element missing is E605.

**Call-site positions.** `file()`, `line()` and `meta.column()` denote the position of the *outermost call in run-time code* of the expansion that produced them; when they are not produced by an expansion, they denote their own position. This covers a call written in a quote, a call evaluated in a `comptime fn` body or helper `comptime fn`, macros that call macros, and plain run-time code. A definition position is obtained with a top-level `const DEF_LINE = line();` spliced as `$DEF_LINE`. Diagnostics still report both the quote and the call site (AC-18.4). There is no `call_file` or `call_line`. A plain run-time function cannot see its caller (there is no `track_caller` in v1): a library that wants a caller position takes an explicit `at: Location` parameter, where `Location { file: str(static), line: u32, col: u32 }` is declared once in `std/meta` and filled by a `comptime fn` front-end (`spec/lib/error.md`, `spec/lib/log.md`). The compile-time function `meta.text_of(e: token) -> str(static)` returns the source bytes of a node from the start of its first token to the end of its last, with comments removed and each maximal run of whitespace replaced by one space; a node with no source text (one built in a quote) gives its tokens joined by single spaces, and a mixed node is rendered piecewise (`spec/lib/meta.md` §5.6).

**Arguments are unevaluated.** A compile-time function receives every syntax-refined argument (`token`, `expr`, `stmt`, `decl`, `type`, `ident`) as syntax. Nothing is evaluated at the call. A function that needs a value calls the builtin `eval(e)`, which evaluates the expression `e` at compile time under the fuel budget (§3.2) and returns its value. `eval` is an error with a diagnostic when `e` has no compile-time value. A `comptime fn` may take a `T: type` parameter in order to build syntax that names a type; this is not a generics mechanism. Run-time generics are the generic functions of §9.8, whose value parameters are ordinary run-time parameters.

**Checking.** Spliced code is type-checked and borrow-checked where it appears. Diagnostics name both the quote and the call site.

Example:

```
comptime fn foreach(list: expr, block: expr) -> stmt {
    return quote {
        {
            const _xs = $list;
            for _x in _xs {
                $block(_x);
            }
        }
    };
}

foreach([1, 2, 3], (item) => { print_i32(item); });
```

- `(item) => { ... }` is a function literal (§6.3).
- `$block(_x)` applies the block token to an element. `_xs` and `_x` are hygienic locals of the quote, so they cannot capture or be captured by names at the call site (§3.5).
- `for _x in _xs` is the element form of `for` over an array (§8.5); `_x` is a copy because `i32` is `Copy`.
- `print_i32` stands for any function of the program that takes an `i32` (as in `examples/print.craft`).
- The general loop forms that a macro may generate are those of §8.5.

## 4. Types

### 4.1 Primitive types

| Type | Meaning | Lowers to |
|---|---|---|
| `i8`, `i16`, `i32`, `i64` | two's complement signed integers of 8, 16, 32, and 64 bits | `int8_t`, `int16_t`, `int32_t`, `int64_t` |
| `u8`, `u16`, `u32`, `u64` | unsigned integers of 8, 16, 32, and 64 bits | `uint8_t`, `uint16_t`, `uint32_t`, `uint64_t` |
| `usize`, `isize` | unsigned and signed integers of the target's object-size and pointer-difference width: lengths, indices and sizes | `size_t`, `ptrdiff_t` |
| `f32`, `f64` | IEEE 754 binary32 and binary64 | `float`, `double`. The compiler refuses a target whose C implementation does not provide IEEE 754 for these types. |
| `bool` | `true` or `false` | `bool` from `<stdbool.h>` |
| `char` | one Unicode scalar value (below) | `uint32_t` |
| `str(a)` | shared borrow of a byte sequence: a pointer and a length (§4.4) | a C struct `{ const uint8_t *ptr; size_t len; }`, laid out like `slice(a, u8)` (§4.3) |
| `c_char`, `c_int`, `c_long`, ... | the distinct C-ABI integer types (§13.2) | exactly the C type each one names (`char`, `int`, `long`, ...) |
| `void` | no value; used as a return type, as the pointee of `ptr`, and as a generic type argument for an empty payload (`Result(void, E)`) | `void` |

- Integer arithmetic wraps modulo 2ⁿ for every integer type: the eight fixed-width types of this table, `usize` and `isize`, and the C-ABI integer types of §13.2 (for `usize`, `isize` and the `c_*` types the width `n` is the target's). Signed overflow is not undefined behaviour; in C99 output, signed wrapping arithmetic and arithmetic right shift lower through unsigned C99 operations with two's-complement conversion so C99 signed overflow UB never occurs.
- **`usize` and `isize`.** `usize` is the type of every length and size in the language: `.len` of arrays, slices and `str` (§4.3, §4.4, §13.1) and the length member of a slice in C. `isize` is the signed counterpart, of the width of C `ptrdiff_t`. They are distinct from every fixed-width type and from each other on every target, so a program type-checks the same way everywhere; mixing them with another integer type needs `as`. Their width is the target's (§14.3); C99 guarantees at least 16 bits (C99 7.18.3). An integer literal takes `usize` or `isize` from context and must fit the type's range on the target (`usize` 0 to `SIZE_MAX`, `isize` `PTRDIFF_MIN` to `PTRDIFF_MAX`, each at least the C99 minimum range; §14.3); a value written for a wider target uses `as` from a fixed-width type, which wraps at the target width. They are also the types used for C `size_t` and `ptrdiff_t` at the foreign boundary (§13.2).
- Division and remainder: a divisor that is provably zero, or `MIN / -1` with provable operands, is a compile error; otherwise a zero divisor traps at run time, and `MIN / -1` traps.
- **Floating-point evaluation.** Each `f32` or `f64` operation (`+`, `-`, `*`, `/`, comparison, `as` conversion) is one IEEE 754 operation of its operand type, rounded to nearest, ties to even:
 - The generated C starts each file with `#pragma STDC FP_CONTRACT OFF`, so the C compiler does not fuse a multiply and an add into one rounding. GCC ignores that pragma and Clang's C default contracts within a statement, so the build driver also passes `-ffp-contract=off` (GCC, Clang) or the MSVC equivalent, records the flags in the configuration hash, **refuses** `-ffast-math`, `-Ofast`, `-funsafe-math-optimizations`, `-ffinite-math-only`, `-fassociative-math` and `/fp:fast` with the build error E409 (they break `NaN != NaN` and the float `PartialEq`, not only reproducibility), and warns in the build report when the C compiler is of an unknown family (`spec/modules-and-tooling.md` §5).
  - The compiler refuses a target whose `FLT_EVAL_METHOD` is not `0` (for example x87 code that evaluates in extended precision), as it refuses one without IEEE 754. An implementation may offer an option that accepts such a target; its output is outside design rule 5 and the build report says so.
  - Craft code never changes the floating-point environment: the rounding mode is round to nearest, exception flags are not read, and no trap is enabled (`FENV_ACCESS` stays off). Foreign or `unsafe` code that changes the environment must restore it before returning to Craft code; otherwise the behaviour is undefined.
  - Integer division by zero traps (above); floating-point division by zero gives the IEEE result (an infinity or NaN) and does not trap.
  - The sign and payload bits of a NaN produced by an operation are unspecified. `as` to an integer type traps on NaN (§4.8).
 - **Non-finite float constants.** The folded constant `1.0 / 0.0` is `+inf` and `0.0 / 0.0` is NaN (the IEEE results above), and a top-level float `const` or `var` accepts them. The lowering never emits the division: a non-finite constant lowers to the `<math.h>` C macros `INFINITY`, `-INFINITY` and `NAN`, and a finite constant lowers to a hexadecimal floating literal, which round-trips exactly. A folded `0.0 / 0.0` is the positive canonical quiet NaN (C `NAN`); a `0.0 / 0.0` evaluated at run time may differ in the sign bit (x86 produces a negative NaN), which matters for `total_lt`. `math.NAN` is the positive one.
 - **Reduction order and relaxation.** A deterministic reduction order is part of a library function's specification: `std/math` `sum`, `dot` and `norm2` use 8 interleaved accumulators combined by a fixed balanced tree, which is vectorisable under the strict rules above, and `sum_ordered` is the left fold. A file whose first item is `pragma(fp(contract));` or `pragma(fp(reassoc));` is compiled by the driver with relaxed C flags: `contract` lets `a*b + c` within one expression become one fused operation, and `reassoc` also lets additions and multiplications be reassociated (no signed zeros, no trapping). Finite-math-only and reciprocal approximations are never offered, and user flags that ask for them stay E409. A float result of a relaxed function may be any value reachable by contraction or reassociation of the written expression, so such a function is not admissible in `requires`, `ensures` or a proof (E513), and the configuration hash records the relaxed flag set per unit. Relaxation applies only to non-generic functions written in the file; an instantiation of any generic, including one written in the relaxed file, is compiled strict.
 - Floats are outside compile-time evaluation, except that the compiler folds float constant expressions for constants (§3.2), and laws over floats are not allowed (rules.md C.5); if they are allowed later, they are `by test` only and are evaluated with these target semantics.
- The C integer types `int`, `long`, `short`, `unsigned` and C's `char` are not Craft types. The Craft type named `char` is a different type (below). Platform-sized C types are available only as the distinct C-ABI integer types of §13.2: C `char` is `c_char`, C `int` is `c_int`, C `long` is `c_long`, and so on.
- **`char`.** The Craft `char` is a primitive that holds one Unicode scalar value: a 32-bit unsigned value that is not a surrogate (`0xD800` to `0xDFFF`) and at most `0x10FFFF`. It is not C's `char` and is never used for C `char` at the foreign boundary (use `c_char`, §13.3). It lowers to `uint32_t`, and a `char` value is range-checked where it is created from an integer (`as char` traps when out of range, §4.8). A byte is a `u8`.

### 4.2 Pointers, borrows, and constructors
Types are compile-time values. A type constructor is a compile-time function that returns `type`; the builtin constructors are the ones below. A declaration takes its type from a constructor call and binds one name, as in `myptr: ptr(i32)`. By default a type constructor takes value arguments only through pure `fn` calls. A compile-time call may appear in its arguments only where `pragma(comptime_type_args)`, written immediately before that constructor's definition, opts it in (§3.1); the proof report lists each opt-in (rules.md D.2, B.9), and a default build may import a file that opts in.

| Syntax | Meaning |
|---|---|
| `own(T)` | owned pointer. The holder frees it, moves it, or lets it be dropped automatically (§10.2, §10.3). |
| `ref(a, T)` | shared borrow of a `T`. The lifetime `a` may be omitted where inference decides it: `ref(T)`. |
| `mut(a, T)` | exclusive borrow of a `T`. The lifetime may be omitted as for `ref`. |
| `ptr(T)` | raw pointer. It may be declared and passed in safe code. Dereferencing it, or converting it to a checked type, requires `unsafe` (§12). |
| `gc(T)` | garbage-collected pointer, allocated from the GC arena (§11.4). |

- A raw pointer may hold `null`. `null` has type `ptr(T)` for any `T`. `ptr(T)` is `Copy` and has no drop semantics.
- A lifetime is a compile-time parameter declared as `a: lifetime`. It is passed to a constructor as the first argument: `ref(a, T)`.
- A user-defined constructor cannot change ownership, access, or lifetimes, and this holds by construction: ownership, access and lifetimes are properties of the builtin constructors only (`own`, `ref`, `mut`, `ptr`, `gc`, `slice`, `slice_mut`, `str`, `dyn_ref`, `dyn_mut`, `dyn_own`, the prelude marker `Held` (`spec/generics.md` §2), and `const` below). A user constructor (a `comptime fn` whose result is `type`, a generic `struct` or `enum`, or a type alias) can only return a type built from those constructors and declared types, and every check sees that expansion; there is no form that declares new borrow, move or drop behaviour except `Drop` (§9.8). A user constructor's body is pure (rules.md G.5.1). Checkers are registered by name, return `verdict` and `diag` values, and may read the program but not change it (§9.9; rules.md G.4.4, FR-20.5).
- **`const(T)`.** `const` is a type constructor only as the pointee of a raw pointer: `ptr(const(T))`, written `ptr const T`, is a raw pointer through which the program may read but not write, and it lowers to `const T *` (§13.3). `const(T)` has the values and representation of `T`. Writing through a `ptr(const(T))` is an error even inside `unsafe` (E003). `ptr(T) as ptr(const(T))` adds the qualifier and is allowed in safe code; `ptr(const(T)) as ptr(T)` removes it and requires `unsafe`. `const(T)` anywhere else (a binding type, a field, a parameter that is not a raw pointer, the pointee of `own`, `ref`, `mut` or `gc`, a nested `const(const(T))`) is error E315: immutability of bindings is the `const` binding keyword (§6.1), and a shared borrow `ref(_, T)` is already read-only.

**`typeof(e)`.** In a type position, `typeof(e)` is the type of the expression `e`:
- The operand is a value expression; `typeof(T)` with `T` a type is E323. It is type-checked in Step 4 (§2.2) and never run: no side effects, moves, loans or uses for the borrow checker, so a moved-from or uninitialised variable may be named, and `typeof(^x)` creates no loan. An operand that does not type-check reports its own error only.
- The result is exactly the type of `e`, including its ownership and access constructor; nothing decays. After Step 4 it is an ordinary type, and the C output has no trace of it. In generic code `typeof(x)` with `x: T` is `T`, and monomorphisation substitutes.
- Each lifetime in the result is a fresh elided region. So `typeof(&a)` is allowed where elided types are (locals, private-function signatures), and in a `pub` signature or a field a result that mentions a lifetime is E324.
- The operand may name only items, parameters and locals already in scope and typed (items are checked on demand). A cycle through `typeof` is E325. The operand is not a term of the type (rules.md G.5).
- `typeof` may appear in a protocol's signature when its operand names only that signature's parameters. A `pub` signature is recorded in the interface in resolved form; documentation keeps the written text.
- `typeof` is available in run-time code, not only in compile-time code: a parameter or result type (`fn f(y: typeof(g())) -> i32`), an item-level `const c: typeof(x) = …`, and a local annotation all resolve in Step 4. The compile-time operator that takes *unevaluated syntax* and yields a `type` **value** is `meta.type_of(t)` (`spec/lib/meta.md`, §5.9). The two are distinct — `typeof` consumes a value in type position, `meta.type_of` consumes a token in expression position — and neither is a spelling of the other.
- An array length is an expression context, not a type context, so `[typeof(x)]i32` is not `typeof` but an ordinary identifier (E200). The spelling is a named constant: `const N: usize = sizeof(typeof(x));` then `[N]i32`. This matches C23, where `typeof` is a type specifier and an extent is obtained through `sizeof`.

**SIMD vectors.** `vec(T, N)` is a builtin constructor of `N`-lane vectors of `T`, for `T` in `i8` to `i64`, `u8` to `u64`, `f32`, `f64` and `N` a power of two from 1 to 64 (another `T` or `N` is E330). It is `Copy`, has no drop, `sizeof(vec(T, N))` is `N * sizeof(T)`, and its alignment is its size capped by the target. `mask(N)` is the opaque lane-mask type, with `to_bits`.
- Operations are lane-wise, and each lane is one IEEE operation: `+ - * /`, comparisons (giving `mask(N)`), `m.select(a, b)`, `vec(T, N).splat(x)`, `fma`, `abs`, `min`/`max` (the `fmin`/`fmax` semantics), `shuffle(a, b, idx)` with a compile-time index array (a non-constant or out-of-range index is E331), the bounds-checked `load(s, i)` and `store(s, i, v)` (`load_unchecked`/`store_unchecked` are `unsafe`), and `to_array`. `reduce_add` sums the lanes in a fixed balanced tree and `reduce_add_ordered` is the left fold, so results are the same under every lowering.
- **Lowering.** By default `vec(T, N)` lowers to `struct { T lane[N]; }` with element-wise loops, in core C99. A target description may select the GCC/Clang `vector_size` extension instead; that is a target extension (§0.3), listed in the build report. A `cinclude`d C struct with a vector-typed member is not translated (E402).
- `pragma(target_features("avx2", "fma"))` on a function lowers to the C compiler's target attribute, or is rejected by a family that has none (E410). Calling such a function is `unsafe` unless the build target guarantees the features (`std/target`). Per-ISA intrinsics are declared in the compiler units `std/simd/x86` and `std/simd/arm` as `unsafe` intrinsic functions over `vec` types, available only with the extension lowering. Scalable vectors are not specified; the name `svec` is reserved (§13.1).

**Address spaces.** The pointer constructors `ref`, `mut`, `ptr` and `slice` may gain an optional trailing address-space argument in a later version (`ptr(T, space)`); an absent argument means the default space, so a program written without it keeps its meaning. The space names are reserved (§13.1). Owned and borrowed pointers have the representation of the raw pointer they wrap in the default space; the representation in another space is a target property.

**Types as arguments.** Because types are values, a call argument may be a type, and some argument forms read both as a type and as an expression: `&X` and `^X` (borrow type sugar or a borrow expression), a parenthesised list `(A, B)` (tuple type or tuple expression, §4.3d), a bare name, and a call `name(args)` (a type constructor or a function call). The kind of each argument is fixed by the callee, never guessed by the parser:
- The parser reads every argument as a neutral argument term. After the callee is resolved, each term is elaborated in the kind of the parameter it is bound to: a type for `T: type`, a constant for `const n: T`, a value for a value parameter, and the refined syntax category for a parameter of a `comptime fn` (§3.5). A bare name or a call is resolved by name lookup in that kind (a type name in type kind, a value or function in value kind).
- Binding arguments to parameters: lifetime parameters are never passed (§9.3). A call to a generic function gives either all of its type and `const` parameters, as the leading arguments, or none of them, in which case they are inferred (`spec/type-inference.md` §2). The compiler decides between the two by the number of arguments; any other count is an error that lists the expected parameters. Builtins and library functions with a type parameter follow the same rule (`box_zeroed(T)`, `gc.zeroed(T)`, `arena.alloc_slice(T, n)` in `spec/memory.md` §1); since `box(expr)` and `box_zeroed(T)` are separate names, no builtin takes either a type or a value in one position.
- The callee is always known when its arguments are elaborated, because Craft has no overloading: a function name resolves to one function (§3.1), a method call `x.m(...)` is resolved after `x`'s type is known (§6.7, `spec/type-inference.md` §3), and a call through a function value or closure has value parameters only.
- An argument whose form cannot be read in the required kind is an error that names the expected kind: for example `&x` where `x` is a variable, bound to a `T: type` parameter (did you mean the type of `x`?), or `i32` bound to a value parameter. There is no implicit conversion between a type and a value.

**Prefix sugar.** A single-argument constructor may be written as a prefix to the type that follows it. The prefix is a parse-time rewrite and has the same meaning as the call form.
- The prefix sugar applies to `const` (as a pointee, above), `own`, `ptr`, `gc`, and to `ref` and `mut` without a lifetime; it is purely surface syntax, normalized by the parser to ordinary constructor applications (`&T`/`ref T` → `ref(T)`, `^T`/`mut T` → `mut(T)`, `own T` → `own(T)`, `ptr T` → `ptr(T)`, `ptr const T` → `ptr(const(T))`, `gc T` → `gc(T)`). Constructors with several arguments, such as `ref(a, T)`, keep their parentheses.
- A prefix binds to the single type term that follows it, and chains read right to left: `ptr const i32` is `ptr(const(i32))`, and `own ptr const c_char` is `own(ptr(const(c_char)))`. A type term ends at `->`, `,`, `)`, `=`, `;`, or `{`.
- A function type after a prefix needs parentheses: `ptr((i32) -> i32)`. A function type is written `(A, B) -> R` everywhere (§4.6), and `->` is right-associative.
- `const` at the start of a declaration is the binding keyword, and `const` after `:` is the type constructor, so `const p: ptr const c_char = ...;` is unambiguous.
- `ref a i32` is an error. The diagnostic suggests `ref(a, i32)`.
- Diagnostics print the canonical constructor form.

**Borrow type sugar.** In type position only, `&T` is sugar for `ref(_, T)` and `^T` is sugar for `mut(_, T)`, with the lifetime elided (`_`).
- A type that names a lifetime needs the constructor form: `ref(a, T)`, `mut(a, T)`. The sugar has no place for a lifetime.
- Like the prefix sugar, `&T` and `^T` bind to the single type term that follows. The rewrite is made at parse time, and diagnostics print the canonical constructor form.
- `self: &T` and `self: ^T` (§6.7) are this sugar.

**Borrow expressions.** Borrowing has two prefix operators, each applied to a place:
- `&x` is a shared borrow of `x`, of type `ref(_, T)`.
- `^x` is an exclusive borrow of `x`, of type `mut(_, T)`. It is read "exclusive `x`".

The mode is written explicitly by the operator. A borrow never changes mode through `as` (§4.8). `&x` and `^x` are the only borrow expressions; there are no `borrow(x)`, `mut(x)`, or `ref(x)` expression forms. `ref(_, T)` and `mut(_, T)` are types only, and in type position `&T` and `^T` are their sugar (above).

### 4.3 Arrays and slices
Arrays own their storage. Slices are views that never own.

**Arrays.**
- `array(T, N)` is the canonical form, and `[N]T` is sugar for it. `N` is a term of an unsigned type in the term language of rules.md G.5.1: a constant, a value parameter, or a pure call, compared by the equality of §4.8. A closed `N` is a constant.
 - **Lengths in run-time code.** In the type of anything that exists at run time (a local, a parameter, a field, a result, an allocation), `N` must have a compile-time value at each instantiation: a constant expression, a `const n: u64` parameter of a generic (`spec/generics.md` §1), or a pure call on such values. A run-time value parameter of a function may not appear in `N`: Craft has no variable-length arrays, and every array lowers to a fixed-size C struct (§4.3 lowering). A `[n]T` that depends on a run-time value is an error that suggests a slice `[]T`. Value parameters in `N` are allowed only where nothing is lowered: in propositions, laws, proof defs, and type-level compile-time functions (rules.md G.5). Integer `+ - * / %` over `const` parameters is a constant expression in a type argument (`TensorView(a, T, R - 1)`), and two such arguments are equal when their normal forms are equal (rules.md G.5.5).
- Zero-length arrays are allowed: `[0]T` is a type with no elements, and indexing it is an error. It is not a type with no storage: its C layout is given below.
- An array owns its elements inline. Its storage lives in the variable or enclosing object that holds it, so an array has no lifetime of its own. Its length is part of its type.
- **Literals.** The literal form is `[e1,..., eK]`. Its element type and length come from the expected type (`var a: [10]u32 = [2, 3, 4,..];`); without one, the element type is inferred from the elements (integer literals default as in §5) and the length is `K`, so `[1, 2, 3]` is `[3]i32`. An empty literal `[]` needs an expected type.
 - A trailing `..`, legal only as the last element, makes the remaining elements zero: `[2, 3, 4,..]` with expected length 10 is `2, 3, 4` followed by seven zeros, and `[..]` is all zeros. It needs an expected length and a `Zeroable` element type (§6.1; otherwise E3xx naming the element type). Without `..`, the number of elements must equal the expected length exactly; a shorter or longer list is a compile error. Declarations without an initializer follow the `Zeroable` rule (§6.1).
  - Multi-dimensional literals nest: `[[1, 2, 3], [4, 5, 6]]` is `[2][3]i32`. Every row must have the same length, and `..` works at each level (`[[1, ..], ..]` with type `[3][4]u32` sets one element and zero-fills the rest; an outer `..` zero-fills whole rows).
 - Lowering: a literal lowers to a C99 initializer list (nested for nested arrays); with `..`, the remaining elements are omitted from the C list, which C zero-initializes. The forms `[N]T{...}` and `[_]T{...}` are not part of the language.
- Assignment copies an array element by element when the element type is copyable. An array whose element type is move-only is move-only and moves as a whole.
- In C99 output an array lowers to a struct that contains the C array, so that the struct can be assigned. The exception is an `[N]T` field (`N >= 1`) of a C-ABI-compatible struct, which lowers to a plain C array member so that the layout matches C (§13.3). A zero-length array `[0]T` lowers to `typedef struct { uint8_t _dummy; }...;`, because C99 has neither zero-length arrays nor empty structs. As a variable, a field, an array element or an allocation it therefore occupies one byte, with the size and alignment of that one-member struct on the target (`sizeof` is 1; §14.3), whatever `T` is. The byte is padding: it is never read or written by Craft code, and `box_zeroed([0]T)` allocates it like any other one-byte object (`calloc(1, 1)`, so a zero-size allocation never occurs). A `[0]T` is not C-ABI compatible: a struct that contains a `[0]T` field, at any depth, cannot be passed to or returned from a foreign function by value, and `[0]T` cannot stand for a C flexible array member (`T f[];`); a foreign struct with a flexible array member is declared through a raw pointer to its fixed part (§13.3).
- Multi-dimensional arrays have the C meaning: `[3][4]i32` is an array of 3 arrays of 4 `i32`, stored row-major and contiguous. `m[i]` is a row of type `[4]i32` and `m[i][j]` an element, each index bounds-checked. Only the outermost dimension of a slice can be dynamic: `[][4]i32` is a slice of rows.

**Slices.**
- `slice(a, T)` and `slice_mut(a, T)` are the canonical forms; `[]T` is sugar for `slice(_, T)` and `^[]T` is sugar for `slice_mut(_, T)`.
- A slice is a pointer and a runtime length. Its length is data, not part of its type. Its lifetime `a` is the lifetime of the memory it borrows.
- A slice has no literal form. Every slice comes from range indexing of a place, or of an expression that already has a slice type:
  - shared range indexing `a[lo..hi]` produces `slice(_, T)`, a shared borrow of the elements `lo` to `hi - 1` of `a`;
  - exclusive range indexing `^a[lo..hi]` produces `slice_mut(_, T)`, an exclusive borrow of those elements, and requires exclusive access to `a` (a `var` array, a `slice_mut`, or a place reached through `mut`).
  - The whole of an array or slice is `a[..]` (shared) or `^a[..]` (exclusive). This is the only array-to-slice conversion; `as` does not convert arrays or slices (§4.8).
- **Range indexing is a borrow form, not an operator on a value.** In `a[lo..hi]` and `^a[lo..hi]`, `a` is a place (§7.2, borrow-checker.md §10.1) and the range index borrows it directly; no temporary slice is formed and then borrowed. `^` before a range index is part of the exclusive form and is not the prefix operator of §7.1 applied to a slice value, so `^a[5..8]` is never `^(a[5..8])`, the exclusive borrow of a temporary. `&a[lo..hi]` is the same as `a[lo..hi]`; it is not a borrow of a slice. A range index whose base is neither a place nor an expression of type `slice`, `slice_mut` or `str` is an error in run-time code (an array value or a container value returned by a call, say), because the view would borrow a temporary owner that ends with the statement. **Base rule.** The base of a range index is a place, or an expression whose type is a slice, `slice_mut` or `str`; the result keeps the base's lifetime. A shared view (`slice(a, T)`, `str(a)`, `Copy`) is copied and narrowed; a non-place `slice_mut(a, T)` is consumed (moved); `^e[..]` yields `slice_mut(a, T)` and `e[..]` yields `slice(a, T)`. Bounds checks and traps are those of an ordinary range index. **Library types.** When the base `v` is a place of a library type `T` (not an array, slice or `str`), `v[lo..hi]` means `T.as_slice(&v)[lo..hi]` and `^v[lo..hi]` means `T.as_slice_mut(^v)[lo..hi]`, with the receiver adjustment of §6.7; the loan is on the whole place `v` for the lifetime of the result, and `make_vec()[..]` fails as a borrow of a temporary owner (§7.5). The prelude protocols are `protocol AsSlice(T: type, out E: type) { fn as_slice(a: lifetime, self: ref(a, T)) -> slice(a, E); }`, `protocol AsSliceMut(T: type, out E: type) where AsSlice(T, E) { fn as_slice_mut(a: lifetime, self: mut(a, T)) -> slice_mut(a, E); }` and `protocol AsStr(T: type) { fn as_str(a: lifetime, self: ref(a, T)) -> str(a); }`; they are not `Index*` protocols, `AsSlice` and `AsSliceMut` are determining on `T` (rules.md H.2), and a type may not implement both `AsSlice` and `AsStr` (E506, "range-index view implemented twice"). `Vec(T)` implements `AsSlice` and `AsSliceMut`; `String` implements only `AsStr` (bytes through the explicit `s.as_bytes()[lo..hi]`, §4.4); `CString` and `CStr` implement `AsSlice(_, u8)` without the NUL. Arrays, slices and `str` keep the built-in rule, and the prelude does not implement `AsSlice` for them. In propositions, proof defs and other compile-time code, where slices are values with no storage (§3.2, rules.md C.3), the base may be any expression of array or slice type, as in `holds(is_sorted(sort(xs)[0..N]))` (rules.md B.8). The loans the two forms create are those of `&a` and `^a` on the place `a[*]` (borrow-checker.md §10.4). Range indexing a slice reborrows it: `s[i..j]` on `s: slice_mut(a, T)` is a shared reborrow, `^s[i..j]` an exclusive one (§7.2).
- Range indexing shares storage with its source. `..` is exclusive and `..=` is inclusive. Omitted bounds are allowed: `s[..n]`, `s[i..]`, `s[..]`. The same forms apply to `str` (§4.4), which has only the shared form.
- A slice never owns. It borrows a contiguous run of elements owned by something else: an array, the buffer of a `Vec(T)` or other library container, arena storage (`spec/memory.md` §1), the bytes behind a `str` (§4.4), the argument vector of `main` (§2.3), or, inside `unsafe`, memory reached through a raw pointer. Its lifetime `a` is that of the borrowed owner.

**C99 representation of slices.** A slice value lowers to a C struct holding a pointer to its first element and its length:

```
typedef struct { uint8_t *ptr; size_t len; } slice_u8;
```

Each slice element type `T` gets one such struct. A `slice_mut(a, T)` slice has the same layout. `.len` is a read of the `len` member and has type `usize` (§4.1). Range indexing computes a new pointer and length.

**Index type.** An index may have any integer type. The bounds check compares the index's mathematical value with the length, so a negative index, or one that does not fit in `usize`, is out of range; after the check the lowering converts it to `size_t`. The two bounds of a range `lo..hi` have one integer type, which need not be `usize`.

**Bounds.** A constant index or range that is provably out of range is a compile error. Any other out-of-range access is a run-time error. Bounds checks are on by default.
- **Unchecked access in one place.** Inside `unsafe`, `get_unchecked(s, i)` and `get_unchecked_mut(s, i)` (§13.1) read or borrow an element of an array or slice with no bounds check. An index out of range there is undefined. This is the way to remove a check from one access.
- **Unchecked build.** The flag `--f-disable-boundscheck` removes the run-time bounds checks of arrays, slices and `str` from the whole build. It is the one exception to the rule that safe code has no undefined behaviour (§0.2, §14.1): in such a build an out-of-range index in safe code is undefined. It does not remove compile-time bounds errors, `requires` checks (§9.9), hashtable key checks (§7.1), or any other trap. The obligation report and the `--judge` output state `bounds checks disabled` at the top, and a build with the flag never reports that it meets a gate level without that line (§15.3).
- **Proved checks and hoisted guards.** In safe code the compiler may eliminate a bounds check it can prove in range, or hoist a check out of a simple unsigned induction loop (`for i in 0..n`, `while i < n` with `i` starting at 0) as one guard for the slice and extent. An out-of-range access still traps; a trap from a hoisted guard names the guard's source position (the loop condition) and reports the first out-of-range index. A guard is not executed for a loop that runs zero times. Safe source gains no unchecked operation: the eliminated check is an internal lowering decision, not `get_unchecked`. The obligation report states how many checks were eliminated and how many guards were hoisted, and that the semantics remain checked (§15.3).

### 4.3a Structs
A struct is a named aggregate of named fields.

```
struct Name {
    field: Type,
    other: Type,
}
```

- Fields are separated by commas. A trailing comma after the last field is allowed. A semicolon is not a separator.
- Fields are accessed with `.`. Field order is the declaration order.
- Assignment copies a struct field by field when every field is copyable. If any field is move-only, the struct is move-only and moves as a whole.
- **Destructuring.** A struct value is destructured by value with a struct pattern `Name { f1, f2: p2,.. }`, using the field-pattern syntax of `match` (`spec/control-flow.md` §2: shorthand `f`, explicit `f: p`, wildcard `_` and trailing `..`). As the binder of a `const`/`var` binding (§6.1) the pattern must be irrefutable; in a `match` arm (§8.4) it may also be refutable. Destructuring moves the whole value atomically and binds each named field as a new local; a struct whose type implements `Drop` (§9.8) may not be destructured by value (E002, `spec/borrow-checker.md` §10.2).
- A struct literal is `Name { field: expr,... }`. Field shorthand `Name { x, y: 2 }` is sugar for `Name { x: x, y: 2 }`: the field value is read from the in-scope binding named `x`, with the same move/copy/borrow semantics as writing `x: x`.
- A field declaration may give a default initializer: `pub struct Options { pub max: u64 = 20_000_000 }` (`spec/grammar.md` §2.4). The default expression is type-checked against the field's declared type at the struct declaration (for generic fields, at each instantiation) and may not reference sibling fields. Defaults are evaluated freshly at each struct literal that omits the field, in declaration order, after explicitly written field expressions. They do not affect C ABI layout.
- A trailing `..` in a struct literal fills the omitted fields from their defaults; `..base` is a functional update taking the omitted fields from the value `base`, which is evaluated once. `Options { case_insensitive: true, .. }` and `Options { dot_all: true, ..o2 }` are both valid; `Options { .. }` uses every default. An omitted field with no default is E301 when `..` is present. In a struct that declares defaults, omitting a defaulted field without `..` is E301; structs without defaults keep the zero-initialization rule below.
- A field that is not given and has no default is zero-initialized, which requires the field's type to be `Zeroable` (§6.1). Omitting such a field whose type is not `Zeroable` (an `own(T)`, a borrow, a `gc(T)`, a function value, or an aggregate that contains one) is a compile error (E301). `T{}` is the struct literal with an empty field list: it builds the unit struct `struct T {}` (one byte in C) and, like every struct literal, is parenthesised in condition position.
- Outside the defining unit, an omitted private field is allowed only when it has a default (`S { pub_field: 1, .. }`); an explicit private field, or a private field with no default, is E204. A functional update `..base` outside the defining unit requires every field to be public (E204 otherwise).
- After defaults/update are expanded, a struct `where` invariant is checked against the complete field values.
- **Struct literals in condition position.** In a *condition position* (§8.3), a `{` never continues the expression as a struct literal; it opens the statement's block. This holds for every head form: a plain name (`Point {`), a qualified name (`geo.Point {`), and a generic type applied to arguments (`Pair(i32, i32) {`, which in a condition is the call `Pair(i32, i32)` followed by the block). A struct literal is written there in parentheses: `if p == (Point { x: 1, y: 2 }) {... }`. Without parentheses the parse follows the rule and the program is then type-checked as parsed, so a misplaced literal shows up as a type or syntax error at the `{`, and the diagnostic (E105) suggests the parentheses. Parentheses, brackets, and the argument list of a call or index reset the rule: `if contains(&set, Point { x: 1, y: 2 }) {... }` needs no extra parentheses.
- A borrow of a field, such as `chunk.data[0..n]`, has the lifetime of the borrow through which the field is reached. If the struct is reached through `ref(a, T)`, the field borrow carries `a`.
- A struct has no lifetime of its own. Its fields have the lifetimes of their types.
- In C99 output a struct lowers to a C `struct` with the same field names and order. An array field lowers as described in §4.3. A struct with no fields (`struct S {}`) has no empty-struct form in C99, so it lowers like `[0]T` (§4.3) to a one-member struct `typedef struct { uint8_t _dummy; }...;`: it occupies one byte of padding, `sizeof` is 1, and it is not C-ABI compatible.

- **`Plain(T)`.** `Plain` is a compiler-provided structural prelude protocol with no operations and the prerequisite `Copy(T)` (`spec/generics.md` §4, `spec/rules.md` §H). It holds for exactly the plain value types: the primitives, `ptr(T)`, function values, and arrays, tuples and `struct`/`enum`/`union` types whose fields are all `Plain`; it does not hold for a borrow (`ref`, `mut`, `[]T`, `str`), an `own`, a `gc` handle or a type that needs a drop (`Drop`, §9.8), and user code may not write `implement Plain`. It is the exact set of types an untagged `union` may hold (`spec/generics.md` §3), and the bound a generic `union` type parameter carries.

### 4.3b Enumerations and tagged unions
An `enum` declares a type with named variants. A variant may carry a tuple payload.

```
enum Color { Red, Green, Blue }
enum Shape { Circle(f32), Rect(f32, f32), Empty }
```

- A variant without a payload is written by name alone. A variant with a payload lists the payload types in parentheses.
- Construction: `Shape.Circle(1.0)`, `Shape.Rect(2.0, 3.0)`, `Shape.Empty`. The arguments have the payload types.
- **Plain enums.** An enum whose variants have no payload keeps its integer meaning: each variant has a number, its *discriminant*. Without written discriminants the variants are numbered from 0 in declaration order. There is no implicit conversion to an integer (§4.8). `as` converts a value to its discriminant explicitly, as in `c as u8`. The reverse is checked: every plain enum `E` has a compiler-provided associated function `E.from_int(n: I) -> Option(E)` for any integer type `I`, giving `Some` of the variant whose discriminant equals `n` and `None` otherwise; for sparse values it compiles to a `switch`. It is pure and usable in propositions and compile-time code. There is no unchecked integer-to-enum conversion, even in `unsafe`.
- **Underlying type and discriminants.** An enum may name its underlying type after its generic parameters, and a variant may give its discriminant: `enum Mode: u8 { Idle = 0, Run = 1, Sleep = 3 }`, `enum Op: u16 { Nop, Load = 0x10, Store, Halt = 0xFF }` (`Store` is `0x11`).
  - The underlying type `T` is a fixed-width integer (`i8` to `i64`, `u8` to `u64`), a `c_*` type, or an alias of one; any other type is E326.
  - `= e` is a compile-time constant of type `T` (E327 otherwise). A variant without `= e` takes the previous value plus one, the first takes 0. Every value must fit `T` (E328) and the values must be pairwise distinct (E329).
  - With `: T`, a plain enum has the size and alignment of `T` and is C-ABI-compatible (§13.3). A payload enum with `: T` uses `T` as its tag type and the written values as its tags, and its layout is the C struct `{ T tag; union { ... } u; }` below, with the payload structs in declaration order; it is C-ABI-compatible when every payload type is. `= e` on a payload variant is allowed only when `: T` is written.
  - Declaration order is unchanged by the values: `std/meta` lists variants in declaration order and a derived `Ord` orders by declaration order (value order is `E as T`).
  - Without `: T` and `= e`, nothing changes: the enum keeps the storage below and is not C-ABI-compatible.
- **Storage.** A value is a tag and a union of the payloads. Without an underlying type, the tag is a `u8` when the enum has at most 256 variants, otherwise a `u16`, or a `u32` when it needs more than a `u16` holds. There is no niche optimisation. Layout follows the C struct rules of §4.3a, and sizes and alignments are implementation-defined (§14.3).
- **Matching.** A `match` (§8.4) lists variants with the payload bound to names:

  ```
  match s {
      Shape.Circle(r) => { ... }
      Shape.Rect(w, h) => { ... }
      Shape.Empty => { ... }
  }
  ```

  - Payload binding mode follows the scrutinee: matching a copyable payload copies it; matching an owned enum by value (`match s`) moves non-copyable payloads (owners, exclusive views; §9.8) out and consumes `s`; matching a borrow (`match &s` or `match ^s`) binds payloads as `ref(_, T)` or `mut(_, T)`.
  - A `_` arm is required only when the arms do not exhaust every variant of the enum (§8.4). When every variant is listed, `_` is omitted (writing a redundant `_` emits a warning).
  - Further pattern forms (wildcard `_`, OR-patterns, ranges, struct and tuple destructuring, nested patterns, and guards) are defined in `spec/control-flow.md` §2 and §8.4; the grammar is `spec/grammar.md` §2.7.
- **Lowering.** An enum with a payload lowers to a C struct with a tag member and a union member, and one C struct for each payload variant. The member names are not part of the language. For `Shape`:

  ```
  typedef struct { float f0; } Shape_Circle;
  typedef struct { float f0; float f1; } Shape_Rect;
  typedef struct {
      uint8_t tag;
      union { Shape_Circle Circle; Shape_Rect Rect; } u;
  } Shape;
  ```

  A plain enum with an underlying type `T` lowers to `typedef T' E;` (the C type of `T`), each variant to its literal value cast to `T'` (`(uint8_t)3`), and a `match` on it to a `switch` with literal `case` labels. The compiler may also emit an anonymous `enum { E_Sleep = 3 };` for debuggers; generated code never uses it.

 Initialization follows §6.1: a declaration with no initializer is zeroed. An enum is `Zeroable` when it has a variant whose discriminant is 0 (and, for a payload enum, whose payload is `Zeroable`); the zeroed value is that variant. For an enum without written discriminants it is the first variant, as before. A zeroed declaration is allowed only when the enum is `Zeroable`.

### 4.3c Prelude `Option` and `Result`
The prelude declares two generic enums:

```
enum Option(T: type) { None, Some(T) }
enum Result(T: type, E: type) { Ok(T), Err(E) }
```

- They are ordinary enums of §4.3b with the generic parameters of `spec/generics.md` §1. Construction, matching, storage and lowering follow §4.3b.
- **Unqualified variants.** The four prelude variants `None`, `Some`, `Ok` and `Err` are in scope unqualified everywhere, in expressions and patterns: `Some(x)`, `None`, `Ok(v)`, `Err(e)`. The qualified forms `Option.Some(x)` and `Result.Err(e)` are also accepted. Variants of every other enum are always qualified (§4.3b). A user item may not declare a name `None`, `Some`, `Ok` or `Err`; doing so is an error.
- **Copy, Zeroable, Drop, Send, Sync.** `Option(T)` and `Result(T, E)` are `Copy` when their payload types are (§9.8), need a drop when a payload type does, and are `Send`/`Sync` when their payload types are (`spec/concurrency.md` §3). `Option(T)` is `Zeroable` for every `T`: its first variant `None` has no payload, so the all-zero value is `None`. `Result(T, E)` is `Zeroable` only when `T` is (the zero value is `Ok` of zero `T`).
- `T or E` is type sugar for `Result(T, E)`, and `?` and `expr or fallback` work on both types (`spec/errors.md` §2). `?` converts error types through the prelude protocol `ErrFrom(E, F)` (`spec/errors.md` §2.2).
- `take` and `replace` (§13.1) move a value out of a place without leaving a hole.
- **Prelude methods.** `o.ok_or(e: E) -> Result(T, E)` turns `Some(x)` into `Ok(x)` and `None` into `Err(e)`; `r.ok() -> Option(T)` drops the error; `r.map_err(f: (E) -> F) -> Result(T, F)` passes `Ok(v)` through and turns `Err(e)` into `Err(f(e))`. They are the only conversions between the two types; neither `?` nor `or` converts one into the other (`spec/errors.md` §2.2).
- **`void` payloads.** `void` may be a generic type argument. A variant, struct field or tuple element whose type is `void` after substitution has no value and no storage: it is constructed with empty parentheses (`Ok()`), matched with `Ok()` or `Ok(_)` (which binds nothing), and omitted from the C struct (an aggregate whose members are all omitted lowers like `[0]T`, §4.3). `void` stays invalid as the type of a binding, parameter, array or slice element, or as the pointee of `own`, `ref`, `mut` or `gc` (E319). `void` is `Copy`, `Zeroable`, `Send` and `Sync`. `r?` on `Result(void, E)` is an expression of type `void`, usable only as a statement.

### 4.3d Tuples
A tuple is an anonymous aggregate of two or more values with positional fields.

- **Type.** `(A, B, ...)` with at least two element types is a tuple type. A parenthesised list of types followed by `->` is a function type (§4.6), never a tuple: `(A, B) -> R` is a function type and `(A, B)` alone is a tuple type. `(T)` with one type is `T` in parentheses, and `()` is not a type; there are no 1-tuples and no unit tuple (`void` is the empty result type, §4.1).
- **Expression.** `(e1, e2, ...)` with at least two elements builds a tuple, evaluating the elements left to right (§7.5). `(e)` is `e` in parentheses. A parenthesised group followed by `use`, `->` or `=>` is a closure parameter list (§7.6), never a tuple.
- **Fields.** The fields are read as `t.0`, `t.1`, ... (a field index is a decimal integer literal below the arity); the same place rules as struct fields apply (§4.3a, §10.1). A tuple is `Copy`, `Zeroable`, `Send` or `Sync` when every element type is, and needs a drop when any element type does, dropping elements in reverse order (§9.8, §10.3).
- **Destructuring.** `const (a, b) = e;` and `var (a, b) = e;` bind each element to a new name (§6.1); `_` skips an element. A tuple pattern `(p1, p2, ...)` matches in `match` (§8.4, `spec/control-flow.md` §2). Destructuring an owned tuple moves its non-`Copy` elements into the new bindings and consumes the tuple; elements bound to `_` are dropped at that point.
- **Equality.** Tuple types are equal when they have the same arity and equal element types (§4.8). There are no conversions between tuples and structs.
- **Lowering.** A tuple type lowers to a C struct with members `_0`, `_1`, ..., one generated struct per distinct tuple type, named by the C name scheme of §6.8.

### 4.4 Strings
- `str(a)` is a builtin type: a shared borrow of a sequence of bytes, held as a pointer and a length. It is the canonical form; `str` written alone is sugar for `str(_)`, with the lifetime elided and inferred as for `ref(_, T)` (§4.2). A `str(a)` has the same borrow rules as `slice(a, u8)` (§10.4): it is a shared view, it never owns, and it may not outlive the memory it borrows.
- The lifetime `static` names storage that lives for the whole program. A string literal has type `str(static)` and static storage (§10.9). `str(static)` is accepted wherever `str(a)` is expected, for any `a`.
- The length is read in constant time and is never found by scanning for a terminator.
- **Lowering.** A `str(a)` lowers to the C struct `{ const uint8_t *ptr; size_t len; }`, with the layout of `slice(a, u8)` (§4.3); `.len` reads `len`. A string literal lowers to a static `const uint8_t` array holding its bytes followed by one NUL byte, and the `str` points at the bytes with `len` excluding the NUL; the NUL is not part of the `str` and code may not rely on it, except that a C-string conversion of a literal may use it (§4.4 last bullet).
- `==` and `!=` on `str` compare contents through the prelude `PartialEq(str)` implementation (§7.1); `<`, `<=`, `>`, `>=` use the prelude `PartialOrd(str)` implementation. There is no built-in pointer comparison for `str`.
- A `str(a)` is a sequence of bytes. `s.len` returns its byte length (`usize`), `s[i]` returns the `u8` byte at `i` (bounds-checked), `s[lo..hi]` returns a sub-string of type `str(a)` with the same lifetime (bounds-checked), `for b in s` iterates over its `u8` bytes (§8.5), and `raw_ptr(s)` returns `ptr(u8)` (§13.1). The language does not check that the bytes are UTF-8; decoding into `char` is explicit (§4.1).
- A `str(a)` that is not a literal is made only from a borrow whose lifetime is `a`: from a `[]u8` view `slice(a, u8)` by a library conversion (`std/utf8`, which may check UTF-8), or from owned or GC-backed text through a borrow of its owner. A function that returns a `str` other than `str(static)` ties it to its source like any borrow result, by name or by elision (§9.3, E010).
- Conversion to and from C `char*` (NUL-terminated) is explicit, through the `std/str` types of `spec/memory.md` §4a: owned text is `String`; `CString` owns NUL-terminated bytes and `CString.as_ptr` lends a `ptr const c_char` tied to a borrow of it; the compile-time function `cstr` of `std/str` (`str.cstr("...")`, called through the import alias) converts a compile-time `str` (a literal, a raw string, or a `const` of type `str(static)`) to a `CStr(static)` without allocation: it rejects an interior NUL with E601, naming the byte offset, and emits its own static `const uint8_t` array with exactly one trailing NUL; `CStr.from_ptr` reads a C string as `CStr(a)`/`str(a)`. Making a `str(a)` from a raw pointer is a conversion from a raw pointer to a borrow and requires `unsafe` (§12.3); the program then asserts the lifetime `a`.

### 4.5 Growable arrays and hashtables
- A growable array holds elements, a length, and a capacity. It is the library generic `Vec(T)` of `std/vec` (`spec/modules-and-tooling.md` §2). The language requires that its storage comes from a named allocator (§11.1), that indexing with `x[i]` works as in §7.1, and that `for` over it uses the iterator protocol of §8.5.
- A hashtable maps keys to values. It is the library generic `Map(K, V)` of `std/map` (a typed table; the dynamic key-value object is `Dyn`, `spec/dyn.md`), the alias `type Map(K: type, V: type) = HashMap(K, V, SipHash13);` of the three-parameter `HashMap(K, V, H)` (`spec/lib/map.md`). The language requires that its storage comes from a named allocator (§11.1) and that indexing with `m[k]` and `m[k] = e` work as in §7.1. **Iteration order (resolving):** `Map`, `Set`, `DynMap` and `json.stringify` iterate in insertion order, at run time and at compile time (§3.2), so the random hash seed affects timing only and never observable output. Two maps with the same entries are equal under `PartialEq`/`Eq` whatever their order, and `Map` and `Set` have no `Hash` in v1.
- Both take their storage from a named allocation mechanism (§11.1).

### 4.6 Function types and function values
- A function type is `(A, B) -> R`, and `->` is right-associative. Function types are first-class: they can be stored, passed, and returned. A parenthesised type list is a function type only when `->` follows it; otherwise it is a tuple type (§4.3d).
- A **function value** is any callable value of a function type.
- A **function literal** is the syntax `(params) => body`. It does not imply that it captures anything.
- A **closure** is a function literal that captures at least one variable of the function it appears in (§9.5). Its storage and lifetime are explicit: a non-escaping stack closure has type `ref(a, (A) -> R)` (sugar `&((A) -> R)`) or `mut(a, (A) -> R)` (sugar `^((A) -> R)`), and an escaping closure has type `own((A) -> R)` or `gc((A) -> R)` (§9.5, §11.5).
- **Closure types.** A constructor applied to a function type is always a closure type, never a pointer to a function-pointer variable: `ref(a, (A) -> R)` and `mut(a, (A) -> R)` are stack closures and `own((A) -> R)` and `gc((A) -> R)` heap closures, with the representations of §9.5. Borrowing a variable `f` that holds a plain function pointer, `&f` or `^f`, yields a closure of the matching kind whose environment pointer is null and whose function pointer is `f`'s value; calling it calls `f`. There is therefore no type for "a borrow of a function pointer"; a function pointer is `Copy` and is passed by value. Closure types take part in region subsumption as `ref`/`mut` do, contravariant in the parameter types and covariant in the result and in the captured region `a` (`spec/borrow-checker.md` §10.6).
- An **anonymous function** is a function literal that captures nothing. It is a function value, not a closure. An anonymous function has no environment: it lowers to a plain C function pointer, and calling it costs the same as calling a plain C function. Passing a capturing literal where a plain function pointer is expected is error E016 (§4.8).
- A **function pointer** is a plain C function pointer of a function type, with no environment.
- A **named function** is declared with `const name = ...` or `fn name(...)` (§6.3). It captures nothing.

### 4.7 Qualifiers
- `const` marks a binding or value that cannot be written through (deep immutability for owned values): a `const` binding of type `own(T)` cannot be mutated through or exclusively borrowed with `^c`; mutating the pointee requires a `var` binding. A `const` borrow cannot be written through.
- `volatile` is not a qualifier in Craft. Hardware access uses the `unsafe` builtins `volatile_read(p)` and `volatile_write(p, v)` (§12.3, §13.1, `spec/memory.md` §3); no other volatile form is planned.

### 4.8 Equivalence and conversion
- Two types are equal when they have the same type constructor (or, for a primitive or a declared type, the same name) and their term arguments are equal (rules.md G.5.2). Term arguments are compared by normal form, structurally and up to renaming of bound variables (rules.md C.3). A type that contains a call is normalised first, using the facts in scope. If the call stays neutral, the type is compared by its written form: two neutral types are equal only when their written forms are identical, and otherwise the comparison is an error that asks for a fact (rules.md G.5.3). A comparison that needs a term with no normal form (a trap, or running out of fuel) is reported as "type not comparable", not as a mismatch (rules.md G.5.4). There are no implicit conversions, and there is no subtyping except region subsumption: a type that names a longer lifetime is accepted where the same type with a shorter lifetime is expected, as the variance rules of `spec/borrow-checker.md` §10.6 allow (`str(static)` for `str(a)`, `ref(a, T)` for `ref(b, T)` when `a` outlives `b`). Two different type constructors are never related.
- There are no implicit conversions between numeric types. A numeric conversion is written with `as`, as in `x as u8`. The value conversions `as` performs are exactly these; any other `as` between value types is an error:

  | From | To | Result |
  |---|---|---|
  | integer type (any of §4.1, `usize`, `isize`, `c_*`) | integer type | the value modulo 2ⁿ of the target width, read in the target's signedness: widening sign-extends a signed source and zero-extends an unsigned one; narrowing keeps the low bits. Never traps. |
  | integer type | `f32`, `f64` | the nearest representable value, ties to even (IEEE 754 round to nearest); every integer of at most 64 bits is within the finite range of both types |
  | `f64` | `f32` | rounded to nearest, ties to even; a value beyond `f32`'s finite range gives ±infinity; NaN stays NaN |
  | `f32` | `f64` | exact |
  | `f32`, `f64` | integer type | truncated toward zero; a NaN, or a truncated value outside the target's range, traps at run time (§14.2) |
  | `bool` | integer type | `0` for `false`, `1` for `true` |
  | integer type | `bool` | error (write `x != 0`) |
  | `char` | integer type | the scalar value, then the integer-to-integer rule (`'é' as u8` keeps the low 8 bits; write `as u32` for the full value) |
  | integer type | `char` | the value when it is a Unicode scalar value (§4.1); otherwise a trap at run time |
  | `u8` | `char` | always valid (U+0000 to U+00FF), never traps |
 | plain enum (§4.3b) | integer type | the variant's discriminant (§4.3b); an error at compile time when the target type cannot hold every discriminant |
  | integer type | plain enum | error: there is no checked conversion in `as`; write a `match` or call the compiler-provided `E.from_int(n)` (§4.3b), which returns `Option(E)` |
 | payload enum, struct, array, slice, `str` | anything | error; an array or slice is viewed as a slice with `a[..]` or `^a[..]` (§4.3) |

 Lowering: where C99 leaves a conversion implementation-defined or undefined (an unsigned value to a narrower signed type, C99 6.3.1.3p3; a `double` outside `float`'s range, 6.3.1.5p2; a float outside an integer type's range, 6.3.1.4p1), the generated code tests the value first and produces the result in this table through operations C99 defines, so no conversion in safe code reaches C99 undefined or implementation-defined behaviour.

- Conversion between a raw pointer and an owned or borrowed type, between distinct raw pointer types (`ptr(T) as ptr(U)`), or between a raw pointer and an integer (`ptr(T) as u64` / `u64 as ptr(T)`) requires `unsafe` (§12.3).
- Conversion from `gc(T)` to `own(T)` requires `unsafe`.
- A capture-free function value is accepted where a C function pointer of the same signature is expected, with no conversion written. This includes arguments of C callback parameters and of foreign functions. Elsewhere the conversion is written with `as`, as in `f as (i32) -> i32`.
- A closure is not accepted where a function pointer is expected. Passing one is error E016. A function pointer does not convert to a closure.

## 5. Literals

- **Integer literals:** `42`, `0xFF`, `0o17`, `0b1010`. Underscores may separate digits. Without a type from context, an integer literal is `i32`. A literal written with a leading `0` and no base letter is decimal (`010` is ten); octal is always written `0o`.
 - **Range.** After inference (including the default `i32`), the literal's value must be representable in its type: `0xFFFF_FFFF` as an `i32` and `300` as a `u8` are errors, not wrapped. Write the value in a type that holds it (`const m: u32 = 0xFFFF_FFFF;`) and convert explicitly with `as` (§4.8). A literal preceded by unary `-` is checked as the negative value, so `-128` fits `i8`. For `usize`, `isize` and the `c_*` types the check uses the range of the named C type on the target (§13.2, §14.3).
- **Floating literals:** `1.5`, `1e9`, `2.5e-3`. Without a type from context, a floating literal is `f64`. Write `f32` explicitly where single precision is wanted, for example `const x: f32 = 0.1;`.
- **Boolean literals:** `true` and `false`.
- **Null:** `null`, the null raw pointer (§4.2).
- **String literals:** `"text"`, of type `str(static)` (§4.4). Escapes are `\n`, `\t`, `\r`, `\0`, `\\`, `\"`, and `\xHH`.
- **Interpolated string literals:** `f"..."`, raw `rf"..."`/`fr"..."`, are expressions of type `std/str.String` (`spec/grammar.md` §1.6). They stream literal text and `{expr}` formatting calls left to right into a freshly allocated String; `{{`/`}}` escape braces. Interpolated expressions are borrowed, not moved. A compile-time-checked `:spec` selects `?` Debug, `x`/`X` hex, `b` binary, `o` octal, `.N` precision, `04` zero-padded width, or `[fill][<|^|>][width]` alignment. The compiler injects the `std/str` and `std/fmt` dependencies. Inside a `comptime fn`, an f-string folds to `str(static)` via `meta.concat`/`meta.format_fstring`; a direct `io.print`/`println`/`eprint`/`eprintln` sink with a single f-string streams into a `Printer` without an intermediate `String` allocation.
- **Character literals:** `'a'`, `'é'`, `'\u{1F600}'` have type `char`. Escapes are those of string literals, plus `\u{HEX}`. A character literal that is not one scalar value is an error.
- **Duration literals:** an integer literal written in decimal, with no `_` after its last digit, followed with no space by one of the suffixes `ms`, `s`, `m`, `h` is one token, a duration of type `u64` in milliseconds: `250ms` is 250, `5s` is 5000, `2m` is 120000, `1h` is 3600000. The value after scaling must fit `u64`, else it is an error. A hex, octal or binary literal, or a floating literal, takes no duration suffix (`0x10s` and `1.5s` are errors). Duration literals are used by `scope timeout(d)` and the library calls of `spec/concurrency.md` (`sleep`, `select` timeouts); elsewhere a duration is an ordinary `u64`.
- **Letters after a number.** Apart from the duration suffixes above and the exponent of a floating literal (`1e9`), an identifier character directly after a numeric literal is an error (`10u8`, `5sec`, `3x`); Craft has no integer suffixes, and a literal takes its type from context (§4.8, type-inference.md §4). A space or an operator must separate a literal from a following name.
- **Raw string literals:** `r"..."`, and `r#"..."#` with any number `n >= 1` of `#` on each side (`r##"..."##`, and so on), have type `str(static)` like any string literal. The body is verbatim: no escape is processed, a `\` is an ordinary byte, and the literal may span lines, with each line end normalised to `\n`. A raw string ends at the first `"` followed by `n` `#` characters (for `r"..."`, at the first `"`), so `r#"say "hi""#` holds `say "hi"`. The body is the source bytes verbatim, subject only to the source-file encoding rule of §1.1; no other check is made on it, and a NUL is allowed as in ordinary literals (a `str` has no UTF-8 invariant, §4.4). The lexer starts a raw string where an `r` is immediately followed by `"` or `#`; otherwise `r` begins an identifier. A raw string that is not closed before the end of the file is E115.

## 6. Declarations

### 6.1 Variables
- `const x: T = e;` declares an immutable binding of type `T` with value `e`.
- `const x = e;` declares an immutable binding whose type is that of `e`.
- `var x: T = e;` declares a mutable binding. `var x = e;` and `const x = e;` infer the type bidirectionally from `e` and subsequent uses (`spec/type-inference.md`). Private `fn` declarations may also omit parameter and return types, and any non-`pub` type may contain holes `_` that are inferred (`x: ref(_)`). An omitted or hole-only parameter or return type is inferred only to a plain value type: ownership and access modes (`own`, `ref`, `mut`, slices, `str`, `ptr`, `gc`, trait objects, function types) are never inferred and must be written (`spec/type-inference.md` §2).
- **Destructuring bindings.** `const (a, b) = e;` and `var (a, b) = e;` destructure a tuple (§4.3d), and `const Request { header, body } = req;` and `var Request { header: _, body, .. } = req;` destructure a struct (§4.3a), into new bindings, with an optional type on the whole pattern: `const (q, r): (u64, u64) = divmod(17, 5);`. The binder is a name, `_`, a tuple binder, or an irrefutable struct pattern with the field-pattern syntax of `match` (shorthand fields, `f: p`, `_`, `..` and nested patterns, `spec/control-flow.md` §2; `spec/grammar.md` §2.6); a pattern that can fail to match (a literal, range or variant pattern, directly or nested) is error E300, and the fix is `match`. `_` in a position binds nothing. Each name follows the rules of §6.2, and a field named from outside its declaring unit must be `pub` (§6.6, E204).
 - **Moves and drops.** A `const`/`var` destructuring is one atomic move of its source place (`spec/borrow-checker.md` §10.2): the source is `Moved` afterwards, each bound part becomes a fresh binding owning that part (`const` or `var` as written), and every owner part the pattern does not bind (`_` or omitted with `..`) is dropped at the destructuring statement in reverse field order. A struct whose type implements `Drop` (§9.8) may not be destructured by value (E002); move the whole value so its `drop` runs, or use `Option`/`take`/`replace`.
- The `const` and `var` keywords follow Zig's bindings (research-docs/zig.md, Variables).
- Immutability of a `const` binding is a rule of the language, checked before lowering. The C output may omit the C `const` qualifier, so a `const` binding is not guaranteed to be a C `const` object in the generated code.
- A declaration without an initializer gives zero initialization: `var x: T;` is zero of `T`, as struct fields are. It is allowed only when `T` is `Zeroable` (below); for any other `T` the declaration must be given an initial value, and omitting it is error E301. Reading an uninitialised value does not exist. A `const` must have an initializer; `const x: T;` is an error.
- **`Zeroable(T)`** is a prelude protocol with no operations, like `Copy` (§9.8). It holds exactly for the types whose all-zero bit pattern is a valid value, and the compiler implements it for those types only; user code may not write `implement Zeroable`. The `Zeroable` types are:
  - the integer types, `f32`, `f64`, `bool`, and `char` (zero is `false`, `0`, `0.0`, and U+0000);
  - `ptr(T)` (zero is `null`), and `slice(a, T)`, `slice_mut(a, T)` and `str` (zero is the empty view: a null pointer and length 0, which is never dereferenced);
  - a plain enum that has at least one variant (zero is its first variant);
  - an array `[N]T` whose element type is `Zeroable`, and a struct or tuple whose fields are all `Zeroable`;
  - an enum with payloads whose first variant has no payload or a payload of `Zeroable` types (zero is the first variant, with a zero payload).

 `own(T)`, `ref(a, T)`, `mut(a, T)`, `gc(T)`, function values and closures (§4.6), trait objects (`spec/generics.md` §5), types that implement `Drop` (§9.8), and every type that contains one of them outside a payload-enum variant other than the first are not `Zeroable`, because their zero value would be a null owner, borrow or callee, or a value whose `drop` would run on state the program never made. In a generic body, zero initialization of an abstract `T` needs the constraint `Zeroable(T)` (§9.8). Zero initialization is required in exactly these places, each of which is a type error when the type is not `Zeroable`: a declaration without an initializer (local or top-level, §6.4), a field omitted from a struct literal (§4.3a), an element omitted from an array literal (§4.3), and `box_zeroed(T)` (§11.2).

### 6.2 Scope
- A name is visible from its declaration to the end of its block.
- A name may not be declared twice in the same block.
- A name declared in one branch of a conditional is not visible after it.
- A name may not shadow a name of an enclosing block; declaring one is an error, except for a prelude name below.
- **Shadowing a prelude name.** A local binding, a parameter or a pattern binder may reuse a *prelude name* (§13.1): the prelude is an outer ambient scope consulted only when no binding of the enclosing chain has the name, so the binder wins in its scope and an unshadowed prelude reference resolves as before. New prelude names therefore never break a user local or parameter. Primitive scalar type names — the integer types (`i8`..`u64`, `isize`, `usize`), `f32`, `f64`, `bool`, `char`, the `c_*` types and `void` — stay unshadowable: declaring a local, parameter or binder with one is E201. `str`, `vec` and every other prelude name may be shadowed. Shadowing an own-unit item, a module qualifier, an unqualified import or an enclosing local is still E201, and a top-level item may not take a prelude name (E209, §13.1).
- **Names in one namespace.** Local bindings, parameters, top-level items, type names, module qualifiers from `use name = include(...)` and `use name = cinclude(...)` share one namespace, and prelude names are its outermost scope, shadowable by a local binding, parameter or pattern binder only as the bullet above states. A module qualifier is a top-level name of its unit: declaring a local, parameter or item with the same name is the shadowing or duplicate-declaration error above (E200 range, §15.2), so an alias can never be hidden by a local.
- **Resolving `a.b`.** In `a.b` and `a.b(args)`, the name `a` is resolved first, by the ordinary scope rules, and its kind decides the meaning: a value (local, parameter, `const`, global) gives a field access, or a method call by §6.7 when no field `b` exists; a module qualifier gives the `pub` item `b` of that module; a type name gives the method, associated function or enum variant `b` of that type (`Circle.area(&c)`, `Shape.Circle(r)`, `Dyn.from(...)`). Because the namespace is shared, at most one of these applies, and there is no fallback from one kind to another. When `a` is itself a path (`io.json.parse`), the rule applies left to right.

### 6.3 Functions
- A function literal has the form `(params) [-> R] => body`, where the body is an expression or a block `{ statements }`. The optional result type `-> R` comes before `=>`.
- A named function has one of two forms:
  - `const name = (params) -> R => { ... };`
  - `fn name(params) -> R { ... }`
- In both forms the return type follows `->`. A function with no value returns `void`, written `-> void`.
- Both forms declare the same kind of function and may be used interchangeably.
- **Diverging functions.** An `fn` declaration may write the contextual word `diverges` in place of `-> R`: `fn fatal(msg: str) diverges {... }`. The function never returns; its result type is `void`, and it has no `->`. The marker is part of the declaration only (§8.2): it is not part of the function type, and it is not written in function literals or in the `const name =...` form.
  - **Check.** A function marked `diverges` is well formed when its body contains no `return` and the exit node of its control-flow graph is unreachable (`spec/borrow-checker.md` §10.3): a call of a diverging function has no successor, and `while true { ... }` with the literal `true` and no `break` that targets it has no exit. Otherwise the declaration is error E019 (`diverges` function may return); the diagnostic names one path that reaches the end of the body or a `return`. Infinite recursion passes.
 - A foreign declaration (`extern "C" { fn exit(code: c_int) diverges; }`) and an intrinsic declaration (§3.1) may carry the marker; it is trusted and not checked.
  - A protocol operation cannot be marked in v1, and a diverging function is not allowed in a proposition or proof (rules.md C.5). The marker is recorded in the unit interface (`spec/modules-and-tooling.md` §1).
- Closure literals use only the `=>` form. They are not named with `fn`.
- Parameters are immutable unless declared `var`.
- **No overloading.** A name denotes at most one function in a scope (§6.2), and a type declares at most one method of a given name (§6.7). A call is never resolved by its argument types. A function that accepts several argument types is a generic function constrained by a protocol (`fn f(T: type, x: T) where R(T)`, `spec/generics.md` §1), and the call is dispatched through the unique implementation of `R` (rules.md H.4). Two declarations of one name in a scope are an error, even with different signatures.

### 6.4 Constants and globals
At the top level of a unit:
- `const NAME: T = e;` declares a compile-time constant. Its initializer must be a compile-time constant expression (or a function literal, §6.3); a call of a folded prelude intrinsic such as `u32.max_value()` is one (§3.2); runtime-computed top-level `const` initializers are an error. A float constant expression (§3.2) is a constant expression for this rule, so `const PI: f64 = 3.141592653589793;` and `const HALF: f32 = 1.0 / 2.0;` are allowed.
- `var NAME: T = e;` or `var NAME: T;` declares a mutable static-storage global. Its initializer, if given, must be a compile-time constant expression; if omitted, it is zero-initialized (§6.1), which requires `T` to be `Zeroable`. **Static globals are never dropped.** No drop runs for a top-level `var` or `const`, at exit or otherwise; values stored in or reachable from one live until the process ends. Its type may need a drop and may contain `own(T)`. The initializer is still a compile-time constant and allocation is never constant, so a global holds an owner only after code stores one through interior mutability or, for a `var`, by assignment; an overwriting assignment to a `var` global drops the old value (§10.3). `Mutex` and `RwLock` globals are never destroyed (`spec/concurrency.md` §5.6). So `const CACHE: Mutex(Option(own(Table))) = Mutex.new(None);` is legal. Top-level `var` globals lower directly to C99 static-storage variables with no pre-`main` runtime initialization.
- **Lowering of top-level `const`.** A top-level `const` lowers to a C `static const` object, except that a `const` whose type contains an interior-mutability type (§7.2) lowers to a non-const C static, never read-only memory. A `var` global is never `const`-qualified.
- **Access to a `var` global is unsafe.** Reading, writing, or borrowing (`&G`, `^G`) a top-level `var` is allowed only inside an `unsafe` block (§12.3); elsewhere it is error E401. The borrow checker is per function (§10), so it cannot see a loan on a global held by a caller, and tasks (§10.11) may run any function concurrently; the `unsafe` block is where the programmer takes responsibility for exclusivity and data races.
- **Safe shared state.** A top-level `const` is visible to every function and every task, so its type must implement `Sync` (`spec/concurrency.md` §3); a `const` whose type is not `Sync` is an error. Safe code reads it, or forms `&G` (a `ref` with static lifetime), and never writes it (E003). Mutable shared state that safe code may touch is a top-level `const` of a `Sync` type with interior mutability, such as `Atomic(T)` or `Mutex(T)` (`spec/concurrency.md` §5), which mutates through its `ref` methods. Its constructor is a constant constructor (`Atomic.new`, `Mutex.new`, `RwLock.new`, `Condvar.new`, `spec/concurrency.md` §5.6), and its C object is emitted without the C `const` qualifier (§6.1).
- **Struct-literal constants.** A top-level `const` (and a `pub const`) may be initialised by a struct literal of constant fields, `pub const OPTS: Opts = Opts { fast: true, n: 3 };` (§3.2, §4.3a). It lowers to a C static with a designated initializer, `static const Opts OPTS = {.fast = 1,.n = 3 };`, with no run-time initialisation; a type that contains interior mutability lowers to a non-`const` C object. A top-level constant is never dropped.
- A `const` in a block is an immutable local binding (§6.1), and its initializer may be any expression of the right type.

### 6.5 Type declarations
`struct` declarations are described in §4.3a. `enum` declarations, plain and with payloads (tagged unions), are described in §4.3b. Enumerations take part in `match` (§8.4). Generic structs and enums, and struct and enum lifetime parameters, are in `spec/generics.md` §1 and §2. A type alias `type Name = T;` is transparent: `Name` denotes the same type as `T` (identical under §4.8 equality), and a name lookup that needs a type's associated functions goes through the alias, so after `type Map(K: type, V: type) = HashMap(K, V, SipHash13);` the call `Map.new()` resolves to `HashMap(K, V, SipHash13).new` (§6.7). An untagged C-style `union` lowers to a C `union` whose fields are read only inside `unsafe`; both are specified in `spec/generics.md` §3.

### 6.6 Visibility
- A top-level item is private to its unit (its file, §2.1) by default. The keyword `pub` makes it visible to units that import it. `pub` applies to functions, methods, constants, structs, and enums.
- A private item is invisible in other units, so two units may each define a private item with the same name and different signatures. This is the `static` function of C.
- A struct is visible in another unit only when it is `pub`, as functions are. A `pub` struct is visible to every unit that imports its unit (§2.1). Struct fields are private to the defining unit by default; marking a field `pub field: Type` makes it accessible from other units. A struct literal `Name { ... }` outside the declaring unit is allowed only when every field of the struct is `pub`; if any field is private, the literal is error E204 even when the private field is omitted, so another unit can never create a value whose private fields hold zero or chosen values. Such a struct is created through a `pub` function of its unit. Destructuring a struct pattern outside the unit follows the same rule for the fields it names, and `..` may skip private fields.
- A method (§6.7) is private by default and is `pub` only when marked. A method is declared in the unit that declares its type, and two declarations of the same method for one type are an error (§6.7).
- The C name of every item, including methods, is the mangled name of §6.8, which includes the declaring unit, the type and the method name, so a method never shares a C name with a function or with a method of another type. Only `pub` items have external linkage; a private item never clashes at link time.
- `static` and `extern` are not used for visibility; `pub` is the only visibility keyword (§1.4).

### 6.7 Methods
A method is a function declared with a type name before its name. The receiver is an explicit first parameter named `self`, with an explicit type.

**Associated functions of builtin type constructors.** A builtin type constructor may have associated functions, declared in the prelude as intrinsic declarations: `gc`, with `gc.new(v)`, `gc.zeroed(T)`, `gc.try_new(v)` and `gc.from_box(p)` (§11.4, §13.1), and `str`, with `str.from_bytes(b)`, the unchecked byte view (`spec/lib/utf8.md`). The integer types' prelude methods and `min_value()`/`max_value()` follow the same rule (§7.1 "Integer methods"). `gc.name` resolves through the type constructor (a type gives an associated function), so it never names a module; user code cannot add associated functions to a builtin constructor.

**Lookup through a type alias.** A type alias is transparent (§6.5), so `Alias.name` and the method call `x.name(...)` look `name` up on the type the alias denotes, with the alias's arguments substituted: given `type Map(K: type, V: type) = HashMap(K, V, SipHash13);`, `Map.new()` is `HashMap(K, V, SipHash13).new()` and `m.get(k)` on a `Map(str, i32)` is `HashMap.get`. The alias adds no associated function of its own.

The receiver of a method is an explicit first parameter named `self`, with an explicit type:

```
struct Circle { x: f32, y: f32, r: f32 }

fn Circle.area(self: &Circle) -> f32 {
    const PI: f32 = 3.14;
    return self.r * self.r * PI;
}

// in a function body:
const a = Circle.area(&c);
```

- The receiver's mode is part of the signature (§9.2): `self: &T` is a shared borrow, `self: ^T` an exclusive borrow, `self: T` a value that the call moves. `&T` and `^T` are the type sugar of §4.2 for `ref(_, T)` and `mut(_, T)`, so `self: &Circle` and `self: ref(Circle)` are the same type. A call passes the receiver in exactly the mode the signature declares; the call site never changes it.
- A function whose result is not `void` must return a value on every path (§8.7).
- A method is declared in the unit that declares its type. A primitive type takes methods only in the prelude, and a foreign C type needs a Craft `struct` wrapper first (rules.md G.4.0, H.3). Two declarations of the same method for one type are an error in any case (rules.md H.2).
- A method name must differ from every field name of its struct. A clash is an error at the method declaration, naming the field.
- A type that implements `Deref` (§7.2) may not declare a method with a `self` receiver; it is error E321 at the method declaration. Its operations are qualified associated functions, so `a.b` never has to choose between a method of the type and a method of its target.
- Method-call syntax: `c.m(args)` is sugar for the qualified call `C.m(adj(c), args)` to `fn C.m` in the unit that declares `C` (requiring `pub` outside that unit, §6.6); dispatch is static. Run-time dispatch is through the trait objects `dyn_ref`, `dyn_mut` and `dyn_own` of `spec/generics.md` §5 (rules.md H.5, H.6). `Circle.area(&c)` is the same call written out. Receiver adjustment `adj(c)` depends on the declared `self` mode and `c`'s static type:
 - `self: T`: `const T` or `var T` copies if `Copy` else moves; `own(T)` (`const` or `var`) moves the `T` out of the allocation and frees it, as `unbox(c)` does (§13.1), so `c` is `Moved` afterwards; `ref(T)` and `mut(T)` copy `*c` when `T` is `Copy` and are otherwise errors (a move out of a borrow); `gc(T)` copies `*c` when `T` is `Copy` and is otherwise an error (E001).
  - `self: ref(T)`: `const T`/`var T` forms `&c`; `ref(T)` passes `c`; `mut(T)` reborrows as `ref(T)` (§7.2); `own(T)` and `gc(T)` deref-borrow `&*c` (§7.2).
  - `self: own(T)`: `var own(T)` or `const own(T)` moves `c`; every other form is an error (a method that consumes an allocation must be given one).
  - Any receiver form not listed for a mode is an error that names the declared mode and the form the call would need.
  - `self: mut(T)`: `var T` forms `^c`; `mut(T)` reborrows as `mut(T)` (§7.2); `var own(T)` deref-borrows `^*c` (§7.2); `const T`, `const own(T)` (deep `const`), `ref(T)`, and `gc(T)` (E001) are errors.
- Calling `x.m()` where `x` has an abstract type parameter `T` is an error: only operations listed in `T`'s protocols are in scope (rules.md H.5).

### 6.8 C names
The C99 output names every entity it emits by the rules below. The names are fixed so that generated code never collides with itself, with C keywords, or with the C library, and so that a C name can be mapped back to the Craft entity (`craft --demangle`).

- **Exact names.** These keep their name unchanged in C:
  - foreign functions and foreign types (§13.3), and everything a `cinclude`d header declares;
  - the entry point `main` (§2.3);
 - a function declared `pub extern "C" fn name(params) -> R {... }`, which defines a Craft function under the exact C name `name` so that C code can call it. Its parameter and result types must be C-ABI compatible (§13.3); it is not a method, not generic, and not a closure. `name` must not be a C99 keyword or reserved identifier (C99 7.1.3) and must not begin with `sc_`; otherwise it is error E402.
- **Mangled names.** Every other function, method, top-level `const` or `var`, struct, enum, union, generic instantiation, and generated helper type (slice structs, payload structs, closure environments, tuples) has the C name `sc_` followed by its encoded path:
  - the path is a sequence of components, each a one-letter kind tag followed by the identifier's length in decimal and the identifier: `U` for each component of the declaring unit's path (the canonical path of the source file that declares the item, relative to its search root, with `/` and `.` as component breaks and `-` written as `_2d`), `F` for a function or `const`/`var` name, `T` for a type name, `M` for a method name, `H` for a generated helper kind;
  - a generic instantiation appends `G`, then the encoding of each compile-time argument (a type by its own path without the `sc_` prefix, a primitive as `P` plus its length and name, a constant as `C` plus its decimal digits, with `n` for a minus sign), then `E`;
  - for example, `pub fn Circle.area` declared in `geom/shapes.craft` is `sc_U4geomU6shapesU2scT6CircleM4area`, and a function `int` in `main.craft` is `sc_U4mainU2scF3int`.
 The encoding is reversible because every identifier is preceded by its length, and a mangled name never equals a C99 keyword, a reserved identifier, or a name the C library declares. C names of the form `sc_` followed by an upper-case letter are reserved for mangled names; libcraft's own C names use `sc_` followed by a lower-case letter.
- **Locals, parameters, labels, and fields.** A local variable, parameter, label, or field of a Craft-declared struct, enum payload, or union keeps its name in C unless the name is a C99 keyword, a C99 reserved identifier, begins with `sc_`, or is defined as a C macro or file-scope name by a header that the output includes (§13.3). Such a name is emitted as `sc_X` followed by the name, for example `int` becomes `sc_Xint` and `errno` becomes `sc_Xerrno`.
- **Linkage of instantiations and helpers.** A generic instantiation (`spec/generics.md` §1) or an inferred private polymorphic function (`spec/type-inference.md` §5) is emitted as a `static` function in every C translation unit that uses it, even when the generic is `pub`; generic type instantiations and generated helper types are emitted as type definitions in every unit that uses them, with identical mangled tags and members. Only non-generic `pub` items have external linkage. Whether function pointers to the same instantiation taken in different units compare equal is unspecified (§7.1).
- The names shown in lowering examples in this document (`slice_u8`, `Shape_Circle`, `Shape_Rect`) are illustrative; the emitted names follow this section.
- Diagnostics, `#line` directives and the proof report name entities by their Craft names. `craft --demangle` maps a mangled C name, for example from a debugger or linker message, back to its Craft name.

## 7. Expressions

### 7.1 Operators
Operators are listed from the highest precedence to the lowest. This table is the complete precedence of Craft expressions. Binary operators are left-associative unless the table says otherwise.

| Level | Operators | Associativity | Notes |
|---|---|---|---|
| 1 | `f(x)`, `a[i]`, `a[lo..hi]`, `x.f`, `T{...}`, `e?` | postfix | `?` propagates an `Err` or `None` (`spec/errors.md` §2.2); `a?.f` and `f(x)?` group as written; a range index is postfix, so `a[0..n].len` needs no parentheses |
| 2 | `-x`, `!b`, `~x`, `&x`, `^x`, `*p` | prefix | `&x` shared borrow, `^x` exclusive borrow; `&a[lo..hi]` and `^a[lo..hi]` borrow the place `a` as a shared or exclusive slice (§4.3), never a temporary slice |
| 3 | `x as T` | left | conversion; it applies to a prefix expression, so `-x as T` is `(-x) as T` and `&x as dyn_ref(a, R)` is `(&x) as dyn_ref(a, R)` (`spec/grammar.md` §2.8) |
| 4 | `*`, `/`, `%` | left | integer division truncates toward zero |
| 5 | `+`, `-` | left | |
| 6 | `<<`, `>>` | left | `>>` on signed values is arithmetic |
| 7 | `&`, `^`, `\|` | left, one operator only | bitwise; binds tighter than comparison, so `x & MASK == 0` is `(x & MASK) == 0`. A chain may repeat one operator (`a & b & c`), but mixing different ones without parentheses (`a \| b & c`, `a ^ b \| c`) is an error |
| 8 | `==`, `!=`, `<`, `<=`, `>`, `>=` | none | comparison; `a < b < c` and `a == b == c` are error E106, write `a < b && b < c` |
| 9 | `&&` | left | short-circuit logical AND on `bool` |
| 10 | `\|\|` | left | short-circuit logical OR on `bool`; `a \|\| b && c` is `a \|\| (b && c)`, as in C |
| 11 | `e or fallback`, `e or else (x) { ... }` | none | short-circuit fallback on `Result` and `Option` (`spec/errors.md` §2.3); `a or b or c` needs parentheses (E106) |

- **Ranges.** `lo..hi` and `lo..=hi` are not general operators: a range appears only in range indexing `a[lo..hi]` (§4.3), in the iterated expression of `for i in lo..hi` (§8.5), and in range patterns (`spec/control-flow.md` §2). Each bound is a level-10 expression (it may not contain `or` without parentheses), so `a[i + 1..n - 1]` is `a[(i + 1)..(n - 1)]`.
- **Mixed bitwise operators need parentheses.** The three bitwise operators share level 7, and Craft does not give them C's separate levels. A level-7 chain may use only one of `&`, `^` and `|`; an expression that combines two of them at the same level without parentheses is error E108. The diagnostic gives the C grouping as the fix (`a | (b & c)` for `a | b & c`, `(a ^ b) | c` for `a ^ b | c`), so code ported from C keeps its meaning when the suggestion is applied. Shifts, arithmetic and comparison mix with bitwise operators by their levels without parentheses.
- **Assignment is a statement, not an expression.** `p = e;` and the compound forms `p op= e;` (`op` one of `+`, `-`, `*`, `/`, `%`, `&`, `|`, `^`, `<<`, `>>`) are statements (`spec/grammar.md` §2.6 `assign_stmt`). They have no value, cannot be chained (`a = b = c` is error E107) and cannot appear inside another expression or a condition. The right-hand side `e` is a complete level-11 expression.

- Indexing `x[k]` is defined through the protocol `Index(T, K, V)` (rules.md B.3, B.7). When `x` has type `T`, `x[k]` means `get(&x, k)`, and when `x` already has type `ref(T)` it means `get(x, k)`, with the `get` that the implementation of `Index(T, K, V)` binds. `get` returns `V` by value, so `x[k]` yields a copy of the element.
- **Built-in raw-pointer indexing.** For a base expression of type `ptr(T)`, `x[k]` is resolved by the built-in raw-pointer rule of §7.2, before any `Index*` protocol lookup; `ptr(T)` has no prelude `Index*` implementation and user code may not add one (the same way `ptr(T)` has no user-satisfiable role for array/slice indexing). The value, shared-place and exclusive-place context rules apply to `p[i]` as to array indexing: value context reads `T`, shared-place yields a shared borrow of the element place, exclusive-place yields an exclusive borrow; the write forms lower to the same place write as `*(p + i) = e`. A missing `unsafe` context is E400, not E505.
- If `T` has no applicable indexing implementation and implements `Deref(T, U)`, the index is resolved on `U` once (§7.2); the same order applies to range indexing and to the operands of `==` and `<`.
- The four indexing protocols are prelude protocols with these signatures (rules.md B.7):

  ```
  protocol Index(T: type, K: type, V: type) {
      fn has(self: ref(T), key: K) -> bool;
      fn get(self: ref(T), key: K) -> V requires(has(self, key));
  }
  protocol IndexRef(T: type, K: type, V: type) {
      fn has(self: ref(T), key: K) -> bool;
      fn get_ref(a: lifetime, self: ref(a, T), key: K) -> ref(a, V) requires(has(self, key));
  }
  protocol IndexMut(T: type, K: type, V: type) {
      fn has(self: ref(T), key: K) -> bool;
      fn get_mut(a: lifetime, self: mut(a, T), key: K) -> mut(a, V) requires(has(&self, key));
  }
  protocol IndexSet(T: type, K: type, V: type) {
      fn set(self: mut(T), key: K, value: V);
  }
  ```

 `IndexSet.set` inserts or replaces (for a hashtable) or replaces, dropping the old value (for an array element); it has no `requires`, and the prelude implementations of arrays and slices bounds-check the key (§4.3). A type may implement any subset of these four protocols, at most once per protocol for a given `(T, K)` (rules.md H.2). Range indexing `a[i..j]` and `^a[i..j]` (§4.3) are slice constructions, not `Index*` calls; on a library type they go through `AsSlice`, `AsSliceMut` or `AsStr` (§4.3).
- **Place context.** Every expression is in one of three contexts: *value* (its value is used), *shared place* (operand of `&`, base of a field access, index or method call whose receiver is `self: ref(T)`, or the base of any place in shared-place context), or *exclusive place* (operand of `^`, target of `=` or of a compound assignment, base of a field access, index or method call whose receiver is `self: mut(T)`, or the base of any place in exclusive-place context). Context propagates inward through `x.f`, `x[k]` and `*x`: the base of a place has the context of the place. An index `x[k]` uses:
  - in value context: `Index.get`, yielding `V` by copy;
  - in shared-place context: `IndexRef.get_ref(&x, k)` (or `get_ref(x, k)` when `x` is a `ref(T)`), yielding `ref(_, V)`. If `T` has no `IndexRef` implementation but has `Index` with `V: Copy`, the element is copied into a temporary and the place is read from the copy; this fallback applies to reads only;
  - in exclusive-place context: `IndexMut.get_mut(^x, k)`, yielding `mut(_, V)`. There is no fallback: a missing `IndexMut` is E505 naming `IndexMut` and the expression, so a write never lands in a copy;
  - as the whole target of `x[k] = e`: `IndexSet.set(^x, k, e)` when `T` implements `IndexSet`, otherwise `*get_mut(^x, k) = e`.

  So `x[i][j] = e` is `set(get_mut(^x, i), j, e)` (or `*get_mut(get_mut(^x, i), j) = e` when the element type has no `IndexSet`), `x[i].f = e` is `get_mut(^x, i).f = e`, and `const n = x[i][j];` is `get(get_ref(&x, i), j)`; no base is ever copied in an exclusive context.
- **Compound assignment.** `p op= e`, where `p` is an index place `x[k]`, evaluates `x` and `k` once. If `T` implements `IndexMut`, it is `{ const r = get_mut(^x, k); *r = *r op e; }`. Otherwise, if `T` implements `Index` and `IndexSet` and `K` is `Copy`, it is `{ const kk = k; set(^x, kk, get(&x, kk) op e); }`. Otherwise it is E505 naming `IndexMut`. On a hashtable, `m[k] += 1` therefore traps when `k` is absent (the `requires` of `get_mut`); inserting a default is a library operation (§4.5). Compound assignment to any other place `p` is `p = p op e` with the place evaluated once.
- **Lookup cost.** A `has` check runs before `get`, `get_ref` or `get_mut` only when the `requires` clause is not discharged statically (rules.md C.3a); for the prelude implementations (arrays, slices, `str`, hashtables) an implementation may fuse the check with the lookup. A lookup that reports absence without trapping is a library function returning `Option(ref(a, V))` (§4.5).
- Arrays, slices, `str`, and hashtables get compiler-provided implementations in the prelude only (rules.md G.4.0): `str` and `[]T` implement only `Index` and `IndexRef`; arrays, `^[]T` (`slice_mut`), and mutable hashtables implement all four (with `Index` only when `V: Copy`). Arrays and slices take an integer index of any integer type (§4.3). A growable array takes an integer index. A hashtable takes a key of its key type by value, so `m[k]` needs `Copy(K)`; every other lookup is a library method taking `ref(K)` or, for string keys, `str` (`get(&k)`, `get_str("name")`, `spec/lib/map.md`).
- An index into an array, slice, or growable array is bounds-checked (§4.3). An index into a hashtable whose key is absent traps in safe code: it is the run-time check of the `requires` clause of `get` (rules.md B.4). A checked lookup that reports absence is part of the library (§4.5).
- Bitwise operators (`&`, `|`, `^`, `~`) apply to all signed and unsigned integer types using their two's-complement bit representation, and do not apply to `bool`.
- Equality (`==`, `!=`) is defined on integers, floats (IEEE-754: `NaN != NaN`), `bool`, `char`, plain enums, `ptr(T)`, and capture-free function pointers (two pointers to the same instantiation of a generic function taken in different translation units may compare unequal, §6.8). Ordering (`<`, `<=`, `>`, `>=`) is defined on integers, floats, `char`, and `ptr(T)` (pointer ordering is allowed only inside `unsafe`); `bool` has no ordering and no `PartialOrd`/`Ord` implementation. Structs, arrays, payload enums, and `str` have no built-in `==`; they compare by content through the prelude and library implementations of `PartialEq` and `PartialOrd` (below). On a constrained type parameter the operators resolve through `PartialEq(T)` and `PartialOrd(T)`; the total protocols `Eq(T)` and `Ord(T)` add only laws (`Ord` also requires `Eq`, with `lt_equals` tying them), and `f32`/`f64` implement only the partial ones, so generic code that needs a total order (`where Ord(T)`) rejects floats (`spec/generics.md` §4).
- **Lowering of comparisons.** The operations take borrowed operands, `equals(a: ref(T), b: ref(T)) -> bool` and `lt`, `le` likewise (lifetimes elided independently), and the operators are `a == b` = `PartialEq.equals(&a, &b)`, `a != b` = `!PartialEq.equals(&a, &b)`, `a < b` = `PartialOrd.lt(&a, &b)`, `a <= b` = `le(&a, &b)`, `a > b` = `lt(&b, &a)`, `a >= b` = `le(&b, &a)`. (1) Both operands are evaluated left to right before any borrow is formed; `>` and `>=` swap only the argument order; the loans last for the call, so `v == v` is accepted and `x == f(^x)` is E001. (2) An operand of type `ref(T)` or `mut(T)` compares through to the pointee, as in the `Index` rule above; borrows have no `PartialEq` of their own, and `ptr(T)` keeps the built-in `==`. (3) A non-place operand (`make_string() == s`) is a temporary that lives to the end of the full expression and is then dropped (§7.5). (4) Primitives lower inline to the C `==` and `<`. The prelude and the library implement the protocols for `str`, slices, arrays, tuples, `Option`, `Result`, `String` and `Vec(T)` with the content and lexicographic-order rules of `spec/generics.md` §4; a derive compares field by field with `equals(&a.f, &b.f)` (`spec/lib/derive.md`).
- **`sizeof` and `alignof`.** `sizeof(T)` and `alignof(T)` are primary expressions with a type argument only, and have type `usize`. They are pure and C.5-admissible (rules.md C.5). **Run-time use** (everywhere, including generic bodies): the form is lowered per instantiation to C `sizeof(T')`, and `alignof(T)` to `offsetof(struct { char c; T' t; }, t)` through the libcraft macro `SC_ALIGNOF(T)`; no layout model is needed, and a generic body is checked once, the form being a `usize` expression. **Compile-time use** (an array length, a `when` condition, `eval`, a top-level `const` initialiser, a pattern, a proof term): `T` must be concrete, and the value comes from the layout model of `std/target` (the primitive sizes and alignments and the C struct-layout rule, §14.3); an abstract `T` in such a position is E609. For every compile-time-evaluated `sizeof`, `alignof` and `meta.offset_of` the generated C carries the check `typedef char sc_layout_chk_N[(sizeof(T') == V) ? 1: -1];` (with `SC_ALIGNOF` or `offsetof` in place of `sizeof` for the others), and a failure is E408, naming the type, the target and both values (§14.3). Special types: `void` has size 0 (emitted as the constant 0, never C `sizeof(void)`) and alignment 1; `[0]T` and a struct with no fields have size 1 (§4.3, §4.3a); borrows, slices, `str`, `own`/`gc`/`ptr`, function pointers and `dyn_*` have the size of their lowered representation (§2.4, §4.3, §4.4, §9.5); `Dyn` has the size of its handle. `sizeof` or `alignof` of `type`, `token` or another compile-time-only type (§3.2), a bare protocol name, an opaque `extern "C"` type or a closure literal type is an error (E608 for a compile-time-only type). `sizeof(Vec(T))` in the generic body of `Vec` is a run-time use only. The `std/meta` functions `size_of` and `align_of` do not exist; `meta.offset_of` and the field reflection functions stay.
- Shift counts: a shift whose count is negative or not below the width of the left operand traps at run time.
- Division and remainder by zero are rejected at compile time when the divisor is provably zero. Otherwise they trap at run time, with a diagnostic naming the operation. `MIN / -1` and `MIN % -1` for signed types are handled the same way: rejected when provable, otherwise a trap.

### 7.2 Borrows and dereference
- `&x` creates a shared borrow of the place `x`, and `^x` creates an exclusive borrow of it (§4.2).
- `*p` requires `p` to be a valid, non-dangling borrow or an owned pointer. Dereferencing a raw pointer requires `unsafe`.
- Field access through a pointer or borrow is automatic: `p.f` means `(*p).f` when `p` is a borrow or an `own`/`gc` pointer to a struct. Indexing through a borrow or an `own`/`gc` pointer is automatic too. A raw `ptr(T)` does **not** auto-dereference.
- In C99 output, field access through a pointer or borrow lowers to `->`: `p.f` becomes `p->f`. A borrow lowers to the C pointer it wraps, so the same `->` applies to `ref` and `mut` values.
- **Auto-dereference through borrows.** Field access and indexing apply to a `ref(_, T)`, `mut(_, T)`, `own(T)` or `gc(T)` value as if it were `T`: `c.data` with `c: mut(_, Chunk)` means `(*c).data`. A raw `ptr(T)` is never auto-dereferenced, inside or outside `unsafe`: field access and method calls require an explicit `*` (`(*p).f`, `(*p).m()`), and whole-value access is `*p`.
- **Raw pointer field access and methods.** `p.f` and `p.m()` on `p: ptr(T)` are an error (E200, naming the explicit fix); write `(*p).f` and `(*p).m()`. Inside `unsafe`, `*p` is a place of type `T` and ordinary field/method syntax applies to that place. The explicit dereference is the unsafe operation; `(*p).f` outside `unsafe` is E400.
- **Raw pointer indexing.** For `p: ptr(T)`, `p[i]` is a built-in indexing form, not an `Index`/`IndexSet` implementation. It requires `unsafe` (E400 outside an `unsafe` block). Inside `unsafe`, `p[i]` is exactly `*(p + i)`:
  - it is a place of type `T`, so reading, writing, `p[i] = e`, `p[i] op= e`, `&p[i]` and `^p[i]` follow the ordinary place rules;
  - `p: ptr const T` yields a read-only place; writing is E003 even inside `unsafe`;
  - the key is any integer type, as for arrays and slices (§7.1); no bounds check is performed, and `p` being `null` or the result lying outside its object is undefined behaviour (as for `*p` and pointer arithmetic, §7.3);
  - `p[i].f` is ordinary field access on the `T` place produced by `p[i]`; it is not an implicit dereference of `p`;
  - the rule applies only inside an `unsafe {}` block, not merely inside an `unsafe fn` body (§12.2).
- **Deref-borrowing and reborrowing.** The result of `&p` and `^p` is fixed by the type of the place `p` alone, never by the expected type:
  - `p: own(T)` or `p: gc(T)`: `&p` is `ref(_, T)` and `^p` is `mut(_, T)` (deref-borrow of the pointee; `^p` requires a `var` binding, and is E001 for `gc`). A borrow of the owner itself is never needed, because an `own(T)` is not `Copy` and every operation on the owner (move, `free`, `drop`, assignment) takes the place directly; there is no expression of type `ref(_, own(T))`. A `ref(_, own(T))` type can still arise from a field or element of type `own(T)` reached through `IndexRef` or through a borrowed struct, and auto-dereference (above) applies to it.
  - `p: mut(a, T)`: `&p` reborrows as `ref(b, T)` and `^p` as `mut(b, T)`, with `b` bounded by `a`, freezing `p` for the duration of `b` (§10.4).
  - `p: ref(a, T)`: `&p` is `p` itself (a copy of the shared borrow, of type `ref(a, T)`), and `^p` is E003.
 - `p` of a type `T` that implements `Deref(T, U)` (below): `&p` is `ref(_, U)` through `deref`, and `^p` is `mut(_, U)` through `deref_mut` (it needs `DerefMut(T, U)` and a `var` binding, otherwise E001 or E003); `*p` is a place of type `U`.
  - Any other `p` (a value type, a struct, an array, a slice, `str`, a raw pointer): `&p` is `ref(_, T)` and `^p` is `mut(_, T)` of `p`'s own type.
  So `&x` never has a type of the form `ref(_, ref(..))`, `ref(_, mut(..))` or `ref(_, own(..))`; these types exist but are formed only through fields, elements and generic substitution. In a generic body where the place has abstract type `T`, the last rule applies: `&p` is `ref(_, T)` whatever `T` is instantiated with (§9.8).
- **`Deref` and `DerefMut`.** The prelude protocols `Deref(T: type, out U: type) { fn deref(a: lifetime, self: ref(a, T)) -> ref(a, U); }` and `DerefMut(T: type, out U: type) where Deref(T, U) { fn deref_mut(a: lifetime, self: mut(a, T)) -> mut(a, U); }` let a smart pointer or guard stand for its target. Both are determining on `T` (`DerefMut`'s `U` is `Deref`'s), and a type implements them in its own unit (rules.md H.2, H.3), user smart pointers included. The prelude does not implement them for `own(T)` or `gc(T)`, so the built-in deref-borrow above and a user `Deref` never overlap. `Rc(T)` and `Arc(T)` may implement `Deref` (never `DerefMut`) next to `get`. `&g` and `^g` on a guard `g` are a shared and an exclusive loan on the place `g` for the lifetime of the result; the guard cannot be moved, dropped or reassigned while a derived borrow lives (`spec/borrow-checker.md` §10.4). No expression has type `ref(_, Guard)`: guard operations are consuming associated functions (`MutexGuard.unlock(g)`, `Ref.map(g, f)`) or live on the cell (`spec/memory.md` §2b).
  - **Resolution order.** For a method call, field access, indexing, range indexing (§4.3), a comparison operand (§7.1) and `for` over `&g`, an operand is resolved by its own type first; if nothing applies and its type implements `Deref`, by `U` once; then by the existing built-in steps through borrows, `own` and `gc`, and never an automatic step through `ptr(T)`. There is at most one user `Deref` step per resolution: no chains, write `*` for more.
 - **No `self` methods on a `Deref` type.** A type that implements `Deref` may not declare a method with a `self` receiver: E321, reported at the method declaration. Its operations are qualified associated functions, which keeps the no-fallback rule of `a.b`.
- **Interior mutability.** The types whose places may be written through a shared borrow form a closed list: `Atomic`, `Mutex`, `RwLock`, `Condvar`, `Cell`, `RefCell`, `Dyn`, `Task`, `Channel`, `Arena`, `Rc`, `Arc`, `Weak`, `ArcWeak`, `Logger`, `Signals`, and the targets of `gc` (`spec/rules.md` B.4). A type that contains one is interior-mutable. OS-handle types (`File`, `TcpStream`, `TcpListener`, `UdpSocket`, `Child`) change only external OS state and are not on the list. Reading an interior-mutable place in a contract, in a C.3a fact or in a proof is rejected (E513, E503), and `strong_count()` and `upgrade` are impure for the same reason (`Weak` and `ArcWeak` write counts through `ref` in `upgrade` and `clone`). **C lowering.** A place whose type is interior-mutable is never emitted as a C `const`-defined object (a top-level `const` is a non-const C static, §6.4), and a pointer to it is never `restrict`-qualified. `ref(_, T)` lowers to `const T *`, so a write through it is defined C only when the object is not `const`-defined. `restrict` is never emitted for borrows (it is dropped from C prototypes, §13.3).

### 7.3 Pointer arithmetic
Pointer arithmetic on a raw pointer `ptr(T)` requires `unsafe`, because forming a pointer outside its object is undefined in C. Inside `unsafe` it is allowed, and the result has the same type and access as its operand. `p[i]` on a raw pointer is the indexed form of pointer arithmetic and is equivalent to `*(p + i)`; it is allowed only inside `unsafe` (§7.2). There is no bounds check. Pointer arithmetic, including `p[i]`, requires a pointee type of known size; `ptr(void)` and pointers to function types are rejected (E300). Pointer arithmetic on `ref` and `mut` values is not part of the language: a borrow is converted to a raw pointer only inside `unsafe`.

### 7.4 Assignment and moves
- Assigning an owned value moves it (§10.2).
- Assigning through a borrow writes to its target. Writing through a shared borrow is error E003.

### 7.5 Calls and evaluation order
- **Evaluation order.** Every expression is evaluated left to right, and each operand is evaluated completely before the next starts. There is no unspecified order anywhere in safe code:
  - binary operators: left operand, then right operand (`&&`, `||` and `or` may skip the right operand);
  - calls: the callee expression, then the receiver (for `c.m(args)`, including its §6.7 adjustment), then the arguments left to right, then the call;
  - indexing and fields: the base, then the key, then the access;
 - assignment `p = e`: first the subexpressions of the place `p` (its base, then each key, left to right, as they appear), then `e`, then the store. For `x[k] = e` that is `x`, then `k`, then `e`, then `set` (or the store through `get_mut`, §7.1). The old value of an owner is dropped after `e` is evaluated and before the new value is stored (§10.3);
  - compound assignment `p op= e`: the place `p` and its keys are evaluated once (§7.1), then `e`, then the read-modify-write;
  - struct, array and tuple literals: fields and elements in the order written.
 The C99 lowering preserves this order, introducing temporaries where C leaves the order unspecified.
- Every argument is evaluated before the call.
- **Temporaries.** An owner produced by a non-place expression and then borrowed is a *temporary*. The borrow triggers are: the receiver adjustment of a method call (`make_string().len()`, §6.7), an operand of a comparison (§7.1), the library delegation of range indexing (§4.3), and an explicit `&e` or `^e` of a non-place owner (`&make_string()`). A temporary that is moved (passed by value, returned, bound) is not covered. A temporary lives until the end of its scope and is then dropped: for an `if` or `while` condition, before the block runs; for a `match` scrutinee or the iterable of a `for`, to the end of the whole statement; otherwise to the end of the enclosing statement (an expression statement, a `const` or `var` initialiser, `return e`, a call's arguments). There is no `let` extension: a borrow of a temporary that is still live after its scope ends (stored in a binding, returned, passed to a longer-lived place) is E010, with a note suggesting a binding for the owner. Temporaries are dropped in reverse creation order, after the value of the full expression is computed or moved. On an early exit (`?`, `or else return`, `break`) the temporaries already created are dropped on that path; a trap aborts the program and runs no drops. The discipline is that of §10.3.
- A borrow passed as an argument is live for the duration of the call, unless the result holds it (§10.5).
- **Two-phase borrows.** An exclusive borrow that the compiler forms for a call, namely the receiver adjustment `^c` / `^*c` of a `self: mut(T)` method (§6.7), the `^x` that an indexing desugaring passes to `get_mut` or `set` (§7.1, so `a[i] = a.len` is accepted), and the implicit reborrow of an exclusive view passed as an argument (§9.8), is *reserved* when it is formed and *activated* at the call, after every later argument has been evaluated. While reserved it behaves as a shared loan for direct accesses: the remaining arguments may read the borrowed place, but may not directly write, move or exclusively borrow it (E001). An argument may itself be a method call taking an exclusive receiver borrow of the same place (a nested call such as `v.push(v.pop())` or `s.bar(s.foo())`); that inner loan is formed, used and released during argument evaluation, and the outer activation conflicts only if the inner loan is still live. So both `v.push(v.len)` and `v.push(v.pop())` are accepted. An exclusive borrow written by the user (`^x` in the source) is active as soon as it is formed (`spec/borrow-checker.md` §10.4).
- Method-call syntax `c.area()` is defined in §6.7 (rules.md H.5).

### 7.6 Closure literals
- `(params) => expr` is a function value. Captures are implicit. An explicit capture list is written after the parameter list with the word `use`: `(params) use [x, &y, ^z] -> R => body` (the `-> R` is optional, as in §6.3). The list never comes before the parameters, so a `[` at the start of an expression is always an array type or array literal (§4.3), never a closure. A parser decides the form with bounded lookahead: after the `)` that closes a parenthesised group, `use`, `->` or `=>` makes the group a parameter list.
- **Capture modes.** The closure kind (§9.5) fixes how each outer variable it uses is captured:
  - shared stack closure `ref(a, (A) -> R)`: every used outer place is captured by shared borrow (`&x`), including `Copy` values, so the closure sees the current value;
  - exclusive stack closure `mut(a, (A) -> R)`: an outer place the body writes, or borrows with `^`, is captured by exclusive borrow (`^x`); every other used place by shared borrow;
  - owned `own((A) -> R)` and GC `gc((A) -> R)` closures: every used outer place is captured by value, copying a `Copy` value and moving any other (§10.2); a moved capture is `Moved` in the enclosing function after the literal.
- **Capture list.** An entry `x` captures by value (copy or move), `&x` by shared borrow, and `^x` by exclusive borrow. A capture list must name every outer variable the body uses, and an entry must agree with the closure kind: `&x` and `^x` are errors in an `own` or `gc` closure (E014), `^x` is an error in a shared stack closure, and a by-value entry `x` in a stack closure copies or moves `x` into the stack environment. A by-value capture of a non-`Copy` value in a stack closure moves it; the environment then owns it and drops it when the closure's frame ends.
- A capture of a borrow carries that borrow's lifetime (§10.6).

### 7.7 Conditional and `match` expressions
In expression position, `if c { ...; v } else { ...; w }` requires an `else` branch, and both blocks end in a tail expression (§8.2) of the same type. There is no implicit unit value. A chain is written `else if`. It lowers to a C conditional or to a temporary, and it is part of the core that `judge` evaluates (rules.md D.3). (For `if` in statement position, where `else` is optional, see §8.3.)

`match` (§8.4) may also be used in expression position: every arm block must end in a tail expression (§8.2) of the same type.

## 8. Statements and control flow

### 8.1 Expression statements
An expression followed by `;` is evaluated and its value discarded.

### 8.2 Blocks
A block `{ ... }` introduces a scope (§6.2).
- **Block values.** A block is a list of statements optionally followed by one *tail expression*: an expression with no `;` after it, as the last item before `}`. A block in value position (the branches of an `if` expression, the arm blocks of a `match` expression, a block used as an expression) must have a tail expression, and the block's value is the tail's value, of the tail's type. The tail is evaluated after every statement of the block and before the block's scope-end drops and `defer` blocks run (§8.8, `spec/borrow-checker.md` §10.3); a tail that borrows from a local of the block whose drop would end the borrow is E001.
- A block whose every path ends in `return`, `break`, `continue`, or a diverging call may stand in value position without a tail; it has no value and is accepted where any type is expected.
- **Diverging calls.** Craft has no bottom ("never") type and no value of a "never" type. A call to one of the diverging builtins `trap(msg)` and `unreachable()` (§13.1), to the `unsafe` intrinsic `longjmp` (`spec/errors.md` §5), or to a function declared `diverges` (§6.3), never returns: the expression is accepted where any type is expected (it unifies with every type, `spec/type-inference.md`), code after it on the same path is unreachable (a warning), and the borrow checker treats it as an exit edge with no drop points, as for a trap (`spec/borrow-checker.md` §10.3). The call has no drop points in the caller or the callee: no `defer` runs and owners are leaked, as for a trap; `os.exit` runs C `exit()` (stdio is flushed) and no Craft drops (`spec/lib/os.md`). A function whose body always traps but is not marked `diverges` still has its declared result type and is an ordinary function. A function marked `diverges` used as a value has the type `fn(A...) -> void`, and a call through such a value is an ordinary call. In the generated C a call of a trusted diverging function (foreign or intrinsic declaration) is followed by `sc_trap_unreachable()`, and the C prototype may carry the C macro `SC_NORETURN` (C99 has no `_Noreturn`).
- **`void`-typed value blocks.** When the value type is `void`, as for the handler of `expr or else (e) {... }` on a `Result(void, E)`, the block is in statement position: it needs no tail, and reaching its end yields the empty value (§4.1). The same holds for any other value block whose type is `void`. `r or else (e) { return; }` is therefore legal as an expression statement.
- A block in statement position (a function body, a loop body, the body of an `if` statement or `unsafe`) has no tail: writing an expression without `;` as its last item is an error unless the expression is itself a block-bodied form (`if`, `match`, `while`, `for`, `unsafe`, `{ ... }`) of type `void` (§1.3). There is no implicit unit value (§7.7).

### 8.3 `if`
In statement position, `if cond { ... }` has an optional `else { ... }` or `else if cond { ... }` branch. The condition has type `bool`; any other type is an error. In a dynamic file a condition of type `Dyn` is tested for truthiness instead (`spec/dyn.md` §3, rule 3); this applies to `if`, `else if` and `while`. (In expression position, `else` is required; see §7.7.)

**Condition position.** The expression between a keyword and the block it introduces is in *condition position*: the condition of `if` and `else if` (statement or expression form, §7.7), the condition of `while`, the scrutinee of `match` (§8.4), and the iterated expression of `for x in e`. At the top level of a condition position, an identifier, qualified name or call followed by `{` is never a struct literal (§4.3a); the `{` opens the block. Nested parentheses, brackets and argument lists lift the restriction. A `match` guard (`pattern if cond =>`, `spec/control-flow.md` §2) ends at `=>`, not at a block, so the restriction does not apply to it.

### 8.4 `match`
`match` is the only multi-way branch. `switch` is not a keyword or statement in Craft; `switch` is an ordinary identifier, and a C-style `switch` statement does not parse.

```
match value {
    1 => { ... }
    -1 => { ... }
    _ => { ... }
}
```

- Each arm is a pattern, `=>`, and a block.
- Patterns include integer/byte literals, inclusive ranges (`lo..=hi`), `bool` values, wildcard `_`, OR-patterns (`p1 | p2`), struct/tuple destructuring, enumeration and tagged-union payload bindings (§4.3b), and `if` guards (`spec/control-flow.md` §2).
- A `_` arm is required when the arms do not exhaust the scrutinee's type (for example, integer matches or partial enum matches). For an exhaustive `enum` or `bool` match where every variant/value is listed, `_` is omitted; writing a redundant `_` emits a warning.
- **`_` wildcard.** `_` is a wildcard *pattern*: it may appear anywhere a pattern may, including inside tuple, struct and variant patterns and in OR-patterns, and binds nothing. An unguarded top-level `_` arm is the catch-all arm; it is checked by the exhaustiveness rules above (required when the other arms do not exhaust the type, a warning when they do). There is no `default` keyword or arm: `default` is an ordinary identifier. A guarded arm (`p if c`) never counts as the catch-all.
- For an enumeration or tagged union, every variant must be covered (either explicitly or by `_` when intentionally non-exhaustive), or the diagnostic lists the missing variants (FR-14.5).
- **`pragma(non_exhaustive)` enums.** A `match` on an enum declared with `pragma(non_exhaustive)` (§3.1) that is written outside the declaring unit and has no top-level `_` arm is error E322, naming the pragma, even when every current variant is listed. Inside the declaring unit the exhaustiveness rules above apply unchanged, and listing every variant there leaves `_` out. Constructing variants, equality tests and `as` are unaffected.
- `match` lowers to a C99 `switch` when every pattern is an integer literal or `_`, and to an `if` chain otherwise.

### 8.5 Loops
- `while cond [decreases(e)] { ... }` repeats while `cond` is `true`.
- `for i in lo..hi { ... }` iterates over the half-open range `lo` to `hi - 1`.
- `for x in s { ... }` iterates over the elements of a slice, array, or `str`: `x` is a copy when the element type is `Copy`, and `ref(_, T)` otherwise. `for x in ^s { ... }` iterates with `x: mut(_, T)` over a `var` array or `^[]T` (`slice_mut`).
- **Binder patterns.** A `for` binder is the same irrefutable `binder` pattern used by `const`/`var` (`grammar.md` §2.7): `for (k, v) in &map { ... }`, `for Point { x, y } in points { ... }`, and `for _ in 0..n { ... }` all work. The pattern is matched against each item with the same rules as `const PAT = item;`; a refutable pattern is E300.
- **Iterator `for`.** Any other `for PAT in e {... }` uses the prelude protocols
  ```
  protocol Iterator(I: type, out T: type) { fn next(self: mut(I)) -> Option(T); }
  protocol IntoIter(C: type, out I: type) { fn into_iter(c: C) -> I; }
  ```
 - A type has at most one `Iterator` implementation over all `T`, and at most one `IntoIter` implementation over all `I`, so the item type is determined by the iterated type (an error at the second implementation, E506). For generic implementations the first arguments may not unify (rules.md H.2).
  - If the type of `e` implements `Iterator(I, T)`, `e` is the iterator. Otherwise its type `C` must implement `IntoIter(C, I)` with `Iterator(I, T)`, and the iterator is `into_iter(e)`. Otherwise the loop is E505.
 - **Forwarding through `mut`.** The prelude declares, headless and in the protocol's unit (rules.md H.3, place 1), `implement(a: lifetime, I: type, T: type) Iterator(mut(a, I), T) where Iterator(I, T)`, whose `next` calls `next` of `I` through the borrow. So for an iterator value held in a `var` binding, `for c in ^it {... }` iterates `mut(a, I)`, which implements `Iterator`, and advances `it` in place: after a `break`, `it` is where the loop stopped. `for c in it` still iterates a copy when `I` is `Copy` and consumes `it` otherwise. An iterator type must not declare its own `Iterator(mut(a, I), T)` implementation: `mut` is transparent to the orphan rule, so it would overlap the prelude's and be E506. rule that the prelude has no blanket `IntoIter(I, I)` is unchanged; this blanket is on `Iterator`.
 - **The "implements `Iterator`" test is a query.** The first step above asks whether the type of `e` implements `Iterator`; a match whose `where` clause then fails counts as "not implemented" and falls through to the `IntoIter` step. It is not the E505 of rules.md H.4 step 3. This matters because the forwarding implementation matches every `mut(a, C)`, including `^v` for a `Vec(T)`, where `where Iterator(Vec(T), T)` fails and `for x in ^v` must go on to `IntoIter(mut(a, Vec(T)), _)`. This is the only place in the language where a failed `where` is non-fatal (an explicit exception to rules.md H.4, noted there).
  - `e` is evaluated once. The loop means `{ var it = <iterator>; L: while true { match next(^it) { Some(x) => { body } None => { break L; } } } }`, where `it` and `L` are fresh hygienic names and `break`/`continue` in `body` refer to the `for` loop. `x` has type `T`.
 - The mode is written by the operand, as for borrows: `for x in c` consumes `c` when its type is not `Copy`; `for x in &c` iterates `ref(a, C)`, and `for x in ^c` iterates `mut(a, C)`, through their own `IntoIter` implementations. The iterator holds the borrow of `c` for the whole loop, so growing or otherwise conflicting with `c` in the body is E001 (§10.4).
  - The forms for ranges, arrays, slices and `str` above are built in and are tried first; they need no implementation.
  - An iterator `for` does not pass the structural termination check (§9.7); it may carry `decreases(e)` like `while`.
- The optional `decreases(e)` clause names a termination measure: `e` must have an unsigned integer type, and it must strictly decrease on every iteration path. It is never trusted: the checker verifies it by the structural patterns of rules.md C.4, and a measure it cannot verify records `termination of f` (§9.7).
- `for` loops may be generated by compile-time functions (§3.5).
- `break` and `continue` leave or continue the innermost loop, or an enclosing labelled loop (`name: while ...`, `break name;`, `continue name;`, `spec/control-flow.md` §3).

### 8.6 `goto`
`goto` is allowed only inside an `unsafe` block, and only to a label in the same block or an enclosing one. A `goto` outside `unsafe` is error E403. A jump may not enter the scope of an owned declaration, inside or outside `unsafe` (E403).
- **Leaving scopes.** A `goto` that leaves blocks behaves like `break` (§8.5, borrow-checker.md §10.3): before control transfers, the owners declared in every block being left and the `defer` blocks already executed there run in reverse declaration order, interleaved as at any other scope exit (§8.8). Jumping out of an inner block is allowed even when that block holds a `defer`; the block's executed `defer`s run in LIFO order as they do for `break`.
- **Backward jumps.** A `goto` to a label earlier in the same block, or in an enclosing block, may not jump backward over an owner declaration or a `defer` statement of the block that holds the label; doing so is error E403. Such a jump would leave the scope of that declaration, or register the `defer` twice, without leaving its block.
- **Forward jumps.** A `goto` to a label later in the same block, or in an enclosing block, may not jump forward over a `defer` statement of the block that holds the label; doing so is error E403. The jump stays in that block, so it would skip the `defer` on a path that has not left its scope, making the active `defer` stack depend on the path. Skipping a `defer` of a block that the jump leaves is not such a case: leaving runs that block's executed `defer`s as §8.5 and §8.8 require. Together the backward and forward rules make the active `defer` stack statically unique at every CFG point (§8.8, `spec/control-flow.md` §1).

### 8.7 `return`
`return e;` leaves the function with the value `e`. `return;` is allowed in a function whose result type is `void`. A function whose result type is not `void` must return a value on every path.

### 8.8 `defer`
Block-scoped `defer {... }` and error-exit `defer (e) {... }` run in LIFO order interleaved with owner drops (`own(T)` and `Drop` types, §9.8) on every scope exit (`spec/control-flow.md` §1). A `defer` statement borrows and moves nothing where it is written; its body's ownership and borrow effects are checked on each exit edge where it runs. Because a `goto` may not jump forward over a `defer` (§8.6), the active `defer` stack is statically unique at every CFG point.

### 8.9 `unsafe`
`unsafe { ... }` marks a block that performs unsafe operations (§12).

## 9. Functions

### 9.1 Declaration
A named function takes either form of §6.3. Parameters have the form `[var] name: Type` (immutable unless marked `var`, §6.3). A parameter's type carries its ownership or borrow constructor (§9.2).

### 9.2 Parameter ownership
- `own(T)`: the function takes ownership. The caller's value is moved into the parameter. On every path the function moves it, frees it, or lets it be dropped: an owner still `Owned` at scope exit, or on one branch of a join where another branch moved it, is dropped statically (§10.3, §10.7).
- `ref(T)` or `ref(a, T)`: the function borrows the argument for the duration of the call.
- `mut(T)` or `mut(a, T)`: the function holds an exclusive borrow for the duration of the call.
- `ptr(T)`: a raw pointer. The parameter carries no checks; using it requires `unsafe` to dereference.

### 9.3 Result type and borrows
- A function whose result contains a borrow (`ref`, `mut`, a slice, `str(a)`, a `dyn_ref`/`dyn_mut`, or a type with lifetime parameters) ties the result to the parameter or parameters it borrows from. The tie is a lifetime parameter declared among the parameters:

```
const list_get = (a: lifetime, list: ref(a, List), i: u64) -> ref(a, Item) => { ... };
```

- The lifetime may be omitted when the elision rules of `spec/borrow-checker.md` §10.6 decide it: the result takes the lifetime of the only borrow parameter, or of the `self` receiver of a method. `fn first(xs: []i32) -> ref(i32)` needs no name. Otherwise the result must name its source.
- Lifetime parameters are never passed at a call: each call infers them (`spec/borrow-checker.md` §10.6). `list_get(&l, 3)` calls the function above.
- A missing, ambiguous or incorrect annotation is error E010, and so is a body whose returned borrow needs a relation between lifetimes that the signature does not state (`b: lifetime + a`, §10.6). The diagnostic gives the signature, the return expression that creates the dependency, the parameters involved, and a suggested annotation.
- A function whose result is a value, `own(T)`, `ptr(T)`, or `gc(T)` holds no borrow of its arguments and names no lifetime.
- Lifetimes inside a function body are inferred (§10.5).

### 9.4 Nested functions
Named functions nested inside another function are not part of Craft. Anonymous functions (§4.6) and closures (§9.5) cover the cases a nested function would cover.

### 9.5 Closures
- A closure is a function literal that captures at least one variable of the function it appears in. A function literal that captures nothing is an anonymous function (§4.6).
- A capture-free function value is accepted where a function pointer is expected (§4.8).
- Closure environment storage is explicit and follows §11.1:
  - **Non-escaping stack closure:** `ref(a, (A) -> R)` (sugar `&((A) -> R)`) for a closure whose environment is immutable (shared captures only), or `mut(a, (A) -> R)` (sugar `^((A) -> R)`) for a closure that mutates captured state. Its environment lives on the defining frame's stack, and its lifetime `a` is bounded by that frame. Returning it or storing it past `a` is error E014. Lowering produces a two-pointer C struct `{ fn_ptr, env_ptr }`.
  - **Escaping owned closure:** `own((A) -> R)`, created explicitly with `box((params) -> R => body)`. It captures by value/move (capturing a local borrow is error E014) and may be stored and returned. It is freed with `free(f)` or dropped at scope end like any `own(T)`. Lowering produces a three-pointer C struct `{ fn_ptr, drop_ptr, env_ptr }`, where `drop_ptr` drops every captured owner (`own(T)` and `Drop` types, §9.8) in reverse capture order before freeing the environment.
  - **Escaping GC closure:** `gc((A) -> R)`, allocated explicitly from the GC arena (§11.4). Its environment follows §11.4: it may not capture an owner (E013).
- A closure that mutates captured state requires exclusive access (`mut(a, (A) -> R)` / `^((A) -> R)`) so mutable environments cannot be aliased or called re-entrantly (§10.4).
- A closure that outlives a borrow it captured or its defining stack frame is error E014.

### 9.6 Composition and currying
A function may take closures as parameters and return an escaping closure (`own((A) -> R)` or `gc((A) -> R)`). Partial application is provided by library functions over closures.

### 9.7 Recursion
Recursion is allowed. A function that a proposition or a type argument unfolds, and every proof def, takes the structural termination check of rules.md C.4. Mutually recursive run-time functions are checked together as one strongly connected component of the call graph with a common measure; a group that fails records the single assumption `termination of {f, g,...}`. Mutual recursion among proof defs is an error. A range `for` and an element `for` over an array, slice or `str` pass. A `while` or iterator `for` passes when it carries a verified `decreases(e)` termination measure (§8.5; an unsigned measure checked by the structural patterns of rules.md C.4); without one, it does not pass, and each law that unfolds such a function records `termination of f` as an assumption (rules.md G.4.2, C.6). All other code is not checked for termination. Compile-time code is bounded by the fuel budget of §3.2.

### 9.8 Generic functions and compile-time functions

Craft has one generics mechanism: monomorphised generic functions, methods, structs and enums (`spec/generics.md` §1). Compile-time functions (`comptime fn`) are syntax macros and are not a generics mechanism.

- **Compile-time functions.** A `comptime fn name` takes syntax (tokens and ASTs, §3.5), and its arguments are not evaluated. `eval(e)` evaluates an expression at compile time when a value is needed. A `comptime fn` may take a `T: type` parameter to build syntax that names the type, but it is not checked against constraints and is not instantiated: the call is replaced by the syntax the function returns, and that syntax is checked where it is spliced (§3.1, §3.5).
- **Generic functions.** A generic function, method, struct or enum declares compile-time parameters before its value parameters: `T: type`, `a: lifetime`, and `const n: T` for a compile-time constant of an integer, `bool` or `char` type (`spec/generics.md` §1):

```
fn max(T: type, a: T, b: T) -> T where Ord(T) {
    if a < b { return b; }
    return a;
}

const m: i32 = max(x, y);        // T inferred as i32
const n: u8 = max(u8, 3, 7);     // T given explicitly
```

- **Parameter kinds.** `T: type` receives a type. It may be given explicitly at a call or inferred from the value arguments when unambiguous (`spec/type-inference.md` §2); explicit compile-time arguments are given all together as the leading arguments, and each argument is read in the kind of its parameter (§4.2). `a: lifetime` is inferred at calls (§9.3). `const n: T` receives a compile-time constant (§3.2) and may appear in types, as in `[n]T`. Value parameters are ordinary run-time parameters, evaluated once at the call in the order of §7.5.
- **Checking at definition.** The body is type-checked and borrow-checked once, where it is defined. Each type parameter is abstract, and the `where` constraints are all that is known about it. On an abstract type the body may use only the operations of its constraints (protocols, §9.9), including the operators those protocols bind (`spec/generics.md` §4), moves and borrows, and the type as an argument to a type constructor. Any other use is error E512, which names the operation, the parameter and the constraints in scope. A copy of an abstract value needs `Copy(T)` (see below), and zero initialization of one needs `Zeroable(T)` (§6.1). An instantiation never produces a type or borrow error that the definition check did not report; the only errors at a call are E505 (an unsatisfied constraint), E500 (a semantic constraint that fails its mode), and the type-level comparisons of G.5 (E501, E502).
- **Constraints.** Constraints are written universally as `where R(T)`; the former `where T: R` sugar was removed by grammar simplification Tier 2. A protocol with several parameters is written in full, as in `where Index(T, K, V)`. At each call, each constraint is checked with the concrete arguments: when no implementation exists, the call fails with E505, which names the protocol with its arguments, the failing clause, the generic function and its definition, and the call site. A duplicate or overlapping implementation is E506. A semantic constraint with a mode (§9.9) is discharged with the arguments substituted; a failure is E500.
- **`where` on type declarations.** A `struct`, `enum` or `union` may carry a `where` clause of protocol constraints (`spec/grammar.md` §2.2); proposition constraints and lifetime-outlives constraints are errors at the declaration. The constraint is checked at every type expression `S(A1,..., An)` after substitution (signatures, locals, fields, casts, generic arguments, nested types, aliases, trait-object payloads): a concrete argument without an implementation is E505 at the type expression, naming the declaration's `where` (`Cell(String)` fails where it is written); an abstract argument needs the constraint from the `where` clauses in scope or the implied bounds, otherwise E505, and the protocol propagates to a type that holds the constrained type (`struct W(T: type) { c: Cell(T) }` needs `where Copy(T)`). Implied bounds hold in the type's own methods, in implementations whose first argument is `S(params)`, and (amended by) in any function or method whose parameter or return types contain `S(args...)`, transitively through type arguments and the constructors that wrap them, so `fn f(K: type, m: &Map(K, i32))` needs no restated `where Hash(K), Eq(K)`; a `S(T)` written only in a body still restates the constraint (the E505 hint says so), and the assumption environment of stays fixed. Dispatch is unaffected (rules.md H.2 ignores `where`, H.4 instantiations are already well-formed). `spec/generics.md` §1 has the details.
- **Instantiation.** Each distinct tuple of concrete compile-time arguments produces one instantiation, in which each protocol operation is bound to the function that the unique implementation names (rules.md H.4). Instantiations are emitted as `static` C functions and types in each unit that uses them. An imported `pub` generic is instantiated from the checked body that its unit's interface exports (§2.1).
- **Hygiene.** Identifiers in the body resolve at the definition, as in any function.
- **Computed type arguments** are allowed, for example `max(ptr(i32), p, q)`. They are compared under G.5 (E501, E502).
- **Copy.** `Copy(T)` is a prelude protocol with no operations. User code may not write `implement Copy` (rules.md G.4.0). The compiler implements it for exactly these types:
  - **Copy:** every primitive (integers, `usize`, `isize`, the `c_*` types, floats, `bool`, `char`); `ptr(T)`; `gc(T)`; the shared views `ref(a, T)`, `slice(a, T)` (`[]T`) and `str(a)`; `dyn_ref(a, R)`; capture-free function values (function pointers, §4.6); non-escaping shared closures `ref(a, (A) -> R)`; GC closures `gc((A) -> R)`; transparent foreign aggregates whose members are `Copy` (§13.3); and arrays, tuples, structs and enums whose parts are all `Copy`.
 - **Not Copy:** `own(T)` and `own((A) -> R)`; the exclusive views `mut(a, T)`, `slice_mut(a, T)` and `dyn_mut(a, R)`; mutating stack closures `mut(a, (A) -> R)`; `dyn_own(R)`; every type that implements `Drop` (below), including `Task`, lock guards, `Rc`, `Arc` and `Arena`; every `struct` or `enum` declared with `pragma(no_copy)` (below); and every aggregate that contains one of these at any depth.
 - **`pragma(no_copy)`.** The item pragma of §3.1 on a `struct` or `enum` declaration makes that type not `Copy` even when all its parts are: the compiler does not implement `Copy` for it, so a use of a value of the type moves it (§10.2) and a constraint `where Copy(T)` on it is E505 at the call (§9.8, Constraints). The type is move-only and nothing more: it does not by itself need a drop (no `Drop` is implied, so it stays outside the "needs a drop" analysis, `Zeroable` is decided by its fields as before, and `Send` and `Sync` are structural and unchanged). The pragma is not inherited by a type that contains the marked type, which is non-`Copy` because of its part. Iterators of the library (for example `SliceIter`, `Utf8Chars`) are not marked and stay `Copy` (`for c in it` iterates a copy, `for c in ^it` advances `it`, §8.5); a generator of `std/rand` is marked, so it is never copied by accident.
 - **Using a non-Copy value moves it** (`spec/borrow-checker.md` §10.2), with one exception for exclusive views: when a place of type `mut(a, T)`, `slice_mut(a, T)` or `dyn_mut(a, R)` is passed directly as a call argument (including the receiver) to a parameter of the same exclusive type, the call reborrows it implicitly, as if `^*m` were written. The reborrow lasts for the call, or longer if the result carries its lifetime (§9.3), and `m` is usable again afterwards. The mode does not change, so this is not an implicit conversion. In every other position (initialization, assignment, return, struct literal field, capture by an escaping closure) the exclusive view moves, and a later use of the source is E002; write `^m` (§7.2) to reborrow there instead.
 - `Copy` says nothing about threads: `Send(T)` and `Sync(T)` are separate structural prelude protocols (`spec/concurrency.md` §3), and a `Copy` type such as `ptr(T)` or `gc(T)` is neither.
- **Drop.** `Drop(T)` is the prelude protocol `protocol Drop(T: type) { fn drop(self: mut(T)); }`. It gives a type a destructor, which is how library types such as `Rc(T)`, `Arc(T)`, `MutexGuard(a, T)` and `Arena` release what they hold.
  - An implementation of `Drop` is written only in the unit that declares the type (rules.md H.3); the body of `drop` is checked like any function and may use `unsafe` blocks. Primitive, pointer, borrow and C foreign types cannot implement it.
 - **`may_dangle`.** Dropping a value uses a lifetime `a` of a type argument according to the Drop-Check Rule of `spec/borrow-checker.md` §10.4: a type parameter `P` of a `Drop` implementation is `may_dangle` when it appears in no `where` constraint of the implementation and its bound `drop` body contains no `unsafe` block, or when the implementation is declared `unsafe implement` and carries `pragma(may_dangle(P))` (§3.1, `spec/generics.md` §4). `pragma(may_dangle(...))` names type parameters only; a lifetime parameter is always used. The constraint is E505: `may_dangle` on a non-`Drop` implementation, on a `implement` not declared `unsafe`, with no argument, on a parameter that is not a type parameter of the implementation, or on a parameter named in the implementation's `where` clause (E206 when attached to an item other than a `implement`). A `may_dangle` type argument is still used when the argument type itself uses the lifetime on drop. `own(T)` treats `T` as `may_dangle`; `ref`, `mut`, slices, `str(a)`, `dyn_ref` and `dyn_mut` have no `Drop` implementation and use no lifetimes on drop, and an arena region is never `may_dangle` (§11.3).
 - A type that implements `Drop`, and every aggregate that contains one at any depth, *needs a drop*. Such a type is an owner (`spec/borrow-checker.md` §10.1): it moves, is not `Copy`, is not `Zeroable` (§6.1), and is released exactly once by scope-end drop, by overwriting assignment, or by the builtin `drop(x)` (§13.1), unless it lives in static storage until exit (§6.4); a drop runs in the order of borrow-checker.md §10.3: the type's own `drop` runs first, with an exclusive borrow of the value, and then its fields are dropped in reverse declaration order.
  - `drop` is never called by name. Writing `T.drop(...)` or `x.drop()` is an error; the builtin `drop(x)` consumes `x` and runs the drop at that point.
 - The body of `drop` cannot move out of `self` (a `mut` borrow), cannot return a value, and must not trap; a trap in `drop` aborts the program. A `drop` that unwinds into another drop does not exist, because Craft has no unwinding.
  - A type that needs a drop may not appear inside `gc(T)` (E013, §11.4), as an element of an arena allocation (`spec/memory.md` §1), or as a field of a C-style `union` (`spec/generics.md` §3). An `own(T)` whose `T` needs a drop runs `T`'s drop before freeing the allocation; `dyn_own(R)` runs it through the vtable (`spec/generics.md` §5).
  - In a generic body, an abstract `T` is assumed to need a drop: values of `T` move and are dropped, and a `where Copy(T)` constraint is what allows copying.
- Law, contract, and proof syntax is in §9.9. The rules are in `spec/rules.md` (normative); `spec/rules.md` only redirects there.

### 9.9 Protocols, laws, contracts, and proofs
This section lists the forms. The rules are in `spec/rules.md`, whose parts B, C (including C.3a), D, F, G, H and I are normative, with the same standing as `spec/borrow-checker.md`; its part E is informative. For laws, contracts, implementations, proofs and the checker the more specific rule in `spec/rules.md` governs; a disagreement between the two documents is a defect.

- `protocol Name(T: type,...) {... }` is a named set of operations and laws over type parameters. `implement Name(Args) {... }` states that a type meets it, binding each operation to a function with `const`. An implementation is written in the unit that declares the protocol or in the unit that declares the head type of its first argument (orphan rule, rules.md H.3), and at most one exists for a protocol and argument list in the whole program (rules.md B.3, B.5, H.2). An implementation may be generic, `implement(T: type) R(Vec(T)) where P(T) {... }`; two implementations of one protocol whose argument tuples unify overlap and are E506, with no specialisation, and a call dispatches to the single matching implementation after checking its `where` clause (E505 when it fails) (rules.md B.5, H.2, H.4). Prelude protocols are implemented for primitive types only in the prelude; a user protocol may be implemented for primitive types in its own unit (rules.md G.4.0). `Drop`, `unsafe implement` (for `Send`, `Sync` and, with `pragma(may_dangle)`, `Drop`) and methods are written only in the unit that declares the type.
- `theorem name(params) -> P [by mode] (; | block)` states a proposition and, with a body, its proof def: `theorem f(...) -> P { body }` desugars to its canonical obligation (the checker's law line) plus `comptime fn f(...) -> P { body }` (`vis` applies to the obligation; the proof def is unit-local). `theorem f(...) -> P [by mode];` is the claim alone, and `theorem f(...) -> P;` with neither body nor mode is **open** (it fails the gate, and the report says `open`). Inside a `protocol` the line is `theorem f(...) -> P;` (no mode); inside a `implement` it is `theorem f by mode;`. A body implies `by proof`; a body with any other mode is E515 (rules.md B.2).
- A contract is `requires(e)` and `ensures((r) => e)` after a signature, with `by mode` for the `ensures` clauses. `old(x)` appears only in `ensures`, for a `mut` parameter of copyable type (rules.md B.4, G.4.6). At a call site in ordinary code, `requires` is discharged statically only by the fuel-free structural judgment `G |- e ==> b` (rules.md C.3a), whose facts are dropped when a `Mut` loan on one of their variables is created, not only when the variable is assigned by name; if `b = false` it is a compile-time error, otherwise it lowers to a run-time check, evaluated after the call's arguments and before the body, that traps when false (`runtime` gate level). `requires` and `ensures` expressions, and every function they call, must be contract-pure (no `unsafe`, foreign calls, allocation, writes outside their own locals, `var` globals, interior-mutable reads, tasks or I/O; E513), so emitting or eliding the check never changes behaviour (rules.md B.4).
- `prop` is a compile-time type of propositions, built with `eq` and `holds` and by implication `(P, Q) -> R` (curried right-associatively for propositions only; runtime function types in §4.6 are uncurried). The prelude has a dependent pair `exists(x: T, P(x))` (rules.md B.1, G.4.7) and the dependent function type `forall(x: T, P(x))`, whose introduction and elimination are core rules (rules.md B.1, C.2); both are written as quantifier primaries (`spec/grammar.md` §2.9). A proof is a `comptime fn` whose result is a `prop` (or the body of a `theorem`), and it is checked, never run (§3.1).
- A theorem's obligation (law) and its proof def are declared in the same unit (file). The obligation may unfold functions of that unit and `pub` functions of imported units whose bodies the interface exports (they pass C.5, §2.1); any other function from another unit is an error (rules.md B.2, B.9).
- A theorem/law obligation and its proof def may list, after their value parameters, hypothesis parameters whose type is a proposition. Multiple hypothesis parameters desugar right-associatively (`theorem name(x: T, h1: P1, h2: P2) -> Q` is `theorem name(x: T) -> (P1) -> ((P2) -> Q)`), and each may mention only preceding value parameters. Hypothesis parameters are erased and forbidden in runtime functions, structs, `const` values, `match`, and `if` (rules.md B.2).
- Scope of proofs (rules.md C.5): a proof, and every function its proposition unfolds, may use only value data: integers, `bool`, `char`, plain and payload enums, structs, fixed arrays, read-only slices and `str`, and shared borrows of these. `own`, `gc`, `ptr`, `union`, values of a type that needs a drop, interior-mutable types, allocation, writes through `mut`, `var` globals, foreign or `unsafe` code, and floats are excluded (E503). Laws about owned or heap containers (for example sortedness of a `Vec`) are therefore out of scope for `by proof`; they are stated over a slice view of the container, or discharged `by test`, `by assume` or `by check`.
- Erasure: propositions and proofs are erased before lowering, and no run-time data holds a proof value. Only the run-time check of a `requires` clause is lowered, as a trap (rules.md G.0 item 3, B.4).
- Checkers are registered by name and used through `by check(name)`. A `comptime fn` checker accepts either `item: decl` (raw syntax tokens, for linters) or `goal: Goal` (the elaborated goal AST — value parameters, hypothesis `PropAst`s, target `PropAst`, and original `decl` — enabling untrusted, proof-producing tactics in `comptime fn`). Checkers return `verdict` (`Pass | Fail([]diag) | Proof(token)`), with messages of type `diag`; a returned `Proof` token is checked by the core proof checker and `craft --judge` with zero TCB growth. `lint` is the built-in domain for whole-declaration checkers. There is no `gen` domain, because a checker may not emit code (rules.md B.6, G.4.4, FR-20.5).
- The gate is `--require=LEVEL` with levels `proved`, `tested` (and `runtime` for run-time `requires`, ranked with `tested`), `assumed`; the default is `tested`. `craft --judge` runs `judge`, a second, independent check (rules.md G.4.5, D.3, §15.3).

## 10. Ownership, borrowing, and lifetimes

The ownership, borrow, move, and lifetime rules are in a separate document, `spec/borrow-checker.md`
(sections 10.1 to 10.11). Its rules are cited here by section number, as before.

## 11. Memory and allocation

### 11.1 Allocation mechanisms
Craft has three allocation mechanisms, and it has no default. Every allocation names its mechanism at the call site:
- explicit allocation with `own(T)` (§11.2);
- arenas, which free many allocations together (§11.3);
- garbage collection, through `gc(T)` (§11.4).

Reference counting is not a fourth language mechanism: the library types `Rc(T)` and `Arc(T)` of `std/rc` (`spec/memory.md` §2; with the non-owning `Weak(T)` and `ArcWeak(T)`) allocate with explicit allocation and release through `Drop` (§9.8).

### 11.2 Explicit allocation
- **Two names.** Because types are compile-time values (§4.2), one builtin cannot take both a type and a value. Allocation therefore has a value form and a type form with different names:
 - `box(expr)` evaluates `expr`, of type `T`, allocates storage for one `T`, moves the value into it, and returns an `own(T)` pointer. `expr` may be any expression, including a struct literal `T {... }` (a field omitted from it follows §4.3a) and an escaping closure literal `(params) -> R => body` (§9.5). An argument that is a type, not a value, is a type error that suggests `box_zeroed`.
 - `box_zeroed(T)` allocates one zero-initialized `T` and returns an `own(T)` pointer. It requires `T` to be `Zeroable` (§6.1); for any other type it is a type error, and the value must be given with `box(expr)`. An argument that is a value, not a type, is a type error that suggests `box`.
- **Failure.** `box` and `box_zeroed` abort the program when the allocation fails, as a trap does (§14.4). The fallible forms report failure instead and never abort:
  - `try_box(expr)` returns `Result(own(T), T)`: `Ok(p)` on success, or `Err(v)`, which gives the evaluated value back to the caller, so no owner is lost.
  - `try_box_zeroed(T)` returns `Option(own(T))`: `Some(p)`, or `None` on failure.
- In C99 output the allocation uses `calloc(1, sizeof(T))`, for both forms. For a GC-carrying `T` (one that contains `gc(U)`), the allocation and its release use the GC binding's traced storage instead (§11.4).
- The program releases the allocation with `free(p)`, or moves it.

```
const c: own(Chunk) = box_zeroed(Chunk);
const p: own(Point) = box(Point { x: 1, y: 2 });
```

**Semantics.** `box_zeroed(T)`, for a `Zeroable` `T`, allocates zeroed storage for one `T` with `calloc` (§13.1) and returns an `own(T)` pointer; `box(expr)` allocates with `calloc` and then stores the value. Both abort when allocation fails; their `try_` forms return the failure (above). `free(p)` on an `own(T)` pointer lowers to `free` of the same address. None of these builtins is a safe alternative to the checks of §10; they are the explicit allocation mechanism of §11.1.

### 11.3 Arenas
- An arena owns the allocations made in it. They are freed together when the arena is destroyed.
- A borrow from an arena carries the arena's lifetime and may not outlive the arena. Using it after the arena is destroyed is error E011.
- An object cannot be freed on its own inside an arena; freeing one is an error.
- The arena runtime is C99 code in libcraft. Only programs that name it link it.
- The arena API is the library type `Arena` of `std/arena`: `Arena.new`, `ar.alloc(v)`, `ar.alloc_slice(T, n)` and `ar.reset()` (for an arena variable `ar` borrowed with lifetime `a`), with the borrow rules of `spec/memory.md` §1 and `spec/borrow-checker.md` §10.10.
- An arena lifetime is never `may_dangle`: `Arena`'s `Drop` releases the arena's storage, and a `Scratch(a)` guard's `Drop` mutates the parent arena, so a borrow tied to `a` stays live until the owner is dropped (`spec/borrow-checker.md` §10.4).

### 11.4 Garbage-collected memory
- `gc(T)` values are allocated only from the designated GC arena.
- A `gc(T)` value has no `free` and is never `own(T)`. Applying `free` to one is error E012.
- `gc(T)` is `Copy`: copying a `gc(T)` handle copies the pointer, enabling shared and cyclic graphs. Because handles may alias at run time, safe code may form only shared borrows (`&g` -> `ref(T)`) of a `gc(T)` value; forming an exclusive borrow (`^g`) directly on `gc(T)` is error E001. Checked mutation of GC-managed data goes through a cell, `Cell(T)` or `RefCell(T)` from `std/cell` (`spec/memory.md` §2b), as in `gc(RefCell(Node))`, or through `unsafe`. The freeing rules of §10.3 do not apply to `gc(T)`.
- A borrow of a `gc` object needs no lifetime name, because the collector keeps the object alive while any reachable reference to it exists.
- **Allocation.** `gc.new(expr)` and `gc.zeroed(T)` (for a `Zeroable` `T`) allocate one value in the GC arena and return a `gc(T)` (§13.1); they are associated functions of the builtin type constructor `gc` (§6.7), with the value form and the zeroed type form of §11.2. An allocation failure aborts the program, as for `box`; `gc.try_new(expr)` returns `Result(gc(T), T)` instead.
- **No owners inside the GC heap.** The pointee type `T` of `gc(T)` must not contain `own(U)`, or any other type that needs a drop (§9.8), at any depth. The collector runs no finalisers, so an owner inside a collected object would never be released. Writing such a `gc(T)` type is error E013.
- **Moving an owner into the collector.** `gc.from_box(p)`, with `p: own(T)` and `T` free of owners as above, moves the `T` into a new GC allocation, frees the `own(T)` allocation, and returns `gc(T)`. It consumes `p` (§10.2). Converting `gc(T)` back to `own(T)` requires `unsafe`.
- **Traced storage (roots).** A type is *GC-carrying* when it contains `gc(U)` at any depth, including through `Dyn` (`spec/dyn.md`) and payload variants. The collector must see every GC-carrying value that safe code can reach, so:
  - stack locals and top-level data are scanned by the binding (the main thread's stack and static data, and the stacks of threads started by `scope`, `spec/concurrency.md`);
  - `box(expr)`, `box_zeroed(T)` and their `try_` forms for a GC-carrying `T` lower to the binding's traced, uncollected allocation (for Boehm, `GC_MALLOC_UNCOLLECTABLE`), and `free` and scope-end drop of that owner lower to the binding's matching release (`GC_FREE`). The C lowering of §11.2 (`calloc`, `free`) applies only to types that are not GC-carrying;
  - a library container (growable array, hashtable, arena) that stores a GC-carrying element type must take its storage from the same traced allocation. An arena (§11.3, `spec/memory.md` §1) that is not traced rejects a GC-carrying element type with error E013;
  - storing a `gc(U)` in memory that safe code cannot describe (behind a `ptr(T)` or in C-owned memory) is allowed only inside `unsafe`; a `union` field may never hold one (`spec/generics.md` §3), and keeping it reachable for the collector is then the programmer's responsibility.
- **Threads.** A `gc(T)` handle and every GC-carrying type are neither `Send` nor `Sync` (`spec/concurrency.md` §3), unless the program links a thread-aware binding that states otherwise in libcraft. A GC-carrying value therefore never crosses into a task that runs on another thread.
- The GC arena is bound to a collector through a fixed binding interface in libcraft. The first binding is Boehm–Demers–Weiser libgc, linked explicitly; as a conservative stack-scanning collector, this runtime binding is platform-dependent C outside the core-Craft portability tier (§0.3). The binding interface is **Library** (libcraft); it must provide collector initialisation (`sc_gc_init()`, for Boehm `GC_INIT()`, called first by `sc_program_init`, §2.4), collected allocation, traced uncollected allocation with explicit release, and registration of thread stacks; the C-side contract is `spec/bindings.md` §4, and the semantics stay here.
- **Selecting the binding.** The GC binding is chosen with `--gc-binding=NAME|none` (`spec/modules-and-tooling.md` §5); the default is `none`. With `none` selected, a use of `gc(T)`, `gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box`, `Dyn`, or a dynamic file (`pragma(dynamic);`) is error E214 at its first use, with a fix-it naming the option. `target.HAS_GC` reports whether a binding is selected (not whether it is used). The `Dyn` value type and dynamic files (`pragma(dynamic);`, `spec/dyn.md`) build on `gc(T)`.
- An allocation in the GC arena outside its rules is error E013.
- **Variable-length collected storage.** Safe code has only the single-value `gc.new`. The binding's collected allocation of a byte count is an operation callable from `unsafe` library code, which is how `std/dyn` builds `DynList` and `DynMap` (`spec/dyn.md`). Safe user-built GC vectors are not provided in v1.

### 11.5 Closure environments
Closure environments follow the explicit allocation rule of §11.1 (§9.5). Non-escaping closures (`ref` / `mut`) allocate their environment on the defining frame's stack with zero heap allocation. Escaping closures allocate explicitly via `own((A) -> R)` (`box`) or `gc((A) -> R)` (GC arena).

### 11.6 Growable arrays and hashtables
Growable arrays and hashtables allocate by the mechanisms of §11.1. Growth or rehashing is an exclusive access to the container (a `self: mut(T)` method), so a borrow of an element held across it is a conflict of §10.4. It is reported as E015, the E001 conflict specialised to name the growth or rehash call and the element borrow; E015 is a diagnostic refinement of E001, not a separate rule.

## 12. Unsafe

### 12.1 Forms
`unsafe` has two forms. There is no file-level or unit-level unsafe mode.
- **Block:** `unsafe { ... }` marks code that performs unsafe operations. The ownership and borrow rules are not checked for those unsafe operations, but automatic scope-end drops (§10.3) still run for owner locals declared inside the block unless they are moved, freed or dropped.
- **Declaration:** `unsafe fn name(params) -> R;` or `unsafe fn name(params) -> R { ... }` marks a function as unsafe to call. The qualifier applies to the function. Every call to it outside an `unsafe` block is an error.

Foreign functions (§13.3) are declared in these forms.

### 12.2 Rules
- Safe code calls an `unsafe` function only inside an `unsafe` block. The enclosing function stays safe.
- Unsafe code calls a safe function without a marker.
- The body of an `unsafe` function is checked like any other code. An unsafe operation inside it must be written in an `unsafe { }` block.
- Code outside `unsafe` is fully checked, including when it calls code that is inside `unsafe`.
- An `unsafe` block produced by a compile-time function covers only the tokens the quote wrote, not tokens spliced from the call site (§3.5, unsafe hygiene).

### 12.3 Operations allowed in `unsafe`
- Calling `unsafe` functions and foreign functions.
- Dereferencing raw pointers, including writes through them. A raw pointer may be `null`; dereferencing it is undefined.
- Indexing a raw pointer (`p[i]`, equivalent to `*(p + i)`).
- Converting raw pointers to `own`, borrowed, or `gc` types.
- `realloc`, intrusive data structures, and access to hardware-mapped memory via `volatile_read(p)` and `volatile_write(p, v)` (§13.1).
- Reinterpreting memory through a pointer cast. Reading an object through a type that does not match the object is undefined behaviour, as in C.
- Reading, writing, or borrowing a top-level `var` global (§6.4). A data race on it is undefined behaviour.
- Mutating through a `gc` value: `*g = v` and `^g` on a `gc(T)` are the only route to GC mutation and are `unsafe` (§11.4).
- Unchecked element access with `get_unchecked(s, i)` and `get_unchecked_mut(s, i)` (§4.3, §13.1). An index out of range is undefined.

### 12.4 Operations never allowed
- A file-level or unit-level unsafe mode.
- An unsafe operation outside an `unsafe` block.
- An unsafe operation made unsafe-checked only because a compile-time function spliced it into an `unsafe` block of its output (§3.5).

## 13. Library and foreign functions

### 13.1 Builtin functions
The builtin library provides the types of §4 and the allocation operations of §11. The builtins below are in the prelude; the libcraft modules (`std/mem`, `std/arena`, `std/rc`, `std/atomic`, `std/error`, `std/errobj`, `std/vec`, `std/map`, `std/utf8`, `std/io`, `std/json`, `std/sync`, `std/test`) are listed in `spec/modules-and-tooling.md` §2.

| Builtin | Meaning |
|---|---|
| `box(expr)` | Allocates one `T`, moves the value of `expr: T` into it, and returns an `own(T)` pointer (§11.2). Aborts on allocation failure. Lowers to `calloc(1, sizeof(T))` and a store; `calloc` is a C99 name, so `<stdlib.h>` is included. |
| `box_zeroed(T)` | Allocates one zeroed `T` (`T` must be `Zeroable`, §6.1) and returns an `own(T)` pointer (§11.2). Aborts on allocation failure. Lowers to `calloc(1, sizeof(T))`. |
| `try_box(expr)`, `try_box_zeroed(T)` | As `box` and `box_zeroed`, but return `Result(own(T), T)` and `Option(own(T))` instead of aborting when the allocation fails (§11.2). |
| `free(p)` | Releases an `own(T)` pointer (§10.3). For a GC-carrying `T` it lowers to the GC binding's traced release (§11.4). |
| `gc.new(expr)`, `gc.zeroed(T)`, `gc.try_new(expr)` | Allocate one `T` in the GC arena and return `gc(T)` (the `try_` form returns `Result(gc(T), T)`); `T` must contain no owner (§11.4). Lower to the GC binding in libcraft. |
| `gc.from_box(p)` | Moves the `T` of `p: own(T)` into the GC arena, frees `p`'s allocation, and returns `gc(T)`; consumes `p` (§11.4). |
| `raw_ptr(s)` | The raw pointer to the first element of a slice, array, or `str`. The argument is taken as a place, as `&s` would take it: an array is never copied, and for an array place the result points at that array's first element (so `raw_ptr(chunk.data)` points into `chunk`). For a slice or `str`, the result is its pointer field. A range view expression `v[lo..hi]` is also accepted; its temporary slice points into the original place. An array argument that is not a place (a temporary) is error E306, because the pointer would dangle. The call is safe; using the pointer requires `unsafe` (§12.3). |
| `.len` | A read-only field of slices, arrays, and `str` holding their length (`usize`, §4.1). For an array it is the constant `N` converted to `usize`. On any other aggregate type with a `len(self) -> usize` method, `x.len` is accepted as shorthand for `x.len()` (for example `Args`, `Vec(T)`, `String`, `Map`). |
| `drop(x)` | Consumes the owner `x` and releases it at this point: runs its `Drop` implementation, if any, then drops its fields; for `own(T)` it also frees the allocation (§9.8, §10.3). Applying it to a value that needs no drop is a no-op move. |
| `swap(a, b)` | Exchanges the values of two exclusive borrows `a: mut(T)` and `b: mut(T)`, allowing owned values to be moved out of structs or arrays by replacing them with another valid value. |
| `replace(dst, v)` | `dst: mut(T)`, `v: T`: moves `v` into the place `dst` borrows and returns the value that was there, with no drop of either. Moves out of a field, element or `*p` without leaving a hole. |
| `take(dst)` | `dst: mut(Option(T))`: returns the `Option(T)` in the place and leaves `None` there; the same as `replace(dst, None)` (§4.3c). |
| `unbox(p)` | `p: own(T)`: moves the `T` out of the allocation, frees the allocation without dropping `T`, and consumes `p` (`spec/generics.md` §6). |
| `volatile_read(p)` | `unsafe`: reads a `T` from raw pointer `p: ptr(T)` with C99 `volatile` semantics (`*(volatile T *)p`). |
| `volatile_write(p, v)` | `unsafe`: writes `v: T` to raw pointer `p: ptr(T)` with C99 `volatile` semantics (`*(volatile T *)p = v`). |
| `trap(msg)` | `msg: str(a)` for any lifetime `a` (a literal, a `const`, or a string built at run time, for example in a stack buffer): traps at this point with kind `explicit` and the message (§14.4). The bytes are read once before `abort()` and never stored or freed. Safe. A diverging call (§8.2): accepted where any type is expected. Not a function value. |
| `unreachable()` | Traps with kind `unreachable` (§14.4). Marks a path the programmer believes cannot run; it is checked at run time, never assumed, so reaching it is a trap and not undefined behaviour. Safe, diverging (§8.2), not a function value. |
| `sleep(dur)`, `checkpoint()` | `dur: u64` (milliseconds): `Result(void, Cancelled)` (`spec/concurrency.md` §2, §4). Cancellable operations of the calling task; `sleep` needs a binding with a clock (`SC_HAS_CLOCK`, E200 otherwise). Bare prelude names; the task handle operations are the methods `t.join()` and `t.cancel()` of the prelude type `Task(s, R)`. |
| `get_unchecked(s, i)` | `unsafe`: `ref(a, T)` to element `i` of an array or slice `s` reached through `ref(a, ...)`, with no bounds check; an out-of-range `i` is undefined (§4.3). |
| `get_unchecked_mut(s, i)` | `unsafe`: `mut(a, T)` to element `i` of an array or `slice_mut` reached through `mut(a, ...)`, with no bounds check; an out-of-range `i` is undefined (§4.3). |

Every builtin is a safe function unless its declaration is `unsafe`.

**Integer methods.** Every integer type, the fixed-width types, `usize`, `isize` and the `c_*` types of §13.2, has the prelude methods below. A primitive type takes methods only in the prelude (§6.7), so they are written there as intrinsic declarations, for example `fn u32.checked_add(self: u32, b: u32) -> Option(u32);`. Both spellings work, `u32.checked_add(a, b)` and `a.checked_add(b)` (§6.7), and no name is reserved: a user type may declare a method of the same name. `T` is the receiver's type, `U` the unsigned type of the same width, and every shift amount is a `u32`. They never allocate, are pure and are total except where a trap is stated (§14.4; the message names the method and the operands). The full semantics, with examples, is `spec/lib/num.md` §6.

| Methods | Result |
|---|---|
| `checked_add`, `checked_sub`, `checked_mul`, `checked_div`, `checked_rem`, `checked_neg`, `checked_shl`, `checked_shr` | `Option(T)`: `None` when the result does not fit `T`, on a zero divisor, on `MIN / -1` and `MIN % -1`, and for a shift amount not below the width |
| `saturating_add`, `saturating_sub`, `saturating_mul`, `saturating_div`, `saturating_rem`, `saturating_neg`, `saturating_shl`, `saturating_shr` | `T`: the result clamped to `T.min_value()`..`T.max_value()`; a zero divisor still traps |
| `wrapping_add`, `wrapping_sub`, `wrapping_mul`, `wrapping_div`, `wrapping_rem`, `wrapping_neg`, `wrapping_shl`, `wrapping_shr` | `T`: modulo 2ⁿ, as the operators of §4.1 (`MIN / -1` is `MIN`); a zero divisor still traps; a shift amount is taken modulo the width |
| `abs`, `checked_abs`, `wrapping_abs`, `unsigned_abs`, `isqrt`, `pow(e: u32)`, `checked_pow(e: u32)`, `gcd` | `abs`, `checked_abs`, `wrapping_abs` and `unsigned_abs` on the signed types: `abs` traps on `MIN`, `checked_abs` gives `Option(T)` (`None` on `MIN`), `wrapping_abs` gives `T` (`MIN` on `MIN`), `unsigned_abs` gives `U` and never traps; `isqrt` the floor of the square root (traps on a negative); `pow` traps on overflow, `checked_pow` returns `Option(T)`; `gcd` on the unsigned types, `gcd(0, 0)` is 0 |
| `abs_diff` | `U`: the distance of the two values, never overflowing |
| `count_ones`, `leading_zeros`, `trailing_zeros` | `u32` |
| `rotate_left(n: u32)`, `rotate_right(n: u32)`, `swap_bytes`, `to_le`, `to_be`, `from_le`, `from_be` | `T`: `to_le` and `from_le` are the identity on a little-endian target and `swap_bytes` on a big-endian one, `to_be` and `from_be` the converse |
| `min_value()`, `max_value()` | `T`: the least and greatest value; folded by the compiler (§3.2) |
| `T.checked_from(I: type, x: I)` | `Option(T) where Integer(I)`: `Some(v)` with `v` equal to `x` as a mathematical integer when it fits `T`, else `None`; the checked form of `x as T` |

- **`Integer(T)`.** `Integer` is a prelude protocol with no operations, implemented by the compiler for exactly the integer types above (not `bool`, `char`, floats or enums), under the rules of `Copy` (§9.8): user code may not write `implement Integer` (`rules.md` G.4.0). It only constrains the type arguments of intrinsic signatures such as `checked_from` and of `std/num` (`parse_int`). Generic code constrained by `Integer(T)` can call no arithmetic on `T`, because a generic body uses only protocol operations (`rules.md` H.5); a numeric protocol with operations is outside this specification.
- **`as` between integer types wraps modulo 2ⁿ** (§4.8); `checked_from` is the way to detect that it would.
- **`min_value()` and `max_value()`** are pure prelude intrinsics that the compiler folds, written `u32.min_value()` (§3.2 says where such a call is a constant). No associated `const` exists in the language, which is why they are functions.

- **`Plain(T)`.** A compiler-implemented prelude protocol with no operations or laws, under the rules of `Copy` (§9.8): user code may not write `implement Plain` (`rules.md` G.4.0). It holds for exactly the plain value types — primitives, `ptr(T)`, function values, and arrays, tuples, structs, enums and unions of `Plain` types — and not for a borrow, an `own`, a `gc(T)` or a type that needs a drop. It is the bound of every generic `union` type parameter (`spec/generics.md` §3) and the predicate behind the untagged-union field rules of §4.3a.

**Builtin and prelude names.** The builtins of this table, the prelude types and protocols, and the prelude variants of §4.3c are *prelude names*. They are in scope in every unit, and no item may be declared with one of them:
- A user item, or a hand-written foreign declaration (`unsafe fn`, `extern "C"`), whose name is a prelude name is an error (E209). The rule covers unqualified items only: a method or associated function is reached through its type (`v.swap(i, j)`, `Vec.swap`, `x.abs()`), so it may reuse a prelude name, and the prelude's own primitive methods (`abs`, `max`, `min`) rely on this. A local binding, parameter or pattern binder may shadow a prelude name (§6.2), except a primitive scalar type name — the integer types, `f32`, `f64`, `bool`, `char`, the `c_*` types and `void` — which is E201. A C function whose name is a prelude name (`free`, for example) is reached only through a qualified header import, `use c = cinclude(stdlib.h);` followed by `c.free(p)` (`spec/modules-and-tooling.md` §1). An unqualified `cinclude` of a header that declares such a name does not bring it into scope; every other name of the header is brought in as usual.
- **Reserved names.** These names are reserved for later prelude use. A user item with one of them is E209, reported as *reserved*:
  - types and constructors: `f16`, `bf16`, `i128`, `u128`, `half`, `svec`, `simd`, `lane`, `shuffle`, `held`, `restrict`, `space`, `constant`, `private`;
  - the pragma names `inline`, `noinline`, `cold`, `hot`, `section`, `naked`, `interrupt`, `weak`, `used` and `vectorize`, reserved inside `pragma(...)` only; using one now is an error that names it as reserved;
 - `shared`, `global` and `select` are reserved only in type positions and inside `pragma(...)`: they stay ordinary identifiers elsewhere, and `select` keeps its contextual meaning (`spec/concurrency.md` §5.5).
 - `Held` is a prelude name. `vec` and `mask` are position-restricted like `typeof`: they name the SIMD constructors only in a type position immediately before `(` (§4.2), so a module binding `use vec = include(std/vec.craft);` and `vec.Vec(T)` keep their meaning.
 A primitive type without a C99 lowering (`f16`, `bf16`, `i128` when added) is available only when the target description names a lowering; otherwise it is E410 naming the missing capability. It is never silently emulated.
- The task names of structured concurrency are prelude names too: the functions `sleep` and `checkpoint`, and the types `Task` and `Cancelled`. `Task(s, R)` (opaque, produced only by `start`/`spawn`) and `Cancelled` (a unit struct) are compiler-known prelude declarations, like `Option` and `Result`. There is no soft prelude name, and an item may not take one (a local binding, parameter or pattern binder may shadow it, §6.2): a C function `sleep` is reached only through a qualified `cinclude`, as for `free`.
- The C99 library table (§13.3, `prelude/c99.craft`) brings no name into scope. It only checks declarations and selects headers, so its `free` entry never clashes with the builtin.
- A prelude name is a Craft name: a builtin is lowered by the compiler (`free(p)` to a call of C `free`, `drop(x)` to the drop code), and a prelude function or type that is emitted gets a mangled C name (§6.8), so it never clashes with a C name at link time.

### 13.2 C-ABI integer types
Platform-sized C integer types are provided as distinct primitive integer types, intended for the foreign function boundary: `c_char`, `c_schar`, `c_uchar`, `c_short`, `c_ushort`, `c_int`, `c_uint`, `c_long`, `c_ulong`, `c_longlong`, `c_ulonglong`, and `c_ssize` (POSIX `ssize_t`, provided only on targets that have it). Each lowers to exactly the C type it names, never to a `<stdint.h>` type. C `size_t` and `ptrdiff_t` are written with the core types `usize` and `isize` (§4.1), which lower to exactly those C types; there is no `c_size` or `c_ptrdiff`.
- **Distinct types.** Each `c_*` type is a primitive integer type of its own. It is not an alias: `c_int` is not equal to `i32`, `c_long` is not equal to `i64`, and `c_ssize` is not equal to `isize` under §4.8, on every target, so a program that type-checks on one target type-checks on all of them. Two different `c_*` types are never equal, even when they have the same C representation on a target (for example `c_long` and `c_longlong` on LP64).
- **Width and signedness** are those of the named C type on the target (§14.3). `c_char` has the signedness of C `char` on the target; `c_schar` and `c_uchar` are always signed and unsigned.
- **Operations.** A `c_*` type is an integer type for §4.1 and §7.1: arithmetic (wrapping at its target width), bitwise operators, shifts, comparisons and `match` on literals work between two values of the same `c_*` type. Mixing it with any other integer type, including another `c_*` type, needs `as` (§4.8). An integer literal takes a `c_*` type from context like any integer type, and it is an error when the literal does not fit the range of that C type on the target (at least the C99 minimum range, C99 5.2.4.2.1; §14.3).
- **Prelude.** The `c_*` types are declared in the prelude. Being primitive, they are implemented for prelude protocols only in the prelude (rules.md G.4.0), which gives them the same protocols as the fixed-width integer types and `usize`/`isize` (`Copy`, `Zeroable`, `Send`, `Sync`, `Eq`, `Ord`, and the arithmetic protocols of `spec/generics.md` §4).
- The rest of the language uses the fixed-width types of §4.1. Its operations are defined on every target; only its width (and `c_char` signedness) is implementation-defined (§14.3), so results that depend on the width can differ between targets.

### 13.3 Foreign functions

A foreign function is a C function the program calls and the compiler does not define. Craft declares it with `unsafe fn` or in an `extern` block:

```
unsafe fn write(fd: c_int, buf: ptr const void, n: usize) -> c_ssize;
unsafe fn open(path: ptr const c_char, flags: c_int, ...) -> c_int;

extern "C" {
    fn read(fd: c_int, buf: ptr void, n: usize) -> c_ssize;
    fn close(fd: c_int) -> c_int;
}
```

**Declaration.** Every function in an `extern "C"` block is unsafe to call and uses the target's C calling convention (§2.4). `"C"` is the ABI specifier (as in C++). A declaration with no body names a symbol that the link step provides. Its signature is trusted; Craft does not check the foreign code. A foreign function that never returns is declared with the marker `diverges` in place of `-> R` (`extern "C" { fn exit(code: c_int) diverges; }`, §6.3); the marker is trusted, and the generated C follows each call with `sc_trap_unreachable()`. A foreign name keeps its exact C name (§6.8). The opposite direction, a Craft function that C code calls by name, is written `pub extern "C" fn name(params) -> R {... }`; it is an ordinary safe function with an exact C name and C-ABI types (§6.8), not a foreign function.

**C-compatible signatures.** A foreign declaration states the C function's real prototype, written in Craft types. The C type that the mapping below gives for each parameter and for the result must be compatible (C99 6.2.7) with the corresponding type of the C function's definition, on every target the program is built for:
- A C type of platform-dependent size or signedness (`int`, `long`, `char`, `ssize_t`, ...) is written with its `c_*` type (§13.2), and `size_t` and `ptrdiff_t` with `usize` and `isize` (§4.1), never with a fixed-width type. `fd: i32` for a C `int` parameter is wrong even on a target where `int` has 32 bits, because the emitted prototype would declare `int32_t`, which need not be the same C type.
- A fixed-width Craft type is used only where the C prototype itself uses the matching `<stdint.h>` type.
- A pointer parameter states the pointee's C type and qualifiers: `const char *` is `ptr const c_char`, `void *` is `ptr void`, and `const void *` is `ptr const void`.
- A mismatch between the declaration and the C definition is undefined behaviour, like any other unchecked claim made in `unsafe` code. The compiler checks a hand-written declaration only where it has the C declaration to compare with (see **Declaration sources** below: a `cinclude`d header or the C99 standard library table); elsewhere it cannot detect a mismatch.

**Declaration sources.** Every foreign name has exactly one C declaration in the output, taken from exactly one of three sources, in this order:
1. **A `cinclude`d header.** When a header brought in by `cinclude` (§3.3) declares the name, the output `#include`s that header, in the same form (`<file>` for the bare form, `"file"` for the quoted form) and in the same order as the `cinclude` calls, before any generated declaration. The compiler emits no prototype of its own for the name. The Craft declaration is the one the header translates to; a hand-written Craft declaration of the same name must be identical to it after the type mapping below, or it is error E402. Structs, enums and typedefs that the header declares are not re-emitted either (§3.3).
2. **The C99 standard library.** When the name is declared by the C99 standard library (C99 clause 7), the output includes the one standard header that declares it and emits no prototype. The compiler holds a table of the C99 library prototypes (**C99 library table**, below); the Craft declaration must be compatible with the table entry after the type mapping below, or it is error E402. For example, `unsafe fn strlen(s: ptr const c_char) -> usize;` is accepted and lowers to `#include <string.h>`; declaring `strlen` with `s: ptr u8` is E402.
3. **Any other name.** For a name that is not declared by a `cinclude`d header or the C99 library (POSIX functions such as `read` and `write`, or the program's own C code), the compiler emits exactly one C prototype from the Craft signature, using the type mapping below. No header is included for it.

**C99 library table.** The table of source 2 is a library artefact, not a list in this document. It is the file `prelude/c99.craft`, shipped with the compiler:
- It contains one Craft foreign declaration for each function that C99 clause 7 declares in a standard header, with the name of that header. It is exactly what `cinclude` (§3.3) produces for the C99 standard headers, written out once: parameter and result types use the mapping below (`c_*` types, `usize`/`isize` for `size_t`/`ptrdiff_t`, `ptr const T` for `const T *`), and `<stdint.h>` types where C99 uses them.
- It contains no entry for a name that C99 allows to be only a C macro or that needs a special form: `setjmp`, `longjmp`, `jmp_buf` (provided by `std/setjmp`, `spec/errors.md` §5), the `va_*` macros, `assert`, `errno`, and the type-generic macros of `<tgmath.h>`. Using one of them as a foreign function is an error that names the libcraft wrapper, as for any untranslated C macro.
- An entry declares only the C prototype. It does not make the function safe: every call is still `unsafe` (§13.3, **Calls**), unless a libcraft safe wrapper is used (§13.4).
- The output never takes the prototype from the table: it includes the target's own standard header, which wins. The table is used only to check the Craft declaration (source 2) and to choose the header.
- The build report names the table file and its SHA-256, as it does for `prelude/laws.craft` (rules.md B.9). A different table is a different compiler configuration.

An excerpt, to show the mapping:

```
// prelude/c99.craft (excerpt)
unsafe fn calloc(n: usize, size: usize) -> ptr void;                   // <stdlib.h>
unsafe fn free(p: ptr void) -> void;                                    // <stdlib.h>
unsafe fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void; // <string.h>
unsafe fn strlen(s: ptr const c_char) -> usize;                         // <string.h>
unsafe fn fputs(s: ptr const c_char, f: ptr FILE) -> c_int;             // <stdio.h>
```

C99 `restrict` qualifiers are dropped in the table; they do not change type compatibility of a call. `FILE` is the opaque foreign type that `<stdio.h>` declares (**Foreign types**, below).

The compiler emits a declaration only for foreign names the program uses. Two Craft declarations of one foreign name in a translation unit must be identical, or it is error E402.

**Type mapping.** A Craft type in a foreign signature lowers as follows:

| Craft | C |
|---|---|
| `i8`, `i16`, `i32`, `i64`, `u8`, `u16`, `u32`, `u64` | `int8_t` … `uint64_t` (from `<stdint.h>`) |
| `bool` | `bool` (from `<stdbool.h>`) |
| `void` | `void` |
| `ptr(T)`, `own(T)`, `mut(_, T)` | `T *` |
| `ptr(const(T))` (`ptr const T`), `ref(_, T)` | `const T *` |
| `ptr(void)`, `ptr(const(void))` | `void *`, `const void *` (`void` is the pointee here, §4.1) |
| `usize`, `isize` | `size_t`, `ptrdiff_t` (from `<stddef.h>`) |
| `c_int`, `c_long`, `c_char`, and the other `c_*` types (§13.2) | exactly the C type the `c_*` type names (`int`, `long`, `char`, ...) |

**Interior mutability and `const`.** `ref(_, T)` lowers to `const T *`, and a write through it is defined C only when the object is not `const`-defined. The lowering therefore never defines an object of an interior-mutable type (§7.2) as a C `const` object (a top-level `const` of such a type is a non-const C static, §6.4). `restrict` in C headers is dropped from foreign prototypes, as above.

**`restrict` on parameters.** The borrow checker proves that a `mut(a, T)` parameter is the only live path to its object for the whole body, which is what C99 `restrict` (6.7.3.1) requires. The lowering therefore emits it on function parameters, after monomorphisation:
- a `mut(a, T)` parameter lowers to `T *restrict`;
- a `ref(a, T)` parameter lowers to `const T *restrict` when `T` is *freeze*: neither `T` nor any field, payload or stored value of a type argument of `T` is an interior-mutable type of the closed list (§7.2);
- a `slice_mut(a, T)` parameter, or a `slice(a, T)` parameter with a freeze `T`, gets a hoisted pointer in the function prologue (`T *restrict p0 = s.ptr;`), and the function's element accesses go through it;
- nothing else gets `restrict`: locals, fields, results, closure environments, `own`, `gc` and `ptr`.
Reborrows, fields and elements inside the body are *based on* the parameter, as C requires. Building a `mut` or `ref` from a raw pointer in `unsafe` code asserts this exclusivity; breaking it is undefined behaviour in the C output (`spec/memory.md` §3). The build option `--restrict=off` and the item pragma `no_restrict` (§3.1) turn it off; the option is recorded in the configuration hash. It is on by default in every build mode.

An argument has the parameter's Craft type, so its C type is the parameter's C type and no cast is inserted at the call. A value of another type is converted explicitly with `as` (§4.8): a numeric conversion such as `n as usize`, or a pointer conversion such as `raw_ptr(buf) as ptr const c_char`, which requires `unsafe`. A C-ABI-compatible `struct` (one whose fields are primitives, C-ABI integer types, raw pointers, arrays `[N]T` with `N >= 1` of C-ABI-compatible `T`, transparent foreign aggregates, enums declared with an underlying type whose payloads, if any, are C-ABI-compatible (§4.3b), or other C-ABI-compatible structs — no `slice`, `str`, `vec(T, N)`, enum without an underlying type, opaque foreign type by value, or zero-length array `[0]T`, §4.3) may be passed and returned by value (**Foreign types**, below). When the struct is declared in Craft, the compiler emits its C `struct` definition before the first declaration that uses it; when it comes from a `cinclude`d header, the header's definition is used and none is emitted (source 1 above). A slice or an array cannot be passed by value to a foreign function; a pointer to its first element is passed instead.

**Headers in the output.** The output includes exactly these headers: the headers the program names with `cinclude` (source 1), the C99 standard headers that declare the C99 library names the program uses (source 2), and the headers the generated code itself needs (`<stdint.h>`, `<stdbool.h>`, `<stddef.h>`, `<stdlib.h>` for `calloc`/`free`, and libcraft's `craft_platform.h` for the trap hooks `sc_platform_trap` and `sc_platform_abort` when the program has a trap site, §14.4). No other header is included; in particular no POSIX header is included unless the program names it with `cinclude`. Names outside the C99 standard library that no `cinclude`d header declares, such as `read`, `write`, `open` and `close` in `examples/cat.craft`, are declared by their emitted prototypes (source 3).

**Variadic functions.** A foreign function that is variadic in C is declared with `...` after its fixed parameters. A call must match the declaration: the arguments after the fixed ones are passed as variadic arguments. A foreign function declared without `...` must not be called as if it were variadic. Craft functions cannot be variadic: `...` is only a foreign declaration form. The extra variadic arguments must be `i32`, `u32`, `i64`, `u64`, `f64`, `c_int`, `c_uint`, `c_long`, `c_ulong`, `c_longlong`, `c_ulonglong`, `c_ssize`, `usize`, `isize`, or a pointer, after the C default promotions; the C function reads each with the type the Craft argument maps to.

**Foreign types.** A foreign type is a C type that Craft uses without defining it. It comes from a `cinclude`d header, from the C99 library table, or from a hand-written declaration.
- **Names.** `cinclude` translates a C typedef name `T` to the Craft type name `T`, and a tagged type `struct X`, `union X` or `enum X` to `struct_X`, `union_X` or `enum_X`, because C keeps tags in a separate name space. The C name is kept exactly in the output (§6.8). A translated name that clashes with another name in scope is an error at the use, naming both.
- **Transparent foreign aggregates.** A complete C struct or union whose members all map under the type mapping above (including arrays of mappable types, which map to `[N]T`, and nested mappable aggregates) is a transparent foreign aggregate. Its fields are accessible by name, with the union rule of `spec/generics.md` §3 for unions. It is C-ABI compatible, so it may be passed and returned by value. It is `Copy` and `Zeroable` when its members are. Its size and alignment are the C type's. A C enum maps to its compatible integer type, and its enumerators become `const`s.
- **Opaque foreign types.** An incomplete C type (`struct X;`, or a typedef such as `FILE` whose members C99 does not specify), or a complete aggregate with a member that does not map (a bit-field, a flexible array member, a member of unmapped type), is an opaque foreign type. It may be used only as the pointee of `ptr(T)` or `ptr(const(T))`. It has no fields and no size, it is not `Zeroable`, it cannot be declared, allocated (`box`), copied, or passed by value. C99's `FILE` is opaque (it is declared in `prelude/c99.craft` for `<stdio.h>`).
- **Hand-written opaque declarations.** `extern "C" { type NAME; }` declares an opaque foreign type with the exact C name `NAME`. If a `cinclude`d header or the C99 library declares `NAME`, that declaration is used (sources 1 and 2). Otherwise the output emits the incomplete declaration `struct NAME;` and spells the type `struct NAME`.
- **Arrays in C-ABI structs.** In a C-ABI-compatible struct, a field of type `[N]T` with `N >= 1` and a C-ABI-compatible `T` lowers to the C array member `T f[N]`, not to the array wrapper struct of §4.3, so the struct's layout is the same as the C struct with that member. Copying the field alone (`s.f = a`) lowers to an element-wise or `memcpy` copy. A struct that contains a `[0]T` field is not C-ABI compatible (§4.3).

**Foreign types and implementations.** A C aggregate read by `cinclude` cannot carry an implementation or a method. A Craft `struct` wrapper is required first (rules.md G.4.0).

**Calls.** A call to a foreign function is allowed only inside an `unsafe` block, unless a safe wrapper is provided (§13.4).

**Includes.** `include` imports a Craft module (§2.1, §3.3). Each resolved file is compiled and loaded once per program; a second `include` of the same file in one unit is a no-op. C headers are brought in by `cinclude` (§3.3), which reads their declarations as foreign declarations.

### 13.4 Safe wrappers
A safe wrapper is a Craft function that calls a foreign function inside `unsafe` and provides a checked interface. Wrappers are the route for library functions that depend on C.
- C names that `cinclude` does not translate (§3.3) are reached through libcraft wrappers. libcraft provides at least `errno() -> c_int` and `set_errno(v: c_int)`, which read and write the calling thread's `errno` through a C99 function in libcraft, and accessors for the standard streams `stdin`, `stdout`, and `stderr` as `ptr(FILE)` (where `FILE` is the opaque foreign type of `<stdio.h>`, §13.3 **Foreign types**). The exact module and names are **Library**.
- **`errno` wrappers.** `errno()` and `set_errno(v)` are safe Craft wrappers in the FFI-facing part of `std/error` over a two-function libcraft shim, `int sc_errno_get(void)` and `void sc_errno_set(int)`, because C `errno` is a C macro (an lvalue expression that may expand to a function call) and cannot be named from Craft. `errno` is thread-local on POSIX and C11 targets (single thread under the `single` thread binding). Its value is meaningful only immediately after the foreign call that set it, since any libc or binding call may clobber it. The wrappers are for the user's own `extern "C"` calls; a binding reports its own errors through `sc_os_raw_error` (`spec/lib/os.md` §9.2).

## 14. Undefined and implementation-defined behaviour

### 14.1 Undefined behaviour
Behaviour is undefined only inside `unsafe` (§12). Outside `unsafe`, the checker rejects the program or the runtime defines the behaviour. The single exception is a build compiled with `--f-disable-boundscheck` (§4.3), where an out-of-range array, slice or `str` index in safe code is undefined; the report of such a build says so (§15.3).

### 14.2 Status of C's undefined behaviours

| Behaviour | Status in Craft |
|---|---|
| Use after free, double free | compile error where provable (§10.3); undefined inside `unsafe` |
| Use of a moved value | compile error (E002) |
| Data race | prevented statically in safe code by `scope`/`Send`/`Sync` (`spec/concurrency.md`) and by allowing `var` globals only inside `unsafe` (§6.4); undefined inside `unsafe` |
| Out-of-bounds access | run-time error, with checks on by default (§4.3); undefined in `get_unchecked`/`get_unchecked_mut` inside `unsafe`, and anywhere in a build with `--f-disable-boundscheck` (the one build-wide exception, §14.1) |
| Integer division by zero, `MIN / -1` | compile error when provable; otherwise a run-time trap (§7.1); floating-point division by zero gives the IEEE 754 result (§4.1) |
| Float-to-integer conversion out of range or NaN | a run-time trap (§4.8) |
| Integer overflow | wraps for all integer types (§4.1) |
| Uninitialized variable read | does not exist: declarations of `Zeroable` types are zero-initialised, and every other declaration must have an initializer (§6.1) |
| Typed memory aliasing | undefined inside `unsafe`, as in C |
| Null pointer dereference | undefined inside `unsafe`; compile error outside |
| Stack overflow (unbounded recursion, very large locals) | not prevented and not detected by core Craft: the program's behaviour is that of the C implementation, which commonly terminates it. Safe code has no defined guarantee here; it is the one resource limit the language leaves to the platform |
| Invalid value of a typed object (a `bool` that is not 0 or 1, an enum tag with no variant, a `char` outside the scalar-value range, a null `own`/`ref`/`mut`, a misaligned borrow) | cannot be produced in safe code. Producing one inside `unsafe` (by `ptr` writes, reinterpreting casts, `union` reads, or a foreign function returning or writing it) is undefined behaviour, even if the value is first used in safe code. Values from foreign code that may be invalid must be received as integers or raw pointers and checked before conversion |

### 14.3 Implementation-defined behaviour
- The width and, for `c_char`, the signedness of each C-ABI integer type of §13.2 are those of the named C type on the target.
- The widths of `usize` and `isize` are those of C `size_t` and `ptrdiff_t` on the target (§4.1). Arithmetic on them wraps at that width, so a result that overflows on a narrow target can differ from the result on a wide one.
- Sizes and alignments of aggregates follow the C rules for the target. Craft does not reorder struct fields. A zero-length array `[0]T` and a struct with no fields have the size and alignment of a struct holding one `uint8_t` (size 1 on every C99 target), not size 0 (§4.3, §4.3a); `void` has size 0 and alignment 1 and is never given to C `sizeof`. `sizeof(T)` and `alignof(T)` (§7.1) are the language forms that read these values; at compile time they come from the layout model of `std/target`, and the generated C checks each such value against the C compiler's own (`typedef char sc_layout_chk_N[(sizeof(T') == V) ? 1: -1];`); a disagreement is E408, naming the type, the target and both values. `pragma(align(N))` raises a struct's alignment in core C99 when `N` is at most the largest standard alignment; over-alignment and `pragma(packed)` are platform extensions outside design rule 5 and are listed in the build report (`spec/memory.md` §3).
- The exit status of a program whose `main` returns `void` is 0.

### 14.4 Traps
A *trap* is the run-time failure of a check that the language defines: an array, slice or `str` bounds check (§4.3), integer division or remainder by zero and `MIN / -1` (§7.1), a shift count out of range (§7.1), an `as` conversion that traps (§4.8), a `requires` clause checked at run time (§9.9), an absent hashtable key (§7.1), a trap in a `drop` body (§9.8), an allocation failure of `box`, `box_zeroed` or `gc.new` (§11.2, §11.4), and an explicit `trap(msg)` or `unreachable()` call (§13.1).
- In core Craft a trap ends the program. **The trap routine** composes one line in a local buffer, the source file, line and column of the failing check, the word `trap`, and the kind of check, for example `cat.craft:41:20: trap: index 7 out of range for length 4` (a bounds trap always has the form with index and length), and calls the platform hook `sc_platform_trap(msg, len)` with the bytes of that line and then `sc_platform_abort()` (`spec/bindings.md` §6). For `trap(msg)` the kind is `explicit` followed by `: ` and the message; for `unreachable()` it is `unreachable`. The message needs no allocation. The line is composed by the libcraft routines `sc_trap*` (`spec/bindings.md` §1.1), which the generated code calls with the position and the operands; the generated code does not format the line itself. On hosted targets libcraft supplies the hooks (C99 `fwrite` to the standard error stream, then `abort()`); on freestanding targets the user or board support package provides them, and a missing one is the link error E406 (`spec/bindings.md` §6.4). The generated code itself includes neither `<stdio.h>` nor calls `abort`.
- **Message bytes.** A `str` is not NUL-terminated and may contain NUL, so the trap routine copies the bytes of `msg` by length into the line, and the hosted hook writes them with `fwrite(ptr, 1, len, stderr)`, not `fputs`. It escapes control bytes (`\n`, `\r`, every other C0 byte, and DEL) as `\xNN` so the report stays one line, and it truncates a message longer than 1024 bytes to its first 1024 bytes followed by `...`. It reads the bytes once before `abort()` and never stores or frees them; this is safe because `msg: str(a)` is a live checked borrow and no drop runs on the trap path. A trap that happens while a message is being built, before `trap` is called, is simply the reported trap.
- **Values in compiler traps.** A bounds trap reports the index and the length (`cat.craft:41:20: trap: index 7 out of range for length 4`): the lowering passes the two integers to a `libcraft` routine (for example `sc_trap_bounds(file, line, col, idx, len)`) that formats integers itself and needs no `std/fmt`. Integer-overflow traps report their operands, and a run-time `requires` failure reports its operands where that is cheap. Other trap kinds carry no values.
- No owner drop, `defer` block or `Drop` implementation runs after a trap, and no buffered output of the program is guaranteed to be flushed. The exit status is that of `abort` on the target.
- A trap cannot be caught in static Craft. A trap inside a concurrent task ends the whole process (`spec/concurrency.md` §6). When a dynamic file is run embedded in a C host, the VM boundary turns a script trap into an error returned to the C host instead (`spec/dyn.md` §4); that mode is outside core Craft.
- Recoverable failures are returned as values (`Result`, `Option`; `spec/errors.md`), as the `try_` allocation forms do.

## 15. Diagnostics

### 15.1 Form
A diagnostic has a file, a line, a column, a severity (error or warning), a code, a message, and, where possible, a suggested fix. Diagnostics are sorted by position.

**Column unit.** A column is the 1-based UTF-8 byte offset within its line; a byte order mark at the start of a file is not part of line 1 and is not counted; a tab counts as one byte. Lines are split at `\n`, and a `\r` immediately before it belongs to the line terminator, so a file with CRLF and the same file with LF report the same columns. The same unit is used by `meta.column()` (§3.5), by the trap message of §14.4 and by the `--json` records (`spec/modules-and-tooling.md` §3).

Diagnostics are a primary part of the language. Every error in a single run is reported, not only the first. Each diagnostic is available as a structured, machine-readable record with the same fields as its human-readable form. A diagnostic for a compile-time failure gives the call path through the interpreter. Each code has a long-form explanation that the tool can print. A diagnostic that has a machine-applicable fix gives it. `craft --json` emits the records as NDJSON, one object per diagnostic, in the format of `spec/modules-and-tooling.md` §3.

### 15.2 Codes

Codes are `E` followed by three digits. The ranges are fixed; `spec/modules-and-tooling.md` §3 uses this table and adds no codes of its own.

| Range | Group |
|---|---|
| E001–E099 | ownership, moves, borrows, lifetimes, `free`, arenas, closures' captures (borrow-checker.md) |
| E100–E199 | lexical and syntax errors (grammar.md) |
| E200–E299 | names, scopes, visibility, modules and imports, pragmas |
| E300–E399 | types, inference, kinds, patterns and exhaustiveness, conversions, thread-safety protocols |
| E400–E499 | `unsafe`, foreign declarations, C lowering, compiling and linking the C output |
| E500–E599 | laws, contracts, implementations, proofs, `judge`, the gate (§15.3, rules.md) |
| E600–E699 | compile-time evaluation: fuel, `eval`, `when`, quotes and splices |

Codes already in use keep their numbers. E511 is a compile-time evaluation error that predates the E600 range; it keeps its number. A warning uses the code of the rule it reports, with severity `warning`.

| Code | Meaning | Sections |
|---|---|---|
| E001 | Conflicting access to a value while a borrow of it is live | §10.4 |
| E002 | Use of a moved or freed value; move out of a field, an index, a dereference or a borrow | §10.2, §10.3 |
| E003 | Write, or a `self: mut` call, through a shared borrow or `dyn_ref`, or a write through a `ptr(const(T))` (`p[i]`, `(*p).f`, `^p[i]`) | §10.4, §7.2, `spec/generics.md` §5 |
| E010 | Missing, ambiguous or incorrect lifetime annotation on a borrow result, or a returned borrow needing an unstated outlives bound, or a borrow of a temporary owner that outlives its temporary scope | §9.3, §7.5, borrow-checker.md §10.6 |
| E011 | Borrow from an arena used after the arena was destroyed | §11.3 |
| E012 | `free` applied to a `gc` value or a non-owned pointer | §10.3, §11.4 |
| E013 | `gc` allocation outside the GC arena or its rules: an owner inside `gc(T)`, or a GC-carrying type in untraced storage | §11.4 |
| E014 | Closure outlives a borrow it captured; a borrow captured by an `own` or `gc` closure | §7.6, §9.5 |
| E015 | Element borrow held across growth or rehashing of its container (the E001 conflict, reported with the growth call named) | §11.6 |
| E016 | Closure passed where a function pointer is expected | §4.8, §9.5 |
| E017 | Borrow outlives its source: a borrow of a local, or of a body-local region, flows into a result or into a place that outlives the body, or its source is dropped or moved before the borrow's last use | borrow-checker.md §10.5, §10.6 |
| E018 | Capture list does not name an outer variable the body uses, or an entry's mode does not fit the closure kind (`^x` in a shared stack closure) | §7.6 |
| E019 | A function declared `diverges` may return: its body contains a `return`, or its exit node is reachable; the diagnostic names one path | §6.3, §8.2 |
| E100 | Invalid token: a character outside the source alphabet, an unterminated string (a raw string is E115), character literal or comment, or an invalid escape | §1, §5, grammar.md §1 |
| E101 | Identifier character directly after a numeric literal (there are no literal suffixes) | §5 |
| E102 | Duration literal does not fit `u64` milliseconds | §5 |
| E103 | `$` outside the token tree of a `quote_form` | §1.5 |
| E104 | Unbalanced token tree in a `quote_form` or in an untaken `when` branch | §3.4, §3.5 |
| E105 | Struct literal in a condition position without parentheses | §4.3a, §8.3 |
| E106 | Chained comparison (`a < b < c`) or chained `or` | §7.1 |
| E107 | Assignment used as an expression, or chained assignment | §7.1 |
| E108 | Different bitwise operators mixed without parentheses | §7.1 |
| E109 | Reserved for the retired `switch` keyword; no longer emitted (`switch` is an ordinary identifier) | §1.4, §8.4 |
| E110 | C preprocessor directive (`#include`, `#define`, `#if`, ...) in Craft source; the diagnostic names the Craft form | §2.2, REQ-1 |
| E111 | One-element tuple or empty tuple `()` | §4.3d |
| E112 | A surface head outside the declaration position its form allows, or with a result type of the wrong domain: `comptime` not before `fn` at item start, `macro` not at item start, `macro ... -> prop` (use `theorem`), `theorem` with a non-proposition result, ; the diagnostic names the canonical form | §1.5, §3.1, §3.2 |
| E113 | Reserved word used as an identifier, or a word from another language (`let`, `impl`, `trait`, `case`, `do`) used as one; the diagnostic names the Craft form | §1.4 |
| E114 | Any other syntax error: the input does not match grammar.md | grammar.md |
| E115 | Unterminated raw string literal: no closing `"` followed by the same number of `#` before the end of the file | §5, grammar.md §1 |
| E116 | Intrinsic declaration (an `fn` or `comptime fn` with `;` in place of a body, a body-less `macro` which names this rule and the canonical form, a `struct` with `;` in place of its field list, or a `const` without an initializer) outside a compiler-provided unit | §3.1, `spec/modules-and-tooling.md` §5 |
| E117 | Rest parameter (`name:...C`) that is not the last parameter, or in anything other than a `comptime fn` or `macro` (a run-time function, a protocol operation, a closure) | §3.1 |
| E200 | Unresolved name, or field or method access through a raw pointer (`p.f`, `p.m()` on `ptr(T)`; the diagnostic names the explicit `(*p).f` or `(*p).m()` fix) | §6.2, §7.2 |
| E201 | Name declared twice in a block, or a name that shadows a name of an enclosing block | §6.2 |
| E202 | Import cycle; the diagnostic names the cycle | §2.1 |
| E203 | Ambiguous unqualified name brought in by two imports | §2.1 |
| E204 | Private item, or private field, used outside its unit | §6.6 |
| E205 | Pragma in the wrong place: a file pragma that is not the first item, or an item pragma not directly before an item | §3.1 |
| E206 | Pragma attached to an item it does not apply to | §3.1 |
| E207 | Pragma given twice for one file or item | §3.1 |
| E208 | Unknown pragma | §3.1 |
| E209 | User item or hand-written foreign declaration whose name is a prelude name | §13.1 |
| E210 | One name defined as both a runtime and a compile-time function in one scope | §3.1 |
| E211 | Two `test` items of one unit with the same name | §1.4, `spec/lib/test.md` §3 |
| E212 | A `test` item whose name is not a string literal | §1.4, `spec/lib/test.md` §3 |
| E213 | A `test` item that is not at item level (inside a function, block or another item) | §1.4, `spec/lib/test.md` §3 |
| E214 | Use of a feature whose binding is not selected: `gc(T)`, `gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box`, `Dyn` or a dynamic file with `--gc-binding=none`; or a use of a **binding-backed item** of a library module whose binding family is not selected (for example `fs.read_dir` with `--os-binding=none`) or whose target C-library capability is false (for example `setjmp` without `c_setjmp`). Reported at the use (the call or function-value expression), never at an import, naming the item and the option or target-file field, with a fix-it | §0.3, §11.4, `spec/bindings.md` §1.4, `spec/modules-and-tooling.md` §5 |
| E300 | Type mismatch | §4.8 |
| E301 | Declaration, literal element or field without an initializer whose type is not `Zeroable` | §4.3, §4.3a, §6.1 |
| E302 | Non-exhaustive `match`: missing variants (listed) or a missing `_` arm | §8.4 |
| E303 | Redundant `_` arm on an exhaustive `match` (warning) | §8.4 |
| E304 | Value moved into, or borrow captured by, a task whose type is not `Send` (or not `Sync` for a shared borrow); task result not `Send` | `spec/concurrency.md` §3 |
| E305 | Inference would have to choose an ownership or borrow mode for an omitted type; the diagnostic suggests the written form | `spec/type-inference.md` §2 |
| E306 | Range index, or `raw_ptr` of an array, applied to a value that is not a place (and, for a range index, not of type `slice`, `slice_mut` or `str`) in run-time code | §4.3, §13.1 |
| E307 | Tuple field `t.N` out of range | §4.3d |
| E308 | Argument of the wrong kind: a type where a value is expected, or a value where a type, constant or syntax category is expected | §4.2 |
| E309 | Generic call with some but not all of its type and constant arguments | §4.2, §9.8 |
| E310 | Compile-time call yields a syntax node of the wrong kind for its position | §3.5 |
| E311 | Type cannot be inferred; an annotation is needed | `spec/type-inference.md` §6 |
| E312 | Infinite type (occurs check) | `spec/type-inference.md` §4 |
| E313 | Integer literal out of range for its type | §5 |
| E314 | Conversion with `as` that the language does not allow | §4.8 |
| E315 | `const(T)` used other than as the pointee of a raw pointer | §4.2 |
| E316 | `select` that can wait but has no `cancelled` arm, or a `select` arm whose operation is not `recv`, `send`, `timeout`, `cancelled` or `_` | `spec/concurrency.md` §5.5 |
| E317 | `start` children of one `scope` with different `Result` error types | `spec/concurrency.md` §2 |
| E318 | Constant memory ordering not allowed for the atomic operation | `spec/concurrency.md` §5.3 |
| E319 | `void` used as the type of a binding, parameter, array or slice element, or pointee of `own`/`ref`/`mut`/`gc`, or a `void` payload given a value | §4.3c |
| E320 | Arena allocation (`alloc`, `alloc_slice`) of a type that needs a drop | `spec/memory.md` §1 |
| E321 | A type that implements `Deref` declares a method with a `self` receiver; its operations are qualified associated functions | §6.7, §7.2 |
| E322 | `match` outside the declaring unit on an enum declared with `pragma(non_exhaustive)`, with no `_` arm; the diagnostic names the pragma | §3.1, §8.4 |
| E323 | `typeof` applied to a type; its operand is a value expression | §4.2 |
| E324 | `typeof` result mentions a lifetime in a `pub` signature or a field, where it cannot be named | §4.2 |
| E325 | Circular `typeof`: the operand's type depends on the type being declared | §4.2 |
| E326 | Enum underlying type is not a fixed-width or C-ABI integer type | §4.3b |
| E327 | Enum discriminant is not a compile-time constant of the underlying type, or `= e` on a payload variant of an enum without an underlying type | §4.3b |
| E328 | Enum discriminant does not fit the underlying type | §4.3b |
| E329 | Duplicate enum discriminant | §4.3b |
| E330 | `vec(T, N)` with an element type that is not an integer or float type, or `N` not a power of two from 1 to 64 | §4.2 |
| E331 | `shuffle` index that is not a compile-time constant or is out of range | §4.2 |
| E332 | Lifetime parameter not used by any field (use `Held(a, T)` for a lifetime with no borrow field) | `spec/generics.md` §2 |
| E400 | Unsafe operation outside an `unsafe` block, or call of an `unsafe` function outside one | §12 |
| E401 | Read, write, or borrow of a `var` global outside `unsafe` | §6.4, §12.3 |
| E402 | Foreign declaration incompatible with the `cinclude`d header, the C99 library prototype, or another declaration of the same name; or an exported `pub extern "C" fn` name that is a C keyword, a reserved identifier, or begins with `sc_` | §6.8, §13.3 |
| E403 | `goto` outside `unsafe`, into the scope of an owner or a `defer`, backward over an owner declaration or a `defer`, or forward over a `defer` statement of the label's block | §8.6 |
| E404 | Missing or stale interface of an imported unit, including one recorded under a different target configuration, when the implementation reports instead of rebuilding | §2.1, `spec/modules-and-tooling.md` §5 |
| E405 | The C compiler rejected the generated C (an internal error unless foreign C is involved) | `spec/modules-and-tooling.md` §5 |
| E406 | Link failure: an unresolved or duplicate C symbol, a binding built for another ABI, or units that cannot be rebuilt (prebuilt interface and object without source, a hand-assembled link) compiled under different target configurations | §2.1, `spec/modules-and-tooling.md` §5 |
| E407 | `setjmp` used outside the C99 7.13.1.1 positions or as a value (a transparent `unsafe { setjmp(..) }` block counts as the call; a `match` on `setjmp` with a binding pattern, a guard or a `_` arm that names the value is a use as a value), or a function that calls `setjmp` declares an owner local or contains `defer` | `spec/errors.md` §5 |
| E408 | Layout-model disagreement: the generated C layout check of a compile-time `sizeof`, `alignof` or `meta.offset_of` failed; the diagnostic names the type, the target and both values | §7.1, §14.3 |
| E409 | A C compiler option that breaks IEEE 754 semantics was given to the build driver: `-ffast-math`, `-Ofast`, `-funsafe-math-optimizations`, `-ffinite-math-only`, `-fassociative-math` or `/fp:fast` (a build error naming the option) | §4.1, `spec/modules-and-tooling.md` §5 |
| E410 | Attribute, primitive type or lowering not available on the selected target or C compiler family | §0.3, §13.1 |
| E500 | Proof or law not accepted by the checker | §9.9, rules.md C.6 |
| E501 | Types not comparable: a term has no normal form (trap or fuel) | §4.8, rules.md G.5.4 |
| E502 | Neutral type where equality is needed; a fact is required | §4.8, rules.md G.5.3 |
| E503 | Proof depends on unsafe, foreign, allocation, mut writes or var globals | §9.9, rules.md C.5 |
| E504 | Recursive proof definition fails the structural termination check | §9.7, rules.md C.4 |
| E505 | Requirement has no implementation for the given type arguments; or `pragma(may_dangle(...))` with no argument, on a non-`Drop` implementation, on a `implement` not declared `unsafe`, on a parameter that is not a type parameter of the implementation, or on a parameter named in its `where` clause | §9.9, rules.md H.4; §3.1, §9.8 |
| E506 | Two implementations of one protocol for the same type arguments, or two overlapping generic implementations, or a type that implements both `AsSlice` and `AsStr` ("range-index view implemented twice") | §9.9, §4.3, rules.md H.2 |
| E507 | Implementation written outside the unit that declares the protocol or the head type of its first argument after peeling transparent wrappers (and, for `Drop`, `unsafe implement` and methods, outside the type's unit, with the declared type itself as first argument) | §9.9, rules.md H.3 |
| E508 | Implementation clause beyond what the protocol allows | §9.9, rules.md G.4.1 |
| E509 | judge rejects a law, a borrow certificate or a `requires` discharge certificate that the main checker accepted | §15.3, rules.md D.3 |
| E510 | old(x) used outside ensures, or on a parameter that is not mut | §9.9, rules.md G.4.6 |
| E511 | eval(e) of an expression with no compile-time value, or a `static_assert` condition that is not a `bool` (legacy number; compile-time group) | §3.5, `spec/lib/meta.md` §5.3 |
| E512 | Generic body uses an operation its constraints do not allow | §9.8 |
| E513 | `requires` or `ensures` expression (or a function it calls) is not contract-pure | §9.9, rules.md B.4 |
| E514 | Obligation below the gate level, or open (a failed obligation reports its own code) | §15.3, rules.md G.4.5 |
| E515 | A `theorem` with a body is discharged with a mode other than `by proof`: the body is the proof def, so the modes contradict | §9.9, rules.md B.2 |
| E600 | Compile-time code ran out of fuel; the diagnostic names the function and the steps used | §3.2 |
| E601 | `error("msg")` called, or another compile-time call failed | §3.1, §3.2 |
| E602 | `when` condition is not a compile-time `bool` | §3.4 |
| E603 | Floating-point value in compile-time code | §3.2 |
| E604 | Splice `$name` whose name is not a parameter or `const` of the enclosing `comptime fn` | §1.5, §3.5 |
| E605 | Quote of the wrong syntax category for its declared refinement; `meta.parse` with a category other than `Expr`, `Type`, `Stmt`, `Item` or `Pattern`; `meta.eval` of a non-expression token, of a caller-supplied token, or of a struct/tuple/payload-enum value in expression position | §3.5, `spec/lib/meta.md` §5.11 |
| E606 | Cycle between compile-time expansion and the type of an item it needs | §2.2 |
| E607 | Reflection misuse: a `std/meta` structure query on a type of the wrong kind (`fields_of` of a non-struct, `variants_of` of a non-enum), or on a type not yet declared at the call; also `meta.ident` of a string that is not a valid identifier or is a reserved word, and `meta.ident_text`/`meta.literal_text` of a node of the wrong kind | §3.5, `spec/lib/meta.md` §5.2, §5.7, §5.8 |
| E608 | Compile-time-only type (`type`, `token`, `prop`, or an aggregate holding one) used at run time: a local, a run-time parameter or result, a field of a run-time type, an allocation, a run-time generic argument, or `sizeof`/`alignof` of one | §3.2, §7.1 |
| E609 | `sizeof`, `alignof` or `meta.offset_of` of an abstract type (a type parameter) in a compile-time position (array length, `when`, `eval`, top-level `const`, pattern, proof term) | §7.1 |
| E610 | `embed` or `embed_str`: file not found or unreadable | §3.2, `spec/lib/meta.md` §5.4 |
| E611 | `embed` or `embed_str`: path outside the permitted roots (sandbox escape) | §3.2, `spec/lib/meta.md` §5.4 |
| E612 | `embed` or `embed_str`: the path is not a regular file (after following symlinks) | §3.2, `spec/lib/meta.md` §5.4 |
| E613 | `embed` or `embed_str`: file larger than `--embed-max` | §3.2, `spec/lib/meta.md` §5.4 |
| E614 | `meta.parse`: the text is not exactly one fragment of the requested category — a lexical error, an unbalanced token tree, empty or whitespace-only text, trailing tokens, a `$` splice, or a construct the grammar rejects; the message names the generated line, column and reason, at the call site (E615 is reserved for a `cat: str` fallback and is unused) | §3.5, `spec/lib/meta.md` §5.11 |
| E616 | `meta.eval`: eval nesting exceeds the `--ct-eval-depth` limit (default 32); the diagnostic lists the eval chain | §3.5, `spec/lib/meta.md` §5.11 |
| E617 | Expansion output budget exceeded (`--ct-nodes`): the syntax nodes emitted by one expansion, including duplicated splice trees, exceed the limit | §3.5, `spec/lib/meta.md` §5.11 |

- Lints are warnings with names instead of codes. `implicit_drop` reports a drop the compiler inserted at a join (borrow-checker.md §10.7); it is a note unless raised to `warn`. `craft --explain-drops` lists every inserted drop. Lints and their levels are listed in `spec/modules-and-tooling.md` §3.

### 15.3 Laws, proofs, and the gate
- A failure of a law, a contract, an implementation, or a proof takes its code from the E500 to E599 rows of §15.2. It carries the fields of FR-21.3: the law, the step, the span, the expected and observed terms, the facts and hypotheses in scope, and a suggested fix. A failure by running out of fuel is E600 and names the function and the steps used (§3.2).
- The gate is `--require=LEVEL`, with levels `proved`, `tested`, `assumed`, strongest first. The default is `tested`, so a default build accepts `proved` and `tested` obligations and rejects `assumed` ones; `--require=proved` enforces full formal proofs (including `decreases(e)` on iterative loops unfolded by laws). An obligation is below the gate when its own status or any status in its assumption set is weaker than LEVEL. A status of `open` or `failed` fails at every level (rules.md G.4.5, C.6).
- The exit status is 0 when every obligation meets the gate level, 1 when some obligation fails, is open, or is below the gate level, and 2 for input errors (rules.md D.2).
- A build with `--f-disable-boundscheck` (§4.3) prints `bounds checks disabled` as the first line of the report and of the `--judge` output. Every `proved` or `tested` status in it holds only for runs in which no index is out of range, and the report says so next to the gate level.
- A normal obligation report records the bounds checks eliminated by proof or hoisting and states that bounds semantics remain checked (§4.3).
- `craft --judge` runs `judge`, a separate program that re-checks the core file. It prints `ALL PROOFS CHECK` when both checkers accept every `by proof` law (and, once implemented, every borrow certificate and every certificate of a statically discharged `requires`), and `SOME PROOFS FAIL` otherwise (rules.md D.3). A static `requires` discharge removes a run-time check, so `judge` re-checks it through a discharge certificate (rules.md C.3a); until that milestone the output lists such discharges as `main checker only`. `verdict` is only the result type of a checker; `judge` is the verification program.
