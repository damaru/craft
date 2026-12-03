# SafeC Requirements

Status: draft 0.2. Replaces `requirements.txt`.
SafeC is a new language based on C. Each requirement is an improvement over C.
The language itself is in `spec/language.md`. The phased implementation is in `research-docs/plan.md`.

## 0. Design rules

These rules decide conflicts between requirements, and between SafeC and C or Rust.

1. **Correctness over simplicity of implementation.** A simpler checker or compiler is not a reason to accept less correct behaviour.
2. **Explicit over implicit.** Where a choice changes meaning, safety, or ownership, the source says so. Inference is used only where the meaning is unambiguous (REQ-10).
3. **It is a new language.** SafeC may differ from both C and Rust when correctness and safety are at stake. Matching either language is a preference, not a requirement.
4. **Anything possible with C should be allowed.** Every feature C provides must remain available in SafeC as a capability. SafeC may use different syntax for the same feature; C syntax is not required. A check may require an explicit marker (`unsafe`, `borrow`, `own`), but it must not make the operation impossible. This covers safe code calling unsafe code (FR-9.7) and unsafe code calling safe code (FR-9.8).
5. **Output is standard C99, with no runtime beyond the C runtime.** SafeC is a language of its own. It is not C11 and does not accept C11 as a source language. The compiler emits C99 for now and lowers every accepted construct to C99 or rejects it; C99 is the output target, not the source language, and the output needs nothing from the system or a library that a C99 runtime cannot provide. SafeC must compile to strictly conforming C99 that any C99 compiler accepts. The generated code needs no runtime services beyond what the C runtime startup (crt) already provides. No garbage collector, no runtime type information, no hidden allocation or thread support. An optional helper library, libsafec, is allowed. Its code is also C99, and it is linked only when a program uses it, with an explicit link step. Any construct that cannot be expressed in C99 is rejected or moved to libsafec. Opt-in runtime mechanisms, such as a garbage collector or arena runtime (REQ-12), live in libsafec and are linked only by programs that name them. A program that uses only explicit `own` allocations needs nothing beyond crt.

## 1. Requirements

### REQ-1: No preprocessor

SafeC has no preprocessor. There is no separate textual pass before compilation.
Metaprogramming is part of the language. Start with the features the C
preprocessor supports, and provide functions that give the same features.

Example: C `#include <stdio.h>` becomes SafeC `cinclude(stdio.h)`, a call to a
function that runs in compiler context. It is not a text substitution.

Functional requirements:
- **FR-1.1** SafeC source is never passed through a textual preprocessor. The lexer reads the file as it is. No `#` directive is recognized.
- **FR-1.2** Metaprogramming is part of the language. Compile-time operations are written as calls in SafeC and run in compiler context.
- **FR-1.3** The first release provides library functions that cover the features the C preprocessor offers. Mapping (names fixed in the design):

  | C preprocessor feature | SafeC equivalent (proposed) |
  |---|---|
  | `#include <file>`, `#include "file"` | `cinclude(file)`, `cinclude("file")` for C headers; `include(file)`, `include("file")` for SafeC source (Q2) |
  | `#define NAME value` | compile-time constant or macro function |
  | `#define F(x) body` | compiler-context function that returns code |
  | `#if / #ifdef / #else` | `when(cond) { ... } else { ... }` |
  | `#error "msg"` | `error("msg")` |
  | `#line`, `__FILE__`, `__LINE__` | `file()`, `line()` |
  | `#pragma` | `pragma(...)` |

- **FR-1.4** `include("file")` takes a string literal (or, in the bare form `include(file)`, a name), locates the file by the search orders of Q2, and brings its declarations into the translation unit. It does not paste text. The result is parsed as SafeC declarations.
- **FR-1.5** Compiler-context functions receive and return compile-time values (types, strings, code fragments). They run during compilation and are not part of the emitted program.
- **FR-1.6** A compiler-context function that fails reports an error at the call site, with the call's source location.
- **FR-1.7** Compiler-context calls are evaluated in source order within a translation unit.
- **FR-1.8** Code emitted from compiler-context calls is type-checked like any other SafeC code.

Acceptance:
- **AC-1.1** A file that contains `#include`, `#define`, or `#if` is rejected with a diagnostic that points to the SafeC equivalent.
- **AC-1.2** `cinclude("stdio.h")` makes the declarations from `stdio.h` available, with no text substitution.
- **AC-1.3** Each row of the FR-1.3 table has a working SafeC form and a test.
- **AC-1.4** A compiler-context function that raises an error stops compilation and reports the call-site location.
- **AC-1.5** Code generated by a compiler-context call is type-checked, and a type error in that code is reported.

### REQ-2: Rust-style borrow checker

Ownership is marked with the `own` keyword. The compiler tracks shared (immutable)
and exclusive (mutable) borrows of an owned value. Several shared borrows may be
live at once. An exclusive borrow is an error while any shared borrow is live.
Freeing an owned value is an error while any borrow is live.

Example:

    own Buffer *b = buffer_create(64);
    buffer_read(b, 0);       // immutable borrow
    buffer_read(b, 1);       // another immutable borrow: OK
    buffer_write(b, 2, 10);  // error if an immutable borrow is still live
    buffer_free(b);          // error if any borrow is still live

Functional requirements:
- **FR-2.1** A declaration marked `own` gives its holder sole ownership of the value.
- **FR-2.2** A borrow is a use of an owned value through a parameter or reference, without transferring ownership. A borrow is shared or exclusive.
- **FR-2.3** Any number of shared borrows may be live at once.
- **FR-2.4** An exclusive borrow is rejected while any shared borrow is live.
- **FR-2.5** `buffer_free(b)` (release of an owned value) is rejected while any borrow, shared or exclusive, is live.
- **FR-2.6** Each borrow error reports the location of the conflicting use and the location of the live borrow that causes it.
- **FR-2.7** The borrow checker runs at compile time and adds no runtime cost.

Acceptance:
- **AC-2.1** A declaration with `own` followed by two `buffer_read` calls compiles.
- **AC-2.2** A `buffer_write` call while a `buffer_read` borrow is live is rejected, with both locations in the diagnostic.
- **AC-2.3** A `buffer_free` call while any borrow is live is rejected.
- **AC-2.4** Borrow checking adds no runtime instructions to the emitted code.

