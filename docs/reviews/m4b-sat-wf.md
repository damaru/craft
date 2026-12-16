# Review B30: M4b collect passes, satisfaction checks, well-formedness, declaration rules

Reviewed at master `94d2610` (the `fix-values` merge; ISS-673, ISS-674 and ISS-675 are in):

- `compiler/src/sema/collect.h` (106 lines), `collect_gen.c` (679), `collect_req.c` (535),
  `collect_sat.c` (286), `gen_hir.h` (235) — the B04–B06 collect batch and the M2/M4 seam;
- `compiler/src/sema/check_sat.c` (871, B13), `check_wf.c` (637, B07), `decl_rules.c` (967, B12);
- what they call and what calls them: `gen_driver.c` (`gen_prepare_unit`/`gen_check_unit`,
  lines 368, 396), `gen_stage.c` (`gen_free_sema`, 124), `reqs_reg.c` (`req_add`/`req_get`,
  112–139; `flags_for`, 42–66; `gen_free`, 304), `diag_req.c` (`diag_placement`, 233),
  `dispatch.c` (`resolve_in`, 240–330), `sat_host.c` (`host_query`/`host_op`, 60–135),
  `alias.c` (`alias_expand` → `wf_check`, 209), `check_body.c` (`gen_body_env`, 127),
  `op_lookup.c` (`body_keyed`, 718+), and the two `.sci` ends that decide what an imported
  declaration even carries: `sci_write.c` (`requirement_rec`, 419; `fn_rec`, 358; `where_rec`,
  214) and `exports.c` (`fill_req`, 642; `read_where`).

Authorities, in this order: `spec/language.md` Q156 and §9.8, `spec/generics.md` §1 (constraints on
type declarations, implied bounds), §3 (generic unions), §4 (operator requirements);
`spec/rules.md` B.3/B.5, H.2–H.4. The plan (`docs/plans/compiler-m4-generics-requirements.md`)
Requirements **2, 11, 14, 15** are treated as a claim to be checked, not as an authority; where the
plan and the spec disagree the spec wins and the difference is noted.

Scope note: B31 reviews `check_call`, `check_body`, `op_lookup`, `scheme`, `solve_req` and
`gen_hooks`; they are cited here only where these four files depend on them (the `param_use` hook,
`gen_body_env`, the two-keying bridge).

Tests read alongside the code: every file in `compiler/tests/generics/` (73 `.sc`, 2 goldens) and
`compiler/tests/coherence/` (26 `.sc` + 3 directory tests), plus `tests/unit/test_gen_iface.c`.
Every repro below was run as a throwaway `.sc` in `/tmp` against `compiler/build/safec` (which is
built with ASan/UBSan); no compiler source was changed by this review.

Gates at review time, all run in this worktree by this review:

| gate | result |
|---|---|
| `make -C compiler` | exit 0 |
| `make -C compiler test` — unit | **142 passed, 0 failed** |
| — conformance | **1087 passed, 0 failed, 2 skipped, 0 xfail** |
| — cli | **86 passed, 0 failed** |
| — build | **18 passed, 0 failed, 0 skipped** |
| `make -C compiler hdrcheck` | exit 0 |

The two skips are `generics/err_e505_wf_alias_wf` and `generics/err_e505_wf_dyn_payload_wf`, both
`// skip: M4c` — the only two in the suite; the first is discussed under "Test coverage gaps".

Counts: **1 high, 1 medium-high, 3 medium, 4 low**, plus the state of the M4/M3 keying bridge, the
carry lists and the fixture gaps.

---

## What was checked against which requirement

| Requirement | Where claimed implemented | Verdict |
|---|---|---|
| **2** — `where` on struct/enum/union requirement-only; generic union rules; instantiation field rules | `decl_rules.c:196` `check_type_where`, `decl_rules.c:304` `check_union_decl`; `check_wf.c:370-406` (instantiation) | Conforms for source declarations except **SW-5** and **SW-6**; does not cross a unit (**SW-1**) |
| **11** — satisfaction checks (arity, prereqs, bindings, signature comparison, pairs, clause lines, law lines, unsafe, body once) | `check_sat.c` throughout; `collect_sat.c:132` `collect_one` | Conforms on every point that the fixtures can observe — see "Checked and found conforming"; blocked on imported requirements (**SW-1**) and `const` parameter values (**SW-7**) |
| **14** — environment = `where` + prerequisite closure + implied bounds only for the type's own methods and `S(params)` satisfactions | `env.c` (M4a, out of scope here); `check_wf.c:71` `subst_app`; `check_sat.c:165` `sat_env`; `check_body.c:127` `gen_body_env` | Conforms; prerequisite closure is lost for imported requirements (**SW-1**) |
| **15** — well-formedness at every written type expression after substitution, concrete → satisfaction, abstract → env with the "restate" hint, propagation through fields | `check_wf.c` (`check_app`, 275; `check_fields`, 526; `check_sig`, 568; `wf_check_unit`, 606) | Partial: signatures, fields, variant payloads, nested types and aliases are checked; **locals, casts, generic arguments and trait-object payloads are not** (**SW-2**); private aggregates checked twice (**SW-3**) |
| **Q156** | as above plus generics.md §1 | Conforms to the wording except for the sites named in SW-2 |

---

## SW-1 (high) A `where` clause, a requirement's parameters/operations and its prerequisites do not cross a unit boundary

