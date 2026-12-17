// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20140828-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline,noclone)) dropped and __builtin_abort
// c-note: becomes abort(); a is a var parameter because C assigns to it;
// c-note: pointer dereferences, a++ and the pointer comparison are in unsafe.
extern "C" {
    fn abort() -> void;
}
fn f(var a: ptr c_short, b: i32, d: ptr i32) -> ptr c_short {
    var c1: c_short = 0;
    unsafe {
        c1 = *a;
        a = a + 1;
        *d = ((b << (c1 as i32)) as c_short) as i32;
        return a;
    }
}
fn main() -> i32 {
    var d: i32 = 0;
    var a: [2]c_short = [0, 0];
    var r: ptr c_short = f((&a[0]) as ptr c_short, 1, (&d) as ptr i32);
    unsafe {
        if (r != ((&a[1]) as ptr c_short)) {
            abort();
        }
    }
    if (d != 1) {
        abort();
    }
    return 0;
}