### REQ-3: Ownership tracking

At every program point the compiler identifies whether a value is owned, moved, borrowed, or freed.

- **FR-3.1** For every program point, the compiler records the state of each owned value: owned, moved, borrowed, or freed.

Acceptance:
- **AC-3.1** Every owned value is reported as owned, moved, borrowed, or freed at each program point in the compiler's dump output.

### REQ-4: Liveness analysis

The compiler determines the program points where each borrow may still be used.

- **FR-4.1** The compiler computes, for each borrow, the set of program points where the borrow may still be used. A borrow is live from its creation to its last possible use. A drop at scope end counts as a use (Q6).

Acceptance:
- **AC-4.1** A borrow used after its last use point does not cause a conflict.

### REQ-5: Conflict detection

Simultaneous mutable and immutable access is rejected. Two mutable borrows of the same value are rejected.

- **FR-5.1** A mutable borrow is rejected while any other borrow of the same value is live.
- **FR-5.2** An immutable borrow is rejected while a mutable borrow of the same value is live.

Acceptance:
- **AC-5.1** Two mutable borrows of the same value, or a mutable and an immutable borrow live together, are each rejected with both locations.

### REQ-6: Lifetime constraints

A returned or stored borrow must not outlive its source. SafeC follows Rust's model:
a borrow must stay valid for its whole possible use. Lifetimes are inferred where
no annotation is written.

- **FR-6.1** A returned or stored borrow is rejected if its source may be freed or moved before the borrow's last use.
- **FR-6.2** Lifetimes are inferred from uses. An explicit lifetime annotation is required only where inference cannot decide the relation.

Acceptance:
- **AC-6.1** Returning a borrow of a local value is rejected.

### REQ-7: Move semantics

Assigning an owned pointer, or passing it to a function that takes ownership,
transfers responsibility. The source becomes unusable.

- **FR-7.1** Assigning an owned pointer, or passing it to a parameter that takes ownership, moves it. The source is marked moved.
- **FR-7.2** Any use of a moved value is rejected, with the location of the move.

Acceptance:
- **AC-7.1** Using a value after passing it to a taking parameter is rejected, with the move location.

### REQ-8: Drop rules

The compiler determines when owned heap allocations are freed. Freeing is deterministic.

- **FR-8.1** An owned heap allocation is freed exactly once: at an explicit drop call if one is made, otherwise at the end of its scope, unless it was moved.
- **FR-8.2** The point at which a drop happens is visible in the source or in the diagnostics.

Acceptance:
- **AC-8.1** Each owned allocation is freed once: at its explicit drop or at scope exit. A test shows no double free and no leak for each case.

### REQ-9: Unsafe boundary

A clearly marked escape hatch allows operations the checker cannot verify. It is
needed for FFI, realloc, intrusive data structures, and hardware access. Code
outside the boundary is fully checked.

- **FR-9.1** Code inside an `unsafe` block may use the operations in FR-9.2 and is not checked by the ownership and borrow rules.
- **FR-9.2** Operations allowed in an unsafe block: FFI calls, `realloc`, intrusive data structures, and hardware (memory-mapped) access.
- **FR-9.3** The unsafe boundary is marked in the source. It is never inferred.
- **FR-9.4** `unsafe` may qualify a function declaration, for example `unsafe char *strcmp(...);`. The qualifier applies to the function, not to the return type. Every call to an `unsafe` function is an error outside an `unsafe` block.
- **FR-9.5** The body of an `unsafe` function is checked like any other code. An unsafe operation inside it must be written in an `unsafe { }` block. The declaration qualifier does not grant unchecked operations on its own.
- **FR-9.6** No file-level or unit-level unsafe mode exists. Unsafe is always marked on a declaration or a block.
- **FR-9.7** Safe code may call an `unsafe` function, provided the call is inside an `unsafe { }` block. The block is the marked, reviewable point where the caller takes responsibility. The enclosing function stays safe; only the call is unsafe.
- **FR-9.8** Unsafe code may call any safe function with no marker. A safe function's contract is checked at its own definition, so it can be called from any context.
- **FR-9.9** Raw pointers may hold a null value, and code inside `unsafe` may write through them. A program that does `int *p = NULL; *p = ...;` compiles inside `unsafe` and fails at run time as C does. Outside `unsafe` both are errors. The example in the user's note (`*p = "blow up"`) mixes an integer pointer with a string, which C also rejects as a type error; the capability is the write through a raw pointer, not that particular assignment.

Acceptance:
- **AC-9.1** An FFI call outside an `unsafe` block is rejected. The same call inside one compiles.

### REQ-10: C-like lifetime inference

A function that returns a pointer must state, in its signature, which input the
result borrows from (Q7). The annotation is required, not inferred. The compiler
fails with a detailed error if it is missing or wrong. Lifetimes inside function
bodies are still inferred (REQ-4).

Example, annotated:

    const list_get = (a: lifetime, list: ref(a, List), i: u64) -> ref(a, Item) => { ... };
    // the returned borrow `a` cannot outlive the borrow of `list`

Functional requirements:
- **FR-10.1** A function whose return type is a pointer must carry a source annotation naming the parameter(s) its result borrows from. Nothing is inferred for pointer results.
- **FR-10.2** An annotation must name only parameters that are borrows. A missing annotation, an annotation naming a non-existent or non-borrow parameter, or an annotation that omits a parameter the result may derive from is an error (E010).
- **FR-10.3** A borrow type is a constructor call (`ref`, `mut`, FR-20.6). A lifetime is a compile-time parameter declared `a: lifetime`; it ties the result to the parameter(s) that take the same `a`.
- **FR-10.4** Every REQ-10 error reports: the function signature; the return expression that creates the dependency; each parameter the result may derive from; the suggested annotation text; and the location of each.

Acceptance:
- **AC-10.1** `const list_get = (a: lifetime, list: ref(a, List), i: u64) -> ref(a, Item) => { ... };` compiles. The same declaration with no `a` on the result is rejected with E010 and the suggested annotation.
- **AC-10.2** A function returning a pointer derived from two inputs, annotated with only one of them, is rejected with E010 listing the omitted input.
- **AC-10.3** Returning a borrow of a local from an annotated function is rejected with E010.