**Rule.** Q156: "The constraint is checked at every type expression `S(A1, ..., An)` after
substitution … a concrete argument needs a satisfaction". Requirement 14: "The environment of a
definition is its `where` predicates, their prerequisite closure". Requirement 11: a satisfaction
is checked "where it is written", including "arity", "prerequisites satisfied for its arguments" and
"each bound function's type equals the operation signature". None of these says "only when the
declaration is in the same unit", and M4's own interface section promises imported declarations are
first-class (`gen_hir.h:28-39`).

**Code.** M2 builds no `HirGenerics.where` and no `as.req.*` for a **source** item
(`hir_build_item.c:283-288`: `NK_REQUIREMENT` sets `d->ast` and nothing else). The `.sci` writer
serialises the `where` clause and the requirement's operations **from those fields**:
`sci_write.c:369-371` (`generics_rec`/`where_rec` on `&d->as.fn.gen`), `sci_write.c:419-448`
(`requirement_rec` writes `generics_rec`, `where_rec`, `prereq` and `named_defs(..., &d->as.req.ops)`
out of `d->as.req`). For a source unit every one of these is empty. What a unit writes for its own
requirements is therefore

```
  (requirement pub Q (generics) (prereq))
  (requirement pub R (generics) (prereq))
```

— no `tparam`, no `where`, no `op`. `exports.c:fill_req` (642–680) then reads that back into
`as.req`, and `collect_req.c:109` `collect_imported` (109–206) builds the `Req` from it: `ngp == 0`,
`nops == 0`, `where == NULL`. `collect_gen.c:598` `collect_hir_where` finds no `nwhere` for an
imported function, and `collect_sat.c:91` `contract_op_index` reads `reqdecl->ast`, so every
contract line of an imported requirement becomes E508.

**Repro** (each in `/tmp`; first `.sc` is the library unit, second imports it):

```c
/* (a) imported requirement loses its parameters and operations */
// lib.sc:  pub requirement Q(T: type) { fn f(a: ref(T)) -> bool; }
// main.sc: include("lib.sc"); struct W { x: i32 }
//          fn wf(a: ref(W)) -> bool { return a.x < 0; }
//          satisfy Q(W) { const f = wf; }            /* legal unit: W's unit */
// observed: E300 "`satisfy Q` gives 1 argument, but requirement `Q` takes 0"
//           E508 "`f` is not an operation of requirement `Q`"
// in one unit the same program is silent.

/* (b) qualified operation on an imported requirement */
// lib.sc:  pub requirement Q(T: type) { fn f(a: ref(T)) -> bool; }
// main.sc: include("lib.sc"); fn chk(T: type, a: ref(T)) -> bool where Q(T) { return Q.f(a); }
// observed: E512 "operation `Q.f` is not allowed on the abstract type `T`"
// single-unit equivalent: rc 0.

/* (c) prerequisite closure of an imported requirement */
// lib.sc:  pub requirement Q(T: type) { fn g(a: ref(T)) -> bool; }
//          pub requirement R(T: type) where Q(T) { fn f(a: ref(T)) -> bool; }
// main.sc: include("lib.sc"); fn chk(T: type, a: ref(T)) -> bool where R(T) { return Q.g(a); }
// observed: E512 "method `g` is not allowed on the abstract type `T`"
// single-unit equivalent: rc 0.

/* (d) a struct's where is not checked at an imported use */
// lib.sc:  pub struct Cell(T: type) where Copy(T) { pub v: T }
//          pub struct N { pub m: mut(i32) }
// main.sc: include("lib.sc"); struct Bad { c: Cell(N) }        /* N is not Copy */
// observed: rc 0.  Single unit: E505 "no satisfaction of Copy(N)".

/* (e) a generic function from another unit cannot be called at all */
// lib.sc:  pub fn need(T: type, x: T) -> T { return x; }
// main.sc: include("lib.sc"); ... need(i32, 1)
// observed: E305 "a public or foreign signature must write the type of 'T'"
//           E308 "'T' is not a type"  (reported at prelude/core.sc:9)
//           E308 "'i32' is a type and cannot be used as a value"
```

The `(e)` half shows the other side of the same seam: `sci_write.c:322` `params_rec` writes a
parameter-list type parameter as `(param T _)`, the reader turns it into a value parameter, and the
signature check then reports the definition's own `T` as an untyped value parameter. So **no
cross-unit generic call works**, and **no cross-unit `where` is checked**.

**Why the suite does not see it.** Every fixture that uses a `where` clause or a requirement
declares it in the unit under test. The three coherence directory tests that declare a requirement
in `lib.sc` (`err_e507_headless_tuple_ptr`, `err_e507_ref_vec_user`) only assert the E507 from
`coh_add`, which runs before the checks that need the parameters; the satisfaction is rejected at
placement and never enters the table, so no arity or binding diagnostic follows (this masking is
why a misplaced `satisfy` produces one E507 and no cascade).

**Consequence for the plan.** ISS-671 item 5 ("imported `ReqOp` signatures are unavailable") is
the small half of this: parameters, operations, prerequisites and every `where` are missing too.
B33's target (`tests/generics/map_stubs/std/vec.sc`, `std/hash.sc` and eventually the real
`std/vec.sc` arriving from B29/B33) declares `Hash` in one unit and satisfies it in others, which
is exactly the shape that fails today. This must be fixed before M4d.

