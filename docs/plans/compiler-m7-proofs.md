# PRD: M7 of the Craft compiler, proofs and contracts (`compiler/src/proof/`, `compiler/judge/`)

Status: draft
Workspace: existing. Stage prerequisites are exact (see Execution plan): M7a needs M0c, M2g, M3e, M4d and M6a (`unit_pipe.h` stub, `layout_type`); M7b and M7c need M7a; M7d needs only a06, a07 and a09; M7e needs M7a–M7d, M5e and M6e. Before M5e the borrow check is M5's stub, so M7a–M7c test laws and proofs only; C.3a and contracts are M7e's.
Parent: docs/plans/safec-compiler.md (milestone M7; Requirements 19–20)
Depends on: `compiler-m0-scaffold.md`, `compiler-m2-resolve-modules-ct.md`, `compiler-m3-core-types.md`, `compiler-m4-generics-requirements.md`, `compiler-m5-sir-borrowck.md`, `compiler-m6-emit-build.md` (reconciled; reviews R1–R5 applied)
Related: `spec/rules.md` (§B, §C, §D, §E, §G, §H.2–H.4; Refinement log), `spec/proofs.md` (redirect), `spec/language.md` §9.9, §15.2, §15.3, Annex A rows Q87–Q92, Q96, Q151, Q178, `spec/lib/induct.md`, `spec/lib/derive.md` §5.2, `spec/grammar.md` §2.4 and §2.9, `spec/borrow-checker.md` §10.12, `spec/modules-and-tooling.md` §5 (link checks 3–5); prototype `experiments/prototype/src/{laws,oblig,range_oblig}.c`, `tests/laws`, `tests/m5/laws`, `tests/review5`, `tests/review6`, `tests/gate`; `book/examples/ch-10`, `ch-10.1`

## Problem

The prototype checks laws only as `bool` expressions over a small domain, in its own `law NAME over T { expr }` syntax. The spec now has a full proof system, and the compiler plan's steps 1–6 produce nothing that can carry it.

- **Wrong syntax and semantics.** `experiments/prototype/src/laws.c` (1,118 lines) parses `law … over T`, which `rules.md` F.2 #13 says to migrate. It evaluates with 64-bit integers where the compiled program wraps at the declared width (`prototype-results.md` finding 3, review items 3 and 7), so a `TESTED` verdict can be false for the compiled code. It runs on the raw AST, not on checked code (`prototype-results.md` §9 item 7, `rules.md` D.2).
- **No propositions, no proofs.** There is no `prop`, `eq`, `holds`, implication, `forall`/`exists` (Q151), normaliser (C.3), proof terms (C.2), termination check (C.4, Q90, Q91), assumption sets (C.6) or gate levels (G.4.5). `rules.md` §E.1 marks components 2, 3, 4, 7 and 8 "none".
- **No contracts.** `requires` and `ensures` do not exist in the prototype. `requires` needs the C.3a fact judgment, which reads loan, two-phase and raw-pointer events that only the CFG borrow checker (M5) records.
- **No second checker.** `judge` (D.3) does not exist, and the core file it reads is undefined.
- **The test generator is a guess.** The prototype samples 1000 values from a hash with seed `0x5afec0de`. The spec fixes SplitMix64, a per-obligation seed and boundary inputs first (B.2, Q92).

Milestones M1–M6 give a typed HIR, requirement and satisfaction tables, SIR with borrow events and C emission. M7 builds the checker on top of them.

## Goal

After M7, `safec` elaborates every law, contract, satisfaction law and call-site `requires` to a proposition (or a C.3a judgment), discharges each by its mode, prints the D.2 report, applies the gate, and with `--judge` writes a core file and runs the separate `judge` executable on it.

From the user's side:
- `safec compile FILE.sc` runs the checker after the unsafe check and before C emission (`language.md` §2.2 step 7). It exits 0, 1 or 2 as `language.md` §15.3 says.
- `--require=proved|tested|assumed`, `--test-seed=N`, `--test-max-len=M`, `--emit-core[=FILE]`, `--judge`, `--proof-report=text|json` and `--fuel=N` are accepted. The bare `--report` is M6's build report.
- `judge FILE.core` is a stand-alone program of fewer than 2,000 lines of C99 for laws (D.3), plus a separate certificate module. It shares no source with `src/`.

## Non-goals

