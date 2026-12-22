// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr81555.c
// tags: portable c89 needs-libc
// c-note: _Bool globals become i32 0/1 (b renamed b1); the _Bool local is
// c-note: a bool converted to c_uint for the bitwise expression (bitwise
// c-note: operators are not defined on bool); globals are in unsafe.
var a: c_uint = 1 as c_uint;
var b1: i32 = 0;
var d: c_uint = 250 as c_uint;
var e: c_uint = 58230 as c_uint;
var f: i32 = 1;
var g: c_uchar = 1 as c_uchar;
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
    unsafe {
        var c1: bool = (a != (b1 as c_uint));
        if (c1) {
            f = 0;
        }
        var cu: c_uint = (c1 as i32) as c_uint;
        var du: c_uint = (d as c_uchar) as c_uint;
        if ((e & cu & du & cu) != 0 as c_uint) {
            g = 0 as c_uchar;
        }
    }
}
fn main() -> i32 {
    unsafe {
        foo();
        if (f != 0 || g != 1 as c_uchar) {
            abort();
        }
    }
    return 0;
}
