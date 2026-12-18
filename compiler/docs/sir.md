# SIR (SafeC intermediate representation)

Status: specification (milestone M5)
Owner: M5 (SIR and the borrow checker)

SIR sits between the typed core/HIR of M2-M4 and the C emitter of M6. It is
the form the borrow checker and the unsafe-boundary check run on, the form
`--dump-sir`, `--explain-drops` and `--dump-facts` report, and the form M6
emits (with drops already elaborated, invariants I1-I7 below).

Normative sources for what SIR has to preserve:

- `spec/borrow-checker.md` §10 (ownership, moves, borrows, lifetimes, the
  checker's rules).
- `spec/memory.md` §1, §2a, §2b (owners, borrows, GC, arenas).
- `spec/language.md` §4.2, §6.4, §6.7, §7.1, §7.2, §7.5, §7.6, §8.2,
  §8.4-§8.9, §9.3, §9.5, §9.8, §10-§12, §14.4, §15.2, and Annex A.
- `spec/control-flow.md` §1-§3 (scopes, exits, loops, `defer`).
- `spec/concurrency.md` §3 (scopes, tasks, Send/Sync).
- `spec/rules.md` §C.3a, §D.1, §D.3 (facts for M7, core obligations).
- `spec/generics.md` §2, §5 (generic bodies, trait objects, dyn outlives).

This file is the definition of the SIR node set, its invariants, the
ownership dataflow and drop elaboration, region inference, the diagnostic
classification, and the dump formats. The region-inference section below
defines the canonical slots, region variables, liveness and outlives
constraints, solver, loan flow and first-cause diagnostics.

## Position in the pipeline

```
typed HIR (M2-M4) --sir_build_fn--> SirBody (raw: unconditional drops)
   verify
   diverge_run   reachability, unreachable_code lint, E019
   moves_run     ownership dataflow, E002/E012              -> OwnInfo
   elab_run      static drops at joins; delete no-op drops; renumber points
   verify
   regions_run   region vars, liveness, constraints, solve, loan scope
   conflict_run  access vs loans, escape/universal checks, E001/E003/E010/E014/E017
   unsafe_run    E400 E401 E407
   sendsync_run  E304 (IN_TASK_START captures and task result)
   gcroots_run   E012 E013 E320
   registered    passes added with check_register_pass (none in M5)
   facts_build   BodyFacts for M7
   (dump_sir / explain_drops / facts_dump)
```

After all bodies of a unit are checked, `unit_checks` runs the unit-level
obligations: every non-foreign top-level `const` must have a `Sync` type
(E304), and every satisfaction's bound function is compared with the
elided requirement-operation signature (E300, Q154) through M4's
`sat_pairs`.

The driver's `borrowck` Stage row runs after M4's `generics` row, so the
requirement tables, generics context and Send/Sync hook are installed. One
function body is one `check_fn` call. Closure bodies are children of their
parent body and are checked recursively, with the parent's loans visible
through the upvar types. Ownership errors do not stop the borrow pass (a
single body can report E001 and E002 together); build errors do. Duplicate
E002 diagnostics for one `(local, move site)` pair are suppressed.

`check_unit` fills a `SirUnit` (top-level bodies plus their `BodyFacts`)
and then runs `unit_checks`.
`DK_TEST` bodies are built and checked only when `HirUnit.test_mode` is set.
`sir_build_body` lowers one body without the borrow passes (build, verify,
`moves_run`, `elab_run`; diagnostics suppressed) for imported generic bodies
that M6 instantiates.

SIR is a CFG of basic blocks over places and operands, with explicit storage,
drop, `defer`, loan and trap/divergence semantics. SIR is generic: types are
M3 `Type *` values seen through `TyView`; regions do not appear in SIR but in
the checker's side tables (`src/check/region.h`). There are no fixed
per-function limits (unlike the prototype's 64 symbols per function).

## Types and locals

SIR sees types only through the `TyView` vtable (`src/sir/tyview.h`), so the
type layer and the checker are separated; only `tyview_real.c` reads M3/M4
headers. `SirTy` is an opaque type handle. The `TyView` answers kind
(`SirTyKind`; `STK_HELD` is `Held(a, T)`, handled as `mut(a, T)` for slots,
variance and loans), argument/field/variant counts and types, `Copy`,
`needs_drop`, direct `Drop` satisfaction, `gc_carrying`, `interior_mut`,
requirement satisfaction (`SirReq`), canonical region slots (`slots`),
drop-live slots (`drop_slots`) and printing.

Every body has a vector of locals `_0 .. _n-1`:

- `_0` is the return slot. A `return` assigns `_0` and then terminates with
  `TM_RETURN`; there is no return operand on the terminator.
- `_1 .. _nargs` are the arguments, in declaration order.
- The rest are named bindings and compiler temporaries. A temporary is a
  non-place owner that is borrowed (receiver adjustment, comparison operand,
  range-index delegation, explicit `&e`/`^e`), or a value materialised where
  an operand is needed. Temporaries belong to a temp scope: the condition for
  `if`/`while` (dropped before the block runs), the whole statement for a
  `match` scrutinee or `for` iterable, otherwise the enclosing statement.
  There is no `let` extension; a borrow of a temporary that outlives its
  scope is E010 with a note suggesting a binding (Q140).

Each local declaration carries its type, name, source position, binding HIR
id, scope kind, and flags computed once by `sir_classify_locals`:

| flag | meaning |
|---|---|
| `LF_ARG` | parameter local (`_1 .. _nargs`) |
| `LF_RET` | return slot `_0` |
| `LF_VAR` | mutable binding (`var`) |
| `LF_TEMP` | compiler temporary |
| `LF_OWNER` | owned value whose ownership is tracked and dropped |
| `LF_NEEDS_DROP` | type needs a drop in the current view (abstract `T` assumes it unless `Copy`) |
| `LF_COPY` | type is `Copy` (Q77 list, `pragma(no_copy)`, where-env) |
| `LF_EXCL_VIEW` | exclusive view (`mut`, `slice_mut`, `dyn_mut`) |
| `LF_GC_CARRYING` | type contains a GC reference (`ADF_GC_CARRYING`) |
| `LF_UPVAR` | closure upvar, typed by its capture mode |

Globals referenced by `PB_GLOBAL` places live in `SirBody.globals`:
`SirGlobal { decl, name, type, is_var, pos }`. A `var` global is never in the
loan table; a top-level `const` has lifetime `static`.

## Places

A place is a rooted path (`SirPlace`):

```
base    PB_LOCAL _<i> | PB_GLOBAL g<k>
proj*   PJ_FIELD idx
        PJ_INDEX idx (key == SIR_NONE for a run-time index, collapsed to [*])
        PJ_DEREF
        PJ_DOWNCAST idx (variant)
```

- `PJ_FIELD` covers struct fields and tuple elements (index order; the SIR
  field index is the M3 field index).
- `PJ_INDEX` carries the index local in `key`; a runtime index collapses to
  `[*]` in overlap checks so that any two dynamic indices may alias.
- `PJ_DEREF` is an explicit dereference projection (`*r`, `*p`, `*g`).
- `PJ_DOWNCAST` narrows an enum place to variant `idx`.

Two places **overlap** iff one is a prefix of the other after runtime indices
are collapsed to `[*]`. Consequently `s.a` and `s.b` are disjoint, as are
`a[*].x` and `a[*].y`; `a[0]` and `a[i]` overlap; `s` and `s.a` overlap.
`place_through_deref` reports the first deref projection and whether the
dereferenced root is a non-owner pointer (used for loan kills). The helpers
`place_overlaps`, `sir_place_root`, `sir_place_local`, `sir_place_proj`
implement these rules (`src/sir/place.c`).

Writes and `self: mut` calls through a `ref`/`dyn_ref` place are E003.
`const` on an `own(T)` binding is deep: `^p`, `p.f = v` and `self: mut(T)`
calls through a `const own` are rejected (E003). Packed-struct field borrows,
`^g` on `gc(T)` and writes to `const` places have the provisional codes in
the diagnostic table.

## Operands

An operand (`SirOperand`) is one of:

- `SO_COPY place` — copy the value out of a place (requires `Copy`).
- `SO_MOVE place` — move the value out of a place (only whole owners move;
  see ownership below).
- `SO_CONST k` — a constant, with its type.

Two operand flags exist:

- `SOF_DESTRUCT` — a part move inside a consuming by-value destructure, the
  only place where a field/element part may be moved (see `CONSUME`).
- `SOF_REBORROW` — an implicit reborrow of an exclusive view passed directly
  as a call argument (Q77).

## Rvalues

Rvalues (`SirRvalue`) are the right-hand sides of `ST_ASSIGN`:

| kind | fields | meaning |
|---|---|---|
| `RV_USE` | `ops[0]` | copy/move/constant of an operand |
| `RV_REF` | `sub` = `SB_SHARED`/`SB_MUT`/`SB_MUT_2PHASE`, `place`, `loan` | form a borrow loan on `place` (`&p`, `^p`, two-phase `^p`) |
| `RV_UNARY` | `sub` = operator id, `ops[0]` | unary operator |
| `RV_BINARY` | `sub` = operator id, `ops[0]`, `ops[1]` | binary operator |
| `RV_CAST` | `sub` = `SCK_NUMERIC`/`SCK_BORROW_TO_RAW`/`SCK_RAW_TO_BORROW`/`SCK_DYN`/`SCK_OTHER`, `ops[0]` | conversion; borrow-to-raw is an exposure event for M7 |
| `RV_AGG` | `sub` = `SAG_STRUCT`/`SAG_TUPLE`/`SAG_ARRAY`/`SAG_VARIANT`, `n`, `ops` | aggregate literal; `SAG_VARIANT` includes the discriminant in the first operand slot as the builder defines |
| `RV_BOX` | `traced`, `ops[0]` | allocation (`box`/`box_zeroed`); `traced` is 1 for a GC-carrying pointee (I3) |
| `RV_LEN` | `place` | slice/array/str length |
| `RV_DISCR` | `place` | discriminant read of an enum place |
| `RV_CLOSURE` | `closure`, `ops` | construct a closure value: operands are the capture temps (borrow captures are `REF` temps formed before it) and by-value captures, all moved; `closure` indexes `SirBody.closures` |

Borrows and loans: `&p` is `SB_SHARED`, `^p` is `SB_MUT` (active at once), and
the two-phase forms (receiver adjustment `^c`, the `^x` of the `get_mut`/
`set` desugaring, and the implicit reborrow of an exclusive view argument,
Q77) are `SB_MUT_2PHASE`: reserved where formed, checked as shared until
activated at the call terminator that lists the loan in `activate[]`. A
written `^x` is active at once. `BO_RECV`, `BO_INDEX`, `BO_ARG_REBORROW` and
`BO_DEREF_CALL` origins map to the loan flavors below; `HK_REQCALL` with
`RQ_USER_WRITTEN` is a written call and forms no two-phase loan.

Loan flavors (`SirLoanInfo.flavor`): `LV_USER`, `LV_RECV`, `LV_INDEX`,
`LV_ARG_REBORROW`, `LV_DEREF_CALL`, `LV_CAPTURE`, `LV_TASK_CAPTURE`,
`LV_GUARD`, `LV_TEMP_BORROW`. Each loan has its place, `two_phase`, origin
site, and `reserve`/`activate` points computed after the final numbering.
`&g`/`^g` on a type satisfying `Deref`/`DerefMut` are lowered as calls of
`deref`/`deref_mut` with the loan on `g` carried by the result lifetime; the
source cannot be moved, dropped or reassigned while a derived borrow lives
(Q155).

Evaluation order follows `spec/language.md` §7.5/Q81:

- callee, receiver and its adjustment, arguments left to right, then the
  call;
- `p = e`: subexpressions of `p`, then `e`, then any place-forming call
  (`get_mut`/`set`/`deref_mut`), then the store;
- compound assignment evaluates the place once;
- non-place values go into a temp registered in the current temp scope.

## Points and numbering

`SirPt` is a `uint32_t` point id. Each basic block is a sequence of
statements followed by exactly one terminator. `sir_number` assigns each
statement and each terminator a `SirPt` consecutively, block by block, and
records the block's `first` point and the body's `npoints`. Elaboration
renumbers with `sir_number` after it edits the CFG, so every later pass and
M7 see the final numbering. Point ids are never reused or sparse in the
final body.

- A statement's point is the point **before** it executes for state queries.
- A terminator's point is the point at the end of its block.
- Regions and loan sets are bitsets over points plus universal end markers.
- `SIR_NONE` (`0xFFFFFFFFu`) marks an absent id, target, point, local or
  loan.

`BodyFacts` stores state and loan bitsets at block entries and replays them
to a point on query; the dump prints the final point ids.

## Statements

Every statement has a `SirStmtKind`, an origin (`SirOrigin`) and an
`unsafe` flag (`SF_UNSAFE`). The statement kind set is **closed**: later
milestones add intrinsic rows (`intrin.def`), not statement kinds.

| kind | payload | meaning |
|---|---|---|
| `ST_ASSIGN` | `dst`, `rv` | `dst = rv`; assignment to a whole owner reinitialises it |
| `ST_STORAGE_LIVE` | `place` | storage becomes live for a local/place |
| `ST_STORAGE_DEAD` | `place` | storage ends; a loan live at the `StorageDead` of its source is E017 |
| `ST_DROP` | `place`, `dk` | drop of a whole place, with drop kind `dk` |
| `ST_FREE` | `place` | explicit `free(p)` of an `own` place |
| `ST_CONSUME` | `place` | end of a by-value destructure: the scrutinee is consumed (moved) |
| `ST_DEFER_ARM` | `id` | marker that a `defer` body was registered at its source site |
| `ST_UNSAFE_BEGIN` / `ST_UNSAFE_END` | — | enter/leave an `unsafe` block |

An origin (`SirOrigin`) carries `{ pos, hir, hexpr, defer, edge }`: the
source position, the M1 `NodeId` of the HIR node's `ast`, the `HirExpr *`
itself (synthetic M3 nodes share a `NodeId`, so `hexpr` is kept), the defer
copy id (`SIR_NONE` outside a copied `defer` body), and the exit-edge kind
for a statement inserted on an edge. Every statement and terminator also
carries the `SF_UNSAFE` bit in its flags, set inside `unsafe { ... }`; the
builder also emits
`ST_UNSAFE_BEGIN`/`ST_UNSAFE_END` markers, and the checker treats the marker
range as unsafe as well (so hand-built SIR and builder SIR behave alike).

Overwriting assignment (Q43): for a needs-drop destination, the old value is
dropped after the new one is evaluated and before the store. The builder
emits `ST_DROP DROP_OVERWRITE` then `ST_ASSIGN`; elaboration deletes the drop
if the root is not `Owned` there. Compound assignment evaluates the place
once and does not drop the old value before reading it.

Exit sequences (`break`, `continue`, labelled forms, `return`, `?`, `goto`
and fall-through) leave every scope they cross, innermost first:

1. `pre_exit` calls registered with `bld_scope_pre_exit` (M9 scope barrier),
   in registration order;
2. `defer` bodies in reverse `defer`-registration order, each a fresh copy
   lowered on that edge with its own copy id;
3. local drops in reverse declaration order (owners and temporaries
   interleaved LIFO);
4. `ST_STORAGE_DEAD` for the left locals.

`unsafe` blocks still drop their owner locals. A `defer` creates no loan and
moves nothing at its statement. `defer (e)` runs behind a run-time tag test
of the returned value on each `return` edge and binds `e` as a shared borrow
of the error. Errors inside a defer copy are reported once, at the `defer`,
naming the exit edge (Q79). Globals are never dropped at exit.

## Terminators

Every block ends with exactly one terminator (`SirTerm`); terminator kinds
are **closed**:

| kind | payload | meaning |
|---|---|---|
| `TM_GOTO` | `go` | unconditional edge |
| `TM_SWITCH` | `discr`, `cases[]`, `otherwise`, `origin_kind`, `cond`, `cond_whole`, `loop` | conditional/multi-way branch |
| `TM_CALL` | `callee`, `args`, `dest`, `target`, `activate[]` | call; `target` is `SIR_NONE` for a diverging call; `activate[]` lists the two-phase loans activated at the call |
| `TM_RETURN` | — | return from the function; the value is in `_0` |
| `TM_TRAP` | `trap_kind`, `msg` | explicit `trap`/`unreachable`/run-time trap; no successors, no drops |

`TM_SWITCH` details:

- `origin_kind` is the source construct (`SW_IF`, `SW_WHILE`, `SW_CFOR`,
  `SW_MATCH`, `SW_FOR_ITER`, `SW_DEFER_ERR`, `SW_OTHER`).
- `cond` is the HIR id of the tested sub-condition; `cond_whole` is the HIR
  id of the whole written condition, so lowering `a && b` into two `SWITCH`es
  leaves both naming `a && b` for M7.
- `loop` identifies the source loop for condition provenance.
- A literal `while true` without a targeting `break` has no exit edge. A
  literal `false` edge is omitted.
- A `SWITCH` has one point (its terminator point).
- `pending` condition temps are dropped before the branch runs.

`TM_CALL` details:

- `callee.kind` is `CL_FN` (direct), `CL_INDIRECT` (function value in
  `fnval`), or `CL_INTRINSIC` (an `IntrinId` from `intrin.def`).
- A callee marked `diverges`, or a call of `trap`, `unreachable` or
  `longjmp`, gets target `SIR_NONE` and no drop points (Q133, Q149).
- An `unsafe`/foreign callee outside `unsafe` is E400.
- `activate[]` holds the `SirLoan` ids of two-phase loans activated at this
  call; before this point they are treated as shared, at this terminator
  they are checked as exclusive against all other in-scope loans.

Implicit run-time checks (bounds, overflow, division, shift, conversion,
run-time `requires`) are not SIR edges: a trap has no successor and no drop
points, so omitting them changes no ownership or loan fact; M6 emits them
from the rvalue kinds.

A `diverges` function whose body has a reachable exit node or a `return` is
E019 and names one path to the exit. Unreachable code is the lint
`unreachable_code` (a warning; language §8.2).

## Intrinsics

An intrinsic call is a `TM_CALL` with `CL_INTRINSIC` and an `IntrinId` from
`src/sir/intrin.def` (X-macro `IN(name, id, flags)`). `intrin.def` is the
single table; `intrin_flags`, `intrin_name` and `intrin_by_name` expose it.
SIR has no extension kinds (`SIR_EXT_BASE` does not exist): later milestones
add rows here, not in the node set.

Flags (`IntrinFlag`):

| flag | meaning to every pass |
|---|---|
| `IF_DIVERGES` | call has target `SIR_NONE`, no successors, no drops (`trap`, `unreachable`, `longjmp`) |
| `IF_UNSAFE` | operation requires an `unsafe` region; E400 outside one |
| `IF_SCOPE_ENTER` | returns a scope token whose type carries a fresh scope region |
| `IF_SCOPE_ARG` | takes the scope token as an argument |
| `IF_CAPTURES` | operand list includes task captures; borrow captures are explicit `REF` temps, each a loan (`LV_TASK_CAPTURE`), and every Mut capture emits a `FEV_MUT_LOAN` event |
| `IF_BARRIER` | call is a use of every `Task` handle of the scope (scope barrier, concurrency §3) |
| `IF_MAY_BLOCK` | call may block; the checker treats it as a may-block use for liveness/scope rules |
| `IF_FREES` | call releases ownership (`free`); the place's owner transitions to `Freed` |
| `IF_ALLOCS` | call allocates (`box`, `box_zeroed`, GC allocation) |

The rows (`IntrinId`; `IN_COUNT` is the final sentinel) are:

| row | flags | source builtin |
|---|---|---|
| `IN_FREE` | `IF_FREES` | `free(p)` |
| `IN_DROP` | `IF_FREES` | `drop(x)` |
| `IN_SWAP` | — | `swap(a, b)` |
| `IN_REPLACE` | — | `replace(dst, v)` |
| `IN_TAKE` | — | `take(dst)` |
| `IN_BOX` | `IF_ALLOCS` | `box(v)` |
| `IN_BOX_ZEROED` | `IF_ALLOCS` | `box_zeroed(T)` |
| `IN_TRAP` | `IF_DIVERGES` | `trap(msg)` |
| `IN_UNREACHABLE` | `IF_DIVERGES` | `unreachable()` |
| `IN_LONGJMP` | `IF_DIVERGES \| IF_UNSAFE` | `longjmp` |
| `IN_SETJMP` | `IF_UNSAFE` | `setjmp` |
| `IN_RAW_PTR` | — | `raw_ptr(s)` |
| `IN_GC_NEW` | `IF_ALLOCS` | `gc.new(v)` |
| `IN_GC_ZEROED` | `IF_ALLOCS` | `gc.zeroed(T)` |
| `IN_GC_TRY_NEW` | `IF_ALLOCS` | `gc.try_new(v)` |
| `IN_GC_FROM_BOX` | `IF_ALLOCS \| IF_FREES` | `gc.from_box(p)` |
| `IN_VOLATILE_READ` | `IF_UNSAFE` | `volatile_read(p)` |
| `IN_VOLATILE_WRITE` | `IF_UNSAFE` | `volatile_write(p, v)` |
| `IN_GET_UNCHECKED` | `IF_UNSAFE` | `get_unchecked(s, i)` |
| `IN_GET_UNCHECKED_MUT` | `IF_UNSAFE` | `get_unchecked_mut(s, i)` |
| `IN_SCOPE_ENTER` | `IF_SCOPE_ENTER` | M9 `scope`/`start` lowering |
| `IN_SCOPE_BARRIER` | `IF_SCOPE_ARG \| IF_BARRIER \| IF_MAY_BLOCK` | M9 scope barrier |
| `IN_SCOPE_TAKE_ERR` | `IF_SCOPE_ARG` | M9 scope error slot |
| `IN_TASK_START` | `IF_SCOPE_ARG \| IF_CAPTURES` | M9 `start`/`spawn` |
| `IN_TASK_JOIN` | `IF_MAY_BLOCK` | `Task.join` |
| `IN_TASK_CANCEL` | — | `Task.cancel` |
| `IN_CHECKPOINT` | `IF_MAY_BLOCK` | `checkpoint()` |
| `IN_SLEEP` | `IF_MAY_BLOCK` | `sleep(dur)` |
| `IN_SELECT` | `IF_SCOPE_ARG \| IF_MAY_BLOCK` | M9 `select` |
| `IN_ASM` | `IF_UNSAFE` | M6 `asm` statement (operands are uses) |
| `IN_VEC_METHOD` | — | M3 built-in `vec`/`mask` methods; operand 0 is M3's method id (Q202) |
| `IN_VEC_LOAD_UNCHECKED` | `IF_UNSAFE` | M3 unchecked `vec` load (Q202) |
| `IN_VEC_STORE_UNCHECKED` | `IF_UNSAFE` | M3 unchecked `vec` store (Q202) |

A builtin with no row cannot be an intrinsic call; the prelude's
`try_box`, `try_box_zeroed` and `unbox` have no intrinsic rows in M5. The
prelude names map through `intrin_by_name`: `Task.join -> IN_TASK_JOIN`,
`Task.cancel -> IN_TASK_CANCEL`, `sleep -> IN_SLEEP`,
`checkpoint -> IN_CHECKPOINT`, and the `gc` associated functions to their
`IN_GC_*` rows. `intrin_name` is what the dump prints.

Concurrency is intrinsic calls, not SIR kinds (decision D8): `IN_SCOPE_ENTER`
creates a fresh scope region variable containing the points of the scope;
`IN_TASK_START` takes the scope token and the captures (borrow captures as
`REF` temps, as in closures), imposes capture-loan containment in the scope
region, and is the E304 site; `IN_SCOPE_BARRIER` is a use of every `Task`
handle of the scope; `IN_SELECT` and the may-block rows are uses for liveness.
M9 owns the lowering (`bld_register_ext`), the runtime and the end-to-end
tests; M5 gives the rows their region, liveness, fact and Send/Sync meaning on
hand-built SIR. `IN_ASM` is M6's statement; `IN_VEC_*` and the
`target_features` rule (Q204) are M5/M6's unsafe-boundary checks.

Unsafe builtins and calls: `volatile_read/write`, `get_unchecked[_mut]`,
`IN_VEC_*_UNCHECKED`, `asm`, `setjmp`, `longjmp`, raw-pointer deref,
pointer arithmetic, borrow-to-raw/raw-to-borrow conversions, union field
reads, and calls of `unsafe`/foreign functions and of `target_features`
functions whose required features are absent are E400 outside `unsafe`. The
body of an `unsafe fn` is not itself an unsafe region (§12.2).

## Ownership dataflow

Ownership is tracked per root owner local (`LF_OWNER`), forward over the
CFG, with a finite lattice:

- `OS_NONE` — not an owner / not tracked (bottom for non-owners);
- `OS_OWNED` — the local holds a value that must be dropped;
- `OS_FREED` — explicitly released (`free`, explicit `drop`);
- `OS_MOVED` — moved out, or a join of `Owned` and `Freed`.

`OS_FREED` and `OS_OWNED` are below `OS_MOVED`. Join is:

| join | `NONE` | `OWNED` | `FREED` | `MOVED` |
|---|---|---|---|---|
| `NONE` | `NONE` | `OWNED` | `FREED` | `MOVED` |
| `OWNED` | `OWNED` | `OWNED` | `MOVED` | `MOVED` |
| `FREED` | `FREED` | `MOVED` | `FREED` | `MOVED` |
| `MOVED` | `MOVED` | `MOVED` | `MOVED` | `MOVED` |

Unreachable predecessors do not contribute to a join. The transfer function
per statement and terminator:

- `SO_MOVE` of a whole local: `Owned -> Moved`; the move site is recorded
  as provenance (`OwnInfo.move_site`, kept beside the lattice, not part of
  it).
- `ST_FREE` or an explicit drop: `Owned -> Freed`; `free`/drop of a
  non-`Owned` local is E002 (`free` of a non-`own` value is E012).
- `ST_ASSIGN` to a whole local: `-> Owned` (initialisation; no overwrite
  drop when it was `Moved`/`Freed`; when it was `Owned` the builder's
  `DROP_OVERWRITE` drops the old value first, Q43).
- `ST_CONSUME`: `Owned -> Moved` (end of a by-value destructure).
- `ST_DROP` does not change an `Owned` local (the drop is the release);
  elaboration removes drops of non-`Owned` locals.

There are no partial-move states: only whole owners move. Moving a field,
element or deref place is E002 unless it is a part of a destructure sequence
flagged `SOF_DESTRUCT` by the builder (Q36/Q37/Q42). Use, borrow, move or
`free` of a `Moved`/`Freed` local is E002; the diagnostic names the move or
release site. `match s` and destructuring consume `s` (Q124). `swap`,
`replace`, `take` leave their places `Owned` (Q78).

A by-value `match` guard sees by-value bindings only as shared borrows of
the scrutinee parts; moves and drops of unbound owner parts happen only
after the guard succeeds, and unbound parts drop in reverse field order at
arm start (`DROP_UNBOUND`). A guard that moves, frees or drops a binding is
E002; a guard that forms `^` on a binding is E001.

Loops: the loop header is a join. Moving or freeing an outer `Owned` owner in
the body without reassigning on every path back is E002; the diagnostic names
the back-edge (taken from the provenance of the move site) and suggests
reassigning on every path. `break`/`continue`/`return`/`?`/`goto` exits drop
live owners on the exit sequence. A `while true` without a targeting `break`
has no exit edge and no drop points after a trap/diverging call.

### Static drop elaboration

The builder emits a `ST_DROP` for every needs-drop local at every exit it
knows (raw SIR); elaboration decides which are real. After the dataflow
converges, `elab_run`:

1. Splits critical edges where needed (`BF_INSERTED` blocks).
2. At a join where a local is `Owned` on some incoming edges and `Moved`/
   `Freed` on others, inserts a drop on each `Owned` edge, after the scope
   exits and `defer`s of that edge; after the join the local is `Moved`
   (`DROP_INSERTED`, Q82/Q137).
3. Deletes every `ST_DROP` whose local is not `Owned` at that point (a
   moved or freed value is never dropped again).
4. Renumbers points with `sir_number` and re-verifies.

No run-time drop flag exists. The loop-header rule needs no special case:
entry `Owned`, back-edge `Moved` makes the join `Moved`; the entry edge
receives the inserted drop and the body's use is E002, naming the back-edge
provenance. The `implicit_drop` lint (default `note`) reports
`drop of x inserted at end of branch ...` for each inserted drop.

### Drop kinds

| kind | emitted by | meaning |
|---|---|---|
| `DROP_SCOPE` | builder at scope exit | an owner local's drop at the end of its scope (reverse declaration order, LIFO with `defer`) |
| `DROP_TEMP` | builder at temp-scope end | a temporary's drop in reverse creation order; a moved temporary is not dropped |
| `DROP_OVERWRITE` | builder for `x = e` on a needs-drop place | the old value is dropped after `e` is evaluated and before the store (Q43); elaboration deletes it when the root is not `Owned` |
| `DROP_EXPLICIT` | builder for `drop(x)`/`free(x)` | an explicit release |
| `DROP_INSERTED` | elaboration at a join | a static drop inserted on an `Owned` edge into a `Moved` join (Q82) |
| `DROP_UNBOUND` | builder for by-value destructuring | an unbound owner part dropped at arm start in reverse field order (Q124) |

After elaboration, every `ST_DROP` in the body is unconditional: the place
is `Owned` there on every path (I1). `ST_DROP` is of a whole place; M6
expands the glue (own `Drop` satisfaction, then fields in reverse
declaration order, arrays in reverse index order; Q41/Q137). An `RV_BOX`
whose pointee is GC-carrying carries `traced = 1`; `ST_DROP` and `ST_FREE`
have no traced bit, and M6 derives the traced release/drop from the type
(`TyView.gc_carrying`, I3). In a generic body an abstract `T` is
assumed to need a drop; M6 elides the drop when the instantiated type needs
none (I2).

## Closures

A closure literal lowers to a `RV_CLOSURE` rvalue plus a child `SirBody`
whose upvars are locals typed by capture mode (language §7.6, §9.5, Q84).
Capture lists override defaults entry by entry. Each borrow capture is
lowered first to an explicit `REF` into a temp: one loan per capture, with
flavor `LV_CAPTURE` (or `LV_TASK_CAPTURE` for a task), so facts and conflict
checks see a Mut loan per `mut` capture (rules.md C.3a rule 2). `RV_CLOSURE`
takes those temps and the by-value captures by move. A captured borrow flows
into the closure value's regions; a closure that outlives a captured borrow
is E014, and a `mut` closure cannot be aliased or called re-entrantly (E001).
A `ref(a, f)`/`mut(a, f)` stack closure holds Shared/Mut loans with lifetime
`a`; `own`/`gc` closures move captures and cannot capture a borrow (E014).

## Globals, GC and Send/Sync

Globals (Q143):

- A `PB_GLOBAL` place indexes `SirBody.globals`; `var` globals are outside
  the loan table and are E401 for every read, write or borrow outside
  `unsafe`.
- A top-level `const` has the `static` lifetime (`&G: ref(static, T)`);
  writes to static data outside `unsafe` are E003.
- An overwriting assignment to a `var` global drops the old value; globals
  are never dropped at exit; initializers stay constant.

GC roots (§11.4):

- `gc(T)` where `T` needs a drop is E013.
- An arena `alloc`/`alloc_slice` of a needs-drop type is E320, of a
  GC-carrying type E013.
- `free` of a `gc` value (or of a non-`own`/`ref`/`mut`/`ptr`) is E012.
- `box`/`box_zeroed` of a GC-carrying type sets `RV_BOX.traced = 1`; the
  matching `free`/drop have no traced bit in SIR, and M6 derives the traced
  release from `TyView.gc_carrying` (I3).

Send/Sync (concurrency §3):

- The structural table is data (`src/check/tab/`), including explicit
  `unsafe satisfy Send`/`Sync` of library types.
- At every `IN_TASK_START` call every moved value and every captured borrow
  and the task result are checked; a violation is E304 naming the value,
  its type and the missing requirement. A top-level `const` must be `Sync`
  (E304, checked by `unit_checks`).
- `FEV_MUT_LOAN` is emitted for every Mut loan, including closure captures
  and `IN_TASK_START` captures (C.3a rule 2).

## Unsafe boundary

After the borrow check and before laws:

- **E400** — an unsafe operation outside `unsafe`: raw-pointer deref,
  pointer arithmetic, pointer-to-borrow conversion, union field read,
  `get_unchecked`/`get_unchecked_mut`, `volatile_*`, `IN_VEC_LOAD_UNCHECKED`/
  `IN_VEC_STORE_UNCHECKED`, `asm`, and a call of an `unsafe`/foreign
  function or of a `target_features(...)` function whose features the
  selected target/caller lacks (Q202/Q204). The body of an `unsafe fn` is
  not an unsafe region (§12.2).
- **E401** — access to a `var` global outside `unsafe`.
- **E403** — `goto` outside `unsafe`, into the scope of an owner or `defer`,
  or backward over an owner declaration or `defer` of the label's block.
- **E407** — `setjmp` outside the C99 positions (`spec/errors.md` §5) and an
  owner local or `defer` in a function that calls `setjmp`.

## Region inference

Borrow checking inside a body uses non-lexical lifetimes (NLL): every local
borrow lifetime is a set of CFG points, solved as one region variable per
region slot over bitsets of points and universal end markers
(`src/check/region.h`). There is no location-sensitive solver; diagnostics
keep a location-insensitive first-cause view of the same constraint graph
for notes. The rules are those of `spec/borrow-checker.md` §10.4-§10.6 and
§10.12; this section describes the checker's data structures and passes.

### 1. Canonical slots and variance

A type's region occurrences are listed in a canonical depth-first order by
`TyView.slots` (`src/check/tyslots.c`), each with its variance relative to
the whole type (`src/check/variance.c`):

- `str(a)` has its one lifetime slot; `ref`, `mut`, `slice` and `slice_mut`
  have their borrow slot followed by the element's slots; `own`, `gc`,
  `array` and `ptr` have the element's slots (and `ptr` makes them
  invariant);
- `mut` and `slice_mut` are covariant in the lifetime and invariant in the
  pointee; `Held(a, T)` (Q205) is treated exactly like `mut(a, T)` for
  slots, variance and loans;
- function types are contravariant in parameter slots and covariant in the
  result; closure types follow the outer borrow rule and the function rule
  for the pointee (`mut` makes the pointee invariant);
- an ADT's lifetime arguments come first, then its type arguments' slots.
  A declaration's parameter variance is the fixed point over its fields and
  variant payloads; interior-mutability heads (`Mutex`, `Atomic`, `Cell`,
  `RefCell`, ...) are invariant in their type parameters; `dyn_own(R + a)`
  is covariant in `a`, while `dyn_ref`/`dyn_mut` are covariant in the
  lifetime and invariant in erased payload arguments;
- a type parameter `T` has no slots: an abstract `T` holds no body-local
  region occurrence (decision D10 below).

Two types that differ only in their regions have the same slot sequence.
`SirSlot` in a `SirSig` names one slot as `SG_STATIC`, `SG_LIFE` with a
lifetime index, or `SG_TPARAM` with a type-argument index; the later expands
to every slot of that type argument.

### 2. Region variables and universal regions

`regions_alloc` (`src/check/regvars.c`) gives one body its region-variable
layout in `RegionCx`:

- variable 0 is `static`; it contains every point and every end marker;
- variables `1..nuniv` are the universal regions, one per lifetime parameter
  of the body signature (`sig->nlife`, declared and freshly elided alike);
- each local `l` has `local_nslots[l]` consecutive slot variables starting
  at `local_var0[l]`, one per canonical slot occurrence.  `regions_slot_var`
  maps a static slot to 0, a named lifetime slot (`SRK_PARAM`) to its
  universal variable `1 + id`, and an elided slot to its allocated local
  variable;
- one trailing variable is reserved per `IN_SCOPE_ENTER` call, in block
  order (`regions_scope_var`, `regions_scope_count`).

`regions_new_vars` appends fresh zeroed variables for call instantiations,
scope regions and loan regions while keeping the arena-owned `val` table
contiguous.  `RegionCx.val[var]` is a bitset over `nelem` elements: the
body's `npoints` point elements first, then the `nuniv` universal end
markers.  Element `npoints + i` is `end(i)`, the end marker of universal
variable `i + 1` (`src/check/univ.c`).

Universal variables are seeded by `univ_init`: each contains every body
point, its own end marker, and the end marker of every lifetime it outlives
through the transitive closure of the signature's declared bounds
(`sig->bound`) and implied bounds (`sig->implied`).  `static` contains every
element.  `univ_declared_outlives` answers the closure relation and
`univ_justified` says whether an element of a universal region is justified
by the declared/implied closure.

### 3. Liveness constraints

`live_compute` (`src/check/liveness.c`) runs two backward dataflows over the
final numbered CFG, per local:

- use-live: a local is use-live before a point when some path reads it (an
  operand place, a borrowed/indexed/projected place, an index-key local, or
  the return slot at `TM_RETURN`) before a whole-local definition;
- drop-live: a local is drop-live before a point when some path executes
  `ST_DROP` of it before a definition.

Whole-local `ST_ASSIGN`, `ST_STORAGE_LIVE`/`ST_STORAGE_DEAD`, and a
whole-local `ST_FREE`/`ST_CONSUME` are definitions and kill both flows; a
projected destination is a use of its root and index-key locals.  `ST_DROP`
is a drop-live use and not a use-live.  The result `Live` stores block entry
and exit sets and the set live before every point, indexed by the final
`SirPt`.

`regions_liveness` (`src/check/liveregions.c`) turns liveness into region
values:

- for each point `P` and local `X` that is use-live before `P`, `P` is added
  to every slot region of `X`;
- for each local `X` that is drop-live before `P` and not use-live, `P` is
  added only to the slot regions selected by `TyView.drop_slots`
  (`src/check/dropck.c`): the lifetime parameters of types with a `Drop`
  satisfaction, recursively through fields and type arguments, with a
  satisfaction's `may_dangle` parameters treated as dangling on drop (SI-067).
  Leaf borrows (`ref`, `mut`, slices, `str`, `dyn_ref`, `dyn_mut`, `ptr`)
  use no lifetime on drop, so `Vec(ref(a, T))` does not keep a borrow in `a`
  live at its drop, while an arena or `Scratch(a)` guard does.

### 4. Outlives constraints

`RegionCx.cons` is a vector of `Outlives { longer, shorter, at, reason }`,
read as `region(longer) contains region(shorter)`.  `at` is the point that
produced the constraint and `reason` is one of `RS_ASSIGN`, `RS_CALL`,
`RS_RETURN`, `RS_STORE`, `RS_CAPTURE`, `RS_LIVE`, `RS_BOUND`.  Constraints
are generated by a walk of every statement and terminator:

- `dst = src` of a `USE` flows slots according to variance: `src` into
  `dst` for covariant slots, both ways for invariant slots, reversed for
  contravariant slots;
- `dst = &place` creates a fresh loan region `rl` with `rl` containing the
  destination's slot 0; a reborrow through `*m` with `m: mut(a, T)` also
  constrains `a` to contain `rl`;
- a call instantiates the callee's signature (`sig_instantiate`,
  `src/check/sigcache.c`): fresh variables for the callee's lifetime
  parameters and type-argument slots, arguments flow into parameter slots,
  the result flows out of return slots, and the callee's bounds become
  constraints with a recorded obligation;
