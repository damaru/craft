# SafeC C prototype: review 4 (Opus)

Date: 2026-12-01. Scope: `prototype/src`, `prototype/tests`, `prototype-triage.md`, and `spec/language.md` (§3.2, §4.1, §4.3, §4.4, §4.8, §5, §7.1, §7.3, §10.2, §10.3, §13.3, §14.2, Annex A Q19/Q33/Q34/Q35, Annex B).
The tree is not a git repository, so all of it was reviewed. No file under the repository was edited. Probe programs are in `/tmp/r4/{mv,ar,dv,lw,s5}`.

Builds:
- `prototype/build/safec`: the Makefile build. It is up to date: the binary is 16:52:53 and the newest source (check.c) is 16:52:53. `make test` passes all 22 suites.
- `/tmp/r4/safec_san`: `cc -std=c11 -O1 -g -fsanitize=address,undefined src/*.c`. Every suite and every probe was also run through this build.
- Generated C was built with `cc -std=c99 -Wall -Wextra -pedantic [-Werror] -fsanitize=undefined -fno-sanitize-recover=undefined`, plus ASan for the memory probes. Where stated, `-fsanitize=float-cast-overflow` was added; GCC does not include it in `-fsanitize=undefined`.

Classification: **FIXABLE** (the spec is clear and the prototype is wrong), **IMPOSSIBLE** (C99 cannot do what the spec asks), **UNSPECIFIED** (the spec is silent), **BLOCKER** (one of the four ideas cannot proceed).

## 1. Results of the six requested checks

### 1.1 Moves (spec §10.2)

| Position | Probe (`/tmp/r4/mv`) | Result |
|---|---|---|
| argument to `own` param, then read / pass again / borrow | `eat(b); b.v` · `eat(b); eat(b)` · `eat(b); look(&b)` | E002 "moved at line N" ✔ |
| assignment | `c = b; b.v = 1` | E002 ✔ |
| initialisation, typed and untyped | `const c: own(Cell) = b;` / `const c = b;` then use `b` | E002 ✔ |
| return | `const c = give(b); b.v` · `eat(b); return b;` · return of a moved param | E002 ✔ |
| in `if`, `match`, `while` | move inside a branch or body, then use | E002 ✔ |
| move while borrowed | `r = &b; eat(b); r.v` | E001 ✔ |
| **struct field, into** | `s.c = b; b.v = 1` | cannot be tested: `free(s.c)` is rejected ("free takes one owner name"), so no program that stores an owner in a field can also free it. |
| **struct field, out of** | `eat(s.c); s.c.v = 1` | **accepted → ASan heap-use-after-free** (R4-01) |
| **struct field, out of, twice** | `eat(s.c); eat(s.c)` | **accepted → ASan double free** (R4-01) |
| reassignment after move | `var b; eat(b); b = alloc_own(Cell); b.v = 3; free(b)` · `const c = b; b = alloc…` · move and reassign in a loop | accepted, and runs clean under ASan ✔ |
| reassignment of a moved `const` | `const b …; eat(b); b = …` | type error "cannot assign to const binding" ✔ |

A use after a move of a plain name is now rejected in every position. A move out of a struct field is not tracked (R4-01). The untyped-borrow case from review 3 B1 is still unsound (R4-02).

### 1.2 Lowered integer arithmetic (Q19, §4.1)

Probes `/tmp/r4/ar`: i8, i16, i32, i64, u8, u16, u32 and u64, covering `+ - *`, unary `-`, `+=`, `-=`, minimum literals (`-2147483648`, `-9223372036854775808`), u16 multiplication (int promotion), `u8`/`u16` compare after wrap, `0 - 1` on unsigned, and narrowing `as`. The operands come from `argc`, so nothing is constant-folded.

**No UBSan report, and every value is the wrapped one.** B2a and B2d from review 3 are closed. The lowering is `(int32_t)((uint32_t)a op (uint32_t)b)`. The conversion back to the signed type is implementation-defined (C99 6.3.1.3p3), not undefined (R4-15).