- **No M14/M15 certificate checks (decision R5-1, option A).** `rules.md` G.4.3 and E.2 keep the `State`/`Origins`/`L` borrow-certificate re-check for a later milestone, and Q96, G.4.3 and D.3 tie the discharge *path walk* to it. M7 emits a discharge certificate for each statically discharged `requires` (C.3a, Q96): the derivation tree and each fact leaf with its term, value, origin rule, formation point and roots. `judge` re-derives the tree and checks each leaf's origin rule against the recorded condition. It does **not** check that no invalidation event lies on a path between a fact's formation and the call: that stays the main checker's, and `judge` prints `requires discharges: main checker only` (D.3). The core file has no CFG section.
- **No user-checker language beyond the entry point** (B.6). `by check` runs a named `fn @` and handles the three results. `lint` domains and `gen` are not built.
- **No type-level equality service for M3/M4.** G.5 comparison of neutral type terms stays in `sema/`. `norm.h` exports `norm_equal_terms` so that M3/M4 can adopt it later. M7 does not require it. Const-parameter arithmetic in type arguments (Q205) is decided by M3's `cterm_arith` normal form; M7's normaliser must give the same answer on the same integer terms, which task c61 checks.
- **Link checks:** M7 owns checks 3 (proof dependencies) and 5 (gate) of `modules-and-tooling.md` §5 (decisions R4-4, R5-11). M7e fills M6's link-check slots `src/driver/lchk_proofdeps.c` and `lchk_gate.c` (task e31). Check 4 (prelude hash) is M6's `prelude` row. M8 calls nothing of M7's.
- **No library code.** `std/induct`, `std/derive` and `std/test` belong to the library plan after M6. M7 ships fixtures under `tests/proof/lib/` that follow `spec/lib/induct.md` §5 and `derive.md` §5.2 so the compiler's side is tested.
- **No floats in laws or proofs** (Q46, F.2 #14). A float in a proposition, a test or a proof is E603.
- **No SMT or other prover** (D1).
- **The prototype is not touched.** Its law tests are ported, not run.

## Requirements

Each is checked by a test named in the Execution plan. Statuses use the words of `rules.md` C.6.

### Elaboration

1. A `law` item elaborates to a proposition over its parameters. `eq(T, a, b)` type-checks `a` and `b` at `T`. `holds(e)` is `eq(bool, e, true)`. `(P, Q) -> R` is right-associated implication. `forall(x: T, P(x))` and `exists(x: T, P(x))` are accepted wherever a proposition type is (B.1, Q151). `T` of a quantifier that is not a C.5 value type is E500. A non-`bool` argument of `holds`, or a `T` mismatch in `eq`, is E300.
2. Hypothesis parameters follow value parameters and desugar right-associatively (B.2). A hypothesis type that mentions an earlier hypothesis is E500. A hypothesis parameter outside laws, proof defs and function literals in proof defs, or one used as a `match` scrutinee or an `if` condition, is E500.
3. Every function a proposition or proof unfolds passes C.5. A violation is E503 and names the offending definition. This covers `unsafe`, foreign calls, `ptr`/`own`/`gc`, values that need a drop, `union`, allocation, writes through `mut`, `var` globals, interior-mutable reads, and `diverges` functions. A float is E603. `sizeof`/`alignof` of an abstract `T` in a proposition or proof is E609. Concrete `sizeof`/`alignof` take the `std/target` layout model.
4. A law and its proof def are in one unit (B.2, C.1). A `fn @` proof def with no matching `law` is an error. A `by proof` law with no def, or whose proof contains `todo()`, is `open`. An unfolded function of another unit must be `pub` with an exported checked body, else the error names both units. Each import records the body hash. A changed hash makes the law `open`.
5. A user-defined proposition constructor (`fn @sorted(xs: token) -> prop`, B.1 decided 2026-12-04) elaborates through the compile-time interpreter and gives the same Core proposition as the written-out form.

### Normaliser, proof terms, termination

6. The normaliser implements C.3 exactly:
   - closed terms evaluate with §4.1/§7.1 wrap-around and traps;
   - neutral terms stay neutral, so `x + 0` is not reduced;
   - a call unfolds only when its body reaches a `return` without a stuck `match`/`if`;
   - `while` and C-style `for` unfold iteration by iteration;
   - a trap or fuel exhaustion gives no normal form, and `refl()` then fails;
   - shared borrows of value data are transparent;
   - `forall` types compare up to bound-variable renaming;
   - aggregates compare structurally with fuel charged per element.
7. Case refinement follows C.3 exactly:
   - `match x` substitutes `x := ci` in arm `ci`;
   - the `default` arm adds only (`x == ci`, false) for the literals listed in that `match`;
   - an exhaustive `match` with no `default` is stuck unless a fact selects an arm;
   - `if c` adds (`c`, true) and (`c`, false);
   - fall-through after `if c { … leaves }` adds (`c`, false);
   - no other reasoning is done: (`x == 0`, false) does not reduce `x > 0`.
8. Integer identities follow B.9: `eq(u8, 255 + 1, 0)` and `eq(u32, add(x, y), x + y)` are proved by `refl()`. `eq(u32, x + 0, x)` and `x + y == y + x` are not, and a case split does not help.
9. Proof terms of C.2 are checked: `refl`, `rewrite` (elaborated with its motive), `absurd`, hypothesis lambdas, `forall` introduction `(x) => q` and elimination `p(v)` (core rules, Q151), `p(h)` with currying sugar, lemma calls, the induction hypothesis, `const h: P = e;`, `match`/`if` refinement and `todo()`. The body of a proof def may use only these forms and `return`. A loop, `var`, assignment or `defer` in one is an error. `exists_intro`/`exists_elim` are prelude functions, so a law that uses them is `proved assuming` (G.4.7).
10. Termination (C.4, Q90, Q91):
    - **Proof defs.** A recursive call must pass a smaller argument by the four rules (`n - 1` unsigned under `n == 0` false, `n - 1` signed under `n <= 0` false, `s[k..]` under a length fact, a payload variable of the enclosing `match`). Hypothesis arguments are not compared. A cycle of proof defs is E504.
    - **Unfolded functions.** The check runs per SCC of the call graph with a common measure. A failing SCC adds one assumption `termination of {f1, …, fk}` (name order) to each law that unfolds a member.
    - **Loops.** Range `for` and element `for` pass. `while`, C-style `for` and iterator `for` pass only with a `decreases(e)` that matches one of the three patterns of Q91. Otherwise the report says `decreases not verified` with the failing path.
11. Running out of fuel is E600 in a proof or a test, naming the function and the steps used. It is never success (`language.md` §3.2, G.5.4). In a type comparison `norm_equal_terms` returns "no normal form" and the caller (M3/M4, which own type equality) reports E501 "types not comparable" per the G.5.4 table; M7 never reports E600 for a type comparison.

### Modes, status, gate, report

12. `by test(D)` follows B.2 and Q92 exactly:
    - **Domains.** `all()` enumerates ascending with the last parameter fastest and is an error above 2^20 values; `lo..hi` and `lo..=hi` apply to one integer parameter; `sample(n)` is as below.
    - **Generator.** SplitMix64 as specified. The stream's initial state is the build seed (`0x5AFEC0DE5AFEC0DE` or `--test-seed=N`) XOR the 64-bit FNV-1a of `<canonical file path>::<law name>` (`<path>::<fn>.ensures` for a contract).
    - **Values.** The value rules are as listed in B.2 for integers, `bool`, `char`, enums, structs, tuples, arrays, `[]T`, `str(a)` and `ref(a, T)`, and `Lmax` is 16 or `--test-max-len`.
    - **Boundaries first.** The first B inputs are boundary inputs, B being the largest boundary set over the law's integer parameters.
    - **Reporting.** The report and the core file record seed, `Lmax` and target widths. A counterexample prints its zero-based input index. Any other parameter type, and a function-valued parameter, is E500.
13. `by assume("reason")` requires the reason string and reports `assumed: reason`. `by check(name)` runs the named `comptime fn` checker and handles its three outcomes (B.6). A checker taking `item: decl` receives the raw declaration tokens; a checker taking `goal: Goal` receives the elaborated goal AST (`name`, `params`, `hyps`, `target: PropAst`, `decl`) constructed from M7's `CoreLaw` so untrusted proof-producing tactics can inspect the proposition and synthesize core proof terms. A returned `verdict.Proof(token)` is checked by Part C and emitted into the core file for `judge`, giving the law `by proof` status. `Pass` gives `checked by name`; `Fail(diags)` or a CT error fails the law.
14. Status words, assumption sets and statuses follow C.6:
    - an assumption set is the transitive closure through lemma calls and cited satisfaction laws, plus `termination of …`, plus named prelude entries;
    - `proved` needs an empty set;
    - without `--judge`, `proved` and `proved assuming` carry `(main checker only)`.
15. The gate follows G.4.5 and §15.3. Levels are `proved` > `tested` = `runtime` > `assumed`. An obligation's level is the weakest of its own status and its assumption set. `open` and `failed` fail at every level. The default is `tested`. Exit status is 0, 1 or 2. A below-level or open obligation is E514. A failed one keeps its own code. A build with `--f-disable-boundscheck` prints `bounds checks disabled` as the first line of the report and of the `--judge` output, and, next to the gate level, the line `statuses hold only for runs without out-of-range indexes` (`language.md` §15.3).
16. The failure report carries the FR-21.3 fields (law, step, span, expected, observed, facts, hypotheses, fix) in the layout of the two D.2 examples. A test failure shows the counterexample and its input index in place of step, expected and observed. A structured form is one NDJSON record per obligation (Open question 6).

### Contracts, satisfactions, C.3a

17. `requires(e)` and `ensures((r) => e)` follow B.4. The `ensures` law is `(holds(e1)) -> holds(e2[r := f(params)])` discharged by its `by` mode, and `by` is required when there is an `ensures`. `old(x)` is accepted only in `ensures` for a `mut` parameter of copyable type, else E510. An expression in a clause, and every function it calls, must be contract-pure, else E513 naming the definition. An `ensures` using `old(x)` on a function that writes through `mut` cannot be `by proof` (C.5). A non-generic function defined in a unit with `pragma(fp(contract))` or `pragma(fp(reassoc))` (`HirUnit.fp_mode`) is not contract-pure and not admissible in a law or proof either: E513 naming the function and the pragma (Q203). Generic instantiations are always strict and stay admissible.
18. Each `law name by mode;` line of a satisfaction elaborates to the requirement's law with the arguments substituted and the bound functions in place of the operations. A missing law line is an error. `by proof` is checked once, parametrically. `by test` is run per instantiation the program uses and the report lists the instantiations. The contract rule of B.5 holds: identical clauses discharge at once, otherwise the satisfaction needs `requires by mode;` or `ensures by mode;`, and any other extra clause is E508 (G.4.1).
19. A requirement's law cited at a concrete type with a satisfaction in scope, as in `Eq.reflexive(i32, &a.x)`, is a lemma. The citation adds that satisfaction's discharge for the law to the citing law's assumption set (B.3, Q178).
20. The C.3a judgment `G ⊢ e ⇒ b` has exactly the rules `fact`, `not`, `and`, `or`, `eq-bool`, `closed`. It is fuel-free and does not unfold calls with free variables.
    - **Fact grammar and roots** are as in C.3a.
    - **Invalidation** is driven by the borrow checker's events: assignment to a root, creation of any `Mut` loan overlapping a root (two-phase loans counted at activation), exposure of a root to a raw pointer, entering `unsafe` (clears `G`), and loop-entry invalidation.
    - **Formation.** `while`/C-`for` add (`e`, true) in the body and (`e`, false) after the loop unless it contains a `break`. `match` adds (`x == ci`, true). Range, element and iterator `for` and `decreases` add no fact.
    - **Short-circuit conditions.** Each SWITCH edge adds the fact for its own tested operand (`cond`, from M5), and the edge that leaves a `&&`/`||` chain also adds the whole written condition (`cond_whole`). So the then-edge of `if a && b` carries (`a`, true), (`b`, true) and (`a && b`, true), and `requires(a)` is derivable there. Both are sound under the truth-table reading of rule `and`/`or`; the reading is logged in `spec-issues.md` (Open question 22).
    - **Task captures.** A `mut` capture of `v` by `start`/`spawn` invalidates facts on `v` (C.3a rule 2). M5 records it as an ordinary `Mut` loan event (`FEV_MUT_LOAN` at `IN_TASK_START`), so no M7 code is task-specific.
21. At each call, `requires` is substituted and judged. `true` gives `proved` and no run-time check is emitted. `false` is a compile-time error. Anything else is `checked at run time` at gate level `runtime`, and the call is left out of the discharged set that lowering reads (Open question 3 for the code).
22. Each statically discharged `requires` gets a discharge certificate (C.3a, Q96): call site and CFG point, the substituted term, the derivation tree, and for each fact leaf its term, value, origin rule (`if`, `while`, `match`, short-circuit operand), formation point and roots. No CFG and no event list is recorded (decision R5-1).

### Prelude laws, core file, judge

23. `prelude/laws.sc` is the single place that states prelude laws (B.9). Every entry has a mode (`by assume("§…")` with a reason, or `by test(all())` when the domain is at most 2^20), and no entry has two modes. The tool prints `prelude: N entries, A assumed, T tested over all()` and the SHA-256 of the file. Each law reports the entries it uses.
24. `--emit-core` writes a text core file in the format of `compiler/docs/core-format.md`. For each law it holds the elaborated proposition, the fully explicit proof term (each `refl` annotated with its equation, each `rewrite` with its motive, unary `app`, each `match`/`if`), the bodies of every unfolded function in the first-order core language, the claimed assumption set, and `forall` as Π. The file records the prelude hash, the test seed, `Lmax`, the target widths and the layout values used by `sizeof`/`alignof`. Discharge certificates are in the same file.
25. `judge` is a separate executable. Its source is `compiler/judge/*.c` and includes nothing from `compiler/src/`. It has its own reader, evaluator (§4.1/§7.1 written again), conversion check, termination check (call-graph SCCs and the Q91 patterns) and assumption-set recomputation. It prints `ALL PROOFS CHECK` only when every `by proof` law is accepted and its assumption set equals the compiler's, and every discharge certificate's derivation and fact origins are confirmed. It then prints `requires discharges: main checker only`, because the path walk is not re-checked (R5-1). Otherwise it prints `SOME PROOFS FAIL` and names each law that fails or is open. The line after `ALL PROOFS CHECK` gives the count of `proved assuming` laws and the union of their assumptions.
26. `safec --judge` runs `judge` on the emitted core file. A disagreement or a rejected law or certificate is E509. With `--judge` the status carries no `(main checker only)` suffix. The output states the number of discharges whose derivation `judge` confirmed.
27. Corrupting a core file in any one of the classes of the reject corpus (wrong equation, wrong motive, non-smaller recursion, understated assumption set, wrong-width arithmetic, wrong prelude hash, a certificate fact leaf whose origin rule does not produce its term) makes `judge` print `SOME PROOFS FAIL`.

### Integration and conformance

28. Each unit's interface records, in the `@laws` section, law statuses, assumption sets, the body hash of each exported function a law relied on, the unit's prelude hash, and the satisfaction law modes. The checker reads the same records from imports. At link, M7's `lchk_proofdeps` (check 3) compares each recorded body hash with the current hash in the other unit's interface and fails the link on a mismatch, and `lchk_gate` (check 5) applies the gate level to every linked unit's recorded statuses (`modules-and-tooling.md` §5). Check 4 is M6's.
29. After the checker, lowering can ask `proof_discharged(res, call_id)` for each `requires`. `call_id` is M5's `HirId` of the call (M1's `NodeId` of the call expression, as on the SIR `CALL` terminator). M6 emits the run-time trap for every call not in the set (B.4, §14.4). A generic body is judged once and emitted per instantiation with the same set. An imported generic body instantiated in another unit is emitted without this unit's `ProofResult`, so all its checks are emitted: sound, and stated in `docs/proofs.md`.
30. The prototype law tests (`tests/laws`, `tests/m5/laws`, `tests/review5`, `tests/review6`, `tests/grammar/err_law_bad_discharge.sc`) are ported to the grammar.md law syntax and give the verdicts listed in the Execution plan.
31. `book/examples/ch-10/*.sc` and `ch-10.1/*.sc` check with the statuses listed in the Execution plan. The checker reaches the same verdict on each emitted core file as `judge`.
32. The integer semantics of the normaliser, the test evaluator and `judge` agree with each other and with a C compiler on a generated table of operations at every width (the lesson of `prototype-results.md` finding 3).
33. Every Annex A row that M7 implements has at least one test naming it with `// q:`: Q46, Q87, Q88, Q89, Q90, Q91, Q92, Q96, Q98, Q146, Q149, Q151, Q178, Q-P1, Q-P2, Q-P3, and the E500–E514, E600 and E609 diagnostics. These rows are due at M7 (`tests/qrows.d/m7.txt`); M10's groups do not claim them. Q124 (judge rebuilds the CFG, spec M14) is waived there as `n/a: post-M10 (spec M14)`.
34. **Enum discriminants (Q200).** For an enum with `: T` or `= e`, `as` gives the discriminant, not the position, and `from_int` matches discriminants. The normaliser, the test evaluator and `judge` all use the discriminant: the core file records each enum's underlying type and the discriminant of every variant, and `judge` re-derives casts from them. Enums without `: T` and `= e` are unchanged. Tests carry `// q: Q200` and `// q: Q203`; those rows stay due at M3 and M6.

## Design / Approach

### Where M7 sits

```
 typed HIR (laws, contracts, satisfactions, proof defs) ──┐
 requirement/satisfaction tables (M4) ────────────────────┤
 SIR + borrow events (M5) ────────────────────────────────┤
                                                          ▼
                      proof_run_unit()  (src/proof/proof.c)
   collectors ──▶ Obl table ──▶ per-mode discharge ──▶ statuses, assumption sets
   (law, contract, sat law,                    │             │
    call requires)                             │             ▼
                                               │        report + gate
                                               ▼
                       core file ──▶ judge ──▶ cross-check ──▶ E509
```

Step 7 of §2.2 runs once per unit after the unsafe check (step 6) and before emission (step 8). `proof_run_unit` returns a `ProofResult`. The driver reads its exit status, the lowering hook reads the discharged set, and the interface writer reads the records.

### Decisions

**D1. One Core IR, translated once from typed HIR.** `src/proof/from_hir*.c` are the only files that read `hir.h`. They produce `Core` (see Interfaces), a small first-order, hash-consed language: types, terms, propositions, proof terms and function-body statements. The normaliser, the test evaluator, the C.5 checks, the termination check and the core-file printer all read Core only.
- *Why.* The `hir.h` of M2–M4 is built in parallel and will change. Everything below the adapter is then testable with hand-built terms before any front end works, and the translation to the core file is one function whose output a reader can compare to the source (D.3 known gap).
- *Rejected.* Reusing M2's CT interpreter as the evaluator. It has no neutral terms and no fact environment, and `rules.md` G.2 risk 1 says an evaluator that differs from the compiled program is unsound.

**D2. Normaliser and test evaluator are two engines over one Core and one `intops.c`.**
- The *normaliser* (`norm_*.c`) is symbolic: neutral terms, a fact list, unfolding with stuck detection, fuel.
- The *evaluator* (`eval_*.c`) is concrete and fast, so `sample(10000)` of an 8-element sort is cheap. It adds a store for arrays and slice views and copy-in/copy-out for `mut` parameters, so ordinary functions with local arrays and `mut` run (`sort` in B.8).
- Both use `intops.c` for every integer operation. A test (R32) normalises each closed term and evaluates it, and requires equal results. The same table is run through `judge`'s own integer code and through `cc`.
- *Rejected.* One engine only. A symbolic engine is too slow for tests. A concrete engine cannot represent stuck terms.

**D3. Obligations are data, discharge is a table.** This is the prototype's good idea (`oblig.c`: predicate kinds index an ops table), with none of its code. An `Obl` records origin, name, span, mode and result. `mode_ops[mode]` holds `run(ProofCx*, Obl*)`. Collectors (`collect_law.c`, `collect_contract.c`, `collect_sat.c`, `collect_call.c`) create obligations from a unit. Adding a mode or an origin touches one file. Stubs from the scaffold keep the build linkable while stages run in parallel (see Execution plan).

