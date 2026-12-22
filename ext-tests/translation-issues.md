# Translation issues — compiler findings from the gcc-torture port

Date: 2026-12-16. Compiler: master 94d2610 (compiler/build/craft).
Method: 39 batches translating the 1926 gcc.c-torture/execute programs
into ext-tests/gcc-torture/ (1741 passing craft check, 185 skipped,
0 failed), plus targeted probes for each claim below. File references
are translations that hit the issue; probe programs were run against
craft check/build directly and the decisive ones are quoted inline.

Severity: P1 = wrong code emitted. P2 = build/conformance breakage.
P3 = checker rejects valid translations (workarounds exist).
P4 = minor language/diagnostic friction.

## Summary

| ID | Issue | Sev | Workaround in translations |
|---|---|---|---|
| TI-01 | const chunk-multiplication mis-evaluated by emitter | P1 | make the global a var |
| TI-02 | raw_ptr emits undefined sc_F7raw_ptr | P2 | (&arr[0]) as ptr T |
| TI-03 | goto in unsafe: E600-slice in build | P2 | loops / labeled break |
| TI-04 | const aggregate lowering incomplete | P2 | integer codes; fill in main |
| TI-05 | unsafe gates broke reviewed areas (c-tests, clang-c) | P2 | corpus migration pending |
| TI-06 | E313 literal widths (i32-first, cast makes it worse) | P3 | typed locals, 16-bit chunks |
| TI-07 | E603 float const aggregates (scalar float const ok) | P3 | var globals |
| TI-08 | E601 const eval: null elements, large shifts | P3 | var globals; fold/multiply |
| TI-09 | E511 const function-pointer tables | P3 | var tables + unsafe reads |
| TI-10 | E300 pointer subtraction undefined, even in unsafe | P3 | usize casts |
| TI-11 | E300 coercion inconsistencies (str, ptr const, c_int/i32) | P3 | casts; c_char arrays |
| TI-12 | E200 unqualified enum members unresolved | P3 | qualify every use |
| TI-13 | E303 spurious warnings on negative match patterns | P3 | match on shifted value |
| TI-14 | E200/E300 sharp edges (label-before-var, if-tail, [0] index) | P3 | reorder/sequence/widen |
| TI-15 | E114/E201/E209 prelude-name and keyword collisions | P3 | rename (no escape exists) |
| TI-16 | forward declarations impossible (E116/E201) | P3 | order definitions; globals |
| TI-17 | pragma(align) placement (E206/E114) | P3 | type alias, or drop |
| TI-18 | E314 function/enum casts | P4 | address-first; store as i32 |
| TI-19 | E300 xor/or undefined on bool | P4 | i32 xor / != |
| TI-20 | cinclude free() unusable for ptr void (E300/E209) | P4 | drop free calls |
| TI-21 | build prints generated-C warnings but exits 0 | P4 | none needed; confirm intent |
| TI-22 | E100 C octal escapes in literals rejected | P4 | hex escapes |
| TI-23 | octal integer literals silently parsed as decimal | P1 | convert to decimal with c-note |
| TI-24 | E311 bare null argument cannot infer pointer type | P3 | typed locals |
| TI-25 | c_char match patterns: E300 unify + E114 cast pattern parse error | P3 | match widened i32 codes |
| TI-26 | E114 leading parenthesised expression in call argument | P3 | hoist to locals |
| TI-27 | E301 enum without zero member makes struct non-Zeroable | P3 | store field as i32 |
| TI-28 | E314 reverse function-pointer casts | P3 | memcpy pointer bytes |
| TI-29 | E114 variadic function-pointer types rejected in type syntax | P3 | call directly |
| TI-30 | E300 pointer arithmetic on function-pointer/void pointees | P3 | step byte pointer by sizeof |
| TI-31 | cinclude limits.h macros (INT_MAX etc.) not exposed (E200) | P3 | fold constants by hand |
| TI-32 | E399 local struct/union definitions in function bodies | P3 | move type to file scope |
| TI-33 | E100 single-digit hex escapes rejected | P4 | pad to two digits |
| TI-34 | E300 typeof of dereferenced array value | P3 | spell the type out |
| TI-35 | cinclude ctype.h missing isascii declaration (E200) | P3 | hand extern C decl |
| TI-36 | E303 redundant default arm warning when enum fully covered | P3 | drop default arm |
| TI-37 | E601 address-of in const pointer initializer | P3 | var global set in unsafe |
| TI-38 | E100 universal-character escapes rejected in string literals | P4 | raw UTF-8 characters |
| TI-39 | E114 bare literal ^/\| operands in call arguments | P3 | parenthesise whole expression |
| TI-40 | E114 typeof of an if-expression | P3 | spell the type out |
| TI-41 | E303 warnings for match on a literal scrutinee | P4 | match on a variable copy |
| TI-42 | cinclude string.h has no memcmp declaration (E200) | P3 | hand extern C decl |
| TI-43 | E114 extern data declarations rejected (extern C var) | P3 | defined file-scope var |
| TI-44 | cinclude missing items: strtoul, getenv, memchr, strncpy (E200) | P3 | hand extern C decls |
| TI-45 | E300 fn-type alias finite-size cycle through pointer | P3 | inline the fn type |
| TI-46 | E100 non-ASCII identifiers rejected | P4 | ASCII renames |
| TI-47 | E114 unary plus unsupported | P4 | drop unary plus |
| TI-48 | build rejects two-parameter main that check accepts | P3 | none (check mode unaffected) |
| TI-49 | cinclude stdio exposes no stdin/stderr objects (E200) | P3 | fdopen(0/2) via extern |
| TI-50 | E601 scalar const pointer initialized to null | P3 | var global read in unsafe |
| TI-51 | E308 cannot call through ptr-to-function type directly | P3 | call (*fp)() in unsafe |
| TI-52 | cinclude type names need alias qualification (io.FILE) | P4 | qualify via alias |
| TI-53 | E114 Craft-defined variadic fn rejected (must be foreign) | P3 | extern C decl; concretise calls |
| TI-54 | E314 ref-to-integer cast rejected (address-of to usize) | P3 | cast via ptr type first |
| TI-55 | E300 shift amount must match left-operand type | P4 | spell shift in LHS type |
| TI-56 | E505 double indexing through ptr-to-array | P3 | cast to ptr elem, arithmetic |
| TI-57 | E301 fn-pointer field makes struct non-Zeroable | P3 | explicit null initializer |
| TI-58 | E603 item-level float const from cast expression | P3 | var global / local const |
| TI-59 | E114 depth cap on nested parens / pointer types | P3 | none (limit is the subject) |
| TI-60 | Exponential checker time on deep pointer chains | P3 | none (limit is the subject) |
| TI-61 | E300 false self-containment in deep struct nesting | P3 | none (limit is the subject) |
| TI-62 | Superlinear memory/time on huge match arm tables | P3 | none (limit is the subject) |
| TI-63 | Memory blowup on many file-scope vars | P3 | none (limit is the subject) |