Float to integer is **not** fixed (R4-03). `-fsanitize=float-cast-overflow` reports `1e+30`, `-nan` and `-1 → unsigned` as outside the range, and each program exits 0 instead of trapping.

### 1.3 Division (§7.1, Q34)

| Case | Result |
|---|---|
| literal `argc / 0`, `argc % 0`, `argc / (1 - 1)` | compile error ✔ |
| named const `const Z: i32 = 0; argc / Z`; local `const z = 0`; top-level `const Q = 1 / 0`; index `a[1 / 0]` | compile error ✔ |
| named const `const Z: i32 = A - 5; argc % Z` | **accepted**, run-time trap (R4-05) |
| `var z: i32 = 0; argc / z` | accepted, run-time trap "division by zero" (by design: a `var` is not provable) |
| run-time zero, i32/u8/u64, `/` and `%` | trap, exit 2 ✔ |
| run-time `MIN / -1`, `MIN % -1`, for i8, i16, i32 and i64 | trap, exit 2 ✔ |
| **constant** `(-2147483647 - 1) / -1`, `const M = -2147483648; const N = -1; M / N`, i64 constant, top-level `const Q: i32 = M / -1;` | **accepted**, run-time trap (R4-04). §7.1 says provable cases are rejected. |
| `x /= 0` | syntax error: `/=`, `*=`, `%=` are not parsed (R4-14) |
| f64 `1.0 / 0.0` at run time | raw `/` in C (R4-16) |

No UBSan report in any division case.

### 1.4 Laws (§4.1, Q19, Q35)

- **32-bit wrap: yes.** `x + 1 > x over i32` fails at 2147483647. The same law fails at 127 for i8 and at INT64_MAX for i64. `x * x >= 0` fails at -443304856, and C gives `(int32_t)((uint32_t)x*x) = -1097700800` for that value, which agrees. Functions called from a law also use the declared width (`dbl(x: u8)` fails at 128, `x * 3` over i16 wraps).
- **u64 above 2^63: yes.** `x < 2^63+1 || x > 18446744073709551000` fails at 12066566973126068793, `x >= 0` holds, and `x + 1 > x` fails at UINT64_MAX.
- `as` converts (`(x as u8) as i32 == x` fails at -1). `010 == 10` holds. `&x`, `^x`, `*x` and mixed widths are type errors. `/0` and `MIN / -1` inside a law give "could not be evaluated: … traps".
- Defects: R4-08 (the law is still evaluated after a type error, and `--check-obligations` exits 0 on a type error), R4-07 (an uninitialised pointer is read when a law divides by `x`), R4-17 (16-bit domains are sampled, not enumerated).

### 1.5 Zero-length arrays, `str ==`, leading zero, pointer arithmetic, `null`, escapes

| Item | Result |
|---|---|
| `[0]u8` declaration, assignment, `.len`, struct field, parameter, `[3-3]u8` | compiles with `-Werror -pedantic` and runs clean ✔ |
| `z[0]`, `z[i]` | rejected "index into a zero-length array" ✔ |
| `z[0..0]`, `raw_ptr(z)` | **accepted, the C does not compile** (R4-09) |
| `[3 - 4]u8` | **accepted as length 2^64-1, the C does not compile** (R4-10) |
| `str == str`, `!=`, `<` | rejected "does not apply to str" ✔ (Q35) |
| `010`, `0010`, `09`, `[010]u8`, pattern `010`, `const K = 010` | decimal ✔ (Q35, §5) |
| `0o17` | **syntax error** (R4-11). §5 defines this as the octal form. |
| `p + 1`, `p - 1`, `raw_ptr(a) + 100000` outside `unsafe` | rejected ✔ |
| `var q: ptr i32 = p; q += 1;` outside `unsafe` | **accepted**, lowered to `q += 1` (R4-06) |
| `null` to a foreign `ptr` param (`two(null, null)`, `fflush(null)`) | lowers to `NULL`, compiles, runs ✔ |
| escapes `\n \t \r \0 \\ \" \xHH` | decoded to byte escapes ✔. `"\x414243"` gives `A4243`; `??/` is written as `\077\077/`. |
| `\q`, `\a`, `\u0041`, `\101`, `\x4` | rejected ✔ |

