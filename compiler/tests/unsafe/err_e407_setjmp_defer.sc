// flags: -I tests/lib -I compiler/tests/lib
// expect: E407 line 9 col 11
// q: Q157 Q79 Q131
// errors.md §5: a function that calls setjmp may not contain `defer`.
use sj = include(std/setjmp.sc);

fn bad_defer() -> i32 {
    var jb: sj.JmpBuf;
    defer {
    }
    if unsafe { sj.setjmp(^jb) } == 0 {
        return 1;
    }
    return 2;
}

fn main() -> i32 {
    return 0;
}