### REQ-11: Constrained C pointer operations

C operations are kept but constrained.

- **FR-11.1** `&x` creates a borrow of `x`, subject to REQ-2 and REQ-5.
- **FR-11.2** `*p` requires `p` to be a valid, non-dangling borrow. Dereferencing a raw pointer is an error outside an `unsafe` block.
- **FR-11.3** Assigning an own pointer moves it (FR-7.1).
- **FR-11.4** `free(p)` requires `p` to be an own pointer. Calling it on a borrow or a raw pointer is an error.
- **FR-11.8** Borrow expressions: `&x` is a shared borrow of the place `x`, and `^x` is an exclusive borrow of it. The operator states the mode; no context infers it. A conversion with `as` never changes a borrow's mode (Q26, Q27).
- **FR-11.5** Pointer arithmetic is allowed. The result has the same lifetime and access mode (shared or exclusive) as the operand.
- **FR-11.6** A raw pointer may be used for legacy patterns. Converting it to a checked borrow requires an explicit `unsafe` operation.

Acceptance:
- **AC-11.1** `*p` on a dangling borrow is rejected. `free(p)` on a borrow is rejected. The result of pointer arithmetic carries the operand's access mode.
- **AC-11.2** Converting a raw pointer to a borrow outside `unsafe` is rejected.
- **AC-11.3** `const b: ref(_, Chunk) = &c;` is shared; `zero_first(^c)` with `zero_first(c: mut(_, Chunk))` is exclusive; passing `&c` where `mut` is expected is an error.

### REQ-12: Allocation mechanisms

SafeC provides every allocation mechanism. The user chooses which to use. The
language enforces no allocation policy: there is no default allocator and no
mandatory collector.

Mechanisms:
- explicit allocation and free, with owned pointers (REQ-8);
- arenas, which free many allocations together;
- garbage collection, for values whose reclamation the language does not decide.

Functional requirements:
- **FR-12.1** Explicit allocation returns an `own T *`. The owner must free it (`free`) or it is moved. REQ-8 applies in full.
- **FR-12.2** An arena owns the allocations made in it. They are freed together when the arena is destroyed. A borrow from an arena carries the arena's lifetime (a lifetime parameter, as in REQ-10), and may not outlive the arena (REQ-6). Freeing one object from an arena is an error.
- **FR-12.3** A garbage-collected pointer, `gc T *`, is allocated only from the designated GC arena. Its storage is reclaimed by a collector, not by the program. It has no `free` and is never `own`. The language does not decide when it is reclaimed. The aliasing rules (REQ-2, REQ-5) still apply to `gc` pointers; the freeing rules do not. A borrow of a `gc` object needs no region name, because the collector keeps the object alive while any reachable reference to it exists.
- **FR-12.4** Conversions between mechanisms are explicit. Turning `own T *` into `gc T *` is a move into the collector and consumes the owner. Turning `gc T *` into `own T *` is an error outside `unsafe`.
- **FR-12.5** The arena runtime is C99 code in libsafec. Only programs that name it link libsafec. The GC arena is bound to a collector through a fixed binding interface in libsafec. The first binding is the Boehm–Demers–Weiser collector (libgc), linked explicitly. Another collector may replace it at link time if it implements the same binding interface. Collector-specific root finding stays inside the collector library, not in generated code.
- **FR-12.6** Every allocation names its mechanism at the call site. Nothing is allocated by an implicit default.

Acceptance:
- **AC-12.1** An explicit allocation that is neither freed nor moved is reported at scope exit (REQ-8).
- **AC-12.2** A borrow from an arena used after the arena is destroyed is rejected with E011.
- **AC-12.3** `free` applied to a `gc T *` is rejected with E012.
- **AC-12.4** A `gc T *` value obeys the same aliasing conflicts as an owned value (E001).
- **AC-12.5** A program that uses no `gc` or arena mechanism links without libsafec.
- **AC-12.6** A `gc T *` allocated outside the GC arena is rejected with E013.
- **AC-12.7** A `gc` object referenced only through a live borrow is not reclaimed by the collector while the borrow is live.

### REQ-13: Code as data (closures)

Functions can be values. A function literal can be stored in a variable, passed to
another function as a handler, returned, and composed into a new function
(currying).

Example, as the user wrote it (syntax open, see Q13):

    const add = (i32 a: i32, b: i32) => { return a + b; };

Functional requirements:
- **FR-13.1** A function literal is an expression with a function type. It may be assigned to a variable, passed as an argument, returned, and stored in a data structure.
- **FR-13.2** A function literal may use variables of the function it appears in. The captured variables are listed explicitly (Q10). Capture follows the borrow rules: a capture by borrow carries that borrow's lifetime (REQ-2, REQ-6).
- **FR-13.3** A closure that outlives a borrow it captured is rejected (E014).
- **FR-13.4** Composition and currying: a function may take closures and return a new closure. Partial application is a library function over closures.
- **FR-13.5** The lowering to C99 is a function pointer together with an environment object. Where the environment is stored is an implementation detail and is not part of the language specification (Q11). The environment is compiler-managed and is exempt from FR-12.6, which applies to allocations the program makes.
- **FR-13.6** Terminology: a *function literal* is the syntax `(params) => body`. A *closure* is a function literal that captures at least one variable. A function literal that captures nothing is an *anonymous function*; it is a function value and not a closure.
- **FR-13.7** A capture-free function value (anonymous function or named function) is acceptable wherever a plain C function pointer of the same signature is expected, including as an argument to a C callback parameter or an FFI function, with no conversion written. Elsewhere, converting a capture-free function value to a function pointer is written explicitly with `as`. A closure is never acceptable where a function pointer is expected; passing one is error E016.

Acceptance:
- **AC-13.1** A closure stored in a variable, passed to a function, and called gives the expected result.
- **AC-13.2** A closure returned from a function, and composed with another, computes the composition.
- **AC-13.3** A closure capturing a local borrow and returned from the function is rejected with E014.

