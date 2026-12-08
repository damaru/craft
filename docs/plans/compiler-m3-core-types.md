# PRD: M3, core types (non-generic typer, inference, patterns, desugaring)

Status: draft
Workspace: existing (`compiler/`; `src/base/` is done, M1 `src/syntax/` and M2 `src/sema/{hir.h,resolve.c,...}` are planned in parallel)
Parent: docs/plans/safec-compiler.md (milestone M3; Requirement 11, non-generic part; Requirements 3 and 4 for E3xx and tests)
Depends on: docs/plans/compiler-m0-scaffold.md (build layout contract: `libcomp.a`, `$(B)/unit/test_X`; vec.h, map.h, hash.h, `base/codes.h`, `diag_note`, `tests/run.sh`, `// q:` headers, driver tables); the M1 plan (AST, only through HIR); the M2 plan (`hir.h` with `HirLit`/`HirArm`/`HirCapture` and `ext`/`flags2` slots, resolver, demand mechanism, `SemaPlugin`, prelude loader and `wk_get`, CT interpreter and `ct_fold_float`, `.sci` interfaces, `--stop-after`)
Reviews applied: R2 (M3 findings), R3 and R5 (M3 items), 2026-12-07; user decisions R2-1..R2-10, R3-5, R3-9, R3-10 accepted as recommended
Related: spec/type-inference.md; spec/language.md §4, §5, §6.1, §6.7, §7, §8, §9.5, §9.8, §13.1, §15.2, Annex A; spec/errors.md §2, §4; spec/control-flow.md §2; spec/memory.md §1 (`Zeroable` sites only); spec/grammar.md §2.5–§2.8; experiments/prototype/src/{check.c,types.c}

All paths below are relative to `compiler/` unless they start with `docs/`, `spec/` or `experiments/`. Headers of other directories are included as `"sema/types.h"` (M0 decision D2, flags `-Isrc -Isrc/base`).

## Problem

After M2 the compiler has a resolved HIR: names point at declarations, but no expression has a type, and the sugar of the language (`or`, `?`, `or else`, `for`, comparison operators, indexing, auto-deref, method calls) is still surface syntax. Everything after M3 needs exactly what is missing:

- **M4** (generics, requirements, dispatch) needs the `Type` representation and the unifier it extends, and an interface for asking "does this type satisfy this requirement". It cannot start without `sema/types.h`.
- **M5** (SIR, borrow checker) needs every expression typed and ground, every implicit operation made explicit (borrows, derefs, copies vs moves, receiver adjustment, temporaries of Q140, the drop-relevant `?` early exits), and every sugar form already reduced to a small core.
- **M6** (C emission) needs ground types for every local and expression.

The prototype's `check.c` (1,788 lines) shows what is needed and what to avoid. It types a small subset by writing `Type *` back onto AST nodes (`Node.ty`), compares types with `ty_eq` (a recursive walk, `types.c:ty_eq`), has no inference variables, no tuples, no enums with payloads, no `T or E`, no closures, no patterns beyond bool/int/enum-tag arms, and no desugaring (it rejects 104 constructs through `ast_gate` with E499).

The spec's type rules are scattered over §4–§9 and `type-inference.md`; there are also gaps and contradictions that only show up when one writes the checker (see Open questions: for example E301 is used for two different errors, and no code is given for about twenty "compile error" sentences).

## Goal

At the end of M3, `safec --check FILE.sc` takes the resolved HIR of a unit through typing and desugaring and either reports E3xx diagnostics or leaves a **typed core HIR** in which:

1. every expression, local and pattern has a ground `Type` (hash-consed; equality is pointer equality);
2. no surface sugar remains (`or`, `?`, `or else`, `for ... in`, comparison operators on non-primitives, `x[k]`, `x[a..b]`, `x.m(...)`, overloaded deref); they are rewritten to the core forms of `sema/hir_core.h`, with receiver adjustment, auto-deref and Q140 temporaries explicit;
3. `match` is checked for exhaustiveness (E302, E303, E322);
4. `safec --check --dump-hir` prints it in a stable text format used by golden tests.

Scope of "all non-generic types": primitives, `c_*`, `usize`, pointers and borrows, arrays and slices, `str`, structs, enums with payloads, tuples, `T or E`, function types and closures, `Option`/`Result` as the prelude's generic enums used with concrete arguments, `Zeroable`/`Copy`/`no_copy`.

M3 also fixes the contract M4 builds on: `sema/types.h`, the unifier, the obligation queue, the satisfaction-query hook, and an explicit list of what M4 must override (see "M3/M4 boundary").

## Non-goals

- **Generic items.** A function, struct, enum, alias or method with `type`/`const` parameters is not checked in M3 (its body is skipped, and calls to it go to the `call` hook of `TcGenHooks`, whose default reports the internal error E399 until M4 installs its hooks with `tc_set_gen_hooks`). Applying a generic *type* with concrete arguments (`Option(i32)`, `Result(u16, AppErr)`, `Pair(i32, i32)`) is M3: it only builds `TY_ADT` with arguments and instantiates payload and field types by substitution. `where` constraints on type applications (Q156), implied bounds, `E505`/`E506`/`E507` coherence, `Index`/`PartialEq`/`ErrFrom` satisfaction **tables**, dispatch, inferred-private-function generalisation (§5 of type-inference.md), trait objects and `E321`/`E512` are M4.
- **Borrow and ownership errors.** E001, E002, E010–E013, E015, E017, E019 and the unsafe check E400–E409 are M5. M3 records the facts M5 needs (use mode copy/move on each by-value place read, `needs_unsafe` on casts and raw-pointer derefs, the closure capture set) and emits only the E0xx codes that are decided by types alone: E003 (`^p` of `p: ref`, §7.2), E014 (a borrow written in the capture list of an `own`/`gc` closure), E016, E018.
- **Missing-return analysis and unreachable-code warnings.** They need the CFG (M5; E019 is of the same family). M3 only checks that `return e` has the function's result type.
- **Proofs, laws, contracts** (`requires`, `ensures`, `law`, `by`): parsed and carried by HIR, not checked (M7). Their bodies are not typed in M3.
- **`Send`/`Sync`, concurrency forms** (`scope`, `start`, `spawn`, `select`; E304, E316–E318): M9. The structural slot exists in `traits.c` but is not filled.
- **Layout and target.** `sizeof`/`alignof` are typed as `usize` with the E608/E609 checks; their values and E408 are M6.
- **Interface (`.sci`) emission** is M2/M6; M3 only types HIR items that came from interfaces the same way as local ones.
- **Printing alias names in diagnostics.** Aliases expand eagerly; diagnostics print the canonical constructor form (§4.2). The written type stays in the HIR node if a later change wants to print it.

## Requirements

Each line is checkable by a unit test, a golden test (`// dump: hir`) or an `err_` test (`// expect: Ennn line N`).

### Type representation (`sema/types.h`)

1. Types are hash-consed in a `TyCtx`: two constructions with equal components return the same pointer. Ground types are equal iff pointers are equal (parent "Key data structures"). A unit test builds 10,000 random types twice and checks pointer equality of the two sets.
2. `Type` kinds are exactly those of the Interfaces section: error, primitive, `str`, `ptr`, `const(T)`, `own`, `gc`, `ref`, `mut`, `slice`, `slice_mut`, array, tuple, function, ADT (struct, enum, union) with type and lifetime arguments, `dyn`, type parameter, inference variable. A closure type is `ref`/`mut`/`own`/`gc` applied to a function type (§4.6, Q123); there is no separate closure kind.
3. The primitive kinds are distinct types: the 8 fixed-width integers, `isize`, `usize`, the 12 `c_*` types of §13.2, `f32`, `f64`, `bool`, `char`, `void`. `unify(c_int, i32)`, `unify(usize, u64)` and `unify(c_long, c_longlong)` fail with E300 (Q66, Q69).
4. Regions are part of type identity but not of unification: every `Type` has a `shape` pointer, the same type with all regions replaced by the elided region, and `infer_unify` compares shapes only. Step 4 never reports a region mismatch (type-inference.md §4). `str(static)` and `str(a)` have different pointers and the same shape.
5. `ty_fmt` prints the canonical constructor form used by the spec's diagnostics: `own(T)`, `ref(_, T)`, `mut(a, T)`, `ptr(const(T))`, `[N]T`, `[]T`, `(A, B)`, `(A, B) -> R`, `Result(T, E)` for `T or E`. A golden unit test covers one type of every kind.
6. `ty_is_copy`, `ty_is_zeroable` and `ty_needs_drop` implement the lists of §9.8 (Copy, Q77, Q184), §6.1 (Zeroable, Q52) and §9.8 (Drop, Q75) over a `TyHost` that answers questions about declarations. A table test of at least 60 types covers every bullet, including: `Option(T)` Zeroable for all `T`; `Result(T, E)` Zeroable iff `T` is; `void` Copy and Zeroable (a reading, not a quote of §9.8/§6.1: Open question 16); a `pragma(no_copy)` struct not Copy while its container is not Copy "because of its part" (Q184); `ref` Copy, `mut` not; `gc((A)->R)` Copy, `own((A)->R)` not; `mut(a,(A)->R)` not Copy.

### Inference (`sema/infer.h`; type-inference.md §3, §4, §6)

7. `infer_unify` is Robinson unification over `TY_VAR` cells with the occurs check (E312). Integer-literal and float-literal variables (`VK_INT`, `VK_FLOAT`) unify only with integer, respectively float, types (including `c_*`, `usize`, `isize`) or with variables of the same or `VK_GENERAL` kind.
8. After a body is solved, unresolved `VK_INT` variables default to `i32`, `VK_FLOAT` to `f64`; then every integer literal is range-checked against its final type, and a miss is E313 (Q83; `-128` fits `i8`; `usize`, `isize`, `c_*` use the C99 minimum range of §4.1/§13.2; `300` as `u8` and `0xFFFF_FFFF` as `i32` fail).
9. Any other unresolved variable at the end of a body is E311 at its origin, except a **scheme variable** of a private function with omitted signature types (see M3/M4 boundary), which is left for M4. A `HasField` or `HasMethod` obligation still stuck at the end is E311 (type-inference.md §6.2).
10. After the first error in an expression, its type is `TY_ERR`; `TY_ERR` unifies with everything and suppresses further diagnostics from it. A test with three independent errors in one function reports exactly three diagnostics (Requirement 3 of the parent: every error in one run).
11. A call of `trap`, `unreachable`, `longjmp` or a function declared `diverges` has type `void` and creates no equality obligation against its context (Q149, §8.2); tested in `let`, `return`, an `if` branch, a `match` arm and a call argument.
12. Omitted types (§6.1, type-inference.md §2): locals take the initializer's type; a private `fn` may omit parameter and return types; `_` in type position is a hole in private signatures, locals and closure parameters. A parameter, a return type or a standalone hole that would have to be solved to a non-plain-value type (`own`, `ref`, `mut`, `slice`, `slice_mut`, `str`, `ptr`, `gc`, `dyn_*`, function or closure type) is E305 with the suggested written form (Q100). Local `const x = &a;` and closure parameters are exempt. E305 is evaluated on the solved type after `infer_finish`.

### Declarations and aggregates (§4.3a–§4.3d, §6.1, §6.4–§6.6)

13. Item types are computed on demand through M2's demand mechanism (`demand(def, NEED_TYPE)`, `DS_TYPE_RESOLVING`/`DS_TYPE_DONE`, Q118): a cycle through item types or compile-time evaluation is E606, reported by M2; `SemaHooks.item_type` and `SemaHooks.expr_width` are re-entrant and work while M2 is still in pass 1 (an array length or `when` that needs a typed expression). Covered: struct fields, enum payloads, aliases (non-generic, transparent, Q175), constants and globals, function signatures including `diverges`, `extern "C"` and variadic foreign declarations, methods (receiver `self` mode as written).
14. Struct literals: unknown or duplicate field is E300 (see Open questions for the code), an omitted field whose type is not `Zeroable` is E301 (Q29, Q38, Q52), `T{}` builds the unit struct (Q161), a literal outside the declaring unit with any private field is E204 even if the private field is omitted (§6.6). Field access auto-derefs through `ref`/`mut`/`own`/`gc` (§7.2) and `ptr` only under `unsafe` (flag recorded for M5); a private field outside its unit is E204.
15. Enums: variant construction `Shape.Circle(1.0)`, unit variants, the unqualified prelude variants `Some/None/Ok/Err` (§4.3c), `void` payloads (`Ok()`; a value for a `void` payload is E319), plain-enum `as` integer and `E.from_int(n) -> Option(E)` typed (Q127).
16. Tuples: `(a, b)` of two or more elements, `t.N` with N below the arity (else E307), `(e)` is grouping, destructuring `const (a, b) = e;` with `_` and with a type on the whole pattern, tuple types equal by arity and element types.
17. Arrays and slices (§4.3, Q164, Q44, Q35): literal `[e1, ..., eK]` takes length and element type from the expected type or from the elements (`[1, 2, 3]` is `[3]i32`); trailing `..` needs an expected length and a `Zeroable` element type (E301 naming the element type); length mismatch without `..` is E300; nested literals; `[]` needs an expected type (else E311); array lengths evaluated through the CT hook, a run-time value in a length is E300 with the suggestion `[]T`; `.len` is `usize`.
18. Literals: integer (with `usize` etc. from context), float, `bool`, `char`, string (`str(static)`), raw string, duration (`u64`), `null` (`ptr(?T)`; unconstrained is E311).
19. `void` as a binding, parameter, array/slice element or pointee of `own`/`ref`/`mut`/`gc` is E319; `const(T)` anywhere but as a `ptr` pointee is E315.

### Operators, conversions, borrows (§4.8, §7.1, §7.2)

20. Arithmetic, bitwise, shift and logical operators follow §7.1 and §4.1: both operands of one type, no implicit conversions (E300), bitwise not on `bool`, `&&`/`||`/`!` on `bool`, `~` on integers, shift count any integer type, `-x` on signed integers and floats. A literal zero divisor, and `MIN / -1`, `MIN % -1` on literal operands, are compile errors (Open questions for the code). Pointer arithmetic on `ptr(T)` is accepted and flagged `needs_unsafe`.
21. Comparisons: `==`/`!=` on integers, floats, `bool`, `char`, plain enums, `ptr(T)`, capture-free function pointers; `<`... on integers, floats, `char`, `ptr(T)` (flagged `needs_unsafe`); everything else desugars per Q140 (Requirement 33). `bool` has no ordering: `<` on `bool` desugars to `PartialOrd` and is E505, since no `PartialOrd(bool)`/`Ord(bool)` exists (decision R3-5).
22. `as` implements exactly the table of §4.8 (rows: int to int, int to float, `f64`/`f32`, float to int, `bool`/`char`/`u8`/plain enum conversions, error rows); an unlisted conversion is E314; raw-pointer and `gc` to `own` conversions are accepted and flagged `needs_unsafe`; `ptr(T) as ptr(const(T))` is safe.
23. `&x`, `^x`, `*p` have the types of §7.2/Q122 for every place type (`own`, `gc`, `mut`, `ref`, `Deref` types, plain values, raw pointers); `^p` for `p: ref` is E003; a write through `ptr(const(T))` is E003 even inside `unsafe` (§4.2, Q120); `&` or `^` of a non-place is a temporary (Q140) unless a range index; a borrow whose operand type is `ref(.., ref)`-shaped never arises from `&x` on a place (Q122).

### Control flow and patterns (§8, control-flow.md)

