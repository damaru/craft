// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78791.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ annotations dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_ulonglong, y: c_ulonglong, z: c_ulonglong) -> c_ulonglong {
    var a: c_ulonglong = x / y;
    var b: c_ulonglong = x % y;
    a = a | z;
    b = b ^ z;
    return a + b;
}
fn main() -> i32 {
    if (foo(64 as c_ulonglong, 7 as c_ulonglong, 0 as c_ulonglong) != 10 as c_ulonglong || foo(28 as c_ulonglong, 3 as c_ulonglong, 2 as c_ulonglong) != 14 as c_ulonglong) {
        abort();
    }
    return 0;
}
