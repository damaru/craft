# Review of the SafeC Specification (`spec/*.md`)

Date: 2026-12-04
Reviewer: opus
Scope: every top-level file in `spec/`: `language.md`, `borrow-checker.md`, `rules.md`, `requirements.md`, `type-inference.md`, `generics.md`, `control-flow.md`, `errors.md`, `memory.md`, `concurrency.md`, `dyn.md`, `modules-and-tooling.md`, `proofs.md`, `todo.md`, `review-neon.md`. I also checked the examples in `spec/examples/` (`cat.sc`, `map.sc`, `json_rpc.sc`, `print.sc`) against the rules, because they are the only executable-looking evidence of what the rules mean. I did not review `spec/proposals/`, except where `review-neon.md` says a proposal was applied.

Section references such as §4.3 are to `language.md` unless another file is named. "BC" means `borrow-checker.md`, "R" means `rules.md`, and "REQ/FR/AC" are items in `requirements.md`.

---

## 0. Executive summary

SafeC has a clear goal: C syntax and C99 output, Rust-style ownership, metaprogramming without a preprocessor, and a built-in proof checker with an independent `judge`. Several parts are worked out with real care, especially the proof core in `rules.md` (C.3, C.4, C.6, D.3), the honest status/assumption reporting, and the borrow conflict matrix.

The spec is not yet internally consistent, and some of its central safety claims do not hold. The main problems:

1. **The safe subset is not sound as written.** I found at least ten independent ways for safe code to reach undefined behaviour or a silently violated contract. Examples: zero-initialisation produces null `ref`/`mut`/function values (§1.1). Safe code can mutate `var` globals while they are aliased and across threads (§1.2). A `dyn_ref` allows `mut` methods through a shared borrow (§1.3). Boehm GC does not scan `own`/arena memory (§1.4). `str` has no lifetime (§1.5). C.3a fact invalidation only looks at syntax, so it can remove `requires` checks that are still needed (§1.6). `Sync` is granted to every `Copy` type, including `ptr`, `gc` and `Dyn` (§1.7). Spliced macro arguments run inside the macro's `unsafe` block (§1.8).
2. **The C99 promise (design rule 5) is broken by the companion documents.** Concurrency lowers to C11 `<threads.h>`/pthreads/`<stdatomic.h>`. Layout pragmas lower to C11 `_Alignas` and compiler attributes. FFI prototypes are generated from SafeC types that do not match the real C signatures, and the `argv` slice lowering reads `char**` through `uint8_t**`. "Strictly conforming" is also the wrong target for a language whose canonical example calls POSIX `read`/`write`.
3. **The companion documents marked "normative draft, synchronized" were never merged back.** `language.md` still says many things are TBD, reserved, or have "no meaning" even though `generics.md`, `control-flow.md`, `memory.md`, `modules-and-tooling.md`, and `errors.md` define them. `requirements.md` contradicts the language in at least 15 places, including one decision it calls "frozen". The diagnostic code ranges differ between `language.md` §15.2 and `modules-and-tooling.md` §3.
4. **Library RAII has no destructor mechanism.** `Rc`, `Arc`, `MutexGuard`, `Arena`, `Vec`, `Map`, and `dyn_own` all depend on "dropped at scope exit", but the language only knows how to drop `own(T)`, recursively. There is no `Drop` requirement.
5. **Lifetimes are only half specified.** There is no outlives relation, no variance, no rule for checking a body against the lifetimes in its signature, and no rule for storing a borrow through a `mut` parameter. `language.md` §4.8 also says there is no subtyping. The interprocedural half of the borrow checker is missing.
6. **There are three generic mechanisms and two module/visibility models.** `fn @` with `T: type`, `quote(...) {{ }}` templates, and monomorphised generics (`generics.md`) overlap. `include` = "part of my translation unit" conflicts with `use io = include(...)` = "a module with `pub` items". The coherence and same-unit rules (R H.3, §6.7) depend on the module model and are undefined until it is chosen.
7. **The grammar has real ambiguities.** Struct literals inside `if`/`while`/`match` conditions are ambiguous, `^a as ^[]T` and `^a[5..8]` parse wrongly under the stated precedence, capture lists collide with array types, tuples collide with function types and closure parameters, and `&&`/`||` precedence disagrees between §7.1 and Annex C.

Recommended order of work (detail in §10): (a) fix the soundness holes; (b) choose one module/unit model and one generics model; (c) merge the companion specs into `language.md` and retire the stale text; (d) write the interprocedural lifetime rules; (e) fix the lowering/FFI story; (f) write the full grammar.

---

## 1. Critical: soundness holes in safe code

Each item below lets a program with no `unsafe` block reach C undefined behaviour, or lets the compiler silently drop a check it promised.

### 1.1 Zero-initialisation creates null borrows, null functions, and null `own`
- §6.1: "`var x: T;` is zero of `T`". §4.3a: omitted struct-literal fields are zero. §4.3: omitted array-literal elements are zero. The only exception is types containing `own(T)` (Q38, Q44).
- So `var r: ref(i32);`, `var f: (i32) -> i32;`, a struct with an omitted `ref(a, T)` field (now legal per `generics.md` §2), a `dyn_ref`, a `gc(T)`, a stack closure `&((A) -> R)`, or a payload enum whose variant 0 holds a borrow all become null. `*r`, `f(1)`, `r.x` are then null dereferences in safe code. §14.2 says that is a compile error outside `unsafe`.
- `alloc_own(T)` (§11.2) uses `calloc` and zero-initialises **every** field, including `own(U)` fields. That directly contradicts Q38/Q44, which require `own` fields to be given. `map.sc` relies on this (`alloc_own(Map)` with an `own(Slot)` field). `Arena.alloc_slice` (`memory.md` §1) zero-initialises too.
- **Fix:** define a `Zeroable(T)` (or `Default`) property and satisfy it in the compiler only for types whose all-zero bit pattern is valid: integers, floats, `bool`, `char`, plain enums whose variant 0 exists, `ptr`, slices, `str`, and aggregates of those. Then require an initializer for every other type, and make `alloc_own(T)` (the type form) legal only for `Zeroable(T)`.

### 1.2 `var` globals are an aliasing and data-race hole
- §6.4 allows top-level `var` with no restriction on safe access. BC §10.9 covers only literals and `const` data. The borrow checker is per function (BC §10.12), so it cannot see that `g` is under a live `^g` loan in a caller while a callee writes `g`.
- `concurrency.md` lets `start`/`spawn` tasks call any function, so two tasks can write the same global. §14.2's claim "data race: prevented statically in safe code" is false.
- R C.3a already excludes `var` globals from facts, which shows the authors know globals are not stable. The borrow checker has no matching rule.
- **Fix (as Rust does):** reading or writing a mutable global, or borrowing it, requires `unsafe`. Safe globals hold only `Sync` types with interior mutability (`Atomic`, `Mutex`).