### REQ-14: `match` replaces `switch`

`switch` is removed from SafeC. `match` is the only multi-way branch.

Functional requirements:
- **FR-14.1** The `switch` statement is not part of SafeC.
- **FR-14.2** `match` covers the cases `switch` covers: integer, character, and enumeration values, with a default arm.
- **FR-14.3** `match` over an enumeration or a tagged union must cover every variant, or it is an error (candidate F1, now proposed as required).
- **FR-14.4** `match` lowers to C99 `switch` or an `if` chain. Lowering does not change behaviour.
- **FR-14.5** Every `match` must have a default arm. Omitting it is an error. This is the user's decision (Q12). The enumeration and tagged-union coverage check of FR-14.3 still applies, so that a default cannot silently hide a missing variant. Confirmed (review finding I18): a `default` arm is required in every `match`, including when every variant is listed; FR-14.3 adds the variant check on top.

Conflict: design rule 4 says anything possible with C must stay expressible. Removing `switch` syntax keeps the capability through `match`.

Acceptance:
- **AC-14.1** A `switch` statement is rejected with a diagnostic that names `match`.
- **AC-14.2** A `match` over an enumeration with a missing variant is rejected and lists the missing variants.
- **AC-14.3** A `match` without a default arm is rejected.

### REQ-15: Native string that carries its length

SafeC has a builtin string type whose length is stored with it.

Functional requirements:
- **FR-15.1** A string value holds a pointer and a length. Its length is read in constant time and is never computed by scanning for a terminator.
- **FR-15.2** Conversion to and from a C NUL-terminated `char *` is explicit. A call to a C function that expects `char *` uses the explicit conversion (rule 4, rule 2).
- **FR-15.3** Indexing a string is bounds-checked against its length.
- **FR-15.4** A string's storage comes from a named allocation mechanism (REQ-12) or is a static shared borrow (string literals). Ownership and borrow rules apply to it as to any other value.

Open: the element encoding (bytes or UTF-8) is Q14.

Acceptance:
- **AC-15.1** Indexing a string past its length is rejected at run time with a bounds panic, or at compile time when the index is constant.
- **AC-15.2** Passing a string to a C function without the explicit conversion is rejected.

### REQ-16: Growable arrays as a builtin type

Functional requirements:
- **FR-16.1** A builtin growable array type holds its elements with a length and a capacity. Appending grows the storage when needed.
- **FR-16.2** The storage comes from an allocation mechanism named by the array's type or its constructor (FR-12.6). There is no default.
- **FR-16.3** Growth moves the storage. A borrow of an element held across an append is rejected (E015), because the append is an exclusive access to the array.

Open: the spelling (for example `Vec[T]` with generics, or a C-style declaration) is Q15.

Acceptance:
- **AC-16.1** An element borrowed, then the array appended to, then the borrow used, is rejected with E015.
- **AC-16.2** An array created without naming a mechanism is rejected.

### REQ-17: Hashtable as a builtin type ("objects")

Functional requirements:
- **FR-17.1** A builtin hashtable maps keys to values. Key equality is defined for each key type the table accepts.
- **FR-17.2** The table's storage comes from a named allocation mechanism, as in FR-16.2.
- **FR-17.3** An insert that may rehash invalidates borrows of stored values, and is treated as an exclusive access, as in FR-16.3 (E015).
- **FR-17.4** Iteration order and hashing are specified. Deterministic order is proposed (Q17).

Open: whether "object" means a typed hashtable or a dynamic key-value object is Q16.

Acceptance:
- **AC-17.1** An insert followed by a lookup returns the inserted value.
- **AC-17.2** A borrow of a stored value, held across an insert, is rejected with E015.

### REQ-21: Compiler feedback is a primary requirement

The language is designed for humans and for coding agents and LLMs. Compiler feedback is therefore a first-class requirement, and the maximal form is the goal.

- **FR-21.1** The compiler reports every error and warning it can find in one run, not only the first. Errors that block later checks are reported with the checks they block.
- **FR-21.2** Every diagnostic names a stable code. The code scheme is **TBD**.
- **FR-21.3** Every diagnostic gives: the exact source span; the entities involved (allocations, borrows, names, types, quotes and call sites); the expected and actual kinds or types, when they apply; the control-flow or call path that produced it; and a suggested fix in machine-applicable form where one exists.
- **FR-21.4** Diagnostics are available in a machine-readable form (structured output, one record per diagnostic) as well as human text, and every record has the same fields.
- **FR-21.5** Every diagnostic code has a long-form explanation that can be queried by the tool, for agents to read.
- **FR-21.6** Compile-time code (REQ-18, REQ-19) reports its own errors and its `error(...)` calls with the call path through the interpreter, and with the splice site, so that a failure in generated code is traceable to its source.
- **FR-21.7** The compiler exposes its internal state on request (types of expressions, borrow intervals, computed lifetimes, expanded quotes) so that agents can check their reasoning.

Acceptance:
- **AC-21.1** A program with three independent errors produces three diagnostics in one run.
- **AC-21.2** Each diagnostic is available as a structured record with the fields in FR-21.3.
- **AC-21.3** A failure inside an expanded quote points to both the quote and the call site (AC-18.4).
- **AC-21.4** The explanation of every code is available from the tool (FR-21.5).

### REQ-23: Arrays and slices

Arrays own their storage. Slices are non-owning views. This is the model.

