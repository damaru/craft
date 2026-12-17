// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78675.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ dropped; uninitialised b is zero-initialised;
// c-note: a && x becomes an explicit bool-to-int conversion; global a is
// c-note: accessed inside unsafe.
var a: c_long = 0 as c_long;
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_long) -> c_long {
    unsafe {
        var b: c_long = 0 as c_long;
        while (a < 1 as c_long) {
            b = (((a != 0 as c_long) && (x != 0 as c_long)) as i32) as c_long;
            a = a + (1 as c_long);
        }
        return b;
    }
}
fn main() -> i32 {
    unsafe {
        if (foo(0 as c_long) != 0 as c_long) {
            abort();
        }
        a = 0 as c_long;
        if (foo(1 as c_long) != 0 as c_long) {
            abort();
        }
        a = 0 as c_long;
        if (foo(25 as c_long) != 0 as c_long) {
            abort();
        }
        a = (0 as c_long) - (64 as c_long);
        if (foo(0 as c_long) != 0 as c_long) {
            abort();
        }
        a = (0 as c_long) - (64 as c_long);
        if (foo(1 as c_long) != 0 as c_long) {
            abort();
        }
        a = (0 as c_long) - (64 as c_long);
        if (foo(25 as c_long) != 0 as c_long) {
            abort();
        }
    }
    return 0;
}