- `RETURN` constrains the return slot's slots against the universal regions
  of the result type;
- `RV_CLOSURE` constrains each capture temp's loan region against the
  closure value's slots;
- `IN_SCOPE_ENTER` creates the scope region variable containing the points
  of the scope, and an `IN_TASK_START` call constrains each capture loan
  region to contain that scope region;
- an `SCK_DYN` cast constrains the payload region against the lifetime
  bound recorded by M4's `dyn_own(R + a)` obligations.

### 5. Solver

`regions_solve` (`src/check/regsolve.c`) computes the least fixed point of
`value[longer] |= value[shorter]` for every `Outlives` constraint by a
worklist over variables.  Duplicate constraints (same `longer`/`shorter`)
are removed in place keeping the first occurrence, so the recorded site and
reason of the first cause survive for diagnostics; constraints with an
out-of-range variable are ignored.  A cycle converges after every element
has propagated once around each strongly connected component.  The solver
returns 0 on success and 1 when a body has variables but no value table.
The result is an NLL region value for every variable; liveness points and
universal end markers flow together through the same fixed point.

### 6. Universal check

After solving, `univ_justified` compares each universal region's value with
the declared/implied bound closure.  For each universal `U`:

- an end marker `end(V)` in `region(U)` that `U` does not outlive by the
  closure is **E010**, naming both lifetimes, with the constraint chain from
  `region_explain`;