- **FR-23.1** An array `array(T, N)` (sugar `[N]T`) owns its elements inline. Its length `N` is a term of an unsigned type (a constant, or a value parameter or pure call under rules.md G.5.1) and is part of its type. Zero-length arrays are allowed. It has no lifetime; its lifetime is that of its owner.
- **FR-23.2** Array literals: `[N]T{e1, ..., eK}` is canonical. No other literal form is part of the language.
- **FR-23.3** A slice `slice(a, T)` (or `slice_mut(a, T)`) is a non-owning view of a sequence of `T`. Its length is a runtime value carried with it. Its lifetime `a` is that of the memory it borrows. `[]T` is sugar for `slice(_, T)`.
- **FR-23.4** Range indexing `s[a..b]` produces a slice sharing storage with `s`, with `s`'s lifetime. `..` is exclusive, `..=` inclusive.
- **FR-23.5** Array to slice conversion is accepted as `slice(_, arr)` (canonical) or `arr as []T` (sugar). The result borrows the array.
- **FR-23.6** A constant index or range that is provably out of range is a compile error. Other out-of-range accesses are checked at run time, and the check may be disabled by a compile-time option (`--f-disable-boundscheck`; checks are on by default).
- **FR-23.7** Arrays copy element-wise when the element is copyable, and move as a whole when the element is move-only.
- **FR-23.8** In C99 output an array lowers to a struct containing the C array, so that it can be assigned.
- **FR-23.9** Multi-dimensional arrays `[3][4]i32` have the C meaning.
- **FR-23.10** Slice literals are removed from SafeC (Q25). A slice is produced only by range indexing of an array or slice, or by an array-to-slice conversion. Its owner is always an array.

Acceptance:
- **AC-23.1** `var b: [10]u8;` and `var a: array(u8, 10);` declare the same type.
- **AC-23.2** `const c: []u8 = a[3..8];` produces a slice of 5 elements that borrows `a`.
- **AC-23.3** `c[7]` on a slice of length 5 is a compile error when the length is provable.
- **AC-23.4** Assigning an array of move-only elements moves the array.

### REQ-24: Decisions needed by the cat example

- **FR-24.1** The entry point is `fn main(argc: i32, argv: slice(_, ptr u8)) -> i32`. The lifetime of argv is inferred, not declared.
- **FR-24.2** External functions may be declared one per function with `unsafe fn name(...) -> R;`, or grouped with `extern "lib" { ... }`. Both forms are unsafe to call (FR-9.4).
- **FR-24.3** Builtins: `alloc_own(T)`, `free(p)`, and `raw_ptr(s)` are free functions. `len` is a read-only `.len` field on slices and arrays.
- **FR-24.4** Field access and indexing auto-dereference through ref, mut, and pointers.
- **FR-24.5** A mut borrow is passed where a ref is expected only by an explicit `&` of the place.
- **FR-24.6** `&&` and `||` are short-circuit on bool.
- **FR-24.7** Loops: `while`; `for i in a..b` (exclusive range); `for x in s` over slices and arrays; C-style `for (init; cond; step)`. These forms are also available to macros that generate loops (REQ-18).
- **FR-24.8** Negative literal patterns, such as `-1 =>`, are allowed in match.
- **FR-24.9** Bounds checks are on by default. `--f-disable-boundscheck` turns them off.

Acceptance:
- **AC-24.1** `chunk.data` and `argv[i]` compile when chunk is ref(a, Chunk) or argv is a slice.
- **AC-24.2** Passing a mut borrow where a ref is expected without an explicit `&` is an error.
- **AC-24.3** `match n { -1 => ... }` compiles for signed n.

### Open questions raised by REQ-13 to REQ-17

- **Q10 resolved:** capture is implicit, and an explicit capture list is also allowed (`[x, &y] (i32 a) => ...`).
- **Q11 resolved:** closure environment storage (stack or heap) is an optimization and an implementation detail. It is left out of the language specification.
- **Q12 resolved:** `match` replaces `switch`. A `match` must have a default arm, and omitting it is an error (FR-14.5).
- **Q13 resolved:** fixed-width type names `i32`, `u8`, and so on replace C's `int` and `char`. They lower to the C99 `<stdint.h>` types.
- **Q18 resolved:** named functions may be declared either as `const main = () -> void => { ... };` or as `fn main() -> void { ... }`. The return type follows `->` in both. Closure literals use `=>` only. Bindings use `const` and `var` (Q31); function literals use `=>` (for example `const add = (a: i32, b: i32) => a + b;`). FFI names platform-sized C types with C-ABI aliases in libsafec, such as `c_int`, `c_long`, and `c_size`. These aliases are used only at the FFI boundary; the rest of the language uses fixed-width types (Q13).
- **Q19 resolved and frozen:** the primitive types are `i8 i16 i32 i64`, `u8 u16 u32 u64` (integers; arithmetic wraps around), `f32` and `f64` (IEEE-754 single and double; `f32` is the default type of a float literal; `f64` where precision matters), and `bool` (`true` or `false`). Frozen: changes need the user's approval. Note: this replaces the earlier draft proposal (f64 default, H9), which rejected Marvin's f32 default as a trap. Rounding trap to document: the f32 default makes `const x = 0.1;` an f32, so arithmetic with f64 values needs an explicit `f64` on the literal.
- **Q14** String element encoding: bytes or UTF-8?
- **Q15** Spelling of growable arrays and hashtables: generic syntax (`Vec[T]`) or a C-style declaration? SafeC has no generics yet.
- **Q16** "Object" in REQ-17: a typed hashtable, or a dynamic key-value object?
- **Q17** Hashtable iteration order and hash function: deterministic and specified, or unspecified?
- **Q31 resolved:** bindings use Zig's keywords: `const` for an immutable binding and `var` for a mutable one. `let` and `let mut` are removed. `const` also names compile-time constants (§6.4 of the spec). Source: zig.md, Variables.
- **Q4 resolved:** macros are typed compile-time functions that return quotes (survey option C, research-docs/metaprogramming-survey.md). Compile-time functions are defined as `fn @name(...)` and called as `name(...)`, with no `@` at the call. String definitions such as `@define("name", "expr")` are rejected; constants use `const`. The token type is an explicit typed object (REQ-18).

### REQ-18: Compile-time metaprogramming