### 1.3 `dyn_ref` allows mutation through a shared borrow
- `generics.md` §5: `dyn_ref(a, R)` is a *shared* fat pointer with `const void *data`, yet "object safety" allows any operation with `self: mut(T)`. Calling a `mut` method through a `dyn_ref` breaks exclusivity and also casts away C `const`.
- **Fix:** add `dyn_mut(a, R)`. Allow only `self: ref(T)` operations on `dyn_ref`, and `ref`/`mut` operations on `dyn_mut`.

### 1.4 `gc(T)` handles stored outside the GC heap are invisible to Boehm
- §11.4 binds `gc(T)` to Boehm–Demers–Weiser. Boehm scans its own heap, stacks, and static data. It does **not** scan memory from `calloc` (`alloc_own`), arena buffers, or (by default) thread stacks created outside `GC_pthread_create`.
- A safe program can do `var o: own(Node) = alloc_own(Node{ child: some_gc })` and drop every other reference. The collector then frees `some_gc` while `o.child` still points at it: use-after-free in safe code. FR-12.5 says "collector-specific root finding stays inside the collector library", but the generated code has to tell the collector about these roots.
- Further gaps: a `gc(T)` whose `T` contains `own(U)` has no finalisation rule (leak, or a drop at an unknown time?). `own → gc` conversion has no syntax. `Send`/`Sync` for `gc` are undefined in threaded mode ("non-thread-safe `gc(T)`").
- **Fix:** forbid `gc(T)` (and any `Dyn`) inside `own`/arena allocations unless the allocation comes from `GC_MALLOC_UNCOLLECTABLE`-style roots, *or* lower every `alloc_own` of a type that contains `gc` through the collector's allocator. State the finaliser rule.

### 1.5 `str` has no lifetime
- §4.4: `str` is a pointer and length with no lifetime parameter. Literals are static, but `s[lo..hi]`, `utf8`, `Dyn.as_str()` (`dyn.md`), `json_rpc.sc`, FR-15.4 ("storage from a named allocation mechanism"), and `ErrObj` messages all create `str` values that point into non-static memory. Nothing stops such a `str` from outliving its buffer. `Dyn` is `Copy`, has a `Str` variant, and has no lifetime either.
- **Fix:** either `str` is always `'static` (literals only) and borrowed text is `[]u8` or `str(a)`, or give it a lifetime: `str(a)`, with `str` meaning `str(static)` only for literals.

### 1.6 C.3a facts are invalidated by syntax, not by aliasing
- R C.3a drops a fact on `v` only on "assignment to `v`" or "a call with a `mut`/`^` argument containing `v`". The following writes do not mention `v` and leave the fact standing:
  - `m = ^v; *m = 0;`, a write through a previously formed borrow;
  - a stack closure `^((…) -> …)` that captured `^v` and is then called;
  - a spawned task holding `mut(s, v)`;
  - `swap(m, …)` through a borrow variable.
- The fact then discharges a callee's `requires` statically, so no run-time check is emitted and the contract is violated without warning. D.3 says C.3a is trusted and `judge` does not re-check it, so this is a TCB bug, not just a precision issue.
- **Fix:** use the borrow checker's loan facts. Drop every fact that mentions `v` when a `Mut` loan overlapping `v` is *created*, not only when `v` is written by name. Also require `requires`/`ensures` expressions to be C.5-pure (§4.3 below).

### 1.7 `Sync` for "Copy value types" is wrong
- `concurrency.md` §3 satisfies `Sync(T)` for "Copy value types". `ptr(T)`, `gc(T)`, and `Dyn` are `Copy`. `Dyn`'s `List`/`Map` mutate through interior-mutability cells (`dyn.md` §2.2), so two threads sharing `ref(s, Dyn)` race. The same document excludes `ptr` and non-thread-safe `gc` from `Send`, which is inconsistent: `&T: Send ⇔ T: Sync`.
- The spec also leaves out `Send`/`Sync` for `ref`, `mut`, closures, `Task`, `Rc` (said to be neither, fine), and interior-mutability cells.
- **Fix:** make `Send`/`Sync` structural auto-properties with explicit negative cases (`ptr`, `gc`, cells, `Rc`). Remove the "Copy ⇒ Sync" rule.

### 1.8 Macro splices inherit the macro's `unsafe`
- `print.sc` expands `print(x)` to `unsafe { print_i32($x); }`. Whatever expression the caller passes, `print(*some_raw_ptr)` for example, is now checked as unsafe code, even though the call site has no `unsafe` marker. This defeats FR-9.3 ("the unsafe boundary is never inferred").
- **Fix:** unsafety is hygienic. Tokens spliced with `$` keep the safety context of their *origin* (the call site). Rust's `macro_rules!` has exactly this hazard, and Clippy lints for it (`macro_metavars_in_unsafe`). SafeC can avoid it by design. Write the rule in §3.5 and §12.

### 1.9 Disabling bounds checks contradicts §0.2/§14.1
- `--f-disable-boundscheck` makes out-of-bounds access in safe code undefined, while §0.2/§14.1 say UB "can occur only inside `unsafe`". Either reword §14.1 ("…or under `--f-disable-boundscheck`") or make the flag per-block (`unsafe`-scoped unchecked indexing).

### 1.10 Smaller soundness gaps
- **Stack overflow** is not listed in §14.2. Unbounded recursion in safe code is C UB (in practice a crash, with no guarantee).
- **`argv` slice** (§2.3): building `slice(_, ptr u8)` from `char **argv` reads `char*` objects through a `uint8_t*` lvalue. Under strict aliasing this is not allowed (the pointee types differ, and the "character type" exemption applies to the accessed *object* type, which is `char*`, not `char`). Either copy into a `ptr u8` array or make the element type `ptr(c_char)`.
- **Invalid values from C or `unsafe`.** A `bool` that is not 0/1, an out-of-range enum tag, or a `char` surrogate from FFI or `reinterpret` crosses back into safe code with no check. §14.2 should state that producing one is UB inside `unsafe`.
- **`setjmp`/`longjmp`** (`errors.md` §5): C99 7.13.2.1 makes non-`volatile` locals modified between `setjmp` and `longjmp` indeterminate. The lowering emits no `volatile`. Also `cinclude(<setjmp.h>)` is not a valid form (§3.3 allows bare or quoted only), and `setjmp` may be a macro, which `cinclude` skips.
- **Union writes** (`generics.md` §3): "writing a field is safe for Copy types". A union field of type `ref(a, T)` is `Copy`, so safe code can store a borrow whose lifetime the checker then loses track of. Forbid borrows in unions, or track them.

---

## 2. Critical: design rule 5 (C99 output) and FFI

