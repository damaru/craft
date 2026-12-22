// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20060110-2.c
// tags: portable c89 needs-libc
// c-note: the 64-bit constants are built from u64 locals in main because
// c-note: large literals and 32-bit shifts are rejected in const context
// c-note: (E313/E601); the globals stay var so main can assign them inside
// c-note: unsafe.
var a: c_longlong = 0 as c_longlong;
var b: c_longlong = 0 as c_longlong;
var c: c_longlong = 0 as c_longlong;
extern "C" {
    fn abort() -> void;
}
fn f(x: c_longlong, y: c_longlong) -> c_longlong {
    return ((x + y) << (32 as c_longlong)) >> (32 as c_longlong);
}
fn main() -> i32 {
    unsafe {
        var av: u64 = 0x1234567876543210;
        var bv: u64 = 0x2345678765432101;
        a = av as c_longlong;
        b = bv as c_longlong;
        c = ((a + b) << (32 as c_longlong)) >> (32 as c_longlong);
        if (f(a, b) != c) {
            abort();
        }
    }
    return 0;
}
