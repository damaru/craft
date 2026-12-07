# PRD: SafeC compiler M4, generics and requirements: generic items checked once, requirement tables, coherence, dispatch, trait objects, the real prelude

Status: draft
Workspace: existing (`compiler/` on master; M0 base layer present; M0 scaffold, M1, M2 and M3 planned in parallel, none merged yet)
Parent: docs/plans/safec-compiler.md (milestone M4)
Depends on: docs/plans/compiler-m0-scaffold.md (runner, `Diags` notes API, `vec.h`/`map.c`, driver stage table); docs/plans/compiler-m1-front-end.md (parser, `--parse-only`); docs/plans/compiler-m3-core-types.md (`sema/types.h`, `infer.h`, `typer.h`, `SatHost`, weak hooks, desugaring of operators, indexing, `for`, `Deref`); the M2 plan (HIR, resolver, `.sci`, prelude loader; not on disk when this plan was written, so what M4 takes from M2 is listed under "Assumed from M2")
Related: spec/generics.md §1–§5; spec/rules.md §B.3, §B.5, §B.9, §G.4.0, §H.1–§H.8; spec/language.md §6.7, §7.1, §7.2, §8.5, §9.8, §9.9, §13.1, §13.2, §15.2, Annex A rows Q71 Q77 Q85 Q93 Q94 Q95 Q97 Q98 Q99 Q100 Q109 Q126 Q135 Q136 Q138 Q139 Q140 Q147 Q154 Q155 Q156 Q175 Q178 Q179 Q184 Q185; spec/type-inference.md §2–§6; spec/grammar.md §2.2–§2.5; spec/lib/vec.md, hash.md, map.md (only the satisfactions and requirements the stubs need); spec/examples/map.sc; spec/dyn.md (only to keep trait objects and `Dyn` apart)

## Problem

The prototype has no generics at all. `experiments/prototype/src/types.c` (324 lines) has no type parameter variant; `check.c` rejects `requirement`, `satisfy` and generic parameters through `ast_gate`, and the AST keeps only parse nodes (`I_REQ`, `I_SATISFY`, `I_GENERICS`, `I_WHERE`, `I_CONSTRAINT`, `src/ast.h` lines 93–104). Nothing carries over except those node shapes. Yet almost every library module and the prelude itself (`PartialEq`/`Ord` by borrow, `Iterator`/`IntoIter`, `Index*`, `AsSlice`, `Deref`, `Hash`, `Integer`) is written in them, and `spec/examples/map.sc` cannot be checked without them.

After M3 the compiler types non-generic code. M4 must add the part of the spec that was decided last and tested least:

- **Generics checked once (Q99).** A generic body is checked with each parameter abstract; an instantiation reports only E505/E500/G.5. That needs an assumption environment, an operation lookup that says E512, and a well-formedness check of every written type against the `where` of its declaration with narrow implied bounds (Q156).
- **Requirements and satisfactions.** Tables with prerequisites (Q94), operations with their own type parameters (Q175), lifetime elision in signatures (Q154), laws (parsed only), placement by the orphan rule with wrapper stripping (H.3, Q138), coherence by unification (H.2, Q97), determining requirements (Q85, Q95, Q155, Q139), dispatch by one-way matching (H.4) with the one non-fatal exception (§8.5, Q185).
- **Compiler-provided satisfactions and operator resolution.** `Copy`, `Zeroable`, `Integer`, plain-enum `PartialEq`/`Eq`; the lowering of `==`, `<`, indexing, `for` and `Deref` to requirement operations, which M3 needs as soon as a program uses a non-primitive operand.
- **Trait objects (Q135, Q154).** Object safety, call modes, coercions, bounds and the vtable descriptor.
- **A real prelude.** `prelude/*.sc` is real SafeC with intrinsic declarations (Q147), not a compiler table. It does not exist yet.

## Goal

At the end of M4 the compiler checks all of the above on real programs:

- Generic functions, methods, structs, enums, unions, aliases and satisfactions are collected, checked once at the definition, and every use is checked for constraints only. `safec --check` reports E505, E506, E507, E508, E512, E309, E308 and E321 with the spec's wording.
- The requirement and satisfaction tables, coherence check, dispatch and the instantiation table exist as a library other milestones call. M5 reads the vtable and Copy answers, M6 resolves each requirement operation at monomorphisation, M7 reads the retained laws, M8 calls the link-time coherence check.
- `compiler/prelude/*.sc` holds every prelude requirement and satisfaction named in generics.md §4 and language.md §13.1, and checks like any unit.
- Pass condition (parent plan): the E505, E506 and E507 suites pass, and `spec/examples/map.sc` type-checks against stub `std/vec` and `std/hash` written for the tests.

## Non-goals

- **No monomorphisation, mangling or C emission** (M6). M4 only interns instantiations (`InstTable`) and exports `Resolution` per requirement call so M6 can pick the bound function. The linkage rule of Q71 is not implemented.
- **No law checking, no contract refinement checking, no proof terms** (M7). Laws and `law` lines are parsed, name-resolved by M2, stored, and checked only for presence. `requires`/`ensures` of requirement operations are stored; whether a bound function's clauses refine them is not decided (Open question 6).
- **No borrow, move or drop checking** (M5). Where the spec puts a rule in §10 (`dyn_own` lifetime coercion, `Send`/`Sync` structure, implicit reborrows) M4 emits the constraint to a hook and is permissive until M5 provides the hook.
- **No `safec test`, no `Dyn` runtime, no dynamic files** (M10). Trait objects are only the statically typed `dyn_*` constructors; `Dyn` (spec/dyn.md) is separate.
- **No library other than the prelude.** The stubs `std/vec` and `std/hash` of the tests have bodies of `unreachable();` and are not the library (parent Non-goals; the library is a separate plan after M6).
- **`prelude/c99.sc`** (the C library table, language.md §13.3) is not M4: it belongs to the `cinclude` work of M2/M6.
- **No change to the spec.** Gaps go to `compiler/docs/spec-issues.md` (Open questions).

## Requirements

Numbers are local to M4. They refine parent Requirements 12–15 (and 11 for trait objects).

### Declarations and tables

1. Every generic item has a `Generics` record: `T: type`, `a: lifetime` (with `b: lifetime + a` outlives bounds, grammar §2.2) and `const n: T` parameters (T an integer, `bool` or `char` type), plus its `where` predicates `R(T1…Tn)`. `where T: R` is stored as `R(T)` (grammar §2.2 `constraint`, language §9.8). Applies to `fn`, methods (type-head parameters first, then the function's own, generics.md §1), `struct`, `enum`, `union`, `type` aliases, requirements, operations of requirements and satisfactions.
2. `where` on a `struct`, `enum` or `union` admits requirement constraints only. A proposition constraint or a lifetime-outlives constraint is an error at the declaration (Q156, generics.md §1). A generic `union` has no lifetime parameter and every type parameter occurs in a `Copy(T)` constraint of its `where` (generics.md §3, Q136). The error code is Open question 1.
3. A requirement is recorded with its parameters, prerequisites (its `where`, acyclic, Q94), operations and laws. An operation keeps its receiver mode (`self: ref/mut/own(T)` or none, language §6.7), its own type, lifetime and `const` parameters and `where` (Q175), and its `requires`/`ensures` as unchecked syntax. Each elided lifetime in an operation signature becomes a fresh lifetime parameter of that operation (Q154, borrow-checker.md §10.6 Elision).
4. Laws of a requirement (`law name(params) -> prop;`) are kept as opaque HIR with their name and parameter count. The prop expression is not type-checked in M4.
5. A satisfaction `satisfy[(params)] R(args) [where ...] { const op = f; law l by mode; }` is recorded with its generic parameters, argument tuple, `where`, `unsafe` flag, bindings and law lines. Each parameter must occur in the argument list (rules.md B.5).

### Placement and coherence

6. Orphan rule (H.3, Q95, Q138): the head of the first argument is found by stripping `ref`, `mut`, `own`, `gc`, `[]T`, `slice_mut(a, T)` and `[N]T` from the outside, one at a time; the first declared `struct`/`enum`/`union` is the head; reaching `ptr`, a tuple, a function or closure type, `dyn_*` or a type parameter means no head. A satisfaction is legal in the unit of `R` or in the unit of the head, otherwise E507. `Drop`, `unsafe satisfy Send/Sync` and methods are legal only in the declaring unit of the type, with the declared type itself as first argument (`satisfy Drop(ref(a, Vec(T)))` is E507).
7. Prelude requirements are satisfied for primitives only in prelude units; a user requirement may be satisfied for primitives in its own unit (G.4.0). The prelude units count as one unit for H.3 (Open question 2).
8. Coherence (H.2, Q97): within the program, two satisfactions of one requirement overlap when their argument tuples unify after renaming parameters apart, ignoring `where` and all lifetimes (arguments and parameters). A value argument unifies with a parameter and with a closed term equal under G.5.2; two non-identical neutral terms count as unifying. Overlap and exact duplicates are E506; the diagnostic names both satisfactions, their units and the unified tuple (H.7). Checked when each unit is compiled against the satisfactions of its imported interfaces, and again by `coh_check_all` for the link step.
9. Determining requirements: `Iterator` (first argument determines `T`), `IntoIter`, `Deref`, `DerefMut`, `AsSlice`, `AsSliceMut` allow at most one satisfaction per first argument whatever the others are; two satisfactions whose first arguments unify are E506 (rules.md H.2, Q85, Q95, Q139, Q155). A type satisfying both `AsSlice` and `AsStr` is E506 "range-index view satisfied twice" (Q139). No other requirement has the rule and a user requirement cannot declare it.
10. The compiler-provided satisfactions are `Copy` (Q77 list, `pragma(no_copy)` Q184, types needing a drop excluded), `Zeroable`, `Integer` (Q179, exactly the integer types and `c_*` types) and `PartialEq`/`Eq` for every plain enum (Q136). A user `satisfy` of any of them is E506 (they overlap what the compiler provides; Open question 1).
11. A satisfaction is checked where it is written: arity; prerequisites satisfied for its arguments (E505 at the satisfaction); every operation bound by one `const` and no unknown name (E508); each bound function's type equals the operation signature after substitution, compared region-erased (`Type.shape`), no subsumption (E300, rules.md B.3, B.5); the lifetime part of the comparison (elision on both sides, equality up to renaming of lifetime parameters, Q154) needs elision and is M5's (`unit_checks`, task e22 of the M5 plan): M4 records each (operation, bound function) pair for it; every law of the requirement has exactly one `law` line (missing line: Open question 1; extra line: E508); `unsafe satisfy` only for `Send`/`Sync`.

### Dispatch and generic checking

12. Dispatch (H.4): substitute the arguments, one-way match against the candidates of the first argument's bucket plus the headless bucket, check the matched satisfaction's `where` recursively; no fallback; no candidate or a failed `where` is E505 naming requirement, arguments and (second case) the failing clause; a resolution that reaches the same requirement and arguments while checking its own `where` is E505 naming the cycle. In query mode (§8.5, Q185) a failed `where` counts as "not satisfied" without a diagnostic; it is the only query.
13. Generic bodies, satisfaction bodies and the bound functions of generic satisfactions are checked once with abstract parameters (Q99). The only operations on an abstract type are the operations of the requirements in the environment (including prerequisites and the operators they bind), moves, borrows and type construction. Any other use is E512 naming the operation, the parameter and the constraints in scope (language §9.8). `x.m()` on an abstract `T` is E512 (H.5). An unqualified requirement operation is in scope only when no other name in scope has that spelling (Q93, generics.md §4); the qualified form `R.op` always works.
14. The environment of a definition is its `where` predicates, their prerequisite closure (`Hash(K)` implies `Eq(K)` implies `PartialEq(K)`), and implied bounds: the `where` of `S(params)` holds inside the methods of `S` and inside satisfactions whose first argument is `S(params)` (Q156); nowhere else.
15. Well-formedness of types (Q156): every written type expression `S(A1…An)` (signature, local, field, cast, generic argument, nested type, alias, trait-object payload) is checked after substitution against `S`'s declaration `where`. A concrete argument needs a satisfaction (E505 at the type expression, naming the declaration's `where`); an abstract argument needs the constraint in the environment or an implied bound (E505 with the hint "restate the constraint"); a holder type propagates (`struct W(T: type) { c: Cell(T) }` needs `where Copy(T)`).
16. Generic calls: type, lifetime and `const` arguments are all explicit or all inferred (E309 on a partial list, E308 on a wrong kind, Q109); each `where` predicate is checked with the concrete arguments (E505 naming requirement with arguments, failing clause, generic function and its definition, and the call site; H.4); a failure of a semantic constraint with a mode is E500 (M7). An instantiation never reports a type or borrow error of the body.
17. A private function with omitted parameter or return types is a scheme: `Req` obligations on its unconstrained variables become inferred `where` predicates, its body is checked once, `HasField`/`HasMethod` on an unconstrained variable is E311, and calls check only the predicates (type-inference.md §5, Q100).
18. Instantiations are interned by definition and erased type/const arguments (`InstTable`): a stable id, the first use, the unit; a second request returns the same entry. M6 reads the table. No emission or linkage in M4.
19. A generic alias `type A(P) = T;` is transparent; use substitutes the arguments and checks well-formedness (generics.md §3).