## Correctness / emitter

### TI-01 (P1) File-scope const chunk multiplication is mis-evaluated

Reproduced with a minimal probe (same shape as ok_pr81423):

    const U: c_ulonglong = ((((42661 as c_ulonglong) * (65536 as c_ulonglong)
        + (65230 as c_ulonglong)) * (65536 as c_ulonglong)
        + (40341 as c_ulonglong)) * (65536 as c_ulonglong)
        + (4874 as c_ulonglong));

Expected low byte 10. The identical var global returns 10; the const
global builds to:

    static const unsigned long long g_U = ((unsigned long long)1651174646ull);

i.e. a 32-bit-truncated value (low byte 246), and the program exits 246.
The const evaluator appears to fold c_ulonglong multiplication at i32
width. Hit in ok_pr81423 and ok_pr81556 (both changed to var globals,
which then build and run correctly). This is silent wrong-code: check
passes, build passes, runtime behaviour differs. Audit the const-item
folding widths for the c_ulonglong/c_longlong ops.

### TI-02 (P2) raw_ptr(arr) emits an undefined symbol

craft check accepts raw_ptr(arr); craft build emits a call to
sc_F7raw_ptr, which does not exist, and the C compile fails
(implicit declaration + int-to-pointer conversion). Also noted in
ext-tests/clang-c/ok_check-increment.craft. raw_ptr of a string literal
additionally fails check with E306 (a place is required). Workaround
used throughout: (&arr[0]) as ptr T, or a local pointer from
(&x) as ptr T. Implement raw_ptr lowering or reject it at check time
with a named diagnostic instead of emitting an undefined call.

### TI-03 (P2) goto inside unsafe checks but does not build

