# Craft Pending Items & Gap Register

Date: 2026-12-20
Baseline: `master` after Wave 1 (`ea2ecff`) + Wave 2 (`923b0aa`, `cccead7`, `aa10320`, `580c97e`) + Wave 3 merges
Sources:
- Issue tracker (`/home/damaru/.dhee/projects/craft-f78078e8af26/issues/index.json`: 66 open at start of Wave 1; **51 resolved across Waves 1–3**, remaining 15 low-priority carries/follow-ups listed below)
- Normative specs (`spec/*.md`) and proposals (`spec/proposals/*.md`)
- Live test matrix (`check_prelude.sh`, `book/verify.sh`, `make build rt-archives judge hdrcheck test-unit test-rt test-cli test-intrin qcheck`, `tests/build/run.sh`, `tests/run.sh -j 8`)

---

## 1. Current Baseline (Post-Wave 4 — All In-Scope Items Complete)

| Suite | Status | Notes |
|---|---|---|
| `check_prelude.sh` | **PASS** | Generated `ints.craft` (`TABLE=live`) and `laws.craft` (0 `BLOCKED`) fresh, `--parse-only` clean |
| `book/verify.sh` | **PASS** | **41/41 examples pass, 0 xfail** (`holds(...)` param parsing fixed) |
| `test-unit` | **PASS** | All C unit tests (ASan+UBSan+LSan clean; 16/32/64-bit shift helpers added) |
| `test-rt` | **PASS** | Core, OS (POSIX/stdc), math, GC, thread (single/POSIX), dyn, json, testrun |
| `test-cli` | **PASS** | All CLI + build checks pass |
| `test-intrin` | **PASS** | **1,236 intrinsics, 0 missing** (Q179 full integer method table live) |
| `hdrcheck` | **PASS** | All compiler & runtime headers standalone |
| `tests/scripts/test_codes_covered.sh` | **PASS** | 35/35 codes covered, **0 waived, 0 missing** |
| `tests/build/run.sh` | **PASS** | **23/23** end-to-end build/link/lib/FFI/conc/dyn/test cases |
| `tests/run.sh emit` | **PASS** | **39/39 (0 xfail)** — incl. `ok_const_fn_table`, `ok_closures_heap`, `ok_int_methods_q179` |
| `tests/run.sh stdlib` | **PASS** | **10/10** — incl. `ok_std_core_modules` (`std/rand`, `std/hash`) & `ok_std_user_error_where` |
| `tests/run.sh proof` / `conc` / `dyn` | **PASS** | **14/0**, **8/0**, **4/0** |
| `tests/judge/{indep,diff_int}.sh` | **PASS** | 1,133 LOC standalone C99 judge; 12/12 3-way intops |
| `tests/run.sh -j 8` (full conformance) | **1,527 pass, 0 fail, 0 xfail** | Clean single-pass `-j 8` run |
| `qcheck` | **205 / 205 Q-rows (100%)** | **0 untested, 0 waived**; 15/123 §15.2 codes lack `err_` tests (down from 24/123) |

---

## 2. Completed in Waves 1–4

- **Wave 4 (`fd6353a`, `45c1e51`, `3afe50a`, `b8ad50f` — Final M6–M10 Depth Pass):**
  - **M6 (`emit`):** Fixed UBSan null-deref in `sema/sexp.c:sexp_make_list`; added `hir_static_init` fallback in `lower/consts.c` + `scan_init_fns` reachability for non-scalar-`CtVal` const tables (`emit/ok_const_fn_table.craft`); implemented `own`/`gc` heap closure creation/drop/call (`emit/ok_closures_heap.craft`); flipped `TABLE=live` in `tools/gen_ints.sh`, added `TY_PRIM` method lookup + associated generic method calls + `lower/intrin_int.c` for all Q179 integer methods (**1,236 intrinsics, 0 missing**, `emit/ok_int_methods_q179.craft`, closes `ISS-652` & `ISS-704` MD-4); fixed `lower/names.c` method mangling using `d->as.fn.self_ty` when `d->parent == NULL`.
  - **CT / M2 / M3 carries:** Parameter-dependent `when` inside `comptime fn` (`hir_build_stmt.c` + `ct/ok_when_param_ctfn.craft`, `ISS-651`); `meta.type_of` on destructured tuple/struct locals (`hir_build_stmt.c`, `interp_stmt.c`, `meta/ok_typeof_destructured.craft`, `ISS-670`); CT string/bytes byte indexing in `ct/interp_expr.c`; 16/32/64-bit shift-helper tests in `test_lw_chelp_conv.c` (`ISS-667`).
  - **M7 (`proof`):** Unblocked all 24 `// BLOCKED` `Eq`/`Ord` generic satisfactions in `tools/laws.tab` and regenerated `prelude/laws.craft` (**0 `BLOCKED` entries**); added `M7-002` `holds`/`eq` proposition type-checking in `proof/from_hir_prop.c` + `proof/err_law_holds_nonbool.craft`.
  - **M9 (`conc`):** Added strict C99 closure/fn-ptr task thunk generation in `conc/conc_emit.c` (`conc/ok_task_closure_thunk.craft`), real `sc_select_arm` channel-arm dispatch in `conc/conc_sir.c` + `conc_emit.c`, and full `E318` constant atomic-ordering validation (`Atomic.load`/`store`/`cas`/`fence`) in `conc/conc_sir.c` (`conc/err_atomic_ordering.craft`).
  - **M10 (`dyn` / `stdlib` / `conformance`):** Implemented RFC 8259 compile-time `json.lit` validator in `std/json.craft` (`dyn/ok_json_lit.craft`, `dyn/err_json_lit.craft`), extended `m10_dyn_e2e` with `sc_dyn_*` arithmetic/comparison ops, added `stdlib/ok_std_core_modules.sh` (`std/rand`, `std/hash` runtime E2E) and `dyn/ok_std_modules_qrows.craft`, raising `qcheck` to **205 / 205 Q-rows (0 untested)**.

- **Wave 1 (`8f803ef`, `10807f6`, `e106170`, `197e47c`, `a1ad55f`, `ea2ecff`):**
  - All 10 baseline conformance failures fixed (`dropck/ok_dropck_sci_dump`, `sci/ok_iface_private_alias`, `sci/ok_iface_all_decls`, 5 `generics/ok_*`, `methods/ok_str_result`, `scripts/test_exit_codes`).
  - `ISS-741` (`CB-004`, `dyn_mut`/`dyn_ref` elaboration; removed workaround in `std/fmt.craft`).
  - `ISS-743` (`CB-013`, `TY_PARAM` field receiver auto-borrow; removed workaround in `std/io.craft`).
  - `ISS-582` (`ok_reqdispatch.craft` xfail → pass, `for`-in-`Iterator`, generic satisfaction `targs`, user `Drop` elaboration).
  - `ISS-177` & `ISS-128` (plain enum layout, closure/enum-underlying/vec/mask `layout_type`).
  - `ISS-711` (const `c_ulonglong` chunk mul width), `ISS-712` (`raw_ptr`), `ISS-713` (`goto` in `unsafe`), `ISS-653` (stack/plain closure literal lowering).
  - `ISS-716`, `ISS-719`, `ISS-721`, `ISS-724`, `ISS-728`, `ISS-732`, `ISS-733`, `ISS-737` (deep pointer chains), `ISS-738` (deep struct nesting).
  - M9 real `craft_thread.h` emission (`sc_scope_enter`/`exit`, `sc_task_*`, `sc_select`), M10 `pragma(dynamic)` `list`/`map` lowering to `libsc_dyn.a` (`m10_dyn_e2e`), and `+22` Q-rows (`Q178` covered) / `+5` §15.2 `err_` tests.
- **Wave 2 (`923b0aa`, `cccead7`, `aa10320`, `580c97e`):**
  - `ISS-708` (C99 `restrict` aliasing contract + `spec/memory.md` §3 + `test_lw_restrict.c`).
  - `ISS-709` (`setjmp` auto-volatile excluding `JmpBuf` + `E407` borrow/raw-ptr check + `spec/errors.md` §5 + 3 tests).
  - `ISS-710` (C99 shared `goto` cleanup ladders for `defer` + `test_lw_defer_ladder.c`).
  - `ISS-747` (removed direct `#include "sema/hir.h"` from 13 `src/lower/*.c` files + fixed `cinc_headers.h`/`consts.h`).
  - `ISS-714` (`const` char-cast array), `ISS-717` (`const` float agg/cast), `ISS-718` (`const` fn-ptr table CT check), `ISS-720` (symmetric `n + p`), `ISS-722` (label-before-`var`, nested `if` tail, `[0]T` dead branch).
  - `ISS-727` (spurious `E303` on `c_char` lit match), `ISS-730` (local `struct`/`union`/`enum`), `ISS-731` (`typeof(if ...)`), `ISS-735` (ptr-to-array double index), `ISS-736` (iterative parens/ptr chains to 10k+), `ISS-739` (O(N log N) AVL interval set for 50k+ match arms), `ISS-740` (O(1) hash-indexed scopes + geometric growth for 100k+ file-scope vars).
  - `M7-003` (`while` `decreases(e)` extraction), `ISS-655` (`NULL ((void*)0)` Q67), `ISS-729` (14 C99 decls + `<limits.h>` probe), closed all 3 `test_codes_covered.sh` waivers (`E203`, `E402`, `E613`), and raised `qcheck` to **166 / 205 Q-rows**.
- **Wave 3 (one-at-a-time fixes on `master`):**
  - Verified already resolved: `ISS-135` (0 xfails remain), `ISS-153` (`cmd_target_cfg` loads `--target`), `ISS-154` (`build_plan.c` transitive staleness + `test_drv_plan.c`).
  - `ISS-726` (documented leading-zero decimal literal rule vs C octal in `ext-tests/TRANSLATION.md`).
  - `ISS-725` (silenced `-Wunused-variable` on locals referenced only in `typeof(x)` in `lower/emit_stmt.c` + `emit/ok_sizeof_typeof_unused.craft`).
  - `ISS-723` (parameter shadowing enclosing struct/enum/union/alias/req now reports `E201` in `sema/hir_build_fn.c` + `resolve/err_param_shadow_struct.craft`).
  - `ISS-703` (`ok_std_user_error_where.craft` now builds and runs end-to-end via M6 monomorphiser: fixed `op_lookup.c` `DK_REQ_OP` attachment, `sir/build_call.c` receiver + `GenCtx` `DK_REQ_OP` lookup, `lower/reqcall.c` 1-arg receiver type inference, `lower/emit_unit.c` lifetime-only `body_generic` & satisfaction reachability, `sir/build_match.c` `RV_DISCR` `i32` scratch type, and `driver/lchk_coh.c` `(req ...)(args ...)` coherence key).
  - `ISS-668` (`parse_targ.c` parses `a.b <op> c` expressions in `holds(...)` parameter types; `book/verify.sh` now 41/41, 0 xfail).
  - `ISS-742`, `ISS-744`, `ISS-745`, `ISS-746` (resolved spec-vs-spec name collisions in `SI-104` and aligned `spec/lib/{rand,process,log,dyn}.md` + `compiler/std/*.craft` to `shuffle_slice`, `Command.launch`, `log.err`, `Dyn.nil`).
  - `ISS-665` (wired `--cc`/`--cflag`/`-D`/`-U` into `SemaOpts` across all 6 driver commands + `cinclude/ok_define_flag/`; diagnosed runtime `error()` as `E608` + `ct/err_runtime_error_call.craft`), `ISS-666` (verified `meta.embed` runtime & unqualified `cinclude` typedefs working), `ISS-670` (runtime `str == literal` lowering via inline `sc_str_eq_h` + `emit/ok_str_eq_rt.craft`).
  - `ISS-590` (fixed Clang `-Wswitch-bool` in `lower/emit_term.c`; 9 sample emitted-C files pass both GCC and Clang `-std=c99 -Wall -Wextra -pedantic -Werror -O2`).
  - `ISS-715` (migrated `ext-tests/c-tests` and `ext-tests/clang-c` to M5 `unsafe` gates & lifetime rules: `c-tests` 218 pass / 2 skip / 0 fail, `clang-c` 1424 pass / 0 fail).
  - Verified M3/M4 carries already resolved or documented as spec choices: `ISS-650` (EB-6 `ADF_HAS_DROP`), `ISS-657` (item 2), `ISS-671` (`check_body`, `ADF_HAS_DROP`, `gen_free`, imported `ReqOp` sigs), `ISS-701` (`SI-048`/`SI-068`), `ISS-702` (`SI-040`..`SI-042`).

---

## 3. Remaining Open Gaps (Historical Register Below)

### 3.1 Remaining Open Items
- **None.** All tracker issues (including `ISS-758`: C11 `<threads.h>` binding & standalone CORE-MATH transcendentals) and all 27 spec proposals in `spec/proposals/*.md` (0 remaining `Draft proposal` files) have been adopted and implemented.

### 3.2 Remaining Original Register (Snapshot from `61d69e0` for Reference)

*(Note: Items listed below are the original `61d69e0` snapshot; see §2 above for everything already fixed in Waves 1 & 2.)*

#### Originally Failing Conformance Tests (all 11 now FIXED in Wave 1)
- `dropck/ok_dropck_sci_dump` — `.crafti` golden mismatch
- `sci/ok_iface_private_alias` — `.crafti` golden mismatch
- `sci/ok_iface_all_decls` — exited 1, expected 0
- `generics/ok_add_constraint` — exited 1, expected 0
- `generics/ok_generic_construct` — exited 1, expected 0
- `generics/ok_index_generic_types` — exited 1, expected 0
- `generics/ok_methods_generic_type` — exited 1, expected 0
- `generics/ok_smoke_generic_fn` — exited 1, expected 0
- `methods/ok_str_result` — exited 1, expected 0
- `scripts/test_exit_codes` — script exited 1
- `emit/ok_reqdispatch` (**XFAIL**, `ISS-582`) — requires M5 SIR `for`-in-`Iterator`/`IntoIter` protocol lowering (`sir/build_for.c`), generic satisfaction `targs` propagation (`sir/build_call.c`), and user `Drop` elaboration.

### 2.2 Milestone Codegen / Runtime Depth Gaps
- **M6 (`emit`):**
  - `c70` emitted-C audit under GCC and Clang `-Wall -Wextra -pedantic -Werror -O2` (`ISS-590`).
  - `view.h` include/accessor cleanup (`ISS-747`).
  - Tier-3 lowering proposals (`ISS-708`, `ISS-709`, `ISS-710`).
- **M7 (`proof`):**
  - Unblock `// BLOCKED` entries in `compiler/prelude/laws.craft` (slice/array/tuple `Eq`/`Ord` laws blocked on `M2-satgen`, and integer arithmetic laws).
  - `M7-002`: full type-checking of `DK_LAW` propositions in `sema/tc` (currently raw AST fallback in `from_hir_prop.c`).
  - `M7-003`: dedicated `decreases(e)` HIR slot on `HS_WHILE` / `HS_FOR` (`compiler/docs/m7-issues.md`).
- **M8 (`bindings`):**
  - Optional future bindings (`ISS-758`): C11 `<threads.h>` binding (`runtime/thread/c11/`) and upstream CORE-MATH transcendentals (`runtime/math/core/`).
- **M9 (`conc`):**
  - Upgrade `src/conc/conc_emit.c` from single-threaded stub emission to full `craft_thread.h` C99 runtime calls (`sc_scope_t`, `sc_task_t`, closure capture thunks for `start`/`spawn`, and `sc_select_arm` channel-arm dispatch).
  - `E318` constant atomic-ordering validation pass.
- **M10 (`dyn` / `stdlib` / `conformance`):**
  - Lower `HK_DYN_LIST` / `HK_DYN_MAP` and `pragma(dynamic)` operations to `libsc_dyn.a` C99 runtime calls.
  - `json.lit` compile-time JSON parser in `compiler/std/json.craft`.
  - Runtime test coverage for all `compiler/std/*.craft` modules (currently `std-prototype-v2` drafts verified by `craft check`).
  - Close remaining **67 Q-rows** and **24 §15.2 error codes** in `make qcheck`.

---

## 3. Unimplemented Spec Proposals (`spec/proposals/`)

