# Review of the compiler milestone plans (2026-12-07)

Five reviewers read every plan in `docs/plans/` (about 8,300 lines) against the master plan `safec-compiler.md`, the index `compiler-milestones.md` and the spec. No plan or spec file was changed. Detailed findings, with file:line references and suggested fixes:

| Review | Plans | Blocker | Major | Minor | User decisions |
|---|---|---|---|---|---|
| [R1](R1-index-m0-m1.md) | index, base, M0, M1 | 2 | 12 | 36 | 8 |
| [R2](R2-m2-m3.md) | M2, M3 | 7 | 21 | 20 | 10 |
| [R3](R3-m4-m5.md) | M4, M5 | 2 | 18 | 31 | 10 |
| [R4](R4-m6-m8.md) | M6, M8 | 6 | 14 | 15 | 11 |
| [R5](R5-m7-m9-m10.md) | M7, M9, M10 | 4 | 27 | 30 | 12 |
| **Total** | | **21** | **92** | **132** | **51** |

## Overall verdict

**What holds up.** The plans read the spec correctly. The reviewers spot-checked Q rows, diagnostic codes, mangling examples, task totals and the six prototype parse failures, and found almost no misreadings. The milestone order matches the master plan. `compiler-base.md` matches the implemented `compiler/src/base`. No macOS/Windows implementation work slipped in.

**Where they break.** The plans were written in parallel, and the seams between them do not meet. Most blockers are not about the spec but about two plans owning the same thing, or one plan consuming something its owner never provides. As written, parallel execution would produce name collisions and missing interfaces early (M1–M3) and duplicated subsystems later (M6/M8).

## Cross-cutting themes

1. **Duplicate ownership.** These things are each written by two or three plans:
   - C-compiler probe: M2, M6, M8.
   - FP flags and E409, presets, linked set, `sc_program_init`, link checks, linker-message mapping: M6 and M8.
   - `.sci` satisfaction/inline sections: M4 `@sats`/`@inline` versus M6 `[sat]`/`[inline]`.
   - `src/sema/sema.c`: M2, M3.
   - `LayoutTypeOps`: M3, M6.
   - elision and signature alpha-equality: M4, M5.
   - `runtime/thread/single`: M6, M9d.
   - E214: M8, M10.
   - `build_task.c` and E304-at-spawn: M5, M9.
   - The index §5 ownership table needs one owner per item, and the other plans rewritten to consume.
2. **Name collisions in C.**
   - `CtKind` (M2, M3), `Origin` (M1, M3), `TK_INT`/`TK_FLOAT`/`TK_CHAR` (M1 tokens, M5 `tyview.h`), `TyKind`/`RegionKind` (M3, M5), `CcFamily`/`LinkSet`/`CAP_*` (M6, M8).
   - `sha256_hex` has two signatures (M0, M2).
   - Needs a project-wide prefix convention per area.
3. **Missing provider interfaces.**
   - M2's HIR has no slots M3 needs: match arms, captures, `satisfy` payloads, literal values.
   - `WellKnown`, `res_assoc`, `wk_get`, `ct_eval_u64` and `iface_*` are promised but undefined.
   - M5 has no `SirUnit`, no SIR extension points for M9, and no loan-origin field for two-phase borrows. `RV_CLOSURE` holds one loan per closure.
   - The `Bld` builder state shared by 18 parallel M5 tasks is undefined.
   - `@inline` has no writer task.
4. **Unowned work.**
   - Link checks 3 (proof dependencies) and 5 (gate level): M6, M7 and M8 each point elsewhere.
   - Q119 float folding and Q179 folded intrinsics.
   - Layout pragmas and `std/setjmp` lowering.
   - The B.9 entries of `prelude/laws.sc`, which M4 generates and M7 hand-edits.
5. **Index inconsistencies.**
   - Waves contradict §3 prerequisites: M0c and M1a in one wave; M3b needs M2d; M3d needs M2e; M4b, M6d1, M10c, M10d and M10f/g are vaguer in §3 than in §4.
   - The `qcheck DUE=Mk` rule has no per-milestone row list.
   - The build layout differs: M1's `libsyntax.a` and `build/test_X` against M0's `libcomp.a` and `$(B)/unit/`, so about 30 "done when" commands fail.
6. **Demand order (Q118).** M2's "visible when first built" makes visibility depend on evaluation order, which §2.2 forbids. M3 never routes item typing through `demand()` and never emits E606.
7. **Scope of the stdlib.** M10's pass condition ("every example runs") needs std modules from the separate library plan. Reviewer R5 recommends:
   - keep M9's `std/atomic`/`std/sync` and M10's `std/dyn` (compiler-coupled);
   - trim `std/json` to its C runtime plus `json.lit`;
   - drop `std/test`/`std/assert`;
   - and either schedule the library plan before M10h or split requirement 30.
8. **The proof checker's reach.** M7's `judge` has no CFG to walk for C.3a discharge certificates. Either defer the path walk (`main checker only`, as the spec allows before its milestone) or add a CFG section to the core file.
9. **Spec issues surfaced (for `compiler/docs/spec-issues.md` and the decision process):**
   - E301 has two meanings, and about 20 compile errors have no code.
   - `map.sc` does not type-check as written (missing `PartialEq`/`Eq` for `Key`).
   - `json_rpc.sc:45` is probably E010.
   - The `ScDyn` 16-byte layout is too small.
   - Three trap-message conflicts in §14.4/Q160/bindings §1.1.
   - The math source: D3 rejected msun, but the spec still says "fdlibm/msun" in six places, and musl's libm is largely msun-derived.
   - The `bool` `Ord` slip in M4.
   - The keyword count is 39, not 40.
   - The ABI-1 atomic union text.
   - Lazy deadlines versus the hook firing in Q144.
   - `requires` on `Dyn.get`/`insert_at` against E513.
   - `json.lit` as an intrinsic outside a compiler-provided unit.

## Recommended next step

A **reconcile pass**, before any stage runs:
1. **Fix the index first:**
   - one owner per item in §5;
   - a naming-prefix rule per area;
   - corrected §3 prerequisites and §4 waves;
   - the M0 build layout as the single convention;
   - a per-milestone Q-row due list.
2. **Rewrite the seams in the plans:**
   - M2 HIR slots for M3;
   - M5 extension points and missing types for M6/M7/M9;
   - M6 as owner of the driver layer, with M8 editing it;
   - one `.sci` format (M2's s-expression with registered sections, M4 owning `@sats`/`@inline`).
3. **Take the 51 user decisions,** grouped:
   - spec questions go to the designer session;
   - scope and ownership questions go to you.

   Many reviewers' decisions overlap. Deduplicated, they come to about 30.
4. **Re-run a short review** of the seams only.

The base slice (`compiler/src/base`) is unaffected and stays merged. M0a/M0b can start once item 1 fixes the build-layout convention.
