# SafeC Requirements

Status: draft 0.3 (2026-12-04), regenerated from the decisions recorded in `spec/language.md` Annex A up to Q117, and updated for Q118 to Q132.
SafeC is a new language based on C. Each requirement is an improvement over C.
The language is specified in `spec/language.md` and its normative companions (`spec/language.md` header, Q115); the grammar is `spec/grammar.md`. The phased implementation is in `research-docs/plan.md`.
Requirement and acceptance numbers are stable; a withdrawn item keeps its number. The history of resolved questions is in Appendix A.

## 0. Design rules

These rules decide conflicts between requirements, and between SafeC and C or Rust.

1. **Correctness over simplicity of implementation.** A simpler checker or compiler is not a reason to accept less correct behaviour.
2. **Explicit over implicit.** Where a choice changes meaning, safety, or ownership, the source says so. Inference is used only where the meaning is unambiguous; ownership and borrow modes are never inferred (REQ-10, FR-22.8).
3. **It is a new language.** SafeC may differ from both C and Rust when correctness and safety are at stake. Matching either language is a preference, not a requirement.
4. **Anything possible with C should be allowed.** Every feature C provides must remain available in SafeC as a capability. SafeC may use different syntax for the same feature; C syntax is not required. A check may require an explicit marker (`unsafe`, `own`, `^`), but it must not make the operation impossible. This covers safe code calling unsafe code (FR-9.7) and unsafe code calling safe code (FR-9.8).
5. **Output is standard C99, with no runtime beyond the C runtime.** SafeC is a language of its own. It is not C11 and does not accept C11 as a source language. The compiler emits C99 and lowers every accepted construct to C99 or rejects it; C99 is the output target, not the source language. SafeC must compile to conforming C99 that any C99 compiler for a two's-complement, IEEE-754 target accepts. Output for core SafeC (no foreign functions, no `cinclude`, no libsafec platform binding) relies on no unspecified, undefined, or implementation-defined behaviour beyond those target assumptions; a program that calls C is as portable as the C it calls (spec/language.md §0.3, Q61). Strict conformance in the sense of C99 §4p5 is not required, because it excludes every call to a function outside the C99 library. The generated code needs no runtime services beyond what the C runtime startup (crt) already provides, and contains no garbage collector, no runtime type information, no hidden allocation, and no thread support. An optional helper library, libsafec, is allowed. Its portable code is also C99; its platform bindings (the garbage collector and the thread binding) may use platform or C11 APIs internally, are compiled separately, and expose only C99 interface headers. libsafec is linked only when a program uses it, with an explicit link step. Any construct that cannot be expressed in C99 is rejected or moved to libsafec, with one stated exception: over-alignment, `pragma(packed)`, and inline assembly lower through a target extension, are listed in the build report, and are rejected by a target without one (spec/language.md §0.3, Q63; spec/memory.md §3). Opt-in runtime mechanisms, such as a garbage collector, an arena runtime (REQ-12), or threads and atomics (REQ-26), live in libsafec and are linked only by programs that name them. Threads and atomics are reached only through the libsafec thread binding, so the generated code stays C99 even when the binding uses C11 or POSIX threads (Q62). A program that uses only explicit `own` allocations needs nothing beyond crt. A file in dynamic mode (REQ-30) needs libsafec and the collector; its `Dyn` dispatch and the host API's name table are runtime type information, the one stated exception to this rule, and the build report lists every dynamic unit (spec/dyn.md §5, Q128).

## 1. Requirements

### REQ-1: No preprocessor

SafeC has no preprocessor. There is no separate textual pass before compilation. Metaprogramming is part of the language: compile-time functions written in SafeC give the features the C preprocessor gives.

Example: C `#include <stdio.h>` becomes SafeC `cinclude(stdio.h)`, which reads the header's declarations as foreign declarations. It is not a text substitution.

Functional requirements:
- **FR-1.1** SafeC source is never passed through a textual preprocessor. The lexer reads the file as it is. No `#` directive is recognized.
- **FR-1.2** Metaprogramming is part of the language. Compile-time operations are written in SafeC and run in compiler context.
- **FR-1.3** Each feature of the C preprocessor has a SafeC form:

  | C preprocessor feature | SafeC form |
  |---|---|
  | `#include <file>`, `#include "file"` | `cinclude(file)`, `cinclude("file")` for C headers; `include(file)`, `include("file")` and `use name = include(...)` for SafeC modules (language §2.1, §3.3) |
  | `#define NAME value` | `const NAME: T = value;` |
  | `#define F(x) body` | compile-time function `comptime fn f(x: expr) -> expr { return quote { ... }; }` |
  | `#if / #ifdef / #else` | the special form `when (cond) { ... } else { ... }` (language §3.4) |
  | `#error "msg"` | `error("msg")` |
  | `__FILE__`, `__LINE__` | `file()`, `line()` |
  | `#line` (output mapping) | the compiler emits `#line` directives in the C output (spec/modules-and-tooling.md §4); SafeC source has no form that sets the line |
  | `#pragma` | `pragma(name)`, as a file pragma or an item pragma (language §3.1) |

- **FR-1.4** `include("file")` (or the bare form `include(file)`) locates the file by the search order of language §3.3 and imports that module: its `pub` declarations become visible, and the module is compiled as its own unit (REQ-28). It does not paste text.
- **FR-1.5** Compile-time functions receive and return compile-time values (types, constants, strings, syntax nodes). They run during compilation and are not part of the emitted program.
- **FR-1.6** A compile-time function that fails reports an error at the call site, with the call's source location.
- **FR-1.7** Compile-time calls are evaluated in source order within a unit, under a fuel budget.
- **FR-1.8** Code emitted from compile-time calls is type-checked and borrow-checked like any other SafeC code.

Acceptance:
- **AC-1.1** A file that contains `#include`, `#define`, or `#if` is rejected with E110, and the diagnostic names the SafeC form.
- **AC-1.2** `cinclude(stdio.h)` makes the declarations from `stdio.h` available, with no text substitution.
- **AC-1.3** Each row of the FR-1.3 table has a working SafeC form and a test.
- **AC-1.4** A compile-time function that raises an error stops compilation and reports the call-site location.
- **AC-1.5** Code generated by a compile-time call is type-checked, and a type error in that code is reported.

### REQ-2: Rust-style borrow checker

An owned value has one owner. The compiler tracks shared and exclusive borrows of it. Several shared borrows may be live at once. An exclusive borrow is an error while any other borrow is live. Freeing or dropping an owned value is an error while any borrow of it is live.

Example:

    var b: own(Buffer) = buffer_create(64);
    const r = buffer_read(&b, 0);    // shared borrow
    const s = buffer_read(&b, 1);    // another shared borrow: OK
    buffer_write(^b, 2, 10);         // error E001 if r or s is used later
    free(b);                         // error E001 if any borrow is still live

Functional requirements:
- **FR-2.1** A value of type `own(T)`, or of a type that contains one or has a destructor, has one owner.
- **FR-2.2** A borrow is a use of a value through `ref(a, T)` (shared, written `&x`) or `mut(a, T)` (exclusive, written `^x`), without transferring ownership.
- **FR-2.3** Any number of shared borrows may be live at once.
- **FR-2.4** An exclusive borrow is rejected while any other borrow of an overlapping place is live.
- **FR-2.5** Releasing an owned value (`free`, `drop`, assignment over it, scope-end drop) is rejected while any borrow of it is live.
- **FR-2.6** Each borrow error reports the location of the conflicting use and the location of the live borrow that causes it.
- **FR-2.7** The borrow checker runs at compile time and adds no runtime cost.

Acceptance:
- **AC-2.1** Two `buffer_read(&b, ..)` calls compile.
- **AC-2.2** A `buffer_write(^b, ..)` call while a shared borrow is live is rejected with E001, with both locations in the diagnostic.
- **AC-2.3** `free(b)` while any borrow is live is rejected with E001.
- **AC-2.4** Borrow checking adds no runtime instructions to the emitted code.

### REQ-3: Ownership tracking

- **FR-3.1** For every program point, the compiler records the state of each owned value: owned, moved, borrowed, or freed (spec/borrow-checker.md §10.1).

