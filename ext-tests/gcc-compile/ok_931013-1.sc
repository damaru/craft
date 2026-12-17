// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/931013-1.c
// tags: portable c89
// c-note: the unspecified-parameter prototype g() normalises to
// c-note: g(i32) returning i32 (C89 implicit declaration). The
// c-note: uninitialised ldata is zero-initialised; the implicit-int
// c-note: return of f gains a return 0.
extern "C" {
    fn g(x: i32) -> i32;
}
fn f() -> i32 {
    var ldata: [2]c_long = [0, ..];
    var seed: i32 = (ldata[0] + (ldata[1] << 16)) as i32;
    g(seed);
    return 0;
}
