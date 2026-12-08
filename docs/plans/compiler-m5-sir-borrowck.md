# PRD: SIR and the borrow checker (`src/sir/`, `src/check/`), milestone M5 of `safec`

Status: draft
Workspace: existing (`compiler/`; `src/sir/` and `src/check/` do not exist yet)
Parent: docs/plans/safec-compiler.md (milestone M5, Requirements 16-18, Decision 3)
Depends on: docs/plans/compiler-m0-scaffold.md (done: `base/vec.h`, `map.h`, `diag_note`/`diag_lint`, `tests/run.sh` directives, `Stage` table); docs/plans/compiler-m1-*.md (parser, AST); docs/plans/compiler-m2-*.md (resolver, `hir.h`, driver CLI); docs/plans/compiler-m3-*.md (types, typed non-generic HIR, patterns); docs/plans/compiler-m4-*.md (generics, requirement tables, prelude requirements). Names follow the reconciled M0-M4 plans and reviews R1-R3 (Interfaces, "Consumed from earlier milestones"); task a02 records any name that still differs when M5 starts.
Related: spec/borrow-checker.md §10.1-§10.12; spec/memory.md §1, §2a, §2b; spec/language.md §4.2, §6.4, §6.7, §7.1, §7.2, §7.5, §7.6, §8.2, §8.4-§8.9, §9.3, §9.5, §9.8, §10-§12, §14.4, §15.2, Annex A (Q36, Q37, Q41-Q43, Q75-Q79, Q81, Q82, Q84, Q86, Q122, Q124, Q133, Q137, Q140, Q143, Q149, Q154, Q155); spec/control-flow.md §1-§3; spec/concurrency.md §3; spec/errors.md §5; spec/rules.md §C.3a, §D.1, §D.3; spec/generics.md §2, §5; experiments/prototype/src/borrow_oblig.c; experiments/prototype/docs/prototype-results.md §9 ("Review response" items 1-6); docs/plans/review/R3-m4-m5.md and R5-m7-m9-m10.md (applied).

## Problem

The prototype's borrow checker (`experiments/prototype/src/borrow_oblig.c`, 1,141 lines) cannot check real programs.

- **Statement trees, not a CFG.** It lowers a body to events (`EV_OWN`, `EV_BORROW`, `EV_IF`, `EV_LOOP`, `EV_MATCH`, ...) and walks them. Liveness is a backward pass over that tree with a loop fixed point. There are no jump edges, so loops and `match` with live owners are refused (`prototype-results.md` §9, "Review response" item 6), and `cat.sc` is rejected (`tests/gate`).
- **Fixed limits.** `MAX_SYM 64` names per function, `MAX_PATH 32`, `MAX_ITER 64` (`borrow_oblig.c:28-31`). No `for`; borrows only of owners; borrow initialisers only of the form `&NAME`/`^NAME` (header comment, lines 17-18).
- **No lifetimes.** There are no regions, no named lifetimes, no outlives, no variance, no elision, no calls that return borrows, and no borrow stored through a `mut` parameter. Spec §10.5-§10.6 is entirely absent.
- **Whole-owner moves only.** There are no places beyond `own` fields (`BSym.parent`), no `Deref` guards, no reborrows, no temporaries, no two-phase borrows, no `defer`, no drop elaboration at joins (Q82 replaced "error" by "insert a static drop"), no conditional drops, no `diverges` (Q149).
- **No facts for M7.** `spec/rules.md` C.3a decides run-time `requires` checks from the borrow checker's Mut-loan, two-phase-activation and raw-pointer events (`borrow-checker.md` §10.12 phase 6). The prototype records nothing of the kind.
- **No typed mid-level form.** `lower.c` and the borrow pass both read AST nodes decorated by `check.c`. Generic bodies, closures, temporaries and drop points have nowhere to live. M6 (C emission) needs the drop points the checker computed, not a second computation.

The spec (`borrow-checker.md`, 199 lines, normative draft of 2026-12-04) now has the full rules. None of them has run against code.

## Goal

Every function body (including closures, `Drop` bodies and generic bodies, checked once at the definition) is lowered from typed HIR to **SIR**, a CFG of basic blocks over places and operands with explicit storage, drop, `defer`, loan and trap/divergence semantics. The borrow checker and the unsafe-boundary check run on SIR and implement `spec/borrow-checker.md` §10 and `spec/language.md` §12 in full, with codes E001-E019, E304, E400-E403 and E407 as specified. The elaborated SIR (static drops resolved, no run-time drop flags) is what M6 emits as C. The checker emits the Mut-loan / activation / raw-pointer / assignment / unsafe-region events that M7 reads for C.3a.

User-visible result: `safec --check` rejects every program the borrow rules reject, with the diagnostics of §10.4 (root place, conflicting loan, creation line, next use, path), accepts all the programs the rules accept (loops, `break` with live owners, two-phase calls, `Deref` guards, conditional drops), `safec --dump-sir` prints SIR, `safec --explain-drops` lists every drop point, and the prototype `moves`, `matchb`, `review6` and `q41` borrow tests pass in ported form.

## Non-goals

- **No C emission, monomorphisation or drop glue.** M6 turns SIR drops into C (field order of Q41, `Vec` element loops of Q137) and substitutes types into SIR. M5 states the invariants M6 relies on (Interfaces, "Handoff to M6") and nothing more.
- **No borrow certificate and no discharge certificate** (`borrow-checker.md` §10.12 "Obligation report", `rules.md` D.3, C.3a). M5 exposes the data they are built from (`BodyFacts`); emitting them into the core file belongs to M7 together with `judge`. Decision R5-1 (option A): the `judge` path walk is deferred, so M5 provides no CFG section or other certificate data beyond `BodyFacts`.
- **No C.3a fact computation or `requires` discharge** (M7). M5 only records events.
- **No Polonius-style location-sensitive solver.** NLL-style regions (decided, parent Decision 3). A location-insensitive pass is kept for diagnostics only.
- **No `E214` (binding not selected), `E402`/`E404`-`E406`/`E408`/`E409`** (cinclude, interface, link, layout, driver). They belong to M2/M6/M8. The M5 unsafe check emits the codes that need a CFG or scopes: E400, E401, E403, E407.
- **No `scope`/`start`/`spawn`/`select` forms** (M9, decisions R3-10 and R5-2). M9 lowers them to intrinsic calls (the `IN_SCOPE_*`/`IN_TASK_*`/`IN_CHECKPOINT`/`IN_SLEEP` rows M5 reserves in `src/sir/intrin.def`) plus `bld_scope_pre_exit`, through the builder registration `bld_register_ext`. SIR gets no extension kinds (there is no `SIR_EXT_BASE`). M5 gives those rows their region, liveness, fact and Send/Sync (E304) meaning and unit-tests them on hand-built SIR; the end-to-end `.sc` tests for E304 and scoped borrows arrive with M9.
- **No new language semantics.** Gaps and contradictions found while planning are in Open questions and go to `compiler/docs/spec-issues.md`.

## Requirements

Numbers are local to this plan. "Maps to" gives the parent requirement. Each is checkable by a test named in the stage that closes it.

### SIR and builder (parent 16)

