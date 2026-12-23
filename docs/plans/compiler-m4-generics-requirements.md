# PRD: Craft compiler M4, generics and requirements: generic items checked once, requirement tables, coherence, dispatch, trait objects, the real prelude

Status: draft
Workspace: existing (`compiler/` on master; M0 base layer present; M0 scaffold and M1–M3 planned; reconciled with the M0–M3 plans and reviews R1–R5, 2026-12-07)
Parent: docs/plans/safec-compiler.md (milestone M4)
Depends on: docs/plans/compiler-m0-scaffold.md (runner, `diag_note`, `base/codes.h`, `vec.h`/`map.h`, driver tables); docs/plans/compiler-m1-front-end.md (parser, `--parse-only`); docs/plans/compiler-m2-resolve-modules-ct.md (`hir.h`, `wk_get`, `prelude_load`, `.sci` registry, `SemaPlugin`); docs/plans/compiler-m3-core-types.md (`types.h`, `typer.h` with `TcGenHooks`/`tc_set_gen_hooks`, `SatHost`, `ParamOracle`, `hir_core.h`, desugaring of operators, indexing, `for`, `Deref`); docs/plans/compiler-m5-sir-borrowck.md (elision and the lifetime half of B.5, `Send`/`Sync` structure, region constraints)
Related: spec/generics.md §1–§5; spec/rules.md §B.3, §B.5, §B.9, §G.4.0, §H.1–§H.8; spec/language.md §6.7, §7.1, §7.2, §8.5, §9.8, §9.9, §13.1, §13.2, §15.2, Annex A rows Q71 Q77 Q85 Q93 Q94 Q95 Q97 Q98 Q99 Q100 Q109 Q126 Q135 Q136 Q138 Q139 Q140 Q147 Q154 Q155 Q156 Q175 Q178 Q179 Q184 Q185; spec/type-inference.md §2–§6; spec/grammar.md §2.2–§2.5; spec/lib/vec.md, hash.md, map.md (only the satisfactions and requirements the stubs need); spec/examples/map.sc; spec/dyn.md (only to keep trait objects and `Dyn` apart)

## Problem

The prototype has no generics at all. `experiments/prototype/src/types.c` (324 lines) has no type parameter variant; `check.c` rejects `requirement`, `satisfy` and generic parameters through `ast_gate`, and the AST keeps only parse nodes (`I_REQ`, `I_SATISFY`, `I_GENERICS`, `I_WHERE`, `I_CONSTRAINT`, `src/ast.h` lines 93–104). Nothing carries over except those node shapes. Yet almost every library module and the prelude itself (`PartialEq`/`Ord` by borrow, `Iterator`/`IntoIter`, `Index*`, `AsSlice`, `Deref`, `Hash`, `Integer`) is written in them, and `spec/examples/map.sc` cannot be checked without them.

After M3 the compiler types non-generic code. M4 must add the part of the spec that was decided last and tested least:

- **Generics checked once (Q99).** A generic body is checked with each parameter abstract; an instantiation reports only E505/E500/G.5. That needs an assumption environment, an operation lookup that says E512, and a well-formedness check of every written type against the `where` of its declaration with narrow implied bounds (Q156).
- **Requirements and satisfactions.** Tables with prerequisites (Q94), operations with their own type parameters (Q175), lifetime elision in signatures (Q154), laws (parsed only), placement by the orphan rule with wrapper stripping (H.3, Q138), coherence by unification (H.2, Q97), determining requirements (Q85, Q95, Q155, Q139), dispatch by one-way matching (H.4) with the one non-fatal exception (§8.5, Q185).
- **Compiler-provided satisfactions and operator resolution.** `Copy`, `Zeroable`, `Integer`, plain-enum `PartialEq`/`Eq`; the satisfaction answers M3's lowering of `==`, `<`, indexing, `for` and `Deref` needs as soon as a program uses a non-primitive operand (M3 owns the lowering; M4 supplies the `SatHost`).
- **Trait objects (Q135, Q154).** Object safety, call modes, coercions, bounds and the vtable descriptor.
- **A real prelude.** `prelude/*.sc` is real Craft with intrinsic declarations (Q147), not a compiler table. It does not exist yet.

## Goal

At the end of M4 the compiler checks all of the above on real programs:

- Generic functions, methods, structs, enums, unions, aliases and satisfactions are collected, checked once at the definition, and every use is checked for constraints only. `safec --check` reports E505, E506, E507, E508, E512, E309, E308 and E321 with the spec's wording.
- The requirement and satisfaction tables, coherence check, dispatch and the instantiation table exist as a library other milestones call. M5 reads the vtable and Copy answers, M6 resolves each requirement operation at monomorphisation, M7 reads the retained laws, M8 calls the link-time coherence check.
- `compiler/prelude/*.sc` holds every prelude requirement and satisfaction named in generics.md §4 and language.md §13.1, and checks like any unit.
- Pass condition (parent plan): the E505, E506 and E507 suites pass, and `spec/examples/map.sc` type-checks against stub `std/vec` and `std/hash` written for the tests.

## Non-goals

- **No monomorphisation, mangling or C emission** (M6). M4 only interns instantiations (`InstTable`) and exports `Resolution` per requirement call so M6 can pick the bound function. The linkage rule of Q71 is not implemented.
- **No law checking, no contract refinement checking, no proof terms** (M7). Laws and `law` lines are parsed, name-resolved by M2, stored, and checked only for presence. `requires`/`ensures` of requirement operations are stored; whether a bound function's clauses refine them is not decided (Open question 6).
- **No borrow, move or drop checking** (M5). Where the spec puts a rule in §10, M4 hands it to M5: the `dyn_own` lifetime part of a coercion is recorded as an obligation (`gen_dyn_obligations`), `Send`/`Sync` structure is asked through `GenHooks.send_sync` (permissive until M5 installs it), and the lifetime half of the bound-function check (elision, equality up to renaming, Q154) is M5's over the pairs M4 records (`sat_pairs`).
- **No `safec test`, no `Dyn` runtime, no dynamic files** (M10). Trait objects are only the statically typed `dyn_*` constructors; `Dyn` (spec/dyn.md) is separate.
- **No library other than the prelude.** The stubs `std/vec` and `std/hash` of the tests have bodies of `unreachable();` and are not the library (parent Non-goals; the library is a separate plan after M6). `Hash` is a `std/hash` requirement, not a prelude one (Q156, Q175); the parent plan's M4 row is corrected accordingly.
- **`prelude/c99.sc`** (the C library table, language.md §13.3) is not M4: it belongs to the `cinclude` work of M2/M6.
- **No change to the spec by M4.** Gaps go to `compiler/docs/spec-issues.md` (Open questions). The spec edits the user decided (corrected `spec/examples/map.sc`, R3-1; the extended prelude unit list of modules-and-tooling §5, R3-3) are made by the orchestrator before M4 runs.

## Requirements

Numbers are local to M4. They refine parent Requirements 12–15 (and 11 for trait objects).

### Declarations and tables

1. Every generic item has a `Generics` record: `T: type`, `a: lifetime` (with `b: lifetime + a` outlives bounds, grammar §2.2) and `const n: T` parameters (T an integer, `bool` or `char` type), plus its `where` predicates `R(T1…Tn)`. `where T: R` is stored as `R(T)` (grammar §2.2 `constraint`, language §9.8). Applies to `fn`, methods (type-head parameters first, then the function's own, generics.md §1), `struct`, `enum`, `union`, `type` aliases, requirements, operations of requirements and satisfactions.
2. `where` on a `struct`, `enum` or `union` admits requirement constraints only. A proposition constraint or a lifetime-outlives constraint is an error at the declaration (Q156, generics.md §1). A generic `union` has no lifetime parameter and every type parameter occurs in a `Copy(T)` constraint of its `where` (generics.md §3, Q136); an instantiation of a generic union whose fields break the field rules is E505 naming the field (generics.md §3, Q136). The declaration-level code is E505, provisional (decision R3-2).
3. A requirement is recorded with its parameters, prerequisites (its `where`, acyclic, Q94), operations and laws. An operation keeps its receiver mode (`self: ref/mut/own(T)` or none, language §6.7), its own type, lifetime and `const` parameters and `where` (Q175), and its `requires`/`ensures` as unchecked syntax. Elided lifetimes stay `RG_ELIDED` in the stored signature: elision of requirement-operation signatures (Q154, borrow-checker.md §10.6) is M5's (`sig_elide`), not M4's.
4. Laws of a requirement (`law name(params) -> prop;`) are kept as opaque HIR with their name and parameter count. The prop expression is not type-checked in M4.
5. A satisfaction `satisfy[(params)] R(args) [where ...] { const op = f; law l by mode; }` is recorded with its generic parameters, argument tuple, `where`, `unsafe` flag, bindings, law lines and contract lines (`requires by MODE;`, `ensures by MODE;`, stored as `Sat.clauses` for M7). Each parameter must occur in the argument list (rules.md B.5).

### Placement and coherence

6. Orphan rule (H.3, Q95, Q138): the head of the first argument is found by stripping `ref`, `mut`, `own`, `gc`, `[]T`, `slice_mut(a, T)` and `[N]T` from the outside, one at a time; the first declared `struct`/`enum`/`union` is the head; reaching `ptr`, a tuple, a function or closure type, `dyn_*` or a type parameter means no head. A satisfaction is legal in the unit of `R` or in the unit of the head, otherwise E507. `Drop`, `Deref`, `DerefMut` (rules.md H.2, Q155, user smart pointers included), `unsafe satisfy Send/Sync` and methods are legal only in the declaring unit of the type, with the declared type itself as first argument (`satisfy Drop(ref(a, Vec(T)))` is E507).
7. Prelude requirements are satisfied for primitives only in prelude units; a user requirement may be satisfied for primitives in its own unit (G.4.0). All `prelude/*` units count as one unit for H.3 (decision R3-3; the unit list of modules-and-tooling §5 is extended by the spec edit).
8. Coherence (H.2, Q97): within the program, two satisfactions of one requirement overlap when their argument tuples unify after renaming parameters apart, ignoring `where` and all lifetimes (arguments and parameters). A value argument unifies with a parameter and with a closed term equal under G.5.2; two non-identical neutral terms count as unifying. Overlap and exact duplicates are E506; the diagnostic names both satisfactions, their units and the unified tuple (H.7). Checked when each unit is compiled against the satisfactions of its imported interfaces, and again by `coh_check_all` for the link step.
9. Determining requirements: `Iterator` (first argument determines `T`), `IntoIter`, `Deref`, `DerefMut`, `AsSlice`, `AsSliceMut` allow at most one satisfaction per first argument whatever the others are; two satisfactions whose first arguments unify are E506 (rules.md H.2, Q85, Q95, Q139, Q155). A type satisfying both `AsSlice` and `AsStr` is E506 "range-index view satisfied twice" (Q139). No other requirement has the rule and a user requirement cannot declare it.
10. The compiler-provided satisfactions are `Copy` (Q77 list, `pragma(no_copy)` Q184, types needing a drop excluded), `Zeroable`, `Integer` (Q179, exactly the integer types and `c_*` types) and `PartialEq`/`Eq` for every plain enum (Q136). A user `satisfy` of any of them is E506 (they overlap what the compiler provides; provisional, decision R3-2). A plain (non-`unsafe`) `satisfy Send(X)`/`Sync(X)` is E506 too (concurrency.md §3 "Who may satisfy them": the structural rule answers, only `unsafe satisfy` adds).
11. A satisfaction is checked where it is written: arity; prerequisites satisfied for its arguments (E505 at the satisfaction); every operation bound by one `const` and no unknown name (E508); each bound function's type equals the operation signature after substitution, compared region-erased (`Type.shape`), no subsumption (E300, rules.md B.3, B.5); a generic bound function is first unified against the operation signature with the operation's own parameters rigid and the bound function's flexible (B.5: "instantiated with the satisfaction's parameters"); the lifetime part of the comparison (elision on both sides, equality up to renaming of lifetime parameters, Q154) is M5's (`unit_checks`, M5 task e22): M4 records each (substituted operation signature, bound function) pair, read through `sat_pairs`; only the `requires`/`ensures` clauses the requirement operation has may be bound (`requires by m;` for an operation without `requires` is E508); every law of the requirement has exactly one `law` line (missing line E508, provisional, decision R3-2; extra line: E508); `unsafe satisfy` only for `Send`/`Sync`.

### Dispatch and generic checking

12. Dispatch (H.4): substitute the arguments, one-way match against the candidates of the first argument's bucket plus the headless bucket, check the matched satisfaction's `where` recursively; no fallback; no candidate or a failed `where` is E505 naming requirement, arguments and (second case) the failing clause; a resolution that reaches the same requirement and arguments while checking its own `where` is E505 naming the cycle. In query mode (§8.5, Q185) a failed `where` counts as "not satisfied" without a diagnostic; it is the only query.
13. Generic bodies, satisfaction bodies and the bound functions of generic satisfactions are checked once with abstract parameters (Q99). The only operations on an abstract type are the operations of the requirements in the environment (including prerequisites and the operators they bind), moves, borrows and type construction. Any other use is E512 naming the operation, the parameter and the constraints in scope (language §9.8). `x.m()` on an abstract `T` is E512 (H.5). An unqualified requirement operation is in scope only when no other name in scope has that spelling (Q93, generics.md §4); the qualified form `R.op` always works.
14. The environment of a definition is its `where` predicates, their prerequisite closure (`Hash(K)` implies `Eq(K)` implies `PartialEq(K)`), and implied bounds: the `where` of `S(params)` holds inside the methods of `S` and inside satisfactions whose first argument is `S(params)` (Q156); nowhere else.
15. Well-formedness of types (Q156): every written type expression `S(A1…An)` (signature, local, field, cast, generic argument, nested type, alias, trait-object payload) is checked after substitution against `S`'s declaration `where`. A concrete argument needs a satisfaction (E505 at the type expression, naming the declaration's `where`); an abstract argument needs the constraint in the environment or an implied bound (E505 with the hint "restate the constraint"); a holder type propagates (`struct W(T: type) { c: Cell(T) }` needs `where Copy(T)`).
16. Generic calls: type and `const` arguments are all explicit or all inferred (E309 on a partial list, E308 on a wrong kind, Q109); an explicit lifetime argument at a call is an error (borrow-checker.md §10.6), reported as E308 (provisional, Open question 1); each `where` predicate is checked with the concrete arguments (E505 naming requirement with arguments, failing clause, generic function and its definition, and the call site; H.4); a failure of a semantic constraint with a mode is E500 (M7). An instantiation never reports a type or borrow error of the body.
17. A private function with omitted parameter or return types is a scheme: `Req` obligations on its unconstrained variables become inferred `where` predicates, its body is checked once, `HasField`/`HasMethod` on an unconstrained variable is E311, and calls check only the predicates (type-inference.md §5, Q100).
18. Instantiations are interned by definition, erased type arguments and const arguments (`InstTable`; two calls that differ only in `const n` are two instantiations): a stable id, the first use, the unit; a second request returns the same entry. M6 reads the table. No emission or linkage in M4.
19. A generic alias `type A(P) = T;` is transparent; use substitutes the arguments and checks well-formedness (generics.md §3).

### Operators and builtin resolution (through the satisfaction host)

M3 owns the desugaring of `==`/`<`, indexing, `for` and `Deref` (Q140, §7.1, §8.5, §7.2) and asks a `SatHost` (typer.h) whether a requirement holds; M4 supplies the host and the answer rules.

