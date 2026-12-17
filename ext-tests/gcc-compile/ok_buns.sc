// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/buns.c
// tags: portable c89 needs-libc
// c-note: K&R definition normalised; implicit-int return becomes i32
// c-note: (the comparison result returned as 1/0). main falls off the
// c-note: end in C; return 0 added. puts via cinclude stdio.h. The dg
// c-note: -std=gnu89 line is dropped.
use io = cinclude("stdio.h");
fn foo(a: i32) -> i32 {
    var bar: i32 = 0;
    var u: c_uint = (a - 1) as c_uint;
    var v: c_uint = bar as c_uint;
    var r: bool = u <= v;
    return r as i32;
}
fn main() -> i32 {
    if (foo(0 - 1) != 0) {
        io.puts("The largest possible unsigned <= 0 on this machine...");
    }
    return 0;
}
