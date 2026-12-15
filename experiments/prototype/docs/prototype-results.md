# Prototype results

Status: results of the C prototype in `prototype/`, plan in `prototype-plan.md`, date 2026-12-01. This is a research prototype. Nothing here changes `spec/language.md` or `requirements.md`; spec changes follow only after review.

## 1. Summary

| Milestone | Content | Tests | Result |
|---|---|---|---|
| M1 | lexer and parser (port of the spike) | 16 | pass |
| M2 | type checker subset | 35 | pass |
| M3 | C99 lowering; E1 | 18 | pass |
| M4 | interpreter VM, `comptime fn`, `quote`, `$`, `when`, `error`, `include`; E2 | 14 | pass |
| M5 | one obligation engine; E3 (borrow checking) and E4 (laws) | 10 + 6 + 2 | pass |
| M6 | this document | | |

`make -C prototype test` passes all 101 checks. The prototype is about 8,000 lines of C in `prototype/src/`, with the obligation engine and its three predicate kinds in about 1,800 lines.

## 2. Experiment results

### E1. C lowerability: pass

- `examples/cat.sc` lowers to 271 lines of C99 from 142 lines of SafeC.
- The generated C compiles with `cc -std=c99 -Wall -Wextra -pedantic -Werror` with no diagnostics.
- The eight `cat` checks from `spike-cat.md` section 8 pass against `/bin/cat`: stdin, `-`, one small file, a 100 KB multi-chunk file, two files in order, an empty file, a missing file (stderr names it, exit 1), and a 10-byte file.

Gaps found (see section 4): signed `i32`/`i64` overflow is C undefined behaviour, but the spec says it wraps; division by zero and `MIN / -1` are not guarded.

### E2. Meta-programming through the interpreter: pass

- The `foreach` example from spec section 3.5 expands to C that prints `1 2 3`, the same bytes as a hand-written loop.
- `when` on a compile-time constant: the taken branch is checked; a type error in the untaken branch does not stop the build.
- `error("msg")` stops compilation with the message, the location, and the call path through both functions.
- A `stmt` quote used where an `expr` is required is an error at the quote; a type error in spliced code names both the quote and the call site (AC-18.4).
- Fuel: an infinite compile-time loop is stopped with a diagnostic naming the function, in under a second.
- Steps: a 1000-iteration compile-time loop takes 12,012 interpreter steps. Default budget is 1,000,000 steps.
- `include`: relative and computed paths, `-I`, and a cycle, which is reported with its chain.

### E3. Borrow checking through the engine: pass

The ten Stage 1 cases in `tests/stage1` were translated to the prototype's language and run through the obligation engine. Each verdict matched `src/borrowck.c`:

| case | expected | borrowck | engine |
|---|---|---|---|
| err_branch_path | E001 | E001 | E001 |
| err_double_free | E002 | E002 | E002 |
| err_free_while_borrowed | E001 | E001,E002 | E001,E002 |
| err_mut_while_shared | E001 | E001 | E001 |
| err_shared_write | E003 | E003 | E003 |
| err_use_after_free | E002 | E002 | E002 |
| err_write_while_shared | E001 | E001 | E001 |
| ok_branch_free | ok | ok | ok |
| ok_reborrow_after_last_use | ok | ok | ok |
| ok_two_shared | ok | ok | ok |

Comparison rule (tests/m5/stage1/run.sh): a case passes only if borrowck's error-code set equals the engine's exactly, and the translated `expect` header equals both. The original `tests/stage1` header for `err_free_while_borrowed` says E001, but borrowck reports E001,E002 (the later use is also an error); the original header is incomplete. The translated copy records E001,E002, and the script prints a note for the original header. Rule tightened after the review: an earlier version accepted membership rather than equality.

### E4. Laws through the same engine: pass

Six cases, each a correct and a deliberately broken program:
- `sorted`: the broken list fails with the law name, the counterexample, and the span.
- `cancel_idempotent` (from `bend2.md`): the correct `cancel` passes; the variant where `Cancelled{n}` returns `Pending{n}` fails with a counterexample.
- `non_negative`: a contract over a sampled domain is violated by one input.

Laws are reported as TESTED, never PROVED, with the domain size tested. This is the form FR-22.7 requires.

## 3. The main claim: one mechanism