20. The host answers `query(R, args)` per H.4: `SAT_MATCH` (with the matched satisfaction's arguments in `out_args`), `SAT_NOMATCH`, `SAT_WHERE_FAILED` (a candidate matched and its `where` failed), `SAT_STUCK` (an argument still holds an inference variable). M3 turns `NOMATCH`/`WHERE_FAILED` into E505 except for the one query, "satisfies `Iterator`" of §8.5, where `WHERE_FAILED` falls through to `IntoIter` (Q185). The forwarding satisfaction `Iterator(mut(a, I), T) where Iterator(I, T)` is a prelude entry, so `for x in ^v` on a `Vec(T)` reaches `IntoIter(mut(a, Vec(T)), _)`.
21. On an operand of abstract type the typer's `==`, `<`, `+ - * / %`, indexing, `for`, `Deref` and method calls reach M4's `TcGenHooks.param_use` (installed with M3's `tc_set_gen_hooks`). It answers from the environment: a requirement operation of the constraints in scope (qualified `R.op` always, unqualified when no other name has that spelling, Q93) or the operator's requirement (`PartialEq`, `PartialOrd`, `Add` ... of generics.md §4); anything else is E512 naming operation, parameter and constraints (§9.8). `x.m()` on `T` is E512 (H.5). `ptr(T)` and capture-free function values keep the built-in `==` and have no `PartialEq`: `where PartialEq(T)` with one of them is E505 (generics.md §4, Q136).
22. For a requirement with a determining first argument the host improves: with the first argument concrete, the other arguments are those of the unique satisfaction (so the item type of a `for` needs no annotation). When the unique satisfaction binds an argument only through its `where` (the forwarding `Iterator(mut(a, I), T) where Iterator(I, T)`; `IntoIter` then `Iterator`), improvement recurses through that `where` chain. Two or no candidates: no improvement.
23. A type that satisfies `Deref` and declares a method with a `self` receiver is E321 at the method (language §6.7, §7.2, Q155).

### Trait objects

24. `dyn_ref(a, R)`, `dyn_mut(a, R)`, `dyn_own(R [+ Send] [+ Sync] [+ a])` follow generics.md §5 (Q135, Q154): object safety (`T` only as receiver, no own type or `const` parameters or requirement constraints on an operation; lifetime parameters allowed), else E505; call by mode (`dyn_ref`: `self: ref`; `dyn_mut`: also `self: mut`; `dyn_own`: also `self: own`, consuming, and `self: mut` only for a `var` binding), else E003; forming an object whose mode cannot call some operation is allowed.
25. Coercion `&x` → `dyn_ref`, `^x` → `dyn_mut`, `own(T)` → `dyn_own`, by `as` or at a typed parameter/return boundary, needs `R(T)` (dispatch) and the thread bounds written in the target; a shared borrow never becomes `dyn_mut` (Q27); `own(T)` → `dyn_own(R)` needs all lifetimes in `T` `static` and → `dyn_own(R + a)` needs them to outlive `a`: M4 records an outlives obligation (coercion expression, payload type, bound region, position) in `gen_dyn_obligations` for M5's region constraints (M5 tasks e10–e12); M4 checks no region itself.
26. A vtable descriptor per (requirement, payload type) lists, per operation, the resolved satisfaction's bound function and receiver mode, plus a `drop` entry flag; it carries no type identity (Q154, design rule 5). M6 emits it.

### Interfaces and prelude

27. Each unit's interface records every satisfaction it writes with requirement, full argument tuple, parameters, `where`, `unsafe` flag and unit; importing a unit loads them into the table before the unit's own coherence check (language §2.1, Q98). M4 writes and reads two `.sci` sections of M2's registry (decisions R3-6, R4-3; `iface_register_kind`): `@sats` (`iface_sats.c`) and `@inline` (`iface_inline.c`: the bodies of exported generic functions and of functions whose bodies importers unfold under C.5, written with M2's HIR s-expression serialiser). M6 reads both through M4's readers; nobody else writes them.
28. `prelude/*.sc` is real parsed Craft compiled like any unit, with intrinsic declarations (`fn name(...) -> R;`, legal only in compiler-provided units, E116 elsewhere, Q147). It declares: `Option`, `Result`, `Copy`, `Zeroable`, `Drop`, `Send`, `Sync`, `Integer`, `ErrFrom`, `AtomicValue` (spec/lib/atomic.md), `Task(s: lifetime, R: type)` (opaque) and `Cancelled` (Q142), `PartialEq`, `Eq`, `PartialOrd`, `Ord` (with the laws of generics.md §4), `Add Sub Mul Div Rem`, `Index IndexRef IndexMut IndexSet`, `AsSlice AsSliceMut AsStr`, `Deref DerefMut`, `Iterator IntoIter`, the builtin table of language §13.1, the integer methods of Q179, the float `max`/`min`/`total_lt`, and every satisfaction of generics.md §4 and §7.1 (primitives, `str`, slices, arrays, tuples, `Option`, `Result`, `Iterator(mut(a, I), T)`, array/slice/`str` indexing). Every prelude item that states a law (requirements with laws, satisfactions with law lines, the B.9 entries) is in `prelude/laws.sc`, generated from `tools/laws.tab` with a reason on each `by assume` (rules.md B.9 read literally, decision R3-3); no other prelude file states a law. Each prelude name is declared in exactly one prelude file (`docs/prelude.md` maps name to file).
29. Only prelude units may satisfy prelude requirements for primitives; `f32`/`f64` satisfy `PartialEq`/`PartialOrd` and never `Eq`/`Ord` (generics.md §4, Q94); `bool` satisfies `PartialEq`/`Eq` and has no `PartialOrd`/`Ord` and no `<` (generics.md §4, language §7.1, decision R3-5); a user `satisfy PartialEq([]Point)` is E506 (overlaps the prelude's).

### Quality

30. Everything builds with `-std=c11 -Wall -Wextra -Wpedantic -Werror` on GCC and Clang, adds no dependency, and its unit tests are clean under ASan/UBSan (parent Req 1).
31. Diagnostics carry the spec code (`E_nnn` from M0's `base/codes.h`), a span and notes through `diag_note` (M0b), in a deterministic order: tables iterate in insertion order, candidates in unit then source order, so output does not depend on hash-map layout.
32. Conformance suites exist and pass: `tests/generics` (E505, E512, E309, E308, E300 at satisfactions, well-formedness, schemes, aliases, generic bodies using operators, indexing, iterator `for`, Deref/E321), `tests/coherence` (E506, E507, orphan placement and wrappers), `tests/dynobj` (trait objects; distinct from M10's `tests/dyn`), `tests/prelude`; each file has a `// q:` header naming its Annex A rows. Every row in the Related line above that has an observable effect is named by at least one M4 test or declared due at another milestone in `tests/qrows.d/m4.txt` (`Q71 due M6`, `Q126 due M3`, `Q147 due M2`, `Q178 due M7`).
33. `spec/examples/map.sc`, as corrected in the spec (decision R3-1: `PartialEq`/`Eq` for `Key` with the three `Eq` laws, the `equals` binding and the `consistent` law line), type-checks unmodified against `tests/generics/map_stubs/std/vec.sc` and `std/hash.sc` stubs.

### Adopted proposals (spec rows Q199, Q200, Q203, Q205)

34. **`Held` (Q205).** `prelude/core.sc` declares `Held(a: lifetime, T: type)` as a compiler-known struct with no fields (M3 marks it `ADF_HELD`: not `Copy`, `Zeroable`, no drop). It has no `where`, no satisfaction rows beyond M3's builtin answers, and is an ordinary head for H.3 (a user cannot satisfy a prelude requirement for it). Its loans and variance are M5's.
35. **`typeof` in generic signatures and requirements (Q199).** `HT_TYPEOF` in a generic item's signature, a requirement operation's signature or a satisfaction's bound-function signature is resolved once at collection through M3's `tc_resolve_typeof` with the item's `Env` installed by `tc_set_genv`; an operand over abstract parameters resolves through `param_use` (so `typeof(a + b)` with `Add(T)` in scope is the operation's result type, and without it E512). The resolved type contains `TY_PARAM`s and is substituted by `ty_apply` like any other; instances and `@sats`/`@inline` never contain `typeof`.
36. **Enum discriminants (Q200).** The builtin `PartialEq`/`Eq` answer for plain enums is unchanged (equal discriminants iff the same variant, since discriminants are distinct). Derived `Ord`/`Eq`/`Hash` are `std/derive` (library plan, and M7 for derive proofs, Q178), not M4.
37. **Strict instances (Q203).** Every instantiation is compiled strict whatever the requesting unit's `fp(...)` pragma; `Inst` carries no strictness flag, and M6 emits instances in the strict C file. M4 needs no change beyond stating this in `docs/generics-impl.md` (D15).

## Design / Approach

### Shape

M4 is three layers, so most of it is testable without a front end and can be built by many workers at once:

```
 M2 HIR + resolver ──▶ collect_*.c  (the ONLY readers of HIR items: Generics, Req, Sat)       [M4b]
                              │
                              ▼
   GenCtx { TyCtx, Interner, Diags, ReqReg, SatTable, InstTable, GenHost, hooks }
                              │
        ┌─────────────────────┼────────────────────────────┐
        ▼                     ▼                            ▼
  type level  [M4a]     checks [M4b]                 trait objects [M4c]
  tyops_*  subst/unify  check_sat  (placement,       dynobj_*  safe/coerce/
  match, sigeq          prerequisites, bindings)      vtable/call/bounds/ctor
  sattab, orphan        check_wf   (Q156)
  coherence, dispatch   check_call (E505/E309)
  env, improve          check_body (E512 via M3 hooks)
  req_builtin           scheme, alias, solve_req
  sat_host  ───────────▶ installed into M3's typer (tc_set_sat_host)
        ▲
        └── prelude/*.sc  [M4p]  real Craft, loaded by M2's prelude loader, binds PreludeReq ids
```

**The seam to M2/M3 is narrow and explicit.** M4a does not include HIR headers. It sees the world through `TyCtx`/`TyHost` (M3) and a `GenHost` table of seven callbacks (unit, class and name of a declaration, "is this unit a prelude unit", transitive import, the declaration of a prelude name through M2's `wk_get`, and the printable name of a unit for the E506/E507 notes - the last added by M4a A17, see "Stage M4a as built" below; a NULL keeps the declaration-naming fallback). Unit tests supply fakes (`tests/unit/gfix.h`, built on M3's `tests/unit/tyfix.h`). Only `collect_*.c`, `check_body.c`, `iface_sats.c`, `iface_inline.c`, `gen_hooks.c` and `gen_driver.c` read HIR or call M3's checker, so a signature change in M2/M3 costs six files, and scaffold task B01 absorbs it.

### Key decisions

1. **Everything H.2–H.4 is computed on region-erased types.** H.2 ignores lifetimes, H.4 matches parameters one way, and `Type` is hash-consed with regions inside it. M3 gives every type a `shape` (the same type with every region elided), so equality of erased types is pointer equality of shapes. Unification and matching never see a region, and M4 never compares regions at all: the one place regions matter in a satisfaction (B.5: equal after elision up to renaming of lifetime parameters, Q154) is M5's `unit_checks`, over the pairs M4 records (`sat_pairs`). Elision and lifetime alpha-equality have one implementation, in M5.
2. **Parameters are keyed by `(decl, index)`.** `TY_PARAM` carries both (M3 `ty_param(tc, decl, idx)`). Renaming apart is free: two satisfactions have different owners. A `Subst` is a small vector of `(owner, idx, TyArg)` plus a list for named lifetimes; a requirement operation's signature mentions the requirement's parameters and its own, so a signature substitution binds two owners. M3's `ty_subst` keys by `idx` alone and cannot do that, hence M4's `ty_apply`.
3. **Satisfaction buckets by head, lookup by bucket plus headless.** `SatTable` keys on `(ReqId, bucket(first argument))` where `bucket` strips the transparent wrappers (Q138) and is the ADT declaration, a primitive/builtin tag, or `WILD` (parameter first, tuple, `ptr`, `fn`, `dyn_*`). Placement uses `orphan_head` (a declaration or none); lookup uses `bucket` of the concrete first argument and always also scans `WILD`. A candidate is filtered by full one-way matching. So `satisfy(a, T) IntoIter(ref(a, Vec(T)), …)` sits in the `Vec` bucket and the prelude's `Iterator(mut(a, I), T)` in `WILD`, which a lookup of `Iterator(mut(a, VecIter(a, T)), T)` always scans.
4. **Builtin satisfactions are answers, not table rows, except where overlap matters.** `Copy`, `Zeroable`, `Integer` are M3's structural answers (`traits.h`, `builtin_sat.c`); M4's `req_builtin` adds abstract leaves (through the environment, answered to M3's `ParamOracle` for `PQ_COPY`, `PQ_ZEROABLE` and `PQ_NEEDS_DROP`) and plain-enum `PartialEq`/`Eq`. For overlap, `coh_add` asks `req_builtin_domain` for the first argument of a user `satisfy` of a `RQ_COMPILER_ONLY` requirement and reports E506 ("overlaps the compiler-provided satisfaction"). The array/slice/`str` `Index*` satisfactions are ordinary generic prelude satisfactions with an `Integer(K)` constraint (`satisfy(const n: u64, T: type, K: type) Index([n]T, K, T) where Integer(K), Copy(T)`), not builtin code, so they dispatch like any other.
5. **Environment = facts, not a scope chain.** `Env.facts` is the flat list of predicates in scope, closed under prerequisites, plus implied bounds when the definition is a method of `S` or a satisfaction with first argument `S(params)`. `env_has` compares `shape` pointers. An abstract query is answered from the environment first and from the table second (generic satisfactions such as `PartialEq(Vec(T)) where PartialEq(T)` recurse into the environment), so both `Vec(T)` with `PartialEq(T)` in scope and a concrete `Vec(i32)` resolve through the same function.
6. **A requirement call is never resolved in a generic body.** In HIR it stays an `HK_REQCALL` (M3: requirement, operation name, type arguments); the body check only needs `env_has`. `req_resolve` with a concrete tuple is called at instantiation (M6), and at definition time only for concrete tuples in non-generic code. This is H.4 literally and keeps "an instantiation never reports a body error".
7. **WF checking is queued, not recursive.** M3's type elaboration (`Name(args)` to `TY_ADT`) calls `wf_note(ty, env, pos)`; `wf_drain` runs after declaration collection and after each body. This avoids a cycle between elaborating `Cell(T)` and reading `Cell`'s `where` before `Cell` is collected.
8. **The three-valued answer is the host's, M3 decides what to do with it.** `req_resolve(..., RM_QUERY)` maps `RES_WHERE_FAILED` to `RES_NONE` without a diagnostic for direct M4 callers; through `SatHost` the distinction is kept (`SAT_WHERE_FAILED`) and M3's `for` desugaring makes the Q185 exception.
9. **No unqualified operation ambiguity guessing.** M4's `param_use` hook collects all hits in the environment; zero is E512, several in different requirements is an ambiguity that asks for the qualified form (Open question 10).
10. **The determining list is a table on the prelude, not syntax.** `req_bind_known` flags `Iterator IntoIter Deref DerefMut AsSlice AsSliceMut` as `RQ_DETERMINING` when the prelude declares them; a user requirement can never get the flag (rules.md H.2).
11. **Interface text for satisfactions and inline bodies is M4's, the container is M2's.** `iface_sats.c` (`@sats`) and `iface_inline.c` (`@inline`) register with M2's `iface_register_kind`; M6 reads both through M4's readers and writes neither (decisions R3-6, R4-3).
12. **M4 plugs into M3 by registration, never by symbol override** (decision R2-9). M4's `generics` plugin (an M2 `SemaPlugin`, installed at session init) creates the session's `GenCtx` (`gen_ctx`), fills M3's `TcGenHooks {check_item, call, ctor_dyn, param_use}` and calls `tc_set_gen_hooks`, installs `gen_sat_host` with `tc_set_sat_host` (M3's level-0 host stays the default until then) and registers its `ParamOracle` with `tyctx_set_param_oracle`. M5's plugin later calls `gen_set_hooks` to install `send_sync`. M4 never edits an M3 file.
13. **Coercion obligations are data, not callbacks.** The lifetime rule of `own(T)` → `dyn_own(R + a)` cannot be decided while typing (body regions are `RG_ELIDED` until M5 solves them on SIR). `dyn_coerce` records `DynOutlives {expr, payload, bound, at}` per coercion in the definition's obligation list; M5 reads it with `gen_dyn_obligations` and turns each entry into region constraints.

### Diagnostics

All E5xx use `diag_add` for the primary line and `diag_note` for the continuation lines (definition site of the generic, the failing clause, the other satisfaction). E505 text for a call: `no satisfaction of Ord(Point)` / note `required by the where clause of max at FILE:L:C` / note `in the call at …`. E506: `satisfactions of PartialEq overlap on (Vec(i32))` with one note per satisfaction (unit, line). Codes are M0's `E_nnn` constants (`base/codes.h`); M4 defines no code numbers.

### What carries over

Nothing of the prototype's code. From `experiments/prototype/` only (1) the node shapes of `src/ast.h` lines 93–104, already lifted by M1, and (2) the prototype grammar tests for `requirement`/`satisfy`/`where` syntax (`tests/grammar`, run by M1). The prototype's `laws.c` and `oblig.c` are the old law design and are not used (parent plan, "Not carried over").

### Testing strategy

- **Unit tests (type level, M4a/M4c):** each `tyops_*`, `sattab`, `orphan`, `coherence`, `dispatch`, `env`, `req_builtin`, `improve`, `sat_host`, `dynobj_*` file has a `tests/unit/test_*.c` over a fixture (`gfix.h`, which includes M3's `tyfix.h` for `TyCtx` and adds fake declarations, requirements and satisfactions). Each runs with `make -C compiler test-unit ONLY=test_X`. No lexer, parser or HIR is needed, so M4a can be merged before M2 and M3 are finished (it needs only M3a: `types.h/.c`, `typer.h` for `SatHost`, `tyfix.h`).
- **Conformance (M4b, M4d):** `tests/generics`, `tests/coherence`, `tests/dynobj`, `tests/prelude`, mode `typeck` (M3's mode; M2's `check` mode stops before typing). Multi-unit tests are directories (`err_NAME/main.sc`, sibling units included by `include("lib_x.sc");`, M0 runner). Expected diagnostics are `// expect: E505 line N`, rows `// q: Q156`. Non-generic operator, index and `for` behaviour is M3's test area; M4 tests the generic and the table-driven part.
- **Golden dumps:** `// dump: reqs` compares `safec --dump-reqs FILE` with `NAME.reqs` (requirement and satisfaction tables, sorted, one record per line), used for collection, bucket and flag tests.
- **Prelude freshness:** `tests/unit/test_prelude_fresh.c` runs `sh tools/check_prelude.sh`, which regenerates `prelude/ints.sc` and `prelude/laws.sc` from `tools/gen_ints.sh`/`tools/gen_laws.sh` (`gen_laws.sh` reads `tools/laws.tab`) and diffs, and parses every prelude file with `safec --parse-only`.

### Stages

| Stage | Content | Runs | Needs merged |
|---|---|---|---|
| M4a | requirement core (type level): tables, unify/match, orphan, coherence, dispatch, env, builtin sats, improvement, `SatHost`, tests | first, beside M4p | M0a, M0b, M3a |
| M4p | prelude sources and generators (text only) | beside M4a once M2b is merged (P01 edits M2's `prelude/core.sc` skeleton, P14 edits M2's `test_prelude.c`); also beside M4b/M4c if late | M1c (parse check), M2b (`core.sc` skeleton), M0c (runner, `safec`) |
| M4b | HIR collection, definition checks, generic calls and bodies, schemes, interfaces, hooks, conformance suites | after M4a and M4p | M4a, M4p, M2g (HIR payloads, `.sci` registry, plugins), M3d (sugar routes `for`, index and operators on `TY_PARAM` to `param_use`; decision R3-10) |
| M4c | trait objects (type level, then tests) | beside M4b | M4a (M3a's `ty_dyn` and `DB_*` bits are in it) |
| M4d | prelude compile gate, stubs, `map.sc`, dyn and prelude conformance, docs | last | M4b, M4c, M4p |

Critical path of the milestone: M3a → M4a scaffold → M4a `tyops_unify`/`sattab` → M4a `coherence`/`dispatch` → M4a tests → (M3d, M2g) → M4b scaffold (reconcile) → M4b `collect_sat` → `check_sat`/`check_call` → M4b conformance tests → M4d stubs → `map.sc` check.

## Interfaces

### Assumed from M0 (docs/plans/compiler-m0-scaffold.md)

| Symbol | Use |
|---|---|
| `Diags`, `DiagId diag_add`, `diag_note(d, id, at, fmt, …)`; `E_nnn` constants of `base/codes.h` | all E5xx and notes |
| `VEC(T)`, `vec_push`, `Map` (`map_new_ptr`, `map_new(hash, eq)`, `map_get`, `map_put`, `MAP_KEY`), `hash_u64`, `hash_combine` (`base/vec.h`, `map.h`, `hash.h`) | tables, inst table |
| `Arena`, `Interner/Sym`, `Pos`, `FileId` | everywhere |
| `tests/run.sh`, mode `typeck` (M3), `script` (M2), directives `expect`, `dump`, `q`, `skip`, `flags`; `tests/<area>/mode` file; directory tests `ok_NAME/main.sc` | conformance |
| Build layout contract: `src/sema/*.c` go into `$(B)/libcomp.a` by wildcard; `tests/unit/test_X.c` builds to `$(B)/unit/test_X` and runs with `make -C compiler test-unit ONLY=test_X`; tools are shell scripts (no fragment needed) | M4 never edits the Makefile and adds no `mk/` fragment |
| Due rows and waivers in `tests/qrows.d/m4.txt` (`Qn due Mk`, `Qn n/a`; one file per milestone; task D16), tag `// q: Qnnn` | `make qcheck STRICT=1 DUE=M4` |
| `docs/spec-issues.md` entry format | Open questions are appended there |
| Driver: M4's marked section of `Options` in `options.h`, `OptRow` table in `options.c`, Stage table in `pipeline.c` | B03 is M4's one designated driver task: `--dump-reqs`, `--dump-insts`, the `generics` Stage row (after M3's `typeck`) with its plugin; no `cmds.c` row |

Include rule (M0 D2): base headers bare (`"arena.h"`), others as `"sema/types.h"`.

### Assumed from M1 (`src/syntax`)

- `--parse-only FILE` exits 0 on a file that parses; used by `tools/check_prelude.sh`.
- The grammar of `requirement`, `satisfy` (with generic parameters and `where`), `law`, `where` on type declarations, `dyn_bound`, `type_head` (grammar §2.2–§2.5) is parsed, with `where` and `by` as contextual words. M4 reads no AST directly; it reads HIR.

### Consumed from M2 (docs/plans/compiler-m2-resolve-modules-ct.md)

M2's `hir.h` names the item struct `HirDef` and provides `typedef struct HirDef HirItem;`; expressions are `HirExpr` (kinds `HX_*`), types `HirTy`, units `HirUnit`, generics `HirGenerics`/`HirConstraint`. WellKnown names come from `wk_get`; `prelude_load` loads `prelude/{core,reqs,builtins,ints,floats,cmp,index,laws,c99}.sc` and skips missing files; `iface_register_kind(section, IfaceWriteFn, IfaceReadFn)` adds `.sci` sections (M4 owns `@sats` and `@inline` in M2's section registry); the HIR s-expression serialiser M2 uses for `@decls` writes `@inline` bodies; satisfaction payloads are `HirDef.as.sat {gen, req, args, ops, laws}`, requirement payloads `as.req {gen, prereqs, ops, laws}`, law items `as.law {gen, prop, mode}`; plugins are `SemaPlugin {name, install(Sema*)}`. M4 follows M3's convention: a declaration is a `const void *` that is a `HirItem *` (`HirDef`), a unit is a `HirUnit *`. M4 names them `Decl` and `Unit` (tyops.h) and touches HIR only in `collect_*.c`, `check_body.c`, `iface_sats.c`, `iface_inline.c`, `gen_hooks.c`.

| Needed | Shape assumed |
|---|---|
| HIR items for `fn`/method/`struct`/`enum`/`union`/`type`/`requirement`/`satisfy`/`law`, each with `Pos`, visibility, owning unit, `HirGenericParam[]` (name, kind type/lifetime/const, const type, outlives names) and `HirConstraint[]` (resolved requirement item, argument `HirTy*`), `T: R` already normalised to `R(T)` | read by `collect_gen.c`, `collect_req.c`, `collect_sat.c` only |
| Requirement members: `fn` signatures (own generic params, `where`, contract clauses as `HirExpr*`) and `law` items; satisfaction members: `const NAME = expr;` with `expr` resolved to an `fn`/method item or an anonymous function, `law NAME by MODE;`, `requires/ensures by MODE;` | read by `collect_*.c` |
| The resolver offers a requirement's operations as candidates for a name inside a body constrained by it, and prelude names are in scope (Q86) | `param_use` (op_lookup.c) |
| `.sci` writer/reader with a record-kind hook `iface_register_kind(kind, write_fn, read_fn)` and the imported units with their interfaces | `iface_sats.c` |
| `prelude_load` loads every unit of `prelude/` first and marks them compiler-provided (intrinsic declarations allowed, E116 elsewhere); `wk_get(Sema*, WkId)` is the single source of prelude names: M3 fills `WellKnown` from it and M4's `req_bind_known` binds `PreludeReq` ids through it (`GenHost.wk`) | M4p supplies the files |
| Unit import graph `unit_imports(from, to)` (transitive) | H.3 and the per-unit coherence argument |
| Stage order resolve, ct, check (M2), `typeck` (M3), `generics` (M4), `borrowck` (M5); `--dump-KIND` is dispatched by name | row added by B03 |

### Consumed from M3 (`sema/types.h`, `typer.h`, `infer.h`, `traits.h`, `hir_core.h`, `layout_ops.h`; docs/plans/compiler-m3-core-types.md)

Taken from the M3 plan as reconciled: `TyCtx`, `const Type *` with public fields (`kind`, `prim`, `n`, `elem`, `kids`, `rg`, `rgs`, `nrg`, `len`, `decl`, `idx`, `nct`, `cargs` (const arguments of a `TY_ADT`), `flags` incl. `TF_HAS_PARAM`, `aux` with the `DB_SEND = 1`/`DB_SYNC = 2` bound bits of a `TY_DYN`, and `shape`, the same type with every region elided, so region-erased equality is `a->shape == b->shape`), interned `Region` (`RG_STATIC/ELIDED/NAMED/INFER`) and `ConstTerm` (`ConstKind`: `CONST_VAL`, `CONST_PARAM`, `CONST_NEUTRAL`), constructors `ty_ref ty_mut ty_own ty_gc ty_ptr ty_slice ty_array ty_tuple ty_fn ty_adt(tc, decl, args, n, rgs, nrg, cargs, nct) ty_param(tc, decl, idx) ty_dyn(tc, kind, req, args, n, rg, bounds) ty_var`, `region_named`, `cterm_param`, `ty_prune`, `ty_fmt`, `ty_str_buf`, `TyHost` (`flags` with `ADF_*`, `nfields`, `field`, `nvariants`, `variant_field`) through `tyctx_host(tc)`, `infer_new/infer_unify(..., InferOrigin)/infer_fresh/infer_set_handler(in, OB_REQ, h, user)`, `Oblig`, `SatHost`/`SatResult`/`tc_set_sat_host` (`SatHost.query` takes the requirement as a declaration, `const void *req`; M4 maps it with `req_by_decl`; arguments with `TF_HAS_PARAM` are allowed and the definition's `Env` is read through `tc_genv`), `ty_is_copy/ty_is_zeroable/ty_needs_drop/ty_is_integer_req` (`traits.h`), `ParamOracle(self, param, ParamQ)` with `PQ_COPY`, `PQ_ZEROABLE`, `PQ_NEEDS_DROP` and `tyctx_set_param_oracle`, `TcGenHooks {self, check_item, call, ctor_dyn, param_use(self, tc, e, ParamUse, recv)}` and `tc_set_gen_hooks(Tc*, const TcGenHooks*)`, `tc_check_fn_body`, `tc_set_genv`/`tc_genv`, `HK_REQCALL` and the other core kinds of the public `hir_core.h`, and M3's own desugaring of comparison, indexing, `for` (with the Q185 query), `?`, `Deref` adjustment through the host (M3d), which calls `param_use` on a `TY_PARAM` operand. M3 accepted M4's requests R1–R5 in that form, so nothing is requested from M3 any more. M3's `ty_subst` substitutes `TY_PARAM` by `idx` alone, so it cannot tell a requirement's parameters from an operation's own; M4 has its own owner-keyed `ty_apply` and does not replace `ty_subst`.

### Consumed from and provided to M5 (docs/plans/compiler-m5-sir-borrowck.md)

- `GenHooks.send_sync(ud, const Type*, PreludeReq)` (default: returns true). M5's plugin installs its structural `Send`/`Sync` table at session init with `gen_set_hooks(gen_ctx(sema), &hooks)` (M5's `check_register_gen_hooks`). For `Send`/`Sync` M4 itself answers only whether an explicit `unsafe satisfy Send(T)`/`Sync(T)` exists (`req_resolve`, which M5 calls).
- Region work is M5's. M4 records the outlives obligations of `dyn_own(R + a)` coercions (`gen_dyn_obligations`) and the (substituted operation signature, bound function) pairs of every satisfaction (`sat_pairs`); M5 elides, solves and reports (E300 for Q154 in `unit_checks`, its task e22). M4 has no `outlives` hook and no elision code.

### Headers owned by M4 (all under `compiler/src/sema/`)

No code header: M4 uses M0's `E_nnn` constants from `base/codes.h` (E003, E300, E305, E308, E309, E311, E321, E505, E506, E507, E508, E512).

`tyops.h`:

```c
#ifndef SC_SEMA_TYOPS_H
#define SC_SEMA_TYOPS_H
#include "arena.h"
#include "sema/types.h"

typedef const void *Decl;                       /* HirItem *, as Type.decl */
typedef const void *Unit;                       /* HirUnit * */
typedef struct TyArg {
    enum { TA_TYPE, TA_REGION, TA_TERM } k;
    const Type *ty; const Region *rg; const ConstTerm *term;
} TyArg;

typedef struct { Decl owner; uint32_t idx; TyArg val; } SubstEnt;      /* type and const parameters, keyed by (decl, idx) */
typedef struct { const Region *from; const Region *to; } RgEnt;        /* named lifetime parameters, keyed by interned Region */
typedef struct Subst { Arena *ar; SubstEnt *e; uint32_t n, cap; RgEnt *r; uint32_t nr, capr; } Subst;

void subst_init(Subst *s, Arena *ar);
void subst_bind(Subst *s, Decl owner, uint32_t idx, TyArg v);
void subst_bind_rg(Subst *s, const Region *from, const Region *to);
const TyArg *subst_get(const Subst *s, Decl owner, uint32_t idx);      /* NULL if unbound */
const Type *ty_apply(TyCtx *tc, const Type *t, const Subst *s);        /* types, lifetimes, const terms */
#define ty_erase(t) ((t)->shape)                                        /* pointer equality then ignores lifetimes */
bool ty_has_param(const Type *t);                                       /* TF_HAS_PARAM */
bool ty_has_owner(const Type *t, Decl owner);

typedef struct Unifier Unifier;
Unifier *unif_new(Arena *ar);
/* Parameters owned by oa or ob are variables, all others rigid. Regions are ignored. true = the tuples unify. */
bool unif_args(Unifier *u, TyCtx *tc, Decl oa, Decl ob, const Type *const *a, const Type *const *b, uint32_t n);
const Type *unif_apply(Unifier *u, TyCtx *tc, const Type *t);           /* t under the current bindings */
bool unif_neutral_seen(const Unifier *u);                               /* a CONST_NEUTRAL pair was assumed to unify */

/* One-way: variables are the parameters of `owner` in pat; ty is concrete or has rigid parameters. Regions ignored. */
bool ty_match(TyCtx *tc, const Type *pat, const Type *ty, Decl owner, Subst *out);

/* B.5 for a generic bound function: unify fn_sig against op_sig with the parameters of `fn_owner` flexible and all
   others rigid; regions ignored (the lifetime half is M5's). true = the signatures agree; out binds fn_owner's params. */
bool sig_bind_generic(TyCtx *tc, const Type *op_sig, const Type *fn_sig, Decl fn_owner, Subst *out);
#endif
```

`generics.h`:

```c
#ifndef SC_SEMA_GENERICS_H
#define SC_SEMA_GENERICS_H
#include "arena.h"
#include "intern.h"
#include "diag.h"
#include "sema/types.h"
#include "sema/typer.h"
#include "sema/tyops.h"

typedef uint32_t ReqId;                       /* 0 = none */
typedef uint32_t SatId;

typedef enum { GP_TYPE, GP_LIFETIME, GP_CONST } GParamKind;
typedef struct GParam {
    Sym name; GParamKind kind;
    const Type *cty;                          /* GP_CONST: integer, bool or char type */
    const uint32_t *outlives; uint32_t nout;  /* GP_LIFETIME: indices of the lifetimes it must outlive */
} GParam;
typedef struct Pred { ReqId req; const Type **args; uint32_t nargs; Pos at; } Pred;
typedef struct Generics {
    Decl owner;
    GParam *params; uint32_t nparams;
    uint32_t nhead;                           /* methods: leading params declared on the type head */
    Pred *where; uint32_t nwhere;
} Generics;

typedef enum { DC_ADT, DC_ALIAS, DC_FN, DC_REQ, DC_SAT, DC_OTHER } DefClass;

typedef struct GenHost {                      /* what M4a needs beyond TyHost; unit tests fake it */
    void *ud;
    Unit     (*decl_unit)(void *ud, Decl d);
    DefClass (*decl_class)(void *ud, Decl d);
    Sym      (*decl_name)(void *ud, Decl d);
    bool     (*unit_is_prelude)(void *ud, Unit u);
    bool     (*unit_imports)(void *ud, Unit from, Unit to);                   /* transitive */
    Decl     (*wk)(void *ud, uint32_t prelude_req);                           /* M2 wk_get: declaration of a prelude name, NULL if absent */
    Sym      (*unit_name)(void *ud, Unit u);                                  /* A17: "std/vec"; NULL = describe the place by its declaration */
} GenHost;

typedef struct GenHooks {                     /* default installed by gen_new: permissive */
    void *ud;
    bool (*send_sync)(void *ud, const Type *t, uint32_t prelude_req);   /* M5 installs the structural table */
} GenHooks;

/* own(T) -> dyn_own(R + a): lifetimes of T must outlive a. Recorded per definition for M5 (Requirement 25). */
typedef struct DynOutlives { const void *expr; const Type *payload; const Region *bound; Pos at; } DynOutlives;

typedef struct ReqReg ReqReg;
typedef struct SatTable SatTable;
typedef struct InstTable InstTable;
typedef struct WfQueue WfQueue;

typedef struct GenCtx {
    Arena *ar; TyCtx *tc; Interner *in; Diags *dg;
    GenHost host; GenHooks hooks;
    ReqReg *reqs; SatTable *sats; InstTable *insts; WfQueue *wfq;
    struct Tc *tcx;                           /* M3's checker state, set by gen_hooks.c; NULL in unit tests */
} GenCtx;

GenCtx *gen_new(Arena *ar, TyCtx *tc, Interner *in, Diags *dg, const GenHost *host);
struct Sema;
GenCtx *gen_ctx(struct Sema *s);                                             /* the session's GenCtx, created by M4's `generics` plugin at session init */
void gen_set_hooks(GenCtx *g, const GenHooks *h);                            /* M5 calls it from its plugin install */
uint32_t gen_dyn_obligations(const GenCtx *g, Decl fn, const DynOutlives **out);   /* M5: region constraints of coercions in fn */
char *gen_fmt_pred(GenCtx *g, const Pred *p);                                /* "Ord(Vec(i32))" */

/* Assumption environment of one definition. */
typedef struct Env {
    const Generics *gen;
    Pred *facts; uint32_t nfacts;             /* where + prerequisite closure + implied bounds, regions erased */
    Decl self_adt;                            /* the type whose own method/satisfaction this is, NULL if none */
} Env;
Env *env_new(GenCtx *g, const Generics *gen);                                /* where + closure */
void env_add_implied(GenCtx *g, Env *e, const Type *adt_app);                /* Q156: the where of S(params), substituted */
void env_add(GenCtx *g, Env *e, const Pred *p);                              /* adds p and its prerequisite closure */
bool env_has(const GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n);

/* Instantiation bookkeeping (consumed by M6). */
typedef struct Inst {
    uint32_t id; Decl def;
    const Type **targs; uint32_t ntargs;          /* erased */
    const ConstTerm **cargs; uint32_t ncargs;     /* const arguments: part of the key */
    Pos first_use; Unit unit;
} Inst;
Inst *inst_intern(GenCtx *g, Decl def, const Type *const *targs, uint32_t n,
                  const ConstTerm *const *cargs, uint32_t nc, Pos at, Unit unit);
uint32_t inst_count(const GenCtx *g);
const Inst *inst_get(const GenCtx *g, uint32_t id);

/* Well-formedness of written types (Q156). */
typedef enum { WF_SIGNATURE, WF_LOCAL, WF_FIELD, WF_CAST, WF_ARG, WF_ALIAS, WF_DYN } WfWhere;
uint32_t wf_check(GenCtx *g, const Env *e, const Type *t, Pos at, WfWhere where);   /* diagnostics added; returns errors */
void wf_note(GenCtx *g, const Env *e, const Type *t, Pos at, WfWhere where);        /* queued */
uint32_t wf_drain(GenCtx *g);

/* Calls of generics (Requirement 16). */
typedef struct GCall {
    Decl callee; const Generics *gen; Subst sb;
    uint32_t nexplicit; bool inferred;
} GCall;
bool gcall_open(GenCtx *g, GCall *c, Decl callee, const Generics *gen, const TyArg *explicit_args, uint32_t n, Pos at);   /* E309/E308 */
uint32_t gcall_close(GenCtx *g, const Env *e, GCall *c, Pos call_at);       /* E505 per predicate; interns the instantiation */

/* Alias expansion (generics.md §3). */
const Type *alias_expand(GenCtx *g, const Env *e, Decl alias, const TyArg *args, uint32_t n, Pos at);

/* Definition-time checks and the stage entry (M4b). */
void gen_collect_unit(GenCtx *g, Unit u);
uint32_t gen_check_unit(GenCtx *g, Unit u);                                  /* collect, coherence, satisfactions, wf, bodies */
const Generics *gen_of(const GenCtx *g, Decl d);
const Env *env_of(GenCtx *g, Decl d);
void gen_e512(GenCtx *g, Pos at, const Env *e, const Type *recv, const char *what);
uint32_t deref_check_self_methods(GenCtx *g, const Type *adt, const Decl *methods, uint32_t n);   /* E321 */
#endif
```

`reqs.h`:

```c
#ifndef SC_SEMA_REQS_H
#define SC_SEMA_REQS_H
#include "sema/generics.h"

typedef enum { SELF_NONE, SELF_REF, SELF_MUT, SELF_OWN, SELF_VAL } SelfMode;
typedef enum { LM_PROOF, LM_TEST, LM_ASSUME, LM_CHECK } LawMode;

typedef struct ReqOp {
    Sym name; Decl def; Generics gen;         /* gen.owner = def; own params and own where; elided lifetimes stay RG_ELIDED (M5 elides) */
    const Type *sig;                          /* TY_FN over the requirement's and the operation's own params */
    SelfMode self; bool has_requires;
    const void *contracts;                    /* opaque HIR of requires/ensures, unchecked */
    Pos at;
} ReqOp;
typedef struct ReqLaw { Sym name; Decl def; uint32_t nparams; const void *hir; Pos at; } ReqLaw;

enum {
    RQ_DETERMINING   = 1,                     /* first argument determines the rest */
    RQ_COMPILER_ONLY = 2,                     /* Copy Zeroable Integer; plain-enum PartialEq/Eq via req_builtin */
    RQ_UNIT_ONLY     = 4,                     /* Drop Deref DerefMut Send Sync: type's own unit, declared type as first argument */
    RQ_PRELUDE       = 8,
    RQ_UNSAFE_OK     = 16,                    /* Send Sync */
    RQ_STRUCTURAL    = 32                     /* Send Sync: answered by the hook */
};
typedef struct Req {
    ReqId id; Decl def; Sym name; Unit unit;
    Generics gen;                             /* params all GP_TYPE or GP_CONST; where = prerequisites */
    ReqOp *ops; uint32_t nops;
    ReqLaw *laws; uint32_t nlaws;
    uint32_t flags; uint32_t ndet;            /* leading determining arguments: 1 when RQ_DETERMINING */
    Pos at;
} Req;

typedef enum {
    PR_COPY, PR_ZEROABLE, PR_INTEGER, PR_DROP, PR_SEND, PR_SYNC,
    PR_PARTIAL_EQ, PR_EQ, PR_PARTIAL_ORD, PR_ORD,
    PR_ADD, PR_SUB, PR_MUL, PR_DIV, PR_REM,
    PR_INDEX, PR_INDEX_REF, PR_INDEX_MUT, PR_INDEX_SET,
    PR_AS_SLICE, PR_AS_SLICE_MUT, PR_AS_STR,
    PR_DEREF, PR_DEREF_MUT, PR_ITERATOR, PR_INTO_ITER, PR_ERR_FROM,
    PR__COUNT
} PreludeReq;

ReqId req_add(GenCtx *g, const Req *r);                     /* copies; assigns id */
const Req *req_get(const GenCtx *g, ReqId id);
ReqId req_by_decl(const GenCtx *g, Decl d);
uint32_t req_count(const GenCtx *g);
ReqId req_known(const GenCtx *g, PreludeReq k);
const char *req_known_name(PreludeReq k);                   /* "PartialEq" ... */
bool req_bind_known(GenCtx *g, ReqId id);                   /* binds id when GenHost.wk names its decl; sets RQ_* flags */
int req_op_index(const Req *r, Sym name);                   /* -1 if none */
/* Prerequisites of R(args), transitively, substituted; out is arena-allocated. */
uint32_t req_closure(GenCtx *g, ReqId r, const Type *const *args, uint32_t n, Pred **out);

typedef struct SatBind { uint32_t op; Decl fn; const void *expr; Pos at; } SatBind;
typedef struct SatLaw { uint32_t law; LawMode mode; Pos at; } SatLaw;
typedef struct SatClause { uint32_t op; bool ensures; LawMode mode; Pos at; } SatClause;   /* `requires/ensures by MODE;` (B.5, M7) */
typedef struct Sat {
    SatId id; Decl def; ReqId req; Unit unit;
    Generics gen;                             /* gen.owner = def */
    const Type **args; uint32_t nargs;
    bool is_unsafe, imported;
    SatBind *binds; uint32_t nbinds;
    SatLaw *laws; uint32_t nlaws;
    SatClause *clauses; uint32_t nclauses;
    Pos at;
} Sat;
const Sat *sat_get(const GenCtx *g, SatId id);

/* (substituted operation signature, bound function) per binding, recorded by check_sat for M5's Q154 check. */
typedef struct SatPair { uint32_t op; const Type *op_sig; Decl fn; Pos at; } SatPair;
uint32_t sat_pairs(const GenCtx *g, SatId id, const SatPair **out);

/* Placement (H.3, Q138). */
typedef struct Head { bool has; Decl decl; } Head;
Head orphan_head(const GenCtx *g, const Type *t);           /* strips ref mut own gc slice slice_mut array */
typedef enum { PLACE_OK, PLACE_BAD } Place;
Place orphan_place(const GenCtx *g, const Sat *s);          /* H.3 places 1 and 2, UNIT_ONLY rule, prelude-as-one-unit */

/* Table. */
SatId sattab_add(GenCtx *g, const Sat *s);                  /* copies; no checks */
uint32_t sattab_count(const GenCtx *g);
typedef struct SatList { const SatId *ids; uint32_t n; } SatList;
SatList sattab_candidates(const GenCtx *g, ReqId r, const Type *first_arg);   /* bucket(first_arg) then WILD, insertion order */
SatList sattab_of_req(const GenCtx *g, ReqId r);    /* all buckets; coherence uses it only for a WILD first argument */

/* Coherence (H.2). */
bool sat_overlap(GenCtx *g, const Sat *a, const Sat *b, const Type ***tuple);   /* tuple: unified args, arena */
uint32_t coh_add(GenCtx *g, const Sat *s);                  /* E507/E506 checks, then sattab_add; returns errors, 0 = added */
uint32_t coh_check_all(GenCtx *g);                          /* every pair per requirement; used at link (H.3 link check) */

/* Dispatch (H.4). */
typedef enum { RES_FOUND, RES_ASSUMED, RES_BUILTIN, RES_NONE, RES_WHERE_FAILED, RES_CYCLE, RES_STUCK } ResKind;
typedef enum { RM_STRICT, RM_QUERY } ResMode;
typedef struct Resolution {
    ResKind kind;
    const Sat *sat;                           /* RES_FOUND, RES_WHERE_FAILED */
    Subst sb;                                 /* matched parameters of sat */
    Pred failed;                              /* RES_WHERE_FAILED: innermost failing predicate; RES_CYCLE: the repeated one */
    Pred *chain; uint32_t nchain;             /* predicates being resolved, outermost first */
} Resolution;
Resolution req_resolve(GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n, ResMode mode);
bool req_holds(GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n);
uint32_t diag_unsat(GenCtx *g, Pos at, const Resolution *res, ReqId r, const Type *const *args, uint32_t n, const char *why);  /* E505 + notes */

/* Determining improvement: with the first argument concrete, the other arguments of the unique satisfaction (Requirement 22). */
bool req_improve(GenCtx *g, const Env *e, ReqId r, const Type *const *args, uint32_t n, const Type ***out_args);

/* Compiler-provided satisfactions beyond M3's structural Copy/Zeroable/Integer. */
bool req_builtin(GenCtx *g, const Env *e, PreludeReq k, const Type *t);     /* abstract leaves through env; plain-enum PartialEq/Eq; delegates to ty_is_copy etc. */
bool req_builtin_domain(GenCtx *g, PreludeReq k, const Type *t);            /* is t in what the compiler satisfies (E506 on a user satisfy) */

/* The host M3's typer queries. */
extern const SatHost gen_sat_host;                          /* query -> req_resolve + req_improve; op -> Sat.binds */
void sat_host_install(GenCtx *g);                           /* tc_set_sat_host(g->tcx, &gen_sat_host) with g as self */
#endif
```

`dynobj.h` (M4c scaffold):

```c
#ifndef SC_SEMA_DYNOBJ_H
#define SC_SEMA_DYNOBJ_H
#include "sema/reqs.h"

typedef struct DynBounds { uint8_t bits; const Region *outlives; } DynBounds;   /* outlives NULL when none */

typedef enum { OBJ_OK, OBJ_T_NOT_RECEIVER, OBJ_OWN_PARAMS, OBJ_OWN_CONSTRAINT, OBJ_MULTI_PARAM_REQ } ObjWhy;
bool dyn_object_safe(GenCtx *g, ReqId r, uint32_t *bad_op, ObjWhy *why);     /* E505 reported by the caller */
bool dyn_can_call(DynKind m, bool binding_is_var, SelfMode op);              /* false -> E003 */
bool dyn_consumes(DynKind m, SelfMode op);                                   /* dyn_own + self: own: payload moves, no vtable drop */

typedef struct VtEntry { uint32_t op; Decl fn; SelfMode self; } VtEntry;
typedef struct Vtable {
    ReqId req; const Type *payload; const Sat *sat;
    VtEntry *ents; uint32_t n; bool has_drop;
} Vtable;
Vtable *dyn_vtable(GenCtx *g, const Env *e, ReqId r, const Type *payload);   /* NULL if no satisfaction */

typedef enum { DCO_OK, DCO_NO_SAT, DCO_NOT_OBJECT_SAFE, DCO_BORROW_IN_OWN, DCO_BOUND, DCO_SHARED_TO_MUT, DCO_MODE } DynCoerceRes;
typedef struct DynCoerce { Vtable *vt; DynBounds bounds; } DynCoerce;
DynCoerceRes dyn_coerce(GenCtx *g, const Env *e, const Type *src, const Type *dyn_ty, DynCoerce *out,
                        const void *expr, Pos at);   /* records a DynOutlives for dyn_own(R + a) */
const Type *dyn_reborrow_type(GenCtx *g, const Type *dyn_ty, bool exclusive, const Region *b);   /* &d / ^d on dyn_mut/dyn_own (generics.md §5) */
DynBounds dyn_parse_bounds(GenCtx *g, const ReqId *bound_reqs, uint32_t n, const Region *rg);
#endif
```

`dynobj.h` uses M3's `DB_SEND`/`DB_SYNC` (types.h) and defines no bits of its own. The `TcGenHooks` M4 registers are built in `gen_hooks.c` (`check_item`, `call`, `param_use` from `op_lookup.c`) and `dynobj_ctor.c` (`ctor_dyn`); `gen_stage.c` holds the `generics` plugin, `gen_ctx` and `gen_set_hooks`.

### What later milestones consume from M4

| Consumer | Symbols |
|---|---|
| M5 | `req_builtin(PR_COPY/ZEROABLE)`, `req_resolve` for `Drop`/`Send`/`Sync`, `dyn_consumes`, `gen_ctx` + `gen_set_hooks` (`GenHooks.send_sync`), `gen_dyn_obligations`, `sat_pairs`, `ReqOp.sig`, `Vtable.has_drop`, `Env` |
| M6 | `inst_get`/`inst_count` (incl. `cargs`), `req_resolve` (each requirement call, concrete), `dyn_vtable`, `Sat.binds`, `alias_expand`, the `@sats` and `@inline` readers (M6 writes neither) |
| M7 | `Req.laws`, `Sat.laws`, `Sat.clauses`, `ReqOp.contracts`, `req_bind_known` flags; `tools/laws.tab` (M7 edits modes and proofs there and regenerates `laws.sc`; never hand-edits `laws.sc`) |
| M8 | `coh_check_all` (link-time coherence), the `@sats` section reader/writer of `iface_sats.c` (registered with M2's `iface_register_kind`; M8's name "@sats serialisation"), `sat_overlap` (as named), `req_is_determining` = `(req_get(id)->flags & RQ_DETERMINING)` (no separate function), `req_dispatch` = `req_resolve` (M4's dispatch entry, H.4) |
| M10 | `dyn_*`, the host's `for` answers for dynamic files |

## Execution plan

Conventions for all stages. A task creates or edits the files named in its row, nothing else. `make -C compiler` compiles every new file into `$(B)/libcomp.a` (header-declared calls into files of the same batch are fine, because libraries link only at test time). A unit test runs with `make -C compiler test-unit ONLY=test_X`; `make -C compiler test` is the stage gate. No task edits `compiler/Makefile` or adds an `mk/` fragment. Edits of files M4 does not create are limited to: P01 (M2's `prelude/core.sc`), P14 (M2's `tests/unit/test_prelude.c`), B01 (M4's own headers except `dynobj.h`), B03 (M4's one driver task: its `Options` section in `driver/options.h`, rows in `driver/options.c` and `driver/pipeline.c`), D01 (M4 headers incl. `dynobj.h`), D16 (`docs/spec-issues.md`, append only, and `tests/qrows.d/m4.txt`). Tests use `// q:` headers and `// flags:`. Task ids are unique across stages.

### Stage M4a: requirement core (type level), pool 6

Up to 11 tasks in one batch, 12 in the test batch. Merged alone it adds a library with unit tests and no behaviour visible in `safec`.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| A01 | scaffold | CREATE `src/sema/tyops.h`, `src/sema/generics.h`, `src/sema/reqs.h` (text in Interfaces; one task because each includes the previous) | none | `make -C compiler` |
| A04 | code-1 | CREATE `tests/unit/gfix.h`: `Fx` fixture over M3's `tests/unit/tyfix.h` (`TyCtx`, `TyHost`) plus a fake `GenHost`: `fx_new`, `fx_adt(name, unit, nparams)`, `fx_prim`, `fx_param(owner, idx)`, `fx_ty(adt, args…)`, `fx_ref/mut/own/slice/tuple`, `fx_req(name, unit, nparams, prereqs…)`, `fx_sat(req, unit, nparams, args, where…)`, `fx_unit_prelude`, `fx_imports`, `fx_wk` (fake `GenHost.wk`) | A01 | `make -C compiler test-unit` |
| A05 | scaffold | CREATE `tests/generics/mode`, `tests/coherence/mode`, `tests/dynobj/mode`, `tests/prelude/mode` (one word `typeck`) | none | `make -C compiler test-conf` |
| A06 | code-1 | CREATE `src/sema/tyops_subst.c`: `subst_*`, `ty_apply` (rebuilds through the `ty_*` constructors; binds type, const and named-lifetime parameters), `ty_has_param`, `ty_has_owner` | A01 | `make -C compiler` |
| A07 | code-1 | CREATE `src/sema/tyops_unify.c`: `Unifier` (union-find over `(decl, idx)` variables; occurs check; const terms: parameter binds, `CONST_VAL` by value, `CONST_NEUTRAL` pairs unify and set `neutral_seen`; regions skipped) | A01 | `make -C compiler` |
| A08 | code-1 | CREATE `src/sema/tyops_match.c`: `ty_match` (one-way; a parameter of `owner` binds once and a repeat must be equal after `shape`; rigid parameters equal only to themselves; const terms by interned pointer) | A01 | `make -C compiler` |
| A09 | code-1 | CREATE `src/sema/sigbind.c`: `sig_bind_generic` (unify a generic bound function's signature against the operation signature: the bound function's own parameters flexible, the operation's and the satisfaction's rigid; regions ignored; B.5 "instantiated with the satisfaction's parameters") | A01 | `make -C compiler` |
| A10 | code-1 | CREATE `src/sema/sattab.c`: `SatTable` (arena vectors, `Map` keyed by `(req, bucket)`, WILD bucket, insertion order), `sattab_add`, `sattab_candidates`, `sattab_of_req`, `sat_get`, bucket key function | A01 | `make -C compiler` |
| A11 | code-1 | CREATE `src/sema/orphan.c`: `orphan_head`, `orphan_place` (unit of `R`, unit of head, prelude units as one, `RQ_UNIT_ONLY` rule with declared type as first argument, primitives only in prelude for `RQ_PRELUDE`) | A01 | `make -C compiler` |
| A12 | code-1 | CREATE `src/sema/gen_inst.c`: `InstTable` keyed by `(decl, shape pointers, const-term pointers)` via `hash_combine`, `inst_intern`, `inst_count`, `inst_get` | A01 | `make -C compiler` |
| A13 | code-1 | CREATE `src/sema/reqs_reg.c`: `ReqReg`, `req_add/get/by_decl/count`, `req_op_index`, `req_known`, `req_known_name`, `req_bind_known` (binds each `PreludeReq` to the declaration `GenHost.wk` returns, i.e. M2's `wk_get`, the single source of prelude names; flags: determining, compiler-only, unit-only incl. `Deref`/`DerefMut`, unsafe-ok, structural), `req_closure` (prerequisites, transitive, substituted, deduplicated, cycle guard), `gen_new` | A01 | `make -C compiler` |
| A14 | code-1 | CREATE `src/sema/diag_req.c`: `gen_fmt_pred`, `diag_unsat` (E505 forms: no satisfaction / where failed with the failing clause / cycle with the chain / call-site notes), overlap helper (E506 with both satisfactions, units and unified tuple), placement helper (E507 naming both legal places) | A01 | `make -C compiler` |
| A15 | code-1 | CREATE `src/sema/improve.c`: `req_improve` (first `ndet` arguments concrete: unify the remaining arguments with the unique candidate's, substituted; an argument bound only through the candidate's `where` is improved by recursing into that `where` predicate (forwarding `Iterator(mut(a, I), T) where Iterator(I, T)`; `IntoIter` then `Iterator`), with a depth guard; none or several candidates: false) | A01 | `make -C compiler` |
| A16 | code-2 | CREATE `src/sema/env.c`: `env_new`, `env_add`, `env_add_implied` (substitutes the ADT's `where` with the application's arguments; `self_adt`), `env_has` (`shape` pointer comparison over facts) | A06, A13 | `make -C compiler` |
| A17 | code-2 | CREATE `src/sema/coherence.c`: `sat_overlap` (rename apart by owner, `unif_args` on the whole tuple, determining requirements on the first `ndet` arguments only, `AsSlice`/`AsStr` pair, exact duplicate), `coh_add` (placement via `orphan_place` → E507; compiler-only requirement → `req_builtin_domain` → E506; overlap against `sattab_candidates` (bucket of the first argument plus WILD), or against `sattab_of_req` when the new satisfaction's own first argument is WILD, imported first then own, in insertion order → E506; plain `satisfy Send/Sync` → E506), `coh_check_all` | A07, A10, A11, A14 | `make -C compiler` |
| A18 | code-3 | CREATE `src/sema/dispatch.c`: `req_resolve` (env first for abstract tuples; candidates → `ty_match` → recurse on `where` with an in-progress stack for cycles; `RM_QUERY` maps WHERE_FAILED to NONE; arguments with `TY_VAR` give `RES_STUCK`; builtin answers), `req_holds`, `Resolution` chain | A08, A10, A14, A16 | `make -C compiler` |
| A19 | code-3 | CREATE `src/sema/req_builtin.c`: `req_builtin` (leaf `TY_PARAM` answered by `env_has`, plain-enum `PartialEq`/`Eq` through `TyHost.flags`, everything concrete delegated to M3's `ty_is_copy`/`ty_is_zeroable`/`ty_is_integer_req`, `Send`/`Sync` through the hook), `req_builtin_domain`, and the `ParamOracle(self, param, ParamQ)` answering `PQ_COPY`, `PQ_ZEROABLE` and `PQ_NEEDS_DROP` for a `TY_PARAM` leaf from the environment, registered with `tyctx_set_param_oracle` | A13, A16 | `make -C compiler` |
| A20 | code-4 | CREATE `src/sema/sat_host.c`: `gen_sat_host` (`query` maps M3's requirement declaration to a `ReqId` with `req_by_decl`, then maps `RES_FOUND/ASSUMED/BUILTIN` to `SAT_MATCH` with `out_args` from `req_improve`, `NONE`/`CYCLE` to `SAT_NOMATCH`, `WHERE_FAILED` to `SAT_WHERE_FAILED`, `STUCK` to `SAT_STUCK`; `op` returns the bound function from `Sat.binds`), `sat_host_install` | A15, A18 | `make -C compiler` |
| A21 | test | CREATE `tests/unit/test_gen_subst.c` (bind, nested substitution, lifetimes, const terms, `shape` makes `ref(a,T)==ref(b,T)`) | A06 | `make -C compiler test-unit ONLY=test_gen_subst` |
| A22 | test | CREATE `tests/unit/test_gen_unify.c` (renaming apart, `Vec(T)` vs `Vec(i32)`, `(T, T)` vs `(i32, u8)`, occurs, const terms, neutral) | A07 | `make -C compiler test-unit ONLY=test_gen_unify` |
| A23 | test | CREATE `tests/unit/test_gen_match.c` (repeat parameter, rigid parameters, wrappers, arrays) and `tests/unit/test_gen_sigbind.c` (generic bound function `hash_key(H, …)` bound to `Hash.hash(H, …)` by position; `Vec(T).equals` matched one way; a more general bound function rejected; regions ignored) | A08, A09 | `make -C compiler test-unit ONLY=test_gen_match && make -C compiler test-unit ONLY=test_gen_sigbind` |
| A24 | test | CREATE `tests/unit/test_req_sattab.c` (buckets by head after stripping, WILD scanned always, insertion order) and `tests/unit/test_gen_inst.c` (dedup modulo regions, `[n]T` instantiations differing only in a const argument are two entries, ids stable, first use kept) | A10, A12 | `make -C compiler test-unit ONLY=test_req_sattab && make -C compiler test-unit ONLY=test_gen_inst` |
| A25 | test | CREATE `tests/unit/test_req_orphan.c` (every H.3 example and the Q138 list: `Vec(Point)`, `ref(a, Vec(T))`, `own`, `[]T`, `[N]T`, tuple, `ptr`, `dyn_ref`, parameter; `Drop(ref(a, Vec(T)))` bad; `Deref`/`DerefMut` of a foreign type bad; prelude as one unit) | A11 | `make -C compiler test-unit ONLY=test_req_orphan` |
| A26 | test | CREATE `tests/unit/test_req_coherence.c` (duplicate, `R(Vec(T))` vs `R(Vec(i32))`, `R(T)` vs anything, where ignored, lifetimes ignored, `[N]T` neutral, determining `Iterator` and `IntoIter`, `Deref`, `AsSlice`+`AsStr`, `Iterator(mut(a,I),T)` vs a user `Iterator(mut(a,X),T)`, wrapped vs unwrapped never unify, E507 cases) | A17 | `make -C compiler test-unit ONLY=test_req_coherence` |
| A27 | test | CREATE `tests/unit/test_req_dispatch.c` (generic `PartialEq(Vec(T)) where PartialEq(T)`, failing `where` = `RES_WHERE_FAILED` with the clause, no fallback, cycle, abstract tuple from env, stuck on `TY_VAR`, **Q185 scenario** `for x in ^v`: forwarding satisfaction matches `mut(a, Vec(T))`, `where Iterator(Vec(T), T)` fails, query mode returns NONE) | A18 | `make -C compiler test-unit ONLY=test_req_dispatch` |
| A28 | test | CREATE `tests/unit/test_req_env.c` (prerequisite closure `Hash→Eq→PartialEq`, implied bounds only for own methods, not for another function, `env_has` modulo regions) | A16 | `make -C compiler test-unit ONLY=test_req_env` |
| A29 | test | CREATE `tests/unit/test_req_builtin.c` (Copy list incl. `own`, `mut`, `dyn_mut`, no_copy, aggregates, abstract leaf under env; Integer exactly the integer and `c_*` types; plain enum `PartialEq`; domain; the param oracle for `PQ_COPY`, `PQ_ZEROABLE`, `PQ_NEEDS_DROP`) | A19 | `make -C compiler test-unit ONLY=test_req_builtin` |
| A30 | test | CREATE `tests/unit/test_req_improve.c` (`Iterator(I, ?T)` improves `?T`; `IntoIter`; the forwarding `Iterator(mut(a, Vec(T)), ?T)` improved through the `where` chain; two candidates false; non-determining false) | A15 | `make -C compiler test-unit ONLY=test_req_improve` |
| A31 | test | CREATE `tests/unit/test_req_host.c` (`gen_sat_host.query` over the Q185 scenario, the four `SatResult` values, `op` returns the bound function) | A20 | `make -C compiler test-unit ONLY=test_req_host` |
| A32 | test | CREATE `tests/unit/test_req_diag.c` (golden text of E505 no-satisfaction, where-failed, cycle; E506 with two satisfactions and tuple; E507) | A14 | `make -C compiler test-unit ONLY=test_req_diag` |
| A33 | review | CREATE `docs/reviews/m4a-coherence-dispatch.md`: reviewer checks `coherence.c`, `dispatch.c`, `orphan.c`, `sattab.c`, `improve.c` against rules.md H.2–H.4 and language Q95/Q97/Q138/Q185 | A21–A32 | `make -C compiler test` |
| A34 | review | CREATE `docs/reviews/m4a-env-builtin.md`: reviewer checks `env.c`, `req_builtin.c`, `sat_host.c` against generics.md §1/§4, language §9.8, M3's `SatHost` contract | A21–A32 | `make -C compiler test` |

Width: scaffold 2, code-1 11, code-2 2, code-3 2, code-4 1, test 12, review 2. Critical path: A01 → A07 → A17 → A26 (or A06 → A16 → A18 → A20 → A31). Inherently sequential: the headers (A01) before everything; `env.c` (A16) before dispatch and builtins; dispatch (A18) before the host (A20).

**Stage M4a as built (A16-A32), interface notes for M4b.**  Five additions the
first half needed beyond the interfaces above, each with the reason it could
not be avoided:

- `GenHost.unit_name` (A17): E506 and E507 name the units a satisfaction was
  written in (H.7), and a declaration is not a unit.  `diag_req.c` keeps the
  declaration-naming fallback for a NULL callback.
- `gen_def`/`gen_of` (A16, in `reqs_reg.c`'s registry): `env_add_implied` is
  handed only `S(A1..An)` and must read the `where` of `S`'s declaration, so a
  declaration's `Generics` has to be reachable by `Decl`.  Collect (M4b) records
  them with `gen_def` as it builds the table; `gen_of` answers.
- `GenCtx.curenv` with `gen_set_env`/`gen_env` (A19): M3's ParamOracle is called
  with no `Env` argument, and `ty_is_copy(T)` inside a generic body must see the
  body's `where`.  `gen_check_item` sets it around a body; NULL means the
  conservative answers (a `T` is not Copy, needs no Zeroable, may need a drop).
- `tc_set_sat_host` implemented in `tc.c` (it was declared in `typer.h` and
  nowhere defined): A20's `sat_host_install` is its first caller.
- `req_prelude_of` (A17/A18/A20): the ReqId-to-`PreludeReq` direction that
  `req_bind_known` never exposed, needed by coherence's compiler-only rule,
  dispatch's builtin answers and the host.

Three decisions the tests pinned down, all spec-first:

- **STUCK is about the determining prefix.**  `resolved` cannot answer while a
  determining argument is open, but a determining requirement with its first
  argument concrete *is* answerable when the rest are open - that is the case
  improvement fills in (Requirement 22, `for x in it`).  So `RES_STUCK` is
  decided by the first `ndet` arguments (all of them for a requirement that does
  not determine), not by every argument.
- **Query mode maps every failed `where` clause to "not satisfied"**, not only
  `RES_WHERE_FAILED`: a predicate with no satisfaction at all is the same thing
  to the `Iterator` query of §8.5 (Q185).
- **`req_improve` answers true only when it learned something.**  A unique
  candidate whose chain ends without an answer leaves the tuple as it was; the
  caller keeps its own arguments, which is what `sat_host.c` does.

### Stage M4p: prelude sources, pool 4

Text only; no code depends on it until M4d. Runs beside M4a. `done when` for text files is `sh tools/check_prelude.sh` (M4p creates it in P09; before then `safec --compiler-unit --parse-only FILE`, since P01's bodiless intrinsics are legal only in a compiler-provided unit and plain `--parse-only` reports E114 for them). Prelude unit list and placement of law lines: Open questions 2 and 3.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| P01 | code-1 | EDIT `prelude/core.sc` (M2 task b04 writes a skeleton naming every prelude name): keep and complete in `core.sc` `Option`, `Result` and variants, `Held(a: lifetime, T: type)` (compiler-known struct, no fields, Requirement 34), `Copy`, `Zeroable`, `Integer`, `Drop`, `Send`, `Sync`, `ErrFrom`, `AtomicValue(T)` (spec/lib/atomic.md: satisfied only by libsafec's types, M9), `Task(s: lifetime, R: type)` (opaque compiler-known struct) with its intrinsic methods `join(self: own Task(s, R)) -> Result(R, Cancelled)` and `cancel(self: ref Task(s, R))` (M5 maps them to `IN_TASK_JOIN`/`IN_TASK_CANCEL` through `intrin_by_name`) and `Cancelled` (unit-like struct, Q142), the `Option`/`Result` methods `ok_or`, `ok` as intrinsics; remove from `core.sc` the skeleton entries of every name another prelude file declares (each name is declared in exactly one file, `docs/prelude.md`) | none | `safec --parse-only prelude/core.sc` |
| P02 | code-1 | CREATE `prelude/reqs.sc`: the prelude requirements without laws: `PartialEq`, `PartialOrd`, `Add Sub Mul Div Rem`, `Index IndexRef IndexMut IndexSet` (language §7.1), `AsSlice AsSliceMut AsStr`, `Deref DerefMut`, `Iterator`, `IntoIter`, and the headless forwarding satisfaction `satisfy(a: lifetime, I: type, T: type) Iterator(mut(a, I), T) where Iterator(I, T)` with its bound function `fn iter_mut_next(...)` (Q185). `Eq` and `Ord`, which state laws, are in `laws.sc` (P08, rules.md B.9) | none | `safec --parse-only prelude/reqs.sc` |
| P03 | code-1 | CREATE `prelude/builtins.sc`: every builtin of language §13.1 as an intrinsic declaration (declared here and removed from `core.sc` by P01: `box`, `box_zeroed`, `try_box`, `try_box_zeroed`, `free`, `gc.*`, `raw_ptr`, `drop`, `swap`, `replace`, `take`, `unbox`, `volatile_read/write`, `trap`, `unreachable`, `sleep`, `checkpoint` (Q142, used by M9), `get_unchecked`, `get_unchecked_mut`), with the signatures of the table | none | `safec --parse-only prelude/builtins.sc` |
| P04 | code-1 | CREATE `tools/gen_ints.sh`, `prelude/ints.sc` (generated, committed): for each of `i8 i16 i32 i64 u8 u16 u32 u64 usize isize` and the `c_*` types of §13.2: the Q179 method table as intrinsics (`fn u32.checked_add(self: u32, b: u32) -> Option(u32);`, the shift amounts `u32`, `checked_from(I, x) where Integer(I)`), `PartialEq` and `PartialOrd` satisfactions binding intrinsic `T_equals`, `T_lt`, `T_le`; `char` the same; `bool` gets `PartialEq` only (no `PartialOrd`, generics.md §4, decision R3-5) | none | `sh tools/gen_ints.sh \| diff - prelude/ints.sc` |
| P05 | code-1 | CREATE `prelude/floats.sc`: `f32`, `f64` `PartialEq`/`PartialOrd` satisfactions (no `Eq`/`Ord`), intrinsic `max`, `min`, `total_lt` methods (Q94, Q183) | none | `safec --parse-only prelude/floats.sc` |
| P06 | code-1 | CREATE `prelude/cmp.sc`: headless satisfactions of generics.md §4 "Content equality": `PartialEq`/`PartialOrd` for `str(a)`, `slice(a, T)`, `[N]T` (`satisfy(const n: u64, T: type)`), tuples (arities 2–8, Open question 9), `Option(T)`, `Result(T, E)` with intrinsic bound functions and `where` clauses (`PartialOrd` compound needs `PartialEq(T), PartialOrd(T)`) | none | `safec --parse-only prelude/cmp.sc` |
| P07 | code-1 | CREATE `prelude/index.sc`: `Index IndexRef IndexMut IndexSet` for `[n]T`, `slice(a, T)`, `slice_mut(a, T)`, `str(a)` with `where Integer(K)` (language §7.1 last bullet: `str` and `[]T` only `Index` and `IndexRef`; arrays and `^[]T` all four, `Index` only for `Copy(T)`), intrinsic `has/get/get_ref/get_mut/set` | none | `safec --parse-only prelude/index.sc` |
| P08 | code-1 | CREATE `tools/laws.tab` (one line per law-bearing entry: item, law, mode, reason), `tools/gen_laws.sh`, `prelude/laws.sc` (generated from `laws.tab`, committed; every prelude item that states a law lives here, rules.md B.9 literal, decision R3-3): the `Eq` and `Ord` requirements with their laws exactly as generics.md §4; `Eq` satisfactions for every integer type, `bool` and `char`, `Ord` satisfactions for every integer type and `char` (not `bool`); modes `by test(all())` for 8- and 16-bit types and `bool`, `by assume("§4.1 …")` for 32/64-bit, `usize`, `isize` and every `c_*` type (target-dependent widths, a static file); generic `Eq`/`Ord` satisfactions of `str`, slices, arrays, tuples (2–8), `Option`, `Result` (`by assume` with reasons); the B.9 entries on primitive arithmetic (`add_zero_*`, `mul_one_*`, commutativity, as B.9 lists them; decision R5-11). M7 changes modes and proofs only by editing `laws.tab` and regenerating | none | `sh tools/gen_laws.sh \| diff - prelude/laws.sc` |
| P09 | code-2 | CREATE `tools/check_prelude.sh`: regenerates and diffs `ints.sc` and `laws.sc`; `safec --compiler-unit --parse-only` on every `prelude/*.sc` when `build/safec` exists (the flag is required: every unit declares bodiless intrinsics, §3.1 Q147), else skips with a message | P01–P08 | `sh tools/check_prelude.sh` |
| P10 | code-2 | CREATE `docs/prelude.md`: inventory table mapping every prelude name to the one file that declares it, one line per requirement, satisfaction group and builtin, with the spec row it comes from; the decisions on file split and law lines (R3-3); tuple arity 2–8 (shared with M7's `laws.tab`) | P01–P08 | `test -s docs/prelude.md` |
| P14 | code-2 | EDIT `tests/unit/test_prelude.c` (M2 task b32; cross-milestone edit): diff the union of the names declared in `prelude/*.sc` against the §13.1 table, instead of `core.sc` alone, and fail on a name declared in two prelude files | P01–P08 | `make -C compiler test-unit ONLY=test_prelude` |
| P11 | test | CREATE `tests/unit/test_prelude_fresh.c` (runs `sh tools/check_prelude.sh`, fails on non-zero) | P09 | `make -C compiler test-unit ONLY=test_prelude_fresh` |
| P12 | review | CREATE `docs/reviews/m4p-core.md`: reviewer compares `core.sc`, `reqs.sc`, `builtins.sc` with generics.md §4, language §4.3c/§7.1/§8.5/§9.8/§13.1 and rules.md B.3 | P11 | `make -C compiler test` |
| P13 | review | CREATE `docs/reviews/m4p-sats.md`: reviewer compares `ints.sc`, `floats.sc`, `cmp.sc`, `index.sc`, `laws.sc` with generics.md §4, language §7.1/§13.2 and rules.md B.9 | P11 | `make -C compiler test` |

Width: code-1 8, code-2 3, test 1, review 2. No scaffold. Critical path inside the stage: P04/P08 (generators) → P09 → P11.

**Carried from M2b: b40-b45 coverage.** The twelve fixtures M2b left are M4's
(the behaviour they cover is implemented and probed):
`tests/modules/g_search_quoted/`, `g_search_bare/`, `g_search_std_first/`,
`g_search_I_override/`, `err_ambiguous_import/`, `err_cycle_three/`,
`tests/modules/err_bare_std_quoted_style/`, `tests/resolve/g_hir_all_forms.sc`,
`g_prelude_names.sc`, `g_chain_path.sc`, `err_reserved_always.sc`, and
`tests/modules/ok_computed_path_literal/` (delivered with ISS-156). This
stage's P03-P08 also own the `prelude/*` unit bodies and the Q179
integer-method intrinsics, authoritatively; the roadmap/reviewfix notes that
call those an M2b remainder are stale.

### Stage M4b: HIR integration and conformance, pool 6

Requires M4a, M4p, M2g and M3d merged (M3d's sugar routes `for`, indexing and operators on a `TY_PARAM` operand to `param_use`, which B21–B25 test; M2g provides the HIR payloads, the `.sci` registry and plugins). The conformance tests use `prelude/core.sc` and `reqs.sc`; tests that declare their own requirements need only `core.sc`.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| B01 | scaffold | EDIT `src/sema/generics.h`, `src/sema/reqs.h` (reconcile `GenHost`, `GenHooks`, `Decl`/`Unit` and signatures with the merged M2 `hir.h`/`sema.h`/`prelude.h` and M3 `types.h`/`typer.h`/`hir_core.h`; `dynobj.h` is not touched here, D01 reconciles it after M4c); CREATE `src/sema/gen_hir.h` (inline accessors over M2's HIR: generics, constraints, `as.req`, `as.sat`, `as.law` payloads) | M4a, M2g, M3d | `make -C compiler` |
| B02 | scaffold-2 | CREATE `tests/generics/ok_smoke_generic_fn.sc`: one generic function `max(T: type, a: T, b: T) -> T where Ord(T)` called with `i32`, the stage smoke test | B01 | `test -s compiler/tests/generics/ok_smoke_generic_fn.sc` (the test passes once B18 is merged) |
| B03 | scaffold-2 | M4's one driver task. EDIT `src/driver/options.h` (M4's marked section: `dump_reqs`, `dump_insts`), `src/driver/options.c` (`--dump-reqs`, `--dump-insts` rows), `src/driver/pipeline.c` (Stage row `{"generics", stage_generics}` after M3's `typeck`, naming the `generics` plugin install); CREATE `src/sema/gen_stage.c`: the `generics` `SemaPlugin` (`install` creates the session's `GenCtx`, `gen_ctx`, `gen_set_hooks`, registers M4's `TcGenHooks` through `gen_hooks_install`, the `SatHost` and the param oracle), `stage_generics` calling `gen_check_unit`, `dump_reqs`, `dump_insts` | B01 | `make -C compiler` |
| B04 | code-1 | CREATE `src/sema/collect_gen.c`: `Generics` of every item from HIR (`HT_TYPEOF` in generic signatures resolved once under the item's `Env`, Requirement 35), parameter kinds, outlives indices, `where` to `Pred`, method head parameters, `gen_of`, `gen_collect_unit` driver for the generics phase | B01 | `make -C compiler` |
| B05 | code-1 | CREATE `src/sema/collect_req.c`: `Req` from requirement items (prerequisites, operations with own generics and `self` mode, `HT_TYPEOF` in operation signatures resolved through `tc_resolve_typeof` under the requirement's `Env` (Requirement 35), elided lifetimes kept `RG_ELIDED` for M5, laws kept opaque), `req_bind_known` on prelude names through `GenHost.wk` | B01 | `make -C compiler` |
| B06 | code-1 | CREATE `src/sema/collect_sat.c`: `Sat` from `satisfy` items (parameters, args, where, binds resolved to the bound item, law lines with mode, contract lines `requires/ensures by MODE` into `Sat.clauses`, `unsafe`), call `coh_add` after all of the unit's satisfactions are collected, in source order | B01 | `make -C compiler` |
| B07 | code-1 | CREATE `src/sema/check_wf.c`: `wf_check`, `wf_note`, `wf_drain` (substitute args into the declaration `where`; concrete → `req_resolve` + `diag_unsat`; abstract → `env_has`; E505 with the "restate" hint when an implied bound would have applied elsewhere; propagation through fields; an instantiation of a generic union whose fields break the field rules is E505 naming the field, generics.md §3) | B01 | `make -C compiler` |
| B08 | code-1 | CREATE `src/sema/solve_req.c`: the `OB_REQ` handler registered with `infer_set_handler` for the `where` obligations of generic calls (ready when the arguments are concrete, improvement for `RQ_DETERMINING` through `req_improve`, `OBR_STUCK` while a variable remains; failure → `diag_unsat`), and the scheme generalisation entry used by `scheme.c` | B01 | `make -C compiler` |
| B09 | code-1 | CREATE `src/sema/op_lookup.c`: `param_use` for M3's `TcGenHooks`: lookup in the `Env` for a method call, field access, operator, index, `for` or deref on a `TY_PARAM` operand (qualified `R.op`, unqualified when unambiguous, operator → the requirement of generics.md §4), `gen_e512` with the list of constraints in scope | B01 | `make -C compiler` |
| B10 | code-1 | CREATE `src/sema/alias.c`: `alias_expand` (substitute, wf), generic alias arity check | B01 | `make -C compiler` |
| B11 | code-1 | CREATE `src/sema/iface_sats.c`: the `@sats` section: write/read `Sat` and generics references, registered with M2's `iface_register_kind`; load imported satisfactions with `imported = true` before the unit's own coherence | B01 | `make -C compiler` |
| B12 | code-1 | CREATE `src/sema/decl_rules.c`: declaration rules: `where` on `struct`/`enum`/`union` requirement-only (Requirement 2), generic union rules, prerequisite cycles, requirement parameter kinds, `deref_check_self_methods` (E321), parameters-occur-in-args rule of B.5 | B01 | `make -C compiler` |
| B32 | code-1 | CREATE `src/sema/iface_inline.c`: the `@inline` section (decisions R3-6, R4-3): writes the bodies of exported generic functions and of functions importers unfold under C.5 with M2's HIR s-expression serialiser, reads them back into HIR on import; registered with `iface_register_kind` | B01 | `make -C compiler` |
| B13 | code-2 | CREATE `src/sema/check_sat.c`: satisfaction checks (Requirement 11): arity, prerequisites via `req_resolve` (E505), bindings complete and no unknown name (E508), each bound function against the operation signature: `sig_bind_generic` for a generic bound function, then `ty_apply` and region-erased comparison (`shape`, E300), the pair recorded for `sat_pairs` (M5 checks lifetimes), bound function's own `where` implied by the satisfaction's (E505), law-line presence (missing or extra: E508), contract lines only for clauses the operation has (E508), `unsafe` only on `Send`/`Sync`, body checked once in its `Env` | B04, B05, B06 | `make -C compiler` |
| B14 | code-2 | CREATE `src/sema/check_call.c`: `gcall_open` (explicit all-or-none E309, kinds E308, an explicit lifetime argument E308, omitted `T: type` as fresh variables from `infer_fresh`), `gcall_close` (each `where` predicate substituted and resolved, E505 with the generic's definition and the call site, `inst_intern` with type and const arguments), E305 at calls of inferred functions | B04, B07 | `make -C compiler` |
| B15 | code-2 | CREATE `src/sema/check_body.c`: for each generic definition build `Env` (where, closure, implied bounds for methods of `S` and satisfactions with first argument `S(params)`), set the environment with `tc_set_genv`, call `tc_check_fn_body`, drain `wf`, skip instantiations | B04, B07, B09 | `make -C compiler` |
| B16 | code-2 | CREATE `src/sema/scheme.c`: generalisation of private functions with omitted types: `Req` obligations → inferred `where`, `HasField`/`HasMethod` on an unconstrained variable → E311, plain-value-type restriction (E305 left to M3), recursive functions monomorphic | B04, B08 | `make -C compiler` |
| B17 | code-2 | CREATE `src/sema/gen_hooks.c`: `gen_hooks_install(GenCtx*)` fills M3's `TcGenHooks` (`check_item`: collect and check generic items; `call`: opens and closes a `GCall`, types the call from the instantiated signature; `param_use` from B09; `ctor_dyn` from C08 when linked, else NULL) and calls `tc_set_gen_hooks`; sets `GenCtx.tcx`; `sat_host_install` | B04, B09 | `make -C compiler` |
| B18 | code-2 | CREATE `src/sema/gen_driver.c`: `gen_check_unit` order: collect generics, collect requirements, collect satisfactions + coherence, declaration rules, satisfaction checks, `wf_drain`, bodies; owns the `GenCtx` of a session; `gen_dump_reqs` and `gen_dump_insts` (sorted golden formats) | B04–B06, B12 | `make -C compiler` |
| B19 | test | CREATE `tests/generics/err_e505_*`: `missing_sat`, `where_failed`, `float_ord`, `ptr_equals`, `fnptr_equals`, `cycle`, `prereq_at_satisfaction`, `integer_float`, `no_fallback_second_sat`, `not_iterable` | B18 | `sh compiler/tests/run.sh generics` |
| B20 | test | CREATE `tests/generics/err_e505_wf_*`: `concrete_cell_string`, `abstract_missing`, `propagate_holder`, `own_method_ok_other_fn_err`, `satisfaction_first_arg_implied_ok`, `alias_wf`, `union_inst_field` (E505 naming the field), `dyn_payload_wf` (`alias_wf` and `dyn_payload_wf` `// skip:` until M4c) | B18 | `sh compiler/tests/run.sh generics` |
| B21 | test | CREATE `tests/generics/err_e512_*`: `method_on_param`, `plus_without_add`, `eq_without_partial_eq`, `field_of_param`, `qualified_op_ok`, `unqualified_ambiguous`, `implies_prereq_ok` | B18 | `sh compiler/tests/run.sh generics` |
| B22 | test | CREATE `tests/generics/ok_*`: generic fn, `T` explicit and inferred, methods on generic types, generic alias, nested generics, `const n` arrays, requirement with own type parameters (`Hash`-shaped, Q175), `err_e309_partial_args`, `err_e308_kind`, `err_e308_lifetime_arg` (explicit lifetime argument at a call) | B18 | `sh compiler/tests/run.sh generics` |
| B23 | test | CREATE `tests/generics/ok_for_*`, `err_for_*`: generic code over iterators (`where Iterator(I, T)` in a body, `for` over a `TY_PARAM` with the constraint, E512 without it), `for x in ^v` falling through to `IntoIter` (Q185) with a local `Vec`-shaped generic type, `IntoIter` + `Iterator` with generic satisfactions, item type improved by the determining first argument; non-generic `for` forms are M3's tests | B18 | `sh compiler/tests/run.sh generics` |
| B24 | test | CREATE `tests/generics/ok_index_*`, `err_index_*`: generic user types satisfying the four `Index*` requirements, an `Index(T, K, V)` constraint used in a body in value, shared, exclusive and assignment contexts, missing `IndexMut` E505, indexing a `TY_PARAM` without a constraint E512, `Deref` once on a generic guard; non-generic forms are M3's tests | B18 | `sh compiler/tests/run.sh generics` |
| B25 | test | CREATE `tests/generics/ok_deref_*`, `err_e321_deref_self_method`, `ok_scheme_*`, `err_e311_scheme_field`: private polymorphic functions, `HasField` ambiguity | B18 | `sh compiler/tests/run.sh generics` |
| B26 | test | CREATE `tests/coherence/err_e506_*` (directories where units are needed): `duplicate`, `generic_overlaps_concrete`, `blanket_overlaps_all`, `where_does_not_disambiguate`, `iterator_two_per_first_arg`, `intoiter_two`, `deref_two_u`, `asslice_and_asstr`, `plain_enum_partial_eq`, `plain_satisfy_send`, `user_partial_eq_slice`, `user_iterator_mut_forwarding` | B18 | `sh compiler/tests/run.sh coherence` |
| B27 | test | CREATE `tests/coherence/err_e507_*` and `ok_orphan_*`: user unit for prelude requirement on `i32`, `ref(a, Vec(T))` in user unit, `satisfy Drop(ref(a, Vec(T)))`, `satisfy Deref(Foreign)` outside `Foreign`'s unit, `unsafe satisfy Send(own(Vec(T)))`, headless `satisfy(T) R(T)` outside `R`'s unit, tuple/`ptr`/`dyn` first argument; ok: requirement unit for primitives, head unit via `ref`/`own`/`[N]T`, wrapped and unwrapped never unify | B18 | `sh compiler/tests/run.sh coherence` |
| B28 | test | CREATE `tests/coherence/err_e508_*`, `err_e300_bound_fn_*`, `err_law_line_missing`, `ok_sat_*`: extra clause, unknown operation, bound function more general than the signature (region-erased), generic bound function bound by position (`const hash = hash_key` with its own `H`) ok, `requires by m` on an operation without `requires` (E508); the lifetime cases of Q154 (lifetime-renamed ok, lifetime mismatch E300) are tested by M5 | B18 | `sh compiler/tests/run.sh coherence` |
| B29 | test | CREATE `tests/unit/test_gen_iface.c` (round-trip of `Sat` records through a fake writer/reader pair, imported flag) and `tests/generics/ok_reqs_dump.sc` with golden `ok_reqs_dump.reqs` (`// dump: reqs`) | B11, B18 | `make -C compiler test-unit ONLY=test_gen_iface` && `sh compiler/tests/run.sh generics/ok_reqs_dump` |
| B33 | test | CREATE `tests/unit/test_gen_inline.c` (round-trip of a generic body through `@inline` with a fake writer/reader; an unknown entry is preserved) | B32 | `make -C compiler test-unit ONLY=test_gen_inline` |
| B34 | test | CREATE `tests/generics/ok_typeof_*.sc`, `err_typeof_*.sc` (`// q: Q199`): `fn add(T: type, a: T, b: T) -> typeof(a + b) where Add(T)` called with `i32` and `f64`; `typeof` in a requirement operation's signature; the same without `Add(T)` is E512; `typeof` in a satisfaction's bound function; a dumped instance (`// dump: insts`) shows no `typeof`; and `tests/prelude/ok_held.sc` (`// q: Q205`): `Held(a, T)` as a field type of a generic struct type-checks | B18 | `sh compiler/tests/run.sh generics` |
| B30 | review | CREATE `docs/reviews/m4b-sat-wf.md`: reviewer checks `collect_*`, `check_sat`, `check_wf`, `decl_rules` against Requirements 2, 11, 14, 15 and Q156 | B19–B29, B33, B34 | `make -C compiler test` |
| B31 | review | CREATE `docs/reviews/m4b-calls-bodies.md`: reviewer checks `check_call`, `check_body`, `op_lookup`, `scheme`, `solve_req`, `gen_hooks` against Requirements 13, 16, 17, 20–23 and Q99 | B19–B29, B33, B34 | `make -C compiler test` |

Width: scaffold 1, scaffold-2 2, code-1 10, code-2 6, test 13, review 2. Pool 6. Critical path: B01 → B06 → B13 → B26/B27. Sequential: B01 (reconcile) before any code task; B18 needs B04–B06.

### Stage M4c: trait objects, pool 4

Beside M4b; type level only (needs M4a; M3a's `ty_dyn` and `DB_*` bits come with it). C01 creates `dynobj.h`; no M4b task edits it. Conformance for trait objects is in M4d because it needs the checker.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| C01 | scaffold | CREATE `src/sema/dynobj.h` (text in Interfaces) | M4a | `make -C compiler` |
| C02 | code-1 | CREATE `src/sema/dynobj_safe.c`: `dyn_object_safe` (receiver-only `T`, no own type/`const` params or constraints, lifetime params allowed, single type-parameter requirement), `dyn_consumes` | C01 | `make -C compiler` |
| C03 | code-1 | CREATE `src/sema/dynobj_call.c`: `dyn_can_call` table (generics.md §5: `dyn_ref` ref only; `dyn_mut` ref and mut; `dyn_own` ref, mut when `var`, own) | C01 | `make -C compiler` |
| C04 | code-1 | CREATE `src/sema/dynobj_bounds.c`: `dyn_parse_bounds` (`R + Send + Sync + a` into `DB_*` bits and a region), variance note (covariant in `a`) | C01 | `make -C compiler` |
| C05 | code-1 | CREATE `src/sema/dynobj_vtable.c`: `dyn_vtable` (resolve `R(payload)`, one entry per operation with bound function and receiver mode, `has_drop` from the payload's `Drop`) | C01 | `make -C compiler` |
| C06 | code-1 | CREATE `src/sema/dynobj_coerce.c`: `dyn_coerce` (requirement satisfied, object safety, shared never to `dyn_mut`, `own` to `dyn_own` lifetime rule recorded as a `DynOutlives` obligation of the enclosing definition (`gen_dyn_obligations`), thread bounds through `GenHooks.send_sync`) | C01 | `make -C compiler` |
| C07 | code-1 | CREATE `src/sema/dynobj_reborrow.c`: `dyn_reborrow_type` (`&d` → `dyn_ref`, `^d` → `dyn_mut`, `^` on `dyn_ref` is E003 at the caller) | C01 | `make -C compiler` |
| C08 | code-1 | CREATE `src/sema/dynobj_ctor.c`: strong `ty_ctor_dyn` (elaborates `dyn_ref(a, R)`, `dyn_mut(a, R)`, `dyn_own(R + Send + a)` from `HirTy` to `ty_dyn`, E505 when `R` is not object-safe or not a requirement, `wf_note` for the payload) | C01 | `make -C compiler` |
| C09 | test | CREATE `tests/unit/test_dyn_safe.c` (`PartialEq` not safe, `Writer`-shaped with lifetime parameter safe, own type parameter not safe, constraint not safe, two-parameter requirement not safe) | C02 | `make -C compiler test-unit ONLY=test_dyn_safe` |
| C10 | test | CREATE `tests/unit/test_dyn_call.c` (full mode × receiver table incl. `var` binding, consuming call) | C03 | `make -C compiler test-unit ONLY=test_dyn_call` |
| C11 | test | CREATE `tests/unit/test_dyn_vtable.c`, `tests/unit/test_dyn_bounds.c` (entries in operation order, drop flag, `R + Send + a`) | C04, C05 | `make -C compiler test-unit ONLY=test_dyn_vtable && make -C compiler test-unit ONLY=test_dyn_bounds` |
| C12 | test | CREATE `tests/unit/test_dyn_coerce.c`, `tests/unit/test_dyn_reborrow.c` (all `DynCoerceRes` outcomes; a `dyn_own(R + a)` coercion records one `DynOutlives`; `ty_dyn` built with the right kind, bits and region) | C06, C07, C08 | `make -C compiler test-unit ONLY=test_dyn_coerce && make -C compiler test-unit ONLY=test_dyn_reborrow` |
| C13 | review | CREATE `docs/reviews/m4c-dyn.md`: reviewer checks `dynobj_*` against generics.md §5, Q135, Q154, rules.md H.6 | C09–C12 | `make -C compiler test` |

Width: scaffold 1, code-1 7, test 4, review 1. Pool 4 (the stage is small and shares the pool budget with M4b).

### Stage M4d: gate, stubs, `map.sc`, remaining conformance, pool 5

Requires M4b, M4c and M4p merged.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| D01 | scaffold | EDIT `src/sema/generics.h`, `src/sema/reqs.h`, `src/sema/dynobj.h` (the one reconcile of `dynobj.h` with M4b's headers) only if the merge changed a signature; CREATE `tests/generics/map_stubs/std/` and `tests/prelude/ok_load.sc` (empty program, checks that the whole prelude loads and every `PreludeReq` is bound) | M4b, M4c, M4p | `sh compiler/tests/run.sh prelude` |
| D02 | scaffold-2 | EDIT `src/sema/gen_stage.c`: after checking the prelude units, assert every `PreludeReq` is bound (internal error naming the missing name) | D01 | `make -C compiler` |
| D03 | code-1 | CREATE `tests/generics/map_stubs/std/vec.sc`: `Vec(T)` with `new`, `push`, `len`, `has`, `get`, `get_ref`, `get_mut`, `set`, `as_slice`, `as_slice_mut`, `equals`, `lt`, `le`, `hash`, the satisfactions of spec/lib/vec.md lines 53–72 (`Index` with `Copy(T)`, `IndexRef`, `IndexMut`, `IndexSet`, `AsSlice`, `AsSliceMut`, `PartialEq`, `Eq`, `PartialOrd`, `Ord`, `Hash`, `IntoIter`/`Iterator` with `VecIter`, `VecIterMut`, `VecIntoIter`); every body is `unreachable();` or a field read | D01 | `sh compiler/tests/run.sh generics` |
| D04 | code-1 | CREATE `tests/generics/map_stubs/std/hash.sc`: `Hasher`, `Hash` (the requirement block of spec/lib/hash.md lines 46–60, verbatim), `SipHash13` with inherent `keyed`, `write`, `finish`, `satisfy Hasher(SipHash13)`, `Hash` for the integer types with `law consistent by assume("stub")`, bodies `unreachable();` | D01 | `sh compiler/tests/run.sh generics` |
| D05 | code-2 | CREATE `tests/generics/map_check.sh` (`script` mode): runs `safec --check -I tests/generics/map_stubs "$SAFEC_REPO/spec/examples/map.sc"` on the unmodified spec file (corrected by the spec edit of decision R3-1) and expects exit 0, `// q: Q99 Q156 Q175 Q97 Q139` in its header | D03, D04 | `sh compiler/tests/run.sh generics/map_check.sh` |
| D06 | code-2 | CREATE `tests/generics/err_map_missing_eq.sc`: a `map.sc`-shaped unit whose `Key` satisfies `Hash` (with its `consistent` law line) but not `Eq`; expects exactly one E505 at `satisfy Hash(Key)` naming the prerequisite `Eq(Key)` | D03, D04 | `sh compiler/tests/run.sh generics/err_map_missing_eq` |
| D07 | test | CREATE `tests/prelude/ok_cmp_*.sc`: `==`/`<` on `str`, slices, arrays, tuples, `Option`, `Result`, plain enum (also one with `: u8` and explicit `= e` discriminants, `// q: Q200`), `bool` (`==` only), `char`; `err_e505_bool_lt.sc` (`<` on `bool`, no `PartialOrd(bool)`); floats compare with `<` but `max(T)` `where Ord(T)` with `f64` is `err_e505_float_ord.sc` | D01 | `sh compiler/tests/run.sh prelude` |
| D08 | test | CREATE `tests/prelude/ok_index_*.sc`, `err_index_*.sc`: arrays, slices, `str` with any integer index, `x[k] = e` on array, `str` has no `IndexMut` (E505), `Integer` constraint on the index type | D01 | `sh compiler/tests/run.sh prelude` |
| D09 | test | CREATE `tests/prelude/ok_integer_*.sc`, `err_integer_*.sc`: `Integer(T)` for `i32`, `c_int`, `usize`, not `bool`/`f64`/enum; user `satisfy Integer` E506; `T.checked_from(I, x)` | D01 | `sh compiler/tests/run.sh prelude` |
| D10 | test | CREATE `tests/prelude/err_e506_*.sc`, `err_e507_*.sc`: `satisfy PartialEq([]Point)` E506, `satisfy Eq(E)` for plain enum E506, user `Iterator(mut(a, X), T)` E506, `satisfy Ord(i8)` in a user unit E507 | D01 | `sh compiler/tests/run.sh prelude` |
| D11 | test | CREATE `tests/dynobj/err_*.sc`: not object-safe requirement (`PartialEq`) E505, `dyn_ref` calling `self: mut` E003, `dyn_mut` from `ref` E300/Q27, `dyn_own` with borrow payload, own-param operation, non-`Send` payload into `dyn_own(R + Send)` and a borrow payload into `dyn_own(R + a)` (both `// skip:` until M5's hook and obligations are merged) | D01, C13 | `sh compiler/tests/run.sh dynobj` |
| D12 | test | CREATE `tests/dynobj/ok_*.sc`: `dyn_ref(_, Error)`-shaped, `dyn_mut(a, Writer)`, `dyn_own(R)` consuming call, `dyn_own(R + a)`, reborrow `&d`/`^d`, coercion at argument and return boundary, `as` | D01, C13 | `sh compiler/tests/run.sh dynobj` |
| D13 | test | CREATE `tests/generics/ok_alias_hashmap.sc`: `type Map(K, V) = HashMap(K, V, SipHash13);` with `Map.new()` and `m.get(k)` through the alias (Q175), WF through the alias, with the D03/D04 stubs | D03, D04 | `sh compiler/tests/run.sh generics/ok_alias_hashmap` |
| D14 | test | CREATE `tests/generics/ok_inst_dump.sc` with golden `ok_inst_dump.insts` (`// dump: insts`, `--dump-insts` from B03/B18): the instantiation table of a small program, deduplicated, with a `const n` instantiation pair | D01 | `sh compiler/tests/run.sh generics/ok_inst_dump` |
| D15 | test-2 | CREATE `docs/generics-impl.md`: what M4 implements, each reading chosen where the spec is silent, how M5/M6/M7/M8 call in (Interfaces table) | D05–D14 | `test -s docs/generics-impl.md` |
| D16 | test-2 | EDIT `docs/spec-issues.md`: append the entries of the Open questions below in the file's entry format; CREATE `tests/qrows.d/m4.txt` (M4's only due/waiver file: `Qn due M4` for every row M4 tests, `Q71 due M6`, `Q126 due M3`, `Q147 due M2`, `Q178 due M7`, `n/a` lines with reasons) | D05–D14 | `make -C compiler qcheck STRICT=1 DUE=M4` |
| D17 | review | CREATE `docs/reviews/m4d-final.md`: reviewer runs the whole suite, checks every Q row in the Related line has a `// q:` test (`make -C compiler qcheck`) and Requirement 33 | D15, D16 | `make -C compiler test` |

Width: scaffold 1, scaffold-2 1, code-1 2, code-2 2, test 8, test-2 2, review 1. Pool 5. Critical path: D01 → D03/D04 → D05.

### Totals

| Stage | Tasks | Max width | Pool | Runs |
|---|---|---|---|---|
| M4a | 32 | 12 (test) | 6 | first |
| M4p | 14 | 8 | 4 | beside M4a (after M2b) |
| M4b | 34 | 13 (test) | 6 | after M4a, M4p, M2g, M3d |
| M4c | 13 | 7 | 4 | beside M4b |
| M4d | 17 | 10 (test) | 5 | last |

110 tasks, widest batch 13. M4a plus M4p together use 10 workers, M4b plus M4c 10: the orchestrator should run each pair as two `/execute` runs with pools of 6 and 4.

Milestone critical path in one line: M3a → A01 → A07/A10 → A17/A18 → A26/A27 → (M2g, M3d) → B01 → B06 → B13 → B26/B27 → D03/D04 → D05 (`map.sc`).

## Open questions

Each goes to `compiler/docs/spec-issues.md` (task D16) with the reading implemented; decided entries cite the user's decision.

1. **Error codes missing for declaration-level failures. Decided, provisional (R3-2).** Spec says "an error at the declaration" (Q156: a proposition or lifetime-outlives constraint in a type's `where`; generics.md §3: generic union without `Copy(T)` on every parameter, or with a lifetime parameter), "an error" for a prerequisite cycle (rules.md B.3), for a missing `law` line (B.5), for a parameter not occurring in the argument list (B.5), for a user `satisfy Copy/Zeroable/Integer` (G.4.0) and for an explicit lifetime argument at a call (borrow-checker.md §10.6). Codes used: E505 for the where/union/cycle cases; E506 for compiler-provided requirements and plain `satisfy Send/Sync`; E508 for a missing law line and a parameter not in the arguments; E308 for an explicit lifetime argument. The spec edit records them; §15.2 numbers may replace them later.
2. **Several prelude units and H.3. Decided (R3-3).** All `prelude/*` units are one unit for H.3 place 1 and for G.4.0, and each imports the earlier ones so C1 sees every satisfaction. The spec edit extends the unit list of modules-and-tooling.md §5 (`c99.sc` stays M2/M6's).
3. **Where laws live. Decided (R3-3).** B.9 read literally: every prelude item that states a law (the `Eq`/`Ord` requirements, satisfactions with law lines, the B.9 entries) is in `prelude/laws.sc`, generated from `tools/laws.tab`; `reqs.sc` and the other files state none.
4. **Implied bounds for a wrapped first argument.** Q156 says implied bounds hold "in satisfactions whose first argument is `S(params)`". Satisfactions such as `IntoIter(ref(a, Vec(T)), …)` have `ref(a, S(T))`. Reading: literal, only a first argument that is exactly `S(params)`; the wrapped form restates the constraint. Widening later is compatible, as Q156 notes.
5. **`Index*` determining or not. Decided (R3-4): H.2 literally.** Only the six listed requirements are determining. M3's index desugaring queries M4's satisfaction host, which takes the unique candidate for `(T, K)` and reports E311 at the use when two exist.
6. **Contract refinement identity.** B.5 discharges "at once" when the bound function's `requires` equals the operation's after substitution, but `Map.get`'s `requires(self.has(key))` and `Index.get`'s `requires(has(self, key))` differ syntactically (a method call versus a requirement operation). M4 stores both and checks nothing; M7 must decide (normalise requirement operations to the satisfaction's bound functions).
7. **`spec/examples/map.sc` did not type-check as written. Decided (R3-1): the spec file is corrected** (`PartialEq`/`Eq` for `Key`, the three `Eq` law lines, the `equals` binding and the `consistent` law line). D05 checks the real file; D06 keeps an E505 test for a missing prerequisite.
8. **Trait objects over requirements with several parameters.** `dyn_bound = path {+ path}` has no argument list, and object safety speaks of one `T`. Reading: only a single-type-parameter requirement is allowed in `dyn_*`; any other is E505 "multi-parameter requirement".
9. **Tuple arity of prelude satisfactions.** generics.md §4 says "tuples per arity" with no bound. Reading: arities 2–8 in `prelude/cmp.sc` and `laws.sc`; a larger tuple has no satisfaction.
10. **Unqualified requirement operations from two constraints.** generics.md §4 allows the unqualified name only "when no other name in scope has that spelling"; two constraints that both declare, say, `write`, are not covered. Reading: ambiguity asks for the qualified form (E512 with that hint).
11. **No requirements for unary and bitwise operators.** generics.md §4 binds `+ - * / %`, `== != < <= > >=` only. In a generic body `-x`, `!x`, `~x`, `&`, `|`, `^`, `<<`, `>>` have no requirement and are E512 (language §9.8 says only constrained operators are allowed). Library code that needs them (`Wrapping`-style) is blocked; likely C26.
12. **Const-term equality in overlap.** H.2 uses G.5.2 equality for `[N]T`; the normaliser is M3/M7. Until it exists M4 compares by `term_eq` and treats other neutral pairs as unifying (a possible overlap is reported, H.2 says so). A false E506 is possible for terms that G.5.2 would separate.
13. **`Send`/`Sync` structure and `dyn_own` lifetimes.** The structural rule (concurrency.md §3) and region constraints are M5's. M5's plugin installs `GenHooks.send_sync` through `gen_set_hooks`; `dyn_own(R + a)` coercions are recorded as `DynOutlives` for M5. Tests that need them carry `// skip:` until M5 is merged.
14. **Forwarding satisfaction body.** `Iterator(mut(a, I), T)`'s bound function calls `next` through a `mut(mut(a, I))`; it must type-check in the prelude (`prelude/reqs.sc`) but its implicit reborrow (language §9.8 Copy bullet) is a borrow-checker rule. Declared with a body if M3's typing accepts it, otherwise as an intrinsic.
15. **Generic bound function constraints.** B.5 says bound functions "may be generic; they are instantiated with the satisfaction's parameters", but not whether a bound function's `where` must be implied by the satisfaction's `where` or is checked per instantiation. Reading: implied at the definition (E505 at the `const` line), which keeps "checked once".
16. **Requests R1–R5 to M3. Resolved.** M3 accepted all five as `TcGenHooks.param_use`, `tc_check_fn_body`/`tc_set_genv`, `ParamOracle` with `tyctx_set_param_oracle`, the `DB_*` bits and `R + a` in `Type.rg`, and `SatHost.query` with `TF_HAS_PARAM` arguments.
17. **E505 ownership. Resolved.** M3 reports E505 at `?`, comparison, indexing and `for` from the host's answer on concrete operands; on an abstract operand M3 calls `param_use`, and M4 reports E512 there (language §9.8). M4 reports E505 for generic calls, satisfaction prerequisites, well-formedness and trait objects.
