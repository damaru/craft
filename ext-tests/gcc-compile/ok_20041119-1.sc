// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20041119-1.c
// tags: portable c89 needs-cpp gcc-ext
// c-note: the register-variable asm spelling of reg is resolved to
// c-note: the plain #else branch (a plain file-scope var). The
// c-note: 0xffff0000 masks are built by multiplication, because the
// c-note: literal exceeds the c_uint literal range (E313).
struct S { h: [8]c_uint }
var reg: c_uint = 0;
var b: ptr S = null;
var c: c_uint = 0;
extern "C" {
    fn foo(x: i32) -> void;
}
fn bar() -> void {
    var j: c_uint = 0;
    var k: c_uint = 0;
    var l: c_uint = 0;
    var m: c_uint = 0;
    var maskhi: c_uint = (65535 as c_uint) * (65536 as c_uint);
    unsafe {
        j = (reg & (65535 as c_uint)) | (((*b).h[2 as usize] & (65535 as c_uint)) << 16);
        k = c & (65535 as c_uint);
        if (k == 0) {
            foo(0);
        }
        l = (j / k) & (65535 as c_uint);
        m = (j % k) & (65535 as c_uint);
        reg = (reg & maskhi) | l;
        (*b).h[2 as usize] = ((*b).h[2 as usize] & maskhi) | m;
    }
}