Acceptance:
- **AC-3.1** Every owned value is reported as owned, moved, borrowed, or freed at each program point in the compiler's dump output.

### REQ-4: Liveness analysis

- **FR-4.1** The compiler computes, for each borrow, the set of program points where the borrow may still be used. A borrow is live from its creation to its last possible use. A drop at scope end counts as a use (Q6).

Acceptance:
- **AC-4.1** A borrow used after its last use point does not cause a conflict.

### REQ-5: Conflict detection

- **FR-5.1** An exclusive borrow is rejected while any other borrow of an overlapping place is live.
- **FR-5.2** A shared borrow, or a read, is rejected while an exclusive borrow of an overlapping place is live.
- **FR-5.3** A call that takes an exclusive receiver and reads the same place in its arguments is accepted through two-phase borrowing; the exclusive loan activates when the call starts (spec/language.md §7.5, Q81).

Acceptance:
- **AC-5.1** Two exclusive borrows of the same value, or an exclusive and a shared borrow live together, are each rejected with both locations.
- **AC-5.2** `v.push(v.len)` on `var v: Vec(u64)` compiles.

### REQ-6: Lifetime constraints

A returned or stored borrow must not outlive its source.

- **FR-6.1** A returned or stored borrow is rejected if its source may be freed, moved or dropped before the borrow's last use (E017).
- **FR-6.2** Lifetimes inside a body and lifetime arguments at calls are inferred. Named lifetimes in signatures are related by outlives bounds (`b: lifetime + a`) and by variance; a body is checked against its signature, and a borrow stored through a `mut` parameter must outlive that parameter's referent (spec/borrow-checker.md §10.6, Q76).

Acceptance:
- **AC-6.1** Returning a borrow of a local value is rejected with E017.
- **AC-6.2** Pushing `&x` of a local `x` into a `Vec(ref(i32))` reached through a `mut` parameter is rejected.

### REQ-7: Move semantics

- **FR-7.1** Assigning an owner, or passing it to a parameter that takes ownership, moves it. The source is marked moved.
- **FR-7.2** Any use of a moved value is rejected with E002, naming the location of the move.
- **FR-7.3** A value of a `Copy` type is copied, not moved. `Copy` holds for primitives, `char`, `ptr(T)`, `gc(T)`, `ref(a, T)`, `slice(a, T)`, `str(a)`, capture-free function values, `dyn_ref`, and aggregates of these; it does not hold for `own(T)`, `mut(a, T)`, `slice_mut(a, T)`, closures, `dyn_mut`, `dyn_own`, or types with a destructor. Passing a `mut` binding where a `mut` parameter is expected reborrows it implicitly instead of moving it (spec/language.md §9.8, Q77).
- **FR-7.4** Moving out of a field, an index or through a borrow is rejected; the value is taken with `replace`, `take` (for `Option`) or `swap`, or by moving the whole aggregate (spec/language.md §13.1, Q78).

Acceptance:
- **AC-7.1** Using a value after passing it to a taking parameter is rejected with E002 and the move location.
- **AC-7.2** `take(^s.field)` on `field: Option(own(T))` compiles and leaves `None` in the field.

### REQ-8: Drop rules

The compiler determines when owned values are released. Release is deterministic.

- **FR-8.1** An owned value is released exactly once: at an explicit `free` or `drop` call if one is made, otherwise at the end of its scope, unless it was moved.
- **FR-8.2** The point at which a drop happens is visible in the source or in the diagnostics. A drop the compiler inserts at the end of a branch, because another branch moved or freed the owner, is reported as a note, and the tool lists every drop point of a function on request (spec/borrow-checker.md §10.7, Q82). No run-time drop flag is used.
- **FR-8.3** A type may define a destructor by satisfying the prelude requirement `Drop` (spec/language.md §9.8, Q75). The destructor runs exactly once, before the type's fields are dropped, and a type with a destructor is move-only.
- **FR-8.4** `defer` bodies run at every exit of their block in reverse order, interleaved with drops; a `defer` body is checked at each exit edge, so it borrows nothing before the block exits (spec/control-flow.md §1, Q79).

Acceptance:
- **AC-8.1** Each owned allocation is freed once: at its explicit release or at scope exit. A test shows no double free and no leak for each case.
- **AC-8.2** `if c { consume(x); }` with an owner `x` compiles; the generated code drops `x` on the path where `c` is false, a note names that drop, and using `x` after the `if` is rejected with E002.
- **AC-8.3** `defer { close(^f); }` followed by uses of `f` in the same block compiles.

### REQ-9: Unsafe boundary

A clearly marked escape hatch allows operations the checker cannot verify. It is needed for FFI, `realloc`, intrusive data structures, and hardware access. Code outside the boundary is fully checked.

- **FR-9.1** Code inside an `unsafe` block may use the operations in FR-9.2; those operations are not checked by the ownership and borrow rules.
- **FR-9.2** Operations allowed only in an unsafe block: calls to foreign and `unsafe` functions, dereference of raw pointers, conversions between raw pointers and checked types, pointer arithmetic, access to mutable globals, `volatile_read`/`volatile_write`, inline assembly, unchecked indexing, and reading a `union` field (spec/language.md §12.3).
- **FR-9.3** The unsafe boundary is marked in the source. It is never inferred, and it is hygienic: tokens spliced into a macro's `unsafe` block keep the safety context of the call site (Q58).
- **FR-9.4** `unsafe` may qualify a function declaration, for example `unsafe fn strlen(s: ptr(const(c_char))) -> usize;`. The qualifier applies to the function. Every call to an `unsafe` function is an error outside an `unsafe` block.
- **FR-9.5** The body of an `unsafe` function is checked like any other code. An unsafe operation inside it must be written in an `unsafe { }` block.
- **FR-9.6** No file-level or unit-level unsafe mode exists. Unsafe is always marked on a declaration or a block.
- **FR-9.7** Safe code may call an `unsafe` function inside an `unsafe { }` block. The enclosing function stays safe.
- **FR-9.8** Unsafe code may call any safe function with no marker.
- **FR-9.9** Raw pointers may hold `null`, and code inside `unsafe` may write through them. Dereferencing a null raw pointer inside `unsafe` fails at run time as in C. Outside `unsafe` dereferencing a raw pointer is an error.
- **FR-9.10** Behaviour is undefined only inside `unsafe`, with one stated exception: a build with `--f-disable-boundscheck` (FR-23.6). Mutable globals (`var` at top level) are accessed only inside `unsafe`; safe shared state uses `const` globals of `Sync` interior-mutability types (spec/language.md §6.4, Q53).

Acceptance:
- **AC-9.1** An FFI call outside an `unsafe` block is rejected. The same call inside one compiles.
- **AC-9.2** Reading a top-level `var` outside `unsafe` is rejected with E401.

### REQ-10: Lifetimes of borrow results

A function that returns a borrow states, in its signature, which input the result borrows from (Q7): by a named lifetime, or by the elision rules when there is one borrow input or a `self` receiver (Q76). Lifetimes inside function bodies and lifetime arguments at calls are inferred (REQ-4, REQ-6).

Example:

    const list_get = (a: lifetime, list: ref(a, List), i: u64) -> ref(a, Item) => { ... };
    // the returned borrow cannot outlive the borrow of `list`

Functional requirements:
- **FR-10.1** A function whose result contains a borrow ties it to the parameter(s) it borrows from, by a named lifetime or by the elision rules (one borrow parameter, or a `self` receiver; spec/borrow-checker.md §10.6, Q76). Lifetime parameters are inferred at each call and never passed. Results of type `own(T)`, `ptr(T)`, `gc(T)` or a value carry no lifetime.
- **FR-10.2** An annotation must name only parameters that are borrows. A missing annotation where elision does not apply, an annotation naming a non-existent or non-borrow parameter, or an annotation that omits a parameter the result may derive from is an error (E010).
- **FR-10.3** A borrow type is a constructor call (`ref`, `mut`, FR-20.6). A lifetime is a compile-time parameter declared `a: lifetime`; it ties the result to the parameter(s) that take the same `a`.
- **FR-10.4** Every REQ-10 error reports: the function signature; the return expression that creates the dependency; each parameter the result may derive from; the suggested annotation text; and the location of each.

