// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020412-1.c
// tags: portable c99 needs-libc needs-cpp
// c-note: the VLA struct and va_arg pair are rewritten for the concrete
// c-note: size 5 (z is always 5) as explicit struct parameters; bar's
// c-note: post-increment d++ is sequenced compare then increment; char
// c-note: bytes are numeric 48..57.
use libc = cinclude("stdlib.h");
struct S { x: [5]c_char }
var d: i32 = 48;
fn bar(c: i32) -> void {
    unsafe {
        if (c != d) {
            libc.abort();
        }
        d += 1;
    }
    if (c < 48 || c > 57) {
        libc.abort();
    }
}
fn foo(size: i32, x: S, y: S) -> void {
    var i: i32 = 0;
    for (i = 0; i < size; i += 1) {
        bar(x.x[i] as i32);
    }
    for (i = 0; i < size; i += 1) {
        bar(y.x[i] as i32);
    }
}
fn main() -> i32 {
    var z: i32 = 5;
    var x: S = S { x: [48 as c_char, 49 as c_char, 50 as c_char, 51 as c_char, 52 as c_char] };
    var y: S = S { x: [53 as c_char, 54 as c_char, 55 as c_char, 56 as c_char, 57 as c_char] };
    foo(z, x, y);
    libc.exit(0);
    return 0;
}