### 1.6 Are E3 and E4 independent oracles?

- **E3 (`tests/m5/stage1/run.sh`): no. It compares the engine with the prototype's own ancestor.** The suite is unchanged since review 3. It builds `src/borrowck.c`, of which `borrow_oblig.c` is a port (borrow_oblig.c header: "Limits as in borrowck.c"). A case passes only if the engine equals borrowck *and* the expect header equals the engine. One header (`err_free_while_borrowed`) was edited to match borrowck's output. The 10 cases still contain no move, loop, field or untyped declaration. Spec-derived move cases now exist in a separate suite (`tests/moves`, 6 cases written by hand from §10.2). That suite is an independent oracle, but it is not part of E3, and it has no untyped-borrow or field case, so R4-01 and R4-02 pass unnoticed. E3 also runs through `--check-obligations`, which exits 0 on a type error (R4-08).
- **E4 (`tests/m5/laws`, `tests/laws`): verdicts written by hand, partly independent.** The expected verdicts and the `tests/laws` counterexamples were derived by hand from the wrap rule. They are not produced by the prototype, so they are independent of it. `tests/m5/laws` does not check the counterexample value. No suite checks a law verdict against the *compiled* C, which was the review-3 failure mode. My one cross-check (square) agrees.

## 2. Findings

