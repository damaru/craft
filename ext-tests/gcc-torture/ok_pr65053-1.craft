// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65053-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: global i is renamed gi and accessed in unsafe; the empty
// c-note: asm("" : "+g" (u)) barrier is dropped (no-op); unsigned
// c-note: -1 is written (0 as c_uint) - (1 as c_uint);
// c-note: noinline/noclone dropped; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var gi: i32 = 0;
fn foo_fn() -> c_uint {
    return 0 as c_uint;
}
fn main() -> i32 {
    var neg1: c_uint = (0 as c_uint) - (1 as c_uint);
    var u: c_uint = neg1;
    if (u == neg1) {
        var n: c_uint = foo_fn();
        if ((n > (0 as c_uint))) {
            u = n - (1 as c_uint);
        }
    }
    while (u != neg1) {
        u = neg1;
        unsafe {
            gi = 1;
        }
    }
    unsafe {
        if (gi != 0) {
            abort();
        }
    }
    return 0;
}