The claim under test was that borrow checking is an instance of a general obligation engine, not a separate pass.

What the code shows:
- `oblig.c` (127 lines) has no dispatch on predicate kind and no borrow terms. It runs obligations and calls each kind's discharge procedure.
- All borrow semantics are in `borrow_oblig.c` (666 lines): it generates NO_CONFLICT, OWNER_LIVE and SHARED_WRITE obligations and supplies their discharge procedures.
- Laws are in `laws.c` (895 lines) and reach the engine through the same interface.
- The report shape for a failed borrow obligation and a failed law is the same: named obligation, span, origin, and a counterexample or conflicting borrow.

Conclusion: for these cases the claim holds. The engine needed no special case for borrows. The result is weaker than it looks in one respect: the borrow rules and the laws share the interface, but they do not share a fact language. The borrow predicates are fixed kinds, and a user law is a bounded function over a domain. A proof obligation over unbounded domains, as in Bend, would need a different discharge procedure, and this prototype has none.

## 4. Gaps and decisions for the spec

These are recorded, not fixed in the spec, as the plan asks.

1. **Overflow.** C signed overflow is undefined. The spec (Q19) says integer arithmetic wraps. The prototype lowers signed arithmetic directly, so it does not wrap. Decision needed: lower to unsigned arithmetic with a conversion, or require `-fwrapv`. The spec should state which.
2. **Division.** Division by zero and `MIN / -1` are not guarded (spec candidate G2 still open).
3. **Law syntax.** The spec has no syntax for laws (FR-22.3 is a requirement, not a form). The prototype uses `law NAME over T { expr }`, which is a guess and should be labelled as such in the spec if adopted.
4. **Spec 3.5 example.** The `foreach` example writes `list[i]`, which has no meaning without `$` hygiene. It needs `$list[i]` or the spec must say how a token's elements are accessed. The example also calls `print`, which is not a builtin.
5. **Hygiene.** The prototype does not rename identifiers in quotes (FR-18.4). A block parameter can clash with a call-site name.
6. **Untaken `when` branch.** The spec says the branch is kept; the prototype parses it and discards it. Decide whether it must be kept (for example, for later `when` evaluation).
7. **Type and ident categories.** A `type` token cannot be produced by any quote, because quotes have no type syntax. Splices are not accepted in type or declaration-name positions.
8. **List literal.** The untyped `[1, 2, 3]` form used in the spec example is not in Annex C.
9. **Errors.** Only the first error stops the compile-time phase (FR-21.1 is not met there). The type checker reports all of its errors.
10. **Compile-time function bodies** are not statically checked; errors appear only on paths the interpreter runs.
11. **Integers.** The VM uses 64-bit integers for all signed types; narrow casts truncate.
12. **Include cycles** are detected lexically; symlinks are not resolved.

## 5. What this says about the four ideas

1. **C lowerability.** Holds for cat.sc. It does not yet hold in general: lowering emits raw C operators, so programs that overflow or divide by zero are undefined in the output (section 7). Gap 1 is still open. The lowering is 271 lines for 142 lines of SafeC; the spike rules are enough.
2. **Meta-programming through an interpreter.** Holds for the cases tested. The fuel and error paths work. The hygiene gap (5) is the largest open item.
3. **Borrow checking.** Holds as one instance of the engine for the Stage 1 subset, with no special case in the engine.
4. **Bend-like rules and proofs.** Holds only as tested laws over bounded domains. The engine has no proof procedure; proofs are not part of this prototype.

Ideas 3 and 4 share one engine and one report format. What they do not share yet is a proof procedure that works on unbounded domains, which is the part of Bend's approach the prototype does not test.

## 6. Next steps

- Independent review of the prototype (planned with Opus; see the review note below).
- Decide gaps 1 to 4 before any spec change.
- Only then revise `spec/language.md`.

## 7. Review

Full Opus review: `reviews/2612011501.txt` (exec reviewer, Opus). No source was edited by the review. ASan, UBSan, -Wconversion and -Wshadow were clean on the test suite; the review found 4 blocking and 11 significant issues.