goto is spec-legal inside unsafe (spec/language.md §8.6) and passes
craft check, but craft build fails with E600-slice ("function has a
statement that is not lowerable yet"). Translations flatten gotos into
loops/labeled break to stay buildable. Either lower goto or make the
check/build behaviour agree explicitly.

### TI-04 (P2) const aggregate lowering is incomplete

Two variants, both check-clean and build-broken:

- const [3]c_char with 'x' as c_char elements: generated C fails with
  "initializer element is not constant" (ok_pr80421, ok_pr84478, probe).
  Plain integer codes work.
- File-scope pointer-array initializers holding
  (&arr[0]) as ptr const c_char elements do not lower (ok_pr84478);
  workaround is a zero-filled var array filled in main.

### TI-21 (P4) craft build tolerates generated-C warnings

A probe using sizeof(typeof(x)) builds with a cc -Wunused-variable
warning printed for the generated C, yet craft build exits 0. The
compile-mode test runner compiles the same generated C with -Werror.
If the difference is intended, fine; it is worth stating, since build
users otherwise cannot rely on warning-free output.

## Conformance-suite breakage from the unsafe gates

### TI-05 (P2) Reviewed ext-tests areas are red after E400/E401/E403

The unsafe gates (ISS-173, ISS-200, ISS-210, ISS-216 explicit
dereference) landed after c-tests and clang-c were reviewed.
Re-measured 2026-12-16 by running craft check over every file:

- c-tests: 131 ok, 89 failed. Diagnostics: E401 x654 (var globals),
  E400 x569 (pointer deref/arithmetic/casts), E403 x16 (goto outside
  unsafe), E311 x1, E300 x1. First failures: ok_00004, ok_00005,
  ok_00010, ok_00013, ok_00014.
- clang-c: 1423/1424. Sole failure ok_check-increment: the dereference
  was migrated into unsafe (ISS-173) but line 16 still has
  p = p + 1 outside unsafe (E400).

The checker behaviour matches spec §12; the issue is that the corpus
was not migrated in the same change, so make test-conf / ext-tests
cannot go green without a mechanical unsafe-wrapping pass over
c-tests (and one line in clang-c). gcc-torture was written to the new
rules and is clean (1741 passed, 185 skipped, 0 failed).
ext-tests/TRANSLATION.md has been updated to the current rules.

## Checker false-rejections (workarounds exist)

### TI-06 (P3) E313: literal range checking uses minimum widths, i32-first

Literals are rejected above i32 max even with a widening cast
(0xffffffff as c_ulong, 9223372036854775807 as c_longlong,
4294967295 as u64), and c_uint contexts cap at 65535, usize const
items cap well below 2^64 (const N: usize = 399999 fails; an
array-length literal of 10000000 fails the same way in ok_stuct,
while 399999 as a length passed in an earlier batch). The same
value in a typed u64 local initializer with no cast suffix passes —
so adding the cast makes it worse. Workarounds used everywhere:
compose constants from 16-bit chunks shifted/multiplied in u64, or
use a typed local. Hit in dozens of files (e.g. ok_20000402-1,
ok_991202-3, and most 64-bit constant tests).

### TI-07 (P3) E603: float fields in const aggregates, but scalar float const is fine

    const F: f64 = 1.5;                       // checks and builds
    const P: Pt = Pt { x: 1.5, y: 2.5 };      // E603 a float in compile-time code

Hit in ok_920625-1, ok_921113-1 (const point/vector tables) and
ok_20031214-1. Workaround: file-scope var with float initializer plus
unsafe reads. The granularity difference looks accidental.

### TI-08 (P3) E601: const evaluation rejects null elements and large shifts

- const array containing null: "expression kind 6 is not supported in
  compile-time code yet" (ok_20000412-1; used a var array instead).
- (1 as c_ulong) << (32 as c_ulong) in a const item: "shift amount out
  of range" despite c_ulong being 64-bit in codegen (ok_20010226-1;
  used multiplication). Large runtime shifts in c_ulonglong do work
  (ok_pr50865 used (1 as c_longlong) << (63 as c_longlong) at run time).

### TI-09 (P3) E511: const function-pointer tables have no compile-time value

ok_bcp-1: a const table of function pointers fails E511. Workaround:
var table plus unsafe reads.

### TI-10 (P3) E300: pointer subtraction is undefined, even inside unsafe

C distance idiom (p - q) fails E300 inside unsafe too (ok_20021204-1,
ok_20030221-1, ok_20010904-1/2). Workaround:
((p as usize) - (q as usize)) inside unsafe, then convert back.
Pointer ordering is allowed in unsafe (spec §7), so subtraction being
absent reads as an oversight rather than a design stance.

### TI-11 (P3) E300: coercion inconsistencies around strings and C ints

- A string literal binds to an extern "C" fn ptr const c_char parameter
  but not to a Craft-defined fn parameter (E300 cannot unify
  str(static) with ptr(const(c_char))); ok_920726-1, ok_921124-1,
  ok_921202-1. Workaround: local [N]c_char array,
  (&arr[0]) as ptr const c_char.
- ptr c_char vs ptr const c_char in != comparisons: E300 (ok_strchr).
- c_int vs i32 are distinct for unification: assigning atoi/strcmp
  results to i32 locals needs an explicit as i32 (ok_20221006-1,
  ok_921117-1, ok_ssad-run).
- Reversed pointer addition (10 as usize) + p is E300; p + 10 works.

### TI-12 (P3) E200: unqualified enum members do not resolve