24. `if`, `match` and blocks as values: tail-expression rules of §8.2 and §7.7, branch types unified, diverging blocks and calls accepted anywhere, a `void` value block needs no tail (Q161), `if` in value position needs `else`; conditions are `bool` (E300).
25. Patterns: wildcard, binding, integer/char/`bool`/string literal, `lo..=hi`, enum variant (qualified and the four prelude names), struct pattern with `..` and private-field rule (E204), tuple, or-patterns (all alternatives bind the same names with the same types), guards (`bool`, bindings read-only). Binding mode follows the scrutinee: by value, `&s` gives `ref(_, F)` bindings, `^s` gives `mut(_, F)` (§4.3b, control-flow.md §2, Q124).
26. Exhaustiveness is exact over bool, enums (all variants, nested), tuples, structs, and integer and char ranges (interval splitting; `0..=127 | 128..=255` is exhaustive for `u8`). Guarded arms never count. A missing case is E302 listing the missing variants/witnesses or the missing `default`; a redundant `default`/`_` is the warning E303; `default` anywhere but last, or with a guard, is rejected by M3 with E300 (Q121; M1 does not check it; Open question 2); a `match` outside the declaring unit on an enum with `pragma(non_exhaustive)` without `default`/`_` is E322 even if all variants are listed (Q173).
27. Loops and jumps: `while`, C-style `for`, labelled `break`/`continue` (an unknown label is E200 from M2), `return e` against the result type (`return;` only in `void`), `defer`, `defer (e)` binds `e: ref(_, E)` and is E300 in a function that does not return `Result(T, E)` (control-flow.md §1); a `return`, `break`, `continue` or `?` that leaves a `defer`/`defer (e)` body is E300 (provisional code, decision R3-9; M3 owns it because the body is typed at the `defer`).
28. Closures (§4.6, §7.6, §9.5): parameter and result types from the expected function type or the body; the kind from the context (`box(...)` gives `own`, `gc.new(...)` gives `gc`) or, without context, by capture analysis (shared captures only: `ref(a, fn)`; any write or `^` capture: `mut(a, fn)`); a capture-free literal is a plain function value; a capturing literal where a function pointer is expected is E016; capture lists are checked (missing outer variable or mode not fitting the kind: E018; `&x`/`^x` in an `own`/`gc` closure: E014); the capture set with modes is recorded on the HIR node for M5.
29. Calls: no overloading; argument count and types (E300), callee a function item, a function-typed value, or a closure value (`ref`/`mut`/`own`/`gc` of a function type); a type given where a value is expected or the reverse is E308; every builtin of §13.1 that M3 owns (`box`, `box_zeroed`, `try_box*`, `free`, `unbox`, `drop`, `swap`, `replace`, `take`, `raw_ptr` incl. E306, `get_unchecked*`, `volatile_*`, `trap`, `unreachable`, `gc.new/zeroed/try_new/from_box`, `sizeof`, `alignof`) has a type rule in one table with a test each.
30. Method calls (§6.7, H.5): `c.m(args)` becomes `C.m(adj(c), args)`; `adj` is table-driven over the declared `self` mode (`T`, `ref(T)`, `mut(T)`, `own(T)`) and the receiver form (`const`/`var` value, `own`, `ref`, `mut`, `gc`), with the exact copy/move/borrow/deref-borrow/reborrow result of §6.7 for every cell and an error that names the declared mode for every cell the spec does not list; task D04's table states, per cell, the adjustment node or the error code and the milestone that reports it (E003 for a `self: mut` call through a shared borrow or `dyn_ref` is M3; a move out of a borrow, E002, and `gc` by value of a non-Copy type, E001, are M5); method lookup goes through aliases (Q175) and the type constructors `gc` and `str` (Q166); `drop` cannot be called by name (§9.8); a field and a method of one name on one type is rejected at the method declaration.
31. Deref (Q155): operands are resolved by their own type first, then by one `Deref` step through the satisfaction hook, then by the built-in steps through borrows, `own` and `gc`; never two user steps. `&g`/`^g` on a `Deref` type are `deref`/`deref_mut` calls.
32. Indexing (§4.3, §7.1, Q106, Q139): `x[k]` with `x` an array, slice or `str` is a built-in bounds-checked access (index of any integer type; constant out-of-range index is a compile error); on any other type it is `Index.get`, `IndexRef.get_ref` or `IndexMut.get_mut` by place context (value, shared place, exclusive place), `x[k] = e` is `IndexSet.set` or `*get_mut(..) = e`, `x[k] op= e` follows §7.1 "Compound assignment"; range indexing `a[lo..hi]`, `^a[lo..hi]` follows the base rule of Q139 (E306 for a non-place array base) and delegates to `AsSlice`/`AsSliceMut`/`AsStr` for library types.
33. Comparisons that are not primitive (Q140): both operands evaluated left to right, then borrowed; `a > b` is `lt(&b, &a)`, `a >= b` is `le(&b, &a)`, `a != b` is `!equals(&a, &b)`; a `ref`/`mut` operand compares through to the pointee; a non-place operand becomes a temporary with the scope rules of §7.5.

### Result sugar and `for` (errors.md §2, §8.5)

34. `T or E` is `Result(T, E)`; `e?` desugars as errors.md §2.2: on `Result(T,F)` in a function returning `Result(U,E)`, a **type comparison** `F == E` is made first (Q169) and only if they differ is `ErrFrom(E, F).from_err` looked up (missing: E505 at the `?`); on `Option` the early exit is `return None`; `?` of `Option` in a `Result` function or the reverse is a type error (E300 with a distinct message, decision R2-5; `errors.md` §2.2 is corrected to say so); `r?` on `Result(void, E)` has type `void`; `?` in a function whose result is neither is E300.
35. `e or d` and `e or else (b) { ... }` desugar to `match` with the handler as an arm (errors.md §2.3, Q126): `d` has type `T` (or diverges), the handler block has type `T` or diverges (or is a `void` statement block, Q161), `return`/`break`/`continue` in the handler leave the enclosing function or loop, `or else` on `Option` takes no binder.
36. `for` (§8.5, Q85, Q185): range, array, slice and `str` forms are built in (element mode by operand: `x` copy when `Copy` else `ref(_, T)`; `^s` gives `mut(_, T)`); every other iterable goes through `Iterator`/`IntoIter` with the three-valued satisfaction query: "satisfies `Iterator`" falls through to `IntoIter` on `SAT_NOMATCH` **and** on `SAT_WHERE_FAILED`; neither is E505. The iterator form is rewritten to `{ var it = ...; L: while true { match next(^it) { Some(x) => body, None => break L } } }` with hygienic compiler locals; `it` and `L` never clash with user names.

### Output, tests, process

37. After `sema_check_unit` every reachable `HirExpr`/`HirPat`/`HirLocal` has a ground type and no surface sugar kind remains; `hir_verify_core` checks both and runs on every unit in every build (an internal error aborts, so every test is also a verifier test).
38. `safec --check --dump-hir FILE` prints the typed core HIR in the format of "Typed HIR dump"; `// dump: hir` golden tests in at least 40 programs cover every construct above.
39. The `err_` corpus has at least one test for each of E003 (`^` of `ref`), E014 (capture list), E016, E018, E204 (field and struct literal), E300, E301, E302, E305, E306, E307, E308, E311, E312, E313, E314, E315, E319, E322, E505 (via the level-0 satisfaction host), and a warning test for E303; each test file has `// q:` headers naming its Annex A rows (Q29, Q35, Q38, Q44, Q52, Q66, Q69, Q77, Q83, Q84, Q85, Q100, Q106, Q108, Q121, Q122, Q123, Q124, Q126, Q127, Q133, Q139, Q140, Q146, Q149, Q155, Q161, Q164, Q166, Q169, Q173, Q175, Q179, Q184, Q185 are the rows with a typer-observable effect).
40. `spec/examples/print.sc` and `spec/examples/print-types.sc` type-check after M2's expansion of `fn @print*` (needs M2e), against the shared stub `tests/lib/std/str.sc` written by M2 task e31; the test is task E08 in M3e.
41. Every unit test and conformance test runs clean under ASan and UBSan (M0 flags) and with GCC and Clang.

### Hooks for later milestones