**D4. C.3a facts are a forward dataflow over SIR, with formation points.**
- A fact is (Core term, value, formation point, roots). At a join a fact survives only if it reaches it from every incoming edge with the same formation point. The loop-entry rule of C.3a falls out: a fact formed before a loop and not invalidated in the body keeps its formation point around the back edge, and one re-formed in the body does not.
- Edges that come from a source condition carry the tested operand (`cond`) and, on the edge leaving a short-circuit chain, the whole written condition (`cond_whole`), both from M5 (Requirement 20). Fall-through needs no special rule, because the false edge of an `if` already carries (`c`, false).
- Invalidation reads M5's events (Mut-loan creation, raw-pointer exposure, assignment, `unsafe` regions) per point. Nothing is derived from syntax.
- *Rejected.* A structured walk over HIR with syntactic invalidation. `rules.md` C.3a says explicitly that invalidation is driven by loans, not by the syntax of the write, and the certificate is keyed to CFG points.

**D5. The judgment is its own small file.** `facts_judge.c` holds only the six rules of C.3a and returns a derivation tree. `judge` re-derives the tree; the dataflow that decides which facts reach a call (`facts_flow.c`) is not re-checked (R5-1), so it is the trusted part. The size target of `facts_judge.c` is under 100 lines of C and it has no dependency on `norm*`.

**D6. The core file is S-expression text; `judge` has a reader of about 150 lines.** Text keeps the report's "print each law's core statement" promise (D.3 known gap). S-expressions make an independent reader trivial. The format document is written first (M7a) and is the only thing the judge author may read about the compiler's side.

**D7. `judge` independence is enforced by build rules, not by trust.** `judge/` compiles with `-std=c99 -Wall -Wextra -Wpedantic -Werror` and no `-I` of `src/`. Compiler-side M7 code follows M0's include rule: flags `-Isrc -Isrc/base` only, headers included as `"proof/core.h"`, `"proof/facts.h"`, `"check/facts.h"` (M5 has headers with the same basenames). `tests/judge/indep.sh` fails if any `judge/*.c` includes a path outside `judge/` and the standard library, or if `judge/` plus the certificate module exceed their line budgets. The judge stage is a separate `/execute` run whose workers are told not to read `src/proof/*.c` (Execution plan). The compiler side computes SHA-256 with M0b's `base/hash.h`; `judge` keeps its own private copy (`judge/j_sha.c`), because sharing it would break this rule.

**D8. `by test` evaluates Core, not compiled code.** `rules.md` D.1 step 4 says "the same evaluator", and B.2 says `judge` does not rerun tests. A function that uses something Core cannot represent (`own`, heap, FFI, floats) fails with E500 "cannot evaluate: …" at the law. Open question 4.

### Elaboration details worth fixing now

- **Prop constructors.** `eq`, `holds`, `forall`, `exists`, `->` are recognised syntactically in HIR (they are reserved prelude names, Q86). Anything else of type `prop` goes through the CT interpreter (`fn @` returning `prop` from `quote`) and the resulting token tree is re-elaborated.
- **Hypotheses.** `law f(x: T, h: P)` is stored as `forall x. P -> Q`-shaped Core with the proof def either spelling (B.2).
- **Contracts.** `f.ensures` is a law named `f.ensures` with parameters of `f` and prop `(holds e1) -> holds e2[r := f(params)]`. The `by` mode is the contract's. `requires` is not a law. It is a list of (call site, term) pairs consumed by `collect_call.c`.
- **Satisfaction laws.** `collect_sat.c` takes M4's satisfaction record, the requirement's law proposition and the `const` bindings, and substitutes bound functions for operations before elaboration. Each generic satisfaction yields one obligation for `by proof` and one per used instantiation for `by test` (M4 supplies the list).
- **Cross-unit unfolding.** An imported `pub` function arrives as serialised HIR from the interface (C.5 unfolding, `safec-compiler.md` interface format). `from_hir` treats it like a local function and records its body hash.
- **Stream seed path.** The B.2 stream seed hashes the root-relative path (the form of `file()`, Q153), so seeds and counterexamples do not depend on the checkout directory.
- **Fuel.** One `Fuel` counter is shared by an obligation. Default 2,000,000 steps, `--fuel=N` overrides (the spec fixes no number, Open question 12).

### Performance and caching

- **Cost centres.** The symbolic normaliser (C.3), proof checking, `by test` evaluation, G.5 type-level unfolding and fact maintenance are compile-time-only work a C compiler does not do.
- **Existing bounds.** Per-obligation fuel (above; Open question 12); the two-engine split (D2); the C.3a fuel-free syntactic judgment (no unfolding of calls with free variables); the hash-consed core (`CId` alpha-equality); per-root fact invalidation; interface SHA-256 staleness, so an unchanged unit skips recompilation (`modules-and-tooling.md` §5); the optional `judge`; seeded sample domains (Q92) and the 2^20 `all()` cap (Open question 9); early exit — a `by test` reports the first failure as its counterexample (D.1 step 4), so enumeration stops there instead of exhausting the domain, and the pinned-input tests (b53, b55) require exactly this first-failure-in-stream order; `&&`/`||` short-circuit inside conditions. The prototype stops an infinite compile-time loop in under a second.
- **Further optimisation is Open question 24**: normal-form memoisation, test-result caching by body hash, parallel obligations, prelude caching and type-equality memoisation. None changes a result; all change wall-clock time.

## Interfaces

### Headers M7 owns

All under `compiler/src/proof/` unless noted. Names are final. Each header is written in a scaffold task with the declarations below.

**`core.h`** (written by a01)

```c
typedef uint32_t CId;                          /* hash-consed node id; 0 = none; equal id = alpha-equal */
typedef uint32_t VarId;                        /* free variable (law parameter, evaluated local) */
typedef struct Core Core;                      /* arena + hash-cons table */

typedef enum {                                 /* types */
    CTY_BOOL, CTY_CHAR, CTY_UNIT, CTY_STR, CTY_INT /* w, sgn */, CTY_ARRAY /* len, elem */, CTY_SLICE,
    CTY_TUPLE, CTY_STRUCT, CTY_ENUM /* decl id + type args */, CTY_PARAM /* abstract type, proofs only */,
    CTY_PROP, CTY_FN /* (params) -> result, motives and function-valued parameters */
} CTyKind;

typedef enum {                                 /* terms, propositions, proof terms, statements */
    CK_LIT_INT, CK_LIT_BOOL, CK_LIT_CHAR, CK_LIT_STR, CK_VAR, CK_BVAR /* de Bruijn */,
    CK_PRIM /* op, ty, args */, CK_CAST, CK_CALL /* fn, type args, args */, CK_IF, CK_MATCH, CK_LET,
    CK_TUPLE, CK_STRUCT, CK_ARRAY, CK_VARIANT, CK_FIELD, CK_INDEX, CK_SLICE_RANGE, CK_LEN,
    CK_SIZEOF, CK_ALIGNOF, CK_LAM, CK_APP,
    CK_EQ, CK_HOLDS, CK_IMPL, CK_FORALL, CK_EXISTS,                       /* propositions */
    CK_REFL, CK_REWRITE /* motive, h, p */, CK_ABSURD, CK_PLAM /* hypothesis binder */, CK_PAPP,
    CK_LEMMA, CK_IH, CK_CONSTH, CK_TODO,                                   /* proof terms */
    CK_BLOCK, CK_VARDECL, CK_ASSIGN, CK_WHILE /* cond, decreases, body */, CK_FORRANGE,
    CK_BREAK, CK_CONTINUE, CK_RETURN                                       /* function-body statements */
} CKind;

typedef enum { OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_REM, OP_NEG, OP_SHL, OP_SHR, OP_BAND, OP_BOR,
               OP_BXOR, OP_BNOT, OP_NOT, OP_LAND, OP_LOR, OP_EQ, OP_NE, OP_LT, OP_LE, OP_GT, OP_GE } COp;

typedef struct { CKind k; CId ty; COp op; uint64_t lit; Sym name; uint32_t n; const CId *kid; Pos at; } CNode;

Core *core_new(Arena *a, Interner *in);
CId core_mk(Core *c, CKind k, CId ty, COp op, uint64_t lit, Sym name, const CId *kid, uint32_t n, Pos at);
const CNode *core_get(const Core *c, CId id);
CId core_subst(Core *c, CId t, VarId v, CId by);          /* capture-free: binders are de Bruijn */
CId core_shift(Core *c, CId t, int d, uint32_t cutoff);
bool core_has_var(const Core *c, CId t, VarId v);
CId core_ty_int(Core *c, unsigned bits, bool sgn);        /* and the other type constructors */

typedef struct CFn { Sym name; Sym unit; CId *tparams; uint32_t ntp; VarId *params; CId *ptys;
                     uint8_t *pmode /* PM_VALUE, PM_REF, PM_MUT */; uint32_t np; CId ret; CId body;
                     bool diverges; uint64_t body_hash; } CFn;
```

**`obl.h`** (a02), the obligation record and the data shared by all stages

```c
typedef enum { OR_LAW, OR_ENSURES, OR_SAT_LAW, OR_SAT_REQ, OR_SAT_ENS, OR_CALL_REQ, OR_PRELUDE } OblOrigin;
typedef enum { MD_PROOF, MD_TEST, MD_ASSUME, MD_CHECK, MD_STATIC, MD_RUNTIME, MD_COUNT } Mode;
typedef enum { ST_PROVED, ST_PROVED_ASSUMING, ST_TESTED, ST_ASSUMED, ST_CHECKED_BY,
               ST_RUNTIME, ST_OPEN, ST_FAILED } Status;
typedef enum { GL_NONE = -1, GL_ASSUMED, GL_TESTED, GL_PROVED } GateLevel;  /* runtime ranks as GL_TESTED */
typedef enum { AS_TESTED, AS_ASSUMED, AS_CHECKED, AS_OPEN, AS_TERMINATION, AS_PRELUDE } AssumeKind;
typedef struct { AssumeKind kind; Sym name; Status st; const char *detail; } Assume;
typedef struct { Assume *v; uint32_t n; } AssumeSet;                        /* sorted, no duplicates */

typedef struct Obl {
    uint32_t id; OblOrigin origin; Mode mode; Sym name; const char *qname;  /* qname = <path>::<name> (Q92) */
    Pos at; CId prop; CId proof; const void *src;                           /* src: HIR or SIR handle, adapter-owned */
    Status st; AssumeSet deps; const char *domain; GateLevel level;
    struct Fail *fail; uint8_t main_only;                                   /* "(main checker only)" until judge agrees */
} Obl;

typedef struct ProofCx ProofCx;
typedef struct { Mode mode; const char *name; void (*run)(ProofCx *, Obl *); } ModeOps;
extern const ModeOps mode_ops[MD_COUNT];                                     /* modes.c lists the six */
GateLevel obl_level(const Obl *o);                                           /* weakest of st and deps */
```

**`pcx.h`** (a03), context, options, target widths, fuel

```c
typedef struct { unsigned usize_bits, isize_bits, cshort, cint, clong, clonglong, ptr_bits; } ProofTarget;
typedef struct { GateLevel require; uint64_t seed; unsigned max_len; uint64_t fuel; bool judge, emit_core,
                 json /* --proof-report=json */, nobounds; const char *core_path, *judge_path; } ProofOpts;
typedef struct { uint64_t left, used; Sym where; } Fuel;                    /* E600 names `where` and `used` */
struct ProofCx { Arena *ar; Interner *in; Diags *dg; Core *core; const ProofOpts *opt; ProofTarget tgt;
                 const struct HirUnit *unit; const struct SirUnit *sir; Fuel fuel; /* … */ };
void proof_opts_from(ProofOpts *o, const struct Options *opt);               /* opts.c; reads M7's marked section of M0c's Options */
```

**`from_hir.h`** (a04). The only header that includes `hir.h`.

```c
typedef enum { FM_PROOF, FM_TEST, FM_CONTRACT, FM_FACT } FromMode;           /* policy.c: which features are allowed */
CId  tr_type(ProofCx *, const Type *t, const TySubst *s);                     /* E609 on abstract sizeof, usize via tgt */
CId  tr_expr(ProofCx *, const HirExpr *e, FromMode m, struct TrEnv *env);
CId  tr_stmt(ProofCx *, const HirStmt *s, FromMode m, struct TrEnv *env);
CId  tr_pat(ProofCx *, const HirPat *p, struct TrEnv *env);
CFn *tr_fn(ProofCx *, const HirDef *f, const TySubst *s, FromMode m);         /* NULL after E503/E513/E603 */
CId  tr_prop(ProofCx *, const HirExpr *e, struct TrEnv *env);                  /* Q-P1, C.5, hypothesis desugar */
CId  tr_proof(ProofCx *, const HirDef *proof_def, struct TrEnv *env);         /* c29 */
/* a04 also records, as a comment table at its head, the mapping from every HIR symbol used here to the real name in hir.h. */
```