- **FR-18.1** A compile-time function is defined as `fn @name(params) -> R { ... }` and called as `name(args)`, with no `@` at the call. The `@` in the definition marks the function as compile-time. It runs in the SafeC interpreter (Q3). Its parameters and result may be ordinary values, types, or `token` objects.
- **FR-18.2** `token` is a compiler-defined type of typed syntax objects. Code is represented by explicit `token` objects, created and inspected by compile-time code. It is never a string.
- **FR-18.3** Code is built with `quote { ... }`. `$x` splices a `token` or a compile-time constant into a quote.
- **FR-18.4** An identifier written inside a quote resolves at the definition site by default. Binding a name at the call site requires an explicit capture, marked in diagnostics.
- **FR-18.5** Generated code is type-checked and borrow-checked where it is spliced (FR-1.8).
- **FR-18.6** A string definition such as `@define("name", "expr")` is an error. Constants use `const`.
- **FR-18.7** A token stream of plain text tokens is not a separate form. A `token` object is the only representation of code in compile-time functions.
- **FR-18.8** Tokens are refined by syntactic category: `expr`, `stmt`, `decl`, `type`, and `ident`. `token` is the general form. Refinement is checked when a quote is built, and a token of the wrong category used where another is required is an error at the quote.
- **FR-18.9** A parameter of a block literal passed as a token is bound hygienically in the generated code, so it cannot capture a name of the caller. A call-site name requires an explicit `$name` capture (FR-18.4).
- **FR-18.10** A name cannot be both a runtime function and a compile-time function in the same scope. The kind of a call is fixed by the definition, and a clash is an error at the second definition, so the kind of a call can never change silently.

Acceptance:
- **AC-18.1** The `@foreach` example (a compile-time function that emits a loop calling its block for each element of a list token) compiles, and the expanded program prints each element.
- **AC-18.2** `@define("name", "expr")` is rejected with a diagnostic that names `const`.
- **AC-18.3** A local declared in a quote does not capture a caller's variable of the same name.
- **AC-18.4** A type error in code produced by a splice is reported at the splice with both the quote and the call site.
- **Conflict with G12**: nested functions that do not capture locals (G12) is not compatible with closures (REQ-13). REQ-13 supersedes G12 if accepted.

### REQ-19: Compile-time functions return syntax nodes

- **FR-19.1** A compile-time function (REQ-18) may return any syntax node of the language, not only a token of expression kind. The node kind is chosen by the context of the call: a type, an expression, a statement, a declaration, a pattern, or a block.
- **FR-19.2** The result kind is checked where the call appears. A call that yields a declaration where an expression is required is an error at the call (E-code TBD).
- **FR-19.3** Types are compile-time values. A compile-time function whose result is a type is a type constructor (REQ-20).

Acceptance:
- **AC-19.1** The `foreach` example (`fn @foreach`, called as `foreach(...)`, §3.5 of the spec) yields a statement in a statement context.
- **AC-19.2** A compile-time call that yields a type in an expression position is rejected with a diagnostic naming the expected kind.

Open with REQ-19 and REQ-20:
- **Q20 resolved:** all compile-time calls drop `@` (`include("stdio.h")`, `error("msg")`, `file()`, `line()`, `pragma(...)`, `embed("file")`). The conditional is renamed `when` because `if` is a keyword. A name that is both runtime and compile-time is an error (FR-18.10).
- **Clash resolved:** the borrow constructor is `ref` and `mut`, so there is no keyword clash (FR-20.6).

### REQ-20: Type constructors

- **FR-20.1** A type constructor is a compile-time function whose result is a type. Its arguments are types, compile-time constants, or lifetimes. Example: `ptr(i32)` and, with a lifetime argument, `ref(a, i32)`, where `a: lifetime`.
- **FR-20.2** A declaration takes its type from a constructor call: `myptr: ptr(i32)`. A declaration binds one name and one type, so declarator ambiguity cannot arise (see the pointer syntax discussion).
- **FR-20.3** Builtin constructors cover ownership and borrowing (`own`, `ref`, `mut`), raw pointers (`ptr`), `gc` pointers (`gc`), arrays, and slices. The borrow checker relies on their fixed meanings (REQ-2, REQ-11).
- **FR-20.4** Lifetimes are passed to constructors as arguments: `ref(a, i32)`, `mut(a, i32)`, where `a` is declared `a: lifetime` (Q9 revised). The lifetime is optional and elided where inference decides it.
- **FR-20.5** User-defined checkers (linters, user rules, proof and constraint verifiers) are proposed as compile-time functions (REQ-18), like type constructors. A checker receives syntax nodes and returns diagnostics or proof results. A checker may read the program but may not change its types, ownership, access, or lifetimes. A checker returns only `verdict` and `diag` values (rules.md B.6, G.4.4); it does not return generated code, so `gen` is not a checker domain. Its full semantics are open. Until decided, a user type constructor is pure.
- **FR-20.7** Single-argument type constructors (`const`, `own`, `ptr`, `gc`, and `ref`/`mut` without a lifetime) may be written as juxtaposed prefixes, for example `x: const ptr const i32`, which is the same type as `x: const(ptr(const(i32)))`. The sugar is a parse-time rewrite. A prefix binds to the single following type term; a function type after a prefix needs parentheses; a lifetime argument needs parentheses. Diagnostics print the canonical constructor form.
- **FR-20.6** The constructor call is the canonical form of pointer and borrow types: `own(T)`, `ref(a, T)`, `mut(a, T)`, `ptr(T)`, `gc(T)`. In the canonical form there is no punctuation. `&T` and `^T` are sugar for the elided-lifetime forms `ref(_, T)` and `mut(_, T)`, in type position only; a type that names a lifetime needs the constructor form. `&x` and `^x` remain the borrow expressions (FR-11.8). The keywords `own` and `borrow` are removed, and `ref` and `mut` replace the borrow keyword. The Q9 rule that a borrowed type is spelled out is kept, now as the constructor call.

Acceptance:
- **AC-20.1** `myptr: ptr(i32)` declares a raw pointer to i32 with the same meaning as the builtin pointer type.
- **AC-20.2** A user constructor that attempts to change ownership is rejected until FR-20.5 is decided.
- **AC-20.3** `x: const ptr const i32` and `x: const(ptr(const(i32)))` produce the same type. `ref a i32` is rejected with a fix suggesting `ref(a, i32)`.

### REQ-22: Generic functions, templates, and constraints

