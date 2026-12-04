# SafeC Language Specification

Version: 2026-12-02. This document specifies the SafeC language. Parts that are not yet settled are marked **TBD**. Annex A is the decision log, and Annex B lists the TBD and library items.

Companion documents:
- `requirements.md`: requirements (REQ-n), functional requirements (FR-n.m), acceptance criteria (AC-n.m), design rules, and the open questions in its §2.
- `research-docs/plan.md`: implementation phases.
- `research-docs/candidates.md`: features under evaluation that are not part of the language yet.
- `research-docs/metaprogramming-survey.md`: the survey behind the compile-time design (§3).
- `research-docs/rust.md`, `research-docs/rust-spec.md`, `research-docs/bend2.md`, `research-docs/marvin.md`: reference copies of other languages' documentation.

## 0. Conventions

### 0.1 Status
- **TBD** marks a part that is not yet settled. Where a candidate or question names it, the marker gives the reference.
- **Library** marks a part that belongs to a library or runtime document, not to the language.
- Everything else in this document is part of the language.

### 0.2 Normative terms
- **must** and **is an error**: a conforming implementation rejects the program at compile time with a diagnostic from §15.
- **is undefined**: behaviour the language does not define. It can occur only inside `unsafe` (§12).
- **may**: permitted, but not required.

### 0.3 Lowering target
Every core SafeC program is translated to conforming C99 targeting two's-complement, IEEE-754 C99 implementations (design rule 5 of `requirements.md`). The translation needs nothing beyond the C runtime startup (crt). The optional library libsafec is C99 and is linked only by programs that name it; platform-specific runtime bindings such as the optional Boehm GC binding (§11.4) are outside the strictly-conforming C99 guarantee of core SafeC. Where this document says a construct lowers to C, the translation preserves the behaviour stated here.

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
The reserved words are:

`const`, `var`, `fn`, `if`, `else`, `while`, `for`, `in`, `break`, `continue`, `return`, `match`, `default`, `switch`, `unsafe`, `struct`, `union`, `enum`, `extern`, `true`, `false`, `null`, `defer`, `as`, `use`, `pub`, `static`, `sizeof`, `test`, `goto`, `scope`, `start`, `spawn`, `or`

- `own`, `ref`, `mut`, `ptr`, `gc`, `slice`, `slice_mut`, and `array` are not keywords. They are builtin type constructors (§4.2).
- `switch` is reserved so that using it produces an error that names `match` (§8.4). `case` and `do` are not keywords.
- `goto` is a keyword. It is allowed only inside an `unsafe` block (§8.6).
- `defer`, `use`, `static`, and `sizeof` are reserved and have no meaning yet (see Annex B). `pub` is the visibility keyword (§6.6). `test` is reserved; `by test(D)` uses it as a discharge mode (§9.9), so a later unit-test form needs another name.
- `requirement`, `satisfy`, `law`, `requires`, `ensures`, `by`, `old`, and `decreases` are contextual words, not reserved words: they are recognised only at the start of an item, after a signature (§9.9), or in a `while` / C-`for` loop header (§8.5). `old` is recognised only in `ensures`. `exists` is a prelude name, not a keyword.

### 1.5 Literals and `@`
Literal forms are defined in §5. The character `@` appears only in the definition of a compile-time function, `fn @name` (§3.1). It is an error anywhere else.

## 2. Program model

### 2.1 Translation unit
A translation unit is one source file together with the declarations brought in by `include` (§3.3). SafeC source is brought in with `include(file)` or `include("file")`. C headers are not included by SafeC source: `cinclude(file)` or `cinclude("file")` brings their declarations in as foreign declarations (§3.3, §13.3). Every top-level item is private to its translation unit unless it is marked `pub` (§6.6). A `pub` item is visible to other translation units and lowers to a C name with external linkage; a private item lowers to a `static` C name. Two translation units that both define the same `pub` function or method name are a link error, reported with both units named.

### 2.2 Processing order
A translation unit is processed in this order:
1. Read the source. No text is substituted.
2. Lex into tokens (§1).
3. Parse, resolve names, and expand compile-time calls in an interleaved phase (§3.2, §3.5): parse items, statements, and expressions into a syntax tree; whenever a `when(...)` or a call resolving to a `fn @` in scope is encountered, evaluate it under the interpreter in source order and splice the returned syntax node into the enclosing tree.
4. Check and infer types via the Step-4 obligation solver (`spec/type-inference.md`, §4 to §9), including the signatures of requirements and satisfactions (§9.9).
5. Check ownership and borrows (§10).
6. Check unsafe boundaries (§12).
7. Check laws, contracts, satisfactions, and proofs (§9.9).
8. Lower to C99 and emit.

There is no preprocessing phase (REQ-1).

### 2.3 Entry point
A program begins execution at `main`. Two forms are accepted:

```
fn main() -> void { ... }
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 { ... }
```

The second form receives the command-line arguments. The lifetime of `argv` is inferred and covers the whole of `main`. In C99 output the entry point is `int main(int argc, char **argv)`, and the compiler builds the `argv` slice from `argv` and `argc` before the body runs: its pointer is `argv` and its length is `argc`, converted to the slice's length type. The returned `i32` is the exit status. A `void` `main` lowers to `int main(void)` and returns 0.

### 2.4 Linking and ABI
- Functions with C linkage (§13.3) use the C calling convention of the target.
- Owned and borrowed pointers have the same representation as the raw pointer they wrap. Ownership and borrow constructors do not appear in the ABI.
- Fixed-width integer types have the representation of the C99 types of the same width from `<stdint.h>`.

**Entry point.** The lowering of `main` is given in §2.3.


## 3. Compile-time evaluation

SafeC has no preprocessor. Work done before run time is written as compile-time calls and compile-time code.

### 3.1 Compile-time calls
A compile-time call has the form `name(args)`, with no `@`. A builtin compile-time function is declared in the prelude with `fn @name`, as a user one is. The conditional is `when`, because `if` is a keyword. A name cannot be both a runtime function and a compile-time function in one scope; that is an error. The one exception is a law and its proof def, which are one entity and share a name (see below).

| Call | Meaning | C equivalent |
|---|---|---|
| `include(file)` or `include("file")` | Parse the SafeC source file and bring its declarations into the translation unit. No text is pasted. | `#include "file"` (quoted form) |
| `cinclude(file)` or `cinclude("file")` | Brings a C header in as foreign declarations (the C types are mapped by §13.2). The bare form searches like `<file>`; the quoted form searches like `"file"`. | `#include <file>` or `#include "file"` |
| `when(cond) { ... } else { ... }` | Keep the first branch whose condition holds. | `#if`, `#else` |
| `error("msg")` | Stop compilation with `msg` at the call site. | `#error` |
| `file()` | The current file name, as a `str` literal. | `__FILE__` |
| `line()` | The current line number, as an `i32` literal. | `__LINE__` |
| `pragma(...)` | A compiler directive. An unknown pragma is an error. `pragma(comptime_type_args)` opts a single type constructor in to `fn @` calls in its arguments (§4.2). | `#pragma` |
| `fn @name(params) -> R { ... }` | Defines a compile-time function, run by the interpreter. | function-like `#define`, typed |
| `quote { ... }` | Builds a `token` inside compile-time code. `$x` splices a token or constant into it. | none |

A `fn @` whose result type is `prop` is a proof def. It is checked by the checker (§9.9) and never run, and it may share its name with its `law`.

Constants are not defined with a string form. Use `const NAME: T = expr;` (§6.4). Macros are compile-time functions that return `token` values; there is no separate macro form.

### 3.2 Evaluation
- Compile-time code is written in SafeC, possibly a subset of it. The SafeC compiler contains an interpreter that runs it.
- A compile-time value is a type, an integer or `bool` constant, a `str`, a syntax node, a `prop` (§9.9), the prelude existential pair (§9.9), or a struct, enum variant (§4.3b), fixed array, or read-only slice built from compile-time values. Floating-point values are not part of the compile-time subset (Q46); a float in compile-time code is an error.
- Compile-time calls are evaluated in source order within a translation unit.
- A failing compile-time call reports an error at the call site.
- Code produced by a compile-time call is type-checked and borrow-checked like any other code.
- Compile-time code runs under a fuel budget. When the budget is used up, compilation stops with a diagnostic naming the function. Running out of fuel is never success: in a proof, a test, or a type comparison it is reported by its own diagnostic from the E500 range (§15.3), and a type comparison that needs such a term is reported as "type not comparable" (§4.8).

### 3.3 Include
- `include` is a compile-time function, declared `fn @include` in the prelude. A call is written `include(...)`, with no `@` (§1.5).
- The argument of `include` may be a computed `str`, evaluated at compile time.
- An include file is SafeC source. Its conventional extension is `.sc`, and the extension is part of the name given to `include`: `include("libsafec/io.sc")`. Headers are not a separate language, so no `.h` or `.sh` form exists for SafeC modules.
- `include(file)` and `include("file")` name SafeC source. The quoted form searches the directory of the including file, then the `-I` directories in the order given, then the system directories. The bare form searches the `-I` directories, then the system directories, as `cinclude` does; a bare name is a path made of identifiers, `/`, `.` and `-`.
- `cinclude(file)` and `cinclude("file")` name C headers. The bare form searches the `-I` directories, then the system directories. The quoted form searches the directory of the including file first, then `-I`, then the system directories. The header's declarations are read as foreign declarations (§13.3). SafeC source is never included with `cinclude`.
- `cinclude` runs a C99 preprocessor and declaration translator on the named C header, mapping C99 types, structs, enums, and function prototypes into SafeC foreign declarations (§13.2, §13.3). C constructs that have no SafeC foreign representation (such as function-like macros or non-standard compiler extensions) are skipped or reported; a wrapper in libsafec handles those cases (§13.4).
- Search order in short (Q2): quoted form (`include("file.sc")`, `cinclude("file.h")`): the including file's directory, then the `-I` directories, then the system directories. Bare form (`include(file)`, `cinclude(file)`): the `-I` directories, then the system directories.
- Note: Zig's `@import` names modules from the build graph. It is not adopted here, because it needs a build system, which SafeC does not define.

### 3.4 Conditional compilation
`when` operates at item, statement, or expression boundaries and selects which branch enters the syntax tree (so it may change declarations visible to later code). The branch not taken is still lexed, because lexing does not depend on the selected branch.

### 3.5 Compile-time functions, tokens, and syntax nodes

**Definition and call.** `fn @name(params) -> R { ... }` defines a compile-time function. The `@` marks the definition only. A call is written `name(args)`, and it may appear in compile-time code or in a `const` initializer. Whether a call is compile-time or runtime is fixed by the definition.

