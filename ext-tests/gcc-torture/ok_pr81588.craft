// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr81588.c
// tags: portable c89 needs-libc gcc-ext
// c-note: bar contains only an asm volatile barrier (with a missing
// c-note: return in C); the asm is dropped and x is returned; volatile
// c-note: locals become plain vars; __attribute__ dropped.
extern "C" {
    fn abort() -> void;
}
fn bar(x: i32) -> i32 {
    return x;
}
fn foo(x: c_uint, y: c_longlong) -> i32 {
    if (y < 0 as c_longlong) {
        return 0;
    }
    var lim: c_longlong = ((4 as c_uint) * x) as c_longlong;
    if (y < lim) {
        bar(y as i32);
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    var x: c_uint = 10 as c_uint;
    var y: c_longlong = (0 as c_longlong) - (10000 as c_longlong);
    if (foo(x, y) != 0) {
        abort();
    }
    y = (0 as c_longlong) - (1 as c_longlong);
    if (foo(x, y) != 0) {
        abort();
    }
    y = 0 as c_longlong;
    if (foo(x, y) != 1) {
        abort();
    }
    y = 39 as c_longlong;
    if (foo(x, y) != 1) {
        abort();
    }
    y = 40 as c_longlong;
    if (foo(x, y) != 0) {
        abort();
    }
    y = 10000 as c_longlong;
    if (foo(x, y) != 0) {
        abort();
    }
    return 0;
}