Acceptance:
- **AC-10.1** `const list_get = (a: lifetime, list: ref(a, List), i: u64) -> ref(a, Item) => { ... };` compiles, and so does the elided form `(list: ref(List), i: u64) -> ref(Item)`. A function with two borrow parameters and an elided borrow result is rejected with E010 and the suggested annotation.
- **AC-10.2** A function returning a borrow derived from two inputs, annotated with only one of them, is rejected with E010 listing the omitted input.
- **AC-10.3** Returning a borrow of a local from an annotated function is rejected with E017; returning a `ref(b, T)` as `ref(a, T)` without the bound `b: lifetime + a` is rejected with E010.

### REQ-11: Constrained C pointer operations

C pointer operations are kept but constrained.

- **FR-11.1** `&x` creates a shared borrow of the place `x`, subject to REQ-2 and REQ-5.
- **FR-11.2** `*p` requires `p` to be a live owner or borrow. Dereferencing a raw pointer is an error outside an `unsafe` block.
- **FR-11.3** Assigning an owner moves it (FR-7.1).
- **FR-11.4** `free(p)` requires `p` to be a live `own(T)`. Calling it on a borrow, a raw pointer or a `gc` value is an error (E012).
- **FR-11.5** Pointer arithmetic is allowed only on raw pointers `ptr(T)` and only inside `unsafe` (including `p[i]`, which denotes `*(p + i)`). Borrows have no pointer arithmetic; sub-ranges of arrays and slices are taken by range indexing (FR-23.4) (spec/language.md §7.3).
- **FR-11.6** A raw pointer may be used for legacy patterns. Converting it to a checked borrow requires an explicit `unsafe` operation.
- **FR-11.7** Field access and indexing auto-dereference through `own`, `ref` and `mut` (spec/language.md §7.2). A raw `ptr(T)` never auto-dereferences: field access and method calls require an explicit `(*p)`; raw indexing `p[i]` is allowed only inside `unsafe` and denotes `*(p + i)` (FR-11.5).
- **FR-11.8** Borrow expressions: `&x` is a shared borrow of the place `x`, and `^x` is an exclusive borrow of it. The operator states the mode; no context infers it. A conversion with `as` never changes a borrow's mode (Q26, Q27).

Acceptance:
- **AC-11.1** `*p` on a moved owner is rejected. `free(p)` on a borrow is rejected with E012. `p + 1` on a borrow is rejected, and on a `ptr(T)` outside `unsafe` is rejected.
- **AC-11.2** Converting a raw pointer to a borrow outside `unsafe` is rejected.
- **AC-11.3** `const b: ref(_, Chunk) = &c;` is shared; `zero_first(^c)` with `zero_first(c: mut(_, Chunk))` is exclusive; passing `&c` where `mut` is expected is an error.
- **AC-11.x** `p.f` and `p.m()` on `p: ptr(T)` are rejected, inside and outside `unsafe`; `(*p).f` and `(*p).m()` are accepted inside `unsafe` and rejected outside with E400.
- **AC-11.y** `p[i]` and `p[i] = e` on `ptr(T)` are accepted inside `unsafe` and rejected outside with E400; `p[i]` on `ptr const T` rejects a write with E003; `p[i]` on `ptr(void)` or a function-pointer type is rejected with E300.
- **AC-11.z** `p.x` error diagnostic names the explicit fix `(*p).x` (or `p[0].x`); it must not merely report a missing field on the pointer type.

### REQ-12: Allocation mechanisms

SafeC provides every allocation mechanism. The user chooses which to use. There is no default allocator and no mandatory collector.

Mechanisms:
- explicit allocation and free, with owned pointers (REQ-8);
- arenas, which free many allocations together;
- garbage collection, for values whose reclamation the language does not decide;
- reference counting, through the library types `Rc(T)` and `Arc(T)` (REQ-27).

Functional requirements:
- **FR-12.1** Explicit allocation (`box(expr)`, `box_zeroed(T)` for `Zeroable` types, and the non-aborting `try_` forms) returns an `own(T)`. The owner frees it, drops it at scope end, or moves it. REQ-8 applies in full.
- **FR-12.2** An arena owns the allocations made in it. They are freed together when the arena is reset or destroyed. A borrow from an arena carries the arena's lifetime and may not outlive it; a reset while an arena borrow is live is rejected (E001). Freeing one object from an arena is an error. An arena holds no type with a destructor and no type that carries `gc` (spec/memory.md §1).
- **FR-12.3** A garbage-collected pointer `gc(T)` is allocated only with `gc.new` from the designated GC arena. Its storage is reclaimed by a collector, not by the program. It has no `free` and is never an owner. `gc(T)` is `Copy`; safe code forms only shared borrows of a `gc` object, and mutation goes through interior-mutability cells. A `gc` object may not contain an owner (no finalisers), and every allocation of a type that carries `gc` is traced by the collector (spec/language.md §11.4, Q55).
- **FR-12.4** Conversions between mechanisms are explicit. `gc.from_box(own(T))` moves an owner into the collector and consumes it. Turning `gc(T)` into `own(T)` is an error outside `unsafe`.
- **FR-12.5** The arena runtime is C99 code in libsafec. Only programs that use it link libsafec. The GC arena is bound to a collector through a fixed binding interface in libsafec; the first binding is the Boehm–Demers–Weiser collector (libgc), linked explicitly. The compiler emits the root and traced-allocation calls the binding needs for values that carry `gc`.
- **FR-12.6** Every allocation names its mechanism at the call site, including closure environments (FR-13.5). Nothing is allocated by an implicit default.
- **FR-12.7** A declaration, struct-literal field, array element or zeroed allocation without an initializer is allowed only for a `Zeroable` type. `own`, `ref`, `mut`, `gc`, function values, closures and trait objects are not `Zeroable`, so they always have an initializer (spec/language.md §6.1, Q52; E301).

Acceptance:
- **AC-12.1** An explicit allocation that is neither freed nor moved is dropped at scope exit, with no leak (REQ-8).
- **AC-12.2** A borrow from an arena used after the arena is reset or destroyed is rejected.
- **AC-12.3** `free` applied to a `gc(T)` is rejected with E012.
- **AC-12.4** Forming `^g` on a `gc(T)` value in safe code is rejected with E001; `&g` compiles.
- **AC-12.5** A program that uses no `gc` or arena mechanism links without libsafec.
- **AC-12.6** A `gc(T)` allocated other than through `gc.new`, or whose `T` contains an owner, is rejected with E013.
- **AC-12.7** A `gc` object referenced only through a live borrow, or only from a traced `own` allocation, is not reclaimed while that reference is reachable.
- **AC-12.8** `var r: ref(i32);` with no initializer is rejected with E301.

### REQ-13: Code as data (closures)

Functions are values. A function literal can be stored, passed as a handler, returned, and composed.

Example:

    const add = (a: i32, b: i32) -> i32 => a + b;
    const add_n = (n: i32) -> own((i32) -> i32) => box((x: i32) use [n] -> i32 => x + n);

Functional requirements:
- **FR-13.1** A function literal is an expression with a function type. It may be assigned to a variable, passed as an argument, returned, and stored in a data structure.
- **FR-13.2** A function literal may use variables of the function it appears in. Capture is implicit; an explicit capture list `(params) use [x, &y, ^z] => body` may state the mode of each capture (Q10, Q107). Capture follows the borrow rules: a capture by borrow carries that borrow's lifetime (REQ-2, REQ-6).
- **FR-13.3** A closure that outlives a borrow it captured or its defining frame is rejected (E014).
- **FR-13.4** Composition and currying: a function may take closures and return an escaping closure. Partial application is a library function over closures.
- **FR-13.5** Closure storage is explicit (spec/language.md §9.5, Q11): a non-escaping closure is `ref(a, F)` or `mut(a, F)` with its environment on the defining frame's stack; an escaping closure is `own(F)`, created with `box`, or `gc(F)`, created with `gc.new`. FR-12.6 applies to closure environments.
- **FR-13.6** Terminology: a *function literal* is the syntax `(params) => body`. A *closure* is a function literal that captures at least one variable. A function literal that captures nothing is an *anonymous function*; it is a function value and not a closure.
- **FR-13.7** A capture-free function value (anonymous function or named function) is accepted wherever a plain C function pointer of the same signature is expected, including as an argument to a C callback parameter or an FFI function, with no conversion written. Elsewhere, converting a capture-free function value to a function pointer is written explicitly with `as`. A closure is never accepted where a function pointer is expected; passing one is error E016.

