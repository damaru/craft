// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr81503.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the __SIZEOF_INT__ >= 4 branch is taken by hand (c is i32);
// c-note: integer promotions are computed in i32; globals are in unsafe.
var a: c_ushort = 41461 as c_ushort;
var b: c_ushort = 3419 as c_ushort;
var c: i32 = 0;
fn foo() -> void {
    unsafe {
        var ai: i32 = a as i32;
        var bi: i32 = b as i32;
        var nt: i32 = ~(((0 != 5) as i32));
        if (ai + bi * nt != 0) {
            var inner: i32 = bi * nt;
            c = (0 - (~inner)) + 2147483647;
        }
    }
}
fn main() -> i32 {
    unsafe {
        foo();
        if (c != 2147476810) {
            return 0 - 1;
        }
    }
    return 0;
}
