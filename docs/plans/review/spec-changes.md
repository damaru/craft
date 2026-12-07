# Spec changes from the plan reviews (2026-12-07)

These spec edits apply the user's decisions on reviews R1–R5. Each decision is recorded as a new Annex A row (Q187–Q198 in `spec/language.md`). The normative text it affects was edited to match, so no section contradicts a row. The historical logs (`spec/lib/DECISIONS-B.md`, `spec/lib/OPEN-QUESTIONS.md`) and older rows (Q160, Q172) keep their wording. Where an older row conflicts with a newer one, the newer row governs (Q115).

| Id | Spec file, section | Change | Decision |
|---|---|---|---|
| S1 | language.md Annex A | New rows Q187–Q198 | all below |
| S2 | bindings.md §1.4, §5.1, §5.3 | The math binding is `core-math` (bundled CORE-MATH, MIT licence, correctly rounded in f64 and f32) instead of `fdlibm`; option value and target key `math = core-math\|system` | R4-1, Q187 |
| S3 | modules-and-tooling.md §5 (bindings list, capability fields) | `--math-binding=core-math\|system`; `math = core-math\|system` | R4-1, Q187 |
| S4 | lib/math.md (tier line, accuracy, caveats, C lowering, freestanding, L-math-2) | CORE-MATH wording | R4-1, Q187 |
| S5 | language.md §0.3 freestanding assumptions; stdlib.md `std/math` row | CORE-MATH wording | R4-1, Q187 |
| S6 | language.md §2.2 (steps 3 and 4 paragraph) | Visibility: compile-time code sees the items declared so far; signatures and bodies see the whole unit | R2-1, Q188 |
| S7 | language.md Annex A Q188 | A private item named by an imported `pub fn @` quote is exported under a hidden name; E204 does not apply | R2-2, Q188 |
| S8 | modules-and-tooling.md §5 (compiler-provided units) | Only the toolchain copies are compiler-provided; full prelude unit list (`core`, `reqs`, `builtins`, `ints`, `floats`, `cmp`, `index`, `laws`, `c99`); all prelude laws are in `laws.sc`; the prelude counts as one unit for H.3 place 1 | R2-3, R3-3, Q189, Q191 |
| S9 | modules-and-tooling.md §5 (new paragraph "Interface versions") | An unknown or newer `.sci` version is stale and rebuilt | R2-4, Q189 |
| S10 | bindings.md §1.4 (E214 at the use) | No E214 for uses inside std-directory or compiler-provided units | R4-5, Q189 |
| S11 | errors.md §2.2 | The `?` Option/Result mix is E300, not E301 | R2-5, Q190 |
| S12 | language.md Annex A Q190 | Provisional codes: E300 (uncoded compile errors, recursive struct by value), E505/E506/E508 (declaration-level requirement failures), E500, E311 (`Index*` ambiguity), E113 (`list`/`map` identifiers), E399 (`start`/`spawn` outside a scope), E316 (duplicate `select` arms) | R2-5, R2-6, R3-2, R5-12, Q190 |
| S13 | language.md §7.1 (built-in comparisons) | `bool` has no ordering and no `PartialOrd`/`Ord` | R3-5, Q191 |
| S14 | language.md Annex A Q191 | `Index*` `(T, K) -> V` uniqueness: H.2 literal, E311 at an ambiguous use | R3-4, Q191 |
| S15 | borrow-checker.md §10 (NLL liveness) | Which drops use a borrow: `Drop`-satisfying types recursively; leaf borrows are not drop-live | R3-8, Q192 |
| S16 | language.md Annex A Q192 | E001 vs E017 split (drop/free/move or store through a `mut` parameter: E001; storage end or flow into an outliving place: E017) | R3-7, Q192 |
| S17 | modules-and-tooling.md §3 (lints) | New lints `unreachable_code`, `unused_scope_result`, `unwaited_child` (all `warn`); `deny` counts as an error; the last `--lint` wins | R3-9, R1-D4, Q192, Q194 |
| S18 | language.md §14.4 (trap routine) | The bounds example uses the Q160 form; the line is composed by the libsafec `sc_trap*` routines | R4-6, Q193 |
| S19 | bindings.md §1.1 | New "Trap routines" bullet listing `safec_trap.h` (`sc_trap`, `sc_trap_bounds`, `sc_trap_op`, `sc_trap_explicit`, `sc_trap_startup`, `sc_trap_stub`, `sc_trap_deadlock`, `sc_trap_unreachable`) | R4-6, Q193 |
| S20 | modules-and-tooling.md §3 | JSON shapes of notes, fix and lint (`"code": null`, `"lint": "NAME"`); human output to stderr, NDJSON to stdout; exit status 0/1/2 | R1-D4, R1-D5, Q194 |
| S21 | modules-and-tooling.md §5 (new paragraph "Command line") | `--target`, `--cc`, `--cc-flag` (repeatable) + `SAFEC_CFLAGS`, `--out-dir`, `--keep-c`, `--emit-c`, `--no-rebuild`, `--report[=FILE]`, `--strict-c`, `--json` | R4-8, Q194 |
| S22 | language.md §15.1 (column unit) | A leading BOM is not counted in columns | R1-D6, Q195 |
| S23 | grammar.md `test_item` | `"test" expr block`, also accepted in statement position; E212 and E213 are post-parse checks | R1-D3, Q195 |
| S24 | language.md Annex A Q195 | `diverges` on a `fn @` or a requirement operation is E114; a stray `$` stays E103 (already the §15.2 row) | R1-D6, R1-D7, Q195 |
| S25 | dyn.md §2.1 | An inline `str(static)` has a 32-bit length; a longer one traps | R5-7, Q196 |
| S26 | lib/dyn.md §6.3, §6.4 | `Dyn.get` and `Dyn.insert_at` lose `requires` and trap in the runtime; new `Dyn.float_text(text)` | R5-8, Q196 |
| S27 | lib/json.md §6.3 | `json.lit` is an ordinary `fn @` with a body; a non-`i64` number is passed as text to `Dyn.float_text` (no compile-time floats, Q46) | R5-5, Q196 |
| S28 | examples/json_rpc.sc:45 | `const endpoint = cfg["endpoint"];` first, then `endpoint.as_str()` (no borrow of a temporary) | R5-6, Q196 |
| S29 | examples/map.sc | Adds `PartialEq(Key)`, `Eq(Key)` with three law lines and the `consistent` law of `Hash(Key)`; the header says it type-checks | R3-1, Q196 |
| S30 | bindings.md §2.2 | Atomic unions have the value member `v` first, so `SC_ATOMICn_INIT(v)` = `{ v }` | R5-9, Q197 |
| S31 | concurrency.md §2 (timeouts) | Deadlines are lazy; hooks do not fire at expiry | R5-10, Q197 |
| S32 | rules.md D.3 (discharge certificates) | Current scope: `judge` re-checks derivations and fact origin rules only; no path walk yet; discharges are `main checker only` | R5-1, Q198 |

