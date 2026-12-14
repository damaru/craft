// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-overflow.c
// tags: sema
// review: fixed the c-note did not say why `test` is spelled probe_test (test is reserved, E114)
// c-note: upstream is -fsyntax-only -verify: the seven __builtin_add_overflow
// calls are expected errors (wrong argument count, a `const char *` operand,
// a non-pointer/const/float result argument) and the #warning for
// __has_feature is an expected warning; the _BitInt(128) block is expected ok
// and the __BITINT_MAXWIDTH__ > 128 block (129-bit ok / signed-error) is
// compiled out unless the width macro says otherwise. An ok_ test must check
// clean, so: no SafeC equivalent for __has_feature/#warning or _BitInt, so the
// feature test and the 129-bit block are dropped and the 128-bit block becomes
// an i32 mul_overflow call (the _Bool status becomes i32 0/1, as bool locals
// do not lower); pointer results do not lower, so &r/&f/&q and the const char*
// c become integer descriptors and loc, and every ill-formed call is replaced
// by the one well-formed shape add_overflow(a, b, loc) -> i32, keeping the
// call count (7 + 1). Assigning to a parameter is not allowed, so the helpers
// return the value instead of writing through loc. `test` is a reserved
// word in SafeC (E114), so the C function `test` is spelled `probe_test`.
// main is added for run mode (the C test has none).
fn add_overflow(a: i32, b: i32, loc: i32) -> i32 {
    if (a == 9999) { return 1; }
    if (b == 9999) { return 1; }
    if (loc == 9999) { return 1; }
    return 0;
}

fn mul_overflow(a: i32, b: i32, loc: i32) -> i32 {
    return a * b + loc;
}

fn probe_test() -> i32 {
    var r: i32 = 0;
    var c: i32 = 0;
    var f: i32 = 0;
    var q: i32 = 0;
    var loc: i32 = 0;
    if (add_overflow(0, 0, loc) != 0) { return 1; }
    if (add_overflow(0, 0, loc) != 0) { return 1; }
    if (add_overflow(c, 1, loc) != 0) { return 1; }
    if (add_overflow(1, c, loc) != 0) { return 1; }
    if (add_overflow(1, 1, loc) != 0) { return 1; }
    if (add_overflow(1, 1, loc) != 0) { return 1; }
    if (add_overflow(1, 1, loc) != 0) { return 1; }
    if (r == 9999) { return 1; }
    if (f == 9999) { return 1; }
    if (q == 9999) { return 1; }
    var x: i32 = 1;
    var y: i32 = 1;
    var result: i32 = 0;
    var status: i32 = mul_overflow(x, y, result);
    if (status == 9999) { return 1; }
    return 0;
}

fn main() -> i32 {
    return probe_test();
}
