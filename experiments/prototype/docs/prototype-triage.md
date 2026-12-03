# Triage of the third Opus review (reviews/opus-review-3.md)

Date: 2026-12-01. Purpose: sort each finding by what it means for the spike. The spike tests four ideas (prototype-plan.md section 1); it is not the product. Buckets:

- **Impossible as specified:** the spec asks for something C99 cannot do or contradicts itself. Address by changing the spec.
- **Unspecified:** the spec is silent. Spec the behaviour (text in spec/language.md or a question to the user).
- **Fixable:** the spec is clear and the prototype is wrong. Fix it now if it affects an idea under test; otherwise record it for later.
- **Blocker:** nothing in the spike can proceed until it is decided. None found after triage.

Two findings were spot-checked before triage (`/tmp/triage`): the use-after-move is accepted by the checker, and `2147483647 + argc` lowers to signed arithmetic that UBSan reports. Other findings are taken from the review and were not re-run.

## 1. Findings

| ID | Finding | Bucket | Action |
|---|---|---|---|
| B1 | Moves not tracked: `eat(b)` then `b.v` accepted; alias copy of an owner | Fixable (spec §10.2 is clear) | Fix now: add a move event. Required, since idea 3 is about the checker. |
| B2a | Signed overflow UB in lowered arithmetic | Fixable (Q19 says wrap) | Fix now: lower signed arithmetic through unsigned helpers. Required for idea 1. |
| B2b | Division by zero, `MIN / -1` | Spec was TBD; user decided (rejected when provable, otherwise trap) | Spec written now (§7.1, §14.2, Q34). Fix now: emit guarded division. |
| B2c | Shift counts | Unspecified (§7.1 lists `<<` `>>` with no count rule) | Spec it: count must be below the operand width; out-of-range is a trap. Implement later (parser lacks the operators). |
| B2d | u16 multiply promotes to `int` | Fixable | Fix with B2a (same helper). |
| B3 | Law evaluation uses 64-bit wrap, not declared widths; law bodies not type-checked | Fixable (user decided law arithmetic uses declared widths) | Fix now: evaluate with declared widths; type-check law bodies. Required for idea 4. |
| S3a | Law domain `u64` stops at LLONG_MAX | Fixable | Fix with B3. |
| m3 / §7.3 | Pointer arithmetic in safe code; out-of-range pointer is UB in C | Impossible as previously specified (§7.3 said allowed) | Spec changed (§7.3): requires `unsafe`, as decided. Implementation fix now: reject outside `unsafe`. |
| S4a | `null` passed to a foreign `ptr` parameter fails to lower | Fixable (§4.2 says null has type ptr(T)) | Fix now. |
| S4b | `str == str` fails in C | Unspecified (§4.4 gives no comparison rule) | Question to user (see section 3). |
| S4c | `INT64_MIN` match pattern gives an unsigned-constant error | Fixable | Fix now: emit a valid minimum constant. |
| S4d | Zero-length arrays: spec allows `[0]T`; C99 forbids zero-size arrays | Impossible as specified (strict C99) | Spec changed (question 2 below): lower to a zero-element-free representation, or reject. Decision needed. |
| S4e | Recursive by-value struct: "incomplete type" | Fixable (should be a checker error) | Fix now: reject by-value recursion in the checker. |
| S4f | String escapes copied verbatim; unknown escape reaches C | Fixable (§5 lists the escapes) | Fix now: decode escapes; reject unknown ones. |
| S4g | Constants lowered as `#define` | Fixable (spec §6.4 says a constant; `#define` has no type) | Record: lower to `static const` where the C is valid; keep `#define` only for array lengths. |
| S5 | E3 compares the checker with its port; no move, loop, or untyped cases | Fixable (test design) | Fix with B1: add oracle cases derived from spec §10, not from borrowck.c. |
| S6 | Float-to-integer conversion UB | Spec was missing; user decided (trap) | Spec written now (§4.8, Q34). Fix now. |
| S7a | `vm.c` negation of LLONG_MIN, `laws.c` same | Fixable | Fix now (both are compiler crashes or UB in our own tools). |
| S7b | Parser has no recursion limit | Fixable | Fix now: depth limit with a diagnostic. |
| S1 | Allocate-use-free in a loop rejected; reassignment after free rejected | Fixable (§10.2 says reassignment restores the owner) | Fix now with B1: clear the freed bit on `EV_OWN` and on reassignment. |
| S2 | Octal parse of `[010]u8` blocks the build | Unspecified (§5 writes octal as `0o17`; a leading zero is not described) | Spec it (question 4); fix now to parse the spec's form. |
| S3b | Q33: C99 names outside the table get conflicting prototypes | Fixable (Q33 is specified) | Record for later, unless it breaks cat. Complete the table. |
| S3c | Only argument 0 is cast; `strcmp` fails `-Werror` | Fixable (§13.3 says cast on type difference) | Record; fix with the table. |
| S3d | `<stdio.h>` included twice | Fixable | Fix now (trivial). |
| m1 | `a[lo..=UINT64_MAX]` wraps to an empty slice | Fixable | Fix now (one-line check). |
| m2 | Shift and bitwise operators not implemented | Unimplemented, not unspecified | Record: out of spike scope; say so in results. |
| m4 | Compiler prints a line on every successful build | Fixable | Fix now (silence unless `--stats`). |
| m5 | Leak on error path; dead `has_report` field | Fixable | Fix now (trivial). |
| m6 | Negative array length from `(int)strtoll` | Fixable | Fix with B2c/S2 (parse as in spec, check range). |
| m7 | Latent pointer across `discharge`; `setjmp` with modified local | Fixable (latent) | Record; fix if the code is touched. |
| m8 | `--skip-borrow` missing from usage; suites bypass the gate | Fixable (test design) | Fix now: suites use the default build. Needed for honest test results. |
| m9 | Variadic extras: class checked, not the callee's C type | Unspecified (§13.3 says the signature is trusted) | Spec it (question 3). |
| m10 | No suite runs generated C under sanitizers | Fixable (test design) | Fix now: add a sanitizer run to the E1 suite. |
| m11 | Results document drift | Fixable | Fix now with the results update. |
| Octal | leading-zero literal parsed as octal in VM | Unspecified | Question 4 with S2. |

