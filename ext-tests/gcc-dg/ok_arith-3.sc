// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/arith-3.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do preprocess with -std=c99 -fshow-column; overflow
// c-note: warnings and values of preprocessor arithmetic that depend
// c-note: on target precision, selecting its macro block by
// c-note: ULLONG_MAX. SafeC has no preprocessor, no ## pasting and
// c-note: no overflow-warning channel, so the selection, APPEND
// c-note: pasting and every #if are resolved by hand for this
// c-note: target (unsigned long long is 64-bit, so the third block
// c-note: is the live one: TARG_PRECISION 64, MAX_INT
// c-note: 9223372036854775807, MAX_UINT 18446744073709551615,
// c-note: TARG_MIN -9223372036854775808, TARG_MAX/TARG_MAX_U via
// c-note: APPEND(MAX_INT, L/UL), UTARG_MAX/UTARG_MAX_U via
// c-note: APPEND(MAX_UINT, L/UL), hex/octal maxima and max-plus-one
// c-note: spellings, lowpart 4294967296, and the long division
// c-note: answers 13610, -19001, 5352494592, -2101129444). The
// c-note: bare-maximum #ifs only anchor dg-bogus/dg-warning
// c-note: expectations for "so large"/"too large" number parsing
// c-note: and every guarded #error is dg-bogus silent: signed maxima
// c-note: stay positive, TARG_MAX + 1 wraps to TARG_MIN, -TARG_MAX
// c-note: + -2 wraps to TARG_MAX, -TARG_MAX_U + -2 equals TARG_MAX
// c-note: in unsigned arithmetic, the mirror cases for -, *, /
// c-note: (TARG_MIN / -1 wraps to TARG_MIN) and % hold, over-wide
// c-note: shifts wrap (1 << 256 = 0, TARG_MAX << 1 = -2,
// c-note: lowpart << (part bits) = 0) while >> cannot overflow,
// c-note: unary -TARG_MIN wraps to itself, ~, !, &, |, ^ and the
// c-note: comparisons never overflow, and the trailing comma and
// c-note: ?: probes yield TARG_MIN. The two genuine dg-error
// c-note: division-by-zero lines (-5 / (2 - 2), -5 % (2 - 2)) are
// c-note: expected preprocessor errors with empty bodies and no
// c-note: SafeC runtime counterpart. No #error fires, nothing
// c-note: prints and no declaration survives except the selection,
// c-note: so the translation is the empty remainder: a zero const
// c-note: as the file's only item, matching ok_20000207-1.sc.
// skip: a dg-do preprocess test whose entire content is the precision-selected macro block and #if overflow probes guarded by dg-bogus-silenced #errors (plus two empty dg-error division-by-zero expectations); hand-resolved in the c-note above, no translatable SafeC content remains.
const X: i32 = 0;
