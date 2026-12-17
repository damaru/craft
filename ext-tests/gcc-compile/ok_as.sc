// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/as.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the S/A macros become consts; K&R normalized; the mask
// c-note: arithmetic is typed c_uint and the result cast to i32.
// c-note: printf via cinclude stdio.h.
use io = cinclude("stdio.h");
const S: i32 = 31;
const A: i32 = 17;
fn foo(a: c_uint) -> i32 {
    var r: c_uint = (a >> S) & (((1 as c_uint) << A) - (1 as c_uint));
    return r as i32;
}
fn main() -> i32 {
    var neg: i32 = -1;
    io.printf("%d%d\n", foo(neg as c_uint) as c_int, foo(0 as c_uint) as c_int);
    return 0;
}