- a loan whose region contains `end(U)` for a universal region and whose
  borrowed place is a local (or a body-local region) is **E017**, or
  **E001** if the first universal-reaching constraint is a store through a
  `mut` parameter, or **E014** if the loan is a closure capture;
- a loan live at the `StorageDead` of its source is **E017**.

### 7. Loans in scope

`loanflow_compute` (`src/check/loanscope.c`) first fills each
`SirLoanInfo.reserve` and `activate` point from the final numbering: a loan
is reserved at the `RV_REF` statement that creates it, and a two-phase loan
is activated at the `TM_CALL` terminator that lists it in `activate[]`.  A
loan active where it is formed has both points at its creation point.

It then runs a forward dataflow over loan bitsets (`LoanFlow`, one bitset
pair per block: `in_scope_entry` and `active_entry`):

- a loan is generated after its `RV_REF` statement; an immediate loan is
  active as soon as it is in scope, while a two-phase loan is only reserved
  until its activation call sets the parallel active bit;
- a loan survives to a point only if that point is in the loan's region
  value and is reachable from creation without leaving the region.  The
  loan's region is the slot-0 region variable of the destination local of
  its creating `RV_REF` (`RegionCx` has no separate per-loan map; the
  destination slot variable is the `dst_slot0` side of the fresh-loan
  constraint `rl: dst_slot0`).  This is what makes
  `r = &a; use(r); r = &b; ^a; use(r)` accepted: `r` is not live at the
  reassignment, so the path to `^a` leaves the loan's region;
