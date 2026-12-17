// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr98304-2.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the included ../../gcc.dg/pr98304-1.c is inlined by hand
// c-note: (all ten helper functions, noipa dropped); each ternary is
// c-note: an explicit if/else local, and the unsigned helpers use
// c-note: c_uint masks built by subtraction from zero.
extern "C" {
    fn abort() -> void;
}
fn foo(n: i32) -> i32 {
    var m: i32 = 63;
    if (n > 63) {
        m = n;
    }
    return n - (m & (0 - 64));
}
fn bar(n: c_uint) -> c_uint {
    var m: c_uint = 63 as c_uint;
    if (n > (63 as c_uint)) {
        m = n;
    }
    var mask: c_uint = (0 as c_uint) - (64 as c_uint);
    return n - (m & mask);
}
fn goo(n: i32) -> i32 {
    var m: i32 = 31;
    if (n > 31) {
        m = n;
    }
    return n - (m & (0 - 32));
}
fn baz(n: i32) -> i32 {
    var m: i32 = n;
    if (64 > n) {
        m = 63;
    }
    return n - (m & (0 - 64));
}
fn fred(n: i32) -> i32 {
    var m: i32 = 63;
    if (63 < n) {
        m = n;
    }
    return n - (m & (0 - 64));
}
fn qux(n: i32) -> i32 {
    var m: i32 = 62;
    if (n > 62) {
        m = n;
    }
    return n - (m & (0 - 63));
}
fn quux(n: c_uint) -> c_uint {
    var m: c_uint = 62 as c_uint;
    if (n > (62 as c_uint)) {
        m = n;
    }
    var mask: c_uint = (0 as c_uint) - (63 as c_uint);
    return n - (m & mask);
}
fn waldo(n: i32, x: i32) -> i32 {
    var m: i32 = 63;
    if (n > 63) {
        m = n;
    }
    return n - (m & x);
}
fn corge(n: i32) -> i32 {
    var m: i32 = 1;
    if (n > 1) {
        m = n;
    }
    return n - (m & (0 - 64));
}
fn thud(n: c_uint) -> c_uint {
    var m: c_uint = 1 as c_uint;
    if (n > (1 as c_uint)) {
        m = n;
    }
    var mask: c_uint = (0 as c_uint) - (64 as c_uint);
    return n - (m & mask);
}
fn main() -> i32 {
    if (foo(0 - 42) != (0 - 42) || foo(0) != 0 || foo(63) != 63 || foo(64) != 0 || foo(65) != 1 || foo(99) != 35) {
        abort();
    }
    if (bar(42 as c_uint) != (42 as c_uint) || bar(0 as c_uint) != (0 as c_uint) || bar(63 as c_uint) != (63 as c_uint) || bar(64 as c_uint) != (0 as c_uint) || bar(65 as c_uint) != (1 as c_uint) || bar(99 as c_uint) != (35 as c_uint)) {
        abort();
    }
    if (corge(13) != 13 || thud(13 as c_uint) != (13 as c_uint) || qux(13) != 13 || quux(13 as c_uint) != (13 as c_uint)) {
        abort();
    }
    return 0;
}
