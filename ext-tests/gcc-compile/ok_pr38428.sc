// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38428.c
// tags: portable c89
// c-note: volatile is dropped. The 1-bit bit-field t is rewritten
// c-note: as a plain c_uint; only its nonzero test is observed.
struct inner_s {
    t: c_uint
}
struct S {
    s: inner_s
}
fn foo(x: ptr S) -> i32 {
    var ret: i32 = 0;
    var tv: c_uint = 0;
    unsafe { tv = (*x).s.t; }
    if (tv != (0 as c_uint)) {
        ret = 0;
    } else {
        ret = 10;
    }
    return ret;
}
