# M7 Proofs & Contracts — Implementation Progress Report

Branch: `master` (completed after M6e)
Reference: `spec/rules.md` (§B, §C, §D, §G), `compiler/docs/core-format.md`

## Stage Status Overview

| Stage | Scope | Status | Verification |
|---|---|---|---|
| **M7a** | Core IR, `intops`, `core-format.md`, `mk/judge.mk`, `from_hir*`, C.5 policy, `collect_law`, driver options & proof orchestrator | **Complete** | `hdrcheck`, `test_options`, `test_proof_core`, `test_proof_intops` PASS |
| **M7b** | Concrete evaluator (`eval.c`), SplitMix64 `by test(D)` generator (`testgen.c`), `mode_test.c`, D.2 report & G.4.5 gate (`report.c`) | **Complete** | `test_proof_eval` PASS (all(), sample() boundary-first counterex, gate_exit) |
| **M7c** | Symbolic C.3 normaliser (`norm.c`), C.2 bidirectional proof checker (`check.c`), C.4 termination (`termin.c`), `mode_proof.c` | **Complete** | `test_proof_norm` PASS (u8 wrap, neutral x+0, `count_down_zero` induction) |
| **M7d** | Standalone C99 `compiler/judge/` executable (1,133 lines, zero `src/` includes) + `j_sha.c` + `tests/judge/{indep,diff_int}.sh` | **Complete** | `make judge`, `tests/judge/indep.sh`, `tests/judge/diff_int.sh` (12/12) PASS |
| **M7e** | Contracts (`requires`/`ensures`/`old(x)`/`by runtime`/SSA `mut`), implementations, C.3a `facts_flow` + `collect_call` + `(dcert ...)`, `by check(Goal)`, `@laws` `.crafti` section (`sci_laws.{h,c}`), `lchk_proofdeps` & `lchk_gate`, `requires` elision in `unit_pipe.c`, unblocked all 24 `prelude/laws.craft` generic `Eq`/`Ord` implementations (0 `BLOCKED`), and `M7-002` `holds`/`eq` prop type-checking | **Complete** | `test_proof_sci_link` PASS, 14/14 `tests/proof/` PASS, `tests/build/m7_laws_sci/run.sh` PASS (`build`: 23/0), `check_prelude.sh`/`hdrcheck`/`qcheck` (205/205) PASS |

## Files Added / Updated on `m7-proofs`

### `compiler/src/proof/` (auto-globbed into `libcomp.a`)
- `core.h`, `core.c`, `core_ty.c`, `core_print.c` — hash-consed Core IR with alpha-equivalent de Bruijn binders, substitution, shifting, nominal enum/struct registry, and `.core` S-expression printer.
- `intops.h`, `intops.c` — pure `spec/language.md` §4.1/§7.1 integer semantics (8/16/32/64 signed/unsigned wrap-around, div/rem-by-0, MIN/-1, shift traps).
- `obl.h`, `pcx.h`, `pcx.c`, `modes.h`, `modes.c` — obligation table, assumption sets (`assume_add`/`assume_union`), gate levels (`obl_level`), shared fuel counter (`E_600`).
- `from_hir.h`, `policy.c`, `from_hir_ty.c`, `from_hir_pat.c`, `from_hir_stmt.c`, `from_hir_expr.c`, `from_hir_prop.c`, `collect_law.c` — HIR-to-Core adapter (sole `hir.h` consumer in `src/proof/`), C.5 admissibility checks (`E_503`/`E_513`/`E_603`/`E_609`), enum discriminant capture (Q200), Q203 FP pragma rejection.
- `eval.h`, `eval.c`, `testgen.h`, `testgen.c`, `mode_test.c` — concrete evaluator with `PM_MUT` copy-in/copy-out, SplitMix64 + FNV-1a stream seeding, boundary-first generation, `all()` $2^{20}$ cap, counterexample formatting.
- `norm.h`, `norm.c`, `termin.h`, `termin.c`, `check.h`, `check.c`, `mode_proof.c` — C.3 symbolic normaliser (neutral preservation + fact refinement + function unfolding), C.4 structural/arithmetic smaller-arg & Q91 loop termination, C.2 proof checker (`refl`, `rewrite`, `absurd`, `plam`, `ih`, `match`/`if`, `todo`).
- `proof.h`, `proof.c`, `report.c` — `proof_run_unit`, `proof_discharged`, `proof_dump_core`, D.2 text/JSON reports, G.4.5 `gate_exit`.
- `collect_contract.c`, `collect_sat.c`, `facts_flow.h`, `facts_flow.c`, `collect_call.c` — function contracts (`requires`/`ensures`/`old(x)`/`by runtime`/SSA `mut` `by proof`), `implement` law/contract lines, forward C.3a dataflow over `SirBody` + `BodyFacts`, call-site discharge (`(dcert ...)` emission and `proof_discharged`).
- `corefile.h`, `corefile.c`, `mode_check.h`, `mode_check.c`, `mode_assume.c`, `mode_runtime.c`, `mode_static.c` — `.core` emission + `judge_run` (`E_509`), `by check(Goal)` runner, `by assume`/`by axiom` (`E_116`), `by runtime`.
- `sci_laws.h`, `sci_laws.c` — `@laws` `.crafti` section writer/reader (`prelude-sha256`, `gate`, `(law name status (assumes ...))`), registered in `sci_m6_register()`.

