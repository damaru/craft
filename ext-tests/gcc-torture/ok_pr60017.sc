// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr60017.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the 1-bit unsigned bit-field m0 becomes a plain
// c_uint field (the only stored value, 1, fits it). The global
// c-note: struct x is a var aggregate read in unsafe by func,
// c-note: which returns a local copy. Nested array/struct
// c-note: initializers are spelled with explicit type names.
extern "C" {
    fn abort() -> void;
}
struct S0 { m0: c_short, m1: c_short }
struct S1 { m0: c_uint, m1: [2][2]c_char, m2: [2]S0 }
var x: S1 = S1 { m0: 1, m1: [[2 as c_char, 3 as c_char], [4 as c_char, 5 as c_char]], m2: [S0 { m0: 6, m1: 7 }, S0 { m0: 8, m1: 9 }] };
fn func() -> S1 {
    unsafe {
        var r: S1 = x;
        return r;
    }
}
fn main() -> i32 {
    var ret: S1 = func();
    if (ret.m2[1].m1 != (9 as c_short)) {
        abort();
    }
    return 0;
}