| ID | File:line | One-line reproducer | Class | Blocker? |
|---|---|---|---|---|
| R4-01 | borrow_oblig.c:213-216, 249-258 (`move_or_read` handles only `E_ID`); 178-181 (`free` takes only a name) | `s.c = alloc_own(Cell); eat(s.c); s.c.v = 1;` → accepted, ASan heap-use-after-free. `eat(s.c); eat(s.c)` → double free. | FIXABLE (§10.2: passing an owner to `own(T)` moves it) | No. It is a soundness hole in idea 3; the fix is a path-keyed move bit or a rejection of moves out of fields. |
| R4-02 | borrow_oblig.c:290-317 (`decl_stmt`: an untyped `&b`/`^b` initializer is read, not tracked) | `const r = &b; free(b); const x: i32 = r.v;` → accepted, ASan heap-use-after-free. `const r = ^b; const q: ref(Cell) = &b; r.v = 1;` → accepted (missed E001). | FIXABLE. This is review-3 B1 case 3. **The triage marks B1 "fixed"; this case is not.** | No. Fix: take borrow-ness from `s->ty` (check_program) or reject untyped borrow initializers. |
| R4-03 | lower.c:581-591 (`cast` emits `((int32_t)(g))`); there is no trap helper | `var g: f64 = 1.0e30 * (argc as f64); return g as i32;` → exit 0, `-fsanitize=float-cast-overflow`: "1e+30 is outside the range". NaN and `-1.0 as u32` behave the same way. The constant `1.0e30 as i32` is also accepted. | FIXABLE (§4.8, Q34: trap). **The triage lists S6 as "fixed and verified by hand"; it is not.** There is no test for it. | No for idea 1 as a concept, but it is UB in safe code, so the idea-1 claim cannot be made until it is fixed. |
| R4-04 | check.c:550-561 (`zero_div` checks only divisor == 0) | `const M: i32 = -2147483648; const N: i32 = -1; return argc + M / N;` → accepted, traps at run time. The same for literals, i64, and top-level `const`. | FIXABLE (§7.1: `MIN / -1` is "rejected when provable") | No |
| R4-05 | check.c:164-180 / 550-561 | `const A: i32 = 5; const Z: i32 = A - 5; return argc % Z;` → accepted (trap), while `argc / (1 - 1)` is rejected | FIXABLE in the code (const_int folds `A - 5` for top-level consts but not here); also UNSPECIFIED: §7.1 does not define "provable" | No |
| R4-06 | check.c:959ff (`assign_stmt` compound path; the unsafe check is only at check.c:573 for `E_BIN`) | `fn f(p: ptr i32) -> ptr i32 { var q: ptr i32 = p; q += 1; return q; }` → accepted outside `unsafe` | FIXABLE (§7.3, Q34) | No |
| R4-07 | check.c:140-160 (`declare` never sets `Sym.init`); read at check.c:558-559 | (a) `if argc > 100 { const z: i32 = 0; s = z; } for i in 1..3 { s = s + 10 / i; }` → **valid program rejected**: "division by a constant zero" (stale `init` from the reused slot). (b) `law l over i32 { 10 / x < 100 }` → ASan build: check.c:172 "misaligned address 0xbebebebebebebebe" (uninitialised pointer dereference) | FIXABLE (a new compiler bug from the division fix) | No |
| R4-08 | main.c:117-122 | `fn main() -> void { const x: i32 = true; }` with `--check-obligations` → type error printed, then "ok: 0 obligation(s) discharged", **exit 0**. `law l over i32 { &x == 0 - x }` → type error and also "does not hold, counterexample". | FIXABLE (test infrastructure: E3 and E4 both use this mode) | No |
| R4-09 | lower.c:587-589, 661, 664 (`.a` member of the array struct); the zero-length struct has no `a` | `var z: [0]u8 = [0]u8{}; const s: []u8 = z[0..0];` and `raw_ptr(z)` → C error "'arr_uint8_t_0' has no member named 'a'" | FIXABLE in part. Q35 says "a type with no storage" and indexing is an error. Range and `raw_ptr` on `[0]T` are UNSPECIFIED: either reject them or lower them to `{NULL, 0}` / `NULL`. | No |
| R4-10 | check.c:217-223 (`const_int` uses unsigned 64-bit and does not reject wrap/negative) | `var z: [3 - 4]u8 = [3 - 4]u8{};` → C "size of array is too large" | FIXABLE (§4.3: N is a compile-time constant of an unsigned type). This was a review-3 S4 item that the triage did not list. | No |
| R4-11 | lexer.c / types.c `lit_parse` | `const a: i32 = 0o17;` → "syntax error: expected ';', got 'o17'" | FIXABLE (§5 defines `0o17`) | No |
| R4-12 | vm.c:377-389 (fit check after a 64-bit computation) | `fn @u8w() -> u8 { var m: u8 = 200; var n: u8 = m + m; return n; }` → "error: value does not fit u8". At run time the same code wraps to 144. The same happens for i32 `2147483647 + 1`. | FIXABLE (§4.1 wrap applies to all integer arithmetic, and §3.2 says compile-time code is SafeC). If a trapping subset is intended, that is UNSPECIFIED and must be written down. | No. It weakens idea 2: compile-time and run-time results differ. |
| R4-13 | borrow_oblig.c (borrow assignment is modelled as a write through the borrow) | `var r: ref(Cell) = &b; r = &d;` → spurious "E003 cannot write through shared borrow 'r'" | FIXABLE. This is review-3 S1 part 3; the triage says S1 is fixed, and this part is not. | No |
| R4-14 | parser.c:629 | `x *= 2;`, `x /= 0;` → "unexpected '=' in expression" | FIXABLE (§7.1 lists them); outside the cat subset | No |
| R4-15 | lower.c arithmetic helpers, `cast` | `(int8_t)(uint32_t)…` | UNSPECIFIED: the unsigned-to-signed narrowing conversion is implementation-defined in C99. GCC and Clang define it as modulo. §14.3 should state this as a target assumption, or the lowering should use a portable `x <= MAX ? x : -(int)(~x) - 1` form. | No |
| R4-16 | lower.c `E_BIN` for floats | `1.0 / ((argc - 1) as f64)` → raw C `/` | UNSPECIFIED (§4.1: "TBD: IEEE check"). Without Annex F, C99 6.5.5p5 makes this UB. Decide on Annex F as a target requirement. | No |
| R4-17 | laws.c:6-7, 29 | `law sh_sign over i16 { sh(x) >= 0 \|\| x < 0 }` reports x = 19001, not the first failing value (10923). i16 and u16 are sampled with 1005 cases. | FIXABLE / suggestion: enumerate domains of 65536 values or fewer | No |
| R4-18 | borrow_oblig.c (no scope-end drop) | `const b: own(Cell) = alloc_own(Cell); b.v = 1;` → accepted, LSan leak. `free(s)` with a live `own` field also leaks. | FIXABLE (§10.3: "otherwise it is freed when its scope ends") | No (a leak is not a memory-safety violation; required for §10.3) |
| R4-19 | — | `var b: own(Cell) = alloc_own(Cell); b = alloc_own(Cell); free(b);` → accepted, the first allocation leaks | UNSPECIFIED (§7.4 and §10.2 do not say what happens to the old value of an owned target) | No |
| R4-20 | lower.c:81-98, call cast (review-3 S3b/S3c) | `unsafe fn fgetc(f: ptr void) -> i32;` → "conflicting types for 'fgetc'". `strcmp(raw_ptr(a), raw_ptr(a))` → `-Werror=pointer-sign` on argument 2. | FIXABLE (Q33, §13.3); recorded open by the triage, confirmed | No |
| R4-21 | lower.c:142 (`sb_put` buffer is not freed for string literals) | `tests/s4` run with the ASan-built compiler: `ok_escapes` FAILS with a 256-byte leak | FIXABLE (minor). `tests/san` runs only m3 and m4, so this is not caught. | No |
| R4-22 | main.c:56; usage at 14-18 | `safec --skip-borrow --emit-c untyped_borrow.sc out.c` → exit 0, no gate | FIXABLE (review-3 m8, part 2): an undocumented gate bypass | No |
| R4-23 | spec/language.md §4.1 bullet 2; Annex B | §4.1 still says "Division and remainder rules are TBD (candidate G2)", and Annex B still lists "division and `MIN / -1` (G2)" as open, while §7.1, §14.2 and Q34 decide them | FIXABLE (spec text inconsistency) | No |
| R4-24 | `[3000000000]u8` as a local | accepted, stack overflow at run time | UNSPECIFIED (no limit on array or object size) | No |
| R4-25 | prototype-results.md (16:00, before the fix round) | still states the E3/E4 claims of review 3 | FIXABLE (documentation drift, review-3 m11); triage §4 step 4 schedules it after this review | No |