**`intops.h`** (a05). Pure integer semantics of `language.md` §4.1 and §7.1.

```c
typedef enum { IO_OK, IO_TRAP_DIV0, IO_TRAP_OVERFLOW /* MIN / -1 */, IO_TRAP_SHIFT, IO_TRAP_CAST } IoTrap;
uint64_t io_wrap(uint64_t v, unsigned bits, bool sgn);                        /* canonical bit pattern */
IoTrap   io_bin(COp op, unsigned bits, bool sgn, uint64_t a, uint64_t b, uint64_t *out);
IoTrap   io_cast(unsigned from_bits, bool from_sgn, unsigned to_bits, bool to_sgn, uint64_t a, uint64_t *out);
int      io_cmp(unsigned bits, bool sgn, uint64_t a, uint64_t b);
const char *io_trap_text(IoTrap t);                                           /* "division by zero", … (Q160 wording) */
```

**`modes.h`** and stubs (a08): `mode_test.c`, `mode_proof.c`, `mode_assume.c`, `mode_check.c`, `mode_static.c`, `mode_runtime.c` and the collectors `collect_contract.c`, `collect_sat.c`, `collect_call.c` start as stubs that report `open: not implemented`. The stage that owns a file replaces its body and nothing else.

**`eval.h`** (b01), the concrete evaluator and its value model

```c
typedef enum { V_INT, V_BOOL, V_CHAR, V_STR, V_AGG /* tuple, struct, array */, V_VARIANT, V_VIEW /* object, lo, len */ } VKind;
typedef struct Val { VKind k; uint64_t i; uint32_t tag, n; struct Val **el; struct Obj *obj; } Val;
typedef struct { bool ok; Val *v; IoTrap trap; const char *msg; Pos at; Sym fn; } EvalOut;
EvalOut eval_call(ProofCx *, const CFn *f, Val **args, const CFn *const *fns, size_t nfns);  /* copy-in/copy-out for PM_MUT */
bool    val_equal(const Val *a, const Val *b);
void    val_text(char *buf, size_t cap, const Val *v, CId ty);
```

**`testgen.h`** (b02)

```c
typedef struct { uint64_t s; } Rng;
uint64_t rng_next(Rng *r);                                                    /* SplitMix64, B.2 */
uint64_t fnv1a64(const char *bytes, size_t n);
Rng      rng_for_obl(uint64_t build_seed, const char *qname);
typedef struct { enum { D_ALL, D_RANGE, D_SAMPLE } k; int64_t lo, hi; bool incl; uint64_t n; } Domain;
bool dom_size(const Core *, const CId *ptys, uint32_t np, uint64_t *out);     /* false when above 2^20 for all() */
Val *gen_value(ProofCx *, Rng *, CId ty, unsigned max_len);
uint32_t boundary_count(const Core *, const CId *ptys, uint32_t np);          /* the B of B.2 */
bool test_input(ProofCx *, const Obl *, const Domain *, uint64_t index, Val **args);
```

**`norm.h`** (c01), the normaliser

```c
typedef struct Fact { CId term; bool val; Pos formed; } Fact;
typedef struct { Fact *v; uint32_t n; } Facts;
typedef struct NormCx { ProofCx *pcx; Facts facts; const CFn *const *fns; size_t nfns; AssumeSet *deps; } NormCx;
CId  norm_term(NormCx *, CId t);                                              /* 0 and a diag when stuck by trap or fuel */
CId  norm_prop(NormCx *, CId p);
bool norm_equal_terms(NormCx *, CId a, CId b);                                /* nf(a) == nf(b); also offered to M3/M4 */
void facts_push(NormCx *, CId term, bool val, Pos at);   void facts_pop(NormCx *, uint32_t n);
```

**`check.h`** (c02) and **`termin.h`** (c03)

```c
typedef struct Goal { CId prop; Facts facts; CId *hyps; uint32_t nh; const char *path; } Goal;
bool check_proof(NormCx *, CId proof, const Goal *g, struct Fail **out);      /* bidirectional; records deps */
typedef struct { Sym name; uint32_t pos; } Measure;
typedef struct { Sym *members; uint32_t n; Measure *m; bool ok; } Scc;
Scc *term_sccs(ProofCx *, const CFn *const *fns, size_t n, uint32_t *nscc);   /* common measure or ok = false */
bool term_loop_ok(NormCx *, const CFn *f, CId loop, const char **why);        /* Q91 patterns 1 to 3 */
bool term_proof_call_ok(NormCx *, const CFn *self, CId call, const Facts *);  /* C.4 smaller rules */
```

**`report.h`, `gate.h`, `proof.h`** (b03–b04, b31)

```c
typedef struct Fail { Sym law; const char *step; Pos at; const char *expected, *observed;
                      const char **facts, **hyps; const char *fix; const char *counterex; uint64_t input_index; } Fail;
void report_text(const ProofResult *, FILE *);   void report_json(const ProofResult *, FILE *);
int  gate_exit(const ProofResult *, GateLevel require);                       /* 0, 1; 2 is the caller's */
struct IfaceProofRecs;                                                        /* defined in iface_proof.h (e03) */
ProofResult *proof_run_unit(ProofCx *, const struct HirUnit *, const struct SirUnit *);  /* SirUnit carries BodyFacts */
bool proof_discharged(const ProofResult *, uint32_t call_id);                 /* call_id = HirId of the call; M6, requirement 29 */
bool gate_check_recs(const struct IfaceProofRecs *, GateLevel, Diags *);      /* used by lchk_gate.c (check 5) */
```

**`facts.h`** (e02), C.3a

```c
typedef struct { CId term; bool val; uint32_t formed_point; uint32_t *roots; uint32_t nroots; uint8_t origin; } CFact;
typedef enum { DR_FACT, DR_NOT, DR_AND, DR_OR, DR_EQBOOL, DR_CLOSED } DRule;
typedef struct Deriv { DRule r; CId term; bool val; struct Deriv *kid[2]; const CFact *leaf; } Deriv;
Deriv *facts_judge(Core *, const CFact *G, uint32_t n, CId e, bool want);     /* NULL when not derivable; < 100 lines */
typedef struct { uint32_t call_id; uint32_t point; CId req; Deriv *d; } DCert;
void facts_flow(ProofCx *, const struct SirBody *, const struct BodyFacts *, FactTable *out);
```

**`corefile.h`** (e03). `int core_file_write(ProofCx *, const ProofResult *, FILE *)` and `int judge_run(ProofCx *, const char *core_path, ProofResult *)`. The latter spawns `judge` with `posix_spawn`, parses its output lines, compares assumption sets, and sets `main_only = 0` or E509.

**`docs/core-format.md`** (a06). The one document both sides read. Outline (the task writes the full grammar with every term and statement form):

```
file    = "(" "core" 1 { target | tests | prelude | tydecl | fndecl | axiom | lawdecl | dcert | layout } ")"
target  = "(target" ("usize" N) ("isize" N) ("cshort" N) ("cint" N) ("clong" N) ("clonglong" N) ("ptr" N) ")"
tests   = "(tests" ("seed" HEX64) ("maxlen" N) ")"
prelude = "(prelude" ("sha256" HEX) ("entries" N) ")"
axiom   = "(axiom" NAME ("mode" "assume"|"test") ("reason" STR | "domain" STR) params prop ")"   ; prelude and by-assume laws
fndecl  = "(fn" NAME tparams params type ("body" stmt…) ["(hint" "(measure" N ")" ")"] ")"
lawdecl = "(law" NAME ("mode" "proof"|"test"|"assume"|"check") tparams params ("prop" P) ["(proof" T ")"] ("claims" NAME…) ")"
dcert   = "(dcert" ID ("call" N) ("point" N) ("req" T) ("deriv" D) ("facts" F…) ")"     ; F = (fact T VAL ORIGIN POINT ROOTS); no CFG, no events (R5-1)
```

Example, `count_down_zero` of C.4 (illustrative; the format task fixes spellings):

```
(law count_down_zero (mode proof) (params (n u32))
  (prop (eq u32 (call count_down n) (lit u32 0)))
  (proof (match n
    (arm (lit u32 0) (refl (eq u32 (call count_down (lit u32 0)) (lit u32 0))))
    (default (ih count_down_zero (prim sub u32 n (lit u32 1))))))
  (claims))
```

### Interfaces `judge/` owns

`judge/j.h` (d01) declares the judge's own types (it must not include any `src/` header): `JArena`, `JSx` (S-expression node), `JTy`, `JTerm` (de Bruijn), `JFn`, `JLaw`, `JCert`, `JEnv`, and the entry points `j_load`, `j_check_law`, `j_check_cert`, `j_scc`, `j_assumptions`. Program interface:

```
judge [--prelude PATH] [--json] FILE.core
stdout:  law NAME: ok | law NAME: FAIL reason | law NAME: open
         assumes NAME: A, B          (sorted; machine-read by safec)
         discharge N: derivation confirmed | discharge N: rejected reason
         ALL PROOFS CHECK            | SOME PROOFS FAIL
         requires discharges: main checker only
         K laws proved assuming; assumptions: A, B
exit:    0 all accepted, 1 some law or certificate fails or is open, 2 unreadable file
```

### Consumed, by milestone ("assumed from MK")

Names are the closest the plans give today. Scaffold tasks a03/a04/e01 map each to the real name and record the mapping in a comment table at the head of the header. A mismatch the mapping cannot absorb goes to `compiler/docs/spec-issues.md`.

**From M0** (`compiler-m0-scaffold.md`, reconciled): `Arena`, `Interner`/`Sym`, `SrcMap`/`Pos`, `Diags`/`diag_add` returning `DiagId`, `diag_note`, `xmalloc`; M0b's `vec.h`, `map.h`, `hash.h` (SHA-256 through `sha256_hex`, used for the prelude hash and body hashes), `json.h` (writer, used by `report_json.c`) and `strbuf.h`. No JSON reader is needed: the core file is S-expressions read by `judge`'s own `j_sx.c`, and the compiler never reads JSON. Tests run under M0's `tests/run.sh` with M7's two modes `proof` and `judge`, added by the single designated task a09 to `tests/lib/mode.sh`; the `proof` mode also reads the directives `// proof: NAME STATUS` and `// report: SUBSTR` (unknown to other modes, which ignore them). Waivers go in `tests/qrows.d/m7.txt`; rows are named with `// q: Qnnn`. Build rules go in `mk/proof.mk` and `mk/judge.mk`; M7 never edits the Makefile. Driver: task a23 is M7's one designated driver task: M7's marked section of `Options` in `options.h` and its rows in `options.c`. Error codes come from M0b's `base/codes.h` (`E_500` …); notes only through `diag_note`. M7 adds no `pipeline.c` row: its stage runs through M6's `unit_pipe_hook`.

**From M1:**
- AST nodes for `law_decl`, `requirement_decl`, `satisfy_decl`, `contract` clauses, `discharge` and `test_domain` (`grammar.md` §2.4), the quantifier primary (§2.9), and `decreases(e)` on loops.
- Node ids and positions as `Pos`.
- The parser errors E114 (bad discharge) and the missing-`by` error.