| # | Problem | Where | Suggested resolution |
|---|---|---|---|
| 2.1 | "Strictly conforming C99" (DR5) is not possible for a program that calls `read`, `write`, `open`, POSIX threads, or any FFI. §0.3 already says "conforming". | requirements DR5 vs §0.3 | Say: "conforming C99 for core SafeC; programs that use FFI are as portable as the C they call." |
| 2.2 | Concurrency lowers to C11 `<threads.h>`, `pthreads`, `<stdatomic.h>`. DR5 says "no … thread support". | `concurrency.md` §1, §5 | Move threads into a libsafec platform layer, state that `scope` makes a program non-core, or change DR5 to C11 (and update §0.3). |
| 2.3 | `pragma(packed)` / `align(N)` lower to C11 `_Alignas` and compiler attributes. | `memory.md` §3 | Mark as extensions outside DR5, or emulate alignment with unions/padding in C99. |
| 2.4 | FFI prototypes are generated from SafeC signatures: `unsafe fn write(fd: i32, buf: ptr u8, n: u64) -> i64` produces `int64_t write(int32_t, uint8_t*, uint64_t)`. The real function is `ssize_t write(int, const void*, size_t)`. That is an incompatible declaration (C99 6.2.7 / 6.5.2.2 UB), and on ILP32 it breaks the ABI (`size_t` is 32 bits). `cat.sc`'s `open(path: ptr u8, …)` against `const char*` has the same problem. | §13.3, `cat.sc` | Require `c_*` aliases (made distinct, see 2.6) in foreign signatures, or emit the prototype as `void*`/`char*` exactly as the C header has it. Ideally, `cinclude` the real header and emit `#include` in the output. |
| 2.5 | "The prototype is the only declaration of that name in the output" conflicts with "the output includes the C standard header that declares that name". A user-written `unsafe fn printf(fmt: ptr u8, ...)` together with `#include <stdio.h>` produces conflicting prototypes (`uint8_t*` vs `const char*`), which is a hard C compile error. The "insert a cast where the parameter's C type differs" rule assumes the compiler knows the C type, but it only has the SafeC signature. | §13.3 | Pick one: (a) the compiler never emits its own prototype for a name it gets from a header, and checks the SafeC signature against the header via `cinclude`; or (b) never include headers and require exact `c_*` types. |
| 2.6 | `c_int`, `c_long`, … are *non-distinct* aliases, so `i64` and `c_long` are interchangeable on LP64 and not on LLP64/ILP32. A program that type-checks on Linux fails to compile on Windows. | §13.2 | Make the `c_*` names distinct types with explicit `as` conversions. |
| 2.7 | `cinclude` emits its own C struct definitions for structs passed by value ("the compiler emits its C struct definition before the foreign prototype") and says "the output includes no POSIX header". Re-declaring `struct stat`, `struct timespec`, … by hand is ABI-fragile, and invalid C if the real header is also included. | §3.3, §13.3 | `cinclude` headers should be `#include`d in the output. Generated definitions are only for SafeC-declared structs. |
| 2.8 | Object-like macros (`O_RDONLY`, `EOF`, `SEEK_SET`, `errno`, `stdin`) are the most common thing C headers export. Their mapping by `cinclude` is not specified. `cat.sc` hard-codes `0` for `O_RDONLY` and notes "errno needs a C API the language does not yet expose". | §3.3 | Specify: integer-constant macros become `const`. Everything else needs a libsafec wrapper. |
| 2.9 | `[0]T` lowers to a 1-byte struct, so a struct that contains `[0]T` is bigger than "no storage" says, and its layout differs from the C flexible-array idiom. | §4.3 | State that `[0]T` takes 1 byte in C layout, or forbid it as a struct field in C-ABI structs. |
| 2.10 | Slice length is `uint64_t` and `.len` is `u64`, but on 32-bit targets index conversion is to `size_t` and C APIs take `size_t`. There is no `usize`. | §4.3, §13.1 | Add `usize`/`isize` (or `c_size` as a distinct type) and use it for lengths. Otherwise every FFI call needs `as`. |
| 2.11 | C name mangling: methods become `TypeName_method`, so `Foo_bar.baz` and `Foo.bar_baz` both become `Foo_bar_baz`. SafeC identifiers may be C keywords or reserved names (`int`, `register`, `restrict`, `inline`, `_Bool`, names starting with `__`), and private items may shadow libc names (`free`, `read`, `index`). All of these produce invalid or misbehaving C. | §6.6 | Specify a reversible mangling scheme (length-prefixed, à la Itanium, or `sc_` prefix + escaping) and a reserved-word escape. |
| 2.12 | Monomorphised generics (`generics.md` §1) instantiated in two translation units produce two external definitions. C99 has no COMDAT/weak/`inline` dedup that works the same way everywhere. | generics.md | Instantiations get internal linkage (`static`) per TU, or are owned by the type's unit. State which. |
| 2.13 | Float semantics: C99 allows `FLT_EVAL_METHOD != 0` (x87 excess precision), and contraction (FMA) is allowed unless `#pragma STDC FP_CONTRACT OFF`. "IEEE 754" in §4.1 does not by itself pin these down, and laws are tested with the interpreter's semantics. | §4.1 | Emit `FP_CONTRACT OFF`, require `FLT_EVAL_METHOD == 0` (or document the behaviour). |

---

## 3. Major: missing semantics

### 3.1 No destructor (`Drop`) mechanism
`memory.md` (`Rc`, `Arc`, `Arena`), `concurrency.md` (`MutexGuard`, `ReadGuard`, `WriteGuard`, `Task`), `generics.md` (`dyn_own` vtable `drop`), `std/vec`, and `std/map` all depend on running library code at scope exit. The language (BC §10.3, Q41) drops only `own(T)` and the aggregates that contain it, by freeing memory. There is no user-definable destructor, so none of these types can be written in SafeC as the spec describes. This is the largest hole in the library story. **Fix:** a prelude requirement `Drop(T) { fn drop(self: mut(T)); }`, satisfiable in the type's unit, with types that satisfy it treated as owners (move-only, dropped in BC §10.3 order). Also state its interaction with `Copy` (mutually exclusive), arenas (`reset` runs no drops, so arena `T` must not need `Drop`), and `gc` (finalisers).

### 3.2 Interprocedural lifetimes
- §4.8 and R G.5.2: "There is no subtyping". BC gives no **outlives relation** (`a: b`), no **variance** (`ref(a, T)` covariant in `a` and `T`; `mut(a, T)` invariant in `T`), and no rule that checks a function body against its signature (returning `ref(b, …)` where `ref(a, …)` is declared). BC §10.12 propagates origins only through "a call returning a borrow tied to parameter p". Storing a borrow into a structure reached through a `mut` parameter (`v.push(&x)`, `it.data = &buf`) is not covered, and that is how a borrow escapes.
- Without these rules, passing a `ref` with a long lifetime where a shorter one is expected is a type error, or it is unsound, depending on how the implementation guesses.
- E010 (§9.3) requires every function returning "a pointer or borrow" to name its source lifetime. Taken literally, that includes `own(T)` results (`make_chunk() -> own(Chunk)` in `cat.sc`), which is nonsense. There is also no elision rule, even though §4.2 and FR-20.4 say a lifetime "may be omitted where inference decides it" and FR-10.1 says "nothing is inferred for pointer results". Call sites omit the lifetime argument (`filled(&chunk, n)` in `cat.sc` for `filled(a: lifetime, chunk, n)`), and no section says lifetime parameters are implicit at calls.
- **Fix:** write BC §10.6 properly. Lifetimes are implicit compile-time parameters inferred at calls. There are outlives constraints, variance per constructor, a subsumption rule for regions (lifetime subtyping is the one subtyping the language has), a body-vs-signature check, and Rust-style elision (one input borrow, or `self`). Exempt `own`/`ptr`/`gc` results from E010.

