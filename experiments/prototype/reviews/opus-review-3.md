# SafeC C prototype: review 3 (Opus)

Date: 2026-12-01. Scope: `prototype/src`, `prototype/tests`, `prototype-results.md` (§2, 3, 4, 7 to 11), `prototype-plan.md`, and `spec/language.md` §4.3, 7, 8.4, 9.2, 10, 12, 13.3 (Q19, Q33, variadic rule).
Not a git repository: the whole tree was reviewed. No file under `prototype/` was edited. Only one earlier review exists in `reviews/` (`2612011501.txt`); its findings are re-checked in section 4.

Builds used:
- `prototype/build/safec`: the Makefile default build (`make -s build`).
- `/tmp/sc3/safec_asan`: `cc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -O1 -g -fsanitize=address,undefined src/*.c`. 0 warnings.

Probe programs: `/tmp/sc3/{p,ub,std,laws,old,st1}/*.sc`. Generated C was compiled with `cc -std=c99 -Wall -Wextra -pedantic -g -fsanitize=undefined,address -fno-sanitize-recover=undefined` and then run.

## 1. Summary table

| # | Check | Result | Evidence |
|---|---|---|---|
| 1a | `--emit-c` (default) writes no C for a program the obligation checker rejects | **PASS** | main.c:119-125: ct_expand, then check_program, then obcheck_run, then lower_program. All 7 Stage 1 `err_*` cases (with a `main` added, `/tmp/sc3/st1`) exit 1 and write no C. `tests/gate/uaf.sc` is rejected with E002. |
| 1b | It lowers only programs that pass both the type check and the obligation check | **PASS** (path) / **FAIL** (soundness) | Only `--skip-borrow` (main.c:56-57) bypasses the check, and that flag is not listed in `usage()`. The obligation check is unsound, though: `alias_df.sc`, `move_uaf.sc` and `untyped_borrow.sc` pass it, and their C reports double-free and heap-use-after-free under ASan (B1). `cat.sc` is accepted: "ok: 12 obligation(s) discharged". |
| 2a | Signed overflow (Q19 says wrap) | **FAIL** | lower.c:705-710 emits a raw `(l op r)`. UBSan reports overflow on i32 `+`, `-`, `+=`, i64 `*`, u16 `*` (int promotion), and `-INT_MIN`. The literal `-2147483648` negates INT_MIN. u8 `a + a < a` gives the wrong answer. |
| 2b | Division by zero, `MIN / -1` (G2) | **FAIL** | UBSan: division by zero (`/` and `%`), and i32 and i64 `MIN / -1` and `MIN % -1`. `argc / 0` is accepted by safec. |
| 2c | Shift counts | **N/A** | The parser has no `<<`, `>>`, `&`, `|`, `^` or `~` (parser.c:273-288), although spec §7.1 lists them. No shift reaches generated C. |
| 2d | Array and slice indexing with bounds checks on (§4.3) | **PASS** (minor gap) | `safec_at_*` and `safec_rng_*` (lower.c:430-449) stop out-of-range index, negative index, slice index and range accesses with "index out of range" (exit 2). A constant out-of-range index or range is a compile error. Gap: `a[0..=UINT64_MAX]` wraps to an empty slice (lower.c:582). The `--f-disable-boundscheck` flag does not exist. |
| 3 | Memory safety in lower.c, vm.c, borrow_oblig.c, laws.c | **PARTIAL** | All 13 suites (141 checks) pass under ASan and UBSan with no report. Every malloc, calloc and realloc result is checked. No new use-after-realloc. Still present: UB at vm.c:1138 and laws.c:611, a parser stack overflow (SIGSEGV), a negative size at laws.c:381, a leak at lower.c:976, and the latent pointer at oblig.c:63. |
| 4 | Q33: no prototype for a C99 standard name | **PARTIAL** | `unsafe fn puts(s: ptr u8) -> i32;` gives no prototype, `<stdio.h>` is included, and the argument is cast to `const char *`: PASS. `fgetc` and `strtol` are C99 names outside the table, so they get conflicting prototypes and the C fails to compile. Only the first pointer argument is cast, so `strcmp` and `strcpy` fail `-Werror`. `<stdio.h>` is included twice in every output. |
| 5a | Variadic checks (`tests/variadic`) | **PASS** | 7 of 7 pass. Both ok programs also pass the default build. The claims in results §10 hold. |
| 5b | E3 proves what results §2/§9 claim | **PARTIAL** | The run compares `--check-obligations` on the raw AST (main.c:103-104) with `src/borrowck.c`, of which borrow_oblig.c is a port. It shows that the port is faithful on 10 straight-line or `if` cases. It does not show that the borrow rules are correct, and it does not use the gated build path. |
| 5c | E4 laws | **FAIL** | Unchanged since review 1. `non_negative_ok` is TESTED, but `square(46341)` overflows in the generated C. `010 == 8`, `&x == 0 - x`, `x + 1 > x over u32` and `(x as u8) as i32 == x` are all reported as holding. Law bodies are never type-checked, and laws now run in the default build. |