**Tokens.** `token` is a compiler-defined type whose values are typed syntax objects. A token is built with `quote { ... }` and inspected by compile-time code. It is never a string. Tokens are refined by syntactic category: `expr`, `stmt`, `decl`, `type`, and `ident`. `token` is the general form. A refined token is checked when its quote is built, so a `stmt` quote where an `expr` is required is an error at the quote.

**Splicing and hygiene.** `$x` inside a quote splices a token or constant into the generated code. An identifier written in a quote resolves at the definition site. A name at the call site is bound only by an explicit capture, which diagnostics report. The parameter of a block literal passed as a token is bound hygienically: it cannot capture a caller's name. A call-site name needs `$name`.

**Result kinds.** A compile-time function may return any syntax node: a type, an expression, a statement, a declaration, a pattern, or a block. The kind is chosen by the context of the call and checked there.

**Arguments are unevaluated.** A compile-time function receives every syntax-refined argument (`token`, `expr`, `stmt`, `decl`, `type`, `ident`) as syntax. Nothing is evaluated at the call. A function that needs a value calls the builtin `eval(e)`, which evaluates the expression `e` at compile time under the fuel budget (§3.2) and returns its value. `eval` is an error with a diagnostic when `e` has no compile-time value. Templates (§9.8) are the exception for value parameters: their value parameters are evaluated once at the call.

**Checking.** Spliced code is type-checked and borrow-checked where it appears. Diagnostics name both the quote and the call site.

Example:

```
fn @foreach(list: expr, block: expr) -> stmt {
    return quote {
        {
            const _xs = $list;
            for i in 0.._xs.len {
                $block(_xs[i]);
            }
        }
    };
}

foreach([3]i32{1, 2, 3}, (item) => { print(item); });
```

- `(item) => { ... }` is a function literal (§6.3).
- `$block(list[i])` applies the block token to an element.
- `for i in lo..hi` is the range form of `for` (§8.5).
- The general loop forms that a macro may generate are those of §8.5.

## 4. Types

### 4.1 Primitive types

| Type | Meaning | Lowers to |
|---|---|---|
| `i8`, `i16`, `i32`, `i64` | two's complement signed integers of 8, 16, 32, and 64 bits | `int8_t`, `int16_t`, `int32_t`, `int64_t` |
| `u8`, `u16`, `u32`, `u64` | unsigned integers of 8, 16, 32, and 64 bits | `uint8_t`, `uint16_t`, `uint32_t`, `uint64_t` |
| `f32`, `f64` | IEEE 754 binary32 and binary64 | `float`, `double`. The compiler refuses a target whose C implementation does not provide IEEE 754 for these types. |
| `bool` | `true` or `false` | `bool` from `<stdbool.h>` |
| `void` | no value; used as a return type and as the pointee of `ptr` | `void` |

- Integer arithmetic wraps modulo 2ⁿ for all eight integer types. Signed overflow is not undefined behaviour; in C99 output, signed wrapping arithmetic and arithmetic right shift lower through unsigned C99 operations with two's-complement conversion so C99 signed overflow UB never occurs.
- Division and remainder: a divisor that is provably zero, or `MIN / -1` with provable operands, is a compile error; otherwise a zero divisor traps at run time, and `MIN / -1` traps (Q34).
- The C types `int`, `char`, `long`, `short`, and `unsigned` are not SafeC types. Platform-sized C types are available only as the C-ABI aliases of §13.2.
- `char` is a primitive that holds one Unicode scalar value: a 32-bit unsigned value that is not a surrogate (`0xD800` to `0xDFFF`) and at most `0x10FFFF`. It lowers to `uint32_t`, and a `char` value is range-checked where it is created from an integer (`as char` traps when out of range). A byte is a `u8`.

### 4.2 Pointers, borrows, and constructors
Types are compile-time values. A type constructor is a compile-time function that returns `type`; the builtin constructors are the ones below. A declaration takes its type from a constructor call and binds one name, as in `myptr: ptr(i32)`. By default a type constructor takes value arguments only through pure `fn` calls. An `fn @` call may appear in its arguments only where `pragma(comptime_type_args)` opts that one constructor in (§3.1); the proof report lists each opt-in (rules.md D.2, B.9), and a default build may import a file that opts in.

| Syntax | Meaning |
|---|---|
| `own(T)` | owned pointer. The holder must free it or move it (§10.2). |
| `ref(a, T)` | shared borrow of a `T`. The lifetime `a` may be omitted where inference decides it: `ref(T)`. |
| `mut(a, T)` | exclusive borrow of a `T`. The lifetime may be omitted as for `ref`. |
| `ptr(T)` | raw pointer. It may be declared and passed in safe code. Dereferencing it, or converting it to a checked type, requires `unsafe` (§12). |
| `gc(T)` | garbage-collected pointer, allocated from the GC arena (§11.4). |

- A raw pointer may hold `null`. `null` has type `ptr(T)` for any `T`. `ptr(T)` is `Copy` and has no drop semantics.
- A lifetime is a compile-time parameter declared as `a: lifetime`. It is passed to a constructor as the first argument: `ref(a, T)`.
- A user-defined constructor may not change ownership, access, or lifetimes. Checkers are registered by name, return `verdict` and `diag` values, and may read the program but not change it (§9.9; rules.md G.4.4, FR-20.5).

**Prefix sugar.** A single-argument constructor may be written as a prefix to the type that follows it. The prefix is a parse-time rewrite and has the same meaning as the call form.
- The sugar applies to `const`, `own`, `ptr`, `gc`, and to `ref` and `mut` without a lifetime. Constructors with several arguments, such as `ref(a, T)`, keep their parentheses.
- A prefix binds to the single type term that follows it, and chains read right to left: `const ptr const i32` is `const(ptr(const(i32)))`. A type term ends at `->`, `,`, `)`, `=`, `;`, or `{`.
- A function type after a prefix needs parentheses: `ptr((i32) -> i32)`. A function type is written `(A, B) -> R` everywhere (§4.6), and `->` is right-associative.
- After `:` in a declaration, `const` is a type qualifier. `const x: i32 = 1;` is unambiguous.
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
- `array(T, N)` is the canonical form, and `[N]T` is sugar for it. `N` is a term of an unsigned type in the term language of rules.md G.5.1: a constant, a value parameter, or a pure call, compared by the equality of §4.8. A closed `N` is a constant. Zero-length arrays are allowed: `[0]T` is a type with no storage, and indexing it is an error (Q35).
- An array owns its elements inline. Its storage lives in the variable or enclosing object that holds it, so an array has no lifetime of its own. Its length is part of its type.
- The literal form is `[N]T{e1, ..., eK}`. Trailing elements that are not given are zero, except that an element of a type containing `own(T)` must be given; omitting it is a compile error (Q44). Declarations without an initializer follow the same rule for `own(T)` (Q44). The form `[_]T{...}` is not part of the language.
- Assignment copies an array element by element when the element type is copyable. An array whose element type is move-only is move-only and moves as a whole.
- In C99 output an array lowers to a struct that contains the C array, so that the struct can be assigned. A zero-length array `[0]T` lowers to `typedef struct { uint8_t _dummy; } ...;` (valid C99; its C `sizeof` is 1, §14.3).
- Multi-dimensional arrays have the C meaning: `[3][4]i32` is an array of 3 arrays of 4 `i32`.

**Slices.**
- `slice(a, T)` and `slice_mut(a, T)` are the canonical forms; `[]T` is sugar for `slice(_, T)` and `^[]T` is sugar for `slice_mut(_, T)`.
- A slice is a pointer and a runtime length. Its length is data, not part of its type. Its lifetime `a` is the lifetime of the memory it borrows.
- A slice has no literal form. Every slice comes from one of these:
  - shared range indexing or conversion: `a[5..8]` or `a as []T` (produces `slice(_, T)`);
  - exclusive range indexing or conversion: `^a[5..8]` or `^a as ^[]T` (requires exclusive access to `a`; produces `slice_mut(_, T)`).
- Range indexing shares storage with its source. `..` is exclusive and `..=` is inclusive. Omitted bounds are allowed: `s[..n]`, `s[i..]`.
- The owner of every slice is an array. A slice never owns.

**C99 representation of slices.** A slice value lowers to a C struct holding a pointer to its first element and its length:

```
typedef struct { uint8_t *ptr; uint64_t len; } slice_u8;
```

Each slice element type `T` gets one such struct. A `slice_mut(a, T)` slice has the same layout. `.len` is a read of the `len` member. Range indexing computes a new pointer and length.

**Index type.** An index may have any integer type. The lowering converts it to `size_t` after the bounds check.

**Bounds.** A constant index or range that is provably out of range is a compile error. Any other out-of-range access is a run-time error. Bounds checks are on by default; the flag `--f-disable-boundscheck` turns them off.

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
- A struct literal is `Name { field: expr, ... }`. A field that is not given is zero-initialized (Q29), except an `own(T)` field: a struct with an `own(T)` field that is not given in the literal is a compile error (Q38).
- A borrow of a field, such as `chunk.data[0..n]`, has the lifetime of the borrow through which the field is reached (Q30). If the struct is reached through `ref(a, T)`, the field borrow carries `a`.
- A struct has no lifetime of its own. Its fields have the lifetimes of their types.
- In C99 output a struct lowers to a C `struct` with the same field names and order. An array field lowers as described in §4.3.

### 4.3b Enumerations and tagged unions
An `enum` declares a type with named variants. A variant may carry a tuple payload.

```
enum Color { Red, Green, Blue }
enum Shape { Circle(f32), Rect(f32, f32), Empty }
```

- A variant without a payload is written by name alone. A variant with a payload lists the payload types in parentheses.
- Construction: `Shape.Circle(1.0)`, `Shape.Rect(2.0, 3.0)`, `Shape.Empty`. The arguments have the payload types.
- **Plain enums.** An enum whose variants have no payload keeps its integer meaning: its variants are numbered from 0 in declaration order. There is no implicit conversion to an integer (§4.8). `as` converts a value to its number explicitly, as in `c as u8`.
- **Storage.** A value is a tag and a union of the payloads. The tag is a `u8` when the enum has at most 256 variants, otherwise a `u16`, or a `u32` when it needs more than a `u16` holds. There is no niche optimisation. Layout follows the C struct rules of §4.3a, and sizes and alignments are implementation-defined (§14.3).
- **Matching.** A `match` (§8.4) lists variants with the payload bound to names:

  ```
  match s {
      Shape.Circle(r) => { ... }
      Shape.Rect(w, h) => { ... }
      Shape.Empty => { ... }
      default => { ... }
  }
  ```

  - Payload binding mode follows the scrutinee: matching a copyable payload copies it; matching an owned enum by value (`match s`) moves non-copyable (`own`) payloads out and consumes `s`; matching a borrow (`match &s` or `match ^s`) binds payloads as `ref(_, T)` or `mut(_, T)`.
  - A `default` arm is required only when the arms do not exhaust every variant of the enum (§8.4). When every variant is listed, `default` is omitted (writing a redundant `default` emits a warning).
  - The syntax of pattern bindings is still open (H13, Annex B) for everything beyond the form above: guards, alternative patterns, nested patterns, and borrowing bindings.