## 2. Blockers

None. Every finding is one of the other buckets. The two spec changes that would otherwise block (pointer arithmetic, division) have been decided and written down.

## 3. Questions for the user (unspecified items)

1. **String equality.** `str == str`: compare contents (like Zig's `std.mem.eql`, which is a function, not an operator), or no `==` on `str` at all? Recommendation: no `==` on `str` in the spike; add a library function later.
2. **Zero-length arrays.** Strict C99 has no zero-size array. Options: (a) reject `[0]T` in C output; (b) lower `[0]T` to a struct with a length field and no storage, and reject indexing; (c) allow `[0]T` only as a type, not as a variable. Recommendation: (b).
3. **Variadic extras.** The caller's extra argument has its own C type; the callee must read the type the caller passed. Options: (a) the checker requires each extra argument to be `int` or `double` after C default promotions; (b) keep the current class check and document that the callee decides. Recommendation: (a).
4. **Leading zeros.** `010` as decimal 10, octal 8, or an error? Recommendation: decimal, since §5 writes octal as `0o17`, so a leading `0` should not change the base.
5. **Shift counts.** Confirm: count must be less than the operand width; otherwise trap. Recommendation: yes, matching Q34.

## 4. Order of work

1. Spec, now: §7.3, §7.1, §4.8, §14.2 (done in this step); answer questions 1 to 5, then write the rest.
2. Fix now, in the spike, the items marked "Fix now" that affect the four ideas: B1, S1, S5 (oracle cases), B2a, B2b, B2d, B3, S3a, S4a, S4c, S4e, S4f, S6, S7a, S7b, m1, m4, m5, m8, m10, m11.
3. Record for later: B2c implementation, S3b and S3c (table), S4g, m2, m3 implementation, m7, and the rest of the Q33 list.
4. After the fixes: rerun the four-idea suites and the Opus review, and only then update `prototype-results.md`.

## 5. Status after the fix round

Decisions taken: the five questions in section 3 were accepted as recommended, recorded as Q35 in spec/language.md (string equality, zero-length arrays, variadic extras, leading-zero literals, shift counts). Pointer arithmetic (Q34, §7.3), division (§7.1) and float-to-integer (§4.8) were written in the spec earlier.

Fixed and verified by hand: B1 (use after move rejected with E002; reassignment restores), B2a (signed overflow wraps; UBSan clean), B2b (runtime division trap; literal and named-constant zero rejected at compile time; a `var` divisor is not treated as zero), S4a, S4c, S4e, S4f, S6, S7a, S7b, and the Q35 items. B3 (law widths) and the sanitizer suites are covered by new tests in the suite.

Not fixed, recorded: B2c shift implementation (no shift operators in the parser yet); S3b and S3c (header table and argument casts for C99 standard names); S4g (constants lowered as #define); m2 (bitwise and shift operators); m7 (latent pointer across discharge).

Blockers: none. The remaining work is recorded above and is not on the path of the four ideas.

## 6. Status after the review-4 fix round

Review 4 (reviews/opus-review-4.md) found that some section-5 claims were wrong. Corrected here:
- S6 (float-to-integer) was not fixed in round 1; it is fixed in round 2 (checked conversion, traps; tested with -fsanitize=float-cast-overflow).
- B1 (moves): fixed for plain names in round 1; round 2 covers moves out of struct fields (R4-01) and untyped borrows (R4-02).
- S1 (reassignment of a borrow variable): round 2 (R4-13).
- R4-07 (uninitialised Sym.init, a valid loop division rejected) was a bug introduced by round 1; fixed and verified.
- R4-08 (--check-obligations exit status hid type errors) fixed and verified.
- R4-12 (compile-time arithmetic does not wrap) fixed in round 2 to match run time.

Recorded, not fixed (not on the path of the four ideas): R4-15 (implementation-defined C conversions in the wrap helper), the header text scan and S3b/S3c, S4g constant emission. Blockers: none.