**From M2:**
- `hir.h` (M2's real names): `HirUnit` with its `HirDef` items (alias `HirItem`; kinds `DK_FN`, ct fns, laws, requirements, `DK_SATISFY`, structs, enums), `HirExpr` (`HX_*`), `HirStmt` (`HS_*`), `HirPat` (`HP_*`) with resolved definitions and spans, and the proof-definition flag on fn items (named `is_proof_def` here; a03 binds the real flag).
- The CT interpreter entry `ct_call(Sema*, const HirDef *fn, const CtVal *args, uint32_t n, Pos, CtVal *out)` for user-defined `prop` constructors (it returns token values) and for `by check` checkers.
- `interface.h`: the `@laws` section (owned by M7, registered with `iface_register_kind`) for law statuses, body hashes and the unit's prelude hash; `iface_load` and the lookup of an imported `pub` function's exported HIR.
- The integer widths from M2's `TargetCfg` (`sema/tcfg.h`). Concrete `sizeof`/`alignof` come from M6's `layout_type` through M3's `LayoutTypeOps` (`sema/layout_ops.h`, `tc_layout_ops`), so M7a needs M6a.
- The check-only driver entry (`safec check FILE`, M2's `cmd_check.c`) and flag rows in M0c's `options.c`.
- Reserved names `eq holds forall exists prop` (Q86, E209) and E116.

**From M3:**
- Typed `HirExpr.ty` as hash-consed `const Type *` in a `TyCtx` (`types.h`): kinds `TY_*`, the primitive width and signedness of `TY_PRIM`, `ty_subst`, `ty_fmt`.
- Exhaustiveness results on `match`.
- Integer literal typing.
- Struct/enum field and variant tables.
- E300.

**From M4:**
- `reqs.h`: the requirement table, with ops, laws, prerequisites.
- The satisfaction table: arguments, parameters, `where`, bound `const` operations, `law` lines with their discharge modes, and `requires by`/`ensures by` lines.
- The instantiations a program uses: M4's `Inst` table (`inst_count`, `inst_get` in `sema/generics.h`), filtered by the satisfaction's bound definitions.
- Dispatch for `Req.law(T, …)` citation resolution.
- E505–E507 (not M7's).
- `prelude/*.sc` loading (M2's `prelude_load`). `prelude/laws.sc` is generated by M4's `tools/gen_laws.sh` from `tools/laws.tab`, including the B.9 arithmetic entries and their modes (decision R5-11). M7 writes neither file; a change M7 needs is an edit of `laws.tab` followed by regeneration, under B.9's review rule.
- Requirement queries by M4's real names: `req_get`, `req_resolve`, the `RQ_*` flags, `Env`, and `Sat.clauses` (`SatClause`) for `requires by`/`ensures by`.

**From M5:**
- `sir/sir.h`: `SirUnit` (bodies and their `BodyFacts`), `SirBody`, blocks, points (`SirPt`), `SirOrigin.hexpr`, call terminators with the originating `HirId` (M1's `NodeId` of the HIR node's AST), and `SirTerm`. A `SWITCH` from a **source-written** condition or `match` arm carries `cond` (the tested operand) and `cond_whole` (the whole written condition, so a short-circuit `a && b` lowered to two SWITCHes still names `a && b`), plus its origin kind. Desugared branches (range `for`, `?`, `or else` and so on) carry none.
- `check/facts.h`: `BodyFacts` per body (`FactEvent` records, `facts_at`, `facts_state`, `facts_loan_live`, `facts_loop_invalidated`), giving per point the `Mut` loan creations (a two-phase loan at its activation point, with the call's own `requires` judged before the loan's facts drop), the raw-pointer exposures, each assignment, and the `unsafe` region marks, each with a root local. Phase 6 of `borrow-checker.md` §10.12.
- `IN_TASK_START` borrow captures are ordinary `Mut` loans (`FEV_MUT_LOAN`), so C.3a rule 2 needs no task-specific code.
- Ordering: `proof_run_unit` is called only for units whose borrow check produced no errors. Before M5e merges the borrow stage is a stub and the hook passes through.

**From M6:**
- `src/driver/unit_pipe.h` (M6a stub, M6d1): M7 registers its proof stage with `unit_pipe_hook(UP_AFTER_CHECKS, proof_unit_hook)` at session init. M7 never edits `unit_pipe.c`.
- The link-check slots `src/driver/lchk_proofdeps.c` and `lchk_gate.c` (rows of M6's `link_checks[]`, `LinkCheck {name, run(LinkCtx*)}`), which M7e fills (task e31).
- `--report` is M6's build report; M7 uses `--proof-report=`.
- The emitter's `requires` hook: it emits the run-time trap for every `requires` call unless `proof_discharged` says otherwise. Until M7 lands, it emits all of them.
- A working C compiler (`cc`) for the R32 test.
- The `mk/<area>.mk` convention of M0.

**From M8:** nothing. Link checks 3 and 5 are M7's, in M6's slots (decisions R4-4, R5-11).

## Execution plan

Five stages. Each is one `/execute` run. Each ends with `make -C compiler test` green and is mergeable alone.

```
M7a  Core IR, format, elaboration of bodies and laws        (alone; pool 4)
 ├─ M7b  Evaluator, `by test`, report, gate, law ports       ┐
 ├─ M7c  Normaliser, proof checker, termination, assumptions │ run at the same time (pool 5 each)
 └─ M7d  `judge` (own source directory, own workers)         ┘
M7e  Contracts, satisfactions, C.3a, core file, judge in the loop, book conformance   (after b, c, d; pool 6)
```

M7b, M7c and M7d touch disjoint files. They share only `core.h` and `obl.h`, all written by M7a. **M7d workers must not read `src/proof/*.c`** (D7). Their only input is `spec/rules.md`, `spec/lib/induct.md` and `compiler/docs/core-format.md`.

Cross-milestone edits: task a23 edits M7's marked section of `Options` in M0c's `options.h` and adds M7's rows to `options.c` (M7's one designated driver task), and task e31 fills M6's stub files `lchk_proofdeps.c` and `lchk_gate.c`. The proof stage is registered with M6's `unit_pipe_hook`, so `unit_pipe.c` and `pipeline.c` are not edited. Every other driver change goes into `src/driver/proof_hook.c`, which M7 owns. Tests follow the parent convention (`// expect: Ennn line N`), plus `// exit: N` and `// flags: …` from M0's runner and two directives read by the `proof` mode: `// proof: NAME STATUS`, `// report: SUBSTR`.

### Stage M7a: Core IR, format, elaboration of bodies and laws

~27 tasks. Pool 4. Width: scaffold 8 then scaffold-2 1, code-1 13, test 4, review 1.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| a01 | scaffold | CREATE src/proof/core.h | none | `cd compiler && cc -std=c11 -fsyntax-only -Wall -Wextra -Wpedantic -Werror -Isrc -Isrc/base src/proof/core.h` |
| a02 | scaffold | CREATE src/proof/obl.h | none | same, for `obl.h` |
| a03 | scaffold | CREATE src/proof/pcx.h (codes come from M0b's `base/codes.h`) | none | same, for `pcx.h` |
| a04 | scaffold | CREATE src/proof/from_hir.h (with the HIR mapping table) | none | same, for `from_hir.h` |
| a05 | scaffold | CREATE src/proof/intops.h | none | same, for `intops.h` |
| a06 | scaffold | EDIT docs/core-format.md (replace M0a's placeholder: full grammar of every term, statement, proof term, certificate form; enum declarations with underlying type and per-variant discriminant (Q200); the `count_down_zero` example; `forall` as Π) | none | file has all sections of D.3's list (`grep -c '^## ' docs/core-format.md` ≥ 9) |
| a07 | scaffold | CREATE mk/judge.mk (rule building `$(B)/judge` from `judge/*.c` with `-std=c99` and no `-I` of `src/`, target `judge`, and `ifneq ($(wildcard judge/*.c),)` `ALL_TARGETS += $(B)/judge` `endif` so `make -C compiler` stays green before M7d creates `judge/*.c`). `src/proof/*.c` go into M0's `libcomp.a` and `tests/unit/test_proof_*.c` are built by M0's unit-test rule, so there is no `mk/proof.mk` and no per-area archive | none | `make -C compiler` |
| a08 | scaffold-2 | CREATE src/proof/modes.h, modes.c (registry of the six modes and four collectors), and the stubs mode_test.c, mode_proof.c, mode_assume.c, mode_check.c, mode_static.c, mode_runtime.c, collect_contract.c, collect_sat.c, collect_call.c | a01 a02 a03 | `make -C compiler` |
| a09 | scaffold | EDIT tests/lib/mode.sh (M7's single designated mode task: modes `proof` (reads `// proof:` and `// report:` in addition to M0's directives) and `judge`); CREATE tests/proof/mode, tests/judge/mode, empty area subdirs with `.gitkeep` | none | `sh compiler/tests/run.sh proof judge` exits 0 on the empty areas |
| a10 | code-1 | CREATE src/proof/core.c (hash-consing, constructors, `core_subst`, `core_shift`, free vars) | a01 | `make -C compiler` |
| a11 | code-1 | CREATE src/proof/core_ty.c (type constructors and equality, widths from `ProofTarget`, `core_ty_text`) | a01 a03 | `make -C compiler` |
| a12 | code-1 | CREATE src/proof/intops.c | a05 | `make -C compiler` |
| a13 | code-1 | CREATE src/proof/core_print.c (Core → text per core-format.md) | a01 a06 | `make -C compiler` |
| a14 | code-1 | CREATE src/proof/policy.c (table: HIR feature → allowed per `FromMode`; E503, E513, E603, E609 with the offending definition's name) | a03 a04 | `make -C compiler` |
| a15 | code-1 | CREATE src/proof/from_hir_ty.c (incl. enum underlying type and discriminants from M2's `variant.disc`) | a04 | `make -C compiler` |
| a16 | code-1 | CREATE src/proof/from_hir_expr.c | a04 | `make -C compiler` |
| a17 | code-1 | CREATE src/proof/from_hir_stmt.c | a04 | `make -C compiler` |
| a18 | code-1 | CREATE src/proof/from_hir_pat.c | a04 | `make -C compiler` |
| a19 | code-1 | CREATE src/proof/from_hir_prop.c (eq/holds/impl/forall/exists, hypothesis desugar, Q-P1, user constructors through `ct_call`) | a04 | `make -C compiler` |
| a20 | code-1 | CREATE src/proof/collect_law.c (law items → `Obl`, mode and domain parse, unit placement, proof-def matching) | a02 a04 | `make -C compiler` |
| a22 | code-1 | CREATE src/proof/ptarget.c (widths, `sizeof`/`alignof` layout table) | a03 | `make -C compiler` |
| a23 | code-1 | CREATE src/driver/proof_hook.c, src/driver/proof_hook.h (`stage_proof` / `proof_unit_hook`: runs proof checking in the `proof` Stage row during M7a–M7c before M6c1 replaces the `unit_pipe.c` stub, and registers `proof_unit_hook` with M6's `unit_pipe_hook(UP_AFTER_CHECKS, …)` at session init for full builds; `--dump-core`); EDIT M0c's `src/driver/options.h` (M7's marked section), `options.c` (rows `--require`, `--test-seed`, `--test-max-len`, `--fuel`, `--proof-report`, `--judge`, `--emit-core`, `--dump-core`) and `pipeline.c` (Stage row `proof` → `stage_proof` after `borrowck` / `generics`): M7's one designated driver task | a03 | `make -C compiler` |
| a30 | test | CREATE tests/unit/test_proof_core.c (hash-consing, alpha-equality by id, substitution, shifting) | a10 | `make -C compiler test-unit ONLY=test_proof_core` |
| a31 | test | CREATE tests/unit/test_proof_intops.c (every op at 8/16/32/64, signed and unsigned, trap kinds, shifts, casts) | a12 | `make -C compiler test-unit ONLY=test_proof_intops` |
| a33 | test | CREATE tests/proof/coredump/*.sc and `.golden` (Core dumps of the ch-10.1 functions through `--dump-core`) | a13 a15–a20 a23 | `sh compiler/tests/run.sh proof/coredump` |
| a34 | test | CREATE tests/proof/policy/*.sc (E503 per forbidden feature, E603 float, E609, `diverges`; each names the definition) | a14 a23 | `sh compiler/tests/run.sh proof/policy` |
| a50 | review | review of a01–a34 against rules.md B.1, B.2, C.3 (integer semantics), C.5 | all above | reviewer report, no open findings |

Dependencies inside a batch are on headers only. a08 is a second scaffold batch because the stubs include `core.h`, `obl.h` and `pcx.h`.

### Stage M7b: evaluator, `by test`, report, gate, law ports

~31 tasks. Pool 5. Width: scaffold 4, code-1 13, code-2 2, code-3 1, test 10, review 1. Needs M7a.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| b01 | scaffold | CREATE src/proof/eval.h | a01 | header syntax check |
| b02 | scaffold | CREATE src/proof/testgen.h | a01 | header syntax check |
| b03 | scaffold | CREATE src/proof/report.h, src/proof/gate.h (forward-declares `struct IfaceProofRecs`, defined in e03's `iface_proof.h`) | a02 | header syntax check |
| b04 | scaffold | CREATE src/proof/proof.h | a02 a03 | header syntax check |
| b10 | code-1 | CREATE src/proof/eval_val.c (values, equality, text) | b01 | `make -C compiler` |
| b11 | code-1 | CREATE src/proof/eval_expr.c (prim via `intops`, casts incl. enum `as` by discriminant and `from_int` (Q200), `match`, calls) | b01 a12 | `make -C compiler` |
| b12 | code-1 | CREATE src/proof/eval_stmt.c (blocks, `var`, loops, `break`/`continue`, copy-in/out for `mut`) | b01 | `make -C compiler` |
| b13 | code-1 | CREATE src/proof/eval_agg.c (arrays, slice views over a store, `str`, range index, bounds traps) | b01 | `make -C compiler` |
| b14 | code-1 | CREATE src/proof/testgen_rng.c (SplitMix64, FNV-1a, `rng_for_obl`) | b02 | `make -C compiler` |
| b15 | code-1 | CREATE src/proof/testgen_val.c (per-type draw rules and boundary sets of B.2) | b02 | `make -C compiler` |
| b16 | code-1 | CREATE src/proof/testgen_dom.c (`all()`, ranges, `sample`, 2^20 error, input numbering) | b02 | `make -C compiler` |
| b17 | code-1 | CREATE src/proof/report_text.c (status words, assumption lists, prelude totals line hook, `bounds checks disabled`) | b03 | `make -C compiler` |
| b18 | code-1 | CREATE src/proof/report_fail.c (FR-21.3 blocks, counterexample form) | b03 | `make -C compiler` |
| b19 | code-1 | CREATE src/proof/report_json.c (NDJSON, one record per obligation) | b03 | `make -C compiler` |
| b20 | code-1 | CREATE src/proof/gate.c (levels, `obl_level`, exit code, E514 emission) | b03 a02 | `make -C compiler` |
| b21 | code-1 | CREATE src/proof/opts.c (`proof_opts_from`: reads M7's `Options` section filled by a23's rows: `--require`, `--test-seed`, `--test-max-len`, `--fuel`, `--proof-report`, `--judge`, `--emit-core`) | a03 | `make -C compiler` |
| b22 | code-1 | EDIT src/proof/mode_assume.c (replace stub: reason required, `assumed: reason`) | a08 b03 | `make -C compiler` |
| b30 | code-2 | EDIT src/proof/mode_test.c (replace stub: domains, hypothesis skipping, `old` snapshot, counterexample and index, E500 on unsupported types) | b10–b16 | `make -C compiler` |
| b31 | code-2 | CREATE src/proof/proof.c (`proof_run_unit`: run collectors, run modes by table, build result, `proof_exit_code`) | b04 b17–b20 a08 | `make -C compiler` |
| b40 | code-3 | EDIT src/driver/proof_hook.c (call `proof_run_unit` after the unsafe check, print report, set exit status) | b31 b21 | `make -C compiler` |
| b50 | test | CREATE tests/unit/test_proof_testgen.c (SplitMix64 known answers: first output for state 0 is `0xE220A8397B1DCDAF`; FNV-1a of "" is `0xCBF29CE484222325`; stream seeding; boundary-first order; draw order in aggregates; `char` mapping) | b14 b15 b16 | `make -C compiler test-unit ONLY=test_proof_testgen` |
| b51 | test | CREATE tests/unit/test_proof_eval.c (hand-built Core: loops, `mut` copy-in/out, slices, traps) | b10–b13 | `make -C compiler test-unit ONLY=test_proof_eval` |
| b52 | test | CREATE tests/unit/test_proof_gate.c (level matrix, `open`/`failed`, exit codes) | b20 | `make -C compiler test-unit ONLY=test_proof_gate` |
| b53 | test | CREATE tests/proof/laws/ ports of `tests/laws`: `fail_i32_wrap` (counterexample 2147483647 at input 4), `fail_u64_high` (18446744073709551615 at input 2), `fail_u8_wrap` (128 at input 128), `pass_u64_unsigned` (`tested over sample(1000)`), `err_not_bool` (`E300`) | b40 | `sh compiler/tests/run.sh proof/laws` |
| b54 | test | CREATE tests/proof/laws/ ports of `review6`/`review5`: shift, xor, `shl_grows` (128 at input 128), div-by-zero (0 at 0), `MIN / -1` (-128 at 0), shift-count trap (8 at input 8), parens text, float cast and float literal (`E603`). `err_law_bad_discharge` is not ported here: M1c's grammar-suite port carries it | b40 | same |
| b55 | test | CREATE tests/proof/laws/ ports of `m5/laws`: `cancel_ok`/`cancel_bad` (struct domain, `sample(10000)`), `non_negative_bad` (0 at input 0), `non_negative_ok` (fails, wrap), `sorted_ok`/`sorted_bad` (`[4]i32`). Counterexample values are pinned only when they come from the boundary set; a stream-drawn counterexample is checked for status, input-index form and reproducibility, not for its value | b40 | same |
| b56 | test | CREATE tests/proof/testgen/ reproducibility: same seed gives the same counterexample; `--test-seed` changes the stream; adding a law does not change another's inputs; `--test-max-len` | b40 | `sh compiler/tests/run.sh proof/testgen` |
| b57 | test | CREATE tests/proof/gate/ (default `tested` rejects `assumed`; `--require=assumed` accepts; `--require=proved` rejects `tested`; `open` and `failed` at every level; exit 0/1/2; `bounds checks disabled` line) | b40 | `sh compiler/tests/run.sh proof/gate` |
| b58 | test | CREATE tests/proof/arith/gen.c and run.sh (emits one program per width with a table of ops and expected values from `intops`, compiles it with `cc`, compares with the C compiler's unsigned-arithmetic results) | b12 a12 | `sh tests/proof/arith/run.sh` |
| b59 | test | CREATE tests/proof/sort/ (B.8 `sort` with `ensures … by test(sample(10000))` and the law form; `tested over sample(10000) of [8]i32`) | b40 | `sh compiler/tests/run.sh proof/sort` |
| b60 | review | review of b01–b59 against B.2, Q92, D.2, G.4.5 | all above | reviewer report, no open findings |

### Stage M7c: normaliser, proof checker, termination, assumption sets

~39 tasks. Pool 5. Width: scaffold 3, code-1 21, code-2 1, code-3 2, test 11, review 1. Needs M7a. Independent of M7b and M7d. (c41 and c42 are in code-3 because they need c40.)

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| c01 | scaffold | CREATE src/proof/norm.h | a01 a02 | header syntax check |
| c02 | scaffold | CREATE src/proof/check.h | a01 a02 | header syntax check |
| c03 | scaffold | CREATE src/proof/termin.h | a01 | header syntax check |
| c10 | code-1 | CREATE src/proof/norm_facts.c (fact list, lookup, fact-driven reduction of a term that equals a fact) | c01 | `make -C compiler` |
| c11 | code-1 | CREATE src/proof/norm_prim.c (primitives on literals via `intops`, enum `as` by discriminant (Q200), neutral operands stay) | c01 a12 | `make -C compiler` |
| c12 | code-1 | CREATE src/proof/norm_call.c (unfolding, stuck detection, fuel, the call path named in E600) | c01 | `make -C compiler` |
| c13 | code-1 | CREATE src/proof/norm_case.c (`if`/`match` refinement, `default` rule, exhaustive-without-default) | c01 | `make -C compiler` |
| c14 | code-1 | CREATE src/proof/norm_loop.c (`while`, C-`for`, range `for` unfolding with the state tuple) | c01 | `make -C compiler` |
| c15 | code-1 | CREATE src/proof/norm_agg.c (field, index, `len`, range index of aggregates; structural comparison with per-element fuel) | c01 | `make -C compiler` |
| c16 | code-1 | CREATE src/proof/norm_prop.c (`eq`, `holds`, implication, `forall`/`exists` up to renaming, `sizeof`/`alignof`) | c01 | `make -C compiler` |
| c17 | code-1 | CREATE src/proof/norm.c (`norm_term`, `norm_prop`, `norm_equal_terms` over the files above) | c01 | `make -C compiler` |
| c18 | code-1 | CREATE src/proof/term_graph.c (call graph over `CFn` and proof defs, Tarjan SCC) | c03 | `make -C compiler` |
| c19 | code-1 | CREATE src/proof/term_smaller.c (the four *smaller* forms of C.4) | c03 c01 | `make -C compiler` |
| c20 | code-1 | CREATE src/proof/term_measure.c (common measure per SCC, left-to-right trial, `termination of {…}` assumption) | c03 | `make -C compiler` |
| c21 | code-1 | CREATE src/proof/term_loop.c (`decreases` patterns 1–3, `decreases not verified` with path) | c03 | `make -C compiler` |
| c22 | code-1 | CREATE src/proof/check_refl.c | c02 | `make -C compiler` |
| c23 | code-1 | CREATE src/proof/check_rewrite.c (motive abstraction, replace `nf(a)` by `nf(b)`, well-formedness of `G'`) | c02 | `make -C compiler` |
| c24 | code-1 | CREATE src/proof/check_absurd.c | c02 | `make -C compiler` |
| c25 | code-1 | CREATE src/proof/check_intro.c (`(h1, h2) => q`, `(x) => q` for `forall`, `(x, h) => q` for `exists_elim`) | c02 | `make -C compiler` |
| c26 | code-1 | CREATE src/proof/check_app.c (`p(v)`, `p(h)`, currying, partial application) | c02 | `make -C compiler` |
| c27 | code-1 | CREATE src/proof/check_lemma.c (lemma calls, induction hypothesis, `const h: P = e;`, cycles) | c02 c03 | `make -C compiler` |
| c28 | code-1 | CREATE src/proof/check_case.c (proof-level `match` with `x := ci` substitution, `if`) | c02 | `make -C compiler` |
| c29 | code-1 | CREATE src/proof/from_hir_proof.c (proof def body → proof Core; rejects loops, `var`, assignment, `defer`; `when` closed only) | a04 | `make -C compiler` |
| c30 | code-1 | CREATE src/proof/deps.c (assumption closure, status words, level) | c02 a02 | `make -C compiler` |
| c40 | code-2 | CREATE src/proof/check.c (bidirectional driver over the rule files; goal, hypotheses, facts) | c22–c28 | `make -C compiler` |
| c41 | code-3 | EDIT src/proof/mode_proof.c (replace stub: match law and def by name and signature, `by proof(other)`, open laws, imported body hashes) | c40 c29 c30 | `make -C compiler` |
| c42 | code-3 | CREATE src/proof/fail_proof.c (failure blocks of the two D.2 examples, `fix` hints such as "rewrite with count_down_zero(n)") | c40 | `make -C compiler` |
| c50 | test | CREATE tests/unit/test_proof_norm.c (hand-built Core for each C.3 rule, each `refl` case of the C.4 table, B.9 cases) | c17 | `make -C compiler test-unit ONLY=test_proof_norm` |
| c51 | test | CREATE tests/unit/test_proof_term.c (SCC, common measure, the four smaller forms, decreases patterns) | c18–c21 | `make -C compiler test-unit ONLY=test_proof_term` |
| c52 | test | CREATE tests/proof/proofs/ ok cases: `count_down_zero`, `sorted_short`, `count_down_plus_one`, `flip_twice`, `opposite_involution`, `head_nonempty` (all `proved`) | c41 | `sh compiler/tests/run.sh proof/proofs` |
| c53 | test | CREATE tests/proof/proofs/ err cases: mismatch (`E500` with the D.2 fields), non-smaller recursion (`E504`), `def loop` self-proof, proof-def cycle, `default` arm stuck when the `match` lists a literal the unfolded function does not | c41 c42 | same |
| c54 | test | CREATE tests/proof/proofs/ C.5 cases: unsafe/foreign/ptr/own/var global/mut write in an unfolded function (`E503`), function-valued parameter with `by test` (`E500`) | c41 | same |
| c55 | test | CREATE tests/proof/proofs/ hypothesis and quantifier cases: ordering rule, `h` as `match` scrutinee (`E500`), Π intro/elim, `exists_intro`/`exists_elim` give `proved assuming` | c41 | same |
| c56 | test | CREATE tests/proof/termination/ (SCC common measure, failing SCC gives `termination of {f, g}`, `decreases` patterns 1–3 and a failing pattern) | c41 | `sh compiler/tests/run.sh proof/termination` |
| c57 | test | CREATE tests/proof/lib/std/induct.sc (fixture per `induct.md` §5.1–§5.4) and tests/proof/induct/ (applications of `sym`, `trans`, `cong`, `rewrite_at`, `induct_u32`, `induct_slice`, `and_intro`/`and_elim_*`; all `proved`) | c41 | `sh compiler/tests/run.sh proof/induct` |
| c58 | test | CREATE tests/proof/b9/ (`255 + 1 == 0` by `refl`; `add(x, y) == x + y` by `refl`; `x + 0 == x` not provable; case split does not help; `ch-10.1/06` shape) | c41 | `sh compiler/tests/run.sh proof/b9` |
| c59 | test | CREATE tests/proof/enumdisc/ (`enum E: u8 { A = 1, B = 5 }`: `from_int(x as u8) == x` proved by case split; `E.B as u8 == 5` by `refl`; position-based reading rejected (E500); `// q: Q200`) | c41 | `sh compiler/tests/run.sh proof/enumdisc` |
| c61 | test | CREATE tests/unit/test_proof_cterm_agree.c (generated table of `+ - * / %` terms over const parameters: `norm_equal_terms` agrees with M3's `cterm_arith` on every pair; Q205) | c17 | `make -C compiler test-unit ONLY=test_proof_cterm_agree` |
| c60 | review | review of c01–c59, c61 against C.2–C.6 | all above | reviewer report, no open findings |

### Stage M7d: `judge`

~31 tasks. Pool 4. Width: scaffold 2, code-1 15, code-2 10, test 3, review 1. Needs only a06 (`core-format.md`), a07 (`mk/judge.mk`) and a09. Workers are told not to read `src/proof/*.c`. Every code-2 done-when also runs `sh compiler/tests/judge/indep.sh`, so the line budgets are checked while the code grows, not only at d52.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| d01 | scaffold | CREATE judge/j.h (all types and prototypes; includes only `<stdint.h>`, `<stdbool.h>`, `<stdio.h>`, `<stdlib.h>`, `<string.h>`) | a06 | `cc -std=c99 -fsyntax-only -Wall -Wextra -Wpedantic -Werror judge/j.h` |
| d02 | scaffold | CREATE tests/judge/indep.sh (no include outside `judge/`; `-std=c99`; line budgets: laws part ≤ 2,000, certificate part ≤ 600) | none | `sh tests/judge/indep.sh` |
| d10 | code-1 | CREATE judge/j_util.c (arena, strings, vectors) | d01 | `make -C compiler judge` |
| d11 | code-1 | CREATE judge/j_sx.c (S-expression reader with positions) | d01 | `make -C compiler judge` |
| d12 | code-1 | CREATE judge/j_ty.c (types, struct and enum declarations with discriminants, widths) | d01 | `make -C compiler judge` |
| d13 | code-1 | CREATE judge/j_int.c (own §4.1/§7.1 integer semantics) | d01 | `make -C compiler judge` |
| d14 | code-1 | CREATE judge/j_term.c (de Bruijn terms, shift, substitution, alpha-equality) | d01 | `make -C compiler judge` |
| d15 | code-1 | CREATE judge/j_load.c (S-expression → file structures: target, tests, prelude, fns, laws, axioms, certificates) | d01 | `make -C compiler judge` |
| d16 | code-1 | CREATE judge/j_sha.c (SHA-256 for `--prelude`) | d01 | `make -C compiler judge` |
| d17 | code-1 | CREATE judge/j_main.c (CLI, exit codes) | d01 | `make -C compiler judge` |
| d18 | code-1 | CREATE judge/j_out.c (output lines, `ALL PROOFS CHECK`, union of assumptions) | d01 | `make -C compiler judge` |
| d20 | code-1 | CREATE tests/judge/ok/ A: `count_down_zero`, `sorted_short`, `count_down_plus_one`, `flip_twice` as hand-written `.core` files, derived from C.4 and `core-format.md` | a06 | `ls tests/judge/ok \| wc -l` ≥ 4 |
| d21 | code-1 | CREATE tests/judge/ok/ B: enum case split, `induct_u32` and `induct_slice` with Π, `and_intro`, an `exists` user | a06 | same |
| d22 | code-1 | CREATE tests/judge/ok/ C: SCC with common measure, `decreases` patterns, `rewrite` with motive, prelude axiom giving `proved assuming` | a06 | same |
| d23 | code-1 | CREATE tests/judge/bad/ A: wrong `refl` equation, wrong rewrite motive, `absurd` of a non-contradiction, non-smaller recursion, missing arm | a06 | `ls tests/judge/bad \| wc -l` ≥ 5 |
| d24 | code-1 | CREATE tests/judge/bad/ B: understated assumption set, prelude hash mismatch, wrong-width arithmetic, Π intro leaking a fact, `todo` left in | a06 | same |
| d25 | code-1 | CREATE tests/judge/cert/ (discharge certificates: accepted derivations; rejected ones with a wrong rule, a wrong leaf term, a leaf whose origin rule does not produce its term, a `not`/`and`/`or` node over the wrong child; the output line `requires discharges: main checker only`) | a06 | `ls tests/judge/cert \| wc -l` ≥ 6 |
| d30 | code-2 | CREATE judge/j_eval.c (closed evaluation of terms and primitives) | d10 d12 d13 d14 | `make -C compiler judge && sh compiler/tests/judge/indep.sh` |
| d31 | code-2 | CREATE judge/j_exec.c (function bodies: statements, loops, calls, with environments) | d10 d13 d14 | `make -C compiler judge && sh compiler/tests/judge/indep.sh` |
| d32 | code-2 | CREATE judge/j_norm.c (neutral terms, facts, `if`/`match` refinement) | d14 d13 | `make -C compiler judge && sh compiler/tests/judge/indep.sh` |
| d33 | code-2 | CREATE judge/j_conv.c (normal-form equality, aggregates, `forall` up to renaming) | d14 | `make -C compiler judge && sh compiler/tests/judge/indep.sh` |
| d34 | code-2 | CREATE judge/j_check.c (bidirectional proof checking driver) | d14 d15 | `make -C compiler judge && sh compiler/tests/judge/indep.sh` |
| d35 | code-2 | CREATE judge/j_rules.c (`refl`, `rewrite`, `absurd`, intros, application, lemma, induction hypothesis, case) | d14 | `make -C compiler judge && sh compiler/tests/judge/indep.sh` |
| d36 | code-2 | CREATE judge/j_termin.c (call graph, SCCs, common measure, proof-def cycles) | d14 | `make -C compiler judge && sh compiler/tests/judge/indep.sh` |
| d37 | code-2 | CREATE judge/j_dec.c (the three `decreases` patterns) | d14 | `make -C compiler judge && sh compiler/tests/judge/indep.sh` |
| d38 | code-2 | CREATE judge/j_assume.c (recompute assumption sets, compare with the claim) | d14 d15 | `make -C compiler judge && sh compiler/tests/judge/indep.sh` |
| d39 | code-2 | CREATE judge/j_cert.c (re-derive the C.3a tree, check each fact leaf's origin rule; print `requires discharges: main checker only`; no path walk, R5-1) | d14 d15 | `make -C compiler judge && sh compiler/tests/judge/indep.sh` |
| d50 | test | RUN corpus: `sh compiler/tests/run.sh judge`; fix batches are added at run time | d10–d39 | `sh compiler/tests/run.sh judge` |
| d51 | test | CREATE tests/judge/int_oracle.c (judge's integer code against `cc` on the R32 table) | d13 | `sh compiler/tests/run.sh judge` |
| d52 | test | RUN `sh tests/judge/indep.sh` and line budgets | all | `sh tests/judge/indep.sh` |
| d60 | review | review of `judge/` against D.3 only (reviewer reads no `src/proof/`) | all above | reviewer report, no open findings |

### Stage M7e: contracts, satisfactions, C.3a, core file, judge in the loop, conformance

~38 tasks. Pool 6. Width: scaffold 4, code-1 19, code-2 2, test 12, review 1. Needs M7a, M7b, M7c, M7d, M5e (facts, loans) and M6e (link-check slots, `requires` emission, a working link).

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| e01 | scaffold | CREATE src/proof/contract.h, src/proof/lemma.h | b04 c01 | header syntax check |
| e02 | scaffold | CREATE src/proof/facts.h | a01 | header syntax check |
| e03 | scaffold | CREATE src/proof/corefile.h, src/proof/prelude_laws.h, src/proof/bycheck.h, src/proof/iface_proof.h | b04 | header syntax check |
| e04 | scaffold | CREATE tests/proof/lib/README (fixture rules) | none | `test -f tests/proof/lib/README` |
| e10 | code-1 | CREATE src/proof/contract_req.c (`requires` → term, run-time check descriptor) | e01 | `make -C compiler` |
| e11 | code-1 | CREATE src/proof/contract_ens.c (`ensures` law, `old(x)`, E510, `by` required) | e01 | `make -C compiler` |
| e12 | code-1 | CREATE src/proof/purity.c (contract-purity over the HIR call graph, interior-mutable list, relaxed-unit functions (Q203), E513) | e01 | `make -C compiler` |
| e13 | code-1 | EDIT src/proof/collect_contract.c (replace stub; uses e10–e12) | e01 | `make -C compiler` |
| e14 | code-1 | EDIT src/proof/collect_sat.c (replace stub: satisfaction law lines, generic instantiations, missing law line) | e01 | `make -C compiler` |
| e15 | code-1 | CREATE src/proof/sat_contract.c (B.5 contract rule, `requires by`, `ensures by`, E508) | e01 | `make -C compiler` |
| e16 | code-1 | CREATE src/proof/lemma_cite.c (`Req.law(T, …)` citation, satisfaction deps) | e01 | `make -C compiler` |
| e17 | code-1 | CREATE src/proof/facts_form.c (fact grammar on HIR conditions, roots, purity of calls) | e02 | `make -C compiler` |
| e18 | code-1 | CREATE src/proof/facts_flow.c (forward dataflow over SIR with formation points, invalidation by events, `unsafe`, loops) | e02 | `make -C compiler` |
| e19 | code-1 | CREATE src/proof/facts_judge.c (the six rules, derivation tree; under 100 lines) | e02 | `make -C compiler` |
| e20 | code-1 | EDIT src/proof/collect_call.c (replace stub: substitute `requires`, decide true / false / run time, fill the discharged set) | e02 e01 | `make -C compiler` |
| e21 | code-1 | CREATE src/proof/cert_build.c (`DCert` with derivation, fact leaves with origin rule, formation point and roots; no events, no CFG) | e02 | `make -C compiler` |
| e22 | code-1 | CREATE src/proof/core_fns.c (transitive set of unfolded functions and axioms per law) | e03 | `make -C compiler` |
| e23 | code-1 | CREATE src/proof/core_file.c (assemble and write the file per core-format.md) | e03 | `make -C compiler` |
| e24 | code-1 | CREATE src/proof/prelude_laws.c (entries, totals line, hash, per-law entries used) | e03 | `make -C compiler` |
| e25 | code-1 | CREATE src/proof/iface_proof.c (law statuses and body hashes to and from interfaces; stale makes `open`) | e03 | `make -C compiler` |
| e26 | code-1 | CREATE src/proof/judge_run.c (spawn `judge`, parse its lines, compare assumption sets, E509, drop `main_only`) | e03 | `make -C compiler` |
| e27 | code-1 | EDIT src/proof/mode_check.c (replace stub) and CREATE src/proof/bycheck.c (host: build `decl` or elaborated `Goal`/`PropAst` `CtVal` from `CoreLaw` per checker signature, run checker through `ct_call`, handle `verdict` `Pass`/`Fail`/`Proof(token)`, feed returned proof token through Part C + core emission for `judge`; unit/conformance test with a `Goal`-inspecting tactic returning `Proof(quote { ... })`) | e03 | `make -C compiler test` |
| e28 | code-1 | EDIT src/proof/mode_static.c and src/proof/mode_runtime.c (replace stubs; status words `proved` and `checked at run time`) | e02 | `make -C compiler` |
| e30 | code-2 | EDIT src/driver/proof_hook.c (`--judge`, `--emit-core`, prelude totals, link `judge_run`, exit codes) | e23 e26 | `make -C compiler` |
| e31 | code-2 | EDIT M6's src/driver/lchk_proofdeps.c and lchk_gate.c (replace the stubs: check 3 compares each recorded body hash in `@laws` with the importee's current hash; check 5 applies the gate level to every linked unit's statuses through `gate_check_recs`; both fail the link with no executable written) | e25 b20 | `make -C compiler` |
| e50 | test | CREATE tests/proof/book/ch10_*.sc copies (`contracts`: `div_pos` tested over `sample(10000)`, the guarded call in `safe_ratio` proved with no run-time check; `hypothesis`: `sorted_short` proved; `induction`: `count_down_zero` proved) with `// proof:` lines | e30 | `sh compiler/tests/run.sh proof/book` |
| e51 | test | CREATE tests/proof/book/ch101_*.sc (the six `ch-10.1` files: 01 `tested over all()` and `tested over sample(10000)`; 02, 03, 05 `proved`; 04 `proved assuming: u32_one_plus_pred (assumed: wrapping two's-complement identity)`; 06 `proved assuming: u32_add_zero (assumed: prelude identity)`) | e30 | same |
| e52 | test | CREATE tests/proof/contracts/ (B.4, B.7, B.8: `requires` proved, rejected at compile time, checked at run time with level `runtime`; `ensures` tested; `old(x)` and E510; E513 cases, including a function from an `fp(reassoc)` unit (`// q: Q203`); `--require=proved` rejects `runtime`) | e30 | `sh compiler/tests/run.sh proof/contracts` |
| e53 | test | CREATE tests/proof/c3a/ (`if`, `while`, fall-through, `match`, `&&`/`\|\|` conditions; invalidation by assignment, explicit `^v`, receiver adjustment, two-phase activation timing, closure `mut` capture, `for x in ^v`, raw-pointer exposure, `unsafe` clears, loop-entry; one test per rule of C.3a; `if a && b` makes `requires(a)` provable from the per-operand fact; a `start`/`spawn` `mut` capture invalidates, marked `// xfail: needs M9b` until M9 lands, and M9g removes the mark) | e30 | `sh compiler/tests/run.sh proof/c3a` |
| e54 | test | CREATE tests/proof/sat/ (satisfaction law modes, missing law line, generic satisfaction `by proof` once and `by test` per instantiation, B.5 contract rule, E508) | e30 | `sh compiler/tests/run.sh proof/sat` |
| e55 | test | CREATE tests/proof/derive/ (hand-written expansions of `derive_eq` per `derive.md` §5.2: all fields `proved` gives `proved`; a tested field gives `proved assuming … (tested)` and `--require=proved` rejects; owner and generic types stay `by test(sample(256))`) | e30 c57 | `sh compiler/tests/run.sh proof/derive` |
| e56 | test | CREATE tests/proof/judge/all.sh (runs `--judge` on every test with `by proof`; expects `ALL PROOFS CHECK`, equal assumption sets and the `requires discharges: main checker only` line) and mutate.sh (corrupts each emitted core file in the seven classes of R27; expects `SOME PROOFS FAIL` and E509) | e30 d50 | `sh tests/proof/judge/all.sh && sh tests/proof/judge/mutate.sh` |
| e61 | test | CREATE tests/proof/link/ (two-unit programs: a changed body of an importee's unfolded function fails the link by check 3; a unit below `--require` fails the link by check 5; no executable is written in either case) | e31 | `sh compiler/tests/run.sh proof/link` |
| e57 | test | CREATE tests/proof/prelude/ (totals line, hash in the core file, editing one entry changes the hash and `judge --prelude` rejects the old file) | e30 | `sh compiler/tests/run.sh proof/prelude` |
| e58 | test | CREATE tests/unit/test_proof_facts.c (every rule of C.3a on hand-built facts, derivation shapes) | e19 | `make -C compiler test-unit ONLY=test_proof_facts` |
| e59 | test | CREATE tests/unit/test_proof_corefile.c (compiler output for `count_down_zero` parses in `judge` corpus form; text equals the hand-written file of d20 up to spelling fixed in core-format.md) | e23 d20 | `make -C compiler test-unit ONLY=test_proof_corefile` |
| e60 | test | CREATE tests/qrows.d/m7.txt (`Qn due M7` for every row of Requirement 33, `Q124 n/a: post-M10 (spec M14)`; every due row is named by a `// q:` tag in its test) | all tests | `make -C compiler qcheck STRICT=1 DUE=M7` |
| e70 | review | review of M7 as a whole against `rules.md` D.3 and the requirement list | all above | reviewer report, no open findings |

### Totals, width and critical path

| stage | tasks | widest batch | pool | runs with |
|---|---|---|---|---|
| M7a | 27 | 13 | 4 | alone |
| M7b | 31 | 13 | 5 | M7c, M7d |
| M7c | 39 | 21 | 5 | M7b, M7d |
| M7d | 31 | 15 | 4 | M7b, M7c |
| M7e | 38 | 19 | 6 | alone |
| **M7** | **166** | **21** | | |

Maximum parallel width: 21 tasks in one batch (M7c code-1); M7e code-1 has 19. With the recommended pools, at most 14 workers run at once during M7b ‖ M7c ‖ M7d.

**Critical path:** a06 `core-format.md` → a01 `core.h` → a10 `core.c` → a16–a18 `from_hir_*` → (M7c) c12 `norm_call` → c17 `norm.c` → c40 `check.c` → c41 `mode_proof` → (M7e) e22–e23 `core_file` → e26 `judge_run` → e56 `judge/all.sh`.

Inherently sequential: a06 before every `core.h`-dependent task and before all of M7d; `check.c` after the check rule files; the driver hook edits (a23, b40, e30) are serial because they share `proof_hook.c`.

## Open questions

Each goes to `compiler/docs/spec-issues.md` with the reading M7 implements.

1. **Qualified name for satisfaction laws and instantiations.** B.2 defines the stream seed for a law and for `f.ensures`. It does not say how to name a satisfaction's law line (`path::Req(Args).law`?) or one instantiation of a generic satisfaction. M7 uses `<path>::<Req>(<args text>).<law>`, with the instantiation's argument text. Needs a decision, since Q92 says every conforming checker produces the same inputs.
2. **`by test` of a law with hypothesis parameters.** The generator has no rule for a proposition-typed parameter. M7 draws the value parameters, evaluates the hypothesis propositions and skips the input when one is false (counting it as an input and printing the skip count). Spec silent.
3. **Code for a `requires` that judges `false` at compile time.** Decided (R5-12): provisional E500 with the call as span; the spec change is logged.
4. **How much of the language `by test` evaluates.** D.1 says "the same evaluator", and E.1 describes a value-only subset. The tested function in B.8 and the ch-10 examples use local arrays and `mut`. M7's evaluator supports value data, local `var`, loops and `mut` by copy-in/copy-out. It rejects `own`, heap, FFI and floats with E500 "cannot evaluate". Is that the intended reach, or should tests run compiled code?
5. **The `verdict`, `diag`, `decl` and `Goal`/`PropAst` types for `by check`.** Resolved (2026-12-16, `spec/rules.md` §B.6): `verdict` is `Pass | Fail([]diag) | Proof(token)`, `diag` is `{ span, message }`, and a `by check(name)` checker accepts either `item: decl` (raw declaration tokens) or `goal: Goal` (`{ name, params, hyps, target: PropAst, decl }`, read-only elaborated goal AST for untrusted proof-producing tactics).
6. **Structured report schema (FR-21.4).** `requirements.md` is not in the repository, and `spec/` gives no schema. M7 defines NDJSON with the fields of the text report, in the style of `modules-and-tooling.md` §3.
7. **Facts in the core file.** D.3 says each `match` and `if` is recorded "with its facts". M7 records the structure and lets `judge` recompute the facts (a recorded fact that `judge` does not derive is a rejection). Confirm that recorded facts are not trusted.
8. **`sizeof`/`alignof` values in the core file.** C.3 says the file records the layout model with the widths, so `judge` cannot recompute it without type layouts. M7 records one `(layout T size align)` line for each concrete use and `judge` trusts the table. Confirm.
9. **`all()` over more than 2^20 values.** Decided (R5-12): provisional E500 at the law; the spec change is logged.
10. **The initial list of prelude entries (B.9).** Resolved (R5-11): M4's generator (`tools/laws.tab`, `gen_laws.sh`) writes the B.9 entries and their modes. The original reading follows for the record. The spec gives the rule and one example, not the list. M7 writes a minimal set (identities for 0, 1 and negation at each width, `x + 0`, `x * 1`, commutativity of `+` and `*`), `by test(all())` for 8- and 16-bit widths, `by assume` with section citations otherwise. The set needs review, as B.9 requires for any change.
11. **Unit-placement error code.** Decided (R5-12): provisional E500, naming both units; the spec change is logged.
12. **Default fuel.** `language.md` §3.2 names a fuel budget without a value. M7 uses 2,000,000 steps per obligation.
13. **Edges from desugared branches.** Resolved: M5's `SirTerm` carries `cond_whole`, the whole written condition, on every SWITCH from a source-written condition, including short-circuit chains.
14. **Borrow certificate scope.** Decided (R5-1, option A): `judge` re-checks derivations and fact origins only; the path walk and the `State`/`Origins`/`L` re-check wait for the spec's later mechanism, and `judge` prints `requires discharges: main checker only`. The original text follows for the record. `rules.md` G.4.3 puts the `State`/`Origins`/`L` re-check at a later milestone (the spec's own M14 and M15 are not the compiler plan's). The parent plan's Requirement 20 says `judge` re-checks "every certificate". M7 does the discharge certificates and the CFG path walk, using `judge`'s own CFG and the recorded events, but not ownership states or loan sets. Confirm this reading.
15. **Judge size target.** D.3 says under 2,000 lines of C99 and says the target is set again when certificates are added. M7 budgets 2,000 for laws and 600 for the certificate module.
16. **Type-level equality service.** Resolved: type equality is M3/M4's; `norm_equal_terms` returns "no normal form" when fuel runs out and the caller reports E501 (Requirement 11). G.5.5 says type equality uses the normaliser. M3/M4 may have built their own folding of array lengths. `norm_equal_terms` is offered but nothing depends on it. Which side owns G.5?
17. **`qrows.txt` conflicts.** Resolved by M0: rows are named by `// q:` tags in tests, and each milestone keeps its waivers in its own `tests/qrows.d/m7.txt`.
18. **Which unit owns `prelude/laws.sc`.** Resolved (R3-3, R5-11): M4 generates it from `tools/laws.tab`, including modes and the B.9 entries. M7 does not edit it; the former task e29 is removed.
19. **`std/induct` and `std/derive` fixtures.** `derive_eq` needs the library plan (it uses the macro facilities of M2). M7's `tests/proof/derive/` uses hand-written expansions. When the library plan lands, they should be replaced by the generated ones.
20. **`usize`/`isize`/`c_*` widths in `judge`.** The core file records widths (C.3). A proof that depends on the width holds only for that target. The report should say so. The spec does not say how.
21. **User-defined proposition constructors through the CT interpreter.** Resolved: M2's public `ct_call` returns `CtVal` values, tokens included.
22. **Short-circuit facts.** C.3a rule `and`/`or` says "standard truth-table rules". M7 forms a fact per SWITCH operand (`cond`) and one for the whole chain (`cond_whole`) on the leaving edge (Requirement 20). Logged for the spec.
23. **Master plan wording.** The parent plan's M7 pass condition should say `judge` agrees on assumption sets too, and that generated derive proofs (Q178) are tested with hand-written expansions until the library plan (Requirement 19, e55). Recorded for the orchestrator.
24. **Check caching and parallelism.** The spec fixes bounds (fuel, domains, hashes) but says nothing about reuse within or across builds. M7 proposes, all result-preserving: (a) memoise `(term, fact snapshot) -> normal form` — facts invalidate per root, so the cache key must include the fact state, or only fact-independent reductions are cached; (b) cache `by test` verdicts keyed by `(function body hash, seed, domain)` — the body hash is already recorded for cross-unit unfolding, so an unchanged `sample(n)` law costs zero on rebuild; (c) parallelise obligations — each obligation owns its own `Fuel` counter, so laws, tests and units are independent (the judge stage already runs with parallel workers); (d) cache the prelude check results by the SHA-256 of `prelude/laws.sc` (the fixed 41-entry list, B.9); (e) memoise type equality for G.5 (`norm_equal_terms` is already offered, Open question 16). (b) is needed before stage M7b, (a) and (e) before M7c.
