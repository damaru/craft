// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/unroll-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: -fgnu89-inline / inline is dropped; the nested f(...) calls
// c-note: are kept nested.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: i32) -> i32 {
    return x + 1;
}
fn main() -> i32 {
    var a: i32 = 0;
    while ((f(f(f(f(f(f(f(f(f(f(1)))))))))) + a) < 12) {
        a += 1;
        exit(0);
    }
    if (a != 1) {
        abort();
    }
    return 0;
}
