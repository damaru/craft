# SafeC C prototype: plan

Status: plan, 2026-12-01. Not started. Companion to `spec/language.md` v0.4, `spike-cat.md`, and `spike/safec_spike.py`.

## 1. Purpose

Build one prototype in C that tests four ideas of the language before the design grows further. The prototype is a research tool. It is not the production compiler, and its code may be thrown away once the four ideas have been tested.

The four ideas:

1. **C lowerability.** Typed SafeC lowers to strictly conforming C99 that a C compiler accepts and that behaves like the source (REQ-5).
2. **Meta-programming through an interpreter.** Compile-time functions (`comptime fn name`), `token` values, and `quote` / `$` splices run in a VM inside the compiler (REQ-18, REQ-19).
3. **Borrow checking.** Ownership and borrow rules (REQ-2 to REQ-8, REQ-11, E001 to E003).
4. **Bend-like rules and proofs.** Declared laws and rules checked by a general mechanism (REQ-22, FR-22.7, FR-20.5, candidate F4).

Ideas 3 and 4 are one mechanism. The borrow checker is a rule checker that uses the general proof mechanism. The prototype tests that claim directly: the borrow rules are written as ordinary rules and discharged by the same checker that discharges user laws.

## 2. Architecture

```
source (.sc)
  -> lexer            (port of spike lexer)
  -> parser           (port of spike parser; Annex C grammar)
  -> AST
  -> name resolution and type checking (subset)
  -> compile-time phase:  interpreter VM runs comptime fn name, quote, splices (idea 2)
  -> obligation generation: borrow rules and user laws become obligations (idea 3, 4)
  -> obligation checker: one engine discharges all obligations (idea 3, 4)
  -> C99 lowering     (port of spike lowering rules, Q32)
  -> cc -std=c99 -Wall -Wextra
```

Two runtimes:
- **Interpreter VM.** Runs compile-time code. Values: integers, booleans, strings, `token` (syntax node), type values. It must be deterministic and must not touch the host except through explicit compiler APIs.
- **Generated C.** The VM is not part of the output. Output is plain C99 with no runtime (REQ-5).

## 3. The general obligation mechanism (ideas 3 and 4)

One engine. Inputs are obligations of the form "fact F holds at program point P, given facts G", produced from three sources:
- borrow rules: a use of a borrow requires that the borrowed owner has not been freed and that no conflicting borrow is live at P (liveness from FR-4.1);
- declared laws (`law` in a compile-time function or contract, FR-22.3);
- lowering preconditions (for example, index in range, FR-23.6).

The engine discharges an obligation by: (a) a built-in rule for the obligation's form, or (b) a proof the user supplies (a compile-time function returning a witness), or (c) reports the obligation as open, with its goal printed (REQ-21).

Prototype scope: built-in rules for borrow conflicts and freeing, plus user laws checked by evaluation over a finite set of inputs (tested, not proved, FR-22.7). Real proofs are out of scope.

Success condition for ideas 3 and 4 together: the borrow checker's E001 to E003 results are produced by the same engine that reports a failing user law, and the engine's output format is identical for both.

## 4. The four experiments

Each experiment has a pass criterion. A failure is a result, and it goes into the design notes.

### E1. C lowerability
- Input: `examples/cat.sc`, and a set of small programs covering integers, structs, arrays, slices, pointers, `match` with `default`, `while`, `unsafe`, foreign calls.
- Pass: lowered output compiles with `cc -std=c99 -Wall -Wextra -pedantic` without warnings, and the eight `cat` checks from `spike-cat.md` §8 pass.
- Also measured: lines of C per line of SafeC, and whether every lowering rule in spec Q32 is used.

### E2. Meta-programming through the interpreter
- Input: the `@foreach` example from spec §3.5; a `when` on a compile-time constant; a `quote` with nested `$` splices; an error raised by `error("msg")` with the call path.
- Pass: the generated C for `foreach([1,2,3], ...)` matches a hand-written loop; `error` stops compilation with the call path; a type error inside spliced code is reported at both the quote and the call site (AC-18.4).
- Measured: interpreter steps for a 1000-element `foreach` at compile time.

### E3 and E4. Borrow checking and laws on one engine
- Input: the Stage 1 test cases in `tests/stage1/` (ten cases, including branches), re-run through the new engine; plus three laws: a `sorted` law tested over lists, `cancel` idempotence from Bend (`bend2.md`, Orders example), and a `non-negative` contract on a function.
- Pass: all ten Stage 1 cases give the same results as `src/borrowck.c`; the failing law produces a report with the same structure as E001 (named obligation, the path, the counterexample); the `cancel` law fails on the deliberately broken variant from the Bend guide.
- Measured: whether the borrow rules needed any special-case code in the engine, which is the test of the claim.

## 5. Milestones

| M | Content | Exit |
|---|---|---|
| M1 | Lexer and parser ported from the spike; AST dump | parses `cat.sc` and all Stage 1 cases |
| M2 | Type checker subset | rejects a wrong `cat.sc` type; accepts the right one |
| M3 | C99 lowering | E1 passes |
| M4 | Interpreter VM and `comptime fn`, `quote`, `$`, `when`, `error` | E2 passes |
| M5 | Obligation engine with borrow rules and laws | E3 and E4 pass |
| M6 | Report: four findings, design changes, what to keep | written up as `prototype-results.md` |

M1 to M3 are E1. M4 is E2. M5 is E3 and E4. The order matters: E1 should not wait for the interpreter.

## 6. Decisions needed before coding

1. **VM design.** Tree-walking interpreter over the AST, or a small bytecode. Recommendation: tree-walking. It is the smallest thing that runs `comptime fn` code, and the bytecode can come later if E2 needs speed.
2. **Value model of the VM.** Recommendation: a tagged union of `i64`, `u64`, `bool`, `str` (pointer and length), `token`, and `type`. Floats are out of scope for the prototype.
3. **Termination of compile-time code (F2).** Recommendation: a fuel counter in the VM, with a diagnostic when it runs out. Structural checks come later.
4. **Obligation form.** Recommendation: obligations are (program point, predicate over a small fact language, source span, origin). The fact language is limited to: owner live, borrow live, key-in-range, and user predicates over a finite domain.
5. **Scope of laws in the prototype.** Recommendation: laws are tested over a finite set of generated inputs (exhaustive for small domains, sampled otherwise), reported as tested, never as proved. This matches FR-22.7.
6. **Language of the prototype.** C, as requested. Recommendation: C11 for the prototype (the host compiler accepts it), output checked against C99.
7. **Where the spike's parser comes from.** Recommendation: rewrite it in C by hand, with the Python spike as the reference. Keep the grammar in Annex C as the contract, and test the two parsers against each other on `cat.sc`.

## 7. What the prototype will not do

- Real proofs, a kernel, or `--verdict`.
- Parallel calls, GPU dispatch, effects beyond foreign calls.
- Dependent types, quantities, monads.
- Error codes beyond E001 to E003 and the new law-failure form; the code scheme stays deferred.
- Diagnostics in the §15 format beyond what the four experiments need.

## 8. Risks

- **The engine may need special cases for borrows.** That would falsify the claim that ideas 3 and 4 are one mechanism. E3 is designed to surface this.
- **Interpreter scope creep.** The VM must run only what `comptime fn` code uses. Keep the value model small (decision 2).
- **Spec gaps found by the spike.** The six gaps in `spike-cat.md` §10 and Q32 are expected to appear again. Each one is recorded, not silently fixed.

## 9. Output

A `prototype-results.md` with, for each experiment: what passed, what failed, lines of code, and the design changes it forces on the spec. The spec is updated only after the results are in.