- **FR-22.1** A compile-time function (`fn @name`) takes syntax and types as values. It is run by the compiler and not instantiated: there is no monomorphisation and no type matching. A template is a compile-time function whose value parameters are evaluated once at the call; its body is checked once at definition, and each call is spliced (spec/language.md 9.8). How instantiation is implemented is left open. Run-time generic functions are **TBD**.
- **FR-22.2** A template is checked at its definition. Its type parameters are abstract within the body, and every operation in the body must be allowed by the constraints declared for those parameters.
- **FR-22.3** Constraints are declared in a `where` clause, for example `quote {{ ... }} where T: Ord`. A constraint is not limited to types. It may state a semantic property of a type or function, such as an ordering law, purity, or idempotence (links to FR-20.5 and the Bend-derived law candidate F4).
- **FR-22.4** A constraint kind is a compile-time entity. Users may define new kinds; their semantics are open with FR-20.5.
- **FR-22.5** An instantiation that does not satisfy a constraint is rejected at the call. The diagnostic names the constraint, the type or value that fails it, and the definition site (REQ-21).
- **FR-22.6** `quote {{` opens a template only directly after `quote`. The closing `}}` is matched by brace depth, so nested blocks inside a template are not mistaken for its end.
- **FR-22.7** A semantic constraint is discharged by a stated mode: proved by the checker, tested over a stated domain, assumed by the programmer with a reason, or checked by a named checker. The source must say which (rule 2). A tested, assumed, or checked constraint is recorded in the diagnostics and in the generated interface, and the report names the domain, the reason, or the checker (rules.md B.2, C.6).

Acceptance:
- **AC-22.1** `quote {{ if lt(a, b) { b } else { a } }} where T: Ord` is accepted, and the body is checked once against `Ord`.
- **AC-22.2** A call instantiating the template with a type that lacks `Ord` is rejected at the call, with the definition site in the diagnostic.
- **AC-22.3** A template containing nested blocks closes at the matching `}}`.

## 2. Open questions

- **Q1** Should `include` accept only string literals, or also computed strings evaluated at compile time? **Resolution: computed strings are allowed, evaluated at compile time.**
- **Q2** What is the rule for finding files named in `include`? **Resolution (Q39, Q47):** `include` takes SafeC source, bare (`include(file)`) or quoted (`include("file")`); `cinclude` takes C headers in the same two forms. The quoted form searches the including file's directory, then `-I`, then the system directories. The bare form searches `-I`, then the system directories, as `<file>` does in C. The usual SafeC extension is `.sc`.
- **Q3** Are compiler-context functions written in SafeC, or in a separate language? **Resolution: SafeC, possibly a subset. The SafeC compiler is also a SafeC interpreter, which runs compiler-context code.**
- **Q4** How are macro-like functions distinguished from ordinary compile-time functions? **Resolved:** macros are typed compile-time functions returning `token`; see the Q4 resolution above.
- **Q5** Is conditional compilation (`when`) allowed to change the parse of the code that follows, or only which declarations are kept? **Resolution: yes, `when` may change the parse.** The unselected branch must still lex, because lexing does not depend on the selection.
- **Q6** When does a borrow end? **Resolution: last use (non-lexical). A drop at scope end counts as a use.**
  - *Rust:* Since the 2018 edition Rust uses non-lexical lifetimes (NLL). A borrow lasts until its last use. A value whose type has a `Drop` impl and holds the borrow counts the drop as a use.
  - *Options:*
    - (a) Last use (NLL). Chosen.
      - Pro: accepts the code programmers expect; matches REQ-4; the checker can use the Stage 1 liveness pass.
      - Con: the checker needs a full liveness analysis, and errors are harder to explain ("used again here, later").
    - (b) End of lexical scope.
      - Pro: simple to implement and explain; no liveness analysis needed.
      - Con: rejects valid code such as `let r = &v; use(r); v.push(x);`; users need workarounds.
    - (c) End of the call that created the borrow, unless it is explicitly named.
      - Pro: very simple; matches the `buffer_write` example directly.
      - Con: a returned reference cannot be modelled without extra annotations.
- **Q7** Does `buffer_read` return a reference that holds the borrow, or does the borrow end when the call returns? **Resolution: option (c) for pointers only. A function that returns a pointer must state, in its signature, which input the result borrows from. A function that returns a non-pointer value holds no borrow.** Applied in REQ-10: pointer-returning functions require a lifetime annotation naming their source (`ref(a, T)` with `a: lifetime`).
  - *Rust:* The answer follows the return type. `fn read(b: &Buffer, i: usize) -> u8` returns a value and holds no borrow. `fn get(v: &Vec<T>, i: usize) -> &T` returns a reference, and lifetime elision ties that reference to `v`. Elision uses three rules: each input reference gets its own lifetime; if there is exactly one input lifetime it is given to the output; if the receiver is `&self` its lifetime is given to the output. Otherwise an annotation is required.
  - *Options:*
    - (a) Follow the return type, as Rust does. A returned borrow holds the source borrow; a returned value does not.
      - Pro: familiar to Rust users; matches REQ-10 (inferred lifetimes, annotation only when ambiguous).
      - Con: the elision rules are subtle; errors appear far from the call.
    - (b) Every call's borrows end on return.
      - Pro: simplest rule; no lifetime relations to track between calls.
      - Con: cannot express `list_get` (REQ-10 example); a returned pointer could outlive its list, breaking REQ-6.
    - (c) Every function that returns a pointer must annotate its lifetime.
      - Pro: explicit and predictable; no inference bugs.
      - Con: adds annotations to common C-style code, against the goal of keeping C's feel.
