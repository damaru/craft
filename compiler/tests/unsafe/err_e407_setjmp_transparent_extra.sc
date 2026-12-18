// flags: -I tests/lib -I compiler/tests/lib
// expect: E407 line 12 col 18
// q: Q157
// Q157: an `unsafe` block that holds anything beside the setjmp call is not
// transparent and is E407.
use sj = include(std/setjmp.sc);

fn bad_extra() -> c_int {
    var jb: sj.JmpBuf;
    const v: c_int = unsafe {
        const z: i32 = 1;
        sj.setjmp(^jb)
    };
    return v;
}

fn main() -> i32 {
    return 0;
}
