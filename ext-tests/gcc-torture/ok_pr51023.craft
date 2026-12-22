// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr51023.c
// tags: portable c89 needs-libc
// c-note: the short return value is promoted back to c_long for the
// c-note: comparison, as in C.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_long) -> c_short {
    return x as c_short;
}
fn main() -> i32 {
    var a: c_long = 0x4272a as c_long;
    if ((foo(a) as c_long) == a) {
        abort();
    }
    return 0;
}
