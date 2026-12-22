// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG11.c
// tags: portable c89 needs-libc needs-cpp
// c-note: K&R definition normalised (double is f64, unsigned return
// c-note: is c_uint). #if foobar is false (undefined macro), so the
// c-note: #else main is kept: DD (2410065408) exceeds the c_uint
// c-note: literal cap (E313), so it is built in a u32 local and cast
// c-note: to c_uint, then to f64. printf comes from cinclude
// c-note: stdio.h. main falls off the end; return 0 added.
use io = cinclude("stdio.h");
fn foo(d: f64) -> c_uint {
    return d as c_uint;
}
fn main() -> i32 {
    var uv: u32 = 2410065408;
    var u: c_uint = uv as c_uint;
    var d: f64 = u as f64;
    io.printf("%lf\n", d);
    foo(d);
    return 0;
}
