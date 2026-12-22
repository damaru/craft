// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020206-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GNU compound literal A { ... } .a is evaluated to its c_ushort
// c-note: value; the C int ternary became if/else; compound literal dropped.
use libc = cinclude("stdlib.h");
struct A { a: c_ushort }
fn foo(x: c_uint) -> void {
    if (x != 2048 as c_uint && x != 2064 as c_uint) {
        libc.abort();
    }
}
fn main() -> i32 {
    var k: i32 = 0;
    for (var i: i32 = 0; i < 2; i += 1) {
        if ((i >> 4) == 0) {
            k = 8;
        } else {
            k = 64 + (i >> 4);
        }
        var a: A = A { a: ((k << 8) + (i << 4)) as c_ushort };
        foo(a.a as c_uint);
    }
    libc.exit(0);
    return 0;
}