1. Every function body, closure body, `Drop` satisfaction body and generic body in a unit lowers to a `SirBody`. Generic bodies are lowered once with abstract types; no instantiation errors arise later (language §9.8 "Checking at definition"). `sir_verify` accepts every body produced for every conformance test: all blocks terminated, all targets and locals in range, `StorageLive`/`StorageDead` well nested per scope, operands place-valid, every loan id defined once. **Decided (R3-7):** keep this split.
2. SIR places are rooted paths `local | global` + projections `field | index | deref | downcast` (borrow-checker.md §10.1). A runtime index collapses to `[*]`; two places overlap iff one is a prefix of the other; `s.a`/`s.b` and `a[*].x`/`a[*].y` are disjoint. `place_overlaps` has a unit test over a table of at least 20 pairs. **Decided (R3-7):** keep this split.
3. Evaluation order is that of language §7.5/Q81: callee, receiver and its adjustment, arguments left to right, then the call; assignment `p = e`: subexpressions of `p`, then `e`, then (for places that need a compiler-formed call such as `get_mut`/`set`/`deref_mut`) that call, then the store; compound assignment evaluates the place once. Golden SIR tests pin each order. **Decided (R3-9):** E001 for both, provisional code; spec change logged.
4. Temporaries (Q140, §7.5): a non-place owner that is borrowed (receiver adjustment, comparison operand, range-index delegation, explicit `&e`/`^e`) is a temp local whose scope is: the condition for `if`/`while` (dropped before the block runs); the whole statement for a `match` scrutinee and a `for` iterable; otherwise the enclosing statement. Temps are dropped in reverse creation order after the full expression is computed or moved, are dropped on early-exit paths already taken, and a moved temp is not dropped. There is no `let` extension: a borrow of a temp live past its scope is E010 with a note suggesting a binding.
5. Drops: scope end drops owner locals in reverse declaration order, interleaved LIFO with `defer` bodies (§10.3, control-flow.md §1); an overwriting assignment drops the old value after the new one is evaluated and before the store (Q43); `break`, `continue` (labelled included), `return`, `?` and `goto` run the drops and executed `defer`s of every scope they leave, innermost first; `unsafe` blocks still drop their owner locals. Rows are qualified `unit.Type.method` names (review R3), so tests with M4's stubs match them.
6. `defer` bodies are lowered afresh on each exit edge that passes through an executed `defer` (§10.12 phase 1, Q79); `defer (e)` runs behind a run-time tag test of the returned value on each `return` edge and binds `e` as a shared borrow of the error; `defer` creates no loan and moves nothing at its statement. Errors inside a copy are reported once, at the `defer`, naming the exit edge.
7. Traps and diverging calls: a call of `trap`, `unreachable`, `longjmp` or a function declared `diverges` has no successor and no drop points; `while true` (literal) without a targeting `break` has no exit edge (§10.3, Q133, Q149). A `diverges` function whose exit node is reachable or whose body has a `return` is E019 and names one path. Unreachable code is the lint `unreachable_code` (a warning, language §8.2; lint name decided by R3-9, added to the spec's lint list by the spec edits).
8. Closures lower to a `RV_CLOSURE` rvalue plus a child `SirBody` whose upvars are locals typed by capture mode (§7.6, §9.5, Q84). Capture lists override defaults entry by entry. Each borrow capture is lowered first to an explicit `REF` into a temp (one loan per capture, so the facts and conflict passes see a Mut loan per `mut` capture, rules.md C.3a rule 2); `RV_CLOSURE` then takes those temps and the by-value captures by move. A captured borrow flows into the closure value's regions.
9. Concurrency forms are intrinsic calls (decision R5-2), not SIR kinds. `src/sir/intrin.def` reserves `IN_SCOPE_ENTER`, `IN_SCOPE_BARRIER`, `IN_SCOPE_TAKE_ERR`, `IN_TASK_START`, `IN_TASK_JOIN`, `IN_TASK_CANCEL`, `IN_CHECKPOINT`, `IN_SLEEP` and `IN_SELECT` with flags that give their meaning to every pass (plus `IN_ASM` for M6's `asm` statement; the prelude's `Task.join`, `Task.cancel`, `sleep` and `checkpoint` map to their rows through `intrin_by_name`): `IN_SCOPE_ENTER` returns a scope token whose type carries a fresh scope region; `IN_TASK_START` takes the scope token and the captures (borrow captures as explicit `REF` temps, as in 8); `IN_SCOPE_BARRIER` (registered by M9 with `bld_scope_pre_exit`) is a use of every `Task` handle of the scope (concurrency.md §3). M9 owns the lowering, the runtime and the end-to-end tests. **Decided:** recorded as design decision D10, in `docs/sir.md` (c31) and tested by e48.

### Ownership and drops (parent 17)

10. Ownership dataflow (§10.1-§10.3, §10.12 phase 2): per owned local a state `Owned | Moved | Freed`, forward fixed point, joins as in the §10.7 table. Reported: **E002** for use, borrow, move or `free` of a `Moved`/`Freed` local (message names the move or release site), for moving an `own` field out of a struct (Q36), out of an index `a[i]` or through `*p` (Q42), out of a place reached through `ref`/`mut` (Q37). **E012** for `free` of a non-`own` value. There are no partial-move states: only whole owners move; `match s`/destructuring consumes `s` (Q124); `swap`, `replace`, `take` leave places `Owned` (Q78). **Decided (R3-8):** leaf borrows are not drop-live.
11. Static drop elaboration (Q82, Q137, §10.7): at a join where an owner is `Owned` on some incoming edges and `Moved`/`Freed` on others, a drop is inserted on each `Owned` edge after the scope exits and `defer`s of that edge, and the owner is `Moved` after the join. No run-time drop flag exists. After elaboration every `ST_DROP` in the body is unconditional (Handoff to M6, invariant I1). The lint `implicit_drop` (default `note`) emits `drop of x inserted at end of branch ...`, and `safec --explain-drops` lists every drop point of every function: kind (scope, temp, overwrite, explicit, inserted, unbound part), place and span. Certificates are deferred (R5-1, option A), so this stays open but blocks nothing in M5.
12. Loops (§10.7): the loop header is a join. Moving or freeing an outer `Owned` owner in the body without reassigning on every path back is E002 naming the back-edge and suggesting a fix; exits join by the ordinary rule; a loan that does not escape the iteration dies before the back-edge; a loan escaping into an outer borrow variable stays live across it and conflicts on the next iteration (E001). **Decided (R3-9):** E304, provisional code; spec change logged.
13. By-value `match`/destructuring (Q124): a guard sees by-value bindings only as shared borrows of the scrutinee parts, moves and drops of unbound owner parts happen only after the guard succeeds, unbound parts drop in reverse field order at arm start; a guard that moves, frees or drops is E002, one that forms `^` on a binding is E001.

### Borrows, regions, lifetimes (parent 17)

14. Loans (§10.4): `&pi` Shared, `^pi` Mut; formation and access checked against the live loan set by the 6x2 conflict matrix (each cell has a test); E001 for conflicts, E003 for writes and `self: mut` calls through `ref`/`dyn_ref`; `^g` on `gc(T)` is E001; deref-borrow of `own`/`gc` (§7.2, Q122); reborrow of `mut(a, T)` adds a loan on `*m` with `b <= a` (shared reborrow permits reads, forbids writes; exclusive reborrow freezes `m`).
15. Lifetimes inside bodies are sets of SIR points (§10.5) solved as NLL regions: one region variable per region slot of every local type, a fixed point over outlives constraints, a loan live at point P iff P is in its region and reachable from its creation inside the region. Liveness is use-liveness plus drop-liveness (a drop uses the borrows of types whose `Drop` satisfaction can observe them). There is no second solver: the main solve records, per region variable, the constraint that first added each element (first-cause bookkeeping), and diagnostics print constraint chains from it.
16. Named lifetimes, outlives and variance (§10.6): every lifetime parameter is a universal region containing the whole body; declared bounds (`b: lifetime + a`) and implied bounds of parameter types are assumptions; constraints are generated for every flow (assignment, argument, store, return, capture) with the variance table of §10.6 (`ref`/`slice`/`str`/`dyn_ref` covariant; `dyn_own(R + a)` covariant in `a`; `mut`/`slice_mut`/`dyn_mut` covariant in the lifetime, invariant in `T`; `ptr` invariant; function types contravariant in parameters; struct/enum variance computed from fields, invariant for interior-mutability types). Rejected: **E010** (a returned value needs a relation between named lifetimes the bounds do not give; names both lifetimes and suggests the bound), **E017** (borrow of a local or of a body-local region reaches a result or a place outliving the body, or outlives its source's `StorageDead`), **E001** (storing a local borrow through a `mut` parameter, §10.6 "Storing borrows through parameters").
17. Implicit lifetime arguments (Q76): lifetime parameters are never passed; each call instantiates them with fresh region variables solved from the argument and result types and the callee's bounds (which are obligations at the call). Elision (§10.6): fresh lifetime per elided slot in parameters (also inside aggregates), result elision from the only borrow parameter or from `self`, else **E010** with a suggestion. The same rules apply to every requirement operation (Q154) and a satisfaction's bound function must equal the elided requirement signature up to renaming (E300). M5 is the only owner of elision and of this comparison (review R3): M4 stores `RG_ELIDED` and hands over the (operation signature, bound function) pairs through `sat_pairs`. **Decided:** M5 owns elision and the comparison (review R3); M4 only hands over `sat_pairs`.
18. Two-phase borrows (§7.5, Q81, §10.4): receiver adjustment `^c`, the `^x` of the `get_mut`/`set` desugaring, and the implicit reborrow of an exclusive view argument (Q77) are reserved where formed (checked as Shared) and activated at the call terminator (checked as `^pi`). `v.push(v.len)` and `a[i] = a.len` are accepted; `v.push(v.pop())`, `v.push(&v[0])` are E001. A written `^x` is active at once. **Decided (R5-1, option A):** M5 provides `BodyFacts` only; no CFG or certificate section.
19. Reborrows through `Deref` (Q155): `&g`/`^g` on a place whose type satisfies `Deref`/`DerefMut` are the calls `deref`/`deref_mut` with the loan on `g` carried by the result lifetime; `g` cannot be moved, dropped or reassigned while a derived borrow lives (E001); `^g` needs a `var` root and `DerefMut`. Implicit reborrow of an exclusive view passed directly as a call argument (§10.2, Q77) freezes the source for the call or as long as the result carries the region; elsewhere the exclusive view moves.
20. Closures (§10.6, §7.6): `ref(a, f)`/`mut(a, f)` stack closures hold Shared/Mut loans with lifetime `a`; a `mut` closure cannot be aliased or called re-entrantly (E001); `own`/`gc` closures move captures; a captured borrow that escapes is **E014**.
21. Globals (Q143, E401, §10.9): a `PB_GLOBAL` place indexes `SirBody.globals` (`SirGlobal`: declaration, `var` or `const`, type), which gives E401, E003 and the `static` lifetime of `&G`; a place rooted at a `var` global is never in the loan table; a top-level `const` has lifetime `static` (`&G: ref(static, T)`); writes to static data outside `unsafe` are E003; an overwriting assignment to a `var` global drops the old value; globals are never dropped at exit; every read, write or borrow of a `var` global outside `unsafe` is **E401**.
22. GC roots (§11.4): `gc(T)` where `T` needs a drop is **E013**; an arena `alloc`/`alloc_slice` of a type that needs a drop is **E320**, of a GC-carrying type **E013**; `free` of a `gc` value is E012; `box`/`box_zeroed` of a GC-carrying type and the matching `free`/drop are marked `traced` in SIR so M6 picks the traced allocation and release.
23. `Send`/`Sync` (concurrency.md §3): the structural table (every row) is implemented as data; `unsafe satisfy Send/Sync` of library types is honoured; at every `IN_TASK_START` call (M9's `start`/`spawn`) every moved value, every captured borrow and the task result are checked and a violation is **E304** naming value, type and missing requirement; a top-level `const` must be `Sync` (E304, provisional code accepted by R3-9). E304 is M5's only (M9 adds no Send/Sync check).

### Unsafe boundary (parent 18)

24. After the borrow check and before laws (spec step 6): **E400** for an unsafe operation outside `unsafe` (raw-pointer deref, pointer arithmetic, pointer-to-borrow conversion, union field read, `get_unchecked`, `volatile_*`, `asm`) and for a call of an `unsafe`/foreign function outside `unsafe`; the body of an `unsafe fn` is not an unsafe region (§12.2). **E401** as in 21. **E403** for `goto` outside `unsafe`, into the scope of an owner or `defer`, or backward over an owner declaration or `defer` of the label's block. **E407** for `setjmp` outside the C99 positions (errors.md §5) and for an owner local or `defer` in a function that calls `setjmp`.

### Interfaces to the rest of the pipeline

25. `safec --dump-sir` prints the elaborated SIR of each function in the format of `docs/sir.md`; output is deterministic (same input, same bytes) and used by `// dump: sir` goldens. `--explain-drops` and `--dump-facts` print the drop list and the M7 event list.
26. `BodyFacts` (Interfaces) gives M7, per SIR point: the Mut-loan creation events (two-phase counted at activation), borrow-to-raw-pointer events, assignments with their root, `unsafe` region entry/exit; plus `State[P]`, the live loan set `L[P]`, and for each loop header the roots assigned or Mut-loaned anywhere in the loop (C.3a loop-entry invalidation). `FEV_MUT_LOAN` is emitted for every Mut loan, including closure captures and `IN_TASK_START` captures (C.3a rule 2). States and loan sets are stored per block entry and replayed to a point on query, not stored per point. Terminators carry the HIR condition node (`cond`, `cond_whole`) and edge, and every origin carries the `HirExpr *` itself (`SirOrigin.hexpr`), so M7 can form facts even for synthetic M3 nodes that share a NodeId.
27. The conformance suites pass under `make -C compiler test`: the ported prototype tests (`moves` 6, `matchb` 4, `review6` borrow subset 11 plus 5 unsafe-boundary, `q41` borrow subset 12) and the new suites of stage M5e. Every test carries `// q: Qnnn` rows; `tests/qrows.d/m5.txt` lists `Qn due M5` for Q36, Q37, Q41-Q43, Q75-Q79, Q81, Q82, Q84, Q86, Q122, Q124, Q133, Q137, Q140, Q143, Q149, Q154, Q155 (and `due M9`/`due M6` for rows only observable later), and `make -C compiler qcheck STRICT=1 DUE=M5` passes.
28. Robustness: no fixed per-function limits (the prototype's 64 names); a generated body of 5,000 statements and 400 locals checks in under 2 s without sanitizers (`test_chk_stress`); no leaks or sanitizer reports; diagnostics deterministic and sorted by `diags_print`.
29. `compiler/docs/sir.md` documents SIR, the point model, region inference, the ownership dataflow, the diagnostic classification table and the dump format (parent Decision 3).
30. Extension by registration, not weak symbols (decision R2-9): `bld_register_ext(kind, fn)` gives the lowering of a HIR extension kind (`HK_EXT_BASE`+k, M9 and M10); `check_register_pass(name, fn, after)` adds a checker pass at a named position. M5's own hooks into M4 are installed by its `borrowck` plugin at session init (`gen_set_hooks(gen_ctx(sema), ...)`).
31. `SirUnit` (sir.h) holds a unit's bodies and their `BodyFacts`; `check_unit` fills it (M6 `lower_unit`, M7 `proof_run_unit`). `DK_TEST` bodies are built and checked only when `HirUnit.test_mode` is set (M10's test mode); otherwise they are skipped. `sir_build_body` lowers one body without the borrow passes (build, verify, `moves_run`, `elab_run`; diagnostics suppressed) for imported generic bodies that M6 instantiates.
32. **`Held` (Q205).** `Held(a, T)` (M3 `ADF_HELD`, `STK_HELD` in the `TyView`) is treated as `mut(a, T)` by the borrow checker: one slot with the variance of `mut`'s lifetime (covariant in `a`, invariant in `T`), an exclusive loan region for every value that holds one, and no drop. A struct that holds a `slice_mut` view plus `Held` behaves for loans as if it held `mut(a, T)` (the disjoint tensor views of `spec/examples/tensor.sc`).
33. **Unsafe operations added by Q202 and Q204.** The unchecked `vec` load and store (`IN_VEC_LOAD_UNCHECKED`, `IN_VEC_STORE_UNCHECKED`, flag `IF_UNSAFE`) are E400 outside `unsafe`. A call of a function whose `HirDef.attrs` names `target_features(...)` is E400 outside `unsafe` unless the selected target's feature list (M2's `TargetCfg.features`, added by M6a, already transitively merged via M3e → M2e → M6a) contains every listed feature, or the caller itself is declared with a superset of them. Lane-wise `vec` arithmetic is ordinary `SO_*` operations on `vec` types; the other built-in `vec`/`mask` methods are `IN_VEC_METHOD` calls (the builder lowers M3's built-in method calls to them, M6 lowers them to C).
34. Due rows: `Q205 due M5` in `tests/qrows.d/m5.txt` (e60); the `vec` and `target_features` rows (Q202, Q204) are M3's and M6's, M5's tests carry their `// q:` tags.

## Design / Approach

### Position in the pipeline

```
typed HIR (M2-M4) ──sir_build_fn──▶ SirBody (raw: unconditional drops)
   verify
   diverge_run   reachability, unreachable_code lint, E019
   moves_run     ownership dataflow, E002/E012           ──┐ OwnInfo
   elab_run      static drops at joins; delete no-op drops; renumber points (sir_number)
   verify
   regions_run   region vars, liveness, constraints, solve, loan scope
   conflict_run  access vs loans (matrix), escape/universal checks, E001/E003/E010/E014/E017
   unsafe_run    E400 E401 E407        sendsync_run  E304 (IN_TASK_START)   gcroots_run  E012 E013 E320
   registered    passes added with check_register_pass (none in M5)
   facts_build   BodyFacts for M7
   (dump_sir / explain_drops)
```

The `borrowck` Stage row runs after M4's `generics` row, so the M4 tables and the Send/Sync hook are in place. One function = one `check_fn` call. Closure bodies are children of their parent body and are checked recursively with the parent's loans visible as upvar types. Ownership errors do not stop the borrow pass (the prototype's `err_free_while_borrowed` expects E001 and E002 together); build errors do. Duplicate E002 per (local, move site) is suppressed.

### Why SIR and not HIR

HIR keeps source structure (expression trees, sugar already desugared). The borrow rules need exit edges, join points, evaluation order and per-point state, and M6 needs the same drop points. One form computed once avoids the checker and the emitter disagreeing (prototype-results.md "Review response" item 2). SIR stays generic: types are `SirTy` (an M3 `Type *`); regions are not in SIR but in the checker's side tables.

### SIR in brief (full definition in Interfaces and `docs/sir.md`)

- **Locals** `_0` return slot, `_1.._n` arguments, then named bindings and temps. Each carries type, name, flags (arg, ret, `var`, temp, owner, needs-drop, copy, exclusive-view, GC-carrying, upvar) computed once by `sir_classify_locals` from the `TyView`.
- **Statements:** `ASSIGN place = rvalue`, `STORAGE_LIVE/DEAD`, `DROP place kind`, `FREE place`, `CONSUME place` (end of a by-value destructure), `DEFER_ARM id` (marker), `UNSAFE_BEGIN/END`. Every statement carries an origin (position, HIR id, the `HirExpr *` itself, optional defer copy id) and an `in_unsafe` bit. The kind set is closed: later milestones add intrinsic rows (`intrin.def`), not statement or terminator kinds.
- **Rvalues:** `USE`, `REF shared|mut|mut_two_phase place loan`, `UNARY`, `BINARY`, `CAST` (numeric, borrow-to-raw, raw-to-borrow, dyn coercion), `AGG` (struct, tuple, array, variant), `BOX(op, traced)`, `LEN`, `DISCR`, `CLOSURE` (operands only: borrow captures are `REF` temps formed before it).
- **Intrinsics:** `CALL` with `CL_INTRINSIC` and an `IntrinId` from `src/sir/intrin.def` (an X-macro: name, flags). Rows: `free`, `drop`, `swap`, `replace`, `take`, `box`, `box_zeroed`, `trap`, `unreachable`, `longjmp`, `setjmp`, `raw_ptr`, `gc.*`, `volatile_*`, `get_unchecked*`, and the concurrency rows of Requirement 9. Flags (`IF_DIVERGES`, `IF_UNSAFE`, `IF_SCOPE_ENTER`, `IF_SCOPE_ARG`, `IF_CAPTURES`, `IF_BARRIER`, `IF_MAY_BLOCK`) are all the passes look at.
- **Terminators:** `GOTO`, `SWITCH` (with origin kind if/while/cfor/match/for, the HIR id of the tested sub-condition, and `cond_whole`, the HIR id of the whole written condition, so a short-circuit `a && b` lowered into two `SWITCH`es still names `a && b` for M7), `CALL` (target `SIR_NONE` for a diverging call; `activate[]` lists the two-phase loans activated at it), `RETURN`, `TRAP` (explicit message or unreachable). Implicit run-time checks (bounds, overflow, division, shift) are not edges: a trap has no successor and no drop points, so omitting them changes no ownership or loan fact; M6 emits them from the rvalue kinds.
- **Points.** `sir_number` assigns each statement and each terminator a `SirPt`, per block consecutively; elaboration renumbers, so every later pass and M7 see the final numbering. Regions and loan sets are bitsets over points.
- **Drop kinds:** scope end, temp end, overwrite (Q43), explicit `drop(x)`, inserted at a join (Q82), unbound part of a destructure (Q124). The builder emits a drop for every needs-drop local at every exit it knows; elaboration decides which are real.

### Builder rules (HIR construct to SIR)

| HIR | SIR |
|---|---|
| value expression | operand: constant, or `copy`/`move` of a place; non-place values go into a temp registered in the current temp scope |
| `&p`/`^p` (M3 `HK_BORROW_CORE` with its `origin`) | `REF` with a fresh loan; `BO_USER` is active at once; `BO_RECV`, `BO_INDEX`, `BO_ARG_REBORROW` are two-phase; `BO_DEREF_CALL` (Q155) is a call of `deref`/`deref_mut` on an explicit borrow; an `HK_REQCALL` with `RQ_USER_WRITTEN` is a written call and forms no two-phase loan |
| call | operands left to right, then `CALL`; two-phase loans formed for this call are listed in `activate[]`; a callee marked `diverges`/`trap`/`unreachable`/`longjmp` gets target `SIR_NONE` |
| `x = e`, `x op= e` | evaluate place operands, `e`, any place-forming call, `DROP overwrite` (needs-drop types), `ASSIGN` |
| `if` / `while` / `for` (desugared, built-in range/element forms) | `SWITCH` with origin; condition temps dropped before the branch; literal `true` condition has no false edge |
| `a && b`, `a \|\| b` in a condition | one `SWITCH` per operand (short-circuit edges); every one carries `cond_whole` = the outermost written condition, `cond` = its own operand |
| `match` | decision on the scrutinee place; arms with guards bind shared borrows first, then move/borrow bindings, drop unbound parts, `CONSUME` |
| `break`/`continue`/`return`/`?`/`goto` | exit sequence for the scopes left (drops, `defer` copies, storage-dead), then `GOTO`/`RETURN` |
| `defer` | `DEFER_ARM` marker; body re-lowered on each exit edge through the scope, `defer (e)` behind a tag `SWITCH` |
| block with tail | tail evaluated into the block result temp, then scope exit; tail temps belong to the enclosing statement (language §8.2, §7.5) |
| closure literal | capture analysis; one `REF` into a temp per borrow capture; `CLOSURE` rvalue taking temps and by-value captures by move; child body |
| HIR extension kind (`>= HK_EXT_BASE`) | the function registered with `bld_register_ext` (M9: intrinsic calls and `bld_scope_pre_exit`; M10: list/map literals); an unregistered kind is an internal error |
| `unsafe {}` | `UNSAFE_BEGIN/END` and `in_unsafe` bits on enclosed statements |

### Ownership dataflow and drop elaboration

State lattice per owned local: `Owned`, `Freed` below `Moved`; join per §10.7 (`Owned+Freed = Moved`). Unreachable predecessors do not contribute. The transfer function treats: operand `move` of a whole local as Owned to Moved; `ST_FREE`/explicit drop as to Freed; assignment to a whole local as to Owned (initialisation, no drop if it was Moved/Freed); `CONSUME` as to Moved. A move whose place is a field, element or deref is E002 except inside a destructure sequence flagged by the builder. Fixed point over RPO; loop headers converge because the lattice is finite. After convergence, `elab` compares each incoming edge state with the join state: an `Owned` edge into a `Moved` join gets a drop (critical edges are split first), every `ST_DROP` whose local is not `Owned` at that point is deleted, and the body is renumbered. The loop-header rule needs no special case: entry `Owned`, back-edge `Moved` makes the join `Moved`, the entry edge receives the drop and the body's use is E002 with the back-edge named from the provenance recorded in the state (move site per local, kept as a side field, not part of the lattice).

### Region inference (to be copied into `docs/sir.md`)

1. **Slots.** The `TyView` lists the region occurrences of a type in a canonical order (`ty_slots`), each with its variance. Two types that differ only in regions have the same slot sequence. Each local gets one region variable per slot occurrence (`regvars.c`). M3 stores every body region as `RG_ELIDED`, so there is no inference-region sharing and no `RK_INFER` slot kind; an `RG_NAMED` slot maps to the universal variable of its lifetime parameter.
2. **Universal regions.** Variable 0 is `static` (contains every point and every end marker). Each named lifetime parameter `U` of the function is a variable containing every point of the body, its own end marker `end(U)`, and `end(V)` for each `V` it is declared (or implied) to outlive, through the transitive closure of `bound` and `implied`.
3. **Liveness constraints.** For each local `x` and point `P` where `x` is use-live (backward dataflow on locals, `liveness.c`), `P` is added to every slot region of `x`. Where `x` is only drop-live (a later `DROP x`), `P` is added to the slots selected by `drop_slots(ty)`: the lifetime parameters of types with a `Drop` satisfaction, recursively through fields and arguments; leaf borrows (`ref`, `mut`, slices, `str`) are not drop-live, so `Vec(ref(a, T))` does not keep its elements' borrows alive at scope end.
4. **Outlives constraints** `A: B` (region(A) contains region(B)): for `dst = src` of a `USE`, per slot `src: dst` (covariant), both ways (invariant), reversed (contravariant); for `dst = &place`, a fresh loan region `rl` with `rl: dst_slot0`, and for a reborrow through `*m` with `m: mut(a, T)` also `a: rl`; for a call, `sig_instantiate` gives fresh variables for the callee's lifetime parameters and the slots of the callee's type arguments, arguments flow into parameter slots, the result flows out of return slots, callee bounds become constraints with a recorded obligation for diagnostics; for `RETURN`, `_0` slots against the universal regions of the result type; for `RV_CLOSURE`, each capture temp's loan region against the closure value's slots; `IN_SCOPE_ENTER` creates one region variable per scope (contains the points of the scope), and for an `IN_TASK_START` call each capture loan region must contain that scope region; for an `SCK_DYN` cast, each `DynOutlives` obligation M4 records for the coercion (`gen_dyn_obligations`) gives `payload: a` for `dyn_own(R + a)`.
5. **Solve.** Fixed point by worklist: `value[longer] |= value[shorter]` until stable; region values are bitsets over `points + universal end markers`. Complexity is `O(constraints x words)` per iteration; constraints are deduplicated and strongly connected components are collapsed if the stress test requires it.
6. **Universal check.** After solving, for each universal `U`, every `end(V)` in `value[U]` must be justified by the declared closure; otherwise E010 (both named) with the shortest constraint chain from the location-insensitive pass. A loan whose region contains `end(U)` for a universal region and whose borrowed place is a local (or a body-local region) is E017, or E001 if the first universal-reaching constraint is a store through a `mut` parameter (flow reason on the constraint), E014 if the loan is a closure capture.
7. **Loans in scope.** Forward dataflow over loan bitsets: a loan is generated at its `REF` and survives to a point only if that point is in its region and reachable from the creation without leaving the region (this is what makes `r = &a; use(r); r = &b; ^a; use(r)` accepted: `r` is not live between the first use and the reassignment). A loan is killed when a prefix of its place that goes through a deref of a non-owner pointer is assigned. A parallel bitset records activation of two-phase loans: set at the call terminator that lists the loan; before it the loan is treated as Shared. Loan points (`SirLoanInfo.reserve`, `activate`) are computed in `loanflow_compute` from the final numbering (after elaboration's `sir_number`); the builder does not record points.
8. **Conflicts.** For each statement or terminator, `access.c` lists the place accesses (read, write, move, free, shared borrow, exclusive borrow, scope-end drop) and `conflict.c` checks them against the loans in scope that overlap, by the matrix of §10.4. A reserved loan's own activation is checked as `^pi` against all other in-scope overlapping loans, including a shared borrow of `pi` passed as another argument (used at the call, hence live there). The loan being accessed through (`*r` where `r = ^x`) is on `x`, not on `r`, so accesses through `r` are not conflicts; reborrows add loans on `*r`.
9. **Diagnostics pass.** The location-insensitive pass keeps, for each variable, the constraint that first put an element in its value, so a notes chain "borrow of `x` created here, flows into `r` here, used here" can be printed without a second solver.

### Diagnostic classification (to be copied into `docs/sir.md`)

| Situation | Code |
|---|---|
| access conflicts with a live loan (matrix) | E001; E015 when the access is a growth call (a row of `tab/growth.def`: qualified `unit.Type.method` names of `std/vec` and `std/map`, which M4's test stubs also use) and the loan an element borrow |
| `^g` on `gc(T)`; `^pi` on a `const` place or write to one; borrow stored through `mut` parameter; borrow of a field of a `pragma(packed)` struct | E001 (the `const` write and packed-field cases are provisional codes, R3-9) |
| write or `self: mut` call through `ref`/`dyn_ref`; write to static data outside `unsafe` | E003 |
| use of moved/freed; field, element, deref, borrowed move; guard moves a binding | E002 |
| missing, ambiguous or unsound lifetime; needs unstated outlives; borrow of temp outliving its scope | E010 |
| `free` of non-`own` or of `gc`/`ref`/`mut`/`ptr` | E012 |
| `gc(T)` with owner inside; GC-carrying type in an arena | E013 |
| closure outlives a captured borrow; borrow captured by `own`/`gc` closure | E014 |
| local borrow reaches result or outliving place; loan live at `StorageDead` of its source | E017 |
| `diverges` function may return | E019 |
| at `IN_TASK_START`: moved/captured value not `Send` (borrow not `Sync`); task result not `Send`; top-level `const` not `Sync` | E304 |
| unsafe operation or unsafe call outside `unsafe`; `var` global access outside `unsafe` | E400; E401 |
| `goto` rules; `setjmp` rules | E403; E407 |
| arena `alloc` of needs-drop type | E320 |

### The M7 event interface

`facts_build` scans the final SIR and, after the loan flow exists, attaches `State[P]` and `L[P]`. Events are keyed by `SirPt`, sorted, with a CSR index. A two-phase loan's event is at its activation point, which is the call terminator; the call's own `requires` is judged by M7 before that event's invalidation, as `borrow-checker.md` §10.12 phase 6 states. `FEV_RAW_EXPOSE` comes from `CAST borrow-to-raw` (`raw_ptr`, `as ptr(T)`) with the root of the borrowed place. `facts_loop_invalidated` returns, for a loop header block, the roots assigned or Mut-loaned anywhere in the loop body and step (computed from the natural loop of the back-edge, including elaboration-inserted edges). Condition provenance for fact formation is on `SWITCH` (`origin_kind`, `cond` and `cond_whole` HIR ids, `loop` id) and on every origin as `hexpr`; diverging calls, `break` and `continue` are visible as terminators with their HIR origin. `FEV_MUT_LOAN` events include closure-capture and `IN_TASK_START`-capture loans. Facts are stored per block entry and replayed to a point on query. M5 provides nothing else for certificates (decision R5-1).

### Handoff to M6 (invariants after `check_fn` succeeds)

- **I1.** Every `ST_DROP` is unconditional: the local is `Owned` there on every path. No drop flags are needed.
- **I2.** In a generic body the checker assumes an abstract `T` needs a drop (language §9.8); M6 elides drops of locals whose instantiated type needs none (`drop(x)` of such a value is a no-op move, §13.1).
- **I3.** `RV_BOX`, `ST_DROP` and `ST_FREE` of a GC-carrying owner carry `traced = 1`.
- **I4.** `ST_DROP` is of a whole place; M6 expands the glue (own `Drop`, then fields in reverse declaration order, arrays in reverse index order, Q41/Q137).
- **I5.** Trap and diverging-call terminators have no successors; no code may be emitted that continues after them, except the `sc_trap_unreachable()` of language §8.2.
- **I6.** `defer` bodies appear inlined on each exit; M6 does not re-run them.
- **I7.** Point numbering is final; a pass that edits blocks calls `sir_number` and `sir_verify`.

### Decisions made in this plan

- **D1. Adapter over the type layer.** SIR and the checker see types only through `TyView` (a vtable). Only `tyview_real.c` reads M3/M4 headers. Unit tests use a mock `TyView` with hand-built SIR (`tests/unit/sirfix.h`, also used by M9), so M5c and M5d can be written and tested without waiting for the front end to be complete in every corner.
- **D2. Stubs and one pass table.** Stage M5a creates `check_fn.c` with the final pass order and one stub file per later pass (`src/check/stub_*.c`). A later stage replaces a stub by deleting the stub file and creating the real file with the same function names in the same task. Stages M5b, M5c, M5d then touch disjoint files and can run at once.
- **D3. NLL, not Origins.** `borrow-checker.md` §10.12 phase 3 describes a forward `Origins[P](r)` dataflow. The decided design is NLL regions with loans in scope by reachability inside the region. The two agree on the documented example and on the "origins stored through a `mut` argument are not killed" rule (the stored loan's region is forced to contain a universal region). `BodyFacts` can derive `Origins[P]` later for the certificate; certificates are deferred (decision R5-1), so this stays an open question.
- **D4. No per-field ownership state.** The spec forbids partial moves (E002), so state is per root owner; field assignment drops the old field value only when the root is `Owned`.
- **D5. Defer by copying.** Each exit edge gets its own lowered copy of the `defer` body, as §10.12 phase 1 says, so path-dependent execution never needs a flag.
- **D6. Loops and joins use one rule.** No special loop-header code beyond diagnostic wording.
- **D7. Table-driven classification.** The Send/Sync table, the unsafe-operation list and the growth-method list are `.def` files included as X-macros (`src/check/tab/`), so rows are added without touching logic.
- **D8. Concurrency as intrinsic calls** (R3-10, R5-2). SIR kinds are closed; scope, task, join, cancel, sleep and checkpoint are `intrin.def` rows whose flags drive every pass. M9 needs no SIR, liveness, region, fact or dump hooks.
- **D9. Registration, not weak symbols** (R2-9). `bld_register_ext`, `check_register_pass` and the `borrowck` SemaPlugin (which calls M4's `gen_set_hooks`) are explicit calls made at session init.
- **D10. Abstract `T` holds no local borrow.** A type parameter has no body-local regions (only universal ones), so a generic body cannot store a local borrow in a `T` field (E017, or E001 through a `mut` parameter); recorded in `docs/sir.md` (c31) and tested in e48.

## Interfaces

### Headers owned by M5

All declarations below are written verbatim by scaffold tasks (a01-a03, b01, d01). Every enum and typedef carries a `Sir`/`S`-prefixed name so that `sir.h`, `tyview.h` and `sirbuild.h` compile together with M1's `tok.h`/`ast.h` (`TK_*`, `NK_*`, `Origin`), M2's `hir.h` (`DK_*`, `HX_*`), M3's `types.h`/`infer.h` (`TyKind`, `RegionKind`, `TY_*`, `RG_*`, `ConstKind`, `InferOrigin`) and M4's `reqs.h` (`RQ_*` flags); a01 adds a compile test that includes all of them in one file (`tests/unit/test_sir_hdrs.c`, a50).

`src/sir/bits.h` (header-only): `typedef struct { uint64_t *w; uint32_t n; } Bits;` with `bits_new(Arena*, n)`, `bits_set/clear/test`, `bits_or(dst, src) -> changed`, `bits_and_not`, `bits_copy`, `bits_eq`, `bits_count`, iteration `bits_next(const Bits*, from)`.

`src/sir/tyview.h`:
```c
typedef enum { STK_INT, STK_FLOAT, STK_BOOL, STK_CHAR, STK_VOID, STK_PLAIN_ENUM, STK_ENUM, STK_STRUCT, STK_UNION,
               STK_TUPLE, STK_ARRAY, STK_SLICE, STK_SLICE_MUT, STK_STR, STK_REF, STK_MUT, STK_OWN, STK_GC, STK_PTR,
               STK_FN, STK_CLOSURE_REF, STK_CLOSURE_MUT, STK_CLOSURE_OWN, STK_CLOSURE_GC,
               STK_DYN_REF, STK_DYN_MUT, STK_DYN_OWN, STK_PARAM, STK_SCOPE_TOKEN,
               STK_HELD /* Held(a, T): treated as STK_MUT for slots, variance and loans (Q205) */ } SirTyKind;
typedef enum { SV_CO, SV_CONTRA, SV_INV, SV_BIV } SirVariance;
typedef enum { SRK_STATIC, SRK_PARAM, SRK_ELIDED } SirRegionKind;      /* body regions are per-occurrence: no inference kind */
typedef struct { uint8_t kind; uint8_t var; uint32_t id; } SirSlot;     /* id: lifetime-parameter index (SRK_PARAM) */
typedef enum { SRQ_COPY, SRQ_DROP, SRQ_SEND, SRQ_SYNC, SRQ_DEREF, SRQ_DEREF_MUT, SRQ_ZEROABLE } SirReq;
typedef struct TyView {
    void *cx;                                          /* includes the body's where-environment */
    SirTyKind (*kind)(void *cx, SirTy t);
    uint32_t (*nargs)(void *cx, SirTy t);              /* pointee / element / tuple elems / type args */
    SirTy (*arg)(void *cx, SirTy t, uint32_t i);
    uint32_t (*nfields)(void *cx, SirTy t);            /* struct, union */
    SirTy (*field)(void *cx, SirTy t, uint32_t i);
    uint32_t (*nvariants)(void *cx, SirTy t);
    uint32_t (*nvfields)(void *cx, SirTy t, uint32_t v);
    SirTy (*vfield)(void *cx, SirTy t, uint32_t v, uint32_t i);
    bool (*is_copy)(void *cx, SirTy t);                /* Q77 list, no_copy (Q184), where Copy(T) */
    bool (*needs_drop)(void *cx, SirTy t);             /* §9.8: own, Drop, aggregate; abstract T: true unless Copy */
    bool (*has_drop_sat)(void *cx, SirTy t);           /* direct Drop satisfaction of this head */
    bool (*gc_carrying)(void *cx, SirTy t);
    bool (*interior_mut)(void *cx, SirTy t);          /* closed list of §7.2 */
    bool (*sat)(void *cx, SirTy t, SirReq r);          /* satisfaction incl. where-env (M4 req_resolve / req_builtin); Send/Sync: explicit `unsafe satisfy` only */
    uint32_t (*slots)(void *cx, SirTy t, SirSlot *out, uint32_t cap);        /* canonical order; M5c */
    uint32_t (*drop_slots)(void *cx, SirTy t, uint8_t *mask, uint32_t cap);  /* 1 = drop-live slot; M5c */
    void (*print)(void *cx, SirTy t, FILE *out);
} TyView;
const TyView *tyview_real(struct CheckCx *cx, const HirItem *fn);   /* a15; slots, drop_slots wired by c30 */
```

`src/sir/intrin.h` and `src/sir/intrin.def` (X-macro `IN(name, id, flags)`; M5 owns the file and every row, including the concurrency rows M9 lowers to):
```c
typedef enum { IF_DIVERGES = 1, IF_UNSAFE = 2, IF_SCOPE_ENTER = 4, IF_SCOPE_ARG = 8, IF_CAPTURES = 16,
               IF_BARRIER = 32, IF_MAY_BLOCK = 64, IF_FREES = 128, IF_ALLOCS = 256 } IntrinFlag;
typedef enum {
#define IN(n, id, f) id,
#include "sir/intrin.def"
#undef IN
    IN_COUNT } IntrinId;
/* rows: IN_FREE IN_DROP IN_SWAP IN_REPLACE IN_TAKE IN_BOX IN_BOX_ZEROED IN_TRAP IN_UNREACHABLE IN_LONGJMP IN_SETJMP
         IN_RAW_PTR IN_GC_* IN_VOLATILE_* IN_GET_UNCHECKED*
         IN_SCOPE_ENTER (IF_SCOPE_ENTER)          IN_SCOPE_BARRIER (IF_SCOPE_ARG|IF_BARRIER|IF_MAY_BLOCK)
         IN_SCOPE_TAKE_ERR (IF_SCOPE_ARG)         IN_TASK_START (IF_SCOPE_ARG|IF_CAPTURES)
         IN_TASK_JOIN (IF_MAY_BLOCK)              IN_TASK_CANCEL ()
         IN_CHECKPOINT (IF_MAY_BLOCK)             IN_SLEEP (IF_MAY_BLOCK)
         IN_SELECT (IF_SCOPE_ARG|IF_MAY_BLOCK)    (M9's select)
         IN_ASM (IF_UNSAFE)                       (M6's asm statement; operands are uses)
         IN_VEC_METHOD ()                         (M3's built-in vec/mask methods; operand 0 is M3's method id, Q202)
         IN_VEC_LOAD_UNCHECKED (IF_UNSAFE)        IN_VEC_STORE_UNCHECKED (IF_UNSAFE) */
uint32_t    intrin_flags(IntrinId);
const char *intrin_name(IntrinId);
IntrinId    intrin_by_name(const char *unit_qualified_name);   /* the prelude/std names M2 and M9 resolve to; IN_COUNT if none.
                                                                  Maps the prelude Task.join -> IN_TASK_JOIN, Task.cancel -> IN_TASK_CANCEL,
                                                                  sleep -> IN_SLEEP, checkpoint -> IN_CHECKPOINT (declared by M4's prelude). */
```

`src/sir/sir.h`:
```c
typedef const struct Type *SirTy;                 /* sema/types.h, M3 */
typedef uint32_t SirLocal, SirBlock, SirPt, SirLoan, HirId;   /* HirId = M1 NodeId of the HIR node's `ast` (M2 has no dense HIR id); synthetic M3 nodes use the NodeId of their nearest source ancestor */
#define SIR_NONE 0xFFFFFFFFu

typedef struct { Pos pos; HirId hir; const struct HirExpr *hexpr; uint32_t defer; uint8_t edge; } SirOrigin;  /* hexpr: the node itself (synthetic M3 nodes share a NodeId); defer: copy id or SIR_NONE */

typedef enum { PJ_FIELD, PJ_INDEX, PJ_DEREF, PJ_DOWNCAST } ProjKind;
typedef struct { uint8_t kind; uint32_t idx; SirLocal key; SirTy ty; } SirProj;     /* idx: field/variant; key: index local */
typedef enum { PB_LOCAL, PB_GLOBAL } PlaceBase;
typedef struct { uint8_t base; uint32_t id; uint32_t nproj; const SirProj *proj; } SirPlace;

typedef enum { SO_COPY, SO_MOVE, SO_CONST } SirOpKind;
enum { SOF_DESTRUCT = 1, SOF_REBORROW = 2 };       /* part move inside a consuming destructure; implicit reborrow of an exclusive view */
typedef struct { uint8_t kind, flags; SirPlace place; SirTy ty; SirConst k; } SirOperand;

typedef enum { SB_SHARED, SB_MUT, SB_MUT_2PHASE } SirBorrowKind;
typedef enum { SCK_NUMERIC, SCK_BORROW_TO_RAW, SCK_RAW_TO_BORROW, SCK_DYN, SCK_OTHER } SirCastKind;
typedef enum { SAG_STRUCT, SAG_TUPLE, SAG_ARRAY, SAG_VARIANT } SirAggKind;
typedef enum { RV_USE, RV_REF, RV_UNARY, RV_BINARY, RV_CAST, RV_AGG, RV_BOX, RV_LEN, RV_DISCR, RV_CLOSURE } RvKind;
typedef struct {
    uint8_t kind; uint8_t sub;                     /* SirBorrowKind / op / SirCastKind / SirAggKind */
    SirTy ty; uint32_t n; const SirOperand *ops;   /* operands (AGG, BINARY; CLOSURE: capture temps and by-value captures, all moved) */
    SirPlace place; SirLoan loan;                  /* REF, LEN, DISCR */
    uint8_t traced;                                /* BOX */
    uint32_t closure;                              /* CLOSURE: index into SirBody.closures */
} SirRvalue;

typedef enum { ST_ASSIGN, ST_STORAGE_LIVE, ST_STORAGE_DEAD, ST_DROP, ST_FREE, ST_CONSUME, ST_DEFER_ARM,
               ST_UNSAFE_BEGIN, ST_UNSAFE_END } SirStmtKind;              /* closed: no extension range */
typedef enum { DROP_SCOPE, DROP_TEMP, DROP_OVERWRITE, DROP_EXPLICIT, DROP_INSERTED, DROP_UNBOUND } SirDropKind;
typedef struct SirStmt {
    uint8_t kind, flags; SirOrigin org;            /* flags: SF_UNSAFE */
    union { struct { SirPlace dst; SirRvalue rv; } assign;
            struct { SirPlace place; uint8_t dk; } drop;
            SirPlace place; SirLocal local; uint32_t id; } u;
} SirStmt;

typedef enum { TM_GOTO, TM_SWITCH, TM_CALL, TM_RETURN, TM_TRAP } SirTermKind;   /* closed */
typedef enum { SW_IF, SW_WHILE, SW_CFOR, SW_MATCH, SW_FOR_ITER, SW_DEFER_ERR, SW_OTHER } SwitchOrigin;
typedef struct { int64_t value; SirBlock target; } SirCase;
typedef enum { CL_FN, CL_INDIRECT, CL_INTRINSIC } SirCalleeKind;
typedef struct { uint8_t kind; HirId decl; const struct HirDef *def; struct SirSig *sig; uint32_t ntargs; const SirTy *targs;
                 SirOperand fnval; uint16_t intrinsic; uint8_t is_unsafe, diverges; } SirCallee;   /* intrinsic: IntrinId */
typedef struct SirTerm {
    uint8_t kind, flags; SirOrigin org;
    union {
        SirBlock go;
        struct { SirOperand discr; uint32_t ncase; const SirCase *cases; SirBlock otherwise;
                 uint8_t origin_kind; HirId cond; HirId cond_whole; uint32_t loop; } sw;  /* cond: this test; cond_whole: the whole source condition (same as cond unless inside && / ||) */
        struct { SirCallee callee; uint32_t nargs; const SirOperand *args; SirPlace dest; SirBlock target;
                 uint32_t nact; const SirLoan *act; } call;                 /* target SIR_NONE: diverging */
        struct { uint8_t trap_kind; SirOperand msg; } trap;
    } u;
} SirTerm;

typedef struct { uint32_t nstmt; SirStmt *stmt; SirTerm term; SirPt first; uint8_t flags; } SirBlockData;  /* BF_LOOP_HEADER, BF_INSERTED */
typedef struct { SirTy ty; Sym name; uint16_t flags; Pos pos; HirId bind; uint8_t scope_kind; } SirLocalDecl;
typedef struct { uint8_t kind, flavor, two_phase; SirPlace place; SirPt reserve, activate; SirOrigin org; } SirLoanInfo;  /* reserve/activate set by loanflow_compute after the final sir_number */
typedef struct { const struct HirDef *decl; Sym name; SirTy ty; uint8_t is_var; Pos pos; } SirGlobal;   /* PB_GLOBAL id indexes SirBody.globals */
typedef struct SirBody {
    Sym name; HirId decl; Pos pos; uint32_t flags;           /* BODY_UNSAFE_FN, BODY_DIVERGES, BODY_GENERIC, BODY_CLOSURE */
    uint32_t nlocals, nargs; SirLocalDecl *locals;           /* _0 = return slot, 1..nargs = arguments */
    uint32_t nblocks; SirBlockData *blocks; SirBlock entry;
    uint32_t nloans; SirLoanInfo *loans; uint32_t npoints;
    const struct SirSig *sig; const TyView *tv;
    uint32_t nglobals; SirGlobal *globals;
    uint32_t nclosures; struct SirBody **closures;
    uint32_t ndefers; const struct SirDeferInfo *defers;    /* site, block, exit edge kinds, for diagnostics */
    Arena *arena;
} SirBody;
/* local flags */  LF_ARG, LF_RET, LF_VAR, LF_TEMP, LF_OWNER, LF_NEEDS_DROP, LF_COPY, LF_EXCL_VIEW, LF_GC_CARRYING, LF_UPVAR
/* loan flavors */ LV_USER, LV_RECV, LV_INDEX, LV_ARG_REBORROW, LV_DEREF_CALL, LV_CAPTURE, LV_TASK_CAPTURE, LV_GUARD, LV_TEMP_BORROW
typedef struct SirUnit {
    const struct HirUnit *unit;
    uint32_t nbodies; SirBody **bodies;              /* top-level bodies; closures hang off their parent */
    struct BodyFacts **facts;                        /* parallel to bodies; NULL for bodies built by sir_build_body */
} SirUnit;

SirBody *sir_body_new(Arena *a, Sym name, HirId decl, Pos pos, const TyView *tv);
SirLocal sir_new_local(SirBody*, SirTy, Sym name, uint16_t flags, Pos);
SirBlock sir_new_block(SirBody*);
void     sir_push_stmt(SirBody*, SirBlock, SirStmt);
void     sir_set_term(SirBody*, SirBlock, SirTerm);
SirLoan  sir_new_loan(SirBody*, SirLoanInfo);
void     sir_classify_locals(SirBody*);                 /* sets LF_* from the TyView */
uint32_t sir_number(SirBody*);                          /* assigns first/npoints; returns npoints */
uint32_t sir_succs(const SirBody*, SirBlock, SirBlock out[]);          /* cfg.c; out has room for ncase+1 */
void     sir_preds(const SirBody*, uint32_t **first, SirBlock **list); /* CSR */
void     sir_rpo(const SirBody*, SirBlock *order, uint32_t *n);
void     sir_mark_loop_headers(SirBody*);               /* back edges by DFS; sets BF_LOOP_HEADER */
SirPlace sir_place_local(SirBody*, SirLocal);
SirPlace sir_place_proj(SirBody*, SirPlace, SirProj);
SirLocal sir_place_root(const SirPlace*);
bool     place_overlaps(const SirPlace *a, const SirPlace *b);  /* prefix relation, index collapsed */
bool     place_through_deref(const SirPlace*, const TyView*, uint32_t *first_deref);
int      sir_verify(const SirBody*, FILE *err);         /* 0 ok; prints each problem */
void     sir_dump(FILE*, const SirBody*);               /* docs/sir.md format */
```

`src/sir/sirbuild.h` (written completely by a02, so the code-2 builder tasks share one primitive layer; `build_core.c` (a19) implements the primitives, `build_expr.c` (a35) owns the dispatcher):
```c
typedef enum { BS_BLOCK, BS_LOOP, BS_FN, BS_STMT_TEMP, BS_COND_TEMP, BS_MATCH_TEMP, BS_DEFER_COPY } BldScopeKind;
typedef enum { BX_FALL, BX_BREAK, BX_CONTINUE, BX_RETURN, BX_TRY, BX_GOTO } BldExitKind;
typedef enum { BA_VALUE, BA_SHARED, BA_EXCL } BldAccess;
typedef struct BldScope {
    uint8_t kind; HirId label; SirBlock brk, cont;          /* BS_LOOP targets */
    VEC(SirLocal) owners; VEC(SirLocal) temps;              /* reverse order = drop order */
    VEC(const struct HirBlock *) defers; VEC(const struct HirExpr *) pre_exit;
    uint32_t first_local;
} BldScope;
typedef struct Bld {
    Arena *a; struct CheckCx *cx; SirBody *body; const TyView *tv; Diags *diags;
    SirBlock cur;                                           /* SIR_NONE after a terminator: following code is unreachable */
    VEC(BldScope) scopes;
    Map *locals;                                            /* const HirDef * (DK_LOCAL/DK_PARAM) -> SirLocal */
    Map *labels;                                            /* label HirId -> scope depth (goto: M5d) */
    uint32_t next_defer_copy;
} Bld;
typedef void (*BldExtFn)(Bld*, const struct HirExpr*, SirPlace *dst);   /* dst NULL: value discarded */

/* build_core.c (a19): primitives */
SirBlock  bld_new_block(Bld*);
void      bld_set_cur(Bld*, SirBlock);
void      bld_emit(Bld*, SirStmt);                 /* appends to cur; no-op when cur == SIR_NONE */
void      bld_term(Bld*, SirTerm);                 /* sets cur's terminator, cur = SIR_NONE */
void      bld_goto(Bld*, SirBlock);
void      bld_switch(Bld*, SirOperand discr, const SirCase*, uint32_t n, SirBlock otherwise, uint8_t origin_kind,
                     HirId cond, HirId cond_whole, uint32_t loop);
SirOrigin bld_origin(Bld*, const struct HirExpr*);  /* pos, NodeId, hexpr, current defer copy */
SirLocal  bld_local_of(Bld*, const struct HirDef*);   /* creates on first use */
BldScope *bld_scope_top(Bld*);
BldScope *bld_loop_find(Bld*, HirId label);          /* innermost loop if label == SIR_NONE */
/* build_expr.c (a35): dispatch over M2 HX_*/HS_* and M3 core kinds; extension table */
void      bld_expr(Bld*, const struct HirExpr*, SirPlace *dst);
void      bld_stmt(Bld*, const struct HirStmt*);
void      bld_block(Bld*, const struct HirBlock*, SirPlace *dst);
void      bld_register_ext(uint32_t hir_kind, BldExtFn);   /* HK_EXT_BASE.. (M9, M10); explicit, called at session init */
/* build_fn.c (a34) */
SirBody  *sir_build_fn(struct CheckCx *cx, const struct HirDef *fn);
/* build_scope.c (a20) */
void      bld_scope_push(Bld*, BldScopeKind, HirId label);
void      bld_scope_pop(Bld*);                             /* emits the fall-through exit sequence */
SirLocal  bld_temp(Bld*, SirTy, const struct HirExpr *at);
void      bld_reg_owner(Bld*, SirLocal);
void      bld_reg_defer(Bld*, const struct HirBlock *body, HirId id);
void      bld_exit(Bld*, uint32_t to_depth, BldExitKind);  /* exit sequence for every scope left */
void      bld_scope_pre_exit(Bld*, const struct HirExpr *call);   /* M9 scope barrier: runs before the scope's defers and drops */
/* build_place.c (a21) */   SirPlace   bld_place(Bld*, const struct HirExpr*, BldAccess);
/* build_operand.c (a22) */ SirOperand bld_operand(Bld*, const struct HirExpr*); void bld_expr_into(Bld*, const struct HirExpr*, SirPlace dst);
/* build_borrow.c (a23) */  SirOperand bld_borrow(Bld*, const struct HirExpr *borrow);   /* M3 HK_BORROW_CORE.origin -> loan flavour, two-phase */
/* build_call.c (a24) */    void bld_call(Bld*, const struct HirExpr *call, SirPlace dest);   /* intrinsics through intrin_by_name */
/* build_assign.c (a25) */  void bld_assign(Bld*, const struct HirStmt*);
/* build_if.c build_loop.c build_match.c build_pat.c build_defer.c build_ctrl.c build_agg.c build_for.c: one entry each,
   bld_if/bld_loop/bld_match/bld_pat_bind/bld_defer/bld_ctrl/bld_agg/bld_for, called only from build_expr.c */
/* M5d: build_closure.c build_capture.c build_goto.c */
```
Scope kinds are `BldScopeKind`. Each scope has a `pre_exit` list (empty unless a client registers a call with `bld_scope_pre_exit`); exit sequence per edge: pre_exit calls in registration order, then defers (reverse), then local drops (reverse declaration order).

`src/check/sig.h`:
```c
typedef enum { SG_STATIC, SG_LIFE, SG_TPARAM } SigSlotKind;
typedef struct { uint8_t kind, var; uint32_t idx; } SigSlot;    /* SG_LIFE: lifetime idx; SG_TPARAM: type-arg idx, expands to all slots of that argument */
typedef struct { uint32_t n; const SigSlot *s; } SigSlots;
typedef struct { uint32_t longer, shorter; } SigBound;
typedef struct SirSig {
    uint32_t nlife; const Sym *life_name;                       /* declared + fresh elided */
    uint32_t nbound; const SigBound *bound;                     /* declared: assumption in body, obligation at call */
    uint32_t nimplied; const SigBound *implied;                 /* from well-formedness of parameter types: assumption only */
    uint32_t nparam; const SirTy *param; const SigSlots *pslots;
    SirTy ret; SigSlots rslots;
    uint8_t recv; bool diverges, is_unsafe;                    /* recv: 0 none, 1 value, 2 ref, 3 mut, 4 own */
} SirSig;
SirSig *sig_elide(CheckCx*, const struct HirDef *fn_or_op, Diags*);   /* c13: E010 here; requirement ops use the same function (Q154); M5 is the only elision */
const SirSig *sig_of(CheckCx*, HirId decl);                    /* c14: cached */
bool sig_alpha_equal(const SirSig*, const SirSig*);            /* c15: satisfaction bound vs requirement op, E300 caller (e22 over M4 sat_pairs) */
```

`src/check/region.h`:
```c
typedef uint32_t RVar;                                          /* 0 = static; 1..nuniv = universal; rest local */
typedef struct { RVar longer, shorter; SirPt at; uint8_t reason; } Outlives;  /* RS_ASSIGN, RS_CALL, RS_RETURN, RS_STORE, RS_CAPTURE, RS_LIVE, RS_BOUND */
typedef struct RegionCx {
    SirBody *body; uint32_t nvars, nuniv, nelem;                /* elements: points then end markers */
    VEC(Outlives) cons; Bits *val;                              /* val[var] */
    uint32_t *local_var0; uint32_t *local_nslots;               /* per SirLocal */
    VEC(struct CallInst) calls;                                 /* instantiated signatures, for diagnostics */
} RegionCx;
typedef struct LoanFlow { Bits *in_scope_entry; Bits *active_entry; } LoanFlow;   /* per block */
void  regions_alloc(RegionCx*, CheckCx*);        /* regvars.c, univ.c */
void  regions_liveness(RegionCx*, const Live*);  /* liveregions.c */
int   regions_solve(RegionCx*);                  /* regsolve.c */
void  loanflow_compute(const RegionCx*, LoanFlow*);   /* loanscope.c */
bool  loan_in_scope(const RegionCx*, const LoanFlow*, SirLoan, SirPt);  /* scans from block entry to the point */
void  region_explain(const RegionCx*, RVar, uint32_t elem, DiagId, Diags*);   /* regdiag.c, location-insensitive notes */
```

`src/check/own.h`: `typedef enum { OS_NONE, OS_OWNED, OS_FREED, OS_MOVED } OwnState;` with `own_join(a, b)` and the 4x4 table as `static const`; `typedef struct { OwnState *entry; SirPt *move_site; } OwnInfo;` (entry[block*nlocals+local]).

`src/check/facts.h` (consumed by M7):
```c
typedef enum { FEV_MUT_LOAN, FEV_RAW_EXPOSE, FEV_ASSIGN, FEV_UNSAFE_ENTER, FEV_UNSAFE_EXIT } FactKind;
typedef struct { uint8_t kind; SirPt pt; SirLocal root; SirLoan loan; HirId hir; Pos pos; } FactEvent;
typedef struct BodyFacts BodyFacts;
const SirBody  *facts_body(const BodyFacts*);
const FactEvent *facts_at(const BodyFacts*, SirPt, uint32_t *n);       /* events recorded at this point */
OwnState facts_state(const BodyFacts*, SirPt, SirLocal);               /* State[P] before the point executes */
bool     facts_loan_live(const BodyFacts*, SirPt, SirLoan);            /* L[P] */
void     facts_loop_invalidated(const BodyFacts*, SirBlock header, Bits *roots);
/* storage: OwnState and loan bitsets per block entry; facts_state/facts_loan_live replay from the block entry to the point */
void     facts_dump(FILE*, const BodyFacts*);                           /* --dump-facts */
```

`src/check/check.h`:
```c
typedef struct { bool dump_sir, explain_drops, dump_facts; } CheckOpts;
typedef struct CheckCx { Session *s; struct Sema *sema; struct GenCtx *gen; struct TyCtx *tc; Diags *diags;
                         CheckOpts opt; Map *sigs; /* decl -> SirSig */ } CheckCx;
typedef int (*CheckPassFn)(CheckCx*, SirBody*);
typedef enum { CP_AFTER_ELAB, CP_AFTER_CONFLICT, CP_AFTER_UNSAFE } CheckPhase;
int  check_fn(CheckCx*, const struct HirDef *fn, BodyFacts **out);   /* a40: builds, runs the passes in order */
int  check_unit(CheckCx*, const struct HirUnit*, SirUnit *out);     /* a40: fills SirUnit (bodies + facts); unit_checks (e22); DK_TEST only when test_mode */
SirBody *sir_build_body(CheckCx*, const struct HirDef *fn);        /* a40: build, verify, moves, elab; diagnostics suppressed (M6, imported generic bodies) */
void check_register_pass(const char *name, CheckPassFn, CheckPhase); /* a40: explicit registration (R2-9); none registered by M5 */
extern const struct SemaPlugin borrowck_plugin;                    /* a40: install(Sema*) creates CheckCx state, calls check_register_gen_hooks */
int  stage_check(Session*, FileId);                                /* the Stage table entry `borrowck` */
/* passes, one stub file each until its stage lands */
int diverge_run(CheckCx*, SirBody*);                               /* b17 */
int moves_run(CheckCx*, SirBody*, OwnInfo*);                       /* b10 */
int elab_run(CheckCx*, SirBody*, OwnInfo*);                        /* b14 */
int regions_run(CheckCx*, SirBody*, RegionCx*, LoanFlow*);         /* e13 */
int conflict_run(CheckCx*, SirBody*, const RegionCx*, const LoanFlow*);  /* e15 */
int unsafe_run(CheckCx*, const SirBody*);                          /* d14 */
int sendsync_run(CheckCx*, const SirBody*);                        /* d17: E304 at IN_TASK_START calls */
bool sendsync_is_send(CheckCx*, const Type*, const char **reason);  /* d16; for M9; reason: static text naming the offending component */
bool sendsync_is_sync(CheckCx*, const Type*, const char **reason);  /* d16 */
void check_register_gen_hooks(CheckCx*);                           /* d16: gen_set_hooks(cx->gen = gen_ctx(cx->sema), &{send_sync}) at session init; M4 has no outlives hook (dyn obligations are read by e12) */
int gcroots_run(CheckCx*, const SirBody*);                         /* d18 */
BodyFacts *facts_build(CheckCx*, const SirBody*, const OwnInfo*, const LoanFlow*);  /* d19, e21 */
int unit_checks(CheckCx*, const struct HirUnit*);                  /* e22: Sync of top-level const, Q154 E300 over M4 sat_pairs */
void explain_drops(FILE*, const SirBody*);                         /* b18 */
```

### Consumed from earlier milestones (reconciled with the M0-M4 plans and reviews R1-R3)

**From M0** (`compiler-m0-scaffold.md`): build layout contract: `src/sir/*.c` and `src/check/*.c` go into `$(B)/libcomp.a` by wildcard, includes are `"sir/sir.h"`/`"check/check.h"` from other directories and bare names inside one, unit tests `tests/unit/test_X.c` build to `$(B)/unit/test_X` and run with `make -C compiler test-unit ONLY=test_X`; M5 adds no `mk/` fragment and never edits the Makefile. `base/vec.h` `VEC(T)`; `base/map.h`; `base/strbuf.h` `Sb` for dumps; `base/codes.h` (`E_001` ... `E_407` constants; no code numbers are written in M5 sources); `diag_add` returning `DiagId`, notes only through `diag_note`, `diag_lint` with the lint table (M5 is the sole owner of the `unreachable_code` row, added by a42); `tests/run.sh` directives (`expect`, `warn`, `flags`, `dump`, `skip`, `xfail`, `q`; `dump: KIND` means `--dump-KIND`, golden `NAME.KIND`); M5's one designated `tests/lib/mode.sh` edit adds the mode `borrowck` (a05; M2's `check` mode stops after M2's stage and M3's `typeck` before M5's); due rows in `tests/qrows.d/m5.txt` (e60). Driver: M5's one designated driver task (a41) edits its marked section of `Options` in `options.h`, rows in `options.c` and the `borrowck` Stage row in `pipeline.c`; no `cmds.c` row (`--check` is M2's command and runs through every Stage row).

**From M2** (`sema/hir.h`, `sema.h`, names as in `compiler-m2-resolve-modules-ct.md`): `HirUnit`; `HirDef` (consumer alias `HirItem`) with `DefKind` `DK_FN`, `DK_METHOD`, `DK_FOREIGN_FN`, `DK_CONST`, `DK_VAR`, `DK_SATISFY`, `DK_TEST`, payload `HirDef.as.*` (`as.sat` with its ops); `DK_LOCAL`/`DK_PARAM` defs (`DF_MUTABLE` for `var`); `HirExpr` (`uint32_t kind`, `HX_*` below `HK_M3_BASE`, `Pos pos`, `const Node *ast`, `const Type *ty`, `def` resolution record, children, `HirArm`s, closure `params`/`caps`, `ext`/`flags2`); `HirStmt` (`HS_*`); `HirPat` (`HP_*`); `HirBlock`; `HirGenerics`/`HirConstraint` (lifetime parameters and declared bounds). There is no dense HIR id: `HirId` (sir.h) is the M1 `NodeId` of `e->ast`, and `SirOrigin.hexpr` keeps the node. `SemaPlugin` / `SemaOpts.plugins` for `borrowck_plugin`. `hyg_of` for unsafe hygiene (Q58).

**From M3** (`sema/types.h`, `infer.h`, `typer.h`, `hir_core.h`, names as in `compiler-m3-core-types.md`): `TyCtx`, `const Type*` hash-consed with `TY_*` kinds and region kinds `RG_STATIC`, `RG_NAMED`, `RG_ELIDED` (every body region is `RG_ELIDED`); `Type.shape` (region-erased); `ConstKind`, `cargs`; `ty_is_copy`, `ty_is_zeroable`, `ty_needs_drop` (incl. `pragma(no_copy)`), `ty_is_gc_carrying(TyCtx*, const Type*)` (`ADF_GC_CARRYING`); `ty_fmt`. The typed HIR after M3 contains no sugar: core kinds (from `HK_M3_BASE`) `HK_COERCE`, `HK_REQCALL` (`RQ_USER_WRITTEN` marks a written call), `HK_BORROW_CORE` (shared/exclusive, `temp` flag, `origin` `BO_USER`/`BO_RECV`/`BO_INDEX`/`BO_ARG_REBORROW`/`BO_DEREF_CALL`, read through `hir_core(e)`), `HK_DEREF_BI`, `HK_INDEX_BI`, `HK_VIEW`, `HK_TEMP`, `HK_FIELD_TUPLE`, `HK_VARIANT`, `HK_CLOSURE_CORE`; use mode `hir_use_mode(e)` (`F2_USE_COPY`/`F2_USE_MOVE`); `or`/`or else`/`?`/`for` desugared to `match`/loops. M3 marks unreachable match arms in `PatResult.unreachable` (reported by b17) and reports jumps out of a `defer` body itself (E300). Extension kinds from `HK_EXT_BASE` (M9, M10) are typed through `tc_register_ext` and lowered here through `bld_register_ext`. `tyview_real.c` is the only file that includes M3 and M4 headers.

**From M4** (`sema/reqs.h`, `generics.h`, names as in `compiler-m4-generics-requirements.md`): `req_builtin` (Copy, Zeroable); `req_resolve` for `Drop`, `Deref`, `DerefMut` and for an explicit `unsafe satisfy Send/Sync` (M4 answers only explicit satisfactions); `GenCtx *gen_ctx(Sema*)`, `gen_set_hooks(GenCtx*, const GenHooks*)` with `GenHooks.send_sync` only (installed by `check_register_gen_hooks`, d16, from `borrowck_plugin` at session init); `DynOutlives` + `gen_dyn_obligations(GenCtx*, Decl fn, ...)` for `dyn_own(R + a)` coercions (e12); `SatPair` + `sat_pairs(GenCtx*, SatId, ...)` for the Q154 E300 check in `unit_checks` (e22; elision and alpha equality are M5's only); `Env` (the `where` environment of a generic body); `dyn_consumes`, `Vtable.has_drop`; lifetime parameters and bounds on generic declarations; field types in terms of parameters (variance). Stage order: M5's `borrowck` row comes after M4's `generics` row.

**Provided to later milestones:** M6: `SirUnit`, `SirBody` and the kinds above (`ST_*`, `TM_*`, `RV_*`, `PJ_*`, `SirDropKind`), invariants I1-I7, `sir_build_body`, `intrin.def`; no `SIR_EXT_BASE` (M6 needs no statement-extension hook). M7: `facts.h`, `SirTerm.u.sw.cond`/`cond_whole`, `SirOrigin.hexpr`, `SirUnit`. M9: `intrin.def` rows `IN_SCOPE_*`/`IN_TASK_*`/`IN_CHECKPOINT`/`IN_SLEEP`, `bld_register_ext`, `bld_scope_pre_exit`, `sendsync_is_send`/`sendsync_is_sync(CheckCx*, ...)`, `tests/unit/sirfix.h`; M9 edits no M5 file. M10: `bld_register_ext` for list/map literal kinds.

## Execution plan

Five stages. **M5a** first (SIR, builder, dump). Then **M5b, M5c, M5d may run at the same time**: they touch disjoint files by construction (D2) and each has its own test directory. **M5e** last. Each stage ends with `make -C compiler test` green and is independently mergeable (later stages' passes are stubs until they land). Rules for every stage: no two tasks of a batch touch one file; only `[scaffold]` tasks edit shared headers, and the M0 wildcards cover every new `.c` file (no Makefile or `mk/` edits); a task that replaces a stub deletes the stub file in the same task; tests carry `// q:` rows; the review tasks of stages M5a-M5d write their findings to their own fragment `compiler/docs/spec-issues.d/m5X.md` (so concurrent stages never share a file) and the final review e60 merges the fragments into `compiler/docs/spec-issues.md`. Common `done when` for `[code]` rows is `make -C compiler`; unit-test rows use `make -C compiler test-unit ONLY=test_X` and conformance rows `sh compiler/tests/run.sh AREA`; review rows use `make -C compiler test`. The spec-issues fragments `docs/spec-issues.d/m5X.md` replace the "one designated task per stage edits `spec-issues.md`" rule for M5 (concurrent stages); e60 is the only task that edits `spec-issues.md` (noted in the index).

Test conventions (M0): areas `tests/sir/`, `tests/ownership/`, `tests/borrow/`, `tests/unsafe/`, each with a one-word `mode` file `borrowck` (added by a05); goldens use `// dump: sir` (file `NAME.sir`) and `// dump: drops` (file `NAME.drops`, flag `--explain-drops`). Expected errors use `// expect: Ennn line N`. `ok_` tests of M5 only reach `--check`; they upgrade to `// run:` once M6 lands. Tests never use the library plan's modules: they declare test-local stand-ins (`tests/borrow/lib_*.sc`) or use M4's stub units (`tests/generics/map_stubs`), whose qualified names match `tab/growth.def`.

### Stage M5a: SIR, builder, dump (42 tasks, pool 6)

Needs: M3e (typed HIR, `hir_core.h`), M4b (the `generics` Stage row, `req_resolve`, `gen_ctx`) and M0c (driver tables).

Exit: every function of every `tests/sir` case lowers, verifies and dumps to its golden; the passes after the build are stubs; `safec --check --dump-sir` works on the grammar-valid subset M3 types.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| a01 | scaffold | CREATE src/sir/sir.h, src/sir/bits.h, src/sir/tyview.h, src/sir/intrin.h, src/sir/intrin.def (Interfaces, verbatim; every row of `intrin.def`, including the concurrency rows) | none | `make -C compiler hdrcheck` at the barrier |
| a02 | scaffold | CREATE src/sir/sirbuild.h (Interfaces, verbatim: complete `Bld` and `BldScope`, the primitives of `build_core.c`, the dispatcher of `build_expr.c`, one entry per builder file, `bld_register_ext`; records any name that differs from the reconciled `hir.h`) | none | `make -C compiler hdrcheck` |
| a03 | scaffold | CREATE src/check/check.h, facts.h, region.h, sig.h, own.h (Interfaces, verbatim) | none | `make -C compiler hdrcheck` |
| a04 | scaffold | CREATE tests/unit/sirfix.h (mock `TyView` over test-local type objects, hand-SIR helpers `HB_*`, intrinsic-call helpers; also used by M9). No `mk/` fragment: `src/sir` and `src/check` compile into `libcomp.a` | none | `make -C compiler` |
| a05 | scaffold | EDIT docs/sir.md (replace M0a's placeholder: points, places, statements, intrinsics, drop kinds, dump format, ownership dataflow, diagnostic table; region section filled by c31); CREATE tests/{sir,ownership,borrow,unsafe}/mode (`borrowck`); EDIT tests/lib/mode.sh (M5's one designated edit: mode `borrowck` = `safec --check` through the `borrowck` Stage row, plus the `dump: sir`/`dump: drops`/`dump: facts` goldens) | none | `test -s compiler/docs/sir.md` |
| a41 | scaffold-2 | EDIT src/driver/options.h (M5's marked `Options` section), src/driver/options.c (`--dump-sir`, `--explain-drops`, `--dump-drops` alias, `--dump-facts`), src/driver/pipeline.c (Stage row `borrowck` after M4's `generics`, installing `borrowck_plugin`); M5's one designated driver task | a03 | `make -C compiler` |
| a10 | code-1 | CREATE src/sir/body.c (body, local, block, stmt, term, loan constructors; arena-owned growth; `sir_classify_locals`) | a01 | `make -C compiler` |
| a11 | code-1 | CREATE src/sir/cfg.c (succs, preds CSR, RPO, loop headers, reachability, `sir_number`) | a01 | `make -C compiler` |
| a12 | code-1 | CREATE src/sir/place.c (constructors, root, overlap, through-deref helpers) | a01 | `make -C compiler` |
| a13 | code-1 | CREATE src/sir/dump.c (`sir_dump`, format of docs/sir.md) | a01, a05 | `make -C compiler` |
| a14 | code-1 | CREATE src/sir/verify.c (`sir_verify`) | a01 | `make -C compiler` |
| a15 | code-1 | CREATE src/sir/tyview_real.c (adapter over M3/M4; `ADF_HELD` → `STK_HELD`, `TY_VEC`/`TY_MASK` → copy, no-drop leaf kinds; `slots`/`drop_slots` return 0 until c30) | a01 | `make -C compiler` |
| a16 | code-1 | CREATE src/check/stub_diverge.c, stub_moves.c, stub_elab.c, stub_explain.c, stub_regions.c, stub_conflict.c, stub_unsafe.c, stub_sendsync.c, stub_ssapi.c (`sendsync_is_send`/`is_sync` answering from explicit satisfactions, no-op `check_register_gen_hooks`), stub_gcroots.c, stub_facts.c, stub_unit.c (each defines its pass as a no-op returning 0) | a03 | `make -C compiler hdrcheck && make -C compiler` |
| a19 | code-1 | CREATE src/sir/build_core.c (the primitives of `sirbuild.h`: blocks, `bld_emit`, `bld_term`, `bld_goto`, `bld_switch`, `bld_origin`, `bld_local_of`, scope and loop lookup) | a02 | `make -C compiler` |
| a20 | code-2 | CREATE src/sir/build_scope.c (scope stack, temp scopes of Q140, owner/defer registration, `pre_exit` slot and `bld_scope_pre_exit`, exit sequences, storage live/dead) | a02 | `make -C compiler` |
| a21 | code-2 | CREATE src/sir/build_place.c (HIR place to `SirPlace`, access contexts of §7.1, explicit derefs, index collapse) | a02 | `make -C compiler` |
| a22 | code-2 | CREATE src/sir/build_operand.c (operands, constants, copy vs move by `is_copy`, temp materialisation, `bld_expr_into`) | a02 | `make -C compiler` |
| a23 | code-2 | CREATE src/sir/build_borrow.c (`&e`/`^e`: Q122 result rules, deref-borrow, reborrow, non-place temp borrow, loan flavors) | a02 | `make -C compiler` |
| a24 | code-2 | CREATE src/sir/build_call.c (calls, intrinsic calls through `intrin_by_name`/`intrin.def` flags, M3 built-in `vec`/`mask` method calls as `IN_VEC_METHOD`/`IN_VEC_*_UNCHECKED`, diverging targets, two-phase `activate[]`, implicit reborrow of exclusive-view arguments) | a02 | `make -C compiler` |
| a25 | code-2 | CREATE src/sir/build_assign.c (assignment and compound assignment order, overwrite drops, place-forming calls after `e`) | a02 | `make -C compiler` |
| a26 | code-2 | CREATE src/sir/build_if.c (statement and expression `if`, value joins, literal `true`/`false` conditions, short-circuit `&&`/`\|\|` lowering with `cond_whole`) | a02 | `make -C compiler` |
| a27 | code-2 | CREATE src/sir/build_loop.c (`while`, C `for`, labels, `break`/`continue`, `while true` without exit, loop header marking) | a02 | `make -C compiler` |
| a28 | code-2 | CREATE src/sir/build_match.c (decision structure, literal/range/variant tests, OR-patterns, `default`, scrutinee scope) | a02 | `make -C compiler` |
| a29 | code-2 | CREATE src/sir/build_pat.c (bindings by mode, by-value destructure with `SOF_DESTRUCT`, unbound drops, guards over shared borrows, `CONSUME`) | a02 | `make -C compiler` |
| a30 | code-2 | CREATE src/sir/build_defer.c (`DEFER_ARM`, per-exit copies, `defer (e)` tag switch, defer copy ids in origins) | a02 | `make -C compiler` |
| a31 | code-2 | CREATE src/sir/build_ctrl.c (`bld_ctrl`: `return`, `break`, `continue`, `?`, block tails and value blocks, `trap`/`unreachable` terminators, `unsafe` blocks; jumps out of a `defer` body are already rejected by M3) | a02 | `make -C compiler` |
| a32 | code-2 | CREATE src/sir/build_agg.c (struct/tuple/array/variant literals, casts, unary/binary, `sizeof` constants, `box`) | a02 | `make -C compiler` |
| a33 | code-2 | CREATE src/sir/build_for.c (built-in range and element `for` if HIR keeps them) | a02 | `make -C compiler` |
| a34 | code-2 | CREATE src/sir/build_fn.c (`sir_build_fn`: arguments, return slot, globals table, universal lifetime declarations from the signature, final exit, closure child list, E019 skeleton call-out) | a02 | `make -C compiler` |
| a35 | code-2 | CREATE src/sir/build_expr.c (`bld_expr`/`bld_stmt`/`bld_block`: the one dispatcher over M2 `HX_*`/`HS_*` and M3 core kinds; extension table of `bld_register_ext`; unregistered extension kind is an internal error) | a02 | `make -C compiler` |
| a40 | code-2 | CREATE src/check/check_fn.c (`check_fn`, `check_unit` filling `SirUnit`, `sir_build_body`, `stage_check`, `check_register_pass`, `borrowck_plugin`: build, verify, then the passes in the order of Design, honouring `CheckOpts`) | a03 | `make -C compiler` |
| a42 | code-2 | EDIT src/base/lint.h (one `LINT_LIST` row `unreachable_code`, default `warn`) | none | `make -C compiler test` |
| a50 | test | CREATE tests/unit/test_sir_body.c (constructors, CFG succs/preds/RPO, loop header marking, numbering, `place_overlaps` table of 20+ pairs), tests/unit/test_sir_hdrs.c (includes M1 `tok.h`/`ast.h`, M2 `hir.h`, M3 `types.h`/`infer.h`/`hir_core.h`, M4 `reqs.h` and every M5 header in one file) | a10-a12, a19 | `make -C compiler test-unit ONLY=test_sir_body && make -C compiler test-unit ONLY=test_sir_hdrs` |
| a51 | test | CREATE tests/unit/test_sir_dump.c (dump format; `sir_verify` accepts good bodies and rejects 8 malformed ones) | a13, a14 | `make -C compiler test-unit ONLY=test_sir_dump` |
| a52 | test | CREATE tests/sir/ok_straight_*.sc + .sir (locals, temps, operators, constants, aggregates) | a19-a35, a40, a41 | `sh compiler/tests/run.sh sir` |
| a53 | test | CREATE tests/sir/ok_control_*.sc + .sir (if, match, loops, labels, break, continue, `while true`) | same | `sh compiler/tests/run.sh sir` |
| a54 | test | CREATE tests/sir/ok_exits_*.sc + .sir (return, `?`, scope drops, temp scopes Q140: condition, scrutinee, statement) | same | `sh compiler/tests/run.sh sir` |
| a55 | test | CREATE tests/sir/ok_defer_*.sc + .sir (LIFO with drops, `defer (e)`, nested exits) | same | `sh compiler/tests/run.sh sir` |
| a56 | test | CREATE tests/sir/ok_calls_*.sc + .sir (call order, loan flavors from `BO_*` origins, two-phase `activate`, arg reborrow, Deref calls, index desugaring, intrinsic calls) | same | `sh compiler/tests/run.sh sir` |
| a57 | test | CREATE tests/sir/ok_assign_*.sc + .sir (overwrite drops, compound assignment, evaluation order of §7.5, destructure, guards) | same | `sh compiler/tests/run.sh sir` |
| a58 | test | CREATE tests/sir/ok_diverge_*.sc + .sir (trap, unreachable, `diverges` call, no drop edges), ok_generic_*.sc + .sir (abstract `T` drops), ok_global_*.sc + .sir | same | `sh compiler/tests/run.sh sir` |
| a60 | review | review the stage; CREATE docs/spec-issues.d/m5a.md (Open questions raised so far) | all | `make -C compiler test` |

Widths: scaffold 5, scaffold-2 1, code-1 8, code-2 18 (all independent through `sirbuild.h`), test 9, review 1. Pool 6. Sequential parts: scaffold before code, and a52-a58 need a40/a41.

### Stage M5b: ownership, drop elaboration, diverge (22 tasks, pool 4; after M5a, beside M5c and M5d)

Needs: M5a.

Exit: all ownership error codes and the Q82/Q137 elaboration work on `.sc` input; `--explain-drops` and `// dump: sir` show the elaborated drops; SIR invariants I1, I5, I7 hold.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| b01 | scaffold | CREATE src/check/own_int.h (private to b-tasks: `OwnCx`, transfer and join prototypes) | M5a | `make -C compiler hdrcheck` |
| b10 | code-1 | DELETE src/check/stub_moves.c; CREATE src/check/moves.c (`moves_run`: fixed point over RPO, entry states, `OwnInfo`) | b01 | `make -C compiler` |
| b11 | code-1 | CREATE src/check/moves_xfer.c (transfer per statement and terminator, use checks, E002, E012, free/drop, assignment, destructure `CONSUME`) | b01 | `make -C compiler` |
| b12 | code-1 | CREATE src/check/moves_place.c (whole vs field/element/deref/borrowed moves, Q36/Q37/Q42, `SOF_DESTRUCT` legality) | b01 | `make -C compiler` |
| b13 | code-1 | CREATE src/check/moves_join.c (`own_join`, provenance of move sites, loop-header wording) | b01 | `make -C compiler` |
| b14 | code-1 | DELETE src/check/stub_elab.c; CREATE src/check/elab.c (`elab_run`: classify each `ST_DROP`, compute inserted-drop edges) | b01 | `make -C compiler` |
| b15 | code-1 | CREATE src/check/elab_apply.c (critical-edge splitting, inserting drops, deleting no-op drops, `sir_number`, `sir_verify`) | b01 | `make -C compiler` |
| b16 | code-1 | CREATE src/check/own_diag.c (E002/E012 text with move and inserted-drop sites, defer-copy rewording of Q79, dedupe) | b01 | `make -C compiler` |
| b17 | code-1 | DELETE src/check/stub_diverge.c; CREATE src/check/diverge.c (`diverge_run`: reachability, `unreachable_code` lint for unreachable statements and for the match arms M3 marks in `PatResult.unreachable`, E019 with a path) | b01 | `make -C compiler` |
| b18 | code-1 | DELETE src/check/stub_explain.c; CREATE src/check/explain.c (`explain_drops`, `implicit_drop` notes) | b01 | `make -C compiler` |
| b30 | test | CREATE tests/unit/test_chk_own.c (join table over all 16 state pairs; provenance) | b10-b18 | `make -C compiler test-unit ONLY=test_chk_own` |
| b31 | test | CREATE tests/unit/test_chk_moves.c (hand SIR: straight line, loop fixed point, reassign, E002 cases) | b10-b18 | `make -C compiler test-unit ONLY=test_chk_moves` |
| b32 | test | CREATE tests/unit/test_chk_elab.c (edge splitting, counts, deletion, renumber, verify after) | b10-b18 | `make -C compiler test-unit ONLY=test_chk_elab` |
| b33 | test | CREATE tests/ownership/ ports of prototype `moves` (6) plus Q36/Q37 field and borrowed moves | b10-b18 | `sh compiler/tests/run.sh ownership` |
| b34 | test | CREATE tests/ownership/ joins (Q82): if/else, `match` arms, nested joins, E002 after join naming the inserted drop, `.drops` goldens | same | same |
| b35 | test | CREATE tests/ownership/ loops: move in body (E002), reassign on every path (ok), move then `break` (inserted drop), labelled, `for` iterator | same | same |
| b36 | test | CREATE tests/ownership/ exits: `break`/`continue`/`return`/`?` with live owners in two scopes, drop order goldens | same | same |
| b37 | test | CREATE tests/ownership/ `defer`: LIFO with drops, Q79 E002 at the defer with exit edge, owner released in a defer not dropped again, `defer (e)` | same | same |
| b38 | test | CREATE tests/ownership/ diverge: Q133 trap/unreachable, Q149 `diverges`, E019 with path, `while true`, no drops after trap | same | same |
| b39 | test | CREATE tests/ownership/ destructure and Q78/Q124: unbound parts, guards, `swap`/`replace`/`take`, array element owners (Q42) | same | same |
| b40 | test | CREATE tests/ownership/ assignment and free: Q43 overwrite, `free`/`drop` E012/E002, `unsafe` block drops, global overwrite drop | same | same |
| b50 | review | review; CREATE docs/spec-issues.d/m5b.md | all | `make -C compiler test` |

Widths: scaffold 1, code-1 9, test 11, review 1. Pool 4.

### Stage M5c: region machinery (23 tasks, pool 5; after M5a, beside M5b and M5d)

Needs: M5a.

Pure libraries with unit tests over hand-built SIR and the mock `TyView`. No pass changes yet (`regions_run` and `conflict_run` stay stubs).

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| c10 | code-1 | CREATE src/check/variance.c (declaration variance by fixed point from field types, interior-mutability invariance; `STK_HELD` like `STK_MUT`; slot variance composition; `dyn_own(R + a)` covariant in `a`) | M5a | `make -C compiler` |
| c11 | code-1 | CREATE src/check/tyslots.c (`ty_slots`: canonical slot order, `STK_HELD` one slot like `STK_MUT`, function types contravariant, closures, type arguments) | M5a | `make -C compiler` |
| c12 | code-1 | CREATE src/check/dropck.c (`drop_slots`: lifetime parameters of `Drop` types, recursion, leaf borrows not live) | M5a | `make -C compiler` |
| c13 | code-1 | CREATE src/check/elide.c (`sig_elide`: §10.6 elision, fresh slots, result rule, E010 with suggestion, requirement operations Q154) | M5a | `make -C compiler` |
| c14 | code-1 | CREATE src/check/sigcache.c (`sig_of`, `sig_instantiate`: fresh variables per call, `SG_TPARAM` expansion) | M5a | `make -C compiler` |
| c15 | code-1 | CREATE src/check/sigcmp.c (`sig_alpha_equal`, used by `unit_checks` for E300) | M5a | `make -C compiler` |
| c16 | code-1 | CREATE src/check/univ.c (universal regions, bound closure, implied bounds, `end` markers) | M5a | `make -C compiler` |
| c17 | code-1 | CREATE src/check/regsolve.c (`regions_solve`: worklist fixed point, constraint dedup, optional SCC collapse) | M5a | `make -C compiler` |
| c18 | code-1 | CREATE src/check/regvars.c (`regions_alloc`: one variable per slot occurrence of each local, `RG_NAMED` slots mapped to universal variables, one scope-region variable per `IN_SCOPE_ENTER` call) | M5a | `make -C compiler` |
| c19 | code-1 | CREATE src/check/liveness.c (backward use-live and drop-live per block and point; `Live` API) | M5a | `make -C compiler` |
| c20 | code-1 | CREATE src/check/liveregions.c (`regions_liveness`: liveness constraints into region values) | M5a | `make -C compiler` |
| c21 | code-1 | CREATE src/check/loanscope.c (`loanflow_compute`, `loan_in_scope`: loan points from the final numbering, forward dataflow, region reachability, kill on prefix assignment, activation bitset) | M5a | `make -C compiler` |
| c22 | code-1 | CREATE src/check/regdiag.c (`region_explain`: first-cause chain, location-insensitive) | M5a | `make -C compiler` |
| c30 | code-2 | EDIT src/sir/tyview_real.c (wire `slots`, `drop_slots`) | c10-c12 | `make -C compiler` |
| c31 | code-2 | EDIT docs/sir.md (region inference section as in Design 1-9; decision D10, abstract `T` holds no local borrow) | c10-c22 | `test -s compiler/docs/sir.md` |
| c40 | test | CREATE tests/unit/test_chk_variance.c (every row of §10.6 including `dyn_own(R + a)` and `Held(a, T)` (as `mut`), recursive types, `Mutex`/`Cell` invariance) | c10-c31 | `make -C compiler test-unit ONLY=test_chk_variance` |
| c41 | test | CREATE tests/unit/test_chk_slots.c (canonical order, aggregates, fn types; drop slots: `Vec(ref)` not live, guard live) | c10-c31 | `make -C compiler test-unit ONLY=test_chk_slots` |
| c42 | test | CREATE tests/unit/test_chk_elide.c (spec examples: `SliceIter` two fresh, single borrow parameter, `self`, ambiguous E010, requirement op elision, own/ptr/gc results) | c10-c31 | `make -C compiler test-unit ONLY=test_chk_elide` |
| c43 | test | CREATE tests/unit/test_chk_regsolve.c (fixed point, cycles, universal justified/unjustified, chains) | c10-c31 | `make -C compiler test-unit ONLY=test_chk_regsolve` |
| c44 | test | CREATE tests/unit/test_chk_liveness.c (loops, drop-live, defs kill) | c10-c31 | `make -C compiler test-unit ONLY=test_chk_liveness` |
| c45 | test | CREATE tests/unit/test_chk_loanscope.c (including `r = &a; use(r); r = &b; ^a; use(r)` accepted; loan escaping across a back-edge; kill on prefix assignment; activation) | c10-c31 | `make -C compiler test-unit ONLY=test_chk_loanscope` |
| c46 | test | CREATE tests/unit/test_chk_sigcmp.c (alpha equality, subsumption rejected) | c10-c31 | `make -C compiler test-unit ONLY=test_chk_sigcmp` |
| c50 | review | review; CREATE docs/spec-issues.d/m5c.md | all | `make -C compiler test` |

Widths: code-1 13, code-2 2, test 7, review 1. Pool 5.

### Stage M5d: closures, intrinsic rules, goto, unsafe boundary, Send/Sync, GC roots, events (23 tasks, pool 5; after M5a, beside M5b and M5c)

Needs: M5a.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| d01 | scaffold | CREATE src/check/tab/sendsync.def (one row per line of concurrency.md §3 table), tab/unsafe_ops.def (operation classes of §12.3, plus `vec_unchecked` and `call_target_features`, Requirement 33), tab/growth.def (qualified `unit.Type.method` names of the `std/vec` and `std/map` methods that may reallocate; M4's stub units use the same names; used by e20) | M5a | `make -C compiler hdrcheck` |
| d10 | code-1 | CREATE src/sir/build_closure.c (closure literals, capture lists Q84, one `REF` temp per borrow capture, `RV_CLOSURE` by move, child bodies, upvar locals) | d01 | `make -C compiler` |
| d11 | code-1 | CREATE src/sir/build_capture.c (free-variable and mode analysis per closure kind) | d01 | `make -C compiler` |
| d12 | code-1 | CREATE src/check/intrin_rules.c (checker meaning of the `intrin.def` flags: scope-region variables for `IN_SCOPE_ENTER`, capture constraints and E304 sites for `IN_TASK_START`, barrier uses of `Task` handles for `IN_SCOPE_BARRIER`, may-block calls; used by c18, d17, d19, e12) | d01 | `make -C compiler` |
| d13 | code-1 | CREATE src/sir/build_goto.c (labels, `goto`, E403 rules with the scope table) | d01 | `make -C compiler` |
| d14 | code-1 | DELETE src/check/stub_unsafe.c; CREATE src/check/unsafe.c (`unsafe_run`: E400, E401 over SIR using `tab/unsafe_ops.def` and `in_unsafe`; the `target_features` call rule of Requirement 33 reads `HirDef.attrs` and the target feature list) | d01 | `make -C compiler` |
| d15 | code-1 | CREATE src/check/unsafe_setjmp.c (E407 positions and owner/`defer` rule) | d01 | `make -C compiler` |
| d16 | code-1 | DELETE src/check/stub_ssapi.c; CREATE src/check/sendsync.c (`ss_send`, `ss_sync` over `tab/sendsync.def`, reason chain, explicit `unsafe satisfy` via M4 `req_resolve`; exported `sendsync_is_send`/`sendsync_is_sync`; `check_register_gen_hooks`: `gen_set_hooks(gen_ctx(sema), &{send_sync})`) | d01 | `make -C compiler` |
| d17 | code-1 | DELETE src/check/stub_sendsync.c; CREATE src/check/sendsync_check.c (`sendsync_run`: E304 at every `IN_TASK_START` call: moved values, captured borrows, task result) | d01 | `make -C compiler` |
| d18 | code-1 | DELETE src/check/stub_gcroots.c; CREATE src/check/gcroots.c (`gcroots_run`: E013, E320, `traced` marking, E012 on `gc`) | d01 | `make -C compiler` |
| d19 | code-1 | DELETE src/check/stub_facts.c; CREATE src/check/facts.c (`facts_build` events scan incl. closure- and task-capture Mut loans, CSR index, accessors) | d01 | `make -C compiler` |
| d20 | code-1 | CREATE src/check/facts_dump.c (`facts_dump`) | d01 | `make -C compiler` |
| d40 | test | CREATE tests/unit/test_chk_sendsync.c (every table row, nested types, guards, `Task`, `unsafe satisfy`, E304 at hand-built `IN_TASK_START` calls) | d10-d20 | `make -C compiler test-unit ONLY=test_chk_sendsync` |
| d41 | test | CREATE tests/unit/test_chk_facts.c (events from hand SIR: two-phase at activation, raw exposure, unsafe marks, loop invalidation, closure and task capture Mut loans, replay from block entry) | d10-d20 | `make -C compiler test-unit ONLY=test_chk_facts` |
| d42 | test | CREATE tests/unit/test_chk_unsafe.c (hand SIR per operation class, with and without `in_unsafe`, `unsafe fn` body) | d10-d20 | `make -C compiler test-unit ONLY=test_chk_unsafe` |
| d43 | test | CREATE tests/unsafe/ E400 variants and ports of review6 R6-08 (3) and R6-14 call (2) | d10-d20 | `sh compiler/tests/run.sh unsafe` |
| d44 | test | CREATE tests/unsafe/ globals: E401 read/write/borrow, `const` global ok, Q143 never dropped, overwrite drop | same | same |
| d45 | test | CREATE tests/unsafe/ `goto`: E403 variants, leaving scopes runs drops | same | same |
| d46 | test | CREATE tests/unsafe/ `setjmp`: E407 positions, owner local, `defer`, transparent `unsafe` | same | same |
| d47 | test | CREATE tests/sir/ closure goldens (`ref`, `mut`, `own`, `gc` closures, capture lists) | same | `sh compiler/tests/run.sh sir` |
| d48 | test | CREATE tests/borrow/ gc: E013, E012, arena E320/E013 (only the type-level cases); tests/borrow/*.pending (E304 and scope cases, carry `// skip: needs M9`) | same | `sh compiler/tests/run.sh borrow` |
| d49 | test | CREATE tests/unsafe/ `err_e400_vec_unchecked.sc`, `ok_vec_unchecked_in_unsafe.sc`, `err_e400_target_features.sc`, `ok_target_features_in_unsafe.sc`, `ok_target_features_superset.sc`, `ok_target_features_target.sc` (`// flags: --target-key=features=avx2,fma` using M6a's `TargetCfg.features`; `// q: Q202`, `// q: Q204`) | d10-d20 | `sh compiler/tests/run.sh unsafe` |
| d50 | review | review; CREATE docs/spec-issues.d/m5d.md | all | `make -C compiler test` |

Widths: scaffold 1, code-1 11, test 10, review 1. Pool 5.

### Stage M5e: borrow checking integration (34 tasks, pool 6; after M5b, M5c, M5d)

Needs: M5b, M5c, M5d, M4c (`gen_dyn_obligations`) and M4d (the stub units used by tests).

Exit: the pass table is complete; all stubs gone; parent M5 pass condition holds.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| e10 | code-1 | CREATE src/check/cons_assign.c (constraints for `USE`, `REF`, `AGG`, `CAST`, `BOX`, reborrow `a: rl`, variance per slot; a `Held` slot carries an exclusive loan like `mut`) | M5b-d | `make -C compiler` |
| e11 | code-1 | CREATE src/check/cons_call.c (instantiated signatures, argument and result flow, bounds as constraints with obligations, closure calls) | M5b-d | `make -C compiler` |
| e12 | code-1 | CREATE src/check/cons_ret.c (`RETURN` against universal result regions, closure capture constraints, `IN_TASK_START` capture regions against the scope region, `dyn_own(R + a)` payload constraints from M4 `gen_dyn_obligations`) | M5b-d | `make -C compiler` |
| e13 | code-1 | DELETE src/check/stub_regions.c; CREATE src/check/regions.c (`regions_run`: allocate, liveness, constraints from a walk of all statements, solve, loan flow) | M5b-d | `make -C compiler` |
| e14 | code-1 | CREATE src/check/access.c (accesses per statement and terminator; loan formation kinds; operand evaluation order) | M5b-d | `make -C compiler` |
| e15 | code-1 | DELETE src/check/stub_conflict.c; CREATE src/check/conflict.c (`conflict_run`: matrix, reserved vs active, activation, self-exclusion, E001) | M5b-d | `make -C compiler` |
| e16 | code-1 | CREATE src/check/conflict_rules.c (E003, gc `^g`, `const` write and `^` (E001), borrow of a `pragma(packed)` field (E001, provisional), Deref guard rules Q155, `self: mut` through `ref`, guard moves/drops/reassign while derived borrow lives) | M5b-d | `make -C compiler` |
| e17 | code-1 | CREATE src/check/escape.c (universal-region check: E010, E017, store through `mut` E001, E014, loan live at `StorageDead`) | M5b-d | `make -C compiler` |
| e18 | code-1 | CREATE src/check/temps.c (borrow of a temp past its scope: E010 with note) | M5b-d | `make -C compiler` |
| e19 | code-1 | CREATE src/check/diag_borrow.c (E001 text: root place, conflicting loan, creation and next-use lines, path; uses `region_explain`) | M5b-d | `make -C compiler` |
| e20 | code-1 | CREATE src/check/growth.c (E015 refinement: callee qualified name found in `tab/growth.def`) | M5b-d | `make -C compiler` |
| e21 | code-1 | CREATE src/check/facts_state.c (attach `State` and loan sets per block entry, replay to a point, loop invalidation to `BodyFacts`) | M5b-d | `make -C compiler` |
| e22 | code-1 | DELETE src/check/stub_unit.c; CREATE src/check/unit_checks.c (`unit_checks`: top-level `const` Sync E304, satisfaction signature E300 with `sig_elide` + `sig_alpha_equal` over M4's `sat_pairs` (Q154), static data rules) | M5b-d | `make -C compiler` |
| e30 | test | CREATE tests/unit/test_chk_conflict.c (full matrix, overlap and disjoint, reborrow cases) | e10-e22 | `make -C compiler test-unit ONLY=test_chk_conflict` |
| e31 | test | CREATE tests/unit/test_chk_twophase.c (reserve/activate, shared arg at activation) | same | `make -C compiler test-unit ONLY=test_chk_twophase` |
| e32 | test | CREATE tests/unit/test_chk_escape.c (E010/E017/E001/E014 classification) | same | `make -C compiler test-unit ONLY=test_chk_escape` |
| e33 | test | CREATE tests/unit/test_chk_stress.c (5,000 statements, 400 locals, loops, `facts_build` and replay queries; time bound) | same | `make -C compiler test-unit ONLY=test_chk_stress` |
| e40 | test | CREATE tests/borrow/ ports of prototype `matchb` (4) | e10-e22 | `sh compiler/tests/run.sh borrow` |
| e41 | test | CREATE tests/borrow/ ports of `review6` borrow subset: r01 (4 err, 3 ok), r02 (2 err, 2 ok) | same | same |
| e42 | test | CREATE tests/borrow/ ports of `q41` borrow subset: q42 (4 err), q43 (1 err, 2 ok), q41 (3 ok), q42 ok (2) | same | same |
| e43 | test | CREATE tests/borrow/ loops: loan across back-edge E001, dies before back-edge ok, escaping into outer borrow, `for` iterator growth E001, labelled | same | same |
| e44 | test | CREATE tests/borrow/ `break`/`continue`/`return` with live owners and loans: E001 at drop on exit path, drop order, borrow ending at `break` | same | same |
| e45 | test | CREATE tests/borrow/ two-phase: `v.push(v.len)`, `a[i] = a.len` ok; `v.push(v.pop())`, `v.push(&v[0])` E001; arg reborrow (Q77) | same | same |
| e46 | test | CREATE tests/borrow/ Deref guards (Q155): test-local guard with `Deref`/`DerefMut`/`Drop`, `&g`, `^g` needs `var`, move/drop/reassign while derived borrow lives E001, `*g = *g + 1` order | same | same |
| e47 | test | CREATE tests/borrow/ conditional drops with loans: E001 at an inserted drop, lint `implicit_drop` note, `match` arms | same | same |
| e48 | test | CREATE tests/borrow/ lifetimes: elision (single, `self`, ambiguous E010), named bounds, E010 hint, E017 return of local, variance ok/err incl. `dyn_own(R + a)`, implied bounds, `Option(ref)` results, Q154 requirement operations, generic body storing a local borrow in a `T` field (D10) | same | same |
| e49 | test | CREATE tests/borrow/ reborrows: `&m` shared reborrow freezes writes, `^m` exclusive freezes `m`, `ref` copy `&p`, `^p` on `ref` E003, Q77 implicit vs explicit | same | same |
| e50 | test | CREATE tests/borrow/ temporaries (Q140): condition, scrutinee, statement scopes, E010 stored borrow of temp, `v == v` ok, `x == f(^x)` E001 | same | same |
| e51 | test | CREATE tests/borrow/ closures: capture modes, capture lists, `mut` closure aliasing E001, E014 escape, `own` closure move captures | same | same |
| e52 | test | CREATE tests/borrow/ gc and arenas: `^g` E001, shared `&g` ok, arena `reset` with live borrow E001, E011 case recorded as the implemented code | same | same |
| e53 | test | CREATE tests/borrow/ growth E015 on M4's stub `Vec`, guard types declared in `tests/borrow/lib_guards.sc` (`Cell`/`RefCell`-like), a test-local string type for the `as_str` then `push_str` E001 case | same | same |
| e54 | test | CREATE tests/borrow/ globals and statics: `&G` is `ref(static, T)`, write to static E003, Send/Sync of top-level `const` | same | same |
| e55 | test | CREATE tests/borrow/ `Held` (`// q: Q205`): `ok_tensor_views.sc` (a strided view struct `{ ptr, Held(a, T) }` built in `unsafe`, two disjoint views from one buffer through a split function, used one after the other), `err_held_alias.sc` (a second view while the first is live: E001), `err_held_variance.sc` (a `Held(a, T)` field used at a longer lifetime: E017), `ok_held_no_drop.sc` | same | same |
| e60 | review | review; remove `*.pending` skips that M9 does not own; docs/sir.md final; merge docs/spec-issues.d/*.md into docs/spec-issues.md; CREATE tests/qrows.d/m5.txt (`Qn due M5` for the rows of Requirement 27 and `Q205 due M5`, `due M6`/`due M9` and `n/a` with reasons); gate `make -C compiler qcheck STRICT=1 DUE=M5` | all | `make -C compiler test` |

Widths: code-1 13, test 4 unit + 16 conformance, review 1. Pool 6.

### Totals and critical path

Five stages, 144 tasks (a 42, b 22, c 23, d 23, e 34). Maximum width: 20 (M5e test: 4 unit + 16 conformance), 18 (M5a code-2), and 13 in M5c/M5e code-1; recommended pools 6, 4, 5, 5, 6. M5b, M5c and M5d together can occupy three runs at once.

Stage prerequisites (for the index): M5a needs M3e, M4b, M0c; M5b, M5c and M5d need M5a; M5e needs M5b, M5c, M5d, M4c and M4d.

Critical path: `a01-a05` scaffold → `a41` → `a19` primitives → `a20/a21/a22/a34/a35` builder core and dispatcher → `a40` check_fn → `a52-a58` goldens → `c11/c13/c14/c18/c19` (slots, elision, signatures, region variables, liveness) → `c30` → `e10-e13` constraints and `regions_run` → `e15` conflict → `e40-e54` suites → `e60`.

## Open questions

Each goes to `compiler/docs/spec-issues.md` with the reading implemented.

1. **E017 vs E001 at a scope-end drop with a live loan.** §10.4 matrix says scope-end drop, move and `free` with a live loan are E001; §10.5 and the E017 row (§15.2) say a borrow whose source is dropped or moved before its last use is E017. Implemented: E001 at a `DROP`/`FREE`/move instruction (matrix); E017 at `StorageDead` of a non-dropping local and for flows into universal regions.
2. **Storing a local borrow through a `mut` parameter.** §10.6 "Storing borrows through parameters" says E001; §10.6 "Checking a body" says a body-local borrow flowing into a place outliving the body is E017. Implemented: E001 when the first flow reason is a store through a `mut` argument; E017 for results and other outliving places.
3. **Assignment to a `const` binding and `^` of a `const` place.** §10.4 lists E001 for `^pi` on a non-mutable place; §6.1 says only "checked before lowering"; no code for a plain write. Implemented: E001 for both.
4. **E011 vs E001 for an arena dropped or reset while borrowed.** language §11.3 names E011, memory.md §1 says E001 (reset) and "likewise requires no live borrows" (drop). Implemented: E001; E011 not emitted.
5. **E015 trigger.** The spec names the refinement but no list of growth calls. Implemented: table `tab/growth.def` (`Vec`/`Map` `self: mut` methods that may reallocate) with an element borrow live; otherwise plain E001.
6. **Order of compiler-formed place calls in assignments.** §7.5 fixes `x[k] = e` as `x`, `k`, `e`, then `set`; it is silent for `x[i].f = e` (`get_mut`) and `*g = e` (`deref_mut`). Implemented: place operands, then `e`, then the place-forming call, so `*g = *g + 1` is accepted.
7. **Two-phase status of `deref_mut` borrows.** §7.5 lists three triggers and not the `^g` of a `Deref` adjustment. Implemented: active at once (not two-phase).
8. **Elision when the single borrow parameter has several lifetimes.** §10.6 "the only borrow parameter" is ambiguous for `f(x: ref(Iter(_, T))) -> ref(T)`. Implemented: ambiguous, E010 with a suggestion; `self` rule uses the outer receiver borrow.
9. **Regions hidden in an abstract `T`.** Generic bodies are checked once (§9.8); §10.6 is silent on borrows inside `T`. Implemented: a type parameter has no body-local regions (only universal ones), so no local borrow can be stored in it.
10. **Drop-liveness.** §10.4 says "a drop that uses the borrow" keeps a loan live but not which drops. Implemented: lifetime parameters of types with a `Drop` satisfaction (guards, arenas), recursively through fields and type arguments; leaf borrows do not. `Vec(ref(a, T))` therefore does not hold `a` at its drop. Needs confirmation.
11. **NLL regions vs the Origins dataflow of §10.12 phase 3.** Equivalent on the documented cases; `Origins[P]` for the certificate (M7/`judge`) must be derived from loans in scope; equivalence for "stored through `mut` argument" is argued, not proved.
12. **Code for a top-level `const` that is not `Sync`.** §10.9 and concurrency.md §3 require `Sync`; E304 is worded for tasks. Implemented: E304.
13. **Code for `return`/`break`/`continue`/`?` inside a `defer` body.** control-flow.md §1 forbids them; §15.2 has no code. **Decided (R3-9):** M3 reports it (E300, provisional) while type-checking the `defer` body; the builder does not check it.
14. **`goto` forward over an owner declaration or `defer` in the label's block.** §8.6 restricts entering an owner's scope and backward jumps over a `defer`; forward over a `defer` skips its registration. Implemented: E403.
15. **What `unsafe` suspends.** §12.1: ownership and borrow rules are "not checked for those unsafe operations". Implemented: only the unsafe operations (raw deref, global access, foreign calls, pointer conversions) are exempt from loan conflicts; ordinary moves and borrows inside `unsafe` are checked.
16. **Code for borrowing a field of a `packed` struct.** memory.md §3 says it is an error, with no code. **Decided (R3-9):** implemented in e16 as E001, provisional code; spec change logged.
17. **E300 for lifetime mismatch in a satisfaction's bound function (Q154)** needs elision, which M5 provides. Assigned to `unit_checks` (e22), not to M4; M4's plan must not claim it.
18. **Borrow certificate scope.** §10.12 ties certificates to "M14/M15"; the parent plan has them in M7. M5 provides `BodyFacts`; emission is M7.
19. **Tail temporaries.** §7.5 puts a tail expression's temps at the end of the enclosing statement, after the block's locals are dropped, so `{ let s = make(); s.as_str().len() }`-style tails error with E001 when the temp borrows a block local. Implemented as written; confirm that this is intended.
20. **`drop(x)` of a value that needs no drop** is a "no-op move" (§13.1); the state afterwards is not stated. Implemented: `Freed` for owners, `Moved` for exclusive views.
21. **Scope barrier and the scope block's own `defer`s** (review R5). concurrency.md §4 orders wait, join, drop locals but does not place the scope block's `defer` bodies. Implemented: `pre_exit` (barrier) before defers, then drops; M9 adds the test `scope { defer ...; start ...; }` and the spec change is logged.
22. **`unreachable_code` is not in the spec's lint list** (modules-and-tooling.md §3 lists only `implicit_drop`). Name decided by R3-9; the spec edits add the row.
