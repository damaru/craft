# Generics in the Craft compiler: what M4 implements

Status: M4d (D15). Companion to `docs/plans/compiler-m4-generics-requirements.md`
and the reviews `docs/reviews/m4b-sat-wf.md`, `docs/reviews/m4b-calls-bodies.md`
and `docs/reviews/m4c-dyn.md`.

M4 adds generics, requirements and satisfactions to the type checker, the real
prelude, and the type-level library later milestones call. No monomorphisation,
mangling, C emission, law checking, proof terms or borrow/move/drop checking
happen in M4 (Non-goals).

## What M4 implements

**Tables and collection** (`collect_gen.c`, `collect_req.c`, `collect_sat.c`,
`gen_hir.h`). Every generic item has a `Generics` record: `T: type`,
`a: lifetime` with outlives bounds, `const n: T`, and `where` predicates
`R(args)` (`T: R` is stored as `R(T)`). Requirements keep their parameters,
prerequisites, operations (with own type/lifetime/const parameters, receiver
mode, `where` and opaque `requires`/`ensures`) and laws (name, parameter count
and opaque HIR). Satisfactions keep their parameters, argument tuple, `where`,
`unsafe` flag, bindings, law lines and contract lines. Elided lifetimes stay
`RG_ELIDED`; elision is M5's.

**Placement and coherence** (`orphan.c`, `coherence.c`). H.3 with wrapper
stripping and the prelude-as-one-unit rule (decision R3-3); `RQ_UNIT_ONLY`
requirements (`Drop`, `Deref`, `DerefMut`, `Send`, `Sync`); H.2 overlap by
unification, `RQ_COMPILER_ONLY` E506 (`Copy`, `Zeroable`, `Integer`, plain-enum
`PartialEq`/`Eq`), plain `satisfy Send`/`Sync` E506, the `AsSlice`/`AsStr` pair
E506, determining requirements by their `out` parameters (ISS-681), and
`coh_check_all` for the link step (M8).

**Dispatch and generic checking** (`dispatch.c`, `improve.c`, `sat_host.c`,
`op_lookup.c`, `check_call.c`, `check_body.c`, `scheme.c`, `gen_hooks.c`).
H.4 one-way matching, no fallback, `where` recursion, cycle detection,
compiler-provided answers, determining improvement (`req_improve`, including
the forwarding `Iterator(mut(I), T)` chain), and the `SatHost` M3 queries.
Generic bodies are checked once with abstract parameters: an operation on an
abstract type comes from the constraints in scope (qualified `R.op` always,
unqualified when unambiguous) or is E512. Well-formedness (`check_wf.c`) checks
every written type against its declaration `where` with implied bounds (Q156,
widened to function signatures by ISS-683). Private inferred functions are
schemes (Q100). Generic calls (`gcall_open`/`gcall_close`) check all-or-none
explicit arguments (E309/E308), `where` predicates (E505 naming requirement,
arguments, failing clause, generic and definition), and intern instantiations
(`InstTable`, two calls differing only in `const n` are two entries). A generic
alias is transparent (`alias_expand`).

**Trait objects, type level** (`dynobj.h`, `dynobj_safe.c`, `dynobj_call.c`,
`dynobj_bounds.c`, `dynobj_vtable.c`, `dynobj_coerce.c`, `dynobj_reborrow.c`,
`dynobj_ctor.c`). `dyn_ref(a, R)`, `dyn_mut(a, R)`, `dyn_own(R [+ Send] [+ Sync]
[+ a])` are elaborated by `ty_ctor_dyn`: object safety (receiver-only `T`, no
own type/const parameters or constraints on an operation, lifetime parameters
allowed, single type-parameter requirement) else E505; the mode x receiver
table `dyn_can_call`; `dyn_parse_bounds` into `DB_SEND`/`DB_SYNC` and a region;
`dyn_vtable`; `dyn_coerce` (satisfaction, never shared into `dyn_mut`, an
outlives obligation recorded for `dyn_own(R + a)`); `dyn_reborrow_type`.
`gen_hooks.c`'s `ctor_dyn` installs the constructor with `tc_set_gen_hooks`.

**Qualified requirement operation calls** (`req_op_call` in `gen_hooks.c`,
called from `call.c` through `TcGenHooks.req_op`; D05). `R.op(T, args...)` with
a concrete (or borrowed-parameter) receiver resolves the operation's own type
and const parameters from the leading explicit arguments, matches the
requirement's parameters from the declared parameter types, resolves `R(args)`
through the satisfaction table or the environment (`Hash.hash(SipHash13, &k,
^h)`, `Hash.hash(H, &x.id, h)`), checks the operation's own `where` (`Hasher(H)`)
and coerces the value arguments.

**MD-1 additions (ISS-704; SI-068).** A type-application receiver
(`Vec(usize).new()`, `Map(K, V).new()`, `Vec(usize).get(...)`) is elaborated by
`type_expr.c` and its head parameters bind the method's head generics
(`gcall_apply_head`, the `type_app_call` hook); a method value through a type
application (`const has = Map(K, V).has;`) resolves to the method declaration
and the `type_app_value` hook substitutes the head parameters. Imported source
units are resolved so the interface stubs map to their source declarations
(`genh_canon_def`), giving one `req_by_decl` identity for requirements,
satisfactions and types across an import; the ParamOracle normalises parameter
keys by name. `Hash` is no longer declared in `prelude/core.sc` (Q156 places it
in `std/hash`), and the Eq/Ord symmetric/transitive laws are enabled through
the rules.md B.2 hypothesis parameter spelling.

