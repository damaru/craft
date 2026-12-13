# Mutable process state in `sema` and `ct`: inventory and removal order

Status: measurement for the p7 latent-defect batch. No behaviour is changed by this note.
Scope: `compiler/src/sema/` and `compiler/src/ct/`, plus the two contexts those files
reach through (`TyCtx`, `Sema`).

## 1. Why this exists

The compiler is used as a library by the test binaries and, in the long run, by tools that
may check more than one compilation in one process. Everything a compilation needs lives in
`Sema`/`TyCtx`/`Tc` — except for the objects below, which live in file-scope storage and are
therefore shared by every compilation in the process. A second compilation in one process is
wrong wherever one of these holds something that belongs to the first one.

The question this note answers is *which ones actually block that*, so the refactor can be
done in an order where each step is small and independently verifiable, instead of as one
architectural rewrite.

## 2. How the inventory was measured

```
for d in sema ct; do
  for o in build/obj/$d/*.o; do
    objdump -t "$o" | awk '($3=="O"||$3=="o") && $6!=""'
  done
done
```

built with the default `make -C compiler` flags (ASan+UBSan, `-O0`). A data symbol lands in
`.bss`, `.data`, `.data.rel` or `.data.rel.local` exactly when it is writable; `static const`
tables and string literals land in `.rodata` / `.data.rel.ro*` and are excluded. The counts
below are therefore objects that the program may write at run time, not "every `static` in
the tree".

Two things were filtered out after the measurement, both verified by hand:

- **ASan ODR markers** (`__odr_asan.*`, 5 symbols, 1 byte each): instrumentation for
  non-static globals, not state.
- **function-local `static`s** (4 symbols, listed in §5): mutable, and the same re-entrancy
  hazard, but not file scope.

Result: **42 mutable file-scope objects in 14 files**, in **9 groups**. The counts are per
object, not per declaration: `static size_t ntable, captable;` is two entries below.

## 3. The inventory

| # | Group | Objects | Files | What it is | Blocks a second compilation today? |
|---|-------|--------:|-------|------------|------------------------------------|
| 1 | Interner / interned name tables | 5 | `sema/tc.c`, `sema/vec_ops.c`, `sema/builtin.c` | `tc_vec_interner` (exported), `method_interner`+`methods_named`, `names_of`+`named` | Yes — `Sym`s made in one compilation are resolved through one process-wide interner |
| 2 | Neutral-term normal-form cache | 4 | `sema/cterm_arith.c` | `g_reg`, `g_nreg`, `g_capreg`, `g_atexit`: nf-hash → `Poly`/`OpNF`, one row per `TyCtx` | Keyed by `TyCtx`, so rows do not collide (fixed in this batch), but the row array is global |
| 3 | Per-`Sema` `TyCtx`/`Tc` index | 3 | `sema/item_ty.c` | `table`, `ntable`, `captable`: `Sema*` → `{Tc, TyCtx, WellKnown, CtHost}` | Keyed by `Sema*`, so lookups are correct; only the storage is global |
| 4 | CT layout adapter table | 1 | `ct/hir_layout.c` | `g_ops`: the `LayoutTypeOps` handed out by `hir_layout_ops(s)`, with `cx = s` overwritten per call | Yes — last caller wins, as `adt_host`/`tc_layout_ops` did (those two are fixed in this batch) |
| 5 | CT expansion context | 7 | `ct/expand_call.c`, `ct/expand_when.c` | `g_in_ctfn`, `g_expand_depth`, `g_expand_steps`, `g_building_body[64]`, `g_nbuilding_body`; `g_when_depth`, `g_when_steps` | Yes — depth/step budgets and the "building this body" stack are shared; interleaved compilations charge each other |
| 6 | CT step counters | 2 | `ct/ct_consts.c` | `g_steps`, `g_consts`: steps spent and constants evaluated by the current evaluation | No — they are reset at each top-level evaluation; only statistics |
| 7 | Semantic recursion guards | 4 | `sema/demand.c`, `sema/ty_elab.c` | `stack_[256]`, `nstack` (demand chain); `elab_path[ELAB_PATH_MAX]`, `elab_depth` (type-elaboration cycle path) | Yes — the cycle *path* is shared, so two compilations cannot be interleaved even if neither recurses |
| 8 | Process-wide registries and hook tables | 13 | `sema/tc.c`, `sema/sci_registry.c`, `ct/intrinsic.c`, `sema/builtin.c`, `sema/vec_ops.c` | `ext_reg`+`ext_n`+`ext_cap`, `other_reg`+`other_n`+`other_cap`, `const_ctor`; `kinds`+`nkinds`; `table`+`ntable`; `rules`; `methods` | Not by themselves — they are written once before any `Sema` exists (decision R4-3) and read-only afterwards; `rules`/`methods` are lazily filled with interned names, which ties them to group 1 |
| 9 | Diagnostic / dump state | 3 | `sema/hir_tydump.c` | `exts`, `nexts`, `capexts`: the registered extra HIR/type printers | No — output only; a second compilation's dump would share one list |

