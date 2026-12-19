# M7 Proofs & Contracts — Implementation Progress Report

Branch: `m7-proofs` (worktree `/home/damaru/Projects/safec-stdlib-2`, off `master` `432ca21`)
Reference: `spec/rules.md` (§B, §C, §D, §G), `compiler/docs/core-format.md`

## Stage Status Overview

| Stage | Scope | Status | Verification |
|---|---|---|---|
| **M7a** | Core IR, `intops`, `core-format.md`, `mk/judge.mk`, `from_hir*`, C.5 policy, `collect_law`, driver options & proof orchestrator | **Complete (foundation)** | `hdrcheck`, `test_options`, `test_proof_core`, `test_proof_intops` PASS |
| **M7b** | Concrete evaluator (`eval.c`), SplitMix64 `by test(D)` generator (`testgen.c`), `mode_test.c`, D.2 report & G.4.5 gate (`report.c`) | **Complete (foundation)** | `test_proof_eval` PASS (all(), sample() boundary-first counterex, gate_exit) |
| **M7c** | Symbolic C.3 normaliser (`norm.c`), C.2 bidirectional proof checker (`check.c`), C.4 termination (`termin.c`), `mode_proof.c` | **Complete (foundation)** | `test_proof_norm` PASS (u8 wrap, neutral x+0, `count_down_zero` induction) |
| **M7d** | Standalone C99 `compiler/judge/` executable (959 lines, zero `src/` includes) + `tests/judge/indep.sh` | **Complete (foundation)** | `make judge`, `tests/judge/indep.sh` PASS (accepts `count_down_zero`, rejects `bad_refl`/`bad_ih`/`open_todo`) |
| **M7e** | Contracts (`requires`/`ensures`), satisfactions, C.3a `requires` discharge (`facts_flow`/`facts_judge`), `@laws` `.sci`, `by check(Goal)`, link checks (`lchk_proofdeps`, `lchk_gate`), full driver/book conformance | **Pending M6e** | Deferred until M6e merges to `master` |

## Files Added / Updated on `m7-proofs`

### `compiler/src/proof/` (auto-globbed into `libcomp.a`)
- `core.h`, `core.c`, `core_ty.c`, `core_print.c` — hash-consed Core IR with alpha-equivalent de Bruijn binders, substitution, shifting, nominal enum/struct registry, and `.core` S-expression printer.
- `intops.h`, `intops.c` — pure `spec/language.md` §4.1/§7.1 integer semantics (8/16/32/64 signed/unsigned wrap-around, div/rem-by-0, MIN/-1, shift traps).
- `obl.h`, `pcx.h`, `pcx.c`, `modes.h`, `modes.c` — obligation table, assumption sets (`assume_add`/`assume_union`), gate levels (`obl_level`), shared fuel counter (`E_600`).
- `from_hir.h`, `policy.c`, `from_hir_ty.c`, `from_hir_pat.c`, `from_hir_stmt.c`, `from_hir_expr.c`, `from_hir_prop.c`, `collect_law.c` — HIR-to-Core adapter (sole `hir.h` consumer in `src/proof/`), C.5 admissibility checks (`E_503`/`E_513`/`E_603`/`E_609`), enum discriminant capture (Q200), Q203 FP pragma rejection.
- `eval.h`, `eval.c`, `testgen.h`, `testgen.c`, `mode_test.c` — concrete evaluator with `PM_MUT` copy-in/copy-out, SplitMix64 + FNV-1a stream seeding, boundary-first generation, `all()` $2^{20}$ cap, counterexample formatting.
- `norm.h`, `norm.c`, `termin.h`, `termin.c`, `check.h`, `check.c`, `mode_proof.c` — C.3 symbolic normaliser (neutral preservation + fact refinement + function unfolding), C.4 structural/arithmetic smaller-arg & Q91 loop termination, C.2 proof checker (`refl`, `rewrite`, `absurd`, `plam`, `ih`, `match`/`if`, `todo`).
- `proof.h`, `proof.c`, `report.c` — `proof_run_unit`, `proof_discharged`, `proof_dump_core`, D.2 text/JSON reports, G.4.5 `gate_exit`.
- Stubs ready for M7e: `mode_assume.c`, `mode_check.c`, `mode_static.c`, `mode_runtime.c`, `collect_contract.c`, `collect_sat.c`, `collect_call.c`.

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
- `compiler/tests/judge/indep.sh` — PASS (1,133 LOC, zero `src/` includes)
- `compiler/tests/judge/diff_int.sh` — PASS (3-way C99 == `judge` == `intops`, 12/12 laws)
- `compiler/tests/proof/` (`ok_assume_gate.sc`, `err_assume_below_tested.sc`, `ok_by_test_add_zero.sc`) — 3/3 PASS via `sh tests/run.sh proof`
- `safec check compiler/std/proof.sc` — PASS

### Spec Proposals Integrated (#12–#16)
- **#12 (`prelude-laws-and-require-proved`):** Added `MD_AXIOM` (`by axiom`, E116 outside compiler-provided `prelude/laws.sc`), `ST_PROVED_PRELUDE` / `ST_AXIOM`, and `GL_PROVED_STRICT` (`--require=proved-strict`) in `obl.h`, `modes.c`, `mode_assume.c`, `mode_proof.c`, `options.c`, `pcx.c`, and `judge/j_main.c`.
- **#13 (`judge-evaluator-alignment`):** Pinned `(target ... (endian little))` and `(eval (fuel N) (max-depth N))` in `docs/core-format.md`, `proof_dump_core`, and `judge/j_check.c`; added `--dump-c99-axioms` audit flag to `judge`.
- **#14 (`decreases-termination-verification`):** Implemented `src/proof/facts_judge.h` / `facts_judge.c` with C.3a structural rules + all 5 fuel-free monotonicity rules (`DR_MONO_SUB`, `DR_MONO_ADD`, `DR_MONO_INTERVAL`, `DR_MONO_DIV_SHR`, `DR_MONO_MOD`), verified on binary search (both branches) and Euclid's GCD.
- **#15 (`old-and-mut-contracts`):** Added `CK_OLD`, relaxed `policy.c` for pure value-type `TY_MUT` parameters, and implemented `src/proof/ssa_mut.h` / `ssa_mut.c` (`ssa_lower_mut_fn`) proving `inc_in_place` by `refl()`.
- **#16 (`proof-ergonomics-and-dependent-arithmetic`):** Added `CK_CAST_EQ` (`(cast-eq ...)`) to Core IR + printer and created Tier-1 comptime draft `compiler/std/proof.sc` (`ring`/`calc` descriptors).

## Next Steps (When M6e Lands or Continuing M7)
1. Implement `mode_check.c` (`by check(name)` invoking `ct_call` with elaborated `Goal`/`PropAst` per `spec/rules.md` §B.6).
2. Implement `src/proof/corefile.c` (`core_file_write` + `judge_run` via `posix_spawn` + E509 cross-check) and add SHA-256 verification to `judge/j_sha.c`.
3. Rebase onto M6e and implement **M7e**: `facts_flow.c` / `facts_judge.c` (C.3a `requires`), `collect_contract.c`, `collect_sat.c`, `collect_call.c`, `@laws` `.sci` section, `lchk_proofdeps.c`, `lchk_gate.c`, `tests/lib/mode.sh` `proof`/`judge` modes, and `book/examples/ch-10*` conformance tests.