**The prelude** (`compiler/prelude/*.sc`, 9 units + `c99.sc`). Real Craft
compiled like any unit, with intrinsic declarations legal only in
compiler-provided units (Q147). M4d unblocked the generic satisfactions of
`cmp.sc` (slices, arrays, tuples 2..8, `Option`, `Result`), `index.sc` (arrays,
slices, `slice_mut`, `str`) and the forwarding `Iterator(mut(I), T)` of
`reqs.sc`; the earlier M4p text had kept them commented out waiting for M2g's
`as.sat.gen` payloads. The requirement-interface record (`sci_write.c`
`req_op_rec`, `exports.c`, `collect_req.c` `collect_imported`) now carries an
operation's own `where` and generics and treats an unwritten result as `void`.

**The .sci sections M4 owns** (Requirement 27): `@sats` (`iface_sats.c`) and
`@inline` (`iface_inline.c`), registered through M2's `iface_register_kind`.

**Tests.** `tests/generics`, `tests/coherence`, `tests/dynobj` (type-level trait
objects; distinct from M10's `tests/dyn`), `tests/prelude` and the M4 Q-row
budget in `tests/qrows.d/m4.txt`.

## Readings chosen where the spec was silent

Each is recorded in `compiler/docs/spec-issues.md` (D16). Summary:

1. Declaration-level errors (R3-2): E505 for a type's `where`/union/cycle
   checks; E506 for compiler-provided requirements and plain `satisfy Send`/
   `Sync`; E508 for a missing law line and a parameter not in the arguments;
   E308 for an explicit lifetime argument at a call (SI-051).
2. Prelude units (R3-3): one unit for H.3 place 1 and G.4.0, each importing the
   earlier ones; every law-stating prelude item is in `prelude/laws.sc`,
   generated from `tools/laws.tab` (SI-052).
3. Implied bounds (Q156): literal, only when the first argument is exactly
   `S(params)`; the wrapped form restates the constraint (SI-053).
4. `Index*` are not determining (R3-4); the index desugaring asks the host,
   which takes the unique candidate for `(T, K)` (SI-054).
5. Contract refinement identity is unchecked in M4; M7 decides (SI-055).
6. `spec/examples/map.sc` was corrected by the spec edit of R3-1 (SI-056).
7. Trait objects over a requirement: only a single-type-parameter requirement
   is allowed in `dyn_*`; any other is E505 (SI-057).
8. Tuple arity 2..8 (SI-058).
9. Unqualified requirement operations from two constraints: ambiguity asks for
   the qualified form (E512) (SI-059).
10. Unary and bitwise operators have no requirement; E512 in a generic body
    (SI-060).
11. Const-term equality in overlap compares by `term_eq` and treats other
    neutral pairs as possibly overlapping (SI-061).
12. `Send`/`Sync` structure and `dyn_own` lifetime rules are M5's; the
    obligation is recorded, `gen_set_hooks` installs M5's `send_sync`
    (SI-062).
13. A forwarding satisfaction's body may be an intrinsic when M3 cannot yet
    type the reborrow; the forwarding `Iterator` is a wrapper function
    (SI-063).
14. Also recorded: the trait-object payload argument and bound list (SI-048),
    marker/assumed trait objects and the static `dyn_own` obligation (SI-049),
    the written payload vs coercion source (SI-050).

## How later milestones call in

| Consumer | Symbols |
|---|---|
| M5 | `req_builtin(PR_COPY/PR_ZEROABLE)`, `req_resolve` for `Drop`/`Send`/`Sync`, `dyn_consumes`, `gen_ctx` + `gen_set_hooks` (`GenHooks.send_sync`), `gen_dyn_obligations`, `sat_pairs`, `ReqOp.sig`, `Vtable.has_drop`, `Env` |
| M6 | `inst_get`/`inst_count` (incl. `cargs`), `req_resolve` (each requirement call, concrete), `dyn_vtable`, `Sat.binds`, `alias_expand`, the `@sats` and `@inline` readers (M6 writes neither); every instantiation is compiled strict whatever the requesting unit's `fp(...)` pragma (Q203) |
| M7 | `Req.laws`, `Sat.laws`, `Sat.clauses`, `ReqOp.contracts`, `req_bind_known` flags; `tools/laws.tab` (M7 edits modes and proofs there and regenerates `laws.sc`; never hand-edits `laws.sc`) |
| M8 | `coh_check_all` (link-time coherence), the `@sats` section reader/writer of `iface_sats.c`, `sat_overlap`, determining requirements through `req_nout`/`req_nin` (the `out` parameters), dispatch through `req_resolve` |
| M10 | `dyn_*` types as M3 elaborates them, the host's `for` answers for dynamic files |

## Testing conventions

Each conformance file carries a `// q:` header naming the Annex A rows it
covers. `sh compiler/tests/run.sh [area]` runs an area; `make -C compiler
qcheck STRICT=1 DUE=M4` checks that every Annex A row due at M4 has a test in
`tests/qrows.d/m4.txt` (or a waiver there). Unit tests for the type-level
library live in `compiler/tests/unit/test_gen_*`, `test_req_*`, `test_dyn_*`,
`test_sat_*`, `test_inst_*`.