- **Lowering.** An enum with a payload lowers to a C struct with a tag member and a union member, and one C struct for each payload variant. The member names are not part of the language. For `Shape`:

  ```
  typedef struct { float f0; } Shape_Circle;
  typedef struct { float f0; float f1; } Shape_Rect;
  typedef struct {
      uint8_t tag;
      union { Shape_Circle Circle; Shape_Rect Rect; } u;
  } Shape;
  ```

  Initialization follows §6.1 and Q44: a declaration with no initializer is zeroed, and a payload that contains `own(T)` must be given.

### 4.4 Strings
- `str` is a builtin type: a pointer to bytes and a length.
- The length is read in constant time and is never found by scanning for a terminator.
- A string literal has type `str` and static storage. It is a static shared borrow.
- `==` is not defined on `str`; comparing contents is a library function (Q35).
- A `str` is a sequence of bytes. `s.len` returns its byte length (`u64`), `s[i]` returns the `u8` byte at `i` (bounds-checked), `s[lo..hi]` returns a sub-`str` (bounds-checked), `for b in s` iterates over its `u8` bytes (§8.5), and `raw_ptr(s)` returns `ptr(u8)` (§13.1). The language does not check that the bytes are UTF-8; decoding into `char` is explicit (§4.1).
- Conversion to and from C `char*` (NUL-terminated) is explicit.

### 4.5 Growable arrays and hashtables
- A growable array holds elements, a length, and a capacity. Its type, spelling, and methods are **Library**. The language requires that its storage comes from a named allocator (§11.1) and that indexing with `x[i]` works as in §7.1.
- A hashtable maps keys to values. Its type, spelling, and methods are **Library**. The language requires that its storage comes from a named allocator (§11.1) and that indexing with `m[k]` and `m[k] = e` work as in §7.1. Iteration order and hash function are **Library**.
- Both take their storage from a named allocation mechanism (§11.1).

### 4.6 Function types and function values
- A function type is `(A, B) -> R`, and `->` is right-associative. Function types are first-class: they can be stored, passed, and returned.
- A **function value** is any callable value of a function type.
- A **function literal** is the syntax `(params) => body`. It does not imply that it captures anything.
- A **closure** is a function literal that captures at least one variable of the function it appears in (§9.5). Its storage and lifetime are explicit: a non-escaping stack closure has type `ref(a, (A) -> R)` (sugar `&((A) -> R)`) or `mut(a, (A) -> R)` (sugar `^((A) -> R)`), and an escaping closure has type `own((A) -> R)` or `gc((A) -> R)` (§9.5, §11.5).
- An **anonymous function** is a function literal that captures nothing. It is a function value, not a closure. An anonymous function has no environment: it lowers to a plain C function pointer, and calling it costs the same as calling a plain C function. Passing a capturing literal where a plain function pointer is expected is error E016 (§4.8).
- A **function pointer** is a plain C function pointer of a function type, with no environment.
- A **named function** is declared with `const name = ...` or `fn name(...)` (§6.3). It captures nothing.

### 4.7 Qualifiers
- `const` marks a binding or value that cannot be written through (deep immutability for owned values): a `const` binding of type `own(T)` cannot be mutated through or exclusively borrowed with `^c`; mutating the pointee requires a `var` binding. A `const` borrow cannot be written through.
- `volatile` is not part of SafeC. Hardware access uses the operations of §12.3 (a dedicated form is **TBD**).

### 4.8 Equivalence and conversion
- Two types are equal when they have the same type constructor (or, for a primitive or a declared type, the same name) and their term arguments are equal (rules.md G.5.2). Term arguments are compared by normal form, structurally and up to renaming of bound variables (rules.md C.3). A type that contains a call is normalised first, using the facts in scope. If the call stays neutral, the type is compared by its written form: two neutral types are equal only when their written forms are identical, and otherwise the comparison is an error that asks for a fact (rules.md G.5.3). A comparison that needs a term with no normal form (a trap, or running out of fuel) is reported as "type not comparable", not as a mismatch (rules.md G.5.4). There is no subtyping and there are no implicit conversions.
- There are no implicit conversions between numeric types. A numeric conversion is written with `as`, as in `x as u8`.
- `bool as T` for any integer type `T` yields `0` for `false` and `1` for `true`. Converting an integer to `bool` with `as` is an error (write `x != 0`).
- Converting a floating-point value to an integer type truncates toward zero. A value that is NaN, or outside the range of the target type, traps at run time.
- Conversion between a raw pointer and an owned or borrowed type, between distinct raw pointer types (`ptr(T) as ptr(U)`), or between a raw pointer and an integer (`ptr(T) as u64` / `u64 as ptr(T)`) requires `unsafe` (§12.3).
- Conversion from `gc(T)` to `own(T)` requires `unsafe`.
- A capture-free function value is accepted where a C function pointer of the same signature is expected, with no conversion written. This includes arguments of C callback parameters and of foreign functions. Elsewhere the conversion is written with `as`, as in `f as (i32) -> i32`.
- A closure is not accepted where a function pointer is expected. Passing one is error E016. A function pointer does not convert to a closure.

## 5. Literals

- **Integer literals:** `42`, `0xFF`, `0o17`, `0b1010`. Underscores may separate digits. Without a type from context, an integer literal is `i32`. A literal written with a leading `0` and no base letter is decimal (`010` is ten); octal is always written `0o`.
- **Floating literals:** `1.5`, `1e9`, `2.5e-3`. Without a type from context, a floating literal is `f64`. Write `f32` explicitly where single precision is wanted, for example `const x: f32 = 0.1;`.
- **Boolean literals:** `true` and `false`.
- **Null:** `null`, the null raw pointer (§4.2).
- **String literals:** `"text"`, of type `str`. Escapes are `\n`, `\t`, `\r`, `\0`, `\\`, `\"`, and `\xHH`.
- **Character literals:** `'a'`, `'é'`, `'\u{1F600}'` have type `char`. Escapes are those of string literals, plus `\u{HEX}`. A character literal that is not one scalar value is an error.
- Raw string literals are **TBD**. A string literal's escapes are the only form.

## 6. Declarations

### 6.1 Variables
- `const x: T = e;` declares an immutable binding of type `T` with value `e`.
- `const x = e;` declares an immutable binding whose type is that of `e`.
- `var x: T = e;` declares a mutable binding. `var x = e;` and `const x = e;` infer the type bidirectionally from `e` and subsequent uses (`spec/type-inference.md`). Private `fn` declarations may also omit parameter and return types.
- The `const` and `var` keywords follow Zig's bindings (research-docs/zig.md, Variables).
- Immutability of a `const` binding is a rule of the language, checked before lowering. The C output may omit the C `const` qualifier, so a `const` binding is not guaranteed to be a C `const` object in the generated code.
- A declaration without an initializer gives zero initialization: `var x: T;` is zero of `T`, as struct fields are (Q29). Reading an uninitialised value does not exist. A `const` must have an initializer; `const x: T;` is an error. The exception is a type that contains `own(T)`: its declaration must be given an initial value (§4.3, Q44).

### 6.2 Scope
- A name is visible from its declaration to the end of its block.
- A name may not be declared twice in the same block.
- A name declared in one branch of a conditional is not visible after it.
- A name may not shadow a name of an enclosing block; declaring one is an error.

### 6.3 Functions
- A function literal has the form `(params) [-> R] => body`, where the body is an expression or a block `{ statements }`. The optional result type `-> R` comes before `=>`.
- A named function has one of two forms:
  - `const name = (params) -> R => { ... };`
  - `fn name(params) -> R { ... }`
- In both forms the return type follows `->`. A function with no value returns `void`, written `-> void`.
- Both forms declare the same kind of function and may be used interchangeably.
- Closure literals use only the `=>` form. They are not named with `fn`.
- Parameters are immutable unless declared `var`.

### 6.4 Constants and globals
At the top level of a unit:
- `const NAME: T = e;` declares a compile-time constant. Its initializer must be a compile-time constant expression (or a function literal, §6.3); runtime-computed top-level `const` initializers are an error.
- `var NAME: T = e;` or `var NAME: T;` declares a mutable static-storage global. Its initializer, if given, must be a compile-time constant expression; if omitted, it is zero-initialized (§6.1). A top-level `var` or `const` may not have a type containing `own(T)` (static globals are never dropped). Top-level `var` globals lower directly to C99 static-storage variables with no pre-`main` runtime initialization.
- A `const` in a block is an immutable local binding (§6.1), and its initializer may be any expression of the right type.

### 6.5 Type declarations
`struct` declarations are described in §4.3a. `enum` declarations, plain and with payloads (tagged unions), are described in §4.3b. Enumerations take part in `match` (§8.4). A C-style `union` and type aliases are **TBD**.

### 6.6 Visibility
- A top-level item is private to its translation unit by default. The keyword `pub` makes it visible to other translation units. `pub` applies to functions, methods, constants, structs, and enums.
- A private item is invisible in other units, so two units may each define a private item with the same name and different signatures. This is the `static` function of C.
- A struct is visible in another unit only when it is `pub`, as functions are. A `pub` struct declared in an `include`d unit is visible to every unit that includes it. Struct fields are private to the defining translation unit by default; marking a field `pub field: Type` makes it accessible (and constructible in struct literals) from other units.
- A method (§6.7) is private by default and is `pub` only when marked. A method is declared in the unit that declares its type, and two declarations of the same method for one type are an error (§6.7).
- The C name of a method is `TypeName_method`. Only `pub` methods have external linkage, so two `pub` methods with one name are a link error; a private method never clashes at link time. A user function whose name is `TypeName_method` and that is `pub` clashes with a `pub` method of that name, and the compiler reports the clash at the function.
- `static` and `extern` are not used for visibility; `pub` is the only visibility keyword (§1.4).

### 6.7 Methods
A method is a function declared with a type name before its name. The receiver is an explicit first parameter named `self`, with an explicit type:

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
- Method-call syntax: `c.m(args)` is sugar for the qualified call `C.m(adj(c), args)` to `fn C.m` in the unit that declares `C` (requiring `pub` outside that unit, §6.6); run-time dispatch is **TBD** (rules.md H.5, H.6). `Circle.area(&c)` is the same call written out. Receiver adjustment `adj(c)` depends on the declared `self` mode and `c`'s static type:
  - `self: T`: `const T` or `var T` copies if `Copy` else moves; `var own(T)` moves; `ref(T)`, `mut(T)`, and `gc(T)` are errors.
  - `self: ref(T)`: `const T`/`var T` forms `&c`; `ref(T)` passes `c`; `mut(T)` reborrows as `ref(T)` (§7.2); `own(T)` and `gc(T)` deref-borrow `&*c` (§7.2).
  - `self: mut(T)`: `var T` forms `^c`; `mut(T)` reborrows as `mut(T)` (§7.2); `var own(T)` deref-borrows `^*c` (§7.2); `const T`, `const own(T)` (deep `const`), `ref(T)`, and `gc(T)` (E001) are errors.