None of the findings are IMPOSSIBLE. The two IMPOSSIBLE items from the previous round (pointer arithmetic in safe code; `[0]T` in strict C99) were resolved by spec changes (§7.3, Q35), and the implementation follows those changes except for R4-06 and R4-09.

## 3. Status of review-3 findings (checked by running, not taken from the triage)

| Review-3 | Triage says | Actual |
|---|---|---|
| B1 move (`eat(b); b.v`) | fixed | **Closed** |
| B1 alias (`const c = b; free(b); free(c)`) | fixed | **Closed** (tests/moves/err_alias_move, and the untyped form too) |
| B1 untyped borrow (`const r = &b; free(b); r.v`) | fixed | **Open**: R4-02 (ASan heap-use-after-free) |
| B2a signed overflow | fixed | **Closed** (no UBSan report across 8 widths) |
| B2b division, run-time | fixed | **Closed** |
| B2b division, provable `MIN / -1` | fixed | **Open**: R4-04 |
| B2c shifts | recorded | Open (no shift operators) — consistent with the triage |
| B2d u16 promotion | fixed | **Closed** |
| B3 law widths, u64 domain, `as`, octal, type-check | fixed | **Closed**, except R4-07(b) and R4-08 |
| S1 fresh owner in a loop | fixed | **Closed** (tests/moves/ok_alloc_use_free_loop) |
| S1 reassign after free | fixed | **Closed** |
| S1 borrow reassignment (spurious E003) | fixed | **Open**: R4-13 |
| S2 octal `[010]u8` | fixed (Q35) | **Closed**; but `0o` is missing (R4-11) |
| S3b/S3c table, argument casts | recorded | Open (R4-20) — consistent |
| S3d `<stdio.h>` twice | fix now | **Closed** (one include) |
| S4a `null` argument | fixed | **Closed** |
| S4b `str ==` | Q35 | **Closed** (rejected) |
| S4c INT64_MIN pattern | fixed | **Closed** (INT32_MIN pattern also OK) |
| S4d `[0]T` | Q35 | **Partly**: R4-09 |
| S4 `[3 - 4]u8` wrap | not listed | **Open**: R4-10 |
| S4e recursive struct | fixed | **Closed** (checker error) |
| S4f escapes | fixed | **Closed** |
| S4g `#define` constants | recorded | Open — consistent (`#define Q (safec_div_int32_t(M, …))`) |
| S5 E3 oracle | fix with B1 | **Open**: E3 unchanged; spec-derived cases only in tests/moves (§1.6) |
| S6 float to int | **fixed and verified by hand** | **Open**: R4-03, no trap emitted |
| S7a LLONG_MIN negation (vm.c, laws.c) | fixed | **Closed** (no UBSan in the sanitized compiler, including a compile-time `-INT64_MIN`) |
| S7b parser depth | fixed | **Closed** ("nests too deeply (more than 256 levels)") |
| m1 `..=UINT64_MAX` | fix now | **Closed** (trap "index out of range") |
| m4 output on success | fix now | **Closed** (silent) |
| m5 leak on error / `has_report` | fix now | not re-checked in detail; a new compiler leak was found (R4-21) |
| m8 `--skip-borrow` | fix now | **Partly**: suites use the default build; the flag remains undocumented (R4-22) |
| m10 sanitizer suite | fix now | **Partly**: `tests/san` runs m3 and m4 only; the move and arith suites run their C under ASan/UBSan, but without `float-cast-overflow` (which hides R4-03) |
| m11 results drift | fix now | Open (R4-25) |

