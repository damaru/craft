// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr92231.c
// tags: portable c89 gcc-ext
// c-note: calling (&bar + 4096)() steps a function pointer,
// c-note: which is E300; the address is stepped as a byte
// c-note: pointer and the bytes are copied into a correctly
// c-note: typed function variable with memcpy, then called.
extern "C" {
    fn bar() -> i32;
    fn memcpy(dst: ptr void, src: ptr void, n: usize) -> ptr void;
}
fn foo() -> i32 {
    var fp: () -> i32 = null;
    unsafe {
        var bp: ptr c_uchar = ((&bar) as ptr void) as ptr c_uchar;
        bp = bp + 4096;
        memcpy((&fp) as ptr void, bp as ptr void, sizeof(typeof(fp)));
    }
    return fp();
}
