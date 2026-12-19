// flags: -I tests/lib -I compiler/tests/lib
// expect: E407 line 16 col 16
// q: Q157
// errors.md §5: cannot mutably borrow a local in a function that calls setjmp.
use sj = include(std/setjmp.sc);

fn helper(out: mut(i32), jb: &sj.JmpBuf) -> void {
    *out = 42;
    unsafe { sj.longjmp(jb, 1); }
}

fn bad() -> i32 {
    var jb: sj.JmpBuf;
    var count: i32 = 0;
    if unsafe { sj.setjmp(^jb) } == 0 {
        helper(^count, &jb);
    }
    return count;
}

fn main() -> i32 {
    return 0;
}