Acceptance:
- **AC-13.1** A closure stored in a variable, passed to a function, and called gives the expected result.
- **AC-13.2** A closure returned from a function as `own((i32) -> i32)`, and composed with another, computes the composition.
- **AC-13.3** A closure capturing a local borrow and returned from the function is rejected with E014.

### REQ-14: `match` replaces `switch`

`switch` is removed from SafeC. `match` is the only multi-way branch.

Functional requirements:
- **FR-14.1** The `switch` statement is not part of SafeC; `switch` is reserved so that using it gives E109.
- **FR-14.2** `match` covers the cases `switch` covers: integer, character, and enumeration values, with a `default` arm, plus ranges, OR-patterns, guards, destructuring and tuple patterns (spec/control-flow.md §2).
- **FR-14.3** `match` over an enumeration or a tagged union must cover every variant, or it is an error that lists the missing variants (E302).
- **FR-14.4** `match` lowers to C99 `switch` or an `if` chain. Lowering does not change behaviour.
- **FR-14.5** A `default` arm is required when the arms do not exhaust the scrutinee's type (integers, partial enum matches), and is omitted when every variant or value is listed; a redundant `default` is a warning (E303). This supersedes the earlier rule that every `match` needs a `default` (Q12, language §8.4).

Conflict: design rule 4 says anything possible with C must stay expressible. Removing `switch` keeps the capability through `match`.

Acceptance:
- **AC-14.1** A `switch` statement is rejected with E109, and the diagnostic names `match`.
- **AC-14.2** A `match` over an enumeration with a missing variant is rejected with E302 and lists the missing variants.
- **AC-14.3** A `match` on an integer without a `default` arm is rejected with E302; a `match` that lists every variant of an enum compiles without one, and adding `default` gives the warning E303.

### REQ-15: Native string that carries its length

- **FR-15.1** `str(a)` holds a pointer and a length. Its length is read in constant time and is never computed by scanning for a terminator.
- **FR-15.2** Conversion to and from a C NUL-terminated string is explicit. A call to a C function that expects `const char *` passes an explicit conversion (rule 4, rule 2): `CString` (owned, NUL-terminated) and its borrowed `as_ptr`, `str.cstr("...")` (compile-time, Q161) for literals, and `unsafe CStr.from_ptr` for C strings read back (spec/memory.md §4a, Q129). Owned run-time text is `String` (`std/str`).
- **FR-15.3** Indexing a string is bounds-checked against its length.
- **FR-15.4** A `str(a)` is a borrowed view with lifetime `a`, under the borrow rules of a shared slice. String literals have type `str(static)`. Text built at run time lives in an owned or collected buffer from which a `str(a)` is borrowed (spec/language.md §4.4, Q56).
- **FR-15.5** A `str` is a sequence of bytes. UTF-8 decoding into `char` is explicit, through `std/utf8` (Q14, spec/memory.md §4).

Acceptance:
- **AC-15.1** Indexing a string past its length is rejected at run time with a bounds trap, or at compile time when the index is constant.
- **AC-15.2** Passing a `str` where a C string is expected, without the explicit conversion, is rejected.
- **AC-15.3** Returning a `str` borrowed from a local buffer is rejected with E017.

### REQ-16: Growable arrays

- **FR-16.1** The library type `Vec(T)` (std/vec) holds its elements with a length and a capacity. Appending grows the storage when needed. It is a library type, not a builtin (spec/language.md §4.5, Q15).
- **FR-16.2** The storage comes from an allocation mechanism named by the constructor (FR-12.6). There is no default.
- **FR-16.3** Growth moves the storage. A borrow of an element held across an append is rejected, because the append is an exclusive access to the vector (E001; E015 names the growth case).
- **FR-16.4** `Vec(T)` satisfies `Index`, `IndexRef`, `IndexMut` and `IndexSet`, and `IntoIter` for `for` loops (spec/language.md §7.1, §8.5).
- **FR-16.5** Dropping a `Vec(T)` drops its elements in reverse index order; an element removed from the vector is not dropped again by it (spec/memory.md §2a, Q127).

Acceptance:
- **AC-16.1** An element borrowed, then the vector appended to, then the borrow used, is rejected.
- **AC-16.2** A vector created without naming a mechanism is rejected.

### REQ-17: Hashtable

- **FR-17.1** The library type `Map(K, V)` (std/map) maps keys to values; "object" means this typed table, and dynamic key-value objects are `Dyn` maps in dynamic mode (Q16, REQ-30). Key equality is the key type's `Eq` satisfaction, and keys satisfy `Hash` (declared in `std/hash`, `Map(K, V) where Hash(K)`, Q156). Lookups take the key by `ref(K)`, and string-keyed maps also accept a `str` (`get_str`, Q163).
- **FR-17.2** The table's storage comes from a named allocation mechanism, as in FR-16.2.
- **FR-17.3** An insert that may rehash is an exclusive access, so a borrow of a stored value held across it is rejected, as in FR-16.3.
- **FR-17.4** `m[k]` on an absent key traps (the run-time `requires` of `get`); a checked lookup returns `Option(V)`.
- **FR-17.5** Iteration order is insertion order, for `Map`, `Set`, `DynMap` and `json.stringify`; equality ignores order; the hash function is the streaming `Hasher` of `std/hash`, `SipHash13` by default (language §4.5, Q175).
- **FR-17.6** Dropping a `Map(K, V)` drops each entry's value, then its key; the order between entries is unspecified (spec/memory.md §2a, Q127).

Acceptance:
- **AC-17.1** An insert followed by a lookup returns the inserted value.
- **AC-17.2** A borrow of a stored value, held across an insert, is rejected.

### REQ-18: Compile-time metaprogramming

- **FR-18.1** A compile-time function is defined as `comptime fn name(params) -> R { ... }` and called as `name(args)`, with no `@` at the call. It runs in the SafeC interpreter (Q3) under a fuel budget. Its parameters and result may be ordinary compile-time values, types, or syntax nodes.
- **FR-18.2** `token` is a compiler-defined type of typed syntax objects. Code is represented by explicit `token` objects, created and inspected by compile-time code. It is never a string.
- **FR-18.3** Code is built with the special form `quote { ... }`. `$name` splices a `token` or a compile-time constant into a quote (language §1.5, Q113).
- **FR-18.4** An identifier written inside a quote resolves at the definition site. A call-site name enters only through a syntax parameter spliced with `$`.
- **FR-18.5** Generated code is type-checked and borrow-checked where it is spliced (FR-1.8).
- **FR-18.6** A string definition such as `@define("name", "expr")` is an error. Constants use `const`.
- **FR-18.7** A `token` object is the only representation of code in compile-time functions.
- **FR-18.8** Tokens are refined by syntactic category: `expr`, `stmt`, `decl`, `type`, and `ident`. `token` is the general form. Refinement is checked when a quote is built.
- **FR-18.9** A parameter of a block literal passed as a token is bound hygienically in the generated code, so it cannot capture a name of the caller.
- **FR-18.10** A name cannot be both a runtime function and a compile-time function in the same scope (E210).
- **FR-18.11** Safety context is hygienic. Tokens spliced into a quote keep the safety context of the call site, and an `unsafe` block written in a quote covers only the tokens the quote wrote (FR-9.3; Q58).