unit_status.STATUS_UNSPECIFIED must be qualified in comparisons,
assignments, initializers and match patterns (ok_20090527-1). C code
uses bare enumerators everywhere; qualification is mechanical but was
undocumented in TRANSLATION.md until now.

### TI-13 (P3) E303: spurious unreachable-arm warnings for negative match patterns

ok_20010106-1: a switch over -2..4 becomes match on negative literals
and the checker emits E303 unreachable-arm warnings (which fail ok_
tests, since unexpected warnings count as failures). Workaround:
match on i + 2 with nonnegative patterns. A minimal probe with a
single -1 pattern did not reproduce it, so the trigger is shape
dependent (full literal set plus default).

### TI-14 (P3) Three statement-form sharp edges

- A label directly before a var declaration makes later uses of that
  variable unresolved (E200) (ok_pr119291). Declare before the label.
- A nested if-expression as the tail of an else block, or as the sole
  statement of an if branch, fails E300 "block has no tail expression"
  (ok_pr110252-1, ok_pr111331-3, ok_pr66556). Sequence via a temp or
  flatten to else-if.
- Indexing a [0]T member is E300 "cannot index a zero-length array"
  even inside a never-executed loop (ok_va-arg-22, ok_zerolen-1).
  Widen the member to [1]T or read the following member.

### TI-15 (P3) Identifier collisions with prelude names and reserved words

Extremely frequent when translating C, which reuses short names:

- E209 prelude/reserved-for-future-primitive: type aliases u8, u32;
  struct/file named file (ok_20001124-1) and c_double (ok_align-2);
  globals space (ok_20080222-1), lane (ok_pr42833), line
  (ok_990222-1).
- E201 shadows an enclosing declaration: locals named error
  (ok_20000605-1, ok_20030401-1), token (ok_980505-2), eval
  (ok_20020413-1), i8/i16/u8/u16 loop variables (ok_va-arg-22),
  struct-tag/value sharing one namespace (ok_20021118-1,
  ok_20030224-2).
- E114/E113 reserved words used as C identifiers: test (many files),
  type, fn, var, start, in, and the type names f16/f32 as variable
  names (ok_20020307-1). Also take and swap (E209 in tinycc ok_153/ok_25;
a local named take is E201 in gcc-compile ok_921202-1). A parameter
named the same as its own struct type reports E308 ("not a type")
instead (ok_pr24227, renamed bufv).

There is no escape/quoting mechanism, so every hit is a rename plus a
c-note. A documented reserved-name list for translators would remove
the trial and error; TRANSLATION.md now carries one.

### TI-16 (P3) Forward declarations are impossible

- fn prototype then definition: E116 on the bodiless declaration
  ("only allowed in a compiler-provided unit"), then E201
  already-declared on the definition (probe; hit in nestfunc-4 and
  ok_pr103052 mutual recursion).
- struct Node; then struct Node { ... }: E201 (ok_20011008-3).
  Pointer fields referencing later types do resolve, so types can be
  ordered, but mutual recursion between functions needs restructuring
  through globals. The C forward-declaration idiom is unavailable.
Nuance (ok_20031113-1): calling a later-defined function without any
declaration passes check as-is; only the bodiless prototype form
(E116/E201) is rejected.

### TI-17 (P3) pragma(align(N)) placement is narrower than the C attribute

On a struct/type declaration it works (ok_20050215-1). On a var item
it is E206 ("align does not apply here", ok_pr122000, ok_pr77718);
inside a function body it is E114. C aligned(N) on variables and
locals has no direct spelling; move to a type alias or drop with a
c-note when layout is unobserved.

### TI-18 (P4) E314: casts of function values and to enums

- Casting a function value to an integer or to ptr void: E314
  (ok_941014-1). Workaround that checks: ((&f) as ptr void) as
  c_ulong inside unsafe.
- Casting a non-member integer (0) to a plain enum type: E314
  (ok_20030903-1). Workaround: keep the object as i32.

### TI-19 (P4) E300: xor/or are undefined on bool

ok_20141107-1 (^), ok_20230510-1 (|): rewrite via i32 xor or !=.
Relatedly, integer &&/|| operands need != 0 plus an as-cast of the
result (already the house style in c-tests, e.g. ok_00196).

### TI-20 (P4) Foreign free() is unusable for ptr void

cinclude stdlib.h free rejects a ptr void argument (E300 wants
own(T)); declaring fn free in an extern "C" block is E209
(prelude name). ok_ipa-sra-2 dropped the free() call with a c-note.
calloc from the same header works.

### TI-22 (P4) E100: C octal escapes in literals are rejected

The octal escape for byte 0xfe in a Craft string is E100 "unknown
escape"; the hex spelling works (ok_921007-1). C octal escapes are
common in generated test data.

## Not issues (checked, working)