**Fix direction.** Give M4 a way to fill (or have M2 fill) `as.req.gen/ops/laws` and
`HirGenerics.where` for a source unit before the `.sci` is written, or have the `.sci` reader call
`collect_gen`/`collect_req` on the source unit's AST when one is present. Either way the fixture
that pins it is one directory test: requirement in `lib.sc`, satisfaction and a generic use in
`main.sc`.

---

## SW-2 (medium-high) Requirement 15's local, cast, generic-argument and trait-object-payload sites are never checked

**Rule.** Q156, and plan Requirement 15: "every written type expression `S(A1…An)` (signature,
local, field, cast, generic argument, nested type, alias, trait-object payload) is checked after
substitution against `S`'s declaration `where`".

**Code.** `check_wf.c:493` `wf_note` and `check_wf.c:508` `wf_drain` exist for the queued form, and
`wf_drain` is called from `gen_driver.c:407` and `check_body.c:189`. But `wf_note` has **no
caller anywhere in `src/`** (only its declaration at `generics.h:218` and definition). The queue is
always empty, so `gen_driver.c:407` is a no-op. Correspondingly three of the four `WfWhere` values
are never passed: `WF_LOCAL`, `WF_CAST`, `WF_ARG`, `WF_DYN` (`generics.h:216`) appear nowhere;
only `WF_SIGNATURE` (`check_wf.c:582,585`), `WF_FIELD` (543,556) and `WF_ALIAS`
(`alias.c:209`) are used.

**Repro** with `struct N { v: mut(i32) }` (not `Copy`) and
`struct Cell(T: type) where Copy(T) { v: T }`:

```c
// in a signature:   fn g(x: []Cell(N)) -> i32        -> E505 "no satisfaction of Copy(N)"
// in a field:       struct S { f: Option(Cell(N)) }  -> E505
// in a generic arg: count(Cell(N)) (explicit T)      -> no diagnostic
// in a local:       var x: []Cell(N);                -> no diagnostic
// in a cast:        x as []Cell(N)                   -> M3's E314 fires first (see below)
// alias:            type A = Cell(N); fn f(a: A)     -> E505
```

The cast case cannot be reached because M3 rejects `x as Cell(N)` with E314 before any wf check,
so that site has no observable gap today; record it as part of the same missing wiring rather
than as a separate defect. (The trait-object payload is M4c; `WF_DYN` is listed for completeness.)

**Why it matters.** A local annotation is a written type expression, and Q156's example is exactly
a local: `Cell(String)` "fails where it is written". With SW-5 the missing local check also lets
a generic union be instantiated at a non-`Copy` argument without any diagnostic
(`var u: U(N) = U(N) { a: n };` was accepted in a probe where the same `U(N)` in a parameter type
was E505). `var x: Cell(own(i32))` and `var x: []Cell(mut(i32))` type-check silently.

**Test that hides it.** `err_e505_wf_*` all put the ill-formed type in a field or a signature;
nothing in `tests/generics/` or `tests/coherence/` writes `S(non-Copy)` in a local.

**Fix direction.** The sites exist as M3 hooks: queue `wf_note(g, env, ty, at, WF_LOCAL)` at the
local declaration, `WF_ARG` at `gcall_open`'s type arguments, `WF_CAST` in the cast rule,
`WF_DYN` in the M4c constructor; `wf_drain` already runs after each body.

---

## SW-3 (medium) `wf_check_unit` checks every private aggregate's fields twice

**Rule.** Requirement 30/31 and the diagnostic conventions of the other passes: one error per
cause, in a deterministic order. ISS-675 #3 fixed exactly this shape for E321 and for the
signature pass.

**Code.** `check_wf.c:624-627` guards the function kinds with `if (pass == 0 || !in_items(hu, d))`
because a private item is recorded in both `items` and `hidden` (`resolve_unit.c:132-134`). The
aggregate branch immediately below, `check_wf.c:629-633`, has **no such guard**, so pass 1 walks
the same private `struct`/`union`/`enum` again and `check_fields` reports every field error a
second time.

**Repro:**

```c
struct Cell(T: type) where Copy(T) { v: T }
struct Holder(T: type) { c: Cell(T) }       /* private -> E505 twice */
fn main() -> i32 { return 0; }
```

`public struct` variants report once (`pub struct Holder` gave one E505). The fixture
`err_e505_wf_concrete_cell_string.sc` and `err_e505_wf_propagate_holder.sc` both carry two
identical `// expect: E505 line N` lines, and the first even has the comment "The compiler prints
the diagnostic twice, so both are expected" — the fixture encodes the defect. Contrast
`decl_rules.c:963` and `check_wf.c:625`, which are the fixed shape.

**Fix direction.** `if (pass == 1 && in_items(hu, d)) continue;` before the aggregate branch; then
drop the duplicate `// expect:` lines from those two fixtures.

---

## SW-4 (medium) `check_prereq_cycles` sizes its DFS stack from the local requirement count, then grows the graph during the walk

**Rule.** Nothing in the spec allows a prerequisite graph to corrupt memory; Q94/Requirement 3 make
the prerequisites acyclic, which is exactly what this pass is checking.