- **Q8** How does `own` interact with C pointer syntax (`Buffer *`), and is a raw pointer without `own` allowed? **Resolution: option (a), qualifiers on C pointer syntax, later superseded by constructor spelling (FR-20.6).** Owned, shared, and exclusive pointers are written `own(T)`, `ref(a, T)`, and `mut(a, T)`; a raw pointer is `ptr(T)`. A raw pointer may be declared and passed in safe code (design rule 4), but dereferencing it, or converting it to a checked type, requires `unsafe` (REQ-11). Reason: keeps C syntax, and makes the three roles visible in the type (rule 2).
  - *Rust:* There is no `own` keyword. Owning heap values use library types such as `Box<T>`, freed by its `Drop` at scope end. References are `&T` and `&mut T`. Raw pointers `*const T` and `*mut T` can be created in safe code, but dereferencing them requires `unsafe`.
  - *Options:*
    - (a) Qualifiers on C pointer syntax: `own T *`, `borrow T *`, `borrow mut T *`, and a raw `T *` that is unsafe to dereference outside `unsafe` (current draft).
      - Pro: keeps C syntax and the feel of C; the three roles are visible in the type.
      - Con: `T *` is ambiguous between raw and owned for readers who know C; needs a rule for each context.
    - (b) Rust-style library type: `Box<T>` for owned, `&T` and `&mut T` for borrows, `*T` for raw.
      - Pro: well known; the ownership type is a library type with its own `Drop`.
      - Con: departs from C syntax; the stated goal is to preserve C's feel.
    - (c) No unqualified `T *` outside `unsafe`; every pointer in safe code is `own`, `borrow` or `borrow mut`.
      - Pro: no unchecked pointer in safe code; the checker sees every pointer.
      - Con: legacy C patterns need an `unsafe` wrapper; REQ-11 allows raw pointers outside unsafe for legacy patterns, so this conflicts with it.
- **Q9** Is `borrow` a required qualifier on every borrowed parameter and return, or optional when inference can decide it? Must both `own` and `borrow` be spelled in declarations? **Resolution, following Rust:** a borrow is spelled on every borrowed parameter and return type, as Rust always shows `&`. Lifetimes are declared as compile-time parameters `a: lifetime` (revised by the user; the earlier Rust `'a` form is withdrawn), and are written only where the relation must be named (REQ-10). `own` is also spelled on every owned declaration; this is a SafeC addition with no Rust counterpart (rule 2).
  - *Rust:* References are always written with `&` or `&mut` in types, so the borrow is always visible. Lifetime names (`'a`) are written only where elision cannot decide the relation. Rust has no separate `own` keyword; ownership is the type itself (`Box<T>`).
  - *Options:*
    - (a) Qualifier always required, on every pointer type and every declaration that holds a borrow.
      - Pro: the reader sees every borrow; the checker needs no inference for declarations.
      - Con: verbose; contrary to REQ-10 (C-like feel, fewer annotations).
    - (b) Qualifier optional where inference decides it; required in function signatures only when elision fails (Rust-like elision, REQ-10).
      - Pro: the C feel of REQ-10; annotations only where needed.
      - Con: readers must know the inference rules; a missing qualifier can change meaning.
    - (c) `own` required, `borrow` optional. Ownership is explicit, borrows are inferred.
      - Pro: frees and moves are always visible, which is where the bugs are; borrows follow the usual inference.
      - Con: asymmetric; `borrow` written in a signature still needs a rule for when it may be omitted.
  - *Lifetime syntax (revised, see above):* lifetimes are compile-time parameters `a: lifetime`, not `'a`; Rust's tick form was withdrawn because it reads poorly and clashes with char-literal lexing. The options were: Rust writes lifetimes as `'a` in generic parameters. Options are (i) Rust's `'a` syntax, familiar to Rust users; (ii) an `@lifetime(a)` form that fits the `@` compile-time style; (iii) no named lifetimes at all, with regions only as inferred. Pro of (i): known to Rust users. Con of (i): `'` is unusual in C-style code. Pro of (iii): simplest; Con: cannot express the ambiguous-return case that REQ-10 requires an annotation for.

Q1 to Q5 are not borrowed from Rust (they replace the C preprocessor). Rust's closest analogues are `macro_rules!`, `const fn`, and `#[cfg]`, which are not covered here.

## 3. Traceability

| Requirement | Specification section | Acceptance |
|---|---|---|
| REQ-1 | spec/language.md 2.2, 3 (Compile-time evaluation) | AC-1.1 to AC-1.5 |
| REQ-2 | spec/language.md 4.2, 10.1, 10.4 | AC-2.1 to AC-2.4 |
| REQ-3 | spec/language.md 10.1 | AC-3.1 |
| REQ-4 | spec/language.md 10.4 | AC-4.1 |
| REQ-5 | spec/language.md 10.4 | AC-5.1 |
| REQ-6 | spec/language.md 10.5 | AC-6.1 |
| REQ-7 | spec/language.md 9.2, 10.2, 11 | AC-7.1 |
| REQ-8 | spec/language.md 10.3 | AC-8.1 |
| REQ-9 | spec/language.md 12 (Unsafe) | AC-9.1 |
| REQ-10 | spec/language.md 9.3, 10.6 | AC-10.1, AC-10.2, AC-10.3 |
| REQ-11 | spec/language.md 4.2, 7.2, 7.3 | AC-11.1, AC-11.2 |
| REQ-12 | spec/language.md 11 (Memory and allocation) | AC-12.1 to AC-12.7 |
| REQ-13 | spec/language.md 4.6, 7.6, 9.5, 9.6 | AC-13.1 to AC-13.3 |
| REQ-14 | spec/language.md 8.4 | AC-14.1 to AC-14.3 |
| REQ-15 | spec/language.md 4.4 | AC-15.1, AC-15.2 |
| REQ-16 | spec/language.md 4.5, 11.6 | AC-16.1, AC-16.2 |
| REQ-17 | spec/language.md 4.5, 11.6 | AC-17.1, AC-17.2 |
| REQ-18 | spec/language.md 3.1 to 3.5 (Compile-time code and tokens) | AC-18.1 to AC-18.4 |
| REQ-19 | spec/language.md 3.5 (Result kinds) | AC-19.1, AC-19.2 |
| REQ-20 | spec/language.md 4.2, 4.8, 9.9 (Type constructors) | AC-20.1, AC-20.2 |
| REQ-21 | spec/language.md 3.2, 15 (Diagnostics); design rules §0 | AC-21.1 to AC-21.4 |
| REQ-22 | spec/language.md 9.8, 9.9 (Generic functions and templates) | AC-22.1 to AC-22.3 |
| REQ-23 | spec/language.md 4.3 (Arrays and slices) | AC-23.1 to AC-23.4 |
| REQ-24 | spec/language.md 2.3, 4.2, 4.3, 4.8, 7.1, 7.2, 8.4, 8.5, 12.1, 13.1, 13.3 (Decisions needed by the cat example) | AC-24.1 to AC-24.3 |