Recorded so future translators do not re-probe: sizeof/alignof of a
type and of typeof(expr) (check, build, run); function-local const as
array length; scalar float const items; ptr indexing p[i] and
pointer arithmetic inside unsafe; return/break inside unsafe;
var parameters (stepping/writing through a ptr parameter); bool
locals/parameters; raw_ptr in check mode; goto/labels in check mode.
These were stale in TRANSLATION.md and have been corrected there.

## Addendum: next-suite batches (2026-12-16)

### TI-23 (P1) Octal integer literals are silently parsed as decimal

Verified by building a probe main returning the literal 053 as its exit
code: the program exits 53, not 43. Craft treats a leading-zero integer
literal as decimal, so form-for-form copying of C octal constants and
indexes (053, 024, ...) is silently wrong; ok_103818 converted them to
decimal 43/20 with a c-note. Distinct from TI-22 (octal escapes in char/
string literals, which are at least rejected). Either parse leading-zero
literals as octal like C, or reject them; silently changing the value is
the worst option.

### TI-24 (P3) E311: bare null arguments cannot infer a pointer type

Passing a bare null to an extern fn pointer or usize parameter fails
with E311 ("cannot infer the pointer type of null; add a type
annotation"), hit in ok_20000403-1 (sysctl call) and ok_20000517-1.
Workaround: pass a typed local (ptr void / usize / ptr i32). An older
gcc-dg c-note recorded a bare-null abort as E399; current code is E311.

### TI-25 (P3) c_char match patterns do not work in either spelling

Matching a c_char scrutinee against a plain char-literal pattern gives
E300 ("cannot unify char with c_char") plus spurious E303
unreachable-arm warnings, and the obvious fix, a cast pattern written
with as, is a parse error (E114 "expected =>, found as"). Hit in
ok_20000105-1. Workaround used: match on the widened i32 value with
numeric codes. Related to TI-13 (pattern diagnostics) but a distinct
type/parse gap.

Positive correction: empty struct and union definitions check and pass
at this HEAD (ok_20000211-1 printf_spec/printf_arg, ok_20001024-1 Baz),
contrary to older clang-c notes stating empty structs fail.

### TI-26 (P3) E114: leading parenthesised expression in a call argument does not parse

Minimal shape reproduced with a probe:

    f(((i + vma) >> (32 as c_ulonglong)) & mask as c_ulong, ...)

fails E114 "expected ), found +" at the + inside the leading
parenthesised sub-expression, while the same expression in an
assignment parses (and then only fails type checking). Hit in
ok_20010320-1. Workaround: compute shifted/hi/lo locals before the
call. A parser precedence/statement-context bug: call-argument
position apparently does not expect a leading parenthesised binary
expression.

### TI-27 (P3) E301: enum with no zero member makes containing struct non-Zeroable

enum insn_code { ... = 3, ... = 870 } has no zero-valued member, so
structs containing it are not Zeroable and repeat array initialisation
([elem, ..]) of such a struct is rejected with E301 (ok_20010518-1).
Workaround: the two unused enum-typed fields are stored as i32.
Zero-fill semantics for enum fields evidently require a zero member;
consider whether Zeroable should instead follow the representation.

### TI-28 (P3) E314: reverse-direction function-pointer casts also fail

Variant of TI-18 in the other direction: casting ptr c_ulong/usize to
a function type (ok_20010107-1) and casting a function-pointer
variable to a different function type (CALL_CHUNKFUN/CALL_FREEFUN
signatures in ok_20010102-1) both fail E314. Workaround used: memcpy
the pointer bytes into a correctly-typed function-pointer variable,
then call it. C treats all of these as ordinary pointer casts.

### TI-29 (P3) E114: variadic function-pointer types rejected in type syntax

A variadic function type such as (ptr const c_char, ...) -> c_int used
as a struct field or parameter type fails at parse time with E114
"expected a type, found ..." (hit in tinycc 119_random_stuff
tst_adr/tst_indir). Workaround: call io.sprintf/io.printf directly.
Distinct from the batch-19 va_list forwarding gap: even holding an
extern variadic fn such as printf in a typed fn-pointer variable is
inexpressible. Contrast TI-06: match range patterns on
c_longlong/c_ulonglong scrutinees do accept literals up to
18446744073709551615 (tinycc ok_118_switch), unlike expression
contexts.

### TI-30 (P3) E300: pointer arithmetic on function-pointer and void pointees

Stepping a ptr to a function type (type Tfn = () -> void) with p + 1
inside unsafe fails E300 "pointer arithmetic requires a pointee type
of known size", even though sizeof(Tfn) checks; the same E300 occurs
for ptr void stepping (ok_20020320-1). Workaround used: step a
ptr c_uchar by sizeof(Tfn) bytes inside unsafe and cast back.
Distinct from TI-10 (subtraction on ordinary data pointers): here the
arithmetic itself is rejected for these pointee kinds.

### TI-31 (P3) cinclude("limits.h") exposes no INT_MAX-style macro items

Probe: lim.INT_MAX fails E200 "module has no item INT_MAX", despite
the c99.craft header comment stating macro-only header constants are
handled by the preprocessor probe. Hit in ok_20020409-1; workaround
is folding INT_MAX to 2147483647 by hand with a c-note. The same
presumably applies to the other object-like macros of limits.h,
stdint.h and stddef.h (INT_MIN, CHAR_BIT, SIZE_MAX, ...), which
translations therefore hard-code per target.

### TI-32 (P3) E399: local struct/union definitions inside a function body

Probes with a struct or union definition inside an fn body both fail
E399 "construct not implemented yet" at the type keyword. C allows
local type definitions freely; workaround used in ok_20020604-1,
ok_20020709-1 and ok_20020930-1 is naming the type and moving it to
file scope, with c-notes. TYPEDEF locals would hit the same wall. (Confirmed again across the
whole 8cc suite, where every local struct/union/enum had to be hoisted
to item level under unique names.)

### TI-33 (P4) E100: single-digit hex escapes in character literals rejected

Char literals with a one-digit hex escape (single-digit F and 0 forms
in 8cc ok_literal) fail E100 "invalid x escape"; two digits are
required. Distinct from TI-22 (octal escapes): C makes no digit-count
requirement. Workaround: pad to two digits.

### TI-34 (P3) E300: typeof of a dereferenced array value

sizeof(typeof(**d)) and sizeof(typeof(***d)) for d: ptr [3]ptr c_char
fail E300 "cannot dereference a value of type [3]ptr(c_char)", while a
single typeof(*d) is accepted (8cc ok_sizeof). Workaround: spell the
dereferenced types out ([3]ptr c_char, ptr c_char, c_char). typeof
argument checking appears to treat the array value as non-dereferenceable
beyond the first level.

### TI-35 (P3) cinclude ctype.h has no isascii declaration

cinclude("ctype.h") exposes no isascii item (E200 "module has no
item isascii"), hit in ok_20040415-2. Unlike TI-31 (missing macro
constants), this is a plain libc function missing from the c99.craft
ctype set. Workaround: hand-written extern "C" declaration.

### TI-36 (P3) E303: redundant default arm warning when enum cases are exhaustive

Matching all members of an enum and also providing a default arm
draws E303 "default arm is redundant" as a warning, which fails ok_
tests (ok_20040708-1). A faithful C switch always has a default arm.
Distinct trigger from TI-13 (negative literal patterns). Workaround:
drop the default arm.

### TI-37 (P3) E601: address-of in a const pointer initializer

const B: ptr const A = (&C) as ptr const A; fails E601 "unary
operator on a non-integer" (ok_20040726-2). Same family as TI-08
(const-eval coverage). Workaround: var global, initialised from &C
inside unsafe on first use.

### TI-38 (P4) E100: universal-character escapes rejected in string literals

A \u{...} escape in a string literal fails with "universal-character
escape is only valid in a character literal" (chibicc ok_unicode).
Raw UTF-8 characters in strings work. Distinct from TI-22 (octal
escapes) and TI-33 (hex-escape digit counts in char literals).

### TI-39 (P3) E114: bare literal ^/or operands in call-argument position

chk(0, 0 ^ 0) and chk(1, 0 | 1) fail with "expected a type, found 0":
the leading ^ or | parses as the ^T / type-sugar forms instead of the
binary operator when the left operand is a bare literal in call
position (chibicc ok_arith). A leading parenthesised operand in a call
argument fails the same way. Related to TI-26 (leading parenthesised
call arguments) but the bare-literal variant is distinct. Workaround:
parenthesise the whole expression, or use a block expression.

### TI-40 (P3) E114: typeof of an if-expression

sizeof(typeof(if (0 != 0) { 1 } else { 2 })) fails E114 "expected a
type, found 0" (chibicc ok_arith probe). Distinct from TI-34 (typeof
of a dereferenced array value). Workaround: spell the result type.

