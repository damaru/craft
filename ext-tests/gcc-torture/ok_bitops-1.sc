// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bitops-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the DECLS macro is expanded by hand into h/i/k in plain and
// c-note: 'volatile' variants; volatile and noinline/noclone are dropped,
// c-note: so the plain and volatile variants have identical bodies of
// c-note: plain i32 parameters. (A == B) becomes an explicit 0/1 local.
// c-note: sizeof(values)/sizeof(values[0]) folds to the literal 8.
// c-note: __builtin_abort becomes abort.

extern "C" {
    fn abort() -> void;
}
const values: [8]i32 = [0, 1, 2, 3, -1, -2, -3, 0x10080];
fn h0(av: i32, bv: i32) -> i32 {
    var eq: i32 = 0;
    if (av == bv) { eq = 1; }
    return (av | bv) & eq;
}
fn h1(av: i32, bv: i32) -> i32 {
    var eq: i32 = 0;
    if (av == bv) { eq = 1; }
    return (av | bv) & eq;
}
fn i0(av: i32, bv: i32) -> i32 {
    var eq: i32 = 0;
    if (av == bv) { eq = 1; }
    return av | eq;
}
fn i1(av: i32, bv: i32) -> i32 {
    var eq: i32 = 0;
    if (av == bv) { eq = 1; }
    return av | eq;
}
fn k0(av: i32, bv: i32) -> i32 {
    var eq: i32 = 0;
    if (av == bv) { eq = 1; }
    return (av & bv) | eq;
}
fn k1(av: i32, bv: i32) -> i32 {
    var eq: i32 = 0;
    if (av == bv) { eq = 1; }
    return (av & bv) | eq;
}
fn main() -> i32 {
    for (var ai: i32 = 0; ai < 8; ai += 1) {
        for (var bi: i32 = 0; bi < 8; bi += 1) {
            var av: i32 = values[ai as usize];
            var bv: i32 = values[bi as usize];
            if (h0(av, bv) != h1(av, bv)) { abort(); }
            if (i0(av, bv) != i1(av, bv)) { abort(); }
            if (k0(av, bv) != k1(av, bv)) { abort(); }
        }
    }
    return 0;
}