### Driver Integration & Link Checks
- `compiler/src/driver/unit_pipe.c` — runs `proof_run_unit` for units with laws/contracts or M7 flags, records `@laws` into `.crafti`, enforces `--require=...` (`E_514`), and passes `proof_discharged` to `LowerOpts.discharged` so `requires.c` elides discharged runtime checks.
- `compiler/src/driver/lchk_proofdeps.c` — cross-unit proof dependency check over `@laws` `.crafti` sections (rejects `failed` laws or `proved` laws depending on `assumed`/`open` laws with `E_406`).
- `compiler/src/driver/lchk_gate.c` — program-wide gate check over `@laws` `.crafti` sections (`assumed` < `tested` < `proved` < `proved-strict`, reporting `E_406` on violations).

### `compiler/judge/` & Build Fragment
- `compiler/mk/judge.mk` — builds `build/judge` with `-std=c99 -Wall -Wextra -Wpedantic -Werror -Ijudge` (no `src/` includes).
- `compiler/judge/j.h`, `j_sx.c`, `j_int.c`, `j_check.c`, `j_main.c` — standalone 959-line C99 proof & certificate verifier.

### Driver & Docs
- `compiler/src/driver/options.h`, `options.c` — added M7 CLI flags (`--require`, `--test-seed`, `--test-max-len`, `--proof-report`, `--emit-core`, `--judge`, `--dump-core`).
- `compiler/src/driver/proof_hook.h`, `proof_hook.c`, `cmd_check.c`, `main.c` — opt-in M7 CLI hook running `proof_run_unit`, `--dump-core`, `--emit-core`, `--judge`, `--proof-report=text|json`, and `--require=...` (`E_514`) with zero impact on non-M7 runs.
- `compiler/docs/core-format.md` — full normative v1 `.core` S-expression grammar & `count_down_zero` example.

