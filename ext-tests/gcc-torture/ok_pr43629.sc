// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr43629.c
// tags: portable c89 needs-libc
// c-note: x is zero-initialised for SafeC (C reads it uninitialised in
// c-note: the else branch); flag is a var global accessed in unsafe.
var flag: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var x: i32 = 0;
    unsafe {
        if (flag != 0) {
            x = -1;
        } else {
            x = x & 0xff;
        }
    }
    if ((x & ~0xff) != 0) {
        abort();
    }
    return 0;
}
