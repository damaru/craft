// flags: -I tests/lib -I compiler/tests/lib
// expect: E407 line 9 col 11
// q: Q157
// errors.md §5: a function that calls setjmp may not declare an owner local.
use sj = include(std/setjmp.sc);

fn bad_owner() -> i32 {
    var jb: sj.JmpBuf;
    const o: own(i32) = box(1);
    if unsafe { sj.setjmp(^jb) } == 0 {
        return 1;
    }
    return 2;
}

fn main() -> i32 {
    return 0;
}