Acceptance:
- **AC-18.1** The `foreach` example (a compile-time function that emits a loop calling its block for each element of a list token) compiles, and the expanded program prints each element.
- **AC-18.2** `@define("name", "expr")` is rejected with a diagnostic that names `const`.
- **AC-18.3** A local declared in a quote does not capture a caller's variable of the same name.
- **AC-18.4** A type error in code produced by a splice is reported at the splice with both the quote and the call site.
- **AC-18.5** A compile-time function whose quote wraps `$x` in `unsafe { }`, called with a raw-pointer dereference outside any `unsafe` block, is rejected, naming the quote, the splice, and the call site.

### REQ-19: Compile-time functions return syntax nodes

- **FR-19.1** A compile-time function may return any syntax node of the language: a type, an expression, a statement, a declaration, a pattern, or a block. The node kind is chosen by the context of the call.
- **FR-19.2** The result kind is checked where the call appears. A call that yields a declaration where an expression is required is an error at the call (E310).
- **FR-19.3** Types are compile-time values. A compile-time function whose result is a type is a type constructor (REQ-20).

Acceptance:
- **AC-19.1** The `foreach` example (`comptime fn foreach`, called as `foreach(...)`, language §3.5) yields a statement in a statement context.
- **AC-19.2** A compile-time call that yields a type in an expression position is rejected with E310, naming the expected kind.

### REQ-20: Type constructors

- **FR-20.1** A type constructor is a compile-time function whose result is a type. Its arguments are types, compile-time constants, or lifetimes. Example: `ptr(i32)` and, with a lifetime argument, `ref(a, i32)`, where `a: lifetime`.
- **FR-20.2** A declaration takes its type from a constructor call: `myptr: ptr(i32)`. A declaration binds one name and one type, so declarator ambiguity cannot arise.
- **FR-20.3** Builtin constructors cover ownership and borrowing (`own`, `ref`, `mut`), raw pointers (`ptr`), `gc` pointers, arrays, slices, strings and trait objects. They are prelude names, not keywords (Q86). The borrow checker relies on their fixed meanings.
- **FR-20.4** Lifetimes are passed to constructors as arguments: `ref(a, i32)`, `mut(a, i32)`, where `a` is declared `a: lifetime`. In a signature the lifetime may be elided by the rules of spec/borrow-checker.md §10.6, and in a body it is inferred.
- **FR-20.5** User-defined checkers (linters, user rules, proof and constraint verifiers) are compile-time functions. A checker receives syntax nodes and returns only `verdict` and `diag` values (rules.md B.6, G.4.4); it may read the program but may not change its types, ownership, access, or lifetimes, and it does not generate code. A user type constructor is pure.
- **FR-20.6** The constructor call is the canonical form of pointer and borrow types: `own(T)`, `ref(a, T)`, `mut(a, T)`, `ptr(T)`, `gc(T)`. `&T` and `^T` are sugar for `ref(_, T)` and `mut(_, T)` in type position only; a type that names a lifetime needs the constructor form. `&x` and `^x` remain the borrow expressions (FR-11.8).
- **FR-20.7** Single-argument type constructors (`const`, `own`, `ptr`, `gc`, and `ref`/`mut` without a lifetime) may be written as juxtaposed prefixes, for example `x: ptr const i32`, which is the same type as `x: ptr(const(i32))`; `const` is a type constructor only as a raw-pointer pointee (language §4.2, Q120). A prefix binds to the single following type term; a function type after a prefix needs parentheses; a lifetime argument needs parentheses. Diagnostics print the canonical form.
- **FR-20.8** In a call argument, a type and a value are told apart by the kind of the parameter they bind to, not by their spelling (language §4.2, Q109).

Acceptance:
- **AC-20.1** `myptr: ptr(i32)` declares a raw pointer to i32 with the same meaning as the builtin pointer type.
- **AC-20.2** A user type constructor whose body is not pure is rejected.
- **AC-20.3** `x: ptr const i32` and `x: ptr(const(i32))` produce the same type; `x: const(i32)` is rejected (E315). `ref a i32` is rejected with a fix suggesting `ref(a, i32)`.

### REQ-21: Compiler feedback is a primary requirement

The language is designed for humans and for coding agents. Compiler feedback is a first-class requirement, and the maximal form is the goal.

- **FR-21.1** The compiler reports every error and warning it can find in one run, not only the first. Errors that block later checks are reported with the checks they block.
- **FR-21.2** Every diagnostic names a stable code from the catalogue of language §15.2 (Q116): E0xx ownership and borrows, E1xx lexical and syntax, E2xx names, modules, imports and pragmas, E3xx types and inference, E4xx `unsafe`, FFI and building, E5xx laws, contracts, proofs and the gate, E6xx compile-time evaluation. Lints are named warnings.
- **FR-21.3** Every diagnostic gives: the exact source span; the entities involved (allocations, borrows, names, types, quotes and call sites); the expected and actual kinds or types, when they apply; the control-flow or call path that produced it; and a suggested fix in machine-applicable form where one exists.
- **FR-21.4** Diagnostics are available in a machine-readable form (`--json`, one record per diagnostic) as well as human text, and every record has the same fields.
- **FR-21.5** Every diagnostic code has a long-form explanation that can be queried by the tool.
- **FR-21.6** Compile-time code reports its own errors and its `error(...)` calls with the call path through the interpreter, and with the splice site.
- **FR-21.7** The compiler exposes its internal state on request (types of expressions, borrow intervals, computed lifetimes, drop points, expanded quotes) so that agents can check their reasoning.

Acceptance:
- **AC-21.1** A program with three independent errors produces three diagnostics in one run.
- **AC-21.2** Each diagnostic is available as a structured record with the fields in FR-21.3.
- **AC-21.3** A failure inside an expanded quote points to both the quote and the call site (AC-18.4).
- **AC-21.4** The explanation of every code is available from the tool (FR-21.5).

### REQ-22: Generics and trait objects

- **FR-22.1** Run-time generics are generic functions, methods, structs and enums with compile-time parameters (`T: type`, `a: lifetime`, `const n`), monomorphised per distinct tuple of concrete arguments (language §9.8, spec/generics.md §1, Q99). A compile-time function (`comptime fn name`) is a syntax macro, not a generics mechanism. There are no templates.
- **FR-22.2** A generic function is checked at its definition. Its type parameters are abstract within the body, and every operation in the body must be allowed by the constraints declared for those parameters (E512).
- **FR-22.3** Constraints are declared in a `where` clause, for example `fn max(T: type, a: T, b: T) -> T where Ord(T)`. A constraint may state a semantic property, such as an ordering law, purity, or idempotence, as a requirement with laws (REQ-31).
- **FR-22.4** A requirement is a compile-time entity, and users may define new ones. Operators on constrained parameters bind through prelude requirements (`Add`, …, `PartialEq`, `PartialOrd`); `Eq` and `Ord` add only laws (`Ord` requires `Eq`, tied by `lt_equals`), the operations take borrowed operands `ref(T)`, and floats satisfy only the partial requirements (spec/generics.md §4, Q93, Q94, Q140).
- **FR-22.5** An instantiation that does not satisfy a constraint is rejected at the call with E505, naming the constraint, the type that fails it, and the definition site.
- **FR-22.6** Withdrawn: templates and their `quote {{ ... }}` lexing are removed (Q99).
- **FR-22.7** A semantic constraint is discharged by a stated mode: proved by the checker, tested over a stated domain, assumed by the programmer with a reason, or checked by a named checker. The source must say which (rule 2). A tested, assumed, or checked constraint is recorded in the diagnostics and in the generated interface, and the report names the domain, the reason, or the checker (rules.md B.2, C.6).
- **FR-22.8** Omitted types of private functions are inferred only as plain value types; an ownership or borrow mode is never inferred (E305; spec/type-inference.md §2, Q100).
- **FR-22.9** Coherence: a satisfaction is written in the unit of the requirement or of its first argument's head type (orphan rule), at most one satisfaction exists for any unifying argument tuple (no overlap, no specialisation), and both rules are checked per unit and again at link time (rules.md H.2, H.3, Q95, Q97).
- **FR-22.10** Run-time polymorphism uses fat-pointer trait objects `dyn_ref(a, R)`, `dyn_mut(a, R)` and `dyn_own(R)`. A `dyn_ref` calls only `self: ref` operations; `mut` operations need `dyn_mut`. A `dyn_own(R)` holds no borrow; a payload with borrows is `dyn_own(R + a)` and cannot outlive `a`. Only requirements whose operations mention `T` solely as the receiver may be used (spec/generics.md §5, Q54, Q135).