Verdict per idea:
1. **C lowerability: NO.** Only cat.sc is shown. Output always includes POSIX headers, and the report_c body is generated by the compiler. Programs that pass the type checker can lower to undefined behaviour (signed overflow, division, INT_MIN literal, str ==), to wrong wrap semantics for u8/u16, or to C that does not compile.
2. **Meta-programming through an interpreter: YES, limited.** comptime fn, quote/$, when, error with call path, fuel and include work and are deterministic under sanitizers. Compile-time integer and string semantics differ from runtime, and there is no hygiene.
3. **Borrow checking: NO, as evidence that the compiler enforces it.** It reproduces borrowck on 10 straight-line cases, but it runs only in --check-obligations mode, on unchecked ASTs. The normal compile emits C with a heap-use-after-free for a program the engine rejects.
4. **Laws on one engine: YES for one engine and one report format; NO for laws being checked.** The law evaluator uses different integer semantics from the program, so a TESTED verdict can be false for the compiled code (the committed non_negative_ok test is such a case).

Blocking findings:
- main.c: the compile path never runs the obligation engine; borrow errors do not stop C emission.
- lower.c: raw C operators (signed overflow, division by zero, INT_MIN/-1), and narrow unsigned types do not wrap.
- laws.c: 64-bit law arithmetic, `as` is the identity, octal literals read differently, `&x` read as `-x`, half of the u64 domain never generated.
- lower.c: output is not strictly conforming C99 (POSIX headers; report_c generated by the lowerer for cat only).

Earlier results are corrected by this review: the E4 non_negative case is an enumerated domain, not sampled; the E3 claim holds only for --check-obligations mode; the E2 step count is checked only as > 1000.

<!-- review: complete; see reviews/2612011501.txt -->

## 8. FFI rework (spec/language.md section 13.3, Q33)

Applied to `examples/cat.sc` and the prototype:
- `report_c` and its C shim are removed. `report` writes the error text with `write` to fd 2 from constant byte arrays, and `cstr_len` measures the name. The reason text (errno) is not printed: the language does not yet expose errno.
- The prototype emits a C prototype for every foreign function, from its SafeC signature. The hand-written libc table that cast `write` and `open` arguments is removed. A foreign argument is cast only when its C type differs from the parameter's C type.
- The output includes only the C99 headers the body uses (`stdint.h`, `stdbool.h`, `stdio.h`, `stdlib.h`, `string.h`, `errno.h`), chosen by scanning the generated text. No POSIX header is included.

Known gaps from this rework:
- Variadic foreign declarations are now supported (see section 10). `open` is declared with `...` in `cat.sc`.
- The prototype emits a prototype for every foreign name, including C99 standard names such as `printf`. Q33 says a C99 standard name takes its standard header and gets no prototype; the rework dropped the list that would enforce this. A standard name with a prototype can conflict with its header.
- The spike's Python tool predates array literals; the M1 cross-check against it is now a documented skip.
- Missing-file messages print the name without the errno reason.

Status: `make -C prototype test` passes M1 to M5 and E3/E4. The generated `cat` builds with `-Werror -pedantic` and matches `/bin/cat` on stdin and on a missing file's exit status.

## 9. Borrow checker: review response (reviews/2612011501.txt)

Findings from the review and what was done:

1. **The compiler emitted C for programs its own borrow checker rejects (fixed).** `--emit-c` never ran the obligation engine. The gate is now in place: the default build runs the obligation check on the expanded AST before lowering and writes no C if it fails or refuses. `tests/gate` checks a use-after-free program (rejected with E002, no C written) and `cat.sc` (refused: "while is not in the M5 borrow subset").
2. **Lowering tests must opt out explicitly (done).** M3 and M4 lower with `--skip-borrow`, a flag documented as lowering-only. The default build never uses it. This means the lowering checks show what the lowering does, not that the program is safe to build.
3. **Stage 1 comparison counted crashes as verdicts (fixed).** Only exit 0, 1 and 2 are verdicts; any other status is `crash:N` and cannot match.
4. **"oblig.c has no borrow terms" was too strong (corrected here).** The `.c` file has no borrow logic, but `oblig.h` enumerates the borrow predicate kinds and their payloads. Adding a predicate kind means editing the engine header. The accurate claim: the discharge logic is in borrow_oblig.c and the engine knows kinds only through its interface, not through special-case code.
5. **E3 and "holds" were true only in the separate mode (corrected here).** The engine runs on unchecked ASTs in `--check-obligations`, and before this change the compile path never used it. The Stage 1 agreement (10 of 10) is real, for straight-line code and `if`.
6. **The borrow subset refuses loops and `match` (open).** `cat.sc` contains `while`, so the default build refuses it. Supporting it needs liveness across loop back edges: a borrow used in one iteration is live into the next. This is the next borrow-checker task and is larger than a fix to the current gate.
7. **Laws are checked on code the compiler never type-checked or expanded (open).** The `--check-obligations` mode runs on the raw AST. Laws should run on the same expanded, checked AST as the build. Not changed here.