### Operators and builtin resolution (through the satisfaction host)

M3 owns the desugaring of `==`/`<`, indexing, `for` and `Deref` (Q140, §7.1, §8.5, §7.2) and asks a `SatHost` (typer.h) whether a requirement holds; M4 supplies the host and the answer rules.

20. The host answers `query(R, args)` per H.4: `SAT_MATCH` (with the matched satisfaction's arguments in `out_args`), `SAT_NOMATCH`, `SAT_WHERE_FAILED` (a candidate matched and its `where` failed), `SAT_STUCK` (an argument still holds an inference variable). M3 turns `NOMATCH`/`WHERE_FAILED` into E505 except for the one query, "satisfies `Iterator`" of §8.5, where `WHERE_FAILED` falls through to `IntoIter` (Q185). The forwarding satisfaction `Iterator(mut(a, I), T) where Iterator(I, T)` is a prelude entry, so `for x in ^v` on a `Vec(T)` reaches `IntoIter(mut(a, Vec(T)), _)`.
21. On an operand of abstract type the typer's `==`, `<`, `+ - * / %`, indexing, `for`, `Deref` and method calls reach `gen_param_use` (request R1). It answers from the environment: a requirement operation of the constraints in scope (qualified `R.op` always, unqualified when no other name has that spelling, Q93) or the operator's requirement (`PartialEq`, `PartialOrd`, `Add` ... of generics.md §4); anything else is E512 naming operation, parameter and constraints (§9.8). `x.m()` on `T` is E512 (H.5). `ptr(T)` and capture-free function values keep the built-in `==` and have no `PartialEq`: `where PartialEq(T)` with one of them is E505 (generics.md §4, Q136).
22. For a requirement with a determining first argument the host improves: with the first argument concrete, the other arguments are those of the unique satisfaction (so the item type of a `for` needs no annotation). Two or no candidates: no improvement.
23. A type that satisfies `Deref` and declares a method with a `self` receiver is E321 at the method (language §6.7, §7.2, Q155).

### Trait objects

24. `dyn_ref(a, R)`, `dyn_mut(a, R)`, `dyn_own(R [+ Send] [+ Sync] [+ a])` follow generics.md §5 (Q135, Q154): object safety (`T` only as receiver, no own type or `const` parameters or requirement constraints on an operation; lifetime parameters allowed), else E505; call by mode (`dyn_ref`: `self: ref`; `dyn_mut`: also `self: mut`; `dyn_own`: also `self: own`, consuming, and `self: mut` only for a `var` binding), else E003; forming an object whose mode cannot call some operation is allowed.
25. Coercion `&x` → `dyn_ref`, `^x` → `dyn_mut`, `own(T)` → `dyn_own`, by `as` or at a typed parameter/return boundary, needs `R(T)` (dispatch) and the thread bounds written in the target; a shared borrow never becomes `dyn_mut` (Q27); `own(T)` → `dyn_own(R)` needs all lifetimes in `T` `static` and → `dyn_own(R + a)` needs them to outlive `a` (emitted to a hook for M5).
26. A vtable descriptor per (requirement, payload type) lists, per operation, the resolved satisfaction's bound function and receiver mode, plus a `drop` entry flag; it carries no type identity (Q154, design rule 5). M6 emits it.

### Interfaces and prelude

27. Each unit's interface records every satisfaction it writes with requirement, full argument tuple, parameters, `where`, `unsafe` flag and unit; importing a unit loads them into the table before the unit's own coherence check (language §2.1, Q98). The `pub` generic bodies that interfaces export are referenced through M2's HIR serialisation, not re-implemented.
28. `prelude/*.sc` is real parsed SafeC compiled like any unit, with intrinsic declarations (`fn name(...) -> R;`, legal only in compiler-provided units, E116 elsewhere, Q147). It declares: `Option`, `Result`, `Copy`, `Zeroable`, `Drop`, `Send`, `Sync`, `Integer`, `ErrFrom`, `PartialEq`, `Eq`, `PartialOrd`, `Ord` (with the laws of generics.md §4), `Add Sub Mul Div Rem`, `Index IndexRef IndexMut IndexSet`, `AsSlice AsSliceMut AsStr`, `Deref DerefMut`, `Iterator IntoIter`, the builtin table of language §13.1, the integer methods of Q179, the float `max`/`min`/`total_lt`, and every satisfaction of generics.md §4 and §7.1 (primitives, `str`, slices, arrays, tuples, `Option`, `Result`, `Iterator(mut(a, I), T)`, array/slice/`str` indexing). Satisfaction law lines are one list in `prelude/laws.sc` with a reason on each `by assume` (rules.md B.9).
29. Only prelude units may satisfy prelude requirements for primitives; `f32`/`f64` satisfy `PartialEq`/`PartialOrd` and never `Eq`/`Ord` (generics.md §4, Q94); a user `satisfy PartialEq([]Point)` is E506 (overlaps the prelude's).

### Quality

30. Everything builds with `-std=c11 -Wall -Wextra -Wpedantic -Werror` on GCC and Clang, adds no dependency, and its unit tests are clean under ASan/UBSan (parent Req 1).
31. Diagnostics carry the spec code, a span and notes through `diag_note` (M0b), in a deterministic order: tables iterate in insertion order, candidates in unit then source order, so output does not depend on hash-map layout.
32. Conformance suites exist and pass: `tests/generics` (E505, E512, E309, E308, E300 at satisfactions, well-formedness, schemes, aliases, generic bodies using operators, indexing, iterator `for`, Deref/E321), `tests/coherence` (E506, E507, orphan placement and wrappers), `tests/dyn`, `tests/prelude`; each file has a `// q:` header naming its Annex A rows. Every row in the Related line above that has an observable effect is named by at least one test.
33. `spec/examples/map.sc` (with the spec issue of Open question 7 worked around in a copy) type-checks against `tests/generics/map_stubs/std/vec.sc` and `std/hash.sc` stubs.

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
        └── prelude/*.sc  [M4p]  real SafeC, loaded by M2's prelude loader, binds PreludeReq ids
```

**The seam to M2/M3 is narrow and explicit.** M4a does not include HIR headers. It sees the world through `TyCtx`/`TyHost` (M3) and a `GenHost` table of five callbacks (unit, class and name of a declaration, "is this unit a prelude unit", transitive import). Unit tests supply fakes (`tests/unit/gfix.h`). Only `collect_*.c`, `check_body.c`, `iface_sats.c`, `gen_hooks.c` and `gen_driver.c` read HIR or call M3's checker, so a signature change in M2/M3 costs five files, and scaffold task B01 absorbs it.

### Key decisions

1. **Everything H.2–H.4 is computed on region-erased types.** H.2 ignores lifetimes, H.4 matches parameters one way, and `Type` is hash-consed with regions inside it. M3 gives every type a `shape` (the same type with every region elided), so equality of erased types is pointer equality of shapes. Unification and matching never see a region. `sig_alpha_eq` is the one place regions matter (B.5: equal after elision up to renaming of lifetime parameters) and has its own bijection check.
2. **Parameters are keyed by `(decl, index)`.** `TY_PARAM` carries both (M3 `ty_param(tc, decl, idx)`). Renaming apart is free: two satisfactions have different owners. A `Subst` is a small vector of `(owner, idx, TyArg)` plus a list for named lifetimes; a requirement operation's signature mentions the requirement's parameters and its own, so a signature substitution binds two owners. M3's `ty_subst` keys by `idx` alone and cannot do that, hence M4's `ty_apply`.
3. **Satisfaction buckets by head, lookup by bucket plus headless.** `SatTable` keys on `(ReqId, bucket(first argument))` where `bucket` strips the transparent wrappers (Q138) and is the ADT declaration, a primitive/builtin tag, or `WILD` (parameter first, tuple, `ptr`, `fn`, `dyn_*`). Placement uses `orphan_head` (a declaration or none); lookup uses `bucket` of the concrete first argument and always also scans `WILD`. A candidate is filtered by full one-way matching. So `satisfy(a, T) IntoIter(ref(a, Vec(T)), …)` sits in the `Vec` bucket and the prelude's `Iterator(mut(a, I), T)` in `WILD`, which a lookup of `Iterator(mut(a, VecIter(a, T)), T)` always scans.
4. **Builtin satisfactions are answers, not table rows, except where overlap matters.** `Copy`, `Zeroable`, `Integer` are M3's structural answers (`traits.h`, `builtin_sat.c`); M4's `req_builtin` adds abstract leaves (through the environment, request R3) and plain-enum `PartialEq`/`Eq`. For overlap, `coh_add` asks `req_builtin_domain` for the first argument of a user `satisfy` of a `RQ_COMPILER_ONLY` requirement and reports E506 ("overlaps the compiler-provided satisfaction"). The array/slice/`str` `Index*` satisfactions are ordinary generic prelude satisfactions with an `Integer(K)` constraint (`satisfy(const n: u64, T: type, K: type) Index([n]T, K, T) where Integer(K), Copy(T)`), not builtin code, so they dispatch like any other.
5. **Environment = facts, not a scope chain.** `Env.facts` is the flat list of predicates in scope, closed under prerequisites, plus implied bounds when the definition is a method of `S` or a satisfaction with first argument `S(params)`. `env_has` compares `shape` pointers. An abstract query is answered from the environment first and from the table second (generic satisfactions such as `PartialEq(Vec(T)) where PartialEq(T)` recurse into the environment), so both `Vec(T)` with `PartialEq(T)` in scope and a concrete `Vec(i32)` resolve through the same function.
6. **A requirement call is never resolved in a generic body.** In HIR it stays an `HK_REQCALL` (M3: requirement, operation name, type arguments); the body check only needs `env_has`. `req_resolve` with a concrete tuple is called at instantiation (M6), and at definition time only for concrete tuples in non-generic code. This is H.4 literally and keeps "an instantiation never reports a body error".
7. **WF checking is queued, not recursive.** M3's type elaboration (`Name(args)` to `TY_ADT`) calls `wf_note(ty, env, pos)`; `wf_drain` runs after declaration collection and after each body. This avoids a cycle between elaborating `Cell(T)` and reading `Cell`'s `where` before `Cell` is collected.
8. **The three-valued answer is the host's, M3 decides what to do with it.** `req_resolve(..., RM_QUERY)` maps `RES_WHERE_FAILED` to `RES_NONE` without a diagnostic for direct M4 callers; through `SatHost` the distinction is kept (`SAT_WHERE_FAILED`) and M3's `for` desugaring makes the Q185 exception.
9. **No unqualified operation ambiguity guessing.** `gen_param_use` collects all hits in the environment; zero is E512, several in different requirements is an ambiguity that asks for the qualified form (Open question 10).
10. **The determining list is a table on the prelude, not syntax.** `req_bind_known` flags `Iterator IntoIter Deref DerefMut AsSlice AsSliceMut` as `RQ_DETERMINING` when the prelude declares them; a user requirement can never get the flag (rules.md H.2).
11. **Interface text for satisfactions is M4's, the container is M2's.** `iface_sats.c` writes and reads a satisfaction record through M2's interface writer, so M2 needs only a record-kind hook.
12. **M4 overrides exactly M3's weak hooks.** `gen_check_item`, `gen_call`, `ty_ctor_dyn`, `tc_default_sat_host` (M3 plan, M3/M4 boundary), plus the requested `gen_param_use`. M4 never edits an M3 file.

### Diagnostics

All E5xx use `diag_add` for the primary line and `diag_note` for the continuation lines (definition site of the generic, the failing clause, the other satisfaction). E505 text for a call: `no satisfaction of Ord(Point)` / note `required by the where clause of max at FILE:L:C` / note `in the call at …`. E506: `satisfactions of PartialEq overlap on (Vec(i32))` with one note per satisfaction (unit, line). Codes live in `sema/gen_codes.h`.

### What carries over

Nothing of the prototype's code. From `experiments/prototype/` only (1) the node shapes of `src/ast.h` lines 93–104, already lifted by M1, and (2) the prototype grammar tests for `requirement`/`satisfy`/`where` syntax (`tests/grammar`, run by M1). The prototype's `laws.c` and `oblig.c` are the old law design and are not used (parent plan, "Not carried over").

### Testing strategy

- **Unit tests (type level, M4a/M4c):** each `tyops_*`, `sattab`, `orphan`, `coherence`, `dispatch`, `env`, `req_builtin`, `improve`, `sat_host`, `dynobj_*` file has a `tests/unit/test_*.c` over a fixture (`gfix.h`) that builds `TyCtx`, fake declarations, requirements and satisfactions by hand. No lexer, parser or HIR is needed, so M4a can be merged before M2 and M3 are finished (it needs only M3's `types.h/.c`, `typer.h` for `SatHost`).
- **Conformance (M4b, M4d):** `tests/generics`, `tests/coherence`, `tests/dyn`, `tests/prelude`, mode `check`. Multi-unit tests are directories (`err_NAME/main.sc`, sibling units included by `include("lib_x.sc");`, M0 runner). Expected diagnostics are `// expect: E505 line N`, rows `// q: Q156`. Non-generic operator, index and `for` behaviour is M3's test area; M4 tests the generic and the table-driven part.
- **Golden dumps:** `// dump: reqs` compares `safec --dump-reqs FILE` with `NAME.reqs` (requirement and satisfaction tables, sorted, one record per line), used for collection, bucket and flag tests.
- **Prelude freshness:** `tests/unit/test_prelude_fresh.c` runs `sh tools/check_prelude.sh`, which regenerates `prelude/ints.sc` and `prelude/laws.sc` from `tools/gen_ints.sh`/`tools/gen_laws.sh` and diffs, and parses every prelude file with `safec --parse-only`.

### Stages

| Stage | Content | Runs | Needs merged |
|---|---|---|---|
| M4a | requirement core (type level): tables, unify/match, orphan, coherence, dispatch, env, builtin sats, improvement, `SatHost`, tests | first, beside M4p | M0 scaffold, M3 `types.h/.c` and `typer.h` |
| M4p | prelude sources and generators (text only) | beside M4a once M2b is merged (P01 edits M2's `prelude/core.sc` skeleton); also beside M4b/M4c if late | M1 (parse check), M2b (`core.sc` skeleton), M0 runner |
| M4b | HIR collection, definition checks, generic calls and bodies, schemes, interfaces, hooks, conformance suites | after M4a and M4p | M2, M3 (checker hooks, requests R1–R5) |
| M4c | trait objects (type level, then tests) | beside M4b | M4a, M3 `ty_dyn` |
| M4d | prelude compile gate, stubs, `map.sc`, dyn and prelude conformance, docs | last | M4b, M4c, M4p |

Critical path of the milestone: M3 `types.h` → M4a scaffold → M4a `tyops_unify`/`sattab` → M4a `coherence`/`dispatch` → M4a tests → M4b scaffold (reconcile) → M4b `collect_sat` → `check_sat`/`check_call` → M4b conformance tests → M4d stubs → `map_ok.sc`.

## Interfaces

### Assumed from M0 (docs/plans/compiler-m0-scaffold.md)

| Symbol | Use |
|---|---|
| `Diags`, `DiagId diag_add`, `diag_note(d, id, at, fmt, …)` | all E5xx and notes |
| `VEC(T)`, `vec_push`, `Map` (`map_new_ptr`, `map_new(hash, eq)`, `map_get`, `map_put`, `MAP_KEY`), `hash_u64`, `hash_combine` (`base/vec.h`, `map.h`, `hash.h`) | tables, inst table |
| `Arena`, `Interner/Sym`, `Pos`, `FileId` | everywhere |
| `tests/run.sh`, modes `check`, directives `expect`, `dump`, `q`, `skip`, `flags`; `tests/<area>/mode` file; directory tests `ok_NAME/main.sc` | conformance |
| Build: `src/sema/*.c` is built by M2's `mk/sema.mk` fragment (M0 rule `-include mk/*.mk`; only M0 edits the Makefile); `tests/unit/test_*.c` link with the compiler libraries; no build edit for new `.c` files | M4 never edits the Makefile or a fragment |
| Row waivers in `tests/qrows.d/m4.txt` (one file per milestone; task D16), tag `// q: Qnnn` | `make qcheck` |
| `docs/spec-issues.md` entry format | Open questions are appended there |
| Driver stage table `{name, StageFn}` in `src/driver/pipeline.c`, option table in `options.c` | one row each, added by task B03 |

Include rule (M0 D2): base headers bare (`"arena.h"`), others as `"sema/types.h"`.

### Assumed from M1 (`src/syntax`)

- `--parse-only FILE` exits 0 on a file that parses; used by `tools/check_prelude.sh`.
- The grammar of `requirement`, `satisfy` (with generic parameters and `where`), `law`, `where` on type declarations, `dyn_bound`, `type_head` (grammar §2.2–§2.5) is parsed, with `where` and `by` as contextual words. M4 reads no AST directly; it reads HIR.

### Consumed from M2 (docs/plans/compiler-m2-resolve-modules-ct.md)

M2's `hir.h` names the item struct `HirDef` and provides `typedef struct HirDef HirItem;`; expressions are `HirExpr` (kinds `HX_*`), types `HirTy`, units `HirUnit`, generics `HirGenerics`/`HirConstraint`. WellKnown names come from `wk_get`; `prelude_load` loads `prelude/{core,reqs,builtins,ints,floats,cmp,index,laws,c99}.sc` and skips missing files; `iface_register_kind` adds `.sci` sections (M4 owns `@sats` and `@inline` in M2's section registry). M4 follows M3's convention: a declaration is a `const void *` that is a `HirItem *` (`HirDef`), a unit is a `HirUnit *`. M4 names them `Decl` and `Unit` (tyops.h) and touches HIR only in `collect_*.c`, `check_body.c`, `iface_sats.c`, `gen_hooks.c`.

| Needed | Shape assumed |
|---|---|
| HIR items for `fn`/method/`struct`/`enum`/`union`/`type`/`requirement`/`satisfy`/`law`, each with `Pos`, visibility, owning unit, `HirGenericParam[]` (name, kind type/lifetime/const, const type, outlives names) and `HirConstraint[]` (resolved requirement item, argument `HirTy*`), `T: R` already normalised to `R(T)` | read by `collect_gen.c`, `collect_req.c`, `collect_sat.c` only |
| Requirement members: `fn` signatures (own generic params, `where`, contract clauses as `HirExpr*`) and `law` items; satisfaction members: `const NAME = expr;` with `expr` resolved to an `fn`/method item or an anonymous function, `law NAME by MODE;`, `requires/ensures by MODE;` | read by `collect_*.c` |
| The resolver offers a requirement's operations as candidates for a name inside a body constrained by it, and prelude names are in scope (Q86) | `gen_param_use` |
| `.sci` writer/reader with a record-kind hook `iface_register_kind(kind, write_fn, read_fn)` and the imported units with their interfaces | `iface_sats.c` |
| `prelude_load` loads every unit of `prelude/` first and marks them compiler-provided (intrinsic declarations allowed, E116 elsewhere); the table `prelude name → HirItem*` that fills M3's `WellKnown` | M4p supplies the files |
| Unit import graph `unit_imports(from, to)` (transitive) | H.3 and the per-unit coherence argument |
| `--check` runs resolver, then M3's `sema_check_unit`, then (M4) `stage_generics`; `--dump-KIND` is dispatched by name | row added by B03 |

### Assumed from M3 (`sema/types.h`, `typer.h`, `infer.h`, `traits.h`; plan docs/plans/compiler-m3-core-types.md)

Taken from that plan as written: `TyCtx`, `Type` with public fields (`kind`, `prim`, `n`, `elem`, `kids`, `rg`, `rgs`, `nrg`, `len`, `decl`, `idx`, `flags` incl. `TF_HAS_PARAM`, and `shape`, the same type with every region elided, so region-erased equality is `a->shape == b->shape`), interned `Region` (`RG_STATIC/ELIDED/NAMED/INFER`) and `ConstTerm` (`CT_VAL/CT_PARAM/CT_NEUTRAL`), constructors `ty_ref ty_mut ty_own ty_gc ty_ptr ty_slice ty_array ty_tuple ty_fn ty_adt ty_param(tc, decl, idx) ty_dyn(tc, kind, req, args, n, rg, bounds) ty_var`, `region_named`, `cterm_param`, `ty_prune`, `ty_fmt`, `ty_str_buf`, `TyHost` (`flags` with `ADF_*`, `nfields`, `field`, `nvariants`, `variant_field`) through `tyctx_host(tc)`, `infer_new/infer_unify/infer_fresh/infer_set_handler(in, OB_REQ, h, user)`, `Oblig`, `SatHost`/`SatResult`/`tc_set_sat_host`, `WellKnown`, `ty_is_copy/ty_is_zeroable/ty_needs_drop/ty_is_integer_req` (`traits.h`), the weak hooks `gen_check_item`, `gen_call`, `ty_ctor_dyn`, `tc_default_sat_host`, and M3's own desugaring of comparison, indexing, `for` (with the Q185 query), `?`, `Deref` adjustment through the host (M3d). M3's `ty_subst` substitutes `TY_PARAM` by `idx` alone, so it cannot tell a requirement's parameters from an operation's own; M4 has its own owner-keyed `ty_apply` and does not override `ty_subst`.

Requests to M3, listed so the orchestrator can reconcile them (B01 adapts if M3 chose otherwise):

| # | Request | Why |
|---|---|---|
| R1 | A fourth weak hook in `tc.h`: `const Type *gen_param_use(struct Tc*, struct HirExpr*, ParamUse, const Type *recv)` called whenever a method call, field access, operator, index, `for` or deref has an operand of type `TY_PARAM` (today "M3 never sees TY_PARAM", E399) | the E512 and requirement-operation path of Requirement 21; M4 overrides it in `op_lookup.c` |
| R2 | `tc.h` exports a per-body entry `tc_check_fn_body(struct Tc*, struct HirItem*)` and a field `const void *genv` on `Tc` (M4's `Env`), so M4's `gen_check_item` can drive M3's typer over a generic body | check once at the definition (Q99) |
| R3 | `tyctx_set_param_oracle(TyCtx*, bool (*holds)(void *ud, PreludeReqId, const Type *param), void *ud)` consulted by `ty_is_copy` and `ty_is_zeroable` when a leaf is `TY_PARAM` (default: false) | one structural Copy implementation for concrete and abstract types |
| R4 | Bound bits of `ty_dyn`: `DB_SEND = 1`, `DB_SYNC = 2` in `Type.aux`; the `R + a` lifetime bound is `Type.rg` | `dyn_own(R + Send + a)` |
| R5 | `SatHost.query` receives the `Env` of the definition being checked through `Tc.genv`, and a type argument with `TF_HAS_PARAM` is allowed | abstract queries |

### Assumed from M5 (stubs until then)

`GenHooks.send_sync(ud, const Type*, PreludeReq)` (default: returns true) and `GenHooks.outlives(ud, const Region *longer, const Region *shorter, Pos)` (default: no-op) for the `Send`/`Sync` structural rule and trait-object lifetime constraints. **M5 registers both at init** (its structural Send/Sync table and its region solver); M4 never implements them. For `Send`/`Sync` M4 itself answers only whether an explicit `unsafe satisfy Send(T)`/`Sync(T)` exists (`req_resolve`, which M5 calls). The E300 lifetime check of satisfaction bound functions (Q154) is M5's; M4 hands it the recorded (operation signature, bound function) pairs.

### Headers owned by M4 (all under `compiler/src/sema/`)

`gen_codes.h`:

```c
#ifndef SC_SEMA_GEN_CODES_H
#define SC_SEMA_GEN_CODES_H
enum {
    E_DYN_MODE    = 3,   /* E003 call through a mode that cannot call the operation */
    E_TYPE        = 300, /* bound function type differs from the operation signature */
    E_ARG_KIND    = 308,
    E_GCALL_PART  = 309,
    E_AMBIG       = 311,
    E_DEREF_SELF  = 321,
    E_NO_SAT      = 505,
    E_SAT_OVERLAP = 506,
    E_SAT_PLACE   = 507,
    E_SAT_CLAUSE  = 508,
    E_GEN_OP      = 512
};
#endif
```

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
bool unif_neutral_seen(const Unifier *u);                               /* a CT_NEUTRAL pair was assumed to unify */

/* One-way: variables are the parameters of `owner` in pat; ty is concrete or has rigid parameters. Regions ignored. */
bool ty_match(TyCtx *tc, const Type *pat, const Type *ty, Decl owner, Subst *out);

/* B.5: equal up to a bijection of lifetime parameters, no subsumption. */
bool sig_alpha_eq(TyCtx *tc, const Type *a, const Type *b);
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
} GenHost;

typedef struct GenHooks {                     /* defaults installed by gen_new: permissive */
    void *ud;
    bool (*send_sync)(void *ud, const Type *t, uint32_t prelude_req);
    void (*outlives)(void *ud, const Region *longer, const Region *shorter, Pos at);
} GenHooks;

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
    uint32_t id; Decl def; const Type **targs; uint32_t ntargs;   /* erased */
    Pos first_use; Unit unit;
} Inst;
Inst *inst_intern(GenCtx *g, Decl def, const Type *const *targs, uint32_t n, Pos at, Unit unit);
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
    Sym name; Decl def; Generics gen;         /* gen.owner = def; own params and own where; elided lifetimes appended */
    const Type *sig;                          /* TY_FN over the requirement's and the operation's own params */
    SelfMode self; bool has_requires;
    const void *contracts;                    /* opaque HIR of requires/ensures, unchecked */
    Pos at;
} ReqOp;
typedef struct ReqLaw { Sym name; Decl def; uint32_t nparams; const void *hir; Pos at; } ReqLaw;

enum {
    RQ_DETERMINING   = 1,                     /* first argument determines the rest */
    RQ_COMPILER_ONLY = 2,                     /* Copy Zeroable Integer; plain-enum PartialEq/Eq via req_builtin */
    RQ_UNIT_ONLY     = 4,                     /* Drop Send Sync: type's own unit, declared type as first argument */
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
bool req_bind_known(GenCtx *g, ReqId id);                   /* by name in a prelude unit; sets RQ_* flags */
int req_op_index(const Req *r, Sym name);                   /* -1 if none */
/* Prerequisites of R(args), transitively, substituted; out is arena-allocated. */
uint32_t req_closure(GenCtx *g, ReqId r, const Type *const *args, uint32_t n, Pred **out);

typedef struct SatBind { uint32_t op; Decl fn; const void *expr; Pos at; } SatBind;
typedef struct SatLaw { uint32_t law; LawMode mode; Pos at; } SatLaw;
typedef struct Sat {
    SatId id; Decl def; ReqId req; Unit unit;
    Generics gen;                             /* gen.owner = def */
    const Type **args; uint32_t nargs;
    bool is_unsafe, imported;
    SatBind *binds; uint32_t nbinds;
    SatLaw *laws; uint32_t nlaws;
    Pos at;
} Sat;
const Sat *sat_get(const GenCtx *g, SatId id);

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
SatList sattab_of_req(const GenCtx *g, ReqId r);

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

enum { DB_SEND = 1, DB_SYNC = 2 };                            /* Type.aux bound bits (request R4) */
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
DynCoerceRes dyn_coerce(GenCtx *g, const Env *e, const Type *src, const Type *dyn_ty, DynCoerce *out, Pos at);
const Type *dyn_reborrow_type(GenCtx *g, const Type *dyn_ty, bool exclusive, const Region *b);   /* &d / ^d on dyn_mut/dyn_own (generics.md §5) */
DynBounds dyn_parse_bounds(GenCtx *g, const ReqId *bound_reqs, uint32_t n, const Region *rg);
#endif
```

The strong definitions of M3's weak hooks live in `gen_hooks.c`: `gen_check_item`, `gen_call`, `gen_param_use` (if R1 is accepted), `tc_default_sat_host` (returns `&gen_sat_host`), and `ty_ctor_dyn` in `dynobj_ctor.c`.

### What later milestones consume from M4

| Consumer | Symbols |
|---|---|
| M5 | `req_builtin(PR_COPY/ZEROABLE)`, `req_resolve` for `Drop`/`Send`/`Sync`, `dyn_consumes`, `GenHooks`, `Vtable.has_drop`, `Env` |
| M6 | `inst_get`/`inst_count`, `req_resolve` (each requirement call, concrete), `dyn_vtable`, `Sat.binds`, `alias_expand` |
| M7 | `Req.laws`, `Sat.laws`, `ReqOp.contracts`, `req_bind_known` flags |
| M8 | `coh_check_all` (link-time coherence), the `@sats` section reader/writer of `iface_sats.c` (registered with M2's `iface_register_kind`; M8's name "@sats serialisation"), `sat_overlap` (as named), `req_is_determining` = `(req_get(id)->flags & RQ_DETERMINING)` (no separate function), `req_dispatch` = `req_resolve` (M4's dispatch entry, H.4) |
| M10 | `dyn_*`, the host's `for` answers for dynamic files |

## Execution plan

Conventions for all stages. A task creates or edits the files named in its row, nothing else. `make -C compiler` compiles every new file (header-declared calls into files of the same batch are fine, because libraries link only at test time). `make -C compiler test` is the stage gate. No task edits `compiler/Makefile`. Shared-file edits are limited to: B01 (headers of M4) and B03 (one row each in `driver/pipeline.c`, `driver/options.c`), D01 (headers), D16 (`docs/spec-issues.md`, append only). Tests use `// q:` headers. Task ids are unique across stages.

### Stage M4a: requirement core (type level), pool 6

Up to 10 tasks in one batch, 12 in the test batch. Merged alone it adds a library with unit tests and no behaviour visible in `safec`.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| A01 | scaffold | CREATE `src/sema/gen_codes.h`, `src/sema/tyops.h` (text in Interfaces) | none | `make -C compiler` |
| A02 | scaffold | CREATE `src/sema/generics.h` (text in Interfaces) | A01 | `make -C compiler` |
| A03 | scaffold | CREATE `src/sema/reqs.h` (text in Interfaces) | A02 | `make -C compiler` |
| A04 | scaffold | CREATE `tests/unit/gfix.h`: `Fx` fixture over `TyCtx`, `TyHost` and `GenHost`: `fx_new`, `fx_adt(name, unit, nparams)`, `fx_prim`, `fx_param(owner, idx)`, `fx_ty(adt, args…)`, `fx_ref/mut/own/slice/tuple`, `fx_req(name, unit, nparams, prereqs…)`, `fx_sat(req, unit, nparams, args, where…)`, `fx_unit_prelude`, `fx_imports` | A03 | `make -C compiler test-unit` |
| A05 | scaffold | CREATE `tests/generics/mode`, `tests/coherence/mode`, `tests/dyn/mode`, `tests/prelude/mode` (one word `check`) | none | `make -C compiler test-conf` |
| A06 | code-1 | CREATE `src/sema/tyops_subst.c`: `subst_*`, `ty_apply` (rebuilds through the `ty_*` constructors; binds type, const and named-lifetime parameters), `ty_has_param`, `ty_has_owner` | A01 | `make -C compiler` |
| A07 | code-1 | CREATE `src/sema/tyops_unify.c`: `Unifier` (union-find over `(decl, idx)` variables; occurs check; const terms: parameter binds, `CT_VAL` by value, `CT_NEUTRAL` pairs unify and set `neutral_seen`; regions skipped) | A01 | `make -C compiler` |
| A08 | code-1 | CREATE `src/sema/tyops_match.c`: `ty_match` (one-way; a parameter of `owner` binds once and a repeat must be equal after `shape`; rigid parameters equal only to themselves; const terms by interned pointer) | A01 | `make -C compiler` |
| A09 | code-1 | CREATE `src/sema/sigeq.c`: `sig_alpha_eq` (structural walk, bijection on `RG_NAMED`, `RG_STATIC` only to itself, no subsumption) | A01 | `make -C compiler` |
| A10 | code-1 | CREATE `src/sema/sattab.c`: `SatTable` (arena vectors, `Map` keyed by `(req, bucket)`, WILD bucket, insertion order), `sattab_add`, `sattab_candidates`, `sattab_of_req`, `sat_get`, bucket key function | A03 | `make -C compiler` |
| A11 | code-1 | CREATE `src/sema/orphan.c`: `orphan_head`, `orphan_place` (unit of `R`, unit of head, prelude units as one, `RQ_UNIT_ONLY` rule with declared type as first argument, primitives only in prelude for `RQ_PRELUDE`) | A03 | `make -C compiler` |
| A12 | code-1 | CREATE `src/sema/gen_inst.c`: `InstTable` keyed by `(decl, shape pointers)` via `hash_combine`, `inst_intern`, `inst_count`, `inst_get` | A02 | `make -C compiler` |
| A13 | code-1 | CREATE `src/sema/reqs_reg.c`: `ReqReg`, `req_add/get/by_decl/count`, `req_op_index`, `req_known`, `req_known_name`, `req_bind_known` (name table of `PreludeReq`, flags: determining, compiler-only, unit-only, unsafe-ok, structural), `req_closure` (prerequisites, transitive, substituted, deduplicated, cycle guard), `gen_new` | A03 | `make -C compiler` |
| A14 | code-1 | CREATE `src/sema/diag_req.c`: `gen_fmt_pred`, `diag_unsat` (E505 forms: no satisfaction / where failed with the failing clause / cycle with the chain / call-site notes), overlap helper (E506 with both satisfactions, units and unified tuple), placement helper (E507 naming both legal places) | A03 | `make -C compiler` |
| A15 | code-1 | CREATE `src/sema/improve.c`: `req_improve` (first `ndet` arguments concrete: unify the remaining arguments with the unique candidate's, substituted; none or several candidates: false) | A03 | `make -C compiler` |
| A16 | code-2 | CREATE `src/sema/env.c`: `env_new`, `env_add`, `env_add_implied` (substitutes the ADT's `where` with the application's arguments; `self_adt`), `env_has` (`shape` pointer comparison over facts) | A06, A13 | `make -C compiler` |
| A17 | code-2 | CREATE `src/sema/coherence.c`: `sat_overlap` (rename apart by owner, `unif_args` on the whole tuple, determining requirements on the first `ndet` arguments only, `AsSlice`/`AsStr` pair, exact duplicate), `coh_add` (placement via `orphan_place` → E507; compiler-only requirement → `req_builtin_domain` → E506; overlap against `sattab_of_req`, imported first then own, in insertion order → E506), `coh_check_all` | A07, A10, A11, A14 | `make -C compiler` |
| A18 | code-2 | CREATE `src/sema/dispatch.c`: `req_resolve` (env first for abstract tuples; candidates → `ty_match` → recurse on `where` with an in-progress stack for cycles; `RM_QUERY` maps WHERE_FAILED to NONE; arguments with `TY_VAR` give `RES_STUCK`; builtin answers), `req_holds`, `Resolution` chain | A08, A10, A14, A16 | `make -C compiler` |
| A19 | code-2 | CREATE `src/sema/req_builtin.c`: `req_builtin` (leaf `TY_PARAM` answered by `env_has`, plain-enum `PartialEq`/`Eq` through `TyHost.flags`, everything concrete delegated to M3's `ty_is_copy`/`ty_is_zeroable`/`ty_is_integer_req`, `Send`/`Sync` through the hook), `req_builtin_domain`, and the param oracle for request R3 | A13, A16 | `make -C compiler` |
| A20 | code-2 | CREATE `src/sema/sat_host.c`: `gen_sat_host` (`query` maps `RES_FOUND/ASSUMED/BUILTIN` to `SAT_MATCH` with `out_args` from `req_improve`, `NONE`/`CYCLE` to `SAT_NOMATCH`, `WHERE_FAILED` to `SAT_WHERE_FAILED`, `STUCK` to `SAT_STUCK`; `op` returns the bound function from `Sat.binds`), `sat_host_install` | A15, A18 | `make -C compiler` |
| A21 | test | CREATE `tests/unit/test_gen_subst.c` (bind, nested substitution, lifetimes, const terms, `shape` makes `ref(a,T)==ref(b,T)`) | A06 | `make -C compiler test` |
| A22 | test | CREATE `tests/unit/test_gen_unify.c` (renaming apart, `Vec(T)` vs `Vec(i32)`, `(T, T)` vs `(i32, u8)`, occurs, const terms, neutral) | A07 | `make -C compiler test` |
| A23 | test | CREATE `tests/unit/test_gen_match.c` (repeat parameter, rigid parameters, wrappers, arrays) and `tests/unit/test_gen_sigeq.c` (renamed lifetimes equal; swapped bijection fails; more general rejected) | A08, A09 | `make -C compiler test` |
| A24 | test | CREATE `tests/unit/test_req_sattab.c` (buckets by head after stripping, WILD scanned always, insertion order) and `tests/unit/test_gen_inst.c` (dedup modulo regions, ids stable, first use kept) | A10, A12 | `make -C compiler test` |
| A25 | test | CREATE `tests/unit/test_req_orphan.c` (every H.3 example and the Q138 list: `Vec(Point)`, `ref(a, Vec(T))`, `own`, `[]T`, `[N]T`, tuple, `ptr`, `dyn_ref`, parameter; `Drop(ref(a, Vec(T)))` bad; prelude as one unit) | A11 | `make -C compiler test` |
| A26 | test | CREATE `tests/unit/test_req_coherence.c` (duplicate, `R(Vec(T))` vs `R(Vec(i32))`, `R(T)` vs anything, where ignored, lifetimes ignored, `[N]T` neutral, determining `Iterator` and `IntoIter`, `Deref`, `AsSlice`+`AsStr`, `Iterator(mut(a,I),T)` vs a user `Iterator(mut(a,X),T)`, wrapped vs unwrapped never unify, E507 cases) | A17 | `make -C compiler test` |
| A27 | test | CREATE `tests/unit/test_req_dispatch.c` (generic `PartialEq(Vec(T)) where PartialEq(T)`, failing `where` = `RES_WHERE_FAILED` with the clause, no fallback, cycle, abstract tuple from env, stuck on `TY_VAR`, **Q185 scenario** `for x in ^v`: forwarding satisfaction matches `mut(a, Vec(T))`, `where Iterator(Vec(T), T)` fails, query mode returns NONE) | A18 | `make -C compiler test` |
| A28 | test | CREATE `tests/unit/test_req_env.c` (prerequisite closure `Hash→Eq→PartialEq`, implied bounds only for own methods, not for another function, `env_has` modulo regions) | A16 | `make -C compiler test` |
| A29 | test | CREATE `tests/unit/test_req_builtin.c` (Copy list incl. `own`, `mut`, `dyn_mut`, no_copy, aggregates, abstract leaf under env; Integer exactly the integer and `c_*` types; plain enum `PartialEq`; domain) | A19 | `make -C compiler test` |
| A30 | test | CREATE `tests/unit/test_req_improve.c` (`Iterator(I, ?T)` improves `?T`; `IntoIter`; two candidates false; non-determining false) | A15 | `make -C compiler test` |
| A31 | test | CREATE `tests/unit/test_req_host.c` (`gen_sat_host.query` over the Q185 scenario, the four `SatResult` values, `op` returns the bound function) | A20 | `make -C compiler test` |
| A32 | test | CREATE `tests/unit/test_req_diag.c` (golden text of E505 no-satisfaction, where-failed, cycle; E506 with two satisfactions and tuple; E507) | A14 | `make -C compiler test` |
| A33 | review | CREATE `docs/reviews/m4a-coherence-dispatch.md`: reviewer checks `coherence.c`, `dispatch.c`, `orphan.c`, `sattab.c`, `improve.c` against rules.md H.2–H.4 and language Q95/Q97/Q138/Q185 | A21–A32 | `make -C compiler test` |
| A34 | review | CREATE `docs/reviews/m4a-env-builtin.md`: reviewer checks `env.c`, `req_builtin.c`, `sat_host.c` against generics.md §1/§4, language §9.8, M3's `SatHost` contract | A21–A32 | `make -C compiler test` |

Width: scaffold 5, code-1 10, code-2 5, test 12, review 2. Critical path: A01 → A02 → A03 → A04 → A07 → A17 → A26 (or A16 → A18 → A20 → A31). Inherently sequential: the headers (A01–A03) before everything.

### Stage M4p: prelude sources, pool 4

Text only; no code depends on it until M4d. Runs beside M4a. `done when` for text files is `sh tools/check_prelude.sh` (M4p creates it in P09; before then `safec --parse-only FILE`). Prelude unit list and placement of law lines: Open questions 2 and 3.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| P01 | code-1 | EDIT `prelude/core.sc` (M2 task b04 writes the declaration skeleton; M4 completes it, so M4p needs M2b merged): `Option`, `Result`, `Copy`, `Zeroable`, `Integer`, `Drop`, `Send`, `Sync` requirements, `ErrFrom`, the `Option`/`Result` methods `ok_or`, `ok` as intrinsics | none | `safec --parse-only prelude/core.sc` |
| P02 | code-1 | CREATE `prelude/reqs.sc`: `PartialEq`, `Eq`, `PartialOrd`, `Ord` with laws exactly as generics.md §4 (lines 87–101), `Add Sub Mul Div Rem`, `Index IndexRef IndexMut IndexSet` (language §7.1), `AsSlice AsSliceMut AsStr`, `Deref DerefMut`, `Iterator`, `IntoIter`, and the headless forwarding satisfaction `satisfy(a: lifetime, I: type, T: type) Iterator(mut(a, I), T) where Iterator(I, T)` with its bound function `fn iter_mut_next(...)` (Q185) | none | `safec --parse-only prelude/reqs.sc` |
| P03 | code-1 | CREATE `prelude/builtins.sc`: every builtin of language §13.1 as an intrinsic declaration (`box`, `box_zeroed`, `try_box`, `try_box_zeroed`, `free`, `gc.*`, `raw_ptr`, `drop`, `swap`, `replace`, `take`, `unbox`, `volatile_read/write`, `trap`, `unreachable`, `sleep`, `checkpoint`, `get_unchecked`, `get_unchecked_mut`), with the signatures of the table | none | `safec --parse-only prelude/builtins.sc` |
| P04 | code-1 | CREATE `tools/gen_ints.sh`, `prelude/ints.sc` (generated, committed): for each of `i8 i16 i32 i64 u8 u16 u32 u64 usize isize` and the `c_*` types of §13.2: the Q179 method table as intrinsics (`fn u32.checked_add(self: u32, b: u32) -> Option(u32);`, the shift amounts `u32`, `checked_from(I, x) where Integer(I)`), `PartialEq` and `PartialOrd` satisfactions binding intrinsic `T_equals`, `T_lt`, `T_le`, and `bool`/`char` the same | none | `sh tools/gen_ints.sh \| diff - prelude/ints.sc` |
| P05 | code-1 | CREATE `prelude/floats.sc`: `f32`, `f64` `PartialEq`/`PartialOrd` satisfactions (no `Eq`/`Ord`), intrinsic `max`, `min`, `total_lt` methods (Q94, Q183) | none | `safec --parse-only prelude/floats.sc` |
| P06 | code-1 | CREATE `prelude/cmp.sc`: headless satisfactions of generics.md §4 "Content equality": `PartialEq`/`PartialOrd` for `str(a)`, `slice(a, T)`, `[N]T` (`satisfy(const n: u64, T: type)`), tuples (arities 2–8, Open question 9), `Option(T)`, `Result(T, E)` with intrinsic bound functions and `where` clauses (`PartialOrd` compound needs `PartialEq(T), PartialOrd(T)`) | none | `safec --parse-only prelude/cmp.sc` |
| P07 | code-1 | CREATE `prelude/index.sc`: `Index IndexRef IndexMut IndexSet` for `[n]T`, `slice(a, T)`, `slice_mut(a, T)`, `str(a)` with `where Integer(K)` (language §7.1 last bullet: `str` and `[]T` only `Index` and `IndexRef`; arrays and `^[]T` all four, `Index` only for `Copy(T)`), intrinsic `has/get/get_ref/get_mut/set` | none | `safec --parse-only prelude/index.sc` |
| P08 | code-1 | CREATE `tools/gen_laws.sh`, `prelude/laws.sc` (generated, committed; M4 owns the file with declarations and law lines, M7 later edits only proof modes and proofs): `Eq` and `Ord` satisfactions with their law lines for every integer type, `bool`, `char` (`by test(all())` for 8- and 16-bit and `bool`, `by assume("§4.1 …")` for 32/64-bit, `usize`, `isize`, `c_*` widths per Q179 note), and generic `Eq`/`Ord` satisfactions of `str`, slices, arrays, tuples, `Option`, `Result` (`by assume` with reasons) | none | `sh tools/gen_laws.sh \| diff - prelude/laws.sc` |
| P09 | code-2 | CREATE `tools/check_prelude.sh`: regenerates and diffs `ints.sc` and `laws.sc`; `safec --parse-only` on every `prelude/*.sc` when `build/safec` exists, else skips with a message | P01–P08 | `sh tools/check_prelude.sh` |
| P10 | code-2 | CREATE `docs/prelude.md`: inventory table, one line per requirement, satisfaction group and builtin, with the spec row it comes from; the decisions on file split and law lines | P01–P08 | `test -s docs/prelude.md` |
| P11 | test | CREATE `tests/unit/test_prelude_fresh.c` (runs `sh tools/check_prelude.sh`, fails on non-zero) | P09 | `make -C compiler test` |
| P12 | review | CREATE `docs/reviews/m4p-core.md`: reviewer compares `core.sc`, `reqs.sc`, `builtins.sc` with generics.md §4, language §4.3c/§7.1/§8.5/§9.8/§13.1 and rules.md B.3 | P11 | `make -C compiler test` |
| P13 | review | CREATE `docs/reviews/m4p-sats.md`: reviewer compares `ints.sc`, `floats.sc`, `cmp.sc`, `index.sc`, `laws.sc` with generics.md §4, language §7.1/§13.2 and rules.md B.9 | P11 | `make -C compiler test` |

Width: code-1 8, code-2 2, test 1, review 2. No scaffold. Critical path inside the stage: P04/P08 (generators) → P09 → P11.

### Stage M4b: HIR integration and conformance, pool 6

Requires M2 and M3 merged, M4a merged, M4p merged (the conformance tests use `prelude/core.sc` and `reqs.sc`; tests that declare their own requirements need only `core.sc`).

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| B01 | scaffold | EDIT `src/sema/generics.h`, `src/sema/reqs.h`, `src/sema/dynobj.h` (reconcile `GenHost`, `GenHooks`, `Decl`/`Unit` and signatures with the merged M2 `hir.h` and M3 `types.h`/`typer.h`/`tc.h`, and with M3's answer to requests R1–R5); CREATE `src/sema/gen_hir.h` (inline accessors over M2's HIR: generics, constraints, requirement members, satisfaction members) | M4a, M2, M3 | `make -C compiler` |
| B02 | scaffold | CREATE `tests/generics/ok_smoke_generic_fn.sc`: one generic function `max(T: type, a: T, b: T) -> T where Ord(T)` called with `i32`, the stage smoke test | B01 | `test -s compiler/tests/generics/ok_smoke_generic_fn.sc` (the test passes once B18 is merged) |
| B03 | scaffold | EDIT `src/driver/pipeline.c` (stage row `{"generics", stage_generics}` after typing) and `src/driver/options.c` (`--dump-reqs`); CREATE `src/sema/gen_stage.c`: `stage_generics` calling `gen_check_unit`, `dump_reqs` | B01 | `make -C compiler` |
| B04 | code-1 | CREATE `src/sema/collect_gen.c`: `Generics` of every item from HIR, parameter kinds, outlives indices, `where` to `Pred`, method head parameters, `gen_of`, `gen_collect_unit` driver for the generics phase | B01 | `make -C compiler` |
| B05 | code-1 | CREATE `src/sema/collect_req.c`: `Req` from requirement items (prerequisites, operations with own generics and `self` mode, fresh lifetime parameters for elided lifetimes, laws kept opaque), `req_bind_known` on prelude names | B01 | `make -C compiler` |
| B06 | code-1 | CREATE `src/sema/collect_sat.c`: `Sat` from `satisfy` items (parameters, args, where, binds resolved to the bound item, law lines with mode, `unsafe`), call `coh_add` after all of the unit's satisfactions are collected, in source order | B01 | `make -C compiler` |
| B07 | code-1 | CREATE `src/sema/check_wf.c`: `wf_check`, `wf_note`, `wf_drain` (substitute args into the declaration `where`; concrete → `req_resolve` + `diag_unsat`; abstract → `env_has`; E505 with the "restate" hint when an implied bound would have applied elsewhere; propagation through fields) | B01 | `make -C compiler` |
| B08 | code-1 | CREATE `src/sema/solve_req.c`: the `OB_REQ` handler registered with `infer_set_handler` for the `where` obligations of generic calls (ready when the arguments are concrete, improvement for `RQ_DETERMINING` through `req_improve`, `OBR_STUCK` while a variable remains; failure → `diag_unsat`), and the scheme generalisation entry used by `scheme.c` | B01 | `make -C compiler` |
| B09 | code-1 | CREATE `src/sema/op_lookup.c`: strong `gen_param_use` (request R1): lookup in the `Env` for a method call, field access, operator, index, `for` or deref on a `TY_PARAM` operand (qualified `R.op`, unqualified when unambiguous, operator → the requirement of generics.md §4), `gen_e512` with the list of constraints in scope | B01 | `make -C compiler` |
| B10 | code-1 | CREATE `src/sema/alias.c`: `alias_expand` (substitute, wf), generic alias arity check | B01 | `make -C compiler` |
| B11 | code-1 | CREATE `src/sema/iface_sats.c`: write/read `Sat` and generics references through M2's record hook; load imported satisfactions with `imported = true` before the unit's own coherence | B01 | `make -C compiler` |
| B12 | code-1 | CREATE `src/sema/decl_rules.c`: declaration rules: `where` on `struct`/`enum`/`union` requirement-only (Requirement 2), generic union rules, prerequisite cycles, requirement parameter kinds, `deref_check_self_methods` (E321), parameters-occur-in-args rule of B.5 | B01 | `make -C compiler` |
| B13 | code-2 | CREATE `src/sema/check_sat.c`: satisfaction checks (Requirement 11): arity, prerequisites via `req_resolve` (E505), bindings complete and no unknown name (E508), bound function type vs operation signature through `ty_apply` + `sig_alpha_eq` (E300), bound function's own `where` implied by the satisfaction's (E505), law-line presence, `unsafe` only on `Send`/`Sync`, body checked once in its `Env` | B04, B05, B06 | `make -C compiler` |
| B14 | code-2 | CREATE `src/sema/check_call.c`: `gcall_open` (explicit all-or-none E309, kinds E308, omitted `T: type` as fresh variables from `infer_fresh`), `gcall_close` (each `where` predicate substituted and resolved, E505 with the generic's definition and the call site, `inst_intern`), E305 at calls of inferred functions | B04, B07 | `make -C compiler` |
| B15 | code-2 | CREATE `src/sema/check_body.c`: for each generic definition build `Env` (where, closure, implied bounds for methods of `S` and satisfactions with first argument `S(params)`), set `Tc.genv`, call `tc_check_fn_body` (request R2), drain `wf`, skip instantiations | B04, B07, B09 | `make -C compiler` |
| B16 | code-2 | CREATE `src/sema/scheme.c`: generalisation of private functions with omitted types: `Req` obligations → inferred `where`, `HasField`/`HasMethod` on an unconstrained variable → E311, plain-value-type restriction (E305 left to M3), recursive functions monomorphic | B04, B08 | `make -C compiler` |
| B17 | code-2 | CREATE `src/sema/gen_hooks.c`: strong definitions of M3's weak `gen_check_item` (collect and check generic items), `gen_call` (opens and closes a `GCall`, types the call from the instantiated signature), `tc_default_sat_host` (returns `&gen_sat_host`), sets `GenCtx.tcx`, `sat_host_install` | B04, B09 | `make -C compiler` |
| B18 | code-2 | CREATE `src/sema/gen_driver.c`: `gen_check_unit` order: collect generics, collect requirements, collect satisfactions + coherence, declaration rules, satisfaction checks, `wf_drain`, bodies; owns the `GenCtx` of a session; `gen_dump_reqs` (sorted golden format) | B04–B06, B12 | `make -C compiler` |
| B19 | test | CREATE `tests/generics/err_e505_*`: `missing_sat`, `where_failed`, `float_ord`, `ptr_equals`, `fnptr_equals`, `cycle`, `prereq_at_satisfaction`, `integer_float`, `no_fallback_second_sat`, `not_iterable` | B18 | `sh compiler/tests/run.sh generics` |
| B20 | test | CREATE `tests/generics/err_e505_wf_*`: `concrete_cell_string`, `abstract_missing`, `propagate_holder`, `own_method_ok_other_fn_err`, `satisfaction_first_arg_implied_ok`, `alias_wf`, `dyn_payload_wf` (the last two `// skip:` until M4c) | B18 | `sh compiler/tests/run.sh generics` |
| B21 | test | CREATE `tests/generics/err_e512_*`: `method_on_param`, `plus_without_add`, `eq_without_partial_eq`, `field_of_param`, `qualified_op_ok`, `unqualified_ambiguous`, `implies_prereq_ok` | B18 | `sh compiler/tests/run.sh generics` |
| B22 | test | CREATE `tests/generics/ok_*`: generic fn, `T` explicit and inferred, methods on generic types, generic alias, nested generics, `const n` arrays, requirement with own type parameters (`Hash`-shaped, Q175), `err_e309_partial_args`, `err_e308_kind` | B18 | `sh compiler/tests/run.sh generics` |
| B23 | test | CREATE `tests/generics/ok_for_*`, `err_for_*`: generic code over iterators (`where Iterator(I, T)` in a body, `for` over a `TY_PARAM` with the constraint, E512 without it), `for x in ^v` falling through to `IntoIter` (Q185) with a local `Vec`-shaped generic type, `IntoIter` + `Iterator` with generic satisfactions, item type improved by the determining first argument; non-generic `for` forms are M3's tests | B18 | `sh compiler/tests/run.sh generics` |
| B24 | test | CREATE `tests/generics/ok_index_*`, `err_index_*`: generic user types satisfying the four `Index*` requirements, an `Index(T, K, V)` constraint used in a body in value, shared, exclusive and assignment contexts, missing `IndexMut` E505, indexing a `TY_PARAM` without a constraint E512, `Deref` once on a generic guard; non-generic forms are M3's tests | B18 | `sh compiler/tests/run.sh generics` |
| B25 | test | CREATE `tests/generics/ok_deref_*`, `err_e321_deref_self_method`, `ok_scheme_*`, `err_e311_scheme_field`: private polymorphic functions, `HasField` ambiguity | B18 | `sh compiler/tests/run.sh generics` |
| B26 | test | CREATE `tests/coherence/err_e506_*` (directories where units are needed): `duplicate`, `generic_overlaps_concrete`, `blanket_overlaps_all`, `where_does_not_disambiguate`, `iterator_two_per_first_arg`, `intoiter_two`, `deref_two_u`, `asslice_and_asstr`, `plain_enum_partial_eq`, `user_partial_eq_slice`, `user_iterator_mut_forwarding` | B18 | `sh compiler/tests/run.sh coherence` |
| B27 | test | CREATE `tests/coherence/err_e507_*` and `ok_orphan_*`: user unit for prelude requirement on `i32`, `ref(a, Vec(T))` in user unit, `satisfy Drop(ref(a, Vec(T)))`, `unsafe satisfy Send(own(Vec(T)))`, headless `satisfy(T) R(T)` outside `R`'s unit, tuple/`ptr`/`dyn` first argument; ok: requirement unit for primitives, head unit via `ref`/`own`/`[N]T`, wrapped and unwrapped never unify | B18 | `sh compiler/tests/run.sh coherence` |
| B28 | test | CREATE `tests/coherence/err_e508_*`, `err_e300_bound_fn_*`, `err_law_line_missing`, `ok_sat_*`: extra clause, unknown operation, bound function more general than the signature (region-erased); the lifetime cases of Q154 (lifetime-renamed ok, lifetime mismatch E300) are tested by M5 | B18 | `sh compiler/tests/run.sh coherence` |
| B29 | test | CREATE `tests/unit/test_gen_iface.c` (round-trip of `Sat` records through a fake writer/reader pair, imported flag) and `tests/generics/ok_reqs_dump.sc` with golden `ok_reqs_dump.reqs` (`// dump: reqs`) | B11, B18 | `make -C compiler test` |
| B30 | review | CREATE `docs/reviews/m4b-sat-wf.md`: reviewer checks `collect_*`, `check_sat`, `check_wf`, `decl_rules` against Requirements 2, 11, 14, 15 and Q156 | B19–B29 | `make -C compiler test` |
| B31 | review | CREATE `docs/reviews/m4b-calls-bodies.md`: reviewer checks `check_call`, `check_body`, `op_lookup`, `scheme`, `solve_req`, `gen_hooks` against Requirements 13, 16, 17, 20–23 and Q99 | B19–B29 | `make -C compiler test` |

Width: scaffold 3, code-1 9, code-2 6, test 11, review 2. Pool 6. Critical path: B01 → B06 → B13 → B26/B27. Sequential: B01 (reconcile) before any code task; B18 needs B04–B06.

### Stage M4c: trait objects, pool 4

Beside M4b; type level only (needs M4a and M3's `ty_dyn`). Conformance for trait objects is in M4d because it needs the checker.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| C01 | scaffold | CREATE `src/sema/dynobj.h` (text in Interfaces) | M4a | `make -C compiler` |
| C02 | code-1 | CREATE `src/sema/dynobj_safe.c`: `dyn_object_safe` (receiver-only `T`, no own type/`const` params or constraints, lifetime params allowed, single type-parameter requirement), `dyn_consumes` | C01 | `make -C compiler` |
| C03 | code-1 | CREATE `src/sema/dynobj_call.c`: `dyn_can_call` table (generics.md §5: `dyn_ref` ref only; `dyn_mut` ref and mut; `dyn_own` ref, mut when `var`, own) | C01 | `make -C compiler` |
| C04 | code-1 | CREATE `src/sema/dynobj_bounds.c`: `dyn_parse_bounds` (`R + Send + Sync + a` into `DB_*` bits and a region), variance note (covariant in `a`) | C01 | `make -C compiler` |
| C05 | code-1 | CREATE `src/sema/dynobj_vtable.c`: `dyn_vtable` (resolve `R(payload)`, one entry per operation with bound function and receiver mode, `has_drop` from the payload's `Drop`) | C01 | `make -C compiler` |
| C06 | code-1 | CREATE `src/sema/dynobj_coerce.c`: `dyn_coerce` (requirement satisfied, object safety, shared never to `dyn_mut`, `own` to `dyn_own` lifetime rule via `GenHooks.outlives`, thread bounds through `GenHooks.send_sync`) | C01 | `make -C compiler` |
| C07 | code-1 | CREATE `src/sema/dynobj_reborrow.c`: `dyn_reborrow_type` (`&d` → `dyn_ref`, `^d` → `dyn_mut`, `^` on `dyn_ref` is E003 at the caller) | C01 | `make -C compiler` |
| C08 | code-1 | CREATE `src/sema/dynobj_ctor.c`: strong `ty_ctor_dyn` (elaborates `dyn_ref(a, R)`, `dyn_mut(a, R)`, `dyn_own(R + Send + a)` from `HirTy` to `ty_dyn`, E505 when `R` is not object-safe or not a requirement, `wf_note` for the payload) | C01 | `make -C compiler` |
| C09 | test | CREATE `tests/unit/test_dyn_safe.c` (`PartialEq` not safe, `Writer`-shaped with lifetime parameter safe, own type parameter not safe, constraint not safe, two-parameter requirement not safe) | C02 | `make -C compiler test` |
| C10 | test | CREATE `tests/unit/test_dyn_call.c` (full mode × receiver table incl. `var` binding, consuming call) | C03 | `make -C compiler test` |
| C11 | test | CREATE `tests/unit/test_dyn_vtable.c`, `tests/unit/test_dyn_bounds.c` (entries in operation order, drop flag, `R + Send + a`) | C04, C05 | `make -C compiler test` |
| C12 | test | CREATE `tests/unit/test_dyn_coerce.c`, `tests/unit/test_dyn_reborrow.c` (all `DynCoerceRes` outcomes; `ty_dyn` built with the right kind, bits and region) | C06, C07, C08 | `make -C compiler test` |
| C13 | review | CREATE `docs/reviews/m4c-dyn.md`: reviewer checks `dynobj_*` against generics.md §5, Q135, Q154, rules.md H.6 | C09–C12 | `make -C compiler test` |

Width: scaffold 1, code-1 7, test 4, review 1. Pool 4 (the stage is small and shares the pool budget with M4b).

### Stage M4d: gate, stubs, `map.sc`, remaining conformance, pool 5

Requires M4b, M4c and M4p merged.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| D01 | scaffold | EDIT `src/sema/generics.h`, `src/sema/reqs.h`, `src/sema/dynobj.h` only if the merge changed a signature; CREATE `tests/generics/map_stubs/std/` and `tests/prelude/ok_load.sc` (empty program, checks that the whole prelude loads and every `PreludeReq` is bound) | M4b, M4c, M4p | `sh compiler/tests/run.sh prelude` |
| D02 | scaffold | EDIT `src/sema/gen_stage.c`: after checking the prelude units, assert every `PreludeReq` is bound (internal error naming the missing name) | D01 | `make -C compiler` |
| D03 | code-1 | CREATE `tests/generics/map_stubs/std/vec.sc`: `Vec(T)` with `new`, `push`, `len`, `has`, `get`, `get_ref`, `get_mut`, `set`, `as_slice`, `as_slice_mut`, `equals`, `lt`, `le`, `hash`, the satisfactions of spec/lib/vec.md lines 53–72 (`Index` with `Copy(T)`, `IndexRef`, `IndexMut`, `IndexSet`, `AsSlice`, `AsSliceMut`, `PartialEq`, `Eq`, `PartialOrd`, `Ord`, `Hash`, `IntoIter`/`Iterator` with `VecIter`, `VecIterMut`, `VecIntoIter`); every body is `unreachable();` or a field read | D01 | `sh compiler/tests/run.sh generics` |
| D04 | code-1 | CREATE `tests/generics/map_stubs/std/hash.sc`: `Hasher`, `Hash` (spec/lib/hash.md lines 56–72 verbatim), `SipHash13` with inherent `keyed`, `write`, `finish`, `satisfy Hasher(SipHash13)`, `Hash` for the integer types with `law consistent by assume("stub")`, bodies `unreachable();` | D01 | `sh compiler/tests/run.sh generics` |
| D05 | code-2 | CREATE `tests/generics/ok_map.sc` (copy of `spec/examples/map.sc` with `satisfy PartialEq(Key)`, `satisfy Eq(Key)` and the `consistent` law line added, Open question 7), `// flags: -I tests/generics/map_stubs`, `// q: Q99 Q156 Q175 Q97 Q139` | D03, D04 | `sh compiler/tests/run.sh generics/ok_map` |
| D06 | code-2 | CREATE `tests/generics/err_map_orig.sc`: the original `map.sc` text; expects E505 at `satisfy Hash(Key)` (prerequisite `Eq(Key)` unsatisfied) and records the spec issue | D03, D04 | `sh compiler/tests/run.sh generics/err_map_orig` |
| D07 | test | CREATE `tests/prelude/ok_cmp_*.sc`: `==`/`<` on `str`, slices, arrays, tuples, `Option`, `Result`, plain enum, `bool`, `char`; floats compare with `<` but `max(T)` `where Ord(T)` with `f64` is `err_e505_float_ord.sc` | D01 | `sh compiler/tests/run.sh prelude` |
| D08 | test | CREATE `tests/prelude/ok_index_*.sc`, `err_index_*.sc`: arrays, slices, `str` with any integer index, `x[k] = e` on array, `str` has no `IndexMut` (E505), `Integer` constraint on the index type | D01 | `sh compiler/tests/run.sh prelude` |
| D09 | test | CREATE `tests/prelude/ok_integer_*.sc`, `err_integer_*.sc`: `Integer(T)` for `i32`, `c_int`, `usize`, not `bool`/`f64`/enum; user `satisfy Integer` E506; `T.checked_from(I, x)` | D01 | `sh compiler/tests/run.sh prelude` |
| D10 | test | CREATE `tests/prelude/err_e506_*.sc`, `err_e507_*.sc`: `satisfy PartialEq([]Point)` E506, `satisfy Eq(E)` for plain enum E506, user `Iterator(mut(a, X), T)` E506, `satisfy Ord(i8)` in a user unit E507 | D01 | `sh compiler/tests/run.sh prelude` |
| D11 | test | CREATE `tests/dyn/err_*.sc`: not object-safe requirement (`PartialEq`) E505, `dyn_ref` calling `self: mut` E003, `dyn_mut` from `ref` E300/Q27, `dyn_own` with borrow payload, own-param operation, non-`Send` payload into `dyn_own(R + Send)` (`// skip:` until M5 hook) | D01, C13 | `sh compiler/tests/run.sh dyn` |
| D12 | test | CREATE `tests/dyn/ok_*.sc`: `dyn_ref(_, Error)`-shaped, `dyn_mut(a, Writer)`, `dyn_own(R)` consuming call, `dyn_own(R + a)`, reborrow `&d`/`^d`, coercion at argument and return boundary, `as` | D01, C13 | `sh compiler/tests/run.sh dyn` |
| D13 | test | CREATE `tests/generics/ok_alias_hashmap.sc`: `type Map(K, V) = HashMap(K, V, SipHash13);` with `Map.new()` and `m.get(k)` through the alias (Q175), WF through the alias, with the D03/D04 stubs | D03, D04 | `sh compiler/tests/run.sh generics/ok_alias_hashmap` |
| D14 | test | CREATE `tests/generics/ok_inst_dump.sc` with golden `ok_inst_dump.insts` (`// dump: insts`): the instantiation table of a small program, deduplicated | D01 | `sh compiler/tests/run.sh generics/ok_inst_dump` |
| D15 | test | CREATE `docs/generics-impl.md`: what M4 implements, each reading chosen where the spec is silent, how M5/M6/M7/M8 call in (Interfaces table) | D05–D14 | `test -s docs/generics-impl.md` |
| D16 | test | EDIT `docs/spec-issues.md`: append the entries of the Open questions below in the file's entry format; CREATE `tests/qrows.d/m4.txt` (M4's only row-waiver file) | D05–D14 | `make -C compiler test` |
| D17 | review | CREATE `docs/reviews/m4d-final.md`: reviewer runs the whole suite, checks every Q row in the Related line has a `// q:` test (`make -C compiler qcheck`) and Requirement 33 | D15, D16 | `make -C compiler test` |

Width: scaffold 2, code-1 2, code-2 2, test 10, review 1. Pool 5. Critical path: D01 → D03/D04 → D05.

### Totals

| Stage | Tasks | Max width | Pool | Runs |
|---|---|---|---|---|
| M4a | 34 | 12 (test) | 6 | first |
| M4p | 13 | 8 | 4 | beside M4a (after M2b) |
| M4b | 31 | 11 (test) | 6 | after M4a, M4p |
| M4c | 13 | 7 | 4 | beside M4b |
| M4d | 17 | 10 (test) | 5 | last |

108 tasks, widest batch 12. M4a plus M4p together use 10 workers, M4b plus M4c 10: the orchestrator should run each pair as two `/execute` runs with pools of 6 and 4.

Milestone critical path in one line: M3 `types.h` → A01–A03 → A07/A10 → A17/A18 → A26/A27 → B01 → B06 → B13 → B26/B27 → D03/D04 → D05 (`map.sc`).

## Open questions

Each goes to `compiler/docs/spec-issues.md` (task D16) with the reading implemented.

1. **Error codes missing for declaration-level failures.** Spec says "an error at the declaration" (Q156: a proposition or lifetime-outlives constraint in a type's `where`; generics.md §3: generic union without `Copy(T)` on every parameter, or with a lifetime parameter), "an error" for a prerequisite cycle (rules.md B.3), for a missing `law` line (B.5), for a parameter not occurring in the argument list (B.5) and for a user `satisfy Copy/Zeroable/Integer` (G.4.0). Reading: E505 for the where/union/cycle cases; E506 for compiler-provided requirements (they overlap the compiler's); missing law line E508; parameter not in args E508. Needs numbers in language.md §15.2.
2. **Several prelude units and H.3.** modules-and-tooling.md §5 lists `prelude/ints.sc`, `laws.sc`, `c99.sc` as the prelude units, and H.8 puts `satisfy Ord(i8)` in `ints.sc`. M4 needs `core.sc`, `reqs.sc`, `builtins.sc`, `floats.sc`, `cmp.sc`, `index.sc` too. Reading: all `prelude/*` units are one unit for H.3 place 1 and for G.4.0, and each imports the earlier ones so C1 sees every satisfaction. The unit list needs extending (`c99.sc` is not M4).
3. **Where law lines live.** B.5 puts `law l by mode;` inside the `satisfy` block; B.9 says the law lines of prelude satisfactions are one fixed list in `prelude/laws.sc`. Reading: a prelude satisfaction with laws (`Eq`, `Ord`, ...) is written whole in `laws.sc`; `PartialEq`/`PartialOrd` (no laws) are in the files with their bound functions.
4. **Implied bounds for a wrapped first argument.** Q156 says implied bounds hold "in satisfactions whose first argument is `S(params)`". Satisfactions such as `IntoIter(ref(a, Vec(T)), …)` have `ref(a, S(T))`. Reading: literal, only a first argument that is exactly `S(params)`; the wrapped form restates the constraint. Widening later is compatible, as Q156 notes.
5. **`Index*` determining or not.** language §7.1 says at most one satisfaction per requirement for a given `(T, K)`, citing H.2, but H.2 lists the determining requirements and says no other has the rule. Without it `x[k]`'s `V` is not a function of `(T, K)`. Reading: H.2 literally (only the listed six); M3's index desugaring (task D06 of the M3 plan) queries M4's satisfaction host (`sat_host.c`, installed with `tc_set_sat_host`), which takes the unique candidate for `(T, K)` and reports E311 when two exist.
6. **Contract refinement identity.** B.5 discharges "at once" when the bound function's `requires` equals the operation's after substitution, but `Map.get`'s `requires(self.has(key))` and `Index.get`'s `requires(has(self, key))` differ syntactically (a method call versus a requirement operation). M4 stores both and checks nothing; M7 must decide (normalise requirement operations to the satisfaction's bound functions).
7. **`spec/examples/map.sc` does not type-check as written.** `satisfy Hash(Key)` needs `Eq(Key)` (prerequisite of `Hash`, B.3) and `Eq` needs `PartialEq(Key)`, which the sketch omits ("by derive"), and a satisfaction of `Hash` needs the law line `consistent`. Test D05 uses a copy with those added; D06 pins the original's E505.
8. **Trait objects over requirements with several parameters.** `dyn_bound = path {+ path}` has no argument list, and object safety speaks of one `T`. Reading: only a single-type-parameter requirement is allowed in `dyn_*`; any other is E505 "multi-parameter requirement".
9. **Tuple arity of prelude satisfactions.** generics.md §4 says "tuples per arity" with no bound. Reading: arities 2–8 in `prelude/cmp.sc` and `laws.sc`; a larger tuple has no satisfaction.
10. **Unqualified requirement operations from two constraints.** generics.md §4 allows the unqualified name only "when no other name in scope has that spelling"; two constraints that both declare, say, `write`, are not covered. Reading: ambiguity asks for the qualified form (E512 with that hint).
11. **No requirements for unary and bitwise operators.** generics.md §4 binds `+ - * / %`, `== != < <= > >=` only. In a generic body `-x`, `!x`, `~x`, `&`, `|`, `^`, `<<`, `>>` have no requirement and are E512 (language §9.8 says only constrained operators are allowed). Library code that needs them (`Wrapping`-style) is blocked; likely C26.
12. **Const-term equality in overlap.** H.2 uses G.5.2 equality for `[N]T`; the normaliser is M3/M7. Until it exists M4 compares by `term_eq` and treats other neutral pairs as unifying (a possible overlap is reported, H.2 says so). A false E506 is possible for terms that G.5.2 would separate.
13. **`Send`/`Sync` structure and `dyn_own` lifetimes.** The structural rule (concurrency.md §3) and region constraints are M5; M4 installs permissive hooks, so `// skip:` marks the tests that need them.
14. **Forwarding satisfaction body.** `Iterator(mut(a, I), T)`'s bound function calls `next` through a `mut(mut(a, I))`; it must type-check in the prelude (`prelude/reqs.sc`) but its implicit reborrow (language §9.8 Copy bullet) is a borrow-checker rule. Declared with a body if M3's typing accepts it, otherwise as an intrinsic.
15. **Generic bound function constraints.** B.5 says bound functions "may be generic; they are instantiated with the satisfaction's parameters", but not whether a bound function's `where` must be implied by the satisfaction's `where` or is checked per instantiation. Reading: implied at the definition (E505 at the `const` line), which keeps "checked once".
16. **Requests R1–R5 to M3** (Interfaces): the M3 plan says M3 never sees `TY_PARAM` and gives M4 four weak hooks; checking a generic body once (Q99) also needs a fifth hook for operations on an abstract operand, a per-body entry, a parameter oracle for `Copy`/`Zeroable`, bound bits on `ty_dyn` and the environment on `Tc`. If M3 declines, M4 must re-implement part of the typer (`tc.h`), which this plan does not budget.
17. **E505 ownership.** M3 reports E505 at `?`, comparison, indexing and `for` from the host's answer; M4 reports it for generic calls, satisfaction prerequisites, well-formedness and trait objects. A body check of a generic function that uses `==` on an abstract operand without the constraint is E512 (language §9.8), not E505; M3 must route that case through `gen_param_use` (R1) or it will print E505.