### Tests
- `compiler/tests/unit/test_proof_core.c` — PASS
- `compiler/tests/unit/test_proof_intops.c` — PASS
- `compiler/tests/unit/test_proof_eval.c` — PASS
- `compiler/tests/unit/test_proof_norm.c` — PASS
- `compiler/tests/unit/test_proof_proposals.c` — PASS (proposals #12, #14, #15)
- `compiler/tests/unit/test_proof_check_and_judge.c` — PASS (`by check(Goal)` + `core_file_write` + `judge_run` + `--prelude` SHA-256)
- `compiler/tests/unit/test_proof_sci_link.c` — PASS (`@laws` round-trip, `lchk_proofdeps`, `lchk_gate`)
- `compiler/tests/build/m7_laws_sci/run.sh` — PASS (end-to-end two-unit build with `--require=tested`, `@laws` emitted in `.crafti`, `lchk_proofdeps` + `lchk_gate` + `lchk_prelude` clean)
- `compiler/tests/judge/indep.sh` — PASS (1,133 LOC, zero `src/` includes)
- `compiler/tests/judge/diff_int.sh` — PASS (3-way C99 == `judge` == `intops`, 12/12 laws)
- `compiler/tests/proof/` — 12/12 PASS via `sh tests/run.sh proof`:
  - `ok_assume_gate.craft`, `err_assume_below_tested.craft`, `ok_by_test_add_zero.craft`
  - `err_policy_float.craft` (`E603`), `err_policy_unsafe.craft` (`E503`), `err_policy_sizeof_abstract.craft` (`E609`)
  - `ok_by_proof_refl_judge.craft` (`--require=proved-strict --judge`), `err_axiom_outside_prelude.craft` (`E116`)
  - `ok_contract_ensures_runtime.craft` (`old(x)` + `by runtime`), `ok_contract_call_discharged.craft` (C.3a `(dcert ...)` + `--judge`), `err_contract_call_undischarged.craft` (`E514`)
  - `ok_satisfy_law_tested.craft` (`implement` law line `by test(all())`)
- `craft check compiler/std/proof.craft` — PASS

### Spec Proposals Integrated (#12–#16)
- **#12 (`prelude-laws-and-require-proved`):** Added `MD_AXIOM` (`by axiom`, E116 outside compiler-provided `prelude/laws.craft`), `ST_PROVED_PRELUDE` / `ST_AXIOM`, and `GL_PROVED_STRICT` (`--require=proved-strict`) in `obl.h`, `modes.c`, `mode_assume.c`, `mode_proof.c`, `options.c`, `pcx.c`, and `judge/j_main.c`.
- **#13 (`judge-evaluator-alignment`):** Pinned `(target ... (endian little))` and `(eval (fuel N) (max-depth N))` in `docs/core-format.md`, `proof_dump_core`, and `judge/j_check.c`; added `--dump-c99-axioms` audit flag to `judge`.
- **#14 (`decreases-termination-verification`):** Implemented `src/proof/facts_judge.h` / `facts_judge.c` with C.3a structural rules + all 5 fuel-free monotonicity rules (`DR_MONO_SUB`, `DR_MONO_ADD`, `DR_MONO_INTERVAL`, `DR_MONO_DIV_SHR`, `DR_MONO_MOD`), verified on binary search (both branches) and Euclid's GCD.
- **#15 (`old-and-mut-contracts`):** Added `CK_OLD`, relaxed `policy.c` for pure value-type `TY_MUT` parameters, and implemented `src/proof/ssa_mut.h` / `ssa_mut.c` (`ssa_lower_mut_fn`) proving `inc_in_place` by `refl()`.
- **#16 (`proof-ergonomics-and-dependent-arithmetic`):** Added `CK_CAST_EQ` (`(cast-eq ...)`) to Core IR + printer and created Tier-1 comptime draft `compiler/std/proof.craft` (`ring`/`calc` descriptors).

## Status
M7a–M7e are **Complete** on `master`:
- Core IR, evaluator, symbolic normaliser, bidirectional checker, C.4 termination, and standalone C99 `judge` (1,133 LOC, zero `src/` includes).
- Contracts (`requires`/`ensures`/`old(x)`/`by runtime`/SSA `mut`), C.3a `facts_flow` + `(dcert ...)`, `requires` elision in `unit_pipe.c`, `@laws` `.crafti` section, and link checks (`lchk_proofdeps`, `lchk_gate`, `lchk_prelude`).
- All spec proposals #12–#16 integrated and verified.

- Wave 2–3 updates: `M7-003` (`while` `decreases(e)` extraction) fixed; `ISS-668` (`holds(a.b <op> c)` in theorem hypothesis parameters) fixed (`book/verify.sh`: 41/41, 0 xfail).