- Calling `x.m()` where `x` has an abstract type parameter `T` is an error: only operations listed in `T`'s requirements are in scope (rules.md H.5).

## 7. Expressions

### 7.1 Operators
Operators are listed from the highest precedence to the lowest. Binary operators are left-associative.

| Operators | Notes |
|---|---|
| `f(x)`, `a[i]`, `x.f`, `T{...}` | postfix |
| `x as T` | conversion; it applies to a postfix expression, so `-x as T` is `-(x as T)` (Annex C) |
| `-x`, `!b`, `~x`, `&x`, `^x`, `*p` | prefix; `&x` shared borrow, `^x` exclusive borrow |
| `*`, `/`, `%` | integer division truncates toward zero |
| `+`, `-` | |
| `<<`, `>>` | `>>` on signed values is arithmetic |
| `&`, `^`, `\|` | bitwise |
| `==`, `!=`, `<`, `<=`, `>`, `>=` | comparison |
| `&&`, `\|\|` | short-circuit logical operators on `bool` |
| `=`, `+=`, `-=`, `*=`, `/=`, `%=`, `&=`, `\|=`, `^=`, `<<=`, `>>=` | assignment |

- Indexing `x[k]` is defined through the requirement `Index(T, K, V)` (rules.md B.3, B.7). When `x` has type `T`, `x[k]` means `get(&x, k)`, and when `x` already has type `ref(T)` it means `get(x, k)`, with the `get` that the satisfaction of `Index(T, K, V)` binds. `get` returns `V` by value, so `x[k]` yields a copy of the element.
- `IndexRef(T, K, V)` is the requirement whose `get` returns a shared borrow `ref(a, V)`, `IndexMut(T, K, V)` is the requirement whose `get_mut` returns an exclusive borrow `mut(a, V)`, and `IndexSet(T, K, V)` writes through the index (inserting or replacing for a hashtable). Syntax and place context select the requirement:
  - `x[k]` in value position uses `Index` and yields `V` by copy;
  - `&x[k]`, `x[k].field`, and `x[k].method()` in shared-place position use `IndexRef` and yield `ref(_, V)`;
  - `^x[k]`, `x[k].field = v`, and `x[k].mut_method()` in exclusive-place position use `IndexMut` and yield `mut(_, V)`;
  - `x[k] = e` uses `IndexSet`.
  A type may satisfy any subset of these four requirements, at most once per requirement for a given `(T, K)` (rules.md H.2). Range indexing `a[i..j]` and `^a[i..j]` (§4.3) are slice constructions, not `Index*` calls.
- Arrays, slices, `str`, and hashtables get compiler-provided satisfactions in the prelude only (rules.md G.4.0): `str` and `[]T` satisfy only `Index` and `IndexRef`; arrays, `^[]T` (`slice_mut`), and mutable hashtables satisfy all four (with `Index` only when `V: Copy`). Arrays and slices take an integer index of any integer type (§4.3). A growable array takes an integer index. A hashtable takes a key of its key type.
- An index into an array, slice, or growable array is bounds-checked (§4.3). An index into a hashtable whose key is absent traps in safe code: it is the run-time check of the `requires` clause of `get` (rules.md B.4). A checked lookup that reports absence is part of the library (§4.5).
- Bitwise operators (`&`, `|`, `^`, `~`) apply to all signed and unsigned integer types using their two's-complement bit representation, and do not apply to `bool`.
- Equality (`==`, `!=`) is defined on integers, floats (IEEE-754: `NaN != NaN`), `bool`, `char`, plain enums, `ptr(T)`, and capture-free function pointers. Ordering (`<`, `<=`, `>`, `>=`) is defined on integers, floats, `char`, and `ptr(T)` (pointer ordering is allowed only inside `unsafe`). Structs, arrays, payload enums, and `str` have no built-in `==`.
- Shift counts: a shift whose count is negative or not below the width of the left operand traps at run time (Q35).
- Division and remainder by zero are rejected at compile time when the divisor is provably zero. Otherwise they trap at run time, with a diagnostic naming the operation. `MIN / -1` and `MIN % -1` for signed types are handled the same way: rejected when provable, otherwise a trap.

### 7.2 Borrows and dereference
- `&x` creates a shared borrow of the place `x`, and `^x` creates an exclusive borrow of it (§4.2).
- `*p` requires `p` to be a valid, non-dangling borrow or an owned pointer. Dereferencing a raw pointer requires `unsafe`.
- Field access through a pointer or borrow is automatic: `p.f` means `(*p).f` when `p` is a borrow or an `own` pointer to a struct. Indexing through a borrow or an `own` pointer is automatic too. A raw `ptr(T)` is covered by the `unsafe` rule below.
- In C99 output, field access through a pointer or borrow lowers to `->`: `p.f` becomes `p->f`. A borrow lowers to the C pointer it wraps, so the same `->` applies to `ref` and `mut` values.
- **Auto-dereference through borrows.** Field access and indexing apply to a `ref(_, T)` or `mut(_, T)` value as if it were `T`: `c.data` with `c: mut(_, Chunk)` means `(*c).data`. The same applies to `ptr(T)` only inside `unsafe`.
- **Deref-borrowing and reborrowing.** Applying `&p` or `^p` to an `own(T)` place borrows the owned `T` (yielding `ref(_, T)` or `mut(_, T)`, with `^p` requiring `p` to be a `var` binding), unless a borrow of `own(T)` itself is explicitly expected. Applying `&m` or `^m` to a `mut(a, T)` place reborrows the pointee as `ref(b, T)` or `mut(b, T)` with `b` bounded by `a`, freezing `m` for the duration of `b` (§10.4).

### 7.3 Pointer arithmetic
Pointer arithmetic on a raw pointer `ptr(T)` requires `unsafe`, because forming a pointer outside its object is undefined in C. Inside `unsafe` it is allowed, and the result has the same type and access as its operand. Pointer arithmetic on `ref` and `mut` values is not part of the language: a borrow is converted to a raw pointer only inside `unsafe`.

### 7.4 Assignment and moves
- Assigning an owned value moves it (§10.2).
- Assigning through a borrow writes to its target. Writing through a shared borrow is error E003.

### 7.5 Calls
- Arguments are evaluated left to right, and every argument is evaluated before the call.
- A borrow passed as an argument is live for the duration of the call, unless the result holds it (§10.5).
- Method-call syntax `c.area()` is defined in §6.7 (rules.md H.5).

### 7.6 Closure literals
- `(params) => expr` is a function value. Captures are implicit. An explicit capture list `[x, &y] (params) => ...` is also allowed.
- A capture of a borrow carries that borrow's lifetime (§10.6).

### 7.7 Conditional and `match` expressions
In expression position, `if c { ...; v } else { ...; w }` requires an `else` branch, and both blocks end in a value of the same type. There is no implicit unit value. A chain is written `else if`. It lowers to a C conditional or to a temporary, and it is part of the core that `judge` evaluates (rules.md D.3). (For `if` in statement position, where `else` is optional, see §8.3.)

`match` (§8.4) may also be used in expression position: every arm block must end in a value of the same type.

## 8. Statements and control flow

### 8.1 Expression statements
An expression followed by `;` is evaluated and its value discarded.

### 8.2 Blocks
A block `{ ... }` introduces a scope (§6.2).

### 8.3 `if`
In statement position, `if cond { ... }` has an optional `else { ... }` or `else if cond { ... }` branch. The condition has type `bool`; any other type is an error. (In expression position, `else` is required; see §7.7.)

### 8.4 `match`
`match` is the only multi-way branch. `switch` is not part of the language.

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
- For an enumeration or tagged union, every variant must be covered (either explicitly or by `default` when intentionally non-exhaustive), or the diagnostic lists the missing variants (FR-14.5).
- `match` lowers to a C99 `switch` when every pattern is an integer literal or `default`, and to an `if` chain otherwise.

### 8.5 Loops
- `while cond [decreases(e)] { ... }` repeats while `cond` is `true`.
- `for i in lo..hi { ... }` iterates over the half-open range `lo` to `hi - 1`.
- `for x in s { ... }` iterates over the elements of a slice, array, or `str`: `x` is a copy when the element type is `Copy`, and `ref(_, T)` otherwise. `for x in ^s { ... }` iterates with `x: mut(_, T)` over a `var` array or `^[]T` (`slice_mut`).
- `for (init; cond; step) [decreases(e)] { ... }` is the C-style form.
- The optional `decreases(e)` clause names a non-negative integer termination measure that strictly decreases on every iteration (§9.7).
- `for` loops may be generated by compile-time functions (§3.5).
- `break` and `continue` leave or continue the innermost loop, or an enclosing labelled loop (`name: while ...`, `break name;`, `continue name;`, `spec/control-flow.md` §3).

### 8.6 `goto`
`goto` is allowed only inside an `unsafe` block, and only to a label in the same block or an enclosing one. A `goto` outside `unsafe` is an error. A jump may not enter the scope of an owned declaration, inside or outside `unsafe`.

### 8.7 `return`
`return e;` leaves the function with the value `e`. `return;` is allowed in a function whose result type is `void`. A function whose result type is not `void` must return a value on every path.

### 8.8 `defer`
Block-scoped `defer { ... }` and error-exit `defer (e) { ... }` run in LIFO order interleaved with `own(T)` drops on every scope exit (`spec/control-flow.md` §1).

### 8.9 `unsafe`
`unsafe { ... }` marks a block that performs unsafe operations (§12).

## 9. Functions

### 9.1 Declaration
A named function takes either form of §6.3. Parameters have the form `[var] name: Type` (immutable unless marked `var`, §6.3). A parameter's type carries its ownership or borrow constructor (§9.2).

### 9.2 Parameter ownership
- `own(T)`: the function takes ownership. The caller's value is moved into the parameter. The function must free it or move it on every path.
- `ref(T)` or `ref(a, T)`: the function borrows the argument for the duration of the call.
- `mut(T)` or `mut(a, T)`: the function holds an exclusive borrow for the duration of the call.
- `ptr(T)`: a raw pointer. The parameter carries no checks; using it requires `unsafe` to dereference.

### 9.3 Result type and borrows
- A function whose result is a pointer or borrow must name the parameter or parameters the result borrows from. The name is a lifetime parameter declared among the parameters:

```
const list_get = (a: lifetime, list: ref(a, List), i: u64) -> ref(a, Item) => { ... };
```

- A missing or incorrect annotation is error E010. The diagnostic gives the signature, the return expression that creates the dependency, the parameters involved, and a suggested annotation.
- A function whose result is a value holds no borrow.
- Lifetimes inside a function body are inferred (§10.5).