42. M4's five requests are part of the M3 interface (`typer.h`, `types.h`): the `param_use` hook of `TcGenHooks` (installed with `tc_set_gen_hooks`) is called by every operand check (unary, binary, field, method, index, `for`, deref) whose operand type is `TY_PARAM` or a borrow of one, through `tc_param_route` in `tc.c`; `tc_check_fn_body` with `tc_set_genv`/`tc_genv` checks one body under a generic environment; `tyctx_set_param_oracle` makes `ty_is_copy`, `ty_is_zeroable` and `ty_needs_drop` ask about `TY_PARAM` leaves; `TY_DYN` carries `DB_SEND`/`DB_SYNC` bound bits and its lifetime bound in `rg`; `SatHost.query` accepts arguments with `TF_HAS_PARAM` (level-0 hosts answer `SAT_NOMATCH`). A unit test checks each hook is reached.
43. `DynHooks` (M10): when installed with `tc_set_dyn_hooks`, `ops_bin`, `ops_un`, `call`, `method`, `index`, `strukt` (field access) and `coerce` call the matching hook before their static rule and use its result when it is not NULL; with no hooks installed behaviour is unchanged. `omitted` gives the type of an omitted annotation in a dynamic unit (rule 1), and `index` receives whether the indexing is an assignment target, including nested writes. `tc_register_other` dispatches M2's `HX_OTHER` nodes by AST kind (M9, M10), `tc_set_const_ctor` extends the constant-constructor rule of top-level `const` (Q143, M9), and `hir_dump_register_ext` prints extension kinds in `--dump-hir`. `DK_TEST` items are typed only when `HirUnit.test_mode` is set; otherwise they are skipped. `tc_register_ext` dispatches HIR kinds at or above `HK_EXT_BASE` (defined in M2's `hir.h`; M9, M10) from `check_expr`; an unregistered extension kind is the internal error E399, also after M3e.
44. `ty_is_gc_carrying` (M5 traced flag, M8 E214) and `tc_layout_ops` (M3's adapter over `Type` for the `LayoutTypeOps` struct declared once in `src/sema/layout_ops.h`, owned by M3 and created in A01; M2's `hir_layout_ops` and M6's `layout_type` use the same struct, decision R2-9) are implemented and unit-tested; `tests/unit/tyfix.h` gives later milestones' unit tests a ready `TyCtx` with a fake `TyHost`, a stub `WellKnown` and the common types.
45. No weak symbols (decision R2-9). Every hook across milestones and between the parallel stages M3c/M3d is a function-pointer table set by a registration call: `tc_set_gen_hooks` (`TcGenHooks`: `check_item`, `call`, `ctor_dyn`, `param_use`), `tc_set_sat_host`, `tc_set_dyn_hooks`, `tc_register_ext`, the internal dispatch tables of `tc.h`, and M2's `SemaPlugin`/`sema_set_hooks` for the `typeck` plugin. A unit test runs the same program with the default tables and with test hooks installed.
46. `HK_BORROW_CORE` records its origin (`BO_USER`, `BO_RECV`, `BO_INDEX`, `BO_ARG_REBORROW`, `BO_DEREF_CALL`) and `HK_REQCALL` an `RQ_USER_WRITTEN` bit; M5 decides two-phase loans from them (§7.5, Q81). Golden dumps print the origin.
47. `TY_ADT` carries const arguments (`cargs`, `nct`), so `Buf(4)` and `Buf(8)` are different types and M4's instantiation key can include them (§9.8).
48. `Dyn`, `DynList` and `DynMap` declared in the toolchain's `std/dyn` unit are GC-carrying: `adt_host` sets `ADF_GC_CARRYING` for them (a built-in name check on the toolchain's `std/dyn` unit, decided with M2's `unit_in_std_dir`; `std/dyn` is a std-directory unit, not a compiler-provided one), and `ty_is_gc_carrying` honours the flag (memory.md §GC; review R5).
49. Float constant initializers are folded by M2's `ct_fold_float` (Q119, decision R2-8); M3 types them and stores no value.

### Adopted proposals (Q199, Q200, Q202, Q205; spec/proposals, 2026-12-07)

50. `typeof(e)` (Q199): M3 replaces every `HT_TYPEOF` `HirTy` in place by the resolved type (`tc_resolve_typeof`). The operand is type-checked in no-effect mode (`Tc.no_effect`: no use modes, moves, loans or temporaries are recorded; `typeof(^x)` creates no loan); the result is exact (ownership and access kept); its regions are the elided region. An operand that names a type is E323; a lifetime-bearing result (`TF_HAS_REGION`, or any `ref`/`mut`/`slice`/`slice_mut`/`str`/`dyn_*` constructor) in a `pub` signature or a field is E324; a `typeof` that needs its own result (a parameter whose type is `typeof` of a later parameter that needs the first) is E325 (cycles through items are reported by M2's demand as E325). No `HT_TYPEOF` survives `hir_verify_core`. In a requirement signature over its own parameters the operand is checked by M4 through the same entry with a generic environment (`tc_genv`).
51. Enum underlying types and discriminants (Q200): for an enum with `: T`, `T` must be a fixed-width integer, a `c_*` type or an alias of one (E326); each `= e` (value in M2's `variant.disc`) must be a constant of `T` (E327), fit `T` (E328) and be distinct (E329); `= e` on a payload variant of an enum without `: T` is E327. `TyHost.enum_underlying` and `TyHost.variant_disc` expose the result; `as` on such an enum gives the discriminant, `E.from_int(n)` matches discriminants, and the enum is `Zeroable` iff some variant's discriminant is 0 and that variant's payload is `Zeroable`. Enums without `: T` and `= e` keep the old rules (position, first variant Zeroable). Exhaustiveness is by variant, unchanged.
52. `vec(T, N)` and `mask(N)` (Q202) are built-in type constructors (`TY_VEC`, `TY_MASK`): `T` an integer or float primitive and `N` a power of two from 1 to 64, else E330; both are `Copy`, `Zeroable` and need no drop. Lane-wise arithmetic, bitwise and shift operators apply to two vectors of the same type (or a vector and a lane scalar for shifts), comparisons give `mask(N)`; `!`/`&&`/`||`-style mask operators are the bitwise forms on `mask`. The method table `vec_methods` types `splat` (`vec(T, N).splat(x)`), `select`, `load`/`store` (bounds-checked) and `load_unchecked`/`store_unchecked` (flagged `needs_unsafe`), `shuffle` (indices compile-time constants below `N`, or `2N` for the two-vector form, else E331), `to_array`, `reduce_add`, `reduce_add_ordered`, `fma`, `abs`, `min`, `max`, and `mask` methods `all`, `any`, `select`.
53. A lifetime parameter of a struct or enum (generic or not) that no field or payload type uses, directly or through `Held`, is E332 at the parameter (Q205); the check is syntactic over the elaborated field types and runs before generic items go to `TcGenHooks.check_item`.
54. `Held(a, T)` (Q205) is an ADT with `ADF_HELD` (set by `adt_host` for the prelude's `Held`): not `Copy`, no drop, `Zeroable` (it has no data); typing beyond that is ordinary generic ADT typing (M4); loans and variance are M5's.
55. Integer `+ - * / %` over const terms in type arguments and array lengths (Q205) builds interned terms through `cterm_arith`: two values fold (overflow and division by zero are E300); otherwise `+`, `-`, `*` produce a polynomial normal form (monomials over `CONST_PARAM` sorted by parameter, integer coefficients, zero terms removed) and `/`, `%` an opaque neutral node over the normal forms of their operands, interned as `CONST_NEUTRAL` with the hash of that normal form, so equality is pointer equality of normal forms (rules.md G.5.5; M7's normaliser uses the same normal form).

## Design / Approach

### What the parent and the prototype already fix

Parent plan: "HIR: resolved names, types, generic parameters and constraints, and desugaring of surface sugar. HIR desugars `or`/`?`/`or else`, `for`, comparison operators (Q140), indexing (§7.1, Q139), `Deref` adjustment (Q155) and method calls (H.5)"; "`Type`: a hash-consed node ... Regions are `static`, a named param, or an inference region"; M3 files `src/sema/types.c infer.c`.

Prototype carry-over (as reference, not code): `check.c` `ck_const` (constant folding for lengths and divisors), `lit_expr` and `types.c:ty_fits`/`lit_parse` (literal range rules; the table-driven part is lifted), `cast_expr` (rows of §4.8 it already has), `arith_expr`/`bits_expr` (`zero_div`, `min_div_neg1`, shift-count rules), `index_expr`/`slice_expr` (zero-length array, constant bounds), `struct_lit_expr`, `builtin_call`, `match_stmt`. The `Type` struct, `ty_eq`, `ty_assignable`, the single `check_program` entry and the line-only diagnostics are not carried over. The prototype tests under `experiments/prototype/tests/{m2,arrays,div,matchb,ptrstr}` are the seed for `err_`/`ok_` cases; their `// expect: line N` headers are converted to `// expect: E3xx line N`.

### Options for "typed HIR"

| Option | Description | Verdict |
|---|---|---|
| A. Rewrite HIR in place | The typer mutates `HirExpr` nodes: sets `ty`, replaces sugar kinds by core kinds (`HK_REQCALL`, `HK_COERCE`, ...). A verifier asserts the post-condition. | **Chosen.** One representation as in the parent plan; no second tree to keep in sync; M5 reads the same nodes. Cost: HIR nodes are mutable during M3, so M3 checkers must be single-pass per node (no re-check). |
| B. New typed tree (THIR) | Typer builds a fresh tree from HIR. | Rejected: doubles node definitions, and M2/M4 would need two walkers. |
| C. Side tables (`id -> type`) | HIR untouched; types and adjustments in tables. | Rejected: desugaring (`?`, `for`) changes structure; the dump and M5 would read two sources. |

### Decisions

- **D1. In-place rewrite, core kinds in a reserved range.** M2's `hir.h` declares `uint32_t kind` in `HirExpr`, `HirStmt` and `HirPat` and defines `HK_M3_BASE = 0x100` and `HK_EXT_BASE = 0x200`; M2's kinds (`HX_*`) are below `HK_M3_BASE`; M3 adds the core kinds of `sema/hir_core.h` at and above it in the same field, so M3 never edits `hir.h` and no `-Wswitch` warning arises (the field is an integer, not the enum). Payloads of core nodes and M3's per-node facts (use mode, `needs_unsafe`, coercion kind, requirement-call type arguments and flags, borrow origin, temporary scope kind, closure capture sets with modes, `PatResult.unreachable`, `HF_NEEDS_GENERALISE`) live in the `ext` pointer and `flags2` bits that `hir.h` reserves on every node; their layout is the public `sema/hir_core.h`. M2's own slots (`HirArm`, `HirCapture`, `fnames`, `tyargs`, `HirLit`, `as.sat`/`as.req`/`as.law`) are read and never redefined. Later milestones that add HIR kinds (M9, M10) use the range from `HK_EXT_BASE = 0x200` and register a checker through the `check_expr` extension table (`typer.h`). Builders (`hir_mk_*` in `hir_core.c`) are the only code that creates core nodes, which keeps the dump and the verifier simple.
- **D2. Regions in identity, not in unification.** Named and static regions are stored in the type (M5 reads them from signatures); elided regions in bodies are not given per-site variables in M3: all elided regions are the single `RG_ELIDED`, and M5 builds its own region variables over SIR. `shape` makes unification O(1) on the fast path.
- **D3. `types.c` knows no HIR.** Declaration questions (fields, variants, flags, field types after substitution) go through the `TyHost` callback table, implemented over HIR in `adt_host.c` (M3b). This lets M3a be built and unit-tested before M2 lands, and lets M4 reuse the same table for generic declarations.
- **D4. Satisfaction is a hook, with a level-0 host.** `SatHost.query` returns one of `SAT_NOMATCH`, `SAT_MATCH`, `SAT_WHERE_FAILED`, `SAT_STUCK` (the three-valued query M4's H.4 needs and Q185 requires). M3 ships `builtin_sat.c` (Copy, Zeroable, Integer by structure; no table) and `sat_simple.c` (exact-type match over non-generic `satisfy` items, no `where`, no unification). That is enough for end-to-end tests of `?` with `ErrFrom`, indexing and comparison of user types, and iterator `for`, without waiting for M4. M4 installs its engine through `tc_set_sat_host`; the level-0 host stays as the fallback for primitives.
- **D5. Obligations.** Four kinds as in type-inference.md §3: `TyEq` is solved eagerly by unification; `HasField`, `HasMethod` are deferred when the receiver is an unresolved variable and retried to a fixed point; `Req` goes to `SatHost.query` and is deferred while `SAT_STUCK`. Integer-literal range checks are a fifth, internal kind (`OB_INT_RANGE`) run after defaulting.
- **D6. Scheme variables.** A private function with omitted signature types gets one `TY_VAR` per omitted type, marked `scheme`. The body is typed monomorphically as far as the body constrains them; a scheme variable still free at the end is not E311 and not defaulted: the function is marked `HF_NEEDS_GENERALISE` for M4 (type-inference.md §5). A variable bound by the body to a concrete type is simply that type. The E305 check applies to the solved type. Order rule: a callee is typed (signature and body) on demand before its first caller is checked; a call to a callee that still has free scheme variables, or is marked `HF_NEEDS_GENERALISE`, goes to the `call` hook of `TcGenHooks` (E399 until M4). `tests/infer/` in M3 uses only functions whose omitted types the body determines.
- **D7. Use mode on every by-value place read.** `HK_LOCAL` and field/index reads in value context carry `use = USE_COPY | USE_MOVE` decided by `ty_is_copy`. This is not a borrow check; it makes `Copy`, `pragma(no_copy)` (Q184) and the receiver table observable in golden tests, and is exactly what the SIR builder needs.
- **D8. Dispatch tables make parallel stages mergeable.** `check_expr` and the statement checker dispatch construct kinds through tables of `TcRow {kind, fn}` declared in `tc.h`, plus named slots (`let_pat`, `deref_adjust`) for the cross-stage calls. M3b fills its own rows; the rows of M3c and M3d come from `tc_rows_c[]` and `tc_rows_d[]`, which M3b's `stub_c.c` and `stub_d.c` define empty, and an unfilled slot reports E399 "construct not implemented yet". M3c (task C24) and M3d (task D24) each replace their stub file by `reg_c.c`/`reg_d.c` listing their checkers, so no two parallel tasks touch one file and no weak symbol is used (static archives do not reliably override weak definitions; decision R2-9). M3e makes an unfilled slot an internal abort.
- **D9. Place contexts.** `check_expr` takes an `Expect { const Type *ty; PlaceCx cx; }` with `CX_VALUE`, `CX_SHARED`, `CX_EXCL` (§7.1 "Place context"). Field, index, deref and method-receiver checks propagate the context inward, and the choice of `Index.get` / `get_ref` / `get_mut` and of the receiver adjustment is made from it.
- **D10. Error type.** `TY_ERR` is a normal interned type with flag `TF_HAS_ERR`; any type containing it is "erroneous" and suppresses diagnostics, like the prototype's `err_ty` but without special casing in each checker.

### Typing flow of one unit

```
sema_check_unit(unit)
  tc_init (the `typeck` plugin's install, run from sema_new through M2's plugin list, so item_type
          and expr_width work while M2 is still in pass 1): TyCtx, TyHost (adt_host),
          WellKnown (prelude_wk from wk_get), SatHost (level-0), CtHost (M2), sema_set_hooks
  pass 1  item types, on demand through demand(def, NEED_TYPE) (E606 on cycles is M2's): aliases, struct/enum/union fields, signatures,
          globals and constants (type + initializer), method tables sanity (field/method clash)
  pass 2  for each non-generic fn / method / const initializer / test body:
            Infer = infer_new(); params into scope
            check_block(body, expect = result type)   -- check_expr recursion, sugar rewritten on the way
            infer_solve(); infer_finish()            -- literal defaulting, E313, E311
            zonk every node type (hir_zonk)          -- ground types, TY_ERR kept
  pass 3  hir_verify_core(unit)
```

Bidirectional: `check_expr(tc, e, Expect)` returns the type and sets `e->ty`; a coercion site calls `tc_coerce(tc, e, want)` which unifies and, where the spec allows a conversion without `as`, wraps the node in `HK_COERCE` (the closed list: `CO_ADD_CONST` for `ptr(T)` to `ptr(const(T))`, `CO_FN_LIT` for a capture-free closure literal to a function pointer, `CO_REBORROW` for the implicit reborrow of an exclusive view passed as a call argument (Q77), `CO_NULL` for `null` to a pointer). Region subsumption (`str(static)` for `str(a)`) needs no node: shapes are equal.

### Patterns and exhaustiveness

Two layers. `pat_check.c` and friends (M3c) type HIR patterns against the scrutinee type and binding mode and produce typed patterns. `pat_dpat.c` turns them into `DPat` values (constructor, sub-patterns, biased `u64` interval for integers and `char`) and calls the engine in `pat_matrix.c` (M3a, no HIR dependency): Maranget-style usefulness over a pattern matrix, constructor splitting by intervals for integers and `char`, variant sets for enums (void-payload erasure through `adt_variant_nfields(adt_type, v)`), a single constructor for structs, tuples and borrows peeled by binding mode, and opaque constructors (float, string literals) that never exhaust. Guarded arms are removed from the matrix. The result lists witnesses as text, a redundant-default flag and unreachable arm indexes (recorded in `PatResult.unreachable` on the `match` node; M5 reports them under the `unreachable_code` lint; E303 only for `default`/`_`).

### Typed HIR dump

One node per line group, S-expression style, two-space indentation per nesting of statements and arms, every expression suffixed ` : TYPE` using `ty_fmt`, locals shown with their use mode, compiler-introduced locals printed as `$it0`, `$e1`. Example for `fn f(x: i32 or i32) -> i32 or i32 { const v = x?; return Ok(v + 1); }`:

```
fn f(x: Result(i32, i32)) -> Result(i32, i32)
  let v : i32 = (match (local x move) : Result(i32, i32)
    arm (variant Ok (bind $v0 : i32)) => (local $v0 move) : i32
    arm (variant Err (bind $e0 : i32)) => (return (variant Err (local $e0 move)) : Result(i32, i32)) : void
  ) : i32
  return (variant Ok (binop + (local v copy) (lit 1 : i32) : i32)) : Result(i32, i32)
```

Calls print as `(call NAME ARGS...)`, requirement operations as `(reqcall Req.op [TARGS] ARGS...)`, borrows as `(borrow shared|excl PLACE)`, built-in index as `(index array|slice|str PLACE KEY)`, coercions as `(coerce KIND E)`. The format is fixed by task B29 and then only changed with `--update` and review.

### M3/M4 boundary

M4 can start once the M3a stage is merged and M2's HIR exists (parent: "M3 and M4 can overlap once HIR exists"); it needs nothing from M3b to M3e except the hooks below. Both sides own disjoint files.

| Concern | M3 owns | M4 owns |
|---|---|---|
| `Type` | the struct, all kinds including `TY_PARAM` and `TY_DYN`, interning, `ty_subst`, printer | constructs `TY_PARAM`, `TY_DYN` types; adds nothing to `types.h` except new `ADF_*` flags |
| Unifier and obligations | `infer.h`, `OB_HAS_FIELD`, `OB_HAS_METHOD`, `OB_INT_RANGE`, queue and fixed point | registers `OB_REQ` handlers and generalisation (scheme variables to schemes) through `infer_set_handler` |
| Satisfactions | `SatHost` ABI, `builtin_sat.c` (Copy/Zeroable/Integer), `sat_simple.c` (level 0) | requirement/satisfaction tables, H.2 coherence, H.3 orphan rule, H.4 dispatch and the Q185 query, `where`, generic satisfactions; installs a `SatHost` with `tc_set_sat_host` |
| Generic items | skips them (defaults of `TcGenHooks.check_item`, `call`) | installs both with `tc_set_gen_hooks`; instantiation, `E309`, E308 on generic calls, explicit type arguments |
| Type application | `Name(args)` elaboration to `TY_ADT` with argument count and kind checks, type, lifetime and const arguments (`cargs`); payload and field instantiation | `where` on type declarations (Q156) at every type expression, implied bounds |
| Trait objects | `TY_DYN` kind and printer | `dyn_ref/dyn_mut/dyn_own` elaboration (`TcGenHooks.ctor_dyn`), vtables, E321 |
| Operators on abstract `T` | never sees `TY_PARAM` | E512 and requirement-operation dispatch for operators, indexing, `for` over `TY_PARAM` |
| Prelude | `WellKnown` filled from M2's `wk_get`; stub prelude in `tests/` (extends M2's `core.sc`) | real `prelude/*.sc`, loaded by M2's prelude loader; `WellKnown` fields keep their meaning; `req_bind_known` uses the same decl handles (M2's `wk_get` is the single source) |
| Private inferred functions | monomorphic typing, scheme-variable marking (D6) | generalisation, per-call instantiation, E305 at calls |

M4 installs a `TcGenHooks` table (`check_item`, `call`, `ctor_dyn`, `param_use`) with `tc_set_gen_hooks` and its `SatHost` with `tc_set_sat_host`, both from M4's `generics` plugin before any body is checked. Without them the defaults apply: generic items are skipped, generic calls are E399 and the level-0 `SatHost` answers. No weak symbols (decision R2-9).

### M3/M5 boundary

M3 records for M5 (in `ext`/`flags2`, layout in `hir_core.h`): `use` mode on value reads, the borrow origin on `HK_BORROW_CORE` and `RQ_USER_WRITTEN` on `HK_REQCALL` (two-phase loans), `PatResult.unreachable` arms (M5's `unreachable_code` lint), `needs_unsafe` on raw-pointer deref/arithmetic/conversions and unsafe calls (callee decl flag), closure capture sets with modes, Q140 temporaries as `HK_TEMP`/`HK_REF_TEMP` nodes, `HK_REQCALL` evaluation-order flags, and the adjusted receiver. M5 reports E001, E002, E010–E019 (except those listed in Non-goals) and E400–E409. A `return`/`break`/`continue`/`?` leaving a `defer` body is M3's (E300, decision R3-9), not M5's builder.

### Diagnostic ownership

| Codes | Emitted by M3 | Notes |
|---|---|---|
| E003 | `^p` with `p: ref(_, T)`; a write through `ptr(const(T))`, also in `unsafe` (Q120); a `self: mut` call through a shared borrow or `dyn_ref` | other write-through-shared cases are M5 |
| E014, E016, E018 | capture list vs closure kind; closure literal to function pointer; capture list incomplete | escape analysis (E014 outlives, E017) is M5 |
| E204 | private field or struct literal outside the unit | name-level E204 is M2 |
| E300 | all type mismatches, arity, branch mismatch, condition not bool, return mismatch, plus the "compile error without a code" cases of Open questions | provisional (decision R2-5), incl. recursive struct by value (R2-6) and jumps out of `defer` (R3-9); codes logged as spec changes |
| E301 | non-`Zeroable` declaration, omitted field, array `..` element | not the `?` Option/Result mix (E300, decision R2-5) |
| E302, E303, E322 | match | E303 is a warning |
| E305, E311, E312, E313 | inference | |
| E306, E307, E308, E314, E315, E319 | as named in §15.2 | E309 is M4 |
| E505 | missing satisfaction reported by M3 call sites (`?`, index, compare, `for`) when the host answers `SAT_NOMATCH` | E506/E507 are M4 |
| E608, E609 | `sizeof`/`alignof` argument kind | |
| E399 | internal, "not implemented yet" | not in §15.2 (a local constant in `tc.h`, not `base/codes.h`); after M3e only for the `TcGenHooks` defaults (generic code before M4) and unregistered extension kinds |
| not M3 | E304, E309, E316–E318, E320, E321, E512, E310, E600+ | |

## Interfaces

### Headers owned by M3 (all under `src/sema/`)

`sema/types.h`, `sema/infer.h`, `sema/traits.h`, `sema/pat.h`, `sema/typer.h`, `sema/layout_ops.h`, `sema/hir_core.h` and `sema/typeck.h` are public (M4 to M10 include them). `sema/tc.h`, `sema/closure.h`, `sema/pat_int.h`, `sema/sugar.h`, `sema/tyintern.h` are internal to M3 and to M4's `generics.c` where noted. Diagnostic codes are the `E_nnn` constants of M0's `base/codes.h`; notes are attached only with `diag_note`. Include guards `SC_SEMA_<NAME>_H`. All pointers returned by constructors live in the `TyCtx` arena and are never freed individually.

#### `sema/types.h`

```c
#include "base.h"
#include "arena.h"
#include "intern.h"
#include "srcmap.h"

typedef enum PrimKind {
    P_I8, P_I16, P_I32, P_I64, P_U8, P_U16, P_U32, P_U64, P_ISIZE, P_USIZE,
    P_C_CHAR, P_C_SCHAR, P_C_UCHAR, P_C_SHORT, P_C_USHORT, P_C_INT, P_C_UINT,
    P_C_LONG, P_C_ULONG, P_C_LLONG, P_C_ULLONG, P_C_SSIZE,
    P_F32, P_F64, P_BOOL, P_CHAR, P_VOID, P_COUNT
} PrimKind;

typedef enum TyKind {
    TY_ERR, TY_PRIM, TY_STR,
    TY_PTR, TY_CONST,                 /* ptr(T), const(T) (only as a ptr pointee, E315) */
    TY_OWN, TY_GC, TY_REF, TY_MUT,    /* closures are these applied to TY_FN (Q123) */
    TY_SLICE, TY_SLICE_MUT, TY_ARRAY, TY_TUPLE, TY_FN,
    TY_ADT,                           /* struct, enum or union declaration plus arguments */
    TY_DYN,                           /* dyn_ref / dyn_mut / dyn_own: built by M4 */
    TY_PARAM,                         /* type parameter: built by M4 */
    TY_VEC, TY_MASK,                  /* vec(T, N) (elem = T, len = N), mask(N) (len = N); Q202 */
    TY_VAR,                           /* inference variable, never shared structurally */
    TY_COUNT
} TyKind;

typedef enum RegionKind { RG_STATIC, RG_ELIDED, RG_NAMED, RG_INFER } RegionKind;
typedef struct Region { RegionKind k; Sym name; uint32_t idx; } Region;   /* interned: pointer equality */

typedef enum ConstKind { CONST_VAL, CONST_PARAM, CONST_NEUTRAL } ConstKind;   /* not CtKind/CT_*: M2's ct/value.h owns CtKind, M7 uses PT_* */
typedef struct ConstTerm {            /* array length and const arguments; interned */
    ConstKind k; uint64_t val;        /* CONST_VAL */
    const void *decl; uint32_t idx;   /* CONST_PARAM: the const parameter */
    uint64_t nf_hash;                 /* CONST_NEUTRAL: hash of the written normal form (rules.md G.5.3) */
} ConstTerm;

typedef enum VarKind { VK_GENERAL, VK_INT, VK_FLOAT } VarKind;
typedef struct TyVar { uint32_t id; VarKind vk; const struct Type *bound; Pos origin; bool scheme; } TyVar;

enum { TF_HAS_VAR = 1, TF_HAS_PARAM = 2, TF_HAS_ERR = 4, TF_HAS_REGION = 8 /* a non-elided region occurs */ };
enum { FN_VARIADIC = 1 };
typedef enum DynKind { DYN_REF, DYN_MUT, DYN_OWN } DynKind;
enum { DB_SEND = 1, DB_SYNC = 2 };    /* TY_DYN bound bits, stored in aux above the DynKind (aux = k | bits << 2); a `R + a` lifetime bound is TY_DYN.rg (M4 request R4) */

typedef struct Type Type;
struct Type {
    uint8_t kind;                     /* TyKind */
    uint8_t prim;                     /* PrimKind when TY_PRIM */
    uint8_t aux;                      /* TY_FN: FN_* flags; TY_DYN: DynKind | bound bits */
    uint8_t pad;
    uint16_t flags;                   /* TF_* */
    uint16_t nrg;                     /* number of lifetime arguments (TY_ADT) */
    uint16_t nct;                     /* number of const arguments (TY_ADT) */
    uint32_t id;                      /* dense, creation order */
    uint32_t n;                       /* TY_TUPLE elems, TY_FN params, TY_ADT/TY_DYN type arguments */
    const Type *elem;                 /* pointee, element, FN result */
    const Type *const *kids;          /* tuple elems, fn params, adt/dyn args */
    const Region *rg;                 /* REF MUT SLICE SLICE_MUT STR DYN; NULL otherwise */
    const Region *const *rgs;         /* ADT lifetime arguments */
    const ConstTerm *const *cargs;    /* ADT const arguments (Requirement 47) */
    const ConstTerm *len;             /* TY_ARRAY */
    const void *decl;                 /* ADT: HirItem*, PARAM: parameter decl, DYN: requirement decl */
    uint32_t idx;                     /* TY_PARAM position */
    const Type *shape;                /* same type with every region elided; self when none */
    TyVar *var;                       /* TY_VAR */
};

typedef struct TyCtx TyCtx;

/* what the typer must know about declarations; filled by M3b adt_host.c, faked in unit tests */
enum { ADF_STRUCT = 1, ADF_ENUM = 2, ADF_UNION = 4, ADF_NO_COPY = 8, ADF_HAS_DROP = 16,
       ADF_OPAQUE = 32, ADF_INTRINSIC_ZEROABLE = 64, ADF_NONEXH_OUTSIDE = 128,
       ADF_GC_CARRYING = 256 /* Dyn, DynList, DynMap of the toolchain's std/dyn (Requirement 48) */,
       ADF_HELD = 512 /* prelude Held(a, T): no data, not Copy, no drop (Q205) */ };
typedef struct TyHost {
    void *self;
    uint32_t (*flags)(void *self, const void *decl, const void *from_unit);
    Sym      (*name)(void *self, const void *decl);
    uint32_t (*nfields)(void *self, const Type *adt);                      /* struct, union */
    const Type *(*field)(void *self, const Type *adt, uint32_t i);         /* arguments substituted */
    Sym      (*field_name)(void *self, const void *decl, uint32_t i);
    uint32_t (*nvariants)(void *self, const void *decl);
    Sym      (*variant_name)(void *self, const void *decl, uint32_t v);
    uint32_t (*variant_nfields)(void *self, const Type *adt, uint32_t v);  /* void payloads erased */
    const Type *(*variant_field)(void *self, const Type *adt, uint32_t v, uint32_t i);
    const Type *(*enum_underlying)(void *self, const void *decl);                  /* `: T` or NULL (Q200) */
    bool     (*variant_disc)(void *self, const void *decl, uint32_t v, uint64_t *bits); /* discriminant bits; false without `: T`/`= e` */
} TyHost;

TyCtx *tyctx_new(Arena *a, Interner *names);
void tyctx_set_host(TyCtx *tc, const TyHost *h);
const TyHost *tyctx_host(const TyCtx *tc);

/* M4 request R3: one Copy/Zeroable implementation. traits.c asks the oracle for a TY_PARAM leaf
   (answer from the where-environment of the current generic body); without an oracle a param is
   neither Copy nor Zeroable. */
typedef enum ParamQ { PQ_COPY, PQ_ZEROABLE, PQ_NEEDS_DROP } ParamQ;
typedef bool (*ParamOracle)(void *self, const Type *param, ParamQ q);
void tyctx_set_param_oracle(TyCtx *tc, ParamOracle f, void *self);
Arena *tyctx_arena(const TyCtx *tc);

const Region *region_static(TyCtx *tc);
const Region *region_elided(TyCtx *tc);
const Region *region_named(TyCtx *tc, Sym name, uint32_t idx);
const ConstTerm *cterm_val(TyCtx *tc, uint64_t v);
const ConstTerm *cterm_param(TyCtx *tc, const void *decl, uint32_t idx);
const ConstTerm *cterm_neutral(TyCtx *tc, uint64_t nf_hash);
typedef enum CtOp { CTO_ADD, CTO_SUB, CTO_MUL, CTO_DIV, CTO_REM } CtOp;
/* Q205: fold two values, else the polynomial normal form (+ - *) or an opaque neutral node (/ %);
   returns NULL and sets *err (E300) on overflow or division by zero of two values. cterm_arith.c */
const ConstTerm *cterm_arith(TyCtx *tc, CtOp op, const ConstTerm *a, const ConstTerm *b, unsigned *err);

const Type *ty_prim(TyCtx *tc, PrimKind p);
const Type *ty_err(TyCtx *tc);
const Type *ty_str(TyCtx *tc, const Region *r);
const Type *ty_ptr(TyCtx *tc, const Type *elem);
const Type *ty_const(TyCtx *tc, const Type *elem);
const Type *ty_own(TyCtx *tc, const Type *elem);
const Type *ty_gc(TyCtx *tc, const Type *elem);
const Type *ty_ref(TyCtx *tc, const Region *r, const Type *elem);
const Type *ty_mut(TyCtx *tc, const Region *r, const Type *elem);
const Type *ty_slice(TyCtx *tc, const Region *r, const Type *elem, bool is_mut);
const Type *ty_array(TyCtx *tc, const Type *elem, const ConstTerm *len);
const Type *ty_tuple(TyCtx *tc, const Type *const *elems, uint32_t n);          /* n >= 2 */
const Type *ty_fn(TyCtx *tc, const Type *const *params, uint32_t n, const Type *ret, uint8_t fnflags);
const Type *ty_adt(TyCtx *tc, const void *decl, const Type *const *args, uint32_t n,
                   const Region *const *rgs, uint32_t nrg,
                   const ConstTerm *const *cargs, uint32_t nct);
const Type *ty_param(TyCtx *tc, const void *decl, uint32_t idx);                 /* M4 */
const Type *ty_dyn(TyCtx *tc, DynKind k, const void *req, const Type *const *args, uint32_t n,
                   const Region *r, uint8_t bounds);                             /* M4 */
const Type *ty_var(TyCtx *tc, VarKind vk, Pos origin, bool scheme);              /* fresh each call */
const Type *ty_vec(TyCtx *tc, const Type *lane, const ConstTerm *n);             /* Q202; validity (E330) is checked by ty_ctor.c */
const Type *ty_mask(TyCtx *tc, const ConstTerm *n);

const Type *ty_prune(const Type *t);                          /* follow bound variables */
const Type *ty_zonk(TyCtx *tc, const Type *t);                /* rebuild with every bound var replaced */
bool ty_occurs(const Type *var, const Type *t);

typedef struct TySubst { const Type *const *types; uint32_t ntypes;
                         const Region *const *rgs; uint32_t nrgs;
                         const ConstTerm *const *consts; uint32_t nconsts; } TySubst;
const Type *ty_subst(TyCtx *tc, const Type *t, const TySubst *s);   /* TY_PARAM by idx; used by M3 for Option(T) and by M4 */

bool ty_is_prim(const Type *t, PrimKind p);
bool ty_is_int(const Type *t);        /* fixed-width, usize, isize, c_* (not bool, char) */
bool ty_is_signed(const Type *t);
bool ty_is_float(const Type *t);
bool ty_is_numeric(const Type *t);
bool ty_is_plain_value(const Type *t);   /* Q100: outermost constructor not own/ref/mut/slice/str/ptr/gc/dyn/fn */
bool ty_is_closure(const Type *t);       /* REF/MUT/OWN/GC whose pointee is TY_FN */

unsigned prim_bits_min(PrimKind p);      /* C99 minimum width for usize/isize/c_* (Q83, §4.1) */
bool prim_is_signed(PrimKind p);
bool prim_fits(PrimKind p, bool neg, uint64_t mag);   /* literal range check, C99 minimum ranges */
bool prim_by_name(const char *s, size_t n, PrimKind *out);
const char *prim_name(PrimKind p);

const char *ty_kind_name(TyKind k);   /* tykind.c */
void ty_fmt(const TyCtx *tc, const Type *t, FILE *out);
size_t ty_str_buf(const TyCtx *tc, const Type *t, char *buf, size_t n);   /* truncating */
```

#### `sema/traits.h`

```c
bool ty_is_copy(TyCtx *tc, const Type *t);                 /* §9.8, Q77, Q184 */
bool ty_is_zeroable(TyCtx *tc, const Type *t);             /* §6.1, Q52 */
const Type *ty_zeroable_blame(TyCtx *tc, const Type *t);   /* first component that is not Zeroable, or NULL */
bool ty_needs_drop(TyCtx *tc, const Type *t);              /* §9.8 Drop, Q75 */
bool ty_is_gc_carrying(TyCtx *tc, const Type *t);          /* contains gc(...) at any depth, through fields and payloads via TyHost, or an ADF_GC_CARRYING declaration (memory.md §GC); M5 traced flag, M8 E214 */
bool ty_is_integer_req(const Type *t);                     /* Integer(T), Q179 */
bool ty_is_castable_plain_enum(TyCtx *tc, const Type *t);  /* plain enum with at least one variant */
enum CastClass { CAST_NONE, CAST_INT_INT, CAST_INT_FLOAT, CAST_FLOAT_FLOAT, CAST_FLOAT_INT,
                 CAST_BOOL_INT, CAST_CHAR_INT, CAST_INT_CHAR, CAST_U8_CHAR, CAST_ENUM_INT,
                 CAST_PTR_ADD_CONST, CAST_UNSAFE };
enum CastClass cast_class(TyCtx *tc, const Type *from, const Type *to);   /* §4.8 table; CAST_NONE is E314 */
```

#### `sema/infer.h`

```c
typedef struct Infer Infer;
typedef struct InferOrigin { Pos at; const char *what; } InferOrigin;   /* not Origin: M1's ast.h owns that name; what: "argument 2 of f", "return value", ... */

Infer *infer_new(TyCtx *tc, Diags *d);
void infer_free(Infer *in);
bool infer_unify(Infer *in, const Type *a, const Type *b, InferOrigin o);    /* TyEq; E300 or E312; regions ignored */
const Type *infer_fresh(Infer *in, VarKind vk, Pos at, bool scheme);

typedef enum ObKind { OB_HAS_FIELD, OB_HAS_METHOD, OB_REQ, OB_INT_RANGE, OB_PLAIN_VALUE, OB_USER } ObKind;
typedef enum ObResult { OBR_SOLVED, OBR_STUCK, OBR_FAILED } ObResult;
typedef struct Oblig {
    ObKind k; Pos at;
    const Type *a, *b;                /* HAS_FIELD/METHOD: receiver, expected result; INT_RANGE: literal type, - */
    Sym name;                         /* field or method name */
    const void *req;                  /* OB_REQ: requirement decl */
    uint64_t mag; bool neg;           /* OB_INT_RANGE */
    void *node;                       /* HirExpr* to patch on solve */
} Oblig;
typedef ObResult (*ObHandler)(Infer *in, Oblig *o, void *user);
void infer_set_handler(Infer *in, ObKind k, ObHandler h, void *user);   /* typer: field/method; M4: OB_REQ */
void infer_defer(Infer *in, const Oblig *o);
void infer_solve(Infer *in);          /* retry deferred obligations to a fixed point */
void infer_finish(Infer *in);         /* default literals, run INT_RANGE (E313), report stuck (E311) */
size_t infer_nscheme(const Infer *in);  /* scheme variables left free (M4 generalises) */
```

#### `sema/pat.h`

```c
typedef enum DKind { DP_WILD, DP_VARIANT, DP_BOOL, DP_RANGE, DP_SINGLE, DP_OPAQUE, DP_OR } DKind;
typedef struct DPat DPat;
struct DPat {
    DKind k; const Type *ty; Pos pos;
    uint32_t variant;                 /* DP_VARIANT; DP_BOOL: 0 false, 1 true */
    uint64_t lo, hi;                  /* DP_RANGE, inclusive, order-preserving bias (signed: v ^ 1<<63) */
    uint32_t nsub; DPat **sub;        /* variant fields, struct/tuple fields, DP_SINGLE through a borrow: 1; DP_OR: alternatives */
};
typedef struct DArm { DPat *pat; bool guarded; bool is_default; Pos pos; } DArm;
typedef struct PatResult {
    bool exhaustive;                  /* arms exhaust the scrutinee type (default arm counted) */
    bool default_redundant;           /* E303 */
    bool nonexh_needs_default;        /* E322: foreign non_exhaustive enum without default */
    uint32_t nmissing; const char *const *missing;   /* arena strings: "Shape.Rect", "default", "u8 128..=255" */
    uint32_t nunreachable; const uint32_t *unreachable;   /* arm indexes */
} PatResult;
PatResult pat_analyze(TyCtx *tc, const Interner *names, const void *cur_unit,
                      const DArm *arms, uint32_t narms, const Type *scrut);
uint64_t pat_bias(const Type *intty, bool neg, uint64_t mag);   /* literal to biased key */
```

#### `sema/typer.h`

```c
struct HirUnit; struct HirItem; struct HirExpr; struct HirTy; struct Tc; struct Expect;
typedef enum SatResult { SAT_NOMATCH, SAT_MATCH, SAT_WHERE_FAILED, SAT_STUCK } SatResult;
typedef struct SatHost {
    void *self;
    SatResult (*query)(void *self, const void *req, const Type *const *args, uint32_t n,
                       const Type *const **out_args, const void **out_sat);   /* out_args: satisfaction's arguments, may bind variables */
    const void *(*op)(void *self, const void *sat, Sym op_name);            /* fn item bound to the operation */
} SatHost;
extern const SatHost sat_builtin_host;     /* builtin_sat.c: Copy, Zeroable, Integer by structure */

typedef struct WellKnown {                 /* decl handles (HirItem*), filled by prelude_wk.c from M2's wk_get(Sema*, WkId) */
    const void *option, *result;
    const void *req_copy, *req_zeroable, *req_integer, *req_drop, *req_errfrom,
               *req_partial_eq, *req_partial_ord, *req_index, *req_index_ref, *req_index_mut, *req_index_set,
               *req_as_slice, *req_as_slice_mut, *req_as_str, *req_deref, *req_deref_mut,
               *req_iterator, *req_into_iter;
    Sym s_ok, s_err, s_some, s_none;
} WellKnown;

typedef struct CtHost { void *self; bool (*eval_u64)(void *self, const void *expr, uint64_t *out); } CtHost;

int sema_check_unit(struct HirUnit *u, TyCtx *tc, Diags *d, Interner *names,
                    const WellKnown *wk, const CtHost *ct);     /* returns number of errors */
void tc_set_sat_host(struct Tc *tc, const SatHost *h);           /* M4 */

/* Hooks M4 installs (decision R2-9: registration, no weak symbols). Defaults: check_item returns
   false (generic items are skipped), call, ctor_dyn and param_use report the internal E399. */
typedef enum ParamUse { PU_METHOD, PU_FIELD, PU_UNARY, PU_BINARY, PU_INDEX, PU_FOR, PU_DEREF } ParamUse;
typedef struct TcGenHooks {
    void *self;
    bool (*check_item)(void *self, struct Tc *tc, struct HirItem *it);                 /* true when handled */
    const Type *(*call)(void *self, struct Tc *tc, struct HirExpr *call, const struct Expect *ex);
    const Type *(*ctor_dyn)(void *self, struct Tc *tc, struct HirTy *t);
    /* M4 request R1: an operator, method call, field access, index, `for` or deref whose operand type
       is TY_PARAM (or a borrow of one) is routed here; M4 decides E512 vs E505 and returns the type. */
    const Type *(*param_use)(void *self, struct Tc *tc, struct HirExpr *e, ParamUse use, const Type *recv);
} TcGenHooks;
void tc_set_gen_hooks(struct Tc *tc, const TcGenHooks *h);

/* M4 request R2: check one body with a generic environment. Tc.genv is an opaque pointer to M4's
   Env (where-clauses, parameters); NULL for non-generic bodies. M4's gen_check_item sets it and calls
   tc_check_fn_body once per generic item. */
void tc_check_fn_body(struct Tc *tc, struct HirItem *fn);
void tc_set_genv(struct Tc *tc, void *genv);
void *tc_genv(const struct Tc *tc);
/* M4 request R5: SatHost.query may receive arguments with TF_HAS_PARAM; the host reads the
   where-environment through tc_genv. The level-0 hosts answer SAT_NOMATCH for such arguments. */

/* Extension table for HIR kinds added by later milestones (M9 scope/start/spawn/select, M10 list
   and map literals): kinds >= HK_EXT_BASE (0x200, defined in M2's hir.h). check_expr dispatches to
   the registered checker; an unregistered extension kind is the internal E399. */
typedef const Type *(*ExtCheck)(struct Tc *tc, struct HirExpr *e, const struct Expect *ex);
void tc_register_ext(uint32_t kind, ExtCheck f);
/* HX_OTHER (M2's node for AST forms M2 does not lower itself, e.g. M9 scope/select, M10 dyn
   literals): dispatched by the AST kind of e->ast; unregistered = E399. Used by M9 and M10. */
void tc_register_other(uint32_t ast_kind, ExtCheck f);
/* Constant-constructor predicate for top-level const initialisers (Q143, language.md §5.6);
   M9 marks Atomic/Mutex constructors. Default: none beyond M3's own rules. */
void tc_set_const_ctor(struct Tc *tc, bool (*is_ctor)(const struct HirDef *callee));
/* Typed-dump printer for extension kinds (M9, M10); unregistered kinds print as `ext#N`. */
typedef void (*HirDumpFn)(struct Sb *out, const struct HirExpr *e);
void hir_dump_register_ext(uint32_t kind, HirDumpFn f);

/* DynHooks (M10, dynamic files): called at the seven inference points where a Dyn operand or a
   Dyn expected type changes the rule. All NULL by default; M10c installs them with tc_set_dyn_hooks
   and never edits infer.c or the check_* files. Each returns NULL to fall back to the static rule. */
typedef struct DynHooks {
    void *self;
    const Type *(*binary)(void *self, struct Tc *, struct HirExpr *e, const Type *l, const Type *r);
    const Type *(*unary)(void *self, struct Tc *, struct HirExpr *e, const Type *x);
    const Type *(*call)(void *self, struct Tc *, struct HirExpr *e, const Type *callee);
    const Type *(*method)(void *self, struct Tc *, struct HirExpr *e, const Type *recv, Sym name);
    const Type *(*index)(void *self, struct Tc *, struct HirExpr *e, const Type *base, const Type *key,
                         int ctx);    /* ctx: 0 read, 1 assignment target (also nested `a[i][j] = v`) */
    const Type *(*field)(void *self, struct Tc *, struct HirExpr *e, const Type *base, Sym name);
    bool        (*coerce)(void *self, struct Tc *, struct HirExpr **e, const Type *have, const Type *want);  /* Dyn <-> T at an expected-type site */
    const Type *(*omitted)(void *self, struct Tc *, const struct HirDef *d);  /* rule 1: type of an omitted annotation in a dynamic unit (Dyn); NULL = static rule */
} DynHooks;
void tc_set_dyn_hooks(struct Tc *tc, const DynHooks *h);

#include "sema/layout_ops.h"
const LayoutTypeOps *tc_layout_ops(TyCtx *tc);   /* layout_ops.c (B39): the adapter over Type and TyHost */
```

#### `sema/layout_ops.h`

One definition of the layout view, owned by M3 (decision R2-9), created in A01 because it needs only `types.h`. It is generic over the type representation: M3's `tc_layout_ops` adapts `Type`, M2's `hir_layout_ops` (e09) adapts `HirTy` for compile-time `sizeof`/`alignof`/`offset_of`, and M6's `layout_type` consumes it. M6 declares no second struct.

```c
#include "sema/types.h"           /* PrimKind */
typedef enum LayoutKind { LK_VOID, LK_PRIM, LK_PTR, LK_ARRAY, LK_STRUCT, LK_UNION, LK_ENUM,
                          LK_TUPLE, LK_SLICE, LK_STR, LK_FNPTR, LK_CLOSURE, LK_DYN, LK_OPAQUE } LayoutKind;
enum { LP_PACKED = 1, LP_ALIGN = 2 };   /* pragmas() bits (Q63) */
typedef struct LayoutTypeOps {
    void *cx;
    LayoutKind (*kind)(void *cx, const void *ty);
    PrimKind (*prim)(void *cx, const void *ty);
    const void *(*elem)(void *cx, const void *ty);                     /* array, slice, ptr and owner/borrow pointee */
    bool (*array_len)(void *cx, const void *ty, uint64_t *out);         /* false unless a CONST_VAL length */
    uint32_t (*nfields)(void *cx, const void *ty);                      /* struct, union, tuple */
    const void *(*field)(void *cx, const void *ty, uint32_t i);
    uint32_t (*nvariants)(void *cx, const void *ty);
    const void *(*variant_payload)(void *cx, const void *ty, uint32_t v);   /* one field or a tuple; NULL for void */
    uint32_t (*pragmas)(void *cx, const void *ty);                      /* LP_* */
    uint64_t (*align_req)(void *cx, const void *ty);                    /* pragma(align) value or 0 */
} LayoutTypeOps;
```

#### `sema/hir_core.h` (public) core kinds and node payloads

Public because M4 (`HK_REQCALL`), M5, M9 and M10 read core nodes. `HK_M3_BASE` and `HK_EXT_BASE` come from M2's `hir.h`. Each core node's payload is an M3 struct reached through the node's `ext` pointer (`HirCore` with a per-kind union); per-node bits use `flags2`: `F2_USE_COPY`, `F2_USE_MOVE`, `F2_NEEDS_UNSAFE`, and on a function `HirDef` `F2_NEEDS_GENERALISE`. Accessors `hir_core(const HirExpr*)` and `hir_use_mode(const HirExpr*)` are the only way other milestones read them.


`HK_M3_BASE = 0x100`; the typer emits: `HK_COERCE` (`co_kind`, operand), `HK_REQCALL` (requirement decl, operation name, type arguments, arguments, flags `RQ_SWAP`, `RQ_NEGATE`, `RQ_ORDER_AB`, `RQ_USER_WRITTEN`), `HK_BORROW_CORE` (shared or exclusive, place, `temp` flag for a non-place operand, origin `BO_USER`/`BO_RECV`/`BO_INDEX`/`BO_ARG_REBORROW`/`BO_DEREF_CALL`), `HK_DEREF_BI` (built-in deref of `ref`/`mut`/`own`/`gc`/`ptr`), `HK_INDEX_BI` (`array`/`slice`/`str`, place, key, bounds-check flag), `HK_VIEW` (range view of a place: lo, hi, inclusive, shared or exclusive), `HK_TEMP` (owner temporary with scope kind of §7.5), `HK_FIELD_TUPLE`, `HK_VARIANT` (construction, enum decl + index), `HK_CLOSURE_CORE` (kind, capture set). The sugar forms M2 emits (its real `hir.h` names) and M3 must eliminate: `HX_OR`, `HX_ORELSE`, `HX_TRY`, the `HS_FOR` statement, `HX_BINARY` with a comparison operator, `HX_INDEX`, `HX_SLICEOP`, `HX_CALL` whose callee is an `HX_MEMBER` (method call), `HX_DEREF` applied to a `Deref` type; `HX_MEMBER` itself is decided as a field access or a method value. Builders: `hir_mk_match`, `hir_mk_reqcall`, `hir_mk_coerce`, `hir_mk_borrow`, `hir_mk_local_fresh`, `hir_mk_loop_break`; `void hir_verify_core(struct HirUnit *u, const Diags *d)` aborts on a missing type, a non-ground type, or a surviving sugar kind.

### Assumed from M0 (docs/plans/compiler-m0-scaffold.md)

- `base/vec.h` (`VEC(T)`, `vec_push`, `vec_reserve`, `vec_clear`, `vec_free`), `base/map.h` (`map_new(MapHash, MapEq)`, `map_new_ptr`, `map_get/put/next`, insertion order), `base/hash.h` (`hash_bytes`, `hash_u64`, `hash_combine`). `types.c` hash-conses through a `Map` with a custom hash over the component pointers.
- `Diags`: `diag_add` returning `DiagId`, `diag_note`, `diag_fix` (E302 notes list missing variants; E305 and E016 give a fix), severity `SEV_WARNING` with a code for E303.
- `tests/run.sh` with areas and `mode` files, directives `expect`, `warn`, `dump`, `flags`, `skip`, `q`; M3's mode `typeck` is added by its one designated `tests/lib/mode.sh` task (B03); M2's `check` mode stops after M2's stage with `--stop-after=check`, so M2's tests never see M3. `make qcheck`; `Qn due M3`/`Qn n/a` lines only in `tests/qrows.d/m3.txt` (one designated task, E04); `docs/spec-issues.md` (one designated task, E03); the driver tables (`pipeline.c` Stage rows) that M2 extended.
- Build layout contract: `src/sema/*.c` goes into M0's `libcomp.a` by wildcard, so M3 never edits the Makefile and adds no `mk/` fragment. Unit tests build to `$(B)/unit/test_X` and are run with `make -C compiler test-unit ONLY=test_X`; conformance areas with `sh compiler/tests/run.sh AREA`. Codes are the `E_nnn` constants of `base/codes.h`.
- `base/strbuf.h` (`Sb`) for `ty_str_buf` and the typed dump.

### Assumed from M1

- Only through HIR. Literal values come decoded in M2's `HirLit` (`HirExpr.lit`: `u.i.mag`/`base`/`overflow`, `u.f.text`, `u.s.p`/`n`, `u.ch`, `u.dur_ms`, `u.b`, `suffix`), filled by M2's `hir_build_expr.c` (b07); the typer folds a unary minus into `neg`. A raw string is a string literal. M3-created nodes have `ast == NULL` and carry their payload in `ext`.
- Every AST node has a `Pos` and the node id of the parent's Requirement 7; HIR copies both.

### Consumed from M2 (reconciled with `docs/plans/compiler-m2-resolve-modules-ct.md`, "Provided to later milestones" and `hir.h`)

- `sema/hir.h`: `HirUnit`, `HirDef` with the consumer alias `HirItem` (an item is a `HirDef` whose `DefKind` is `DK_FN`, `DK_METHOD`, `DK_FOREIGN_FN`, `DK_STRUCT`, `DK_ENUM`, `DK_UNION`, `DK_ALIAS`, `DK_CONST`, `DK_VAR`, `DK_REQ`, `DK_SATISFY`, `DK_LAW`, `DK_TEST`; the payload is `HirDef.as.*`), `HirLocal` (alias of a `DK_LOCAL`/`DK_PARAM` `HirDef`: `name`, `DF_MUTABLE` for `var`, `as.local.ty` the written `HirTy*`, `ty` the `const Type*`, `slot`), `HirTy` (`HirTyKind` `HT_*`: `HT_NAME` with `def` + `args` covers declared types, primitives and builtin constructors; `HT_ARRAY` with `len`, `HT_SLICE`, `HT_TUPLE`, `HT_FN`, `HT_RESULT` for `T or E`, `HT_CONST`, `HT_PARAM`, `HT_LIFE`, `HT_HOLE`, `HT_VALUE`), `HirExpr` (`uint32_t kind` with `HX_*` values below `HK_M3_BASE`; `HK_M3_BASE`/`HK_EXT_BASE` defined in `hir.h`; `lit` (`HirLit`), `arms`/`narms` (`HirArm {pat, guard, body, scope, pos}`), closure `params`/`ret`/`caps`/`ncaps` (`HirCapture {var, mode}`), `fnames`, `tyargs`, and the `ext`/`flags2` slots M3 owns on the nodes it sets, `Pos pos`, `const Node *ast`, `const Type *ty` NULL before M3, `def`/`via_alias` as the resolution record for `HX_LOCAL`, `HX_DEF`, `HX_QUAL`, operator in `op`, children `a`/`b`/`c`/`list`), `HirPat` (`HirPatKind` `HP_WILD`, `HP_BIND`, `HP_LIT`, `HP_RANGE`, `HP_VARIANT` with resolved `def`, `HP_CONST`, `HP_TUPLE`, `HP_STRUCT`, `HP_OR`, `HP_REF`; the binding/unit-variant/constant decision is already made), `HirStmt` (`HirStmtKind` `HS_*`, including `HS_FOR` sugar), `HirBlock` (`stmts` + `tail`).
- Node identity: side tables are keyed by the `HirExpr*` pointer; the M1 `NodeId` of `e->ast` is used in diagnostics and dumps. M3-created nodes have `ast == NULL`. (A dense `HirExpr.id` is not required.)
- Resolver queries: `res_assoc(Sema*, const HirTy *head, Sym name)` (method, associated function or variant of `a.b` with alias transparency Q175, primitives and the `gc`/`str` constructors), `hir_item_unit(const HirDef*)`, pub flags `DF_PUB` on items and fields, pragma bits `PR_NO_COPY`/`PR_NON_EXHAUSTIVE` on `as.agg.pragmas`/`as.en.pragmas`, the `DK_SATISFY` defs with `as.sat {gen, req, args, ops, laws}` (M3 reads the non-generic ones), `unit_imports(from, to)`, `unit_is_compiler_provided` (Requirement 48).
- Prelude: `prelude_load` with the `--prelude=FILE` override (used by the stub prelude in `tests/`), the names through `wk_get(Sema*, WkId)` of M2's `prelude.h`; `prelude_wk.c` (M3) fills M3's `WellKnown` struct from it.
- CT: `ct_eval_u64(Sema*, const HirExpr*, uint64_t*)` for array lengths, wrapped as the `CtHost` (M2d); `ct_fold_float` for float constants (Q119, R2-8). Demand: `demand(def, NEED_TYPE)` with `DS_TYPE_RESOLVING`/`DS_TYPE_DONE` (E606 on cycles is M2's). Plugins: `SemaPlugin {name, install}` and `sema_set_hooks(Sema*, const SemaHooks*)`; M3's `typeck_plugin` installs re-entrant `SemaHooks.item_type` and `expr_width` (task B28).
- Units imported through interfaces appear as ordinary `HirDef`s (declaration only), so imported signatures are typed by the same code.
- Driver: M2's `check` Stage row, `--stop-after`, `--dump-hir` and `--prelude=FILE` rows in `src/driver/options.c`/`pipeline.c`; M3 adds only a `typeck` Stage row after `check`, naming `typeck_plugin` (one designated driver task, B02); the plugin registers `hir_dump_typed` as the HIR dump printer.
- Tests: the shared stub `tests/lib/std/str.sc` (M2 task e31) for `print-types.sc`.
- Requested from M2: a `dump_hir` printer field in `SemaHooks` for the typed dump; if M2's plan does not have it, B02 adds it as a named cross-milestone edit (index rule 8). Every other name above is in the M2 plan.

## Execution plan

Stage order and overlap:

```
M3a  types, inference, traits, exhaustiveness engine   (no HIR dependency; runs beside M1/M2)
 |
 +--> M4 may start here (needs types.h, infer.h, typer.h, and M2's HIR)
 |
M3b  typer spine: elaboration, signatures, expressions, statements, dump      (needs M2d)
 |
 +--> M3c  patterns, match, closures, builtins           ---+  run at the same time,
 +--> M3d  sugar: methods, index, deref, compare, ?, or, for, level-0 sat, examples  ---+  disjoint files and test areas
                                                          |
M3e  close-out: stub slots checked, docs, Q rows, recovery corpus, examples  (after M3c, M3d, M2e)
```

All task ids: stage letter plus number. `Files` are under `compiler/`. `[code]` tasks are one `.c` file of about 150 lines or fewer; a scaffold task that transcribes the Interfaces section may exceed that. Test tasks create one test area (a directory under `tests/` with a `mode` file containing `typeck`, and `ok_*`/`err_*` files with `// expect:`, `// dump: hir`, `// q:` headers) or one `tests/unit/test_*.c`. `make -C compiler` means the default target; M0's Makefile builds `src/*/*.c` into `libcomp.a` by wildcard, so no task edits it. A unit-test task is done when `make -C compiler test-unit ONLY=test_X` passes; a conformance-area task when `sh compiler/tests/run.sh AREA` passes.

### Stage M3a: types, inference, traits, exhaustiveness engine

Pool: 6 workers. Width per batch: scaffold 1, code-1 9, code-2 5, test 11, review 2. No dependency on M1 or M2; needs only M0a and M0b (`vec.h`, `map.h`, `hash.h`, `codes.h`, unit-test harness). 28 tasks.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| A01 | scaffold | CREATE `src/sema/types.h`, `traits.h`, `infer.h`, `pat.h`, `typer.h`, `layout_ops.h`, `tyintern.h` (internal intern-table API shared by `types.c`, `region.c`, `tyvar.c`), `src/sema/tykind.c` (`ty_kind_name`, so the first build has an object); headers exactly as in Interfaces; M3 creates no file M2 owns (no `sema.c`) | none | `make -C compiler` |
| A02 | code-1 | CREATE `src/sema/types.c`: intern table (Map with custom hash/eq), all `ty_*` constructors except `ty_var` (`ty_adt` with const arguments, `ty_vec`, `ty_mask`), shape computation, flags, `ty_is_*` | A01 | `make -C compiler` |
| A03 | code-1 | CREATE `src/sema/region.c`: `region_*`, `cterm_*` interning | A01 | `make -C compiler` |
| A04 | code-1 | CREATE `src/sema/tyvar.c`: `ty_var`, `ty_prune`, `ty_zonk`, `ty_occurs` | A01 | `make -C compiler` |
| A05 | code-1 | CREATE `src/sema/tysubst.c`: `ty_subst` over every kind, regions and const terms | A01 | `make -C compiler` |
| A06 | code-1 | CREATE `src/sema/typrint.c`: `ty_fmt`, `ty_str_buf` (canonical form, Requirement 5; `vec(f32, 8)`, `mask(8)`; neutral const terms printed from their normal form) | A01 | `make -C compiler` |
| A07 | code-1 | CREATE `src/sema/intrange.c`: `prim_*`, C99 minimum ranges, `prim_fits`, `prim_by_name`, `pat_bias` | A01 | `make -C compiler` |
| A08 | code-1 | CREATE `src/sema/traits.c`: `ty_is_copy`, `ty_is_zeroable`, `ty_zeroable_blame`, `ty_needs_drop` (each asks the param oracle for `TY_PARAM` leaves), `ty_is_gc_carrying` (honours `ADF_GC_CARRYING`), `cast_class` (the table of §4.8); `TY_VEC`/`TY_MASK` Copy, Zeroable, no drop; `ADF_HELD` not Copy, Zeroable, no drop; an enum with `TyHost.variant_disc` is Zeroable iff some variant's discriminant is 0 with a Zeroable payload (Requirements 51, 52, 54) | A01 | `make -C compiler` |
| A09 | code-1 | CREATE `src/sema/pat_ctor.c`: constructor splitting (interval split for integer and `char`, variant sets, bool, single-constructor types), specialisation and default matrix helpers | A01 | `make -C compiler` |
| A10 | code-2 | CREATE `src/sema/unify.c`: `infer_unify` (structural over shapes, variable binding, int/float variable rules, occurs check E312, `TY_ERR` absorption, E300 message with both types) | A01 | `make -C compiler` |
| A11 | code-2 | CREATE `src/sema/infer.c`: `infer_new/free/fresh/defer/solve/finish`, obligation queue, defaulting, `OB_INT_RANGE`, E311, scheme-variable accounting | A01 | `make -C compiler` |
| A12 | code-2 | CREATE `src/sema/pat_matrix.c`: usefulness, exhaustiveness and witness construction over `DArm`s | A01 | `make -C compiler` |
| A13 | code-2 | CREATE `src/sema/pat_report.c`: `pat_analyze` entry (guards removed, or-patterns expanded, default arm handling, redundant default, E322 flag, unreachable arms, witness text) | A01 | `make -C compiler` |
| A14 | code-2 | CREATE `src/sema/builtin_sat.c`: `sat_builtin_host` answering Copy, Zeroable, Integer structurally | A01 | `make -C compiler` |
| A27 | code-1 | CREATE `src/sema/cterm_arith.c`: `cterm_arith` (Requirement 55: folding with overflow and zero-divisor errors, polynomial normal form for `+ - *`, neutral nodes for `/ %`, interned through `cterm_neutral`) | A01 | `make -C compiler` |
| A15 | test | CREATE `tests/unit/test_ty_intern.c` (pointer equality, 10,000 random types, region shape, ADT type and const args, arrays with const terms) | A02, A03 | `make -C compiler test-unit ONLY=test_ty_intern` |
| A16 | test | CREATE `tests/unit/test_ty_print.c` (one golden string per kind, sugar printed canonically) | A02, A06 | `make -C compiler test-unit ONLY=test_ty_print` |
| A17 | test | CREATE `tests/unit/test_ty_var.c` (prune, zonk, occurs, scheme flag) | A04 | `make -C compiler test-unit ONLY=test_ty_var` |
| A18 | test | CREATE `tests/unit/test_ty_subst.c` (`Option(T)` payload instantiation, nested, region args) | A05 | `make -C compiler test-unit ONLY=test_ty_subst` |
| A19 | test | CREATE `tests/unit/test_intrange.c` (every primitive's literal limits, `-128` for `i8`, C99 minima for `usize`/`c_*`) | A07 | `make -C compiler test-unit ONLY=test_intrange` |
| A20 | test | CREATE `tests/unit/test_ty_traits.c` with a fake `TyHost` (60+ types: Copy, Zeroable, needs_drop, no_copy, Option/Result, closures, cast table rows; param oracle on/off; `ty_is_gc_carrying` through fields and payloads and for an `ADF_GC_CARRYING` decl; `vec`/`mask`, `ADF_HELD`, enum Zeroable by discriminant 0) | A08, A14 | `make -C compiler test-unit ONLY=test_ty_traits` |
| A21 | test | CREATE `tests/unit/test_unify.c` (E300, E312, literal variables, regions ignored, `c_int` vs `i32`, error absorption) | A10 | `make -C compiler test-unit ONLY=test_unify` |
| A22 | test | CREATE `tests/unit/test_infer_solve.c` (deferred field obligation resolved later, defaulting to `i32`/`f64`, E313 after defaulting, E311, scheme variable not reported) | A11 | `make -C compiler test-unit ONLY=test_infer_solve` |
| A23 | test | CREATE `tests/unit/test_pat_ctor.c` (interval splitting of `u8`/`i8`/`char`, signed bias order) | A09 | `make -C compiler test-unit ONLY=test_pat_ctor` |
| A24 | test | CREATE `tests/unit/test_pat_matrix.c` (bool, enum with payload, nested, tuple, `Option(bool)`, `u8` full cover by two ranges, guards, or-patterns, `default`/`_`, non-exhaustive foreign enum, void payload arity) | A12, A13 | `make -C compiler test-unit ONLY=test_pat_matrix` |
| A28 | test | CREATE `tests/unit/test_cterm_arith.c` (`N+1 == 1+N`, `2*N - N == N`, `(N+1)*2 == 2*N+2`, `N/2` neutral and equal only to itself, folding `3+4`, overflow and `/0` errors, `R-1` with `R` a const param) | A03, A27 | `make -C compiler test-unit ONLY=test_cterm_arith` |
| A25 | review | review of `types.h` against Interfaces, requirements 1–6 and spec §4, §6.1, §9.8; fixes are added at run time | A15–A24, A28 | `make -C compiler test` |
| A26 | review | review of `pat_*.c` against control-flow.md §2, §8.4, Q121, Q173; fixes at run time | A23, A24 | `make -C compiler test` |

Critical path of the stage: A01 → A02 → A11 → A22 (and A01 → A12/A13 → A24 beside it).

### Stage M3b: typer spine

Pool: 6 workers. Needs M2d merged (HIR, resolver, demand, plugins, prelude loader and `wk_get`, CLI rows, `ct_eval_u64`; M2d includes M2a and M2b) and M3a merged. Width: scaffold 4, code-1 15, code-2 17, test 12, review 2. 50 tasks.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| B01 | scaffold | CREATE `src/sema/tc.h` (Tc, Expect, PlaceCx, scopes, the dispatch tables `TcRow` and the named slots `let_pat`/`deref_adjust`, every `check_*` of M3b with its signature, `tc_err`, `tc_coerce`; `Tc.no_effect`, `tc_resolve_typeof`, `enum_check_decl`, `enum_disc_of`, `lifetime_use_check`, `tc_vec_binop`, `tc_vec_unop`, `vec_method_lookup` for the proposal files B43–B46), `src/sema/hir_core.h`, `src/sema/typeck.h` (`typeck_plugin`), `src/sema/stub_c.c`, `src/sema/stub_d.c` (empty `tc_rows_c[]`/`tc_rows_d[]`; unfilled slots report E399) | M3a, M2d | `make -C compiler` |
| B02 | scaffold | EDIT `src/driver/pipeline.c`: one `typeck` Stage row after M2's `check` row naming `typeck_plugin` (M3's one designated driver task; no flag rows: M2 provides `--dump-hir`, `--prelude`, `--stop-after`); if M2's `SemaHooks` lacks a dump printer field, EDIT `src/sema/sema.h` to add `dump_hir` (cross-milestone edit, index rule 8) | M3a, M2d | `make -C compiler` |
| B38 | scaffold | CREATE `tests/unit/tyfix.h`: unit-test fixture (`tyfix_new()` builds a `TyCtx` with a fake `TyHost`, a stub `WellKnown` and common types; header-only) for M3 and later milestones' unit tests (M4, M5, M9) | M3a | `make -C compiler` |
| B03 | scaffold | CREATE `tests/typer_prelude.sc`: `include`s M2's `prelude/core.sc` skeleton and adds only the requirement operations and integer-method intrinsics M3's tests need (`Copy`, `Zeroable`, `Integer`, `Drop`, `ErrFrom`, `PartialEq`, `PartialOrd`, `Index*`, `AsSlice*`, `AsStr`, `Deref*`, `Iterator`, `IntoIter`); documented as replaced by M4's `prelude/*.sc`. EDIT `tests/lib/mode.sh`: mode `typeck` (M2's `check` without `--stop-after`; M3's one designated mode task) | M3a, M2d | `make -C compiler` |
| B04 | code-1 | CREATE `src/sema/tc.c`: Tc lifecycle, scope stack of locals, `tc_err`, error suppression, `tc_require_zeroable`, `tc_require_plain`; `tc_param_route` (calls `TcGenHooks.param_use` when an operand is `TY_PARAM` or a borrow of one); the default `TcGenHooks` table (E399) and `tc_set_gen_hooks`; the dispatch-table defaults (E399 for slots M3c/M3d fill); `tc_set_genv`/`tc_genv`; `tc_set_dyn_hooks`; `tc_register_ext` table; `tc_register_other` table (by AST kind, for `HX_OTHER`); `tc_set_const_ctor` | B01 | `make -C compiler` |
| B05 | code-1 | CREATE `src/sema/ty_elab.c`: `HirTy` to `Type` (paths, applied ADTs with argument-count check, arrays through `CtHost`, tuples, function types, `T or E`, holes, aliases; `HT_TYPEOF` through `tc_resolve_typeof`; const arithmetic in lengths and const arguments through `cterm_arith`) | B01 | `make -C compiler` |
| B06 | code-1 | CREATE `src/sema/ty_ctor.c`: builtin constructor table (`own ref mut ptr gc slice slice_mut str const`, and `vec(T, N)`/`mask(N)` found through M2's `prelude_prim`, E330), prefix and borrow sugar results, E315, E319, E308 on constructor arguments, `TcGenHooks.ctor_dyn` for `dyn_*` | B01 | `make -C compiler` |
| B07 | code-1 | CREATE `src/sema/sig.c`: function, method and foreign signatures; omitted types and holes as scheme variables (D6), callee typed on demand before its first caller, E305 after `infer_finish`, explicit-signature rule for `pub`/`extern` | B01 | `make -C compiler` |
| B08 | code-1 | CREATE `src/sema/adt_host.c`: `TyHost` over HIR items (fields, variants, flags from pragmas, `ADF_GC_CARRYING` for `Dyn`/`DynList`/`DynMap` of the toolchain's `std/dyn`, `ADF_HELD` for the prelude's `Held`, `enum_underlying`/`variant_disc` from M2's `en.underlying`/`variant.disc`, void-payload erasure, argument substitution via `ty_subst`) | B01 | `make -C compiler` |
| B09 | code-1 | CREATE `src/sema/item_ty.c`: struct/enum/union/alias/const/var item types; `DK_TEST` items skipped unless `HirUnit.test_mode`; through M2's `demand(def, NEED_TYPE)` (no own cycle detection; E606 is M2's), field `void` E319, global `Zeroable` E301, method-vs-field name clash; calls `enum_check_decl` and `lifetime_use_check` on every struct/enum before generic items go to `TcGenHooks.check_item` | B01 | `make -C compiler` |
| B10 | code-1 | CREATE `src/sema/hir_core.c`: core builders, `hir_zonk`, `hir_verify_core` | B01 | `make -C compiler` |
| B11 | code-1 | CREATE `src/sema/check_expr.c`: dispatch table over `HirExprKind` (`HX_*`) and core kinds, `check_expr`, place-context propagation, use-mode recording (D7); kinds >= `HK_EXT_BASE` go to the `tc_register_ext` table and `HX_OTHER` to the `tc_register_other` table (unregistered: E399); `DynHooks.omitted` consulted for omitted local annotations | B01 | `make -C compiler` |
| B12 | code-1 | CREATE `src/sema/coerce.c`: `tc_coerce` with the closed `CO_*` list; calls `DynHooks.coerce` first when installed | B01 | `make -C compiler` |
| B13 | code-1 | CREATE `src/sema/lit.c`: literal typing from M2's `HirLit` (int/float variables, `OB_INT_RANGE`, negative literal, char, string, raw string, duration, `null`); float constant initializers through `ct_fold_float` | B01 | `make -C compiler` |
| B14 | code-1 | CREATE `src/sema/prelude_wk.c`: `WellKnown` filled through M2's `wk_get`; missing name is an internal error naming it | B01 | `make -C compiler` |
| B15 | code-2 | CREATE `src/sema/ops_un.c`: `-`, `!`, `~`; `TY_PARAM` operand through `tc_param_route`; `TY_VEC`/`TY_MASK` operands through `tc_vec_unop`; `DynHooks.unary` first when installed | B01 | `make -C compiler` |
| B16 | code-2 | CREATE `src/sema/ops_bin.c`: arithmetic, bitwise, shift, `&&`/`||`, pointer arithmetic flag, literal zero divisor and `MIN / -1`; `TY_PARAM` operands through `tc_param_route`; `TY_VEC`/`TY_MASK` operands and vector comparisons through `tc_vec_binop`; `DynHooks.binary` first when installed | B01 | `make -C compiler` |
| B17 | code-2 | CREATE `src/sema/cast.c`: `as` through `cast_class`, E314, unsafe flags; `as` on an enum with discriminants gives `enum_disc_of` (Q200) | B01 | `make -C compiler` |
| B18 | code-2 | CREATE `src/sema/borrow.c`: `&x`, `^x`, `*p` types by the Q122 table, E003, temporaries for non-place operands; borrow origin `BO_*` on every `HK_BORROW_CORE`; the `Deref`-type rows call the `deref_adjust` slot (filled by M3d); `*p` on a `TY_PARAM` through `tc_param_route` | B01 | `make -C compiler` |
| B19 | code-2 | CREATE `src/sema/agg.c`: tuple expressions, tuple fields and E307, array literals with `..` (Q164, Q44), `.len` | B01 | `make -C compiler` |
| B20 | code-2 | CREATE `src/sema/strukt.c`: struct literals, `T{}`, field access, privacy E204, `HasField` obligation; field access on `TY_PARAM` through `tc_param_route`; `DynHooks.field` first when installed | B01 | `make -C compiler` |
| B21 | code-2 | CREATE `src/sema/variant.c`: variant construction, unit variants, prelude names, void payload | B01 | `make -C compiler` |
| B22 | code-2 | CREATE `src/sema/stmt.c`: `const`/`var` with simple binders (destructuring calls the `let_pat` slot, filled by M3c), expression statements, `return`, `defer`, `defer (e)` with the jump-out check (E300, R3-9), blocks and tail rules | B01 | `make -C compiler` |
| B23 | code-2 | CREATE `src/sema/loop.c`: `while`, C-style `for`, labels, `break`/`continue` | B01 | `make -C compiler` |
| B24 | code-2 | CREATE `src/sema/call.c`: calls of items, function values and closure values, arity and argument coercion, E308, diverging calls (Q149), `TcGenHooks.call` for generic callees and callees with free scheme variables (D6); `DynHooks.call` first when installed | B01 | `make -C compiler` |
| B25 | code-2 | CREATE `src/sema/assign.c`: assignment and compound assignment to non-index places, `^`-writes through `ref` and writes through `ptr(const(T))` also in `unsafe` (E003, Q120); other write-through-shared cases are M5 | B01 | `make -C compiler` |
| B26 | code-2 | CREATE `src/sema/ctl_if.c`: `if`/`else if` as statement and value, condition `bool`, branch unification, diverging branches | B01 | `make -C compiler` |
| B27 | code-2 | CREATE `src/sema/body.c`: per-body driver (params in scope, result expectation, `Infer` lifecycle, solve, finish, zonk) | B01 | `make -C compiler` |
| B28 | code-2 | CREATE `src/sema/unit.c`: `sema_check_unit`, item order, generic items through `TcGenHooks.check_item`, `tc_check_fn_body` (one body, honours `tc_genv`), `typeck_plugin` install (TyCtx/Tc creation in `sema_new`, `sema_set_hooks` with re-entrant `item_type`/`expr_width`, `hir_dump_typed` as dump printer), `hir_verify_core` call | B01 | `make -C compiler` |
| B29 | code-2 | CREATE `src/sema/hir_tydump.c`: `hir_dump_typed` in the format of "Typed HIR dump"; `hir_dump_register_ext` table for extension kinds (`ext#N` when unregistered) | B01 | `make -C compiler` |
| B30 | code-2 | CREATE `src/sema/path_expr.c`: paths as values (local, item, const, global, fn as value, variant as value), type or module used as a value (E308), builtin used as a value | B01 | `make -C compiler` |
| B43 | code-1 | CREATE `src/sema/typeof.c`: `tc_resolve_typeof` (Requirement 50: no-effect check of the operand, exact result, elided regions, E323, E324 with the `pub`/field context passed by `ty_elab`, E325 for in-progress parameter types, in-place replacement of `HT_TYPEOF`) | B01 | `make -C compiler` |
| B44 | code-1 | CREATE `src/sema/enum_repr.c`: `enum_check_decl` (E326–E329, E327 for `= e` on a payload variant without `: T`, range by the underlying type's C99 range) and `enum_disc_of` (Requirement 51) | B01 | `make -C compiler` |
| B45 | code-1 | CREATE `src/sema/lifetime_use.c`: `lifetime_use_check` (E332 for a lifetime parameter that no field or payload type uses, directly or through `Held`; Requirement 53) | B01 | `make -C compiler` |
| B39 | code-1 | CREATE `src/sema/layout_ops.c`: `tc_layout_ops` (the `layout_ops.h` struct over `Type` and `TyHost`: kind, prim, elem, array length, fields, variants, pragmas, `pragma(align)`) | B01 | `make -C compiler` |
| B46 | code-2 | CREATE `src/sema/vec_ops.c`: `tc_vec_binop`/`tc_vec_unop` (lane-wise rules and comparisons to `mask`), `vec_method_lookup` with the method table of Requirement 52 (`shuffle` indices through `ct_eval_u64`, E331; unchecked forms flagged `needs_unsafe`) | B01 | `make -C compiler` |
| B31 | test | CREATE `tests/types/` (`mode`, 12+ files: primitives, `c_*` distinctness, literals and E313, `as` rows and E314, E315, E319, `str`/`char`/`null`, golden dumps) | B04–B17, B28, B29 | `sh compiler/tests/run.sh types` |
| B32 | test | CREATE `tests/ops/` (arithmetic, bitwise, shifts, logical, mixed types E300, borrow expressions and Q122 table, E003, deref of builtin pointers, zero divisor) | B15, B16, B18, B28, B29 | `sh compiler/tests/run.sh ops` |
| B33 | test | CREATE `tests/aggregates/` (tuples and E307, arrays Q164/Q44, structs, E204, E301, enums and variants, Option/Result use, void payload, plain enum `as`) | B19–B21, B28, B29 | `sh compiler/tests/run.sh aggregates` |
| B34 | test | CREATE `tests/flow/` (calls and arity, diverging calls Q149, `if` as value, loops and labels, `return`, `defer (e)`, blocks and tails §8.2) | B22–B27, B28, B29 | `sh compiler/tests/run.sh flow` |
| B35 | test | CREATE `tests/infer/` (omitted types the body determines (D6), holes, E305, E311, E312, defaulting, order independence of two inference orders, three errors in one function) | B04–B30, B43–B46 | `sh compiler/tests/run.sh infer` |
| B40 | test | CREATE `tests/unit/test_layout_ops.c` (every `LayoutTypeOps` entry over primitives, arrays, structs, enums with payloads, tuples, `pragma(packed)`/`align`; uses `tyfix.h`) | B39, B08, B38 | `make -C compiler test-unit ONLY=test_layout_ops` |
| B41 | test | CREATE `tests/unit/test_tc_hooks.c`: each hook is reached: `TcGenHooks.param_use` from unary, binary, field and deref checks, `tc_check_fn_body` with a `genv`, the param oracle, `DynHooks` unary/binary/field/call/coerce, an extension kind registered with `tc_register_ext` (uses `tyfix.h`) | B04, B11, B12, B15, B16, B18, B20, B24, B28, B38 | `make -C compiler test-unit ONLY=test_tc_hooks` |
| B42 | test | CREATE `tests/demand/` (mode `typeck`): a type demanded from a `when` condition and from an array length during M2's pass 1, `expr_width` re-entrancy, E606 over a cycle between an item type and a compile-time call, a const initializer typed outside `sema_check_unit`'s order | B09, B13, B28 | `sh compiler/tests/run.sh demand` |
| B47 | test | CREATE `tests/typeof/` (`// q: Q199`): locals, signatures and fields with `typeof`, exact ownership kept, `typeof(^x)` without a loan in the dump, E323, E324 in a `pub` signature and a field, E325 between two parameters | B05, B43, B28, B29 | `sh compiler/tests/run.sh typeof` |
| B48 | test | CREATE `tests/enumrepr/` (`// q: Q200`): `: u8` with sparse values, implicit `+1`, `c_int` and an alias as `T`, `as` giving the discriminant, Zeroable iff a 0 discriminant, payload enum with `: u16`, E326, E327 (both forms), E328, E329 | B08, B09, B17, B44, B28 | `sh compiler/tests/run.sh enumrepr` |
| B49 | test | CREATE `tests/vec/` (`// q: Q202`): `vec(f32, 8)`, `vec(i32, 4)`, `mask(4)` as types, lane-wise ops, comparisons to `mask`, shifts, E330 (`vec(bool, 4)`, `vec(f32, 3)`, `vec(i8, 128)`), Copy and Zeroable in dumps | B06, B15, B16, B46, B28, B29 | `sh compiler/tests/run.sh vec` |
| B50 | test | CREATE `tests/lifetime_use/` (`// q: Q205`): a struct and an enum with a used and an unused lifetime parameter (E332), use through a field `ref(a, T)` | B09, B45, B28 | `sh compiler/tests/run.sh lifetime_use` |
| B36 | review | review of dump format and hir_core contract against requirement 37, 38, and of B43–B46 against requirements 50–53 | B31–B35, B42, B47–B50 | `make -C compiler test` |
| B37 | review | review of operators, casts, borrows against §4.8, §7.1, §7.2 | B31–B35, B47–B50 | `make -C compiler test` |

Critical path of the stage: B01 → B11/B28 → B29 → B31..B35.

### Stage M3c: patterns, match, closures, builtins (parallel with M3d)

Pool: 5 workers. Needs M3b and M2c merged (C17's multi-unit tests import through interfaces). Width: scaffold 1, code 13, code-2 1, test 7, review 2. 24 tasks.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| C01 | scaffold | CREATE `src/sema/closure.h` (capture set, capture modes), `src/sema/pat_int.h` (`PatCx`, `BindMode`, binder list) | M3b | `make -C compiler` |
| C02 | code | CREATE `src/sema/pat_check.c`: dispatch, wildcard, binding, literal, range, tuple, binding-mode peeling by scrutinee type | C01 | `make -C compiler` |
| C03 | code | CREATE `src/sema/pat_variant.c`: variant patterns (qualified, prelude names, void payload `Ok()`), arity, unit variant versus binding | C01 | `make -C compiler` |
| C04 | code | CREATE `src/sema/pat_struct.c`: struct patterns, `..`, private-field E204 | C01 | `make -C compiler` |
| C05 | code | CREATE `src/sema/pat_or.c`: or-pattern binding-set and type equality, binding collection into the scope | C01 | `make -C compiler` |
| C06 | code | CREATE `src/sema/pat_dpat.c`: typed pattern to `DPat`, arm assembly, `pat_analyze` result to E302/E303/E322 with notes | C01 | `make -C compiler` |
| C07 | code | CREATE `src/sema/match.c`: `match` as statement and value, scrutinee place context, guards, arm unification, `default` rules (Q121) | C01 | `make -C compiler` |
| C08 | code | CREATE `src/sema/let_pat.c`: destructuring `const`/`var` (tuple binders, whole-pattern type, irrefutability, Zeroable E301 for missing initializer) | C01 | `make -C compiler` |
| C09 | code | CREATE `src/sema/capture.c`: free-variable analysis of a typed closure body with use modes | C01 | `make -C compiler` |
| C10 | code | CREATE `src/sema/closure.c`: literals, kind selection, capture list validation (E014, E018), E016, parameters from expected type, `box`/`gc.new` context | C01 | `make -C compiler` |
| C11 | code | CREATE `src/sema/builtin_tab.c`: builtin name table (arity, argument kinds, rule id) and dispatch | C01 | `make -C compiler` |
| C12 | code | CREATE `src/sema/builtin_alloc.c`: `box`, `box_zeroed`, `try_box*`, `free`, `unbox`, `drop`, `gc.*`; Zeroable E301 | C01 | `make -C compiler` |
| C13 | code | CREATE `src/sema/builtin_misc.c`: `swap`, `replace`, `take`, `raw_ptr` (E306), `get_unchecked*`, `volatile_*`, `trap`, `unreachable` | C01 | `make -C compiler` |
| C14 | code | CREATE `src/sema/builtin_ty.c`: `sizeof`/`alignof` typing (E608, E609), plain-enum `E.from_int` (Q127; matches discriminants through `enum_disc_of` when the enum has them, Q200) | C01 | `make -C compiler` |
| C24 | code-2 | DELETE `src/sema/stub_c.c`; CREATE `src/sema/reg_c.c`: `tc_rows_c[]` listing the M3c checkers (patterns, `match`, the `let_pat` slot, closures, builtins) | C02–C14 | `make -C compiler` |
| C15 | test | CREATE `tests/patterns/` (all pattern forms, binding modes, struct privacy, or-pattern binding mismatch, void payload) | C02–C08, C24 | `sh compiler/tests/run.sh patterns` |
| C16 | test | CREATE `tests/exhaust/` (E302 lists, E303 warning, `_` vs `default` Q121, integer ranges, nested, tuples, guards) | C06, C07, C24 | `sh compiler/tests/run.sh exhaust` |
| C17 | test | CREATE `tests/nonexh/` (multi-unit directories: E322 and the same match accepted inside the declaring unit, Q173) | C06, C07, C24 | `sh compiler/tests/run.sh nonexh` |
| C18 | test | CREATE `tests/matchval/` (match and if as values, divergence, void value blocks, branch mismatch) | C07, C24 | `sh compiler/tests/run.sh matchval` |
| C19 | test | CREATE `tests/closures/` (kinds, captures, E014, E016, E018, `box` closures, capture-free literal as function pointer, call through closure value) | C09, C10, C24 | `sh compiler/tests/run.sh closures` |
| C20 | test | CREATE `tests/builtins/` (one ok and one err per builtin of C11–C14; `from_int` on an enum with sparse discriminants, `// q: Q200`) | C11–C14, C24 | `sh compiler/tests/run.sh builtins` |
| C21 | test | CREATE `tests/copyzero/` (use mode in dumps for Copy and `pragma(no_copy)`, Zeroable sites E301, tuples and arrays) | C08, C12, C24 | `sh compiler/tests/run.sh copyzero` |
| C22 | review | review of exhaustiveness diagnostics and Q173 behaviour | C15–C21 | `make -C compiler test` |
| C23 | review | review of closure typing against §4.6, §7.6, §9.5, Q84, Q123 | C15–C21 | `make -C compiler test` |

Critical path: C01 → C06/C07 → C24 → C16/C17 → C22.

### Stage M3d: sugar, methods, level-0 satisfactions, examples (parallel with M3c)

Pool: 5 workers. Needs M3b merged. Width: scaffold 1, code 12, code-2 1, test 8, review 2. 24 tasks (`print.sc`/`print-types.sc` moved to M3e task E08 because they need M2e). Tests in this stage avoid `match` with general patterns and use only identifier or `_` binders in `or else (e)` (full patterns are covered by M3e's recovery corpus once M3c is merged).

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| D01 | scaffold | CREATE `src/sema/sugar.h` (adjustment list `Adj`, receiver table row type, `RecvForm`, `SelfMode`) | M3b | `make -C compiler` |
| D02 | code | CREATE `src/sema/autoderef.c`: resolution order of Q155, built-in steps, at most one `Deref` step | D01 | `make -C compiler` |
| D03 | code | CREATE `src/sema/deref_adj.c`: `&g`, `^g`, `*g` through `Deref`/`DerefMut`; the `deref_adjust` checker for its dispatch slot | D01 | `make -C compiler` |
| D04 | code | CREATE `src/sema/adjust.c`: the receiver table of §6.7 as data plus `recv_adjust`; each cell holds the adjustment node or the error code and the reporting milestone (Requirement 30) | D01 | `make -C compiler` |
| D05 | code | CREATE `src/sema/method.c`: method call lookup (aliases, `gc`/`str` constructors, `vec`/`mask` receivers and `vec(T, N).splat` through `vec_method_lookup`, field-before-method Q128, visibility, `drop` by name), rewrite to the qualified call; `TY_PARAM` receiver through `tc_param_route`; `DynHooks.method` first when installed | D01 | `make -C compiler` |
| D06 | code | CREATE `src/sema/index.c`: `x[k]` value/shared/exclusive contexts, built-in array/slice/str, library `Index*`, constant bounds; `TY_PARAM` base through `tc_param_route`; `DynHooks.index` first when installed, with the assignment-target flag (nested writes too) | D01 | `make -C compiler` |
| D07 | code | CREATE `src/sema/index_set.c`: `x[k] = e`, `IndexSet`/`get_mut` forms, compound assignment on index places | D01 | `make -C compiler` |
| D08 | code | CREATE `src/sema/range_idx.c`: range indexing, base rule Q139, E306, `AsSlice*`/`AsStr`, constant ranges | D01 | `make -C compiler` |
| D09 | code | CREATE `src/sema/cmp.c`: comparisons: primitive inline (no ordering on `bool`, R3-5), Q140 `HK_REQCALL` with swap/negate and temporaries | D01 | `make -C compiler` |
| D10 | code | CREATE `src/sema/sugar_try.c`: `?` (Option, Result, Q126 conversion, Q169 compare first, `Result(void, E)`) | D01 | `make -C compiler` |
| D11 | code | CREATE `src/sema/sugar_or.c`: `or` and `or else` | D01 | `make -C compiler` |
| D12 | code | CREATE `src/sema/sugar_for.c`: built-in `for` forms and the iterator rewrite with the Q185 query; `TY_PARAM` iterable through `tc_param_route` | D01 | `make -C compiler` |
| D13 | code | CREATE `src/sema/sat_simple.c`: level-0 `SatHost` over non-generic `satisfy` items, installed by `tc_init` as the default (M4 replaces it with `tc_set_sat_host`) | D01 | `make -C compiler` |
| D24 | code-2 | DELETE `src/sema/stub_d.c`; CREATE `src/sema/reg_d.c`: `tc_rows_d[]` listing the M3d checkers and the `deref_adjust` slot | D02–D13 | `make -C compiler` |
| D14 | test | CREATE `tests/methods/` (every cell of the §6.7 receiver table with dumps, alias lookup, `gc.new`, E300 naming the declared mode, `drop` by name) | D02–D05, D24 | `sh compiler/tests/run.sh methods` |
| D15 | test | CREATE `tests/index/` (array/slice/str indexing, user `Index*` types through `satisfy` items, range indexing, E306, constant out-of-range, compound assignment) | D06–D08, D13, D24 | `sh compiler/tests/run.sh index` |
| D16 | test | CREATE `tests/cmp/` (primitive comparisons, `<` on `bool` is E505, no `str == str` (Open question 4), user `PartialEq`/`PartialOrd`, evaluation order and temporaries in dumps, `>` swap, E505) | D09, D13, D24 | `sh compiler/tests/run.sh cmp` |
| D17 | test | CREATE `tests/result/` (`T or E`, `?` on Option and Result, `ErrFrom` conversion through a `satisfy` item, identical-type case without lookup, `or`, `or else`, void results, the Option/Result mixing error) | D10, D11, D13, D24 | `sh compiler/tests/run.sh result` |
| D18 | test | CREATE `tests/forloop/` (range, array, slice, `str`, `^s`, user `Iterator` and `IntoIter` types through `satisfy` items, forwarding through `mut`, E505) | D12, D13, D24 | `sh compiler/tests/run.sh forloop` |
| D20 | test | CREATE `tests/desugar/` (one golden dump per sugar form, for the reader of M5; includes labelled `for` with `break`/`continue`) | D09–D12, D24 | `sh compiler/tests/run.sh desugar` |
| D23 | test | CREATE `tests/unit/test_tc_hooks_sugar.c`: `TcGenHooks.param_use` reached from method, index and `for`; `DynHooks` method and index (uses `tyfix.h`) | D05, D06, D12, D24 | `make -C compiler test-unit ONLY=test_tc_hooks_sugar` |
| D25 | test | CREATE `tests/vecmethods/` (`// q: Q202`): `splat`, `select`, `load`/`store`, `load_unchecked` outside `unsafe` flagged in the dump, `shuffle` with constant indices and E331 (run-time index, out of range), `to_array`, `reduce_add`, `reduce_add_ordered`, `fma`, `min`/`max`, `mask.all`/`any` | D05, D24 | `sh compiler/tests/run.sh vecmethods` |
| D21 | review | review of Q140, Q139, Q155 against the dumps | D14–D18, D20, D23, D25 | `make -C compiler test` |
| D22 | review | review of `?`/`or`/`for` against errors.md §2, §8.5, Q85, Q126, Q169, Q185 | D14–D18, D20, D23 | `make -C compiler test` |

Critical path: D01 → D13 → D24 → D17/D18 → D22.

### Stage M3e: close-out

Pool: 3 workers. After M3c, M3d and M2e are merged. Width: code 5, test 2, review 1. 8 tasks (below the usual 10; may be executed by the orchestrator directly).

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| E01 | code-1 | EDIT `src/sema/tc.c`: an unfilled M3c/M3d dispatch slot becomes an internal abort (every slot is filled by `reg_c.c`/`reg_d.c`); E399 stays only for the `TcGenHooks` defaults and unregistered extension kinds | M3c, M3d | `make -C compiler` |
| E02 | code-1 | CREATE `docs/typer.md` (pipeline, hook list for M4, M9, M10 (`tc_set_gen_hooks`, `tc_set_sat_host`, `tc_set_dyn_hooks`, `tc_register_ext`, the `typeck` plugin), dump format, use modes, how to add a construct) | M3c, M3d | `make -C compiler` |
| E03 | code-1 | EDIT `docs/spec-issues.md`: append every item of "Open questions" with the reading implemented | M3c, M3d | `make -C compiler` |
| E04 | code-1 | CREATE `tests/qrows.d/m3.txt` (the only M3 waiver file): `Qn due M3` for every row of Requirement 39 and for Q199, Q200, Q202 (`Q205 due M5`: `Held` loans and variance are M5's), `Qn n/a` rows with no typer effect and `Qn due Mk` rows whose tests arrive later | M3c, M3d | `STRICT=1 DUE=M3 make -C compiler qcheck` |
| E05 | code-1 | EDIT `docs/architecture.md`: typer section and the hook-registration table | M3c, M3d | `make -C compiler` |
| E06 | test | CREATE `tests/recovery/` (one function with several independent errors per construct class, errors inside `?`, patterns and closures; exactly the listed diagnostics, no cascades) | E01 | `sh compiler/tests/run.sh recovery` |
| E08 | test | CREATE `tests/examples_typeck/` (mode `typeck`; distinct from M10h's `tests/examples/` manifest tree) with copies of `print.sc` and `print-types.sc` (using M2's shared stub `tests/lib/std/str.sc`) and `// dump: hir` goldens (Requirement 40) | E01, M2e | `sh compiler/tests/run.sh examples_typeck` |
| E07 | review | final review: requirements 1–55 checklist, `make -C compiler test` under GCC and Clang, ASan/UBSan | E06, E08 | `make -C compiler test` |

### Parallel width and pools

| Stage | Batch widths (scaffold / code / test / review) | Pool | Can run with |
|---|---|---|---|
| M3a | 1 / 9 + 5 / 11 / 2 | 6 | M1, M2 (and M0 gaps closed) |
| M3b | 4 / 15 + 17 / 12 / 2 | 6 | M2e, M4a |
| M3c | 1 / 13 + 1 / 7 / 2 | 5 | M3d, M4a |
| M3d | 1 / 12 + 1 / 8 / 2 | 5 | M3c, M4a |
| M3e | 0 / 5 / 2 / 1 | 3 | M4b |

Total 134 tasks (M3a 28, M3b 50, M3c 24, M3d 24, M3e 8). Stage prerequisites: M3a needs M0a, M0b; M3b needs M3a, M2d; M3c needs M3b, M2c; M3d needs M3b; M3e needs M3c, M3d, M2e. M4b needs M3d (decision R3-10). Maximum width in one batch: 17 (M3b code-2), run with a pool of 6, so about three rounds.

Adopted proposals (Q199, Q200, Q202, Q205) add A27–A28, B43–B50 and D25 and extend A02, A06, A08, A20, B01, B05, B06, B08, B09, B15–B17, C14, C20, D05, E04 and E07.

**Critical path of the milestone:** A01 → A02 → A11 → (M2d) → B01 → B11 → B28 → B29 → B31 → C06/C07 → C16 → C22 → E01 → E06 → E07.

## Open questions

Each goes to `docs/spec-issues.md` (task E03) with the reading implemented.

1. **E301 is used for two errors.** `language.md` §15.2 and §4.3a define E301 as "not Zeroable"; `errors.md` §2.2 says `?` mixing `Option` and `Result` is "a type error (E301)". **Decided (R2-5):** E300 with a distinct message for the `?` mix, E301 only for Zeroable; `errors.md` §2.2 is corrected.
2. **No code for these "compile error" sentences.** Implemented as E300 (type) with a distinct message: call arity; unknown or duplicate field in a struct literal; unknown field on a type; condition not `bool` (§8.3 "error"); `return` type mismatch; constant index or range out of bounds (§4.3); index of a zero-length array and range of one (Q35); literal zero divisor and `MIN / -1` (§4.1, §7.1); `-x` on an unsigned type; or-pattern alternatives binding different names or types (control-flow.md §2); a `void`-typed tail where a value is needed; `defer`/`defer (e)` body containing `return`/`break`/`continue`/`?` (control-flow.md §1); holes `_` in `pub` signatures, fields, laws and globals (type-inference.md §2); a top-level `const` whose type is not `Sync` (§6.4, M9 owns the check); receiver-form errors for cells §6.7 does not list (Requirement 30); `drop` called by name (§9.8); `default` not last or with a guard (Q121; reported by M3, M1 does not check it); a run-time value in an array length (§4.3, suggestion `[]T`); `ref a i32` written without parentheses (§4.2 suggestion error); `match` on `own(T)` (question 6). **Decided (R2-5, R3-9):** E300 with a distinct message for each; the jump out of a `defer` body is M3's; allocating real codes is logged as a spec change.
3. **Field and method of one name** (§6.7): "error at the method declaration naming the field", no code. Implemented: E201 (name declared twice) at the method.
4. **`==` on `str`.** §4.4 (Q35) says `==` is not defined on `str`; §7.1 (Q140) says the prelude satisfies `PartialEq` for `str`, slices, arrays and tuples. Implemented: no built-in `==`; `str == str` goes through `PartialEq` and is E505 until a satisfaction exists.
5. **Unreachable arms and unreachable code.** No code or lint is specified for an arm that can never match; §8.2 says "a warning" for code after a diverging call. Reconciled: the lint `unreachable_code` is owned by M5 (it adds the lint row and reports code after a diverging call on the CFG). M3 records `PatResult.unreachable` on the typed `match` node; M5 reports those arms under the same lint. M3 emits nothing.
6. **`match` on `own(T)`.** The binding mode for a scrutinee of type `own(T)` is not stated (control-flow.md §2 lists only value, `&s` and `^s`). Implemented: E300 asking for `match &x` or `match ^x`. **Decided (R2-7):** keep.
7. **Closure literal kind without context.** §7.6 says the closure kind fixes the capture modes but not where the kind comes from when no type is expected (`const f = (x) => x + n;`). Implemented: shared `ref(a, fn)` unless the body writes or `^`-borrows a captured place, then `mut(a, fn)`; `box`/`gc.new` context gives `own`/`gc`. **Decided (R2-7):** keep.
8. **Does `unsafe` belong to a function type?** `unsafe fn` is a declaration marker (§6.3, §13.3); a pointer to one has the same `Type`, so a call through such a pointer cannot be flagged unsafe. Implemented: not part of the type; the flag is recorded only for calls that name the declaration.
9. **Recursive struct by value** (`struct S { s: S }`) is not rejected anywhere in the spec (the prototype's `by_value_has` did). **Decided (R2-6):** it is an error; E300 "infinite size" at the declaration until a code is allocated (logged as a spec change).
10. **Method call on an unresolved integer literal** (`5.checked_add(3)`): method lookup needs a concrete receiver type, and defaulting happens at the end of the body. Implemented: a `HasMethod` obligation stuck on `VK_INT` is retried after defaulting to `i32`.
11. **E308 on builtins.** `box_zeroed(T)` takes a type and `box(e)` a value (§13.1); `sizeof` takes a type by grammar. Implemented: E308 for `box_zeroed(x)` with `x` a variable and for `box(i32)`; `spec/language.md` §4.2 "Types as arguments" only describes user callees.
12. **Per-site regions.** D2 keeps one elided region in M3 and leaves region variables to M5; if M4 needs region variables for generic function instantiation (`a: lifetime` parameters inferred at calls, §9.3) it must add them through `region_named` at the call, not in `types.h`.
13. **Alias names in diagnostics.** The parent plan says aliases are "kept for printing"; the spec says diagnostics print the canonical form. Implemented: canonical form only.
14. **Missing return on some path** (§8.7) is checked by M5 over the CFG together with E019; the code is unspecified (parent M5 should assign E300 or a new code).
15. **`for x in e` element mode.** §8.5 says `x` is a copy "when the element type is `Copy`, and `ref(_, T)` otherwise" for arrays, slices and `str`, while the iterator form consumes. For an array *value* (not a place) that is not `Copy` the loop would have to move elements out; implemented: E300 asking for `&e` (provisional code, R3-9).
16. **`void` is Copy and Zeroable** (Requirement 6). §9.8's Copy list says "every primitive" and §6.1's Zeroable list does not name `void`; implemented as Copy and Zeroable because `void` has no value to copy or zero.
17. **`<` on `bool`.** **Decided (R3-5):** `bool` has no `PartialOrd`/`Ord`; `<` on `bool` is E505 through the Q140 rewrite.
18. **`Held` and `Zeroable`.** Q205 says `Held` has no data and is not `Copy`; it does not say whether it is `Zeroable`. Implemented: `Zeroable` (a zeroed value of a type with no data is that value), so structs holding a `Held` field stay `Zeroable` when their other fields are.
19. **`vec`/`mask` methods are typed by M3's built-in table** (`vec_methods`), not by prelude declarations: they are generic over lane type and count, and M3 types them without M4. M4's prelude declares no `vec` methods.
