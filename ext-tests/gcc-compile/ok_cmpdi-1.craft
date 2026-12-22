// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/cmpdi-1.c
// tags: portable c89
// c-note: long long becomes c_longlong; comparisons against the
// c-note: literals spell the literal in c_longlong.
fn f(d: c_longlong) -> i32 {
    var i: i32 = 0;
    if (d == (1 as c_longlong)) {
        i = 1;
    }
    return i;
}
fn g(d: c_longlong) -> i32 {
    var i: i32 = 0;
    if (d <= (0 as c_longlong)) {
        i = 1;
    }
    return i;
}
