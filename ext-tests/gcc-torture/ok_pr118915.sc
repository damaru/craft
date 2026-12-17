// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr118915.c
// tags: portable c89 needs-libc
// c-note: reading the var global a for the call arguments is in unsafe.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
fn foo(c: i32, d: i32, e: i32, f: i32) -> i32 {
    if (d == 0 || e == 0) {
        return 0 - 22;
    }
    if (c > 16) {
        return 0 - 22;
    }
    if (f == 0) {
        return 0 - 22;
    }
    return 2;
}
fn main() -> i32 {
    var av: i32 = 0;
    unsafe {
        av = ga;
    }
    if (foo(av + 21, av + 6, av + 34, av + 26) != 0 - 22) {
        abort();
    }
    return 0;
}