Acceptance:
- **AC-22.1** `fn max(T: type, a: T, b: T) -> T where Ord(T) { if a < b { return b; } return a; }` is accepted, and the body is checked once against `Ord`; a body that uses an operation `Ord` does not provide is rejected at the definition with E512.
- **AC-22.2** A call instantiating the generic function with a type that lacks `Ord` (for example `f64`) is rejected at the call with E505, with the definition site in the diagnostic.
- **AC-22.3** An instantiation never reports a type or borrow error inside the generic body; only constraint failures (E505, E500) and type-level comparisons are reported at the call.
- **AC-22.4** Calling a `self: mut` operation through a `dyn_ref` is rejected; through a `dyn_mut` it compiles.
- **AC-22.5** Two satisfactions `R(Vec(T))` and `R(Vec(i32))` in one program are rejected with E506.

### REQ-23: Arrays and slices

Arrays own their storage. Slices are non-owning views.

- **FR-23.1** An array `array(T, N)` (sugar `[N]T`) owns its elements inline. Its length `N` is a term of an unsigned type and is part of its type. In run-time code `N` must have a compile-time value; there are no variable-length arrays (language §4.3, Q83). Zero-length arrays are allowed; `[0]T` has no elements but occupies one byte in C99 output and is not C-ABI compatible (Q68). An array has no lifetime of its own.
- **FR-23.2** Array literals: `[e1, ..., eK]` is canonical (Q164); a trailing `..` zero-fills the remaining elements and requires a `Zeroable` element type (FR-12.7); without `..` the element count must equal the array length.
- **FR-23.3** A slice `slice(a, T)` (or `slice_mut(a, T)`) is a non-owning view of a sequence of `T`. Its length is a runtime value carried with it. Its lifetime `a` is that of the memory it borrows. `[]T` is sugar for `slice(_, T)`.
- **FR-23.4** Range indexing of a place, `a[lo..hi]` (shared) or `^a[lo..hi]` (exclusive), produces a slice sharing storage with `a`. `..` is exclusive, `..=` inclusive.
- **FR-23.5** An array or slice is viewed as a whole slice with `a[..]` or `^a[..]`. `as` does not convert arrays or slices (Q106).
- **FR-23.6** A constant index or range that is provably out of range is a compile error. Other out-of-range accesses are checked at run time, and the check may be disabled by `--f-disable-boundscheck` (on by default). A build with the option is the one stated exception to "no undefined behaviour outside `unsafe`", and its report says `bounds checks disabled` (language §14.1, Q59). A single access is made unchecked only with `get_unchecked` inside `unsafe`.
- **FR-23.7** Arrays copy element-wise when the element is copyable, and move as a whole when the element is move-only.
- **FR-23.8** In C99 output an array lowers to a struct containing the C array, so that it can be assigned.
- **FR-23.9** Multi-dimensional arrays `[3][4]i32` have the C meaning.
- **FR-23.10** There are no slice literals (Q25). A slice comes from range indexing of a place, from a library container that owns its storage (for example `Vec(T)`), from an arena, or from `main`'s argument vector. A slice never owns.
- **FR-23.11** Indexing `x[k]` is defined through the prelude requirements `Index`, `IndexRef`, `IndexMut` and `IndexSet`, selected by place context; nested place indexing and compound assignment through an index keep the place context (language §7.1, Q80).
- **FR-23.12** Lengths and indices use `usize` and `isize`, which lower to `size_t` and `ptrdiff_t` (Q69).

Acceptance:
- **AC-23.1** `var b: [10]u8;` and `var a: array(u8, 10);` declare the same type.
- **AC-23.2** `const c: []u8 = a[3..8];` produces a slice of 5 elements that borrows `a`.
- **AC-23.3** `a[7..12]` on `a: [10]u8` with constant bounds is a compile error.
- **AC-23.4** Assigning an array of move-only elements moves the array.
- **AC-23.5** `x[i][j] = v` on `var x: [3][4]i32` writes to `x`.

### REQ-24: Decisions needed by the cat example

- **FR-24.1** The entry point is `fn main(argc: i32, argv: slice(_, ptr u8)) -> i32`. The lifetime of argv is inferred, not declared.
- **FR-24.2** External functions are declared one per function with `unsafe fn name(...) -> R;`, or grouped with `extern "C" { ... }`. Both forms are unsafe to call (FR-9.4). Foreign signatures use C-ABI types (`c_int`, `usize`, `ptr(const(c_char))`, …) that match the real C declaration (language §13.3, Q64).
- **FR-24.3** Builtins: `box(expr)`, `box_zeroed(T)`, their non-aborting `try_` forms, `free(p)`, and `raw_ptr(place)` are prelude functions. `len` is a read-only `.len` field on slices, arrays and strings.
- **FR-24.4** Field access and indexing auto-dereference through `own`, `ref` and `mut`; a raw `ptr(T)` never auto-dereferences: field access and method calls require an explicit `(*p)`, and raw indexing `p[i]` is allowed only inside `unsafe` and denotes `*(p + i)` (FR-11.7, FR-11.5).
- **FR-24.5** A `mut` borrow is passed where a `ref` is expected only by an explicit `&` of the place.
- **FR-24.6** `&&` and `||` are short-circuit on bool, with C's precedence (`&&` binds tighter).
- **FR-24.7** Loops: `while`; `for i in a..b` (exclusive range); `for x in s` over slices and arrays; `for x in e` over any type that satisfies the prelude `Iterator` or `IntoIter` requirement (language §8.5, Q85); C-style `for (init; cond; step)`. These forms are also available to macros that generate loops (REQ-18).
- **FR-24.8** Negative literal patterns, such as `-1 =>`, are allowed in match.
- **FR-24.9** Bounds checks are on by default. `--f-disable-boundscheck` turns them off for the whole build, with the report noting it (FR-23.6).

Acceptance:
- **AC-24.1** `chunk.data` and `argv[i]` compile when chunk is ref(a, Chunk) or argv is a slice.
- **AC-24.2** Passing a mut borrow where a ref is expected without an explicit `&` is an error.
- **AC-24.3** `match n { -1 => ... }` compiles for signed n.

### REQ-25: Evaluation order and expressions

- **FR-25.1** Operands, arguments and the parts of an assignment are evaluated left to right, with the order fixed by language §7.5 (Q81); there is no unsequenced behaviour.
- **FR-25.2** Integer arithmetic wraps; division by zero, `MIN / -1`, an out-of-range shift count and an out-of-range float-to-integer conversion trap. Conversions are explicit with `as`, and the allowed conversions are listed in language §4.8.
- **FR-25.3** Operator precedence follows C where SafeC keeps an operator; mixing different bitwise operators, chaining comparisons and chaining assignments need parentheses (E106, E107, E108; Q104, Q105).

Acceptance:
- **AC-25.1** `f(g(), h())` calls `g` before `h`.
- **AC-25.2** `a & b | c` is rejected with E108; `(a & b) | c` compiles.

### REQ-26: Structured concurrency

