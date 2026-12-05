# SafeC Language Specification

Version: 2026-12-04. This document specifies the SafeC language. Parts that are not yet settled are marked **TBD**. Annex A is the decision log, and Annex B lists the items that are still open. The normative companion documents listed below govern the areas they cover; this document states each such area in one line and points to the companion (Q115).

Companion documents:
- `grammar.md`: the complete lexical and syntactic grammar (normative for syntax, Q114).
- `requirements.md`: requirements (REQ-n), functional requirements (FR-n.m), acceptance criteria (AC-n.m), design rules, and the open questions in its §2.
- `research-docs/plan.md`: implementation phases.
- `research-docs/candidates.md`: features under evaluation that are not part of the language yet.
- `research-docs/metaprogramming-survey.md`: the survey behind the compile-time design (§3).
- `research-docs/rust.md`, `research-docs/rust-spec.md`, `research-docs/bend2.md`, `research-docs/marvin.md`: reference copies of other languages' documentation.

Normative companions (Q115): `borrow-checker.md` (§10), `rules.md` (§9.9), `type-inference.md`, `generics.md`, `control-flow.md`, `errors.md`, `memory.md`, `concurrency.md`, `dyn.md`, `modules-and-tooling.md`. Where a companion and this document disagree, the later decision in Annex A governs, and the disagreement is a defect to be fixed.

## 0. Conventions

### 0.1 Status
- **TBD** marks a part that is not yet settled. Where a candidate or question names it, the marker gives the reference.
- **Library** marks a part that belongs to a library or runtime document, not to the language.
- Everything else in this document is part of the language.

### 0.2 Normative terms
- **must** and **is an error**: a conforming implementation rejects the program at compile time with a diagnostic from §15.
- **is undefined**: behaviour the language does not define. It can occur only inside `unsafe` (§12), or in a build that disables the run-time bounds checks with `--f-disable-boundscheck` (§4.3, §14.1).
- **may**: permitted, but not required.

### 0.3 Lowering target
Every SafeC program is translated to conforming C99 (C99 §4p7) targeting hosted or freestanding C99 implementations with two's-complement integers and IEEE-754 `float` and `double` (design rule 5 of `requirements.md`). The translation needs nothing beyond the C runtime startup (crt). Where this document says a construct lowers to C, the translation preserves the behaviour stated here.

A dynamic file (`spec/dyn.md`, Q101) needs libsafec runtime services (the collector, `Dyn` dispatch, and a name table for the host API); it is in the platform-binding tier below and is the one stated exception to design rule 5's ban on runtime type information (`spec/dyn.md` §5, Q128).

The portability of the output has three tiers (Q61):
- **Core SafeC.** A program that declares no foreign function, uses no `cinclude`, and links no libsafec platform binding lowers to C99 whose behaviour depends on no unspecified, undefined, or implementation-defined behaviour beyond the target assumptions above and the sizes and alignments of §14.3. Such output behaves the same on every C99 implementation that meets those assumptions. It is not claimed to be *strictly* conforming in the sense of C99 §4p5, because the two's-complement and IEEE-754 assumptions and `<stdint.h>` exact-width types are themselves implementation-dependent.
- **Foreign code.** A program that declares foreign functions (§13.3) or uses `cinclude` (§3.3) is as portable as the C it calls. The SafeC side of each call is translated as above; whether the called function exists and what it does are properties of the platform, not of SafeC.
- **libsafec platform bindings.** The optional library libsafec is linked only by programs that name it, and its portable part is C99. Its platform bindings (the garbage collector, §11.4; threads and atomics, `spec/concurrency.md` §1) are platform-specific and are outside the core guarantee; a program that uses one is as portable as that binding. A binding may use C11 or platform APIs internally, but it is compiled separately and its interface header is C99, so the generated code of every program stays C99 and never includes `<threads.h>`, `<stdatomic.h>`, or `<pthread.h>` (Q62). The thread binding's interface (`safec_thread.h`) is fixed in `spec/concurrency.md` §7 (Q132).

**Target extensions.** Three constructs cannot be expressed in C99: over-alignment (`pragma(align(N))` with `N` above the largest standard alignment), `pragma(packed)`, and inline assembly (`asm`, inside `unsafe`) (`spec/memory.md` §3, Q63). They are the only constructs whose generated code goes beyond C99. They lower through the target's extension (`_Alignas`, a packing attribute, the compiler's `asm` form), each use is listed in the build report, and a target without the extension rejects them. A program that uses none of them stays within the tiers above.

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
**Reserved words.** A reserved word cannot be used as an identifier anywhere (Q112):

`alignof`, `as`, `asm`, `break`, `const`, `continue`, `default`, `defer`, `else`, `enum`, `extern`, `false`, `fn`, `for`, `goto`, `if`, `in`, `match`, `null`, `or`, `pub`, `quote`, `return`, `scope`, `sizeof`, `spawn`, `start`, `static`, `struct`, `switch`, `test`, `true`, `type`, `union`, `unsafe`, `use`, `var`, `when`, `while`

Each has one meaning (Q146):

| Word | Meaning |
|---|---|
| `const`, `var` | bindings and globals (§6.1, §6.4); `const` is also the type qualifier (§4.7) and introduces `const n` parameters (§9.8) |
| `fn`, `return` | functions (§6.3, §8.7) |
| `if`, `else`, `while`, `for`, `in`, `break`, `continue`, `match`, `default` | control flow (§7.7, §8); `else` also continues a `when` form (§3.4) |
| `goto` | allowed only inside an `unsafe` block (§8.6) |
| `defer` | block-scoped `defer { ... }` and error-exit `defer (e) { ... }` (§8.8) |
| `unsafe` | unsafe blocks, `unsafe fn`, and `unsafe satisfy` (§12, Q57) |
| `struct`, `enum`, `union`, `type` | type declarations (§4.3a, §4.3b, §6.5); `type Name = T;` is a type alias, and `type NAME;` inside an `extern "C"` block declares an opaque foreign type (§13.3, Q74). `type` is also the kind of a type parameter, `T: type` (§9.8) |
| `extern` | foreign blocks `extern "C" { ... }` and exports `pub extern "C" fn` (§13.3, §6.8) |
| `pub` | the visibility keyword (§6.6) |
| `use` | named imports `use name = include(...)` and `use name = cinclude(...)` (§2.1, §3.3, Q98), and closure capture lists `(params) use [...]` (§7.6, Q107) |
| `as` | explicit conversion (§4.8) |
| `true`, `false`, `null` | literals (§5) |
| `static` | the program-long lifetime, used as a lifetime argument (`str(static)`, `ref(static, T)`; §4.4, §10.9); it cannot be declared as a lifetime parameter |
| `when`, `quote` | special forms with their own syntax (§3.4, §3.5), not compile-time functions: they are not declared in the prelude, cannot be named as values, passed, or shadowed, and are never written with a call's argument list alone (Q110) |
| `scope`, `start`, `spawn` | structured concurrency (`spec/concurrency.md` §2) |
| `or` | `T or E` result type sugar and `expr or fallback` (`spec/errors.md` §2) |
| `test` | the discharge mode `by test(D)` (§9.9) and the unit-test item `test "name" { ... }`, recognised only at the start of an item; the runner and assertions are in `std/test` (`spec/modules-and-tooling.md` §2). The two uses never occur in the same position |
| `asm` | inline assembly `asm("...")`, a statement allowed only inside an `unsafe` block. It is a target extension outside core C99 (§0.3, Q63): its operand syntax is the target compiler's, each use is listed in the build report, and a target without an `asm` form rejects it (`spec/memory.md` §3) |
| `switch` | reserved so that using it produces error E109, which names `match` (§8.4) |
| `sizeof`, `alignof` | the size and alignment queries `sizeof(T)` and `alignof(T)`: language forms with a type argument and a `usize` result (§7.1, Q146). Sizes and alignments of C types are implementation-defined (§14.3) |

- `own`, `ref`, `mut`, `ptr`, `gc`, `slice`, `slice_mut`, `array`, `str`, `dyn_ref`, `dyn_mut`, and `dyn_own` are not keywords. They are builtin type constructors (§4.2), and like every prelude name no item may be declared with them (§13.1, Q86).
- `case`, `do`, `let`, `impl`, and `trait` are not keywords; a diagnostic for `let` or `impl` at the start of a statement or item names the SafeC form (`const`/`var`, `satisfy`).

**Contextual words.** A contextual word is an ordinary identifier except in the positions listed; it may be used as a name elsewhere:
- `requirement`, `satisfy`, `law`: at the start of an item (§9.9).
- `requires`, `ensures`, `by`: after a function signature or in a satisfaction (§9.9). `old` is recognised only inside `ensures`.
- `decreases`: in a `while`, C-`for` or iterator-`for` loop header (§8.5).
- `where`: after a signature, a requirement head, or a satisfaction head (§9.8, §9.9).
- `timeout`: immediately after `scope` (`scope timeout(d) { ... }`, `spec/concurrency.md` §2), and as an arm operation inside `select`.
- `select`: at the start of an expression or statement when followed by `{` (`spec/concurrency.md` §5.5, Q125); `cancelled` as an arm operation inside `select`.
- `list`, `map`: as literal prefixes `list[...]` and `map{...}` in a file whose first item is `pragma(dynamic);` (`spec/dyn.md` §3, Q101). In a static file they are ordinary identifiers.
- `pragma`: at the start of an item, as a file or item pragma (§3.1, Q111). The pragma names `dynamic`, `comptime_type_args`, `packed`, and `align` are recognised only inside `pragma(...)`.
- `exists`, `forall`: as quantifiers `exists(x: T, P(x))` and `forall(x: T, P(x))`, only when the word is immediately followed by `(` (Q151). Both are also prelude names (Q86, E209), not keywords, so no other declaration of them exists.
- The duration suffixes `ms`, `s`, `m`, `h` are part of a duration literal token (§5), not identifiers.

### 1.5 Literals, `@` and `$`
Literal forms are defined in §5. The character `@` appears only in the definition of a compile-time function, `fn @name` (§3.1). It is an error anywhere else.

The character `$` is the splice token (Q113). It has no other meaning in SafeC.
- `$` followed immediately by an identifier, with no space, is one token, `$name`. It is valid only inside the token tree of a `quote_form` (§3.5). A `$` anywhere else, including outside a quote in compile-time code, is an error.
- `$name` is the only splice form. `name` must be a parameter or a `const` binding of the enclosing `fn @` whose value is a token (of any refined category, §3.5), a `[]token` in a sequence position (§3.5, Q152), or a compile-time constant (§3.2); any other name is an error at the quote. A computed splice is written by binding the value to a `const` first. There is no `$(expr)` or `${expr}` form.
- A `$` not followed by an identifier is an error. Because `$` has no other use, no escape for a literal `$` is needed; a `$` inside a string or character literal is an ordinary character.
- A splice is replaced by the syntax or constant it names. What follows it binds as it would after any primary expression: `$block(x)` calls the spliced expression, and `$t.len` reads a field of it.
- Splicing is hygienic for names and for safety context (§3.5, Q58).

## 2. Program model

### 2.1 Translation unit and modules (Q98)
- **One file, one unit.** Every SafeC source file is a module and a translation unit (also called a unit): it is compiled once, to one C file and one interface (below). An item belongs to the unit of the file that declares it, wherever it is used. "The unit that declares T" (§6.6, §6.7, §9.9, rules.md B.2, H.3) means that file.
- **Imports, not merging.** `include(file)` and `use name = include(file)` (§3.3, `spec/modules-and-tooling.md` §1) import another module. They make the imported module's `pub` items visible, unqualified for `include` and under the qualifier `name` for `use`. Nothing is pasted or merged: the imported module's private items stay invisible, and its definitions are not compiled again into the importer. C headers are not imported this way: `cinclude(file)` or `cinclude("file")` brings their declarations in as foreign declarations (§3.3, §13.3), and `use name = cinclude(file)` does so under a qualifier.
- **Interfaces.** Compiling a unit produces its interface, a file the compiler reads when another unit imports it. The interface lists:
  - every `pub` declaration with its full signature (types, lifetimes, contracts);
  - the checked bodies (as checked syntax trees) of every `pub` generic function, method and type, every `pub` `fn @`, and every `pub` function that the proof checker may unfold (a `pub` function that passes C.5 of rules.md), so that importers can instantiate, expand and unfold them;
  - every satisfaction the unit writes, with its requirement, its full argument tuple and its parameters (rules.md H.2, H.3), including `Drop`, `unsafe satisfy Send/Sync` and the determining requirements;
  - every `pub` law with its proposition and status, and its assumption set (rules.md C.6);
  - the hash of the unit's source, and the hashes of the interfaces it was compiled against (so that a stale interface is detected, `spec/modules-and-tooling.md` §5).
  The interface format is an implementation detail; its contents are not.
- **Order.** A unit is compiled after every unit it imports. Import cycles are error E202, which names the cycle. Each imported file is loaded once per program, however many units import it (Q45).
- **Visibility and linkage.** Every top-level item is private to its unit unless it is marked `pub` (§6.6). A `pub` item is visible to importing units and lowers to a C name with external linkage; a private item lowers to a `static` C name. C names are given by §6.8. Two units that both emit an external definition of the same C name are a link error, reported with both units named.
- **Program checks.** Checks that need more than one unit run over the interfaces when the program is linked: coherence of satisfactions (rules.md H.2, H.3), the uniqueness of `pub` C names, the body hashes of laws that unfold functions of other units, the prelude hash, and the gate over the whole program. A program is the set of units reachable by imports from the unit that defines `main`. A conforming implementation performs these checks before it produces an executable; how units are compiled, when an interface is stale, and how the program is linked are given in `spec/modules-and-tooling.md` §5 (Q102).

### 2.2 Processing order
A translation unit is processed in this order:
1. Read the source. No text is substituted.
2. Lex into tokens (§1).
3. Parse, resolve names, and expand compile-time calls in an interleaved phase (§3.2, §3.5): parse items, statements, and expressions into a syntax tree; whenever a `when` form (§3.4) or a call resolving to a `fn @` in scope is encountered, evaluate it under the interpreter in source order and splice the returned syntax node into the enclosing tree.
4. Check and infer types via the Step-4 obligation solver (`spec/type-inference.md`, §4 to §9), including the signatures of requirements and satisfactions (§9.9).
5. Check ownership and borrows (§10).
6. Check unsafe boundaries (§12).
7. Check laws, contracts, satisfactions, and proofs (§9.9).
8. Lower to C99 and emit, together with the unit's interface (§2.1).

Steps 3 and 4 are not two passes over the whole unit; they run on demand (Q118). Expanding a compile-time call can need types: a refined syntax argument (`expr`, `type`, ...) is parsed in its category, `eval(e)` and a `when` condition evaluate a typed expression, and a type constructor's arguments are typed terms. When an expansion needs the type of an item, signature or constant, that item is checked first (step 4 for that item only), and the expansion resumes with the result. Generic bodies are checked once at their definition (§9.8) and are never re-expanded at instantiation. A demand that leads back to the expansion that raised it (an item whose type depends on the output of a `fn @` that needs that type) is a cycle and is error E606, naming the items in the cycle. Expansion results are spliced in source order, so the meaning of a unit does not depend on the order in which demands are served.

There is no preprocessing phase (REQ-1). The checks that need the whole program run afterwards, when the program is linked (§2.1, `spec/modules-and-tooling.md` §5).

### 2.3 Entry point
A program begins execution at `main`. Two forms are accepted:

```
fn main() -> void { ... }
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 { ... }
```

The second form receives the command-line arguments. The lifetime of `argv` is inferred and covers the whole of `main`. In C99 output the entry point is `int main(int argc, char **argv)`. Before the body runs, the generated `main` copies the C argument vector into an automatic array (a C99 variable-length array of `argc` elements, at least one) of `uint8_t *`, converting each `char *` element by value with an explicit cast, and builds the `argv` slice over that array with length `argc`, converted to the slice's length type. The copy is needed because reading the `char *` objects of C's `argv` through a `uint8_t *` lvalue would violate the C99 aliasing rules (6.5p7); converting each pointer value is defined (6.3.2.3p7), since `char` and `uint8_t` have the same alignment. The copy uses no heap allocation. The returned `i32` is the exit status. A `void` `main` lowers to `int main(void)` and returns 0.

### 2.4 Linking and ABI
- Functions with C linkage (§13.3) use the C calling convention of the target.
- Owned and borrowed pointers have the same representation as the raw pointer they wrap, except when the pointee is a function type: `ref(a, F)`, `mut(a, F)`, `own(F)` and `gc(F)` with `F` a function type are closures and lower to the structs of §9.5 (Q123). Slices, `str` and trait objects are the structs of §4.3, §4.4 and `spec/generics.md` §5. Ownership and borrow constructors do not appear in the ABI otherwise.
- Fixed-width integer types have the representation of the C99 types of the same width from `<stdint.h>`.
- The lowering of `main` is given in §2.3.


## 3. Compile-time evaluation

SafeC has no preprocessor. Work done before run time is written as compile-time calls and compile-time code.

### 3.1 Compile-time calls
A compile-time call has the form `name(args)`, with no `@`. A builtin compile-time function is declared in the prelude with `fn @name`, as a user one is. The compile-time conditional `when` (§3.4) and the quotation `quote` (§3.5) are special forms, not calls; they are listed in the table below for comparison with C only (Q110). A name cannot be both a runtime function and a compile-time function in one scope; that is an error. The one exception is a law and its proof def, which are one entity and share a name (see below).

**Intrinsic declarations (Q147).** The prelude is real, parsed SafeC (`prelude/ints.sc`, `prelude/laws.sc`, `prelude/c99.sc`), and so are the other compiler-provided units. An `fn` or `fn @` declaration written with `;` in place of its body is an *intrinsic declaration*: the compiler binds it by unit and name to a behaviour that has no SafeC body (`include`, `error`, `eval`, `box`, `drop`, `swap`, the `std/meta` queries). It is legal only in a **compiler-provided unit**: the prelude (`prelude/*`), `std/meta` and `std/target` (the list is in `spec/modules-and-tooling.md` §5). Anywhere else it is E116. The declared signature is normative and is type-checked like any other; an intrinsic declaration the compiler does not implement is an error when the unit is built. `extern "C"` declarations are unaffected. A compiler-provided unit keeps its interface and hash like every unit, and its non-intrinsic helpers are ordinary SafeC beside the intrinsic declarations.

| Call | Meaning | C equivalent |
|---|---|---|
| `include(file)` or `include("file")` | Import the SafeC module `file`: its `pub` items become visible in this unit (§2.1). No text is pasted, and the module is compiled as its own unit. | `#include "file"` (quoted form) |
| `cinclude(file)` or `cinclude("file")` | Brings a C header in as foreign declarations (the C types are mapped by §13.2). The bare form searches like `<file>`; the quoted form searches like `"file"`. | `#include <file>` or `#include "file"` |
| `when (cond) { ... } else { ... }` | Special form (§3.4): keep the first branch whose condition holds. | `#if`, `#else` |
| `error("msg")` | Stop compilation with `msg` at the call site. | `#error` |
| `file()` | The file name, as a `str(static)` literal: the path relative to its search root (the project root, or the `-I` directory it was found through), `/` separators, never absolute. Which position it denotes is the position rule of §3.5 (Q153). | `__FILE__` |
| `line()` | The line number, as a `u32` literal; the position rule of §3.5 applies (Q153). | `__LINE__` |
| `pragma(...)` | A compiler directive with a fixed placement; see the pragma table below (Q111). An unknown pragma is an error. | `#pragma` |
| `fn @name(params) -> R { ... }` | Defines a compile-time function, run by the interpreter. | function-like `#define`, typed |
| `quote { ... }` | Special form (§3.5): builds a `token` inside compile-time code. `$x` splices a token or constant into it. | none |

**Pragmas (Q111).** A pragma is a directive, not a call: its argument is a fixed name, optionally with constant arguments, and it is never evaluated as an expression. Every pragma has exactly one placement:
- **File pragma:** written as `pragma(name);`, and it must be the first item of the file. It applies to the whole file.
- **Item pragma:** written as `pragma(name)` with no `;`, immediately before the item it applies to. Several item pragmas may precede one item. Comments may come between a pragma and its item; no other item may. It applies to that item only.

| Pragma | Placement | Target | Meaning |
|---|---|---|---|
| `dynamic` | file | the file | The file is a dynamic file (`spec/dyn.md` §3, Q101). |
| `comptime_type_args` | item | a type constructor: a `fn @` definition whose result is `type`, or a generic `struct` or `enum` declaration with value parameters | That one constructor accepts `fn @` calls in its value arguments (§4.2, rules.md G.5). The opt-in is named by the constructor it precedes, so it never applies to any other constructor; the proof report lists it. |
| `packed` | item | a `struct` declaration | No padding between fields (`spec/memory.md` §3, Q63). |
| `align(N)` | item | a `struct` declaration | Alignment at least `N`, a power of two given as a compile-time constant (`spec/memory.md` §3, Q63). |

A pragma written in a placement or before a target that its row does not allow is an error, and so is a pragma not in the table. A pragma written twice for one target is an error. Pragmas are not inherited: a pragma on a `struct` does not apply to the structs of its fields.

A `fn @` whose result type is `prop` is a proof def. It is checked by the checker (§9.9) and never run, and it may share its name with its `law`.

Constants are not defined with a string form. Use `const NAME: T = expr;` (§6.4). Macros are compile-time functions that return `token` values; there is no separate macro form.

### 3.2 Evaluation
- Compile-time code is written in SafeC, possibly a subset of it. The SafeC compiler contains an interpreter that runs it.
- A compile-time value is a type, an integer or `bool` constant, a `str`, a syntax node, a `prop` (§9.9), the prelude existential pair (§9.9), or a struct, enum variant (§4.3b), fixed array, or read-only slice built from compile-time values. Floating-point values are not part of the compile-time subset (Q46); a float in compile-time code is an error. **Float constants (Q119).** One narrow form is not compile-time code in this sense: a *float constant expression*, built only from floating literals, translated float macro constants (§3.3), other float constants, unary `-`, the binary operators `+ - * /` on operands of one float type, and `as` between `f32` and `f64` or from an integer constant. The compiler folds it with the IEEE 754 semantics of §4.1 (round to nearest, ties to even, each operation in its operand type), not with the interpreter. Float constant expressions may initialize a top-level `const` or `var` of type `f32` or `f64` (or an aggregate of them, §6.4) and appear wherever such a constant is used at run time. They may not reach the interpreter: a float constant used in `fn @` code, in a `when` condition, in a type argument, in a pattern, in an array length, or in a proposition is E603.
- **No I/O (Q145).** Compile-time code performs no I/O. The only files a compilation reads are its sources, the interfaces of imported units, headers named by `cinclude`, and files named by `std/meta`'s `embed`/`embed_str` (`spec/modules-and-tooling.md` §5, `spec/lib/meta.md` §5.4).
- **Compile-time-only types (Q147).** The types `type`, `token` (with its refinements), and `prop`, and any struct, enum, tuple or array that contains one at any depth, are *compile-time-only*. They can be declared anywhere (a `struct Field { ty: type, ... }` is legal), but their values exist only in compile-time code: `fn @` bodies and parameters, `eval`, `when` conditions, and compile-time `const` initialisers. They have no C layout and are never lowered; they are trivially `Copy`, and have no `Drop`, `Send` or `Sync` satisfaction. A use at run time is E608: a run-time local, a run-time function parameter or result, a field of a type that is not itself compile-time-only, `sizeof` or `alignof` of one, an allocation of one, or an instantiation of a run-time generic with one. Run-time code may use a compile-time-only `const` only through a projection that yields a run-time value: `F.name` (a `str(static)`) or `F.index` (a `usize`) of a `Field` constant, for example; the constant itself never reaches C. Of the types of `std/meta`, `Field`, `Variant` and `Param` hold a `type` or an `ident` and are compile-time-only; `Location` holds only run-time values and is an ordinary type (§3.5, Q153).
- Compile-time calls are evaluated in source order within a translation unit.
- A failing compile-time call reports an error at the call site.
- Code produced by a compile-time call is type-checked and borrow-checked like any other code.
- Compile-time code runs under a fuel budget. When the budget is used up, compilation stops with a diagnostic naming the function. Running out of fuel is never success: in a proof, a test, or a type comparison it is reported by its own diagnostic from the E500 range (§15.3), and a type comparison that needs such a term is reported as "type not comparable" (§4.8).

### 3.3 Include
- `include` is a compile-time function, declared `fn @include` in the prelude. A call is written `include(...)`, with no `@` (§1.5).
- The argument of `include` may be a computed `str`, evaluated at compile time.
- An included file is a SafeC module, compiled as its own unit (§2.1). Its conventional extension is `.sc`, and the extension is part of the name given to `include`: `include("libsafec/io.sc")`. Headers are not a separate language, so no `.h` or `.sh` form exists for SafeC modules; the importer reads the module's interface (§2.1).
- `include(file)` makes the module's `pub` items visible unqualified; `use name = include(file)` makes them visible only as `name.item` (`spec/modules-and-tooling.md` §1). Two unqualified imports that make the same name visible are an error at the first use of that name, naming both modules.
- `include(file)` and `include("file")` name SafeC source; `cinclude(file)` and `cinclude("file")` name C headers, whose declarations are read as foreign declarations (§13.3). SafeC source is never included with `cinclude`. A bare name is a path made of identifiers, `/`, `.` and `-`.
- **Search order (normative; Q2).** Both `include` and `cinclude` use the same two orders. The quoted form searches the directory of the including file, then the `-I` directories in the order given, then the system directories. The bare form searches the `-I` directories in the order given, then the system directories. Every other mention of the search order in the specification refers to this bullet.
- `cinclude` runs a C99 preprocessor and declaration translator on the named C header, mapping C99 types, structs, enums, and function prototypes into SafeC foreign declarations (§13.2, §13.3). C constructs that have no SafeC foreign representation (such as function-like macros or non-standard compiler extensions) are skipped or reported; a wrapper in libsafec handles those cases (§13.4).
- **Target of translation (Q67).** `cinclude` preprocesses and translates the header for the same target, with the same predefined macros, `-D`/`-U` definitions and `-I` directories, as the C compiler that compiles the output. The build passes one configuration to both. A header translated under one configuration and compiled under another is a build error that the compiler cannot detect; the build report records the configuration used.
- **Object-like macros (Q67).** After the header is preprocessed, each object-like macro defined by it is translated by the form of its full expansion:
  - an integer constant expression (C99 6.6), including character constants and enumeration constants, becomes `const NAME: T = v;`, where `T` is the SafeC type of the expression's C type (`int` is `c_int`, `unsigned long` is `c_ulong`, `int32_t` is `i32`, and so on, §13.2, §13.3) and `v` is its value computed with the target's C semantics. `EOF`, `O_RDONLY`, `SEEK_SET` and `INT_MAX` are of this form;
  - a single string literal becomes `const NAME: str(static) = "...";` holding its bytes without the terminating NUL (§4.4). Passing it to C needs an explicit C-string conversion;
  - a floating constant, or a float constant expression of floating constants (§3.2, Q119), becomes `const NAME: T = v;` with `T` the SafeC float type of its C type (`double` is `f64`, `float` is `f32`; `long double` is not translated) and `v` folded as §3.2 states. `HUGE_VAL` and `FLT_MAX` are of this form when their expansion is a constant;
  - any other expansion (expressions with side effects or run-time values such as `errno`, `stdin` and `stdout`, types, keywords, and every function-like macro) is not translated. Naming such a macro in SafeC is an error that names the macro and its header and suggests the libsafec wrapper (§13.4).
  - A translated integer or string macro constant is a compile-time constant: it may appear in `match` patterns and array lengths, and it lowers to its value, not to the macro name. A translated float macro constant is a float constant (§3.2, Q119): it lowers to its folded value and is not usable where the interpreter runs.
- The C output `#include`s every `cinclude`d header, in the same form and order (Q65, §13.3). The header, not the compiler, provides the C declarations of the names it declares: the compiler emits no prototype, struct, enum, or typedef of its own for them, so the generated code and the C compiler see one declaration of each name. The C compiler must find the header with the same search directories that `cinclude` used; the build passes the `-I` directories through.
- Note: Zig's `@import` names modules from the build graph. It is not adopted here, because it needs a build system, which SafeC does not define.

### 3.4 Conditional compilation
`when` is a special form (Q110), not a compile-time call:

```
when_form = "when" "(" const_expr ")" block [ "else" ( when_form | block ) ] ;
```

- It may stand where an item, a statement, or an expression stands. At item and statement level the `else` part is optional; in expression position it is required, and the selected branch is a block whose tail expression is the value (§7.7).
- `const_expr` is evaluated at compile time under the fuel budget (§3.2) and must yield a `bool`; any other type, or an expression with no compile-time value, is an error at the condition.
- Exactly one branch enters the syntax tree, so `when` may change the declarations visible to later code. The branches not taken are lexed and must be balanced token trees (every `(`, `[` and `{` closed by its partner), but they are not parsed and their names are not resolved. A branch may therefore contain code that is only valid on another target.
- Branch contents are spliced into the enclosing item list, block, or expression with no new scope at item and statement level: an item or binding declared in the selected branch is visible after the `when` as if written in its place.

### 3.5 Compile-time functions, tokens, and syntax nodes

**Definition and call.** `fn @name(params) -> R { ... }` defines a compile-time function. The `@` marks the definition only. A call is written `name(args)`, and it may appear in compile-time code or in a `const` initializer. Whether a call is compile-time or runtime is fixed by the definition.

**Tokens.** `token` is a compiler-defined type whose values are typed syntax objects. A token is built with `quote { ... }` and inspected by compile-time code. It is never a string. Tokens are refined by syntactic category: `expr`, `stmt`, `decl`, `type`, and `ident`. `token` is the general form. A refined token is checked when its quote is built, so a `stmt` quote where an `expr` is required is an error at the quote.

**`quote` is a special form (Q110).** `quote_form = "quote" "{" token_tree "}" ;` is an expression of compile-time code only. Its body is a balanced token tree; the outer braces delimit the quote and are not part of the result. The category of the result is the expected type at the quote (a `return` of a function whose result is `stmt`, a binding annotated `expr`, a parameter typed `decl`, and so on); the body is parsed in that category when the quote is built, and a body that does not parse in it is an error at the quote. With no refined expected type the result is a `token`, parsed in the category of the context where it is spliced. `$name` is the only splice form inside a quote (§1.5; Splicing, below). There is no double-brace or parameterised `quote(...)` form: templates were removed (Q99).

**Splicing and hygiene.** `$x` inside a quote splices a token or constant into the generated code. An identifier written in a quote resolves at the definition site. A name at the call site is bound only by an explicit capture, which diagnostics report. The parameter of a block literal passed as a token is bound hygienically: it cannot capture a caller's name. A call-site name needs `$name`.