### 9.4 Nested functions
Named functions nested inside another function are not part of SafeC. Anonymous functions (§4.6) and closures (§9.5) cover the cases a nested function would cover.

### 9.5 Closures
- A closure is a function literal that captures at least one variable of the function it appears in. A function literal that captures nothing is an anonymous function (§4.6).
- A capture-free function value is accepted where a function pointer is expected (§4.8).
- Closure environment storage is explicit and follows §11.1:
  - **Non-escaping stack closure:** `ref(a, (A) -> R)` (sugar `&((A) -> R)`) for a closure whose environment is immutable (shared captures only), or `mut(a, (A) -> R)` (sugar `^((A) -> R)`) for a closure that mutates captured state. Its environment lives on the defining frame's stack, and its lifetime `a` is bounded by that frame. Returning it or storing it past `a` is error E014. Lowering produces a two-pointer C struct `{ fn_ptr, env_ptr }`.
  - **Escaping owned closure:** `own((A) -> R)`, created explicitly with `alloc_own((params) -> R => body)`. It captures by value/move (capturing a local borrow is error E014) and may be stored and returned. It is freed with `free(f)` or dropped at scope end like any `own(T)`. Lowering produces a three-pointer C struct `{ fn_ptr, drop_ptr, env_ptr }`, where `drop_ptr` releases any captured `own(T)` fields in reverse capture order before freeing the environment.
  - **Escaping GC closure:** `gc((A) -> R)`, allocated explicitly from the GC arena (§11.4).
- A closure that mutates captured state requires exclusive access (`mut(a, (A) -> R)` / `^((A) -> R)`) so mutable environments cannot be aliased or called re-entrantly (§10.4).
- A closure that outlives a borrow it captured or its defining stack frame is error E014.

### 9.6 Composition and currying
A function may take closures as parameters and return an escaping closure (`own((A) -> R)` or `gc((A) -> R)`). Partial application is provided by library functions over closures.

### 9.7 Recursion
Recursion is allowed. A function that a proposition or a type argument unfolds, and every proof def, takes the structural termination check of rules.md C.4. A range `for` passes. A `while` or C-style `for` passes when it carries a verified `decreases(e)` termination measure (§8.5); without one, it does not pass, and each law that unfolds such a function records `termination of f` as an assumption (rules.md G.4.2, C.6). All other code is not checked for termination. Compile-time code is bounded by the fuel budget of §3.2.

### 9.8 Generic functions and templates

- **Compile-time functions.** A `fn @name` takes syntax (tokens and ASTs, §3.5), and its arguments are not evaluated. `eval(e)` evaluates an expression at compile time when a value is needed. A type parameter `T: type` receives a type as a value. There is no monomorphisation and no type matching: the call is replaced by the token stream the function returns (§3.1).
- **Monomorphised generic functions and structs** are specified in `spec/generics.md` (using `T: type`, `a: lifetime`, and `const n: u64` parameters).
- **Templates** are the one kind of compile-time function whose value parameters are evaluated. A template is a quoted block with a parameter list and optional constraints:

```
const max = quote(T: type, a: T, b: T) {{ if lt(a, b) { b } else { a } }} where T: Ord;

const m: i32 = max(i32, x, y);
```