### 3.3 Copy-ability of borrows, slices, `str`, and function values
`language.md` §9.8 and R G.4.0 list the `Copy` types as primitives, `ptr`, `gc`, and aggregates of those. `ref(a, T)`, `[]T`, `str`, `char` (probably included as a primitive), and function pointers are not on the list. Yet BC §10.12 propagates `r2 = r1`, and `generics.md` §2 says structs with `ref` fields are `Copy`. If `ref` is not `Copy`, `f(r); g(r);` is a use-after-move. State the full list: `ref`, `slice`, `str`, and capture-free function values are `Copy`; `mut`, `slice_mut`, and closures are not. Also state that passing a `mut` variable moves it unless it is explicitly reborrowed with `^m` (or adopt implicit reborrow at call sites).

### 3.4 Owned values in aggregates cannot be taken out
Moving out of fields, `a[i]`, or `*p` is E002, and the only way out is `swap`, which needs a *second valid owned value*. With no `Option(own(T))` in the prelude (it appears only as an example in `generics.md` and is used unqualified in `errors.md`/`concurrency.md`), no `take`, and no `replace`, extracting an `own` from a struct means allocating a dummy. `map.sc::grow` does `const old = m.slots;` through a `mut` borrow, which is E002 under Q37. **Fix:** make `Option(T)` and `Result(T, E)` prelude types in `language.md`, and add `replace(dst: mut(T), v: T) -> T` and `take(dst: mut(Option(T))) -> Option(T)`.