### TI-41 (P4) E303: warnings for match on a literal scrutinee

match 7 { 0..=5 => ..., 6..=20 => ..., default => ... } draws
unreachable-arm warnings, which fail ok_ tests in check mode
(chibicc ok_control). This may be intended constant reachability;
recorded as friction. Workaround: match on a variable copy.

### TI-42 (P3) cinclude string.h has no memcmp declaration

st.memcmp fails E200 "module has no item memcmp" (chibicc
alloca/initializer/unicode). Analogous to TI-35 (missing isascii in
ctype.h): the c99.craft string.h table omits memcmp (and presumably
memchr/strstr-family functions beyond the few listed). Workaround:
hand-written extern "C" declaration.

### TI-43 (P3) E114: extern data declarations are rejected

An extern "C" block can declare foreign functions and opaque types
but not data: var extvar: i32; inside extern "C" fails E114
"expected a foreign member, found var", so there is no way to
declare an extern global (hit in ok_20050721-1, ok_20060215-1;
extern globals were translated as defined file-scope var globals
with c-notes). C test files declare extern state routinely, so this
blocks form-for-form translation wherever a test shares globals with
a companion file.

### TI-44 (P3) cinclude tables omit more libc functions (E200)

Same family as TI-35/TI-42, more instances: cinclude stdlib.h has no
strtoul (ok_20100609-1) and no getenv (ok_20111209-1); cinclude
string.h has no memchr and no strncpy (ok_20151204), although strcmp
and strlen do exist. Workaround in every case: hand-written
extern "C" declaration. The c99.craft tables are a small subset of
the headers they claim to cover; translators discover the holes one
E200 at a time.

