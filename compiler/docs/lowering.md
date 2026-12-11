
## Stage review (M6b, b50)

Reviewed against language.md §6.8 (mangling), §4.1/§4.8 (integer and float
conversion semantics), §7.1 (shifts), Q70, Q146 and Q161.

Decided and recorded here rather than left implicit:

1. **`cstr_bytes` emits a C string literal**, not a `{0x68, 0x69}` initialiser
   body. The header comment claimed the initialiser form while the code and
   `test_lw_cconst` implement the literal form. The literal form is what the
   emitter needs (a byte string of known length, splices into
   `sc_bytes(N, "...")` and string constants alike), so the header comment was
   corrected; no code change.
2. **`cw_line` and the layout-check machinery live in `cwriter.c`**, not in
   `lines.c`/`lchk.c` as the b15/b16 rows say. Functionality and
   `test_lw_cwriter` cover both; splitting them out would be churn. Keep the
   deviation; `lchk_classify` (C text to LayoutChk id) remains a genuine M6d
   task.
3. **`cname_reserved` returns true for every `sc_`-prefixed identifier.** That
   is the point of the prefix: a generated name can never be shadowed by a
   source name, and a `sc_`-prefixed source identifier is escaped. The b41 row's
   "mangled names are not reserved" is therefore not a property of this
   predicate; the real guarantee (no collision with keywords, C reserved
   identifiers or header names) is what `test_lw_cnames` asserts.
4. **`cint_get` lives in `layout_model.c`** (M6a) and is only declared in
   `cint.h`; `cint.c` provides `cint_lit` alone. Adding a second definition
   would be a duplicate symbol.
5. **Shift helpers are exercised at 8-bit kinds only** in
   `test_lw_chelp_conv`; every other helper family has wider-kind boundary
   coverage. Recorded as a coverage gap, not a defect.
6. Resolved during the stage: `cw_once`'s rehash walked a sparse array and broke
   past ~21 keys; `Cw` gained `cw_arena`/`cw_model`/`cw_set_model` so helpers do
   not fall back to a process-lifetime arena and host widths; cast helpers were
   given one arity; `cctest.h` scratch paths now include the pid so concurrent
   worktrees cannot collide in `$TMPDIR`.

Open for later stages: the emitter must call `cw_set_model(target)` once a
build stage exists, or `c_*`/`usize`/`isize` widths fall back to the host.

## Stage review (M3d) — sugar elimination status

The M3 plan (line 596) lists the sugar forms M3 "must eliminate": `HX_OR`,
`HX_ORELSE`, `HX_TRY`, the `HS_FOR` statement, `HX_BINARY` with a comparison
operator, `HX_INDEX`, `HX_SLICEOP`, `HX_CALL` whose callee is an `HX_MEMBER`
(method call), and `HX_DEREF` applied to a `Deref` type. What M3d actually does:

| sugar | status after M3d |
|---|---|
| `HX_BINARY` comparison (satisfying type) | **eliminated** — `cmp.c` rewrites to `HK_REQCALL` (`PartialEq.equals`, `PartialOrd.lt`/`le`) |
| `HX_MEMBER`-callee `HX_CALL` | **eliminated** — `method.c` rewrites to `HX_CALL` over `HX_QUAL` with an adjusted receiver, or to an `Index`/`Deref` reqcall |
| `HX_OR`, `HX_ORELSE`, `HX_TRY` | **eliminated** — rewritten to `HX_MATCH` with real payload binders |
| `HX_INDEX`, `HX_SLICEOP` | **eliminated** — `HK_INDEX_BI` and `HK_VIEW` |
| `HX_DEREF` over a user `Deref` | **eliminated** into a `Deref.deref` reqcall; built-in wrappers become `HK_DEREF_BI` |
| **`HS_FOR`** | **NOT eliminated** — kept as a typed statement |

### Deviation: `HS_FOR` is not eliminated at M3

`for x in e` stays `HS_FOR` with its iterable typed in place; a range iterable
keeps `HX_OTHER`/`NK_RANGE` and is typed by `check_for_iter` without being
rewritten into an `Iterator.next()` loop. Q185 (`Iterator(T, ?)` then
`IntoIterator(T, ?)` then `Iterator(I, ?)`) is honoured for *checking*, so a
user `satisfy` chain is verified, but no iterator protocol calls are emitted.

Reason: the rewrite is the loop/control-flow lowering that M5's SIR builder owns
(it must place the `next()` call, the `Some`/`None` test and the break edge in a
CFG). Emitting a desugared loop in HIR now would force M5 to undo it.

Consequence for this repository: `tests/desugar` goldens the loop **shape**
(`(for (other range) : i32 …)`), not an `Iterator` desugaring, and
`hir_verify_core` cannot enforce Requirement 37's "no surviving surface sugar"
for `HS_FOR` until M5 rewrites it. Requirement 37 is therefore enforced for all
expression-level sugar and not for `HS_FOR`; the check must be relaxed for that
one statement kind when it is written.

The plan's line 596 should be read as superseded for `HS_FOR`; M5's plan is the
authority for the iterator lowering.

### Requirement 37 enforcement (as implemented)

`hir_verify_core` now enforces two post-conditions on a unit that typed cleanly:

1. **Groundness** — no reachable expression may keep a dangling inference
   variable (`TF_HAS_VAR`). `TF_HAS_PARAM` is *not* checked: a generic
   declaration legitimately mentions its parameters.
2. **No surviving sugar** — `HX_OR`, `HX_ORELSE`, `HX_TRY` and `HX_SLICEOP`
   must be gone.

Both checks are skipped when the unit already has an error: the verifier asserts
the post-condition of a *successful* typing run, and a rejected program is
allowed to leave partial nodes behind (otherwise every error test turned into a
SIGABRT instead of its real diagnostic).

Four documented exemptions, each with a reason:

| form | why it survives |
|---|---|
| `HX_BINARY` with a comparison operator | `cmp.c` only rewrites comparisons on requirement-typed operands; primitives, `bool`/`char`/`ptr` equality stay inline |
| `HX_CALL` over `HX_MEMBER` for `E.from_int` | it is a builtin, not a method dispatch (`check_from_int` handles it in place) |
| `HX_INDEX` | the place is reused by `borrow.c`, `assign.c` and the compound-assignment path instead of being rewritten; only the requirement paths build `HK_INDEX_BI` |
| `HS_FOR` | see the `HS_FOR` deviation above |

Verified directly against a synthetic unit (a scratch build, not committed):
a clean `HX_MATCH` passes, a tail carrying `TF_HAS_VAR` aborts with
"has a non-ground type", and an `HX_OR` tail aborts with "surface sugar kind 25
survived typing".