### 3.5 `defer` borrows for the whole block
`control-flow.md` §1: "a `defer` block borrows any outer local it references from the `defer` statement until the enclosing block exits". So `defer { close(^f); }` holds an exclusive loan on `f` for the rest of the block, and every later use of `f` (the reason the cleanup was deferred) is E001. **Fix:** check the deferred body as if it were inlined at each exit edge (Zig's model). Loans begin at the exit point.

### 3.6 Indexing in place contexts
§7.1 selects `Index`/`IndexRef`/`IndexMut`/`IndexSet` by syntax. The rule is incomplete:
- `x[i][j] = e`: is the outer `x[i]` a value (`Index`, a copy, so the write is **silently lost**) or a place (`IndexMut`)? The place context must propagate inward through `[ ]`, `.f`, and `*`.
- `m[k] += 1`, `x[k].f += 1`: compound assignment uses which requirement(s)?
- `x[k].field` in value position is listed under `IndexRef`, so `const n = v[i].len;` borrows. That is fine, but say so.
- `Index` requires `has` + `get` (R B.7), so every hashtable read hashes twice.
- `IndexRef`, `IndexMut`, and `IndexSet` are named but never declared as requirements anywhere. Write their signatures (with lifetimes).

### 3.7 Two-phase borrows and evaluation order
`v.push(v.len)` forms `^v` for the receiver and then reads `v.len`, which is E001 under the conflict matrix. Rust needed two-phase borrows for exactly this. §7.5 says arguments are evaluated left to right but does not say when the receiver adjustment happens, or in what order the operands of `a[i()] = f()` and compound assignments are evaluated.

### 3.8 Statically avoidable drop flags
BC §10.7 makes `Owned` + `Moved` at a join a hard error "since SafeC emits no drop flags". The compiler can instead insert a static `drop(x)` on the edge from the branch that did not move `x`. No run-time flag is needed. Rejecting `if c { consume(x); }` costs real ergonomics for no safety benefit. Recommend static drop elaboration with a warning or note, and keep the error only for loops where a flag would really be needed.

### 3.9 Smaller semantic gaps
- **Block values** (§7.7): "both blocks end in a value", but there is no rule for a tail expression without `;` (§1.3 says statements end with `;`). `errors.md`'s `Ok(v) => v,` uses expression arms, which §8.4 does not allow.
- **Variant naming:** §4.3b requires `Shape.Circle(…)`. `errors.md`, `concurrency.md`, and `dyn.md` use bare `Ok`, `Err`, `Some`, `None`. State whether prelude variants are in scope unqualified.
- **Overloading:** `Dyn.from(x)` takes `bool`, `i64`, `f64`, `str`, … The language has no overloading. Either `from` dispatches through a requirement or there are separate names.
- **Closures:** implicit captures do not say whether they capture by borrow or by copy/move for stack closures. The capture list allows `[x, &y]`. What about `^y`?
- **`for` over library containers:** §8.5 iterates only slices, arrays, and `str`. There is no iterator protocol (`utf8.chars` is called an "iterator"), so `for x in vec` or `for (k, v) in map` cannot be written.
- **Conversions:** int→float rounding, `f64→f32`, `char as u32`, `u32 as char` (trap), and enum→int for an enum with more than 256 variants are not all stated. `ptr(T) as ptr(void)` requires `unsafe`, which makes every `malloc`-style FFI call noisy.
- **Out-of-range literals:** `0xFFFF_FFFF` with no context defaults to `i32`. Is it an error or does it wrap? (`type-inference.md` checks range only when unified.)
- **`goto` out of scopes:** §8.6 forbids jumping *into* an owned scope. It does not say that drops and `defer`s run when jumping *out*.
- **Trap semantics:** what does a trap do in core SafeC (`abort()`? a message to stderr? an exit code)? `concurrency.md` §6 says "abort the process by default", but `language.md` never defines a trap.
- **OOM:** `alloc_own` aborts on failure, and there is no fallible allocation. That is unacceptable for embedded/kernel users (design rule 4: "anything possible in C").
- **`alloc_own(T)` vs `alloc_own(expr)`:** types are compile-time values, so `alloc_own(X)` is ambiguous when `X` names a `const` of type `type`. Use two names (`alloc_own(T)` / `box(expr)`) or a kind rule.
- **`free` name:** the builtin `free` takes the C name, so a user cannot write a foreign `free` declaration, and a private SafeC function named `free` collides in C.
- **Dependent array lengths:** §4.3/G.5 allow `N` to be "a value parameter". If that parameter belongs to a runtime function, `[n]T` is a VLA, and arrays lower to fixed-size wrapper structs, so it cannot be lowered. Restrict `N` to compile-time values in runtime code.

---

## 4. Proof system (`rules.md`)

Strengths first: the Bend-style definitional-equality core, the explicit fact model, the "no `proved` with a non-empty assumption set" rule, the prelude law list with a hash, and an independent `judge` with its own evaluator are an unusually honest design. The issues:

1. **Normativity loop.** R's header says parts B–E are "not normative until recorded in language Annex A". `language.md` §9.9 says R "is normative for them". Annex A records some of them by name. Decide which document is authoritative and delete the other sentence. R §A still lists `refl`, `rewrite`, the status words, etc. as "Proposed".
2. **Q-P1 option labels do not match.** G.0 and Annex A say "Q-P1 is option B (dependent types)". In G.1, B is "A plus existentials" and **C** is dependent types. Fix the labels.
3. **C.3a soundness** (see §1.6).
4. **`requires`/`ensures` purity.** B.4 does not require `requires` expressions to be pure. A `requires(log_and_check(x))` runs when the obligation is checked at run time and is skipped when C.3a discharges it statically, so program behaviour depends on the optimiser. Require C.5-purity for contract expressions.
5. **Termination of mutually recursive runtime functions.** C.4's size check is per recursive call of the same function. "A cycle of proof defs … is an error" applies only to proof defs. Runtime `is_even`/`is_odd`, unfolded by a proposition, are not covered by any rule. Use SCCs of the call graph with a lexicographic or measure check, or record `termination of {f, g}` as an assumption.
6. **`judge`'s core language cannot express `while`.** D.3's core has integers, `bool`, enums, arrays, `if`, `match`, range `for`, and calls, but no `var`, assignment, or `while`. §9.7 and C.4 explicitly allow laws to unfold functions containing `while … decreases(e)`. Those laws cannot be exported to `judge`. Either add a loop form with a measure to the core, or say such laws are always `(main checker only)`.
7. **`sample(n)` generator is defined by `experiments/prototype/src/laws.c`.** A normative document cannot depend on a non-normative prototype file. Specify the PRNG (e.g. SplitMix64), the seed, and how values of each type are derived.
8. **`eq` name clash.** `eq(T, a, b)` is the proposition constructor (B.1). `generics.md` §4 names the `Eq(T)` operation `eq(a, b)`. Inside a template constrained by `Eq`, `eq(a, b)` is ambiguous. Rename one (`equals`, or `Eq.eq`).
9. **Ord and floats.** `generics.md` derives `<=`, `>`, `>=` from `lt`. For IEEE floats with NaN, `!(b < a)` is not `a <= b`. If `f32`/`f64` satisfy `Ord`, the laws in B.3 (irreflexive, transitive) are false for NaN, and nothing can test them (floats are outside compile time). Either give floats no `Ord` (use `PartialOrd`), or document NaN.
10. **Coherence + same-unit rule + primitives-only-in-prelude** (H.3, G.4.0) mean a *user-defined* requirement (`Serialize`, `Hash`, `Display`) can never be satisfied for `i32`, `str`, `[]T`, or any library type. Generic code over user requirements cannot be used with built-in types. Rust's orphan rule allows impls in the trait's crate for exactly this reason. Reconsider H.a, or provide a newtype story.
11. **Coherence and the include model** (see §5.1): "the unit that declares the type" is undefined when an included file counts as part of every including unit, and "C1 can be checked when the unit is compiled" is then false.
12. **C.5 forbids `own`**, so no law can talk about an owned container (sortedness of a `Vec`). That is acceptable for the minimum, but say it plainly in §9.9 so users do not expect it.
13. **Editorial:** the refinement log numbers 26 and 27 twice. Item 27 says "type arguments are explicit", which §9.8 and `type-inference.md` contradict. F.2 #7 is listed as "still open" in one place and "settled (generics.md §4)" in another.

---

## 5. Major: model-level inconsistencies

### 5.1 Translation units, `include`, and modules
- §2.1: a translation unit is "one source file together with the declarations brought in by `include`". R B.2: "files brought in by `include` are part of that unit". §6.6: "a `pub` struct declared in an `include`d unit".
- If an included file's *definitions* become part of each includer, then two units that include `lib.sc` both define its `pub` functions, which §2.1 calls a link error. If only declarations come in, then where are bodies compiled, and how do templates or monomorphised generics get their bodies?
- `modules-and-tooling.md` adds "each `.sc` file is a module" with `use io = include(...)` exposing only `pub` items under a qualifier, while plain `include` exposes everything. `json_rpc.sc` calls `io.read_file` after a plain `include`.
- Every rule keyed on "the unit that declares the type" depends on this choice: methods (§6.7), satisfactions (H.3), law placement (B.2), private-field visibility (§6.6), and coherence (H.2).
- **Fix:** pick one model. Recommendation: every file is a module and a compilation unit. `include` imports (no textual or declaration merging). Templates and generics are exported as checked AST in an interface artefact. Coherence is then checkable per module.

### 5.2 Three generic mechanisms
- `fn @f(T: type, …)`: run at compile time, returns tokens, "not monomorphised" (Q21, FR-22.1).
- Templates `quote(T: type, a: T, b: T) {{ … }} where T: Ord`: value parameters evaluated once, checked at definition, spliced per call (§9.8).
- Generic functions and types `fn max(T: type, a: T, b: T) -> T where Ord(T)` and `struct Pair(A: type, B: type)`: monomorphised (`generics.md`).
- Plus HM-inferred private functions with call-site monomorphisation (`type-inference.md` §5).
- The same parameter syntax (`T: type`) means different things depending on whether there is an `@`, a `quote`, or neither. §9.8 still lists generic structs as "TBD (proposed as `fn @Vec(T: type) -> type`)", and `map.sc` uses that obsolete approach. Q21 says "not monomorphised", which `generics.md` contradicts.
- `generics.md` does not say whether a generic function body is checked **at definition** against its `where` clauses (FR-22.2) or at instantiation. `type-inference.md` §5 explicitly defers obligations to instantiation (C++-style errors) for inferred private functions.
- **Fix:** keep `fn @` for syntax macros and monomorphised generics for everything else, checked at definition. Drop templates as a separate concept (they are generic functions marked `inline`). Delete the `fn @Vec` text.

### 5.3 Inference of ownership mode
`type-inference.md` §2 allows private functions to omit parameter types entirely. Under HM, `fn f(x) { … }` then infers whether `x` is `own(T)` (moved), `ref(T)`, or `T`. That is the most meaning-changing choice in the language, and design rule 2 ("where a choice changes … ownership, the source says so") forbids inferring it. Borrow-returning inferred functions would also need E010 annotations that the user cannot write. Restrict inference to non-pointer value types, or require the ownership constructor and infer only `T`.

### 5.4 `--dynamic` changes meaning without changing source
The same text `fn add(a, b) { return a + b; }` is HM-inferred and monomorphised normally, and `Dyn`-typed under `--dynamic` (`dyn.md` §3). A flag that silently changes the semantics of unchanged source should be a per-file pragma (`pragma(dynamic)`) so the file says what it is. Map literals `{ "k": v }` collide with blocks, and list literals `[a, b]` collide with `[N]T` and with capture lists. `json_rpc.sc` uses map literals and implicit boxing (`"retries": n + 1`) in what appears to be a static file.

---

## 6. Grammar and lexical problems

1. **Struct literal in conditions.** `struct_lit = ident "{" …` makes `if x == y { … }`, `while ok { … }`, and `match v { … }` ambiguous. Adopt Rust's rule: no struct literal at the top level of a condition or scrutinee without parentheses.
2. **`&&`/`||` precedence.** §7.1 puts them in one row (left-associative, same level, so `a || b && c` = `(a || b) && c`, which differs from C). Annex C has separate `or_expr`/`and_expr` levels (C's rule). Pick C's rule and fix the table.
3. **Bitwise operators.** `&`, `^`, `|` share one level, above comparison. C programmers expect `a | b & c` = `a | (b & c)`, and here it means `(a | b) & c`. That is a silent semantic change for ported code. Either use C's levels or require parentheses when mixing them (the better choice for a "correctness" language).
4. **`^a as ^[]T` and `^a[5..8]`.** With `as` binding tighter than prefix operators (§7.1: `-x as T` = `-(x as T)`), `^a as ^[]T` parses as `^(a as ^[]T)`, and `^a[5..8]` as `^(a[5..8])` (an exclusive borrow of a temporary slice). §4.3 means something else. Make `^place[range]` and `^place as ^[]T` dedicated forms, or use a function (`a.slice_mut(5..8)`).
5. **Capture list vs array type.** `[x] (i32) -> i32 => body` (closure with capture list) and `[x](i32) -> i32 { … }` (array-of-function literal) share a prefix. Requiring `=>` resolves it only with unbounded lookahead.
6. **Tuples** (`errors.md` §4) vs function types and closure parameters: `(A, B)` (tuple type) vs `(A, B) -> R`. `(a, b)` (tuple expression) vs `(a, b) => …`. `const (q, r) = …` is not in §6.1's grammar.
7. **Types as values.** Types are compile-time values passed as arguments (`max(ptr(i32), …)`, `alloc_own(Chunk)`, `Arena.alloc_slice(T, n)`). In argument position, `&x`, `^x`, `[n]T`, and `*p` are each either a type (sugar) or an expression. State a kind-directed parse rule.
8. **`when` and `quote` are "function calls" followed by blocks** (`when(c) { … } else { … }`, `quote { … }`, `quote(…) {{ … }}`). They are special forms, so list them in the grammar as such. `{{`/`}}` matched "by brace depth" (FR-22.6) is a lexer hack that breaks on `{{` in nested struct literals of a template body.
9. **`pragma(comptime_type_args)`** is "per type constructor" but its syntax does not name the constructor. `pragma(packed)` is said to apply "on a struct declaration", and the attachment syntax is not defined.
10. **`type`** is used as a keyword by `generics.md` (`type Name = T;`) and as a kind (`T: type`), but it is not in §1.4. `scope`, `start`, `spawn`, `or` are reserved. `timeout` and duration suffixes (`5m`, `250ms`) need lexer rules (`5m` is minutes, `5ms` milliseconds; what about `0x5s`?).
11. **Annex C** lacks `place`, character and float literals, `...` in `extern_fn`, `extern "C"` blocks, `for`, `break`. `type = ["const"] prefix_type | …` attaches `const` to only one alternative. Comparisons are non-associative in the grammar and left-associative in the table. Assignment is a statement in Annex C and an operator in §7.1. A full grammar is needed before a parser is written.
12. **`$`** is used for splicing but not defined in §1 lexical structure. §1.5 says `@` is an error anywhere except `fn @`, while `$` has no rule at all.

---

## 7. Cross-document contradictions (drift)

`README.md` says "Its body has no open TBD markers". `todo.md` marks all seven areas "Done". The table below shows the language body has not caught up.

| Topic | `language.md` says | Elsewhere |
|---|---|---|
| `defer`, `use`, `static`, `sizeof` | §1.4: "reserved and have no meaning yet"; Annex B lists them | `defer` defined in §8.8 itself and `control-flow.md`; `use` in `modules-and-tooling.md` |
| `test` | §1.4: a later unit-test form "needs another name" | `modules-and-tooling.md`: `test "name" { … }` |
| Type aliases, C `union` | §6.5: TBD | `generics.md` §3 |
| Generic structs, operators on constrained params | §9.8: TBD | `generics.md` §1, §4 |
| Reference counting | §11.1: TBD | `memory.md` §2 |
| JSON diagnostics | §15.1, Annex B: TBD | `modules-and-tooling.md` §3 (`--json`) |
| Run-time dispatch | §6.7, Annex A H: TBD | `generics.md` §5 `dyn_ref`/`dyn_own` |
| Pattern syntax | §4.3b: "still open (H13, Annex B)" | §8.4 lists them; `control-flow.md` §2 (H13 is not in Annex B) |
| `volatile` | §4.7: "a dedicated form is TBD" | §12.3/§13.1 `volatile_read`/`volatile_write` exist |
| String encoding Q14 | Annex B: open | `memory.md` §4 resolves it |
| Diagnostic ranges | §15.2: E100 types, E200 syntax, E300 compile-time, E400 unsafe | `modules-and-tooling.md` §3: E100 lexical/syntax, E200 names, E300 types, E400 unsafe/FFI |
| `char` | §4.1: "`char` … are not SafeC types", then "`char` is a primitive" | — (contradiction within §4.1; `char` and `str` are also missing from the table) |
| §4.3b example | `match s` lists every variant **and** `default` | §4.3b/§8.4: a redundant `default` is a warning |
| §3.5 note | "`$block(list[i])`" | the code uses `_xs[i]`. Also `0.._xs.len` mixes `i32` and `u64` |
| Entry point | §2.4 repeats an "Entry point" paragraph | — |
| Search order | stated three times in §3.3 and in Q2, Q39, Q47 | R I.5 a fourth time |
| `swap`, `unbox` | §13.1 / `generics.md` §6: builtins | `modules-and-tooling.md`: `std/mem` library items |
| Include cycles | Q45: a repeat include is a no-op | `modules-and-tooling.md`: a cycle is an error |
| `proofs.md` | §9.9 points to `rules.md` | `proofs.md` still says the syntax is undecided and cites §9.8 |
| `type-inference.md` | — | says "`--dynamic` mode is a separate proposal", while `dyn.md` is "normative" |

### 7.1 `requirements.md` is stale throughout
It says "draft 0.2" and contradicts the language in:
- DR5 "strictly conforming" vs §0.3 "conforming".
- Old pointer syntax: REQ-2 `own Buffer *b`, FR-12.1/12.3/12.4 `own T *`, `gc T *`. FR-9.4 `unsafe char *strcmp`. REQ-13 `(i32 a: i32, b: i32)`. FR-24.2 `extern "lib"` vs `extern "C"`.
- FR-11.5 / AC-11.1: pointer arithmetic on borrows "carries the access mode" vs §7.3 (only `ptr` in `unsafe`). FR-11 is also numbered 11.1–11.4, 11.8, 11.5, 11.6.
- FR-12.3 / AC-12.4: `gc` obeys the owner aliasing rules vs §11.4 (`gc` is `Copy` and aliasable).
- FR-13.2 "captured variables are listed explicitly" vs Q10 (implicit). FR-13.5 and Q11 "environment storage is an implementation detail, exempt from FR-12.6" vs §9.5 (explicit, the applied proposal).
- FR-14.5 / AC-14.3 / Q12: `default` in every `match` vs §8.4.
- **Q19 "resolved and frozen: f32 is the default float literal; changes need the user's approval"** vs §5/Q19 in Annex A (f64). If the user approved the change, record the approval. If not, the spec changed a frozen decision.
- FR-16/17 "builtin" growable array and hashtable vs §4.5 "Library". FR-17.4 "iteration order is specified" vs Q17 open.
- FR-21.2 "code scheme TBD" vs §15.2.
- FR-22.1 "no monomorphisation; run-time generics TBD" vs `generics.md`.
- FR-23.5 `slice(_, arr)` as a value-level conversion (a type constructor applied to a value). FR-23.10 / §4.3 "the owner of every slice is an array", which `argv`, `Vec`, arenas, and `str` contradict.
- FR-24.4 auto-deref "through pointers" vs §7.2 (`ptr` only in `unsafe`).
- REQ-10 is titled "C-like lifetime **inference**" and its body says "nothing is inferred". FR-10.1 vs FR-20.4/FR-6.2 on elision.
- FR-1.3 maps `#line` to `file()`/`line()`, but `#line` *sets* the line. Q20 mentions `embed("file")`, which §3.1 lacks.
- There are no REQs for concurrency, errors, generics, `Dyn`, memory, or modules, so the "normative draft" companions trace to nothing. The REQ order (…17, 21, 23, 24, 13…, 18, 19, 20, 22) is hard to navigate.

Recommendation: regenerate `requirements.md` from the current decisions. Keep the history in an appendix, not in the requirements text.

---

## 8. Per-document notes not covered above

### `language.md`
- §2.2 pipeline: step 3 expands `fn @` calls while parsing, but refined syntax arguments (`expr`, checked "when the quote is built"), `eval(e)` (needs types), and template constraint checks "before a call is spliced" (needs satisfaction lookup) all need step 4. Template bodies are "type-checked once where defined", also before step 4. The interleaving has to be described as a fixpoint or demand-driven, not as linear steps.
- §3.2: compile-time values exclude floats (Q46), which also makes `const PI: f32 = 3.14;` (the §6.7 example) unclear. Is a float `const` a compile-time constant? §6.4 says top-level `const` initializers must be compile-time constant expressions.
- §3.4: "the branch not taken is still lexed". Is it parsed? Q5 says `when` may change the parse, which implies no.
- §4.2: `const` is used as a prefix type constructor (`const ptr const i32`), but `const(T)` is not in the constructor table, and its type-level meaning (`ptr(const(i32))`, writes, equality) is undefined.
- §4.2: "a user-defined constructor may not change ownership, access, or lifetimes" has no enforcement rule. AC-20.2 needs one.
- §4.6/§9.5 representation contradiction: §2.4 and §13.3 say `ref`/`mut`/`own` lower to a plain `T *`, while a stack closure `ref(a, (A) -> R)` is a two-word struct and `own((A) -> R)` a three-word struct. And `ref(a, F)` where `F` is a function-pointer type is ambiguous between "borrow of a function-pointer variable" and "stack closure". Give closures their own constructors (`closure(a, (A) -> R)` / `closure_mut` / `own_closure`) or an explicit rule.
- §6.6: private fields + zero-fill of omitted fields lets another unit construct a struct whose private invariants are zero. Forbid struct literals from outside the unit when any field is private.
- §6.7 receiver table: `self: T` with `c: own(T)` is not listed (is it `unbox`?). `gc(T)` for `self: T` is an error even though `gc` is `Copy` and `T` may be `Copy`.
- §7.2: `&p` on `own(T)` means a borrow of the pointee "unless a borrow of `own(T)` itself is explicitly expected". That is type-directed meaning for an operator Q26 calls "not inferred from context". It complicates inference and generic code where `T` is abstract. Also define `&r` for `r: ref(T)` (reborrow, or `ref(ref(T))`?).
- §8.4: `_` (from `control-flow.md`) and `default` are both catch-alls. Keep one, or define the difference.
- §9.2 "the function must free it or move it on every path" is stale. BC §10.3 has automatic drops.
- §11.3 arenas and §11.6 E015: E015 is redundant if growth needs `^container` (it is then E001). Keep one code.
- §15.2: only E0xx and E5xx have numbers. Type and syntax errors, which most users see, have none.
- §16 / Annex A: Annex A is not sorted (Q35 before Q34, Q49 before Q48, …), and several entries repeat each other (Q2/Q39/Q47, OI-21/Q21).

### `borrow-checker.md`
- `Origins(r)` is computed flow-insensitively per variable, so `r = &a; use(r); r = &b; ^a; use(r);` is rejected (a false positive that NLL accepts). State the precision level or make origins per program point.
- A shared reborrow `&m` "freezes `m`: any access is E001". Reads of `*m` through `m` should still be allowed while only shared reborrows are live.
- Tagged-union `match` by value with several `own` payloads and a `_` sub-pattern: the unbound payload is not said to be dropped. Destructuring patterns (`control-flow.md`) move fields "consuming `s`", which is fine for the whole value, but the drop of unbound fields and the guard-before-move order are unspecified.
- §10.10 calls both the arena variable and its lifetime `a`. Use distinct names in examples.
- §10.12: `judge` verifies a certificate built on the *compiler's* CFG, so a CFG-construction bug (a missing edge) is outside what `judge` can catch. Have `judge` rebuild the CFG from the core AST, or list CFG construction in the trusted base explicitly.
- Concurrency trap behaviour: when a `start` child traps in static mode, the process aborts, so the "propagate failure, cancel siblings" text applies only to `Result` errors. Say so.

### `concurrency.md`
- The value and type of a `scope` block whose `start` child failed are not specified ("propagates the failure out of the scope": as what?). `join(t)` returns `Result(T, Err)` with `Err` undefined, and it nests if `T` is itself a `Result`.
- `select(arms...)` is a "library function" with arm syntax (`recv`/`send`/`timeout` arms). A function cannot take arms without closures, so define the form.
- Blocking FFI calls cannot observe cancellation, so `scope timeout(…)` can wait forever. State this.
- `Atomic(bool).fetch_add` is meaningless. Restrict arithmetic operations to integers.

### `errors.md`
- The `load_port` example is ill-typed under the document's own rules: `?` requires identical `E` (there is no `From` conversion), yet it mixes `io`, `json`, and an `Option`-returning `try_as_i64()` in a function returning `u16 or AppErr`. Either add an error-conversion requirement (`Into(E1, E2)`) used by `?`, or fix the example.
- `expr or (e) => { return …; }` borrows closure syntax but gives `return` a non-local meaning (returning from the enclosing function), which contradicts closure semantics. Use a dedicated form (`or |e| { … }` is also closure-like; consider `or else(e) { … }`).
- `Result(void, ClosedErr)`: `void` is not a value type (§4.1). Define a unit type, or allow `void` payloads.
- `defer (e)` "runs only when exited via `return Err(...)` or `?`". Is that syntactic (only those statement forms) or dynamic (any return whose value is `Err`)? It should be dynamic.

### `memory.md`
- "Arena-allocated `T` must be `Copy` or have no `own(T)` fields" needs a checkable requirement (`NoDrop(T)`). With §3.1 `Drop`, also exclude `Drop` types.
- `Rc` deref yields `ref(_, T)`, but nothing stops the last `Rc` being dropped while that borrow is live unless the borrow is tied to a borrow of the `Rc`. State the signature: `fn Rc.get(a: lifetime, self: ref(a, Rc(T))) -> ref(a, T)`.

### `dyn.md`
- The host API looks up script functions by name (`sc_vm_call(vm, "fn_name", …)`), which needs a runtime symbol table. DR5 says "no runtime type information". State that `--dynamic` programs are outside DR5.
- `Dyn` comparisons and truthiness (`if d`) contradict §8.3 ("any other type is an error"). They are fine as `--dynamic`-only, but put the rule in `language.md` with a pointer.

### `modules-and-tooling.md`
- `io.println(...)` (module qualifier), `c.area()` (method), `Circle.area(&c)` (type-qualified), and `s.field` all use `.`. Name resolution order (local variable vs module alias vs type) is unspecified.
- `#line` by default is good. Also specify what the C names in stack traces look like (ties to the mangling in 2.11).

### `proofs.md`, `todo.md`, `review-neon.md`
- `proofs.md` is a stale placeholder that contradicts `rules.md` and §9.9. Delete it or make it a one-line pointer.
- `todo.md` says everything is "Done", but none of it has been merged into `language.md` (§7). Add a "merged into language.md" column.
- `review-neon.md` marks 11 items **[FIXED]**. Several of the fixes introduced new problems found here: explicit closure types created the representation conflict in §8 (`language.md`); `gc` as `Copy` led to the Boehm/`Sync` issues in 1.4 and 1.7; `cinclude` translating real headers led to 2.5 and 2.7; "owned values in aggregates" still lacks `take`/`replace` (3.4).

---

## 9. Examples

| Example | Problem |
|---|---|
| `cat.sc` | **`raw_ptr(chunk.data)`**: by §4.3 ("assignment copies an array"), passing an array by value copies it, so `read()` fills a temporary. `raw_ptr` has to take a place (borrow) argument. Say so in §13.1. |
| `cat.sc` | `open(path: ptr u8, …)` / `write(…, buf: ptr u8, n: u64)` prototypes are incompatible with libc (2.4). |
| `cat.sc` | `filled(&chunk, n as u64)` omits the declared `a: lifetime` parameter, and no rule allows that (3.2). |
| `cat.sc` | The header still says "as specified in safec-spec.md" and "constructs still open are marked TBD". Neither is true now. |
| `map.sc` | Badly out of date: uses `fn($K) -> u64` (the rejected spelling, R F.2 #6). Indexes `own(Slot)` as an array. Uses `K`/`V` outside the quote that binds them. `trap(...)` is undefined. `dst = old[i].value` rebinds a `const` borrow instead of writing through it. Moves `m.slots` out through `mut` (E002, Q37). Mutates through `const m: own(Map)` (deep `const`). Relies on `alloc_own(Map)` zeroing an `own` field (1.1). Says "v0.x has no trait system". Rewrite it with `generics.md` + `Index*` requirements, or delete it. |
| `json_rpc.sc` | Calls `io.read_file` after a plain `include` (needs `use`). Uses map literals and implicit boxing outside `--dynamic`. Takes `as_str()` of GC data with no lifetime (1.5). |
| `print.sc` | Splices the caller's expression into the macro's `unsafe` block (1.8). |

Recommend a CI rule: every example in `spec/examples/` is parsed (and later type-checked) by the prototype. Examples that are not checked will drift again.

---

## 10. Recommended action plan

1. **Soundness pass (blocking).** Fix 1.1–1.10. Each fix is small in text (a `Zeroable` property, `unsafe` for mutable globals, `dyn_mut`, a GC-root rule, a lifetime on `str`, loan-based fact invalidation, structural `Send`/`Sync`, hygienic `unsafe`).
2. **Choose the unit/module model (§5.1) and the generics model (§5.2).** Coherence, method placement, law placement, instantiation linkage (2.12), and visibility all depend on these two choices.
3. **Merge companions into `language.md`.** Remove each stale TBD and "no meaning" line listed in §7. Unify the diagnostic ranges. Delete `proofs.md`. Regenerate `requirements.md` with REQs for the new areas, and record the Q19 approval.
4. **Write the interprocedural borrow rules (§3.2)** and the `Copy` list (§3.3), and add `Drop` (§3.1), `Option`/`take`/`replace` (§3.4), and the `defer` loan fix (§3.5).
5. **FFI and lowering (§2).** Exact C types at the boundary, distinct `c_*` types, `#include` of `cinclude`d headers in the output, a mangling scheme, `usize`, a decision about C11 for threads, and an `FP_CONTRACT`/`FLT_EVAL_METHOD` policy.
6. **Full grammar (§6)** with the condition/struct-literal rule, C-compatible precedence (or mandatory parentheses), and special forms for `when`/`quote`/`^place[range]`.
7. **Proof-system cleanups (§4):** the normativity statement, Q-P1 labels, purity of contracts, mutual recursion, the `judge` loop core, the PRNG spec, the `eq` clash, and floats/`Ord`.
8. **Examples in CI (§9).**

---

## 11. What works well

- **Explicit ownership and borrow spelling.** Constructor types (`own`, `ref`, `mut`, `ptr`, `gc`), the `&x`/`^x` operators, and "the operator states the mode" make every borrow and every move visible, which C never did.
- **No drop flags and no hidden runtime** is a coherent and attractive position. With the static drop elaboration of §3.8, it costs very little ergonomically.
- **Defined arithmetic.** Wrapping semantics for every integer type, traps for division and shifts, and float→int traps remove a large class of C UB, and the unsigned lowering trick keeps the output free of signed-overflow UB.
- **The proof design is honest.** Every claim carries a mode (`proved`/`tested`/`assumed`/`checked by`). A `proved` status cannot hide assumptions. The prelude's trusted laws are one hashed file. `judge` is independent and has its own evaluator. Few verification-oriented languages report their trust base this carefully.
- **Definitional equality plus facts** (C.3) is small enough to audit and to implement twice, which is what makes `judge` practical.
- **The borrow conflict matrix** (BC §10.4) and the join table (§10.7) are precise enough to implement and test.
- **Diagnostics as a requirement** (REQ-21: every error in one run, structured records, long-form explanations, internal-state dumps) is the right priority for a language aimed at both humans and coding agents.
- **Structured concurrency with scoped borrows** avoids the `'static` + `Arc` ceremony of detached threads. Once `Send`/`Sync` are fixed it is a strong model.