- an assignment whose destination is a prefix of the loan's place that
  passes through a `PJ_DEREF` projection kills the loan and clears its
  activation bit.

`in_scope_entry[b]` and `active_entry[b]` are the block-entry states,
already filtered to the block's first point; propagation filters the state
at each successor's first point.  `loan_in_scope` replays a single loan from
the block entry to a queried point (including loop back-edges, which the
fixed point already accounts for).

### 8. Conflicts

For each statement and terminator, the access pass lists the place accesses
(read, write, move, free, shared borrow, exclusive borrow, scope-end drop)
and checks them against the loans in scope that overlap, using the 6x2
conflict matrix of `spec/borrow-checker.md` §10.4.  A reserved two-phase
loan is checked as `Shared` until its activation point; at activation it is
checked as `^pi` against all other in-scope overlapping loans, including a
shared borrow of `pi` passed as another argument of the call (which is live
at the call).  The loan being accessed through (`*r` where `r = ^x` is a
loan on `x`, not on `r`) does not conflict with accesses through `r`;
reborrows add loans on `*r`.  A growth call to a row of `tab/growth.def`
with an element loan live is reported as **E015**, otherwise a conflict is
**E001**; writes and `self: mut` calls through `ref`/`dyn_ref` are **E003**.

### 9. Diagnostics pass