- **FR-26.1** Concurrency is lexical: tasks are started with `start` or `spawn` inside a `scope` block and are joined before the block exits. There are no detached tasks in safe code (spec/concurrency.md §1).
- **FR-26.2** A child task may borrow outer locals for the scope's lifetime; shared borrows require `Sync(T)` and moved values require `Send(T)`. `Send` and `Sync` are structural properties from the table of spec/concurrency.md §3; `Copy` implies neither, and `ptr`, `gc`, `Dyn`, `Rc` and single-threaded cells are not `Sync` (Q57). `unsafe satisfy Send(T)` is an assumption listed in the report.
- **FR-26.3** Data races are prevented in safe code. Mutable globals are `unsafe` (FR-9.10).
- **FR-26.4** Threads, atomics and locks are libsafec types reached through the thread binding, a C99 header and object with a fixed ABI selected at build time (`c11`, `posix` or `single`); generated code embeds the binding's opaque storage types inline (rule 5, Q62; spec/concurrency.md §7, Q132).
- **FR-26.5** A `scope` is an expression. Its value is the block's value, or `Result(V, E)` when a `start` child can fail with `E`; the first failure cancels the siblings and is returned once all children have exited. `t.join()` returns `Result(R, Cancelled)` (spec/concurrency.md §2, Q125, Q142).
- **FR-26.6** Cancellation is cooperative and has no unwinding: it is observed only at cancellable operations (`join`, `sleep`, `checkpoint`, lock acquisition, channel operations, `select`, libsafec I/O), each of which returns a `Result`. A blocking foreign call is not cancellable (spec/concurrency.md §4).
- **FR-26.7** `select` waits on several channel operations, timeouts and cancellation; every `select` that can wait has a `cancelled` arm (E316). `Atomic(T)` is limited to `bool`, integer and integer `c_*` types, and an ordering invalid for the operation is E318. `Mutex.new`, `RwLock.new` and `Atomic.new` with constant arguments are constant initialisers usable in a top-level `const` (spec/concurrency.md §5).

Acceptance:
- **AC-26.1** Starting a task that captures `&x` for a type `x` that is not `Sync` is rejected with E304.
- **AC-26.2** A `scope` whose tasks write disjoint fields of one struct through `^s.a` and `^s.b` compiles.
- **AC-26.3** A `scope` in which one `start` child returns `Err(e)` evaluates to `Err(e)` after the other children have exited.
- **AC-26.4** A `select` that can wait and has no `cancelled` arm is rejected with E316.

### REQ-27: Error handling and library memory types

- **FR-27.1** Recoverable errors are values of the prelude type `Result(T, E)` (sugar `T or E`); `Option(T)` is the prelude optional type (language §4.3c). There are no exceptions and no hidden unwinding.
- **FR-27.2** Postfix `?` returns early with the error, converting it to the function's error type through the requirement `ErrFrom(E, F)` when the types differ; a missing conversion is E505, and `?` never converts between `Option` and `Result`. `expr or fallback` supplies a value on error, and `expr or else (pat) { ... }` handles it in a block. Every early exit runs drops and `defer` bodies (spec/errors.md §2, Q126).
- **FR-27.3** Unrecoverable faults (bounds, division, failed `requires`) are traps; a trap aborts the program in static code (language §14).
- **FR-27.4** `Rc(T)` and `Arc(T)` give shared ownership with explicit `clone`; they are not `Copy`, and borrowing through them (`get`) gives only a `ref` tied to the handle (spec/memory.md §2, Q127). `Arena` gives region allocation (FR-12.2); allocating a type that needs a drop in an arena is E320.
- **FR-27.5** `void` as a type argument means an empty payload: `Result(void, E)` has the value `Ok()`. Other uses of `void` as a value type are E319 (spec/errors.md §2, Q126).
- **FR-27.6** `ErrObj` (std/errobj, Q169) is an owned error value with a `String` message and an optional owned cause; it holds no `gc` handle (spec/errors.md §3, Q126, Q129).
- **FR-27.7** Shared mutation without threads uses `Cell(T)` (copy in and out, no borrows) or `RefCell(T)` (borrow guards checked at run time, trapping on conflict, with `try_borrow` variants returning `Result`); neither is `Sync` (spec/memory.md §2b, Q130).
- **FR-27.8** `setjmp`/`longjmp` are reachable only through `std/setjmp`, only in `unsafe` code and only in the positions C99 7.13.1.1 allows; misuse, or owner locals or `defer` in a function that calls `setjmp`, is E407 (spec/errors.md §5, Q131).

Acceptance:
- **AC-27.1** `const v = parse(s)?;` in a function returning `Result(i32, E)` returns the error from `parse` and drops the function's owners.
- **AC-27.2** `const p = load() or 8080;` yields `8080` when `load` returns an error.
- **AC-27.3** `?` on a `Result(T, IoErr)` in a function returning `Result(U, AppErr)` compiles when `ErrFrom(AppErr, IoErr)` is satisfied and is rejected with E505 otherwise.
- **AC-27.4** Two overlapping `borrow_mut` calls on one `RefCell` trap at run time; `try_borrow_mut` on the second returns `Err`.

### REQ-28: Modules and separate compilation

- **FR-28.1** Each `.sc` file is a module and a unit. `include(file)` imports its `pub` items unqualified, and `use name = include(file)` imports them under a qualifier. Nothing is pasted, and private items stay private (language §2.1, Q98).
- **FR-28.2** A unit compiles once to one C file and an interface file, which records `pub` signatures, the checked bodies of `pub` generics and pure functions, satisfaction tuples, laws and the source hash. An import reads only interfaces; a stale interface is never used (spec/modules-and-tooling.md §5, Q102).
- **FR-28.3** Import cycles are an error (E202). Repeated imports of one module are loaded once.
- **FR-28.4** The link step checks coherence (FR-22.9), unique C names, law body hashes, the prelude laws hash and the whole-program gate before an executable is produced.

Acceptance:
- **AC-28.1** Two files that import each other are rejected with E202, naming the cycle.
- **AC-28.2** Changing a `pub` signature in an imported module and rebuilding recompiles the importer; an interface whose source hash does not match is not used.

### REQ-29: Unsafe-free soundness of the safe subset

The safe subset has no undefined behaviour (FR-9.10). The following rules exist to keep it so and must each have a test:

- **FR-29.1** Zero initialisation is allowed only for `Zeroable` types (FR-12.7).
- **FR-29.2** Mutable globals are accessed only in `unsafe` (FR-9.10).
- **FR-29.3** `gc` values never hold owners and every `gc`-carrying allocation is traced (FR-12.3).
- **FR-29.4** `str` and slices carry lifetimes (FR-15.4, FR-23.3).
- **FR-29.5** `Send` and `Sync` are structural (FR-26.2).
- **FR-29.6** `unsafe` is hygienic across macro splices (FR-18.11).
- **FR-29.7** A `requires` check is removed only when statically discharged, and facts are invalidated by every overlapping exclusive loan, not by syntax (rules.md C.3a).

Acceptance:
- **AC-29.1** Each rule FR-29.1 to FR-29.7 has a rejecting test and an accepting test in the conformance suite.

### REQ-30: Dynamic mode

- **FR-30.1** A file whose first item is `pragma(dynamic);` is in dynamic mode: omitted types default to `Dyn`, and `list[...]`, `map{...}`, dynamic operators and method calls on `Dyn` are available (spec/dyn.md §3, Q101). Static and dynamic files mix freely; a `pub` function of a dynamic file has full types.
- **FR-30.2** `Dyn` is an ordinary library type usable in static code with explicit conversions (spec/dyn.md §2).
- **FR-30.3** A dynamic file needs libsafec and the collector (rule 5).
- **FR-30.4** Dynamic files and the embedding host API are the one place with run-time type information and lookup by name; the build report lists the dynamic units (spec/dyn.md §5, Q128).

Acceptance:
- **AC-30.1** A dynamic file that adds a `Dyn` integer to a `Dyn` string traps at run time with a diagnostic naming both tags.
- **AC-30.2** `pragma(dynamic);` anywhere but the first item is rejected with E205.

### REQ-31: Laws, contracts and proofs

- **FR-31.1** Requirements may carry laws; functions may carry `requires` and `ensures` contracts; laws and contracts are discharged by a stated mode (FR-22.7). The rules are in spec/rules.md.
- **FR-31.2** Contract expressions are pure (E513; Q89).
- **FR-31.3** A law that unfolds a recursive function or a loop needs that function or loop to terminate: structural recursion, a verified `decreases` measure on an unsigned value, or a recorded termination assumption (rules.md C.4, Q90, Q91).
- **FR-31.4** `safec --judge` re-checks every `by proof` law, every borrow certificate and every statically discharged `requires` with an independent checker (rules.md D.3, Q96).
- **FR-31.5** The gate `--require=LEVEL` fails the build when any obligation is below LEVEL; the default is `tested`.

Acceptance:
- **AC-31.1** A `by proof` law whose proof does not check fails the build with E500.
- **AC-31.2** A contract that calls an impure function is rejected with E513.