### TI-45 (P3) E300: function-type alias in a pointer cycle has no finite size

type gim_fn = (ptr gx_device_s, ptr gs_matrix) -> void; used as a
field type in gx_device_procs_s, where gx_device_s (defined later)
holds ptr gx_device_procs_s, fails E300 "type is defined in terms of
itself and has no finite size" at the alias, plus E311 for
var gim: gim_fn = null; (ok_920428-2). Inlining the fn type in the
field and in the local fixes both. The cycle goes through pointers
only, so the types are genuinely finite; the alias form apparently
defeats the checker cycle handling that the inline form gets.
Related to TI-24 (bare null inference) but the finite-size cycle is
distinct.

### TI-46 (P4) E100: non-ASCII identifiers are rejected

Identifiers containing non-ASCII characters (tinycc 83_utf8_in_identifiers:
a Cyrillic variable name, an accented surname) fail E100 "non-ASCII
character in source", one diagnostic per character. UTF-8 inside string
literals checks fine. Workaround: ASCII renames (privet, lefevre).
Either accept UCN/UTF-8 identifiers like C11, or document ASCII-only
identifiers in the spec; currently neither is stated where a translator
would look.

### TI-47 (P4) E114: unary plus is unsupported

Probe: var x: i32 = +3; fails E114 "expected an expression, found +".
Hit in tinycc ok_67_macro_concat (60 + +3) and ok_93_integer_promotion
(+s.u3). Workaround: drop the unary plus. Distinct from TI-26/TI-39
(call-argument parsing): unary plus appears unimplemented generally.

### TI-48 (P3) craft build rejects the two-parameter main that check accepts

craft build on a file with fn main(argc: i32, argv: ptr ptr c_char)
-> i32 fails with "main must be declared fn main() -> i32"
(emit_item.c:358), while craft check accepts it and TRANSLATION.md
prescribes the argc/argv form (hit in tinycc ok_46_grep,
ok_55_lshift_type, and pre-existing ok_31_args). Check/build
disagreement: either the emitter should accept the documented form
(spec §2.3 allows argc/argv main), or check should reject it too.

### TI-49 (P3) cinclude stdio.h exposes no stdin/stdout/stderr objects

io.stdin and io.stderr fail E200 "module has no item" (probe; hit in
tinycc ok_46_grep). Related to TI-31 (missing macro items) but a
distinct missing-object case: FILE* globals are ordinary C. Workaround
used: fdopen(0, "r") / fdopen(2, "w") via extern declarations.

### TI-50 (P3) E601: scalar const pointer initialized to null

const regstart: ptr ptr const c_char = null; (and siblings in
ok_980329-1; a widget-class pointer in ok_980816-1) fails E601
"expression kind 6 is not supported in compile-time code yet".
TI-08 covers null inside const aggregates and TI-37 covers
address-of in const pointer initializers; a bare scalar const null
pointer is a distinct variant worth its own line because const
pointer-to-null globals are idiomatic C. Workaround: file-scope var
global read inside unsafe. (Also: (null as ptr void) as a call
argument still fails E311 inference; hoist to a typed local, TI-24.)

### TI-51 (P3) E308: calling through a ptr-to-function type directly

Calling fp() where fp has type ptr void_fn (pointer to a function
type) fails E308 "a value of type ptr(() -> void) cannot be called"
(ok_930607-1). Workaround used: call through an explicit dereference,
(*fp)(), inside unsafe (with the pointer bytes copied in via the
TI-18/TI-28 memcpy workaround). C calls through function pointers
transparently; Craft requires the explicit deref form here.

### TI-52 (P4) cinclude type names need alias qualification

Under use io = cinclude("stdio.h"), the unqualified name FILE is
unresolved (E200); io.FILE works (ok_991008-1). Primitive Craft types
need no qualification, so the asymmetry surprises translators coming
from C, where the header pollutes the global namespace. More TI-44
instances: rand and strerror are also absent from the cinclude
stdlib.h table (ok_991229-3, ok_991026-2). More instances:
cos and sin are absent from cinclude math.h (ok_pr110266);
strcat is absent from cinclude string.h (ok_pr44246).