**Code.** `decl_rules.c:684` `check_prereq_cycles` adds the unit's `DK_REQ` items and hidden
requirements to `gr` (704–709), then allocates `stack = arena_alloc(g->ar, (gr.n + 1) * sizeof
*stack)` (710) and runs `rg_dfs`. During the walk `rg_build_pre` (`decl_rules.c:607`) calls
`rg_add_pre` (586) for every prerequisite head *including one declared in another unit* — a
prelude requirement such as `Ord` — and `rg_add_pre` calls `rg_add`, which appends to `gr->v` and
bumps `gr->n`. `rg_dfs` then recurses into the new node with `depth + 1` (line 678) and writes
`stack[depth]` at `decl_rules.c:645`. The stack was sized for the count **before** the growth.

**Arithmetic.** With `L` local requirements the allocation is `(L + 1) * 4` bytes, rounded up to a
16-byte arena slot, i.e. `4 * ceil((L+1)/4)` slots; the reachable depth is `L - 1` for the local
chain plus the foreign tail. A unit with three local requirements `A where B`, `B where C`,
`C where Ord` reaches depth 5 (`A,B,C,Ord,Eq,PartialEq`) while only 4 slots were allocated (indices
0–3); `stack[4]` and `stack[5]` are written past the slot, into whatever the arena placed next
(during the walk `rg_add_pre` allocates the grown node vector and the `pre` vector, so the
overwrite lands on live data).

**Why it is silent today.** (1) the arena carves 64 KB blocks, so ASan cannot see an intra-block
overwrite — a probe of the three-requirement program above is `rc 0` with no report; (2) the
foreign tail is currently at most 2 hops (prelude `Ord → Eq → PartialEq`) and imported
requirements carry no prerequisites at all (**SW-1**), so only shallow cases are reachable. Once
SW-1 is fixed the depth grows by the imported chain length and this becomes a live corruption.

**Fix direction.** Build the whole closure first and *then* size the stack to `gr.n`, or grow the
stack with the graph (an arena-allocated vector of `gr.n + 1`, re-checked before each push).

---

## SW-5 (medium) the "every type parameter occurs in a `Copy(T)` constraint" check accepts a mention anywhere inside a `Copy(...)` argument, and the instantiation check trusts it for an abstract field

**Rule.** Q156 and `generics.md` §3: "Every type parameter must appear in a `Copy(T)` constraint of
the declaration's `where` clause (a syntactic check, error at the declaration)"; an instantiation
whose fields break the untagged-union rules is E505 naming the field. The point of the syntactic
check is that an *abstract* `T` is known `Copy`, which is what `check_wf.c:230`
(`case TY_PARAM: /* constrained Copy by the union's where */ return NULL;`) relies on.

**Code.** `decl_rules.c:285-302` `constraint_copy_has_param`: for a non-sugar constraint it returns
true when `ast_node_mentions(c->list.v[i], pname)` — i.e. when the parameter's name appears
*anywhere* in any argument of a `Copy(...)` constraint. So `Copy(ref(T))`, `Copy([]T)`,
`Copy(Option(T))`, `Copy((T, i32))` all satisfy the declaration check, although none of them makes
`T` `Copy` (`Copy([]T)` and `Copy(ref(T))` hold for every `T`).

**Repro:**

```c
union U(T: type) where Copy(ref(T)) { a: T, bits: [8]u8 }   /* declaration: accepted */
fn g(X: type, x: U(X)) -> i32 where Copy(ref(X)) { return 0; }  /* accepted, rc 0 */
fn use_n(x: U(N)) -> i32 ...             /* N a no_copy struct: E505 "field `a` ... a type that is not `Copy`" */
```

So the declaration is accepted with a `where` that constrains `ref(T)` rather than `T`, and an
abstract `U(X)` under `where Copy(ref(X))` passes well-formedness with `X` not known `Copy`. A
*concrete* misuse is still caught by the field check (`union_bad_adt`), so the unsound path runs
through SW-2 (a local annotation of `U(N)`, which is not wf-checked) or through the abstract
instance above.

**Test that hides it.** `err_e505_wf_union_inst_field.sc` uses the proper `where Copy(T)`; no
fixture writes a `Copy(...)` with a nested argument in a union's `where`.

**Fix direction.** `constraint_copy_has_param` should require `Copy`'s argument to *be* the
parameter (`c->list.v[k]->kind == NK_IDENT && name == pname`), not a mention; optionally reject a
`Copy(P)` whose argument is a compound type with its own E505.

---

## SW-6 (low) a `const` parameter typed by an alias is E505 in a requirement

**Rule.** `generics.md` §1 / Requirement 1: a `const` parameter's type is "an integer, `bool` or
`char` type". A type alias to such a type is that type (Q156's aliases are transparent).

**Code.** `decl_rules.c:428` `const_type_ok` first tries `elab_const_type` (`decl_rules.c:400`),
which has arms for `DK_STRUCT/UNION/ENUM/ALIAS/FN/CTFN/METHOD/FOREIGN_FN` but **not for
`DK_REQ` or `DK_SATISFY`**; for those it returns NULL and the check falls back to spelling the
head of the written type and comparing it with the primitive names via `prim_by_name`
(`decl_rules.c:444-454`). An alias name is not a primitive name.

**Repro:**

```c
type Sz = u64;
requirement R(const n: Sz) { fn go(a: ref([n]u8)) -> bool; }
/* observed: E505 "the type `Sz` of `const` parameter `n` is not an integer, `bool` or `char` type" */
```

