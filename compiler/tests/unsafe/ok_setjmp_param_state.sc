// flags: -I tests/lib -I compiler/tests/lib
// q: Q157
// errors.md §5: mutable state owned by the caller (passed by `^i32`) is
// allowed in a function that calls setjmp.
use sj = include(std/setjmp.sc);

fn helper(out: mut(i32), jb: &sj.JmpBuf) -> void {
    *out = 42;
    unsafe { sj.longjmp(jb, 1); }
}

fn good(count: mut(i32)) -> i32 {
    var jb: sj.JmpBuf;
    if unsafe { sj.setjmp(^jb) } == 0 {
        helper(count, &jb);
    }
    return *count;
}

fn main() -> i32 {
    return 0;
}