**Unsafe hygiene.** Safety context is hygienic, like names. Every token carries the safety context of the place where it was written: tokens written in a quote carry the context of the quote (inside or outside an `unsafe` block of the compile-time function's output), and tokens that reach the output through `$x` carry the context of the call site. An `unsafe { ... }` block written in a quote therefore covers only the operations whose tokens the quote itself wrote. An unsafe operation (§12.3) whose tokens came from the call site is allowed only when the call site is itself inside an `unsafe` block; otherwise it is an unsafe operation outside `unsafe` (§12.4), and the diagnostic names the quote, the splice, and the call site. A compile-time function cannot make its caller's code unsafe, and it cannot grant `unsafe` to tokens it did not write (Q58).

**Result kinds.** A compile-time function may return one syntax node: a type, an expression, a statement, a declaration, a pattern, or a block; or, for a `decl` quote, a sequence of items (Q152). The kind is chosen by the context of the call and checked there.

**Several items (Q152).** A `decl` quote may hold any number of items. An item-level call of a `fn @` that returns such a quote expands to all of them, in order, and each is checked where it lands. An item declared by an item-level expansion binds its name in the calling unit only if the name came from a splice (`$name`); a name written literally in the quote is hygienic: private to the expansion and not nameable by the caller. Satisfactions have no name and are unaffected.

**Sequence splices (Q152).** `$xs` with `xs: []token` (of any refinement) stands, in a sequence position, for zero or more elements. The sequence positions are the comma lists (generic parameters, call arguments, type arguments, `where` constraints, struct and array literal elements, tuple elements, `match` arms) and the juxtaposed sequences (the items of a `decl` quote, the statements of a block). Each element is parsed in the category of the list position when the quote is built; an element that does not parse there is E605, naming the element's index. A library `join` helper is not provided. Elements keep the safety context and the name resolution of the place where their tokens were written (Q58, Q113); identifiers that arrive through splices bind each other by name within one expansion (a spliced binder and a spliced use of it match), while the literal identifiers of the quote stay hygienic at the definition site.

*Empty splices.* A comma list may be empty where the grammar allows an empty list. A group the grammar requires to be non-empty is dropped, with its brackets or keyword, when every element in it was spliced and the result is empty: the generic parameter group (of `satisfy(...)`, the compile-time group of a `fn`, `struct S(...)`), a `where` clause (the keyword too), and the type-argument list of an applied type (`Pair($args)` becomes `Pair`). Elsewhere an empty splice that leaves a required element missing is E605.

**Call-site positions (Q153).** `file()`, `line()` and `meta.column()` denote the position of the *outermost call in run-time code* of the expansion that produced them; when they are not produced by an expansion, they denote their own position. This covers a call written in a quote, a call evaluated in a `fn @` body or helper `fn @`, macros that call macros, and plain run-time code. A definition position is obtained with a top-level `const DEF_LINE = line();` spliced as `$DEF_LINE`. Diagnostics still report both the quote and the call site (AC-18.4). There is no `call_file` or `call_line`. A plain run-time function cannot see its caller (there is no `track_caller` in v1, Annex B): a library that wants a caller position takes an explicit `at: Location` parameter, where `Location { file: str(static), line: u32, col: u32 }` is declared once in `std/meta` and filled by a `fn @` front-end (`spec/lib/error.md`, `spec/lib/log.md`). The compile-time function `meta.text_of(e: token) -> str(static)` returns the source bytes of a node from the start of its first token to the end of its last, with comments removed and each maximal run of whitespace replaced by one space; a node with no source text (one built in a quote) gives its tokens joined by single spaces, and a mixed node is rendered piecewise (`spec/lib/meta.md` §5.6).

**Arguments are unevaluated.** A compile-time function receives every syntax-refined argument (`token`, `expr`, `stmt`, `decl`, `type`, `ident`) as syntax. Nothing is evaluated at the call. A function that needs a value calls the builtin `eval(e)`, which evaluates the expression `e` at compile time under the fuel budget (§3.2) and returns its value. `eval` is an error with a diagnostic when `e` has no compile-time value. A `fn @` may take a `T: type` parameter in order to build syntax that names a type; this is not a generics mechanism. Run-time generics are the generic functions of §9.8, whose value parameters are ordinary run-time parameters (Q99).

**Checking.** Spliced code is type-checked and borrow-checked where it appears. Diagnostics name both the quote and the call site.

Example:

```
fn @foreach(list: expr, block: expr) -> stmt {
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
- `print_i32` stands for any function of the program that takes an `i32` (as in `examples/print.sc`).
- The general loop forms that a macro may generate are those of §8.5.

## 4. Types

### 4.1 Primitive types

| Type | Meaning | Lowers to |
|---|---|---|
| `i8`, `i16`, `i32`, `i64` | two's complement signed integers of 8, 16, 32, and 64 bits | `int8_t`, `int16_t`, `int32_t`, `int64_t` |
| `u8`, `u16`, `u32`, `u64` | unsigned integers of 8, 16, 32, and 64 bits | `uint8_t`, `uint16_t`, `uint32_t`, `uint64_t` |
| `usize`, `isize` | unsigned and signed integers of the target's object-size and pointer-difference width: lengths, indices and sizes (Q69) | `size_t`, `ptrdiff_t` |
| `f32`, `f64` | IEEE 754 binary32 and binary64 | `float`, `double`. The compiler refuses a target whose C implementation does not provide IEEE 754 for these types. |
| `bool` | `true` or `false` | `bool` from `<stdbool.h>` |
| `char` | one Unicode scalar value (below) | `uint32_t` |
| `str(a)` | shared borrow of a byte sequence: a pointer and a length (§4.4) | a C struct `{ const uint8_t *ptr; size_t len; }`, laid out like `slice(a, u8)` (§4.3) |
| `c_char`, `c_int`, `c_long`, ... | the distinct C-ABI integer types (§13.2) | exactly the C type each one names (`char`, `int`, `long`, ...) |
| `void` | no value; used as a return type, as the pointee of `ptr`, and as a generic type argument for an empty payload (`Result(void, E)`, Q126) | `void` |

- Integer arithmetic wraps modulo 2ⁿ for every integer type: the eight fixed-width types of this table, `usize` and `isize`, and the C-ABI integer types of §13.2 (for `usize`, `isize` and the `c_*` types the width `n` is the target's). Signed overflow is not undefined behaviour; in C99 output, signed wrapping arithmetic and arithmetic right shift lower through unsigned C99 operations with two's-complement conversion so C99 signed overflow UB never occurs.
- **`usize` and `isize` (Q69).** `usize` is the type of every length and size in the language: `.len` of arrays, slices and `str` (§4.3, §4.4, §13.1) and the length member of a slice in C. `isize` is the signed counterpart, of the width of C `ptrdiff_t`. They are distinct from every fixed-width type and from each other on every target, so a program type-checks the same way everywhere; mixing them with another integer type needs `as`. Their width is the target's (§14.3); C99 guarantees at least 16 bits (C99 7.18.3). An integer literal takes `usize` or `isize` from context and must fit its C99 minimum range (`usize` 0 to 65535, `isize` -65535 to 65535), so a literal accepted on one target is accepted on all of them; larger values are written with `as` from a fixed-width type, which wraps at the target width. They are also the types used for C `size_t` and `ptrdiff_t` at the foreign boundary (§13.2).
- Division and remainder: a divisor that is provably zero, or `MIN / -1` with provable operands, is a compile error; otherwise a zero divisor traps at run time, and `MIN / -1` traps (Q34).
- **Floating-point evaluation (Q72).** Each `f32` or `f64` operation (`+`, `-`, `*`, `/`, comparison, `as` conversion) is one IEEE 754 operation of its operand type, rounded to nearest, ties to even:
  - The generated C starts each file with `#pragma STDC FP_CONTRACT OFF`, so the C compiler does not fuse a multiply and an add into one rounding.
  - The compiler refuses a target whose `FLT_EVAL_METHOD` is not `0` (for example x87 code that evaluates in extended precision), as it refuses one without IEEE 754. An implementation may offer an option that accepts such a target; its output is outside design rule 5 and the build report says so.
  - SafeC code never changes the floating-point environment: the rounding mode is round to nearest, exception flags are not read, and no trap is enabled (`FENV_ACCESS` stays off). Foreign or `unsafe` code that changes the environment must restore it before returning to SafeC code; otherwise the behaviour is undefined.
  - Integer division by zero traps (above); floating-point division by zero gives the IEEE result (an infinity or NaN) and does not trap.
  - The sign and payload bits of a NaN produced by an operation are unspecified. `as` to an integer type traps on NaN (§4.8).
  - Floats are outside compile-time evaluation (Q46), except that the compiler folds float constant expressions for constants (§3.2, Q119), and laws over floats are not allowed (rules.md F.2 #14); if they are allowed later, they are `by test` only and are evaluated with these target semantics.
- The C integer types `int`, `long`, `short`, `unsigned` and C's `char` are not SafeC types. The SafeC type named `char` is a different type (below). Platform-sized C types are available only as the distinct C-ABI integer types of §13.2: C `char` is `c_char`, C `int` is `c_int`, C `long` is `c_long`, and so on.
- **`char`.** The SafeC `char` is a primitive that holds one Unicode scalar value: a 32-bit unsigned value that is not a surrogate (`0xD800` to `0xDFFF`) and at most `0x10FFFF`. It is not C's `char` and is never used for C `char` at the foreign boundary (use `c_char`, §13.3). It lowers to `uint32_t`, and a `char` value is range-checked where it is created from an integer (`as char` traps when out of range, §4.8). A byte is a `u8`.

### 4.2 Pointers, borrows, and constructors
Types are compile-time values. A type constructor is a compile-time function that returns `type`; the builtin constructors are the ones below. A declaration takes its type from a constructor call and binds one name, as in `myptr: ptr(i32)`. By default a type constructor takes value arguments only through pure `fn` calls. An `fn @` call may appear in its arguments only where `pragma(comptime_type_args)`, written immediately before that constructor's definition, opts it in (§3.1, Q111); the proof report lists each opt-in (rules.md D.2, B.9), and a default build may import a file that opts in.

| Syntax | Meaning |
|---|---|
| `own(T)` | owned pointer. The holder frees it, moves it, or lets it be dropped automatically (§10.2, §10.3). |
| `ref(a, T)` | shared borrow of a `T`. The lifetime `a` may be omitted where inference decides it: `ref(T)`. |
| `mut(a, T)` | exclusive borrow of a `T`. The lifetime may be omitted as for `ref`. |
| `ptr(T)` | raw pointer. It may be declared and passed in safe code. Dereferencing it, or converting it to a checked type, requires `unsafe` (§12). |
| `gc(T)` | garbage-collected pointer, allocated from the GC arena (§11.4). |

- A raw pointer may hold `null`. `null` has type `ptr(T)` for any `T`. `ptr(T)` is `Copy` and has no drop semantics.
- A lifetime is a compile-time parameter declared as `a: lifetime`. It is passed to a constructor as the first argument: `ref(a, T)`.
- A user-defined constructor cannot change ownership, access, or lifetimes, and this holds by construction: ownership, access and lifetimes are properties of the builtin constructors only (`own`, `ref`, `mut`, `ptr`, `gc`, `slice`, `slice_mut`, `str`, `dyn_ref`, `dyn_mut`, `dyn_own`, and `const` below). A user constructor (a `fn @` whose result is `type`, a generic `struct` or `enum`, or a type alias) can only return a type built from those constructors and declared types, and every check sees that expansion; there is no form that declares new borrow, move or drop behaviour except `Drop` (§9.8). A user constructor's body is pure (rules.md G.5.1). Checkers are registered by name, return `verdict` and `diag` values, and may read the program but not change it (§9.9; rules.md G.4.4, FR-20.5).
- **`const(T)` (Q120).** `const` is a type constructor only as the pointee of a raw pointer: `ptr(const(T))`, written `ptr const T`, is a raw pointer through which the program may read but not write, and it lowers to `const T *` (§13.3). `const(T)` has the values and representation of `T`. Writing through a `ptr(const(T))` is an error even inside `unsafe` (E003). `ptr(T) as ptr(const(T))` adds the qualifier and is allowed in safe code; `ptr(const(T)) as ptr(T)` removes it and requires `unsafe`. `const(T)` anywhere else (a binding type, a field, a parameter that is not a raw pointer, the pointee of `own`, `ref`, `mut` or `gc`, a nested `const(const(T))`) is error E315: immutability of bindings is the `const` binding keyword (§6.1), and a shared borrow `ref(_, T)` is already read-only.

**Types as arguments (Q109).** Because types are values, a call argument may be a type, and some argument forms read both as a type and as an expression: `&X` and `^X` (borrow type sugar or a borrow expression), a parenthesised list `(A, B)` (tuple type or tuple expression, §4.3d), a bare name, and a call `name(args)` (a type constructor or a function call). The kind of each argument is fixed by the callee, never guessed by the parser:
- The parser reads every argument as a neutral argument term. After the callee is resolved, each term is elaborated in the kind of the parameter it is bound to: a type for `T: type`, a constant for `const n: T`, a value for a value parameter, and the refined syntax category for a parameter of a `fn @` (§3.5). A bare name or a call is resolved by name lookup in that kind (a type name in type kind, a value or function in value kind).
- Binding arguments to parameters: lifetime parameters are never passed (§9.3). A call to a generic function gives either all of its type and `const` parameters, as the leading arguments, or none of them, in which case they are inferred (`spec/type-inference.md` §2). The compiler decides between the two by the number of arguments; any other count is an error that lists the expected parameters. Builtins and library functions with a type parameter follow the same rule (`box_zeroed(T)`, `gc.zeroed(T)`, `arena.alloc_slice(T, n)` in `spec/memory.md` §1); since `box(expr)` and `box_zeroed(T)` are separate names (Q86), no builtin takes either a type or a value in one position.
- The callee is always known when its arguments are elaborated, because SafeC has no overloading: a function name resolves to one function (§3.1), a method call `x.m(...)` is resolved after `x`'s type is known (§6.7, `spec/type-inference.md` §3), and a call through a function value or closure has value parameters only.
- An argument whose form cannot be read in the required kind is an error that names the expected kind: for example `&x` where `x` is a variable, bound to a `T: type` parameter (did you mean the type of `x`?), or `i32` bound to a value parameter. There is no implicit conversion between a type and a value.

**Prefix sugar.** A single-argument constructor may be written as a prefix to the type that follows it. The prefix is a parse-time rewrite and has the same meaning as the call form.
- The sugar applies to `const` (as a pointee, above), `own`, `ptr`, `gc`, and to `ref` and `mut` without a lifetime. Constructors with several arguments, such as `ref(a, T)`, keep their parentheses.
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
  - **Lengths in run-time code (Q83).** In the type of anything that exists at run time (a local, a parameter, a field, a result, an allocation), `N` must have a compile-time value at each instantiation: a constant expression, a `const n: u64` parameter of a generic (`spec/generics.md` §1), or a pure call on such values. A run-time value parameter of a function may not appear in `N`: SafeC has no variable-length arrays, and every array lowers to a fixed-size C struct (§4.3 lowering). A `[n]T` that depends on a run-time value is an error that suggests a slice `[]T`. Value parameters in `N` are allowed only where nothing is lowered: in propositions, laws, proof defs, and type-level compile-time functions (rules.md G.5).
- Zero-length arrays are allowed: `[0]T` is a type with no elements, and indexing it is an error (Q35). It is not a type with no storage: its C layout is given below (Q68).
- An array owns its elements inline. Its storage lives in the variable or enclosing object that holds it, so an array has no lifetime of its own. Its length is part of its type.
- **Literals (Q164).** The literal form is `[e1, ..., eK]`. Its element type and length come from the expected type (`var a: [10]u32 = [2, 3, 4, ..];`); without one, the element type is inferred from the elements (integer literals default as in §5) and the length is `K`, so `[1, 2, 3]` is `[3]i32`. An empty literal `[]` needs an expected type.
  - A trailing `..`, legal only as the last element, makes the remaining elements zero: `[2, 3, 4, ..]` with expected length 10 is `2, 3, 4` followed by seven zeros, and `[..]` is all zeros. It needs an expected length and a `Zeroable` element type (§6.1, Q52; otherwise E3xx naming the element type). Without `..`, the number of elements must equal the expected length exactly; a shorter or longer list is a compile error (Q44). Declarations without an initializer follow the `Zeroable` rule (§6.1).
  - Multi-dimensional literals nest: `[[1, 2, 3], [4, 5, 6]]` is `[2][3]i32`. Every row must have the same length, and `..` works at each level (`[[1, ..], ..]` with type `[3][4]u32` sets one element and zero-fills the rest; an outer `..` zero-fills whole rows).
  - Lowering: a literal lowers to a C99 initializer list (nested for nested arrays); with `..`, the remaining elements are omitted from the C list, which C zero-initializes. The forms `[N]T{...}` and `[_]T{...}` are not part of the language.
- Assignment copies an array element by element when the element type is copyable. An array whose element type is move-only is move-only and moves as a whole.
- In C99 output an array lowers to a struct that contains the C array, so that the struct can be assigned. The exception is an `[N]T` field (`N >= 1`) of a C-ABI-compatible struct, which lowers to a plain C array member so that the layout matches C (§13.3, Q74). A zero-length array `[0]T` lowers to `typedef struct { uint8_t _dummy; } ...;`, because C99 has neither zero-length arrays nor empty structs. As a variable, a field, an array element or an allocation it therefore occupies one byte, with the size and alignment of that one-member struct on the target (`sizeof` is 1; §14.3), whatever `T` is. The byte is padding: it is never read or written by SafeC code, and `box_zeroed([0]T)` allocates it like any other one-byte object (`calloc(1, 1)`, so a zero-size allocation never occurs). A `[0]T` is not C-ABI compatible: a struct that contains a `[0]T` field, at any depth, cannot be passed to or returned from a foreign function by value, and `[0]T` cannot stand for a C flexible array member (`T f[];`); a foreign struct with a flexible array member is declared through a raw pointer to its fixed part (§13.3, Q68).
- Multi-dimensional arrays have the C meaning: `[3][4]i32` is an array of 3 arrays of 4 `i32`, stored row-major and contiguous. `m[i]` is a row of type `[4]i32` and `m[i][j]` an element, each index bounds-checked. Only the outermost dimension of a slice can be dynamic: `[][4]i32` is a slice of rows.

**Slices.**
- `slice(a, T)` and `slice_mut(a, T)` are the canonical forms; `[]T` is sugar for `slice(_, T)` and `^[]T` is sugar for `slice_mut(_, T)`.
- A slice is a pointer and a runtime length. Its length is data, not part of its type. Its lifetime `a` is the lifetime of the memory it borrows.
- A slice has no literal form. Every slice comes from range indexing of a place, or of an expression that already has a slice type (Q106, Q139):
  - shared range indexing `a[lo..hi]` produces `slice(_, T)`, a shared borrow of the elements `lo` to `hi - 1` of `a`;
  - exclusive range indexing `^a[lo..hi]` produces `slice_mut(_, T)`, an exclusive borrow of those elements, and requires exclusive access to `a` (a `var` array, a `slice_mut`, or a place reached through `mut`).
  - The whole of an array or slice is `a[..]` (shared) or `^a[..]` (exclusive). This is the only array-to-slice conversion; `as` does not convert arrays or slices (§4.8).
- **Range indexing is a borrow form, not an operator on a value (Q106).** In `a[lo..hi]` and `^a[lo..hi]`, `a` is a place (§7.2, borrow-checker.md §10.1) and the range index borrows it directly; no temporary slice is formed and then borrowed. `^` before a range index is part of the exclusive form and is not the prefix operator of §7.1 applied to a slice value, so `^a[5..8]` is never `^(a[5..8])`, the exclusive borrow of a temporary. `&a[lo..hi]` is the same as `a[lo..hi]`; it is not a borrow of a slice. A range index whose base is neither a place nor an expression of type `slice`, `slice_mut` or `str` is an error in run-time code (an array value or a container value returned by a call, say), because the view would borrow a temporary owner that ends with the statement. **Base rule (Q139, amends Q106).** The base of a range index is a place, or an expression whose type is a slice, `slice_mut` or `str`; the result keeps the base's lifetime. A shared view (`slice(a, T)`, `str(a)`, `Copy`) is copied and narrowed; a non-place `slice_mut(a, T)` is consumed (moved); `^e[..]` yields `slice_mut(a, T)` and `e[..]` yields `slice(a, T)`. Bounds checks and traps are those of an ordinary range index. **Library types.** When the base `v` is a place of a library type `T` (not an array, slice or `str`), `v[lo..hi]` means `T.as_slice(&v)[lo..hi]` and `^v[lo..hi]` means `T.as_slice_mut(^v)[lo..hi]`, with the receiver adjustment of §6.7; the loan is on the whole place `v` for the lifetime of the result, and `make_vec()[..]` fails as a borrow of a temporary owner (§7.5). The prelude requirements are `requirement AsSlice(T: type, E: type) { fn as_slice(a: lifetime, self: ref(a, T)) -> slice(a, E); }`, `requirement AsSliceMut(T: type, E: type) where AsSlice(T, E) { fn as_slice_mut(a: lifetime, self: mut(a, T)) -> slice_mut(a, E); }` and `requirement AsStr(T: type) { fn as_str(a: lifetime, self: ref(a, T)) -> str(a); }`; they are not `Index*` requirements, `AsSlice` and `AsSliceMut` are determining on `T` (rules.md H.2), and a type may not satisfy both `AsSlice` and `AsStr` (E506, "range-index view satisfied twice"). `Vec(T)` satisfies `AsSlice` and `AsSliceMut`; `String` satisfies only `AsStr` (bytes through the explicit `s.as_bytes()[lo..hi]`, §4.4); `CString` and `CStr` satisfy `AsSlice(_, u8)` without the NUL. Arrays, slices and `str` keep the built-in rule, and the prelude does not satisfy `AsSlice` for them. In propositions, proof defs and other compile-time code, where slices are values with no storage (§3.2, rules.md C.3), the base may be any expression of array or slice type, as in `holds(is_sorted(sort(xs)[0..N]))` (rules.md B.8). The loans the two forms create are those of `&a` and `^a` on the place `a[*]` (borrow-checker.md §10.4). Range indexing a slice reborrows it: `s[i..j]` on `s: slice_mut(a, T)` is a shared reborrow, `^s[i..j]` an exclusive one (§7.2).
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
- A struct literal is `Name { field: expr, ... }`. A field that is not given is zero-initialized (Q29), which requires the field's type to be `Zeroable` (§6.1, Q52). Omitting a field whose type is not `Zeroable` (an `own(T)`, a borrow, a `gc(T)`, a function value, or an aggregate that contains one) is a compile error (E301, Q38).
- **Struct literals in condition position (Q103).** In a *condition position* (§8.3), a `{` never continues the expression as a struct literal; it opens the statement's block. This holds for every head form: a plain name (`Point {`), a qualified name (`geo.Point {`), and a generic type applied to arguments (`Pair(i32, i32) {`, which in a condition is the call `Pair(i32, i32)` followed by the block). A struct literal is written there in parentheses: `if p == (Point { x: 1, y: 2 }) { ... }`. Without parentheses the parse follows the rule and the program is then type-checked as parsed, so a misplaced literal shows up as a type or syntax error at the `{`, and the diagnostic (E105) suggests the parentheses. Parentheses, brackets, and the argument list of a call or index reset the rule: `if contains(&set, Point { x: 1, y: 2 }) { ... }` needs no extra parentheses.
- A borrow of a field, such as `chunk.data[0..n]`, has the lifetime of the borrow through which the field is reached (Q30). If the struct is reached through `ref(a, T)`, the field borrow carries `a`.
- A struct has no lifetime of its own. Its fields have the lifetimes of their types.
- In C99 output a struct lowers to a C `struct` with the same field names and order. An array field lowers as described in §4.3. A struct with no fields (`struct S {}`) has no empty-struct form in C99, so it lowers like `[0]T` (§4.3, Q68) to a one-member struct `typedef struct { uint8_t _dummy; } ...;`: it occupies one byte of padding, `sizeof` is 1, and it is not C-ABI compatible (Q146).

### 4.3b Enumerations and tagged unions
An `enum` declares a type with named variants. A variant may carry a tuple payload.

```
enum Color { Red, Green, Blue }
enum Shape { Circle(f32), Rect(f32, f32), Empty }
```

- A variant without a payload is written by name alone. A variant with a payload lists the payload types in parentheses.
- Construction: `Shape.Circle(1.0)`, `Shape.Rect(2.0, 3.0)`, `Shape.Empty`. The arguments have the payload types.
- **Plain enums.** An enum whose variants have no payload keeps its integer meaning: its variants are numbered from 0 in declaration order. There is no implicit conversion to an integer (§4.8). `as` converts a value to its number explicitly, as in `c as u8`. The reverse is checked: every plain enum `E` has a compiler-provided associated function `E.from_int(n: I) -> Option(E)` for any integer type `I`, giving `Some` of the variant whose number equals `n` and `None` otherwise (Q127). It is pure and usable in propositions and compile-time code.
- **Storage.** A value is a tag and a union of the payloads. The tag is a `u8` when the enum has at most 256 variants, otherwise a `u16`, or a `u32` when it needs more than a `u16` holds. There is no niche optimisation. Layout follows the C struct rules of §4.3a, and sizes and alignments are implementation-defined (§14.3).
- **Matching.** A `match` (§8.4) lists variants with the payload bound to names:

  ```
  match s {
      Shape.Circle(r) => { ... }
      Shape.Rect(w, h) => { ... }
      Shape.Empty => { ... }
  }
  ```

  - Payload binding mode follows the scrutinee: matching a copyable payload copies it; matching an owned enum by value (`match s`) moves non-copyable payloads (owners, exclusive views; §9.8) out and consumes `s`; matching a borrow (`match &s` or `match ^s`) binds payloads as `ref(_, T)` or `mut(_, T)`.
  - A `default` arm is required only when the arms do not exhaust every variant of the enum (§8.4). When every variant is listed, `default` is omitted (writing a redundant `default` emits a warning).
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

  Initialization follows §6.1: a declaration with no initializer is zeroed (the first variant with a zero payload), which is allowed only when the enum is `Zeroable` (Q52).

### 4.3c Prelude `Option` and `Result`
The prelude declares two generic enums (Q78):

```
enum Option(T: type) { None, Some(T) }
enum Result(T: type, E: type) { Ok(T), Err(E) }
```

- They are ordinary enums of §4.3b with the generic parameters of `spec/generics.md` §1. Construction, matching, storage and lowering follow §4.3b.
- **Unqualified variants.** The four prelude variants `None`, `Some`, `Ok` and `Err` are in scope unqualified everywhere, in expressions and patterns: `Some(x)`, `None`, `Ok(v)`, `Err(e)`. The qualified forms `Option.Some(x)` and `Result.Err(e)` are also accepted. Variants of every other enum are always qualified (§4.3b). A user item may not declare a name `None`, `Some`, `Ok` or `Err`; doing so is an error.
- **Copy, Zeroable, Drop, Send, Sync.** `Option(T)` and `Result(T, E)` are `Copy` when their payload types are (§9.8), need a drop when a payload type does, and are `Send`/`Sync` when their payload types are (`spec/concurrency.md` §3). `Option(T)` is `Zeroable` for every `T`: its first variant `None` has no payload, so the all-zero value is `None` (Q52). `Result(T, E)` is `Zeroable` only when `T` is (the zero value is `Ok` of zero `T`).
- `T or E` is type sugar for `Result(T, E)`, and `?` and `expr or fallback` work on both types (`spec/errors.md` §2). `?` converts error types through the prelude requirement `ErrFrom(E, F)` (`spec/errors.md` §2.2, Q126).
- `take` and `replace` (§13.1) move a value out of a place without leaving a hole.
- **Prelude methods.** `o.ok_or(e: E) -> Result(T, E)` turns `Some(x)` into `Ok(x)` and `None` into `Err(e)`; `r.ok() -> Option(T)` drops the error. They are the only conversions between the two types; neither `?` nor `or` converts one into the other (`spec/errors.md` §2.2, Q126).
- **`void` payloads (Q126).** `void` may be a generic type argument. A variant, struct field or tuple element whose type is `void` after substitution has no value and no storage: it is constructed with empty parentheses (`Ok()`), matched with `Ok()` or `Ok(_)` (which binds nothing), and omitted from the C struct (an aggregate whose members are all omitted lowers like `[0]T`, §4.3). `void` stays invalid as the type of a binding, parameter, array or slice element, or as the pointee of `own`, `ref`, `mut` or `gc` (E319). `void` is `Copy`, `Zeroable`, `Send` and `Sync`. `r?` on `Result(void, E)` is an expression of type `void`, usable only as a statement.

### 4.3d Tuples
A tuple is an anonymous aggregate of two or more values with positional fields (Q108).

- **Type.** `(A, B, ...)` with at least two element types is a tuple type. A parenthesised list of types followed by `->` is a function type (§4.6), never a tuple: `(A, B) -> R` is a function type and `(A, B)` alone is a tuple type. `(T)` with one type is `T` in parentheses, and `()` is not a type; there are no 1-tuples and no unit tuple (`void` is the empty result type, §4.1).
- **Expression.** `(e1, e2, ...)` with at least two elements builds a tuple, evaluating the elements left to right (§7.5). `(e)` is `e` in parentheses. A parenthesised group followed by `use`, `->` or `=>` is a closure parameter list (§7.6), never a tuple.
- **Fields.** The fields are read as `t.0`, `t.1`, ... (a field index is a decimal integer literal below the arity); the same place rules as struct fields apply (§4.3a, §10.1). A tuple is `Copy`, `Zeroable`, `Send` or `Sync` when every element type is, and needs a drop when any element type does, dropping elements in reverse order (§9.8, §10.3).
- **Destructuring.** `const (a, b) = e;` and `var (a, b) = e;` bind each element to a new name (§6.1); `_` skips an element. A tuple pattern `(p1, p2, ...)` matches in `match` (§8.4, `spec/control-flow.md` §2). Destructuring an owned tuple moves its non-`Copy` elements into the new bindings and consumes the tuple; elements bound to `_` are dropped at that point.
- **Equality.** Tuple types are equal when they have the same arity and equal element types (§4.8). There are no conversions between tuples and structs.
- **Lowering.** A tuple type lowers to a C struct with members `_0`, `_1`, ..., one generated struct per distinct tuple type, named by the C name scheme of §6.8.

### 4.4 Strings
- `str(a)` is a builtin type: a shared borrow of a sequence of bytes, held as a pointer and a length. It is the canonical form; `str` written alone is sugar for `str(_)`, with the lifetime elided and inferred as for `ref(_, T)` (§4.2). A `str(a)` has the same borrow rules as `slice(a, u8)` (§10.4): it is a shared view, it never owns, and it may not outlive the memory it borrows (Q56).
- The lifetime `static` names storage that lives for the whole program. A string literal has type `str(static)` and static storage (§10.9). `str(static)` is accepted wherever `str(a)` is expected, for any `a`.
- The length is read in constant time and is never found by scanning for a terminator.
- **Lowering.** A `str(a)` lowers to the C struct `{ const uint8_t *ptr; size_t len; }`, with the layout of `slice(a, u8)` (§4.3); `.len` reads `len`. A string literal lowers to a static `const uint8_t` array holding its bytes followed by one NUL byte, and the `str` points at the bytes with `len` excluding the NUL; the NUL is not part of the `str` and code may not rely on it, except that a C-string conversion of a literal may use it (§4.4 last bullet).
- `==` is not defined on `str`; comparing contents is a library function (Q35).
- A `str(a)` is a sequence of bytes. `s.len` returns its byte length (`usize`), `s[i]` returns the `u8` byte at `i` (bounds-checked), `s[lo..hi]` returns a sub-string of type `str(a)` with the same lifetime (bounds-checked), `for b in s` iterates over its `u8` bytes (§8.5), and `raw_ptr(s)` returns `ptr(u8)` (§13.1). The language does not check that the bytes are UTF-8; decoding into `char` is explicit (§4.1).
- A `str(a)` that is not a literal is made only from a borrow whose lifetime is `a`: from a `[]u8` view `slice(a, u8)` by a library conversion (`std/utf8`, which may check UTF-8), or from owned or GC-backed text through a borrow of its owner. A function that returns a `str` other than `str(static)` ties it to its source like any borrow result, by name or by elision (§9.3, E010).
- Conversion to and from C `char*` (NUL-terminated) is explicit, through the `std/str` types of `spec/memory.md` §4a (Q129): owned text is `String`; `CString` owns NUL-terminated bytes and `CString.as_ptr` lends a `ptr const c_char` tied to a borrow of it; `CStr.from_lit` converts a literal without allocation; `CStr.from_ptr` reads a C string as `CStr(a)`/`str(a)`. Making a `str(a)` from a raw pointer is a conversion from a raw pointer to a borrow and requires `unsafe` (§12.3); the program then asserts the lifetime `a`.

### 4.5 Growable arrays and hashtables
- A growable array holds elements, a length, and a capacity. It is the library generic `Vec(T)` of `std/vec` (`spec/modules-and-tooling.md` §2; Q15). The language requires that its storage comes from a named allocator (§11.1), that indexing with `x[i]` works as in §7.1, and that `for` over it uses the iterator protocol of §8.5.
- A hashtable maps keys to values. It is the library generic `Map(K, V)` of `std/map` (Q15, Q16: a typed table; the dynamic key-value object is `Dyn`, `spec/dyn.md`). The language requires that its storage comes from a named allocator (§11.1) and that indexing with `m[k]` and `m[k] = e` work as in §7.1. Its iteration order and hash function are open (Q17, Annex B).
- Both take their storage from a named allocation mechanism (§11.1).

### 4.6 Function types and function values
- A function type is `(A, B) -> R`, and `->` is right-associative. Function types are first-class: they can be stored, passed, and returned. A parenthesised type list is a function type only when `->` follows it; otherwise it is a tuple type (§4.3d).
- A **function value** is any callable value of a function type.
- A **function literal** is the syntax `(params) => body`. It does not imply that it captures anything.
- A **closure** is a function literal that captures at least one variable of the function it appears in (§9.5). Its storage and lifetime are explicit: a non-escaping stack closure has type `ref(a, (A) -> R)` (sugar `&((A) -> R)`) or `mut(a, (A) -> R)` (sugar `^((A) -> R)`), and an escaping closure has type `own((A) -> R)` or `gc((A) -> R)` (§9.5, §11.5).
- **Closure types (Q123).** A constructor applied to a function type is always a closure type, never a pointer to a function-pointer variable: `ref(a, (A) -> R)` and `mut(a, (A) -> R)` are stack closures and `own((A) -> R)` and `gc((A) -> R)` heap closures, with the representations of §9.5. Borrowing a variable `f` that holds a plain function pointer, `&f` or `^f`, yields a closure of the matching kind whose environment pointer is null and whose function pointer is `f`'s value; calling it calls `f`. There is therefore no type for "a borrow of a function pointer"; a function pointer is `Copy` and is passed by value. Closure types take part in region subsumption as `ref`/`mut` do, contravariant in the parameter types and covariant in the result and in the captured region `a` (`spec/borrow-checker.md` §10.6).
- An **anonymous function** is a function literal that captures nothing. It is a function value, not a closure. An anonymous function has no environment: it lowers to a plain C function pointer, and calling it costs the same as calling a plain C function. Passing a capturing literal where a plain function pointer is expected is error E016 (§4.8).
- A **function pointer** is a plain C function pointer of a function type, with no environment.
- A **named function** is declared with `const name = ...` or `fn name(...)` (§6.3). It captures nothing.

### 4.7 Qualifiers
- `const` marks a binding or value that cannot be written through (deep immutability for owned values): a `const` binding of type `own(T)` cannot be mutated through or exclusively borrowed with `^c`; mutating the pointee requires a `var` binding. A `const` borrow cannot be written through.
- `volatile` is not a qualifier in SafeC. Hardware access uses the `unsafe` builtins `volatile_read(p)` and `volatile_write(p, v)` (§12.3, §13.1, `spec/memory.md` §3); no other volatile form is planned.

### 4.8 Equivalence and conversion
- Two types are equal when they have the same type constructor (or, for a primitive or a declared type, the same name) and their term arguments are equal (rules.md G.5.2). Term arguments are compared by normal form, structurally and up to renaming of bound variables (rules.md C.3). A type that contains a call is normalised first, using the facts in scope. If the call stays neutral, the type is compared by its written form: two neutral types are equal only when their written forms are identical, and otherwise the comparison is an error that asks for a fact (rules.md G.5.3). A comparison that needs a term with no normal form (a trap, or running out of fuel) is reported as "type not comparable", not as a mismatch (rules.md G.5.4). There are no implicit conversions, and there is no subtyping except region subsumption: a type that names a longer lifetime is accepted where the same type with a shorter lifetime is expected, as the variance rules of `spec/borrow-checker.md` §10.6 allow (`str(static)` for `str(a)`, `ref(a, T)` for `ref(b, T)` when `a` outlives `b`). Two different type constructors are never related (Q76).
- There are no implicit conversions between numeric types. A numeric conversion is written with `as`, as in `x as u8`. The value conversions `as` performs are exactly these (Q83); any other `as` between value types is an error:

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
  | plain enum (§4.3b) | integer type | the variant's number; an error at compile time when the target type cannot hold every variant's number |
  | integer type | plain enum | error: there is no checked conversion in `as`; write a `match` or call the compiler-provided `E.from_int(n)` (§4.3b), which returns `Option(E)` |
  | payload enum, struct, array, slice, `str` | anything | error; an array or slice is viewed as a slice with `a[..]` or `^a[..]` (§4.3, Q106) |

  Lowering: where C99 leaves a conversion implementation-defined or undefined (an unsigned value to a narrower signed type, C99 6.3.1.3p3; a `double` outside `float`'s range, 6.3.1.5p2; a float outside an integer type's range, 6.3.1.4p1), the generated code tests the value first and produces the result in this table through operations C99 defines, so no conversion in safe code reaches C99 undefined or implementation-defined behaviour.

- Conversion between a raw pointer and an owned or borrowed type, between distinct raw pointer types (`ptr(T) as ptr(U)`), or between a raw pointer and an integer (`ptr(T) as u64` / `u64 as ptr(T)`) requires `unsafe` (§12.3).
- Conversion from `gc(T)` to `own(T)` requires `unsafe`.
- A capture-free function value is accepted where a C function pointer of the same signature is expected, with no conversion written. This includes arguments of C callback parameters and of foreign functions. Elsewhere the conversion is written with `as`, as in `f as (i32) -> i32`.
- A closure is not accepted where a function pointer is expected. Passing one is error E016. A function pointer does not convert to a closure.

## 5. Literals

- **Integer literals:** `42`, `0xFF`, `0o17`, `0b1010`. Underscores may separate digits. Without a type from context, an integer literal is `i32`. A literal written with a leading `0` and no base letter is decimal (`010` is ten); octal is always written `0o`.
  - **Range (Q83).** After inference (including the default `i32`), the literal's value must be representable in its type: `0xFFFF_FFFF` as an `i32` and `300` as a `u8` are errors, not wrapped. Write the value in a type that holds it (`const m: u32 = 0xFFFF_FFFF;`) and convert explicitly with `as` (§4.8). A literal preceded by unary `-` is checked as the negative value, so `-128` fits `i8`. For `usize`, `isize` and the `c_*` types the check uses the C99 minimum range of the type (§13.2).
- **Floating literals:** `1.5`, `1e9`, `2.5e-3`. Without a type from context, a floating literal is `f64`. Write `f32` explicitly where single precision is wanted, for example `const x: f32 = 0.1;`.
- **Boolean literals:** `true` and `false`.
- **Null:** `null`, the null raw pointer (§4.2).
- **String literals:** `"text"`, of type `str(static)` (§4.4). Escapes are `\n`, `\t`, `\r`, `\0`, `\\`, `\"`, and `\xHH`.
- **Character literals:** `'a'`, `'é'`, `'\u{1F600}'` have type `char`. Escapes are those of string literals, plus `\u{HEX}`. A character literal that is not one scalar value is an error.
- **Duration literals (Q112):** an integer literal written in decimal, with no `_` after its last digit, followed with no space by one of the suffixes `ms`, `s`, `m`, `h` is one token, a duration of type `u64` in milliseconds: `250ms` is 250, `5s` is 5000, `2m` is 120000, `1h` is 3600000. The value after scaling must fit `u64`, else it is an error. A hex, octal or binary literal, or a floating literal, takes no duration suffix (`0x10s` and `1.5s` are errors). Duration literals are used by `scope timeout(d)` and the library calls of `spec/concurrency.md` (`sleep`, `select` timeouts); elsewhere a duration is an ordinary `u64`.
- **Letters after a number.** Apart from the duration suffixes above and the exponent of a floating literal (`1e9`), an identifier character directly after a numeric literal is an error (`10u8`, `5sec`, `3x`); SafeC has no integer suffixes, and a literal takes its type from context (§4.8, type-inference.md §4). A space or an operator must separate a literal from a following name.
- **Raw string literals (Q141):** `r"..."`, and `r#"..."#` with any number `n >= 1` of `#` on each side (`r##"..."##`, and so on), have type `str(static)` like any string literal. The body is verbatim: no escape is processed, a `\` is an ordinary byte, and the literal may span lines, with each line end normalised to `\n`. A raw string ends at the first `"` followed by `n` `#` characters (for `r"..."`, at the first `"`), so `r#"say "hi""#` holds `say "hi"`. The body is the source bytes verbatim, subject only to the source-file encoding rule of §1.1; no other check is made on it, and a NUL is allowed as in ordinary literals (a `str` has no UTF-8 invariant, §4.4, Q14). The lexer starts a raw string where an `r` is immediately followed by `"` or `#`; otherwise `r` begins an identifier. A raw string that is not closed before the end of the file is E115.

## 6. Declarations

### 6.1 Variables
- `const x: T = e;` declares an immutable binding of type `T` with value `e`.
- `const x = e;` declares an immutable binding whose type is that of `e`.
- `var x: T = e;` declares a mutable binding. `var x = e;` and `const x = e;` infer the type bidirectionally from `e` and subsequent uses (`spec/type-inference.md`). Private `fn` declarations may also omit parameter and return types, and any non-`pub` type may contain holes `_` that are inferred (`x: ref(_)`). An omitted or hole-only parameter or return type is inferred only to a plain value type: ownership and access modes (`own`, `ref`, `mut`, slices, `str`, `ptr`, `gc`, trait objects, function types) are never inferred and must be written (`spec/type-inference.md` §2, Q100).
- `const (a, b) = e;` and `var (a, b) = e;` destructure a tuple (§4.3d) into new bindings, with an optional type on the whole pattern: `const (q, r): (u64, u64) = divmod(17, 5);`. `_` in a position binds nothing. Each name follows the rules of §6.2.
- The `const` and `var` keywords follow Zig's bindings (research-docs/zig.md, Variables).
- Immutability of a `const` binding is a rule of the language, checked before lowering. The C output may omit the C `const` qualifier, so a `const` binding is not guaranteed to be a C `const` object in the generated code.
- A declaration without an initializer gives zero initialization: `var x: T;` is zero of `T`, as struct fields are (Q29). It is allowed only when `T` is `Zeroable` (below); for any other `T` the declaration must be given an initial value, and omitting it is error E301. Reading an uninitialised value does not exist. A `const` must have an initializer; `const x: T;` is an error.
- **`Zeroable(T)`** (Q52) is a prelude requirement with no operations, like `Copy` (§9.8). It holds exactly for the types whose all-zero bit pattern is a valid value, and the compiler satisfies it for those types only; user code may not write `satisfy Zeroable`. The `Zeroable` types are:
  - the integer types, `f32`, `f64`, `bool`, and `char` (zero is `false`, `0`, `0.0`, and U+0000);
  - `ptr(T)` (zero is `null`), and `slice(a, T)`, `slice_mut(a, T)` and `str` (zero is the empty view: a null pointer and length 0, which is never dereferenced);
  - a plain enum that has at least one variant (zero is its first variant);
  - an array `[N]T` whose element type is `Zeroable`, and a struct or tuple whose fields are all `Zeroable`;
  - an enum with payloads whose first variant has no payload or a payload of `Zeroable` types (zero is the first variant, with a zero payload).

  `own(T)`, `ref(a, T)`, `mut(a, T)`, `gc(T)`, function values and closures (§4.6), trait objects (`spec/generics.md` §5), types that satisfy `Drop` (§9.8), and every type that contains one of them outside a payload-enum variant other than the first are not `Zeroable`, because their zero value would be a null owner, borrow or callee, or a value whose `drop` would run on state the program never made. In a generic body, zero initialization of an abstract `T` needs the constraint `Zeroable(T)` (§9.8). Zero initialization is required in exactly these places, each of which is a type error when the type is not `Zeroable`: a declaration without an initializer (local or top-level, §6.4), a field omitted from a struct literal (§4.3a), an element omitted from an array literal (§4.3), and `box_zeroed(T)` (§11.2, Q86).

### 6.2 Scope
- A name is visible from its declaration to the end of its block.
- A name may not be declared twice in the same block.
- A name declared in one branch of a conditional is not visible after it.
- A name may not shadow a name of an enclosing block; declaring one is an error.
- **Names in one namespace (Q128).** Local bindings, parameters, top-level items, type names, module qualifiers from `use name = include(...)` and `use name = cinclude(...)`, and prelude names share one namespace per scope. A module qualifier is a top-level name of its unit: declaring a local, parameter or item with the same name is the shadowing or duplicate-declaration error above (E200 range, §15.2), so an alias can never be hidden by a local.
- **Resolving `a.b` (Q128).** In `a.b` and `a.b(args)`, the name `a` is resolved first, by the ordinary scope rules, and its kind decides the meaning: a value (local, parameter, `const`, global) gives a field access, or a method call by §6.7 when no field `b` exists; a module qualifier gives the `pub` item `b` of that module; a type name gives the method, associated function or enum variant `b` of that type (`Circle.area(&c)`, `Shape.Circle(r)`, `Dyn.from(...)`). Because the namespace is shared, at most one of these applies, and there is no fallback from one kind to another. When `a` is itself a path (`io.json.parse`), the rule applies left to right.

### 6.3 Functions
- A function literal has the form `(params) [-> R] => body`, where the body is an expression or a block `{ statements }`. The optional result type `-> R` comes before `=>`.
- A named function has one of two forms:
  - `const name = (params) -> R => { ... };`
  - `fn name(params) -> R { ... }`
- In both forms the return type follows `->`. A function with no value returns `void`, written `-> void`.
- Both forms declare the same kind of function and may be used interchangeably.
- Closure literals use only the `=>` form. They are not named with `fn`.
- Parameters are immutable unless declared `var`.
- **No overloading.** A name denotes at most one function in a scope (§6.2), and a type declares at most one method of a given name (§6.7). A call is never resolved by its argument types. A function that accepts several argument types is a generic function constrained by a requirement (`fn f(T: type, x: T) where R(T)`, `spec/generics.md` §1), and the call is dispatched through the unique satisfaction of `R` (rules.md H.4). Two declarations of one name in a scope are an error, even with different signatures (Q84).

### 6.4 Constants and globals
At the top level of a unit:
- `const NAME: T = e;` declares a compile-time constant. Its initializer must be a compile-time constant expression (or a function literal, §6.3); runtime-computed top-level `const` initializers are an error. A float constant expression (§3.2, Q119) is a constant expression for this rule, so `const PI: f64 = 3.141592653589793;` and `const HALF: f32 = 1.0 / 2.0;` are allowed.
- `var NAME: T = e;` or `var NAME: T;` declares a mutable static-storage global. Its initializer, if given, must be a compile-time constant expression; if omitted, it is zero-initialized (§6.1), which requires `T` to be `Zeroable` (Q52). **Static globals are never dropped (Q143).** No drop runs for a top-level `var` or `const`, at exit or otherwise; values stored in or reachable from one live until the process ends. Its type may need a drop and may contain `own(T)`. The initializer is still a compile-time constant and allocation is never constant, so a global holds an owner only after code stores one through interior mutability or, for a `var`, by assignment; an overwriting assignment to a `var` global drops the old value (§10.3). `Mutex` and `RwLock` globals are never destroyed (`spec/concurrency.md` §5.6). So `const CACHE: Mutex(Option(own(Table))) = Mutex.new(None);` is legal. Top-level `var` globals lower directly to C99 static-storage variables with no pre-`main` runtime initialization.
- **Lowering of top-level `const` (Q155).** A top-level `const` lowers to a C `static const` object, except that a `const` whose type contains an interior-mutability type (§7.2) lowers to a non-const C static, never read-only memory. A `var` global is never `const`-qualified.
- **Access to a `var` global is unsafe.** Reading, writing, or borrowing (`&G`, `^G`) a top-level `var` is allowed only inside an `unsafe` block (§12.3); elsewhere it is error E401. The borrow checker is per function (§10), so it cannot see a loan on a global held by a caller, and tasks (§10.11) may run any function concurrently; the `unsafe` block is where the programmer takes responsibility for exclusivity and data races.
- **Safe shared state.** A top-level `const` is visible to every function and every task, so its type must satisfy `Sync` (`spec/concurrency.md` §3); a `const` whose type is not `Sync` is an error. Safe code reads it, or forms `&G` (a `ref` with static lifetime), and never writes it (E003). Mutable shared state that safe code may touch is a top-level `const` of a `Sync` type with interior mutability, such as `Atomic(T)` or `Mutex(T)` (`spec/concurrency.md` §5), which mutates through its `ref` methods. Its constructor is a constant constructor (`Atomic.new`, `Mutex.new`, `RwLock.new`, `spec/concurrency.md` §5.6), and its C object is emitted without the C `const` qualifier (§6.1).
- A `const` in a block is an immutable local binding (§6.1), and its initializer may be any expression of the right type.

### 6.5 Type declarations
`struct` declarations are described in §4.3a. `enum` declarations, plain and with payloads (tagged unions), are described in §4.3b. Enumerations take part in `match` (§8.4). Generic structs and enums, and struct and enum lifetime parameters, are in `spec/generics.md` §1 and §2. A type alias `type Name = T;` is transparent, and an untagged C-style `union` lowers to a C `union` whose fields are read only inside `unsafe`; both are specified in `spec/generics.md` §3.

### 6.6 Visibility
- A top-level item is private to its unit (its file, §2.1) by default. The keyword `pub` makes it visible to units that import it. `pub` applies to functions, methods, constants, structs, and enums.
- A private item is invisible in other units, so two units may each define a private item with the same name and different signatures. This is the `static` function of C.
- A struct is visible in another unit only when it is `pub`, as functions are. A `pub` struct is visible to every unit that imports its unit (§2.1). Struct fields are private to the defining unit by default; marking a field `pub field: Type` makes it accessible from other units. A struct literal `Name { ... }` outside the declaring unit is allowed only when every field of the struct is `pub`; if any field is private, the literal is error E204 even when the private field is omitted, so another unit can never create a value whose private fields hold zero or chosen values. Such a struct is created through a `pub` function of its unit. Destructuring a struct pattern outside the unit follows the same rule for the fields it names, and `..` may skip private fields.
- A method (§6.7) is private by default and is `pub` only when marked. A method is declared in the unit that declares its type, and two declarations of the same method for one type are an error (§6.7).
- The C name of every item, including methods, is the mangled name of §6.8, which includes the declaring unit, the type and the method name, so a method never shares a C name with a function or with a method of another type. Only `pub` items have external linkage; a private item never clashes at link time.
- `static` and `extern` are not used for visibility; `pub` is the only visibility keyword (§1.4).

### 6.7 Methods
A method is a function declared with a type name before its name. The receiver is an explicit first parameter named `self`, with an explicit type.

**Associated functions of builtin type constructors (Q166).** A builtin type constructor may have associated functions, declared in the prelude as intrinsic declarations: today only `gc`, with `gc.new(v)`, `gc.zeroed(T)`, `gc.try_new(v)` and `gc.from_box(p)` (§11.4, §13.1). `gc.name` resolves through the type constructor (Q128: a type gives an associated function), so it never names a module; user code cannot add associated functions to a builtin constructor.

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
- A method is declared in the unit that declares its type. A primitive type takes methods only in the prelude, and a foreign C type needs a SafeC `struct` wrapper first (rules.md G.4.0, H.3). Two declarations of the same method for one type are an error in any case (rules.md H.2).
- A method name must differ from every field name of its struct. A clash is an error at the method declaration, naming the field.
- A type that satisfies `Deref` (§7.2, Q155) may not declare a method with a `self` receiver; it is error E321 at the method declaration. Its operations are qualified associated functions, so `a.b` never has to choose between a method of the type and a method of its target.
- Method-call syntax: `c.m(args)` is sugar for the qualified call `C.m(adj(c), args)` to `fn C.m` in the unit that declares `C` (requiring `pub` outside that unit, §6.6); dispatch is static. Run-time dispatch is through the trait objects `dyn_ref`, `dyn_mut` and `dyn_own` of `spec/generics.md` §5 (rules.md H.5, H.6). `Circle.area(&c)` is the same call written out. Receiver adjustment `adj(c)` depends on the declared `self` mode and `c`'s static type:
  - `self: T`: `const T` or `var T` copies if `Copy` else moves; `own(T)` (`const` or `var`) moves the `T` out of the allocation and frees it, as `unbox(c)` does (§13.1), so `c` is `Moved` afterwards; `ref(T)` and `mut(T)` copy `*c` when `T` is `Copy` and are otherwise errors (a move out of a borrow, Q37); `gc(T)` copies `*c` when `T` is `Copy` and is otherwise an error (E001).
  - `self: ref(T)`: `const T`/`var T` forms `&c`; `ref(T)` passes `c`; `mut(T)` reborrows as `ref(T)` (§7.2); `own(T)` and `gc(T)` deref-borrow `&*c` (§7.2).
  - `self: own(T)`: `var own(T)` or `const own(T)` moves `c`; every other form is an error (a method that consumes an allocation must be given one).
  - Any receiver form not listed for a mode is an error that names the declared mode and the form the call would need.
  - `self: mut(T)`: `var T` forms `^c`; `mut(T)` reborrows as `mut(T)` (§7.2); `var own(T)` deref-borrows `^*c` (§7.2); `const T`, `const own(T)` (deep `const`), `ref(T)`, and `gc(T)` (E001) are errors.
- Calling `x.m()` where `x` has an abstract type parameter `T` is an error: only operations listed in `T`'s requirements are in scope (rules.md H.5).

### 6.8 C names
The C99 output names every entity it emits by the rules below. The names are fixed so that generated code never collides with itself, with C keywords, or with the C library, and so that a C name can be mapped back to the SafeC entity (`safec --demangle`).

- **Exact names.** These keep their name unchanged in C:
  - foreign functions and foreign types (§13.3), and everything a `cinclude`d header declares;
  - the entry point `main` (§2.3);
  - a function declared `pub extern "C" fn name(params) -> R { ... }`, which defines a SafeC function under the exact C name `name` so that C code can call it. Its parameter and result types must be C-ABI compatible (§13.3); it is not a method, not generic, and not a closure. `name` must not be a C99 keyword or reserved identifier (C99 7.1.3) and must not begin with `sc_`; otherwise it is error E402.
- **Mangled names.** Every other function, method, top-level `const` or `var`, struct, enum, union, generic instantiation, and generated helper type (slice structs, payload structs, closure environments, tuples) has the C name `sc_` followed by its encoded path:
  - the path is a sequence of components, each a one-letter kind tag followed by the identifier's length in decimal and the identifier: `U` for each component of the declaring unit's path (the canonical path of the source file that declares the item, relative to its search root, with `/` and `.` as component breaks and `-` written as `_2d`), `F` for a function or `const`/`var` name, `T` for a type name, `M` for a method name, `H` for a generated helper kind;
  - a generic instantiation appends `G`, then the encoding of each compile-time argument (a type by its own path without the `sc_` prefix, a primitive as `P` plus its length and name, a constant as `C` plus its decimal digits, with `n` for a minus sign), then `E`;
  - for example, `pub fn Circle.area` declared in `geom/shapes.sc` is `sc_U4geomU6shapesU2scT6CircleM4area`, and a function `int` in `main.sc` is `sc_U4mainU2scF3int`.
  The encoding is reversible because every identifier is preceded by its length, and a mangled name never equals a C99 keyword, a reserved identifier, or a name the C library declares. C names of the form `sc_` followed by an upper-case letter are reserved for mangled names; libsafec's own C names use `sc_` followed by a lower-case letter.
- **Locals, parameters, labels, and fields.** A local variable, parameter, label, or field of a SafeC-declared struct, enum payload, or union keeps its name in C unless the name is a C99 keyword, a C99 reserved identifier, begins with `sc_`, or is defined as a macro or file-scope name by a header that the output includes (§13.3). Such a name is emitted as `sc_X` followed by the name, for example `int` becomes `sc_Xint` and `errno` becomes `sc_Xerrno`.
- **Linkage of instantiations and helpers (Q71).** A generic instantiation (`spec/generics.md` §1) or an inferred private polymorphic function (`spec/type-inference.md` §5) is emitted as a `static` function in every C translation unit that uses it, even when the generic is `pub`; generic type instantiations and generated helper types are emitted as type definitions in every unit that uses them, with identical mangled tags and members. Only non-generic `pub` items have external linkage. Whether function pointers to the same instantiation taken in different units compare equal is unspecified (§7.1).
- The names shown in lowering examples in this document (`slice_u8`, `Shape_Circle`, `Shape_Rect`) are illustrative; the emitted names follow this section.
- Diagnostics, `#line` directives and the proof report name entities by their SafeC names. `safec --demangle` maps a mangled C name, for example from a debugger or linker message, back to its SafeC name.

## 7. Expressions

### 7.1 Operators
Operators are listed from the highest precedence to the lowest. This table is the complete precedence of SafeC expressions (Q104). Binary operators are left-associative unless the table says otherwise.

| Level | Operators | Associativity | Notes |
|---|---|---|---|
| 1 | `f(x)`, `a[i]`, `a[lo..hi]`, `x.f`, `T{...}`, `e?` | postfix | `?` propagates an `Err` or `None` (`spec/errors.md` §2.2); `a?.f` and `f(x)?` group as written; a range index is postfix, so `a[0..n].len` needs no parentheses (Q134) |
| 2 | `-x`, `!b`, `~x`, `&x`, `^x`, `*p` | prefix | `&x` shared borrow, `^x` exclusive borrow; `&a[lo..hi]` and `^a[lo..hi]` borrow the place `a` as a shared or exclusive slice (§4.3), never a temporary slice (Q106, Q134) |
| 3 | `x as T` | left | conversion; it applies to a prefix expression, so `-x as T` is `(-x) as T` and `&x as dyn_ref(a, R)` is `(&x) as dyn_ref(a, R)` (Q134, `spec/grammar.md` §2.8) |
| 4 | `*`, `/`, `%` | left | integer division truncates toward zero |
| 5 | `+`, `-` | left | |
| 6 | `<<`, `>>` | left | `>>` on signed values is arithmetic |
| 7 | `&`, `^`, `\|` | left, one operator only | bitwise; binds tighter than comparison, so `x & MASK == 0` is `(x & MASK) == 0`. A chain may repeat one operator (`a & b & c`), but mixing different ones without parentheses (`a \| b & c`, `a ^ b \| c`) is an error (Q105) |
| 8 | `==`, `!=`, `<`, `<=`, `>`, `>=` | none | comparison; `a < b < c` and `a == b == c` are error E106, write `a < b && b < c` |
| 9 | `&&` | left | short-circuit logical AND on `bool` |
| 10 | `\|\|` | left | short-circuit logical OR on `bool`; `a \|\| b && c` is `a \|\| (b && c)`, as in C |
| 11 | `e or fallback`, `e or else (x) { ... }` | none | short-circuit fallback on `Result` and `Option` (`spec/errors.md` §2.3); `a or b or c` needs parentheses (E106) |

- **Ranges.** `lo..hi` and `lo..=hi` are not general operators: a range appears only in range indexing `a[lo..hi]` (§4.3), in the iterated expression of `for i in lo..hi` (§8.5), and in range patterns (`spec/control-flow.md` §2). Each bound is a level-10 expression (it may not contain `or` without parentheses), so `a[i + 1..n - 1]` is `a[(i + 1)..(n - 1)]`.
- **Mixed bitwise operators need parentheses (Q105).** The three bitwise operators share level 7, and SafeC does not give them C's separate levels. A level-7 chain may use only one of `&`, `^` and `|`; an expression that combines two of them at the same level without parentheses is error E108. The diagnostic gives the C grouping as the fix (`a | (b & c)` for `a | b & c`, `(a ^ b) | c` for `a ^ b | c`), so code ported from C keeps its meaning when the suggestion is applied. Shifts, arithmetic and comparison mix with bitwise operators by their levels without parentheses.
- **Assignment is a statement, not an expression.** `p = e;` and the compound forms `p op= e;` (`op` one of `+`, `-`, `*`, `/`, `%`, `&`, `|`, `^`, `<<`, `>>`) are statements (`spec/grammar.md` §2.6 `assign_stmt`). They have no value, cannot be chained (`a = b = c` is error E107) and cannot appear inside another expression, a condition or a `for` header other than the init and step of the C-style `for` (§8.5). The right-hand side `e` is a complete level-11 expression.

- Indexing `x[k]` is defined through the requirement `Index(T, K, V)` (rules.md B.3, B.7). When `x` has type `T`, `x[k]` means `get(&x, k)`, and when `x` already has type `ref(T)` it means `get(x, k)`, with the `get` that the satisfaction of `Index(T, K, V)` binds. `get` returns `V` by value, so `x[k]` yields a copy of the element.
- If `T` has no applicable indexing satisfaction and satisfies `Deref(T, U)`, the index is resolved on `U` once (§7.2, Q155); the same order applies to range indexing and to the operands of `==` and `<`.
- The four indexing requirements are prelude requirements with these signatures (rules.md B.7):

  ```
  requirement Index(T: type, K: type, V: type) {
      fn has(self: ref(T), key: K) -> bool;
      fn get(self: ref(T), key: K) -> V requires(has(self, key));
  }
  requirement IndexRef(T: type, K: type, V: type) {
      fn has(self: ref(T), key: K) -> bool;
      fn get_ref(a: lifetime, self: ref(a, T), key: K) -> ref(a, V) requires(has(self, key));
  }
  requirement IndexMut(T: type, K: type, V: type) {
      fn has(self: ref(T), key: K) -> bool;
      fn get_mut(a: lifetime, self: mut(a, T), key: K) -> mut(a, V) requires(has(&self, key));
  }
  requirement IndexSet(T: type, K: type, V: type) {
      fn set(self: mut(T), key: K, value: V);
  }
  ```

  `IndexSet.set` inserts or replaces (for a hashtable) or replaces, dropping the old value (for an array element); it has no `requires`, and the prelude satisfactions of arrays and slices bounds-check the key (§4.3). A type may satisfy any subset of these four requirements, at most once per requirement for a given `(T, K)` (rules.md H.2). Range indexing `a[i..j]` and `^a[i..j]` (§4.3) are slice constructions, not `Index*` calls; on a library type they go through `AsSlice`, `AsSliceMut` or `AsStr` (§4.3, Q139).
- **Place context.** Every expression is in one of three contexts: *value* (its value is used), *shared place* (operand of `&`, base of a field access, index or method call whose receiver is `self: ref(T)`, or the base of any place in shared-place context), or *exclusive place* (operand of `^`, target of `=` or of a compound assignment, base of a field access, index or method call whose receiver is `self: mut(T)`, or the base of any place in exclusive-place context). Context propagates inward through `x.f`, `x[k]` and `*x`: the base of a place has the context of the place. An index `x[k]` uses:
  - in value context: `Index.get`, yielding `V` by copy;
  - in shared-place context: `IndexRef.get_ref(&x, k)` (or `get_ref(x, k)` when `x` is a `ref(T)`), yielding `ref(_, V)`. If `T` has no `IndexRef` satisfaction but has `Index` with `V: Copy`, the element is copied into a temporary and the place is read from the copy; this fallback applies to reads only;
  - in exclusive-place context: `IndexMut.get_mut(^x, k)`, yielding `mut(_, V)`. There is no fallback: a missing `IndexMut` is E505 naming `IndexMut` and the expression, so a write never lands in a copy;
  - as the whole target of `x[k] = e`: `IndexSet.set(^x, k, e)` when `T` satisfies `IndexSet`, otherwise `*get_mut(^x, k) = e`.

  So `x[i][j] = e` is `set(get_mut(^x, i), j, e)` (or `*get_mut(get_mut(^x, i), j) = e` when the element type has no `IndexSet`), `x[i].f = e` is `get_mut(^x, i).f = e`, and `const n = x[i][j];` is `get(get_ref(&x, i), j)`; no base is ever copied in an exclusive context.
- **Compound assignment.** `p op= e`, where `p` is an index place `x[k]`, evaluates `x` and `k` once. If `T` satisfies `IndexMut`, it is `{ const r = get_mut(^x, k); *r = *r op e; }`. Otherwise, if `T` satisfies `Index` and `IndexSet` and `K` is `Copy`, it is `{ const kk = k; set(^x, kk, get(&x, kk) op e); }`. Otherwise it is E505 naming `IndexMut`. On a hashtable, `m[k] += 1` therefore traps when `k` is absent (the `requires` of `get_mut`); inserting a default is a library operation (§4.5). Compound assignment to any other place `p` is `p = p op e` with the place evaluated once.
- **Lookup cost.** A `has` check runs before `get`, `get_ref` or `get_mut` only when the `requires` clause is not discharged statically (rules.md C.3a); for the prelude satisfactions (arrays, slices, `str`, hashtables) an implementation may fuse the check with the lookup. A lookup that reports absence without trapping is a library function returning `Option(ref(a, V))` (§4.5).
- Arrays, slices, `str`, and hashtables get compiler-provided satisfactions in the prelude only (rules.md G.4.0): `str` and `[]T` satisfy only `Index` and `IndexRef`; arrays, `^[]T` (`slice_mut`), and mutable hashtables satisfy all four (with `Index` only when `V: Copy`). Arrays and slices take an integer index of any integer type (§4.3). A growable array takes an integer index. A hashtable takes a key of its key type by value, so `m[k]` needs `Copy(K)`; every other lookup is a library method taking `ref(K)` or, for string keys, `str` (`get(&k)`, `get_str("name")`, `spec/lib/map.md`, Q163).
- An index into an array, slice, or growable array is bounds-checked (§4.3). An index into a hashtable whose key is absent traps in safe code: it is the run-time check of the `requires` clause of `get` (rules.md B.4). A checked lookup that reports absence is part of the library (§4.5).
- Bitwise operators (`&`, `|`, `^`, `~`) apply to all signed and unsigned integer types using their two's-complement bit representation, and do not apply to `bool`.
- Equality (`==`, `!=`) is defined on integers, floats (IEEE-754: `NaN != NaN`), `bool`, `char`, plain enums, `ptr(T)`, and capture-free function pointers (two pointers to the same instantiation of a generic function taken in different translation units may compare unequal, §6.8, Q71). Ordering (`<`, `<=`, `>`, `>=`) is defined on integers, floats, `char`, and `ptr(T)` (pointer ordering is allowed only inside `unsafe`). Structs, arrays, payload enums, and `str` have no built-in `==`; they compare by content through the prelude and library satisfactions of `PartialEq` and `PartialOrd` (below). On a constrained type parameter the operators resolve through `PartialEq(T)` and `PartialOrd(T)`; the total requirements `Eq(T)` and `Ord(T)` add only laws (`Ord` also requires `Eq`, with `lt_equals` tying them), and `f32`/`f64` satisfy only the partial ones, so generic code that needs a total order (`where Ord(T)`) rejects floats (`spec/generics.md` §4, Q94, Q140).
- **Lowering of comparisons (Q140, amends Q93, Q94).** The operations take borrowed operands, `equals(a: ref(T), b: ref(T)) -> bool` and `lt`, `le` likewise (lifetimes elided independently), and the operators are `a == b` = `PartialEq.equals(&a, &b)`, `a != b` = `!PartialEq.equals(&a, &b)`, `a < b` = `PartialOrd.lt(&a, &b)`, `a <= b` = `le(&a, &b)`, `a > b` = `lt(&b, &a)`, `a >= b` = `le(&b, &a)`. (1) Both operands are evaluated left to right before any borrow is formed; `>` and `>=` swap only the argument order; the loans last for the call, so `v == v` is accepted and `x == f(^x)` is E001. (2) An operand of type `ref(T)` or `mut(T)` compares through to the pointee, as in the `Index` rule above; borrows have no `PartialEq` of their own, and `ptr(T)` keeps the built-in `==` (Q136). (3) A non-place operand (`make_string() == s`) is a temporary that lives to the end of the full expression and is then dropped (§7.5). (4) Primitives lower inline to the C `==` and `<`. The prelude and the library satisfy the requirements for `str`, slices, arrays, tuples, `Option`, `Result`, `String` and `Vec(T)` with the content and lexicographic-order rules of `spec/generics.md` §4; a derive compares field by field with `equals(&a.f, &b.f)` (`spec/lib/derive.md`).
- **`sizeof` and `alignof` (Q146).** `sizeof(T)` and `alignof(T)` are primary expressions with a type argument only, and have type `usize`. They are pure and C.5-admissible (rules.md C.5). **Run-time use** (everywhere, including generic bodies): the form is lowered per instantiation to C `sizeof(T')`, and `alignof(T)` to `offsetof(struct { char c; T' t; }, t)` through the libsafec macro `SC_ALIGNOF(T)`; no layout model is needed, and a generic body is checked once, the form being a `usize` expression. **Compile-time use** (an array length, a `when` condition, `eval`, a top-level `const` initialiser, a pattern, a proof term): `T` must be concrete, and the value comes from the layout model of `std/target` (the primitive sizes and alignments and the C struct-layout rule, §14.3); an abstract `T` in such a position is E609. For every compile-time-evaluated `sizeof`, `alignof` and `meta.offset_of` the generated C carries the check `typedef char sc_layout_chk_N[(sizeof(T') == V) ? 1 : -1];` (with `SC_ALIGNOF` or `offsetof` in place of `sizeof` for the others), and a failure is E408, naming the type, the target and both values (§14.3). Special types: `void` has size 0 (emitted as the constant 0, never C `sizeof(void)`) and alignment 1; `[0]T` and a struct with no fields have size 1 (§4.3, §4.3a, Q68); borrows, slices, `str`, `own`/`gc`/`ptr`, function pointers and `dyn_*` have the size of their lowered representation (§2.4, §4.3, §4.4, §9.5); `Dyn` has the size of its handle. `sizeof` or `alignof` of `type`, `token` or another compile-time-only type (§3.2), a bare requirement name, an opaque `extern "C"` type or a closure literal type is an error (E608 for a compile-time-only type). `sizeof(Vec(T))` in the generic body of `Vec` is a run-time use only. The `std/meta` functions `size_of` and `align_of` do not exist; `meta.offset_of` and the field reflection functions stay.
- Shift counts: a shift whose count is negative or not below the width of the left operand traps at run time (Q35).
- Division and remainder by zero are rejected at compile time when the divisor is provably zero. Otherwise they trap at run time, with a diagnostic naming the operation. `MIN / -1` and `MIN % -1` for signed types are handled the same way: rejected when provable, otherwise a trap.

### 7.2 Borrows and dereference
- `&x` creates a shared borrow of the place `x`, and `^x` creates an exclusive borrow of it (§4.2).
- `*p` requires `p` to be a valid, non-dangling borrow or an owned pointer. Dereferencing a raw pointer requires `unsafe`.
- Field access through a pointer or borrow is automatic: `p.f` means `(*p).f` when `p` is a borrow or an `own` pointer to a struct. Indexing through a borrow or an `own` pointer is automatic too. A raw `ptr(T)` is covered by the `unsafe` rule below.
- In C99 output, field access through a pointer or borrow lowers to `->`: `p.f` becomes `p->f`. A borrow lowers to the C pointer it wraps, so the same `->` applies to `ref` and `mut` values.
- **Auto-dereference through borrows.** Field access and indexing apply to a `ref(_, T)` or `mut(_, T)` value as if it were `T`: `c.data` with `c: mut(_, Chunk)` means `(*c).data`. The same applies to `ptr(T)` only inside `unsafe`.
- **Deref-borrowing and reborrowing (Q122).** The result of `&p` and `^p` is fixed by the type of the place `p` alone, never by the expected type:
  - `p: own(T)` or `p: gc(T)`: `&p` is `ref(_, T)` and `^p` is `mut(_, T)` (deref-borrow of the pointee; `^p` requires a `var` binding, and is E001 for `gc`). A borrow of the owner itself is never needed, because an `own(T)` is not `Copy` and every operation on the owner (move, `free`, `drop`, assignment) takes the place directly; there is no expression of type `ref(_, own(T))`. A `ref(_, own(T))` type can still arise from a field or element of type `own(T)` reached through `IndexRef` or through a borrowed struct, and auto-dereference (above) applies to it.
  - `p: mut(a, T)`: `&p` reborrows as `ref(b, T)` and `^p` as `mut(b, T)`, with `b` bounded by `a`, freezing `p` for the duration of `b` (§10.4).
  - `p: ref(a, T)`: `&p` is `p` itself (a copy of the shared borrow, of type `ref(a, T)`), and `^p` is E003.
  - `p` of a type `T` that satisfies `Deref(T, U)` (Q155, below): `&p` is `ref(_, U)` through `deref`, and `^p` is `mut(_, U)` through `deref_mut` (it needs `DerefMut(T, U)` and a `var` binding, otherwise E001 or E003); `*p` is a place of type `U`.
  - Any other `p` (a value type, a struct, an array, a slice, `str`, a raw pointer): `&p` is `ref(_, T)` and `^p` is `mut(_, T)` of `p`'s own type.
  So `&x` never has a type of the form `ref(_, ref(..))`, `ref(_, mut(..))` or `ref(_, own(..))`; these types exist but are formed only through fields, elements and generic substitution. In a generic body where the place has abstract type `T`, the last rule applies: `&p` is `ref(_, T)` whatever `T` is instantiated with (§9.8).
- **`Deref` and `DerefMut` (Q155).** The prelude requirements `Deref(T: type, U: type) { fn deref(a: lifetime, self: ref(a, T)) -> ref(a, U); }` and `DerefMut(T: type, U: type) where Deref(T, U) { fn deref_mut(a: lifetime, self: mut(a, T)) -> mut(a, U); }` let a smart pointer or guard stand for its target. Both are determining on `T` (`DerefMut`'s `U` is `Deref`'s), and a type satisfies them in its own unit (rules.md H.2, H.3), user smart pointers included. The prelude does not satisfy them for `own(T)` or `gc(T)`, so the built-in deref-borrow above and a user `Deref` never overlap. `Rc(T)` and `Arc(T)` may satisfy `Deref` (never `DerefMut`) next to `get`. `&g` and `^g` on a guard `g` are a shared and an exclusive loan on the place `g` for the lifetime of the result; the guard cannot be moved, dropped or reassigned while a derived borrow lives (`spec/borrow-checker.md` §10.4). No expression has type `ref(_, Guard)`: guard operations are consuming associated functions (`MutexGuard.unlock(g)`, `Ref.map(g, f)`) or live on the cell (`spec/memory.md` §2b).
  - **Resolution order.** For a method call, field access, indexing, range indexing (§4.3), a comparison operand (§7.1) and `for` over `&g`, an operand is resolved by its own type first; if nothing applies and its type satisfies `Deref`, by `U` once; then by the existing built-in steps through borrows, `own` and `gc`. There is at most one user `Deref` step per resolution: no chains, write `*` for more.
  - **No `self` methods on a `Deref` type.** A type that satisfies `Deref` may not declare a method with a `self` receiver: E321, reported at the method declaration. Its operations are qualified associated functions, which keeps the no-fallback rule of `a.b` (Q128).
- **Interior mutability (Q155, Q162).** The types whose places may be written through a shared borrow form a closed list: `Atomic`, `Mutex`, `RwLock`, `Cell`, `RefCell`, `Dyn`, `Task`, `Channel`, `Arena`, `Rc`, `Arc`, `Logger`, `Signals`, and the targets of `gc` (`spec/rules.md` B.4). A type that contains one is interior-mutable. OS-handle types (`File`, `TcpStream`, `TcpListener`, `UdpSocket`, `Child`) change only external OS state and are not on the list. Reading an interior-mutable place in a contract, in a C.3a fact or in a proof is rejected (E513, E503), and `strong_count()` is impure for the same reason. **C lowering.** A place whose type is interior-mutable is never emitted as a C `const`-defined object (a top-level `const` is a non-const C static, §6.4), and a pointer to it is never `restrict`-qualified. `ref(_, T)` lowers to `const T *`, so a write through it is defined C only when the object is not `const`-defined. `restrict` is never emitted for borrows (it is dropped from C prototypes, §13.3).

### 7.3 Pointer arithmetic
Pointer arithmetic on a raw pointer `ptr(T)` requires `unsafe`, because forming a pointer outside its object is undefined in C. Inside `unsafe` it is allowed, and the result has the same type and access as its operand. Pointer arithmetic on `ref` and `mut` values is not part of the language: a borrow is converted to a raw pointer only inside `unsafe`.

### 7.4 Assignment and moves
- Assigning an owned value moves it (§10.2).
- Assigning through a borrow writes to its target. Writing through a shared borrow is error E003.

### 7.5 Calls and evaluation order
- **Evaluation order (Q81).** Every expression is evaluated left to right, and each operand is evaluated completely before the next starts. There is no unspecified order anywhere in safe code:
  - binary operators: left operand, then right operand (`&&`, `||` and `or` may skip the right operand);
  - calls: the callee expression, then the receiver (for `c.m(args)`, including its §6.7 adjustment), then the arguments left to right, then the call;
  - indexing and fields: the base, then the key, then the access;
  - assignment `p = e`: first the subexpressions of the place `p` (its base, then each key, left to right, as they appear), then `e`, then the store. For `x[k] = e` that is `x`, then `k`, then `e`, then `set` (or the store through `get_mut`, §7.1). The old value of an owner is dropped after `e` is evaluated and before the new value is stored (§10.3, Q43);
  - compound assignment `p op= e`: the place `p` and its keys are evaluated once (§7.1), then `e`, then the read-modify-write;
  - struct, array and tuple literals: fields and elements in the order written.
  The C99 lowering preserves this order, introducing temporaries where C leaves the order unspecified.
- Every argument is evaluated before the call.
- **Temporaries (Q140).** An owner produced by a non-place expression and then borrowed is a *temporary*. The borrow triggers are: the receiver adjustment of a method call (`make_string().len()`, §6.7), an operand of a comparison (§7.1), the library delegation of range indexing (§4.3), and an explicit `&e` or `^e` of a non-place owner (`&make_string()`). A temporary that is moved (passed by value, returned, bound) is not covered. A temporary lives until the end of its scope and is then dropped: for an `if` or `while` condition, before the block runs; for a `match` scrutinee or the iterable of a `for`, to the end of the whole statement; otherwise to the end of the enclosing statement (an expression statement, a `const` or `var` initialiser, `return e`, a call's arguments). There is no `let` extension: a borrow of a temporary that is still live after its scope ends (stored in a binding, returned, passed to a longer-lived place) is E010, with a note suggesting a binding for the owner. Temporaries are dropped in reverse creation order, after the value of the full expression is computed or moved. On an early exit (`?`, `or else return`, `break`) the temporaries already created are dropped on that path; a trap aborts the program and runs no drops. The discipline is that of §10.3.
- A borrow passed as an argument is live for the duration of the call, unless the result holds it (§10.5).
- **Two-phase borrows (Q81).** An exclusive borrow that the compiler forms for a call, namely the receiver adjustment `^c` / `^*c` of a `self: mut(T)` method (§6.7), the `^x` that an indexing desugaring passes to `get_mut` or `set` (§7.1, so `a[i] = a.len` is accepted), and the implicit reborrow of an exclusive view passed as an argument (§9.8, Q77), is *reserved* when it is formed and *activated* at the call, after every later argument has been evaluated. While reserved it behaves as a shared loan: the remaining arguments may read the borrowed place, but may not write, move or exclusively borrow it (E001). So `v.push(v.len)` is accepted and `v.push(v.pop())` is E001. An exclusive borrow written by the user (`^x` in the source) is active as soon as it is formed (`spec/borrow-checker.md` §10.4).
- Method-call syntax `c.area()` is defined in §6.7 (rules.md H.5).

### 7.6 Closure literals
- `(params) => expr` is a function value. Captures are implicit. An explicit capture list is written after the parameter list with the word `use`: `(params) use [x, &y, ^z] -> R => body` (the `-> R` is optional, as in §6.3). The list never comes before the parameters, so a `[` at the start of an expression is always an array type or array literal (§4.3), never a closure (Q107). A parser decides the form with bounded lookahead: after the `)` that closes a parenthesised group, `use`, `->` or `=>` makes the group a parameter list.
- **Capture modes (Q84).** The closure kind (§9.5) fixes how each outer variable it uses is captured:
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
- **Block values (Q83).** A block is a list of statements optionally followed by one *tail expression*: an expression with no `;` after it, as the last item before `}`. A block in value position (the branches of an `if` expression, the arm blocks of a `match` expression, a block used as an expression) must have a tail expression, and the block's value is the tail's value, of the tail's type. The tail is evaluated after every statement of the block and before the block's scope-end drops and `defer` blocks run (§8.8, `spec/borrow-checker.md` §10.3); a tail that borrows from a local of the block whose drop would end the borrow is E001.
- A block whose every path ends in `return`, `break`, `continue`, or a diverging call may stand in value position without a tail; it has no value and is accepted where any type is expected.
- **Diverging calls (Q133).** SafeC has no bottom ("never") type. A call to one of the diverging builtins `trap(msg)` and `unreachable()` (§13.1), or to the `unsafe` intrinsic `longjmp` (`spec/errors.md` §5), never returns: the expression is accepted where any type is expected (it unifies with every type, `spec/type-inference.md`), code after it on the same path is unreachable (a warning), and the borrow checker treats it as an exit edge with no drop points, as for a trap (`spec/borrow-checker.md` §10.3). No user function diverges in this sense; a function whose body always traps still has its declared result type.
- A block in statement position (a function body, a loop body, the body of an `if` statement or `unsafe`) has no tail: writing an expression without `;` as its last item is an error unless the expression is itself a block-bodied form (`if`, `match`, `while`, `for`, `unsafe`, `{ ... }`) of type `void` (§1.3). There is no implicit unit value (§7.7).

### 8.3 `if`
In statement position, `if cond { ... }` has an optional `else { ... }` or `else if cond { ... }` branch. The condition has type `bool`; any other type is an error. In a dynamic file a condition of type `Dyn` is tested for truthiness instead (`spec/dyn.md` §3, rule 3); this applies to `if`, `else if` and `while`. (In expression position, `else` is required; see §7.7.)

**Condition position (Q103).** The expression between a keyword and the block it introduces is in *condition position*: the condition of `if` and `else if` (statement or expression form, §7.7), the condition of `while`, the scrutinee of `match` (§8.4), and the iterated expression of `for x in e`. (The header of a C-style `for` is inside parentheses and is not a condition position.) At the top level of a condition position, an identifier, qualified name or call followed by `{` is never a struct literal (§4.3a); the `{` opens the block. Nested parentheses, brackets and argument lists lift the restriction. Keyword-led literal forms are not affected: `map{ ... }` in a dynamic file (`spec/dyn.md` §3) starts with a reserved word and stays a literal. A `match` guard (`pattern if cond =>`, `spec/control-flow.md` §2) ends at `=>`, not at a block, so the restriction does not apply to it.

### 8.4 `match`
`match` is the only multi-way branch. `switch` is not part of the language; using it is E109.

```
match value {
    1 => { ... }
    -1 => { ... }
    default => { ... }
}
```

- Each arm is a pattern, `=>`, and a block.
- Patterns include integer/byte literals, inclusive ranges (`lo..=hi`), `bool` values, wildcard `_`, OR-patterns (`p1 | p2`), struct/tuple destructuring, enumeration and tagged-union payload bindings (§4.3b), and `if` guards (`spec/control-flow.md` §2).
- A `default` arm is required when the arms do not exhaust the scrutinee's type (for example, integer matches or partial enum matches). For an exhaustive `enum` or `bool` match where every variant/value is listed, `default` is omitted; writing a redundant `default` emits a warning.
- **`default` and `_` (Q121).** `default` is a catch-all *arm*: it may appear only as the whole pattern of the last arm, binds nothing, and is checked by the exhaustiveness rules above (required when the other arms do not exhaust the type, a warning when they do). `_` is a wildcard *pattern*: it may appear anywhere a pattern may, including inside tuple, struct and variant patterns and in OR-patterns, and binds nothing. A top-level `_` arm is accepted as the catch-all arm too; it has the same meaning as `default` and the same exhaustiveness rules, and the diagnostics suggest `default` for it. A guarded arm (`p if c`) never counts as the catch-all.
- For an enumeration or tagged union, every variant must be covered (either explicitly or by `default` when intentionally non-exhaustive), or the diagnostic lists the missing variants (FR-14.5).
- `match` lowers to a C99 `switch` when every pattern is an integer literal or `default`, and to an `if` chain otherwise.

### 8.5 Loops
- `while cond [decreases(e)] { ... }` repeats while `cond` is `true`.
- `for i in lo..hi { ... }` iterates over the half-open range `lo` to `hi - 1`.
- `for x in s { ... }` iterates over the elements of a slice, array, or `str`: `x` is a copy when the element type is `Copy`, and `ref(_, T)` otherwise. `for x in ^s { ... }` iterates with `x: mut(_, T)` over a `var` array or `^[]T` (`slice_mut`).
- `for (init; cond; step) [decreases(e)] { ... }` is the C-style form.
- **Iterator `for` (Q85).** Any other `for x in e { ... }` uses the prelude requirements
  ```
  requirement Iterator(I: type, T: type) { fn next(self: mut(I)) -> Option(T); }
  requirement IntoIter(C: type, I: type) { fn into_iter(c: C) -> I; }
  ```
  - A type has at most one `Iterator` satisfaction over all `T`, and at most one `IntoIter` satisfaction over all `I`, so the item type is determined by the iterated type (an error at the second satisfaction, E506). For generic satisfactions the first arguments may not unify (rules.md H.2, Q97).
  - If the type of `e` satisfies `Iterator(I, T)`, `e` is the iterator. Otherwise its type `C` must satisfy `IntoIter(C, I)` with `Iterator(I, T)`, and the iterator is `into_iter(e)`. Otherwise the loop is E505.
  - `e` is evaluated once. The loop means `{ var it = <iterator>; L: while true { match next(^it) { Some(x) => { body } None => { break L; } } } }`, where `it` and `L` are fresh hygienic names and `break`/`continue` in `body` refer to the `for` loop. `x` has type `T`.
  - The mode is written by the operand, as for borrows (Q26): `for x in c` consumes `c` when its type is not `Copy`; `for x in &c` iterates `ref(a, C)`, and `for x in ^c` iterates `mut(a, C)`, through their own `IntoIter` satisfactions. The iterator holds the borrow of `c` for the whole loop, so growing or otherwise conflicting with `c` in the body is E001 (§10.4).
  - The forms for ranges, arrays, slices and `str` above are built in and are tried first; they need no satisfaction.
  - An iterator `for` does not pass the structural termination check (§9.7); it may carry `decreases(e)` like `while`.
- The optional `decreases(e)` clause names a termination measure: `e` must have an unsigned integer type, and it must strictly decrease on every iteration path. It is never trusted: the checker verifies it by the structural patterns of rules.md C.4 (Q91), and a measure it cannot verify records `termination of f` (§9.7).
- `for` loops may be generated by compile-time functions (§3.5).
- `break` and `continue` leave or continue the innermost loop, or an enclosing labelled loop (`name: while ...`, `break name;`, `continue name;`, `spec/control-flow.md` §3).

### 8.6 `goto`
`goto` is allowed only inside an `unsafe` block, and only to a label in the same block or an enclosing one. A `goto` outside `unsafe` is error E403. A jump may not enter the scope of an owned declaration, inside or outside `unsafe` (E403).
- **Leaving scopes (Q86).** A `goto` that leaves blocks behaves like `break` (§8.5, borrow-checker.md §10.3): before control transfers, the owners declared in every block being left and the `defer` blocks already executed there run in reverse declaration order, interleaved as at any other scope exit (§8.8).
- **Backward jumps.** A `goto` to a label earlier in the same block, or in an enclosing block, may not jump backward over an owner declaration or a `defer` statement of the block that holds the label; doing so is error E403. Such a jump would leave the scope of that declaration, or register the `defer` twice, without leaving its block.

### 8.7 `return`
`return e;` leaves the function with the value `e`. `return;` is allowed in a function whose result type is `void`. A function whose result type is not `void` must return a value on every path.

### 8.8 `defer`
Block-scoped `defer { ... }` and error-exit `defer (e) { ... }` run in LIFO order interleaved with owner drops (`own(T)` and `Drop` types, §9.8) on every scope exit (`spec/control-flow.md` §1). A `defer` statement borrows and moves nothing where it is written; its body's ownership and borrow effects are checked on each exit edge where it runs (Q79).

### 8.9 `unsafe`
`unsafe { ... }` marks a block that performs unsafe operations (§12).

## 9. Functions

### 9.1 Declaration
A named function takes either form of §6.3. Parameters have the form `[var] name: Type` (immutable unless marked `var`, §6.3). A parameter's type carries its ownership or borrow constructor (§9.2).

### 9.2 Parameter ownership
- `own(T)`: the function takes ownership. The caller's value is moved into the parameter. On every path the function moves it, frees it, or lets it be dropped: an owner still `Owned` at scope exit, or on one branch of a join where another branch moved it, is dropped statically (§10.3, §10.7, Q82).
- `ref(T)` or `ref(a, T)`: the function borrows the argument for the duration of the call.
- `mut(T)` or `mut(a, T)`: the function holds an exclusive borrow for the duration of the call.
- `ptr(T)`: a raw pointer. The parameter carries no checks; using it requires `unsafe` to dereference.

### 9.3 Result type and borrows
- A function whose result contains a borrow (`ref`, `mut`, a slice, `str(a)`, a `dyn_ref`/`dyn_mut`, or a type with lifetime parameters) ties the result to the parameter or parameters it borrows from. The tie is a lifetime parameter declared among the parameters:

```
const list_get = (a: lifetime, list: ref(a, List), i: u64) -> ref(a, Item) => { ... };
```

- The lifetime may be omitted when the elision rules of `spec/borrow-checker.md` §10.6 decide it: the result takes the lifetime of the only borrow parameter, or of the `self` receiver of a method. `fn first(xs: []i32) -> ref(i32)` needs no name. Otherwise the result must name its source.
- Lifetime parameters are never passed at a call: each call infers them (`spec/borrow-checker.md` §10.6, Q76). `list_get(&l, 3)` calls the function above.
- A missing, ambiguous or incorrect annotation is error E010, and so is a body whose returned borrow needs a relation between lifetimes that the signature does not state (`b: lifetime + a`, §10.6). The diagnostic gives the signature, the return expression that creates the dependency, the parameters involved, and a suggested annotation.
- A function whose result is a value, `own(T)`, `ptr(T)`, or `gc(T)` holds no borrow of its arguments and names no lifetime.
- Lifetimes inside a function body are inferred (§10.5).

### 9.4 Nested functions
Named functions nested inside another function are not part of SafeC. Anonymous functions (§4.6) and closures (§9.5) cover the cases a nested function would cover.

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
Recursion is allowed. A function that a proposition or a type argument unfolds, and every proof def, takes the structural termination check of rules.md C.4. Mutually recursive run-time functions are checked together as one strongly connected component of the call graph with a common measure; a group that fails records the single assumption `termination of {f, g, ...}` (Q90). Mutual recursion among proof defs is an error. A range `for` and an element `for` over an array, slice or `str` pass. A `while`, C-style `for` or iterator `for` (Q85) passes when it carries a verified `decreases(e)` termination measure (§8.5; an unsigned measure checked by the structural patterns of rules.md C.4, Q91); without one, it does not pass, and each law that unfolds such a function records `termination of f` as an assumption (rules.md G.4.2, C.6). All other code is not checked for termination. Compile-time code is bounded by the fuel budget of §3.2.

### 9.8 Generic functions and compile-time functions

SafeC has one generics mechanism: monomorphised generic functions, methods, structs and enums (`spec/generics.md` §1). Compile-time functions (`fn @`) are syntax macros and are not a generics mechanism (Q99).

- **Compile-time functions.** A `fn @name` takes syntax (tokens and ASTs, §3.5), and its arguments are not evaluated. `eval(e)` evaluates an expression at compile time when a value is needed. A `fn @` may take a `T: type` parameter to build syntax that names the type, but it is not checked against constraints and is not instantiated: the call is replaced by the syntax the function returns, and that syntax is checked where it is spliced (§3.1, §3.5).
- **Generic functions.** A generic function, method, struct or enum declares compile-time parameters before its value parameters: `T: type`, `a: lifetime`, and `const n: T` for a compile-time constant of an integer, `bool` or `char` type (`spec/generics.md` §1):

```
fn max(T: type, a: T, b: T) -> T where Ord(T) {
    if a < b { return b; }
    return a;
}

const m: i32 = max(x, y);        // T inferred as i32
const n: u8 = max(u8, 3, 7);     // T given explicitly
```

- **Parameter kinds.** `T: type` receives a type. It may be given explicitly at a call or inferred from the value arguments when unambiguous (`spec/type-inference.md` §2); explicit compile-time arguments are given all together as the leading arguments, and each argument is read in the kind of its parameter (§4.2, Q109). `a: lifetime` is inferred at calls (§9.3). `const n: T` receives a compile-time constant (§3.2) and may appear in types, as in `[n]T`. Value parameters are ordinary run-time parameters, evaluated once at the call in the order of §7.5.
- **Checking at definition.** The body is type-checked and borrow-checked once, where it is defined. Each type parameter is abstract, and the `where` constraints are all that is known about it. On an abstract type the body may use only the operations of its constraints (requirements, §9.9), including the operators those requirements bind (`spec/generics.md` §4), moves and borrows, and the type as an argument to a type constructor. Any other use is error E512, which names the operation, the parameter and the constraints in scope. A copy of an abstract value needs `Copy(T)` (see below), and zero initialization of one needs `Zeroable(T)` (§6.1). An instantiation never produces a type or borrow error that the definition check did not report; the only errors at a call are E505 (an unsatisfied constraint), E500 (a semantic constraint that fails its mode), and the type-level comparisons of G.5 (E501, E502).
- **Constraints.** `where T: R` is sugar for `where R(T)`. A requirement with several parameters is written in full, as in `where Index(T, K, V)`. At each call, each constraint is checked with the concrete arguments: when no satisfaction exists, the call fails with E505, which names the requirement with its arguments, the failing clause, the generic function and its definition, and the call site. A duplicate or overlapping satisfaction is E506. A semantic constraint with a mode (§9.9) is discharged with the arguments substituted; a failure is E500.
- **`where` on type declarations (Q156).** A `struct`, `enum` or `union` may carry a `where` clause of requirement constraints (`spec/grammar.md` §2.2); proposition constraints and lifetime-outlives constraints are errors at the declaration. The constraint is checked at every type expression `S(A1, ..., An)` after substitution (signatures, locals, fields, casts, generic arguments, nested types, aliases, trait-object payloads): a concrete argument without a satisfaction is E505 at the type expression, naming the declaration's `where` (`Cell(String)` fails where it is written); an abstract argument needs the constraint from the `where` clauses in scope or the implied bounds, otherwise E505, and the requirement propagates to a type that holds the constrained type (`struct W(T: type) { c: Cell(T) }` needs `where Copy(T)`). Implied bounds hold only in the type's own methods and in satisfactions whose first argument is `S(params)`, not in arbitrary generic functions, which restate the constraint (the E505 hint says so); the assumption environment of Q99 stays fixed. Dispatch is unaffected (rules.md H.2 ignores `where`, H.4 instantiations are already well-formed). `spec/generics.md` §1 has the details.
- **Instantiation.** Each distinct tuple of concrete compile-time arguments produces one instantiation, in which each requirement operation is bound to the function that the unique satisfaction names (rules.md H.4). Instantiations are emitted as `static` C functions and types in each unit that uses them (Q71). An imported `pub` generic is instantiated from the checked body that its unit's interface exports (§2.1, Q98).
- **Hygiene.** Identifiers in the body resolve at the definition, as in any function.
- **Computed type arguments** are allowed, for example `max(ptr(i32), p, q)`. They are compared under G.5 (E501, E502).
- **Copy.** `Copy(T)` is a prelude requirement with no operations. User code may not write `satisfy Copy` (rules.md G.4.0). The compiler satisfies it for exactly these types (Q77):
  - **Copy:** every primitive (integers, `usize`, `isize`, the `c_*` types, floats, `bool`, `char`); `ptr(T)`; `gc(T)`; the shared views `ref(a, T)`, `slice(a, T)` (`[]T`) and `str(a)`; `dyn_ref(a, R)`; capture-free function values (function pointers, §4.6); non-escaping shared closures `ref(a, (A) -> R)`; GC closures `gc((A) -> R)`; transparent foreign aggregates whose members are `Copy` (§13.3); and arrays, tuples, structs and enums whose parts are all `Copy`.
  - **Not Copy:** `own(T)` and `own((A) -> R)`; the exclusive views `mut(a, T)`, `slice_mut(a, T)` and `dyn_mut(a, R)`; mutating stack closures `mut(a, (A) -> R)`; `dyn_own(R)`; every type that satisfies `Drop` (below), including `Task`, lock guards, `Rc`, `Arc` and `Arena`; and every aggregate that contains one of these at any depth.
  - **Using a non-Copy value moves it** (`spec/borrow-checker.md` §10.2), with one exception for exclusive views: when a place of type `mut(a, T)`, `slice_mut(a, T)` or `dyn_mut(a, R)` is passed directly as a call argument (including the receiver) to a parameter of the same exclusive type, the call reborrows it implicitly, as if `^*m` were written. The reborrow lasts for the call, or longer if the result carries its lifetime (§9.3), and `m` is usable again afterwards. The mode does not change, so this is not an implicit conversion (Q26). In every other position (initialization, assignment, return, struct literal field, capture by an escaping closure) the exclusive view moves, and a later use of the source is E002; write `^m` (§7.2) to reborrow there instead.
  - `Copy` says nothing about threads: `Send(T)` and `Sync(T)` are separate structural prelude requirements (`spec/concurrency.md` §3, Q57), and a `Copy` type such as `ptr(T)` or `gc(T)` is neither.
- **Drop.** `Drop(T)` is the prelude requirement `requirement Drop(T: type) { fn drop(self: mut(T)); }`. It gives a type a destructor, which is how library types such as `Rc(T)`, `Arc(T)`, `MutexGuard(a, T)` and `Arena` release what they hold (Q75).
  - A satisfaction of `Drop` is written only in the unit that declares the type (rules.md H.3); the body of `drop` is checked like any function and may use `unsafe` blocks. Primitive, pointer, borrow and C foreign types cannot satisfy it.
  - A type that satisfies `Drop`, and every aggregate that contains one at any depth, *needs a drop*. Such a type is an owner (`spec/borrow-checker.md` §10.1): it moves, is not `Copy`, is not `Zeroable` (§6.1), and is released exactly once by scope-end drop, by overwriting assignment, or by the builtin `drop(x)` (§13.1), unless it lives in static storage until exit (§6.4, Q143); a drop runs in the order of borrow-checker.md §10.3: the type's own `drop` runs first, with an exclusive borrow of the value, and then its fields are dropped in reverse declaration order.
  - `drop` is never called by name. Writing `T.drop(...)` or `x.drop()` is an error; the builtin `drop(x)` consumes `x` and runs the drop at that point.
  - The body of `drop` cannot move out of `self` (a `mut` borrow, Q37), cannot return a value, and must not trap; a trap in `drop` aborts the program. A `drop` that unwinds into another drop does not exist, because SafeC has no unwinding.
  - A type that needs a drop may not appear inside `gc(T)` (E013, §11.4), as an element of an arena allocation (`spec/memory.md` §1), or as a field of a C-style `union` (`spec/generics.md` §3). An `own(T)` whose `T` needs a drop runs `T`'s drop before freeing the allocation; `dyn_own(R)` runs it through the vtable (`spec/generics.md` §5).
  - In a generic body, an abstract `T` is assumed to need a drop: values of `T` move and are dropped, and a `where Copy(T)` constraint is what allows copying.
- Law, contract, and proof syntax is in §9.9. The rules are in `spec/rules.md` (normative); `spec/proofs.md` only redirects there.

### 9.9 Requirements, laws, contracts, and proofs
This section lists the forms. The rules are in `spec/rules.md`, whose parts B, C (including C.3a), D, F, G, H and I are normative, with the same standing as `spec/borrow-checker.md`; its part E and Annex S are informative (Q87). For laws, contracts, satisfactions, proofs and the checker the more specific rule in `spec/rules.md` governs; a disagreement between the two documents is a defect. Decisions are in Annex A (Q-P1, Q-P2, Q-P3, G.4, G.5, H, I, Q87).

- `requirement Name(T: type, ...) { ... }` is a named set of operations and laws over type parameters. `satisfy Name(Args) { ... }` states that a type meets it, binding each operation to a function with `const`. A satisfaction is written in the unit that declares the requirement or in the unit that declares the head type of its first argument (orphan rule, rules.md H.3, Q95), and at most one exists for a requirement and argument list in the whole program (rules.md B.3, B.5, H.2). A satisfaction may be generic, `satisfy(T: type) R(Vec(T)) where P(T) { ... }`; two satisfactions of one requirement whose argument tuples unify overlap and are E506, with no specialisation, and a call dispatches to the single matching satisfaction after checking its `where` clause (E505 when it fails) (rules.md B.5, H.2, H.4, Q97). Prelude requirements are satisfied for primitive types only in the prelude; a user requirement may be satisfied for primitive types in its own unit (rules.md G.4.0). `Drop`, `unsafe satisfy Send/Sync` and methods are written only in the unit that declares the type.
- `law name(params) -> P by mode;` states a proposition over its parameters and the mode that discharges it (rules.md B.2).
- A contract is `requires(e)` and `ensures((r) => e)` after a signature, with `by mode` for the `ensures` clauses. `old(x)` appears only in `ensures`, for a `mut` parameter of copyable type (rules.md B.4, G.4.6). At a call site in ordinary code, `requires` is discharged statically only by the fuel-free structural judgment `G |- e ==> b` (rules.md C.3a), whose facts are dropped when a `Mut` loan on one of their variables is created, not only when the variable is assigned by name; if `b = false` it is a compile-time error, otherwise it lowers to a run-time check, evaluated after the call's arguments and before the body, that traps when false (`runtime` gate level). `requires` and `ensures` expressions, and every function they call, must be contract-pure (no `unsafe`, foreign calls, allocation, writes outside their own locals, `var` globals, interior-mutable reads, tasks or I/O; E513), so emitting or eliding the check never changes behaviour (rules.md B.4, Q89).
- `prop` is a compile-time type of propositions, built with `eq` and `holds` and by implication `(P, Q) -> R` (curried right-associatively for propositions only; runtime function types in §4.6 are uncurried). The prelude has a dependent pair `exists(x: T, P(x))` (rules.md B.1, G.4.7) and the dependent function type `forall(x: T, P(x))`, whose introduction and elimination are core rules (rules.md B.1, C.2, Q151); both are written as quantifier primaries (`spec/grammar.md` §2.9). A proof is a `fn @` whose result is a `prop`, and it is checked, never run (§3.1).
- A `law` and its proof def are declared in the same unit (file). The law may unfold functions of that unit and `pub` functions of imported units whose bodies the interface exports (they pass C.5, §2.1); any other function from another unit is an error (rules.md B.2, B.9).
- A `law` and its proof def may list, after their value parameters, hypothesis parameters whose type is a proposition. Multiple hypothesis parameters desugar right-associatively (`law name(x: T, h1: P1, h2: P2) -> Q` is `law name(x: T) -> (P1) -> ((P2) -> Q)`), and each may mention only preceding value parameters. Hypothesis parameters are erased and forbidden in runtime functions, structs, `const` values, `match`, and `if` (rules.md B.2).
- Scope of proofs (rules.md C.5): a proof, and every function its proposition unfolds, may use only value data: integers, `bool`, `char`, plain and payload enums, structs, fixed arrays, read-only slices and `str`, and shared borrows of these. `own`, `gc`, `ptr`, `union`, values of a type that needs a drop (Q75), interior-mutable types, allocation, writes through `mut`, `var` globals, foreign or `unsafe` code, and floats are excluded (E503). Laws about owned or heap containers (for example sortedness of a `Vec`) are therefore out of scope for `by proof`; they are stated over a slice view of the container, or discharged `by test`, `by assume` or `by check`.
- Erasure: propositions and proofs are erased before lowering, and no run-time data holds a proof value. Only the run-time check of a `requires` clause is lowered, as a trap (rules.md G.0 item 3, B.4).
- Checkers are registered by name and used through `by check(name)`. They return `verdict`, with messages of type `diag`. `lint` is the built-in domain for whole-declaration checkers. There is no `gen` domain, because a checker may not emit code (rules.md G.4.4, FR-20.5).
- The gate is `--require=LEVEL` with levels `proved`, `tested` (and `runtime` for run-time `requires`, ranked with `tested`), `assumed`; the default is `tested`. `safec --judge` runs `judge`, a second, independent check (rules.md G.4.5, D.3, §15.3).

## 10. Ownership, borrowing, and lifetimes

The ownership, borrow, move, and lifetime rules are in a separate document, `spec/borrow-checker.md`
(sections 10.1 to 10.11). Its rules are cited here by section number, as before.

## 11. Memory and allocation

### 11.1 Allocation mechanisms
SafeC has three allocation mechanisms, and it has no default. Every allocation names its mechanism at the call site:
- explicit allocation with `own(T)` (§11.2);
- arenas, which free many allocations together (§11.3);
- garbage collection, through `gc(T)` (§11.4).

Reference counting is not a fourth language mechanism: the library types `Rc(T)` and `Arc(T)` of `std/mem` (`spec/memory.md` §2) allocate with explicit allocation and release through `Drop` (§9.8).

### 11.2 Explicit allocation
- **Two names (Q86).** Because types are compile-time values (§4.2), one builtin cannot take both a type and a value. Allocation therefore has a value form and a type form with different names:
  - `box(expr)` evaluates `expr`, of type `T`, allocates storage for one `T`, moves the value into it, and returns an `own(T)` pointer. `expr` may be any expression, including a struct literal `T { ... }` (a field omitted from it follows §4.3a, Q38) and an escaping closure literal `(params) -> R => body` (§9.5). An argument that is a type, not a value, is a type error that suggests `box_zeroed`.
  - `box_zeroed(T)` allocates one zero-initialized `T` and returns an `own(T)` pointer. It requires `T` to be `Zeroable` (§6.1, Q52); for any other type it is a type error, and the value must be given with `box(expr)`. An argument that is a value, not a type, is a type error that suggests `box`.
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
- The arena runtime is C99 code in libsafec. Only programs that name it link it.
- The arena API is the library type `Arena` of `std/mem`: `Arena.new`, `ar.alloc(v)`, `ar.alloc_slice(T, n)` and `ar.reset()` (for an arena variable `ar` borrowed with lifetime `a`), with the borrow rules of `spec/memory.md` §1 and `spec/borrow-checker.md` §10.10.

### 11.4 Garbage-collected memory
- `gc(T)` values are allocated only from the designated GC arena.
- A `gc(T)` value has no `free` and is never `own(T)`. Applying `free` to one is error E012.
- `gc(T)` is `Copy`: copying a `gc(T)` handle copies the pointer, enabling shared and cyclic graphs. Because handles may alias at run time, safe code may form only shared borrows (`&g` -> `ref(T)`) of a `gc(T)` value; forming an exclusive borrow (`^g`) directly on `gc(T)` is error E001. Checked mutation of GC-managed data goes through a cell, `Cell(T)` or `RefCell(T)` from `std/cell` (`spec/memory.md` §2b), as in `gc(RefCell(Node))`, or through `unsafe`. The freeing rules of §10.3 do not apply to `gc(T)`.
- A borrow of a `gc` object needs no lifetime name, because the collector keeps the object alive while any reachable reference to it exists.
- **Allocation.** `gc.new(expr)` and `gc.zeroed(T)` (for a `Zeroable` `T`) allocate one value in the GC arena and return a `gc(T)` (§13.1); they are associated functions of the builtin type constructor `gc` (§6.7, Q166), with the value form and the zeroed type form of §11.2. An allocation failure aborts the program, as for `box`; `gc.try_new(expr)` returns `Result(gc(T), T)` instead.
- **No owners inside the GC heap.** The pointee type `T` of `gc(T)` must not contain `own(U)`, or any other type that needs a drop (§9.8), at any depth. The collector runs no finalisers, so an owner inside a collected object would never be released. Writing such a `gc(T)` type is error E013.
- **Moving an owner into the collector.** `gc.from_box(p)`, with `p: own(T)` and `T` free of owners as above, moves the `T` into a new GC allocation, frees the `own(T)` allocation, and returns `gc(T)`. It consumes `p` (§10.2). Converting `gc(T)` back to `own(T)` requires `unsafe`.
- **Traced storage (roots).** A type is *GC-carrying* when it contains `gc(U)` at any depth, including through `Dyn` (`spec/dyn.md`) and payload variants. The collector must see every GC-carrying value that safe code can reach, so:
  - stack locals and top-level data are scanned by the binding (the main thread's stack and static data, and the stacks of threads started by `scope`, `spec/concurrency.md`);
  - `box(expr)`, `box_zeroed(T)` and their `try_` forms for a GC-carrying `T` lower to the binding's traced, uncollected allocation (for Boehm, `GC_MALLOC_UNCOLLECTABLE`), and `free` and scope-end drop of that owner lower to the binding's matching release (`GC_FREE`). The C lowering of §11.2 (`calloc`, `free`) applies only to types that are not GC-carrying;
  - a library container (growable array, hashtable, arena) that stores a GC-carrying element type must take its storage from the same traced allocation. An arena (§11.3, `spec/memory.md` §1) that is not traced rejects a GC-carrying element type with error E013;
  - storing a `gc(U)` in memory that safe code cannot describe (behind a `ptr(T)` or in C-owned memory) is allowed only inside `unsafe`; a `union` field may never hold one (`spec/generics.md` §3), and keeping it reachable for the collector is then the programmer's responsibility.
- **Threads.** A `gc(T)` handle and every GC-carrying type are neither `Send` nor `Sync` (`spec/concurrency.md` §3), unless the program links a thread-aware binding that states otherwise in libsafec. A GC-carrying value therefore never crosses into a task that runs on another thread.
- The GC arena is bound to a collector through a fixed binding interface in libsafec. The first binding is Boehm–Demers–Weiser libgc, linked explicitly; as a conservative stack-scanning collector, this runtime binding is platform-dependent C outside the core-SafeC portability tier (§0.3). The binding interface is **Library** (libsafec); it must provide collected allocation, traced uncollected allocation with explicit release, and registration of thread stacks. The `Dyn` value type and dynamic files (`pragma(dynamic);`, `spec/dyn.md`) build on `gc(T)`.
- An allocation in the GC arena outside its rules is error E013.
- **Variable-length collected storage (Q137).** Safe code has only the single-value `gc.new`. The binding's collected allocation of a byte count is an operation callable from `unsafe` library code, which is how `std/dyn` builds `DynList` and `DynMap` (`spec/dyn.md`). Safe user-built GC vectors are not provided in v1.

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
- Converting raw pointers to `own`, borrowed, or `gc` types.
- `realloc`, intrusive data structures, and access to hardware-mapped memory via `volatile_read(p)` and `volatile_write(p, v)` (§13.1).
- Reinterpreting memory through a pointer cast. Reading an object through a type that does not match the object is undefined behaviour, as in C.
- Reading, writing, or borrowing a top-level `var` global (§6.4). A data race on it is undefined behaviour.
- Unchecked element access with `get_unchecked(s, i)` and `get_unchecked_mut(s, i)` (§4.3, §13.1). An index out of range is undefined.

### 12.4 Operations never allowed
- A file-level or unit-level unsafe mode.
- An unsafe operation outside an `unsafe` block.
- An unsafe operation made unsafe-checked only because a compile-time function spliced it into an `unsafe` block of its output (§3.5).

## 13. Library and foreign functions

### 13.1 Builtin functions
The builtin library provides the types of §4 and the allocation operations of §11. The builtins below are in the prelude; the libsafec modules (`std/mem`, `std/vec`, `std/map`, `std/utf8`, `std/io`, `std/json`, `std/sync`, `std/test`) are listed in `spec/modules-and-tooling.md` §2.

| Builtin | Meaning |
|---|---|
| `box(expr)` | Allocates one `T`, moves the value of `expr: T` into it, and returns an `own(T)` pointer (§11.2). Aborts on allocation failure. Lowers to `calloc(1, sizeof(T))` and a store; `calloc` is a C99 name, so `<stdlib.h>` is included. |
| `box_zeroed(T)` | Allocates one zeroed `T` (`T` must be `Zeroable`, §6.1) and returns an `own(T)` pointer (§11.2). Aborts on allocation failure. Lowers to `calloc(1, sizeof(T))`. |
| `try_box(expr)`, `try_box_zeroed(T)` | As `box` and `box_zeroed`, but return `Result(own(T), T)` and `Option(own(T))` instead of aborting when the allocation fails (§11.2). |
| `free(p)` | Releases an `own(T)` pointer (§10.3). For a GC-carrying `T` it lowers to the GC binding's traced release (§11.4). |
| `gc.new(expr)`, `gc.zeroed(T)`, `gc.try_new(expr)` | Allocate one `T` in the GC arena and return `gc(T)` (the `try_` form returns `Result(gc(T), T)`); `T` must contain no owner (§11.4). Lower to the GC binding in libsafec. |
| `gc.from_box(p)` | Moves the `T` of `p: own(T)` into the GC arena, frees `p`'s allocation, and returns `gc(T)`; consumes `p` (§11.4). |
| `raw_ptr(s)` | The raw pointer to the first element of a slice, array, or `str`. The argument is taken as a place, as `&s` would take it: an array is never copied, and for an array place the result points at that array's first element (so `raw_ptr(chunk.data)` points into `chunk`). For a slice or `str`, the result is its pointer field. An array argument that is not a place (a temporary) is error E306, because the pointer would dangle. The call is safe; using the pointer requires `unsafe` (§12.3). |
| `.len` | A read-only field of slices, arrays, and `str` holding their length (`usize`, §4.1). For an array it is the constant `N` converted to `usize`. |
| `drop(x)` | Consumes the owner `x` and releases it at this point: runs its `Drop` satisfaction, if any, then drops its fields; for `own(T)` it also frees the allocation (§9.8, §10.3). Applying it to a value that needs no drop is a no-op move. |
| `swap(a, b)` | Exchanges the values of two exclusive borrows `a: mut(T)` and `b: mut(T)`, allowing owned values to be moved out of structs or arrays by replacing them with another valid value. |
| `replace(dst, v)` | `dst: mut(T)`, `v: T`: moves `v` into the place `dst` borrows and returns the value that was there, with no drop of either (Q78). Moves out of a field, element or `*p` without leaving a hole. |
| `take(dst)` | `dst: mut(Option(T))`: returns the `Option(T)` in the place and leaves `None` there; the same as `replace(dst, None)` (§4.3c, Q78). |
| `unbox(p)` | `p: own(T)`: moves the `T` out of the allocation, frees the allocation without dropping `T`, and consumes `p` (`spec/generics.md` §6). |
| `volatile_read(p)` | `unsafe`: reads a `T` from raw pointer `p: ptr(T)` with C99 `volatile` semantics (`*(volatile T *)p`). |
| `volatile_write(p, v)` | `unsafe`: writes `v: T` to raw pointer `p: ptr(T)` with C99 `volatile` semantics (`*(volatile T *)p = v`). |
| `trap(msg)` | `msg: str(static)` (a string literal or a static `const`): traps at this point with kind `explicit` and the message (§14.4). Safe. A diverging call (§8.2): accepted where any type is expected. Not a function value. |
| `unreachable()` | Traps with kind `unreachable` (§14.4). Marks a path the programmer believes cannot run; it is checked at run time, never assumed, so reaching it is a trap and not undefined behaviour. Safe, diverging (§8.2), not a function value. |
| `get_unchecked(s, i)` | `unsafe`: `ref(a, T)` to element `i` of an array or slice `s` reached through `ref(a, ...)`, with no bounds check; an out-of-range `i` is undefined (§4.3). |
| `get_unchecked_mut(s, i)` | `unsafe`: `mut(a, T)` to element `i` of an array or `slice_mut` reached through `mut(a, ...)`, with no bounds check; an out-of-range `i` is undefined (§4.3). |

Every builtin is a safe function unless its declaration is `unsafe`.

**Builtin and prelude names (Q86).** The builtins of this table, the prelude types and requirements, and the prelude variants of §4.3c are *prelude names*. They are in scope in every unit, and no item may be declared with one of them:
- A user item, or a hand-written foreign declaration (`unsafe fn`, `extern "C"`), whose name is a prelude name is an error. A C function whose name is a prelude name (`free`, for example) is reached only through a qualified header import, `use c = cinclude(stdlib.h);` followed by `c.free(p)` (`spec/modules-and-tooling.md` §1). An unqualified `cinclude` of a header that declares such a name does not bring it into scope; every other name of the header is brought in as usual.
- The C99 library table (§13.3, `prelude/c99.sc`) brings no name into scope. It only checks declarations and selects headers, so its `free` entry never clashes with the builtin.
- A prelude name is a SafeC name: a builtin is lowered by the compiler (`free(p)` to a call of C `free`, `drop(x)` to the drop code), and a prelude function or type that is emitted gets a mangled C name (§6.8, Q70), so it never clashes with a C name at link time.

### 13.2 C-ABI integer types
Platform-sized C integer types are provided as distinct primitive integer types, intended for the foreign function boundary: `c_char`, `c_schar`, `c_uchar`, `c_short`, `c_ushort`, `c_int`, `c_uint`, `c_long`, `c_ulong`, `c_longlong`, `c_ulonglong`, and `c_ssize` (POSIX `ssize_t`, provided only on targets that have it). Each lowers to exactly the C type it names, never to a `<stdint.h>` type (Q64). C `size_t` and `ptrdiff_t` are written with the core types `usize` and `isize` (§4.1), which lower to exactly those C types; there is no `c_size` or `c_ptrdiff` (Q69).
- **Distinct types (Q66).** Each `c_*` type is a primitive integer type of its own. It is not an alias: `c_int` is not equal to `i32`, `c_long` is not equal to `i64`, and `c_ssize` is not equal to `isize` under §4.8, on every target, so a program that type-checks on one target type-checks on all of them. Two different `c_*` types are never equal, even when they have the same C representation on a target (for example `c_long` and `c_longlong` on LP64).
- **Width and signedness** are those of the named C type on the target (§14.3). `c_char` has the signedness of C `char` on the target; `c_schar` and `c_uchar` are always signed and unsigned.
- **Operations.** A `c_*` type is an integer type for §4.1 and §7.1: arithmetic (wrapping at its target width), bitwise operators, shifts, comparisons and `match` on literals work between two values of the same `c_*` type. Mixing it with any other integer type, including another `c_*` type, needs `as` (§4.8). An integer literal takes a `c_*` type from context like any integer type, and it is an error when the literal does not fit the type's minimum C99 range (C99 5.2.4.2.1), so a literal accepted on one target is accepted on all of them.
- **Prelude.** The `c_*` types are declared in the prelude. Being primitive, they are satisfied for prelude requirements only in the prelude (rules.md G.4.0), which gives them the same requirements as the fixed-width integer types and `usize`/`isize` (`Copy`, `Zeroable`, `Send`, `Sync`, `Eq`, `Ord`, and the arithmetic requirements of `spec/generics.md` §4).
- The rest of the language uses the fixed-width types of §4.1. Its operations are defined on every target; only its width (and `c_char` signedness) is implementation-defined (§14.3), so results that depend on the width can differ between targets.

### 13.3 Foreign functions

A foreign function is a C function the program calls and the compiler does not define. SafeC declares it with `unsafe fn` or in an `extern` block:

```
unsafe fn write(fd: c_int, buf: ptr const void, n: usize) -> c_ssize;
unsafe fn open(path: ptr const c_char, flags: c_int, ...) -> c_int;

extern "C" {
    fn read(fd: c_int, buf: ptr void, n: usize) -> c_ssize;
    fn close(fd: c_int) -> c_int;
}
```

**Declaration.** Every function in an `extern "C"` block is unsafe to call and uses the target's C calling convention (§2.4). `"C"` is the ABI specifier (as in C++). A declaration with no body names a symbol that the link step provides. Its signature is trusted; SafeC does not check the foreign code. A foreign name keeps its exact C name (§6.8). The opposite direction, a SafeC function that C code calls by name, is written `pub extern "C" fn name(params) -> R { ... }`; it is an ordinary safe function with an exact C name and C-ABI types (§6.8), not a foreign function.

**C-compatible signatures (Q64).** A foreign declaration states the C function's real prototype, written in SafeC types. The C type that the mapping below gives for each parameter and for the result must be compatible (C99 6.2.7) with the corresponding type of the C function's definition, on every target the program is built for:
- A C type of platform-dependent size or signedness (`int`, `long`, `char`, `ssize_t`, ...) is written with its `c_*` type (§13.2), and `size_t` and `ptrdiff_t` with `usize` and `isize` (§4.1), never with a fixed-width type. `fd: i32` for a C `int` parameter is wrong even on a target where `int` has 32 bits, because the emitted prototype would declare `int32_t`, which need not be the same C type.
- A fixed-width SafeC type is used only where the C prototype itself uses the matching `<stdint.h>` type.
- A pointer parameter states the pointee's C type and qualifiers: `const char *` is `ptr const c_char`, `void *` is `ptr void`, and `const void *` is `ptr const void`.
- A mismatch between the declaration and the C definition is undefined behaviour, like any other unchecked claim made in `unsafe` code. The compiler checks a hand-written declaration only where it has the C declaration to compare with (see **Declaration sources** below: a `cinclude`d header or the C99 standard library table); elsewhere it cannot detect a mismatch.

**Declaration sources (Q65).** Every foreign name has exactly one C declaration in the output, taken from exactly one of three sources, in this order:
1. **A `cinclude`d header.** When a header brought in by `cinclude` (§3.3) declares the name, the output `#include`s that header, in the same form (`<file>` for the bare form, `"file"` for the quoted form) and in the same order as the `cinclude` calls, before any generated declaration. The compiler emits no prototype of its own for the name. The SafeC declaration is the one the header translates to; a hand-written SafeC declaration of the same name must be identical to it after the type mapping below, or it is error E402. Structs, enums and typedefs that the header declares are not re-emitted either (§3.3).
2. **The C99 standard library.** When the name is declared by the C99 standard library (C99 clause 7), the output includes the one standard header that declares it and emits no prototype. The compiler holds a table of the C99 library prototypes (**C99 library table**, below); the SafeC declaration must be compatible with the table entry after the type mapping below, or it is error E402. For example, `unsafe fn strlen(s: ptr const c_char) -> usize;` is accepted and lowers to `#include <string.h>`; declaring `strlen` with `s: ptr u8` is E402.
3. **Any other name.** For a name that is not declared by a `cinclude`d header or the C99 library (POSIX functions such as `read` and `write`, or the program's own C code), the compiler emits exactly one C prototype from the SafeC signature, using the type mapping below. No header is included for it.

**C99 library table (Q73).** The table of source 2 is a library artefact, not a list in this document. It is the file `prelude/c99.sc`, shipped with the compiler:
- It contains one SafeC foreign declaration for each function that C99 clause 7 declares in a standard header, with the name of that header. It is exactly what `cinclude` (§3.3, Q67) produces for the C99 standard headers, written out once: parameter and result types use the mapping below (`c_*` types, `usize`/`isize` for `size_t`/`ptrdiff_t`, `ptr const T` for `const T *`), and `<stdint.h>` types where C99 uses them.
- It contains no entry for a name that C99 allows to be only a macro or that needs a special form: `setjmp`, `longjmp`, `jmp_buf` (provided by `std/setjmp`, `spec/errors.md` §5, Q131), the `va_*` macros, `assert`, `errno`, and the type-generic macros of `<tgmath.h>`. Using one of them as a foreign function is an error that names the libsafec wrapper, as for any untranslated macro (Q67).
- An entry declares only the C prototype. It does not make the function safe: every call is still `unsafe` (§13.3, **Calls**), unless a libsafec safe wrapper is used (§13.4).
- The output never takes the prototype from the table: it includes the target's own standard header, which wins. The table is used only to check the SafeC declaration (source 2) and to choose the header.
- The build report names the table file and its SHA-256, as it does for `prelude/laws.sc` (rules.md B.9). A different table is a different compiler configuration.

An excerpt, to show the mapping:

```
// prelude/c99.sc (excerpt)
unsafe fn calloc(n: usize, size: usize) -> ptr void;                   // <stdlib.h>
unsafe fn free(p: ptr void) -> void;                                    // <stdlib.h>
unsafe fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void; // <string.h>
unsafe fn strlen(s: ptr const c_char) -> usize;                         // <string.h>
unsafe fn fputs(s: ptr const c_char, f: ptr FILE) -> c_int;             // <stdio.h>
```

C99 `restrict` qualifiers are dropped in the table; they do not change type compatibility of a call. `FILE` is the opaque foreign type that `<stdio.h>` declares (**Foreign types**, below).

The compiler emits a declaration only for foreign names the program uses. Two SafeC declarations of one foreign name in a translation unit must be identical, or it is error E402.

**Type mapping.** A SafeC type in a foreign signature lowers as follows:

| SafeC | C |
|---|---|
| `i8`, `i16`, `i32`, `i64`, `u8`, `u16`, `u32`, `u64` | `int8_t` … `uint64_t` (from `<stdint.h>`) |
| `bool` | `bool` (from `<stdbool.h>`) |
| `void` | `void` |
| `ptr(T)`, `own(T)`, `mut(_, T)` | `T *` |
| `ptr(const(T))` (`ptr const T`), `ref(_, T)` | `const T *` |
| `ptr(void)`, `ptr(const(void))` | `void *`, `const void *` (`void` is the pointee here, §4.1) |
| `usize`, `isize` | `size_t`, `ptrdiff_t` (from `<stddef.h>`) |
| `c_int`, `c_long`, `c_char`, and the other `c_*` types (§13.2) | exactly the C type the `c_*` type names (`int`, `long`, `char`, ...) |

**Interior mutability and `const` (Q155).** `ref(_, T)` lowers to `const T *`, and a write through it is defined C only when the object is not `const`-defined. The lowering therefore never defines an object of an interior-mutable type (§7.2) as a C `const` object (a top-level `const` of such a type is a non-const C static, §6.4), and never emits `restrict` for a borrow; `restrict` is only dropped from C prototypes, as above.

An argument has the parameter's SafeC type, so its C type is the parameter's C type and no cast is inserted at the call. A value of another type is converted explicitly with `as` (§4.8): a numeric conversion such as `n as usize`, or a pointer conversion such as `raw_ptr(buf) as ptr const c_char`, which requires `unsafe`. A C-ABI-compatible `struct` (one whose fields are primitives, C-ABI integer types, raw pointers, arrays `[N]T` with `N >= 1` of C-ABI-compatible `T`, transparent foreign aggregates, or other C-ABI-compatible structs — no `slice`, `str`, payload `enum`, opaque foreign type by value, or zero-length array `[0]T`, §4.3) may be passed and returned by value (**Foreign types**, below). When the struct is declared in SafeC, the compiler emits its C `struct` definition before the first declaration that uses it; when it comes from a `cinclude`d header, the header's definition is used and none is emitted (source 1 above). A slice or an array cannot be passed by value to a foreign function; a pointer to its first element is passed instead.

**Headers in the output.** The output includes exactly these headers: the headers the program names with `cinclude` (source 1), the C99 standard headers that declare the C99 library names the program uses (source 2), and the headers the generated code itself needs (`<stdint.h>`, `<stdbool.h>`, `<stddef.h>`, `<stdlib.h>` for `calloc`/`free`/`abort`, and `<stdio.h>` for the trap message when the program has a trap site, §14.4). No other header is included; in particular no POSIX header is included unless the program names it with `cinclude`. Names outside the C99 standard library that no `cinclude`d header declares, such as `read`, `write`, `open` and `close` in `examples/cat.sc`, are declared by their emitted prototypes (source 3).

**Variadic functions.** A foreign function that is variadic in C is declared with `...` after its fixed parameters. A call must match the declaration: the arguments after the fixed ones are passed as variadic arguments. A foreign function declared without `...` must not be called as if it were variadic. SafeC functions cannot be variadic: `...` is only a foreign declaration form (Q40). The extra variadic arguments must be `i32`, `u32`, `i64`, `u64`, `f64`, `c_int`, `c_uint`, `c_long`, `c_ulong`, `c_longlong`, `c_ulonglong`, `c_ssize`, `usize`, `isize`, or a pointer, after the C default promotions (Q35); the C function reads each with the type the SafeC argument maps to.

**Foreign types (Q74).** A foreign type is a C type that SafeC uses without defining it. It comes from a `cinclude`d header, from the C99 library table, or from a hand-written declaration.
- **Names.** `cinclude` translates a C typedef name `T` to the SafeC type name `T`, and a tagged type `struct X`, `union X` or `enum X` to `struct_X`, `union_X` or `enum_X`, because C keeps tags in a separate name space. The C name is kept exactly in the output (§6.8). A translated name that clashes with another name in scope is an error at the use, naming both.
- **Transparent foreign aggregates.** A complete C struct or union whose members all map under the type mapping above (including arrays of mappable types, which map to `[N]T`, and nested mappable aggregates) is a transparent foreign aggregate. Its fields are accessible by name, with the union rule of `spec/generics.md` §3 for unions. It is C-ABI compatible, so it may be passed and returned by value. It is `Copy` and `Zeroable` when its members are. Its size and alignment are the C type's. A C enum maps to its compatible integer type, and its enumerators become `const`s (Q67).
- **Opaque foreign types.** An incomplete C type (`struct X;`, or a typedef such as `FILE` whose members C99 does not specify), or a complete aggregate with a member that does not map (a bit-field, a flexible array member, a member of unmapped type), is an opaque foreign type. It may be used only as the pointee of `ptr(T)` or `ptr(const(T))`. It has no fields and no size, it is not `Zeroable`, it cannot be declared, allocated (`box`), copied, or passed by value. C99's `FILE` is opaque (it is declared in `prelude/c99.sc` for `<stdio.h>`).
- **Hand-written opaque declarations.** `extern "C" { type NAME; }` declares an opaque foreign type with the exact C name `NAME`. If a `cinclude`d header or the C99 library declares `NAME`, that declaration is used (Q65 sources 1 and 2). Otherwise the output emits the incomplete declaration `struct NAME;` and spells the type `struct NAME`.
- **Arrays in C-ABI structs.** In a C-ABI-compatible struct, a field of type `[N]T` with `N >= 1` and a C-ABI-compatible `T` lowers to the C array member `T f[N]`, not to the array wrapper struct of §4.3, so the struct's layout is the same as the C struct with that member. Copying the field alone (`s.f = a`) lowers to an element-wise or `memcpy` copy. A struct that contains a `[0]T` field is not C-ABI compatible (§4.3, Q68).

**Foreign types and satisfactions.** A C aggregate read by `cinclude` cannot carry a satisfaction or a method. A SafeC `struct` wrapper is required first (rules.md G.4.0).

**Calls.** A call to a foreign function is allowed only inside an `unsafe` block, unless a safe wrapper is provided (§13.4).

**Includes.** `include` imports a SafeC module (§2.1, §3.3). Each resolved file is compiled and loaded once per program; a second `include` of the same file in one unit is a no-op (Q45). C headers are brought in by `cinclude` (§3.3), which reads their declarations as foreign declarations.

### 13.4 Safe wrappers
A safe wrapper is a SafeC function that calls a foreign function inside `unsafe` and provides a checked interface. Wrappers are the route for library functions that depend on C.
- C names that `cinclude` does not translate (§3.3, Q67) are reached through libsafec wrappers. libsafec provides at least `errno() -> c_int` and `set_errno(v: c_int)`, which read and write the calling thread's `errno` through a C99 function in libsafec, and accessors for the standard streams `stdin`, `stdout`, and `stderr` as `ptr(FILE)` (where `FILE` is the opaque foreign type of `<stdio.h>`, §13.3 **Foreign types**). The exact module and names are **Library**.

## 14. Undefined and implementation-defined behaviour

### 14.1 Undefined behaviour
Behaviour is undefined only inside `unsafe` (§12). Outside `unsafe`, the checker rejects the program or the runtime defines the behaviour. The single exception is a build compiled with `--f-disable-boundscheck` (§4.3), where an out-of-range array, slice or `str` index in safe code is undefined; the report of such a build says so (§15.3).

### 14.2 Status of C's undefined behaviours

| Behaviour | Status in SafeC |
|---|---|
| Use after free, double free | compile error where provable (§10.3); undefined inside `unsafe` |
| Use of a moved value | compile error (E002) |
| Data race | prevented statically in safe code by `scope`/`Send`/`Sync` (`spec/concurrency.md`) and by allowing `var` globals only inside `unsafe` (§6.4); undefined inside `unsafe` |
| Out-of-bounds access | run-time error, with checks on by default (§4.3); undefined in `get_unchecked`/`get_unchecked_mut` inside `unsafe`, and anywhere in a build with `--f-disable-boundscheck` (the one build-wide exception, §14.1) |
| Integer division by zero, `MIN / -1` | compile error when provable; otherwise a run-time trap (§7.1); floating-point division by zero gives the IEEE 754 result (§4.1, Q72) |
| Float-to-integer conversion out of range or NaN | a run-time trap (§4.8) |
| Integer overflow | wraps for all integer types (§4.1) |
| Uninitialized variable read | does not exist: declarations of `Zeroable` types are zero-initialised, and every other declaration must have an initializer (§6.1) |
| Typed memory aliasing | undefined inside `unsafe`, as in C |
| Null pointer dereference | undefined inside `unsafe`; compile error outside |
| Stack overflow (unbounded recursion, very large locals) | not prevented and not detected by core SafeC: the program's behaviour is that of the C implementation, which commonly terminates it. Safe code has no defined guarantee here; it is the one resource limit the language leaves to the platform (Q60) |
| Invalid value of a typed object (a `bool` that is not 0 or 1, an enum tag with no variant, a `char` outside the scalar-value range, a null `own`/`ref`/`mut`, a misaligned borrow) | cannot be produced in safe code. Producing one inside `unsafe` (by `ptr` writes, reinterpreting casts, `union` reads, or a foreign function returning or writing it) is undefined behaviour, even if the value is first used in safe code. Values from foreign code that may be invalid must be received as integers or raw pointers and checked before conversion (Q60) |

### 14.3 Implementation-defined behaviour
- The width and, for `c_char`, the signedness of each C-ABI integer type of §13.2 are those of the named C type on the target (Q66).
- The widths of `usize` and `isize` are those of C `size_t` and `ptrdiff_t` on the target (§4.1, Q69). Arithmetic on them wraps at that width, so a result that overflows on a narrow target can differ from the result on a wide one.
- Sizes and alignments of aggregates follow the C rules for the target. SafeC does not reorder struct fields. A zero-length array `[0]T` and a struct with no fields have the size and alignment of a struct holding one `uint8_t` (size 1 on every C99 target), not size 0 (§4.3, §4.3a, Q68, Q146); `void` has size 0 and alignment 1 and is never given to C `sizeof`. `sizeof(T)` and `alignof(T)` (§7.1) are the language forms that read these values; at compile time they come from the layout model of `std/target`, and the generated C checks each such value against the C compiler's own (`typedef char sc_layout_chk_N[(sizeof(T') == V) ? 1 : -1];`); a disagreement is E408, naming the type, the target and both values (Q146). `pragma(align(N))` raises a struct's alignment in core C99 when `N` is at most the largest standard alignment; over-alignment and `pragma(packed)` are platform extensions outside design rule 5 and are listed in the build report (`spec/memory.md` §3, Q63).
- The exit status of a program whose `main` returns `void` is 0.

### 14.4 Traps (Q86)
A *trap* is the run-time failure of a check that the language defines: an array, slice or `str` bounds check (§4.3), integer division or remainder by zero and `MIN / -1` (§7.1), a shift count out of range (§7.1), an `as` conversion that traps (§4.8), a `requires` clause checked at run time (§9.9), an absent hashtable key (§7.1), a trap in a `drop` body (§9.8), an allocation failure of `box`, `box_zeroed` or `gc.new` (§11.2, §11.4), and an explicit `trap(msg)` or `unreachable()` call (§13.1, Q133).
- In core SafeC a trap ends the program. The generated code writes one line to the standard error stream with `fputs` (`<stdio.h>`): the source file, line and column of the failing check, the word `trap`, and the kind of check, for example `cat.sc:41:20: trap: index out of bounds`. For `trap(msg)` the kind is `explicit` followed by `: ` and the message; for `unreachable()` it is `unreachable`. It then calls `abort()` (`<stdlib.h>`). The message needs no allocation.
- No owner drop, `defer` block or `Drop` satisfaction runs after a trap, and no buffered output of the program is guaranteed to be flushed. The exit status is that of `abort` on the target.
- A trap cannot be caught in static SafeC. A trap inside a concurrent task ends the whole process (`spec/concurrency.md` §6). When a dynamic file is run embedded in a C host, the VM boundary turns a script trap into an error returned to the C host instead (`spec/dyn.md` §4); that mode is outside core SafeC.
- Recoverable failures are returned as values (`Result`, `Option`; `spec/errors.md`), as the `try_` allocation forms do.

## 15. Diagnostics

### 15.1 Form
A diagnostic has a file, a line, a column, a severity (error or warning), a code, a message, and, where possible, a suggested fix. Diagnostics are sorted by position.

**Column unit (Q153).** A column is the 1-based UTF-8 byte offset within its line; a tab counts as one byte. Lines are split at `\n`, and a `\r` immediately before it belongs to the line terminator, so a file with CRLF and the same file with LF report the same columns. The same unit is used by `meta.column()` (§3.5), by the trap message of §14.4 and by the `--json` records (`spec/modules-and-tooling.md` §3).

Diagnostics are a primary part of the language. Every error in a single run is reported, not only the first. Each diagnostic is available as a structured, machine-readable record with the same fields as its human-readable form. A diagnostic for a compile-time failure gives the call path through the interpreter. Each code has a long-form explanation that the tool can print. A diagnostic that has a machine-applicable fix gives it. `safec --json` emits the records as NDJSON, one object per diagnostic, in the format of `spec/modules-and-tooling.md` §3.

### 15.2 Codes

Codes are `E` followed by three digits. The ranges are fixed (Q116); `spec/modules-and-tooling.md` §3 uses this table and adds no codes of its own.

| Range | Group |
|---|---|
| E001–E099 | ownership, moves, borrows, lifetimes, `free`, arenas, closures' captures (borrow-checker.md) |
| E100–E199 | lexical and syntax errors (grammar.md) |
| E200–E299 | names, scopes, visibility, modules and imports, pragmas |
| E300–E399 | types, inference, kinds, patterns and exhaustiveness, conversions, thread-safety requirements |
| E400–E499 | `unsafe`, foreign declarations, C lowering, compiling and linking the C output |
| E500–E599 | laws, contracts, satisfactions, proofs, `judge`, the gate (§15.3, rules.md) |
| E600–E699 | compile-time evaluation: fuel, `eval`, `when`, quotes and splices |

Codes already in use keep their numbers. E511 is a compile-time evaluation error that predates the E600 range; it keeps its number. A warning uses the code of the rule it reports, with severity `warning`.

| Code | Meaning | Sections |
|---|---|---|
| E001 | Conflicting access to a value while a borrow of it is live | §10.4 |
| E002 | Use of a moved or freed value; move out of a field, an index, a dereference or a borrow | §10.2, §10.3 |
| E003 | Write, or a `self: mut` call, through a shared borrow or `dyn_ref` | §10.4, `spec/generics.md` §5 |
| E010 | Missing, ambiguous or incorrect lifetime annotation on a borrow result, or a returned borrow needing an unstated outlives bound, or a borrow of a temporary owner that outlives its temporary scope | §9.3, §7.5, borrow-checker.md §10.6 |
| E011 | Borrow from an arena used after the arena was destroyed | §11.3 |
| E012 | `free` applied to a `gc` value or a non-owned pointer | §10.3, §11.4 |
| E013 | `gc` allocation outside the GC arena or its rules: an owner inside `gc(T)`, or a GC-carrying type in untraced storage | §11.4 |
| E014 | Closure outlives a borrow it captured; a borrow captured by an `own` or `gc` closure | §7.6, §9.5 |
| E015 | Element borrow held across growth or rehashing of its container (the E001 conflict, reported with the growth call named) | §11.6 |
| E016 | Closure passed where a function pointer is expected | §4.8, §9.5 |
| E017 | Borrow outlives its source: a borrow of a local, or of a body-local region, flows into a result or into a place that outlives the body, or its source is dropped or moved before the borrow's last use | borrow-checker.md §10.5, §10.6 |
| E018 | Capture list does not name an outer variable the body uses, or an entry's mode does not fit the closure kind (`^x` in a shared stack closure) | §7.6 |
| E100 | Invalid token: a character outside the source alphabet, an unterminated string (a raw string is E115), character literal or comment, or an invalid escape | §1, §5, grammar.md §1 |
| E101 | Identifier character directly after a numeric literal (there are no literal suffixes) | §5 |
| E102 | Duration literal does not fit `u64` milliseconds | §5 |
| E103 | `$` outside the token tree of a `quote_form` | §1.5 |
| E104 | Unbalanced token tree in a `quote_form` or in an untaken `when` branch | §3.4, §3.5 |
| E105 | Struct literal in a condition position without parentheses | §4.3a, §8.3 |
| E106 | Chained comparison (`a < b < c`) or chained `or` | §7.1 |
| E107 | Assignment used as an expression, or chained assignment | §7.1 |
| E108 | Different bitwise operators mixed without parentheses | §7.1 |
| E109 | `switch` used; the diagnostic names `match` | §1.4, §8.4 |
| E110 | C preprocessor directive (`#include`, `#define`, `#if`, ...) in SafeC source; the diagnostic names the SafeC form | §2.2, REQ-1 |
| E111 | One-element tuple or empty tuple `()` | §4.3d |
| E112 | `@` outside a `fn @` definition | §1.5 |
| E113 | Reserved word used as an identifier, or a word from another language (`let`, `impl`, `trait`, `case`, `do`) used as one; the diagnostic names the SafeC form | §1.4 |
| E114 | Any other syntax error: the input does not match grammar.md | grammar.md |
| E115 | Unterminated raw string literal: no closing `"` followed by the same number of `#` before the end of the file | §5, grammar.md §1 |
| E116 | Intrinsic declaration (an `fn` or `fn @` with `;` in place of a body) outside a compiler-provided unit | §3.1, `spec/modules-and-tooling.md` §5 |
| E200 | Unresolved name | §6.2 |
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
| E300 | Type mismatch | §4.8 |
| E301 | Declaration, literal element or field without an initializer whose type is not `Zeroable` | §4.3, §4.3a, §6.1 |
| E302 | Non-exhaustive `match`: missing variants (listed) or a missing `default` arm | §8.4 |
| E303 | Redundant `default` arm on an exhaustive `match` (warning) | §8.4 |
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
| E316 | `select` that can wait but has no `cancelled` arm, or a `select` arm whose operation is not `recv`, `send`, `timeout`, `cancelled` or `default` | `spec/concurrency.md` §5.5 |
| E317 | `start` children of one `scope` with different `Result` error types | `spec/concurrency.md` §2 |
| E318 | Constant memory ordering not allowed for the atomic operation | `spec/concurrency.md` §5.3 |
| E319 | `void` used as the type of a binding, parameter, array or slice element, or pointee of `own`/`ref`/`mut`/`gc`, or a `void` payload given a value | §4.3c |
| E320 | Arena allocation (`alloc`, `alloc_slice`) of a type that needs a drop | `spec/memory.md` §1 |
| E321 | A type that satisfies `Deref` declares a method with a `self` receiver; its operations are qualified associated functions | §6.7, §7.2 |
| E400 | Unsafe operation outside an `unsafe` block, or call of an `unsafe` function outside one | §12 |
| E401 | Read, write, or borrow of a `var` global outside `unsafe` | §6.4, §12.3 |
| E402 | Foreign declaration incompatible with the `cinclude`d header, the C99 library prototype, or another declaration of the same name; or an exported `pub extern "C" fn` name that is a C keyword, a reserved identifier, or begins with `sc_` | §6.8, §13.3 |
| E403 | `goto` outside `unsafe`, into the scope of an owner or a `defer`, or backward over an owner declaration or a `defer` | §8.6 |
| E404 | Missing or stale interface of an imported unit | §2.1, `spec/modules-and-tooling.md` §5 |
| E405 | The C compiler rejected the generated C (an internal error unless foreign C is involved) | `spec/modules-and-tooling.md` §5 |
| E406 | Link failure: an unresolved or duplicate C symbol | §2.1, `spec/modules-and-tooling.md` §5 |
| E407 | `setjmp` used outside the C99 7.13.1.1 positions or as a value, or a function that calls `setjmp` declares an owner local or contains `defer` | `spec/errors.md` §5 |
| E408 | Layout-model disagreement: the generated C layout check of a compile-time `sizeof`, `alignof` or `meta.offset_of` failed; the diagnostic names the type, the target and both values | §7.1, §14.3 |
| E500 | Proof or law not accepted by the checker | §9.9, rules.md C.6 |
| E501 | Types not comparable: a term has no normal form (trap or fuel) | §4.8, rules.md G.5.4 |
| E502 | Neutral type where equality is needed; a fact is required | §4.8, rules.md G.5.3 |
| E503 | Proof depends on unsafe, foreign, allocation, mut writes or var globals | §9.9, rules.md C.5 |
| E504 | Recursive proof definition fails the structural termination check | §9.7, rules.md C.4 |
| E505 | Requirement has no satisfaction for the given type arguments | §9.9, rules.md H.4 |
| E506 | Two satisfactions of one requirement for the same type arguments, or two overlapping generic satisfactions, or a type that satisfies both `AsSlice` and `AsStr` ("range-index view satisfied twice") | §9.9, §4.3, rules.md H.2 |
| E507 | Satisfaction written outside the unit that declares the requirement or the head type of its first argument after peeling transparent wrappers (and, for `Drop`, `unsafe satisfy` and methods, outside the type's unit, with the declared type itself as first argument) | §9.9, rules.md H.3 |
| E508 | Satisfaction clause beyond what the requirement allows | §9.9, rules.md G.4.1 |
| E509 | judge rejects a law, a borrow certificate or a `requires` discharge certificate that the main checker accepted | §15.3, rules.md D.3 |
| E510 | old(x) used outside ensures, or on a parameter that is not mut | §9.9, rules.md G.4.6 |
| E511 | eval(e) of an expression with no compile-time value, or a `static_assert` condition that is not a `bool` (legacy number; compile-time group) | §3.5, `spec/lib/meta.md` §5.3 |
| E512 | Generic body uses an operation its constraints do not allow | §9.8 |
| E513 | `requires` or `ensures` expression (or a function it calls) is not contract-pure | §9.9, rules.md B.4 |
| E514 | Obligation below the gate level, or open (a failed obligation reports its own code) | §15.3, rules.md G.4.5 |
| E600 | Compile-time code ran out of fuel; the diagnostic names the function and the steps used | §3.2 |
| E601 | `error("msg")` called, or another compile-time call failed | §3.1, §3.2 |
| E602 | `when` condition is not a compile-time `bool` | §3.4 |
| E603 | Floating-point value in compile-time code | §3.2 |
| E604 | Splice `$name` whose name is not a parameter or `const` of the enclosing `fn @` | §1.5, §3.5 |
| E605 | Quote of the wrong syntax category for its declared refinement | §3.5 |
| E606 | Cycle between compile-time expansion and the type of an item it needs | §2.2 |
| E607 | Reflection misuse: a `std/meta` structure query on a type of the wrong kind (`fields_of` of a non-struct, `variants_of` of a non-enum), or on a type not yet declared at the call | §3.5, `spec/lib/meta.md` §5.2 |
| E608 | Compile-time-only type (`type`, `token`, `prop`, or an aggregate holding one) used at run time: a local, a run-time parameter or result, a field of a run-time type, an allocation, a run-time generic argument, or `sizeof`/`alignof` of one | §3.2, §7.1 |
| E609 | `sizeof`, `alignof` or `meta.offset_of` of an abstract type (a type parameter) in a compile-time position (array length, `when`, `eval`, top-level `const`, pattern, proof term) | §7.1 |
| E610 | `embed` or `embed_str`: file not found or unreadable | §3.2, `spec/lib/meta.md` §5.4 |
| E611 | `embed` or `embed_str`: path outside the permitted roots (sandbox escape) | §3.2, `spec/lib/meta.md` §5.4 |
| E612 | `embed` or `embed_str`: the path is not a regular file (after following symlinks) | §3.2, `spec/lib/meta.md` §5.4 |
| E613 | `embed` or `embed_str`: file larger than `--embed-max` | §3.2, `spec/lib/meta.md` §5.4 |

- Lints are warnings with names instead of codes. `implicit_drop` reports a drop the compiler inserted at a join (borrow-checker.md §10.7); it is a note unless raised to `warn`. `safec --explain-drops` lists every inserted drop. Lints and their levels are listed in `spec/modules-and-tooling.md` §3.

### 15.3 Laws, proofs, and the gate
- A failure of a law, a contract, a satisfaction, or a proof takes its code from the E500 to E599 rows of §15.2. It carries the fields of FR-21.3: the law, the step, the span, the expected and observed terms, the facts and hypotheses in scope, and a suggested fix. A failure by running out of fuel is E600 and names the function and the steps used (§3.2).
- The gate is `--require=LEVEL`, with levels `proved`, `tested`, `assumed`, strongest first. The default is `tested`, so a default build accepts `proved` and `tested` obligations and rejects `assumed` ones; `--require=proved` enforces full formal proofs (including `decreases(e)` on iterative loops unfolded by laws). An obligation is below the gate when its own status or any status in its assumption set is weaker than LEVEL. A status of `open` or `failed` fails at every level (rules.md G.4.5, C.6).
- The exit status is 0 when every obligation meets the gate level, 1 when some obligation fails, is open, or is below the gate level, and 2 for input errors (rules.md D.2).
- A build with `--f-disable-boundscheck` (§4.3) prints `bounds checks disabled` as the first line of the report and of the `--judge` output. Every `proved` or `tested` status in it holds only for runs in which no index is out of range, and the report says so next to the gate level.
- `safec --judge` runs `judge`, a separate program that re-checks the core file. It prints `ALL PROOFS CHECK` when both checkers accept every `by proof` law (and, once implemented, every borrow certificate and every certificate of a statically discharged `requires`), and `SOME PROOFS FAIL` otherwise (rules.md D.3). A static `requires` discharge removes a run-time check, so `judge` re-checks it through a discharge certificate (rules.md C.3a, Q96); until that milestone the output lists such discharges as `main checker only`. `verdict` is only the result type of a checker; `judge` is the verification program.

## 16. Traceability

| Requirement | Sections |
|---|---|
| REQ-1 no preprocessor | 2.2, 3 |
| REQ-2 borrow checker | 4.2, 10.1, 10.4 |
| REQ-3 ownership tracking | 10.1 |
| REQ-4 liveness | 10.4 |
| REQ-5 conflict detection | 10.4 |
| REQ-6 lifetime constraints | 10.5 |
| REQ-7 move semantics | 9.2, 10.2, 11 |
| REQ-8 drop rules | 10.3 |
| REQ-9 unsafe boundary | 12 |
| REQ-10 lifetime annotations for pointer results | 9.3, 10.6 |
| REQ-11 constrained pointer operations | 4.2, 7.2, 7.3 |
| REQ-12 allocation mechanisms | 11 |
| REQ-13 closures | 4.6, 7.6, 9.5, 9.6 |
| REQ-14 match replaces switch | 8.4 |
| REQ-15 native string | 4.4 |
| REQ-16 growable arrays | 4.5, 11.6 |
| REQ-17 hashtable | 4.5, 11.6 |
| REQ-18 compile-time metaprogramming | 3.1 to 3.5 |
| REQ-19 compile-time results are syntax nodes | 3.5 |
| REQ-20 type constructors | 4.2, 4.8, 9.9 |
| REQ-21 compiler feedback | 3.2, 15 |
| REQ-22 generics and trait objects | 9.8, 9.9; `spec/generics.md` |
| REQ-23 arrays and slices | 4.3 |
| REQ-24 decisions needed by the cat example | 2.3, 4.2, 4.3, 4.8, 7.1, 7.2, 8.4, 8.5, 12.1, 13.1, 13.3 |
| REQ-25 evaluation order and expressions | 4.1, 4.8, 7.1, 7.5 |
| REQ-26 structured concurrency | `spec/concurrency.md` |
| REQ-27 error handling and library memory types | 4.3c, 14; `spec/errors.md`, `spec/memory.md` |
| REQ-28 modules and separate compilation | 2.1, 3.3; `spec/modules-and-tooling.md` |
| REQ-29 soundness of the safe subset | 4.4, 6.1, 6.4, 11.4, 12 |
| REQ-30 dynamic mode | `spec/dyn.md` |
| REQ-31 laws, contracts and proofs | 9.9, 15.3; `spec/rules.md` |
| design rule 5 C99 output | 0.3, 2.4 |

## Annex A. Decision log

Rows are ordered by ID: numbered `Q` rows first, then the named rows. A superseded row keeps its ID and names the row that replaces it; when two rows conflict, the later decision governs (Q115).

| ID | Topic | Decision |
|---|---|---|
| Q1 | computed `include` strings | allowed; evaluated at compile time |
| Q2 | include search order and forms | `include` (SafeC source) and `cinclude` (C headers) each take a bare or quoted form; the quoted form searches the including file's directory, then `-I`, then the system directories; the bare form searches `-I`, then the system directories. The normative statement is §3.3 (Search order). Zig's `@import` is not adopted, because it needs a build system. Absorbs Q39 and Q47 |
| Q3 | compile-time language | SafeC, possibly a subset, run by a built-in interpreter |
| Q4 | macros | typed compile-time functions returning `token`; string definitions are not part of the language |
| Q5 | `when` | may change how the code after it is parsed |
| Q6 | borrow end | last use; a drop at scope end counts as a use |
| Q7 | pointer results | a result that contains a borrow is tied to its source, by a named lifetime or by elision (Q76); a value, `own`, `ptr` or `gc` result holds no borrow |
| Q8 | pointer types | qualifiers are constructors (§4.2) |
| Q9 | borrows and lifetimes | `ref` and `mut` constructors; lifetimes are parameters `a: lifetime` |
| Q10 | closure capture | implicit; an explicit capture list is also allowed, written `(params) use [ ... ]` (Q107) |
| Q11 | closure environment | explicit storage per §11.1: non-escaping stack closures (`&((A) -> R)` / `^((A) -> R)`) and explicitly allocated escaping closures (`own((A) -> R)` / `gc((A) -> R)`) (§9.5, §11.5) |
| Q12 | `match` | replaces `switch`; a `default` arm is required for non-exhaustive matches and omitted for exhaustive `enum`/`bool` matches |
| Q13 | integer and float types | fixed-width names replace C's `int` and `char` |
| Q18 | declarations and FFI | `const` and `var` for bindings (Q31); `=>` for literals; `fn` with `-> R` for named functions; C-ABI integer types `c_*` in the prelude, distinct from the fixed-width types (Q66) |
| Q19 | primitive types | **Resolved and frozen (user approval, 2026-12-05).** Fixed-width integers `i8`–`i64`, `u8`–`u64` wrap on overflow; `f32`, `f64`, `bool`, `char` (Q117), `usize`/`isize` (Q69), `str(a)` (Q56), and the distinct C-ABI integer types `c_*` (Q66) are the primitive set. An unsuffixed float literal with no typing context is `f64`; context or an annotation makes it `f32` (§5). Further changes need the user's approval (`requirements.md` Appendix A) |
| Q20 | compile-time calls | no `@` at the call; `when` for conditionals; a name cannot be both runtime and compile-time. `@` appears only in `fn @` definitions (§1.5), so `include` is `fn @include` and is called `include(...)`; the checker domain is `lint`, with no `@` |
| Q21 | generics | superseded by Q99: a compile-time function (`fn @`) is a syntax macro that is run, not instantiated (I19); run-time generics are monomorphised generic functions, methods, structs and enums checked at definition (§9.8, `spec/generics.md` §1); templates are removed |
| Q22 | arrays and slices | `array(T, N)` and `[N]T`; `slice(a, T)` and `[]T`; range indexing; provable out-of-range is a compile error |
| Q23 | `cat` entry and externs | `fn main(argc: i32, argv: slice(_, ptr u8)) -> i32` with inferred lifetime; `unsafe fn` and `extern` blocks; `box`, `free`, `raw_ptr`, and `.len` builtins; auto-deref through borrows and pointers; `mut` to `ref` only through an explicit `&x` |
| Q24 | operators, loops, bounds | `&&` and `\|\|` short-circuit; `while`, range `for`, element `for`, C-style `for`; negative literal patterns; bounds checks on by default, disabled for the whole build by `--f-disable-boundscheck` (see Q59) |
| Q25 | slice literals | none; slices come only from range indexing of a place, including the whole-range forms `a[..]` and `^a[..]` (Q106) |
| Q26 | borrow expressions | `&x` is a shared borrow and `^x` an exclusive borrow (read "exclusive x"); the mode is written by the operator, not inferred from context. In type position the same characters are the sugar of Q28: `&T` is `ref(_, T)` and `^T` is `mut(_, T)` |
| Q27 | cast and borrow mode | `as` never changes a borrow's mode; a shared borrow cannot become exclusive by conversion |
| Q28 | builtin reference types | type names are `ref(_, T)` (shared) and `mut(_, T)` (exclusive); in type position `&T` and `^T` are sugar for them with the lifetime elided, and a named lifetime needs the constructor form `ref(a, T)` (§4.2); expressions are `&x` and `^x`; `ref_mut` is retired |
| Q29 | struct literals | omitted fields are zero-initialized, when their type is `Zeroable` (Q52) |
| Q30 | field borrows | a borrow of a struct field has the lifetime of the borrow through which the struct is reached |
| Q31 | bindings | `const` (immutable) and `var` (mutable) replace `let` and `let mut`, following Zig's variables; `const` names are also used for compile-time constants (§6.4) |
| Q32 | lowering of spike gaps | field access through pointers and borrows lowers to `->`; `raw_ptr` on arrays and slices; entry point builds the argv slice; pointer arguments to foreign functions are converted explicitly with `as`, since foreign signatures use the real C types (Q64); body-less declarations are link-time symbols; standard headers are chosen by the compiler from a table; `const` immutability is a language rule, not a C qualifier; `box` zeroes via calloc; integer `match` lowers to `switch`; indices of any integer type convert to size_t |
| Q33 | foreign functions | declared with `unsafe fn` or `extern` blocks; each foreign name has one C declaration, from a `cinclude`d header, the C99 standard header, or an emitted prototype (Q65); no POSIX header unless the program `cinclude`s it; variadic foreign functions use `...` (§13.3) |
| Q34 | pointer arithmetic, division, float-to-integer | pointer arithmetic on `ptr` requires `unsafe` (§7.3); division by zero and `MIN / -1` rejected when provable, otherwise trap (§7.1); float-to-integer out of range or NaN traps (§4.8, §14.2) |
| Q35 | string equality, zero-length arrays, variadic extras, integer literal bases, shift counts | `==` is not defined on `str` (contents comparison is a library function, §4.4); `[0]T` is a type with no elements, and indexing it is an error (§4.3; its one-byte C layout is Q68); extra variadic arguments must be `i32`, `u32`, `i64`, `u64`, `f64`, or a pointer after C default promotions (§13.3); an integer literal with a leading `0` is decimal, octal is written `0o` (§5); a shift count not below the operand width traps (§7.1) |
| Q36 | moves out of a struct | a field cannot be moved out of a struct; use of a field to move it is E002; `replace`, `take` and `swap` take a value out through a borrow of the field (Q78) |
| Q37 | moves through a borrow | moving out of a place reached through `ref` or `mut` is an error |
| Q38 | owned fields | a struct field whose type is not `Zeroable` (an `own(T)`, a borrow, `gc`, a function value, or an aggregate containing one) must be given in its literal (compile error otherwise); `box(T { ... })` takes the literal (generalised by Q52) |
| Q39 | include forms | superseded: merged into Q2 (§3.3) |
| Q40 | variadic functions | SafeC functions cannot be variadic; `...` is only a foreign declaration form |
| Q41 | struct release | freeing or dropping a struct releases its `own(T)` fields first, recursively, in reverse declaration order |
| Q42 | owner places | every value whose type contains `own(T)` or a type that satisfies `Drop` (Q75) is an owner; moving out of `a[i]` or `*p` is E002 |
| Q43 | assignment to a live owner | assigning drops the old value and takes the new one |
| Q44 | owned elements and declarations | an array element or declaration of a type that is not `Zeroable` must be given an initial value (generalised by Q52) |
| Q45 | include once | each resolved file is compiled and loaded once per program; a repeat include in one unit is a no-op (Q98) |
| Q46 | floats at compile time | floating-point values are outside the compile-time subset |
| Q47 | include and cinclude forms | superseded: merged into Q2 (§3.3) |
| Q48 | token parameters | a `token` parameter of a compile-time function receives the argument's syntax, unevaluated, so a run-time name in it stays a name at the splice; expr parameters are unevaluated too (§3.5); a compile-time function that needs a value calls `eval(expr)`. Example: `examples/print.sc` |
| Q49 | visibility and methods | `pub` is the only visibility keyword; top-level items are private by default; types follow the function rule; methods are declared as `fn Type.name(self: &Type, ...)`, `self: ^Type`, or `self: Type` (the receiver mode is the type; `&T` and `^T` are the sugar of §4.2) in the unit that declares the type, private by default; a method name must differ from its struct's fields; the call forms are `Type.name(&x)` and `x.name()` (rules.md H.5) (§6.6, §6.7, §7.5) |
| Q50 | tagged unions | an `enum` variant may carry a tuple payload; a value is a tag (`u8`, `u16`, or `u32` by variant count) plus a union of the payloads, with no niche optimisation; `match` copies copyable payloads, moves non-copyable payloads when matching an owned value by value (consuming the scrutinee), and binds payloads by `ref`/`mut` when matching `&s`/`^s`; plain enums keep their integer meaning and `as` converts them explicitly; `default` is required only on non-exhaustive matches and omitted when every variant is listed; lowered to a C struct with a tag member and a union member (§4.3b, §8.4) |
| Q51 | indexing | `x[k]` is defined through `Index(T, K, V)` (`get(&x, k)`, or `get(x, k)` when `x` is `ref(T)`; `get` returns `V` by value); `IndexRef` gives a borrow and `IndexSet` gives `x[k] = e`; arrays, slices, and hashtables get prelude satisfactions only (§7.1); place context and compound assignment refined by Q80 |
| Q52 | zero initialization | `Zeroable(T)` is a compiler-satisfied prelude requirement for types whose all-zero bits are a valid value: integers, floats, `bool`, `char`, `ptr`, slices, `str`, plain enums with a variant, and aggregates of those (a payload enum when its first variant is zeroable); `own`, borrows, `gc`, function values, closures and trait objects are not. Declarations without an initializer, omitted struct fields and array elements, and `box_zeroed(T)` (named `alloc_own(T)` before Q86, `alloc_zeroed(T)` before Q165) require it; zeroing anything else is a type error (§6.1, §4.3, §4.3a, §11.2). This closes null borrows and null owners in safe code |
| Q53 | mutable globals | reading, writing, or borrowing a top-level `var` is an `unsafe` operation (E401), because per-function borrow checking cannot see loans across calls and tasks may run concurrently; a top-level `const` must have a `Sync` type; safe shared mutable state is a `const` of a `Sync` interior-mutability type (`Atomic(T)`, `Mutex(T)`) with a constant initializer (§6.4, §12.3, §14.2) |
| Q54 | trait object modes | trait objects follow the borrow modes: `dyn_ref(a, R)` (shared, `Copy`, only `self: ref` operations callable), `dyn_mut(a, R)` (exclusive, not `Copy`, `self: ref` and `self: mut` operations), and `dyn_own(R)` (owned; `self: mut` needs a `var` binding, `self: own` consumes it; lifetimes and object safety per Q135); calling an operation the mode cannot supply is E003; a shared borrow never coerces to `dyn_mut` (`spec/generics.md` §5) |
| Q55 | GC roots and owners | a type containing `gc(U)` (GC-carrying, including `Dyn`) lives only in storage the collector scans: stacks and static data, `box` of a GC-carrying type lowers to the binding's traced uncollected allocation, and untraced arenas reject it (E013); `gc(T)` may not contain owners because the collector runs no finalisers (E013); `gc.new` allocates and `gc.from_box(own)` moves an owner into the collector; `gc` and GC-carrying types are neither `Send` nor `Sync` unless a thread-aware binding says otherwise (§11.4, §13.1) |
| Q56 | string lifetimes | `str(a)` is a shared byte view with a lifetime, like `slice(a, u8)`; `str` alone is `str(_)`; literals are `str(static)`, and `static` is the program-long lifetime; a non-literal `str` is made only from a borrow of its source (or in `unsafe` from a raw pointer); `Dyn` holds only `str(static)` or GC-owned text (§4.4, §1.4, `spec/dyn.md` §2) |
| Q57 | `Send` and `Sync` | structural prelude requirements satisfied by the compiler per the table of `spec/concurrency.md` §3; `Copy` implies neither; `ptr`, `gc`, GC-carrying types, `Rc` and single-threaded cells are not `Sync`; `Sync(T)` iff `Send(ref(_, T))`; trait objects carry the bound in their type (`dyn_own(R + Send)`); library types built on `unsafe` state thread safety with `unsafe satisfy Send/Sync` in their own unit; checked at `start`/`spawn` for moved values, captured borrows and the task result (§9.8, §14.2) |
| Q58 | unsafe hygiene | safety context is hygienic: tokens spliced with `$x` keep the safety context of the call site, and an `unsafe` block written in a quote covers only the tokens the quote wrote; an unsafe operation in spliced call-site tokens needs an `unsafe` block at the call site (§3.5, §12.2, §12.4) |
| Q59 | disabling bounds checks | `--f-disable-boundscheck` is kept as a whole-build option and is the one stated exception to "undefined only inside `unsafe`" (§0.2, §14.1); it removes only array, slice and `str` bounds checks, and the report of such a build says `bounds checks disabled`; per-access unchecked indexing is `get_unchecked` / `get_unchecked_mut` inside `unsafe` (§4.3, §12.3, §13.1, §15.3) |
| Q60 | small soundness gaps | the `argv` slice is built over a copy of C's `char **argv` with each pointer converted by value (§2.3); stack overflow is the one resource limit left to the platform (§14.2); producing an invalid value of a typed object (`bool`, enum tag, `char`, null or misaligned borrow or `own`) inside `unsafe` or by foreign code is undefined behaviour, and foreign values that may be invalid are received as integers or raw pointers and checked (§14.2); `setjmp`/`longjmp` are restricted as in `spec/errors.md` §5; untagged `union` fields may not contain borrows, `own`, `gc`, closures or trait objects (`spec/generics.md` §3) |
| Q61 | C99 conformance target | output is *conforming* C99 for two's-complement, IEEE-754 targets, not *strictly conforming* (C99 §4p5 excludes every non-C99 library call). Three portability tiers: core SafeC (no foreign functions, no `cinclude`, no libsafec platform binding) depends on no unspecified, undefined, or implementation-defined behaviour beyond the target assumptions and §14.3 layout; foreign code is as portable as the C it calls; libsafec platform bindings (GC, threads) are as portable as the binding (§0.3; requirements design rule 5) |
| Q62 | concurrency lowering | generated code stays C99: `scope`, `start`, `spawn`, `join`, `cancel`, timeouts, and `Mutex`/`RwLock`/`Atomic`/`Channel` lower to calls into the libsafec thread binding, whose interface header is C99 and whose opaque storage types have binding-fixed size and alignment; the binding may use C11 `<threads.h>`/`<stdatomic.h>`, POSIX threads, or another platform API internally; programs that use concurrency are in the platform-binding tier (Q61); an optional inline-C11 output mode is outside design rule 5 and reported (`spec/concurrency.md` §1, §5; §0.3) |
| Q63 | layout pragmas | `pragma(align(N))` and `pragma(packed)` are written immediately before a `struct` declaration. `align(N)` with `N` at most the largest C99 standard alignment lowers in core C99 through a leading `union` member; larger `N` and `packed` lower through the platform layer (`_Alignas`, attributes), are outside design rule 5 for that declaration, and are listed in the build report; a target with no packing mechanism rejects `packed`; safe borrows of `packed` fields are errors; inline `asm` is the third target extension, handled the same way (`spec/memory.md` §3; §0.3, §14.3) |
| Q64 | foreign signatures | a foreign declaration states the C function's real prototype: the C type mapped from each SafeC parameter and result type must be compatible (C99 6.2.7) with the C definition on every target; platform-sized C types are written with the `c_*` types (Q66), which lower to exactly the named C type (`int`, `size_t`, `char`, ...), never with fixed-width types; pointee qualifiers are written (`ptr const c_char` is `const char *`, `ptr const void` is `const void *`); `ref(_, T)` lowers to `const T *`; no cast is inserted at calls, and other types are converted with `as`; a mismatch with the C definition is undefined behaviour (§13.2, §13.3) |
| Q65 | foreign declaration sources | every foreign name has exactly one C declaration in the output, from one source in this order: (1) a `cinclude`d header, which the output `#include`s in the same form and order and which also supplies its structs, enums and typedefs (nothing is re-emitted; a hand-written SafeC declaration must match the header's translation, else E402); (2) the C99 standard library, whose header is included and whose prototype, held in a compiler table, the SafeC declaration must be compatible with (else E402); (3) otherwise one prototype emitted from the SafeC signature. The output includes no other headers beyond those the generated code needs (§3.3, §13.3) |
| Q66 | C-ABI integer types | `c_char`, `c_int`, `c_long`, `c_ssize` and the other `c_*` names are distinct primitive integer types declared in the prelude, not aliases: none is equal to a fixed-width type or to another `c_*` type on any target, so type-checking is target-independent; width and `c_char` signedness are the target's (§14.3); arithmetic, bitwise, shift and comparison operators apply within one `c_*` type; conversion is by `as`; integer literals must fit the C99 minimum range of the type; prelude-only satisfactions (§4.1, §13.2, rules.md G.4.0) |
| Q67 | `cinclude` configuration and macros | `cinclude` translates a header for the same target, predefined macros, `-D`/`-U` and `-I` as the C compiler that compiles the output, and the build report records that configuration; an object-like macro whose expansion is an integer constant expression becomes a typed `const` of the SafeC type of its C type, with the target's value; a single string literal becomes a `const` of type `str(static)`; every other macro (floating, run-time values such as `errno` and `stdin`, function-like) is not translated, naming it is an error that points to the libsafec wrapper; libsafec provides `errno()`/`set_errno` and the standard stream accessors (§3.3, §13.4) |
| Q68 | zero-length array layout | `[0]T` has no elements but is not zero-sized: it lowers to a one-member `uint8_t` struct, so as a variable, field, element or allocation it occupies one byte of padding with that struct's size and alignment (`sizeof` 1), and `box_zeroed([0]T)` never makes a zero-size request; `[0]T` is not C-ABI compatible, so a struct containing one is not passed by value to foreign code, and it does not model a C flexible array member (§4.3, §13.3, §14.3) |
| Q69 | lengths and sizes | `usize` and `isize` are core primitive integer types lowering to `size_t` and `ptrdiff_t`, distinct from the fixed-width types and from the `c_*` types; `.len` of arrays, slices and `str` is `usize` and the C slice struct holds a `size_t` length; indices may have any integer type and are bounds-checked by value; `usize`/`isize` are also the foreign-boundary types for `size_t`/`ptrdiff_t`, replacing `c_size` and `c_ptrdiff`; width is the target's, literals must fit the C99 minimum range (§4.1, §4.3, §4.4, §13.1 to §13.3, §14.3) |
| Q70 | C names | foreign names, `cinclude`d declarations, `main`, and `pub extern "C" fn name(...) { ... }` exports keep their exact C name (an export name may not be a C keyword, a reserved identifier, or begin with `sc_`, else E402); every other emitted entity is mangled as `sc_` plus a reversible length-prefixed path with kind tags (`U` unit path, `F` function/const/var, `T` type, `M` method, `H` helper, `G...E` generic arguments), replacing the `TypeName_method` rule; locals, parameters, labels and fields keep their name unless it is a C keyword, reserved identifier, `sc_`-prefixed, or a name defined by an included header, in which case it is emitted as `sc_X` plus the name; `safec --demangle` reverses mangled names (§2.1, §6.6, §6.8) |
| Q71 | linkage of instantiations | every instantiation of a generic function or method, and every monomorphised copy of an inferred private polymorphic function, is emitted as a `static` C function in each translation unit that uses it (never external linkage, so no link-time clash); generic type instantiations and helper types are emitted in each unit with identical mangled tags and members (compatible C types across units); equality of function pointers to one instantiation across units is unspecified; an implementation may share copies when meaning is unchanged (§6.8, §7.1; `spec/generics.md` §1) |
| Q72 | floating-point evaluation | each `f32`/`f64` operation is one IEEE 754 operation of its type, round to nearest; output emits `#pragma STDC FP_CONTRACT OFF`; a target with `FLT_EVAL_METHOD` other than 0 is refused (an opt-in accepting it is outside design rule 5 and reported); SafeC never changes the floating-point environment and foreign or `unsafe` code must restore it; float division by zero gives the IEEE result; NaN sign and payload are unspecified (§4.1) |
| Q73 | C99 library table | the table of Q65 source 2 is the library artefact `prelude/c99.sc`: one SafeC foreign declaration per function of C99 clause 7, with its header, as `cinclude` (Q67) would translate it; no entries for macro-only or special forms (`setjmp`, `longjmp`, `va_*`, `assert`, `errno`, `<tgmath.h>`); `restrict` dropped; used only to check declarations and choose the header, never emitted; named with its SHA-256 in the build report (§13.3) |
| Q74 | foreign types | `cinclude` keeps C typedef names and translates tags to `struct_X`/`union_X`/`enum_X`, emitting the exact C names; a complete C aggregate whose members all map is a transparent foreign aggregate (fields, by-value, C size); an incomplete or unmappable C type (`FILE`, bit-fields, flexible array members) is opaque: only behind `ptr`/`ptr const`, no size, fields, values or `Zeroable`; `extern "C" { type NAME; }` declares an opaque type by hand (emitted as `struct NAME;` unless a header or the C99 table declares it); an `[N]T` field (`N >= 1`) of a C-ABI-compatible struct lowers to the C array member `T f[N]` (§4.3, §13.3, §13.4) |
| Q75 | destructors | prelude requirement `Drop(T) { fn drop(self: mut(T)); }`, satisfied only in the type's unit; a type that satisfies it or contains one needs a drop and is an owner: move-only, not `Copy`, not `Zeroable`; released once at scope end, on overwrite or by the builtin `drop(x)`, own `drop` first then fields in reverse declaration order; `drop` is never called by name, cannot move out of `self`, and a trap in it aborts; such types are rejected inside `gc(T)`, arenas and unions; `own(T)` and `dyn_own` run the drop before freeing; abstract `T` in generics is treated as needing a drop; static globals are never dropped (Q143) (§9.8, §13.1, `spec/borrow-checker.md` §10.1, §10.3) |
| Q76 | interprocedural lifetimes | lifetime parameters are implicit at calls and solved per call; outlives bounds `b: lifetime + a` and implied bounds from well-formed types; region subsumption with per-constructor variance (`ref`, slices, `str`, `dyn_ref` covariant; `mut`, `slice_mut`, `dyn_mut` invariant in the pointee; `ptr` invariant; functions contravariant in parameters) is the only subtyping; bodies are checked against signature lifetimes, and borrows stored through `mut` parameters must outlive the place's region; Rust-style elision (one borrow parameter, or `self`); `own`, `ptr`, `gc` and value results name no lifetime (§4.8, §9.3, `spec/borrow-checker.md` §10.6, §10.12) |
| Q77 | Copy list and exclusive views | `Copy` covers primitives, `ptr`, `gc`, shared views (`ref`, `[]T`, `str(a)`, `dyn_ref`), capture-free function values, shared stack closures, GC closures, and aggregates of `Copy` parts; `own`, exclusive views (`mut`, `slice_mut`, `dyn_mut`), mutating and owned closures, `dyn_own` and `Drop` types are not; a non-Copy use moves, except that an exclusive view passed directly as a call argument to a parameter of the same exclusive type is implicitly reborrowed for the call (§9.8, `spec/borrow-checker.md` §10.2, rules.md G.4.0) |
| Q78 | prelude `Option` and `Result`, `take`, `replace` | the prelude declares `enum Option(T: type) { None, Some(T) }` and `enum Result(T: type, E: type) { Ok(T), Err(E) }` (§4.3c); their four variants are in scope unqualified everywhere and the qualified forms are also accepted, while variants of every other enum stay qualified, and no user item may be named `None`, `Some`, `Ok` or `Err`; `Option(T)` is `Zeroable` for every `T` (zero is `None`) and `Result(T, E)` when `T` is; builtins `replace(dst: mut(T), v: T) -> T` and `take(dst: mut(Option(T))) -> Option(T)` move a value out of a place without a hole, alongside `swap` (§13.1, borrow-checker.md §10.2); `spec/errors.md` uses this definition |
| Q79 | `defer` checking | a `defer` statement creates no loan and moves nothing where it is written; its body is type-checked there but its ownership and borrow effects are checked as if inlined on each exit edge of its block where it runs, at its LIFO position among that block's drops; its loans live only during the body; a place it uses that is `Moved`/`Freed` on such an edge is E002 at the `defer`; an owner it moves or releases is not dropped again; edges are split per path instead of using run-time flags (§8.8, `spec/control-flow.md` §1, borrow-checker.md §10.3, §10.12) |
| Q80 | indexing signatures and place context | `Index.get`, `IndexRef.get_ref`, `IndexMut.get_mut` and `IndexSet.set` have the signatures of §7.1 (each read requirement has `has` and a `requires(has(...))`; `set` inserts or replaces); shared and exclusive place context propagates inward through `.f`, `[k]` and `*`, so the base of a place is never copied in an exclusive context and `x[i][j] = e` writes through `get_mut`; a read-only place may fall back to `Index` on a `Copy` element when `IndexRef` is missing, a write never falls back (E505); `x[k] = e` uses `IndexSet`, else `*get_mut(...) = e`; `x[k] op= e` uses `get_mut`, else `get` plus `set` with a `Copy` key evaluated once; a `has` check runs only when the `requires` is not discharged statically and may be fused for prelude satisfactions (§7.1, rules.md B.7) |
| Q81 | evaluation order and two-phase borrows | every expression is evaluated left to right with no unspecified order: callee, receiver, arguments; base then key; for assignment the place subexpressions, then the right-hand side, then the store (the old owner value is dropped after the right-hand side and before the store); compound assignment evaluates its place once; literals in written order. An exclusive borrow the compiler forms for a call (a `self: mut(T)` receiver adjustment, the `^x` of an indexing desugaring, the implicit reborrow of an exclusive view argument) is reserved when formed, checked as shared until the call, and activated at the call; `v.push(v.len)` is accepted, `v.push(v.pop())` and `v.push(&v[0])` are E001; a user-written `^x` is active at once (§7.5, `spec/borrow-checker.md` §10.4, §10.12, rules.md C.3a) |
| Q82 | static drop elaboration at joins | an owner that is `Owned` on some incoming edges of a join and `Moved`/`Freed` on others is no longer an error: the compiler inserts a static drop of it on each `Owned` edge (after that edge's scope drops and `defer` blocks, before the join) and the owner is `Moved` after the join. No run-time drop flag exists. A live loan on that edge is E001; a later use is E002 naming the inserted drop; the loop header is such a join, so moving an outer owner inside a loop body without reassigning it is still E002. Each inserted drop is a note (lint `implicit_drop`), and `safec --explain-drops` lists all drop points (`spec/borrow-checker.md` §10.7, §10.12; §9.2; FR-8.2) |
| Q83 | block values, literal range, `as` conversions, array lengths | a block in value position ends in a tail expression (no `;`), evaluated before the block's drops and `defer`s; a diverging block needs no tail; statement-position blocks have no tail (§8.2, §7.7). An integer literal that does not fit its final type, after inference and the `i32` default, is an error (§5). `as` performs exactly the conversions of the §4.8 table: integer to integer wraps modulo 2ⁿ, integer to float and `f64` to `f32` round to nearest, float to integer truncates and traps on NaN or overflow, `char` to integer gives the scalar value, integer to `char` traps when invalid, plain enum to integer is an error when the target cannot hold every variant, integer to enum is not an `as` conversion; the lowering avoids every C99 implementation-defined or undefined conversion. In the type of a run-time value an array length must have a compile-time value: no variable-length arrays (§4.3, rules.md G.5.1) |
| Q84 | overloading and closure captures | there is no overloading: a name denotes one function per scope and one method per type, and calls are never resolved by argument types; several argument types are handled by a generic function constrained by a requirement (§6.3; `Dyn.from` uses `IntoDyn(T)`, `spec/dyn.md` §2.3); captures follow the closure kind: shared stack closures capture by shared borrow, exclusive stack closures capture written places by exclusive borrow and the rest by shared borrow, owned and GC closures capture by value (copy or move); an explicit capture list uses `x` (by value), `&x` and `^x`, names every used outer variable, and must agree with the kind (§7.6, `spec/borrow-checker.md` §10.6) |
| Q85 | iterator protocol | `for x in e` over anything but a range, array, slice or `str` uses the prelude requirements `Iterator(I, T)` (`next(self: mut(I)) -> Option(T)`) and `IntoIter(C, I)` (`into_iter(c: C) -> I`), each satisfied at most once per iterated type so the item type is determined; `e` is evaluated once and the loop desugars to a `while` over `next(^it)` with `Some(x)` binding the item; `for x in c` consumes a non-`Copy` `c`, `for x in &c` and `for x in ^c` use the satisfactions for `ref(a, C)` and `mut(a, C)`, and the iterator's borrow of `c` lasts the whole loop (E001 on conflicting use); an iterator `for` does not pass the termination check unless it carries `decreases(e)` (§8.5, §9.7, rules.md C.4, G.4.2) |
| Q86 | runtime: `goto`, traps, allocation names, prelude names | a `goto` that leaves blocks runs their owner drops and executed `defer` blocks as `break` does, and may not jump backward over an owner declaration or `defer` statement of the label's block (§8.6); a trap writes `file:line:col: trap: kind` to standard error with `fputs` and calls `abort()`, with no drops or defers after it, and cannot be caught in static SafeC (§14.4); allocation has a value form `box(expr)` and a type form `box_zeroed(T)` (likewise `gc.new(expr)`, `gc.zeroed(T)`), both aborting on failure, with non-aborting `try_box(expr) -> Result(own(T), T)`, `try_box_zeroed(T) -> Option(own(T))` and `gc.try_new(expr)` (§11.2, §11.4); builtins, prelude types, requirements and variants are prelude names that no item or hand-written foreign declaration may take, a C function with such a name (C `free`) is reached only through `use c = cinclude(...)`, and the C99 library table brings no name into scope (§13.1) |
| Q87 | standing of `spec/rules.md` | `spec/rules.md` parts B, C (including C.3a), D, F, G, H and I are normative, with the same standing as `spec/borrow-checker.md`; part E (verifier design and build order) and Annex S are informative; the item forms, proof terms, status words, prelude rule, checker phases and report format are decided, not proposals; for laws, contracts, satisfactions, proofs and the checker the more specific rule in `spec/rules.md` governs, and any disagreement with this document is a defect; the C.3a `requires` discharge (rules.md D.1 phase 5) runs after borrow checking because it reads the borrow checker's loan and raw-pointer events (§9.9, rules.md A, D.1) |
| Q88 | Q-P1 option labels | editorial: in rules.md G.1 option B is dependent types (values in types, including the prelude existential pair of G.4.7) and option C is first-order propositions plus existentials only; every reference to "Q-P1 option B" (rules.md A, G.0, G.3, G.5, I.1; this Annex) means dependent types; the decision is unchanged (rules.md G.1) |
| Q89 | contract purity | `requires` and `ensures` expressions, and every function they call transitively, are contract-pure: no `unsafe`, foreign calls, allocation, writes outside their own locals, `var` globals, reads of interior-mutable places, `start`/`spawn` or I/O (shared borrows of parameters and floats are allowed; contract-purity is weaker than C.5); a violation is E513; so a statically discharged `requires` can drop its run-time check without changing behaviour. A run-time `requires` check runs after the callee, receiver and arguments are evaluated and two-phase loans activated, before the body; a trap while evaluating it counts as a failed `requires`; `ensures` is never checked at run time (§9.9, rules.md B.4) |
| Q90 | termination of mutual recursion | the structural termination check (rules.md C.4) on run-time functions that a proposition or type argument unfolds runs on strongly connected components of their call graph: a recursive component passes when a common measure exists (one parameter position per member, of one kind; every call between members passes a smaller or unchanged argument there, and every call cycle contains a smaller step); a component that fails records one assumption `termination of {f1, ..., fk}` in every law that unfolds a member; `judge` recomputes the components; mutual recursion among proof defs stays an error; `n - 1` is a smaller step for a signed `n` under the fact (`n <= 0`, false) (§9.7, rules.md C.4, C.6) |
| Q91 | loops in proofs and the `judge` core | a `while` or C-style `for` in a function that a proposition unfolds is unfolded by the normaliser iteration by iteration over the locals it assigns, and is stuck when its condition is neutral; the `judge` core file gains local `var`, assignment to locals, `while` with its measure (C-style `for` desugared), `break` and `continue`, so such functions are re-checked by `judge`; `decreases(e)` must be unsigned and is verified, never trusted, by three structural patterns on every iteration path (`v = v - 1` under `v != 0`; `n - i` with `i = i + 1` under `i < n` and `n` unchanged; `v = v / k` for a literal `k >= 2` under `v != 0`); a measure outside them records `termination of f` and the report says `decreases not verified`; `judge` re-verifies the measures (rules.md C.3, C.4, D.3, G.4.2) |
| Q92 | `sample(n)` test inputs | `by test(sample(n))` inputs come from a normative generator (rules.md B.2): SplitMix64 per obligation, seeded with the build seed (`0x5AFEC0DE5AFEC0DE`, or `--test-seed=N`) XOR the FNV-1a hash of the obligation's qualified name; values are drawn in parameter and field order by fixed per-type rules (integers from the low bits, `char` skipping surrogates, enums by variant index, slices and `str` with length up to `Lmax`, default 16); integer boundary values (`0`, `1`, `-1`, `MIN`, `MAX`) come first; the report and core file record seed, `Lmax` and target widths, so any run reproduces the inputs |
| Q93 | `eq` name clash | `eq(T, a, b)` stays the prelude proposition constructor (rules.md B.1); the `Eq(T)` requirement operation behind `==`/`!=` is named `equals(a: ref(T), b: ref(T)) -> bool` (`spec/generics.md` §4; borrowed operands since Q140); a requirement operation is always reachable as `R.op` (`Eq.equals`, `Ord.lt`) and must be written so when its bare name is ambiguous in scope; the Step-4 type-equality obligation is named `TyEq` (`spec/type-inference.md` §3) |
| Q94 | partial and total orders | `==`/`!=` resolve through `PartialEq(T)` (`equals`) and `<`, `<=`, `>`, `>=` through `PartialOrd(T)` (`lt`, `le`; `>`/`>=` swap operands; `le` is never derived from `lt`); `Eq(T)` and `Ord(T)` add only laws (reflexive/symmetric/transitive; irreflexive/transitive/`le_total`) over their prerequisites, written `requirement Ord(T: type) where PartialOrd(T), Eq(T)` (the `Eq` prerequisite and the law `lt_equals` are Q140); `f32`/`f64` satisfy only `PartialEq`/`PartialOrd` with IEEE semantics, so `where Ord(T)` rejects floats; the prelude has float `max` and `total_lt` methods (Q93 operations now belong to `PartialEq`/`PartialOrd`; `spec/generics.md` §4, rules.md B.3) |
| Q95 | satisfaction placement | a satisfaction `satisfy R(T1, ...)` is legal in the unit that declares `R` or in the unit that declares the head type of `T1` (orphan rule; the head is found by peeling transparent wrappers such as `ref` and `own`, Q138), otherwise E507; user requirements may therefore be satisfied for primitives and library types in their own unit, while prelude requirements are satisfied for primitives only in the prelude; `Drop`, `unsafe satisfy Send/Sync` and methods stay in the type's unit; C1 is checked per unit (import cycles are errors) and again at link time; `Iterator` and `IntoIter` allow one satisfaction per first argument (rules.md G.4.0, H.2, H.3; `spec/dyn.md` §2.3) |
| Q96 | `judge` and static `requires` discharges | every call whose `requires` the C.3a judgment discharges statically (no run-time check emitted) gets a discharge certificate in the core file: the derivation tree, each fact's term, value, origin and formation point, keyed to the function's borrow certificate CFG, which now also records loan events, assignments and `unsafe` regions; `judge` re-derives the judgment and checks on every CFG path that no invalidation rule drops a fact used; a rejected certificate fails the `--judge` build with E509; milestone M15, until which the output marks discharges `main checker only` and C.3a stays in the trusted base (§9.9, §15.3, rules.md C.3a, D.3, G.4.3; borrow-checker.md §10.12) |
| Q97 | generic satisfactions and overlap | a satisfaction may take compile-time parameters, `satisfy(T: type) R(Vec(T)) where P(T) { ... }`, each occurring in the argument list; its body is checked once with abstract parameters, `by proof` laws parametrically and `by test` laws per instantiation used; two satisfactions of one requirement overlap when their argument tuples unify with parameters renamed apart (ignoring `where` clauses and lifetimes) and are E506; there is no specialisation or negative reasoning; dispatch matches at most one candidate and checks its `where` clause, failing with E505 without fallback, and a cyclic resolution is E505; a satisfaction whose first argument has no declared head type is legal only in the requirement's unit (rules.md B.5, H.2, H.3, H.4) |
| Q98 | units and modules | every `.sc` file is a module and a unit, compiled once to a C file and an interface; `include(file)` imports the module's `pub` items unqualified and `use name = include(file)` qualified, with no textual or declaration merging; interfaces export `pub` signatures, the checked bodies of `pub` generics, `fn @` and C.5-pure functions, all satisfactions with full argument tuples, and `pub` laws with status; import cycles are errors; each file is loaded once per program; cross-unit checks (coherence, `pub` C names) run at link over interfaces; a law, its proof def and the bodies it unfolds are in its unit or exported in an interface (§2.1, §3.3, rules.md B.2, H.3) |
| Q99 | one generics mechanism | run-time generics are monomorphised generic functions, methods, structs and enums with `T: type`, `a: lifetime` and `const n` parameters, checked once at definition against their `where` clauses (E512) and instantiated per distinct concrete argument tuple (Q71, Q98); an instantiation reports only constraint failures (E505, E500) and G.5 comparisons; `fn @` is a syntax macro, not a generics mechanism; templates (`quote(...) {{ ... }} where ...`) are removed and their uses become generic functions (§3.5, §9.8, `spec/generics.md` §1, `spec/type-inference.md` §2, §5) |
| Q100 | inferred parameter modes | an omitted or hole-only (`_`) parameter or return type of a private `fn` is inferred only to a plain value type; a type whose outermost constructor is `own`, `ref`, `mut`, `slice`, `slice_mut`, `str`, `ptr`, `gc`, a trait object or a function type is never inferred and its absence is an error asking for the mode; holes inside written constructors (`ref(_)`, `^[]_`, `own(_)`) are inferred freely; inferred results with borrows follow elision or E010; local bindings and closure parameters are exempt because the mode is written at the expression (design rule 2; §6.1, `spec/type-inference.md` §2, §5) |
| Q101 | dynamic files | dynamic mode is declared per file by `pragma(dynamic);` as its first item; there is no `--dynamic` compiler flag, so the same source always has the same meaning; the REPL and `safec run` on a script with no pragma line behave as if it were present; list and map literals are written `list[e1, ...]` and `map{ k: v, ... }`, and `list` and `map` are reserved words only in dynamic files; bare `[...]` and `{...}` never form these literals; `json.lit` (Q141) parses its own compile-time string argument and works in static files (`spec/dyn.md` §1, §3, §5) |
| Q102 | building and linking | `safec compile` checks one unit and writes its C file and interface; imports read interfaces, and a missing or stale interface (source hash or the hash of an interface it read has changed) is compiled first or reported, never used; `safec build` compiles the import closure of `main` and links it; linking runs the program checks over all interfaces (coherence and overlap, determining requirements, unique external C names, law body hashes across units, prelude hash, gate over the whole program) and a conforming implementation produces no executable when one fails; exit status per rules.md D.2 (§2.1, §2.2, `spec/modules-and-tooling.md` §5) |
| Q103 | struct literals in conditions | in condition position (the condition of `if`/`else if`/`while`, the scrutinee of `match`, the iterated expression of `for x in e`) a `{` after a name, qualified name or call at the top level opens the block and never a struct literal; a struct literal there is written in parentheses; parentheses, brackets and argument lists lift the rule; keyword-led `map{ }` and `match` guards are unaffected (§4.3a, §8.3, `spec/grammar.md`) |
| Q104 | operator precedence | §7.1 is the complete precedence table, levels 1 to 11: postfix (calls, index, range index, field, struct literal, `?`); prefix; `as` (order of levels 2 and 3 revised by Q134); `*` `/` `%`; `+` `-`; shifts; bitwise; comparison (non-associative); `&&`; `\|\|`; `or` (non-associative, loosest). `&&` binds tighter than `\|\|`, as in C. Ranges are not operators: they appear only in range indexing, range `for` and range patterns, with level-10 bounds. Assignment and compound assignment are statements with no value and cannot be chained (§7.1, `spec/grammar.md`, `spec/errors.md` §2.3) |
| Q105 | mixed bitwise operators | `&`, `^` and `\|` share level 7 above comparison (`x & MASK == 0` is `(x & MASK) == 0`); a chain may repeat one bitwise operator but mixing two of them without parentheses is an error whose fix gives the C grouping, so ported C code cannot silently change meaning (§7.1, `spec/grammar.md`) |
| Q106 | range indexing and array-to-slice | `a[lo..hi]` (shared, `slice`) and `^a[lo..hi]` (exclusive, `slice_mut`) are borrow forms on a place, not operators on a value: `^a[5..8]` is never `^(a[5..8])`, and `&a[lo..hi]` equals `a[lo..hi]`; the base must be a place (or an expression of type `slice`, `slice_mut` or `str`, Q139). The whole of an array or slice is `a[..]` / `^a[..]`; `as` never converts arrays or slices, and the `slice(_, arr)` and `a as []T` forms are removed (§4.3, §4.8, §7.1) |
| Q107 | capture list syntax | an explicit capture list follows the parameter list as `(params) use [x, &y, ^z] [-> R] => body`; the former prefix form `[x] (params) => ...` is removed because it collided with array types such as `[N](A) -> R`; `use` here is a contextual use of the reserved word, recognised only directly after a closure parameter list; a leading `[` always begins an array type or literal (§7.6, §9.5, `spec/borrow-checker.md` §10.6) |
| Q108 | tuples | a tuple has two or more elements: `(A, B)` is a tuple type unless `->` follows (then a function type), `(e1, e2)` a tuple expression unless `use`, `->` or `=>` follows (then closure parameters); `(T)` and `(e)` are parentheses, and there are no 1-tuples and no unit tuple (`void` is the empty result); fields `t.0`, `t.1`; `const (a, b) = e;` and `var (a, b) = e;` destructure, with `_` to skip; tuple patterns in `match`; `Copy`, `Zeroable`, `Send`, `Sync` and drop structurally; lowered to a C struct with members `_0`, `_1`, ... (§4.3d, §4.6, §6.1, `spec/errors.md` §4) |
| Q109 | types as arguments | an argument that reads as both a type and an expression (`&X`, `^X`, `(A, B)`, a bare name, `name(args)`) is parsed as a neutral term and elaborated in the kind of the parameter it binds to (type, `const`, value, or a `fn @` syntax category); the callee is always known because there is no overloading; a generic call gives all its type and `const` arguments as leading arguments or none (inferred), chosen by argument count, and lifetimes are never passed; an argument of the wrong kind is an error naming the expected kind (§4.2, §9.8) |
| Q110 | `when` and `quote` | both are reserved special forms with their own syntax, not prelude compile-time functions: `when (const_expr) block [else (when | block)]` at item, statement or expression level (else required in expression position), with an untaken branch lexed as a balanced token tree but not parsed or resolved; `quote { token_tree }` in compile-time code, parsed in the category of its expected type; no `quote(...) {{ }}` form remains (Q99, FR-22.6 withdrawn) (§1.4, §3.1, §3.4, §3.5) |
| Q111 | pragma placement | a pragma is a directive with a fixed placement: file pragmas (`pragma(name);` as the first item: `dynamic`) and item pragmas (`pragma(name)` immediately before the item: `comptime_type_args` before a type constructor's definition, which names the constructor it opts in; `packed` and `align(N)` before a `struct`); wrong placement, wrong target, duplicate or unknown pragma is an error; pragmas are not inherited (§3.1, §4.2; rules.md G.5; `spec/memory.md` §3) |
| Q112 | keywords and duration literals | one reserved-word list with one meaning per word: `type` (aliases, `extern "C" { type NAME; }`, the kind `T: type`), `union`, `defer`, `use` (imports and capture lists), `test` (`by test(D)` and the item `test "name" { ... }`), `asm` (unsafe-only inline assembly, a target extension), `static` (lifetime), `when`/`quote` (special forms), `scope`/`start`/`spawn`/`or`; contextual words are recognised only in listed positions (`requirement`, `satisfy`, `law`, `requires`, `ensures`, `by`, `old`, `decreases`, `where`, `timeout` after `scope`, `list`/`map` in dynamic files, `pragma` and pragma names); a duration literal is a decimal integer immediately followed by `ms`, `s`, `m` or `h`, a `u64` count of milliseconds that must not overflow; no other letters may follow a numeric literal (no integer suffixes) (§1.4, §5; `spec/concurrency.md` §2) (the phrase "`sizeof` is the only reserved word with no meaning" is withdrawn by Q146; `exists`/`forall` are contextual, Q151) |
| Q113 | splice token `$` | `$name` (no space) is the only splice form, valid only inside a `quote` token tree; `name` must be a token or compile-time constant parameter or `const` of the enclosing `fn @`; `$` elsewhere or not followed by an identifier is an error; no `$(expr)` form; `$` has no other meaning, so no escape exists (§1.5, §3.5) |
| Q114 | full grammar | the complete lexical and syntactic grammar is `spec/grammar.md`, normative for syntax only; it replaces the `cat.sc` subset of Annex C; semantic rules (kinds, placement, `unsafe`-only forms) stay in this document and reject forms the grammar accepts (Annex C) |
| Q115 | normative companions and open items | `borrow-checker.md`, `rules.md`, `type-inference.md`, `generics.md`, `control-flow.md`, `errors.md`, `memory.md`, `concurrency.md`, `dyn.md`, `modules-and-tooling.md` and `grammar.md` are normative for their areas, and this document states each area in one line with a pointer; a disagreement is a defect, resolved by the later Annex A decision; stale TBD and Library markers are replaced by those pointers (union and type aliases, generics, run-time dispatch through `dyn_*`, patterns, `defer`, `Vec`/`Map` (Q15, Q16), `Rc`/`Arc`, arenas, `volatile` builtins, JSON diagnostics, Q14 bytes encoding); `impl` blocks are not part of the language; Annex B lists only Q17, raw strings, `sizeof`, typed memory and libsafec binding names (raw strings are settled by Q141 and `sizeof` by Q146) (§0, §4.5, §4.7, §6.5, §6.7, §11.1, §11.3, §13.1, §15.1, Annex B) |
| Q116 | diagnostic catalogue | one code table in §15.2 with fixed ranges: E0xx ownership and borrows, E1xx lexical and syntax, E2xx names, modules, imports and pragmas, E3xx types and inference, E4xx `unsafe`, FFI and building, E5xx laws, contracts, proofs and the gate, E6xx compile-time evaluation; codes in use keep their numbers (E511 is legacy in the E5xx range); every diagnostic the spec names has a code (E017, E018, E100–E114, E200–E210, E300–E314, E403–E406, E514, E600–E605); lints are named warnings (`implicit_drop`) without codes; `spec/modules-and-tooling.md` §3 refers to §15.2 |
| Q117 | `char` and the primitive table | the SafeC `char` is a Unicode scalar value lowered to `uint32_t`, never C's `char`; C `char` is `c_char` (§13.2); the §4.1 table lists `char`, `str(a)` (a pointer-and-length struct laid out like `slice(a, u8)`) and the `c_*` types with their lowering (§4.1) |
| Q118 | expansion order | steps 3 and 4 of §2.2 run on demand: an expansion that needs a type checks that item first; generic bodies are checked once; a demand cycle is E606; results are spliced in source order (§2.2) |
| Q119 | float constants | a float constant expression (float literals, translated float macros, other float constants, unary `-`, `+ - * /` in one float type, `as` between floats or from an integer constant) is folded by the compiler with the IEEE semantics of §4.1, not by the interpreter; it may initialize top-level `const`/`var` of float type; it may not reach compile-time code, `when`, types, patterns, array lengths or propositions (E603); `cinclude` translates constant float macros (`double` to `f64`, `float` to `f32`) (§3.2, §3.3, §6.4) |
| Q120 | `const(T)` | `const` is a type constructor only as a raw-pointer pointee: `ptr(const(T))` (`ptr const T`) lowers to `const T *`; writing through it is E003 even in `unsafe`; adding the qualifier is safe, removing it needs `unsafe`; `const(T)` elsewhere is E315; binding immutability is the `const` keyword (§4.2, §6.1) |
| Q121 | `default` and `_` | `default` is a catch-all arm only; `_` is a wildcard pattern anywhere; a top-level `_` arm means the same as `default`; guarded arms never count as the catch-all (§8.4) |
| Q122 | borrow operators | `&p` and `^p` are typed by the place alone: on `own(T)`/`gc(T)` they deref-borrow the pointee, on `mut(a, T)` they reborrow, on `ref(a, T)` `&p` is `p` and `^p` is E003, otherwise they borrow `p`; no expected-type dependence; in generic code an abstract `T` place is borrowed as `ref(_, T)` (§7.2); extended for `Deref` types by Q155 |
| Q123 | closure types | a constructor applied to a function type is a closure type (two- or three-word struct, §9.5), never a pointer to a function-pointer variable; `&f` on a function pointer yields a closure with a null environment; closure types are covariant in their region and result and contravariant in their parameters (§2.4, §4.6) |
| Q124 | borrow checker precision and certificates | origins of borrow variables are flow-sensitive (an assignment kills the loans a variable held); a shared reborrow `&m` of `m: mut(T)` adds a `Shared` loan, so reads through `m` stay allowed while only `^m`, writes and moves conflict; in by-value `match` and destructuring, unbound owner parts are dropped at arm entry in reverse field order and guards see bindings as shared borrows, with moves only after the guard succeeds; `judge` rebuilds each function's CFG from the core body instead of trusting the compiler's (`spec/borrow-checker.md` §10.2, §10.4, §10.12; `spec/rules.md` G.4.3) |
| Q125 | concurrency results and `select` | a `scope` is an expression: of the body's type `V` when no `start` child has a `Result` type, else of type `Result(V, E)` (all such children share `E`, E317), `Err(e)` from the first failing `start` child; there is no unwinding: cancellation is observed only by cancellable operations that return it (`join(t) -> Result(R, Cancelled)` with no flattening, `sleep`, `checkpoint`, `Mutex.lock`, `RwLock.read`/`write`, `Channel.send -> Result(void, SendErr(T))`, `Channel.recv -> Result(T, RecvErr)`); blocking foreign calls are not cancellable; `select { ... }` is a contextual special form with `recv`/`send`/`timeout`/`cancelled`/`default` arms (E316); `Atomic(T)` holds `bool`, integers and integer `c_*` types, arithmetic `fetch_*` only for integers, bool `fetch_and/or/xor/not`, C11 ordering rules (E318); `Atomic.new`, `Mutex.new`, `RwLock.new` are compiler-known constant constructors usable in top-level `const`, lowered with the binding's C99 static-initializer macros (`spec/concurrency.md` §2, §4, §5) |
| Q126 | error conversion, `or else`, `void` payloads, `ErrObj` | `?` on `Result(T, F)` in a function returning `Result(U, E)` with `F` different from `E` converts through the prelude requirement `ErrFrom(E, F) { fn from_err(f: F) -> E; }`, satisfied under the orphan rule (usually in `E`'s unit), E505 when missing; `Option` and `Result` never convert implicitly (`ok_or`, `ok`); the handler form is `e or else (x) { ... }`, a block (not a closure) in which `return`, `break` and `continue` leave the enclosing function or loop, the block's value or divergence giving `T`; `void` is a valid generic type argument meaning an empty payload, constructed `Ok()` (E319 for other uses); `defer (e)` runs when the returned value is an `Err` at run time; `ErrObj` is an owned (non-GC) struct with an owned message and `Option(own(ErrObj))` cause (§4.1, §4.3c, §7.1, `spec/errors.md`, `spec/control-flow.md` §1) |
| Q127 | arena elements, `Rc`/`Arc` access, container storage, `from_int` | arena allocation of a type that needs a drop is E320, using the §9.8 predicate (no `NoDrop` requirement); `Rc(T).get` and `Arc(T).get` take `self: ref(a, Rc(T))` and return `ref(a, T)`, so borrows are tied to the handle; `Rc`/`Arc`/`Vec`/`Map` of GC-carrying element types allocate from traced storage; `Vec` drops elements in reverse index order then frees, `Map` drops each entry once (value before key) in unspecified order; every plain enum has `E.from_int(n) -> Option(E)` (§4.3b, §4.8, `spec/memory.md` §1, §2, §2a) |
| Q128 | dynamic files and DR5, `Dyn` writes and iteration, `a.b` resolution | dynamic files and the host API use libsafec runtime services (collector, `Dyn` dispatch, a per-unit name table for `sc_vm_call`) and are the stated exception to design rule 5's no-RTTI clause (platform-binding tier, Q61); `Dyn` conditions use truthiness only in dynamic files; `Dyn` has no `IndexMut`, so nested writes go through a `var` copy of the inner handle (rewritten automatically in dynamic files); `Dyn` satisfies `IntoIter(Dyn, DynIter)`; locals, items, types, module qualifiers and prelude names share one namespace, so a module alias cannot be shadowed, and `a.b` resolves `a` first and uses its kind (value: field then method; module: item; type: method, associated function or variant) with no fallback (§0.3, §6.2, §8.3; `spec/dyn.md` §2.3, §3, §5; `spec/modules-and-tooling.md` §1) |
| Q129 | owned strings and C strings | `std/str` provides `String` (owned, growable, non-UTF-8-checked bytes on `Vec(u8)`, an owner satisfying `Drop`; `as_str` borrows it as `str(a)`), `CString` (owned bytes plus one NUL, no interior NUL, `NulErr` otherwise; `as_ptr` lends `ptr const c_char` tied to a borrow) and `CStr(a)` (borrowed C string; `CStr.from_lit` for literals without allocation, `unsafe CStr.from_ptr` for C strings read back); `ErrObj.msg` is a `String` (§4.4; `spec/memory.md` §4a; `spec/errors.md` §3) |
| Q130 | interior-mutability cells | `std/cell` provides `Cell(T)` (for `Copy` `T`; `get`/`set`/`replace`, never a borrow into the contents) and `RefCell(T)` (run-time borrow state; `borrow`/`borrow_mut` return guards `Ref(a, T)`/`RefMut(a, T)` tied to the borrow of the cell, a conflicting request traps, `try_borrow`/`try_borrow_mut` return `Err(BorrowErr)`); both are invariant in `T`, `Send` when `T` is, never `Sync`; their places are interior-mutable for contracts, C.3a facts and proofs; `gc(RefCell(T))` is the checked way to mutate GC-managed data; `DynList`/`DynMap` use `RefCell` internally (§11.4; `spec/memory.md` §2b) |
| Q131 | `setjmp`/`longjmp` interface | the only interface is `std/setjmp`: `JmpBuf` (a libsafec struct holding the C `jmp_buf`; `Zeroable`, not `Copy`/`Send`/`Sync`, no drop, private field, passed to C only as `ptr(JmpBuf)`), the compiler intrinsic `unsafe setjmp(buf: ^JmpBuf) -> c_int` lowered inline (not a function value), and `unsafe longjmp(buf: &JmpBuf, val: c_int)`, which diverges; misplaced `setjmp`, or owner locals or `defer` in a function that calls it, is E407; using a buffer that was never set or whose frame has returned is undefined behaviour (`spec/errors.md` §5; §13.4) |
| Q132 | thread binding interface | the libsafec thread binding implements the C99 header `safec_thread.h` (`SC_THREAD_ABI`, link-checked through `sc_thread_abi_1`, E406 on mismatch): opaque storage unions `sc_scope_t`, `sc_task_t`, `sc_mutex_t`, `sc_rwlock_t`, `sc_atomicN_t` (N = 8, 16, 32, 64) with binding-fixed size and maximum C99 alignment, embedded inline in the lowered types, and an incomplete heap-allocated `sc_chan_t`; all-zero storage is the unlocked, unused initial state (so these are `Zeroable`), with `SC_*_INIT` constant initializers for §5.6; `int` status codes (`SC_OK`, `SC_CANCELLED`, `SC_CLOSED`, `SC_BUSY`, `SC_TIMEOUT`, `SC_NOMEM`) and ordering constants; task entry `void (*)(void *env)`; scope, task, checkpoint, sleep, mutex, rwlock, atomic, byte-copying channel and multi-wait `sc_select` operations; thread creation failure traps; the thread binding registers its threads with a linked GC binding; reference bindings `c11`, `posix` and a single-threaded `single` stub that runs children at start and traps on a wait no other task can satisfy, chosen with `--thread-binding` (`spec/concurrency.md` §7; `spec/modules-and-tooling.md` §5) |
| Q133 | explicit traps and diverging calls | prelude builtins `trap(msg: str(static))` and `unreachable()` trap at run time through the §14.4 routine (kinds `explicit: msg` and `unreachable`); both are safe, never assumed unreachable by the optimiser or checker, and not function values; there is no bottom type: a call to `trap`, `unreachable` or `longjmp` is a diverging call, accepted where any type is expected, an exit edge without drops for the borrow checker; a term containing one has no normal form in proofs (rules.md C.3) (§8.2, §13.1, §14.4) |
| Q134 | precedence of `as` and range index | prefix operators (`-` `!` `~` `&` `^` `*`, level 2) bind tighter than `as` (level 3), so a borrow can be cast directly: `&x as dyn_ref(a, R)` is `(&x) as dyn_ref(a, R)` and `-x as T` is `(-x) as T` (revises the order in Q104); a range index `a[lo..hi]` is a postfix operator (level 1), so `a[0..n].len` parses without parentheses; `&` or `^` applied to an operand ending in a range index still borrows the place as a slice or `slice_mut` (Q106) (§7.1, `spec/grammar.md` §2.8) |
| Q135 | trait object lifetimes and object safety | trait objects stay statically sized (`dyn_ref`, `dyn_mut`, `dyn_own`; no unsized `dyn R`); a `dyn_own(R)` payload holds no borrow (all its lifetimes `static`), and `dyn_own(R + a)` allows borrows that outlive `a` and may not outlive `a` (covariant in `a`), combinable with thread bounds (`R + Send + a`); object safety: `T` appears only as the receiver, no other parameter or result mentions it, no own compile-time parameters (else E505); forming an object is allowed even when its mode cannot call some operations, calling one is E003; a consuming `self: own(T)` call moves the payload out and skips the vtable `drop` (`spec/generics.md` §5, `spec/borrow-checker.md` §10.6) |
| Q136 | generics review follow-ups | a `union` field may never hold a GC-carrying type (§11.4); generic unions `union U(T: type) where Copy(T) { ... }` are allowed, with every type parameter `Copy`-constrained, no lifetime parameters, and the union field rules checked per instantiation; the compiler provides `PartialEq` and `Eq` for plain enums (user satisfactions are E506); `ptr(T)` and function pointers keep built-in `==` but have no `PartialEq`; `f32`/`f64` `max`/`min` follow IEEE `maxNum`/`minNum` and `total_lt` is IEEE totalOrder (`spec/generics.md` §1, §3, §4) |
| Q137 | `Vec`/`Map` and `Drop` | `Vec(T)` and `Map(K, V)` satisfy `Drop` for every element type and are owners (not `Copy`, not `Zeroable`) because they own their buffer; dropping first drops the live elements (`Vec`: reverse index order; `Map`: value before key, each entry once, unspecified entry order) only when the element type needs a drop, then frees the buffer through the binding's traced release when the element type is GC-carrying; one generic `satisfy Drop` suffices because `drop(x)` on a value that needs no drop is a no-op move (§13.1); `std/dyn` builds `DynList`/`DynMap` in `unsafe` on the binding's collected allocation of a byte count, a binding operation callable from `unsafe` library code (§11.4; `spec/memory.md` §2a, `spec/dyn.md`); safe user-built GC vectors are a non-goal; finalisers stay excluded (Q55, Q75) |
| Q138 | orphan rule through builtin wrappers | the head type of the first argument of a satisfaction is found by stripping transparent wrappers from the outside one at a time and taking the first declared `struct` or `enum` constructor reached; the transparent wrappers are `ref`, `mut`, `own`, `gc`, `[]T`, `slice_mut(a, T)` and `[N]T`; reaching a non-transparent builtin (`dyn_ref`/`dyn_mut`/`dyn_own`, tuples, function and closure types, `ptr(T)`) or a type parameter first means no head, so only the requirement's unit is legal (E507 elsewhere); one deterministic peel means at most one head per type and the coherence argument of rules.md H.3 is unchanged; a generic `satisfy(a: lifetime, T: type) R(ref(a, T))` is headless, so a head unit that imports `R` and writes an overlapping satisfaction gets E506, and wrapped and unwrapped forms never unify; `Drop`, `unsafe satisfy Send/Sync` and methods keep the declared type itself as first argument (`satisfy Drop(ref(a, Vec(T)))` is E507 everywhere); the prelude must not add a blanket `satisfy(I, T) IntoIter(I, I) where Iterator(I, T)` ("already an iterator" stays a step of §8.5); `satisfy(a, T) IntoIter(ref(a, Vec(T)), VecIter(a, T))` is legal in `std/vec` and `Error(own(T))`, `ErrFrom(own(ErrObj), F)` in `std/error` (rules.md H.2, H.3, H.8; `spec/modules-and-tooling.md` §2) (amends Q95) |
| Q139 | range-index base rule, `AsSlice`/`AsSliceMut`/`AsStr` | the base of a range index is a place or an expression of type `slice`, `slice_mut` or `str`, and the result keeps the base's lifetime: a shared view is copied and narrowed, a non-place `slice_mut` is consumed, `^e[..]` yields `slice_mut` and `e[..]` yields `slice`; any other non-place base (array value, container value) is E306 in run-time code and Q106's never-a-slice-of-a-temporary-owner guarantee stands; on a place `v` of a library type `v[lo..hi]` is `T.as_slice(&v)[lo..hi]` and `^v[lo..hi]` is `T.as_slice_mut(^v)[lo..hi]` with the receiver adjustment of §6.7 and a whole-place loan; prelude requirements `AsSlice(T, E)` (`as_slice`), `AsSliceMut(T, E) where AsSlice(T, E)` (`as_slice_mut`) and `AsStr(T)` (`as_str`) are a family separate from `Index*`, `AsSlice`/`AsSliceMut` are determining on `T` (rules.md H.2), and a type satisfying both `AsSlice` and `AsStr` is the E506 variant "range-index view satisfied twice" (no new code); `Vec(T)` satisfies `AsSlice` and `AsSliceMut`, `String` only `AsStr`, `CString`/`CStr` `AsSlice(_, u8)` without the NUL (their `as_str()` is a fallible method, not `AsStr`), arrays, slices and `str` keep the built-in rule (§4.3, §7.1; rules.md H.2) (amends Q106) |
| Q140 | content equality and order, borrowed operands, `Ord` needs `Eq`, temporaries | `PartialEq.equals`, `PartialOrd.lt` and `le` take `ref(T)` operands (`equals(a: ref(T), b: ref(T)) -> bool`, lifetimes elided independently) and the operators lower as `a == b` = `equals(&a, &b)`, `!=` negated, `a > b` = `lt(&b, &a)`, `a >= b` = `le(&b, &a)`: operands are evaluated left to right before any borrow, loans last for the call (`v == v` is accepted, `x == f(^x)` is E001), operands of type `ref(T)`/`mut(T)` compare through to the pointee, borrows have no `PartialEq` of their own and `ptr(T)` keeps the built-in `==` (Q136), a non-place operand is a temporary of the full expression; primitives lower to C `==` and `<`; the prelude satisfies `PartialEq`/`Eq`/`PartialOrd`/`Ord` bytewise for `str(a)` and element-wise for `slice(a, T)`, `[N]T`, tuples, `Option(T)` and `Result(T, E)` (none for `slice_mut`; `String` and `Vec(T)` by delegation in `std/str`, `std/vec`; a user `satisfy PartialEq([]Point)` is E506), compound order is decided by the first index with `!equals` else by length, enums order by variant declaration order then payload, `NaN` makes `[1.0, NaN] < [1.0, NaN]` and `<=` false and float slices never satisfy `Eq` or `Ord`; `requirement Ord(T: type) where PartialOrd(T), Eq(T)` gains `law lt_equals(a: ref(T), b: ref(T)) -> eq(bool, equals(a, b), !lt(a, b) && !lt(b, a))`, and laws take `ref` parameters with no `&` in propositions; a *temporary* is an owner produced by a non-place expression that is borrowed (receiver adjustment, comparison operand, `AsSlice` delegation, explicit `&e`/`^e` of a non-place owner; a moved temporary is not covered): it lives to the end of its scope (an `if`/`while` condition: before the block; a `match` scrutinee or `for` iterable: the whole statement; otherwise the enclosing statement), is dropped in reverse creation order after the full expression's value is computed or moved, on early exit (`?`, `or else return`, `break`) the temporaries already created are dropped on that path and a trap runs no drops, there is no `let` extension, and a borrow that escapes its temporary's scope is E010 with a note suggesting a binding (§7.1, §7.5; `spec/generics.md` §4; rules.md B.3, B.5, C.3; `spec/lib/derive.md`) (amends Q93, Q94, Q136) |
| Q141 | raw strings, `json.lit` | raw string literals `r"..."` and `r#"..."#` (`n >= 1` hashes): verbatim body with no escapes, multi-line with line ends normalised to `\n`, ending at the first `"` followed by `n` `#`, type `str(static)`; the body is the source bytes verbatim, subject only to the source-file encoding rule (§1.1), with no other check and NUL allowed (a `str` has no UTF-8 invariant, Q14, Q129); the lexer starts a raw string at `r` immediately followed by `"` or `#`, else `r` is an identifier (no C-style adjacent-literal concatenation exists); an unterminated raw string is **E115**; the §5 TBD and the Annex B entry are removed; the JSON macro is `json.lit(...)`, a `fn @` taking a compile-time constant string (`json.lit(r#"{ "a": [1, 2] }"#)`), JSON errors are E6xx at exact positions, anything else is an error at the call; the quote-argument form (`json.lit(quote { ... })`) and run-time interpolation are deferred to Annex B (§1.1, §5, Annex B; `spec/grammar.md` §1; `spec/lib/json.md` §6.3; `spec/dyn.md`) |
| Q143 | `Zeroable` and `Drop` for locks, static globals | the §9.8 invariant stands: a type that needs a drop is never `Zeroable`, with no opt-in; `Atomic(T)` is `Zeroable` (no `Drop`), `Mutex(T)` and `RwLock(T)` are not and are built by their constructors (`Mutex.new(v)` lowers to the constant initializer, no run-time code), so there is no bare `var m: Mutex(T);`, no `box_zeroed(Mutex(T))` and no `Zeroable` struct holding one; **static globals are never dropped**: no drop runs for a top-level `var` or `const` at exit or otherwise, the type may need a drop and may contain `own(T)` (this replaces the §6.4 ban), initializers stay constant, an overwriting assignment to a `var` global drops the old value, and global locks are never destroyed, so `const CACHE: Mutex(Option(own(Table))) = Mutex.new(None);` is legal; "released exactly once" in Q75 reads "or lives in static storage until exit" (§6.4, §9.8; `spec/concurrency.md` §5.6, §7.2) (amends Q75) |
| Q145 | `embed` and compile-time I/O | `meta.embed`/`meta.embed_str` stay in `std/meta` (no reserved prelude name, Q86) and are known to the compiler by identity; compile-time code performs no I/O except that the only files a compilation reads are its sources, the interfaces of imported units, headers named by `cinclude`, and files named by `embed`/`embed_str` (§3.2); `embed` is not a core builtin (amends Q20: "not part of the core language, specified in `std/meta`", `spec/lib/meta.md` §5.4, build rules in `spec/modules-and-tooling.md` §5); sandbox: the roots are the directory of the file containing the outermost call in run-time code (the unit whose output holds the bytes; the dependency is recorded in that unit's interface), then the `-I` directories, never the system directories, `--embed-allow=DIR` is the only escape, and only regular files are accepted (symlinks are followed, the target must be a regular file inside a permitted root); the staleness check re-resolves each recorded embed and compares resolved root, relative path and hash (one definition shared with `include`; tools may skip rehashing on matching size and mtime); a cross-unit constant is emitted once by the defining unit as a C static array, the interface carries the type `[N]u8`, the embed record (path, length, hash) and a reference, and an importer that needs the contents at compile time reads the recorded file and checks the hash (a mismatch means the defining unit is stale); `embed_str` is unchecked UTF-8 (a `str` is bytes) and `embed` gives raw bytes, with an optional `embed_utf8` deferred (Annex B); `--embed-max` is per file (there is no per-unit total); new codes **E610** (not found), **E611** (sandbox escape), **E612** (not a regular file), **E613** (too large); the build report lists the embedded files per unit (§3.2, §15.2; `spec/modules-and-tooling.md` §5; `spec/lib/meta.md` §5.4; `spec/stdlib.md` §5; `spec/requirements.md`) (amends Q20) |
| Q146 | `sizeof` and `alignof` | `sizeof(T)` and `alignof(T)` are language forms (`primary = ... \| "sizeof" "(" type ")" \| "alignof" "(" type ")"`), type argument only, result `usize`, pure and C.5-admissible; `alignof` joins the reserved words and every reserved word has one meaning (the phrase of Q112 that `sizeof` is the only reserved word with no meaning is withdrawn; the Annex B entry is removed); `meta.size_of`/`meta.align_of` are dropped, `meta.offset_of` and the field reflection functions stay; run-time use (everywhere, generic bodies included) lowers per instantiation to C `sizeof(T')` and `alignof` to `offsetof(struct { char c; T' t; }, t)` through the libsafec macro `SC_ALIGNOF(T)`, needing no layout model, a generic body being checked once as a `usize` expression (closes the generics gap of `Vec` growth and `Arena.alloc`); compile-time use (array length, `when`, `eval`, top-level `const`, patterns, proof terms) takes a concrete `T` and the value from the `std/target` layout model (primitive sizes and alignments plus the C struct-layout rule), an abstract `T` there is **E609** (relaxing to neutral terms, rules.md G.5.3, is Annex B); every compile-time-evaluated `sizeof`/`alignof`/`meta.offset_of` makes the generated C carry `typedef char sc_layout_chk_N[(sizeof(T') == V) ? 1 : -1];` (or the `SC_ALIGNOF`/`offsetof` equivalent) and a failure is **E408**, naming the type, the target and both values (§14.3, `spec/modules-and-tooling.md` §5); `void` has size 0 (the constant 0, never C `sizeof(void)`) and alignment 1, `[0]T` and a struct with no fields have size 1 (Q68; the field-less struct one-member lowering is now stated in §4.3a), borrows, slices, `str`, `own`/`gc`/`ptr`, function pointers and `dyn_*` have the size of their representation, `Dyn` its handle; `sizeof`/`alignof` of `type`, `token` or another compile-time-only kind (E608), a bare requirement name, an opaque `extern "C"` type or a closure literal type is an error; `sizeof(Vec(T))` inside the generic body of `Vec` is run-time use only (§1.4, §4.3a, §7.1, §14.3, Annex B; `spec/grammar.md` §2.8; `spec/rules.md` C.3, C.5; `spec/lib/meta.md`, `spec/lib/target.md`, `spec/lib/vec.md`, `spec/lib/mem.md`) (amends Q112) |
| Q147 | `std/meta` intrinsics, intrinsic declarations, compile-time-only types, new codes | `meta.compile_error` is dropped; `static_assert(cond, msg)` (in `std/meta`) is sugar for `when (!cond) { error(msg) }`, legal wherever a compile-time call is (item, statement), `cond` must evaluate to a `bool` (E511 otherwise), failure is E601; an `fn` or `fn @` declared with `;` in place of its body is an intrinsic declaration, legal only in a compiler-provided unit (the prelude `prelude/*`, `std/meta`, `std/target`; the list is in `spec/modules-and-tooling.md` §5), otherwise **E116**; `extern "C"` is unaffected, the compiler binds each by unit and name, an unimplemented one is an error when the unit is built, the declared signature is normative and type-checked, the prelude is real parsed SafeC (`prelude/ints.sc`, `prelude/laws.sc`) with the same rule for its bodiless builtins (`include`, `error`, `box`, `drop`, `swap`, ...), units keep interfaces and hashes and non-intrinsic helpers live beside them; compile-time-only types (`type`, `token` and refinements, `prop`, and any struct, enum, tuple or array containing one at any depth) are declarable anywhere, have values only in compile-time code, no C layout, are trivially `Copy` with no `Drop`/`Send`/`Sync`, and run-time uses (local, run-time parameter or result, field of a run-time type, `sizeof`/`alignof`, allocation, run-time generic argument) are **E608**; run-time code may use a compile-time-only `const` only through a projection that yields a run-time value (`F.name` as `str(static)`, `F.index`), stated in §3.2; `Field.pub` is renamed `is_pub` (`pub` is reserved); new contiguous block in §15.2: **E607** reflection misuse, **E608** compile-time-only type at run time, **E609** `sizeof`/`alignof`/`offset_of` of an abstract type in a compile-time position, **E610–E613** the four embed errors (Q145), plus **E408** (layout-model disagreement, next to E406/E407, Q146) and, outside E6xx, **E115** (unterminated raw string, Q141) and **E116** (intrinsic declaration outside a compiler-provided unit); `static_assert` reuses E601 (§3.1, §3.2, §15.2; `spec/grammar.md` §2.3; `spec/modules-and-tooling.md` §5; `spec/rules.md` B.9, H.8; `spec/lib/meta.md`) |
| Q151 | `forall`, function-valued law parameters, quantifier primary | `forall(x: T, P(x))` has the binder syntax of `exists`, is allowed wherever a proposition type is (including hypothesis parameter types such as `step: forall(k: u32, (motive(k)) -> motive(k + 1))`) and mentions only earlier value parameters (B.2); core Π rules: introduction `(x) => q` checks against `forall(x: T, P(x))` when `q` checks against `P(x)` for a fresh `x: T` with no facts about it (the binder is a value or a hypothesis binder by the expected goal, mixed `(x, h) => q` by currying), elimination `p(v)` with `v: T` gives `P(v)` by capture-avoiding substitution (`p(a1, ..., an)` currying sugar covers `step(k, ih)`), equality is equal domains (G.5.2) and bodies equal after normalisation up to alpha-renaming; laws using `forall` are plain `proved` (unlike `exists`, G.4.7) and `judge` gains Π intro/elim; `T` must be a C.5-admissible value type (first-order; quantification over predicates only through law parameters, motives); C.5 admits law and proof-def parameters of function type (capture-free function values, or `fn @` functions returning `prop`) whose parameter and result types are C.5 value types or `prop`, no higher-order parameters, abstract function parameters neutral, a concrete function applied must pass C.5 if unfolded, and such laws discharge only `by proof`, `by assume` or `by check`, `by test` being an error (this legitimises `cong` and `rewrite_at(motive, ...)`); `forall` is a reserved prelude name next to `exists` (Q86, E209); G.3 is illustrative and aligned with `induct_u32(motive, n, base, step) -> motive(n)`; **grammar resolved:** `quantifier = ("exists" \| "forall") "(" ident ":" type "," expr ")"` is a primary, `exists` and `forall` are contextual words recognised only when immediately followed by `(` (Q112), the body must be `prop`, quantifiers nest, a quantifier outside a proposition context is the existing proposition-at-run-time error (or E503), and `exists_intro`/`exists_elim` stay ordinary prelude functions (§1.4, §9.9; `spec/grammar.md`; `spec/rules.md` B.1, C.2, C.3, C.5, D.3, G.3, G.4.7; `spec/lib/induct.md`) (amends Q112) |
| Q152 | macro facilities: several items, sequence splices | a `decl` quote may hold any number of items and an item-level `fn @` call expands to all of them in order, each checked where it lands (§3.5 "one node, or for `decl` a sequence of items"); an item declared by an item-level expansion binds its name in the calling unit only when the name came from a splice (`$name`), literally written names are hygienic (private to the expansion), satisfactions are unnamed and unaffected; `$xs` with `xs: []token` in a sequence position stands for zero or more elements (comma lists: generic parameters, call arguments, type arguments, `where` constraints, struct and array literal elements, tuple elements, `match` arms; juxtaposed sequences: items of a `decl` quote, statements of a block), each element parsed in the list position's category when the quote is built, a mismatch is E605 naming the element index, `meta.join` is rejected; spliced elements keep the safety context and name resolution of where their tokens were written (Q58, Q113) and identifiers that arrive through splices bind each other by name within one expansion while literal quote identifiers stay definition-site hygienic; empty splices: a comma list may be empty where the grammar allows, a group the grammar requires non-empty (generic parameter group, `where` clause with its keyword, type-argument list of an applied type, `Pair($args)` becoming `Pair`) is dropped when every element was spliced and the result is empty, elsewhere an empty splice leaving a required element missing is E605; the derives become one call per family without attribute syntax (`derive_eq(T)` emits `PartialEq` and `Eq`; `derive_ord(T)` emits `PartialOrd` and `Ord`, requires `Eq(T)` already satisfied, E505 with a hint, and emits `law lt_equals by ...`) (§3.5, §1.5; `spec/grammar.md`; `spec/lib/derive.md`) (amends Q99, Q113) |
| Q153 | call-site positions, `text_of`, `line()` type, column unit | `file()`, `line()` and `meta.column()` denote the position of the outermost call in run-time code of the expansion that produced them, or their own position when no expansion produced them (call in a quote, `fn @` bodies and helpers, macros calling macros, plain run-time code); a definition position is a top-level `const DEF_LINE = line();` spliced as `$DEF_LINE`; diagnostics still report both positions (AC-18.4); no `call_file`/`call_line`; `file()` is the path relative to its search root (project root or the `-I` directory it came through), `/` separators, `str(static)`, never absolute (same form as embed records); `meta.text_of(e: token) -> str(static)` (an intrinsic) returns the source bytes from the first token's start to the last token's end, comments removed, each maximal whitespace run one space, tokens joined by single spaces for nodes with no source text (mixed nodes piecewise), and tests compare messages by substring; `line()` is `u32` (it was an `i32` literal), `meta.column()` is `u32`; **column unit:** the 1-based UTF-8 byte offset within the line for `meta.column()`, §15.1 diagnostics and `--json`, a tab counts as one byte, lines are split at `\n` with a preceding `\r` part of the terminator (CRLF and LF report the same columns); plain run-time functions cannot see their caller (no `track_caller` in v1, Annex B), so libraries take an explicit `at: Location` with `fn @` front-ends filling it (`ErrObj.new_at(code, msg, at)`, `Logger.emit(level, at, ...)`, `log.info(...)`, `error.here(code, msg)`), and `Location { file: str(static), line: u32, col: u32 }` is declared once in `std/meta` and reused by `std/error`, `std/test`, `std/log` (§3.1, §3.5, §15.1, Annex B; `spec/lib/meta.md`, `spec/lib/assert.md`, `spec/lib/test.md`, `spec/lib/error.md`, `spec/lib/log.md`) |
| Q155 | guards and `Deref` | prelude requirements `Deref(T, U)` (`deref`) and `DerefMut(T, U)` (`deref_mut`), determining on `T`, satisfiable in the type's unit, not satisfied by the prelude for `own`/`gc`; extends Q122: on a `p` that satisfies `Deref`, `&p` is `ref(_, U)`, `^p` is `mut(_, U)` (needs `DerefMut` and a `var` binding), `*p` is a place of type `U`; no expression has type `ref(_, Guard)`; one resolution order for method calls, fields, indexing, range indexing, comparison operands and `for` over `&g`: own type first, then `U` once, then the built-in borrow/`own`/`gc` steps, never chains; a type that satisfies `Deref` may not declare `self` methods (E321, keeps Q128's no-fallback); a place of an interior-mutable type (closed list, §7.2) is never a C `const`-defined object and never `restrict`-qualified, and a top-level `const` lowers to `static const` unless its type contains one (§6.4) (§6.4, §6.7, §7.1, §7.2; `spec/rules.md` H.2; `spec/borrow-checker.md` §10.4; `spec/memory.md` §2b; `spec/concurrency.md` §5.1, §5.2) (amends Q122) |
| Q156 | `where` on type declarations, `Hash` in `std/hash` | `struct`, `enum` and `union` declarations take `[ where_clause ]` after their parameters (`spec/grammar.md` §2.2), with requirement constraints only (`Copy(T)`, `Hash(K), Eq(K)`; a proposition constraint or a lifetime-outlives constraint is an error at the declaration); the constraint is checked at every type expression `S(A1, ..., An)` after substitution (signatures, locals, fields, casts, generic arguments, nested types, aliases, trait-object payloads): a concrete argument needs a satisfaction, else E505 at the type expression naming the declaration's `where` (`Cell(String)` fails where written), an abstract argument needs the constraint from the `where` clauses in scope or the implied bounds, else E505, and the requirement propagates to types that hold the constrained type; implied bounds hold only in the type's own methods and in satisfactions whose first argument is `S(params)`, not in arbitrary generic functions (they restate; the E505 hint says so), so the fixed assumption environment of Q99 is unaffected; coherence and dispatch are unaffected (rules.md H.2 ignores `where`, H.4 instantiations are already well-formed); each type parameter of a generic `union` must appear in a `Copy(T)` constraint of its `where` clause (syntactic check at the declaration, Q136); library: `Cell(T) where Copy(T)`, `Map(K, V) where Hash(K)`, `Set(K) where Hash(K)`; documentation fix under this row (decision A24): `Hash` is declared in `std/hash` (Tier 1), `std/map` imports it, `spec/examples/map.sc` drops its `Hash` declaration and writes `include(std/hash.sc)`, the satisfactions for primitives and headless builtins live in `std/hash`, `String` in `std/str` and `Vec(T)` in `std/vec` by delegation, and an owner's hash equals the hash of its borrowed view (§9.8; `spec/generics.md` §1, §3; `spec/modules-and-tooling.md` §2) (amends Q136) |
| Q162 | anchor wording, interior-mutability list | the closed interior-mutability list of Q155 is extended with `Arena`, `Rc(T)`, `Arc(T)` (count written through `self: ref`; `strong_count()` in a contract is impure), `Channel(T)`, `Logger`, `Signals` and `Task`, alongside `Atomic`, `Mutex`, `RwLock`, `Cell`, `RefCell`, `Dyn` and `gc` targets; OS-handle types are not on it; a borrow into a destroyed `Arena` is E011; `Atomic.cas` returns `Ok(previous)` or `Err(actual)`, has no weak form, and its failure ordering is no stronger than the success ordering and never Release/AcqRel (E318); `Channel.send`/`recv`/`close` take `self: ref`, and `Channel(T)` is `Send` and `Sync` when `T: Send`; `Cell(T)` is `Zeroable` iff `T` is; `String` indexing is `Index(String, usize, u8)`, `AsStr` governs only `s[lo..hi]`, and there is no `IndexMut`/`IndexSet` on `String`; `utf8.encode` and `Utf8Err`, uniform `CStr` forms and `alloc_slice` returning `slice_mut(a, T)` are library wording (§7.2; `spec/memory.md` §1, §2, §2b, §4, §4a; `spec/concurrency.md` §5.3, §5.4; `spec/rules.md` B.4, C.3a) (amends Q155) |
| Q163 | borrowed-key lookup, `StrKey` | every `Map` and `Set` lookup (`get`, `get_ref`, `get_mut`, `contains`, `remove`, and the lookup half of `get_or_insert`) takes its key as `ref(K)`, while insertion keeps `key: K` by value; `std/hash` declares `requirement StrKey(K: type) where AsStr(K), Hash(K)` with laws `hash_view` (the key and its `as_str()` view hash equally) and `eq_view` (they compare equally), `String` satisfies it in `std/str` by `test(sample(n))`, a user string or path type opts in with `AsStr` plus `StrKey` (no identity case, no blanket, no overlap); `Map` has `get_str`, `get_ref_str`, `get_mut_str`, `contains_str`, `remove_str` (`key: str`, `where StrKey(K)`, no allocation) and `Set` has `contains_str`, `remove_str`; `m[k]` keeps value keys and needs `Copy(K)` (the E505 note suggests `m.get(&k)` or `m.get_str(...)`), and there is no `Index(Map(K, V), str(a), V)` and no `ref(K)`-keyed `Index` row (both overlap the value-key row under rules.md H.2, E506); slice-keyed lookup (`SliceKey`, `_slice` methods) is deferred to group C (§7.1; `spec/lib/map.md`, `spec/lib/hash.md`, `spec/lib/str.md`) |
| Q164 | array literals | the literal is `[e1, ..., eK]` (replacing `[N]T{e1, ..., eK}`); element type and length from the expected type or inferred (`[1, 2, 3]` is `[3]i32`); `[]` needs an expected type; a trailing `..` (last element only) zero-fills the rest and needs an expected length and a `Zeroable` element type; without `..` the count must match the expected length exactly; nested literals for multi-dimensional arrays, equal row lengths, `..` at every level; the array type stays prefix `[N]T` (postfix `T[N]` rejected: nesting order, `ptr` precedence, argument ambiguity); lowers to a C99 initializer list (§4.3, grammar.md §2.8 and note 5) |
| Q165 | owned allocation names | the owned-allocation builtins are renamed so the value form pairs with `unbox`: `box(v)` (was `alloc_own`), `box_zeroed(T)` (was `alloc_zeroed`), `try_box(v)` (was `try_alloc_own`), `try_box_zeroed(T)` (was `try_alloc_zeroed`); semantics unchanged (Q86, §11.2, §13.1); the type stays `own(T)`; `box` and `box_zeroed` are reserved prelude names (Q86, E209); the GC family is renamed separately (Q166) |
| Q166 | GC allocation names | the GC allocation builtins become associated functions of the builtin type constructor `gc`: `gc.new(v)` (was `alloc_gc`), `gc.zeroed(T)` (was `alloc_gc_zeroed`), `gc.try_new(v)` (was `try_alloc_gc`), `gc.from_box(p)` (was `into_gc`); semantics unchanged (§11.4, §13.1); `alloc` and `collect` no longer meet in one name; builtin type constructors may have prelude-declared associated functions, resolved through the type (Q128, §6.7); no new reserved names; a future GC-control library module cannot be named `gc` (a prelude name) |
| Q-P1 | features of propositions | B: dependent types; propositions may mention values in types (rules.md G.0, G.1, G.5; §4.8, §9.9) |
| Q-P2 | meaning of equality | A: definitional, by normal form under the interpreter (rules.md C.3, G.2) |
| Q-P3 | induction | C: induction principles are library functions, each proved by recursive proof defs (rules.md C.4, G.3, I) |
| G.4.0 to G.4.7 | coherence, contract refinement, loop invariants, borrow certificates, checker API, gate, `old` and static `requires`, existentials | decided as in rules.md G.4: satisfactions are visible where their requirement and first argument's type are visible, and primitives are satisfied for prelude requirements only in the prelude (Q95); no loop invariants; checkers return `verdict` and `diag` and `lint` is built in; gate `--require=LEVEL`, default `tested` (§9.9, §15.3) |
| G.5 | type-level equality | terms in types are pure `fn` calls by default, and `pragma(comptime_type_args)` per type constructor may opt in `fn @` calls; neutral types are equal only when written identically (rules.md G.5.1 to G.5.5; §4.2, §4.8) |
| H | dispatch and coherence | traits are satisfactions of requirements; one satisfaction per requirement and type, written in the unit that declares the requirement or the head type of the first argument (Q95); dispatch at compile time; run-time dispatch is through `dyn_ref`, `dyn_mut` and `dyn_own` (`spec/generics.md` §5, Q54) (rules.md H.1 to H.6; §6.7) |
| I | library proof patterns | common patterns are library proof defs that a user proof includes with `include(...)`, found by the search order of Q2 (rules.md I.1 to I.5) |
| T | concurrency | lexical structured concurrency (`scope`, `start`, `spawn`, contextual `timeout`) with `Send`/`Sync` and scoped borrows (`spec/concurrency.md`; §10.11, §14.2) |
| OI-18 | compile-time values | the set in §3.2: types, integer and `bool` constants, `str`, syntax nodes, `prop`, the prelude pair, and structs, enums, fixed arrays and read-only slices built from them; floats excluded (Q46) |
| OI-21 | templates | removed by Q99; former templates are generic functions (§9.8) |
| OI-25, OI-31 | method-call syntax | `c.area()` is sugar for `C.area(adj(c))` with explicit receiver adjustment; no synthetic built-in requirement (rules.md H.5; §6.7, §7.5) |
| OI-27 | conditional expression | `if` is an expression with a required `else` and same-type branch values (§7.7) |
| OI-36 | laws, contracts, proofs, checkers | §9.9 and rules.md; includes hypothesis parameters (B.2), same-unit law placement (B.2), and ordinary-code `requires` judgment (C.3a), whose facts are invalidated by assignment, by creation of any `Mut` loan overlapping a fact's root, and by exposing a root to a raw pointer; checkers return `verdict` and `diag`; `lint` is built in; `gen` is not a domain |
| OI-10 to OI-13 | methods, satisfactions, constraints | a method has an explicit receiver `self: &T`, `self: ^T` or `self: T` (§6.7); it is declared in the unit that declares its type; satisfactions are written there or in the requirement's unit (Q95), at most one per requirement and type (rules H.2, H.3); constraints are requirements and satisfaction is a fact (rules B.3, B.5); `impl` blocks are not part of the language: methods are declared one by one as `fn Type.name` (§6.7) and operations are bound in `satisfy` items (Q115) |
| OI-12 | methods versus fields | a method name must differ from every field name of its struct (§6.7); the prototype predates methods and is not evidence |
| OI-35 | character literals | settled by OI-6 (§4.1, §5) |
| TI | type inference | constraint-based HM in Step 4 on the obligation engine, with call-site monomorphisation for private `fn`; ownership and access modes are never inferred (Q100) (`spec/type-inference.md`; §2.2, §6.1, §9.8) |
| DYN | `Dyn` and dynamic files | `Dyn` is a `Copy` `libsafec` tagged union in static SafeC; a dynamic file (`pragma(dynamic);`, Q101) gets a frontend desugaring layer over `Dyn`; `Dyn` is dynamic data and coexists with the trait objects `dyn_ref`/`dyn_mut`/`dyn_own` (`spec/generics.md` §5) (`spec/dyn.md`; §11.4) |
| GEN | generics, struct lifetimes, operators, trait objects | unified `T: type`/`a: lifetime`/`const n` syntax on structs/enums/functions/methods (the only generics mechanism, Q99), type aliases, C `union`, operator requirements (`Add`/`Eq`/`Ord`), fat-pointer `dyn_ref`/`dyn_mut`/`dyn_own` (a `self: mut` operation is callable only through `dyn_mut` or a `var` `dyn_own`, Q54), and `unbox(own(T))` (`spec/generics.md`; §9.8) |
| ERR | error handling & returns | `Result(T, E)` with `T or E` type sugar, postfix `?`, short-circuit `expr or fallback` and the block handler `expr or else (e) { ... }` (Q126), `Error`/`ErrObj` in `libsafec`, tuple returns `(A, B)`, and `unsafe`-only `setjmp`/`longjmp` (`spec/errors.md`) |
| CF | `defer`, patterns, labelled loops | block-scoped `defer { ... }` and error-exit `defer (e) { ... }`, OR/range/guard/destructuring patterns, labelled `break`/`continue` (`spec/control-flow.md`; §8.4, §8.5, §8.8) |
| MEM | arenas, `Rc`/`Arc`, layout, UTF-8 | borrow-checked `Arena` (E001 on reset), explicit-clone `Rc`/`Arc`, `pragma(packed)`/`align(N)`, `std/utf8` (`spec/memory.md`; §11.3, §12.3) |
| MOD | modules, stdlib, diagnostics, `#line` | `use mod = include(...)`, core `libsafec` modules, diagnostic code ranges of §15.2 (Q116) + `--json`, C99 `#line` directives (`spec/modules-and-tooling.md`; §3.3, §15.1) |

## Annex B. Open items
Only these items are still open. Everything else is decided in Annex A or in a normative companion (Q115).
- Q17: iteration order and hash function of `Map(K, V)` (§4.5).
- Typed memory (H3).
- An optional caller-location parameter for plain run-time functions (`track_caller`; Q153, §3.5).
- The quote-argument form of a `fn @` call with a `token` parameter (`json.lit(quote { ... })`) and run-time value interpolation into it (Q141); an `embed_utf8` that checks UTF-8 (Q145); relaxing `sizeof`/`alignof` of an abstract type in compile-time positions to neutral terms (Q146, rules.md G.5.3).
- The exact names and modules of the libsafec binding interfaces for the GC, `errno` and standard-stream accessors; their required operations are fixed in §11.4 and §13.4. (The thread binding interface is fixed in `spec/concurrency.md` §7, Q132.)

Settled and removed from this list by Q115: Q14 (a `str` is bytes, decoding is explicit, `spec/memory.md` §4), Q15 and Q16 (`Vec(T)`, `Map(K, V)`, and `Dyn` for dynamic objects), `volatile` (builtins only), arena API (`spec/memory.md` §1), reference counting (`spec/memory.md` §2), JSON diagnostics (§15.1), union and type aliases (`spec/generics.md` §3), run-time dispatch (`spec/generics.md` §5), pattern syntax (`spec/control-flow.md` §2), `impl` blocks (not part of the language).

## Annex C. Grammar

The complete grammar of SafeC, lexical and syntactic, is `spec/grammar.md` (Q114). It is normative for syntax; the meaning of each form is given in this document. The former `cat.sc`-subset grammar is withdrawn.