Status after this response: `make -C prototype test` passes (M1 15, M2 35, M3 18, M4 14, E3 10, E4 6, M5 ranges 2, gate 6). The central claim of the prototype is therefore narrower than section 3 said: the engine and the discharge procedures exist and are gated, but the borrow checker does not yet cover loops, and it does not check `cat.sc`.

## 10. Variadic foreign declarations (spec 13.3)

Added to the parser, checker and lowering:
- The lexer reads `...` as one token. A parameter list may end with `...`; it must follow at least one fixed parameter, and nothing may follow it. A `...` in a declaration with a body is an error.
- A variadic foreign function takes at least its fixed arguments. Extra arguments must be integer, bool, float, or pointer values (the C default-promotion types); other types are errors.
- Lowering emits `, ...` in the prototype. Extra arguments are passed without a cast.

Tests: `tests/variadic` (7 checks). Two valid programs are linked against a C harness (`rt.c`, which defines a variadic `sum_ints`) and must return the expected values; five invalid programs must be rejected with the expected message. `make -C prototype test` passes all suites.

## 11. C99 standard names (spec 13.3, Q33)

- The prototype keeps a table of C99 standard functions with their headers (`c99_std` in `lower.c`). A foreign declaration whose name is in the table gets no prototype; its header is included.
- Header selection now comes from that table, not from scanning the output for names. Each header is included once, and only when the program calls a function it declares.
- A standard function's first pointer argument is cast to the header's own parameter type (for example `const char *` for `printf`), taken from the table, not from the SafeC name.
- Names outside the table (`read`, `write`, `open`, `close`) keep their SafeC prototypes; no header is added for them.

Tests: `tests/stdname` (4 checks): `printf` gets no prototype and includes `stdio.h`; `read` keeps its prototype; the output compiles as C99 with `-Werror`.

Limit: the table covers the common C99 functions listed in it, not the whole standard library. A standard name outside the table still gets a prototype.

## 12. Print macro (Q48)

Added `print(x: token)`, a compile-time function returning a statement. The prototype previously evaluated every argument, so a run-time name was rejected; a `token` parameter now receives the argument's syntax, unevaluated, and splices it as the name. Covered by `tests/m4/ok_print.sc` and `examples/print.sc` (output 42, 7, 84). The full suite passes.

## 13. Print by type (numbers and strings)

`examples/print-types.sc` prints a number through one macro and a string through another; output `42` and `hello`. The call site picks the macro by the kind of argument. Covered by `tests/m4` (`ok_print_types.sc`) in the full suite.

Gap: the spec says a `str` converts to a C `char *` by an explicit conversion (spec, section on strings), but the conversion is not defined, and the prototype has no builtin for it. The example prints a NUL-terminated byte array instead. Recorded for a later spec decision.

## 14. grammar.md conformance (2026-12-05)

The parser was brought up to `spec/grammar.md` in stages G1–G7 (`docs/grammar-conformance-plan.md`). All five `spec/examples/*.sc` parse (`check-examples.sh`: 5/5). Syntax errors carry the E1xx codes of language.md §15.2. Every construct the back end does not model parses to its own AST kind and is rejected by `--check` with `error[E499]: not supported by the prototype: <construct>`, so it never reaches the VM or lowering. Newly modelled along the way: `&T`/`^T`/`^[]T` type sugar, all eleven assignment operators, unlabelled `break`/`continue`, function-body tail values, and the `as`/prefix precedence of Q134. `tests/grammar` holds the parser goldens. Sections 1–13 above describe the pre-grammar.md prototype; their syntax survives only where grammar.md still accepts it (retired forms are listed under G9 in the plan).