### TI-53 (P3) E114: Craft-defined variadic functions are rejected

Probe: fn foo(a: i32, ...) -> i32 with a body fails E114 "a variadic
function must be foreign" (found while considering gcc-compile
pass.c; not in a translated file). Distinct from TI-29 (variadic
fn-pointer types unparseable): here the definition form itself is
rejected. Workaround used across the corpus: declare the variadic
callee extern "C" and concretise Craft-defined variadic helpers to
the explicit arguments each call site passes, with c-notes.

### TI-54 (P3) E314: casting a ref (address-of) value directly to an integer

Casting &x directly to usize fails E314 "cannot cast ref(_, A_s) to
usize" (ok_pr113616, ok_pr116516). Workaround: cast via the pointer
type first, ((&x) as ptr T) as usize, inside unsafe. Related to TI-18
(function-value casts) but the ref-to-integer shape is distinct:
address values are routine in C offset idioms.

### TI-55 (P4) E300: shift amount type must match the left operand

1 << (nr as usize) fails E300 "cannot unify usize with i32": the
shift count must have the same type as the left operand, so plain
1 << nr is required (ok_pr39041). C freely mixes integer types in
shifts; Craft demands an exact match (contrast TI-08, const shift
range). Workaround: spell the shift in the left operand type and
cast the result.

### TI-56 (P3) E505: double indexing through a pointer-to-array

For best_paths: ptr [250]c_char, the natural form
(&(*best_paths)[n as usize][0]) as ptr c_char is rejected at the
second index with E505 "type c_char does not satisfy IndexRef for
key type ?0" (ok_pr41181). Workaround: cast the pointer-to-array to
ptr c_char inside unsafe and add n * 250 with pointer arithmetic.
Single indexing through ptr works (inside unsafe); chained indexing
through a ptr-to-array does not.

### TI-57 (P3) E301: function-pointer field makes the containing struct non-Zeroable

A struct field of function-pointer type makes the containing struct
non-Zeroable, so omitting that field in an aggregate initializer
fails E301 "field fsm ... is not Zeroable" (ok_pr45109). TI-27
covers the enum-without-zero-member variant; this is the fn-type
variant: Zeroable evidently does not extend to fn-pointer fields
even though null is a perfectly good zero value for them. Workaround:
explicit dispatch: null initializer.

### TI-58 (P3) E603: item-level float const initialized from a cast

Nuance beyond TI-07: const b: f64 = (a as f64); at item level fails
E603 "a float in compile-time code", while a literal initializer
(const lit: f64 = 1.5;), a var global with the same cast, and a
function-local const with the same initializer all check
(ok_pr83222). Workaround used: file-scope var globals for the
derived const doubles; locals in the function stayed const. The
item-level const evaluator apparently rejects float-producing
expressions beyond plain literals.

### TI-59 (P3) E114: depth cap on nested parentheses and pointer-type nesting

limits-exprparen (10,000 nested parens) and limits-pointer (10,000
ptr levels) both fail E114 "expression nested too deeply" at about
1,024 levels (batch 19). The depth is the test's subject, so no
workaround; skipped.

### TI-60 (P3) Exponential checker time on deep pointer-type chains

var q: ptr ptr ... i32 = null: 16 levels 0.09 s, 20 levels 0.28 s,
24 levels 3.2 s, 30 levels >30 s; limits-declparen (10,000-level
parenthesized declarator) never completes (batch 19). Skipped.

### TI-61 (P3) E300 false "struct contains itself by value" in deep nesting

limits-structnest (10,000 by-value nested structs s0 { x: s1 } ...)
reports spurious E300 "contains itself by value" roughly every 65
levels (s9934, s9869, s9804, ...) (batch 19). Skipped.

### TI-62 (P3) Superlinear memory/time on huge match arm tables

limits-caselabels (100,000 literal match arms, the C switch case
labels) reached 8.9 GB RSS and was still running after 170 s; 10,000
arms pass in ~10 s. Memory/time grow superlinearly with arm count
(batch 19). Skipped.

### TI-63 (P3) Memory blowup on many file-scope var definitions

limits-externalid (100,000 file-scope "var tN: c_char = 0;") reached
6.1 GB RSS at ~2.5 min and was killed, while 100,000 function-local
vars in one fn (limits-blockid) pass in 92 s (batch 19). The
conformance runner's 20 s default timeout also applies to four
slow-but-passing limits tests, which carry a // timeout: header:
blockid 92 s (180), enumconst 33 s (120), fndefn 47 s (120),
externdecl 265 s (900).
