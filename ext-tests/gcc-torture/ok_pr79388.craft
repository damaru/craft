// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr79388.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ dropped; p is a var parameter (assigned in C);
// c-note: global accesses are in unsafe; the i32 result casts the
// c-note: c_uint return value as in C int x = foo(6).
var a: c_uint = 0 as c_uint;
var c: c_uint = 0 as c_uint;
extern "C" {
    fn abort() -> void;
}
fn foo(var p: c_uint) -> c_uint {
    unsafe {
        p = p | (1 as c_uint);
        p = p & (65534 as c_uint);
        p = p % (65535 as c_uint);
        c = p;
        return a + p;
    }
}
fn main() -> i32 {
    var x: i32 = foo(6 as c_uint) as i32;
    if (x != 6) {
        abort();
    }
    return 0;
}