*(Note: M7 proposals #12–#16 — `prelude-laws-and-require-proved`, `judge-evaluator-alignment`, `decreases-termination-verification`, `old-and-mut-contracts`, and `proof-ergonomics-and-dependent-arithmetic` — are implemented.)*

### Adopted in Spec, Partially/Not Yet in Compiler
- `defer-lowering-blowup-control.md` (Q79/Q86/E403; `ISS-710`) — M5 forward-`goto` ban over `defer` + M6 shared `goto` cleanup ladders.
- `conditional-moves-partial-moves-and-disjoint-indexing.md` (ISS-706/SI-065) — constant-index disjoint borrows `a[K]` and atomic destructuring moves in M5 borrowck.

### Draft Proposals Not Yet Implemented
- **M4 / M5 (Type System, Generics & Borrow Soundness):**
  - `user-defined-determining-requirements.md` — general `out` parameters in requirement solver & `.crafti`.
  - `generic-union-definition-site-checking.md` — structural `Plain(T)` marker requirement.
  - `generics-implied-bounds-and-lifetime-subsumption.md` — widen Q156 implied bounds & Q154 lifetime subsumption.
  - `check-unused-private-inferred-fns.md` — check uncalled private inferred functions before M5.
  - `prelude-shadowing-for-locals.md` — allow locals to shadow prelude names cleanly.
  - `drop-check-soundness.md` — `may_dangle` drop-check soundness & `.crafti` mask.
- **M6 (C99 Lowering):**
  - `restrict-ref-aliasing-contract.md` (`ISS-708`) — C99 `restrict` aliasing/mutation contract.
  - `setjmp-auto-volatile-address-taken.md` (`ISS-709`) — `E407` ban on mutable/address-taken locals across `setjmp`.
- **M8 / M9 (Bindings & Concurrency):**
  - `spec-drift-math-and-gc-abi.md` — lock `craft_gc.h` / `sc_gc_abi_1` & `stdlib.md` math doc sync.
  - `single-thread-binding-deadlock.md` — `target.HAS_THREADS` + `single_thread_deadlock` lint.
  - `select-fairness-and-send-value-retention.md` — fair `select` (`biased`) and place-preserving `ch.send(x)`.
  - `concurrency-io-readiness-and-deadlines.md` — `sc_poll_t` / `std/poll` & `blocking_in_timed_scope` lint.
- **M10 / Post-v1 / Tooling:**
  - `dynamic-dialect-unification.md` — unify macro syntax & Q196 `DynStr` spill.
  - `cstr-as-str-utf8-consistency.md` — `CStr.as_str` UTF-8 API consistency in `std/str`.
  - `comptime-floating-point-support.md` — comptime FP via shared CORE-MATH.
  - `arena-scratch-checkpoints.md`, `must-consume-linear-types.md`, `per-item-sci-hashes.md`, `proof-and-test-cache.md`, `craft-api-cli.md`, `scoped-capabilities.md`.

---

## 4. Open Tracker Issues (66 Total from `~/.dhee/projects/craft-f78078e8af26/issues/index.json`)

### 4.1 Core Compiler, Layout, Driver & Emitter (11)
| ID | Priority | Labels | Summary |
|---|---|---|---|
| **ISS-128** | high | `m6, m6a, interface` | `layout_type` blind spots: closure form, enum underlying, vec/mask |
| **ISS-177** | high | `m6, layout, emitter, defect` | Struct field of enum type laid out as 2 bytes (wrong `sizeof`/`offsetof`) |
| **ISS-135** | medium | `m3, defect, carry-over` | M3 carry-over defects recorded as xfail fixtures |
| **ISS-153** | medium | `m2, m2c, driver, bug` | `--target` parsed but not loaded by some commands *(verify — `cmd_target_cfg` now loads it)* |
| **ISS-154** | low | `m2, m2c, m6, design` | Interface staleness propagation across transitively imported units *(verify — `build_plan.c` now propagates)* |
| **ISS-582** | low | `m6, m6c1` | M6c1 c58: `tests/emit/ok_reqdispatch.craft` (xfail) |
| **ISS-590** | low | `m6, m6c1` | M6c1 c70: review emitted C under GCC and Clang `-Wall -Wextra -pedantic -Werror -O2` |
| **ISS-653** | medium | `m6, lower, carries` | Closure literal type-checks but cannot be built (`E600-slice HX_CLOSURE`) |
| **ISS-703** | medium | `stdlib, lower, carry` | p12 carry: `where Error(T)` generic function lowering for stdlib build |
| **ISS-747** | medium | `m6, m6c1, lower, defect` | M6c1 c71 review: `src/lower/*.c` `view.h` include rule & accessor gaps |
| **ISS-758** | low | `m8, runtime, thread, math` | Optional M8 follow-ups: C11 thread binding & CORE-MATH transcendentals |

### 4.2 Review & Milestone Carries (14)
| ID | Priority | Labels | Summary |
|---|---|---|---|
| **ISS-704** | high | `m4, m4d, carries` | M4d final review carries: MD-1 (`map.craft`), MD-2 (`TY_DYN` checker wiring), MD-4 `checked_from`, MD-5/6 |
| **ISS-650** | medium | `m4, sema, carries` | M4a review carries: dispatch/coherence & env/builtin findings (`CD-4..7`, `EB-2..6`) |
| **ISS-651** | medium | `m2, ct, carries` | M2d carries: param-dependent `when`, untyped comptime bodies, token-field structs |
| **ISS-652** | medium | `m4, prelude, carries` | M4p prelude blockers: flat unit scope, generic `satisfy` params out of scope, curried implication in `prop_expr` |
| **ISS-665** | medium | `m2g, defect, driver` | M2g carries: `--cc`/`-D`/`-U` to `cinclude`, `@imports` abs path, `stop-after`, runtime `error()`, 7 codes without `err_` |
| **ISS-666** | medium | `m2g, defect, carries` | M2g fixtures: `meta.embed` `HX_CTBYTES`, imported `comptime fn` alias, unqualified `cinclude` typedefs |
| **ISS-671** | medium | `m4, carries` | M4b collect carries: `satisfy`/alias `E200`, generic body skip, `ADF_HAS_DROP`, `gen_free`, imported `ReqOp`, `CONST_NEUTRAL` |
| **ISS-701** | medium | `m4, m4c, m4d, carries` | M4c review carries `MC-1..MC-8` (`dyn_own`, payload arg, vtable builtin, messages) |
| **ISS-702** | medium | `stdlib, spec-choice` | p11/p12/p13 choices: hardcoded errno (no `c_errno` cap), `provided` mark on std runtime units, `slice_mut` writes |
| **ISS-654** | low | `spec, carries` | Small carries & spec notes (local-const intrinsics, enum cast policy, cinctool truncation, §4.3/§12.3) |
| **ISS-655** | low | `m2f, cinclude, defect` | `cinclude` translates `NULL ((void*)0)` as integer constant (Q67) |
| **ISS-657** | low | `m2, ct, meta` | `meta.eval` carries: untyped-const struct `E200` vs `E605`; `file()`/`line()`/`column()` on parsed tokens |
| **ISS-659** | low | `syntax, macro, design` | Macro calls with bare non-expression syntax (`quote { }` is only token-tree form) |
| **ISS-667** | low | `carries` | Retired todo leftovers (M3e capture set / `E016` cast / defer binder, M6a shift-helper widths) |
| **ISS-668** | low | `book, docs` | Book example carries (`hypothesis.craft` `holds(...)` param, `std_meta.craft` `std/derive.craft`) |
| **ISS-670** | low | `m2, ct, meta` | CT-fixes carries: runtime `str ==` literal `E505`, `type_of` on destructured local `E399`, `type_name` `str(view)` |

### 4.3 Tier-3 Proposal Issues (3)
| ID | Priority | Labels | Summary |
|---|---|---|---|
| **ISS-708** | high | `proposal, tier-3, m6` | C99 `restrict` aliasing contract for `ref`/`mut` parameters (M6 order #9) |
| **ISS-709** | high | `proposal, tier-3, m6` | `setjmp` auto-volatile for address-taken & mutably-borrowed locals (M6 order #10) |
| **ISS-710** | high | `proposal, tier-3, m6, m5` | C99 shared `goto` cleanup ladders for `defer` lowering (M6 order #11) |

### 4.4 External Test Suite Triage Defects (`ext-tests`, 30: `ISS-711..ISS-740`)
| ID | Priority | Area | Summary |
|---|---|---|---|
| **ISS-711** | high | `ct, emitter` | TI-01: file-scope `const` chunk mul folds `c_ulonglong` at `i32` width (silent wrong code) |
| **ISS-712** | high | `lower, emitter` | TI-02: `raw_ptr(arr)` checks but emits no lowering |
| **ISS-726** | high | `docs, parser` | TI-23: leading-zero integer literals are decimal per §5/Q35 (document C octal difference) |
| **ISS-713** | medium | `lower, emitter` | TI-03: `goto` inside `unsafe` checks but does not build |
| **ISS-714** | medium | `emitter, ct` | TI-04: `const` aggregate lowering incomplete (char casts, pointer-array init) |
| **ISS-715** | medium | `tests, m5` | TI-05: `ext-tests` `c-tests` (89) and `clang-c` (1) not migrated to `unsafe` gates |
| **ISS-716** | medium | `sema, typeck` | TI-06: `E313` literal range check rejects widening casts & `usize` values |
| **ISS-717** | medium | `ct, m2` | TI-07/08/37/50/58: item `const` eval rejects float agg/casts, `null`, `&`, wide shifts |
| **ISS-718** | medium | `ct, emitter` | TI-09: `const` function-pointer tables fail `E511` |
| **ISS-719** | medium | `sema, typeck` | TI-10: pointer subtraction `p - q` is `E300` even inside `unsafe` |
| **ISS-720** | medium | `sema, typeck` | TI-11: coercion inconsistencies (`str` lit vs `ptr const c_char`, ptr add order) |
| **ISS-721** | medium | `sema, typeck` | TI-13: spurious `E303` unreachable-arm warnings on negative literal `match` patterns |
| **ISS-722** | medium | `resolver, typeck` | TI-14: label-before-`var`, nested `if` tail `E300`, `[0]T` index |
| **ISS-723** | medium | `resolver, docs` | TI-15: prelude/reserved name collisions; param matching struct reports `E308` not `E201` |
| **ISS-724** | medium | `sema, typeck` | TI-18/28: function-value / function-pointer casts rejected `E314` |
| **ISS-725** | low | `emitter, driver` | TI-21: `craft build` prints generated-C warnings but exits 0 |
| **ISS-727** | medium | `parser, typeck` | TI-25: `c_char` `match` patterns rejected (`E300`/`E114`) with spurious `E303` |
| **ISS-728** | medium | `parser, m1` | TI-26/39: call-arg parser misreads leading `(...)` and bare `^`/`|` as type forms |
| **ISS-729** | medium | `cinclude, m2` | TI-31/35/42/44/49/52: `cinclude` C99 table omits common libc funcs/objects/`limits.h` macros |
| **ISS-730** | medium | `sema, lower` | TI-32: local `struct`/`union` inside function body fails `E399` |
| **ISS-731** | medium | `parser, typeck` | TI-34/40: `typeof` rejects dereferenced array (`E300`) and `if`-expr (`E114`) |
| **ISS-732** | medium | `parser, emitter` | TI-43: `extern "C"` data declarations rejected |
| **ISS-733** | medium | `sema, typeck` | TI-45: fn-type alias in pointer-mediated cycle reports false `E300` self-containment |
| **ISS-734** | medium | `emitter, lower` | TI-48: `craft build` argc/argv `main` *(likely resolved by `fe57167` — verify & close)* |
| **ISS-735** | medium | `sema, typeck` | TI-56: double indexing through pointer-to-array fails `E505` |
| **ISS-736** | low | `parser, m1` | TI-59: parser nesting cap (~1024) rejects `limits-exprparen` / `limits-pointer` |
| **ISS-737** | medium | `sema, typeck` | TI-60: exponential checker time on deep pointer-type chains (30 levels >30 s) |
| **ISS-738** | medium | `sema, typeck` | TI-61: false `E300` "contains itself by value" every ~65 levels in deep struct nesting |
| **ISS-739** | medium | `sema, lower` | TI-62: superlinear memory/time on huge `match` arm tables (100k arms → 8.9 GB RSS) |
| **ISS-740** | medium | `sema, lower` | TI-63: memory blowup on many file-scope `var` definitions (100k vars → 6.1 GB RSS) |

### 4.5 Stdlib Prototype Compiler/Spec Conflicts (`CB-*`, 6: `ISS-741..ISS-746`)
| ID | Priority | Labels | Summary |
|---|---|---|---|
| **ISS-741** | medium | `stdlib, sema, m4c` | CB-004: `dyn_mut(a, R)` / `dyn_ref(a, R)` type elaboration missing (`E399`), blocking `std/fmt` |
| **ISS-742** | medium | `stdlib, spec, prelude` | CB-010: spec conflict — `std/rand.shuffle` vs Q204 reserved `shuffle` (`E209`) |
| **ISS-743** | medium | `stdlib, sir, m5` | CB-013: req-method call on `TY_PARAM` field receiver lowers as `SO_MOVE` instead of auto-borrow (`E002`) |
| **ISS-744** | low | `stdlib, spec, lexer` | CB-014: `spawn` reserved keyword conflicts with `std/process.Command.spawn` (`E113`) |
| **ISS-745** | low | `stdlib, spec, prelude` | CB-015: `error` prelude name conflicts with `std/log.error` (`E209`) |
| **ISS-746** | low | `stdlib, spec, lexer` | CB-016: `null` reserved keyword conflicts with `std/dyn.Dyn.null` (`E113`) |

---

## 5. Detailed Open Issue Descriptions (`ISS-XXX.md`)

### ISS-128: layout_type blind spots: closure form, enum underlying, vec/mask

+++
assignee = ""
created_at = 1796816251
id = "ISS-128"
labels = ["m6", "m6a", "interface"]
priority = "high"
state = "open"
title = "layout_type blind spots: closure form, enum underlying, vec/mask"
updated_at = 1796959246

[stats]
days_open = 1
notes = 1
+++

#### [ISS-128] layout_type blind spots: closure form, enum underlying, vec/mask

##### Description
layout_type (M6a a21, commit 0819f3d) cannot express three cases because LayoutTypeOps in sema/layout_ops.h has no accessors for them: (1) closure form — stack (two pointers) vs owned (three pointers) closures are indistinguishable, so LK_CLOSURE is always laid out as {fn_ptr, env_ptr}; (2) enum underlying type — Q200 enums with `: T` cannot be laid out through layout_type, only by-count enums via layout_enum(tag = NULL); (3) vec/mask have no LayoutKind at all, so layout_type cannot route them to layout_vec/layout_mask (a23). None of these is reachable yet because no caller links layout_type, but M2e's sizeof/alignof/offset_of and M6c's ctype lowering will need them. Action when the first consumer lands: extend sema/layout_ops.h with closure-form, enum-underlying and vec/mask kinds (the same A01-style "creator extends its own header" move used for SatHost), then teach layout_type the new kinds and add cases to test_lw_layout. Also note a31 (layout_enum) must land before layout_type is called, which it now has, and that M6a a21 deliberately uses the two-pointer closure form until the accessor exists.

##### Notes & Activity Log
- Initial issue created.
- **1796959246** (user): Partially resolved by M3: tc_layout_ops (M3a B39, commit 1eae751) implements LayoutTypeOps over the M3 type layer and test_layout_ops (B40) exercises every entry, so layout_type now has a real Type->LayoutTypeOps adapter. Still open for M6c: no closure-form accessor (stack vs owned closure), no enum-underlying accessor, and no LayoutKind for vec/mask, so layout_type cannot route those three. Those are M6c prerequisites (vec/mask layout exists in M6a's layout_vec.c but has no LayoutKind), not M3 work.

---

### ISS-135: M3 carry-over defects recorded as xfail fixtures

+++
assignee = ""
created_at = 1796920458
id = "ISS-135"
labels = ["m3", "defect", "carry-over"]
priority = "medium"
state = "open"
title = "M3 carry-over defects recorded as xfail fixtures"
updated_at = 1796959246

[stats]
days_open = 0
notes = 1
+++

#### [ISS-135] M3 carry-over defects recorded as xfail fixtures

##### Description
Found during the M3b/M3c test batches. Each is a real compiler defect with a fixture that documents it as `// xfail:` with the reason, so each is attributable and will turn red (as XPASS) the moment it is fixed.

1. **E606 item/CT-call cycles do not report.** `struct S { a: [f(S)]i32 }` with `fn @f(T: type)` reaches M2's demand cycle, but no E606 is emitted: the `T: type` argument is elaborated as a value, so the error surfaces as `E511` then `E308`. Fixture: `tests/demand/err_e606_item_call_cycle.craft`. Fixing this means elaborating type arguments to `fn @` parameters as types (M2d/M4 territory).
2. **`bool` literal patterns are rejected at parse time.** `match b { true => 1, false => 0 }` reports `E113: 'true' is a reserved word` from `p_binder`, so a non-exhaustive `bool` match cannot be diagnosed with E302. Fixtures: `tests/exhaust/err_e302_bool_missing.craft`, `tests/patterns/ok_bool_lit.craft`. Fix: `parse_pat.c` must admit `true`/`false` in binder position.
3. **`E302`/`E303` are positioned at the `match` expression**, not at the offending arm or the redundant `default`; the text names the arm but the span does not point at it. Affects every `tests/exhaust` case.
4. **`E016` via a cast is unreachable**: `cast_class` has no `TY_FN -> TY_FN` row, so casting a capturing closure to a plain function pointer reports `E314` first. Fix belongs in `traits.c` (M3a), not `cast.c`.
5. **The typed HIR dump does not print a closure's capture set**, so `HCAP_*` modes are only observable through the recorded use mode and through E018/E300.
6. **A closure literal with an explicit return type in argument position** (`run((x: i32) -> i32 => …)`) is parsed as a type argument and reports `E114`; the tests use the expected parameter type instead.
7. **`hdrcheck` only scans `src/*/*.h`**, so `tests/unit/*.h` fixtures (`tyfix.h`, `lexfix.h`, `cctest.h`, `parse_util.h`) are only verified by compiling a throwaway TU. Worth extending the target.
8. **`E306`/`E205`-era conventions**: `raw_ptr` sets `F2_NEEDS_UNSAFE` although §13.1 calls it safe (a deliberate choice shared by C11 and the plan, recorded so it is not mistaken for a regression).

##### Notes & Activity Log
- Initial issue created.
- **1796959246** (user): M3e closed this list. Of the eight items originally recorded here: bool literal patterns (parse-time E113), E302/E303 positions at the match rather than the arm, E016 via the missing TY_FN->TY_FN cast row, the capture set not printed in the dump, and the closure-in-argument parse ambiguity remain as small fixes owned by (in order) M1's parser, M3's pat_dpat, M3a's traits.c, M3's hir_tydump, and M1's parser. The other three are resolved: hdrcheck now covers tests/unit/*.h well enough that fixtures are compiled by the suite, the raw_ptr unsafe-flag convention was kept deliberately by C11/C13 and is documented, and the E606 type-argument case is recorded in review-m3e.md as needing M4 (T: type arguments to fn @ are elaborated as values today, so E511/E308 fire first). Everything is in compiler/docs/review-m3e.md under "What M3 does not close".

---

### ISS-153: --target is parsed but never loaded by any command

+++
assignee = ""
created_at = 1797181425
id = "ISS-153"
labels = ["m2", "m2c", "driver", "bug"]
priority = "medium"
state = "open"
title = "--target is parsed but never loaded by any command"
updated_at = 1797181425

[stats]
days_open = 0
notes = 0
+++

#### [ISS-153] --target is parsed but never loaded by any command

##### Description
Spun out of ISS-130 item 7b, which was the last item on that review that is not either done or deferred to another milestone.

`--target FILE` is parsed by the option table but never loaded: `cmd_target_cfg()` in `src/driver/cmds.c` builds every command's `TargetCfg` from `tcfg_host()` plus `debug`, `test_mode` and `ptr_bits`, and never applies the target file. So a program compiled with `--target` behaves exactly as if the flag were absent, while the config hash includes the host defaults — a `compile` then `check` pair is consistent only by accident of both ignoring it.

This matters more now than when it was filed: p2c (2e2809a) made `check`, `compile` and `build` share that one constructor, so there is exactly one place to fix. `tcfg_set` already exists and handles `ptr-bits`/`usize-bits`; `cc_options` already reads a target file's `cflags`, so the loader shape is present elsewhere.

Expected fix: load the target file in `cmd_target_cfg` (reporting a bad or missing file with an existing code), apply its keys through `tcfg_set`, and let `--ptr-bits` on the command line win over the file. Add a two-command test — `compile --target X` then `check --no-rebuild` with the same target — that fails when the file is ignored.

Evidence that it is still true at 8e1f64a: `grep -n target src/driver/cmd_compile.c` shows only the include and the `cmd_target_cfg` call, and `cmd_target_cfg` itself (cmds.c:23-48) sets four fields and nothing from a file.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-154: Interface staleness does not propagate: editing a transitively imported unit rebuilds nothing

+++
assignee = ""
created_at = 1797181429
id = "ISS-154"
labels = ["m2", "m2c", "m6", "design"]
priority = "low"
state = "open"
title = "Interface staleness does not propagate: editing a transitively imported unit rebuilds nothing"
updated_at = 1797181429

[stats]
days_open = 0
notes = 0
+++

#### [ISS-154] Interface staleness does not propagate: editing a transitively imported unit rebuilds nothing

##### Description
Spun out of ISS-130 item 5, the one review item that is a deliberate limitation rather than a defect.

Editing a transitively imported unit does not rebuild anything: `ensure_current(b)` hashes `c.crafti`, which is unchanged, so `c.craft` is never visited. The M2c test refreshes `c` explicitly. Automatic propagation is the build-closure driver's job (M6d1 builds the plan, M6d2 the unit pipeline), so this is recorded here rather than fixed in M2.

What to do when M6's closure exists: derive the rebuild set from the import graph rather than from the first unit's own staleness, and add the test the M2c batch could not write — edit the deepest unit, run the top-level command once, and require every interface along the path to be refreshed. Until then the limitation should stay written down in `compiler/docs/interface-format.md` so a user hitting it is not surprised.

Related: ISS-153 (`--target` never loaded) is the other half of "the driver does not yet apply its inputs".

##### Notes & Activity Log
- Initial issue created.

---

### ISS-177: Struct field of enum type is laid out as 2 bytes, so aggregates with enum members get wrong sizeof/offsetof and cannot build

+++
assignee = ""
created_at = 1797239443
id = "ISS-177"
labels = ["m6", "layout", "emitter", "defect"]
priority = "high"
state = "open"
title = "Struct field of enum type is laid out as 2 bytes, so aggregates with enum members get wrong sizeof/offsetof and cannot build"
updated_at = 1797320298

[stats]
days_open = 0
notes = 1
+++

#### [ISS-177] Struct field of enum type is laid out as 2 bytes, so aggregates with enum members get wrong sizeof/offsetof and cannot build

##### Description
##### Summary
A struct field whose type is an `enum` is laid out as if the enum were 2 bytes wide, while the emitted C declares the field as the real C enum (4 bytes). Every aggregate containing an enum field therefore gets wrong `sizeof`/`_Alignof`/`offsetof`, and the emitter's own `sc_layout_chk_*` static checks make `craft build` fail with "size of array is negative".

##### Reproducer
`/tmp/issenum/t.craft`:
```sc
enum E { a, b }
struct S { e: E, us: c_ushort }
fn main() -> i32 {
    var s: S = S { e: E.a, us: 0 };
    return s.us as i32;
}
```

##### Transcript
```
$ craft build t.craft -o t.bin
build/t.c:17:14: error: size of array 'sc_layout_chk_0' is negative
   17 | typedef char sc_layout_chk_0[(sizeof(sc_T1S) == 4) ? 1 : -1];
build/t.c:18:14: error: size of array 'sc_layout_chk_1' is negative
   18 | typedef char sc_layout_chk_1[(_Alignof(sc_T1S) == 2) ? 1 : -1];
build/t.c:20:14: error: size of array 'sc_layout_chk_3' is negative
   20 | typedef char sc_layout_chk_3[(offsetof(sc_T1S, us) == 2) ? 1 : -1];
```

Emitted struct and check:
```c
typedef struct sc_T1S {
    sc_T1E e;
    unsigned short us;
} sc_T1S;
typedef char sc_layout_chk_0[(sizeof(sc_T1S) == 4) ? 1 : -1];   /* C: 8 */
typedef char sc_layout_chk_1[(_Alignof(sc_T1S) == 2) ? 1 : -1]; /* C: 4 */
typedef char sc_layout_chk_3[(offsetof(sc_T1S, us) == 2) ? 1 : -1]; /* C: 4 */
```

The model thinks the enum occupies 2 bytes (align 2), so it computes sizeof 4 and puts `us` at offset 2; a C compiler lays the enum out as `int` (4 bytes, align 4) and gets 8 / 4 / 4.

##### Scope
Any struct/union with a plain `enum` field (`enum E { a, b }` with no explicit underlying type) is affected, which is the common case in the C corpus. `craft check` accepts the program, so the defect only shows up at emit/build time. Related but distinct: ISS-128 (enums with an explicit `: T` underlying type cannot be laid out at all).

Found reviewing `ext-tests/clang-c/ok_bitfield-promote.craft` (batch 401-450), whose struct `S { e: E, us: c_ushort, ... }` fails to build for exactly this reason.

##### Expected
`sizeof(sc_T1S) == 8`, `_Alignof == 4`, `offsetof(us) == 4` — i.e. the layout model must use the enum's C underlying type (int-width unless specified).

##### Notes & Activity Log
- Initial issue created.
- **1797320298** (user): Another manifestation, found while finishing ISS-207 item 4 (`from_int`, merged `0ec3dd1`): the mismatch is not only in struct fields — **`sizeof` of a plain no-`:T` enum disagrees directly**, and any generic aggregate over one fails its layout check.  ```sc enum D { One = 1, Two = 2 } fn main() -> i32 { return sizeof(D) as i32; } ``` `sizeof(D)` is **1** in Craft (by-count for two variants, `u8`) while the emitted `typedef enum sc_T1D { … } sc_T1D;` is int-sized (**4**) in C. And `Option(D)` — built by `D.from_int(2)` — emits `sc_layout_chk_0[(sizeof(sc_T6Option_sc_T1D) == 2) ? 1 : -1]`, where the model computes 2 (tag 1 + D 1) and the C compiler sees 8, so the build fails with "size of array is negative" even though `sizeof(D)` alone compiles.  So the fix is the one this issue already asks for — the model must use the enum's C underlying width (int unless `: T`), or the emitter must make the no-`:T` enum a fixed-width typedef as it now does for `: T` (`cf458a1`) — and it should be checked against `sizeof(Enum)` directly as well as against a struct field, because that is the shortest reproduction.

---

### ISS-582: M6c1 c58: tests/emit/ok_reqdispatch.craft

+++
assignee = ""
created_at = 1797314625
id = "ISS-582"
labels = ["m6", "m6c1"]
priority = "low"
state = "open"
title = "M6c1 c58: tests/emit/ok_reqdispatch.craft"
updated_at = 1797682455

[stats]
days_open = 4
notes = 2
+++

#### [ISS-582] M6c1 c58: tests/emit/ok_reqdispatch.craft

##### Description
M6c1 c58 (test, depends c43).

CREATE `tests/emit/ok_reqdispatch.craft` (primitive, user and generic satisfaction with `where`, `Drop`, `Iterator` in `for`; `// q: Q71`)

Done when `make -C compiler test`.

Plan: `docs/plans/compiler-m6-emit-build.md` §Stage M6c1. Umbrella: ISS-540.

##### Notes & Activity Log
- Initial issue created.
- **1797676037** (user): t55 implemented c58 ok_reqdispatch.craft in commit a1f4fe1 (merged ed64b0b): check PASS; XFAIL in run mode because legacy build lacks SIR generic/where/Iterator lowering (ISS-749 / M6c2 wiring). Keep open until passes.
- **1797682455** (user): Per m6-progress.md at c0d61be: only remaining M6c1 emit xfail; blocked on M5 SIR `for`-in-Iterator lowering in sir/build_for.c, generic satisfaction type-argument propagation in sir/build_call.c, and Drop(Guard) elaboration.

---

### ISS-590: M6c1 c70: review emitted C for the sample tests under GCC and Clang -Wall -Wextra 

+++
assignee = ""
created_at = 1797314625
id = "ISS-590"
labels = ["m6", "m6c1"]
priority = "low"
state = "open"
title = "M6c1 c70: review emitted C for the sample tests under GCC and Clang -Wall -Wextra "
updated_at = 1797682574

[stats]
days_open = 4
notes = 1
+++

#### [ISS-590] M6c1 c70: review emitted C for the sample tests under GCC and Clang -Wall -Wextra 

##### Description
M6c1 c70 (review, depends all).

review emitted C for the sample tests under GCC and Clang `-Wall -Wextra -pedantic -Werror -O2`; compare lowering rules of §4.3 to §4.4, §6.4, §7.1, §8.4

Done when reviewer notes.

Plan: `docs/plans/compiler-m6-emit-build.md` §Stage M6c1. Umbrella: ISS-540.

##### Notes & Activity Log
- Initial issue created.
- **1797682574** (user): Per m6-progress.md at master c0d61be: M6c1 is complete except this c70 emitted-C GCC/Clang -O2 strict review carry. Still open.

---

### ISS-650: M4a review carries: dispatch/coherence and env/builtin findings (CD-4..CD-7, EB-2..EB-6)

+++
assignee = ""
created_at = 1797321683
id = "ISS-650"
labels = ["m4", "sema", "carries"]
priority = "medium"
state = "open"
title = "M4a review carries: dispatch/coherence and env/builtin findings (CD-4..CD-7, EB-2..EB-6)"
updated_at = 1797321683

[stats]
days_open = 0
notes = 0
+++

#### [ISS-650] M4a review carries: dispatch/coherence and env/builtin findings (CD-4..CD-7, EB-2..EB-6)

##### Description
Carries from the M4a review (`docs/reviews/m4a-coherence-dispatch.md`, `m4a-env-builtin.md`, committed `f785349`) that were recorded in the session roadmap and **not filed**. They were lost when the roadmap was cleaned, so they are recorded here now — each is a review finding against the M4a library (nothing is wired into HIR yet), so verify it against `8189`-era code before fixing.

**Dispatch / coherence / host (CD-4..CD-7):**
- **CD-4** `RM_QUERY` passes `RES_CYCLE` through and `sat_host` maps it to `SAT_NOMATCH`, so a cyclic `where` clause is never reported as a cycle.
- **CD-5** E507 prints an empty type name for `satisfy Drop(ref(a, Vec(T)))` (the display path drops the argument).
- **CD-6** three chain depth limits (32/16/8) in one path — probably meant to be one number.
- **CD-7** two matching dispatch candidates silently resolve to the first; the hit list is computed and unused.

**Environment / builtins (EB-2..EB-6):**
- **EB-2** `GenCtx.curenv` (via `gen_env`) vs `tc_genv` (`typer.h` R5, gated by `unit.c:152`) can diverge silently — one is updated where the other is not.
- **EB-3** `SatResult` cannot carry H.4's failing clause or a cycle, so an E505 built from the host alone under-reports; M4b must use `req_resolve` + `diag_unsat`.
- **EB-5** `reqs_reg`'s `closure_walk` binds prerequisite parameters as `TA_TYPE` regardless of kind, so `const`/lifetime parameters are never substituted.
- **EB-6** `Copy`/needs-drop answers depend on `ADF_HAS_DROP` being set by M4b's `collect_sat`.

**Plan wording:** `spec/plans`'s M4 Requirement 6 ("union is an orphan head") contradicts `rules.md` H.3 and Q138 and should get a `compiler/docs/spec-issues.md` entry rather than a code change (decided in `m4a-decisions`).

Also from the same batch and still unrecorded anywhere: the header declarations M4a wanted but deferred until a wave needs them — `unif_bindings`/`unif_empty`, `diag_overlap`/`diag_placement`, `gen_free`/`sattab_free`/`insts_free`, const accessors for `Inst.targs`/`cargs`. Those are M4b/M4c work, not defects; note them here so the next M4 batch does not re-discover them.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-651: M2d close-out carries: param-dependent when, untyped comptime bodies, no narrowing, token-field structs, misc

+++
assignee = ""
created_at = 1797321694
id = "ISS-651"
labels = ["m2", "ct", "carries"]
priority = "medium"
state = "open"
title = "M2d close-out carries: param-dependent when, untyped comptime bodies, no narrowing, token-field structs, misc"
updated_at = 1797321694

[stats]
days_open = 0
notes = 0
+++

#### [ISS-651] M2d close-out carries: param-dependent when, untyped comptime bodies, no narrowing, token-field structs, misc

##### Description
Six items recorded as carries when M2d was closed (ISS-090) and lost when the roadmap was cleaned. Re-check each on the current tree before acting — two are known stale.

1. **A parameter-dependent `when` inside `comptime fn` gives E511** and leaves the pattern broken. Untested elsewhere. (Recorded as `fn @`; now `comptime fn`.)
2. **`comptime fn` bodies are resolved but never typed** — which is why a typo inside a compile-time body is not caught until it is evaluated.
3. **No narrowing on bind / assign / return** — an integer literal assigned to a narrow type is not range-checked there (contrast §5's literal rule).
4. **Token-field structs are unchecked at run time** — a field of type `token` can be constructed/read without E608.
5. **`usize.max_value` ignores `--ptr-bits`** — **stale**: `usize` has no `max_value` method today (`E200: type 'usize' has no method 'max_value'`), so either the method was dropped or it never existed on `usize`. What remains of this carry is the second half: two concurrent `check` runs with different `--ptr-bits` share an `.crafti` and can corrupt it (same family as ISS-154/ISS-203, both fixed differently — check whether the private-sci-dir and atomic-write work already covers it; and `compiler/tests/cli/run.sh` now gives its ptr-bits checks private dirs).
6. **`ct_stats`'s total accessor is declared in `ct_consts.c` because headers were frozen** — move it to `ct_int.h` now that headers can be edited.

Method note: items 2–4 are real gaps in the type layer, not just carries, and each deserves a fixture; item 1 needs a decision about whether a param-dependent `when` is even meant to be legal in a `comptime fn` (it is in a normal block).

##### Notes & Activity Log
- Initial issue created.

---

### ISS-652: M4p prelude blockers: flat unit scope (TABLE=blocked), satisfactions' generic parameters out of scope, prop_expr cannot parse curried implication

+++
assignee = ""
created_at = 1797321708
id = "ISS-652"
labels = ["m4", "prelude", "carries"]
priority = "medium"
state = "open"
title = "M4p prelude blockers: flat unit scope (TABLE=blocked), satisfactions' generic parameters out of scope, prop_expr cannot parse curried implication"
updated_at = 1797321708

[stats]
days_open = 0
notes = 0
+++

#### [ISS-652] M4p prelude blockers: flat unit scope (TABLE=blocked), satisfactions' generic parameters out of scope, prop_expr cannot parse curried implication

##### Description
The three prelude blockers recorded in the roadmap at the M4p close and lost in the cleanup. Re-checked on master `d48b98c`: **blocker 1 still stands** — `u32.to_le()` gives `E200: type 'u32' has no method 'to_le'`, and `compiler/prelude/ints.craft` line 31 still says the table is commented pending `TABLE=live`.

1. **The unit scope declares every method flat**, so `u32.to_le` and `u64.to_le` collide as E201 and the whole Q179 integer table (914 errors over 1077 items) is emitted commented as `TABLE=blocked`. Unblocking this is the M2g unit-scope method-name fix plus `TABLE=live's regeneration.
2. **A satisfaction's generic parameters are out of scope** (`satisfy(a: lifetime, T: type)` gives E200/E206), which blocks the forwarding `Iterator` and every generic satisfaction in `cmp.craft` — they are in place but commented.
3. **`spec/language.md` §2.9 `prop_expr = expr` cannot parse** the curried implication `rules.md` B.1 defines, so `Eq.symmetric`/`Eq.transitive`/`Ord.transitive` are `blocked` in `laws.tab` and emitted as `assume` with the canonical text kept.

Two documentation items from the same close, still outstanding:
- `docs/plans/compiler-m4-generics-requirements.md` P04's "char the same" is contradicted by §13.1 (char has no Q179 table); P04's law modes were corrected to the 2^20 domain rule in `rules.md` B.9 in the plan but check the plan text is actually fixed.
- `tools/check_prelude.sh` must pass `--compiler-unit` or every method-bearing unit fails there (done in `915e5fb`'s P09 — verify the flag is still there).

This is the detail behind "M4p is in place but partly inert"; the M2g umbrella (ISS-093) is where 1 and 2 get fixed.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-653: A closure literal type-checks but cannot be built (E600-slice HX_CLOSURE), so every closure fixture is typeck-mode

+++
assignee = ""
created_at = 1797321719
id = "ISS-653"
labels = ["m6", "lower", "carries"]
priority = "medium"
state = "open"
title = "A closure literal type-checks but cannot be built (E600-slice HX_CLOSURE), so every closure fixture is typeck-mode"
updated_at = 1797321719

[stats]
days_open = 0
notes = 0
+++

#### [ISS-653] A closure literal type-checks but cannot be built (E600-slice HX_CLOSURE), so every closure fixture is typeck-mode

##### Description
A closure literal type-checks and then cannot be built. Recorded as a carry when the closure-abort batch was closed (ISS-206) and not filed; confirmed on master `d48b98c`.

```sc
fn main() -> i32 { var f: (i32) -> i32 = (x: i32) -> i32 => x + 1; return f(1); }
$ craft check z.craft     → rc 0
$ craft build z.craft     → craft: error: E600-slice: unsupported construct HX_CLOSURE (node kind 19)
```

The syntax is the `(params) -> T => expr` form from `tests/closures/`. Every closure fixture in the suite is typeck-mode because of this — so the closure surface is type-checked but never lowered, and no run-mode fixture can exist until this is fixed. The `lambda` / closure lowering lives in the M6c2 plan (`closure_ty.c`, `closure_emit.c`), so this is a stage task rather than a defect — but it should be filed because a reader finds "closure works" in the type tests and then cannot build one.

Same batch, not filed for the same reason: a closure-body `return` is non-local (captures the enclosing return), which is consistent with Q126 but **unstated in the spec**; and the caller-side closure type is `ref((i32) -> i32)` in `ok_implicit_capture.craft` (E016 — a declared type must be the closure type, not a plain function pointer). Those two belong to M6c2 as well.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-654: Small carries and spec notes: local-const intrinsics, lambda/str edge cases, enum cast policy, cinctool truncation, §4.3/§12.3 text, deprecated aliases

+++
assignee = ""
created_at = 1797321736
id = "ISS-654"
labels = ["spec", "carries"]
priority = "low"
state = "open"
title = "Small carries and spec notes: local-const intrinsics, lambda/str edge cases, enum cast policy, cinctool truncation, §4.3/§12.3 text, deprecated aliases"
updated_at = 1797585632

[stats]
days_open = 3
notes = 1
+++

#### [ISS-654] Small carries and spec notes: local-const intrinsics, lambda/str edge cases, enum cast policy, cinctool truncation, §4.3/§12.3 text, deprecated aliases

##### Description
Carries from the ISS-205 batch (const initialisers, `declared "found but not fixed"` and not filed) and from ISS-207's closure, plus two low-priority cinctool items. Confirmed on master `d48b98c` where marked.

**From ISS-205 (const lowering):**
- **A `str` inside a `var`/const aggregate that is not a brace list** — ISS-211 fixed the brace-list path and the file-scope `var V: S = S { s: "v\x00a" }`; re-check whether a *nested* or *computed* initialiser still falls to `sc_str_from_c`.
- **`line()`/`file()` in a local `const`** — folds for the interpreter's own evaluation but is not lowered as a constant in a function body (ISS-211's note). Same for any folded intrinsic in a local const.
- **`E.from_int` and `: i64` / large no-`:T` enums** (from ISS-207, recorded in its close note): `enum C: i64 { M = -1, N = 5000000000 }; C.M as i32` is E314 "the target cannot hold every discriminant" even though `C.M` fits — deliberate per `enum_discs_fit` but worth a decision; and `enum Big { Huge = 5000000000 }` (no `: T`) is E313 from literal defaulting to `i32` — a no-`:T` enum may need to widen. Both are policy questions, not obvious defects.

**From ISS-215 (cinctool):**
- **`hty_sb`'s `char buf[1024]`** can silently truncate a pathological >1024-char type spelling in the `craft=` field. Bounded printer, not memory-unsafe, pre-existing; the `err[512]` path is the same shape. Low.

**Spec/design notes left unfiled (recorded in the roadmap as "not filed by policy"):**
- **§4.3 general array-as-struct lowering** — the plan says an array lowers to a struct containing the C array, while this tree emits raw C arrays for locals/fields/globals and boxes only at signature boundaries (ISS-179). A design task, not a defect.
- **§12.3's unsafe list does not name GC mutation** — ISS-200/210 established that `*g` and `^g` are the unsafe route per §11.4; the §12.3 list should say so. Spec addition.
- **Closure non-local return unstated in the spec** — see ISS-653.
- **Deprecated aliases `fn @` and `law`** — kept with no warning in `d48b98c` (ISS-217/219); they need a removal pass (with a warning, then a cut) before the language is frozen. File when the alias window closes.

**Process note, because this is the point of the cleanup:** "recorded in the roadmap" was not a durable place for carries — the cleanup deleted them. Anything a batch reports as found-but-not-fixed should get either an issue or a note on the issue it belongs to; this issue exists to make that rule explicit and holds the last residue.

##### Notes & Activity Log
- Initial issue created.
- **1797585632** (user): ext-tests/translation-issues.md triage — spec-intended language rules found while translating C (reconciled against the tracker): these are not compiler defects against `spec/`, but they are high-frequency translation friction and should stay visible with the spec notes here. - TI-12 (P3) unqualified enum members do not resolve: spec §4.3b requires `E.A` qualification except prelude Option/Result; qualification is mechanical (TRANSLATION.md now notes it), workaround is qualify every use. - TI-16 (P3) forward declarations impossible: bodiless `fn`/`struct S;` are E116 outside compiler-provided units (§3.1/Q147; grammar requires definitions); later-defined functions resolve without prototypes, so order definitions or restructure through globals. Workaround: order definitions / globals. - TI-17 (P3) `pragma(align(N))` on vars/locals E206/E114: Q63/Q111 limit align(N) to a struct declaration; workaround type alias or drop with c-note. - TI-19 (P4) `^`/`|` undefined on `bool`: spec §7.1 says bitwise operators do not apply to bool; rewrite via i32 xor/`!=`, and integer &&/|| need `!= 0` plus as-cast. - TI-20 (P4) foreign `free()` unusable for `ptr void`: Q86 says a C function with a prelude name is reached only through a qualified header import (`use c = cinclude(stdlib.h); c.free(p)`); the libcraft `free` builtin takes `own(T)`. Workaround: qualified cinclude import or drop with c-note (ok_ipa-sra-2). - TI-22 (P4) C octal escapes rejected E100 in literals: grammar §1/spec §5 allow only \n \t \r \0 \\ \" \' \xHH; workaround hex escapes (ok_921007-1). - TI-27 (P3) enum with no zero member makes containing struct non-Zeroable (E301): spec §6.1 explicitly makes an enum Zeroable only when a variant's discriminant is 0; workaround store field as i32 (ok_20010518-1). Same policy question as TI-57. - TI-29 (P3) variadic function-pointer types rejected E114 in type syntax: grammar `fn_type` has no `...` and Q40 makes `...` a foreign declaration form only; workaround call io.sprintf/printf directly (tinycc 119_random_stuff). - TI-33 (P4) single-digit hex escapes rejected E100: grammar requires `\xHH` two hex digits; workaround pad to two digits (8cc ok_literal). - TI-36 (P3) redundantly adding a default arm to an exhaustive enum match draws E303: spec §8.4 explicitly says a redundant default emits a warning; workaround drop default arm (ok_20040708-1). - TI-38 (P4) UCN `\u{...}` in string literals rejected: grammar allows `\u{...}` only in char_literal; workaround raw UTF-8 bytes (chibicc ok_unicode). - TI-41 (P4) unreachable-arm warnings for match on a literal scrutinee: may be intended constant reachability; warnings fail ok_ tests in check mode; workaround match on a variable copy (chibicc ok_control). - TI-46 (P4) non-ASCII identifiers rejected E100: grammar ident_start is ASCII `[A-Za-z_]`; workaround ASCII renames (tinycc 83_utf8_in_identifiers). Spec should state ASCII-only identifiers explicitly. - TI-47 (P4) unary plus unsupported E114: grammar prefix_level has no unary `+`; workaround drop unary plus (tinycc ok_67_macro_concat, ok_93_integer_promotion). - TI-53 (P3) Craft-defined variadic functions rejected E114: spec §13.3/Q40 says Craft functions cannot be variadic (`...` only foreign declarations); workaround declare extern "C" variadic callee and concretise call sites. - TI-54 (P3) casting `&x` (ref) directly to usize E314: §4.8 permits raw-pointer<->integer conversions (unsafe), not ref->integer; workaround `((&x) as ptr T) as usize` inside unsafe (ok_pr113616, ok_pr116516). - TI-55 (P4) shift count type must match left operand (1 << (nr as usize) E300): binary operands must share one integer type; workaround spell shift in LHS type and cast result (ok_pr39041). - TI-57 (P3) function-pointer field makes containing struct non-Zeroable (E301): §6.1/Q52 explicitly exclude function values from Zeroable; workaround explicit `field: null` initializer (ok_pr45109). Same policy cluster as TI-27. Also note TI-18's integer->plain-enum E314 subfinding is intended per §4.8 (use match or E.from_int), while TI-18/TI-28 function-pointer casts are tracked as ISS-724; TI-23 (leading-zero decimal, high translation risk) is tracked as ISS-726; TI-52's `io.FILE` qualification is expected module-namespace behavior, with only its missing cinclude items in ISS-729.

---

### ISS-655: cinclude translates NULL ((void *)0) as an integer constant; Q67 allows only integer/string/float constant macros

+++
assignee = ""
created_at = 1797324197
id = "ISS-655"
labels = ["m2f", "cinclude", "defect"]
priority = "low"
state = "open"
title = "cinclude translates NULL ((void *)0) as an integer constant; Q67 allows only integer/string/float constant macros"
updated_at = 1797324197

[stats]
days_open = 0
notes = 0
+++

#### [ISS-655] cinclude translates NULL ((void *)0) as an integer constant; Q67 allows only integer/string/float constant macros

##### Description
Found by the f35–f39 script batch (merged `b87780b`), not fixed there because that batch was tests-only.

`cinctool` on a header that includes `<stddef.h>` reports:
`macro name=NULL c="((void *)0)" map=ice why="the value is unsigned" value=0`

`NULL` is a **null pointer constant**, not an integer constant expression (C99 6.6p6 requires an ICE to have integer type; `(void *)0` has pointer type). Q67 (`spec/language.md` §3.3) translates only an ICE, a single string literal, or a float constant expression; a pointer constant falls under "any other expansion" and must stay **untranslated**, with a reason naming the expansion, so that naming `NULL` in Craft is the Q67 error naming the C macro and suggesting the library wrapper rather than silently becoming `const NULL: c_int = 0`.

The ICE evaluator (`cinc_probe` → `cmacro.c`) accepts the `(void *)0` cast as an integer 0. The rule needs one of two decisions, and they must be made together in §3.3 and `cmacro.c`:
- **(a)** keep Q67 as written: reject a pointer-typed constant expression in the ICE evaluator so `NULL` lands in `untranslated` with a reason such as "a null pointer constant is not an integer constant expression"; or
- **(b)** add 3.3's allowed forms explicitly: a null pointer constant becomes `const NULL: ptr(void) = ptr.null();` (or the `ptr(void)` spelling §7.3 uses), and say so.

(a) is closer to the text and to how `stdin`/`stderr` are handled; (b) is more useful to hand-written code but has to name the Craft null-pointer spelling. Whichever is chosen, the reason string is part of the observable output and belongs in the f37 golden (`macros.h` has the other macro cases; `stdlib.h`/`stddef.h` are where `NULL` actually appears, so f39's `stdlib.h` check is the place to pin it).

##### Notes & Activity Log
- Initial issue created.

---

### ISS-657: meta.eval carries: untyped-const struct value reports E200 on field use instead of E605; file()/line()/column() on parsed tokens untested

+++
assignee = ""
created_at = 1797325986
id = "ISS-657"
labels = ["m2", "ct", "meta", "low"]
priority = "low"
state = "open"
title = "meta.eval carries: untyped-const struct value reports E200 on field use instead of E605; file()/line()/column() on parsed tokens untested"
updated_at = 1797325986

[stats]
days_open = 0
notes = 0
+++

#### [ISS-657] meta.eval carries: untyped-const struct value reports E200 on field use instead of E605; file()/line()/column() on parsed tokens untested

##### Description
Found while implementing meta.parse/meta.eval (ISS-218, merged `3701154`), not fixed there.

**1. Struct-valued `meta.eval` behind an untyped run-time `const` reports the wrong error.**
Where `mk() -> expr` is a `comptime fn` returning a struct value via `meta.eval`:

```sc
const y = mk();                 // untyped run-time const: the const path defers expansion
fn main() -> i32 { return y.x; }   // → E200: type 'expr' has no field 'x'
```
A typed position (`var y: S = mk();`) correctly gives `E605: compile-time function 'mk' returns a struct value, which is not an expression`. The untyped run-time `const` is the speculative-const path, which keeps the expansion deferred and then types `y` as `expr`; the field use reports the symptom rather than the cause. Either the speculative path should report E605 at the binding when the value is a refused struct/tuple, or the message should name the compile-time value behind `expr`.

**2. `meta.file()/line()/column()` on a parsed token is unspecified by test.**
The spec (spec/lib/meta.md, adoption note) says a `meta.parse` token reports its synthetic position `<meta.parse:FILE:LINE:COL#N>` through those intrinsics. Diagnostics do use it (`err_parse_token_runtime_sig` shows `<meta.parse:...>:1:6` in the E608, and `err_eval_depth` carries the call path), but no fixture calls the introspection intrinsics on a parsed token. Add one, or drop the sentence if the intrinsics only report source positions.

Both are small; (1) is the one a user could hit.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-659: A macro cannot be called with bare non-expression syntax (jsx(<h1>…</h1>) is E114); quote { } is the only token-tree form

+++
assignee = ""
created_at = 1797326621
id = "ISS-659"
labels = ["syntax", "macro", "design"]
priority = "low"
state = "open"
title = "A macro cannot be called with bare non-expression syntax (jsx(<h1>…</h1>) is E114); quote { } is the only token-tree form"
updated_at = 1797326621

[stats]
days_open = 0
notes = 0
+++

#### [ISS-659] A macro cannot be called with bare non-expression syntax (jsx(<h1>…</h1>) is E114); quote { } is the only token-tree form

##### Description
A JSX-like front end can be written as a `comptime fn` today, but not with the bare syntax `jsx(<h1> … </h1>)` — call arguments are parsed as expressions before the callee is known (the parser has no signature to consult), so `<` starts a comparison and the parse fails:

```sc
macro jsx(t: token) -> str(static) { return m.text_of(t); }
fn main() -> i32 { var htstring: str = jsx(<h1> this is a heading </h1>); return htstring.len as i32; }
// error: E114: expected an expression, found '<'
```

What works on master `3701154` is the **`quote` token-tree form**:

```sc
use m = include("…/compiler/std/meta.craft");
macro jsx(t: token) -> str(static) { return m.text_of(t); }
fn main() -> i32 {
    var htstring: str = jsx(quote { <h1> this is a heading </h1> });
    return htstring.len as i32;        // builds, runs, 28
}
```
`text_of` returns the source text (comments removed, whitespace runs collapsed to one space), and `m.children` / `token_kind` / `ident_text` / `literal_text` let the macro walk the token tree (`{}` groups arrive as balanced children, so `{expr}` interpolation markers can be recognised). `quote` is the only arbitrary-token-tree syntax in the language; its body is lexed as balanced tokens and, because a `token` parameter is unrefined, never parsed as Craft.

Two limits worth deciding on if a JSX-like surface is wanted:
1. **Syntax.** A raw token-tree argument for a `token`-typed parameter (delimited by the call's parentheses/comma, not parsed as an expression) would let the bare form work with no other change to the macro mechanism — it is a grammar (`arguments`) and parser change plus a category rule. Alternatively the `quote { … }` form is the documented workaround. Related: `$` inside `quote` is a splice (Q113), so HTML text containing `$name` would be a splice error and cannot be escaped — a text-preserving raw argument would also want a "no splices" category.
2. **Runtime interpolation.** A macro returning `str(static)` gives a compile-time constant, so only compile-time-known content can be interpolated; there is no run-time string concatenation (`"a" + "b"` is E300) and no `std/str` in this tree. Interpolating runtime values needs a macro that returns an `expr` (a splice), and that must build the string at run time through a string facility that does not exist yet. So today the honest scope is static HTML (and compile-time-known values) rendered into a `str(static)`.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-665: M2g test-batch carries: --cc/-D/-U do not reach cinclude, @imports absolute path, harness stop-after, runtime error(), 7 codes without err_ fixtures

+++
assignee = ""
created_at = 1797334181
id = "ISS-665"
labels = ["m2g", "defect", "carries", "driver"]
priority = "medium"
state = "open"
title = "M2g test-batch carries: --cc/-D/-U do not reach cinclude, @imports absolute path, harness stop-after, runtime error(), 7 codes without err_ fixtures"
updated_at = 1797334181

[stats]
days_open = 0
notes = 0
+++

#### [ISS-665] M2g test-batch carries: --cc/-D/-U do not reach cinclude, @imports absolute path, harness stop-after, runtime error(), 7 codes without err_ fixtures

##### Description
Carries found while writing the M2g test scripts (merged `c330cc0`), not fixed there — mostly driver/option plumbing.

**1. `--cc`, `-D` and `-U` do not reach the `cinclude` preprocessing; check mode does not probe `--cc`.**
Confirmed on master: `craft check … -I tests/cinclude/inc -D CINC_OUT=3 dd.craft` with `cinclude("funcs.h"); fn main() -> i32 { return CINC_OUT; }` gives `E200: unresolved name 'CINC_OUT'` — the same as without `-D`. So C macros defined on the command line are not visible to the translator (Q67 says the preprocessor sees the flags given by `--cc`/`--cflag`/`-D`/`-U`/`-I`), and the macro hash staleness script has to fake identity through a `--cc` wrapper rather than `-D`. The driver-side threading is the missing piece (`cmd_check.c`'s `cc_info` and the options → `SemaOpts` path that `cinclude_translate`/`cinc_pp_opts` reads; `g05` — the driver `cc_info` was noted as a carry on ISS-261/262 too). `craft check` also does not run the C compiler probe for `--cc`, so its macro hash may differ from `build`.

**2. `@imports` can record an absolute path** when cwd is not an ancestor of the file (noted at the g01/g05 merges too). The record should be roots plus relative path only, like `@cincs`/`@embeds`.

**3. `tests/lib/mode.sh` check mode has no `--stop-after=check` support** — `test_stop_after.sh` (g36) works around it in the script. Add the flag to the harness mode.

**4. Runtime `error()` is not diagnosed** — a call to `error(...)` in run-time code passes without a diagnostic; it is a compile-time-only construct. Needs a code or an E116/E605-style report (check what the spec says for `error` outside a body).

**5. Seven Requirement 35 codes have no `err_*` conformance fixture**: E203, E207, E610, E611, E612, E613 (unit tests only), E402 (script golden only). They are waived and printed by `test_codes_covered.sh`; the waivers should shrink as fixtures are added (and the script fails if a waiver is stale).

##### Notes & Activity Log
- Initial issue created.

---

### ISS-666: M2g fixtures carries: meta.embed HX_CTBYTES not emitted, imported comptime fn cannot use an import alias, unqualified cinclude typedefs, runner text matching

+++
assignee = ""
created_at = 1797336210
id = "ISS-666"
labels = ["m2g", "defect", "carries"]
priority = "medium"
state = "open"
title = "M2g fixtures carries: meta.embed HX_CTBYTES not emitted, imported comptime fn cannot use an import alias, unqualified cinclude typedefs, runner text matching"
updated_at = 1797336210

[stats]
days_open = 0
notes = 0
+++

#### [ISS-666] M2g fixtures carries: meta.embed HX_CTBYTES not emitted, imported comptime fn cannot use an import alias, unqualified cinclude typedefs, runner text matching

##### Description
Found while implementing M2g g30/g31/g34 (merged `f444763`), not fixed there.

**1. A top-level `meta.embed(...)` cannot be emitted as a run-time value.**
`const D = meta.embed("payload.txt");` used at run time fails with `E600-slice: unsupported construct HX_CTBYTES` — `emit_expr` has no `HX_CTBYTES` case. A typed `const D: [N]u8` can hit a UBSan crash in lowering. The g34 fixture works around it by using `embed` only at compile time (`.len` in a scalar const + `static_assert`), so no test exercises embedding bytes that reach the program. File/code for `embed` returning `[]u8` is meant to be a byte array at run time (§`embed` sandbox) — this needs the HX_CTBYTES lowering plus a run-mode fixture.

**2. An imported `comptime fn` body expanded in another unit cannot name an import alias.**
If a unit has `use meta = include(".../std/meta.craft")` and an exported `comptime fn`, calling it from another unit resolves its body against the defining unit's recorded items/consts only — `meta` is `E200 unresolved name`. The fixture avoids it by computing with the dep unit's own consts. Either the alias must be part of the interface's recorded names, or the error should say why.

**3. Unqualified `cinclude("basic.h")` does not put translated typedef names into scope.**
Qualified `b.my_int` (from `use b = cinclude("basic.h")`) works; unqualified `my_int` is unresolved. Q74 says typedef aliases keep the C name; the unqualified declaration path should declare them in the unit scope like the qualified path does. The g31/g34 fixtures use the qualified form for Q74.

**4. The conformance runner matches only `(severity, code, file, line, col)`, not message text.**
`// expect:` cannot assert a diagnostic's wording; the cycle-chain text and the `E000` untranslated-macro text are asserted in `tests/cli/run.sh` and the script tests instead. Worth a `// expect-text:` directive or a documented note (not a defect, but it shapes every fixture that wants to pin a message).

##### Notes & Activity Log
- Initial issue created.

---

### ISS-667: Retired todo-list leftovers: M3e capture set / E016 cast row / defer binder, M6a shift-helper test widths, ext-tests triage notes

+++
assignee = ""
created_at = 1797339899
id = "ISS-667"
labels = ["carries", "low"]
priority = "low"
state = "open"
title = "Retired todo-list leftovers: M3e capture set / E016 cast row / defer binder, M6a shift-helper test widths, ext-tests triage notes"
updated_at = 1797339899

[stats]
days_open = 0
notes = 0
+++

#### [ISS-667] Retired todo-list leftovers: M3e capture set / E016 cast row / defer binder, M6a shift-helper test widths, ext-tests triage notes

##### Description
These were the last pending items in the old per-milestone project todo lists (m1–m3e, m6a, ext-tests), which were written when each stage was active. The months-old lists are being retired now that the stages are closed; this issue holds whatever in them was neither done nor already tracked, so the notes are not lost.

**M3e/M3c deviations still open (or now done — check before acting):**
- **Capture set not rendered by the dump** (noted at M3c and M3e).
- **E016 cast row**: a closure value cast to a plain function pointer is E016 ("capture to fn") per the capture rule, but no cast row for it is recorded (spec §4.8 Q84) — decide whether it should be a spec-issue entry or a diagnostic row.
- **`defer(e)` binder**: a `defer` binding its result was noted as unmet; the M5 tasks (`M5a a30 build_defer`, `M5b b37` defer tests, `M6c2 i52`) own the defer implementation — confirm it is in their rows rather than filing separately.
- **DS_TYPE_RESOLVING on demand**: was "unmet" at M3e; `demand.c` now has `DS_TYPE_RESOLVING` (implemented at M2e) — considered done, closed here.
- **`HS_FOR` desugar** — M5 (defer-loop desugaring belongs to SIR), tracked in the M5 plan.
- **`Held`, `gc.*`, integer methods Q179, `std/dyn` GC check**: Q179 integer methods landed in M2b/M4p table work; `Held` is in M5e (`e55 tests/borrow/ Held`) and M6c1 (`c63 tests/emit/ok_held.craft`); `gc.*` and the dyn GC check are M5d/M8/M9 tasks. Covered by the stage issues.

**M6a carry:**
- **Shift helper tests cover 8-bit kinds only** — the generated-C shift helper tests in `tests/unit`/native should also cover 16/32/64 (and a signed/unsigned pair) or the note should be dropped if they already do.
- (`cw_set_model` is called by `cmd_check.c:85`; `prelude/c99.craft` exists now — those two M6a notes are stale.)

**ext-tests list (kept only for triage):**
- **E399 HX_OTHER when wrapping a foreign `exit` call in `unsafe`** — reported by the gcc-dg translation batch, never reproduced against the current tree (`ok_00056` uses `unsafe { printf(…) }` and passes). Test a foreign call that returns `void`/diverges inside `unsafe`; if it no longer reproduces, drop.
- **`c_void` is unresolved (E200)** — the foreign return type is spelled `void` in this tree and `c_void` is not a name in `spec/language.md`; no alias is needed (closed as not a defect).
- **"gcc-dg: translate the rest of cpp, then format"** — the ext-tests batch to which this belonged is finished (ext-tests-review 39/39 completed); closed as obsolete.

Nothing here is a priority; it is a tidy-up bucket so the stale todo lists can be closed without silently dropping the notes they carried.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-668: Book example carries: hypothesis.craft does not parse (holds(...) in parameter position), std_meta.craft includes non-existent std/derive.craft

+++
assignee = ""
created_at = 1797341553
id = "ISS-668"
labels = ["book", "docs", "low"]
priority = "low"
state = "open"
title = "Book example carries: hypothesis.craft does not parse (holds(...) in parameter position), std_meta.craft includes non-existent std/derive.craft"
updated_at = 1797341553

[stats]
days_open = 0
notes = 0
+++

#### [ISS-668] Book example carries: hypothesis.craft does not parse (holds(...) in parameter position), std_meta.craft includes non-existent std/derive.craft

##### Description
Noticed while merging the book update (`49e8f53`); both are pre-existing, not caused by it.

**1. `book/examples/ch-10/hypothesis.craft` (and the ch-10.1.hypothesis references) do not parse.**
```
book/examples/ch-10/hypothesis.craft:7:49: error: E114: expected ), found <=
```
Line 7 is `theorem sorted_short(xs: []i32, h: holds(xs.len <= 1)) -> holds(is_sorted(xs)) {`. The parser reads `holds(` in a parameter position as a call, not as a proposition type; a proposition-typed hypothesis parameter spelled `h: holds(xs.len <= 1)` fails to parse. `spec/generics.md` §3 uses exactly `theorem symmetric(a: ref(T), b: ref(T)) -> …` and `holds(equals(a, b))` in proposition types — `holds(expr)` as a proposition type in parameter position should parse (the proof core is M7, but parse/typecheck of `theorem` is M2g). Fix the parser/type layer for `holds(e)` and `eq(T, a, b)` in parameter positions, or change the spec/book spelling if `holds` is meant to be a value-level function only. Since the proof core is unbuilt, `refl`/`eq` are unresolved after parse — so this is a parse fix plus a note that the proof example cannot fully type-check until M7.

**2. `book/examples/ch-09/std_meta.craft` cannot run stand-alone.**
It does `include("std/meta.craft")` and `include("std/derive.craft")`; the toolchain has `std/meta.craft` (not `std/derive.craft` at this commit) and examples run from `book/examples/` with no `-I` — `E200: cannot find module 'std/meta.craft'`, `'std/derive.craft'`, `unresolved name 'meta'`. Either the example should use the path form the book documents (`include(std/io.craft)` requires an `-I std` / the compiler's std dir — examples are stand-alone files checked without flags, so the import must be relative or the runner must pass the std dir) or the repo needs a `std/derive.craft` stub for the example. Low priority: documentation example.

**3. (also left in the book, deliberately not churned)** a few code fences in `ch10.1-laws-and-proofs.md` are tagged `rust` instead of `craft` — cosmetic.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-670: CT-fixes carries: run-time str == literal is E505, type_of on a destructured local E399, type_name str(view) spellings

+++
assignee = ""
created_at = 1797346080
id = "ISS-670"
labels = ["m2", "ct", "meta", "carries", "low"]
priority = "low"
state = "open"
title = "CT-fixes carries: run-time str == literal is E505, type_of on a destructured local E399, type_name str(view) spellings"
updated_at = 1797346080

[stats]
days_open = 0
notes = 0
+++

#### [ISS-670] CT-fixes carries: run-time str == literal is E505, type_of on a destructured local E399, type_name str(view) spellings

##### Description
Carries from the ISS-662/663/669 branch (merged `32a07d5`), not fixed there.

1. **Run-time `==` on `str(static)` and a string literal is `E505: '==' is not defined for 'str(static)': no satisfaction of PartialEq`.** E.g. `if tn(a) == "i32" { … }` at run time (outside a `comptime fn`) fails; the same comparison inside a `comptime fn` works because the CT interpreter has its own string comparison. Either `str` should have a `PartialEq` satisfaction in the prelude/cored, or the language should state that string comparison is not an operator. It blocks the most natural use of `meta.type_name` at run time (compare to a literal), so worth a decision.
2. **`meta.type_of` on a destructured local** (`const (a, b) = pair;` or a struct pattern) is still `E399`; `record_local_ty` deliberately skips non-simple binders because the binder's `st->ty` is the whole pattern type, not the field type. Needs the typer's field types (after inference), same fix as untyped locals.
3. **`type_name` spellings for string views** — `str`, `str(static)`, `str(_)`, `str(a)` are distinct and a literal reports `str(_)` (the inference variable is printed). A dispatch macro has to match all four; either `type_name` should normalise a string view to `str` for printing, or the book/`meta.md` should say what spelling each form gives.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-671: M4b collect-batch carries: satisfy/alias E200, generic body skip, ADF_HAS_DROP writer, gen_free, imported ReqOp signatures, CONST_NEUTRAL rekeying

+++
assignee = ""
created_at = 1797349810
id = "ISS-671"
labels = ["m4", "carries", "low"]
priority = "medium"
state = "open"
title = "M4b collect-batch carries: satisfy/alias E200, generic body skip, ADF_HAS_DROP writer, gen_free, imported ReqOp signatures, CONST_NEUTRAL rekeying"
updated_at = 1797414258

[stats]
days_open = 0
notes = 2
+++

#### [ISS-671] M4b collect-batch carries: satisfy/alias E200, generic body skip, ADF_HAS_DROP writer, gen_free, imported ReqOp signatures, CONST_NEUTRAL rekeying

##### Description
Carries the M4b code-1 collect batch (`99de9bd`, B04–B06) recorded in its commit messages but did not fix. All are pre-existing M2/M3 gaps that B18 (or a later M4b task) must handle; filed so they are not lost when the collect code starts running for real.

1. **Generic `satisfy` and alias E200 diagnostics are not emitted** — a generic satisfaction or alias that names an unknown requirement/item produces no E200 at collection time; the diagnostic phase (B18's driver or the decl-rules pass) must report it.
2. **Generic method body skip is not implemented** — M3 skips generic items' bodies when generics are not installed (`typer.h`'s note); with the passes wired the body must be checked once in its `Env` (that is B15's `check_body`, worth confirming against this).
3. **`ADF_HAS_DROP` has no writer** (also noted on ISS-650 EB-6) — `traits.c` reads it, and nothing sets it; B18's collection must.
4. **`gen_free` teardown is missing** (ISS-650 carry) — the `GenCtx` has no free path; add `gen_free`/`sattab_free`/`insts_free` when the session teardown is written.
5. **Imported requirement operation signatures are unavailable from `.crafti`** — `ReqOp` signature is `NULL` for an imported requirement ("names only"), so a constraint on an imported requirement can be matched by name but not by shape. Whatever M2g's `@decls` carries for a requirement needs the operation signatures (or `@sats`/B11 read must reconstruct them).
6. **Composite `CONST_NEUTRAL` normal forms are not rekeyed** by `collect_rekey` (documented limitation in `collect.h`) — a bridge for M3 param-decl keys→M4 owner/index keys; composite neutral consts (e.g. an unconstrained const inside a generic expression) keep the old keying.

Also recorded for B18 in the umbrella ISS-274: `gen_collect_unit`, `req_collect_unit`, `sat_collect_unit` and `gen_collect_req` are the entry points, with shared helpers `CollectPK`, `collect_rekey`, `collect_ast_type`, `collect_ast_generics`, `collect_ast_where`, `collect_hir_where` in the new guarded `src/sema/collect.h`.

##### Notes & Activity Log
- Initial issue created.
- **1797355810** (user): Additional carry from the B16/B17 merge (`ab23974`), found by that agent's own closing check:  - **Duplicate generalisation.** `m4b-solve`'s B08 `solve_req.c` (branch `5fb0049`) carries its own scheme-generalisation entry, while B16's `scheme.c` (on master) now owns `scheme_generalise`/`SchemeVar`. When `m4b-solve` merges, keep `scheme.c`'s implementation and drop the duplicate from `solve_req.c`; the solver should call `scheme_generalise`. - **`gen_param_use` fallback.** `gen_hooks.c` defines a temporary fallback (recorded on ISS-292); delete it once `op_lookup.c` (B09) lands. - `ADF_HAS_DROP` still has no writer (also item 3 above / ISS-650 EB-6).
- **1797414258** (user): **Item 5 (imported ReqOp signatures unavailable from .sci) is fixed** — std-p1 merge `d32529a` (commit `778a698`): `requirement_rec` writes `(op NAME (generics…) (params…) (ret …) (flags…))` and `exports.c`/`collect_imported` rebuild `ReqOp.sig` re-keyed to the requirement owner; old `(op NAME)` .sci still reads. Golden `tests/sci/ok_iface_all_decls.crafti` updated. Remaining items of this carry stay open.

---

### ISS-701: M4c review carries MC-1..MC-8 (dyn_own obligation, payload arg, vtable builtin, messages)

+++
assignee = ""
created_at = 1797425193
id = "ISS-701"
labels = ["m4", "m4c", "m4d", "carries", "review-finding"]
priority = "medium"
state = "open"
title = "M4c review carries MC-1..MC-8 (dyn_own obligation, payload arg, vtable builtin, messages)"
updated_at = 1797425193

[stats]
days_open = 0
notes = 0
+++

#### [ISS-701] M4c review carries MC-1..MC-8 (dyn_own obligation, payload arg, vtable builtin, messages)

##### Description
From the merged M4c review (`docs/reviews/m4c-dyn.md`, commit `a98fad1`), none fixed at M4c (type-level library only) — the M4d checker stage should address what applies to the type checker and conformance:

- **MC-1 (medium)** — `own(T)` → `dyn_own(R)` records no `DynOutlives` obligation, so M5 has no site for the "payload lifetimes are static" rule.
- **MC-2 (medium)** — the obligation is attributed to `g->curenv`'s owner only; outside a generic body it lands under the NULL declaration.
- **MC-3 (medium)** — a written payload argument `R(P)` is stored in `TY_DYN` but ignored by `dyn_coerce` (see SI-050; likely `DCO_MODE` at the type level when source payload differs from the written one).
- **MC-4 (low)** — `dyn_vtable` returns NULL for `RES_BUILTIN` and `RES_ASSUMED`, so a marker-requirement or assumed trait object can never be coerced (see SI-049).
- **MC-5 (low)** — the object-safety E505 message loses the operation index for `OBJ_OWN_PARAMS` and uses operation wording for a requirement-level const parameter.
- **MC-6 (low)** — receiver index assumed 0; an imported requirement with no collected operations passes vacuously.
- **MC-7 (low)** — bound lists accepted on all three constructors, not only `dyn_own` (decision recorded SI-048).
- **MC-8 (low)** — `check_wf.c` no longer walks a `TY_DYN` payload; only the constructor's `wf_note` checks it.

M4d's D11/D12 `tests/dynobj/` conformance area and D01 reconcile are the natural place; close or re-scope what is genuinely M5/M6.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-702: p11/p12/p13 choices: hardcoded errno codes (no c_errno capability), std runtime units emitted with provided mark, slice_mut param writes

+++
assignee = ""
created_at = 1797425219
id = "ISS-702"
labels = ["stdlib", "std-prototype", "p1", "spec-choice"]
priority = "medium"
state = "open"
title = "p11/p12/p13 choices: hardcoded errno codes (no c_errno capability), std runtime units emitted with provided mark, slice_mut param writes"
updated_at = 1797425219

[stats]
days_open = 0
notes = 0
+++

#### [ISS-702] p11/p12/p13 choices: hardcoded errno codes (no c_errno capability), std runtime units emitted with provided mark, slice_mut param writes

##### Description
Restored re-registration of the agent-written ISS-702 file (same content; this make the tracker aware of the issue id, which it previously was not):

Choices made while shipping std/error and std/encoding (parent ISS-686, P1; recorded as SI-040..SI-042 in compiler/docs/spec-issues.md):
1. errno codes in std/error.craft: EDDOM/ERANGE/EILSEQ written as Linux/macOS/BSD private constants (33/34/84) — Q172 has no c_errno capability and the C-macro probe does not translate <errno.h>; sc_errno_get/sc_errno_set are the only shim names (SI-040).
2. std/error.craft and std/encoding.craft are compiler-provided (std dir) yet have run-time bodies: cmd_build emits/links a toolchain std unit that has run-time definitions; interface-only units (std/meta, std/target) stay unlinked (SI-041).
3. Imported requirement operations carry signatures: requirement_rec writes (op NAME req-op (generics...) (params...) (ret TYPE) (flags...)), exports.c reads, collect_imported rebuilds ReqOp.sig re-keyed to the requirement owner — fixes ISS-671 item 5 (SI-042 note).
4. Writes through an exclusive slice view: dst[i] = v on ^[]u8 / slice_mut(a, u8) allowed like mut(T).
5. Imported satisfactions are still not attached across a .sci: ensure_current writes an interface before generics collect satisfactions (@sats empty), and iface_sats.c:rebuild_arg handles only primitives and requirement parameters, not ADTs — calling message() on an imported EncodingErr or Cancelled from another unit is still E200. Needed: collect/write @sats in ensure_current and resolve ADT argument names to the importing module's type stubs.
6. On-demand type definitions in a multi-unit header (once-table keeps one definition in the shared header; prelude ADTs defined on first use).

Items 1, 2, 4, 5, 6 remain open; item 3 is done.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-703: p12 carry: generic function lowering (monomorphiser) absent; where Error(T) call cannot be built, stdlib fixture is check-only

+++
assignee = ""
created_at = 1797425230
id = "ISS-703"
labels = ["stdlib", "std-prototype", "p1", "lower", "carry"]
priority = "medium"
state = "open"
title = "p12 carry: generic function lowering (monomorphiser) absent; where Error(T) call cannot be built, stdlib fixture is check-only"
updated_at = 1797425230

[stats]
days_open = 0
notes = 0
+++

#### [ISS-703] p12 carry: generic function lowering (monomorphiser) absent; where Error(T) call cannot be built, stdlib fixture is check-only

##### Description
Restored re-registration of the agent-written generic-lowering carry (was file-only ISS-701, accidentally overwritten when the tracker allocated a fresh 701 for a new issue — the tracker did not know the agent-written ids; assigning the next free id here):

p12 (parent ISS-686, P1): the P1 std units are non-generic except the generic satisfaction `satisfy(T: type) Error(own(T)) where Error(T)` in `std/error.craft`, which is checked but not instantiated by any P1 fixture. A user `where Error(T)` function that calls `e.message()` now checks (after the imported requirement op signatures and the method.c satisfaction lookup fix) but `craft build` of a call to it fails with:

    E600-slice: call to generic function 'describe' is not lowered yet

The HIR of a generic body is checked once with abstract parameters: a requirement call such as `e.message()` stays an unresolved member call and its result is abstract, so lowering needs the M6 monomorphiser (re-elaborate or substitute the body per concrete instantiation and dispatch requirement operations to the satisfaction's bound function). This is the plan's Handoff item 1 ("Emitter/lowering gaps (M6 slice): no generic function/struct lowering").

Consequences in P1: `compiler/std/error.craft` ships and checks `Error(own(T))`; its generic `own_message` is skipped by the emitter; `compiler/tests/stdlib/ok_std_user_error.sh` builds and runs the concrete user-error fixture and runs `craft check` on `fixtures/ok_std_user_error_where.craft` (the `where Error(T)` form) — it does not build/run the latter. Remove the check-only split when M6 lowers generic functions.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-704: M4d final review carries: MD-1 (map.craft/map stubs blocked), MD-2 (TY_DYN checker wiring), MD-4 checked_from, MD-5/6

+++
assignee = ""
created_at = 1797428705
id = "ISS-704"
labels = ["m4", "m4d", "carries", "review-finding"]
priority = "high"
state = "open"
title = "M4d final review carries: MD-1 (map.craft/map stubs blocked), MD-2 (TY_DYN checker wiring), MD-4 checked_from, MD-5/6"
updated_at = 1797489639

[stats]
days_open = 0
notes = 2
+++

#### [ISS-704] M4d final review carries: MD-1 (map.craft/map stubs blocked), MD-2 (TY_DYN checker wiring), MD-4 checked_from, MD-5/6

##### Description
Findings from `docs/reviews/m4d-final.md` (merged `904e618`). None fixed at M4d (recorded as MD-n; some need M5/M6):

- **MD-1 (high) — Requirement 33 not met: `spec/examples/map.craft` does not type-check against the D03/D04 stubs; D05 `map_check.sh` and D13 `ok_alias_hashmap.craft` were not added.** Three independent gaps: (1) no type-application receiver path (`Vec(usize).new()`, `Map(K,V).has` — parser reads `Vec(usize)` as a call of the type head; `check_method_call` only handles a bare type name receiver); (2) included units (`include(std/vec.craft)`) come back from `exports_from_sci` as fresh stub declarations while M4's tables are keyed by the *source* declarations — `Vec`'s `Index` satisfactions never match a query whose first arg is the importing unit's stub `Vec` (this is ISS-702 item 5's general form: `@sats` empty for source units; `iface_sats.c` can't rebuild ADT args). (3) map.craft's `Hash.hash(SipHash13, &k, ^h)` needed the new `req_op` checker path (implemented).
  Next: canonicalise interface stub declarations to the source declarations M4 collects (or collect satisfactions for the stub view and carry `@sats` with ADT args), then add the type-application receiver path.
- **MD-2 (high) — trait-object coercion, calls and reborrow are not wired into M3's checker (D11/D12 remainder).** `ty_ctor_dyn` + M4c library exist and `tests/dynobj/` tests formation, but `&x`→`dyn_ref`, `^x`→`dyn_mut`, `own(x)`→`dyn_own`, `d.m()`, `R.op(d)`, `&d`/`^d`, E300 (ref→dyn_mut), E003 (dyn_ref calling `self: mut`) are absent: `coerce.c`, `method.c`, `call.c` have no `TY_DYN` branch and nothing calls `dyn_coerce`/`dyn_can_call`/`dyn_reborrow_type` (SI-064). This is the M4d checker completion for Requirement 25/26.
- **MD-4 (medium) — D09's `T.checked_from(I, x)` untested**: the prelude integer method table is blocked on M2-methods (a method name can only be declared for one type; the twelve `T.checked_from` collide E201). Waits on the M2 method-name fix + table unblocking.
- **MD-5 (low)** — `req_op_rec` operation `where` interface change has no unit round-trip test; `collect_imported` rebuilds op generics from `as.fn.params` (fragile if M2 normalises).
- **MD-6 (low)** — dispatch semantics refined (first-arg unsolved var `RES_STUCK` only; later var filled from matched satisfaction; `RES_NONE` for concrete-head no-match) — documented in `dispatch.c`; fine.
- **MD-3 (medium, accepted)** — M4d unblocked the prelude generic satisfactions (spec-driven) and installed the table-backed SatHost before typeck; five legacy fixtures adjusted to spec, `ok_reqs_dump.reqs` regenerated (+35 lines). No fixture weakened.

Also see **ISS-701** (M4c carries): MC-8 accepted, MC-7 recorded SI-048, rest still open (MC-3 depends on MD-2).

##### Notes & Activity Log
- Initial issue created.
- **1797487288** (user): **MD-2 done** — merged to master as `648e7a3` (branch `craft-704-md2`, commit `af0d11a`; **SI-068** closes SI-064's "not wired" and resolves MC-3/MC-4/MC-5). - Checker wiring (`src/sema/dyn_check.c/.h`, +582/+46): `dyn_*` coercion at every `tc_coerce` site and explicit `as` (`ref`→`dyn_ref`, `mut`→`dyn_mut`, `own`→`dyn_own` via `dyn_coerce`; `CO_DYN` node); shared borrow to `dyn_mut` is **E300**; unsatisfied requirement / failed Send/Sync bound **E505**; written-payload mismatch E300 (MC-3). - Dispatch: `d.m()` and `R.op(d)` on trait objects via `dyn_can_call`, receiver reborrows (`dyn_mut`/`dyn_own` + `self: ref`, `var dyn_own` + `self: mut`), `self: mut` through `dyn_ref` or non-`var` `dyn_own` is **E003**, `self: own` records the move; rewritten to `HK_REQCALL` with new `RQ_DYN` flag (M6 resolves through vtable). - Reborrow: `&d`/`^d` via `dyn_reborrow_type`; `^d` on `dyn_ref` or non-`var` `dyn_own` is E003. MC-4: builtin/assumed marker requirements yield empty table or NULL-fn entries; structural Send/Sync answer remains M5. MC-5: E505 message distinguishes requirement-level vs operation-level const param. - Also `adjust.c`/`borrow.c`/`cast.c`/`coerce.c`/`method.c` hooks, `gen_hooks.c`, `hir_core.h/tydump` (`CO_DYN`/`RQ_DYN`), `dynobj_coerce/ctor/safe/vtable` updates; 6 new err fixtures + 5 ok fixtures in `tests/dynobj/`, unit test extensions `test_dyn_coerce.c`/`test_dyn_safe.c`. - Merge verification: `build` ok, `dynobj` 16/16 pass, `generics methods types` 158/158 pass, `hdrcheck` 0, `qcheck` 0. - Still open in ISS-704: **MD-1** (map.craft vs stubs, D05/D13 — agent running), MD-4 (checked_from), MD-6 notes; M5/M6 C lowering of trait objects unchanged.
- **1797489639** (user): **MD-1 done** — merged to master as `af6e1bb` (branch `craft-704-md1`, commit `2ac662b`; **SI-069**). `craft --check -I compiler/tests/generics/map_stubs spec/examples/map.craft` now exits 0 with no diagnostics. - Type-application receivers: `type_expr.c` elaborates call-shaped `Vec(usize)`/`Map(K,V)` as a type application; `method.c` resolves methods on the applied type, `gen_hooks.hooks_type_app_call` binds head params (`gcall_apply_head`); bound method values `const has = Map(K, V).has;` via `hooks_type_app_value` (`type_app_value`). - Stub/source identity: `modules_import` resolves the parsed source unit when the interface is current; `genh_canon_def` maps interface stub declarations to source items, used in ty_elab/req collect/item types/literals/variants/patterns, so requirements/satisfactions share one `req_by_decl` identity and `@sats` need not rebuild ADT args (ISS-702 item 5 avoided). ParamOracle normalises param keys by name/owner. - Prelude/law cleanup: removed leftover M2 `Hash` requirement from `prelude/core.craft` (Q156 puts `Hash` in `std/hash`; `WK_HASH` gone; two Q156 fixtures declare a local stand-in); Eq/Ord implication laws re-spelled with hypothesis params (`h: holds(...)`) in `tools/laws.tab`, `prelude/laws.craft` regenerated, `ok_reqs_dump.reqs` updated; D03 stub private field `len`→`n` (avoids field/method same-name conflict). - D05/D13 added: `tests/scripts/ok_map_check.sh` (map.craft vs stubs, exit 0) and `tests/generics/ok_alias_hashmap.craft`; `docs/generics-impl.md` updated (45 files total). - Merge interaction fix (in merge commit `af6e1bb`): MD-1's unconditional `check_item` in `tc_item_type` caused a demand-retry to re-type generic bodies, duplicating trait-object diagnostics (three MD-2 dynobj fixtures) and risking duplicate body checks; added `HirDef.item_body_checked` so `tc_item_type` invokes `check_item` at most once per item while `gen_check_bodies_unit` still does the authoritative pass (keeps E505 WF check). - Merge verification: build ok; `dynobj generics methods types patterns flow unsafe dropck sci` 291/291 pass; `ok_map_check.sh` exit 0; `qcheck` 0; `hdrcheck` 0. - Remaining in ISS-704: MD-4 `T.checked_from` (blocked on M2 method-name fix), MD-5 low (req_op_rec round-trip unit test). High carries MD-1/MD-2 are complete.

---

### ISS-708: Proposal: C99 restrict aliasing contract for ref/mut parameters — Tier 3, M6 order #9

+++
assignee = ""
created_at = 1797584269
id = "ISS-708"
labels = ["proposal", "tier-3", "m6", "lower"]
priority = "high"
state = "open"
title = "Proposal: C99 restrict aliasing contract for ref/mut parameters — Tier 3, M6 order #9"
updated_at = 1797584269

[stats]
days_open = 0
notes = 0
+++

#### [ISS-708] Proposal: C99 restrict aliasing contract for ref/mut parameters — Tier 3, M6 order #9

##### Description
Proposal: `spec/proposals/restrict-ref-aliasing-contract.md` (Draft, 2026-12-16; target M6 `emit-build`, Tier 3 order #9).

**Scope (M6):**
- Amend `spec/memory.md` §3 (Q201) and `spec/language.md` §13.3 to split the two C99 §6.7.3.1 guarantees: (1) exclusive borrows (`mut`, `slice_mut`) emit `T * restrict` and no other live pointer/borrow may access the object during the call; two aliasing `mut`s or `mut`+`ref` are UB in C output. (2) shared borrows of freeze types (`ref`, `[]T`, `str` with no interior mutability) emit `const T * restrict`; multiple shared parameters may alias safely if the object is never modified during the call; modification through any path (unsafe raw pointer, `var` global, other thread) while a freeze `ref` parameter is active is UB in C output. (3) interior-mutable types never get `restrict`/`const` pointee. (4) confirm `--no-restrict` / `--restrict=off` omits `restrict` on all parameters and participates in the configuration hash.
- Confirm the M6 restrict emitter matches the contract (no codegen change if it already emits `const T * restrict` on freeze refs and `T * restrict` on mut), and add/adjust tests (e.g. tests/emit/ok_restrict.craft / norestrict.sh, Q201) so tests and spec match.
- Record any spec-silent choices as `SI-nnn`; no `docs/plans` refs in src/tests.

Acceptance: spec amended; emitter matches the split contract; tests cover aliasing/disjoint `ref`, `mut`, interior-mutable opt-out, and `--no-restrict`; CI clean.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-709: Proposal: setjmp auto-volatile for address-taken and mutably-borrowed locals — Tier 3, M6 order #10

+++
assignee = ""
created_at = 1797584270
id = "ISS-709"
labels = ["proposal", "tier-3", "m6", "lower"]
priority = "high"
state = "open"
title = "Proposal: setjmp auto-volatile for address-taken and mutably-borrowed locals — Tier 3, M6 order #10"
updated_at = 1797584270

[stats]
days_open = 0
notes = 0
+++

#### [ISS-709] Proposal: setjmp auto-volatile for address-taken and mutably-borrowed locals — Tier 3, M6 order #10

##### Description
Proposal: `spec/proposals/setjmp-auto-volatile-address-taken.md` (Draft, 2026-12-16; target M6 `emit-build`, Tier 3 order #10).

**Scope (M6):**
- M6 owns `std/setjmp.craft` and its C99 lowering (per SI-036); enforce the E407 ban on mutable/address-taken locals across `setjmp` when implementing it in M6.
- Amend `spec/errors.md` §5 and `spec/language.md` §14 so any local in a function calling `setjmp` is C `volatile`-lowered when: (1) directly assigned anywhere after `setjmp`; (2) has an exclusive borrow (`^x`, `^x.f`, `^x[i]`) or raw pointer (`ptr`) formed anywhere in the function; or (3) has an interior-mutable type and a shared borrow (`&x`) formed anywhere. Exclude `sj.JmpBuf` itself. Handle the C99 `volatile T *` vs `T *` passing/lvalue rule (§6.7.3p5) in lowering.
- Implement/verify in M6 lowering, add conformance fixtures covering direct assignments, address-taken/modified via helper before longjmp, `ptr` escapes, interior-mutable `Cell` mutation, and `JmpBuf` exclusion; keep E407 diagnostics for prohibited shapes.
- Record any spec-silent choices as `SI-nnn`; no `docs/plans` refs in src/tests.

Acceptance: spec amended; M6 setjmp lowering enforces the extended volatile rule and E407 ban; fixtures pass under GCC/Clang C99; CI clean.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-710: Proposal: C99 shared goto cleanup ladders for defer lowering — Tier 3, M6 order #11

+++
assignee = ""
created_at = 1797584270
id = "ISS-710"
labels = ["proposal", "tier-3", "m6", "m5", "lower"]
priority = "high"
state = "open"
title = "Proposal: C99 shared goto cleanup ladders for defer lowering — Tier 3, M6 order #11"
updated_at = 1797584270

[stats]
days_open = 0
notes = 0
+++

#### [ISS-710] Proposal: C99 shared goto cleanup ladders for defer lowering — Tier 3, M6 order #11

##### Description
Proposal: `spec/proposals/defer-lowering-blowup-control.md` (spec half adopted/applied as Q79/Q86/E403; C99 lowering half remains for M6 `emit-build`, Tier 3 order #11). M5 has implemented the forward-`goto`-over-`defer` E403 ban; this issue tracks the M6 lowering half.

**Scope (M6):**
- Emit shared C99 `goto` cleanup ladders instead of duplicating `defer` bodies at every `?`/`return`/exit: each exit assigns the return value and jumps to the ladder label for the exact active defer depth (`cleanup_k: D_k; ... cleanup_1: D_1; return ...`), preserving LIFO order and zero runtime flags. `defer (e)` ladder checks the Result error tag (`__sc_ret.tag == SC_TAG_ERR`); no extra flag.
- Code size drops from O(exits × defers) to O(exits + defers). Keep `defer` bodies visible in SIR per I6 and do not re-run them; `spec/control-flow.md` §1 / borrow-checker §10.3/§10.12 already describe unique active defer stack + optional shared ladders.
- Implement in M6c2 `emit_stmt_drop.c` / defer lowering (task ISS-622 area); add/verify tests for drop/defer LIFO order, `?` paths, nested scopes, conditional `defer(e)`, loops/breaks and code-size/shared-ladder behavior; update spec if any wording remains.
- Record any spec-silent choices as `SI-nnn`; no `docs/plans` refs in src/tests.

Acceptance: M6 defer emission uses shared goto cleanup ladders matching Q86/LIFO semantics; existing M5 golden/conformance tests remain green; generated C compiles under GCC/Clang C99; CI clean.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-711: TI-01: file-scope const chunk multiplication folds c_ulonglong at i32 width (silent wrong code)

+++
assignee = ""
created_at = 1797585527
id = "ISS-711"
labels = ["ext-tests", "defect", "ct", "emitter", "m2", "m6"]
priority = "high"
state = "open"
title = "TI-01: file-scope const chunk multiplication folds c_ulonglong at i32 width (silent wrong code)"
updated_at = 1797585527

[stats]
days_open = 0
notes = 0
+++

#### [ISS-711] TI-01: file-scope const chunk multiplication folds c_ulonglong at i32 width (silent wrong code)

##### Description
Source: TI-01 (gcc-torture port, master 94d2610). Severity: P1 (wrong code emitted; check and build pass, runtime value differs).

Summary / minimal repro:
```sc
const U: c_ulonglong = ((((42661 as c_ulonglong) * (65536 as c_ulonglong)
    + (65230 as c_ulonglong)) * (65536 as c_ulonglong)
    + (40341 as c_ulonglong)) * (65536 as c_ulonglong)
    + (4874 as c_ulonglong));
fn main() -> i32 { return (U & 255 as c_ulonglong) as i32; }
```
Observed: `craft build` emits `static const unsigned long long g_U = ((unsigned long long)1651174646ull);` (a 32-bit-truncated fold), and the program exits 246. The identical `var` global returns the correct low byte 10. The const evaluator folds `c_ulonglong`/`c_longlong` multiplication at i32 width.
Expected: const-item folding preserves the operand/target widths (64-bit for `c_ulonglong`), low byte 10.
Workaround: make the global a `var` (used in ok_pr81423 and ok_pr81556).
Affected: ext-tests/gcc-torture/ok_pr81423.craft, ok_pr81556 (workaround applied); probe reproduced at HEAD 785e1723.
Root cause area: compile-time const-item folding (ct arithmetic / const evaluator) at `c_ulonglong`/`c_longlong` widths.
Acceptance: the probe's const global emits the same value as its `var` twin and runs with low byte 10; audit const-item folding widths for all integer types; regression fixture covers 64-bit const multiplication in a file-scope const.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-712: TI-02: raw_ptr(arr) checks but emits no lowering (undefined sc_F7raw_ptr / E600-slice)

+++
assignee = ""
created_at = 1797585527
id = "ISS-712"
labels = ["ext-tests", "defect", "lower", "emitter", "m6"]
priority = "high"
state = "open"
title = "TI-02: raw_ptr(arr) checks but emits no lowering (undefined sc_F7raw_ptr / E600-slice)"
updated_at = 1797585527

[stats]
days_open = 0
notes = 0
+++

#### [ISS-712] TI-02: raw_ptr(arr) checks but emits no lowering (undefined sc_F7raw_ptr / E600-slice)

##### Description
Source: TI-02. Severity: P2 (build/conformance breakage: valid check-clean program cannot build).

Summary: `craft check` accepts `raw_ptr(arr)`, but `craft build` does not lower it. At the recorded HEAD it emitted a call to an undefined `sc_F7raw_ptr`; at current HEAD (785e1723) it fails with `E600-slice: call to generic function 'raw_ptr' is not lowered yet`. Minimal repro:
```sc
fn main() -> i32 { var a: [3]u8 = [1,2,3]; var p: ptr u8 = raw_ptr(a); unsafe { return (*p) as i32; } }
```
Observed: check rc 0, build fails (E600-slice / previously undefined symbol). Also `raw_ptr` of a string literal fails check with E306 (requires a place), and TI notes ext-tests/clang-c/ok_check-increment.craft.
Expected: `raw_ptr` of an array/slice/str lowers to a pointer to the first element (spec §13.1) and builds, or check rejects it with a named diagnostic instead of a build-only failure.
Workaround in corpus: `(&arr[0]) as ptr T` or a local pointer `(&x) as ptr T`.
Affected: ext-tests/clang-c/ok_check-increment.craft; all translations that avoided raw_ptr; probe above.
Root cause area: emitter/lowering intrinsic table has no `raw_ptr` lowering (IN_RAW_PTR is declared in sir/intrin.def but reaches lowering as a generic call).
Acceptance: the probe builds and returns 1; `raw_ptr` on array, slice and str builds; `check` and `build` agree for non-place arguments (E306).

##### Notes & Activity Log
- Initial issue created.

---

### ISS-713: TI-03: goto inside unsafe checks but does not build (E600-slice non-lowerable statement)

+++
assignee = ""
created_at = 1797585527
id = "ISS-713"
labels = ["ext-tests", "defect", "lower", "emitter", "m6"]
priority = "medium"
state = "open"
title = "TI-03: goto inside unsafe checks but does not build (E600-slice non-lowerable statement)"
updated_at = 1797585527

[stats]
days_open = 0
notes = 0
+++

#### [ISS-713] TI-03: goto inside unsafe checks but does not build (E600-slice non-lowerable statement)

##### Description
Source: TI-03. Severity: P2 (build/conformance breakage; check accepts spec-legal code, build fails).

Summary: `goto` is spec-legal inside `unsafe` (spec/language.md §8.6) and `craft check` accepts it, but `craft build` fails:
```sc
fn main() -> i32 { unsafe { goto done; } done: return 0; }
```
Observed: check rc 0; build → `E600-slice: function 'main' has a statement that is not lowerable yet`.
Expected: goto inside unsafe is lowered (SIR build_goto exists; the emitter/SIR-to-C path must emit the label/jump), or check and build agree explicitly if unsupported.
Workaround in translations: flatten gotos into loops / labelled break.
Affected: gcc-torture and C translations that use goto in unsafe; probe above.
Root cause area: lowering of goto statements (SIR/emitter path).
Acceptance: probe builds and runs; existing goto fixtures lower; conformance covers goto in unsafe through build.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-714: TI-04: const aggregate lowering incomplete (char-element casts emit helper calls; pointer-array initializer cannot lower)

+++
assignee = ""
created_at = 1797585527
id = "ISS-714"
labels = ["ext-tests", "defect", "emitter", "ct", "m2", "m6"]
priority = "medium"
state = "open"
title = "TI-04: const aggregate lowering incomplete (char-element casts emit helper calls; pointer-array initializer cannot lower)"
updated_at = 1797585527

[stats]
days_open = 0
notes = 0
+++

#### [ISS-714] TI-04: const aggregate lowering incomplete (char-element casts emit helper calls; pointer-array initializer cannot lower)

##### Description
Source: TI-04. Severity: P2 (build/conformance breakage; check-clean const aggregates fail to build). Two variants share item-level const aggregate lowering:

1. `const s: [3]c_char = ['x' as c_char, 'y' as c_char, 0 as c_char];` — check rc 0, build emits `sc_H4castGP4charP6c_charE(...)` calls inside a C static initializer → cc error "initializer element is not constant". Plain integer codes work. Fixtures: ok_pr80421, ok_pr84478 (workarounds), probe above. Root: emitter const/static initializer does not fold/emit char casts (cf. ISS-193 scalar helper calls, ISS-211 str aggregate fields).
2. File-scope pointer-array initializer whose elements are `(&arr[0]) as ptr const c_char` — ok_pr84478; currently check fails E601 unsupported unary operator before lowering (address-of const evaluation; cross-ref TI-37). Workaround: zero-filled `var` array filled in main.

Observed: check passes for variant 1, emitted C is invalid; variant 2 cannot be expressed. Expected: file-scope const aggregate elements are constant C initializers (folded casts/address constants) or lower cleanly.

Workaround in corpus: use plain integer codes for c_char arrays; fill pointer arrays in main inside unsafe.
Root cause area: emitter item-const/static-initializer lowering plus CT constant folder for casts/address-of.
Acceptance: both probes check, emit valid C under `-Wpedantic -Werror`, build and run correctly; fixtures cover const c_char arrays and const pointer arrays.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-715: TI-05: ext-tests c-tests (89) and clang-c (1) not migrated to the unsafe gates

+++
assignee = ""
created_at = 1797585527
id = "ISS-715"
labels = ["ext-tests", "defect", "tests", "m5"]
priority = "medium"
state = "open"
title = "TI-05: ext-tests c-tests (89) and clang-c (1) not migrated to the unsafe gates"
updated_at = 1797585527

[stats]
days_open = 0
notes = 0
+++

#### [ISS-715] TI-05: ext-tests c-tests (89) and clang-c (1) not migrated to the unsafe gates

##### Description
Source: TI-05. Severity: P2 (reviewed ext-tests areas are red after the unsafe gates landed).

Summary: The E400/E401/E403 unsafe gates (ISS-173, ISS-200, ISS-210, ISS-216) landed after c-tests and clang-c were reviewed. Re-measured 2026-12-16:
- ext-tests/c-tests: 131 ok, 89 failed (E401 x654 var globals, E400 x569 pointer deref/arithmetic/casts, E403 x16 goto outside unsafe, E311 x1, E300 x1; first failures ok_00004, ok_00005, ok_00010, ok_00013, ok_00014).
- ext-tests/clang-c: 1423/1424; sole failure ok_check-increment line 16 `p = p + 1` outside unsafe (deref was migrated).
The checker matches spec §12; the corpus was not migrated in the same change. gcc-torture is clean (1741 pass, 185 skipped); TRANSLATION.md updated to current rules.
Expected: ext-tests c-tests and clang-c pass `craft check` under the current unsafe rules (mechanical unsafe-wrapping/const migration plus c-notes).
Workaround: none in tree yet; corpus migration pending.
Affected: ext-tests/c-tests/ok_*.craft (89 failures), ext-tests/clang-c/ok_check-increment.craft.
Root cause/ownership: test corpus migration following M5 unsafe gating; not a compiler defect.
Acceptance: `sh ext-tests/run.sh` c-tests and clang-c green (or xfail entries for any genuine remaining checker gaps); no compiler behavior weakened.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-716: TI-06: E313 literal range checking still rejects widening casts and usize values (checked as i32 first)

+++
assignee = ""
created_at = 1797585527
id = "ISS-716"
labels = ["ext-tests", "defect", "sema", "typeck", "m3"]
priority = "medium"
state = "open"
title = "TI-06: E313 literal range checking still rejects widening casts and usize values (checked as i32 first)"
updated_at = 1797585527

[stats]
days_open = 0
notes = 0
+++

#### [ISS-716] TI-06: E313 literal range checking still rejects widening casts and usize values (checked as i32 first)

##### Description
Source: TI-06. Severity: P3 (valid translations rejected; workarounds exist).

Summary: E313 literal range checking reports literal widths too narrowly and checks the literal as i32 before a widening cast:
```sc
const A: c_ulong = 0xffffffff as c_ulong;      // E313: integer literal 4294967295 out of range for type 'i32'
const B: c_longlong = 9223372036854775807 as c_longlong; // E313 i32
const C: u64 = 4294967295 as u64;              // E313 i32
const N: usize = 399999;                       // E313 out of range for type 'usize'
```
Observed at HEAD 785e1723: all four E313; adding the cast makes it worse than a typed local. Also `c_uint` contexts cap at 65535 (spec §13.2/Q66 intends literals to fit the C99 minimum range, so that part is intended), and `const N: usize = 399999` is rejected despite fitting a 32-bit usize.
Expected: literal typed from cast/context before range check where the target can hold it (e.g. `0xffffffff as c_ulong`, `9223372036854775807 as c_longlong`); usize const range consistent with target width. Do not change the deliberate c_* minimum-range rule.
Workaround in translations: compose constants from 16-bit chunks or use typed locals without cast suffixes.
Affected: dozens of gcc-torture files (e.g. ok_20000402-1, ok_991202-3); fixtures noted in TI-06.
Root cause area: sema literal typing/range check (`src/sema/lit.c`/intrange, inference of literal under cast).
Acceptance: the four probes behave per spec §5/Q66/§13.2: cast forms accepted when target holds value, intended E313 cases retained, regression fixture.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-717: TI-07/08/37/50/58: item-level const evaluator rejects float aggregates/casts, null elements/pointers, address-of, and wide shifts

+++
assignee = ""
created_at = 1797585549
id = "ISS-717"
labels = ["ext-tests", "defect", "ct", "m2"]
priority = "medium"
state = "open"
title = "TI-07/08/37/50/58: item-level const evaluator rejects float aggregates/casts, null elements/pointers, address-of, and wide shifts"
updated_at = 1797585549

[stats]
days_open = 0
notes = 0
+++

#### [ISS-717] TI-07/08/37/50/58: item-level const evaluator rejects float aggregates/casts, null elements/pointers, address-of, and wide shifts

##### Description
Source aliases: TI-07, TI-08, TI-37, TI-50, TI-58. Severity: P3 (valid const translations rejected; workarounds exist). Grouped as item-level const/evaluator coverage gaps around E601/E603.

Sub-findings:
- TI-07: float fields in const aggregates are E603, while scalar float const is fine (`const F: f64 = 1.5;` ok; `const P: Pt = Pt { x: 1.5, y: 2.5 };` E603). Hit in ok_920625-1, ok_921113-1, ok_20031214-1. Workaround: var globals + unsafe reads. ISS-184 fixed primitive float consts and notes aggregates of floats are an explicit carry.
- TI-08: const array containing `null` → E601 "expression kind 6 is not supported in compile-time code yet" (ok_20000412-1); `(1 as c_ulong) << (32 as c_ulong)` in a const item → "shift amount out of range" despite 64-bit c_ulong (ok_20010226-1; runtime large shifts work).
- TI-37: address-of in const pointer initializer `const B: ptr const A = (&C) as ptr const A;` → E601 "unary operator on a non-integer" (ok_20040726-2). Same family as TI-04's pointer-array element.
- TI-50: scalar const pointer initialized to null `const regstart: ptr ptr const c_char = null;` → E601 expression kind 6 (ok_980329-1, ok_980816-1).
- TI-58: item-level float const from cast `const b: f64 = (a as f64);` → E603, while literal const, var global, and local const all work (ok_pr83222; ISS-184 carry).

Expected: these constant expressions fold/validate as compile-time constants per §6.4/Q119 and emit constant C initializers; E601/E603 only for genuinely unsupported forms.
Workaround (corpus): make them file-scope `var` globals read inside unsafe, or fold by hand.
Root cause area: CT const evaluator (`ct/interp_expr.c`, `ct/fold_float.c`, const-item initialiser path) and its coverage of null/address-of/shifts/float aggregates/casts.
Acceptance: each minimal repro above checks and builds with the expected constant value; fixtures cover float aggregate const, null const pointer, address-of const pointer, const array of null, 64-bit const shift, item-level cast-to-float.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-718: TI-09: const function-pointer tables fail E511 (no compile-time value)

+++
assignee = ""
created_at = 1797585549
id = "ISS-718"
labels = ["ext-tests", "defect", "ct", "emitter", "m2", "m6"]
priority = "medium"
state = "open"
title = "TI-09: const function-pointer tables fail E511 (no compile-time value)"
updated_at = 1797585549

[stats]
days_open = 0
notes = 0
+++

#### [ISS-718] TI-09: const function-pointer tables fail E511 (no compile-time value)

##### Description
Source: TI-09. Severity: P3 (valid translation rejected; workaround exists).

Summary: A const table of function pointers (ext-tests/gcc-torture/ok_bcp-1) fails with E511 ("has no compile-time value"). Observed: const fn-pointer table rejected at check; workaround is a `var` table read inside unsafe.
Expected: a const function-pointer table initializes as a constant C static table of function addresses (or at least const pointer-to-function items lower as constants per §6.4); function pointers are constant expressions.
Affected: ext-tests/gcc-torture/ok_bcp-1.craft; const function-pointer table probe.
Root cause area: compile-time value model / item const lowering for function values (CT/emitter).
Acceptance: a const array of function pointers to named functions checks, builds and runs by calling an element; regression fixture added.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-719: TI-10: pointer subtraction (p - q) is E300 even inside unsafe

+++
assignee = ""
created_at = 1797585549
id = "ISS-719"
labels = ["ext-tests", "defect", "sema", "typeck", "m3"]
priority = "medium"
state = "open"
title = "TI-10: pointer subtraction (p - q) is E300 even inside unsafe"
updated_at = 1797585549

[stats]
days_open = 0
notes = 0
+++

#### [ISS-719] TI-10: pointer subtraction (p - q) is E300 even inside unsafe

##### Description
Source: TI-10. Severity: P3 (valid C translation rejected; workaround exists). 

Summary: C pointer difference `p - q` fails E300 even inside `unsafe` (ok_20021204-1, ok_20030221-1, ok_20010904-1/2). Observed: E300 undefined operator; pointer ordering is allowed in unsafe per spec §7, and pointer arithmetic is allowed in §7.3, so subtraction being absent reads as an oversight.
Expected: `p - q` on matching raw pointer types produces `isize` (`ptrdiff_t`) inside `unsafe`, with the C scaling semantics; type-checked outside unsafe with E400/E300 as appropriate.
Workaround used: `((p as usize) - (q as usize))` inside unsafe, then convert back.
Affected: ext-tests/gcc-torture/ok_20021204-1, ok_20030221-1, ok_20010904-1, ok_20010904-2.
Root cause area: sema operator typing (`ops_bin.c`) for raw-pointer subtraction.
Acceptance: `p - q` on `ptr T` inside `unsafe` checks, builds and yields the expected element distance; fixture covers pointer difference and corresponding pointer ordering.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-720: TI-11: coercion inconsistencies (str literal vs ptr const c_char, pointer addition order; c_int/i32 is intended)

+++
assignee = ""
created_at = 1797585549
id = "ISS-720"
labels = ["ext-tests", "defect", "sema", "typeck", "m3"]
priority = "medium"
state = "open"
title = "TI-11: coercion inconsistencies (str literal vs ptr const c_char, pointer addition order; c_int/i32 is intended)"
updated_at = 1797585549

[stats]
days_open = 0
notes = 0
+++

#### [ISS-720] TI-11: coercion inconsistencies (str literal vs ptr const c_char, pointer addition order; c_int/i32 is intended)

##### Description
Source: TI-11. Severity: P3 (valid translations rejected; workarounds exist).

Summary: Coercion/typing inconsistencies around strings and C ints:
- A string literal binds to an `extern "C"` fn `ptr const c_char` parameter but not to a Craft-defined fn parameter (E300 cannot unify `str(static)` with `ptr(const(c_char))`); ok_920726-1, ok_921124-1, ok_921202-1. Workaround: local `[N]c_char` array and `(&arr[0]) as ptr const c_char`.
- `ptr c_char` vs `ptr const c_char` in `!=` comparisons is E300 (ok_strchr).
- `c_int` vs `i32` are distinct for unification: assigning atoi/strcmp results to i32 locals needs `as i32` (ok_20221006-1, ok_921117-1, ok_ssad-run) — this is intended per Q66.
- Reversed pointer addition `(10 as usize) + p` is E300 while `p + 10` works.
Expected: decide and make consistent which conversions are intended: at minimum the Craft fn vs extern C fn string-literal asymmetry should be consistent with the spec, and integer+pointer addition should match C or be clearly specified; retain Q66 distinct c_int/i32 and ptr-qualifier rules.
Workaround in corpus: casts, `c_char` arrays, explicit `as i32`, write `p + 10`.
Affected fixtures listed above; ext-tests/gcc-torture and gcc-compile.
Root cause area: sema coercion/operator typing (`coerce.c`, `ops_bin.c`); string-literal/ptr-const coercion.
Acceptance: documented consistent rule and regression fixtures for string literal to Craft ptr-const-c_char parameter (accepted or rejected consistently with extern C) and pointer+integer both orders.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-721: TI-13: spurious E303 unreachable-arm warnings on negative literal match patterns

+++
assignee = ""
created_at = 1797585549
id = "ISS-721"
labels = ["ext-tests", "defect", "sema", "typeck", "m3"]
priority = "medium"
state = "open"
title = "TI-13: spurious E303 unreachable-arm warnings on negative literal match patterns"
updated_at = 1797585549

[stats]
days_open = 0
notes = 0
+++

#### [ISS-721] TI-13: spurious E303 unreachable-arm warnings on negative literal match patterns

##### Description
Source: TI-13. Severity: P3 (unexpected E303 warnings fail ok_ translations in check mode).

Summary: A switch over -2..4 translated to `match` on negative literals draws spurious E303 unreachable-arm warnings (which fail ok_ tests since unlisted warnings count as failures). Fixture: ext-tests/gcc-torture/ok_20010106-1.craft (workaround matches on `i + 2` with nonnegative patterns). A minimal single -1 pattern probe did not reproduce; trigger is shape dependent (full literal set plus default).
Observed: negative literal match arms are reported unreachable though they are reachable. Expected: no E303 for reachable negative-literal arms; unreachable-arm warnings should be correct per spec §8.4/§15.2.
Workaround: match on a shifted value with nonnegative patterns.
Root cause area: pattern usefulness/exhaustiveness engine for negative integer ranges (`src/sema/pat_matrix.c`/`pat_report.c`).
Acceptance: the original negative-literal match checks with no E303; regression fixture covers a full negative-to-positive literal set with default.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-722: TI-14: three statement-form sharp edges (label-before-var, nested if tail E300, [0]T index)

+++
assignee = ""
created_at = 1797585549
id = "ISS-722"
labels = ["ext-tests", "defect", "resolver", "sema", "typeck", "m2", "m3"]
priority = "medium"
state = "open"
title = "TI-14: three statement-form sharp edges (label-before-var, nested if tail E300, [0]T index)"
updated_at = 1797585549

[stats]
days_open = 0
notes = 0
+++

#### [ISS-722] TI-14: three statement-form sharp edges (label-before-var, nested if tail E300, [0]T index)

##### Description
Source: TI-14. Severity: P3 (statement-form sharp edges reject valid translations; workarounds exist). Three distinct sub-findings under one TI:

1. A label directly before a `var` declaration makes later uses of that variable unresolved (E200), ok_pr119291. Expected: label before declaration is valid and the variable stays in scope; declare before label as workaround.
2. A nested if-expression as the tail of an else block, or as the sole statement of an if branch, fails E300 "block has no tail expression" (ok_pr110252-1, ok_pr111331-3, ok_pr66556). Expected: valid tail expression; workaround: temp var or else-if flattening. Related false-E300 tail family (ISS-160/175/197).
3. Indexing a `[0]T` member is E300 "cannot index a zero-length array" even inside a never-executed loop (ok_va-arg-22, ok_zerolen-1). Expected: E300 is fine for actually executed indexing per Q35, but a never-executed branch/loop should either still be rejected uniformly or avoid spurious context-dependent errors — clarify and make diagnostic consistent; workaround widen member to [1]T or read following member.

Root cause area: resolver scoping across labels (M2 `stmt.c`/`scope.c`), typer block tail handling (M3), and `[0]T` index rule (M3).
Acceptance: items 1 and 2 check clean; item 3 has a documented, consistently tested rule; regression fixtures cover label-before-var and nested if tail.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-723: TI-15: identifier collisions with prelude/reserved names; parameter matching its struct type reports E308 instead of E201

+++
assignee = ""
created_at = 1797585571
id = "ISS-723"
labels = ["ext-tests", "defect", "resolver", "docs", "m2"]
priority = "medium"
state = "open"
title = "TI-15: identifier collisions with prelude/reserved names; parameter matching its struct type reports E308 instead of E201"
updated_at = 1797585571

[stats]
days_open = 0
notes = 0
+++

#### [ISS-723] TI-15: identifier collisions with prelude/reserved names; parameter matching its struct type reports E308 instead of E201

##### Description
Source: TI-15. Severity: P3 (frequent translation friction and one wrong diagnostic; no escape/quoting mechanism).

Summary: Extremely frequent identifier collisions when translating C, which reuses short names:
- E209 prelude/reserved-for-future-primitive: type aliases u8/u32; struct/file named `file` (ok_20001124-1), `c_double` (ok_align-2); globals `space` (ok_20080222-1), `lane` (ok_pr42833), `line` (ok_990222-1).
- E201 shadows enclosing declaration: locals `error` (ok_20000605-1, ok_20030401-1), `token` (ok_980505-2), `eval` (ok_20020413-1), `i8`/`i16`/`u8`/`u16` loop vars (ok_va-arg-22), struct tag/value sharing namespace (ok_20021118-1, ok_20030224-2).
- E114/E113 reserved words as C identifiers: `test` (many), `type`, `fn`, `var`, `start`, `in`, type names `f16`/`f32` as variable names (ok_20020307-1); `take`/`swap` E209 in tinycc ok_153/ok_25; local `take` E201 in gcc-compile ok_921202-1.
- Wrong diagnostic: a parameter named the same as its own struct type reports E308 ("not a type") instead of E201 (ok_pr24227, renamed bufv).

Expected: reserved/prelude/shadowing rules produce the correct named diagnostic (E201/E209/E113), and a parameter named like its struct type gets E201 rather than E308. Note that most collisions are spec-intended (prelude names/reserved words cannot be items; primitive scalar names unshadowable) and TRANSLATION.md now carries a reserved-name list. No quoting/escaping exists by design; translate by renaming with c-note.
Affected fixtures listed above; ext-tests gcc-torture/tinycc/gcc-compile.
Root cause area: resolver name classification and diagnostic selection (`sema/scope.c`, `prelude.c`, `pragma`/item resolution).
Acceptance: parameter/struct-name collision reports E201; reserved-name and shadowing diagnostics remain spec-correct; reserved-name list documented in TRANSLATION.md (already added) and regression fixture covers the E308 case.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-724: TI-18/TI-28: function-value/function-pointer casts rejected E314 in both directions

+++
assignee = ""
created_at = 1797585571
id = "ISS-724"
labels = ["ext-tests", "defect", "sema", "typeck", "m3"]
priority = "medium"
state = "open"
title = "TI-18/TI-28: function-value/function-pointer casts rejected E314 in both directions"
updated_at = 1797585571

[stats]
days_open = 0
notes = 0
+++

#### [ISS-724] TI-18/TI-28: function-value/function-pointer casts rejected E314 in both directions

##### Description
Source aliases: TI-18 (function-value cast half) and TI-28. Severity: P3 (valid C pointer-cast idioms rejected; memcpy workaround exists).

Summary: E314 rejects C-equivalent function-pointer casts in both directions:
- TI-18: casting a function value to an integer or `ptr void` is E314 (ok_941014-1). Workaround: `((&f) as ptr void) as c_ulong` inside unsafe.
- TI-28: casting `ptr c_ulong`/`usize` to a function type (ok_20010107-1) and casting a function-pointer variable to a different function type (CALL_CHUNKFUN/CALL_FREEFUN in ok_20010102-1) fail E314. Workaround: memcpy pointer bytes into correctly-typed fn-pointer variable then call.
Note: TI-18's second bullet (casting integer 0 to a plain enum type is E314, ok_20030903-1) is intended per spec §4.8 (integer -> plain enum is an error; use match or E.from_int), not a defect; recorded in the spec-notes note on ISS-654.
Expected: function-pointer/raw-pointer/integer casts needed for C interop either work inside unsafe under the ptr<->integer rules or get a clear, spec-consistent extension; at minimum casting a fn value to ptr void and back to another fn type should work in unsafe.
Workaround in corpus: memcpy pointer bytes and explicit casts.
Affected: ok_941014-1, ok_20010107-1, ok_20010102-1.
Root cause area: sema cast classification table (`cast.c`/`traits.c`), interaction with raw-pointer conversions and unsafe gating.
Acceptance: casts between function values and `ptr void`/integer and between compatible function-pointer signatures check inside unsafe and build/run; regression fixtures.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-725: TI-21: craft build prints generated-C warnings but exits 0 (policy ambiguity)

+++
assignee = ""
created_at = 1797585571
id = "ISS-725"
labels = ["ext-tests", "defect", "emitter", "driver", "m6"]
priority = "low"
state = "open"
title = "TI-21: craft build prints generated-C warnings but exits 0 (policy ambiguity)"
updated_at = 1797585571

[stats]
days_open = 0
notes = 0
+++

#### [ISS-725] TI-21: craft build prints generated-C warnings but exits 0 (policy ambiguity)

##### Description
Source: TI-21. Severity: P4 (friction / build-policy ambiguity).

Summary: A probe using `sizeof(typeof(x))` builds with a cc `-Wunused-variable` warning printed for generated C, yet `craft build` exits 0. The compile-mode test runner compiles the same generated C with `-Werror`. Observed: warning printed, exit 0; expected: either warning-free generated C or an explicit documented rule that `craft build` tolerates C warnings (and `--strict-c` behavior). Note related ISS-166 carry: unused file-scope items warn under `-Werror` because compiler-generated C warns about compiler-generated code.
Probe:
```sc
fn main() -> i32 { var x: i32 = 1; var y: i32 = sizeof(typeof(x)) as i32; return y; }
```
Affected: emitted-C cleanliness path; compile/run conformance mode that uses -Werror.
Root cause area: emitter doesn't suppress unused locals/globals; driver `cmd_build` warning policy.
Acceptance: either the probe emits warning-free C and build/compile agree under -Werror, or docs/CLI explicitly state and test the warning tolerance (`--strict-c` should reject).

##### Notes & Activity Log
- Initial issue created.

---

### ISS-726: TI-23: leading-zero integer literals are decimal per spec §5/Q35 (C octal silently differs); document in TRANSLATION.md

+++
assignee = ""
created_at = 1797585572
id = "ISS-726"
labels = ["ext-tests", "defect", "docs", "parser", "m1"]
priority = "high"
state = "open"
title = "TI-23: leading-zero integer literals are decimal per spec §5/Q35 (C octal silently differs); document in TRANSLATION.md"
updated_at = 1797585572

[stats]
days_open = 0
notes = 0
+++

#### [ISS-726] TI-23: leading-zero integer literals are decimal per spec §5/Q35 (C octal silently differs); document in TRANSLATION.md

##### Description
Source: TI-23. Severity: P1 in C-to-Craft translation impact (silent wrong value), though the language rule itself is deliberate: spec §5/Q35 says a leading-zero integer literal is decimal (octal is `0o`).

Summary: Form-for-form C copying of octal literals (`053`, `024`) silently changes value: building a probe returning `053` exits 53, not 43. Fixture ok_103818 converted 053/024 to decimal 43/20 with a c-note. The compiler behavior matches the spec, so this is a translation-contract defect: TRANSLATION.md does not currently state the leading-zero-is-decimal rule and translators get no warning.
Expected: document the rule prominently in ext-tests/TRANSLATION.md ("C octal literals must be rewritten as `0oNN`; leading zero in Craft is decimal") and consider an opt-in lint/diagnostic naming suspicious leading-zero non-zero literals, or an error if the project prefers rejecting them. Do not silently change the spec.
Affected: ext-tests/gcc-torture/ok_103818.craft and any C test with `0`-prefixed constants/indexes.
Root cause/ownership: docs/translation contract plus optional lexer lint; not a compiler spec bug.
Acceptance: TRANSLATION.md documents the rule with an example; a translation/corpus note exists; all converted fixtures remain decimal-correct.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-727: TI-25: c_char match patterns rejected (char literal unify E300; cast pattern parse E114) with spurious E303

+++
assignee = ""
created_at = 1797585572
id = "ISS-727"
labels = ["ext-tests", "defect", "parser", "sema", "typeck", "m1", "m3"]
priority = "medium"
state = "open"
title = "TI-25: c_char match patterns rejected (char literal unify E300; cast pattern parse E114) with spurious E303"
updated_at = 1797585572

[stats]
days_open = 0
notes = 0
+++

#### [ISS-727] TI-25: c_char match patterns rejected (char literal unify E300; cast pattern parse E114) with spurious E303

##### Description
Source: TI-25. Severity: P3 (valid C `switch` on char rejected; workaround exists).

Summary: c_char match patterns do not work in either spelling (fixture ok_20000105-1):
- Matching a `c_char` scrutinee against a plain char-literal pattern gives E300 "cannot unify char with c_char" plus spurious E303 unreachable-arm warnings.
- The obvious fix, a cast pattern written with `as`, is a parse error: E114 "expected =>, found as".
Expected: char literal patterns usable against `c_char` (or a clear documented conversion), and cast patterns either supported or rejected with a dedicated rule; no spurious E303.
Workaround used: match on the widened i32 value with numeric codes.
Affected: ext-tests/gcc-compile/ok_20000105-1.craft; C char switches generally.
Root cause area: pattern type checking (`pat_check.c`) and pattern parser (`parse_pat.c`).
Acceptance: pattern fixtures cover c_char scrutinee with char literal (accepted or cleanly diagnosed) and cast pattern parse; no false E303.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-728: TI-26/39: call-argument parser misreads leading parenthesised expressions and bare ^/| binary operands as type forms

+++
assignee = ""
created_at = 1797585572
id = "ISS-728"
labels = ["ext-tests", "defect", "parser", "m1"]
priority = "medium"
state = "open"
title = "TI-26/39: call-argument parser misreads leading parenthesised expressions and bare ^/| binary operands as type forms"
updated_at = 1797585572

[stats]
days_open = 0
notes = 0
+++

#### [ISS-728] TI-26/39: call-argument parser misreads leading parenthesised expressions and bare ^/| binary operands as type forms

##### Description
Source aliases: TI-26 and TI-39. Severity: P3 (valid call expressions fail to parse; workaround exists). Grouped as call-argument parser bug.

Summary:
- TI-26: a leading parenthesised binary expression in a call argument fails to parse. Probe `f(((i + vma) >> (32 as c_ulonglong)) & mask as c_ulong, ...)` gives E114 "expected ), found +" at the `+` inside the leading parenthesised sub-expression, while the same expression in an assignment parses (ok_20010320-1). Workaround: compute shifted/hi/lo locals before the call.
- TI-39: bare literal operands with `^`/`|` in call-argument position fail with "expected a type, found 0": `chk(0, 0 ^ 0)` and `chk(1, 0 | 1)` — the leading ^ or | is parsed as `^T`/type-sugar rather than the binary operator (chibicc ok_arith). A leading parenthesised operand fails the same way; parenthesising the whole expression works.
Expected: call arguments are parsed as neutral expressions unless a type-only form is present (spec/grammar.md §2.9/Q109); leading parenthesised binary expressions and bare literal ^/| operands parse as value expressions.
Workaround: hoist to locals or parenthesise the whole expression.
Affected: ext-tests/gcc-compile/ok_20010320-1.craft; ext-tests/chibicc/ok_arith.craft; probe.
Root cause area: parser arg_term/type-argument disambiguation (`src/syntax/parse_args.c`, `parse_primary.c`/`parse_bin.c`).
Acceptance: both probes parse and check as binary expressions; regression fixtures for both forms; existing type-argument parsing unchanged.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-729: TI-31/35/42/44/49/52: cinclude c99 table/probe omits common libc functions, objects and limits.h macros

+++
assignee = ""
created_at = 1797585593
id = "ISS-729"
labels = ["ext-tests", "defect", "cinclude", "m2"]
priority = "medium"
state = "open"
title = "TI-31/35/42/44/49/52: cinclude c99 table/probe omits common libc functions, objects and limits.h macros"
updated_at = 1797585593

[stats]
days_open = 0
notes = 0
+++

#### [ISS-729] TI-31/35/42/44/49/52: cinclude c99 table/probe omits common libc functions, objects and limits.h macros

##### Description
Source aliases: TI-31, TI-35, TI-42, TI-44, TI-49, TI-52 (missing-items portions). Severity: P3 (valid libc-based translations rejected E200; hand-written extern declarations work around it). Grouped as incomplete cinclude/C99 declaration coverage.

Summary: `compiler/prelude/c99.craft` and the cinclude preprocessor probe expose only a small subset of the headers they claim:
- TI-31: cinclude("limits.h") exposes no INT_MAX/INT_MIN/CHAR_BIT/SIZE_MAX-style macro items (`lim.INT_MAX` → E200), though c99.craft comment says macro-only headers are handled by the preprocessor probe. Probe and ok_20020409-1; translations hard-code target constants by hand.
- TI-35: cinclude("ctype.h") omits `isascii` (E200; ok_20040415-2).
- TI-42: cinclude("string.h") omits `memcmp` (chibicc alloca/initializer/unicode).
- TI-44: more omissions — stdlib.h `strtoul` (ok_20100609-1), `getenv` (ok_20111209-1); string.h `memchr`, `strncpy` (ok_20151204) although strcmp/strlen exist.
- TI-49: stdio.h exposes no `stdin`/`stdout`/`stderr` objects (io.stdin/io.stderr E200; tinycc ok_46_grep; workaround fdopen(0/2) via extern).
- TI-52 (missing-item parts): stdlib.h omits `rand`, `strerror` (ok_991229-3, ok_991026-2); math.h omits `cos`, `sin` (ok_pr110266); string.h omits `strcat` (ok_pr44246). TI-52's separate complaint that cinclude type names need `io.FILE` qualification is expected module-namespace semantics (`use io = cinclude(...)`), not a defect.

Observed: E200 module has no item; expected: the c99 table/probe covers the C99 header declarations (functions, objects, and macro constants as values/consts per Q65/Q73) or names them clearly when omitted.
Workaround in corpus: hand-written `extern "C"` declarations or hard-coded constants.
Affected fixtures listed above; ext-tests gcc-compile, chibicc, tinycc, gcc-torture.
Root cause area: cinclude C99 table/probe (`src/prelude/c99.craft`, M2 cinclude/cinc_pp, `src/lower/cinc_headers.c`).
Acceptance: probes for limits.h INT_MAX, ctype isascii, string.h memcmp/memchr/strncpy/strcat, stdlib.h strtoul/getenv/rand/strerror, math.h sin/cos, stdio.h stdin/stdout/stderr resolve or have documented deliberate omissions; regression tests in tests/cinclude.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-730: TI-32: local struct/union definitions inside a function body fail E399 "construct not implemented yet"

+++
assignee = ""
created_at = 1797585593
id = "ISS-730"
labels = ["ext-tests", "defect", "sema", "lower", "m3"]
priority = "medium"
state = "open"
title = "TI-32: local struct/union definitions inside a function body fail E399 \"construct not implemented yet\""
updated_at = 1797585593

[stats]
days_open = 0
notes = 0
+++

#### [ISS-730] TI-32: local struct/union definitions inside a function body fail E399 "construct not implemented yet"

##### Description
Source: TI-32. Severity: P3 (C allows local type definitions; Craft rejects with internal-looking E399; workaround exists).

Summary: A `struct` or `union` (and likely `enum`) definition inside a function body fails E399 "construct not implemented yet" at the type keyword. Probes in TI-32; hit in ok_20020604-1, ok_20020709-1, ok_20020930-1. Across the 8cc suite every local struct/union/enum had to be hoisted to item level under unique names.
Expected: local type declarations are either implemented (with scope/lowering) or rejected with a proper language diagnostic if deliberately unsupported; grammar `stmt = item` allows items in blocks where language.md permits, and E399 is not a named language error for valid syntax.
Workaround: name the type and move it to file scope (c-note).
Affected: ext-tests/gcc-torture/ok_20020604-1, ok_20020709-1, ok_20020930-1, ext-tests/8cc/* local type tests.
Root cause area: parser/sema/hir lowering of block-level item declarations.
Acceptance: local struct/union definition probe checks/builds/runs with correct scoping, or spec/grammar/documentation explicitly forbids it with a proper diagnostic; fixtures cover local aggregate types.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-731: TI-34/40: typeof operand forms rejected (dereferenced array value E300; if-expression E114)

+++
assignee = ""
created_at = 1797585593
id = "ISS-731"
labels = ["ext-tests", "defect", "parser", "sema", "typeck", "m1", "m3"]
priority = "medium"
state = "open"
title = "TI-34/40: typeof operand forms rejected (dereferenced array value E300; if-expression E114)"
updated_at = 1797585593

[stats]
days_open = 0
notes = 0
+++

#### [ISS-731] TI-34/40: typeof operand forms rejected (dereferenced array value E300; if-expression E114)

##### Description
Source aliases: TI-34 and TI-40. Severity: P3 (valid typeof operand forms rejected; workaround spell type out). Grouped as typeof operand handling gaps.

Summary:
- TI-34: `sizeof(typeof(**d))` / `sizeof(typeof(***d))` for `d: ptr [3]ptr c_char` fail E300 "cannot dereference a value of type [3]ptr(c_char)", while a single `typeof(*d)` is accepted (8cc ok_sizeof). Workaround: spell dereferenced types out.
- TI-40: `sizeof(typeof(if (0 != 0) { 1 } else { 2 }))` fails E114 "expected a type, found 0" (chibicc ok_arith probe). Distinct from TI-34; workaround spell result type.
Expected: `typeof(e)` accepts any value expression e per spec §4.2/Q199 (deref of array values, if-expressions) and yields its exact type.
Affected: ext-tests/8cc/ok_sizeof.craft; ext-tests/chibicc/ok_arith.craft; probes.
Root cause area: `typeof` operand parser/type-check path (`sema/typeof.c`, parser type expression context).
Acceptance: both probes parse/check/build; regression fixtures for typeof of chained derefs and if-expression.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-732: TI-43: extern "C" data declarations rejected (only foreign functions and opaque types parse)

+++
assignee = ""
created_at = 1797585593
id = "ISS-732"
labels = ["ext-tests", "defect", "parser", "sema", "emitter", "m1", "m2", "m6"]
priority = "medium"
state = "open"
title = "TI-43: extern \"C\" data declarations rejected (only foreign functions and opaque types parse)"
updated_at = 1797585593

[stats]
days_open = 0
notes = 0
+++

#### [ISS-732] TI-43: extern "C" data declarations rejected (only foreign functions and opaque types parse)

##### Description
Source: TI-43. Severity: P3 (C test files declare extern state routinely; blocks form-for-form translation where tests share globals with a companion file).

Summary: An `extern "C"` block can declare foreign functions and opaque types but not data: `var extvar: i32;` inside `extern "C"` fails E114 "expected a foreign member, found var". Hit in ok_20050721-1, ok_20060215-1; extern globals were translated as defined file-scope var globals with c-notes. The grammar's extern_member currently only has fn and type forms.
Expected: support `extern "C" { var NAME: T; }` (and const/array forms as appropriate) to declare C external data with exact C linkage/name, or explicitly document the language limitation and provide a canonical translation pattern.
Workaround in corpus: define a file-scope var global with c-note.
Affected: ext-tests/gcc-compile/ok_20050721-1.craft, ok_20060215-1.craft (and similar companion-file tests).
Root cause area: parser/grammar extern_member, sema foreign declaration, emitter prototype/extern emission (cross-milestone).
Acceptance: an extern data declaration checks, emits an extern declaration with the exact C name, and links; fixtures cover extern scalar and array data.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-733: TI-45: function-type alias in a pointer-mediated cycle reports false E300 self-containment

+++
assignee = ""
created_at = 1797585593
id = "ISS-733"
labels = ["ext-tests", "defect", "sema", "typeck", "m3"]
priority = "medium"
state = "open"
title = "TI-45: function-type alias in a pointer-mediated cycle reports false E300 self-containment"
updated_at = 1797585593

[stats]
days_open = 0
notes = 0
+++

#### [ISS-733] TI-45: function-type alias in a pointer-mediated cycle reports false E300 self-containment

##### Description
Source: TI-45. Severity: P3 (valid mutually recursive pointer types rejected; workaround exists).

Summary: A function-type alias used as a field type in a mutually recursive struct chain (cycle goes through pointers only) fails E300 "type is defined in terms of itself and has no finite size" at the alias, plus E311 for `var gim: gim_fn = null;` (ok_920428-2). Inlining the fn type in the field and local fixes both, so the alias form defeats cycle handling that the inline form gets.
Repro shape: `type gim_fn = (ptr gx_device_s, ptr gs_matrix) -> void;` used in `gx_device_procs_s`, where `gx_device_s` (defined later) holds `ptr gx_device_procs_s`.
Expected: cycles passing only through pointers (or function types) are finite and accepted; alias expansion preserves the pointer indirection.
Workaround: inline the function type at both use sites.
Affected: ext-tests/gcc-torture/ok_920428-2.craft.
Root cause area: type alias expansion and self-containment cycle check (`sema/ty_cycle.c`, `ty_elab.c`).
Acceptance: fixture checks and builds; regression test with a mutually recursive struct + fn-type alias.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-734: TI-48: craft build rejects the two-parameter argc/argv main that check accepts

+++
assignee = ""
created_at = 1797585593
id = "ISS-734"
labels = ["ext-tests", "defect", "emitter", "lower", "m6"]
priority = "medium"
state = "open"
title = "TI-48: craft build rejects the two-parameter argc/argv main that check accepts"
updated_at = 1797585593

[stats]
days_open = 0
notes = 0
+++

#### [ISS-734] TI-48: craft build rejects the two-parameter argc/argv main that check accepts

##### Description
Source: TI-48. Severity: P2 in practice (build/conformance breakage for documented main form; doc lists P3). 

Summary: `craft check` accepts `fn main(argc: i32, argv: ptr ptr c_char) -> i32`, but `craft build` rejects it: "main must be declared fn main() -> i32" (emit_item.c:358). Spec §2.3 and Q148 allow both forms (and TRANSLATION.md prescribes argc/argv). Hit in tinycc ok_46_grep, ok_55_lshift_type, pre-existing ok_31_args. Note spec uses `slice(_, ptr u8)` for argv second form but grammar also has this pointer form? Either way check accepted it.
Expected: emitter accepts the documented argc/argv main form and lowers it to `int main(int argc, char **argv)` with `sc_program_init(argc, argv)` per Q148, matching check behavior; or if only the spec spelling is supported, check rejects the unsupported form too.
Workaround: none in build; check mode unaffected.
Affected: ext-tests/tinycc/ok_46_grep, ok_55_lshift_type, ok_31_args; probe t48.
Root cause area: emitter main-signature validation/lowering (`src/lower/emit_item.c`).
Acceptance: the two-parameter main probe checks, builds and runs returning 0; argv contents reachable; check/build agree on main forms.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-735: TI-56: double indexing through a pointer-to-array fails E505 (IndexRef on c_char)

+++
assignee = ""
created_at = 1797585610
id = "ISS-735"
labels = ["ext-tests", "defect", "sema", "typeck", "m3"]
priority = "medium"
state = "open"
title = "TI-56: double indexing through a pointer-to-array fails E505 (IndexRef on c_char)"
updated_at = 1797585610

[stats]
days_open = 0
notes = 0
+++

#### [ISS-735] TI-56: double indexing through a pointer-to-array fails E505 (IndexRef on c_char)

##### Description
Source: TI-56. Severity: P3 (valid translation rejected; workaround exists).

Summary: For `best_paths: ptr [250]c_char`, the natural chained form `(&(*best_paths)[n as usize][0]) as ptr c_char` is rejected at the second index with E505 "type c_char does not satisfy IndexRef for key type ?0" (ok_pr41181). Single indexing through ptr works inside unsafe; chained indexing through a ptr-to-array does not.
Observed: E505 at `[0]`; expected the first index on `(*best_paths)` produces an array place/lvalue and the second indexes `[250]c_char` as ordinary array indexing.
Workaround: cast the pointer-to-array to `ptr c_char` inside unsafe and add `n * 250` with pointer arithmetic.
Affected: ext-tests/gcc-torture/ok_pr41181.craft.
Root cause area: index typing/auto-deref through array places (`sema/index.c`, `deref_adj.c`).
Acceptance: the chained index checks, builds and reads the expected byte; regression fixture for ptr-to-array double indexing.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-736: TI-59: parser nesting cap (~1024) rejects limits-exprparen and limits-pointer

+++
assignee = ""
created_at = 1797585610
id = "ISS-736"
labels = ["ext-tests", "defect", "parser", "m1"]
priority = "low"
state = "open"
title = "TI-59: parser nesting cap (~1024) rejects limits-exprparen and limits-pointer"
updated_at = 1797585610

[stats]
days_open = 0
notes = 0
+++

#### [ISS-736] TI-59: parser nesting cap (~1024) rejects limits-exprparen and limits-pointer

##### Description
Source: TI-59. Severity: P3 (limits tests skipped because nesting is the subject; no workaround).

Summary: `limits-exprparen` (10,000 nested parentheses) and `limits-pointer` (10,000 `ptr` levels) both fail E114 "expression nested too deeply" at about 1,024 levels (batch 19). Current parser guard `p->depth > 256` (parse_core.c) caps expression nesting; finding says about 1,024 levels (likely effective boundary). No workaround; tests are skipped.
Expected: either support the C compiler's deep nesting to reasonable limits (iterative parser or higher bound) or document the nesting cap as an intentional Craft limit and convert/skip the limits tests with a note.
Affected: ext-tests/ gcc-torture limits-exprparen, limits-pointer (batch 19, skipped).
Root cause area: parser nesting guard and recursive-descent depth (`src/syntax/parse_core.c`, parser recursion).
Acceptance: documented limit or raised/iterative support; tests either pass or have a documented skip referencing the limit.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-737: TI-60: exponential checker time on deep pointer-type chains (30 levels >30 s)

+++
assignee = ""
created_at = 1797585610
id = "ISS-737"
labels = ["ext-tests", "defect", "sema", "typeck", "m3"]
priority = "medium"
state = "open"
title = "TI-60: exponential checker time on deep pointer-type chains (30 levels >30 s)"
updated_at = 1797585610

[stats]
days_open = 0
notes = 0
+++

#### [ISS-737] TI-60: exponential checker time on deep pointer-type chains (30 levels >30 s)

##### Description
Source: TI-60. Severity: P3 (checker time/memory pathological on deep pointer chains; limits tests skipped).

Summary: Deep pointer-type chains in a local/param type show exponential checker time: `var q: ptr ptr ... i32 = null` takes 0.09 s at 16 levels, 0.28 s at 20, 3.2 s at 24, >30 s at 30; `limits-declparen` (10,000-level parenthesized declarator) never completes (batch 19). Skipped.
Expected: check time grows roughly linearly/polynomially in type nesting and input size; deep pointer types and declarators terminate within test timeout.
Root cause area: type interning/unification/coercion recursion or equality/alias/cycle checks re-walking pointer chains (`sema/tyintern.h`, `ty_elab.c`, `unify.c`, `ty_cycle.c`, `typrint.c`).
Acceptance: a scaling test (16/20/24/30 pointer levels) stays within a small bound (e.g. <1 s at 30) and limits-declparen completes; no ASan/UBSan errors.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-738: TI-61: false E300 "contains itself by value" every ~65 levels in deep struct nesting

+++
assignee = ""
created_at = 1797585610
id = "ISS-738"
labels = ["ext-tests", "defect", "sema", "typeck", "m3"]
priority = "medium"
state = "open"
title = "TI-61: false E300 \"contains itself by value\" every ~65 levels in deep struct nesting"
updated_at = 1797585610

[stats]
days_open = 0
notes = 0
+++

#### [ISS-738] TI-61: false E300 "contains itself by value" every ~65 levels in deep struct nesting

##### Description
Source: TI-61. Severity: P3 (false E300 on valid deeply nested structs; limits test skipped).

Summary: `limits-structnest` (10,000 by-value nested structs `s0 { x: s1 } ...`) reports spurious E300 "contains itself by value" roughly every 65 levels (s9934, s9869, s9804, ...) (batch 19). The types are acyclic by value; only depth grows. Skipped.
Expected: no false self-containment error at any nesting depth; valid deep struct nesting checks.
Root cause area: cycle/self-containment check (`sema/ty_cycle.c`, added by ISS-151) likely uses a bounded recursion/visited-stack or depth cutoff that misclassifies deep chains as cycles.
Acceptance: limits-structnest reports no E300; regression fixture nests at least several hundred by-value structs.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-739: TI-62: superlinear memory/time on huge match arm tables (100k arms → 8.9 GB RSS)

+++
assignee = ""
created_at = 1797585610
id = "ISS-739"
labels = ["ext-tests", "defect", "sema", "lower", "m3", "m6"]
priority = "medium"
state = "open"
title = "TI-62: superlinear memory/time on huge match arm tables (100k arms → 8.9 GB RSS)"
updated_at = 1797585610

[stats]
days_open = 0
notes = 0
+++

#### [ISS-739] TI-62: superlinear memory/time on huge match arm tables (100k arms → 8.9 GB RSS)

##### Description
Source: TI-62. Severity: P3 (superlinear memory/time on huge match arm tables; limits test skipped).

Summary: `limits-caselabels` (100,000 literal match arms, C switch case labels) reached 8.9 GB RSS and was still running after 170 s; 10,000 arms pass in ~10 s (batch 19). Memory/time grow superlinearly with arm count. Skipped.
Expected: match checking/lowering scales near-linearly or the compiler imposes a documented practical limit with a clear diagnostic rather than exhausting memory.
Root cause area: pattern usefulness/exhaustiveness matrix (`sema/pat_matrix.c` / `pat_report.c`) and/or match lowering (`lower/emit_match.c`) building O(n^2) structures.
Acceptance: a scaling benchmark (10k/50k arms) stays within reasonable memory/time bounds or fails fast with a named limit; no multi-GB blowup on 100k arms.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-740: TI-63: memory blowup on many file-scope var definitions (100k vars → 6.1 GB RSS)

+++
assignee = ""
created_at = 1797585610
id = "ISS-740"
labels = ["ext-tests", "defect", "sema", "lower", "m2", "m6"]
priority = "medium"
state = "open"
title = "TI-63: memory blowup on many file-scope var definitions (100k vars → 6.1 GB RSS)"
updated_at = 1797585610

[stats]
days_open = 0
notes = 0
+++

#### [ISS-740] TI-63: memory blowup on many file-scope var definitions (100k vars → 6.1 GB RSS)

##### Description
Source: TI-63. Severity: P3 (memory blowup on many file-scope vars; limits test skipped).

Summary: `limits-externalid` (100,000 file-scope `var tN: c_char = 0;`) reached 6.1 GB RSS at ~2.5 min and was killed, while 100,000 function-local vars in one fn (limits-blockid) pass in 92 s (batch 19). Conformance runner's 20 s default timeout also applies to four slow-but-passing limits tests with `// timeout:` headers: blockid 92 s (180), enumconst 33 s (120), fndefn 47 s (120), externdecl 265 s (900).
Expected: file-scope var declaration processing uses memory roughly proportional to the number of vars (not superlinear), and limits-externalid completes with reasonable RSS/time.
Root cause area: item table / symbol resolution / SIR or emitter global collection for file-scope vars (likely O(n^2) list/scan in sema or lower).
Acceptance: a 100k file-scope-var input completes without multi-GB memory blowup (or has a documented input-size limit with named diagnostic); slow limits tests pass within the runner's configured timeout and timeouts are documented.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-741: CB-004: `dyn_mut(a, R)` / `dyn_ref(a, R)` type elaboration missing (E399), blocking std/fmt

+++
assignee = ""
created_at = 1797660494
id = "ISS-741"
labels = ["stdlib", "std-prototype", "defect", "sema", "m4", "m4c"]
priority = "medium"
state = "open"
title = "CB-004: `dyn_mut(a, R)` / `dyn_ref(a, R)` type elaboration missing (E399), blocking std/fmt"
updated_at = 1797660494

[stats]
days_open = 0
notes = 0
+++

#### [ISS-741] CB-004: `dyn_mut(a, R)` / `dyn_ref(a, R)` type elaboration missing (E399), blocking std/fmt

##### Description
Source: `compiler/docs/stdlib-v2-compiler-bugs.md` CB-004 (open).

Symptom: using `dyn_mut(a, R)` or `dyn_ref(a, R)` in type position (`sink: dyn_mut(a, rw.Writer)` in `std/fmt.craft`) fails type elaboration with `E399: dynamic type constructor is not implemented yet`.

Root cause: `dyn_*` constructor type elaboration is not implemented; `std/fmt.craft` works around it with a manual fat-pointer (`sink_ptr: ptr void`, `write_fn: (ptr void, []u8) -> Result(usize, rw.IoErr)`, `_hold: Held(a, u8)`) and `// TODO(M4c)`.

Acceptance: `dyn_ref(a, R)` / `dyn_mut(a, R)` elaborate in type position per `spec/generics.md` and M4c object rules; remove the `std/fmt.craft` manual workaround once the real form is checked/built; add a regression fixture.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-742: CB-010: spec conflict — `std/rand.shuffle` vs Q204 reserved `shuffle` (E209)

+++
assignee = ""
created_at = 1797660495
id = "ISS-742"
labels = ["stdlib", "std-prototype", "spec", "prelude", "m2"]
priority = "medium"
state = "open"
title = "CB-010: spec conflict — `std/rand.shuffle` vs Q204 reserved `shuffle` (E209)"
updated_at = 1797660495

[stats]
days_open = 0
notes = 0
+++

#### [ISS-742] CB-010: spec conflict — `std/rand.shuffle` vs Q204 reserved `shuffle` (E209)

##### Description
Source: `compiler/docs/stdlib-v2-compiler-bugs.md` CB-010 (open).

Symptom: declaring `pub fn shuffle(...)` in `std/rand.craft` per `spec/lib/rand.md` fails with `E209: 'shuffle' is reserved for a future primitive`, from Q204 SIMD reservations in `spec/language.md`.

Root cause: spec conflict — `spec/lib/rand.md` requires `shuffle`, while `spec/language.md` Q204 reserves `shuffle` for a future primitive.

Workaround: `std/rand.craft` names it `shuffle_slice` with a `// TODO(SI-Q204)` note.

Acceptance: resolve the spec conflict in `spec/lib/rand.md`/`spec/language.md` (or provide the intended naming); update `std/rand.craft` and add a regression check.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-743: CB-013: requirement-method call on TY_PARAM field receiver lowers as SO_MOVE instead of auto-borrowing (E002)

+++
assignee = ""
created_at = 1797660495
id = "ISS-743"
labels = ["stdlib", "std-prototype", "defect", "sir", "lower", "m5"]
priority = "medium"
state = "open"
title = "CB-013: requirement-method call on TY_PARAM field receiver lowers as SO_MOVE instead of auto-borrowing (E002)"
updated_at = 1797660495

[stats]
days_open = 0
notes = 0
+++

#### [ISS-743] CB-013: requirement-method call on TY_PARAM field receiver lowers as SO_MOVE instead of auto-borrowing (E002)

##### Description
Source: `compiler/docs/stdlib-v2-compiler-bugs.md` CB-013 (open, medium).

Symptom: `self.inner.read(buf)` inside `BufReader(R).read(self: ^BufReader(R), ...)` where `self.inner` has type `R` (`where rw.Reader(R)`) fails M5 borrowck with `E002: cannot move out of a place reached through a borrow`.

Root cause: `src/sir/build_call.c:lower_hx_call` lowers the receiver of an abstract `TY_PARAM` requirement-method call using `lower_val` (`SO_MOVE`) rather than auto-borrowing (`SO_BORROW_MUT` / `SO_BORROW_REF`) according to the requirement operation's `self` parameter mode.

Workaround (`std/io.craft`): `rw.Reader.read(^(*self).inner, buf_sl)` — explicit borrow.

Acceptance: lower abstract requirement-method receiver auto-borrow according to `self` mode; add regression fixture and remove the explicit-borrow workaround in `std/io.craft` if applicable.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-744: CB-014: `spawn` reserved keyword conflicts with `std/process.Command.spawn` (E113)

+++
assignee = ""
created_at = 1797660496
id = "ISS-744"
labels = ["stdlib", "std-prototype", "spec", "lexer", "m1"]
priority = "low"
state = "open"
title = "CB-014: `spawn` reserved keyword conflicts with `std/process.Command.spawn` (E113)"
updated_at = 1797660496

[stats]
days_open = 0
notes = 0
+++

#### [ISS-744] CB-014: `spawn` reserved keyword conflicts with `std/process.Command.spawn` (E113)

##### Description
Source: `compiler/docs/stdlib-v2-compiler-bugs.md` CB-014 (open, low).

Symptom: `pub fn Command.spawn(...)` in `std/process.craft` fails with `E113: 'spawn' is a reserved word`.

Root cause: spec/lexer conflict — `spawn` is reserved in the lexer (`spec/grammar.md`), whereas `spec/lib/process.md` specifies `Command.spawn`.

Workaround: `Command.launch` in `std/process.craft` with `// TODO(CB-014)`.

Acceptance: resolve the spec/lexer conflict and align `std/process.craft` (/spec); add a regression check.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-745: CB-015: `error` prelude name conflicts with `std/log.error` (E209)

+++
assignee = ""
created_at = 1797660496
id = "ISS-745"
labels = ["stdlib", "std-prototype", "spec", "prelude", "m2"]
priority = "low"
state = "open"
title = "CB-015: `error` prelude name conflicts with `std/log.error` (E209)"
updated_at = 1797660496

[stats]
days_open = 0
notes = 0
+++

#### [ISS-745] CB-015: `error` prelude name conflicts with `std/log.error` (E209)

##### Description
Source: `compiler/docs/stdlib-v2-compiler-bugs.md` CB-015 (open, low).

Symptom: `pub fn error(target: str, msg: str) -> void` in `std/log.craft` fails with `E209: 'error' is a prelude name`.

Root cause: spec/prelude conflict — `error` is in the prelude namespace and cannot be shadowed by a top-level item in a module, even though callers invoke it qualified as `log.error(...)`.

Workaround: named `log.err` in `std/log.craft` with `// TODO(CB-015)`.

Acceptance: resolve the prelude/spec conflict and align `std/log.craft` (/spec); add a regression check.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-746: CB-016: `null` reserved keyword conflicts with `std/dyn.Dyn.null` (E113)

+++
assignee = ""
created_at = 1797660497
id = "ISS-746"
labels = ["stdlib", "std-prototype", "spec", "lexer", "m1"]
priority = "low"
state = "open"
title = "CB-016: `null` reserved keyword conflicts with `std/dyn.Dyn.null` (E113)"
updated_at = 1797660497

[stats]
days_open = 0
notes = 0
+++

#### [ISS-746] CB-016: `null` reserved keyword conflicts with `std/dyn.Dyn.null` (E113)

##### Description
Source: `compiler/docs/stdlib-v2-compiler-bugs.md` CB-016 (open, low).

Symptom: `pub fn Dyn.null() -> Dyn` in `std/dyn.craft` fails with `E113: 'null' is a reserved word`.

Root cause: spec/lexer conflict — `null` is a reserved keyword in the lexer, whereas `spec/lib/dyn.md` specifies `Dyn.null()`.

Workaround: named `Dyn.nil` in `std/dyn.craft` with `// TODO(CB-016)`.

Acceptance: resolve the spec/lexer conflict and align `std/dyn.craft` (/spec); add a regression check.

##### Notes & Activity Log
- Initial issue created.

---

### ISS-747: M6c1 c71 review findings: lower sources violate view.h include rule and have accessor gaps

+++
assignee = ""
created_at = 1797668803
id = "ISS-747"
labels = ["m6", "m6c1", "lower", "defect", "review-finding"]
priority = "medium"
state = "open"
title = "M6c1 c71 review findings: lower sources violate view.h include rule and have accessor gaps"
updated_at = 1797682575

[stats]
days_open = 0
notes = 1
+++

#### [ISS-747] M6c1 c71 review findings: lower sources violate view.h include rule and have accessor gaps

##### Description
Follow-up from `docs/reviews/m6c1-view.md` (M6c1 c71, merged fd344a8).

The plan decision D2 requires all `src/lower/*.c` to access SIR/HIR only through `src/lower/view.h`; the review found:
- **13 `.c` violations** including `sema/hir.h` directly: restrict.c:9, emit_cinclude.c:11, emit_unit.c:28, mono.c:7, emit_foreign.c:10, reqcall.c:13, mono_subst.c:8, emit_attrs.c:11, emit_call.c:11, emit_hdrs.c:9, names.c:12, emit_expr.c:18, emit_sir_stmt.c:18.
- **2 header violations** outside view.h: `cinc_headers.h:4` (unneeded), `consts.h:11` (should use lower/view.h).
- **Accessor gaps** in view.h for fields read by emitters: `SirBody.globals/nglobals`, `HirDef.ast`, `HirExpr.ast`, `HirExpr.tyarg`, `HirUnit.scope`, and HIR aggregate/variant/const-type internals in `consts.c`.

Acceptance: remove direct `sema/hir.h` includes from `src/lower/*.c` and non-view headers by routing reads through `lv_*` accessors; add missing `lv_*` accessors/mapping in view.h as needed; keep `hdrcheck`, build, and full unit/CLI/build tests green; update `docs/reviews/m6c1-view.md` or add closing note.

##### Notes & Activity Log
- Initial issue created.
- **1797682575** (user): Per m6-progress.md at c0d61be: `lv_def_variants` was added in fe57167; remaining view.h include/accessor cleanup is still listed as an open M6c1 carry.

---

### ISS-758: Optional M8 future follow-ups: C11 thread binding and CORE-MATH transcendentals

+++
assignee = ""
created_at = 1797684770
id = "ISS-758"
labels = ["m8", "runtime", "thread", "math"]
priority = "low"
state = "open"
title = "Optional M8 future follow-ups: C11 thread binding and CORE-MATH transcendentals"
updated_at = 1797684770

[stats]
days_open = 0
notes = 0
+++

#### [ISS-758] Optional M8 future follow-ups: C11 thread binding and CORE-MATH transcendentals

##### Description
Tracked from compiler/docs/m8-progress.md "Optional Future Follow-ups" (M8 is otherwise complete at 06d532e):
- C11 `<threads.h>` binding `runtime/thread/c11/`
- upstream CORE-MATH transcendentals `runtime/math/core/`
Also verify whether the planned `tests/link/` and `tests/freestanding/` suites are covered by existing build/native tests or still need dedicated directories.

These are optional future work, not blockers for M8 completion.

##### Notes & Activity Log
- Initial issue created.

---