## 2. Open questions

None. (Q17 is resolved by language.md Q175, see Appendix A.)

Resolved questions are listed in Appendix A.

## 3. Traceability

| Requirement | Specification | Acceptance |
|---|---|---|
| REQ-1 | language.md 2.2, 3 | AC-1.1 to AC-1.5 |
| REQ-2 | language.md 4.2; borrow-checker.md 10.1, 10.4 | AC-2.1 to AC-2.4 |
| REQ-3 | borrow-checker.md 10.1 | AC-3.1 |
| REQ-4 | borrow-checker.md 10.4 | AC-4.1 |
| REQ-5 | borrow-checker.md 10.4; language.md 7.5 | AC-5.1, AC-5.2 |
| REQ-6 | borrow-checker.md 10.5, 10.6 | AC-6.1, AC-6.2 |
| REQ-7 | language.md 9.2, 9.8, 13.1; borrow-checker.md 10.2 | AC-7.1, AC-7.2 |
| REQ-8 | borrow-checker.md 10.3, 10.7; language.md 9.8; control-flow.md 1 | AC-8.1 to AC-8.3 |
| REQ-9 | language.md 6.4, 12, 14 | AC-9.1, AC-9.2 |
| REQ-10 | language.md 9.3; borrow-checker.md 10.6 | AC-10.1 to AC-10.3 |
| REQ-11 | language.md 4.2, 7.2, 7.3 | AC-11.1 to AC-11.3, AC-11.x to AC-11.z |
| REQ-12 | language.md 6.1, 11; memory.md 1 | AC-12.1 to AC-12.8 |
| REQ-13 | language.md 4.6, 7.6, 9.5, 9.6 | AC-13.1 to AC-13.3 |
| REQ-14 | language.md 8.4; control-flow.md 2 | AC-14.1 to AC-14.3 |
| REQ-15 | language.md 4.4; memory.md 4 | AC-15.1 to AC-15.3 |
| REQ-16 | language.md 4.5, 7.1, 11.6; memory.md 2a | AC-16.1, AC-16.2 |
| REQ-17 | language.md 4.5, 7.1, 11.6; memory.md 2a | AC-17.1, AC-17.2 |
| REQ-18 | language.md 1.5, 3.1 to 3.5 | AC-18.1 to AC-18.5 |
| REQ-19 | language.md 3.5 | AC-19.1, AC-19.2 |
| REQ-20 | language.md 4.2, 4.8, 9.9 | AC-20.1 to AC-20.3 |
| REQ-21 | language.md 3.2, 15; modules-and-tooling.md 3 | AC-21.1 to AC-21.4 |
| REQ-22 | language.md 9.8, 9.9; generics.md; type-inference.md; rules.md H | AC-22.1 to AC-22.5 |
| REQ-23 | language.md 4.3, 7.1 | AC-23.1 to AC-23.5 |
| REQ-24 | language.md 2.3, 4.2, 4.3, 4.8, 7.1, 7.2, 8.4, 8.5, 12.1, 13.1, 13.3 | AC-24.1 to AC-24.3 |
| REQ-25 | language.md 4.1, 4.8, 7.1, 7.5 | AC-25.1, AC-25.2 |
| REQ-26 | concurrency.md 1 to 7 | AC-26.1 to AC-26.4 |
| REQ-27 | language.md 4.3c, 14; errors.md 1 to 5; memory.md 1, 2, 2b, 4a | AC-27.1 to AC-27.4 |
| REQ-28 | language.md 2.1, 3.3; modules-and-tooling.md 1, 5 | AC-28.1, AC-28.2 |
| REQ-29 | language.md 4.4, 6.1, 6.4, 11.4, 12; concurrency.md 3; rules.md C.3a | AC-29.1 |
| REQ-30 | dyn.md; language.md 0.3 | AC-30.1, AC-30.2 |
| REQ-31 | rules.md; language.md 9.9, 15.3 | AC-31.1, AC-31.2 |

## Appendix A. Resolved questions (history)

Each entry records the question as it was asked and the resolution at the time. Later decisions in spec/language.md Annex A take precedence; where an entry is superseded, the superseding decision is named.

- **Q10 resolved:** capture is implicit, and an explicit capture list is also allowed (`(a: i32) use [x, &y] => ...`, language §7.6, Q107).
- **Q11 resolved, then superseded:** closure environment storage was first left as an implementation detail; it is now explicit (FR-13.5, language §9.5).
- **Q12 resolved, then superseded:** `match` replaces `switch`. The rule that every `match` needs a `default` arm was replaced by FR-14.5.
- **Q13 resolved:** fixed-width type names `i32`, `u8`, and so on replace C's `int` and `char`. They lower to the C99 `<stdint.h>` types.
- **Q14 resolved:** a `str` is a sequence of bytes; UTF-8 decoding is explicit (FR-15.5).
- **Q15 resolved:** growable arrays and hashtables are the library types `Vec(T)` and `Map(K, V)` (REQ-16, REQ-17).
- **Q16 resolved:** "object" is the typed hashtable `Map(K, V)`; dynamic objects are `Dyn` maps (FR-17.1).
- **Q17 resolved (language.md Q175):** hashtable iteration is insertion order (FR-17.5); the hash function is a streaming `Hasher` with a per-process seed (`spec/lib/hash.md`).
- **Q18 resolved:** named functions may be declared either as `const main = () -> void => { ... };` or as `fn main() -> void { ... }`. Closure literals use `=>` only. Bindings use `const` and `var` (Q31). FFI uses distinct C-ABI integer types (`c_int`, `c_long`, …) and `usize`/`isize` (Q66, Q69).
- **Q19 resolved and frozen (user approval, 2026-12-05):** the primitive types are `i8 i16 i32 i64`, `u8 u16 u32 u64` (wrapping), `f32` and `f64` (IEEE-754), `bool`, `char` (Q117), `usize` and `isize` (Q69), `str(a)` (Q56), and the distinct C-ABI integer types `c_*` (Q66). An unsuffixed float literal with no typing context is `f64`; context or an annotation makes it `f32` (spec/language.md §5). This supersedes the earlier frozen `f32` default. Further changes need the user's approval.
- **Q20 resolved:** compile-time calls drop `@` (`include(...)`, `error("msg")`, `file()`, `line()`, `pragma(...)`). `when` and `quote` are special forms (Q110). `embed("file")` was mentioned in this resolution; it is not a core builtin: it is provided by `std/meta` as `meta.embed`/`meta.embed_str`, specified in `spec/lib/meta.md` §5.4, with its build rules in `spec/modules-and-tooling.md` §5 (Q145, amends Q20).
- **Q31 resolved:** bindings use Zig's keywords: `const` for an immutable binding and `var` for a mutable one. `let` and `let mut` are removed.
- **Q4 resolved:** macros are typed compile-time functions that return quotes (research-docs/metaprogramming-survey.md, option C). String definitions such as `@define("name", "expr")` are rejected.
- **Clash resolved:** the borrow constructors are `ref` and `mut`, so there is no keyword clash (FR-20.6).
- **Conflict with G12 resolved:** REQ-13 (closures) supersedes G12 (nested functions that do not capture).

### Earlier questions Q1 to Q9

- **Q1** Should `include` accept only string literals, or also computed strings evaluated at compile time? **Resolution: computed strings are allowed, evaluated at compile time.**
- **Q2** What is the rule for finding files named in `include`? **Resolved:** the quoted and bare search orders are stated once, in spec/language.md §3.3 (Annex A Q2, which absorbs the former Q39 and Q47). The usual SafeC extension is `.sc`.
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
- **Q7** Does `buffer_read` return a reference that holds the borrow, or does the borrow end when the call returns? **Resolution: option (c) for pointers only. A function that returns a pointer must state, in its signature, which input the result borrows from. A function that returns a non-pointer value holds no borrow.** Applied in REQ-10: pointer-returning functions require a lifetime annotation naming their source (`ref(a, T)` with `a: lifetime`). Refined by Q76: a single-source result may elide the name (Rust-style elision), and `own`, `ptr` and `gc` results need none.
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