Totals: 42 objects, 9 groups, 14 files. Largest single objects: `demand.c stack_[256]`
(4 KiB), `intrinsic.c table[64]` and `sci_registry.c kinds[64]` (1.5 KiB each),
`expand_call.c g_building_body[64]` (512 B), `ty_elab.c elab_path[]` (1 KiB).

### Const tables that are *not* in the inventory

The same measurement found 37 objects in `.data.rel.ro*` and 7 in `.rodata` — pointer tables
and constants such as the `TcRow` dispatch rows, `sat_builtin_host`, `typeck_plugin`, and the
`adt_host`/`layout_ops` entry tables. They are initialised at load and never written, so they
are not per-compilation state. Any of them becoming writable would show up as a `.data`
symbol in the measurement above.

## 4. Proposed removal order

Each step is independently shippable and each ends with the property "this group no longer
appears in the measurement". The order is by *containment first*: the groups already keyed by
a context go first because the change is a move, not a design decision; the groups that are
process-wide by design go last because moving them needs a decision (install order, plugin
contract) that a defect batch must not make by accident.

1. **Group 3, per-`Sema` index.** Already keyed by `Sema*`; move `table`/`ntable`/`captable`
   into `struct Sema` and delete `tc_release_sema`'s table surgery. Smallest possible step,
   no behaviour change, and it removes the last global that the `item_type` hook touches on
   every declaration.
2. **Group 2, neutral-term cache.** Already keyed by `TyCtx` (this batch made the row array
   grow instead of evicting row 0). Add the row to `TyCtx` (or keep a map in the `TyCtx`
   arena) and drop `g_reg`/`g_nreg`/`g_capreg`; `g_atexit` disappears with the array.
3. **Group 4, `hir_layout` adapter.** Same shape as the `adt_host`/`tc_layout_ops` fix in
   this batch: hand out a copy allocated in `Sema`'s arena instead of one table whose `cx`
   is overwritten. This is the group most likely to bite first, since `hir_layout_ops` is
   called from the lowering path, not only from the type checker.
4. **Group 7, recursion guards.** Move the demand chain and `elab_path`/`elab_depth` into
   `Sema` (demand) and `Tc` (type elaboration). This is the first change that makes
   *interleaved* compilations possible at all: today both stacks are shared no matter how
   the other groups are fixed. Mechanical, but on hot paths — do it after 1–3 so the
   correctness of the two easy groups is already established.
5. **Group 5, CT expansion context.** Move `g_in_ctfn`, the depth/step counters and
   `g_building_body` into `Sema` (they are already threaded a `Sema *`), and
   `g_when_depth`/`g_when_steps` with them. The depth and fuel budgets are per-tree, so
   they must be per compilation, not per process.
6. **Group 6, CT step counters.** Same destination as 5; they are the same kind of state
   and are cheapest to move together with it.
7. **Group 1, interners.** Make `tc_vec_interner`, `method_interner` and `names_of`
   `Sema`-owned. This is the step that forces group 8's `rules`/`methods` tables to be
   per-`Sema` too, because their `name` symbols come from those interners — which is why it
   comes after the registries are understood, not before.
8. **Group 8, registries.** These are written once, before any `Sema` is built, and read
   afterwards. The fix is not "make them per context" but "make that a checked invariant":
   keep the process-wide tables, register them before the first `Sema`, and assert (in a
   debug build) that no registration happens while a `Sema` is alive. `const_ctor` already
   takes a `Tc *` it ignores (`tc.c:360`); give it a real home as part of this step.
9. **Group 9, dump printers.** Output only; move to `Sema` last, or leave them and document
   that the HIR dump is a process-wide registry.

## 5. Function-local `static`s (measured separately)

| File | Object | Size | What it is |
|------|--------|-----:|------------|
| `ct/ct_api.c` | `serial` | 4 B | counter for generated names (`g`, `g$N`) |
| `ct/ct_target.c` | `host`, `init` | 377 B | cached target configuration built once per process |
| `sema/sci_write.c` | `owned[]` | 48 B | `static const char *const`, read-only; listed because `nm` shows it in the data section |

`serial` is the only one that is both mutable and per-compilation state (two compilations
would share a name counter; harmless, since the names are hints). `host`/`init` are a
deliberate process-level cache of the target, and `owned` is constant.

## 6. What this batch already changed

Three entries in the inventory changed shape in this batch and are recorded here so the next
step does not re-derive them:

- `sema/item_ty.c` (group 3): the index is now an array of pointers, so growing or compacting
  it no longer invalidates `tc->ct`/`tc->wk`. The group still appears in the measurement; the
  move into `Sema` is step 1 above.
- `sema/cterm_arith.c` (group 2): the row array grows instead of replacing row 0 on the
  ninth `TyCtx`. Still global; step 2 above.
- `sema/adt_host.c`, `sema/layout_ops.c`: no longer globals — each `TyCtx` gets its own
  `TyHost`/`LayoutTypeOps` in its own arena. The `ct/hir_layout.c` copy (group 4) is the same
  defect and is left for step 3 because it takes a `Sema *`.