## 4. Verdict per idea (plan §1)

**Idea 1, C lowerability: partly supported (a large improvement).** Integer arithmetic, division and `MIN / -1` now lower to C with no UB on any probe, and the lowered `cat` and the new suites build with `-Werror -pedantic`. What remains: float-to-int conversion is still UB in safe code (R4-03); some valid programs still produce C that does not compile (R4-09, R4-10, R4-20); and the wrap relies on implementation-defined conversions (R4-15). All of these are FIXABLE. None shows that C99 cannot express the semantics.

**Idea 2, meta-programming through an interpreter: supported, with a semantic gap.** The interpreter is deterministic and clean under ASan and UBSan, and a compile-time `-INT64_MIN` is now correct. It does not wrap narrow integer arithmetic (R4-12): code that compiles and wraps at run time is a compile error when run at compile time.

**Idea 3, borrow checking: partly supported.** Moves of names are now tracked in every position, through `if`, `match` and loops, and reassignment restores the owner. The checker is still unsound in two narrow ways that ASan confirms: moves out of struct fields (R4-01) and borrows declared without a type (R4-02). It still rejects borrow reassignment (R4-13), and it has no scope-end drop (R4-18). E3 shows only agreement with borrowck.c (§1.6).

**Idea 4, laws on the same engine: supported for the integer subset.** Laws now use the declared widths, wrap as the generated C does, cover the full u64 domain, convert with `as`, and are type-checked in the default build. The remaining defects are in the driver (R4-08) and in an uninitialised read in the checker (R4-07). Verdicts are checked against expectations written by hand, not against the compiled program.

## 5. Blockers

**None.** Every finding is FIXABLE or UNSPECIFIED, and none prevents the four ideas from being tested. Two triage claims are wrong, though, and must be reopened before the results document is updated:
- S6 (float to int) is not fixed (R4-03).
- B1 and S1 are not fully fixed (R4-02, R4-13).

The highest-priority fixes, in order, are R4-02, R4-01, R4-03, R4-07 and R4-08. The first two are memory-safety holes in idea 3. R4-03 is UB in safe code. R4-07 and R4-08 make the checker and the test oracle unreliable.
