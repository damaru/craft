// flags: -I tests/lib -I compiler/tests/lib
// q: Q157
// Q157: an `unsafe` block whose entire content is the tail setjmp call is
// Transparent: it counts as the call in comparison and match positions.
use sj = include(std/setjmp.sc);

fn cmp_form() -> i32 {
    var jb: sj.JmpBuf;
    if unsafe { sj.setjmp(^jb) } == 0 {
        return 1;
    }
    return 2;
}

fn match_form() -> i32 {
    var jb: sj.JmpBuf;
    match unsafe { sj.setjmp(^jb) } {
        0 => { return 1; }
        default => { return 2; }
    }
}

fn main() -> i32 {
    return 0;
}
