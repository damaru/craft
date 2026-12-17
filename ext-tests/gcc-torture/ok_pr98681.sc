// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr98681.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa is dropped. The shift count -64 is sequenced into a
// c-note: local; that branch is never taken for the tested inputs
// c-note: (32 and -150), so the negative shift is never executed.
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32) -> i32 {
    if (x > 32) {
        var sh: i32 = 0 - 64;
        return (x << sh) & 255;
    }
    return x;
}
fn main() -> i32 {
    if (foo(32) != 32 || foo(0 - 150) != (0 - 150)) {
        abort();
    }
    return 0;
}
