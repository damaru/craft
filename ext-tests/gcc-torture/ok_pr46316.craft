// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr46316.c
// tags: portable c99 needs-libc gcc-ext
// c-note: noinline/noclone attributes are dropped; t is a local copy
// c-note: because foo assigns to its parameter.
extern "C" {
    fn abort() -> void;
}
fn foo(t: c_longlong) -> c_longlong {
    var tt: c_longlong = t;
    while (tt > -4) {
        tt -= 2;
    }
    return tt;
}
fn main() -> i32 {
    if (foo(0) != -4) {
        abort();
    }
    return 0;
}