`region_explain` (`src/check/regdiag.c`) explains why an element `ELEM` is
in a solved region `R` without re-running the solver (a location-insensitive
first-cause chain).  It walks the recorded constraints backwards from `R`:
at each step it takes the first constraint in `RegionCx.cons` order whose
longer region is the current variable and whose shorter region's final
value already contains `ELEM`, skipping variables already visited so a
cycle terminates.  The walk stops at the variable that carries `ELEM`
without an incoming explanation (a liveness seed or a universal seed).
Notes are emitted at each constraint's source point with its reason, from
the seed outwards, followed by a seed note naming the live local/region,
the seed point, or the universal lifetime and its end marker.  Because the
walk reads the final `val` table and constraint list, its notes are
deterministic and independent of solver iteration order.

### D10. Abstract `T` holds no local borrow

A type parameter has no body-local region occurrence: its slot sequence is
empty (only the function's universal lifetime parameters exist).  A generic
body is checked once at its definition with abstract types, so it cannot
store a borrow of a local in a field of type `T`; such a flow reaches no
region slot of `T` and is rejected as **E017** (or **E001** when the store
goes through a `mut` parameter).  This is the same rule that makes a
generic body's checking independent of instantiation.

## Diagnostic classification

| situation | code |
|---|---|
| access conflicts with a live loan (6x2 matrix) | **E001**; **E015** when the access is a growth call (a row of `tab/growth.def`: qualified `unit.Type.method` names of `std/vec` and `std/map`) and the loan is an element borrow |
| `^g` on `gc(T)`; `^pi` on a `const` place or write to one; borrow stored through a `mut` parameter; borrow of a field of a `pragma(packed)` struct | **E001** (the `const` write and packed-field cases are provisional codes) |
| write or `self: mut` call through `ref`/`dyn_ref`; write to static data outside `unsafe` | **E003** |
| use of moved/freed; field, element, deref or borrowed move; guard moves a binding; `free`/drop of a non-`Owned` owner | **E002** |
| missing, ambiguous or unsound lifetime; needs an unstated outlives relation; borrow of a temporary outliving its scope | **E010** |
| `free` of a non-`own` or of `gc`/`ref`/`mut`/`ptr` | **E012** |
| `gc(T)` with an owner inside; GC-carrying type in an arena | **E013** |
| closure outlives a captured borrow; borrow captured by an `own`/`gc` closure | **E014** |
| local borrow reaches the result or an outliving place; loan live at `StorageDead` of its source | **E017** |
| `diverges` function may return (exit reachable or a `return` in the body) | **E019** |
| at `IN_TASK_START`: moved/captured value not `Send` (borrow not `Sync`); task result not `Send`; top-level `const` not `Sync` | **E304** |
| unsafe operation or unsafe call outside `unsafe`; `var` global access outside `unsafe` | **E400**; **E401** |
| `goto` rules; `setjmp` rules | **E403**; **E407** |
| arena `alloc`/`alloc_slice` of a needs-drop type | **E320** |

E304, the `const`-write and packed-field E001 cases are provisional codes
recorded in `compiler/docs/spec-issues.md`. E402/E404-E406/E408/E409 belong
to other milestones, not M5.

## Dump formats

All three dumps are deterministic: the same input produces the same bytes.
They write to stdout, without `--json` (combining a plain-text dump with
`--json` is a usage error). `// dump: KIND` goldens compare them to
`NAME.KIND`.

Positions are `Pos` values (`FileId` and byte offset, no absolute path):
written as `<file>:<off>` with decimal numbers. Origins use the suffix
` @<file>:<off>#<hir>`, followed by `^d<defer-copy-id>` when `defer` is not
`SIR_NONE` and `/e<edge>` when `edge` is non-zero. This keeps dumps
independent of the caller's working directory.

### `--dump-sir` (`sir_dump`)

`sir_dump(out, body)` prints one body and then, recursively, each of its
closure bodies (in `SirBody.closures` order). `--dump-sir` calls it for each
element of `SirUnit.bodies` in order. There are no blank lines.

A body is:

```
fn <name> decl=<hir> at=<pos> entry=B<entry> locals=<n> args=<n> blocks=<n> points=<n> flags=<flags>
  sig recv=<none|value|ref|mut|own> params=(<ty>, ...) ret=<ty> diverges=<0|1> unsafe=<0|1>
  local _<i> <name> : <ty> flags=<flags>
  global g<k> <name> : <ty> <var|const> decl=<hir> at=<pos>
  loan l<k> <shared|mut|mut-2phase> flavor=<flavor> place=<place> reserve=<P<n>|-> activate=<P<n>|-> @<origin>
  defer d<k> at=<pos> block=B<n> edges=<fall|break|continue|return|try|goto,...|->
  closure c<k> <name>
  block B<n> first=P<first> <loop-header> <inserted>
    P<pt>: <statement> [unsafe] @<origin>
    ...
    P<pt>: <terminator> [unsafe] @<origin>
end
```

- Body flags, in fixed order, are `unsafe-fn`, `diverges`, `generic`,
  `closure`, or `-`.
- Local flags are printed in the fixed order of the `LF_*` enum
  (`arg,ret,var,temp,owner,needs-drop,copy,excl-view,gc-carrying,upvar`) with
  `-` when none. A missing/empty name prints `-`. Types are printed through
  `TyView.print`. Lifetime slots and bounds of `sig` are not printed here
  (the signature line gives only value types and receiver mode).
- Loan flavors print as `user`, `recv`, `index`, `arg-reborrow`,
  `deref-call`, `capture`, `task-capture`, `guard`, `temp-borrow`.
- Block flags print as the literal words `loop-header` and `inserted` when
  set, in that order; omitted otherwise.
- A place prints `_<i>` (local) or `g<k>` (global), followed by projections
  in order: `.<idx>` (field/tuple), `[*]` (collapsed runtime index),
  `[<_<key>]` (index local), `.*` (deref), `#v<idx>` (downcast).
- An operand prints `copy <place>` or `move <place>`, followed by
  `[destruct]` and/or `[reborrow]` when its flags are set, or
  `const <literal>` (the literal in the canonical spelling for its type:
  decimal integers, `true`/`false`, quoted char/string with C escapes,
  shortest decimal float). A missing operand prints `-`.
- Statements print as:

  ```
  P<n>: assign <place> = <rvalue>
  P<n>: storage-live <place>
  P<n>: storage-dead <place>
  P<n>: drop <scope|temp|overwrite|explicit|inserted|unbound> <place>
  P<n>: free <place>
  P<n>: consume <place>
  P<n>: defer-arm <id>
  P<n>: unsafe-begin
  P<n>: unsafe-end
  ```

  Rvalues print as: `use <operand>`; `ref <shared|mut|mut-2phase> <place>
  loan=l<k>`; `unary op=<sub> <operand>`; `binary op=<sub> <op0>, <op1>`;
  `cast <numeric|borrow-to-raw|raw-to-borrow|dyn|other> <operand>`;
  `agg <struct|tuple|array|variant> <ty> (<op>, ...)`; `box op=<sub>
  traced=<0|1> <operand>`; `len <place>`; `discr <place>`;
  `closure c<k> (<op>, ...)`. Operator `sub` values are decimal ids from the
  shared operator enum.
- Terminators print as:

  ```
  P<n>: goto B<n>
  P<n>: switch <operand> origin=<if|while|cfor|match|for-iter|defer-err|other> cond=<hir> whole=<hir> loop=<id|-> cases=(<value> -> B<n>, ...) else B<n>
  P<n>: call <callee> args=(<op>, ...) dest=<place|-> target=<B<n>|none> activate=(l<k>, ...)
  P<n>: return
  P<n>: trap <trap-kind> <operand|->
  ```

  A `<callee>` is `fn decl=<hir>` (with ` targs=(<ty>, ...)` when it has
  type arguments, and ` unsafe`/` diverges` when marked), `intrin <name>`
  (the name from `intrin_name`), or `indirect <operand>`. `activate=()` when
  empty. `trap-kind` is the compiler trap mnemonic (`unreachable`,
  `explicit`, `bounds`, `divzero`, `shift`, `cast`, `requires`, `key`, ...).

A worked fragment:

```
fn add decl=7 at=1:10 entry=B0 locals=3 args=2 blocks=1 points=5 flags=-
  sig recv=none params=(i32, i32) ret=i32 diverges=0 unsafe=0
  local _0 - : i32 flags=ret
  local _1 a : i32 flags=arg,copy
  local _2 b : i32 flags=arg,copy
  block B0 first=P0
    P0: assign _0 = binary op=0 copy _1, copy _2 @1:42#19
    P1: return @1:42#19
end
```

(The example omits storage statements for brevity; a real dump prints every
point.)

### `--explain-drops` (`explain_drops`; alias `--dump-drops`)

One line per `ST_DROP` in the final elaborated SIR of every body, in body
order, block order, point order:

```
drop <kind> <place> in <body-name> P<pt> @<origin>
```

`<kind>` is the drop kind word of the dump above (`scope`, `temp`,
`overwrite`, `explicit`, `inserted`, `unbound`); `<origin>` is the full
origin suffix (including any defer-copy id and edge). Bodies with no drops
print nothing. No header or footer lines.

### `--dump-facts` (`facts_dump`)

The M7 event list per body:

```
facts <body-name>
P<pt>: <kind> root=<_<local>|-> loan=<l<k>|-> hir=<hir|-> at=<pos>
...
```

Events are ordered by `SirPt` (then recorded order at the same point).
`<kind>` is `mut-loan`, `raw-expose`, `assign`, `unsafe-enter` or
`unsafe-exit`. `loan=-` for events without a loan; `root=-` for events
without a root. A two-phase loan's `mut-loan` event is at its activation
point, which is the call terminator. Facts describe state before the point
executes (`facts_state`) and the live loan set at the point
(`facts_loan_live`); the query API replays from block entry rather than
storing per-point bitsets. `facts_loop_invalidated` returns, for a loop
header, the roots assigned or Mut-loaned anywhere in the loop body and step.

## Handoff to M6 (invariants after `check_fn` succeeds)

- **I1.** Every `ST_DROP` is unconditional: the local is `Owned` there on
  every path. No drop flags are needed.
- **I2.** In a generic body an abstract `T` needs a drop; M6 elides drops of
  locals whose instantiated type needs none (`drop(x)` of such a value is a
  no-op move, §13.1).
- **I3.** `RV_BOX` of a GC-carrying pointee carries `traced = 1`;
  `ST_DROP` and `ST_FREE` carry no traced bit, so M6 derives the traced
  release/drop from the declared type (`TyView.gc_carrying`).
- **I4.** `ST_DROP` is of a whole place; M6 expands the glue (own `Drop`,
  then fields in reverse declaration order, arrays in reverse index order,
  Q41/Q137).
- **I5.** Trap and diverging-call terminators have no successors; no code may
  be emitted that continues after them, except `sc_trap_unreachable()` of
  language §8.2.
- **I6.** `defer` bodies appear inlined on each exit edge; M6 does not re-run
  them.
- **I7.** Point numbering is final; a pass that edits blocks calls
  `sir_number` and `sir_verify`.

## Design decisions

- **D1. Adapter over the type layer.** SIR and the checker see types only
  through `TyView`; only `tyview_real.c` reads M3/M4 headers; unit tests use
  a mock `TyView` with hand-built SIR.
- **D2. Stubs and one pass table.** Stage M5a fixes the final pass order; a
  later stage replaces a stub by deleting the stub file and creating the
  real file with the same function names.
- **D3. NLL, not Origins.** The checker solves NLL regions with loans in
  scope by reachability inside the region, and keeps a location-insensitive
  pass for diagnostics; `BodyFacts` can derive `Origins[P]` later.
- **D4. No per-field ownership state.** The specification forbids partial
  moves (E002), so state is per root owner; field assignment drops the old
  field only when the root is `Owned`.
- **D5. Defer by copying.** Each exit edge gets its own lowered copy of the
  `defer` body, so no run-time flag is needed.
- **D6. Loops and joins use one rule.** No special loop-header code beyond
  diagnostic wording.
- **D7. Table-driven classification.** Send/Sync, unsafe-operation and
  growth-method lists are `.def` files included as X-macros.
- **D8. Concurrency as intrinsic calls.** SIR kinds are closed; scope, task,
  join, cancel, sleep and checkpoint are rows of `intrin.def`.
- **D9. Registration, not weak symbols.** `bld_register_ext`,
  `check_register_pass` and the `borrowck` SemaPlugin are explicit calls at
  session init.
- **D10. Abstract `T` holds no local borrow.** A type parameter has no
  body-local region occurrence; recorded and explained in the "D10" section
  of "Region inference" above.
