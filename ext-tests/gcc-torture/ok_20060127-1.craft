// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20060127-1.c
// tags: portable c89 needs-libc
// c-note: the 64-bit constant is built from a u64 local in main because
// c-note: large literals and 32-bit shifts are rejected in const context
// c-note: (E313/E601); the mask is composed from 16-bit parts; a stays a
// c-note: var global assigned inside unsafe in main.
var a: c_longlong = 0 as c_longlong;
extern "C" {
    fn abort() -> void;
}
fn f(x: c_longlong) -> void {
    var m: c_longlong = ((0xffff as c_longlong) << (16 as c_longlong)) | (0xffff as c_longlong);
    if ((x & m) != 0 as c_longlong) {
        abort();
    }
}
fn main() -> i32 {
    unsafe {
        var av: u64 = 0x1234567800000000;
        a = av as c_longlong;
        f(a);
    }
    return 0;
}