Also: the spelling fallback accepts any primitive name except `f32`, `f64`, `void`, which is right
for today's `PrimKind` list (`types.h:9-15`) but is a second, weaker copy of
`type_is_int_bool_char` (`decl_rules.c:394`) — a new non-integer primitive would be accepted
silently. Add `DK_REQ`/`DK_SATISFY` to `elab_const_type` (their parameter `HirDef`s exist in
`genh_gparams`) or resolve the written path and re-test the resolved type.

---

## SW-7 (low) a requirement's `const` parameter can never be supplied, and `sat_subst` would drop it if it could

**Rule.** Requirement 1 lets a requirement have `const n: T` parameters (and `decl_rules.c:457`
`check_generic_params` accepts them); Requirement 11 requires a satisfaction to give the
argument tuple and to substitute it into the operation signatures.

**Code.** `check_sat.c:178-195` `sat_subst` binds only `GP_TYPE` parameters and explains that a
value/const argument "is not representable in `Sat.args`: collect_sat elaborates every argument as
a type (`collect_ast_type`), so a constant or lifetime argument is reported there (E308) and never
reaches this pass". That is not what happens: the grammar's `satisfy` takes a `type_list`
(`spec/grammar.md:163`), so `satisfy Arr(3, i32)` is refused in the parser (`E114 expected a type,
found 3`), and when the node *is* a type node that fails to elaborate, `collect_sat.c:166` stores
`ty_err`, which *does* reach the pass — where `check_arity` counts it as an argument and the
`GP_CONST` slot is skipped by `sat_subst` with no diagnostic. The two ends disagree about whether
the argument exists.

**Repro:** `requirement Arr(const n: u64, T: type) { fn get(a: ref([n]T)) -> T; }` then
`satisfy Arr(3, i32) { … }` → `E114 expected a type, found 3`.

This is a spec/grammar question as much as code (how a const argument is written in a `satisfy` is
not stated in `grammar.md` or `generics.md` §2); it should go to `compiler/docs/spec-issues.md`
rather than be patched here. Until then a requirement with a `const` parameter is unsatisfiable.

---

## SW-8 (low) a binding's right-hand side is resolved in the unit scope, not the satisfaction's scope

**Rule.** `rules.md` B.5: a `const` line names a function; name resolution follows the ordinary
scoping of the declaration it is written in.

**Code.** `collect_sat.c:157` creates the satisfaction's scope `sc` (with its parameters and their
synthetic `HirDef`s declared into it by `collect_ast_generics`), and elaborates the arguments and
`where` in it. But the binding right-hand side is resolved in the **unit** scope:
`binds[nb].fn = resolve_bound(s, hu->scope, m->b);` (`collect_sat.c:214`, helper at 69–87). A
satisfaction parameter named like a unit-level item is invisible there (the outer item wins), and
a right-hand side relying on anything the satisfaction introduces is resolved against the wrong
environment. For today's syntax (a bare or qualified function name) the outcomes coincide; it is
recorded because the asymmetry is invisible in the code shape.

---

## SW-9 (low) two smaller mismatches worth recording

