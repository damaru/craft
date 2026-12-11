// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/arith-1.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; the whole file is #if arithmetic tests
// c-note: whose #error branches must all stay silent (dg-bogus
// c-note: "error"), so hand-resolving every #if leaves no code, the
// c-note: same shape as ok_20000207-1.sc/ok_Wsignprom.sc. Resolved by
// c-note: hand in preprocessor arithmetic (int is 32-bit here, U
// c-note: suffix is unsigned int, division truncates toward zero,
// c-note: >> on a negative is arithmetic, and every comparison
// c-note: yields int 0/1): || and && short-circuit (1 || (8/0),
// c-note: 0 && (8/0), 0 && (1<<256) never evaluate the right side);
// ==/!= honour octal 0216 = 142 and hex 0x014 = 20, and
// c-note: (1 == 1) - 2 and (1U != 1U) - 2 are both -1;
// c-note: (1 ? 3 : 5) = 3, (0 ? 3 : 5) = 5, and 1 ? 0 : 1/0 and
// c-note: 0 ? 1/0 : 0 short-circuit the division; unary + is a
// c-note: no-op (+ +23 = 23, +1 - 2 = -1 <= 0, +1U - 2 wraps to
// c-note: UINT_MAX > 0), unary - flips sign (-1U is UINT_MAX, so
// c-note: -1U <= 0 is false), ! yields 1/0 (!5 = 0, !0 = 1), and
// c-note: ~0 = -1, ~~5 = 5, ~-2 = 1, ~5U = huge;
// c-note: comparisons keep signedness (-1U >= 2 and -1U > 2 hold,
// c-note: -1U <= 2 and -1U < 2 do not, and every ((cmp) - 2) > 0
// c-note: form is -1, never > 0); bitwise ops match C (&, |, ^
// c-note: treates -1 as all-ones); shifts give 3<<2 = 12,
// c-note: -1<<1 = -2, 5>>1 = 2, -5>>1 = -3, and the preprocessor
// c-note: reads a negative shift count as the opposite shift
// c-note: (3 << -2 = 0, 5 >> -2 = 20) with over-wide counts
// c-note: (1 << 256) wrapping to 0, all only ever compared for
// c-note: equality inside a never-taken #error branch; the GNU
// c-note: min/max operators (>?/<?) sit under #if 0 and are dropped;
// c-note: *, / and % truncate toward zero (-325/50 = -6,
// c-note: -325%50 = -25, 53/-4 = -13, 53%-4 = 1, -55/-12 = 4,
// c-note: -55%-12 = -7) with unsigned forms wrapping; and the comma
// c-note: operator yields its right operand ((1, 2) = 2, and the
// c-note: signedness probes ((1, 2U) - 3) wraps unsigned while
// c-note: (1U, 2) - 3 = -1). No #error fires and nothing prints, so
// c-note: the translation is the empty remainder: a zero const as
// c-note: the file's only item, matching ok_20000207-1.sc.
const X: i32 = 0;