## 2. Findings

### Blocking

**B1. The borrow checker is unsound for moves and for borrows declared without a type, and the gate lowers these programs to C with memory errors.**
borrow_oblig.c:229-281 (`decl_stmt`) and 188-222 (`ev_expr`, `E_CALL`).
- `const c: own(Cell) = b; free(b); free(c);` (`/tmp/sc3/p/alias_df.sc`): the initializer is only a read of `b`, and `c` becomes a new, independent owner. Result: exit 0, then ASan reports `attempting double-free` (alias_df.c:39).
- `eat(b)` with `eat(b: own(Cell))`, followed by `b.v = 3` (`move_uaf.sc`): passing a value to an `own` parameter is not a move. Spec §10.2 and §9.2 make the later use E002. ASan reports `heap-use-after-free` (move_uaf.c:43).
- `const r = &b; free(b); r.v` (`untyped_borrow.sc`): `is_ctor(NULL, ...)` is false, so `r` is never tracked (l.276). ASan reports `heap-use-after-free` (untyped_borrow.c:40).

Root cause: the event model inherited from Stage 1 has no move event. `borrowck.c`, the E3 reference, has no moves either (its header lists `own`, `borrow`, `read`, `write`, `free`, `if`), so E3 cannot detect this.
Fix: add an `EV_MOVE` event. Emit it for an `own` initializer or assignment from a name, and for an argument passed to an `own(T)` parameter (look up the callee's signature through `Node.ty` after check_program). A move sets the `freed`/`moved` bit, so that OWNER_LIVE fails with E002 "used after move". For a declaration without a type, infer borrow-ness from the type that check_program recorded on the declaration (`s->ty`) instead of the syntactic annotation, or reject `&`/`^` initializers that have no annotation. Add these three programs as `tests/gate` negatives, and make the test run the C under ASan.

**B2. Generated C still has undefined integer behaviour (Q19 wrap, G2 division). Unchanged since review 1.**
lower.c:705-710 (`E_BIN`), 497 (unary), 468-482 (`num`), about 805 (compound assignment `l op= r`).
UBSan results on programs that pass all checks (`/tmp/sc3/ub`):
- add_i32, sub_i32, compound: `2147483647 + 1` and `-2147483648 - 1`.
- mul_i64: `4611686018427387904 * 4`.
- u16mul, u16cmp: `65535 * 65535` in `int`.
- negmin: `-INT_MIN`.
- minlit: `-2147483648` lowers to `(-(((int32_t)2147483648ULL)))`, which is a negation overflow.
- div0, rem0: division by zero.
- divmin, remmin, divmin64: `MIN / -1`.
- u8cmp: `a + a < a` with a = 200 returns 0. SafeC wrap semantics give 1.
- cadd, cconst: constant overflow is accepted, and cc warns with `-Woverflow`.

Results §4 gaps 1 and 2 still describe this correctly, but E1 and idea 1 are reported as passing.
Fix: as in review 1. Use width-exact helpers that compute in the unsigned type of the operand width (at least `unsigned int`) and convert back. Make division and remainder trap on 0 and on MIN/-1, or record G2 as a trap decision. Emit `INT32_MIN`/`INT64_MIN` for minimum literals. Add an m3 suite that runs these probes under `-fsanitize=undefined -fno-sanitize-recover`.

**B3. Laws are evaluated with semantics that differ from the program. They now gate the default build, and law bodies are never type-checked.**
laws.c:595 (strtoll base 0), 610-611 (every unary operator other than `!` is negation, plus UB on LLONG_MIN), 643 (`as` is the identity), 284/542 (the u64 domain stops at LLONG_MAX, and comparisons are signed), 381. check.c has no `I_LAW` case.
Confirmed again: `tests/m5/laws/non_negative_ok.sc` is TESTED and passes, while `square(46341)` is a signed overflow in the generated C (`/tmp/sc3/laws/sq.sc`, UBSan at sq.c:37). `010 == 8`, `&x == 0 - x`, `x + 1 > x over u32`, `x <= 9223372036854775807 over u64` and `(x as u8) as i32 == x` all report "holds". With a `main` added, each of these compiles through the default `--emit-c` with exit 0 (`laws/m_*.sc`). A TESTED verdict is therefore not evidence about the compiled program.
Fix: type-check law bodies in check_program. Evaluate laws with the declared integer widths: wrap after every operation, make `as` convert, parse literals with lit_parse, reject `&`, `^` and `*`, and cover the full u64 domain. Change `non_negative_ok` to expect a failure at x = 46341, or restrict its domain.

### Significant

**S1. The borrow checker rejects valid programs: a fresh owner in each loop iteration, and an owner reassigned after free.**
borrow_oblig.c:534-536: `EV_OWN` sets `avail` but never clears the symbol's `freed` bit. The loop join (walk_loop, l.493-526) then carries "freed" back to the declaration.
- `/tmp/sc3/p/loop_fresh.sc` declares `const b: own(Cell) = alloc_own(Cell); ... free(b);` inside a `while`, and gets "E002: cannot use 'b' after it was freed".
- `reassign_own.sc` (`free(b); b = alloc_own(Cell); b.v = 1;`) also gets E002. Spec §10.2 says the source is unusable "until it is reassigned".
- `reassign_borrow.sc` (`r = &b` on a `var r: ref(Cell)`) gets a spurious E003.

The common allocate-use-free loop therefore cannot be built with the default build.
Fix: in `walk`, at `EV_OWN` clear `st->freed &= ~BIT(sym)`. Model an `=` assignment of an owner as a re-own event that clears `freed`. Model reassignment of a borrow variable as a new `EV_BORROW`, not as a write through it. Add `tests/m5/loop/ok_while_alloc_free.sc`.

**S2. The range obligation's octal parsing now blocks valid programs in the default build.**
range_oblig.c:29 and 66 use `strtoll(..., 0)`. `/tmp/sc3/old/octidx.sc` (`[010]u8`, `a[9]`) is valid by the checker and the lowering (length 10), but the default build rejects it: `error[R001]: index 9 is out of range for 'a' of length 8`. In review 1 this was a report-only problem. It now affects compilation.
Fix: use `lit_parse` (types.h) and fail on a parse error. Better, read the length from `Node.ty` after check_program.

**S3. Q33 and §13.3 are only partly implemented, and results §11 overstates the implementation.**
lower.c:81-98 (table), 661-664 (cast), 983-1017 (header selection).
- C99 names outside the table get prototypes that conflict with headers the output already includes. `std/getc.sc` gives `conflicting types for 'fgetc'`. `std/strtol2.sc` gives `conflicting types for 'strtol'`, because `<stdlib.h>` is always included for `safec_alloc`. Q33 covers every C99 standard name, not a subset.
- Only argument 0 gets the header's pointer type (`i == 0`, l.662). `strcmp(a, b)` and `strcpy(d, s)` fail `-Werror=pointer-sign` on arguments 1 and 2 (`std/strcmp2.sc`). The §13.3 rule "the call inserts an explicit C cast where the parameter's C type differs" is not met.
- Header selection still scans the body text with `strstr` (`body_has`), which contradicts results §11 ("not from scanning the output for names"). Every output includes `<stdio.h>` twice: l.998-1000, then the table loop at l.1003-1015 (see `/tmp/sc3/cat.c` lines 4 and 5). The "Each header is included once" claim is false.

Fix: make the table complete for C99 §7 functions, or refuse any foreign declaration of a C99 name that is not in it. Store the full parameter C types per function and cast every pointer argument. Build a set of headers from the externs that are called and from the helpers the output uses, and emit each header once.

**S4. Valid SafeC still lowers to C that does not compile, or does not lower at all.**
- `null` passed to a foreign `ptr` parameter: "lowering error: type cannot be lowered to C" (`std/nullarg.sc`). lower.c:651-652 calls `ctype()` on the null type. The error comes after "ok: 0 obligation(s) discharged" has been printed.
- `str == str` gives `invalid operands to binary ==` (old/streq.sc; check.c:534, lower.c:705).
- An INT64_MIN match pattern gives "integer constant is so large that it is unsigned" (lower.c:724-735, `(-%lluLL)`).
- `[3 - 4]u8` wraps (check.c const_int), and `[0]u8` gives "ISO C forbids zero-size array". Spec §4.3 allows zero-length arrays, so the lowering must handle them.
- A by-value recursive struct gives "incomplete type".
- String escapes are copied unchanged: `"\x41BC\q"` gives "hex escape sequence out of range" and "unknown escape sequence" (lower.c:701-702).
- Constants are still `#define` (lower.c:952): `#define B ((A + ((int32_t)1ULL)))`.

Fix: as in review 1. In addition, in `call_of`, skip `ctype()` for `TY_NULL` arguments and emit `NULL`.

**S5. E3 compares agreement between a checker and its own port. It does not test the build path or moves.**
tests/m5/stage1/run.sh:44-50 runs `--check-obligations`, which still runs on the parsed AST without ct_expand or check_program (main.c:103-104; results §9 item 7 still open). borrow_oblig.c is a structural port of src/borrowck.c: the same limits (64/32/64), the same `find_sym`/`new_sym`/`note_use`/`fmt_path`/`uses_after`, and the same liveness and walk. The "expected" column comes from hand-written headers, and the header of `err_free_while_borrowed` was edited to match borrowck's output. The 10 cases contain no move, call, loop, `match` or declaration without a type, so B1 and S1 cannot appear. "10 of 10" shows that the port is faithful. It does not show that the borrow rules are correct.
Fix: run E3 through the default build (wrap each case with a `main`). Add independent oracle cases for moves, own parameters, loops that allocate, reassignment and borrows without a type, with expected verdicts derived from spec §10 rather than from borrowck.c. Make `--check-obligations` run ct_expand and check_program first.

**S6. A float-to-int cast is UB.** lower.c:502-512 (`cast`). `1.0e30 as i32` is accepted. `-fsanitize=float-cast-overflow` reports "1e+30 is outside the range of representable values of type 'int'". Narrowing integer casts (`/tmp/sc3/ub/narrow.sc`) are implementation-defined. Fix: as in review 1.

**S7. Undefined behaviour and crashes inside the compiler.**
- vm.c:1138: negation of LLONG_MIN (`old/ctmatch.sc`, UBSan).
- laws.c:611: the same (`laws/neg64.sc`).
- The parser has no recursion limit: 20000 unary `-` give SIGSEGV, rc 139 (`old/deep.sc`).

Fix: as in review 1.

### Minor

- **m1.** lower.c:582: `a[lo..=hi]` computes `hi + 1` in u64. With `hi = UINT64_MAX` this wraps to 0 and silently gives an empty slice instead of an out-of-range error (`ub/rng_incl_wrap.sc` returns len 0). Check `hi == UINT64_MAX` before adding 1.
- **m2.** Spec §4.3 `--f-disable-boundscheck` and the §7.1 operators `<<`, `>>`, `&`, `|`, `^`, `~` are not implemented (parser.c:273-288). The lexer has `<<` and `>>` tokens (lexer.c:12), and vm.c:620/649 evaluates shifts at compile time only. Record these as out of scope in the results, or implement them with count checks (count < width) before claiming E1 covers §7.
- **m3.** Pointer arithmetic in safe code (check.c:548, 940) is allowed by spec §7.3. In C, forming an out-of-range pointer is UB (C99 6.5.6p8): `raw_ptr(a) + 100000` compiles in safe code (`old/ptrarith.sc`). This is a conflict between the spec and C99, not a code bug. Record it as an open spec item next to G2.
- **m4.** obcheck.c:40 prints `ok: N obligation(s) discharged` to stdout on every successful build. A compiler should be silent on success, or print this only with `--stats`.
- **m5.** lower.c:976: `if (lw.nerr) return NULL;` leaks every Sb buffer (LSan on `std/nullarg.sc`). The `has_report` field (lower.c:31, 936-938) is dead code left from the removed shim.
- **m6.** laws.c:381: `(int)strtoll(ty->a->s, NULL, 0)` gives a negative length for `[3000000000]u8`, which becomes a huge arena request (ASan: "requested allocation size 0xfffffff3f08eb018"; the plain build reports "out of memory"). It also reads lengths as octal.
- **m7.** oblig.c:63-78 still holds `Oblig *o` across `discharge`/`report`, which is latent. ct.c:534-549 still modifies `ct` after `setjmp`.
- **m8.** `--skip-borrow` is not in `usage()` (main.c:16-18). tests/variadic/run.sh:15 and 29 and tests/stdname/run.sh:23 pass `--skip-borrow` although the programs pass the default build. The run.sh:26 comment says "the default build must reject". Use the default build, so that these suites also test the gate.
- **m9.** Variadic extra arguments are passed with their SafeC type. `sum_ints(2, big_i64, small_u8)` compiles and returns garbage (8), because the callee reads `int32_t`: a C type mismatch in `va_arg`. This is allowed by "signature is trusted" (§13.3), but the results should say that the variadic check covers only the class of each argument, not its type.
- **m10.** No suite runs generated C under sanitizers, and only `cat` (and the variadic and m4 runtime checks) execute output. This is why B2 is invisible to `make test`.
- **m11.** Results document drift:
  - §9 item 6 and its status line say that `cat.sc` is refused and loops are unsupported. Both are now false: tests/gate expects `cat` to be accepted, and `tests/m5/loop` exists.
  - The suite counts are out of date: 141 checks now (13 suites).
  - §11 claims table-based header selection with each header included once (see S3).
  - §2 E1 says "-Werror clean", which is true only for `cat`.

## 3. Memory-safety audit (check 3) details

- Allocation sites checked: lower.c:132, 159, 286, 395; vm.c:235, 258, 289, 543; ast.c:30, 106, 114; ct.c:275-278, 541-545; check.c:119, 151; oblig.c:34, 50. Every result is checked, and failure goes to `die`/`abort`. No NULL dereference of an allocation result was found.
- Use-after-realloc: the `const_value` fix (vm.c:557-561) is correct. `declare` (vm.c, check.c), `ent_push`, `need_type` (lower.c:366-376 sets `done` before it recurses and does not use `e` afterwards), `need_struct` and `slice_of`/`arr_of` hold no pointer across a push. borrow_oblig.c uses fixed arrays with bounds checks: `MAX_SYM` at l.116, `MAX_USES` at l.134, `MAX_PATH` at l.427. `fmt_path` and `uses_after` stop on snprintf truncation. vm.c `str_lit` (l.425-460) checks bounds before it reads `\x` digits. No new instance was found.
- Uninitialised reads: none reported by the sanitizers across the suite and about 60 probes. MSan was not run.
- Runtime results of `cat` under ASan and UBSan: identical output to `cat` for a 100 KB random file followed by `-` (stdin), and exit 1 with the file name for a missing file.

## 4. Status of review 1 (2612011501.txt) findings

| Review-1 finding | Status |
|---|---|
| main.c: build never runs obligations | **Fixed** (main.c:121), but see B1 (unsound), S1 (false positives), and S5 (`--check-obligations` still on the raw AST). |
| lower.c raw arithmetic UB, narrow types do not wrap | **Open** (B2) |
| laws.c semantics | **Open** (B3), and now part of the build |
| POSIX headers, `report_c` shim, libc_tab | **Fixed** (cat.c includes only stdint, stdbool, stdio, stdlib). The dead `has_report` field remains (m5). |
| pointer arithmetic in safe code | **Open**, but allowed by spec §7.3. Reclassified as a spec conflict (m3). |
| float-to-int cast | **Open** (S6) |
| `str ==` | **Open** (S4) |
| const as `#define` | **Open** (S4, lower.c:952) |
| reserved and clashing names | **Partly fixed.** A user fn `write` no longer conflicts, because no POSIX header is included. A field/const clash was not re-probed. |
| INT64_MIN case label | **Open** (S4) |
| array length wrap, zero-size array, recursive struct | **Open** (S4) |
| string escapes | **Open** (S4) |
| vm.c:1138 | **Open** (S7) |
| range_oblig octal | **Open, and worse** (S2: now blocks builds) |
| ct.c setjmp | **Open** (m7) |
| parser depth | **Open** (S7) |
| laws run.sh does not check the counterexample | **Open** |
| stage1 run.sh accepts crashes | **Fixed** (run.sh:27-33) |
| m3 runs only cat | **Open** (m10) |
| oblig.h knows the borrow kinds | Acknowledged in results §9.4, not changed |
| oblig_run pointer | **Open**, latent (m7) |
| argv aliasing, `when` scope, law array sizes, m1 cross-check, `--fuel` validation | Not changed (main.c:65 still uses `strtoull` without validation) |

## 5. Verdict on the four ideas (plan §1)

**Idea 1, C lowerability: not supported.**
- The POSIX headers and the cat shim are gone, so `cat.sc` is now honest C99.
- Every arithmetic operator still lowers to C with undefined behaviour (overflow, division, `MIN / -1`, u16 promotion). UBSan confirms each case on programs that pass every check.
- Several valid programs (`null` to a foreign function, `str ==`, INT64_MIN patterns, zero-length arrays, escapes, non-table C99 names, multi-pointer libc calls) produce C that does not compile.

**Idea 2, meta-programming through an interpreter: supported, with limits.**
- It runs deterministically under sanitizers.
- vm.c:1138 has UB.
- Compile-time integer and string semantics still differ from run time.

**Idea 3, borrow checking: partly supported.**
- The gate now exists, and the engine handles `while` and `match`.
- The checker is unsound for moves and for borrows declared without a type: three short programs compile to C with a double free or a use after free.
- It rejects ordinary allocate-in-loop and reassign-after-free code.
- E3's 10-of-10 is agreement between borrowck.c and its port, not evidence that the rules are correct.

**Idea 4, laws on one engine: one engine and one report format, yes; checked laws, no.**
- The evaluator's semantics differ from the generated C.
- Law bodies are not type-checked.
- A committed test still asserts a verdict that is false for the compiled program.

The "one mechanism" claim is shown structurally. The engine's verdicts are not yet trustworthy for either borrows or laws.