1. **`Copy` is answered without looking at the `Drop` table** (EB-6 / ISS-671 #3 still open).
   `compile` still has no writer of `ADF_HAS_DROP` (`grep ADF_HAS_DROP src/` → `traits.c:80,155,229`
   and `types.h:73` only). Probe: `struct N { v: i32 }`, `fn d(self: mut(N)) {}`,
   `satisfy Drop(N) { const drop = d; }`, then `struct Cell(T: type) where Copy(T) { v: T }`,
   `struct Bad { c: Cell(N) }` → **rc 0**, although Q77 excludes a `Drop` type from `Copy`. The
   satisfaction is *checked* (it is in the table) but `check_wf` never asks it.
2. **A `where` constraint whose head is not a requirement is silently dropped on a `fn`, a
   `requirement` and a `satisfy`; only the type declarations report it.** `collect_ast_where`
   skips such a constraint on purpose (`collect_gen.c:308-309`, "B12's declaration rules report
   this"), and `decl_rules.c:196` `check_type_where` does — but `decl_rules_item`
   (`decl_rules.c:920-947`) calls it only for `DK_STRUCT`/`DK_ENUM`/`DK_UNION`. Probes with
   `struct S { x: i32 }` as the constraint's head: `fn f(T: type, a: T) -> bool where S(T)` and
   `requirement R(T: type) where S(T)` both type-check with rc 0 and no diagnostic, and a
   `satisfy(T: type) R(T) where S(T)` reports only its E508. The function's environment then
   simply lacks the constraint, so the body's only feedback is a misleading E512.

---

## Checked and found conforming

Each was read against the spec text, not the comment.

- **Collect is idempotent per declaration and survives its own recursion.** `collect_req.c:437`
  registers the `ReqId` *before* `collect_ast_where` resolves the prerequisites, so a chain naming
  this requirement again terminates (the cycle is B12's to report); and the `Req *` taken from
  `req_get` at 438 stays valid across that recursion because `req_add` allocates each `Req`
  separately and only the pointer vector is regrown (`reqs_reg.c:112-132`). `collect_sat.c:153`
  and `collect_gen.c:310` rely on `req_by_decl` short-circuiting; verified.
- **Rekeying is a rebuild, never a mutation.** `collect_rekey` (`collect_gen.c:100-163`) handles
  every `TyKind` M3's elaborator can produce, including `TY_DYN`, `TY_VEC`, `TY_MASK`, the const
  arguments of `TY_ADT`, and both `TY_ARRAY` length and `TY_VEC` length through `rekey_cterm`; it
  returns the input pointer when `pk` is empty or nothing matched, and it is idempotent (the
  second pass matches no `CollectPK.def`). Its documented limitation — composite `CONST_NEUTRAL`
  normal forms are not rekeyed (`collect.h:20-23`, ISS-671 #6) — is real and still open;
  `rekey_cterm` only rewrites `CONST_PARAM` leaves (`collect_gen.c:79-84`).
- **AST authority for source items, HIR for imported ones** is honoured consistently and the
  asymmetry is documented where the next reader needs it (`gen_hir.h:28-39`, `collect_gen.c:15-23`,
  `collect_req.c:50-53`, `collect_sat.c:13-17`): for the unit being compiled M2 fills only
  `as.sat.gen/req/args` and `as.law.prop/mode` (`hir_build_item.c:292-355`), and all three
  `collect_*` read the AST for `requirement`/`satisfy`/`type` alias (`collect_req.c:404`,
  `collect_sat.c:132`, `collect_gen.c:602`). The consequence for imported declarations is SW-1.
- **Hidden items are covered exactly once.** `gen_collect_unit` iterates `items` only and notes
  why (`collect_gen.c:674-677`): a private declaration is in `items` too (`resolve_unit.c:129-135`),
  so `gen_of` has an answer for it. `decl_rules_unit` (`decl_rules.c:960-964`) and
  `check_methods_for` (`decl_rules.c:884,901`) de-duplicate against `items` and so does the
  function arm of `check_wf_unit` (`check_wf.c:625`) — the aggregate arm is SW-3.
- **Every item kind that carries generics gets a `Generics` record**, and for a method it is
  `nhead` type-head parameters followed by the method's own `T: type` / `const` / lifetime
  parameters (`collect_gen.c:545-600`), which is the layout `fn_pk` (`check_sat.c:264-307`) and
  `op_lookup.c:300-320` reproduce. `collect_outlives` (`collect_gen.c:211`) indexes into the same
  array. `ok_methods_generic_type.sc` and `ok_sat_generic_bound_by_position.sc` pin the layout.
- **`collect_ast_where` (`collect_gen.c:292-327`) skips what it cannot resolve and leaves the
  diagnosis to resolve/B12** — and E200 *is* emitted for a generic `satisfy`, a generic alias and a
  `where` whose head is unknown (probes: `satisfy(T: type) Nope(T)`, `type A(T) = Nope(T)`,
  `struct S(T) where Nope(T)`, `requirement R(T) where Nope(T)` all report E200 at the right
  column), which closes ISS-671 item 1 as far as those probes can see.
- **Requirement 2, declaration rules** (`decl_rules.c`): a lifetime-outlives constraint on a
  `struct`/`union`/`enum` is E505 at the constraint naming the kind (211–226); a constraint whose
  head is not a requirement is E505 (227–241, 245–264); a union takes no lifetime parameter and
  every type parameter must occur in a `Copy(...)` constraint (304–355, SW-5 for the looseness);
  a non-generic (or const-only) union's fields are checked at the declaration (356–388) and a
  generic union's per instantiation in `check_wf.c:370-406` (E505 naming the field, with the
  substituted field type spelled); a requirement parameter must be a type or a `const` parameter
  (457–490); the prerequisite graph is a three-colour DFS reporting the cycle with the path
  (`decl_rules.c:640-682`, `err_e505_cycle.sc`), and it covers requirements declared in both
  `items` and `hidden`. `err_e321_deref_self_method.sc` pins a single E321 for a private method
  (ISS-675 #3) — the dedup is at `decl_rules.c:866-908`.
- **Satisfaction parameters must occur in the argument list** (`decl_rules.c:719-752`, B.5, E508),
  using `ast_visit` over the argument nodes, so a nested occurrence (`Option(T)`) counts — which
  is what B.5's "occur in the argument list" means.
- **Requirement 14 / Q156 implied bounds are narrow and the code makes them opt-in**:
  `check_wf.c:589` `check_sig_decl` uses `gen_body_env`, so a method of `S` gets `S`'s implied
  bounds in its signature while a free function does not; `check_wf.c:590` is the only path a
  signature takes; `check_sat.c:165` `sat_env` adds the implied bound of the first argument's
  application to the satisfaction's environment and to nothing else; `ok_wf_own_method_implied.sc`
  and `ok_wf_satisfaction_first_arg_implied.sc` pin both halves, and
  `err_e505_wf_own_method_ok_other_fn_err.sc` the "nowhere else".
- **Requirement 15's message shape** matches Q156: the E505 for an abstract argument names the
  declaration's `where` and carries the "restate the constraint" note, the one for a concrete
  argument goes through `diag_unsat` with the `where` as the reason (`check_wf.c:314-324,
  343-361`; `err_e505_wf_propagate_holder.sc`, `err_e505_wf_abstract_missing.sc`).
- **Requirement 11, satisfaction checks** (`check_sat.c`):
  - arity, one E300 per mismatch (`check_arity`, 199–215), and a bad arity suppresses the
    prerequisite and signature checks that would be meaningless (630–634, 687);
  - prerequisites resolved with `req_resolve(..., RM_STRICT)` after substituting the satisfaction's
    arguments and reported at the satisfaction with `diag_unsat` (219–255) — the H.4/H.7 "name
    the requirement, the arguments and the failing clause" path, not the flattened `SatResult`
    (EB-3's warning is heeded);
  - bindings: unknown name E508, duplicate binding E508, each unbound operation E508 (636–684),
    with the operation named through `member_name` (134–157) since `SatBind` carries no name;
  - bound function kind (a non-function is E300 with the B.5 note, 499–509), a generic bound
    function unified against the operation signature with the operation's parameters rigid
    (`sig_bind_generic`, 517, and `err_e300_bound_fn_generic_mismatch.sc`,
    `ok_sat_generic_bound_by_position.sc`), then `ty_apply` and a `Type.shape` comparison with no
    subsumption (533–550, `ok_sat_regions_erased.sc`), and the pair recorded (551–563) and
    readable through `sat_pairs` (856–871) for M5's Q154 half;
  - the bound function's own `where` implied by the satisfaction's environment plus the
    operation's own `where`, E505 at the `const` line (349–397; Q175, decision 15);
  - law lines: one per requirement law, missing/second/unknown each E508 (707–754); contract
    lines: `requires by`/`ensures by` only where a clause exists, with the "more than one
    operation carries it" note distinguished from "none" through `count_contract_ops` (321–343,
    756–775); `unsafe satisfy` only for `Send`/`Sync` (778–791);
  - the bound body checked once, in its own environment, only for generic bound functions
    (`check_bound_body`, 443–478; the non-generic body was M3's) and idempotently through
    `tc_check_fn_body`'s state guard.
- **Requirement 31 order.** `sat_check_unit` walks the satisfaction table by id and filters on
  `s->unit == u` (828–854); `wf_check_unit` walks `items` then `hidden`; `decl_rules_unit` the
  same — all insertion-order walks, no hash iteration.

---

## The M4/M3 `TY_PARAM` keying bridge — where it still is, after ISS-674

The two keyings are: M4 `(owner declaration, index in Generics.params)` for every kind
(`env.c`, `ty_apply`, `reqs_reg.c`), and M3 `(parameter HirDef, index among its kind)` for anything
M3's `ty_elab` produced (fields, signatures, body types). The bridge is a known debt and is
localised in five places at this commit:

1. **`collect_rekey`** (`collect_gen.c:100`, declared `collect.h:52`) — M3 → M4 at collection time,
   on every elaborated AST type (`collect_ast_type` 190, `collect_hir_where` 356, `collect_ast_generics`
   283, `collect_req.c:99,149,341`, `collect_sat` via `collect_ast_type`). Its one hole is composite
   `CONST_NEUTRAL` (ISS-671 #6).
2. **`check_wf.c:71-128` `subst_app` binds *both* keys** for every parameter (`subst_bind` with
   `gen->owner` at 125 and with the `HirDef` at 127), "so that a predicate built in either form
   substitutes". That is a bridging hack, and it is why a substituted predicate argument is
   M3-keyed even though the `where` predicate was collected M4-keyed.
3. **`check_wf.c:134-160` `normalize_arg`** converts the substituted argument back to M4 keying
   through M3's index-keyed `ty_subst` and re-asks `env_has` only if something changed (330–342).
   This is the second half of the hack: `env_has` and the environment facts are M4-keyed.
4. **`op_lookup.c:718+` `body_keyed`/`body_param_def`** — ISS-674's fix (commit `67aaf56`, "rekey
   requirement operation results into the body's parameter keying"): an operation result is
   rebuilt M4-keyed from the fact's arguments, then rewritten back into M3's keying so the result
   coerces with M3's signature types. Its own comment records the remaining hole: for a
   satisfaction's synthesized parameters there is no `HirDef` to map back to, so a bound function's
   body inside a generic satisfaction keeps M4 keying (`op_lookup.c:308-316`). The same paragraph
   is `check_body.c:37-43`, which names both `normalize_arg` and the B09 hook as the normalisers.
5. **`check_sat.c:264-307` `fn_pk` + `collect_rekey`** (line 514): the bound function's signature
   is brought to M4 keying before `sig_bind_generic` and the `shape` comparison, so that comparison
   is between two M4-keyed signatures.

Nothing here is a defect on its own, but every one of the five is a place a fourth keying — for
example a satisfaction parameter without a `HirDef` — will break silently, and the `body_keyed`
hole (4) is the one that already exists. Collapsing M3's elaborator onto `(owner, index)` would
delete 1–5 together.

---

## Carries and their state at `94d2610`

### ISS-671 (collect-batch carries)

| item | state |
|---|---|
| 1 generic `satisfy`/alias E200 | **emitted** by resolve for the probes in the conforming list above; no M4-side diagnostic needed for those shapes |
| 2 generic body skip | **closed** — `check_body.c`/`gen_check_bodies` checks generic bodies once in their `Env`; fixtures `ok_smoke_generic_fn.sc` and the whole `ok_*` generic set exercise it |
| 3 `ADF_HAS_DROP` has no writer | **still open** — grep of `src/` finds only readers (`traits.c`); EB-6 reproduces (SW-9.1) |
| 4 `gen_free` | **present**: `reqs_reg.c:304-316` (forgets the host, frees `bydecl`/`gens`, calls `sattab_free` and `insts_free`), wired from `gen_stage.c:124-129` |
| 5 imported `ReqOp` signatures | **still open and larger than stated** — SW-1: params, ops, prereqs and every `where` are all lost |
| 6 composite `CONST_NEUTRAL` not rekeyed | **still open** — `collect.h:20-23`; `rekey_cterm` only rewrites `CONST_PARAM` |

### ISS-650 (M4a carries), re-verified where they touch these files

- **CD-1** (dispatch short-circuits a tuple that merely mentions a parameter): **fixed** —
  candidates are matched first, `any_param` + `env_has` is now the last resort after "no candidate"
  (`dispatch.c:277-286`) and `param_leaf` handles a leaf whose every argument is a bare parameter
  (235–240).
- **CD-2** (`Deref`/`DerefMut` not `RQ_UNIT_ONLY`): **fixed** — `reqs_reg.c:43-49`.
- **CD-3** (`CONST_NEUTRAL` vs closed): **fixed** for the soft/overlap path — `tyops_unify.c:209-215`
  ("could be equal") sets `neutral_seen` and returns true.
- **CD-4** (`RES_CYCLE` flattened to `SAT_NOMATCH` in the host): **still open** —
  `sat_host.c:100-101`. `RM_QUERY` folds only `WHERE_FAILED`/`NONE` (`dispatch.c:182-189`), so a
  cycle in an `Iterator` query still reaches M3 as "not satisfied".
- **CD-5** (E507 prints an empty type name for a wrapped first argument): **still open** — probe
  `satisfy Drop(ref(Vec(i32)))` prints
  ```a satisfaction of Drop(ref(_, Vec(i32))) may only be written in the unit that declares ``, with the declared type itself as the first argument```
  (`diag_req.c:229-233` still takes the name from `s->args[0]->decl`).
- **CD-6** (three depth limits): **still open** — `DISPATCH_MAX_DEPTH 32` (`dispatch.c:36`),
  `closure_walk` `depth > 16` (`reqs_reg.c:252`), `IMPROVE_MAX_DEPTH 8` (`improve.c:26`).
- **CD-7** (two matching candidates silently resolved to the first): **still open** —
  `dispatch.c:208-274` still keeps `hits == 0`'s candidate and only counts `hits`.
- **EB-1** (`host_op` NULL deref): **fixed** — `sat_host.c:118-121`.
- **EB-5** (`closure_walk` binds every prerequisite parameter as `TA_TYPE`): **still open** —
  `reqs_reg.c:255-260`.
- **EB-6** (`Copy`/needs-drop independent of the `Drop` table): **still open** — same as ISS-671 #3.

---

## Found but not fixed

Recorded rather than fixed, as this is a review document:

| id | severity | summary |
|---|---|---|
| SW-1 | high | requirement parameters/ops/prereqs and every `where` lost across a unit boundary; imported generic fn not callable |
| SW-2 | medium-high | Requirement 15 sites for locals, casts, generic arguments, trait-object payloads unchecked (`wf_note` has no caller) |
| SW-3 | medium | private aggregate fields checked twice in `wf_check_unit`; two fixtures encode the duplicate |
| SW-4 | medium | `check_prereq_cycles` stack sized before the graph grows — out-of-bounds write, latent today |
| SW-5 | medium | union `Copy(T)` syntactic rule accepts a mention anywhere inside a `Copy(...)` argument; abstract instantiation accepted |
| SW-6 | low | alias as a `const` parameter's type is E505 in a requirement (`elab_const_type` lacks `DK_REQ`/`DK_SATISFY`) |
| SW-7 | low | a requirement `const` parameter can never be supplied (grammar) and `sat_subst` would silently drop it |
| SW-8 | low | binding RHS resolved in the unit scope rather than the satisfaction's scope |
| SW-9 | low | `Copy` ignores the `Drop` table (EB-6); `check_type_where` does not diagnose a non-parameter subject |

No code was changed. SW-3 is a two-line fix but its two fixtures would have to change in the same
commit, so it is left to a code task rather than a review.

---

## Test coverage gaps in the B19–B29, B33, B34 fixtures

- No fixture declares a `requirement`, or a `where` clause, in a `lib.sc` and *uses* it in another
  unit (SW-1). The three directory tests with a requirement in `lib.sc` only assert E507.
- No `err_e505_wf_*` puts the ill-formed type in a local, a cast, or a generic argument (SW-2).
- `err_e505_wf_alias_wf.sc` is skipped `// skip: M4c`, but the path it tests works today: running
  its source at this commit gives exactly one `E505` at line 12 (`CellOf(String)` in `f`'s
  parameter). Its `// expect: E505 line 1` is a placeholder, so un-skipping it is a two-line change
  (fix the expect line, drop the skip). The other skip, `err_e505_wf_dyn_payload_wf.sc`, genuinely
  needs M4c (`dyn_ref` is an unresolved name today → E200).
- No fixture has a generic `union` whose `where` constrains a compound type (SW-5), nor a `const`
  parameter typed by an alias (SW-6), nor a requirement with a `const` parameter at all (SW-7).
- No fixture has a private `struct`/`enum`/`union` with an ill-formed field that asserts the error
  is reported *once* (SW-3 would fail such a fixture).
- `sat_pairs` (M5's Q154 half) has no test asserting the recorded pairs' content; only that the
  fixtures with region-erased signatures are accepted.