- **Parameter kinds.** `T: type` receives a type. It may be given explicitly at a call or inferred from the value arguments when unambiguous (`spec/type-inference.md`). A value parameter `a: T`, where `T` is a type, is evaluated once at the call, in order, and bound to a fresh local. A syntax parameter (`e: expr`, `s: stmt`, `x: ident`, and the other refined categories) receives unevaluated syntax and is used only as `$e`. A template must have a parameter list.
- **Checking at definition.** The body is type-checked and borrow-checked once, where it is defined. Each type parameter is abstract, and the `where` constraints are all that is known about it. On an abstract type the body may use only the operations of its constraints (requirements, §9.9), moves and borrows, and the type as an argument to a type constructor. Any other use is error E512, which names the operation, the parameter and the constraints in scope. A copy of an abstract value needs `Copy(T)` (see below).
- **Constraints.** `where T: R` is sugar for `where R(T)`. A requirement with several parameters is written in full, as in `where Index(T, K, V)`. Before a call is spliced, each constraint is checked: when no satisfaction exists, the call fails with E505, which names the requirement with its arguments, the failing clause, the template and its definition, and the call site. A duplicate satisfaction is E506. A semantic constraint with a mode (§9.9) is discharged with the arguments substituted; a failure is E500.
- **Instantiation.** A call is replaced by a block spliced into the caller. Each requirement operation is bound to the function that the unique satisfaction names (rules.md H.4). How instantiation is implemented is an implementation detail that the spec does not fix. The first implementation splices at each call site. A later implementation may share code between calls, for example by monomorphisation, without changing the meaning of a program.
- **Hygiene.** Identifiers in the body resolve at the definition. Value-parameter locals are fresh, so a call-site name cannot capture them. A call-site name enters only through a syntax parameter and `$`.
- **Computed type arguments** are allowed, for example `max(ptr(i32), ...)`. They are compared under G.5 (E501, E502).
- **Copy.** `Copy(T)` is a prelude requirement with no operations. The compiler satisfies it for exactly the copyable types: primitives, `ptr(T)`, `gc(T)`, and arrays, structs and enums whose parts are all copyable. A type that contains `own` is not copyable. User code may not write `satisfy Copy` (rules.md G.4.0).
- **TBD.** Operators on constrained parameters, where `lt` is written until a requirement can bind `<` (F.2 #7); a spelling for compile-time constant parameters (`const n: u32` is proposed); generic structs (proposed as type constructors, `fn @Vec(T: type) -> type`, with templates kept to expressions).
- Law, contract, and proof syntax is in §9.9. The rules are in `spec/rules.md`; `spec/proofs.md` is a placeholder.

### 9.9 Requirements, laws, contracts, and proofs
This section lists the forms. The rules are in `spec/rules.md` (parts B to D, G, H, I), which is normative for them. Decisions are in Annex A (Q-P1, Q-P2, Q-P3, G.4, G.5, H, I).

- `requirement Name(T: type, ...) { ... }` is a named set of operations and laws over type parameters. `satisfy Name(Args) { ... }` states that a type meets it, binding each operation to a function with `const`. A satisfaction is written in the unit that declares the type, and at most one exists for a requirement and argument list in the whole program (rules.md B.3, B.5, H.2, H.3). Primitive types are satisfied only in the prelude (rules.md G.4.0).
- `law name(params) -> P by mode;` states a proposition over its parameters and the mode that discharges it (rules.md B.2).
- A contract is `requires(e)` and `ensures((r) => e)` after a signature, with `by mode` for the `ensures` clauses. `old(x)` appears only in `ensures`, for a `mut` parameter of copyable type (rules.md B.4, G.4.6). At a call site in ordinary code, `requires` is discharged statically only by the fuel-free structural judgment `G |- e ==> b` (rules.md C.3a); if `b = false` it is a compile-time error, otherwise it lowers to a run-time trap (`runtime` gate level).
- `prop` is a compile-time type of propositions, built with `eq` and `holds` and by implication `(P, Q) -> R` (curried right-associatively for propositions only; runtime function types in §4.6 are uncurried). The prelude has a dependent pair `exists(x: T, P(x))` (rules.md B.1, G.4.7). A proof is a `fn @` whose result is a `prop`, and it is checked, never run (§3.1).
- A `law` and its proof def live in the same translation unit as every function the law unfolds (files brought in by `include` are part of that unit; `prelude/laws.sc` is the sole exception, rules.md B.2, B.9).
- A `law` and its proof def may list, after their value parameters, hypothesis parameters whose type is a proposition. Multiple hypothesis parameters desugar right-associatively (`law name(x: T, h1: P1, h2: P2) -> Q` is `law name(x: T) -> (P1) -> ((P2) -> Q)`), and each may mention only preceding value parameters. Hypothesis parameters are erased and forbidden in runtime functions, structs, `const` values, `match`, and `if` (rules.md B.2).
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

A reference-counted mechanism is **TBD**.

### 11.2 Explicit allocation
- `alloc_own(T)` allocates one zero-initialized value of type `T` and returns an `own(T)` pointer to it. `alloc_own(expr)` allocates storage and initializes it with the value of `expr` (including struct literals `T { ... }` and escaping closure literals `(params) -> R => body`, §9.5); a struct with an `own(T)` field must be given that field in the literal (Q38). In C99 output this uses `calloc(1, sizeof(T))`, and an allocation failure aborts the program.
- The program releases the allocation with `free(p)`, or moves it.

```
const c: own(Chunk) = alloc_own(Chunk);
```

**Semantics.** `alloc_own(T)` allocates zeroed storage for one `T` with `calloc` (§13.1) and returns an `own(T)` pointer. It fails by aborting the program when allocation fails. `free(p)` on an `own(T)` pointer lowers to `free` of the same address. Neither builtin is a safe alternative to the checks of §10; they are the explicit allocation mechanism of §11.1.

### 11.3 Arenas
- An arena owns the allocations made in it. They are freed together when the arena is destroyed.
- A borrow from an arena carries the arena's lifetime and may not outlive the arena. Using it after the arena is destroyed is error E011.
- An object cannot be freed on its own inside an arena; freeing one is an error.
- The arena runtime is C99 code in libsafec. Only programs that name it link it.
- The arena API (creation, destruction, allocation) is **Library**. The names used in this document are placeholders.

### 11.4 Garbage-collected memory
- `gc(T)` values are allocated only from the designated GC arena.
- A `gc(T)` value has no `free` and is never `own(T)`. Applying `free` to one is error E012.
- `gc(T)` is `Copy`: copying a `gc(T)` handle copies the pointer, enabling shared and cyclic graphs. Because handles may alias at run time, safe code may form only shared borrows (`&g` -> `ref(T)`) of a `gc(T)` value; forming an exclusive borrow (`^g`) directly on `gc(T)` is error E001. Checked mutation of GC-managed data is provided via an interior-mutability cell type in `libsafec` (or `unsafe`). The freeing rules of §10.3 do not apply to `gc(T)`.
- A borrow of a `gc` object needs no lifetime name, because the collector keeps the object alive while any reachable reference to it exists.
- Moving an `own(T)` into the collector is an explicit conversion, and it consumes the owner. Converting `gc(T)` back to `own(T)` requires `unsafe`.
- The GC arena is bound to a collector through a fixed binding interface in libsafec. The first binding is Boehm–Demers–Weiser libgc, linked explicitly; as a conservative stack-scanning collector, this runtime binding is platform-dependent C outside core SafeC's strictly-conforming C99 guarantee (§0.3). The binding interface is **Library** (libsafec). The `Dyn` value type and `--dynamic` scripting mode (`spec/dyn.md`) build on `gc(T)`.
- An allocation in the GC arena outside its rules is error E013.

### 11.5 Closure environments
Closure environments follow the explicit allocation rule of §11.1 (§9.5). Non-escaping closures (`ref` / `mut`) allocate their environment on the defining frame's stack with zero heap allocation. Escaping closures allocate explicitly via `own((A) -> R)` (`alloc_own`) or `gc((A) -> R)` (GC arena).

### 11.6 Growable arrays and hashtables
Growable arrays and hashtables allocate by the mechanisms of §11.1. Growth or rehashing is an exclusive access to the container. A borrow of an element held across it is error E015.

## 12. Unsafe

### 12.1 Forms
`unsafe` has two forms. There is no file-level or unit-level unsafe mode.
- **Block:** `unsafe { ... }` marks code that performs unsafe operations. The ownership and borrow rules are not checked for those unsafe operations, but automatic scope-end drops (§10.3) still run for `own(T)` locals declared inside the block unless they are moved or explicitly freed.
- **Declaration:** `unsafe fn name(params) -> R;` or `unsafe fn name(params) -> R { ... }` marks a function as unsafe to call. The qualifier applies to the function. Every call to it outside an `unsafe` block is an error.

Foreign functions (§13.3) are declared in these forms.

### 12.2 Rules
- Safe code calls an `unsafe` function only inside an `unsafe` block. The enclosing function stays safe.
- Unsafe code calls a safe function without a marker.
- The body of an `unsafe` function is checked like any other code. An unsafe operation inside it must be written in an `unsafe { }` block.
- Code outside `unsafe` is fully checked, including when it calls code that is inside `unsafe`.

### 12.3 Operations allowed in `unsafe`
- Calling `unsafe` functions and foreign functions.
- Dereferencing raw pointers, including writes through them. A raw pointer may be `null`; dereferencing it is undefined.
- Converting raw pointers to `own`, borrowed, or `gc` types.
- `realloc`, intrusive data structures, and access to hardware-mapped memory via `volatile_read(p)` and `volatile_write(p, v)` (§13.1).
- Reinterpreting memory through a pointer cast. Reading an object through a type that does not match the object is undefined behaviour, as in C.

### 12.4 Operations never allowed
- A file-level or unit-level unsafe mode.
- An unsafe operation outside an `unsafe` block.

## 13. Library and foreign functions

### 13.1 Builtin functions
The builtin library provides the types of §4 and the allocation operations of §11. Its module layout is **Library**.

| Builtin | Meaning |
|---|---|
| `alloc_own(T)` | Allocates one `T` and returns an `own(T)` pointer (§11.2). Lowers to `calloc(1, sizeof(T))`; `calloc` is a C99 name, so `<stdlib.h>` is included. |
| `free(p)` | Releases an `own(T)` pointer (§10.3). |
| `raw_ptr(s)` | The raw pointer to the first element of a slice, array, or `str`. For an array, the array decays to a pointer to its first element. For a slice or `str`, the result is its pointer field. |
| `.len` | A read-only field of slices, arrays, and `str` holding their length (`u64`). |
| `swap(a, b)` | Exchanges the values of two exclusive borrows `a: mut(T)` and `b: mut(T)`, allowing owned values to be moved out of structs or arrays by replacing them with another valid value. |
| `volatile_read(p)` | `unsafe`: reads a `T` from raw pointer `p: ptr(T)` with C99 `volatile` semantics (`*(volatile T *)p`). |
| `volatile_write(p, v)` | `unsafe`: writes `v: T` to raw pointer `p: ptr(T)` with C99 `volatile` semantics (`*(volatile T *)p = v`). |

Every builtin is a safe function unless its declaration is `unsafe`.

### 13.2 C-ABI aliases
Platform-sized C types are provided as aliases in libsafec, and they are used only at the foreign function boundary: `c_int`, `c_uint`, `c_long`, `c_ulong`, `c_char`, `c_size`, and similar. Each `c_*` name is an alias of a SafeC primitive, not a distinct type. Being primitive, it is satisfied only in the prelude (rules.md G.4.0). The rest of the language uses the fixed-width types of §4.1.

### 13.3 Foreign functions

A foreign function is a C function the program calls and the compiler does not define. SafeC declares it with `unsafe fn` or in an `extern` block:

```
unsafe fn write(fd: i32, buf: ptr u8, n: u64) -> i64;
unsafe fn open(path: ptr u8, flags: i32, ...) -> i32;

extern "C" {
    fn read(fd: i32, buf: ptr u8, n: u64) -> i64;
    fn close(fd: i32) -> i32;
}
```

**Declaration.** Every function in an `extern "C"` block is unsafe to call and uses the target's C calling convention (§2.4). `"C"` is the ABI specifier (as in C++). A declaration with no body names a symbol that the link step provides. Its signature is trusted; SafeC does not check the foreign code.

**Prototypes.** The compiler emits a C prototype for each foreign function that the program calls, from the SafeC signature, using the C type mapping below. The prototype is the only declaration of that name in the output.

**Type mapping.** A SafeC type in a foreign signature lowers as follows:

| SafeC | C |
|---|---|
| `i8`, `i16`, `i32`, `i64`, `u8`, `u16`, `u32`, `u64` | `int8_t` … `uint64_t` (from `<stdint.h>`) |
| `bool` | `bool` (from `<stdbool.h>`) |
| `void` | `void` |
| `ptr(T)`, `own(T)`, `ref(_, T)`, `mut(_, T)` | `T *` |
| `ptr(void)` | `void *` (`void` is the pointee here, §4.1) |
| `c_int`, `c_long`, and the other `c_*` aliases (§13.2) | the matching C type |

A `ptr(T)` argument is passed as is when its C type matches the parameter. Where the parameter's C type differs (for example a `ptr u8` passed to a `const char *` parameter), the call inserts an explicit C cast. A C-ABI-compatible `struct` (one whose fields are primitives, C-ABI aliases, raw pointers, or other C-ABI-compatible structs — no `slice`, `str`, or payload `enum`) may be passed and returned by value; the compiler emits its C `struct` definition before the foreign prototype. A slice or an array cannot be passed by value to a foreign function; a pointer to its first element is passed instead.

**Standard headers.** The output includes a C standard header only for a name that the C99 standard library defines, and only the header that declares that name. Names outside the C99 standard library, such as `read`, `write`, `open` and `close`, are declared by their SafeC prototypes and no header is included for them. The output includes no POSIX header.

**Variadic functions.** A foreign function that is variadic in C is declared with `...` after its fixed parameters. A call must match the declaration: the arguments after the fixed ones are passed as variadic arguments. A foreign function declared without `...` must not be called as if it were variadic. SafeC functions cannot be variadic: `...` is only a foreign declaration form (Q40). The extra variadic arguments must be `i32`, `u32`, `i64`, `u64`, `f64`, or a pointer, after the C default promotions (Q35).

**Foreign types and satisfactions.** A C aggregate read by `cinclude` cannot carry a satisfaction or a method. A SafeC `struct` wrapper is required first (rules.md G.4.0).

**Calls.** A call to a foreign function is allowed only inside an `unsafe` block, unless a safe wrapper is provided (§13.4).

**Includes.** `include` brings in SafeC source (§3.3). Each resolved file is included once; a second `include` of the same file is a no-op (Q45). C headers are brought in by `cinclude` (§3.3), which reads their declarations as foreign declarations.

### 13.4 Safe wrappers
A safe wrapper is a SafeC function that calls a foreign function inside `unsafe` and provides a checked interface. Wrappers are the route for library functions that depend on C.

## 14. Undefined and implementation-defined behaviour

### 14.1 Undefined behaviour
Behaviour is undefined only inside `unsafe` (§12). Outside `unsafe`, the checker rejects the program or the runtime defines the behaviour.

### 14.2 Status of C's undefined behaviours

| Behaviour | Status in SafeC |
|---|---|
| Use after free, double free | compile error where provable (§10.3); undefined inside `unsafe` |
| Use of a moved value | compile error (E002) |
| Data race | prevented statically in safe code by `scope`/`Send`/`Sync` (`spec/concurrency.md`); undefined inside `unsafe` |
| Out-of-bounds access | run-time error, with checks on by default (§4.3); undefined when the checks are disabled |
| Division by zero, `MIN / -1` | compile error when provable; otherwise a run-time trap (§7.1) |
| Float-to-integer conversion out of range or NaN | a run-time trap (§4.8) |
| Integer overflow | wraps for all integer types (§4.1) |
| Uninitialized variable read | does not exist: declarations are zero-initialised (§6.1) |
| Typed memory aliasing | undefined inside `unsafe`, as in C |
| Null pointer dereference | undefined inside `unsafe`; compile error outside |

### 14.3 Implementation-defined behaviour
- Sizes and alignments of aggregates follow the C rules for the target. SafeC does not reorder struct fields.
- The exit status of a program whose `main` returns `void` is 0.

## 15. Diagnostics

### 15.1 Form
A diagnostic has a file, a line, a column, a severity (error or warning), a code, a message, and, where possible, a suggested fix. Diagnostics are sorted by position.

Diagnostics are a primary part of the language. Every error in a single run is reported, not only the first. Each diagnostic is available as a structured, machine-readable record with the same fields as its human-readable form. A diagnostic for a compile-time failure gives the call path through the interpreter. Each code has a long-form explanation that the tool can print. A diagnostic that has a machine-applicable fix gives it. A JSON output mode is **TBD**.

### 15.2 Codes

| Code | Meaning | Sections |
|---|---|---|
| E001 | Conflicting access to a value while a borrow of it is live | §10.4 |
| E002 | Use of a moved or freed value | §10.2, §10.3 |
| E003 | Write through a shared borrow | §10.4 |
| E010 | Missing or incorrect lifetime annotation on a pointer or borrow result | §9.3 |
| E011 | Borrow from an arena used after the arena was destroyed | §11.3 |
| E012 | `free` applied to a `gc` value or a non-owned pointer | §10.3, §11.4 |
| E013 | `gc` allocation outside the GC arena | §11.4 |
| E014 | Closure outlives a borrow it captured | §9.5 |
| E015 | Element borrow held across growth or rehashing of its container | §11.6 |
| E016 | Closure passed where a function pointer is expected | §4.8, §9.5 |
| E500 | Proof or law not accepted by the checker | §9.9, rules.md C.6 |
| E501 | Types not comparable: a term has no normal form (trap or fuel) | §4.8, rules.md G.5.4 |
| E502 | Neutral type where equality is needed; a fact is required | §4.8, rules.md G.5.3 |
| E503 | Proof depends on unsafe, foreign, allocation, mut writes or var globals | §9.9, rules.md C.5 |
| E504 | Recursive proof definition fails the structural termination check | §9.7, rules.md C.4 |
| E505 | Requirement has no satisfaction for the given type arguments | §9.9, rules.md H.4 |
| E506 | Two satisfactions of one requirement for the same type arguments | §9.9, rules.md H.2 |
| E507 | Satisfaction written outside the unit that declares the type | §9.9, rules.md H.3 |
| E508 | Satisfaction clause beyond what the requirement allows | §9.9, rules.md G.4.1 |
| E509 | judge rejects a law that the main checker accepted | §15.3, rules.md D.3 |
| E510 | old(x) used outside ensures, or on a parameter that is not mut | §9.9, rules.md G.4.6 |
| E511 | eval(e) of an expression with no compile-time value | §3.5 |
| E512 | Template body uses an operation its constraints do not allow | §9.8 |

- Codes are `E` followed by three digits, grouped by range: E001 to E099 borrows and ownership; E100 to E199 types; E200 to E299 syntax; E300 to E399 compile-time evaluation; E400 to E499 unsafe; E500 to E599 laws, contracts, satisfactions, and proofs (§15.3). Codes already in use keep their numbers.
- Diagnostics for `switch`, for a non-exhaustive `match`, and for a missing `default` arm take codes from the ranges of §15.2 in the syntax and type groups; their exact numbers are assigned with the diagnostic catalogue.

### 15.3 Laws, proofs, and the gate
- A failure of a law, a contract, a satisfaction, or a proof takes a code from the E500 to E599 range. It carries the fields of FR-21.3: the law, the step, the span, the expected and observed terms, the facts and hypotheses in scope, and a suggested fix. The numbers are assigned with the diagnostic catalogue, as for the other groups. A failure by running out of fuel names the function and the steps used (§3.2).
- The gate is `--require=LEVEL`, with levels `proved`, `tested`, `assumed`, strongest first. The default is `tested`, so a default build accepts `proved` and `tested` obligations and rejects `assumed` ones; `--require=proved` enforces full formal proofs (including `decreases(e)` on iterative loops unfolded by laws). An obligation is below the gate when its own status or any status in its assumption set is weaker than LEVEL. A status of `open` or `failed` fails at every level (rules.md G.4.5, C.6).
- The exit status is 0 when every obligation meets the gate level, 1 when some obligation fails, is open, or is below the gate level, and 2 for input errors (rules.md D.2).
- `safec --judge` runs `judge`, a separate program that re-checks the core file. It prints `ALL PROOFS CHECK` when both checkers accept every `by proof` law, and `SOME PROOFS FAIL` otherwise (rules.md D.3). `verdict` is only the result type of a checker; `judge` is the verification program.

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
| REQ-22 generic functions and templates | 9.8, 9.9 |
| REQ-23 arrays and slices | 4.3 |
| REQ-24 decisions needed by the cat example | 2.3, 4.2, 4.3, 4.8, 7.1, 7.2, 8.4, 8.5, 12.1, 13.1, 13.3 |
| design rule 5 C99 output | 0.3, 2.4 |

## Annex A. Decision log

| ID | Topic | Decision |
|---|---|---|
| Q1 | computed `include` strings | allowed; evaluated at compile time |
| Q2 | include search order | two orders. Quoted form (`include("file.sc")`, `cinclude("file.h")`): the including file's directory, then the `-I` directories, then the system directories. Bare form (`include(file)`, `cinclude(file)`): the `-I` directories, then the system directories. Zig's `@import` names build-graph modules and is not adopted, because it needs a build system that SafeC does not define (§3.3) |
| Q3 | compile-time language | SafeC, possibly a subset, run by a built-in interpreter |
| Q4 | macros | typed compile-time functions returning `token`; string definitions are not part of the language |
| Q5 | `when` | may change how the code after it is parsed |
| Q6 | borrow end | last use; a drop at scope end counts as a use |
| Q7 | pointer results | a result that is a pointer names its source; a value result holds no borrow |
| Q8 | pointer types | qualifiers are constructors (§4.2) |
| Q9 | borrows and lifetimes | `ref` and `mut` constructors; lifetimes are parameters `a: lifetime` |
| Q10 | closure capture | implicit; an explicit capture list is also allowed |
| Q11 | closure environment | explicit storage per §11.1: non-escaping stack closures (`&((A) -> R)` / `^((A) -> R)`) and explicitly allocated escaping closures (`own((A) -> R)` / `gc((A) -> R)`) (§9.5, §11.5) |
| Q12 | `match` | replaces `switch`; a `default` arm is required for non-exhaustive matches and omitted for exhaustive `enum`/`bool` matches |
| Q13 | integer and float types | fixed-width names replace C's `int` and `char` |
| Q18 | declarations and FFI | `const` and `var` for bindings (Q31); `=>` for literals; `fn` with `-> R` for named functions; C-ABI aliases in libsafec |
| Q19 | primitive types | fixed-width integers wrap on overflow; `f64` is the default float literal; `f32` is written explicitly |
| Q20 | compile-time calls | no `@` at the call; `when` for conditionals; a name cannot be both runtime and compile-time. `@` appears only in `fn @` definitions (§1.5), so `include` is `fn @include` and is called `include(...)`; the checker domain is `lint`, with no `@` |
| Q21 | generics | a compile-time function takes `T: type` as a value and is run, not monomorphised (I19); a template is a compile-time function whose value parameters are evaluated once, checked at definition, and spliced at each call (§9.8); instantiation strategy is an implementation detail; run-time generics are **TBD** |
| Q22 | arrays and slices | `array(T, N)` and `[N]T`; `slice(a, T)` and `[]T`; range indexing; provable out-of-range is a compile error |
| Q35 | string equality, zero-length arrays, variadic extras, integer literal bases, shift counts | `==` is not defined on `str` (contents comparison is a library function, §4.4); `[0]T` is a type with no storage, and indexing it is an error (§4.3); extra variadic arguments must be `i32`, `u32`, `i64`, `u64`, `f64`, or a pointer after C default promotions (§13.3); an integer literal with a leading `0` is decimal, octal is written `0o` (§5); a shift count not below the operand width traps (§7.1) |
| Q34 | pointer arithmetic, division, float-to-integer | pointer arithmetic on `ptr` requires `unsafe` (§7.3); division by zero and `MIN / -1` rejected when provable, otherwise trap (§7.1); float-to-integer out of range or NaN traps (§4.8, §14.2) |
| Q36 | moves out of a struct | a field cannot be moved out of a struct; use of a field to move it is E002 |
| Q37 | moves through a borrow | moving out of a place reached through `ref` or `mut` is an error |
| Q38 | owned fields | a struct with an `own(T)` field must be given that field in its literal (compile error otherwise); `alloc_own(T { ... })` takes the literal |
| Q49 | visibility and methods | `pub` is the only visibility keyword; top-level items are private by default; types follow the function rule; methods are declared as `fn Type.name(self: &Type, ...)`, `self: ^Type`, or `self: Type` (the receiver mode is the type; `&T` and `^T` are the sugar of §4.2) in the unit that declares the type, private by default; a method name must differ from its struct's fields; the call forms are `Type.name(&x)` and `x.name()` (rules.md H.5) (§6.6, §6.7, §7.5) |
| Q48 | token parameters | a `token` parameter of a compile-time function receives the argument's syntax, unevaluated, so a run-time name in it stays a name at the splice; expr parameters are unevaluated too (§3.5); a compile-time function that needs a value calls `eval(expr)`. Example: `examples/print.sc` |
| Q47 | include and cinclude forms | `include(file)` and `include("file")` for SafeC source; `cinclude(file)` and `cinclude("file")` for C headers; bare form searches like `<file>`, quoted form like `"file"` |
| Q39 | include forms | `include` takes SafeC source, bare (`include(file)`) or quoted (`include("file")`); `cinclude` takes C headers in the same two forms. The bare form searches like `<file>`, the quoted form like `"file"` (Q47) |
| Q41 | struct release | freeing or dropping a struct releases its `own(T)` fields first, recursively, in reverse declaration order |
| Q42 | owner places | every value whose type contains `own(T)` is an owner; moving out of `a[i]` or `*p` is E002 |
| Q43 | assignment to a live owner | assigning drops the old value and takes the new one |
| Q44 | owned elements and declarations | an array element or declaration of a type containing `own(T)` must be given an initial value |
| Q45 | include once | each resolved file is included once; a repeat include is a no-op |
| Q46 | floats at compile time | floating-point values are outside the compile-time subset |
| Q40 | variadic functions | SafeC functions cannot be variadic; `...` is only a foreign declaration form |
| Q33 | foreign functions | declared with `unsafe fn` or `extern` blocks; the compiler emits prototypes from the SafeC signatures; C99 standard names take their standard header, all other names are declared by their prototype; no POSIX headers; variadic foreign functions use `...` (§13.3) |
| Q23 | `cat` entry and externs | `fn main(argc: i32, argv: slice(_, ptr u8)) -> i32` with inferred lifetime; `unsafe fn` and `extern` blocks; `alloc_own`, `free`, `raw_ptr`, and `.len` builtins; auto-deref through borrows and pointers; `mut` to `ref` only through an explicit `&x` |
| Q24 | operators, loops, bounds | `&&` and `\|\|` short-circuit; `while`, range `for`, element `for`, C-style `for`; negative literal patterns; bounds checks on by default, disabled by `--f-disable-boundscheck` |
| Q28 | builtin reference types | type names are `ref(_, T)` (shared) and `mut(_, T)` (exclusive); in type position `&T` and `^T` are sugar for them with the lifetime elided, and a named lifetime needs the constructor form `ref(a, T)` (§4.2); expressions are `&x` and `^x`; `ref_mut` is retired |
| Q26 | borrow expressions | `&x` is a shared borrow and `^x` an exclusive borrow (read "exclusive x"); the mode is written by the operator, not inferred from context. In type position the same characters are the sugar of Q28: `&T` is `ref(_, T)` and `^T` is `mut(_, T)` |
| Q27 | cast and borrow mode | `as` never changes a borrow's mode; a shared borrow cannot become exclusive by conversion |
| Q29 | struct literals | omitted fields are zero-initialized |
| Q30 | field borrows | a borrow of a struct field has the lifetime of the borrow through which the struct is reached |
| Q32 | lowering of spike gaps | field access through pointers and borrows lowers to `->`; `raw_ptr` on arrays and slices; entry point builds the argv slice; pointer arguments to foreign functions are cast; body-less declarations are link-time symbols; standard headers are chosen by the compiler from a table; `const` immutability is a language rule, not a C qualifier; `alloc_own` zeroes via calloc; integer `match` lowers to `switch`; indices of any integer type convert to size_t |
| Q31 | bindings | `const` (immutable) and `var` (mutable) replace `let` and `let mut`, following Zig's variables; `const` names are also used for compile-time constants (§6.4) |
| Q25 | slice literals | none; slices come only from range indexing or array-to-slice conversion |
| Q50 | tagged unions | an `enum` variant may carry a tuple payload; a value is a tag (`u8`, `u16`, or `u32` by variant count) plus a union of the payloads, with no niche optimisation; `match` copies copyable payloads, moves non-copyable payloads when matching an owned value by value (consuming the scrutinee), and binds payloads by `ref`/`mut` when matching `&s`/`^s`; plain enums keep their integer meaning and `as` converts them explicitly; `default` is required only on non-exhaustive matches and omitted when every variant is listed; lowered to a C struct with a tag member and a union member (§4.3b, §8.4) |
| Q51 | indexing | `x[k]` is defined through `Index(T, K, V)` (`get(&x, k)`, or `get(x, k)` when `x` is `ref(T)`; `get` returns `V` by value); `IndexRef` gives a borrow and `IndexSet` gives `x[k] = e`; arrays, slices, and hashtables get prelude satisfactions only (§7.1) |
| Q-P1 | features of propositions | B: dependent types; propositions may mention values in types (rules.md G.0, G.1, G.5; §4.8, §9.9) |
| Q-P2 | meaning of equality | A: definitional, by normal form under the interpreter (rules.md C.3, G.2) |
| Q-P3 | induction | C: induction principles are library functions, each proved by recursive proof defs (rules.md C.4, G.3, I) |
| G.4.0 to G.4.7 | coherence, contract refinement, loop invariants, borrow certificates, checker API, gate, `old` and static `requires`, existentials | decided as in rules.md G.4: satisfactions have the visibility of their type and primitives are satisfied only in the prelude; no loop invariants; checkers return `verdict` and `diag` and `lint` is built in; gate `--require=LEVEL`, default `tested` (§9.9, §15.3) |
| G.5 | type-level equality | terms in types are pure `fn` calls by default, and `pragma(comptime_type_args)` per type constructor may opt in `fn @` calls; neutral types are equal only when written identically (rules.md G.5.1 to G.5.5; §4.2, §4.8) |
| H | dispatch and coherence | traits are satisfactions of requirements; one satisfaction per requirement and type, written in the unit that declares the type; dispatch at compile time; run-time dispatch is **TBD** (rules.md H.1 to H.6; §6.7) |
| I | library proof patterns | common patterns are library proof defs that a user proof includes with `include(...)`, found by the search order of Q2 (rules.md I.1 to I.5) |
| T | concurrency | lexical structured concurrency (`scope`, `start`, `spawn`, contextual `timeout`) with `Send`/`Sync` and scoped borrows (`spec/concurrency.md`; §10.11, §14.2) |
| OI-18 | compile-time values | the set in §3.2: types, integer and `bool` constants, `str`, syntax nodes, `prop`, the prelude pair, and structs, enums, fixed arrays and read-only slices built from them; floats excluded (Q46) |
| OI-21 | templates | template generics are defined in §9.8: compile-time functions with evaluated value parameters, checked at definition, spliced per call; run-time generics are **TBD** |
| OI-25, OI-31 | method-call syntax | `c.area()` is sugar for `C.area(adj(c))` with explicit receiver adjustment; no synthetic built-in requirement (rules.md H.5; §6.7, §7.5) |
| OI-27 | conditional expression | `if` is an expression with a required `else` and same-type branch values (§7.7) |
| OI-36 | laws, contracts, proofs, checkers | §9.9 and rules.md; includes hypothesis parameters (B.2), same-unit law placement (B.2), and ordinary-code `requires` judgment (C.3a); checkers return `verdict` and `diag`; `lint` is built in; `gen` is not a domain |
| OI-10 to OI-13 | methods, satisfactions, constraints | a method has an explicit receiver `self: &T`, `self: ^T` or `self: T` (§6.7); it is declared in the unit that declares its type; satisfactions are written only there, at most one per requirement and type (rules H.2, H.3); constraints are requirements and satisfaction is a fact (rules B.3, B.5); `impl` blocks are **TBD** |
| OI-12 | methods versus fields | a method name must differ from every field name of its struct (§6.7); the prototype predates methods and is not evidence |
| OI-35 | character literals | settled by OI-6 (§4.1, §5) |
| TI | type inference | constraint-based HM in Step 4 on the obligation engine, with call-site monomorphisation for private `fn` (`spec/type-inference.md`; §2.2, §6.1, §9.8) |
| DYN | `Dyn` and `--dynamic` | `Dyn` is a `Copy` `libsafec` tagged union in static SafeC; `--dynamic` is a frontend desugaring layer over `Dyn` (`spec/dyn.md`; §11.4) |
| GEN | generics, struct lifetimes, operators, trait objects | unified `T: type`/`a: lifetime` syntax on structs/enums/functions/methods, type aliases, C `union`, operator requirements (`Add`/`Eq`/`Ord`), fat-pointer `dyn_ref`/`dyn_own`, and `unbox(own(T))` (`spec/generics.md`; §9.8) |
| ERR | error handling & returns | `Result(T, E)` with `T or E` type sugar, postfix `?`, short-circuit `expr or fallback`, `Error`/`ErrObj` in `libsafec`, tuple returns `(A, B)`, and `unsafe`-only `setjmp`/`longjmp` (`spec/errors.md`) |
| CF | `defer`, patterns, labelled loops | block-scoped `defer { ... }` and error-exit `defer (e) { ... }`, OR/range/guard/destructuring patterns, labelled `break`/`continue` (`spec/control-flow.md`; §8.4, §8.5, §8.8) |
| MEM | arenas, `Rc`/`Arc`, layout, UTF-8 | borrow-checked `Arena` (E001 on reset), explicit-clone `Rc`/`Arc`, `pragma(packed)`/`align(N)`, `std/utf8` (`spec/memory.md`; §11.3, §12.3) |
| MOD | modules, stdlib, diagnostics, `#line` | `use mod = include(...)`, core `libsafec` modules, `E0xx`–`E5xx` ranges + `--json`, C99 `#line` directives (`spec/modules-and-tooling.md`; §3.3, §15.1) |

## Annex B. Open items
- Q14: string encoding.
- Q15, Q16, Q17: spelling of growable arrays and hashtables; meaning of "object"; hashtable iteration and hash function.
- Raw string literals.
- A dedicated `volatile` form (§4.7).
- `use`, `static`, and `sizeof` are reserved with no meaning (§1.4).
- Arena API and GC binding interface (§11.3, §11.4); reference-counted mechanism (F5).
- Typed memory (H3).
- JSON output mode (§15.1). Termination of compile-time code other than proofs is bounded by fuel (§3.2, §9.7).

## Annex C. Grammar of the cat.sc subset

This grammar covers the constructs `examples/cat.sc` uses. It is written in EBNF. Terminals are quoted.

```
file        = { item } ;
item        = include | cinclude | const_decl | struct_decl | extern_fn | fn_decl ;

include     = "include" "(" ( string | include_path ) ")" ";" ;
cinclude    = "cinclude" "(" ( string | include_path ) ")" ";" ;
include_path = ident { ( "/" | "." | "-" ) ident } ;
const_decl  = "const" ident [ ":" type ] "=" expr ";" ;
struct_decl = "struct" ident "{" [ field { "," field } [ "," ] ] "}" ;
field       = ident ":" type ;

extern_fn   = "unsafe" "fn" ident "(" [ params ] ")" "->" type ";" ;
fn_decl     = [ "unsafe" ] "fn" ident "(" [ params ] ")" "->" type block ;
params      = param { "," param } ;
param       = [ "var" ] ident ":" type ;

type        = [ "const" ] prefix_type | ctor_type | array_type | slice_type | ident ;
prefix_type = ( "own" | "ptr" | "gc" | "&" | "^" ) type_term ;
ctor_type   = ( "ref" | "mut" | "slice" | "slice_mut" ) "(" [ lifetime "," ] type ")"
            | ( "own" | "ptr" | "gc" ) "(" type ")" ;
array_type  = "[" expr "]" type ;
slice_type  = "[" "]" type ;
type_term   = ident | "(" type ")" | prefix_type ;
lifetime    = ident ;

block       = "{" { stmt } "}" ;
stmt        = let_stmt | assign_stmt | expr_stmt | if_stmt | while_stmt
            | match_stmt | return_stmt | unsafe_block ;
let_stmt    = "const" ident [ ":" type ] "=" expr ";"
            | "var" ident ( ":" type [ "=" expr ] | "=" expr ) ";" ;
assign_stmt = place "=" expr ";" ;
expr_stmt   = expr ";" ;
if_stmt     = "if" expr block [ "else" ( if_stmt | block ) ] ;
while_stmt  = "while" expr block ;
return_stmt = "return" [ expr ] ";" ;
unsafe_block = "unsafe" block ;
match_stmt  = "match" expr "{" { arm } "}" ;
arm         = pattern "=>" block ;
pattern     = [ "-" ] integer | "default" ;

expr        = or_expr ;
or_expr     = and_expr { "||" and_expr } ;
and_expr    = cmp_expr { "&&" cmp_expr } ;
cmp_expr    = add_expr [ cmp_op add_expr ] ;
cmp_op      = "==" | "!=" | "<" | "<=" | ">" | ">=" ;
add_expr    = mul_expr { ( "+" | "-" ) mul_expr } ;
mul_expr    = unary { ( "*" | "/" | "%" ) unary } ;
unary       = ( "-" | "!" | "~" | "*" | "&" | "^" ) unary | cast ;
cast        = postfix [ "as" type ] ;
postfix     = primary { call | index | field | range_index } ;
call        = "(" [ expr { "," expr } ] ")" ;
index       = "[" expr "]" ;
field       = "." ident ;
range_index = "[" [ expr ] ".." [ "=" ] [ expr ] "]" ;
primary     = integer | "true" | "false" | "null" | string | ident
            | "(" expr ")" | struct_lit | array_lit | ctor_call ;
struct_lit  = ident "{" [ ident ":" expr { "," ident ":" expr } ] "}" ;
array_lit   = "[" expr "]" type "{" [ expr { "," expr } ] "}" ;
ctor_call   = ( "own" | "ptr" | "gc" ) "(" type ")"
            | ( "ref" | "mut" ) "(" [ lifetime "," ] type ")" ;
```

Notes on the subset:
- The `*` in `unary` is a dereference only when it is a prefix; the binary `*` is multiplication.
- `^x` is an exclusive borrow, and `^` as a binary operator is bitwise xor (§7.1).
- In `prefix_type`, `&` and `^` are the borrow type sugar of §4.2: `&T` is `ref(_, T)` and `^T` is `mut(_, T)`.
- `default` appears only as a `match` arm pattern.
- The annex covers only the constructs of `cat.sc`. It has no `pub`, method, `fn @`, enum (§4.3b), `extern "C"` block, or `unsafe fn` body form; those belong to the full grammar.
- `cat.sc` uses no slice literals, no `for`, and no `break`; those forms are in the full grammar when it is written.