**Skipped (plan-only, nothing in the spec to change):**
- **R5-3 (split of parent requirement 30) and R5-4 (which library modules the compiler milestones ship):** the spec does not say when modules ship; this is recorded in the plans.
- **R2-7 (match on `own(T)` and closure-kind defaults):** the plan readings stand and stay listed in `compiler/docs/spec-issues.md`.
- **R2-8 (constant folding owned by M2), R2-9 (registration functions instead of weak symbols), R2-10 and R4-9 (setjmp and layout pragmas owned by M6), R3-6 and R4-3 (`.sci` section names), R3-10, R4-2, R4-4, R4-7, R4-10, R4-11, R5-2 and R5-11:** these are implementation and ownership decisions with no spec text.

## Proposals adopted 2026-12-07

All seven proposals of 2026-12-07 in `spec/proposals/` were adopted with their recommended choices. Where a proposal left a point open, these choices were made: `select` stays a contextual word; `restrict` is on by default; every generic instantiation is compiled strict in a relaxed unit; enum step 2 (payload tags) is included; the portable SIMD lowering is the default; `vec` and `mask` are position-restricted, so `use vec = include(std/vec.sc);` stays valid.

| Id | Spec file § | Change | Proposal |
|---|---|---|---|
| S33 | language.md §1.4 | `typeof`, `vec`, `mask` contextual in type position before `(`; pragma names `fp`, `no_restrict`, `target_features` | typeof, simd-vector-types |
| S34 | language.md §2.2 step 4 | `typeof(e)` resolved in Step 4, never run | typeof |
| S35 | language.md §4.2 | `typeof(e)` rules, E323–E325 | typeof (Q199) |
| S36 | grammar.md `type_term`, type-inference.md §2 | `typeof "(" expr ")"`; omitted-type list | typeof (Q199) |
| S37 | lib/meta.md §1 | expressions named with `typeof`; `type_of` not provided | typeof (Q199) |
| S38 | language.md §4.3b, §4.8 | underlying type `: T`, discriminants `= e`, E326–E329, lowering, `Zeroable` by discriminant 0, `as` gives the discriminant | enum-underlying-types (Q200) |
| S39 | grammar.md `enum_decl`, `variant` | `[ ":" type ]`, `[ "=" const_expr ]` | enum-underlying-types (Q200) |
| S40 | lib/meta.md, lib/derive.md | `Variant.value: u64`, `underlying_of`; derive uses discriminants, `Ord` by declaration order | enum-underlying-types (Q200) |
| S41 | language.md §13.3 | C-ABI-compatible list includes enums with an underlying type; excludes `vec` | enum-underlying-types, simd |
| S42 | language.md §13.3 | "never emits `restrict` for a borrow" replaced by the parameter `restrict` rules and the freeze predicate | restrict (Q201) |
| S43 | memory.md §3, modules-and-tooling.md §5, language.md §3.1 | `restrict` contract; `--restrict=on|off`; pragma `no_restrict` | restrict (Q201) |
| S44 | language.md §4.2, §0.3, §3.1 | `vec(T, N)`, `mask(N)`, operations, lowering, `target_features`, E330, E331, E410 | simd-vector-types (Q202) |
| S45 | memory.md §3, comptime-requirements.md (3 places), modules-and-tooling.md §5 | SIMD no longer "libsafec intrinsics only"; "no vector types" limited to device types; target key `simd` | simd-vector-types (Q202) |
| S46 | language.md §4.1, §3.1; modules-and-tooling.md §5; lib/math.md | reduction order; `fp(contract)`/`fp(reassoc)` file pragmas and relaxed flag sets; `sum`, `sum_ordered`, `dot`, `norm2` | floating-point-relaxation (Q203) |
| S47 | language.md §4.2, §13.1, §0.3; memory.md §3 | address-space reservation; reserved names (E209 "reserved"); attribute rules; primitive policy (E410) | address-spaces-and-attributes (Q204) |
| S48 | language.md §4.2, §4.3; generics.md §2; borrow-checker.md §10.6; rules.md G.5.5 | `Held(a, T)`, E332, const arithmetic in type arguments | tensor-view-stress-test (Q205) |
| S49 | memory.md §3; lib/slice.md | range-disjointness contract; `chunks_mut`, `par_chunks` | tensor-view-stress-test (Q205) |
| S50 | examples/tensor.sc | gap notes resolved, `Held` field added | tensor-view-stress-test (Q205) |
| S51 | language.md §15.2, Annex A, Annex B | codes E323–E332, E410; rows Q199–Q205; deferred follow-ups | all |
